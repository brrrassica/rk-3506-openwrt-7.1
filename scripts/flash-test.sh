#!/bin/bash
#
# flash-test.sh - Flash and boot-test helper for RK3506 OpenWrt images
#
# Features:
#   1. Flash an eMMC image via upgrade_tool
#   2. Monitor serial output to verify boot
#   3. Save boot logs
#
# Usage:
#   ./scripts/flash-test.sh                         # Flash squashfs image
#   ./scripts/flash-test.sh -f ext4                  # Flash ext4 image
#   ./scripts/flash-test.sh -m monitor-only          # Serial monitor only
#   ./scripts/flash-test.sh -h                       # Show help
#

set -euo pipefail

# ============================================================
# Configuration (edit as needed)
# ============================================================
SCRIPT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
FW_DIR="${SCRIPT_DIR}/bin/targets/rockchip/rk3506"
LOADER_DIR="${SCRIPT_DIR}"
LOADER_DIR2="${SCRIPT_DIR}/staging_dir/target-arm_cortex-a7+vfpv4_musl_eabi/image"

# Default: squashfs image
IMAGE_NAME="openwrt-rockchip-rk3506-hzhy_mini_evm_emmc-squashfs-emmc.img"
# upgrade_tool DB requires Download Loader format ("LDR " header),
# not the rksd format ("RKCP" header) used by idbloader.img.
# rk3506_spl_loader_v1.04.110.bin is the prebuilt USB download loader.
LOADER_NAME="rk3506_spl_loader_v1.04.110.bin"

# Serial settings
SERIAL_DEV="${SERIAL_DEV:-/dev/ttyUSB0}"
SERIAL_BAUD="${SERIAL_BAUD:-1500000}"
LOG_DIR="${SCRIPT_DIR}/logs"

# upgrade_tool path
UPGRADE_TOOL="${UPGRADE_TOOL:-upgrade_tool}"

# ============================================================
# Colors
# ============================================================
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m' # No Color

info()    { echo -e "${GREEN}[INFO]${NC}  $*"; }
warn()    { echo -e "${YELLOW}[WARN]${NC}  $*"; }
error()   { echo -e "${RED}[ERROR]${NC} $*"; }
header()  { echo -e "\n${CYAN}══════════════════════════════════════════════${NC}"; echo -e "${CYAN}  $*${NC}"; echo -e "${CYAN}══════════════════════════════════════════════${NC}\n"; }

# ============================================================
# Help
# ============================================================
usage() {
    cat <<EOF
RK3506 OpenWrt flash and boot-test script

Usage: $0 [options]

Options:
  -f <ext4|squashfs>   Firmware type (default: squashfs)
  -m monitor-only      Serial monitor only (no flashing)
  -p <serial_device>   Serial device (default: /dev/ttyUSB0)
  -b <baud_rate>       Serial baud rate (default: 1500000)
  -l <loader_path>     Path to loader file
  -i <image_path>      Path to firmware image
  -s                   Skip flashing; only validate image files
  -h                   Show this help

Examples:
  $0                           # Flash squashfs image and monitor boot
  $0 -f ext4                   # Flash ext4 image and monitor boot
  $0 -m monitor-only           # Serial monitor only
  $0 -p /dev/ttyUSB1 -b 115200 # Use a different serial port/baud

EOF
    exit 0
}

# ============================================================
# Argument parsing
# ============================================================
FW_TYPE="squashfs"
ACTION="flash-and-monitor"
SKIP_FLASH=0

while getopts "f:mp:b:l:i:sh" opt; do
    case $opt in
        f) FW_TYPE="$OPTARG" ;;
        m) ACTION="monitor-only" ;;
        p) SERIAL_DEV="$OPTARG" ;;
        b) SERIAL_BAUD="$OPTARG" ;;
        l) LOADER_OVERRIDE="$OPTARG" ;;
        i) IMAGE_OVERRIDE="$OPTARG" ;;
        s) SKIP_FLASH=1 ;;
        h) usage ;;
        *) usage ;;
    esac
