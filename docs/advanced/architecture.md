---
title: Firmware architecture
---

# Firmware architecture

How the image is put together: boot chain, kernel policy, and the patch
stacks. For the application layer (web UI + daemon), see
[OUI integration](oui-integration.md) and [wattkraftd](wattkraftd.md).

## Boot chain

```
BootROM (SoC mask ROM)
  └─ SPL/TPL  — DDR init from the rkbin blob (rk3506_ddr_750MHz)
       └─ U-Boot (evb-rk3506, rk3506_defconfig, DT rk3506-evb)
            └─ boot script (target/linux/rockchip/image/rk3506.bootscript)
                 └─ Linux 7.1 zImage (load address 0x00208000) + DTB
                      └─ OpenWrt rootfs on the microSD
```

- The DDR init blob comes from the `rkbin` package, with every blob URL
  pinned to a specific rkbin commit (`package/boot/rkbin/Makefile`) so
  builds never chase a moving upstream.
- The kernel decompresses to `0x00208000` — the low 2 MiB is left reserved
  (OP-TEE/secure-firewall assumptions of the port; see the
  [rk3506 port notes](https://github.com/brrrassica/rk-3506-openwrt-7.1/blob/develop/target/linux/rockchip/rk3506/README.md)).

## Kernel source policy

The kernel is **Linux 7.1** (`LINUX_VERSION-7.1` in `include/kernel-7.1`),
fetched as a source **snapshot**:

- `LINUX_SITE` points at [brrrassica/linux](https://github.com/brrrassica/linux),
  a fork of `torvalds/linux` created specifically as a snapshot.
- The fork's `v7.1` tag archive is **byte-identical** to the upstream tag
  archive (`sha256 ad7f8010…`, pinned as `LINUX_KERNEL_HASH`).
- A fork is independent of upstream once created, so patch drift caused by
  upstream history rewrites or tag deletions cannot happen.

## Patch stacks

Kernel patches live in three generic stacks plus the target's own, applied
in order at build time:

| Stack | Directory | Purpose |
|---|---|---|
| Backports | `target/linux/generic/backport-6.6/` | upstream-stable material (6.6 baseline) |
| Pending | `target/linux/generic/pending-6.6/` | patches awaiting upstream merge |
| Hacks | `target/linux/generic/hack-6.6/` | OpenWrt build hacks (incl. `220-arm-gc_sections`) |
| RK3506 | `target/linux/rockchip/patches-7.1/` | SoC/DTS support from the rk-forge / Ubuntu SDK work |

Notable fork-specific patches:

- `target/linux/generic/hack-7.1/220-arm-gc_sections-keep-modinfo.patch` —
  `CONFIG_LD_DEAD_CODE_DATA_ELIMINATION` turns on `--gc-sections` for the
  final vmlinux link; without `KEEP`, the linker garbage-collects
  `.modinfo`, `modules.builtin` comes out empty, and kmod packaging fails
  (`ERROR: module '.../crypto_hash.ko' is missing`). The patch adds
  `KEEP(*(.modinfo))` to the `MODINFO` macro.

## Device & image definitions

- Device profiles: `target/linux/rockchip/image/rk3506.mk` — `core3506_sd`
  ships the OUI stack + `kmod-usb-acm` (RP2040 link) in `DEVICE_PACKAGES`.
- Boot script: `target/linux/rockchip/image/rk3506.bootscript`.
- Board defaults (network etc.): `target/linux/rockchip/rk3506/base-files/`.
- DTS: `target/linux/rockchip/files/arch/arm/boot/dts/` (+ the RK3506 DTSI
  patch above).

## Kconfig layering

The final kernel `.config` is a merge: generic config → target config →
subtarget config, with kmod `=m` overrides folded in by `scripts/kconfig.pl`
(target `=y` wins over a kmod `=m` by design — a kmod whose symbol was
forced built-in is shipped as an empty stub package that relies on
`modules.builtin`, which is why the `.modinfo` patch above matters).

Known issues of the port (boot hangs, unverified peripherals, DTS
per-board work) are tracked in the [status page](status.md#known-issues) and
the [rk3506 port notes](https://github.com/brrrassica/rk-3506-openwrt-7.1/blob/develop/target/linux/rockchip/rk3506/README.md).

## Related

- [Building from source](building.md) — commands and artifacts
- [OUI integration](oui-integration.md) — the application layer
- [wattkraftd](wattkraftd.md) — the hardware daemon
- [Status & roadmap](status.md)
