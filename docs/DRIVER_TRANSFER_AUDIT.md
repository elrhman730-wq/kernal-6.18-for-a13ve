# Driver transfer audit — A13VE 4.19.325 → Linux 6.18.0

**Scope:** static source comparison only. No driver has been copied from the vendor 4.19 tree in this pass. Prefer upstream 6.18 drivers whenever the exact hardware is supported; copy/port vendor code only when an upstream implementation is absent and licensing/dependencies are understood.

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

## Confirmed reusable driver: Melfas MIP4

The A13VE overlay's active include chain is:

1. `a13ve_eur_open_w00_r00.dts` includes `mt6769t.a13ve_eur_open.00.dtsi`.
2. That file includes `../../mediatek/k69v1_64_titan_bengal_tiger_k419/Board_00.dts` and `gpio00.dtsi`.
3. `Board_00.dts` defines the MIP4 device under `&i2c6`:
   - compatible: `melfas,mip4_ts`
   - I2C address: `0x48`
   - interrupt parent: `&pio`
   - interrupt GPIO: 10, level encoding in the vendor tree
   - vendor supply: `tsp_avdd-supply = <&mt_pmic_vcama2_ldo_reg>`
   - vendor pinctrl states: `enable`, `disable`

The pinned 6.18 tree already contains:
- `drivers/input/touchscreen/melfas_mip4.c`
- `CONFIG_TOUCHSCREEN_MELFAS_MIP4` in touchscreen Kconfig (depends on I2C)
- `obj-$(CONFIG_TOUCHSCREEN_MELFAS_MIP4) += melfas_mip4.o` in the touchscreen Makefile
- OF match `melfas,mip4_ts` in the driver.

**Decision:** reuse the upstream 6.18 MIP4 driver; do not import the 4.19 copy.

### MIP4 integration blockers

- The upstream driver obtains an optional GPIO named `ce` using descriptor GPIO APIs. It does not request `tsp_avdd-supply` or consume the vendor `pinctrl-names = "enable", "disable"` states. The 6.18 DTS must not assume those vendor properties power the chip. Determine whether the PMIC rail is already controlled/always-on or add a proper regulator consumer/power-sequence implementation.
- The upstream driver uses the I2C client's IRQ (`client->irq`); use a valid standard `interrupts` description and correct trigger type from the actual pin configuration. Do not rely on the legacy `irq-gpio` property.
- The driver requests firmware named `melfas_mip4_%04X.fw`, with the product ID read from the controller. The matching firmware blobs must be located, licensed, and installed under the kernel firmware search path. A generic `melfas_mip4.fw` filename is not sufficient evidence.
- The vendor DT's I2C6 bus and GPIO 10 assignment must be checked against the live stock DTB/FDT and pinmux. Do not enable the node from source-only evidence.
- Compile the driver built-in or as a module only after I2C6, pinctrl, interrupt controller, regulator/power sequencing, and firmware are resolved.

## Reuse-first MT6768 baseline

The pinned 6.18 tree already has the MT6768 SoC DTSI and upstream support for MT6768 clocks and power domains, plus MT6358 AUXADC compatible support. These are the preferred baseline. Do not copy downstream implementations over them without a demonstrated missing function.

## Vendor subsystems not approved for direct copying

| Subsystem | Current disposition | Reason |
|---|---|---|
| Panel / DSI | Audit required | Samsung vendor panel binding and variant-specific init/power sequences need upstream DRM/DSI adaptation. |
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
