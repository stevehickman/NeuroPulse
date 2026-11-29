## DHF
author: NeurOne Firmware Engineering
text: **{NP-SIM-FW-001 from → to}, {NP-HW-HUB-001 from → to}: OI-SIMFW-24, the safety MCU's NTC table checked independently and regenerated from its stated circuit (it fired the 62 °C cutoff at a true 66.9 °C; it now fires above 61.0 °C, earlier at every count, no limit changed), pending the safety MCU owner's review and the bench; OI-HUB-C24 raised, the hub NTC supercapacitor ageing estimate logged in SHDR is specified and not built.**
## NP-SIM-FW-001
author: NeurOne Firmware Engineering
text: **§13 OI-SIMFW-24 and §22: the thermal table checked independently against the circuit its header states and regenerated from it, with its derivation beside it and a host test that recomputes it; the circuit as built still waits on the bench, so the item stays open.**
## NP-HW-HUB-001
author: NeurOne Hardware Engineering
text: **§11: OI-HUB-C24 raised. The hub NTC is read only by the safety MCU as a cutoff, no SPI frame carries a temperature and the main processor has no read of its own, so the supercapacitor ageing estimate logged in SHDR is not built; building it needs a Class C temperature report or a second, Class B read path.**
## OPEN OI-HUB-C24
after: 9d5b0f60fd1d265b 1
before: 0f7bb2e3e997bd62 2
text: - [ ] **`OI-HUB-C24` (raised 2026-11-29, from PR #1093, checked against `main`; owning entry `NP-HW-HUB-001` §11; `CLAUDE.md` §4.5, §5.1; `docs/reference/hardware-detail.md` §4.5; `firmware/safety_mcu/include/np_safety_config.h` `NP_NTC5`, `firmware/common/include/np_spi_wire_types.h`) — the hub NTC's supercapacitor ageing estimate, "logged in SHDR", is specified and not built.** Only the safety MCU reads the hub NTC, as its hub thermal cutoff; it reports a thermal flag and no temperature over SPI, the main processor has no read of its own, and no ageing model or SHDR record exists. `hardware-detail.md` §4.5 now says "specified, not built"; `CLAUDE.md` §4.5 still reads as built and is the principal's to reword. **Building it needs a read path, chosen by the safety MCU owner with EE:** (a) a Class C temperature report in the safety MCU's MISO window, which inherits the NTC table `OI-SIMFW-24` has not yet benched (UC-217), or (b) a second, Class B read on a main-processor ADC channel. Either way it also needs the ageing model with its source (`CLAUDE.md` §18), the SHDR field and its ruling in `data-architecture-detail.md` §5.1, and the logging cadence.
