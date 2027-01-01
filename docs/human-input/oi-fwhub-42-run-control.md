# Question for the principal, with EE, ME and Firmware: OI-FWHUB-42, the control that starts an Autonomous session

**Status:** DRAFT, not sent. Drafted 2026-12-10, recommending Q1 B, Q2 as proposed, Q3 as drawn and Q4 A. Not a
[controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1405](https://github.com/stevehickman/NeuroPulse/issues/1405).

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-FWHUB-42` in `docs/status/pending-decisions.md`; owning entry
`NP-FW-HUB-001` §13). Drafted from the 2026-12-10 triage of [open items](../GLOSSARY.md#open-item).

**To:**
- [the principal](../GLOSSARY.md#the-principal), on Q1 (which control);
- EE, ME and Firmware, who confirm Q2 to Q4 and own the build;
- Clinical or human factors, on the actuation pattern in Q1 and the stop in Q4;
- the owners of `OI-PRIV-83`, for the overlap named in Q3.

**Response needed:** an option for Q1, a confirmation or change for each of Q2 to Q4, a short rationale (`CLAUDE.md`
§18), anything that would reopen it, and a name, role and date for each answer.

## 1. The question

You ruled on 2026-11-23 (`docs/human-input/oi-priv-31-protocol-freshness.md` §1a) that a run control on the helmet starts
the last loaded protocol with no device connected, as many times as the wearer likes. `CLAUDE.md` §4.6 calls this
[Autonomous mode](../GLOSSARY.md#autonomous). None of it is built: a session starts only when an upload is accepted, so nothing runs without a phone,
tablet or computer.

Plain form: **which physical control starts the stored protocol, and what must happen each time it does?**

## 2. What is known (read on `main`, 2026-12-10)

- **The hub has one control today, the [control hub](../GLOSSARY.md#control-hub)'s "single rear toggle"** (`docs/reference/hardware-detail.md` §4.1).
  No document gives it an electrical function, so no pin is named (`NP-FW-HUB-001` §2.6). Three roles are already
  assigned to it or proposed for it:
  - **a 10 s hold clears the pairing table:** built in firmware, with no pin bound (`REQ-FWHUB-103`; `np_pairing_reset.c`);
  - **a 3 s hold opens pairing:** ruled conditionally (`OI-SIMFW-71` design ruling Q3), not built;
  - **the [safety MCU](../GLOSSARY.md#safety-mcu)'s physical-action input** for enrolling a protocol-signing key: proposed for the toggle or a [USB-C](../GLOSSARY.md#usb-c)
    plug-in (`OI-FWHUB-49` (d)), and it must be wired to the [MCU](../GLOSSARY.md#mcu) itself, not reported by the hub.
- **The protocol is wiped at every session end** (`REQ-FWHUB-84`, `wipe_session_plaintext`). A kept copy changes that.
- **Where the copy lives was decided on 2026-12-01 (the user): in helmet flash.** It is not tied to any user, because
  the helmet cannot tell a guest's upload from a named user's, so it is not [UHDR](../GLOSSARY.md#uhdr). The proposal is the Config store, never
  uploaded, replaced at each accepted upload and erased by a factory reset.
- **The accepted link-independent stop is the USB-C cable pull** (`SWR-SS-08`; `OI-UI-KMP-09`, decided 2026-10-28).
- **Nothing has shipped**, and no hub runs this firmware on silicon.

## 3. Who is affected

| Case | Today | Once built |
|------|-------|-----------|
| A person at home with a power bank and no phone | Cannot run a session | Presses the control; the last protocol runs |
| A clinic that loads a protocol once for a series of visits | Re-uploads each time | Starts it at the helmet |
| A person lying back on a pillow, with the hub at the occiput | Nothing happens | Must still be nothing: an accidental press must not start stimulation (Q1) |
| Someone trying to pair who lets go of the toggle early | Nothing happens | If start shares the toggle, an early release could start a session (Q1) |

## 4. Questions

**Q1. Which control starts a session? (the principal; EE and ME confirm feasibility)**

- **A. The rear toggle, with a gesture of its own** (for example a short press). No new part. But one control would then
  start stimulation and also open pairing, clear the pairing table and perhaps enrol keys. Every long hold starts as a
  short press, so a person who releases early while trying to pair starts a session unless the gestures are redesigned.
  At the occiput, a supine wearer's pillow can press it.
- **B. A new control used only to start and stop (recommended).** One meaning, so no gesture conflict. Costs a part, a
  shell opening with its sealing, and an [EMF](../GLOSSARY.md#emf) check of the opening (`CLAUDE.md` §4.3). It goes on both tiers, since the
  chassis is shared (`CLAUDE.md` §1). ME places it where a supine head does not press it; a recessed control or a
  deliberate pattern (a double press, a held press) guards against accidental starts.
- **C. No physical control: the start comes over the cable from a power bank or adapter.** Not recommended. A power bank
  sends no command, so this is not Autonomous as you ruled it.

Whichever is chosen, the actuation pattern (one press, a double press, a hold) is EE's and ME's, with Clinical or human
factors, and the amber in-use [LED](../GLOSSARY.md#led) shows that a session has started (`CLAUDE.md` §4.7).

**Q2. Where the last protocol is kept. Confirm the proposal (Firmware).**

The location is decided (helmet flash, not UHDR). Proposed, for Firmware to confirm or change:
- the **signed** protocol bytes are kept, so each run is verified again (Q3), never a parsed or unsigned form;
- in the Config store, never uploaded, replaced at each accepted upload, erased by a factory reset;
- `REQ-FWHUB-84` changes so that the session's working copy is still wiped at session end and only the stored copy
  stays.

**Q3. What each run checks again. Confirm as drawn (Firmware, with Safety).**

- **Every admission check the upload ran, except the upload challenge** (`REQ-FWHUB-97`), since there is no upload: the
  signature at the hub and at the safety MCU, the tier (`REQ-UPG-01`), the hardware version, the layout and addresses,
  and the protocol's power and limits checks.
- **The state of the helmet now:** the photic zone refusal (`REQ-FWHUB-65`), the cervical lockout, contact and impedance
  checks, the intranasal sleeve, and any ambient gate in force.
- **The signature rule must allow a repeat.** If `OI-FWHUB-50` adds a rule that the safety MCU refuses a signed digest it
  has seen before, Autonomous re-runs need an exception or a different rule (newest accepted, older refused). The two
  items are decided together.
- **Whose UHDR record the run writes, and which per-person safety holds apply, are not asked here.** An Autonomous run is
  an app-less session, which `OI-PRIV-83` already covers: (1) was answered on 2026-12-03, revised answers (Q1 A, Q2 B,
  Q3 C, Q4 A, Q5 B) are recorded in open PR #1221, and (2) to (4) cover where a guest log lives until claimed. Firmware
  confirms that a run follows those rulings.
- **Treatment consent** (`CLAUDE.md` §6.4) was checked by the app at upload. Whether that check covers every later run,
  by whoever wears the helmet, belongs to the same `OI-PRIV-83` rulings on guest and app-less sessions.

**Q4. Power-up and stopping (EE and Firmware, with Clinical or human factors).**

- **A. Power-up waits for a press, and the control also stops a running session with its normal ramp-down
  (recommended).** Plugging in a power bank never starts stimulation. The cable pull stays the accepted stop
  (`SWR-SS-08`); the control is an extra way to stop, not a replacement.
- **B. Power-up waits for a press; only the cable pull stops.** One meaning per control, but a person who pressed by
  mistake must pull the cable.
- **C. Power-up starts the stored protocol.** Not recommended: any power source would then start stimulation.

## 5. Recommendation

**Q1 B, Q2 as proposed, Q3 as drawn, Q4 A.**
- **Q1 B** keeps a start of stimulation off the control that also clears pairings. A press that cannot be told from the
  start of a long hold is the failure A would build in.
- **Q2** keeps the protocol signed at rest, so the checks of Q3 run on every start.
- **Q3** repeats every check that can be repeated, and leaves the person-keyed questions where they are already being
  ruled.
- **Q4 A** means no source of power starts a session on its own.

## 6. What follows a ruling (not started)

1. **Requirement rows first** (`CLAUDE.md` §18, §21): the run control, the kept protocol and the re-checks, in
   `NP-FW-HUB-001` beside `REQ-FWHUB-84` and `REQ-FWHUB-97`. *What fails without them:* nothing runs without a phone, or
   a run skips a check its upload made.
2. **EE and ME:** the control, its pin, its placement and sealing; the toggle's pin for the roles it keeps.
3. **Firmware:** the stored protocol, the run path and its tests (`@verifies`); the simulator's model of the control.
4. **Records:** `CLAUDE.md` §4.6's "not built" note, through a `## CLAUDE.md` section, once built.

## 7. What I need back

- An option for Q1 (the principal), and for Q4.
- Q2 and Q3 confirmed, or the parts to change.
- A sentence of rationale for each, for the requirement rows.
- Anything that would reopen it, for example a reason the start must work with gloves on, or in the dark.
- Your name, role and the date.
