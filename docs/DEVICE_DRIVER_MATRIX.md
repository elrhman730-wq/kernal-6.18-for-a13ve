# Samsung Galaxy A13VE (SM-A137F) — Linux 6.18 driver migration matrix

Reference source: `AlfCraft07/android_kernel_samsung_mt6768-k419`
branch `legion-mt6768`, vendor kernel 4.19.325.
Reference configuration: `arch/arm64/configs/a13ve_defconfig`.
Reference board DTS: `arch/arm64/boot/dts/mediatek/a13ve/a13ve_eur_open_w00_r00.dts`.

This file separates **hardware/source evidence**, **reference snapshots**, and
**Linux 6.18 integration status**. A file copied under
`reference/4.19.325/device-drivers/` is archival source only; it is not
compiled into the 6.18 kernel and is not claimed to be API-compatible.

## Display and touch

| Block | 4.19 evidence | Linux 6.18 status |
|---|---|---|
| LCD panel CSOT | Vendor LCM source `a13ve_nt36672c_csot.c` and parameter header | DRM/MIPI-DSI candidate exists; panel object compiles in CI. DTB integration and real panel validation pending |
| LCD panel BOE | Vendor LCM source `a13ve_hx83112f_boe.c` and parameter header | Separate variant not ported |
| Touch controller | DTS node `compatible = "novatek,NVT-ts-spi"`; controller family NT36523, SPI, IRQ GPIO 10, reset GPIO 4 | Vendor source snapshot preserved under `device-drivers/drivers/input/touchscreen/novatek/nt36523_spi/`; no 6.18 port yet |
| CSOT touch firmware | Vendor DTS firmware name `tsp_novatek/nt36672_a13ve_csot.bin`; LCD ID `0x4bf240` | Firmware asset not yet staged; this firmware name does not make the touch IC an NT36672C |
| BOE touch controller | DTS node `compatible = "himax,hxcommon"`; HX83112 family; firmware `tsp_himax/hx83112f_boe_a13ve.bin`; LCD ID `0x4b6230` | Vendor HX83xxx SPI source snapshot preserved; no 6.18 port yet |

**Important distinction:** NT36672C and HX83112F are used as display/module
variant names in the Samsung LCM source and in the touchscreen firmware /
panel-identification data. The Novatek touchscreen bus node itself is NT36523
(`novatek,NVT-ts-spi`). Do not bind the LCD panel driver as the SPI touch
controller or vice versa.


**Important upstream gaps found in the pinned 6.18 tree:** the MediaTek DRM DSI host match table does not contain MT6768, and the MT65xx SPI host match table does not contain MT6768. Therefore the panel object compile does not mean the display can work, and the generic Novatek/Himax SPI touchscreen drivers cannot be brought up until the MT6768 DSI/SPI host paths are ported or proven compatible.

## Camera

The A13VE defconfig selects these five camera names:

| Sensor name | Vendor source evidence | Migration status |
|---|---|---|
| `s5kjn1_mipi_raw` | Full sensor source, header and setfile | Snapshot partially preserved; no upstream V4L2 port |
| `gc02m1_mipi_raw` | Full sensor source/header/setfile present in vendor tree | Snapshot preserved; no upstream V4L2 port |
| `s5k4hayxf_mipi_raw` | Vendor directory contains dummy source only | Not a functional sensor driver in this source |
| `gc5035u_mipi_raw` | Vendor directory contains dummy source only | Not a functional sensor driver in this source |
| `gc02m1b_mipi_raw` | Vendor directory contains dummy source only | Not a functional sensor driver in this source |

The selected project is `aav_v13ve`. Its MediaTek imgsensor framework,
camera hardware abstraction, clock/regulator/GPIO sequences and ISP pipeline
are vendor-specific. Copying sensor C files alone cannot make camera work on
upstream Linux; each sensor needs a V4L2 subdevice driver and a compatible
MT6768 camera/CSI/ISP pipeline.

## Connectivity, audio, power and sensors

