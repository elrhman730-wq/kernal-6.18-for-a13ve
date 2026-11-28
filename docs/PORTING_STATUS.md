# Porting status

**Current state: Linux 6.18.0 source pinned as a submodule; first A13VE CSOT NT36672C DRM panel port candidate added; panel-object/DTB CI validation in progress. Still not a bootable device port.**

| Stage | State | Exit evidence |
|---|---|---|
| Mainline version pin | PASS | Immutable commit Makefile = 6.18.0 |
| A13VE reference version | PASS | Root Makefile = 4.19.325 |
| Pin exact A13VE source commit | PASS | `27c5f42442b993197b3a52a1a549d245da68d8b0` |
| A13VE DTS/defconfig source inventory | PASS | A13VE board DTS and overlay fragments identified |\n| A13VE reference snapshot integrity | PASS | CI verified 8 pinned Git blob hashes byte-for-byte |
| Live-device DTS / memory map validation | PENDING | Live FDT, DTBO selection, LK memory map |
| Driver/API dependency audit | IN PROGRESS | First NT36672C CSOT DRM panel candidate staged; KTZ8864 sequence and DSI command table carried over; CI compile pending; HX83112F alternative not ported |
| Boot chain / image format audit | PENDING | Partition layout, header, cmdline, DTB/DTBO evidence |
| A13VE defconfig port audit | PENDING | Reviewed 4.19-to-6.18 config mapping and required symbols |
| Device-tree port | BLOCKED | Conservative skeleton only; live board/DTBO and memory evidence required; panel supplies/bias phandle not yet wired |
| Kernel build | BLOCKED | No complete A13VE 6.18 board integration |
| Boot test on SM-A137F | NOT TESTED | Captured boot logs and successful userspace |
| Peripheral runtime tests | NOT TESTED | Per-subsystem hardware evidence |
| AnyKernel3 package | BLOCKED | Boot + safety + packaging checks pass |

Do not change a row to PASS based on source presence, compilation, or assumptions alone. Attach commit IDs, logs, test commands, and model-only device identifiers to evidence.

## Audit reports

- [DTS and device-driver audit](DTS_DEVICE_DRIVER_AUDIT.md)
- [A13VE reference audit](A13VE_REFERENCE_AUDIT.md)
- [Mainline 6.18 audit](MAINLINE_618_AUDIT.md)
- [Source provenance](SOURCE_PROVENANCE.md)

## Required sequence

Source integrity → A13VE DTS/driver inventory → API/dependency audit → live DTS/boot audit → config audit → static gate → DTB/kernel build → hardware boot → subsystem tests → package.

## Immediate blockers

1. Capture live FDT/DTB and DTBO selection from the actual SM-A137F.
2. Verify physical RAM and every reserved-memory region against LK/live evidence.
3. Validate the NT36672C panel candidate against CI; wire its vddi/vsp/vsn/reset and KTZ8864 phandle only after confirming live DTB/DTBO; then continue camera, PMIC, touchscreen and connectivity ports.
4. Determine whether the A13VE bootloader accepts the proposed arm64 Image/DTB arrangement. Do not infer this from Android userspace bitness.
