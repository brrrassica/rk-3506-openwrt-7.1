# RK3506 OpenWrt Port Notes (Experimental)

> **Important:** RK3506 OpenWrt support is **incomplete and experimental**. It is **not** suitable for production use.

> The user-facing and developer documentation for this firmware lives at
> [brrrassica.github.io/rk-3506-openwrt-7.1](https://brrrassica.github.io/rk-3506-openwrt-7.1/) —
> this file keeps the port-level detail (boot-chain analysis, per-peripheral
> status, patch provenance).

This is the **first** OpenWrt build attempt targeting the Rockchip **RK3506** (32-bit ARM Cortex-A7). Because the Linux mainline kernel does not yet provide full RK3506 support, many features may not work, and the build flow and configuration files are still evolving. Testing feedback is welcome, but do not deploy this in production.

## Overview

This directory contains experimental OpenWrt configuration files for the Rockchip RK3506 (32-bit ARM Cortex-A7) SoC. The work is based on kernel patches and configuration approaches from the [rk-forge](https://github.com/Awesome-Embedded-Learning-Studio/rk-forge) project and is a **community-driven** effort (not official Rockchip support).

Since upstream Linux does not yet fully support RK3506, this port currently relies on extracting patches from the Ubuntu SDK kernel tree to enable basic hardware support. As a result, drivers may be incomplete or untested; some peripherals are not yet verified.

## Current status (testing)

The following is a partial adaptation only. **There is no guarantee** the system will boot reliably.

- 32-bit ARM (armv7) subtarget scaffolding
- Initial kernel configuration based on rk-forge (linux-stable v7.1)
- U-Boot `evb-rk3506` variant build support
- DDR firmware `rk3506_ddr_750MHz_v1.04.bin` integration
- Initial image packaging and boot script work
- Kernel patches **not fully validated**; they should ideally be regenerated from the Ubuntu SDK kernel sources
- Only briefly tested on **LuckFox Core3506** (microSD; the board has no eMMC)
- Ethernet, display, audio, and other peripherals are **not thoroughly tested**

## Modified files (summary)

### 1. Target configuration
- `target/linux/rockchip/rk3506/target.mk` — 32-bit ARM subtarget configuration
- `target/linux/rockchip/Makefile` — RK3506 subtarget only (in this tree)

### 2. Kernel configuration
- `target/linux/rockchip/rk3506/config-7.1` — kernel config based on rk-forge linux-stable v7.1
- `patches-7.1/` — RK3506 kernel patches based on rk-forge linux-stable v7.1

### 3. U-Boot support
- `package/boot/uboot-rk35xx/Makefile` — adds `evb-rk3506` variant (32-bit, no ATF)
- Uses `rk3506_defconfig`, `DEFAULT_DEVICE_TREE=rk3506-evb`

### 4. rkbin support
- `package/boot/rkbin/Makefile` — adds RK3506 DDR firmware support
- DDR firmware: `rk3506_ddr_750MHz_v1.04.bin` (placed under `dl/` in a typical build setup)

### 5. Image packaging
- `target/linux/rockchip/image/rk3506.mk` — device definitions (LuckFox Core3506, microSD)
- `target/linux/rockchip/image/rk3506.bootscript` — U-Boot boot script
- `target/linux/rockchip/image/Makefile` — adds `rk3506-img` build steps

### 6. DTS files
- `target/linux/rockchip/files/arch/arm/boot/dts/` — RK3506 base DTS files
- `target/linux/rockchip/patches-7.1/0001-ARM-dts-rockchip-rk3506b-aes-SFC-W25N04KV-SPI-NAND-R.patch` — RK3506 SoC DTSI + SFC support (creates `rk3506.dtsi`)

## Known issues and TODOs

### High priority

**1. Kernel early boot hang (fixed-up behavior, needs verification)**

Symptom: after `Starting kernel ...` the serial port goes silent. The kernel previously faulted in `memblock_free_all()` around `Bad page state pfn:0631e` (~99 MiB) and could be invisible without earlycon.

Root cause / validation notes:
- Older U-Boot display fixups could mis-reserve memory if the framebuffer was not initialized; adding a placeholder `rockchip,fb-logo` node caused incorrect reservation of `[0, 32 MiB)` and was removed.
- Recent logs show `Uncompressing Linux...`, so zImage entry and DEBUG_LL appear fine; the stall occurs when the decompressor first writes into low DRAM. Prefer validating OP-TEE/secure memory hardware granularity.
- Missing `CONFIG_SERIAL_EARLYCON` and `CONFIG_EARLY_PRINTK` made early Oops messages invisible.

Fix status:
- Removed the `rockchip,fb-logo` placeholder node that caused incorrect `[0, 32 MiB)` reservation
- Kernel decompression load address raised to `0x00208000`, leaving the low 2 MiB reserved for OP-TEE/security firewall assumptions
- `CONFIG_SERIAL_EARLYCON=y` and `CONFIG_EARLY_PRINTK=y` are present in the final kernel config
- Needs reflash and verification; from U-Boot run `md 0x0631e000` to inspect logo data if relevant

**2. Verify system boot**

- Test whether the generated image boots on real hardware
- Verify serial output; confirm kernel and rootfs mount correctly
- Investigate kernel panics or missing drivers

### Medium priority

**3. Board DTS customization**

Board DTS files are based on EVB references and should be adjusted for real hardware, for example:
- `rk3506b-luckfox-lyra-pi-w-sd.dts`
- `rk3506-armsom-forge1.dts`

Items to configure per board:
- Ethernet PHY address and type
- LED / GPIO key configuration
- Power management and suspend/resume behavior

**4. Peripheral validation**

- Network (Ethernet/WiFi)
- USB host/device
- Display output (DRM/GPU)
- Audio (I2S/Codec)
- MMC/SD stability

### Low priority

**5. More board support**

Currently only the LuckFox Core3506 is targeted. Possible future additions:
- Luckfox Lyra Pi W
- ArmSoM Forge1
- Other RK3506 boards

**6. Kernel version bump**

Consider moving to a newer LTS kernel (e.g. 6.6) when practical to gain upstream alignment.

## Contributing and feedback

This is a community experiment. Contributions are welcome:
- Test on real hardware and report results
- Submit kernel patches, fixes, or improvements
- Share DTS changes and debugging notes

Please include full serial logs and clear reproduction steps when filing issues.

Additional areas of interest (examples): WiFi/BT modules, display interfaces.

### Kernel configuration tweaks

```bash
# After the initial build you can adjust the kernel config with:
make kernel_menuconfig CONFIG_TARGET=rk3506
```

## Build instructions

```bash
# 1. Update feeds
./scripts/feeds update -a
./scripts/feeds install -a

# 2. Select the RK3506 target
make menuconfig
# Target System: Rockchip
# Subtarget: RK3506 boards (32 bit)
# Target Profile: select Luckfox Lyra or ArmSoM Forge1 (as available)

# 3. Build
make -j$(nproc) V=s
```

## Boot flow

```
BootROM -> MiniLoaderAll (DDR+SPL, sector 64)
        -> U-Boot ITB (sector 0x4000)
        -> boot.scr (distro_bootcmd, boot partition mmc:1)
        -> OpenWrt FIT image (zImage + DTB, lzma decompressed to 0x03200000)
        -> zImage self-decompresses to 0x00008000, DTB loaded at 0x02000000
        -> Rootfs (squashfs + overlay, mmc:2)
```

Notes:
- RK3506 is 32-bit ARM (Cortex-A7). The kernel is packaged as a self-decompressing
  `zImage` inside the FIT (`KERNEL_NAME := zImage`, subtarget `KERNELNAME:=zImage dtbs`).
  A bare `Image` is not relocatable and will hang early in `head.S` when loaded at the
  high entry address `0x03200000`.
- The FDT is loaded at `0x02000000`, above the decompressed kernel area starting at
  `0x00008000`, to avoid being overwritten during kernel decompression.

Additional notes:
- U-Boot SPL loads `u-boot.itb` from raw sector `0x4000` (`dd seek=16384`). In
  `package/boot/uboot-rk35xx/Makefile`, `CONFIG_SYS_MMCSD_RAW_MODE_U_BOOT_USE_PARTITION`
  is disabled and `CONFIG_SYS_MMCSD_RAW_MODE_U_BOOT_SECTOR=0x4000` is set so SPL loading
  matches the image layout.
- U-Boot proper uses `distro_bootcmd` to scan the boot partition (ext4; requires
  `CONFIG_CMD_EXT4` / `CONFIG_FS_EXT4`), runs `boot.scr`, then boots the FIT with `bootm`.

## References

- Sibling directory: `../rk3506-ubuntu/` — Ubuntu SDK packaging reference
- Partition layout: see `rk3506-ubuntu/device/rockchip/rk3506/parameter-lyra-sdmmc.txt`
- U-Boot config: `rk3506-ubuntu/u-boot/configs/rk3506_luckfox_defconfig`
- Kernel config: `rk3506-ubuntu/kernel-6.1/arch/arm/configs/rk3506_luckfox_defconfig`
