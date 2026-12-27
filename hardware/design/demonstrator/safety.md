# EEG demonstrator: electrical safety

**Status:** Working draft, 2026-12-27. **An analysis for a reviewer, not a clearance.** Not a controlled document.

**Scope:** Shock, burn and leakage risks of the [demonstrator](demonstrator.md). It covers this kit only and may not be used for the helmet.

## 1. The rule

**Nobody wears it until an independent safety reviewer has signed the checks in §5.** That includes the principal.

## 2. What the design does

| Protection | How | Strength |
|---|---|---|
| No path to the mains | Battery, radio, plastic case | Main protection |
| No charging while worn | **No charger and no charging socket in the box.** Cells are taken out to charge | Cannot be bypassed without rebuilding |
| No USB while worn | One sliding plate covers either the net socket or the USB port | Mechanical. §3 |
| Current limit at every electrode | Resistors in pairs: 100 kΩ at each site, 200 kΩ at the bias electrode, 10 kΩ at the reference | One of a pair may short. The other stays |
| Off until told | Resistors hold both converters off with no firmware | Hardware |
| Static | Clamps at the socket, before the resistors. Maker's rating 12 kV contact, 15 kV air | The part's rating. **The kit is not tested** |
| Supply held down | Clamps hold both converter supplies near 7 V if a regulator shorts | Limits the fault current in §4 |

## 3. The sliding plate

![Case lid](figures/case-shutter.svg)

- The kit's USB port is brought to the lid by a short extension inside the case, beside the net socket.
- **It is a drawing, not a part.** The reviewer must try to defeat it with a real plug and cable.
- The plate does not stop someone opening the case. The label says: "Never open or connect while worn."

## 4. Current through the wearer

**Method:** ngspice, `sim/faults.cir`. The body and the electrodes count as zero ohms, which is the worst case. Supply 5.25 V.

**Limits used:** patient auxiliary current, which flows between parts on the same person. For steady current: 10 µA in normal use, 50 µA with one fault (IEC 60601-1). **These are from general knowledge and were not read in the standard. The reviewer must confirm them.** The kit does not claim to meet that standard.

| Case | Current | Against |
|---|---|---|
| Normal: converter input current | 0.0003 µA each | 10 µA |
| Normal: contact check | 0.006 µA each, alternating at 31.2 Hz | 100 µA alternating (same caution) |
| Normal: bias drive | At most 12.5 µA alternating, at full swing | 100 µA alternating (same caution) |
| One site shorted to the supply | 17.5 µA | 50 µA |
| One converter fails, two sites opposed | 26.3 µA | 50 µA |
| **One converter fails in the worst pattern:** seven sites high, one low | **46.0 µA** in one electrode | 50 µA. **Little margin** |
| Clamp shorts a site to ground | 26.3 µA | 50 µA |
| Reference amplifier shorts to the supply | 25.0 µA | 50 µA |
| Firmware picks the largest test current on every site | About 26 µA, held by the bias resistors | 50 µA |
| Two faults: regulator shorted and converter failed, two sites opposed | 35.4 µA | 50 µA |
| For contrast: 2.2 kΩ in place of 100 kΩ | 1,193 µA | **Fails** |

**What this changed.** The first values, 72 kΩ, gave 63.8 µA in the worst pattern. They were raised to 100 kΩ. Noise rose from 0.41 to 0.47 µV RMS.

**Not covered above:**

- **The bias output stuck at one end** drives almost nothing alone, because the other inputs give it no way back. With a second fault it is the 17.5 to 26.3 µA rows above. Firmware must still watch the bias monitor and power the converters down.
- **Two faults together in the worst pattern** (shorted regulator and failed converter) would give about 62 µA.
- Salt water inside the case, or across the plug.
- Skin reaction to electrodes, silicone or salt water.

## 5. What the reviewer must check before first wear

| No. | Check |
|---|---|
| 1 | The limits in §4, read in the current standard, and whether they are the right ones |
| 2 | The built board against the schematic: each of the 26 resistors in the skin paths, and the guard's, measured |
| 3 | Current from every electrode to every other, through 1 kΩ, in normal use and in each fault of §4, on the real box |
| 4 | Insulation from the electrodes to anything outside the case, dry and wiped with salt water |
| 5 | That no charger, cable or test lead can reach the circuit while the net is in. Try to defeat the plate |
| 6 | The net's plug: no bare contact that could touch a live or earthed part when it is out |
| 7 | Battery: reversed cells, a shorted holder, heat after ten minutes |
| 8 | The two supply clamps' real voltage at the battery's highest voltage |
| 9 | The lead bundle pulls free at the plug and cannot tighten round the neck |
| 10 | The written rules below, and the wearer's consent |

## 6. Rules in use

- Net on last, off first.
- **No oscilloscope, meter, programmer or other instrument on the box while worn.** An oscilloscope is joined to the mains earth.
- Laptop on its own battery. It is linked by radio only, so this is a second layer.
- Not in a bath, a wet room or a thunderstorm. Not near a stimulator of any kind.
- Not on broken skin, with an implant, or on anyone but the agreed wearer.
- Stop on heat, tingling, smell or pain.
