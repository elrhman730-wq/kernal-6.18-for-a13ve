#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:?kernel source directory required}"
VENDOR="${2:?pinned vendor source directory required}"
test -f "$KERNEL/Makefile"
test -f "$VENDOR/drivers/misc/mediatek/connectivity/Kconfig"
test -f "$VENDOR/drivers/misc/mediatek/connectivity/Makefile"
mkdir -p "$KERNEL/drivers/misc/mediatek/base" "$KERNEL/include/linux"
cp -a "$VENDOR/drivers/misc/mediatek/connectivity" "$KERNEL/drivers/misc/mediatek/"
# Convert MediaTek vendor Kconfig help markers to standard upstream Kconfig syntax.
find "$KERNEL/drivers/misc/mediatek/connectivity" -name Kconfig -type f -exec sed -i 's/^[[:space:]]*---help---/help/' {} +
cp -a "$VENDOR/drivers/misc/mediatek/base/power" "$KERNEL/drivers/misc/mediatek/base/"
cp -a "$VENDOR/drivers/misc/mediatek/include" "$KERNEL/drivers/misc/mediatek/"
for dep in clkbuf/src eccci power_throttling pmic/include; do
  if [ -d "$VENDOR/drivers/misc/mediatek/$dep" ]; then
    mkdir -p "$KERNEL/drivers/misc/mediatek/$(dirname "$dep")"
    cp -a "$VENDOR/drivers/misc/mediatek/$dep" "$KERNEL/drivers/misc/mediatek/$(dirname "$dep")/"
  fi
done
if [ -d "$VENDOR/include/linux/mediatek" ]; then
  mkdir -p "$KERNEL/include/linux/mediatek"
  cp -a "$VENDOR/include/linux/mediatek/." "$KERNEL/include/linux/mediatek/"
fi
cat > "$KERNEL/drivers/misc/mediatek/Kconfig" <<'EOF'
source "drivers/misc/mediatek/connectivity/Kconfig"
EOF
cat > "$KERNEL/drivers/misc/mediatek/Makefile" <<'EOF'
obj-$(CONFIG_MTK_COMBO) += connectivity/
EOF
python3 - "$KERNEL" <<'PY'
from pathlib import Path
import sys
root = Path(sys.argv[1])
kp = root / "drivers/misc/Kconfig"
mp = root / "drivers/misc/Makefile"
k = kp.read_text()
m = mp.read_text()
source = 'source "drivers/misc/mediatek/Kconfig"'
if source not in k:
    pos = k.rfind("endmenu")
    if pos < 0:
        raise SystemExit("drivers/misc/Kconfig endmenu missing")
    kp.write_text(k[:pos] + source + "\n" + k[pos:])
entry = "obj-y += mediatek/"
if entry not in m:
    mp.write_text(m.rstrip() + "\n" + entry + "\n")
print("MT6768 vendor CONSYS/WMT/gen4m tree staged into Linux 6.18.")
PY
