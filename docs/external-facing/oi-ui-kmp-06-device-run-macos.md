# OI-UI-KMP-06 — macOS device run (OI-UI-KMP-02)

**Status:** DRAFT, not sent.

**From:** Software (Claude Code session, 2026-11-30).

**To:** whoever holds an Apple Silicon Mac; unnamed.

**GitHub issue:** [#726](https://github.com/stevehickman/NeuroPulse/issues/726).

Read `oi-ui-kmp-06-device-run-common.md` first (rules and boxes C1 to C9 apply). This file is what differs on macOS.

**State of play.** `desktop-package.yml` builds the [DMG](../GLOSSARY.md#dmg) on macOS arm64, installs it as a person would (copied to a folder) and runs the installed
launcher with `--check-native`, which loads both [JNI](../GLOSSARY.md#jni) libraries from the app's own resource directory, calls the [NPPS](../GLOSSARY.md#npps) core once and exits without
opening a window. That check passes on `main` (run 48676355732, 2026-12-10), which closed `OI-UI-KMP-02`. **No person has launched an installed
copy with its window**, so the protocol menu and the hub link on an installed app are unchecked (`OI-UI-KMP-06`), and `DesktopBleCentral`
(btleplug) has been built and tested on Linux only (`OI-UI-KMP-03`). **Intel Macs are not built** (retired). macOS 14 or later is the expected
floor; record yours.

## M1. Get the build and install it (unsigned)

- [ ] **CI artifact:** the latest green `Desktop package (macOS, Windows)` run, artifact **`neurone-desktop-macos-arm64`**; unzip it; the file is `NeurOne-1.0.0.dmg`. Build id = the run's **Head SHA** (C0).
- [ ] **Or build:** on the Mac, `cd app/android && gradle :desktop:packageDmg` ([JDK](../GLOSSARY.md#jdk) 17+, [Rust](../GLOSSARY.md#rust), bun; `BUILDING.md`). Output: `app/NeurOneUI/desktop/build/compose/binaries/main/dmg/NeurOne-1.0.0.dmg`.
- [ ] Open the DMG, drag [NeurOne](../GLOSSARY.md#neurone) to Applications.
- [ ] **Gatekeeper.** First launch is expected to be **refused**: the app is not Developer-ID signed and not notarised. Record the exact message.
      Then either **System Settings → Privacy & Security → Open Anyway**, or `xattr -dr com.apple.quarantine /Applications/NeurOne.app`.
      Record which worked. **If the app will not open after both, or crashes at once, that is the first finding**: attach the
      crash report named in Console (Reports tab), after reading it for health data (there should be none).
- [ ] The app's menu bar and window are NeurOne's (not a generic Java name), and the Dock icon is present. Record the application name shown in the menu.
- [ ] **Both JNI libraries are in the app:** `ls /Applications/NeurOne.app/Contents/app/resources/` (or the `resources` folder Compose
      places) shows `libneurone_npps_jni.dylib` and `libneurone_btle_jni.dylib` under `macos-arm64`. Pass if both are there.
- [ ] **The protocol menu lists the library** (Session tab): this proves the NPPS core loaded through JNI from the installed app. An empty
      or error menu is a finding with the message shown.
- [ ] No signing or notarisation is set up (**human supplies**: Apple Developer ID and a notary credential; `OI-UI-KMP-12`). Do not add either to the repository.

## M2. macOS-specific boxes (in addition to C1 to C9)

- [ ] **Data location:** `~/Library/Application Support/NeurOne` exists after first run; the app writes nothing outside it and the
      chosen backup place (list what is in it by name only). Its permissions are owner-only (`ls -ld`), as `DataFileProtection` intends.
- [ ] **[Presence gate](../GLOSSARY.md#presence-gate) = passphrase** (C3): macOS cannot bind the key to Touch ID in a JVM-packaged app (`OI-PRES-03`), so a
      test build with `OFFER_PRESENCE_GATE` `true` in `DesktopPlatformServices.kt` offers the passphrase and **says the computer cannot use a
      fingerprint**. Run the C3 desktop boxes. After quitting and reopening: passphrase asked, wrong one refused. Switch off the screen
      lock and sleep the Mac: the foreground signal (window focus) re-locks after the **5-minute** background timeout, not at once.
- [ ] **Window and menu:** resize, full screen, minimise, and Cmd-Q quit cleanly. Window close vs quit: record which keeps a tray/menu
      icon (`TRAY_TOOLTIP`: "NeurOne is keeping your automatic backup"); closing the window with automatic backup on keeps the app running, by design (C7).
- [ ] **Login item** (`LOGIN_ITEM_OPTION`): turn it on; log out and in: the app starts hidden and the backup keeps running; turn it off:
      it no longer starts. Check System Settings → General → Login Items shows it under a sensible name.
- [ ] **Notifications:** a reminder (needs a hub) appears as a macOS notification, with the app name; no health data in its text.
- [ ] **File dialogs:** **Save the backup file** and **Choose a backup file** open the native sheet; a cancelled sheet changes nothing.
- [ ] **Dark mode, display scaling and a second display:** nothing is clipped.

## M3. Bluetooth with a real hub (btleplug over CoreBluetooth; C4 to C6)

- [ ] On the first scan macOS shows its **[Bluetooth](../GLOSSARY.md#bluetooth)** permission prompt with the string "NeurOne uses Bluetooth to communicate with your NeurOne
      hub in real time." (this is the `NSBluetoothAlwaysUsageDescription` the build adds). If **no prompt appears and the scan finds
      nothing**, that is the known risk of an unsigned [JVM](../GLOSSARY.md#jvm) app: record it, then check System Settings → Privacy & Security → Bluetooth.
- [ ] Deny it: the Session screen says NeurOne is not allowed to use Bluetooth and names the settings (`BLE_PERMISSION_NEEDED`),
      not "Enable Bluetooth"; allow it and it works. Check both ways of denying: at the prompt, and in System Settings before
      reopening the app (the two reach the app differently, `REQ-SW03-46` (a)).
- [ ] Then the C4, C5 and C6 boxes. Record whether macOS showed its own pairing dialog or the app's **Pair your hub** card did (desktop raises `pairingRequired` on a refused serial read).
- [ ] **Live values after a reconnect** (btleplug issue #413, open upstream): after C4's disconnect and reconnect, the live values
      still update. If they freeze while the app shows connected, record it: that is the known macOS defect
      (`NP-SOUP-BTLE-001` §5.2.2). Then record whether quitting and reopening the app brings them back.
- [ ] The hub name shown is the hub's, not a generic address.

## M4. Record

C0 with the macOS version, Mac model (chip), build id, whether Gatekeeper needed the override and which one, and the findings table.

**Where the user documents are (box C1):** Inside the app: `/Applications/NeurOne.app/Contents/app/resources/user-docs/` (Show Package Contents), or the `resources` folder Compose places.