| Block | 4.19 evidence | 6.18 work required |
|---|---|---|
| SoC | MT6768; vendor defconfig selects `CONFIG_MTK_PLATFORM="mt6768"` | Upstream MT6768 clocks, pinctrl, IOMMU, SMI, CMDQ, MMSYS and thermal blocks are selected for build; complete board DTS and runtime integration remain pending |
| I2C | Vendor board has MT6768 I2C buses for PMIC, sensors and KTZ8864 | Upstream `I2C_MT65XX` has an exact `mediatek,mt6768-i2c` match; selected for build, bus/pinctrl DTS pending |
| eMMC / SD / SDIO | Vendor board uses MTK MSDC storage controller | Upstream `MMC_MTK` has an exact `mediatek,mt6768-mmc` match; selected for build, storage node/tuning/regulators pending |
| RTC | MT6358 PMIC RTC | Upstream `RTC_DRV_MT6397` has `mediatek,mt6358-rtc` match; selected for build, PMIC IRQ wiring pending |
| PMIC | MT6358 selected in defconfig | Use pinned upstream MT6358 MFD/regulator/RTC drivers (MFD_MT6397, REGULATOR_MT6358, RTC_DRV_MT6397); downstream PMIC misc API bundle is archival only. Verify A13VE rails/IRQ wiring |
| Charger / fuel gauge | SM5714 MFD, USB-PD and fuel-gauge references in DTS; charger node is marked disabled in the captured DTS | Read-only SM5714 fuel-gauge Linux 6.18 driver and Kconfig/Kbuild integration added but uncompiled; standalone FG node intentionally disabled due legacy MFD dummy-client address conflict. MFD parent, multi-bank IRQ domain and charger power_supply port remain unimplemented; MUIC/AFC/PD remain unported |
| Wi-Fi / Bluetooth / GPS | MediaTek CONNSYS 6768, MT6631 family selections in defconfig | Confirm exact RF/firmware interface and upstream support; proprietary vendor stack is not a drop-in Linux 6.18 driver |
| Audio | MT6768 + MT6358 ASoC, Samsung audio, AW882xx smart amplifier | Map codecs, DAI links, DSP/AFE, amplifier I2C and speaker routing to upstream ASoC |
| Sensor hub | Samsung/MediaTek MT6769T SHUB references and 1.8 V sensor supply | Identify actual sensors and SCP/SHUB protocol; no board support port yet |
| GPU | Vendor config says Mali Valhall r32p1 | Integrate supported upstream Panfrost/Panthor path only if exact GPU IP and firmware are supported; vendor binary stack is separate |
| Fingerprint | Vendor config selects GF318M | Identify exact module and bus/GPIO; no port yet |
| USB / Type-C | MTK USB dual-role and SM5714 USB-PD references | Verify controller/PHY/role-switch/PD topology and upstream bindings |
| Flashlight | MTK flashlight + SM5714 flashlight selections | Identify actual LED driver and wire to LED class framework |
| Thermal / DVFS | MTK thermal, PBM, power throttling and scheduler extensions | Rebuild with upstream thermal/OPP/cpufreq/ devfreq frameworks and validated cooling maps |

## Current validated state

- Linux 6.18 source is pinned in the CI workflow.
- The NT36672C candidate panel source is staged and its object compiled
  successfully in the latest completed integration run before the DTB step.
- The current CI failure was in the DTB target invocation, not in the panel
  compilation. The workflow was changed to use the supported `dtbs` target;
  the new run must complete before claiming DTB success.
- Reference Novatek NT36523 and Himax HX83112 touchscreen source snapshots are
  present under `reference/4.19.325/device-drivers/`.
- Camera sensor and touch source snapshots are archival; none of these vendor
  drivers is yet integrated into the 6.18 active source tree.
- The current `mt6768-samsung-a13ve.dts` is intentionally a conservative
  skeleton. It is not a complete A13VE board DTS and must not be flashed.

## Porting order / release gates

1. Complete SoC base DTS and boot-critical regulators, clocks, pinctrl,
   storage, UART, interrupt controller, PMIC and power domains.
2. Bring up display host + CSOT/BOE panel variants and correct KTZ8864 bias
   support; validate live panel ID before enabling one variant.
3. Port SPI touch variants separately (NT36523 Novatek and HX83112F Himax),
   including firmware delivery, IRQ/reset/pinctrl and suspend/resume.
4. Port battery/charger/USB-PD and thermal monitoring.
5. Port Wi-Fi/BT/GPS, audio, sensors/fingerprint and camera pipeline.
6. Run full kernel build, DT schema checks, boot tests, suspend/resume,
   peripheral tests and recovery validation.

**No flashable kernel/AnyKernel package is acceptable until the complete board
DTS and boot-critical drivers build and the kernel has been validated on the
actual SM-A137F hardware.**
