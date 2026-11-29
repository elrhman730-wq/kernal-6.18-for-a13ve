#!/usr/bin/env python3
"""Fail-closed source integration checks for the staged SM5714 Linux 6.18 port."""
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[1]
core = (root / "ports/linux-6.18/drivers/mfd/sm5714/sm5714-core.c").read_text()
charger = (root / "ports/linux-6.18/drivers/power/supply/sm5714_charger.c").read_text()
fuel_gauge = (root / "ports/linux-6.18/drivers/power/supply/sm5714_fuel_gauge.c").read_text()
header = (root / "ports/linux-6.18/include/linux/mfd/sm5714.h").read_text()
mfd_kconfig = (root / "ports/linux-6.18/drivers/mfd/Kconfig.sm5714").read_text()
mfd_make = (root / "ports/linux-6.18/drivers/mfd/Makefile.sm5714").read_text()
ps_kconfig = (root / "ports/linux-6.18/drivers/power/supply/Kconfig.sm5714").read_text()
ps_make = (root / "ports/linux-6.18/drivers/power/supply/Makefile.sm5714").read_text()

checks = {
    "38 logical IRQs are declared": "#define SM5714_NUM_IRQS                38" in core,
    "fuel-gauge low-voltage interrupt maps to hwirq 37": "[37] = { SM5714_FG_INT, BIT(0) }" in core,
    "fuel-gauge child resource uses hwirq 37": 'DEFINE_RES_IRQ_NAMED(37, "fuel-gauge")' in core,
    "charger interrupt resources use the vendor IRQ indices": all(x in core for x in ('DEFINE_RES_IRQ_NAMED(14, "vbus-pok")', 'DEFINE_RES_IRQ_NAMED(16, "charge-done")', 'DEFINE_RES_IRQ_NAMED(17, "topoff")')),
    "fuel-gauge IRQ is read with the 16-bit mask lock protocol": "sm->irq_masks[SM5714_FG_INT] | BIT(7)" in core and "SM5714_FG_REG_INT_MASK" in core and "SM5714_FG_REG_INT," in core,
    "IRQ map contains every hwirq 0..37 exactly once": sorted(map(int, re.findall(r"^\s*\[(\d+)\]\s*=\s*\{", core, re.M))) == list(range(38)),
    "nested IRQ dispatch requires an asserted status bit": "if (!(status[map->group] & map->mask) ||" in core,
    "nested IRQ dispatch respects cached masks": "(masks[map->group] & map->mask))" in core,
    "inverted IRQ status predicate is absent": "if ((status[map->group] & map->mask) ||" not in core,
    "shared threaded parent IRQ is requested": "devm_request_threaded_irq(dev, irq, NULL, sm5714_irq_thread" in core,
    "parent IRQ is active-low and oneshot": "IRQF_TRIGGER_LOW | IRQF_ONESHOT" in core,
    "adapter requires native I2C instead of unrelated SMBus capabilities": "i2c_check_functionality(client->adapter, I2C_FUNC_I2C)" in core,
    "MFD charger and fuel-gauge children are registered": all(name in core for name in ('"sm5714-charger"', '"sm5714-fuel-gauge"')) and "mfd_add_devices(" in core,
    "three I2C function regmaps are represented": all(x in core for x in ("charger_regmap", "muic_regmap", "fg_regmap")),
    "charger power_supply child reports status": "devm_power_supply_register" in charger and "POWER_SUPPLY_PROP_STATUS" in charger,
    "fuel gauge registers a battery power_supply": "devm_power_supply_register" in fuel_gauge and "POWER_SUPPLY_PROP_CAPACITY" in fuel_gauge,
    "fuel gauge consumes the parent-owned regmap": "dev_get_drvdata(dev->parent)" in fuel_gauge and "fg->regmap = sm->fg_regmap" in fuel_gauge,
    "fuel gauge is a platform child, not a second I2C owner": "struct platform_driver sm5714_fg_driver" in fuel_gauge and "struct i2c_driver" not in fuel_gauge,
    "fuel gauge has no competing private regmap config": "static const struct regmap_config sm5714_fg_regmap_config" not in fuel_gauge,
    "fuel gauge depends on the MFD parent": "depends on MFD_SM5714 && POWER_SUPPLY && IIO" in (root / "scripts/prepare_a13ve_power.sh").read_text(),
    "fuel gauge serializes SRAM address/data transactions": "mutex_lock(&fg->lock)" in fuel_gauge and "mutex_unlock(&fg->lock)" in fuel_gauge,
    "shared parent state exports all regmaps and parent IRQ": all(x in header for x in ("charger_regmap", "muic_regmap", "fg_regmap", "int irq;")),
    "charger uses the Linux 6.18 power_supply fwnode field": "psy_cfg.fwnode = dev_fwnode(&pdev->dev);" in charger and "psy_cfg.of_node" not in charger,
    "MFD Kconfig symbol exists": "config MFD_SM5714" in mfd_kconfig,
    "MFD object is wired to Kbuild": "obj-$(CONFIG_MFD_SM5714) += sm5714-core.o" in mfd_make,
    "charger Kconfig symbol exists": "config CHARGER_SM5714" in ps_kconfig,
    "charger object is wired to Kbuild": "obj-$(CONFIG_CHARGER_SM5714) += sm5714_charger.o" in ps_make,
    "fuel-gauge Kconfig symbol exists": "config BATTERY_SM5714" in ps_kconfig,
    "fuel-gauge object is wired to Kbuild": "obj-$(CONFIG_BATTERY_SM5714) += sm5714_fuel_gauge.o" in ps_make,
}
failed = [name for name, ok in checks.items() if not ok]
for name, ok in checks.items():
    print(f"{'PASS' if ok else 'FAIL'}: {name}")
print(f"RESULT: {len(checks)-len(failed)}/{len(checks)} source integration checks passed")
if failed:
    sys.exit(1)
