---
title: Building from source
---

# Building from source

One repo produces the whole image; a second repo supplies the web UI as a
feed.

## Prerequisites

A Linux build host with the standard
[OpenWrt build requirements](https://openwrt.org/docs/guide-developer/build-system/install-buildsystem)
(case-sensitive filesystem; Debian/Ubuntu/Fedora/Arch package lists are in
the linked page). You also need:

- ~25 GB free disk, 8 GB RAM
- **Node.js ≥ 20.9** on the `PATH` — the web UI is built with vite at image
  build time. If your host node is too old (or missing), see
  [the node fallback](#node-on-the-build-host).

The kernel toolchain (GCC 13.3 for `arm_cortex-a7+vfpv4`, binutils,
musl) is built by the build system itself.

## Clone

```sh
git clone https://github.com/brrrassica/rk-3506-openwrt-7.1.git
cd rk-3506-openwrt-7.1

# The web UI feed — as a sibling of this repo:
git clone https://github.com/acabtech/wattkraft-oui.git ../wattkraft-oui
```

The feed line in `feeds.conf.default` is `src-link oui ../../wattkraft-oui`,
resolved relative to `feeds/` — a sibling checkout of the UI repo is all
the wiring it needs. See
[OUI integration](oui-integration.md#feed-mechanics) for how the feed is
consumed.

## Build

```sh
./scripts/feeds update packages          # network, one-time
./scripts/feeds update oui               # local symlink, instant
./scripts/feeds install oui-rpc-core oui-ui-core wattkraftd oui-app-wattkraft \
    oui-app-login oui-app-layout oui-app-home oui-app-system \
    oui-app-backup oui-app-upgrade oui-app-user oui-app-acl
make defconfig                           # resolves DEPENDS into .config
make -j4                                 # full image
```

!!! important "Always build with `-j4`"
    This fork is verified with **four jobs**. Do not substitute `-j$(nproc)` —
    heavier parallelism has produced flaky toolchain builds here, and every
    documented command in this project assumes `-j4`.

After the first full build, incremental rebuilds are quick:

```sh
make -j4                                 # rebuild what changed
make target/linux/compile -j4            # kernel only
make package/feeds/oui/wattkraftd/compile -j4   # one package
```

Full builds take roughly an hour on a modern 4-core machine (the first run
also builds the cross toolchain).

## What you get

Images in `bin/targets/rockchip/rk3506/`:

```
openwrt-rockchip-rk3506-core3506_sd-ext4-sdcard.img.gz      ← flash this
openwrt-rockchip-rk3506-core3506_sd-squashfs-sdcard.img
openwrt-rockchip-rk3506-core3506_sd-ext4-sysupgrade.img.gz
openwrt-rockchip-rk3506-core3506_sd-squashfs-sysupgrade.img.gz
openwrt-rockchip-rk3506-core3506_sd.manifest                ← package list
sha256sums
```

See [image artifacts](../reference/images.md) for the full list and
[flashing](../getting-started/flashing.md) to write it.

## Node on the build host

The OUI apps build with vite. By default the build uses a host-installed
node (`CONFIG_OUI_USE_HOST_NODE=y`, needs ≥ 20.9). If your node is older or
you want a hermetic build, unset that option and the build system compiles
`node/host` from the packages feed instead — budget an extra 30–60 minutes
on the first build.

```sh
make menuconfig      # under Advanced → uncheck "Use host node"
```

## Kernel source policy

The 7.1 kernel source is fetched from
[brrrassica/linux](https://github.com/brrrassica/linux) — a snapshot fork of
`torvalds/linux` whose `v7.1` tag archive is byte-identical to upstream's
and pinned by hash. Patches cannot be broken by upstream drift. See
[architecture](architecture.md#kernel-source-policy).

## Troubleshooting a build

| Symptom | Fix |
|---|---|
| Toolchain/gcc errors early | Re-run with `-j4` exactly; a clean `make toolchain/clean` + rebuild has cleared flaky host-env cases |
| `module '.../crypto_hash.ko' is missing` | Fixed by the `KEEP(*(.modinfo))` kernel patch — make sure `target/linux/generic/hack-7.1/` patches are applied (do a `make target/linux/clean`) |
| OUI app: `Could not resolve ../../oui-app-.../htdoc/...` | Fixed by `APP_HTDOC_DEPS` staging in `oui.mk` — update your `wattkraft-oui` checkout |
| Feed package not found | Re-run `./scripts/feeds update oui && ./scripts/feeds install ...` after pulling the UI repo |
| Host node version error | See [node fallback](#node-on-the-build-host) |

## Related

- [Architecture](architecture.md) — what the build produces and why
- [OUI integration](oui-integration.md) — the feed and packaging pipeline
- [Image artifacts](../reference/images.md)
