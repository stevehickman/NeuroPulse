# Questions for the principal: OI-PRIV-119, the helmet ID, the transfer secret and the helmet's keys

**Status:** ANSWERED 2026-12-29 by the user, in chat: Q1 **K**, Q2 **D2**, Q3 **[T1](../GLOSSARY.md#t1)**, each as recommended (§4). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-PRIV-119` in `docs/status/pending-decisions.md`). Drafted 2026-12-28.

**To:** [the principal](../GLOSSARY.md#the-principal). Q2 with the cryptography reviewer (`OI-EMMC2-02`), who has not been named; Q1 and Q3 with the
Privacy Lead.

**Response needed:** an option for each of Q1 to Q3, a short rationale, anything that would reopen it, and your name,
role and the date. The answers are recorded in `NP-FW-EMMC-002` §A.7 (9) and `NP-FW-HUB-001` §6.13, and the parts they
gate are built.

Every factual claim below is marked **(checked: source)**, read on `main` at `ebb5372` on 2026-12-28, or **(assumed)**.

## 1. What is already designed, and needs no ruling

Your ruling of 2026-12-24 (`OI-PRIV-82` Q10 A, Q11 B) fixed what the [helmet ID](../GLOSSARY.md#helmet-id) and the [transfer secret](../GLOSSARY.md#transfer-secret) must do
(checked: `NP-FW-EMMC-002` §A.7 (2), (5)). The design that follows from it is recorded in `NP-FW-HUB-001` §6.13 and
summarised here so that the questions have their context:

- **(a) The helmet ID** is 128 random bits, drawn by the helmet's own [TRNG](../GLOSSARY.md#trng) at the manufacturing step that writes the tier
  record (`REQ-UPG-04`), so the station never chooses it. 128 bits keeps the chance that two of ten million helmets
  share an ID below 2⁻⁸⁰ (the birthday bound, n²/2¹²⁹), and makes it unguessable. It is written once, into storage the
  factory reset does not touch and nothing in the field can write: **the [main processor](../GLOSSARY.md#main-processor)'s [one-time-programmable](../GLOSSARY.md#otp) fuses
  are recommended**, because they also survive a replacement of the storage chip (`OI-SVC-03`), which would otherwise
  split one helmet's history in two; the [eMMC](../GLOSSARY.md#emmc) factory region (`OI-RESET-07`) is the fallback. Which fuse words of the
  [STM32N657](../GLOSSARY.md#stm32n657) are free, and whether they can be hidden from the debug port, are not yet read from ST's manual, and
  the choice is left open until they are (assumed: not checked against RM0486). **Only the admin pairing reads it**, on
  a session the secure channel has authenticated (`NP-FW-HUB-001` §2.6; not built, so nothing reads it yet). It never
  appears in the advertisement, the [USB](../GLOSSARY.md#usb) descriptors, a log, an export, an [EDF+](../GLOSSARY.md#edf) file or anything printed or shipped.
- **(b) The fleet record's format 2** carries the helmet ID once, in its header, and a signature block over the whole
  record, in place of the serial the `OI-PRIV-105` ruling named. The block's form waits on Q2.
- **(c) The transfer secret `e`** is a 256-bit TRNG value. The hub keeps a current `e` and at most one pending `e′`.
  A registration runs in two phases, each an admin-signed command on the protocol upload path, as the new-token command
  is (`NP-FW-HUB-001` §4.8): *prepare* draws `e′` and keeps it beside `e` (or returns the one already pending, so a
  lost answer is retried with the same value); the app sends the registry `SHA-256(e′)` and the old `e`; *commit*,
  sent once the registry answers `registered`, names `SHA-256(e′)` and makes `e′` current. A refused or unanswered
  registration leaves `e` in force. The app never reads `e′`, only its digest; it reads `e` only to transfer. Where
  `e` lives depends on Q1.
- **The trigger `np_modref_book_clear()` was waiting for:** a commit that replaces an earlier `e` is the hub's only
  sign that its registration changed hands, so it clears the module book there (`REQ-FWHUB-143` (d)). Q3 adds one more
  thing to that moment.

## 2. The questions

### Q1. Does a factory reset keep the transfer secret `e`?

The two answers change who can remove an earlier owner's registration (checked: `NP-FW-EMMC-002` §A.7 (2), the last
sentences).

| Option | Where `e` lives | What follows | Cost |
|---|---|---|---|
| **K — keep it** | A store on the helmet outside Config that the reset does not touch and the hub can write (the replay-protected eMMC area, or a small area beside the factory region; assumed: neither is specified yet) | A buyer of a reset helmet registers and the earlier owner's registration is marked transferred and loses its name, email and address at once (`REQ-WARR-07`). Whoever holds the helmet, resets it and pairs as admin can do that | A second persistent store outside Config. The recall certification already needs one that survives a reset (checked: `OI-PRIV-106`, "a certification record on the hub outside Config"), so it would be built once for both |
| **L — lose it** | Config, which R-7 wipes | After a reset the helmet presents no secret. The earlier registration keeps the earlier owner's identity until its own retention date, or until that owner ends it | None |

What decides it, in our reading:

- **A reset is the usual hand-over step.** Your ruling of 2026-12-26 on `OI-PRIV-20` sets what a reset before the
  helmet goes to a new owner backs up (checked: `NP-FW-EMMC-002` §B.2, the Rev 66 note). Under L, almost every
  sale therefore leaves the seller's name, email and address in the registry for a helmet they no longer have, which is
  what `REQ-WARR-07` was written to stop.
- **L does not stop a holder removing the owner either.** The pairing reset (holding the rear toggle for 10 s) clears
  the pairings and keeps Config (checked: `NP-FW-HUB-001` §2.6, `REQ-FWHUB-103`), so under either option whoever holds
  the hub can pair as admin, read `e` and register over the owner. K adds the factory reset to that path; it does not
  open a new one.
- **What the earlier owner loses** is a registration for a helmet someone else holds. A claim needs the helmet, or proof
  of purchase checked by hand (checked: §A.7 (3)), so the registration was worth little to them already. Safety notices
  do not depend on it (checked: `REQ-WARR-09`: the notice list is kept apart and survives a transfer).

**Recommendation: K.**

### Q2. Which helmet key signs which record?

`OI-PRIV-106` (4) (your ruling of 2026-12-09) gives the helmet one [Ed25519](../GLOSSARY.md#ed25519) key, certified at the factory, that signs both
the recall record (which names the serial) and every [SHDR](../GLOSSARY.md#shdr) record, under separate domain strings; the factory also records
serial and public key in the per-serial list the fleet checks (checked: `OI-PRIV-106` entry; `REQ-WARR-10` (e)). Under
Q11 B the fleet keys on the helmet ID. **A public key held beside the serial (recall list, recall records) and beside the
helmet ID (fleet) joins the two**, which Q11 B exists to prevent.

| Option | What it is | What it links | Cost |
|---|---|---|---|
| **D1 — two keys, two lists** | A recall key listed by serial; a fleet key listed by helmet ID, the two lists made at the same station | Nothing by the keys. The two lists are written at one station at one moment, so production order or time can rejoin them unless each list is shuffled and the station keeps neither pairing | Two keys on the hub. Two lists to keep and to keep apart. Reverses `OI-PRIV-106` (4)'s "the same key" and the fleet's per-serial list |
| **D2 — two keys, each with a certificate naming only what its reader already has** *(recommended)* | The recall key's certificate names the serial; the fleet key's certificate names the helmet ID. Each travels with the record it signs, and the relying service checks it against the factory authority's public key | Nothing by the keys, and **no list at all**: the fleet keeps no per-serial list and needs none. The factory authority sees serial, ID and both keys while issuing; it must keep no issuance log that pairs them (a process control) | Two keys and two certificates on the hub, a certificate format, the authority's custody. Reverses the same parts of `OI-PRIV-106` (4) as D1. No new primitive: Ed25519 throughout |
| **D3 — one key, a certificate naming neither** | The present single key, certified over the key alone | **The same public key reaches both services**, so the join is prevented only if both discard it after checking, which is a rule, not a structure | Least change |
| **D4 — an unlinkable signature** | A group signature or anonymous credential (for example BBS): the helmet proves it is genuine without a stable key, and the fleet joins eras by the helmet ID the record carries | Nothing, even from a stolen [fleet database](../GLOSSARY.md#fleet-database) | A pairing-friendly curve on the hub in `no_std` [Rust](../GLOSSARY.md#rust), a crate that has not been through `docs/np_soup_rust_001.md`, the verifier, and the reviewer's time. Months, not weeks (assumed) |

**Recommendation: D2**, with the reviewer confirming the certificate format and the authority's custody. It closes the
link by construction, as D4 does, at the cost of a second Ed25519 key rather than a new primitive. A claim (§A.7 (3)) then
signs its challenge with the fleet key, since a claim discloses the helmet ID by design.

### Q3. Does the fleet still need the warranty token?

The token was the registry's key and the fleet's (checked: `NP-FW-EMMC-002` §A.4, §A.4a (3)). The registry no longer
holds it (`REQ-WARR-18`), and admission is moving to the blind-signed credential (`OI-PRIV-122`). Once the fleet keys on
the helmet ID, the token's one remaining job is to **mark an era**: which records belong to one ownership of the helmet,
so a new owner receives only the advice earlier eras feed (`OI-PRIV-105` Q5) and a claim can be bounded to the
claimant's era. The upload order (`record_seq`) restarts at a factory reset (checked: `REQ-FWHUB-140`, Config), so the
fleet also needs to know that a new era has begun.

| Option | What it is | Cost |
|---|---|---|
| **[T1](../GLOSSARY.md#t1) — keep it, fleet-only, as the era key** *(recommended)* | The token stays the upload's header; the fleet keys a helmet on the ID and an era on the token, and a record of a new token begins a new era. A new token is drawn at a factory reset (as today) **and at a commit of `e′` that replaces an earlier `e`**, so a sale without a reset also starts a new era. The new-token command (`NP-FW-HUB-001` §4.8, your ruling of 2026-12-09 on `OI-PRIV-104` Q3) loses its reason, a registry that refused a token, and is retired | Retires a built command and its tests; the token is drawn in one more place |
| **[T2](../GLOSSARY.md#t2) — keep the token as it is** | No change: eras change only at a reset, and the new-token command stays | A sale without a reset continues the seller's era under the buyer, against Q5; a command kept with no caller |
| **T3 — drop the token** | One history per helmet; `record_seq` moved out of Config so the order survives a reset | No era: a claim reaches every earlier owner's history (§A.7 (6)), and Q5's line between owners is lost |

An era key **must not be derived from `e`**: the registry holds `SHA-256(e)`, so any value computable from `e` would
rejoin the two databases.

**Recommendation: T1.**

## 3. What is not asked

- The cryptographic constructions (the commitment's encoding, the certificate format, the signed blobs' exact bytes)
  are the cryptography reviewer's (`OI-PRIV-118` (2), `OI-EMMC2-02`). Nothing here fixes them.
- The depot's read of `SHA-256(e)` and its re-bind are `OI-PRIV-124`'s; the claim is `OI-PRIV-121`'s.

## 4. Ruling (the user, in chat, 2026-12-29)

"Accept K D2 T1": every recommendation above.

- **Q1 K.** A factory reset keeps `e`. It lives in a store outside Config that the reset does not touch; that store
  does not exist yet and is raised as `OI-PRIV-126`, which the recall certification (`OI-PRIV-106`) shares.
- **Q2 D2.** Two helmet keys: the recall key's certificate names the serial, the fleet key's names the helmet ID. The
  fleet keeps no per-serial list, and the factory keeps no issuance log pairing them. This restates `OI-PRIV-106` (4).
  The certificate format and the authority's custody stay with the cryptography reviewer (`OI-EMMC2-02`).
- **Q3 T1.** The [warranty token](../GLOSSARY.md#warranty-token) stays, fleet-only, as the era key. A commit of `e′` that replaces an earlier `e` draws a
  new token, and the new-token command (`NP-FW-HUB-001` §4.8) is retired.

Recorded in `NP-FW-HUB-001` §6.13 and `NP-FW-EMMC-002` §A.7 (9); `OI-PRIV-119` in `docs/status/pending-decisions.md`.
