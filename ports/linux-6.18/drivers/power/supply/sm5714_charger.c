// SPDX-License-Identifier: GPL-2.0-only
/*
 * Read-only SM5714 charger status interface.
 *
 * Charging policy and register programming are deliberately not exposed
 * until board-specific battery limits and the complete USB/PD topology are
 * available. This driver reports hardware state and propagates IRQ changes.
 */
#include <linux/bitops.h>
#include <linux/interrupt.h>
#include <linux/mfd/sm5714.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/power_supply.h>
#include <linux/regmap.h>

#define SM5714_CHG_REG_STATUS1 0x0d
#define SM5714_CHG_REG_STATUS2 0x0e

struct sm5714_charger {
	struct device *dev;
	struct sm5714 *sm;
	struct power_supply *psy;
};

static enum power_supply_property sm5714_charger_properties[] = {
	POWER_SUPPLY_PROP_ONLINE,
	POWER_SUPPLY_PROP_PRESENT,
	POWER_SUPPLY_PROP_STATUS,
	POWER_SUPPLY_PROP_HEALTH,
};

static int sm5714_charger_get_property(struct power_supply *psy,
				       enum power_supply_property psp,
				       union power_supply_propval *val)
{
	struct sm5714_charger *chg = power_supply_get_drvdata(psy);
	unsigned int status1, status2;
	int ret;

	ret = regmap_read(chg->sm->charger_regmap, SM5714_CHG_REG_STATUS1,
			  &status1);
	if (ret)
		return ret;
	ret = regmap_read(chg->sm->charger_regmap, SM5714_CHG_REG_STATUS2,
			  &status2);
	if (ret)
		return ret;

	switch (psp) {
	case POWER_SUPPLY_PROP_ONLINE:
		val->intval = !!(status1 & BIT(0)); /* VBUS_POK */
		break;
	case POWER_SUPPLY_PROP_PRESENT:
		val->intval = !(status2 & BIT(2)); /* NOBAT */
		break;
	case POWER_SUPPLY_PROP_STATUS:
		if (status2 & BIT(5))
			val->intval = POWER_SUPPLY_STATUS_FULL;
		else if (status2 & BIT(3))
			val->intval = POWER_SUPPLY_STATUS_CHARGING;
		else if (status1 & BIT(0))
			val->intval = POWER_SUPPLY_STATUS_NOT_CHARGING;
		else
			val->intval = POWER_SUPPLY_STATUS_DISCHARGING;
		break;
	case POWER_SUPPLY_PROP_HEALTH:
		if (!(status1 & BIT(0)) && (status1 & BIT(2)))
			val->intval = POWER_SUPPLY_HEALTH_OVERVOLTAGE;
		else if (!(status1 & BIT(0)) && (status1 & BIT(1)))
			val->intval = POWER_SUPPLY_HEALTH_UNDERVOLTAGE;
		else
			val->intval = POWER_SUPPLY_HEALTH_GOOD;
		break;
	default:
		return -EINVAL;
	}

	return 0;
}

static const struct power_supply_desc sm5714_charger_desc = {
	.name = "sm5714-charger",
	.type = POWER_SUPPLY_TYPE_USB,
	.properties = sm5714_charger_properties,
	.num_properties = ARRAY_SIZE(sm5714_charger_properties),
	.get_property = sm5714_charger_get_property,
};

static irqreturn_t sm5714_charger_irq_thread(int irq, void *data)
{
	struct sm5714_charger *chg = data;

	power_supply_changed(chg->psy);
	return IRQ_HANDLED;
}

static const char * const sm5714_charger_irq_names[] = {
	"vbus-pok",
	"charge-done",
	"topoff",
	"charge-on",
	"no-battery",
	"battery-overvoltage",
};

static int sm5714_charger_probe(struct platform_device *pdev)
{
	struct power_supply_config psy_cfg = {};
	struct sm5714_charger *chg;
	unsigned int i;
	int irq, ret;

	chg = devm_kzalloc(&pdev->dev, sizeof(*chg), GFP_KERNEL);
	if (!chg)
		return -ENOMEM;

	chg->dev = &pdev->dev;
	chg->sm = dev_get_drvdata(pdev->dev.parent);
	if (!chg->sm || !chg->sm->charger_regmap)
		return dev_err_probe(&pdev->dev, -EPROBE_DEFER,
				     "SM5714 parent data is unavailable\n");

	psy_cfg.drv_data = chg;
	psy_cfg.fwnode = dev_fwnode(&pdev->dev);
	chg->psy = devm_power_supply_register(&pdev->dev,
					      &sm5714_charger_desc, &psy_cfg);
	if (IS_ERR(chg->psy))
		return dev_err_probe(&pdev->dev, PTR_ERR(chg->psy),
				     "failed to register charger power supply\n");

	for (i = 0; i < ARRAY_SIZE(sm5714_charger_irq_names); i++) {
		irq = platform_get_irq_byname(pdev, sm5714_charger_irq_names[i]);
		if (irq < 0)
			return dev_err_probe(&pdev->dev, irq,
					     "missing nested IRQ %s\n",
					     sm5714_charger_irq_names[i]);

		ret = devm_request_threaded_irq(&pdev->dev, irq, NULL,
						sm5714_charger_irq_thread,
						IRQF_ONESHOT,
						sm5714_charger_irq_names[i], chg);
		if (ret)
			return dev_err_probe(&pdev->dev, ret,
					     "failed to request nested IRQ %s\n",
					     sm5714_charger_irq_names[i]);
	}

	platform_set_drvdata(pdev, chg);
	return 0;
}

static struct platform_driver sm5714_charger_driver = {
	.probe = sm5714_charger_probe,
	.driver = {
		.name = "sm5714-charger",
	},
};
module_platform_driver(sm5714_charger_driver);

MODULE_DESCRIPTION("Read-only Silicon Mitus SM5714 charger status driver");
MODULE_LICENSE("GPL");
