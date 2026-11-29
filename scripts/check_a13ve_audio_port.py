#!/usr/bin/env python3
"""Static checks for the A13VE Awinic AW88230 codec candidate."""
from pathlib import Path
import re
import sys
root = Path(__file__).resolve().parents[1]
src = (root / "ports/linux-6.18/sound/soc/codecs/aw882308.c").read_text(errors="replace")
dts = (root / "reference/4.19.325/arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_common.dtsi").read_text(errors="replace")
mt6768 = (root / "ports/linux-6.18/vendor/mtk-audio/mt6768/mt6768-afe-pcm.c").read_text(errors="replace")
machine = (root / "ports/linux-6.18/vendor/mtk-audio/mt6768/mt6768-mt6358.c").read_text(errors="replace")
spk = (root / "ports/linux-6.18/vendor/mtk-audio/common/mtk-sp-spk-amp.c").read_text(errors="replace")
spkh = (root / "ports/linux-6.18/vendor/mtk-audio/common/mtk-sp-spk-amp.h").read_text(errors="replace")
checks = {
    "AW88230 product ID is checked": bool(re.search(r"#define\s+AW_CHIP_ID\s+0x2308", src)),
    "I2C regmap uses 8-bit register and 16-bit big-endian values": ".reg_bits = 8" in src and ".val_bits = 16" in src and "REGMAP_ENDIAN_BIG" in src,
    "ASoC DAI exposes playback operations": ".hw_params = aw882308_hw_params" in src and ".mute_stream = aw882308_mute" in src,
    "unmute is synchronized to CPU DAI trigger": ".mute_unmute_on_trigger = 1" in src,
    "volume attenuation has a nonzero safety floor": "min_atten = 320" in src and "AW_MUTE_VOL - min_atten" in src,
    "firmware profile loading is optional and fail-safe": "firmware_request_nowarn" in src and "no %s, running on register defaults" in src,
    "legacy A13VE compatible is matched": '"mediatek,speaker_amp"' in src,
    "A13VE source DTS identifies AW88230 at I2C6 address 0x34": "aw88230_amp: aw88230_amp@34" in dts and "reg = <0x34>" in dts and "sound-dai = <&aw88230_amp>" in dts,
    "MT6768 AFE PCM and MT6358 machine sources are staged": "mtk_mcdi_governor_hint.h" in mt6768 and "snd_soc_of_get_dai_link_codecs" in machine,
    "MT6768 speaker helper routes AW882308 DAI through DT": "MTK_SPK_AWINIC_AW882308" in spk and "aw882308-aif" in src and "MTK_SPK_AWINIC_AW882308_STR" in spkh,
    "generic speaker_amp I2C helper does not steal AW882308 node": "#ifndef CONFIG_SND_SOC_AW882308" in spk and '"mediatek,speaker_amp"' not in spk.split("mtk_spk_match_table[]",1)[1].split("};",1)[0],
}
failed = [k for k,v in checks.items() if not v]
for k,v in checks.items():
    print(f"{'PASS' if v else 'FAIL'}: {k}")
print(f"RESULT: {len(checks)-len(failed)}/{len(checks)} AW88230 source checks passed")
if failed:
    sys.exit(1)
print("LIMIT: compile/probe/audio routing and OEM ACF firmware are not yet validated.")
