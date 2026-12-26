# Factory C6 ESP-Hosted probe (experimental)

This is a **separate ESP32-P4 firmware project**, not a replacement for Aether. It links Espressif ESP-Hosted 2.12.3 and Wi-Fi Remote 1.6.x to test the host-side API and transport handshake. The existing Aether rid_link firmware and C6 flash are untouched by CI.

**Not ready for flashing**: board-specific SDIO slot 1 pin mapping (CLK18 CMD19 D0 14 D1 15 D2 16 D3 17), C6 power/reset control, and conflict-free SDIO ownership must be validated. The probe has no Wi-Fi/BLE application integration. A green build proves only compilation.

The firmware currently installed on the physical C6 is unknown until queried. LilyGO publishes a network-adapter 2.12.3 image, but that does not prove which image is installed on this device.

Build from this directory with `idf.py set-target esp32p4` and `idf.py build` or run the `Factory C6 ESP-Hosted probe` GitHub workflow. Do not flash the probe until board initialization and recovery are validated.
