# SM5714 MFD / charger / IRQ port audit

Target: Samsung Galaxy A13 4G (SM-A137F / A13VE), MT6768, Linux 6.18.0.
This is a source-level implementation audit. It does not claim a working charger or IRQ controller.

## Confirmed hardware map from the Samsung SM5714 reference

The Samsung reference splits SM5714 into three I2C functions on the same adapter:
- Charger/MFD anchor: 7-bit address 0x49 (vendor 8-bit address 0x92).
- MUIC: 7-bit address 0x25 (vendor 8-bit address 0x4a).
- Fuel gauge: 7-bit address 0x71 (vendor 8-bit address 0xe2).

The charger function contains the global interrupt source register at 0x00, five charger interrupt status bytes at 0x01..0x05, and five masks at 0x07..0x0b. MUIC has two interrupt status bytes at 0x01..0x02 and masks at 0x03..0x04. Fuel gauge interrupt status/mask are 16-bit registers at 0x02/0x04. The global source bits are MUIC bit 0, charger bit 1, and fuel gauge bit 2.

The A13VE vendor board evidence identifies the parent device on I2C3 at 0x49 and AP GPIO7 as its interrupt input. The reference IRQ is active-low and threaded/oneshot. Confirm pinctrl and the actual Linux IRQ mapping against the final A13VE DTS before enabling it.

## Legacy IRQ behavior that must be preserved

The 4.19 driver:
1. Reads charger register 0x00 to identify which function raised the shared interrupt.
2. Reads the appropriate interrupt status block: five bytes from charger, two bytes from MUIC, or a 16-bit FG status.
3. Applies per-source mask state and dispatches 38 logical nested IRQs (MUIC 0..10, charger 11..36, FG 37).
4. Serializes mask updates and uses a special FG mask bit while reading its interrupt status.

The old implementation uses a global IRQ descriptor allocation, legacy gpio APIs, irq_set_chip_and_handler, and Samsung-private child callbacks. These are not to be copied unchanged into 6.18. The port must use a managed GPIO descriptor/parent IRQ, a Linux IRQ domain and nested threaded handling, with correct mask cache synchronization and teardown. Because the status registers span three I2C addresses, a single regmap-irq instance cannot be assumed to cover all banks; use a reviewed multi-regmap IRQ controller or a custom domain with explicit per-bank regmaps.

## MFD transport and child layout

The legacy parent creates dummy I2C clients at 0x71 and 0x25 from the 0x49 charger client, validates the FG and MUIC IDs, initializes IRQ handling, then registers MFD children named sm5714-muic, sm5714-fuelgauge, sm5714-charger and optionally sm5714-fled.

Linux 6.18 port requirements:
- Use managed dummy-client creation/unregistration with strict error unwinding; never create a second 0x71 client while the standalone fuel-gauge node is instantiated.
- Share the parent state and the three regmaps with child devices through MFD cells/platform data or device properties.
- Replace Samsung private global IRQ numbering with explicit MFD resources mapped through the new IRQ domain.
- Validate all three function IDs and I2C capabilities before publishing children.
- Ensure parent suspend/resume, wakeup configuration and remove paths unwind all IRQ/client/child resources.

## Charger port boundary

The Samsung charger source is not a safe drop-in. It depends on Samsung battery policy (sec_charging_common.h), MUIC notifier APIs, PD manual-JIG hooks, factory/LP-charge globals, Samsung power-supply property conventions, and vendor operation-mode coordination. The Linux 6.18 charger port must use the standard power_supply properties and USB role/charger detection interfaces available in the actual board stack.

Do not copy or enable the vendor register-programming policy until A13VE battery limits, float voltage, input-current limits, thermal limits, boost/OTG wiring and watchdog policy are traced to authoritative board data. In particular, do not infer charging current or voltage from the maximum register range in the vendor driver.

## Current repository disposition

- The independent read-only SM5714 fuel-gauge driver remains present as a separate source, but its standalone DT node remains disabled.
- No active SM5714 MFD parent, Linux 6.18 IRQ domain, or charger power_supply driver is added by this audit.
- The vendor reference sources remain archival and are not wired into Linux 6.18 Kbuild.
- No DTS node is enabled, no config is selected, and no build, CI, static test or hardware test is run.

## Exit criteria for the actual port

1. Implement and review the three-function MFD parent and managed I2C/regmap ownership.
2. Implement the multi-bank IRQ domain and all documented interrupt sources; map the parent interrupt using the confirmed GPIO7 active-low board wiring.
3. Port charger properties and event handling to standard Linux power_supply/USB frameworks without Samsung-private dependencies.
4. Resolve the 0x71 conflict by choosing exactly one FG instantiation model (MFD child or standalone I2C node).
5. Add reviewed Kconfig/Kbuild and disabled-by-default DTS bindings; validate schema and compile only in the final authorized consolidated build phase.
6. Keep charger activation disabled until battery safety constraints and hardware validation are complete.
