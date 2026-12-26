# Network Tools external app v0.1

Uses Aether SDK API 1.7 HTTPS text fetch (`os_http.h`) to check connectivity through whichever network route the firmware already provides. No direct Ethernet status, ping, DNS resolver, LAN scan, Wi-Fi radio scan, or bandwidth measurement is exposed through the external app API. The app does not claim to measure Wi-Fi speed.

The workflow builds the matching SDK and attempts to sign the `.aeapp` with the fork's configured AETHERCHAT_SIGNING_KEY, then verifies it against the public key already trusted by the fork. A successful CI run is required before installing; it has not yet been verified on hardware. The workflow's full firmware build may fail independently due to the existing partition-space warning. Do not flash new firmware just for this app.
