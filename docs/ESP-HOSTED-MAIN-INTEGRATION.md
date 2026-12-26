# ESP-Hosted main-firmware integration: safety checkpoint

The SDIO protocol ownership state machine is committed and CI-tested. It is not yet connected to the production `coproc.c` and `svc_scan.c` paths. This is intentional: the existing `svc_scan` task, `svc_net` borrower and C6 firmware updater all share the `rid_link` SDIO slot. A second ESP-Hosted host must never initialize SDIO while any of those is active.

## Required before enabling production driver

1. Integrate the gate with all callers of `coproc_start`, `coproc_stop` and `svc_scan_link_borrow` and wait for link task termination before switching.
2. Ensure `coproc_stop` fully releases SDIO slot 1 and no network worker or OTA updater retains it.
3. Power cycle the C6 only after SDIO release; initialize ESP-Hosted 2.12.3 and confirm RPC handshake and firmware version.
4. If ESP-Hosted handshake fails, deinitialize it, release the bus and show wireless unavailable; do not try `rid_link` commands on an unidentified foreign firmware.
5. Adapt `svc_net` to hosted Wi-Fi and `svc_scan`/BLE services to hosted HCI. The separate probe only checks hosted initialization, not these services.
6. Build the complete P4 firmware, then verify on actual V1 hardware before enabling auto-selection.

Do not flash the standalone probe or call this a finished Wi-Fi/BLE implementation. The existing C6 firmware is never flashed by these workflows.
