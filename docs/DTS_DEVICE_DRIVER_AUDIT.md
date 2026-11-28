# DTS and device-driver audit — SM-A137F / A13VE

**Audit type:** source-to-source static audit  
**Target:** Linux 6.18.0, `mt6768-mainline/linux` @ `c75a6bdd2a48359f1f099e5dc26859a4e8a6613d`  
**Reference:** Samsung/MediaTek A13VE kernel 4.19.325, `AlfCraft07/android_kernel_samsung_mt6768-k419` @ `27c5f42442b993197b3a52a1a549d245da68d8b0`  
**Result:** source inventory completed; device-tree port and hardware compatibility remain blocked. This is not a bootable DTS.

## 1. Critical correction: the reference contains a real A13VE board tree

The reference is not limited to a generic MT6768 DTS. It contains a Samsung A13VE-specific overlay set:

- `arch/arm64/boot/dts/mediatek/a13ve/a13ve_eur_open_w00_r00.dts`
- `kernel/arch/arm64/boot/dts/mediatek/a13ve/mt6769t.a13ve_eur_open.00.dtsi`
- `kernel/arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_common.dtsi`
- `kernel/arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_camera_00.dtsi`
- `kernel/arch/arm64/boot/dts/mediatek/a13ve/display_lcd_a13ve_common.dtsi`

The A13VE overlay includes the A13VE common and camera fragments. The common fragment includes the A13VE LCD description. The naming `mt6769t` in Samsung's A13VE files must be preserved as source provenance; do not rename it or assume it proves the silicon is MT6769T. The SoC reference DTS and target board identity must be reconciled using the live DTB and bootloader data.

The reference also has a separate `k69v1_64_titan_bengal_tiger_k419` directory. Its `Board_00.dts` and `gpio00.dtsi` are explicitly included by the A13VE top-level overlay, but that file also describes competing touchscreen hardware; inclusion alone does not prove which controller is physically fitted. The A13VE overlay's active Novatek SPI path and alternate Himax path are detailed below.

## 2. Memory and reserved-memory — release blocker

The generic downstream `arch/arm64/boot/dts/mediatek/mt6768.dts` declares RAM at `0x40000000` with size `0x3e605000` (about 0.97 GiB), and defines vendor carveouts for SSMR/CMA, modem/CCCI, SSPM, SCP, ION, CONNSYS, Wi-Fi and secure memory.

This is not safe to transplant into a 6.18 board DTS. The memory node is not a trustworthy description of the full physical RAM capacity without the LK/bootloader memory map and live DTB. The reserved regions also rely on vendor consumers and vendor-specific compatible strings. Recreating only the reserved nodes without their firmware/driver contract can cause memory corruption or silently remove memory from Linux.

**Required evidence:** live `/proc/iomem`, `/proc/meminfo`, `/proc/cmdline`, `/sys/firmware/devicetree/base/{model,compatible}`, and the live FDT/DTB. Confirm all carveout start/end addresses and overlap/alignment before writing `reg` or `reserved-memory` entries.

## 3. Board peripherals found in Samsung A13VE sources

### Display
The A13VE LCD fragment selects `nt36672c_csot` through the Samsung vendor binding `samsung,mtk-dsi-panel`. It specifies:
- 1080 × 2408, four-lane MIPI-DSI, burst video mode.
- Panel ID match `0x4BF240` for the CSOT NT36672C variant.
- Reset GPIO 45; backlight enable GPIO 28; LCD VDDI GPIO 25; VSP GPIO 160; VSN GPIO 152; panel connection GPIO 92.
- I2C2 LCD-bias device at address `0x11`.

A second HX83112F/BOE panel description is present in the same fragment with a different panel ID (`0x4B6230`). This is a panel variant, not permission to enable both panels. The actual panel ID/DTBO selection must be taken from the device's live tree.

Linux 6.18 has the MediaTek DRM/DSI host and upstream panel drivers for some related NT36672 and HX83112 variants, but the A13VE vendor binding and exact `nt36672c_csot` ID/power sequence are not automatically compatible with those upstream drivers. The 6.18 panel binding, init sequence, regulator sequence, reset timing, DSI mode and panel detection must be ported/revalidated explicitly. Do not substitute a similar panel driver solely because its model name looks close.

