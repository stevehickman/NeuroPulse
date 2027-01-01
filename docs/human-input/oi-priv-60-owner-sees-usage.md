# Question for the principal: OI-PRIV-60 (2), may a clinic that owns a helmet see which protocols its wearers have run?

**Status:** ANSWERED 2026-11-30 by [the principal](../GLOSSARY.md#the-principal): **Q1 A** (never on the owner page), accepting the recommendation; Q2 does not apply. Recorded in `NP-SW-001` `SWR-WO-01`, `docs/status/completed-decisions.md` and `OI-PRIV-60` (closed). Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

> **Answer, 2026-11-30 (the principal):** "Q1: A - accept recommendation." The rationale is the recommendation's (§5): what a clinic would want from a "used" marker is already reachable per patient, with that patient's consent, through the `adherence_monitoring` clinician use case (`CLAUDE.md` §6.1), and a second path on the owner page would be weaker and would undo `SWR-WO-02`'s reason for keeping the used flag anonymous. No condition to reopen it was given. Sections 1 to 7 below are the brief as it was answered and are not edited.

**GitHub issue:** [#1115](https://github.com/stevehickman/NeuroPulse/issues/1115)

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-PRIV-60` part (2) in `docs/status/pending-decisions.md`; `NP-PRIV-ANALYSIS-006` F-04). Drafted 2026-11-25 with the repair of part (1) (#1067); evidence with file and line, the cost of each option and the GitHub issue added 2026-11-29. The questions and the recommendation are unchanged.

**To:** the principal, with the Privacy Lead

**Response needed:** an option for Q1, and an answer to Q2 if Q1 is B or C; a short rationale (`CLAUDE.md` §18); anything that would reopen it; your name, role and the date.

## 1. The question

The Helmet owner page used to mark each protocol family "used". Which protocols a person has run says something about
that person, so it is [User Health Data Record](../GLOSSARY.md#uhdr) (UHDR) data (`CLAUDE.md` §5.1). The [warranty owner](../GLOSSARY.md#warranty-owner) is not assumed to be
the wearer and may be a clinic (`CLAUDE.md` §6.0).

Plain form: **should the owner of a helmet, a clinic for example, ever see on the owner page which protocols have been
run? If yes, on whose consent?**

The marker has been removed while this is open, so the owner page shows nothing about usage today. Nothing changes
until you answer.

## 2. What is known

All of this was read in the code on 2026-11-29.

### 2.1 What the page showed and shows now

| Where | What it shows |
|-------|---------------|
| `app/NeurOneUI/shared/src/commonMain/kotlin/life/neurone/shared/ui/WarrantyOwnerScreen.kt:86` before #1067 (`git show 9dc9b99^`) | Each family row carried `members.any { library.isUsed(it) }`, shown as "used". |
| `WarrantyOwnerScreen.kt:53` to `:58` (now) | The header says the page holds nothing about a person, and that it cannot tell the owner from anyone else holding the phone. |
| `WarrantyOwnerScreen.kt:137`, `:138` | The "offered" switch now writes only the owner's record for the connected helmet (`WarrantyOwnerStore.setOffered`, `common/core/src/commonMain/kotlin/life/neurone/core/analytics/WarrantyOwnerStore.kt:157`). This is part (1), repaired. |
| `docs/np_sw_001.md:427`, `SWR-WO-01` (Rev 221) | *"The owner's page shows nothing about which protocols anyone has run (`OI-PRIV-60`)."* |

### 2.2 What the "used" flag is, and is not

| Where | What it shows |
|-------|---------------|
| `docs/np_sw_001.md:428`, `SWR-WO-02` | The used flag is one bit per family. It *"carries no device, user, clinic, place, count or time"*, because tracking where or for whom *"tells something about a person (a count of one on a clinic's protocol, a timestamp that matches a visit)"*. Its purpose is to stop a used protocol being edited in place (`SWR-FM-03`). |
| `common/core/src/commonMain/kotlin/life/neurone/core/protocol/NPProtocolLibrary.kt:152`, `:468` | Kept under `np.used-families`; `isUsed` reads it for the whole library. |
| `common/npps/migration-keys.json:4` | `np.used-families` is in `carried.protocols`: the person's protocol state, carried by their migration. |

So the flag means "run from this phone's library, on some helmet, by someone". It names no helmet and no wearer, and on
purpose it cannot be narrowed to one wearer's consent or one helmet without changing `SWR-WO-02`. If `OI-PRIV-59` goes
per profile, the library is still one per install, so this stays true.

### 2.3 The path a clinic already has

| Where | What it shows |
|-------|---------------|
| `CLAUDE.md` §5.1, §6.1 | A clinician reaches a wearer's UHDR per element, per use case, time-limited, audited and revocable, through a use case the wearer grants. Clinicians choose use cases, never elements. |
| `docs/reference/commercial-model.md` §6.1 (line 341) | The Monitor tier's use cases are adherence monitoring and protocol compliance, reaching session timestamps, duration and protocol parameters. |
| `app/NeurOneShared/Resources/clinician-use-cases.json:5`; `docs/human-input/oi-consent-08-clinician-tiers.md` §2 | The library's `adherence_monitoring` use case reaches `SESSION_TIMESTAMPS`, `SESSION_DURATION` and `PROTOCOL_PARAMETERS`. |

So what a clinic would want from a "used" marker, which protocols a patient ran, is already reachable per patient,
with that patient's consent, through `adherence_monitoring`. It is also more precise than the marker, because it is one
person's and dated.

### 2.4 Assumed, not established

- That a clinic which owns a helmet and treats its wearer can act as a clinician under §6.1 when it needs clinical data.
  Not checked against any clinic's workflow.
- That no regulatory or service reason needs the owner to see usage. None was found in
  `docs/reference/service-network.md` or `docs/reference/durability-maintenance.md`. Wear on the helmet would be helmet
  data ([SHDR](../GLOSSARY.md#shdr)) read from the helmet, not the protocol library's flag.

## 3. Who is affected

| Case | A (never on the owner page) | B (with the wearer's consent) | C (a count across wearers) |
|------|-----------------------------|-------------------------------|----------------------------|
| Clinic, many patients | Sees a patient's protocols through a clinician grant from that patient. | Sees a family as run when a consenting patient ran it. | Sees how many runs per family across patients. |
| Clinic, one patient on a helmet | As above. | As above. | The count is that patient's history. |
| Household, owner is also the wearer | Sees their own history in their own history screen. | No gain. | No gain. |
| Household, owner is a parent, wearer another person | Through a grant, as a clinician would. | Sees the other person's protocols with their consent. | A count over two people names each. |

## 4. Questions

**Q1. Should the Helmet owner page ever show which protocol families have been run?**

- **A. Never on the owner page (recommended).** The owner page stays about the helmet. A clinic that needs to know what
  a wearer ran is acting as a clinician and asks that wearer for a grant through the existing consent path
  (`adherence_monitoring`).
  - *Gives:* nothing to build; the page holds nothing about a person, as its header says; the warranty owner and the
    clinician stay separate roles (`CLAUDE.md` §6.0, §6.1).
  - *Costs:* a clinic sees usage only through a grant, which is a clinician tier. The tiers' prices are not decided
    (`OI-CONSENT-08`), so whether a clinic pays to see what its own patients ran is open there, not here.
- **B. On the owner page, with the wearer's consent.**
  - *Costs:* the flag would have to be recorded per wearer and per helmet, which `SWR-WO-02` forbids for the reason it
    states. The owner page cannot tell who holds the phone (`WarrantyOwnerScreen.kt:56`). It would be a second consent
    path beside §6.1 for the same data, with none of §6.1's per-element, time-limited and audited terms unless they are
    rebuilt. Not recommended.
- **C. A count across wearers, with no wearer named.**
  - *Costs:* on a helmet with one wearer, or any count of one, the count names the person. It needs the same per-wearer
    record as B, plus a minimum group size, the device-side rule §5.3 applies to research (k at least 10), which a
    clinic helmet with at most 24 profiles (`UC-204`) would rarely meet. Not recommended.

**Q2. Only if B or C: whose consent, recorded where, and what does the page show for a wearer who did not consent?**

The brief offers no options for Q2, because each needs the per-wearer record that does not exist. Under B or C a design
item is raised first (§6).

## 5. Recommendation

**Q1 A.** The need is real but already met, per patient and with that patient's consent, by a use case that exists. B
and C would build a second, weaker consent path to the same data and would undo `SWR-WO-02`'s reason for keeping the
used flag anonymous.

## 6. What follows a ruling (not started)

- **A:** `OI-PRIV-60` closes. `SWR-WO-01` already says the owner page shows nothing about which protocols anyone has
  run; the ruling is cited there and logged in `docs/status/completed-decisions.md`. Nothing else changes.
- **B or C:** a new [open item](../GLOSSARY.md#open-item) for a per-wearer usage record (which depends on `OI-PRIV-59`: per-profile state); a change
  to `SWR-WO-02`; a consent record, under `CLAUDE.md` §6.1 and `OI-CONSENT-08`, and its requirement row (§18) before
  anything is shown; for C, the minimum group size and its derivation.

## 7. What I need back

- An option for Q1, and an answer to Q2 if it applies.
- A sentence of rationale, for the requirement row.
- Anything that would reopen it (for example, a service or regulatory need for usage that a grant cannot meet).
- Your name, role and the date.
