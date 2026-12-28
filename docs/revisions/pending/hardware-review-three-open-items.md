## DHF
author: NeurOne Systems Engineering
text: **{NP-DRV-SHELL-002 from → to}, {NP-THERM-SINK-001 from → to}: three open items raised from the hardware document review: which net the outer shield is on (OI-SHELL2-16), the heat film that does not meet its own conductance requirement (OI-SINK-11), and the undesigned heat via (OI-SINK-12). No requirement, limit or figure changed.**
## NP-DRV-SHELL-002
author: NeurOne Systems Engineering
text: **§12: OI-SHELL2-16 raised. The documents bond the outer shield both to the EEG DRL output and to system ground, which are different nets. No requirement or figure changed.**
## NP-THERM-SINK-001
author: NeurOne Thermal / Systems Engineering
text: **§15: OI-SINK-11 raised (SPEC-SINK-04's 0.18 W/K and its 100 µm agree only for a film of about 1500 W/m·K, a value with no source) and OI-SINK-12 raised (the via's mass, separable joint and shield crossing are undesigned). No requirement or figure changed.**
## OPEN OI-SINK-11
after: 860092e292cacd50 1
before: aea933b93e2410b9 1
text: - [ ] **`OI-SINK-11` (raised 2026-12-27, from the hardware document review; owning entry `NP-THERM-SINK-001` §15 — decision owner: ME + Thermal + EMC) — the heat-spreading film `SPEC-SINK-04` names does not meet the conductance it asks for.** 100 µm meets 0.18 W/K only at about 1500 W/m·K, which the model assumes with no source; the one catalogue film the review read gives 700 at that thickness, which the model turns into 4 tiles instead of 10 and a face over 42 °C at 6 tiles. Decide which half governs, then choose the film. Feeds `OI-SINK-01`.
text: - [ ] **`OI-SINK-12` (raised 2026-12-27, from the hardware document review; owning entry `NP-THERM-SINK-001` §15 — decision owner: ME + Thermal + EMC) — the heat via through the bowls has no mass budget, no joint that comes apart, and no way through the shield.** Its resistance is fitted to an earlier study, not designed. In copper, 80 of them weigh about 1.04 kg. Goes with `OI-SINK-08` (which material) and `OI-THCOOL-05` (contact resistance).
text: - [ ] **`OI-SHELL2-16` (raised 2026-12-27, from the hardware document review; owning entry `NP-DRV-SHELL-002` §12 — decision owner: EE Lead + EMC + Safety) — the documents put the outer shield on two different nets, the EEG DRL output and system ground.** Built as written, the latch contacts short the DRL amplifier. Decide the net, the bond, how the shield layers connect, and the leakage limits if the shell is driven. `OI-FWHUB-73` waits on it.
