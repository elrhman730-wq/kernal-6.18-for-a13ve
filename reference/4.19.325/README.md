# A13VE 4.19.325 source snapshot

This directory contains verbatim reference inputs fetched from
[AlfCraft07/android_kernel_samsung_mt6768-k419](https://github.com/AlfCraft07/android_kernel_samsung_mt6768-k419) branch `legion-mt6768`.

Pinned source commit: `27c5f42442b993197b3a52a1a549d245da68d8b0`
Kernel version: Linux 4.19.325 (confirmed by the repository's a13ve_defconfig header).

These files are forensic reference material only. They are NOT Linux 6.18
DTS files and must not be copied into the mainline tree unchanged. Each node
must be translated against the exact Linux 6.18 binding, driver, clock,
regulator, pinctrl and interrupt implementation. The active panel variant,
memory map, DTBO selection and bootloader handoff still require live-device
evidence.

Original path and blob SHA:
- `arch/arm64/boot/dts/mediatek/a13ve/a13ve_eur_open_w00_r00.dts` — `97e9fcf044ed3961bce456d7199287660cbbf408`
- `arch/arm64/boot/dts/mediatek/a13ve/mt6769t.a13ve_eur_open.00.dtsi` — `ce3d9911d0a3948e6bc7a619730ca35843a54c23`
- `arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_common.dtsi` — `7666db1cf211a5df5264e1fb390c4083d4e8beec`
- `arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_camera_00.dtsi` — `1a2f4922a69df33a2242d738d750e986514b17f0`
- `arch/arm64/boot/dts/mediatek/a13ve/display_lcd_a13ve_common.dtsi` — `e170ee9fa9ba79160144913e81a9584f6293e53e`
- `arch/arm64/boot/dts/mediatek/Makefile` — `90ba590a84222166e467f9773fe1433ce79f5a86`
- `arch/arm64/configs/a13ve_defconfig` — `0964003638d2f336fd0b1e4369dff73f7b4d7e25`
