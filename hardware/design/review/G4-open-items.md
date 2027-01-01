# G4: open items that hold up hardware design

Session R4, 2026-12-25. This is a report only. It raises no item, assigns no ID and changes no log or controlled document.

## 0. What matters most

- **319 item IDs are named in the notes and the plan.** 274 are open, 34 are closed or superseded, 3 were drafted but never reached `main`, and 8 are only labels (section 3.3).
- **241 of the open items hold up a board, a part or a drawing** (section 2). The other 33 are open but do not (section 2.7).
- **81 of the open items are in neither log** (section 4). A search of the logs alone would miss them.
- **25 findings have no item at all, or only part of one** (section 5). The largest is that 80 tiles do not fit the helmet's inner face.
- **The three drafted items look lost.** Their branch holds no commits and its working folder is gone. Only note G1 still describes them (section 3.2). **Raised on 2026-12-27** as `OI-SHELL2-16`, `OI-SINK-11` and `OI-SINK-12`; the counts in this note are as of 2026-12-25.
- **Gate 1 needs seven answers from the principal and Gate 2 needs eleven** (section 6). One of the eleven, `OI-HUB-C25`, was answered on 2026-12-26.

**Four items that a note lists as open, or as something to wait for, are closed.** Do not spend a session on them: `OI-RISK2-05`, `OI-EMCCAV-03`, `OI-HEXTILE-07` and `OI-SESPWR-03`.

## 1. What was checked, and how

- **Commit:** `3c302b7dc90a5a04d0f953826517e5b77c3dd071` on `origin/main`, 2026-12-25. The local checkout is the same commit. `docs/revisions/pending/` holds no fragment, so nothing merged is waiting to be logged.
- **Sources of IDs:** the notes `A` to `F`, `G1-emf-thermal.md` and `G2-risk.md`, and `PROGRAM_PLAN.md`. `surface-report.md` and `headfit-report.md` name no open item.
- **Method:** a script collected every ID, including shortened ones such as `-07`, and found each item's own row in the pinned documents. I read an extract of every row, then read 31 rows in full (section 8).
- **Limit:** apart from those 31, rows were read as extracts of the title, status words, owner and what they block. A condition deep in a long row could have been missed.
- **Which record wins:** the item's own document gives the status. Where a log disagrees, section 7 says so.

**Evidence codes.** `np_x_001:123` is line 123 of that file under `docs/`. `PD:123` is `docs/status/pending-decisions.md`, `CD:123` is `docs/status/completed-decisions.md` and `UC-123` is a row of `docs/status/unjustified-choices.md`. All line numbers are at the pinned commit.

**Other codes**

- **Owner:** "—" means the row names no owner. Most `OI-HEXTILE` and `OI-HUB-C` rows do not.
- **Phase:** 2 is fit, 3 parts and interfaces, 4 schematics, 5 layouts, 6 CAD, 7 analysis, 8 hand-over. The letters are the plan's own sheet numbers: S1 to S12 for schematics, M1 to M9 for CAD. Phases and the "Blocks" column are my reading of each row against the plan.
- **Tier:** "Both" means the part is shared by T1 and T2.
- **Wiring node:** the board at the back of the helmet that the documents call the PAN.

## 2. Items that hold up hardware design

### 2.1 Fit, shell and shield

| ID | Question | Status | Evidence | Owner | Blocks | Tier | Phase |
|---|---|---|---|---|---|---|---|
| `OI-SINK-10` | Keep the outer shell 3 mm smaller, or restore its original outside with a thicker bowl? | Open, to the principal | `np_therm_sink_001:806`; PD:1287 | Principal (Thermal + ME) | Outer bowl shape | Both | Gate 1; 6 (M2) |
| `OI-SINK-01` | Which heat-spreading film goes on the outside of the shell, at what cost, and does it clear the coils and shield? | Open, BLOCKING | `np_therm_sink_001:796`; PD:1012 | ME + Thermal + EMC | Outer bowl, heat path | Both | 3; 6 (M2); 7 |
| `OI-SINK-04` | The risk file blames a stopped fan, but a covered helmet is the likelier cause. Correct the cause list. | Open | `np_therm_sink_001:799`; PD:1027 | Safety + FW | Basis for the tile's skin sensor | Both | 4 (S2) |
| `OI-SINK-08` | Are the heat pickups filled plastic or copper? They differ by about 50 times on the main heat path. | Open | `np_therm_sink_001:803`; neither log | ME + Thermal | Inner and outer bowl, cluster board | Both | 3; 6 (M1, M2) |
| `OI-SINK-09` | Cut the coil window out of the heat film, and work out what that costs in temperature. | Open | `np_therm_sink_001:804`; PD:1024 | Thermal + ME | Outer bowl film | T2 | 6 (M2) |
| `OI-SHELL2-02` | How are the contacts grouped, and the returns kept apart, where the wiring crosses between the bowls? | Open, time-boxed before MECH-1 | `np_drv_shell_002:1908`; PD:922 | EE + ME Lead | Boss contact layout, inner and outer bowl | Both | 3; 4 (S4, S5); 6 |
| `OI-SHELL2-03` | Can a person with weak hands apply the 36 to 60 N that a six-tile clamp needs? | Part closed: (a) the count of 20 is decided; (b) the force is open | `np_drv_shell_002:1909`; PD:902 | ME + HFE + EE | Socket, clamp | Both | 3; 6 (M3, M4) |
| `OI-SHELL2-04` | Which supplier type can build an active board moulded into a carrier? | Open | `np_drv_shell_002:1910`; CD:135 | Procurement + Quality | Cluster board sourcing | Both | 8 |
| `OI-SHELL2-05` | Which per-tile power figure sizes the 24 V wiring: 3 W, or 6.25 W average and 25 W instantaneous? | Open | `np_drv_shell_002:1911`; CD:135 | EE Lead | 24 V wiring, cluster board | Both | 3; 4 (S1, S5) |
| `OI-SHELL2-07` | How much magnetic field may the 24 V wiring put on the field sensors? | Open | `np_drv_shell_002:1913`; neither log | EE Lead | Cluster tails, shell sensors | Both | 3; 5; 7 |
| `OI-SHELL2-09` | Update the lattice, shell and failure-mode documents to the present wiring and 20 contacts. | Parts done; (i) still blocks socket tooling | `np_drv_shell_002:1915`; PD:900 | Quality | Socket tooling, inner bowl depth | Both | 3; 6 (M1, M4) |
| `OI-SHELL2-10` | Confirm that the EEG converters sit on the rear wiring node, not the hub. | Open for confirmation only | `np_drv_shell_002:1916`; neither log | EE Lead | Wiring node, hub board, boss contacts | Both | 3; 4 (S4, S6) |
| `OI-SHELL2-11` | How much heat do 18 cluster boards add between the bowls? | Open | `np_drv_shell_002:1917`; CD:195 | Thermal + EE Lead | Cluster board, inner bowl | Both | 4 (S1); 7 |
| `OI-SHELL2-12` | What working travel must the spring pins have? | Open | `np_drv_shell_002:1918`; CD:1265 | ME/EE | Socket, tile pads, clamp | Both | 3; 6 (M3, M4) |
| `OI-SHELL2-13` | One seat contact cannot prove that all 20 contacts are seated. What does? | Open | `np_drv_shell_002:1919`; CD:301 | ME/EE/FW | Socket, cluster board | Both | 3; 4 (S1) |
| `OI-SHELL2-14` | Can a supplier make a curved spring-pin block? | Open | `np_drv_shell_002:1920`; CD:301 | EE/Supply | Alternative socket layout | Both | 3 |
| `OI-SHELL2-15` | Build the decided rule that a cluster gets 24 V only when every socket is occupied: parts, placement and two controller pins. | Narrowed 2026-12-09; the rule is decided | `np_drv_shell_002:1921`; PD:128 | EE Lead + ME + FW | Cluster board, blanking plug | Both | 3; 4 (S1); 6 |
| `OI-TSHELL2-01` | Deliver geometry for six shell features (S2-F03 to S2-F08). | Open | `np_tool_shell_002:472`; PD:922 | ME Lead | Inner and outer bowl | Both | 6 (M1, M2) |
| `OI-TSHELL2-02` | What senses that the bowls are closed, and which board reads it? | Open, time-boxed before MECH-1 | `np_tool_shell_002:473`; PD:922 | EE + Safety + ME | Hub board, boss contacts, shell | Both | 3; 4 (S5); 6 |
| `OI-TSHELL2-06` | Prove that the temporal wing boss holds 15 N along its axis and 10 N sideways. | Open | `np_tool_shell_002:477`; neither log | ME | Temporal wing | Both | 6 (M5); 7 |
| `OI-TSHELL2-07` | Where does the dust-cover tether attach, and how long is it? | Open | `np_tool_shell_002:478`; CD:387 | ME + Supply Chain | Temporal wing | Both | 6 (M5) |
| `OI-TSHELL2-09` | Where on the wing does the accessory anchor go, now that the pad has left the mastoid? | Open, narrowed | `np_tool_shell_002:480`; PD:127 | ME | Temporal wing, first cut | Both | 3; 6 (M5) |
| `OI-UPG-05` | Is the T2 coil window made at lay-up, or is it a feature of the mould? | Open; back to the principal only if it is a mould feature | `np_reg_upg_001:823`; PD:922 | ME | Outer bowl mould | Both | 3; 6 (M2) |
| `OI-THCOOL-05` | Measure the contact and spreading resistance of the heat via. | Open | `np_therm_cool_001:1483`; neither log | ME | Heat via | Both | 7 |
| `OI-THCOOL-06` | How much magnetic field leaks through a formed mu-metal collar at the rear boss? | Reopened 2026-09-20, BLOCKING on MECH-1 | `np_therm_cool_001:1492`; PD:922 | EMC (EMF-1) + ME | Rear boss, outer bowl | Both | 6 (M2) |
| `OI-THCOOL-15` | What size and coverage does the thermal gap pad need, clear of clamps and sensors? | Part answered: facing surface settled, geometry open | `np_therm_cool_001:1484`; PD:1279 | ME (+EMC) | Inner bowl, cluster board | Both | 3; 6 (M1) |
| `OI-THCOOL-21` | Rerun the cooling model with the final outer shape. | Re-baselined 2026-09-23; held open by `OI-SINK-10` | `np_therm_cool_001:1491`; PD:1276 | Thermal | Shell heat model | Both | 7 |
| `OI-EMCCAV-09` | What gap between the bowls fits the boards, pads and tolerances? | Two of four inputs closed 2026-09-21 | `np_emc_cav_001:1365`; PD:1279 | ME (MECH-2) + Thermal | Inner and outer bowl, cluster board height | Both | 3; 6 (M1, M2) |
| `OI-EMCCAV-11` | Which field sensor, how many, and what keep-out around them? | Part resolved 2026-09-23: position settled | `np_emc_cav_001:1371`; PD:1359 | EE + ME | Inner bowl, sensor wiring | Both | 3; 4 (S4); 6 (M1) |
| `OI-EMCCAV-16` | How continuous must the conductive bead at the bowl seam be? | Open | `np_emc_cav_001:1361`; neither log | EMC + ME | Parting-plane seal | Both | 6 (M1, M2) |
| `OI-EMCCAV-18` | How much 6 GHz noise enters at the rim, by the hair? | Open | `np_emc_cav_001:1363`; neither log | EMC | Shell rim | Both | 7 |
| `OI-EMCCAV-01` | Measure how well the EEG chip rejects 420 MHz to 3 GHz. | Open; test procedure written | `np_emc_cav_001:1356`; PD:1276 | EE Lead | EEG input filter | Both | 7 |
| `OI-EMCCAV-06` | Confirm the 6 GHz result on the bench. | Worked on paper 2026-09-24; bench check open | `np_emc_cav_001:1360`; PD:1282 | EMC | Shell | Both | 7 |
| `OI-EMCCAV-08` | Does the clamp plunger still have its travel once the bowl moves inward? | Narrowed 2026-09-20; no longer gating | `np_emc_cav_001:1364`; PD:1279 | ME Lead (MECH-2) | Clamp | Both | 6 (M4) |
| `OI-BIBEMF-05` | Is active field cancellation worth its cost and complexity? | Open, to the principal | `np_bib_emf_001:546`; PD:1274 | Principal | Coils, field sensors, coil driver, heat film | Both | Gate 1; 3 |
| `OI-BIBEMF-04` | Does the magnetic immunity test depend on the mu-metal layer? | First half done 2026-12-10 | `np_bib_emf_001:545`; PD:1271 | Regulatory + EE | Outer bowl layer 2 | Both | 7 |
| `OI-BIBEMF-06` | How is the mu-metal checked or restored after a knock? | Open | `np_bib_emf_001:547`; PD:1273 | EE + ME | Outer bowl, service | Both | 8 |
| `OI-BIBEMF-07` | The shield stack has no line in the cost document. | Open | `np_bib_emf_001:548`; PD:1269 | Systems + Cost | Outer bowl parts list | Both | 3; 8 |
| `OI-THBOWL-01` | Are the cancellation coils driven by voltage or by current, and with what conductor? | Open | `np_therm_bowl_001:295`; PD:131 | EE Lead | Coil driver, outer bowl coils | Both | 3; 4 (S5) |
| `OI-THBOWL-02` | Does coil heating spoil the cancellation between calibrations? | Open; falls away under current drive | `np_therm_bowl_001:296`; PD:131 | EE Lead + FW | Coil driver | Both | 4 (S5) |
| `OI-THBOWL-04` | How much heat do the coils make, and in which budget does it belong? | Open | `np_therm_bowl_001:298`; neither log | EE + Thermal | Outer bowl, hub | Both | 3; 7 |
| `OI-RISK4-02` | Work out cluster-board heat and the covered-helmet hazard as one budget. | Open | `np_risk_004:383`; neither log | Thermal + EE Lead | Cluster board, inner bowl | Both | 7 |
| `OI-RISK4-03` | What clamp force can weak hands apply? | Open | `np_risk_004:384`; PD:1361 | ME + HFE | Clamp | Both | 3; 6 (M4) |
| `OI-RISK4-05` | Get written supplier confirmation of the rim finish, now for 80 socket rims. | Open; RISK-20 is BLOCKING | `np_risk_004:386`; CD:387 | ME / Procurement | Inner bowl socket rims | Both | 6 (M1) |
| `OI-HFE-04` | Confirm on real hardware that the eject force is 1 N or less before the user study. | Open; written for the retired lever, as `OI-RISK4-03` explains | `np_hfe_001:198`; PD:1361 | — | Clamp and ejector | Both | 8 |
| `OI-HFE2-10` | Can people tell the 3-mark from the 4-mark by touch? | Open | `np_hfe_002:438`; neither log | HFE + Module tooling | Tile housing insert | Both | 6 (M3) |

