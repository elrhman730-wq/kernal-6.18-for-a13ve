#!/usr/bin/env python3
"""Static checks for the A13VE Awinic AW88230 codec candidate."""
from pathlib import Path
import re
import sys
root = Path(__file__).resolve().parents[1]
src = (root / "ports/linux-6.18/sound/soc/codecs/aw882308.c").read_text(errors="replace")
dts = (root / "reference/4.19.325/arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_common.dtsi").read_text(errors="replace")
checks = {
    "AW88230 product ID is checked": bool(re.search(r"#define\\s+AW_CHIP_ID\\s+0x2308", src)),
    "I2C regmap uses 8-bit register and 16-bit big-endian values": ".reg_bits = 8" in src and ".val_bits = 16" in src and "REGMAP_ENDIAN_BIG" in src,
    "ASoC DAI exposes playback operations": ".hw_params = aw882308_hw_params" in src and ".mute_stream = aw882308_mute" in src,
    "unmute is synchronized to CPU DAI trigger": ".mute_unmute_on_trigger = 1" in src,
    "volume attenuation has a nonzero safety floor": "min_atten = 320" in src and "AW_MUTE_VOL - min_atten" in src,
    "firmware profile loading is optional and fail-safe": "firmware_request_nowarn" in src and "no %s, running on register defaults" in src,
    "legacy A13VE compatible is matched": '"mediatek,speaker_amp"' in src,
    "A13VE source DTS identifies AW88230 at I2C 0x34": "aw88230_amp: aw88230_amp@34" in dts and "reg = <0x34>" in dts,
}
failed = [k for k,v in checks.items() if not v]
for k,v in checks.items():
    print(f"{'PASS' if v else 'FAIL'}: {k}")
print(f"RESULT: {len(checks)-len(failed)}/{len(checks)} AW88230 source checks passed")
if failed:
    sys.exit(1)
print("LIMIT: compile/probe/audio routing and OEM ACF firmware are not yet validated.")
