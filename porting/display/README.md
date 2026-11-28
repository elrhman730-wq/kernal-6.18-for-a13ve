# A13VE display port — Linux 6.18

**Status: NT36672C CSOT first-pass DRM port staged; compile/runtime validation pending. HX83112F remains separate and not yet ported. This is not a flashable kernel.**

Target: Samsung Galaxy A13 SM-A137F / A13VE, MT6768.
Vendor reference: `AlfCraft07/android_kernel_samsung_mt6768-k419`, branch
`legion-mt6768`, commit `27c5f42442b993197b3a52a1a549d245da68d8b0`
(Linux 4.19.325).

## 1. Exact Samsung source recovered

The full A13VE panel sources were recovered from
`drivers/misc/mediatek/lcm/smcdsd_panel/panels/` and preserved under
`reference/4.19.325/vendor-display/`:

- `a13ve_nt36672c_csot.c`
- `a13ve_nt36672c_csot_param.h`
- `a13ve_hx83112f_boe.c`
- `a13ve_hx83112f_boe_param.h`
- Original panel Kconfig and Makefile fragments.

The NT36672C parameter header contains 375 numbered vendor DSI command
payloads, sleep-out/sleep-in and display-on/off sequences, brightness mapping,
and the KTZ8864 init/exit register tables. The original driver also confirms
the order and retry behavior of DSI transfers.

## 2. Board facts from display_lcd_a13ve_common.dtsi

| Property | CSOT NT36672C |
|---|---:|
| Panel ID | `0x4BF240` |
| Resolution | 1080 × 2408 |
| DSI | 4 lanes, burst video |
| Horizontal sync / back / front porch | 10 / 18 / 98 |
| Vertical sync / back / front porch | 2 / 10 / 10 |
| Vendor DSI data rate | 1125 |
| Physical size | 68 × 153 mm |
| Reset GPIO | 45, active high |
| Backlight enable GPIO | 28 |
| VDDI GPIO | 25 |
| VSP GPIO | 160 |
| VSN GPIO | 152 |
| Panel connection detect GPIO | 92 |
| Bias I2C | I2C2, address `0x11` |

The Samsung vendor DTS selects `nt36672c_csot` with ID mask
`0xFFFFFF` and expected value `0x4BF240`. The alternate BOE entry is
`hx83112f_boe`, ID `0x4B6230`. They are mutually exclusive panel variants.

The upstream port must use the upstream MT6768 GPIO/pinctrl provider mapping
and regulator framework. The Samsung GPIO numbers above are reference values,
not yet approved as upstream GPIO specifiers.

## 3. NT36672C Linux 6.18 port staged

- Driver: `porting/display/panel-samsung-a13ve-nt36672c.c`
- Vendor command data: `porting/display/panel-samsung-a13ve-nt36672c-param.h`
- Staging helper: `scripts/prepare_a13ve_display.sh`
- Kconfig symbol: `DRM_PANEL_SAMSUNG_A13VE_NT36672C`
- OF compatible: `samsung,a13ve-nt36672c-csot`

The driver translates the Samsung sequence tables to
`mipi_dsi_dcs_write_buffer()`, implements DRM panel prepare/enable/disable/
unprepare callbacks, exposes the 1080×2408 preferred mode, adds a backlight
device, and translates the KTZ8864 register table through an I2C phandle named
`bias-controller`.

The reset sequence is active-high and follows the vendor order:
high 1 ms, low 3 ms, high 10 ms after the initial 1 ms guard. Power-on order is
VDDI, KTZ8864 init, VSP, VSN; power-off reverses the bias rails before VDDI.
The vendor DSI command table is retained rather than approximated.

The mode clock is calculated from the vendor porch totals for a nominal 60 Hz
mode. This is a derived timing value and still needs confirmation against the
stock live mode / display controller configuration.

## 4. Build and integration

The current workflow stages the driver into the pinned Linux submodule,
adds its Kconfig/Makefile entry, enables the panel config, and compiles the
panel object. It also builds the conservative A13VE DTB skeleton.

A successful object build proves API-level compilation only. It does not
prove that the panel powers on or that the full MT6768 DSI host can drive it.
The board DTS still needs a verified DSI host graph, regulator definitions,
KTZ8864 binding, reset GPIO mapping, and selected panel node before runtime
testing.

## 5. Remaining blockers

- Run the updated GitHub Actions build and resolve all compiler/API errors.
- Validate the panel clock, DSI data rate, format, mode flags, and timing
  against stock bootloader handoff / live device state.
- Implement or reuse a proper KTZ8864 regulator/backlight driver; do not rely
  on an unverified I2C phandle binding as final board integration.
- Verify upstream pinctrl and GPIO mappings before creating the enabled
  A13VE panel DTS node.
- Confirm the actual installed panel ID before selecting CSOT.
- Port HX83112F BOE as a separate driver and separate DT compatible after
  the CSOT path has been compile-checked.

## 6. Acceptance gates

- [ ] NT36672C object compiles cleanly on pinned Linux 6.18.
- [ ] DSI host and panel graph validate in DT.
- [ ] KTZ8864 power sequencing is handled by a validated driver.
- [ ] Live panel ID confirms CSOT `0x4BF240`.
- [ ] Cold boot, brightness, suspend/resume, and repeated power cycles pass.
- [ ] No DRM/DSI/panel errors in kernel logs.
- [ ] HX83112F is independently ported and remains disabled unless selected.

**Release gate:** no AnyKernel3 ZIP or flashable release until board integration
and real-device display validation pass.