### 2.2 Electrodes and EEG

| ID | Question | Status | Evidence | Owner | Blocks | Tier | Phase |
|---|---|---|---|---|---|---|---|
| `OI-EEGNET-01` | Does the inner net carry EEG only, EEG and stimulation, or is stimulation removed from T1? | Open; the row says it blocks all | `np_hw_eegnet_001:1716`; CD:214 | Principal | Net, wiring node, tile T1-B, hub stimulation driver | Both | Gate 1 |
| `OI-EEGNET-04` | Does each net size need its own light-dose calibration? | Open | `np_hw_eegnet_001:1719`; neither log | EE | Net, tile calibration | Both | 3 |
| `OI-EEGNET-06` | How does the safety chip know, within 200 ms, that the electrodes are present? | Open; blocks T2 visual and all tES | `np_hw_eegnet_001:1721`; neither log | FW Safety | Hub safety circuit, electrode wiring | Both | 3; 4 (S4, S5) |
| `OI-EEGNET-07` | Must magnetic stimulation run together with 21-channel stimulation? It doubles the T2 cable. | Open | `np_hw_eegnet_001:1722`; PD:1246 | Clinical | T2 cap cable | T2 | 3; 4 (S9) |
| `OI-EEGNET-08` | Rerun the bezel temperature model with net material in the gap. | Open | `np_hw_eegnet_001:1723`; neither log | Thermal | Tile bezel, net | Both | 7 |
| `OI-EEGNET-10` | Is one transparent inner shield acceptable for sealing and cleaning? | Open, to the principal | `np_hw_eegnet_001:1725`; neither log | Principal | Inner bowl windows and seals | Both | Gate 1 |
| `OI-EEGNET-14` | How well centred must the helmet sit? Each 1 mm of shift moves an electrode 0.9 mm. | Open; blocks the pod-or-net choice | `np_hw_eegnet_001:1729`; CD:214 | ME + Systems | Fit system, electrodes | Both | Gate 1; 6 (M5) |
| `OI-EEGNET-15` | May T1 electrodes be placed less exactly than T2 electrodes? | Open | `np_hw_eegnet_001:1730`; neither log | Clinical | Electrode concept | Both | Gate 1 |
| `OI-EEGNET-16` | Treat the electrode pod's diameter as the placement budget, not only as lost light. | Open | `np_hw_eegnet_001:1731`; neither log | Systems + ME | Tile T1-B | Both | 3; 4 (S3) |
| `OI-EEGNET-17` | Work out electrode placement across the head as well as front to back. | Open | `np_hw_eegnet_001:1732`; neither log | Systems | Electrode concept | Both | 2 |
| `OI-EEGNET-20` | Is the push-on force at 20 contacts acceptable? | Open | `np_hw_eegnet_001:1735`; PD:902 | ME + HFE + EE | Socket, clamp | Both | 3; 6 (M4) |
| `OI-EEGNET-21` | Add an electrode-only tile? | Open, to the principal | `np_hw_eegnet_001:1743`; neither log | Principal + Product + Systems | Tile family, tile count | Both | Gate 1; 3 |
| `OI-EEGNET-22` | Should four-pod tiles support near-infrared sensing pairs? | Open | `np_hw_eegnet_001:1736`; neither log | Systems + EE + Clinical | Tile T1-B wiring | Both | 3 |
| `OI-EEGNET-23` | Several tiles with different pod counts, or one universal tile with a selector? | Open, to the principal | `np_hw_eegnet_001:1737`; neither log | Principal + Systems | Tile T1-B | Both | Gate 1; 3 |
| `OI-EEGNET-26` | The build check cannot tell a one-pod tile from a four-pod tile. | Open | `np_hw_eegnet_001:1742`; neither log | FW + Systems | Tile identity data | Both | 3 |
| `OI-EEGNET-27` | Fit the pod pattern to the nine real T1 sites. | Open, waits on REG-1 | `np_hw_eegnet_001:1740`; neither log | Systems + Clinical | Tile T1-B | Both | 4 (S3) |
| `OI-EEGNET-28` | Can one build reach every site at once? | Open, waits on REG-1 | `np_hw_eegnet_001:1741`; neither log | Systems + Clinical | Tile T1-B, socket map | Both | 3 |
| `OI-EEGNET-29` | Keep the single-source EEG chip, or change it? | Open; the comparison has started | PD:764 | Electrical, with Purchasing; the principal for (3) | Wiring node | Both | Gate 2; 4 (S4) |
| `OI-HEXTILE-05` | How wide is the electrode pod, and how many light rings does it displace? | Open | `np_hw_hextile_001:1545`; PD:898 | — | Tile T1-B | Both | 3; 4 (S3) |
| `OI-MMSOCK-09` | How much stimulation noise reaches the recording pad on the same tile? | Decided 2026-09-23 except (b), this measurement | `np_fw_mmsock_001:675`; PD:900 | Systems + ME + EE | Tile T1-B, cluster board | Both | 3; 4 (S1, S3) |
| `OI-MMSOCK-10` | Let a protocol aim alternating current at one tile's pad. | Open | `np_fw_mmsock_001:676`; PD:903 | FW + App | Firmware; needs the pad's area | Both | 4 (S3) |
| `OI-MMSOCK-11` | The T1 stimulation pads, leads and connector have no specification. | Open | `np_fw_mmsock_001:677`; PD:901 | Systems + ME + EE | T1 pads, hub port | T1 | 3; 4 (S5, S8) |
| `OI-ART-11` | The T1 pad's area feeds the charge limit, but nobody has drawn or toleranced the pad. | Open | `np_art_001:290`; PD:918 | EE + Safety | T1 pads | T1 | 3; 4 (S5) |
| `OI-SESPWR-01` | Write target zones at electrode-site precision. | Open, waits on REG-1 | `np_ses_pwr_001:250`; PD:1104 | Clinical + Protocol authoring | Tile count and positions | Both | 3 |
| `OI-FWHUB-29` | Build the seizure-pattern detector. Until then flicker is refused. | Decided 2026-11-05: option A built, option C owed | `np_fw_hub_001:3753`; PD:713 | FW (hub) + Risk + Clinical | Rear EEG input, goggles | Both | 4 (S4, S7) |
| `OI-FWHUB-73` | The EEG chip's bias amplifier is off, but the shield bond needs it. What is the circuit? | Open | PD:763 | Electrical for (1), Firmware for (2) | Wiring node, shield bond | Both | 3; 4 (S4) |
| `OI-EMCSMPS-01` | Which coil, capacitors and 1.8 V supply feed the main processor? | Open; questions sent to ST 2026-12-23 | `np_emc_smps_001:397`; PD:756 | Electrical | Hub processor board | Both | 3; 4 (S6) |
| `OI-EMCSMPS-02` | How much of the 5 µV EEG noise budget may the converters use? | Open | `np_emc_smps_001:398`; PD:756 | EMC, with Electrical | Hub board, wiring node | Both | 4 (S4, S6) |
| `OI-EMCSMPS-03` | Which input filters and clock keep converter noise out of the EEG band? | Open | `np_emc_smps_001:399`; PD:764 | Electrical | Wiring node | Both | 4 (S4) |

### 2.3 Tile and socket

