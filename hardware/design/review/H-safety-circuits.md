# H: independent check of the T1 safety circuits

**Written:** 2026-12-26

**Checks:** [safety-circuits.md](../interfaces/safety-circuits.md) as it stands on branch `main-bx8b7l`. It was not edited.

**Status:** Working note, not a controlled document. A paper check by a session that did not write the design. Nothing was built, simulated or measured.

**Second pass:** The revised circuits were rechecked. The current verdict is in section 8, and sections 1 to 6 are the first pass, kept as written.

**Purpose:** To prepare the human Safety review. It does not replace that review, decides nothing and closes no open item.

**Method:** The duties in section 2 were taken from the sources first, and the design was then compared with them.

**Short names:** SC = `hardware/design/interfaces/safety-circuits.md` · EL = `hardware/design/interfaces/electrical.md` · EC = `hardware/design/parts/electronic-candidates.md` · HUB = `docs/np_hw_hub_001.md` · SHELL2 = `docs/np_drv_shell_002.md` · FMEA = `docs/np_fmea_001.md` · RISK4 = `docs/np_risk_004.md` · PWRSRC = `docs/np_pwrsrc_001.md` · CFG = `firmware/safety_mcu/include/np_safety_config.h` · MAIN = `firmware/safety_mcu/src/np_safety_main.c` · IMP = `firmware/safety_mcu/platform/np_hal_impedance.c`. "DS" is the maker's datasheet, opened for this check (section 6).

**Marks:** **(inference)** is this reviewer's reasoning from the drawings, not a statement in a source. **Serious** means it can leave stimulation on, hide a fault, or let a test energise an output. **Minor** means a wrong row or a detail to fix in the schematic. **Question** means the sources do not settle it.

## 1. Result

**Not sound enough to draw as it stands.** The base pattern is right: active-low pin, pull-up on the buffer's own rail, inverting gate, active-high permit, pull-down at the receiver. The faults lie around it: gates placed after the read-back, feed switches that nobody senses, lost ground returns, cuts that release themselves, and two self-tests that need the output they are testing.

**Can go into schematics now:** the permit gate and its pull resistors, the read-back on each permit, the two supply feeds, one over-temperature line per board, and the 64-pin allocation as a provisional map.

**Must be changed first:** the serious findings in section 3. S1 to S6 come first.

## 2. What the sources require

| Circuit | Duty, polarity and time | Source |
|---|---|---|
| All enables | LOW at the pin enables. A reset releases the pin, and only the external pull-up then holds it off | CFG:7-9; FMEA:148; `np_hal_gpio.c` file header |
| All enables | Off when 1.5 s pass without a heartbeat. All stimulation cut in under 50 ms. The main processor cannot bypass this | `CLAUDE.md` §4.2 |
| Cranial permit | Inverting buffer, one rail for pull-up and buffer, a pull-down at every receiver, AND with `SAFE_EN[n]` | HUB:1185-1188 (HUB-REQ-C06) |
| Cranial gate commander | `SAFE_EN[n]` comes from the hub main processor, Class B | HUB:1136 (HUB-REQ-C05); SHELL2:1149 |
| Cranial read-back | Sense the permit net. Two wrong HIGH reads cut an independent feed switch, latch a fault, withhold all grants and need a power cycle. A LOW read while enabled is reported and does not cut | HUB:1227-1230 (HUB-REQ-C07) |
| Temperature | 62 °C cutoff and 55 °C re-arm in Class C firmware, polled every 10 ms. The scalp limit is 42 °C | CFG:271-272; `np_thermal_interlock.c`; `CLAUDE.md` §3 |
| Power loss | A **latched** power-good input, not a level-sensitive one, and a passive discharge that does not depend on the rails | PWRSRC:1451, PWRSRC:1588, PWRSRC:1594 |
| Contact check | Pass between the floor and 10 kΩ. **Zero volts reads as open, and full scale reads as 0 Ω** | IMP:104-127; CFG impedance block |
| Goggles | Eye-open check before the enable, seat sensor by interrupt, and a hardware current limit | `docs/np_fw_hub_001.md` §8.6; `CLAUDE.md` §4.2 |

## 3. Findings

### 3.1 Serious

