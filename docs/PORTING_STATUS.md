# Porting status

**Current state: source pins identified; static A13VE DTS/device inventory completed; device port not started; not bootable.**

| Stage | State | Exit evidence |
|---|---|---|
| Mainline version pin | PASS | Immutable commit Makefile = 6.18.0 |
| A13VE reference version | PASS | `kernel/Makefile` = 4.19.191 |
| Pin exact A13VE source commit | PASS | `a4a0eb7c1b6c84f614ac2671f1bb4da6828de6ad` |
| Static DTS and board-source inventory | PASS | A13VE overlay/common/camera/display fragments inventoried |
| Live-device DTS / memory map validation | PENDING | Live FDT, DTBO selection, LK memory map |
| Driver/API dependency audit | IN PROGRESS | SoC support and board-only vendor dependencies mapped; subsystem API porting pending |
| Boot chain / image format audit | PENDING | Partition layout, header, cmdline, DTB/DTBO evidence |
| A13VE defconfig audit | PENDING | Reviewed config diff and required symbols |
| Device-tree port | PENDING | Compiles and passes schema/structural checks |
| Kernel build | BLOCKED | Required static gates pass |
| Boot test on SM-A137F | NOT TESTED | Captured boot logs and successful userspace |
| Peripheral runtime tests | NOT TESTED | Per-subsystem hardware evidence |
| AnyKernel3 package | BLOCKED | Boot + safety + packaging checks pass |

Do not change a row to PASS based on assumptions, source presence, or compilation alone. Attach commit IDs, logs, test commands, and device identifiers (model only) to the corresponding evidence.

## Audit reports

- [DTS and device-driver audit](DTS_DEVICE_DRIVER_AUDIT.md): exact A13VE overlay chain, five camera modules, panel variants, touch, PMIC/fuel gauge, audio, memory and upstream 6.18 gaps.
- [A13VE reference audit](A13VE_REFERENCE_AUDIT.md): defconfig, generic SoC DTS and Wi-Fi ID discrepancy.
- [Mainline 6.18 audit](MAINLINE_618_AUDIT.md): upstream MT6768 DTSI and driver coverage.

## Required sequence

Source integrity → A13VE inventory → API/dependency audit → live DTS/boot audit → config audit → static gate → build → hardware boot → subsystem tests → package.

## Immediate blockers

1. Capture live FDT/DTB and DTBO selection from the actual SM-A137F.
2. Verify the physical RAM map and every reserved-memory region against LK/live evidence.
3. Translate the A13VE-specific panel, camera, PMIC, touchscreen and connectivity descriptions to upstream 6.18 bindings/drivers.
4. Determine whether the A13VE bootloader accepts the proposed arm64 Image/DTB arrangement. Do not infer this from Android userspace bitness.
