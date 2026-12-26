# Safety circuits, T1 (Home)

**Status:** Proposal for Safety's review, 2026-12-26. Not a controlled document. Nothing here is built, simulated or measured.

**Basis:** Decisions G2-1 to G2-3 and G2-11 in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8, and findings S-1 to S-14 in [electrical.md](electrical.md) §24.

**Layout assumed:** two bowls, hub on the helmet. §12 says what changes if the hub moves off the head and the two bowls become one.

**Parts:** rows `S-…` and `G-HALL` in [electronic-candidates.md](../parts/electronic-candidates.md) §10 and §11. Every datasheet was opened on the maker's site.

**Safety must review every circuit here. This file recommends and does not decide.** It changes no limit, removes no control, and closes no open item. Where a trip point is needed, it names the documents that hold one and leaves the choice open.

## 1. Results

| # | Circuit | Recommended | Can one fault leave stimulation on? |
|---|---|---|---|
| 1 | Over-temperature, per board | Two comparators on each tile sensor, one "all well" line per board, HIGH only when powered and in range | Not by itself. But a tile sensor that reads wrongly cool blinds both this and the tile's own throttle |
| 2 | USB-C pulled out | Two supervisors on the USB side of the blocking switch: one cuts the permits in hardware, one tells both processors | No, for a fault in either path. A leaking blocking switch could hide the loss from both |
| 3 | The nine other enables | Three-input NOR buffer, pull-down, read-back, and a second supply cut | **Yes: a failed output stage below the permit,** unless the output is measured |
| 4 | Contact check | Isolating switch, series resistors, clamps, difference amplifier, two test resistors | **Yes: a pad that lifts in use,** until the check runs during sessions |
| 5 | Goggles | Fixed current limit for each side, a resistor in each channel, supply switch worked by the seat sensor | **Yes: a seat sensor stuck at "seated",** if the other side does not show the lift |
| 6 | Nasal temperature | One sensor in each tip, two comparators each, in series with the light supply | **Yes: a sensor loose from the tip** reads cool |
| 7 | Main-processor reset | The permits fall in hardware, and the converter clears | No, for a reset. A failed output amplifier is circuit 3's gap |
| 8 | Latches | One supervised loop with an end resistor | **Yes: one latch switch stuck closed** |

**Counts:** each tail has 14 conductors, the rear connector has 68 contacts, and two safety-processor pins are left (§10, §11).

### Rules used in all eight

1. **HIGH means "well" and needs power.** Lost supply, open wire and short to ground then all read as a fault. The receiver has a pull-down. The two stop signals, `PWR_BAD` and `MAIN_STOPPED`, are the other way round: HIGH means stop, and a pull-up at the receiver makes an open wire mean stop.
2. **A short to 3.3 V reads as "well", so each line has a test that must make it go LOW.** The test runs before every grant or at every plug-in.
3. **One rail** feeds the safety processor, its pull-ups, the buffers and the comparators on the hub. Buffers have an output that stays off when unpowered.
4. **Hardware cuts and the processor reports.** Where a cut can be made without software, it is, and the safety processor still sees it.
5. **A cut stays cut** until the safety processor clears it. Power that comes back does not restart anything.
6. In the fault tables, **Safe** means stimulation is off or refused. **Test** means that the self-test finds it. **Gap** means that nothing here finds it.

## 2. Over-temperature signal, one per controller board

**Hazard:** a burn on the scalp. The limit is 42 °C at the skin (IEC 60601-1, `CLAUDE.md` §3 and §4.2).

**Requirement source:** G2-3, `OI-FMEA-06`, and finding S-5: the safety processor expects cranial temperatures that no wire carries.

```
V3V3 -- resistor --+-- tile sensor (NTC) -- DGND            one per socket position, 8 a board
                   |
                   +-- existing mux --> cluster processor   Class B throttle, unchanged
                   +-- comparator A: hotter than the trip point ----+
                   +-- comparator B: open, or no sensor ------------+-- open-drain, joined
                                                                    |
trip divider (from V3V3) <-- test switch, on when PERMIT is LOW     +-- pull-up to V3V3
                                                                    |
                             buffer, output off when unpowered <----+
                                      |
                                  OT_OK[n] -- tail 14 -- rear connector -- pull-down -- safety processor
```

- **`OT_OK[n]` is HIGH** only when the board has power and every sensor is in range.
- **A hot tile, a shorted sensor or an open sensor pulls it LOW.** The safety processor then withdraws the cranial permit and the vault feed, and records which board it was. It must record at the first edge, because withdrawing the permit makes every line fall.
- **No separate reference is needed.** The sensor and the trip divider hang on the same 3.3 V, so a change in that rail cancels.
- **Sixteen comparators, so four quad parts a board.** In a 3 × 3 mm package they take less space than the two larger parts first allowed for.
- **The trip point is Safety's.** Documents differ: 62 °C cutoff in `np_safety_config.h`, and 62 °C throttle with 65 °C cutoff in `NP-HW-HEXTILE-001`. The present 55 °C re-arm level needs hysteresis on the board, or a wait in firmware. Neither is changed here.
- **Accuracy (inference):** with the firmware's assumed sensor (10 kΩ, B 3950) and a 10 kΩ resistor, the signal moves about 18 mV per °C near 62 °C. The comparators' worst offsets, 8 and 10 mV, are then about 0.5 °C. A sensor with ±3 % tolerance on B adds more than 1 °C. The trip point must allow for both.

