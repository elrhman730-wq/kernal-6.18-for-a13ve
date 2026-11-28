// SPDX-License-Identifier: GPL-2.0-only
/*
 * Silicon Mitus SM5714 fuel gauge
 *
 * Read-only access to the gauge SRAM. Charging and gauge algorithm remain
 * controlled by the PMIC firmware/hardware; this driver only exports
 * measurements through the power_supply framework.
 */

#include <linux/bitfield.h>
#include <linux/bits.h>
#include <linux/devm-helpers.h>
#include <linux/i2c.h>
#include <linux/kernel.h>
#include <linux/minmax.h>
#include <linux/iio/consumer.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/power_supply.h>
#include <linux/regmap.h>
#include <linux/workqueue.h>

#define SM5714_FG_REG_DEVICE_ID          0x00
#define SM5714_FG_REG_AUX_STAT           0x22
#define SM5714_FG_REG_SRAM_RADDR         0x8c
#define SM5714_FG_REG_SRAM_RDATA         0x8d

#define SM5714_FG_SRAM_SOC               0x00
#define SM5714_FG_SRAM_OCV               0x01
#define SM5714_FG_SRAM_VBAT              0x03
#define SM5714_FG_SRAM_CURRENT           0x05
#define SM5714_FG_SRAM_TEMPERATURE       0x07
#define SM5714_FG_SRAM_VBAT_AVG          0x08
#define SM5714_FG_SRAM_CURRENT_AVG       0x09

#define SM5714_FG_AUX_STAT_CHG_ON        BIT(5)
#define SM5714_FG_AUX_STAT_CURR_X2_5     BIT(10)
#define SM5714_FG_SIGN                   BIT(15)
#define SM5714_FG_MAGNITUDE              GENMASK(14, 0)
#define SM5714_FG_POLL_INTERVAL          (60 * HZ)

struct sm5714_fg {
	struct regmap *regmap;
	struct power_supply *psy;
	struct iio_channel *ntc;
	struct mutex lock;
	struct delayed_work work;
};

static const struct regmap_config sm5714_fg_regmap_config = {
	.reg_bits = 8,
	.val_bits = 16,
	.val_format_endian = REGMAP_ENDIAN_LITTLE,
	.max_register = SM5714_FG_REG_SRAM_RDATA,
};

static int sm5714_fg_read_sram(struct sm5714_fg *fg, u8 addr,
			       unsigned int *value)
{
	int ret;

	/* RADDR/RDATA is a single logical transaction; serialize both accesses. */
	mutex_lock(&fg->lock);
	ret = regmap_write(fg->regmap, SM5714_FG_REG_SRAM_RADDR, addr);
	if (!ret)
		ret = regmap_read(fg->regmap, SM5714_FG_REG_SRAM_RDATA, value);
	mutex_unlock(&fg->lock);

	return ret;
}

static int sm5714_fg_soc_permille(unsigned int raw)
{
	return (raw * 10) >> 8;
}

static int sm5714_fg_raw_to_mv(unsigned int raw)
{
	int delta = (FIELD_GET(SM5714_FG_MAGNITUDE, raw) * 10) / 109;

	return raw & SM5714_FG_SIGN ? 2700 - delta : 2700 + delta;
}

static int sm5714_fg_read_current_ma(struct sm5714_fg *fg, u8 sram,
				     int *current_ma)
{
	unsigned int raw, aux;
	int ret;

	ret = sm5714_fg_read_sram(fg, sram, &raw);
	if (ret)
		return ret;

	ret = regmap_read(fg->regmap, SM5714_FG_REG_AUX_STAT, &aux);
	if (ret)
		return ret;

	*current_ma = (FIELD_GET(SM5714_FG_MAGNITUDE, raw) * 1000) / 2044;
	if (raw & SM5714_FG_SIGN)
		*current_ma = -*current_ma;
	if (aux & SM5714_FG_AUX_STAT_CURR_X2_5)
		*current_ma = (*current_ma * 25) / 10;

	return 0;
}

