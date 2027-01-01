# OI-UI-KMP-06 — Android device run

**Status:** DRAFT, not sent.

**From:** Software (Claude Code session, 2026-11-30).

**To:** whoever holds an Android phone; unnamed.

**GitHub issue:** [#726](https://github.com/stevehickman/NeuroPulse/issues/726). Presence-gate boxes: [#824](https://github.com/stevehickman/NeuroPulse/issues/824).

Read `oi-ui-kmp-06-device-run-common.md` first: its rules (no health data, *not run* is not a pass, no person wears the helmet) bind this
file, and its boxes C1 to C9 are run here too. This file is what is different on Android.

**What exists.** The Android host (`app/android/app`) is the one platform with a hub link written and used before this run
(`AndroidBleCentral`); it has still never been run against a real hub in a test that reached this repository. The [presence gate](../GLOSSARY.md#presence-gate) on Android has
its own runbook, `../human-input/oi-pres-06-android-device-run.md` ([API](../GLOSSARY.md#api) 29, 30 and 36); this file does not repeat it.

## A1. Get the build and install it

- [ ] **CI artifact (no [SDK](../GLOSSARY.md#sdk) needed):** open the latest green `Android CI (Gradle)` run on the branch or `main`, download the artifact
      **`neurone-android-debug-apk`**, unzip it. Record the run's **Head SHA** as the build id (C0).
- [ ] **Or build it:** `cd app/android && gradle :app:assembleDebug` (SDK 36, [NDK](../GLOSSARY.md#ndk) 27.2.12479018, [Rust](../GLOSSARY.md#rust), `cargo-ndk`, bun;
      `app/NeurOneUI/BUILDING.md`). The file is `app/android/app/build/outputs/apk/debug/app-debug.apk`.
- [ ] Install: `adb install -r app-debug.apk` ([USB](../GLOSSARY.md#usb) debugging on), **or** copy it to the phone and open it, allowing installs from the
      app you opened it with. Record the Android version and the phone model. **API 29 or newer is required** (`minSdk 29`); on an older
      phone the install is refused, which is a pass for that box.
- [ ] The [APK](../GLOSSARY.md#apk) is **debug-signed and unsigned for release**. There is no release bundle: `:app:bundleRelease` refuses the placeholder
      fleet pins on purpose (`REQ-SHDR-04`). Do not try to get around that. Pass if you did not need a release build.
- [ ] A phone with **Play Protect** may warn about an app from outside the store; choose "install anyway". Record the wording.

## A2. Android-specific boxes (in addition to C1 to C9)

- [ ] **Permissions asked in context.** On **Android 12 and later** the first [Bluetooth](../GLOSSARY.md#bluetooth) action asks for **Nearby devices**
      (`BLUETOOTH_SCAN`, declared never-for-location, and `BLUETOOTH_CONNECT`) with a plain reason, and not at first launch.
      **Notifications** (Android 13 and later) is asked when a reminder first needs it. Deny each once: the app explains what stops
      working and does not crash. Grant it from system settings and confirm the feature returns.
- [ ] **API 29 and 30: no hub scan, by design.** The manifest declares no location permission, and on those versions a [BLE](../GLOSSARY.md#ble) scan
      returns nothing without one, so those phones are "gated to companion-less mode". Record what the app says when you try to
      connect a hub on API 29 or 30 (it must say so in plain words, not sit on a spinner). If you have only an API 29 or 30 phone,
      mark C4 to C6 *not run* and say why.
- [ ] **Back button and gestures:** back from the first screen leaves the app, and back inside the gates (age gate, release) does
      not skip them.
- [ ] **Rotation and split-screen:** rotate; layout holds; state is kept. Open in split-screen on a tablet or a large phone if you can.
- [ ] **Screen lock off** (a phone with no lock): the app still opens (the gate is off by default; with a test build whose flag is `true`
      the behaviour is `oi-pres-06` box 1f).
- [ ] **Backup exclusion.** The app sets `allowBackup=false`: after the system's own "back up my phone" and a restore to another
      phone, [NeurOne](../GLOSSARY.md#neurone)'s state is **not** carried. Optional (needs two phones); record *not run* if you cannot.
- [ ] **Storage of the backup file:** the system file picker saves the backup where you choose; the file name is random and its
      date shows 1 Jan 1970 where the picker shows dates (C7).
- [ ] **Battery optimisation:** with the app in the background for 10 minutes on battery, a reminder still arrives if one is due;
      note whether the phone's own battery manager killed the app.
- [ ] **Uninstall** from the system leaves nothing the app can read on reinstall (a fresh install starts at onboarding).

## A3. Bluetooth with a real hub (C4 to C6, here)

- [ ] Scan from **Connect Hub**; the hub is found; connect. On Android 12 and later the system may ask to allow nearby-device
      access once; record it.
- [ ] Android's **bonding** dialog appears if the hub requires an encrypted link (`REQ-SW03-31`: a write refused for lack of
      encryption is raised as an event, not just printed). Record whether it appeared and whether a write failure showed anywhere.
- [ ] Switch the phone's Bluetooth off during a link: the app says so and recovers when it is switched on.
- [ ] With the hub already connected to another phone: record what the app shows. It must not hang or crash.

## A4. Record

The C0 table (device, Android version, build id) and the findings table of the common file, and for any Bluetooth finding the
`adb logcat` lines for the failure (`adb logcat | grep -i "neurone\|bluetooth"`) after you have read them for health data (there
should be none). Attach nothing from a screen that shows consent or session values.

**Where the user documents are (box C1):** On the phone: the APK's `assets/user-docs/` (for example `unzip -l app-debug.apk | grep user-docs`, or from the build machine's `app/android/app/build/outputs/apk/debug/`). Android's file manager does not show app assets.
