# Safety circuits, T1 (Home)

**Status:** Proposal for Safety's review, third version, 2026-12-26. Not a controlled document. Nothing here is built, simulated or measured.

**Basis:** Decisions G2-1 to G2-3 and G2-11 in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8, and findings S-1 to S-14 in [electrical.md](electrical.md) §24.

**Reviewed by:** [H-safety-circuits.md](../review/H-safety-circuits.md), 12 serious and 14 minor findings. §16 says what each one changed.

**Layout assumed:** one shell, 34 sockets on seven controller boards, and electronics split between a head board and an off-head board ([split-architecture.md](split-architecture.md)). The safety processor, the cut-off and every enable are on the head board. "Hub" below means the head board. What the split changed is marked **Split** in each section; those changes have not been reviewed either.

**Parts:** rows `S-…` and `G-HALL` in [electronic-candidates.md](../parts/electronic-candidates.md) §10 and §11.

**Safety must review every circuit here. This file recommends and does not decide.** It changes no limit, removes no control, and closes no open item. Where a trip point is needed, it names the documents that hold one and leaves the choice open.

## 1. Results

| # | Circuit | Recommended | Single faults that still defeat it |
|---|---|---|---|
| 1 | Over-temperature, per board | Two comparators on each tile sensor, one "all well" line per board, each comparator tested before every grant | A sensor that reads wrongly cool, because it is loose from its plate |
| 2 | USB-C or the head cable pulled out | Two supervisors on the head's 24 V and a power-present tone from the off-head unit, held in a latch that only the safety processor clears | None found that leaves all three paths reading "present". The gate behind the tone runs partly on the PD controller's own firmware |
| 3 | The nine other enables | Three-input NOR buffer. If the 2026-09-25 decision is reopened: a sense after the last switch of each output, and a second supply cut | An output that is wrong **while it is allowed on** |
| 4 | Contact check | Isolated switches, a reference resistor read the way the firmware expects, two test resistors | A pad that lifts in use; a short of a few ohms between the pads |
| 5 | Goggles | Sensors on their own small supply, seat proved before any light, current limit per side and per channel | A stray magnet holding a seat sensor; a wrong eye-open reading |
| 6 | Nasal temperature | One sensor in each tip, comparators in series with the light supply, supply sensed after the switch | A sensor loose from the tip |
| 7 | Main-processor reset | The same latch drops the permits and clears the converters | None found for a reset. A hang takes up to 1.5 s, as today |
| 8 | Latches | **Not needed with one shell,** if Safety agrees. The loop and its two pins stay reserved | – |

§12 gives the full list, with common causes.

**Counts:** each tail has 14 conductors, and the flex from the wiring node to the head board has 68 (§11).

**Pins:** the full T1 proposal needs 26 more pins, and 25 are free. **Recommend** retiring the five cranial temperature inputs that have no source. T1 then fits the 64-pin part with four pins left. T2 does not fit without a further step (§10).

### Rules used in all eight

1. **HIGH means "well" and needs power.** Lost supply, open wire and short to ground then read as a fault. The receiver has a pull-down. The stop signals are the other way round: HIGH means stop, and a pull-up at the receiver makes an open wire mean stop.
2. **A short to 3.3 V reads as "well", so each line has a test that must make it go LOW.** The test runs before every grant or at every plug-in.
3. **One rail** feeds the safety processor, its pull-ups, the buffers and the hub comparators. §9 protects that rail against over-voltage.
4. **Hardware cuts and the processor reports.** Where a cut can be made without software, it is, and the safety processor still sees it.
5. **A stop is latched in hardware.** Power or a processor that comes back never restores a permit.
6. **Nothing is tested with energy behind it.** Both feeds are proved off before any permit is raised.
7. **Every output is sensed after its last switch,** if the decision in §4 is reopened.

In the fault tables, **Safe** means stimulation is off or refused. **Test** means that a self-test finds it, so it can stay hidden until the next one. **Gap** means that nothing here finds it.

## 2. Over-temperature signal, one per controller board

**Hazard:** a burn on the scalp. The limit is 42 °C at the skin (IEC 60601-1, `CLAUDE.md` §3 and §4.2).

**Requirement source:** G2-3, `OI-FMEA-06`, and finding S-5: the safety processor expects cranial temperatures that no wire carries.

```
V3V3 -- resistor --+-- tile sensor (NTC) -- DGND                    one per socket position, 8 a board
                   |
                   +-- 470 kΩ class resistor --> mux --> buffer amplifier --> cluster processor   (Class B throttle)
                   +-- 1 kΩ class resistor --> transistor to DGND   test pull, can only make the tile look hotter
                   +-- comparator A: hotter than the trip point ----+
                   +-- comparator B: open, or no sensor ------------+-- open-drain, joined, pull-up to V3V3
                                                                    |
trip divider (from V3V3) <-- test switch, on when PERMIT is LOW     |
                                 lowers both trip points together   |
                             buffer, output off when unpowered <----+
                                      |
                                  OT_OK[n] -- tail -- rear connector -- pull-down -- safety processor

DGND --|>|-- PGND    Schottky diode on every board: holds the board's ground down if its DGND wire opens
load-switch enable: pull-down to PGND, the switch's own ground
```

- **`OT_OK[n]` is HIGH** only when the board has power and every sensor is in range. A hot tile, a shorted sensor or an open sensor pulls it LOW. The safety processor then withdraws the cranial permit and the vault feed.
- **It records which board tripped at the first edge, and only while the permit reads HIGH and no stop is latched.** Otherwise every power loss would be logged as eight hot boards.
- **The cluster processor cannot cool the reading.** With a 470 kΩ class resistor in its tap, a pin stuck at 3.3 V moves a 62 °C reading by about 11 mV, or 0.6 °C (calculated: 10 kΩ, B 3950 sensor and 10 kΩ resistor). Pulled the other way, the tile looks hotter. The buffer amplifier keeps the Class B reading usable behind that resistor. The leakage of the mux then matters and must be checked.
- **An open `DGND` wire cannot lift the board's ground.** The board's current then returns through the diode into `PGND`. The ground sits about one diode drop high, so an enable input still reads LOW and `OT_OK[n]` LOW still reads LOW at the hub. **This must be shown on the bench** with the worst diode drop and the lowest input threshold. In normal use the diode does not conduct, so the grounds still join only at the hub.
- **No separate reference is needed.** The sensor and the trip divider hang on the same 3.3 V.
- **The trip point is Safety's.** Documents differ: 62 °C cutoff in `np_safety_config.h`, and 62 °C throttle with 65 °C cutoff in `NP-HW-HEXTILE-001` and `NP-FMEA-001`. The present 55 °C re-arm level needs hysteresis on the board, or a wait in firmware. Neither is changed here.
- **The trip point must hold with the tile lit at its highest allowed power.** The heat post and the graphite film are part of this chain: without the film the hottest face rises by about 11.7 °C ([thermal.md](../checks/thermal/thermal.md), calculated).
- **Accuracy (inference):** the signal moves about 18 mV per °C near 62 °C. The comparators' worst offsets, 8 and 10 mV, are about 0.5 °C. A ±3 % tolerance on B adds more than 1 °C, and the Class B tap adds up to 0.6 °C. The trip point must allow for all three.

**Two other layers are named in the documents.** The 85 °C cutoff in `NP-FMEA-001` is the safety processor's own chip temperature, so it does not see a tile. The thermal fuse near 70 °C belongs to the "zone module", the part before today's tile. **No tile circuit seen here has one.** Safety should say whether it is still required.

### One line for each board, or one shared line?

