#!/usr/bin/env bash
# SM5714 fuel-gauge is an MFD child; the parent owns its 0x71 I2C regmap.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:-$ROOT/linux}"
cd "$KERNEL"

install -D -m 0644 "$ROOT/ports/linux-6.18/drivers/power/supply/sm5714_fuel_gauge.c" drivers/power/supply/sm5714_fuel_gauge.c
install -D -m 0644 "$ROOT/ports/linux-6.18/drivers/power/supply/sm5714_charger.c" drivers/power/supply/sm5714_charger.c
install -D -m 0644 "$ROOT/ports/linux-6.18/drivers/mfd/sm5714/sm5714-core.c" drivers/mfd/sm5714-core.c
install -D -m 0644 "$ROOT/ports/linux-6.18/include/linux/mfd/sm5714.h" include/linux/mfd/sm5714.h

python3 - <<'PY'
from pathlib import Path

def insert_before(path, marker, block, symbol):
    p = Path(path)
    data = p.read_text()
    if symbol not in data:
        pos = data.rfind(marker)
        if pos < 0:
            # Some upstream Kconfig files are sourced without an endmenu.
            # A top-level config fragment at EOF is valid in that case.
            data = data.rstrip() + "\\n\\n" + block.lstrip() + "\\n"
        else:
            data = data[:pos] + block + data[pos:]
        p.write_text(data)

def append_once(path, line):
    p = Path(path)
    data = p.read_text()
    if line not in data:
        p.write_text(data.rstrip() + "\n\n" + line + "\n")

insert_before(
    "drivers/mfd/Kconfig", "\nendmenu",
    """\nconfig MFD_SM5714
\ttristate "Silicon Mitus SM5714 multifunction charger"
\tdepends on I2C && GPIOLIB
\tselect MFD_CORE
\tselect REGMAP_I2C
\tselect IRQ_DOMAIN
\thelp
\t  Support the SM5714 charger/MUIC multifunction device with a shared
\t  active-low interrupt and nested child IRQs.
\n""",
    "config MFD_SM5714")
append_once("drivers/mfd/Makefile",
            "obj-$(CONFIG_MFD_SM5714) += sm5714-core.o")

insert_before(
    "drivers/power/supply/Kconfig", "endif # POWER_SUPPLY",
    """\nconfig CHARGER_SM5714
\ttristate "Silicon Mitus SM5714 charger status"
\tdepends on MFD_SM5714 && POWER_SUPPLY
\thelp
\t  Read-only charger status and interrupt reporting for the SM5714.
\t  Charging policy and register programming are intentionally not
\t  enabled by this initial port.
\n""",
    "config CHARGER_SM5714")
append_once("drivers/power/supply/Makefile",
            "obj-$(CONFIG_CHARGER_SM5714) += sm5714_charger.o")

fg = """\nconfig BATTERY_SM5714
\ttristate "Silicon Mitus SM5714 fuel gauge"
\tdepends on MFD_SM5714 && POWER_SUPPLY && IIO
\thelp
\t  Read-only fuel-gauge support for the Silicon Mitus SM5714.
\t  Exposes battery status, capacity, voltage, current and temperature.
\t  The fuel gauge is an MFD child and shares the parent-owned regmap
\t  for the 0x71 function; do not create a second I2C client.
\n"""
insert_before(
    "drivers/power/supply/Kconfig", "endif # POWER_SUPPLY",
    fg, "config BATTERY_SM5714")
append_once("drivers/power/supply/Makefile",
            "obj-$(CONFIG_BATTERY_SM5714) += sm5714_fuel_gauge.o")

for path, symbol in [
    ("drivers/mfd/Kconfig", "config MFD_SM5714"),
    ("drivers/power/supply/Kconfig", "config CHARGER_SM5714"),
    ("drivers/power/supply/Kconfig", "config BATTERY_SM5714"),
    ("drivers/mfd/Makefile", "obj-$(CONFIG_MFD_SM5714)"),
    ("drivers/power/supply/Makefile", "obj-$(CONFIG_CHARGER_SM5714)"),
    ("drivers/power/supply/Makefile", "obj-$(CONFIG_BATTERY_SM5714)"),
]:
    if symbol not in Path(path).read_text():
        raise SystemExit(f"integration missing: {symbol}")

print("SM5714 MFD, nested IRQ, charger status and FG sources integrated.")
print("No build or test was run by this script.")
PY