| # | Circuit | Finding | Evidence | Correction |
|---|---|---|---|---|
| S1 | 3, 5, 6 | **Gates and switches after the read-back have no detection, and the feed cut does not act on them.** `AUX_FEED_EN` drops only when a permit reads HIGH while commanded off, or when none of the five outputs is granted. If the nasal supply switch, the nasal AND gate, the goggle switch or the BES/tDCS exclusive-OR gate sticks on, the permit still reads LOW. The feed stays up as long as any other output is granted. SC:188 admits this for a shorted output stage, but calls the switch cases covered: "The AUX feed cut remains". In the nasal case the temperature trip and the permit are both lost | SC:169-171, SC:188, SC:274, SC:293, SC:309 | Sense each switched output, after the last gate, into the safety processor, and cut the feed on a mismatch. Correct the two "remains" rows to **Gap**. Add rows for the exclusive-OR and AND gates |
| S2 | 1, 3 | **The self-tests can energise an output.** They raise permits and rely on the feed being off, but nothing senses either feed after its switch. With a shorted feed switch, the boot walk turns on each T1 output in turn, and the cranial test raises the permit on a live vault rail. SC admits the gap for the auxiliary feed only. A shorted vault switch also silently removes the independent cut of HUB-REQ-C07 | SC:97-100, SC:187, SC:193; HUB:1228 | Sense both feeds after their switches. Prove each one off, and then able to go on and off, **before** any permit is raised. Hold every `SAFE_EN[n]` LOW during the cranial test |
| S3 | 1, all boards on a cable | **A lost ground return is missing from every fault table, and it may fail unsafe (inference).** The tail has one `DGND` conductor, and `DGND` and `PGND` join only at the hub. If `DGND` opens, the board's ground is pulled up toward 3.3 V. The load-switch enable can then sit above `PGND`, which means on. `OT_OK[n]` can rise with it, which means well. One open joint would then defeat the permit at that board and hide the over-temperature signal. The hub read-back still looks correct | EL §2.1 pin 6; EL:126; SC:81-91 has no such row | Analyse the open return on every board and cable. Refer the switch enable and its pull-down to the same ground as the switch. Consider a second `DGND` conductor or a defined resistive tie. Add the case to the bench list |
| S4 | 4 | **The proposed amplifier reverses the firmware's scale.** The firmware assumes a divider: low volts means high resistance. A difference amplifier across the electrodes gives the opposite. If 20 kΩ gave full scale, a bad 15 kΩ contact would read as about 3.3 kΩ and **pass** (calculated from IMP:126). A good 500 Ω contact would be refused | SC:204, SC:213, SC:225-228; IMP:104-127 | Either sense across the reference resistor, or change the Class C conversion with the circuit. State the transfer function in the document. Rewrite the "lost supply" and "shorted to supply" rows. With today's code, 0 V already reads as open and is refused |
| S5 | 2, 7 | **The hardware cuts release themselves.** `PWR_BAD` and `MAIN_STOPPED` are levels, not latches. If a sag trips only supervisor 1, the permits fall and then return by themselves after its delay, at least 140 ms. The processor sees only "permit LOW while enabled", which HUB-REQ-C07 (d) says to report and not to cut. A main processor that restarts within 1.5 s re-opens the permits in the same way unless new firmware has latched the event. This breaks SC's own rule 5 and the chatter control in PWRSRC | SC:34, SC:123, SC:333; HUB:1230; PWRSRC:1451, PWRSRC:1594; MIC2779 DS | Latch each stop in hardware, and let only the safety processor clear it, with every enable withdrawn. As a minimum, specify Class C firmware that latches either event and any unexplained LOW permit |
| S6 | 5 | **The seat check cannot run before the goggle permit is given.** The goggle board gets power only through the switch that `VISUAL_PERMIT` opens, and `GOG_OK` is HIGH only with power. So the processor must grant the permit in order to learn whether the goggles are seated. In that test, only the sensor under test and Class B drivers hold the light off. If the processor waits for `GOG_OK` first, the goggles never start. The eye-open sensor has the same problem if it uses that supply | SC:245-252, SC:280 | Give the sensors their own small supply, separate from the LED supply. EL §11 already asks for this on the nasal probe. Count the extra conductor |
| S7 | 1 | **A Class B part can hide a hot tile.** The sensor node is shared with the cluster processor's mux. With about 40 kΩ of pull-up left on that pin, a 62 °C tile reads about 56 °C (calculated with the assumed 10 kΩ, B 3950 sensor). The comparators see the same false voltage. The self-test does not look for it | SC:44-49, SC:97-99 | Buffer or isolate the Class B tap, for example with a high-value resistor into the mux. Show that no state of the cluster processor moves the node by more than the stated error |
| S8 | 1 | **A short between tail pins 13 and 14 is not reliably found.** `PERMIT` and `OT_OK[n]` are neighbours, and the test makes them go LOW together and HIGH together. A short passes steps 1 and 2. In a real trip two push-pull drivers fight, so the level is undefined (inference). The rear connector could repeat this | EL §2.1; SC:97-99; SC:433-434 | Do not place the two nets side by side, at either connector. Add a test in which the two lines must differ |
| S9 | 1, 2 | **Two open-drain parts read as "well" when they lose their own supply.** The TPS3890 output is undefined below its power-on level. The TLV7044 output is released, which reads HIGH. An open supply pin therefore breaks rule 1 in the over-temperature line for two tiles or more, and in `PWR_FAIL#`. Neither table has the row. EC does warn of it for the comparator | SC:30, SC:84-91, SC:131-142; EC §11 row TLV7044; TPS3890 DS function table; TLV7044 DS power-on reset text | Add both rows. They are latent faults that only the test finds. Prefer a push-pull output that is LOW without power, behind a pull-down |
| S10 | 2 | **The results table says one fault cannot defeat the power-loss stop, and the text shows one that can.** A reverse-blocking switch that leaks keeps `VBUS` up from the store. Both supervisors then see good power. The detach report is Class B software | SC:18 against SC:142, SC:144 | Change the answer to **Yes**. Test the switch at each start, or bring a cable-detach signal in hardware to the permit gates |
| S11 | All hub circuits | **One rail is a common cause for over-voltage.** The shared rail is right for loss of supply. If its converter fails high, the processor, gates, read-backs and both feed enables are over-stressed together. No row covers it. The STM32 absolute maximum supply is 4 V and the gate's is 6.5 V | SC:32; DS12232 absolute ratings; SN74LVC1G27 DS | Add an independent over-voltage cut ahead of the rail. Drive it so that the feeds and the rail go off |
| S12 | Split hub | **The USB stop becomes one switch.** The store feeds the cable, and `PWR_BAD` is made only from the falling feed on the head. If the off-head feed switch sticks on, the wearer pulls the USB lead and the head sees nothing until the store runs down | SC:449-450 | Carry the USB-loss signal up the cable as well, HIGH meaning well, with its pull-down on the head. Then either path stops the output |