| Question | Per board (recommended) | Shared, open-drain, LOW means hot | Shared, loop in series through all boards |
|---|---|---|---|
| Open wire to one board | Reads as a fault | **Reads as well. Unsafe** | Reads as a fault |
| Board without power | Fault | **Reads as well** | Fault |
| Which board | Known | Hidden | Hidden |
| One board stuck at "well" | Found by the test | Hidden behind the others | Hidden |
| Safety-processor pins | 8 | 1 | 1 or 2 |
| Rear contacts | 8 | 1 | 2 |

**Alternative circuit:** a factory-set temperature switch on each board. It is smaller, but it measures the board and not the tiles.

### Self-test, before each cranial grant

`SAFE_EN[n]` is LOW on every board throughout, and the vault feed has first been proved off (§4).

| Step | Permit | Test pulls | `OT_OK[n]` must be | Proves |
|---|---|---|---|---|
| 1 | LOW | None | LOW | Line not stuck HIGH |
| 2 | LOW | All eight on | **HIGH** | Line and permit are not shorted together: they now differ |
| 3 | LOW | Released one at a time | LOW each time | Each comparator B |
| 4 | HIGH | None | HIGH | Sensors in range; test switch lets go |
| 5 | HIGH | On, one at a time | **LOW** each time | Each comparator A, and again that the two lines differ |

- In steps 1 to 3 the lowered trip points put every normal reading in "open", and a pulled one in the window. With the values above a pulled node sits at 8 % of 3.3 V, between lowered points near 4 % and 19 % (calculated).
- The cluster processor works the test pulls. That is Class B help, but wrong help gives a wrong answer and no grant.
- The vault feed rises only after step 5. This order agrees with HUB-REQ-C07 (c) and (d).

**Blanking plugs and unused positions** need a fixed resistor in place of the sensor, or the board trips. The plug insert then needs more than its present two pads (`OI-SHELL2-15`).

| Fault | Result |
|---|---|
| Lost 3.3 V on the board | Buffer off, pull-down reads LOW. Safe |
| Open `OT_OK` wire, or shorted to ground | LOW. Safe |
| `OT_OK` shorted to 3.3 V | **Test,** step 1 |
| `OT_OK` shorted to the permit | **Test,** steps 2 and 5. The pinout also keeps them apart (§11) |
| `DGND` wire open | The diode holds the ground. Both signals still read correctly, so the fault is hidden. The cluster processor can measure and report the offset, Class B |
| `DGND` wire open **and** the diode open | Two faults. May turn the board on and read well |
| Sensor open or shorted | LOW. Safe |
| Comparator stuck, or its output joint open | One tile loses this layer; its Class B throttle remains. **Test,** steps 3 and 5 |
| Comparator package loses its supply pin | Four comparators release and read "well". **Test,** steps 3 and 5 |
| Cluster processor pin stuck HIGH or LOW | At most 0.6 °C cooler, or reads hot |
| Test switch or a test pull stuck on | The board trips. Safe |
| Sensor in range but wrong, for example loose from its plate | **Gap.** The Class B throttle uses the same sensor, so both fail together |
| Safety processor resets | Permits off. Safe |

**Why the comparators stay open-drain.** The review prefers outputs that are LOW without power. The push-pull version, TLV7034, does hold LOW below its minimum supply. With its supply pin open it cannot promise that. Sixteen such outputs also need two more eight-input gates on each board. The test finds the fault before the next grant instead.

**Pins:** eight inputs, which replace the job of the five old temperature inputs (`OI-FMEA-06`).

## 3. USB-C power loss, latched stop and store discharge

**Hazard:** stimulation runs on from the 22 F store after the wearer pulls the cable, then ends as the rails sag in no set order (RISK-PWRSRC-01 in `NP-PWRSRC-001`). The cable pull is the accepted stop when the app link is down.

**Requirement source:** G2-2 and `OI-PWRSRC-11`. `NP-PWRSRC-001` §16 asks for a **latched** input and a passive discharge (RISK-PWRSRC-07).

**Split, 2026-12-26. This replaces the USB-side sensing in the diagram and text below; the latch, the gates and the rules do not change.**

| In the diagram | With the split |
|---|---|
| Both supervisors on `VBUS` | Both on `V24_HEAD`, the 24 V that arrives by the cable |
| `CABLE_LOST` from the CC comparators | `USB_OK`, a tone made off the head only while `VBUS`, the cable, the PD contract and the unit's temperature are all good. A detector on the head reads "no edges" as a stop, so a stuck, open or shorted line stops |
| Trip point between the lowest 5 V contract and the 3.3 V rail's limit | Between the lowest 24 V in normal use, cable drop included, and the level where the head's converters start to fall. Neither edge is measured |
| Store, blocking switch and discharge | On the off-head board. The store cannot feed the head once the tone has stopped the outputs, because the latch holds |
| USB-A cable gap | Closed in hardware, as proposed: no PD contract, no tone, no permit |

```
USB-C VBUS --+-- bleed --+-- divider, clamp --> supervisor 1 --> PWR_BAD (HIGH = lost) --+--> every permit buffer, directly
             |           |                                                               |
             |           +-- divider, clamp --> supervisor 2 --> PWR_FAIL# --> both processors
             |                                                                           |
CC1, CC2 ----|-- filter --> comparators --> CABLE_LOST (HIGH = no cable) ----------------+
             |                                                                           +--> 3-input NOR --> clear --> STOP LATCH
main processor stops --> MAIN_STOPPED (§8) ----------------------------------------------+                                |
                                                             STOP_ARM, one rising edge from the safety processor --> set  |
                                                                                                                          |
             +--> reverse-blocking input switch --> hub rails --> charger --> store          STOPPED (HIGH = stopped) <---+
                                                                                |                |--> every permit buffer
                                              passive bleed resistor, always on +                +--> safety processor
                                              resistor and MOSFET, held off while VBUS is present
```

- **The latch is a flip-flop whose clear input always wins.** Any stop clears it at once. It lets permits through again only on a rising edge of `STOP_ARM`, and only while no stop is present. A line held HIGH cannot re-arm it.
- **The safety processor re-arms only after it has withdrawn every enable,** recorded the event, and seen a new deliberate start. This is the "deliberate re-enable path" of `NP-PWRSRC-001` §16.
- **`PWR_BAD` also goes to every permit buffer directly,** so that a stuck latch does not lose the power-loss stop.
- **`CABLE_LOST` does not depend on `VBUS`.** A USB-C source holds one CC line up, and the hub's own resistor pulls it down when the cable goes. If the blocking switch leaks and the store holds `VBUS` up, this still sees the cable leave. The threshold and filter must come from the USB-C standard, which was not opened. PD messages use the same line and must not trip it.
- **Its limit:** a USB-A to C cable feeds the CC line from `VBUS` inside the cable. Pulled at its far end, with a leaking switch, it can still look present. Refusing stimulation on such cables is a product question, because `CLAUDE.md` §2.2 promises that any **PD** charger works, and an A-type cable carries no PD.
- **The first choice for the processor path is now TPS3895.** Its output is driven HIGH only when power is good. TPS3890's open-drain output is undefined without power, and could then read "well".
- **Both inputs are clamped.** At 20 V, a divider that trips near 4.2 V puts about 5.9 V on the MIC2779, whose recommended limit is 6.0 V. TPS3895 works at 0.5 V, so it sees about 2.4 V.
- **The trip point must sit below the lowest valid 5 V contract and above the level where the 3.3 V rail starts to fall.** No document gives either edge.
- **Discharging the store is not the stop.** The outputs are already off. The discharge must not start until the processors have saved their state.
- **The passive bleed is a compromise.** With 22 F, a time constant of 10 minutes needs about 27 Ω, which wastes about 0.27 W at 2.7 V all the time (calculated). The switched path does the real work: 1 Ω gives 22 s, and 7.3 W at the first instant. The store's voltage is not stated, so no value can be fixed.
- **tDCS normally ramps down over 30 s.** An immediate cut does not. G2-2 says immediate; Clinical should confirm (`OI-FMEA-15`).

