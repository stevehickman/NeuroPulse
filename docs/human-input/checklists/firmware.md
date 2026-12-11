# Checklist: Firmware

**Who:** hub firmware (FW Hub, the hub drivers), and the owner of `NP-SOUP-LFS-001`. Safety MCU firmware is on
[safety.md](safety.md). No name is assigned in any file.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`, from each request's status line and the rulings recorded in it. Not a
controlled document; see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (10)

- [ ] **`OI-CVNS-16`**, which side of the neck a cervical VNS block stimulates: [oi-cvns-16-cervical-side.md](../oi-cvns-16-cervical-side.md). *DRAFT, not sent; recommends Q2 A and Q3 A.* Added 2026-12-10, after the snapshot.
  - **Asked of you:** Q2, once Q1 is answered: a `.npps` `side` field refused when absent (A), with a named default (B), or no field (C); and, with Hardware, what refuses a forbidden side below the hub (`OI-CVNSHW-02`, `OI-CVNS-09`). Q3 is carried out by Firmware once Regulatory and Clinical answer it.
  - **Lead:** Clinical, with Regulatory.
- [ ] **`OI-FWHUB-35`** (which limit), saying which limit a refused protocol exceeded: [oi-fwhub-35-which-limit-frame.md](../oi-fwhub-35-which-limit-frame.md). *DRAFT, not sent.*
  - **Asked of you:** with the principal (lead) and Software, Part 1 (the upload-check frame is full at 34 bytes: a status per limit, a longer frame, or a second characteristic) and Part 2 (where limits live if the protocol language carries none).
- [ ] **`OI-HWFIT-01`**, two-stage protocol vetting: [oi-hwfit-01-two-stage-vetting.md](../oi-hwfit-01-two-stage-vetting.md). *DRAFT, not sent; recommends option A.* Added 2026-12-10, after the snapshot. **Consulted.**
  - **Asked of you:** on (a), which of the hub's tables (`np_module_map.h`, `np_zone_notify.h`) would be generated from or checked against one design file; on (d), whether the hub should also refuse at load a protocol the fitted modules cannot carry (a Class B hub change).
  - **Lead:** Software Engineering, with Hardware Engineering.
- [ ] **`OI-LFS-15`**, replicated records and emission limits: [oi-lfs-15-replicated-records-and-emission.md](../oi-lfs-15-replicated-records-and-emission.md). *DRAFT, not sent.* **`NP-SOUP-LFS-001`'s owner (lead).**
  - **Asked of you:** Q1, is `REQ-LFS-01` left as written (A) or widened to every policy but `REBUILD`, with caller rule R8 as its gate (B, the sender's preference)? Q2, with the Quality Lead and Risk: an owner-cleared photoparoxysmal override can come back from its `REPLICATED` record; not applied from storage (A), a `RISK-LFS-09` row now and a control later (B), or accepted (C)?
- [ ] **`OI-NPPS-VNS-01`** (a), the movement cue: [oi-npps-vns-01-movement-cue.md](../oi-npps-vns-01-movement-cue.md). *DRAFT, ready to send.*
  - **Asked of you (FW Hub):** with Safety and a clinical adviser, Q1 to Q4: whether the cue comes from the app, a USB device or a new hub input, what the descriptor bounds, and what happens when a cue is missed, doubled or lost.
- [ ] **`OI-NVRAM-24`** (f), working-environment counts before the demonstration: [oi-nvram-24-pre-demonstration-counts.md](../oi-nvram-24-pre-demonstration-counts.md). *DRAFT, not sent; recommends A if the answer to Q2 is no.*
  - **Asked of you:** with the Privacy Lead, Q1: where may the band totals counted before the worn and not-worn demonstration passes be kept: nowhere, RAM only as built (A), the User Health Data Record (UHDR) partition, moved to Config once it passes (B, which then goes to the principal), or a new store tied to no person (C)? Q2: will any helmet reach a customer before the demonstration passes?
- [x] **`OI-PRIV-83`** (2) to (4), the `guest` holder, its key and what a profile's records are said to prove: [oi-priv-83-guest-holder-key-and-statements.md](../oi-priv-83-guest-holder-key-and-statements.md). *ANSWERED 2026-12-08 by the user: A for Q1 to Q5, as recommended. Left for others: Clinical's and Regulatory's reading of Q5's wording, and the cryptography reviewer's check of Q1 (`OI-EMMC2-02`).*
  - **Asked of you:** with the principal, Q1 (a helmet-held guest key under the fused key, sealing each guest log in the built per-file format) and Q3 (`guest` as a holder outside the 24 profile slots).
  - **Others:** the principal (lead); the cryptography reviewer (Q1); the Privacy Lead (Q2, Q4); Clinical and Regulatory (Q5).
- [ ] **`OI-RISK2-05`**, confirming the closure: [oi-risk2-05-closure-confirmation.md](../oi-risk2-05-closure-confirmation.md). *DRAFT, not sent.*
  - **Asked of you:** with the Quality Lead, item 3 (the IWDG timeout, if it comes back to Firmware) and item 4 (who closes `OI-SWCI-49` and owns the IWDG silicon test).
- [ ] **`OI-RISK2-07`**, the update-path test: [oi-risk2-07-update-path-test.md](../oi-risk2-07-update-path-test.md). *DRAFT, not sent.*
  - **Asked of you:** with Quality, confirm the owed NV-pages-survive-update test, where it binds and who carries it.
- [ ] **`OI-SIMFW-15`**, the stimulation seam's contract: [oi-simfw-15-stim-seam-contract.md](../oi-simfw-15-stim-seam-contract.md). *DRAFT, not sent; recommends Q1 A, Q2 B.*
  - **Asked of you (hub drivers, lead):** with EE, what the seam's charge read totals and what sign the DC current read carries (the 16-bit width it also raised was widened by `OI-UINT16-01` on 2026-11-12).
- [ ] **`OI-SIMFW-21`** (1), the sleeve re-check trigger: [oi-simfw-21-sleeve-recheck-trigger.md](../oi-simfw-21-sleeve-recheck-trigger.md). *DRAFT, not sent; recommends option A.*
  - **Asked of you (hub drivers):** with the principal (lead) and Risk, when the intranasal driver re-reads the sleeve authentication and contact.
- [x] **`OI-PRIV-89`**, the warranty owner role and login on a shared install: [oi-priv-89-owner-role-and-login.md](../oi-priv-89-owner-role-and-login.md). *ANSWERED 2026-12-09 by the user: Q1 with a change (a company's profile holds the owner role only, and its agents are never users through it), Q2 A, Q3 as drawn, Q4 A, Q5 A; recorded in `REQ-SW03-48`, `REQ-SHDR-10` (n) and `NP-APP-PRESENCE-001` §3. One reading of Q1 is offered back (brief §8).*
  - **Asked of you:** with the principal (lead), Q2: whether the hub's one admin pairing (`NP-FW-HUB-001` §2.6, §4.7.3) is what limits the owner-role offer to one install per helmet, and whether giving the role up removes that pairing.

## Partly answered: what is left for you (3)

- [ ] **`OI-FWHUB-29`** (C), the photoparoxysmal detection criterion: [oi-fwhub-29-c-detection-criterion.md](../oi-fwhub-29-c-detection-criterion.md). *Items 1, 4, 5 and 6 ruled 2026-11-05.*
  - **Left for you (FW Hub / Safety):** with Clinical (lead) and Risk, items 2 and 3.
- [ ] **`OI-FWHUB-35`**, the zone mask and the cervical block: [oi-fwhub-35-zone-mask-and-cvns-duration.md](../oi-fwhub-35-zone-mask-and-cvns-duration.md). *PARTLY ANSWERED 2026-11-11.*
  - **Left for you (FW Hub):** with Software, the meaning of the twelve mask bits per eye (the rest of Q1; the agent's DRAFT reading is in the file); with Clinical, the rest of Q2 (refuse a cervical `ramp_s` or `baseline_req` that differs from what the driver does?); and, once EE has answered Q3 (the goggles' drive channels), the wire definition: the bit-to-output map the firmware uses.
- [ ] **`OI-PRIV-33`**, warranty token release: [oi-priv-33-warranty-token-release.md](../oi-priv-33-warranty-token-release.md). *PARTLY ANSWERED 2026-11-26 (Q2).*
  - **Left for you:** with Software, the costs of the options for Q1, for the principal's ruling.

## Noted, not counted

- **`OI-FWHUB-36`** ([oi-fwhub-36-device-only-impedance-test.md](../oi-fwhub-36-device-only-impedance-test.md)): Firmware builds what follows from the answers (§4); no answer is asked of Firmware.
- **`OI-PRIV-32`** (key) ([oi-priv-32-rpmb-key-source.md](../oi-priv-32-rpmb-key-source.md)): Firmware is named as needing to see it; the questions are the principal's.
- **`OI-SW02-01`** ([oi-sw02-01-rpmb-mac-in-the-bootloader.md](../oi-sw02-01-rpmb-mac-in-the-bootloader.md)): Firmware builds whatever the principal decides; no answer is asked of Firmware.
