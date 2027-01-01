# Decision brief: OI-PRIV-32 (NP-PRIV-ANALYSIS-004): should the normal boot refuse an installed bank below the rollback floor?

**Status:** ANSWERED 2026-12-20 by [the principal](../GLOSSARY.md#the-principal) (§6): **Q1 C** now, with **D** as the follow-up once the [RPMB](../GLOSSARY.md#rpmb) key source is built; **Q2.1 (a)**; **Q2.2 (b)**. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#960](https://github.com/stevehickman/NeuroPulse/issues/960)

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`docs/status/pending-decisions.md` `OI-PRIV-32` (NP-PRIV-ANALYSIS-004); raised again by the boot-bank [open item](../GLOSSARY.md#open-item) that PR #1495 raises and PR #1500 closes)

**To:** [the principal](../GLOSSARY.md#the-principal). The trade is between availability and anti-rollback, so Firmware (the bootloader's owner) and Risk should be consulted. No names are assigned.

**Response needed:** an option for Q1, and for Q2 if Q1 is B or C; a short reason (`CLAUDE.md` §18); what would reopen it; and a name, role and date.

## 1. The question

1. **Q1.** When no [OTA](../GLOSSARY.md#ota) trial is pending, the bootloader boots an installed bank after checking only its signature and hash. Should it also refuse, or set aside, a bank whose signed version is below the rollback floor?
2. **Q2.** If it should: what happens when no bank at or above the floor will boot, and what happens when the floor cannot be read?

## 2. Where things stand once PRs #1495 and #1500 are merged

Neither PR is merged at the time of writing. This section describes the code on their branches, refreshed on 2026-12-20 against #1500's head `2bbc3c06`, which fixes the review's findings P1 to P4.

**The floor (`REQ-SW02-15`, PR #1495).**
- The floor is kept in the [eMMC](../GLOSSARY.md#emmc)'s [RPMB](../GLOSSARY.md#rpmb). Only the bootloader reads or raises it.
- It is raised at the boot after the application confirms an image, to that image's signed version.
- It is checked in two places: when [USB DFU](../GLOSSARY.md#dfu) admits an image, and when the trial of a staged bank starts. A trial that fails rolls back to the other bank.
- **The normal boot of an installed bank does not read it.** That is deliberate in `REQ-SW02-15`: the bank was admitted when it was installed.
- **The device build cannot read the floor today.** The RPMB key, the MAC and the entropy source are seams that fail until they are built (`OI-SW02-01`, `OI-SW02-03`, `REQ-RPMBK-01`). So the device installs nothing, but it still boots what it has.

**Which bank boots (`REQ-SW02-24`, PR #1500 at `2bbc3c06`).**
- With no trial pending, the bootloader boots the bank whose commit marker is valid with the higher generation. The marker is written in two identical copies in the bank's last two sectors, and carries the image's [SHA-256](../GLOSSARY.md#sha-256) and a generation number. A bank's marker is the higher generation of its valid copies.
- Only the bootloader writes a marker, from the application's confirmation, and only for a bank whose signed version is at or above the floor.
- The floor is raised only after the marker is written, and the confirmation is erased only after both. A confirmation that can still be committed is kept for the next boot.
- With no valid marker on either bank, it boots the bank whose signed header has the higher version (bank A on a tie), not the bank `SNVS_LPGPR0` names.
- If the chosen bank fails to verify or load, it boots the other bank (`np_main.c` step B-5).
- The marker is protected by a [CRC](../GLOSSARY.md#crc). That catches a torn write; it does not authenticate the marker.

**So a bank below the floor can still run.** After a confirmed update, the other bank holds the previous release, and the raise has put the floor above it. That older image is signed by NeurOne and verifies. The cases the brief first listed, against #1500 at `2bbc3c06`:

| # | How the older bank comes to boot | Accident or attack | At `2bbc3c06` |
|---|---|---|---|
| 1 | The newer bank's header or image fails to verify or load (B-5 fallback) | Accident (eMMC fault), or attack: code that can write the eMMC corrupts the newer bank | **Remains.** Option C boots it and reports it |
| 2 | The newer bank's marker is lost or corrupt, so the older bank's marker wins | Accident, or attack | **Narrowed.** One damaged copy no longer matters, and with no valid marker anywhere the higher version boots. Both copies of the newer bank's marker lost while the older bank's is valid still selects the older bank; option C sets it aside while the newer bank verifies |
| 3 | The newer bank's marker could not be written at the confirmation | Accident | **Closed.** The floor is not raised and the confirmation is kept, so the bank that boots is never below the floor |
| 4 | A marker or a confirmation for the older bank | Attack: code that can write the eMMC, such as an exploited application | **Closed for a confirmation** (the commit checks the floor). **Remains for a forged marker,** which the CRC cannot detect; option C sets it aside while the newer bank verifies, and option D closes it |

Case 1, and case 2 or 4 combined with a damaged newer bank, remain for as long as the normal boot does not read the floor. The marker cannot be authenticated without a key, and only the bootloader may hold one (`REQ-SW02-15` (d)).

**What an older image can and cannot do.**
- It can carry a flaw a later release fixed. That is the outcome anti-rollback exists to prevent (`CLAUDE.md` §23, hardening against malware injection).
- It cannot lower the floor. It cannot install anything below the floor.
- It cannot change what the [safety MCU](../GLOSSARY.md#safety-mcu) enforces. The safety MCU owns every stimulation enable line and runs its own firmware (`CLAUDE.md` §4.2), so the stimulation interlocks do not depend on which main-processor image runs.

## 3. Q1: options

| Option | What the normal boot does | What it costs |
|---|---|---|
| **A. As built** | Never reads the floor. It boots the selected bank, then the other one. | Anti-rollback protects installation only. Cases 1 to 4 run an image below the floor, and nothing records that they did. Availability is the highest of the four: the unit boots whenever any bank verifies, even when the RPMB cannot be read. |
| **B. Refuse** | Reads the floor at every boot. Every path (the selected bank, the B-5 fallback, the trial's rollback) skips a bank below it. If no bank at or above the floor boots, the unit enters USB DFU recovery, which admits only an image at or above the floor. | Closes cases 1 to 4. **Costs availability:** a unit whose newer bank is corrupt, by accident or by attack, stops booting even though a signed older image sits intact in the other bank. That unit then needs a current image over [USB](../GLOSSARY.md#usb): the app, or a service visit. Q2 decides what happens when the floor cannot be read. If that also refuses, **every unit stops booting while the RPMB key source is unbuilt (the device build today)**, and any RPMB or key fault in the field leaves the unit unable to boot. |
| **C. Prefer, then report** | Reads the floor at every boot. A bank below the floor is set aside whenever the other bank verifies and is at or above the floor. If no such bank boots, the best bank that verifies still boots, and the bootloader puts a "below the floor" status in the hand-over block, so the application can report it as a fault and refuse to start stimulation sessions until it is resolved, if Q2 says so. An unreadable floor behaves as A. | Closes cases 2 to 4 while the newer bank is intact, which covers every accidental case except a corrupt newer bank. Case 1 still boots the older image, but it is now reported rather than silent. An attacker who corrupts the newer bank still gets the older image running, but must destroy a bank to do it, and the unit says so. Availability is unchanged from A. It costs one RPMB read per boot, which PR #1495's hand-over already makes, and a status field the application must act on. |
| **D. Authenticate the selection** | The bootloader keeps the confirmed image's SHA-256 in the RPMB beside the floor, and the normal boot runs only that image, unless it fails. On failure, B or C applies. | Closes case 4 completely, and cases 2 and 3, because the record is keyed. Case 1 is decided by B or C as above. It is a second RPMB record (its own frame, write order and tests), so it is more work than C. Until the key source is built it cannot be read, and the unit falls back to the unauthenticated choice. |

**Recommendation: C now, with D as the follow-up once the RPMB key source is built.**
- C closes every accidental path except the one where B would brick the unit.
- C turns the remaining attack path into a reported event, and costs no availability.
- B's cost falls on a home user whose unit stops booting after one corrupt bank, while a signed older image sits beside it. Meanwhile the stimulation hazards are held by the safety MCU, which no main-processor image can change.
- B also cannot be built before the key source without stopping every unit.

**What would reopen this:** a released image found to carry a flaw that makes running it a hazard, not only a weakness. At that point B, at least for that version, is worth its availability cost.

## 4. Q2: if B or C

1. **When the floor cannot be read**, does the normal boot (a) behave as A, booting what verifies, which is recommended, or (b) refuse every bank? Option (b) stops every unit until the RPMB key source, MAC and entropy source are built, and stops any unit whose RPMB later fails.
2. **Under C, when only a bank below the floor boots**, does the application (a) report the fault and run normally, (b) report it and refuse stimulation sessions until a current image is installed (recommended), or (c) only log it?

## 5. What to send back

- Q1: A, B, C or D, and Q2's two answers if Q1 is B, C or D.
- A short reason (`CLAUDE.md` §18).
- What would reopen it.
- Your name, role and the date.

## 6. Answers

**Answered 2026-12-20 by the principal: every recommendation of this brief is accepted.**

- **Q1: option C now, D as the follow-up.**
  - **C:** the normal boot reads the floor and sets aside a bank below it whenever the other bank verifies and is at or above the floor. If no such bank boots, the best bank that verifies still boots, and the bootloader reports "below the floor" in the hand-over block.
  - **D** (the confirmed image's hash kept in the RPMB beside the floor) follows once the RPMB key source is built.
  - **Not built.** Building C is separate work, not part of this record.
- **Q2.1: (a).** When the floor cannot be read, the normal boot behaves as A and boots what verifies.
- **Q2.2: (b).** When only a bank below the floor boots, the application reports the fault and refuses stimulation sessions until a current image is installed.
- **Reason:** the recommendation of §3, accepted.
  - C closes every accidental path except a corrupt newer bank, where B would stop the unit from booting.
  - C makes the remaining attack path a reported event, at no cost in availability.
  - The stimulation hazards are held by the safety MCU, which no main-processor image can change.
  - B could not be built before the key source without stopping every unit.
- **What would reopen it:** a released image found to carry a flaw that makes running it a hazard, not only a weakness, which makes B worth its availability cost at least for that version; or the RPMB key source being built, which brings D forward.
- **Still needed:** a name and role for the record, beyond "the principal".
