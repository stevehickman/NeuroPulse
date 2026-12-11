## DHF
author: NeurOne Systems Engineering
text: **OI-MMSOCK-12, P-1 and P-6 propagated: {NP-HEX-ZM-001 from → to}, {NP-HW-EEGNET-001 from → to}, {NP-HW-HEXTILE-001 from → to}, {NP-DRV-SHELL-002 from → to}, {NP-FW-MMSOCK-001 from → to}. T1-B carries one recording-only and one dual-rated electrode, T1 tES runs on pads, and the tile socket goes from 19 to 20 contacts on both tiers (pin 20 ELEC_REC under the shared ELEC_SHLD). Pad position and clamp force left open.**
## NP-HEX-ZM-001
author: NeurOne Systems Engineering
text: **§4a: P-1 and P-6 written in (OI-MMSOCK-12). T1-B carries two electrodes, one recording-only and one dual-rated. T1 tES through the lattice is tACS only, where a pod fits the per-phase ceiling, and T1 tDCS runs on pads, so the tES site list says so. §3.1 and §5.4a point at the 20-contact socket. Pad position and clamp force open.**
## NP-HW-EEGNET-001
author: NeurOne Systems Engineering
text: **§0: P-1 and P-6 replace the one-contact premise, by a was/is note. OI-EEGNET-01 is left to the principal, with one interaction stated: ELEC_REC would be unused under option (a) or (b). OI-EEGNET-19 decided by P-6 (two electrodes, shared shield, one dual-rated, uniform). OI-EEGNET-20 open at 20 contacts (36.0–60.0 N per 6-tile plate). §1.7.2 and §1.7.5 point at P-6.**
## NP-HW-HEXTILE-001
author: NeurOne Systems Engineering
text: **§7: 20-position socket (P-6, OI-MMSOCK-12). Pin 20 ELEC_REC, the T1-B's recording-only electrode, under the shared ELEC_SHLD, numbered so SEAT# stays pin 19; pin 17 scoped by P-1; ELEC_REC joins mating group 3; contact force 6.0–10.0 N per module. A 10 + 10 staggered array centred on the tile is symmetric under a 180° rotation, so the row split and pad position (HT-DRC-22, CAD) carry the mis-key check. §4.5, D-5, HT-DRC-09, HT-DRC-22 and HT-DRC-23 follow. Both tiers (REQ-UPG-03).**
## NP-DRV-SHELL-002
author: NeurOne Systems Engineering
text: **§5.1.4: 20 contacts (P-6, OI-MMSOCK-12), contact 16 ELEC_REC under the shared ELEC_SHLD. §3.5: the electrode mux takes two inputs per socket, up to 16, and ELEC_REC has no tES path. §3.2, §5.1.5, §5.1.6 (36.0–60.0 N per 6-tile plate), REQ-SKT-01, ALT-SKT-D, SH2-DRC-05a and OI-SHELL2-03 follow; §10.1 marked as priced at 19 and not re-priced. Pad position and clamp force open.**
## NP-FW-MMSOCK-001
author: NeurOne Systems Engineering
text: **§10: OI-MMSOCK-12 closed. P-1 and P-6 are written into NP-HEX-ZM-001, NP-HW-EEGNET-001, NP-HW-HEXTILE-001 and NP-DRV-SHELL-002, and the residuals (pad position, clamp force) stay in their own items. §2 notes the twentieth contact.**
## LOG
text: **{date} — `OI-MMSOCK-12` CLOSED: P-1 and P-6 (the principal, 2026-09-23) written into their owners' documents (`NP-FW-MMSOCK-001` §10).** `NP-HEX-ZM-001` §4a, `NP-HW-EEGNET-001` §0 and `OI-EEGNET-19`, `NP-HW-HEXTILE-001` §7 and `NP-DRV-SHELL-002` §5.1.4 now give T1-B two electrodes (`ELEC_REC`, recording-only, and `ELEC`, dual-rated) and the tile socket 20 contacts on both tiers (`REQ-UPG-03`); `NP-DRV-SHELL-002` §3.5 gives the electrode mux two inputs per socket. Open in their own items: the 20th pad's position (HT-DRC-22, in CAD) and the clamp force at 20 (`OI-EEGNET-20`, `OI-SHELL2-03` (b)). Applied for Systems, ME and EE review.
## OPEN OI-MMSOCK-12
was: b732edd915b4d054 1
text: - [x] **`OI-MMSOCK-12` — ✅ CLOSED {date}: P-1 and P-6 written into their owners' documents, for Systems, ME and EE to review (`NP-FW-MMSOCK-001` §10).** The socket has 20 contacts on both tiers: pin 20 `ELEC_REC`, the T1-B's recording-only electrode, under the shared `ELEC_SHLD`. `ELEC_REC` has no tES path, and T1 tES through the lattice is tACS only, on `ELEC`, where its pod fits. Still open in their own items: the 20th pad's position (`NP-HW-HEXTILE-001` HT-DRC-22, in CAD) and the clamp force at 20 (`OI-EEGNET-20`, `OI-SHELL2-03` (b)). *Was:* **propagate P-1 and P-6 before socket tooling (`OI-SHELL2-09(i)`).** `NP-HEX-ZM-001` §4a; `NP-HW-EEGNET-001` §0 / `OI-EEGNET-19`; `NP-HW-HEXTILE-001` §7.2 and `NP-DRV-SHELL-002` §5.1.4 (socket 19 → 20 contacts, shared shield — `OI-EEGNET-20`'s force study); `NP-DRV-SHELL-002` §3.5 mux width.
