# Linux 6.18 MT6768 upstream baseline audit

Inspected at immutable base commit
`c75a6bdd2a48359f1f099e5dc26859a4e8a6613d`.

## Confirmed upstream building blocks

The pinned tree contains:
- `arch/arm64/boot/dts/mediatek/mt6768.dtsi` (SoC-level MT6768 description).
- `drivers/clk/mediatek/clk-mt6768.c` (MT6768 clock controller).
- `drivers/pmdomain/mediatek/mtk-pm-domains.c` and
  `mt6768-pm-domains.h` (MT6768 power domains).
- `drivers/iio/adc/mt6359-auxadc.c`, with an MT6358 compatible entry.
- DRM Panfrost source under `drivers/gpu/drm/panfrost/`.

This is a useful SoC baseline: we should reuse upstream MT6768 support and
avoid dragging downstream 4.19 implementations into 6.18 where an upstream
driver already covers the same hardware.

## Important gaps / boundaries

- The pinned tree has the generic MT6768 SoC DTSI, but the expected
  `arch/arm64/boot/dts/mediatek/mt6768.dts` board file was not present.
  A13VE needs its own board DTS layered on the SoC description.
- The Xiaomi lancelot common DTSI in the same tree is explicitly a Xiaomi
  board description. It is not a substitute for Samsung A13 board wiring.
- The existence of Panfrost source does not establish the exact A13VE GPU
  revision, firmware availability, power sequencing, OPP table, or IOMMU
  behavior. The 6.19 Panfrost fixes described in the research notes are
  separate candidates and need review/backport tests against this exact 6.18
  commit before use.
- The MT6358 AUXADC driver is present, but that alone does not provide a
  complete fuel gauge or charger. The research notes report no mainline
  MT6358/MT6768 battery/charger driver and identify SMB1351 as the downstream
  charger. Confirm the exact A13VE charger IC and battery path before porting.

## Porting policy

Use the upstream MT6768 DTSI and upstream SoC drivers as the starting point.
Only add board-specific DTS nodes for hardware verified on SM-A137F. For each
downstream-only block, document why upstream support is absent, which private
interfaces/firmware it requires, and how it will be tested. Do not import
large vendor frameworks merely because the old defconfig selected them.
