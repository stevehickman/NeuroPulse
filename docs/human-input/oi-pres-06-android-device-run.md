# OI-PRES-06 — run the presence gate on Android devices

**Status:** DRAFT, not sent. **Reviewed against the code 2026-12-06** (Claude Code session): boxes added for what was built since 2026-10-22 (`REQ-PRES-10` to `-12`; `OI-PRIV-19` and `OI-PRIV-62` are closed, so this run is what keeps the flag false), §1c corrected, and two outcomes predicted by reading the code (§1f). Each is marked **[review 2026-12-06]**.

**From:** Software (Claude Code session, 2026-10-22).

**To:** whoever holds the device; unnamed.

**GitHub issue:** [#824](https://github.com/stevehickman/NeuroPulse/issues/824)

**What is asked.** Run the Android presence-gate binding on a device at [API](../GLOSSARY.md#api) 29, 30 and 36 and report each result. A pass or a fail with the device, OS version and log line for each box. Nothing here is a decision, and nothing in the repo may act as if it has passed: `OFFER_PRESENCE_GATE` stays `false` until it has (`docs/np_app_presence_001.md` §7).

**What is known and what is assumed.** The test points come from `docs/np_app_presence_001.md` Rev 9 §6–§7 and `REQ-PRES-01` to `-09`. The steps were written without a device: the Xcode background-task command, what the Files app shows, the behaviour at the end of the 15-second window and the notification behaviour while locked are general knowledge, not checked against the code. Where the result differs, that is a finding.

**What to send back.** Pass or fail per box; device model, OS version and (iOS) Xcode version; the exact prompt type seen; and any log line for a failure. If all of it passes, say so and name who ran it and when, so the [open item](../GLOSSARY.md#open-item) can be closed in the owning file and logged in `docs/status/completed-decisions.md`. A failure is an open finding: do not flip the flag. Do not include any health data from the device (CLAUDE.md §5).

## 0. Common set-up (both platforms)

- [ ] Branch from `main`. In the **test build only**, flip the flag to `true`:
  - Android: `OFFER_PRESENCE_GATE` in `app/android/app/src/main/kotlin/life/neurone/app/NeurOneApplication.kt` (a `const val` in the companion object)
  - iOS: `OFFER_PRESENCE_GATE` in `app/NeurOneUI/shared/src/iosMain/kotlin/life/neurone/shared/IosPlatformServices.kt` (a `private const val` at the end of the file)
  - Never commit it as `true` until the boxes below pass (the open items say `OFFER_PRESENCE_GATE` stays false until then).
- [ ] You need a device **with a screen lock set** (PIN/passcode), one **biometric enrolled**, and a second biometric you can add/remove.
- [ ] Use a fresh install, then a second pass over an **existing install with data** (for the migration, REQ-PRES-07).
- [ ] Before turning the gate on, create some UHDR-class data: finish onboarding, tick a research consent category,
      and (if you have no hub) note that session history will be empty — that is fine; consent state is enough to prove the migration.
- [ ] Have a **backup made under a recovery code or passphrase you wrote down** (REQ-PRES-08): the app will insist on it.

## 1. Android (OI-PRES-06) — run on API 29, API 30 and API 36

Build: `cd app/android && gradle :app:assembleDebug` (needs [SDK](../GLOSSARY.md#sdk) + [NDK](../GLOSSARY.md#ndk)), install with `adb install -r app/build/outputs/apk/debug/*.apk`.
Use three devices or emulators (API 29, 30, 36). Emulators are fine for API behaviour, but run at least one **physical** device for the biometric sensor.

For **each** API level:

### 1a. Turning it on
- [ ] Settings → **Lock my health data** shows state **Off**.
- [ ] Press **Turn on** with no backup made → it shows **Make a backup first** and does not turn on (REQ-PRES-08).
- [ ] Make a backup under a recovery code/passphrase, return, **Turn on** → a system prompt appears.
- [ ] A line says it **takes effect the next time the app opens**; state reads **On**.

### 1b. The prompt (REQ-PRES-03, -04)
- [ ] Force-stop the app and reopen (cold start) → the **lock screen of the app** appears, no content composed behind it.
- [ ] **Biometric** prompt: fingerprint/face unlocks.
- [ ] **PIN-only**: cancel biometric, use the device PIN/pattern/password → unlocks. The prompt must **never be biometrics-only** (REQ-PRES-04).
- [ ] Wrong PIN/biometric → stays locked, no crash, no data shown.
- [ ] Background the app for **less than 5 minutes**, return → still unlocked. Background for **more than 5 minutes**, return → asks again (REQ-PRES-03, UC-105).
- [ ] Unlock, put the screen to sleep, wake → behaves as foreground/background as above.
- [ ] **[review 2026-12-06]** The unlock screen shows, every time, the line that what is recorded while health data is locked is lost if the app closes before you unlock (`REQ-PRES-12` (c)), whether or not anything happened while locked.
- [ ] **[review 2026-12-06] Unlock, then force-stop and reopen, twice** → it asks and unlocks each time, and the data is there each time (`REQ-PRES-11` (a)). This is the restart the shared-code fix of `OI-PRIV-62` (1) could not run on Android: the flag is in this app's own preferences (`np-uhdr-key`), so record that the state reads **On** after each restart.
- [ ] **[review 2026-12-06]** Unlock, background the app, set the device clock **back** by an hour, return within 5 minutes → it asks again (`REQ-PRES-11` (c): a clock going backwards locks).

### 1c. The 15-second window (UC-107)
**[review 2026-12-06] Corrected.** The first draft expected a second prompt after 15 s. The code does not do that: `AndroidGatedSecretKeyStore.unlock` unwraps the data key once, inside the [Keystore](../GLOSSARY.md#keystore)'s 15-second window, and holds it in memory until the lock closes, so nothing asks again while unlocked. The window only bounds the **first use of the Keystore key after a prompt**: unwrapping at the unlock, and wrapping a new data key the first time one is kept.
- [ ] After a successful prompt, use the app for **more than a minute**, reading consent and history → no second prompt, nothing fails to load.
- [ ] **The first launch after turning the gate on:** the prompt, then the data shows. That unlock moves the values sealed before the gate onto the key made and wrapped when the gate was turned on; if the data is missing or the app shows "could not be unlocked", record the logcat line (`UserNotAuthenticatedException` means the window closed first).

### 1d. Migration (REQ-PRES-07) — existing install with data
- [ ] Before the update/turn-on: note your consent ticks and onboarding state.
- [ ] Turn on, close the app, reopen, unlock → **every earlier value is still there** (consent ticks, withdrawal state, history if any). Nothing reset.
- [ ] Withdraw a consent **while locked** is not possible (content is not composed) — instead: unlock, change a consent, lock, unlock → the change survived.

### 1e. A new fingerprint (key must stay usable)
- [ ] Add a **second fingerprint/face** in system settings. Reopen app → still unlocks with the **old** one, and the key is still usable (no data lost).
- [ ] Unlock with the **new** one too.
- [ ] Remove the new one again → old one still works.

### 1f. Removing the screen lock (key must be lost; backup is the way back)
- [ ] Remove the screen lock in system settings (set to None). Reopen the app.
- [ ] Expected: the gate key is **gone**; [UHDR](../GLOSSARY.md#uhdr) data cannot be read; the app does **not** open ungated or unsealed, and writes nothing in the clear (REQ-PRES-09 b).
  **[review 2026-12-06] Predicted by reading the code, not run:** with no screen lock the system prompt cannot be shown, so `unlock` answers false and the app stays on its unlock screen with "could not be unlocked". The unlock screen offers no erase, so the only ways on are setting a lock again or Android's own *Clear storage*. Record what the screen says and whether anything else is reachable.
- [ ] Set a lock again, reopen and unlock. **[review 2026-12-06] Predicted:** the prompt passes, the wrapped key opens under nothing (Android deleted the Keystore key), and the app opens with the earlier health data absent, not as an error, and **since #936 was decided (2026-12-07, `REQ-PRES-09` (d)) shows a notice** that some saved health data could not be opened and the backup brings it back; **OK** dismisses it and it does not return at the next launch. Record what each screen shows.
- [ ] **Restore from the backup** you made under the recovery code, **more than a minute after the unlock** → data returns. **[review 2026-12-06] Fixed before the run:** the code predicted this to fail (the first write made the new data key, and the Keystore lets the wrapping key be used only within 15 s of the prompt, `UC-107`). `AndroidGatedSecretKeyStore.unlock` now makes and wraps the data key at the unlock when there is none. If the restore fails, record the logcat line (`UserNotAuthenticatedException` means the fix did not hold).

### 1g. The gate cannot be turned off (REQ-PRES-09 a)
- [ ] Look in Settings → there is **no switch to turn it off**.
- [ ] **Erase** (Settings → erase) → device returns to factory state; after that the gate is **Off** again (OI-PRES-10), and a new run starts clean.

### 1h. What must still work while locked (device tier, REQ-PRES-05)
- [ ] With the app locked: a consumable reminder notification still fires; the fleet/warranty upload still runs when the [warranty owner](../GLOSSARY.md#warranty-owner) consented in the past (the [device-tier](../GLOSSARY.md#device-tier) list in NP-APP-PRESENCE-001 §4; `REQ-SHDR-10` (l)).
- [ ] Nothing about the person (consent, history, profiles) is shown while locked.

### 1i. Record
- [ ] For each API: Pass/Fail per box, device model, Android version, exact prompt type, and any logcat error (`adb logcat | grep -i "keystore\|biometric\|presence"`).

## 2. After the runs

- [ ] If every box in section 1 passes: close this item in `docs/np_app_presence_001.md` §7 and `docs/status/pending-decisions.md`, then flip `OFFER_PRESENCE_GATE` to `true` for that platform in a **separate** change (keep the flag change reviewable on its own).
- [ ] Any failure: do **not** flip the flag; open an item with the exact box, device and log line.
- [ ] Rule to keep in mind throughout (REQ-PRES-09): a fix must never weaken UHDR protection — no turn-off, no fallback that opens ungated, no shorter/easier passphrase.
