# Network Tools: real DNS and ICMP integration

Status: implementation specification, NOT a completed feature. Do not report the AEAPP as having real DNS/ICMP until all gates pass.

## Existing backend

`svc_netscan_start(NETSCAN_PING, target)` and `svc_netscan_snapshot(NETSCAN_PING, &snapshot)` already provide DNS resolution and ICMP ping in the built-in network app. `snapshot.resolved` contains the IPv4 address, `ping_ms[]` contains individual round trips (-1 for timeout), and `sent`/`received` allow packet-loss calculation.

## Required implementation

1. Introduce a small external SDK API, rather than exposing `netscan_snapshot_t` (which contains large host and service arrays). Proposed ABI: `os_netdiag_start(const char *host)`, `os_netdiag_result(os_netdiag_result_t *out)`, `os_netdiag_stop(void)`. The result must be versioned/size-checked, contain state, error, resolved IPv4, sent/received, and bounded RTT values.
2. Validate input (nonempty hostname or IPv4, bounded length), require the app's `internet` capability, and prevent an external app from taking over an unrelated built-in ping session. Cancel app-owned work on unload and avoid a blocking DNS lookup on the LVGL thread.
3. Wrap `svc_netscan` with explicit ownership and lifecycle handling. Do not put a full `netscan_snapshot_t` on the small UI stack; allocate appropriately and release it. Avoid use-after-free if a worker is still running.
4. Export symbols via `sdk/api_symbols.csv`, ship the public header in SDK generation, and bump SDK minor version. Keep old API symbols backward compatible.
5. Update `apps/nettools/src/nettools.c` with host entry, separate DNS result and ICMP ping result, busy/timeout/error states, and clear distinction from HTTPS total timing.
6. Update `apps/nettools/manifest.json` API and capability declaration. Build firmware plus SDK, then the app, sign and verify AEAPP in `.github/workflows/nettools-aeapp.yml`.
7. CI must fail if the new SDK exports are missing or the app fails to link; add tests for invalid targets, DNS failure, timeout, partial loss, cancellation and app teardown. Verify firmware partition headroom before flashing.

## Compatibility

Firmware v34 uses SDK API 1.7 and cannot run a newly built app that requires new SDK symbols. Installing a signed AEAPP alone cannot add missing firmware APIs. The user must not flash an unverified new firmware merely to enable this feature.

## Out of scope

LAN scanning and internet upload/download speed testing are separate features; neither is implemented by the DNS/ICMP bridge.
