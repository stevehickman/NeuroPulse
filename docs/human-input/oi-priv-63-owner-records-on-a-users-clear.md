# Question for the principal: OI-PRIV-63 (3), does a user's move off a phone keep or forget the warranty owner's records?

**Status:** ANSWERED 2026-11-30 by [the principal](../GLOSSARY.md#the-principal) (§8). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1143](https://github.com/stevehickman/NeuroPulse/issues/1143)

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-63` part (3) in `docs/status/pending-decisions.md`; `NP-PRIV-ANALYSIS-007` Finding L17)

**To:** the principal

**Response needed:** an option for Q1 and for Q2; a short rationale (`CLAUDE.md` §18); anything that would reopen it; your name, role and the date.

## 1. The question

When a person moves to a new phone, the old phone clears itself once the new one confirms the restore (`SWR-MG-08`,
`SWR-MG-09`). That clear removes every stored key, so it also removes the **[warranty owner](../GLOSSARY.md#warranty-owner)'s** records for every
helmet that phone has met: the owner's fleet consent, the characterisation enrolment, the offered protocol families,
the stealth lock, and the [SHDR](../GLOSSARY.md#shdr) (System Health Data Record) records waiting to upload.

On a home install the owner is usually the person moving, and their records ought to go. On a clinic's install they
belong to the clinic.

Plain form: **on a user's move off a phone, are the warranty owner's records kept or forgotten, and who says which?**

Nothing changes until you answer. No helmet stages an SHDR record yet (`OI-BLE-01`) and no unit has shipped.

## 2. What is known

All of this was read in the code on 2026-11-30.

### 2.1 What the clear does

| Where | What it shows |
|-------|---------------|
| `common/npps-core/src/migration.rs:444` to `:451` | The clear's six steps in order: `destroyEncryptionKey`, `overwriteAndDeleteFiles`, `forgetPairingRecord`, `forgetLastPairedHelmetId`, `clearAppHeldState`, `writeClearedMarker`. The key goes first. |
| `common/npps-core/src/migration_flow.rs:607` to `:611`; `migration.rs:62` | `clearAppHeldState` removes `all_keys()`: every key of `carried`, `consent`, `perInstall` and `unsorted`. |
| `common/npps/migration-keys.json:22`, `:25` | `np.shdr.device-token` and `np.warranty-owner.records` are `perInstall`, so they are in `all_keys()`. |
| `common/core/src/commonMain/kotlin/life/neurone/core/analytics/WarrantyOwnerStore.kt:65`, `:222` | The owner's records are one value of their own, with their own salt, *"per install, sealed at rest, and in no user bundle"*. They are sealed under the install's one data key, the key `destroyEncryptionKey` destroys. |
| `common/core/src/jvmMain/kotlin/life/neurone/core/analytics/FileShdrStaging.kt:6` | Staged SHDR records are files in the app's own folder, one per helmet, which `overwriteAndDeleteFiles` wipes. |

**So removing the key from the list would not keep anything.** With the data key destroyed, what remained would be
ciphertext that reads as absent, and the staged files would still be wiped. Keeping the records needs the owner's data
to have a key of its own: `OI-PRIV-20` (1) (the owner's bundle) and (4) (where the owner's value is sealed).

### 2.2 The rules that bear on it

| Rule | What it says | Which way it points |
|------|--------------|---------------------|
| `CLAUDE.md` §6.0; `REQ-SHDR-10` (`docs/reference/data-architecture-detail.md:137`) | The owner's data has its own store and never travels with a user's. Backup, restore and transfer of the owner's data are independent of any user's. | Keep: a user's move should not decide what happens to the owner's data. |
| The principal, 2026-11-20 (`docs/human-input/oi-priv-04-warranty-consent-per-helmet.md`, answer to Q4) | *"In a clinic this is obvious, because there are several users per helmet and the warranty owner might never use it. At home the warranty owner is likely also a user, so both may be backed up, restored and transferred in parallel."* | Both: independent in a clinic, in parallel at home. |
| `SWR-MG-09` (`docs/np_sw_001.md:476`) | The old phone forgets everything, *"so nothing links the phone to the user or the helmet"*. | Forget: owner records are a link to the helmets, and a phone that is handed on keeps them. |
| `SWR-MG-17` (`np_sw_001.md:484`) | The erase forgets everything the app keeps. | Unaffected: an erase forgets the owner's records under every option. |
| `WarrantyOwnerScreen.kt:56` (`app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/`) | The app cannot tell the owner from anyone else holding the phone. | Any choice made at the clear is made by whoever holds the phone. |

### 2.3 When a whole-install clear actually happens

- The clear runs only after a **whole-install** move: the old phone's bundle has been restored on a new phone and
  confirmed (`SWR-MG-08`, `np_sw_001.md:475`). It is the phone being given up, not a person leaving a shared phone.
- **If `OI-PRIV-59` goes to option A** (each person on an install has their own state), a patient leaving a clinic's
  install moves **their own profile** and the install is not cleared. The clinic's owner records are then never at risk
  from a patient's move. The whole-install clear is left for the case where the device itself is being given up.
- **If `OI-PRIV-59` goes to option B** (one wearer per install), a patient has their own phone, and the clinic's owner
  records are not on it.
- So under either answer to `OI-PRIV-59`, the case this item fears, a clinic losing its records to a patient's move, is
  mostly removed by the move being per person. What is left is the owner's own phone being replaced: a clinic's tablet,
  or a home owner's phone.

### 2.4 How much is live

No helmet delivers a token or an SHDR record yet (`OI-BLE-01`), so no staged record exists. No migration route is
built end to end (`SWR-MG-01` status). The owner's bundle (`OI-PRIV-20` (1)) is not designed. Every option can be
taken before anyone's records have been lost.

## 3. Who is affected

| Case | Q1 A (forgotten, with notice) | Q1 B (kept) | Q1 C (asked at the clear) |
|------|-------------------------------|-------------|---------------------------|
| Home: the owner is the person moving | Their owner records leave the old phone with everything else; they move them by the owner's own transfer, which the clear screen offers first once it exists. | The old phone keeps them, sealed under an owner key, after the person has left it: a phone handed on still holds a link to their helmets until erased. | They choose. |
| Clinic replaces its tablet | Moves its records by the owner's transfer first; until that is built, the records are lost and the owner is asked again on the new tablet. | Kept on the old tablet until the clinic erases it; still needs the owner's transfer to reach the new one. | The clinic chooses. |
| Patient leaves a clinic install (with `OI-PRIV-59` A) | Not a whole-install clear: nothing of the owner's is touched. | The same. | The same. |
| Phone sold or given away | Nothing linking it to the helmets remains (`SWR-MG-09`). | Owner records remain until an erase. | Depends on the answer given. |

## 4. Questions

**Q1. On a user's whole-install clear, what happens to the warranty owner's records on that phone?**

- **A. Forgotten, with notice (recommended).** The clear stays the "phone is given up" step it is. Before the person
  confirms, the clear screen says the phone holds the warranty owner's records for N helmets and that they go too. Once
  the owner's own transfer exists (`OI-PRIV-20` (1)), the screen offers it first.
  - *Rules:* `SWR-MG-09` holds as written. The independence of `REQ-SHDR-10` is kept in the sense that matters: the
    owner's data is never carried in the user's bundle, and the owner moves it by its own route.
  - *Cost:* one notice in eleven locales, and later a link to the owner's transfer. Until that transfer is built, an
    owner who replaces their own phone is asked again on the new one: consent, enrolment, offered set and stealth lock.
    The enrolment does not come back by itself (`REQ-SHDR-09`).
- **B. Kept.** A user's clear forgets only the user's data. The owner's records stay until the owner moves or erases
  them.
  - *Rules:* follows `REQ-SHDR-10`'s independence to the letter. `SWR-MG-09` changes: the old phone keeps a link to the
    helmets.
  - *Cost:* needs an owner key that survives `destroyEncryptionKey` (`OI-PRIV-20` (4)), and staging outside the folder
    the clear wipes. A phone handed on with the app still installed holds those records, sealed under a key the device
    keeps. That is a key the next holder of the device may be able to use. Not buildable until `OI-PRIV-20` (4).
- **C. Asked at the clear.** The screen lists the helmets and asks: keep them (this phone stays with the owner) or
  forget them (the phone is leaving).
  - *Cost:* B's cost for the keep answer, plus a question whose answer comes from whoever holds the phone
    (`WarrantyOwnerScreen.kt:56`). A patient on a clinic tablet could forget the clinic's records. That case is mostly
    removed if `OI-PRIV-59` is A (§2.3).

**Q2. Until the owner's own key and transfer exist (`OI-PRIV-20` (1), (4)), what does the clear do with owner records?**

This matters only for B or C, because A needs neither.

- **A. Forget them with the notice (recommended).** As Q1 A until the pieces exist.
- **B. Refuse the clear while the phone holds owner records.** The person must first remove them on the owner page.
  *Cost:* a migration cannot finish on any phone that ever met a helmet, which is nearly every phone, and the old phone
  keeps the user's health data longer (`SWR-MG-08`'s failure case).

## 5. Recommendation

**Q1 A, Q2 A.**

A whole-install clear is the phone being given up. `SWR-MG-09`'s reason, that a phone handed on keeps no link to its
helmets, holds for the owner's helmets as much as for the person's. The owner's independence is met by never carrying
the owner's data in a user's bundle and giving it its own transfer (`OI-PRIV-20` (1)), not by leaving it behind on a
phone that is leaving. If `OI-PRIV-59` is answered A, the clinic case moves to a per-profile move that never clears
the install, which is where the principal's clinic example points.

## 6. What follows a ruling (not started)

**If Q1 A:**
1. `SWR-MG-09` gains a sentence: the clear forgets the warranty owner's records too, and says so first (`CLAUDE.md`
   §18: what fails without the notice is an owner who loses their records unaware; trace `REQ-SHDR-10`, §6.0).
2. The clear screen's notice, eleven locales (`CLAUDE.md` §17); a test that a clear removes `np.warranty-owner.records`
   and the staged files, and that the notice is shown when owner records exist.
3. `OI-PRIV-20` (1) gains the requirement that the owner's transfer is offered from the clear screen.
4. `OI-PRIV-63` closes when that is built.

**If Q1 B or C:**
1. `OI-PRIV-20` (4) designed first: an owner key outside the user's data key, and staging outside the wiped folder.
2. `SWR-MG-09` and `SWR-MG-06` amended; `clearAppHeldState` leaves the owner's keys; under C, the question and its
   default.
3. Tests that a clear leaves the owner's records readable and the erase does not.

Either way: an entry in `docs/status/completed-decisions.md`.

## 7. What I need back

- An option for Q1 and Q2.
- A sentence of rationale for each, for the requirement row.
- Anything that would reopen it (for example, the `OI-PRIV-59` answer, or an owner key designed under `OI-PRIV-20` (4)).
- Your name, role and the date.

## 8. The answer (the principal, 2026-11-30)

The principal answered with neither recommendation: **Q1 B, kept**, and a wider rule than the question asked.

> Why would warranty owner information / SHDR be tied to any user data? It shouldn't be. So when a user moves off of a phone, it
> should have no effect on any warranty owner information. A warranty owner moving to a new device should transfer all warranty
> owner information to the new device. A user moving to a new device should transfer only that user's information to the new device.

And, in the same session:

> There will be cases where a warranty owner is also a user. We should provide for those cases by allowing a warranty owner to also
> indicate they are a user so that both the warranty owner information and the user information they select are moved to the new
> device at the same time. In families, it is likely (but not required) that multiple users share the same device (parents and
> children), so the warranty owner should be able to move information about any subset (including all) of the users whose
> information is on that device.

**Q2 falls away:** a user's clear never touches the owner's data, before or after the owner's transfer exists.

**What was built (2026-11-30):** the owner's key of §6 "If Q1 B": the owner's keys are a list of their own (`warrantyOwner` in
`common/npps/migration-keys.json`), sealed under a second keystore key on every host (`PlatformServices.ownerKeyStore`,
`ProtectedStorage.withOwnerTier`); a user's clear forgets none of them and leaves the staged SHDR records; an erase destroys the
owner's key and forgets them. (The owner's records were then made readable while locked; §8.1 reverses that.)
`SWR-MG-09`, `SWR-MG-17` and `REQ-SHDR-10` (e) to (h) record the ruling.

**Not built:** the owner's own transfer (`REQ-SHDR-10` (f), `OI-PRIV-20` (1)); a move of one user out of several on a device
(`REQ-SHDR-10` (g), `OI-PRIV-59`); the combined owner-and-user move and the move of a subset of users (`REQ-SHDR-10` (h)). One
question the ruling left for the design, recorded under `OI-PRIV-59`: whether a user must be present, or told, when the owner moves their
data. Answered in §8.1.

### 8.1 Added by the principal, 2026-12-01

> The owner's records should only be accessible when the owner logs into the app. Since a single person can have both a warranty owner
> role and a user role, a single login for that person should allow them to act in both capacities.

> When an owner moves another person's data (e.g., a family member), the other party does not need to be present. Obviously, that person
> should be told, but that is outside the scope of these applications.

> The same [presence gate](../GLOSSARY.md#presence-gate) can be used for the owner and users. The assumption should be that the first use of the presence gate with a
> device is by the warranty owner: that first user will be assigned the warranty owner role by default (they can decline it and take just
> a user role). As long as the warranty owner role has not been accepted for a helmet, every use of the presence gate by a new party will
> assign the warranty owner role by default.

These replace the line of §8 that had the owner's records read while the app is locked: they are closed while the gate is locked
(`OwnerLoginGateKeyValueStore`, `REQ-SHDR-10` (i)). Telling parties apart at the gate, the role record and a key bound to the owner's
login are `OI-PRIV-89`. One question asked on 2026-12-01, whether the fleet upload may read the owner's consent and the hub token while the
owner is logged out, was answered on 2026-12-01:

> If the warranty owner has consented in the past, then SHDR should upload on connection even if the warranty owner is not present.

Built: the upload pipeline reads through its own view (`ProtectedStorage.fleetUploadStore`, `REQ-SHDR-10` (l)); the screens stay closed.
