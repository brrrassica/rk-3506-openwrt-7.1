---
title: Troubleshooting
---

# Troubleshooting

Common problems in rough order of likelihood. If you hit something not
listed here, please
[open an issue](https://github.com/brrrassica/rk-3506-openwrt-7.1/issues) —
this port is young and feedback is the main source of fixes.

## No serial output

1. Baud rate must be **1500000** (8N1) — the usual failure is leaving a
   terminal at 115200.
2. Check the adapter is recognized: `ls /dev/ttyUSB*` (or `ttyACM*`).
3. Swap TX/RX — this is the classic one.
4. If characters appear but are garbage, it is a baud/buffering mismatch,
   not a dead board.

The helper scripts (`uart.sh`, `flash_and_monitor.sh`) set the rate for you
— see [helper scripts](../reference/scripts.md).

## Boot stops after "Starting kernel ..."

A known issue in this port: after the decompressor prints
`Uncompressing Linux...` the console can go silent during early DRAM setup.
The load address and early-printk settings have been adjusted for this; if
you still hit it, capture the console with `uart.sh` and attach the log to
an issue. Background: [architecture — known issues](../advanced/status.md#known-issues)
and the full notes in
[target/linux/rockchip/rk3506/README.md](https://github.com/brrrassica/rk-3506-openwrt-7.1/blob/develop/target/linux/rockchip/rk3506/README.md).

## Device does not appear on the network

The firmware boots as a **DHCP client on `eth0`** — it will not show up on
a network without a DHCP server.

1. Confirm the link LED is on and your router's lease list contains the
   device.
2. No DHCP server around? Boot once with one (any router or laptop running
   one), set a static IP via `uci` — see
   [OpenWrt basics](openwrt-basics.md#set-a-static-ip).
3. Confirm on the serial console: `ifconfig eth0` should show an inet
   address.

## Web UI unreachable

1. Can you `ping` the device? If not, fix the network first (above).
2. Is the server up? `ssh root@<ip>` then:

   ```sh
   /etc/init.d/lighttpd status
   logread | grep -E "lighttpd|oui"
   ```

3. Try `curl http://<ip>/` from another machine — a plain HTML response
   means the app is there and the problem is browser-side.

## Login does not work

Factory credentials are `admin` / `123456` (see
[first boot](../getting-started/first-boot.md#log-in)). If they were
changed and forgotten, do a [factory reset](openwrt-basics.md#factory-reset).

## wattkraftd / metering hardware

```sh
/etc/init.d/wattkraftd status
logread | grep wattkraftd
ls /dev/ttyACM*          # RP2040 shows up as a CDC-ACM serial port
uci show wattkraftd      # link + outlet configuration
```

- `wattkraftd` talks to the RP2040 controller over `/dev/ttyACM0` at
  115200 baud (configurable in `/etc/config/wattkraftd`). If the port is
  missing, check `dmesg | grep -i cdc_acm` and that the USB cable carries
  data, not just power.
- **Today the web UI runs on mock data** — metering and relay actions from
  the UI are not wired to the daemon yet. This is expected, not a bug; see
  [wattkraftd — current state](../advanced/wattkraftd.md#current-state).

## Reset to factory defaults

```sh
firstboot -a && reboot
```

Restores the shipped image state (config, packages, daemon data). Do it
over SSH or the serial console. Details: [OpenWrt basics](openwrt-basics.md#factory-reset).

## Related

- [First boot](../getting-started/first-boot.md)
- [Status & roadmap](../advanced/status.md) — known issues at the firmware
  level
- [Helper scripts](../reference/scripts.md) — console capture tooling
