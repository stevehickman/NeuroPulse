# Decision brief: OI-SVC-03: replacing the storage chip (eMMC) in the field, and what a tier B shop may do

**Status:** PARTLY ANSWERED 2026-12-20. Q1 to Q3 ANSWERED ([the principal](../GLOSSARY.md#the-principal) accepted the recommendations, section 5); Q4 DRAFT, not sent. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1326](https://github.com/stevehickman/NeuroPulse/issues/1326) (the three draft service procedures)

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (a document read for `OI-SVC-03`, `docs/external-facing/service-procedure-repair.md` R3). No names assigned.

**To:** [the principal](../GLOSSARY.md#the-principal) (service owner), with Hardware and Firmware. Q1 to Q3 are the principal's; Q4 is Hardware's.

**Response needed:** an option for each question, a short reason (`CLAUDE.md` §18), what would reopen it, and a name, role and date.

**Never contains** a person's data (`CLAUDE.md` §5). Nothing here was measured: no hardware exists.

## 1. What the documents establish

| Question | Answer | Where |
|---|---|---|
| Which unit carries the [eMMC](../GLOSSARY.md#emmc)? | **The [control hub](../GLOSSARY.md#control-hub).** The factory step names "the unit, with its hub board, eMMC and bootloader fitted"; the [i.MX RT1062](../GLOSSARY.md#imx-rt1062) (the eMMC's host) is on the hub [PCB](../GLOSSARY.md#pcb); every erase, format and key step is the hub's. Some documents say "this headset" for the same device (`NP-FW-EMMC-002` §B.4), so the wording is loose, but no document places an eMMC in the headset. **Not stated outright:** no document says in one sentence that the headset has no eMMC of its own | `NP-REG-UPG-001` §7.10 "Inputs"; `NP-HW-HUB-001` (RT1062 on the hub PCB); `NP-FW-NVRAM-001` §2 |
| Which parts of it are on the chip? | Firmware banks A and B, the [safety MCU](../GLOSSARY.md#safety-mcu) staging area, Config (16 MiB), [SHDR](../GLOSSARY.md#shdr) (512 MiB), [UHDR](../GLOSSARY.md#uhdr) (6,903 MiB), Scratch. Config holds the [warranty token](../GLOSSARY.md#warranty-token), the device serial, the factory calibration, the wrapped UHDR master key record and the SHDR key | `NP-FW-NVRAM-001` §2 |
| Soldered or socketed? | **Not established.** No document says. No eMMC part is selected (`OI-EMMC2-03`); the tier B document lists "a storage-chip (eMMC) adapter" among equipment, which implies a socket or a reader, and nothing more | `service-tier-b-electronics-repair.md`; `OI-EMMC2-03` |
| What must be opened to reach it? | **Not established.** The only service access the hub documents define is the quarter-turn captive door over the fan and heatsink (F-04) and the port covers (F-02). Neither is said to expose the PCB. The hub's housing, its fasteners and the board's position are not specified, and `NP-TOOL-HUB-001` does not list a PCB access | `NP-TOOL-HUB-001` F-02, F-04 |
| Do the keys sit on the chip? | **The keys that open the person's data do not.** The UHDR key's wrapper is derived from the person's credential and the RT1062's **fused** key (`hw_bind`), which is [one-time-programmable](../GLOSSARY.md#otp) in the processor, not in the eMMC. The chip holds only wrapped copies. So a swap on the same hub leaves the fused key in place, and the person's backup, opened with their recovery code, can be re-bound to the same hub under a new credential (`REQ-EMMC2-03`, `REQ-EMMC2-04` (c)). The old chip's UHDR is unreadable to anyone without the person | `NP-FW-EMMC-002` §C.2, §C.8; `CLAUDE.md` §5.1 |
| Does a blank chip start? | **No, by design.** The rollback floor lives in the chip's [RPMB](../GLOSSARY.md#rpmb), under a key programmed once per part. A blank or wrong-key RPMB makes the bootloader refuse every image. The factory step (`NP-REG-UPG-001` §7.10) writes the key and the first floor record, and **no one else can**: the bootloader never writes a first record, and "no automatic programming" is the design (a blank-part interposer would harvest the key). A chip swapped in a shop would therefore not boot until a provisioning step runs | `NP-REG-UPG-001` §7.10; `REQ-RPMBK-01` to `-06`; `oi-priv-32-rpmb-key-source.md` §4 |
| Can the recovery tool (R2) supply that? | **No.** Recovery [USB](../GLOSSARY.md#usb) loads only a signed firmware image behind the same floor check, and today the device build refuses every image because the key, the MAC and the floor store are not all built | `NP-FW-HUB-001` §2.5; `OI-PRIV-32`, `OI-SW02-01` |
| Who may program a blank RPMB after manufacture? | **Undecided.** The brief recommends (b) the unit returns to the factory fixture until a service network exists, then (a) a service authorisation signed by a NeurOne service key. It is DRAFT, not sent | `oi-priv-32-rpmb-key-source.md` §4 (Q2) |
| What of the unit's identity is on the chip? | The serial, the calibration and the wrapped SHDR key are to move to a protected factory region (`OI-RESET-07`), **not yet specified**. The warranty token is in Config and is not in that list. A blank chip has none of these | `NP-FW-EMMC-002` Rev 42 note; `OI-RESET-05`, `-07`, `-08` |

## 2. What follows for a tier B shop

**Established:** the chip is the hub's. Nobody, tier B included, can recover the person's data from it, and it needs no one to. A new chip must be provisioned by a step that only the factory fixture, or a not-yet-designed signed service authorisation, may run. **So a tier B shop cannot, today, finish a storage-chip replacement on its own equipment, whatever else is decided.** The swap would leave a helmet that refuses every image, with no serial and no calibration.

**Not established:** the access method, whether the chip can be removed at all, the provisioning route, the position of the warranty token, and any tool or figure. None of these is invented here.

**Consequence for R3:** step 3's "send the helmet to the Depot" stays correct, and the stated reason can be sharpened: *the replacement chip has to be provisioned at a NeurOne fixture*. Nothing in R3 should be loosened until Q1 to Q4 are answered and built.

## 3. Questions

**Q1. Who provisions a replacement chip?** (This is `oi-priv-32-rpmb-key-source.md` Q2, asked here for its service effect.)

| Option | Effect on tier B |
|---|---|
| **A. The Depot only.** Storage faults stay with the Depot; tier B does intake and routing | R3 keeps its Depot route. No new key, no new procedure |
| **B. Tier B swaps the chip; the Depot's fixture provisions it** | Two trips, and a helmet that cannot boot between them. Adds a tier B access method (Q4) and an interim state to explain to the person |
| **C. Tier B swaps and provisions with a signed service authorisation** | Field repair. Needs the service signing key, its custody (like `OI-UPG-08` (i)), a tool and a rule for what a shop may sign. Largest build and trust cost |

*Recommendation: A now.* It follows `oi-priv-32-rpmb-key-source.md`, which recommends the factory fixture until a service network exists. B has no benefit over A until the access method exists. Revisit toward C only when eMMC replacement is a real service volume.

**Q2. Is a chip swap a transfer of the helmet?** Config holds the warranty token; a new chip has none, and a factory reset makes a new one that the owner must register (`NP-FW-EMMC-002` §A.6, history archived and flagged transferred).

| Option | Effect |
|---|---|
| **A. A swap is a reset.** A new token; the owner registers again; SHDR history splits at the swap | No new storage rule. The owner of a helmet in warranty re-registers because the chip failed |
| **B. The token survives.** It moves to the factory region of `OI-RESET-07`, so the Depot restores it and the history continues | Needs the region specified and the token added to it. The token is then held beside the serial |

*Recommendation: B,* since the owner did nothing to change the helmet's ownership and a re-registration after a repair would be a surprise. It needs the principal to confirm because the token is the one value that links SHDR to the owner (`OI-PRIV-33`, `OI-PRIV-55`).

**Q3. The old chip.** R3 says return it to the person or destroy it, "as NeurOne directs". It holds ciphertext of the person's data and of the SHDR, plus the wrapped key records, and it is **never imaged or kept** by a partner (`CLAUDE.md` §5).

| Option | Effect |
|---|---|
| **A. Destroy it at the shop, with a record of the serial and date** | Nothing to carry; a destruction method to define |
| **B. Return it to the person** | The person may want it; it carries nothing they cannot already open with their own key |
| **C. The Depot takes it** | Fits `NP-REG-UPG-001` §7.10 ("the old part is scrap") for a part that holds another key |

*Recommendation: A where the shop swaps, C where the Depot does.* This is a plain choice and has no derivation behind it.

**Q4 (Hardware).** Is the eMMC soldered or socketed, and what is opened to reach it? Nothing in the hub's tooling or board documents answers either. The answer decides whether tier B can ever do the swap (Q1 B or C).

## 4. What to send back

Q1 to Q3: an option, a reason, what would reopen it, name, role, date. Q4: the access method, or "Depot only".

**What the answers change:** `service-procedure-repair.md` R3 and `service-tier-b-electronics-repair.md`. **`OI-SVC-03` closes** when the choices are in the hardware and firmware specifications and R3 states them, with the rule that no one reads the old chip.

## 5. Rulings recorded

**2026-12-20, [the principal](../GLOSSARY.md#the-principal) (service owner):** accepted the recommendation on each of Q1, Q2 and Q3. No separate reason or reopening condition was given beyond the brief's; the reasons recorded are the brief's own, and a ruling here reopens on the conditions it states.

| Question | Ruling | Reason (the brief's) | Reopens when |
|---|---|---|---|
| **Q1** who provisions a replacement chip | **A: the Depot only.** Tier B does intake and routes; it does not swap or provision a chip | A blank chip refuses every image by design, and only the factory fixture, or a not-yet-designed signed service authorisation, can provision it (`oi-priv-32-rpmb-key-source.md`). B has no benefit over A until the access method exists | eMMC replacement becomes a real service volume (toward C), or Q4 shows a shop can reach the chip and `OI-PRIV-32` settles a signed service authorisation |
| **Q2** is a chip swap a transfer | **B: the warranty token survives**, held in the protected factory region of `OI-RESET-07`, so the Depot restores it and the history continues | The owner did nothing to change the helmet's ownership, so a re-registration after a repair would be a surprise. The token is the one value linking SHDR to the owner (`OI-PRIV-33`, `OI-PRIV-55`), and this ruling is the principal's confirmation that the brief asked for | The factory region cannot hold the token, or counsel finds a swap must break the link |
| **Q3** the old chip | **A where a shop swaps, C where the Depot does.** With Q1 ruled A, the Depot swaps, so **the Depot takes the old chip**; the shop-side destruction rule applies only if tier B ever swaps | `NP-REG-UPG-001` §7.10 ("the old part is scrap") for a part that holds another key. The chip is never imaged or kept (`CLAUDE.md` §5) | Q1 is reopened toward B or C |

**What is built, and what is not.** Nothing here is built. Q2 B needs the protected factory region specified with the token added to it (`OI-RESET-05`, `-07`, `-08`), and the Depot's provisioning fixture is the factory step of `NP-REG-UPG-001` §7.10. **Q4 stays open** and is Hardware's: it no longer decides whether tier B swaps (Q1 ruled A), only whether tier B can ever do so. `OI-SVC-03` closes when the choices are in the hardware and firmware specifications and `service-procedure-repair.md` R3 states them.
