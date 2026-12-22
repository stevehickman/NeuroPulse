# Question for hub firmware, safety MCU firmware and Safety: OI-FWHUB-50, the safety MCU's signature check does not bind the protocol that runs

> **SAFETY-SENSITIVE.** Every option but C changes the [safety MCU](../GLOSSARY.md#safety-mcu)'s firmware ([IEC 62304](../GLOSSARY.md#iec-62304) Class C, [SW-01](../GLOSSARY.md#sw-01-sw-02-sw-03-sw-04)), and option C
> records an accepted limit on a Class C claim. Nothing here is applied. No file under `firmware/safety_mcu/` was changed,
> and none may be changed as a detail (`CLAUDE.md` §4.2).

**Status:** DRAFT, not sent. Drafted 2026-12-10, recommending Q1 A with the variant in Q3, Q2 as drawn, and Q4 for
Safety to decide. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1408](https://github.com/stevehickman/NeuroPulse/issues/1408).

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-FWHUB-50` in `docs/status/pending-decisions.md`; owning section
`NP-FW-HUB-001` §7.3). Raised 2026-12-09 by [the principal](../GLOSSARY.md#the-principal) in the `OI-FWHUB-48` session; drafted from the 2026-12-10
triage of [open items](../GLOSSARY.md#open-item).

**To:**
- hub firmware (Class B) and safety MCU firmware (Class C), who decide Q1 to Q3;
- Safety, who decides Q4 and accepts any residual (an [ISO 14971](../GLOSSARY.md#iso-14971) decision);
- the App Lead, for the signing side of option A.

**Response needed:** an option for Q1, a confirmation or change for Q2 and Q3, Safety's ruling on Q4, a short rationale
(`CLAUDE.md` §18), anything that would reopen it, and a name, role and date for each answer.

## 1. The question

`CLAUDE.md` §4.2 says the headset rejects unsigned or corrupted protocols, and the safety MCU verifying the signature is
what makes that a Class C claim rather than a Class B one (`NP-FW-HUB-001` §7.3). But what the [MCU](../GLOSSARY.md#mcu) checks is narrower
than what it enforces:
- **The MCU receives the 32-byte digest and the 64-byte [Ed25519](../GLOSSARY.md#ed25519) signature, never the protocol** (`np_session_sig.c`).
- **The channel declarations are sent afterwards, separately.** These are each channel's electrode area and [waveform class](../GLOSSARY.md#waveform-class)
  (`REQ-FWHUB-36`), and the [charge ceilings](../GLOSSARY.md#charge-ceiling) are enforced against them (`CLAUDE.md` §3: 40 µC/cm² per phase,
  150 mC/cm² per session).
- **Nothing ties the declarations to the signed digest, and the MCU keeps no record of digests it has accepted.**

So a hub that misbehaves could present an old, validly signed digest while running, and declaring, something else,
whichever key signed it (`OI-FWHUB-48`). The safety consequence is in the declarations. An area declared larger than the
real electrode computes every [charge density](../GLOSSARY.md#charge-density) against too large an area, so the ceiling permits more charge per cm² than
it should.

Plain form: **should the safety MCU's signature check cover what it actually enforces, and if not, what is recorded
instead?**

## 2. What is known (read on `main`, 2026-12-10)

- **The sequence** (`NP-FW-HUB-001` §7.3, built Rev 129):
  1. the runner marks the start;
  2. the hub sends the signature frame (digest and signature);
  3. the verdict is read in the second heartbeat reply;
  4. only then are the declarations sent and lines requested.
- **The keys** (decided 2026-12-09, `OI-FWHUB-48` closed). Each paired app signs with its own key. The MCU keeps its own
  key list and adds a key only during a physical action it senses on its own input. The accepted limit: during that
  action, a hub that misbehaves could pass its own key.
- **Fixed electrode areas come from the hardware profile, not the protocol.** The hub reads the [BES](../GLOSSARY.md#bes)/tACS pad, auricular
  clip, cervical collar and [HD-tDCS](../GLOSSARY.md#hd-tdcs) areas from `np_hw_profiles.h` for the version the descriptor was compiled for
  (`REQ-FWHUB-104`), and refuses a [tDCS](../GLOSSARY.md#tdcs) area other than its profile's (`REQ-FWHUB-106`). The safety MCU holds no area of
  its own beyond its 25 cm² default for an undeclared channel (`OI-HWPROF-01`).
- **Autonomous re-runs** (`OI-FWHUB-42`, not built) will present the same signed protocol many times, by your ruling of
  2026-11-23.
- Not built, so not exposed today: no app-signed protocol can be verified anywhere yet (`OI-FWHUB-49`), and no unit has
  shipped.

## 3. Questions

**Q1. Which binding? (hub firmware + safety MCU firmware)**
- **A. The signature covers the declarations, and the MCU computes that digest itself (recommended).** The app's shared
  core signs a digest over the protocol's hash and the declarations it implies, for example
  H(H(protocol) ‖ declarations). The hub sends the MCU the protocol's hash and the declarations, and the MCU recomputes the
  digest before verifying. A hub that declares anything other than what was signed fails verification.
  - *Cost:* the shared core must derive the same declarations the hub derives (`CLAUDE.md` §22, one implementation).
  - *Cost:* the signed-portion format changes for the app, hub, MCU and simulator.
  - *Cost:* new Class C code parses the declarations into the digest, and SW-01 is re-reviewed.
- **B. A per-session counter or serial that the MCU refuses to accept twice.** It stops an old digest being replayed.
  It does not stop a current digest being run with false declarations.
  - "Never twice" breaks Autonomous re-runs (Q2). "Newest accepted, older refused" works with them, but needs a value the
    MCU keeps across power cycles (flash wear on the [STM32G071](../GLOSSARY.md#stm32g071), and a reset rule).
- **C. Accept the limit and record it.** The MCU's check proves only that some signed protocol exists. Content is left to
  the hub's Class B checks, recorded with its argument in `OI-SW03-01`. No Class C change. The §4.2 claim is then
  narrowed in writing to what the MCU checks.
- **A and B together.** A binds the content; B, in its "newest accepted" form, also stops an older signed protocol coming
  back. The cost is both costs.

**Q2. Autonomous re-runs. Confirm as drawn.** Any replay rule must let the last loaded protocol run again without a new
upload (`OI-FWHUB-42`). So "refuse a digest seen before" is not available. "Refuse any digest older than the newest
accepted" is. Decide this item with `OI-FWHUB-42` Q3.

**Q3. A variant for the areas (safety MCU firmware).** The fixed electrode areas are hardware facts, not protocol
content. Under A, the MCU could hold its own copy of the profile's fixed areas, generated from the same
`hardware/profiles/hw-v<N>.json` that writes `np_hw_profiles.h`, and refuse a declaration that differs. Then only the
waveform classes and channel set need to travel inside the signature.
- *Cost:* the MCU must know the helmet's hardware version. Whether the tier record in [OTP](../GLOSSARY.md#otp) carries it to the MCU, or only
  the build record does (`REQ-UPG-04`, `NP-REG-UPG-001` §7.8), is **not verified here** and is the first thing to check.

**Q4. (Safety) Which hazard, and is any residual acceptable?** Under C, or under B alone, a misdeclared area is a route to
charge density above the §3 ceilings that the Class C check does not see, with the hub's Class B checks as the only
barrier. Is that recorded against an existing hazard in `NP-RM-001` or as its own row, and is it acceptable before the
choice in Q1 is built?

## 4. Recommendation

**Q1 A, with the Q3 variant if the MCU can learn its hardware version; Q2 as drawn; Q4 for Safety.**
- A is the only option under which the Class C check covers the quantities the Class C ceilings use.
- B alone defends against age, not content.
- C keeps the code as it is but means the §4.2 sentence must be narrowed.

## 5. What follows a ruling (not started)

1. **Requirement rows first** (`CLAUDE.md` §18, §21): in `NP-FW-HUB-001` §7.3, and the MCU's verification in its own
   SW-01 records. *What fails without them:* a charge ceiling enforced against an area the hub chose.
2. **The shared core and the app:** the signed portion's new form (`CLAUDE.md` §22).
3. **Hub and safety MCU firmware**, reviewed under SW-01, with tests that a misdeclared area and an old digest are each
   refused (`@verifies`).
4. **`OI-SW03-01`:** the refusal-independence table updated to the outcome.

## 6. What I need back

- An option for Q1, Q2 confirmed, an answer to Q3's check, and Safety's ruling on Q4.
- A sentence of rationale for each.
- Anything that would reopen it, for example a measured cost of the extra hashing on the MCU.
- Your name, role and the date.