| ID | Question | Status | Evidence | Owner | Blocks | Tier | Phase |
|---|---|---|---|---|---|---|---|
| `OI-HEXTILE-01` | How wide is the tile bezel? The 2.5 mm in use has no derivation. | Open | `np_hw_hextile_001:1541`; PD:1361 | HW EE + ME (from `OI-RISK3-01`) | Tile boards and housing | Both | 3; 4 (S2); 6 (M3) |
| `OI-HEXTILE-02` | Which 660 and 808 nm LEDs? | Open | `np_hw_hextile_001:1542`; PD:438 | — | Tile T1-A and T1-B boards | Both | 3; 4 (S2, S3) |
| `OI-HEXTILE-03` | Is a 21-minute 1064 nm session acceptable? | Open, after `OI-HEXTILE-21` | `np_hw_hextile_001:1543`; neither log | — | Tile T1-C | Both | 4 (S3) |
| `OI-HEXTILE-04` | Is the light even across a tile? | Open, waits on the LED choice | `np_hw_hextile_001:1544`; neither log | — | Tile housing, diffuser | Both | 7 |
| `OI-HEXTILE-06` | Fill fewer sockets, fit a cheaper light sensor, or share one sensor per cluster? | Open, to the principal | `np_hw_hextile_001:1546`; PD:1116 | Principal | Tile boards, cluster board, tile count | Both | Gate 2; 3 |
| `OI-HEXTILE-09` | Refuse a protocol that asks for more tiles than the supply can feed. | Open | `np_hw_hextile_001:1549`; PD:1120 | FW + EE Lead (from `OI-FWHUB-09`) | Firmware; sets the supply size | Both | 3 |
| `OI-HEXTILE-10` | Has the hub board taken on the full tile interface? | Count half met; the rest open | `np_hw_hextile_001:1550`; CD:210 | — | Hub board | Both | 3; 4 (S5, S6) |
| `OI-HEXTILE-11` | Do the EEG contacts stay at 50 mΩ or less after 500 matings? | Open | `np_hw_hextile_001:1558`; neither log | — | Socket, tile T1-B | Both | 3; 7 |
| `OI-HEXTILE-12` | What layer stack, trace width and copper weight carry 1.04 A at 24 V? | Open; the bonding tests are BLOCKING | `np_hw_hextile_001:1559`; neither log | — | All tile boards | Both | 4 (S2); 5 |
| `OI-HEXTILE-15` | Remove text that still puts the light-sensor amplifier on the tile. | Open for the text only; the row says the decision is made | `np_hw_hextile_001:1555`; CD:197 | — | Tile parts list | Both | 3; 4 (S2) |
| `OI-HEXTILE-18` | Do the LED strings and sense resistors leave enough voltage margin? | Open; restored to the table 2026-12-11 | `np_hw_hextile_001:1553`; PD:317 | — | Tile boards | Both | 4 (S2) |
| `OI-HEXTILE-19` | What is the tolerance of the 24 V rail? | Open; no value on record | `np_hw_hextile_001:1554`; PD:317 | EE Lead | Hub 24 V converter, tile strings | Both | 3; 4 (S2, S5) |
| `OI-HEXTILE-20` | Is 25 W per tile a legal operating point? The power contact count depends on it. | Open; tooling-blocking. The other reading is 18.6 W | `np_hw_hextile_001:1560`; PD:1118 | — | Socket contacts, 24 V wiring | Both | 3 |
| `OI-HEXTILE-21` | The 1064 nm tile cannot reach its own main protocol's strength. Change the claim or the tile? | Open | `np_hw_hextile_001:1561`; PD:517 | — | Tile T1-C | Both | 3; 4 (S3) |
| `OI-HEXTILE-22` | Most candidate LEDs do not fit the 3.80 mm spacing. Change the spacing or the LED? | Open | `np_hw_hextile_001:1569`; PD:482 | — | Tile boards | Both | 3; 4 (S2) |
| `OI-HEXTILE-24` | Which parts limit current and light on the tile, and at what values? | Open | `np_hw_hextile_001:1563`; PD:1044 | EE + Safety | Tile boards | Both | 4 (S2) |
| `OI-HEXTILE-25` | Correct the figures that assume 150 mA full drive. | (a) and (b) open | `np_hw_hextile_001:1564`; PD:622 | EE + FW | Tile power and light figures | Both | 3; 4 (S2) |
| `OI-HEXTILE-26` | Can the chosen light sensor see 660 and 808 nm at all? | Open, BLOCKING | `np_hw_hextile_001:1568`; PD:917 | EE Lead + Optical | Tile boards | Both | 3; 4 (S2) |
| `OI-HEXTILE-27` | Is LED current controlled per channel or per string? | Open | `np_hw_hextile_001:1565`; neither log | EE + Safety | Tile boards | Both | 3; 4 (S2) |
| `OI-HEXTILE-28` | What spring-pin heights give the decided contact order? | Narrowed 2026-12-09; waits on `OI-SHELL2-12` | `np_hw_hextile_001:1566`; CD:1265 | — | Socket | Both | 3; 6 (M4) |
| `OI-HEXTILE-29` | The 660 nm LED cannot stay under the light limit inside its rated current range. | Open | `np_hw_hextile_001:1567`; PD:558 | — | Tile T1-A | Both | 3; 4 (S2) |
| `OI-HEXTILE-30` | Redesign the hardware limiter to bound average light, not on-time. | Open; use the row's Rev 26 limits, one per wavelength | `np_hw_hextile_001:1570`; PD:1086 | EE + Safety | Tile boards | Both | 3; 4 (S2) |
| `OI-HEXTILE-31` | Refuse protocols over the limit, and stop reshaping them. | Open | `np_hw_hextile_001:1571`; PD:1086 | FW + App + Protocol authoring; Safety | Firmware and app; sets the drive range | Both | 4 (S2) |
| `OI-FWTILE-01` | How does the tile's own chip read its temperature? | Open | `np_fw_hextile_001:603`; PD:1084 | EE + FW | Tile boards, socket pin 15 | Both | 3; 4 (S2) |
| `OI-FWTILE-02` | What circuit lets the tile chip set LED current? | Open | `np_fw_hextile_001:604`; neither log | EE + FW | Tile boards | Both | 4 (S2) |
| `OI-FWTILE-03` | Use a tile chip with enough pins: 8 to 15 are needed, and the listed package has 6. | Open | `np_fw_hextile_001:605`; PD:1084 | EE + FW | Tile boards | Both | 3; 4 (S2) |
| `OI-FWTILE-04` | What keeps the LEDs off while the tile chip has no power? | Open | `np_fw_hextile_001:606`; neither log | EE | Tile boards | Both | 4 (S2) |
| `OI-RISK3-01` | Same question as `OI-HEXTILE-01`, held in the risk file. | Open | `np_risk_003:147`; neither log | HW EE + ME | Tile housing | Both | 3; 6 (M3) |
| `OI-RISK3-02` | Where does the skin-facing sensor opening go on the 40 mm face? | Open | `np_risk_003:148`; neither log | Optical + ME | Tile housing and board | Both | 3; 4 (S2); 6 (M3) |
| `OI-RISK3-03` | How much seal length may each tile have for the water rating? | Open | `np_risk_003:149`; neither log | ME + Quality | Tile housing, socket rim | Both | 6 (M3, M4) |
| `OI-RISK3-05` | Rerun the heat models at the higher average light now allowed. | Open | `np_risk_003:151`; PD:1092 | Thermal + Safety | Tile boards | Both | 7 |
| `OI-THEX-01` | The head-curvature and light-coupling tests must pass before the tile mould is cut. | Open: GATE-1 and GATE-2 not run | `np_tool_hextile_001:168`; neither log | ME + Optical | Tile housing | Both | 6 (M3); 8 |
| `OI-THEX-02` | Dimension the tile bezel feature. | Open, follows `OI-HEXTILE-01` | `np_tool_hextile_001:169`; PD:1365 | HW EE + ME | Tile housing | Both | 6 (M3) |
| `OI-THEX-03` | Same seal-length budget, for the tile mould. | Open | `np_tool_hextile_001:170`; neither log | ME + Quality | Tile housing | Both | 6 (M3) |
| `OI-THEX-04` | Same sensor opening, for the tile mould. | Open | `np_tool_hextile_001:171`; neither log | Optical + ME | Tile housing | Both | 6 (M3) |
| `OI-THEX-05` | Can a person with tremor feel which way round the tile goes? | Open | `np_tool_hextile_001:172`; neither log | HFE + ME | Tile housing | Both | 6 (M3) |
| `OI-THEX-06` | Which supplier type covers the co-moulded tile? | Open | `np_tool_hextile_001:173`; PD:1361 | Procurement | Tile sourcing | Both | 8 |
| `OI-LED-W1` | How do safety and legal review judge the candidate LED series? | Open | PD:170 | SAB / Regulatory Counsel / EE Lead | LED choice | Both | 3 |
| `OI-COST-01` | How many tiles of each type does each model carry? | Open, to the principal | `np_cost_001:387`; PD:1116 | Principal + Product | Tile count, parts list | Both | Gate 1; Gate 2 |
| `OI-BIBPBM-04` | Do darker skin tones need a different light or heat limit? | Open | `np_bib_pbmirr_001:261`; PD:1090 | Safety + Clinical; counsel | Tile heat limits | Both | 3; 7 |
| `OI-GEOM-FMEA-01` | Fit a skin-facing temperature sensor on every tile. The approach is chosen; the build is not. | Open | `np_fmea_geom_001:140`; neither log | FW + Thermal | Tile boards, socket | Both | 3; 4 (S2) |

### 2.4 Hub, power and safety

