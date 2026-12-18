---
title: Image artifacts
---

# Image artifacts

After a build, `bin/targets/rockchip/rk3506/` contains:

| File | What it is |
|---|---|
| `openwrt-rockchip-rk3506-core3506_sd-ext4-sdcard.img.gz` | Full microSD image, ext4 rootfs — **flash this for a first install** (the helper scripts pick it) |
| `openwrt-rockchip-rk3506-core3506_sd-squashfs-sdcard.img` | Full microSD image, squashfs+overlay rootfs (raw, not gzipped) |
| `openwrt-rockchip-rk3506-core3506_sd-ext4-sysupgrade.img.gz` | Upgrade image, ext4 — for the (not yet validated) sysupgrade flow |
| `openwrt-rockchip-rk3506-core3506_sd-squashfs-sysupgrade.img.gz` | Upgrade image, squashfs |
| `openwrt-rockchip-rk3506-core3506_sd.manifest` | Exact package list + versions in the image |
| `sha256sums` | Checksums for all of the above |
| `profiles.json` | Machine-readable device/profile description |
| `packages/` | All built IPKs (for opkg-installing individual pieces) |

## Which image

- **First install / reflash**: an `*-sdcard` image, written to the whole
  card — see [flashing](../getting-started/flashing.md).
- **Upgrades**: the `*-sysupgrade` images exist for the `sysupgrade` flow
  (and the web UI Upgrade page), but that path is **not validated** on the
  Core3506 yet; rewriting the card is the reliable route today. Track the
  sysupgrade work in [status & roadmap](../advanced/status.md).
- ext4 vs squashfs: ext4 is a plain writable filesystem; squashfs keeps a
  read-only base + overlay and enables factory reset via the overlay. Both
  boot; ext4 is what the scripts currently default to.

## Manifest (highlights)

The shipped image includes (full list in `.manifest`):

- Base: `base-files`, `busybox`, `dropbear`, `uci`, `ubus`, `uci`, `netifd`,
  `firewall4`/nftables, `opkg`, `procd`
- Web stack: `lighttpd` (+`mod-magnet`, `mod-scgi`), `oui-rpc-core`,
  `oui-ui-core`, OUI apps (`login`, `layout`, `home`, `system`, `backup`,
  `upgrade`, `user`, `acl`, `wattkraft`)
- Product daemon: `wattkraftd` (+`libsqlite3` for its history store)
- Kernel: `kernel - 7.1~…` and the `kmod-*` set (USB incl. `kmod-usb-acm`
  for the RP2040 link, crypto, netfilter, ppp)

Sizes: the sdcard image is ≈ 40 MB flashed (≈ 11.9 MB gzipped) — a 1 GB
microSD is plenty.

## Related

- [Building from source](../advanced/building.md)
- [Flashing](../getting-started/flashing.md)
- [Helper scripts](scripts.md)
