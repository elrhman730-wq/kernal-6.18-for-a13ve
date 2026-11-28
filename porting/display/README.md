# A13VE display bring-up — Linux 6.18

**State: source audit / port specification only. No panel driver is enabled and no
flashable kernel is produced by this document.**

Target: Samsung Galaxy A13 SM-A137F (A13VE), MT6768, Linux 6.18.0.
Reference: Samsung A13VE Linux 4.19.325 source pinned in this repository.

## 1. Board facts recovered from the A13VE reference

The A13VE LCD fragment selects the Samsung vendor panel binding
`samsung,mtk-dsi-panel`. The CSOT variant is identified as NT36672C with
panel ID `0x4BF240`; the alternate BOE variant is HX83112F with panel ID
`0x4B6230`.

Common display characteristics recorded by the source audit:

- 1080 × 2408 pixels.
- Four-lane MIPI-DSI, burst video mode.
- Reset GPIO 45.
- Backlight-enable GPIO 28.
- LCD VDDI GPIO 25.
- Positive bias VSP GPIO 160.
- Negative bias VSN GPIO 152.
- Panel connection GPIO 92.
- LCD-bias I2C device at bus I2C2, address `0x11` (KTZ8864 integration
  still requires exact driver/binding verification).

These are downstream Samsung GPIO numbers and vendor properties. They must
not be copied verbatim into an upstream MT6768 DTS until the 6.18 pinctrl
provider numbering, GPIO controller mapping, regulator providers, and live
DTB/DTBO selection have been verified.

## 2. Panel variants — mutually exclusive

| Variant | Panel driver family | Panel ID | Source firmware / selection |
|---|---|---:|---|
| CSOT | Novatek NT36672C | `0x4BF240` | A13VE source identifies CSOT |
| BOE | Himax HX83112F | `0x4B6230` | A13VE source marks this path as requiring fixes |

Do not enable both variants in one board description. Do not infer the active
panel from the phone model alone. Record the actual panel ID and selected DTBO
from the stock device before selecting the 6.18 panel node.

## 3. Linux 6.18 porting strategy

1. Reuse the upstream MediaTek DSI host and DRM bridge/panel framework already
   present in the pinned 6.18 source; do not transplant Samsung's vendor
   `samsung,mtk-dsi-panel` framework.
2. Implement the selected panel as a standard DRM panel driver (or use an
   existing upstream driver only after comparing its exact command table).
3. Translate the A13VE power sequence into regulator/GPIO operations:
   VDDI, VSP, VSN, reset, panel enable, and backlight. Preserve verified
   delays and rollback ordering from the exact vendor panel source.
4. Verify DSI lane count, pixel format, video mode, sync flags, clock rates,
   command mode transitions, sleep-out/display-on sequence, and panel timings.
5. Port the I2C2 bias IC only after its exact chip identity, register sequence,
   regulator constraints, and reset/enable wiring are confirmed.
6. Add Kconfig/Makefile entries only for a complete driver implementation.
   Keep unverified variants disabled.
7. Build the panel object, link the DRM stack, run DT schema checks, then
   validate cold boot, suspend/resume, brightness, and repeated display cycles
   on the actual SM-A137F.

## 4. Blocking evidence

The repository's checked-in A13VE source snapshot does not currently include
the complete LCD fragment and vendor panel command table needed to reproduce
the exact NT36672C/HX83112F initialization sequences. The static audit records
the board-level characteristics, but that is insufficient to write a correct
panel driver. The following must be recovered from the pinned 4.19 source and
matched against the stock device:

- Full `display_lcd_a13ve_common.dtsi` and included panel-specific fragments.
- Exact NT36672C CSOT DSI command/init table and reset/sleep timing.
- Exact HX83112F BOE command table if that variant is required.
- KTZ8864 (or confirmed bias-IC) register sequence and regulator constraints.
- Live DTB/DTBO, panel ID, GPIO mapping, and active panel variant.

Until those are available, a guessed command table or guessed power timing
could leave the display blank or cause hardware stress. Therefore this
specification deliberately does not add an enabled panel node or claim a
working display port.

## 5. Acceptance criteria

- [ ] Exact active panel variant confirmed from live DTB/DTBO or panel ID.
- [ ] Full vendor init sequence and power timing recovered and reviewed.
- [ ] Upstream 6.18 binding and GPIO/regulator mapping validated.
- [ ] Panel driver builds with no warnings/errors and is linked into the kernel.
- [ ] DTB compiles and passes applicable schema checks.
- [ ] Cold boot, brightness, suspend/resume, and repeated enable/disable pass.
- [ ] No display-related regressions in dmesg or DRM state.

**Release gate:** display remains PENDING until all applicable static checks and
real-device tests pass. Kernel ZIP / AnyKernel3 packaging remains blocked.
