#!/usr/bin/env bash
set -euo pipefail

KERNEL="${1:-$(cd "$(dirname "$0")/.." && pwd)/linux}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$KERNEL"

src="$ROOT/ports/linux-6.18/drivers/power/supply/sm5714_fuel_gauge.c"
dst="drivers/power/supply/sm5714_fuel_gauge.c"
test -s "$src"
install -m 0644 "$src" "$dst"

python3 - <<'PY'
from pathlib import Path

kconfig = Path("drivers/power/supply/Kconfig")
makefile = Path("drivers/power/supply/Makefile")
k = kconfig.read_text()
m = makefile.read_text()

kmarker = "config BATTERY_SM5714"
kblock = """config BATTERY_SM5714
\ttristate "Silicon Mitus SM5714 fuel gauge"
\tdepends on I2C && IIO
\tselect REGMAP_I2C
\thelp
\t  Read-only fuel-gauge support for the Silicon Mitus SM5714.
\t  Exposes battery status, capacity, voltage, current and temperature.
\t  The gauge is a separate I2C function; board DTS must instantiate the
\t  confirmed fuel-gauge address and must not conflict with a legacy
\t  MFD-created dummy I2C client.

"""
if kmarker not in k:
    anchor = "config MACSMC_POWER"
    if anchor not in k:
        raise SystemExit("Kconfig insertion anchor missing")
    k = k.replace(anchor, kblock + anchor, 1)

mmarker = "obj-$(CONFIG_BATTERY_SM5714)"
if mmarker not in m:
    m += "\n# A13VE: Silicon Mitus SM5714 fuel-gauge function\n"
    m += "obj-$(CONFIG_BATTERY_SM5714) += sm5714_fuel_gauge.o\n"

kconfig.write_text(k)
makefile.write_text(m)
PY

echo "SM5714 fuel-gauge source and Kbuild/Kconfig integration staged."
echo "No build or test was run by this script."
