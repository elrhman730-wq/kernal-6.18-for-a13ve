# Porting status

**Current state: Linux 6.18.0 source pinned; A13VE driver sources and board evidence are being ported. Build/CI is frozen during driver transfer. Not a bootable device port.**

| Stage | State | Exit evidence |
|---|---|---|
| Mainline version pin | PASS | Immutable commit Makefile = 6.18.0 |
| A13VE reference version | PASS | Root Makefile = 4.19.325 |
| Pin exact A13VE source commit | PASS | `27c5f42442b993197b3a52a1a549d245da68d8b0` |
| A13VE DTS/defconfig source inventory | PASS | A13VE board DTS and overlay fragments identified |\n| A13VE reference snapshot integrity | PASS | CI verified 8 pinned Git blob hashes byte-for-byte |
| Live-device DTS / memory map validation | PENDING | Live FDT, DTBO selection, LK memory map |
| NT36523 source transfer | PASS | Eight A13VE 4.19 driver/Kconfig/Makefile files copied byte-identically into `ports/linux-6.18/...`; CI stages them into Linux 6.18 tree |\n| NT36523 Linux 6.18 API port | BLOCKED | Samsung `sec_input`, secure-touch, panel-notifier and vendor SPI hooks need isolation/adaptation; not enabled or compiled yet |
| MT6358 source/reference staging | PASS | Vendor PMIC API sources, headers and DTS captured under `ports/linux-6.18/vendor/mt6358`; upstream MFD/regulator/RTC references staged separately |
| MT6358 Linux 6.18 integration | UPSTREAM BASELINE SELECTED | Use native MFD_MT6397, REGULATOR_MT6358 and RTC_DRV_MT6397; A13VE PMIC-wrapper, IRQ and rail mapping pending; downstream API bundle is not built |
| SM5714 source staging | PASS | MFD/IRQ, charger, fuel-gauge, MUIC, Kconfig/Makefiles and DTS fragments staged under `ports/linux-6.18/vendor/sm5714` |
| SM5714 MFD/charger/MUIC/PD port | AUDITED / PORT PENDING | MFD/charger/IRQ source-level audit added; confirmed three I2C function addresses and multi-bank IRQ layout. No Linux 6.18 MFD parent, IRQ domain or charger driver is implemented or wired into Kbuild; only the separate read-only FG driver exists |
| A13VE power DTS audit | PASS (inventory only) | SM5714 MFD at I2C 0x49, IRQ AP/pio/7, USB-PD at 0x33 and fuel gauge enabled; charger node is explicitly disabled in the reference overlay; do not enable without battery-stack validation |\n| Driver/API dependency audit | IN PROGRESS | NT36672C panel candidate staged; NT36523 source transfer staged; KTZ8864/DSI and other subsystem ports remain incomplete |
| Boot chain / image format audit | PENDING | Partition layout, header, cmdline, DTB/DTBO evidence |
| A13VE defconfig port audit | PENDING | Reviewed 4.19-to-6.18 config mapping and required symbols |
| Device-tree port | BLOCKED | Conservative skeleton only; live board/DTBO and memory evidence required; panel supplies/bias phandle not yet wired |
| Kernel build | BLOCKED | No complete A13VE 6.18 board integration |
| Boot test on SM-A137F | NOT TESTED | Captured boot logs and successful userspace |
| Peripheral runtime tests | NOT TESTED | Per-subsystem hardware evidence |
| AnyKernel3 package | BLOCKED | Boot + safety + packaging checks pass |

Do not change a row to PASS based on source presence, compilation, or assumptions alone. Attach commit IDs, logs, test commands, and model-only device identifiers to evidence.

## Audit reports

- [MT6358 / SM5714 Linux 6.18 port audit](MT6358_SM5714_LINUX_618_PORT_AUDIT.md)\n- [SM5714 MFD / charger / IRQ port audit](SM5714_MFD_CHARGER_IRQ_PORT_AUDIT.md)

- [DTS and device-driver audit](DTS_DEVICE_DRIVER_AUDIT.md)
- [A13VE reference audit](A13VE_REFERENCE_AUDIT.md)
- [Mainline 6.18 audit](MAINLINE_618_AUDIT.md)
- [Source provenance](SOURCE_PROVENANCE.md)

## Required sequence

Source integrity → A13VE DTS/driver inventory → API/dependency audit → live DTS/boot audit → config audit → static gate → DTB/kernel build → hardware boot → subsystem tests → package.

## Immediate blockers

1. Capture live FDT/DTB and DTBO selection from the actual SM-A137F.
2. Verify physical RAM and every reserved-memory region against LK/live evidence.
3. Finish NT36523 Linux 6.18 API adaptation. For power, map A13VE MT6358 rails/IRQs onto native 6.18 support and port SM5714 MFD/IRQ/charger/fuel-gauge/MUIC/PD away from Samsung-private APIs; preserve unverified power nodes disabled. The build/CI workflow is manual-only and its build job is explicitly frozen until all driver groups are ready.
4. Determine whether the A13VE bootloader accepts the proposed arm64 Image/DTB arrangement. Do not infer this from Android userspace bitness.
