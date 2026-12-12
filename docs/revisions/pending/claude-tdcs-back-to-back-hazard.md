## DHF
author: NeurOne Quality
text: **{NP-RISK-002 from → to}, {NP-ART-001 from → to}, {NP-RM-001 from → to}: `NP-RM-001` §6.3's misuse line, tDCS sessions run back to back, had no hazard in the risk file. It is entered, unscored, as `RISK-TESPAD-01` in `NP-RISK-002` §4.7, and `OI-RISK2-12` is raised for its rating. A18's risk-register cell and the misuse line point at it.**
## NP-RISK-002
author: NeurOne Quality
text: **§4 and new §4.7 (`NP-RM-001` §6.3): tDCS sessions run back to back entered as `RISK-TESPAD-01` and held under §4, since A18, the T1 tES pads, has no specification and no register. Unscored: no severity, probability or rating is entered; the rating is Clinical and Safety's, approved by the Quality Lead (`NP-RM-001` §8.2), and is the new `OI-RISK2-12` (§7). The existing control is the safety MCU's 150 mC/cm² commanded-charge ceiling, which bounds each session and restarts with the next; nothing bounds the total across sessions (`OI-HLIM-01` Q3 A; `OI-HLIM-02`, `OI-HLIM-17`). HD-tDCS (T2) is not entered; whether it needs an entry is part of `OI-RISK2-12`.**
## NP-ART-001
author: NeurOne Systems Engineering
text: **§2.5 A18: the risk register cell points at `NP-RISK-002` §4.7 (`RISK-TESPAD-01`, unscored), where tDCS sessions run back to back are held because A18 has no specification. It is marked partial: the pad's own hazards have no entry (`OI-ART-11`).**
## NP-RM-001
author: NeurOne Risk
text: **§6.3: the misuse line on tDCS sessions run back to back points at its hazard, entered unscored as `RISK-TESPAD-01` (`NP-RISK-002` §4.7), and at `OI-RISK2-12` for its rating. No risk score changed.**
## OPEN OI-RISK2-12
after: 71982dd4b18b8d91 1
before: 963472ff05132384 1
text: - [ ] **`OI-RISK2-12`: rate `RISK-TESPAD-01`, tDCS sessions run back to back (raised {date}, found while closing `OI-HLIM-08` in #1431; owning entry `NP-RISK-002` Rev {NP-RISK-002 to} §4.7 and §7, OPEN — decision owner: Clinical + Safety; the Quality Lead approves the rating)** — `NP-RM-001` §6.3 lists running tDCS sessions back to back, after a device reset included, as foreseeable misuse that hazard identification must address, and until this entry no register in the risk file named tDCS. The hazard is entered unscored, with its sequence of events and the harms its sources name. The safety MCU bounds each session's commanded charge at 150 mC/cm² (CLAUDE.md §4.2) and restarts the count with each session, and nothing bounds the total across sessions. Owed: (1) severity and probability under `NP-RM-001` §4, with an ALARP justification if it rates ALARP (§4.4); (2) whether a control across sessions is needed, which waits on `OI-HLIM-02` row B5 and `OI-HLIM-17`; (3) whether HD-tDCS (T2), counted and reset the same way, needs an entry of its own. `docs/reference/health-limits.md` row 5.