### One line for each board, or one shared line?

| Question | Per board (recommended) | Shared, open-drain, LOW means hot | Shared, loop in series through all boards |
|---|---|---|---|
| Open wire to one board | Reads as a fault | **Reads as well. Unsafe** | Reads as a fault |
| Board without power | Fault | **Reads as well** | Fault |
| Which board | Known | Hidden. The Class B link must be asked, and it may be the part that failed | Hidden |
| One board stuck at "well" | Found: that line does not fall in the test | Hidden behind the others | Hidden |
| One board stuck at "hot" | That board is named | All light lost, cause unknown | All light lost, cause unknown |
| Safety-processor pins | 8 | 1 | 1 or 2 |
| Tail conductors | 1 | 1 | 2 |
| Rear contacts | 8 | 1 | 2 |

**Recommend one line per board.** The shared line saves seven contacts and seven pins, but it fails the open-wire rule. The series loop passes that rule and still hides the board.

**Alternative circuit:** a factory-set temperature switch on each board. It is smaller, but it measures the board and not the tiles, so it does not replace the sensors.

| Fault | Result |
|---|---|
| Lost 3.3 V on the board | Buffer off, pull-down reads LOW. Safe |
| Open wire, tail or contact 14 | LOW. Safe |
| Line shorted to ground | LOW. Safe |
| Line shorted to 3.3 V | Reads as well. **Test** |
| Sensor open or shorted | LOW. Safe |
| One comparator stuck, or its output joint open | That tile loses this protection; its Class B throttle remains. **Test**, walk step |
| Test switch stuck on, or off | Stuck on trips the board. Stuck off is found by the test |
| Sensor in range but wrong, for example loose from its LED plate | **Gap.** The Class B throttle uses the same sensor, so both fail together |
| Safety processor resets | Permits off. Safe |

**Can one fault leave stimulation on?** The light stays on, unprotected, only if a sensor reads wrongly cool **and** the tile overheats. The first is one fault that disables two layers. The scalp-facing sensor in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §3 would close this gap. It has no part and no socket contact.

**Self-test, before each cranial grant, with the vault feed off so that no light is possible:**

1. Permit LOW: the test switch moves the trip point, so all lines must read LOW.
2. Permit HIGH, feed still off: all fitted lines must read HIGH.
3. Walk step: the cluster processor pulls each sensor node down in turn through its mux. The safety processor counts the pulses against the number of positions. This uses Class B help, but a fault in that help shows as a wrong count.
4. Only then does `VAULT_FEED_EN` rise. This order agrees with HUB-REQ-C07 (c) and (d).

**A consequence for the blanking plug:** a plug has no sensor, so its position would read as open and trip the board. **Recommend** a fixed resistor on the plug's `NTC` contact, and the same on unused board positions. The plug insert then needs more than its present two pads (`OI-SHELL2-15`). Masking the open check by software would weaken a Class C control.

**Pins:** eight inputs. The firmware's five cranial temperature inputs have no source; whether they retire is Safety's decision (`OI-FMEA-06`).

## 3. USB-C power loss, defined stop and store discharge

**Hazard:** stimulation runs on from the 22 F store after the wearer pulls the cable, then ends as the rails sag in no set order (RISK-PWRSRC-01 in `NP-PWRSRC-001`). The cable pull is the accepted stop when the app link is down.

**Requirement source:** G2-2, `OI-PWRSRC-11`.

```
USB-C VBUS --+-- bleed --+-- divider 1 --> supervisor 1 --> PWR_BAD --> every permit buffer (§4): off in hardware
             |           +-- divider 2 --> supervisor 2 --> PWR_FAIL# --> safety processor and main processor
             |
             +--> reverse-blocking input switch --> hub rails --> charger --> 22 F store
                                                                                |
                                              passive bleed resistor, always on +
                                              resistor and MOSFET, held off while VBUS is present
```

