# MT6358 / SM5714 — Linux 6.18 port audit

**State: SM5714 read-only fuel-gauge source and Kconfig/Kbuild integration are present; MFD/charger/IRQ source-level audit is now documented, but no Linux 6.18 MFD parent, IRQ domain or charger driver has been ported. MT6358 uses native upstream drivers. No build or CI was run.**

Target: Samsung Galaxy A13 4G (SM-A137F / A13VE), MT6768.
Target kernel: `mt6768-mainline/linux` at `c75a6bdd2a48359f1f099e5dc26859a4e8a6613d` (6.18.0).
Vendor reference: `AlfCraft07/android_kernel_samsung_mt6768-k419` at `27c5f42442b993197b3a52a1a549d245da68d8b0` (4.19.325).

## 1. What is actually present

The repository keeps reference/vendor files under `ports/linux-6.18/vendor/`. The integration workflow previously copied them into a temporary `linux/drivers/staging/a13ve-vendor/power/` directory. That is source staging only: the files are not part of the pinned kernel submodule, are not in upstream Kbuild, and are not evidence of a port.

### MT6358 staged inventory
- Vendor PMIC API headers under `mt6358/include/`.
- Downstream PMIC misc/API sources under `mt6358/misc-apis/` (PMIC common, IRQ, AUXADC, regulator codegen, gauge, throttling, IPI and related helpers).
- A downstream `mt6358.dtsi` snapshot.
- Separate upstream-reference snapshots for MT6358 core, IRQ, IPI, misc, regulator and RTC.

**Port decision:** use Linux 6.18's native MT6358 MFD/regulator/RTC/AUXADC support wherever the exact binding and PMIC-wrapper topology match. Do not add the downstream PMIC API bundle wholesale. It includes MediaTek/Samsung-private include paths and interfaces (PMIC wrapper, battery/charger, SSPM, vendor platform macros); the staged Makefile also selects gauge/IPI variants using downstream-only configuration symbols. Several files are not independently usable in mainline. The zero-byte `pmic_api.c` is an empty placeholder and must not be treated as implementation.

The staged DTSI is a vendor snapshot, not an upstream-ready A13VE include. It uses downstream interrupt identifiers and a `&main_pmic` layout with a large vendor IRQ table. Reconcile the actual MT6358 parent/PMIC-wrapper interrupt topology, regulator names and consumer supplies against the pinned 6.18 bindings before creating active nodes. Keep the reference overlay's MT6358 include commented until that map is complete.

## 2. SM5714 staged inventory

The snapshot contains:
- MFD core and IRQ controller.
- Charger and charger-operational sources.
- Fuel-gauge source and headers.
- MUIC, AFC and PDIC sources.
- Per-function Kconfig/Makefiles and DTS fragments.

This is a complete-looking vendor source collection, **not a Linux 6.18-compatible driver stack**. Direct private dependencies identified in the source include Samsung MUIC, battery and PD interfaces such as `linux/muic/common/muic.h`, `sec_charging_common.h`, `linux/battery/sec_pd.h`, `linux/usb_notify.h`, and private SM5714 MFD headers. The charger/fuel-gauge/MUIC code also assumes Samsung power-supply policy, sysfs/debug interfaces, factory/LP-charge state and Samsung child-device naming. These interfaces do not become available merely by copying the C files.

The MFD Kconfig currently has `depends on I2C=y`, and the child Kconfig/Makefile fragments are isolated from the upstream Kconfig hierarchy. The MFD parent, IRQ domain, child resources, probe/remove paths, power-supply registration and error unwinding must be reviewed and adapted before wiring. Do not enable these symbols in the A13VE defconfig yet.

## 3. SM5714 MFD / charger / IRQ audit update\n\nA separate detailed report now records the three I2C function addresses, interrupt register banks, shared interrupt-source bits, 38 nested interrupt IDs, legacy MFD dummy-client model, and the required Linux 6.18 conversion. The confirmed reference map is charger/MFD 0x49, MUIC 0x25 and fuel gauge 0x71 on the same adapter; the parent interrupt is documented in the A13VE board evidence as AP GPIO7, active-low in the Samsung reference implementation.\n\nThe old IRQ code uses legacy global IRQ descriptors and GPIO APIs and distributes status/mask handling across three I2C clients. A single regmap-irq block cannot simply represent these separate register banks. The new port must implement a managed multi-bank IRQ domain and explicit child IRQ resources. The charger driver also depends on Samsung battery/MUIC/PD policy APIs and must be redesigned around standard Linux power_supply and USB frameworks.\n\nNo MFD parent, IRQ domain or charger power_supply driver has been added to active Linux 6.18 Kbuild yet. The standalone FG node remains disabled to avoid colliding with the legacy MFD-created 0x71 client. See [SM5714 MFD / charger / IRQ port audit](SM5714_MFD_CHARGER_IRQ_PORT_AUDIT.md).\n\n## 4. Board evidence and safe DTS disposition

