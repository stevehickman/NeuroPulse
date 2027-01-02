# CLAUDE.md — revision history

> Relocated from the CLAUDE.md header (Rev 40) to slim the always-loaded core. This is the
> authoritative narrative of what each CLAUDE.md revision changed and why. Referenced from
> CLAUDE.md → Document Map.
>
> **Since Rev 47 this is the ONLY copy.** The CLAUDE.md header carried condensed summaries of the
> most recent revisions alongside this file; they are gone, because a digest of a narrative is a
> second source of truth about why a decision was made, and its selection of which revisions to
> summarise decayed unowned (the Document Map still said "Rev 33–42" four revisions on). The header
> now points here and says nothing about any revision. **Do not reintroduce a summary there.**
>
> **APPEND-ONLY, newest first.** Each entry records what was decided *and believed* when it was
> written. Do not edit or delete an entry to reflect a later change — add a new entry that names
> the entry it corrects.
>
> Revisions before Rev 33 are in git history and in `docs/status/completed-decisions.md`; Rev 33
> is the reorganization that created the current core/subsidiary split.

## Current revision

**Rev 114 (2027-01-02) — §4.1 and §4.4 follow decisions already taken.** §4.1: the firmware port to the STM32N657 is not finished; the images build for it and nothing has run on it (`OI-FWHUB-55`), where the text said it was not yet ported. §4.4: that one adult size covers 52 to 62 cm heads is unproven until people have worn a trial shell, with an aim of at least 75 % of adults (the principal, 2026-12-30; `OI-HFE-09`), where the text stated it as fact. No limit changes.

**Rev 113 (2026-12-30) — §3: the 1064 nm smart-module upgrade is on hold, and 1170 nm deep PBM is delivered by a separate applicator. No limit changed.**

**What changed.** Two phrases of the modality roster. The 1064 nm module type stays reserved, with its socket fit; every 1064 nm and 1170 nm limit, the 400 mW/cm² peak and `REQ-UPG-01` stand as they were.

**Why.** The principal, 2026-12-29 ("Leave 1064 nm out") and earlier the same day for the 1170 nm applicator: it does not fit a socket module of one common shape. The rest of the new helmet basis is in the decision log entry of the same date; the other sections of this file change when the documents that own them do.

**Rev 112 (2026-12-25) — §5.1, §6.4: four statements that disagreed with their owning files are corrected. No locked decision changed.**

**What changed.** §5.1 said the presence gate was not yet built; NP-APP-PRESENCE-001 §6 records it built and offered by no host until its device runs pass (`OI-PRES-06`, `OI-PRES-07`). §5.1 now names the browser as the one exception to "every platform", ruled by the principal on 2026-10-21 (`OI-PRES-08`). §5.1's SHDR link line now says that no record carries the device ID yet, and `REQ-SHDR-02`, which said the token "and nothing else", now says that it states what is built and is restated with the record field (`OI-PRIV-103` (4), `OI-PRIV-118` (3)). §6.4 now names Clinical and Regulatory as the reviewers of the consent wording, as `SWR-TC-03` and NP-IFU-001 §2.15 do.

**Why.** The mismatches were found while the core was being shortened (Rev 110) and were left as they stood there. In each, a later ruling or build had reached the owning file and not this one. No protection is lowered: the gate, its exception and the link rule are as already decided.

**Rev 111 (2026-12-24) — §5.1: the fleet and the warranty registry are to share no standing link (`OI-PRIV-82` Q10 A, Q11 B; not built, `OI-PRIV-118`). No other locked decision changed.**

**What changed.** The SHDR owner bullet no longer says that ending a registration erases "the record tying the serial to the owner", because under the ruling the registry never holds one. It says that ending a registration erases the owner, never the SHDR, and that the registry holds a commitment to the helmet that only the owner's secret opens, at a claim, and the fleet keys on an ID the helmet does not print; that predicted faults go back to the helmet, and that NeurOne does not contact the owner about them, is in `docs/reference/data-architecture-detail.md` §5.2.

**Why.** A standing join let any reader of both databases see a named household's use of its helmet (`OI-PRIV-82`). With the link opened only by the owner, at a claim, no role reads a fleet record beside a name except for a helmet under a claim. The printed serial would rejoin the fleet to any record holding it beside a person, so the fleet keys on an unprinted ID. Detail: `docs/human-input/oi-priv-82-shdr-fields-linked-to-named-owner.md` §10; `docs/reference/data-architecture-detail.md` §5.1, §5.2.

**Rev 110 (2026-12-25) — document map, §1, §3, §4.2, §4.3, §4.6, §5.1, §6.0, §6.2, §6.3, §6.4, §16, §18, §19, §23: the core is shortened by about a fifth; every rule stays, here or in the file that owns it. No locked decision changed.**

**What changed.** Detail, rationale and history already held by an owning file are removed from the core, and the document map lists only files that no section names. Three passages had no other home and moved first: the full derived-bound rule to NP-CONV-001 §7.1, the rules that bind every transfer path to NP-FW-HUB-001 §2.5, and how the register is kept to `docs/status/unjustified-choices.md`. Section and subsection numbers are unchanged.

**Why.** This file is loaded into every session, so each line in it costs context whether or not the task needs it. The test applied is the one Rev 43 set: what cannot be used from the core without first opening another file belongs in that file.

**Rev 109 (2026-12-22) — §4.1: the STM32N657 is rated up to 800 MHz and run at 600 MHz (the principal, 2026-12-22). No other locked decision changed.**

**What changed.** The Main line of §4.1 adds "run at 600 MHz"; `docs/reference/hardware-detail.md` §4.1 gives the datasheet's clock conditions, the variants that have SAES and the core supply current.

**Why.** ST's datasheet DS14791 Rev 12 (Table 25, p. 140) rates the CPU at 600 MHz at VOS low and at 800 MHz only in overdrive at VOS high. Rev 108 stated the 800 MHz maximum alone, before the datasheet was read. The principal confirmed 600 MHz on 2026-12-22.

**Rev 108 (2026-12-22) — §4.1: the main processor changes from the NXP i.MX RT1062 (Cortex-M7, 600 MHz) to the STMicroelectronics STM32N657 (Cortex-M55, up to 800 MHz), the principal, 2026-12-22. No other locked decision changed; the safety MCU (STM32G071) is unchanged.**

**What changed.** The Main line of §4.1 names the STM32N657 and says the firmware is not yet ported (`OI-FWHUB-55`); `docs/reference/hardware-detail.md` §4.1 carries the sourced figures and keeps the RT1062's as history. The SRAM, external memory, CPU load, cost and power of the new part are not stated until sourced or measured (`OI-COST-11`, `OI-PWR-14`).

**Why.** `OI-PRIV-32` (NP-PRIV-ANALYSIS-004)'s RPMB key source (option A) needs three hardware facts about the main processor. For the RT1062, NXP's public manual gives one; the other two are only in the security reference manual IMXRT1060SRM, under NDA, which NXP would not release to the principal (no corporate structure). ST publishes the equivalent facts for the STM32N657 in its public reference manual RM0486: a derived hardware unique key (DHUK) no software reads, a hide protection level (HDPL) counter the bootloader raises before the application runs, and a return of that counter to 0 on a power-on, watchdog, software or lockup reset (firmware must not enter the chip's Standby mode, `OI-SEC-06`).

**What it leaves.** About 230 files still name the RT1062 and describe the retired part until the port. RM0486 adds constraints that must be met before the key source is built: an invalid key falls back to a fixed value (`OI-SEC-03`), a board in development boot, or a part reopened to BSEC-open, may have no usable DHUK (`OI-SEC-04`), a tamper or an Epoch fuse changes the key for good (`OI-SEC-05`), the OEM bootloader's HDPL level needs a bench check (`OI-SEC-06`), and the eMMC RPMB key's write-once behaviour is unverified (`OI-SW02-05`).

**Rev 107 (2026-12-15) — §16: a term's first use in a document links to its definition, a term used in more than one document has an entry in the one glossary (`docs/GLOSSARY.md`), and every reference the References field lists is a link (NP-CONV-001 §4.5). No other locked decision changed.**

**Rev 106 (2026-12-09) — Document Map: an edit of the `docs/human-input/README.md` index goes in the PR's revision fragment as `## INPUT` hunks, written by `--convert-open`, and is applied when the PR merges. No locked decision changed.**

**What changed.** The human-input index is a table with one request per row, and almost every PR that raises, sends or answers a request adds or changes a row, most often at the end of the table, which is the end of the file. It now travels as the open-items page has since Rev 86: `bun scripts/assign-revisions.ts --convert-open` turns an ordinary edit of it into `## INPUT` hunks in the fragment and puts the page back, and the `assign-revisions` workflow applies them in place at merge. `check-revision-fragments` rule M now fails a direct edit of either page, and rule N dry-runs both pages' pending hunks. An insertion at the very end of a page also gets a `before: end <n>` anchor, so a row appended to the table still lands when another PR changed the row above it. The request files themselves are edited as before. The Document Map row that lists what a fragment carries names the index.

**Why.** Git refuses two branches' changes to the same or adjacent lines, so two PRs that each added a row at the end of the index, or changed neighbouring rows, conflicted, and with `main` requiring a branch to be up to date each merge sent the other back to resolve it by hand. The index was the most frequent remaining source of such conflicts.

**What it leaves.** The §1 to §6 and §16 to §23 numbering and every subsection number are unchanged. This fragment's own edit of the index (the note on how a PR changes it) is the first applied that way.

**Rev 105 (2026-12-09) — CLAUDE.md slimmed again (about 48.8 KB to 41.7 KB), and §17, §20, §21 and §22 made path-scoped. No design decision, limit or interlock changed.**

**What changed.** Two levers. (1) Detail that already had an owning file left the core: the §5.1 SHDR registration bullet keeps the contract, the no-expiry rule and "erases the owner, never the SHDR", and leaves recalls, past-owner notices and build status to `data-architecture-detail.md` §5.2; §5.3 keeps on-device anonymisation, the device's own suppression rule, no device identifier in the research store, permanent withdrawal, the UHDR audit trail and tracking declared up front (default none), and leaves the identifier mechanics to `data-architecture-detail.md` §5.3; §6.3 keeps "publishes to every subscribed device and filters nothing" and the device's distrust of the server, and leaves subscription, current device and push to §5.3 step 1a; §6.4 points at `SWR-TC-05` for the menu's four protocol states. Four §6.0 bullets (the owner's separate store, a user's move, the owner's login, several people on one install) became one bullet holding their rules; the four were moved verbatim to a new `consent-engine.md` §6.0, because no single owning file held them. (2) §17, §20, §21 and §22 each keep their heading and a one-line rule with a "read it before" trigger; their full text moved verbatim to `.claude/rules/17-localized-strings.md`, `20-shared-files.md`, `21-tests-name-requirements.md` and `22-rust-first.md`, whose `paths:` globs make Claude Code load each one only when a matching file (app, common, simulator, firmware, locale, tutorial, test or Rust files) is read. `.gitignore` now ignores `.claude/*` but not `.claude/rules/`. The preamble and the Document Map name the rules directory. §4 and §23 are unchanged: the safety table and the one encryption exception are what a session needs before it opens anything.

**Why.** The core grew from about 35 KB at Rev 74 to 48.8 KB, almost all of it in §5 and §6 as each ruling landed with its mechanics and build status. Rev 43's criterion still decides what moves: a figure that cannot be quoted from the core without first opening another file does not belong in the core. The four path-scoped rules bind one kind of code only, so a documents-only session paid for them every time. Each stub keeps the rule a session must know before it writes in that tree, because a path-scoped file loads when a matching file is read, not before a new one is written. Every section and subsection number is kept, so `check-section-refs` still finds §17 to §22 among CLAUDE.md's headings. That gate skips `.claude/`, so citations inside the rule files are not checked.

**Rev 104 (2026-12-09) — §6.0: an install holds several people, each with their own sealed state (the user, 2026-12-09, `OI-PRIV-59`). No other locked decision changed.**

**What changed.** A bullet joins §6.0 after the one on the owner's login: consent, treatment consent, the biometric release and the history are per person, under a key only that person's login opens (the device credential for one person, a passphrase for each other), so neither a clinic's operator nor the warranty owner reads them, and a recovery code made with each profile lets the owner move it sealed. Not built. The rule is `NP-SW-001` `REQ-SW03-47`; the gate's side is `NP-APP-PRESENCE-001` §3.

**Why.** §6.0 already said each patient on a clinic device has their own `ConsentStore`, and the rulings of 2026-11-30 and 2026-12-01 (`REQ-SHDR-10` (g) to (k)) need per-person state that the owner never reads and one login per person. The app still kept one consent, release and history per install (`OI-PRIV-59`, `NP-PRIV-ANALYSIS-006` F-03); the user accepted the revised brief's recommendations (`docs/human-input/oi-priv-59-one-install-several-wearers.md` §8).

**Rev 103 (2026-12-09) — §5.1: registering a helmet's warranty is the contract for predictive maintenance; SHDR sent while registered is NeurOne's alone, kept as long as NeurOne chooses; ending the registration, the only way to stop reports, erases the owner's record at once and never the SHDR (the principal, `OI-PRIV-101`). No other locked decision changed.**

**What changed.** §5.1's SHDR "Owner: NeurOne" line gains the rule and points at `docs/reference/data-architecture-detail.md` §5.2, which holds it in full, at `OI-PRIV-102` for what counsel must confirm per market and at `OI-PRIV-103` for the build.

**Why.** The principal ruled on 2026-12-08 that contracting for predictive maintenance is a trade: the warranty owner gives NeurOne sole ownership of the SHDR generated while it runs, and when the contract ends NeurOne erases the owner, not the data, so the SHDR becomes the helmet's history. The rule belongs in the always-loaded core because it decides what may be built (no fleet expiry rule, no erasure-on-request path for that SHDR, no reports switch apart from the registration) and what an owner-facing text may promise.

**Rev 102 (2026-12-08) — §16: a mode is named by what it does, never by its number. No other locked decision changed.**

**What changed.** §16 gains one rule: a mode, or any other value of an enumerated field, is named by what it does ("the combined photic and EMDR mode", not "mode 3"; "Autonomous", not "Mode 3"), and code compares against a named constant (`NP_VISUAL_MODE_COMBINED`). What the number may still mark (the encoding's own definition, a test of a value the encoding does not name, vendor names) is `NP-CONV-001` §6.1. The goggles' and the audio modes are named through the firmware (`NP_VISUAL_MODE_*`, `NP_AUDIO_MODE_*`, `NP_AUDIO_NOISE_*` in `np_hub_config.h`), the simulator (`NP_SIM_AUDIO_*`, mode names in its events, `run_audio()` and `run_vis()` in the tests), the shared core's comments and the documents. The other numbered fields of `np_hub_types.h` are `OI-CONV-10`.

**Why.** The user, 2026-12-08: "stop using numeric mode names since they don't mean anything to the reader. Instead, describe what the mode does. This should have already been fixed in the past", and "another reason to avoid numeric mode names is that the same number might be reused for multiple things that are different". Rev 93 had named the operating modes and Mode F on the same instruction of 2026-11-30, but the rule was written nowhere, so the goggles' modes 0 to 3 stayed numbered and `OI-FWHUB-46`'s change (Rev 128 of `NP-FW-HUB-001`) wrote "mode 3" throughout. The collisions are real: "Mode 3" named both the Autonomous operating mode and the goggles' combined mode; audio 1 is isochronic on the hub's wire and binaural in the simulator's audio state; EEG `ref_mode` 1 is CSD in one struct and Cz in another.

**Rev 101 (2026-12-09) — §1: T1 and T2 both target the EU/EEA, the UK and Canada as well as the US; T2's routes outside the US are open (`OI-REGSTRAT-01`), and whether T1 is a medical device there is open (`OI-REGSTRAT-02`). No other locked decision changed.**

**What changed.** The §1 tier table's Regulatory cells read "FDA-exempt wellness (US); EU/EEA, UK and Canada targets, device status open (`OI-REGSTRAT-02`)" for T1 and "FDA 510(k) target; EU/EEA, UK and Canada targets, routes open (`OI-REGSTRAT-01`)" for T2. The detail is in `docs/reference/regulatory-strategy.md` (each market's route in law for T2, and for T1 whether it is a device at all, as an engineering reading for regulatory counsel to confirm) and `NP-PMS-001` §8 (post-market duties outside the US for both tiers, required, not yet specified, `OI-PMS-05`).

**Why.** The principal, 2026-12-08, answering `OI-PRIV-85` P1 and P2 (`docs/human-input/oi-priv-85-warranty-retention-periods.md` §2): T1 and T2 both launch in the United States, the EU/EEA (every member state at once, with the EEA states), the United Kingdom and Canada; then, asked to, the principal had the regulatory strategy updated for T2 and for T1 in all four. Until then the strategy was the 510(k) and the US general wellness policy alone, and `NP-PMS-001` §8 said EU CE marking was not in it. The US general wellness policy is FDA enforcement discretion with no counterpart in the other three markets' law, and EU MDR Annex XVI brings non-medical brain stimulation into scope, so T1 may be a Class III device in the EU/EEA; the product choice that raises is the principal's, after counsel. Nothing costs or schedules the three new markets for either tier, and the T2 clinical cloud is still specified as HIPAA and FHIR R4 (§3), all carried in the two open items.

**Rev 100 (2026-12-07) — §4.2: until the Oz detector is built the goggles refuse photic driving at 1–65 Hz, not 1–60 (`OI-FWHUB-40`, the principal, 2026-12-07). No other locked decision changed.**

