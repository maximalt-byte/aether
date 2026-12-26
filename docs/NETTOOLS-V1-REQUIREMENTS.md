# Network Tools V1 - implementation checklist

Target: external, signed `.aeapp` for Aether on LilyGO T-Display P4 V1. Keep the main firmware as small as possible.

- [ ] **Ping**: actual round-trip latency, timeout and packet loss to a chosen host.
- [ ] **DNS**: query a chosen hostname, show resolved address or explicit error.
- [ ] **LAN discovery**: scan only the user's local subnet, bounded rate and range, cancel button.
- [ ] **Speed test**: measure actual upload and download throughput against an explicit test endpoint; label MB/s vs Mbit/s correctly, cap data use, and show errors. Do not report Ethernet negotiated link rate as internet speed.

## SDK feasibility

Aether SDK 1.7 currently exposes an HTTPS text GET (`os_http.h`), but not ICMP, DNS resolver, raw sockets, LAN discovery or streaming uploads/downloads. Therefore these four functions cannot truthfully be marked complete in the current standalone app. First design and implement a versioned, narrowly scoped network diagnostics SDK API (or another safe firmware-provided diagnostic endpoint), then add app UI and tests. An HTTP GET connectivity check is already in `apps/nettools/src/nettools.c` and is not a speed test.

## Verification

GitHub Actions compiles, signs and verifies the app and emits `nettools-capabilities.txt`. It does not autonomously write feature code. Do not flash experimental firmware automatically or disable partition warnings. Hardware test requires Aether, not M-Core P4.
