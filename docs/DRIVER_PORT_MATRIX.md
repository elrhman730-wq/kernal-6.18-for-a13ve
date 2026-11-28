# A13VE driver port matrix — Linux 6.18

Reference source: `AlfCraft07/android_kernel_samsung_mt6768-k419` @ `27c5f42442b993197b3a52a1a549d245da68d8b0` (4.19.325), branch `legion-mt6768`.
Target source: `mt6768-mainline/linux` @ `c75a6bdd2a48359f1f099e5dc26859a4e8a6613d`.

This is a source/API port matrix, not a claim that these devices are operational. Existing upstream drivers must be reused where they match the actual chip; vendor drivers must not be copied wholesale across major kernel versions.

| A13VE subsystem | 4.19 board/source evidence | 6.18 finding | Port decision / state |
|---|---|---|---|
| Touchscreen | A13VE overlay has an explicitly `okay` Novatek `novatek,NVT-ts-spi` node on SPI4/CS0, GPIO4 reset/GPIO10 IRQ, CSOT LCD ID `0x4bf240`, firmware `tsp_novatek/nt36672_a13ve_csot.bin`; alternate Himax `himax,hxcommon` SPI4/CS1/BOE ID `0x4b6230` is marked unfinished; included K69 `Board_00.dts` also defines MIP4 I2C6/0x48 on shared GPIO10 | No `novatek,NVT-ts-spi` or `himax,hxcommon` implementation found in pinned 6.18; upstream MIP4 driver exists but is not proof of fitted controller | BLOCKED: identify live controller/panel/DTBO; port exact Novatek SPI driver if confirmed; keep Himax/MIP4 alternatives disabled unless independently verified |
| Display panel | A13VE LCD fragment has NT36672C CSOT panel ID 0x4BF240 and alternate HX83112F/BOE ID 0x4B6230 | 6.18 has NT36672A and HX83112A/B panel drivers, but no exact A13VE CSOT NT36672C driver was verified | DO NOT substitute a similar panel; port exact init/power sequence or validate a matching upstream driver; pending |
| Audio amplifier | A13VE common DTS enables AW88230 at I2C6/0x34 | 6.18 tree has AW88261 support; no AW88230 match verified | NOT COMPATIBLE BY NAME; require exact silicon/revision and vendor protocol analysis; no AW88261 substitution |
| Camera sensors | S5KJN1, S5K4HAYXF, GC5035U, GC02M1B, GC02M1 plus board GPIO/rail/EEPROM data | No complete A13VE MT6768 camera/CSI/ISP/userspace pipeline established in target tree | Major vendor-stack port; keep disabled; pending |
| Fuel gauge / charging | A13VE SM5714 fuel-gauge data; SM5714 charger node disabled; MT6358 regulator definitions | MT6358 regulator/AUXADC baseline exists; Samsung SM5714 fuel-gauge/charging stack is not covered by those drivers | Port exact SM5714 stack and battery profile separately; pending |
| Wi-Fi / Bluetooth | Vendor MediaTek CONSYS Gen4m stack; source audit found WLAN_CHIP_ID 6765 vs platform 6768 discrepancy | Generic upstream MediaTek Wi-Fi drivers are not drop-in replacements for vendor CONSYS firmware/transport | Resolve silicon/firmware/CONSYS ABI first; pending |
| GPU | MT6768 Mali vendor integration, OPP/power/IOMMU and firmware dependencies | Upstream MT6768 GPU node is disabled in SoC DTSI; Panfrost presence alone is insufficient | Validate exact GPU revision, clocks, regulators, IOMMU and firmware before enable; pending |
| SoC / PMIC / clocks | Vendor MT6768/MT6358 tree and platform config | Mainline MT6768 SoC DTSI and MT6358 regulator/AUXADC foundations exist | Reuse upstream SoC foundations; reconcile all board-specific wiring and reserved-memory; pending |

## Verified MIP4 source facts

- The A13VE overlay includes `../../mediatek/k69v1_64_titan_bengal_tiger_k419/Board_00.dts` and `gpio00.dtsi`.
- `Board_00.dts` declares `compatible = "melfas,mip4_ts"`, `reg = <0x48>`, `interrupts = <10 0x0>`, `irq-gpio = <&pio 10 0x0>`, and `tsp_avdd-supply = <&mt_pmic_vcama2_ldo_reg>` under I2C6.
- `gpio00.dtsi` declares GPIO10 as a level-low touch interrupt.
- The pinned 6.18 source contains the matching MIP4 driver, Kconfig option, Makefile entry, and OF compatible match. No vendor MIP4 C files need to be transplanted merely to obtain this driver.

## Release gate

Do not enable a board node from this table until its upstream binding and provider labels are confirmed in the pinned 6.18 tree. Do not mark any row runtime-supported until it has been tested on SM-A137F with logs. Camera, display, charging, Wi-Fi/BT and GPU remain release blockers. No bootable image or AnyKernel3 artifact is authorized by this audit.
