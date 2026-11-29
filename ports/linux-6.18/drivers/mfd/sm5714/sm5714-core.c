// SPDX-License-Identifier: GPL-2.0-only
/*
 * Silicon Mitus SM5714 multifunction charger core.
 *
 * The charger, MUIC and fuel-gauge register banks live at separate I2C
 * addresses.  This driver owns the charger and MUIC clients; the fuel-gauge
 * bank remains masked until its MFD child is migrated from the standalone
 * I2C model.
 */
#include <linux/bitops.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/ioport.h>
#include <linux/property.h>
#include <linux/irqdomain.h>
#include <linux/mfd/core.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/pm_wakeup.h>
#include <linux/regmap.h>
#include <linux/slab.h>
#include <linux/string.h>

#include <linux/mfd/sm5714.h>

#define SM5714_MUIC_ADDR              0x25
#define SM5714_FG_ADDR                0x71
#define SM5714_IRQSRC_FG              BIT(2)
#define SM5714_REG_INT_SOURCE         0x00
#define SM5714_IRQSRC_MUIC            BIT(0)
#define SM5714_IRQSRC_CHG             BIT(1)
#define SM5714_MUIC_REG_ID            0x00
#define SM5714_MUIC_REG_INT1           0x01
#define SM5714_MUIC_REG_MASK1          0x03
#define SM5714_CHG_REG_ID              0x50
#define SM5714_CHG_REG_INT1            0x01
#define SM5714_CHG_REG_MASK1           0x07
#define SM5714_NUM_IRQS                38
#define SM5714_NUM_GROUPS              8
#define SM5714_FG_REG_INT              0x02
#define SM5714_FG_REG_INT_MASK         0x04

enum sm5714_irq_group {
	SM5714_MUIC_INT1,
	SM5714_MUIC_INT2,
	SM5714_CHG_INT1,
	SM5714_CHG_INT2,
	SM5714_CHG_INT3,
	SM5714_CHG_INT4,
	SM5714_CHG_INT5,
	SM5714_FG_INT,
};

struct sm5714_irq_map {
	u8 group;
	u8 mask;
};

static const struct sm5714_irq_map sm5714_irq_map[SM5714_NUM_IRQS] = {
	[0] = { SM5714_MUIC_INT1, BIT(5) },
	[1] = { SM5714_MUIC_INT1, BIT(4) },
	[2] = { SM5714_MUIC_INT1, BIT(2) },
	[3] = { SM5714_MUIC_INT1, BIT(1) },
	[4] = { SM5714_MUIC_INT1, BIT(0) },
	[5] = { SM5714_MUIC_INT2, BIT(5) },
	[6] = { SM5714_MUIC_INT2, BIT(4) },
	[7] = { SM5714_MUIC_INT2, BIT(3) },
	[8] = { SM5714_MUIC_INT2, BIT(2) },
	[9] = { SM5714_MUIC_INT2, BIT(1) },
	[10] = { SM5714_MUIC_INT2, BIT(0) },
	[11] = { SM5714_CHG_INT1, BIT(3) },
	[12] = { SM5714_CHG_INT1, BIT(2) },
	[13] = { SM5714_CHG_INT1, BIT(1) },
	[14] = { SM5714_CHG_INT1, BIT(0) },
	[15] = { SM5714_CHG_INT2, BIT(7) },
	[16] = { SM5714_CHG_INT2, BIT(6) },
	[17] = { SM5714_CHG_INT2, BIT(5) },
	[18] = { SM5714_CHG_INT2, BIT(4) },
	[19] = { SM5714_CHG_INT2, BIT(3) },
	[20] = { SM5714_CHG_INT2, BIT(2) },
	[21] = { SM5714_CHG_INT2, BIT(1) },
	[22] = { SM5714_CHG_INT2, BIT(0) },
	[23] = { SM5714_CHG_INT3, BIT(7) },
	[24] = { SM5714_CHG_INT3, BIT(6) },
	[25] = { SM5714_CHG_INT3, BIT(5) },
	[26] = { SM5714_CHG_INT3, BIT(4) },
	[27] = { SM5714_CHG_INT3, BIT(3) },
	[28] = { SM5714_CHG_INT3, BIT(2) },
	[29] = { SM5714_CHG_INT3, BIT(1) },
	[30] = { SM5714_CHG_INT3, BIT(0) },
	[31] = { SM5714_CHG_INT4, BIT(7) },
	[32] = { SM5714_CHG_INT4, BIT(1) },
	[33] = { SM5714_CHG_INT4, BIT(0) },
	[34] = { SM5714_CHG_INT5, BIT(6) },
	[35] = { SM5714_CHG_INT5, BIT(1) },
	[36] = { SM5714_CHG_INT5, BIT(0) },
	[37] = { SM5714_FG_INT, BIT(0) },
};

