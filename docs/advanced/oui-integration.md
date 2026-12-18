---
title: OUI web UI integration
---

# OUI web UI integration

How the OUI-based web UI (the `wattkraft-oui` repo) is wired into the
OpenWrt build and what runs on the device. The canonical in-tree version of
this page is
[target/linux/rockchip/rk3506/oui-integration.md](https://github.com/brrrassica/rk-3506-openwrt-7.1/blob/develop/target/linux/rockchip/rk3506/oui-integration.md).

## Runtime topology

The image ships no LuCI, no uhttpd, no rpcd — OUI replaces all three:

```
Browser ── HTTP(:80) ── lighttpd (+mod-magnet router, +mod-scgi)
                             │  /oui- → unix socket /var/run/oui.sock
                             ▼
                     oui-rpc-core (Lua-eco 5.4 JSON-RPC daemon)
                             │  ubus/uci passthrough + custom modules
                             ▼
     wattkraftd (procd, START=98) ── /var/run/wattkraftd.sock
                             │
                        RP2040 over USB CDC-ACM (metering + relays)
```

The UI itself is a static SPA served from `/www` — each app (`login`,
`layout`, `home`, `system`, `wattkraft`, …) is built with vite at image
build time and packaged as its own IPK.

## Feed mechanics

`feeds.conf.default` ends with:

```
src-git packages https://github.com/openwrt/packages.git;openwrt-24.10
src-link oui ../../wattkraft-oui
```

- `src-link` symlinks the sibling checkout into `feeds/oui`; `feeds update`
  on it is a no-op, so image builds always pick up the current state of the
  UI repo.
- Any directory in the feed with a package-style `Makefile` (`SECTION:=oui`)
  appears as `package/feeds/oui/<name>` — this is how `wattkraftd` (a C
  daemon under `services/`) rides the same feed as the Vue apps.
- The luci feed is still pinned in the file but **nothing selects it** —
  the image deliberately has no LuCI dependency.

See [building](building.md#build) for the `feeds update`/`install` commands.

## Package dependency map

| OUI package | Depends on | Built from |
|---|---|---|
| `oui-rpc-core` | `lua-cjson-lua5.4`, `lua-eco-{uci,md5,ubus,log,socket}`, `lighttpd`, `lighttpd-mod-scgi`, `lighttpd-mod-magnet` | packages feed |
| `oui-ui-core` | `oui-rpc-core`; build-time `node` (host or feed) | OUI fork |
| `wattkraftd` | `libuci`, `libsqlite3` | OUI fork (`services/`) |
| `oui-app-*` | `oui-ui-core` (via `oui.mk`) | OUI fork |

Kernel side: the RP2040 link needs `CONFIG_USB_ACM` — set to `=m` in
`target/linux/rockchip/rk3506/config-7.1` and packaged as `kmod-usb-acm`.

## Web app packaging (`oui.mk`)

All OUI applications share one packaging recipe, `oui.mk` in the UI fork:

1. `Build/Prepare` copies the app's `htdoc/` into the package build dir and
   writes `VITE_APP_NAME` (per-app branding at build time).
2. **Cross-app imports**: an app may declare sibling applications in
   `APP_HTDOC_DEPS`; their `htdoc` trees (minus `node_modules`/`dist`) are
   staged next to the build dir so relative imports resolve. Example:
   `oui-app-layout` imports composables from `oui-app-wattkraft`:

   ```make
   APP_HTDOC_DEPS:=oui-app-wattkraft
   ```
3. `Build/Compile` runs `npm install && npm run build` inside `htdoc/`.
4. `Package//install` puts `dist/*` into `/www/views` and the app's
   `menu.json` + RPC ACLs into `/usr/share/oui/`.

## Known build pitfalls

| Symptom | Cause / fix |
|---|---|
| `Could not resolve ../../oui-app-x/htdoc/...` | App missing from `APP_HTDOC_DEPS` (see above) |
| kmod packaging error for a built-in module | Empty `modules.builtin` — fixed by the `.modinfo` KEEP patch, see [architecture](architecture.md#patch-stacks) |
| Host node too old / not found | Unset `CONFIG_OUI_USE_HOST_NODE` and let the build compile `node/host`, see [building](building.md#node-on-the-build-host) |

## Deliberate non-goals (deferred work)

- **HTTPS/TLS** — lighttpd's TLS modules are present in the feed; enabling
  + cert management is the M4/M6 hardening pass.
- **Product network policy** — a fixed static address / DHCP server default
  instead of today's DHCP-client-on-eth0.
- **Reproducible feed pinning** — `src-link` tracks the working tree; the
  M6 "golden image" pass switches to a pinned `src-git` URL.
- **Upstream OUI sync** — the fork trails `zhaojh329/oui`; sync via a
  `vendor/` branch if feed versions drift.

See [status & roadmap](status.md) for the milestone context.

## Related

- [Web UI guide](../guide/web-ui.md) — the user's view of all this
- [wattkraftd](wattkraftd.md) — the daemon at the end of the RPC chain
- [Building from source](building.md)
