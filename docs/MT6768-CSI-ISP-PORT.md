# MT6768 / A13VE CSI-2 and ISP integration status

## Verified 4.19 board facts

Reference: `reference/4.19.325/arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_camera_00.dtsi`.

- The board configures camera MCLK, reset GPIOs, pinctrl and sensor rails through the legacy `kd_camera_hw1` MediaTek vendor framework.
- It identifies S5KJN1 as rear wide and GC02M1 as rear macro in vendor camera metadata.
- Legacy I2C children such as `camera_main_mtk` and `camera_main_four_mtk` are not standard V4L2 sensor subdevices and do not describe CSI-2 endpoints.
- This board file is a reference only; it must not be copied wholesale into a mainline DTS.

## Linux 6.18 target audit

The staged target contains sensor-side V4L2 candidates under `drivers/media/i2c/`, but no MediaTek SENINF/CSI receiver, ISP/imgsys or camsys implementation under `drivers/media/`. There is therefore no receiver to bind sensor endpoints to and no capture/DMA pipeline to expose frames.

No guessed `compatible`, MMIO range, IRQ, clock, reset, IOMMU port, CSI lane mapping or ISP register layout is introduced. Sensor setfiles and the legacy `kd_camera_hw1` node cannot establish those values.

## Required port sequence

1. Recover the exact MT6768 host implementation from the pinned 4.19 source or a matching MT6768 vendor kernel: SENINF/CSI receiver, ISP/imgsys/camsys, DMA, IRQ, clock/reset, larb/IOMMU and power-domain dependencies.
2. Port each block to Linux 6.18 media/V4L2, runtime-PM, regmap, clk, reset-controller, IOMMU and DMA APIs while preserving register offsets and interrupt semantics.
3. Add Kconfig/Makefile integration only after real host sources and dependencies are present.
4. Describe the board graph with sensor `ports/endpoint` nodes and matching CSI receiver endpoints, exact lane count/order/polarity/link frequency, regulators, clocks, reset GPIOs and I2C addresses after cross-checking module wiring.
5. Connect receiver output to the real ISP/capture node, including media-bus formats, DMA formats, IOMMU/larb routing and buffer ownership.
6. Validate async graph binding, media topology, stream-on/off, CSI errors, frame sequence/timestamps, exposure and sustained capture on device.

## Gate

Run `python3 scripts/check_a13ve_csi_isp.py <linux-6.18-tree>`. It exits with status 2 while either the receiver or ISP host driver is missing, preventing sensor-only work from being reported as a complete camera port.

**Status: BLOCKED at host-pipeline source acquisition.** Sensor candidates and board reference metadata exist; CSI receiver, ISP pipeline, standard media graph and hardware validation are not complete.