static const u8 sm5714_mask_regs[SM5714_NUM_GROUPS] = {
	0x03, 0x04, 0x07, 0x08, 0x09, 0x0a, 0x0b, SM5714_FG_REG_INT_MASK,
};

static struct regmap *sm5714_group_regmap(struct sm5714 *sm, unsigned int group)
{
	if (group < 2)
		return sm->muic_regmap;
	if (group == SM5714_FG_INT)
		return sm->fg_regmap;
	return sm->charger_regmap;
}

static void sm5714_irq_bus_lock(struct irq_data *data)
{
	struct sm5714 *sm = irq_data_get_irq_chip_data(data);

	mutex_lock(&sm->irq_lock);
}

static void sm5714_irq_mask(struct irq_data *data)
{
	struct sm5714 *sm = irq_data_get_irq_chip_data(data);
	unsigned int hwirq = irqd_to_hwirq(data);

	if (hwirq < SM5714_NUM_IRQS)
		sm->irq_masks[sm5714_irq_map[hwirq].group] |=
			sm5714_irq_map[hwirq].mask;
}

static void sm5714_irq_unmask(struct irq_data *data)
{
	struct sm5714 *sm = irq_data_get_irq_chip_data(data);
	unsigned int hwirq = irqd_to_hwirq(data);

	if (hwirq < SM5714_NUM_IRQS)
		sm->irq_masks[sm5714_irq_map[hwirq].group] &=
			~sm5714_irq_map[hwirq].mask;
}

static void sm5714_irq_bus_sync_unlock(struct irq_data *data)
{
	struct sm5714 *sm = irq_data_get_irq_chip_data(data);
	unsigned int i;
	int ret;

	for (i = 0; i < SM5714_NUM_GROUPS; i++) {
		ret = regmap_write(sm5714_group_regmap(sm, i),
				   sm5714_mask_regs[i], sm->irq_masks[i]);
		if (ret)
			dev_err_ratelimited(sm->dev,
					    "failed to sync IRQ mask group %u: %d\n",
					    i, ret);
	}
	mutex_unlock(&sm->irq_lock);
}

static const struct irq_chip sm5714_irq_chip = {
	.name = "sm5714",
	.irq_bus_lock = sm5714_irq_bus_lock,
	.irq_bus_sync_unlock = sm5714_irq_bus_sync_unlock,
	.irq_mask = sm5714_irq_mask,
	.irq_unmask = sm5714_irq_unmask,
};

static int sm5714_irq_domain_map(struct irq_domain *domain, unsigned int virq,
				 irq_hw_number_t hwirq)
{
	struct sm5714 *sm = domain->host_data;

	if (hwirq >= SM5714_NUM_IRQS)
		return -EINVAL;

	irq_domain_set_info(domain, virq, hwirq, &sm5714_irq_chip, sm,
			    handle_level_irq, NULL, NULL);
	irq_set_nested_thread(virq, 1);
	irq_set_noprobe(virq);
	return 0;
}

static const struct irq_domain_ops sm5714_irq_domain_ops = {
	.map = sm5714_irq_domain_map,
	.xlate = irq_domain_xlate_onecell,
};

static irqreturn_t sm5714_irq_thread(int irq, void *data)
{
	struct sm5714 *sm = data;
	u8 status[SM5714_NUM_GROUPS] = { 0 };
	unsigned int masks[SM5714_NUM_GROUPS];
	unsigned int source, fg_status, i;
	int ret;

	ret = regmap_read(sm->charger_regmap, SM5714_REG_INT_SOURCE, &source);
	if (ret || !(source & (SM5714_IRQSRC_CHG | SM5714_IRQSRC_MUIC | SM5714_IRQSRC_FG)))
		return IRQ_NONE;

	if (source & SM5714_IRQSRC_CHG) {
		ret = regmap_bulk_read(sm->charger_regmap, SM5714_CHG_REG_INT1,
				       &status[SM5714_CHG_INT1], 5);
		if (ret)
			return IRQ_NONE;
	}

	if (source & SM5714_IRQSRC_MUIC) {
		ret = regmap_bulk_read(sm->muic_regmap, SM5714_MUIC_REG_INT1,
				       &status[SM5714_MUIC_INT1], 2);
		if (ret)
			return IRQ_NONE;
	}

	if (source & SM5714_IRQSRC_FG) {
		mutex_lock(&sm->irq_lock);
		ret = regmap_write(sm->fg_regmap, SM5714_FG_REG_INT_MASK,
				   sm->irq_masks[SM5714_FG_INT] | BIT(7));
		if (!ret)
			ret = regmap_read(sm->fg_regmap, SM5714_FG_REG_INT,
					  &fg_status);
		if (regmap_write(sm->fg_regmap, SM5714_FG_REG_INT_MASK,
				 sm->irq_masks[SM5714_FG_INT]) && !ret)
			ret = -EIO;
		mutex_unlock(&sm->irq_lock);
		if (ret)
			return IRQ_NONE;
		status[SM5714_FG_INT] = fg_status & 0xff;
	}

	mutex_lock(&sm->irq_lock);
	memcpy(masks, sm->irq_masks, sizeof(masks));
	mutex_unlock(&sm->irq_lock);

	for (i = 0; i < SM5714_NUM_IRQS; i++) {
		const struct sm5714_irq_map *map = &sm5714_irq_map[i];
		unsigned int virq;

		/* Dispatch only asserted, currently-unmasked interrupt sources. */
		if (!(status[map->group] & map->mask) ||
		    (masks[map->group] & map->mask))
			continue;

		virq = irq_find_mapping(sm->irq_domain, i);
		if (virq)
			handle_nested_irq(virq);
	}

	return IRQ_HANDLED;
}

