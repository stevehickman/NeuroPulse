## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HEXTILE-001 from → to}, {NP-FW-NVRAM-001 from → to}, {NP-FW-PBM1064-001 from → to}, {NP-HW-HUB-001 from → to}, {NP-MOD-ID-001 from → to}, {NP-FW-HUB-001 from → to}: each module is to store its own light calibration, with the hub record as a cache, and a module whose record is missing or bad is to be refused and not lit (`REQ-FWHUB-147`, new). Decided, not built: no layout, limit or code behaviour changes, and `OI-HUB-C06` stays open.**
## NP-FW-HEXTILE-001
author: NeurOne Firmware Engineering
text: **§5.2: a note that the register map needs a light-calibration block and has no reserved run long enough for it. No register is assigned.**
## NP-FW-NVRAM-001
author: NeurOne Firmware Engineering
text: **§8.1 and §10.2: the calibration values are to be read from the module at start-up, and the copy in the inventory blob becomes a cache. Decided, not built; their data class (SHDR) does not change.**
## NP-FW-PBM1064-001
author: NeurOne Firmware Engineering
text: **Supersession banner, §6.2, §6.6 and the `OI-HUB-C06` row: the factory is to write the nine values into the module, protected by a check code, and the hub record becomes a cache. A module whose record is missing or bad is not to light, which ends the use of firmware defaults in a real session (the principal, 2026-12-31). `OI-HUB-C06` stays open. Decided, not built.**
## NP-HW-HUB-001
author: NeurOne Systems Engineering
text: **§9.5 and the `OI-HUB-C06` row in §11: the module store is chosen, and three statements that argued for the hub-side cache are marked as history. The item stays open. Decided, not built.**
## NP-MOD-ID-001
author: NeurOne Systems Engineering
text: **§5.2: a note that the module's light calibration does not fit the odometer's memory layout as it stands, with the arithmetic. The layout does not change.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **`REQ-FWHUB-147`, new: a protocol that lights a module whose light calibration is missing or damaged is refused before it starts. Decided, not built; Safety has not reviewed it.**
## LOG
text: **2026-12-31 — A MODULE WITH MISSING OR DAMAGED LIGHT CALIBRATION DOES NOT LIGHT (the principal, in chat, 2026-12-31, "Refuse to light"; `NP-FW-HUB-001` `REQ-FWHUB-147`, `NP-FW-PBM1064-001` §6.2).** Its light output would be a guess. A protocol that needs the module is refused before it starts, and the refusal names the socket. This replaces running on the firmware defaults with `NP_CAL_DEFAULT`, which is what the code still does. Not built: it waits for modules that store a record (`OI-HUB-C06`), and Safety has not reviewed it.
