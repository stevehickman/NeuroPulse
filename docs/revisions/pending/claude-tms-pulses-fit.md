## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to}: an rTMS block whose pulses do not fit the time it runs is refused (REQ-NPPS-70, new); clinical-15 (1,200 pulses at 1 Hz in 15 minutes) is refused and waived by name until Clinical decides (OI-NPPS-TMS-01, new).**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§4.10, §14: REQ-NPPS-70 (new): the validator refuses an rTMS block whose pulse_count is more than its frequency times the time it runs (N pulses at f Hz take N/f s); theta burst is not checked (OI-HLIM-18). clinical-15 is refused; OI-NPPS-TMS-01 raised for Clinical.**
## OPEN OI-NPPS-TMS-01
after: 292117f3b2cf61b9 1
before: a67b4b65d09d7537 1
text: - [ ] **`OI-NPPS-TMS-01` (raised 2026-12-12, by `NP-NPPS-REF-001` §4.10 `REQ-NPPS-70` — decision owner: Clinical) — clinical-15 states 1,200 pulses at 1 Hz in a 15-minute session.** 1,200 pulses at 1 Hz take 1,200 s (20 minutes), so the protocol cannot be delivered as written. Since `REQ-NPPS-70` it is refused by name (shown red) and waived by name in `common/lib/npps-predefined.test.ts`, as clinical-34 is for `OI-NPPS-TES-02`. Its cited source (`docs/neuromod_neuro_protocols.md`, TMS master table, "Stroke — motor": contralesional M1 at 1 Hz, or ipsilesional at 3–10 Hz; 90–120 % RMT; 300–1200 pulses a session; 5–10 sessions with rehab) gives no session length, and its detail text cites Fregni 2006 for the 1 Hz approach without figures, so it does not settle which figure is wrong. The other eight shipped TMS protocols fit. **Open:** Clinical to say whether the session lengthens to 20 minutes (keeping 1,200 pulses, the top of the source's range), the pulse count drops to at most 900 for the 15 minutes (inside the range), or a primary source fixes both; a proposed change waits on the answer (GitHub PR, `auto-merge: no`). **Closes when** the protocol is changed and its waiver removed.
