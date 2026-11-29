#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:?kernel source directory required}"
SRC="$ROOT/ports/linux-6.18/vendor/mtk-audio"
DST="$KERNEL/sound/soc/mediatek/mt6768"
mkdir -p "$DST/common_vendor" "$DST/vendor_headers"
test -f "$KERNEL/sound/soc/mediatek/Kconfig"
test -f "$KERNEL/sound/soc/mediatek/Makefile"
# Keep the vendor AFE ABI internally consistent: the MT6768 platform sources
# require the matching 4.19 base-afe structures, not the newer upstream ABI.
find "$SRC/mt6768" -maxdepth 1 -type f ! -name Makefile -exec install -m 0644 {} "$DST/" \;
find "$SRC/common" -maxdepth 1 -type f ! -name Makefile -exec install -m 0644 {} "$DST/common_vendor/" \;
find "$SRC/audio_dsp" "$SRC/scp_spk" "$SRC/include" -maxdepth 1 -type f -exec install -m 0644 {} "$DST/vendor_headers/" \;
install -m 0644 "$ROOT/ports/linux-6.18/sound/soc/mediatek/mt6768/Kconfig" "$DST/Kconfig"
install -m 0644 "$ROOT/ports/linux-6.18/sound/soc/mediatek/mt6768/Makefile" "$DST/Makefile"
install -m 0644 "$ROOT/ports/linux-6.18/sound/soc/mediatek/mt6768/common_vendor/Makefile" "$DST/common_vendor/Makefile"
python3 - "$KERNEL" "$DST" <<'PY'
from pathlib import Path
import sys
root, dst = Path(sys.argv[1]), Path(sys.argv[2])
for p in list(dst.glob("*.c")) + list(dst.glob("*.h")):
    s = p.read_text(errors="replace")
    s = s.replace('"../common/', '"common_vendor/')
    s = s.replace('"../audio_dsp/', '"vendor_headers/')
    s = s.replace('"../scp_spk/', '"vendor_headers/')
    s = s.replace('"../include/', '"vendor_headers/')
    p.write_text(s)
mk = dst / "common_vendor/Makefile"
m = mk.read_text()
for line in ("obj-y += mtk-afe-platform-driver.o\n", "obj-y += mtk-afe-fe-dai.o\n"):
    if line not in m:
        m += line
mk.write_text(m)
kp = root / "sound/soc/mediatek/Kconfig"
mp = root / "sound/soc/mediatek/Makefile"
k, m = kp.read_text(), mp.read_text()
source = 'source "sound/soc/mediatek/mt6768/Kconfig"'
if source not in k:
    kp.write_text(k.rstrip() + "\n\n" + source + "\n")
entry = "obj-$(CONFIG_SND_SOC_MT6768) += mt6768/"
if entry not in m:
    mp.write_text(m.rstrip() + "\n" + entry + "\n")
print("MT6768 vendor AFE sources and matching base ABI integrated.")
PY
