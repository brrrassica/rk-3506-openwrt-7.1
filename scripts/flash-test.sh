#!/bin/bash
#
# flash-test.sh - Flash and boot-test helper for RK3506 OpenWrt images
#
# Features:
#   1. Write the sdcard image to the microSD card (no eMMC on this board)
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

# Default: squashfs image
IMAGE_NAME="openwrt-rockchip-rk3506-core3506_sd-squashfs-sdcard.img"
# The board has no eMMC; images are written to the microSD card with dd.
SD_DEV="${SD_DEV:-}"

# Serial settings
SERIAL_DEV="${SERIAL_DEV:-/dev/ttyUSB0}"
SERIAL_BAUD="${SERIAL_BAUD:-1500000}"
LOG_DIR="${SCRIPT_DIR}/logs"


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

while getopts "f:mp:b:i:sh" opt; do
    case $opt in
        f) FW_TYPE="$OPTARG" ;;
        m) ACTION="monitor-only" ;;
        p) SERIAL_DEV="$OPTARG" ;;
        b) SERIAL_BAUD="$OPTARG" ;;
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

    # Check dd-capable block device when flashing
    if [ "${ACTION}" != "monitor-only" ] && [ -z "${IMAGE_OVERRIDE:-}" ]; then
        if [ -z "${SD_DEV}" ]; then
            info "Candidate removable devices (choose the microSD card):"
            lsblk -d -o NAME,SIZE,RM,MODEL | grep -E "sd|mmc" || true
            info "Re-run with SD_DEV=/dev/sdX to select the card."
        fi
    fi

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
        local image=""
        if [ -n "${IMAGE_OVERRIDE:-}" ]; then
            image="${IMAGE_OVERRIDE}"
        else
            image="${FW_DIR}/openwrt-rockchip-rk3506-core3506_sd-${FW_TYPE}-sdcard.img"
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
    header "Write firmware to microSD"

    local image=""
    if [ -n "${IMAGE_OVERRIDE:-}" ]; then
        image="${IMAGE_OVERRIDE}"
    else
        image="${FW_DIR}/openwrt-rockchip-rk3506-core3506_sd-${FW_TYPE}-sdcard.img"
    fi

    if [ ! -f "$image" ]; then
        if [ -f "${image}.gz" ]; then
            info "Found compressed image: ${image}.gz, extracting..."
            gunzip -kf "${image}.gz"
        else
            error "Image file not found: ${image}"
            exit 1
        fi
    fi

    local dev="${SD_DEV:-}"
    if [ -z "${dev}" ] || [ ! -b "${dev}" ]; then
        error "Set SD_DEV=/dev/sdX (the microSD block device, not a partition)."
        info "Candidates:"
        lsblk -d -o NAME,SIZE,RM,MODEL | grep -E "sd|mmc" || true
        exit 1
    fi
    case "${dev}" in
        *[0-9]) error "Refusing: ${dev} looks like a partition — use the whole device."; exit 1 ;;
    esac
    if lsblk -no MOUNTPOINT "${dev}" | grep -q .; then
        error "Refusing: ${dev} is mounted. Unmount it first."
        exit 1
    fi

    info "Image:  ${image} ($(du -h "$image" | cut -f1))"
    info "Device: ${dev} ($(lsblk -dno SIZE "${dev}"))"
    warn "ALL DATA on ${dev} will be destroyed."
    read -r -p "Type 'yes' to write: " answer
    [[ "$answer" == "yes" ]] || { info "Aborted."; exit 0; }

    info "Writing (this may take several minutes)..."
    sudo dd if="$image" of="$dev" bs=4M conv=fsync status=progress
    sync
    info "Image written. Insert the card into the Core3506 and power on."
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
    if grep -E "sdcard" "${sha256_file}" | sha256sum -c --ignore-missing 2>/dev/null; then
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
    echo -e "${CYAN}▓${NC}  Board: LuckFox Core3506 (microSD)                         ${CYAN}▓${NC}"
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
                warn "Flash the microSD card (flash_firmware will prompt), then insert and power on."
                echo ""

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
