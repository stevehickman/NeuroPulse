# Questions for the principal: OI-PRIV-127, the store a factory reset leaves alone

**Status:** ANSWERED 2026-12-31 by the user, in chat: Q1 **A**, Q2 **K1**, Q3 **R1**, Q4 **S2**, each as recommended (§4). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#340](https://github.com/stevehickman/NeuroPulse/issues/340) ([eMMC](../GLOSSARY.md#emmc) data at rest and its real backing). No new issue was opened.

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-PRIV-127` in `docs/status/pending-decisions.md`).

**To:** [the principal](../GLOSSARY.md#the-principal). Q2's construction also goes to the cryptography reviewer (`OI-EMMC2-02`), who has not been named.

**Response needed:** an option for each of Q1 to Q4, a short reason, anything that would reopen it, and your name, role
and the date.

Every factual claim is marked **(checked: source)**, read on `main` at `e9ebc83` on 2026-12-31, or **(assumed)**.

## 1. What needs the store, and what is already settled

A factory reset wipes Config, and the factory region of `OI-RESET-07` is written once and locked. Two values must outlive
a reset and still change in the field:

- **The [transfer secret](../GLOSSARY.md#transfer-secret) `e`**, 72 bytes with its pending replacement. The helmet shows it when it is registered to a
  new owner, and that ends the earlier registration (your ruling of 2026-12-29, `OI-PRIV-119` Q1 K).
- **The recall certification**: a recall on this helmet was dealt with, so another phone does not ask again (your ruling
  of 2026-12-09, `OI-PRIV-106`). Its contents are not decided (`OI-PRIV-106` (7)).

Both change a few times in a helmet's life. Neither may say anything about a person (`CLAUDE.md` §5.1).

These parts need no ruling and are being built now, whatever the answers: a fixed list of the records allowed in the
store, two copies of each record so that a power cut leaves the old one or the new one, a refusal when neither copy can
be trusted, and a CI check that fails when a record or a writer is added without being admitted by name.

## 2. The questions

### Q1. Where does the store live?

| Option | What it is | What it costs |
|---|---|---|
| **A. A small area of its own on the eMMC** *(recommended)* | A 1 MiB partition that no reset step names, written directly by the hub firmware, two copies of each record far apart in it | A change to the partition table, which is locked and needs an approved change order (checked: `NP-FW-EMMC-001` `EMMC-PT-03`). The table must be re-cut anyway, because it is larger than an 8 GB chip (checked: `OI-FWHUB-63`). No protection against someone with the chip on a bench putting an older copy back |
| **B. The eMMC's replay-protected area ([RPMB](../GLOSSARY.md#rpmb))** | The area that already holds the firmware rollback floor | **The hub firmware cannot write it, by your own ruling.** The bootloader alone reads and raises the floor (checked: `oi-priv-32-rpmb-key-source.md` §8, 2026-12-20), and it seals the area's one key before the hub firmware starts (checked: `firmware/bootloader/include/np_rpmb_key_n6.h`). Either the hub firmware gets that key, and an exploited hub firmware could then lower the floor and install old firmware; or every registration needs a restart so that the bootloader can write for it, from a request it cannot authenticate |
| **C. The eMMC's second boot area** | A hardware area outside the partition table | It is reserved for the backup copy of the bootloader and is write-protected (checked: `NP-FW-EMMC-001` §4.1) |

What B would add is protection against replaying an old copy. It buys little here: a replayed `e` is one the registry has
already replaced, so it ends no one's registration, and a replayed certification only makes the app ask again (assumed
for the certification, whose contents are not decided).

**Recommendation: A.** The new area must not share a hardware write-protection group with the factory region, or locking
one would lock both (assumed: the group size is the chip's, and no chip is selected, `OI-EMMC2-03`).

### Q2. Whose key encrypts it?

Whoever has `e` can end the current owner's registration by registering over it. Someone holding the whole helmet can
already do that, by resetting the pairings and pairing as admin (checked: `oi-priv-119-helmet-id-and-transfer-secret.md`
§2 Q1). So encryption protects `e` only when the chip, or a copy of it, is read without the helmet: a chip replaced at the
Depot, or a discarded board.

| Option | Who can read the store | What it costs |
|---|---|---|
| **K1. A key only this helmet's processor can make** *(recommended)* | This helmet only. NeurOne cannot | The key is derived inside the [STM32N657](../GLOSSARY.md#stm32n657)'s secure [AES](../GLOSSARY.md#aes) engine, at the level the hub firmware runs at. Which engine and level is still to be confirmed on a bench (checked: `OI-PRIV-107`, `OI-SEC-06`), so the store refuses to work until then. If the main board is replaced, or the chip's tamper protection clears its key (checked: `OI-SEC-05`), the store can no longer be read, which is Q4 |
| **K2. The key Config uses** | This helmet, and NeurOne, which can re-derive that key from its root key and the serial (checked: `NP-FW-NVRAM-001` §3.2) | NeurOne could take `e` from a returned chip. The encryption layer for Config is not built either (checked: `OI-RESET-05`) |
| **K3. No encryption**, only a check for damage | Anyone with the chip | Least work |

**Recommendation: K1.** It keeps NeurOne out of a secret it has no use for.

### Q3. Do the two values share a record?

| Option | What it is | What it costs |
|---|---|---|
| **R1. One store, a separate record for each** *(recommended)* | The recall certification gets its own named record, with its own layout, admitted when `OI-PRIV-106` decides its contents | None now |
| **R2. One record holding both** | Every write rewrites both | A failed write of one can damage the other, and `e`'s layout, already built and tested, changes when the certification's does |

Under either, the store's own rule applies to the certification: it may say which recall and what was done, never who
certified it.

**Recommendation: R1.**

### Q4. What if the record of `e` can no longer be read?

As built, the hub then refuses every registration step for good, because a new `e` written over an unreadable one would
leave the earlier registration impossible to transfer (checked: `firmware/hub_control/include/np_transfer_secret.h`,
"FAILING CLOSED"). Two copies make this rare, but K1 makes it certain after a main-board replacement.

| Option | What happens | What it costs |
|---|---|---|
| **S1. Stay refused** | The helmet can never again be registered with a transfer secret | An owner with a repaired helmet cannot register it or transfer it |
| **S2. The owner may start over** *(recommended)* | The admin pairing sends a signed command that clears the unreadable record, and the next registration starts as a first one | The earlier registration, if it was someone else's, stays until its own date or until that owner ends it. One more request in the command set of `NP-FW-HUB-001` §6.13 (c), which is not built yet |
| **S3. The hub starts over by itself** | An unreadable record is treated as none | A passing read fault could discard a good `e` with nobody asking for it |

**Recommendation: S2**, and only for a record whose copies were both read and both refused, never after a read error.

## 3. Not asked

- The encryption's exact construction and its label are the cryptography reviewer's (`OI-EMMC2-02`), in `no_std` [Rust](../GLOSSARY.md#rust)
  (`CLAUDE.md` §22).
- The eMMC's pins, its size and the re-cut partition table stay with `OI-FWHUB-62`, `OI-EMMC2-03` and `OI-FWHUB-63`.
  Until the pins are declared, the eMMC driver refuses to start, so no store on it works on a device.

## 4. Ruling (the user, in chat, 2026-12-31)

"Accept A K1 R1 S2": every recommendation above.

- **Q1 A.** The store is a partition of its own on the eMMC. It is 1 MiB cut from the end of the [safety MCU](../GLOSSARY.md#safety-mcu) staging area, so
  no other partition moves (`ECR-EMMC-004`, `NP-FW-EMMC-002` §D.8).
- **Q2 K1.** It is sealed under a key only this helmet's processor can make. NeurOne cannot read it.
- **Q3 R1.** The transfer secret has a record of its own. The recall certification gets another when `OI-PRIV-106` (7)
  decides its contents.
- **Q4 S2.** The owner may start over by a signed command, only when both copies were read and refused. The hub also empties
  the module book and renews the [warranty token](../GLOSSARY.md#warranty-token) then, because it cannot tell whether the next registration is the same
  owner's. The design added that, for the reason `REQ-FWHUB-146` gives; the ruling did not name it, and the user accepted it
  on 2027-01-01 ("Keep it").

Recorded in `NP-FW-NVRAM-001` §3.6 and `NP-FW-HUB-001` §6.13 (c) (`REQ-FWHUB-148`, `REQ-FWHUB-149`, `REQ-FWHUB-155`);
`OI-PRIV-127` in `docs/status/pending-decisions.md`.
