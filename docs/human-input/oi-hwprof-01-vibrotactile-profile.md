# Question for Software, Firmware and Systems: OI-HWPROF-01 (3), do the vibrotactile figures belong in the helmet profile or in an accessory profile?

**Status:** DRAFT, not sent. Drafted 2026-12-10, recommending option A. Not a [controlled document](../GLOSSARY.md#controlled-document); see
`docs/human-input/README.md`.

**GitHub issue:** [#1409](https://github.com/stevehickman/NeuroPulse/issues/1409).

**From:** [NeurOne](../GLOSSARY.md#neurone) Software Engineering (`OI-HWPROF-01` "Not done" (3) in `docs/status/pending-decisions.md`). Drafted from
the 2026-12-10 triage of [open items](../GLOSSARY.md#open-item).

**To:** Software, Firmware and Systems, the item's decision owners. Product is copied, since the pad is a provisional
accessory whose release gate is decided (`NP-ACC-PRIORITY-001` `OI-ACC-10`).

**Response needed:** an option, a short rationale (`CLAUDE.md` §18), anything that would reopen it, and a name, role and
date.

## 1. The question

[The principal](../GLOSSARY.md#the-principal) directed that "all hardware design constants should be grouped together by hardware version", referenced by
a protocol, not specified in it. The reference is the hardware version the protocol is compiled for. The first step is
done (`NP-NPPS-REF-001` Rev 61): one `hardware/profiles/hw-v<N>.json` per version, generated into the core, the apps and
the firmware.

Four constants were not moved, because the right home is undecided:
- `VIBROTACTILE_FREQUENCY_HZ` (40);
- `VIBROTACTILE_FREQ_TOLERANCE_HZ` (0.5);
- `VIBROTACTILE_MAX_G` (1.2);
- `VIBROTACTILE_MIN_G` (0.6).

They stay in `common/npps/constants.json` and are read by the validator (`common/npps-core/src/validate.rs`).

Plain form: **are a plug-in accessory's figures part of the helmet's version, or of the accessory's own?**

## 2. What is known (read on `main`, 2026-12-10)

- **The pad is a provisional accessory** (`docs/reference/accessories-roadmap.md`). It clips to the helmet's temporal
  wing (the temple, `OI-ACC-13`, `OI-TSHELL2-09`) and connects to the [hub accessory port](../GLOSSARY.md#accessory-port). The actuator is not selected: a
  voice-coil shortlist goes to the bench (`OI-ACC-11`). Whether its amplifier sits in the hub, leaving the pad a passive
  coil on two or three conductors, or in the pad is open.
- **None of the four figures has a derivation.** The tolerance is `UC-068` and the acceleration range `UC-258`. Moving
  them changes no value, and their register rows move with them.
- **Precedent: accessory figures already live in the helmet profile.** Step (1) of this item moved the auricular clip's
  and the cervical collar's electrode areas into `hw-v<N>.json`, read by the hub from `np_hw_profiles.h`
  (`REQ-FWHUB-104`).
- **Modules carry over between tiers** (`REQ-UPG-03`), so one pad may be used on helmets of different versions.
- **A pad cannot identify itself today.** A passive coil on three pins carries no identity, and no accessory-port
  connector is selected (`OI-NASAL-07`).

## 3. Options

- **A. In the helmet profile, as the clip and collar are (recommended).** The four figures move into each
  `hw-v<N>.json` unchanged, keeping their register rows. One profile per helmet version, as the principal worded it, and
  the generator's shape check covers them.
  - *Cost:* a pad revision with a different actuator needs every helmet profile it is used with to change, though the
    helmet's hardware has not.
- **B. In an accessory profile keyed to the pad's own revision.** For example `hardware/accessories/vibrotactile-v<N>.json`,
  with a generator and shape check of its own.
  - *Cost:* the compiler and validator must know which pad revision a protocol is for. The helmet can learn that only if
    the pad identifies itself (an ID resistor or a memory part), which is a hardware change to a provisional part.
  - *Consistency:* the clip and collar areas would then move out of the helmet profile too.
- **C. Leave them in `constants.json` until `OI-ACC-11` selects an actuator.** No work now. But it keeps one set of
  hardware figures outside the arrangement the principal directed, with nothing to say when it ends.

## 4. Recommendation

**A.** It follows the principal's wording and the precedent step (1) set, and the generator already handles it. Revisit
B when an accessory gains an identity the hub can read. At that point the clip and collar should be reconsidered with
the pad, not alone.

## 5. What follows a ruling (not started)

1. The four constants move into `hardware/profiles/hw-v1.json` (option A), with `scripts/sync-constants.ts` regenerated
   and the validator reading them through the profile. Their `UC` rows are updated in the same change (`CLAUDE.md` §19).
2. `OI-HWPROF-01` (3) is marked done, leaving (1) and (4).

## 6. What I need back

- An option.
- A sentence of rationale.
- Anything that would reopen it, for example a second pad revision before a second helmet version.
- Your name, role and the date.
