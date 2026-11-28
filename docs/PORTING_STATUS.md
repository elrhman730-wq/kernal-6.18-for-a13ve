# Porting status

**Current state: authoritative sources pinned; A13VE 4.19.325 DTS/defconfig snapshot hash-verified in CI; Linux 6.18 device port not yet implemented; not bootable.**

| Stage | State | Exit evidence |
|---|---|---|
| Mainline version pin | PASS | Immutable commit Makefile = 6.18.0 |
| A13VE reference version | PASS | Root Makefile = 4.19.325 |
| Pin exact A13VE source commit | PASS | `27c5f42442b993197b3a52a1a549d245da68d8b0` |
| A13VE DTS/defconfig source inventory | PASS | A13VE board DTS and overlay fragments identified |\n| A13VE reference snapshot integrity | PASS | CI verified 8 pinned Git blob hashes byte-for-byte |
| Live-device DTS / memory map validation | PENDING | Live FDT, DTBO selection, LK memory map |
| Driver/API dependency audit | IN PROGRESS | Upstream SoC support and board-only vendor dependencies mapped; subsystem API porting pending |
| Boot chain / image format audit | PENDING | Partition layout, header, cmdline, DTB/DTBO evidence |
| A13VE defconfig port audit | PENDING | Reviewed 4.19-to-6.18 config mapping and required symbols |
| Device-tree port | BLOCKED | Requires live board/DTBO and memory evidence before authoring |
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
3. Translate A13VE panel, camera, PMIC, touchscreen and connectivity descriptions to Linux 6.18 bindings/drivers.
4. Determine whether the A13VE bootloader accepts the proposed arm64 Image/DTB arrangement. Do not infer this from Android userspace bitness.
