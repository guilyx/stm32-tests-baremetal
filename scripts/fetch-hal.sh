#!/usr/bin/env bash
# Fetch the STM32F4 HAL + CMSIS headers this repo compiles against, without
# vendoring them here. Source: guilyx/stm32-rpi-com, which vendors the
# CubeMX-generated Drivers/ tree (HAL for F4, CMSIS core + device headers).
# Pinned to a commit so builds are repeatable. Output: third_party/Drivers/
#
# That tree has GPIO, UART, TIM, RCC, DMA, PWR, FLASH, CORTEX, EXTI, but no
# I2C module, so Temp_Hum_Sensor's main.c and si7021.c are skipped unless you
# point HAL_DIR at a full STM32CubeF4 Drivers/ folder:
#   make firmware HAL_DIR=~/STM32Cube/Repository/STM32Cube_FW_F4_V1.27.1/Drivers
set -euo pipefail

REPO="https://github.com/guilyx/stm32-rpi-com.git"
SHA="227ad9ce112e39bb61cadaf5b70cef89c4b12b5c"
DEST="$(cd "$(dirname "$0")/.." && pwd)/third_party"

if [[ -f "$DEST/Drivers/STM32F4xx_HAL_Driver/Inc/stm32f4xx_hal.h" ]]; then
  echo "HAL already in $DEST/Drivers"
  exit 0
fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
git -C "$tmp" init -q
git -C "$tmp" remote add origin "$REPO"
git -C "$tmp" fetch -q --depth 1 origin "$SHA"
git -C "$tmp" checkout -q FETCH_HEAD -- stm32_broadcast/Drivers
mkdir -p "$DEST"
rm -rf "$DEST/Drivers"
mv "$tmp/stm32_broadcast/Drivers" "$DEST/Drivers"
echo "HAL fetched into $DEST/Drivers (from $REPO @ ${SHA:0:7})"
