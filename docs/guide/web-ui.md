---
title: Web UI
---

# Web UI guide

The firmware serves the [OUI](https://github.com/zhaojh329/oui)-based
Wattkraft web UI — a Vue3 + Element Plus single-page app backed by a
JSON-RPC daemon. Log in at `http://<device-ip>/` (see
[first boot](../getting-started/first-boot.md#log-in)).

## Wattkraft pages

| Page | What it does |
|---|---|
| **Overview** | Live measurements and outlet controls on one screen |
| **Outlet control** | Switch outlets on/off, power-cycle them |
| **Monitoring** | Live electrical measurements and operating limits |
| **Schedules** | Automatic outlet switching (persisted on the device) |
| **Network** | Connection and addressing |
| **System settings** | Device and session settings |

!!! warning "Mock data today"
    The Wattkraft pages currently render **demo data**: the `pdu.*` RPC
    bridge to the hardware daemon is not wired end-to-end yet. Page
    structure, navigation and settings are real; measurements and relay
    actions are not. See [wattkraftd — current state](../advanced/wattkraftd.md#current-state).

## Built-in OUI apps

Besides the Wattkraft pages, the image includes the standard OUI apps:

| App | Purpose |
|---|---|
| **System** | General system information |
| **Upgrade** | Flash a new firmware image from the browser |
| **Backup** | Save and restore the configuration |
| **User** | Account management — change your password here |
| **ACL** | Fine-grained permissions per role |

### Accounts and roles

OUI supports multiple users with role-based permissions:

- The factory account is `admin` / `123456` — **change the password on
  first use** (User page).
- Roles (`admin`, `operator`, `viewer` — the full role matrix is defined in
  the [public API contract](https://github.com/acabtech/wattkraft-oui/blob/develop/docs/protocols/public-api.md))
  decide which RPC functions each account may call; the ACL app edits them.

## Language

The UI ships with English, Simplified Chinese and Traditional Chinese
locales; the language can be switched in the UI session settings.

## Under the hood (preview)

- The UI is served by `lighttpd`; API calls go over a Unix socket to
  `oui-rpc-core`, which proxies `ubus`/`uci` and talks to `wattkraftd`.
- Each page is packaged as its own IPK, so the UI can be extended with new
  apps.

Details: [OUI web UI integration](../advanced/oui-integration.md).

## Related

- [First boot](../getting-started/first-boot.md) — login credentials
- [OpenWrt basics](openwrt-basics.md) — the CLI underneath
- [Troubleshooting](troubleshooting.md#web-ui-unreachable)
