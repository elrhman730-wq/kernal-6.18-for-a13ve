#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:-$ROOT/linux}"
SRC="$ROOT/ports/linux-6.18/drivers/input/touchscreen/novatek/nt36523_spi"
DST="$KERNEL/drivers/input/touchscreen/novatek/nt36523_spi"

test -f "$KERNEL/Makefile"
test -f "$KERNEL/drivers/input/touchscreen/Kconfig"
test -f "$KERNEL/drivers/input/touchscreen/Makefile"
mkdir -p "$DST"
install -m 0644 "$SRC"/nt36xxx* "$DST/"
install -m 0644 "$SRC"/Kconfig "$SRC"/Makefile "$DST/"

python3 - "$KERNEL" <<'PY'
from pathlib import Path
import sys
root = Path(sys.argv[1])

kconfig = root / "drivers/input/touchscreen/Kconfig"
data = kconfig.read_text()
block = """
config TOUCHSCREEN_NOVATEK_NT36523_SPI
	tristate "Novatek NT36523 SPI touchscreen (A13VE)"
	depends on SPI && INPUT && INPUT_MT && OF && GPIOLIB
	depends on REGULATOR && FW_LOADER && PROC_FS
	help
	  Upstream SPI/input port of the Samsung Galaxy A13 VE Novatek
	  NT36523 touchscreen controller. Samsung sec_input diagnostics
	  are excluded; standard input events and firmware loading remain.
"""
if "config TOUCHSCREEN_NOVATEK_NT36523_SPI" not in data:
    pos = data.rfind("\nendmenu")
    if pos < 0:
        raise SystemExit("touchscreen Kconfig endmenu not found")
    kconfig.write_text(data[:pos] + block + data[pos:])

makefile = root / "drivers/input/touchscreen/Makefile"
data = makefile.read_text()
line = "obj-$(CONFIG_TOUCHSCREEN_NOVATEK_NT36523_SPI) += novatek/nt36523_spi/\n"
if line not in data:
    makefile.write_text(data.rstrip() + "\n" + line)

for path, token in [
    (kconfig, "config TOUCHSCREEN_NOVATEK_NT36523_SPI"),
    (makefile, "novatek/nt36523_spi/"),
    (root / "drivers/input/touchscreen/novatek/nt36523_spi/Makefile", "nt36xxx_linux_compat.o"),
]:
    if token not in path.read_text():
        raise SystemExit(f"touchscreen integration missing: {token}")
print("NT36523 upstream Kconfig/Kbuild integration staged.")
PY
