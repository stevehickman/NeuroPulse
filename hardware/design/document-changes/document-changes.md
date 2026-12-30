# What the new helmet design changes in the project's documents

**Status:** list for the principal to review, 2026-12-30. **No controlled document has been edited.** All rows are in [document-changes.csv](document-changes.csv). Figures of the new design are calculated, not measured.

## 1. On one page

**The list has 669 rows in 119 files.** Each row is one clause that a decision touches. 53 rows say "no change": they are there so that nobody alters them by analogy. **No safety limit changes anywhere.**

**Settled 2026-12-30: the repository stays public and the changes may be filed.** When this list was written the reason to wait was: The repository is public (checked today), and you decided on 2026-12-26 that new design files stay unpublished until it is private. A pull request on any of these documents would publish the design.

**Once that is settled, 108 rows can go in at once.** They do three things:

1. They mark the old decisions as replaced: the 40 mm domed module, 80 sockets, two bowls, group clamps.
2. They put 1064 nm on hold and take the 1170 nm laser out of the sockets.
3. They move each module's light calibration into the module.

"Mark" means a dated note beside the old text. Old text stays readable, and the two-bowl design stays as the fallback you kept.

**508 rows must wait** for a test, a review or a decision of yours.

**Five findings that matter most**

- **The access promise is broken on paper.** Two design inputs (DI-USE-02 and DI-PERF-24) promise that taking a module out needs at most 1 N, for people with Parkinson's or after a stroke. The new tool needs a push of 33 N, 45 N if friction is higher, and pressing a module home needs 17 N, 25 at worst ([easy-swap.md](../helmet45/easy-swap/easy-swap.md), which also says how a lever tool could lower both). HFE and Safety must set a new figure. The rows do not loosen it.
- **The latch interlock has nothing to watch.** Today no stimulation is allowed unless four latches report closed. One shell has no latches. The rows leave the rule in force until Safety decides (D39).
- **A decided contact order gets weaker.** The rule that the seat contact touches last was set by pin height. The new design sets that pad back by 0.15 mm. At the worst sizes it touches 0.10 mm too early. This needs Safety.
- **The Pro models no longer fit.** The cost model gives them 42 modules. The helmet has 31 sockets. Home Standard is costed at 30, and the design's standard fit is 16.
- **The owner text is already wrong.** IFU-25 tells people to use an eject lever that was retired in July.

## 2. Questions only you can answer

