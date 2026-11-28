#!/usr/bin/env python3
"""Audit MT6358/SM5714 A13VE power-source staging; no runtime/build claim."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
SM = ROOT / "ports/linux-6.18/vendor/sm5714"
MT = ROOT / "ports/linux-6.18/vendor/mt6358"
BOARD = ROOT / "reference/4.19.325/arch/arm64/boot/dts/mediatek/a13ve/a13ve_eur_open_w00_r00.dts"

SM_FILES = {
    "mfd": ["Kconfig", "Makefile", "sm5714-irq.c", "sm5714_core.c"],
    "charger": ["Kconfig", "Makefile", "sm5714_charger.c", "sm5714_charger.h",
                "sm5714_charger_oper.c", "sm5714_fake_mfd_chg.h", "sm5714_charger.dtsi"],
    "fuelgauge": ["Kconfig", "Makefile", "sm5714_fuelgauge.c", "sm5714_fuelgauge.h",
                  "sm5714_fake_mfd_fg.h", "sm5714_fuelgauge.dtsi"],
    "muic": ["Kconfig", "Makefile", "sm5714-muic-afc.c", "sm5714-muic-pdic.c", "sm5714-muic.c"],
    "dts": ["sm5714.dtsi", "sm5714_charger.dtsi", "sm5714_fuelgauge.dtsi"],
}
MT_FILES = {
    "misc-apis": ["Makefile", "mt6358_gauge.c", "mt6366_gauge.c", "pmic.c", "pmic_api.c",
                  "pmic_auxadc.c", "pmic_common.c", "pmic_debugfs.c", "pmic_dummy_chr_type_det.c",
                  "pmic_efuse.c", "pmic_initial_setting.c", "pmic_ipi.c", "pmic_ipi_v2.c",
                  "pmic_irq.c", "pmic_lp_api.c", "pmic_oc_debug.c", "pmic_throttling_dlpt.c",
                  "regulator_codegen.c"],
    "include": ["mtk_pmic_api.h", "mtk_pmic_api_buck.h", "mtk_pmic_info.h",
                "mtk_pmic_irq.h", "mtk_regulator_codegen.h"],
    "dts": ["mt6358.dtsi"],
    "upstream-reference": ["mt6358-core.c", "mt6358-irq.c", "mt6358-ipi.c",
                           "mt6358-misc.c", "mt6358-regulator.c", "rtc-mt6358.c"],
}

def check_files(base, groups, label):
    ok = True
    count = 0
    for group, names in groups.items():
        for name in names:
            p = base / group / name
            exists = p.is_file() and p.stat().st_size > 0
            print(f"{'PASS' if exists else 'FAIL'}: {label}/{group}/{name}")
            ok &= exists
            count += 1
    return ok, count

def main():
    ok1, n1 = check_files(SM, SM_FILES, "SM5714")
    ok2, n2 = check_files(MT, MT_FILES, "MT6358")
    board_ok = BOARD.is_file()
    if board_ok:
        dts = BOARD.read_text(errors="replace")
        checks = {
            "SM5714 MFD I2C address 0x49 and enabled node": "sm5714@49{" in dts and 'compatible = "siliconmitus,sm5714mfd"' in dts and 'status = "okay";' in dts,
            "SM5714 PMIC IRQ GPIO AP/pio/7": "SEC_GPIO_REF(AP,pio,7)" in dts,
            "SM5714 USB-PD node at 0x33": "usbpd-sm5714@33" in dts and "reg = <0x33>" in dts,
            "SM5714 fuel gauge enabled": "sm5714_fuelgauge: sm5714-fuelgauge" in dts and 'status = "okay";' in dts[dts.find("sm5714_fuelgauge:"):],
            "SM5714 charger intentionally disabled in vendor board DTS": 'sm5714_charger: sm5714-charger' in dts and 'status = "disable";' in dts[dts.find("sm5714_charger:"):],
            "MT6358 DTS include is commented in this A13VE overlay": '/* #include "../pmic_MT6358.dtsi" */' in dts,
        }
        for name, passed in checks.items():
            print(f"{'PASS' if passed else 'FAIL'}: {name}")
            ok1 = ok1 and passed
    else:
        print("FAIL: A13VE board DTS reference missing")
        ok1 = False
    print(f"SUMMARY: {n1+n2} staged source/reference files checked.")
    print("LIMIT: source inventory and DTS evidence only; no 6.18 API port, compile, hardware probe, or charging validation is claimed.")
    print("NEXT: map SM5714 I2C/MFD child APIs to 6.18, resolve Samsung battery/MUIC dependencies, and reconcile MT6358 vendor PMIC APIs with upstream 6.18 MFD/regulator/RTC.")
    return 0 if ok1 and ok2 else 1

if __name__ == "__main__":
    sys.exit(main())
