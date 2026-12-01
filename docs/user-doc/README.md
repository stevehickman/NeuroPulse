# User documents

Runbooks and how-tos for people who hold hardware or install builds. They are **not** controlled documents (no serial, not in
`NP-DHF-001`) and **not** requests for a ruling: nothing in development waits on them. A document that asks someone for an
answer development needs belongs in `docs/human-input/`.

| Document | For |
|----------|-----|
| `oi-ui-kmp-06-device-run-common.md` | The rules, the record table, the findings table and the steps every platform's device run shares. Start here. |
| `oi-ui-kmp-06-device-run-android.md` | An Android phone (debug APK, `AndroidBleCentral`). |
| `oi-ui-kmp-06-device-run-ios.md` | A Mac and an iPhone; the simulator app without an Apple account; the signed build is blocked on the App ID. |
| `oi-ui-kmp-06-device-run-macos.md` | An Apple Silicon Mac (unsigned DMG, Gatekeeper, btleplug). |
| `oi-ui-kmp-06-device-run-windows.md` | A Windows 10/11 x64 PC (unsigned MSI, SmartScreen, btleplug). |
| `oi-ui-kmp-06-device-run-web.md` | A Chromium browser (static wasm bundle, Web Bluetooth). |

How to obtain each build: `app/NeurOneUI/BUILDING.md`. Presence-gate runbooks for the phones stay in `docs/human-input/`
(`oi-pres-06-android-device-run.md`, `oi-pres-07-ios-device-run.md`), because their results close open items.
