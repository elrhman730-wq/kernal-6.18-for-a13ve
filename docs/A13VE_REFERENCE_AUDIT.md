# A13VE 4.19.325 reference audit

Authoritative source: `AlfCraft07/android_kernel_samsung_mt6768-k419`, branch `legion-mt6768`, immutable commit `27c5f42442b993197b3a52a1a549d245da68d8b0`. The root `Makefile` confirms Linux 4.19.325.

The kernel source is at repository root; paths below omit any `kernel/` prefix.

This is an inventory of facts observed in the reference tree, not a claim that
these settings are already portable to Linux 6.18.

## Confirmed source layout

- Kernel subtree: `kernel/`.
- Vendor connectivity sources are a sibling tree at
  `vendor/mediatek/kernel_modules/`.
- Device DT build target in
  `kernel/arch/arm64/boot/dts/mediatek/Makefile`: `mt6768.dtb`.
- Reference DTS: `kernel/arch/arm64/boot/dts/mediatek/mt6768.dts`.
- Reference defconfig: `kernel/arch/arm64/configs/a13ve_defconfig`.

## Defconfig facts

The inspected defconfig declares:
- `CONFIG_ARM64=y`, `CONFIG_64BIT=y`, `CONFIG_MACH_MT6768=y`.
- `CONFIG_MTK_PLATFORM="mt6768"`.
- PMIC: `CONFIG_MTK_PMIC_CHIP_MT6358=y`.
- MediaTek combo: `CONFIG_MTK_COMBO_CHIP_CONSYS_6768=y`,
  `CONFIG_MTK_COMBO_WIFI=y`, `CONFIG_MTK_BTIF=y`.
- MediaTek camera stack flags including `CONFIG_MTK_IMGSENSOR`,
  `CONFIG_MTK_CAM_CAL`, `CONFIG_MTK_CAMERA_ISP`, and camera security flags.
- GPU config labels the vendor stack `mali valhall r32p1`.
- Touchscreen options include Novatek NT36523 SPI and multiple Himax SPI
  drivers. The actual panel/controller fitted to this device must still be
  confirmed from board DTS, device properties, and hardware.
- Audio includes MT6768/MT6358 ASoC options.
- Battery and charging include Samsung battery framework and vendor PMIC
  settings; these are not equivalent to a working upstream charger/gauge stack.

## DTS facts and hazards

- Root node currently says `model = "MT6768"` and
  `compatible = "mediatek,MT6768"`; it is not a board-specific Samsung
  compatible string.
- The DTS has eight CPU nodes: six Cortex-A55 and two Cortex-A75, with PSCI.
- The memory node is fixed at base `0x40000000`, size `0x3e605000`
  (about 0.97 GiB). **Do not carry this value into a new DTB without proving
  the real RAM map and LK handoff.** It may be a conservative bring-up cap.
- Reserved-memory declarations include SSMR/CMA (256 MiB), CCCI modem dump,
  SSPM, SCP, ION carveout, CONNSYS and Wi-Fi pools, and optional secure-memory
  regions. Every range, alignment, allocation window and no-map property
  must be reconciled against the A13VE bootloader's actual memory map.
- The DTS has MT6358 PMIC/gauge nodes, eight I2C controllers, multiple SPI
  controllers, eMMC/MSDC, CONNSYS, CSI receiver blocks, and a Mali Valhall
  node. The inspected SoC DTS does not itself identify the actual camera
  sensor modules, touchscreen controller, or Samsung panel as board-specific
  devices; those must be recovered from the correct board-level data and
  vendor configuration.
- Chosen bootargs include `root=/dev/ram`, `vmalloc=400M`,
  `swiotlb=noforce`, and `firmware_class.path=/vendor/firmware`.
  The defconfig also sets a command line with `console=ttyMT3` and
  `root=/dev/ram`, while allowing bootloader cmdline input. This needs a
  deliberate 6.18 bootargs policy, not blind copying.
- The DTS includes downstream MediaTek headers and generated autoconf
  headers. Those are not directly compatible with upstream bindings and
  require a dependency/API audit before any DTS port. The Linux 6.18 research
  tree's `mt6769t-xiaomi-common.dtsi` identifies itself as Xiaomi lancelot and
  shares the same conservative memory size; that is a useful SoC comparison,
  not an A13VE board description.

## Wi-Fi / connectivity mismatch — high priority

Observed in the same pinned source:
- `a13ve_defconfig` selects `CONFIG_MTK_COMBO_CHIP_CONSYS_6768=y`
  and `CONFIG_MTK_COMBO_CHIP="CONSYS_6768"`.
- `kernel/drivers/misc/mediatek/connectivity/Makefile` exports
  `WLAN_CHIP_ID=6765`.
- The vendor Gen4m Makefile contains separate conditionals for chip IDs
  6768 and 6765.

This is a concrete configuration inconsistency, not yet a proven runtime bug.
The vendor tree contains both `common_main/platform/mt6768.c` and
`mt6765.c`, plus matching debug tables, so both platform implementations are
present. The Gen4m Makefile has separate `WLAN_CHIP_ID` branches for 6768 and
6765; the parent Makefile currently selects 6765. Trace the exact compile-time
branches and resulting register/firmware behavior against the actual CONNSYS
hardware/revision before changing the value. Do not silently leave this mismatch. Also verify BTIF transport,
firmware, EMI/shared-memory setup and the required vendor modules.

## Camera and display

The 4.19 defconfig enables a substantial vendor camera stack (imgsensor,
CAM_CAL, ISP, CCU, M4U and security features). Linux 6.18 mainline V4L2
support is not a drop-in replacement for those private vendor interfaces.
Sensor models, EEPROM/calibration, CSI routing, ISP firmware, clocks,
regulators, pinmux and media graph must be identified individually.

The same caution applies to the vendor display/LCM/FB pipeline and the
Mali Valhall vendor driver. The DTS identifies the GPU with
`compatible = "mediatek,mali", "arm,mali-valhall"` and uses a vendor
`mt6768-gpufreq` node. Do not mark Panfrost or generic DRM as a replacement
until the exact GPU revision, firmware and memory/IOMMU requirements are
verified.

## Immediate actions

1. Obtain the A13VE board-specific hardware evidence (LK DTB, boot image,
   partition metadata, runtime device tree and relevant logs).
2. Split SoC-common DTS from board-specific DTS; create a Samsung A13
   compatible and board description only after pin-level evidence.
3. Compare every reserved region against LK and live `/proc/iomem`.
4. Resolve the Wi-Fi 6768/6765 mismatch by tracing vendor Makefile branches.
5. Identify the exact touch, camera sensors, panel, battery/charger and
   connectivity chip revisions from the A13VE hardware.
