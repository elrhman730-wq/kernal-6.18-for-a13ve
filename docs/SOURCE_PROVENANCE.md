# Source provenance

## Mainline Linux 6.18 base

- Repository: https://github.com/mt6768-mainline/linux
- Immutable commit: `c75a6bdd2a48359f1f099e5dc26859a4e8a6613d`
- Verified Makefile: VERSION=6, PATCHLEVEL=18, SUBLEVEL=0.
- Do not substitute the repository's `cleanup` branch; it was independently inspected as Linux 7.4.0-rc4, not the intended 6.18 base.

## Samsung Galaxy A13VE reference (authoritative device source)

- Repository: https://github.com/AlfCraft07/android_kernel_samsung_mt6768-k419
- Branch used for inspection: `legion-mt6768`
- Immutable inspected commit: `27c5f42442b993197b3a52a1a549d245da68d8b0`
- Kernel source is at repository root (not a `kernel/` subdirectory).
- Verified root `Makefile`: VERSION=4, PATCHLEVEL=19, SUBLEVEL=325.
- Verified A13VE board DTS: `arch/arm64/boot/dts/mediatek/a13ve/a13ve_eur_open_w00_r00.dts`, blob `97e9fcf044ed3961bce456d7199287660cbbf408`.
- Verified A13VE defconfig: `arch/arm64/configs/a13ve_defconfig`.
- The branch name is mutable; use the immutable commit above for reproducible audits and builds.

## Research notes

- Repository: https://github.com/hataketsu/mt6768-mainline-notes
- Notes include work on Xiaomi Redmi 9 / MT6769T (lancelot).
- Use only for upstream MTK subsystem research and patch leads, not as evidence of A13VE board wiring, memory map, peripherals, firmware, or boot-chain compatibility.

## Porting constraints

- Keep the A13VE board DTS and the sibling K69 board fragments distinct. A fragment from another board family is not A13VE evidence unless the active include chain proves it.
- The Gen4m Wi-Fi port is not considered functional based on compile-only evidence.
- Battery/PMIC behavior and GPU/Panfrost notes from other devices require independent A13VE verification.
