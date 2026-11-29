#!/bin/bash
# LuckFox Core3506: serial monitor while the microSD boots.
# Board has no eMMC — there is no USB flash step; insert the flashed
# microSD, power on, and capture the console.
# Usage: bash flash_and_monitor.sh

set -e
OPENWRT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
SERIAL="${SERIAL:-/dev/ttyUSB0}"
BAUD="${BAUD:-1500000}"
LOG_FILE="${OPENWRT_DIR}/serial_boot_$(date +%Y%m%d_%H%M%S).log"

echo "============================================"
echo " LuckFox Core3506 serial monitor"
echo "============================================"
echo "Serial: ${SERIAL} @ ${BAUD}"
echo "Log: ${LOG_FILE}"
echo ""

echo "Starting serial capture (${BAUD} baud)..."
picocom -b ${BAUD} ${SERIAL} --noreset --quiet 2>/dev/null | tee "${LOG_FILE}" &
PICO_PID=$!
sleep 1
echo "  Serial logger PID: ${PICO_PID}"

cleanup() {
    echo ""
    echo "Stopping serial capture..."
    kill ${PICO_PID} 2>/dev/null || true
    echo "Log saved to: ${LOG_FILE}"
}
trap cleanup EXIT

echo "Capturing... press Ctrl-C to stop."
wait
