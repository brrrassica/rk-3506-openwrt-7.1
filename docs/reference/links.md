---
title: Links & licenses
---

# Links & licenses

## Repositories

| Repo | Role |
|---|---|
| [brrrassica/rk-3506-openwrt-7.1](https://github.com/brrrassica/rk-3506-openwrt-7.1) | This firmware (OpenWrt fork, RK3506 target) — the site you are reading |
| [acabtech/wattkraft-oui](https://github.com/acabtech/wattkraft-oui) | The web UI fork — OUI apps, `wattkraftd`, protocol contracts, product roadmap |
| [brrrassica/linux](https://github.com/brrrassica/linux) | Kernel source snapshot fork (v7.1 tag, hash-pinned) — see [architecture](../advanced/architecture.md#kernel-source-policy) |
| [Awesome-Embedded-Learning-Studio/rk-forge](https://github.com/Awesome-Embedded-Learning-Studio/rk-forge) | Origin of the RK3506 kernel/DTS enablement |

## Upstream projects

| Project | Used for |
|---|---|
| [OpenWrt](https://openwrt.org/) | Base OS and build system — [docs](https://openwrt.org/docs/start) |
| [zhaojh329/oui](https://github.com/zhaojh329/oui) | Upstream OUI web framework (this fork's base) — [docs](https://zhaojh329.github.io/oui/) |
| [Rockchip](https://www.rock-chips.com/) | RK3506 SoC, rkbin boot blobs |
| [Luckfox](https://wiki.luckfox.com/) | Core3506 module hardware |

## In-tree documentation

- [target/linux/rockchip/rk3506/README.md](https://github.com/brrrassica/rk-3506-openwrt-7.1/blob/develop/target/linux/rockchip/rk3506/README.md) —
  the detailed RK3506 port notes (boot-chain analysis, per-peripheral state)
- [target/linux/rockchip/rk3506/oui-integration.md](https://github.com/brrrassica/rk-3506-openwrt-7.1/blob/develop/target/linux/rockchip/rk3506/oui-integration.md) —
  the web UI integration record (mirrored as a docs page:
  [OUI integration](../advanced/oui-integration.md))

## Licenses

- This firmware: **GPL-2.0** (like OpenWrt) — see `LICENSES/` in the repo
- The OUI fork (web UI, wattkraftd): **MIT** — see the repo's `LICENSE`
- Upstream third-party components keep their own licenses; see
  `LICENSES/` and the respective upstream projects.
