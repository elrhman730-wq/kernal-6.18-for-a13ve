# Galaxy A13 (SM-A137F / MT6768) — Linux 6.18 bring-up

> **Status: bring-up scaffold only. Not a bootable kernel. Do not flash.**

This repository tracks a device-specific Linux 6.18 port. Source provenance,
static compatibility evidence, build validation, and real-device validation are
separate gates. A successful compiler run is not proof that the phone can boot
or that its peripherals work.

## Pinned inputs

- Mainline base: `mt6768-mainline/linux`, commit
  `c75a6bdd2a48359f1f099e5dc26859a4e8a6613d` (Linux 6.18.0).
- Authoritative A13VE reference: `AlfCraft07/android_kernel_samsung_mt6768-k419`,
  branch `legion-mt6768`, immutable commit
  `27c5f42442b993197b3a52a1a549d245da68d8b0` (Linux 4.19.325).
- The A13VE reference contains the board DTS at
  `arch/arm64/boot/dts/mediatek/a13ve/a13ve_eur_open_w00_r00.dts`
  and `arch/arm64/configs/a13ve_defconfig`.
- Research notes: `hataketsu/mt6768-mainline-notes`. These concern other
  MT6768-family hardware and are not A13VE board evidence.

## Safety rules

1. Never copy another device's DTS, memory map, boot arguments, panel, camera,
   touch, Wi-Fi, or power configuration without A13VE-specific evidence.
2. Every imported driver needs Kconfig/Makefile wiring, API adaptation,
   dependencies, firmware requirements, and recorded runtime validation.
3. No flashable release while any critical audit is pending or failed.
4. A successful compile does not prove boot, camera, Wi-Fi, modem, charging,
   suspend, or peripheral support.
5. Preserve the stock boot image and a tested recovery path for hardware tests.

## Bring-up stages

1. Source integrity and exact version checks.
2. Inventory A13VE 4.19 DTS, defconfig, drivers, and vendor interfaces.
3. Compare Linux 6.18 APIs and available MTK upstream drivers.
4. Port A13VE-specific DTS and only drivers supported by evidence.
5. Run static compatibility gates and build tests.
6. Validate boot and each hardware block on the actual SM-A137F.
7. Package AnyKernel3 only after device-validation sign-off.

See [docs/MT6768_DSI_HOST_PORTING.md](docs/MT6768_DSI_HOST_PORTING.md),
See [docs/MT6768_UPSTREAM_COMPONENTS.md](docs/MT6768_UPSTREAM_COMPONENTS.md),
See [docs/PORTING_STATUS.md](docs/PORTING_STATUS.md),
[docs/COMPATIBILITY_MATRIX.md](docs/COMPATIBILITY_MATRIX.md),
[docs/SOURCE_PROVENANCE.md](docs/SOURCE_PROVENANCE.md),
[docs/A13VE_REFERENCE_AUDIT.md](docs/A13VE_REFERENCE_AUDIT.md),
[docs/MAINLINE_618_AUDIT.md](docs/MAINLINE_618_AUDIT.md),
[docs/DTS_DEVICE_DRIVER_AUDIT.md](docs/DTS_DEVICE_DRIVER_AUDIT.md), and
[docs/DEVICE_TEST_PLAN.md](docs/DEVICE_TEST_PLAN.md).