- **Sense before the blocking switch.** After it, the store hides the loss.
- **Two supervisors, two dividers, two makers.** Supervisor 1 works without any software. Supervisor 2 lets the safety processor release its enables and cut both feeds. The USB-C controller's detach report is a third, slower signal.
- **The trip point must sit below the lowest valid 5 V contract and above the level where the 3.3 V rail starts to fall.** No document gives either edge.
- **Time to stop** = time for `VBUS` to fall to the trip point + supervisor + gate + switch. The supervisor takes 8 to 18 µs (TPS3890) or 5 µs (MIC2779), nominal and typical figures. The fall is C × ΔV ÷ I. It is longest at a 20 V contract with a small load, which is why the bleed is there. **The limit and its measurement are for Safety to set.**
- **Discharging the store is not the stop.** The outputs are already off. The discharge removes the leftover energy and must not start until the processors have saved their state.
- **The passive bleed is a compromise.** With 22 F, a time constant of 10 minutes needs about 27 Ω, which wastes about 0.27 W at 2.7 V all the time (calculated). The switched path does the real work: 1 Ω gives 22 s, and 7.3 W at the first instant at 2.7 V. The store's voltage is not stated anywhere, so no value can be fixed.
- **tDCS normally ramps down over 30 s.** An immediate cut does not. G2-2 says immediate; Clinical should confirm what the wearer feels and what the instructions say.

**Alternative:** one supervisor feeding the safety processor only. It needs fewer parts, but a hung processor or one open joint then loses the stop.

| Fault | Result |
|---|---|
| Lost hub 3.3 V | Buffers, permits and processors are all off. Safe |
| Divider open at the top | Reads as power lost. Safe |
| Divider open at the bottom | That channel reads as power present. The other channel still acts. **Test** at the next plug-in |
| `PWR_BAD` or `PWR_FAIL#` wire open | `PWR_BAD` has a pull-up at the buffers, so open means off. `PWR_FAIL#` has a pull-down at the processor, so open means power lost. Safe |
| `PWR_BAD` shorted to ground | Hardware cut lost, processor path remains. **Test** |
| `PWR_FAIL#` shorted to 3.3 V | Processor path lost, hardware cut remains. **Test** |
| One supervisor stuck | The other path acts. **Test** |
| Safety processor hung or in reset | The hardware cut acts. In reset the enables are off anyway. Safe |
| Blocking switch leaks backwards | `VBUS` stays up from the store. **Gap:** both channels see power. The controller's detach report is the only other sign |

**Can one fault leave stimulation on?** Not in the sense and cut paths. The one shared element is the reverse-blocking switch, so the detach report should also drop the permits.

TPS3890 has an open-drain output. Its pull-up must sit at the supervisor and be stronger than the pull-down at the processor, or the open-wire row above does not hold.

**Self-test:** the helmet has no battery, so every plug-in is a cold start. The supervisors release late, and the safety processor must see both signals say "lost" first and "present" afterwards. The switched discharge is checked by watching the store voltage fall after unplugging.

**Pins:** `PWR_FAIL#`, one input. `PWR_BAD` is seen through the permit read-backs. `PWR_ADEQUATE`, proposed in `NP-PWRSRC-001` §16, would be a further input and is not in the count.

## 4. The nine non-cranial enables

**Hazard:** an output stays on after the safety processor has withdrawn it: shock or burn from the stimulators, light into the eye, heat in the nose.

**Requirement source:** `CLAUDE.md` §4.2, findings S-1 and S-2, `OI-SWCI-27`, `OI-HUB-C23`. The principal decided **against** read-back on these nine on 2026-09-25 (`NP-HW-HUB-001` §7.2.6). One recorded drawback was that ten more inputs force a larger package. G2-1 has now chosen one. Reopening the decision is for Safety and the principal.

```
                pull-up
x_EN# (safety processor, LOW enables) --+--+
PWR_BAD (§3, pull-up) ---------------------+-- 3-input NOR --> x_PERMIT --+--> receiver, pull-down --> breaks supply or output
MAIN_STOPPED (§8, pull-up) ----------------+                              +--> series resistor --> read-back into the safety processor

hub supply --> AUX feed switch (AUX_FEED_EN, pull-down) --> supply of the pad and ear-clip source, goggles, nasal light
```

- **`x_PERMIT` is HIGH only when all three inputs are driven LOW.** An open input is pulled HIGH, so it means off.
- **The main processor and the power monitor can only take a permit away.** They cannot give one.
- **The second cut** works like `VAULT_FEED_EN` in HUB-REQ-C07: its own pin, its own switch, no shared driver. If a permit reads HIGH while it is commanded off, on two reads in a row, the safety processor drops `AUX_FEED_EN` and keeps it off until a power cycle.
- **`AUX_FEED_EN` is LOW whenever none of the five T1 outputs is granted.** A stuck output stage then has no supply between sessions.
- **`BES_PERMIT` and `TDCS_PERMIT` both HIGH must drive nothing:** an exclusive-OR gate enables the one shared source.
- **T2 lines** keep their pull-ups on T1. Their buffers stay unfitted and their receivers do not exist.
- The same three-input gate suits the cranial line. HUB-REQ-C06 asks for an inverting buffer with an output that stays off when unpowered, and this is one.

**Alternative:** a single-input inverter on each line, as in the cranial design now, with read-back but no second cut. It is simpler, but a stuck permit is then only reported.