**Alternative:** the USB-C controller's own "connection present" output in place of the CC comparators. TPS25730 has such a pin. It saves parts, but that chip runs its own firmware.

| Fault | Result |
|---|---|
| Lost hub 3.3 V | Buffers, permits and processors are all off. Safe |
| Short sag that trips one supervisor only | The latch holds the stop, and the safety processor sees `STOPPED`. Safe |
| Divider open at the top | Reads as lost. Safe |
| Divider open at the bottom | That path reads "present". The clamp protects the part. The other two paths still act. **Test** |
| `PWR_FAIL#` wire open, or its supervisor unpowered | Pull-down reads as lost. Safe |
| `PWR_BAD`, `CABLE_LOST` or `STOPPED` wire open | Pull-up reads as stop. Safe |
| Any one of the three stuck at "present" | The other two act. **Test** at each plug-in |
| Latch stuck at "run" | `PWR_BAD` still acts on every buffer, but does not hold. The safety processor's own latch takes over. **Test** |
| Safety processor hung or in reset | The hardware stop acts. Safe |
| **Blocking switch leaks backwards** | `CABLE_LOST` acts with a C to C cable. **Gap** with an A to C cable |

**Self-test:** every plug-in is a cold start, so the safety processor must read `STOPPED` first and all sources clear afterwards, then arm the latch and see it change. After an unplug, it checks that all three sources reported, while the store still holds it up.

**Pins:** `PWR_FAIL#` and `STOPPED` as inputs, `STOP_ARM` as an output.

## 4. The nine non-cranial enables

**Hazard:** an output stays on after the safety processor has withdrawn it: shock or burn from the stimulators, light into the eye, heat in the nose.

**Requirement source:** `CLAUDE.md` §4.2, findings S-1 and S-2, `OI-SWCI-27`, `OI-HUB-C23`.

### Part A: the permit gate, within today's decisions

```
              pull-up                    pull-up
x_EN# (LOW enables) --+-- Schmitt buffer --+--+
STOPPED (§3, pull-up) ------------------------+-- 3-input NOR --> x_PERMIT --> supply switch of that output (pull-down)
PWR_BAD (§3, pull-up) ------------------------+
```

- **`x_PERMIT` is HIGH only when all three inputs are driven LOW.** An open input is pulled HIGH, so it means off. The main processor and the power monitor can only take a permit away.
- **The Schmitt buffer is needed.** The pull-up edge takes about 1 µs (10 kΩ and 100 pF), and the NOR gate allows at most 10 ns per volt.
- **Each permit breaks the supply of its output, not a command.** A stuck amplifier or driver then dies with its permit.
- **The cranial permit uses the same gate.** This is part of the proposal: with a plain inverter, the largest load would have no hardware stop on power loss. It meets HUB-REQ-C06, which asks for an inverting buffer that is off when unpowered.
- **`BES_PERMIT` and `TDCS_PERMIT` both HIGH must drive nothing:** an exclusive-OR gate works the supply switch of the shared source.
- **T2 lines** keep their pull-ups on T1. Their buffers stay unfitted and their receivers do not exist.
- **At power-up** the gate can see three LOW inputs until the pull-ups charge. Both feeds are off then and stay off until every permit reads LOW, or in Part A alone, until the pull-ups have settled.

### Part B: a request to reopen the decision of 2026-09-25

**Still undecided, 2026-12-26.** Both versions are kept, with separate pins.

**What was decided.** The principal required a read-back on the **cranial permit only**, with an independent actuator, `VAULT_FEED_EN` (HUB-REQ-C07). Read-back on all ten enables was considered and not taken; one recorded drawback was that it forces a larger package. The other nine stay at the risk level accepted then, and their written justification is still owed (`NP-FMEA-001` §4).

**What has changed.** G2-1 has chosen the 64-pin part. The review also shows that switches after the permit can stick without anything seeing it.

**What is asked.** Sense the five T1 outputs, and add a second cut for them. This is not the option that was turned down: it senses the supply **after the last switch** and not the permit, so it sees the permit gate, the logic after it and the switch together.

```
hub supply --> AUX feed switch (AUX_FEED_EN, pull-down) --+--> output switches --> pads source, ear-clip source, goggle L, goggle R, nasal light
     test supply: 330 Ω and a diode from 3.3 V, only while AUX is off +   |
                                                          |          +--> series resistor --> OUT_x --> safety processor, one each
                                                          +--> AUX_FEED_RB --> safety processor
24 V --> vault feed switch (VAULT_FEED_EN) ---------------+--> VAULT_FEED_RB --> safety processor
```

- **The rule is the same as for the cranial line.** If an output or a feed reads on while it is commanded off, on two reads in a row, the safety processor cuts that feed, latches a fault, withholds every grant and needs a power cycle.
- **An output that reads off while it is granted** is withdrawn and recorded, so that it cannot come back by itself. For the cranial line HUB-REQ-C07 (d) stays as it is: report, and do not cut.
- **`AUX_FEED_EN` is LOW whenever none of the five is granted. `VAULT_FEED_EN` is LOW whenever the cranial line is not granted,** in both versions. A load switch stuck on at a controller board, which nothing at the hub can see, then goes dark when the permit is withdrawn. HUB-REQ-C07 does not ask for this; it adds to it.
- **The test supply lets the switches be tested with little energy.** The first value, 33 kΩ, could not hold the rail up through five switches (review N2). It is now 330 Ω and a diode from 3.3 V, connected only while `AUX_FEED_EN` is LOW. It gives at most 10 mA into a dead short (calculated) and leaves the AUX rail near 2.75 V. **Safety must judge whether 3 V and 10 mA behind an output is harmless in every source:** it could light a red LED faintly.
- **The AUX feed is a fixed 5 V** (review N1). Each sense has a 1:1 divider and a comparator that trips at 1.0 V: the real feed reads 2.5 V, the test level about 1.4 V, off reads 0 V (calculated). The schematic must show that a sense still reads HIGH through each load. If it does not, the test needs a separate permit read-back.
- **A normal stop must not look like a stuck switch** (review N3). Each switched output gets an active discharge, so that it is under the sense level before the second read.
- **The vault feed read-back is new even if Part B is refused.** Without it, a shorted vault switch silently removes the cut that HUB-REQ-C07 requires.

### The two versions

| | Version 1: keeps the 2026-09-25 decision | Version 2: Part B accepted (recommended) |
|---|---|---|
| Permit gates, latch, supply switches | Yes | Yes |
| Cranial read-back, vault cut, vault feed read-back | Yes | Yes |
| Sense on the five other outputs | No | Yes |
| Second cut on the five | No | Yes |
| A stuck gate or switch on one of the five | **Gap.** The output stays on after withdrawal, and nothing reports it | Cut after two reads |
| Pins added | 19 | 26 |
| Fits the 64-pin part without other changes | Yes, six left | No, one short (§10) |

### Self-test order, version 2

1. All enables withdrawn, both feeds off: both feed read-backs, all five outputs and the cranial read-back must be LOW. On the weak supply, an output switch that is stuck on already shows here.
2. Raise one permit at a time, feeds still off: only its own output may read HIGH. This also finds shorts between lines and a dead sense.
3. Run the tests in §2, §5, §6 and §7.
4. Permits all LOW again. Raise each feed for a short time, with every `SAFE_EN[n]` LOW: its read-back must follow and fall again, and no output may appear.

No step puts real supply behind an output that has not first been shown to be off. The exception is a load switch on a controller board: if it is stuck on, step 4 powers that board's tiles, whose own drivers are Class B. Safety should set the longest pulse.

