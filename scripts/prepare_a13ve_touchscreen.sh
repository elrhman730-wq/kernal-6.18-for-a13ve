#!/usr/bin/env bash
# Integrate the A13VE Novatek NT36523 SPI touchscreen source into Linux 6.18.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:-$ROOT/linux}"
SRC="$ROOT/ports/linux-6.18/drivers/input/touchscreen/novatek/nt36523_spi"
DST="$KERNEL/drivers/input/touchscreen/novatek/nt36523_spi"
test -f "$KERNEL/Makefile"
test -f "$KERNEL/drivers/input/touchscreen/Kconfig"
test -f "$KERNEL/drivers/input/touchscreen/Makefile"
install -d "$DST"
install -m 0644 "$SRC/nt36xxx.c" "$SRC/nt36xxx.h" "$SRC/nt36xxx_mem_map.h" "$SRC/nt36xxx_fw_update.c" "$SRC/nt36xxx_ext_proc.c" "$SRC/nt36xxx_linux_compat.c" "$DST/"
install -m 0644 "$SRC/Kconfig" "$SRC/Makefile" "$DST/"
python3 - "$KERNEL" <<'PY'
from pathlib import Path
import sys
k = Path(sys.argv[1])
d = "drivers/input/touchscreen/novatek/nt36523_spi"
kp = k / "drivers/input/touchscreen/Kconfig"
mp = k / "drivers/input/touchscreen/Makefile"
kdata, mdata = kp.read_text(), mp.read_text()
source = f'source "{d}/Kconfig"'
entry = f'obj-$(CONFIG_TOUCHSCREEN_NOVATEK_NT36523_SPI) += novatek/nt36523_spi/'
if source not in kdata:
    marker = "\nendif"
    pos = kdata.rfind(marker)
    if pos >= 0:
        pos += 1
    if pos < 0:
        raise SystemExit("touchscreen Kconfig insertion marker missing")
    kp.write_text(kdata[:pos] + source + "\n" + kdata[pos:])
if entry not in mdata:
    mp.write_text(mdata.rstrip() + "\n" + entry + "\n")
print("NT36523 Kconfig/Kbuild integration installed.")
PY
