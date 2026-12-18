---
title: OpenWrt basics
---

# OpenWrt basics

The device runs [OpenWrt](https://openwrt.org/) — everything below applies
to it like to any OpenWrt system. This page covers the commands you will
use most; the official [User guide](https://openwrt.org/docs/guide-user/start)
goes much deeper.

## Configuration with uci

OpenWrt keeps configuration in `/etc/config/*` and the `uci` tool edits it:

```sh
uci show network          # dump the network config
uci get network.lan.proto # read one value
```

The web UI writes to the same store — anything you change in the UI shows
up in `uci` and vice versa.

### Set a static IP

The default is a DHCP client on `eth0`. To pin an address instead:

```sh
uci set network.lan.proto='static'
uci set network.lan.ipaddr='192.168.1.50'
uci set network.lan.netmask='255.255.255.0'
uci set network.lan.gateway='192.168.1.1'
uci set network.lan.dns='192.168.1.1'
uci commit network
/etc/init.d/network restart
```

!!! warning "Don't lock yourself out"
    Do this from the serial console or make sure the new address is
    reachable before you log out. If you lose the network, a
    [factory reset](#factory-reset) restores DHCP.

## Services (procd)

Services are managed by procd:

```sh
/etc/init.d/lighttpd status
/etc/init.d/wattkraftd restart
/etc/init.d/dropbear enable    # start at boot
service wattkraftd reload      # equivalent form
```

## Logs

```sh
logread            # system log (syslog ring buffer)
logread -f         # follow
dmesg              # kernel log
```

## Packages with opkg

```sh
opkg update        # refresh package lists (needs internet)
opkg list | grep lua
opkg install <pkg>
opkg files wattkraftd
```

!!! note
    The image is a fixed, tested set of packages — see the
    [manifest](../reference/images.md#manifest-highlights). Adding packages works but
    consumes the SD card's free space, and nothing on this board is
    production-hardened yet. See [status](../advanced/status.md).

## Firmware upgrade

```sh
sysupgrade -v /tmp/openwrt-rockchip-rk3506-core3506_sd-sysupgrade.img.gz
```

Keep config with `-k` (default keeps `/etc/config`); `sysupgrade -n` wipes
it. The web UI's **Upgrade** page does the same from the browser.

!!! warning
    The sysupgrade flow is not yet validated on the Core3506 — the ext4
    sdcard image is rewritten from a PC instead. See
    [image artifacts](../reference/images.md#which-image).

## Factory reset

```sh
firstboot -a && reboot
```

This resets the overlay (config, installed packages) back to the shipped
image state. The Wattkraft daemon's data lives under `/etc/wattkraftd/` and
is wiped with the rest; the microSD boot partition is untouched.

## SSH keys instead of passwords

Add your public key to `/etc/dropbear/authorized_keys` (or paste it on the
web UI's User page), then disable password auth:

```sh
uci set dropbear.@dropbear[0].PasswordAuth='off'
uci commit dropbear
/etc/init.d/dropbear restart
```

## Related

- [Web UI](web-ui.md) — the friendly layer over all of this
- [Troubleshooting](troubleshooting.md)
- [wattkraftd](../advanced/wattkraftd.md) — the `/etc/config/wattkraftd`
  schema
- [Official OpenWrt user guide](https://openwrt.org/docs/guide-user/start)
