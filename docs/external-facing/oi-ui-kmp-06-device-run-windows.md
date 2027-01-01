# OI-UI-KMP-06 — Windows device run (OI-UI-KMP-02)

**Status:** DRAFT, not sent.

**From:** Software (Claude Code session, 2026-11-30).

**To:** whoever holds a Windows 10 or 11 x64 PC with [Bluetooth LE](../GLOSSARY.md#ble); unnamed.

**GitHub issue:** [#726](https://github.com/stevehickman/NeuroPulse/issues/726).

Read `oi-ui-kmp-06-device-run-common.md` first (rules and boxes C1 to C9 apply).

**State of play.** The Windows project (PR 1048) was deleted with its device-run gate waived. The Windows app is now the shared desktop module,
packaged as an [MSI](../GLOSSARY.md#msi) by `desktop-package.yml`, which installs it (`msiexec /qn`) and runs the installed launcher with `--check-native`: both [JNI](../GLOSSARY.md#jni)
libraries load from the install folder's `app\resources` and the [NPPS](../GLOSSARY.md#npps) core answers, with no window opened. That check passes on `main` (run
48676355732, 2026-12-10), which closed `OI-UI-KMP-02`. **No person has launched an installed copy with its window**, so the protocol menu and the
hub link on an installed app are unchecked (`OI-UI-KMP-06`), and btleplug has never touched a Windows radio here (`OI-UI-KMP-03`: whether
Windows pairs on its own is **unverified**).
ARM64 Windows is not built.

## W1. Get the build and install it (unsigned)

- [ ] **CI artifact:** the latest green `Desktop package (macOS, Windows)` run, artifact **`neurone-desktop-windows-x64`**; unzip it; the file is `NeurOne-1.0.0.msi`. Build id = the run's **Head SHA** (C0).
- [ ] **Or build:** on the PC, with WiX Toolset 3 on `PATH`, [JDK](../GLOSSARY.md#jdk) 17+, [Rust](../GLOSSARY.md#rust) (MSVC toolchain), bun: `cd app\android` then `gradle :desktop:packageMsi`. Output: `app\NeurOneUI\desktop\build\compose\binaries\main\msi\NeurOne-1.0.0.msi`.
- [ ] Double-click the MSI. **SmartScreen** is expected to say "Windows protected your PC": **More info → Run anyway**. If the downloaded
      file is blocked outright: right-click → Properties → **Unblock**, or `Unblock-File .\NeurOne-1.0.0.msi`. Record the exact wording
      and what you had to do. A PC with managed application control cannot run it: say so and use a personal test PC.
- [ ] The installer completes without asking for a code-signing prompt; it installs per-user or per-machine (record which) and adds a Start menu entry named [NeurOne](../GLOSSARY.md#neurone).
- [ ] Launch it. If it will not start, or a console window flashes, note the Event Viewer entry (Windows Logs → Application) **by name only**: that is the first finding.
- [ ] **Both JNI libraries are in the installed app** (`neurone_npps_jni.dll`, `neurone_btle_jni.dll`, under `windows-x64`, in the install folder's `app\resources`). Pass if both are there.
- [ ] **The protocol menu lists the library** (Session tab): proof the NPPS core loaded from the installed app.
- [ ] Code signing (Authenticode) is not set up (**human supplies** a certificate; `OI-UI-KMP-12`). Do not add one to the repository.

## W2. Windows-specific boxes (in addition to C1 to C9)

- [ ] **Data location:** `%LOCALAPPDATA%\NeurOne` (not Roaming; `SWR-MG-14`). Listing by name only. Nothing is written to `%APPDATA%`.
- [ ] **[Presence gate](../GLOSSARY.md#presence-gate) = passphrase** (C3): Windows Hello is not used (`OI-PRES-03`); a test build with `OFFER_PRESENCE_GATE` `true` offers
      the passphrase and says the computer cannot use a fingerprint or face. Run the C3 desktop boxes. Lock the PC (Win-L) and unlock it: the
      app's own gate reacts to the window's focus and the **5-minute** timeout, not to the Windows lock itself. Record the behaviour.
- [ ] **High DPI and scaling:** set the display to 150% and 200%; text and layout are sharp and not clipped. Move the window between two monitors if you have them.
- [ ] **Window and tray:** close the window with automatic backup on: the app keeps running (tray tooltip). Quit from the tray menu really ends the process (Task Manager shows no NeurOne/java process).
- [ ] **Login item** (`LOGIN_ITEM_OPTION`): on, sign out and in: starts hidden; off: does not start.
- [ ] **File dialogs:** save and choose a backup file with the Windows dialogs; a cancelled dialog changes nothing; a backup to a path with spaces and non-ASCII characters works.
- [ ] **Notifications:** a reminder (needs a hub) appears as a Windows notification, no health data in the text.
- [ ] **Uninstall** from Settings → Apps removes the app; record that `%LOCALAPPDATA%\NeurOne` stays (it is the person's data: delete it by hand or use the in-app erase before uninstalling).
- [ ] **Windows Security / antivirus:** note any detection or quarantine of the installer or the DLLs (the JNI libraries are unsigned native code). A detection is a finding with the product and the rule name.

## W3. Bluetooth with a real hub (btleplug over WinRT; C4 to C6)

- [ ] Settings → [Bluetooth](../GLOSSARY.md#bluetooth) & devices: Bluetooth **on**. Record the adapter (vendor and BLE version if shown).
- [ ] Scan from **Connect Hub**: the hub is found. If **nothing is found while the hub is advertising**, check it appears in Windows'
      own Add a device list, and record both results.
- [ ] **Pairing:** the unverified question. Does connecting make Windows show its own pairing prompt, or does the app say **Pair your hub** and need you to
      pair in system settings first? Record which, exactly. Either is acceptable if the app tells the person what to do in plain words.
- [ ] **After pairing, the link still answers** (btleplug issue #325, open upstream): once paired, the app reads the hub's values
      and a protocol upload completes. If reads or the upload stall for more than a minute, record it: that is the known Windows
      defect (`NP-SOUP-BTLE-001` §5.2.2).
- [ ] Then C4 (live values, disconnect, reconnect, remember the hub), C5 and C6.
- [ ] Bluetooth switched off in Windows mid-link: the app says so and recovers when it is back.

## W4. Record

C0 with Windows edition and build (`winver`), PC model, Bluetooth adapter, build id, what SmartScreen needed, and the findings table.

**Where the user documents are (box C1):** In the install folder: `…\NeurOne\app\resources\user-docs\`.
