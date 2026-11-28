# A13VE Linux 6.18 implementation work plan

Status: ACTIVE PORTING / BUILDS PAUSED BY REQUEST

Target: Samsung Galaxy A13 4G SM-A137F (A13VE), MediaTek MT6768.
Reference: Samsung 4.19.325 source at
`AlfCraft07/android_kernel_samsung_mt6768-k419`,
commit `27c5f42442b993197b3a52a1a549d245da68d8b0`.
Target base: `mt6768-mainline/linux`, commit
`c75a6bdd2a48359f1f099e5dc26859a4e8a6613d` (Linux 6.18.0).

This document is the implementation checklist, not a declaration that these
drivers are already ported. A source snapshot, Kconfig selection, or object
compile is not proof of a functional device driver.

## Build/CI freeze

- No GitHub Actions build, DTB build, module build, compatibility test, or
  packaging validation is to be started during the porting phase.
- The integration workflow has been changed to manual-only and its build job
  is explicitly disabled. Do not re-enable it until every implementation
  section below has been reviewed and the owner authorizes the final test pass.
- Do not create or publish a flashable AnyKernel3 ZIP during this phase.
- Static source reading and code review are permitted; do not call them tests.

## 1. Novatek SPI touchscreen — first implementation target

Board evidence: A13VE overlay describes `novatek,NVT-ts-spi` on SPI4/CS0,
9.6 MHz, reset GPIO4, IRQ GPIO10, 1080x2408 and CSOT LCD ID 0x4bf240.
Reference files are archived under
`reference/4.19.325/device-drivers/drivers/input/touchscreen/novatek/nt36523_spi/`.

Implementation tasks:
- Read the complete NT36523 source set and separate protocol/core from SPI
  transport without changing register maps, reset sequence, firmware identity,
  report format or checksum behavior.
- Replace MediaTek-private SPI structures/configuration with Linux 6.18 SPI
  APIs; use threaded IRQ, managed resources, regulator/GPIO descriptors,
  firmware loader, runtime PM and system sleep.
- Audit procfs, manufacturing-test, firmware-update and secure-function paths;
  omit unsafe or obsolete interfaces rather than carrying them blindly.
- Add a dedicated upstream Kconfig symbol and Makefile entry only after the
  source has been adapted; retain the exact OF compatible only for the
  confirmed controller.
- Keep Himax HX83112F and Melfas MIP4 alternatives disabled. The source tree
  contains competing descriptions sharing GPIO10; do not register multiple
  controllers.
- Confirm live DTB/DTBO and physical controller before enabling the node.
- Firmware binaries are not present in this archive; obtain authorized stock
  firmware and verify its identity/hash before wiring firmware requests.

Exit evidence: complete reviewed 6.18 driver source, documented API mapping,
Kconfig/Makefile integration, correct firmware contract, and hardware evidence
for SPI mode/clock, IRQ polarity, reset timing, touch reports and suspend/resume.
No compile is to be run before all driver groups are ready.

## 2. PMIC, regulators, charging and power

Board evidence: MT6358 PMIC family, MT6358 regulator/RTC/AUXADC upstream
foundations, SM5714 references for charger/fuel gauge/USB-PD, and KTZ8864
display bias/backlight device. The captured vendor DTS has charger-related
nodes that are disabled; do not enable them without proof of populated parts.

Implementation tasks:
- Reuse Linux 6.18 MT6358 MFD, regulator, RTC and AUXADC drivers where the
  exact compatible and register map match. Do not fork them without a
  demonstrated missing A13VE function.
- Port/identify the PMIC wrapper and interrupt topology, then describe exact
  regulator rails, voltage constraints, always-on/boot-on policy and consumer
  supplies from the A13VE board source.
- Identify SM5714 silicon functions and vendor driver provenance separately:
  charger, fuel gauge, Type-C/PD and flashlight are not interchangeable with
  MT6358 AUXADC.
- Audit battery profile, thermistor channels, charging limits, IRQs, USB role
  switch, PHY and power-supply framework integration.
- Implement KTZ8864 as its exact part; do not bind KTZ8866 or another similar
  part as a substitute. Connect panel bias/backlight sequencing only after
  exact I2C address, GPIO and supply wiring are confirmed.
- Preserve safe regulator-off defaults and avoid guessed voltages or rail names.

Exit evidence: source-to-binding map for every PMIC function, verified rail
consumers, interrupts and supply graph, and documented disabled/unpopulated
functions. Live hardware measurements/logs remain a later acceptance gate.

## 3. Camera sensors, CSI and ISP

Reference A13VE sensor inventory:
- S5KJN1: source/header/setfile archived.
- GC02M1: source/header/setfile archived.
- S5K4HAYXF: captured file is a dummy, not a functional driver.
- GC5035U and GC02M1B: captured files are dummy drivers, not functional.
- A13VE camera project contains vendor GPIO/MCLK and sensor power tables.

