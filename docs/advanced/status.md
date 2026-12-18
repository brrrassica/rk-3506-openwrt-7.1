---
title: Status & roadmap
---

# Status & roadmap

!!! warning "Experimental"
    This firmware is **not production-ready**. Expect rough edges.

## What works today

| Area | State |
|---|---|
| Image build (full firmware, `-j4`) | Green end-to-end on the reference host |
| Boot on LuckFox Core3506 (microSD) | Boots to shell; U-Boot + kernel path validated |
| Serial console (1500000 8N1) | Works, early console enabled |
| Ethernet (`eth0`, RMII) | DHCP client; link tested |
| Web UI | Served by lighttpd on `:80`; login functional |

## Known issues

From the
[rk3506 port notes](https://github.com/brrrassica/rk-3506-openwrt-7.1/blob/develop/target/linux/rockchip/rk3506/README.md)
— consult it for full detail:

- **Kernel early-boot hang** — console can go silent after
  `Uncompressing Linux...` during early DRAM setup; load address and
  early-printk mitigations are in, needs reflash/verification on more
  boards.
- **Peripherals not thoroughly tested** — USB, display, audio, NAND/eMMC
  variants; only microSD + Ethernet have had real bench time.
- **Board DTS files are EVB-derived** — per-board work (PHY address, LEDs,
  keys, power management) is still open for Lyra Pi W and ArmSoM Forge1.
- Kernel patches from the Ubuntu SDK tree should be regenerated/reviewed
  before relying on them.

## Not yet validated

- The `sysupgrade` flow — the upgrade images build, but rewriting the
  microSD card is the reliable upgrade route today (see
  [image artifacts](../reference/images.md#which-image)).
- Other RK3506 boards (Lyra Pi W, ArmSoM Forge1) — DTS work is open.
- Static addressing / DHCP server defaults — today the device is a DHCP
  client on `eth0` (see [OpenWrt basics](../guide/openwrt-basics.md#set-a-static-ip)).

## Roadmap

Fork-level priorities, in rough order:

1. Stabilize boot on the Core3506 across boards and microSD cards.
2. Verify more peripherals (USB, display, audio) and refresh the SDK
   patch stack.
3. Expand board support beyond the Core3506.
4. Harden the build (reproducible images, pinned sources).

Firmware-level fixes land on `develop` of this repo; the kernel source is a
hash-pinned [snapshot fork](architecture.md#kernel-source-policy) so patches
cannot be broken by upstream drift.

## Reporting problems

[Open an issue](https://github.com/brrrassica/rk-3506-openwrt-7.1/issues)
with a serial console log if possible (`uart.sh` captures one — see
[helper scripts](../reference/scripts.md)).

## Related

- [Troubleshooting](../guide/troubleshooting.md)
- [Architecture](architecture.md)