| ID | Question | Status | Evidence | Owner | Blocks | Tier | Phase |
|---|---|---|---|---|---|---|---|
| `OI-HUB-C25` | The safety permit has no wire to the cluster boards. Add one, or change the requirement? | **Closed 2026-12-26: a 13th conductor (the principal)**; was open when this was read | `np_hw_hub_001:1894`; PD:1373 | EE Lead + Safety; the principal for a change to `HUB-REQ-C05` or `C06` | Hub board, boss contacts, cluster board | Both | 3; 4 (S1, S5) |
| `OI-SWCI-58` | Six safety-chip sensor inputs sit on pins already in use, and one names the wrong channel. What is the right pin map? | Open; merged 2026-12-25 | `np_sw_ci_001:5275`; PD:1372 | EE Lead + Safety; Firmware | Hub safety circuit | Both | 3; 4 (S5) |
| `OI-HUB-C20` | Which package of the safety chip has enough pins? | Open; its count of about 25 pins leaves out six contact-check inputs (`OI-SWCI-58`) | `np_hw_hub_001:1880`; PD:1372 | — | Hub board | Both | 3; 4 (S5) |
| `OI-HUB-C22` | Pick the parts that carry the permit signal safely when a board loses power. | Open | `np_hw_hub_001:1878`; CD:391 | EE Lead + Safety | Hub board, cluster board | Both | 4 (S1, S5) |
| `OI-HUB-C23` | Give the permit read-back and the 24 V cut-off their pins and firmware. | Open | `np_hw_hub_001:1879`; CD:391 | Firmware + Safety | Hub safety circuit | Both | 4 (S5) |
| `OI-HUB-C21` | One flipped bit can turn stimulation on. Use a wider code? | Open, time-boxed to the first fleet fault record | `np_hw_hub_001:1877`; CD:388 | Safety + FW | Safety message format | Both | 4 (S5) |
| `OI-HUB-C19` | Confirm that the 24 V converter stays on the hub board, and design it. | Placement decided for now 2026-07-30; schematic owed | `np_hw_hub_001:1886`; PD:1012 | — | Hub board, boss contacts | Both | 3; 4 (S5) |
| `OI-HUB-C02` | Which switch chip carries the light-sensor signal at 85 °C? | Open | `np_hw_hub_001:1871`; neither log | — | Cluster board | Both | 3; 4 (S1) |
| `OI-HUB-C03` | Which chip runs the cluster board? | Open | `np_hw_hub_001:1872`; neither log | — | Cluster board | Both | 3; 4 (S1) |
| `OI-HUB-C04` | Is one pair of bus pull-ups per cluster enough? | Open | `np_hw_hub_001:1873`; neither log | — | Cluster board | Both | 4 (S1); 5 |
| `OI-HUB-C05` | How does a 1064 nm tile tell the cluster board when its light is on? | Open | `np_hw_hub_001:1874`; CD:197 | — | Socket, cluster board, tile T1-C | Both | 3; 4 (S1, S3) |
| `OI-HUB-C11` | How much 3.3 V current do the clusters need? | Open | `np_hw_hub_001:1891`; neither log | — | Hub power, cluster board | Both | 3; 4 (S5) |
| `OI-HUB-C12` | Does the cluster bus stay quiet enough for EEG? | Open, with EMF-1 | `np_hw_hub_001:1892`; neither log | — | Cluster tails | Both | 5; 7 |
| `OI-HUB-C15` | Finish merging the three hub, tile and shell documents. | Open; the socket count is settled | `np_hw_hub_001:1887`; CD:416 | — | Interface contract | Both | 3 |
| `OI-HUB-C17` | Where does the light-sensor amplifier sit? The hub document says open; the shell document says it stays on the controller. | (a) and (b) adopted 2026-07-30; (c) disputed, see section 7 | `np_hw_hub_001:1884`; PD:262 | Principal | Cluster board, tile boards | Both | 3; 4 (S1, S2) |
| `OI-RISK4-04` | Set the hub's water rating and get the lace diameter. | Open | `np_risk_004:385`; neither log | ME | Hub enclosure | Both | 6 (M6) |
| `OI-SWCI-27` | Add resistors that hold every stimulation line off during reset. | Firmware half closed; hardware half open | `np_sw_ci_001:5242`; CD:388 | Firmware / Safety HW | Hub safety circuit | Both | 4 (S5) |
| `OI-SWCI-28` | Confirm the six temperature-sensor inputs. | Open; `OI-SWCI-58` now shows the clash | `np_sw_ci_001:5243`; PD:1372 | Firmware | Hub safety circuit | Both | 3; 4 (S5) |
| `OI-SWCI-29` | Can pin PA8 time the heartbeat signal? | Open | `np_sw_ci_001:5244`; neither log | Firmware | Hub safety circuit | Both | 3; 4 (S5) |
| `OI-SWCI-34` | What circuit makes the 1 kHz contact-check signal, and what reads it? | Open | `np_sw_ci_001:5249`; PD:1372 | Firmware / Safety HW | Hub safety circuit, stimulation output | Both | 3; 4 (S5) |
| `OI-FWHUB-55` | Move the firmware to the new main processor. | Open | PD:753 | Firmware | Pin map for the hub processor board | Both | 4 (S6) |
| `OI-FWHUB-56` | Which package of the main processor? | Open; four candidates left | PD:754 | Electrical | Hub processor board | Both | 3; 4 (S6) |
| `OI-FWHUB-58` | Confirm the processor's core supply and its 48 MHz crystal. | Open; the firmware halts until it is confirmed | PD:756 | Electrical | Hub processor board | Both | 3; 4 (S6) |
| `OI-FWHUB-62` | How is the storage chip connected: controller, pins and supply? | Open | PD:761 | Electrical | Hub processor board | Both | 4 (S6) |
| `OI-FWHUB-72` | Which processor revision to buy, and which chip faults need design work? | Open | PD:762 | Electrical, with Purchasing | Hub processor board | Both | 3; 4 (S6) |
| `OI-FWHUB-42` | What control on the helmet starts a session with no phone? | (2) decided 2026-12-01; (1) open | `np_fw_hub_001:3747`; PD:1325 | EE + ME + FW; the principal for (1) | Hub enclosure, or a helmet button | Both | Gate 2; 3; 6 (M6) |
| `OI-FWHUB-43` | Does the hub join a network, make its own, or both, and who holds the password? | Open, to the principal | `np_fw_hub_001:3749`; PD:1326 | The principal for (1) to (8); EE + FW + App | Hub radio and antenna | Both | Gate 2; 4 (S6) |
| `OI-FWHUB-44` | Support a wired network adapter on the USB-C port? | Open | `np_fw_hub_001:3750`; PD:1327 | EE + FW; the principal for (5) | Hub USB-C port | Both | Gate 2; 4 (S5, S6) |
| `OI-FWHUB-09` | Replace the power check that refuses every light session. | Open, BLOCKING | `np_fw_hub_001:3731`; PD:1316 | FW + EE Lead | Firmware; needs supply and heat limits | Both | 3 |
| `OI-FWHUB-11` | The main processor must command each cluster's enable, and does not. | Open | `np_fw_hub_001:3762`; CD:362 | FW + EE Lead | Hub processor, cluster board | Both | 3; 4 (S1, S6) |
| `OI-PWR-14` | Redo the power and heat budget for the new processor. | Open, not started | PD:768 | Electrical | Hub power, hub enclosure | Both | 3; 4 (S5) |
| `OI-PWRSRC-09` | From a 48 V supply the 24 V converter must step down, not up. | Open | `np_pwrsrc_001:1633`; neither log | EE | Hub power | T2 | 3; 4 (S5) |
| `OI-PWRSRC-10` | Is an ordinary certified charger safe enough for a device wired to a person? | Open, BLOCKING | `np_pwrsrc_001:1634`; PD:1033 | Regulatory + EE | Hub power, isolation | Both | Gate 2; 4 (S5) |
| `OI-PWRSRC-11` | How long must the hub hold power after the cable is pulled? | Open, BLOCKING | `np_pwrsrc_001:1635`; PD:1033 | Safety + EE | Hub power | Both | 3; 4 (S5) |
| `OI-PWRSRC-12` | Turn the heat limit into a number that the firmware can read. | Open, BLOCKING for `OI-PWRSRC-14` | `np_pwrsrc_001:1636`; PD:1033 | Firmware + Thermal | Firmware; hub sensors | Both | 7 |
| `OI-PWRSRC-18` | The USB-C power controller has no part and no parts-list line. | Open | `np_pwrsrc_001:1642`; neither log | EE + Finance | Hub power | Both | 3; 4 (S5) |
| `OI-PWRTH-06` | Put the corrected power table into the locked power section. | Open, to the principal | `np_pwr_therm_001:792`; PD:1260 | Principal | Hub power | Both | Gate 2; 3 |
| `OI-PWRTH-08` | Give the power-check formula its constants. | Open; waits on the film and the LEDs | `np_pwr_therm_001:794`; PD:1263 | FW + Thermal | Firmware; tile and shell heat | Both | 7 |
| `OI-HTOOL-01` | How is the hub fixed to the shell, and how do cables enter? | Open | `np_tool_hub_001:185`; PD:920 | — | Hub enclosure, shell rear | Both | 3; 6 (M6) |
| `OI-HTOOL-02` | What is the lace's diameter and smallest bend? | Open; a placeholder is in use | `np_tool_hub_001:186`; CD:120 | — | Hub enclosure, fit dial | Both | 3; 6 (M5, M6) |
| `OI-HTOOL-03` | What water rating does the hub need? | Open | `np_tool_hub_001:187`; neither log | — | Hub enclosure | Both | 3; 6 (M6) |
| `OI-HTOOL-04` | Does the fan and heatsink space match the final heat result? | Open, after `THERM-1b` | `np_tool_hub_001:188`; neither log | — | Hub enclosure | Both | 7 |
| `OI-HTOOL-05` | Does the port-cover tether reach in every position? | Open, BLOCKING for FAI-HTOOL-02 | `np_tool_hub_001:189`; neither log | — | Hub enclosure | Both | 6 (M6) |
| `OI-HTOOL-06` | Sign off the 11-point checklist before cutting the hub mould. | Open | `np_tool_hub_001:190`; PD:921 | — | Hub enclosure | Both | 8 |
| `OI-HTOOL-07` | Wait for the nasal probe's size, or take its dock out of the hub mould? | Open | `np_tool_hub_001:191`; PD:921 | ME + Systems | Hub enclosure, nasal dock | Both | 3; 6 (M6) |
| `OI-HTOOL-08` | Which ports does the hub have? | Open | `np_tool_hub_001:192`; PD:922 | — | Hub enclosure, hub board | Both | 3; 4 (S5); 6 (M6) |
| `OI-HTOOL-09` | Is the tether boss strong enough? Its size was copied from another feature. | Open | `np_tool_hub_001:193`; CD:355 | — | Hub enclosure | Both | 6 (M6) |
| `OI-HTOOL-10` | What force should the nasal dock hold and release with? | Open | `np_tool_hub_001:195`; neither log | HFE + ME | Hub enclosure | Both | 6 (M6) |
| `OI-PRIV-84` | How does the hub know that the ear clip is attached? | Open | PD:777 | EE + ME; Firmware; the principal for the interim rule | Clip connector, hub port | Both | Gate 2; 4 (S8) |
| `OI-RISK2-02` | Write the hazard analysis for the audio cup, nasal probe and ear clip. | Open; unblocked | `np_risk_002:611`; PD:1255 | Quality + Systems | Audio, nasal and clip boards | Both | 4 (S8) |
| `OI-FMEA-06` | Redo the light-dose failure analysis for the hex tiles. | Open | `np_fmea_001:519`; CD:207 | Quality Lead + Firmware | Safety basis for tile and cluster boards | Both | 4 (S1, S2) |

### 2.5 Accessories, both tiers

| ID | Question | Status | Evidence | Owner | Blocks | Tier | Phase |
|---|---|---|---|---|---|---|---|
| `OI-ART-09` | Bring six accessory specifications to a level that can be built and inspected. | Open | `np_art_001:283`; PD:1255 | Systems + ME + EE | All accessories | Both | 3; 4 (S8 to S12) |
| `OI-CHARGE-07` | Measure three electrode areas that the charge limit divides by. | Open | PD:1203 | Mechanical + Clinical | T1 pads, ear clip, neck pad | Both | 3; 4 (S5, S8) |
| `OI-AUDIOHW-03` | Can the audio cup mesh claim 40 dB of shielding? | Open | `np_hw_audio_001:1246`; PD:1255 | Systems + EMC | Audio cup | Both | 6 (M8) |
| `OI-AUDIOHW-04` | Which speaker drivers? The selection package is ready. | Amplifier place decided 2026-11-09; part open | `np_hw_audio_001:1247`; CD:560 | EE + Acoustic; the principal selects | Audio cup, hub audio stage | Both | Gate 2; 4 (S8); 6 (M8) |
| `OI-AUDIOHW-05` | What shape, clamping force and weight does the cup have? | Open | `np_hw_audio_001:1248`; PD:115 | ME | Audio cup, wing | Both | 3; 6 (M8) |
| `OI-AUDIOHW-06` | Which ear-pad and isolator materials are safe on skin? | Open | `np_hw_audio_001:1249`; PD:115 | ME + Quality | Audio cup | Both | 6 (M8) |
| `OI-AUDIOHW-07` | Which cable and connector join cup to hub? | Open | `np_hw_audio_001:1250`; neither log | EE + ME | Audio cup, hub port | Both | 3; 4 (S8) |
| `OI-AUDIOHW-09` | Which microphone sits in the cup, analogue or digital? | Open | `np_hw_audio_001:1252`; PD:115 | EE + Acoustic + EMC | Audio cup, hub audio stage | Both | 3; 4 (S8) |
| `OI-AUDIOHW-11` | Measure loudness against drive level. | Method decided 2026-11-09; measurement open | `np_hw_audio_001:1254`; CD:539 | EE + Acoustic | Audio stage limit | Both | 7 |
| `OI-AUDIOHW-13` | What limits the bone-conduction output? | Parts 2 and 3 decided; 1 and 4 open | `np_hw_audio_001:1256`; PD:1342 | Systems + Acoustic + FW | Hub audio stage | Both | 4 (S8) |
| `OI-AUDIOHW-14` | Specify the hub's audio output stage. | Open | `np_hw_audio_001:1257`; CD:941 | EE | Hub board | Both | 3; 4 (S6, S8) |
| `OI-AUDIOHW-15` | Try a magnetic bone vibrator beside the piezo one? | Open; the principal asked for the comparison 2026-11-12 | `np_hw_audio_001:1258`; CD:539 | EE + Acoustic | Audio cup, hub audio stage | Both | Gate 2; 4 (S8) |
| `OI-AUDIOHW-16` | Remove the retired 40 mm speaker size from other documents. | Open | `np_hw_audio_001:1259`; CD:561 | Systems + ME | Audio cup, lattice ear cut-out | Both | 3; 6 (M1, M8) |
| `OI-AUDIOHW-18` | Choose the tone pulse shape and the audio codec. | Open | `np_hw_audio_001:1261`; CD:839 | Firmware | Hub audio stage | Both | 3; 4 (S6, S8) |
| `OI-ACC-11` | Which vibration actuator gives 40 Hz, and where is its amplifier? | Narrowed 2026-12-08; bench shortlist set | `np_acc_priority_001:413`; PD:123 | EE + ME | Vibration pad, hub or pad board | Both | 3; 4 (S8) |
| `OI-HLIM-15` | What vibration limits apply to the pad? | Open; a set was proposed 2026-12-15 | `health-limits:114`; PD:1193 | Clinical + Systems, with the principal's decision | Vibration pad drive | Both | Gate 2; 4 (S8) |
| `OI-NASAL-02` | What light and heat limits apply inside the nose, and what senses them? | Open, BLOCKING | `np_hw_nasal_001:364`; PD:1090 | Clinical + Regulatory + Systems | Nasal probe, hub driver | Both | Gate 2; 4 (S8) |
| `OI-NASAL-03` | Can one light sensor measure dose through the sleeve? | Open | `np_hw_nasal_001:365`; CD:346 | EE + Optical | Nasal probe | Both | 3; 4 (S8) |
| `OI-NASAL-04` | Does the sleeve check its type only, or count its uses? | Open | `np_hw_nasal_001:366`; PD:1255 | Product + EE + Privacy | Nasal probe contacts | Both | 3; 4 (S8) |
| `OI-NASAL-05` | How strong is the depth stop? | Open | `np_hw_nasal_001:367`; neither log | ME | Nasal probe | Both | 6 (M8) |
| `OI-NASAL-06` | Which LEDs go in the probe? | Open | `np_hw_nasal_001:368`; CD:346 | EE + Optical | Nasal probe | Both | 3; 4 (S8) |
| `OI-NASAL-07` | Which cable and connector for the probe? | Open | `np_hw_nasal_001:369`; CD:346 | EE + ME | Nasal probe, hub port | Both | 3; 4 (S8) |
| `OI-NASAL-08` | How are the probe and its dock cleaned? | Open | `np_hw_nasal_001:370`; neither log | Quality + Product | Nasal probe, hub dock | Both | 6 (M6, M8) |
| `OI-NASAL-09` | Fix the four probe sizes that the hub dock is built around. | Open | `np_hw_nasal_001:371`; PD:921 | ME + Systems | Nasal probe, hub enclosure | Both | 3; 6 (M6, M8) |
| `OI-HLIM-05` | Set a dose and time limit for the nasal probe. | Open, with `OI-NASAL-02` | `health-limits:104`; PD:1181 | Clinical + Regulatory | Nasal probe | Both | 4 (S8) |
| `OI-VNSCLIP-02` | Measure the ear pad's contact area. | Open | `np_hw_vnsclip_001:314`; PD:1255 | ME + Clinical | Ear clip, charge limit | Both | 3; 4 (S8) |
| `OI-VNSCLIP-03` | What shape, force and ear sizes does the clip suit? | Open | `np_hw_vnsclip_001:315`; neither log | ME + HFE | Ear clip | Both | 6 (M8) |
| `OI-VNSCLIP-04` | What pulse widths may the ear clip use? | Open; 50 to 500 µs assumed | `np_hw_vnsclip_001:316`; PD:1175 | Clinical + FW | Ear clip driver | Both | 4 (S8) |
| `OI-VNSCLIP-05` | Which pulse sensor, and what light limit at the ear? | Open | `np_hw_vnsclip_001:317`; PD:777 | EE + Clinical | Ear clip | Both | 3; 4 (S8) |
| `OI-VNSCLIP-06` | Which six-wire connector, with a presence signal that a wearer cannot fake? | Open | `np_hw_vnsclip_001:318`; PD:777 | EE + ME | Ear clip, hub port | Both | 3; 4 (S8) |
| `OI-VNSCLIP-07` | What gel pad, and how long does it last? | Open | `np_hw_vnsclip_001:319`; CD:383 | ME + Quality | Ear clip | Both | 6 (M8) |
| `OI-VNSCLIP-09` | Is any current limit needed for the ear clip? 40 mA is a stop-gap. | Open; the old 2 mA limit was removed 2026-10-08 | PD:1199 | Clinical + Risk | Ear clip driver | Both | 3; 4 (S8) |
| `OI-RISK2-10` | Assess the risk of the 40 mA ear-clip ceiling. | Open | `np_risk_002:618`; neither log | Quality + Clinical + Risk | Ear clip driver | Both | 4 (S8) |
| `OI-BENCH-12` | Where is the goggle's magnetic sensor, and what magnet works it? | Open | `np_fw_bench_001:695`; neither log | ME + EE | Goggles | Both | 4 (S7); 6 (M7) |
| Lens OI-1 | Which supplier makes the clear conductive lens coating? | Open, BLOCKING | np_tool_lens_001.docx, open-items table; neither log | Supply Chain + Optical | Goggles | Both | 3; 6 (M7) |
| Lens OI-2 | Does the hard coat suit that coating? | Open | np_tool_lens_001.docx, open-items table; neither log | Supply Chain + Optical | Goggles | Both | 3; 6 (M7) |
| Lens OI-3 | Does the soft inner layer bond to the lens? | Open, BLOCKING for that layer | np_tool_lens_001.docx, open-items table; neither log | Process + Optical | Goggles | Both | 7 |
| Lens OI-4 | Draw the lens rim and arm together, with magnets and contacts. | Open | np_tool_lens_001.docx, open-items table; neither log | ME | Goggles | Both | 6 (M7) |
| Lens OI-5 | Do all three shades clip on, with magnets the right way round? | Open | np_tool_lens_001.docx, open-items table; neither log | ME | Goggles | Both | 6 (M7) |
| Lens OI-6 | Does the lens pass 82 % of 660 and 808 nm light? | Open | np_tool_lens_001.docx, open-items table; neither log | Optical | Goggles | Both | 7 |
| Lens OI-7 | Does the tinting lens change within 2 s? | Open | np_tool_lens_001.docx, open-items table; neither log | EE + Optical | Goggles | Both | 7 |
| Lens OI-10 | Does the tether hook clear the shades? | Open | np_tool_lens_001.docx, open-items table; neither log | ME | Goggles | Both | 6 (M7) |

