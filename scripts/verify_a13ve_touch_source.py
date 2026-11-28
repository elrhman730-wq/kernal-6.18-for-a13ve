#!/usr/bin/env python3
"""Verify the exact A13VE Novatek NT36523 SPI touchscreen source declaration.

This is a source-inventory gate only. It does not claim that the controller,
SPI host, driver, firmware, or hardware runtime path is ported to Linux 6.18.
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
DTS = ROOT / "reference/4.19.325/arch/arm64/boot/dts/mediatek/a13ve/a13ve_eur_open_w00_r00.dts"


def main() -> int:
    if not DTS.is_file():
        print(f"::error::Missing pinned A13VE DTS: {DTS.relative_to(ROOT)}")
        return 1

    text = DTS.read_text(errors="replace")
    checks = {
        "A13VE source identifies NT36523 SPI fragment":
            "input_nt36523_spi.dtsi" in text,
        "A13VE SPI4 controller enabled":
            bool(re.search(r"&spi4\s*\{(?:(?!\n\};).)*status\s*=\s*[\"']okay[\"']", text, re.S)),
        "Novatek SPI compatible matches vendor declaration":
            'compatible = "novatek,NVT-ts-spi";' in text,
        "Novatek node uses chip-select zero":
            bool(re.search(r"novatek@0\s*\{(?:(?!\n\t};).)*reg\s*=\s*<0>", text, re.S)),
        "Vendor SPI clock is 9.6 MHz":
            "spi-max-frequency = <9600000>;" in text,
        "Reset GPIO is A13VE GPIO4":
            "novatek,reset-gpio = <SEC_GPIO_REF(AP,pio,4) 0x00>;" in text,
        "IRQ GPIO is A13VE GPIO10":
            "novatek,irq-gpio = <SEC_GPIO_REF(AP,pio,10) 0x2002>;" in text,
        "Touch resolution is 1080x2408":
            "novatek,resolution = <1080 2408>;" in text,
        "A13VE source explicitly flags this fragment for correction":
            "NEED TO FIX IF YOU WANT USE THIS" in text,
    }

    failed = False
    for label, ok in checks.items():
        print(f"{'PASS' if ok else 'FAIL'}: {label}")
        failed |= not ok

    print("BOUNDARY: this proves source declarations only; it does not prove the live DTBO, fitted controller, Linux 6.18 SPI host, driver API port, firmware, or runtime.")
    print("BOUNDARY: NT36672C is the display-panel family label in this repository; it must not be substituted for the NT36523 touchscreen.")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
