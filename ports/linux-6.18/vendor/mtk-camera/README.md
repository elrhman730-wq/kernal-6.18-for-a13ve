# A13VE MT6768 camera source staging

These files are source-provenance inputs copied from
`AlfCraft07/android_kernel_samsung_mt6768-k419`, branch `legion-mt6768`,
project `aav_v13ve`.

## Imported sensor candidates

- `sensors/s5kjn1/`: Samsung S5KJN1 rear sensor driver, header and setfile.
- `sensors/gc02m1/`: GalaxyCore GC02M1 sensor driver, header and setfile.

## Imported vendor framework dependencies

- `include/`: MediaTek `kd_imgsensor` API headers and Samsung sysfs adapter.
- `platform/`: A13VE MT6768 camera GPIO, MCLK, regulator and sensor configuration support.
- `calibration/`: A13VE EEPROM/calibration and vendor ROM configuration for S5KJN1 and GC02M1.

## Port status

This is a **vendor source staging area**, not a Linux 6.18 V4L2 port. The sensor files still depend on the legacy MediaTek `kd_imgsensor` framework, its sensor-manager ABI, vendor I2C helpers, and the MT6768 camera/SENINF/ISP pipeline. They are deliberately not added to Linux 6.18 Kbuild yet. Do not treat their presence as camera support or attempt to flash them.

The next porting stage must:
1. map each sensor to a standard V4L2 I2C subdevice with runtime-PM/regulator/clock/GPIO handling;
2. translate the sensor mode tables, link frequencies, pixel rates, CSI-2 lane configuration and media-bus formats;
3. port EEPROM/OTP calibration through the Linux nvmem framework;
4. integrate the MT6768 SENINF/CSI receiver and ISP pipeline, or prove a supported upstream pipeline exists;
5. compile the sensor objects and validate stream-on/off, exposure and frame timing on hardware.

The MT6768 upstream tree does not gain a working camera pipeline merely by compiling a sensor subdevice. Sensor and ISP readiness must be tracked separately.
