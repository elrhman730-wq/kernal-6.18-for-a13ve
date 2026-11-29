#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:-$ROOT/linux}"
SRC="$ROOT/ports/linux-6.18/sound/soc/codecs/aw882308.c"
DST="$KERNEL/sound/soc/codecs"
test -f "$KERNEL/Makefile"
test -f "$DST/Kconfig"
test -f "$DST/Makefile"
install -m 0644 "$SRC" "$DST/aw882308.c"
python3 - "$KERNEL" <<'PY'
from pathlib import Path
import sys
root = Path(sys.argv[1])
kconfig = root / "sound/soc/codecs/Kconfig"
makefile = root / "sound/soc/codecs/Makefile"
k = kconfig.read_text()
m = makefile.read_text()
config = """config SND_SOC_AW882308
	tristate "Awinic 0x2308 speaker amplifier"
	depends on I2C
	select REGMAP_I2C
	help
	  Bring-up ASoC driver for Awinic AW88230 (product ID 0x2308).
	  The driver has no speaker-protection calibration; it caps output
	  attenuation and optionally loads an OEM register table from firmware.
"""
if "config SND_SOC_AW882308" not in k:
    marker = "config SND_SOC_AW88395_LIB"
    pos = k.find(marker)
    if pos < 0:
        raise SystemExit("ASoC codec Kconfig insertion point missing")
    kconfig.write_text(k[:pos] + config + "\n" + k[pos:])
make_line = "snd-soc-aw882308-y := aw882308.o\n"
obj_line = "obj-$(CONFIG_SND_SOC_AW882308) += snd-soc-aw882308.o\n"
if make_line not in m:
    marker = "snd-soc-aw88081-y := aw88081.o"
    pos = m.find(marker)
    if pos < 0:
        raise SystemExit("ASoC codec Makefile insertion point missing")
    end = m.find("\n", pos) + 1
    m = m[:end] + make_line + m[end:]
if obj_line not in m:
    marker = "obj-$(CONFIG_SND_SOC_AW88081)"
    pos = m.find(marker)
    if pos < 0:
        raise SystemExit("ASoC codec object insertion point missing")
    end = m.find("\n", pos) + 1
    m = m[:end] + obj_line + m[end:]
makefile.write_text(m)
print("AW88230 ASoC Kconfig/Kbuild integration installed.")
PY