### 3.2 Minor

| # | Circuit | Finding | Evidence | Correction |
|---|---|---|---|---|
| M1 | 3 | The switching-off edge at the gate is a slow pull-up edge. SN74LVC1G27 allows at most 10 ns/V at 3.3 V. A 10 kΩ pull-up with 100 pF gives about 1 µs, some 30 times slower (calculated), and the output can oscillate | SC:160-164; SN74LVC1G27 DS §5.3 | Put a Schmitt input in front, or choose a Schmitt gate |
| M2 | 3 | At power-up the gate can see three LOW inputs until the pull-ups charge, so a permit can pulse HIGH. The feeds are off then, which covers it. The single-inverter alternative, without a second cut, does not cover it | SC:160-177; `OI-SWCI-27` | State that both feeds stay off until the permits read LOW, and give the longest pulse |
| M3 | 2 | At a 20 V contract, a divider that trips near 4.2 V puts about 5.5 V on the TPS3890 input and 5.9 V on the MIC2779 inputs. Their recommended limits are 5.5 V and 6.0 V. With the bottom resistor open, both go over the 7 V maximum | SC:118-119, SC:136 (calculated) | Clamp both inputs. Change the open-bottom row to "reads as present, and may damage the part" |
| M4 | 2, 7 | `MAIN_STOPPED` and `PWR_FAIL#` connect to a main processor that may be unpowered while the hub safety rail is alive. An unpowered pin may hold `MAIN_STOPPED` LOW, which reads as "running" | SC:119, SC:326 | Use a small transistor or a gate that stays off unpowered. Check the STM32N657 pin data, which was not opened here |
| M5 | 1 | The walk step pulls nodes down, so it tests only comparator A (hot). Comparator B (open sensor) is never shown to work. After that hidden fault, an open sensor reads as cold and well | SC:47-49, SC:88, SC:99 | Add a pull-up step for comparator B |
| M6 | 1 | All eight lines also fall when `PWR_BAD` or `MAIN_STOPPED` drops the permit. The processor would record eight false over-temperature events | SC:58, SC:97 | Record a trip only while the permit reads HIGH and no stop is active |
| M7 | 5 | The sensor output feeds an inverter with no stated pull-up. If that joint opens, or the sensor loses its supply, the floating input may read LOW, which means seated. The output is also invalid before the first sample | SC:257, SC:264-278; DRV5032 DS Figure 7-7 | Add a pull-up at the inverter input and a start-up delay |
| M8 | 5 | "No single fault listed takes the light above the ceiling" is too strong. A shorted channel resistor leaves only a Class B setting on that zone, and only a factory test finds it | SC:272, SC:278 | Say that this is hidden for the life of the product, and ask Safety whether it is acceptable |
| M9 | 8 | A short of the outgoing loop wire to the supply is called "outside the window". That wire is driven to the supply in normal use, so it reads well. The drive test finds it | SC:366, SC:381 | Change that half of the row to **Test** |
| M10 | 1 | The table says a cool-reading sensor beats "both thermal layers" and that nothing else remains. HEXTILE and FMEA also name a thermal fuse near 70 °C on the tile, and an 85 °C die cutoff. Neither is in SC | SC:90, SC:93; `docs/np_hw_hextile_001.md:282`; FMEA:293-295 | Name both, and say whether each exists on the present tile. No tile circuit seen here shows the fuse |
| M11 | 2, 3 | SC says the three-input gate "suits" the cranial line, but does not list it as chosen. If the cranial line keeps a plain inverter, the largest load has no hardware stop on power loss | SC:117, SC:173 | State it as part of the proposal |
| M12 | Pins | The pull-down at reset on PA8, PB15, PD0 and PD2 depends on other pins, here PA9, PA10, PD1 and PD3. The last two are HIGH in normal use. It stays until firmware sets a strobe bit, and no firmware file does so. It could make read-backs read LOW | SC:413; DS12232 pin table note 4; no `UCPD` in `firmware/safety_mcu` | Add the strobe to the start-up list, and check the read-back levels against it |
| M13 | Pins | If the part starts in its ROM loader, that code drives PB6 and PB7 as open-drain I2C, where LOW enables the two T2 lines. It also drives PC10 and PB14, which SC gives to `OT_OK` | AN2606 Table 108; CFG:97-131; SC:401 | Lock the boot options at the factory, and keep the T2 receivers off while the loader runs |
| M14 | All | No circuit has a time budget. The parts are fast, but feed capacitors, the unmeasured main-loop time and the gaps between reads are not summed or compared with 50 ms | SC:127, SC:191; CFG watchdog note (`OI-SWCI-49`) | Add one table for each path: sense, decide, gate, switch, discharge |

