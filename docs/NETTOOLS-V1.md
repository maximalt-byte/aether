# Aether Ethernet Tools v1

Decision: build into the firmware, not a .aeapp, because the existing native `app_net` and `svc_netscan` already provide LAN discovery, ping, route, mDNS/SSDP and bounded port diagnostics. The external app SDK does not expose equivalent native networking APIs.

First implementation: `nettools_v1` reads actual Ethernet status from `svc_net_eth_status`, preserving IP, gateway, netmask, DNS, negotiated Ethernet link Mbps and duplex. A link rate is NOT an internet speed test.

**Status: backend foundation only.** The component has not yet been connected to the existing `app_net` UI or guaranteed linked into the final firmware. The workflow builds the firmware and tests a standalone status formatter, but it does not demonstrate a functioning speed test or new visible app.

Next work: connect this backend to a native dashboard tab in `app_net`, add controlled throughput tests against a user-selected test endpoint, show results in Mbps with transferred bytes and duration, and provide a clear error when no endpoint is configured. Do not mislabel Ethernet tests as Wi-Fi radio measurements. Wi-Fi SSID/RSSI scanning still requires C6 or router-provided data.
