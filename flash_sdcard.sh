#!/bin/bash
# LuckFox Core3506 flash-to-microSD script
# Usage: bash flash_sdcard.sh /dev/sdX
#
# The board has no eMMC: boot from the microSD card.  Write the OpenWrt
# sdcard image straight to the card, then boot with the card inserted.

set -e

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
OPENWRT_DIR="${OPENWRT_DIR:-${SCRIPT_DIR}}"

IMG="$(ls "${OPENWRT_DIR}"/bin/targets/rockchip/rk3506/openwrt-rockchip-rk3506-core3506_sd-*-sdcard.img 2>/dev/null | head -1)"
if [ -z "${IMG}" ] && [ -f "${IMG_GZ:=$(ls "${OPENWRT_DIR}"/bin/targets/rockchip/rk3506/openwrt-rockchip-rk3506-core3506_sd-*-sdcard.img.gz 2>/dev/null | head -1)}" ]; then
    echo "Found compressed image: ${IMG_GZ}, extracting..."
    gunzip -kf "${IMG_GZ}"
    IMG="$(ls "${OPENWRT_DIR}"/bin/targets/rockchip/rk3506/openwrt-rockchip-rk3506-core3506_sd-*-sdcard.img 2>/dev/null | head -1)"
fi
if [ -z "${IMG}" ]; then
    echo "No core3506_sd sdcard image found under ${OPENWRT_DIR}/bin/targets/rockchip/rk3506/"
    echo "Build first: make -j\"$(nproc)\" target/compile"
    exit 1
fi

DEV="$1"
if [ -z "${DEV}" ] || [ ! -b "${DEV}" ]; then
    echo "Usage: $0 /dev/sdX   (the microSD block device, not a partition)"
    echo ""
    echo "Candidate removable devices:"
    lsblk -d -o NAME,SIZE,RM,MODEL | grep -E "sd|mmc" || true
    exit 1
fi
# Refuse partition nodes, but only real partitions: whole-disk device
# names may legitimately end in a digit (e.g. /dev/mmcblk0).  Ask lsblk
# for the node type and fall back to a name pattern that only matches
# partition-style names (mmcblk partitions carry a "p" separator).
DEV_TYPE="$(lsblk -dno TYPE "${DEV}" 2>/dev/null || true)"
case "${DEV}" in
    *[0-9]p[0-9]|/dev/sd?[0-9]|/dev/hd?[0-9]|/dev/vd?[0-9]) echo "Refusing: ${DEV} looks like a partition — use the whole device (e.g. /dev/sdb or /dev/mmcblk0)"; exit 1 ;;
esac
if [ "${DEV_TYPE}" = "part" ]; then
    echo "Refusing: ${DEV} is a partition — use the whole device (e.g. /dev/sdb or /dev/mmcblk0)"
    exit 1
fi

# Safety: refuse mounted targets
if grep -qs " ${DEV}" /proc/mounts || grep -qs "^${DEV}" /proc/mounts || lsblk -no MOUNTPOINT "${DEV}" | grep -q .; then
    echo "Refusing: ${DEV} (or a partition on it) is mounted. Unmount first."
    exit 1
fi

echo "Image:  ${IMG} ($(du -h "${IMG}" | cut -f1))"
echo "Device: ${DEV} ($(lsblk -dno SIZE "${DEV}"))"
echo "ALL DATA on ${DEV} will be destroyed."
read -r -p "Type 'yes' to write: " ANSWER
[ "${ANSWER}" = "yes" ] || { echo "Aborted."; exit 1; }

echo "Writing... (card-speed dependent, a few minutes)"
sudo dd if="${IMG}" of="${DEV}" bs=4M conv=fsync status=progress
sync

echo ""
echo "Done. Insert the card into the Core3506 and power on."
echo "Serial console: sudo picocom -b 1500000 /dev/ttyUSB0"
