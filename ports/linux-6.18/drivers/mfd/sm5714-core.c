// SPDX-License-Identifier: GPL-2.0
/* SM5714 multi-function parent: charger (0x49), MUIC (0x25), FG (0x71). */
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/mfd/core.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regmap.h>
#include <linux/mfd/sm5714-port.h>

#define SM5714_CHG_DEVICE_ID 0x50
#define SM5714_MUIC_DEVICE_ID 0x00
#define SM5714_FG_DEVICE_ID 0x00
#define SM5714_REGMAP_MAX 0xff

static const struct regmap_config sm5714_regmap_config = {
	.reg_bits = 8, .val_bits = 8, .max_register = SM5714_REGMAP_MAX,
	.cache_type = REGCACHE_NONE,
};
static const struct mfd_cell sm5714_cells[] = {
	{ .name = "sm5714-charger" },
	{ .name = "sm5714-muic" },
	{ .name = "sm5714-fuelgauge" },
};
static int sm5714_probe(struct i2c_client *i2c)
{
	struct device *dev = &i2c->dev;
	struct sm5714 *sm;
	unsigned int id;
	int ret;

	if (!i2c_check_functionality(i2c->adapter, I2C_FUNC_SMBUS_BYTE_DATA))
		return dev_err_probe(dev, -EOPNOTSUPP, "SMBus byte-data unsupported\n");
	sm = devm_kzalloc(dev, sizeof(*sm), GFP_KERNEL);
	if (!sm) return -ENOMEM;
	sm->dev = dev; sm->i2c = i2c; sm->irq = i2c->irq;
	i2c_set_clientdata(i2c, sm);
	sm->chg_map = devm_regmap_init_i2c(i2c, &sm5714_regmap_config);
	if (IS_ERR(sm->chg_map)) return dev_err_probe(dev, PTR_ERR(sm->chg_map), "charger regmap\n");
	sm->muic = devm_i2c_new_dummy_device(dev, i2c->adapter, SM5714_ADDR_MUIC);
	if (IS_ERR(sm->muic)) return dev_err_probe(dev, PTR_ERR(sm->muic), "MUIC client\n");
	sm->fg = devm_i2c_new_dummy_device(dev, i2c->adapter, SM5714_ADDR_FG);
	if (IS_ERR(sm->fg)) return dev_err_probe(dev, PTR_ERR(sm->fg), "fuel-gauge client\n");
	sm->muic_map = devm_regmap_init_i2c(sm->muic, &sm5714_regmap_config);
	if (IS_ERR(sm->muic_map)) return dev_err_probe(dev, PTR_ERR(sm->muic_map), "MUIC regmap\n");
	sm->fg_map = devm_regmap_init_i2c(sm->fg, &sm5714_regmap_config);
	if (IS_ERR(sm->fg_map)) return dev_err_probe(dev, PTR_ERR(sm->fg_map), "fuel-gauge regmap\n");

	ret = regmap_read(sm->chg_map, SM5714_CHG_DEVICE_ID, &id);
	if (ret) return dev_err_probe(dev, ret, "charger ID read failed\n");
	if ((id & 0x7) != 1) return dev_err_probe(dev, -ENODEV, "unexpected charger ID %#x\n", id);
	ret = regmap_read(sm->muic_map, SM5714_MUIC_DEVICE_ID, &id);
	if (ret) return dev_err_probe(dev, ret, "MUIC ID read failed\n");
	if (id != 1) return dev_err_probe(dev, -ENODEV, "unexpected MUIC ID %#x\n", id);
	ret = regmap_read(sm->fg_map, SM5714_FG_DEVICE_ID, &id);
	if (ret) return dev_err_probe(dev, ret, "fuel-gauge ID read failed\n");

	ret = sm5714_irq_init(sm);
	if (ret) return dev_err_probe(dev, ret, "IRQ controller init failed\n");
	ret = devm_add_action_or_reset(dev, (void (*)(void *))sm5714_irq_exit, sm);
	if (ret) return ret;
	ret = devm_mfd_add_devices(dev, PLATFORM_DEVID_AUTO, sm5714_cells,
				   ARRAY_SIZE(sm5714_cells), NULL, 0, NULL);
	if (ret) return dev_err_probe(dev, ret, "MFD child registration failed\n");
	device_init_wakeup(dev, device_property_read_bool(dev, "wakeup-source"));
	return 0;
}
static const struct of_device_id sm5714_of_match[] = {
	{ .compatible = "siliconmitus,sm5714" }, { }
};
MODULE_DEVICE_TABLE(of, sm5714_of_match);
static const struct i2c_device_id sm5714_id[] = { { "sm5714", 0 }, { } };
MODULE_DEVICE_TABLE(i2c, sm5714_id);
static struct i2c_driver sm5714_driver = {
	.driver = { .name = "sm5714", .of_match_table = sm5714_of_match },
	.probe = sm5714_probe, .id_table = sm5714_id,
};
module_i2c_driver(sm5714_driver);
MODULE_DESCRIPTION("Silicon Mitus SM5714 MFD core");
MODULE_LICENSE("GPL");