| Fault | Result |
|---|---|
| Lost 3.3 V | Gate unpowered, pull-down wins. Safe |
| Pull-up on `x_EN#` open | The level is unknown while the pin floats. **Test** and read-back, then the feed cut |
| `x_EN#` wire open at the processor | The pull-up at the gate wins. Safe |
| `x_EN#` shorted to ground | Permit HIGH. Read-back finds it, then the feed cut |
| `x_EN#` shorted to 3.3 V | Off. Safe |
| `x_PERMIT` open | Pull-down at the receiver. Safe |
| `x_PERMIT` shorted to 3.3 V, or the gate stuck HIGH | Read-back, then the feed cut |
| Read-back stuck LOW | Hides a stuck permit. **Test:** it must read HIGH after a grant |
| AUX switch stuck on | The permits still work. **Gap** unless the feed is also sensed after the switch |
| Output stage below the permit shorted on | **Gap during a session.** The permit reads LOW and the output stays on. Only a current sense on the output sees it |
| Safety processor resets | Pins float, pull-ups win, the feed pull-down wins. Safe |

**Can one fault leave stimulation on?** For faults up to the permit, only for two read-back periods plus the switch time. For the output stage itself, yes, until current is measured. A separate disconnect in each stimulation output gives a second break ([electronic-candidates.md](../parts/electronic-candidates.md), slot H-STISO). It is recommended for the pads and the ear clip.

**Self-test at boot, with the AUX feed off:** all permits must read LOW. Then each `x_EN#` is pulled LOW in turn, and only its own read-back may go HIGH. This finds shorts between lines.

**Pins:** five read-backs and `AUX_FEED_EN` on T1. Four more read-backs on T2.

## 5. Contact check for the pads and the ear clip

**Hazard:** current through a poor or partial contact burns the skin, or a stimulator voltage reaches the safety processor and damages the part that owns every enable.

**Requirement source:** `CLAUDE.md` §4.2 (contact confirmation), `OI-SWCI-34` (no front end specified), finding S-12, `OI-FMEA-05` (no check during a session).

```
IMP_EXC, 1 kHz --> attenuator --> capacitor --> resistor --+
                                                           +-- isolating switch, off by default --> electrode pair
clamps to the rail <-- series resistor, each lead ---------+
        |
        +--> difference amplifier --> filter --> safety-processor ADC, one channel each: ear clip, tDCS, BES

IMP_CAL --> connects a test resistor inside the window, then one above the limit, in place of the electrodes
```

- **Order of protection:** the switch isolates, the series resistors limit the current, the clamps limit the voltage. The amplifier then sits between the clamps and the processor.
- **The switch must be off while the stimulator is on,** unless the during-session check below is adopted. It should block the full stimulator voltage even without its own supply. TMUX7412F states that up to ±60 V. TMUX8212 takes 100 V, but the features read say nothing about blocking while unpowered.
- **The compliance voltage is not stated.** 40 mA into 5 kΩ would be 200 V (inference in electrical.md §12). Neither switch covers that.
- **The test current must be charge-balanced and inside the patient-current limits of IEC 60601-1.** That standard was not opened here, so no figure is given.
- **Patient isolation is undecided** (`OI-PWRSRC-10`). If the stimulators are isolated, this front end and its switch sit on the patient side, and the result crosses by an isolator.
- **During a session** (recommended, needed for `OI-FMEA-05`): measure the electrode voltage and the delivered current with the stimulator's own waveform, and stop when they do not match the command. This would also cover the output-stage gap in §4.
- **The limits stay as they are:** 10 kΩ at the safety processor, and minimums of 500 Ω for the ear clip and 1 Ω for the pads, in `np_safety_config.h`. The 5 kΩ in the ear-clip requirement disagrees (S-9). Safety must settle which holds.

**Alternative:** a body-impedance chip such as AFE4300. It holds the current source and the converter in one part. It talks over a digital link, which the safety processor must then trust. It is not in the candidate file.

| Fault | Result |
|---|---|
| Lost supply | Amplifier near 0 V. For the ear clip that is below 500 Ω, so it is refused. **For the pads the minimum is 1 Ω, so a zero reading must be refused as "no signal"** |
| Electrode wire open | Reads above the limit. Safe |
| Lead shorted to ground, or the two leads shorted | Reads near zero. A short of a few ohms passes the pads' minimum. **Gap** for the pads |
| Lead shorted to supply | Amplifier at its rail, out of range. Safe |
| Amplifier stuck at a believable value | **Test:** both resistors must read correctly |
| Isolating switch stuck on | The resistors and clamps still protect. **Test:** the reading must vanish with the switch off |
| Isolating switch stuck off | Reads open. Safe |
| Safety processor resets | Switch off by its pull-down, enables off. Safe |
| Pad lifts after the check | **Gap** until the during-session check exists |

