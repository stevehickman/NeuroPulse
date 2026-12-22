# Decision brief: OI-PRIV-32 (NP-PRIV-ANALYSIS-004): where each helmet's eMMC RPMB key comes from, who may program a blank RPMB, and whether the key code is C or Rust

**Status:** ANSWERED 2026-12-20 by [the principal](../GLOSSARY.md#the-principal) (§8): **Q1 A** (derived on the device from a fused secret), **Q2 (b)** now and **(a)** once a field service network exists, **Q3** follows `OI-SW02-01` (answered B: `no_std` [Rust](../GLOSSARY.md#rust)), and the floor is read and raised by the bootloader alone (§2.3). **The three reference-manual points of Q1 are not confirmed (2026-12-21, §9):** the manual is behind [NXP](../GLOSSARY.md#nxp)'s sign-in, and SW_GP2 was found to be a [BEE](../GLOSSARY.md#bee) key source; the key source stays the failing stub. **Re-based 2026-12-22 (§10):** NXP would not release IMXRT1060SRM, so the principal replaced the [main processor](../GLOSSARY.md#main-processor) with the STMicroelectronics [STM32N657](../GLOSSARY.md#stm32n657), and option A now derives the key from the STM32N657's derived hardware unique key (DHUK) with a hide-protection-level (HDPL) increment, from ST's public RM0486. §2.2, §8 and §9 are kept as history of the RT1062 basis. **Key source for the STM32N657 written and host-tested 2026-12-22, in no image yet (§11).** Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#960](https://github.com/stevehickman/NeuroPulse/issues/960)

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`docs/status/pending-decisions.md` `OI-PRIV-32` (NP-PRIV-ANALYSIS-004); `NP-REG-UPG-001` §7.10)

