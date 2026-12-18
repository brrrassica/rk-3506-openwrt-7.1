---
title: Supported hardware
---

# Supported hardware

## LuckFox Core3506 (primary target)

The device under active development and testing:

| Item | Detail |
|---|---|
| SoC | Rockchip RK3506 — 32-bit ARM Cortex-A7 |
| Module | [LuckFox Core3506](https://wiki.luckfox.com/) (core board) |
| Storage | **microSD boot only** — the board has no eMMC |
| Ethernet | Single RMII port (`gmac0`, exposed as `eth0`) |
| Firmware | `core3506_sd` image profile (microSD boot) |

The core3506_sd image boots entirely from the microSD card: U-Boot, kernel
and rootfs all live on the card, nothing is written to onboard flash.

## Other RK3506 boards (status)

| SoC | Device | Status |
|---|---|---|
| RK3506 | HZ-RK3506SP MiniEVM (eMMC) | Testing |
| RK3506 | HZ-RK3506SP MiniEVM (NAND) | Testing |
| RK3506 | Luckfox Lyra Pi W | Planned |
| RK3506 | ArmSoM Forge1 | Planned |

## What you need for a bench setup

- **microSD card** — 1 GB or larger is plenty (the image is ~40 MB flashed)
- **USB-serial adapter** — for the console; the board runs at
  **1500000 baud 8N1** (standard Rockchip rate)
- **Ethernet cable + DHCP-enabled network** — the firmware boots as a DHCP
  client on `eth0`; see [first boot](first-boot.md)
- **5 V power** for the board

Later hardware work adds the RP2040 metering/relay controller (USB CDC-ACM)
and the mains-side PDU hardware — see [wattkraftd](../advanced/wattkraftd.md)
and [status & roadmap](../advanced/status.md).

## Related

- [Flash the image](flashing.md) — write the microSD card
- [Status & roadmap](../advanced/status.md) — what is tested and what is not
