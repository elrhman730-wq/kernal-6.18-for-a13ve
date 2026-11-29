#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:-$ROOT/linux}"
SRC="$ROOT/ports/linux-6.18/drivers/media/i2c"
DST="$KERNEL/drivers/media/i2c"
test -f "$KERNEL/Makefile"
test -f "$DST/Kconfig"
test -f "$DST/Makefile"
install -m 0644 "$SRC/s5kjn1.c" "$DST/s5kjn1.c"
install -m 0644 "$SRC/gc02m1.c" "$DST/gc02m1.c"
python3 - "$KERNEL" <<'PY'
from pathlib import Path
import sys
root = Path(sys.argv[1])
kpath = root / "drivers/media/i2c/Kconfig"
mpath = root / "drivers/media/i2c/Makefile"
k = kpath.read_text()
m = mpath.read_text()
block = """
config VIDEO_S5KJN1
	tristate "Samsung S5KJN1 image sensor support"
	depends on OF && GPIOLIB
	select V4L2_CCI_I2C
	help
	  V4L2 I2C subdevice driver for the Samsung S5KJN1 image sensor.

config VIDEO_GC02M1
	tristate "GalaxyCore GC02M1 image sensor support"
	depends on OF && GPIOLIB
	select V4L2_CCI_I2C
	help
	  V4L2 I2C subdevice driver for the GalaxyCore GC02M1 image sensor.
"""
if "config VIDEO_S5KJN1" not in k:
    marker = "config VIDEO_GC0308"
    pos = k.find(marker)
    if pos < 0:
        raise SystemExit("media I2C Kconfig insertion point missing")
    kpath.write_text(k[:pos] + block + "\n" + k[pos:])
for line, marker in [
    ("obj-$(CONFIG_VIDEO_S5KJN1) += s5kjn1.o\n", "obj-$(CONFIG_VIDEO_GC0308)"),
    ("obj-$(CONFIG_VIDEO_GC02M1) += gc02m1.o\n", "obj-$(CONFIG_VIDEO_GC0308)"),
]:
    if line not in m:
        pos = m.find(marker)
        if pos < 0:
            raise SystemExit("media I2C Makefile insertion point missing")
        end = m.find("\n", pos) + 1
        m = m[:end] + line + m[end:]
mpath.write_text(m)
print("S5KJN1 and GC02M1 V4L2 Kconfig/Kbuild integration installed.")
PY
