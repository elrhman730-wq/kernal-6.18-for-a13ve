# A13VE Linux 6.18 driver-port progress — source audit

This is a source-level progress record. It does not claim that a driver is
ported, compiled, or operational. Build/test workflows remain disabled by
request until all driver groups are ready.

Pinned target: `mt6768-mainline/linux`
`c75a6bdd2a48359f1f099e5dc26859a4e8a6613d` (Linux 6.18.0).

Pinned vendor reference: `AlfCraft07/android_kernel_samsung_mt6768-k419`
`27c5f42442b993197b3a52a1a549d245da68d8b0` (4.19.325).

## 1. Novatek NT36523 SPI touchscreen

### Confirmed vendor-side facts

- The source is under
  `reference/4.19.325/device-drivers/drivers/input/touchscreen/novatek/nt36523_spi/`.
- `nt36xxx.c` is 111,755 bytes and contains Samsung SEC input integration,
  global singleton state, legacy GPIO APIs, vendor SPI controller data,
  panel/LCD-ID callbacks, factory/proc interfaces, firmware update, watchdog
  recovery and custom suspend/low-power paths.
- `nt36xxx.h` directly includes Samsung `sec_input.h`, optional MediaTek
  `mt_spi.h`, and old SPI platform data. The old driver is not a portable
  Linux 6.18 driver as-is.
- SPI protocol uses 0xFF page selection, a 7-bit register offset, read/write
  command bit handling and an extra read status/dummy byte. Reads check the
  returned status byte and retry up to three times.
- Touch report data is not the simple six-byte generic Novatek report assumed
  by the upstream NT36672A driver: the vendor source declares a 65-byte
  checksum packet, parses Samsung-specific coordinate records and carries
  additional status/proximity/gesture payload.
- Firmware upload parses NVT partition metadata, uploads ILM/DLM and overlay
  partitions in chunks, programs checksums, then waits for controller reset
  state. This behavior must be preserved with strict firmware bounds checks.
- The vendor memory-map header contains NT36528, NT36526, NT36675, NT36672A,
  NT36772, NT36525 and NT36676F tables. The exact map selected by the A13VE
  NT36523 controller must be proven from chip trim/PID logic; a similar model
  name is not sufficient.
- Vendor DT uses firmware names
  `tsp_novatek/nt36672_a13ve_csot.bin` and
  `tsp_novatek/nt36672_a13ve_csot_mp.bin`, with LCD ID 0x4bf240. The
  firmware binaries are not in the checked-in source snapshot.

### Linux 6.18 comparison

The pinned 6.18 tree already has a generic Novatek core and SPI transport:
`drivers/input/touchscreen/novatek-nvt-ts-core.c`,
`novatek-nvt-ts-spi.c`, and `novatek-nvt-ts.h`.
The SPI driver only advertises `novatek,nt36672a-ts` and supplies an
NT36672A memory map. Its generic core expects a different parameter block
and six-byte-per-contact report format. Therefore it cannot safely be enabled
for the A13VE NT36523 node by changing only the compatible string.

### Port decision

- Reuse the upstream SPI/regmap transport pattern only after reconciling its
  wire framing with the vendor's 0xFF page protocol.
- Add an NT36523-specific chip-data/memory-map and report parser only after
  the exact controller PID, memory map, firmware metadata and report format
  are established from the vendor code.
- Replace the global singleton with per-device state; use devm resources,
  descriptor GPIOs, regulator_bulk APIs, threaded IRQ and Linux 6.18 PM.
- Remove Samsung factory/proc/secure-touch dependencies from the core. Keep
  optional factory diagnostics isolated behind a separately designed ABI.
- Do not add an active OF compatible or enable a DTS node until the exact
  protocol and firmware are established.

Status: **source audit complete; actual 6.18 NT36523 port remains pending**.

## 2. MT6358 / SM5714 / KTZ8864 and board power

### MT6358

- Linux 6.18 native MT6358 MFD, regulator, RTC and AUXADC support is the
  preferred implementation baseline; do not fork it without a demonstrated
  missing A13VE function.
- Downstream PMIC API headers/sources and a vendor DTSI are staged under
  `ports/linux-6.18/vendor/mt6358/`; they are reference material, not active
  Kbuild sources. The vendor API bundle depends on private MediaTek/Samsung
  PMIC-wrapper, battery/charger, SSPM and platform interfaces. Its
  `pmic_api.c` is an empty placeholder.
- The vendor DTSI's `&main_pmic` layout and interrupt identifiers have not
  been reconciled with the exact upstream PMIC-wrapper and regulator binding.
- A13VE rail names, voltage constraints, always-on policy, PMIC IRQ routing
  and all consumer supplies remain to be mapped from board evidence.

### SM5714

- Added a read-only Linux 6.18 fuel-gauge driver under `ports/linux-6.18/drivers/power/supply/sm5714_fuel_gauge.c` and an integration script that adds its Kconfig/Kbuild entries. It reports battery status, SOC, voltage, current and temperature through power_supply. It is not yet compiled or enabled by a live board DT node.
- A disabled standalone DT fragment records the secondary FG address (8-bit 0xe2 / 7-bit 0x71). Do not enable it while a legacy MFD dummy-client path reserves the same address.