**Can one fault leave stimulation on?** Yes. A pad that lifts during a session is not seen today.

**Self-test, before every contact check:** the two test resistors, then switch-off.

**Pins:** the three T1 ADC inputs and the excitation output already in the map, plus `IMP_CONN` and `IMP_CAL`.

## 6. Goggles: current limit, supply switch, seat and eye-open sensing

**Hazard:** light above the eye-safety ceiling, light into a lifted goggle, or light that starts without the eye-open check.

**Requirement source:** `CLAUDE.md` §3 and §4.2 (IEC 62471 at 50 % of the exempt threshold; eye-open, seat sensor and hardware limit as three independent layers), `REQ-FWHUB-21`, `REQ-FWHUB-105`.

```
AUX feed --> current-limited switch, one per side --> cable --> goggle board: load switch --> 12 channels, each: resistor + LEDs --> driver
             enable = VISUAL_PERMIT                              enable = SEATED (HIGH only when powered and magnet seen)
             limit set by one resistor                                 |
                                                                       +--> GOG_OK_L / GOG_OK_R --> safety processor and main processor
Eye-open sensor --> serial link --> main processor
```

- **Two fixed limits, because one is not enough.** The per-side limit caps the total, but one zone could then take all of it. **The resistor in each channel caps that zone** even if the driver output shorts to ground: current = (supply − LED voltage) ÷ resistance. Both are parts, not settings, and the control link cannot raise either.
- **The ceiling must be worked out for the worst zone,** not for the average over the lens. No LED, supply voltage or ceiling calculation exists (`OI-FWHUB-35`), so no value is given.
- **The seat sensor's output is LOW when it sees the magnet.** Sent as it is, a short to ground would read as seated. An inverting gate on the goggle board turns it into `SEATED`, HIGH when seated.
- **The sensor samples.** At 20 Hz it can be up to 50 ms late, and at 80 Hz 12.5 ms (calculated from the sample rates). `REQ-FWHUB-21` asks for an interrupt and gives no time. **Safety should state one.** The DRV5032DG version samples at 80 Hz.
- **Either side lifted stops both sides:** each side's switch opens by itself, and the safety processor drops the shared permit.
- **Eye-open sensing stays as documented: a check before the light is allowed.** Both candidates report over a serial link, so the decision is made in Class B software. If Safety wants a Class C layer, an analogue sensor with a comparator is needed, and no such part was opened. The sensor's own 940 nm light counts toward the eye exposure.
- Nothing here relaxes the refusal of flashing from 1 to 65 Hz (`REQ-FWHUB-65`).

**Alternative:** put the limiter and the supply switch both in the goggle. The hub gets smaller, but the cable then carries unlimited current when it is pinched.

| Fault | Result |
|---|---|
| Lost goggle supply, or cable pulled | No light, `GOG_OK` LOW. Safe |
| `GOG_OK` wire open or shorted to ground | Reads as not seated. Safe |
| `GOG_OK` shorted to 3.3 V | The switch in the goggle still acts. **Test:** it must read LOW before the goggle has power |
| Seat sensor stuck at "seated" | That side stays lit when lifted. Found only when the other side reads "lifted". **Gap** if a stray magnet, such as a shade magnet, holds the sensor (`OI-BENCH-12`) |
| Driver output shorted to ground | The channel resistor and the side limit hold |
| Channel resistor shorted | The driver's own setting still limits. Found only by a factory test |
| Current-limit resistor shorted or open | Behaviour depends on the part. Check in its datasheet before layout |
| Current-limited switch stuck on | The seat switch and the AUX feed cut remain. Safe |
| Eye-open sensor wrong | **Gap:** the light is allowed. The current limit is then the layer that holds |
| Main processor resets | `MAIN_STOPPED` drops the permit (§8). Safe |

**Can one fault leave stimulation on?** Light at or below the ceiling can go on if a seat sensor sticks. No single fault listed here takes the light above the ceiling, once the resistor values are right.

**Self-test:** with the feed off, both `GOG_OK` lines must read LOW. With power on and the goggles raised, both must still read LOW, and lowering them must make both go HIGH close together. A side that is HIGH before the goggles are lowered is a fault.

**Pins:** `GOG_OK_L` and `GOG_OK_R`.

## 7. Nasal temperature

**Hazard:** a burn inside the nose.

**Requirement source:** `OI-NASAL-02`: no exposure ceiling, no thermal limit and no sensor exist. **Without a limit, this circuit has no trip point.** The item already blocks T1 release. The 42 °C figure is written for the scalp and is not taken over here.

```
sensor in each tip --> own return wire --> hub: two comparators each side --> NAS_TEMP_OK --+--> safety processor
                                                                                            |
INTRANASAL_PERMIT ---------------------------------------------------------------------- AND --> nasal light supply switch
```