### 2.6 T2 only

| ID | Question | Status | Evidence | Owner | Blocks | Tier | Phase |
|---|---|---|---|---|---|---|---|
| `OI-PWR-02` | Is 0.1 to 0.5 T enough for the protocols the coil must run? | Open, BLOCKING | `np_pwr_budget_001:494`; PD:1031 | — | Magnetic coil, T2 power | T2 | 3; 4 (S10) |
| `OI-PWR-04` | How is the magnetic coil powered? | Narrowed 2026-09-15 | `np_pwr_budget_001:496`; PD:1036 | ME + EE | Hub power, coil supply | T2 | 3; 4 (S5, S10) |
| `OI-PWRTH-01` | The magnetic coil has no way to shed 33 W. | Open, BLOCKING | `np_hw_tms_001:159`; PD:1122 | Thermal + ME + FW | Magnetic coil | T2 | 3; 4 (S10) |
| `OI-PWRTH-03` | Is the second Pro charger a spare, or the supply for the 1170 nm applicator? | Open, to the principal | `np_pwr_therm_001:789`; PD:1042 | Principal + Commercial | T2 power inlet | T2 | Gate 2; 3 |
| `OI-PWRTH-07` | Does the coil driver sit in the applicator or outside it? | Open | `np_pwr_therm_001:793`; PD:1042 | ME + EE | Magnetic coil | T2 | 3; 4 (S10) |
| `OI-PWRTH-09` | What is the coil's real shape? | Open | `np_pwr_therm_001:795`; PD:1255 | ME + Thermal | Magnetic coil | T2 | 3; 6 |
| `OI-TMS-01` | How heavy may the coil be? Weight and heat trade against each other. | Open | `np_hw_tms_001:288`; neither log | ME + Thermal | Magnetic coil, fit system | T2 | 3; 6 |
| `OI-TMS-02` | How loud is the coil, and what protects hearing? | Open | `np_hw_tms_001:289`; PD:1255 | Systems + Clinical | Magnetic coil | T2 | 4 (S10) |
| `OI-TMS-03` | Which clinical limits protect the patient from the coil? | Open | `np_hw_tms_001:290`; PD:1196 | Clinical + Regulatory + Safety | Magnetic coil controls | T2 | 4 (S10) |
| `OI-TMS-04` | Make a 1,600 V energy store on the head safe. | Open | `np_hw_tms_001:291`; PD:1255 | EE + Regulatory | Magnetic coil board | T2 | 3; 4 (S10) |
| `OI-TMS-05` | How is the coil placed and held over its window? | Open | `np_hw_tms_001:292`; neither log | ME + Clinical | Magnetic coil, outer bowl window | T2 | 3; 6 (M2) |
| `OI-TMS-06` | Which cable joins the coil to its supply? | Open | `np_hw_tms_001:293`; neither log | EE | Magnetic coil | T2 | 4 (S10) |
| `OI-TCAP-01` | Three cap limits cannot all be met on the same electrode. Which one changes? | Open | `np_hw_tcap_001:414`; PD:1185 | EE Lead + Clinical | T2 cap, 21-channel driver | T2 | 3; 4 (S9) |
| `OI-TCAP-03` | Which chips drive 21 channels? | Open | `np_hw_tcap_001:416`; PD:1246 | EE Lead | 21-channel driver | T2 | 3; 4 (S9) |
| `OI-TCAP-05` | The T2 cap has no shape, sizes or connector. | Open | `np_hw_tcap_001:418`; PD:1246 | Systems + ME | T2 cap | T2 | 3; 6 |
| `OI-TCAP-07` | Does T2 stimulation stop at 40 Hz or 100 Hz? | Open | `np_hw_tcap_001:420`; CD:239 | Systems | 21-channel driver | T2 | 3; 4 (S9) |
| `OI-TACSDRV-01` | Which board holds the 21-channel driver? | Open; recommendation written, not decided | `np_hw_tacsdrv_001:456`; PD:1246 | EE Lead + ME | Driver, hub or wiring node; boss contacts | T2 | 3; 4 (S4, S9) |
| `OI-TACSDRV-02` | What electrode resistance and drive voltage must it handle? | Open | `np_hw_tacsdrv_001:457`; PD:1246 | EE Lead + Clinical | 21-channel driver | T2 | 3; 4 (S9) |
| `OI-TACSDRV-04` | How much heat may the rear wiring node make? | Open, time-boxed before MECH-1 | `np_hw_tacsdrv_001:459`; PD:922 | Thermal + EE Lead | Wiring node, boss contacts | T2 | 3; 4 (S4); 7 |
| `OI-TACSDRV-05` | Do T2 electrodes use the shell wiring or the cap cable? | Open | `np_hw_tacsdrv_001:460`; PD:1246 | ME + EE Lead | Cluster board and wiring node | T2 | 3; 4 (S1, S4) |
| `OI-TACS-02` | Cost the step from 16 to 21 channels. | (i) channel count closed 2026-09-09; (ii) cost open | PD:1246 | EE Lead / Design Authority | 21-channel driver | T2 | 3 |
| `OI-CVNSHW-01` | Assign the four neck-cable wires. | Open | `np_hw_cvns_001:327`; PD:121 | EE | Neck module, hub port | T2 | 3; 4 (S11) |
| `OI-CVNSHW-02` | One neck driver with a side switch, or two drivers? | Open | `np_hw_cvns_001:328`; neither log | EE + Safety | Neck module driver | T2 | 3; 4 (S11) |
| `OI-CVNS-09` | One safety enable line for the neck module, or two? | Open; follows `OI-CVNSHW-02` | `np_fw_cvns_001:891`; CD:192 | Regulatory/Clinical + Embedded safety | Hub safety circuit | T2 | 3; 4 (S5, S11) |
| `OI-CVNSHW-03` | Must the ear clip be worn as the heart sensor, or does the neck module get its own? | Open | `np_hw_cvns_001:329`; PD:1255 | Systems + Regulatory + Quality | Neck module | T2 | 3; 4 (S11) |
| `OI-CVNSHW-04` | Measure the neck pad's contact area. | Open | `np_hw_cvns_001:330`; PD:1255 | ME + Clinical | Neck module | T2 | 3; 4 (S11) |
| `OI-CVNSHW-06` | What shape, weight and neck sizes? | Open | `np_hw_cvns_001:332`; PD:121 | ME + HFE | Neck module | T2 | 6 |
| `OI-CVNSHW-07` | Which neck gel pad? | Open | `np_hw_cvns_001:333`; CD:303 | ME + Quality | Neck module | T2 | 6 |
| `OI-CVNSHW-08` | Which neck connector? | Open | `np_hw_cvns_001:334`; neither log | EE + ME | Neck module, hub port | T2 | 3; 4 (S11) |
| `OI-RISK2-09` | Is the heart-rate cut-off right for neck stimulation? | Open | `np_risk_002:617`; CD:434 | Clinical + Quality Lead | Neck module safety circuit | T2 | 4 (S11) |
| `OI-HLIM-09` | Set a usable session limit for focused direct current. | Open | `health-limits:108`; PD:1185 | Clinical + EE | 21-channel driver | T2 | 4 (S9) |
| `OI-VNSCLIP-01` | Does wear on the ear pads spoil the T2 EEG reference? | Open | `np_hw_vnsclip_001:313`; PD:1255 | Clinical + EE | Ear clip, wiring node | T2 | 4 (S4, S8) |

