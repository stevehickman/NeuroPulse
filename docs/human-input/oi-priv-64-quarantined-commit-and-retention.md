# Question for the principal: OI-PRIV-64 (a) and (b), whether a commit made while the research record is unreadable is "saying stop", and how much of a closed invitation or decided expansion is kept

**Status:** ANSWERED 2026-12-11 by [the principal](../GLOSSARY.md#the-principal): Q1 A, Q2 agreed (§0). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none yet. Rule 7 of `docs/human-input/README.md` asks for one; the session that wrote this did not open
one unasked.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-64` "Open" (a) and (b) in `docs/status/pending-decisions.md`; findings M6
and M8 of `NP-PRIV-ANALYSIS-007`). Drafted 2026-12-10, after the fixes of 2026-11-22.

**To:** the principal, with:
- the Privacy Lead on both questions;
- Software (the App Lead), on what is built.

**Response needed:** an option for Q1, agreement or a change for Q2 (§3), a short rationale (`CLAUDE.md` §18), anything
that would reopen either, and a name, role and date.

## 0. Rulings (the principal, 2026-12-11)

The principal accepted the recommendation (§4) on 2026-12-11, in a design session, so its reasons are the rationale.
No condition that would reopen either answer was given; §6's examples stand. The questions below this section are kept
as the trail.

| Q | Ruling |
|---|--------|
| Q1 | **A: not a stop.** A commit made while the research record is unreadable, with [blanket consent](../GLOSSARY.md#blanket-consent) (L3) off and categories ticked, is a fresh choice of categories. No withdrawal is recorded; research analytics and the portal token are still removed, as built (`REQ-CONSENT-20` (c)). `REQ-CONSENT-04` (e) is unchanged. Whether a tick made after a withdrawal counts, in general, was not asked and is not ruled. |
| Q2 | **Agreed, with "held" read as "while the grant's record is kept, active or revoked".** (i) Once an invitation is closed, its descriptor has expired and no active participation needs its categories, it is reduced to the study id, the posture, the decision and its day. (ii) A decided expansion is kept while its grant's record is kept, active or revoked (`REQ-CONSENT-26`), as that grant's audit record. |

**What follows** is §5, under Q1 A and Q2: the ruling cited in `REQ-CONSENT-20` (c); a requirement row for Q2 beside
`REQ-CONSENT-20` and `REQ-CONSENT-26`; the reduction in `ConsentStore`; tests. None of it is done yet.

## 1. The question

`OI-PRIV-64` found six defects in the consent store. Four are fixed. Two were fixed only in part on 2026-11-22, and each
waits on you.

1. **Q1, point (2) (M6).** The stored research consent record cannot be read, and the person then commits a choice with
   blanket consent (L3) off and one or more categories (L2) ticked. Is that commit "saying stop" to blanket consent?
2. **Q2, point (3) (M8).** Closed study invitations and decided clinician expansion requests are kept in full, for good.
   Do you agree to the proposal that reduces them without setting any period?

Plain form:
- **Q1:** if the phone lost the record of your research choices and you then leave blanket sharing off while ticking a
  few topics, have you told it to stop blanket sharing?
- **Q2:** once a study invitation or a clinician's request has been answered, how much of it does the phone keep, and for
  how long?

**One open point is struck, not asked.** Point (c) of the [open item](../GLOSSARY.md#open-item) said the iOS Swift twin of the consent store
(`app/ios/NeurOne/Consent/ConsentStore.swift`, `ConsentEngine.swift`) was not changed with the fix. #946 deleted the
Swift app on 2026-11-22, both files included (`OI-UI-KMP-05`), so the point is moot. The same change to the open item
records it.

## 2. What is known (read in the code and documents on `main`, 2026-12-10)

### 2.1 Q1: the commit made while the record is unreadable

- **When the stored record cannot be read**, the store keeps the text as found (a quarantine) and shows the defaults:
  everything off. It admits nothing until the person decides again (`REQ-CONSENT-20` (a), (b)).
- **The person's next commit ends the quarantine.** What `ConsentStore.updateResearchConsent` records:

| Commit while the record is unreadable | Research analytics and the portal token | Blanket withdrawal recorded (day and mark) | Studies admitted afterwards |
|---|---|---|---|
| L3 off, no category ticked | Removed | Yes | None |
| L3 off, one or more categories ticked | Removed | **No** | Those the ticked categories cover, as consent requests |
| L3 on | Kept | No | Every reviewed study, as an engagement notification |

- **Why the second row records no withdrawal.** A recorded blanket withdrawal outranks every L2 tick while L3 is off
  (`REQ-CONSENT-04` (e), `ResearchConsentState.blanketConsentWithdrawn`). Recording one would bar the very categories the
  person ticked in the same commit. The test is `aCategoryCommitWhileTheRecordIsUnreadableTearsDownButDoesNotBarItsOwnScope`.
- **The device cannot know whether the unreadable record held L3.** A grant is never read out of a quarantined record.
  Every withdrawal mark still legible in it is recovered, and travels in a migration (`REQ-CONSENT-20` (e)). So a stop
  the person made before the record broke is kept, if it can still be read.
- **The rule for a withdrawal that was never a stop already exists.** Withdrawing a consent that was never granted sets
  no marker (`REQ-CONSENT-04` (d)), because "marking a never-granted withdrawal would bar an L2 participant from studies
  they still consent to".
- **Today a withdrawal outranks later ticks too.** `ConsentEngine.covers` refuses any study while the withdrawal stands,
  including one covered by a category ticked after it. Only granting L3 again lifts it (`REQ-CONSENT-04` (f)). So "the
  categories ticked in the same commit" cannot be exempted under (e) as it is written.

### 2.2 Q2: what is kept after a decision

- **Invitations.** `pendingInvitations` keeps every invitation, open or closed. Each keeps:
  - the study id and title;
  - its categories and the elements approved;
  - the descriptor hash, k and the date rounding;
  - the posture;
  - the day received, the expiry day and the decision.
  Nothing removes a closed one.
- **Expansion requests.** `expansionRequests` keeps every clinician request to widen a grant, with its decision. Nothing
  removes a decided one.
- **What still reads a closed invitation:**
  - `hasDecided(studyId)`, so that a decided study is never presented again. It reads the study id and whether the
    invitation is closed;
  - `categoriesOf(studyId)`, while a participation in that study is active, so that a participation the person's consent
    no longer covers is stopped. It reads the categories.
  The dashboard shows only open invitations and pending requests (`ConsentDashboardScreen.kt`).
- **Why no period was set.** A period such as "N days after the decision" would be a number with no derivation
  (`CLAUDE.md` §18, §19).
- **What was already fixed under point (3).** Turning L1 off now blanks the contact method in every quarantined record
  (`REQ-CONSENT-23` (c)). Two cases are not scrubbed:
  - a record so damaged that its `contactMethod` key cannot be read;
  - the tail of a free-text method from before `REQ-CONSENT-23` that holds a quotation mark.
  Neither is asked here.

### 2.3 How much is live

- No unit has shipped.
- No [study descriptor](../GLOSSARY.md#study-descriptor) can be admitted: the only verifier refuses everything (`OI-CONSENT-07`).
- No clinician request can arrive: the only channel refuses everything (`OI-CONSENT-05`).

So no device holds a closed invitation or a decided expansion today.

## 3. Questions

**Q1. Is a commit made while the record is unreadable, with L3 off and categories ticked, "saying stop" to blanket
consent?**

- **A. No: it is a fresh choice of categories (as built; recommended).**
  - The commit records what it shows: blanket consent is not given now, and these categories are.
  - Research analytics and the portal token are still removed, since a removal costs the person nothing they cannot turn
    on again.
  - No withdrawal is recorded, because the device cannot show that L3 was ever on. Recording one would bar the categories
    just chosen, the harm `REQ-CONSENT-04` (d) already refuses.
  - **Cost:** if the record did hold L3, nothing records that blanket consent ended. In practice that changes no flow: L3
    is off and the teardown has run. What is lost is the record, and the mark a migration would carry.
- **B. Yes: record the blanket withdrawal, and change `REQ-CONSENT-04` (e) so that it does not bar the categories
  committed with it.**
  - The commit records the day and the mark, as the commit with no category does.
  - (e) would then have to outrank only the ticks that came before the withdrawal, never a category the person ticks in
    the same commit or later. The store would keep, per category, the mark of its last tick, to compare with the
    withdrawal's mark, and the migration merge would carry it.
  - **Cost:**
    - a model change: new fields in the consent record, which are UHDR-class like the withdrawal marks;
    - a rule that changes more than this case. Today a person who withdrew L3 and later ticks a category is still barred
      until they grant L3 again. Under B that category admits studies.
  - That wider change may be right, since a fresh tick is a fresh decision, but it is a decision about every withdrawal,
    not only the quarantine. A narrower B that exempts only the same commit's ticks would let a tick made in that commit
    count where a tick made a day later does not, which is hard to explain to anyone. **Not recommended.**

**Q2. Do you agree to the retention proposal for closed invitations and decided expansions?**

- **The proposal, as the open item states it.** It needs no number.
  - **(i) Invitations.** Once an invitation is closed, its descriptor has expired (`notExpired` already refuses it
    again), and no active participation needs its categories (`ConsentStore.categoriesOf`), it is reduced to the study id,
    the posture, the decision and its day. That is all `hasDecided` reads.
  - **(ii) Expansions.** A decided expansion is kept while its grant is held, as the grant's audit record.
- **One point to confirm under (ii).** Since `REQ-CONSENT-26`, a revoked grant is kept as an inactive record, so the
  person keeps the record of who had access. The sender reads "while its grant is held" as "while the grant's record is
  kept, active or revoked", since the expansion is part of that grant's history. If you mean "while the grant is in
  force", a revoked grant's record would show its widening without the request that widened it.
- **What the reduced invitation still says.** That this person was offered study X, in which posture, and what they
  decided and when. That is [UHDR](../GLOSSARY.md#uhdr), and it stays in the sealed consent store. The title, the categories, the elements and
  the floors go.
- **The alternatives.**
  - **Keep everything (today).** Every detail of every study a person was offered stays on the device for good.
  - **Delete a closed invitation outright.** The study could then be presented again, which `hasDecided` exists to
    prevent: a device that re-presented a study the person withdrew from would be forgetting their answer (`CLAUDE.md`
    §5.3, §6.3).
  - **A period.** It needs a number with no derivation (`CLAUDE.md` §18).

## 4. Recommendation

- **Q1: A.**
  - The device cannot know that L3 was on, and the only positive act in the commit is the categories.
  - `REQ-CONSENT-04` (d) already refuses to record a stop the device cannot show was one, when doing so would bar
    categories the person consents to.
  - The flows a stop would end are already ended.
  - If you want later ticks to count after a withdrawal in general, that is a ruling worth making on its own terms, and B
    would follow from it.
- **Q2: agree, with "held" read as "while the grant's record is kept, active or revoked".** It keeps the one fact the
  device must not forget (that the person answered), drops what no reader needs, and sets no number.

## 5. What follows a ruling (not started)

1. **Q1.**
   - **Under A:** `REQ-CONSENT-20` (c) already states the behaviour, and the ruling is cited there. Point (2) is then
     closed.
   - **Under B:** `REQ-CONSENT-04` (e) and (f) rewritten, the per-category tick marks added to the record and to the
     migration merge (`SWR-MG-04`), and tests.
2. **Q2.**
   - A row in `docs/reference/consent-engine.md` beside `REQ-CONSENT-20` and `REQ-CONSENT-26`. *What fails without it:* the
     device keeps, for good, the detail of every study a person was offered.
   - The reduction in `ConsentStore`.
   - Tests with `@verifies` tags; `:core:jvmTest`.
3. **Records.** An entry in the decisions log through the fragment's `## LOG`. `OI-PRIV-64` closes when Q1 and Q2 are
   built or ruled acceptable.

## 6. What I need back

- An option for Q1.
- Agreement to Q2, or the change you want, and how to read "held" in (ii).
- A sentence of rationale for each, for the requirement rows.
- Anything that would reopen either. For example: a quarantine that can show L3 was on, or a reader found that needs a
  closed invitation's categories.
- Your name, role and the date.

The sender assumes neither answer. Nothing in the repository records a withdrawal for such a commit, or reduces a closed
invitation, until the answer is recorded in `docs/status/completed-decisions.md`.