static int sm5714_fg_read_temperature(struct sm5714_fg *fg, int *temp)
{
	unsigned int raw;
	int ret, milli_celsius;

	if (fg->ntc) {
		ret = iio_read_channel_processed(fg->ntc, &milli_celsius);
		if (ret < 0)
			return ret;
		*temp = milli_celsius / 100;
		return 0;
	}

	ret = sm5714_fg_read_sram(fg, SM5714_FG_SRAM_TEMPERATURE, &raw);
	if (ret)
		return ret;

	*temp = ((FIELD_GET(SM5714_FG_MAGNITUDE, raw) * 10) * 2989) >> 19;
	if (raw & SM5714_FG_SIGN)
		*temp = -*temp;

	return 0;
}

static int sm5714_fg_get_status(struct sm5714_fg *fg, int *status)
{
	unsigned int aux, soc;
	int current_ma, ret;

	ret = regmap_read(fg->regmap, SM5714_FG_REG_AUX_STAT, &aux);
	if (ret)
		return ret;
	ret = sm5714_fg_read_sram(fg, SM5714_FG_SRAM_SOC, &soc);
	if (ret)
		return ret;
	ret = sm5714_fg_read_current_ma(fg, SM5714_FG_SRAM_CURRENT_AVG,
					&current_ma);
	if (ret)
		return ret;

	if (!(aux & SM5714_FG_AUX_STAT_CHG_ON) &&
	    power_supply_am_i_supplied(fg->psy) <= 0)
		*status = POWER_SUPPLY_STATUS_DISCHARGING;
	else if (sm5714_fg_soc_permille(soc) >= 990)
		*status = POWER_SUPPLY_STATUS_FULL;
	else if (current_ma > 0)
		*status = POWER_SUPPLY_STATUS_CHARGING;
	else
		*status = POWER_SUPPLY_STATUS_NOT_CHARGING;

	return 0;
}

static int sm5714_fg_get_property(struct power_supply *psy,
				  enum power_supply_property property,
				  union power_supply_propval *value)
{
	struct sm5714_fg *fg = power_supply_get_drvdata(psy);
	unsigned int raw;
	int ret;

	switch (property) {
	case POWER_SUPPLY_PROP_STATUS:
		return sm5714_fg_get_status(fg, &value->intval);
	case POWER_SUPPLY_PROP_PRESENT:
		value->intval = 1;
		return 0;
	case POWER_SUPPLY_PROP_TECHNOLOGY:
		value->intval = POWER_SUPPLY_TECHNOLOGY_LION;
		return 0;
	case POWER_SUPPLY_PROP_CAPACITY:
		ret = sm5714_fg_read_sram(fg, SM5714_FG_SRAM_SOC, &raw);
		if (ret)
			return ret;
		value->intval = clamp((sm5714_fg_soc_permille(raw) + 5) / 10,
				      0, 100);
		return 0;
	case POWER_SUPPLY_PROP_VOLTAGE_NOW:
	case POWER_SUPPLY_PROP_VOLTAGE_AVG:
		ret = sm5714_fg_read_sram(fg,
			property == POWER_SUPPLY_PROP_VOLTAGE_NOW ?
			SM5714_FG_SRAM_VBAT : SM5714_FG_SRAM_VBAT_AVG, &raw);
		if (ret)
			return ret;
		value->intval = sm5714_fg_raw_to_mv(raw) * 1000;
		return 0;
	case POWER_SUPPLY_PROP_VOLTAGE_OCV:
		ret = sm5714_fg_read_sram(fg, SM5714_FG_SRAM_OCV, &raw);
		if (ret)
			return ret;
		value->intval = ((raw * 1000) >> 11) * 1000;
		return 0;
	case POWER_SUPPLY_PROP_CURRENT_NOW:
	case POWER_SUPPLY_PROP_CURRENT_AVG:
		ret = sm5714_fg_read_current_ma(fg,
			property == POWER_SUPPLY_PROP_CURRENT_NOW ?
			SM5714_FG_SRAM_CURRENT : SM5714_FG_SRAM_CURRENT_AVG,
			&value->intval);
		if (ret)
			return ret;
		value->intval *= 1000;
		return 0;
	case POWER_SUPPLY_PROP_TEMP:
		return sm5714_fg_read_temperature(fg, &value->intval);
	default:
		return -EINVAL;
	}
}

