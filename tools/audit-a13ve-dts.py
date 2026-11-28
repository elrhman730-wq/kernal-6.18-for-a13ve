#!/usr/bin/env python3
"""Fail-closed checks for the SM-A137F DTS overlay before a 6.18 DTB build."""
from pathlib import Path
import re
import sys

root = Path(sys.argv[1] if len(sys.argv) > 1 else ".")
dts = root / "arch/arm64/boot/dts/mediatek/mt6768-a13ve.dts"
makefile = root / "arch/arm64/boot/dts/mediatek/Makefile"
soc = root / "arch/arm64/boot/dts/mediatek/mt6768.dtsi"

errors = []
for path, label in ((dts, "A13VE board DTS"), (makefile, "MediaTek DTS Makefile"), (soc, "MT6768 SoC DTSI")):
    if not path.is_file():
        errors.append(f"Missing {label}: {path}")

if dts.is_file():
    data = dts.read_text(errors="replace")
    if "mt6768.dtsi" not in data:
        errors.append("A13VE DTS must include the upstream mt6768.dtsi SoC description")
    if not re.search(r'\bmodel\s*=\s*"[^"]*SM-A137F', data):
        errors.append('model must identify the board as SM-A137F')
    root = data.split("/ {", 1)[-1].split("\n};", 1)[0]
    if not re.search(r'\bcompatible\s*=\s*"[^"]+"', root):
        errors.append("A13VE DTS is missing a root compatible property")
    if "mediatek,mt6768" not in root:
        errors.append('root compatible must include the SoC fallback "mediatek,mt6768"')
    if "generated/autoconf.h" in data:
        errors.append("Do not include generated/autoconf.h in an upstream DTS")
    if re.search(r'\b(?:irq_config|scp_feature_tbl|scp_mem_tbl)\s*=', data):
        errors.append("Legacy vendor-only MediaTek properties remain; map/remove them explicitly")
    if not re.search(r'\b(?:panel|display)\b', data, re.IGNORECASE):
        errors.append("No display/panel node found; A13VE display integration is unverified")
    if not re.search(r'\btouch\b', data, re.IGNORECASE):
        errors.append("No touch node found; A13VE touch integration is unverified")

if makefile.is_file() and "mt6768-a13ve.dtb" not in makefile.read_text(errors="replace"):
    errors.append("MediaTek DTS Makefile does not build mt6768-a13ve.dtb")

if errors:
    print("A13VE DTS audit: BLOCKED")
    for item in errors:
        print(f"::error::{item}")
    sys.exit(1)

print("A13VE DTS structural audit: passed (schema and DTB build still required)")
