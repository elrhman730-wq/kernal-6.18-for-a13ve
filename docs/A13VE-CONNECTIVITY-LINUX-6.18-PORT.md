# A13VE MT6768 connectivity port map

The 4.19 source is not a generic MediaTek Wi-Fi/BT/GNSS stack. Its platform configuration selects `MTK_COMBO_CHIP_CONSYS_6768`, uses the MediaTek WLAN gen4m stack, and routes Bluetooth/GNSS through the vendor WMT/STP connectivity framework. The platform-specific source has been staged under `ports/linux-6.18/vendor/mediatek-connectivity/`.

## Confirmed 4.19 source facts

- Platform selection: `MTK_COMBO_CHIP_CONSYS_6768` in the vendor connectivity Kconfig.
- WLAN implementation: `wlan/core/gen4m`, with an MT6768 platform layer. The vendor Makefile sets the gen4m host interface to `axi`, derives `WLAN_CHIP_ID=6768`, and selects IP set 1; this is not a generic SDIO MT76 device.
- Bluetooth and GPS use the common WMT/STP initialisation path; they are not interchangeable with an arbitrary UART HCI or standalone GNSS receiver driver.
- The vendor Makefile maps FM platform ID 6768 to the MT6631 family, and selects the `connac1x` Bluetooth platform.
- The vendor GPS stack includes conninfra, DMA, reserved-memory, power-control, interrupt and subsystem-reset layers. It is not a simple UART NMEA receiver.
- Required platform details include conninfra registers, clocks, reset sequencing, EMI/reserved-memory layout, DMA/IOMMU, interrupt routing, firmware and WMT transport.

## Linux 6.18 port status

The MT6768 mainline baseline does not contain a drop-in replacement for this complete vendor CONSYS/WMT/gen4m stack. The staged files are source references only and are deliberately not wired into Kbuild. The existing upstream Bluetooth UART and generic MediaTek GNSS drivers target different interfaces/chip families and must not be enabled as if they supported this A13VE combo chip.

Next steps are to port the shared CONSYS power/clock/IRQ/EMI layer first, then the WMT transport, then Bluetooth and GNSS clients, and finally the gen4m WLAN datapath. Firmware and calibration must be recovered from the matching stock A13VE firmware. A source copy or successful generic MT6768 build does not prove Wi-Fi, Bluetooth or GNSS operation.
