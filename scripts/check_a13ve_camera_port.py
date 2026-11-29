#!/usr/bin/env python3
"""Static checks for the A13VE S5KJN1 and GC02M1 V4L2 candidates."""
from pathlib import Path
import re
import sys
root = Path(__file__).resolve().parents[1]
s5 = (root / "ports/linux-6.18/drivers/media/i2c/s5kjn1.c").read_text(errors="replace")
gc = (root / "ports/linux-6.18/drivers/media/i2c/gc02m1.c").read_text(errors="replace")
v5 = (root / "ports/linux-6.18/vendor/mtk-camera/sensors/s5kjn1/s5kjn1mipiraw_Sensor.c").read_text(errors="replace")
vg = (root / "ports/linux-6.18/vendor/mtk-camera/sensors/gc02m1/gc02m1mipiraw_Sensor.c").read_text(errors="replace")
s5v = (root / "ports/linux-6.18/drivers/media/i2c/s5kjn1.c").read_text(errors="replace")
gcv = (root / "ports/linux-6.18/drivers/media/i2c/gc02m1.c").read_text(errors="replace")
power = (root / "ports/linux-6.18/vendor/mtk-camera/platform/imgsensor_cfg_table.c").read_text(errors="replace")
checks = {
    "S5KJN1 V4L2 CCI driver checks sensor ID": "S5KJN1_CHIP_ID" in s5 and "0x38e1" in s5,
    "S5KJN1 V4L2 subdevice implementation present": "v4l2_subdev" in s5 and "v4l2_ctrl_handler" in s5,
    "GC02M1 V4L2 CCI driver checks sensor ID": "GC02M1_CHIP_ID" in gc and "0x02e0" in gc,
    "GC02M1 V4L2 subdevice implementation present": "v4l2_subdev" in gc and "v4l2_ctrl_handler" in gc,
    "A13VE S5KJN1 vendor source retained for mode comparison": "imgsensor_info" in v5 and "SENSOR_FEATURE" in v5,
    "A13VE GC02M1 vendor source retained for mode comparison": "imgsensor_info" in vg and "SENSOR_FEATURE" in vg,
    "S5KJN1 uses A13VE 26MHz MCLK and 721.5MHz link": "S5KJN1_MCLK_FREQ_26MHZ" in s5v and "721500000ULL" in s5v and bool(re.search(r"#define\s+S5KJN1_DATA_LANES\s+4", s5v)),
    "S5KJN1 modes match A13VE 4080x3060 and 8160x6120": ".width = 4080" in s5v and ".height = 3060" in s5v and ".width = 8160" in s5v and ".height = 6120" in s5v,
    "S5KJN1 uses A13VE 4.19 register setfiles and rail order": "CCI_REG16(0x0710), 0x0200" in s5v and "DOVDD, DVDD, AFVDD, AVDD" in s5v,
    "GC02M1 uses A13VE 26MHz MCLK and 67.6MHz pixel rate": "26 * HZ_PER_MHZ" in gcv and "67600000LL" in gcv and "338000000LL" in gcv,
    "GC02M1 includes A13VE DVDD rail and 10x gain limit": '"dvdd"' in gcv and "(10 * 1024)" in gcv and "{ 4148, 6 }" in gcv and "{ 5696, 9 }" in gcv,
    "GC02M1 uses A13VE register setfile and power order": "CCI_REG8(0xfc), 0x01" in gcv and "DOVDD, DVDD, AVDD" in gcv,
    "A13VE power sequence records S5KJN1 and GC02M1 rails": "SENSOR_DRVNAME_S5KJN1_MIPI_RAW" in power and "SENSOR_DRVNAME_GC02M1_MIPI_RAW" in power and "Vol_1050" in power,
}
failed = [k for k,v in checks.items() if not v]
for k,v in checks.items():
    print(f"{'PASS' if v else 'FAIL'}: {k}")
print(f"RESULT: {len(checks)-len(failed)}/{len(checks)} camera source checks passed")
if failed:
    sys.exit(1)
print("LIMIT: the candidate V4L2 mode tables are not yet reconciled to A13VE clocks, lanes, regulators, OTP or MT6768 CSI/ISP.")
