# A13VE compatibility matrix

All rows begin **PENDING**. Update only with source evidence and test records.
A driver compiling is not runtime validation.

| Block | Required investigation | Current state |
|---|---|---|
| SoC / CPU | MT6768 topology, GIC, timers, PSCI, coherency, cache | PENDING |
| Memory | RAM size, LK handoff, reserved-memory, CMA, modem/TEE carveouts | PENDING |
| Boot chain | boot header, image compression, DTB/DTBO, cmdline, AVB/bootloader | PENDING |
| Clocks / reset | clock IDs, providers, reset lines, power domains | PENDING |
| Regulators / PMIC | exact PMIC, regulator constraints, IRQ routing, MFD children | PENDING |
| Pin control / GPIO | pin groups, EINT mapping, board pin assignments | PENDING |
| Storage | eMMC, UFS (if present), partition map, fstab expectations | PENDING |
| Display | DSI host, panel, backlight, bridge, DRM pipeline | PENDING |
| GPU | Mali variant, firmware, devfreq, IOMMU, Panfrost compatibility | PENDING |
| Touch | exact controller, bus/address, IRQ/reset GPIO, firmware | PENDING |
| Camera | sensors, I2C/CCI, CSI, ISP, clocks, regulators, media graph | PENDING |
| Wi-Fi | exact combo chip, bus (SDIO/PCIe/AXI), firmware, cfg80211 | PENDING |
| Bluetooth | combo chip, transport (UART/BTIF), firmware, rfkill | PENDING |
| Modem / connectivity | CCCI, shared memory, IOMMU, CONNSYS and vendor ABI | PENDING |
| Audio | codec, ASoC machine links, amps, routing, DSP firmware | PENDING |
| Battery / charging | PMIC ADC, gauge, charger IC, USB-PD/BC, thermistors | PENDING |
| Thermal | sensors, trips, cooling devices, throttling | PENDING |
| USB | controller, PHY, role switch, Type-C/micro-USB wiring | PENDING |
| Sensors | accelerometer, gyro, proximity, light, fingerprint | PENDING |
| NFC / GNSS | presence, transport, firmware, antenna/control GPIO | PENDING |
| Suspend / resume | wake IRQs, power domains, modem and CONNSYS coordination | PENDING |
| SELinux / Android | required kernel config and Android userspace interfaces | PENDING |

## Evidence required per imported driver

- Exact source path and upstream commit.
- A13VE hardware match (compatible string, chip ID, bus/address, board wiring).
- Kconfig and Makefile dependencies, including hidden selects.
- Linux 6.18 API changes and any compatibility shim.
- Firmware filename, source, license, and load path.
- Device-tree binding validation.
- Build/link/modpost result.
- Runtime test on SM-A137F, including dmesg and functional result.
