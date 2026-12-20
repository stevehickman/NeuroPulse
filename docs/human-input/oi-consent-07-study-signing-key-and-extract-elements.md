# Question for the principal: OI-CONSENT-07, who holds the study-review signing key, how it rotates and how it reaches a build; and whether per-zone dose logs and session-time sequences may leave in an extract

**Status:** DRAFT, not sent. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none open. #338 held `OI-CONSENT-07` with its siblings and is closed; the session that wrote this did
not open a new one unasked (rule 7 of `docs/human-input/README.md`).

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-CONSENT-07` in `docs/status/pending-decisions.md`; `NP-SW-PORTAL-API-001`
§4, §4a, §7; finding M7 of `NP-PRIV-ANALYSIS-007`). Drafted 2026-12-10.

**To:** [the principal](../GLOSSARY.md#the-principal), with:
- the App Lead and Security on Q1 to Q3, the owners `NP-SW-PORTAL-API-001` §7 names;
- a privacy adviser on Q4, as the [open item](../GLOSSARY.md#open-item) asks.

**Response needed:** an option for each of Q1 to Q4 (§3), a short rationale (`CLAUDE.md` §18), anything that would reopen
it, and a name, role and date.

## 1. The question

A research study reaches a device as a descriptor signed by NeurOne's study-review key (`CLAUDE.md` §5.3). The app
checks the signature before anything else, and that check is built: `Ed25519StudyDescriptorVerifier` over the canonical
form `NP-STUDY-DESCRIPTOR-V2` (`NP-SW-PORTAL-API-001` §4a). There is no key, so every device runs
`RefusingStudyDescriptorVerifier` and admits nothing. On purpose: wiring a transport cannot skip the check.

Two decisions stand between that and a working study channel:
- **the key itself** (Q1 to Q3): who holds the private half, how it is changed, and how the public half reaches a build.
  §4 (a) already fixes that it is **pinned in the build** and never fetched over the channel it authenticates;
- **two elements a study may ask for today** (Q4): per-zone [PBM](../GLOSSARY.md#pbm) dose logs and sequences of session times.

Plain form:
- **Q1 to Q3:** whose signature makes every NeurOne app treat a study as reviewed, and how is that signature kept safe?
- **Q4:** may a research extract carry a person's per-zone light dose, or the pattern of weeks in which they had sessions?

## 2. What is known (read in the code and documents on `main`, 2026-12-10)

### 2.1 What the key can do

- **An L3 person is in a study as soon as a descriptor is admitted.** A person with [blanket consent](../GLOSSARY.md#blanket-consent) receives a study as
  an engagement notification: they are participating unless they opt out (`CLAUDE.md` §6.2, `REQ-CONSENT-11`). So whoever
  can sign a descriptor can enrol every L3 person in a study.
- **The device still checks a descriptor.** Whatever the signature, `ConsentEngine.admit()` re-checks:
  - k ≥ 10 and the one-week floor on date rounding;
  - L1 and the person's L2 and L3 state;
  - the elements no extract may carry (`REQ-CONSENT-09`).
  Suppression is a fixed device rule, not a descriptor field (`CLAUDE.md` §5.3). A forged descriptor is therefore
  bounded by those rules, not stopped by them.
- **The form of the key is fixed.** [Ed25519](../GLOSSARY.md#ed25519), as the raw 32-byte public key on every platform
  (`Ed25519StudyDescriptorVerifier.fromBase64`, `NP-SW-PORTAL-API-001` §4a). A key that is absent, malformed or the wrong
  length gives no verifier, so a misconfigured build refuses everything.
- **It is a different key from the protocol-signing keys** (`docs/human-input/oi-fwhub-48-protocol-signing-keys.md`) and
  from the person's current-device key (`NP-SW-PORTAL-API-001` §6a). Neither helmet nor hub ever sees it: the app is the
  last gate (`NP-SW-PORTAL-API-001` §1).

### 2.2 What `NP-SW-PORTAL-API-001` already decides

- **§4 (a):** the verifying key ships with the app build, pinned, and may not be fetched over this channel.
- **§4 (b):** the transport's own authentication ([TLS](../GLOSSARY.md#tls), pinning) is not descriptor authentication. The signature is checked
  on every payload, however it arrived.
- **§7:** no endpoint or schema beyond the signing form, until §4 is settled.

### 2.3 The two elements (finding M7)

- **The set no extract may carry.** `ConsentEngine.ELEMENTS_NO_EXTRACT_MAY_CARRY` holds:
  - [EEG](../GLOSSARY.md#eeg) waveforms, the [PPG](../GLOSSARY.md#ppg) optical signal and the [HRV](../GLOSSARY.md#hrv) time series (a recorded signal is one the person alone has; the
    `OI-PRIV-06` (5) ruling);
  - since 2026-12-01, the eye-state log and the closed-loop events, which `NP-FW-ANON-001` §3.2 already prohibited.
- **Still permitted, and named by M7.**
  - **`PBM Dose (J/cm²) Per Zone`.** `NP-FW-ANON-001` §3.2: a number per zone, bounded [0, 60], noised. M7's concern: the
    montage, which zones were dosed, implies the indication.
  - **`Session Timestamps`.** Rounded to the study's window, at least 7 days, never finer (`CLAUDE.md` §5.3). M7's concern:
    the *sequence* of rounded periods is a series, the property that put the closed-loop events in the set.
- **The extract's form per element** is `OI-ANON-06` (`NP-FW-ANON-001` §10). The extractor is not built, so nothing leaves
  a device in any form today.

### 2.4 A precondition this brief does not ask about (finding L12)

`ClinicianRequestVerification.Verified` (`common/core/.../consent/ClinicianPortalChannel.kt:17`) is a bare object: a
verified clinician request carries no clinician identity, and a request names none. Once a real channel exists, one
clinician could raise an expansion on another clinician's grant. After verification the three answers
(`RefusedUnknownGrant`, `RefusedNotAnExpansion`, `Admitted`) also differ in shape, which tells a verified caller which
grant ids exist (`CLAUDE.md` §5.1 rule 2).

The clinician-identity anchor of `NP-SW-PORTAL-API-001` §4 (c) (`OI-CONSENT-05`) must yield the clinician's identity, and
ingest must require it to match the grant. It is a precondition of wiring any transport, whatever Q1 to Q4 decide. It is
recorded here so that a ruling on the study key is not read as clearing the clinician channel.

### 2.5 How much is live

- No unit has shipped.
- No descriptor has been signed. No V1 descriptor was ever issued, and V2 has none either.
- No study service exists. The research portal is not built (`OI-CONSENT-07`: "not urgent and not a defect").

## 3. Questions

**Q1. Who holds the private study-review key?**

- **A. A named study-review role, offline, with two people to sign (recommended).** The key is made and kept on hardware
  that never connects to a network. A descriptor is signed only after the review approves it, and each signature needs
  two people: the reviewer, and a second named holder.
  - **Cost:** signing is a ceremony, and a study waits for one. The role does not exist yet, and naming it is yours.
- **B. A managed key service.** The key never leaves a cloud key service, and a signing service calls it once a review is
  recorded.
  - **Cost:** whoever can make the signing service call the key signs anything, without touching the key. That is every
    L3 person enrolled, from one compromised account. Whether a given service offers Ed25519 was not checked.
- **C. Held outside NeurOne**, for example by an ethics review body. `CLAUDE.md` §6.2 calls it "NeurOne-reviewed research",
  so this would change who reviews, not only who signs. **Not recommended** without that change.

**Q2. How is the key changed?**

- **A. Two keys pinned in every build, held apart (recommended).** The current key signs, and a standby key is made with
  it and kept separately.
  - **A planned change** signs with the standby key, and the next build pins it with a new standby.
  - **A compromise:** the next build drops the lost key.
  - **Cost:** a device that never updates keeps trusting a lost key. Until it updates, what a forged descriptor can do is
    bounded by the device's own checks (§2.1).
- **B. One key per build.**
  - **Cost:** a planned change leaves a gap where older builds refuse the new key's descriptors. A compromise has no way
    out but the same build-by-build replacement, with nothing ready to sign in the meantime.
- **C. A root pinned in the build signs short-lived signing keys**, which travel with the descriptors. The root stays
  offline and signs rarely, and a signing key is changed without a build.
  - **Cost:** a second signed form in the core (`CLAUDE.md` §22), and a lifetime for a signing key. That lifetime is a
    number with no derivation yet (`CLAUDE.md` §18). Worth it once studies are frequent enough that A's builds are too
    slow.

**Q3. How does the public key reach a build?** §4 (a) fixes "pinned in the build". Open is where it comes from and who
may change it.

- **A. A reviewed file in the repository (recommended).** One file holds the pinned public keys, read by every platform's
  build. A test pins each key's fingerprint, and a change needs the key holders' sign-off. A public key is not a secret,
  so the repository can show which key every build trusts.
- **B. Injected by the build system from a secret store.** Nothing in the repository shows which key a build trusts, and
  whoever controls the build system can change it unseen. **Not recommended.**

**Q4. Do per-zone PBM dose logs and sequences of session times stay admissible?**

- **A. Both join the set no extract may carry.** The app refuses any descriptor that asks for either, as it does for the
  eye-state log.
  - **Cost:** no study of dose response or of adherence over time can receive them from an extract, even as a total.
- **B. Neither may be admitted until `OI-ANON-06` states an aggregate form for it, and the app refuses both meanwhile
  (recommended).** The form must never be a series: for example, a total dose per zone over the study window, or a count
  of sessions per window. When the form is stated and built, the element is admitted in that form only.
  - **Cost:** until `OI-ANON-06` is done, the same refusal as A. After it, each element needs its form reviewed.
- **C. As permitted today.** A study may receive both in the forms `NP-FW-ANON-001` §3.2 names.
  - **Cost:** M7's two concerns stand: the per-zone pattern implies the indication, and the sequence is a series.

## 4. Recommendation

**Q1 A, Q2 A, Q3 A, Q4 B.**
- **Q1 A:** the key enrols every L3 person, so it gets the custody of a release key: offline, signing only after review,
  and never by one person alone.
- **Q2 A:** it needs no new format, and keeps a way out of a lost key ready before it is needed. C is the step to take
  when studies outgrow builds.
- **Q3 A:** the repository shows which key a build trusts, and a change is reviewed like any other.
- **Q4 B:** it refuses now what M7 found, and keeps both elements usable later in a form that is not a series.

## 5. What follows a ruling (not started)

1. **Records first.**
   - `NP-SW-PORTAL-API-001` §4 and §7: the holder, the rotation and the pinned file.
   - A requirement row beside `REQ-CONSENT-09` for the pinned keys. *What fails without it:* a build trusts a key nobody
     reviewed, or a lost key can never be dropped.
   - `REQ-CONSENT-09` (h) and `NP-FW-ANON-001` §3.2 for Q4.
2. **The key ceremony.** Made by the holder Q1 names, outside the repository. Only the public halves enter it.
3. **The pinned file and its test**, and `ConsentStore` built with `Ed25519StudyDescriptorVerifier` over it on every
   platform.
4. **Q4:** the interim refusal in `ConsentEngine` with its test; the forms in `OI-ANON-06`.
5. **Still not closed by these.** `OI-CONSENT-07` also needs the transport (`NP-SW-PORTAL-API-001` §3, §6a), the outbound
   question path (§6), and the L12 precondition (§2.4) for the clinician family.
6. **Records.** An entry in the decisions log through the fragment's `## LOG`.

## 6. What I need back

- An option for each of Q1 to Q4.
- Under Q1 A, the role that holds the key and the second holder.
- A sentence of rationale for each, for the requirement rows.
- Anything that would reopen it. For example: a study cadence that makes Q2 A too slow, or an `OI-ANON-06` finding that
  a total per zone still implies the indication.
- Your name, role and the date.

The sender assumes none of these answers. No key is made, pinned or trusted, and no element's admission changes, until
the answer is recorded in `docs/status/completed-decisions.md`.
