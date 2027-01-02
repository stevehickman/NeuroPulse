# Rust Crates SOUP Inventory — Shared NPPS Core (Companion Apps)

**Project:** NeurOne

**Document:** NP-SOUP-RUST-001

**Revision:** 36

**Date:** 2027-01-01

**Status:** DRAFT

**Effective Date:** —

**Author:** NeurOne Software Engineering

**Approved By:** — (DRAFT, not approved)

**References:** [`common/Cargo.lock`](../common/Cargo.lock) (the pin), [`common/npps-core/Cargo.toml`](../common/npps-core/Cargo.toml) (the direct dependencies), [`NP-SOUP-BTLE-001`](np_soup_btle_001.md) (the other Rust record, and the method precedent), [`NP-SOUP-LFS-001`](np_soup_lfs_001.md) and [`NP-SOUP-CMSIS-001`](np_soup_cmsis_001.md) (method precedent), [`NP-SW-001`](np_sw_001.md) §9.4 (the firmware SOUP register, which this record does not extend), [`CLAUDE.md`](../CLAUDE.md) §20

**Related Issues:** GitHub #569 (packages 6c, 6d), `OI-NPPS-CORE-01`

**Gate:** G2

**IEC 62304 Class:** B, following the app items the core serves. See §3.

**Supersedes:** None

