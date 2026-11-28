#!/bin/bash
# HZ-RK3506SP MiniEVM flash script
# Usage: bash flash_and_emmc.sh

set -e

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
OPENWRT_DIR="${OPENWRT_DIR:-${SCRIPT_DIR}}"

LOADER="${OPENWRT_DIR}/rk3506_spl_loader_v1.04.110.bin"
EMMC_IMG="${OPENWRT_DIR}/bin/targets/rockchip/rk3506/openwrt-rockchip-rk3506-hzhy_mini_evm_emmc-ext4-emmc.img"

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