### Cameras
The A13VE camera fragment identifies five modules:
- Rear main: Samsung S5KJN1
- Front: Samsung S5K4HAYXF
- Rear ultra-wide: GalaxyCore GC5035U
- Rear depth: GalaxyCore GC02M1B
- Rear macro: GalaxyCore GC02M1

It defines per-camera MCLK, reset, PDN, I2C pinmux and power rails, plus EEPROM/AF/flash nodes. These GPIOs and rails are board-specific. They cannot be reconstructed from the generic SoC DTSI.

The pinned Linux 6.18 tree has MediaTek display/video processing components, but the presence of those components is not evidence of a complete MT6768 camera sensor + CSI + ISP + calibration + Samsung userspace pipeline. No complete upstream A13VE camera pipeline was established in this audit. Camera support remains a major porting project and must not be marked supported.

### Touchscreen
The A13VE top-level overlay includes the K69 `Board_00.dts` and `gpio00.dtsi`, but its own full source also explicitly enables a Novatek SPI4 node (`novatek,NVT-ts-spi`) on CS0, GPIO4 reset/GPIO10 IRQ, with CSOT LCD ID 0 and LCD type `0x4bf240`; it requests `tsp_novatek/nt36672_a13ve_csot.bin`. The same file contains a Himax SPI4/CS1 alternative (`himax,hxcommon`) for BOE LCD type `0x4b6230`, preceded by `NEED TO FIX IF YOU WANT USE THIS`. The included K69 board file defines a Melfas MIP4 I2C6/0x48 node using GPIO10 and a vendor VCAMA2 supply. Since these descriptions share GPIO10, they must not all be enabled together. Linux 6.18 contains an upstream MIP4 driver, but no matching `novatek,NVT-ts-spi` or `himax,hxcommon` driver was found in the pinned tree. The upstream MIP4 driver uses the I2C client's IRQ and optional `ce-gpios`, does not consume the vendor `tsp_avdd-supply` or `enable`/`disable` pinctrl states, and requests product-ID-specific firmware `melfas_mip4_%04X.fw`. Identify the actual controller, panel ID, and selected DTBO from the live SM-A137F before enabling any touchscreen node or choosing a driver.

### PMIC, battery and charging
The downstream source has MT6358 PMIC/regulator definitions, plus Samsung battery/fuel-gauge and charger integration. The A13VE overlay also contains SM5714 fuel-gauge data; a charger node is explicitly disabled in the inspected fragment. These are distinct components and must not be collapsed into a generic MT6358 charger assumption.

Linux 6.18 includes MT6358 regulator and AUXADC support. AUXADC support alone does not implement the Samsung fuel-gauge algorithms, battery tables, charging policy, USB notifier, or SM5714 integration. Verify the actual PMIC, charger IC, fuel gauge, I2C address, IRQ and battery profile from the live device and vendor sources.

### Audio
The A13VE common fragment enables an AW88230 speaker amplifier on I2C6 at address `0x34`, IRQ GPIO 112, and routes it through the sound DAI. Upstream audio codec/ASoC coverage and the exact MT6768 machine routing still need a separate binding/API audit. Do not assume the vendor speaker node works with upstream ASoC unchanged.

### Wi-Fi / Bluetooth / modem
The prior reference audit found a 6768/6765 WLAN build-ID discrepancy: the platform defconfig selects CONSYS_6768 while one connectivity Makefile sets `WLAN_CHIP_ID=6765`. This remains unresolved. The mainline MT76 family is not a drop-in replacement for the Samsung/MediaTek Gen4m CONSYS firmware/transport stack. The exact combo-chip revision, firmware, regulators, CONSYS reserved memory, BTIF/UART, wake IRQ and coexistence wiring must be traced before choosing drivers.

The modem/CCCI and secure-world reserved-memory consumers are vendor-specific. A mainline AP kernel cannot be assumed to preserve modem operation just because the SoC-level MD power-domain node exists.

