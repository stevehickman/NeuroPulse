# Question for the principal: OI-PRIV-104, the warranty registration API that registering and ending a registration call

**Status:** ANSWERED 2026-12-09 by the user: every recommendation accepted (Q1 P1, Q2 A with B, Q3 A, Q4 R-A and E-A, Q5 S-A); §11. Recorded in `NP-FW-EMMC-002` §A.4a, `NP-SW-001` `REQ-SW03-23` (c) and `NP-INFRA-001` §3.3e; follow-ups `OI-PRIV-108` to `OI-PRIV-110`. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** none yet. Rule 7 asks for one; it is opened when the brief is sent.

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-104` in `docs/status/pending-decisions.md`, raised 2026-12-08 while building `OI-PRIV-103` (1))

**To:** [the principal](../GLOSSARY.md#the-principal) for Q2, Q3 and Q5. Software Engineering and the Privacy Lead own the [open item](../GLOSSARY.md#open-item) and can settle Q1 and Q4 within your answers. Firmware gives the cost of Q3 option A.

**Response needed:** an option for each question, a short rationale (`CLAUDE.md` §18 wants a derivation), anything that would reopen it, and your name, role and the date.

## 1. The question

Your ruling on `OI-PRIV-101` (2026-12-08) made registering a helmet's warranty and sending its health reports one choice. Ending the registration is the only way to stop the reports, and it erases the owner's identity from the registry at once (`REQ-WARR-08`). The registry can now do its half: `np_warranty_end(token)` and the safety-notice list are built and tested (`ci/warranty/warranty_registration_schema.sql`, `ci/test_warranty_lifecycle.py`, PR #1318). **Nothing calls them.** No registration service exists, and the app cannot register or end anything. Its Helmet owner screen has only a separate reports switch that records consent on the phone (`WarrantyAnalyticsGate`).

The app half of `OI-PRIV-103` (1) cannot be built until the following are decided, because an *End [warranty registration](../GLOSSARY.md#warranty-registration)* button whose warning says the owner's record "is erased at once" would be false while nothing reaches the registry:

- **Q1.** The registration call: what the app sends, to which service, over which encrypted path? (§4)
- **Q2.** How is the owner shown to be the owner when ending a registration? (§5)
- **Q3.** How is a helmet registered again without a factory reset, given that the registry refuses a second registration under the same token today? (§6)
- **Q4.** What does the app show, and do, while the registry cannot be reached? (§7)
- **Q5.** *(Found while writing this brief, not one of the item's four.)* Once a registration ends, what stops the reports? The gate is per install today and the fleet ingest cannot see the registry. (§8)

## 2. How claims are marked

Every claim below is **[checked]**, with the file it was checked against on `main` at `8d45436c` (2026-12-09), or **[assumed]**, which says what the claim rests on. **[proposal]** marks something this brief suggests. Nothing marked [proposal] is decided.

## 3. What is already settled, and what is not

| Settled | Source |
|---|---|
| Registration and reports are one choice. Ending the registration is the only way to stop reports. Ending erases the owner's identity at once and never erases the [SHDR](../GLOSSARY.md#shdr). **[checked]** | `CLAUDE.md` §5.1 (SHDR); `docs/reference/data-architecture-detail.md` §5.2; `REQ-WARR-08` |
| The registration holds the token, serial, model, name, email, address, market, dates, tier and the support-contact choice. The token is `UNIQUE`. An end is final, and an identity once removed is never written back. **[checked]** | `ci/warranty/warranty_registration_schema.sql` (`warranty_registrations`, `np_warranty_released_is_final`) |
| A registration for a serial already registered under another token is a transfer: the earlier one is marked transferred and its identity removed (`REQ-WARR-07`). **[checked]** | the `warranty_transfer` trigger in the same file |
| The [warranty owner](../GLOSSARY.md#warranty-owner) is the admin pairing of the `OI-SIMFW-71` secure channel. The admin entry carries an [Ed25519](../GLOSSARY.md#ed25519) key that signs the owner's factory reset. **[checked]** | `docs/human-input/oi-priv-27-factory-reset-command.md` §14 Q10; `NP-FW-HUB-001` §2.6, §4.7.3 |
| A hold of the rear toggle clears every pairing and keeps everything else, so a new holder can become admin without a factory reset. **[checked]** | `NP-FW-HUB-001` §2.6 (`REQ-FWHUB-103`; the user, 2026-12-01) |
| The owner's records open only when the owner logs in at the [presence gate](../GLOSSARY.md#presence-gate). The first party at the gate is the owner by default. **[checked]** | `CLAUDE.md` §6.0; `OI-PRIV-89` |
| The registration dialog and the ending dialog: what each must say. **[checked]** | `REQ-SW03-23` (c) in `docs/np_sw_001.md` §5.3 |

| Not settled | Where it is open |
|---|---|
| Who the hub releases its token to, and whether the registration [API](../GLOSSARY.md#api) may ever treat the token as a credential. **[checked]** | `OI-PRIV-33` Q1 and Q3, DRAFT (`docs/human-input/oi-priv-33-warranty-token-release.md`) |
| The secure channel that would make the admin pairing real. Only the pairing table is built; no wire path adds an entry. **[checked]** | `OI-SIMFW-71`; `NP-FW-HUB-001` §2.6 |
| The owner's own backup, restore and move, and the owner page at registration. **[checked]** | `OI-PRIV-20` |
| Whether conditioning registration on reports is lawful in each launch market. **[checked]** | `OI-PRIV-102` |
| The fleet link of a new registration to the helmet's earlier SHDR. **[checked]** | `OI-PRIV-105` |

## 4. Q1: the registration call

### 4.1 What the app sends

| Field | Where the app gets it | Note |
|---|---|---|
| [Warranty token](../GLOSSARY.md#warranty-token) (32 bytes) | [GATT](../GLOSSARY.md#gatt) `WARRANTY_TOKEN` 0x0010 **[checked]** (`np_gatt_server.c`) | §A.4 (1) names it as the value sent. Today any encrypted link can read it (`OI-PRIV-33`). |
| Serial number | GATT `DEVICE_SERIAL` 0x0017 **[checked]** | The serial format is not defined **[checked]** (schema comment, `OI-PRIV-58`). §A.4 (1) says the app does not send the serial, but §A.4 (2) stores it. This brief reads (1) as "the serial is not the linkage key". **[assumed]** |
| Model | `HARDWARE_VERSION` 0x001c, or the configuration sold **[assumed]** | `device_model` is `NOT NULL` and nothing defines its values. |
| Warranty tier | `DEVICE_TIER` 0x001d **[checked]** exists, but the tier record is not in force (`OI-UPG-08`) | The schema takes `STANDARD`, `PREMIUM`, `PRO_ENTRY`, `PRO_FULL`. **[checked]** What sets it (the configuration bought, or a paid warranty) is not written anywhere. **[assumed]** |
| Name, email, address | typed by the owner | Address is nullable in the schema; name and email are not. **[checked]** |
| Market (2 letters) | chosen by the owner, or taken from the address **[proposal]** | It picks the retention period, and the registry refuses a market with no period. **[checked]** (`REQ-WARR-05` (b)) |
| Purchase date, retailer | optional, typed by the owner | nullable **[checked]** |
| Support-contact choice | an unticked box | opt-in, default off **[checked]** (`REQ-WARR-01`) |
| The owner's public key, if Q2 is A | made by the app | see §5 |

`warranty_expires` is `NOT NULL`, and `retain_until` is computed from it. **[checked]** Only one warranty term is written: [Home Premium](../GLOSSARY.md#home-premium) includes a "2yr warranty" (`docs/reference/commercial-model.md` §2.1). The other five configurations have none, and nothing maps a configuration to the schema's `warranty_tier` values. **[checked]** So the registry cannot compute `warranty_expires` for most helmets yet. This brief does not propose a term. It is a commercial figure, and would need a row in `docs/status/unjustified-choices.md` if set without a source (`CLAUDE.md` §19).

The answer is `registered`, or a refusal the app can explain: token already registered, token ended (§6), market not served, or a malformed field. **[proposal]**

### 4.2 Which service

**A separate registry service in the warranty project, never the fleet's.** **[proposal]** §A.5, as reworded under `OI-PRIV-55`, keeps the registry and the fleet in separate cloud projects with no shared [IAM](../GLOSSARY.md#iam) role. **[checked]** (`NP-FW-EMMC-002`, the note before §A.6). The fleet gateway forwards only `POST /v1/shdr` **[checked]** (`NP-INFRA-001` §3.3b), and a gateway that also read registrations would sit in both projects. The registry service writes registrations, calls `np_warranty_end`, and holds no fleet role.

### 4.3 Which encrypted path

**`CLAUDE.md` §23 does not cover the phone-to-registry leg.** **[checked]** It governs uploads to and downloads from the headset or the [control hub](../GLOSSARY.md#control-hub). The hub-to-phone reads of the token and serial are covered at the [BLE](../GLOSSARY.md#ble) link layer, and payload encryption is pending `OI-SIMFW-70`/`-71` (`NP-FW-HUB-001` §2.5, the `WARRANTY_TOKEN`/`DEVICE_SERIAL` row). **[checked]** So Q1's path is a choice about the registry's exposure, not a §23 conformance question.

| | Path | What the registry sees | Cost |
|---|---|---|---|
| **P1** | **[HTTPS](../GLOSSARY.md#https) ([TLS](../GLOSSARY.md#tls) 1.3) direct to the registry, certificate pinned as the fleet relay is (`NP-INFRA-001` §3.5), and an edge that logs no address and no request header**, mirroring `REQ-SHDR-06` | the phone's address, beside a name and address the owner typed | Lowest. One edge config and its CI check (a copy of `ci/test_fleet_ingest_config.py`'s pattern). A requirement row is needed for the no-log rule. |
| **P2** | **[Oblivious HTTP](../GLOSSARY.md#ohttp) through the existing relay, to a second gateway with its own key, in the warranty project** | not the phone's address | A second gateway deployment and key, a second key-configuration build setting in each app, and key rotation twice over (§3.3c is not built). Same relay. |
| **P3** | A web form on NeurOne's site, the owner pasting the token | the browser's address | No app work. The token passes through the owner's clipboard and the site, and the app cannot tie the registration to the helmet it is talking to. |

**Recommendation: P1.** **[proposal]** Oblivious HTTP exists to keep the network address away from a record that names no one (`NP-INFRA-001` §3.3a). A registration names its owner in its body, so hiding the address adds little; the address mostly duplicates the postal address. P2 is worth its cost only if you want the registry never to see an address at all, including on the end request (§5), which carries no identity. If you choose P1, say so; the no-log edge rule then becomes a requirement.

## 5. Q2: proving the owner is the owner when ending a registration

Ending is destructive and final. It erases the owner's identity and stops reports, and nothing can bring the identity back (`REQ-WARR-08` (a); `np_warranty_released_is_final`). **[checked]** A false end harms the owner: they lose predictive-maintenance contact and must register again (§6). The token cannot be the proof while any paired phone can read it (`OI-PRIV-33` §3, harm 2). **[checked]**

| | Option | Who can end | Cost | Depends on |
|---|---|---|---|---|
| **A** | **An owner key held by the registry.** At registration the owner's app makes an Ed25519 key pair, sends the public half, and keeps the private half in the warranty owner's store (`REQ-SHDR-10`), sealed under the owner's key and opened only at the owner's login (§6.0). The end request is signed by it. The registry stores the public key in the registration, removes it with the identity, and refuses an end it cannot verify. | whoever holds the owner's store: the owner, logged in, on any device their store has moved to | One column and one verification in the registry service; key generation and signing in `common/npps-core` ([Rust](../GLOSSARY.md#rust), `CLAUDE.md` §22; Ed25519 is already there, for example in `reset_blob.rs` and `tier_record.rs`). The key moves with the owner's move, which is not built (`OI-PRIV-20`). A lost store needs B as a fallback. | Nothing outside this item. Works without the helmet, so an owner who sold or lost it can still end. |
| **B** | **The registered email.** The end request triggers a message to the registered email, and the end happens when its link is followed. | whoever controls the owner's mailbox | A mail sender, a one-time link with an expiry, and a page. The end is no longer "at once" from the owner's tap, so the `REQ-SW03-23` (c) wording would need to say "when you confirm by email". The expiry is a figure with no derivation (`CLAUDE.md` §19). | A mail service for the registry, which is also what `REQ-WARR-09` (d)'s broadcast needs. |
| **C** | **The admin pairing.** The hub, on an admin session, signs the end with a helmet-held key, or the app signs it with the admin pairing's Ed25519 key, which the registry would learn at registration. | the admin pairing's phone, with the helmet present | No helmet-held signing key exists (`OI-PRIV-106` (2) needs one for recalls). The admin key is per phone, so a replaced phone or a physical pairing reset (`REQ-FWHUB-103`) leaves the registry trusting a key nobody holds. Needs the helmet, so an owner without it cannot end. | `OI-SIMFW-71` built; `OI-PRIV-33` option A. |
| **D** | **The token as the proof.** | anyone who has paired with the helmet | Nothing to build. A patient on a clinic helmet, or a borrower, can end the owner's registration and erase it. | `OI-PRIV-33` Q3 answered "yes", which that brief recommends against. |

**Recommendation: A, with B as the recovery path, and no end by token (D).** **[proposal]** A is the only option that matches §6.0's own rule that the owner's records open only at the owner's login, needs no helmet and no part that is not already being built, and gives the registry a key that names no one. B covers a lost store at the cost of a slower end. C ties a cloud record to a per-phone key that a physical reset was designed to discard. Choosing A or B is consistent with answering `OI-PRIV-33` Q3 "never". Choosing D is that question's "yes".

**How this ties to `OI-PRIV-33` and `OI-SIMFW-71`.** **[checked]** for the facts, **[proposal]** for the link. Registration itself still needs the token, and `OI-PRIV-33` option A would release it only to the admin pairing. So in practice only the owner could register. Ending under A does not need the token or the pairing at all. The admin pairing decides who may **start** a registration; the owner key decides who may **end** it.

**What the registry may answer by token.** Under A and B, the registry answers nothing about a registration to a request that carries only a token: no read-back, no change, no claim. **[proposal]** That is `OI-PRIV-33` Q3's "never", applied to this API.

## 6. Q3: registering again without a factory reset

Today a helmet keeps its token until a factory reset (`NP-FW-EMMC-002` §A.3, §A.6), the hub never overwrites a token it can read (§A.3 implementation note), the registry's token is `UNIQUE`, and an ended registration is final. **[checked]** So a second registration under the same token is refused. That fails closed, which is right until you decide. Three cases hit it. **[checked]** for the mechanics, **[assumed]** for how often each happens:

1. The owner ends the registration and later wants it back.
2. A helmet is sold without a factory reset. The buyer holds the rear toggle to clear the pairings (`REQ-FWHUB-103`), pairs as admin and registers. If the seller never ended, the token is still the seller's live registration. If the seller did end, the token is ended.
3. A clinic changes its registered contact.

A factory reset is not a fair price for any of these. It is owner-only and erases every user's [UHDR](../GLOSSARY.md#uhdr) on the helmet unless the owner exports it (`NP-FW-EMMC-002` §B.2, Rev 16). **[checked]**

| | Option | Cost | What it keeps |
|---|---|---|---|
| **A** | **The helmet takes a new token on an owner-signed command, without a reset.** The admin pairing signs a "new token" blob, a third blob kind beside the reset blob (`NP-FW-HUB-001` §4.7). The hub draws a new token and keeps every other record. The app then registers the new token. A new registration for the same serial under a new token is already a transfer (`REQ-WARR-07`), so case 2's seller's identity leaves the registry with no new registry code. | Firmware: a blob kind, its verifier and host tests, on the reset blob's pattern. It changes the §A.3 rule that a readable token is never replaced, for an explicit owner command only. The fleet history splits at the new token, which is `OI-PRIV-105`'s problem already (a factory reset splits it the same way). Needs the `OI-SIMFW-71` channel. | One token, one registration; an end stays final; nothing in the registry changes. |
| **B** | **The registry admits a new registration under the old token.** The token becomes unique among live registrations only, and an ended or transferred row may share it. | The registry's key changes from the token to the registration. Claims and notes are keyed by token **[checked]** (`warranty_claims.warranty_token`), so an ended owner's claims, and their free-text notes, would become joinable to the next owner's identity through the shared token. That re-links what `REQ-WARR-08` (c) says names no one, and it puts one person's claim notes beside another person's name. Avoiding that means re-keying claims by registration: a larger schema change and its tests. `np_warranty_end(token)` would need to say which row. | Needs no firmware and no secure channel. |
| **C** | **Keep it refused. Re-registering needs a factory reset.** | Nothing to build. Cases 1 to 3 cost every user their data on the helmet, or an export. The buyer in case 2 cannot register at all until the seller's owner-only reset, which needs the seller. | The registry as built. |

**Recommendation: A, triggered when the registry answers "token ended" or "token already registered".** **[proposal]** The app, on an admin session, asks the owner whether to give the helmet a new token, explains that the helmet's earlier reports stay with its old token until `OI-PRIV-105` links them, then sends the signed blob and registers the new token. A keeps every registry invariant PR #1318 built and tested. B reopens the link that ending was ruled to remove. Until the secure channel exists, C is what happens. It needs no decision to stay in place.

## 7. Q4: when the registry cannot be reached

Registration and reports are one choice, so reports must not start before the registry confirms. Otherwise a helmet would report under a contract that does not exist. **[checked]** (`OI-PRIV-104` text; §5.2). Ending must stop reports at once (`REQ-WARR-08`). **[checked]**

**Registering, offline:**

| | Option | Cost |
|---|---|---|
| **R-A** | **Online only.** The dialog sends, waits for `registered`, and only then turns reports on. Unreachable means "Could not reach NeurOne. Nothing was registered and reports stay off. Try again." Nothing is kept. | Simplest. The owner may have to type the form again. |
| **R-B** | **Queue it.** The form is kept, sealed in the owner's store, and sent at the next connection. The screen shows "Registration pending: reports are off until NeurOne confirms". | Personal data is kept on the phone, waiting, in the owner's tier. A retry policy and a pending state in the [UI](../GLOSSARY.md#ui). |

**Ending, offline:**

| | Option | Cost |
|---|---|---|
| **E-A** | **Stop locally at once, queue the end.** The app stops reports on this install at once, keeps the signed end request in the owner's store and sends it until the registry answers. The dialog's wording becomes conditional: "Reports have stopped. Your record will be erased as soon as NeurOne receives this. We will keep trying." The screen shows "Ending pending" until confirmed. | The `REQ-SW03-23` (c) wording ("is erased at once") needs an offline variant. New keys in all eleven locales (`CLAUDE.md` §17). |
| **E-B** | **Online only.** Unreachable means nothing changes and reports continue. | The owner who chose to stop keeps reporting. That contradicts "the only way to stop reports" being available to them. |

**Recommendation: R-A and E-A.** **[proposal]** R-A keeps no identity waiting on the phone. E-A moves toward less data at once (an erase is not a weakening, `CLAUDE.md` §5.1) and is truthful about when the registry acts. Both state on screen what has and has not happened, which is the false-claim risk `OI-PRIV-104` names.

## 8. Q5 (found while writing): what stops the reports once a registration ends

**[checked]** The gate is per install and per helmet (`REQ-SHDR-08`). Every phone that granted it can upload for the helmet. The fleet ingest holds no role that reads the registry (`NP-INFRA-001` §3.3), so it cannot know a token's registration has ended. `NP-INFRA-001` §3.4 item 4 says the fleet "should" refuse tokens that were not registered. That requires the knowledge §3.3 keeps from it, and nothing builds it. So under the design as written, ending a registration on the owner's phone stops that phone's reports only.

| | Option | Cost |
|---|---|---|
| **S-A** | **The registry publishes the set of live tokens, one way, to the fleet ingest**, which refuses an upload under a token not in it. Tokens only: no identity crosses. | A one-way export between the two projects, which §A.5 (as reworded) admits for a stated purpose with Privacy Lead sign-off. It makes §3.4 item 4 buildable and closes injection under unregistered tokens. The ingest must still answer `400` so the phone stops (a staged record is kept and retried today on any non-`2xx`, §3.3, which would need a "drop" answer). |
| **S-B** | **The app asks the registry for its token's state** before each upload and drops the record if the registration has ended. | Every install's upload makes a registry request that carries the token. That is a read by token, which §5 recommends the registry never answer. |
| **S-C** | **Accept: ending stops this install's reports only**, and say so in the ending dialog. | The ruling says ending stops reports. Other phones (a clinic's patients' phones) would keep sending, now under a token that names no one. |

**Recommendation: S-A.** **[proposal]** It is the only option that makes "ending stops the reports" true without a read by token, and it gives `NP-INFRA-001` §3.4 item 4 the mechanism it lacks. It needs your answer because it adds a flow between the two projects, which `OI-PRIV-55`'s ruling put under Privacy Lead sign-off.

## 9. What is assumed

- **[assumed]** The registry is deployed as `ci/warranty/warranty_registration_schema.sql` stands. No registry is deployed anywhere.
- **[assumed]** The `OI-SIMFW-71` channel will be built as ruled. Q3 option A, and `OI-PRIV-33` option A, wait on it.
- **[assumed]** The owner's store moves with the owner (`OI-PRIV-20` (1)). Until it does, an owner who changes phone loses the Q2 option A key and needs option B.
- **[not checked]** Whether counsel accepts registration conditional on reports in each launch market (`OI-PRIV-102`). Every question here assumes the ruling stands.

## 10. What happens on an answer

Software Engineering writes the API into a controlled document (`NP-SW-001` §5.3.1 beside `REQ-SW03-23`, or a new registry specification), with requirement rows to `CLAUDE.md` §18's standard. Then `OI-PRIV-103` (1) is built against it: the one-step registration, the *End warranty registration* dialog, and the removal of `REQ-SW03-23` (b)'s switch. `OI-PRIV-104` closes when that document exists (its own close condition).

## 11. Answers received (the user, 2026-12-09)

The user replied "recommendations accepted" to this brief as written. Every recommendation of §4 to §8 is taken. No condition was attached and no rationale beyond the brief's own was given.

| Question | Answer | Recorded in |
|---|---|---|
| Q1, the registration call | **P1.** A registry service in the warranty project, never the fleet's, reached by HTTPS (TLS 1.3) with its certificate pinned. Its edge logs no address and no request header. The app sends the fields of §4.1. | `NP-FW-EMMC-002` §A.4a (1); `NP-INFRA-001` §3.3e |
| Q2, proving the owner at an end | **A with B.** An Ed25519 owner key made at registration, its private half kept in the warranty owner's store and its public half in the registration, removed with the identity. An end is signed by it. If the key is lost, the registered email recovers: the end happens when the emailed link is followed. **No end, read-back, change or claim by token alone** (this answers `OI-PRIV-33` Q3 "never" for this API; that item's Q1 stays open). | `NP-FW-EMMC-002` §A.4a (2) |
| Q3, registering again without a factory reset | **A.** The helmet takes a new token on a command signed by the admin pairing, offered when the registry answers "token ended" or "token already registered". The registry keeps one token per registration. | `NP-FW-EMMC-002` §A.4a (3); the hub's command is `OI-PRIV-108` |
| Q4, the registry unreachable | **R-A and E-A.** Registering is online only, and nothing is kept if it fails. Ending stops this install's reports at once, keeps the signed end in the owner's store and sends it until the registry answers, with wording that says the record is erased when NeurOne receives it. | `NP-FW-EMMC-002` §A.4a (4); `REQ-SW03-23` (c) |
| Q5, other installs after an end | **S-A.** The registry publishes the set of live tokens one way to the fleet ingest, which refuses an upload under any other token with an answer that tells the phone to drop the record. This is the stated-purpose flow between the two projects that `NP-FW-EMMC-002` §A.5 (as reworded) admits; the Privacy Lead's sign-off on the deployed export is still owed. | `NP-FW-EMMC-002` §A.4a (5); `NP-INFRA-001` §3.3e; `OI-PRIV-109` |

**Not decided by this answer:** the warranty term for the five configurations that have none (§4.1), raised as `OI-PRIV-110`. The email link's expiry is set when the registry is built and is registered then (`CLAUDE.md` §19).
