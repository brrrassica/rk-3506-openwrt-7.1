# OpenWrt 7.1 for RK3506

A fork of [OpenWrt](https://openwrt.org/) carrying the **Linux 7.1** kernel
and board support for Rockchip's **RK3506** SoC. The first supported target
is the [LuckFox Core3506](https://wiki.luckfox.com/) module — microSD boot,
RMII Ethernet, serial console.

## What this fork is

| Piece | What it is |
|---|---|
| OpenWrt build system | Unchanged upstream tooling — feeds, packages, `menuconfig`, images |
| Linux 7.1 kernel | RK3506 SoC/DTS enablement carried as a patch stack on the 7.1 tree |
| Snapshot kernel source | 7.1 source fetched from a hash-pinned fork ([brrrassica/linux](https://github.com/brrrassica/linux)) so patches cannot break on upstream drift |
| `core3506_sd` profile | microSD-boot image: U-Boot, kernel and rootfs all on one card |

!!! warning "Experimental"
    This port is **not production-ready**. Boot, serial console and Ethernet
    are the areas with the most testing so far; most other peripherals are
    unverified. See [Status & roadmap](advanced/status.md).

## What you can do with it

- Flash a microSD card, boot a Core3506 board, and reach it over Ethernet
- Administer it like any OpenWrt system (`uci`, `opkg`, SSH, `sysupgrade`)
- Rebuild the whole image from source with one command
- Use it as the base for your own RK3506 project

## Where to go next

<div class="grid cards" markdown>

- **Getting started**  
  ---
  [Supported hardware](getting-started/hardware.md) → [flash the image](getting-started/flashing.md) → [first boot](getting-started/first-boot.md).
- **User guide**  
  ---
  [OpenWrt basics](guide/openwrt-basics.md) · [troubleshooting](guide/troubleshooting.md).
- **Advanced**  
  ---
  [Building from source](advanced/building.md) · [architecture](advanced/architecture.md) · [status & roadmap](advanced/status.md).
- **Reference**  
  ---
  [Image artifacts](reference/images.md) · [helper scripts](reference/scripts.md) · [links & licenses](reference/links.md).

</div>

## Documentation map

User-facing topics come first; advanced and developer topics later. Every
page cross-links related topics:

1. **Getting started** — what hardware is supported, how to flash, what to
   expect on first boot.
2. **User guide** — day-to-day use: generic OpenWrt administration and
   problem solving.
3. **Advanced** — building the image, how the firmware is put together, and
   the state of the port.
4. **Reference** — image artifacts, helper scripts, external links.
