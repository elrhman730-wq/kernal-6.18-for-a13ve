#!/usr/bin/env python3
"""Audit the exact A13VE Novatek NT36523 SPI source transfer.

This checks source provenance and board wiring only. It deliberately does not
claim that the Samsung 4.19 driver has been ported or built on Linux 6.18.
"""
from pathlib import Path
import hashlib
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
REF = ROOT / "reference/4.19.325/device-drivers/drivers/input/touchscreen/novatek/nt36523_spi"
PORT = ROOT / "ports/linux-6.18/drivers/input/touchscreen/novatek/nt36523_spi"
DTS = ROOT / "reference/4.19.325/arch/arm64/boot/dts/mediatek/a13ve/a13ve_eur_open_w00_r00.dts"

FILES = (
    "nt36xxx.c", "nt36xxx.h", "nt36xxx_mem_map.h",
    "nt36xxx_fw_update.c", "nt36xxx_ext_proc.c",
    "nt36xxx_sec_fn.c", "Makefile", "Kconfig",
)

def report(label: str, ok: bool) -> bool:
    print(f"{'PASS' if ok else 'FAIL'}: {label}")
    return ok

def main() -> int:
    ok = True
    for name in FILES:
        src, dst = REF / name, PORT / name
        exists = src.is_file() and dst.is_file()
        same = exists and hashlib.sha256(src.read_bytes()).digest() == hashlib.sha256(dst.read_bytes()).digest()
        ok &= report(f"{name} transferred byte-identically from A13VE 4.19 reference", same)
        if not same:
            continue

    if not all((PORT / name).is_file() for name in FILES):
        print("BLOCKER: incomplete NT36523 source transfer")
        return 1

    driver = (PORT / "nt36xxx.c").read_text(errors="replace")
    header = (PORT / "nt36xxx.h").read_text(errors="replace")
    dts = DTS.read_text(errors="replace")
    checks = {
        "Novatek NT36523 SPI OF compatible retained": 'novatek,NVT-ts-spi' in driver,
        "SPI transfer path present": "spi_sync(" in driver,
        "threaded IRQ/input multitouch path present": "request_threaded_irq" in driver and "input_mt_init_slots" in driver,
        "A13VE SPI4 host enabled": bool(re.search(r"&spi4\s*\{[^}]*status\s*=\s*[\\"']okay[\\"']", dts, re.S)),
        "A13VE Novatek node enabled": bool(re.search(r"novatek@0\s*\{(?:(?!\n\s*\};).)*status\s*=\s*[\\"']okay[\\"']", dts, re.S)),
        "A13VE bus speed 9.6MHz": "spi-max-frequency = <9600000>" in dts,
        "A13VE reset GPIO AP/pio/4": "SEC_GPIO_REF(AP,pio,4)" in dts,
        "A13VE IRQ GPIO AP/pio/10": "SEC_GPIO_REF(AP,pio,10)" in dts,
        "1080x2400 touch geometry retained": "TOUCH_DEFAULT_MAX_WIDTH 1080" in header and "TOUCH_DEFAULT_MAX_HEIGHT 2400" in header,
    }
    for label, passed in checks.items():
        ok &= report(label, passed)

    legacy = []
    for token in ("sec_input.h", "sec_cmd_init", "CONFIG_MTK_SPI", "mt_spi.h",
                  "CONFIG_INPUT_SEC_SECURE_TOUCH", "CONFIG_SEC_PANEL_NOTIFIER"):
        if token in driver or token in header or token in (PORT / "nt36xxx_sec_fn.c").read_text(errors="replace"):
            legacy.append(token)
    print("Linux 6.18 porting dependencies requiring adaptation:")
    for token in legacy:
        print(f" - {token}")
    print("STATUS: source transfer and board inventory only; not yet a Linux 6.18 buildable driver.")
    print("NEXT: isolate Samsung sec_input/Samsung notifier hooks, port SPI/GPIO/PM APIs, then compile.")
    return 0 if ok else 1

if __name__ == "__main__":
    sys.exit(main())
