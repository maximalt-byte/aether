# Staged integration gates

The workflow runs **detect -> Wi-Fi -> BLE** in dependency order using GitHub Actions `needs`. These are source prerequisite checks and isolated ESP-Hosted build checks, **not hardware tests**. A green run does not mean the production firmware can use factory-C6 Wi-Fi/BLE.

Outstanding production requirements:
- Detection: wire an exclusive SDIO coordinator into `coproc_start/stop`, `svc_scan` and `svc_net`; confirm the C6 protocol through an actual RPC handshake before selecting hosted.
- Wi-Fi: implement hosted STA scanning, join, DHCP, reconnect and events through `svc_net` and `app_wifi`.
- BLE: configure hosted HCI, NimBLE/GATT, discovery and connection handling through `svc_scan` and `app_ble`.
- Never flash the C6 or enable automatic protocol switching until hardware tested.
