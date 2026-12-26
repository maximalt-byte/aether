# Factory C6 integration status

An isolated `factory_c6_hosted` ESP-IDF component now provides guarded ESP-Hosted 2.12.3 lifecycle functions. It refuses to start without explicit confirmation of exclusive SDIO ownership, tears down the hosted stack after a failed handshake, and never writes to C6 flash.

**Not yet connected to production Aether.** The production `coproc.c`/`svc_scan.c` and `svc_net` paths still use rid_link. This component does not itself grant exclusive ownership: the caller must first quiesce the scan worker, network worker, updater, deinitialize the rid_link SDIO slot, then power-cycle C6. No production caller does that yet. Do not flash firmware expecting Wi-Fi/BLE with factory C6.

Next: wire a single global ownership coordinator into all rid_link start/stop/borrow paths, confirm factory firmware via hosted RPC, then route hosted Wi-Fi and BLE HCI into Aether services. Run a full build and hardware test before enabling by default.
