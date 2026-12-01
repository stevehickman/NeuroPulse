# User documents

Runbooks and how-tos for people who hold hardware or install builds. They are **not** controlled documents (no serial, not in
`NP-DHF-001`) and **not** requests for a ruling: nothing in development waits on them. A document that asks someone for an
answer development needs belongs in `docs/human-input/`.

## Install

| Document | For |
|----------|-----|
| `install-guide.md` | Warranty owners and users: installing the app on Android, Mac, Windows or a browser, what the unsigned-build warnings mean, what is blocked on iPhone, and removing it. Building an app is a developer job: `app/NeurOneUI/BUILDING.md`. |

## Reference documents for warranty owners and users

These are controlled documents. They stay where they are (they are in the `NP-DHF-001` index) and are listed here so a reader can find them.

| Document | What it is | Status |
|----------|------------|--------|
| [`NP-NPPS-REF-001`](../np_npps_ref_001.md) | The NPPS protocol language reference (the `.npps` grammar and what each command does) | ACTIVE |
| [`NP-IFU-001`](../np_ifu_001.md) | Instructions for Use, working text | DRAFT: not released, and nothing in it may be shown to a user until its release gate is met |
| [`NP-PRIV-NOTICE-001`](../np_priv_notice_001.md) | The privacy notice: what NeurOne holds, what it never accesses, and your choices | ACTIVE |

## Device-run runbooks (for testers who hold hardware)

| Document | For |
|----------|-----|
| `oi-ui-kmp-06-device-run-common.md` | The rules, the record table, the findings table and the steps every platform's device run shares. Start here. |
| `oi-ui-kmp-06-device-run-android.md` | An Android phone (debug APK, `AndroidBleCentral`). |
| `oi-ui-kmp-06-device-run-ios.md` | A Mac and an iPhone; the simulator app without an Apple account; the signed build is blocked on the App ID. |
| `oi-ui-kmp-06-device-run-macos.md` | An Apple Silicon Mac (unsigned DMG, Gatekeeper, btleplug). |
| `oi-ui-kmp-06-device-run-windows.md` | A Windows 10/11 x64 PC (unsigned MSI, SmartScreen, btleplug). |
| `oi-ui-kmp-06-device-run-web.md` | A Chromium browser (static wasm bundle, Web Bluetooth). |

How to install a build: `install-guide.md`. Presence-gate runbooks for the phones stay in `docs/human-input/`
(`oi-pres-06-android-device-run.md`, `oi-pres-07-ios-device-run.md`), because their results close open items.
