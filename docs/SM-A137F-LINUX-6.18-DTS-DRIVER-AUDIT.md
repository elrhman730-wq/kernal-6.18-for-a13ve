# SM-A137F / MT6768 Linux 6.18 DTS and driver porting audit

Audit date: 2026-11-28

## Repositories and exact inputs

- Vendor reference: `AlfCraft07/android_kernel_samsung_mt6768-k419`, branch `legion-mt6768`.
- Vendor platform DTS: `arch/arm64/boot/dts/mediatek/mt6768.dts` (4,315 lines; blob `25afb47d973c39f117c60b482cc9311e4892658a`).
- Vendor DTS Makefile builds only `mt6768.dtb`.
- Mainline target: `mt6768-mainline/linux`, branch `cleanup`, pinned baseline `c75a6bdd2a48359f1f099e5dc26859a4e8a6613d`.
- Mainline has `arch/arm64/boot/dts/mediatek/mt6768.dtsi` and a Realme C3 / Monet board example, but no A13VE board DTS in the inspected tree. Its MediaTek DTS Makefile lists `mt6768-realme-monet.dtb`, not an A13VE target.
- The current work repository contains pinned source-provenance records and a static reference inventory, but no completed Linux 6.18 A13VE board DTS or imported driver port.

## Confirmed migration gaps

1. **No A13VE board description in the inspected 6.18 baseline.** The vendor A13VE-specific file is an overlay (`/plugin/`), not a complete board DTS. A new root board DTS must be derived from the verified MT6768 SoC description plus A13VE-specific board facts; the overlay must be decomposed and translated rather than included as-is. A DTB target and build integration are also required.
2. **The vendor DTS is not a safe drop-in.** It includes `<generated/autoconf.h>`, legacy MediaTek properties/nodes, and vendor-only compatibles. Those must be mapped to upstream bindings/drivers or deliberately excluded; copying the 4,315-line file unchanged is not a valid port.
3. **Display and touch are not yet proven.** The A13VE overlay is not sufficient evidence for a complete display/touch graph. The staged NT36672C panel and Novatek NT36523 SPI touchscreen are separate components and must each be matched to the exact A13VE hardware revision, bus, address/chip-select, IRQ, reset, regulators and pinctrl. Do not substitute the vendor overlay's `goodix,touch` compatible or assume it describes the staged Novatek controller.
4. **Camera is not yet proven.** The vendor platform DTS exposes MediaTek camera/CCU infrastructure and SM5714 flashlight-related nodes. Sensor models, I2C addresses, regulators, clocks, reset/power-down GPIOs and supported upstream drivers must be checked individually. Do not enable a sensor based only on a compatible string.
5. **Power/charging needs board-specific reconciliation.** Mainline MT6768 already has an MT6358 DTSI and the Monet board uses it. That does not prove the A13VE regulator assignments, battery/charger wiring, or SM5714 integration. Preserve only values confirmed from A13VE schematics/device tree and matching driver bindings.
6. **Wi-Fi, storage, audio and modem are separate driver ports.** A successful DTB compile does not establish firmware availability, SDIO/PCIe wiring, MMC voltage/timing, codec routing, or modem operation.

## Porting rules

- Use the mainline `mt6768.dtsi` as the SoC foundation; create an A13VE-specific board DTS instead of replacing the upstream SoC DTS.
- Translate vendor nodes one subsystem at a time against Linux 6.18 driver source and YAML bindings.
- Do not carry over vendor-only properties, generated headers, magic register tables, or guessed GPIO/power values.
- Keep unsupported vendor hardware disabled until its upstream driver and binding are verified.
- Build the exact A13VE DTB, run `dtbs_check`, and review warnings. A generic MT6768 build is not an A13VE validation.
- Driver readiness must be tracked separately from DTS compilation. Camera, display, touch, Wi-Fi, audio, charging and storage each need source/API compatibility review and runtime validation.

## Immediate implementation blockers

- The current `scripts/prepare_a13ve_power.sh` and `scripts/prepare_a13ve_display.sh` copy staged sources and append Kconfig/Makefile entries; they do not prove those drivers compile or that their bindings match the board.
- `scripts/configure_a13ve_618.sh` enables generic MT6768 and staged symbols, but it is not a complete A13VE defconfig and does not establish working clocks, regulators, pinctrl, storage, display, touch, camera, audio or connectivity.
- The full-device workflow remains intentionally blocked. Do not remove that gate until the root DTS, driver ports, exact DTB build and required subsystem checks are real.

## Current status

**NOT READY TO FLASH.** This audit confirms the starting points and missing A13VE integration. It does not claim that drivers have been ported or that a bootable A13VE 6.18 kernel exists. The CI gate intentionally blocks a release until the A13VE board DTS is supplied, integrated and validated.