| Fault | Version 1 | Version 2 |
|---|---|---|
| Lost 3.3 V, open `x_EN#`, open permit wire, safety processor reset | Safe | Safe |
| Pull-up open, `x_EN#` or permit shorted to "on", gate stuck | **Gap** | Cut after two reads |
| Exclusive-OR gate, nasal AND gate or an output switch stuck on | **Gap** | Cut after two reads |
| AUX switch shorted | Not fitted | Seen; every grant refused. The five permits still work |
| Vault switch shorted | Seen; every grant refused | Same |
| Load switch on a controller board stuck on | The vault feed falls with the grant. Safe after withdrawal, but `SAFE_EN[n]` no longer works on that board | Same |
| Sense wire open, or stuck LOW | Not fitted | Hides a stuck output. **Test,** step 2 |
| Sense wire stuck HIGH | Not fitted | Cut. Safe |
| Output stage wrong while granted: too much current, or steady current in a balanced mode | **Gap** | **Gap** until the check during sessions in §5 |
| Safety processor hangs | Pins hold until its watchdog, 1 s nominal | Same |

**Vibration** has no safety line, and none is drawn here. A pin is reserved for it in §10. `OI-HLIM-15` should close before the pin map freezes.

## 5. Contact check for the pads and the ear clip

**Hazard:** current through a poor or partial contact burns the skin, or a stimulator voltage reaches the safety processor and damages the part that owns every enable.

**Requirement source:** `CLAUDE.md` §4.2 (contact confirmation), `OI-SWCI-34` (no front end specified), finding S-12, `OI-FMEA-05` (no check during a session).

```
IMP_EXC, 1 kHz --> capacitor --> resistor R1 --+
                                               +-- isolated switch --> electrode A
                                                                       skin
Rref -- 0 V <-------------- resistor R2 -------+-- isolated switch --> electrode B
 |                                    R1 + switches + R2 + Rref = 10 kΩ, the firmware's reference leg
 +-- clamps --> amplifier, gain 10 kΩ ÷ Rref --> detector --> filter --> safety-processor ADC, one channel each: ear clip, tDCS, BES

IMP_CAL --> connects a test resistor inside the window, then one just above the limit, in place of the electrodes
```

- **The scale matches the firmware as it stands.** `np_hal_impedance.c` computes contact = 10 kΩ × (full scale − reading) ÷ reading. The amplifier now reads the voltage across the **reference** resistor, so a good contact reads high and an open one reads zero. The first version read across the electrodes, which reversed this: a bad 15 kΩ contact could have passed as about 3.3 kΩ.
- **A detector is needed** (review N6). The excitation is a 1 kHz square wave, and a filter alone would average it to a fixed level whatever the contact. A two-way analog switch driven by `IMP_EXC` turns it into a steady voltage equal to its height, and the firmware's formula then holds. A poor contact that shifts the phase reads lower, which refuses it. Settling time, tolerance and a simulation are owed.
- **The protection resistors count as part of the 10 kΩ,** and the gain makes up for them. The reading is then full scale × 10 kΩ ÷ (10 kΩ + contact), which is the firmware's formula. No Class C arithmetic changes. The reference leg is uncalibrated today, and stays so until measured.
- **Zero reads as open and is refused. Full scale reads as 0 Ω and is refused.** Both already work that way in the code.
- **Excitation that is too strong would make a bad contact look good.** The test resistor just above the limit catches it: it must be refused.
- **The switch is now an isolated solid-state one, TPSI2072-Q1:** 600 V, two channels, off without its supply, with 3750 V RMS isolation to its control side. It also covers the inferred 200 V ear-clip case, which the two earlier parts did not. It needs 4.5 to 20 V: the head's 5 V, taken ahead of the AUX switch. Its on-resistance, 65 Ω, falls inside the 10 kΩ. Two or three are needed: the pads share one electrode pair, and the ear clip has one or two.
- **The switch is off while the stimulator is on,** unless the check below is adopted.
- **The test current must be charge-balanced and inside the patient-current limits of IEC 60601-1.** That standard was not opened, so no figure is given.
- **Patient isolation is undecided** (`OI-PWRSRC-10`). If the stimulators are isolated, this front end sits on the patient side.
- **During a session** (recommended, needed for `OI-FMEA-05`): measure the electrode voltage and the delivered current with the stimulator's own waveform, and stop when they do not match the command. This also covers the last gap in §4. A fixed current limit in each source, just above its maximum, is the hardware part of the same protection.
- **The limits stay as they are:** 10 kΩ, and minimums of 500 Ω for the ear clip and 1 Ω for the pads. The 5 kΩ in the ear-clip requirement disagrees (S-9). Safety must settle which holds.

**Alternative:** a body-impedance chip such as AFE4300. It talks over a digital link, which the safety processor must then trust. It is not in the candidate file.

| Fault | Result |
|---|---|
| Lost supply, amplifier at 0 V, electrode wire open | Reads as open. Refused. Safe |
| Switch stuck off, R1 or R2 open | Reads as open. Safe |
| Reference resistor open, or the amplifier at its rail | Reads 0 Ω. Refused. Safe |
| Leads shorted together | Near 0 Ω. The ear clip refuses it. **Gap for the pads:** a few ohms cannot be told from the 1 Ω minimum with 12 bits (`OI-FMEA-14`) |
| Excitation too strong, gain too high, or a stuck believable value | **Test:** one resistor must pass and the other must be refused |
| Isolated switch stuck on | The resistors and clamps still protect. **Test:** with the switch off, it must read open |
| Safety processor resets | Switches off by their pull-downs, enables off. Safe |
| Pad lifts after the check | **Gap** until the check during sessions exists |

**Self-test, before every contact check:** the two test resistors, then switch-off.

**Pins:** the three T1 ADC inputs and the excitation output already in the map, plus `IMP_CONN` and `IMP_CAL`.

## 6. Goggles: current limit, supply switch, seat and eye-open sensing

**Hazard:** light above the eye-safety ceiling, light into a lifted goggle, or light that starts without the eye-open check.

**Requirement source:** `CLAUDE.md` §3 and §4.2 (IEC 62471 at 50 % of the exempt threshold; eye-open, seat sensor and hardware limit as three independent layers), `REQ-FWHUB-21`, `REQ-FWHUB-105`.

```
hub 3.3 V --> small current-limited sensor supply, always on --> GOG_VSENS --> seat sensor, eye-open sensor, inverting gate
                                                                                 |
                                                       SEATED (HIGH = powered and magnet seen, after a start-up delay)
                                                                                 |
AUX feed --> output switch with fixed limit, one per side --> cable --> goggle load switch --> 12 channels: resistor + LEDs --> driver
             on = VISUAL_PERMIT                                         on = SEATED          |
                                                                                             +--> OUT_GOG_L / OUT_GOG_R --> safety processor
SEATED --> GOG_OK_L / GOG_OK_R --> safety processor and main processor
Eye-open sensor --> serial link --> main processor
```

- **The sensors have their own supply.** The safety processor can now know that both goggles are seated, and the main processor that the eyes are open, **before** `VISUAL_PERMIT` is given. The first version powered them through the switch that the permit opens. This costs a supply and a sensor-ground conductor for each side. The sensor ground is tied to the light ground by a diode, as in §2.
- **The grant needs both `GOG_OK` lines HIGH.** Either side lifted opens that side's switch in hardware, and the safety processor drops the shared permit.
- **Two fixed limits, because one is not enough.** The per-side limit caps the total. The resistor in each channel caps that zone, even if the driver output shorts to ground.
- **A shorted channel resistor stays hidden for the life of the product.** That zone is then held only by the driver's setting, which is Class B, and by the per-side limit, which one zone may use alone. **Safety must say whether this is acceptable.** Two resistors in series, each half the value, would leave half the resistance after one short.
- **The ceiling must be worked out for the worst zone.** No LED, supply voltage or ceiling calculation exists (`OI-FWHUB-35`), so no value is given.
- **The seat sensor's output is LOW when it sees the magnet.** It has a pull-up at the inverting gate, so an open joint or an unpowered sensor reads as not seated. Its output is not valid at first, hence the start-up delay.
- **The sensor samples.** At 80 Hz it can be 12.5 ms late, and at 20 Hz 50 ms (calculated). `REQ-FWHUB-21` gives no time. **Safety should state one.** The DRV5032DG version samples at 80 Hz.
- **Eye-open sensing stays as documented: a check before the light is allowed,** decided in Class B software. If Safety wants a Class C layer, an analogue sensor with a comparator is needed, and none was opened. The sensor's own 940 nm light counts toward the eye exposure.
- Nothing here relaxes the refusal of flashing from 1 to 65 Hz (`REQ-FWHUB-65`).

