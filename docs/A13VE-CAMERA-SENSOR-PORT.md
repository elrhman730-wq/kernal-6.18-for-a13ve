# A13VE camera sensor timings recovered from the 4.19 board source

Source files:
- `reference/4.19.325/arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_camera_00.dtsi`
- `ports/linux-6.18/vendor/mtk-camera/sensors/s5kjn1/`
- `ports/linux-6.18/vendor/mtk-camera/sensors/gc02m1/`
- `ports/linux-6.18/vendor/mtk-camera/platform/imgsensor_cfg_table.c`

## S5KJN1 rear wide

- Sensor ID: `0x38e1`; vendor write ID `0x5a` (7-bit I2C address `0x2d`).
- MCLK: 26 MHz; MIPI: 4 lanes; vendor MIPI pixel rate: 577.2 MHz.
- Preview/capture: 4080x3060, HTS 5200, VTS 3565, PCLK 563.33 MHz, 30 fps.
- Video: 4080x2296 at 30 fps.
- High-speed: 2032x1148 at 120 fps.
- Custom1: 2032x1524 at 60 fps.
- Remosaic custom2: 8160x6120 at 10 fps, HTS 8688, VTS 6284.
- Power order from A13VE `imgsensor_cfg_table.c`: reset asserted, DOVDD 1.8 V, DVDD 1.05 V, AFVDD 2.8 V, AVDD 2.8 V, MCLK, reset released.

## GC02M1 rear macro

- Sensor ID: `0x02e0`; vendor write IDs `0x20` and `0x6e` (7-bit addresses `0x10` and `0x37`).
- MCLK: 26 MHz; MIPI: 1 lane; vendor MIPI pixel rate: 67.6 MHz.
- Preview/capture: 1600x1200, HTS 2192, VTS 1268, PCLK 84.5 MHz, 30 fps.
- Video: 1600x900 at 30 fps.
- Custom1: 800x600 at 60 fps.
- Power order from A13VE `imgsensor_cfg_table.c`: reset asserted, DOVDD 1.8 V, DVDD 1.8 V, AVDD 2.8 V, MCLK, reset released.
- Vendor analogue gain thresholds are retained; maximum global gain is 10x.

## Port status

The V4L2 drivers in `ports/linux-6.18/drivers/media/i2c/` now use the A13VE sensor setfiles, clock rates, lane counts, timing values and power-rail order. They are compile candidates, not proof of working camera capture. Board I2C bus numbers, sensor reset GPIO phandles, regulator phandles, CSI lane mapping and the MT6768 SENINF/ISP pipeline still need exact DTS integration and hardware validation.
