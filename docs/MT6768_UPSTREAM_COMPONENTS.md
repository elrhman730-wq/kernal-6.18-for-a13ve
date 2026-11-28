# MT6768 upstream component enablement and A13VE gaps

Pinned Linux source: `mt6768-mainline/linux`
commit `c75a6bdd2a48359f1f099e5dc26859a4e8a6613d` (Linux 6.18.0).

The build profile in `scripts/configure_a13ve_618.sh` enables the upstream
MT6768 blocks below when their Kconfig dependencies permit it. The profile is
not a claim that every peripheral on the Samsung A13 board is operational.
A driver being present or compiling does not prove the board DT, wiring,
firmware, protocol, or runtime behavior is correct.

## MT6768 upstream blocks selected for build

| Subsystem | Linux 6.18 Kconfig / driver family | Board-level status |
|---|---|---|
| SoC architecture | `ARCH_MEDIATEK` | Enabled for build |
| Clock controller | `COMMON_CLK_MT6768`, MCUSYS, MFGCFG, AUDIOSYS, CAMSYS, IMGSYS, MIPI, MMSYS, VDECSYS, VENCSYS | Enabled for build; DTS clock IDs and consumers still need audit |
| Pin control | `PINCTRL_MTK`, `PINCTRL_MTK_V2`, `PINCTRL_MT6768` | Enabled for build; Samsung GPIO numbers are not copied as upstream GPIO offsets |
| I2C controller | `I2C_MT65XX`; upstream match table includes `mediatek,mt6768-i2c` | Enabled for build; bus numbers, timing and pinctrl still need DTS |
| eMMC / SD / SDIO host | `MMC_MTK`; upstream match table includes `mediatek,mt6768-mmc` | Enabled for build; storage node, regulators, bus width, tuning and card detect need DTS |
| PMIC RTC | `RTC_DRV_MT6397`; upstream match table includes `mediatek,mt6358-rtc` | Enabled for build through MT6358 parent; IRQ and clock source need DTS |
| PMIC wrapper | `MTK_PMIC_WRAP` | Enabled for build; wrapper node, interrupt and bus topology need complete DTS |
| PMIC core | `MFD_MT6397` | Selected as the upstream MT6358-family parent framework; exact PMIC ID and register behavior need hardware validation |
| PMIC regulators | `REGULATOR_MT6358` | Enabled for build; no regulator rails are defined in the current skeleton DTS |
| Multimedia IOMMU | `MTK_IOMMU` | Enabled for build; IOMMU ports, larbs and memory paths need DTS integration |
| SMI memory interconnect | `MTK_SMI` | Enabled for build; larb topology and clocks need board/SoC validation |
| CMDQ | `MTK_CMDQ` | Enabled for build; display/camera command queues need consumers and correct event IDs |
| MMSYS / mutex | `MTK_MMSYS` | Enabled for build; display graph and mutex routing are not yet integrated |
| Infracfg | `MTK_INFRACFG` | Enabled for build |
| DVFSRC | `MTK_DVFSRC` | Enabled for build; OPP/voltage and firmware dependencies need audit |
| DEVAPC | `MTK_DEVAPC` | Enabled for build; violation IRQ and protection tables need platform integration |
| Thermal | `MTK_SOC_THERMAL`, `MTK_LVTS_THERMAL` | Enabled for build; sensor channels and cooling maps are not yet in A13VE DTS |
| DRM display host | `DRM_MEDIATEK` | Enabled for build; MT6768 DSI host, clocks, PHY, graph and panel link are not yet board-validated |
| CSOT panel | A13VE-specific `DRM_PANEL_SAMSUNG_A13VE_NT36672C` | Candidate object compile gate; runtime and DSI timing not validated |
| Novatek SPI touch framework | `TOUCHSCREEN_NOVATEK_NVT_TS_SPI` | Generic upstream module compiled; A13VE vendor node identifies NT36523 and is not yet proven compatible with upstream NT36672A support |

## Components still requiring device-specific porting

- **BOE display:** the HX83112F BOE LCM sequence is a separate panel variant.
  It needs a separate DRM driver and verified panel-ID selection.
- **Touch:** A13VE has a Novatek NT36523 SPI node and a separate Himax HX83112F
  SPI path. Upstream generic Novatek/Himax drivers are not interchangeable
  merely because the family names look similar. Confirm controller ID,
  register map, SPI mode, firmware container, IRQ/reset polarity and suspend
  behavior before adding compatible strings.
- **MIPI-DSI host:** the pinned upstream `mtk_dsi` match table does not include MT6768. The DRM panel object can compile, but the upstream display host cannot bind this SoC without a separate MT6768 DSI host port and PHY integration.
- **SPI controller:** the pinned upstream `spi-mt65xx` match table does not include MT6768. The A13VE Novatek/Himax SPI touch drivers therefore remain blocked until the MT6768 SPI host is ported or an independently validated compatible host driver is provided.
- **KTZ8864:** upstream KTZ8866 is a different part number. Do not bind KTZ8866
  to KTZ8864 or enable it as a substitute. Implement and validate KTZ8864
  register/bias/backlight behavior from the A13VE vendor sequence.
- **Camera:** the vendor sensors include S5KJN1 and GC02M1 plus project-specific
  sensor entries. The MediaTek vendor imgsensor framework is not an upstream
  V4L2 driver. Port the MT6768 camera/CSI/ISP path and each actual sensor as
  V4L2 subdevices; dummy sensor files are not functional drivers.
- **Wi-Fi / Bluetooth / GNSS:** identify the actual MT6631/CONNSYS interface,
  bus, firmware and calibration path. Do not assume a generic MediaTek WLAN
  driver supports this vendor combo chip.
- **Audio:** MT6358 codec, MT6768 AFE/DAI links, DSP/SCP routing and speaker
  amplifier need a complete upstream ASoC machine description. Vendor Samsung
  audio code is not a drop-in replacement.
- **Charging / USB-PD:** map the SM5714 functions, USB controller/PHY,
  Type-C role switch, charger, fuel gauge and interrupts. The vendor DTS has
  disabled nodes; disabled functions must not be enabled without evidence.
- **Sensors / sensor hub:** enumerate actual accelerometer, gyro, light,
  proximity and SHUB/SCP interfaces and their addresses/interrupts.
- **Fingerprint, flash/torch, vibration, NFC, modem and Samsung-specific
  interfaces:** each requires exact populated-part identification and a
  Linux 6.18 binding/driver or a documented unsupported status.
- **GPU:** validate the exact MT6768 GPU IP and available upstream driver/firmware.
  Do not substitute a different Mali/IMG GPU stack by SoC-family guess.

## Build gates

The CI workflow must:
1. Verify the pinned source commit and apply the A13VE DTS scaffold.
2. Run the MT6768 config profile and assert required Kconfig values survived
   `olddefconfig`.
3. Compile the A13VE panel object and the generic selected MTK modules.
4. Build the exact A13VE DTB target, decompile it and check compatible strings.
5. Build `Image` and all configured modules, run `modules_install`, and verify
   expected outputs.
6. Validate an AnyKernel3-format CI artifact. Until board boot-layout and
   hardware tests pass, that artifact must fail closed and must not write any
   partition.

## Release status

The current A13VE DTS is deliberately a skeleton and is not bootable. The
AnyKernel3 CI artifact is a packaging test only and intentionally exits before
any flash operation. A real flashable package requires a complete board DTS,
correct Samsung boot image/partition handling, successful boot, display/touch,
storage, charging, wireless, audio, camera, thermal and suspend/resume tests on
the actual SM-A137F.