### 3.3 Questions

| # | Question | Evidence | Reviewer's view |
|---|---|---|---|
| Q1 | On a feed cut for a stuck auxiliary permit, must all grants fall and a fault latch, as HUB-REQ-C07 (d) demands for the cranial line? | SC:169; HUB:1230 | Yes, the same rule |
| Q2 | Is the brown-out reset level programmed? No file in the firmware sets it | `firmware/safety_mcu` search for `BOR` | Set and verify it at the factory |
| Q3 | The two spare pins do not cover the added senses of S1 and S2. What gives way? | SC:411 | See section 5 |
| Q4 | Vibration has no safety line and is not in SC | EL finding S-13; `OI-HLIM-15` | Decide before the pin map freezes |

## 4. The split hub

SC §12 is a direction, not a design. No connector, conductor list or cable fault table exists.

| Cable event | What SC gives | Verdict |
|---|---|---|
| Cut through or unplugged | Feed falls, `PWR_BAD` and `MAIN_STOPPED` rise, permits fall in hardware | Right, if no conductors touch as they are cut. The time depends on the head's capacitors, which have no limit |
| Feed lost, data still alive | `PWR_BAD` | Right |
| Data lost, feed alive, `MAIN_STOPPED` wire intact | Heartbeat watchdog, 1.5 s | Within the documented limit, but not "at once" as SC:459 says |
| `MAIN_STOPPED` wire open | Pull-up on the head stops it | Right |
| `MAIN_STOPPED` crushed to ground, data lost | Reads as running | 1.5 s watchdog only |
| Ground return open, feed and signals alive | Not covered | Same hazard as S3. Needs analysis |
| Feed shorted to a signal wire | Not covered | Up to the feed voltage on safety inputs. Needs series parts and clamps |
| Off-head feed switch stuck on, USB pulled | Not covered | S12 |
| Intermittent contact | Not covered | S5. The stop must latch |

`CLAUDE.md` §23 (encrypted transfer) must also be answered for this cable, as SC says.

## 5. Confirmed as right