**What changed.** The EEG + Visual interlock row of §4.2 states the interim refusal as 1–65 Hz and cites `OI-FWHUB-40`. `VISUAL_HIGH_RISK_MAX_HZ` in `common/npps/constants.json` is 65, generated into the apps and the firmware; `REQ-FWHUB-65` and `-66` in `NP-FW-HUB-001` carry the edge.

**Why.** of 170 photosensitive patients 49 % responded at 50 Hz, 15 % at 60 Hz and 4 % at 65 Hz, the highest rate plotted (Harding and Jeavons 1994, Fig. 3 of Jordan and Vanderheiden, ACM TACCESS 2024;17(3), PMC11872230, read in full 2026-12-07), the same data that set the lower edge at 1 Hz on 2 %. 60 Hz was where the European laboratory method stops testing, a limit of the test and not of the response. ISO 9241-391 allows flashing only above 65 per second (as Jordan and Vanderheiden report it). The 2005 Epilepsy Foundation review's abstract gives 1–65 Hz; its full text is still not read. The data stops at 65 Hz with 4 % still responding, so the edge is the end of the evidence, not a measured safe rate.

**Rev 99 (2026-12-08) — §4.2: the EEG + Visual interlock row says the goggles also refuse EMDR alternation whose flash rate across both eyes is in the 1–60 Hz zone (`OI-FWHUB-41`, the principal). No other locked decision changed.**

**What changed.** The row's interim control, until the Oz detector is built and validated, now reads: the goggles refuse photic driving at 1–60 Hz outright, and EMDR alternation whose flash rate across both eyes is in that range (two flashes per left-right cycle, so a cadence of 0.5 Hz or more). The rule is `NP-FW-HUB-001` `REQ-FWHUB-65` (b) and `REQ-FWHUB-66`, and the validator's `NP-NPPS-REF-001` `REQ-NPPS-14` (h).

**Why.** EMDR was exempt as "not driving at `freq_hz`", but it alternates the lenses at up to 25.5 Hz and nothing checked the cadence. No source exempts one-eye or alternating flashing: covering one eye reduces the risk and does not remove it (Fisher et al., *Epilepsia* 2022;63:739-68), and each eye's flash reaches both hemispheres, so the principal ruled that the rate is counted across the field (over per eye, refusing every cadence, or keeping the exemption). The shipped `10-ptsd-emdr-support` (1 Hz) is left as authored and is refused. Evidence: `NP-RM-001` hazard input (4).

**Rev 98 (2026-12-07) — §17: one recorded exception, the codebase tutorial, whose text lives in `tutorial/locales/<bcp47>.json`, in the apps' eleven locales, never in `locales/` (the principal, 2026-12-06). No other locked decision changed.**

**What changed.** §17 gains a last bullet. The tutorial's code carries only keys, as the apps' code does, but its text lives in its own files, and its page reads the git-ignored `tutorial/generated/locales.js` that `bun scripts/sync-locales.ts --tutorial` builds. Rule 6 of `scripts/check-locale-strings.ts` holds the tutorial to it: no text in its code, every key in its own English file, and the same keys in all eleven locale files. `docs/reference/localization.md` §17.4 and §17.6 hold the detail. §17's opening sentence is unchanged, and the bullet ends "No other target is excepted", so the exception is not a precedent.

**Why.** The tutorial teaches the architecture and changes whenever it does. Its text is not controlled like the apps' text and needs no legal or regulatory review, so it stays out of the apps' locale files, the translation ledger, translator exports and the app bundles, while it offers the same languages. §17 called `locales/<bcp47>.json` "the only committed copy", which the tutorial's committed locale files contradicted while the exception was written only in `localization.md`.

**Rev 97 (2026-12-06) — header: the front-matter fields (Project, Revision, Status) are separated by blank lines instead of trailing-space hard breaks. No locked decision changed.**

**What changed.** Formatting of the three header lines only, to match `docs/FRONT_MATTER_TEMPLATES.md` rule 6 (each field on its own line, with a blank line between fields), applied across the document set in the same change.

**Why.** Trailing two-space hard breaks are invisible, editors strip them, and the assign-revisions workflow rewrites a `**Revision:**` line whole; a blank line is the one separator that survives all three.

**Rev 96 (2026-12-04) — §6.0: the open item for telling parties apart at the presence gate is `OI-PRIV-89`, not `OI-PRIV-85`. No locked decision changed.**