- Hot, open and shorted all pull `NAS_TEMP_OK` LOW, as in §2.
- **The return must not be shared with the light supply,** or the light current shifts the reading.
- TMP61 rises in resistance when hot, so one comparator catches hot and open and the other catches a short. NTCS0402 behaves the opposite way. The circuit is the same with the inputs swapped.
- The sensor sits near the lights, not on the lining. How far it lags the lining must be measured.

**Alternative:** read both sensors on two ADC inputs of the safety processor. It frees the comparators, but the cut then depends on firmware and its polling time, and it needs the retired cranial inputs.

| Fault | Result |
|---|---|
| Lost supply on the hub | `NAS_TEMP_OK` LOW, switch off. Safe |
| Sensor wire open, or cable pulled | LOW. Safe |
| Sensor wire shorted to ground or supply | Outside the window. Safe |
| `NAS_TEMP_OK` stuck HIGH | **Test** |
| Supply switch stuck on | The AUX feed cut remains (§4) |
| Sensor loose from the tip | **Gap:** reads cool |
| Safety processor resets | Permit off. Safe |

**Can one fault leave stimulation on?** Yes, in one case: a loose sensor and a hot tip. The sensor should be moulded into the tip so that it cannot come loose without breaking its wire.

**Self-test:** with `INTRANASAL_PERMIT` LOW, the test switch moves the trip point as in §2, and `NAS_TEMP_OK` must fall. With the permit HIGH and the AUX feed off, a tip at room temperature must then read as well.

**Pins:** one, `NAS_TEMP_OK`, for both tips.

## 8. Main-processor reset: clear the converters

**Hazard:** a converter holds its last value when its master stops. The pads and the ear clip then get steady current, and direct current does not belong in the balanced modes. Today this lasts up to the 1.5 s watchdog (electrical.md §24).

**Requirement source:** electrical.md §13 and §24. The 1.5 s and under-50 ms rules in `CLAUDE.md` §4.2 stay as the backstop.

```
MAIN_STOPPED -- pull-up; the main processor drives it LOW only while its software runs
      +--> every permit buffer (§4): permits fall
      +--> inverter --> CLR# or SHDN# of the converters
      +--> safety processor: withdraws its grants
```

- **A processor in reset lets its pin go.** The pull-up then reads as "stopped". No reset wire has to be found or pulsed.
- **Three things happen at once:** permits fall, converters clear, and the safety processor learns of it and holds the grants off. The session does not restart by itself.
- **A hang without a reset is not seen here.** The heartbeat watchdog still covers it.
- **Which converter:** DAC80501, the present first choice, shows no clear pin in its datasheet. **DAC8563 has one, and it clears to mid-scale,** which can be zero current in a two-direction output. Its pin acts on the falling edge only, so it cannot hold the output. MCP4922's shutdown pin acts for as long as it is LOW. Its output is then not available, so it needs a resistor to zero, and it has 12 bits. The permit is therefore the main cut and the clear is the second.
- **If the converter also drives a one-direction output (tDCS), mid-scale is not zero.** The zero-scale version, DAC8562, fits there. The choice follows the output stage, which is not designed.

**Alternative:** a separate watchdog chip fed by the main processor, with its output on the same net. It also covers a hang within its own window. It adds one part, and its window needs a source.

| Fault | Result |
|---|---|
| Lost 3.3 V | Everything off. Safe |
| `MAIN_STOPPED` open | Pull-up at the buffers: permits off. Safe |
| Shorted to 3.3 V | Off. Safe |
| Shorted to ground | Reads as running. **Test.** The watchdog remains |
| Clear pin stuck, or converter stuck | The permit still breaks the output |
| Permit buffer stuck | Read-back and the AUX feed cut (§4) |
| Main processor resets | Off at once. Safe |
| Main processor hangs | 1.5 s watchdog, as today |

**Can one fault leave stimulation on?** Not after a reset. After a hang, for up to 1.5 s as today.

**Self-test:** at boot the main processor has not yet driven the pin, so the safety processor must read "stopped" first.

**Pins:** one, `MAIN_STOPPED`.

## 9. Latch interlock

**Hazard:** a session runs with the bowls open: shielding not closed, tiles not held to the head, rear connector part-mated.

**Requirement source:** `NP-TOOL-SHELL-002` §5.2 H-1 and H-2, `OI-TSHELL2-02`: no modality may be enabled unless all four latches report closed. No document names an owner, wire or hazard row.

```
LATCH_LOOP_OUT -- rear contact -- AL -- AR -- PL -- PR -- end resistor, at the last latch -- rear contact -- LATCH_LOOP_RTN
(driven by LATCH_DRV)              normally-open switches                                             |
                                                                      two comparators: only the right resistance reads HIGH
                                                                                                      |
                                                                                                  LATCH_OK --> safety processor
```

