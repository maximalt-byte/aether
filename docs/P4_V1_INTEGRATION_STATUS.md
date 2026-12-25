# Webchat integration checkpoint

The WebSocket text handler now queues text to Aether's existing `svc_mesh_send_text()` on channel 0 only after `webchat_mesh_ready()` verifies the runtime driver name and configured state. A successful queue operation appends an audit record to `/sdcard/Aether/webchat.log`. This means **queued**, not transmitted or acknowledged. No raw SX1262/LR2021 registers are touched by the web server.

Outstanding: expose the opt-in `webchat_pair_begin()` action in a screen, call `os_codeview_show(url, ...)` from the LVGL/UI thread, monitor network disconnects, and bridge radio RX/history updates back to WebSocket clients using synchronized mesh snapshots. Existing Meshtastic history remains in `/sdcard/Meshtastic/messages.txt`. Factory ESP32-C6 compatibility is unverified. No firmware build or hardware test has been performed. Do not flash this branch as production firmware.
