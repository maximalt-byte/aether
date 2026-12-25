# Experimental P4 HTTP pairing

`components/webchat` now contains an opt-in ESP-IDF HTTP server. It is not yet called by `app_main`: there is no verified on-device pairing UI, no QR renderer wired to it and no known working factory C6 network transport. To enable it, a trusted UI action must call `webchat_start(url, sizeof(url), current_ipv4)` after IP assignment and render `url` as a QR code on the P4. The generated URL is a QR **payload**, not a rendered QR image. `webchat_stop()` should run on disconnect or when pairing is cancelled.

The token is random, expires after five minutes, and is checked on `/chat` and the WebSocket upgrade. WebSocket currently echoes test messages; it does not send LoRa messages or write history. Never expose port 80 to the public internet: tokens and traffic are unencrypted. This prototype requires a security review before shipping.

The pre-existing Aether C6 transport is not demonstrated compatible with LILYGO factory firmware; do not flash or auto-update the co-processor as part of testing. Build and hardware verification are outstanding.
