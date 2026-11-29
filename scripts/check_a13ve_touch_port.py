#!/usr/bin/env python3
"""Static integration checks for the A13VE Novatek NT36523 upstream port."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
base = root / "ports/linux-6.18/drivers/input/touchscreen/novatek/nt36523_spi"
core = (base / "nt36xxx.c").read_text(errors="replace")
firmware = (base / "nt36xxx_fw_update.c").read_text(errors="replace")
header = (base / "nt36xxx.h").read_text(errors="replace")
makefile = (base / "Makefile").read_text()
kconfig = (base / "Kconfig").read_text()
compat = (base / "nt36xxx_linux_compat.c").read_text()
board = (root / "reference/4.19.325/arch/arm64/boot/dts/mediatek/a13ve/a13ve_eur_open_w00_r00.dts").read_text(errors="replace")

checks = {
    "vendor Samsung sec_input header removed": "sec_input/sec_input.h" not in header,
    "Samsung sec_cmd data dependency removed": "struct sec_cmd_data" not in header and "read_tsp_info_onboot" not in core,
    "Samsung MTK private SPI config removed": "mt_chip_conf" not in header + core and "mt_spi.h" not in header and "spi_ctrdata" not in core and "mtk_chip_config" not in core,
    "standard SPI transfer path retained": "spi_sync(" in core and "spi_setup(" in core,
    "Linux input multitouch path retained": "input_mt_init_slots" in core,
    "threaded IRQ path retained": "request_threaded_irq" in core,
    "firmware request path retained": "request_firmware" in firmware,
    "Samsung command hooks isolated behind no-op shim": "nvt_ts_sec_fn_init" in compat and "nvt_ts_sec_fn_remove" in compat,
    "Kbuild no longer compiles Samsung sec_fn": "nt36xxx_linux_compat.o" in makefile and "nt36xxx_sec_fn.o" not in makefile,
    "A13VE touch dimensions match board": "TOUCH_DEFAULT_MAX_WIDTH 1080" in header and "TOUCH_DEFAULT_MAX_HEIGHT 2408" in header,
    "A13VE vendor DTS confirms Novatek SPI node": "novatek,NVT-ts-spi" in board and "novatek,resolution = <1080 2408>" in board,
    "Kconfig selects input multitouch": "select INPUT_MT" in kconfig,
}
failed = [name for name, ok in checks.items() if not ok]
for name, ok in checks.items():
    print(f"{'PASS' if ok else 'FAIL'}: {name}")
print(f"RESULT: {len(checks)-len(failed)}/{len(checks)} NT36523 source checks passed")
if failed:
    sys.exit(1)