**Answered 2026-12-30: all recommendations accepted** ([PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8). Rows marked "principal" for questions 2 to 7 no longer wait for that. Those on the EEG net and on the three protocols now wait for Clinical.

| # | Question | My recommendation |
|---|---|---|
| 1 | May these changes be filed while the repository is public? | It was: no, make it private first. **Answered: the repository stays public,** so packages 1 to 5 can be filed |
| 2 | Is the standard fit 16 modules? Your last recorded word is "Keep 20 as standard", for 34 sockets | **Yes, 16.** They serve the same ten protocols by calculation. Then also say what Home Lite and the two Pro models hold |
| 3 | Is the EEG-only net now the decision? It was taken as a working assumption that does not close `OI-EEGNET-01` | **Yes, with Clinical's agreement.** 44 rows wait for it. It also moves all home current stimulation to pads, which changes part of your decision P-1 |
| 4 | Do the storage chip (D28) and the main processor sit on the head? And is the cable between head and off-head unit encrypted (D29)? Your decision of 2026-12-26 put storage off the head | **Yes to all.** User data then stays in the helmet, and CLAUDE.md §23 asks for encryption on every path |
| 5 | What happens to the two 1064 nm protocols, and to Vascular Baseline, which is refused at any temperature (D26)? | **Take them out of the shipped library but keep the files.** Clinical decides with you. Do not dim any protocol |
| 6 | Does "one size fits 52 to 62 cm" go now? | **Not yet.** Mark it unproven now, and replace it when people have worn the trial shell |
| 7 | Does the new socket map come in as helmet version 2? | **Yes.** The software already supports versions, and the zone file forbids editing version 1 |

## 3. Proposed order: 21 packages, one pull request each

"Now" means as soon as question 1 is settled. Numbers count rows.

| No. | Package | Rows | Can go in | Who reviews |
|---|---|---|---|---|
| 1 | Decision log entry and two lines of CLAUDE.md (1064 nm, 1170 nm) | 2 | now 2 | Principal |
| 2 | Design basis in the parent brief and geometry brief: mark CURV-1, CLUSTER-1, SYM-1, CONTIG-1, FLUSH-1, PLATE-1 and PACK-1 as replaced; 45 mm flat; 31 sockets | 28 | now 28 | ME, EMC |
| 3 | The same marks in the other documents, the glossary and the database script | 24 | now 24 | ME, EE |
| 4 | 1064 nm on hold, 1170 nm laser as an applicator | 49 | now 40, principal 8, Safety 1 | Clinical, Regulatory, Systems |
| 5 | Light calibration stored in the module | 12 | now 11, test piece 1 | Firmware, EE |
| 6 | EEG net: the electrode tile T1-B retired | 44 | principal 43, Safety 1 | Principal, Clinical, Safety, EE |
| 7 | Shell, frame, seal and catch in the parent brief and geometry brief | 37 | test piece 33, trial shell 4 | ME |
| 8 | Tooling documents and artifact list | 29 | test piece 23, EMC 3, trial shell 3 | ME, Quality |
| 9 | Wiring: frame boards, tails, contacts | 43 | test piece 21, trial shell 16, EMC 3, Safety 3 | EE, Safety |
| 10 | Module: light board, contacts, mould | 36 | test piece 24, LED bench test 7, trial shell 3, Safety 2 | EE, Optics, ME |
| 11 | Hub split between head and off-head unit | 35 | Safety 31, test piece 2, principal 2 | Safety, EE, Privacy |
| 12 | Risk files, failure tables and the latch interlock | 29 | Safety 14, test piece 14, trial shell 1 | Safety |
| 13 | Design inputs and use studies (the 1 N rule) | 19 | test piece 18, Safety 1 | HFE, Quality |
| 14 | Upgrade and module-identity files | 8 | test piece 7, trial shell 1 | Regulatory, Privacy |
| 15 | Shielding: seams, bond, cavity, test plan | 40 | EMC 35, home weight test 3, trial shell 2 | EMC |
| 16 | Heat and power studies: mark their basis, then recompute | 43 | test piece 30, LED bench test 12, EMC 1 | Thermal |
| 17 | Socket map version 2, zones, code, tests, simulator | 38 | trial shell 38 | Systems, Firmware, Software |
| 18 | Documents that quote the map or the count | 30 | trial shell 30 | Systems |
| 19 | Fit and weight | 23 | principal 16, home weight test 4, trial shell 3 | Principal, HFE, ME |
| 20 | Text for owners and service staff, in eleven languages where it is in the app | 20 | test piece 14, trial shell 5, now 1 | HFE, Clinical, Regulatory |
| 21 | Cost model and market claims (no figure proposed) | 20 | principal 11, trial shell 7, now 2 | Principal, Finance |

- **The order matters.** Package 2 comes before all others: the rest cite it.
- **Packages 4, 5 and 6 do not depend on the shell.** They can run beside 2 and 3.
- **Packages 7 to 10, 12 to 16 and 20 follow the test piece.** If it fails, the two-bowl design comes back, and many of their rows fall away.
- **Package 17 is one step.** Half a socket map would put light in the wrong place.
- **Each package needs its own revision fragment** and, for a decision, a log entry. Where a value has no source, its row in the register of unjustified choices goes in the same pull request (CLAUDE.md §19).

## 4. What must wait, and for what

| Waits for | Rows | Examples |
|---|---|---|
| Three-socket test piece | 187 | Frame, catch, seal, contacts, service steps, owner text |
| Trial shell worn by people | 117 | Socket map, zones, code, controller boards |
| A decision of yours | 82 | EEG net, fit wording, standard fit |
| Safety | 53 | Hub split, interlock, risk rows, contact order |
| EMC | 42 | Shield bond, cable entry, cavity, plated foil |
| LED bench test | 20 | LED count, thin border, light and power figures |
| Home weight test | 7 | Weight rule, coils, sensor place |

## 5. Decision by decision

**A. One shell with a screwed-in frame (100 rows).** The clauses on the seam, four latches, rear boss and lip are retired in place, not deleted. The bond between shield and ground must be stated again: it used to run through the latches.

**B. 45 mm flat hexagon, 31 sockets (182).** CURV-1 is replaced; its reason, that module and seat must match, is kept. The 87 mm radius stays as a fact about the head. One withdrawn question comes back: `OI-EMCCAV-15` was dropped because "the module surface is not flat", and now it is. The figure 13.86 cm² now means the light field; before, it was the whole face of the 40 mm module.

**C. Tool catch (82).** The group clamp and all its decisions lapse. The app can now confirm each module by itself. The locale text "press each module into a socket until it clicks" is right again as it stands.

**D. 1064 nm out of the home range for now (32).** The module type is kept as reserved. The 1064 nm limits stay. Do not retire NP-FW-PBM1064-001: it also owns the light metering of every module.

**E. 1170 nm laser as an applicator (28).** T2-D is retired as a socket module. `REQ-UPG-01` keeps its full force: a home unit never enables the laser. The applicator has no specification and no risk file yet, so its risks stay in the module's risk file until it has one.

**F. EEG net and separate stimulation pads (53).** Waits for question 3. The seizure watch relies on an electrode at socket 74. With a net it must ask instead whether the net is on and the Oz contact is good. Safety and Clinical write that rule.

**G. 20 contacts at 2.54 mm in three rows (21).** The count of 20 was already decided; some documents still say 19. Pitch and rows are new. `REQ-SKT-02` (an open socket is never powered) stays.

**H. Heat post and one-shell heat path (33).** The heat studies are about the old helmet. Mark their basis once and recompute; do not rewrite them. The recorded decision says an 11 mm post, but the 45 mm design needs 12.

**I. Hub mostly off the head (39).** The safety processor, cut-off and every enable line stay on the head. `HUB-REQ-C06` and `HUB-REQ-C07` keep their force on another board. The cable is missing from the list of encrypted paths. The dock for the nasal probe (`REQ-NASAL-09`) needs a new home.

**J. Weight (8).** No controlled document states a whole-helmet weight. The new helmet is at about 1.75 kg without goggles and ear cups, against a target of 1.7. With everything on it is at about 1.95 to 1.96 kg, with roughly a 1 in 4 chance of staying under 2.0.

**K. Fit (19).** The promise becomes a share of adults, at least 75 %, for getting the helmet on and adjusted. How close the modules sit is a separate and lower figure, and must not be mixed in.

**L. Lowered temples and forehead pad (4).** Trial only. **No change yet.** The rows name the four clauses that would follow.

**M. Seven controller boards (38).** The count of 18 came from the clamps. The 50 mm rule for trace length stays. The longest is 47.6 mm. The tail grows from 13 to 14 conductors, which Safety reviews.

**N. Standard fit of 16 (8).** Waits for question 2.

**O. Calibration in each module (14).** The reason against it, that plain modules cannot store anything, is out of date. A bad or missing record must still fail closed.

**P. Pie slices (1).** Not adopted, and no controlled document asked for them. Nothing to change.

**Q. Protocols against the 42 °C limit (7). Facts only.** Calculated for 31 sockets with typical LEDs:

| Room | Stay under 42 °C | Refused |
|---|---|---|
| 25 °C | Parkinson's 37.9, Naeser 38.4, Maiello 38.8, Cassano 40.5, Woźniak-Mitał 40.8 | The other 14 of 19 |
| 30 °C | Parkinson's 40.9, Naeser 41.1, Maiello 41.8 | Also Cassano 43.5 and Woźniak-Mitał 43.6 |

With the 2.5 °C design margin it is three and none. With the weakest LEDs the maker may ship, none. One more fact: with the module's border on the skin, the brightest small spot passes the 400 mW/cm² peak in nine protocols. Where that peak is judged is open (`OI-HEXTILE-04`).

## 6. Requirements touched, by existing number

No new number is proposed.

- **Restated:** `REQ-SKT-01`, `REQ-BR2-03`, `REQ-BR2-04`, `REQ-BR2-05`, `REQ-AUDIO-02`, `REQ-NASAL-09`, DI-USE-01, DI-USE-02, DI-PERF-24, DI-PERF-15.
- **On hold:** DI-PERF-06 (1064 nm).
- **Retired in place, after their review:** checks ISC-21, ISC-23, ISC-51 and ISC-56; tooling features S2-F03, S2-F05, S2-F06 and F-TH-03.
- **Unchanged and still binding:** `REQ-SKT-02`, `REQ-UPG-01`, `REQ-UPG-03`, `REQ-CAV-04`, `HUB-REQ-C06`, `HUB-REQ-C07`, `REQ-FWHUB-64`, all limits in CLAUDE.md §3.

## 7. How the list was checked, and where it is weak

- **Every quote was found by a script** in the file, here (commit b9f59f70) and in the published main branch (a2c85d20). Two rows differ there, because those rows were rewritten: `OI-SINK-12` and `OI-SHELL2-16`. In 18 rows the line number differs. The CSV says so per row.
- **A second pass tried to refute each row.** It moved or corrected about 15. Examples: the 11 against 12 mm post, the seat contact that does not always touch last, a frame total that started at another point, and two retired texts taken for live ones.
- **It also found errors that are older than the new design:** NP-RISK-003 gives a 40 mm hexagon 1,039 mm² (it is 1,386), and the simulator guide names a protocol file that no longer exists.
- **Least certain:** whether the snap-on temple wings and the fit dial stay as parts (rows J-572, J-573, J-578, K-587); what the two electrode contacts carry once T1-B is gone; whether a moulded frame removes `RISK-20`; which clauses Safety will keep.
- **Figures may still move.** Another session was changing the module and structure files while this was written.
- **Not listed one by one:** frozen history (never rewritten), drafts in `docs/human-input/`, generated files beyond the main ones, some firmware comments that say 80, and the ten other language files. The large status registers were searched, not read whole. A clause that uses none of the searched words can be missing.

## 8. Counts

**By kind:** figure 233, requirement 194, locked decision 71, code or data 63, user-facing text 62, open item 46.

**By document** (rows, then files):

- **66:** np_hex_zm_001.md
- **43:** np_drv_shell_002.md
- **40:** np_hw_hextile_001.md
- **38:** np_helmet_geom_001.md
- **23:** np_hex_zm_isa.md
- **21:** np_tool_shell_002.md
- **19:** np_hw_hub_001.md, np_tool_hextile_001.md
- **17:** np_art_001.md
- **16:** np_emc_cav_001.md
- **15:** CLAUDE.md, np_dt_001.md, np_hfe_002.md
- **14:** np_reg_upg_001.md, np_cost_001.md
- **12:** np_hfe_001.md
- **11:** GLOSSARY.md
- **10:** np_hw_eegnet_001.md
- **9:** hardware-detail.md, np_risk_004.md, en.json
- **7:** np_risk_003.md, HOWTO.md, np_fw_pbm1064_001.md, np_therm_cool_001.md, np_therm_sink_001.md
- **6:** np_fmea_geom_001.md, modality-stack.md, unjustified-choices.md, create_np_db_005.py, service-procedure-repair.md, np_pwrsrc_001.md, np_tool_hub_001.md
- **5:** np_fw_hub_001.md, np_mod_id_001.md, 00-zones.npps
- **4:** np_bib_emf_001.md, np_fw_nvram_001.md, np_pwr_budget_001.md, competitive-position.md, zone-module-placement-guide.md, np_ifu_001.md, np_fai_hub_001.md
- **3:** np_therm_bowl_001.md, socketMap.generated.ts, np_fw_hextile_001.md, np_hw_audio_001.md, np_npps_ref_001.md, np_ses_pwr_001.md, np_therm_cfd_n1_001.md, durability-maintenance.md, np_module_map.h, sync-socket-map.ts, np_pbm_config.h, np_clin_vibpad_001.md, np_fw_mmsock_001.md, np_hw_fitover_001.md
- **2:** np_feas_pbmch_001.md, np_sim_fw_001.md, np_therm_bezel_001.md, np_therm_cfd_001.md, check-thermal-multitile.ts, helmet.js, commercial-model.md, np_ses_1064_001.md, np_therm_cfd_c2_001.md, np_therm_cfd_r1_001.md
- **1:** np_hw_tacsdrv_001.md, service-network.md, HelmetStateTest.kt, ZoneModuleInfo.kt, SocketLattice.generated.kt, ZoneModuleFrameTests.kt, NPPBMTargetScriptingTests.kt, NPUserZoneTests.kt, NPZoneResolutionTests.kt, helmetInventory.ts, protocolEligibility.test.ts, socketSet.test.ts, socketSet.ts, build.rs, np_coord_001.md, np_fai_001.md, np_helmet_geom_isa.md, np_opt_psf_001.md, np_risk_002.md, np_hub_config.h, np_socket_layouts.generated.c, np_cfg_store_tests.c, np_hub_test_fixtures.h, np_sim_pbm_tests.c, np_zone_notify_tests.c, np_socket_map_v1.json, hw-v1.json, check-cavity-q.ts, check-thermal-network.ts, index.html, service-tier-b-electronics-repair.md, np_dp_001.md, simulator-runbook.md, accessories-roadmap.md, marketing-notes.md, 00-wavelength-rules.npps, 04-memory-boost.npps, clinical-03-pbm-alzheimers-1064.npps, manifest.json, regulatory-strategy.md, np_pwr_therm_001.md, np_req_fanhealth_001.md, service-depot.md, np_hw_nasal_001.md, SetupFlow.kt, np_hw_tms_001.md, np_fmea_001.md, 03-deep-sleep.npps, 07-vascular-baseline.npps, clinical-01-pbm-alzheimers-wozniak.npps, clinical-04-pbm-depression-cassano.npps, clinical-06-pbm-tbi.npps