### 2.7 Open, but not holding up a board, part or drawing

The reason is why each is left out of the tables above.

| ID | What is open | Why it does not hold up hardware | Evidence |
|---|---|---|---|
| `OI-ACC-04` | When is the ear foam worn out? | Consumable prompt. Its hardware half is the microphone, `OI-AUDIOHW-09` | PD:115 |
| `OI-ACC-05` | The mesh frame's wear measurement is not built. | Consumable prompt. A sense circuit would belong in the audio stage, `OI-AUDIOHW-14` | PD:118 |
| `OI-AUDIOHW-12` | Finish checking the hearing-limit sources. | Evidence check; the 85 dB limit is decided | `np_hw_audio_001:1255`; CD:560 |
| `OI-ART-12` | Check the artifact register against a parts list. | Register upkeep; possible only once a parts list exists | `np_art_001:291`; neither log |
| `OI-BIBPBM-01` | Check the light-limit constants against bought standards. | Evidence check; the design uses the present constants | `np_bib_pbmirr_001:257`; PD:1090 |
| `OI-BIBPBM-03` | Is 42 °C correctly credited to IEC 60601? | Citation check; the row says not to raise the value | `np_bib_pbmirr_001:259`; PD:1090 |
| `OI-CHARGE-09` | A lost ear or neck pad area falls back to 25 cm². | Safety firmware; no new wire found in the row | PD:1207 |
| `OI-EEGNET-24` | Where does the "which tile goes where" map live? | Data and app | `np_hw_eegnet_001:1738`; neither log |
| `OI-FMEA-09` | Three gaps in a built software control. | Firmware and risk scoring | PD:1211 |
| `OI-HEXTILE-08` | Restate the zone-ID debounce requirement. | Software document; the pin no longer exists on tiles | `np_hw_hextile_001:1548`; neither log |
| `OI-HTOOL-11` | The louvre limit cites the wrong basis. | Wording; the row calls the figure safe to cut | `np_tool_hub_001:196`; neither log |
| `OI-HUB-C06` | Key calibration to the tile, not the socket. | Software and calibration data; software half closed 2026-08-18 | `np_fw_pbm1064_001:423`; PD:1316 |
| `OI-HUB-C08` | Net the cluster cost against the old electronics. | Costing; waits on the LED choice | `np_hw_hub_001:1881`; PD:438 |
| `OI-HUB-C10` | Generate the socket-to-cluster table by script. | Data tooling | `np_hw_hub_001:1890`; neither log |
| `OI-HUB-C13` | Which cluster is each socket in, for service? | Data; blocked on the same table | `np_hw_hub_001:1883`; neither log |
| `OI-HUB-C24` | The capacitor-ageing estimate is not built. | Firmware and service data | `np_hw_hub_001:1893`; PD:860 |
| `OI-PWRSRC-02` | Find skin-injury dose data. | Clinical evidence for a check script | `np_pwrsrc_001:1626`; PD:1180 |
| `OI-PWRTH-02` | One study's conclusion depends on the heat film. | Document note; the hardware question is `OI-SINK-01` | `np_pwr_therm_001:788`; PD:1265 |
| `OI-PWRTH-04` | Do not sell charger size as capability. | Marketing wording | `np_pwr_therm_001:790`; PD:1265 |
| `OI-PWRTH-05` | Active shielding is off for much of a magnetic pulse train. | Claim wording; the gate itself is specified | `np_pwr_therm_001:791`; PD:1264 |
| `OI-RISK2-06` | Should a neck cut-off also stop the ear clip? | Clinical question; a one-line firmware change | `np_risk_002:614`; CD:335 |
| `OI-RISK2-07` | Test that saved cut-offs survive a safety-chip update. | Test for an update path that does not exist | `np_risk_002:615`; CD:392 |
| `OI-RISK2-11` | Assess the unlimited neck session length. | Risk scoring; firmware and protocol limit | `np_risk_002:619`; PD:1317 |
| `OI-RISK2-12` | Score back-to-back direct-current sessions. | Risk scoring | `np_risk_002:620`; PD:1198 |
| `OI-SHELL2-06` | How long does one bus sweep take? | Firmware timing, on the present bus design | `np_drv_shell_002:1912`; neither log |
| `OI-SHELL2-08` | Add cluster repair to the service tiers. | Service document | `np_drv_shell_002:1914`; neither log |
| `OI-SWCI-49` | Choose the safety chip's watchdog time. | Firmware constant, confirmed on the board | `np_sw_ci_001:5266`; CD:517 |
| `OI-TACSDRV-03` | Register the 21-channel driver. | Register upkeep, after `OI-TACSDRV-01` | `np_hw_tacsdrv_001:458`; neither log |
| `OI-TCAP-02` | A declared cap limit is not enforced in code. | Safety firmware, after `OI-TCAP-01` | `np_hw_tcap_001:415`; PD:1246 |
| `OI-TCAP-06` | The T2 cap was missing from the register. | NP-ART-001 now lists it as A17, so the owner can close this | `np_hw_tcap_001:419`; PD:1246 |
| `OI-GEOM-FMEA-02` | Move the layer failure modes into the risk register. | Risk-file upkeep | `np_fmea_geom_001:141`; neither log |
| `OI-HUB-SOCKET-01` | Send commands to one socket, not a zone. | Firmware; the row says that its safety-enable half was answered 2026-07-29 | `np_hex_zm_001:1575` |
| Lens OI-8 | Write the first-article checklist for the lens. | Inspection document | np_tool_lens_001.docx, open-items table; neither log |

### 2.8 Tests and gates named in the notes

These are not open items, but several rows above wait on them. None is recorded as passed.

| Gate | What it settles | Evidence |
|---|---|---|
| GATE-1 | Whether a rigid 40 mm tile seats on real heads | PD:912 |
| GATE-2 | Light coupling through hair, and the light sensor choice | PD:917 |
| MECH-1 | Shell cut. Six inputs must close first: `OI-THCOOL-06`, `OI-SHELL2-02`, `OI-TACSDRV-04`, `OI-UPG-05`, `OI-TSHELL2-02` and RISK-20 | PD:922; CD:387 |
| MECH-2 | Clamp geometry and force | PD:1279 |
| EMF-1, EMF-3 | Measured shielding | PD:1268 |
| REG-1 | Electrode sites registered to the tile map | PD:1104 |
| Clamp user study | Whether weak hands can work the clamp | PD:916 (GitHub issue 13) |
| RISK-20 | Rim finish confirmed by the supplier; BLOCKING | PD:913 |
| RISK-04 | Soft-layer supplier and 200-cycle test; BLOCKING | PD:914 |

EMF-2, SEAL-1 and BEZEL-1a and -1b are named in the notes but are in neither log.

## 3. Closed, superseded, drafted or not an item

### 3.1 Closed or superseded

| ID | Closed | What was decided | What remains | Evidence | Named in |
|---|---|---|---|---|---|
| `OI-ACC-13` | 2026-12-08 | The audio cup's bone element keeps the mastoid. The vibration pad moves to other skin. | Position on the wing: `OI-TSHELL2-09` | `np_acc_priority_001:415`; PD:125 | F |
| `OI-AUDIOHW-01` | 2026-11-09 | 85 dB SPL at the ear is the ceiling. No daily dose model. | Measurement: `OI-AUDIOHW-11` | `np_hw_audio_001:1244` | F |
| `OI-CONV-01` | 2026-09-25 | Enable polarity is settled in `HUB-REQ-C06`; the permit is named `PBM_CRANIAL_PERMIT`. | Circuit: `OI-HUB-C22` | `np_conv_001:676` | B, C, E |
| `OI-CVNSHW-05` | 2026-09-22 | Single use of the neck pad is a performance guarantee and is not enforced. | None | `np_hw_cvns_001:331` | F |
| `OI-EEGNET-19` | 2026-09-23 | Each T1-B tile has one recording and one dual-use electrode; the socket has 20 contacts. | Pod position, with `OI-HEXTILE-05` | `np_hw_eegnet_001:1734` | E |
| `OI-EEGNET-25` | Rev 6 | The pod-pattern calculation is done; the best pattern does not rescue placement. | Real-site fit: `OI-EEGNET-27` | `np_hw_eegnet_001:1739` | E |
| `OI-EMCCAV-03` | 2026-09-23 | Its condition moved: a 24 V converter inside the helmet needs two analyses redone. | `OI-HUB-C19` | `np_emc_cav_001:1358` | A, C |
| `OI-HEXTILE-07` | 2026-09-28 | The tile chip's registers, identity and power states are specified in NP-FW-HEXTILE-001. | Temperature input: `OI-FWTILE-01` | `np_hw_hextile_001:1547` | B, G2 |
| `OI-HEXTILE-13` | 2026-08-16 | One cranial light enable, not one per cluster. | None | `np_hw_hextile_001:1551` | B, C |
| `OI-HEXTILE-14` | 2026-08-16 | 18 cluster connectors fitted, 20 provided. | 12-to-11 conductor question: `OI-HUB-C25` | `np_hw_hextile_001:1552` | A, B, C |
| `OI-HEXTILE-16` | 2026-08-11 | One name per conductor; pin 18 is `ELEC_SHLD`. | None | `np_hw_hextile_001:1556` | B |
| `OI-HEXTILE-17` | 2026-08-11 | `SEAT#` and `ALERT#` are the final names. | None | `np_hw_hextile_001:1557` | B |
| `OI-HEXTILE-23` | 2026-09-24 | LED current is regulated, not set by a resistor (D-9). | Parts: `OI-HEXTILE-24` | `np_hw_hextile_001:1562` | B |
| `OI-HEXTILE-32` | 2026-09-29 | The average light limit is the weighted sum alone (D-10). | Limiter: `OI-HEXTILE-30`; constants: `OI-BIBPBM-01` | `np_hw_hextile_001:1572` | B |
| `OI-HUB-C01` | 2026-07-30 | Written twice; both interface documents merged. Superseded by `OI-HUB-C17`. | `OI-HUB-C17` | `np_hw_hub_001:1870` | A |
| `OI-HUB-C07` | 2026-08-16 | One all-or-nothing cranial enable is acceptable. | None | `np_hw_hub_001:1876` | A, C |
| `OI-HUB-C09` | 2026-07-30 | One cluster board design of capacity 8 serves every cluster. | MECH-2 verifies | `np_hw_hub_001:1882` | A |
| `OI-HUB-C14` | 2026-07-29 | The old lobe-based firmware path is removed. | None | `np_hw_hub_001:1889` | A |
| `OI-HUB-C16` | 2026-07-30 | EEG goes through a switch on each cluster to converters at the rear wiring node. | Confirmation: `OI-SHELL2-10`; T2 routing: `OI-TACSDRV-05` | `np_hw_hub_001:1888` | A, E, F |
| `OI-HUB-C18` | 2026-08-11 | The shell document's power figures were redone at 24 V. | Wire size: `OI-SHELL2-05` | `np_hw_hub_001:1885` | A, C |
| `OI-MMSOCK-01` | 2026-09-23 | T1 stimulation uses ordinary pads outside the tile lattice. | Pad hardware: `OI-MMSOCK-11` | `np_fw_mmsock_001:667`; PD:898 | B, E, F |
| `OI-MMSOCK-12` | 2026-12-11 | The 20-contact change is written into the owning documents. | Socket tooling: `OI-SHELL2-09` (i) | `np_fw_mmsock_001:678`; PD:902 | B, C, D, E |
| `OI-NASAL-01` | 2026-09-23 | The hub dock is recorded as gated on the probe. | `OI-NASAL-09` | `np_hw_nasal_001:363` | F |
| `OI-NVRAM-04` | 2026-09-27 | No pre-break time is needed. | Contact order: `OI-HEXTILE-28` | `np_fw_nvram_001:2466` | B |
| `OI-RISK2-05` | 2026-09-25 | An independent watchdog and a stale-heartbeat cut-off were built. | Watchdog time: `OI-SWCI-49`; update test: `OI-RISK2-07` | `np_risk_002:613` | A, C, G2 |
| `OI-RISK4-01` | 2026-09-25 | Polarity adopted, as for `OI-CONV-01`. | `OI-HUB-C22` | `np_risk_004:382` | A, C |
| `OI-RISK4-06` | 2026-09-25 | The safety chip must read back the permit, and can cut the 24 V feed (`VAULT_FEED_EN`). | `OI-HUB-C23` | `np_risk_004:387` | A, C |
| `OI-SESPWR-03` | 2026-10-04 | Zero frequency with a duty below 100 % is an error. | None | `np_ses_pwr_001:252` | B |
| `OI-SHELL2-01` | 2026-08-11 | The tile supply is 24 V, not 12 V. | None | `np_drv_shell_002:1907` | A, B, C, E |
| `OI-TACSDRV-06` | 2026-09-23 | T1 to T2 is a new unit; tiles carry over. | None | `np_hw_tacsdrv_001:461`; PD:1247 | F |
| `OI-TSHELL2-03` | 2026-12-08 | The blanking plug and the temporal wing now have artifact rows. | Specifications still owed, see section 5 | `np_tool_shell_002:474` | D |
| `OI-TSHELL2-08` | 2026-11-23 | The HOPE trial missed its main endpoint; the boss stays and is marked inactive. | None | `np_tool_shell_002:479` | D |
| `OI-TSHELL2-10` | 2026-12-09 | A blanking plug counts as seated; a cluster gets 24 V only when every socket is filled. | Build: `OI-SHELL2-15` | `np_tool_shell_002:481`; PD:128 | C, F |
| Lens OI-9 | 2026-05-10 | The lens assembly is a tracked item, G2-13. | None | np_tool_lens_001.docx, open-items table | D |