- **The end resistor makes a short visible.** If the two loop wires touch before the resistor, the resistance is wrong and `LATCH_OK` is LOW. Put it at the far end, or it proves nothing.
- **The safety processor withholds every grant while `LATCH_OK` is LOW.** H-2 is about enabling. Whether a latch that opens during a session must also stop it is not written; stopping is recommended.
- **Which latch is open** comes from a second contact in each switch, read by Class B.
- **Bounce:** a filter is needed. Opening must act at once and closing may wait, as for the tile seats (`REQ-SKT-04`).

**Alternative:** four separate lines, one per latch. It names the latch and finds a stuck one by comparing them, but it takes four contacts, a return and four pins.

| Fault | Result |
|---|---|
| Lost supply, open wire, any latch open | LOW. Safe |
| Either wire shorted to ground or supply | Outside the window. Safe |
| The two wires shorted together | Outside the window. Safe |
| `LATCH_OK` stuck HIGH | **Test:** drive the loop LOW, and it must fall |
| One switch stuck closed, or its latch broken | **Gap** in the loop. It shows only if every latch must be seen open each time the bowls are opened |
| Safety processor resets | Enables off. Safe |

**Can one fault leave stimulation on?** Yes: one stuck switch hides one open latch. Four separate lines do not cure that either, unless each is seen to change when the bowls open. Safety should say whether that check is required.

**Self-test:** the drive test before every session.

**Pins:** `LATCH_DRV` and `LATCH_OK`.

## 10. Safety-processor pins

Checked against ST's pin data for the 64-pin STM32G071 and its datasheet DS12232 Rev 5, both opened on 2026-12-26.

**The part has 60 I/O pins, reset included.** electrical.md §21 gave 62: ST's file lists PA9 and PA10 under two names each. The base map in electrical.md §22.3 uses 34, and reset one, so **25 were free**, not 27.

| Signal | Pins proposed | Kind | Count |
|---|---|---|---|
| `OT_OK[0..7]` | PB9, PB13, PB14, PC3, PC9, PC10, PC11, PC12 | input | 8 |
| `PWR_FAIL#` | PD1 | input | 1 |
| `MAIN_STOPPED` | PD3 | input | 1 |
| `AUX_FEED_EN` | PA15 | output | 1 |
| Read-backs: BES, tDCS, ear clip, goggles, nasal | PA8, PA9, PA10, PA11, PA12 | input | 5 |
| `GOG_OK_L`, `GOG_OK_R` | PD0, PD2 | input | 2 |
| `NAS_TEMP_OK` | PD4 | input | 1 |
| `LATCH_DRV`, `LATCH_OK` | PB15, PC13 | output, input | 2 |
| `IMP_CONN`, `IMP_CAL` | PF0, PF1 | output | 2 |
| **Added** | | | **23** |
| **Left** | PC14, PC15 | weak output drive | **2** |

- **PA8, PB15, PD0 and PD2 may have a pull-down at reset** (datasheet, note 4 to the pin table). Each carries a signal that is safe when LOW, and none is an active-low enable. This answers a question electrical.md §22.3 left open.
- PC13 to PC15 give little current and run slowly (note 1). PC13 is used as an input only.
- PF0 and PF1 are free only while the processor runs from its internal clock, as the firmware does now.
- All pins start as analogue inputs after reset, except the two debug pins, so the external pull resistors decide every level.
- Pins with the same number on different ports share an interrupt line (general knowledge, not read here). The fast signals `PWR_FAIL#`, `MAIN_STOPPED` and `GOG_OK` must be checked against that.

**If Safety retires the five cranial temperature inputs** (PA1, PA2, PA3, PB10, PB11), seven are left. The remaining wishes then fit exactly: vibration enable 1, EEG net presence 1, T2 read-backs 4, and the T2 neck-current input 1, which needs one of the five ADC pins. **That leaves none spare with T2.** If the inputs are not retired, T1 fits and T2 does not.

## 11. Tail and rear connector

**Tail: 14 conductors.** Pin 14 is `OT_OK[n]`. This recommendation agrees with the planned count. The controlled documents say 13 (branch `main-9pbu0f`) and need the change.

**Rear connector: 68 contacts,** for eight board positions, seven fitted.

| Group | Contacts | Count |
|---|---|---|
| Power | `VLED+` ×4, `PGND` ×4, `V3V3` ×2, `DGND` ×2 | 12 |
| Digital | Two differential I2C links ×4 wires, `SYNC`, `ATTN#`, `I2C_MUX_RST#` | 11 |
| Safety | `SAFE_EN[0..7]` ×8, `PBM_CRANIAL_PERMIT` ×8 | 16 |
| Safety, new | `OT_OK[0..7]` ×8 | 8 |
| Safety, new | `LATCH_LOOP_OUT`, `LATCH_LOOP_RTN` | 2 |
| Digital EEG | 11 signals and supplies, `EEG_DGND` ×2 | 13 |
| Coils | Three pairs | 6 |
| **Total** | | **68** |

