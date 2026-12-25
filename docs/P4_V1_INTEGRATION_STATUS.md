# Aether Chat integration

Aether Chat is registered as the built-in `webchat` app and appears in the
launcher. Its LVGL screen shows the P4 network address, connected WebSocket
phone count, and recent incoming and outgoing channel 0 messages from the
active mesh profile. Pair phone opens the shared QR-code view.

The app starts the existing webchat pairing runtime only after an explicit
user action. The existing HTTP server handles the browser page and message
send path; `webchat_lifecycle` monitors network changes and fans mesh history
out through the existing bridge. The app stops its pairing session when it is
closed. No second HTTP server or direct radio driver was added.

The web endpoint queues text through `svc_mesh_send_text()` only when the
active mesh radio is configured and supported. A queued message is not
confirmation of transmission or delivery. Audit records, when the card is
mounted, remain separate from Meshtastic message history.

The implementation changes only the P4 firmware and simulator. It does not
change the ESP32-C6 firmware or partition table. Firmware build and hardware
validation are still required.
