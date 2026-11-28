# Driver transfer audit — A13VE 4.19.325 → Linux 6.18.0

**Scope:** source/API comparison plus first DRM panel port candidate. The A13VE NT36672C CSOT command table is preserved under `porting/display/` and adapted to the Linux 6.18 DRM/MIPI-DSI panel API. It is staged by CI rather than copied into the submodule working tree. Prefer upstream 6.18 drivers whenever exact hardware is supported; port vendor code only when upstream coverage is absent and licensing/dependencies are understood.

Pinned inputs:
- A13VE reference: `AlfCraft07/android_kernel_samsung_mt6768-k419` @ `27c5f42442b993197b3a52a1a549d245da68d8b0` (4.19.325).
- Mainline base: `mt6768-mainline/linux` @ `c75a6bdd2a48359f1f099e5dc26859a4e8a6613d` (6.18.0).

## Six-stage transfer status

| Stage | Result | Evidence / next action |
|---|---|---|
| 1. Pin and verify sources | PASS | Immutable commits and kernel versions are pinned; reference DTS/defconfig blob hashes are checked by CI. |
| 2. Trace A13VE board description | PASS (static) | A13VE overlay includes `mt6769t.a13ve_eur_open.00.dtsi`; that fragment includes `k69v1_64_titan_bengal_tiger_k419/Board_00.dts` and `gpio00.dtsi`. |
| 3. Match each device to 6.18 drivers | PARTIAL | Melfas MIP4 matches an upstream driver. MT6768 clock/power-domain/ADC baseline exists. Display, camera, audio, Wi-Fi/BT, modem, battery and GPU need separate audits. |
| 4. Adapt bindings and APIs | BLOCKED | MIP4 vendor supply/pinctrl properties are not all consumed by the upstream driver; resolve power and IRQ wiring before enabling the node. Other vendor-only frameworks are not yet mapped. |
| 5. Build and static validation | NOT RUN | No complete A13VE 6.18 board DTS/config exists; no driver-port build can be claimed. |
| 6. Hardware validation | NOT RUN | Requires boot on the actual SM-A137F and subsystem logs/tests. |

## Touchscreen controller audit — three competing source descriptions

A critical correction from reading the complete pinned A13VE overlay: the source does **not** establish Melfas MIP4 as the active A13VE touchscreen. The A13VE top-level overlay includes `mt6769t.a13ve_eur_open.00.dtsi`, which includes the A13VE common and camera fragments. It also includes `../../mediatek/k69v1_64_titan_bengal_tiger_k419/Board_00.dts` and `gpio00.dtsi` at lines 583–584. These describe multiple controller candidates that must not be enabled together without the live DTB.

### A. Novatek SPI — strongest active-source evidence

The A13VE board overlay explicitly enables `&spi4` and defines `tsp_novatek: novatek@0` with `status = "okay"`, `compatible = "novatek,NVT-ts-spi"`, chip-select 0, and a 9.6 MHz SPI ceiling. The same node's later overlay sets 1080×2408 resolution, LCD ID 0 (CSOT), LCD type `0x4bf240`, and firmware paths `tsp_novatek/nt36672_a13ve_csot.bin` and `tsp_novatek/nt36672_a13ve_csot_mp.bin`. GPIO/pinctrl data uses GPIO4 reset, GPIO10 IRQ, and SPI4 pins 17–20. This aligns with the CSOT panel variant in the A13VE LCD fragment.

The pinned 6.18 tree search did not find a matching `novatek,NVT-ts-spi` implementation. Do not substitute a different Novatek protocol/transport driver by vendor name alone. The exact vendor SPI driver, firmware, protocol, and Linux 6.18 SPI/input API adaptation remain to be audited and ported.

### B. Himax SPI — alternate, explicitly unfinished source candidate

