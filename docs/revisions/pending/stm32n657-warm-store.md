## DHF
author: NeurOne Firmware Engineering
text: **{NP-SW-CI-001 from → to}, {NP-SW-001 from → to}, {NP-SIM-FW-001 from → to}: on the ST STM32N657 the OTA trial, the running bank and the factory-reset flag are kept in backup registers, and a cleared register is treated as a power loss.**
## NP-SW-CI-001
author: NeurOne Firmware Engineering
text: **§4.19 added: the store for the two flags that survive a warm reset, why the backup registers, how it is opened, what a cleared store means, and the bench checks. §4.16.4 and §4.18.4: the store is built.**
## NP-SW-001
author: NeurOne Firmware Engineering
text: **§5.2.2: REQ-SW02-28 added, the warm-reset store: used only once a write is proven, kept through a system reset, and never read as "bank A" or "no reset running" after it was cleared. REQ-SW02-24 (d) names the store instead of the i.MX RT1062's register.**
## NP-SIM-FW-001
author: NeurOne Firmware Engineering
text: **§30: `np_fr_hal_warm_reset_flags` leaves the contract, because the target drives it (absent 19 → 18; NP-SW-CI-001 §4.19). No requirement changed.**