- Added a Linux 6.18 MFD parent at
  `ports/linux-6.18/drivers/mfd/sm5714/sm5714-core.c`. It owns managed
  regmaps for the 0x49 charger, 0x25 MUIC and 0x71 fuel-gauge banks, validates
  device IDs, and uses a 38-entry Linux IRQ domain with independent masks
  for the seven 8-bit MUIC/charger banks plus the 16-bit FG mask bank.
- Added the shared active-low threaded IRQ handler, per-bank status reads,
  nested IRQ dispatch, managed dummy I2C clients, and explicit child IRQ
  resources. The MFD parent now owns 0x71; the standalone FG DT node remains
  disabled to prevent duplicate I2C ownership.
- Added `ports/linux-6.18/drivers/power/supply/sm5714_charger.c`, a standard
  read-only power_supply child reporting ONLINE, PRESENT, STATUS and HEALTH.
  It requests VBUS_POK, DONE, TOPOFF, CHGON, NOBAT and BATOVP nested IRQs and
  calls power_supply_changed(). No charge-current/voltage or OTG programming
  is exposed.
- Added MFD/charger Kconfig/Kbuild integration to
  `scripts/prepare_a13ve_power.sh` and selected the required symbols in
  `scripts/configure_a13ve_618.sh`. The board node is supplied as a disabled
  fragment under `ports/linux-6.18/vendor/sm5714/dts/`.
- MUIC/AFC/PD policy, writable charger controls, and the FG power_supply child
  are still separate porting tasks; no Samsung-private charger APIs were
  copied into the new Linux 6.18 drivers.
- The captured vendor board evidence includes SM5714 at I2C3/0x49 and AP
  GPIO7 IRQ. The staged downstream fragment's separate USB-PD node at
  I2C0/0x33 and GPIO0 must be reconciled against the board overlay before use.
- Charger is explicitly disabled in the captured reference DTS. Do not enable
  charger, fuel-gauge, MUIC or PD nodes merely because vendor source exists.

### KTZ8864 and board power

- KTZ8864 remains a distinct unported device; do not bind the upstream KTZ8866
  driver as a substitute.
- Preserve external S2MPB03 camera rails and panel bias sequencing as separate
  board resources; do not relabel them as MT6358 rails.

Status: **MT6358 native upstream MFD/regulator/RTC path selected; A13VE rail/IRQ mapping pending. SM5714 MFD parent, 38-entry nested IRQ domain and read-only charger power_supply source plus Kconfig/Kbuild integration are added but uncompiled; its DTS fragment remains disabled. MUIC/AFC/PD policy and FG power_supply child remain pending. See [SM5714 MFD / charger / IRQ port](SM5714_MFD_CHARGER_IRQ_PORT_AUDIT.md).**

## 3. S5KJN1 / GC02M1 camera and MT6768 CSI/ISP

### Confirmed board evidence

The vendor camera project labels the board M22-LTE and maps:
- camera0 / rear wide: S5KJN1, MCLK GPIO99, reset GPIO102;
- camera1 / front: S5K4HAYXF, MCLK GPIO103, reset GPIO104;
- camera2 / rear ultrawide: GC5035U;
- camera3 / depth: GC02M1B;
- camera4 / macro: GC02M1.

The vendor DTS provides camera power, MCLK, reset, I2C and EEPROM topology.
It also declares EEPROM addresses 0x50 and 0x52 and AF at 0x18, plus multiple
camera I2C controllers. Those values must be checked against the actual
SM-A137F module variant before making active upstream nodes.

The archive has complete-looking sensor source/header/setfile for S5KJN1 and
GC02M1. The S5K4HAYXF, GC5035U and GC02M1B files explicitly include dummy
implementations; they are not usable sensor drivers.

### Linux 6.18 comparison

The pinned upstream tree has MT6768 CAM clock support but no matching
MT6768 camera/CSI/SENINF/ISP implementation under the expected MediaTek
camera framework paths, and no S5KJN1 or GC02M1 sensor drivers. Generic
V4L2 sensor drivers alone cannot create the missing CAMSYS/CSI/ISP pipeline.

### Port decision

- First map the MT6768 camera register blocks, interrupts, clocks, resets,
  power domains, larbs/SMI and IOMMU from the vendor source to 6.18.
- Build the CAMSYS/CSI receiver and ISP plumbing as V4L2/media-controller
  components before registering sensor endpoints.
- Port only the real S5KJN1 and GC02M1 sensor drivers to V4L2 subdevices;
  preserve mode tables and verify their provenance.
- Do not promote dummy sensors to supported status.
- Translate camera rail/reset/MCLK sequences and media graph endpoints from
  A13VE-specific evidence; leave unverified module variants disabled.

