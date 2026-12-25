# Webchat microSD log (development only)

`webchat_history_append` and `webchat_history_read` provide a bounded local text log under `/sdcard/Aether/webchat.log`. Calls are serialized with a FreeRTOS mutex; each entry is one line, and the log rotates after 64 KiB. No write is attempted unless `/sdcard` is present. The API refuses control characters to avoid line injection.

This is **not** wired into WebSocket handlers or LoRa receive callbacks yet. It does not replace the existing Meshtastic store at `/sdcard/Meshtastic/messages.txt`, which already records message states and history. Never write to that store directly from the HTTP server. A proper integration must use the mesh service's ownership and synchronization model.

Unverified: ESP-IDF compile, hardware, factory C6 compatibility, QR rendering, bidirectional LoRa messaging. No flashing was performed.
