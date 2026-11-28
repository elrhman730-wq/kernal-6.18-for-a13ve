# MT6768 display-host port — findings from Samsung 4.19 source

The pinned Linux 6.18 DRM panel candidate is not sufficient to drive the A13VE
display. Inspection of the pinned upstream tree found that
`drivers/gpu/drm/mediatek/mtk_dsi.c` has match entries for MT2701, MT8173,
MT8183, MT8186 and MT8188, but **no MT6768 DSI-host compatible**. The MT6768
MMSYS/clock/pinctrl/IOMMU support does not add the missing DSI host.

## Vendor source preserved

The original Samsung MT6768 display subsystem is preserved under
`reference/4.19.325/mt6768-display/`, sourced from
`AlfCraft07/android_kernel_samsung_mt6768-k419`, branch `legion-mt6768`:

- `ddp_dsi.c`, `ddp_dsi.h`, `ddp_reg_dsi.h`, `ddp_reg_mipi.h`
- `ddp_clkmgr.c/.h`, `ddp_drv.c/.h`, `ddp_info.c/.h`, `ddp_irq.c/.h`
- `ddp_mutex.c/.h`, `ddp_path.c/.h`, `ddp_ovl.c/.h`
- `ddp_rdma_ex.c/.h`, `ddp_wdma_ex.c/.h`, `ddp_reg.h`, `ddp_hal.h`
- `ddp_log.h`, `ddp_m4u.c/.h`, `ddp_manager.c/.h`,
  `ddp_disp_bdg.c/.h`, `ddp_pwm_mux.c`, `ddp_dpi.c/.h`

## Why the 4.19 driver cannot be copied into 6.18

The vendor DSI code is not a self-contained host driver. It depends on the
Samsung/MediaTek display stack and legacy interfaces, including:

- `DISP_MODULE_ENUM`, `cmdqRecStruct`, `primary_display` and vendor CMDQ
  helpers;
- `mtkfb.h`, `disp_helper.h`, `disp_drv_platform.h`,
  `disp_drv_log.h`, `smi_public.h` and vendor M4U interfaces;
- `mt-plat/sync_write.h`, `mach/mt_gpio.h`, `cust_gpio_usage.h`,
  `disp_dts_gpio.h` and old direct register mapping;
- the vendor display path manager, overlay/RDMA/WDMA/mutex/IRQ and clock
  managers.

These are not Linux 6.18 DRM interfaces. Copying the vendor files into
`drivers/gpu/drm/mediatek` would create an unmaintainable partial port and
could break unrelated DRM code.

## Required Linux 6.18 implementation

1. Implement an MT6768-specific `mipi_dsi_host` platform driver using
   `devm_platform_ioremap_resource()`, named clocks, resets, runtime PM and
   proper interrupt handling.
2. Port the MT6768 DSI PHY / MIPI PLL setup and timing calculations from
   vendor source into the upstream PHY/clock frameworks. Validate lane rate,
   escape clock, HS prepare/zero/trail/exit and PLL lock on hardware.
3. Integrate the host with the upstream MediaTek MMSYS, CMDQ, SMI and IOMMU
   frameworks. Replace vendor path-manager calls with DRM atomic components,
   bridges/encoders and upstream component binding.
4. Define and validate the DSI graph in the A13VE DTS, including exact
   controller register ranges, clocks, resets, interrupts, power domains,
   PHY and panel endpoint.
5. Connect the CSOT NT36672C and BOE HX83112F panel drivers as mutually
   exclusive variants, with verified module ID and KTZ8864 power/backlight.
6. Validate cold boot, handoff, modeset, brightness, suspend/resume and
   repeated power cycles on the actual SM-A137F.

## Release gate

Until this host and PHY port exists and passes hardware tests, the A13VE panel
driver is compile-only. The current DTS skeleton and AnyKernel3 CI artifact
must not be flashed.