- **The decision of 2026-09-25** is reported correctly. The principal required a read-back on the **cranial permit net only**, with an independent actuator, `VAULT_FEED_EN`. The options not taken were read-back on all ten enable nets, detection with no actuator, and no read-back. The recorded drawback of all ten was ten more inputs, which would force a larger package (HUB:1207-1210; RISK4:273-277). The net was chosen over the pin because a floating pin reads unclearly and shows nothing beyond itself (HUB:1212-1215). The actuator was required because a failed enable path cannot cut itself (HUB:1217-1221).
- **What SC leaves out of that decision:** the other nine lines were left on purpose at S5×P1, ALARP (HUB:1236-1239; FMEA:148), and their written ALARP justification is still owed (FMEA:431). G2-1 now removes the package reason. It does not reopen the decision, and SC says so correctly.
- **No limit was changed.** 42, 62, 65 and 55 °C, 10 kΩ, 5 kΩ, 500 Ω, 1 Ω, 1.5 s, 200 ms, under 50 ms, 40 mA, the 1 to 65 Hz refusal and the 50 % light threshold all match their sources.
- **Permit polarity is right at every stage,** including lost rail, open pin, processor reset, open permit wire and unpowered gate. `CLR#` polarity through its inverter is also right.
- **`SAFE_EN[n]` ownership** is not disturbed, and HUB-REQ-C06 (b) and (c) are met by the drawn gate.
- **Pin count.** ST's file lists 62 names. PA9 and PA10 each appear twice, so there are 60 pins, reset included. 34 + 23 + reset leaves **two: PC14 and PC15**. No pin is used twice, and none of the 23 clashes with the base map.
- **ADC, SPI and timer routes** in EL §22.3 agree with ST's file: PB11 is channel 15, PC4 is 17, PC5 is 18, SPI1 is on PD5, PD6, PD8 and PD9, and PC7 is TIM2 channel 4.
- **Interrupt lines.** SC left this open. PD0, PD1, PD2 and PD3 use lines 0 to 3, and no other proposed fast input uses those. It holds for this map.
- **Arithmetic.** 18 mV per °C, 0.5 °C offset error, 27 Ω and 0.27 W, 22 s and 7.3 W, 200 V, 12.5 and 50 ms, 68 contacts and 75 contacts are all correct.
- **One over-temperature line per board** is the best of the three options. The end resistor in the latch loop does what SC claims.
- **Parts.** The SN74LVC1G27 output is off when unpowered, and it covers 1.65 to 5.5 V and −40 to 125 °C. MIC2779H is active-high and push-pull, so it fits `PWR_BAD`, but it is rated only to 85 °C. TMUX7412F blocks ±60 V unpowered, but it needs a supply of 8 V or more that no rail list has. DAC8563 clears on a falling edge only.

**Pins needed by the corrections.** Two feed senses (S2) use both spares. The output senses (S1) need about four more. They fit if Safety retires the five cranial temperature inputs, or if several senses share one input. T2 then no longer fits without a further change.

## 6. What was opened, and what was not

| Source | Result |
|---|---|
| ti.com: TPS3890, TLV7044, SN74LVC1G17, SN74LVC1G27, DRV5032, TPS2553, TPS22810, TPS22918, TMUX7412F, TMUX8212, DAC8563, TMP61, INA333 | Downloaded. Only the parts named in the findings were read in detail |
| st.com: STM32G071 datasheet and AN2606. ST's open pin data on GitHub | Opened and read |
| microchip.com: MIC2779 | Opened and read |
| vishay.com: Si2302CDS | **Refused:** the connection closed. The Vishay parts were not checked |
| analog.com | **No answer.** No candidate here comes from them |
| STM32N657 datasheet, IEC 60601-1, IEC 62471 | Not opened. Nothing here rests on their text |

## 7. Questions for the Safety reviewer

Updated after the second pass (section 8). Ordered by hazard. The recommended answers are this reviewer's, not decisions. N numbers are the new findings in §8.3.

