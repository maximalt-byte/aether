# Aether Chat pairing

Aether Chat is a built-in LVGL app (`webchat`) on the P4. Its Pair phone
control explicitly starts the existing `components/webchat` HTTP server and
pushes Aether's QR-code view with the pairing URL. The server is not started
just because the P4 has a network connection.

The URL is served by the P4 at `http://<P4-IP>/chat?token=...` on port 80. The
phone and P4 must be on the same local network. The random token expires after
five minutes. The app reports the number of connected WebSocket clients and
shows recent channel 0 messages from the active mesh profile. Leaving the app
stops its pairing session; opening a new QR replaces any previous session.

The connection uses unencrypted HTTP and WebSocket on the local network. Do
not expose port 80 to the public internet or use pairing on an untrusted
network. The native app uses the existing mesh service and webchat bridge; it
does not access LoRa hardware directly.

The P4 application changes do not modify the ESP32-C6 firmware. Compatibility
with a factory C6 image remains unverified.
