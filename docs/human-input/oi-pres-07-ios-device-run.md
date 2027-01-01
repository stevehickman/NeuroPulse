# OI-PRES-07 — run the presence gate on an iPhone (with OI-UI-KMP-06's first device run)

**Status:** DRAFT, not sent. **Reviewed against the code again 2026-12-08** (Claude Code session): what the 2026-11-21 review warned about is closed, and boxes are added for what was built since. Each change is marked **[review 2026-12-08]**.

**From:** Software (Claude Code session, 2026-10-22).

**To:** whoever holds the device; unnamed.

**GitHub issue:** [#824](https://github.com/stevehickman/NeuroPulse/issues/824). Findings from the review of this runbook: [#935](https://github.com/stevehickman/NeuroPulse/issues/935) (erase leftovers; fixed by [#944](https://github.com/stevehickman/NeuroPulse/pull/944)), [#936](https://github.com/stevehickman/NeuroPulse/issues/936) (no [Keychain](../GLOSSARY.md#keychain) item after passcode removal; decided by [#1267](https://github.com/stevehickman/NeuroPulse/pull/1267), `REQ-PRES-09` (d))

**What is asked.** Run the iOS presence-gate binding on an iPhone, and the first device run of the shared iOS host (`OI-UI-KMP-06`), and report each result. A pass or a fail with the device, OS version and log line for each box. Nothing here is a decision, and nothing in the repo may act as if it has passed: `OFFER_PRESENCE_GATE` stays `false` until it has (`docs/np_app_presence_001.md` §7).

**What is known and what is assumed.** The test points come from `docs/np_app_presence_001.md` Rev 9 §6–§7 and `REQ-PRES-01` to `-09`. The steps were written without a device: the Xcode background-task command, what the Files app shows, the behaviour at the end of the 15-second window and the notification behaviour while locked are general knowledge, not checked against the code. Where the result differs, that is a finding.

**Read before running (code review of this runbook against the code, 2026-11-21; updated 2026-12-08).** (1) **[review 2026-12-08]** `OI-PRIV-19` and `OI-PRIV-62` are **closed** (#1240, #1233): every store now holds what is done locked as an operation, on disk in the held-change record, and replays it at the unlock, so a locked launch no longer overwrites sealed consent and box 1f is expected to **pass**. Use a throwaway install all the same: this is a test build. (2) **[review 2026-12-08]** The two questions boxes 1e and 1g were tied to are settled: the erase destroys the gated Keychain item and the flag (#935, fixed by #944), and a gated install whose item is gone opens gated with a notice (#936, `REQ-PRES-09` (d)). A result that differs there is a finding. (3) Several boxes below were corrected from the first draft; each says why.

**What to send back.** Pass or fail per box; device model, OS version and (iOS) Xcode version; the exact prompt type seen; and any log line for a failure. If all of it passes, say so and name who ran it and when, so the [open item](../GLOSSARY.md#open-item) can be closed in the owning file and logged in `docs/status/completed-decisions.md`. A failure is an open finding: do not flip the flag. Do not include any health data from the device (CLAUDE.md §5).

Section 0 below is shared with `oi-pres-06-android-device-run.md`.

## 0. Common set-up (both platforms)

- [ ] Branch from `main`. In the **test build only**, flip the flag to `true`:
  - Android: `OFFER_PRESENCE_GATE` in `app/android/app/src/main/kotlin/life/neurone/app/NeurOneApplication.kt` (a `const val` in the companion object)
  - iOS: `OFFER_PRESENCE_GATE` in `app/NeurOneUI/shared/src/iosMain/kotlin/life/neurone/shared/IosPlatformServices.kt` (a `private const val` at the end of the file)
  - Never commit it as `true` until the boxes below pass (the open items say `OFFER_PRESENCE_GATE` stays false until then).
- [ ] You need a device **with a screen lock set** (PIN/passcode), one **biometric enrolled**, and a second biometric you can add/remove.
- [ ] Use a fresh install, then a second pass over an **existing install with data** (for the migration, REQ-PRES-07).
- [ ] Before turning the gate on, create some UHDR-class data: finish onboarding, tick a research consent category,
      and (if you have no hub) note that session history will be empty — that is fine; consent state is enough to prove the migration.
      **Throwaway install only** (a test build; `OI-PRIV-19`, which once made this a hazard to real consent, is closed).
- [ ] Have a **backup made under a recovery code or passphrase you wrote down** (REQ-PRES-08): the app will insist on it.

## 1. iOS (OI-PRES-07, and the first device run of the shared iOS host, OI-UI-KMP-06)

Requires a Mac with Xcode (the project compiles on `macos-15` CI with Xcode 16.4), an iPhone on iOS 17+ with a passcode and Face ID/Touch ID, and an Apple developer team for signing.

### 1a. Build and install
- [ ] The Mac needs a **[JDK](../GLOSSARY.md#jdk)** (and probably the Android [SDK](../GLOSSARY.md#sdk)): the pre-build phase runs `app/android/gradlew :shared:embedAndSignAppleFrameworkForXcode`.
- [ ] Set your Team ID in `app/NeurOneUI/iosApp/Signing.local.xcconfig` (copy `Signing.local.xcconfig.example`; git-ignored). A Team set only in Xcode is lost at the next `xcodegen generate`.
- [ ] `brew install xcodegen`; `cd app/NeurOneUI/iosApp && xcodegen generate --spec project.yml`.
- [ ] Open `NeurOneUI.xcodeproj`. The bundle id is pinned to `life.neurone.app` in `project.yml`; use another id only by editing `project.yml` for the test build.
- [ ] Capabilities: **HealthKit is not needed** (the HealthKit read is retired). Background modes (*processing*) and `BGTaskSchedulerPermittedIdentifiers` (`life.neurone.ui.backup`) come from `project.yml`: **verify** they are in the generated Info.plist, do not add them by hand.
- [ ] Build to the **iPhone** (not the simulator: the simulator has no Secure Enclave / background scheduler).
- [ ] First launch: trust the developer certificate on the phone if asked (Settings → General → [VPN](../GLOSSARY.md#vpn) & Device Management).
- [ ] App launches; the hub link has never touched a radio (OI-UI-KMP-06) — a failure to connect without a hub is expected; note any crash.

### 1b. Turning it on and the prompt asking ONCE (REQ-PRES-01..03)
- [ ] Settings → **Lock my health data**: **Off**. **Turn on** without a backup → **Make a backup first**.
- [ ] Make the backup (recovery code/passphrase), turn on → **Face ID prompt appears once** (not twice), and the **Face ID usage string** reads "[NeurOne](../GLOSSARY.md#neurone) asks for Face ID to confirm it is you before it opens your health data, if you turn that on."
- [ ] Kill the app (swipe up), reopen → app lock screen, one prompt, then content.
- [ ] Background <5 min → returns unlocked; >5 min → asks again.
- [ ] Pull down Control Centre / take an incoming call/system alert while open → **does not re-lock** (the foreground signal ignores will-resign-active).
- [ ] **[review 2026-12-08]** The unlock screen shows, every time, the line that what is recorded while health data is locked is lost if the app closes before you unlock (`REQ-PRES-12` (c)), whether or not anything happened while locked.
- [ ] **[review 2026-12-08] Unlock, then kill and reopen, twice** → it asks and unlocks each time, and the data is there each time (`REQ-PRES-11` (a)). This is the restart the shared-code fix of `OI-PRIV-62` (1) left for this run: the first build read the flag `np.presence.enabled` from the shared defaults as false after the first unlock and opened ungated. Record that Settings shows **On** after each restart.
- [ ] **[review 2026-12-08]** Unlock, background the app, set the phone's clock **back** by an hour (Settings → General → Date & Time, automatic off), return within 5 minutes → it asks again (`REQ-PRES-11` (c): a clock going backwards locks).

### 1c. Passcode fallback with Face ID declined (REQ-PRES-04)
- [ ] At the prompt choose **Enter Passcode** (or decline Face ID in Settings → NeurOne → Face ID) → the **device passcode unlocks**.
- [ ] Wrong passcode → stays locked.

### 1d. A new face or fingerprint (key must stay usable)
- [ ] **First make sure the Keychain item exists.** It is created by the first write after an unlock, not at turn-on (`IosGatedSecretKeyStore.store`). After the turn-on relaunch and unlock, change something (tick a consent category), then kill and reopen and unlock again. Without this the box passes without testing anything.
- [ ] Add a second Face ID appearance (or Touch ID finger). Reopen → unlocks and **no data lost**.
- [ ] Unlock using the new one as well.

### 1e. Removing the passcode (key must be deleted)
- [ ] Do this only after the 1d item exists-check. Turn the passcode off in system settings (this erases some on-device credentials; iOS will warn you).
- [ ] Reopen the app → with no passcode, `LAPolicyDeviceOwnerAuthentication` fails, so **expect the lock screen to stay up** ("It could not be unlocked"). Nothing opens in the clear or ungated (REQ-PRES-09 b). Record exactly what is shown.
- [ ] Set a passcode again and reopen. The item is gone, so the read finds no item (`Read.NoItem`) and `unlock` reports unlocked with no key. **Expected, since #936 was decided (2026-12-07, `REQ-PRES-09` (d)):** the app opens gated with the earlier health data absent, writes nothing in the clear, seals what is written from now on under a new Keychain item, and shows a notice that some saved health data could not be opened and the backup brings it back; **OK** dismisses it and it does not return at the next launch. Record what each screen shows.
- [ ] **Restore from the backup** → data returns.

### 1f. Migration (REQ-PRES-07) on an install with data
- [ ] Consent ticks, onboarding, anything in history before turning on; after turn-on + reopen + unlock: **all still present**.

### 1g. Cannot be turned off; erase returns to factory
- [ ] No switch to turn the gate off. **Erase** → gate **Off** and data gone. Also check after the erase that **relaunch does not ask for Face ID** (the flag `np.presence.enabled` is gone) and, if you can inspect the Keychain, that the item `life.neurone.uhdr-key` is gone. **[review 2026-12-08]** The erase now destroys the gated item and the flag (`EraseDeviceModel`, #935 fixed by #944); a leftover is a finding.

### 1h. While locked (device tier)
- [ ] **Needs a hub.** Reminders are [measurement-triggered](../GLOSSARY.md#measurement-triggered) from the hub's live counts (`CLAUDE.md` §2.3), so without one no notification can fire: mark this box *not run*, not passed.
- [ ] Allow **Notifications** when asked. Lock the app (background >5 min) → a **consumable reminder** arrives. The title is the app name and the subtitle only says action is needed; the **body carries the detail**. Record Settings → Notifications → NeurOne → Show Previews, because iOS shows the body on the lock screen unless previews are hidden, and nothing personal may be readable there.

### 1i. Shared-host checks (OI-UI-KMP-06, host decisions of 2026-10-20/21)
- [ ] **Bundle id** is `life.neurone.app`.
- [ ] **Landscape**: rotate the **iPhone** to both landscapes; layout holds, nothing clipped.
- [ ] **iPad** (if you have one): side rail from 600 dp, content max width ~840 dp (UC-099).
- [ ] **Files app**: the app's Documents folder is visible (file sharing on); a backup made in-app appears there. (REQ-UHDRFP-01: the [UHDR](../GLOSSARY.md#uhdr) folder is *inside* Documents — confirm what the Files app shows, and note it: it is a known open question, OI-EDF-01.)
- [ ] **Backup**: make a health-data backup; open the folder and confirm **file names are random** and **file dates show 1 Jan 1970** (REQ-SW03-29 f, new in #680). Note any real date you see.
- [ ] **Automatic backup**: turn on, then lock the phone on charge overnight (the task exists only after automatic backup is on, because that submits the request; Xcode's *Simulate Background Fetch* is a different mechanism and does not run it; in the debugger console use `e -l objc -- (void)[[BGTaskScheduler sharedScheduler] _simulateLaunchForTaskWithIdentifier:@"life.neurone.ui.backup"]` in the Xcode debugger console). Expect a backup file set to appear; a locked/unreadable store must make **no** backup and ask again.
- [ ] **Release screen**: onboarding's release screen now shows "what NeurOne will never do" (REQ-ONBOARD-03, restored in #681); **decline** path works.
- [ ] **VoiceOver on**: the coherence score is announced politely during a session (needs a hub; skip without one).
- [ ] **Locale**: switch phone language to es-419 and zh-Hans; text appears translated (the Compose resource fallback `values-es`/`values-zh` is unverified at runtime).
- [ ] **Hub link**: with a hub, the first time `IosBleCentral` touches a radio: scan finds the hub, connects, disconnect clears state. Record.

### 1j. Record
- [ ] Device, iOS version, Xcode version, pass/fail per box, Console.app logs filtered on `NeurOne` for any Keychain error codes (`errSec…`).

### 1k. Leftover Keychain items after a reinstall (`SWR-MG-36`, `OI-PRIV-78` Q2)
Run this with the gate **on** (the test build of §0), so both Keychain items exist, and record the Console.app lines that start `NeurOne: first launch after a reinstall`.
- [ ] **Survival and purge.** Make the data key and the gated key exist (1d's exists-check). Remove the app, reinstall the same test build and launch it. Expect the log line naming `life.neurone.data-key` and `life.neurone.uhdr-key`: it is written only for an item `SecItemDelete` found, so it is also the evidence that the items outlived the app, the platform behaviour `OI-PRIV-78` assumes and Apple does not document. Expect **no Face ID or passcode prompt** for the deletion and the app opening as a new install (gate off, no data). A reinstall that logs nothing means either the items did not survive (record it: `OI-PRIV-78` then rests on a false premise) or something wrote to the container before the check (record what is in the app's defaults domain).
- [ ] **No second purge.** Write some data, kill and relaunch: no purge line, data still there, the gate key still usable after turning the gate on again.
- [ ] **Upgrade keeps the key.** Install a build from before `SWR-MG-36` (no marker), write data (and turn the gate on), then install this build over it **without removing the app**. Expect no purge line, every value still readable, and the gate still asking.
- [ ] **Restore.** If you can: back the phone up, restore it, and launch. Expect no purge line; record whether the values open (on the same phone) or read as locked (on another phone, where `ThisDeviceOnly` keys do not come back).

## 2. After the runs

- [ ] If every box in section 1 passes: close this item in `docs/np_app_presence_001.md` §7 and `docs/status/pending-decisions.md`, then flip `OFFER_PRESENCE_GATE` to `true` in a **separate** change (keep the flag change reviewable on its own).
- [ ] Any failure: do **not** flip the flag; open an item with the exact box, device and log line.
- [ ] Rule to keep in mind throughout (REQ-PRES-09): a fix must never weaken UHDR protection — no turn-off, no fallback that opens ungated, no shorter/easier passphrase.