## 4. Mainline 6.18 SoC baseline

The pinned upstream `arch/arm64/boot/dts/mediatek/mt6768.dtsi` supplies the MT6768 SoC-level foundation: CPU clusters, clocks, pinctrl, power domains, watchdog/timers, M4U/IOMMU, GCE, MMC and other shared IP. It is not a Samsung A13VE board DTS. The upstream DTS Makefile has no A13VE/MT6768 Samsung board target.

The upstream MT6768 GPU node is present but disabled in the SoC DTSI. It advertises MediaTek/Arm Mali compatible strings and needs board OPP, regulator, power-domain and IOMMU integration before enabling. Merely finding Panfrost in the source tree does not prove the A13VE GPU can initialize.

The upstream SoC DTSI and the downstream vendor DTS use different binding/property vocabularies and sometimes different compatible strings. Do not copy the vendor `mt6768.dts` wholesale over the upstream `mt6768.dtsi`; build a clean board DTS on the upstream binding model and add only verified A13VE board nodes.

## 5. Findings and severity

| Finding | Severity | Action |
|---|---|---|
| Generic downstream RAM size is about 0.97 GiB and not validated against live map | CRITICAL | Hold DTS memory node until LK/live FDT evidence |
| Vendor reserved-memory includes modem/SSPM/SCP/CONNSYS/secure consumers | CRITICAL | Reconcile every region and consumer; no guessed carveouts |
| A13VE-specific DTS overlay was found; earlier generic-only inventory was incomplete | HIGH | Use exact A13VE fragment chain as reference |
| A13VE panel is vendor `samsung,mtk-dsi-panel` / NT36672C CSOT with alternate HX83112F variant | HIGH | Port panel and power sequencing; confirm active variant |
| Five A13VE camera modules and per-sensor GPIO/rail maps identified | CRITICAL | No upstream complete camera pipeline proven |
| Competing Novatek SPI / Himax SPI / Melfas I2C touchscreen descriptions share GPIO10 | CRITICAL | Identify live controller and panel/DTBO; port only the matching controller driver |
| MT6358 AUXADC/regulator upstream support exists; Samsung fuel gauge/SM5714 stack is separate | HIGH | Port and test battery/charging stack separately |
| AW88230 speaker amp on I2C6 is in A13VE common fragment | MEDIUM | Validate ASoC machine driver and pinmux |
| Wi-Fi 6768/6765 ID mismatch remains unresolved | HIGH | Trace compile-time branches and actual CONSYS ID |
| Upstream MT6768 GPU node is disabled | HIGH | Validate power, OPP, IOMMU and GPU revision before enable |

## 6. Porting decisions

1. Do not create a board DTS by copying the downstream generic `mt6768.dts`.
2. Use upstream `mt6768.dtsi` as the SoC include, then create a new A13VE board DTS only after live FDT and boot-chain capture.
3. Port board definitions in dependency order: memory/reserved-memory → PMIC/regulators → pinctrl/I2C/SPI/MMC → display/touch → audio → connectivity/modem → camera → GPU.
4. Preserve exact Samsung A13VE camera and panel variant data as reference, but translate vendor-only properties to upstream bindings/drivers; do not keep unknown vendor properties as if upstream drivers consume them.
5. Keep unsupported subsystems disabled rather than advertising false support.
6. Do not build a flashable image or AnyKernel3 package until DTS compiles against 6.18, schema checks pass, boot-chain compatibility is proven, and a recovery route is available.

## 7. Evidence still required to close this audit

- Stock boot image, DTBO image and vendor_boot (if present), or the exact live DTB/FDT.
- Live model/compatible, bootargs, RAM map and reserved-memory map.
- Active DTBO selection and panel ID.
- Actual touchscreen compatible/address/IRQ and camera module list from the running stock device tree.
- WLAN/BT chip identifiers and firmware/partition dependencies.
- PMIC/charger/fuel-gauge identifiers and regulator mapping.

**Gate state:** static source inventory = PASS. A13VE live-device DTS validation = PENDING. Kernel build and release remain blocked.
