# Principal decision: OI-FWHUB-48 part 3, which keys sign and verify a session protocol

**Status:** ANSWERED 2026-12-09 by [the principal](../GLOSSARY.md#the-principal), in the design session (§7). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1465](https://github.com/stevehickman/NeuroPulse/issues/1465)

**From:** [NeurOne](../GLOSSARY.md#neurone) Software and Firmware (`OI-FWHUB-48` in `docs/status/pending-decisions.md`; `NP-FW-HUB-001` §4.1, §7.3)

**To:** the principal, with the hub firmware (Class B), [safety MCU](../GLOSSARY.md#safety-mcu) firmware (Class C) and app owners

**Response needed:** a ruling on Q1 to Q4, with rationale, the date, and the conditions that would reopen it.

**Kind of decision:** a security architecture choice that changes manufacturing (what is written into each unit) and the
Class C trust anchor. It is not a detail an engineer settles.

## 1. The question

A [session protocol](../GLOSSARY.md#session-protocol) is signed once, by the app, and checked twice: by the hub when it is uploaded, and by the safety MCU
when the session starts. Since `OI-FWHUB-48` parts 1 and 2 were built, the two checks verify the same message (the [SHA-256](../GLOSSARY.md#sha-256)
of the signed portion) and the hub hands the [MCU](../GLOSSARY.md#mcu) the signature itself. What is not decided is **which key signs, and which
key each check trusts.**

Plain form: whose key must a protocol carry before a helmet will run it, and how does the helmet come to trust that key?

## 2. Where it stands

- **The app** signs with a key drawn at random each time the app starts (`Ed25519ProtocolSigner`), so no helmet could
  know it in advance. Keeping it is `OI-UI-KMP-07`.
- **The hub** verifies with `NP_CFG_PROTO_PUB_KEY` from its Config partition (`np_protocol.c`). Nothing defines that
  value, and the target platform's read of it traps.
- **The safety MCU** verifies with the manufacturing root key written into its [one-time-programmable](../GLOSSARY.md#otp) memory at the
  factory (`np_hal_otp.c`). OTP cannot be changed after manufacture.
- **No document** says whether these are one key, whether a key is per unit or per fleet, or who holds a private key.
  `NP-FW-OTA-001`, which is cited for provisioning, does not exist as a file.
- **The simulator** uses one TEST key for all three, so the code path can be tested. That is not a proposal.

Until this is decided, no real helmet can verify an app-signed protocol, so no session can start. That fails closed: it
is not a stimulation hazard, but it is a release blocker.

## 3. Constraints any answer has to meet

1. **NeurOne never holds what would let it read or act on [UHDR](../GLOSSARY.md#uhdr)** (`CLAUDE.md` §5.1, §23). A protocol is the person's
   treatment, so a signing service that sees protocols in the clear would need its own privacy ruling.
2. **The MCU's check must not reduce to trusting the hub.** If the MCU accepts whatever key the hub tells it, the Class C
   check adds nothing to the hub's Class B one (`OI-SW03-01`).
3. **OTP is written once.** Whatever the MCU trusts from OTP is fixed for the unit's life.
4. **Room to change algorithm.** A quantum computer able to recover an elliptic-curve private key from its public key is
   a published risk within a helmet's service life (one co-author of Google's March 2026 resource estimate gives at least
   a 10 % chance by 2032; an individual view, not a consensus). [Ed25519](../GLOSSARY.md#ed25519) would then fall for every key in this chain. A
   post-quantum signature (ML-DSA, [FIPS 204](../GLOSSARY.md#fips-204)) has a 1,312-byte public key and a 2,420-byte signature, far larger than
   the current 32 and 64 bytes. Whether ML-DSA verification fits the [STM32G071](../GLOSSARY.md#stm32g071) has not been checked.

## 4. Options

**A. One fleet key in every unit's OTP; NeurOne signs protocols.** Simplest to build. NeurOne would see every protocol
(constraint 1), and one recovered key would sign for every helmet.

**B. Per-unit keys in OTP; NeurOne signs for each unit.** One recovered key reaches one helmet. NeurOne still signs, so
it still sees protocols (constraint 1), and signing needs a NeurOne service to be reachable.

**C. The person's app key, enrolled into the helmet at pairing.** The app keeps one key (`OI-UI-KMP-07`) and the helmet
is told to trust it when it is paired, with the person physically present. NeurOne sees nothing. The MCU cannot learn the
key through OTP, so it would need a small writable slot that it changes only under its own conditions (for example, an
enrolment signed by the OTP root's holder, or a physical action on the helmet). Otherwise its trust reduces to the hub's
(constraint 2).

**D. A chain: an OTP root that signs a per-unit or per-person key.** The MCU trusts only its OTP root, which certifies the
key that signs protocols. Constraints 1 to 3 can all be met if the root's holder certifies a key without seeing protocols.
It is the most work, and someone has to run the certifying step.

Each option is compatible with the algorithm change in constraint 4 only if OTP reserves room for it now: for example, a
32-byte hash of a future post-quantum root beside the Ed25519 one, with the full key sent when it is used.

## 5. Questions

**Q1.** Which option (A, B, C, D or another), and is the key per unit, per person, or per fleet?

**Q2.** Who holds each private key, and does NeurOne ever see a protocol in order to sign it?

**Q3.** What makes the MCU's trust independent of the hub's (constraint 2), under the chosen option?

**Q4.** Should OTP reserve room now for a post-quantum key (constraint 4), and should an ML-DSA verification budget on the
STM32G071 be measured before the OTP layout is fixed?

## 6. What we need back

1. The rulings on Q1 to Q4, each with a two- or three-sentence rationale (`CLAUDE.md` §18).
2. The conditions that would reopen them.
3. The name, role and date of each person ruling.

The ruling goes into `NP-FW-HUB-001` §7.3 and the decision log.

## 7. Rulings (2026-12-09)

The principal answered Q1 to Q4 on 2026-12-09, in the design session, by choosing among the options put to them, and
raised a fifth point. Reviewer: the principal (name not given to the design session). Written into `NP-FW-HUB-001` §7.3.

| Q | Ruling | Rationale | Reopens if |
|---|--------|-----------|-----------|
| 1 Option and scope | **Option C, built on the secure channel's pairing.** Each app paired with the helmet (`NP-FW-HUB-001` §2.6: the printed code, opened by a physical action) has its own Ed25519 protocol-signing key and sends the public half at pairing. The key is per app installation, not per person or per fleet. | It is the only option under which NeurOne sees no protocol (constraint 1) and signing needs no NeurOne service, so the device stays offline-capable. One recovered key reaches one app's pairings, not a fleet. | The pairing channel cannot carry the key (`OI-SIMFW-71`), or the clinical review finds that a patient must hold their own pairing (the secure-channel design §14 Q8). |
| 2 Private keys | The private key is made and kept on the app's device and never leaves it (its storage is `OI-UI-KMP-07`). **NeurOne holds no protocol-signing private key and never sees a protocol in order to sign it.** | `CLAUDE.md` §5.1 and §23. | A use is found that needs NeurOne to sign. |
| 3 MCU independence | **The safety MCU keeps its own key list in its own flash, and adds a key only while it senses a physical action at the helmet on an input wired to the MCU itself, not reported by the hub.** The OTP root no longer verifies protocols. | A hub that misbehaves cannot add a key at any other moment, so the Class C check stays its own (constraint 2). Accepted limit: during the action, such a hub could pass its own key in place of the app's. | No input to the MCU can carry the action (an EE finding), or the risk analysis finds that limit unacceptable. |
| 4 Post-quantum | **Reserve OTP room now** for the 32-byte SHA-256 of a future ML-DSA root key beside the Ed25519 one, and **measure ML-DSA-44 verification time and RAM on the STM32G071 before the OTP layout is fixed.** | OTP is written once (constraint 3). Whether the MCU can verify ML-DSA at all is unmeasured (constraint 4). | The measurement shows ML-DSA cannot be verified on the part. |
| 5 (raised in the session) What the MCU's check binds | The MCU receives only the digest and the signature, never the protocol, and keeps no replay record, so a hub that misbehaves could present an old signed digest while running something else. **A new [open item](../GLOSSARY.md#open-item).** | This gap holds whichever key is chosen, so it is a separate decision. | — |

**Follow-on items:** `OI-FWHUB-49` (build the arrangement), `OI-FWHUB-50` (bind the MCU's check to the protocol it
runs), `OI-FWHUB-51` (the OTP room and the ML-DSA measurement).
