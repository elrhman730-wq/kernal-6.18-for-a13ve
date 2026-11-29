#!/usr/bin/env python3
"""Static provenance checks for the A13VE MT6768 combo connectivity stack."""
from pathlib import Path
import sys
root = Path(__file__).resolve().parents[1]
base = root / "ports/linux-6.18/vendor/mediatek-connectivity"
k = (base / "Kconfig.vendor").read_text(errors="replace")
m = (base / "Makefile.vendor").read_text(errors="replace")
wmt = (base / "common/wmt_ic_soc.c").read_text(errors="replace")
plat = (base / "wlan/mt6768/plat_priv.c").read_text(errors="replace")
mt = (base / "platform/mt6768.h").read_text(errors="replace")
checks = {
    "vendor Kconfig selects MT6768 CONSYS": "MTK_COMBO_CHIP_CONSYS_6768" in k,
    "vendor Kconfig exposes WLAN BT and GPS": all(x in k for x in ("MTK_COMBO_WIFI", "MTK_COMBO_BT", "MTK_COMBO_GPS")),
    "gen4m WLAN host interface is AXI": "CONFIG_MTK_COMBO_WIFI_HIF=axi" in m,
    "gen4m selects MT6768 IP set": "WLAN_CHIP_ID=$(MTK_PLATFORM_ID)" in m and "WLAN_IP_SET_1_SERIES" in m,
    "MT6768 FM platform maps to MT6631": "FM_6631_CHIPS" in m and "6768" in m and "FM_CHIP := mt6631" in m,
    "Bluetooth platform uses connac1x": "BT_PLATFORM=connac1x" in m,
    "WMT source retains combo power-control path": "wmt_core_ctrl" in wmt and "WMT_CTRL_SOC_PALDO_CTRL" in wmt,
    "MT6768 platform header retained": "MT6768" in mt or "mt6768" in mt,
    "MT6768 WLAN platform power/EMI hooks retained": "kalGetFwFlavorByPlat" in plat and "emi_mpu_set_protection" in plat,
    "GNSS platform source staged": (base / "gnss/gps_dl_linux_plat_drv.c").is_file(),
    "Bluetooth WMT source staged": (base / "bluetooth/stp_chrdev_bt.c").is_file(),
}
failed = [k for k,v in checks.items() if not v]
for k,v in checks.items():
    print(f"{'PASS' if v else 'FAIL'}: {k}")
print(f"RESULT: {len(checks)-len(failed)}/{len(checks)} MT6768 connectivity provenance checks passed")
if failed:
    sys.exit(1)
print("LIMIT: vendor source provenance is confirmed; Linux 6.18 build and runtime behavior are separate gates.")
