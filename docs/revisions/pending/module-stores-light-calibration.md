## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HEXTILE-001 from → to}, {NP-FW-NVRAM-001 from → to}, {NP-FW-PBM1064-001 from → to}, {NP-HW-HUB-001 from → to}, {NP-MOD-ID-001 from → to}: notes that each module is to store its own light calibration, with the hub record as a cache, and that a missing or bad record fails closed. Decided, not built: no layout, limit, requirement or code behaviour changes, and `OI-HUB-C06` stays open.**
## NP-FW-HEXTILE-001
author: NeurOne Firmware Engineering
text: **§5.2: a note that the register map needs a light-calibration block and has no reserved run long enough for it. No register is assigned.**
## NP-FW-NVRAM-001
author: NeurOne Firmware Engineering
text: **§8.1 and §10.2: the calibration values are to be read from the module at start-up, and the copy in the inventory blob becomes a cache. Decided, not built; their data class (SHDR) does not change.**
## NP-FW-PBM1064-001
author: NeurOne Firmware Engineering
text: **Supersession banner, §6.2, §6.6 and the `OI-HUB-C06` row: the factory is to write the nine values into the module, protected by a check code, and the hub record becomes a cache. The fail-closed rule is kept and `OI-HUB-C06` stays open. Decided, not built.**
## NP-HW-HUB-001
author: NeurOne Systems Engineering
text: **§9.5 and the `OI-HUB-C06` row in §11: the module store is chosen, and three statements that argued for the hub-side cache are marked as history. The item stays open. Decided, not built.**
## NP-MOD-ID-001
author: NeurOne Systems Engineering
text: **§5.2: a note that the module's light calibration does not fit the odometer's memory layout as it stands, with the arithmetic. The layout does not change.**
