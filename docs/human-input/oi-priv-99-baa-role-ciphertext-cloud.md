# OI-PRIV-99: NeurOne's HIPAA role when the T2 cloud holds only ciphertext

**Status:** DRAFT, not sent

**From:** the session closing `OI-PRIV-96`

**To:** counsel (regulatory or legal; no name is assigned), with [the principal](../GLOSSARY.md#the-principal)

**GitHub issue:** [#1287](https://github.com/stevehickman/NeuroPulse/issues/1287)

## What is already decided

These are design decisions, not legal readings:

- **[NeurOne](../GLOSSARY.md#neurone) never accesses a user's health data.** `CLAUDE.md` §5.1 calls this data the [User Health Data Record](../GLOSSARY.md#uhdr) (UHDR).
  The rule covers support, engineering, research and regulatory submission alike.
- **The [T2](../GLOSSARY.md#t2) cloud holds UHDR only as ciphertext** (the principal, 2026-12-07, `OI-PRIV-96`, option A). The keys are held
  by the patient and the clinician they granted access to, and NeurOne holds none.
- **The T2 clinical [API](../GLOSSARY.md#api) is a sealed mailbox** (the principal, 2026-12-08, option A; `docs/np_api_001.md` §3):
  - **Data out.** The patient's app seals the data the patient granted to the clinician's key, and posts it once a day
    at a fixed size, so the server cannot see when sessions run.
  - **Protocols in.** A clinician's protocol travels the other way, sealed. The patient's own app compiles it, shows it
    to the patient and signs it.
  - **Keys.** They are exchanged in the room when the patient grants access. On revocation the patient's app deletes
    the grant's queues.
  - **[FHIR](../GLOSSARY.md#fhir) records.** The clinic's software builds them after it decrypts the data, and keeps them in the clinic's own
    record.
  - **What NeurOne stores:** ciphertext for as long as it waits to be fetched. It also keeps that a clinic account holds
    a pair of queues, the days the pair opens and closes, and when each side fetches. A queue names no person, device or
    tier. The full list is in §3.0, under "What the server still sees".

## The conflict

`NP-LEGAL-BAA-001` (`docs/np_legal_baa_001.md`) was written before this design. It casts NeurOne Inc. as the **covered
entity**, "in its capacity as a HIPAA-covered entity for T2 NeurOne Pro clinical services" (its §2). The counterparty,
a clinic or its software provider, is the **business associate** that receives [PHI](../GLOSSARY.md#phi) from NeurOne.

Under the sealed mailbox, NeurOne never receives readable PHI from anyone. The clinic, a covered entity in its own
right, receives the patient's data from the patient's own app, through NeurOne's storage, in a form NeurOne cannot
read.

[HHS](../GLOSSARY.md#hhs)'s guidance on cloud computing says a cloud provider that keeps encrypted [ePHI](../GLOSSARY.md#ephi) for a covered entity is a business
associate even when it holds no decryption key. HHS calls this "no-view services"; see the
[guidance](https://www.hhs.gov/hipaa/for-professionals/special-topics/health-information-technology/cloud-computing/index.html)
and its [FAQ](https://www.hhs.gov/hipaa/for-professionals/faq/2076/if-a-csp-stores-only-encrypted-ephi-and-does-not-have-a-decryption-key-is-it-a-hipaa-business-associate/index.html).
HHS also treats the "conduit" exception as narrow, covering transmission with only transient storage
([FAQ](https://www.hhs.gov/hipaa/for-professionals/faq/can-a-csp-be-considered-to-be-a-conduit-like-the-postal-service-and-therefore-not-a-business-associate-that-must-comply-with-the-hipaa-rules/index.html)).
That reading would reverse the template: the clinic is the covered entity, and NeurOne is its business associate.

**This is an engineering reading of a public guidance page, not legal advice.** It was found by a web search on
2026-12-08. The guidance pages were not read in full, and no later rulemaking was checked.

The template has a do-not-execute note for the T2 API until this is answered. Nothing else in it has been changed.

## Q1. Which party is the covered entity, and which the business associate?

- **A. The clinic is the covered entity and NeurOne its business associate (a "no-view" provider).** The template is
  recast in that direction, and NeurOne signs as business associate with each clinic.
  - *Cost:* a rewrite of the template's parties, §1 and §2.
  - *Cost:* NeurOne takes on the business associate's Security Rule and breach notification duties for the mailbox.
- **B. NeurOne is a conduit and no [BAA](../GLOSSARY.md#baa) is needed.** *Cost:* this rests on an exception HHS reads narrowly, and messages
  wait in the mailbox until they are fetched.
- **C. Something else**, for example a different role where the clinician is not a covered entity (a practitioner who
  does not bill electronically). Please say what, and for whom.

The engineering recommendation, subject to counsel, is A.

## Q2. Is the sealed data "secured" PHI for breach notification?

If the mailbox were breached, the attacker would hold only ciphertext, sealed to keys NeurOne does not have. Does
sealing through the shared core meet HHS's guidance on rendering PHI unusable, unreadable or indecipherable? If it
does, such a breach would not be a breach of unsecured PHI. The primitives are not yet chosen (`OI-PRIV-100` (1)). If
the answer depends on them, please say what they must meet (for example, a [NIST](../GLOSSARY.md#nist) publication).

## Q3. Is the queue metadata PHI in NeurOne's hands?

The server knows that a clinic account holds a queue pair, the days the pair opens and closes, and when each side
fetches. It also sees each connection's network address while the connection lasts, and logs none. A queue names no
person.

Is any of this PHI held by NeurOne? If it is, what follows for how long the API's audit log may be kept? NP-API-001
§6.3 keeps that log 7 years, citing a [HIPAA](../GLOSSARY.md#hipaa) minimum.

## Q4. What can a business associate that holds no key undertake?

The template's §3.5 (access), §3.6 (amendment) and §3.7 (accounting of disclosures) assume the business associate can
produce, amend and account for PHI. A no-view provider can do none of these with ciphertext. What should those clauses
say, if A is the answer to Q1? Is the accounting of disclosures the patient's app keeps enough to stand in for one?
That record covers each grant, its elements and each live view, under the patient's key
(`docs/reference/consent-engine.md` `REQ-CONSENT-26`, `REQ-CONSENT-29` (d)).

## What we need back

- The answer to Q1 (A, B or C), with a short rationale and the authority it rests on.
- Answers to Q2 to Q4, each with its authority.
- Anything in the design (`docs/np_api_001.md` §3.0) that would change the answer. A server-side record we have not
  listed is an example.
- The conditions that would reopen the answer.
- The reviewer's name, role and date.

Nothing in the repository acts on an answer until it is recorded in `NP-LEGAL-BAA-001`, in `OI-PRIV-99` and in the
decisions log.
