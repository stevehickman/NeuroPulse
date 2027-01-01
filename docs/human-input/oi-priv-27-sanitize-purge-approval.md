# Decision for the principal: OI-PRIV-27 (NP-PRIV-ANALYSIS-004) (f), whether the factory reset's eMMC SANITIZE is NeurOne's approved Purge

**Status:** PARTLY ANSWERED 2026-11-30 by [the principal](../GLOSSARY.md#the-principal) for Q1: option A, with the four conditions as written; the removal-type check (condition 2) is built. Q2 is with regulatory review (not yet named) and unanswered. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#955](https://github.com/stevehickman/NeuroPulse/issues/955)

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-PRIV-27` (NP-PRIV-ANALYSIS-004) (f) in `docs/status/pending-decisions.md`)

**To:** the principal; regulatory review for Q2

**Response needed:** a choice on Q1 and Q2 (§5), the conditions you attach, and your name, role and date.

**Q1 is decided (2026-11-30): option A.** It is recorded in `NP-FW-EMMC-002` §B.3 and in the decisions log.
Conditions 1 and 3 are owed. Q2 is not decided.

## 1. Why this brief exists

The factory reset (`NP-FW-EMMC-002` §B.3) erases [UHDR](../GLOSSARY.md#uhdr), [SHDR](../GLOSSARY.md#shdr) and Config, then runs [eMMC](../GLOSSARY.md#emmc) SANITIZE at R-7a. The
spec calls that a Purge: recovery "infeasible using state-of-the-art laboratory techniques", as opposed to a
Clear, which protects only against "simple noninvasive data recovery techniques using the same host interface
available to the user" ([IEEE 2883-2022](../GLOSSARY.md#ieee-2883) §3.1). The difference matters because wear levelling leaves old copies of
UHDR ciphertext, the wrapped UHDR key and SHDR history in blocks the host cannot address. A Clear leaves those
copies for anyone who desolders the eMMC.

[NIST SP 800-88r2](../GLOSSARY.md#nist-sp-800-88) (September 2025) no longer lists techniques for any medium. §4.4 says sanitization should comply
with IEEE 2883 "or a standard that is identified as acceptable by organizational policy". So IEEE 2883-2022 was
read against the reset on 2026-11-30, from the copy you supplied. It is a licensed document and is not committed.

## 2. What IEEE 2883-2022 says about this headset

- **eMMC is not one of its media types.** Table 3 lists the types the standard covers. §8.4 covers only storage
  devices on the ATA, SCSI and NVMe command sets; Table 6 puts UFS under SCSI, and eMMC is under none of them.
- **As media, it offers no Purge.** §8.8, "Embedded flash on boards and storage devices", gives Purge as "Not
  applicable. See destruct (8.8.3)." §8.7, "Memory cards", lists MMC and gives Purge as "Not applicable. See
  destruct (8.7.3)", then adds: "Optional protocol-specific commands can perform a purge sanitization method that
  can be organizationally approved."
- **As a device, it is Annex A.3** (normative), "Devices with built-in storage": "phones, tablets, media players,
  watches, game consoles, and so on". A.3.2 Purge reads: "Use an organizationally approved technique (e.g., factory
  reset) that deletes the user data." It also says: "The device manufacturer or service provider can provide a
  vendor-specific purge capability that applies organizationally acceptable storage-media-dependent techniques
  (e.g., overwriting or block erasing) or cryptographic erase to help ensure that data recovery is infeasible. This
  vendor-specific purge sanitization method should be organizationally reviewed for purge effectiveness … If the
  effectiveness of the purge sanitization method is not acceptable, then use the destruct sanitization method."
- **What a purge technique must reach.** §6.3: overwrite, block erase or cryptographic erase, "when applied to all
  addressable and nonaddressable physical storage media". §6.5.2 describes block erase through "sanitize commands,
  which can specify that all accessible and inaccessible erase blocks capable of containing user data are erased".
  That is what eMMC SANITIZE claims: JESD84-B51 §6.6.11 says SANITIZE "requires the device to physically remove
  data from the unmapped user address space", "according to Secure Removal Type".
- **Verification.** §7.1: "For the purge sanitization method, a full verification … of the addressable storage
  media should be performed." The standard "does not require verification of the actual functioning of the
  command".
- **Medical equipment.** Annex C (informative) lists "medical equipment" among technologies for which "This
  standard does not make any recommendations for security".

**So the standard does not make R-7a a Purge, and does not rule it out either.** It is a Purge only if NeurOne,
as the organization, approves it as a vendor-specific purge after reviewing its effectiveness. That approval is
yours to give.

## 3. What is already known and what is assumed

- **Built:** ERASE then SANITIZE, the sequence JESD84-B51 §6.6.13 recommends ("New system level implementations
  … should use Erase combined with Sanitize"). A failure keeps the reset in progress, with no fallback to a plain
  erase (`REQ-SW02-13`). Erases are whole erase groups (`REQ-SW02-17`).
- **Not built:** any check of `SECURE_REMOVAL_TYPE` (EXT_CSD [16], JESD84-B51 §7.4.120). The code leaves it at the
  part's default, which may be "vendor defined" (bits [5:4] = 0x3). It is also not set: bits [5:4] "can be set once
  during system integration by host".
- **Not known:** the part. None is selected (`OI-EMMC2-03`), so no manufacturer has said what its SANITIZE does.
  JESD84-B51 §6.6.11 already says applications "must work with individual device manufacturers to ensure this
  operation is performing properly".
- **Cryptographic erase cannot stand in today** (`NP-FW-EMMC-002` §B.3, 2026-11-29 callout). Every copy of the
  UHDR key material that can be sanitized lives in wear-levelled eMMC. The `hw_bind` key is [OTP](../GLOSSARY.md#otp), and the [SNVS](../GLOSSARY.md#snvs)
  domain is lost at power-off. IEEE 2883 §6.5.3 requires that "all copies of the encryption keys used to encrypt
  the target data are sanitized", or a wrapping key.

## 4. Options

**A. Approve ERASE then SANITIZE as NeurOne's vendor-specific purge, under IEEE 2883 A.3.2, with conditions**
(recommended):

1. The part is qualified only with the manufacturer's written statement that its SANITIZE physically removes data
   from all unmapped space, including retired blocks and caches, and with the removal type it uses
   (`OI-EMMC2-03`). JESD84-B51 §6.6.11 already asks for this.
2. `SECURE_REMOVAL_TYPE` is configured to an erase (0x0) or an overwrite (0x1, 0x2), never "vendor defined" (0x3).
   Firmware refuses to report a purge otherwise, so §6.5.1 or §6.5.2 names the technique.
3. `FAI-RESET-01` does the §7.1 full verification: after a reset, every erased partition reads back as erased
   through the host interface.
4. Documents call R-7a "a vendor-specific purge, approved by NeurOne under IEEE 2883-2022 A.3.2". They never call
   it a Purge the standard lists for eMMC.

*Cost:* one part-qualification condition, one firmware check (small, with a requirement row and tests), and one
bench step already planned. *Risk:* the purge rests on the eMMC vendor's implementation, which the host cannot
see. §8.1 calls this a trade-off that "requires trust and assurance from the vendor".

**B. Do not approve: the factory reset is a Clear** (IEEE 2883 A.3.1, "an organizationally approved method (e.g.,
factory reset) that removes access to user data").

*Cost:* no engineering. Every document that says the reset purges, and any privacy statement built on it, is
corrected to Clear. The UHDR ciphertext left in wear-levelled blocks is then protected only by its encryption
and the person's credential, against anyone who desolders the eMMC and brute-forces the credential offline.
The code is unchanged, so no protection is lowered, but the assurance stated is lower.

**C. Add a cryptographic erase that does not depend on the eMMC.** Put one random key-derivation input of 256 bits
in a small storage device that overwrites in place: an [EEPROM](../GLOSSARY.md#eeprom), which IEEE 2883 §8.9.3.2 purges by overwrite with
verification. Mix it into the UHDR key-wrapping derivation, never write it to eMMC, and overwrite it at reset.
§6.5.3 then holds by sanitizing a wrapping key: "it is acceptable to perform cryptographic erase by sanitizing a
corresponding wrapping key."

*Cost:* a [BOM](../GLOSSARY.md#bom) part, an electrical and hardware change, firmware, and a §5.1 key-design review (`OI-PRIV-12`).
*Gain:* a purge whose basis is in the standard's own text, independent of the eMMC vendor. It can be added
alongside A rather than instead of it.

## 5. Questions

- **Q1.** Option A, B or C (or A now and C at the hardware design)? If A, do you accept conditions 1 to 4, or
  which do you change?
- **Q2 (regulatory review).** IEEE 2883 Annex C says the standard makes no recommendations for medical equipment.
  [T1](../GLOSSARY.md#t1) is a wellness device; [T2](../GLOSSARY.md#t2) is a [510(k)](../GLOSSARY.md#510k) target (`CLAUDE.md` §1). Does the Q1 approval extend to T2, or does
  T2's regulatory route need its own basis for sanitization?

## 6. What to send back

The choice on Q1 and Q2, a short rationale (`CLAUDE.md` §18 wants a derivation), anything that would reopen it
(for example, a revision of IEEE 2883 that names eMMC), and your name, role and date. The answer is recorded in
`NP-FW-EMMC-002` §B.3 and in the decisions log, and `OI-PRIV-27` (f) closes then.
