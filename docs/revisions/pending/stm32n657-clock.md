## DHF
author: NeurOne Firmware Engineering
text: **{NP-SW-001 from → to}, {NP-SW-CI-001 from → to}, {NP-SIM-FW-001 from → to}: the STM32N657's 600 MHz clock setup is written (REQ-SW02-26); it halts until the board's core supply is chosen.**
## NP-SW-CI-001
author: NeurOne Firmware Engineering
text: **§4.17 added: the 600 MHz clock setup from the crystal, how it was checked and what is not known. §4.16.2: the bootloader sets the core supply. OI-SWCI-41 updated: the configuration step is written and has not run on the part.**
## NP-SW-001
author: NeurOne Firmware Engineering
text: **§5.2.2: REQ-SW02-26 added, the main processor's clocks: the target from any starting clock, no limit exceeded on the way, a failed crystal that stops the heartbeat without relying on software, bounded waits, and no clock change before the core supply is declared and matches.**
## NP-SIM-FW-001
author: NeurOne Firmware Engineering
text: **§30: `np_platform_clock_init` leaves the contract because it is driven (absent 20 → 19). No requirement changed.**
## OPEN OI-FWHUB-58
after: a999b598465d130e 1
before: ae70f25a666be5c7 1
text: - [ ] **`OI-FWHUB-58` (raised 2026-12-22, from the STM32N657 clock setup; `CLAUDE.md` §4.1; `NP-SW-CI-001` §4.17; `REQ-SW02-26`; `OI-FWHUB-55`, `OI-FWHUB-56`, `OI-PWR-14`) — the STM32N657's core supply and clock crystal are not chosen, and the application halts until the supply is.** **(a) Core supply:** the part's own converter (SMPS), which needs a coil on `VLXSMPS` (ST RM0486 Rev 5, p. 358), or an external `VDDCORE` regulator, 0.782 to 0.842 V at VOS low (ST DS14791 Rev 12, p. 141). The converter's switching noise near the EEG front end is one input to the choice; its size is not known. Software sets the choice once per power-on, before any clock change, and a wrong setting could run the converter against an external supply, so it is not guessed. **(b) Crystal:** 16 to 48 MHz (DS14791 p. 162), with it or half of it equal to 19.2, 20 or 24 MHz for USB (RM0486 p. 459). The firmware assumes 48 MHz provisionally (UC-430). **When decided:** set `NP_BOARD_CORE_SUPPLY` (`np_board_supply.h`) and `NP_BOARD_HSE_HZ` (`np_board_clock.h`). Owner: Electrical. Not decided.
