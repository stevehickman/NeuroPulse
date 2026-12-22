# Question for the principal: OI-PRIV-80 (2), whether deleting a person's EEG recordings also deletes them from the backup the app keeps

**Status:** ANSWERED 2026-12-11 by [the principal](../GLOSSARY.md#the-principal): B (§0). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none yet. Rule 7 of `docs/human-input/README.md` asks for one; the session that wrote this did not open
one unasked.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-80` point (2) in `docs/status/pending-decisions.md`). Drafted
2026-12-10, on your ruling of 2026-12-01 (option (a), built as `REQ-SW03-37`).

**To:** the principal, with:
- a [BIPA](../GLOSSARY.md#bipa) legal view, which the [open item](../GLOSSARY.md#open-item) names;
- the Privacy Lead, on what the published retention policy says;
- Software (the App Lead), on what is built.

**Response needed:** an option (§3), a short rationale (`CLAUDE.md` §18), anything that would reopen it, and a name,
role and date.

**The same question as `OI-BACKUP-01` (3).** `docs/human-input/oi-priv-09-backup-metadata.md` Q8 points here. One
answer serves both.

## 0. Ruling (the principal, 2026-12-11)

The principal accepted the recommendation (§4) on 2026-12-11, in a design session, so its reasons are the rationale.
No condition that would reopen it was given; §6's examples stand. The questions below this section are kept as the
trail.

| Q | Ruling |
|---|--------|
| (2) Does deleting a person's recordings reach the backups? | **B, every folder backup the app can open.** The automatic backup at once: its sealed index drops the recordings, and their files go. A folder that cannot be reached now (an unplugged drive, a revoked folder grant): at its next run, from a sealed list of the recordings deleted, which is [UHDR](../GLOSSARY.md#uhdr). A set made by hand, where the app holds no key: with its code or passphrase, or by removing all of that backup's recordings. The screens say what was deleted and what was not. |
| The BIPA legal view | **The ruling does not wait on it** (§4). It is still asked of counsel, since the law may require more than B; nothing in B would have to be taken back. |

**It also answers** Q8 of `oi-priv-09-backup-metadata.md` and `OI-BACKUP-01` (3).

**Not reached:** a provider's bin (§2.4), and the headset's copies, point (3) of `OI-PRIV-80`, which waits on a hub
delete over the `OI-SIMFW-71` channel.

**What follows** is §5, under B. None of it is built: until it is, a restore still puts a deleted recording back (§2.2).

## 1. The question

On 2026-12-01 you ruled option (a): withdrawing the [EEG](../GLOSSARY.md#eeg) release acts from then on only, and deleting the recordings
already made is a separate act the person is told about. `REQ-SW03-37` builds it. Deleting is now its own action under
EEG recordings in Settings, and it reaches only the app's UHDR folder.

One part of what deleting reaches is still open: the copies in a backup.

Plain form: **when a person deletes their EEG recordings in Settings, should the app also delete them from the backup
it keeps for them?**

**Not asked here: point (3), the headset's copies.** No command deletes a session file on the hub. Deleting them waits
on a hub delete reachable over the `OI-SIMFW-71` secure channel (`CLAUDE.md` §23), or on the profile deletion of
`NP-FW-EMMC-002` §C.8.4 being made reachable (`OI-PRIV-27`). The screens already say that those copies stay.

## 2. What is known (read in the code and documents on `main`, 2026-12-10)

### 2.1 Where a copy of a recording can be

| Copy | Who can reach it | After the person deletes, today |
|------|------------------|---------------------------------|
| The app's UHDR folder (`session_<id>.edf`) | The app | Deleted (`REQ-SW03-37` (b), `RecordingDeletion.kt`) |
| A folder backup: the automatic one, or a health-data backup made by hand into the same folder | The app, while the folder can be reached. The automatic backup keeps a key that opens the set (`OI-PRIV-65` (2)); a set made by hand opens only with the person's code or passphrase | Kept, for as long as the backup is kept (§2.2) |
| A backup saved as a file, a device-move bundle, a cloud account | Nobody: none of them carries a recording | Nothing to delete (`REQ-SW03-29` (d); a cloud place has `carriesRecordings = false`) |
| The headset | Nobody yet | Kept (point (3), not asked) |

Which folder holds the backup depends on the host: a folder on a computer; a folder chosen through the system's dialog
on Android (`DocumentTreeObjectStore`); `Documents/NeurOne Backups` on iOS.

### 2.2 What the backup does with a recording the person deleted

The code is `WaveformBackup.kt`.
- **Each recording is sealed once** into its own file, `wf-<random id>.npa`. One sealed index, `wf-index.npa`, says which
  file holds which recording (`REQ-SW03-29` (a), (b)).
- **A later backup adds to the index and never removes from it.** `backUp` lists the recordings in the app's folder and
  seals the ones the index does not hold. `removeOrphans` deletes only the files the index does not name. A recording
  deleted from the device keeps its index entry, so its file stays.
- **A set is replaced only when a backup is made under a different code or passphrase.** The new set starts empty and
  the old files are removed. The automatic backup keeps one key (`OI-PRIV-65` (2)), so while it stays on, a deleted
  recording stays in the backup for as long as the backup is kept.
- **A restore brings a deleted recording back.** `putBack` restores every recording the index names that the app does
  not hold. After a deletion, a restore of the same backup, on this phone or on a new one, puts the deleted recordings
  back on the device.
- **The screens do not say so.** The confirmation says the deletion "cannot be undone" and that "copies on your headset
  and in your backups are not deleted" (`EEG_RECORDINGS_DELETE_CONFIRM`). It does not say that a restore returns them.
  The backup screen's count ("Recordings in the backup: {0}", `MIGRATION_BACKUP_WAVEFORMS_DONE`) includes deleted ones.

### 2.3 What the written policy says

- `NP-PRIV-NOTICE-001` §10, the retention and destruction policy, says the EEG data "is stored only on your device". It
  is kept until the person deletes their data in the app, makes a factory reset or asks for account deletion. Backups
  are not mentioned.
- The same section's withdrawal bullet says recordings stay "in any backup you made".
- The release says "your recordings stay on your device until you delete them"
  (`AGE_RETENTION_YOUR_RECORDINGS_STAY_ON_YOUR_DEVIC`).
- All three wait on the legal review in `docs/human-input/oi-priv-27-bipa-release-wording.md`.

### 2.4 What is assumed, not known

- **Whether BIPA's retention and destruction duty (740 [ILCS](../GLOSSARY.md#ilcs) 14/15(a)) reaches copies the person keeps in a place of
  their own choosing**, which NeurOne never holds. That is the legal view the open item asks for. Nothing here assumes
  its answer.
- **Whether a folder's provider keeps what the app deletes** (a recycle bin, a cloud drive's version history). The app
  can delete a file, but it cannot empty a provider's bin. This was not checked for any provider.

### 2.5 How much is live

No unit has shipped, and no hub delivers a recording yet: the hub has no Download path (`NP-FW-HUB-001` §2, the
`EDF_REQUEST` row). So no person's backup holds a recording today, and every option can still be taken before anyone
relies on one.

## 3. Options

**A. No: deleting reaches the device only (as built).**
- The screens keep saying that the backups are not touched, and add that a restore puts the recordings back.
- The published policy says that a backup keeps the recordings until the person deletes the backup.
- **Cost:** the app gives the person no way to remove a recording from the backup it keeps for them. They can delete the
  backup's files themselves. The files are named by random ids, so a person cannot pick out one recording: they can only
  remove them all.

**B. Yes, from every folder backup the app can open (recommended).**
- **The automatic backup at once.** When the person deletes, the app removes those recordings' entries from the sealed
  index and deletes their files. `removeOrphans` already deletes a file the index does not name.
- **A folder that cannot be reached now** (a drive that is unplugged, a revoked folder grant): the app keeps a sealed list
  of the recordings deleted and finishes at the next backup run. The screen says when it is done.
- **A set made by hand, where the app holds no key:** the app asks for its code or passphrase. Or it offers to remove all
  of that backup's recordings, which needs no key, because the app can delete the files without being able to tell which
  is which.
- **Cost:**
  - the pending list is UHDR, since it names sessions, and is sealed with the rest of the person's state;
  - the index loses entries. `REQ-SW03-29` (a) says only what a backup writes, so it allows that;
  - the backup no longer protects a recording against the person's own deletion, only against losing the phone;
  - a provider's bin may still hold the files (§2.4).

**C. Ask each time.**
- The deletion screen offers two choices: this device only, or this device and the backup.
- **Cost:** one more choice on a screen that cannot be undone, and the person has to understand the difference. Otherwise
  as B.

**D. The backup mirrors the device (not recommended).**
- Every backup run removes whatever the device no longer holds, for any reason.
- **Cost:** a phone whose folder is empty after a clear, a reinstall, or before a restore would empty the backup at its
  next run. That is the loss the backup exists to prevent.

**Not offered:** deleting the backup's copies without saying so. Under every option the person is told what was deleted
and what was not.

**UHDR.** No option lowers a protection UHDR has (`CLAUDE.md` §5.1). B and C delete more of a person's data, on that
person's instruction. A deletion is not a weakening.

## 4. Recommendation

**B.**
- **It keeps the release's promise.** The release says a recording stays "until you delete them". A person who deletes
  their recordings expects them to be gone. A copy that a later restore puts back without a word undoes the deletion,
  and makes "cannot be undone" untrue.
- **It reaches only what the app can reach.** It does not claim to touch a provider's bin, and it says plainly what it
  could not delete.
- **It does not wait on the legal view.** The legal view may require more than B does, but nothing in B would need to
  be taken back. If the view is that BIPA does not reach copies the person keeps, B still matches what the person was
  told.

Choose C instead if a person should be able to delete from the phone and keep the backup's copy as an archive.

## 5. What follows a ruling (not started)

1. **Requirement rows first** (`CLAUDE.md` §18, §21).
   - `REQ-SW03-37` (b) rewritten to the option chosen, and its "Not covered" narrowed to the headset's copies.
   - Under B or C, `REQ-SW03-29` (a) also says that a deletion removes the recording from the set.
   - *What fails without it:* the person believes that deleted recordings are gone, and a restore returns them.
2. **Code.**
   - `WaveformBackup` gains a removal: drop the entries, rewrite the index, remove the orphans.
   - A sealed pending list for a folder that cannot be reached.
   - `RecordingDeletion` calls the removal.
   - Tests with `@verifies` tags.
3. **Strings.** The deletion confirmation, its result and the summary, in all eleven locales (`CLAUDE.md` §17), marked
   `legal_review_required` as the current ones are. Under A, a sentence saying that a restore puts the recordings back.
4. **Policy.** `NP-PRIV-NOTICE-001` §10 and the release say what deleting reaches. The page at
   neurone.life/biometric-policy follows them when it is published.
5. **Records.** An entry in the decisions log through the fragment's `## LOG`. `OI-PRIV-80` then waits only on point (3),
   and `OI-BACKUP-01` (3) closes with it.

## 6. What I need back

- An option: A, B or C, or D with its cost accepted.
- A sentence of rationale for the requirement row.
- The BIPA legal view, or a statement that the ruling does not wait on it.
- Anything that would reopen it. For example: a provider found to keep deleted files for good, or a hub delete becoming
  reachable, so that deleting could reach the headset in the same step.
- Your name, role and the date.

Nothing in the repository changes what deleting reaches until the answer is recorded in
`docs/status/completed-decisions.md`.
