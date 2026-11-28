#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:-$ROOT/linux}"
PANEL_DIR="$KERNEL/drivers/gpu/drm/panel"

test -f "$KERNEL/Makefile"
test -f "$PANEL_DIR/Kconfig"
test -f "$PANEL_DIR/Makefile"

install -m 0644 "$ROOT/porting/display/panel-samsung-a13ve-nt36672c.c" \
  "$PANEL_DIR/panel-samsung-a13ve-nt36672c.c"
install -m 0644 "$ROOT/porting/display/panel-samsung-a13ve-nt36672c-param.h" \
  "$PANEL_DIR/panel-samsung-a13ve-nt36672c-param.h"

if ! grep -q '^config DRM_PANEL_SAMSUNG_A13VE_NT36672C$' "$PANEL_DIR/Kconfig"; then
  cat >> "$PANEL_DIR/Kconfig" <<'EOF'

config DRM_PANEL_SAMSUNG_A13VE_NT36672C
	tristate "Samsung Galaxy A13 VE CSOT NT36672C panel"
	depends on OF
	depends on DRM_MIPI_DSI
	depends on BACKLIGHT_CLASS_DEVICE
	depends on REGULATOR
	depends on I2C
	help
	  DRM panel driver for the Samsung Galaxy A13 VE CSOT NT36672C
	  1080x2408 MIPI-DSI panel. The device tree must provide vddi,
	  vsp, vsn, reset-gpios and a bias-controller phandle to the
	  KTZ8864 I2C client.
EOF
fi

if ! grep -q 'panel-samsung-a13ve-nt36672c.o' "$PANEL_DIR/Makefile"; then
  printf '\nobj-$(CONFIG_DRM_PANEL_SAMSUNG_A13VE_NT36672C) += panel-samsung-a13ve-nt36672c.o\n' >> "$PANEL_DIR/Makefile"
fi

echo "A13VE NT36672C panel source staged into $PANEL_DIR"