| # | Hazard | Question | Recommended answer |
|---|---|---|---|
| 1 | Shock or burn: an output stage or a late gate sticks on | Reopen the decision of 2026-09-25 for the five T1 outputs: sense each after its last switch, with a second feed cut? (S1) | Yes, version 2. If not, record version 1's gap as an accepted risk and write the ALARP justification still owed |
| 2 | Any output on during a test | Is a weak supply behind the outputs acceptable as a test method? (S2, N1, N2) | Not as drawn. The main switches cannot run on it. Ask for a test that is shown to work, and then judge its energy |
| 3 | Scalp burn: lost ground return | Is the ground diode enough? (S3, N4) | Only after a bench test at the worst diode drop, cold and hot. Ask for the fault to be reported, because it is otherwise hidden |
| 4 | Scalp burn: tile sensor reads cool | Is one sensor for both thermal layers acceptable? Is the tile fuse near 70 °C still required? (M10) | No to the first without another layer. Settle the fuse before choosing the second sensor |
| 5 | Scalp burn: a comparator loses its supply in mid-session | May this fault stay hidden until the next grant? (S9) | Yes, if the session length is bounded, because it needs a hot tile and a failed Class B throttle as well |
| 6 | Scalp burn: the safety processor hangs | Feed the joined `OT_OK` lines into the vault switch in hardware? | Yes. It is the only heat cut that would need no processor |
| 7 | Skin burn: bad contact passes, or a pad lifts in use | Is a current and voltage check during sessions required? (`OI-FMEA-05`) Which limits hold: 10 or 5 kΩ, and the pad minimum? (`OI-FMEA-14`) | Yes, before T1 release. The limits are for Safety and Clinical |
| 8 | Nasal burn | What are the temperature and light limits? (`OI-NASAL-02`) | Release stays blocked. Draw the circuit without a trip value |
| 9 | Eye exposure | May the eye-open sensor's 940 nm light run without a safety permit? (N8) Is a Class B check enough, and how fast must a lift stop the light? | Count that light in the exposure from the start, or gate it. State the time first |
| 10 | Eye exposure | May a shorted channel resistor stay hidden for the product's life? (M8) | No. Use two in series, and test them at the factory |
| 11 | Stimulation after the plug is pulled | What is the time limit? May stimulation run on a USB-A cable, and which processor enforces the answer? (S10, N9) | Set the limit from tDCS and light. No. State whether Class B may enforce it |
| 12 | Uncontrolled restart | Must every power-loss or main-processor stop be latched in hardware? (S5) | Yes. The proposed latch does it on paper |
| 13 | Protection that trips too often | How long may an output take to fall before the safety processor calls it a fault? (N3) | Derive it from the hazard, then size the capacitors and discharge to meet it |
| 14 | Current step on a sudden stop | Is an immediate tDCS cut without its ramp acceptable? (`OI-FMEA-15`) | Clinical must answer. Cutting is preferred to a collapsing rail |
| 15 | All protection lost together | Is over-voltage on the shared rail a single fault to be covered? (S11, N5) | Yes. The cut must hold off by itself until power is removed |
| 16 | Open bowls | Must an opening latch stop a session, and must each latch be seen to open? (`OI-TSHELL2-02`) | Yes to both |
| 17 | Split hub | May the USB stop depend on one switch? (S12) | No. The revised §13 sends the signal as well. Design the cable fully before choosing the layout |
| 18 | Loss of the Class C temperature inputs | May the five old inputs retire? (`OI-FMEA-06`) | Only after circuit 1 is verified and accepted. Version 2 cannot fit without this or a register |

## 8. Second pass

**Checked:** 2026-12-26, against the revised safety-circuits.md (second version). SC2 is that file. SC line numbers in sections 1 to 5 refer to the first version. The first-pass findings are unchanged.

**Status words:** **Closed** means closed on paper: the drawing and its fault rows are right. **Partly** means the direction is right and something named here is missing.

### 8.1 Result

| | Version 1 (keeps the 2026-09-25 decision) | Version 2 (needs it reopened) |
|---|---|---|
| To Safety for review | **Yes.** Its gaps are stated openly | **Yes,** with N1 to N3 shown as open |
| Into schematics | **In part.** Permit gates, stop latch, seat and nasal logic, latch loop and pin map can be drawn. Correct N3, N5, N6 and N7 first in the parts they touch. Write its self-test order (N10) | **Not yet.** The output senses and the weak test supply do not work as drawn (N1, N2). The rest is as version 1 |

No drawing should be released for layout until Safety has answered questions 1, 11, 13 and 15 in section 7.

### 8.2 First-pass findings rechecked

