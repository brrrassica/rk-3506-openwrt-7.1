---
title: wattkraftd daemon
---

# wattkraftd — the hardware daemon

`wattkraftd` is the single source of truth for PDU hardware state: metering,
relay control, schedules and the audit log. It is deliberately not a plugin
inside `oui-rpc-core` — it must survive UI/RPC restarts, and later network
protocols (SNMP, Modbus) will be fronted in parallel with OUI.

Source:
[acabtech/wattkraft-oui → `services/wattkraftd`](https://github.com/acabtech/wattkraft-oui/tree/develop/services/wattkraftd)
(C, procd, packaged via the `oui` feed).

## Runtime design

```
oui-rpc-core ── /var/run/wattkraftd.sock (RPC)
                    │
                wattkraftd (procd)
                    │  /dev/ttyACM0, 115200 8N1
                RP2040 controller   ← BL0942 metering + relays
```

- procd service, `START=98` (after the RPC stack), `respawn 3600 5 5`;
  relays hold until late in shutdown (`STOP=10`).
- Cached snapshot cadence ~1 Hz (`poll_period_ms`), watchdog pings every
  5 s, failsafe interval 60 s (device freezes actuation if the host goes
  silent — see the link protocol below).
- Fixed-point units everywhere (mV/mA/mW/Wh) — no floats across the wire
  or the API.

## Configuration

`/etc/config/wattkraftd` (UCI) ships with the 8-outlet SKU defaults:

```sh
config global
    option socket_path  '/var/run/wattkraftd.sock'
    option audit_path   '/etc/wattkraftd/audit.jsonl'
    option store_path   '/etc/wattkraftd/history.db'

config link 'main'
    option device       '/dev/ttyACM0'
    option baud         '115200'
    option outlet_count '8'
    option budget_ma    '0'          # 0 = disabled

config outlet '1'                    # one section per outlet
    option rating_ma    '5000'
    option fail_safe    'restore-last'
    option name         'outlet-1'
```

Schema details: the frozen contracts
[`docs/protocols/rp2040-wattkraftd.md`](https://github.com/acabtech/wattkraft-oui/blob/develop/docs/protocols/rp2040-wattkraftd.md)
(on-device link) and
[`docs/protocols/public-api.md`](https://github.com/acabtech/wattkraft-oui/blob/develop/docs/protocols/public-api.md)
(network API), plus the machine-readable
[`public-api.openrpc.json`](https://github.com/acabtech/wattkraft-oui/blob/develop/docs/protocols/public-api.openrpc.json).

## Public API (planned network surface)

`wattkraftd` will expose one JSON-RPC 2.0 surface to both the web UI and a
future mobile app:

- `POST /api/v1/rpc` (bearer tokens), `GET /api/v1/rpc/ws` (push), `GET /api/v1/health`
- Roles: viewer / operator / admin — same credentials as the OUI login
- Every actuation audited with actor identity; reads rate-limited, not audited
- Idempotent power operations (safe retries from mobile)

Status: the contract is **draft** (M1/M3 review); bearer tokens and the
mobile app are milestones M4/M5 — see [status & roadmap](status.md).

## Current state

| Piece | State |
|---|---|
| Link protocol | Frozen (`rp2040-wattkraftd.md`) |
| Host daemon (`wattkraftd`) | Link FSM + codec tested end-to-end against a faithful mock RP2040 |
| RPC bridge (`pdu.lua` → daemon) | **Not wired yet** (M2/M3) |
| RP2040 firmware | **Not written yet** (M4 — bench bring-up runbook exists) |
| Web UI data | **Mock** (`USE_MOCK = true` in the app's services facade) |

So today: the daemon builds, installs, and runs under procd; the UI ships
with demo data. Live numbers and real relay actions arrive with the M4/M3
hardware work — track it in the
[milestone plan](https://github.com/acabtech/wattkraft-oui/blob/develop/plans/milestones.md).

For bench bring-up tooling (`wkterm.py`, `cdc_sniff.py`) and the runbook,
see
[`docs/firmware/rp2040-bringup.md`](https://github.com/acabtech/wattkraft-oui/blob/develop/docs/firmware/rp2040-bringup.md)
in the UI fork.

## Related

- [OUI integration](oui-integration.md) — how the daemon reaches the UI
- [OpenWrt basics](../guide/openwrt-basics.md) — procd/uci administration
- [Troubleshooting](../guide/troubleshooting.md#wattkraftd-metering-hardware)
