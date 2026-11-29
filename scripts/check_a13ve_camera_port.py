#!/usr/bin/env python3
"""Static checks for the A13VE S5KJN1 and GC02M1 V4L2 candidates."""
from pathlib import Path
import sys
root = Path(__file__).resolve().parents[1]
s5 = (root / "ports/linux-6.18/drivers/media/i2c/s5kjn1.c").read_text(errors="replace")
gc = (root / "ports/linux-6.18/drivers/media/i2c/gc02m1.c").read_text(errors="replace")
v5 = (root / "ports/linux-6.18/vendor/mtk-camera/sensors/s5kjn1/s5kjn1mipiraw_Sensor.c").read_text(errors="replace")
vg = (root / "ports/linux-6.18/vendor/mtk-camera/sensors/gc02m1/gc02m1mipiraw_Sensor.c").read_text(errors="replace")
checks = {
    "S5KJN1 V4L2 CCI driver checks sensor ID": "S5KJN1_CHIP_ID" in s5 and "0x38e1" in s5,
    "S5KJN1 V4L2 subdevice implementation present": "v4l2_subdev" in s5 and "v4l2_ctrl_handler" in s5,
    "GC02M1 V4L2 CCI driver checks sensor ID": "GC02M1_CHIP_ID" in gc and "0x02e0" in gc,
    "GC02M1 V4L2 subdevice implementation present": "v4l2_subdev" in gc and "v4l2_ctrl_handler" in gc,
    "A13VE S5KJN1 vendor source retained for mode comparison": "imgsensor_info" in v5 and "SENSOR_FEATURE" in v5,
    "A13VE GC02M1 vendor source retained for mode comparison": "imgsensor_info" in vg and "SENSOR_FEATURE" in vg,
}
failed = [k for k,v in checks.items() if not v]
for k,v in checks.items():
    print(f"{'PASS' if v else 'FAIL'}: {k}")
print(f"RESULT: {len(checks)-len(failed)}/{len(checks)} camera source checks passed")
if failed:
    sys.exit(1)
print("LIMIT: the candidate V4L2 mode tables are not yet reconciled to A13VE clocks, lanes, regulators, OTP or MT6768 CSI/ISP.")
