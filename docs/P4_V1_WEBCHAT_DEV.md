# P4 V1 Aether Chat

Aether Chat is a native launcher app backed by the P4's existing webchat
component. The app provides network and paired-phone status, recent channel 0
mesh messages, and an explicit control to display the pairing QR. The QR uses
the shared OS code view. The app does not create a second server or drive radio
hardware directly.

The browser UI is served by the P4 over HTTP on the local network. Its pairing
token expires after five minutes, and leaving the native app stops the pairing
session. The endpoint is unencrypted and must not be exposed outside a trusted
local network.

The P4 application build does not modify the ESP32-C6 firmware or the
partition table. Factory C6 transport compatibility and on-device behavior
remain hardware-validation items.
