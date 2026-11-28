#!/bin/bash
# HZ-RK3506SP MiniEVM flash + serial monitor script
# Note: replace YOUR_SUDO_PASSWORD with your actual sudo password

set -e
PASS="YOUR_SUDO_PASSWORD"
OPENWRT_DIR="~/rk-3506-openwrt-7.1"
LOADER="${OPENWRT_DIR}/rk3506_spl_loader_v1.04.110.bin"
EMMC_IMG="${OPENWRT_DIR}/bin/targets/rockchip/rk3506/openwrt-rockchip-rk3506-hzhy_mini_evm_emmc-squashfs-emmc.img"
SERIAL="/dev/ttyUSB0"
BAUD="1500000"
LOG_FILE="${OPENWRT_DIR}/serial_boot_$(date +%Y%m%d_%H%M%S).log"

echo "============================================"
echo " HZ-RK3506SP MiniEVM flash + serial monitor"
echo "============================================"
echo "Serial: ${SERIAL} @ ${BAUD}"
echo "Log: ${LOG_FILE}"
echo ""

# Step 1: Start serial logger in background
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

# Step 2: Wait for Maskrom
echo ""
echo "Waiting for device in Maskrom mode..."
echo "  Action: hold RECOVERY, plug USB power, release RECOVERY"
for i in $(seq 1 60); do
    DEV_COUNT=$(echo "${PASS}" | sudo -S upgrade_tool LD 2>/dev/null | grep -c "DevNo" || true)
    if [ "${DEV_COUNT}" -gt 0 ]; then
        echo ""
        echo "Maskrom device detected"
        break
    fi
    if [ $i -eq 60 ]; then
        echo ""
        echo "Timeout: no device detected within 60 seconds"
        exit 1
    fi
    sleep 1
    echo -n "."
done

# Step 3: Flash loader
echo ""
echo "Downloading loader..."
echo "${PASS}" | sudo -S upgrade_tool DB "${LOADER}" 2>&1
echo "Loader downloaded"

# Step 4: Write eMMC image
echo "Writing eMMC image (176 MB)..."
echo "${PASS}" | sudo -S upgrade_tool WL 0 "${EMMC_IMG}" 2>&1
echo "Image written"

# Step 5: Reset
echo "Resetting device (watch serial output)..."
echo ""
echo "===================== Serial log ====================="
echo "${PASS}" | sudo -S upgrade_tool RD 2>&1

echo ""
echo "Waiting for device to boot (30s)..."
sleep 30

echo ""
echo "============================================"
