# External-facing documents

**Every document that goes to a party outside [NeurOne](../GLOSSARY.md#neurone) lives here**, or, if it is a [controlled document](../GLOSSARY.md#controlled-document), is listed here: users
and [warranty owners](../GLOSSARY.md#warranty-owner), testers who hold hardware, clinicians and researchers. The documents in this directory are **not**
controlled documents (no serial, not in `NP-DHF-001`) and **not** requests for a ruling: nothing in development waits on
them. A document that asks someone for an answer development needs belongs in `docs/human-input/`. (This directory was
`docs/user-doc/` until 2026-12-01; it was renamed because its readers are more than users.)

## What is in every installation package

**Every document listed on this page is included in the installation package for each platform** (the Android [APK](../GLOSSARY.md#apk), the Mac and
Windows installers, the browser bundle and the iPhone app), so a person who has installed the app has these documents without
a network. `scripts/stage-user-docs.ts` collects them from this directory and from the controlled documents linked below, and each
platform build ships the result in a folder called `user-docs` (with a `MANIFEST.txt` that lists what went in). **Adding a document
here, or a link to a controlled document in the table below, adds it to every package.**

**Drafts ship too.** A document's status does not decide whether it is packaged; its place on this page does. Each document states its own status at the top.

## Install

| Document | For |
|----------|-----|
| `install-guide.md` | Warranty owners and users: installing the app on Android, Mac, Windows or a browser, what the unsigned-build warnings mean, what is blocked on iPhone, and removing it. Building an app is a developer job: `app/NeurOneUI/BUILDING.md`. |

## Using the app (for warranty owners and users)

| Document | For |
|----------|-----|
| `user-runbook-android.md` | An Android phone: first start, permissions, connecting the hub, backup and erase, taking it off. |
| `user-runbook-ios.md` | An iPhone: what is possible today (the signed build is blocked), the other platforms to use meanwhile, and what to expect once a build exists. |
| `user-runbook-macos.md` | An Apple Silicon Mac: first open past Gatekeeper, [Bluetooth](../GLOSSARY.md#bluetooth), backup and erase, taking it off. |
| `user-runbook-windows.md` | A Windows 10/11 PC: first open past SmartScreen, Bluetooth, backup and erase, taking it off. |
| `user-runbook-web.md` | A browser: which browsers can reach the hub, why nothing is kept, and how to keep a backup. |

## Reference documents for warranty owners and users

These are controlled documents. They stay where they are (they are in the `NP-DHF-001` index) and are listed here so a reader can find them.

| Document | What it is | Status |
|----------|------------|--------|
| [`NP-NPPS-REF-001`](../np_npps_ref_001.md) | The [NPPS](../GLOSSARY.md#npps) protocol language reference (the `.npps` grammar and what each command does) | ACTIVE |
| [`NP-IFU-001`](../np_ifu_001.md) | [Instructions for Use](../GLOSSARY.md#ifu), working text | DRAFT: working text; it ships in every package with its status, as every listed document does |
| [`NP-PRIV-NOTICE-001`](../np_priv_notice_001.md) | The privacy notice: what NeurOne holds, what it never accesses, and your choices | ACTIVE |

## For clinicians and researchers

What each can receive of a person's data, what they cannot, and why. Each guide points at the documents whose rules it
summarises; where they disagree, those documents are right.

| Document | For |
|----------|-----|
| `clinician-data-guide.md` | Clinicians, and clinics that own headsets: how a patient grants access, the use cases and what each shows, every data element and its level, what each kind of protocol records and which use case shows it, and what a clinician never gets. |
| `research-data-guide.md` | Researchers planning a study: how data reaches a study, element by element what a study can receive and in what form, what it never gets, what a study request must state, and the [open items](../GLOSSARY.md#open-item) that could change it. |

## Placing and servicing a helmet

| Document | For |
|----------|-----|
| `zone-module-placement-guide.md` | Wearers, clinicians, researchers and maintenance workers: how to identify a [zone module](../GLOSSARY.md#zone-module) and find its socket without sight, what is built today and what is designed, and what to do when the helmet refuses a protocol |
| `service-network-overview.md` | Warranty owners, clinics and partners: which service tier handles which problem, and the rules that hold in every tier |
| `service-tier-a-optical-centers.md` | Optical centers: prescription clips, lenses, secondary calibration |
| `service-tier-b-electronics-repair.md` | Electronics repair: module swap, failed-update recovery, storage recovery, impact inspection, magnetometer calibration |
| `service-tier-c-retail-triage.md` | Retail desks: warranty intake, routing, consumable sales (no repairs) |
| `service-depot.md` | Owners and partners sending a helmet to NeurOne |
| `service-procedure-intake.md` | Retail desks (tier C): the step-by-step warranty intake and triage, and the record to keep |
| `service-procedure-repair.md` | Repair technicians (tier B): module replacement, failed-update recovery, storage recovery and impact inspection, with what each cannot yet do |
| `service-procedure-calibration.md` | Optical centers, repair technicians and owners: what the helmet calibrates itself, and the magnetometer and reference calibrations |

## Simulator and test harness

| Document | For |
|----------|-----|
| `simulator-runbook.md` | Trainers, clinicians, researchers and app developers: starting the simulator, running and building a protocol, connecting an app, and what its numbers do and do not mean (the full manual is `simulator/HOWTO.md`) |
| `test-harness-runbook.md` | Partner developers, test laboratories and auditors: the firmware host tests, the simulator suites, the app tests and the repository checks, the commands, and how to read a result |

## Device-run runbooks (for testers who hold hardware)

| Document | For |
|----------|-----|
| `oi-ui-kmp-06-device-run-common.md` | The rules, the record table, the findings table and the steps every platform's device run shares. Start here. |
| `oi-ui-kmp-06-device-run-android.md` | An Android phone (debug APK, `AndroidBleCentral`). |
| `oi-ui-kmp-06-device-run-ios.md` | A Mac and an iPhone; the simulator app without an Apple account; the signed build is blocked on the App ID. |
| `oi-ui-kmp-06-device-run-macos.md` | An Apple Silicon Mac (unsigned [DMG](../GLOSSARY.md#dmg), Gatekeeper, btleplug). |
| `oi-ui-kmp-06-device-run-windows.md` | A Windows 10/11 x64 PC (unsigned [MSI](../GLOSSARY.md#msi), SmartScreen, btleplug). |
| `oi-ui-kmp-06-device-run-web.md` | A Chromium browser (static wasm bundle, Web Bluetooth). |

How to install a build: `install-guide.md`. Presence-gate runbooks for the phones stay in `docs/human-input/`
(`oi-pres-06-android-device-run.md`, `oi-pres-07-ios-device-run.md`), because their results close open items.
