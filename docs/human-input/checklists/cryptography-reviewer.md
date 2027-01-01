# Checklist: the cryptography reviewer

**Who:** the independent cryptography reviewer that `OI-EMMC2-02` calls for. Not yet named.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`; **refreshed 2026-12-11** against `main` at `1c84641b`,
from each request's status line and the rulings recorded in it. Not a
[controlled document](../../GLOSSARY.md#controlled-document); see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (2)

- [ ] **`OI-PRIV-82`**, fleet ([SHDR](../../GLOSSARY.md#shdr)) fields now that a record is linked to a named [warranty owner](../../GLOSSARY.md#warranty-owner): [oi-priv-82-shdr-fields-linked-to-named-owner.md](../oi-priv-82-shdr-fields-linked-to-named-owner.md). *Q10 A and Q11 B ANSWERED 2026-12-24 by the user; carried out under `OI-PRIV-118`, whose (2) (the commitment, the [transfer secret](../../GLOSSARY.md#transfer-secret), the claim and the helmet's challenge) is yours once designed. Q1 to Q9 (revised 2026-12-25) ask nothing of you.*
  - **Asked of you:** the constructions of §10.2 (`OI-PRIV-118` (2)) under `OI-EMMC2-02`: the registry's commitment `c` to the [helmet ID](../../GLOSSARY.md#helmet-id) under a 256-bit owner secret, the [transfer secret](../../GLOSSARY.md#transfer-secret) `e` the helmet keeps, the owner-signed claim that opens `c`, and the helmet's signed challenge.
  - **Others:** [the principal](../../GLOSSARY.md#the-principal) (lead, Q1 to Q9); the Privacy Lead; Quality and Regulatory (Q9); Software (`OI-PRIV-118`).
- [ ] **`OI-PRIV-73`**, post-quantum key exchange: [oi-priv-73-post-quantum-key-exchange.md](../oi-priv-73-post-quantum-key-exchange.md). *DRAFT, not sent.*
  - **Asked of you:** Q2, whether the phone-to-phone migration link follows [the principal](../../GLOSSARY.md#the-principal)'s answer for the helmet channel; Q3, whether the [System Health Data Record](../../GLOSSARY.md#shdr) (SHDR) fleet upload ([HPKE](../../GLOSSARY.md#hpke) with [X25519](../../GLOSSARY.md#x25519)) changes now or follows the relay ecosystem; Q4, whether firmware signature verification ([Ed25519](../../GLOSSARY.md#ed25519)) is made replaceable or hybrid before the first production key.
  - **Others:** the principal (Q1, the helmet channel).


## Partly answered: what is left for you (4)

- [ ] **`OI-PRIV-35`**, the [UHDR](../../GLOSSARY.md#uhdr) key and [Argon2id](../../GLOSSARY.md#argon2): [oi-priv-35-uhdr-xts-key-and-argon2id.md](../oi-priv-35-uhdr-xts-key-and-argon2id.md). *Q1 answered 2026-11-23; Q2 settled 2026-11-24 (option C).*
  - **Left for you:** confirm Q2's two-stage Argon2id for the User Health Data Record (UHDR) key (64 MiB on the phone, 256 KiB on the hub; §2.5); Q3, confirm or replace the built back-off (5 free attempts, then 30 s doubling to 24 h); Q4, whether the failed-attempt count should be anchored in something an [eMMC](../../GLOSSARY.md#emmc) rewrite cannot reset.
  - **Others:** the principal (the "is it a weakening" part of Q2, and Q5).
- [ ] **`OI-PRIV-59`**, one install, several wearers: [oi-priv-59-one-install-several-wearers.md](../oi-priv-59-one-install-several-wearers.md). *ANSWERED 2026-12-09 by the user (Q1 to Q6); the wraps' constructions are yours (`OI-EMMC2-02`).*
  - **Left for you:** the constructions of each app profile's two wraps under `OI-EMMC2-02`: the profile key under the person's device credential or passphrase, and under a recovery code of at least 128 bits made when the profile is created (`NP-SW-001` `REQ-SW03-47` (c) to (e)), as on the helmet (`NP-FW-EMMC-002` §C.8.2).
  - **Others:** the principal (lead); the App Lead.
- [ ] **`OI-PRIV-83`** (2) to (4), the `guest` holder, its key and what a profile's records are said to prove: [oi-priv-83-guest-holder-key-and-statements.md](../oi-priv-83-guest-holder-key-and-statements.md). *PARTLY ANSWERED 2026-12-08 by the user: A for Q1 to Q5.*
  - **Left for you:** Q1's construction under `OI-EMMC2-02`: the guest key `GK` wrapped under the fused key alone, with no credential, as the helmet store key is (`NP-FW-EMMC-002` §C.8.3). The user answered Q1 A on 2026-12-08.
  - **Others:** the principal (lead); Firmware (Q1, Q3); the Privacy Lead (Q2, Q4); Clinical and Regulatory (Q5).
- [ ] **`OI-PRIV-89`**, the [warranty owner](../../GLOSSARY.md#warranty-owner) role and login on a shared install: [oi-priv-89-owner-role-and-login.md](../oi-priv-89-owner-role-and-login.md). *ANSWERED 2026-12-09 by the user (Q4 A among the rest); the construction is yours.*
  - **Left for you:** Q4's construction under `OI-EMMC2-02`: an owner key wrapped under the role holder's own credential directly (not under the profile key; for a company's owner-only profile, the warranty owner credentials its agents share) and under the holder's profile recovery code, re-wrapped at a hand-over, with the upload's fields under a separate key the device releases.
  - **Others:** the principal (lead); the App Lead.
