# Wattkraft PDU firmware

OpenWrt-based firmware for the **Wattkraft PDU** — an 8-outlet network power
distribution unit built on the Rockchip **RK3506** SoC (LuckFox **Core3506**
module).

The firmware combines three parts:

| Part | What it is | Where it lives |
|---|---|---|
| OpenWrt fork | Build system, kernel 7.1, base system | [brrrassica/rk-3506-openwrt-7.1](https://github.com/brrrassica/rk-3506-openwrt-7.1) (this repo) |
| OUI web UI | Vue3 + Element Plus single-page app, JSON-RPC backend | [acabtech/wattkraft-oui](https://github.com/acabtech/wattkraft-oui) (wired in as a feed) |
| wattkraftd | Hardware daemon: metering, relays, schedules, audit log | `services/wattkraftd` in the OUI fork |

!!! warning "Experimental"
    This firmware is **not production-ready**. Boot, serial console, Ethernet
    and the web UI are the areas with the most testing so far; most other
    peripherals are unverified. See [Status & roadmap](advanced/status.md).

## What you can do with it

- Flash a microSD card, boot the PDU, and reach it over Ethernet
- Use the OUI web UI: overview, outlet control, monitoring, schedules,
  network and system settings
- Administer the device like any OpenWrt system (`uci`, `opkg`, SSH,
  `sysupgrade`)
- Rebuild the whole image from source with one command

## Where to go next

<div class="grid cards" markdown>

- **Getting started**  
  ---
  [Supported hardware](getting-started/hardware.md) → [flash the image](getting-started/flashing.md) → [first boot](getting-started/first-boot.md).
- **User guide**  
  ---
  [Web UI](guide/web-ui.md) · [OpenWrt basics](guide/openwrt-basics.md) · [troubleshooting](guide/troubleshooting.md).
- **Advanced**  
  ---
  [Building from source](advanced/building.md) · [architecture](advanced/architecture.md) · [OUI integration](advanced/oui-integration.md) · [wattkraftd](advanced/wattkraftd.md).
- **Reference**  
  ---
  [Image artifacts](reference/images.md) · [helper scripts](reference/scripts.md) · [links & licenses](reference/links.md).

</div>

## Documentation map

User-facing topics come first; advanced and developer topics later. Every
page cross-links related topics:

1. **Getting started** — what hardware is supported, how to flash, what to
   expect on first boot.
2. **User guide** — day-to-day use: the web UI, generic OpenWrt
   administration, and problem solving.
3. **Advanced** — building the image, how the firmware is put together, the
   web UI packaging pipeline, and the hardware daemon.
4. **Reference** — image artifacts, helper scripts, external links.
