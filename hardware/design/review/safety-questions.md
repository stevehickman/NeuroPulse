# Question sheet for the Safety reviewer

**Status:** DRAFT 2026-12-31, not sent.

**From:** the hardware design work, for the principal.

**To:** a human Safety reviewer, not yet named.

**This sheet asks. It decides nothing.** Every figure is calculated; no hardware exists and nobody has worn anything. No safety limit is changed by any answer proposed here.

## Before you start

**The product.** A helmet for home use, worn seated, for timed sessions. Modules in it shine red and near-infrared light on the scalp. It also reads brain signals, and can drive pads on the scalp, an ear clip, goggles, ear cups and a nasal probe with small currents, light or sound. A box off the head holds the power input.

**What already protects the user, and does not change:**

- **A separate safety processor** holds every "allow" line for stimulation. The main processor and the app cannot override it.
- **The scalp limit is 42 °C.** A protocol outside a limit is refused, never dimmed to fit.
- **Each module's first temperature sensor** sits on its light board. Power is cut back at 62 °C there. That alone does not keep the face under 42 °C; see A1.
- **If the main processor goes silent,** stimulation stops: the limit is 1.5 s to notice and 50 ms to stop.

**How to answer.** Tick one box, or write your own. Please add a line on why, and what would make you change your mind. "Not enough information" is a good answer; say what is missing.

**The order is by urgency.** Part A shapes the heat rules. Part B must be settled before the shell and modules are made, Part C before the circuit boards are laid out.

## Part A. Heat at the skin

**The main worry was that nothing measured the face that skin touches.** The project's own rules ask for that (`SR-FAN-01`, `SR-FAN-02`), and the module had left it out. A sensor is now planned. Please check it first, because A2 to A5 lean on it.

### A1. Is the planned face sensor good enough? (D21)

- **Plan:** a sensor in every module, glued behind the window. A hot face turns the light off through the safety processor's existing over-temperature line, with no software from the main processor. Details: [face-sensor.md](../helmet45/module/face-sensor/face-sensor.md).
- **Cut-off at 40.9 °C.** With every error at its worst, the face stops at 42.0 °C. Errors add up to 1.09 °C, of which 0.5 is a judgement.
- **It stops the light and does not dim it.** `SR-FAN-03` asks for less light instead.
- **The safety processor learns "hot or not",** not the temperature.
- **Still not caught:** a sensor that has drifted but looks normal. The older sensor on the light board, within about 1 °C, can check it.
- [ ] **Accept, once measured on a real module** (recommended)
- [ ] Accept with changes: ______
- [ ] The safety processor must read the temperature itself

### A2. How much margin below 42 °C must a protocol show before it may run?

- **Calculated hottest face at 24.4 °C (76 °F), typical LEDs:** 37.3 to 40.4 °C for the five protocols that fit.
- **With the worst LEDs the maker may ship:** two protocols stay under 42 °C in still air, both only just. None stays under 39.5 °C.
- **Decided by the principal, for your review:** nothing starts above a calculated 39.5 °C, which is 2.5 °C of margin, until real modules are tested. The figure has no outside source, but the cut-off of A1 now gives it a reason: a face calculated at 39.5 °C stays clear of the cut-off at every error.
- [ ] **2.5 °C on calculated figures; less only once measured on real hardware** (recommended, and in the plan now). At 76 °F three protocols may start in still air, five in a light breeze
- [ ] 42.0 °C as calculated is enough
- [ ] Another margin: ____ °C, from: ______

### A3. Is the room-temperature rule good enough?

- **Decided by the principal, for your review:** a sensor at the off-head box's air inlet, plus a value the user confirms at start. The warmer counts. No reading means 30 °C is assumed. Above 30 °C (86 °F) no scalp or nasal light runs.
- **Weak point:** the box may sit in a cooler place than the head, for example on the floor. The face sensor would then stop the light.
- [ ] **Yes, with the face sensor of A1** (recommended)
- [ ] Yes, as it stands
- [ ] No. Also needed: ______

### A4. May an airflow sensor allow a protocol that is too hot in still air? (D45)

