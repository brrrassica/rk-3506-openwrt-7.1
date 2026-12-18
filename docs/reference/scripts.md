---
title: Helper scripts
---

# Helper scripts

Small host-side scripts in the firmware repo root that wrap flashing and
console work for the Core3506 (which boots from microSD only).

| Script | Purpose |
|---|---|
| `flash_sdcard.sh` | Write an sdcard image to a microSD card |
| `flash_and_test.sh` | Flash **and then** follow the serial boot |
| `flash_and_monitor.sh` | Follow the serial boot (no flashing) |
| `uart.sh` | Serial console capture with timestamped log file |

## flash_sdcard.sh — flash the card

```sh
bash flash_sdcard.sh /dev/sdX
```

- Finds the newest `*core3506_sd*-sdcard.img(.gz)` under
  `bin/targets/rockchip/rk3506/`, decompressing if needed.
- Safety checks: refuses partition nodes (whole device only), refuses
  mounted devices, lists candidate removable disks if you omit the
  argument.
- Override the image directory with `OPENWRT_DIR=/path/to/repo`.

## flash_and_test.sh / flash_and_monitor.sh — serial follow

```sh
bash flash_and_test.sh /dev/sdX     # flash, then monitor
bash flash_and_monitor.sh           # monitor only
SERIAL=/dev/ttyUSB1 BAUD=1500000 bash flash_and_monitor.sh
```

- Default serial device `/dev/ttyUSB0`, default baud `1500000` (both
  overridable via the `SERIAL`/`BAUD` env vars).
- Boot log is saved to `serial_boot_<timestamp>.log` in the repo root.

## uart.sh — plain console capture

```sh
bash uart.sh
```

Runs `picocom` at 1500000 8N1 with CRLF translation and writes
`uart_<timestamp>.log`. Exit with `Ctrl+A`, release, `Q`. Override
`TTY_DEV`/`BAUD_RATE` by editing the script (the flash/monitor scripts are
the env-var-driven alternative).

## Typical flows

```sh
# First flash + watch it boot:
bash flash_and_test.sh /dev/sdX

# Reproduce a boot issue, capture a log for an issue report:
bash flash_and_monitor.sh
```

See [troubleshooting](../guide/troubleshooting.md) for what to look for in
the log.

## Related

- [Flashing](../getting-started/flashing.md)
- [First boot](../getting-started/first-boot.md)
- [Image artifacts](images.md)
