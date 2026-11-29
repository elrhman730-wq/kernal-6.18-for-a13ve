#!/usr/bin/env python3
"""Static source checks for A13VE NT36672C panel and KTZ8864 bias control."""
from pathlib import Path
import sys
root = Path(__file__).resolve().parents[1]
src = (root / "porting/display/panel-samsung-a13ve-nt36672c.c").read_text(errors="replace")
params = (root / "porting/display/panel-samsung-a13ve-nt36672c-param.h").read_text(errors="replace")
checks = {
    "panel is a MIPI-DSI DRM panel": "mipi_dsi_driver" in src and "drm_panel" in src,
    "panel attaches to DSI host": "mipi_dsi_attach" in src,
    "panel supports A13VE native resolution": "1080" in src and "2408" in src,
    "KTZ8864 bias client is resolved from firmware node": "of_find_i2c_device_by_node" in src,
    "KTZ8864 bias registers are programmed": "KTZ8864_INIT" in src and "0x09" in params and "0x0C" in params and "i2c_smbus_write_byte_data" in src,
    "panel power sequence uses regulator framework": "regulator_enable" in src and "regulator_disable" in src,
    "panel init command table exists": "struct lcd_seq_info" in params and "LCD_SEQ_INIT_1" in src,
}
failed = [k for k,v in checks.items() if not v]
for k,v in checks.items():
    print(f"{'PASS' if v else 'FAIL'}: {k}")
print(f"RESULT: {len(checks)-len(failed)}/{len(checks)} panel source checks passed")
if failed:
    sys.exit(1)
print("LIMIT: DSI host, panel power GPIOs, bias IC address and display runtime are not yet validated.")