Status: **board inventory and power/clock topology extracted; CSI/ISP and
sensor V4L2 ports pending**.

## 4. MT6768 ASoC and AW88230

- Vendor board DTS places AW88230 at I2C6/0x34, IRQ GPIO112, and attaches it
  to the MediaTek speaker-codec sound node.
- The generic upstream tree has MT6768 audio clock support and MT6358 codec
  foundations, but no exact A13VE machine card or AW88230 match was identified.
- The AW88261 driver is not evidence of AW88230 register/protocol compatibility.
- Port requires AFE memif/DAI/DSP/SCP dependencies, machine DAI links, widgets,
  routes, headset/accdet and exact AW88230 amplifier register/firmware handling.
- Keep the speaker amplifier node disabled until its exact compatible and
  ASoC component driver exist.

Status: **board wiring extracted; MT6768 ASoC machine/AFE and AW88230 ports pending**.

## 5. Wi-Fi / Bluetooth / GNSS

- Vendor source audit records MediaTek CONNSYS Gen4m / MT6631-family references
  and a WLAN chip-ID 6765 versus platform 6768 discrepancy.
- The pinned 6.18 tree has no MT6631 or MediaTek CONNSYS implementation in
  the audited paths. A generic MT76 driver is not a substitute for this
  vendor transport/firmware/shared-memory contract.
- Need exact combo-chip ID/revision, bus transport, firmware/calibration files,
  CONNSYS power/clock/IRQ sequence and separate BT HCI/GNSS interfaces.
- Keep WLAN/BT/GNSS disabled until the exact silicon and firmware ABI are
  resolved. Do not fabricate firmware names or calibration data.

Status: **chip family discrepancy recorded; actual connectivity stack pending**.

## 6. MT6768 SPI host / DSI host / DTS

- The upstream DSI host match table audited for this target does not include
  MT6768. The upstream MIPI DSI PHY driver has SoC-specific match data and
  must not be treated as MT6768 support merely because the generic framework
  exists.
- Port the MT6768 DSI host/PHY timing, PLL and reset logic into the upstream
  DRM/MIPI-DSI and PHY frameworks. Vendor DDP code depends on old private
  path manager, CMDQ and M4U interfaces and cannot be copied wholesale.
- Confirm MT6768 SPI host controller registers, clocks, pinctrl, DMA and IRQ
  behavior before adding a controller compatible. The Novatek driver must not
  be made to depend on vendor `controller_data` structures.
- The A13VE panel reference specifies CSOT NT36672C ID 0x4bf240, 1080x2408,
  four DSI lanes and data rate 1125. The alternate BOE HX83112F has a different
  panel ID and timing and must remain mutually exclusive.
- The conservative DTB skeleton intentionally omits memory/reserved-memory
  and active peripherals. It is not a bootable device tree.
- Live FDT/DTBO selection, memory map, bootargs, pinmux and power providers
  remain prerequisites for an accurate board DTS.

Status: **DTS evidence indexed; MT6768 SPI/DSI host and complete board DTS
remain pending**.

## Overall status

| Workstream | Current state |
|---|---|
| Novatek NT36523 SPI | Source/API audit; no complete 6.18 driver yet |
| MT6358 | Reuse upstream baseline; A13VE rail map pending |
| SM5714 | No upstream driver; exact vendor port pending |
| KTZ8864 | No upstream driver; exact part port pending |
| S5KJN1 / GC02M1 | Vendor source exists; V4L2 conversion pending |
| CSI / ISP | MT6768 framework port pending |
| ASoC / AW88230 | Board wiring known; driver/card pending |
| Wi-Fi / BT / GNSS | Chip identity and firmware ABI unresolved |
| SPI / DSI hosts | MT6768-specific host/PHY ports pending |
| DTS | Conservative skeleton only; not bootable |

No tests/builds were run to produce this source audit. The workflow remains
manual-only with its build job disabled. Do not enable hardware nodes or
publish a flashable image until the relevant drivers and board resources are
actually implemented and reviewed.


## SM5714 MFD / charger / shared IRQ follow-up

A dedicated source-level audit is recorded in
[SM5714_MFD_CHARGER_IRQ_PORT_AUDIT.md](SM5714_MFD_CHARGER_IRQ_PORT_AUDIT.md).
It maps the three I2C functions (charger/MFD 0x49, MUIC 0x25, FG 0x71),
the global interrupt-source bits, the charger/MUIC/FG interrupt banks and
the 38 logical nested IRQs. The A13VE board evidence maps the parent to
I2C3 and AP GPIO7; the Samsung reference configures the parent interrupt
active-low and threaded/oneshot.

This is an audit milestone, not a completed driver port. The Linux 6.18
MFD parent, managed multi-client/regmap ownership, multi-bank IRQ domain,
MFD child IRQ resources and charger power_supply implementation remain
unimplemented. The old implementation's global IRQ descriptors, legacy GPIO
calls and Samsung-private battery/MUIC/PD APIs must not be copied unchanged.
No Kbuild/config/DTS activation or build/test/CI was performed.
