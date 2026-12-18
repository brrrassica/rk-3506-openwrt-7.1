---
title: First boot
---

# First boot

## Watch the serial console (recommended)

The console is the only reliable window into a first boot. Connect a
USB-serial adapter and use 1500000 baud 8N1 — the standard Rockchip rate:

```sh
picocom --baud 1500000 --databits 8 --parity n --flow n /dev/ttyUSB0
```

From the firmware repo you can use the capture script instead (it logs the
session to a file):

```sh
bash uart.sh                 # or: SERIAL=/dev/ttyUSB1 BAUD=1500000 bash flash_and_monitor.sh
```

A healthy boot prints the U-Boot banner, then the kernel log, then the
OpenWrt banner and a login prompt. If you see nothing, check the
[troubleshooting page](../guide/troubleshooting.md#no-serial-output).

## Network

The firmware boots with a **DHCP client on `eth0`** (the board's single
Ethernet port). Plug the cable into a network with a DHCP server (your
router, or a test laptop running one) and find the device:

- Check your router's client list / DHCP lease table, or
- Scan your subnet, e.g. `nmap -p 22,80 --open 192.168.1.0/24`

To switch the device to a static address later, see
[OpenWrt basics](../guide/openwrt-basics.md#set-a-static-ip).

## Log in

```sh
ssh root@<ip>
```

OpenWrt allows root login with an **empty password** out of the box.
Set a password immediately:

```sh
passwd
```

## What runs on the device

| Service | Role |
|---|---|
| `dropbear` | SSH |

!!! note "Headless image"
    The default image ships no web interface — no LuCI, no web UI — just
    like an upstream OpenWrt default build. Administer it over SSH, or add
    a web interface of your choice at image build time.

## Related

- [OpenWrt basics](../guide/openwrt-basics.md) — uci, opkg, upgrades
- [Troubleshooting](../guide/troubleshooting.md) — when boot or network fail