static const struct resource sm5714_charger_resources[] = {
	DEFINE_RES_IRQ_NAMED(14, "vbus-pok"),
	DEFINE_RES_IRQ_NAMED(16, "charge-done"),
	DEFINE_RES_IRQ_NAMED(17, "topoff"),
	DEFINE_RES_IRQ_NAMED(19, "charge-on"),
	DEFINE_RES_IRQ_NAMED(20, "no-battery"),
	DEFINE_RES_IRQ_NAMED(21, "battery-overvoltage"),
};

static const struct resource sm5714_fg_resources[] = {
	DEFINE_RES_IRQ_NAMED(37, "fuel-gauge"),
};

static const struct mfd_cell sm5714_cells[] = {
	{
		.name = "sm5714-charger",
		.resources = sm5714_charger_resources,
		.num_resources = ARRAY_SIZE(sm5714_charger_resources),
	},
	{
		.name = "sm5714-fuel-gauge",
		.resources = sm5714_fg_resources,
		.num_resources = ARRAY_SIZE(sm5714_fg_resources),
	},
};

static const struct regmap_config sm5714_fg_regmap_config = {
	.reg_bits = 8,
	.val_bits = 16,
	.val_format_endian = REGMAP_ENDIAN_LITTLE,
	.max_register = 0x91,
};

static const struct regmap_config sm5714_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = 0x50,
};

