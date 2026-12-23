# Question for the principal: OI-PRIV-59, one consent store, one history and one biometric release per install, while an install holds several profiles

**Status:** ANSWERED 2026-12-09 (the user; §8): Q1 and Q2 confirmed, Q3 A, Q4 A, Q5 A, Q6 as drawn. The wraps' constructions remain the cryptography reviewer's (`OI-EMMC2-02`); nothing is built. Revised 2026-12-09 against the rulings of 2026-11-30 and 2026-12-01; the first draft (2026-11-25) is in git history. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.
to (k)) and the code on `main`; the first draft (2026-11-25) is in git history. Not a controlled document; see
`docs/human-input/README.md`.

**GitHub issue:** [#1061](https://github.com/stevehickman/NeuroPulse/issues/1061)

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-59` in `docs/status/pending-decisions.md`; `NP-PRIV-ANALYSIS-006` F-03,
`NP-PRIV-ANALYSIS-007` Finding M3)

**To:** [the principal](../GLOSSARY.md#the-principal), with:
- the App Lead (every question);
- the cryptography reviewer (`OI-EMMC2-02`) on Q2 and Q5, which add keys.

**Response needed:** for each of Q1 to Q6 (§4), an option or a confirmation, a short rationale (`CLAUDE.md` §18),
anything that would reopen it, and your name, role and the date.

## 1. The question

`CLAUDE.md` §6.0 says: *"Each patient on a clinic device has their own `ConsentStore`."* The shared app lets one install
hold several people's profiles, and tells the helmet which one is active. But it keeps one research consent, one
treatment consent, one biometric release, one age declaration, one analytics identity and one session history for the
whole install.

Plain form: **a phone or tablet can be several people's. What does each person get that is their own, and how does the
app know which person is in front of it?**

**What changed since the first draft.** On 2026-11-30 and 2026-12-01 you ruled on the [warranty owner](../GLOSSARY.md#warranty-owner)'s records
(`OI-PRIV-63`, now `REQ-SHDR-10` (g) to (k)). Those rulings need several people per install, each with their own state.
That answers the first draft's Q1, so it is now a confirmation. They also rule out its Q2 option A, because:
- the warranty owner can move any subset of a device's users, without those users present, and **never reads their
  data** (h);
- every party logs in at the [presence gate](../GLOSSARY.md#presence-gate) as themselves (j), (k).

Under one install key, whoever holds the device credential reads everyone. On a family tablet that is the owner. What
is new to ask is how each person is told apart at the gate (Q4), and how a person's data moves without them (Q5). The
first-draft Q3 stands as it was.

## 2. What is known (read in the code on `main`, 2026-12-09)

### 2.1 The install holds several people

| Where | What it shows |
|-------|---------------|
| `common/core/.../protocol/NPLimitsStore.kt`, `NPIndividualProfile` | A random `id`, a `name` "how the person choosing a profile recognises it", an `activeUserTag`, and a per-person `stealth` choice (`SWR-IND-01`, the principal, 2026-11-23). `np.limits.profiles` holds the list; `np.limits.active-profile` names the one in use |
| `app/NeurOneUI/shared/.../AppServices.kt` | The active profile's tag is sent to the helmet (`gattManager.activeUser`), so the helmet keeps per-person cardiac scope (`REQ-FAULTMSG-01`). Choosing a profile changes it, with no credential |

Limits and stealth are already per person, and travel with the profile.

### 2.2 What is still one per install

| Store | Key | What one per install means |
|-------|-----|----------------------------|
| Research consent L1 to L4, study invitations, participations and withdrawals, clinician grants, expansions and views | `ConsentStore`, built once in `AppServices`; fixed keys `np.consent.*` | One person's blanket (L3) grant admits every profile's data to a study. One person's withdrawal withdraws everyone. A clinician grant made by one person reaches everyone's history |
| **Treatment consent** (new since the first draft: `CLAUDE.md` §6.4, the principal, 2026-12-03) | `TreatmentConsentStore`, `np.consent.treatment` | One person's consent to a modality lets every profile run it, although §6.4 refuses a protocol for a modality "without consent" |
| Biometric ([BIPA](../GLOSSARY.md#bipa)) written release | `np.onboarding.bipa-accepted` (`OnboardingKeys.BIPA_ACCEPTED`, `NPProtocolLibrary.BIPA_ACCEPTED_KEY`) | The first person's release lets [EEG](../GLOSSARY.md#eeg) be recorded for every later profile, none of whom signed |
| **Age declaration** | `np.onboarding.age-confirmed` | One person's declaration stands for everyone who uses the install |
| **Cervical fault acknowledgement** | `np.cvns.fault-ledger.last-acknowledged-session` | One person's acknowledgement of a cardiac cutoff record clears it for the install, although the helmet keeps the hold per person (`REQ-FAULTMSG-01`) |
| Session history | `SessionHistoryStore`; `SessionRecord` has no profile field | Every profile sees every other's sessions, protocols, durations, coherence and [RMSSD](../GLOSSARY.md#rmssd). Records cannot be told apart after the fact |
| Analytics identity and gate | `ResearchAnalyticsGate`; `np.analytics.distinct-id` (device tier) | Several people's events merge under one pseudonym. One person's withdrawal rotates the identifier for all (Finding M3) |
| Research portal token | `ResearchSuggestionStore`, `np.research.device-token` | One person's votes and pledges are indistinguishable from another's |

**Per install, correctly:**
- the warranty owner's records (`REQ-SHDR-10` (a), (e));
- the presence-gate settings (`hostPlain`);
- the backup place;
- the last helmet identifier (`deviceTier`).

### 2.3 The rulings that now require several people per install

1. **`CLAUDE.md` §6.0**, the clinic sentence above.
2. **`OI-PRIV-68`, 2026-11-21** (§6.3; `data-architecture-detail.md` §5.3 step 1a): a device subscribes while it is the
   current device for at least one of its users. It compares each user's own consents with a request, and each person
   has their own current-device key.
3. **`OI-PRIV-34`, 2026-11-23 and 2026-11-24** (`NP-FW-EMMC-002` §C.8): helmets are shared, each person's [UHDR](../GLOSSARY.md#uhdr) is
   sealed from every other's, and a passphrase typed on the clinic's tablet is the fallback credential (C2). The
   active-user tag may **select** a profile but never **opens** one (§C.8.2, `OI-PRIV-29`).
4. **`OI-PRIV-63`, 2026-11-30** (`REQ-SHDR-10` (g), (h)): a user's move carries that user's data only, never another
   user's on the same device. The warranty owner can move any subset of the device's users, all of them included (a
   family), without them present, and **never reads their data**.
5. **2026-12-01** (`REQ-SHDR-10` (i) to (k), `CLAUDE.md` §6.0): the owner's records open only at the owner's login,
   which is the presence gate; one login per person opens every role that person holds. The first party at the gate
   with a helmet is offered the owner role. `OI-PRIV-89` (1) records that this needs "per-person state on an install
   (`OI-PRIV-59`) and a way for each party to identify itself at the gate".

### 2.4 Migration, backup and the presence gate are still built for one person

- **Migration keys** (`common/npps/migration-keys.json`).
  - `sessionHistory` and `limitsProfiles` are fixed keys carried whole.
  - The consent keys, `np.consent.treatment` included, are in `consent`: grants never move, only withdrawal records
    (`SWR-MG-04`).
  - `np.analytics.distinct-id` is `deviceTier`.
  - `np.onboarding.bipa-accepted`, `-age-confirmed` and the fault acknowledgement are still `unsorted`.
- **One bundle, one key** (`SWR-MG-02`). The bundle is sealed under one recovery code or passphrase. Whoever holds it
  opens every profile's history and limits in it.
- **One user clear** (`SWR-MG-09`, `SWR-MG-17`). It forgets every key the lists name, so one wearer's move off the phone
  erases every other wearer's data too. Since 2026-11-30 the owner's keys survive it (`REQ-SHDR-10` (e)).
- **One presence gate** (`NP-APP-PRESENCE-001` §1, §3).
  - It has one gated data key per install, bound to the device credential, or to one passphrase where the host has
    none (`REQ-PRES-06`).
  - Whoever unlocks the device opens every profile's state, and the owner's records too (`OI-PRIV-89` (1)).
  - Switching profile is a selection, not an authentication.
- **The stores now hold locked changes correctly** (`OI-PRIV-19`, closed 2026-12-06), so the reshaping below starts
  from stores that already meet `REQ-PRES-01` (d).

### 2.5 BIPA

`NP-PRIV-NOTICE-001` treats EEG as biometric information under BIPA (740 [ILCS](../GLOSSARY.md#ilcs) 14) and applies those protections to every
user. `NP-PRIV-AUDIT-001` cites §15(b)(1) to (3): a written release from **the subject**, or their legally authorized
representative, before collection. A release given by one person cannot be a release for another. Counsel review of the
release copy is still open (`OI-PA-03`). Nothing here is a legal opinion.

### 2.6 How much is live

- Nothing sends analytics (`OI-PRIV-05`).
- No research extract is made, and the only shipped `StudyDescriptorVerifier` refuses everything (`OI-CONSENT-07`).
- No migration route is built end to end (`SWR-MG-01`), and the owner's move is not built (`REQ-SHDR-10` (f)).
- **No unit has shipped.**
- **Live in the shared app on every host:** the history, the treatment consent, the release flag, the age declaration
  and the profile list.

Every option can still be taken before any consent has been relied on.

## 3. Who is affected

| Case | Today | Under the recommendation (§5) |
|------|-------|--------------------------------|
| Clinic tablet, many patients, most with their own phone | The tablet's single consent and history cover every patient run from it | Each patient run from the tablet has their own profile, opened by their own passphrase. Their consent, release and history are their own, and the clinic's login opens none of it |
| Clinic, patients without phones | All share one consent and one history | As above. This is `OI-PRIV-34`'s C2 case |
| Household, two people, one tablet | Each sees the other's history; one release and one treatment consent cover both | Each has their own, behind their own login. The owner (a parent) can move the family's data to a new tablet without opening it |
| One person, one phone | No problem | One profile, opened by the device credential. No visible change but the profile's name |
| Warranty owner's records | Per helmet, separate (`REQ-SHDR-08`, `-10`) | Unchanged; they open at the owner's own login |

## 4. Questions

**Q1. Confirm: an install is several people's, each with their own state.** The first draft's option A. `REQ-SHDR-10`
(g), (h) and (k) cannot be met otherwise. Confirming it retires the first draft's option B, one wearer per install.
- **What it means:** research consent, treatment consent, the biometric release, the age declaration, the session
  history, the analytics identity and the research portal token are kept per profile, each a map by profile id (Q6 lists
  them).
- **With no profile open,** the research and analytics gates are closed, no protocol needing treatment consent runs, and
  no session is recorded to anyone.

**Q2. Confirm: each profile's state is sealed under its own key, opened only by its person's login.** The first draft's
option B, now required.
- **Why A fails:** under one install key the device credential opens everyone's state. On a family tablet the warranty
  owner holds that credential, which breaks "the owner never reads their data" (h). It also breaks "one login per
  person" (j), (k), since only one login would exist.
- **The pattern:** that of `NP-FW-EMMC-002` §C.8 on the helmet. A profile key per person, wrapped under that person's
  credential (wrap 1), and under a recovery code they hold (wrap 2, Q5).
- **The owner's records** keep their own key (`REQ-SHDR-10` (e)) and open at the owner's login. The owner's login is the
  login of the profile that accepted the role (j).
- **Building it in steps:** "protection only goes up" (`CLAUDE.md` §5.1) allows separating the state first (Q1) and
  sealing it second (Q2), but not the reverse. Building the owner's move of other users ((h)) before Q2 would hand the
  owner their data, so it waits for Q2.

**Q3. On upgrade, what becomes of the state that exists now?** Unchanged from the first draft. Nothing recorded who gave
the existing consents and release or who ran the existing sessions, so none of it can be attributed to a profile.

- **A. Attribute only what is safe (recommended).**
  - **Withdrawals:** every withdrawal in the shared record is applied to every profile, because a withdrawal must
    never turn into "never asked" (§6.0).
  - **Grants:** grants, the treatment consent, the release and the age declaration are not attributed. Each profile is
    asked afresh, as grants are after a migration (`SWR-MG-04`).
  - **History:** it goes to the profile if the install has exactly one. Otherwise it is kept apart and shown to no
    profile, and the person who unlocks the install may assign it to a profile or delete it.
- **B. Give everything to the active profile.** Another person's history and grants may land on the wrong person, which
  is the defect this item is about, kept once.
- **C. Discard the history and ask again for everything.** An erase is allowed (§5.1), but it loses data the person
  may want.

No unit has shipped, so today Q3 affects only development and test installs.

**Q4. How does each person identify themselves at the gate on a shared install?** (new; `OI-PRIV-89` (1))

- **A. The device credential for the device's own person, a passphrase for everyone else (recommended).**
  - **Device credential:** one profile per install may bind its key to the device credential (biometric or passcode).
    That is the person whose phone it is, or, on a clinic tablet, nobody.
  - **Passphrase:** every other profile opens with a passphrase of its own, under the presence gate's
    passphrase rules (`REQ-PRES-06`). Choosing a profile asks for its credential.
  - **The first party at the gate** is the first profile created, and is offered the owner role for each new helmet
    (k).
- **B. A passphrase for every profile on an install with more than one.** It is simpler and treats everyone alike,
  but the phone's own person loses the biometric unlock as soon as a second profile is added.
- **C. The device credential opens every profile, and choosing one is a selection.** This is today's behaviour. It
  fails Q2 and (h), (j), (k). **Not recommended.**

**Q5. How does a person's data move when they are not present?** (new; the open design in `OI-PRIV-59`'s ruling of
2026-12-01)

- **A. A portable wrap made while the person was present (recommended).**
  - **When it is made:** when a profile is created, its key is also wrapped under a recovery code generated for that
    person (at least 128 bits, as on the helmet, `NP-FW-EMMC-002` §C.8.2). The code is shown once, to print or save,
    and kept in the person's own phone's gated store if they have one.
  - **How the owner moves it:** the owner's move carries each selected profile sealed, with that wrap. The owner reads
    none of it.
  - **On the new device:** the profile stays closed until its person presents their code, then sets a credential
    there. This is the helmet's clinic restore (§C.8.4) applied to the app.
- **B. The move re-seals for the new device.** This needs the person present at the old device, against (h)'s "need
  not be present".
- **C. A key the owner holds.** The owner could read the data. That would lower UHDR protection (`REQ-PRES-09`), and
  you have ruled the owner never reads it. **Not recommended.**

**Under A,** a person who loses their code and was not present for the move loses that copy of their data. On the helmet
you accepted the same outcome (§C.8.1, "no escrow of any kind").

**Q6. Which state is per person?** (new; it fixes Q1's list)

| Per person | Per install | Neither person's nor install's |
|------------|-------------|--------------------------------|
| Research consent (L1 to L4), study invitations, participations, withdrawals; clinician grants, expansions, views; treatment consent; biometric release; age declaration; session history; limits and stealth (already); the cervical fault acknowledgement; the analytics identity and its gate; the research portal token; the current-device key (`OI-PRIV-68`) | Presence-gate settings; backup place and cloud account; the last helmet identifier; the install check | The warranty owner's records and hub token (their own key, `REQ-SHDR-10` (e)) |

**Recommended:** the table as drawn.
- **The analytics identity moves from the device tier to the profile.** A locked app then sends nothing, which nothing
  does today anyway.
- **The fault acknowledgement follows the helmet's per-person hold.** A cardiac cutoff is then acknowledged by the
  person it was held for.

## 5. Recommendation

**Confirm Q1 and Q2; Q3 A, Q4 A, Q5 A; Q6 as drawn.**

- **Q1 and Q2:** they follow from your rulings of 2026-11-30 and 2026-12-01, and from the helmet's design (§2.3).
- **Q4 A:** it keeps the biometric unlock for the person whose phone it is, and gives every other wearer a credential
  of their own, the C2 fallback you ruled for the clinic.
- **Q5 A:** it is the helmet's own answer (`NP-FW-EMMC-002` §C.8.4) and the only option that meets "need not be
  present" and "never reads" together.

## 6. What follows a ruling (not started)

1. **A requirement row in `NP-SW-001` first** (`CLAUDE.md` §18, §21).
   - *What fails without it:* one wearer's consent, treatment consent or release is applied to another; a wearer sees
     another's history; the owner reads a family member's data in a move.
   - *Trace:* `CLAUDE.md` §6.0, §6.3, §6.4; `REQ-SHDR-10` (g) to (k); BIPA §15(b).
2. **The stores keyed by profile (Q6).** The gates closed with no profile open, the screens given a profile context,
   and their locale keys in all eleven locales (`CLAUDE.md` §17).
3. **The migration.**
   - `migration-keys.json`: each per-person key's value a map by profile id, so the gate
     (`scripts/check-migration-keys.ts`) still lists fixed keys.
   - `migration.rs` and `migration_flow.rs`.
   - `SWR-MG-01`, `-04`, `-09`: a clear of one profile, the whole-install clear staying the erase.
4. **Q2, Q4 and Q5.** The per-profile key, its two wraps and the profile unlock, in `common/npps-core` (`CLAUDE.md`
   §22), reviewed under `OI-EMMC2-02`. Then the owner's move of other users ((h), with `OI-PRIV-20` (1)), and the
   parties and the role record (`OI-PRIV-89` (1), (2)).
5. **Tests** with `@verifies` tags; `check-migration-keys.ts`, `check-consent-reachability.ts`, `:core:jvmTest`.
6. **Records:** an entry in the decisions log through the fragment's `## LOG`, and `CLAUDE.md` §6.0 extended through a
   `## CLAUDE.md` section if you want the per-person rule there.

## 7. What I need back

- A confirmation of Q1 and Q2, and an option for Q3, Q4 and Q5.
- Q6 as drawn, or the rows you would move.
- A sentence of rationale for each, for the requirement row.
- Anything that would reopen it, for example a deployment where every patient has a phone of their own.
- Your name, role and the date.

## 8. Answers (the user, 2026-12-09)

The user accepted every recommendation of §5 on 2026-12-09. No rationale beyond §4's was given, and nothing was named
that would reopen an answer.

| Question | Answer | Recorded in |
|---|---|---|
| Q1, several people per install | Confirmed: each with their own state | `NP-SW-001` `REQ-SW03-47` (a), (b); `CLAUDE.md` §6.0 |
| Q2, a key per profile | Confirmed: each profile sealed under its own key, opened only by its person's login | `REQ-SW03-47` (c); `NP-APP-PRESENCE-001` §3 |
| Q3, today's state on upgrade | A: withdrawals applied to every profile; grants, treatment consent, release and age declaration asked afresh; history to the only profile, or kept apart until assigned or deleted | `REQ-SW03-47` (f) |
| Q4, identifying each person at the gate | A: the device credential for one profile per install, a passphrase for every other | `REQ-SW03-47` (d); `NP-APP-PRESENCE-001` §3 |
| Q5, moving a person's data without them | A: a recovery-code wrap of at least 128 bits made when the profile is created | `REQ-SW03-47` (e); `NP-APP-PRESENCE-001` §3 |
| Q6, which state is per person | As drawn | `REQ-SW03-47` (a) |

**Still open.**
- **The wraps' constructions** (the device-credential or passphrase wrap and the recovery-code wrap) are the
  cryptography reviewer's, under `OI-EMMC2-02`, as on the helmet.
- **Building it** (§6). `OI-PRIV-59` closes when the stores follow `REQ-SW03-47` on every host.
