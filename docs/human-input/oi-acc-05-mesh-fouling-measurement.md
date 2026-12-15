# Question for Hardware (EE and acoustics): OI-ACC-05, can anything in the audio cup measure mesh fouling?

**Status:** DRAFT, not sent. Drafted 2026-12-10. It asks for bench facts and makes no recommendation between the two
routes until they exist. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1411](https://github.com/stevehickman/NeuroPulse/issues/1411).

**From:** [NeurOne](../GLOSSARY.md#neurone) Firmware Engineering (`OI-ACC-05` in `docs/status/pending-decisions.md`; decision owner Product +
Firmware). Drafted from the 2026-12-10 triage of [open items](../GLOSSARY.md#open-item).

**To:**
- Hardware: EE and the audio cup's acoustic owner (`NP-HW-AUDIO-001`), on Q1 to Q3;
- the Privacy Lead, on Q4;
- Product and Firmware, who decide the item once the measurement facts are known.

**Response needed:** an answer to each question, with the measurement or reasoning behind it (`CLAUDE.md` §18), anything
that would reopen it, and a name, role and date.

## 1. The question

The audio cup's mesh frame is a consumable. `CLAUDE.md` §2.3 allows a replacement prompt only when a measurement triggers
it, never a calendar, and a threshold back-derived from a calendar interval counts as a calendar. Today the mesh frame
has no prompt at all. Its row in `docs/reference/commercial-model.md` §2.3 was restated honestly as "No prompt",
because the measurement it named does not exist.

Plain form: **is there a quantity the cup can measure that changes when the mesh fouls, and by how much?**

## 2. What is known (read on `main`, 2026-12-10)

- **`REQ-AUDIO-07` says driver impedance detects fouling.** Nothing satisfies it (`NP-HW-AUDIO-001` §6.2):
  `np_mod_audio_hal_mesh_impedance()` is a [HAL](../GLOSSARY.md#hal) stub (`OI-AUDIO-08`), its only call site discards the value
  (`(void)mesh_ohm;`), and no `ConsumableKind` case exists for the mesh frame.
- **The route is weak for this driver.** A [planar magnetic driver](../GLOSSARY.md#planar-magnetic-driver)'s electrical impedance barely responds to acoustic load
  (`OI-ACC-05`; `NP-HW-AUDIO-001` §6.4).
- **A second route exists on paper.** The in-cup microphone (`OI-AUDIOHW-08` option B, decided 2026-09-24) may see fouling
  as a mainly high-frequency loss in the driver-to-microphone path; a leaking seal shows as a low-frequency loss. This holds
  only if the microphone sits on the ear side of the mesh, which is a condition on `OI-AUDIOHW-09` (microphone
  selection), not a requirement. The candidate is not adopted.
- **An exposure count is not a substitute.** `REQ-AUDIO-13`: a session count cannot see what fouls a mesh (sweat and sebum
  ingress, handling damage), so substituting one must be argued as a different claim.
- **The mesh also carries a "40 [dB](../GLOSSARY.md#db) RF" figure.** Whether that is a shielding claim at all is `OI-AUDIOHW-03`.

## 3. Questions

**Q1. Driver impedance.** On the candidate planar driver, does electrical impedance (magnitude or phase, over any band)
separate a clean mesh from a fouled one and from a damaged one, by more than its own spread with temperature and ageing
(`NP-HW-AUDIO-001` m3)? A bench answer is wanted: a clean, a sebum- and sweat-loaded and a torn mesh on one driver, across
temperature. If it does not, `REQ-AUDIO-07` is false as written and is corrected on that measurement.

**Q2. The in-cup microphone.**
- (a) Can the microphone be placed on the ear side of the mesh within the cup's other constraints?
- (b) If so, does the driver-to-microphone response separate a fouled mesh (a high-frequency loss) from a leaking seal
  (a low-frequency loss) and from a normal fit change between wearings?
- (c) Can the test run without the wearer present? It would cost the person nothing if it ran with the cup off the head,
  for example on the stand or in the case.

**Q3. If neither route works,** say so. The mesh frame then stays "No prompt", as its row says now. That is an honest
state, not a defect, and the item can close on it as a recorded limit if Product and Firmware agree.

**Q4. (Privacy Lead) What a microphone-based reading is.** With the cup on the head, the driver-to-microphone response
includes the wearer's ear canal, which is individual, and ear-canal acoustics are used elsewhere to recognise people.
Under `CLAUDE.md` §5.1 ("when in doubt → [UHDR](../GLOSSARY.md#uhdr)"), is the raw response UHDR, with only a derived pass/fail eligible for [SHDR](../GLOSSARY.md#shdr)
once it is shown to carry no biology? Does a reading taken off the head (Q2 (c)) avoid the question?

## 4. Who is affected

| Case | Today | After a working route |
|------|-------|----------------------|
| A user whose mesh is clogged with sebum | No prompt; the sound dulls without explanation | A prompt carrying the reading that triggered it (`CLAUDE.md` §5.2) |
| A user whose mesh is fine | No prompt | No prompt, as now |

## 5. Recommendation

None between the routes until Q1 and Q2 have bench answers. If neither separates fouling, prefer Q3 (no prompt) to any
prompt with nothing measured behind it.

## 6. What follows (not started)

1. **The measurement chosen** is specified in `NP-HW-AUDIO-001`, replacing or correcting `REQ-AUDIO-07` (`CLAUDE.md`
   §18).
2. **Firmware and the apps:** `OI-AUDIO-08` implemented; a fifth consumable kind; the `CONSUMABLE_STATUS` characteristic
   widened (4 × uint16 today) across firmware and both platforms.
3. **A Trigger-column row** before any prompt ships (`scripts/check-consumable-triggers.ts`).

## 7. What I need back

- The bench answers to Q1 and Q2, or a plan and date to get them.
- Q3 if neither works.
- The Privacy Lead's answer to Q4.
- Anything that would reopen it.
- Your name, role and the date.
