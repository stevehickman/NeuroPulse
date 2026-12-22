## DHF
author: NeurOne Firmware Engineering
text: **{NP-SW-001 from → to}, {NP-SW-CI-001 from → to}, {NP-SIM-FW-001 from → to}: the SW-02 application is built for the ST STM32N657; the bootloader is still an i.MX RT1062 image, so the two cannot boot as a pair until it is ported.**
## NP-SW-CI-001
author: NeurOne Firmware Engineering
text: **§4.16 added: `np_application` moves to the ST STM32N657 (the principal, 2026-12-22). Its memory map, what the ported boot loader must do, the 600 MHz clock and the check that it was reached, what fails closed until its driver is written, and what changed in the CI checks and coverage floors.**
## NP-SW-001
author: NeurOne Firmware Engineering
text: **§9.4 SOUP: the STM32N657 device layer, the CMSIS 6 headers and FreeRTOS's `ARM_CM55_NTZ` port are linked into `np_application.elf`; the MCUXpresso, `core_cm7.h` and `ARM_CM7` parts are in no image. §5.2.2: `REQ-SW02-05` cites NP-SW-CI-001 §4.16. No requirement or classification changed.**
## NP-SIM-FW-001
author: NeurOne Firmware Engineering
text: **§30: the contract gains `np_fr_hal_warm_reset_flags`, `absent` in the twin (19 → 20), because the host build of the factory reset has its own word (NP-SW-CI-001 §4.16.4). No requirement changed.**
