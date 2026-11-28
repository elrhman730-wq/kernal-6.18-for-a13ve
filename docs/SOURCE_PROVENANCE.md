# Source provenance

## Mainline base

- Repository: https://github.com/mt6768-mainline/linux
- Immutable commit: `c75a6bdd2a48359f1f099e5dc26859a4e8a6613d`
- Verified `Makefile`: VERSION=6, PATCHLEVEL=18, SUBLEVEL=0.
- Do not substitute the repository's `cleanup` branch: it was independently
  inspected and is Linux 7.4.0-rc4, not the intended 6.18 base.

## Samsung A13VE reference

- Repository: https://github.com/SavedByLight-WIP/android_kernel_samsung_a13ve_mt6768
- Ref currently used for inventory: `master`.
- Kernel subtree: `kernel/` (not repository root).
- Verified `kernel/Makefile`: Linux 4.19.191.
- This branch is mutable. Before any reproducible port/build, resolve and pin
  its exact commit SHA; never treat the branch name as an immutable source lock.

## Research notes

- Repository: https://github.com/hataketsu/mt6768-mainline-notes
- Notes document work on Xiaomi Redmi 9 / MT6769T (lancelot).
- Useful for upstream MTK subsystem findings and patch leads only.
- Not evidence that A13VE's board wiring, DT, reserved memory, peripherals,
  firmware, or boot chain are compatible.

## Known limitations

- The notes explicitly describe the Gen4m Wi-Fi port as compile-clean but not
  tested on real hardware. It must not be marked working for A13VE.
- Battery/PMIC notes describe measured behavior on the author's device and
  must be independently checked against A13VE's PMIC, charger, battery and DTS.
- Panfrost notes describe specific 6.18 backports and performance observations;
  applicability must be checked against the exact pinned source.