The captured vendor overlay and the staged DTS fragments are not interchangeable:
- The vendor board evidence identifies an SM5714-related device at I2C3 address `0x49`, with AP GPIO7 interrupt wiring; it also describes an SM5714 flash-LED function.
- The staged downstream fragment additionally declares a separate USB-PD node at I2C0 address `0x33`, using GPIO0 and Samsung-specific pinctrl macros. This requires confirmation against the actual A13VE board overlay and physical bus topology before it can be represented in upstream DTS.
- The reference charger node is explicitly disabled. Do not enable charger support from source presence alone.
- Fuel-gauge, Type-C/PD, MUIC, flash LED and charger are separate functions. Do not assume that every function is populated or that one node at 0x49 proves the complete stack is wired.
- The downstream MT6358 DTSI cannot simply be included alongside the native upstream MT6358 binding.

No guessed IRQ polarity, regulator voltages, battery tables, thermistor values, I2C nodes or consumer supply names are introduced by this port audit.

## 5. Required implementation sequence

1. Map the exact A13VE MT6358 PMIC-wrapper parent, interrupt routing, regulator rails and existing upstream driver coverage. Add only missing board-specific regulator/consumer DTS data.
2. Split SM5714 MFD transport/IRQ from child functions. Replace private headers and APIs with upstream MFD, regmap/I2C, regmap-irq, power-supply, extcon/USB role-switch and LED-class interfaces as appropriate.
3. Port and review the SM5714 fuel gauge independently, including battery profile provenance, units, SOC/current/voltage properties, locking, IRQs, reset behavior and safe failure handling.
4. Port charger behavior independently. Remove Samsung policy dependencies only after their required behavior is mapped to standard power-supply/USB interfaces; do not guess charging limits.
5. Port MUIC/AFC/PDIC only after the actual Type-C controller topology and role-switch/TCPC contract are proven. Avoid duplicate PD controllers.
6. Add Kconfig/Makefile integration only for reviewed components. Keep charger/FG/MUIC/PD nodes disabled until the binding and board evidence agree.
7. Update the source-to-binding matrix and document every unresolved dependency. The final build/static validation remains one consolidated phase after all requested driver groups are complete.

## 6. Linux 6.18 code now added

- Added `ports/linux-6.18/drivers/power/supply/sm5714_fuel_gauge.c`, a read-only regmap/I2C power-supply driver for the separate SM5714 fuel-gauge function. It serializes the SRAM address/data access and exports SOC, voltage (now/average/OCV), current (now/average), status and temperature.
- Added `scripts/prepare_a13ve_power.sh` to copy the driver into the pinned Linux 6.18 tree and add `BATTERY_SM5714` to power-supply Kconfig and Makefile.
- The frozen workflow now invokes that integration script and the A13VE config script selects `CONFIG_BATTERY_SM5714=y`.
- Added a disabled DT fragment for the fuel-gauge secondary address: the 4.19 MFD source uses 8-bit address 0xe2, corresponding to 7-bit I2C address 0x71. It remains disabled because the old MFD implementation creates a dummy client at this address; do not instantiate both paths.
- This read-only driver is based on the Linux power-supply driver series posted to linux-pm on 11 November 2026, with local integration into this pinned 6.18 tree. The series is a submitted patch, not evidence of merge into the pinned branch.

## 7. Current result

- Source inventory: present in the porting repository.
- MT6358: use the pinned Linux 6.18 native `MFD_MT6397`, `REGULATOR_MT6358` and `RTC_DRV_MT6397` drivers; A13VE PMIC-wrapper/IRQ/rail/consumer mapping remains pending. Do not compile the downstream `misc-apis` bundle.
- SM5714 fuel gauge: new read-only 6.18 driver and Kconfig/Kbuild integration are staged. Its DT node remains disabled pending migration away from the legacy dummy-client model.
- SM5714 charger/MFD IRQ/MUIC/AFC/PD: source staged only; Samsung-private API dependencies remain unported and no Kbuild entries are enabled.
- DTS: audit only; no unverified power/charging node enabled.
- Build/CI: frozen during driver porting. No compilation, DTB build, module build or hardware test was run as part of this change.
- Release: not bootable; no AnyKernel3 package is authorized.

**Do not describe MT6358/SM5714 as completed or operational until the 6.18 code, Kconfig/Kbuild, DTS bindings, final consolidated build and device validation are all complete.**
