# Design brief: OI-PRIV-106, what the recall block (`REQ-WARR-10`) needs before any of it is coded

**Status:** PARTLY ANSWERED 2026-12-09 by the user, in the design session (§14): the carrier, where the block lives, what "dealt with" means, who certifies and where the certification is kept are decided, and they supersede most of §4 to §9's recommendations. So is the record to NeurOne: the app sends one once a recall is dealt with, and never waits for it. The helmet signs the record with a per-helmet key certified at the factory (P6, §7.2 option A). Still open: what the record carries (P9), its path and basis (P8), what else the updated app refuses (P5), and R1 and R2. Not a controlled document; see `docs/human-input/README.md`.

**GitHub issue:** none yet (to be opened for `OI-PRIV-106`).

**From:** the design session (a Claude agent), drafted 2026-12-09, for NeurOne Software and Firmware Engineering
(`OI-PRIV-106` in `docs/status/pending-decisions.md`; `REQ-WARR-10` in `docs/reference/data-architecture-detail.md` §5.7)

**To:** the principal, for the questions marked **Principal** in §11. Firmware (hub, Class B), Software (the apps and
the shared core), Manufacturing (the factory step) and Regulatory (`NP-PMS-001`) for the rest. No names are assigned.

**Response needed:** for each question marked **Principal**, an option, a two- or three-sentence reason
(`CLAUDE.md` §18), what would reopen it, and a name, role and date. The questions marked **Engineering** are listed so
the principal can see them and overrule a recommendation; they need no ruling to proceed once this brief is answered.

**Kind of decision:** a security and safety architecture. It adds a key to every helmet at manufacture, two keys at
NeurOne, a session-start refusal in the hub's firmware and a new NeurOne service. None of it touches the safety MCU.

**How to read it.** Every factual statement carries one mark:

- **[C]** checked on 2026-12-09 against the file named (the file and, where useful, the function or line);
- **[A]** assumed, not checked: from general knowledge of a standard, a part or a regulation, to be confirmed by the
  owner named;
- **[P]** proposed here, for the principal or the owner to accept, change or reject.

A figure marked **[choice]** has no derivation. Nothing is adopted, so no row is added to
`docs/status/unjustified-choices.md` (`CLAUDE.md` §19); each such figure gets its row when it is built.

---

## 1. The question