The same A13VE overlay contains `himax,hxcommon` on SPI4 chip-select 1, with a 10 MHz ceiling, 1080×2408 coordinates, project `A13VE`/`A137`, LCD type `0x4b6230`, and firmware `tsp_himax/hx83112f_boe_a13ve.bin`. Its source is preceded by `NEED TO FIX IF YOU WANT USE THIS`; it is an alternate BOE/HX83112F path, not evidence that it is active on the user's panel. No matching `himax,hxcommon` implementation was found in the pinned 6.18 tree. Keep it disabled until the actual panel ID/DTBO is identified and the driver is ported.

### C. Melfas MIP4 I2C — included legacy/competing node, not proven active hardware

`Board_00.dts` defines `melfas,mip4_ts` under I2C6 at address `0x48`, IRQ GPIO10, and `tsp_avdd-supply = <&mt_pmic_vcama2_ldo_reg>`. The pinned 6.18 tree contains `drivers/input/touchscreen/melfas_mip4.c`, its Kconfig/Makefile wiring, and OF match. This is reusable upstream code **only if** live-device evidence confirms the fitted controller is MIP4. The vendor node has no explicit `status = "disabled"`, so merging it blindly alongside the active-source Novatek SPI node risks registering two devices against shared GPIO10.

The upstream MIP4 driver gets its IRQ from the I2C client and optionally consumes `ce-gpios`; it does not consume the vendor `tsp_avdd-supply` or the `enable`/`disable` pinctrl state names. It derives firmware name `melfas_mip4_%04X.fw` from the controller product ID. Do not enable MIP4, add its firmware, or transplant its vendor driver until the live DTB and hardware identify it as the actual controller.

**Decision:** touchscreen port is BLOCKED on live identification. Current source evidence ranks Novatek SPI/CSOT as the active A13VE description, Himax SPI/BOE as an alternate unfinished description, and MIP4 I2C as a competing legacy node. Do not enable more than the verified controller.

## Reuse-first MT6768 baseline

The pinned 6.18 tree already has the MT6768 SoC DTSI and upstream support for MT6768 clocks and power domains, plus MT6358 AUXADC compatible support. These are the preferred baseline. Do not copy downstream implementations over them without a demonstrated missing function.

## Vendor subsystems not approved for direct copying

| Subsystem | Current disposition | Reason |
|---|---|---|
| Panel / DSI | FIRST PORT CANDIDATE | NT36672C CSOT command table, brightness map, reset/supply order and KTZ8864 register sequence adapted into a DRM panel candidate; compile and DT integration pending. HX83112F BOE remains a separate unported variant. |
| Cameras / ISP | Hold | Vendor sensor, ISP, EEPROM, calibration and userspace ABI stack is not a drop-in upstream V4L2 port. |
| Wi-Fi / Bluetooth | Hold | Resolve CONSYS generation, 6768/6765 build-ID discrepancy, firmware and shared-memory contract first. |
| Modem / CCCI | Hold | Vendor shared-memory and reserved-memory ABI; unsafe to transplant without bootloader map. |
| Audio / AW88230 | Audit required | I2C amplifier node alone does not provide a working ASoC machine/routing driver. |
| Fuel gauge / charger | Hold | Samsung/SM5714 policy and battery tables are distinct from upstream MT6358 AUXADC support. |
| Mali GPU | Hold | Exact GPU revision, firmware, OPP, regulator and IOMMU path are not proven for the upstream stack. |

## Release gate

This audit does **not** authorize a bootable image or AnyKernel3 ZIP. Keep the release gate blocked until:
1. Live DTB/DTBO, boot image format, bootargs, RAM and reserved-memory ranges are captured from the target device.
2. A clean upstream-binding A13VE DTS is authored and passes dtc plus schema checks.
3. Each enabled driver has resolved Kconfig dependencies, firmware, power, clocks, pinctrl, IRQ and IOMMU dependencies.
4. A full Linux 6.18 build passes with the A13VE defconfig and all warnings/errors reviewed.
5. The kernel boots on SM-A137F and each claimed subsystem passes hardware testing with retained logs.
