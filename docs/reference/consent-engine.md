# Consent engine — screen rationale, POA workflow, research portal

> Relocated from CLAUDE.md §6.2 (the §6.2.1–§6.2.5 rationale, POA workflow and vulnerable-population
> disclosure) and §6.3 (Rev 40) to slim the always-loaded core. Content is verbatim; section numbers
> are unchanged. CLAUDE.md §6 keeps the two consent subjects (§6.0), the L1–L4 / S1–S2 map and the
> binding invariants — including that Select-all does not enable blanket consent and that the
> analytics teardown fires on a true→false transition at the store ingestion point.
>
> **Read this file when:** implementing or reviewing consent [UI](../GLOSSARY.md#ui) on either platform, changing
> `ConsentStore`, working on the research portal, or answering *why* the screens are shaped this
> way. `scripts/check-consent-reachability.ts` guards the defect §6.2.5 was written against.
>
> The clinician use-case subscription tiers (§6.1) are in `docs/reference/commercial-model.md`.

### 6.0 Two consent subjects — the warranty owner's data (detail)

> Relocated verbatim from CLAUDE.md §6.0 (2026-12-09) to slim the always-loaded core. CLAUDE.md §6.0 keeps
> the subject table, the independence of the two gates, per-helmet owner consent, the rule that the owner's data has
> its own store and opens only at the owner's login, and per-person sealed state. The requirements are `REQ-SHDR-10`
> (`docs/np_app_presence_001.md`, `docs/np_sw_001.md`) and `REQ-SW03-47`.

- **The warranty owner's data has its own store and never travels with a user's** ([the principal](../GLOSSARY.md#the-principal),
  2026-11-20; `REQ-SHDR-10`). Helmet health data, the owner's consents and the study enrolment are
  not related to users. Backup, restore and transfer of the owner's data are independent of any
  user's: another place, another device, another schedule. The two may share a medium and are
  never commingled. The app has one warranty-owner page for everything collected from the owner,
  consents included, and it is the first page when a new helmet is registered. **Built:** the
  store, the kind of bundle that carries it (`REQ-SHDR-10` (p)), the owner's recovery code
  (`REQ-SHDR-10` (q)), and the runs that write and restore the bundle (`REQ-SHDR-10` (s)) with
  their screens (`REQ-SHDR-10` (t)), and the owner's automatic backup, on a schedule of its own
  (`REQ-SHDR-10` (u)). **Not built:** a helmet identity that survives a change of phone
  (`OI-PRIV-20`).
- **A user's move has no effect on the warranty owner's data** (the principal, 2026-11-30,
  `OI-PRIV-63`; `REQ-SHDR-10` (e) to (k)). It is sealed under the owner's own key, in no user
  tier; only an erase or the owner's own move removes it. The owner's move carries all of it; a
  user's move carries only that user's. An owner who is also a user may move both at once, and the
  owner may move any subset of the device's users, all included (a family), without them present.
- **The owner's records open only when the owner logs in** (the principal, 2026-12-01). The
  login is the [presence gate](../GLOSSARY.md#presence-gate), the same for owners and users, and one login opens every role its
  person holds. The first party at the gate with a helmet is its warranty owner by default and may
  decline; until someone accepts, each new party is offered the role. **One exception:** if the
  owner consented in the past, [SHDR](../GLOSSARY.md#shdr) uploads on connection with the owner absent (the principal,
  2026-12-01). **Built:** the owner's key, the records closed while the gate is locked, and the
  upload's exception. **Not built:** the owner's move, moving some
  users out of several, and telling parties apart at the gate (`OI-PRIV-20`, `OI-PRIV-59`,
  `OI-PRIV-89`).
- **The owner role is held by a profile** (the user, 2026-12-09, `OI-PRIV-89`; `REQ-SW03-48`,
  `REQ-SHDR-10` (n)). A profile may hold it with or without the user role. A company's profile holds
  the owner role only: any agent of the company with the warranty owner credentials opens it and
  acts for the owner, and it is never a user of the helmet. The helmet's admin pairing names the
  install, and the install's role record names the profile, so a patient's phone is never offered a
  clinic's helmet. A hand-over within the install carries every owner decision; giving the role up
  ends that helmet's custody. The owner's records move to a key wrapped under the holder's own
  credential and recovery code, with only the upload's fields under a key the device releases.
  **Built (2026-12-10):** the owner's records are two values, the consent the upload opens and the
  owner's other decisions, which the upload's view never opens (`REQ-SHDR-10` (l)); and the role
  record with its offer, decline, take-up, hand-over and give-up rules, in the shared core
  (`OwnerRoleRecord`). **Built (2026-12-26):** a person says on the owner's page that they own the
  helmet; the page then opens for their profile only; and they hand the role to another person on
  the install, who accepts when their own profile opens and makes a code and a backup of their own
  (`REQ-SW03-48` (h)). Opening a profile is a selection until each has a login. **Not built:** the
  offer at a profile's login and a screen for giving the role up (no login per profile yet,
  `REQ-SW03-47`), reading and removing the helmet's admin pairing (`OI-SIMFW-71`), and
  the owner key with its two wraps (`OI-PRIV-89` (3), `OI-EMMC2-02`).
- **An install holds several people, each with their own sealed state** (the user, 2026-12-09,
  `OI-PRIV-59`; `REQ-SW03-47`). Consent, treatment consent, the biometric release and the history
  are per person, under a key only that person's login opens (the device credential for one
  person, a passphrase for each other), so neither a clinic's operator nor the warranty owner reads
  them. A recovery code made with each profile lets the owner move it sealed. **Built:** each
  person's state kept per profile and read for the open profile only, nothing kept with no profile
  open, and the upgrade from one state per install (`REQ-SW03-47` (a), (b), (f)). **Not built:** the
  key per profile, its login and the recovery code ((c) to (e)); until then opening a profile is a
  selection.

### 6.2 A priori research consent — rationale and workflows (detail)

**The four layers in full.** CLAUDE.md §6.2 carries the screen map and the binding invariants; the
complete per-layer table — including the L3 irreversibility notice as it is displayed — is here.

| Layer | Question | If yes | If no | Brand ambassador mechanism |
|-------|----------|--------|-------|--------------------------|
| L1 — Contact consent *(S1)* | Can we reach you about future research opportunities? | Provide contact method + frequency limit. POA holders upload POA (human review, 3 business days, jurisdiction-flagged, annual re-verification) | No contact. All features unchanged. | Being asked creates perceived agency → trust baseline |
| L2 — Category consent *(S2)* | Which research areas? (9 categories: AD/dementia, Depression, [PTSD](../GLOSSARY.md#ptsd), [TBI](../GLOSSARY.md#tbi), Sleep, Attention, Parkinson's, Healthy ageing, Visual health) | Per-project contact for selected categories only. Each project is a fresh decision. **A Select-all affordance sets all nine; it does NOT enable L3** — see the auto-enable decision below. | Not contacted for that category. | Personal category choice deepens engagement |
| L3 — Blanket consent *(S2)* | Pre-approve all NeurOne-reviewed research? | Data included in all studies. **Still receives per-study engagement notifications** (not consent requests — maintains engagement, can opt out per-study). anonymization: k≥10, no IDs, no sub-weekly timestamps. **Irreversibility notice displayed whenever this layer's control is on:** "Once your anonymized data has been included in a published study, it cannot be individually withdrawn from that dataset. However, because [NeurOne](../GLOSSARY.md#neurone) anonymises your data fresh from your device for each study, withdrawing consent immediately and permanently stops any further data flowing to any future dataset — including data from sessions that occurred before your withdrawal." | Per-category and per-project process applies. | Blanket patients kept engaged — not taken for granted |
| L4 — Results + community *(S1)* | Hear study results? Join suggestion portal? | Plain-language results notification per study (including null results) + paper link + "suggest next steps" link. Access to suggestion/voting/pledge portal. | No results contact, no portal. | Results notification is the highest-value brand moment |



#### 6.2.1 Why L1 and L4 share a screen

L1 and L4 were always the same question. L1 asks *may we contact you*; L4 asks *what about*. A
contact method is the shared precondition for all three delivery paths — per-study invitations
(L1+L2), per-study engagement notifications (L3), and results notifications (L4). Asking for
permission on one screen and topics on another was two screens for one decision. No consent
axis is merged here; only a contact method and the topics it is used for.

#### 6.2.2 Why L2 and L3 share a screen but not a control (locked)

**Selecting all nine L2 categories is NOT equivalent to L3 blanket consent.** They are
orthogonal axes:

- **L2 is scope** — which research areas.
- **L3 is posture** — ask-me-each-time versus pre-approved.

L2-all-categories means *"ask me about everything."* L3 means *"stop asking me."* The position
"everything, but ask me" is real — arguably the most engaged position a user can hold — and is
expressible only while both axes survive.

S2 therefore carries **two controls**: the nine category checkboxes with a Select-all
affordance, and a separately labelled blanket toggle. One step; both axes intact; both
withdrawal semantics distinct.

**What a full collapse would have cost, had it been adopted:** the "everything, but ask me"
position becomes unexpressible; L2's *each project is a fresh decision* property is destroyed
for any user wanting broad scope; and the two withdrawal semantics fuse. Category withdrawal
does not tear down research analytics and blanket withdrawal does (§6.0), so a single control
means a single withdrawal — either every category withdrawal starts tearing down analytics, or
blanket withdrawal stops. The latter is exactly the regression caught in review on 2026-06-16.

#### 6.2.3 Select-all does NOT auto-enable the blanket toggle (locked)

Ticking nine boxes expresses breadth of *interest*; the blanket toggle surrenders the *right to
be consulted*. Inferring the second from the first attributes to the user a decision they did
not make. Auto-enabling also fails silently in both directions and asymmetrically: a user
auto-escalated to blanket stops receiving consent requests they wanted, with no event to
notice, and if they later switch it off they get a research-analytics teardown they never asked
for. Per the conservative-claim rule, the option that asserts least and preserves the ability to
be asked wins.

The usability objection — that only a privacy engineer perceives the distinction — is answered
with **copy, not state**: enabling Select all surfaces an inline note ("You'll still be asked
before each individual study. To stop being asked, turn on the setting below"), and the blanket
toggle's label states what it changes in plain words rather than naming a tier.

#### 6.2.4 Presenting L4 first without it becoming an inducement

L4 offers results notification and the suggestion portal; both presuppose participation, so
showing them first risks reading as *here is what you get, now consent*. The framing follows the
precedent in `docs/np_mod_id_001.md` §7.5, where reciprocity is described as an honest exchange
rather than a bolt-on incentive, and §7.5.2's non-coercion invariant. Three binding copy rules:

1. **Conditional framing.** S1 says *"if your data ever contributes to a study."* The benefit is
   contingent on a decision the user has not yet been asked to make; a conditional cannot induce
   satisfaction of its own condition.
2. **The exchange is symmetric and stated as such.** A study that uses your data and never tells
   you what it found has taken something and returned nothing. Results notification is the other
   half of one transaction, not a reward for completing the first half. **Null results are named
   explicitly** — that is what separates a genuine exchange from marketing.
3. **Non-coercion, stated on the screen.** Opting into results or the portal grants **no** data
   access, and declining costs nothing. The reciprocity buys information, never participation.

#### 6.2.5 Fewer steps to grant must not mean coarser withdrawal (locked)

Withdrawal remains at study, category, and blanket granularity, with the §6.0 scoping rules
unchanged. Because S2 commits both L2 and L3 together, the blanket→analytics teardown is
enforced at the **store ingestion point** (`updateResearchConsent`) on a true→false *transition*
of blanket consent, not only in the explicitly-named `withdrawBlanketResearchConsent()`.
Guarding the transition rather than the value is what keeps a category-only edit from triggering
teardown — the same regression inverted.

**POA workflow:** POA holder uploads executed healthcare POA → human review 3 business days → jurisdiction flagging → scope limitation noted → annual re-verification. If patient regains capacity, all proxy consent decisions presented for ratification or revocation. Research contact goes to POA holder only.

**Vulnerable population disclosure:** At per-project consent time, explicitly state: "Once your anonymized data is included in a study, individual withdrawal is not possible from that dataset — this is a fundamental property of k-anonymized aggregate data and is required by [Common Rule](../GLOSSARY.md#common-rule) ([45 CFR 46](../GLOSSARY.md#45-cfr-46)). However, because NeurOne anonymises your data fresh from your device for each new study, withdrawing consent immediately and permanently prevents any further data from flowing to any future dataset — including data from sessions that occurred before your withdrawal. Your historical sessions remain on your device under your sole control."

### 6.3 Research suggestion portal (three functions)

> **Delivery (the principal, 2026-11-21, `OI-PRIV-68`):** a study request is published to every subscribed device and nothing at the server is filtered by topic, category or consent. A device subscribes only while it is current for at least one of its users; the device compares each such user's consents with the request on the device (`ConsentEngine.admit()`). The subscription carries no consent. One current device per person, the last registered. See `data-architecture-detail.md` §5.3 step 1a.

1. **Patient research agenda:** Patients submit study ideas in plain language, community votes ("interested"), comments, expresses participation intent. Top suggestions visible to researcher community.

2. **Pre-identified subject pool:** "Would participate" intent flag creates pre-screened, device-familiar, motivated cohort. Researcher portal shows the **willing participant count per suggestion and nothing else about the people** (the principal, 2026-11-21, `OI-PRIV-71`): no geographic distribution and no device usage profile, which would describe the people who said they would take part. Solves researchers' hardest problem (recruitment = 40–60% of trial cost) before grant is written.

3. **Crowdfunding catalyst:** Pledges ($10–$100+) are intent, not charges. When researcher confirms pilot feasibility, formal campaign activates. Escrow held until target met; refunded if not. Released to institution research account. NeurOne contribution matching for strategic studies. Pilot data (even n=20–30) supports [NIH](../GLOSSARY.md#nih) [SBIR](../GLOSSARY.md#sbir)/R21 application. Funders receive results notification + paper acknowledgement as "NeurOne Patient Research Fund contributors."

**Per-project contact workflow:**
1. NeurOne reviews study (use case library, minimum necessary data, [IRB](../GLOSSARY.md#irb) verification)
2. Eligible patient list generated by device ID + contact prefs only (no [UHDR](../GLOSSARY.md#uhdr))
3. personalized invitation from NeurOne (not researcher) — personal tone, specific about study, explicit about what researchers CAN and CANNOT see
4. Patient decision: Yes / No / Ask a question (secure message to NeurOne liaison, 2 business day response). Invitation includes irreversibility notice: data already included in published studies cannot be individually removed; consent withdrawal blocks all future data flows from any time period.
5. Results notification closes loop for all who opted in (including null results). Users who later withdrew consent still receive results for studies they previously participated in — notification only, no new data.
6. Consent withdrawal effect: device immediately stops processing [study descriptors](../GLOSSARY.md#study-descriptor); no further extracts generated or transmitted, for any data period including historical sessions.

**Device-side ingestion gate (added 2026-09-10, closes `OI-CONSENT-03`).** Steps 1–3 above are
NeurOne's; the device does not take them on trust. What crosses onto the device is the **signed
study descriptor** of §5.3 step 1 — study ID, title, categories, requested UHDR elements, `k`,
date-rounding interval, signature — and the invitation the user reads is *derived* from it here,
after the signature verifies. It used to be the other way round: `ConsentStore.addInvitation()` took
a finished invitation, "what they CANNOT see" prose and irreversibility notice included, from
whatever called it.

`ConsentEngine.admit()` decides whether a descriptor may become something the user sees. **The order
is load-bearing**, and each step traces to a locked line:

| # | Check | Refusal | Source |
|---|-------|---------|--------|
| 1 | Signature verifies | `verifierUnavailable` · `signatureInvalid` | §5.3 step 1. First, so nothing an unverified descriptor *claims* reaches a later step |
| 2 | `k ≥ 10` and date rounding `≥ 7` days | `anonymisationBelowFloor` | §5.3. The device is the only place these can be enforced, because §5.3 puts the anonymisation on the device — a study below the floor is not one a user may be *asked* about |
| 2′ | The descriptor's expiry is a day, is not before its issue day, and has not passed | `descriptorExpired` | §5.3 (CLAUDE.md Rev 82). The issuer signs how long the descriptor stands; the expiry day is the last day. An invitation made from it cannot be accepted after that day either |
| 2a | No requested element is one no extract may carry (`ConsentEngine.ELEMENTS_NO_EXTRACT_MAY_CARRY`: [EEG](../GLOSSARY.md#eeg) waveforms, [PPG](../GLOSSARY.md#ppg) optical signal, [HRV](../GLOSSARY.md#hrv) time series, eye-state log, closed-loop adaptation events) | `requestsElementNoExtractMayCarry` | §5.3. [k-anonymity](../GLOSSARY.md#k-anonymity) groups records that share their quasi-identifiers, and a recorded signal is one the person alone has, so no declared `k` makes it anonymous. The three recorded signals are handled alike (the principal, 2026-11-18). The eye-state log and the closed-loop events are per-session series derived from the person's EEG, and `NP-FW-ANON-001` §3.2 prohibits them, so the app refuses what the anonymisation engine would (2026-12-01, `OI-CONSENT-07` (a)). A property of the study, like step 2 (`OI-PRIV-06` point 5) |
| 2b | The stored consent record is readable, or the person has decided again since it was not | `consentRecordUnreadable` | §6.0. An unreadable record reads as defaults, which is "never asked"; the person may have said stop (`REQ-CONSENT-20`) |
| 3a | Blanket consent not withdrawn | `researchConsentWithdrawn` | §6.0 — *withdrawal stops **ALL** research data flows*. Ahead of 3b because a withdrawn user usually still passes it: withdrawal does not un-tick the nine L2 categories |
| 3b | Any research consent at all | `noResearchConsent` | §6.0 |
| 4 | L1 contact consent | `noContactConsent` | §6.2.1 — a contact method is the precondition for **all three** delivery paths, so it gates the engagement notification too |
| 5 | Study not already answered, joined or withdrawn from | `studyAlreadyDecided` | §5.3, §6.3 step 6. Re-presenting a study is the device forgetting an answer the user gave |
| 6 | L3 on → engagement notification; else an L2 category must match | `categoryNotConsented` | §6.2.2 |

**Suppression is not a descriptor field, so the gate has nothing to check for it** (the principal,
2026-11-19; CLAUDE.md Rev 82). The rule is the device's and is the same for every study: a record
whose group is smaller than `k` is dropped, not sent (`REQ-CONSENT-13` e, built with the extractor,
`OI-CONSENT-07`). The descriptor's lifetime is a field: the issuer signs an expiry day, because a
maximum age chosen on the device would be a number with no derivation (CLAUDE.md §18).

**Step 3a is the second place a boolean could not hold a decision.** `blanketConsentGranted ==
false` describes a user who never turned L3 on *and* a user who turned it off, and §6.0 treats
those differently: the second stopped everything. Withdrawal deliberately does not clear the L2
categories — destroying a stored preference is its own decision, and not this one — so without a
separate marker those nine stale checkboxes go on admitting studies as consent requests, which is
the flow §6.0 says stops. `ResearchConsentState.blanketConsentWithdrawnAt` records the true→false
transition. Three properties of it are load-bearing:

- **The store sets it, never a screen.** The consent UI commits a whole `ResearchConsentState` and
  cannot see a transition; a screen able to write this field could erase the record of the user
  having said stop by committing a stale snapshot.
- **It is guarded on the transition, not the value** — the same shape as §6.2.5's analytics
  teardown, and for the same reason. Withdrawing consent that was never granted stops nothing, and
  marking it would silently bar an L2 participant from studies they still consent to.
- **Re-granting L3 clears the condition, not the record.** `blanketConsentWithdrawn` is
  `blanketConsentWithdrawnAt != nil && !blanketConsentGranted`, so a fresh grant resumes admission
  while the withdrawal stays in the history.

The dashboards render three postures rather than two for the same reason: telling a withdrawn user
*"you are asked about each study"* while the gate refuses every study they are sent is the one
reading that is plainly false.

**Step 6 is why this needed a data-model change and not wiring.** L3 users "still receive per-study
*engagement* notifications, **not consent requests**" (§6.2), so one study reaches an L2 and an L3
user as two different objects whose **defaults on silence are opposite**: an unanswered consent
request means *not participating*; an unread engagement notification means *participating*, because
L3 already answered. `StudyInvitation.Posture` carries which. An engagement notification records
participation at ingestion, cannot be "accepted", and its decline is a withdrawal — §6.2's *can opt
out per-study*, routed through the same `withdrawFromStudy` the dashboard already uses.

**A withdrawal reaches the participations it stops** *(added 2026-11-16, `OI-PRIV-06` point 1,
`REQ-CONSENT-19`)*. The gate above decides what may *start*. A withdrawal used to change the consent
state and leave `studyParticipations` alone, so a study joined under blanket consent stayed
`isActive` after blanket consent was withdrawn, and anything that sends extracts for active
participations would have kept sending, against §5.3. The store now holds one invariant: **a
participation is active only while `ConsentEngine.covers` holds for it** (blanket consent is on, or
one of the study's categories is consented, and blanket consent is not withdrawn). It is re-established
after every change to the research consent, on a restored withdrawal, and when the store is read.

- Blanket withdrawal stops every participation. A category withdrawal stops the studies left with no
  consented category and no others. A study whose categories are not on record is covered by blanket
  consent alone.
- **Only `withdrawnAtDay` is written.** The study is not added to `studyWithdrawals`: that is the
  list of studies the person named, it bars a study for good, and it travels in a migration. A
  person who withdrew blanket consent said stop to everything, not to that study by name, and
  consenting again is a fresh decision.
- **A consent request cannot be accepted after the consent it arrived under was withdrawn.** It
  stays open, the dashboard stops offering it, and it is answerable again if the person consents
  again. An engagement notification for a stopped study is closed, because it tells the person they
  are in a study they are no longer in.

**A stored record that cannot be read** *(added 2026-11-16, `OI-PRIV-06` point 3,
`REQ-CONSENT-20`)*. A record that failed to decode used to fall back to defaults, and the next save
wrote the defaults over it: "said stop" became "never asked". The text is now kept as found under
`np.consent.quarantine`, written before any save can replace the record. For the records admission
depends on (research consent, study withdrawals, participations, invitations, and the quarantine
list itself) nothing is admitted or accepted, and no participation is stopped or started, until the
person commits a research-consent decision. That decision is then the record; the text stays. Saying
stop in that state is recorded as a withdrawal, because the device cannot know consent was never
granted. An unreadable clinician record is kept the same way and needs no block: it reads as no
grants, which gives a clinician nothing.

**What the invitation may say.** `cannotLearn` is the complement of the approved element set,
computed on-device — step 3 requires the invitation to be explicit about what researchers cannot
see, and taking that half as prose from the party asking for access lets that party write it and
lets it drift from the first half. The irreversibility notice is the §6.2 copy from a locale key.
`studyTitle` is the one field that stays server-supplied text: it names a specific study the way a
part number names a part (CLAUDE.md §17).

**Step 4's third response exists** — `askQuestionAboutInvitation()` leaves the invitation open,
because asking is not deciding, the rule §6.1's `askQuestionAboutExpansion` already held.

**What is not built:** the transport. No descriptor fetch, no signing key, no outbound channel for
the question (`OI-CONSENT-07`). The inbound end is nevertheless **closed by default**, not merely
uncalled: `StudyDescriptorVerifier`'s only implementation refuses everything, so a transport cannot
be wired up without also supplying §5.3's signature check.

---

---

### 6.4 Requirements

*(Added 2026-10-11.)* Each row states a rule CLAUDE.md §5, §6 or this file already makes binding; the ID only makes
it citable, and adds nothing to what the rule requires. A test names the row it verifies with
`@verifies REQ-CONSENT-NN` (`scripts/req-trace.ts`). Where a row lists (a), (b), (c), a test claims a part
with `@verifies REQ-CONSENT-NN#b`. Every row binds both platforms.

| ID | Requirement | What fails if it is not met | Traced to | Verification |
|---|---|---|---|---|
| **`REQ-CONSENT-01`** | **The two consent subjects are independent.** (a) `SHDRUploader` has no reference to `ConsentStore`. (b) Revoking either consent leaves the other as it was. (c) A clinic that registers a warranty has not consented for any patient; each patient on a clinic device has their own `ConsentStore` | A warranty owner's registration would stand in for a wearer's consent, or revoking research consent would silence device-health upload (or the reverse) | CLAUDE.md §6.0 | Test. (a) is a source property, checked on the uploader's source |
| **`REQ-CONSENT-02`** | **Withdrawal has the scope that was withdrawn.** (a) Withdrawing a study or a category stops only that flow and does not tear down research analytics. (b) Withdrawing blanket consent (L3) stops all research flows and tears down research analytics | If category withdrawal tore analytics down, every edit of a category would; if blanket withdrawal did not, "stop" would leave research analytics running | CLAUDE.md §6.0, §6.2; this file §6.2.2, §6.2.5 | Test |
| **`REQ-CONSENT-03`** | **The analytics teardown fires on the true→false transition of blanket consent, at `updateResearchConsent`.** (a) A commit that turns blanket consent off tears analytics down. (b) A category-only edit does not. (c) A commit that leaves blanket consent on does not | S2 commits L2 and L3 together, so a guard on the value fires on every category edit, and a guard only in `withdrawBlanketResearchConsent()` is bypassed by the commit path. That was the regression caught in review on 2026-06-16 | CLAUDE.md §6.2; this file §6.2.5; `scripts/check-consent-reachability.ts` | Test, plus the reachability gate |
| **`REQ-CONSENT-04`** | **"Never asked" and "said stop" stay distinguishable, and the store alone records the second.** (a) `blanketConsentWithdrawnAt` is set by the store on a true→false transition, never by a screen. (b) A category-only edit does not set it. (c) A stale commit cannot clear it. (d) Withdrawing consent that was never granted does not set it. (e) While withdrawn it outranks the stale L2 ticks: studies those categories would admit are refused. (f) Re-granting L3 resumes admission and keeps the record | A boolean cannot tell a user who never turned L3 on from one who turned it off. Without the marker, nine stale L2 ticks keep admitting studies as consent requests after the user said stop; a screen able to write it could erase the record by committing a stale snapshot; marking a never-granted withdrawal would bar an L2 participant from studies they still consent to | CLAUDE.md §6.0; this file §6.3 (device-side ingestion gate) | Test |
| **`REQ-CONSENT-05`** | **L2 is scope and L3 is posture, and they stay separate.** (a) Select-all sets all nine L2 categories and never enables L3. (b) "Everything, but ask me" (all nine categories, no blanket) is representable. (c) Blanket consent with no category is representable. (d) All four layers are independently settable | Ticking nine boxes expresses breadth of interest; the toggle surrenders the right to be consulted. Inferring the second from the first attributes to the user a decision they did not make, and fails silently in both directions | CLAUDE.md §6.2; this file §6.2.2, §6.2.3 | Test |
| **`REQ-CONSENT-06`** | **Onboarding is two screens whose controls follow the layers.** S1 carries L4 and L1; S2 carries L2 and L3. S2 has two controls, the category checkboxes with Select-all and a separately labelled blanket toggle | A single control means a single withdrawal: either every category withdrawal starts tearing analytics down, or blanket withdrawal stops | CLAUDE.md §6.2; this file §6.2.1, §6.2.2 | Test of the step count; inspection of the screen composition |
| **`REQ-CONSENT-07`** | **L3 carries an irreversibility notice whenever it is on, and per-project consent repeats it for vulnerable populations.** The notice is the §6.2 copy from a locale key | A user who grants blanket consent without being told that already-included anonymized data cannot be individually removed has not given informed consent (45 CFR 46) | CLAUDE.md §6.2; this file §6.2, vulnerable population disclosure | Test that the notice is present; inspection of the copy |
| **`REQ-CONSENT-08`** | **Presenting L4 first is not an inducement.** (a) S1 uses conditional framing ("if your data ever contributes to a study"). (b) Null results are named explicitly. (c) The screen states that opting into results or the portal grants no data access and that declining costs nothing | "Here is what you get, now consent" reads as a reward for consenting; a conditional cannot induce satisfaction of its own condition | CLAUDE.md §6.2; this file §6.2.4; `docs/np_mod_id_001.md` §7.5.2 | Inspection of the S1 copy in `locales/` |
| **`REQ-CONSENT-09`** | **The device does not trust the server: `ConsentEngine.admit()` checks a signed study descriptor in a fixed order, and a failure stops the study.** (a) The signature verifies first, so nothing an unverified descriptor claims reaches a later step. (b) `k` ≥ 10 and date rounding ≥ 7 days. (c) Blanket consent has not been withdrawn. (d) The user has some research consent. (e) L1 contact consent is on, for both delivery paths. (f) The study is not already answered, joined or withdrawn from. (g) With L3 on the study is an engagement notification, otherwise an L2 category must match. (h) No element the study requests is one no extract may carry: a recorded signal (EEG waveforms, PPG optical signal, HRV time series, handled alike) cannot be made k-anonymous, whatever `k` the descriptor declares, and neither can a per-session series derived from the person's EEG (the eye-state log and the closed-loop adaptation events, which `NP-FW-ANON-001` §3.2 also prohibits; `OI-CONSENT-07` (a)) (checked after (b)). (i) The descriptor's signed expiry is a day, is not before its issue day and has not passed; an invitation made from it cannot be accepted after that day (checked after (b), before (h)) | A forged or unverified descriptor shows the user an invitation derived from claims nobody checked; a study below the anonymization floor is not one a user may be asked about, and the device is the only place the floor can be enforced; re-presenting a study is the device forgetting an answer | CLAUDE.md §5.3, §6.3; this file §6.3 (device-side ingestion gate) | Test |
| **`REQ-CONSENT-10`** | **The descriptor's signature covers what the user is shown, and the gate is closed by default.** (a) Altering any covered field makes verification fail. (b) A descriptor signed by another key is rejected. (c) An absent or unusable key yields no verifier, and with no verifier every descriptor is refused. (d) The canonical form is one byte sequence per descriptor, independent of element order and unable to be forged by a separator inside the title | A signature that leaves a field uncovered lets the party asking for access change it; a transport wired up without the signature check must not admit anything (`OI-CONSENT-07`) | CLAUDE.md §5.3, §6.3; this file §6.3 | Test |
| **`REQ-CONSENT-11`** | **A consent request and an engagement notification are different objects.** (a) An unanswered consent request means not participating; an unread engagement notification means participating. (b) An engagement notification records participation at ingestion and cannot be accepted. (c) Declining one is a withdrawal, routed through `withdrawFromStudy` and recorded on the invitation as a withdrawal, not a decline; so is a stop that a consent withdrawal causes (`OI-PRIV-64`). (d) Asking a question about an invitation leaves it open | Silence means opposite things in each: one posture handled as the other makes an L3 user's opt-out a decline, or an L2 user a participant | CLAUDE.md §6.2; this file §6.3 | Test |
| **`REQ-CONSENT-12`** | **What an invitation says a researcher cannot see is computed on-device as the complement of what the descriptor asked for.** It is never taken as prose from the party asking | The party asking for access would write the half of the invitation that limits it, and it would drift from the half that requests it | CLAUDE.md §6.3; this file §6.3 | Test |
| **`REQ-CONSENT-13`** | **Withdrawal permanently blocks future extracts for every data period, including sessions that predate it.** (a) After blanket withdrawal the device stops processing study descriptors, whatever their issue date, categories or elements. (b) After withdrawing from a study, that study is never processed again. (c) No further extract is generated or transmitted, for any data period. (d) Results notifications for studies already joined continue and carry no new data. (e) Suppression is the device's fixed rule, the same for every study: a record whose group is smaller than `k` is dropped, not sent. **Partly built:** the admission gate (a, b) exists; extract generation, transmission, results notifications and suppression (c, d, e) do not (`OI-CONSENT-07`) | Withdrawing would stop only future sessions and leave history flowing, which the irreversibility notice promises does not happen | CLAUDE.md §5.3; this file §6.3 (per-project contact workflow, step 6) | Test |
| **`REQ-CONSENT-14`** | **The research analytics gate is closed unless research consent was accepted.** An absent or false consent key, an onboarding screen having been shown, and skipping onboarding all leave it closed; with it closed the analytics backend is not called | Analytics that run before or without consent are research data flowing without research consent | CLAUDE.md §6.0, §6.2 | Test |
| **`REQ-CONSENT-15`** | **A clinician selects use cases, never data elements, and the system derives the minimum.** (a) The elements granted are the union of those the selected use cases need and never more. (b) A selection above the tier is clamped, never honoured. (c) The research tier yields no elements whatever is selected. (d) The user is given a plain-language statement of what the clinician can and cannot learn. (e) Every UHDR element is held by at least one non-research tier, so an element's recorded `minimumTier` is a tier that can really reach it; withholding an element from every tier is a ruling named in `withheldElements`, never a gap. (f) Widening a grant is derived the same way: it adds what the request's use cases need within the requested tier, less what the grant already reaches; a request that names no use case, names one the requested tier does not offer, or asks for a lower tier widens nothing. (g) A grant is recorded only when it is built from use cases its tier offers and every scope it carries reaches only elements those use cases need; the research tier carries no use case and no element | A clinician tier can be stated to reach an element no grant can deliver, so the table and what the user is told a clinician can learn disagree (`EYE_STATE_LOGS` reached no tier until 2026-10-07). Widening a grant built from one use case handed over the whole new tier, elements no use case needs included, and a request for the grant's own tier widened it to the rest of that tier (`NP-PRIV-ANALYSIS-007` M5). A grant built in code from a tier's element list is the clinician selecting data elements | CLAUDE.md §6.1; the tier derivation in `clinician-tiers.json` (a tier holds every element whose `minimumTier` ranks at or below it, less `withheldElements`); `OI-CONSENT-08`; `OI-PRIV-64` (f, g) | Test |
| **`REQ-CONSENT-16`** | **Retroactive and prospective access are always separate decisions.** A grant's reach in time is scoped by its own decision and is never derived from its tier. (a) The two decisions are recorded separately. (b) A forward-only grant leaves earlier sessions out of reach. (c) A grant with no recorded scope reaches no session earlier than the grant: nobody was asked the history question, so the answer that reaches least stands. *(Until 2026-11-18 this part read "a grant that predates the workflow keeps its tier meaning", prior data included. Nothing was deployed before the workflow, so no such grant exists: the principal, `OI-PRIV-06` point 6.)* | Granting access to the future would grant the past with it, or the reverse | CLAUDE.md §6.1 | Test |
| **`REQ-CONSENT-17`** | **A proxy consents only on verified authority, and the proxy's decisions stay revisable.** (a) A POA holder uploads the executed healthcare POA. (b) A human reviews it, within 3 business days. (c) The review flags the jurisdiction. (d) The review notes any limit on the POA's scope. (e) The POA is re-verified annually. (f) If the patient regains capacity, every proxy consent decision is presented to the patient for ratification or revocation. (g) Research contact goes to the POA holder only. **Not built:** nothing in the app implements this workflow | A proxy acting without verified authority consents for a patient who has not; a proxy decision the patient cannot revisit outlives the incapacity that justified it; contact reaching the patient as well as the proxy defeats the proxy arrangement | CLAUDE.md §6.2 (L1: "POA holders upload POA"); this file §6.2 (POA workflow). The 3-business-day and annual figures are the workflow's own: `UC-081` | Test, once built. Today no test exists and the row is expected to read untested |
| **`REQ-CONSENT-18`** | **Clinician access is time-limited.** (a) A grant is refused unless it carries an expiry that is a calendar day and has not passed, and the grant form asks for one and fills none in. (b) A grant is in force through its expiry day and not after. (c) A grant that is not in force shows the clinician nothing and cannot be widened: it has no differential, and a request already waiting on it cannot be approved. (d) A stored grant with no expiry is not in force | A grant with no end stays readable to the clinician until the person remembers to revoke it, which is the indefinite access §5.1 rules out. `expiresAtDay` existed, was written null by the form and was read by nothing (`OI-PRIV-06` point 2) | CLAUDE.md §5.1 ("time-limited") | Test; inspection of the form for the second half of (a) |
| **`REQ-CONSENT-19`** | **A withdrawal stops the participations it no longer covers.** (a) Withdrawing blanket consent, by the named method or by a commit, marks every active participation withdrawn. (b) Withdrawing a category marks withdrawn the participations left with no consented category and no blanket consent, and no others. (c) The store alone writes the mark: on those withdrawals, on a restored withdrawal, and when it reads a participation an earlier withdrawal left active. It does not add the study to the studies the person withdrew from by name. (d) A consent request cannot be accepted while the consent it arrived under is withdrawn; it stays open | A study joined under a consent since withdrawn stays active, and whatever sends extracts for active participations keeps sending after the person said stop, which the irreversibility notice promises does not happen | CLAUDE.md §5.3, §6.0; this file §6.3 (a withdrawal reaches the participations it stops) | Test |
| **`REQ-CONSENT-20`** | **A stored consent record that cannot be read is kept, and nothing is admitted on the defaults that replace it.** (a) The text is kept as found, written before any save can replace the record, and survives later saves. (b) While a record admission depends on is unreadable and the person has not decided again, every descriptor is refused, no request can be accepted, and no participation is stopped or started. (c) A research-consent decision committed by the person ends that state and keeps the text; saying stop in that state is recorded as a withdrawal. A commit with blanket consent off in that state revokes research analytics and forgets the portal token, and records the blanket withdrawal when it consents to no category; one that consents to a category is a fresh choice of categories, not a stop, and records none, because the withdrawal would outrank the category it commits (`OI-PRIV-64`, ruled 2026-12-11). (d) An unreadable quarantine list is kept and blocks the same way; an unreadable clinician record is kept and reads as no grants. (e) Every well-formed withdrawal mark still legible in an unreadable research record or study-withdrawal list is recovered and held from the start, and travels in a migration; a grant and the contact method are never read out of one | Defaults read as "never asked". The next save writes them over the record, and a person who said stop is treated as one who was never asked | CLAUDE.md §6.0 ("never asked" and "said stop" must stay distinguishable); this file §6.3 (a stored record that cannot be read); the principal's ruling on `OI-PRIV-64` Q1, 2026-12-11 (`docs/human-input/oi-priv-64-quarantined-commit-and-retention.md`) | Test |
| **`REQ-CONSENT-21`** | **The participation record says only what happened.** (a) Joining a study records the day joined, and no transmission day and no bytes until an extract is sent. (b) A record stored in the earlier form, with the enrolment day held as the transmission day and 0 bytes, is read as joined that day with nothing sent | The §5.3 audit trail is what the person inspects to see what their device contributed. It would show a transmission on a day nothing was sent | CLAUDE.md §5.3 (audit trail: extract transmission timestamp and byte count) | Test |
| **`REQ-CONSENT-23`** | **The L1 contact method is an email address or a phone number, L1 needs one, and it goes when L1 goes.** (a) A contact method is an email address (one `@`, a dotted domain, no whitespace, at most 254 characters) or a phone number (at most 15 digits, an optional leading `+`), stored in that form with its channel; anything else is not one. (b) A commit that turns L1 on without a usable method does not turn it on, and an unusable replacement does not displace the method held or read as a withdrawal. (c) Turning L1 off, here or by a restored withdrawal, erases the method, from the live record and from every quarantined copy of it, whose withdrawal marks are kept (`OI-PRIV-64`) | A free-text field holds whatever is typed, including text about the person's health, in a record that inference already makes sensitive; L1 on with nothing to contact is a consent the three delivery paths cannot use; an address kept after the person withdrew contact consent is personal data held with no purpose | CLAUDE.md §6.2 (L1 contact), this file §6.2.1 (a contact method is the precondition for all three delivery paths); the principal, 2026-11-19 (email or phone); [RFC 5321](../GLOSSARY.md#rfc-5321) §4.5.3.1.3 (254); ITU-T E.164 (15 digits); `OI-PRIV-06` point 8 | Test; inspection of the onboarding field |
| **`REQ-CONSENT-24`** | **A withdrawal is marked with its day and a count, never a time of day.** (a) The mark is `yyyy-MM-dd#NNNNNN`: the day, and how many times that one decision has been withdrawn. (b) Two withdrawals of one decision order by day and then by count, as text. (c) The count travels in a migration bundle, so a later withdrawal on the person's other phone on the same day is later and is applied, and the same withdrawal again changes nothing | A withdrawal has to be ordered only against another withdrawal of the same decision. An instant to the second is finer time than that needs, held about a personal decision; a day alone cannot order two withdrawals on one day, so a second "stop" on the other phone would not be applied | CLAUDE.md §6.0; `SWR-MG-04` (`docs/np_sw_001.md`); the model's own rule of not storing finer time than a decision needs; `OI-PRIV-06` point 7 | Test |
| **`REQ-CONSENT-25`** | **Consent is compared with a research request on the device, one user at a time, and nothing about consent reaches the server.** (a) A device subscribes only while it is current for at least one of its users; the subscription, the superseded notice and the push channel carry no consent, no user and no study. (b) On a request the device verifies the descriptor's signature, then runs `ConsentEngine.admit()` for each user it is current for; a user admitted extracts, a user refused does not, and nothing is returned for either. (c) A consent change, a withdrawal included, sends nothing to the server and takes effect at once, because `admit()` reads the user's consent when the request arrives. (d) The server holds no consent state, so "never asked" and "said stop" are not distinguishable there (`REQ-CONSENT-04` keeps them apart on the device) | The server learns who consented, or a withdrawal waits for the network, or a user whose consent does not admit a request is extracted anyway on a device shared with a user whose does | CLAUDE.md §5.3, §6.0, §6.3; `OI-PRIV-68` (the principal, 2026-11-21); `REQ-CONSENT-03`, `-04`, `-09`, `-19` | Test (written with the code, `CLAUDE.md` §21): a device current for two users, one consented and one withdrawn, extracts for the first only; a withdrawal sends no request and the next request refuses at once; the subscription and notice bytes hold no consent, user or study field |
| **`REQ-CONSENT-26`** | **Clinician access is revocable, and its record outlives the revocation.** (a) Revoking a grant keeps it, inactive and marked with the day; it then reaches nothing and cannot be widened, and still states whom it was granted to, at what tier and with what elements. (b) A request waiting on a revoked grant is withdrawn with it; decided requests stay. (c) Revoking a grant already revoked changes nothing, so the first day stands. (d) A grant is never recorded over one held with the same id, live or revoked | Revoking deleted the grant, so the person lost the record of who had access, to what and when; and a grant with a held id silently replaced it, which could rewrite a revoked grant's record or widen a live grant without a differential (`NP-PRIV-ANALYSIS-007` L10, L11) | CLAUDE.md §5.1 (clinician access is audited and revocable); `OI-PRIV-64` | Test |
| **`REQ-CONSENT-43`** | **A closed study invitation and a decided expansion request are kept only as far as something still reads them.** (a) An invitation that is closed, whose descriptor has expired, and in whose study no participation is active is kept as its study id, its posture and its decision with the decision's day, and nothing else; the study is still never presented again. An open invitation, one whose descriptor has not expired or that has no expiry day, and one whose categories an active participation needs are kept whole. (b) A decided expansion request is kept while its grant's record is kept, active or revoked (`REQ-CONSENT-26`); once that record is gone, the request is removed. A pending request is not touched. (c) Neither runs on what the store could not read: no invitation is cut down while a research record is unreadable and not decided again, and no expansion request is removed while a clinician grant list or the quarantine list is quarantined, since the grant's record may be held there. No period is set: each condition is an event | The device keeps, for good, the detail of every study a person was offered: its title, categories, requested elements, descriptor hash and anonymisation floors. It also keeps every decided widening request, even one whose grant's record is gone (`NP-PRIV-ANALYSIS-007` M8). A period instead would be a number with no derivation (CLAUDE.md §18) | CLAUDE.md §5.1 (UHDR); the principal's ruling on `OI-PRIV-64` Q2, 2026-12-11 (`docs/human-input/oi-priv-64-quarantined-commit-and-retention.md`) | Test |
| **`REQ-CONSENT-27`** | **Skipping the research-consent screens records nothing.** Skip on either onboarding screen, on a first run or from Research Preferences, leaves the stored research consent exactly as it was when the screen opened: no layer is granted or withdrawn, and no withdrawal is marked. Only the last screen's Finish commits. | A toggle the person turned on and then skipped becomes a grant they did not make, which is not an unambiguous affirmative act; and from Research Preferences, a layer turned off and then skipped becomes a withdrawal, with its mark, that the person backed out of | CLAUDE.md §6.2; [GDPR](../GLOSSARY.md#gdpr) Art. 4(11); NP-PRIV-ANALYSIS-006 F-10 | Test (Compose `ConsentOnboardingScreenTest`) |
| **`REQ-CONSENT-28`** | **Research analytics is turned on by the person, after seeing what it sends, and the store records when it is turned off.** (a) The Settings switch does not turn analytics on by itself: it shows what is sent (the app's version, the phone's type in broad groups, a few screen names and app error codes, under a random ID, and never health data, sessions or protocols) and turns analytics on only when the person confirms; the store opens the gate (`ConsentStore.grantResearchAnalytics`). (b) Turning analytics off after it was on marks the day, as the other withdrawals are marked (`REQ-CONSENT-24`), and only the store writes the mark; a revoke of analytics that was never on marks nothing, so "never asked" and "said stop" stay distinguishable, and the screen shows the day under a switch that is off. The mark is kept on this install and is not carried by a migration, as the analytics ID is not. | (a) one tap starts sending events under an ID the vendor keeps, with nothing said about what goes; (b) a person who turned analytics off reads the same as one who was never asked, against CLAUDE.md §6.0 | CLAUDE.md §6.0, §6.2; `NP-APP-TELEMETRY-001` §3; GDPR Art. 7(1), Art. 13; NP-PRIV-ANALYSIS-006 F-09 | Test (`ConsentStoreTests`; Compose `ResearchAnalyticsSectionTest`). **Not decided:** whether analytics may be turned on while blanket consent (L3) is withdrawn; `REQ-CONSENT-14` says the gate is closed "unless research consent was accepted" and the switch does not read L3 (`OI-PRIV-77`) |
| **`REQ-CONSENT-29`** | **A clinician sees UHDR live only in the room, in the NeurOne app on the device the helmet is connected to, and only under a grant (§6.5).** (a) Values reach the view only over the helmet's own link to that device ([USB-C](../GLOSSARY.md#usb-c) or [Bluetooth](../GLOSSARY.md#bluetooth), `CLAUDE.md` §4.6 Connected), never over a network path NeurOne runs and never over NP-API-001's session socket, which carries no UHDR (NP-API-001 §4.4). (b) The view shows only the elements of a live clinician grant, derived from its use cases (`REQ-CONSENT-15`) and within its expiry (`REQ-CONSENT-18`), and the person grants it on that device with their presence established (`NP-APP-PRESENCE-001` `REQ-PRES-01`). (c) Revoking the grant (`REQ-CONSENT-26`), its expiry, or the person withdrawing stops the view at once, mid-session included. (d) Each view is recorded in the person's audit record, under their key: which grant, which elements, when it started and when it ended. (e) A [Lab Streaming Layer](../GLOSSARY.md#lsl) (LSL) stream, if the app publishes one, carries only those elements, is stopped by (c) with the view, goes onto the clinic's network under NP-INT-FHIR-001 §8, and the person is told before it starts that the clinic's network will carry it. (f) A view of several helmets on one clinic device is several views, each under its own person's grant. | A clinician supervising [T2](../GLOSSARY.md#t2) stimulation ([TMS](../GLOSSARY.md#tms), clinical [tACS](../GLOSSARY.md#tacs), [cervical VNS](../GLOSSARY.md#tcvns)) sees nothing live, so the locked T2 roster's multi-patient dashboard and LSL streaming cannot be met; or a live view crosses a path NeurOne can read, which `CLAUDE.md` §5.1 forbids; or it shows elements no granted use case needs, or keeps running after the grant is revoked, so access is neither minimal nor revocable. | `CLAUDE.md` §5.1 (clinician access per element, per use case, time-limited, audited, revocable; NeurOne never accesses UHDR), §6.1, §23; `docs/reference/modality-stack.md` §3 T2 roster (multi-patient dashboard, LSL streaming); NP-INT-FHIR-001 §8; `OI-PRIV-91` (the principal, 2026-12-07, option D) | Test: (a) to (d) `ClinicianLiveViewTests`, `ClinicianLiveViewTest` (`OI-PRIV-95`); (e) not built (`OI-PRIV-97`); (f) not built (`OI-PRIV-98`) |
| **`REQ-CONSENT-30`** | **A grant's mailbox keys are the person's alone (§6.6).** (a) The person's sealing and signing keys for a grant are derived on the device from one random seed made for that grant, and only their public halves leave the device, in the reply to the clinician's code. (b) The seed is kept with the grant in the person's sealed consent store, under their key; it is never carried by a migration, as the grant itself is not (#569), and no copy of it, or of any key derived from it, is held by NeurOne. | (a) a key NeurOne or the server could derive opens the person's UHDR on its way to the clinician, against `CLAUDE.md` §5.1; (b) the seed outlives the grant on another device, or is held where the person's presence does not guard it | `CLAUDE.md` §5.1, §22; NP-API-001 §3.0; `OI-PRIV-96`; `OI-PRIV-100` (1), (4) | Test: (a) `mailbox.rs` tests; (b) `ClinicianMailboxTests` |
| **`REQ-CONSENT-31`** | **The mailbox is set up in the room, from the clinician's code, with no server trusted (§6.6).** (a) The person's reply carries the code's one-time nonce, is signed by the person's new signing key and sealed to the clinician's sealing key from the code, and the clinician accepts it only when the nonce is theirs and the signature holds. (b) Only a code in the exact form is accepted; anything else scanned makes no mailbox. (c) A mailbox is made only while the person is present, only for a grant in force, and only once per grant. | (a) a server or a third party swaps a key between the two and reads or forges messages; (b) a mistyped or hostile code makes a mailbox to nobody, or to someone else; (c) a mailbox opens for a grant the person did not give, or after it ended, against `CLAUDE.md` §6.1 | `CLAUDE.md` §5.1, §6.1; NP-API-001 §3.0; `NP-APP-PRESENCE-001` `REQ-PRES-01`; `OI-PRIV-100` (2) | Test: (a), (b) `mailbox.rs` tests; (c) `ClinicianMailboxTests` |
| **`REQ-CONSENT-32`** | **Messages reveal nothing by their size or timing, and open only for the party they were sealed to (§6.6).** (a) Every sealed message is the same size, in both directions and for every grant and tier (`UC-266`). (b) A message opens only with the recipient's key, on the queue it was sealed for, with the sender's signing key from the exchange, and only at a sequence later than the last one opened; a replayed or older message is refused. (c) Data larger than one message is carried over to the following messages, in order, and none is dropped. (d) Nothing is sealed or opened under a grant that is revoked or past its expiry day, or while the person is not present. (e) Once a grant is no longer in force, its queues are listed for closing until the server confirms, and closing erases the seed, the capabilities and any unsent reply. | (a) the size of a message tells the server the tier or the elements granted; (b) the server or a third party replays, reorders or substitutes a message; (c) a large day loses data or reveals its size; (d) UHDR keeps flowing after the person revoked, against `CLAUDE.md` §6.1; (e) a closed grant leaves a key that could still open its queue | `CLAUDE.md` §5.1, §6.1; NP-API-001 §3.0; `OI-PRIV-100` (3) | Test: (a) to (c) `mailbox.rs` tests; (b), (d), (e) `ClinicianMailboxTests` |
| **`REQ-CONSENT-40`** | **The study request delivery service keeps the push channels, the requests it is given and the notices that verified, and nothing else, and wakes every subscribed channel the same way (`NP-SW-PORTAL-API-001` §6a calls 1 to 3, DRAFT; `infra/portal/delivery`).** (a) `subscribe` keeps a channel, its platform and token, once however often it is sent, and answers the latest request and notice sequence numbers; `unsubscribe` removes it and answers the same whether or not it was held; channels are kept in sorted order, never the order they arrived, and no time is kept. (b) A published request is kept as the bytes given, with the next request sequence number, and the service reads nothing in it but its expiry day (f). (c) After a request is kept or a notice stored, every subscribed channel is sent the same wake, the latest request and notice sequence numbers and nothing else; with no push sender a request is refused before it is kept. (d) A channel the push service reports invalid is dropped. (e) What is kept survives a restart and holds no header, address or time of any call, the day of (g) aside; a store that does not read back whole, or holds a notice that does not verify, is not served. (f) A request is a [JSON](../GLOSSARY.md#json) object whose `expiresOnDay`, a `YYYY-MM-DD` UTC day that the descriptor's signature covers, is the one thing the service reads in it: one whose expiry day cannot be read, or is before the service's UTC day, is refused before it is kept, and a kept request is dropped from every answer and from the disk on the first UTC day after its expiry day, while the request sequence number goes on from the latest and is never used again (the principal, 2026-12-11). (g) Each request and each notice is kept with the UTC day it was kept, never a day before the previous one's, and no finer time; a fetch does not send it (the principal, 2026-12-11) | NeurOne builds an invitation list or filters what a device is sent (CLAUDE.md §6.3), the store becomes a record of when each device subscribed, a restart forgets a notice and a person's old device stays current, the service keeps a request no device may act on any more, or a dropped request's number is reused and a device that passed it never fetches the new one | CLAUDE.md §5.3, §6.3; `OI-PRIV-68` (the principal, 2026-11-20, 2026-11-21 and 2026-12-11, questions 5 and 6 of PR #1396); `REQ-CONSENT-25`; `REQ-CONSENT-09` (i) | Test: `infra/portal/delivery/tests/delivery.rs` |
| **`REQ-CONSENT-41`** | **The service stores a superseded notice only once the core has verified it, and keeps the highest verified count per key id (§6a call 4).** (a) The notice is checked by the core's `supersededNoticeVerify` (the key id is the [SHA-256](../GLOSSARY.md#sha-256) of the public key sent, and the signature is valid under the strict check) before anything is kept; one that fails is refused, kept nowhere and announced to no one. (b) A verified notice for a key id with no notice, or with a higher count than the one held, replaces it and takes the next notice sequence number; an equal count is answered as stored, with the sequence number it already has, and is not announced again; a lower count changes nothing. (c) When the store holds its configured total, a notice for a key id it does not hold is refused and no notice it holds is dropped; a higher count for a key id it holds is still taken | Anyone who has seen a key id broadcast displaces the person's real notice with a junk one at the top count, and every later move of theirs is then dropped (found 2026-11-25), or a full store drops a real notice | `OI-PRIV-68` option B (the principal, 2026-11-26; `docs/human-input/oi-priv-68-forged-high-count.md`) and the junk-notice ruling (2026-11-21); `SWR-MG-34` (c) | Test: `infra/portal/delivery/tests/delivery.rs` |
| **`REQ-CONSENT-42`** | **Every device call reaches the service only through [Oblivious HTTP](../GLOSSARY.md#ohttp), is answered in a shape whose length says nothing, and a fetch pages by cursor (§6a call 3a, §5).** (a) `subscribe`, `unsubscribe`, `cursors`, `fetch` and `supersede` are answered only inside a request sealed to the service's key; no route answers them in the clear, a request not sealed to that key is not opened, and anything else sealed to it is refused inside the seal. (b) A fetch takes the two cursors and nothing else and answers the requests and the notices after them in sequence order, at most the configured page size of each, with the latest sequence numbers; a notice is sent as its sequence number, key id, count and signature, never with a public key, so a device checks it against the key it already holds. (c) Every answer is padded with spaces to a multiple of the request's padding bucket (the core's `PAD_TO`). (d) `cursors` takes a maximum age in days for requests and one for notices, each optional and a whole number, and nothing else, and answers for each kind the cursor just before the first one kept no more than that many days before the service's UTC day, or the latest sequence number when it is given no age or nothing is that recent, with the latest sequence numbers (the principal, 2026-12-11). (e) `supersede` is answered only inside a request posted to the gateway's `supersede` route, and that route answers no other call; a call sealed into the other route is refused inside the seal (the principal, 2026-12-11). (f) `subscribe` and `unsubscribe` are answered only inside a request posted to the gateway's `subscribe` route, and that route answers no other call; either, sealed into another route, is refused inside the seal (the principal, 2026-12-11). (g) The reference relay (`infra/fleet/relay/Caddyfile`), the fleet's, serves one route for each gateway route, `POST /portal`, `POST /portal/supersede` and `POST /portal/subscribe`, each matched exactly, carrying `message/ohttp-req` and with its body capped, and passes each to its own gateway route alone, with nothing the phone's connection added; it keeps no log (the principal, 2026-12-11). (h) The reference relay limits calls per address on its `supersede` route and on its `subscribe` route and on no other, each in a zone of its own, keyed by the address it sees with an [IPv6](../GLOSSARY.md#ip-address) address counted by its /64; the number of calls and the window are its operator's, with no default, so it does not start without them; and the limiter holds no address anywhere but in its own memory: no metrics, no key in a log, no shared or stored state (the principal, 2026-12-12) | The service sees which device made a call, a device is handed the key a forged notice was signed with, a relay learns an outcome from an answer's length, one flooded stretch of notices arrives in one answer, a device can take only all of the earlier data or none of it, a `supersede` or a `subscribe` sealed into another route passes the relay's per-address limit on it, the relay hands the service a phone's address in a header or keeps a log that joins it to a call, one address floods notices or subscriptions, alone or by changing its address within its /64, or the limiter becomes a record of which addresses called | `OI-PRIV-69` (the principal, 2026-11-21); `OI-PRIV-68` (the paged fetch and the relay's `supersede` limit, 2026-11-21; questions 2, 3, 4 and 6 of PR #1396, 2026-12-11; the limits in the reference relay, 2026-12-12); `NP-SW-PORTAL-API-001` §5, §6a; `NP-INFRA-001` §3.3b, §3.3f; `REQ-SHDR-07` (g), the same rule for the fleet's route; RFC 4291 §2.5.1 and RFC 8981 (the /64) | Test: `infra/portal/delivery/tests/delivery.rs`; `ci/test_fleet_relay_config.py`; `ci/test_fleet_relay_limits.py` |

### 6.5 Clinician live view (locked, the principal, 2026-12-07, `OI-PRIV-91`)

A clinician who supervises a session sees the person's data live **in the room only**: in the NeurOne app on the phone,
tablet or computer the helmet is connected to, over the helmet's own link. Nothing about the session crosses a network
NeurOne runs, and NP-API-001's session socket carries no UHDR (`OI-PRIV-81`). The view follows the clinician grant the
person gave on that device (§6.1: use cases, never data elements; time-limited; audited; revocable), and it stops the
moment that grant ends. This is how the locked T2 roster's multi-patient dashboard and LSL streaming are met: a dashboard
is several such views on one clinic device, each under its own person's grant, and an LSL stream is published by the app
onto the clinic's network under the clinic's [business associate agreement](../GLOSSARY.md#baa) (NP-INT-FHIR-001 §8), never by NeurOne.

**Not decided:** a live stream to a clinician who is not in the room (remote monitoring, for example of home sessions
under clinical care). It is `OI-PRIV-94`, open and dormant until a named use case needs it (the principal, 2026-12-07,
option B); the cloud proxy a relay would once have used is retired (`OI-PRIV-92`). Which elements each tier reaches stays
`OI-CONSENT-08`.

**Live values and the element each needs** (the principal, 2026-12-07, `OI-PRIV-95` option A). The view shows a value
only when one of the grant's use cases needs its element, in data recorded today. A value that matches no element exactly
is placed under the most restrictive element it could belong to, by the rule of `CLAUDE.md` §5.1 for an undecided field.
The code is `ClinicianLiveView.LiveValue` in `common/core/.../consent/ClinicianLiveView.kt`; a new value on the link adds a
row here and an entry there in the same change.

| Live value on the helmet's link | Element a grant must reach | Lowest tier with it | Why this element |
|---|---|---|---|
| Session status (running, paused, finished) | Session Timestamps | Monitor | When a session runs is a session timestamp (`CLAUDE.md` §5.1) |
| Protocol | Protocol Parameters | Monitor | Exact match |
| Elapsed and remaining time | Session Duration | Monitor | Exact match |
| HRV coherence, HRV [RMSSD](../GLOSSARY.md#rmssd) | HRV Time Series | Full Clinical | Exact match |
| Breathing pacer phase | HRV Time Series | Full Clinical | No exact element; it follows the HRV [biofeedback](../GLOSSARY.md#biofeedback), the more restrictive of HRV and the protocol |
| Per-electrode contact | EEG Waveforms | Assess | No exact element; it is read from the EEG electrodes |

Live EEG, [PBM](../GLOSSARY.md#pbm) dose and closed-loop events do not reach the app over the link yet, so the view cannot show them; each gets
its row when it does.

**Built** (`OI-PRIV-95`, the principal chose A): the view, opened by the person from the Session tab while a session runs,
with a choice of grant when more than one would show something; the filter above, read again on every live update, so a
revoked or lapsed grant, the lock closing or the helmet going shows nothing from the next update; and the person's record
of each view (`ConsentStore.clinicianViews`: grant, elements, start, end), sealed with the rest of their consent. No
simulator stand-in is needed: the view runs in the app on the app's own grants, and the simulator only feeds the link.
**Not built:** an LSL stream, (e) of `REQ-CONSENT-29` (`OI-PRIV-97`); a view of several helmets on one clinic device, (f)
(`OI-PRIV-98`), which needs the app to hold more than one helmet link at a time.

### 6.6 Sealed clinician mailbox, device side (the principal, 2026-12-08, `OI-PRIV-100` option B)

A T2 clinician who is not in the room reads the data the person's grant covers through a sealed mailbox (NP-API-001
§3.0): two queues per grant, one each way, on a server that holds only ciphertext and never a key. The device side is
built here; the server, the clinician's tool and the person's screens are not.

- **Setting it up.** The clinician's tool shows a code carrying its public sealing and signing keys and a one-time
  128-bit nonce. The person's phone scans it while the person is present; the app makes a seed for that grant, derives
  the person's keys from it, picks the two queues and their capabilities, and seals a signed reply to the clinician that
  carries the nonce. The reply is posted under a handshake id derived from the nonce, so the clinician, who knows the
  nonce, fetches it without any camera of its own. `REQ-CONSENT-31`.
- **Sending.** Once a day per queue, one message of the same size (`UC-266`), whatever the tier and however much there is
  to send; what does not fit waits for the following days. Each message is signed, numbered and sealed to the other side.
  `REQ-CONSENT-32`.
- **Which device.** The device that holds the grant sends. Grants are not carried by a migration (#569), so after a move
  the person grants again on the new device and the old grant's queues close. `REQ-CONSENT-30`.
- **Billing.** One price per queue pair per month, the same at every tier (NP-API-001 §2.2); the price is not set
  (`OI-CONSENT-08`).

**Built:** the sealing and signing operations (`common/npps-core/src/mailbox.rs`: [HPKE](../GLOSSARY.md#hpke) with [X25519](../GLOSSARY.md#x25519), HKDF-SHA256 and
AES-128-GCM, and [Ed25519](../GLOSSARY.md#ed25519), the suite already in use, no new crate), the per-grant mailbox in the consent store
(`ConsentStore.attachClinicianMailbox`, `sealClinicianMessage`, `openClinicianMessage`, `clinicianMailboxesToClose`,
`markClinicianMailboxClosed`) and its wrapper (`common/core/.../consent/ClinicianMailbox.kt`). **Not built**
(`OI-PRIV-100`): the server, the clinician's tool, the person's scan and status screens, the daily sender and the
assembly of a day's granted data, closing the queues with the server after a revoke, a lapse or a move, and an
independent cryptography review.
