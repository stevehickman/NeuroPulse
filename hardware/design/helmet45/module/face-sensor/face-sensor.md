# A temperature sensor behind the module's window

**Status:** Plan and calculation, 2026-12-31, for "Plan the skin sensor" (the principal, D21). Working draft. **Nothing is built or measured, and Safety has not reviewed it.** Figures: `face-sensor.ts`, [face-sensor.json](face-sensor.json). (J) marks a judgement.

![The sensor behind the window](face-sensor.svg)

## 1. Why every module needs it

- **It is already required.** `SR-FAN-01` and `SR-FAN-02` in [NP-REQ-FANHEALTH-001](../../../../../docs/np_req_fanhealth_001.md) ask for a direct reading of the face that skin touches, acted on by the safety side ("Path B1", 2026-07-22). **The 45 mm module left it out.**
- **The present 62 °C cut-off does not protect skin.** It watches the light board. With that board at 62 °C the face would be at about 59 °C. The project's own study found 60 °C.
- **It catches what the software sums cannot:** a room read too low, an airflow sensor that is wrong, or a towel over the helmet.

It reads the module's face, not the skin itself. The 42 °C limit is written for that face.

## 2. The design

| Item | Plan |
|---|---|
| Place | The one free LED place, 6.7 mm from the module's middle. No LED moves |
| Sensor | 100 kΩ, ±0.5 %, glued to the inner side of the 0.5 mm window, white against the light. Murata's NCP series is the part to look at: ±0.1 °C at 25 °C ([announcement](https://www.murata.com/en-us/news/thermistor/ntc/2025/0319)). Its data sheet has not been read |
| Lead | A folded flexible strip, 12 mm of thin track, so the board does not warm the sensor |
| Contact | **Number 20, which the home helmet does not use. No new contact** |
| Link between the module's boards | 19 ways, was 18, on the same tongue |
| Controller board | Eight more channels. Parts fill 42 % of the free area, was 33; the limit used is 55 |
| Safety processor | **No new wire or pin.** A hot face pulls down the board's existing over-temperature line, which takes the light off |

**Safe when something breaks:**

- **The glue lets go:** the sensor hangs in warmer air and reads 0.6 to 1.6 °C hot.
- **The contact is open or shorted to ground:** reads as hot. The pull-up sits in the module and the controller board only pulls down, by 10 MΩ.
- **The sensor is open:** the second comparator sees "no sensor" and stops the light.
- **A module with an electrode on contact 20** is put in by mistake: the reading is "hot" and it is refused. The board feeds no current into that contact.
- **The self-test before each session** covers the new channel in the same way as the old one.
- **Still not caught:** a sensor that has drifted but looks normal. The light board runs within about 1 °C of the face, so the old sensor can check the new one. Main-processor software would compare them.

## 3. Where it must cut off

| Error, worst case | °C |
|---|---|
| Sensor, resistance and curve | 0.21 |
| Resistors, leakage | 0.12 |
| Comparator already chosen, 8 mV | 0.26 |
| The hottest point is somewhere else on the face (J); calculated 0.2 | 0.50 |
| **Sum** | **1.09** |

**So the cut-off sits at 40.9 °C.** With every error at its worst, light still stops at 42.0 °C. With errors the other way it stops at a reading of 40.3.

**The price: a module that is really at 41 °C is stopped.** With typical LEDs:

| Protocol | 24.4 °C (76 °F), still air | 30 °C (86 °F), still air | 30 °C, breeze of 1.5 m/s |
|---|---|---|---|
| Parkinson's | 37.3, runs | 40.9, may be stopped | 38.6, runs |
| Naeser | 38.0, runs | 41.1, may be stopped | 37.9, runs |
| Maiello | 38.4, runs | 41.8, **stopped** | 38.6, runs |
| Cassano | 40.1, may be stopped | 43.5, refused | 39.9, runs |
| Woźniak-Mitał | 40.4, may be stopped | 43.6, refused | 39.7, runs |

- **At 76 °F three run for certain and two may be cut short** in some helmets.
- **At 86 °F none is sure to finish in still air.** Before, three counted as fitting. The fan now matters more.
- **No protocol starts above a calculated 39.5 °C** (the principal, 2026-12-31), until real modules are tested. That leaves 0.8 °C to the lowest reading at which the cut-off could act, so nobody is stopped halfway. In the table above it also refuses Cassano (39.9) and Woźniak-Mitał (39.7) in the last column.

**How many of the five to six protocols may start under that limit,** typical LEDs:

| Air at the helmet | 72 °F (22.2 °C) | 76 °F (24.4 °C) | 81 °F (27 °C) | 86 °F (30 °C) |
|---|---|---|---|---|
| Still | 5 | **3** | 2 | **0** |
| 0.3 m/s, near a central-air vent | 5 | 5 | 3 | 0 |
| 0.8 m/s, ceiling fan or a fan across the room | 5 | 5 | 5 | 2 |
| 1.5 m/s, room fan 1 to 2 m away | 5 | 5 | 5 | 3 |
| 2.5 m/s, room fan close, on high | 6 | 5 | 5 | 5 |

From `startLimit` in [shield-value.json](../../../checks/shield-value/shield-value.json).

- **Bench results can win some of this back.** The largest error, 0.5 °C, is my judgement.

**Speed is no problem.** The sensor follows in about 2 seconds. If the fan stops in a 30 °C room, the light goes off after about 1 minute, 3 at worst, by which time the face is at 42.0 °C.

## 4. What it changes elsewhere

- **The module:** the drawn parts list and circuit now show it. Outline, contacts, catch and tool stay the same.
- **Contact 20's pad must stay in light modules.** [easy-swap.md](../../easy-swap/easy-swap.md) suggested leaving out pads 17, 18 and 20 to press more easily. Only 17 and 18 may go.
- **Blanks** need two resistors for this contact, or the board reads "hot".
- **The Pro model** gives contact 20 to a recording electrode. Its board must keep the amplifier off that contact when a light module is fitted.
- **Controlled documents** change after Safety's review: contact 20 in `NP-HW-HEXTILE-001` §7.2 and `NP-DRV-SHELL-002` §5.1.4. `OI-FAN-02`, whether it can be built, is what this plan answers on paper.

## 5. For Safety

1. `SR-FAN-03` asks for less light when the face is hot. **This plan turns the light off instead,** since a protocol is never dimmed to fit. Is that accepted?
2. The safety processor sees "hot or not", not the temperature. Is that enough?
3. Is 40.9 °C right, and what re-arms it?

## 6. Test (A19 in the bench matrix)

Module on a warm plate at 37 to 43 °C with a thin thermocouple across the face, light off, then on at each colour. **Pass:** the reading is never more than 0.5 °C below the hottest point; it never reads low with the glue cut, the lead open or shorted; the light is off before the face passes 42 °C.

## 7. Assumed values

Glue 0.1 mm · sensor patch 1.5 mm square · tracks 0.075 × 0.012 mm · the sensor takes 30 % of the light on it · the window takes 10 % of the light · contact leakage 0.05 °C · the hottest point elsewhere 0.5 °C.
