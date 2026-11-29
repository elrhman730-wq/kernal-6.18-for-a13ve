#!/usr/bin/env bash
# Stage the seven A13VE driver groups into a pinned Linux 6.18 checkout.
# This is an integration step only: it deliberately does not configure or build.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:?usage: $0 <linux-6.18-tree> <pinned-4.19-vendor-tree>}"
VENDOR="${2:?usage: $0 <linux-6.18-tree> <pinned-4.19-vendor-tree>}"
test -f "$KERNEL/Makefile"
test -f "$VENDOR/Makefile"

echo "[1/7] MT6768 ASoC + AW88230"
bash "$ROOT/scripts/prepare_a13ve_audio.sh" "$KERNEL"
bash "$ROOT/scripts/prepare_a13ve_audio_platform.sh" "$KERNEL"

echo "[2/7] Novatek NT36523 SPI touchscreen"
bash "$ROOT/scripts/prepare_a13ve_touchscreen.sh" "$KERNEL"

echo "[3/7] SM5714 MFD/charger/fuel-gauge + MT6358 upstream baseline"
bash "$ROOT/scripts/prepare_a13ve_power.sh" "$KERNEL"
# MT6358 is supplied by the pinned upstream MT6397/MT6358 drivers; do not
# overlay the vendor PMIC implementation on top of the upstream regmap core.

echo "[4/7] KTZ8864 bias + A13VE NT36672C panel / DSI"
bash "$ROOT/scripts/prepare_a13ve_display.sh" "$KERNEL"

echo "[5/7] S5KJN1 + GC02M1 sensor candidates"
bash "$ROOT/scripts/prepare_a13ve_camera.sh" "$KERNEL"
# CSI/ISP receiver, media graph, clocks and board routing are not inferred
# from sensor subdevice drivers and remain a separate fail-closed gate.
python3 "$ROOT/scripts/check_a13ve_csi_isp.py" "$KERNEL"

echo "[6/7] MT6768 Wi-Fi / Bluetooth / GNSS CONSYS"
bash "$ROOT/scripts/prepare_a13ve_connectivity.sh" "$KERNEL" "$VENDOR"

echo "[7/7] DTS and board wiring gate"
if [[ ! -f "$KERNEL/arch/arm64/boot/dts/mediatek/mt6768-a13ve.dts" ]]; then
  echo "BLOCKED: no reviewed Linux 6.18 SM-A137F board DTS overlay is present."
  echo "The 4.19 vendor DTS is retained as reference only; it is not copied as a purported 6.18 DTS."
  exit 2
fi
python3 "$ROOT/tools/audit-a13ve-dts.py" "$KERNEL"

echo "All seven source groups staged. No build, CI, DTB compile, or hardware test was run."