static const enum power_supply_property sm5714_fg_properties[] = {
	POWER_SUPPLY_PROP_STATUS,
	POWER_SUPPLY_PROP_PRESENT,
	POWER_SUPPLY_PROP_TECHNOLOGY,
	POWER_SUPPLY_PROP_CAPACITY,
	POWER_SUPPLY_PROP_VOLTAGE_NOW,
	POWER_SUPPLY_PROP_VOLTAGE_AVG,
	POWER_SUPPLY_PROP_VOLTAGE_OCV,
	POWER_SUPPLY_PROP_CURRENT_NOW,
	POWER_SUPPLY_PROP_CURRENT_AVG,
	POWER_SUPPLY_PROP_TEMP,
};

static const struct power_supply_desc sm5714_fg_desc = {
	.name = "battery",
	.type = POWER_SUPPLY_TYPE_BATTERY,
	.properties = sm5714_fg_properties,
	.num_properties = ARRAY_SIZE(sm5714_fg_properties),
	.get_property = sm5714_fg_get_property,
};

static void sm5714_fg_poll(struct work_struct *work)
{
	struct sm5714_fg *fg = container_of(work, struct sm5714_fg,
					    work.work);

	power_supply_changed(fg->psy);
	schedule_delayed_work(&fg->work, SM5714_FG_POLL_INTERVAL);
}

static int sm5714_fg_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct power_supply_config psy_cfg = {};
	struct sm5714_fg *fg;
	unsigned int device_id;
	int ret;

	fg = devm_kzalloc(dev, sizeof(*fg), GFP_KERNEL);
	if (!fg)
		return -ENOMEM;

	ret = devm_mutex_init(dev, &fg->lock);
	if (ret)
		return ret;

	fg->regmap = devm_regmap_init_i2c(client, &sm5714_fg_regmap_config);
	if (IS_ERR(fg->regmap))
		return dev_err_probe(dev, PTR_ERR(fg->regmap),
				     "failed to initialize regmap\n");

	ret = regmap_read(fg->regmap, SM5714_FG_REG_DEVICE_ID, &device_id);
	if (ret)
		return dev_err_probe(dev, ret, "failed to read device ID\n");

	fg->ntc = devm_iio_channel_get(dev, NULL);
	if (IS_ERR(fg->ntc)) {
		ret = PTR_ERR(fg->ntc);
		if (ret != -ENODEV)
			return dev_err_probe(dev, ret,
					     "failed to acquire battery NTC channel\n");
		fg->ntc = NULL;
	}

	psy_cfg.drv_data = fg;
	psy_cfg.fwnode = dev_fwnode(dev);
	fg->psy = devm_power_supply_register(dev, &sm5714_fg_desc, &psy_cfg);
	if (IS_ERR(fg->psy))
		return dev_err_probe(dev, PTR_ERR(fg->psy),
				     "failed to register power supply\n");

	ret = devm_delayed_work_autocancel(dev, &fg->work, sm5714_fg_poll);
	if (ret)
		return ret;
	schedule_delayed_work(&fg->work, SM5714_FG_POLL_INTERVAL);

	dev_dbg(dev, "SM5714 fuel gauge ID 0x%04x\n", device_id);
	return 0;
}

static const struct of_device_id sm5714_fg_of_match[] = {
	{ .compatible = "siliconmitus,sm5714-fuelgauge" },
	{ }
};
MODULE_DEVICE_TABLE(of, sm5714_fg_of_match);

static struct i2c_driver sm5714_fg_driver = {
	.driver = {
		.name = "sm5714-fuel-gauge",
		.of_match_table = sm5714_fg_of_match,
	},
	.probe = sm5714_fg_probe,
};
module_i2c_driver(sm5714_fg_driver);

MODULE_DESCRIPTION("Silicon Mitus SM5714 fuel gauge driver");
MODULE_LICENSE("GPL");