done

# ============================================================
# Prerequisites
# ============================================================
check_prerequisites() {
    header "Check environment"

    # Check upgrade_tool
    if ! command -v "${UPGRADE_TOOL}" &>/dev/null; then
        error "upgrade_tool not found. Please install it."
        echo "  Install:"
        echo "    wget https://github.com/rockchip-linux/rkdeveloptool/releases/... "
        echo "    Or obtain upgrade_tool from Rockchip."
        exit 1
    fi
    info "upgrade_tool: $(command -v "${UPGRADE_TOOL}")"

    # Check serial tools
    local serial_tool=""
    for tool in picocom screen tio minicom; do
        if command -v "$tool" &>/dev/null; then
            serial_tool="$tool"
            break
        fi
    done
    if [ -z "$serial_tool" ]; then
        warn "No serial terminal tool found. Install one of:"
        echo "    sudo apt install picocom   # recommended"
        echo "    sudo apt install screen"
        echo "    sudo apt install tio"
    else
        info "Serial tool: ${serial_tool}"
    fi

    # Check required files
    if [ "${ACTION}" != "monitor-only" ]; then
        local loader=""
        if [ -n "${LOADER_OVERRIDE:-}" ]; then
            loader="${LOADER_OVERRIDE}"
        elif [ -f "${LOADER_DIR}/${LOADER_NAME}" ]; then
            loader="${LOADER_DIR}/${LOADER_NAME}"
        elif [ -f "${LOADER_DIR2}/${LOADER_NAME}" ]; then
            loader="${LOADER_DIR2}/${LOADER_NAME}"
        else
            error "Loader file not found!"
            echo "  Searched in:"
            echo "    ${LOADER_DIR}/${LOADER_NAME}"
            echo "    ${LOADER_DIR2}/${LOADER_NAME}"
            echo "  Ensure ${LOADER_NAME} exists in the project root directory."
            exit 1
        fi
        info "Loader: ${loader} ($(du -h "$loader" | cut -f1))"

        local image=""
        if [ -n "${IMAGE_OVERRIDE:-}" ]; then
            image="${IMAGE_OVERRIDE}"
        else
            image="${FW_DIR}/openwrt-rockchip-rk3506-hzhy_mini_evm_emmc-${FW_TYPE}-emmc.img"
        fi

        if [ ! -f "$image" ]; then
            # Try .img.gz
            if [ -f "${image}.gz" ]; then
                info "Found compressed image: ${image}.gz, extracting..."
                gunzip -kf "${image}.gz"
            else
                error "Image file not found: ${image}"
                echo "  Available images:"
                ls -1 "${FW_DIR}"/*.img* 2>/dev/null || echo "  (none)"
                exit 1
            fi
        fi
        info "Firmware image: ${image} ($(du -h "$image" | cut -f1))"
    fi
}

# ============================================================
# Flash firmware
# ============================================================
flash_firmware() {
    header "Flash firmware to eMMC"

    local loader=""
    if [ -n "${LOADER_OVERRIDE:-}" ]; then
        loader="${LOADER_OVERRIDE}"
    elif [ -f "${LOADER_DIR}/${LOADER_NAME}" ]; then
        loader="${LOADER_DIR}/${LOADER_NAME}"
    elif [ -f "${LOADER_DIR2}/${LOADER_NAME}" ]; then
        loader="${LOADER_DIR2}/${LOADER_NAME}"
    else
        error "Loader file not found!"
        exit 1
    fi
    local image=""
    if [ -n "${IMAGE_OVERRIDE:-}" ]; then
        image="${IMAGE_OVERRIDE}"
    else
        image="${FW_DIR}/openwrt-rockchip-rk3506-hzhy_mini_evm_emmc-${FW_TYPE}-emmc.img"
    fi

    # Sanity check: should be a raw image (not an MBR/GPT disk image layout expected here)
    if ! file "$image" | grep -qE "DOS/MBR boot sector|GPT"; then
        warn "Image may not be a raw eMMC image; please verify:"
        file "$image"
    fi

    # Step 1: list devices
    info "Checking connected devices..."
    ${UPGRADE_TOOL} LD || true

    # Step 2: download loader
    echo ""
    info "Step 1/3: Download loader to device..."
    info "Note: sudo may be required for USB access"
    if ! sudo ${UPGRADE_TOOL} DB "${loader}"; then
        error "Failed to download loader!"
        echo "  Possible causes:"
        echo "    1. Device not in Maskrom/Loader mode"
        echo "    2. Unstable USB connection"
        echo "    3. Insufficient permissions (try sudo)"
        echo ""
        echo "  Checklist:"
        echo "    - Hold RECOVERY button"
        echo "    - Connect USB"
        echo "    - Power on"
        echo "    - Release RECOVERY after ~3 seconds"
        echo "    - Run '${UPGRADE_TOOL} LD' to list devices"
        exit 1
    fi
    info "Loader downloaded successfully."

    # Step 3: write full image
    echo ""
    info "Step 2/3: Writing eMMC image (this may take several minutes)..."
    info "Image size: $(du -h "$image" | cut -f1)"
    info "Writing..."

    if ! sudo ${UPGRADE_TOOL} WL 0 "${image}"; then
        error "Failed to write image!"
        exit 1
    fi
    info "Image written successfully."

    # Step 4: reset device
    echo ""
    info "Step 3/3: Resetting device..."
    if ! sudo ${UPGRADE_TOOL} RD; then
        warn "Reset command failed; please reset the board manually."
    else
        info "Device reset. Unplug USB and boot from DC power."
    fi

    echo ""
    info "Flashing complete."
}

# ============================================================
# Serial boot monitor
# ============================================================
monitor_serial() {
    header "Serial boot monitor"
    info "Device:   ${SERIAL_DEV}"
    info "Baud:     ${SERIAL_BAUD}"
    info "Log:      ${LOG_DIR}/boot-$(date +%Y%m%d-%H%M%S).log"
    echo ""

    # Check serial device exists
    if [ ! -e "${SERIAL_DEV}" ]; then
        error "Serial device not found: ${SERIAL_DEV}"
        echo "  Checklist:"
        echo "    - USB serial adapter is connected"
        echo "    - Check devices with 'ls -l /dev/ttyUSB*'"
        echo "    - Is your user in the dialout group? Run: sudo usermod -aG dialout $USER"
        exit 1
    fi

    # Check if serial port is in use
    if command -v lsof &>/dev/null; then
        if lsof "${SERIAL_DEV}" &>/dev/null; then
            error "Serial port ${SERIAL_DEV} is in use by another process!"
            lsof "${SERIAL_DEV}"
            exit 1
        fi
    fi

    mkdir -p "${LOG_DIR}"
    local logfile="${LOG_DIR}/boot-$(date +%Y%m%d-%H%M%S).log"

    info "Waiting for board boot output (power on the board to see logs)..."
    info "Press Ctrl+C to stop monitoring"
    echo ""

    # Choose available serial tool
    if command -v tio &>/dev/null; then
        # tio: logging support, good UX
        tio -b "${SERIAL_BAUD}" --log "${logfile}" "${SERIAL_DEV}"
    elif command -v picocom &>/dev/null; then
        # picocom: classic tool, log via tee
        picocom -b "${SERIAL_BAUD}" -d 8 -p n -f n "${SERIAL_DEV}" \
            2>&1 | tee "${logfile}"
        # Note: when picocom exits tee ends; log file remains saved
    elif command -v screen &>/dev/null; then
        # screen: built-in logging
        info "Starting screen; log will be saved to ${logfile}"
        screen -L -Logfile "${logfile}" "${SERIAL_DEV}" "${SERIAL_BAUD}"
    elif command -v minicom &>/dev/null; then
        # minicom: configure capture logging
        info "Starting minicom: press Ctrl+A then L to enable log capture"
        minicom -D "${SERIAL_DEV}" -b "${SERIAL_BAUD}"
    else
        # Minimal fallback: stty + cat
        info "Using raw mode via stty + cat..."
        stty -F "${SERIAL_DEV}" "${SERIAL_BAUD}" cs8 -cstopb -parenb
        cat "${SERIAL_DEV}" | tee "${logfile}"
    fi

    echo ""
    info "Boot log saved to: ${logfile}"
}

# ============================================================
# Verify image integrity
# ============================================================
verify_image() {
    header "Verify firmware images"

    local sha256_file="${FW_DIR}/sha256sums"
    if [ ! -f "$sha256_file" ]; then
        warn "sha256sums file not found; skipping verification"
        return
    fi

    info "Verifying images with sha256sums..."
    cd "${FW_DIR}"
    if grep -E "emmc" "${sha256_file}" | sha256sum -c --ignore-missing 2>/dev/null; then
        info "Verification passed"
    else
        warn "Some checksums failed; check file integrity"
    fi
    cd "${SCRIPT_DIR}"
}

# ============================================================
# Post-boot automated test helpers (send commands over serial)
# ============================================================
# Requires the expect tool
auto_test_after_boot() {
    header "Automated checks (after login)"

    if ! command -v expect &>/dev/null; then
        warn "expect not installed; skipping automated tests"
        echo "  Install: sudo apt install expect"
        return
    fi

    local logfile="$1"
    info "Waiting for system to finish booting (~60s)..."
    sleep 60

    info "Sending test commands..."
    expect <<-EOF
        set timeout 30
        spawn picocom -b ${SERIAL_BAUD} ${SERIAL_DEV}
        expect {
            "login" {
                send "root\r"
                expect "#"
                send "uname -a\r"
                expect "#"
                send "cat /proc/cpuinfo | grep -E 'processor|model name'\r"
                expect "#"
                send "free -m\r"
                expect "#"
                send "df -h\r"
                expect "#"
                send "ip addr\r"
                expect "#"
                send "logread | tail -30\r"
                expect "#"
                send "exit\r"
            }
            timeout {
                puts "Timeout: system boot not detected"
            }
        }
EOF
    info "Automated tests finished"
}

# ============================================================
# Main flow
# ============================================================
main() {
    echo ""
    echo -e "${CYAN}▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓${NC}"
    echo -e "${CYAN}▓${NC}  RK3506 OpenWrt flash and boot-test tool                   ${CYAN}▓${NC}"
    echo -e "${CYAN}▓${NC}  Board: HZHY RK3506SP MiniEVM (eMMC)                       ${CYAN}▓${NC}"
    echo -e "${CYAN}▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓▓${NC}"
    echo ""

    check_prerequisites

    case "${ACTION}" in
        monitor-only)
            monitor_serial
            ;;
        flash-and-monitor)
            if [ "${SKIP_FLASH}" -eq 1 ]; then
                verify_image
                monitor_serial
            else
                echo ""
                warn "Ensure the board is in Maskrom/Loader mode!"
                warn "Steps: hold RECOVERY -> connect USB -> power on -> release after ~3s"
                echo ""
                read -r -p "Is the board in Maskrom mode? [y/N] " confirm
                if [[ ! "$confirm" =~ ^[yY] ]]; then
                    info "Aborted. Use -m for serial monitor only."
                    exit 0
                fi

                verify_image
                flash_firmware

                echo ""
                info "Flashing done. Next steps:"
                echo "  1. Unplug USB"
                echo "  2. Power the board from a DC adapter"
                echo "  3. Connect serial (${SERIAL_DEV}, ${SERIAL_BAUD} baud)"
                echo ""
                read -r -p "Start serial monitor now? [Y/n] " start_mon
                if [[ ! "$start_mon" =~ ^[nN] ]]; then
                    monitor_serial
                fi
            fi
            ;;
    esac
}

main "$@"