**To:** [the principal](../GLOSSARY.md#the-principal) (Q1 and Q2 are security-architecture choices; Q3 is a `CLAUDE.md` §22 question). Firmware, Manufacturing, Security and Service also need to see it. No names are assigned.

**Response needed:** an option for each of Q1 to Q3, a short reason (`CLAUDE.md` §18), what would reopen it, and a name, role and date.

**Follows:** `oi-priv-32-firmware-rollback-floor-and-dfu.md` §8, where the principal put the rollback floor in the [eMMC](../GLOSSARY.md#emmc)'s [RPMB](../GLOSSARY.md#rpmb) and left open *"how the RPMB key is provisioned and protected"*.

## 1. The questions

1. **Q1.** Where does each helmet's 32-byte RPMB key come from, and where is it kept so that the bootloader gets the same key at every boot?
2. **Q2.** Who may program the key into a blank RPMB after the unit has left the factory (a replaced eMMC, a repaired hub)?
3. **Q3.** Under Q1 A the bootloader derives the key. Is that derivation written in C in the bootloader, or in `no_std` [Rust](../GLOSSARY.md#rust) from `common/npps-core` (`CLAUDE.md` §22)? The same question for the RPMB MAC (HMAC-SHA256) is already `OI-SW02-01`, so Q3 asks only that the derivation follow whatever `OI-SW02-01` decides.

## 2. What is known

### 2.1 What RPMB needs

- Every RPMB write, and every read the reader wants to trust, carries an HMAC-SHA256 under a 32-byte key. The key is programmed into the eMMC once, by an *authentication key programming* request, and cannot be read back or changed (JESD84, as stated in the task; **JESD84 itself was not read**, because [JEDEC](../GLOSSARY.md#jedec) requires an account).
- **The key crosses the eMMC bus in the clear** when it is programmed: it is a field of the request frame. Checked against OP-TEE's implementation (`optee_os` `core/tee/tee_rpmb_fs.c`, `struct rpmb_data_frame`, read 2026-11-23): 196 stuff bytes, then a 32-byte key/MAC field, then data, nonce, write counter, address, block count, result and type.
- **Anyone who holds the key can write any floor, including a lower one.** RPMB's write counter stops a replayed old write, not a new write signed with the key (first brief §4.1).
- **A blank part says so without authentication.** A write-counter read on a part with no key returns result `0x07`, *key not yet programmed* (OP-TEE `RPMB_RESULT_AUTH_KEY_NOT_PROGRAMMED`).

### 2.2 What the i.MX RT1062 offers, as far as could be checked

**Source used:** [NXP](../GLOSSARY.md#nxp)'s MCUXpresso [SDK](../GLOSSARY.md#sdk) register header for this part, `MIMXRT1062.h`, and its DCP driver `fsl_dcp.h` / `fsl_dcp.c` (`github.com/nxp-mcuxpresso/mcux-sdk`, `main`, read 2026-11-23), and the SDK's RT1060 DCP example (`mcux-sdk-examples`, `evkmimxrt1060/driver_examples/dcp/dcp.c`). **The reference manual (IMXRT1060RM) could not be read:** `nxp.com` was refused by this environment's network proxy. **The security reference manual (IMXRT1060SRM) is distributed by NXP under NDA and was not read.** Register names and bit positions below are from the header; what a lock does beyond its one-line description there is unchecked.

| Claim | Where | Checked? |
|---|---|---|
| The **SW_GP2** fuse field is four 32-bit words (`SW_GP20`–`SW_GP23`, [OTP](../GLOSSARY.md#otp) Bank 5 words 1–4), so **128 bits** | `MIMXRT1062.h`, `OCOTP_Type`, offsets `0x690`–`0x6C0` | Yes (header) |
| SW_GP2 has a **write lock** (`OCOTP_LOCK` bit 21, `SW_GP2_LOCK`) and a **read lock** (bit 23, `SW_GP2_RLOCK`: *"the reading of this region's shadow register and OTP fuse word are blocked"*) | `MIMXRT1062.h`, `OCOTP_LOCK_*` | Yes (header) |
| The **DCP** (the on-chip [AES](../GLOSSARY.md#aes) engine) can use a key it is given in hardware, never through a register software reads: key select `0xFF` (*OTP key*) or `0xFE` (*unique key*) | `fsl_dcp.h` `kDCP_OtpKey`, `kDCP_OtpUniqueKey`; `fsl_dcp.c` packet `control1` | Yes (driver) |
| Which secret the DCP's *OTP key* is, is a mux: `IOMUXC_GPR_GPR10` bit 4 `DCPKEY_OCOTP_OR_KEYMUX`, **0 = the [SNVS](../GLOSSARY.md#snvs) master key, 1 = SW_GP2**; `IOMUXC_GPR_GPR3` bit 4 `DCP_KEY_SEL` picks the low or high 128 bits of the SNVS master key | `MIMXRT1062.h` | Yes (header); the example's `DCP_OTPKeySelect()` sets exactly these bits |
| The mux has a **lock**: `GPR10` bit 20 `LOCK_DCPKEY_OCOTP_OR_KEYMUX`, *"Field is locked (read access only)"* | `MIMXRT1062.h` | Bit and description yes. **Whether the lock holds until reset, so that software cannot clear it, is unchecked** (reference manual) |
| The SNVS master key is the fused [OTPMK](../GLOSSARY.md#otpmk), a zeroizable key or a combination (`SNVS_LPMKCR` `MASTER_KEY_SEL`, `SNVS_HPCOMR` `MKS_EN`); `SNVS_HPSR` has an `OTPMK_ZERO` status bit | `MIMXRT1062.h` | Yes (header) |
| The SDK's OCOTP register map has shadow registers for the [SRK](../GLOSSARY.md#srk) hash and SW_GP2 but **none for the OTPMK** | `MIMXRT1062.h`, `OCOTP_Type` | The absence, yes. **That the OTPMK is unreadable by software, and whether NXP or the customer programs it, is unchecked** |
| The DCP does AES-128 only | `NP-FW-EMMC-001` `EMMC-UHDR-06` (an internal document) | **Unchecked** against NXP |
| What the DCP's *unique key* (`0xFE`) is derived from on this part | — | **Unchecked** |
| Whether SW_GP2 is also what [BEE](../GLOSSARY.md#bee) or another boot feature uses as its key (which would collide with flash or image encryption, `OI-SEC-02` (c)) | — | **Unchecked** here. **Found 2026-12-21 (§9): it is a BEE key source**, chosen by the `BEE_KEYn_SEL` fuses, so the field is free only if neither selects SW-GP2 |
| The SDK example's comment speaks of *"[255:128] from ocotp key"*, a 256-bit OCOTP key, while the header gives SW_GP2 128 bits | `dcp.c` lines 39–42 against `MIMXRT1062.h` | **Contradiction not resolved.** This brief assumes 128 bits, the header's figure |
| Burning a fuse in the factory needs a supply and timing argument | first brief §4, option A | **Unchecked** (reference manual, datasheet) |

### 2.3 What the existing design already does with these parts

- **The [SHDR](../GLOSSARY.md#shdr) key** is derived by NeurOne from a fleet-wide manufacturing root key and the device serial, injected into the Config partition at manufacture, and wrapped under the SNVS OTPMK (`NP-FW-EMMC-001` §7.3, `EMMC-SHDR-04` to `-07`). So **the application already uses the DCP with the SNVS master key** at every boot. That decides option D below.
- **The bootloader is not authenticated by the ROM.** Its image header sets `csf = 0` ([HAB](../GLOSSARY.md#hab) disabled, `firmware/bootloader/src/np_main.c:103`), and no document specifies HAB closed configuration or a debug-port lock for production (`OI-SEC-02`, open). **Whatever runs first on the RT1062 can derive or read any key the RT1062 holds.** No key source keeps the key from an attacker who can replace the bootloader. Every option below assumes `OI-SEC-02` (a) and (b) are done.
- **As built, the application raises the floor.** `np_ota_confirm_boot()` raises it (`np_ota.c:553-565`), and `np_ota.h` step 9 says the application calls it. `np_ota_verify_scratch()`, which reads the floor, is also application-side (step 3). An RPMB floor store under that code needs the key in the application. **So the key can be kept from the application only if the floor is read and raised by the bootloader alone**: the application records "confirmed", the bootloader raises the floor at the next boot before it hands over, and the application's own admission check reads a floor value the bootloader handed it (advisory; the bootloader's boot trial already checks the floor itself, `np_ota_handle_boot_verification`). The RPMB store is now built (`REQ-SW02-16`, `np_rollback_store_rpmb.c`, PR #1030) under the same application-side callers, so this is a change to the callers of that store, and is recommended under Q1.
- **Accepted and built (the principal, 2026-12-20).** The recommendation above was accepted, and is built: `np_ota.c` (the application side) no longer reads or raises the floor, and links with no floor store at all (`np_bootloader_ota_app_tests`); `np_ota_confirm_boot()` records a confirmation (bank and image hash, no version) in Config; the bootloader's `np_ota_boot_handover()` (`np_ota_boot.c`) raises the floor at the next boot to the signed version of the bank it booted and re-authenticated, writes the floor into an advisory hand-over block for the application, and wipes its RPMB key buffer before the jump (`REQ-SW02-15` (c) to (f), NP-SW-001). [USB DFU](../GLOSSARY.md#dfu) runs in the bootloader and still reads the real floor. The DCP key-mux lock of option A is part of the key-source build, decided (Q1 A, 2026-12-20) and not built.

### 2.4 How others do it

OP-TEE, the reference open-source trusted OS on Arm, derives its RPMB key on the device from the platform's hardware unique key and the eMMC's CID, with the CID's product-revision and [CRC](../GLOSSARY.md#crc) bytes masked because a firmware update of the eMMC changes them (`tee_rpmb_fs.c`, `tee_rpmb_key_gen()`, `huk_subkey_derive(HUK_SUBKEY_RPMB, cid…)`). It programs the key only when built with `CFG_RPMB_WRITE_KEY`, and its configuration says: *"Do NOT enable this in product builds, as doing so would allow the TEE to leak the RPMB key … useful in … RPMB key provisioning in a controlled environment (factory setup)"* (`mk/config.mk`, read 2026-11-23). It also has `CFG_RPMB_TESTKEY`, a hard-coded key for testing. **That is exactly the path this design forbids** (`REQ-RPMBK-01`).

Two lessons carried into the options:
1. **Bind the key to the part's CID.** A key captured on the bus while one part is programmed is then useless against any other part, and a replacement part gets a new key without anyone choosing one.
2. **Never program a blank part automatically.** An interposer that answers "key not programmed" would be handed the key. Programming happens only in a controlled step.

## 3. Q1: where the key comes from

| Option | What it is | Can the application get it? | Factory sees it? Key database? | Replaced eMMC | Cost |
|---|---|---|---|---|---|
| **A. Derived on the device from a fused device secret** | At the factory step the RT1062 draws 128 bits from its own [TRNG](../GLOSSARY.md#trng), burns them into **SW_GP2**, then burns `SW_GP2_RLOCK` and `SW_GP2_LOCK`. At every boot the bootloader selects SW_GP2 as the DCP's OTP key (`GPR10` bit 4 = 1), derives `K = KDF(SW_GP2; "NeurOne.RPMB.1" ‖ CID with PRV and CRC masked)` through the DCP, then switches the mux back to the SNVS master key and sets `LOCK_DCPKEY_OCOTP_OR_KEYMUX` before the application runs | **No, if** the mux lock holds until reset (unchecked) and the bootloader alone reads and raises the floor (§2.3). With the read lock burnt, the application cannot read SW_GP2 through OCOTP; with the mux locked to the SNVS master key, its DCP calls reach the OTPMK, which the SHDR wrap needs, and never SW_GP2 | **No and no.** The secret is generated and burnt by the unit and never leaves it. No list of keys exists anywhere | The unit derives the new part's key itself (new CID, new key). Programming waits for Q2's authorisation; until then the blank part refuses every image | A device-side [KDF](../GLOSSARY.md#kdf) and a [CMAC](../GLOSSARY.md#cmac) or counter-mode construction over AES-128 (Q3). The key's strength is the secret's, **128 bits**. SW_GP2 is spent on this and unavailable to BEE (unchecked whether that matters, `OI-SEC-02` (c)). The fuse burn is a first for this product |
| **B. A random key generated at the factory and fused** | The station generates the key, programs it into the eMMC from outside, and burns it (or a secret from which it is derived) into RT1062 fuses | As A if it is in SW_GP2 behind the mux; a full 256-bit key does not fit SW_GP2 (128 bits), and the `GP3`/`GP4` fields have their own locks (`OCOTP_LOCK_GP3`, `GP4`, `GP4_RLOCK`) but no path to the DCP was found for them, so the bootloader would have to read them in software, and so could the application unless a read lock is set after boot (unchecked whether one can be) | **Yes, at the station, for every unit.** A database exists only if it is kept; nothing needs it, because the unit holds its key | The unit holds the key, so it can program the new part, under Q2. No CID binding unless derived as in A | Simpler device code (no KDF if the raw key is fused). A station that sees every key is a target while it runs, and its logs are a target after |
| **C. Re-derivable by NeurOne (the SHDR pattern)** | `K = HKDF(a fleet RPMB root key in NeurOne's HSM, device serial)`, programmed at the station, stored on the unit wrapped under the OTPMK in Config | **Yes**: the application unwraps Config keys through the same DCP path today (§2.3) | **Yes, and NeurOne can recompute every unit's key**: the [HSM](../GLOSSARY.md#hsm) is a fleet-wide downgrade key | **Worse than A or B:** Config is erased by factory reset (`np_main.c`), so a reset unit loses its key and refuses every image until NeurOne re-provisions it | Reuses an existing pattern. One HSM breach lowers the floor on every unit. Not recommended |
| **D. Derived from the OTPMK through the SNVS master key** | As A, but with the mux left on the SNVS master key | **Yes.** The application uses that path for the SHDR key (§2.3), so it can derive the same RPMB key | No and no | As A | Rejected for the application reason. It would be acceptable only if the SHDR wrap moved off the OTPMK |

**None of these keeps the key from code that runs before the bootloader's lock**, so all of them depend on `OI-SEC-02` (secure boot and the debug-port lock).

**Data boundary.** In no option does the key, the secret or any record of them touch [UHDR](../GLOSSARY.md#uhdr) or user identity: the inputs are a fuse value, the eMMC CID and a label. Under C, the HSM holds a device-scoped secret, the same class as the SHDR root. The production record of §7.10 step 8 holds no key in any option.

**Recommendation: A.** It is the only option in which neither the factory nor NeurOne ever holds a key, no key database exists, a replaced eMMC needs nobody to look a key up, and a key leaked on the bus is worth one part. It needs three confirmations from the reference manual before it is built: that `LOCK_DCPKEY_OCOTP_OR_KEYMUX` holds until reset, that `SW_GP2_RLOCK` stops every software read path while leaving the DCP path, and that SW_GP2 is free (not wanted by BEE). **If the mux lock does not hold until reset, no RT1062 mechanism found keeps the key from a compromised application**, and the choice is A anyway (it still keeps the key off the factory and out of any database), with the residual risk recorded: a signed application that is exploited can lower the floor, and the registry of the first brief §4.1 detects and repairs that at the next connection.

## 4. Q2: who may program a blank RPMB after manufacture

A blank or wrong-key RPMB refuses every image (first brief §8, Q1 conditions). It must stay that way until a provisioning step runs, and that step must not happen on its own (§2.4, lesson 2).

| Option | What it is | Costs |
|---|---|---|
| **(a) A signed service authorisation** | Service obtains a message signed by a NeurOne service key, bound to the unit's ID and the new part's CID, carrying the floor to write (from the registry of the first brief §4.1, or the current release). The bootloader checks it, programs the key, writes the floor | Field repair without returning the unit. A new signing key to hold (custody like the tier authority's, `OI-UPG-08` (i)). The registry stays optional: without it, service uses the current release's version as the floor |
| **(b) Factory-mode fixture only** | The unit goes back to a service centre with the factory station, which runs §7.10 again | No new key. Costs a return for every eMMC replacement |
| **(c) Automatic** | The bootloader programs any blank part it finds | **Rejected.** An interposer posing as a blank part harvests the key (§2.4), and a fresh part would start at floor 0, which is the downgrade the floor exists to stop |

**Recommendation: (b) until a service network exists, then (a).** (b) needs nothing new. (a) is worth its key once eMMC replacement in the field is a real service.

## 5. Q3: C or Rust for the key derivation

**Since this brief was drafted, the RPMB store (PR #1030) raised `OI-SW02-01` for the MAC, with its own brief (`docs/human-input/oi-sw02-01-rpmb-mac-in-the-bootloader.md`).** The derivation needs a MAC or block-cipher construction of the same kind, so the two should be decided together. The options below are kept for the derivation; **the recommendation is that the derivation follow `OI-SW02-01`'s answer**, so the bootloader does not end up with its cryptography split across C and Rust.

`CLAUDE.md` §22 puts key derivation and message authentication in Rust in `common/npps-core`, and permits `no_std` Rust on the [main processor](../GLOSSARY.md#main-processor) (the principal, 2026-11-11). The bootloader is C today, and already does cryptography in C: [Ed25519](../GLOSSARY.md#ed25519) through the vendored Monocypher, and its own [SHA-256](../GLOSSARY.md#sha-256) in `np_signature.c`.

| Option | What it is | Costs |
|---|---|---|
| **(a) C in the bootloader, recorded as an exception** | The KDF (over the DCP) and HMAC-SHA256 in C beside `np_signature.c` | Matches what is there. A second implementation of HMAC-SHA256 beside the Rust one in `common/npps-core` (which the host model of §7.10 uses), so the two must be pinned to each other by test vectors |
| **(b) `no_std` Rust from `common/npps-core`, linked into the bootloader** | The KDF's software half and HMAC-SHA256 compiled for [Cortex-M7](../GLOSSARY.md#cortex-m) and called through the C [ABI](../GLOSSARY.md#abi) | One implementation, as §22 asks. A Rust cross-toolchain in the bootloader build, and a code-size figure nobody has measured (the bootloader's budget is in its linker script) |

**Recommendation: whatever `OI-SW02-01` decides for the MAC.** Either way the DCP calls stay in C, because they are register access, not cryptography.

**`OI-SW02-01` was answered on 2026-12-10 (the principal): B, `no_std` Rust.** The MAC is built in `common/npps-boot` and linked into the bootloader, so this recommendation now reads as (b): the derivation's software half goes into that crate beside the MAC. Q3 itself is still the principal's to answer.

## 6. What this change has built (no decision was needed)

- **The seam.** `firmware/bootloader/include/np_rpmb_key.h` declares `np_status_t np_rpmb_key_get(uint8_t key[32]);`, the signature the RPMB floor store (PR #1030) calls; that PR created the header, and this one adds the no-key-material-on-error clause and the `REQ-RPMBK-01` reference.
- **The device build fails closed.** `firmware/bootloader/src/np_rpmb_key_unbuilt.c` always returns an error and wipes the buffer. The floor store therefore cannot authenticate, the floor reads as an error, and every image is refused, as it is today. It is never replaced by a fixed, all-zero or build-time key (`REQ-RPMBK-01`).
- **The factory step's design and its requirements:** `NP-REG-UPG-001` §7.10, `REQ-RPMBK-01` to `-06`.
- **A host model of the programming sequence:** `common/npps-core/src/rpmb_provision.rs`. It refuses an all-zero or all-one key before sending anything; reads the part first; programs only a part that reports no key; never sends a second programming request; proves the key with an authenticated read whose MAC verifies and whose nonce comes back; refuses a part holding another key; accepts a re-run on a part already holding this key. Ten tests, against a simulated part.

## 7. What to send back

- Q1: A, B, C or D, and, if A, who confirms the three reference-manual points.
- Q2: (a), (b) or (c), now and later.
- Q3: follow `OI-SW02-01` (recommended), or (a) or (b) for the derivation alone.
- For each: a reason, what would reopen it, and a name, role and date.

Once answered, the answer is recorded in `OI-PRIV-32` (NP-PRIV-ANALYSIS-004), in `NP-REG-UPG-001` §7.10 and in `docs/status/completed-decisions.md`. Nothing in the repository acts on it before then: the key source stays the failing stub.

## 8. Answers

**Answered 2026-12-20 by the principal, in conversation with Claude Code: every recommendation of this brief is accepted.**

- **Q1: option A.**
  - **How it works.** At the factory step the RT1062 generates 128 bits from its own TRNG, burns them into `SW_GP2`, and burns `SW_GP2_RLOCK` and `SW_GP2_LOCK`. At every boot the bootloader derives the RPMB key from that secret and the eMMC CID (PRV and CRC masked) through the DCP. It then switches the DCP key mux back to the SNVS master key and sets `LOCK_DCPKEY_OCOTP_OR_KEYMUX` before the application runs.
  - **Result.** Neither the factory nor NeurOne ever holds a key, and no key database exists.
  - **Condition: three points must be confirmed against the RT1062 reference manual before the key source is built.**
    1. `LOCK_DCPKEY_OCOTP_OR_KEYMUX` holds until reset.
    2. `SW_GP2_RLOCK` blocks every software read path while leaving the DCP path.
    3. `SW_GP2` is not wanted by BEE or another boot feature (`OI-SEC-02` (c)).

    No one is named to confirm them yet; Firmware and the electrical owner are the natural owners.
  - **If point 1 fails, A still stands,** with the residual risk recorded as §3 says: an exploited signed application could lower the floor, and the registry of the first brief §4.1 detects and repairs that.
- **Q2: (b) now, (a) later.**
  - **Now:** a blank RPMB is programmed only by the factory station, run again at a service centre.
  - **Later:** a NeurOne-signed service authorisation, bound to the unit and the new part's CID, once eMMC replacement in the field is a real service.
  - **Never (c):** a blank part is never programmed automatically.
- **Q3: the key derivation follows `OI-SW02-01`'s answer for the RPMB MAC,** so the bootloader's cryptography is not split across C and Rust. **`OI-SW02-01` was already answered: option B** (the principal, 2026-12-10, recorded in PR #1427, which builds the MAC in the new crate `common/npps-boot`; reaffirmed 2026-12-20), so the derivation is `no_std` Rust from the shared core, linked into the bootloader. The DCP calls stay in C.
- **§2.3: the floor is read and raised by the bootloader alone.**
  - The application records "confirmed", and the bootloader raises the floor at the next boot, before it hands over.
  - The application's own admission check is advisory.
  - The build is in progress in a separate session for `OI-PRIV-32` (NP-PRIV-ANALYSIS-004).
- **What would reopen it:** a reference-manual finding against Q1's three points beyond point 1; or the arrival of a field service network, which moves Q2 to (a).
- **Still needed:** a name and role for the record, beyond "the principal".

## 9. The reference-manual checks of §8 Q1 (tried 2026-12-21; not confirmed)

**Result: none of the three points is confirmed, so the key source is not built.** `np_rpmb_key_get()` stays the failing stub (`np_rpmb_key_unbuilt.c`, `REQ-RPMBK-01` (a)), and the device still refuses every [OTA](../GLOSSARY.md#ota) and DFU image. Nothing on the device changed.

### 9.1 What was tried

| Source | Result |
|---|---|
| i.MX RT1060 Reference Manual (IMXRT1060RM) | **Behind NXP's sign-in.** The RT1060 product page links it as `/webapp/Download?colCode=IMXRT1060RM`, which redirects to `login.nxp.com`. This environment's network proxy also refuses `login.nxp.com`, and the manual needs an NXP account in any case. Not read |
| RT1060 Security Reference Manual (IMXRT1060SRM) | NDA, not on the product page's public list. Not read |
| NXP application notes AN12800, AN12852 and AN12901 (*DCP: How to do Key Management*, linked from the product page) | Every PDF under `www.nxp.com/docs/` came back to this client as [HTTP](../GLOSSARY.md#http) 404 *"Sorry! This page is not available"*, the same for public datasheets. Not read |
| MCUXpresso SDK register header `MIMXRT1062.h` (`github.com/nxp-mcuxpresso/mcux-sdk`, `main`, read 2026-12-21) | Read. Adds nothing to §2.2: `LOCK_DCPKEY_OCOTP_OR_KEYMUX` is *"0b1..Field is locked (read access only)"*; `SW_GP2_RLOCK` is *"When set, the reading of this region's shadow register and OTP fuse word are blocked."* Neither says how long the lock lasts or what the DCP sees |
| NXP SPSDK fuse database, `spsdk/data/devices/mimxrt1064/fuses.json` (`github.com/nxp-mcuxpresso/spsdk`, `master`, read 2026-12-21; the RT1064 is the RT1062 die with flash in the package, and SPSDK has no RT1062 file) | Read. Bears on points 2 and 3 (below) |
| NXP [MCU](../GLOSSARY.md#mcu) Boot Utility, `src/targets/MIMXRT1062/bltargetconfig.py` (`github.com/nxp-mcuxpresso/mcu-boot-utility`, `master`, read 2026-12-21) | Read. Bears on point 3 |
| MCUXpresso SDK examples, `driver_examples/bee/bee.c` and `ota_examples/_doc/encrypted_xip_bee.md` (`github.com/nxp-mcuxpresso/mcuxsdk-examples`, `main`, read 2026-12-21) | Read. Bears on point 3 |

These are all NXP's own files, but none of them is the reference manual. The tool files and examples come from the same fuse map as the manual's fuse chapter, so they show what the manual's fuse map says. They are not a substitute for its register text.

### 9.2 What each point needs, and what was found

| Point | Read in the reference manual | Confirmed when it says | Found 2026-12-21 | If it fails |
|---|---|---|---|---|
| **1. `LOCK_DCPKEY_OCOTP_OR_KEYMUX` holds until reset** | IOMUXC_GPR chapter, the `GPR10` register description (field 20 and the chapter's general text on the `LOCK_*` fields). Also the System Reset Controller chapter, to learn which resets clear `IOMUXC_GPR` | Once written 1, the lock bit (and so bit 4) cannot be cleared by software, and only a reset clears it. The reset should be one the application cannot trigger without restarting the bootloader (a POR or a system reset, which runs the bootloader again first) | **Not confirmed.** The header says only *"Field is locked (read access only)"*. No NXP source read says how long the lock lasts | Option A still stands (§8 Q1). Record the residual risk of §3: an exploited signed application could lower the floor, and the registry of the first brief §4.1 detects and repairs that. The build goes ahead with the risk stated in `NP-REG-UPG-001` §7.10 |
| **2. `SW_GP2_RLOCK` blocks every software read path, and leaves the DCP path open** | OCOTP chapter: `HW_OCOTP_LOCK` bit 23, the shadow registers `HW_OCOTP_SW_GP2n`, and the direct fuse read (`HW_OCOTP_READ_CTRL` / `HW_OCOTP_READ_FUSE_DATA`). Fuse map chapter: the `SW_GP2_RLOCK` fuse. DCP chapter (or the security reference manual): the OTP key's source when `GPR10` bit 4 is 1, and whether the read lock affects it | (a) With the read lock burned, a read of the shadow registers and a direct fuse read of SW_GP2 both fail or return a fixed value, never the secret. (b) The DCP still receives SW_GP2 as its OTP key over its hardware path, because the read lock blocks only the bus path | **Not confirmed.** (a) In part: SPSDK's fuse map names `SW_GP2_RLOCK` *"RP Lock for SW_GP2 fuse"*, Lock = *"The controlled field can't be read in the corresponded IIM register"*. With the header text, that covers the shadow registers and the fuse word, but no source says what a read returns. (b) No NXP source read says whether the DCP path survives the read lock | **Do not build option A as decided.** Either (i) the secret is not read-locked, so the application could read it, which defeats the point; or (ii) the key is read in software before a lock that holds until reset, if one exists for this field (none found). Back to the principal: option B or D, or A with the residual risk of reading the secret (§3) |
| **3. SW_GP2 is not wanted by BEE or another boot feature** (`OI-SEC-02` (c)) | Fuse map chapter: `BEE_KEY0_SEL` and `BEE_KEY1_SEL` (fuse word `0x460`, bits 13:12 and 15:14). BEE chapter: the key sources. System Boot chapter: any other ROM use of SW_GP2. Also the chip errata (IMXRT1060CE), which NXP's SDK says lists faults in the SW-GP2 BEE key | No ROM feature reads SW_GP2 except BEE, and BEE reads it only when a `BEE_KEYn_SEL` fuse selects it | **Not confirmed as worded, and found used.** SW_GP2 *is* a BEE key source. SPSDK's RT1064 fuse map: `BEE_KEY0_SEL` *"AES key selection for BEE_KEY0"*, values *"From register"* (0), *"GP4[127:0]"* (1), *"From OTPMK[255:128]"* (2), *"From SW-GP2"* (3); `BEE_KEY1_SEL` the same. The MCU Boot Utility's RT1062 target: `BEE_KEY0_SEL: ['00 - From Register', '01 - GP4[127:0]', '10 - From OTPMK[255:128]', '11 - From SW-GP2']`, at fuse `0x460` bits 13:12 (`BEE_KEY1_SEL` bits 15:14). The SDK's BEE example: *"BEE_KEY0_SEL fuse must be set to SW-GP2 to be able to use this feature"* (a user key). The SDK's encrypted-XIP note: SW-GP2 is *"fused by user and typically used for offline encryption; limited functionality due to hardware bugs, see the errata"*, and recommends the OTPMK | SW_GP2 can serve the RPMB key only if **neither `BEE_KEYn_SEL` is ever burned to `11` (SW-GP2)**. BEE then takes its key from the OTPMK (NXP's recommendation), GP4 or a register, or BEE is not used. That is a constraint on `OI-SEC-02` (c), which is open. If (c) chooses BEE under SW-GP2, the two cannot share the field: BEE's offline encryption needs a key the build knows, and option A's secret is known to nobody. Then the RPMB secret moves (GP4 has its own read lock, `GP4_RLOCK`, but no DCP path was found for it: option B's problem, §3), or back to the principal |

**Point 3's constraint is not a reason to stop the key source by itself.** No document chooses BEE, or a BEE key under SW-GP2 (`OI-SEC-02` (c) is undecided). So the field is free today, and stays free if (c) is answered without SW-GP2. But §8 asks for confirmation against the manual, and the manual has not been read for any of the three points.

### 9.3 Who signs it off, and what to send back

**Firmware, or the electrical owner, with an NXP account:** read the sections named in §9.2 in IMXRT1060RM (the revision read, and its date), and, if NXP grants it, IMXRT1060SRM. For each point, send back the section and the sentence, and confirmed or not. For point 3, also record that `OI-SEC-02` (c) will not burn `BEE_KEYn_SEL` to SW-GP2, or raise it with the principal. Until all three come back, with point 1 allowed to fail as §8 says, the key source stays the failing stub. A reply for point 2 (b) may also come from NXP support or the errata, since the manual may not say.

**Not decided by this section:** whether point 1 failing is accepted is already decided (§8, Q1). The BEE constraint of point 3 is for whoever answers `OI-SEC-02` (c).

## 10. Option A re-based on the STM32N657 (the principal, 2026-12-22)

**Decision (the principal, 2026-12-22):** the main processor changes from the NXP [i.MX RT1062](../GLOSSARY.md#imx-rt1062) to the **STMicroelectronics
STM32N657** (Cortex-M55, up to 800 MHz). The [safety MCU](../GLOSSARY.md#safety-mcu) ([STM32G071](../GLOSSARY.md#stm32g071)) is unchanged. `CLAUDE.md` §4.1;
`docs/reference/hardware-detail.md` §4.1. **Why:** option A needs three hardware facts about the RT1062 (§9). NXP's public
manual settles one (§10.1); the other two are only in IMXRT1060SRM, under NDA, which NXP would not release to the
principal (no corporate structure). ST publishes
the equivalent facts for the STM32N657 in its public reference manual, RM0486. **The PDFs are copyrighted and are not in
the repository;** the sentences below are quoted from them, with section and page. The quotations and
page numbers were checked against the PDFs on 2026-12-22, by the session that recorded the evidence.

**Q2, Q3 and §2.3 are unchanged.** Q1 stays option A (a key derived on the device that neither the factory nor NeurOne
holds); only the hardware under it changes. The firmware is not yet ported (`OI-FWHUB-55`);
what is built of the key source is §11.

### 10.1 What the public i.MX RT1060 Reference Manual showed (history; IMXRT1060RM Rev. 4, 01/2026, checked 2026-12-22)

The public manual was read on 2026-12-22, after §9 was written.

| §9 point | Finding |
|---|---|
| **1. The key-mux lock holds until reset** | **Confirmed.** §11.3.11, `GPR10` field 20, p. 353: *"Lock DCP Key OCOTP/Key MUX selection bit. This is a sticky field, once set it cannot be cleared (only by reset)."* Field 4: *"DCP Key selection bit. 0 Select key from SNVS Master Key. 1 Select key from OCOTP (SW_GP2)."* |
| **New: which reset clears it** | Table 21-3 (§21.3.4, p. 1267): IOMUXC is reset by POR but not by COLD reset; §21.3.4.2.2 (p. 1269): *"The sequence is similar to SRC_POR_B except the IOMUXC, SJC and debug are not reset."* COLD sources include the [watchdog](../GLOSSARY.md#watchdog) and software reset. **So after a watchdog reset the mux would stay locked to the SNVS key, and the bootloader could not derive the RPMB key until a power cycle.** |
| **2 and 3 (`SW_GP2_RLOCK`, BEE)** | **Not checkable in the public manual.** §23.1 (p. 1311): *"Security-related fuses are shown as reserved here. For details, refer to the Security Reference Manual."* The SW_GP2 fuse words (`0x690`) and `BEE_KEYn_SEL` (`0x460[15:8]`) are "Reserved". |

### 10.2 What ST RM0486 Rev 5 (STM32N645/647/655/657) says (checked 2026-12-22)

| Need | RM0486 |
|---|---|
| **A key no software reads** | §48.4.17, p. 2339: *"DHUK, BHK and their XOR combination are not readable by any software (even secure)."* `KEYSEL[2:0]` = 0x1 selects the DHUK; p. 2338: *"the computed DHUK depends on the SAES usage (privilege, security, KMOD[1:0] / KSHAREID[1:0], CHMOD[2:0], CPU, and KEYSIZE context)."* §4.2, p. 201: the RHUK *"is never readable by any software"*. §4.3.15, p. 212: *"BSEC stores a root [HUK](../GLOSSARY.md#huk) that has been programmed by STMicroelectronics during the device manufacturing… obtained from the RNG peripheral… This key cannot be read or programmed by any secure application nor debugger."* |
| **The bootloader alone can derive it (the RT1062's mux lock, replaced)** | §3.4, p. 184: *"The HDPL is represented with a monotonically increasing 2-bit counter register BSEC_HDPLSR (on the system reset), which does not wrap back to zero."* and *"the generated DHUK with a particular HDPL value cannot be re-generated during later temporal stages"*. The bootloader derives the RPMB key, then increments the HDPL before the application runs. |
| **A power-on, pin, brownout, watchdog, software or lockup reset returns the level (the RT1062 watchdog problem, absent)** | §4.5.20, p. 226: `BSEC_HDPLSR` is *"Reset to 0xB4 [level 0] on bsec_hrst (hot reset)."* §4.3.3, p. 203: `bsec_hrst` *"is asserted while the Cortex-M is under reset"*. §14.5.2, pp. 417–418: system reset sources include `iwdg_out_rst`, `wwdg_out_rst`, `SFTRESET` (`SYSRESETREQ`) and `LCKRESET` (these on p. 418). So after a watchdog, software or lockup reset HDPL is back at 0 and the bootloader can derive the key again. **Exit from the chip's Standby mode is the exception: firmware must not enter Standby** (`OI-SEC-06`). §9.2, p. 289: *"In case of boot from a low-power mode (such as Standby mode with [SRAM](../GLOSSARY.md#sram) retention), the bootROM is not executed, and the CPU starts from the boot address defined in Section 16.1"*. Per p. 384, a WKUP pin or [RTC](../GLOSSARY.md#rtc) event restarts from `SYSCFG_INITSVTORCR`, while a pad or watchdog reset during Standby runs the boot ROM again. So a WKUP or RTC wake skips the boot ROM's authentication of the bootloader. The HDPL value on that path is unsettled: the exit is a system reset, but the application reset *"is not asserted when the system exits Standby mode"* (§14.5.2, p. 418), and that reset is what §14.5.7 (p. 419) says drives `bsec_rstn`. |
| **`HKLOCK`, a possible second lock** | §4.5.10, p. 219: *"Once set, this bit is cleared only by BSEC cold or warm reset."* §4.3.3, p. 203 calls `bsec_rst` the *"warm system reset"*, asserted *"by other sources of system reset"*; §14.5.7, p. 419: *"a main reset (bsec_rstn) asserted when an app_rstn is asserted"*, *"a hot reset (bsec_hrstn) asserted when fuse_ok is low"*. Read together, a watchdog, software or lockup reset is a BSEC warm reset and clears `HKLOCK` too. The bootloader must find it clear before deriving; whether to set it after deriving is left to the key-source design. |
| **The peripherals exist** | ST's public headers: `stm32n657xx.h` (`cmsis-device-n6`) has a [USB](../GLOSSARY.md#usb) [OTG](../GLOSSARY.md#otg) HS with `USBPHYC`, SDMMC1/SDMMC2, FMC and `SAES_CR_KEYSEL`; the N6 [HAL](../GLOSSARY.md#hal) (`stm32n6xx_hal_cryp.h`) defines `CRYP_KEYSEL_HW` = *"derived hardware unique key (DHUK 256-bit)"*. |

**How option A works on the STM32N657 (design intent; built form in §11).** At every boot the bootloader runs SAES with
`KEYSEL` = DHUK, in a fixed context, over a fixed label and the eMMC CID (PRV and CRC masked), to derive the RPMB key; it
then increments the HDPL so the application cannot derive the same DHUK, and wipes the key buffer before the jump. No
fuse is burned for the key: the RHUK is ST's, generated on the part, so §8's factory TRNG burn and `SW_GP2` locks go.

### 10.3 Constraints RM0486 adds, each an open item

1. **An invalid key is silently replaced** (`OI-SEC-03`). §4.3.15, p. 213: *"When the key is invalid the SAES peripheral
   uses a default fixed value."* The firmware must check `BSEC_SR` `HVALID` (and that `HKLOCK` is clear) and refuse,
   fail closed, before deriving; a derivation under the fixed value would give every helmet the same RPMB key.
2. **A development board may have no DHUK** (`OI-SEC-04`). Parts are bought closed: §3.2, p. 183: *"Devices are delivered to
   customers in a BSEC-closed state, so the boot ROM execution is enforced."* The limit is development boot (same page):
   *"If the DEV_BOOT pin is set, the boot ROM disables the access to secrets, and opens the debug to allow customer
   development"*. The manual says "secrets" and does not name the DHUK, so a bench check decides whether it is lost there.
   A part reopened to BSEC-open has none: Table 12 (§4.3.7, p. 208) calls the DHUK in SAES "Unusable" in that state.
   Boards without it need a separate, clearly marked development key path that no production build can select.
3. **The key can change for good** (`OI-SEC-05`). §4.3.17, p. 213: on a confirmed tamper *"RHUK information is physically
   cleared to 0 & invalidated"*. §4.3.8, p. 210: blowing an Epoch fuse makes *"impossible the use of all keys derived from
   the RHUK prior to that point"*. **Unverified** (recalled from JEDEC eMMC, not checked): the RPMB authentication key is
   programmable once per eMMC, so a changed DHUK could leave the helmet permanently unable to update. Checked against the
   eMMC standard and the chosen part's datasheet under `OI-SW02-05`.
4. **Which level the OEM bootloader runs at** (`OI-SEC-06`). §3.4 calls HDPL 1 the *"Updatable root of trust (uRoT)"*;
   §4.3.10, p. 210 says level 1 is ST-signed or ROM code and level 2 is *"the OEM signed code… second stage of the secure
   boot"*. The two disagree; a bench check on a closed part decides at which level NeurOne's bootloader derives the key and
   to which it increments. The HDPL value after a wake
   from Standby is unsettled too; firmware must not enter Standby (§10.2).

5. **The key is secret only on a locked part** (`OI-SEC-02`; ST UM3234 Rev 6, read 2026-12-22). In the `CLOSED_UNLOCKED` life
   cycle the boot ROM checks the bootloader's signature, but a failed authentication *"continues the process"* (§5.1, p. 35),
   so any image can run as the bootloader and derive the RPMB key. Only `CLOSED_LOCKED_PROVD` enforces it: OTP124 bit 20 = 1
   and OTP18 = 0x1EF (Table 7, p. 9). **The lock is therefore a condition of shipping, not an optional hardening.**

**A fact for the record, not a design change:** the STM32N657 has a fuse-backed bootloader version counter,
`oem_fsbl_monotonic_counter`, in OTP20 (positions 1–32) and OTP21 (33–64) (RM0486 Table 18, p. 241). The rollback floor
stays in the RPMB, as the principal decided. The boot ROM burns OTP20–21 up to the bootloader image's version, to at most 63,
and only in the locked life cycles (UM3234 Rev 6 §5.3.4, p. 38), so the bootloader has at most 63 version steps over the
product's life.

**Superseded RT1062 work** (`OI-PRIV-117`): the DCP driver `firmware/bootloader/include/np_dcp.h` and the DCP code of PR
#1509 (`REQ-RPMBK-08`), and the [CAAM](../GLOSSARY.md#caam) naming of `OI-PRIV-107`, are RT1062-specific and are replaced, not ported, when the
key source is built on SAES.

## 11. The key source written for the STM32N657 (2026-12-22; host-tested, in no image)

**What exists.** `firmware/bootloader/src/np_rpmb_key_n6.c`, a module of its own, with its host tests and a compile check for the
Cortex-M55. Its requirements are `REQ-RPMBK-09` to `-11` (`NP-REG-UPG-001` §7.10). **What does not change:** the bootloader is still the
RT1062 build, with the failing stub and the DCP driver in place, so the device still refuses every OTA and DFU image. The bootloader's port
swaps them (`OI-FWHUB-55`, `OI-PRIV-117`). RM0486 statements below are §10's, or were supplied the same way and carry their page.

### 11.1 Derive, or unwrap a stored key: derive

The manual offers two ways to use the DHUK: encrypt a fixed input with it (§48.4.17), or keep a key wrapped under it
(wrapped-key mode, §48.4.14, p. 2330). **The key source derives.** The RPMB key is `REQ-RPMBK-07`'s construction, unchanged,
with SAES under the DHUK as its AES-128. The reasons:

- **The key has to reach RAM.** The RPMB MAC is HMAC-SHA256 in software (`OI-SW02-01`), so a key that wrapped-key mode leaves inside SAES
  cannot be used for it.
- **Nothing is stored.** A wrapped key needs a home that a factory reset does not erase, and Config is erased (§3, option C).
- **The construction and its test vectors stay as they are.** Its strength stays 128 bits, as §3 option A gave.

### 11.2 The order in the bootloader

1. Read BSEC. Refuse unless the part is closed, `HVALID` is set, `HKLOCK` is clear, the level is the expected one, the next-level increment is 0
   (`BSEC_NEXTHDPLCR`, §4.3.10, p. 211) and the epoch selection is 0 (`BSEC_EPOCHSELCR`, §4.3.8, p. 210). The last two also feed the DHUK. Epoch 0 is
   the one the boot ROM always sets; it sets the other only when a fuse asks for it (Table 18, p. 240).
2. Read the eMMC's CID, reset SAES (the boot ROM may have used it), load the DHUK and derive, checking the key-error flag after the load and after every block.
3. Reset SAES, read BSEC again and refuse if anything changed. The caller uses the key and wipes it.
4. After the last use: wipe every copy, raise the level with `np_rpmb_key_n6_seal()`, which reads it back, and hand over only if it succeeded.
   The port adds this call (`REQ-RPMBK-09` (e)). RM0486 says system reset erases AXISRAM1 and 2 (Tables 33 and 34, p. 291); the wipe is still
   explicit, because the application runs without a reset in between.

**The seal does not set `HKLOCK` as well** (§10.2 leaves that to this design). Nothing quoted in §10.2 ties `HKLOCK` to a level, so it is taken to shut
the hardware key off for everything until the next reset, and the application may need a key of its own under its own level's DHUK (`OI-PRIV-107`). The
level already keeps the RPMB key from it.

### 11.3 No development key path, and a key that no longer matches

- **A board without a DHUK is refused (`OI-SEC-04`).** Parts are delivered closed (§10.3 item 2), so a board normally has its DHUK, and the
  host tests run the logic without one. A board that was reopened, or started in development boot, installs no image. A second key path would be a software-readable key that has to be
  kept out of every production unit, for little gain. `OI-SEC-04` still decides whether one is ever added.
- **A key that no longer matches (`OI-SEC-05`).** After a tamper or an Epoch fuse, the eMMC's answers no longer verify. The bootloader refuses every
  image and never sends a key-programming request (`REQ-RPMBK-11`). Recovery is the station's (Q2 (b)), with a new eMMC.

### 11.4 The key is secret only on a locked part

**Condition of the design.** The code checks that the part is BSEC-closed. Closed is not locked. ST's boot ROM guide (UM3234 Rev 6, supplied by the
principal and quoted by the coordinating session; not read here) says of the CLOSED_UNLOCKED life cycle that first-stage *"Authentication is not mandatory"* (Table 3, p. 4), and
that when secure boot fails, *"CLOSED_UNLOCKED: The secure boot continues the process"* (§5.1, p. 35). So anyone who can load an image into an
unlocked part can run their own bootloader at our level and derive the RPMB key. The seal does not help, because their code runs instead of ours, and
no check in our bootloader can. Only CLOSED_LOCKED_PROVD stops it (OTP124 bit 20 = 1 and OTP18 = 0x1EF, Table 7, p. 9). **No unit ships until that
lock is blown and read back**, which is part of `OI-SEC-02`.

**The second source is limited.** SAES exists only on the STM32N655 and N657 (DS14791 Rev 12, same provenance), so the N645 and N647 cannot replace the part.

### 11.5 Bench checks, before release

- The level at the bootloader's entry (`OI-SEC-06`). The code expects 1 (`UC-430`) and refuses at any other.
- That the DHUK works at a 128-bit key size: §48.4.17 lists the key size in its context, while ST's HAL comment calls the DHUK "256-bit".
- That the same key returns after a power-on, watchdog and software reset, and a different one after the seal.
- What `HVALID` and `HKLOCK` read after a tamper, and in development boot. While a confirmed tamper is active the boot ROM *"ends in an infinite loop"* (UM3234, p. 9),
  so the bootloader does not run at all then.
- **On a sacrificial part: is the DHUK the same before and after the CLOSED_LOCKED_PROVD fuses are blown?** The manuals do not say. `NP-REG-UPG-001` §7.10
  keys the RPMB before the locks, so if the DHUK changes there, every unit keyed that way refuses every image for life. **This blocks the station procedure until measured.**

**Found for the port:** linking the module and the Rust derivation into the RT1062 bootloader put its image over the linker script's 48 KiB limit (CI,
2026-12-22), so the ported bootloader needs room for them.