- **The idea:** a room fan cools the helmet. Two heated sensors, front and rear, must both read moving air. Any fault or disagreement counts as still air. The user's word never counts.
- **What it allows:** under the 39.5 °C limit of A2, three protocols in a 30 °C room with a breeze of 1.5 m/s, five at 2.5 m/s, and none in still air. At 24.4 °C, five instead of three.
- **If the air stops:** the two hottest would pass 42 °C about 3 minutes later in a 30 °C room, and settle near 43.5 °C. **The face sensor of A1 would stop the light after about 1 minute,** 3 at worst.
- [ ] **Yes, with two sensors that agree, and the light off within 30 s of the air stopping** (recommended). By the same sums the face rises about 0.5 °C in 30 s. The 30 s is my judgement
- [ ] Yes, but the safety processor must read the sensors itself
- [ ] No. A protocol must fit still air

Lowest air speed that may count: ____ m/s. Longest time to light off: ____ s.

### A5. Who enforces A2 to A4?

- **Now:** the app and the main processor, which are the less strict class of software (IEC 62304 Class B). With A1, the safety processor (Class C) also acts on the face, whatever the software says.
- [ ] **The main processor checks, and the face sensor of A1 is the backstop on the safety side** (recommended)
- [ ] The safety processor must do all of it
- [ ] The main processor alone is enough

### A6. Light-board cut-off: 62 or 65 °C, and what re-arms each cut-off? (D18)

- **The documents disagree.** Both figures are used for the cut-off, and 62 °C is also the cut-back point. No recommendation.
- Light board: cut-off ____ °C, re-arm at ____ °C. Face (A1): re-arm at ____ °C, or [ ] only after a check.

### A7. May the 70 °C backup in each module be a switch that resets itself? (D32)

- **Why:** the documents call for a backup near 70 °C, and the module drawn today has none. A resettable fuse cannot do the job. A small temperature switch can, but it turns back on when it cools.
- [ ] **Yes, if every trip is reported and that module is refused until checked** (recommended)
- [ ] No, it must stay off for good

### A8. Is the light's peak judged at the brightest spot, or averaged over the module? (D34)

- **The peak limit is 400 mW/cm².** If the rim touches skin, a red spot can be 1.41 times the average.
- [ ] **At the spot, 3.5 mm across** (recommended, the stricter reading). It may need a diffuser or less red light
- [ ] Average over the module

## Part B. Shell, water and handling

### B1. May the shell have air openings above the electronics?

- **Four openings, 40 mm across,** two at the front and two at the upper rear, each with a bent slot. The rear pair faces upward by 48°, so a drip can run in. Gain: a little more cooling with a fan, none in still air.
- **The first shell has no holes.** They are cut only if a bench test shows a real gain.
- [ ] **Only if a splash test keeps water off the boards** (recommended). Test to: ______
- [ ] Front pair only
- [ ] No openings

### B2. Is a catch that the owner can open acceptable on a part that delivers light? (D40)

- **Changed since this was first asked:** modules now come out with a supplied tool, a push of 33 N. The backup is a 0.9 mm hex key.
- **If a module comes loose,** its seat contact opens and power is cut.
- [ ] **Yes, if a test piece shows no release in 1,000 rubs at 45 N** (recommended)
- [ ] No. Also needed: ______

### B3. What drop must the helmet and a module survive? (D41)

- **None is specified.** The design assumed a shock of 200 g. No recommendation.
- Helmet: ____ m onto ____. Module: ____ m onto ____.

### B4. With one shell, is the latch interlock still needed? (D39, `OI-TSHELL2-02`)

- **The old helmet had two halves with four latches,** and stimulation needed all four closed. There are no halves now. The rule stays in force until you decide.
- [ ] It falls away
- [ ] A "frame fitted" signal replaces it
- [ ] Other: ______

### B5. At what pull must the head cable break away, and where? (H3)

- **The hazards:** a pull on the neck, and a cable round the neck. **No row for either was found in the risk files.** The proposal puts the plug at a clothing clip, 0.3 m below the helmet. No source was found for a safe pull.
- Break away at ____ N. Place: [ ] clothing clip [ ] nape. [ ] Add both hazards to the risk file (recommended)

### B6. May a module's corner touch the pins in an empty socket?

- **Past a tilt of about 24°,** plastic can press a pin. Gold cannot. A pen or a finger can reach them too, so power stays off until a module is seated and identified.
- [ ] **Accept** (recommended) [ ] Ask for bars between the pins

## Part C. Electrical stops

Full circuits: [safety-circuits.md](../interfaces/safety-circuits.md), with its independent check [H-safety-circuits.md](H-safety-circuits.md), and [split-architecture.md](../interfaces/split-architecture.md).

