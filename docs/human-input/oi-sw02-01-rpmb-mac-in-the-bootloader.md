# Decision brief: OI-SW02-01: how the C bootloader computes the RPMB MAC (HMAC-SHA256)

**Status:** ANSWERED 2026-12-10 by [the principal](../GLOSSARY.md#the-principal) (§6). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#960](https://github.com/stevehickman/NeuroPulse/issues/960) (shared with `OI-PRIV-32` (NP-PRIV-ANALYSIS-004), which this item unblocks)

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`docs/status/pending-decisions.md` `OI-SW02-01`; `NP-SW-001` `REQ-SW02-16`)

**To:** [the principal](../GLOSSARY.md#the-principal) (`CLAUDE.md` §22 is the principal's rule, and a choice of where a cryptographic primitive lives is a design decision under it). Firmware for the build. No name is assigned.

**Response needed:** an option, a short reason (`CLAUDE.md` §18), what would reopen it, and a name, role and date.

## 1. The question

The firmware rollback floor now lives in the [eMMC](../GLOSSARY.md#emmc)'s [RPMB](../GLOSSARY.md#rpmb) (`OI-PRIV-32`, the principal, 2026-11-23). Every RPMB frame is authenticated with **HMAC-SHA256** under the 32-byte RPMB key: the bootloader computes it on every request it signs and checks it on every response. The frame protocol and the store are built and host-tested (`firmware/bootloader/src/np_rpmb.c`, `np_rollback_store_rpmb.c`, `REQ-SW02-16`). The [HMAC](../GLOSSARY.md#hmac) itself is a seam, `np_rpmb_hmac_sha256()` in `firmware/bootloader/include/np_rpmb_mac.h`, and **the device build links a stub that fails**. So the floor is unreadable and the device installs no [OTA](../GLOSSARY.md#ota) or [DFU](../GLOSSARY.md#dfu) image (fail closed).

**Where should the bootloader's HMAC-SHA256 come from?**

## 2. Why it needs a decision

- `CLAUDE.md` §22: *"Real-time and cryptographic work is written in [Rust](../GLOSSARY.md#rust), once, in `common/npps-core`"*, and `engineering-rules.md` lists **message authentication** and **hashing** as cryptographic. It also says the [main processor](../GLOSSARY.md#main-processor)'s firmware is C, *"with `no_std` Rust permitted there"* (the principal, 2026-11-11).
- The bootloader runs on the main processor and is C. It **already** carries cryptographic C written before that rule: a first-party [SHA-256](../GLOSSARY.md#sha-256) (`np_sha256()` in `firmware/bootloader/src/np_signature.c`, used to hash every firmware image) and vendored Monocypher 4.0.2 for [Ed25519](../GLOSSARY.md#ed25519) (`NP-SW-001` §9.4). Neither has a recorded §22 exception or an [open item](../GLOSSARY.md#open-item).
- Adding HMAC in C is about 30 lines on top of that SHA-256. That is the easy path, and it is exactly a new C implementation of a primitive, which §22's detail calls a design decision to record first. So this change built everything else and stopped here.

## 3. Options

| Option | What it is | Costs and limits |
|---|---|---|
| **A. HMAC in the bootloader's C, on its existing SHA-256** | [RFC 2104](../GLOSSARY.md#rfc-2104) over `np_sha256()`, in `firmware/bootloader/`; checked against [RFC 4231](../GLOSSARY.md#rfc-4231) vectors in a host test (the host test already does exactly this for its oracle) | Smallest change, no new toolchain, fits the 48 KiB bootloader easily. **It is an exception to §22**, and it leans on a SHA-256 that is itself an unrecorded exception. If chosen, the exception should name both, and say when they move (for example, if Rust enters the bootloader for any other reason) |
| **B. `no_std` Rust from `common/npps-core`, linked into the bootloader** | The same HMAC-SHA256 the apps use, compiled for `thumbv7em-none-eabihf` as a static library behind the C seam | Meets §22 as written: one implementation, everywhere. **Costs:** a Rust cross toolchain in the firmware build and CI (`firmware-cross-build.yml`), a `no_std` build of the core's hash and MAC (the crates it uses must build without `std`, or a `no_std` subset is split out), a C [ABI](../GLOSSARY.md#abi) for the bootloader, size inside the 48 KiB budget to be measured, and each crate in `docs/np_soup_rust_001.md`. The bootloader would then hold two SHA-256 implementations (C for images, Rust for RPMB) until the image hash also moves |
| **C. The [i.MX RT1062](../GLOSSARY.md#imx-rt1062) DCP hash engine** | The on-chip Data Co-Processor computes SHA-256; HMAC is built on it in C (the two hash passes and the key pads) | Hardware hashing is "what only the platform can do" under §22's detail, but the HMAC construction around it is still a C primitive, so it does not avoid the question; it narrows it. Needs a DCP driver (not written), and the DCP and its errata are a new dependency of the boot path |

**Recommendation: B if the Rust toolchain is wanted in the main-processor firmware anyway (the 2026-11-11 permission suggests it is coming); otherwise A, recorded as a §22 exception that covers the bootloader's existing SHA-256 too, with a trigger to move both to Rust.** Not C on its own: it adds a driver and does not remove the C construction.

Whichever is chosen, the seam stays, and its contract does not change: an error from the primitive refuses every image.

## 4. What is not affected

- No protection is lowered: until this is decided the device refuses every image, which is stricter than today's behaviour on any built unit (none exists).
- The RPMB key source and its factory programming are another change (`np_rpmb_key.h`).
- The nonce entropy source is `OI-SW02-03`: reading the hardware [TRNG](../GLOSSARY.md#trng) is the platform's part under §22 and needs only a driver.

## 5. What to send back

- A, B or C (or another source), with a reason, what would reopen it, and a name, role and date.
- If A: whether the exception also covers the bootloader's existing C SHA-256 and Monocypher, and its revisit trigger.

Once answered, the answer is recorded in `OI-SW02-01` and in `docs/status/completed-decisions.md`, and the device build's `np_rpmb_mac_unbuilt.c` is replaced. Nothing in the repository acts on it before then.

## 6. Response (2026-12-10)

**Answer: B, `no_std` Rust from the shared core.** Given by the principal, in the session that built it, on 2026-12-10. Name and role: the principal, recorded as such; no other name is given.

- **Reason** (`CLAUDE.md` §18; the recommendation as put to the principal, who chose it without adding one of their own): it meets §22 as written, one implementation of the primitive for every platform and the helmet, and the Rust toolchain was coming to the main-processor firmware anyway: the `no_std` Ed25519 signer `OI-PRIV-106` needs on the hub, and the post-quantum signature verification `OI-PRIV-73` Q4 and `OI-FWHUB-51` point at. Asked whether the recent cryptography findings change the choice, the answer was that none does: HMAC-SHA256 is fixed by JESD84 for the RPMB and keeps about 128-bit strength against a quantum adversary; `OI-PRIV-107` (no [CAAM](../GLOSSARY.md#caam) on the part) weakens C further; and the two accepted Rust findings (`NP-SOUP-RUST-001` §6.1a, §6.1b) do not reach a bare-metal build (a panic aborts and cannot be caught, and the AVX-512 backend is x86 only).
- **Re-affirmed 2026-12-20** by the principal, who confirmed that the Rust toolchain is wanted in the main-processor firmware (recorded with the RPMB key-source answers, `oi-priv-32-rpmb-key-source.md` §8). The answer and its date are unchanged.
- **What would reopen it** (proposed by Firmware; the principal named none): a bootloader size budget the Rust MAC no longer fits, or a defect in the RustCrypto `hmac` or `sha2` crates that the C SHA-256 does not share.
- **Built:** `common/npps-boot` (HMAC-SHA256 on `hmac` 0.12 and `sha2` 0.10, default features off, the versions already pinned in `common/Cargo.lock`), linked into the bootloader as a static library for `thumbv7em-none-eabihf` at opt-level "s" (`firmware/bootloader/CMakeLists.txt`); `np_rpmb_mac_unbuilt.c` is deleted. The factory model (`common/npps-core/src/rpmb_provision.rs`) calls the same function. Checked against RFC 4231 (`common/npps-boot/tests/rpmb_mac.rs`, `REQ-SW02-16` (e)). Measured on 2026-12-10: the MAC alone links to about 5.5 KB, against about 12 KB of headroom in the 48 KiB bootloader (CI run 48672286098: the image ended 37,016 bytes past the start of [OCRAM](../GLOSSARY.md#ocram)); the linker's ASSERT remains the gate. CI asserts the linked image takes its MAC from the crate and holds no reachable panic.
- **Not changed:** the bootloader's C SHA-256 (`np_signature.c`) and the vendored Monocypher still hash and verify images; moving them is not part of this answer. The device build still refuses every image until the RPMB key source is built (`docs/human-input/oi-priv-32-rpmb-key-source.md`).