`REQ-WARR-10` says what a recall does. [The principal](../GLOSSARY.md#the-principal) ruled on 2026-12-08 that a recall stops every helmet it covers,
registered or not, through a signed software update, and that the block lifts only when [NeurOne](../GLOSSARY.md#neurone)'s service receives the
helmet's own signed record that the notice was received and the recall addressed. **Nothing in the repository can
carry any of that yet** [C: `OI-PRIV-106`; PR #1318]. This brief answers the seven questions `OI-PRIV-106` asks:

| # | `OI-PRIV-106` asks | Section |
|---|---|---|
| 1 | the carrier and its format, and how it names helmets | §4 |
| 2 | the recall-signing key, how the device holds the verifying key, and replay protection | §5 |
| 3 | where the block is enforced | §6 |
| 4 | the key the helmet signs its record with | §7 |
| 5 | how the helmet checks that a recall is addressed | §8 |
| 6 | the service that receives the record, through the relay, and the acknowledgement key | §9 |
| 7 | whether a serial number and a month are enough for the `NP-PMS-001` §5 effectiveness check | §10 |

**Plain form:** how does a helmet learn it is recalled, refuse to run, prove to NeurOne that it has been fixed, and
learn that NeurOne knows?

### 1.1 What is already ruled, and what is only proposed

[C: `REQ-WARR-10`, its last cell]

| Part | Says | Whose |
|---|---|---|
| (a) | a signed software update names the covered helmets (serial, range, hardware revision) and no person | the principal's wording, "software updates" (2026-12-08); the naming is this design's |
| (b) | the app or the hub checks coverage on the device; nothing is sent to make the check | the principal's (the widening of 2026-12-08) |
| (c) | a covered helmet starts no session until the recall is dealt with; the block cannot be dismissed; registered or not, in warranty or not | **the principal's** |
| (d) | dealt with only when NeurOne's service receives the helmet's signed record; the record is signed by a key held by that helmet | **the principal's**; the record's contents (serial, recall id, two statements, a month, nothing else) are a proposal |
| (e) | the block lifts only on NeurOne's signed acknowledgement; a helmet that cannot reach NeurOne stays blocked | a proposal |
| (f) | takes effect at the next session start; a running session ends as it would have | **the principal's** |
| (g) | what "addressed" means is set per recall | a proposal |
| (h), (i), (j) | free recalls, reduced function, different updates for helmets under warranty | **the principal's** |

This brief does not reopen (c), (d), (f), (h), (i) or (j). It does show, in §3.2, a consequence of (d) the principal
should see before (e) is adopted.

---

## 2. What exists that can be reused

| Piece | What it is | Reusable for | Mark |
|---|---|---|---|
| [Ed25519](../GLOSSARY.md#ed25519) in the shared core | `ed25519-dalek` 2 (`common/npps-core/Cargo.toml`), with `verify_strict` used by the reset blob and the shape-trust list | signing and verifying the recall list, the record and the acknowledgement: **no new crate** | [C] |
| Ed25519 on the hub | the hub verifies Ed25519 already (the protocol, `np_protocol.c`; the reset blob, `np_reset_cmd.c`; the bootloader's image check, `np_signature.c` with vendored Monocypher). **The firmware can verify and cannot sign:** `firmware/crypto` exports `np_ed25519_verify` only, and key generation and signing appear only in simulator code (`firmware/platform_sim`) | the hub's check of the recall list and the acknowledgement; **not** the helmet's record, which needs a signer (§7.3) | [C: `firmware/crypto/include/np_crypto.h`; `NP-FW-HUB-001` §4.7.4, §2.5; `OI-SW02-01`] |
| The superseded-device notice (`common/npps-core/src/current_device.rs`) | an Ed25519 message with a form string (`NP-SUPERSEDED-V1`) and a count, accepted only when the count is above the highest known (`accepts()`) | **the closest built pattern for a signed list with a monotonic sequence** | [C] |
| The reset blob (`NP-FW-HUB-001` §4.7) | a second blob kind on `PROTOCOL_UPLOAD` (magic `"NPHR"`), reassembled into the same mailbox, verified in a fixed order (structure, transport, signer, signature, serial, challenge, lease), answered on `UPLOAD_CHECK`; builder and signer in `common/npps-core/src/reset_blob.rs` with golden vectors the hub's tests read | **the pattern for the recall list and the acknowledgement**: a third and fourth magic on the same path, no new characteristic, no frozen [UUID](../GLOSSARY.md#uuid) added | [C: §4.7, §4.7.4] |
| The one-time upload challenge (`REQ-FWHUB-97`) | 16 random bytes, one outstanding, consumed by any mailbox take, held in RAM only | binding NeurOne's acknowledgement to one record the helmet made (a nonce of the helmet's own, §9) | [C: §4.2, §4.7.4 step 0 and 7] |
| The [OHTTP](../GLOSSARY.md#ohttp) relay and gateway (`NP-INFRA-001` §3.3b) | [RFC 9458](../GLOSSARY.md#rfc-9458) in the shared core (`ohttp.rs`); a relay that keeps no log and a gateway, run by different parties, that forwards only `POST /v1/shdr` and answers anything else with a sealed 403 | carrying the record without its network address, and carrying the acknowledgement back **in the same sealed response**: the core seals and opens a request of any method and path, and a response with a status, headers and a body (`ohttpGatewaySeal`, `ohttpOpen`), so only the gateway's allowlist (`infra/fleet/gateway/src/lib.rs`) and the ingest's routes change | [C: §3.3b; `ohttp.rs` header] |
| The signed OHTTP key list (`NP-INFRA-001` §3.3c, designed, not built) | an offline Ed25519 key-list signing key whose public half is an app build setting; a list with a context string, `issued` and `notAfter`; the phone refuses a list older than the newest it accepted | **the closest model for the recall list's format and replay rule** | [C: §3.3c] |
| The rollback floor in [RPMB](../GLOSSARY.md#rpmb) (`REQ-SW02-15`, `REQ-SW02-16`) | an authenticated, monotonic value outside the user area, which no factory reset touches; a blank or wrong-key RPMB refuses every image | holding the recall list's sequence floor, so neither a replayed old list nor a factory reset can lift a recall. The floor is record `NPRF` at RPMB address 0, and the header already says a second RPMB record "takes another address and this one stays" | [C: `docs/human-input/oi-priv-32-firmware-rollback-floor-and-dfu.md` §8 Q1; `firmware/bootloader/include/np_rollback_rpmb.h`; `NP-FW-HUB-001` §2.5] — **not built:** the RPMB MAC (`OI-SW02-01`) and key source (`firmware/bootloader/src/np_rpmb_key_unbuilt.c`) are seams that fail, so today the device refuses every image; the factory model for the RPMB key is `common/npps-core/src/rpmb_provision.rs` |
| The factory region (`OI-RESET-07`) | a region the factory reset does not touch, decided 2026-12-04 for the serial, the calibration and the wrapped [SHDR](../GLOSSARY.md#shdr) key | holding the helmet's recall-record private key (wrapped) and its certificate | [C: `OI-RESET-07`] — **not specified:** where it lives and how it is write-protected |
| The tier-identity factory step (`NP-REG-UPG-001` §7.9, `OI-UPG-08`) | a factory station that has a signing authority sign a UID-bound record (`tier_record.rs`, domain `NeurOne.TierId.2`, Ed25519) and writes it to the [safety MCU](../GLOSSARY.md#safety-mcu)'s [OTP](../GLOSSARY.md#otp) | **the step at which the helmet's recall key can be certified**; not the record itself, which belongs to the safety MCU | [C: `tier_record.rs` header] |
| The session-start path | `task_protocol_rx` takes the challenge, hands a reset blob to `np_reset_cmd_handle()` and anything else to `np_runner_load()`. That function checks the boot admission (`np_log_backend_admits_sessions()`), claims the lease, verifies and parses the protocol (signature, serial, challenge), then runs the tier, hardware-version, layout, channel, address, photic, [IRLT](../GLOSSARY.md#irlt) and command-limit admits in turn, each wiping the descriptor, returning to `IDLE` and releasing the lease on a refusal, then posts `NP_EV_SESSION_START` | **the place for the recall refusal** (§6) | [C: `firmware/hub_control/src/np_session_runner.c`, `np_runner_load()`; `np_hub_control_main.c`; `NP-FW-HUB-001` §5.2] |
| The firmware image | signed over `image_sha256 ‖ version ‖ size` (no domain string), so any byte inside the image is covered by the signature and the rollback floor; staged in [OCRAM](../GLOSSARY.md#ocram), at most about 440 KiB | a possible carrier (§4.1 option B) | [C: `firmware/bootloader/src/np_signature.c`; `firmware/bootloader/include/np_app_image.h`] |
| A blocking reminder in the app | `ReminderPriority.SAFETY_BLOCKING` ("cannot be dismissed — blocks session start") and `ConsumableTracker.sessionIsBlocked` exist for consumables; **no session code reads them** (only tests), and the hub enforces nothing | the app's display of a recall can join this priority when it is wired | [C: `common/core/.../consumable/ConsumableModels.kt`, `ConsumableTracker.kt`] |
| The pairing table (`NP-FW-HUB-001` §2.6) | the hub's list of paired apps, with an admin (the [warranty owner](../GLOSSARY.md#warranty-owner)'s) Ed25519 key | nothing here: a recall must reach helmets with no owner and no pairing | [C] |

**What does not exist** [C, each in the file named]:

- **No key held by the helmet that NeurOne can verify.** The tier record is signed by the factory's authority, not by
  the helmet, and lives in the safety MCU's OTP (`tier_record.rs`). The secure channel's design has the hub make its own
  [X25519](../GLOSSARY.md#x25519) key on first start (`docs/human-input/oi-simfw-71-secure-channel-design.md` §4.2), but X25519 does not sign,
  the key is renewed at a factory reset (§7 there), and NeurOne never learns it. Device attestation, which would be such
  a key, **was deferred by the principal** (that brief, §14 Q9: "it needs a CA held by NeurOne").
- **No recall-signing key, no acknowledgement key, no recall service, no gateway route.**
- **No [reminder engine](../GLOSSARY.md#reminder-engine)** (`CLAUDE.md` §5.2; `REQ-WARR-10` (c) points to it): the app's blocking priority above is not
  wired to session start, and nothing on the hub blocks for a reminder.
- **No Ed25519 signer in the firmware**, and **no per-helmet asymmetric key**: the helmet holds identifiers (the safety
  [MCU](../GLOSSARY.md#mcu)'s [UID](../GLOSSARY.md#uid), the tier record, the serial in Config, the [warranty token](../GLOSSARY.md#warranty-token), which is random bytes and not a key) and a
  symmetric binding to a device-fused key that is a host stub today (`firmware/uhdr_key`). [HAB](../GLOSSARY.md#hab) is off (`csf = 0`,
  `firmware/bootloader/src/np_main.c`).
- **No run control** (`OI-FWHUB-42`): today a session starts only on an upload, so the upload path is the only start
  path to guard; the run control, once built, is a second.
- **No firmware transfer path** (`NP-FW-HUB-001` §2.5, the [OTA](../GLOSSARY.md#ota) row): the bootloader verifies and swaps an image, but
  nothing carries one to the hub except recovery [DFU](../GLOSSARY.md#dfu).

---

## 3. Constraints any answer has to meet

### 3.1 From the locked rules

1. **The recall reaches helmets with no owner** (`REQ-WARR-10` (b), (c)): nothing in the carrier, the check or the record
   may need a registration, a warranty token, a pairing or a person. [C]
2. **The record says nothing about a person** (`CLAUDE.md` §5.1; `REQ-WARR-10` (d)): a serial, a recall identity, two
   statements, a month. No warranty token either: a token joins the record to the SHDR fleet and, through the
   registry, to an owner (`NP-INFRA-001` §3.3). [C for the rules; P for excluding the token]
3. **Encrypted on every path** (`CLAUDE.md` §23): the recall list and the acknowledgement travel to the hub, the record
   from it. Signing does not replace encryption. [C]
4. **The safety MCU is untouched** (`CLAUDE.md` §4.2): a recall is a refusal at session start in the [main processor](../GLOSSARY.md#main-processor).
   The MCU's interlocks are unchanged and it is not told about recalls. [C for the rule; P for the placement]
5. **Cryptography in [Rust](../GLOSSARY.md#rust), once, in `common/npps-core`** (`CLAUDE.md` §22): the builders, signers and the apps'
   verifiers there. The hub is C; its verification uses the Ed25519 it already uses for the protocol and the reset
   blob, and the question of C crypto on the hub is the one `OI-SW02-01` already asks for the bootloader. [C]
6. **Protection only goes up** (`CLAUDE.md` §5.1, §23): nothing here weakens the [UHDR](../GLOSSARY.md#uhdr) gate or an encrypted path. [C]

### 3.2 A consequence of (d) and (e) to see first

`CLAUDE.md` §1 promises that every core function works offline, for ever, with no mandatory subscription [C].
`REQ-WARR-10` (d) makes "dealt with" mean "NeurOne received the record" [C], and (e) proposes that the helmet waits for
NeurOne's acknowledgement. Together, **a recalled helmet that has been fixed still cannot run until a NeurOne service
answers.** That is narrower than the offline promise breaking (only a recalled helmet is affected, and only until one
round trip succeeds), but three cases follow from it:

- a fixed helmet whose holder has no internet stays blocked;
- if NeurOne stops running the service (it closes, or the service is down for long), **every recalled helmet stays
  blocked for ever, fixed or not**;
- a relay or gateway outage delays every unblock.

These are not reasons to drop (e): without an acknowledgement the helmet cannot know (d) is met. They are reasons for
the principal to decide, as part of Q6, whether a fallback exists (§9.3).

### 3.3 What a recall must never trap

[P] A blocked helmet refuses **session start only**. Every other operation stays available: stop and panic (always),
reading and exporting a person's data (UHDR), the factory reset, pairing, a firmware update (often the remedy itself),
and the SHDR upload the owner consented to. A recall that locked a person out of their own data would lower a
protection they have (`CLAUDE.md` §5.1).

---

## 4. Q1: the carrier and its format

### 4.1 Options

| Option | What carries the recall | For | Against |
|---|---|---|---|
| **A. Inside each app release** | the list is a resource in the app build; the app verifies it and passes it to the hub | every app update reaches it; no new fetch | an app release per recall; a helmet used only with an old app never sees it; a third-party or modified app need not pass it on |
| **B. Inside the hub firmware image** | the list lives in the signed image, covered by the image signature [C: any byte inside the image is signed, §2] | the bootloader's signature and floor already protect it, and the firmware version is already monotonic | no firmware transfer path exists (§2); a firmware release per recall; the image signer then also signs recalls (two duties, one key); the image's signed message has no domain string, and no hub [API](../GLOSSARY.md#api) reads data embedded in its own image |
| **C. A standalone signed recall list** (recommended) | an object of its own, signed by its own key (§5), **bundled in every app release and also fetched** by the app through the relay; the app passes it to the hub as a third blob kind on `PROTOCOL_UPLOAD`; the hub verifies and keeps it | a recall needs no app or firmware release; the fetch reaches a helmet whose app is current but whose bundled copy is not; the hub, not the app, decides | one more object, key and fetch route to build |

The fetch in C is a `GET` through the relay, as the key list of `NP-INFRA-001` §3.3c is, so the gateway does not see
the phone's address, and it is optional: a phone that never fetches still has the bundled copy. [P]

### 4.2 Recommended format (option C) [P]

A blob on the reset blob's pattern (`NP-FW-HUB-001` §4.7.1), fixed-width fields, every length pinned:

| Field | Size | Meaning |
|---|---|---|
| magic | 4 | `"NPRL"` (a new magic; §4.4 refuses unknown magics today, so an old hub refuses the list as `BAD_MAGIC`) |
| version | 1 | layout version, 1 |
| algorithm | 1 | 1 = Ed25519; reserved for a post-quantum signature later (§5.3) |
| sequence | 8 | monotonic, raised by every list NeurOne issues; never reused |
| ack key | 32 | the Ed25519 public key that signs acknowledgements while this list is current (§9.2) |
| entry count | 2 | at most `N` **[choice, range 16 to 256]** |
| entries | `N` × fixed | one per recall, active or withdrawn (§4.3) |
| signature | 64 | Ed25519 over a domain string (`NeurOne.Recall.1`) ‖ every byte above |

**The list is cumulative**: every list holds every recall ever issued that is not closed, so a helmet that missed a list
gets every recall from the next. A recall leaves the list only after NeurOne closes it as a quality record, and a hub
that holds an open recall never drops it because a later list omits it (§5.2).

### 4.3 How an entry names helmets, and what it carries

| Field | Meaning |
|---|---|
| recall id | 16 bytes, random, never reused; the identity the record and the acknowledgement name |
| status | active, or withdrawn (a recall issued in error, §5.2) |
| scope kind | serial range, hardware revision, or both [P] |
| scope | first and last serial of a range (inclusive), and/or a hardware-version mask (`HW_VERSION_MAX` is 15, `tier_record.rs`, so a 16-bit mask covers every version [C]) |
| tier mask | [T1](../GLOSSARY.md#t1), [T2](../GLOSSARY.md#t2) or both, read against the hub's own [tier identity](../GLOSSARY.md#tier-identity) [P] |
| addressed check | one predicate from a closed set, with its parameters (§8) |
| notice digest | [SHA-256](../GLOSSARY.md#sha-256) of the notice text the app shows (`REQ-WARR-10` (i): what is lost, what is gained, why); the text itself travels in the app's locale files, not in the list, so the hub carries no text (`CLAUDE.md` §17) [P] |

**Naming by serial number needs a check the repo cannot do yet:** how serials are assigned. If they encode the
manufacture date (`OI-PRIV-58` records that a serial may), a range is a cohort; if they are random, a range covers
nothing meaningful and recalls name hardware revisions or explicit serial lists [A: the serial format is not specified
in anything read; Manufacturing to confirm]. The format above takes either; an explicit list is a range of one.

### 4.4 Decisions

- **Principal:** option A, B or C. **Recommendation: C.** It is the only option where issuing a recall waits for neither
  an app nor a firmware release, and the hub, not any app, holds the decision.
- **Engineering:** the field sizes, the entry cap, the scope kinds. Nothing here sets a person-facing behaviour.

---

## 5. Q2: who signs the list, with which key, and how replay is refused

### 5.1 The signing key

| Option | For | Against |
|---|---|---|
| **A. A dedicated recall-signing key** (recommended), Ed25519, held offline by NeurOne in hardware, used only for recall lists | one duty per key; its loss does not let anyone sign firmware or protocols | one more offline key ceremony |
| B. The firmware-image key | already exists; already offline | a key that signs code then also signs recalls; a recall then needs the firmware release process's people and approvals |
| C. The OHTTP key-list key (§3.3c) | already designed as offline | it vouches for a server key, not for a safety action; mixing them makes a breach of either a breach of both |

**The verifying key reaches the hub in its firmware image** (a constant, covered by the image signature and the
rollback floor) and **the app in its build** (as `KEY_LIST_PUBLIC_KEY_HEX` is planned, `NP-INFRA-001` §3.3c) [P]. A
compromise is recovered by a firmware release that replaces the constant. Writing it to OTP instead would make the key
unchangeable for the helmet's life, which buys nothing a signed image does not already give.

### 5.2 Replay, rollback and withdrawal [P]

- **Sequence floor.** The hub accepts a list only if its sequence is at least the highest it has accepted, and **keeps
  that floor in RPMB beside the firmware rollback floor** (`REQ-SW02-16`). A replayed older list is refused. The
  floor survives a factory reset, because RPMB is outside the user area [C: the OI-PRIV-32 brief §4].
- **The list itself** is kept in the factory region (`OI-RESET-07`), not in Config, which every factory reset zeroes
  [C: `NP-FW-HUB-001` §2.6, "A factory reset needs no step of its own"]. If the list is lost but the floor says a list was
  accepted, **the hub refuses every session until it is given a list at least as new**: fail closed, as an unreadable
  rollback floor refuses every image.
- **A recall is sticky.** The hub keeps each recall it has seen, by recall id, with its state (active, addressed and
  acknowledged, or withdrawn). A later list that omits an active recall changes nothing; only NeurOne's acknowledgement
  (§9) or a signed **withdrawn** entry for that recall id lifts it. Without this, anyone holding the signing key could
  lift every recall by issuing a newer, shorter list.
- **No expiry.** Unlike the OHTTP key list, the recall list has no `notAfter`: a stale list must still block. A list
  that is old only fails to block a recall issued since, which is the case `REQ-WARR-10` accepts (notice is effective
  when sent; a helmet not in use may never receive it, `data-architecture-detail.md` §5.2) [C].

**Until RPMB is built** (`OI-SW02-01`), the floor has nowhere monotonic to live. A floor in Config would be erased by a
factory reset, after which an older list (one without the recall) is accepted, and the recall is lost unless the hub
also kept the sticky record somewhere the reset does not reach. **So the recall block cannot be built before the RPMB
store or the factory region exists** [P]: building it on Config would look like a protection it is not, the reason the
rollback-floor brief rejected option C [C: that brief §4].

### 5.3 Post-quantum

The list is signed rarely and offline, and verified on the hub's [Cortex-M7](../GLOSSARY.md#cortex-m), not on the safety MCU. A post-quantum
signature (ML-DSA, [FIPS 204](../GLOSSARY.md#fips-204), or a stateful hash-based one, SP 800-208) is far larger than Ed25519 but fits a list
carried on the upload path [A: sizes from the standards, not measured here]. The `algorithm` byte leaves room; no
decision is needed now, and it follows `OI-FWHUB-51` when that rules on the MCU.

### 5.4 Decisions

- **Principal:** a dedicated recall-signing key (A), held offline by NeurOne. **Recommendation: A.** Also: that a
  recall is sticky and lifted only by an acknowledgement or a signed withdrawal (this is a rule about what NeurOne can
  undo, so it is the principal's).
- **Engineering:** RPMB for the floor (follows the `OI-PRIV-32` ruling), the factory region for the list, the domain
  string.

---

## 6. Q3: where the block is enforced

### 6.1 Options

| Option | Where | Bypassed by |
|---|---|---|
| A. The app only | the app refuses to upload a protocol to a covered helmet | any other app, a modified app, and the run control once built (`OI-FWHUB-42`) |
| **B. The hub's main processor** (recommended), with the app as the display | `np_runner_load()` refuses, and the run control's start (when built) calls the same check | code that can rewrite the hub's firmware, which the image signature and rollback floor already guard |
| C. The safety MCU | the MCU withholds every enable line | nothing on the hub, but it is a Class C change, puts recall state and a signature check in the [STM32G071](../GLOSSARY.md#stm32g071) (36 KB [SRAM](../GLOSSARY.md#sram)), and makes the MCU judge a quality decision; and `CLAUDE.md` §4.2 keeps the MCU to stimulation safety |

### 6.2 Recommended design (option B) [P]

- **One function, `np_recall_admit()`, called in `np_runner_load()` right after the lease is claimed and before the
  protocol is parsed** (a recall blocks whatever the protocol, so there is nothing to parse first), with the same refusal
  pattern as every other admit (wipe the descriptor, return to `IDLE`, release the lease) [C for the pattern,
  `np_session_runner.c`], and by the run control's start path when `OI-FWHUB-42` builds it. It refuses with a new
  status, `NP_HUB_ERR_RECALLED`, and publishes
  the recall id on `SESSION_HOLD` so the app can show which notice applies. A new status takes its message in all eleven
  locales (`CLAUDE.md` §17).
- **Coverage is computed by the hub from what the hub knows about itself:** its serial (`DEVICE_SERIAL`), its hardware
  version (`HARDWARE_VERSION`), its tier identity. The app's own check (`REQ-WARR-10` (b) allows either) is only for
  showing the notice before an upload is tried; the hub's refusal is authoritative. [C for the characteristics, §2.5's
  table; P for the rest]
- **Takes effect at the next session start** (`REQ-WARR-10` (f)): the check runs at load, so a running session is not
  touched, and a list that arrives during one is verified and kept and blocks the next start. An upload is refused
  while a session holds the lease anyway [C: §5.2].
- **The safety MCU is not told and not changed.** It goes on enforcing its own interlocks; a recall is never one of
  them.
- **A serial the hub cannot read blocks nothing on its own** but refuses coverage by serial range; a recall scoped by
  hardware version still applies. A hub with no serial matches no serial range [P; the reset blob's `SERIAL_UNKNOWN`
  rule is the precedent, §4.7.4 step 6].
- **The reminder engine is not needed to build this.** (c) says the block works "as a safety-critical reminder blocks
  session start (§5.2)"; the hub refusal is that block, and the app's notice screen is the reminder. When the engine is
  built, a recall is one of its safety-critical reminders, not a second mechanism [P].

### 6.3 What it costs to verify

The check and its refusals are host-testable as `np_reset_cmd.c` is (`firmware/hub_control` host tests with golden
vectors from the shared core) [C: §4.7]. **A risk question for Risk, not decided here:** whether the recall check is a
risk control under [ISO 14971](../GLOSSARY.md#iso-14971) for the defect it blocks, and if so whether [IEC 62304](../GLOSSARY.md#iec-62304) Class B on the main processor is
enough for it [A: the classification argument is Risk's].

### 6.4 Decisions

- **Principal:** that the hub's main processor is the enforcement point and the safety MCU is not (B). **Recommendation:
  B.** This settles how a recall relates to `CLAUDE.md` §4.2.
- **Principal:** §3.3, that a blocked helmet refuses only session start (data export, factory reset, firmware update,
  stop and panic stay available).
- **Engineering:** the status code, the `SESSION_HOLD` encoding, the call order inside `np_runner_load()`.

---

## 7. Q4: the key the helmet signs its record with

### 7.1 What the key must do

(d) needs a key "held by that helmet" [C]. For NeurOne's service to count a record, it must be able to tell that the
key belongs to a real helmet with that serial; otherwise anyone could post "serial X: addressed" and NeurOne's count of
addressed helmets (§10) would be wrong. The acknowledgement goes to the helmet that made the record (§9), so a forged
record lifts no real helmet's block; what a forged record corrupts is **NeurOne's evidence**, not the block [P].

### 7.2 Options

| Option | What | For | Against |
|---|---|---|---|
| **A. A per-helmet Ed25519 key made on the hub at the factory, certified by a factory authority** (recommended) | the hub makes the key pair from its [TRNG](../GLOSSARY.md#trng) during the factory step; the station has an offline authority sign a certificate: domain ‖ serial ‖ hardware version ‖ the public key. The certificate is stored with the wrapped private key in the factory region and **sent with every record** | NeurOne needs **no list of helmets**: the service verifies the certificate against the authority's public key and the record against the certified key; works for every helmet, registered or not | a new factory step, an offline authority, and a key the factory reset must not destroy |
| B. As A, but NeurOne keeps a serial-to-public-key registry instead of a certificate | the factory uploads each key | no certificate on the helmet | NeurOne keeps a per-helmet table; a lost table stops every count |
| C. A key made on the hub at first use and enrolled with NeurOne at registration | no factory change | fails for helmets that are never registered, which (c) and (d) cover | — |
| D. The secure channel's X25519 key | already designed | X25519 does not sign; renewed by a factory reset; never known to NeurOne | — |
| E. No helmet key: the app signs | nothing new on the helmet | does not meet (d) | — |

### 7.3 What option A changes [P]

- **This is the device attestation the principal deferred** (`OI-SIMFW-71` Q9, "it needs a CA held by NeurOne"). Option A
  needs exactly that authority, but uses it for one purpose only: the certificate says "this key is helmet serial X's
  recall key", signs nothing else, and the private key signs only records whose domain string is the recall record's.
  **The principal should rule on Q4 knowing it reopens Q9 in this narrow form**, and say whether the same key may later
  serve attestation for pairing (not recommended here; a key with one duty is easier to reason about).
- **The authority** can be the tier-identity authority of `NP-REG-UPG-001` §7.9 or a separate one. Separate is cleaner;
  the same is one fewer ceremony. Who holds it is open there too (`OI-UPG-08`) [C].
- **A signer on the hub.** The firmware has no Ed25519 signer (§2). Signing is cryptographic, so under `CLAUDE.md` §22
  it is the shared core's Rust, built `no_std` for the main processor (allowed there since 2026-11-11), not a new C
  signer; the secure channel's study found Ed25519 compiles without `std` for the Cortex-M7 [C:
  `docs/human-input/oi-simfw-71-secure-channel-design.md` §4.3]. The hub's existing C verifiers are the question
  `OI-SW02-01` already asks.
- **Custody on the hub.** The private key is wrapped under a device-unique key and kept in the factory region, as the
  SHDR key is planned to be (`OI-RESET-07`; `OI-RESET-08` would derive that one from fused material instead). The RPMB
  key-source brief, which read [NXP](../GLOSSARY.md#nxp)'s register header for this part, finds the DCP able to use the [SNVS](../GLOSSARY.md#snvs) master key
  (the fused [OTPMK](../GLOSSARY.md#otpmk)) or the `SW_GP2` fuses as a key software never reads [C:
  `docs/human-input/oi-priv-32-rpmb-key-source.md`, its table]; that is the natural wrapping key. **One inconsistency
  bears on it:** `firmware/uhdr_key` names an "[i.MX RT1062](../GLOSSARY.md#imx-rt1062) [CAAM](../GLOSSARY.md#caam)/OTPMK-derived [HUK](../GLOSSARY.md#huk)" and plans to use "the CAAM's
  [AES-256](../GLOSSARY.md#aes)", while the same header and that brief speak of the DCP. The RT1062 is not known to have a CAAM [A: from
  general knowledge of the part family; not checked against NXP's reference manual]. If it has none, the UHDR binding,
  the RPMB key and this key all rest on the DCP, which is AES-128. That question is wider than the recall and is raised
  as `OI-PRIV-107`.
- **A factory reset keeps it**, as it keeps the serial (`OI-RESET-07`). An erase is not a weakening, but this key
  identifies the device, not a person, so keeping it lowers no protection [P].
- **What it reveals.** The record already carries the serial; the certificate adds a public key bound to that serial.
  The key is used for nothing else, so it links nothing the serial does not already link [P]. It must never be sent in
  an SHDR upload, so the fleet gains no serial through it (`OI-PRIV-105` is where a serial in the fleet is decided).

### 7.4 Decisions

- **Principal:** option A (and whether the authority is the tier authority or its own), knowing it reopens `OI-SIMFW-71`
  Q9 for this one purpose. **Recommendation: A, with an authority of its own.**
- **Engineering, with Manufacturing:** the certificate layout, the domain strings, where in the factory step it runs.

---

## 8. Q5: how the helmet checks that a recall is addressed

### 8.1 What "received" and "addressed" mean [P]

- **Received:** the hub has verified and stored the recall entry, **and** an app has shown the notice whose digest the
  entry names and reported that the person confirmed it. The hub cannot see the screen; it records that an app on an
  encrypted link said so. That is the most the helmet can attest.
- **Addressed:** the entry's predicate holds, evaluated by the hub on its own state.

### 8.2 The predicate: a closed set

| Kind | Holds when | Example remedy | Read from |
|---|---|---|---|
| `FW_AT_LEAST` | the running hub firmware version is at least V | a firmware fix | the image header the bootloader verified [C: the rollback floor compares the signed version] |
| `MODULE_REV_AT_LEAST` | the module in a named slot type reports revision at least R | a replaced [zone module](../GLOSSARY.md#zone-module) or accessory | the module registry (`NP-FW-HUB-001` §3) [A: whether every module reports a revision is not checked] |
| `SERVICE_RECORD` | the hub holds a service record for this recall id, signed by a NeurOne service key and bound to this serial | a repair at a service centre | a record written by service tooling [P: no service tooling exists] |
| `NOTICE_ONLY` | always, once received | a change to the [instructions for use](../GLOSSARY.md#ifu) | — |
| any other value | **never** | — | an old hub given a list with a newer predicate stays blocked and asks for a firmware update |

A closed set keeps the hub from running anything a list supplies; a new kind is a firmware change, reviewed as one. A
list may combine kinds with AND within one entry [P].

### 8.3 Decisions

- **Principal:** none, unless the principal wants to rule on what "received" may rest on (an app's report of a
  confirmation, above), since the record states it as a fact.
- **Engineering, with Quality:** the set of kinds and their parameters; `SERVICE_RECORD` waits on a service-tooling
  design that does not exist.

---

## 9. Q6: the receiving service, the relay, and the acknowledgement

### 9.1 The round trip [P]

1. The app reads the hub's challenge (`UPLOAD_CHALLENGE`, `REQ-FWHUB-97`) and asks for the record. The hub builds it:
   magic `"NPRR"`, serial, recall id, the two statements, the month (from the app's clock, coarsened to the first of the
   month; the hub has no [real-time clock](../GLOSSARY.md#rtc), `CLAUDE.md` §2.3), the challenge, the helmet's certificate, and the signature
   by the helmet's recall key over a domain string and all of it.
2. The app seals it with OHTTP to the gateway (`ohttp.rs`) and posts it to the relay, as an SHDR upload is
   (`NP-INFRA-001` §3.3b). **No warranty token header, and no consent gate:** `REQ-WARR-10` (d) sends it whatever the
   registration, and `SHDRUploader`'s consent is not consulted [C for (d); P for the header].
3. The gateway forwards a new route, `POST /v1/recall`, to **a recall service of its own**, not the SHDR ingest. The
   service verifies the certificate, the signature and that the recall id is one it issued, stores
   `(recall id, serial, month, statements)`, and returns an acknowledgement **in the same sealed response**:
   magic `"NPRA"`, serial, recall id, the helmet's challenge, signed by the acknowledgement key.
4. The app passes the acknowledgement to the hub on `PROTOCOL_UPLOAD`. The hub checks the signature against the ack key
   named by its current list, that the serial is its own, that the recall id is one it holds, and that the challenge is
   the one it issued and has not been consumed by another blob. Then it marks the recall acknowledged and the block
   lifts.

The challenge binds the acknowledgement to the record this helmet made, so an acknowledgement captured from another
helmet, or from a forged record, lifts nothing. But the challenge is consumed by **any** mailbox take (§4.7.4 step 0)
[C], so an upload between the record and the acknowledgement would void it. **Engineering must decide** whether the
recall uses the upload challenge or a nonce of its own kept until the acknowledgement arrives (in RAM, so a reboot
voids it and the app asks again); the second is recommended [P].

### 9.2 The acknowledgement key [P]

The service must sign acknowledgements automatically, so its key is **online**. That makes it the most exposed key here:
whoever holds it can lift any recall on any helmet that asks. So:

- **It is not the list-signing key.** The offline list key vouches for it: each list names the current ack public key
  (§4.2), so a compromised ack key is replaced by issuing a new list, with no firmware release.
- **It is held in a [hardware security module](../GLOSSARY.md#hsm)** at the service, never exported [A: no HSM is chosen; Infrastructure].

### 9.3 Fallbacks for the case in §3.2 (the principal's)

| Option | What | Cost |
|---|---|---|
| **A. None** | a helmet that cannot reach the service stays blocked; matches (e) as proposed | the three cases in §3.2, including permanent blocking if the service ends |
| B. Any connection works | the record and acknowledgement can be carried by any NeurOne app on any device, or by a service centre's tool, not only the holder's phone | reduces the "no internet" case; nothing for a service that has ended |
| **C. B, plus an escrowed final list** (recommended for consideration) | NeurOne prepares, and lodges with a third party, a final signed list that **withdraws** every recall whose remedy is complete in the field, to be published if NeurOne ceases operating | a promise that outlives NeurOne; whoever holds it can lift recalls, so its terms are a legal question |

### 9.4 Where the records live, and what they must not join

The recall store holds serials. The warranty registry holds serials with owners (for registered helmets) [C:
`REQ-WARR-08` keeps the serial until the registration ends]. **The recall store must not be joinable to the registry or
the fleet**: its own database and role, no warranty token, no shared key, as the ingest holds no copy of the registry
(`NP-INFRA-001` §3.3) [P]. The gateway writes no per-request log already [C: §3.3b]; the service follows
`REQ-SHDR-11`'s month and `REQ-SHDR-14`'s ordering rules, or the principal rules that a recall store, being a quality
record, may keep finer times (§10).

### 9.5 Decisions

- **Principal:** the fallback for §3.2 (A, B or C). **Recommendation: B now, and C considered with counsel.**
- **Principal:** that the record carries no warranty token and passes no consent gate (this applies (d)'s "whether or not
  the helmet is registered" to the path, so it is a ruling about what NeurOne learns).
- **Engineering:** the route, the separate store, the nonce, the HSM.

---

## 10. Q7: is a serial and a month enough for the effectiveness check?

### 10.1 What the check needs [A: Regulatory to confirm every line]

`NP-PMS-001` §5 names an [FSCA](../GLOSSARY.md#fsca) with "customer notification, corrective action plan, effectiveness check" and says no more
[C]. `NP-QMS-CAPA-001` §9.2 says FSCAs are documented and, for [510(k)](../GLOSSARY.md#510k) devices, reported to [FDA](../GLOSSARY.md#fda) [C]. From general
knowledge, not checked against the sources:

- US recalls ([21 CFR Part 7](../GLOSSARY.md#21-cfr-part-7)) use **effectiveness checks** that verify consignees received the notice and acted, at a
  depth (levels A to E) the recall strategy sets, and **status reports** at intervals the FDA sets (often every two to
  four weeks) giving numbers notified, responding and corrected [A].
- [21 CFR Part 806](../GLOSSARY.md#21-cfr-part-806) asks for a report of a correction or removal with the devices' identifiers [A].
- [EU MDR](../GLOSSARY.md#eu-mdr) Article 89 and its guidance ask for a field safety notice and reporting to the competent authority [A].
- **Whether any of this applies to T1** (FDA-exempt wellness in the US) is itself a Regulatory question [A].

### 10.2 What the records give

| Need | Serial and month give | Gap |
|---|---|---|
| which covered helmets are dealt with | yes, per serial: stronger than a consignee count | — |
| how many were notified but not yet fixed | only if a "received" record can be sent before "addressed" | (d) describes one record with both statements |
| progress between status reports | a month is coarser than a two-to-four-week report | the service can keep **counts per recall per reporting date** (aggregate, no time per serial) |
| the denominator: helmets made and shipped in scope | no | NeurOne's manufacturing and distribution records, not the recall record |

### 10.3 Options

| Option | What | Cost |
|---|---|---|
| **A. Serial and month, one record** | as (d) proposes | no "notified" count |
| **B. Serial and month, two records** (recommended) | a "received" record when the notice is confirmed, then an "addressed" one; the acknowledgement answers only the second | one more round trip; the "notified" count a status report asks for |
| C. A finer time | a day per record | breaks the month rule the fleet keeps; a record of when a helmet was used. Not recommended |

In every option the service keeps a running count per recall and snapshots it on each reporting date, so status reports
need no time finer than a month on any serial [P].

### 10.4 Decisions

- **Principal:** A or B (B changes (d)'s "a signed record ... stating that it received the recall notice and that the
  recall has been addressed" into two records). **Recommendation: B, if Regulatory confirms a notified count is
  needed.**
- **Regulatory:** whether a serial, a month and per-reporting-date counts meet the effectiveness check and the status
  reports in each market, and whether Parts 7 and 806 reach T1.

---

## 11. Who decides what

> **Answered in part on 2026-12-09 (§14).** The table is the question set as sent; §14 says which rows are decided, which
> fell away and which are still open.

| # | Question | Who | Recommendation |
|---|---|---|---|
| P1 | Carrier (§4.4) | **Principal** | C: a standalone signed recall list, bundled and fetched, kept by the hub |
| P2 | Signing key (§5.4) | **Principal** | a dedicated offline recall key |
| P3 | Recalls are sticky; only an acknowledgement or a signed withdrawal lifts one (§5.2) | **Principal** | yes |
| P4 | Enforcement in the hub's main processor, not the safety MCU (§6.4) | **Principal** | yes |
| P5 | A blocked helmet refuses only session start (§3.3) | **Principal** | yes |
| P6 | A per-helmet key certified at the factory, reopening `OI-SIMFW-71` Q9 for this purpose only (§7.4) | **Principal** | yes, with its own authority |
| P7 | Fallback when the service cannot be reached or has ended (§9.3) | **Principal** | B now; C with counsel |
| P8 | No warranty token, no consent gate on the record (§9.5) | **Principal** | yes |
| P9 | One record or two (§10.4) | **Principal**, after Regulatory | two, if a notified count is needed |
| R1 | Effectiveness check and status reports; Parts 7 and 806 for T1 (§10) | Regulatory | — |
| R2 | Is the recall check a risk control, and is Class B enough (§6.3) | Risk | — |
| E1 | List format, field sizes, entry cap, domain strings (§4.2, §4.3) | Software + Firmware | as §4 |
| E2 | Floor in RPMB, list in the factory region; no build before either exists (§5.2) | Firmware | as §5.2 |
| E3 | `np_recall_admit()`, its status and `SESSION_HOLD` encoding (§6.2) | Firmware | as §6.2 |
| E4 | The predicate set (§8.2) | Software + Firmware, with Quality | as §8.2 |
| E5 | The route, the separate store, the recall nonce, the HSM (§9) | Software + Infrastructure | as §9 |
| M1 | Serial format; the factory step for the helmet key; the hub's key storage (§4.3, §7.3) | Manufacturing + EE + Firmware | — |
| M2 | Whether the RT1062 has a CAAM, and which engine wraps device keys (§7.3) | Firmware + EE (`OI-PRIV-107`) | — |

---

## 12. What it depends on, in build order

Nothing is built by this brief. When it is answered, the work waits on, in order [P]:

1. **A monotonic store**: the RPMB MAC and key (`OI-SW02-01`, the RPMB key source) or the factory region
   (`OI-RESET-07`). Without one the recall can be erased by a factory reset (§5.2).
2. **The factory step and its authority** (`OI-UPG-08`'s station, extended), the hub's key custody (`OI-PRIV-107`), and
   a `no_std` Ed25519 signer from the shared core on the main processor.
3. **The encrypted upload path** for the list and the acknowledgement: [BLE](../GLOSSARY.md#ble) link encryption today; payload encryption with
   the secure channel (`OI-SIMFW-71`) before [USB-C](../GLOSSARY.md#usb-c) can carry them (§23).
4. The shared-core builders and verifiers (list, record, acknowledgement) with golden vectors; the hub's verifier and
   `np_recall_admit()`; the gateway route and the recall service; the apps' notice screen and locale keys.
5. **The run control** (`OI-FWHUB-42`), when built, calls `np_recall_admit()`.

---

## 13. What we need back

1. For each of P1 to P9: the option, a two- or three-sentence reason, and what would reopen it.
2. Regulatory's answers to R1 and Risk's to R2.
3. The name, role and date of each person ruling.

The rulings go into `REQ-WARR-10` (`docs/reference/data-architecture-detail.md` §5.7), `NP-FW-HUB-001` (a new
subsection beside §4.7 for the list and the acknowledgement, and §5.2 for the refusal), `NP-INFRA-001` §3.3b (the
route), and the decision log; `OI-PRIV-106` closes when (1) to (6) are specified there.

---

## 14. Direction and rulings (2026-12-09)

The user gave a direction in the design session on 2026-12-09, then answered four questions put to them. In their
words: helmets can run for ever offline with no mandatory subscription, so an offline helmet does not get recall
updates; a helmet can be used autonomously, or with a phone or computer that has no internet connection, and is then
managed by whatever software that device has; where the device has a connection, the app stores show the recall update,
and "Warranty owners will still have a choice about whether to install that new version of software". Once it is
installed, a software-only recall is applied at once, and where it changes the helmet's firmware the updated app will
not work with a helmet until the update is applied; any other recall needs the warranty owner to certify that the action
was taken (which may include a service visit) before the helmet works with the updated app.

**Supersedes:** the principal's ruling of 2026-12-08 in `REQ-WARR-10` (d), that a recall is dealt with only when
NeurOne's service receives a signed record from the helmet, and the proposal (e), that the block lifts only on NeurOne's
acknowledgement. Recorded in `REQ-WARR-10` and `docs/reference/data-architecture-detail.md` §5.2, and in
`NP-PRIV-NOTICE-001` §2. Reviewer: the user (name and role not given to the design session).

| Item | Outcome | Reason, in the user's words or as given | Reopens if |
|---|---|---|---|
| P1 Carrier | **Decided, differently from the recommendation:** the recall travels in an update of the app, through the app stores (§4.1 option A). The warranty owner chooses whether to install it. A helmet used autonomously, or only with a device that has not installed the update, is not reached and keeps working | `CLAUDE.md` §1: every core function works offline for ever, with no mandatory subscription | — |
| Firmware delivery | **Direction (the user, 2026-12-09):** sending firmware to the helmet is managed by the app. The updated app checks the helmet, finds that it needs a firmware update and runs the transfer between the update server and the helmet, "or something similar". Shown the options (§14.1), the user first kept the existing design (option A, fetch then push), then **changed it the same day: firmware updates travel inside the app update** (option B), so the app stores, not NeurOne's servers, carry every download. The user understands another neuromodulation product to work this way; not checked | as given | — |
| P4 Where the block lives | **Decided: the updated app only** (§6.1 option A, with its bypasses accepted on purpose). The helmet still runs autonomously and from older or offline apps; the hub enforces nothing; the safety MCU is untouched | answer to the question put on 2026-12-09 | — |
| (d) What "dealt with" means | **Decided: the app must have proof.** A firmware remedy counts only once the helmet reports that the required firmware is running and confirmed: "Attempting an update is not the same as succeeding. Power loss or some other interruption may prevent the update from finishing." Any other remedy counts once it is certified in the updated app | as quoted | — |
| Certifier | **Decided:** the warranty owner; on a helmet with no warranty owner (never registered, or its registration ended), **whoever holds it** | the block covers registered and unregistered helmets alike (`REQ-WARR-10` (c)) | — |
| Where a certification is kept | **Decided: on the helmet**, so another updated device does not ask again; a factory reset does not erase it [P for the reset rule, which follows from keeping it on the helmet: a reset that erased it would undo the recall] | answer to the question put on 2026-12-09 | — |
| P2, P3 Recall key, sticky recalls | **Fall away** for the block: the recall is part of the app release, which the stores and the app's own signing already cover. A recall is withdrawn by a later app release | — | a carrier other than the app is wanted again |
| P7 Fallback when NeurOne cannot be reached | **Falls away:** a helmet's use never waits on NeurOne; a record the app cannot send is kept and sent later | — | — |
| P5 What else the updated app refuses | **Open.** The direction says a helmet "will not function with that control device" until fixed. The recommendation stands: the updated app refuses session start only, and still lets a person read and export their data (`CLAUDE.md` §5.1), reset the helmet and update it | — | — |
| Q6 A record to NeurOne | **Decided: send, don't wait.** Once a recall is dealt with, the updated app sends NeurOne a record of it when the device next has an internet connection; the helmet's use waits on neither its delivery nor any answer, so no acknowledgement key is needed | asked as a follow-up, the user chose "Send, don't wait": the record serves the `NP-PMS-001` §5 effectiveness check | — |
| P6 Whether the helmet signs the record, and with what key | **Decided: the helmet signs it, with a per-helmet key certified at the factory** (the recommendation of §7.2 option A and §7.4, accepted): the hub makes the key pair from its TRNG during the factory step, an authority of its own (not the tier authority) certifies serial, hardware version and public key, the certificate goes with every record, the private key is kept wrapped in the factory region through any factory reset. **Amended the same day** to fit the principal's `OI-PRIV-105` Q3 ruling (every SHDR record is signed by the helmet's own key and checked against a public-key list kept by serial at manufacture): the user chose **one key for both uses**, recall records and SHDR records, each under its own domain string, and **both checks**: the factory certifies the key and records serial and public key in that list in the same step. This reopens `OI-SIMFW-71` Q9 (attestation, deferred) for signing these records, and not for pairing. It needs an Ed25519 signer on the hub (`no_std` Rust from the shared core, §7.3), the factory region (`OI-RESET-07`) and a wrapping key (`OI-PRIV-107`) | asked as a follow-up, the user chose "the helmet signs the record it sends NeurOne": without it a forged record corrupts NeurOne's count of helmets dealt with (§7.1) | — |
| P8 Path and basis | **Open.** Recommended: through the relay (`NP-INFRA-001` §3.3b) with no warranty token and no consent gate, whether or not the helmet is registered. Counsel's basis for sending it without consent is asked in `OI-PRIV-85` (S7) | — | — |
| Q7, P9 What the record carries; one record or two | **Open.** Recommended: the serial, the recall's identity, how it was dealt with (firmware confirmed, or certified) and a month; one record per recall, since "received" is now the app showing the notice, not a separate step NeurOne must count, unless Regulatory needs a notified count (R1) | — | — |
| R1, R2 | **Open** (Regulatory; Risk, now for a check in the app rather than the hub) | — | — |

**What the rulings need that does not exist** [C for each absence, in the file named]:

- **The hub publishes no firmware version** (`NP-FW-HUB-001` §2.5, "firmware version ... not published by the hub"). The app
  needs the running version the bootloader confirmed: the rollback floor is raised only on a confirmed boot
  (`firmware/bootloader/include/np_rollback.h`), so "confirmed" means that boot.
- **The firmware transfer path is half built** (§14.1): the app side exists and the hub side does not.
- **The hub keeps no certification.** It needs a record per recall id, written by the app over an encrypted link, kept
  where the factory reset does not reach (the factory region, `OI-RESET-07`). It needs no signature [P]: an app that
  would forge one could as easily ignore the recall, and the block lives in the app anyway.
- **No recall service and no gateway route** for the record (`infra/fleet/gateway/src/lib.rs` forwards only `POST /v1/shdr`), and
  no queue in the app for a record it cannot send yet.
- **The app's blocking reminder is not wired** (`ConsumableTracker.sessionIsBlocked` is read only by tests, §2).

### 14.1 Firmware delivery through the app

**What exists** [C]:

- **The app side is built.** `OtaManager` (`app/NeurOneUI/shared/.../ota/OtaManager.kt`) and `FirmwareUpdate.kt`
  (`common/core/.../ota/`) fetch a signed manifest and image from a certificate-pinned firmware host and push the image to
  the hub in chunks (initiate, chunks, verify, commit), refusing an image whose signing-key fingerprint is not the
  bootloader's. The manifest request carries no device id, user id or firmware version (its privacy design,
  `NP-PRIV-REM-001`). This is the shape the direction describes: the app checks, fetches and transfers.
- **It cannot run** (`OI-OTA-01`): the firmware host, its [TLS](../GLOSSARY.md#tls) pins and the manufacturing root key do not exist (the
  values in `FirmwareConfig` are placeholders), and **the hub publishes neither `OTA_COMMAND` nor `OTA_STATUS`**.
- **The bootloader side is built:** it verifies each image's Ed25519 signature and the rollback floor before any bank
  write, and raises the floor only on a confirmed boot (`REQ-SW02-15`). Because the helmet checks every image itself,
  neither the app nor the server needs to be trusted for the image's integrity.
- **The transfer is not encrypted** (`NP-FW-HUB-001` §2.5, the OTA row; `CLAUDE.md` §23): BLE link encryption covers it
  once the hub publishes the characteristics; USB-C waits on the `OI-SIMFW-71` payload layer.
- **An image is at most about 440 KiB** (the OCRAM staging area, `firmware/bootloader/include/np_app_image.h`).

**Options for how a recall's firmware reaches the helmet** [P]:

| Option | What | For | Against |
|---|---|---|---|
| A. Fetch, then push (as built; chosen, then replaced by B the same day) | the updated app fetches the image from the firmware host and pushes it | built on the app side; one image serves every app version | the host sees the phone's network address (not the helmet's identity); the device needs a connection at the moment of update |
| **B. Bundled in the app release** (recommended; **chosen**) | the recall's image travels inside the app update that carries the recall | the recall and its remedy arrive together; nothing else to fetch, so a device that installed the update can fix a helmet offline later; no server sees the device | larger app (about 440 KiB per hardware version); one app release per firmware fix |
| C. A session between helmet and server | the app relays an end-to-end dialog in which the helmet authenticates to the server | per-helmet images or encryption to the helmet | needs a helmet-held key and a server session; buys nothing while firmware secrecy is not a requirement (the `OI-PRIV-32` DFU ruling) |

**Ruled (the user, 2026-12-09), first: A, the existing design is sufficient. Replaced the same day: B, firmware updates
are embedded in the app update**, which the app distributes to the helmet after the warranty owner downloads it. The
user's reason: the app is uploaded to the app stores once per release, where fetch-then-push has NeurOne's servers
serve the image again for every helmet that updates. Reviewed with the user before it was recorded:

- **The reason holds, and is the weakest of several.** An image is at most about 440 KiB, so serving it from a
  content-delivery network would cost little. Stronger reasons point the same way: a device that has installed the update
  can fix a helmet later with no connection; no firmware host, pins or manifest (`OI-OTA-01` (1)) has to be built and
  kept running for the life of the fleet; no NeurOne server sees the device's network address at update time; and the
  app carries the exact firmware the recall requires, so the version it checks and the image it installs cannot drift.
- **What it costs:** every firmware fix needs an app release and app-store review, which sits on the critical path of an
  urgent safety fix (the stores offer expedited review; their terms are not checked here); the app grows by about
  440 KiB per hardware version it carries an image for; and an app not distributed through an app store (the React web
  app, possibly the Windows app) still has its bytes, firmware included, served by NeurOne, though once per app download
  rather than once per helmet update [A: whether the web app can update a helmet is not checked]. Both stores are assumed
  to allow an app to carry accessory firmware, since it is data sent to hardware and not code run on the phone [A: to be
  confirmed against their review guidelines].

Unchanged by the switch: the helmet's bootloader checks each image's signature and the rollback floor whatever carried
it; the app must read back the helmet's confirmed firmware version before it treats the recall as dealt with (§14
above), which needs the hub to publish that version; and the hub must publish the OTA characteristics (`OI-OTA-01` (2)).

