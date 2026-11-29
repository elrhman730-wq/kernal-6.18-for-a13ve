# A13VE AW88230 codec port

- Device-tree evidence: `reference/4.19.325/arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_common.dtsi` declares `aw88230_amp@34`, compatible `mediatek,speaker_amp`, attached to the `sound` graph.
- Linux 6.18 candidate: `ports/linux-6.18/sound/soc/codecs/aw882308.c`, a minimal I2C/regmap ASoC driver for product ID `0x2308`.
- Source provenance: bring-up patch `d86f51c341bc5d780f5db8e4f55d394372a089ce` from `mrlund/linux-omarchy-mobile`, imported via `dianqk/nixos-android-devices` patch series. The port is GPL-2.0-only.
- The driver verifies chip ID before binding, supports 48 kHz playback, and caps output attenuation. It does **not** implement OEM speaker protection or calibration.
- The OEM ACF/register-table firmware is not in this repository. Without the matching file, the driver uses register defaults; successful compilation does not prove safe or audible output.
- The source DTS uses the legacy generic compatible `mediatek,speaker_amp`; the driver accepts it only as a compatibility alias and still rejects a device whose ID is not `0x2308`.
- The MT6768 ASoC CPU-DAI/machine routing is a separate dependency and remains to be ported/validated.
