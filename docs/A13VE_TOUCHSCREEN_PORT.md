# A13VE touchscreen driver transfer — Linux 4.19 to 6.18

## Source-backed candidate

The pinned A13VE board overlay selects the Novatek SPI touchscreen node
(`novatek,NVT-ts-spi`) on SPI4. The vendor driver is preserved in
`reference/4.19.325/device-drivers/drivers/input/touchscreen/NT36672C/`.
Its firmware/protocol implementation is not interchangeable with a generic
Novatek driver solely because the vendor name matches.

The same reference tree contains competing Melfas MIP4 and unfinished Himax
descriptions. They are not enabled by this work. Do not register multiple
touchscreen controllers sharing the GPIO10 interrupt until the live DTB/DTBO
and physical controller are identified.

## Transfer work completed in this phase

- Pinned and retained the complete vendor NT36672C SPI driver source set.
- Added a repeatable audit of the A13VE active-source declaration, SPI
  transport, and vendor-only API dependencies.
- Added explicit release blockers so source presence cannot be reported as a
  successful 6.18 port.

## Required 6.18 adaptation

The 4.19 driver includes MediaTek-private SPI configuration structures,
MediaTek panel extension hooks, and legacy early-suspend paths. These must be
removed or replaced with upstream SPI, regulator/GPIO, input, firmware-loader,
PM runtime/system-sleep, and DRM notifier interfaces as appropriate. Procfs,
firmware-update and manufacturing-test interfaces need separate review;
unsafe factory interfaces should not be carried over automatically.

The driver must be split into a maintainable core and SPI transport only if
that separation reduces coupling; retain the exact Novatek protocol, reset
sequence, IRQ polarity, firmware identity, and panel-ID selection from the
A13VE source. No firmware blob is copied or redistributed by this phase.

## CI

`scripts/audit_a13ve_driver_transfer.py` verifies the immutable reference
inventory and source-backed candidate. It deliberately reports remaining
legacy API dependencies. A green audit means the source inventory is intact;
it does not mean the touchscreen driver compiles or works on Linux 6.18.

## Acceptance gates

- [ ] Port the exact A13VE Novatek SPI driver to upstream 6.18 APIs.
- [ ] Build the driver as a module with warnings reviewed.
- [ ] Validate firmware names and hashes against stock firmware extraction.
- [ ] Validate SPI4 pins, CS0, GPIO4 reset, GPIO10 IRQ and IRQ trigger from live DTB.
- [ ] Confirm panel/controller ID on the physical SM-A137F.
- [ ] Test touch, gestures, suspend/resume, firmware recovery and repeated cold boots.
