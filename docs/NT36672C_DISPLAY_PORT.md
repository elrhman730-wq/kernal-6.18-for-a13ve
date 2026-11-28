# A13VE CSOT NT36672C DRM panel port

This is the first real display-driver port candidate for the Samsung Galaxy
A13 VE (SM-A137F). It reuses the exact vendor command table from:

- Repository: `AlfCraft07/android_kernel_samsung_mt6768-k419`
- Branch: `legion-mt6768`
- Source file: `drivers/misc/mediatek/lcm/smcdsd_panel/panels/a13ve_nt36672c_csot_param.h`

The driver converts the vendor sequence executor to Linux 6.18
`mipi_dsi_dcs_write_buffer()`, uses DRM panel callbacks, and carries over
the A13VE regulator/reset ordering and KTZ8864 I2C register tables.

## Device-tree contract

The eventual DSI panel node must provide:

- `compatible = "samsung,a13ve-nt36672c-csot"`
- `vddi-supply`, `vsp-supply`, and `vsn-supply`
- `reset-gpios` with GPIO_ACTIVE_LOW semantics
- `bias-controller = <&lcd_bias>`, where `lcd_bias` is the I2C client at
  address `0x11` on the A13VE display-bias I2C bus.

The original source describes 1080x2408, 4 DSI lanes, burst video mode,
horizontal porches 98/10/18, vertical porches 10/2/10, and a 1125 Mbps
DSI data-rate target. The DRM mode clock is derived from those porches at
60 Hz. Re-check the actual panel refresh/clock against live bootloader
handoff and the MTK DSI host before enabling the node.

## Important limitations

- This port targets the CSOT / NT36672C variant only. The BOE / HX83112F
  panel is a separate alternative and must not be enabled simultaneously.
- The KTZ8864 sequence is transferred, but the I2C bus/node and regulator
  wiring still need to be represented in the A13VE Linux 6.18 DTS.
- This is not proof that the MTK DRM/DSI host pipeline is fully operational.
- Do not enable this panel node, build a flashable ZIP, or flash it until
  the DT bindings, DSI host integration, bias IC, and real-device timing
  have been validated.

The CI workflow compiles this driver's object against the pinned 6.18 tree.
That is a compile/API check, not a bootability claim.
