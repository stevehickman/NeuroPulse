# OI-UI-KMP-06 — run the installed shared app on a real device: the steps every platform shares

**Status:** DRAFT, not sent.

**From:** Software (Claude Code session, 2026-11-30).

**To:** whoever holds the hardware for a platform; unnamed.

**GitHub issue:** [#726](https://github.com/stevehickman/NeuroPulse/issues/726). The presence-gate rows also belong to [#824](https://github.com/stevehickman/NeuroPulse/issues/824).

**What is asked.** Install the shared app (`app/NeurOneUI`, with Android in `app/android`) on a real device or computer, run the boxes in
this file and in your platform's file, and report a pass, a fail or *not run* for each, with the device, OS version and build id. Nothing
here is a decision. The Swift app (PR 946) and the Windows project (PR 1048) were deleted with the device-run gate waived, so no installed
shared app has yet been run on an iPhone or a Windows PC (`OI-UI-KMP-06`, `OI-PRES-07`). **Nothing in the repository may
act as if a box here has passed**, and a pass here does not turn on the [presence gate](../GLOSSARY.md#presence-gate) (`OFFER_PRESENCE_GATE` stays `false` in every host
until its own item says otherwise, `docs/np_app_presence_001.md` §7).

**One document per platform, or one document?** The files are split because the people who hold the hardware are different
people (an iPhone, a Windows PC, a Mac, an Android phone, any Chromium browser), each needs a different install and a different
[Bluetooth](../GLOSSARY.md#bluetooth) stack, and a tester should open one file and not skip around. What is the same on every platform is here once, so a
behaviour difference between platforms shows up as a different result for the same box, which is what the shared-UI rule
(`app/NeurOneUI/README.md`) says a difference must be. The two phone presence-gate runbooks (`../human-input/oi-pres-06-android-device-run.md`,
`../human-input/oi-pres-07-ios-device-run.md`) stay as they are and are referenced, not copied.

| Platform | File | Hub link under test |
|----------|------|---------------------|
| Android | `oi-ui-kmp-06-device-run-android.md` | `AndroidBleCentral` |
| iOS | `oi-ui-kmp-06-device-run-ios.md` | `IosBleCentral` (CoreBluetooth) |
| macOS (Apple Silicon) | `oi-ui-kmp-06-device-run-macos.md` | `DesktopBleCentral` over btleplug |
| Windows 10/11 x64 | `oi-ui-kmp-06-device-run-windows.md` | `DesktopBleCentral` over btleplug |
| Browser | `oi-ui-kmp-06-device-run-web.md` | `WebBleCentral` (Web Bluetooth) |
| Linux | none: development only, see `app/NeurOneUI/BUILDING.md` | |

How to install each build: `docs/external-facing/install-guide.md`; how a developer produces one: `app/NeurOneUI/BUILDING.md`. Every build is a test build.

## Rules for the run

1. **Never put health data in a report** (`CLAUDE.md` §5). That means no consent state, session values, [EEG](../GLOSSARY.md#eeg), impedance numbers,
   [heart rate](../GLOSSARY.md#heart-rate), profile contents, backup contents, recovery codes or passphrases, and no screenshot that shows any of it. Use throwaway
   data on a throwaway install. Say *what happened* ("the second prompt appeared"), never *what the data was*. A screenshot of a lock
   screen or an error is fine; crop anything else.
2. **A box you could not run is *not run*, never pass.** No hub means every hub box is not run. A guess is not a result.
3. **A result that differs from the expectation is a finding, not a tester error.** Many steps were written without a device and
   the expectation is general knowledge. Record what you saw in plain words.
4. **Do not flip a flag, edit a [controlled document](../GLOSSARY.md#controlled-document) or close an item.** Report back; the owner closes the item.
5. **No person wears the helmet, and no electrode touches a person, for this run.** This is a software run: the upload, the link and the
   screens. Whether a session then delivers stimulation is a bench question for the hardware team, with a load, not for this runbook.
6. **Do not add or paste a signing key, certificate, password or token** into the repository or a report. Where a build needs one,
   `BUILDING.md` names who supplies it.
7. **Never weaken a protection to get a box to pass** (`CLAUDE.md` §5.1, §23): no turning the gate off, no clear fallback, no
   unencrypted transfer, no shorter passphrase. If a step cannot pass without that, record it as a finding.

## C0. Record (fill in first)

| Field | Value |
|-------|-------|
| Platform | |
| Device model / computer | |
| OS and version (and browser and version, for the web) | |
| Build id (the commit, `BUILDING.md` "What is the build id?") | |
| Obtained from (CI artifact name and run, or local command) | |
| Installed how | |
| Hub present? (model/serial label only; firmware version if the app shows it) | |
| Tester and date | |
| Test build flag changes, if any (for example `OFFER_PRESENCE_GATE`) | |

## C1. First run and onboarding

- [ ] The app opens to a window or screen, not a crash or a blank. Note the time to first screen if it is noticeably long.
- [ ] **Age gate** appears first. Failing it blocks the rest. Pass it.
- [ ] **Biometric release** screen: the "what [NeurOne](../GLOSSARY.md#neurone) will never do" text is present; the **decline** path works and the app stays
      usable without the release (`REQ-ONBOARD-03`).
- [ ] **Research consent** screen: the two screens, S1 and S2, appear in that order; **select-all does not turn on [blanket consent](../GLOSSARY.md#blanket-consent)
      (L3)** (`CLAUDE.md` §6.2). Tick or leave as you like; this is throwaway state.
- [ ] The five tabs are there (Session, History, Consumables, Privacy, Settings) and each opens without a crash.
- [ ] Close and reopen the app. Record what survived: on every platform except the browser the onboarding state should still be
      there. **On the browser a reload starts over, by design** (`OI-PRES-08`; the page says so).
- [ ] **The user documents are in the install.** Find the `user-docs` folder of your platform (the platform file says where) and
      confirm `MANIFEST.txt` and `docs/external-facing/install-guide.md` are there and open. Every document listed in `docs/external-facing/README.md` is
      expected to be there, drafts included. Record any document the manifest lists but you cannot open.
- [ ] Nothing the app shows is cropped, overlapping or unreadable at the window or screen size you have. Resize the window (desktop,
      web) or rotate (phones).

## C2. Language

- [ ] Change the system language to **es-419** (Spanish, Latin America), restart the app: the text is Spanish.
- [ ] Do the same for **zh-Hans** (Simplified Chinese). The Compose resource fallback (`values-es`, `values-zh`) is unverified at
      run time, so an English screen here is a finding. Say which screens.
- [ ] **ar** (right-to-left), if the platform makes it easy: layout mirrors, nothing clipped. Optional.

## C3. The presence gate (`NP-APP-PRESENCE-001`)

**Throwaway data only**, as everywhere in this run. `OI-PRIV-19` and `OI-PRIV-62`, which made a locked launch able to overwrite sealed
state, are closed (2026-12-06), so the migration box is **expected to pass**; a failure there is a finding.

- [ ] **Default build.** With the flag at `false` (as shipped), **Settings has no "Lock my health data" control**, and the app never
      asks for a credential at launch. This is what is shipped; record it.
- [ ] **Phones:** run the boxes of `../human-input/oi-pres-06-android-device-run.md` (Android) or `../human-input/oi-pres-07-ios-device-run.md` (iOS) with a test
      build whose flag is `true`; record their results there, not here, and say here that you did.
- [ ] **macOS, Windows, Linux:** a test build with the flag in `DesktopPlatformServices.kt` set to `true` (never committed). The gate
      is a **passphrase** (`REQ-PRES-06`): Settings → **Lock my health data** → **Turn on** with no backup shows **Make a backup first**
      (`REQ-PRES-08`); after a backup, **Choose a passphrase** appears and the screen **says the computer cannot use a fingerprint or
      face** (the host-limit notice). After restart the app asks for the passphrase; a wrong one stays locked ("That passphrase did
      not open your health data."); the right one opens it. There is **no control to turn the gate off** (`REQ-PRES-09`). The
      steps and expectations per platform are in the platform file.
- [ ] **Browser:** **no gate is offered**, by ruling (`OI-PRES-08`). Pass if Settings has no such control and the page tells the
      person the state is not kept.

## C4. Hardware pairing and the hub link (needs a hub)

No hub: mark every box *not run*, and say so once.

- [ ] **Scan.** From **Settings → device setup → Connect Hub** (`SETUP_TITLE_BLE`), start a scan. The hub appears by name. Record the
      name format only (not any identifier that is unique to the unit).
- [ ] **Connect.** Select it. The app shows connected. Where the OS asks to pair or confirm, do so. If the app says **Pair your
      hub** (`BLE_PAIRING_REQUIRED_TITLE`), follow it and record whether the OS pairing dialog appeared or you had to open the system
      Bluetooth settings (the desktop hosts raise this on a refused serial read).
- [ ] **Link is encrypted** (`CLAUDE.md` §23): the app does not enter a "connected" state over a link the OS reports as not
      encrypted. Record what the app shows if you can see it, else *not run*.
- [ ] **Live values.** Open the Session tab: live status from the hub updates (heartbeat, battery or state). Do not record values.
- [ ] **Disconnect.** Switch the hub off mid-link: the app notices within a few seconds, shows disconnected, does not crash and
      does not keep showing stale live values. Switch it on again: the app reconnects, by itself or by a button. Record which.
- [ ] **Remember the hub** (desktop): quit and reopen; the app offers or reconnects to the last hub.
- [ ] Radio off or permission denied: turn Bluetooth off in the OS (or deny the permission). The app says what is wrong in plain
      words and does not crash.

## C5. Device setup and the Autonomous programming path (needs a hub)

- [ ] **Device setup** wizard (`SETUP_TITLE_WELCOME` → `SETUP_TITLE_COMPLETE`): each step can be reached, the safety acknowledgement
      is required before it continues, and the failure messages (`SETUP_ERROR_NOT_CONNECTED`, `…ZONE_MISSING`) read sensibly if you
      cause them (hub unplugged, module not seated).
- [ ] **Autonomous** (`SETUP_AUTONOMOUS_TITLE`): **Choose Protocol**, pick a stored protocol, upload. Record exactly what
      the hub answered: stored ("Protocol stored. Hub will run session without phone.") **or** a refusal, with the refusal text.
      Android, iOS and the desktop keep one signing key per installation (`REQ-SW03-73`; this was `OI-AND-SIGN-01`), and the
      browser signs with a new key each run. Pairing an app's key with a helmet is not built (`OI-FWHUB-49`), so a refusal is
      expected for now: report it as a finding, not as a failure of your install.
- [ ] A protocol that the validator refuses (for example an electrode-pair count above the hardware maximum) is refused **before**
      anything is sent (`VALIDATE_MSG_*`), with the reason shown.
- [ ] After upload, disconnect the app and power the hub from a [USB-C PD](../GLOSSARY.md#usb-pd) power bank **with no person wearing it**. Whether the
      hub then starts, and what its [LEDs](../GLOSSARY.md#led) show, is for the hardware team (rule 5): record only what you can see, or *not run*.
- [ ] **Pause, Resume and End** (`SWR-SS-05`, `SWR-SS-06`; the app half of `NP-IFU-001` `IFU-01`'s gate (3)), again **with no
      person wearing the headset**: start a session from the Session tab. Pause and Resume are offered only while the session's
      progress shows. Press Pause: the app shows the session paused. Press Resume: it shows it running again. Press End and
      confirm: the app shows it ended. Record what the app showed at each step, and whether the hub's own state followed, if
      you can see it. Do not unplug the cable as a stop test: what power removal does is the hardware team's (`OI-PWRSRC-11`).

## C6. Session data download (Download) (needs a hub with a session on it)

- [ ] Reconnect after a hub-side session: the app offers or performs the download. Record the transport ([BLE](../GLOSSARY.md#ble) or [USB-C](../GLOSSARY.md#usb-c)) and whether
      the app named it. **[USB-C CDC](../GLOSSARY.md#usb-cdc) payload encryption is a known gap** (`CLAUDE.md` §23, `OI-SIMFW-62`): note it, do not fix it.
- [ ] The History tab shows the session as a row (day-coarsened, `sessionDay`); you need not open its values.
- [ ] The **[SHDR](../GLOSSARY.md#shdr) upload** (device condition, to the fleet) runs only with the [warranty owner](../GLOSSARY.md#warranty-owner)'s consent for this helmet
      (`REQ-SHDR-08`): with consent off, nothing is uploaded; with it on, an upload happens or the app says why not. The fleet
      certificate pins are placeholders (`REQ-SHDR-04`), so **an upload failing closed is the expected result today**: record it, do
      not treat it as a regression.

## C7. Backup and restore

- [ ] **Make a backup** (Settings, backup): choose **Make me a recovery code** or **Use my own passphrase**. The app shows the code or
      asks for the passphrase and says to keep it (`MIGRATION_BACKUP_DONE_BODY`). **Write the code on paper; do not photograph it or
      put it in a report.**
- [ ] The backup file is saved where the platform file says. **Its name is random and its date is 1 Jan 1970** (`REQ-SW03-29` f)
      wherever the platform shows file dates. Note any real date or recognisable name.
- [ ] Restore on a **clean install** (uninstall or erase first): **Restore from a backup**, choose the file, enter the code:
      the throwaway state returns. A wrong code is refused in plain words (`MIGRATION_SECRET_BAD_CHECKSUM`) and changes nothing.
- [ ] **Automatic backup**, where the platform offers it (phones, and the desktop login item `LOGIN_ITEM_OPTION`): turn it on and note
      what the platform file says should happen. A locked or unreadable store makes **no** backup and asks again.
- [ ] A backup made on this platform restores on another platform of the one family (phone to phone at least; the cross-platform
      case is optional and is a finding either way).

## C8. Erase

- [ ] The erase **cannot be undone** and warns once: its button does nothing until the box `SETTINGS_ERASE_DEVICE_CONFIRM` (in the
      browser `SETTINGS_ERASE_LOCAL_CONFIRM`) is ticked. There is no path that bypasses the warning.
- [ ] **Erase** (Settings: `SETTINGS_ERASE_DEVICE_BUTTON` on a computer, `SETTINGS_ERASE_PHONE_BUTTON` on a phone,
      `SETTINGS_ERASE_LOCAL_BUTTON` in the browser). After the erase the app starts as a new install: onboarding again, the gate
      **Off**, no data.
- [ ] **Phones** (`SWR-MG-17` (d) to (f): built since 2026-12-01 (`OI-PRIV-78`), **never run on a real phone**). While the erase runs,
      its page (`SETTINGS_ERASE_DEVICE_RUNNING`) is the only one: no tab leads away from it, and rotating the phone does not stop it. If
      it takes longer than the phone's screen timeout, the screen stays on. Then the app starts again by itself, without closing, at
      the age gate, with the message `SETTINGS_ERASE_PHONE_DONE_TITLE`. Close and reopen the app before you press **OK**: the message
      comes again. After **OK** it does not. Record every line of it beyond `SETTINGS_ERASE_PHONE_DONE`: it names what the erase could
      not do.
- [ ] After the erase, nothing the app wrote remains that you can see, except the backups you made: the data folder (desktop), the
      Files app (iOS: only `NeurOne Backups`), app storage (Android), site data (browser). Say what remains by name only.
- [ ] **Phones:** a hub you paired is still in the phone's own Bluetooth list, which the app cannot change (`SWR-MG-09`). Record it, and
      forget the hub there. An app that is removed from an iPhone **without** an erase leaves its keys with the system (`SWR-MG-36`):
      known.

## C9. Stability

- [ ] Leave the app open and idle for 30 minutes (and, on a laptop or phone, sleep and wake it): it still responds.
- [ ] Quit from the system's quit (not the window close button, on desktop) and relaunch twice. No crash dialog, no stuck process.
- [ ] Anything the OS reports as a crash, hang or "not responding": record the time and the OS crash report's file name; attach the
      report only after you have read it for health data (there should be none).

## Findings table (copy one row per finding)

| # | Box | Platform / device / OS / build id | What was expected | What happened (words only, no health data) | Pass / Fail / Not run | Severity guess (blocks a run / annoying / cosmetic) | Evidence file (name only) |
|---|-----|-----------------------------------|-------------------|-------------------------------------------|-----------------------|-----------------------------------------------------|---------------------------|
| 1 | | | | | | | |

## What to send back

The filled C0 table, this file's boxes and the platform file's boxes as pass, fail or not run, and the findings table. Say if
every box that could run did pass, and who ran it and when, so the [open items](../GLOSSARY.md#open-item) can be updated by their owners
(`OI-UI-KMP-06`, which holds the desktop run since `OI-UI-KMP-02` closed, and per platform `OI-UI-KMP-03` (Bluetooth), `OI-PRES-06`/`-07` (phones)). A fail is
an open finding.
