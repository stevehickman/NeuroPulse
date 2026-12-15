# Question for the principal: OI-PRIV-89, who holds the warranty owner role on a shared install, and which key opens the owner's records

**Status:** ANSWERED 2026-12-09 (the user; §8): Q1 answered with a change (a profile may hold the owner role without the user role, and a company's profile never holds it), Q2 A, Q3 as drawn, Q4 A, Q5 A. One reading of Q1 is offered back for confirmation (§8), and Q4's constructions remain the cryptography reviewer's (`OI-EMMC2-02`). **Partly built 2026-12-10 (§6):** the owner's records split so the upload opens the consent alone, and the role record with its rules in the shared core; the offer at a profile's login, the admin pairing and the owner key are not. Drafted 2026-12-09 as a DRAFT recommending Q1 confirmed, Q2 A, Q3 as drawn, Q4 A, Q5 A. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none yet. Rule 7 of `docs/human-input/README.md` asks for one; the session that wrote this did not open
one unasked.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-89` "Not built" (1) to (3) in `docs/status/pending-decisions.md`).
Drafted 2026-12-09, on the rulings of 2026-12-01 (`REQ-SHDR-10` (i) to (l)) and 2026-12-09 (`OI-PRIV-59`,
`REQ-SW03-47`).

**To:** [the principal](../GLOSSARY.md#the-principal), with:
- Software (the App Lead) on every question;
- Firmware on Q2, which uses the helmet's pairing table;
- the cryptography reviewer (`OI-EMMC2-02`) on Q4, which adds a key and two wraps;
- the Privacy Lead on Q2 and Q3, which decide what a role record shows and what a hand-over carries.

**Response needed:** a confirmation of Q1 and an option for each of Q2 to Q5 (§4), a short rationale (`CLAUDE.md` §18),
anything that would reopen it, and a name, role and date for each answer.

## 1. The question

On 2026-12-01 you ruled on the [warranty owner](../GLOSSARY.md#warranty-owner)'s login (`REQ-SHDR-10` (i) to (k)):
- the owner's records open only when the owner has logged in, at the same [presence gate](../GLOSSARY.md#presence-gate) the users have;
- one login per person opens every role that person holds;
- the first party at the gate with a helmet is offered the owner role for it, and may decline it for a user role only;
- while nobody has accepted the role for a helmet, each new party at the gate is offered it.

Only the first part is built, and only for one person per install. The gate belongs to the device, so whoever unlocks
it opens the owner's records. On a clinic tablet, a patient who can unlock the tablet reads the clinic's decisions.

On 2026-12-09 you ruled that an install holds several people, each opening their own state with their own credential
(`REQ-SW03-47`). That supplies the "parties" the 2026-12-01 ruling needs. Three things remain to decide:
1. what a party is, and where the record of who accepted the role lives;
2. how the offer, a decline and a change of holder work;
3. which key the owner's records are sealed under, so that the login is enforced by a key and not only by the app.

Plain form: **on a phone or tablet several people use, how does the app know which of them is the helmet's owner, and
how is everyone else kept out of the owner's records?**

## 2. What is known (read in the code and documents on `main`, 2026-12-09)

### 2.1 What is built

| Where | What it does |
|-------|--------------|
| `ProtectedStorage.withOwnerTier`, `PlatformServices.ownerKeyStore` | The owner's keys (`np.warranty-owner.records`, `np.shdr.device-token`) are sealed under a keystore key of their own, which a user's clear leaves and an erase destroys (`REQ-SHDR-10` (e)). **The device releases that key without anyone present.** |
| `OwnerLoginGateKeyValueStore` | While the presence gate is locked, every screen reads the owner's keys as absent and is refused a write (`REQ-SHDR-10` (i)). This is access control in the app, not a key. |
| `ProtectedStorage.fleetUploadStore` | The upload pipeline reads through a view the login does not close, so a past consent uploads with the owner absent (`REQ-SHDR-10` (l)). `WarrantyOwnerRecord` is one value per helmet, so this view can read the whole record: the fleet consent, but also the offered families and shapes, the stealth lock and the enrolment. |
| `WarrantyAnalyticsGate.endCustody` | A different hub token over a kept one forgets that helmet's whole record and its staged [SHDR](../GLOSSARY.md#shdr) record (`REQ-SHDR-09` (d)). |

### 2.2 What is ruled and not built

- **Parties** (`REQ-SW03-47` (c), (d), (e)). Each individual profile has a key only its person's credential opens. One
  profile per install may use the device credential, and every other profile uses a passphrase of its own. Each
  profile's key is also wrapped under a recovery code made when the profile is created.
- **The helmet's owner is one app install** (`OI-PRIV-27` Q10, 2026-11-26; `NP-FW-HUB-001` §2.6, §4.7.3). The hub
  keeps at most one admin pairing, and it is the warranty owner's. Its [Ed25519](../GLOSSARY.md#ed25519) key signs the owner's factory reset. "A
  second admin is refused while one is paired." The clinic case is one admin app with patients in per-person stores on
  it (`oi-simfw-71-secure-channel-design.md` §14 Q8). The pairing table is built; no wire path adds an entry yet
  (`OI-SIMFW-71`).

### 2.3 The three gaps the open item names

1. **Parties.** Telling them apart needs per-person state and a way for each party to identify itself at the gate.
   `REQ-SW03-47` now rules both. What is missing is the link from a party to the role.
2. **The role record and the offer.** No record says who accepted the role for a helmet (nobody, or a party). There is
   no offer, no decline and no list of who declined.
3. **A key bound to the owner's login.** Today the device releases the owner's key, and the login is enforced in the
   app. **After a user's clear removes the gate, the owner's records open without any login.**

### 2.4 How much is live

- No unit has shipped.
- No helmet delivers a hub token or stages a record yet (`OI-BLE-01`).
- No admin pairing exists on any hub.
- Every host's presence gate is still dark (`OI-PRES-06`, `OI-PRES-07`).

Every option can still be taken before any owner has relied on one.

## 3. Who is affected

| Case | Today | Under the recommendation (§5) |
|------|-------|--------------------------------|
| Clinic tablet; the clinic is the owner and patients have profiles on it | Anyone who unlocks the tablet opens the clinic's records | Only the profile holding the role (a clinician or administrator) opens them, with its own credential. A patient's profile opens only that patient's state |
| A patient's own phone meets the clinic's helmet | Not distinguished | The helmet already has an admin pairing, so the phone pairs as a user and is never offered the role |
| Family tablet; a parent registered the helmet | The child who unlocks the tablet opens the parent's choices (the stealth lock, the offered protocols) | Only the parent's profile opens them |
| One person, one phone | No visible problem | One profile, which accepts the role at the first helmet; the same login opens both roles |
| A clinic changes the person who administers the helmet | Not possible to express | The holder hands the role to another profile on the same tablet, and everything the owner decided carries over |

## 4. Questions

**Q1. Confirm: a party is an individual profile, and the owner role is something a profile holds.**

- **The ruled consequence:** under `REQ-SW03-47` a person identifies themselves at the gate by opening their profile.
  The person "who uses the gate" in `REQ-SHDR-10` (k) is therefore a profile.
- **What it means:** there is one kind of profile. Every profile has the user role. For each helmet, at most one profile
  on the install also holds the owner role. A clinic administrator who never wears the helmet is a profile that never
  records a session, which `REQ-SW03-47` already allows.
- **Why not an owner-only kind:** your 2026-12-01 ruling says a party who declines keeps "a user role only". That reads
  as every party having the user role and the owner role being added. A second kind of profile would also need a second
  login path.

**Q2. Where is it recorded who accepted the owner role?**

- **A. At two levels (recommended).**
  - **On the helmet:** the admin pairing names the install. This is already ruled (`OI-PRIV-27` Q10) and built in the
    table.
  - **On the install:** a role record names the profile. It holds, for each helmet (by the salted hash
    `WarrantyOwnerStore` already uses), the profile that accepted the role or nobody, and the profiles that declined.
  - **The offer happens only where it can succeed.** An install offers the role for a helmet only while that helmet has
    no admin pairing, or while the admin is this install. A patient's phone meeting a clinic's helmet is never offered
    it.
  - **The record is read before anyone logs in,** because the gate must know whether to offer the role and whose login
    opens the owner's records. So it is sealed under a key the device releases (as the gate's own records are,
    `REQ-PRES-11` (a)), in no user tier, and a user's clear leaves it.
  - **What it shows:** random profile ids against salted helmet hashes. Anyone holding the device can learn which
    profile holds the role for which helmet. It reveals nothing about anyone's health.
- **B. On the install only.** Each install offers the role for every helmet it meets. A patient's phone would offer
  them the clinic's helmet, and acceptance could not be honoured: the hub refuses a second admin, so the patient would
  hold a role whose reset key the hub never accepts. **Not recommended.**
- **C. On the helmet only, one pairing per profile.** Each profile pairs with the hub separately, and the admin entry
  names the profile. This uses up the eight pairing slots (`UC-232`) on a clinic tablet. It also tells the hub how many
  people use an install, which the hub has no need to know. **Not recommended.**

**Q3. How do the offer, a decline and a change of holder work?** Four parts, each with a recommended answer. Ask to vary
any part.

- **(a) When the offer is made.** At a profile's login, while a helmet is connected, nobody holds the role for it, and
  this profile has not declined it for that helmet. With no helmet connected nothing is offered, as your ruling
  says.
- **(b) A decline.** It is recorded against that profile and that helmet, and is not offered to that profile again
  unprompted. While nobody holds the role, a profile that declined may still take it up from the owner page. Your
  ruling says "each *new* party is offered it", which leaves out re-asking someone who said no.
- **(c) Handing over within the install.** The holder may hand the role to another profile on the same install. The
  other profile accepts at its own login. Everything the owner decided (consent, enrolment, offered set, stealth lock,
  the reset key) carries over unchanged, because the warranty owner is the clinic or the family, and the profile is
  the person acting for it (`CLAUDE.md` §6.0).
- **(d) Giving up the role, or removing the holder's profile.** A profile holding the role cannot be removed from the
  install until the role is handed over or given up. Giving it up ends that helmet's custody on the install: the
  owner's record and staged record are forgotten (`endCustody`, `REQ-SHDR-09` (d)), the install's admin pairing removes
  itself from the hub, and the role is open again.
  - **Why not let the next holder inherit the record:** that would pass the old owner's fleet consent to a party who
    never gave it. `REQ-SHDR-09` (d) already refuses that when a helmet changes owner.
  - **Moving the owner's data to another install** is the owner's move (`REQ-SHDR-10` (f), `OI-PRIV-20` (1)), not a
    hand-over, and is not asked here.
  - **A user's move of that profile's own data** (`SWR-MG-09`) is not a removal. The profile and its owner role stay,
    so the move has no effect on the owner's records (`REQ-SHDR-10` (e)).

**Q4. Which key seals the owner's records?** (`OI-PRIV-89` (3))

- **A. A key of the owner's own, wrapped under the holder's credential, with the upload's fields under a device key
  (recommended).**
  - **Two keys in the owner's tier.**
    - The *owner key* seals everything of the owner's that the upload does not read: the offered families and shapes,
      the stealth lock, the admin's Ed25519 reset key, and any other field the upload does not read.
    - The *upload key* seals exactly what `REQ-SHDR-10` (l) lets the upload read with the owner absent: the fleet
      consent and the fields the upload needs to act on it (which ones, the content level and the enrolment among the
      candidates, is fixed when it is built), the hub token, and the staged records. The device releases the upload
      key, as it releases the whole tier today.
  - **The owner key has two wraps.**
    - *Wrap 1* is under the holder's own credential, directly: a second keystore key bound to the same device
      credential if the holder's profile uses it, otherwise under the holder's passphrase. It is **not** under the
      holder's profile key, so a clear of the holder's own user data leaves it.
    - *Wrap 2* is under the recovery code the holder already has for their profile (`REQ-SW03-47` (e)), so a lost
      credential or the owner's move does not lose the owner's records. The person keeps one code, not two.
  - **A hand-over (Q3 (c))** re-wraps the owner key under the new holder's credential and code while the old holder is
    logged in, then destroys the old wraps.
  - **An erase** destroys both keys, as it does today (`SWR-MG-17`).
  - **What it buys:** the owner's records open only with the holder's credential. A patient who unlocks the tablet, and
    a user's clear that removes the gate, open nothing. The upload's view stops being able to read the offered set and
    the stealth lock, which (l) never allowed it.
- **B. Wrap the owner key under the holder's profile key.** One wrap fewer, and one login still opens both. But a clear
  of the holder's own user data destroys their profile key and the owner's records with it, which `REQ-SHDR-10` (e)
  refuses. **Not recommended.**
- **C. Keep today's device-released key, with the app enforcing the login per profile.** No new key, but any code with
  the device's keystore (another build, a debugger, a backup of the app's sandbox on some hosts) reads the owner's
  records. It also leaves gap (3), the clear that opens everything. **Not recommended** once parties exist.

**Q5. Until Q4 is built, does today's limit stand?**

The limit is that after a user's clear removes the gate, the owner's records on that device open without a login.

- **A. Yes, recorded as a limit (recommended).** No unit has shipped. No hub delivers a token. The records are the
  owner's decisions about the helmet, not anyone's health data. An interim lock would need a marker that survives the
  clear, and then the next person to set a gate would open the records anyway, since parties are not built. It would
  add code that Q4 A removes.
- **B. No: after such a clear, keep the owner's records closed until a gate is set and an owner logs in.** It closes the
  window for a device with no gate. It does not tell parties apart, so it does not close the window for a device with
  one.

## 5. Recommendation

**Confirm Q1; Q2 A, Q3 as drawn, Q4 A, Q5 A.**
- **Q1** follows from `REQ-SW03-47` and from your wording "keeping a user role only".
- **Q2 A** uses the admin pairing you already made the owner's, and keeps the offer to installs where acceptance can be
  honoured.
- **Q3** treats the role as held for the owner (a clinic, a family), so a hand-over carries everything. Giving the role
  up ends custody, as a change of owner does today.
- **Q4 A** is the only option that keeps the owner's records through a user's clear (e) and opens them only at the
  owner's login (i), while the upload still runs logged out (l).
- **Q5 A** spends nothing on an interim lock that Q4 A replaces.

## 6. What follows a ruling (partly built 2026-12-10)

**Where each item stands (2026-12-10).** (1) Done with the ruling (`REQ-SW03-48`, `REQ-SHDR-10` (n), `NP-APP-PRESENCE-001` Rev 31).
(2) The role record and its rules are built in the shared core (`OwnerRoleRecord`; `REQ-SW03-48` (a), the install's half of (c), (d)
to (g)); the offer, decline and hand-over screens and their locale keys are not, because there is no login per profile to show them at
(`REQ-SW03-47` (c)), and the helmet's half waits on the `OI-SIMFW-71` pairing. (3) The split is built: the consent (the fleet consent,
the content level it covers and the characterisation enrolment) stays in `np.warranty-owner.records`, every other field moves to
`np.warranty-owner.decisions`, and `fleetUploadStore` opens the consent and the hub token only; the two keys and their wraps are not
built (the constructions are the cryptography reviewer's, and the wraps need the holder's profile credential and recovery code). (4) Tests
with `@verifies` tags, `:core:jvmTest`. (5) The [open item](../GLOSSARY.md#open-item) is narrowed; `CLAUDE.md` §6.0 has no "not built" list to update.

The list as drafted:

1. **Requirement rows first** (`CLAUDE.md` §18, §21).
   - **Q1 to Q3:** a row in `NP-SW-001` beside `REQ-SW03-47`. *What fails without it:* a patient opens a clinic's
     records, a phone offers a role the hub refuses, or a new holder inherits a consent they never gave.
   - **Q4:** a part (n) of `REQ-SHDR-10`, and `NP-APP-PRESENCE-001` §3. *What fails without it:* anyone with the
     device's keystore reads the owner's records.
   - Trace: `REQ-SHDR-10` (e), (i) to (l); `REQ-SHDR-09` (d); `REQ-SW03-47`; `NP-FW-HUB-001` §4.7.3.
2. **The role record and the offer** in the shared core and the Compose app: the offer, decline and hand-over screens,
   and their locale keys in all eleven locales (`CLAUDE.md` §17). This waits on the profiles of `REQ-SW03-47` and, for
   the helmet half, on the `OI-SIMFW-71` pairing.
3. **The two keys and the wraps** in `common/npps-core` (`CLAUDE.md` §22), reviewed under `OI-EMMC2-02`. Then the
   split of `WarrantyOwnerRecord` into the upload's fields and the rest, and `fleetUploadStore` narrowed to the upload
   key.
4. **Tests** with `@verifies` tags; `:core:jvmTest`.
5. **Records:** an entry in the decisions log through the fragment's `## LOG`, and `CLAUDE.md` §6.0's "not built" list
   updated through a `## CLAUDE.md` section.

## 7. What I need back

- A confirmation of Q1, and an option for Q2, Q4 and Q5.
- Q3 as drawn, or the parts you would change.
- A sentence of rationale for each, for the requirement rows.
- Anything that would reopen it. For example: a clinic where several staff must each act as owner at once, which Q1
  and Q3 do not allow.
- Your name, role and the date.

## 8. Answers (the user, 2026-12-09)

The user answered on 2026-12-09. Q2 to Q5 accept the recommendations. Q1 was answered with a change, in these words:

> a profile can have the owner role. In a clinic setting, the profile may have only the owner role without the user
> role (the owner may be a company); If the owner is a company, then anyone who is an agent (in the legal sense) of the
> company (e.g., someone with the warranty owner credentials) can act on the warranty owner's behalf but may never be a
> user of the helmet

| Question | Answer | Recorded in |
|---|---|---|
| Q1, what a party is | A party is a profile, and a profile can hold the owner role. **Changed from the recommendation:** a profile may hold the owner role without the user role. A company's profile holds the owner role only; any agent of the company with the warranty owner credentials opens it and acts on the owner's behalf, and is never a user of the helmet through it | `NP-SW-001` `REQ-SW03-48` (a), (b); `NP-APP-PRESENCE-001` §3; `consent-engine.md` §6.0 |
| Q2, where acceptance is recorded | A: the helmet's admin pairing names the install, and the install's role record, read before any login, names the profile | `REQ-SW03-48` (c), (d) |
| Q3, the offer, a decline, a hand-over, giving the role up | As drawn | `REQ-SW03-48` (d) to (g) |
| Q4, the key that seals the owner's records | A: an owner key wrapped under the holder's own credential and recovery code, with only the upload's fields under a key the device releases | `REQ-SHDR-10` (n) (`docs/reference/data-architecture-detail.md`); `NP-APP-PRESENCE-001` §3 |
| Q5, today's limit until Q4 is built | A: it stands, recorded as a limit | `REQ-SW03-48` "Not built"; `OI-PRIV-89` |

**How Q1's change is carried into Q2 to Q4.**
- **The offer** gains a third answer: accept with the user role, accept for an organisation as an owner-only profile,
  or decline and keep the user role. An owner-only profile is created as one; a profile that already holds a person's
  state is never turned into one, since that state would then open to every agent.
- **An owner-only profile** runs and records no session and holds none of the per-person state of `REQ-SW03-47` (a).
- **Its credential** is the warranty owner credentials the company gives its agents. Under Q4 the owner key's first
  wrap is under that credential, and its second under the recovery code made with that profile.
- **A hand-over** (Q3 (c)) is rarely needed for a company, whose agents share the credentials, and stays available.

**Offered back for confirmation.** "May never be a user of the helmet" is carried as: the company's owner profile never
holds the user role, so no one wears the helmet through it. The app cannot tell whether a person who has a user profile
of their own on the install is also one of the company's agents, so it cannot stop an agent wearing the helmet under
such a profile. If the ruling means that an agent may not wear the helmet at all, that needs a rule outside the app
(the company's own policy) or a design this brief did not ask about.

**Still open.**
- **The construction of the owner key and its two wraps** is the cryptography reviewer's, under `OI-EMMC2-02`.
- **Building it** (§6). `OI-PRIV-89` closes when (1) to (3) are built with tests.