**Alternative:** put the limiter in the goggle. The hub gets smaller, but the cable then carries unlimited current when it is pinched.

| Fault | Result |
|---|---|
| Sensor supply lost, cable pulled, `GOG_OK` open or shorted to ground | Reads as not seated. Safe |
| `GOG_OK` shorted to 3.3 V | The switch in the goggle still acts. **Test:** with the goggles raised it must read LOW |
| Sensor supply shorted to the light supply | The sensors see too high a voltage. Needs a clamp in the goggle. **Test** by the sense lines |
| Goggle load switch or hub switch stuck on | The other one still acts. `OUT_GOG` shows a stuck pair (version 2); **Gap** for the pair in version 1 |
| Seat sensor stuck at "seated" | Lit when lifted, unless the other side reads "lifted". **Gap** if a stray magnet, such as a shade magnet, holds it (`OI-BENCH-12`) |
| Driver output shorted to ground | The channel resistor and the side limit hold |
| Channel resistor shorted | Hidden; see above |
| Limit resistor shorted or open | Depends on the part. Check before layout |
| Eye-open sensor wrong | **Gap:** the light is allowed, at or below the ceiling |
| Main processor resets | The latch drops the permit. Safe |

**Self-test:** with the goggles raised, both `GOG_OK` lines must read LOW. Lowering them must make both go HIGH close together. A side that is HIGH before that is a fault. The light supply stays off throughout.

**Pins:** `GOG_OK_L` and `GOG_OK_R`; `OUT_GOG_L` and `OUT_GOG_R` in version 2.

## 7. Nasal temperature

**Hazard:** a burn inside the nose.

**Requirement source:** `OI-NASAL-02`: no exposure ceiling, no thermal limit and no sensor exist. **Without a limit, this circuit has no trip point.** The item already blocks T1 release. The 42 °C figure is written for the scalp and is not taken over here.

```
sensor in each tip --> own return wire --> hub: two comparators each side --> NAS_TEMP_OK --+--> safety processor
                                                                                            |
INTRANASAL_PERMIT ---------------------------------------------------------------------- AND --> nasal light supply switch --> OUT_NAS
```

- Hot, open and shorted all pull `NAS_TEMP_OK` LOW.
- **The switch's output is sensed after the AND gate and the switch** (version 2). The first version said that the feed cut covered a stuck switch. It did not: the permit read LOW, and the feed stayed up while any other output ran.
- **The return must not be shared with the light supply,** or the light current shifts the reading.
- TMP61 rises in resistance when hot, so one comparator catches hot and open and the other catches a short. NTCS0402 behaves the opposite way. The circuit is the same with the inputs swapped.
- The sensor sits near the lights, not on the lining. How far it lags the lining must be measured.

**Alternative:** read both sensors on two ADC inputs of the safety processor. The cut then depends on firmware and its polling time.

| Fault | Result |
|---|---|
| Lost supply on the hub, sensor wire open, cable pulled | LOW, switch off. Safe |
| Sensor wire shorted to ground or supply | Outside the window. Safe |
| Return wire open | Both sensors read open. Safe |
| `NAS_TEMP_OK` stuck HIGH, or a comparator without supply | **Test** |
| AND gate or supply switch stuck on | Version 2: cut after two reads. Version 1: **Gap,** and the temperature trip is lost with it |
| Sensor loose from the tip | **Gap:** reads cool. Mould it into the tip so that it cannot come loose without breaking its wire |
| Safety processor resets | Permit off. Safe |

**Self-test:** as in §2, with test pulls worked by the main processor and the AUX feed proved off. Each comparator must pull the line LOW once.

**Pins:** `NAS_TEMP_OK`; `OUT_NAS` in version 2.

## 8. Main-processor reset: clear the converters

**Hazard:** a converter holds its last value when its master stops. The pads and the ear clip then get steady current, and direct current does not belong in the balanced modes. Today this lasts up to the 1.5 s watchdog (electrical.md §24).

**Requirement source:** electrical.md §13 and §24. The 1.5 s and under-50 ms rules in `CLAUDE.md` §4.2 stay as the backstop.

```
main processor pin, HIGH only while its software runs --> open-drain inverter --> MAIN_STOPPED (pull-up; HIGH = stopped)
                                                          input pull-down          |
                                                                                   v
                                                         stop latch (§3) --> STOPPED --> every permit buffer: permits fall
                                                                         +--> its other output --> CLR# of the converters
```

- **A processor in reset, or without power, lets its pin go.** The inverter's pull-down then reads "not running". The inverter keeps the main processor's pin off the stop net, so an unpowered main processor cannot hold it at "running". Its pin data was not checked for this.
- **The stop is latched.** A main processor that restarts within 1.5 s does not get its permits back. The safety processor must arm the latch again, after a new start.
- **A hang without a reset is not seen here.** The heartbeat watchdog still covers it.
- **Which converter:** DAC80501 shows no clear pin in its datasheet. **DAC8563 has one, and it clears to mid-scale,** which can be zero current in a two-direction output. Its pin acts on the falling edge only, so it cannot hold the output. The permit is therefore the main cut and the clear is the second.
- **For a one-direction output (tDCS), mid-scale is not zero.** The zero-scale version, DAC8562, fits there. The choice follows the output stage, which is not designed.

**Alternative:** a separate watchdog chip fed by the main processor, on the same net. It also covers a hang within its own window, which needs a source.

| Fault | Result |
|---|---|
| Lost 3.3 V, `MAIN_STOPPED` open or shorted to 3.3 V | Off. Safe |
| `MAIN_STOPPED` shorted to ground, or the inverter stuck | Reads as running. **Test.** The watchdog remains |
| Clear pin or converter stuck | The permit still removes the supply |
| Main processor resets and restarts quickly | Off at once, and stays off. Safe |
| Main processor hangs | 1.5 s watchdog, as today |

**Self-test:** at boot the main processor has not yet driven its pin, so the latch must refuse to arm.

**Pins:** none of its own. The safety processor sees `STOPPED`, and tells the causes apart by `PWR_FAIL#`.

## 9. Over-voltage on the shared 3.3 V rail, and the latch interlock

### 9.1 Over-voltage

**Hazard:** the rail in rule 3 feeds the safety processor, every gate, every read-back and both feed enables. If its converter fails high, all are over-stressed together, and their state is then unknown.

**Split:** the eFuse is on the head's 24 V input. The cut must latch, and as first drawn it did not (review N5). A flip-flop with its own small supply, taken before the eFuse, is set by over-voltage and holds the eFuse off until 24 V is removed. A separate regulator from 5 V feeds the safety rail, so one shorted part puts at most 5 V on it, not 24 V.

```
V24 from the cable (was VBUS) --> eFuse, latching, over-voltage input --> 3.3 V converter --+--> hub safety rail
                                          ^                                                  |
                                          +------------------ divider -----------------------+--> clamp
```

- **The eFuse has its own reference** and cuts the converter's input. The rail then falls, the permits fall, and both feed switches open by their pull-downs.
- **TPS2660** works from 4.2 to 60 V, so the 24 V feed is inside its rating. It needs a 6 µs delay to cut (typical figure in its table).
- **The clamp must hold the rail during that delay and while it discharges.** The safety processor's absolute maximum is 4.0 V. No clamp is chosen; the peak must be calculated from the converter's inductor and output capacitor.
- **This also covers an under-voltage question:** the safety processor's brown-out reset level is set nowhere in the firmware. **Set and verify it at the factory.**

