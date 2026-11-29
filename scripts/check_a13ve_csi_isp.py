#!/usr/bin/env python3
"""Fail-closed audit for the MT6768/A13VE CSI-2 receiver and ISP path."""
from pathlib import Path
import re
import sys

repo = Path(__file__).resolve().parents[1]
kernel = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else repo / "linux"
reference = repo / "reference/4.19.325/arch/arm64/boot/dts/mediatek/a13ve/mt6769t-a13ve_camera_00.dtsi"
if not reference.is_file():
    raise SystemExit(f"BLOCKED: missing A13VE 4.19 camera DTS reference: {reference}")
ref = reference.read_text(errors="replace")
for name, ok in {
    "legacy camera pinctrl reference": "camera0_mclk" in ref and "camera0_rst_low" in ref,
    "legacy camera power rails": "cam0_vcama-supply" in ref and "cam0_vcamio-supply" in ref,
    "legacy vendor binding identified": "&kd_camera_hw1" in ref,
}.items():
    print(f"{'PASS' if ok else 'FAIL'}: {name}")

media = kernel / "drivers/media"
if not media.is_dir():
    raise SystemExit(f"BLOCKED: target Linux tree has no drivers/media: {kernel}")
files = [p for p in media.rglob("*") if p.is_file() and p.suffix in {".c", ".h", ".yaml", ".yml"}]
chunks = []
for p in files:
    if p.stat().st_size < 4_000_000:
        chunks.append(p.read_text(errors="replace"))
source = "\n".join(chunks)
checks = {
    "MediaTek SENINF/CSI receiver implementation": bool(re.search(r"seninf|mipi.?csi.?rx", source, re.I)),
    "MediaTek ISP/capture implementation": bool(re.search(r"mtk.?isp|imgsys|camsys", source, re.I)),
}
for name, ok in checks.items():
    print(f"{'PASS' if ok else 'BLOCKED'}: {name}")
if "&kd_camera_hw1" in ref and not re.search(r"port\s*\{|endpoint\s*\{", ref):
    print("BLOCKED: legacy kd_camera_hw1 is not a V4L2 fwnode media graph.")
if not all(checks.values()):
    print("RESULT: CSI/ISP is NOT integrated; sensor subdevices alone cannot stream.")
    print("Missing: MT6768 CSI receiver, ISP capture/DMA path, IRQ/clock/reset, IOMMU/larb and media graph.")
    sys.exit(2)
print("Host source candidates found; DTS graph and hardware stream validation remain mandatory.")
