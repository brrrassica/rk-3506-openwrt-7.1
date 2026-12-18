---
title: Status & roadmap
---

# Status & roadmap

!!! warning "Experimental"
    This firmware is **not production-ready**. Expect rough edges; do not
    deploy where a dropped outlet means damage.

## What works today

| Area | State |
|---|---|
| Image build (full firmware, `-j4`) | Green end-to-end on the reference host |
| Boot on LuckFox Core3506 (microSD) | Boots to shell; U-Boot + kernel path validated |
| Serial console (1500000 8N1) | Works, early console enabled |
| Ethernet (`eth0`, RMII) | DHCP client; link tested |
| OUI web UI (login, layout, apps) | Served by lighttpd; pages and auth functional |
| wattkraftd | Builds, installs, host tests green vs mock RP2040 |
| UI ↔ daemon RPC bridge | **Not wired yet** — UI runs on mock data |
| RP2040 metering/relay firmware | **Not written yet** (M4) |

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

## Deliberate deferrals

| Item | When | Note |
|---|---|---|
| HTTPS/TLS for the web UI | M4/M6 hardening | lighttpd TLS modules are already in the feed; cert management pending |
| Static product addressing | M4/M6 | today: DHCP client on `eth0` (see [OpenWrt basics](../guide/openwrt-basics.md#set-a-static-ip)) |
| Feed `src-git` pinning ("golden image") | M6 | today the UI feed tracks the working tree |
| Upstream OUI sync | as needed | fork trails `zhaojh329/oui`; sync via `vendor/` branch |
| Mobile app + bearer-token API | M4/M5 | contract drafted in the
  [public API doc](https://github.com/acabtech/wattkraft-oui/blob/develop/docs/protocols/public-api.md) |

## Roadmap context

Planning lives in the UI fork (it doubles as the product repo):

- [ROADMAP.md](https://github.com/acabtech/wattkraft-oui/blob/develop/ROADMAP.md) —
  architecture + milestone map (M0 baseline → M6 v0.1.0)
- [plans/milestones.md](https://github.com/acabtech/wattkraft-oui/blob/develop/plans/milestones.md) —
  the v0.1.0 release plan (scope freeze, backlog, CI)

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
- [wattkraftd](wattkraftd.md)