| Fault | Result |
|---|---|
| Converter fails high | Cut in microseconds, latched. Safe if the clamp holds |
| Divider open at the top, or eFuse stuck on | Protection lost, and nothing changes. Only a factory or service test finds it |
| Divider open at the bottom, eFuse stuck off | No power. Safe |

### 9.2 Latch interlock

**Superseded, 2026-12-26, for the one-shell helmet:** no bowls, no latches, no loop. The requirement behind it still stands in a controlled document, so **Safety must rule that it falls away or say what replaces it** (`OI-TSHELL2-02`), for example a "socket frame fitted" signal. A tile that is not seated is already covered by its own seat contact. The circuit below is kept for that signal and for the two-bowl fallback.

**Hazard:** a session runs with the bowls open: shielding not closed, tiles not held to the head, rear connector part-mated.

**Requirement source:** `NP-TOOL-SHELL-002` §5.2 H-1 and H-2, `OI-TSHELL2-02`: no modality may be enabled unless all four latches report closed. No document names an owner, wire or hazard row.

```
LATCH_LOOP_OUT -- rear contact -- AL -- AR -- PL -- PR -- end resistor, at the last latch -- rear contact -- LATCH_LOOP_RTN
(driven by LATCH_DRV)              normally-open switches                                             |
                                                                      two comparators: only the right resistance reads HIGH
                                                                                                  LATCH_OK --> safety processor
```

- **The end resistor makes a short between the two wires visible.** Put it at the far end, or it proves nothing.
- **The safety processor withholds every grant while `LATCH_OK` is LOW.** H-2 is about enabling. Whether a latch that opens during a session must also stop it is not written; stopping is recommended.
- **Which latch is open** comes from a second contact in each switch, read by Class B.
- **Bounce:** opening must act at once and closing may wait, as for the tile seats (`REQ-SKT-04`).

**Alternative:** four separate lines. It names the latch, but takes more contacts and pins.

| Fault | Result |
|---|---|
| Lost supply, open wire, any latch open | LOW. Safe |
| Either wire shorted to ground, return shorted to supply, or the two wires shorted together | Outside the window. Safe |
| Outgoing wire shorted to supply | Reads as in normal use. **Test** |
| `LATCH_OK` stuck HIGH | **Test:** drive the loop LOW, and it must fall |
| One switch stuck closed, or its latch broken | **Gap.** It shows only if every latch must be seen to open each time the bowls are opened. Recommended |
| Safety processor resets | Enables off. Safe |

**Self-test:** the drive test before every session.

**Pins:** `LATCH_DRV` and `LATCH_OK`.

## 10. Safety-processor pins

Checked against ST's pin data for the 64-pin STM32G071 and its datasheet DS12232 Rev 5. The part has 60 I/O pins, reset included. The base map in electrical.md §22.3 uses 34 and reset one, so **25 are free**.

| Signal | Pins proposed | Version 1 | Version 2 |
|---|---|---|---|
| `OT_OK[0..7]` | PB9, PB13, PB14, PC3, PC9, PC10, PC11, PC12 | 8 | 8 |
| `PWR_FAIL#`, `STOPPED`, `STOP_ARM` | PD1, PD3, PA3 * | 3 | 3 |
| `VAULT_FEED_RB` | PA1 * | 1 | 1 |
| `AUX_FEED_EN`, `AUX_FEED_RB` | PA15, PA2 * | – | 2 |
| `OUT_PAD`, `OUT_CLIP`, `OUT_GOG_L`, `OUT_GOG_R`, `OUT_NAS` | PA9, PA10, PA11, PA12, PD4 | – | 5 |
| `GOG_OK_L`, `GOG_OK_R` | PD0, PD2 | 2 | 2 |
| `NAS_TEMP_OK` | PA8 | 1 | 1 |
| `LATCH_DRV`, `LATCH_OK` | PB15, PC13 | 2 | 2 |
| `IMP_CONN`, `IMP_CAL` | PF0, PF1 | 2 | 2 |
| **Added** | | **19** | **26** |
| **Left, with the five old temperature inputs kept** | | 6 | **−1** |
| **Left, with the five retired** | PB10, PB11, PC14, PC15 in version 2 | 11 | **4** |