| # | Status | Evidence in the revision |
|---|---|---|
| S1 | V1 **open,** and stated as a gap. V2 **partly** | The sense point is after the last switch, which is the right place (SC2:216-219). The means of sensing fails: N1, N2. The false "remains" rows are gone (SC2:250-260) |
| S2 | V1 **partly.** V2 **partly** | `VAULT_FEED_RB` proves the vault off in both, and `SAFE_EN[n]` is held LOW (SC2:95, SC2:227). V1 senses nothing on the auxiliary feed and has no written order (N10). V2 depends on N1 and N2 |
| S3 | **Partly** | The diode points the right way, blocks in normal use, and also takes the enable pull-down to `PGND` (SC2:66-67). Levels are asserted, not shown: N4 |
| S4 | **Closed** for scale; new fault N6 | Reading = full scale × 10 kΩ ÷ (10 kΩ + contact), which inverts exactly to IMP:126. Zero gives open and full scale gives 0 Ω, both refused. The gain and the leg need tolerances |
| S5 | **Closed** | The clear acts regardless of the clock (SN74LVC1G74 DS). Only an edge of `STOP_ARM`, from the safety processor, sets it. The main processor can only clear permits. At power-up `MAIN_STOPPED` holds it clear. Class C firmware must still be written |
| S6 | **Closed** | Separate sensor supply, seat known before the permit (SC2:317-329). Side effect: N8 |
| S7 | **Closed** | 470 kΩ to 3.3 V moves the node by about 11 mV, or 0.6 °C at 62 °C (recalculated). Mux leakage stays to be checked |
| S8 | **Closed** for the permit; new neighbours in N7 | Lines moved apart, and steps 2 and 5 make them differ. EL:99, EL:103 and nets.csv carry the same swap. The tile socket's `ALERT#` is another connector and is not affected. SHELL2 §5.2 still shows the old order, as stated |
| S9 | **Partly,** and acceptable to put to Safety | `PWR_FAIL#` is now driven HIGH. Its part, TPS3895, is also "undefined" below 0.8 V, but with no supply it has nothing to drive HIGH with (inference). Every comparator is tested before each grant (steps 3 and 5). A loss during a session stays hidden until the next grant |
| S10 | **Closed** for C to C. **Open** for A to C | The hub's pull-down lowers CC when either end is unplugged. With an A to C cable CC follows `VBUS`, so a leaking switch can hold it up. SC2:157 says so |
| S11 | **Partly** | An independent reference ahead of the converter is right. The cut does not latch as claimed, and the clamp is not sized: N5 |
| S12 | **Closed** as a direction | `USB_OK` crosses the cable, and either path stops the output. The cable has a fault table (SC2 §13) |
| M1 | **Closed** | Schmitt buffer before the gate |
| M2 | **Closed** | `STOPPED` and `PWR_BAD` are pulled HIGH, and the feeds stay off |
| M3 | **Closed** | Clamps drawn; 0.5 V part in one path |
| M4 | **Partly** | Open-drain inverter with pull-down. The main processor's pin data is still unread, and SC2 says so |
| M5 | **Closed** | Test steps 2 and 3 |
| M6 | **Closed** | Recorded only while the permit is HIGH and no stop is latched |
| M7 | **Closed** | Pull-up at the inverter and a start-up delay |
| M8 | **Closed** as a claim | Withdrawn. The hidden short goes to Safety |
| M9 | **Closed** | Row changed to Test |
| M10 | **Closed** | Right that the 85 °C cutoff is the safety processor's own chip (FMEA §3.4 description). HEXTILE:282 counts it in the tile's junction chain, which looks wrong and should go to `OI-FMEA-06` |
| M11 | **Closed** | Stated as part of the proposal |
| M12 | **Partly** | Listed as an action. No firmware does it yet. The output senses moved off PA8 |
| M13 | **Partly** | Listed as a factory action, not done |
| M14 | **Partly** | The table exists. Most entries are missing, so no path can be compared with 50 ms |

**Q1 to Q4:** all four are answered in the revision. **Limits:** none was changed by the revision. The limits it names still match their sources.

### 8.3 New faults brought in by the fixes

**Safe direction** means the fault stops or refuses sessions wrongly. It is still serious, because the circuit would not work and the pressure would be to weaken the check.

