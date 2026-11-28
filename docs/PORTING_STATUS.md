# Porting status

**Current state: source pins identified; device port not started; not bootable.**

| Stage | State | Exit evidence |
|---|---|---|
| Mainline version pin | PASS | Immutable commit Makefile = 6.18.0 |
| A13VE reference version | PASS | `kernel/Makefile` = 4.19.191 |
| Pin exact A13VE source commit | PASS | `a4a0eb7c1b6c84f614ac2671f1bb4da6828de6ad` |
| DTS inventory and board comparison | IN PROGRESS | Generic MT6768 DTS inventoried; board/LK comparison still required |
| Boot chain / image format audit | PENDING | Partition layout, header, cmdline, DTB/DTBO evidence |
| Driver/API dependency audit | IN PROGRESS | Upstream MT6768 DTSI, clocks, power domains, MT6358 AUXADC and Panfrost presence checked; subsystem API mapping pending |
| A13VE defconfig audit | PENDING | Reviewed config diff and required symbols |
| Device-tree port | PENDING | Compiles and passes structural checks |
| Kernel build | BLOCKED | All static critical gates pass |
| Boot test on SM-A137F | NOT TESTED | Captured boot logs and successful userspace |
| Peripheral runtime tests | NOT TESTED | Per-subsystem hardware evidence |
| AnyKernel3 package | BLOCKED | Boot + safety + packaging checks pass |

Do not change a row to PASS based on assumptions, source presence, or compilation
alone. Attach commit IDs, logs, test commands, and device identifiers (model only)
to the corresponding evidence.

## Required sequence

Source integrity → A13VE inventory → API/dependency audit → DTS/boot audit →
config audit → static gate → build → hardware boot → subsystem tests → package.

## Findings captured\n\nSee [A13VE_REFERENCE_AUDIT.md](A13VE_REFERENCE_AUDIT.md) for verified defconfig, DTS, memory, reserved-memory, camera and Wi-Fi findings. See [MAINLINE_618_AUDIT.md](MAINLINE_618_AUDIT.md) for upstream MT6768 driver coverage and gaps. The 6768/6765 Wi-Fi ID mismatch is unresolved.\n\n## Immediate blockers

1. Resolve the exact commit SHA of the A13VE 4.19 reference.
2. Inventory its actual DTS, defconfig, boot image assumptions, and vendor drivers.
3. Establish which MT6768 upstream drivers exist at the pinned 6.18 commit.
4. Determine whether the A13VE bootloader can load the proposed arm64 Image/DTB
   arrangement. Do not infer this from Android userspace bitness.
