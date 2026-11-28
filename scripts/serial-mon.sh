#!/bin/bash
#
# serial-mon.sh - Quick serial monitor helper
#
# Usage:
#   ./scripts/serial-mon.sh                    # default /dev/ttyUSB0, 1500000
#   ./scripts/serial-mon.sh /dev/ttyUSB1       # specify serial port
#   ./scripts/serial-mon.sh /dev/ttyUSB0 115200 # specify port and baud rate
#

SERIAL_DEV="${1:-/dev/ttyUSB0}"
SERIAL_BAUD="${2:-1500000}"

if [ ! -e "${SERIAL_DEV}" ]; then
    echo "[ERROR] Serial device not found: ${SERIAL_DEV}"
    echo "  Available devices:"
    ls -l /dev/ttyUSB* /dev/ttyACM* /dev/ttyCH341* 2>/dev/null || echo "  (none)"
    echo ""
    echo "Usage: $0 [serial_device] [baud_rate]"
    echo "Example: $0 /dev/ttyUSB1 115200"
    exit 1
fi

echo "==========================================="
echo "  RK3506 serial monitor"
echo "  Device: ${SERIAL_DEV}"
echo "  Baud: ${SERIAL_BAUD}"
echo "  Exit: Ctrl+A, Ctrl+X (picocom)"
echo "        Ctrl+T, q    (tio)"
echo "        Ctrl+A, :quit (screen)"
echo "==========================================="

if command -v tio &>/dev/null; then
    mkdir -p logs
    logfile="logs/boot-$(date +%Y%m%d-%H%M%S).log"
    echo "Log file: ${logfile}"
    tio -b "${SERIAL_BAUD}" --log "${logfile}" "${SERIAL_DEV}"
elif command -v picocom &>/dev/null; then
    mkdir -p logs
    logfile="logs/boot-$(date +%Y%m%d-%H%M%S).log"
    echo "Log file: ${logfile}"
    echo "Exit picocom: Ctrl+A then Ctrl+X"
    picocom -b "${SERIAL_BAUD}" --logfile "${logfile}" "${SERIAL_DEV}"
elif command -v screen &>/dev/null; then
    echo "Using screen (no built-in logging; consider installing tio/picocom)"
    sleep 2
    screen "${SERIAL_DEV}" "${SERIAL_BAUD}"
else
    echo "[ERROR] No serial tool found. Install one of: tio, picocom, screen"
    exit 1
fi
