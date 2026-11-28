# SM-A137F evidence collection and safe test plan

This checklist is read-only until the explicit flash stage. Do not unlock,
wipe, flash, or alter boot partitions as part of evidence collection.

## Before any kernel experiment

- Keep a verified copy of the currently working boot image and matching DTBO.
- Record the exact firmware build, bootloader state, active slot (if applicable),
  partition labels, and current kernel release.
- Confirm a tested recovery route. Do not assume a successful recovery from
  Download Mode or recovery without having verified it.
- Never overwrite the only copy of stock boot/DTBO.

## Read-only device evidence

Collect from the currently booted stock/custom ROM:

```sh
adb shell getprop ro.product.model
adb shell getprop ro.product.device
adb shell getprop ro.build.fingerprint
adb shell uname -a
adb shell cat /proc/cmdline
adb shell cat /proc/meminfo
adb shell cat /proc/iomem
adb shell cat /proc/interrupts
adb shell cat /sys/firmware/devicetree/base/model
adb shell cat /sys/firmware/devicetree/base/compatible
adb shell ls -l /dev/block/by-name
```

For a privileged shell, capture the complete live FDT if available:

```sh
adb shell su -c 'ls -l /sys/firmware/fdt'
adb pull /sys/firmware/fdt ./sm-a137f-live.dtb
```

If the path is unavailable, do not substitute a guessed DTB. Extract the DTB
from the exact stock boot/DTBO images and record which image/partition it came
from. Preserve image hashes and do not upload private userdata.

## Boot image audit

Record:
- boot image header version and page size;
- kernel payload format/compression and load addresses;
- DTB/DTBO placement and overlay selection;
- ramdisk layout and init module load order;
- bootconfig and command-line sources;
- AVB/vbmeta relationship and partition labels;
- whether vendor_boot exists on this firmware.

The reference source notes claim a combined ramdisk in boot.img, but that claim
must be confirmed against the exact firmware being tested.

## First hardware boot acceptance

A first boot is not accepted until all are true:
- stable boot to userspace without watchdog reset or bootloop;
- all eight CPU cores online and correct memory visible;
- eMMC/storage and encryption mount correctly;
- display and touch work without relying on an unverified vendor module;
- thermal sensors report plausible values and thermal throttling works;
- charging, battery reporting, modem, Wi-Fi and Bluetooth are checked separately;
- suspend/resume and reboot pass repeated cycles;
- logs show no unresolved critical IRQ storm, regulator, IOMMU or reserved-memory
  errors.

Only after the above should AnyKernel3 packaging be considered.
