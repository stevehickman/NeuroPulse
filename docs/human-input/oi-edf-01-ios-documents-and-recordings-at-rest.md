# Question for the principal: OI-EDF-01, what the iOS Documents folder shows, and whether the app seals the recordings it keeps

**Status:** ANSWERED 2026-12-11 by [the principal](../GLOSSARY.md#the-principal): Q1 A, Q2 A, Q3 A (§0). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#725](https://github.com/stevehickman/NeuroPulse/issues/725) (the privacy-review issue that groups
`OI-BACKUP-01`, `OI-BACKUP-02` and `OI-EDF-01`)

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-EDF-01` in `docs/status/pending-decisions.md`; privacy review of 2026-10,
Finding 8; `REQ-UHDRFP-01`). Drafted 2026-12-10.

**To:** the principal, with:
- the Privacy Lead on Q1 and Q2;
- Software (the App Lead), on the iOS host and the shared core;
- Firmware on Q2's note on the hub, for the transfer half it does not ask.

**Response needed:** an option for each of Q1 to Q3 (§3), a short rationale (`CLAUDE.md` §18), anything that would reopen
it, and a name, role and date.

## 0. Rulings (the principal, 2026-12-11)

The principal answered "ok" on 2026-12-11, in a design session, in the same message that accepted the recommendations
for `OI-PRIV-80` (2), `OI-PRIV-64` and `OI-BACKUP-02`. It is read as accepting this brief's recommendation (§4), so its
reasons are the rationale. No condition that would reopen it was given; §6's example stands. The questions below this
section are kept as the trail.

| Q | Ruling |
|---|--------|
| Q1 | **A.** Documents holds what the person takes out: the sealed backup folder (`NeurOne Backups`) and any recording the person exports. `UHDR/` and `shdr_staging-<key>.bin` move to Application Support, which the Files app and file sharing do not show, with a one-time move of anything an earlier build left in Documents. |
| Q2 | **A.** The app seals each recording as it lands, on every host, with the core's archive (`RecordingArchive`), under the key it seals other [UHDR](../GLOSSARY.md#uhdr) with; under the [presence gate](../GLOSSARY.md#presence-gate), that is the key the person's presence releases (`NP-APP-PRESENCE-001`). Plain [EDF+](../GLOSSARY.md#edf) is written only when the person exports a recording, after being told that the copy is not protected. The backup and the deletion read through the seal. |
| Q3 | **A.** The recordings keep `completeUntilFirstUserAuthentication`, to be revisited with the presence gate. |

**Not asked, so not ruled:** the transfer half of part (2), which is `CLAUDE.md` §23 (`OI-SIMFW-62`, `OI-SIMFW-71`).

**What follows** is §5. None of it is built. The seal changes `WaveformBackup` and `RecordingDeletion`, as the build
for `OI-PRIV-80` (2) does, so the two are built one after the other.

## 1. The question

The iOS app declares file sharing:
- `UIFileSharingEnabled` and `LSSupportsOpeningDocumentsInPlace` in `app/NeurOneUI/iosApp/Info.plist` lines 23 to 28;
- the same two keys in `app/NeurOneUI/iosApp/project.yml` lines 39 and 40, from which the plist is generated.

The [open item](../GLOSSARY.md#open-item) named the retired Swift app's `app/ios/SupportingFiles/Info.plist`. These are the shared app's
equivalents.

With those keys, everything in the app's Documents folder shows in the Files app, and in a paired computer's file
sharing. iOS cannot share one subfolder and hide the rest.

Three questions follow:
1. **Q1:** what Documents should hold;
2. **Q2:** whether the app should seal the recordings it keeps, whatever folder they are in. This is the at-rest half of
   the open item's part (2);
3. **Q3:** which file protection class those recordings take, part (3).

Plain form: **anyone who has your unlocked iPhone, or a computer it trusts, can open your raw [EEG](../GLOSSARY.md#eeg) recordings from the
Files app. What should be visible there, and should the recordings be encrypted by the app as well?**

## 2. What is known (read in the code and documents on `main`, 2026-12-10)

### 2.1 What Documents holds today (`IosPlatformServices.kt`)

| Path | What it is | Sealed by the app? | Why it is there |
|------|-----------|-------------------|-----------------|
| `Documents/UHDR/session_<id>.edf` | The raw EDF+ recordings the hub sends: EEG and [HRV](../GLOSSARY.md#hrv) waveforms, UHDR (`CLAUDE.md` §5.1) | **No.** Protection class `completeUntilFirstUserAuthentication`, left out of iCloud and iTunes backups (`IosUhdrFolder`, `REQ-UHDRFP-01`) | The Swift app kept them there for the person to export (ISA ISC-54) |
| `Documents/NeurOne Backups/` | The health-data backup: the sealed bundle, the sealed recordings (`wf-*.npa`), and a device move's claim and confirmation | Yes (`SWR-MG-02`, `REQ-SW03-29`); file times are the epoch (`REQ-SW03-29` (f)) | So the person can copy the backup to a drive or another phone through the Files app. iOS has no folder the person picks, as Android has |
| `Documents/shdr_staging-<key>.bin` | The hub's [SHDR](../GLOSSARY.md#shdr) record, one per helmet, waiting for upload; the key is the [warranty owner](../GLOSSARY.md#warranty-owner) store's salted hash for the helmet (`IosShdrStaging`, `IosHttpTransport.kt` lines 188 to 200, `REQ-SHDR-08` (f)) | No | Kept beside the rest when it was written; nothing needs the person to see it |

### 2.2 What the recordings are exposed to

- **The Files app on the unlocked phone,** and anything another app opens through it.
- **A computer the phone trusts,** through file sharing.
- **Not iCloud or iTunes backups:** they are excluded.
- **Not the app's own sealing.** §5.1 says that until the presence gate is built, "the apps seal UHDR under a key the
  device releases without the person". The recordings are not sealed by the app, so the presence gate, when built, would
  not cover them either.

The same holds on the other hosts that keep recordings, without the Files app:
- Android keeps them in the app's private files folder (`filesDir/UHDR`), which no other app can read;
- a computer keeps them in the app's data folder (`DesktopUhdrFolder`), readable by anything running as the user.

### 2.3 The transfer half, not asked here

The open item's part (2) also asked whether the hub encrypts the EDF+ file before transfer. That half is now
`CLAUDE.md` §23 (locked 2026-11-11): every download is encrypted on every transport, tracked by `OI-SIMFW-62` and the
`OI-SIMFW-71` secure channel. The hub has no Download path yet (`NP-FW-HUB-001` §2, the `EDF_REQUEST` row). Whatever the
transfer does, the file the app then stores is plain EDF+. That is the at-rest half, Q2.

### 2.4 How much is live

No unit has shipped, and no hub delivers a recording, so no phone holds one. The SHDR staging is written once a helmet
stages a record, and no helmet does yet (`OI-BLE-01`). A move costs nothing to migrate today.

## 3. Questions

**Q1. What does Documents hold?**

- **A. What the person takes out: the sealed backup folder, and any recording the person exports (recommended).**
  - `UHDR/` and `shdr_staging-<key>.bin` move to Application Support, which the Files app and file sharing do not show.
  - The backup stays where the person can copy it: its contents are sealed and its file times are the epoch.
  - A recording leaves only when the person exports it (Q2).
  - **Cost:** the folders move; the clear, the erase and the reinstall purge already cover both folders
    (`migrationFiles`, `IosReinstallPurge`). The person can no longer reach the raw recordings by browsing.
- **B. Explicit exports only: the backup moves too.** This is the open item's "keeps Documents for exports only and moves
  everything else".
  - **Cost:** the backup is then not reachable through the Files app, and iOS has no other way to carry it:
    - a backup saved through the document picker as a file carries no recordings (`REQ-SW03-29` (d));
    - a folder the person picks, as Android has, is not built for iOS, and whether iOS lets an app write to a picked
      folder unattended was not checked.

    Until one of those exists, the iOS backup stays on the phone it protects.
- **C. Turn file sharing off.** Nothing in Documents shows, and every export and backup goes through the document picker.
  - **Cost:** as B for the backup, and an export needs the picker every time.
- **D. Leave it (not recommended).** The raw recordings stay readable from the Files app and from any computer the phone
  trusts.

**Q2. Does the app seal the recordings it keeps?** (the at-rest half of part (2))

- **A. Yes, on every host, as each recording lands; plain EDF+ only when the person exports one (recommended).**
  - Each recording is sealed with the core's archive (`RecordingArchive`, the seal the backup already uses), under the
    key the app seals other UHDR with. Under the presence gate, when it is built, that is the key the person's presence
    releases (`NP-APP-PRESENCE-001`).
  - An explicit export writes a plain EDF+ copy where the person chooses, after saying that the copy is not protected.
  - The backup and the deletion read through the seal.
  - **Cost:**
    - a format for recordings at rest;
    - 16 bytes per 64 KiB chunk plus a header (`archive.rs`);
    - changes to download, backup, restore, deletion and export;
    - a background backup can read a sealed recording only while the key is available. Under the gate that means
      while the person is present (Q3).
- **B. No. Rely on the folder (Q1) and the protection class (Q3).** The recordings stay plain EDF+ in a folder only the
  app's container reaches.
  - **Cost:** any code that can read the container reads them. That includes a computer's backup of the app's data on
    hosts that make one, and the desktop's data folder. The presence gate would not cover the recordings.

**Q3. Which protection class do the recordings take?** (part (3))

- **A. Keep `completeUntilFirstUserAuthentication` (as built).** The automatic backup runs in the background while the
  phone is locked (`REQ-UHDRFP-01` (b)).
- **B. Use `complete`, and run the automatic backup of recordings only while the phone is unlocked.** The recordings then
  cannot be read while the phone is locked.
  - **Cost:** a backup that waits for the person to open the phone, so it may run less often.
- Under Q2 A the class matters less: the seal protects a recording whatever the class. B still adds the lock screen as a
  second barrier.

**UHDR.** No option lowers a protection UHDR has (`CLAUDE.md` §5.1). Q1 A to C and Q2 A raise it. Q1 D and Q2 B record
what is.

## 4. Recommendation

**Q1 A, Q2 A, Q3 A.**
- **Q1 A** takes the raw recordings and the SHDR staging out of view, and keeps the one thing the person must be able to
  carry, already sealed, where they can carry it. B and C would leave iOS with no backup that leaves the phone.
- **Q2 A** is the only option under which the recordings are protected wherever they sit, and the only one the presence
  gate can cover. §5.1 already asks the apps to seal UHDR, and these files are the largest UHDR the app holds.
- **Q3 A** for now. Revisit it with the presence gate, which will settle when the key is available in the background.

## 5. What follows a ruling (not started)

1. **Requirement rows first** (`CLAUDE.md` §18, §21).
   - `REQ-UHDRFP-01` rewritten for the new folder.
   - A row beside `REQ-SW03-29` for sealing at rest and the export (Q2). *What fails without it:* the person's raw EEG is
     readable by anyone holding the unlocked phone, or a computer it trusts.
2. **Q1:** the iOS host's folders, with a one-time move of anything an earlier build left in Documents; the clear and the
   erase checked against the new paths.
3. **Q2:** the seal on download, and the reads in `WaveformBackup` and `RecordingDeletion`, through the shared core
   (`CLAUDE.md` §22); an export action, with its strings in all eleven locales (`CLAUDE.md` §17); tests with `@verifies`
   tags.
4. **Records:** an entry in the decisions log through the fragment's `## LOG`. `OI-EDF-01` closes when the rulings are
   built.

## 6. What I need back

- An option for each of Q1 to Q3.
- A sentence of rationale for each, for the requirement rows.
- Anything that would reopen it. For example: an iOS folder picker that can be written to unattended, which would make
  Q1 B affordable.
- Your name, role and the date.

The sender assumes none of these answers. Nothing in the repository moves a folder or seals a recording until the answer
is recorded in `docs/status/completed-decisions.md`.
