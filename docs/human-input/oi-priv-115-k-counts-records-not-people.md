# Question for the Privacy Lead and the principal: OI-PRIV-115, k-anonymity counts a device's records, not people, so the "nine others" promise cannot be enforced on any device

**Status:** DRAFT, not sent. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none yet. Rule 7 of `docs/human-input/README.md` asks for one; the session that wrote this did not open
one unasked.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-115` in `docs/status/pending-decisions.md`). Drafted 2026-12-11, from an
analysis of where research anonymisation runs (2026-12-10). That analysis also weighs the hub against the app for the
extract; that question is [the principal](../GLOSSARY.md#the-principal)'s and is not asked here. **It was answered 2026-12-11: the app** (the user;
`docs/human-input/np-fw-anon-001-engine-placement.md`), so the device in this file is the person's app, which holds
their sessions from every helmet. Grouping there still counts one person's records, so the question below stands.

**To:**
- the Privacy Lead, on what the guarantee means and how it is shown to hold;
- the principal, who rules, since `CLAUDE.md` §5.3 is locked and sets k≥10.

**Response needed:** an option for Q1 and, if Q1 is A, for Q2 (§3), a short rationale (`CLAUDE.md` §18), anything that
would reopen it, and a name, role and date.

## 1. The question

`CLAUDE.md` §5.3 sets k≥10 for every research extract. The device drops "a record whose group is smaller than k".
NeurOne tells researchers that this means people: "every released record shares its identifying values with at least
nine others" (`docs/external-facing/research-data-guide.md`).

No device can keep that promise. A device groups the records it holds, and those are one person's records, or a few
people's on a shared helmet. Ten sessions of one person pass as a group of ten.

Plain form: **when a study receives a record, is anyone checking that at least ten different people share its
identifying values? And if nobody can, what should NeurOne promise?**

## 2. What is known (read in the code and documents on `main`, 2026-12-11)

### 2.1 What k is said to mean

| Where | What it says |
|-------|--------------|
| `CLAUDE.md` §5.3 (locked) | Descriptors carry k≥10. "Suppression is the device's own rule, never a descriptor field: a record whose group is smaller than k is dropped, not sent." |
| `docs/reference/data-architecture-detail.md` §5.3 step 2 | The app applies "[k-anonymity](../GLOSSARY.md#k-anonymity) grouping" and the same suppression rule (`REQ-CONSENT-13` (e)) |
| `NP-FW-ANON-001` §5.1 | The engine groups records by a hash of their quasi-identifier values and suppresses groups smaller than `k_min` (`np_anon_kgroup_apply`) |
| `research-data-guide.md`, "How data reaches a study", step 3 | "Every released record shares its identifying values with at least nine others." Not a controlled document; it says that where it and a named document disagree, the named document is right |
| `NP-PRIV-NOTICE-001` §5 | "Anonymisation uses k-anonymity (k≥10) and differential privacy (ε≤1.0) techniques" |

### 2.2 What a device can count

- **The grouping keys are coarse.** A descriptor names its quasi-identifiers (`NP-FW-ANON-001` §3.1, §5.1; the
  example names `session_count_tier` alone). With `age_decile` retired, the coarse values left to name are
  `session_count_tier` (four tiers, §5.2) and `protocol_category` (eight categories, §3.2). The signed descriptor
  carries no quasi-identifier field yet (`OI-ANON-06`).
- **One person's sessions share them.** A person's sessions usually share both values, so ten of them form a "group of
  ten" that is one person.
- **This holds wherever the extract is made.**
  - A helmet holds part of a person's history, and a shared helmet a few people's.
  - An app install that is current for a person holds that person's sessions from every helmet, with no duplicates, but
    it is still one person.

  Either way, the count is of records.
- **Record-level k is known to fail on data with several records per person.** The analysis cites El Emam and Dankar,
  JAMIA 2008, and the chapter on longitudinal data in O'Reilly's *Anonymizing Health Data*. The sender has not read
  either source.

### 2.3 Why NeurOne's research store cannot count either

- **An extract is sealed to the study's key.** NeurOne passes it on and reads none of it (`research-data-guide.md`
  step 4).
- **It carries no device identifier, token or serial** (`OI-PRIV-67`), and it reaches NeurOne through the [Oblivious HTTP](../GLOSSARY.md#ohttp)
  relay (`OI-PRIV-69`).
- **If someone could see the buckets, counting extracts would count people.**
  - An untracked study gets one extract per person: "a person's extract for the study is made once" (`OI-PRIV-70`).
  - A tracked study's releases each carry an identifier unique to one person and one study, so counting distinct
    identifiers counts people.

### 2.4 How much is live

Nothing has been released, and nothing can be:
- no extractor is built, on the hub (`NP-FW-ANON-001`) or in the app;
- no study can be admitted, because the signing key does not exist (`OI-CONSENT-07`);
- the guide itself opens by saying that no study can receive data today.

Every option can be taken before any study relies on one.

## 3. Questions

**Q1. What does k≥10 promise?**

- **A. People (recommended).** Every released record shares its identifying values with records of at least nine other
  people. This is the guide's reading, and the only one under which a released group of one person is impossible. Q2
  then decides who counts.
- **B. A device's own records only.** A device drops its groups smaller than k, and nothing more is promised about
  people. The guide, `NP-FW-ANON-001` §5 and the notice are restated to say so. Protection across people then rests on
  the coarse bins, the one-week date rounding and the noise (`NP-FW-ANON-001` §6, under the review of `OI-ANON-01`).
  - **Cost:** nothing released changes, but the promise to researchers, ethics boards and the people who consent is
    weaker. An expert determination (`OI-ANON-05`) or an ethics board would have to rest on the noise and the bins
    alone. `CLAUDE.md` §5.3 keeps its words, read as a device rule.

**Q2. If people: who counts them?**

- **A. A broker the study names (recommended).** A party other than NeurOne and other than the researcher holds the key
  the extracts are sealed to: an honest broker, such as a data steward the ethics board accepts.
  - When the study's collection closes, the broker opens its extracts and counts people per bucket: extracts for an
    untracked study, distinct identifiers for a tracked one (§2.3).
  - It drops every bucket below k, and passes the rest to the researcher, sealed to the researcher's key.
  - NeurOne still reads nothing.
  - **Cost:**
    - a trusted party per study, or one standing broker;
    - a wait for the researcher until collection closes;
    - the extract sealed to the broker instead of the researcher (`NP-FW-ANON-001` §7.2), with the broker's key carried
      in the signed descriptor (`NP-SW-PORTAL-API-001` §4a);
    - the broker's own agreement and audit.
- **B. A threshold at NeurOne's research store (not offered as drawn).** The store would hold extracts and release a
  bucket once at least k share it.
  - It cannot count without seeing each extract's bucket, and today NeurOne reads none of an extract.
  - A keyed tag in place of the bucket hides little. With those two quasi-identifiers there are only 32 buckets (four
    tiers by eight categories), and any key every device can use is a key NeurOne, which signs every descriptor, can use
    too, so it could tag all 32 and read every bucket.
  - The store would therefore learn each extract's bucket, which lowers a protection the extract has today. §5.1 rules
    that out, and nothing here asks for it.
- **C. Bins on the device, certified in advance (expert determination).** Before a study runs, an expert certifies bins
  that at least k people in the population share (`OI-ANON-05`). The device generalises each record to those bins.
  - **Cost:** it is a certification, not a count, and nothing checks it per study. It needs population figures that do
    not exist before launch: the fleet's [SHDR](../GLOSSARY.md#shdr) holds no health data, by design. The bins are coarser still.
  - It can sit beside A: coarser bins mean fewer buckets dropped.

**[UHDR](../GLOSSARY.md#uhdr).** No option lowers a protection UHDR has (`CLAUDE.md` §5.1). Q2 B is described so that the reason it is not
offered is on record.

## 4. Recommendation

**Q1 A, Q2 A.**
- **Q1 A:** researchers, ethics boards and the people who consent read the guarantee as being about people, and a group
  of one person protects nobody.
- **Q2 A:** of the ways to count people, the broker is the only one that keeps NeurOne reading nothing. C can sit beside
  it.
- **If a broker is not acceptable, take Q1 B, not a promise nothing enforces.** Restating is honest and costs nothing
  built.

## 5. What follows a ruling (not started)

1. **Documents first** (`CLAUDE.md` §18).
   - `data-architecture-detail.md` §5.3 step 2 and `REQ-CONSENT-13` (e).
   - `NP-FW-ANON-001` §5 and §7.2, as a revision with a fragment.
   - If the wording of `CLAUDE.md` §5.3 changes, a `## CLAUDE.md` section with the principal's ruling.
   - *What fails without them:* a released group is one person, under a guarantee that says ten.
2. **Under Q2 A:** the broker's key in the descriptor and its canonical form (`NP-SW-PORTAL-API-001` §4a); the broker's
   role and agreement; the extract's envelope.
3. **Text.** `research-data-guide.md` and `NP-PRIV-NOTICE-001` §5 say what is ruled.
4. **Records.** An entry in the decisions log through the fragment's `## LOG`. `OI-PRIV-115` closes when the documents
   agree and what is ruled is built or recorded.

## 6. What I need back

- An option for Q1 and, if A, for Q2.
- A sentence of rationale for each, for the requirement rows.
- Under Q2 A, who may act as broker, or who decides that per study.
- Anything that would reopen it. For example: a way for a device to learn bucket sizes across people without anyone
  reading an extract.
- Your name, role and the date.

The sender assumes no answer. Nothing in the repository changes what k counts, or what the guide promises, until the
answer is recorded in `docs/status/completed-decisions.md`.
