# P4 V1 webchat development (experimental)

This branch is **not** a working firmware build. The `components/webchat/web/index.html` file is a mobile UI prototype only; it is not yet embedded or served by ESP32-P4. No radio transmit is enabled by this change.

## Findings from existing source

- `main/app_main.c` installs `net_hosted_install()` and starts `svc_mesh_start()`; it also calls `os_update_boot()` which can synchronize the co-processor firmware. This must be audited/disabled before any attempt to preserve factory C6 firmware.
- `components/svc_net/net_hosted.c` expects Aether-specific `coproc_set_mode`, `coproc_sta_connect`, Ethernet frame callbacks and `coproc_poll` over its link. The LILYGO factory C6 firmware has **not** been proven protocol compatible. Do not assume Wi-Fi/BLE works without C6 reflashing.
- `components/svc_mesh/include/svc_mesh.h` already exposes `svc_mesh_stats()` (including radio name), `svc_mesh_send_text()` and history loading. Future web endpoints should use this service rather than drive SX1262/LR2021 directly.
- Radio must be identified by `svc_mesh_stats().radio` and board detection on actual V1 hardware before TX is allowed; V1 models may differ.

## Proposed server contract (not yet implemented)

- `GET /chat` serves the static page; a one-time QR pairing token is generated on the device and displayed locally.
- `GET /chat/ws?token=...` upgrades to a WebSocket only after pairing authorization.
- Incoming JSON `{ "type":"text", "text":"..." }` is validated for UTF-8, length, and authorization; forwarded to a configured mesh conversation through `svc_mesh_send_text()` on a safe worker.
- Outbound JSON `{ "from":"Device", "text":"..." }` is sent only to paired clients, sourced from mesh history events, without blocking the radio task.
- History remains owned by Aether's existing mesh persistence on microSD. Avoid parallel writes.
- Server must bind only when explicitly enabled and should enforce a single active pairing session, token expiry, request limits and Origin checks. HTTP without TLS must remain local-network only.

## Validation still required

1. Determine actual C6 factory image and SDIO/UART protocol, compare with `coproc` wire protocol. Factory image compatibility is **unknown**.
2. Check installed LoRa module via board detection and read-only diagnostics. Do not transmit before verification.
3. Integrate `esp_http_server` and secure WebSocket handler into ESP-IDF component and boot lifecycle.
4. Run host tests, `idf.py set-target esp32p4`, `idf.py build` for V1 and hardware tests with consent.

No hardware was flashed or tested by this commit.
