# Question for the principal: OI-BACKUP-02, whether a backup in a folder chosen through Android's folder dialog may show when each backup ran

**Status:** ANSWERED 2026-12-11 by [the principal](../GLOSSARY.md#the-principal): A (§0). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#725](https://github.com/stevehickman/NeuroPulse/issues/725) (the privacy-review issue that groups
`OI-BACKUP-01`, `OI-BACKUP-02` and `OI-EDF-01`)

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-BACKUP-02` in `docs/status/pending-decisions.md`; `REQ-SW03-29` (f)).
Drafted 2026-12-10.

**To:** the principal, with:
- the Privacy Lead, on what a folder may show;
- Software (the App Lead), which owns the item.

**Response needed:** an option (§3), a short rationale (`CLAUDE.md` §18), anything that would reopen it, and a name,
role and date.

## 0. Ruling (the principal, 2026-12-11)

The principal agreed and accepted the recommendation (§4) on 2026-12-11, in a design session, so its reasons are the
rationale. No condition that would reopen it was given; §6's examples stand. The questions below this section are kept
as the trail.

| Q | Ruling |
|---|--------|
| The file times a folder chosen through Android's dialog shows | **A: accepted, and the backup screen says so.** On Android, when the backup's place is a folder chosen through the system's dialog, the screen says that the folder shows when each backup ran, and so roughly the days of the person's sessions, and that the files' contents stay sealed. `REQ-SW03-29` (f) keeps its exception and cites this ruling. |

**What follows** is §5, under A: the line in all eleven locales, shown only for that place, with its test; the citation
in `REQ-SW03-29` (f). None of it is done yet.

## 1. The question

A health-data backup writes its files with the epoch (1 January 1970) as their creation and modification times, so that
the backup folder does not show when a backup ran (`REQ-SW03-29` (f)). The folder stores for computers and for iOS do
this.

Android cannot. Its folders are reached through the system's folder dialog (the Storage Access Framework). The system's
storage provider sets each file's time when the file is written, and offers no call to change it.
`DocumentTreeObjectStore.kt` sets no time, because there is none it could set. `REQ-SW03-29` (f) states the exception and
names this item.

Plain form: **on Android, the backup folder shows the day and time each backup file was written. Is that acceptable if
the app says so, or should Android back up some other way?**

## 2. What is known (read in the code and documents on `main`, 2026-12-10)

### 2.1 What the times show

- **The automatic backup** runs whenever the app runs and the last one is over 20 hours old (`ScheduledBackup`). Each run
  rewrites the bundle (`np-migration-bundle.npbk`) and the recordings' index (`wf-index.npa`).
- **Each new recording** gets a file of its own at the first run after the session (`wf-<random id>.npa`,
  `REQ-SW03-29` (a)), written once and never again.
- **So one look at the folder shows**:
  - when the app last ran, from the bundle;
  - for every recording, the day it was first backed up, which is the day of its session or soon after.

  Without the times, an observer learns the count and sizes of the recordings (`OI-PRIV-09` Q2, `OI-BACKUP-01` (1)), but
  learns *when* only by watching the folder over time. With them, a single look gives the history.
- **Who the observer is.** The folder is one the person chose: a folder on the phone, a [USB-C](../GLOSSARY.md#usb-c) drive, an SD card, or a
  cloud drive's folder offered through the same dialog. The observer is the provider, anyone else with access to it, and
  anyone who finds the drive. NeurOne is never one (`SWR-MG-02`).
- **What they cannot read.** No recording, no recording's name, and nothing inside the bundle (`REQ-SW03-29` (b),
  `SWR-MG-29`).

### 2.2 Why Android has no app-controlled folder the person can carry

- **No default folder.** `AndroidFolderPlaces` sets none: "the folders the app owns are not ones the person can reach, so
  a backup kept there could not be carried to a new phone".
- **Until a folder is chosen,** the backup is a file the person saves through the system's dialog. A saved file carries
  no recordings (`REQ-SW03-29` (d)), and no backup runs unattended.
- **The automatic backup needs a folder** the app can write to without a dialog. On Android that is only a folder chosen
  through the dialog, whose grant the app keeps.

### 2.3 What is assumed, not known

- **That no provider honours a request to set a time.** The framework offers no call. A provider might still accept one
  through a provider-specific route, but none was looked for, and relying on one would hold for some folders and not
  others.
- **What time a file carries after the person moves it.** It depends on the provider, and was not checked.

### 2.4 How much is live

No unit has shipped, and no hub delivers a recording yet, so no recording file exists in any backup. The bundle's times
are written today, on any Android install that keeps its backup in a chosen folder.

## 3. Options

**A. Accept it, and say so on the backup screen (recommended).**
- On Android, when the place is a folder chosen through the dialog, the backup screen says that the folder shows when
  each backup ran, and so roughly the days of the person's sessions, and that the files' contents stay sealed.
- `REQ-SW03-29` (f) keeps its exception, citing the ruling.
- **Cost:** the times stay. The person is told before they turn the automatic backup on, and can choose a folder whose
  observer they trust, such as a drive they keep.

**B. Write the backup to a place the app controls, and have the person move it.** This is the [open item](../GLOSSARY.md#open-item)'s second option.
- **Cost:**
  - the automatic backup no longer leaves the phone. The folder the app controls is one the person cannot reach, so
    until they move the files by hand, the backup does not survive losing the phone, which is what it is for;
  - a move is a step the person must remember, and most will not take it every day;
  - a saved file carries no recordings (`REQ-SW03-29` (d)), so carrying them would need a new multi-file export;
  - the moved files may still take the time of the move from the provider (§2.3). That time is the person's choice,
    not the backup's, but it is still a time.

**C. Rewrite every file at every run, so that all show the last run (considered, not recommended).** The folder would
then show only when the app last ran, which the bundle shows anyway.
- **Cost:** every run rewrites every recording. Raw [EEG](../GLOSSARY.md#eeg) alone is about 29 MB an hour (`OI-PRIV-09` §1), so the run grows
  with the whole history. On a USB-C drive or SD card, that is wear and time for nothing else.

**[UHDR](../GLOSSARY.md#uhdr).** No option lowers a protection UHDR has (`CLAUDE.md` §5.1). A records an exposure that already exists and tells
the person about it. B trades the backup's purpose for less metadata.

## 4. Recommendation

**A.**
- **It keeps what the backup is for.** B makes the automatic backup on Android a copy kept on the same phone, so the
  recordings are lost with it.
- **What the times show is metadata, in a place the person chose.** The contents stay sealed. Telling the person lets
  them choose the place knowing what it shows.
- **C costs more than it saves:** the whole history rewritten every day.

## 5. What follows a ruling (not started)

1. **`REQ-SW03-29` (f)** cites the ruling for the Android exception. Under B, a new requirement for the app-controlled
   place and the move.
2. **Under A:** one string on the Android backup screen, shown only for a folder chosen through the dialog, in all
   eleven locales (`CLAUDE.md` §17). A test with a `@verifies` tag that the screen shows it for that place and not for
   another.
3. **Records:** an entry in the decisions log through the fragment's `## LOG`, and `OI-BACKUP-02` closed.

## 6. What I need back

- An option: A, B, or C with its cost accepted.
- A sentence of rationale for the requirement row.
- Anything that would reopen it. For example: a framework call that sets a document's time, or a measured provider that
  keeps file times in a log the person cannot clear.
- Your name, role and the date.

Nothing in the repository changes the Android backup's place or screen until the answer is recorded in
`docs/status/completed-decisions.md`.