| # | Weight | Applies to | Finding | Correction |
|---|---|---|---|---|
| N1 | **Serious** | V2 | **The senses must read two very different voltages.** `OUT_x` and `AUX_FEED_RB` reach the processor through a series resistor only. The auxiliary voltage is not stated, and the candidate switch allows 18 V. The processor's pins allow at most 5.5 V. A divider that makes the real feed safe makes the 3 V test level read LOW, so step 2 fails or a dead sense passes | Use a comparator or a clamped input for each sense, and state its threshold against both supplies. nets.csv says the vault read-back is "divided and clamped"; the drawing does not |
| N2 | **Serious,** safe direction | V2 | **The weak test supply cannot run the output switches.** It gives at most 0.1 mA. TPS22810 needs 2.7 V and draws 49 µA typical, 70 µA maximum, once on. Through 33 kΩ that leaves about 1.7 V typical (calculated). TPS2553 draws 100 to 120 µA typical, as much as or more than the supply can give. The auxiliary switch's output discharge, if fitted, pulls the rail lower still. The test would refuse every session | Test each permit by a separate read-back, or give the test supply a current limit that the switches can live on, and have Safety judge the energy. Add a diode, so that the real feed cannot drive back into the 3.3 V rail |
| N3 | **Serious,** mostly safe direction | V1 vault; V2 all | **A normal stop looks like a stuck switch.** A sense after the switch stays HIGH until the capacitors empty. "Two reads in a row" is two firmware loops. A fault that needs a power cycle could then follow every ordinary stop. A long wait added to hide this would delay the real cut | Set one time limit from the hazard, discharge each output actively within it, and start the two reads after it |
| N4 | **Serious** | Both | **The ground diode's levels are close (calculated from typical figures).** With `DGND` open, the board's LOW arrives at the hub near 0.5 to 0.85 V. The processor's LOW limit is 0.99 V at 3.3 V. Hub LOW signals reach the board about 0.3 to 0.5 V below its ground, where the processor's limit is −0.3 V and the logic gates' is −0.5 V. The board also loses that much supply. The 24 V load switch is not chosen, so its off level is unknown. The fault is hidden, and Class B reports it | Fix the board's 3.3 V current, choose the diode for it, and show both directions of every signal. Add series resistors. Rate the diode for 24 V in reverse. Let the hub measure the offset |
| N5 | **Serious** | Both | **The over-voltage cut does not latch.** TPS2660 latches off for over-current. Its over-voltage input turns it back on by itself about 0.2 ms after the voltage falls. A converter that has failed high would then pulse the rail again and again. It also needs 4.2 V, and nobody has shown how the 3.3 V rail runs from the store, whose voltage in SC2's example is 2.7 V. Saving state after an unplug, and the after-unplug check, both need that | Add a real latch, on the input side, that only removal of power clears. Draw the store's path to the 3.3 V converter. If it goes round the eFuse, it goes round the protection too |
| N6 | **Serious,** safe direction | Both | **The contact circuit has no detector.** Amplifier, filter and ADC are drawn. A balanced 1 kHz signal averages to zero after a filter, which reads as open. The firmware takes one conversion, not timed to the signal. Every contact would be refused, or read at random without the filter | Add a synchronous detector or a peak hold with a defined scale. Otherwise Class C sampling must change, and "no Class C arithmetic changes" no longer holds |
| N7 | Minor | Both | **The new neighbours of `OT_OK[n]` are only half tested.** It now sits between `SYNC` and `SAFE_EN[n]`. During a session `SAFE_EN[n]` is HIGH, so a short hides a hot board. The test finds that only if the neighbour wins the fight between two drivers. `SYNC` has no stated level in the test. `ALERT#`, pulled up, now sits beside the permit | Put a series resistor in the `OT_OK[n]` driver, so the neighbour always wins. Hold `SYNC` HIGH in the steps that expect LOW. Make the permit's pull-down stronger than the `ALERT#` pull-up |
| N8 | Minor | Both | The eye-open sensor is now powered at all times, so its 940 nm light has no safety gate and can run on a lifted goggle | Count it in the exposure, or gate its light separately |
| N9 | Minor | Both | Refusing sessions without a PD contract closes the USB-A gap only through the PD controller and Class B software | Say who enforces it, and whether Safety accepts that |
| N10 | Minor | V1; V2 goggles | Version 1 has no self-test order. In version 2, `OUT_GOG` sits after the seat switch, so step 2 can pass only with the goggles lowered, while §6 tests them raised. It cannot pass with no goggles fitted | Write version 1's order. Split the goggle test into raised and lowered steps |
| N11 | Minor | Both | `IMP_CONN` and `IMP_CAL` give four states for five jobs: electrodes, open, two test resistors, and a choice of channel. No decoder is drawn. The isolated switches need 4.5 V or more, and no such rail is listed | Draw the decoder and the supply |
| N12 | Minor | Both | `MAIN_STOPPED` and `CABLE_LOST` reach the permits only through the latch. A latch stuck at "run" loses both. The start test finds it, and the 1.5 s watchdog remains | Accept, and state it in the hidden-fault list, or add a second path |

### 8.4 Pins recounted

Counted again from the table in SC2 §10. The part has 60 pins; 34 and reset are used, so 25 are free.

| | Version 1 | Version 2 |
|---|---|---|
| Added | 8 + 3 + 1 + 2 + 1 + 2 + 2 = **19** | 19 + 2 + 5 = **26** |
| Left, old temperature inputs kept | **6** | **−1** |
| Left, the five retired | **11** | **4:** PB10, PB11, PC14, PC15 |

- **SC2's counts are right, and no pin is used twice in version 2.**
- **Version 1 as listed uses PA1 and PA3, which the old temperature inputs still hold.** SC2's footnote moves the two signals to PC14 and PA15. nets.csv shows both uses and does not carry the footnote.
- **T2 is three short,** as SC2 says. The shift register fits with none spare, and needs its own failure analysis.
- **N1 to N12 need no more pins,** unless the permits are read back separately (N2). That takes five, and version 2 has four.

### 8.5 The swap and the board areas elsewhere

EL, nets.csv and board-envelopes.md agree with SC2 on the swap and on the added parts. Boards are 51 to 54 % full against a limit of 55 %, so the additions in N4 and N7 have almost no room. The hub's new parts have no area in board-envelopes.md, which says so.

### 8.6 Opened for the second pass

| Source | Result |
|---|---|
| ti.com: TPS2660, TPSI2072-Q1, TPS3895, SN74LVC1G74, TPS25730 | Downloaded, and the parts used above were read |
| ti.com: TPS22810, TPS2553; st.com: STM32G071 | Read again for supply current, minimum supply and input levels |
| vishay.com, analog.com | **Refused or no answer** on both tries. The SS14 figure of 0.50 V at 1 A is SC2's and was not checked |
| USB-C standard, STM32N657 datasheet, IEC 60601-1, IEC 62471 | Not opened. The CC behaviour in S10 is this reviewer's knowledge |
