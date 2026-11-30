# RK3506 Cortex-M0 firmware (m0rt)

Firmware and boot plumbing for the RK3506's Cortex-M0 subsystem on the
LuckFox Core3506, built and shipped as an OpenWrt image.  Sources of
truth live in the [brrrassica/rk3506-mcu](https://github.com/brrrassica/rk3506-mcu)
fork; this package mirrors `m0rt/` in-tree and cross-compiles it with
the target toolchain (pure Thumb-1, `-nostdlib`, **no libgcc** — the
ARMv7 libgcc is not safe on the M0).

## Module stack

| Module                | Provides                                            |
|-----------------------|-----------------------------------------------------|
| `rk3506-rproc`        | remoteproc driver; loads the ELF into the M0 TCM, starts it (auto on probe) |
| `rk3506-m0-shmem`     | `/dev/m0shmem` — mmap-able window over the 1 MiB A7↔M0 carve-out |
| `rk3506-mbox`         | mailbox controller (V2 semantics, single channel per block) |
| `rk3506-mbox-client`  | `/dev/m0mbox` — write 8 bytes `{u32 cmd, u32 data}` to send to the M0; read blocks for M0-published messages |

Boot: `/etc/init.d/rk3506-m0` (UCI `/etc/config/rk3506-m0`, default
off).  Test everything: `/usr/bin/m0-e2e-test`.  Set `DB_GPIO`/`DB_PIN`
to also exercise the GPIO doorbell (e.g. on the Core3506:
`DB_GPIO=0xff870000 DB_PIN=0 m0-e2e-test` — gpio1 PA0, unclaimed).

## Memory map

- M0 TCM: 32 KiB at `0xfff84000` (A7 alias; the M0 sees it at address
  0 — firmware links TCM-relative).
- A7↔M0 carve-out: 1 MiB at `0x1ff00000` (`m0-shmem@1ff00000`, no-map),
  `/dev/m0shmem` mmap.
- Mailbox1 block: `0xff291000`, 0x20 bytes, IRQ `GIC_SPI 139`.
- M0-owned peripherals: **SPI1** (`0xff130000`), **UART4**
  (`0xff0e0000`), CAN0/1, PWM, GPIO doorbell bank — none claimed by
  Linux.  Linux keeps spi0, i2c0/1/2, uart0/2, both GMACs, SFC.
  Actual Core3506 DT state: spi0 and i2c0 are *disabled* (spi0 has
  two inert SPI-NOR children; there is no TROPIC01 node in this
  port), i2c2 carries the LT8912b HDMI bridge — the M0 partition
  reserves them for Linux regardless, so enabling them later never
  collides with the M0.  The mcu DT node's clock list keeps the
  M0's peripheral clocks ungated; `STCLK_M0` runs at 200 MHz.

## Shared-window layout (`shmem_layout.h`)

Single contract header, **byte-identical** in three places:
`rk3506-mcu:mcu_firmware/shmem_layout.h`, this package's
`m0rt/shmem_layout.h` and `package/utils/m0shmem-ctl/src/`.  All
offsets are enforced by `_Static_assert` in the firmware.

| Offset   | Block                                                          |
|----------|----------------------------------------------------------------|
| `0x000`  | ping/pong: magic, fw_version, ping_seq, pong_count, alive, last_seq, uptime_ticks, req/echo payload |
| `0x100`  | UART4 echo config: sclk, baud, RMIO tx/rx pads, echo_count (`UAR4` commit magic) |
| `0x140`  | SPI1 master: cs, bauddiv, mode, len, status, xfer_count, RMIO pads, tx/rx buffers |
| `0x200`  | GPIO doorbell: gpio bank base, pin, active level, ring_count (`DBL1`) |
| `0x214`  | mailbox: block base, rx cmd/data/count, tx cmd/data/seq/count (`MBX1`) |
| `0x200`  | doorbell: gpio base/pin/active-high, ring_count (`DBL1`)               |
| `0x100`  | uart4 echo: sclk/baud, rmio pads (0xFF = no routing), echo_count       |
| `0x140`  | spi1 xfer: cs/bauddiv/mode/len, rmio pads (0xFF = no routing), tx/rx   |

## SPI1 transfers

`m0shmem-ctl spi <cs> <bauddiv> <mode> <hex> [clk mosi miso csn]`
runs a full-duplex transfer through the M0's `spi_xfer` service.  The
RMIO pad fields default to 0xFF (leave the crossbar alone — pads must
already be routed); pass the four pad numbers explicitly to have the
M0 route them for that transfer.  Never leave them zero: the firmware
routes anything != 0xFF, and pad 0 is uart1's RX.

## UART4 echo

`m0shmem-ctl uart4 <sclk-hz> <baud> [rmio-tx rmio-rx]` commits the
echo service config (magic bump at 0x100): the M0 reinits the port
(divisor computed without libgcc division), prints a `UART4` banner,
and echoes every received byte, counting them at `echo_count`
(`m0shmem-ctl dump 70 | tail -1` reads it).  Test with a loopback
plug or wire the second board's RX to the Core3506 TX pad.

## Mailbox protocol

A7→M0: client `write()`s `{cmd, data}` to `/dev/m0mbox`; the controller
writes `data<<32\|cmd` to the block's A2B_CMD/DAT (the combined 64-bit
write is the trigger).  m0rt services the half interrupt-driven
(M0 NVIC IRQ 22, MAILBOX_8MUX1 per the TRM; poll fallback), acks by
writing RX_DONE back,

M0→A7: `m0shmem-ctl mboxtx <cmd> <data>` (or any window writer) fills
the TX window and bumps `tx_seq` (the commit signal).  The M0 checks
`B2A_STATUS.RX_DONE` before sending: that bit is set by hardware on its
own write and cleared by the A7 driver's IRQ handler, so "busy" means
the A7 has not yet consumed the previous message — the send is skipped
and `tx_count` does not move.  `mboxtx` waits for `tx_count` to grow
and reports the busy/timeout case instead of assuming success.
Re-running `mbox` with a different block base re-initialises the
service (base change is the re-config signal; needs fw_version >= 7).
tx_cmd/tx_data and bumps tx_seq; m0rt mirrors the send into the B2A
half once the previous message is acked by the A7 IRQ; the controller
IRQ delivers it to the client's `read()`/`poll()`.

Flow control is the RX_DONE ack pair — a message is never overwritten
mid-read.  Caveat to verify on first hardware run: the M0's TX
busy-check is the A7-side ack, not a confirmed hardware TX_DONE mirror.

## Troubleshooting

- `m0shmem-ctl info` — is the M0 alive, which fw_version/capabilities?
- No `pong` — check `remoteproc0/state`, `dmesg` for "Invalid rproc
  address" (ELF must be TCM-relative) and "M0 MCU FW is too big".
- No `mbox` output — `/dev/m0mbox` present?  fw_version ≥ 5?
  `PCLK_MAILBOX` ungated?
- Doorbell silent — arm it first (`m0shmem-ctl doorbell <bank> <pin>`
  commits the `DBL1` config); gpio bank clocks in the mcu node's
  clock list, pin not claimed by Linux, `ring_count` growing?
