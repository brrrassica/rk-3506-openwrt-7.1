#!/bin/bash
# HZ-RK3506SP MiniEVM automatic flash script
# Usage: bash flash_and_test.sh

set -e

# Resolve workspace path from script location instead of quoted '~'.
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
OPENWRT_DIR="${OPENWRT_DIR:-${SCRIPT_DIR}}"

LOADER="${OPENWRT_DIR}/rk3506_spl_loader_v1.04.110.bin"
EMMC_IMG="${OPENWRT_DIR}/bin/targets/rockchip/rk3506/openwrt-rockchip-rk3506-hzhy_mini_evm_emmc-squashfs-emmc.img"

# Fallback: pick a matching RK3506 SPL loader in repo root when version changes.
if [ ! -f "${LOADER}" ]; then
    LOADER_CANDIDATE="$(find "${OPENWRT_DIR}" -maxdepth 1 -type f -name 'rk3506_spl_loader_v*.bin' | sort | tail -n 1)"
    if [ -n "${LOADER_CANDIDATE}" ]; then
        LOADER="${LOADER_CANDIDATE}"
    fi
fi

echo "============================================"
echo " HZ-RK3506SP MiniEVM flash script"
echo "============================================"
echo ""
echo "Image: ${EMMC_IMG}"
echo "Loader: ${LOADER}"
echo ""

# Step 1: Check files
if [ ! -f "${LOADER}" ]; then
    echo "Loader not found: ${LOADER}"
    exit 1
fi
if [ ! -f "${EMMC_IMG}" ]; then
    echo "Image not found: ${EMMC_IMG}"
    exit 1
fi
echo "Files OK"
echo ""

# Step 2: Wait for Maskrom
echo "Waiting for device in Maskrom mode..."
echo "  Action: hold RECOVERY, plug USB power, release RECOVERY"
echo ""
for i in $(seq 1 30); do
    DEV_COUNT=$(sudo upgrade_tool LD 2>/dev/null | grep -c "DevNo" || true)
    if [ "${DEV_COUNT}" -gt 0 ]; then
        echo "Device detected (Maskrom mode)"
        break
    fi
    if [ $i -eq 30 ]; then
        echo "Timeout: no device detected. Check USB connection and RECOVERY button."
        exit 1
    fi
    sleep 2
    echo -n "."
done
echo ""

# Step 3: Download loader
echo "Downloading loader..."
sudo upgrade_tool DB "${LOADER}"
echo "Loader downloaded"

# Step 4: Write image
echo "Writing eMMC image (176 MB, may take ~30s)..."
sudo upgrade_tool WL 0 "${EMMC_IMG}"
echo "Image written"

# Step 5: Reset
echo "Resetting device..."
sudo upgrade_tool RD
echo "Reset done"

echo ""
echo "============================================"
echo " Flash complete."
echo "============================================"
echo ""
echo "Next steps:"
echo " 1. Unplug USB"
echo " 2. Power via DC 12V"
echo " 3. Connect serial (115200 8N1)"
echo " 4. Watch boot logs"
echo ""
echo "Serial commands:"
echo "  sudo picocom -b 115200 /dev/ttyUSB0"
echo "  or"
echo "  sudo minicom -D /dev/ttyUSB0"
echo ""
