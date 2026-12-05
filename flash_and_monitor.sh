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
# Background picocom directly, not inside a pipeline: for a background
# pipeline bash sets $! to the *last* process (tee), so cleanup killed
# tee and orphaned picocom, which kept holding the serial port.  Pipe
# picocom's output through tee via a FIFO so both PIDs are captured.
FIFO="$(mktemp -u "${TMPDIR:-/tmp}/pico-fifo.XXXXXX")"
mkfifo "${FIFO}"
picocom -b ${BAUD} ${SERIAL} --noreset --quiet 2>/dev/null > "${FIFO}" &
PICO_PID=$!
tee "${LOG_FILE}" < "${FIFO}" &
TEE_PID=$!
sleep 1
echo "  Serial PIDs: picocom=${PICO_PID} tee=${TEE_PID}"

cleanup() {
    echo ""
    echo "Stopping serial capture..."
    kill ${PICO_PID} ${TEE_PID} 2>/dev/null || true
    wait ${PICO_PID} ${TEE_PID} 2>/dev/null || true
    rm -f "${FIFO}"
    echo "Log saved to: ${LOG_FILE}"
}
trap cleanup EXIT

echo "Capturing... press Ctrl-C to stop."
wait
