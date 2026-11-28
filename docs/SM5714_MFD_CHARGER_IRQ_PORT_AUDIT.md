# SM5714 MFD / charger / IRQ Linux 6.18 port

Target: Samsung Galaxy A13 4G (SM-A137F / A13VE), MT6768.
Vendor reference: `AlfCraft07/android_kernel_samsung_mt6768-k419` at
`27c5f42442b993197b3a52a1a549d245da68d8b0` (4.19.325).
Target: `mt6768-mainline/linux` at
`c75a6bdd2a48359f1f099e5dc26859a4e8a6613d` (6.18.0).

## Implemented in the port repository

- `ports/linux-6.18/drivers/mfd/sm5714/sm5714-core.c`: new Linux 6.18 MFD
  parent. Uses managed I2C dummy clients and regmaps for the charger (0x49),
  MUIC (0x25), and fuel gauge (0x71) functions. It validates the charger and
  MUIC IDs and checks the FG register access before publishing children.
- The shared IRQ controller is a Linux IRQ domain with 38 hardware IRQ IDs.
  It keeps separate mask banks for MUIC1/2, charger1..5 and the 16-bit FG
  interrupt mask. The threaded parent handler reads the shared source byte,
  reads only the asserted function banks, applies cached masks, and dispatches
  nested IRQs. The FG status read is serialized with the temporary mask bit
  required by the reference implementation.
- `ports/linux-6.18/drivers/power/supply/sm5714_charger.c`: new standard
  power_supply child. It exposes ONLINE, PRESENT, STATUS and HEALTH from the
  documented status bits and requests the VBUS_POK, DONE, TOPOFF, CHGON,
  NOBAT and BATOVP nested IRQs. It is intentionally read-only: no charging
  voltage/current, watchdog, boost or OTG register programming is exposed.
- `ports/linux-6.18/include/linux/mfd/sm5714.h`: shared parent/regmap state.
- `scripts/prepare_a13ve_power.sh`: stages the MFD and charger sources,
  installs the shared header, and inserts their Kconfig/Kbuild entries into
  the pinned Linux 6.18 tree alongside the existing read-only FG source.
- `scripts/configure_a13ve_618.sh`: selects and verifies MFD_SM5714 and
  CHARGER_SM5714 in the A13VE configuration.
- `ports/linux-6.18/vendor/sm5714/dts/sm5714-mfd-upstream.dtsi`: disabled
  A13VE node using the confirmed I2C3/0x49 and GPIO7 active-low reference map.
  It is not included or enabled in the conservative board DTS.

## Register and IRQ mapping

The Samsung reference maps the charger/MFD, MUIC and FG I2C functions to
7-bit addresses 0x49, 0x25 and 0x71. The global interrupt-source bits are
MUIC bit 0, charger bit 1 and FG bit 2. The 38 nested IDs are preserved:
MUIC 0..10, charger 11..36 and FG low-voltage 37. Status banks are read from
charger 0x01..0x05, MUIC 0x01..0x02 and FG 16-bit register 0x02; mask banks
are charger 0x07..0x0b, MUIC 0x03..0x04 and FG 16-bit register 0x04.

The MFD parent owns the 0x71 dummy client and masks the FG bank until the
fuel-gauge driver is migrated to an MFD child. Do not add a standalone active
0x71 I2C node at the same time.

## Safety and activation

The charger child only reports hardware status and interrupt changes. It
does not set charge current, float voltage, input current, boost voltage,
OTG current, watchdog policy or battery thermal limits. Those values remain
under the existing Android charging stack until the board battery profile
and all power/USB ownership are ported and reviewed.

The DT fragment is disabled. No live board node was enabled. The workflow's
build job remains frozen by the existing project policy; no kernel build,
DTB build, CI run or hardware test was started for this change.


## Linux 6.18 staged implementation update

The repository now contains the active port sources at:
- `ports/linux-6.18/drivers/mfd/sm5714/sm5714-core.c`: managed MUIC/FG dummy clients, three regmaps (FG uses 16-bit little-endian values), device-ID checks, GPIO-descriptor parent IRQ, IRQ domain, charger MFD child resources and teardown.
- `ports/linux-6.18/include/linux/mfd/sm5714.h`: shared parent state used by the charger child.
- `ports/linux-6.18/drivers/power/supply/sm5714_charger.c`: read-only power_supply interface with status bits cross-checked against the vendor charger implementation and six nested charger IRQ notifications.
- `scripts/prepare_a13ve_power.sh`: installs the MFD/charger sources and adds Kconfig/Kbuild entries; `scripts/configure_a13ve_618.sh` selects the symbols.

A source review caught and fixed an IRQ-domain off-by-one in the nested IRQ unmask callback: hwirq 37 (FG low-voltage) is now included in the valid range. The driver still has no build or runtime validation; the DTS parent node remains disabled. The MFD parent owns 0x71, so the standalone FG node must remain disabled whenever this MFD parent is instantiated.
