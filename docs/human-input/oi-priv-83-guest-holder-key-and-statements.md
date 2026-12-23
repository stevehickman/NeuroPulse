# Question for the principal: OI-PRIV-83 (2) to (4), the `guest` holder, its key, and what profiles' records are said to prove

**Status:** PARTLY ANSWERED 2026-12-08 (the user; §8): Q1 to Q5, each option A, as recommended. Still open (§8): Clinical's and Regulatory's reading of Q5's wording before it enters `locales/`, and the cryptography reviewer's check of the guest key's construction under `OI-EMMC2-02`. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1113](https://github.com/stevehickman/NeuroPulse/issues/1113), which raised `OI-PRIV-83`. Its part (1)
is [#1184](https://github.com/stevehickman/NeuroPulse/issues/1184) and `oi-priv-83-per-person-safety-controls.md`.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-83` "Still to decide" (2), (3) and (4) in
`docs/status/pending-decisions.md`). Drafted 2026-12-08, on the answers of 2026-12-04 to part (1) (PR #1221).

**To:** [the principal](../GLOSSARY.md#the-principal), with:
- Firmware and the cryptography reviewer (`OI-EMMC2-02`) on Q1 and Q3;
- the Privacy Lead on Q2 and Q4;
- Clinical and Regulatory on Q5, whose wording would go into consent and clinician text;
- Software (the App Lead) on Q2 and Q5, which are screens.

The risk owner's two items in part (1) are not asked here.

**Response needed:** an option for each of Q1 to Q5 (§3), a short rationale (`CLAUDE.md` §18), anything that would
reopen it, and a name, role and date for each answer. Q1 is called an engineering choice in the [open item](../GLOSSARY.md#open-item). It is put to
you because the recommended key opens with no one present, and §5.1's "protection only goes up" makes any such key
the principal's to accept.

## 1. The question

Your ruling of 2026-11-29 (`OI-PRIV-83` (a) to (f)) puts every guest session, and every session run with no app, in a
log under the user `guest`. That log is [UHDR](../GLOSSARY.md#uhdr) (User Health Data Record), but it belongs to no one until a user claims it.
Three parts of the item are still open:

- **(3)** Which key seals a guest log until it is claimed. The hub must write it with no one present, and the claimant
  must be able to read it.
- **(2)** The per-person keys (`NP-FW-EMMC-002` §C.8) and the factory reset's list of users (`OI-PRIV-27`) both assume
  that every UHDR file has a known owner. `guest` is a new holder for both.
- **(4)** Whether what a clinician and a research participant are told should say that a profile's records can include
  other people's sessions and can miss some of the profile's own.

Plain form: **where does a session that belongs to nobody live, who can open it, what happens to it at a reset, and do
we tell people that "your records" is only as good as who signed in?**

- **Q1.** Which key seals a guest log until it is claimed? (part 3)
- **Q2.** Who may see the list of guest logs (start time, run time, protocol name)? (part 3, and ruling (b))
- **Q3.** Is `guest` a profile in the §C.8 key store, or a separate holder? (part 2)
- **Q4.** What happens to unclaimed guest logs at a factory reset and in the [warranty owner](../GLOSSARY.md#warranty-owner)'s backup? (part 2)
- **Q5.** Should the clinician grant, the research consent screens and the clinician's own view of the data say
  that a profile's records can include other wearers' sessions and miss some of the profile's own? (part 4)

## 2. What is known (checked on `main` and on PR #1221's branch, 2026-12-08)

### 2.1 What a guest log holds now

After the answer of 2026-12-04 to Q5 of part (1) (option B), a guest log keeps **no raw [EEG](../GLOSSARY.md#eeg)**. It keeps four things:
the start time, the protocol name, the duration and the stimulation actually delivered (`NP-FW-EMMC-002` §C.8.3).

The first three are already shown to everyone who uses the helmet (ruling (b)). **What a claim adds is only the
stimulation delivered.** That is the dose each channel actually gave, and whether the session stopped early. This
shrinks what the sealing key protects: the content is small and holds no recording of the body.

The stimulation delivered is still UHDR. It says what was done to a person's body. It does not say whose body.

### 2.2 How a profile's files are sealed today (built, no caller)

- **The profile key.** Each person has a profile key `PK`. It opens only with that person's credential (wrap 1, bound
  to this helmet's fused key) or with their recovery code (wrap 2, which travels in an export) (§C.8.2, §C.8.6).
- **Each file is sealed on its own.** Its key is derived from `PK`, the profile id and the file's own random id. The
  format is AES-256-GCM chunks with a final flag (`np_uhdr_seal.c`, §C.8.7, `REQ-EMMC2-07`).
- **The helmet store key** is to be bound to the fused key and opened with no one present. It protects only the
  partition's outer layer (names, sizes, the profile list) against an [eMMC](../GLOSSARY.md#emmc) image, and it opens no one's files.
  **Not built** (§C.8.2 last row, §C.8.8).
- **Nothing on the helmet opens a profile yet.** There is no unlock command. A session with no profile open writes no
  UHDR at all (`np_log_backend.h`), so **today no guest log exists, and it fails closed.**

### 2.3 How the factory reset and the backup count holders (built, no caller)

- **The reset list.** `np_uhdr_export_list()` returns every profile, live or dormant, by slot, opaque id and size
  bucket (`REQ-EMMC2-10` (a)). The factory reset shows this list first (`NP-FW-EMMC-002` §B.2). The warranty owner
  selects which profiles to export, and every deselected profile is erased.
- **The signed reset blob** carries one entry per profile, each marked exported (with the export's [SHA-256](../GLOSSARY.md#sha-256)) or
  destroy. A blob whose profile list is no longer the helmet's is refused (`NP-FW-HUB-001` §4.7.4 step 9,
  `PROFILE_SET`).
- **A factory reset erases the whole UHDR, [SHDR](../GLOSSARY.md#shdr) and Config partitions**, and SANITIZE purges the eMMC (§B.3).
- **The warranty owner's backup** exports every profile, sealed, with no one present (§C.8.4). The owner can read none
  of it.

None of these names a holder without a profile id. A guest log, as specified, would be on no list, so a reset would
erase it without its being shown.

### 2.4 What people are told about their records today

- **The clinician grant** (`CLINICIAN_GRANT_*`) tells the user what a clinician can and cannot see, by use case. One
  example is `CLINICIAN_USECASE_ADHERENCE_MONITORING_DESC`: "Your clinician can see when you completed sessions and
  which protocols you used." Nothing says the sessions are those recorded while the profile was signed in, rather than
  those the person wore.
- **The research consent screens** S1 and S2 (`CONSENT_S1_*`, `CONSENT_S2_*`) say what is shared, not how it was
  attributed.
- **No clinician-facing view exists** in the apps to carry such a statement. The [T2](../GLOSSARY.md#t2) clinician portal is not built.
- **The two things signing in cannot show** (ruling (a) to (c), `OI-PRIV-29`):
  - Signing in shows who opened the profile, not who wore the helmet.
  - Every app-less session goes to `guest`. So does every session the owner of a profile runs from the run control
    (`CLAUDE.md` §4.6, `OI-FWHUB-42`). Those sessions are in nobody's records until claimed, and a claim may be wrong.

### 2.5 The rules that bind the answer

- **`CLAUDE.md` §5.1, presence.** On every platform the app holds UHDR on, reading it requires the person's presence.
- **`CLAUDE.md` §5.1, "protection only goes up".** A change that would lower any protection UHDR has is the principal's
  decision. Writing a guest log at all adds UHDR where none is written today. It lowers nothing that exists, but the key
  it is written under decides how strong the new store is from the start.
- **Ruling (c).** Any user may claim any guest log and receives its content. A wrong claim is accepted.
- **Ruling (e).** An unclaimed guest log reaches no clinician grant and no research extract.
- **`CLAUDE.md` §6.0.** The warranty owner holds SHDR (System Health Data Record) only and is not assumed to be a
  user.

## 3. Options

### Q1. Which key seals a guest log until it is claimed? (part 3)

- **A. A helmet-held guest key (recommended).**
  - **What it is.** The [TRNG](../GLOSSARY.md#trng) generates a 32-byte guest key `GK` at first provisioning. It is wrapped under the fused
    key alone, with no credential, so the hub opens it with no one present. It is regenerated after every factory
    reset, because Config is erased.
  - **How a log is sealed.** Each guest log is sealed in the §C.8.7 format exactly as a profile's file is, with `GK`
    in the place of `PK` and a fixed guest id in the place of the profile id. The built sealing library is reused
    unchanged.
  - **How a claim works.** A claim needs the claimant's profile open. The hub opens the log under `GK`, re-seals it as
    a new file under the claimant's `PK`, and only then deletes the guest file.
  - **What it protects against:** an eMMC image read off the board, as wrap 1 does.
  - **What it does not protect against:** anyone who can command the hub to read it. Under ruling (c) that is any
    user, by claiming, so this matches what the ruling already gives.
- **B. Seal each log to every profile on the helmet.**
  - **What it is.** Each profile would get a key pair whose private half is sealed under its `PK`. The hub encrypts
    each guest log's key to every profile's public key.
  - **What it adds over A:** a helmet stolen together with a way to run its firmware still does not yield guest logs
    without a profile credential.
  - **Costs.** It needs a new asymmetric primitive on the hub ([X25519](../GLOSSARY.md#x25519) with an [AEAD](../GLOSSARY.md#aead), a construction for `OI-EMMC2-02`)
    and one wrapped key per profile per log.
  - **It narrows ruling (c).** A user whose profile is created on the helmet after the session, or is imported later,
    cannot claim it.
  - **It is the same family as §C.8.8's limit 1**, the per-profile public key that would hide file sizes in an export.
    Choosing B would build that primitive for both.
- **C. No per-log seal.** The guest log is written in the clear inside the partition, protected only by the helmet
  store key. **Not recommended:** the helmet store key is not built, so until it is, the log would be plaintext on the
  eMMC. That is weaker than every other UHDR file.

**Why A.** Ruling (c) already gives a log's content to whoever claims it, so a key that only users can reach (B) adds
protection only against an attacker who controls the hub firmware and has no credential. Against that attacker the
content is the dose of a session nobody is named in (§2.1). A uses only primitives that are built and keeps (c) whole.
The key opens with no one present, but so must anything that lets the hub write with no one present. It is no weaker
than the helmet store key the design already accepts, and it opens only guest logs.

**Not settled by any option:** the open sealing-format problem of §C.8.8 (a). The final-chunk-only format cannot make a
partial chunk durable at a flush, but `REQ-FWHUB-40` needs the start record durable before the first command. That
applies to a guest log exactly as to a profile's file. The guest log is not built before that is solved.

### Q2. Who may see the list of guest logs? (part 3, and ruling (b))

Ruling (b) says the start time, protocol name and run time are shown "to everyone who uses the helmet". The helmet
cannot tell a user from any app that connects, so the ruling needs a test.

- **A. Only an app that has a profile open on this helmet (recommended).** The hub serves the list only after a
  profile's credential has opened that profile in the current connection. That is the same [presence gate](../GLOSSARY.md#presence-gate) that opens
  the person's own records (§5.1). An app with no profile open, and a warranty owner who is not a user of this helmet,
  sees nothing. **Effect:** a person learns that someone ran a protocol at a time only after showing they are a user
  of this helmet.
- **B. Any app paired with the helmet**, the warranty owner's included. **Effect:** an owner who is not a user, such as
  a clinic administrator, sees when the helmet was used and with which protocol. That is a record of someone's use
  read by a party §6.0 gives only SHDR.
- **C. Only the users who were signed in on the helmet within the retention window.** Narrower than A, but the helmet
  cannot keep a reliable "within" without a clock that survives power-off (`CLAUDE.md` §4.5). **Not recommended.**

**Why A.** It keeps the list behind the same gate as every other read of UHDR, and does not show the owner a use
record. **Two further points:**
- The warranty owner's setting of the retention period (ruling (d), `UC-226`) needs only the period, not the list, so
  A does not stop the owner setting it.
- **A is only as good as `OI-PRIV-59`.** Today the app holds one session history per install, not per profile. Until
  that is decided, every profile in an install would see the same list anyway.

### Q3. Is `guest` a profile in the §C.8 key store? (part 2)

- **A. A separate holder, not a profile (recommended).** `guest` takes none of the 24 profile slots
  (`NP_UHDR_PROFILE_MAX`) and has none of a profile's parts:
  - no credential, so no wrap 1;
  - no recovery code and no wrap 2;
  - no failed-attempt count;
  - no current-device key id;
  - no entry in `np_uhdr_export_list()`;
  - no export, and no receipt.

  Its files live in their own directory beside `/uhdr/p/<slot>/`, under its own key (Q1). The [safety MCU](../GLOSSARY.md#safety-mcu) holds no tag
  for it: a guest session is "no user" (part (1) Q1 A).
- **B. A reserved profile slot** whose record carries a fused-key wrap and nothing else. **Effect:** the built list,
  export and reset code would treat it as a profile. Each of them would then need a special case to refuse it, because
  it can have no recovery code and must never be exported (ruling (e)). It also takes one of the 24 slots that UC-204
  sizes for a clinic day.

**Why A.** Every property a profile has is one `guest` must not have. Making it a profile would mean refusing them one
by one, in code that is already built and tested.

### Q4. What happens to unclaimed guest logs at a factory reset and in the owner's backup? (part 2)

- **A. Shown, always erased, never exported (recommended).**
  - **The reset list** shows one `guest` row, after the profiles: the number of unclaimed guest logs and nothing else.
    No times and no protocols, because the warranty owner may not be a user (Q2).
  - **The row cannot be selected for export.** The owner's confirmation names it with the deselected users ("N
    unclaimed guest sessions will be erased").
  - **The signed reset blob carries the guest count it was built from.** A blob whose count no longer matches is
    refused as `PROFILE_SET` is today. A guest session run between the list and the reset therefore cannot be erased
    unseen.
  - **The owner's backup (§C.8.4) leaves guest logs out**, as ruling (e) sends them to no one.
  - **A user who wants one kept claims it before the reset.** Erasing UHDR is allowed by §5.1.
- **B. Exportable as a holder.** The owner could export the guest logs with the profiles. But `GK` is bound to this
  helmet's fused key and regenerated at reset (Q1 A), so an exported guest log could never be claimed on another
  helmet unless a key travelled with it. That is a key the owner's backup would carry, opening UHDR with no one
  present. **Not recommended.**
- **C. The reset waits.** The reset is refused while any unclaimed guest log exists, until each expires. That blocks the
  owner for up to a year (ruling (d)). **Not recommended.**

**Why A.** It keeps §B.2's rule that every attempt first shows everything that will be erased. It gives the owner
nothing of the logs' content, and it adds no key that travels.

### Q5. Should what people are told say that a profile's records may not match who wore the helmet? (part 4)

- **A. Yes, in three places (recommended):**
  1. **The clinician grant**, in "What this grant means".
  2. **The research consent screens**, on S2 ("what you share").
  3. **The clinician's own view of shared data, when one is built.**

  The draft sentence, for the person, is in §4. It is not added to `locales/` until it is ruled: it is consent and
  clinician text, which Clinical and Regulatory review.
- **B. The person only** (the grant and consent screens), not the clinician. **Effect:** the clinician reads
  "sessions completed" as adherence without the caveat. Today that is the use case most exposed to it.
- **C. Neither, and say it in the [Instructions for Use](../GLOSSARY.md#ifu) only** (`NP-IFU-001`). **Effect:** no change to any screen, but
  the person granting access, and the clinician, are never told at the point of decision.

**Why A.**
- **The adherence use case reads "when you completed sessions."** A shared helmet makes that "when your profile
  recorded sessions." The rulings accept that it can differ both ways:
  - another wearer's session can be recorded under the profile;
  - the profile owner's own app-less sessions are not recorded under it.
- **The clinician makes treatment decisions on it.** `UC-227` assumes clinicians never use guest mode, but nothing
  stops a household member wearing the helmet under the patient's open profile.
- **Researchers receive anonymised extracts** (§5.3), in which misattributed sessions are noise. Whether to tell them,
  in the study materials rather than on a screen, is noted in §6, not asked here.

## 4. Recommendation

**Q1 A, Q2 A, Q3 A, Q4 A, Q5 A.** If you agree, the next change records them in `NP-FW-EMMC-002`:
- §C.8.3: the guest key and the claim;
- §C.8.5: the guest holder;
- §B.2: the guest row in the reset;
- §C.8.4: the backup.

It records Q4's count in `NP-FW-HUB-001` §4.7, and adds Q5's sentence to all eleven locales after Clinical and
Regulatory have read it. Nothing is built by recording them.

**Draft sentence for Q5 (for the person, plain language, before translation):**

> Your records hold the sessions that ran while your profile was signed in. If someone else used the helmet while you
> were signed in, their sessions are in your records. Sessions run without the app, or as a guest, are in your records
> only if you add them.

The clinician's version would say the same of the patient's records, and would name the guest log.

## 5. What is assumed and not checked

- **That "stimulation actually delivered" holds no recording of the body.** Part (1) Q5 B says so in words. No log
  format for a guest session exists yet to check it against.
- **That the fused-key binding of wrap 1 can be reused for `GK`.** That is a construction for `OI-EMMC2-02`, as it is
  for the helmet store key.
- **That a guest log is small.** With no EEG, each log should be a few kilobytes, an estimate with no log format
  behind it. No size is specified, so no cap on unclaimed logs is proposed.

## 6. Found while writing this, recorded here and not raised as items

- **A "no user" cardiac cutoff in the reset list.** Under part (1) Q1 A, a cardiac cutoff in an unnamed session is held
  by the safety MCU under "no user". The reset list already shows a user whose only record is a cutoff record, marked
  (`NP-FW-EMMC-002` §B.2, confirmed 2026-11-24, `OI-PRIV-25`). A cutoff held under "no user" has no profile to list it
  under. If Q4 A is chosen, the `guest` row is the natural place to mark it. That belongs with the risk owner's
  re-scoring of 25-c (part (1)).
- **Researchers and misattributed sessions.** Q5 asks about the person and the clinician. A study's own materials may
  need to say that session counts per participant can include other wearers. That is the [IRB](../GLOSSARY.md#irb)'s and the study's, not a
  screen's.
- **`OI-PRIV-59` decides how much Q2 A protects.** While one install holds one history for every profile on it, the
  guest list would be visible to every profile in that install, whichever is signed in.

## 7. What to send back

For each of Q1 to Q5: the option (or your own), a short rationale, what would reopen it, and your name, role and date.
For Q5, if A or B: whether the §4 sentence goes to Clinical and Regulatory as drafted.

## 8. Answers (the user, 2026-12-08)

The user accepted every recommendation of §4 on 2026-12-08: **Q1 A, Q2 A, Q3 A, Q4 A, Q5 A.** No rationale beyond §3's
was given, and nothing was named that would reopen an answer.

| Question | Answer | Recorded in |
|---|---|---|
| Q1, the key that seals a guest log (part 3) | A: a helmet-held guest key `GK`, wrapped under the fused key alone and regenerated at every factory reset; each log sealed in the §C.8.7 format; a claim re-seals it under the claimant's profile key | `NP-FW-EMMC-002` §C.8.3, §C.8.5, §C.8.8 |
| Q2, who sees the guest list | A: only an app that has opened a profile on the helmet in the current connection | `NP-FW-EMMC-002` §C.8.3 |
| Q3, whether `guest` is a profile (part 2) | A: a separate holder, outside the profile slots, with no credential, recovery code, export or receipt | `NP-FW-EMMC-002` §C.8.3 |
| Q4, unclaimed guest logs at a reset and in the backup (part 2) | A: one counted row at a reset, always erased, never exported, left out of the owner's backup; the signed reset blob carries the count | `NP-FW-EMMC-002` §B.2, §C.8.4; `NP-FW-HUB-001` §4.7.5 |
| Q5, what people are told (part 4) | A: on the clinician grant, the research consent screen S2 and the clinician's view once it exists | `OI-PRIV-83`; the wording is not yet in `locales/` |

**Still open.**
- **Q5's wording.** The §4 sentence goes to Clinical and Regulatory as drafted. It enters all eleven locales
  (`CLAUDE.md` §17) once they have read it, with the clinician's version.
- **Q1's construction.** The fused-key wrap of `GK` is the cryptography reviewer's, under `OI-EMMC2-02`, as the helmet
  store key's is.

Nothing is built by these answers. The guest log itself waits on the sealing-format problem of §C.8.8 (a).