Partly closed items stay in section 2, and their status says which part is open.

### 3.2 Drafted, never merged

Three items were **drafted, not raised**. None is on `main`, so they have no item ID and are cited by their finding number in note G1 §7. **Update, 2026-12-27:** all three are now raised: G1-01 is `OI-SHELL2-16`, G1-02 is `OI-SINK-11` and G1-06 is `OI-SINK-12`.

| G1 finding | Finding | What it would block |
|---|---|---|
| G1-01 | How the shield, the EEG bias output and system ground connect. Must be answered before `OI-FWHUB-73` | Bias circuit, latch contacts, boss pins |
| G1-02 | The heat film named in the documents does not meet its own conductivity requirement | Film choice |
| G1-06 | The heat via has no mass budget, no joint that comes apart, and no way through the shield | Via, socket, both bowls |

**The drafts look lost.** The branch `claude/emf-thermal-open-items` points at a commit already on `main` and has none of its own. Its working folder no longer exists. A search of `docs/` in every local branch's history, the stashes and the remaining worktrees, and of the shared notes folder, found nothing. Note G1 (§3.4, §5.2, §5.3, §7 and §8) still holds the findings, so they can be drafted again.

`OI-SWCI-58` and `OI-HUB-C25` did merge on 2026-12-25 and are in section 2.4.

### 3.3 Labels that are not items

The notes cite these 8 labels, but no document in `docs/` gives them a row. They are counted neither as open nor as closed.

| Label | What it refers to | Why it is not an item | Evidence |
|---|---|---|---|
| `OI-AUDIO-08` | The mesh impedance function is a stub. | Firmware stub, cited in both logs, with no row of its own | PD:114 |
| `OI-INS-01` | Sleeve authentication function | Firmware stub label, not a register item; hardware half is `OI-NASAL-04` | neither log |
| `OI-INS-02` | Nasal driver function | Firmware stub label, not a register item | neither log |
| `OI-INS-03` | Nasal driver function | Firmware stub label, not a register item | neither log |
| `OI-INS-04` | Nasal driver function | Firmware stub label, not a register item | neither log |
| `OI-INS-05` | Nasal driver function | Firmware stub label, not a register item | neither log |
| `OI-LED-03` | Old LED label cited inside `OI-HEXTILE-02` | No row of its own; covered by `OI-HEXTILE-02` | CD:297 |
| `OI-LED-05` | Old LED label cited inside `OI-HEXTILE-02` | No row of its own; covered by `OI-HEXTILE-02` | PD:460 |

## 4. Open in the notes, but in neither log

These 81 items are open in their own document, and neither `pending-decisions.md` nor `completed-decisions.md` mentions them. The tables in section 2 give each one's line.

| Area | Items |
|---|---|
| `ART` | `OI-ART-12` |
| `AUDIOHW` | `OI-AUDIOHW-07` |
| `BENCH` | `OI-BENCH-12` |
| `CVNSHW` | `OI-CVNSHW-02`, `OI-CVNSHW-08` |
| `EEGNET` | `OI-EEGNET-04`, `OI-EEGNET-06`, `OI-EEGNET-08`, `OI-EEGNET-10`, `OI-EEGNET-15`, `OI-EEGNET-16`, `OI-EEGNET-17`, `OI-EEGNET-21`, `OI-EEGNET-22`, `OI-EEGNET-23`, `OI-EEGNET-24`, `OI-EEGNET-26`, `OI-EEGNET-27`, `OI-EEGNET-28` |
| `EMCCAV` | `OI-EMCCAV-16`, `OI-EMCCAV-18` |
| `FWTILE` | `OI-FWTILE-02`, `OI-FWTILE-04` |
| `HEXTILE` | `OI-HEXTILE-03`, `OI-HEXTILE-04`, `OI-HEXTILE-08`, `OI-HEXTILE-11`, `OI-HEXTILE-12`, `OI-HEXTILE-27` |
| `HFE2` | `OI-HFE2-10` |
| `HTOOL` | `OI-HTOOL-03`, `OI-HTOOL-04`, `OI-HTOOL-05`, `OI-HTOOL-10`, `OI-HTOOL-11` |
| `HUB-C` | `OI-HUB-C02`, `OI-HUB-C03`, `OI-HUB-C04`, `OI-HUB-C10`, `OI-HUB-C11`, `OI-HUB-C12`, `OI-HUB-C13` |
| `NASAL` | `OI-NASAL-05`, `OI-NASAL-08` |
| `PWRSRC` | `OI-PWRSRC-09`, `OI-PWRSRC-18` |
| `RISK2` | `OI-RISK2-10` |
| `RISK3` | `OI-RISK3-01`, `OI-RISK3-02`, `OI-RISK3-03` |
| `RISK4` | `OI-RISK4-02`, `OI-RISK4-04` |
| `SHELL2` | `OI-SHELL2-06`, `OI-SHELL2-07`, `OI-SHELL2-08`, `OI-SHELL2-10` |
| `SINK` | `OI-SINK-08` |
| `SWCI` | `OI-SWCI-29` |
| `TACSDRV` | `OI-TACSDRV-03` |
| `THBOWL` | `OI-THBOWL-04` |
| `THCOOL` | `OI-THCOOL-05` |
| `THEX` | `OI-THEX-01`, `OI-THEX-03`, `OI-THEX-04`, `OI-THEX-05` |
| `TMS` | `OI-TMS-01`, `OI-TMS-05`, `OI-TMS-06` |
| `TSHELL2` | `OI-TSHELL2-06` |
| `VNSCLIP` | `OI-VNSCLIP-03` |
| `GEOM-FMEA` | `OI-GEOM-FMEA-01`, `OI-GEOM-FMEA-02` |
| Lens tooling | OI-1 to OI-8 and OI-10 of NP-TOOL-LENS-001. The number "OI-10" appears once in PD:924, for a finished hook task |

## 5. Findings with no item, or only part of one

I searched every open-item row in `docs/` by subject, not by ID. "None found" means that no row covers the subject. It does not prove that no document mentions it.

### 5.1 No item found

| # | Finding | Where it is noted | Blocks | Phase |
|---|---|---|---|---|
| 1 | 80 tiles of 40 mm need 1,108.5 cm². The inner face measures about 760 cm², room for at most 54. The documents' 1,370 cm² has no traceable source | `surface-report.md` §6; `np_hex_zm_001:410`; `np_helmet_geom_001:50` | Tile count, every shell part, cluster board count | Gate 1 |
| 2 | One shell does not meet the 75 % fit target once the gaps at the sides must close (26 % of adults, calculated) | Plan, "Head fit" | Shell size, fit system | Gate 1 |
| 3 | The inside length has not been measured with calipers. If it is 10 mm shorter than the scan, only about half of US Army men get in | Plan, "Head fit" | Shell size | Gate 1 |
| 4 | No weight or balance limit exists for the whole helmet. Single accessories have their own items | `cad/CAD_PARTS_LIST.md` L-10d; note D §5.2 | Shell, hub, fit system | 3; 6 |
| 5 | Pods travel ±12 mm, but the head-size spread needs 15.9 mm | `np_hw_eegnet_001:246` | Electrode concept, tile T1-B | Gate 1 |
| 6 | The two socket tables number contacts differently. `ELEC` is 13 in the shell document and 17 in the tile document | `np_drv_shell_002:764`; `np_hw_hextile_001:911` | Socket, tile and cluster boards | 3; 4 (S1, S2) |
| 7 | Mating life is 500 or 1,000 cycles, and gold is 0.5 or 0.8 µm, depending on the line read | `np_drv_shell_002:784`, `:1872`, `:1873` | Socket, tile pads | 3 |
| 8 | No contact pad diameter, edge clearance or insulation distance at 24 V | Note B §9.2 | Tile and socket boards | 3; 5 |
| 9 | No thickness, height limit or joining method for the tile's rigid board. Several items name it as something they block, and none owns its shape | Note B §9.2 | Tile board and housing | 3; 6 (M3) |
| 10 | No static-discharge or surge protection for the electrode lines | Note C §9; note E §9.3 | Wiring node, hub board | 4 (S4, S5) |
| 11 | No drive voltage for the T1 stimulation or ear-clip outputs. `OI-TACSDRV-02` covers T2 only | Note A §9 | Hub stimulation circuit | 3; 4 (S5) |
| 12 | One rule wants a guard plane over the electrode lanes. Another forbids adding metal there without requalifying the field sensors | `np_drv_shell_002:1652`, `:1731` | Wiring and inner bowl boards | 3; 5 |
| 13 | Nothing says what the cable shield conductor `SHLD` connects to at the far end | Note E §9.2 | Cluster tail, wiring node | 4 (S1, S4) |
| 14 | `ALERT#`: one line per cluster or one combined line, and no route to the safety chip | Note C §9 | Cluster board, hub board | 3; 4 (S1, S5) |
| 15 | No I2C address map | Note C §9 | Cluster and hub boards | 4 (S1, S6) |
| 16 | No outline, mounting holes or height limit for the hub board | Note A §9 | Hub board and enclosure | 3; 6 (M6) |
| 17 | No goggle LED driver part or circuit, and no drawing of how the goggles mount on the helmet | Note A §9; note F | Goggles | 3; 4 (S7) |
| 18 | No fan part, voltage or connector. `OI-HTOOL-04` covers the space only | Note A §9 | Hub board and enclosure | 3; 6 (M6) |
| 19 | The documents' heat chain includes a 70 °C cut-out, but no board carries one | `np_hw_hextile_001:282` | Tile or cluster board | 4 (S1, S2) |
| 20 | No test or programming contacts beyond two pins on the safety chip | Note A §9 | All boards | 4; 5 |

### 5.2 An item covers part of it

| # | Finding | Item, and what it leaves out |
|---|---|---|
| 21 | The safety file requires a skin-facing temperature sensor on each tile (`np_dt_001:183`) | `OI-FAN-02` and `OI-GEOM-FMEA-01` ask if it can be done. Neither gives it a part, a circuit or a socket contact |
| 22 | The rear wiring node has no specification | `OI-TACSDRV-03` says it is missing from the artifact register, and `OI-TACSDRV-04` covers its heat. Outline, connectors and supply rails have no item |
| 23 | Patient isolation and leakage are not designed | `OI-PWRSRC-10` asks if the charger is an adequate barrier. Leakage limits have no item |
| 24 | How the gold tile contacts are cleaned | `OI-IFU-09` covers parts that touch the person, not the contacts (`cad/CAD_PARTS_LIST.md` L-10e) |
| 25 | The blanking plug and the temporal wing have no specification | The closed `OI-TSHELL2-03` records this. `OI-SHELL2-15` and `OI-TSHELL2-06`, `-07` and `-09` cover single features |