static int sm5714_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct sm5714 *sm;
	struct i2c_client *muic, *fg;
	struct gpio_desc *irq_gpio;
	unsigned int id;
	unsigned int i;
	int irq, ret;

	if (!i2c_check_functionality(client->adapter, I2C_FUNC_SMBUS_BYTE_DATA |
				     I2C_FUNC_SMBUS_I2C_BLOCK | I2C_FUNC_SMBUS_READ_WORD_DATA |
				     I2C_FUNC_SMBUS_WRITE_WORD_DATA))
		return dev_err_probe(dev, -EOPNOTSUPP, "required SMBus operations unavailable\n");

	sm = devm_kzalloc(dev, sizeof(*sm), GFP_KERNEL);
	if (!sm)
		return -ENOMEM;

	sm->dev = dev;
	sm->charger_regmap = devm_regmap_init_i2c(client, &sm5714_regmap_config);
	if (IS_ERR(sm->charger_regmap))
		return dev_err_probe(dev, PTR_ERR(sm->charger_regmap),
				     "failed to create charger regmap\n");

	ret = regmap_read(sm->charger_regmap, SM5714_CHG_REG_ID, &id);
	if (ret)
		return dev_err_probe(dev, ret, "failed to read charger ID\n");
	if ((id & 0x07) != 0x01)
		return dev_err_probe(dev, -ENODEV, "unexpected charger ID 0x%x\n", id);

	muic = devm_i2c_new_dummy_device(dev, client->adapter, SM5714_MUIC_ADDR);
	if (IS_ERR(muic))
		return dev_err_probe(dev, PTR_ERR(muic), "failed to create MUIC client\n");

	sm->muic_regmap = devm_regmap_init_i2c(muic, &sm5714_regmap_config);
	if (IS_ERR(sm->muic_regmap))
		return dev_err_probe(dev, PTR_ERR(sm->muic_regmap),
				     "failed to create MUIC regmap\n");

	ret = regmap_read(sm->muic_regmap, SM5714_MUIC_REG_ID, &id);
	if (ret)
		return dev_err_probe(dev, ret, "failed to read MUIC ID\n");
	if (id != 0x01)
		return dev_err_probe(dev, -ENODEV, "unexpected MUIC ID 0x%x\n", id);

	fg = devm_i2c_new_dummy_device(dev, client->adapter, SM5714_FG_ADDR);
	if (IS_ERR(fg))
		return dev_err_probe(dev, PTR_ERR(fg), "failed to create fuel-gauge client\n");

	sm->fg_regmap = devm_regmap_init_i2c(fg, &sm5714_fg_regmap_config);
	if (IS_ERR(sm->fg_regmap))
		return dev_err_probe(dev, PTR_ERR(sm->fg_regmap),
				     "failed to create fuel-gauge regmap\n");

	ret = regmap_read(sm->fg_regmap, 0x00, &id);
	if (ret)
		return dev_err_probe(dev, ret, "failed to read fuel-gauge ID\n");
	if (id > 0xff)
		return dev_err_probe(dev, -ENODEV, "unexpected fuel-gauge ID 0x%x\n", id);

	mutex_init(&sm->irq_lock);
	/* Mask every child interrupt before publishing the IRQ domain. */
	for (i = 0; i < SM5714_NUM_GROUPS; i++) {
		sm->irq_masks[i] = (i == SM5714_FG_INT) ? 0xffff : 0xff;
		ret = regmap_write(sm5714_group_regmap(sm, i),
				   sm5714_mask_regs[i], sm->irq_masks[i]);
		if (ret)
			return dev_err_probe(dev, ret, "failed to mask IRQ group %u\n", i);
	}

	sm->irq_domain = irq_domain_add_linear(dev->of_node, SM5714_NUM_IRQS,
					       &sm5714_irq_domain_ops, sm);
	if (!sm->irq_domain)
		return dev_err_probe(dev, -ENOMEM, "failed to create IRQ domain\n");

	for (i = 0; i < SM5714_NUM_IRQS; i++) {
		if (!irq_create_mapping(sm->irq_domain, i)) {
			ret = -ENOMEM;
			goto err_domain;
		}
	}

	irq_gpio = devm_gpiod_get(dev, "irq", GPIOD_IN);
	if (IS_ERR(irq_gpio)) {
		ret = dev_err_probe(dev, PTR_ERR(irq_gpio),
				    "failed to acquire active-low IRQ GPIO\n");
		goto err_domain;
	}
	irq = gpiod_to_irq(irq_gpio);
	if (irq < 0) {
		ret = dev_err_probe(dev, irq, "failed to translate IRQ GPIO\n");
		goto err_domain;
	}

	sm->irq = irq;
	i2c_set_clientdata(client, sm);
	ret = devm_request_threaded_irq(dev, irq, NULL, sm5714_irq_thread,
					IRQF_TRIGGER_LOW | IRQF_ONESHOT,
					"sm5714-irq", sm);
	if (ret) {
		ret = dev_err_probe(dev, ret, "failed to request shared IRQ\n");
		goto err_domain;
	}

	ret = mfd_add_devices(dev, PLATFORM_DEVID_AUTO, sm5714_cells,
				   ARRAY_SIZE(sm5714_cells), NULL, 0,
				   sm->irq_domain);
	if (ret) {
		ret = dev_err_probe(dev, ret, "failed to register charger child\n");
		devm_free_irq(dev, irq, sm);
		goto err_domain;
	}

	device_init_wakeup(dev, device_property_read_bool(dev, "wakeup-source"));
	return 0;

err_domain:
	irq_domain_remove(sm->irq_domain);
	return ret;
}

static void sm5714_remove(struct i2c_client *client)
{
	struct sm5714 *sm = i2c_get_clientdata(client);
	unsigned int i;

	device_init_wakeup(&client->dev, false);
	disable_irq(sm->irq);
	synchronize_irq(sm->irq);
	mfd_remove_devices(&client->dev);

	/* Leave every interrupt source masked after unbinding. */
	for (i = 0; i < SM5714_NUM_GROUPS; i++)
		regmap_write(sm5714_group_regmap(sm, i), sm5714_mask_regs[i],
			     i == SM5714_FG_INT ? 0xffff : 0xff);

	devm_free_irq(&client->dev, sm->irq, sm);
	if (sm->irq_domain)
		irq_domain_remove(sm->irq_domain);
}

static const struct of_device_id sm5714_of_match[] = {
	{ .compatible = "siliconmitus,sm5714mfd" },
	{ }
};
MODULE_DEVICE_TABLE(of, sm5714_of_match);

static const struct i2c_device_id sm5714_id[] = {
	{ "sm5714", 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c, sm5714_id);

static struct i2c_driver sm5714_driver = {
	.driver = {
		.name = "sm5714",
		.of_match_table = sm5714_of_match,
	},
	.probe = sm5714_probe,
	.remove = sm5714_remove,
	.id_table = sm5714_id,
};
module_i2c_driver(sm5714_driver);

MODULE_DESCRIPTION("Silicon Mitus SM5714 MFD core and nested IRQ controller");
MODULE_LICENSE("GPL");