- **Where the old numbers came from:** 58 was before G2-3. Eight over-temperature lines make 66, or 65 for seven boards. The latch loop makes 68.
- **Not in the 68, because no document settles them:** fluxgate wires (`OI-EMCCAV-11`), temple lights, EEG net presence ×2, guarded ear-reference contacts ×2, and a T2 laser permit. The 838-type pin blocks come in fixed sizes: 78 pins hold the 68 with ten spare.
- **The count assumes the I2C switches sit in the shell** (`OI-HUB-C15`) **and that the latch loop crosses here** (`OI-TSHELL2-02`). With the switches on the hub it is 75: 16 bus wires replace eight, and `I2C_MUX_RST#` is not needed.

## 12. If the layout changes

[weight-report.md](../checks/weight/weight-report.md) recommends one bowl and a hub split in two. **The principal has not decided this.** The safety processor, its power cut-off and every enable line would stay on the head. Power input, store, fan, radios and storage would move to a unit on about 1 m of cable.

| Circuit | What would change |
|---|---|
| 1. Over-temperature | Nothing in the circuit. The lines run from the tails straight to the head board, with no rear contacts |
| 2. USB-C power loss | Sensed twice: at the USB inlet in the off-head unit, and as a falling feed at the head's cable input. The second one covers a cut cable. The store then feeds the cable, so the off-head unit must switch the feed off, and the head's own capacitors must be small |
| 3. Nine enables | All buffers, read-backs and the AUX feed switch stay on the head. `PWR_BAD` is made on the head, not sent up the cable |
| 4. Contact check | Nothing, if the stimulators stay on the head. No stimulation output should cross the cable |
| 5. Goggles | Nothing. Limits and switches stay on the head and in the goggle |
| 6. Nasal temperature | Nothing |
| 7. Main-processor reset | If the main processor moves off the head, `MAIN_STOPPED` crosses the cable. Its pull-up stays on the head, so a cut wire reads as stopped |
| 8. Latches | The four latches go, and with them the loop, two pins and two contacts. `NP-TOOL-SHELL-002` H-2 would need Safety's ruling, and possibly a "frame fitted" signal in its place |

**The heartbeat over the cable.** Today's link is SPI at up to 10 MHz between neighbours on one board. Over 1 m it needs a differential link or a slower one with its own check code. The rules stay: every 200 ms, and off after 1.5 s without one. The head must also tell an idle wire from a live one.

**A cut or unplugged cable must be a safe stop at once,** not after 1.5 s: the feed falls, `PWR_BAD` rises, `MAIN_STOPPED` rises, and all three act in hardware. The cable must be tested pulled out, cut through, and with one conductor broken at a time.

**Two points to raise with the layout decision:** protocols and session data would travel on the cable, so `CLAUDE.md` §23 (encrypted transfer) must be answered for it. And the rear connector and its 68 contacts would go, so §11 would be counted again for the cable.

**None of the parts listed for these circuits depends on the layout,** except the latch switches.

## 13. What must be decided

| # | Question | Who | Recommendation |
|---|---|---|---|
| 1 | One over-temperature line per board | Safety | Yes |
| 2 | Trip point and re-arm level: documents say 62 and 65 °C for cutoff | Safety, with Clinical | None made here |
| 3 | Retire the five cranial temperature inputs that have no source | Safety | Only after circuit 1 is accepted |
| 4 | A tile sensor that reads wrongly cool defeats both thermal layers. Accept, or add the scalp-facing sensor? | Safety, then the principal: it needs a socket contact | Add it |
| 5 | Sensor resistor on the blanking plug | EE, with Safety | Yes |
| 6 | Time limit for the stop after unplugging, and for a lifted goggle | Safety | State both before layout |
| 7 | Immediate cut of tDCS without its ramp | Clinical and Safety | Confirm |
| 8 | Read-back and a second cut on the nine other enables. This reopens the decision of 2026-09-25 | Safety, then the principal | Yes |
| 9 | Let the power monitor and the main processor's stop signal take permits away in hardware | Safety | Yes |
| 10 | Contact and current check during sessions | Safety | Yes; it closes the two largest gaps |
| 11 | 10 kΩ or 5 kΩ as the contact limit | Safety and Clinical | None made here |
| 12 | Eye-open sensing: Class B check before light, or a Class C layer | Safety | Settle before choosing a sensor |
| 13 | Nasal temperature and light limits | Clinical and Regulatory (`OI-NASAL-02`) | Blocking |
| 14 | Owner, wire and hazard row for the latch interlock; must an opening latch stop a session? | Safety, before `MECH-1` | Safety processor; yes |
| 15 | The split hub in §12 | Safety, then the principal | Review the cable link first |

## 14. Values still missing

No value was invented for these: every pull-up, pull-down, filter and hold-off; the `VBUS` trip point; the store voltage; the stimulators' voltage; the test current; the goggle limits; the nasal limits; and the latch end resistor. Each needs a source, or a row in the register of unjustified choices, before a controlled document uses it.