### 5.3 The notes found no item, but one exists

| Finding | Item |
|---|---|
| T1 has eight EEG channels, and the seizure detector needs a ninth site, Oz | `OI-FWHUB-34` (`np_fw_hub_001:3736`), open |
| 24 V next to an electrode contact on tile T1-B needs an insulation rule | `OI-MMSOCK-07` (`np_fw_mmsock_001:673`), open |
| The cluster board has no stated outline | `OI-EMCCAV-14` (`np_emc_cav_001:1367`), open |
| Losing USB-C power, or swapping supplies, during a session | `OI-PWR-13` (`np_pwr_budget_001:504`), open, with `OI-PWRSRC-11` |
| How many 1170 nm tiles a T2 helmet carries, and how they are driven | `OI-COST-03` (`np_cost_001:389`) and `OI-PBM-07` (`np_fw_pbm1064_001:418`), open |

## 6. Decisions waiting on the principal

### 6.1 Gate 1: fit, shell and electrodes

1. **How many tiles, and how big?** (no item; `OI-COST-01`, `UC-050`) 80 tiles do not fit the inner face, and no decision says how many each model needs. **Options:** fewer tiles, smaller tiles, a mix of sizes, or a larger shell. Answer this first, because every other shell choice depends on it.
2. **One shell size or two?** (no item) One size is a locked decision in CLAUDE.md §4.4, and the present shell misses the 75 % target once the tiles must sit close. **Options:** keep one size, reshape it (about 4 % longer and 6 % narrower tested best), or make two sizes and reopen the locked decision.
3. **What holds the electrodes on the scalp?** (`OI-EEGNET-01`, plan decisions 5 and 7) The hard shell can carry them in tiles, or a soft net can sit inside it. **Options in the row:** the net carries EEG only; the net carries EEG and stimulation; or the net carries EEG and stimulation leaves T1. The last would change two locked modalities.
4. **Accept the smaller outer shell?** (`OI-SINK-10`) Removing the absorber moved the whole bowl 3 mm inward. That costs about 0.2 K at the scalp. **Options:** accept it, keep the original outside with a thicker and heavier bowl, or, as note G1 adds, wait for the bench test `THERM-1b`. Note G1 recommends accepting it.
5. **Which electrode tiles?** (`OI-EEGNET-21`, `OI-EEGNET-23`) This matters only if tiles carry electrodes. **Options:** several tiles with different pod counts, one universal tile with a selector, and with either of them an electrode-only tile.
6. **One inner shield or 80 seals?** (`OI-EEGNET-10`) A single clear shield was dropped only because electrodes had to touch skin through it. If the net carries the electrodes, that reason goes. **Options:** keep separate windows and seals, or study the single shield.
7. **Keep active field cancellation?** (`OI-BIBEMF-05`) It needs coils, field sensors, a driver and calibration, and it restricts the heat film. **Options:** keep it, or drop it and rely on the passive layers. Its benefit has never been measured. The plan does not list this for Gate 1, but the outer bowl carries the coils.

### 6.2 Gate 2: parts and interfaces

1. **How is light dose measured, and in how many tiles?** (`OI-HEXTILE-06`) **Options:** fill fewer sockets, fit a silicon light sensor on tile T1-A, or share one sensor per cluster. The row warns that the last two give up some dose measurement. Decide it with `OI-HEXTILE-26`, because the present sensor may not see these wavelengths at all.
2. **How does the safety permit reach the cluster boards?** (`OI-HUB-C25`) **Answered 2026-12-26 (the principal): option A.** As read: the cable has no spare wire. **Options in the row:** (A) a 13th conductor in every cluster cable; (B) one shared permit wire outside those cables; (C) the permit takes the existing wire and the hub's own command goes another way; (D) the hub combines both signals and sends one result. D changes `HUB-REQ-C06`, so it needs you.
3. **Which EEG chip?** (`OI-EEGNET-29`) The chip has one maker, and nobody knows how long it will be made. **Options:** keep it with a stock plan, change it, or put the converter on its own small board so that a later change stays small. Two written enquiries to makers come first.
4. **What starts a session with no phone?** (`OI-FWHUB-42` part 1) **Options:** the hub's existing rear switch, where a press runs and a hold pairs, or a new button on the helmet.
5. **How does Wi-Fi work?** (`OI-FWHUB-43`) **First option:** the hub joins a network, makes its own, or does both. Seven smaller questions follow, on discovery, passwords, reach, encryption and radio noise.
6. **Support wired networks?** (`OI-FWHUB-44` part 5) An adapter needs the hub to act as a USB host while it is being charged. **Options for the port:** an adapter that passes power through, or a second port.
7. **Which speaker drivers and bone vibrator?** (`OI-AUDIOHW-04`, `OI-AUDIOHW-15`) The speaker selection package is ready. **Options for the vibrator:** after both types are measured, keep the piezo type, change to a magnetic type, or limit which tones use the bone path.
8. **Correct the locked power table?** (`OI-PWRTH-06`) The locked section gives a T2 peak of 70 to 74 W. The power study finds that the magnetic coil's supply alone needs 176 W. **Options:** apply the corrected table, or leave the section and carry the conflict.
9. **What is the second Pro charger for?** (`OI-PWRTH-03`, T2) **Options:** a spare, or the supply for the 1170 nm applicator.
10. **What may the hub assume about the ear clip until its connector can prove it is attached?** (`OI-PRIV-84`) The final signal is a connector choice, `OI-VNSCLIP-06`. The interim rule is yours.
11. **What limits apply to the vibration pad?** (`OI-HLIM-15`) A full set was proposed on 2026-12-15 and waits for Clinical, Systems and you. **Options:** accept the set, change it, or hold the pad.

`OI-UPG-05` comes back to you only if the coil window turns out to be a mould feature.

Three plan decisions have no item and are needed from Phase 4: Python for the design tools (2), installing the tools (3), and marked provisional values for open choices (4).

## 7. Records that conflict

| # | Item | One record says | Another says | Effect |
|---|---|---|---|---|
| 1 | `OI-HUB-C17` (c) | Open, waiting on heat work (`np_hw_hub_001:1884`) | Resolved 2026-08-11: the light-sensor amplifier stays on the controller (`np_drv_shell_002:474`; `OI-HEXTILE-15`) | Decides tile and cluster schematics. Design to the later record; the hub row needs updating |
| 2 | `OI-ART-11` | A larger pad under-reports charge density (`np_art_001:146`, `:290`) | The danger is a declared area larger than the real pad (`np_fmea_001:256`) | **Safety.** Density is charge divided by area, so a pad smaller than the constant is the unsafe case. NP-ART-001 looks reversed. Settle it before the pad gets a tolerance |
| 3 | `OI-THCOOL-06` | Closed 2026-08-30 (`np_bib_emf_001:56`, `:315`) | Reopened 2026-09-20 and BLOCKING (`np_therm_cool_001:1492`). The first document's own table also says BLOCKING (`:501`) | Treat it as open. It holds up the rear boss |
| 4 | `OI-HEXTILE-01` | 1.0 mm is the bezel height, so it settles no width (`np_hw_hextile_001:1541`) | Choosing 1.0 mm over 2.5 mm raises the light-emitting area 14.5 % (`np_drv_shell_002:622`) | The width is still open. Do not use 1.0 mm as a width |
| 5 | `OI-HEXTILE-24` (d) | The limiter allows 50 % on-time at most (`np_hw_hextile_001:1563`) | It must bound average light and allow any on-time (`OI-HEXTILE-30`, `:1570`) | Design to `OI-HEXTILE-30` |
| 6 | `OI-HUB-C25` | `SAFE_EN[n]` comes straight from the safety chip (`np_drv_shell_002` §3 and §5.2, as the item's row cites them) | The main processor commands it (`HUB-REQ-C05`; `np_hw_hub_001:1894`) | Corrected 2026-12-26 when the item closed: the hub commands it |
| 7 | `OI-HEXTILE-09` | Blocked on `OI-SESPWR-03` (`np_hw_hextile_001:1549`) | `OI-SESPWR-03` closed 2026-10-04 (`np_ses_pwr_001:252`; CD:444) | That reason for waiting is gone |
| 8 | `OI-RISK2-05` | No watchdog exists (`np_risk_004:300`) | Built 2026-09-25 (`np_risk_002:613`; CD:392) | Note C repeats the older text |
| 9 | `OI-HEXTILE-11` | The EEG contact is pin 13 (`np_hw_hextile_001:1558`) | `ELEC` is pin 17 (`np_hw_hextile_001:911`) | Test pin 17. See also finding 6 in section 5 |
| 10 | `OI-NASAL-01` | Still a live blocker for the nasal probe (`np_art_001:108`, `:240`) | Closed 2026-09-23, carried by `OI-NASAL-09` | Use `OI-NASAL-09` |
| 11 | `OI-HUB-C16` | Closed; the stimulation current rating of the shared switch moved to the shell document (`np_hw_hub_001:1888`) | That rating is unresolved (PD:1246) | The item is closed, but the rating is still open. No item found owns it |
| 12 | `OI-TCAP-07` | T2 stimulation stops at 40 Hz (CLAUDE.md §3) | Up to 100 Hz is accepted (NP-NPPS-REF-001 §4.12, as `np_hw_tcap_001:420` cites it) | Sets the 21-channel driver's bandwidth |
| 13 | `OI-TACSDRV-05` | Shell wiring is sized for 21 T2 electrodes (`np_drv_shell_002` §3.5) | T2 electrodes use the cap cable (`np_hw_tcap_001` §5) | Sets the wiring node's channel count |
| 14 | `OI-PWRTH-06` | T2 peak is 70 to 74 W (CLAUDE.md §4.5) | The magnetic coil's supply needs 176 W (`np_pwr_therm_001:84`) | T2 power inlet |
| 15 | `OI-SHELL2-09` (iii) | The cluster clamp section prices 12 boards | 18 boards are used (`np_drv_shell_002:1915`) | Use 18 |

`OI-TCAP-06` can probably be closed: it says that the T2 cap is missing from the artifact register, and NP-ART-001 now lists it as A17. That is for its owner to do.

## 8. Hand recheck

I read each of these 31 items' own rows in full at the pinned commit and compared them with the tables above:

`OI-HUB-C17`, `OI-THCOOL-06`, `OI-HUB-C16`, `OI-EMCCAV-03`, `OI-HEXTILE-07`, `OI-RISK2-05`, `OI-SHELL2-09`, `OI-HEXTILE-26`, `OI-HEXTILE-20`, `OI-HEXTILE-24`, `OI-HEXTILE-30`, `OI-HEXTILE-01`, `OI-SHELL2-03`, `OI-UPG-05`, `OI-HEXTILE-14`, `OI-HUB-C25`, `OI-SWCI-58`, `OI-PWRSRC-10`, `OI-PWRSRC-11`, `OI-ART-11`, `OI-TCAP-07`, `OI-TACSDRV-05`, `OI-HUB-C19`, `OI-MMSOCK-09`, `OI-NASAL-02`, `OI-TSHELL2-02`, `OI-THCOOL-21`, `OI-TSHELL2-03`, `OI-SESPWR-03`, `OI-HEXTILE-09`, `OI-AUDIOHW-15`.

**Result:** every open or closed status held. Four details were wrong or thin, and are corrected:

- `OI-HEXTILE-01` had been written as a clash between two widths. Its row says that the 1.0 mm is a height.
- `OI-HEXTILE-30` had been listed as a conflict over the light limit. Its row already carries the newer figure, so it was removed from section 7.
- `OI-HUB-C25` now shows the four options in its row.
- `OI-HUB-C20`'s pin count leaves out the six contact-check inputs, as the `OI-SWCI-58` row says.

A script also checked that every ID appears in exactly one table, and that every evidence line exists at the pinned commit and names the item.
