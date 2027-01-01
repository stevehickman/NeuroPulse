# OI-UI-KMP-06 — iOS device run (and what is possible without an Apple account)

**Status:** DRAFT, not sent.

**From:** Software (Claude Code session, 2026-11-30).

**To:** whoever holds a Mac, an iPhone and an Apple Developer team; unnamed.

**GitHub issue:** [#726](https://github.com/stevehickman/NeuroPulse/issues/726). Presence-gate boxes: [#824](https://github.com/stevehickman/NeuroPulse/issues/824) and `../human-input/oi-pres-07-ios-device-run.md`.

Read `oi-ui-kmp-06-device-run-common.md` first (its rules and boxes C1 to C9 are run here too).

**State of play.** The Swift app (PR 946) is deleted; the iOS app that ships is the shared Compose host (`app/NeurOneUI/iosApp`). CI builds
it for the simulator and launches it once (launch only, nothing driven). **Nothing has run on an iPhone, and `IosBleCentral` has never touched a radio.**

## I0. What you can and cannot do, by what you hold

| You hold | You can | You cannot |
|----------|---------|-----------|
| A Mac with Xcode, **no** Apple account | Run the simulator build (I1): onboarding, layout, language, orientation, backup file in the simulated Files | Anything that needs a real device: Face ID or passcode binding, the Secure Enclave, background tasks, **CoreBluetooth and a hub**, notifications on the lock screen |
| A Mac, an iPhone and a **free** Apple ID | Possibly sign a device build with **your own bundle id** (I2, "own id") | Use `life.neurone.app`, TestFlight, or run for more than a short profile lifetime without re-signing (general knowledge, not checked) |
| A **paid** team that owns the App ID **`life.neurone.app`** | Everything in I2 as shipped | TestFlight until an App Store Connect record exists |

**Blocked, with owner (not guessed).** The App ID `life.neurone.app` and its provisioning profile are in an Apple Developer account
that the repository does not name; whether they exist is **open** (question 5 of
`docs/human-input/oi-ui-kmp-05-swift-app-retirement-plan.md`). Owner: [the principal](../GLOSSARY.md#the-principal) / the Apple Developer account holder. A signed
device build under the shipping id, and TestFlight, wait on that answer. A device run under a tester's own id is possible and is
reported as such in C0.

## I1. Simulator (no Apple account)

- [ ] Get the app: CI artifact **`neurone-ios-simulator-app`** from `Kotlin iOS CI` (unzip the download, then the inner zip; Head SHA is
      the build id), **or** build it: `brew install xcodegen`, then the commands under "iOS" in `app/NeurOneUI/BUILDING.md`.
      **Apple Silicon Mac only** (the framework has no x86_64 simulator target).
- [ ] `xcrun simctl boot "<an iPhone simulator>"`, `xcrun simctl install booted NeurOneUI.app`, `xcrun simctl launch booted life.neurone.app`.
      Pass if the app opens to the age gate.
- [ ] Run C1 and C2 (language: Settings → General → Language in the simulator, es-419 and zh-Hans). **Rotate** to both landscapes
      (iPhone) and to every orientation (iPad simulator): layout holds, nothing clipped. iPad: side rail from 600 dp, content width about 840 dp.
- [ ] C7 backup: the file appears under the simulator's Files app, in the app's Documents folder (file sharing is on). Record **what the
      Files app shows of the app's folder**: only `NeurOne Backups` is expected. A `UHDR` folder or an `shdr_staging` file there is a
      failure, because the app keeps both in Application Support (`OI-EDF-01`, `REQ-UHDRFP-01` (d)).
- [ ] C8 erase: run it, with its boxes for phones. Of the app's folder, the Files app then shows only `NeurOne Backups`. Record also what
      removing the app leaves.
- [ ] Mark C3 (gate), C4 to C6 (hub) **not run on the simulator**: it has no Secure Enclave, background scheduler or radio.

## I2. Real iPhone

Needs a Mac with Xcode 16.4 or newer, [JDK](../GLOSSARY.md#jdk) 17+, [Rust](../GLOSSARY.md#rust), bun and XcodeGen; an iPhone on **iOS 17 or later** with a passcode.

- [ ] Copy `app/NeurOneUI/iosApp/Signing.local.xcconfig.example` to `Signing.local.xcconfig` (git-ignored) and set **your Team ID**
      **(human supplies; never commit it)**. A Team set only in Xcode is lost at the next `xcodegen generate`.
- [ ] `xcodegen generate --spec project.yml`; open `NeurOneUI.xcodeproj`. **Shipping id:** keep `life.neurone.app` only if your team owns that App ID.
      **Own id:** edit `PRODUCT_BUNDLE_IDENTIFIER` in `project.yml` for your test build only, and record it in C0 (do not commit it).
- [ ] Do not add HealthKit (retired). Confirm the generated `Info.plist` has the [Bluetooth](../GLOSSARY.md#bluetooth) usage string, the Face ID string,
      `UIBackgroundModes: processing` and `BGTaskSchedulerPermittedIdentifiers: life.neurone.ui.backup` (they come from `project.yml`).
- [ ] Build to the **iPhone** (not a simulator). First launch: trust the developer certificate (Settings → General → [VPN](../GLOSSARY.md#vpn) & Device Management).
- [ ] Run C1, C2, C7, C8, C9.
- [ ] **[Presence gate](../GLOSSARY.md#presence-gate):** with `OFFER_PRESENCE_GATE` set to `true` in a test build only (`IosPlatformServices.kt`), run **every box in
      `../human-input/oi-pres-07-ios-device-run.md`** and record them there. That file is brought up to date by #1276: `OI-PRIV-19` is closed, #935 is fixed and #936 is decided.
- [ ] **Bluetooth (CoreBluetooth).** With a hub: the first launch that scans asks "[NeurOne](../GLOSSARY.md#neurone) would like to use Bluetooth" with the
      string above, once. Deny it: the app says Bluetooth is off for NeurOne and points to Settings; allow it from Settings and it works. Then C4 to C6.
- [ ] **Notifications:** allow; the reminder text must not carry health data on the lock screen. Record *Show Previews* (C-rules).
- [ ] **Background:** background the app for 10 minutes mid-link; return: it reconnects or says it lost the hub. The automatic backup
      task is `oi-pres-07` box 1i.
- [ ] **Files app:** backup file names are random and show 1 Jan 1970.

## I3. TestFlight (blocked; not a box)

Not attempted: it needs the App ID, an App Store Connect record and an upload (all **human supplies**, see I0). When the owner
has them, a TestFlight run repeats I2 on the shipping id.

## I4. Record

C0 with the Xcode version, iOS version, device model, whether the bundle id was the shipping one, and Console.app lines filtered on
`NeurOne` for any [Keychain](../GLOSSARY.md#keychain) or CoreBluetooth error (`errSec…`, `CBError`), read for health data first (there should be none).

**Where the user documents are (box C1):** In the app bundle: `NeurOneUI.app/user-docs/` (on the simulator: `xcrun simctl get_app_container booted life.neurone.app`).
