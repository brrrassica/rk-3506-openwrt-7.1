---
title: Flash the image
---

# Flash the image

The LuckFox Core3506 boots from microSD only, so "installing" the firmware
means writing the sdcard image to the card.

## 1. Get an image

Built images land in `bin/targets/rockchip/rk3506/` after a build and are
named like:

```
openwrt-rockchip-rk3506-core3506_sd-ext4-sdcard.img.gz
openwrt-rockchip-rk3506-core3506_sd-squashfs-sysupgrade.img.gz
...
```

There are no prebuilt releases yet — for now, [build the image from
source](../advanced/building.md) and take the files from `bin/targets/`
(or from the CI artifacts once the docs pipeline is in place).

Which image?

- **`...-ext4-sdcard.img.gz`** — the one to flash for a first install. The
  helper scripts pick this one automatically.
- **`...-squashfs-sdcard.img` / `...-sysupgrade.img.gz`** — built for the
  future OTA/sysupgrade flow; the sysupgrade path is not validated on this
  board yet. See [image artifacts](../reference/images.md).

Verify the download against `sha256sums` (next to the images) if someone
handed you the files.

## 2. Identify the SD card device

Plug the card into your computer and find its device node:

```sh
lsblk -d -o NAME,SIZE,RM,MODEL
# e.g. /dev/sdb (removable, size matches your card)
```

!!! danger "Double-check the device"
    Writing to the wrong device destroys its data. Make sure the device
    matches the size/removability of your SD card.

## 3. Write the image

=== "Linux — helper script (recommended)"

    From the firmware repo root:

    ```sh
    bash flash_sdcard.sh /dev/sdX
    ```

    The script finds the newest image (decompressing the `.gz` if needed),
    refuses partition nodes and mounted devices, writes the image, and
    verifies the result. See [helper scripts](../reference/scripts.md).

=== "Linux — manual"

    ```sh
    gunzip -k openwrt-rockchip-rk3506-core3506_sd-ext4-sdcard.img.gz
    sudo dd if=openwrt-rockchip-rk3506-core3506_sd-ext4-sdcard.img \
        of=/dev/sdX bs=4M conv=fsync status=progress
    sync
    ```

=== "Windows / macOS"

    Use [balenaEtcher](https://etcher.balena.io/) or Rufus (Windows) and
    select the `.img.gz` file directly — both handle decompression.

## 4. Boot

Insert the card into the Core3506 and power it on — there is no separate
flash step; the board boots straight from the card. Follow
[first boot](first-boot.md) to watch the console and find the device on
your network.

## Related

- [First boot](first-boot.md) — serial console, DHCP, web UI
- [Image artifacts](../reference/images.md) — what each file is
- [Building from source](../advanced/building.md) — produce your own images