**The split adds and moves no pin** ([split-architecture.md](split-architecture.md) §8, which lists the two versions' pins side by side). `LATCH_DRV` and `LATCH_OK` are reserved, not used: if Safety needs no "frame fitted" signal, two more pins are free.

\* Freed by retiring the old temperature inputs. In version 1 with those kept, `VAULT_FEED_RB` goes to PC14 and `STOP_ARM` to PA15.

**Still wanted, not counted:** vibration enable 1 and EEG net presence 1, on both tiers. For T2: four more output senses, and one ADC input for the neck current. Version 2 with the five retired leaves two after the first pair, so **T2 is three short**.

### Ways to get more pins

| Option | Gives | What it costs or risks |
|---|---|---|
| **A. Retire the five temperature inputs that have no source** (recommended for T1) | 5 | A Class C change. Only after circuit 1 is accepted and tested, because it takes over their job. `OI-FMEA-06` owns it |
| B. A larger STM32G071 | 0 | **There is none.** ST's datasheet lists 64 pins as its largest package |
| C. STM32G0B1 in 80 pins | 14 | Same family, 74 I/O pins, 144 KB of memory. A different processor from the one `CLAUDE.md` §4.1 locks, so the principal's decision, with drivers and tests to repeat |
| D. Combine lines | 1 or 2 | Joining `GOG_OK` left and right, or several outputs, hides which one failed and lets one mask another. Not recommended |
| E. A parallel-in shift register on three pins (recommended for T2) | 5 for each eight inputs | One part stands in front of several senses. See below |

**If a register is used,** two of its inputs are tied HIGH and LOW, and two more pins repeat the pattern inverted if there is room. A wrong pattern, or no answer, counts as **every sense showing a fault**: both feeds off, all grants withheld, power cycle needed. Losing the register therefore stops stimulation and cannot leave it on. A single input stuck at "off" is found only by the self-test. The cranial read-back, both feed read-backs, `STOPPED` and `PWR_FAIL#` stay on their own pins. Put only slow or T2 senses on it.

**Recommendation:** version 2 with option A for T1, on the 64-pin part chosen in G2-1. Add option E on the T2 build for its four output senses and the two slowest T1 inputs, `LATCH_OK` and net presence. That fits with none spare. If Safety will not retire the inputs, T1 needs option E too. G2-1 stands until Safety and the principal decide otherwise.

### Notes on the pins

- **PA8, PB15, PD0 and PD2 may have a pull-down after reset** (datasheet, note 4 to the pin table), until firmware sets a strobe bit. No firmware file does. **Add it to the start-up code.** All four now carry signals that are safe when LOW. The output senses were moved off PA8, because a sense held LOW would hide a fault.
- **If the part starts in its ROM loader,** the loader drives some pins: PB6 and PB7, where LOW enables two T2 lines, and PC10 and PB14, now `OT_OK` (review M13). Lock the boot options at the factory. On T2, the receivers must stay off while the loader runs.
- PC13 to PC15 give little current and run slowly. They are inputs only here.
- PF0 and PF1 are free only while the processor runs from its internal clock, as now.
- `PWR_FAIL#`, `STOPPED` and `GOG_OK` use interrupt lines 0 to 3, and no other fast input shares them.

## 11. Tail, and the flex to the head board

**Split:** the 68 conductors remain between the wiring node and the head board, but in a flex cable that nobody opens. "Rear contact" and "rear connector" in this file mean that flex. None of these signals crosses the head cable.

**Tail: 14 conductors.** The controlled documents say 13 and need the change.

**`OT_OK[n]` must not sit beside the permit.** Its first place, conductor 14, was next to `PBM_CRANIAL_PERMIT` on 13, and a short between them defeats the signal. **Proposed:** `OT_OK[n]` on conductor 10 and `ALERT#` on 14. Its neighbours are then `SYNC` and `SAFE_EN[n]`, which is LOW during the test, so a short there is found. `ALERT#` is Class B and is pulled, never driven, HIGH. This moves one conductor of a controlled pinout (`NP-DRV-SHELL-002` §5.2).

**Flex to the head board: 68 conductors,** for eight board positions, seven fitted. Nine boards would need more of each group.

| Group | Contacts | Count |
|---|---|---|
| Power | `VLED+` ×4, `PGND` ×4, `V3V3` ×2, `DGND` ×2 | 12 |
| Digital | Two differential I2C links ×4 wires, `SYNC`, `ATTN#`, `I2C_MUX_RST#` | 11 |
| Safety | `SAFE_EN[0..7]` ×8, `PBM_CRANIAL_PERMIT` ×8 | 16 |
| Safety, new | `OT_OK[0..7]` ×8, in a block without any permit contact | 8 |
| Reserved | `LATCH_LOOP_OUT`, `LATCH_LOOP_RTN`: were the latch loop | 2 |
| Digital EEG | 11 signals and supplies, `EEG_DGND` ×2 | 13 |
| Coils | Three pairs | 6 |
| **Total** | | **68** |

- **Not in the 68, because no document settles them:** fluxgate wires (`OI-EMCCAV-11`), temple lights, EEG net presence ×2, guarded ear-reference contacts ×2, and a T2 laser permit. The recommended pin blocks give 78 pins.
- **The count assumes the I2C switches sit in the shell** (`OI-HUB-C15`) **and that the latch loop crosses here** (`OI-TSHELL2-02`). With the switches on the hub it is 75.
- **Each goggle cable gains three conductors in version 2:** sensor supply, sensor ground and light-supply sense.

## 12. What still remains, and how fast each stop is

### Single faults that can still leave stimulation on

| # | Fault | Circuit | What would close it |
|---|---|---|---|
| 1 | Tile sensor reads falsely cool | 1 | A second sensor facing the scalp. **Planned 2026-12-31** on contact 20, joined into `OT_OK[n]` ([face-sensor.md](../helmet45/module/face-sensor/face-sensor.md)) |
| 2 | An output is wrong while it is allowed on | 3 | Check of current and voltage during sessions, and a fixed limit in each source |
| 3 | A pad or the ear clip lifts in use | 4 | The same check (`OI-FMEA-05`) |
| 4 | A few ohms between the pads passes as contact | 4 | A real minimum for the pads (`OI-FMEA-14`) |
| 5 | A stray magnet holds a seat sensor | 5 | Sensor and magnet placing, bench test (`OI-BENCH-12`) |
| 6 | The eye-open sensor is wrong | 5 | A Class C layer, if Safety asks for one |
| 7 | A nasal sensor is loose | 6 | Moulding it in, or a second sensor |
| 8 | Two-bowl fallback only: one latch switch sticks closed | 8 | Each latch must be seen to open |
| 9 | Blocking switch leaks, with a USB-A cable | 2 | Closed by the split, as proposed: the PD contract gates the tone |
| 10 | The main processor hangs | 7 | Up to 1.5 s, the documented limit |
| 11 | Version 1 only: any gate or switch of the five other outputs sticks on | 3 | Version 2 |

### Hidden faults that need a second one to do harm

An open `DGND` wire with a good diode; the over-voltage cut failed; a shorted goggle channel resistor; a board's load switch stuck on; a comparator without supply; a sense wire stuck LOW; one of the three power-loss paths dead. All but the first four are found at the next grant or plug-in.

### Common causes

| Cause | What it takes with it | What is left |
|---|---|---|
| Shared 3.3 V rail lost | Everything on the hub | Pull-downs hold every output off |
| Shared 3.3 V rail too high | Processor, gates, read-backs, both feed enables | The eFuse and clamp in §9.1, which are not tested in use |
| Safety processor hangs | All enables hold their last state, and all sensing stops | Hardware stops for power loss, main-processor stop, lifted goggle and nasal heat. Its own watchdog, 1 s nominal. **Not** the scalp temperature |
| Safety processor firmware wrong | Every test and every sense | The same hardware stops |
| Same gate type in every permit | A design fault hits all six | The two feed switches, a different part |
| One tile sensor for throttle and cutoff | Both thermal layers of that tile | Nothing known today |
| Liquid or a loose connector at the rear | Several lines at once | Each open line is safe. Shorts between lines are found only by the tests |
| One AUX feed for five outputs | One shorted switch removes the second cut from all five | Their own permits. All grants are refused |

A scalp over-temperature cut that needs no processor could be made by feeding the joined `OT_OK` lines into the vault switch as well. **Recommend that Safety consider it:** it closes the third row for heat.

### Time budget

No total can be given yet. Figures are from datasheets, typical unless marked.

| Stop | Sense | Decide | Gate and switch | Discharge | Missing |
|---|---|---|---|---|---|
| USB or head cable unplugged | Tone detector time: not chosen. 24 V fall: missing. Supervisor 5 to 16 µs | None, hardware | Gate: nanoseconds. Switch: 2 to 3 µs | Missing | Bleed, load and output capacitors. No limit exists |
| Main-processor reset | At once | None, hardware | Same | Missing | Capacitors |
| Goggles lifted | Up to 12.5 ms (80 Hz) | None, hardware | Same | Missing | A stated limit |
| Tile too hot | Comparator 3 µs, after the sensor's own lag | One firmware loop | Same, on 24 V | Missing | Loop time (`OI-SWCI-49`), sensor lag |
| Stuck output | Two reads | Two firmware loops | Same | Missing | Loop time |
| Heartbeat lost | 1.5 s | One firmware loop | Same | Missing | Must be under 50 ms from detection |

## 13. The layout change

**Decided 2026-12-26 and now designed in [split-architecture.md](split-architecture.md); where this section differs, that file is current.** In particular the main processor stays on the head (recommended), so its "running" signal and the heartbeat do not cross the cable; `USB_OK` is a tone, not a level; and the cable faults are in its §4.6. Whether storage sits on or off the head is still with the principal. The two tables below are the first outline.

| Circuit | What would change |
|---|---|
| 1. Over-temperature | Nothing in the circuit. No rear contacts |
| 2. USB-C power loss | Sensed twice: at the USB inlet, sent up the cable as `USB_OK`, and as a falling feed on the head. **Either one stops the output.** `USB_OK` is HIGH when well, with its pull-down on the head |
| 3. Nine enables | All gates, senses and feed switches stay on the head |
| 4. Contact check | Nothing. No stimulation output should cross the cable |
| 5, 6. Goggles, nasal | Nothing |
| 7. Main-processor reset | If the main processor moves off the head, its "running" signal crosses the cable. The inverter and its pull-down stay on the head |
| 8. Latches | The four latches go, and with them the loop, two pins and two contacts. H-2 would need Safety's ruling, and possibly a "frame fitted" signal in its place |
| Stop latch and over-voltage cut | Both on the head |

| Cable fault | Result |
|---|---|
| Cut through or unplugged | Feed, `USB_OK` and "running" all fall. Hardware stop, latched |
| USB pulled at the far end, off-head feed switch stuck on | `USB_OK` falls. Hardware stop |
| Feed lost, data alive | Hardware stop on the head |
| `USB_OK` or "running" wire open or shorted to ground | Reads as a stop. Safe |
| `USB_OK` shorted to a HIGH line | The falling feed still acts, but late if the feed switch also sticks. **Test** at each plug-in |
| "Running" shorted to a HIGH line | Watchdog only, 1.5 s. A pulsed signal in place of a level would close this |
| Data lost, everything else alive | Watchdog, 1.5 s. This is the documented limit, not "at once" |
| Ground return open | The other returns lift the head's ground. Needs two returns, the diode of §2, and a bench test |
| Feed shorted to a signal wire | Up to the feed voltage on a safety input. Needs series resistors and clamps on every signal |
| Loose contact, on and off | The latch holds the first stop |

**The heartbeat** is SPI at up to 10 MHz between neighbours on one board today. Over 1 m it needs a differential link or a slower one with its own check code. The rules stay: every 200 ms, and off after 1.5 s without one.

**To settle with the layout decision:** `CLAUDE.md` §23 (encrypted transfer) must be answered for this cable, a conductor list and its connector must exist, and the head's own capacitors need a limit, because they set the stop time.

## 14. What must be decided

| # | Question | Who | Recommendation |
|---|---|---|---|
| 1 | **Reopen the 2026-09-25 decision** for the five T1 outputs: sense after the last switch, and a second cut? | Safety, then the principal | Yes, version 2. Version 1 is the design if not |
| 2 | Check contact and current during sessions? | Safety | Yes, before T1 release |
| 3 | Retire the five temperature inputs that have no source? | Safety | Yes, after circuit 1 is accepted and tested |
| 4 | More pins for T2: shift register, or another processor? | Safety, then the principal | Shift register |
| 5 | Over-temperature trip point and re-arm: documents say 62 and 65 °C for cutoff | Safety, with Clinical | None made here |
| 6 | A falsely cool tile sensor defeats both thermal layers. Is the 70 °C fuse still required? Add a second sensor? | Safety, then the principal: it needs a socket contact | Do not accept one sensor alone |
| 7 | Latch every power-loss and main-processor stop in hardware? | Safety | Yes |
| 8 | Time limits: unplugging, lifted goggle, stuck output | Safety | State them before layout |
| 9 | Immediate cut of tDCS without its ramp | Clinical and Safety (`OI-FMEA-15`) | Confirm. A clean cut is better than a sagging supply |
| 10 | Stimulate on a USB-A cable? | Safety, Product | Not without a PD contract; the split does this in hardware |
| 11 | 10 kΩ or 5 kΩ as the contact limit; a real minimum for the pads | Safety and Clinical | None made here |
| 12 | Eye-open sensing in Class B, or a Class C layer? A hidden short of one channel resistor? | Safety | Settle before choosing a sensor. Two resistors in series |
| 13 | Nasal temperature and light limits | Clinical and Regulatory (`OI-NASAL-02`) | Blocking |
| 14 | With one shell, does the latch interlock fall away, or does a "frame fitted" signal replace it? | Safety, before `MECH-1` | None made here |
| 15 | Is over-voltage on the shared rail a single fault to be covered? | Safety | Yes |
| 16 | Tail conductors 10 and 14 swapped; resistor on the blanking plug | EE, with Safety | Yes |
| 17 | The split, its cable faults and the parts that left the safety processor's temperature sensor | Safety, then the principal | Review with [split-architecture.md](split-architecture.md) §4.6 and §9 |
| 18 | A second `DGND` conductor in each tail, 15 in all (review N4) | EE, with Safety | Yes, now that the tails are never opened; a bench test either way |
| 19 | All 20 contacts of a tile touch at one height. Is a set-back seat pad, a hold-off, an ID read and a fast cut an acceptable equivalent to a seat contact that mates last? | Safety | None made here ([structure.md](../structure/structure.md) §3) |

**Hazards with no row found in a risk file:** a session with the bowls open (stated by `NP-TOOL-SHELL-002` §5.2), and an open ground return on a controller board.

## 15. Values still missing

No value was invented for these: every pull-up, pull-down, filter and hold-off; the 24 V trip point; the tone's frequency and detector time; the store voltage; the stimulators' voltage; the test current; the goggle limits; the nasal limits; the over-voltage trip and clamp; the test pulse length; and the latch end resistor. The 470 kΩ, 1 kΩ and 33 kΩ figures are worked examples, not choices. Each value needs a source, or a row in the register of unjustified choices, before a controlled document uses it.

## 16. The review's findings and what was done

All 26 were checked against their sources. **None was rejected outright. S9 was accepted in part.** The reviewer's Q1 to Q4 are covered in §4 (Q1, Q4), §9.1 (Q2) and §10 (Q3).

| Finding | Resolution | Where |
|---|---|---|
| S1 Late gates stick behind a live feed | Each output sensed after its last switch, with the feed cut. Needs the 2026-09-25 decision reopened; version 1 states the gap openly | §4, §6, §7 |
| S2 Self-tests can energise an output | Both feeds read back and proved off first; permits tested on a weak supply; `SAFE_EN[n]` held LOW | §2, §4 |
| S3 Open ground return | Diode from `DGND` to `PGND` on each board, enable pull-down moved to the switch's own ground. A bench test must confirm it. The second `DGND` conductor was not taken: it would make the tail 15 | §2, §6 |
| S4 Contact scale reversed | Reads across the reference resistor. The firmware's formula holds without change | §5 |
| S5 Stops do not latch | Hardware stop latch, cleared by any stop, armed only by the safety processor | §3, §8 |
| S6 Seat check needs the permit first | Sensors on their own small supply | §6 |
| S7 Cluster processor can cool the reading | High-value resistor and buffer in its tap; error at most 0.6 °C | §2 |
| S8 Short between conductors 13 and 14 | Signals moved apart, and two test steps in which the lines must differ | §2, §11 |
| S9 Parts that read "well" without power | `PWR_FAIL#`: fixed with a driven-HIGH part. Comparators: kept open-drain, because no push-pull part promises LOW with its supply pin open. (The second reason, full boards, has gone: the redrawn boards are 40 to 44 % full.) Every comparator is tested before each grant | §2, §3 |
| S10 One leaking switch hides power loss | Cable-present check on the CC lines. Gap left with USB-A cables | §3 |
| S11 Over-voltage on the shared rail | Latching eFuse ahead of the converter, and a clamp still to be sized | §9.1 |
| S12 Split hub: one feed switch | `USB_OK` sent up the cable; cable fault table added | §13 |
| N1 to N12, the second review | N5 and N7 closed on paper. N1, N2, N3, N6, N9 and N10 have a proposed circuit or method. N4 is open. N8 stays with Safety. N11 is half open. N12 is stated | [split-architecture.md](split-architecture.md) §9 |
| M1 Slow edge into the gate | Schmitt buffer on each `x_EN#` | §4 |
| M2 Pulse at power-up | Feeds stay off until the permits read LOW | §4 |
| M3 Supervisor inputs over-stressed | Clamps, and a 0.5 V part in one path | §3 |
| M4 Unpowered main processor holds "running" | Open-drain inverter with a pull-down. The main processor's pin data is still unchecked | §8 |
| M5 Comparator B never tested | Test steps 2 and 3 | §2 |
| M6 False over-temperature records | Recorded only while the permit is HIGH and no stop is latched | §2 |
| M7 Floating seat-sensor output | Pull-up at the inverter, start-up delay | §6 |
| M8 Claim about the light ceiling too strong | Withdrawn; the hidden short is put to Safety | §6 |
| M9 Latch wire shorted to supply | Row changed to Test | §9.2 |
| M10 Thermal fuse and 85 °C cutoff not named | Both named. No fuse found on today's tile | §2 |
| M11 Cranial gate not stated as chosen | It is part of the proposal | §4 |
| M12 Pull-downs after reset | Strobe added to the start-up list; output senses moved off PA8 | §10 |
| M13 ROM loader drives safety pins | Boot options locked at the factory | §10 |
| M14 No time budget | Table added. Most entries are missing, so no total exists | §12 |