**What changed.** The last bullet but one of §6.0 cites `OI-PRIV-89`. The item was raised as `OI-PRIV-85` in Rev 94's change (stevehickman/NeuroPulse#1196) while `OI-PRIV-85` was being raised in parallel for the warranty registry's retention periods (stevehickman/NeuroPulse#1186), which merged first and keeps the ID.

**Why.** Two open items with one ID make every citation of either ambiguous. The earlier history entry still says `OI-PRIV-85`, as history.

**Rev 95 (2026-12-03) — §6.4 (new): one consent to treatment covers every modality until counsel directs that a modality needs its own; the separate IRLT consent is retired. No other locked decision changed.**

**What changed.** A new §6.4 points at `NP-SW-001` §6.3.10. One screen states what is known about each modality, grouped by modality, and the person consents in general or modality by modality. `.npps` protocols may use any modality. A protocol that uses a modality without consent is refused, never run in part, and the app offers the consent screen. The protocol menu shows red, grey, yellow or green, the worst first. The EEG biometric-data consent stays separate. The wording is a draft pending Clinical review.

**Why.** The separate IRLT consent came from privacy finding HIGH-04 (`NP-PRIV-001`) and was locked in `NP-FW-EMMC-002` §F.1 before counsel had answered whether IRLT needs a consent apart from session consent (RISK-03 Q-13 (c), never asked). The principal ruled on 2026-12-03 that until counsel says so there is one consent to treatment, covering every modality, with each modality's known issues stated on it.

**Rev 94 (2026-12-01) — §6.0: a user's move has no effect on the warranty owner's data, which opens only when the owner logs in through the presence gate; one login serves both roles, and the first party at the gate with a helmet is its owner by default (the principal, 2026-11-30 and 2026-12-01, `OI-PRIV-63`). No other locked decision changed.**

**What changed.** Two bullets join §6.0 after the one on the owner's separate store. The first: the owner's keys (`np.warranty-owner.records`, `np.shdr.device-token`) are a list of their own in `common/npps/migration-keys.json`, sealed under a second keystore key on every host (`PlatformServices.ownerKeyStore`, `ProtectedStorage.withOwnerTier`); a user's clear leaves them and the staged SHDR records, and an erase removes them; the owner's move carries all of the owner's data, a user's move only that user's, and an owner who is also a user may move both at once and any subset of the device's users without them present. The second: the owner's records open only at the owner's login, which is the presence gate; one login opens every role its person holds; the first party at the gate with a helmet is its owner by default and may decline, and until someone accepts each new party is offered the role; and if the owner consented in the past, SHDR uploads on connection with the owner absent. `REQ-SHDR-10` gains (e) to (l); `SWR-MG-09` and `SWR-MG-17` are amended.

**Why.** The principal, 2026-11-30, on the brief `docs/human-input/oi-priv-63-owner-records-on-a-users-clear.md`: "Why would warranty owner information / SHDR be tied to any user data? It shouldn't be." Before this, one user's move off a phone destroyed a clinic's records for every helmet the phone had met (NP-PRIV-ANALYSIS-007 L17), because the clear destroyed the one data key they were sealed under. On 2026-12-01 the principal added that the owner's records open only when the owner logs in, with one login for a person holding both roles, the presence gate as the login for owners and users alike, and the owner role assigned by default to the first party at the gate; and that a past consent uploads SHDR on connection with the owner absent. Built: the owner's key, the records closed while the gate is locked, and the upload's exception. Not built: the owner's move, per-user moves, and telling parties apart at the gate (`OI-PRIV-20` (1), `OI-PRIV-59`, `OI-PRIV-85`).

**Rev 93 (2026-12-01) — §3 and §4.6: "Mode F" is renamed Invisible Retinal Light Therapy (IRLT); the operating modes are named, not numbered, defined as built, and recorded as not mutually exclusive. No other locked decision changed.**

**What changed.** §3's modality ⑧ says Invisible Retinal Light Therapy (IRLT) where it said Mode F; the rename runs through the documents, identifiers, NPPS tokens (`mode_f` → `irlt`, `enable_mode_f` → `enable_irlt`), the shipped protocol, the goggle firmware's field and gate (`irlt_enable`, `NP_IRLT_REGULATORY_CLEARED`), the SHDR schema and the user-facing strings. §4.6 names the four operating modes (Connected, Programming, Autonomous, Download) without numbers. **Connected** is any connection to a device, over USB-C, Bluetooth or Wi-Fi alike (only Bluetooth is built). **Autonomous** is the helmet running with no device connected, started from a run control on the helmet that runs the last loaded protocol (the principal's ruling of 2026-11-23, `OI-PRIV-31` §1a; not built, `OI-FWHUB-42`). The four are not mutually exclusive states (NP-FW-HUB-001 §5.1a).

**Why.** "Mode F" and "Mode 1" to "Mode 4" say nothing about what they name (the user, 2026-11-30); Invisible Retinal Light Therapy is the name NP-FW-EMMC-002 §F.1 already required on the consent screen. The word "mode" implied a state machine of four exclusive states; the code has none: the hub has one state machine (the session runner) and, separately, whether a device is connected. The user defined Connected and Autonomous on 2026-12-01; Autonomous start was already ruled (2026-11-23) and the firmware has no path for it, so it is recorded as not built.

**Rev 92 (2026-12-01) — Document map: any document for a party outside NeurOne lives in `docs/external-facing/` (formerly `docs/user-doc/`), or is listed in its README if controlled. No other locked decision changed.**

**What changed.** One row in the subject-documents table: documents for users, warranty owners, testers, clinicians and researchers live in `docs/external-facing/`, and every one ships in each installation package (`scripts/stage-user-docs.ts`). The directory was `docs/user-doc/`.

**Why.** The user asked for clinician and researcher data guides and set the rule that every document going to a party outside NeurOne belongs in one directory, renamed because its readers are more than users. Recording it in the document map makes the next author put an external document there.

**Rev 91 (2026-12-01) — §4.5: the hub NTC ageing estimate logged in SHDR is marked specified, not built (`OI-HUB-C24`). No other locked decision changed.**

**What changed.** §4.5 said "NTC aging estimate logged in SHDR" as if built. It now says a hub NTC ageing estimate logged in SHDR is specified, not built, and names the open item that tracks building it.

**Why.** PR #1138 (`OI-SIMFW-24`) verified that the main processor has no reading of the hub NTC: only the safety MCU reads it (`np_thermal_interlock.c`, the hub cutoff), no SPI frame carries a temperature, and no supercapacitor ageing model or SHDR record exists. It raised `OI-HUB-C24` (`NP-HW-HUB-001` §11) and corrected `docs/reference/hardware-detail.md` §4.5 to "specified, not built"; CLAUDE.md is changed only through this section, so the core file is brought into line here, on the principal's instruction (2026-12-01).

**Rev 90 (2026-11-30) — §4.2: until the Oz detector exists, the goggles refuse photic driving at 1–60 Hz, not 3–60 Hz (`OI-FWHUB-38` part 2; the principal, 2026-11-30). No other locked decision changed.**

**What changed.** The EEG + Visual row of the §4.2 interlock table names the refusal zone as 1–60 Hz. The edge is `VISUAL_HIGH_RISK_MIN_HZ` in `common/npps/constants.json`, generated into the firmware's `NP_VISUAL_PPX_RISK_MIN_HZ`; `REQ-FWHUB-65` and `-66` refuse every whole-hertz photic drive from 1 to 60 Hz, so only continuous light and 61 Hz and above remain. EMDR and retinal PBM are unchanged, and no predefined protocol drives the goggles photically (their 20 and 40 Hz blocks were removed under `OI-NPPS-LIMITS-01`).

**Why.** The 3 Hz edge was the broadcast and web rule of 3 flashes per second (ITU-R BT.1702, Ofcom, ISO 9241-391, WCAG 2.3.1). Those rules count flashes on part of a screen and set an acceptably small risk, not a safe level. The photosensitivity data has no break at 3 Hz: about 2 % of photosensitive patients respond at 1 Hz, 2 % at 2 Hz and 3 % at 3 Hz (Harding and Jeavons 1994, as replotted by Jordan and Vanderheiden, *ACM TACCESS* 2024), and 4 of 48 untreated patients responded at 2 Hz (Kasteleijn-Nolst Trenité et al., *Drugs Real World Outcomes* 2025). The principal chose 1 Hz over 2 Hz because the data does not separate the two.

**CORRECTION to the Rev 89 entry below (2026-12-02) — one of its two citations is withdrawn. CLAUDE.md is not changed by this correction; it corrects the record, not the file.**

Per this file's own rule, the Rev 89 entry below is left as written. Its **Why** cites Fisher et al., *Epilepsia* 2005;46:1426-41 for about 49 % of photosensitive patients responding at 50 Hz and 15 % at 60 Hz. That figure came from secondary summaries, the paper could not be read, and it was **withdrawn** when the citations were checked (`OI-FWHUB-38` part 1, closed 2026-11-30, GitHub #1127). The 60 Hz edge now rests on the European method's series, which runs to 60 Hz (Kasteleijn-Nolst Trenité et al., *Epilepsia* 2012;53:16-24), and on the Epilepsy Foundation's updated review, "Provocative flash frequencies vary from 3 to 60 per second" (Fisher et al., *Epilepsia* 2022;63:739-68), both read in full. The 2005 review's abstract gives a range of 1–65 Hz; whether the edge should reach 65 Hz is `OI-FWHUB-40`. The current text is `NP-FW-HUB-001` `REQ-FWHUB-65`. The lower edge has since moved to 1 Hz (Rev 90, above).

**Rev 89 (2026-11-26) — §4.2: until the photoparoxysmal detector is built, the goggles refuse photic driving at 3–60 Hz, not 3–30 Hz, so the 40 Hz gamma protocols are refused too (the principal, `OI-FWHUB-37`). No other locked decision changed.**

**What changed.** The EEG + Visual interlock row of §4.2 says the goggles refuse photic driving at 3–60 Hz outright, the 40 Hz gamma protocols included, until the Oz detector is built (`REQ-FWHUB-65`, `-66`). The firmware, the shared constants, the validator, the apps' strings and the tests carry the same edge.

**Why.** The 30 Hz edge had no source (`UC-121`). The photosensitivity literature puts the range at up to 60 Hz: the European photic-stimulation method tests to 60 Hz (Kasteleijn-Nolst Trenité et al., *Epilepsia* 2012;53:16-24), and about 49 % of photosensitive patients respond at 50 Hz and 15 % at 60 Hz (Fisher et al., *Epilepsia* 2005;46:1426-41). Cognito's HOPE Phase 3 trial of 40 Hz light and sound added a weak signal: seizures in 0.9 % of the active arm vs 0.3 % on sham. The principal chose to widen the zone over keeping 30 Hz with screening and a warning, because most photosensitive epilepsy is undiagnosed until a first seizure. The citations are checked by `OI-FWHUB-38`.

**Rev 88 (2026-11-23) — §23: one recorded exception, recovery USB DFU, which carries a signed firmware image in plaintext on four conditions. No other locked decision changed.**

**What changed.** §23 gains one bullet. Recovery USB DFU (`firmware/bootloader/src/np_dfu.c`) is excepted from the encryption rule on four conditions: it stays download only; every image passes the Ed25519 check and the rollback floor (`REQ-SW02-15`) before any bank write; it carries nothing but a signed firmware image; and it is revisited when the `OI-SIMFW-71` secure channel exists or firmware secrecy becomes a requirement. The detail is in `NP-FW-HUB-001` §2.5. No other path is excepted.

**Why.** The principal accepted the recommendation of `docs/human-input/oi-priv-32-firmware-rollback-floor-and-dfu.md` §6 (`OI-PRIV-32` (NP-PRIV-ANALYSIS-004), Finding M6). DFU carries no user data, so encryption serves no privacy purpose; the signature and the rollback floor stop injection; image secrecy would cost a key resident on every device and more code in the last-resort recovery path. DFU has never been encrypted, so the exception lowers no protection.

**Rev 87 (2026-11-21) — §5.3, §6.3: the study audit trail is UHDR, the research store is keyed to study ID only, a study declares up front whether it needs tracking over time, and research requests are published to subscribed devices, a device subscribing only while it is the current device for one of its users (the principal, `OI-PRIV-07`, `OI-PRIV-67`, `OI-PRIV-68`, `OI-PRIV-70`). No other locked decision changed.**

**What changed.** §5.3's last sentence said study ID, descriptor hash, transmission timestamp and byte count are logged in SHDR; it now says the audit trail, with the enrolment and withdrawal days, is UHDR on the device and never uploaded, and that no device identifier reaches the research store. It gains the tracking declaration: a study states up front in its signed descriptor whether it needs tracking, the default is none, and a study that declares it sends an identifier unique to the person and the study, with plain-words consent and k-anonymity on the linked series. §6.3 no longer says NeurOne builds an invitation list from device ID and contact preferences. A request is published to every subscribed device and nothing at the server is filtered by topic, category or consent. A device subscribes only while it is the current device for at least one of its users, one subscription per device, and the subscription says nothing about consent, any user or any study. The device compares each user's consents with the request on the device. A person is current on the last device they registered, and a move publishes a signed notice that retires the old one. Delivery is a platform push, which the push service can see, accepted.

**Why.** §5.3 conflicted with the §5.1 defining test: a study ID resolves to a disease-category study and a withdrawal day is a personal decision, and under the device-linked SHDR token the log would tell the fleet database which wearer is in which study. Studies do not need device data, and the one use found for it, stopping one person's UHDR being loaded from several devices, is met by delivering only to the current device. Researchers sometimes need to follow a participant across tranches, so a study may declare tracking, but only up front and for good. An earlier form of §6.3 kept a per-person record at the server and had the server learn who consented to some research, which is the leak `NP-SW-PORTAL-API-001` §3 existed to prevent, so everything about the person moved onto the device. The principal's rulings, 2026-11-20 to 2026-11-22.

**What it leaves.** Nothing is built beyond the superseded notice in the core (`SWR-MG-34`): no subscribe, publish, fetch or restore consent step exists, and the study service's side is `OI-CONSENT-07`. The IRB adviser's answer on what a researcher must show to declare tracking, and on the `NP-IRB-001` §5 exemption for a coded identifier, is open (`docs/human-input/oi-priv-70-tracking-declaration.md`, not sent). Delivery to a non-running macOS app is not shown to work, and the push limits for APNs and FCM are unconfirmed (`OI-PRIV-68`). The §1 to §6 and §16 to §23 numbering is unchanged.

**Rev 86 (2026-11-22) — footer and Document Map: a `completed-decisions.md` entry, an edit of `pending-decisions.md`, this file's revision number and its history entry are written in the PR's revision fragment and applied when the PR merges. No locked decision changed.**

**What changed.** The footer said to log a changed decision in `docs/status/completed-decisions.md` and add an entry here, and every PR did both by hand, setting this file's `**Revision:**` and its row in the `NP-DHF-001` index as well, and edited `docs/status/pending-decisions.md` in place. Now each goes in the PR's revision fragment (`docs/revisions/pending/<slug>.md`): the decision-log entry in its `## LOG` section, the history entry in its `## CLAUDE.md` section (whose first paragraph opens with the revision and date as tokens), and the open-items edit as `## OPEN` hunks, which `bun scripts/assign-revisions.ts --convert-open` writes from an ordinary edit of the page. When the PR merges, the `assign-revisions` workflow applies all of them, as it already numbered controlled documents. A hunk is found by the text of the lines it replaces, so an edit to the next item does not disturb it. The Document Map names all three. `check-revision-fragments` fails a PR that adds a log entry by hand (rule K), that changes this file without a `## CLAUDE.md` section or numbers it by hand (L), or that edits the open-items page directly (M), and dry-runs every pending `## OPEN` edit (N), so two PRs that change the same item fail on the second PR, not on `main`. In mode `hand` authors do all of it by hand as before.

**Why.** The log is append-only with every entry at its end, this history is newest-first with every entry at the top of "Current revision", and the open-items page has one item per line, edited in place. Git refuses two branches' changes to the same or adjacent lines, so any two PRs that logged a decision, changed this file, or changed neighbouring open items conflicted, and the second to merge resolved it by hand; two that changed this file also took the same revision number. That is the collision that moved revision numbers to merge time on 2026-11-02. With `main` now requiring a branch to be up to date before it merges (`OI-SWCI-53`), each merge sent every other such PR back to resolve it.

**What it leaves.** Prose and tables in other documents still merge as git merges them. This revision is the first numbered by the workflow, and this fragment's own edit of the open-items page header the first applied that way. The §1 to §6 and §16 to §23 numbering and every subsection number are unchanged.

**Rev 85 (2026-11-20) — §18: an economic reason also justifies a bound, and the reasons rank (the principal). No other locked decision changed.**

**What changed.** §18's paragraph on derived bounds named three reasons a limit may rest on: research literature, an external standard, and a mechanical or implementation reason. It now names a fourth, an economic reason, with regulatory equivalence as the example, and ranks them: research is strongest, an economic reason is weaker, and either is better than none. An economic bound carries its reason and its cost of change beside it.

**Why.** Asked whether the cervical VNS 1–25 Hz range should go for want of research, the principal ruled that an equivalence argument is an economic reason, not a research one, and still a reason, so the bound may stand if what it costs to change is on record. The range rests on the 510(k) equivalence to gammaCore's fixed 25 Hz (`NP-REG-CVNS-001` §3.2). Its reason and cost of change are now written in `common/npps/constants.json`, `np_cvns_config.h` and the compiler.

**What it leaves.** The cost of changing the cervical VNS range has not been estimated; the notes say so. The authoring ranges listed in `UC-082` (TMS, clinical tACS and audio beat) have no reason of any kind yet and are not changed by this revision. The §1 to §6 and §16 to §23 numbering and every subsection number are unchanged.

**Rev 84 (2026-11-20) — §6.0: warranty-owner consent is per helmet, and the warranty owner's data has its own store that never travels with a user's (the principal, `OI-PRIV-04`). No other locked decision changed.**

**What changed.** §6.0 gains two bullets. Consent to SHDR upload is recorded per helmet; consent for one helmet opens nothing for another; revoking it ends that helmet's characterisation enrolment. The warranty owner's data (helmet health data, the owner's consents, the study enrolment) is kept in a store of its own, is backed up, restored and transferred independently of any user's data, and is collected on one warranty-owner page that is the first page when a new helmet is registered.

**Why.** The privacy review of `common/` found one consent flag per install while uploads are per helmet, so one owner's consent sent another owner's device record (a clinic's helmet on a patient's phone), and found the study enrolment carried to a new phone inside the user's migration and health-data backup. The principal ruled (2026-11-20; brief `docs/human-input/oi-priv-04-warranty-consent-per-helmet.md`): per helmet (Q1); the old single flag counts as not granted and the owner is asked again (Q2); a revoke ends enrolment and enrolment is per helmet (Q3); and, on Q4, that helmet health data and study enrolment are not related to users and do not move with user data, that the warranty owner has a separate store and a separate page, and that the two kinds of data are backed up, restored and transferred independently. In a clinic several users share a helmet and the owner may never wear it; at home the owner is usually also a user and the two may run in parallel.

**What it leaves.** Built: the per-helmet store and gates in the Kotlin core, the screen's per-helmet choice, and enrolment out of the user bundles (`REQ-SHDR-08` to `-10`). Not built, `OI-PRIV-20`: the owner's own backup, restore and transfer; the page as the first step of registering a helmet (no registration flow exists); a helmet identity that survives a change of phone; whether the owner's records are readable while the app is locked; the Swift app's gates. The §1 to §6 and §16 to §23 numbering and every subsection number are unchanged.

**Rev 83 (2026-11-19) — §18: a derived bound is a function of its foundational value, and a fixed foundational value states why (the principal). No other locked decision changed.**

**What changed.** §18 gains one paragraph. A limit rests on research literature, an external standard, or a mechanical or implementation reason; with none of these it is a default and is not enforced. A bound that follows from another value is computed from it and moves with it. A foundational value that is fixed carries the reason beside its definition.

**Why.** Setting the HD-tDCS session range (120 to 1,800 s) as defaults left one real bound: a session needs a ramp up and a ramp down. The principal ruled that the minimum is a derivative of the ramp, so it changes when the ramp does, and that the same holds wherever a derived bound exists. Implemented as `np_hd_min_session_s(ramp_s)` with the ramp fixed at 30 s for the hardware-specified tDCS ramp (`NP_TDCS_MIN_RAMP_S`).

**What it leaves.** Existing derived bounds elsewhere are not audited by this change. The §1 to §6 and §16 to §23 numbering and every subsection number are unchanged.

**Rev 82 (2026-11-19) — §5.3: suppression is the device's fixed rule, not a descriptor field, and a descriptor carries an expiry day (the principal). No other locked decision changed.**

**What changed.** §5.3 said a signed study descriptor carries "k≥10, date rounding ≥1 week, suppression rules". It now says the descriptor carries k, the date rounding and an expiry day the issuer signs, and that suppression is the device's own rule, the same for every study: a record whose group is smaller than k is dropped, not sent. `docs/reference/data-architecture-detail.md` §5.3 steps 1 and 2 are changed to match.

**Why.** `OI-PRIV-06` point 5 found that `ConsentEngine.admit` could check neither suppression rules nor a descriptor's age, because the descriptor had no field for either. No document says which quasi-identifiers exist to suppress, so a per-study rule had no vocabulary to be written in. Asked on 2026-11-19, the principal chose the fixed device rule over a signed list. The expiry is the issuer's to set because how long a study recruits is the study's fact; a maximum age chosen on the device would be a number with no derivation (§18).

**What it leaves.** The rule is stated as `REQ-CONSENT-13` (e) and is not built: no extractor exists (`OI-CONSENT-07`). Naming quasi-identifiers per study can return with the extractor's design, as a new decision. The expiry is built: it is in the signed canonical form (`NP-STUDY-DESCRIPTOR-V2`, `NP-SW-PORTAL-API-001` §4a) and `admit` refuses a descriptor past it (`REQ-CONSENT-09` i). The §1 to §6 and §16 to §23 numbering and every subsection number are unchanged.

**Rev 81 (2026-11-11) — §22: the hub's main processor may include `no_std` Rust (the principal). No other locked decision changed.**

**What changed.** §22's bullet "The hub firmware is C (§4.1, §4.2)" now also says the main processor's firmware may include `no_std` Rust, and never the safety MCU's. `docs/reference/engineering-rules.md` §22 detail and `docs/np_soup_kotlin_001.md` said the same thing in their own words and are changed to match. Nothing else in this file changed.

**Why.** The principal answered the first question of the end-to-end encryption feasibility study (`docs/np_sim_fw_001.md` §29, `OI-SIMFW-71`): hub firmware language can include `no_std` Rust. The build probes there show the crypto primitives (AES-GCM, HKDF, HMAC, SHA-2, X25519, Ed25519) compile without `std` for the main processor's Cortex-M7, and `spake2` and `hpke` need an allocator and an entropy hook, so the ruling lets the hub share its crypto with `common/npps-core` instead of carrying a second implementation in C.

**What it leaves.** The ruling names the hub and the principal did not name the safety MCU, so the safety MCU stays C (IEC 62304 Class C, bare-metal, MISRA C:2012); extending it is a separate decision. Nothing is built: `npps-core` is not `no_std` and splitting out the crypto is `OI-SIMFW-71`. A new crate joins `docs/np_soup_rust_001.md` in the change that adds it (§22). The §1 to §6 and §16 to §23 numbering and every subsection number are unchanged.

**Rev 80 (2026-11-11) — new §23: every upload and download is encrypted, on every transport; a locked invariant (the principal). No other locked decision changed.**

**What changed.** CLAUDE.md gains §23 and one Document Map row (`docs/np_fw_hub_001.md` §2). The rule: every upload to and download from the headset or control hub is encrypted on every transport, with no unencrypted path for protocols, session data, logs, configuration, calibration, firmware or user data. The section states that encryption does not replace the signature of §4.2, that a path counts as conformant only once it is shown to be encrypted, that USB-C CDC (no link-layer encryption) is not assumed covered, that protection only goes up, and that the keys are held by the two ends and never by NeurOne. The footer's section range reads §1 to §6 and §16 to §23. Nothing else in this file changed.

**Why.** The principal's reasons were data privacy and hardening the system against malware injection. The question arose from `OI-SIMFW-62` (should the protocol upload require an encrypted link), which the principal answered with a rule for all transfers, then asked to make a locked invariant.

**What it leaves.** The layer is not decided: whether the encryption is at the BLE link or end to end across BLE and USB-C. Link encryption on every BLE upload and download characteristic is the part that holds under either answer and is being built (`OI-SIMFW-62`); end-to-end payload encryption, which USB-C needs, is an open item with its design questions (key agreement, where the crypto lives, the framing, the OTA path). So the invariant states the rule and the gaps are listed in the owning file, not claimed closed. The §1 to §6 and §16 to §22 numbering and every subsection number are unchanged.

**Rev 79 (2026-11-05) — §4.2: the Oz photoparoxysmal detector is stated as not built, and the goggles refuse photic driving at 3–30 Hz until it is. A limit's enforcement changed; no limit figure changed.**

**What changed.** The EEG + Visual row of the §4.2 interlock table said the interlock was "Oz electrode, <200ms, clinician-unlock for 3–30Hz". It now says the detector is not built and gives the interim control: the hub refuses photic driving (modes 0 and 3) from 3 to 30 Hz, inclusive, with no unlock path (`REQ-FWHUB-65`). Nothing else in this file changed.

**Why.** Looking for who produces the runner's `NP_EV_EEG_PPX` found that nothing detects a photoparoxysmal pattern and that the halt function, `np_mod_visual_ppx_halt()`, has no caller. The only live control was the protocol validator's check, an error only when the clinician limit `blockHighRiskRange` is set and a warning otherwise, and the hub enforced nothing. The principal ruled on `OI-FWHUB-29` (2026-11-05): option A (say so, and make the refusal hub-side), then option C (build the detector). Request and options: `docs/human-input/oi-fwhub-29-photoparoxysmal-detector-not-built.md`; logged in `docs/status/completed-decisions.md`.

**What it leaves.** The detector (option C) is owed and waits on a clinically defined detection criterion (`docs/human-input/oi-fwhub-29-c-detection-criterion.md`). The clinician unlock does not exist until it does. One shipped protocol is affected: `protocols/predefined/13-focus-prime.npps` drives its visual block at 20 Hz, so the hub refuses that block. §1 to §6 and §16 to §22 and every subsection number are unchanged.

**Rev 78 (2026-11-03) — Document Map: revision numbers are no longer written by authors. No locked decision changed; one row added.**

**What changed.** The Document Map's subject-documents table gains one row, pointing at `docs/revisions/README.md`: a PR that changes a controlled document writes a fragment under `docs/revisions/pending/`, never a revision number, a history row or a `Rev` cell in the `NP-DHF-001` index. Nothing else in this file changed.

**Why.** Sessions working in parallel took the same next integer and the second to merge had to renumber (the DHF index was touched by 125 commits in two weeks). The principal chose to have a script assign the number when the change merges (`docs/human-input/np-qms-dc-001-revision-assignment.md`, logged in `docs/status/completed-decisions.md` on 2026-11-02, `NP-QMS-DC-001` Rev 3 §8.2, in force since `docs/revisions/policy.json` was set to `assign-at-merge`). A session that reads this file first now learns the rule before it hand-numbers a change, which `check-revision-fragments.ts` would reject.

**What it leaves.** CLAUDE.md's own `**Revision:**` is still written by hand, because the file has no `**Document:**` serial and the assigner does not cover it. §1 to §6 and §16 to §22 and every subsection number are unchanged.

**Rev 77 (2026-10-30) — §3: the 1 Hz auricular VNS frequency floor is removed; any positive frequency is accepted. A limit changed; the charge ceilings, the 40 mA stop-gap and every interlock are unchanged.**

**What changed.** The `VNS (auricular)` row of the §3 table says there is no floor above zero. `VNS_MIN_HZ` is deleted from `common/npps/constants.json` and its generated outputs. The validator refuses a frequency of 0 or less and nothing else (`VALIDATE_MSG_VNS_HRV_FREQUENCYHZ`, text now "must be greater than 0 Hz"). The HRV taVNS gate (`np_hrv_tavns_init`, `np_hrv_session_config_t`) carried an integer-hertz `uint16_t`, which could not hold a sub-hertz value; it is now `uint32_t` millihertz (`tavns_freq_mhz`), the unit the hub wire field already used. The cervical device keeps its 1–25 Hz.

**Why.** The principal ruled on 2026-10-30 ("drop VNS_MIN_HZ to any positive frequency and retire UC-118 as an equivalence bound"), on the same ground as Rev 76: a safety bound must rest on evidence, and no source gave one for 1 Hz. Zero stays refused for a real reason, not an arbitrary one: 0 Hz is DC, which is the 150 mC/cm² per-session class and not the charge-balanced class this channel is declared in; the HRV gate also divides by the frequency. `UC-118` moves to the register's "Justified or retired" table.

**What it leaves.** The geometry check (two phases must fit in one period) and the zone model's mean-current-density boundaries (`UC-075`, `UC-076`, placeholders), through which frequency still enters. A lower frequency lowers mean current density, so removing the floor can only move a protocol toward the safe zone.

**Rev 76 (2026-10-29) — §3: the 25 Hz auricular VNS frequency ceiling is removed. A limit changed; the 40 µC/cm² per-phase charge ceiling, the 40 mA stop-gap and every interlock are unchanged.**

**What changed.** The `VNS (auricular)` row of the §3 hard-limits table loses "1–25 Hz" and says there is no frequency ceiling. `VNS_MAX_HZ` is deleted from `common/npps/constants.json` and its generated outputs; `VNS_MIN_HZ` (1 Hz) stays. The cervical device keeps its 1–25 Hz as `CERVICAL_VNS_MIN_HZ` and `CERVICAL_VNS_MAX_HZ`, because the gammaCore equivalence claim (`NP-REG-CVNS-001` §3) rests on it. The validator checks a floor only; the compiler no longer clamps to 25 Hz and writes the frequency in a **32-bit** field (`np_mod_vns_hrv_params_t.freq_mhz`, so the VNS block is 12 bytes, not 10, and a 16-bit field would have topped out at 65.535 Hz); the hub's HAL signature, the HRV taVNS gate (`np_hrv_tavns_init`) and the web editor's maximum follow. `REQ-VNSC-03`'s frequency clause is retired in place (§18). `NP_HUB_PROTO_VERSION` is not bumped (no descriptor has shipped; `REQ-FWHUB-10`).

**Why.** The principal ruled (2026-10-29, `OI-VNSCLIP-08`) that a safety bound must rest on evidence from the literature and that no arbitrary bound is kept. The only traceable origin of the figure is the cervical predicate's fixed 25 Hz, a substantial-equivalence argument; no document carries it to the auricular clip; the per-phase charge limit and the safety MCU's charge monitor contain no frequency term; and no source read states a safety or efficacy reason for it (register row `UC-070`, now in the retired table).

**What it leaves.** A waveform whose two phases cannot fit in one period is refused by the compiler, which is geometry and not a limit anyone chose. The app-side zone model still refuses a high frequency at a high current, through the mean current density (`UC-075`, `UC-076`, placeholder boundaries), so this change does not leave frequency unbounded in the compiler, only unjustified at those boundaries. The frequency-dependent dose (mean current, skin heating at the pad) is unanalysed in the repository and is not made safe by this entry. The clinician-limit editor in the shared UI (`LimitsTierEditor.kt`) still has a 1–25 Hz input range and needs a Gradle build to change.

**Rev 75 (2026-10-22) — CLAUDE.md slimmed again: §17, §21 and the Document Map. No design decision, limit or interlock changed.**

**What changed.** §21 no longer restates the tag syntax, parts mechanism or the checker's failure list; the header of `scripts/req-trace.ts` holds them. §17 folds its two key-naming bullets into one and points at `localization.md` §17.3. In the Document Map, the FAI, risk and tooling/review rows became one pointer to `np_art_001.md` (indexed in `np_dhf_001.md`), and the two `docs/reference/` rows became one. Every rule, section number and referenced file is kept.

**Rev 74 (2026-10-22) — CLAUDE.md slimmed (about 40 KB to 35 KB). No design decision, limit or interlock changed.**

**What changed.** §20 and §22 keep their rules; the layout, scope, generated-file, test-placement, UI-host, cryptographic-means and library-selection detail moved verbatim to `docs/reference/engineering-rules.md` (new Document Map row). §2 intro, §2.1 and §2.1a no longer repeat the preamble's "no price is set" constraint. §5.1 lost the ruling dates from the presence and "protection only goes up" bullets (the rules are unchanged; `REQ-PRES-09` and Rev 72/73 hold the history). The VNS ≤40 mA row lost its Rev 67/68 narrative (it is in `modality-stack.md`) and the §3 PBM "two controls" block was shortened to the two controls and their open items.

**Why.** The core file loads every session; rationale, layout and history belong in the files it points to. Every section and subsection number is kept.

**Rev 73 (2026-10-21) — §5.1 records that UHDR data protection is never made weaker. A decision about the apps; no limit or interlock changed.**

**What changed.** One bullet in §5.1. The principal ruled, when asked whether the presence gate may be turned off, that it may not, and generalised it: UHDR protection is never weakened, now or ever, and making it stronger is fine. The gate has no turn-off, sealed UHDR is never moved to a key the device releases alone, an install that has the gate never falls back to an ungated or unsealed store, and the passphrase rule is never relaxed (`REQ-PRES-09` in `docs/np_app_presence_001.md`). An erase is the one thing that removes the gate, and the principal ruled it is not a weakening: it destroys the data the gate protected and returns the device to factory state.

**Why.** `OI-PRES-09` asked whether a gate that cannot be turned off was acceptable for a first release. The principal's answer was a rule rather than a release decision, so it sits in the core file where the next author will see it. The code agrees: the key interface lost its `disable()`, and a gated install that cannot open its tiers now holds data in memory instead of opening ungated.

**Rev 72 (2026-10-21) — §5.1 records that UHDR requires the person's presence on every platform. A decision about the apps; no limit or interlock changed.**

**What changed.** One bullet in §5.1 and one Document Map row. The principal ruled that reading UHDR on a phone, a computer or a browser requires the person's presence: the data key is bound to the device credential, asked at cold start and after a background timeout, with a passphrase on a host that has no credential, and only a short device tier readable while locked. The architecture, the requirements (`REQ-PRES-01` to `-07`) and the increments are in `docs/np_app_presence_001.md`.

**Why.** The audit of the SwiftUI app against the shared app found that no platform asks for presence: the data key is released by the device, and the SwiftUI app's biometric-derived key is never called. The principal asked that all platforms behave the same. **Nothing is built by this revision;** the bullet says so, so it does not read as a claim that the gate exists.

**Rev 71 (2026-10-21) — the Apple Watch app is retired, so §20 no longer lists watchOS among the apps. A scope correction; no design decision, limit or interlock changed.**

**What changed.** §20's list of apps that share files reads "iOS, Android, Windows, web". `app/watchos/` is deleted, and `scripts/check-shared-placement.ts` no longer names it as an app directory.

**Why.** The principal retired the Watch app on 2026-10-21 (`NP-APP-ROADMAP-001` Rev 9; the narrative is in `docs/status/completed-decisions.md`). A rule that names an app that no longer exists would send a reader looking for it.

**Rev 70 (2026-10-17) — §22 added: real-time and cryptographic code is Rust, in the shared core. A process rule; no design decision, limit or interlock changed.**

**What changed.** A new §22. Cryptographic and real-time work is written once in `common/npps-core` and reached by every platform; no JVM code runs on the helmet; unused and pre-release libraries are not added. A copyleft licence is allowed only if it does not oblige NeurOne's own code to become copyleft; its obligations are recorded in the SOUP record.

**Why.** The principal directed it on 2026-10-17 (issue #569), after the unused GPLv3 `org.signal:argon2` and two pre-release AndroidX libraries were found in the Android app and the cryptography was moved to the core (PR #612). The rules were recorded in `docs/np_soup_kotlin_001.md` §2a; this section makes them binding on later work.

**Rev 69 (2026-10-12) — §21 added: every test carries a tag naming the requirement it verifies. A process rule; no design decision, limit or interlock changed.**

**What changed.** A new §21, and a Document Map row for it. A test names its requirement in an `@verifies` tag; a test with no requirement to name means a row is missing and is written first, to §18's standard; tests are written for behaviour that exists, and a requirement for an unbuilt feature stays untested until the code that meets it is written; a test of one part of a requirement tags that part. `scripts/req-trace.ts --check` enforces it in CI.

**Why.** The principal asked (2026-10-12), after every test in the repository had been traced to a requirement (PR #572 and #573), that this hold for each test written from then on, and that tests be written only for requirements whose code exists. Without the rule the untraced-test count, which the CI gate holds at zero, would be the only thing keeping it true.

**Rev 68 (2026-10-08) — §3: a 40 mA auricular VNS current ceiling replaces the one Rev 67 removed. A limit changed; the 40 µC/cm² per-phase charge ceiling and every interlock are unchanged.**

**What changed.** The `VNS (auricular)` row of the §3 table states `≤40 mA`, a stop-gap. `VNS_MAX_MILLIAMPS` returns at 40.0 with its derivation in its note in `common/npps/constants.json`, `NP_VNS_MAX_CURRENT_UA` at 40000, and the validator's hardware check, the compiler's cap, the hub module's clamp, the taVNS gate and the web slider's maximum use it again. `REQ-VNSC-03` states 40 mA. The cervical VNS 2 mA is unchanged.

**Why.** The principal asked (2026-10-08) for the figure calculated from the known limits to stand until the question is decided. 40 mA is 40 µC/cm² × 0.5 cm² ÷ 500 µs: the strictest current the per-phase charge limit permits at any allowed pulse width. It rests on a provisional pad area (`UC-006`), it is not a sensory, heating or cardiac limit, and register row `UC-079` records it. Whether any ceiling is needed is GitHub #554, and whether the safety MCU should enforce a cap that depends on pulse width and frequency is #559. **This entry corrects Rev 67**, which removed the ceiling outright.

**Rev 67 (2026-10-08) — §3: the 2 mA auricular VNS current ceiling is removed. A limit changed; the 40 µC/cm² per-phase charge ceiling and every interlock are unchanged.**

**What changed.** The `VNS (auricular)` row of the §3 hard-limits table loses "≤2 mA". The constant `VNS_MAX_MILLIAMPS` (`common/npps/constants.json` and its generated outputs), the validator's hardware check (`common/npps-core/src/validate.rs`), the compiler's 2 mA cap in `encode_vns` (now the 16-bit wire limit), `NP_VNS_MAX_CURRENT_UA`, the hub module's clamp and the taVNS configuration gate's upper bound are deleted. `REQ-VNSC-03` is retired in place (§18). The cervical VNS 2 mA (`REQ-CVNS-04`) is a different device and is unchanged.

**Why.** The principal instructed it (2026-10-08). It had no recorded derivation (`OI-VNSCLIP-09`, register row `UC-072`), and every stroke taVNS dose in the three papers read exceeds it. `OI-ZONE-01` (c) had held the removal until an explicit instruction and an issue existed. **What it leaves:** the safety MCU's 40 µC/cm² per-phase monitor, which at 250 µs on the provisional 0.5 cm² pad permits about 80 mA, and the app-side zone model, which is advisory. Whether any ceiling is needed is [GitHub issue #554](https://github.com/stevehickman/NeuroPulse/issues/554). Removing a safety control is an ISO 14971 decision (§18), and Risk has not yet recorded it.

**Rev 66 (2026-10-07) — §20: `app/NeurOneUI/` is the one home of the cross-platform UI and `:core` is Kotlin Multiplatform. A placement note; no design decision, limit or interlock changed.**

**What changed.** §20 gains a paragraph for `app/NeurOneUI/`: the Compose Multiplatform module `shared/` holds every screen and the composition root, and `desktop/`, `web/` and `iosApp/` are thin hosts beside Android's activity. `app/android/core` (`:core`) is a Kotlin Multiplatform module (JVM, wasmJs, iOS), its sources under `commonMain`. Three paths the repository cites moved with it: `core/src/main` → `core/src/commonMain`, `core/src/test` → `core/src/jvmTest`, and the JNI entry points are `NppsJni`, not `NppsCore`.

**Why.** The principal asked (2026-10-07) for the UI of the Android, iOS, macOS, Windows and web apps to be functionally equivalent and, so far as possible, one codebase, with platform code only where an operating-system API forces it. The five UIs had drifted. That reverses the Android ISA constraint "Kotlin + Jetpack Compose, native only. No cross-platform wrapper", which was an Android-local choice and not a CLAUDE.md invariant, so the ISA records the reversal and `OI-UI-KMP-00` carries the decision. No safety architecture, consent rule or data-separation rule is touched: the UHDR/SHDR split, the two consent subjects and the safety MCU's ownership of every enable line are enforced in `:core` and firmware, which the move preserves (344 `:core` tests pass unchanged on the JVM).

**Rev 65 (2026-10-06) — §20 layout: `common/` also holds the NPPS field table and the shared NPPS core. A placement note; no design decision, limit or interlock changed.**

**What changed.** §20's layout paragraph said `common/` "holds the TypeScript the web app and the simulator bundle build from". It now also names `common/npps/fields.json` (the NPPS field table, as data) `common/npps-core/` (a Rust crate: lexer, `protocol` parser and hub-descriptor compiler) `common/npps-jni/` (its Android JNI binding) and `common/npps-ffi/` (its C ABI, for iOS and Windows).

**Why.** The same `.npps` file must mean the same on every app and the simulator (principal, 2026-10-06), and five hand-written parsers had drifted. The core is a file set shared by apps and a non-app artifact (the simulator), so §20 puts it in `common/`. every app's parser and descriptor compiler, and the simulator's parser, run on the core; the serializers and validators are still per-platform (`OI-NPPS-CORE-01`).

**Rev 64 (2026-10-05) — §20 extended: a file shared by an app and a non-app build artifact lives in `common/`. A placement rule; no design decision, limit or interlock changed.**

**What changed.** §20 was "shared app files, one home, `app/NeurOneShared/`". It is now two homes: `app/NeurOneShared/` for files shared only by apps, and **`common/` at the repository root for a file shared by an app and a build artifact that is not an app** (the simulator bundle, firmware). `scripts/` is not a build artifact, so a script reading a file does not make that file shared (principal, 2026-10-05).

**Why.** The simulator bundle (`simulator/js/vendor/npps-runtime.js`) is built from nine web sources that lived under `app/web/src/`, so a non-app artifact reached into an app's tree, the very pattern §20 forbids between apps. They moved: `lib/{helmetInventory,i18n,nppsParser,socketMap.generated,socketSet,wavelengthRules}.ts`, `locales/supportedLocales.ts`, `types/{limits,protocol}.ts`, plus the generated `generated/locales/*.json`.

**Consequences recorded.** (i) The generators write into `common/`: `sync-locales.ts` → `common/generated/locales/`, `sync-socket-map.ts` → `common/lib/socketMap.generated.ts`. (ii) `useTranslation()` was deleted from `i18n.ts`: it had no caller, and its `require("react")` could not resolve from `common/`. It had also been shipping a full React build inside the simulator bundle, which shrank from ~1,900 lines of vendored React to nothing. (iii) `check-shared-placement.ts` gained a non-app reach-in check and a `common/` reach-out check. `check-map2-shdr-boundary.ts` and `check-locale-strings.ts` now scan `common/`, which they would otherwise have stopped seeing. (iv) Tests of `common/` code moved with it (`i18n`, `socketSet`, `wavelengthRules`) and run under the web app's vitest; the serializer-dependent part of the wavelength-rules tests stayed in `app/web/src/lib/wavelengthRulesSerializer.test.ts`, because `common/` may not import an app. (v) The relevance lists in `web-ci.yml`, `codeql.yml` and `tooling-ci.yml` gained `common/**`.

**Rev 63 (2026-10-04) — new §19: the unjustified-choices register is kept current. A process rule; no design decision, limit or interlock changed.**

**What was added.** `CLAUDE.md` §19 and a Document Map row. The register is `docs/status/unjustified-choices.md`,
and its gate is `scripts/check-unjustified-register.ts` (`tooling-ci.yml` job `unjustified-register`).

**Why.** Choices with no derivation, no measurement or no checked source were scattered across open-item
rows in about thirty documents, firmware config headers, and `hardware/np_pbm_model.json`. Nothing
listed them in one place, so revisiting one meant knowing where it had been marked. The nearest
records each covered part of it: `pending-decisions.md` is organised by open item, `NP-CONV-001` §7.1.1 swept
requirement rows once and is closed, and the JSON tags only the PBM model.

**What counts as a justification (principal, same day).** A citation to an external source is one, so a choice that carries a citation has no row. Checking the citation against its source is a separate open item. The register moved four rows to its "Justified or retired" table on that basis. This entry was amended before Rev 63 reached `main`, so it still records what was believed when the revision was written.

**What the rule says.** Adding an unjustified choice adds a row in the same change. Justifying one
moves its row to the "Justified or retired" table with a link, and a row is never deleted. A row cites every
source that bears on it. The register is an index and the owning open item stays the record.

**What the gate can and cannot do.** It fails a firmware or hardware file that carries a `PROVISIONAL`,
`PLACEHOLDER`, `UNCALIBRATED`, `UNVALIDATED` or `NOT DERIVED` marker the register does not name, and a
register that cites an OI ID or path that nothing else records. It cannot see an unmarked choice, and the
register was seeded from a keyword survey (its "Not surveyed" section lists what was not read).

**What stays true.** Every section number is retained, and §18 is untouched: "could not find the
derivation" still means an open item, never a retirement.

## Earlier revisions

**Rev 62 (2026-10-04) — CLAUDE.md slimmed: detail relocated to the files that own it. No design decision changed.**

**What moved, and where.**
- **§3 "What the figures rest on"** → `modality-stack.md` §3. CLAUDE.md keeps the two PBM controls: the
  weighted sum is the whole average term at zero margin, and the 400 peak is a hazard control at
  1064 nm that may not be raised or retired while `OI-BIBPBM-03` is open.
- **§4.1 processor stack** (versions, clocks, memory, headroom, BOM delta, cycle counts) →
  `hardware-detail.md` §4.1. The invariants stay.
- **§4.2 cervical VNS interlock figures** → `REQ-CVNS-09` and `hardware-detail.md` §4.2 (a pointer).
  The row keeps the rule that detection and cutoff are stated separately (Rev 61).
- **§2.3** consumables rule → `commercial-model.md` §2.3, which already held the full text.
- **§2.1a** commentary → `commercial-model.md` §2.1a, which already held it.
- **§1** T1 → T2 list and **§6.2** layer table, trimmed to the invariants. `np_reg_upg_001.md` §7 and
  `consent-engine.md` §6.2 hold the rest.
- **Dates and revision parentheticals** removed from CLAUDE.md. They are in this file.

**What stays true.** Every section and subsection number is retained, and no limit, interlock or
hazard control was removed or reworded.

**Known follow-up.** `REQ-CVNS-09`'s source cell cites `CLAUDE.md` §4.2, which now points back at it.
The requirement's own row is where the figures live, so the cell wants a controlled revision of
`NP-HW-CVNS-001` to cite `NP-FW-CVNS-001` §5.3 and Rev 61 instead. That is not made here.

## Earlier revisions

**Rev 61 (2026-10-01) — §4.2's cervical VNS interlock row: detection and cutoff are stated
separately, and the detector behind them is redesigned. A principal decision, closing `OI-CVNS-12`.**

**What changed.** The row read *"HR change >15 BPM within 5s → GPIO cutoff <100ms"*. It now reads
*"HR change >15 BPM within 5s, ending ≥40 BPM → detected ≤18s from onset (8-beat mean vs an 18s
history) → GPIO cutoff <100ms from detection"*.

**Why.** The old row had two problems.
- **The 100 ms was unmeetable as written.** It gave a cutoff time and no detection time, so it read as
  100 ms from the change. The safety MCU's 8-interval mean needs several post-change beats before it
  can see a 15 BPM change. At resting rates that takes seconds, under any rule.
- **The rule did not catch the changes the row named.** `NP-FW-CVNS-001` Rev 9 found that the
  interlock's unconditional 5 s baseline refresh absorbed a step in transit. A 70 → 50 BPM fall, the
  RISK-25 hazard direction, was never cut.

The principal chose three things on 2026-10-01:
- a comparison against every 1 s snapshot of the mean from the last 18 s;
- a 40 BPM floor for the slowest final rate that must be resolved;
- this split wording.

**What it changes elsewhere, and what it leaves.**
- **The 18 s is derived, not chosen.** It is 1 s of snapshot phase, plus the 5 s this row allows a
  change to take, plus 8 intervals at 40 BPM (`NP-FW-CVNS-001` §5.3).
- **More nuisance cutoffs.** The old refresh hid artefacts as well as real steps
  (`NP-FW-CVNS-001` OI-CVNS-13).
- **Not re-scored.** RISK-25's re-score is still the Quality Lead's to make (`NP-RISK-002`
  OI-RISK2-08).
- **The other figures stand.** The 15 BPM threshold, the 100 ms, the 30 s lockout and the re-enable
  conditions are unchanged.

**Rev 60 (2026-09-29) — §3's PBM scalp row: the laser skin reference is adopted in full, and the
per-channel 200 mW/cm² is removed. A principal decision, closing `OI-HEXTILE-32`.**

**What changed.** The row read *"Time-averaged ≤ 200 mW/cm² per channel, and Σ Ēᵢ / (200 × C_A(λᵢ))
≤ 1 over the channels on one tile"*. It now reads *"Time-averaged Σ Ēᵢ / (200 × C_A(λᵢ)) ≤ 1 over the
channels on one tile (one channel alone: 200 at 660 nm, ≈ 329 at 808, ≈ 364 at 830)"*. The bullet that
called full adoption an open decision now records it, and the 400 bullet gains one sentence.

**Why.** Rev 59 held every wavelength to the reference's 660 nm value, which has no derivation of its
own at 808–1064 nm. The principal chose the reference in full on 2026-09-29, knowing that
`OI-BIBPBM-01`, `-03`, `-04` and counsel on RISK-03 were all still open. It lets Schiffer 2009
(810 nm, 250 CW) and Wang 2023 (820 nm) be refused only by what the hardware and code cannot yet do,
not by the average.

**What it changes elsewhere, and what it leaves.**
- **The 400 peak now carries load.** Above ≈ 850 nm, 400 < 200 × C_A, so the peak is what holds
  1064 nm to 400 and not 1000. The 400 has no recorded derivation, and §18 would normally retire such
  a figure. It is now a hazard control at 1064 nm, so it stays while `OI-BIBPBM-03` is open.
- **Zero margin at every wavelength**, not only at 660 nm.
- **The C_A figures gate code.** The pre-signing check (`OI-HEXTILE-31`) may not be released on
  unverified constants (`OI-BIBPBM-01`).
- **Scalp only.** The intranasal probe still has no exposure ceiling (`OI-NASAL-02`).
- The residuals are listed in `NP-HW-HEXTILE-001` D-10. No code constant changed, because the
  average check is not built.

**Rev 59 (2026-09-28) — §3's PBM scalp row: the 25 % duty cap is retired, and a PBM ceiling refuses a
protocol instead of reshaping it. A locked decision changed, by principal direction.**

**What changed.** The row read *"400 mW/cm² peak pulsed (≤25% duty, firmware-enforced) · 200 mW/cm²
CW"*. It now reads *"400 mW/cm² peak · 200 mW/cm² time-averaged (CW is where the two meet) · duty and
mode are the protocol's"*. A paragraph under the table states the rule: a ceiling refuses a protocol
and never reshapes it, and if the hardware cannot deliver a protocol inside the ceilings, the hardware
is redesigned.

**Why.** The principal, 2026-09-28: *"Protocols that require continuous irradiation require continuous
irradiation. Cycling on and off is a different stimulus and thus a different protocol"*, and *"the
on/off pulsing must be allowed at whatever duty cycle the protocol requires … If we cannot meet the
requirements of the protocols, then we need to redesign the hardware."* Prompted by
`NP-FW-HEXTILE-001` Rev 1 §5.5, which applied the 25 % cap to CW and so made every CW protocol
undeliverable as CW. The cap was in five places, and each one silently changed the stimulus:
- the NPPS language allowed only 1–25 %;
- `hubCompiler.ts` `dutyReg()` clamped with `Math.min`, so 50 % became 25 % with no error;
- the hub's `NP_PBM_DUTY_MAX_REG`;
- the tile spec;
- D-9's U4 (`REQ-TDRV-02`) held conduction to ≤ 50 %, which forbids CW in hardware.

The library had been authored around the cap. Schiffer 2009 and Wang 2023 were converted from CW to
10 Hz / 25 %, and every pulsed PBM protocol carries 25 %.

**What was kept, and what it rests on. Corrected before merge (2026-09-29).** As first drafted,
this revision kept "400 peak · 200 time-averaged" and applied the 200 to each channel on its own. It
said the 200 "keeps the bound it stood for". Neither figure had a recorded derivation (§13.1a). Then
`NP-BIB-PBMIRR-001` (GitHub #501) supplied the conventional reference. The laser skin exposure limit
is 200 × C_A mW/cm² time-averaged. It bounds the average, never a peak, and it **adds across
wavelengths on the same tissue**. So:
- **The per-channel draft was unsafe in combination.** 660 and 808 nm at 200 each would score 1.61
  against the reference, where the old 25 % rule held that pair to 0.8.
- **The row now carries both terms.** ≤ 200 per channel (the 660 nm value, held for every
  wavelength), and Σ Ēᵢ / (200 × C_A(λᵢ)) ≤ 1 over the tile's channels.
- **The 400 peak stays as a design figure** with no counterpart in the standards.
- **Adopting the reference in full is the principal's decision** (`OI-HEXTILE-32`). It would allow up
  to ≈ 329 at 808 nm. The C_A figures are unverified until `OI-BIBPBM-01`.
- **Still a relaxation, and stated as one.** A single-channel pulsed protocol may now average 200
  where the old rule allowed 100. At 660 nm that is the reference exactly, with no margin.
- **Each wavelength is independently controlled, but not independent for safety** (principal,
  2026-09-29). This was added to the same paragraph before merge, because it is the rule the
  per-wavelength language change will be built against.
- **The 42 °C attribution is corrected.** IEC 60601-1 states 43 °C (`OI-BIBPBM-03`), and the value
  itself is unchanged.

**What is not done.** The code, the language, the hub constant and U4 still clamp.
`NP-HW-HEXTILE-001` Rev 25 raises `OI-HEXTILE-30`, U4's redesign to bound the average and not the
conduction fraction. It also raises `OI-HEXTILE-31`: the language, the compiler, the hub, and
re-deriving the library from its sources. The hub clamp is the only firmware bound in force until the
average bound replaces it (CLAUDE.md §18: removing a hazard control is an ISO 14971 decision), so it
is replaced, not deleted. **Still the principal's:** Schiffer (250) and Wang (310) as run in their
trials are CW above the retained 200. Delivering them as CW needs that ceiling raised, which no
hardware change can do.

## Earlier revisions

**Rev 58 (2026-09-25) — §1's shielding principle stops claiming a measurement that has never been
made. No locked decision changed.**

**What changed.** One founding-principle line. It read *"only consumer brain wearable with measured
shielding"*. It now says the shielding is designed to be measured, that the dB figures are targets
until `EMF-1` runs, and that any "only" or "measured" claim waits on `OI-BIBEMF-01`.

**Why.** The same file's §4.3 already says *"no dB figure may be published as measured"*, because
`EMF-1` has never run. `NP-BIB-EMF-001` `OI-BIBEMF-01` found both load-bearing words unearned, and
`competitive-position.md` had already restated its copy line. §1 was the last place the core still
asserted it. GitHub #331 offered two ways to discharge `EMF-1`'s claim burden: measure, or restate.
Measuring needs a first article, which needs `MECH-1`, so this revision restates. **`EMF-1` stays
open, and what the public claim becomes is still `OI-BIBEMF-01`'s** (Marketing + Regulatory).
The same change supersedes `NP-TOOL-SHELL-001` with `NP-TOOL-SHELL-002`, which touches no CLAUDE.md
text, because the Document Map names neither.

## Earlier revisions

**Rev 57 (2026-09-25) — the Document Map's DHF row says what is now true: the DHF is the single
maintained index, and it is gated. No locked decision changed.**

**What changed.** One cell. It read *"source of truth where the status logs disagree; dedup is
`OI-CONV-07`"*. `OI-CONV-07` is closed (GitHub #394). Reconciling the three registers against the
files found the DHF itself incomplete: controlled documents had no index row, and Rev cells lagged
their files. The DHF was reconciled from each file's own front matter. `scripts/check-dhf-index.ts`
now fails CI on either defect, and `docs/status/document-register.md` is frozen as history, not
deleted.

**Why here.** A pointer that names an open item as the state of the index goes stale the day the
item closes, and the core is read in every conversation.

**Rev 56 (2026-09-25) — the core cut from ~46 KB to ~28 KB by removing text the owning files
already hold. No locked decision changed. Every section and subsection number is kept.**

**What changed.** Each section now states its rule and points to its file. Removed text includes the
rationale, the incident narratives, the figures and the per-field lists, which the owning files
already carried. Only one passage had no copy elsewhere, and it was moved rather than cut: §2.3's
statement of what counts as a measurement, together with its carve-out for service and calibration
intervals. It now opens `commercial-model.md` §2.3. The Document Map is now two narrow tables.
The largest reductions: §4.3 (Layer 4 deletion figures → `hardware-detail.md` §4.3), §5.1 (contents
lists and the fault-latch narrative → `data-architecture-detail.md` §5.1), §6.0–§6.3 (→
`consent-engine.md`), §17 (→ `localization.md`) and §18 (→ `np_conv_001.md` §7.1).

**What was kept verbatim.** The three live constraints, §2–§2.2, §4.1, §4.2 in full, §4.4–§4.7,
§5.2, §5.3 and §16.

**Why.** The file loads into every conversation. A passage that restates its owning file is a
second copy that can drift from the first, which is the reason Rev 47 gave for removing the
revision digests.

**Rev 55 (2026-09-24) — §2.3 gains a paragraph naming the gate that enforces its trigger rule. No
locked decision changed; `OI-ACC-06` closed, `OI-ACC-09` raised.**

**What changed.** §2.3's trigger rule (Rev 48) had no gate. It now has one,
`scripts/check-consumable-triggers.ts`, and `commercial-model.md` §2.3 has a Trigger column for it to
read. The new paragraph says the rule is enforced, what the gate checks, and that a new consumable
prompt needs a row before it ships.

**Why in the core.** §5.1, §6.2 and §17 each name their gate in the core. Naming a gate tells the
reader that a change touching the invariant will fail CI, not just review. §2.3 was the only one of
those invariants with no gate to name.

**What it does not change.** The rule's text, the two admissible kinds, the scope limit, every
threshold value and every price. The hydrogel tip and VNS clip pad thresholds are relabelled
unvalidated placeholders in `commercial-model.md` and in code comments on both platforms, with
values unchanged. That applies §2.3's existing sentence and does not add a new one.

## Earlier revisions

**Rev 54 (2026-09-24) — §1's *"No such gate exists yet"* replaced by what now exists and what is not
in force; §4.2 gains the tier-identity interlock row; §4.2's safety-MCU module count updated. No
locked decision changed; `OI-UPG-01`'s firmware half implemented, `OI-UPG-08` raised.**

**What changed.** `NP-REG-UPG-001` Rev 3 §7.7 built the stimulation half of `REQ-UPG-01` and the
firmware half of `REQ-UPG-02`. A new Class C module, SW01-M10, verifies a UID-bound Ed25519 tier record
in the safety MCU's OTP and withholds every T2 enable line unless the record verifies as T2. The hub
refuses T2 protocols at load as F4. §1 rule 1 said the gate did not exist. It now says the gate exists,
that it is not in force, and why.

**Why "not in force" is the load-bearing phrase.** The image carries an all-zero placeholder
authority key, and that fails closed: **every unit, T2 included, is T1** until the key ceremony and
the OTP programming step exist (`OI-UPG-08`). A reader who took "the gate exists" alone would cite §1
as evidence that T2 units work, or that a T1 unit's refusal has been verified on silicon. Neither is
true. Rev 52's entry was careful not to say the gate existed. This entry is careful not to say more
than that it now does.

**Why a §4.2 row.** §4.2's table is where a reader looks for what the safety MCU withholds, and this
is now one of those things. The row names the fail-closed direction and the open item, for the same
reason as above. The module count moved from *"9 modules as of 2026-08"* to 10. The line already
defers to `wc -l`, which now reads ~2,900.

**What it does not change.** No decision. `REQ-UPG-01`'s software sentence is still unbuilt, and the
app's tier is still UI state (`OI-UPG-01`). A T2-tier protocol built only from T1 modalities
(`NP-PWRSRC-001` §6.2) still has no gate. `RISK-PWRSRC-10` stays open for it.

## Earlier revisions

**Rev 53 (2026-09-23) — §17's canonical-surface row states the one exception to equal key sets: a
locale may add its own CLDR plural categories. No locked decision changed; `OI-I18N-03` closed.**

**What changed.** §17's table said all eleven locale files "carry the same key set". Russian needs
`_FEW` and `_MANY`, and Arabic needs `_ZERO`, `_TWO`, `_FEW` and `_MANY`, on plural families where
English has only `_ONE` and `_OTHER`. Under the old sentence those languages could not be translated
correctly (#191). The row now says every locale carries en.json's keys and may add only its own CLDR
categories to a family en.json defines. That is exactly what `check-locale-strings.ts` enforces.

**Why in the core and not only in `localization.md`.** The sentence is the one a person reads before
adding a key. Left as it was, it states a rule the gate no longer applies, and someone reading it
would take a legitimate `ru.json` `_FEW` for an orphan and delete it. The mechanics (sources, ledger,
web selection) are in `localization.md` §17.2 and §17.7, not here.

**What it does not change.** Every locale still carries every en.json key; no generated file is
committed; the single-source rule is untouched.

## Earlier revisions

**Rev 52 (2026-09-23) — §1 gains the T1 → T2 upgrade model as an invariant, and the Document Map
gains `NP-REG-UPG-001`. One locked decision taken (`OI-TACSDRV-06`); no figure moved.**

**What was decided.** The principal took `NP-REG-UPG-001`'s recommendation: **a T1 owner reaches T2
by buying a new unit, and no T1 unit is converted by anyone.** Three reasons were given. Purchasers
reuse any modules they bought. The regulatory issues of conversion and user installation are avoided.
And a rolling upgrade cannot get round the T1 → T2 price differential.

**Why it belongs in the core rather than only in its document.** Two of its consequences bind work
that never opens `NP-REG-UPG-001`. **(1) Module carry-over** makes every T1 module interface a two-tier
interface. Anyone revising a socket pinout, an accessory port or the inventory protocol needs to know
that, and `OI-MMSOCK-12`'s socket change was already in flight. **(2) The rolling-upgrade reason** makes
a T1 refusal of T2 modalities a requirement. Anyone writing gating, entitlement or feature-flag code
needs to know that the gate must sit where the enables are owned, and that the app's
`NP_PROTO_FLAG_T2_TIER` is not it. **§1's "modular field-upgradeability" line would otherwise read as
permission to promote T1 as upgradeable to Pro**, which is intended-use evidence. So the new text
scopes it to within a tier.

**What it is careful not to say.** It does not say the gate exists. It does not. `OI-UPG-01` carries
the implementation, and the §1 text says so, so that nobody cites §1 as evidence that a T1 unit
refuses a T2-D tile today. It states no price or cost. The T2 offering for a buyer who already owns
modules is Product's (`OI-UPG-04`), and no price may be set before `OI-HEXTILE-06`. It does not settle
the conditions under which carried modules become 510(k) components. That is counsel's Q2, and the
design meanwhile builds them as tier-common part numbers under the QMS.

## Earlier revisions

**Rev 51 (2026-09-23) — the Layer 4 absorber is deleted: `REQ-CAV-04` taken by the principal (GitHub
#391). §1 and §4.3 now read *4-layer*. This is the change the Rev 50 correction below told a later
reader not to make without a decision; the decision now exists.**

**What changed in CLAUDE.md.** §1's founding principle reads *"4-layer EMF shielding"*. §4.3's heading
reads *(4-layer passive + active)* and its body names the passive layers as **1, 2, 3 and 5**. The
§4.3 note that argued for the deletion (*"Recommended, not executed"*) is replaced by one recording
it, the binding 3 mm outer-bowl re-loft (outward thermal path 0.410 → **0.335** m²K/W; radial stack
30–35 → **27–32 mm**), and three rules that bind from here. Two Document Map rows are reworded so they
no longer describe Layer 4 as a live candidate. **The combined 35–45 dB ELF / 40–60 dB RF figure is
unchanged** — Layer 4 contributed to neither — and it is still a design target (`EMF-1` has never
run).

**The three rules the note carries, and why each is there.**
1. **Never renumber.** `NP-EMC-CAV-001` §8.2 warned that *L5 → L4* would silently repoint every
   historical citation of "Layer 4" at the port filters. The number is retired and held.
2. **"Five-layer keying" is a different thing.** `NP-DT-001` `DI-USE-05` / `DO-HW-01`, `NP-RISK-003`,
   `NP-RM-001` §221 and `durability-maintenance.md` §18 describe the retired RISK-15 zone-module keying
   scheme. They were deliberately left alone (`NP-EMC-CAV-001` §8.4's homonym trap).
3. **The station comes back one way only.** If `MECH-2`'s spring plungers cannot take up the (now
   ±0.80) clamp tolerance stack, `OI-EMCCAV-08` puts back a thin, **electrically insulating,
   non-magnetic** ceramic-filled pad (`REQ-CAV-03`) sized by that stack, at ~0.355 m²K/W. Never an
   absorber: `NP-EMC-CAV-001` §6 found there is no RF function to restore.

**Carried through the document set** per `NP-EMC-CAV-001` §8.4: `hardware-detail.md` §4.3,
`NP-EMC-CAV-001` Rev 14, `NP-BIB-EMF-001` Rev 6, `NP-HELMET-GEOM-001` §0/§2/§3.3/§4/§6.6/§7 and its
ISA, `NP-DT-001` Rev 4 (`DI-PERF-22`), `NP-ART-001` Rev 7 (A6, `OI-ART-01`), `NP-THERM-COOL-001` Rev 13
(`OI-THCOOL-04` closed, `OI-THCOOL-15` narrowed, `OI-THCOOL-21` raised), `NP-THERM-SINK-001`
(`OI-SINK-07` moot), `NP-ENV-OPRANGE-001` §2 (D2's evidence sentence — substance unchanged),
`NP-HEX-ZM-001` §5.1/§5.7 and its ISA, `NP-THERM-CFD-001`, `NP-HW-FITOVER-001`, `NP-HW-AUDIO-001`,
`NP-PWR-THERM-001`, `NP-RM-001`, `NP-TOOL-HUB-001`, `NP-CONV-001`, `competitive-position.md`,
`regulatory-strategy.md` and `cad/CAD_PARTS_LIST.md`.

**What was deliberately NOT changed.** The thermal network scripts and the tables computed from them
still carry the 0.410 baseline with the foam in it. That is conservative for every scalp-side
conclusion and understates every capability figure; re-running it is analysis, not an edit, and is
`OI-THCOOL-21`. `NP-TOOL-SHELL-001` (a generated `.docx`) is not edited: the re-loft rides the
re-scope `OI-ART-01` already owes (GitHub #331). Historical entries in this file and in
`completed-decisions.md` that say *5-layer* are left as written.

## Earlier revisions

**CORRECTION to the Rev 50 entry below (2026-09-22) — Rev 50 carries TWO changes, not one, and the
second arrived without a revision bump. CLAUDE.md remains at Rev 50; this corrects the record, not
the file.**

Per this file's own rule — *do not edit an entry to reflect a later change; add a new entry that
names the entry it corrects* — the Rev 50 entry below is left as written. It describes §18 as though
§18 were the whole of Rev 50. It is not.

**What else Rev 50 carries.** Commit `707fe2d` (*"EMC cavity resonance analysis: establish Layer 4
requirement in dB"*, #365, merged to `main` 2026-09-22) added fifteen lines to CLAUDE.md — a Document
Map row for `docs/np_emc_cav_001.md`, and a note under §4.3 — **and left the header at Rev 49.** The
§18 work was rebased onto it, so both now sit in one file reading Rev 50, and the second change had no
entry in this file at all.

**What those fifteen lines say**, recorded here because otherwise nothing in this file does:

- A Document Map row pointing at `NP-EMC-CAV-001` for cavity resonance — the source that excites it,
  the band, and Layer 4's requirement in dB.
- A §4.3 note: **Layer 4 now has a requirement and fails it.** `REQ-CAV-02` sets **loaded Q ≤ 20 over
  420 MHz – 3 GHz (≥ 26.2 dB)** against a named source — the **18 cluster controllers inside the
  envelope**, not a radio — and **the layer supplies 0.26 dB while the wearer's head supplies
  49.8 dB**. `REQ-CAV-04` recommends deleting the station, with the 3 mm re-loft of the outer bowl
  **BINDING** if it is deleted, because vacating 3 mm otherwise fills it with stagnant air that is
  54 % worse per mm than the foam.

**The one thing a later reader must not "fix".** That note recommends a 4-layer stack, but **§1 and
§4.3 still read *5-layer*, and that is deliberate** — the note says *"Recommended, not executed"*, and
`OI-EMCCAV-08` (`MECH-2`) is the open question that decides it. The apparent contradiction between
§1's *"5-layer EMF shielding"* and a §4.3 note arguing for four is the state of the decision, not a
documentation defect. Do not reconcile it by editing §1.

**The process point, which is why this entry exists rather than a silent renumber.** A CLAUDE.md
content change that skips the revision bump gets **no narrative entry**, and then a later revision
absorbs it invisibly — which is the decay this file was split out to stop. Rev 47's entry records the
same failure mode in the other direction (a header digest whose selection *"decayed unowned"*).
Nothing here renumbers or rewrites `707fe2d`'s work; the correction **records** the gap rather than
repairing it, because the change is `main`'s and its author may want to number it themselves.

**Rev 50 (2026-09-21) — §18 added: a requirement must be required. One new section, mirroring
`NP-CONV-001` §7.1; no existing invariant changed and no figure moved.**

**Why it is in the always-loaded core rather than only in the conventions document.** §18 governs an
act performed constantly and almost invisibly — writing a number into a specification. A rule that
only binds when someone happens to open `NP-CONV-001` does not bind that act. The core carries the
rule and the scope limit; the test, the worked example and the audit item stay in §7.1.

**What produced it.** `NP-PROC-FPC-001` §2.3 required *"Maximum junction temperature (Tj_max)
≥ 125 °C"*, justified as *"operating headroom above 62 °C throttle threshold"*. Traced while working
GitHub #333: **`125` appeared nowhere else in the document set as a temperature and had no firmware
referent.** The chain that *is* derived — 42 °C scalp face (IEC 60601-1) → 62 °C junction throttle →
65 °C cutoff → ~70 °C PTC → 85 °C die cutoff — is entirely firmware and hardware interlocks, none of
them a supplier specification. The row had already rejected a candidate emitter at `T_j` 115 °C, a
part with 53 °C of headroom over the throttle. It was retired at that document's Rev 7.

**The generalisation, which is the owner's and is stated as a rule:** *nothing should be a
requirement if it isn't actually required; never add unnecessary constraints.* Two questions must
have answers before a number enters a controlled document — **what fails if this is not met**, and
**where is that traceable** — and **a Notes cell that restates the requirement is not a derivation**.

**Why this is not a tidiness rule.** Most procurement and interface documents in this set open with
*"all specifications are MANDATORY unless marked ADVISORY; a purchase order that omits a mandatory
specification is non-conforming."* Under that preamble an unrequired figure does not sit inertly —
it **rejects usable parts and manufactures false failures**, with the full authority of the document.

**The scope limit is part of the rule, not a caveat on it.** A rule that licenses removing
requirements is dangerous in a device programme, so §18 states what it does not reach: externally
imposed limits (IEC 60601-1's 42 °C, IEC 62471 MPE, §3's charge ceilings), hazard controls, ISO 14971
dispositions, and requirements whose derivation exists but is merely uncited. **"I could not find the
derivation" is a reason to look, then to raise an open item, never to retire.**

**Raised with it: `OI-CONV-08`**, whose first pass found three clusters (`NP-PROC-FPC-1064-001` §3.3
and §4.1, `NP-TOOL-HUB-001`) and one document worth copying (`NP-HW-CVNS-001`, which carries an
explicit *derived?* column per requirement). The sweep is recorded as incomplete, with its three
method gaps named.

## Earlier revisions

**Rev 49 (2026-09-20) — one Document Map row: the six accessory and applicator hardware
specifications, because until today four artifacts' governing specification was §3 itself.** No
invariant changed, no figure moved, and no section gained or lost content. This entry is longer than
the edit because the edit is a pointer to work that happened elsewhere.

**What happened outside CLAUDE.md.** GitHub #332 / `NP-ART-001` `OI-ART-04` asked for owning
specifications for the manufactured artifacts that had none. Six were written — `NP-HW-AUDIO-001`
(audio cup), `NP-HW-NASAL-001` (intranasal Y-probe and hygiene sleeve), `NP-HW-VNSCLIP-001`
(auricular VNS/HRV clip), `NP-HW-CVNS-001` (cervical VNS accessory), `NP-HW-TMS-001` (TMS coil) and
`NP-HW-TACSDRV-001` (the 21-channel clinical tACS driver stage, newly registered as artifact A16).
`NP-ART-001` Rev 3 records the whole disposition.

**Why that needs a row here rather than nothing.** For A11 and A12 the *governing specification of
record* was **`CLAUDE.md` §3 modality ⑦ and modality ②** — roster lines in the always-loaded core
standing in for hardware documents, which is exactly the confusion the Document Map exists to
prevent. The new row says where a modality's hardware is now specified and, as importantly, that
**§3's roster is not that**. One row, in the subject-matter table, beside the FAI programme and the
artifact register it belongs with.

**What the row deliberately says about maturity.** All six are **DRAFT and requirements-grade**:
they carry what the existing record already binds, with citations, and enumerate what is missing.
**No dimension, material, emitter, exposure limit, force, constant or price is created by any of
them**, and `NP-FAI-001` §2's F1/F2 still fail on all six, so no artifact FAI became writable — the
count stays at 1 of 16. A reader who follows the row must not mistake an owning document for a
released one, so the row says so itself.

**Three findings from that work that touch locked sections, and are recorded rather than acted on
here:**

- **§3's hard-limits table has no intranasal row.** It has *PBM scalp* and *PBM deep (T2)*; the
  intranasal probe — a shipping T1 modality applied to **mucosa** — inherits its 25 % duty ceiling
  from the cranial tiles by way of a firmware comment, and the 42 °C limit §4.2 realises with a
  per-zone NTC has no sensor in the probe to realise it with. `OI-NASAL-02`, **BLOCKING**. Adding
  the row is a clinical and regulatory decision and is routed to the existing `RISK-03` engagement,
  not taken here.
- **§4.2's TMS row is titled *Coil protection* and names no patient-facing control.** Every other
  stimulation row in that table names one. There is a Class C enable, and nothing anywhere states
  what must cut it off — no dose, train, inter-train or contraindication limit. `OI-TMS-03`.
- **The audio cup mesh frame's 40 dB RF figure is a shielding claim outside §4.3's stack**, on a
  **user-replaceable** part, with a fouling trigger that is an unimplemented HAL stub.
  `OI-AUDIOHW-03`; §4.3 is locked and adding to it is a CLAUDE.md decision, so nothing was added.

**Nothing in §1–§6 or §16–§17 is edited by this revision.** `check-section-refs` and
`check-doc-filenames` clean.

## Earlier revisions

**Rev 48 (2026-09-15) — §2.3: what "measurement-triggered" actually admits, because the term had no
test and a row could pass it by sounding right.** No decision changed, and no exception was granted.
The invariant's own sentence survives verbatim; what it gained is a way to fail.

**This is Rev 48, not 47.** It was written as Rev 47 against a tree whose history table ended at 46;
#360 merged its own Rev 47 first. On the precedent this file and `docs/np_dhf_001.md` history row 48
already carry (PRs #272/#273, then #351), **the earlier claimant keeps the number** and this entry
takes the next — so any citation of #360's work still resolves. **#360's Rev 47 is the entry directly
below, and it surfaced this contradiction deliberately without resolving it:** carrying §2.3's
invariant into `docs/reference/commercial-model.md` put the rule and the foam row in one reader's
view for the first time, which is what made it resolvable here. The warning block it left above that
table is replaced by the disposition, not deleted.

**The item that forced it had a false premise.** `OI-ACC-02` recorded that the audio cup foam's
prompt is `Calendar reminder` on a `6–12 months` interval in `docs/reference/commercial-model.md`
§2.3, against §2.3's locked *"all consumable prompts are measurement-triggered (§5.2), never
calendar-triggered"*, and offered two outcomes: build the foam a seal or compression proxy, or write
a reasoned exception. `NP-ACC-PRIORITY-001` declined both, rightly, on the ground that inventing a
proxy is design work. **Neither was needed.** The shipped app already triggers the foam on a session
count from the hub's SHDR-class `CONSUMABLE_STATUS` characteristic — a measurement the device takes.
The calendar lived only in the row's prose and could never have lived anywhere else: with no battery,
coin cell or `VBAT` rail (§4.5), the SNVS RTC has no backup domain and wall time dies on every
disconnect. **A calendar prompt here is unimplementable, not merely forbidden**, and §2.3 now says so
— the same reasoning that denominated `NP-FW-EMMC-002` §H's characterisation window in records.

**Why a definition rather than a fix to one row.** *"Measurement-triggered"* had no test, so the
table was adjudicated on whether a Notes cell *sounded* like a measurement. That is how the foam row
survived from the table's first revision until a ranking exercise happened to read it — and it is how
the **mesh frame** row still passes while shipping nothing at all, its *"App driver impedance flags
fouling"* resting on an unimplemented HAL stub whose return value is discarded and on a consumable
kind that does not exist (`OI-ACC-05`). §2.3 now states two admissible kinds, and requires the row to
say which: a **condition measurement** of the part, or an **exposure count** of the quantity driving
its degradation **with that mechanism named**, plus what such a count cannot see — a part that failed
early, was damaged, or degraded off the device.

**The clause that does the real work is about provenance, not kind.** The trigger's kind and the
threshold's derivation are two claims, and satisfying the first does not satisfy the second. Without
that sentence this revision would have *laundered* the foam: `150` was back-derived from `6–12
months` through an unvalidated *assuming daily use* assumption and does not match its own comment
(`~180`), so a kind-only rule would have moved that defect from visible-with-an-open-item to
certified-compliant-and-invisible. A threshold no measurement supports is an unvalidated placeholder
and is labelled one, per `NP-FW-EMMC-002` §G.2 — whose accelerometer thresholds are the same defect.

**The scoping sentence is not boilerplate.** `docs/reference/data-architecture-detail.md` §5.2
carries a broader claim — *"All reminders measurement-triggered, not calendar-triggered"* — and
reading this definition onto it would delete two controls with no measurement to substitute: the
**3–5 year Tier B fluxgate visit** (scale-factor drift is not self-detectable, and it is the
maintenance action behind §4.3's attenuation claim) and the **$1,800/yr T2 calibration visit**
(`NP-PWRSRC-001` D-16, the ISO 14971 re-acknowledgement point). §2.3's clause is therefore scoped to
consumable replacement prompts and names both exclusions.

**Where the detail is.** The disposition, the two claims it falsifies, and what the exposure count
cannot see are in `docs/reference/commercial-model.md` §2.3; the successors `OI-ACC-04…06` are in
`docs/status/pending-decisions.md`. Record: `docs/status/completed-decisions.md`, 2026-09-15.

**Rev 47 (2026-09-15) — the header's revision digest and the whole of §2's figures leave the core; no
design decision changed.** The always-loaded core went from 38,093 to 36,119 bytes (−5.2%). Fifth
application of the Rev 33 core/subsidiary split, under Rev 43's
criterion — *a figure that cannot be quoted from the core without first opening another file does
not belong in the core* — plus a second one this revision adds: **a narrative that exists in full
somewhere else does not belong in the core either, because a digest of it is a second source of
truth about why a decision was made.** That is Rev 41's argument about generated locale files,
applied to prose about the past rather than prose about the present.

**(i) The header's revision digest → this file.** The header carried condensed summaries of Rev
41–46 above the live-constraint list, while this file carried the authoritative narrative of all of
them. Every claim in the digest was already here, in more detail and with its reasoning intact — so
the digest's only distinct content was its *selection*: six revisions chosen, one to five lines each,
with the rest of Rev 33–40 represented by a pointer. **A selection is an editorial judgement that
nothing recorded, and it decayed the way an unowned judgement does**: the Document Map's row for this
file still read *"Rev 33–42"* four revisions after Rev 46 was written. The header now states where
the history is, that none of it is summarised, and that it must be read before assuming why an
invariant reads the way it does. **The `**Revision:** N (current)` stamp stays** — it is the file's
own version, not a narrative, and `check-section-refs.ts` aside it is the only machine-legible thing
in the header.

**(ii) §2's figures and tables → `docs/reference/commercial-model.md` §2.1–§2.3.** Rev 43 moved §2.1's
BOM / COGS / GM% columns and kept name, tier, retail-in-force and modalities on the argument that
those are "what identifies a configuration." **Half of that argument does not survive inspection.**
The Retail column is a figure set governed by §2.1's own rule that no figure may be quoted without
first reading `docs/np_cost_001.md` — the exact condition Rev 43 used to evict the cost columns, and
it applied identically to the column beside them. The Modalities column restates §3, which is itself
a pointer to `docs/reference/modality-stack.md`. And `docs/reference/commercial-model.md` §2.1
already repeated both columns verbatim *"so this table stands on its own"* — so the core's copy was
not the only copy, and two copies of a price table is the failure Rev 41 is named after. **What
survived is the tier mapping**, which is not a figure and is not derivable from §1: §1 defines T1 as
FDA-exempt wellness and T2 as a 510(k) target but never says which configuration is which, and a
regulatory question about Home Premium needs that line. It is now one prose line of six names
grouped by tier, and the Tier column was added to the reference table so nothing was destroyed by
the move.

**§2 is a pointer section that is not empty, and the four things it keeps are the point.** §2.2's
*keyed to peak draw, not price* and *any PD-compliant charger must work — the app informs, never
blocks*; §2.3's *only authenticated consumable* and *every consumable prompt is measurement-triggered,
never calendar-triggered*. None is a number, and each constrains code written by someone who would
never open a commercial file — an app developer writing a charger warning or a consumable reminder.
§2.1's pricing guardrail and §2.1a's *break-even binds before margin* stay for the same reason in the
other direction: they are what makes a cost answer safe to give, and constraint 1 of the header
already depends on the first of them.

**Each rule was also written into the receiving file, which is the part a relocation usually gets
wrong.** A rule the core keeps *and* the reference file omits is a rule that disappears the moment
the core is slimmed again — and one of these was already in that state: **§2.3's
measurement-triggered invariant existed nowhere but CLAUDE.md.** `docs/reference/commercial-model.md`
§2.3 had the consumable table with no statement of the rule governing it, and
`docs/reference/data-architecture-detail.md` §5.2 states the analogous rule for *reminders*, not
consumables. Moving §2.3 without carrying the sentence would have deleted an invariant that
`docs/np_acc_priority_001.md` cites by section number.

**And carrying it surfaced a contradiction that was previously split across two files.** The
consumable table's audio-cup-foam row names *"Calendar reminder"* as its trigger, which the invariant
forbids. `docs/np_acc_priority_001.md` raised this and deliberately declined to resolve it —
inventing a seal or compression proxy is the design work the invariant protects — but with the rule
in CLAUDE.md and the row in the reference file, nothing put the two in a reader's view at once.
They are now adjacent, with the contradiction flagged and still unresolved: **it is recorded here as
surfaced, not fixed**, because choosing between a new measurement trigger and a reasoned exception is
a principal decision (Product + FW).

**(iii) Every "retired" framing leaves the core, on the ground that nothing here was ever published
or used externally, so there is no outside reader who needs to be told what a thing used to be.**
Three occurrences, each reframed rather than simply deleted, because in each case the routing or the
rule was doing work the retirement narrative was only decorating. The **risk-file Document Map row**
read *"index + disposition of the retired RISK-01…26 register"*; a reader arriving with an ISO 14971
question needs the ID range to grep for, not the register's status, so the row now reads *"the ISO
14971 index, and the disposition of every RISK-01…26 ID."* The **`docs/superseded/README.md` row**
read *"Retired documents — index with successors named · tracing why something changed"*; the row is
the core's only pointer to those files, so deleting it would have made them unreachable from here,
and *"tracing why something changed"* was never the live hazard anyway. It now names the hazard
itself: *"Earlier document versions — index naming the current document for each · you have a figure
or a file and need to confirm it is the current one."* **§16 was the one that mattered, and it was
inverted rather than trimmed.** It read *"Retired term: Health Data Record (HDR) — ambiguous,
replaced throughout all documents"*, which describes a past event and leaves a reader to infer the
rule. It is now the rule: **never name a health data record "HDR" or "Health Data Record"**, because
the term does not say whose record it is, which is the one thing §5 turns on. The section title lost
the word "CHANGES" for the same reason — it states a convention, not a history of one. **Two things
were added that the old wording did not carry.** The prohibition is now scoped: **`HDR` meaning a
binary *header*** — `blob(n) = HDR(8) + …` in the LittleFS and NVRAM documents — is a different word
and is explicitly fine, which the old note's *"replaced throughout all documents"* flatly
contradicted for seven live uses. And **the rule turns out to have a live violation**, which is why
inverting it was worth doing rather than deleting it: `docs/reference/data-architecture-detail.md`
§5.2 specifies predictive-maintenance Phase 2 as a *"fleet-trained LSTM on **HDR** sensor
trajectories"* — the retired term, in the record sense, in a locked section's detail file — and
`docs/np_fw_emmc_002.md` §G quotes that phrase back verbatim. **Not fixed here, and deliberately
so:** the phrase is quoted as specification wording in two places, so the correction (`SHDR`, per
§5.2's own *"SHDR-based"* heading) has to change the source and both quotations together, which is
an edit to a locked section's detail file and not a CLAUDE.md revision. Recorded as found.

**Nothing broke.** Only `scripts/check-section-refs.ts` reads CLAUDE.md, and only its top-level
numbered headings; §2 and every one of §2.1 / §2.1a / §2.2 / §2.3 is retained as a stub, so the
inbound citations still resolve. No design decision changed, no figure was rewritten, and no locked
section's substance was altered.

## Earlier revisions

**Rev 46 (2026-09-15) — §3 and §4.2: one charge ceiling becomes two, because it was always two, and
the interlock that enforces them starts enforcing.** A locked decision changed, and the figure it
replaces had no source anywhere in the document set.

**What the single number could not say.** §3 and §4.2 locked *"40 µC/cm² hardware limit"* across the
whole electrical tier. That figure is real and correct — as a **per-phase** limit for **pulsed**
stimulation (Shannon/McCreery). It was being applied to a **session-cumulative integral**, which is a
category error in two directions at once. For tDCS, DC through a 35 cm² pad, it gives a 1.4 mC budget
that 2 mA exhausts in **0.7 s** — less than the 30 s ramp this same firmware enforces as a *minimum*.
For BES/tACS, VNS, cervical VNS and clinical tACS, all charge-balanced biphasic, net delivered charge
is ~zero by construction, so integrating |I| over a session measures nothing physical at all and
would have tripped every one of them in 0.4–1.0 s. §3 now carries **150 mC/cm² per session** for the
DC channels and **40 µC/cm² per phase** for the charge-balanced ones, and §4.2's interlock row names
the waveform split rather than one number.

**Why this was not a units fix.** Tracing the ceiling for `OI-CHARGE-05` found the citation chain was
**circular**: `NP-DT-001` DI-SAFE-01 — a design *input* — cited CLAUDE.md and NP-SW-001; NP-SW-001
asserted it with no source; CLAUDE.md locked it with no source. No paper, no standard, no predicate
device. Under 21 CFR 820.30(c) a design input whose source is the document asserting it is not yet a
design input, so this was a **first-time derivation, not a reversal** — nobody's recorded judgement
was being overturned, because none had been recorded. `NP-DT-001` §3.2.1 now derives both ceilings
from anchors outside this repository, and marks the 150 **PROVISIONAL** pending Regulatory sign-off
(`OI-CHARGE-06`) rather than presenting a derivation as an approval.

**The clinical consequence was weighed here rather than inherited.** At the old ceiling the routine
**2 mA × 20 min** protocol was unavailable, and 13 of the 14 shipped predefined tDCS protocols
exceeded it. That is not a defect in the protocols — 68.6 mC/cm² is the most common protocol in the
literature and the median of this repository's own 237-study database. The alternative fix, inflating
the declared pad areas until the ceiling was satisfiable, was rejected: pad areas are physical facts
about the hardware, and `OI-CHARGE-04` exists precisely to stop software assuming them.

**Why it belongs in the core rather than in the detail file.** The same shape as Rev 41 and Rev 45:
an invariant stated in one place that the rest of the tree could not tell was wrong. Three
independent documents had already pasted the pulsed waveform onto tDCS — `ABBREVIATIONS.md` defined
tDCS as *"DC, charge-balanced biphasic pulses"*, which is self-contradictory — and none of them was
close enough to the enforcement to notice. A ceiling whose period is unstated is a ceiling every
reader has to guess at, so §3 now states the period as well as the unit in both rows.

**And the control was inert while all of this was being reasoned about.** `np_hub_control_main.c`
passed the safety MCU no commanded current at all, so nothing accumulated: `OI-CHARGE-01` was logged
CLOSED with only its safety-MCU half wired, and DI-SAFE-01, FMEA SW01-M03 and NP-FW-BENCH-001's
*"never bypassable"* were describing a control enforcing nothing. It enforces now. **Read that as the
reason both figures are stated with their period in the core**: the wrong ceiling did no damage only
because nothing was checking it, which is not a safety argument.

## Earlier revisions

**Rev 45 (2026-09-13) — §6.0: "never asked" and "said stop" are different states, and the boolean
that was standing in for both could not hold the difference.** No decision changed. §6.0 has said
since it was locked that withdrawing blanket consent "stops **ALL** research data flows"; the
sentence is unchanged, and this is what makes it true of the code.

**What the flag could not say.** `ResearchConsentState.blanketConsentGranted == false` describes a
user who never turned L3 on and a user who turned it off, and §6.0 treats those differently — only
the second stopped everything. Withdrawal deliberately leaves the nine L2 categories ticked, because
clearing a stored preference is its own decision and not one withdrawal should smuggle in. The
consequence, once Rev 44's ingestion gate existed to expose it, was that a user who withdrew from
all research kept being admitted studies through the categories they had never gone back to un-tick
— research data flows continuing after the user stopped them. `blanketConsentWithdrawnAt` records
the true→false transition, and `blanketConsentWithdrawn` outranks L2 at the gate.

**Why it belongs in the core.** This is the third instance of one shape in four revisions: Rev 42
(a timeless tier could only answer §6.1's retroactive question yes), Rev 44 (one invitation type had
to pick one meaning of silence for everyone), and now this. In each, a locked sentence was true of
the specification and unrepresentable in the model, and in each the model quietly answered in the
permissive direction. The guard against a later change re-collapsing them is naming the distinction
where the invariants live, not only where the field is declared.

**Three properties of the marker are load-bearing**, and all three are the kind a refactor can
remove without appearing to change anything: the **store** sets it and no screen can (the consent UI
commits a whole state and cannot see a transition, so a stale commit could otherwise erase it); it is
guarded on the **transition, not the value**, like §6.2.5's analytics teardown, so withdrawing
something never granted does not bar an L2 participant; and **re-granting clears the condition, not
the record**.

**Where the detail is.** The gate's step 3a, the dashboards' three postures, and the migration note
are in `docs/reference/consent-engine.md` §6.3. Record: `docs/status/completed-decisions.md`,
2026-09-13.


**Rev 44 (2026-09-10) — §6.2 and §6.3: the device is the last gate on a study descriptor, and L3's
engagement notification is not an L2 consent request.** No decision changed. Both sentences the core
gained were already implied by locked text; neither was implementable, and one of them the code had
quietly decided the other way.

**Why the L3 clause needed saying in the core.** §6.2 has said since it was locked that a blanket-
consent user "still receives per-study *engagement* notifications, **not consent requests**". Read as
copy, that is a wording rule. Read as behaviour, it is a statement about **what silence means**: an
unanswered consent request means *not participating*, an unread engagement notification means
*participating*, because L3 already answered. `StudyInvitation` had one shape for both, so it had to
pick one of those defaults for everyone — and it had picked the L2 one. An L3 user would have been
re-asked a question they had told the product to stop asking, and counted out of a study they were
in. That is the same failure mode as Rev 42's: a locked sentence that no model on either platform
could express the other half of. `StudyInvitation.Posture` now carries which question is being put,
an engagement notification records participation at ingestion, and its opt-out is a withdrawal
rather than a decline. A later change that collapses the two back into one type re-takes the
decision, which is why the clause is in the core rather than only in the owning file.

**Why the ingestion clause needed saying in the core.** §6.3's workflow has NeurOne review the
study, build the eligible list and send the invitation — all server-side — and the device's job
looked like receiving it. `ConsentStore.addInvitation()` did exactly that: it took a *finished*
invitation, approved element list and "what they CANNOT see" prose included, from whatever called
it, which on both platforms was only ever a unit test (`OI-CONSENT-03`). Three things follow from
making the **signed descriptor** of §5.3 step 1 the thing that crosses onto the device instead.
§5.3's k≥10 and ≥1-week floors become enforceable, and the device is the only place they can be
enforced, because §5.3 puts the anonymisation on the device. What a study cannot see becomes the
**complement** of what it asked for, computed on-device, rather than a sentence written by the party
asking for access. And verification is **closed by default** — the only `StudyDescriptorVerifier`
shipped refuses every descriptor — so the transport that does not exist yet (`OI-CONSENT-07`) cannot
be built without also supplying the signature check. All three are structural facts a later change
can undo by re-admitting a ready-made invitation.

**Where the detail is.** The gate's six checks and why their order is load-bearing, the two
postures, and what deliberately was not built are in `docs/reference/consent-engine.md` §6.3.
Record: `docs/status/completed-decisions.md`, 2026-09-10.

**Rev 43 (2026-09-13) — core/subsidiary split extended a third time; no design decision changed.**
The always-loaded core went from 38,680 to 34,153 bytes (−11.7%). What moved, and the one criterion it moved
under: **a figure that cannot be quoted from the core without first opening another file does not
belong in the core.** It can only be misremembered there — which is the same argument Rev 41 made
about a generated file sitting in the working tree, applied to prose.

**§17 → `docs/reference/localization.md` (the largest single relocation, ~3.9 KB).** §17 was 20% of
the core and had no subsidiary file. The core keeps the rule and the surface table — text lives in
`locales/*.json`, code carries a key, the three per-platform files are git-ignored build outputs
that are never edited or committed, module-level tables hold keys, firmware is exempt — because
those are what a line of app code needs at the moment it is written. The generator mechanics, the
iOS two-hook requirement and the CI run that proved it, the `bun`-on-`PATH` consequence, the
placeholder/plural rules, the modality `_NAME`/`_DESC` derivation, the not-translated list and the
`PENDING_PATHS` reach are §17.1–§17.6 of the new file. **The trigger is unchanged and is the point:**
the core still fires on *any* non-firmware code generation, and now says to read the detail file
before adding a key — which is when the mechanics are needed, and when `locales/*.json` is open
anyway.

**§2.1's BOM / COGS / GM% columns → `docs/reference/commercial-model.md` §2.1.** The core keeps
each configuration's name, tier, retail price in force and modalities included — what identifies a
configuration, and what 231 uses of those names across the tree resolve against — plus the invariant
that every T1 row is gross-margin negative and every figure is a floor excluding term **U**. It no
longer carries the figures. Rev 40 had kept the table on the reasoning that "a cost or margin
question usually starts there"; that holds for the identity columns and fails for the money ones,
because §2.1's own rule is that **no figure may be quoted, cited or acted on without first reading
`docs/np_cost_001.md`**. A number that cannot be used from where it is read is not an invariant, and
the cost model is the most-revised content in the document set — Rev 38 replaced every figure and
`OI-HEXTILE-06` will move them again. §2.1a's illustrative figures went with them for the same
reason; the core keeps the shape of the finding (break-even binds before margin; both Pro rows are
profitable today; `OI-COST-08` and `OI-COST-09`). The ★ box-contents list moved as packaging detail.

**§4.3, §4.4, §4.5, §4.7 → `docs/reference/hardware-detail.md`.** Per-layer shielding dB, fit-system
ranges and materials, the mode/draw/PD/runtime table and the status-LED behaviour are lookup data of
exactly the kind the core's own preamble warns is not there. The core keeps each section's
invariant: combined 35–45dB ELF / 40–60dB RF and palladium-not-silver; one adult SKU for 52–62cm;
the two peak draws §2.2's charger policy is keyed to; and that stealth mode never suppresses a
safety fault. **§4.1 and §4.2 did not move** — §4.2 is one of the three live constraints and is
cited more than any other hardware section. §4.6 did not move either; four one-line modes are not
detail. **This was the weakest of the four relocations on size** (~0.8 KB): §4's bullets were
already compressed, so a stub carrying the invariant costs nearly what the bullets did. It was taken
for consistency with the §2.1 rule, not for the bytes.

**§5.1's two contents enumerations → `docs/reference/data-architecture-detail.md` §5.1.** The core
keeps both defining tests, the when-in-doubt rule, the conditional-redaction rule, each record's
owner/access/storage lines, and a representative handful of each contents list. The full
enumerations are in the file that was already authoritative per field. Deliberately conservative:
§5.1 is the second-most-cited section (109 inbound citations) and the lists are how a new field gets
classified quickly, so the exemplars stay.

**Considered and rejected: §6.2's layer table.** `consent-engine.md` already carries the complete
per-layer table, so the core's abridged one looks like a duplicate. Replacing it with prose saved 73
bytes and cost scannability. It stays.

**What the reduction actually cost, recorded because the estimate was wrong.** The moved text is
~7.4 KB; the file shrank by 4.6 KB. Two things eat the difference, and both are structural rather
than avoidable: **a stub that carries a section's invariant costs 30–60% of the bullets it replaces**
(§4 was the extreme case — 2,285 bytes of already-compressed bullets became 1,484 bytes of stub, an
0.8 KB return on a whole new file), and **the Document Map grows by a row per subsidiary file**, so
it went 5,114 → 5,610 bytes and is now the second-largest block in the core. The lesson for a Rev 44:
relocation pays where the source is *prose* (§17 returned 3.9 KB of its 7.6), and barely pays where
the source is already a dense list. Sections whose content is mostly invariant — §3, §5.1, §6.0,
§6.2 — were left alone for that reason, not overlooked.

**Nothing was broken by this.** Only `scripts/check-section-refs.ts` reads CLAUDE.md, and only its
top-level headings; every §N and every subsection number is retained as a stub, so the 663 inbound
citations still resolve — the gate reports 781 citations against 8 valid sections, all resolving.
Content was relocated verbatim except where a stub restates an invariant in fewer words. Record:
`docs/status/completed-decisions.md`, 2026-09-13.

**Rev 42 (2026-09-09) — §6.1: a clinician grant's reach is scoped in time, because the tier alone
could only ever answer §6.1's retroactive question one way.** No decision changed. §6.1 has said
since it was locked that *retroactive and prospective access are presented as separate consent
decisions even when made simultaneously*, and the sentence in the core is unchanged. What changed is
that the sentence is now implementable, and one clause was added saying so.

**Why it needed saying in the core rather than only in the owning file.** `ClinicianConsentGrant`
derived `approvedElements` from `tier`, and a tier is timeless. Raising it — which was the entire
body of the unreferenced `expandClinicianAccess()` that `OI-CONSENT-02` was raised about — hands the
clinician each newly added element over every session ever recorded. The workflow was not merely
unbuilt: the one piece of it that existed took §6.1's retroactive decision silently, and took it
yes, and **no model on either platform could express the other answer**. A grant now carries
`ClinicianAccessScope`s — element set, effective-from, and separately whether prior data is
included — so *"widen it going forward, leave my earlier sessions alone"* is representable. That is
the kind of structural fact a later change can quietly undo by re-deriving access from the tier, and
the core is where such a thing is guarded.

**Where the detail is.** The workflow as implemented — the differential document and the three
changes it refuses (nothing added; something removed; either side being the Research tier, whose
element set is IRB-defined per study descriptor so its emptiness is never a set), the two-step
presentation of the decisions, and the two halves deliberately not built (`OI-CONSENT-05`,
`OI-CONSENT-06`) — is in `docs/reference/commercial-model.md` §6.1. Record:
`docs/status/completed-decisions.md`, 2026-09-09.

**Rev 41 (2026-09-08) — §17: the generated locale files leave the repository; `locales/*.json` becomes
the only committed copy of any user-facing string.** Rev 40's §17 already named canonical as the
place a string is edited, and `sync-locales.ts --check` failed CI when a generated file drifted from
it. That was a staleness check, not a single-source rule: the String Catalog, the eleven web copies
and the eleven `values*/strings.xml` were all still tracked, so the same 1,420 strings were committed
four times over, and every one of those files was sitting in the working tree, editable, looking
exactly like source. **The failure mode this closes is not hypothetical — it is the one §17 was
written after.** 26 keys once existed only in the committed `.xcstrings`, 18 of them referenced by
iOS source, and the NP-HFE-002 rewording of two setup strings was applied to the catalogue alone;
regenerating would have reverted live copy to instructing users to listen for a bone-conduction tone
the firmware no longer emits. A `--check` job reports that after it has happened. It cannot stop the
edit being made in the wrong file.

**What changed.** The three generated trees are git-ignored and regenerated at build time by each
app's own build: a `canonicalLocales` Vite plugin (web, alongside the `canonicalProtocols` plugin
that made the same argument for `protocols/`), the `syncLocales` Gradle task (Android), and the
NeurOne target's first build phase (iOS). Android's output moved out of the source tree entirely,
into `<buildDir>/generated/res/locales` registered as a res `srcDir`; web's moved from
`app/web/src/locales/` — where it sat beside the hand-written `supportedLocales.ts` — to
`app/web/src/generated/locales/`, so one ignored directory replaces a glob inside a source folder.
The iOS catalogue keeps its path, because the `.xcodeproj` carries a file reference Xcode resolves
at project load. **Generator output is byte-identical to what was committed**; only the location and
the tracking changed.

**Consequences worth knowing.** (i) `sync-locales.ts --check` is retired and replaced by
`--verify-untracked`, which asserts no generated artifact is tracked — including the two retired
output locations, where a re-committed file would silently win over the generated tree rather than
announce itself. Staleness was only ever a symptom of the outputs being committed; with them gone
the invariant to guard is the absence itself. (ii) **The Android and iOS builds now require `bun` on
`PATH`**, which was previously true only of the web build; `android-ci`, `ios-ci` and both compiled
CodeQL legs install it. (iii) **A canonical locale edit no longer touches `app/ios/**` or
`app/android/**`**, so those workflows' path filters gained `locales/**` and `scripts/sync-locales.ts`
— without that, a canonical change that breaks the String Catalog or the Android resource merge
would not have run the workflow that catches it. (iv) The web locale tests now read canonical rather
than the generated copy: every assertion they make is a property of the source of truth, and against
the generated tree they would have restated what the generator guarantees by construction while
passing just as happily on a stale copy. No key, no string value and no rule from Rev 40's §17
changed.

> **Rev 40 (2026-09-01) — core/subsidiary split extended; no design decision changed.** The
> always-loaded core was reduced from ~69 KB to the invariants that bear on most conversations. The
> revision history (this file), the commercial model (§2.1a ladder, §2.2 charger tables, §2.3
> consumables, §6.1 clinician tiers), the full modality specifications (§3 T1/T2 detail), the §5.1
> boundary-resolution list, §5.2/§5.3 detail, and the §6.2 rationale plus §6.3 portal moved to
> `docs/reference/`. **Every top-level section (§1–§6, §16) and every subsection number is retained
> in CLAUDE.md as a stub carrying its invariant and naming the file that now holds the detail**, so
> the 663 inbound `CLAUDE.md §N` citations in firmware, app code and the DHF still resolve — the
> regression `scripts/check-section-refs.ts` exists to prevent. Content was relocated verbatim, not
> edited.
>
> The three `docs/status/` logs gained a "How to read this file" block with grep recipes, and
> `completed-decisions.md` was **reordered chronologically** by each entry's own date (2026-05-09 →
> 2026-08-31), with the 30 entries carrying no date of their own collected in a labelled block ahead
> of the timeline in their previous relative order. That reordering is a one-time exception to the
> file's append-only rule, taken by principal direction: no entry's text changed and none was added or
> removed — the entry set was asserted identical before and after, and the previous order is in git
> history.
>
> **Rev 39 (2026-08-16) — RETAIL PRICING UNLOCKED by principal direction. No price is set by this revision.** Taken against Rev 38's finding that all four T1 configurations are gross-margin negative. Unlocking the constraint turns the arithmetic around — GM% becomes the input, retail the output — and yields a **ladder, not a number**, published as new **§2.1a**: break-even Home Standard **$1,196–1,278**, target margin **$1,869–1,997** (a 2.20–2.35× increase on $849); Core $955–1,121; Home Lite $1,445–1,587; Home Premium $2,475–2,637. **The six configurations keep the prices currently in force** — choosing new ones is a separate commercial decision, and §2.1a records four things to weigh first. **Break-even binds before margin does**: Home Standard cannot be sold below ~$1,196 at any margin, already 1.4× its current price. **Three consequences the lock was concealing.** (i) The T1 and T2 ladders **collide** — Home Premium at $2,475–2,637 against a Pro Entry at $4,999 makes §1's two-tier structure one tier with a regulatory footnote (**OI-COST-08**). (ii) **Pro is where the *target*, not the cost, is the thing to question** — both Pro rows are profitable today (+$2,499, +$10,163/unit) and only holding 73%/81% demands $9K and $20K; this is **not** a mandate to raise T2 pricing. (iii) **Every competitive price claim is live again** — `docs/reference/competitive-position.md`'s comparisons were safe *because retail was locked*, and that justification is gone; at $1,997 Home Standard is ~40% of a ~$5K Vielight, not 17%, and becomes a direct Sens.ai price peer (**OI-COST-09**). **Binding sequence: `OI-HEXTILE-06` must be decided BEFORE any price is set** (**OI-COST-10**) — silicon PD plus a 20-tile build moves Home Standard's target-margin retail $1,997 → ~$1,383, so pricing first prices against a cost that decision invalidates. All §2.1a figures inherit §2.1's floor status: term **U** is still excluded, so this is the *least* retail would have to move. §2.2 charger policy remains unaffected — it is keyed to peak draw, not price. See `docs/np_cost_001.md` Rev 2 §8.
>
> **Rev 38 (2026-08-16) — §2.1 BOM / COGS / GM% re-derived against the hex-tile architecture. Retail unchanged and still locked. All four T1 configurations are now gross-margin negative.** The old columns (Core $168–169 / 42% … Pro Full $1,506 / 81%) were built on the retired five-zone-module design; they are superseded by `NP-COST-001`, and the stopgap caveat in `NP-DB-005` §4 is replaced with real figures. **Home Standard goes $405 → $897–959 BOM, +36% GM → −41% to −51%.** Pro is unaffected (+50% / +73%) because its retail is 3–6× its cost. The dominant term is not the cluster tier the brief was scoped around — it is **`NP-HW-HEXTILE-001` §6.4's $11.53/tile driver + metering, of which ~$10 is two InGaAs photodiodes**; at 30 tiles that is $346 against a $405 BOM, and **none of `OI-HEXTILE-06`'s three options, alone or combined, restores a positive T1 margin** (NP-COST-001 §6). Two corrections of record: (i) the brief's three deltas are **not additive** — `NP-DRV-SHELL-002` **Rev 2** §10.1's $175–225 already contains the $114.12 controller tier *and* the $32–64 socket arrays, and supersedes Rev 1's $125–216; (ii) `NP-HW-HUB-001` §8's blanket "every figure is VOID" banner is **stale**, because `OI-HUB-C17c` resolved against D-4 and the TIA/mux/ADC lines survive (OI-COST-06). **`OI-HUB-C08` is NOT closed and cannot be**: `OI-HEXTILE-02` has selected no 660/808 nm emitter, so *the dominant BOM line has no unit price on either side of the subtraction* — every figure is therefore a **floor** excluding term **U**, and OI-HUB-C08 is additionally under-scoped because it never covered the emitter-count delta (600 → up to 2,814 emitters). **Three inputs this model needs do not exist anywhere in the document set** and are recorded as assumptions, not decisions: per-configuration tile population (OI-COST-01), whether every configuration carries the full 18-cluster L1 (OI-COST-04), and — because no single BOM→COGS rule is recoverable from the six published pairs — a per-configuration COGS multiplier (OI-COST-05). §2.2 charger policy **confirmed unaffected** (peak draw unchanged; concurrency held at ~5–6 tiles by `NP-HW-HEXTILE-001` §9). Socket count ~80 remains **PROVISIONAL** pending REG-1/ACT-1 and every derived figure inherits that.
>
> **Rev 37 (2026-08-16) — a priori research consent goes from four onboarding screens to two; no consent axis removed, no withdrawal path weakened.** `§6.2` now separates **layers from screens**: L1–L4 remain the four consent layers — the units of the data model, the withdrawal surfaces and every citation elsewhere — presented across two screens. **S1 "What you get back" (L4 + L1) comes first**, because L1 and L4 were always the same question (L1 asks *may we contact you*, L4 asks *what about*), and because leading with reciprocity is consistent with §6.2's own reasoning. **S2 "What you share" (L2 + L3) carries two controls, not one.** Selecting all nine categories is **not** blanket consent: L2 is *scope*, L3 is *posture*, and "everything, but ask me" is a real position that survives only while both axes do (§6.2.2). **Select-all deliberately does NOT auto-enable the blanket toggle** (§6.2.3) — ticking nine boxes expresses breadth of interest, not a wish to stop being consulted; the usability objection is answered with copy, not state. §6.2.4 states the three copy rules that keep an L4-first screen from becoming an inducement, reusing `NP-MOD-ID-001` §7.5's honest-exchange framing. **One latent defect fixed as a precondition of the merge:** `withdrawBlanketResearchConsent()` was correct and tested on both platforms, but **nothing on iOS called it from the UI** — turning blanket consent off in Research Preferences committed through `updateResearchConsent()` and skipped the analytics teardown, while Android routed it correctly. Merging L2+L3 onto one commit-at-the-end screen would have made that bypass the ordinary path. The teardown is now enforced at the store ingestion point on a **true→false transition** of blanket consent (§6.2.5), guarding the transition rather than the value so a category-only edit still cannot trigger it. Withdrawal granularity and effectiveness are unchanged.

> **Rev 36 (2026-08-12) — §5.1's accelerometer boundary gains one bounded, self-closing exception; §5.2 gains the cohort that feeds it.** No locked decision was reversed: §G.3's prohibition stands unqualified for every device that has not opted in, which is the fleet by default. The problem it solves is that `drop_detected` and `maintenance_alert` are computed from two numbers (`15.0f` g; 3 drop-bearing gaps) guessed before any hardware existed, while §G.3 prohibits every field that could validate them — **the spec forecloses the evidence needed to make itself correct**, so NP-PRIV-001 HIGH-01's own Option C was a destination with no road to it. NP-FW-EMMC-002 Rev 2 §H opens a time-boxed, opt-in, **warranty-owner**-consented window collecting a coarsened per-gap impact histogram, purpose-bound to predictive-maintenance training, rows deleted at close. **The window is denominated in records, not calendar time** — this device has no battery or coin cell, so its RTC has no backup domain and wall time is re-supplied by the phone; a calendar expiry would be both losable and settable backwards. Consent rests on there being no identifiable subject (NP-MOD-ID-001 §7.5.1) and is *stronger* than that precedent: a duty map at least requires the device to be **worn**, and a drop does not. **Two limits recorded rather than papered over:** §G.3's ban on a cumulative drop count and on per-drop timing is **already defeated by aggregation** over `shdr_accel_records`' per-gap rows, independently of §H (OI-EMMC2-11, principal decision required); and §G.2's "rolling 7-**day** window" was never implementable for the same clock reason, so it is now counted in session gaps, which changes what `maintenance_alert` means (OI-EMMC2-10). See `docs/status/completed-decisions.md` (2026-08-12).

> **Rev 35 (2026-08-12) — one locked §5.1 boundary resolution reversed: the fault-latch `tick_ms` conditional suppression was itself a leak.** The 2026-07-14 gate reported fault-latch `count` unconditionally but zeroed `tick_ms` only for `NP_SAFETY_STATUS_CARDIAC`, so the observable pair `count > 0 && tick_ms == 0` identified a cardiac fault **with certainty and with no correlation work** — a one-bit oracle *strictly worse* than no redaction, because a bare relative SysTick value is meaningless without a session record SHDR does not hold, whereas the redaction pattern is self-interpreting. **New general rule, now binding across the design: a redaction applied conditionally on a sensitive predicate leaks that predicate** — it must be unconditional, or the predicate must not be inferable from the pattern of redaction (the "no such user" vs "wrong password" failure shape). Two findings made during the fix: the suppression **never protected the cardiac predicate at all** (the hub already publishes it as `fault_log.fault_type = 'CVNS_HR_CUTOFF'` by the locked "safety interlock log → SHDR" rule), and **fault event timing was already classified UHDR unconditionally** (`fault_log` has no timing column; `np_log_shdr_fault()` discards `session_ms` for every caller). Resolution: `tick_ms` is not SHDR-reportable at all; `status`/`slot`/`count` go through one fixed-shape marshaller `np_fault_latch_build_report()`, replacing the two independent accessors whose independence *was* the oracle. IEC 62304 Class C reporting-path change only — no safety function altered. NP-FW-EMMC-001 → Rev 2. See `docs/status/completed-decisions.md` (2026-08-12).

> **Rev 34 (2026-08-11) — zone-module-era documents retired; document conventions changed. No design decision changed.** Four documents that specified, inspected, risk-assessed or tooled the retired 5-zone-slot module were moved to `docs/superseded/` and replaced per artifact: `NP-FAI-ZM-001` → `NP-FAI-001` + `NP-ART-001` + `NP-FAI-HUB-001`; **`NP-RISK-001` — which was the ISO 14971 baseline risk file, not merely a stale spec** → `NP-RISK-002` (disposition of all 26 RISK IDs — 5 retired, 20 carried, 1 closed-confirmed) + `NP-RISK-003` + `NP-RISK-004`; `NP-DRV-SHELL-001` → `NP-DRV-SHELL-002` (already) + `NP-REV-SHELL-001` (the review *record*, which had no successor); `NP-TOOL-ZM-001` → `NP-TOOL-HEXTILE-001`. **Every retired and superseded document now lives in `docs/superseded/`**, indexed with its successor. **Three conventions changed (`NP-CONV-001` Rev 3 §4):** the **filename of a controlled document is its serial and nothing else** (§4.0), and the rule is *exclusive* — nothing that is not a serialed document may look like one — enforced by `bun scripts/check-doc-filenames.ts`; 25 files were renamed to their serial (`neurone_shell_fpc_routing_review.docx` → `np_drv_shell_001.docx`, and 24 more). Vendored files are the sole exception (§4.0.3). Also: document revisions are now **positive integers**, not letters (the alphabet had run out at `Rev AA`), with a published positional mapping so historical citations still resolve — PCB, database-schema and vendor revisions deliberately keep letters; and **no active filename carries revision information** (`neurone_design_brief_r5.docx` → `np_db_005.docx`). **Read `docs/np_art_001.md` before asking whether an artifact has a spec** — it records that nine of fifteen manufactured artifacts have no owning document, four of them shipping T1 modalities.

> **Rev 33 (2026-07-15) — structural reorganization.** This core file now holds only the always-relevant invariants (product, config, modalities, hardware, data architecture, consent). The large archival/reference sections were moved to subsidiary files under `docs/` and are listed in the Document Map below — read them on demand only when a conversation needs them. This keeps the context loaded every session small. **No design decisions changed; content was relocated, not edited.** When a locked decision changes, update the relevant subsidiary file (and note it in `docs/status/completed-decisions.md`).

---

## Index-row note moved from `NP-DHF-001` §5.2 (2026-10-04)

This text sat in the Status cell of the CLAUDE.md row of the `NP-DHF-001` master index. An index row holds a status word, not a history (`NP-CONV-001` §4.4), so it was moved here verbatim and the cell now reads `ACTIVE`.

*Rev and Date corrected 2026-09-25 (`OI-CONV-07`), where they read 49 / 2026-09-20; the Rev 50–57 entries are in `docs/reference/claude-md-revision-history.md`. The text that follows is the row as it stood at Rev 49.* **Rev 49 (2026-09-20) adds one Document Map row for the six accessory and applicator hardware specifications** (`NP-HW-AUDIO-001`, `NP-HW-NASAL-001`, `NP-HW-VNSCLIP-001`, `NP-HW-CVNS-001`, `NP-HW-TMS-001`, `NP-HW-TACSDRV-001`), because until then §3's modality roster was itself the governing specification of record for A11 and A12; the row states that they are DRAFT and requirements-grade and that §3 is **not** a hardware specification. No invariant, figure or section content changed. Rev 48 defines what §2.3's *"measurement-triggered"* admits (condition measurement, or exposure count with its mechanism named; a threshold back-derived from a calendar is neither), scoped to consumable prompts. **(Index-row drift corrected 2026-09-15: this row read Rev 35 / 2026-08-12 while CLAUDE.md had reached Rev 47 — twelve revisions were never synced here, the third recurrence of the fault first repaired at Rev 35 and recorded again at history rows 39 and 48. Nothing guards this row against the file it indexes; `OI-DHF-REVDUP`'s sibling.)** Narrative per revision: `docs/reference/claude-md-revision-history.md`.
