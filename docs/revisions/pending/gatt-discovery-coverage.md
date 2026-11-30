## DHF
author: NeurOne Software Engineering
text: **{NP-SW-001 from → to}: new `REQ-SW03-43`: the shared BLE manager names every characteristic it reads, writes or subscribes to in its one discovery request, so iOS (CoreBluetooth) and the web central, which resolve only what is named, are not left without pause, resume, panic, stealth and nine other characteristics that Android and the desktop reach.**
## NP-SW-001
author: NeurOne Software Engineering
text: **§5.3.1: new `REQ-SW03-43`: the BLE manager names every characteristic it reads, writes or subscribes to in its discovery request, written once (`NeurOneGattManager.DISCOVERY_IDS`). Eleven were missing (`SESSION_PAUSE`, `STEALTH`, `PAUSE_LIMIT`, `HARDWARE_VERSION`, `DEVICE_TIER`, `UPLOAD_CHECK`, `SESSION_PROGRESS`, `SESSION_HOLD`, `PPX_CONFIG`, `PPX_SENSITIVITY`, `CARDIAC_SENSITIVITY`), so on iOS and the web those reads, writes and subscriptions did nothing. Tested by `GattDiscoveryCoverageTest`.**
