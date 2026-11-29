#!/bin/bash
# LuckFox Core3506: flash microSD + serial monitor.
# The board boots from microSD (no eMMC); flashing = writing the sdcard
# image, then watching the console.  Delegates the write to flash_sdcard.sh.
# Usage: bash flash_and_test.sh [ /dev/sdX ]

set -e
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

bash "${SCRIPT_DIR}/flash_sdcard.sh" "$@"

echo ""
echo "============================================"
echo " Flash complete."
echo "============================================"
echo ""
echo "Next steps:"
echo " 1. Insert the microSD into the Core3506"
echo " 2. Power on"
echo " 3. Connect serial (1500000 8N1):"
echo "    sudo picocom -b 1500000 /dev/ttyUSB0"
echo ""
