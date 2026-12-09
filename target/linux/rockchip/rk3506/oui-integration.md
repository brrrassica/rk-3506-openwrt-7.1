# OUI integration scaffold — serving the Wattkraft PDU web UI

Status: scaffold in place (2026-12-09) · UI repo: `~/projects/wattkraft-oui`
(fork of zhaojh329/oui, branch `develop`) · Target: `rockchip/rk3506`,
device `core3506_sd` (LuckFox Core3506, microSD boot).

## 1. What the firmware had vs. what OUI needs

The tree previously built a **headless** image: no web server at all
(`uhttpd`, `rpcd`, LuCI all unselected). OUI does not use uhttpd/rpcd/LuCI;
its runtime is:

```
Browser ── HTTP(:80) ── lighttpd (+mod-magnet router, +mod-scgi)
                             │  /oui- → unix socket /var/run/oui.sock
                             ▼
                     oui-rpc-core (Lua-eco 5.4 JSON-RPC daemon)
                             │  ubus/uci passthrough + custom modules
                             ▼
        wattkraftd (procd, :98) ── /var/run/wattkraftd RPC socket
                             │
                        RP2040 over USB CDC-ACM (metering + relays)
```

Static SPA (`/www`, served as `oui.html`) is built at image-build time by
`npm install && vite build` inside the feed packages (`node.mk`).

## 2. Dependency map (all verified present in `packages` feed @ openwrt-24.10)

| OUI package | Depends on | Feed source |
|---|---|---|
| `oui-rpc-core` | `lua-cjson-lua5.4`, `lua-eco-{uci,md5,ubus,log,socket}`, `lighttpd`, `lighttpd-mod-scgi`, `lighttpd-mod-magnet` | packages (lang/lua-eco, lang/lua-cjson, net/lighttpd) |
| `oui-ui-core` | `oui-rpc-core`; build: `node/host` **unless** `CONFIG_OUI_USE_HOST_NODE=y` | packages (lang/node, host build — heavy) |
| `wattkraftd` | `libuci`, `libsqlite3` | in-tree libuci; packages (libs/sqlite3) |
| `oui-app-wattkraft` | `+oui-ui-core` (via `oui.mk`) | wattkraft feed |

Kernel: the RP2040 link needs `CONFIG_USB_ACM` (was disabled in the generic
7.1 config) → added `CONFIG_USB_ACM=m` in
`target/linux/rockchip/rk3506/config-7.1` and `kmod-usb-acm` to
`DEVICE_PACKAGES`.

Node on the build host: `CONFIG_OUI_USE_HOST_NODE=y` (host node must be
≥ 20.9; this machine has 26.14 via mise). This skips the ~30–60 min
`node/host` feed build. Without host node, unset the option and the build
system compiles `node/host` instead.

## 3. Scaffold changes in this repo

1. **`feeds.conf.default`** — appended `src-link oui ../wattkraft-oui`
   (feed name `oui`, matching the convention documented in
   `services/wattkraftd/Makefile`; the checkout sits beside this repo).
   `src-link` symlinks the tree into `feeds/oui`; update is a no-op
   (no network), so image builds always pick up the local UI repo state.
2. **`target/linux/rockchip/image/rk3506.mk`** — `core3506_sd`
   `DEVICE_PACKAGES` now includes the OUI stack so the product image serves
   the UI out of the box:
   - `kmod-usb-acm` (RP2040 link),
   - `wattkraftd oui-rpc-core oui-ui-core`,
   - shell apps: `login layout home system backup upgrade user acl`
     (ROADMAP §2 keep-list; `demo`, `stations`, `dhcp-lease` deliberately
     excluded — no WiFi/AP roster on the PDU).
3. **`target/linux/rockchip/rk3506/config-7.1`** — `CONFIG_USB_ACM=m`.
4. **Local `.config`** (untracked): the four feed packages selected
   (`oui-rpc-core`, `oui-ui-core`, `wattkraftd`, `oui-app-wattkraft` + shell
   apps), `CONFIG_OUI_USE_HOST_NODE=y`, `CONFIG_PACKAGE_kmod-usb-acm=y`;
   lighttpd/lua-eco/lua-cjson/libsqlite3 resolve automatically via
   `DEPENDS` at `make defconfig`.

**LuCI is deliberately NOT enabled** (ROADMAP §4: "No LuCI dependency at all
— OUI replaces it; keep the image minimal"). The `luci` feed stays pinned in
`feeds.conf.default` in case it is ever wanted, but nothing selects it.

## 4. Commands (first build after clone)

```sh
./scripts/feeds update packages          # network; one-time
./scripts/feeds update oui               # local symlink, instant
./scripts/feeds install oui-rpc-core oui-ui-core wattkraftd oui-app-wattkraft \
    oui-app-login oui-app-layout oui-app-home oui-app-system \
    oui-app-backup oui-app-upgrade oui-app-user oui-app-acl
make defconfig                           # resolves DEPENDS into .config
make -j4                                 # full image (target: core3506_sd)
```

Validate the daemon alone (no kernel rebuild needed):

```sh
make package/feeds/oui/wattkraftd/compile -j4
make package/feeds/oui/oui-rpc-core/compile -j4
```

## 5. Deliberate non-goals / follow-ups

- **HTTPS/TLS**: lighttpd has TLS support in the feed (mod-openssl); enable
  in the M4/M6 hardening pass along with cert management.
- **Static PDU addressing** (e.g. default 192.168.4.1 on eth0, DHCP server
  on LAN): belongs in `base-files` uci-defaults once the product network
  policy is fixed; current board.d ships the single-LAN DHCP-client default.
- **Feed branch pinning**: `src-link` tracks the working tree of
  wattkraft-oui (develop). For reproducible release builds, switch the feed
  to a `src-git` URL with a pinned commit (ROADMAP M6 "golden image").
- **Upstream OUI sync**: the fork is behind `zhaojh329/oui`
  (`oui-rpc-core: adapt latest lua-eco`); pull into a `vendor/` branch if
  lua-eco feed versions drift (ROADMAP §3.1).
