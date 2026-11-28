#!/bin/bash
# Serial log capture script (picocom)

TTY_DEV="/dev/ttyUSB0"
BAUD_RATE=1500000
LOG_NAME="uart_$(date +%Y%m%d_%H%M%S).log"

echo "==================== Serial logging tool ===================="
echo "Serial device: ${TTY_DEV}"
echo "Baud rate: ${BAUD_RATE}"
echo "Log file: ${LOG_NAME}"
echo "Exit: press Ctrl+A, release, then press Q"
echo "============================================================"
echo ""

picocom --baud "${BAUD_RATE}" --databits 8 --parity n --flow n --imap lfcrlf --logfile "${LOG_NAME}" "${TTY_DEV}"

echo ""
echo "Exited. Log file: ${LOG_NAME}"
