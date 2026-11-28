#!/usr/bin/env python3
"""Fail-closed source/API inventory for the A13VE touchscreen port.

This is deliberately an audit, not a compatibility claim. It checks the exact
4.19 source and board declarations and records why the Novatek driver still
needs a real Linux 6.18 SPI/input port.
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
REF = ROOT / "reference/4.19.325"
A13VE = REF / "arch/arm64/boot/dts/mediatek/a13ve"
NVT = REF / "device-drivers/drivers/input/touchscreen/NT36672C"

REQUIRED = [
    A13VE / "a13ve_eur_open_w00_r00.dts",
    A13VE / "mt6769t.a13ve_eur_open.00.dtsi",
    A13VE / "mt6769t-a13ve_common.dtsi",
    A13VE / "display_lcd_a13ve_common.dtsi",
    NVT / "nt36xxx.c",
    NVT / "nt36xxx.h",
    NVT / "nt36xxx_mem_map.h",
    NVT / "nt36xxx_fw_update.c",
    NVT / "nt36xxx_ext_proc.c",
    NVT / "nt36xxx_mp_ctrlram.c",
    NVT / "nt36xxx_mp_ctrlram.h",
]

def fail(message: str) -> None:
    print(f"::error::{message}")

def main() -> int:
    missing = [str(p.relative_to(ROOT)) for p in REQUIRED if not p.is_file()]
    if missing:
        for item in missing:
            fail(f"Missing pinned A13VE reference input: {item}")
        return 1

    overlay = (A13VE / "a13ve_eur_open_w00_r00.dts").read_text(errors="replace")
    common = (A13VE / "mt6769t-a13ve_common.dtsi").read_text(errors="replace")
    nvt = (NVT / "nt36xxx.c").read_text(errors="replace")
    header = (NVT / "nt36xxx.h").read_text(errors="replace")

    checks = {
        "Novatek SPI compatible in vendor driver": 'novatek,NVT-ts-spi' in header,
        "A13VE overlay declares SPI4": bool(re.search(r"&spi4\s*\{", overlay)),
        "A13VE overlay declares Novatek node": "novatek@0" in overlay,
        "A13VE Novatek node is explicitly enabled": bool(re.search(
            r"novatek@0\s*\{(?:(?!\n\s*\};).)*status\s*=\s*[\"']okay[\"']",
            overlay, re.S)),
        "A13VE CSOT panel ID present": "0x4bf240" in (A13VE / "display_lcd_a13ve_common.dtsi").read_text(errors="replace").lower(),
        "Vendor driver uses SPI core": "#include <linux/spi/spi.h>" in header and "spi_sync(client" in nvt,
    }
    for label, ok in checks.items():
        print(f"{'PASS' if ok else 'FAIL'}: {label}")
        if not ok:
            fail(label)

    # Guard against silently claiming that the vendor 4.19 driver is already
    # a Linux 6.18 port. These are known downstream hooks that require removal
    # or replacement in a proper port.
    legacy = [
        "struct mt_chip_conf",
        "CONFIG_MTK_SPI",
        "CONFIG_SPI_MT65XX",
        "mtk_panel_ext.h",
        "CONFIG_HAS_EARLYSUSPEND",
        "CONFIG_DRM_MEDIATEK",
    ]
    found = [token for token in legacy if token in nvt or token in header]
    print("Legacy vendor API dependencies requiring porting:")
    for token in found:
        print(f" - {token}")
    if not found:
        print(" - none detected (manual review still required)")

    # The active board declaration is the Novatek SPI candidate. MIP4 and
    # Himax alternatives must not be enabled by this audit or merged together.
    print("DECISION: Novatek NT36672C SPI is the source-backed touchscreen port candidate.")
    print("BLOCKER: adapt vendor-only SPI, threaded work, firmware, procfs and input APIs to 6.18.")
    print("BLOCKER: confirm live DTB/DTBO and installed controller before enabling any node.")
    print("STATUS: source inventory PASS is not driver-port or hardware validation.")
    return 0 if all(checks.values()) else 1

if __name__ == "__main__":
    sys.exit(main())