### C1. Is the split acceptable: power on a box, all safety parts on the head?

- **On the head:** the safety processor, the power cut-off and every enable line. **Off it:** the power input, the energy store, the fan and the radios. The store is then beyond the safety processor's own temperature sensor.
- [ ] Yes [ ] Yes, with changes: ______ [ ] No

### C2. How fast must each of these stop?

No document gives a time.

| Event | Longest time to off |
|---|---|
| Unplugged, or cable pulled out | ____ |
| Goggles lifted off | ____ |
| An output stuck on | ____ |
| The link from the box goes silent | ____ |

### C3. Should the other nine enable lines be read back, as the cranial line is? (D16)

- **A fault now unseen:** any gate or switch of the five other home outputs sticking on. This reopens a decision of 2026-09-25, so the principal decides after you.
- [ ] **Yes, version 2: read back, and a second cut** (recommended) [ ] No, version 1

### C4. Must contact and current be checked during a session, not only before it? (`OI-FMEA-05`)

- **Now:** a pad or ear clip that lifts in use is not noticed.
- [ ] **Yes, before the home model is sold** (recommended) [ ] No, because: ______

### C5. Which contact limit holds, 10 kΩ or 5 kΩ, and what is too low for the pads? (D19, with Clinical)

- **Firmware uses 10; two requirements say 5.** A few ohms between the pads, from gel bridging them, passes as good contact (`OI-FMEA-14`).
- [ ] **The stricter, 5 kΩ, until ruled** (recommended) [ ] 10 kΩ. Least for the pads: ____ Ω

### C6. On power loss, may direct current to the scalp (tDCS) stop at once, without its 30 s ramp? (D20, `OI-FMEA-15`, with Clinical)

- **A break-away cable makes this more likely.** A sudden stop can sting; a sagging supply is not controlled.
- [ ] **Yes, a clean cut** (recommended) [ ] No, store enough energy on the head for a ramp

### C7. Is this an acceptable stand-in for a seat contact that makes last? (D13, D33)

- **All 20 contacts of a module touch at one height.** The proposal: a set-back pad, a short wait, reading the module's ID, and a power cut within 0.1 ms. At worst case one power contact can open 0.10 ms before the seat contact.
- [ ] **Yes, once measured on a test piece** (recommended) [ ] No, use a longer pin

### C8. Smaller points

| # | Question | Recommended | Your answer |
|---|---|---|---|
| a | Feed the modules' over-temperature lines straight into the power cut-off, so heat is stopped with no processor? | Yes | ____ |
| b | Lock every power-loss stop until a person restarts? | Yes | ____ |
| c | Retire five temperature inputs that have no wire? (D17) | Yes, once A6 and A7 are settled | ____ |
| d | Is too high a voltage on the shared 3.3 V supply a fault to protect against? | Yes | ____ |
| e | A short in one goggle resistor stays hidden for life. Acceptable? | No; use two in series | ____ |
| f | Is the check that the eyes are open good enough in Class B software? | No recommendation | ____ |

## What is not on this sheet

- **The EEG demonstrator kit** has its own reviewer and list: [demonstrator/safety.md](../demonstrator/safety.md) §7. **Nobody wears it before that is signed.**
- **Questions already waiting in the project's controlled documents:** the [Safety checklist](../../../docs/human-input/checklists/safety.md), 25 open at its last refresh, 2026-12-11.
- **Nasal probe limits:** Regulatory and Clinical (`OI-NASAL-02`).

## Please send back

Your answers, a short reason for each, and anything we failed to ask.

| Name | Role and qualification | Date | Signature |
|---|---|---|---|
| | | | |

An answer counts only once it is recorded in the document that owns the subject and in the decisions log.

## Where the figures come from

- **Part A:** [module.md](../helmet45/module/module.md), [shield-value.md](../checks/shield-value/shield-value.md) §4b, [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8, [tile.md](../tile/tile.md).
- **Part B:** [vents45.md](../helmet45/vents/vents45.md), [module.md](../helmet45/module/module.md), [structure.md](../structure/structure.md) §11, [split-architecture.md](../interfaces/split-architecture.md) §4.4.
- **D numbers:** [decisions-needed.md](../interfaces/decisions-needed.md) §3. D30 (six neighbouring tiles) was worked out for the older 40 mm module; A2 replaces it here.
