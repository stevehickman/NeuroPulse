date: 2026-12-07
## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HUB-001 from → to}, {NP-RM-001 from → to}, {NP-NPPS-REF-001 from → to}, {NP-SW-001 from → to}, {NP-SIM-FW-001 from → to}, {NP-IFU-001 from → to}, {NP-CLIN-001 from → to}, {NP-SES-PWR-001 from → to}, {NP-SOUP-LFS-001 from → to}, CLAUDE.md Rev {CLAUDE.md from → to}: the goggles' photic refusal zone ends at 65 Hz, not 60 (OI-FWHUB-40, closed; the principal, 2026-12-07). REQ-FWHUB-65 and -66 refuse photic driving at 1 to 65 Hz until the Oz detector is built and validated; VISUAL_HIGH_RISK_MAX_HZ is 65. No shipped protocol changes.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **REQ-FWHUB-65, REQ-FWHUB-66, §8.6, §10.1, §13: the photic refusal zone's upper edge is 65 Hz, not 60 (OI-FWHUB-40, closed; the principal, 2026-12-07): of 170 photosensitive patients 49 % responded at 50 Hz, 15 % at 60 Hz and 4 % at 65 Hz, the highest rate plotted (Harding and Jeavons 1994, Fig. 3 of Jordan and Vanderheiden, ACM TACCESS 2024;17(3), PMC11872230, read in full 2026-12-07); ISO 9241-391 allows flashing only above 65 per second. Only continuous light and 66 to 100 Hz remain drivable photically. OI-FWHUB-40 closed with the evidence read and not read.**
## NP-RM-001
author: NeurOne Risk
text: **§7 and §10.1: the photic refusal is 1 to 65 Hz; hazard input (5), above 60 Hz, added (OI-FWHUB-40, the principal, 2026-12-07). No risk score changes; restating the acceptance remains the principal's and Risk's.**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **Limits block fields, §12, §14 REQ-NPPS-14 (g) and REQ-NPPS-18: the photic zone is stated as 1 to 65 Hz (OI-FWHUB-40). The requirements are unchanged: they name VISUAL_HIGH_RISK_MIN_HZ and _MAX_HZ, which now hold 1 and 65.**
## NP-SW-001
author: NeurOne Software Engineering
text: **§6.3.3 and §6.3.4: the helmet's photic refusal and its manual override cover 1 to 65 Hz, not 1 to 60 (OI-FWHUB-40).**
## NP-SIM-FW-001
author: NeurOne Software Engineering
text: **§7, §24 and the helmet view's refusal table name the 1 to 65 Hz zone (was 1 to 60, OI-FWHUB-40); the simulator's photic tests drive at 66 Hz instead of 61 Hz, which is now inside the zone.**
## NP-IFU-001
author: NeurOne Clinical
text: **§2.15 IFU-42: the goggles do not flash between 1 and 65 times a second, not 60 (OI-FWHUB-40). The wording stays a draft pending Clinical review (OI-IFU-07).**
## NP-CLIN-001
author: NeurOne Clinical
text: **§3.2: the Safety note states the helmet's photic refusal as 1–65 Hz (the upper edge moved from 60 Hz on 2026-12-07, OI-FWHUB-40). No clinical content changes.**
## NP-SES-PWR-001
author: NeurOne Software Engineering
text: **§4.3: the goggles refuse photic driving at 1–65 Hz (the upper edge moved from 60 Hz on 2026-12-07, OI-FWHUB-40). No power figure changes.**
## NP-SOUP-LFS-001
author: NeurOne Firmware Engineering
text: **§9 OI-LFS-15: the photoparoxysmal override lifts the 1 to 65 Hz refusal (was 1 to 60, OI-FWHUB-40). Text only; the question is unchanged.**
## CLAUDE.md
text: **Rev {CLAUDE.md to} ({date}) — §4.2: until the Oz detector is built the goggles refuse photic driving at 1–65 Hz, not 1–60 (`OI-FWHUB-40`, the principal, 2026-12-07). No other locked decision changed.**
text: **What changed.** The EEG + Visual interlock row of §4.2 states the interim refusal as 1–65 Hz and cites `OI-FWHUB-40`. `VISUAL_HIGH_RISK_MAX_HZ` in `common/npps/constants.json` is 65, generated into the apps and the firmware; `REQ-FWHUB-65` and `-66` in `NP-FW-HUB-001` carry the edge.
text: **Why.** of 170 photosensitive patients 49 % responded at 50 Hz, 15 % at 60 Hz and 4 % at 65 Hz, the highest rate plotted (Harding and Jeavons 1994, Fig. 3 of Jordan and Vanderheiden, ACM TACCESS 2024;17(3), PMC11872230, read in full 2026-12-07), the same data that set the lower edge at 1 Hz on 2 %. 60 Hz was where the European laboratory method stops testing, a limit of the test and not of the response. ISO 9241-391 allows flashing only above 65 per second (as Jordan and Vanderheiden report it). The 2005 Epilepsy Foundation review's abstract gives 1–65 Hz; its full text is still not read. The data stops at 65 Hz with 4 % still responding, so the edge is the end of the evidence, not a measured safe rate.
## LOG
text: **{date} — `OI-FWHUB-40` CLOSED: the goggles' photic refusal zone ends at 65 Hz, not 60, until the Oz detector is built and validated (the principal; `NP-FW-HUB-001` Rev {NP-FW-HUB-001 to} `REQ-FWHUB-65`, `-66`, §13; `CLAUDE.md` Rev {CLAUDE.md to} §4.2).** Evidence read in full 2026-12-07: of 170 photosensitive patients 49 % responded at 50 Hz, 15 % at 60 Hz and 4 % at 65 Hz, the highest rate plotted (Harding and Jeavons 1994, Fig. 3 of Jordan and Vanderheiden, ACM TACCESS 2024;17(3), PMC11872230, read in full 2026-12-07); ISO 9241-391 allows flashing only above 65 per second, as that paper reports it; open-access full texts of Kasteleijn-Nolst Trenité et al. 2025 (two), Strzelecka et al. 2022, Tychsen and Thio 2020, Gasparini et al. 2026 and Schwartzman et al. 2026 say only that laboratory testing stops at 60 Hz. Not read: Fisher et al., Epilepsia 2005;46:1426-41 in full (the publisher's site served a challenge page; not in PubMed Central; mirrors not fetched), the 1994 book, and the ISO standard. The 49 % and 15 % withdrawn by OI-FWHUB-38 part 1 are Harding and Jeavons' figures. Chosen over keeping 60 Hz and over keeping 60 Hz until the 2005 review is read: 4 % responding at 65 Hz is more than the 2 % at 1 Hz that set the lower edge. VISUAL_HIGH_RISK_MAX_HZ = 65 (constants.json, generated into the firmware); tests moved (hub visual, protocol and load suites, simulator visual suite, fw-bridge); ten strings in each of the 11 locales and the four presets' descriptions say 1 to 65 Hz. Photic driving remains only at 66–100 Hz besides continuous light; no shipped protocol changes. Reopens if the 2005 review or the 1994 book shows responses above 65 Hz, the goggles' luminance is measured, or the detector is armed. No risk owner or clinical reviewer is recorded as taking part. Brief: docs/human-input/oi-fwhub-40-photic-zone-edges.md (ANSWERED).
## OPEN OI-FWHUB-40
was: 33eccb0b180ffcc5 1
text: - [x] **`OI-FWHUB-40` (raised 2026-11-30, by the closure of `OI-FWHUB-38`; CLOSED 2026-12-07, the principal; owning entry `NP-FW-HUB-001` §13) — the photic refusal zone's upper edge is 65 Hz, not 60.** Of 170 photosensitive patients, 49 % responded at 50 Hz, 15 % at 60 Hz and 4 % at 65 Hz, the highest rate plotted (Harding and Jeavons 1994, Fig. 3 of Jordan and Vanderheiden, *ACM TACCESS* 2024;17(3), PMC11872230, read in full 2026-12-07); ISO 9241-391 allows flashing only above 65 per second (as that paper reports it); the 2005 review's full text is still not read. Chosen over keeping 60 Hz and over waiting for the 2005 review: 4 % at 65 Hz is more than the 2 % at 1 Hz that set the lower edge. `VISUAL_HIGH_RISK_MAX_HZ` is 65; `REQ-FWHUB-65` and `-66` refuse photic driving at 1–65 Hz, so only continuous light and 66–100 Hz remain; nothing that ships changes. Brief: `docs/human-input/oi-fwhub-40-photic-zone-edges.md` (ANSWERED).