Implementation tasks:
- Inventory the full MT6768 CAMSYS, SENINF/CSI receiver, ISP, larb/SMI,
  IOMMU, clocks, resets, CMDQ and power-domain dependencies from the pinned
  4.19 source and compare each with the exact 6.18 frameworks.
- Port the actual sensor modules as V4L2 subdevices using regmap/I2C, clock,
  regulator, GPIO, runtime PM and controls. Preserve mode tables and setfiles
  only where licensing/provenance permits.
- Translate each camera's reset/PDN polarity, MCLK, rail order, delay, I2C
  address, EEPROM/AF/flash topology from the A13VE DTS; do not infer from
  sensor model alone.
- Do not create functional drivers from dummy source files. Mark those sensors
  unsupported until genuine source or complete register documentation exists.
- Define media graph endpoints, lane counts, link frequencies, CSI routing,
  async registration and media-controller entities.
- Samsung vendor userspace/ISP ABI is not assumed compatible with upstream
  V4L2; document the userspace gap instead of claiming camera support.

Exit evidence: each real sensor's V4L2 subdevice and media graph, complete
CAMSYS/CSI/ISP dependencies, correct power sequencing and a separately
documented userspace compatibility position.

## 4. Audio and amplifier

Board evidence: MT6358 codec/MT6768 AFE and AW88230 amplifier at I2C6/0x34.

Implementation tasks:
- Map MT6358 codec, MT6768 AFE, memif/DAI, clocks, interrupts, routing and
  DSP/SCP dependencies to the Linux 6.18 ASoC component APIs.
- Create the A13VE machine/card description with explicit DAI links, widgets,
  routes, jack/headset detection and codec supplies.
- Audit AW88230 exact silicon/revision and protocol. Existing AW88261 support
  is not proof of AW88230 compatibility; do not substitute it.
- Port the exact amplifier driver only from source with known provenance;
  handle firmware/calibration, I2C errors, speaker protection and safe mute.
- Keep unsupported DSP offload paths disabled and document userspace controls.

Exit evidence: complete ASoC card graph, codec/AFE DAI mapping, exact amplifier
support, firmware contract and safe speaker power/mute behavior.

## 5. Wi-Fi, Bluetooth and GNSS

Board evidence: MediaTek CONNSYS/MT6631 family references; the vendor source
audit noted a WLAN chip-ID/platform-ID discrepancy (6765 vs 6768).

Implementation tasks:
- Resolve actual combo-chip identity, silicon revision, bus/transport,
  CONNSYS generation, firmware filenames/hashes, calibration/NVRAM and
  bootloader/shared-memory contract from source and stock device evidence.
- Trace power-on/reset/clock/regulator/IRQ and connectivity infrastructure.
- Map Wi-Fi to the correct Linux 6.18 mac80211/cfg80211 or vendor-supported
  interface only after the transport and firmware ABI are proven.
- Map Bluetooth HCI transport and GNSS separately; do not assume Wi-Fi driver
  registration provides Bluetooth or GNSS.
- Preserve regulatory data and calibration; do not fabricate firmware or
  country settings.

Exit evidence: exact chip identity, complete firmware/calibration contract,
transport driver, power sequencing, and separate Wi-Fi/BT/GNSS integration
descriptions.

## 6. DTS and SoC integration

- Use the upstream MT6768 SoC DTSI as the base; do not copy the downstream
  generic memory map or reserved-memory carveouts without LK/live evidence.
- Obtain live FDT/DTB/DTBO selection, bootargs, /proc/iomem, RAM map and
  reserved-memory boundaries before defining memory nodes.
- Reconcile PMIC wrapper, regulators, clocks, resets, pinctrl, I2C/SPI/MMC,
  interrupt parents, power domains, IOMMU ports, SMI larbs and CMDQ events.
- Port missing MT6768 SPI host and DSI host/PHY support where required; the
  generic upstream match tables audited so far do not establish MT6768 host
  compatibility.
- Define display/camera/audio/connectivity graph endpoints only after their
  providers and consumers exist.
- Keep all unverified or unpopulated devices disabled. Never enable both
  touchscreen variants or both display panels.
- Validate the final DTS against upstream bindings after all drivers are ready;
  do not claim the current conservative skeleton is bootable.

## 7. Integration and final acceptance

Before the owner authorizes the final build:
- Every enabled compatible must resolve to a real 6.18 driver and binding.
- Every driver must have Kconfig/Makefile integration, dependency review,
  firmware documentation and error/remove/suspend handling.
- Every board resource must be traced to A13VE source or live-device evidence.
- Unsupported/dummy hardware must remain disabled and be listed honestly.
- Only after all driver work is complete may the final build, DT schema checks,
  module checks and packaging checks be run.
- Actual SM-A137F boot, recovery, display/touch, storage, charging, Wi-Fi/BT,
  audio, camera, thermal and suspend/resume validation are separate gates.

Current truthful status: source inventory and selected display candidate exist;
the requested Novatek, PMIC/power, camera, audio and connectivity ports are
not yet complete. This file records the implementation contract and prevents
CI from running prematurely.
