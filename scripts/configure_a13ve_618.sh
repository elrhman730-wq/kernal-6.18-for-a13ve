#!/usr/bin/env bash
set -euo pipefail

KERNEL="${1:-$(cd "$(dirname "$0")/.." && pwd)/linux}"
cd "$KERNEL"

make ARCH=arm64 CROSS_COMPILE="${CROSS_COMPILE:-aarch64-linux-gnu-}" mt6768_defconfig

# Enable only upstream MT6768 blocks whose Kconfig symbols exist in the
# pinned Linux 6.18 source. Board-specific wiring is still a separate task.
scripts/config --enable ARCH_MEDIATEK \
  --enable OF --enable OF_FLATTREE \
  --enable COMMON_CLK --enable COMMON_CLK_MEDIATEK \
  --enable COMMON_CLK_MT6768 \
  --enable COMMON_CLK_MT6768_MCUSYS \
  --enable COMMON_CLK_MT6768_MFGCFG \
  --enable COMMON_CLK_MT6768_AUDIOSYS \
  --enable COMMON_CLK_MT6768_CAMSYS \
  --enable COMMON_CLK_MT6768_IMGSYS \
  --enable COMMON_CLK_MT6768_MIPI \
  --enable COMMON_CLK_MT6768_MMSYS \
  --enable COMMON_CLK_MT6768_VDECSYS \
  --enable COMMON_CLK_MT6768_VENCSYS \
  --enable PINCTRL --enable PINCTRL_MTK --enable PINCTRL_MTK_V2 \
  --enable PINCTRL_MT6768 --enable GPIOLIB \
  --enable I2C --enable I2C_MT65XX --enable SPI --enable REGULATOR --enable IIO \
  --enable POWER_SUPPLY --enable MMC --enable MMC_BLOCK --enable MMC_MTK --enable RTC_CLASS --enable RTC_DRV_MT6397 \
  --enable MFD_MT6397 --enable REGULATOR_MT6358 \
  --enable MFD_SM5714 --enable CHARGER_SM5714 --enable BATTERY_SM5714 \
  --enable MTK_PMIC_WRAP --enable MTK_CMDQ --enable MTK_DEVAPC \
  --enable MTK_DVFSRC --enable MTK_INFRACFG --enable MTK_MMSYS \
  --enable MTK_IOMMU --enable MTK_SMI \
  --enable MTK_SOC_THERMAL --enable MTK_LVTS_THERMAL \
  --enable INPUT --enable INPUT_TOUCHSCREEN \
  --enable DRM --enable DRM_MIPI_DSI --enable DRM_MEDIATEK \
  --enable BACKLIGHT_CLASS_DEVICE \
  --enable DRM_PANEL_SAMSUNG_A13VE_NT36672C

make ARCH=arm64 CROSS_COMPILE="${CROSS_COMPILE:-aarch64-linux-gnu-}" olddefconfig

required=(
  CONFIG_ARCH_MEDIATEK
  CONFIG_COMMON_CLK_MT6768
  CONFIG_PINCTRL_MT6768
  CONFIG_MFD_MT6397
  CONFIG_REGULATOR_MT6358
  CONFIG_POWER_SUPPLY
  CONFIG_MFD_SM5714
  CONFIG_CHARGER_SM5714
  CONFIG_BATTERY_SM5714
  CONFIG_MTK_PMIC_WRAP
  CONFIG_MTK_IOMMU
  CONFIG_MTK_SMI
  CONFIG_MTK_LVTS_THERMAL
  CONFIG_DRM_MEDIATEK
  CONFIG_DRM_PANEL_SAMSUNG_A13VE_NT36672C
)
for symbol in "${required[@]}"; do
  grep -q "^${symbol}=y$" .config || {
    echo "Required MT6768/A13VE config missing after olddefconfig: ${symbol}" >&2
    exit 1
  }
done

echo "A13VE Linux 6.18 upstream MT6768 config applied and checked."
echo "Note: generic upstream driver availability does not imply A13VE board compatibility."
