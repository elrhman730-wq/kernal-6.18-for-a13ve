#!/usr/bin/env python3
"""Verify that the checked-in A13VE 4.19 reference snapshot is byte-for-byte intact.

This validates provenance only. It does not claim that vendor DTS/drivers are
compatible with Linux 6.18.
"""
from hashlib import sha1
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "reference/4.19.325"
EXPECTED = {
    "arch/arm64/boot/dts/mediatek/a13ve/a13ve_eur_open_w00_r00.dts": "97e9fcf044ed3961bce456d7199287660cbbf408",
    "arch/arm64/boot/dts/mediatek/a13ve/mt6769t.a13ve_eur_open.00.dtsi": "ce3d9911d0a3948e6bc7a619730ca35843a54c23",
    "arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_common.dtsi": "7666db1cf211a5df5264e1fb390c4083d4e8beec",
    "arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_camera_00.dtsi": "1a2f4922a69df33a2242d738d750e986514b17f0",
    "arch/arm64/boot/dts/mediatek/a13ve/display_lcd_a13ve_common.dtsi": "e170ee9fa9ba79160144913e81a9584f6293e53e",
    "arch/arm64/boot/dts/mediatek/Makefile": "90ba590a84222166e467f9773fe1433ce79f5a86",
    "arch/arm64/configs/a13ve_defconfig": "0964003638d2f336fd0b1e4369dff73f7b4d7e25",
    "arch/arm64/boot/dts/mediatek/mt6768.dts": "25afb47d973c39f117c60b482cc9311e4892658a",
}

def git_blob_sha(data: bytes) -> str:
    return sha1(b"blob " + str(len(data)).encode() + b"\\0" + data).hexdigest()

def main() -> int:
    failures = []
    for relative, expected in EXPECTED.items():
        path = BASE / relative
        if not path.is_file():
            failures.append(f"MISSING: {relative}")
            continue
        actual = git_blob_sha(path.read_bytes())
        if actual != expected:
            failures.append(f"HASH MISMATCH: {relative}: {actual} != {expected}")
        else:
            print(f"OK {relative} ({actual})")
    if failures:
        print("A13VE reference snapshot: FAILED")
        for item in failures:
            print(f"::error::{item}")
        return 1
    print(f"A13VE reference snapshot: PASS ({len(EXPECTED)} pinned blobs)")
    print("NOTE: provenance verification only; no Linux 6.18 driver/DTS compatibility is implied.")
    return 0

if __name__ == "__main__":
    sys.exit(main())