**Change Summary:** Rev 14 — `ed25519-dalek` gains a use, with no new crate and no version change: `tier_record.rs` verifies the tier-identity record the factory step writes (`REQ-UPG-04`, GitHub #569 package 8). It uses the plain `verify`, not `verify_strict`, because it mirrors the safety MCU's Monocypher check (a record the module calls valid is one the unit calls valid); signing is in its tests only. Rev 13 (2026-10-28) — `sha2` and `hmac` gain a use, with no new crate and no version change: the AWS Signature Version 4 signer for the S3 cloud adapter (`sigv4.rs`, GitHub #566). Rev 12 (2026-10-27) — the reference to the Gradle build that drives the host and device builds of the core now reads `common/core/build.gradle.kts` (`:core` moved out of `app/android`, CLAUDE.md §20). No crate changed. Rev 11 (2026-10-27) — new §6.1a: the OSV finding GHSA-qwgh-2vcv-g2f7 on `block-buffer` 0.10.4 is accepted with a recorded reason and an expiry (`common/osv-scanner.toml`, `UC-109`), because `spake2` has no stable release on the next crypto generation. Rev 10 (2026-10-20) — the Oblivious HTTP checks owed by Rev 9 are done (`OI-FLEET-01`, `REQ-SHDR-07` (h)): **RustSec re-run** with `cargo audit` 0.22.2 against the advisory database at commit `999ec89` (2026-10-17, 1,338 advisories): `common/Cargo.lock` (162 packages, the lock file's whole tree including `btle-jni`'s) and `infra/fleet/gateway/Cargo.lock` (92) each report **0 vulnerabilities and 0 warnings**. Three of the eight crates added in Rev 9 have advisories in the database (`rand_core`, `chacha20`, `zeroize_derive`; the other five none), all fixed before the pinned versions (§6.1). **Published vectors** (RFC 9180 A.1.1, RFC 9458 Appendix A) and an **interoperability test against Mozilla's `ohttp` 0.7.2** (a dev-dependency of the gateway crate only, never shipped; MIT OR Apache-2.0; `rust-hpke` backend) now exist (§6.2). Rev 9 (2026-10-19) — Oblivious HTTP for the fleet upload joins the core (`OI-FLEET-01` (1), `REQ-SHDR-07`, `CLAUDE.md` §22): `hpke` 0.13.0 (RFC 9180, default features off; `alloc`, `x25519`) seals the request to the gateway's key, and `rand_core` 0.9 (named `rand_core09`, because `hpke` takes that version's traits) carries the host's entropy to it. Eight crates join the tree: `hpke`, `rand_core` 0.9.5, `x25519-dalek`, `chacha20poly1305`, `chacha20`, `poly1305`, `getrandom` and `zeroize_derive`; **61** crates now (was 53). `chacha20poly1305` is a dependency of `hpke` with its default features, which turns on `getrandom`, and `aes-gcm`'s entry above no longer keeps `getrandom` out of the tree. A `wasm32-unknown-unknown` build has no operating-system entropy, so the core registers a `getrandom` source that always refuses (`ohttp.rs`, target-specific in `Cargo.toml`); the core asks for no entropy of its own. **The RustSec scan was not re-run** (`cargo audit` is not installed where this was written): §6.1 describes Rev 4's scan and says nothing about the eight. The gateway in `infra/fleet/gateway` is a separate crate with its own lock file that depends on the core by path and adds `serde_json` only. Rev 8 (2026-10-17) — the iOS app derives its device-bound UHDR key with the core too (`OI-SOUPKT-01`, `CLAUDE.md` §22): the vendored PHC Argon2 is deleted. A known-answer test (`bundle_key.rs`) pins the core's output to what that vendored reference derived for the same inputs, so an existing key is unchanged. No crate changed. Rev 7 (2026-10-17) — `common/Cargo.lock` is also read by OSV-Scanner in `.github/workflows/dependency-scan.yml` (`OI-SOUPKT-01` item 2), on a dependency change and weekly, so §6.1's `cargo audit` is no longer the only scan. No crate changed. Rev 6 (2026-10-17) — SHA-2 and Ed25519 for every platform (issue #569 package 6w, `OI-SOUPKT-01`, `CLAUDE.md` §22): `ed25519-dalek` 2.2.0 (default features off; `alloc`, `zeroize`) signs and verifies, and the core's `sha256`, `sha512`, `ed25519PublicKey`, `ed25519Sign` and `ed25519Verify` operations replace the Kotlin Ed25519 (a TweetNaCl port that was not constant-time) and SHA-2 that `:core` carried. Verification is `verify_strict`. Six crates join the tree as its dependencies: `ed25519`, `signature`, `pkcs8`, `spki`, `der`, `const-oid`; **53** crates now (was 46). `cargo audit` re-run on `Cargo.lock` (1,334 advisories, 154 crates): no vulnerability. Rev 5 (2026-10-17) — the core derives the UHDR key too (`derive_uhdr_key`, issue #569 package 6v): the same `argon2` crate at the same cost with 64 bytes out, so the Kotlin app needs no Argon2 library of its own. No dependency changed; the argon2 row's role is amended and `REQ-SW03-08` now has a core test. Rev 4 (2026-10-16) — the direct-link pairing joins the core (issue #569 package 6t): `spake2` 0.4.0 (SPAKE2 over Ed25519, the password-authenticated key exchange that lets an 8-digit code pair two phones), `hmac` and `hkdf` (the key confirmation and the directions' keys) and `rand_core` (the randomness trait SPAKE2 asks for, fed from the driver's bytes) become direct dependencies; `curve25519-dalek` 4.1.3, `curve25519-dalek-derive` and `fiat-crypto` come with `spake2`. Inventory regenerated (46 crates, was 40) and the RustSec scan re-run against 1,329 advisories (147 packages in the lock file): 0 vulnerabilities. `spake2` has no known-answer test in this repository and no independent review of its use was done (§6.2). Rev 3 (2026-10-15) — the NFKC corpus owed under `unicode-normalization` (§6.3) is built (issue #569 package 6i): `app/NeurOneShared/TestData/nfkc-corpus.json`, 29 known answers from the Unicode Standard written by hand plus the boundary cases of the 12-character floor, run by the core and by Kotlin, Swift, C# and the web through their binding, so it checks the crate's tables and that each platform hands the core the same code points. No dependency changed. Rev 2 (2026-10-15) — `argon2` 0.5.3 joins the core (issue #569 package 6f): the Argon2id derivation of the bundle key now runs once in the core instead of once per app, so the dependency moves from each app's own library to this record. `zeroize` becomes a direct dependency. Inventory regenerated (40 crates, was 34) and the RustSec scan re-run (0 advisories). The argon2 crate is checked against the RFC 9106 test vector by a test in `bundle_key.rs`, which closes the "no known-answer test" gap for it (§6.2). Rev 1 (2026-10-14) — first issue. Written when `aes-gcm` and `unicode-normalization` joined the core (issue #569 packages 6c and 6d), which made the absence of any record of the core's Rust dependencies a gap: until then the core linked `serde_json` and `sha2` and no document listed them. Inventory regenerated from `common/Cargo.lock` with `cargo metadata --locked`; RustSec scan run (0 advisories). The rest of the anomaly evaluation is not done (§6.2), and the record says so.

**Review Cadence:** On any change to `common/Cargo.lock` that touches the tree below, and at G2

---

## 1. What this record is, and is not

`neurone-npps-core` (`common/npps-core`) is the one implementation of the [NPPS](GLOSSARY.md#npps) parser, the descriptor compiler, the protocol
identity hash, the protocol library rules and the migration and backup rules, shared by the web, Android, iOS, Windows and
simulator builds (`CLAUDE.md` §20). It is built three ways: to [WebAssembly](GLOSSARY.md#webassembly) (`scripts/build-npps-wasm.sh`), behind [JNI](GLOSSARY.md#jni)
(`common/npps-jni`, Android and the desktop [JVM](GLOSSARY.md#jvm)) and behind a C [ABI](GLOSSARY.md#abi) (`common/npps-ffi`, a static library for iOS and a
dynamic one for Windows). Everything those three crates link that [NeurOne](GLOSSARY.md#neurone) did not write is [SOUP](GLOSSARY.md#soup). This record **lists** that
SOUP and records what has and has not been checked about it.

`neurone-btle-jni` is a different crate with a different tree and has its own record (`NP-SOUP-BTLE-001`). The `jni` crate
appears in both trees and is listed in both.

**Done and not done:** §6 records what the anomaly evaluation covered and what it did not. The coverage is partial and the
record says so, so it does not read as "no known hazardous anomaly".

## 2. Direct dependencies

The core (`common/npps-core/Cargo.toml`) names fifteen third-party crates, and the first-party `neurone-npps-boot` (§2b) and `neurone-npps-channel` (§2c). The [FFI](GLOSSARY.md#ffi) crate adds none to the tree: it names `zeroize` directly (`common/npps-ffi/Cargo.toml`, `OI-PRIV-12`), the version the core already pins, to wipe a buffer in `npps_free`. The JNI crate adds `jni`.

| Crate | Version | Features | Role in the core | Licence |
|-------|---------|----------|------------------|---------|
| serde_json | 1.0.157 | default | Every operation of the core takes and returns [JSON](GLOSSARY.md#json) (`api.rs`, `library.rs`, `migration.rs`, `bundle_key.rs`); also a build dependency, reading `common/npps/constants.json` | MIT OR Apache-2.0 |
| sha2 | 0.10.9 | default (and default features off in `neurone-npps-boot`, §2b) | [SHA-256](GLOSSARY.md#sha-256): the protocol identity hash (`identity.rs`), the bundle hash a migration claim and confirmation carry, the recovery code's check characters, the SHA-256 of the canonical request in the [AWS](GLOSSARY.md#aws) Signature Version 4 signer (`sigv4.rs`), and the hub pairing's transcript hash (`hub_pairing.rs`) | MIT OR Apache-2.0 |
| aes-gcm | 0.10.3 | `aes`, `alloc`, `zeroize` (added for `SWR-MG-28` (c): the cipher wipes its key schedule and GHASH key when dropped; it enables `aes/zeroize` and links no crate that was not already in the tree); default features **off** | AES-256-GCM sealing and opening of a migration or backup bundle (`migration.rs`, `SWR-MG-02`), and of the keys and the answer the hub pairing exchanges (`hub_pairing.rs`). Default features are off so the `getrandom` crate is not linked: the WebAssembly build stays free of a random source, and the core takes its key and nonce as arguments | Apache-2.0 OR MIT |
| argon2 | 0.5.3 | `alloc`, `zeroize`; default features **off** (no `std`, no `password-hash` string [API](GLOSSARY.md#api), no `rand`) | [Argon2id](GLOSSARY.md#argon2) ([RFC 9106](GLOSSARY.md#rfc-9106), version 0x13) at the fixed cost of the bundle key: 64 MiB, 4 passes, 1 lane, 32 bytes out (`bundle_key.rs`, `derive_key`, `SWR-MG-02`). One implementation for every app; the device-bound [UHDR](GLOSSARY.md#uhdr) key is derived here too on Kotlin (`derive_uhdr_key`, 64 bytes out, `REQ-SW03-08`); the Swift app uses it too since Rev 8, and its vendored PHC argon2 is gone; a known-answer test pins the output to that reference (`NP-FW-EMMC-001` §6). Pulls `blake2`, `base64ct` and `password-hash` | MIT OR Apache-2.0 |
| zeroize | 1.9.1 | default | The derived key and the secret are `Zeroizing` buffers, cleared when dropped (`bundle_key.rs`). Since `SWR-MG-28` (`OI-PRIV-12`): so are a key decoded from a request (`at_rest.rs`, `archive.rs`, `migration.rs`, `link.rs`), a normalised passphrase (`bundle_key.rs`), the AWS signing-key chain (`sigv4.rs`), the pairing's random bytes and keys (`link.rs`), and the hub pairing's code and keys (`hub_pairing.rs`); and **`common/npps-ffi` names the crate directly**, to overwrite a buffer in `npps_free` before releasing it. What it does not reach: a `String` or `Vec` that grew by reallocating before it was wrapped, a JSON value, and anything on the far side of the boundary **Also a direct dependency of `common/npps-jni`** (same version, same lock entry), which wipes the copy of the secrets it reads from a Java array (`SWR-MG-32`); and the allocator both binding libraries install wipes every block with it (`wipe_alloc.rs`, `SWR-MG-28` (g)) | Apache-2.0 OR MIT |
| unicode-normalization | 0.1.25 | default | Unicode [NFKC](GLOSSARY.md#nfkc) of a passphrase before it becomes a key secret (`bundle_key.rs`, `SWR-MG-02`). The crate's tables are Unicode 17.0.0 | MIT OR Apache-2.0 |
| qrcodegen | 1.8.0 | default (no dependencies of its own) | The [QR code](GLOSSARY.md#qr-code) of a creator's public key (`qr.rs`, `qrEncode`, `REQ-NPPS-42`): the text becomes a square of dark and light modules at error-correction level Medium, and the screens draw the modules | MIT |
| rqrr | 0.11.0 | default features **off** (no `image` crate); brings `g2p` (with proc-macro crates `g2gen`, `g2poly`), `lru`, `hashbrown` and `foldhash` | Reading the QR code of a colleague's key from one camera picture (`qr.rs`, `qrDecode`, `REQ-NPPS-44`): the picture's brightness bytes go in and the text of the first code that reads comes out. It never acts on the text | MIT OR Apache-2.0 (the part derived from quirc is ISC) |
| spake2 | 0.4.0 | default features **off** | [SPAKE2](GLOSSARY.md#spake2) over [Ed25519](GLOSSARY.md#ed25519) (the `Ed25519Group`), the password-authenticated key exchange of the direct-link pairing: the 8-digit code is the password, and a wrong guess gives an attacker one guess per session and nothing to test offline (`link.rs`, `SWR-MG-10`). The core calls the `_with_rng` entry points only, with the driver's bytes, so the crate's own operating-system randomness is never used. **Also the hub pairing** (`hub_pairing.rs`, `OI-SIMFW-71` stages 1 and 2, NP-SIM-FW-001 §38): the code printed with the hub is the password, by the same entry points with the caller's random source. **Prototype grade there** ([the principal](GLOSSARY.md#the-principal), 2026-11-13, design question 4: unreviewed crates for a prototype only, and an independent review before the first shipped release); the crate's README says it has never had an independent audit. It follows draft-irtf-cfrg-spake2-10 and python-spake2, not [RFC 9382](GLOSSARY.md#rfc-9382)'s key schedule, and it does not wipe the password or its secret scalar when dropped: the binding crates' allocator does (`wipe_alloc.rs`) | MIT OR Apache-2.0 |
| rand_core | 0.6.4 | default | The `RngCore` and `CryptoRng` traits `spake2` asks for; the core implements them over the bytes the driver gave (`link.rs`, `Given`), and the hub pairing takes its caller's random source as them (`hub_pairing.rs`) | MIT OR Apache-2.0 |
| hpke | 0.13.0 | `alloc`, `x25519`; default features **off** (no `p256`, no `std`) | [HPKE](GLOSSARY.md#hpke) ([RFC 9180](GLOSSARY.md#rfc-9180)) for [Oblivious HTTP](GLOSSARY.md#ohttp) ([RFC 9458](GLOSSARY.md#rfc-9458)): [DHKEM](GLOSSARY.md#dhkem)([X25519](GLOSSARY.md#x25519), HKDF-SHA256) with HKDF-SHA256 and AES-128-GCM seals the fleet upload to the gateway's key and opens it at the gateway, and exports the secret the answer is sealed under (`ohttp.rs`, `REQ-SHDR-07`). The ephemeral key comes from the host's entropy, never from the operating system | MIT OR Apache-2.0 |
| getrandom (`wasm32` only) | 0.2.17 | `custom` | Not used for entropy: `hpke`'s dependency `chacha20poly1305` asks `getrandom` for an operating-system source, which a `wasm32-unknown-unknown` build lacks, so the core registers one that always refuses (`ohttp.rs`). The core takes no entropy from the platform | MIT OR Apache-2.0 |
| rand_core (as `rand_core09`) | 0.9.5 | default features off | The `RngCore` and `CryptoRng` traits of the version `hpke` takes; `ohttp.rs` implements them over the 32 bytes the host supplied and stops rather than repeat them | MIT OR Apache-2.0 |
| hmac | 0.12.1 | default (and default features off in `neurone-npps-boot`, §2b) | HMAC-SHA-256 over the two SPAKE2 messages: each phone's proof that it holds the shared key (`link.rs`), each side's proof in the hub pairing (`hub_pairing.rs`), and the key chain and the signature of the AWS Signature Version 4 signer (`sigv4.rs`; checked against four of Amazon's published S3 signing examples) | MIT OR Apache-2.0 |
| hkdf | 0.12.4 | default | HKDF-SHA-256: the two directions' keys of the sealed link, from the shared key (`link.rs`); the proof key and the two directions' keys of the hub pairing (`hub_pairing.rs`) | MIT OR Apache-2.0 |
| ed25519-dalek | 2.2.0 | `alloc`, `zeroize`; default features **off** (no `std`, no `rand_core`, no `pkcs8` or `serde` feature) | Ed25519 ([RFC 8032](GLOSSARY.md#rfc-8032)): the public key of a seed, the signature of the hub descriptor's signed region, and the strict verification of a [study descriptor](GLOSSARY.md#study-descriptor)'s signature (`primitives.rs`), and the signature and strict verification of a superseded notice, with its key id the SHA-256 of the public key (`current_device.rs`, `SWR-MG-34`, `OI-PRIV-68`; no new crate and no new version). Verification uses `verify_strict`, which also refuses a weak or small-order key, **except in `tier_record.rs`**, which refuses a small-order key itself (`is_weak`) and then uses the plain `verify`. It accepts only records that the [safety MCU](GLOSSARY.md#safety-mcu)'s Monocypher check also accepts, and it accepts every genuine one. It is not the same check: Monocypher's is cofactored, so the [MCU](GLOSSARY.md#mcu) also accepts some signatures that this one refuses. No genuine record carries one (`OI-UPG-10`). The secret is created inside the call from a seed the driver supplied, and the signing key is zeroized when dropped | BSD-3-Clause |
| x25519-dalek | 2.0.1 | default features **off**; no feature of its own (`hpke` already brings this version, with `static_secrets`) | The bare X25519 function of RFC 7748 and its base point, for the hub pairing (`hub_pairing.rs`, `OI-SIMFW-71`): each side's static public key, and the static-static secret with which each proves it holds the key it sends. Named directly on 2026-12-11, and by `neurone-npps-channel` (§2c) instead of the core since 2026-12-27, with `zeroize` on; the version is unchanged. RUSTSEC-2026-0620 does not reach x-only multiplication (§6.1b). **Prototype grade there** (design question 4) | BSD-3-Clause |

**The hub pairing is prototype grade** (`hub_pairing.rs`; the principal, 2026-11-13, `OI-SIMFW-71` design question 4): of the crates it uses (`spake2`, `x25519-dalek`, `hkdf`, `hmac`, `sha2`, `aes-gcm`, `zeroize`, `rand_core`), only `aes-gcm` has a stated audit, and none of it ships before the independent review. It adds no crate and no version to the tree: `x25519-dalek` 2.0.1 was already in it through `hpke`, and `neurone-npps-channel` names it. The session after the pairing uses `clatter` (§2c).

The JNI crate (`common/npps-jni`) also links `jni` 0.21.1 (MIT / Apache-2.0), the JNI surface. The first-party core contains
no `unsafe` block; the FFI and JNI crates do, at the foreign-function boundary, as that is what they are.

### 2b. The bootloader's crate, `neurone-npps-boot` (`OI-SW02-01`)

`common/npps-boot` is first-party: the [RPMB](GLOSSARY.md#rpmb) frame MAC, HMAC-SHA256, written once for the hub bootloader and for the
core's factory model (`rpmb_provision.rs`), because [the principal](GLOSSARY.md#the-principal) chose `no_std` [Rust](GLOSSARY.md#rust) for the bootloader's MAC on
2026-12-10 (`OI-SW02-01`, `CLAUDE.md` §22). It names two crates, both already listed in §2 and §5 at the same versions,
so it adds no crate to the tree: **`hmac` 0.12.1 and `sha2` 0.10.9, each with default features off** (no `std`). On
`thumbv7em-none-eabihf` the tree it links is `hmac`, `sha2`, `digest`, `block-buffer`, `crypto-common`,
`generic-array`, `typenum`, `subtle` and `cfg-if` (`cargo tree --target thumbv7em-none-eabihf`, 2026-12-10; the
bootloader builds for the [STM32N657](GLOSSARY.md#stm32n657)'s `thumbv8m.main-none-eabihf` since 2026-12-22, NP-SW-CI-001 §4.18, from the same lock file;
`cpufeatures` is an x86 and aarch64 dependency only).

**This is the first use of this record's crates on the helmet.** The bootloader ([SW-02](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04), Class B) links the crate as a
static library, built by `firmware/bootloader/CMakeLists.txt` with `--locked` and the `bootloader` profile (opt-level
"s"). The firmware SOUP register, `NP-SW-001` §9.4, has a row for it that points here. The crate's own `unsafe` is the C
entry `np_rpmb_hmac_sha256`, which checks every pointer and length before use. Its tests reproduce [RFC 4231](GLOSSARY.md#rfc-4231)'s
HMAC-SHA-256 vectors (`common/npps-boot/tests/rpmb_mac.rs`), and the bootloader's CI job asserts the linked image holds
no reachable panic.

**The fleet's module reference (`NP-FW-HUB-001` `REQ-FWHUB-141`, `OI-PRIV-123` (7)).** The crate also holds
`module_ref.rs`: `NP-MOD-ID-001` §4.1's `HMAC-SHA256(key, module_uid)` truncated to 16 bytes, under the per-helmet key
of `OI-PRIV-82` Q5 A, with the C entry `np_module_ref_derive`, which checks every pointer before use. It is the same
`hmac_sha256` as the RPMB MAC, so it adds no crate. The hub's image links it since 2026-12-31 (below). In the bootloader's image the symbol is unreferenced and `--gc-sections` drops it. Its values are
pinned against Python's `hmac` (`common/npps-boot/tests/module_ref.rs`).

**The [retained store](GLOSSARY.md#retained-store)'s seal, and the crate in the hub application (`NP-FW-HUB-001` `REQ-FWHUB-149`, `OI-PRIV-127`).** Since
2026-12-31 the hub's application image links the crate too, for the [transfer secret](GLOSSARY.md#transfer-secret)'s digest and for `retained.rs`: a
key derived with the RPMB key's construction, and [AES-256-GCM](GLOSSARY.md#aes-gcm) over the few records a factory reset leaves alone. It
names **`aes-gcm` 0.10.3**, already listed in §2 and §5 at the same version, with default features off and `aes` and
`zeroize` on, and without `alloc`, so no crate is added. On the part it brings `aes-gcm`, `aead`, `aes`, `ctr`, `ghash`,
`polyval`, `opaque-debug`, `inout` and `universal-hash` into the image. It is behind the crate's feature `retained`, which
the bootloader's build leaves off: built into one archive, it made the bootloader 8 KB larger and left panic paths in it
(measured 2026-12-31 with GCC 13.2.1), and without the feature the bootloader's image is the size it was. The seal is
checked against Test Case 16 of McGrew and Viega's [GCM](GLOSSARY.md#gcm) specification (`common/npps-boot/tests/retained.rs`). Unlike the
bootloader's, **the application's image does hold a panic handler**: the `aes` and `ctr` crates keep bounds checks on
fixed-size arrays at opt-level "s". No input reaches them. If one fired, the handler would spin: in the bring-up, the
seal's only use today, no task and no heartbeat would then start, so the safety MCU would enable nothing; in a task it
would hang that task alone and the heartbeat would go on (`OI-FWHUB-83`), which is to be settled before a task uses the
seal (`OI-FWHUB-65`). RUSTSEC-2023-0096 (§6) concerns the in-place detached
decryption this code uses, and 0.10.3 is its first patched version.

**The two accepted findings, read for the bootloader.** §6.1a (`block-buffer` 0.10.4, a buffer reused after a caught
panic) cannot arise there: on the bare-metal target a panic aborts and cannot be caught, and no panic is reachable from
the entry. §6.1b (`curve25519-dalek`, AVX-512 only) is not in this crate's tree. Read from the advisories and the crate's
source; not tested by forcing a panic on the device.

**The RPMB key derivation (`REQ-RPMBK-07`, `OI-PRIV-32` (NP-PRIV-ANALYSIS-004)).** The crate also holds the software
construction of the RPMB key the principal chose on 2026-12-20 (key-source brief §8, Q1 A and Q3): [NIST](GLOSSARY.md#nist) [SP 800-108r1](GLOSSARY.md#nist-sp-800-108) §4.1
counter mode with [CMAC](GLOSSARY.md#cmac) over AES-128 as the PRF (`src/kdf.rs`), the [AES](GLOSSARY.md#aes) block supplied by the caller (on the device, the
[STM32N657](GLOSSARY.md#stm32n657)'s SAES under its derived hardware unique key, in C). It adds **two crates**, both MIT OR Apache-2.0 and with default features off:
**`cmac` 0.7.2** (CMAC, [NIST SP 800-38B](GLOSSARY.md#nist-sp-800-38b); 0.7 is the line on the `cipher` 0.4 and `digest` 0.10 this lock already holds) and
**`dbl` 0.3.2** (the doubling in GF(2^128) that CMAC's subkeys use). It also names `cipher` 0.4.4 (the block-cipher traits
its adapter implements over the caller's block operation) and `zeroize` 1.9.1 (wipes the derived key on every error), both
already in §5. **Test only:** `aes` 0.8.4 (already in §5), the software AES that stands in for the hardware engine. **Checked:** CMAC
over the caller's block operation against [RFC 4493](GLOSSARY.md#rfc-4493)'s four examples; the counter-mode [KDF](GLOSSARY.md#kdf) against all 40 of NIST CAVP's KBKDF
vectors for CMAC-AES-128 with a 32-bit counter before the fixed input (`tests/data/kbkdf_ctr_cmac_aes128_r32.rsp`); the whole
derivation against one vector computed independently with pyca/cryptography 50.0.1 (`tests/rpmb_kdf.rs`). **Not checked
here:** a RustSec or [OSV](GLOSSARY.md#osv) scan of `cmac` 0.7.2 and `dbl` 0.3.2; neither database could be reached from the session that added
them (2026-12-20), and the `dependency-scan` workflow scans `common/Cargo.lock` on the [pull request](GLOSSARY.md#pull-request) that adds them. **On the
device:** the device build does not link the derivation yet (`np_rpmb_key_get()` is still the failing stub). Linked by a
probe on 2026-12-20 (arm-none-eabi-gcc 13.2.1, Rust 1.97.0, the `bootloader` profile), it adds 1,288 bytes of code and
leaves the image's end, and so the 48 KiB budget, unchanged at 43,160 of 49,152 bytes, with no panic handler linked.

### 2a. The fleet gateway's own crates (Rev 19, `OI-PRIV-49`)

`neurone-fleet-gateway` (`infra/fleet/gateway`) is server infrastructure with its own lock file (`infra/fleet/gateway/Cargo.lock`), not a member of the apps' tree, so nothing below ships in an app. It depends on the core by path and on `serde_json`, both above. **Since `OI-PRIV-49` ([the principal](GLOSSARY.md#the-principal), 2026-11-26: mutual [TLS](GLOSSARY.md#tls)) it also reaches the ingest over TLS 1.3 with a client certificate** (`REQ-SHDR-07` (j), `NP-INFRA-001` §3.3b), which is cryptographic work and so is [Rust](GLOSSARY.md#rust), once (`CLAUDE.md` §22); no TLS existed in the core to reuse.

| Crate | Version | Features | Role in the gateway | Licence |
|-------|---------|----------|---------------------|---------|
| rustls | 0.23.46 | `ring`, `std`; default features **off** (no `aws-lc-rs`, no `tls12`, no `logging`) | The TLS 1.3 client to the ingest (`IngestTls`, `forward()` in `src/lib.rs`): only the given CA is trusted (no public roots), the ingest's name is checked, and the gateway's certificate is presented. TLS 1.2 is not compiled in, so it cannot be negotiated | Apache-2.0 OR ISC OR MIT |
| ring (through rustls) | 0.17.14 | as rustls sets them | The cryptographic provider: key exchange, [AEAD](GLOSSARY.md#aead), signatures, and webpki's certificate checks. Chosen over rustls's default `aws-lc-rs`, which needs [CMake](GLOSSARY.md#cmake) and carries OpenSSL-licensed code. It compiles C and assembly, so the build needs a C compiler | Apache-2.0 AND ISC |

**Pulled in with them** (normal and build dependencies, `cargo tree` on 2026-11-27): `rustls-webpki` 0.103.17 (ISC; certificate path validation), `rustls-pki-types` 1.16.0 (MIT OR Apache-2.0; the certificate and key types and the PEM reader), `untrusted` 0.9.0 (ISC), `once_cell` 1.21.4 (MIT OR Apache-2.0), and at build time only `cc` 1.12.0, `shlex` 2.0.1 and `find-msvc-tools` 0.1.16 (MIT OR Apache-2.0). `subtle`, `zeroize`, `getrandom` 0.2, `libc` and `cfg-if` were already in the gateway's tree. `windows-sys` 0.52 and its target crates are in the lock file for Windows targets only and are not built for Linux.

**Test only, never shipped:** `rcgen` 0.14.10 (MIT OR Apache-2.0; default features off, `ring` and `pem`) makes the test CA and certificates in `tests/gateway.rs`, with `pem` 4.0.0 (MIT), `base64` 0.23.1, `yasna` 0.6.0, `time` 0.3.55, `time-core`, `deranged`, `num-conv` and `powerfmt` (MIT OR Apache-2.0). Cargo's lock file is resolved for every feature, so it also lists `x509-parser` and its parsers (`asn1-rs`, `der-parser`, `nom` and others); no enabled feature builds them. Beside `ohttp` 0.7.2 (Rev 10), also test only.

**No crate here is copyleft.** `ring`'s notice obligations (ISC, and the BoringSSL-derived parts under ISC) apply to a distribution of the gateway binary. The RustSec scan for these crates is §6.1's (Rev 19 entry).

### 2c. The secure channel's crate, `neurone-npps-channel` (`OI-SIMFW-71`)

> **Rev {NP-SOUP-RUST-001 to} ({date}) — new.** **Prototype-grade cryptography pending outside review (`OI-SIMFW-84`):
> nothing that uses this crate ships before that review.**

`common/npps-channel` is first-party and `no_std`: the hub pairing (moved out of the core), the session between a paired
app and the hub, and the live [EEG](GLOSSARY.md#eeg) message (NP-SIM-FW-001 §38, §39). The core and the firmware can both link it. It names, each
with default features off, `aes-gcm`, `hkdf`, `hmac`, `sha2`, `spake2`, `rand_core`, `x25519-dalek` and `zeroize`, all at the versions of §2, and one crate
that is new to this record:

| Crate | Version | Features | Role | Licence |
|-------|---------|----------|------|---------|
| clatter | 2.3.0 (pinned `=2.3.0`) | `use-25519`, `use-aes-gcm`, `use-sha`; default features **off** (no `std`, no `alloc`, no operating-system randomness, no post-quantum crates) | The Noise handshake `Noise_IK_25519_AESGCM_SHA256` that starts each session, and its two transport ciphers (`hub_session.rs`, `REQ-SIMFW-43`, `REQ-SIMFW-44`). The ephemeral key is always given to it, so it never draws random bytes. **Prototype grade:** its README says that it "has not received any formal audit" | MIT |

It brings `arrayvec` 0.7.9, `displaydoc` 0.2.7, `thiserror-no-std` 2.0.2, `thiserror-impl-no-std` 2.0.2 and `syn` 1.0.109, all MIT OR Apache-2.0;
`displaydoc`, `thiserror-impl-no-std` and `syn` run at build time only. On `thumbv8m.main-none-eabihf` the tree has no `getrandom`
(`cargo tree`, 2026-12-27).

**Why `clatter`.** The two crates that passed the principal's condition are compared in NP-SIM-FW-001 §38.4; it needs no
heap, and `snow` would add a second major version of each cipher and curve crate.

**Checked:** one published vector for the pattern; both ends against each other with lost, repeated, altered, cut and reordered
messages (`common/npps-channel/tests/`). **Read in its source:** it does not refuse an all-zero X25519 result (the Noise
specification leaves that to the application; the paired static keys still bind the session), it does not wipe its [HMAC](GLOSSARY.md#hmac) and hash states, and it
expands the AES key again for each message, which costs time.

**The RustSec database**, main branch, downloaded on 2026-12-27 (1,675 advisories): none for `clatter`, `arrayvec`, `displaydoc`,
`thiserror-no-std`, `thiserror-impl-no-std` or `syn`. The names and versions were compared by hand; `cargo audit` was not run,
and OSV could not be reached, so the entry GHSA-253q-9q78-63x4 (fixed in 2.2.0) stands as read on 2026-12-11.

## 3. Class

The core serves the app items classified Class B in `NP-SW-001` §6.3 (the `SWR-*` rows carry "B ([SW-03](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04))"), and this record
follows them. The hub's safety MCU owns every stimulation enable line (`CLAUDE.md` §4.2), so a fault in the core cannot
enable stimulation. What a fault *can* do is: compute a wrong protocol identity (a protocol marked used, or not used, when
it was not or was); refuse a valid bundle; or, in the cryptographic crates, expose or accept altered UHDR-class data in a
bundle. The last of those is why the cryptographic crates get the closer reading in §7. Whether Class B is the right
classification for a component that holds a user's health data in transit is a software-safety-classification decision and
is not made here.

## 4. Where the lock file is used

The WebAssembly (`scripts/build-npps-wasm.sh`), iOS (the Gradle cinterop build; `scripts/build-npps-xcframework.sh` was deleted with `app/ios`, `OI-UI-KMP-05`), Android host and device
(`common/core/build.gradle.kts`, `app/android/app/build.gradle.kts`) builds, the hub bootloader's build of `neurone-npps-boot` (`firmware/bootloader/CMakeLists.txt`, §2b) and the Rust test job (`web-ci.yml`) all
pass `--locked`, so the versions below are the versions shipped and a dependency moves only in a commit that changes
`common/Cargo.lock`. The Windows project (`app/windows/NeurOne/NeurOne.csproj`), which stated the same in a comment but ran no
cargo itself, is deleted (`OI-UI-KMP-05`, 2026-11-24): the Windows app is the shared desktop app, whose JNI library the Gradle build makes.

Four server crates outside the apps have lock files of their own and depend on the core by path: the Oblivious HTTP gateway (`infra/fleet/gateway/Cargo.lock`), the [SHDR](GLOSSARY.md#shdr) fleet ingest (`infra/fleet/ingest/Cargo.lock`, `OI-PRIV-76`), the warranty registry service (`infra/warranty/registry/Cargo.lock`, `OI-PRIV-109`) and the study request delivery service (`infra/portal/delivery/Cargo.lock`, `OI-PRIV-68`). Each adds `serde_json` only, so none brings a crate this record does not list (the crates of §2c joined all four on 2026-12-27); the gateway's TLS crates are §2a's. The [PostgreSQL](GLOSSARY.md#postgresql) client the ingest and the registry use is NeurOne's own code on the standard library, a crate of its own with no dependency (`infra/pg`, moved out of the ingest when the registry needed it), because a driver crate would bring third-party password and TLS cryptography (`CLAUDE.md` §22). The registry's Ed25519, SHA-256 and signed forms are the core's (`warranty_registry.rs`, on the `ed25519-dalek` and `sha2` already listed), and so are the delivery service's Oblivious HTTP and its check of a superseded notice (`ohttp.rs`, `current_device.rs`); its lock file holds a subset of the gateway's crates, at the gateway's versions. `fleet-infra-ci.yml` builds and tests the gateway and the ingest, `warranty-nojoin-ci.yml` the registry and `portal-infra-ci.yml` the delivery service, each with `--locked`.

### 4a. The EEG kit's program, `firmware/eeg_kit`

> **Rev {NP-SOUP-RUST-001 to} ({date}) — new.** **It has never run on a chip, and its cryptography is `neurone-npps-channel`'s
> (§2c), prototype grade pending outside review.**

The program (NP-FW-HUB-001 §8.2a) has a lock file of its own (`firmware/eeg_kit/Cargo.lock`), with the versions of
`common/Cargo.lock` for every crate in both. For the chip only it names two more: `cortex-m` 0.7.10, the processor's own
registers and its critical section, and `cortex-m-rt` 0.7.7, the start-up code and vector table. Both are MIT OR Apache-2.0.

They bring `bare-metal` 0.2.5, `bitfield` 0.13.2, `cortex-m-macros` 0.7.8, `cortex-m-rt-macros` 0.7.7, `critical-section` 1.2.0,
`embedded-hal` 0.2.7 and 1.0.0, `nb` 0.1.3 and 1.1.0, `rustc_version` 0.2.3, `semver` 0.9.0, `semver-parser` 0.7.0, `vcell` 0.1.3,
`volatile-register` 0.2.2 (all MIT OR Apache-2.0) and `void` 1.0.2 (MIT). A fault in them stops the program or never lets it start; the kit has no stimulation. **Not checked:** the RustSec
database for these crates, and their issue trackers. 

**ST's [Bluetooth](GLOSSARY.md#bluetooth) library: proprietary software of unknown content.** A build with the radio also links files that are
in no lock file and not in this repository. `build.rs` pins them by commit:

| Part of STM32CubeWBA V1.11.0 (`da8c6fe9667bdff57c2adb8bf7a76757846f3cbd`) | Commit | Licence | What is linked |
|---|---|---|---|
| `Middlewares/ST/STM32_WPAN`, V2.11.0 | `fbcadc7651628c0999afac2defc420eb270774a1` | SLA0044 Rev 6 | Compiled only: `stm32wba_ble_stack_full.a` and `LinkLayer_BLE_Peripheral_Only_V3_0.a`. As source, compiled where it lies: ST's thin calls into the two |
| `Projects/NUCLEO-WBA55CG/Applications` | the package's | SLA0044 Rev 6 | One table of transmit powers for this board |
| `Drivers/CMSIS/Device/ST/STM32WBAxx`, V1.11.0, and the package's [CMSIS](GLOSSARY.md#cmsis) core | `dd23cde71fa3c6a104908922d5efe6bee770cc10` | Apache-2.0 | Register names only |

- **The licence** allows use on ST's own processors only and forbids putting open-source terms on ST's files. The principal accepted it on 2026-12-28 for this
  demonstrator only. The same program holds MIT and Apache-2.0 crates; a lawyer reads the two together before anything is sold. ST leaves it to the user to
  find out whether the library is fit, safe and secure.
- **Nobody here can read the compiled code**, and none of it was taken apart. It has all the kit's memory within reach: nothing separates it from the keys.
  What protects the [EEG](GLOSSARY.md#eeg) is that only sealed bytes are handed to it (`REQ-FWEEG-07` (b)), and that holds only while the library is not hostile.
- **A fault in it** stops the program, loses the link or loses messages, which the app sees as gaps. The kit has no stimulation.
- **Not checked:** ST's list of known faults for this version, and published security notices.

`common/npps-kit-test`, a test that runs this program against the core, has a lock file too. It names no crate or version that the two
lock files do not, and nothing links it.

## 5. Transitive inventory

Every crate in `common/Cargo.lock` reachable from `neurone-npps-core` through normal and build dependencies, over all
targets: **84** package versions, three of them first-party. Generated with `cargo metadata --locked` on 2026-10-16 (Rev 6 adds the seven in the Ed25519 row's tree; Rev 9 adds the eight in the `hpke` row's tree: `hpke`, `rand_core` 0.9.5, `x25519-dalek`, `chacha20poly1305`, `chacha20`, `poly1305`, `getrandom` and `zeroize_derive`; `qrcodegen` 1.8.0 joins for the QR code of a creator's key; `rqrr` 0.11.0 and its six crates join for reading one). Recounted on 2026-12-27, when the six of §2c joined: the table then lacked ten that were already in the tree (`rqrr`'s six crates, `rustc_version`, `semver`, `syn` 2.0.119 and `wasi`), and they are in it now. The `jni` crate and its dependencies add 25 more
(the same crates sit in the tree `NP-SOUP-BTLE-001` §4 inventories, which also links `jni`). The proc-macro and build-script crates (`proc-macro2`, `quote`, `syn`, `serde_derive`,
`version_check`) run at build time and are not in the shipped library.

| Crate | Version | Licence (as declared) |
|-------|---------|-----------------------|
| aead | 0.5.2 | MIT OR Apache-2.0 |
| aes | 0.8.4 | MIT OR Apache-2.0 |
| aes-gcm | 0.10.3 | Apache-2.0 OR MIT |
| argon2 | 0.5.3 | MIT OR Apache-2.0 |
| arrayvec | 0.7.9 | MIT OR Apache-2.0 |
| base64ct | 1.8.3 | Apache-2.0 OR MIT |
| blake2 | 0.10.6 | MIT OR Apache-2.0 |
| block-buffer | 0.10.4 | MIT OR Apache-2.0 |
| cfg-if | 1.0.5 | MIT OR Apache-2.0 |
| chacha20 | 0.9.1 | Apache-2.0 OR MIT |
| chacha20poly1305 | 0.10.1 | Apache-2.0 OR MIT |
| cipher | 0.4.4 | MIT OR Apache-2.0 |
| clatter | 2.3.0 | MIT |
| cmac | 0.7.2 | MIT OR Apache-2.0 |
| const-oid | 0.9.6 | Apache-2.0 OR MIT |
| cpufeatures | 0.2.17 | MIT OR Apache-2.0 |
| crypto-common | 0.1.7 | MIT OR Apache-2.0 |
| ctr | 0.9.2 | MIT OR Apache-2.0 |
| curve25519-dalek | 4.1.3 | BSD-3-Clause |
| curve25519-dalek-derive | 0.1.1 | MIT/Apache-2.0 |
| dbl | 0.3.2 | MIT OR Apache-2.0 |
| der | 0.7.10 | Apache-2.0 OR MIT |
| digest | 0.10.7 | MIT OR Apache-2.0 |
| displaydoc | 0.2.7 | MIT OR Apache-2.0 |
| ed25519 | 2.2.3 | Apache-2.0 OR MIT |
| ed25519-dalek | 2.2.0 | BSD-3-Clause |
| fiat-crypto | 0.2.9 | MIT OR Apache-2.0 OR BSD-1-Clause |
| foldhash | 0.2.0 | Zlib |
| g2gen | 1.2.2 | MIT/Apache-2.0 |
| g2p | 1.2.2 | MIT/Apache-2.0 |
| g2poly | 1.2.2 | MIT/Apache-2.0 |
| generic-array | 0.14.7 | MIT |
| getrandom | 0.2.17 | MIT OR Apache-2.0 |
| ghash | 0.5.1 | Apache-2.0 OR MIT |
| hashbrown | 0.17.2 | MIT OR Apache-2.0 |
| hkdf | 0.12.4 | MIT OR Apache-2.0 |
| hmac | 0.12.1 | MIT OR Apache-2.0 |
| hpke | 0.13.0 | MIT/Apache-2.0 |
| inout | 0.1.4 | MIT OR Apache-2.0 |
| itoa | 1.0.18 | MIT OR Apache-2.0 |
| libc | 0.2.190 | MIT OR Apache-2.0 |
| lru | 0.18.5 | MIT |
| memchr | 2.8.3 | Unlicense OR MIT |
| opaque-debug | 0.3.1 | MIT OR Apache-2.0 |
| password-hash | 0.5.0 | MIT OR Apache-2.0 |
| pkcs8 | 0.10.2 | Apache-2.0 OR MIT |
| poly1305 | 0.8.0 | Apache-2.0 OR MIT |
| polyval | 0.6.2 | Apache-2.0 OR MIT |
| proc-macro2 | 1.0.107 | MIT OR Apache-2.0 |
| qrcodegen | 1.8.0 | MIT |
| quote | 1.0.47 | MIT OR Apache-2.0 |
| rand_core | 0.6.4 | MIT OR Apache-2.0 |
| rand_core | 0.9.5 | MIT OR Apache-2.0 |
| rqrr | 0.11.0 | MIT OR Apache-2.0 (the part derived from quirc is ISC); no copyleft |
| rustc_version | 0.4.1 | MIT OR Apache-2.0 |
| semver | 1.0.28 | MIT OR Apache-2.0 |
| serde | 1.0.229 | MIT OR Apache-2.0 |
| serde_core | 1.0.229 | MIT OR Apache-2.0 |
| serde_derive | 1.0.229 | MIT OR Apache-2.0 |
| serde_json | 1.0.157 | MIT OR Apache-2.0 |
| sha2 | 0.10.9 | MIT OR Apache-2.0 |
| signature | 2.2.0 | Apache-2.0 OR MIT |
| spake2 | 0.4.0 | MIT OR Apache-2.0 |
| spki | 0.7.3 | Apache-2.0 OR MIT |
| subtle | 2.6.1 | BSD-3-Clause |
| syn | 1.0.109 | MIT OR Apache-2.0 |
| syn | 2.0.119 | MIT OR Apache-2.0 |
| syn | 3.0.6 | MIT OR Apache-2.0 |
| thiserror-impl-no-std | 2.0.2 | MIT OR Apache-2.0 |
| thiserror-no-std | 2.0.2 | MIT OR Apache-2.0 |
| tinyvec | 1.13.3 | Zlib OR Apache-2.0 OR MIT |
| typenum | 1.20.1 | MIT OR Apache-2.0 |
| unicode-ident | 1.0.26 | (MIT OR Apache-2.0) AND Unicode-3.0 |
| unicode-normalization | 0.1.25 | MIT OR Apache-2.0 |
| universal-hash | 0.5.1 | MIT OR Apache-2.0 |
| version_check | 0.9.5 | MIT/Apache-2.0 |
| wasi | 0.11.1+wasi-snapshot-preview1 | Apache-2.0 WITH LLVM-exception OR Apache-2.0 OR MIT |
| x25519-dalek | 2.0.1 | BSD-3-Clause |
| zeroize | 1.9.1 | Apache-2.0 OR MIT |
| zeroize_derive | 1.5.0 | Apache-2.0 OR MIT |
| zmij | 1.0.23 | MIT |

Two licence points for the record. `unicode-ident` is `(MIT OR Apache-2.0) AND Unicode-3.0`: the Unicode-3.0 half is
attached to the data tables it carries and is a notice obligation on distribution, which the licence inventory for the app
bundles must carry. `subtle` is BSD-3-Clause, and `tinyvec` is `Zlib OR Apache-2.0 OR MIT`. No crate is copyleft and none
is undeclared, other than the first-party crates themselves.

## 6. Anomaly evaluation

[IEC 62304](GLOSSARY.md#iec-62304) asks for the published anomaly list of each SOUP version in use to be evaluated for anomalies that could lead to a
hazardous situation. One source was read on 2026-10-14. The others were not.

### 6.1 RustSec advisory database

`cargo audit` 0.22.2 against the RustSec database (1,329 advisories; re-run on 2026-10-16 for Rev 4, the commit not recorded) scanned `common/Cargo.lock`
(147 packages, a superset of the 46 in §5, as the lock file also holds the `btle-jni` tree). **Result: 0
vulnerabilities and 0 warnings** (none unmaintained, unsound or yanked). This covers every crate in §5, but only for what
RustSec has published: it is an absence of reports.

**Rev 10:** the scan above is Rev 4's. It was re-run on 2026-10-20 (see the Change Summary): 0 vulnerabilities and 0 warnings on both lock files, and the three crates below with database entries that Rev 9 added (`rand_core` 0.9.5, `chacha20` 0.9.1, `zeroize_derive` 1.5.0) are past their patched versions (`RUSTSEC-2019-0035` and `RUSTSEC-2021-0023`, patched at 0.4.2 and 0.6.2; `RUSTSEC-2019-0029`, 0.2.3; `RUSTSEC-2021-0115`, 1.1.1). It is an absence of reports only.

**Rev 19 (the gateway's TLS crates, §2a):** `cargo audit` (built 2026-11-27) against the advisory database at commit `3eebb903b` (2026-11-28, 1,571 advisories) scanned `infra/fleet/gateway/Cargo.lock` (139 packages, the test-only and Windows-only entries included): **0 vulnerabilities and 0 warnings.** `common/Cargo.lock` was not changed and was not re-scanned.

Three advisories exist for crates the core uses, and none applies to the pinned versions:

| Advisory | Crate | Affected | Pinned | Reading |
|----------|-------|----------|--------|---------|
| RUSTSEC-2023-0096 | aes-gcm | `decrypt_in_place_detached`, >= 0.10.0, < 0.10.3 (plaintext released even when the tag check fails) | 0.10.3 | The pin is the first patched version. `neurone-npps-boot`'s `retained.rs` calls the in-place detached function, at that version, and wipes its output on any failure (§2b). The core does not call it: it uses the allocating `decrypt`, which returns an error and no plaintext on a failed tag. The test `the_bundle_is_unreadable_without_the_key_and_its_plaintext_is_not_in_it` asserts that a failed open returns no `items` |
| RUSTSEC-2021-0100 | sha2 | Only 0.9.7 (a buggy AVX2 backend, yanked) | 0.10.9 | Not the 0.10 line |
| RUSTSEC-2019-0019 | blake2 | Before 0.8.1, and only when used inside [HMAC](GLOSSARY.md#hmac) (a wrong block size) | 0.10.6 | Argon2 uses BLAKE2b directly, not through HMAC, and the pin is far past the patch |

### 6.1a An OSV finding RustSec does not list: `block-buffer` 0.10.4 (Rev 11)

The OSV-Scanner job (`dependency-scan.yml`) reads GitHub's advisory database as well as RustSec's. On 2026-10-26 it began reporting **GHSA-qwgh-2vcv-g2f7** (CVSS 6.3, CWE-119, "panic corrupts inline buffer position") against `block-buffer` 0.10.4; `cargo audit` does not list it. The advisory's affected range is every version below **0.12.1**.

**What the defect is.** `EagerBuffer` and `ReadBuffer` keep their cursor inside the block. If the caller-supplied compression or generator callback panics, and safe code *catches the panic and goes on using the same buffer*, the cursor can be out of range and a later read or write can go out of bounds.

**Reading for this core (not an exhaustive trace).** Two conditions are needed, a panic inside the callback and a buffer used again afterwards. The `catch_unwind` sites in `common/npps-ffi` and `common/npps-jni` wrap whole calls (parse, compile, hash; JSON in and out) and the hashers in them are locals of that call, so none is used after a caught panic. The flows keep their state as JSON between calls, not as live hashers. The compression functions of `sha2` and `blake2` do not panic on valid input. This reading has not been tested by forcing a panic.

**Why it is not upgraded.** `block-buffer` 0.10.4 is pulled in through `digest` 0.10 by `argon2` 0.5.3 (via `blake2`), `ed25519-dalek` 2.2.0, `hmac`, `hkdf`, `sha2`, `hpke` 0.13 and `spake2` 0.4.0 (via `curve25519-dalek` 4.1.3). Every one has a stable release on the next generation (`argon2` 0.6.0, `ed25519-dalek` 3.0.0, `hmac` and `hkdf` 0.13.0, `sha2` 0.11.1, `hpke` 0.15.0, read on crates.io 2026-10-27) **except `spake2`**: its only stable release is 0.4.0, and 0.5.0-pre.0 is a pre-release. Moving the rest and leaving `spake2` would not remove `block-buffer` 0.10.4 from the lock file, and taking the pre-release is against `NP-SOUP-KOTLIN-001` §2a rule 2. The principal chose to accept the finding (2026-10-27).

**The acceptance.** `common/osv-scanner.toml` ignores the one identifier until **2027-01-27** (`UC-109`), with this reason. **Closes when** `spake2` publishes a stable release on the digest 0.11 generation (then the stack moves together), or `spake2` is replaced. Tracked by GitHub #689. Until then the job reports every other finding as before.

### 6.1b An AVX-512 backend defect: `curve25519-dalek` 4.1.3, RUSTSEC-2026-0620 (Rev 20)

On 2026-11-29 RustSec published **RUSTSEC-2026-0620** ("Scalar Multiplication Arithmetic Bug in AVX-512 Backend", category crypto-failure, x86_64 only) against `curve25519-dalek` 1.1.0 to 5.0.0; the patched version is **5.1.0**. The OSV-Scanner job reported it against the pinned 4.1.3 from the next scan (PR #1140). It was read from the RustSec advisory database on GitHub (`crates/curve25519-dalek/RUSTSEC-2026-0620.md`); osv.dev was not reachable where this was written.

**What the defect is.** On the AVX-512 backend, Edwards or Ristretto scalar multiplication with an attacker-chosen point can give a wrong result. The advisory states that x-only multiplication (`x25519-dalek`) is unaffected and that for `ed25519-dalek` the worst case is a valid signature under an attacker-chosen public key reading as invalid.

**Why this core does not compile the affected backend.** For 4.0.0 to 4.1.3 the advisory says the AVX-512 backend needs a nightly compiler and a CPU with `avx512ifma` and `avx512vl`. The crate's source agrees: `build.rs` sets `cfg(nightly)` only when `rustc_version` reports the nightly channel, and `backend::get_selected_backend()` returns `Avx512` only under `cfg(all(curve25519_dalek_backend = "simd", nightly))`. Every build of the core uses the exact stable toolchain pinned in `.github/toolchain.json` (installed by `.github/actions/setup-toolchain`), the repository has no `rust-toolchain` file and no `.cargo/config`, and nothing in it sets `RUSTC_BOOTSTRAP`, `+nightly`, `curve25519_dalek_backend` or `target-cpu` (searched 2026-11-30). On x86_64 the core therefore runs the AVX2 or the serial backend. This was read from source; it was not tested on an AVX-512 host.

**Why it is not upgraded.** 5.1.0 is a major step: `ed25519-dalek` and `x25519-dalek` would move to 3.x, and `spake2` 0.4.0 depends on `curve25519-dalek` 4. `spake2` has no stable release past 0.4.0, which is the same blocker as §6.1a (GitHub #689), and a pre-release is against `NP-SOUP-KOTLIN-001` §2a rule 2. The principal chose to accept the finding (2026-11-30).

**The acceptance.** `common/osv-scanner.toml` ignores the one identifier until **2027-02-28** (`UC-239`), with this reason. **It holds only while no build of the core uses a nightly compiler or overrides the backend**; a change to either reopens it. **Closes when** the stack moves to `curve25519-dalek` 5.1.0 or later (with §6.1a's move, once `spake2` publishes a stable release on it), or `spake2` is replaced.

### 6.2 What was not done

- **No reading of any crate's own changelog or issue tracker** for the pinned versions, as `NP-SOUP-BTLE-001` §5.2 did for
  btleplug. RustSec is the only source read.
- **No independent review of the cryptographic crates.** The record relies on the RustCrypto implementations as published
  and on the known-answer and round-trip tests in `common/npps-core` (which test the core's use of them). **Argon2id has a
  known-answer test**: `the_argon2_crate_reproduces_the_rfc_9106_argon2id_test_vector` runs the RFC 9106 §5.3 vector and
  passes. There is still no [AES-GCM](GLOSSARY.md#gcm) known-answer test against a published vector in this repository.
- **`spake2` has no known-answer test here and the use of it was not independently reviewed.** The pairing is tested for what
  it must do (the right code pairs, a wrong one does not, a session costs a try, a frame is sealed, replayed or altered
  frames are refused), but not against a published SPAKE2 vector, and the crate itself says it is not audited. The pin is
  0.4.0, the last release before 0.5.0-pre. A review of the construction (`link.rs`, "The pairing") by someone who does this
  for a living is owed before the direct link ships to people (`UC-093`).
- **`hpke` and the Oblivious HTTP construction (Rev 10).** Checked against RFC 9180 Appendix A.1.1 (the sender, from the vector's input keying material fed through the core's entropy path, reproduces the published `enc`, every ciphertext and every export; the receiver opens it), against RFC 9458 Appendix A (the published request opens to the published message with the published encapsulated key and exported secret, the published response keys and ciphertext are reproduced, and the published response opens), and against Mozilla's `ohttp` crate in both directions through the gateway. **Not covered:** the `ohttp` crate's `rust-hpke` backend is the same `hpke` crate, so the interoperability test cannot show a fault in that crate (only the RFC 9180 vector can, for this suite alone); the RFC 9458 vector does not exercise the core's sealing side (its ephemeral key is a private key, and the core derives its own from entropy); no third-party gateway or relay product was tried; and `ohttp` with its NSS backend, which would be independent, was not built.
- **`qrcodegen` (QR code of a creator's key):** `cargo audit` 0.23.0 against the advisory database at commit `7720381ba` (2026-12-05, 1,617 advisories) scanned `common/Cargo.lock` (163 packages) and reports **no advisory for `qrcodegen`**. Its one vulnerability is the accepted RUSTSEC-2026-0620 on `curve25519-dalek` (§6.1b), and its one warning is a yanked `pin-project-lite` 0.2.17, which is not a crate this change added. The lock files of `infra/fleet/ingest` and `infra/fleet/gateway` were not scanned. No independent QR decoder is run against the crate's output in CI.
- **`rqrr` (reading a creator's key code):** `cargo audit` 0.23.0 against the same database (1,617 advisories) scanned `common/Cargo.lock` (170 packages with `rqrr` and its six new dependencies) and reports **no advisory for `rqrr`, `g2p`, `g2gen`, `g2poly`, `lru`, `hashbrown` or `foldhash`**; the one vulnerability is still the accepted RUSTSEC-2026-0620. The two fleet lock files were rebuilt and `cargo test --locked` builds on both. No photograph of a real screen was read here.
- **`clatter` and its five support crates (§2c):** RustSec only, by name and version; no `cargo audit` run, no reading of its issue tracker, and no independent review.
- **No check of the licence texts** against the declared [SPDX](GLOSSARY.md#spdx) identifiers.
- **No run on iOS, Android, Windows or in a browser of the cryptographic path.** The Rust tests run on Linux; the
  WebAssembly path is exercised by the web test; the JNI and C ABI paths are exercised by CI.

## 7. Hazard reading

| Crate | Fault | Effect | Held by |
|-------|-------|--------|---------|
| aes-gcm | Accepts a bundle whose tag does not verify, or returns plaintext on a failed tag | UHDR-class data from an altered or substituted bundle is restored, or leaks | The header is associated data, so a re-labelled kind fails; `openBundle` returns no `items` on failure (tests in `migration.rs`); RUSTSEC-2023-0096 is patched at the pin (§6.1). **No published known-answer vector is run** (§6.2) |
| aes-gcm | A nonce repeated under one key | GCM loses confidentiality and authenticity for the messages that share it | Not the crate's fault. The key is made from a fresh random salt per bundle (`bundle_key.rs`), so a key encrypts one bundle once. The hub pairing's keys are new for each pairing (from its SPAKE2 key) and each direction counts its own messages as the nonce (`hub_pairing.rs`); a platform that reused a salt *and* a secret *and* a nonce would break this, and the core does not (and cannot, being handed all three) detect it |
| unicode-normalization | A later release of the crate normalises a character differently, because its tables moved to a newer Unicode version (this pin is 17.0.0) | The same passphrase gives a different key, so a bundle sealed under an older table fails `authentication_failed`, and the person is told their passphrase is wrong when it is not. The bundle is intact and a recovery-code bundle is unaffected | `the_nfkc_corpus_of_known_answers_holds` runs `app/NeurOneShared/TestData/nfkc-corpus.json` (29 answers from the Unicode Standard's decomposition mappings, written by hand and not produced by this crate; the floor counted in characters after normalising) on every build, and the same corpus runs through each platform's binding, so a change to the crate or its Unicode version that changes an answer fails before it ships. It samples the standard and does not cover all of Unicode, so a character outside it can still move without being seen |
| argon2 | A wrong derivation (another variant, version or parameter set) | Every app derives a key that differs from another app's, so a bundle sealed on one cannot be opened on another (the person is told the secret is wrong); or, if the derivation were cheaper than stated, a bundle would be easier to attack offline | The RFC 9106 test vector (§6.2); a test that the wrapper equals the crate; for the UHDR key, a vector produced by the vendored PHC reference that iOS used before called directly at the fixed cost; the header's `kdf` block is compared with the fixed one before any derivation (`unsupported_kdf`), so a bundle cannot choose a cheaper cost |
| sha2 | A wrong digest | A protocol family's identity (and so its used flag) or a bundle hash (and so a claim or confirmation) does not match | The identity tests (`tests/`), the claim tests (`migration.rs`) and the SHA-256 vector the Kotlin test checks. A wrong digest fails closed for migration (no clear without a matching confirmation) |
| serde_json | Rejects or mis-parses a request | An operation refuses a valid request, or reads a field as another type | Parsing errors return an error and no answer; the tests of each operation. Recursion depth is the crate's default limit |
| spake2 | A password-authenticated exchange that leaks the password, or accepts a wrong one | A bystander on the same network pairs with the old phone and is sent the (encrypted) bundle and the claim, or learns the code offline. **In the hub pairing:** someone who reaches the hub's link ([BLE](GLOSSARY.md#ble), or a [USB-C](GLOSSARY.md#usb-c) cable on an unattended hub) gets an app into the hub's pairing table, trusted by every later session | Both phones check the other's MAC over the two messages before any bundle byte moves; the session cost a try whatever happens; the bundle is still sealed under the person's own secret, so a paired bystander holds ciphertext only. In the hub pairing the app checks the hub's MAC first and the hub checks the app's before it takes any key; the hub counts every attempt it answers until the code is proved and refuses at ten (`UC-349`), and answers only in a window a physical action opens (`hub_pairing.rs`, `tests/hub_pairing.rs`). The construction is not independently reviewed (§6.2), and the hub pairing is prototype grade until it is |
| hmac / hkdf | A wrong MAC or a key derived the same for both directions | A proof that does not prove, or a sealed link whose two directions share a keystream | The MAC is verified in constant time (`verify_slice`); the two directions use distinct [HKDF](GLOSSARY.md#hkdf) labels and distinct keys, tested by the link tests. The hub pairing's proof key and two directions' keys have distinct labels too, and a wrong proof or an altered seal is refused (`tests/hub_pairing.rs`) |
| x25519-dalek | A wrong X25519 result, or a low-order key taken | A good app's or hub's hold proof fails and pairing is refused; or an exchange gives a value anyone can compute, so the proof of holding a key proves nothing | The RFC 7748 §6.1 vectors are checked (`common/npps-channel/src/tests/hub_pairing.rs`); an all-zero result is refused (RFC 7748 §6.1), tested with two points of small order (u = 0 and u = 1); RUSTSEC-2026-0620 does not reach x-only multiplication (§6.1b) |
| clatter | A handshake that accepts an end without its key, or gives the same keys twice; or a seal opened although it was altered | Someone in range, or on the cable, takes the place of the hub or of the wearer's app: they read the wearer's EEG ([UHDR](GLOSSARY.md#uhdr)), or put false data in a recording | One published vector for the pattern; tests with the wrong key at either end, every kind of altered and cut message, a replayed start and two sessions' messages mixed (`common/npps-channel/tests/hub_session.rs`); prototype grade until the outside review (`OI-SIMFW-84`) |
| qrcodegen | A wrong module (a code that does not decode, or decodes to another text) | A colleague's scan fills the trusted-keys field with a key that is not the creator's; the field shows that key's fingerprint, which the person compares before trusting it, so a wrong code is caught by the step it exists to shorten, and trusting a key is never done by the scan alone | The crate's own tests and the finder-pattern and determinism tests in `qr.rs`. No independent decoder is run in this repository's CI (§6.2) |
| rqrr | A code read as another text, or a picture that makes the reader loop or allocate without end | A scan fills the trusted-keys field with text that is no key, or with another key; the screen accepts only 64 hexadecimal digits, shows that key's fingerprint, and trusts nothing by the scan alone. A picture is bounded to 2,000,000 pixels before it reaches the reader (`UC-257`) | The round-trip test in `qr.rs` (the core's own code read back by this reader) and the size refusals. No camera picture of a real screen has been read in CI (§6.2) |
| hpke | A wrong key schedule, or a request that opens for a party that does not hold the gateway's key | A helmet's SHDR record, with its device token, is readable by the relay or a bystander, or a gateway refuses a good record; the sender's address is no longer hidden from the party that reads the record | The sealing is tested end to end against the same core's gateway side (`ohttp.rs`, `FleetOhttpTests`, `infra/fleet/gateway`): a wrong key, a tampered request and a tampered answer all fail to open. Also checked against RFC 9180 and RFC 9458 vectors and an independent implementation, with the limits in §6.2 (Rev 10) |
| rustls / ring (gateway, §2a) | Accepts an ingest certificate the CA did not issue or that names another host, negotiates a weaker protocol, or sends data before the handshake completes | Every SHDR record with its permanent device token is readable on the internal network, or delivered to a party posing as the ingest; or the gateway is refused and records are not stored (a 502 sealed to the phone, which keeps the record) | TLS 1.3 only (1.2 not compiled in); one trusted CA; the handshake completes before the first byte of the request is written; tests in `infra/fleet/gateway/tests/gateway.rs` (a stranger CA, a wrong name, an imposter client certificate, a peer that does not speak TLS: each a 502 with nothing received) |
| ed25519-dalek | Accepts a forged or malleable signature, or signs wrongly | A study descriptor from a forged source is trusted and admitted (`ConsentEngine.admit()` re-checks consent but not the source); a hub rejects a good protocol | `verify_strict` refuses a malleable signature and a small-order key; the RFC 8032 test 1 vector (`primitives.rs`); the Kotlin parity tests against the [JDK](GLOSSARY.md#jdk)'s Ed25519 on random inputs |
| the rest (§5) | A fault in a support crate | As the crate that depends on it | RustSec (§6.1) |

## 8. Keeping this record true

- A change to `common/Cargo.lock` that touches the tree in §5 regenerates §5 and re-runs §6.1, in the same change.
- Adding a direct dependency to `common/npps-core/Cargo.toml` adds a row to §2 and a row to §7 in the same change.
- The Argon2id memory (64 MiB) is allocated inside the core: a host with less memory than that cannot derive a bundle key. No host is known to lack it; none has been measured.
- Regenerate §5 with `cargo metadata --locked --format-version 1` from `common/`, taking the crates reachable from
  `neurone-npps-core` by normal and build dependencies; re-run §6.1 with `cargo audit` from `common/`.
- This record does not extend `NP-SW-001` §9.4, which is the firmware register for SW-01 and SW-02. If the app SOUP is
  to be registered in the software development plan, that is a change to the plan.

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 14 | 2026-11-13 | NeurOne Software Engineering | **`ed25519-dalek` gains a use in `tier_record.rs` (plain `verify`, mirroring the safety MCU's check); no new crate and no version change.** |
| 15 | 2026-11-18 | NeurOne Software Engineering | **§2: `common/npps-ffi` names `zeroize` directly and `aes-gcm` gains its `zeroize` feature (`SWR-MG-28`, `OI-PRIV-12`); no crate and no version is added to the tree.** |
| 16 | 2026-11-19 | NeurOne Software Engineering | **`zeroize` 1.9.1 becomes a direct dependency of `common/npps-jni` (it wipes the secrets read from a Java array, `SWR-MG-32`), and the allocator the two binding libraries install uses it (`SWR-MG-28` (g)); no new crate and no version change.** |
| 17 | 2026-11-21 | NeurOne Software Engineering | **`ed25519-dalek` row: gains a use, the signature and strict verification of a superseded notice in `current_device.rs`; no new crate and no version change (`OI-PRIV-68`, `SWR-MG-34`).** |
| 18 | 2026-11-24 | NeurOne Software Engineering | **§4: the Windows project's remark on `--locked` is dropped with the project, and the iOS build is named as the Gradle cinterop build now that `scripts/build-npps-xcframework.sh` is deleted (`OI-UI-KMP-05`).** |
| 19 | 2026-11-29 | NeurOne Software Engineering | **New §2a, the fleet gateway's own crates: rustls 0.23.46 (ring provider; no aws-lc-rs, no TLS 1.2) and ring 0.17.14, with rustls-webpki, rustls-pki-types, untrusted, once_cell and the build-time cc, shlex and find-msvc-tools; rcgen 0.14.10 and its tree for the tests only; none copyleft. §7 gains a rustls / ring row (OI-PRIV-49, REQ-SHDR-07 (j)).** |
| 20 | 2026-11-30 | NeurOne Software Engineering | **§6.1b: RUSTSEC-2026-0620 (an AVX-512 backend defect in `curve25519-dalek` 1.1.0 to 5.0.0, patched in 5.1.0) is accepted until 2027-02-28 (`UC-239`), because in 4.1.3 that backend compiles only on a nightly compiler and every build here uses the pinned stable toolchain. The acceptance holds only while no build uses nightly or overrides the backend. Not upgraded: 5.x needs `spake2` past 0.4.0, the §6.1a blocker (GitHub #689).** |
| 21 | 2026-12-02 | NeurOne Software Engineering | **§4: the gateway and the new fleet ingest keep lock files of their own, depend on the core by path and add serde_json only, so no crate joins the record; the ingest's PostgreSQL client is its own code because a driver crate would bring third-party password and TLS cryptography (OI-PRIV-76).** |
| 22 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 23 | 2026-12-06 | NeurOne Software Engineering | **§2, §5, §6.2, §7: `qrcodegen` 1.8.0 (MIT, no dependencies of its own) joins the core for the QR code of a creator's key; 62 crates (was 61). `cargo audit` (1,617 advisories, 2026-12-05) reports no advisory for it; the one vulnerability it reports is the accepted RUSTSEC-2026-0620 on `curve25519-dalek` (§6.1b).** |
| 24 | 2026-12-06 | NeurOne Software Engineering | **§2, §5, §6.2, §7: `rqrr` 0.11.0 (MIT OR Apache-2.0) and its six crates join the core for reading a creator's key code; 69 crates (was 62). `cargo audit` (1,617 advisories) reports no advisory for any of them.** |
| 25 | 2026-12-07 | NeurOne Software Engineering | **§2 and §5: `serde_json` is 1.0.157, not 1.0.151, in both tables. A patch-level move inside the declared `"1"` range, made by `cargo update -p serde_json` with no other crate changed and no change to the licence. What the core does with it changes in one respect: the text of a `Value` is written with `serde_json::to_string`, not `Value::to_string()` (see the log entry).** |
| 26 | 2026-12-10 | NeurOne Software Engineering | **§2 (server crates): the warranty registry service (`infra/warranty/registry`) is a third server crate with its own lock file, adding `serde_json` only; the PostgreSQL client moves out of the ingest into `infra/pg`, NeurOne's own code with no dependency, shared by the ingest and the registry. No third-party crate added.** |
| 27 | 2026-12-11 | NeurOne Software Engineering | **§4 (server crates): the study request delivery service (`infra/portal/delivery`) is a fourth server crate with its own lock file, adding `serde_json` only; its Oblivious HTTP and notice check are the core's, and its lock file holds a subset of the gateway's crates at the gateway's versions. `portal-infra-ci.yml` tests it with `--locked`. No third-party crate added.** |
| 28 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 29 | 2026-12-20 | NeurOne Software Engineering | **§2b added: the first-party no_std crate neurone-npps-boot (the RPMB MAC, OI-SW02-01) uses hmac 0.12.1 and sha2 0.10.9 with default features off and adds no crate; this record's crates now ship in the hub bootloader (SW-02, Class B; NP-SW-001 §9.4), and §6.1a and §6.1b are read for that build. §2 and §4 amended to match.** |
| 30 | 2026-12-21 | NeurOne Software Engineering | **§2b: the RPMB key derivation (REQ-RPMBK-07) joins neurone-npps-boot and adds cmac 0.7.2 and dbl 0.3.2 (MIT OR Apache-2.0, default features off); the vectors it is checked against and the size it adds; the RustSec/OSV scan of the two is left to the dependency-scan workflow. §5: the two crates join the inventory.** |
| 31 | 2026-12-22 | NeurOne Software Engineering | **§2, §7: `x25519-dalek` 2.0.1, already in the tree through `hpke`, is named directly by the core for the hub pairing's X25519 keys (no new crate, no version change); `spake2`, `hkdf`, `hmac`, `sha2`, `aes-gcm`, `zeroize` and `rand_core` gain a use in the hub pairing (`hub_pairing.rs`, `OI-SIMFW-71`); the hub pairing is marked prototype grade (the principal, 2026-11-13, design question 4), and `spake2`'s key schedule (draft-10, not RFC 9382) and its unwiped password are recorded.** |
| 32 | 2026-12-23 | NeurOne Software Engineering | **§2b: the bootloader builds `common/npps-boot` for `thumbv8m.main-none-eabihf` (the STM32N657), from the same lock file. No crate or version changed.** |
| 33 | 2026-12-23 | NeurOne Software Engineering | **§2b: the RPMB key derivation's block operation is the STM32N657's SAES under its DHUK, in place of the RT1062's DCP. No crate changed (OI-PRIV-32 (NP-PRIV-ANALYSIS-004)).** |
| 34 | 2026-12-26 | NeurOne Software Engineering | **§2b: neurone-npps-boot also holds the fleet's module reference (module_ref.rs, C entry np_module_ref_derive; NP-FW-HUB-001 REQ-FWHUB-141, OI-PRIV-123 (7)), on the hmac_sha256 it already has, so no crate is added; the hub's host test links the host build, and no hub image links it yet.** |
| 35 | 2026-12-26 | NeurOne Software Engineering | **The ed25519-dalek row corrected; no new crate and no version change.** It said that `tier_record.rs` uses the plain `verify` to give the verdict the safety MCU's Monocypher check gives. That was false twice: the plain `verify` accepts a small-order public key, which the MCU refuses, and it is not cofactored, which Monocypher's check is. The code now refuses a small-order key before it verifies. The difference left is on the refusing side and is `OI-UPG-10` (NP-REG-UPG-001). |
| 36 | 2027-01-01 | NeurOne Firmware Engineering | **§2b: neurone-npps-boot is linked into the hub application too, and its feature retained uses aes-gcm 0.10.3 (no crate or version added; the bootloader's build leaves it off); what the application's image keeps of the panic handler, and why; §6: RUSTSEC-2023-0096 read for the new use (OI-PRIV-127, REQ-FWHUB-149).** |
