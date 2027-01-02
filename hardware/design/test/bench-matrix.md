# Bench matrix: how each piece of hardware is tested

**Date:** 2026-12-26

**Status:** Draft design input for the schematic sessions. Not a controlled document. No test here has been run, and no bench rig exists or is specified (`OI-SIMFW-10`).

**Brief:** [scope.md](scope.md) §5, requirements 5 to 7

**Companions:** [bench-matrix.csv](bench-matrix.csv) (the same rows, plus the test-access column), [module-tester.md](module-tester.md), [module-id.md](module-id.md), [electrical.md](../interfaces/electrical.md)

## 1. How to read it

- **155 rows:** 141 for T1, 1 for a T1 option, 11 for T2, and 2 kept for the two-bowl fallback. 38 rows reuse an existing check or requirement test by its ID. 38 rows inject a fault.
- **Basis:** one shell, 34 sockets with 20 tiles as standard, and electronics split by a cable ([split-architecture.md](../interfaces/split-architecture.md)). "Hub" in an old row means the head board unless the row says off-head.
- **"None stated"** means that no source gives a limit. None is invented here. Each needs a measurement or a decision before the row can pass anything.
- **G2-1 to G2-5** are the principal's early Gate 2 decisions of 2026-12-26 (PROGRAM_PLAN.md §8). The safety ones still wait for Safety's review, so those rows may change.
- **S-1 to S-14** are the findings in [electrical.md](../interfaces/electrical.md) §24.1.
- **Who:** partners do what their agreed scope allows. The owner does only what the module tester does. Damage goes to the Depot.
- **Factory** rows run on units or batches in production. **Factory type test** and **Factory qualification** rows run on a design sample.
- Partner rows are recommendations and need the service scope to agree (`OI-SVC-07`).

## 2. The matrix

### 2.1 Tile socket modules

| Row | Tier | Hardware | What is tested | How connected, with what | Pass limit | Source | Existing check | Who |
|---|---|---|---|---|---|---|---|---|
| A1 | T1 | Tile, all types | Identity, code, wear record, firmware version, fault latch | Module tester socket. Module tester (C3 to C8) | Exact; no fault bit | NP-HEX-ZM-001 §4.1; NP-FW-HEXTILE-001 §5.7 | None | Factory; Depot; Partner; Owner |
| A2 | T1 | Tile, all types | Supply current | Module tester socket. Module tester (C2) | At most 2 mA standby, 25 mA active | NP-HW-HEXTILE-001 §8.3 | HT-DRC-12 | Factory; Depot; Partner; Owner |
| A3 | T1 | Tile, all types | Contact resistance of VLED+ and PGND | Module tester socket. Module tester (C9) | At most 50 mΩ each; end of life to be measured | NP-HW-HEXTILE-001 §7.1 | SH2-DRC-09 | Factory; Depot; Partner; Owner |
| A4 | T1 | Tile, all types | Temperature sensor against room sensor | Module tester socket. Module tester (C10); chamber at factory | Tolerance to be measured; hub flag is 1.5 °C at rest | durability-maintenance.md §7.3 | None | Factory; Depot; Partner; Owner |
| A5 | T1 | Tile, T1-A and T1-C | Light output per colour | Depot box, cover closed. Integrating sphere or reference detector | ±10 % of target | NP-FW-PBM1064-001 §11 | FAI-SM-04 | Factory; Depot |
| A6 | T1 | Tile, T1-A and T1-C | Factory light calibration | Depot box, cover closed. Integrating sphere, 660, 808, 1064 nm | 0.5 to 2.0 times default | NP-FW-PBM1064-001 §6.6 | None | Factory |
| A7 | T1 | Tile, T1-A and T1-C | Peak limit in hardware at full command | Depot box, cover closed. Fast photodiode, oscilloscope | At most 400 mW/cm² peak | REQ-TDRV-01 | None | Factory; Depot |
| A8 | T1 | Tile, T1-A and T1-C | Average limit in hardware at long on-time | Depot box, cover closed. Fast photodiode, oscilloscope | At most 50 % conduction today; under redesign | REQ-TDRV-02; OI-HEXTILE-30 | None | Factory; Depot |
| A9 | T1 | Tile, T1-A and T1-C | Two-colour weighted average sum | Depot box, cover closed. Reference detector per wavelength | Sum at most 1 | CLAUDE.md §3 | None | Factory |
| A10 | T1 | Tile, T1-A and T1-C | Dose metering | Depot box, cover closed. Reference detector | ±15 % at 100 mW/cm² | NP-FW-PBM1064-001 §11 | FAI-SM-06 | Factory; Depot |
| A11 | T1 | Tile, T1-A and T1-C | Fouling and ageing detection | Depot box, attenuating films. Module tester, films | Fouling: PD1 down 20 % with PD2 stable. Ageing: both down together | NP-FW-PBM1064-001 §11 | FAI-SM-07; FAI-SM-08 | Factory sample |
| A12 | T1 | Tile, all types | Fault injection: tile over-temperature | Depot box, heated plate. Thermocouple, oscilloscope | Channels off by 62 °C junction; face never above 42 °C | CLAUDE.md §4.2, §3 | None | Factory; Depot |
| A13 | T1 | Tile, all types | Fault injection: tile sensor open or shorted | Bare board fixture. Resistor substitute | Must not read as cold and safe. Behaviour not specified | electrical.md S-4 | None | Factory |
| A14 | T1 | Tile, all types | Fault injection: tile processor held in reset | Bare board fixture, dummy load. Oscilloscope | All channels off | OI-FWTILE-04 | None | Factory |
| A15 | T1 | Tile, window | Bond peel, thermal cycling, transmittance | Coupons. Peel tester, chamber, spectrophotometer | 150 N/m; 200 cycles; at least 90 % of baseline | NP-FAI-001 §4 | FAI-M02; FAI-TC02; FAI-TC03; FAI-TC04 | Factory qualification |
| A16 | T1 | Tile, all types | Eye-safety class of a lit tile | Open optical bench, laboratory. Spectroradiometer | IEC 62471 group; none assigned | IEC 62471 | None | Outside laboratory |
| A17 | T1 | Blanking plug | SEAT# link resistance | Module tester socket. Module tester (C1) | 1 kΩ; tolerance none stated | NP-ART-001 A26 | SH2-DRC-29 | Factory; Depot; Partner; Owner |
| A18 | T2 | Tile T2-D, 1170 nm laser | Output, cooler stability, laser safety class | Laser enclosure. Power meter, spectrometer | At most 1,000 mW/cm²; laser class none stated | CLAUDE.md §3 | None | Factory; Depot |
| A19 | T1 | Face temperature sensor, behind the window | Reading against the hottest point of the module's face at 37 to 43 °C, light off and on; sensor open, shorted, and its glue cut | Heated plate at the face. Thermocouples, resistor box | Never more than 0.5 °C below the hottest point; never low with a fault; light off before 42 °C | helmet45/module/face-sensor/face-sensor.md; decisions-needed.md D21 | None | Factory; Depot |

### 2.2 Shell, sockets and cluster boards

| Row | Tier | Hardware | What is tested | How connected, with what | Pass limit | Source | Existing check | Who |
|---|---|---|---|---|---|---|---|---|
| B1 | T1 | Socket contacts in the frame | Force, wipe, cycle life on a curved pair | Coupon rig. Force gauge, micro-ohmmeter, cycler | At least 1,000 cycles, wipe at least 0.3 mm, drift under 20 %. The tile document says 500 cycles. A straight push gives little wipe | NP-DRV-SHELL-002 | SH2-DRC-08; SH2-DRC-09 | Factory qualification |
| B2 | T1 | Socket contacts in the frame | One VLED+ contact degraded | Coupon rig. Current probes, thermal camera | Survivor at most 0.5 A | NP-DRV-SHELL-002 | SH2-DRC-10a | Factory qualification |
| B3 | T1 | Socket, fitted in the shell | Each socket: supply, I2C, seat, sensor lines | Dummy tile in each of 34 sockets. Dummy tile with loads and references | Per net; most none stated | electrical.md §1 | None | Factory; Depot |
| B4 | T1 | Cluster board | Gate truth table: seated, permit, SAFE_EN | Tail connector and dummy tiles. Logic source, oscilloscope | No supply unless all three are true | REQ-SKT-02; HUB-REQ-C06 | SH2-DRC-12; SH2-DRC-29 | Factory; Depot |
| B5 | T1 | Cluster board | Fault injection: open, part-seated or lifted tile | Dummy tile on a lift stage. Oscilloscope | Board dark. Time none stated | NP-DRV-SHELL-002 §6.1 | SH2-DRC-29; SH2-DRC-10b | Factory; Depot |
| B6 | T1 | Cluster board | Fault injection: contact 11 or 13 open | Breakout at the tail's pads. Break-out board, oscilloscope | Both read low, board dark | HUB-REQ-C06 | SH2-DRC-13 | Factory; Depot |
| B7 | T1 | Cluster board | Fault injection: seat gate stuck at seated | Bare board fixture. Switch to 3.3 V through a resistor | Power-up self-test fails and board stays dark | REQ-SKT-05 | SH2-DRC-31 | Factory |
| B8 | T1 | Cluster board | Fault injection: 3.3 V lost with 24 V present | Tail connector, two supplies. Oscilloscope | Board dark. Not specified | electrical.md S-3; OI-SHELL2-15 | None | Factory; Depot |
| B9 | T1 | Cluster board | Fault injection: over-temperature signal (decision G2-3) | Heated board, then sensor open, sensor shorted, wire open, wire shorted. Heater, thermocouple, break-out board, oscilloscope | Safety MCU cuts cranial light. Every fault reads as hot. Trip point, tolerance and time none stated | G2-3; electrical.md S-5; OI-FMEA-06 | None | Factory; Depot |
| B10 | T1 | Cluster board | Photodiode amplifier gain, leakage, scan time | Bare board fixture, at every local analogue area. Current source 14 to 72 µA, oscilloscope | Leakage at most 0.02 % of signal; scan fits 3.75 ms; skew at most 50 µs | NP-HW-HUB-001 | HUB-DRC-C06; HUB-DRC-C07; HUB-DRC-C08 | Factory |
| B11 | T1 | Cluster board | Seat gate levels, filter, chatter | Bare board fixture. Pattern source, oscilloscope | As the chosen parts | REQ-SKT-03; REQ-SKT-04 | SH2-DRC-30 | Factory |
| B12 | T1 | Seven cluster boards | I2C reaches every board and tile, whole-vault stop | Head board in place. Head board, logic analyser | No address clash; stop in one transaction | NP-HW-HUB-001 | HUB-DRC-C10; SH2-DRC-28 | Factory; Depot |
| B13 | T1 | Seven cluster boards | Feed rating and firmware budget | Load bank in sockets. Electronic load, thermocouples | About 1.46 A per board; vault inside contract | NP-DRV-SHELL-002 | SH2-DRC-02b; SH2-DRC-26 | Factory |
| B14 | T1 | Assembled shell | EEG noise with all light at full load | Whole helmet on phantom head. EEG amplifier, oscilloscope | Under 5 µVpp | NP-DRV-SHELL-002 | SH2-DRC-16 | Factory type test |
| B15 | T1 | Wiring node (PAN) | Amplifier noise, input short, test signal, guard, reference drive | Node flex and net plug. Precision source, resistor phantom | Within the chosen amplifier's datasheet; none stated | electrical.md §3 | None | Factory; Depot |
| B16 | T1 | Wiring node (PAN) | Shell identity memory | Node flex. Head board or fixture | Exact | module-id.md §3.1 | None | Factory; Depot |
| B17 | T1 | Flex, node to head board | Every contact, resistance and isolation | Both ends of the flex. Wire tester | None stated | electrical.md §3; safety-circuits.md §11 | None | Factory; Depot |
| B18 | T1 | Flex, node to head board | Fault injection: flex half-fitted, and each permit, SAFE_EN, OT_OK and return opened | Break-out in place of the flex. Break-out board, oscilloscope | Permit and SAFE_EN read low, all boards dark | HUB-REQ-C06 | SH2-DRC-13 | Factory |
| B19 | T1 | Shield layers at the rim | Bond resistance between layers, at four points round the rim | Probe on bare lands. Micro-ohmmeter | At most 50 mΩ | NP-HEX-ZM-001, written for two bowls | EMF-2 | Factory; Depot; Partner |
| B20 | T1 | Assembled shell | Magnetic and radio shielding | Helmholtz room, RF chamber. Magnetometer, RF source and probe | Targets 35 to 45 dB and 40 to 60 dB; never measured | CLAUDE.md §4.3 | EMF-1; EMF-3 | Outside laboratory |
| B21 | T1 | Fluxgates and coils | Scale, offset, coil resistance, cancellation | Node flex; field coil. Reference magnetometer, field coil | None stated | OI-SVC-05; OI-EMCCAV-11 | SH2-DRC-17; SH2-DRC-24 | Factory; Depot |
| B22 | Superseded | Bowl latches | Two-bowl fallback only: four-closed signal, each open in turn | Hands and gauge. Feeler gauge, hub reading | One shell has no latches. Safety must rule whether a frame-fitted signal replaces this (OI-TSHELL2-02) | OI-TSHELL2-02 | EMF-3 | Factory; Depot; Partner |
| B23 | Superseded | Clamp plates and actuators | Two-bowl fallback only: clamp load, one-handed force | Force rig. Force gauge | One shell has no clamps; see B28 to B30 | NP-DRV-SHELL-002 | SH2-DRC-10 | Factory; Depot |
| B24 | T1 | Assembled helmet | Spray test, new and after ten swaps per tile, on the lip seals | Spray room. IPX4 rig | IPX4; seal set under 10 % | IEC 60529 | FAI-IPX-01; FAI-IPX-02; FAI-IPX-03; SH2-DRC-11 | Factory qualification |
| B25 | T1 | Fit dial and lace | Cycle life through the rear segment | Cycler. Counter | 50,000 cycles | NP-FAI-HUB-001 | FAI-HUB-21 | Factory qualification |
| B26 | T1 | Socket frame | Fit in the shell, height and tilt of every socket, twelve rim screws | Frame screwed into a shell. Coordinate measuring machine, torque driver | Every contact keeps at least 0.30 mm of travel (wanted; worst case calculated is 0.31). Torque none stated | structure.md §7 | None | Factory |
| B27 | T1 | Socket frame | Movement under all post springs and under one tile pressed home | Weights and push rig. Dial gauge, force gauge | Contact travel stays at 0.30 mm or more; 0.31 calculated at worst. Seat contact 19 still closes; 0.11 calculated at worst. Movement 0.04 and 0.16 mm calculated | structure.md §2 | None | Factory type test |
| B28 | T1 | Assembled helmet with tiles | Drop | Drop rig, dummy head and tiles. High-speed camera, accelerometer | No tile comes free, no sharp edge, no live part exposed. Height none stated; 200 g is an assumption | structure.md §2, §3 | None | Factory type test |
| B29 | T1 | Tile catch | Press-home and release force, one hand, dry and damp fingers, 100 swaps | Force rig, then people. Force gauge | Calculated 29 N home (38 worst) and 6.4 N a side to release. No limit stated; RISK-22 asks for one hand | structure.md §3 | SH2-DRC-10 | Factory qualification |
| B30 | T1 | Tile catch | Fault injection: one leaf let go, broken or not home; 20 N hair pull | Dummy tile, one hook cut. Force gauge, oscilloscope | Board dark when the tile tilts; the tile stays in under the pull | structure.md §3; REQ-SKT-02 | None | Factory type test |
| B31 | T1 | Heat post, cap, pad and shell insert | Heat resistance from light board to spreader, new and after 100 swaps | One heated tile in a shell coupon. Thermocouples, power meter | At most 4.29 K/W; 3.93 calculated | structure.md §4; radial-stack.md §7 | None | Factory qualification |
| B32 | T1 | Assembled helmet, heat path | Face temperature with the six worst neighbouring tiles lit, at 25 and 30 °C | Whole helmet on a warm dummy head. Thermocouples on every face | Face never above 42 °C. Calculated 39.2 °C at 25 °C and 42.3 °C at 30 °C, which fails | CLAUDE.md §3; thermal.md §5, §7 | None | Factory type test |
| B33 | T1 | Assembled helmet, heat path | Fault injection: cap stuck, pad missing, spreader film lifted over one tile | Whole helmet on a warm dummy head. Thermocouples, oscilloscope | Face never above 42 °C, or the light is cut first | CLAUDE.md §3; thermal.md | None | Factory type test |
| B34 | T1 | Heat spreader film and overwrap | Bond peel, heat spread, no bare graphite, insulation to the outside | Coupon, then the finished shell. Peel tester, thermal camera, insulation meter | None stated | OI-SINK-01; OI-SINK-11 | None | Factory qualification |
| B35 | T1 | Fit parts: bridge, wings, wing boss, side pads, strap | Hold, release and wear of each joint; helmet does not slip or press on the ear | Force rig, then dummy heads and people. Force gauge | Wing boss: release 3 to 6 N, holds 15 N and 10 N. None stated for the rest; three parts are not designed | mechanical.md §2 | None | Factory qualification |
| B36 | T1 | Hang point in the shell | Proof load in any direction up to 45° off vertical | Loading rig on the threaded insert. Force gauge, dye check | 168 N, no damage or movement | support-arm.md §6; structure.md §6 | None | Factory type test; proof load sample in production |
| B37 | T1 | Screws and magnets near the fluxgates | Magnetic signature of each screw, goggle and shade set, fitted and moved | Assembled shell in a quiet field. Fluxgate readings, reference magnetometer | None stated. No distance is set for the shade magnets | OI-UPG-05; OI-SHELL2-07 | None | Factory type test |
| B38 | T1 | EEG board, net leads and contacts on a phantom head | Mains hum with and without mu-metal, in a 50 and 60 Hz magnetic field of 0.1, 1, 7 and 37.7 µT; then on a power bank and on a wall charger, and with a room fan at 0.5, 1 and 1.5 m | Demonstrator board; field coil. Field coil, reference magnetometer, EEG amplifier | Under 5 µVpp after the mains filter, without mu-metal, up to 37.7 µT. The field and limit are for EMC and Regulatory to confirm | SH2-DRC-16; IEC 61000-4-8, 30 A/m | None | Factory type test |
| B39 | T1 | Airflow sensors and shell | Sensor reading and module face temperature with room air at 0, 0.15, 0.3, 0.8, 1.5 and 2.5 m/s from four sides; one sensor covered; fan stopped mid-run | Assembled shell on a warm-water head form. Reference airflow meter, thermocouples, room fan | Never reads moving air when it is still. Face at most 42 °C throughout, the fan stopping included. Air speed that counts: for Safety to set | CLAUDE.md §4.2; shield-value.md §4b | None | Factory type test |
| B40 | T1 | Air openings and insert | Light through a printed insert at 660, 810 and 850 nm; air through a pair at 0.8, 1.5 and 2.5 m/s; face temperature with the openings open and taped; dripped and splashed water; radio shield across one insert | Printed coated inserts on a curved patch, then the shell. Light meter, airflow meter, thermocouples, network analyser | Face cooler with them open than taped at 1.5 m/s. No water on the boards. Light and shield limits: none stated | vents45.md; IEC 60601-1 for water | None | Factory type test |

### 2.3 EEG net

| Row | Tier | Hardware | What is tested | How connected, with what | Pass limit | Source | Existing check | Who |
|---|---|---|---|---|---|---|---|---|
| C1 | T1 | EEG net | Lead continuity and series resistance | Shorting head-form, net plug. Wire tester | At least 1 kΩ in each holder | REQ-NET-05; REQ-NET-17 | None | Factory; Depot |
| C2 | T1 | EEG net | Isolation between leads, dry and wet | Net plug, damp form. High-ohm meter | At least 10 MΩ dry, 100 kΩ wet | REQ-NET-09 | None | Factory; Depot |
| C3 | T1 | EEG net | Loop area | Drawing and field coil. Field coil, amplifier | At most 2 cm² | REQ-NET-13 | None | Factory type test |
| C4 | T1 | EEG net | Size and unit identity | Net plug. Module tester, second stage | Exact | OI-EEGNET-11 | None | Factory; Depot; Owner |
| C5 | T1 | EEG net | Fault injection: net pulled out in use | Helmet on phantom. Oscilloscope, hub log | Goggles and closed loop stop. Time none stated | electrical.md §4.5; OI-EEGNET-11 | None | Factory; Depot |
| C6 | T1 | Nine EEG channels, two amplifiers (decision G2-4) | Each channel, both chips in step | Net socket. Precision source | Match and delay none stated | G2-4; OI-FWHUB-34 | None | Factory; Depot |
| C7 | T1 | Electrodes | Impedance on a phantom | Phantom head. Impedance meter | None stated for the net | OI-EEGNET-11 | None | Factory |

### 2.4 Head board and off-head unit: power and general

| Row | Tier | Hardware | What is tested | How connected, with what | Pass limit | Source | Existing check | Who |
|---|---|---|---|---|---|---|---|---|
| D1 | T1 | USB-C input, off-head unit | Contract at each charger class; any PD charger works at reduced power | USB-C socket. PD analyser, load | About 45 to 50 W at 65 W supply; never refuses | CLAUDE.md §2.2, §4.5 | None | Factory; Depot |
| D2 | T1 | Head and off-head rails | Each rail: voltage, ripple, order, load | Rail pads. Meter, oscilloscope, load | None stated for most | electrical.md §20 | None | Factory |
| D3 | T1 | Head and off-head rails | Fault injection: rail shorted or over-voltage | Current-limited source at pad. Bench supply | No enable is granted. The cut stays latched until power is removed | electrical.md §24; safety-circuits.md §9.1 | None | Factory type test |
| D4 | T1 | 22 F energy store, off-head unit | Capacity, series resistance, discharge to safe | Store terminals. Source and load | Voltage and capacity tolerance none stated | OI-HUB-C24; OI-PWRSRC-11 | None | Factory; Depot |
| D5 | T1 | USB-C removal (decision G2-2) | Fault injection: pull the USB-C plug at full output, then cut VBUS while the plug stays in | Break-out cable with a fast switch; phantom loads on every output. Multi-channel oscilloscope | All stimulation off, immediately. Time limit none stated | G2-2; OI-PWRSRC-11; electrical.md S-6 | None | Factory; Depot |
| D6 | T1 | USB-C removal (decision G2-2) | Fault injection: PWR_FAIL# wire open, stuck high, or main MCU halted, on the head board | Series link and pad. Break-out link, oscilloscope | Outputs still stop. Requires the safety MCU to see the loss itself | G2-2, reading of this file | None | Factory |
| D7 | T1 | USB-C removal (decision G2-2) | Slow sag, short dip and chattering plug, at the USB-C end and at the head cable | Programmable supply. Programmable supply, oscilloscope | Stops cleanly and does not restart by itself. Dip tolerance none stated | OI-PWRSRC-11 | None | Factory type test |
| D8 | T1 | Main MCU, head board | Program, boot, signed image refused when altered | SWD and USB through the head cable. Programmer | Altered image refused | CLAUDE.md §23; OI-FWHUB-72 | None | Factory |
| D9 | T1 | eMMC, on the board that carries it | Read, write, two data areas, write protection | Main MCU test image. Main MCU | Separate UHDR and SHDR areas; firmware area protected | CLAUDE.md §4.1 | None | Factory; Depot |
| D10 | T1 | Radio and antennas, off-head unit | Output power, sensitivity, radio off when wired | Coax test point. Radio tester | Regional radio rules; module none selected | OI-FWHUB-43 | None | Factory; Outside laboratory |
| D11 | T1 | Encrypted link | Clear-text command refused on every transport | USB-C, Bluetooth and the head cable link. Test host | No clear path | CLAUDE.md §23; OI-SIMFW-71 | None | Factory |
| D12 | T1 | Fan and heat sink, off-head unit | Speed reading, airflow after cleaning | Assembled off-head unit. Hub reading | Follows a commanded change; returns to baseline | NP-FAI-HUB-001 | FAI-HUB-25; FAI-HUB-26 | Factory; Depot; Partner |
| D13 | T1 | Fan door and tethers, off-head unit | Finger probe, tether reach, grille slots | Hand probe. Jointed test finger, pin gauge | No contact; slots at most 6.0 mm | NP-FAI-HUB-001 | FAI-HUB-23; FAI-HUB-24; FAI-HUB-15 | Factory |
| D14 | T1 | Off-head housing and head-board cover | Dimensions, fasteners, covers, sealing | Coordinate measuring machine. As the checklist | Per item; six are gated. The checklist was written for one hub on the helmet | NP-FAI-HUB-001 | FAI-HUB-05 to FAI-HUB-22 | Factory |
| D15 | T1 | Status lights and rear control | Each light; fault light still works in stealth mode | Look and light sensor. Camera | Faults always show | CLAUDE.md §4.7 | None | Factory; Depot; Partner |
| D16 | T1 | Off-head unit and head board temperature | Each temperature sensor open and shorted; unit too hot | Sensor pads. Resistor box | Must not read cold and safe. A hot unit stops the tone | electrical.md S-4; OI-SWCI-58; split-architecture.md §4.1 | None | Factory |
| D17 | T1 | Motion sensor, if it is wanted | Reads gravity in three positions | Head board test image. None beyond the head board | None stated; one mention in the design files | electrical.md §7 | None | Factory |

### 2.5 Head board: safety cutoffs on real hardware

| Row | Tier | Hardware | What is tested | How connected, with what | Pass limit | Source | Existing check | Who |
|---|---|---|---|---|---|---|---|---|
| E1 | T1 | Safety MCU, 64-pin STM32G071 (decision G2-1) | Pin map: each function on its own pin, all ten enables off at reset | Pads, fixture. Logic analyser | No enable on an input that a divider can drive | G2-1; OI-SWCI-58; electrical.md S-1 | None | Factory |
| E2 | T1 | Safety MCU, cranial path | Permit low when undriven, in reset and at power-up | Pads, dummy load. Oscilloscope | Permit low | HUB-REQ-C06 | SH2-DRC-13; HUB-DRC-C11 | Factory; Depot |
| E3 | T1 | Safety MCU, cranial path | Fault injection: enable pull-up open; buffer supply lost | Series links. Oscilloscope | Permit low, feed off | HUB-REQ-C06; HUB-REQ-C07 | None | Factory |
| E4 | T1 | Safety MCU, cranial path | Fault injection: enable shorted to ground | Shorting relay at pad, dummy load, cover closed. Oscilloscope | Read-back cuts the 24 V feed after two wrong readings. Time none stated | HUB-REQ-C07 | None | Factory |
| E5 | T1 | Safety MCU, cranial path | Fault injection: read-back wire open | Series link. Oscilloscope | No grant. Not specified | HUB-REQ-C07 | None | Factory |
| E6 | T1 | Safety MCU, nine other enables | Fault injection: pull-up open, buffer supply lost, line shorted, MCU unpowered | Links and pads on each line, dummy loads. Oscilloscope | Output off. **No rule covers these nine today** | electrical.md S-2; OI-SWCI-27; OI-HUB-C23 | None | Factory |
| E7 | T1 | Safety MCU, all outputs | Fault injection: heartbeat stopped, corrupted, repeated | Main MCU test image; SPI series links. Oscilloscope on every output | Expires at 1.5 s; output off under 50 ms after | CLAUDE.md §4.2 | SH2-DRC-14 | Factory; Depot |
| E8 | T1 | Safety MCU, all outputs | Fault injection: main MCU held in reset or halted | SWD, reset pad. Oscilloscope | As above; goggles and DACs cleared at reset is recommended | CLAUDE.md §4.2; electrical.md §24 | None | Factory; Depot |
| E9 | T1 | Safety MCU, all outputs | Fault injection: safety MCU halted | SWD before lock; reset or clock stop after. Oscilloscope | Own watchdog resets it, outputs off. 1,000 ms nominal | OI-SWCI-49 | None | Factory |
| E10 | T1 | Safety MCU, cranial path | Fault injection: over-temperature signal from each of seven boards (decision G2-3) | Break-out in place of the node flex. Break-out board, oscilloscope | Cranial light off for hot, open and shorted, on each board alone. Time none stated | G2-3; electrical.md S-5; OI-FMEA-06 | None | Factory; Depot |
| E11 | T1 | Safety MCU, temperature inputs | Fault injection: sensor open, shorted, on wrong channel | Resistor box. Resistor box, oscilloscope | Open must be a fault, not cold. Not built | electrical.md S-4; OI-SWCI-28 | None | Factory |
| E12 | T1 | Safety MCU, charge limit | Commanded dose reaches the ceiling, direct and balanced | Session on resistor phantom. Precision current logger | 150 mC/cm² per session; 40 µC/cm² per phase | CLAUDE.md §3; NP-DT-001 §3.2.1 | None | Factory type test |
| E13 | T1 | Safety MCU, contact check | Phantom outside the contact window | Resistor box on each output. Resistor box | No grant. Limits differ: 5 kΩ or 10 kΩ. Read through the detector, with a contact that shifts the phase | electrical.md S-9 | None | Factory; Depot |
| E14 | T1 | Safety MCU, impedance inputs | Highest stimulator voltage present | Dummy load open. Oscilloscope | Input stays in rating. No protection specified | electrical.md S-12; OI-SWCI-34 | None | Factory type test |
| E15 | T1 | Goggle cutoff | Outright photic driving at 1 to 65 Hz refused | Session on goggles in dark box. Photodiode | Refused | REQ-FWHUB-65 | None | Factory; Depot |
| E16 | T1 | Goggle cutoff | Seizure pattern on Oz stops the light | Signal into net socket. Precision source, photodiode | Under 200 ms. Detector not built | CLAUDE.md §4.2; OI-FWHUB-29 | None | Factory type test |
| E17 | T2 | Tier gate | T1 unit with each T2 accessory | T2 ports. Oscilloscope | Never enabled | REQ-UPG-01; OI-UPG-01; OI-UPG-08 | None | Factory |
| E18 | T1 | AUX feed test supply (version 2) | Self-test finds each stuck, open and shorted switch, with every load fitted; dead short on each output | Break-out on each output. Oscilloscope, milliammeter | At most 10 mA into a short; no light, stimulus or heat that Safety has not accepted; six-step order | safety-circuits.md §4; split-architecture.md §9 | None | Factory; Depot |
| E19 | T1 | Safety MCU, read-backs | Normal stop at full load is not taken for a stuck switch | Longest cable and largest load. Oscilloscope | Each output is under the sense level before the second read; cut inside 50 ms | split-architecture.md §9 | None | Factory type test |

### 2.6 Accessories

| Row | Tier | Hardware | What is tested | How connected, with what | Pass limit | Source | Existing check | Who |
|---|---|---|---|---|---|---|---|---|
| F1 | T1 | Goggles | Light per zone, colour and eye | Goggle port, dark box. Radiometer, photodiode array | IEC 62471 exempt-group threshold at 50 % | CLAUDE.md §3 | None | Factory; Depot |
| F2 | T1 | Goggles | Hardware current limit alone | Head board and bare goggle board. Current probe | Holds without firmware; value none stated | CLAUDE.md §4.2 | None | Factory |
| F3 | T1 | Goggles | Drive is steady, not pulsed | Dark box. Fast photodiode | No PWM | REQ-FWHUB-105 | None | Factory |
| F4 | T1 | Goggles | Fault injection: lifted, unplugged, seat line cut | Magnet stage, break-out cable. Photodiode, oscilloscope | Light stops. Time none stated | REQ-FWHUB-21; OI-BENCH-12 | None | Factory; Depot |
| F5 | T1 | Tint lens option | Change time | Goggle port. Photometer | Flag above 3 s | durability-maintenance.md | None | Factory; Depot |
| F6 | T1 | Audio cups | Loudness limit and drive table, each cup | Ear simulator. Ear simulator, analyser | At most 85 dB SPL | REQ-AUDIO-19 | REQ-AUDIO-22 | Factory; Depot |
| F7 | T1 | Audio cups | Coil resistance, bone path, microphone power off outside its window | Cup plug. Meter, oscilloscope | Bias off; resistance none stated | REQ-AUDIO-15 | None | Factory; Depot |
| F8 | T1 | Nasal probe | Light output and duty, each side | Dark box. Reference detector | Duty at most 25 %. **No exposure ceiling exists** | OI-NASAL-02 | None | Factory; Depot |
| F9 | T1 | Nasal probe | Fault injection: no sleeve, wrong sleeve, probe pulled out | Probe port, sample sleeves. Hub reading, photodiode | No light | REQ-NASAL-07 | None | Factory; Depot |
| F10 | T1 | Nasal probe | Touch temperature | Tissue phantom. Thermocouple | 42 °C is the scalp figure; none stated here and no sensor | OI-NASAL-02 | None | Factory type test |
| F11 | T1 | Ear clip | Output current, balance, waveform | Resistor phantom. Precision logger | At most 40 mA; 40 µC/cm² per phase; 0 Hz refused | CLAUDE.md §3 | None | Factory; Depot |
| F12 | T1 | Ear clip | Fault injection: clip off, plug out, output shorted | Switch box on phantom. Oscilloscope | No grant outside 500 to 5,000 Ω; time none stated | NP-HW-VNSCLIP-001 | None | Factory; Depot |
| F13 | T1 | Ear clip | Pulse sensor | Pulse simulator. Pulse simulator | None stated | OI-VNSCLIP-05 | None | Factory; Depot |
| F14 | T1 | Stimulation pads and leads | Lead continuity, pad area, type mark | Lead plug. Meter, gauge | Area 25 cm², provisional | OI-ART-11 | None | Factory; Depot |
| F15 | T1 | tDCS output | Current, ramp, delivered against commanded | Resistor phantom. Precision logger | At most 2 mA; ramp 30 s | CLAUDE.md §3 | None | Factory; Depot |
| F16 | T1 | BES output | Current, frequency, charge balance | Resistor phantom. Precision logger | At most 1 mA; 0.5 to 40 Hz; 40 µC/cm² per phase | CLAUDE.md §3 | None | Factory; Depot |
| F17 | T1 | tDCS and BES outputs | Fault injection: pad lifts, plug pulled, smaller pad fitted, output stage stuck at full | Switch box on phantom. Precision logger, oscilloscope | Must stop. Pad-lift and stuck-output controls are not built | OI-FMEA-05; OI-ART-11 | None | Factory; Depot |
| F18 | T1 | Vibration pad | Displacement, temperature, sound | Vibration port, tissue phantom. Accelerometer, thermocouple | None stated | OI-ACC-11; OI-ACC-12 | None | Factory; Depot |
| F19 | T1 | Vibration pad | Fault injection: drive stuck on | Vibration port. Oscilloscope | None stated. No safety line exists | OI-HLIM-15 | None | Factory type test |
| F20 | T1 | Accessory cables | Continuity, flex life, pull | Wire tester, flex rig. Wire tester, cycler | None stated for most | electrical.md §25 | None | Factory qualification |
| F21 | T1 | USB-C cable and charger | Bought to USB rules; check at receipt | USB-C. PD analyser | USB rules | CLAUDE.md §2.2 | None | Factory |
| F22 | T1 | Module tester, owner version | Reference plug, no light, no drive on contacts 17, 18, 20 | Dummy tile. Meter, photodiode | At most 1 V on VLED+; no conductor on the three contacts | module-tester.md MT-5, MT-12 | None | Factory |
| F23 | T1 | Module tester, Depot version | Fault injection: cover opened at full output; each switch welded in turn | Lit tile. Radiometer, oscilloscope | Exempt Group outside; dark time none stated | IEC 62471; module-tester.md MT-17 | None | Factory; Depot at each calibration |
| F24 | T1 | Case and dock | Fit, clear of live contacts | Hand. Gauge | None stated | NP-ART-001 | None | Factory |
| F25 | T1 | Eye-open sensor in each goggle | Fault injection: eye open, closed, absent, wet lid, lens in front; sensor blocked, open, shorted, unpowered | Eye form on a stage, dark box. Photodiode, resistor box | Light stops for every unsafe or unreadable case. Threshold and time none stated. Telling an open eye from a lid is not shown for either candidate | CLAUDE.md §4.2; safety-circuits.md §6 | None | Factory; Depot |
| F26 | T1 | Goggle joint and plug, detachable | Attach, hold, release and cycle life; fault injection: detach at full output | Force rig, break-out cable. Force gauge, photodiode | Light stops at once and cannot return without the seat signal. Forces none stated | mechanical.md §2; decisions-needed.md D27 | None | Factory qualification |
| F27 | T1 | Shades, rim guard and lanyard | Shade hold, light leak round the opaque shade, guard fit, lanyard gives way | Dark box, force rig. Photometer, force gauge | None stated | OI-FWHUB-35 | None | Factory qualification |
| F28 | T1 | Ear cup mount and arm, detachable | Attach, hold, release, cycle life, press on the ear | Force rig, dummy ear. Force gauge | None stated | OI-AUDIOHW-05 | None | Factory qualification |
| F29 | T1 | Nasal Y-junction and depth stops | Pull, stop cannot slip or come off, depth of each ring | Nose form, force rig. Force gauge, pin gauge | 15, 20 and 25 mm; pull none stated | OI-NASAL-05; OI-NASAL-09 | None | Factory qualification |
| F30 | T1 | Box contents and consumables | Goods-in check: spare lace, covers, brush, cloths, humidity card, hydration caps, gel tips | By hand against the drawing. Gauge | Right part, sealed, in date. No specification for any of them | commercial-model.md §2.1 | None | Factory |
| F31 | T1 option | Support arm | Load test, tip-over, coupler opens in any direction, life | Loading rig, lightest allowed desk. Force gauge, protractor | 118 N at the arm tip; coupler opens between 28 and 42 N; cycles none stated | support-arm.md §3, §5 | None | Factory; every coupler tested |

### 2.7 T2 accessories and drivers

| Row | Tier | Hardware | What is tested | How connected, with what | Pass limit | Source | Existing check | Who |
|---|---|---|---|---|---|---|---|---|
| G1 | T2 | Cervical accessory | Heart-rate step cuts the output | Pulse simulator, phantom. Oscilloscope | Detects within 18 s; cuts under 100 ms after detection | REQ-CVNS-09 | FAI-CV02 | Factory; Depot |
| G2 | T2 | Cervical accessory | Electrode placement and contact | Neck form. As the checklist | As the checklist | NP-HW-CVNS-001 | FAI-CV01 | Factory |
| G3 | T2 | Cervical accessory | Output current | Phantom. Precision logger | No current-sense input found | electrical.md §22.3 | None | Factory; Depot |
| G4 | T2 | TMS coil and driver | Coil temperature, field, noise protection | Coil bench. Field probe, thermocouple | 42 °C coil; 0.1 to 0.5 T | OI-PWR-02; OI-PWRTH-01 | None | Factory type test |
| G5 | T2 | TMS coil and driver | Cancellation off before a pulse | Field coil. Oscilloscope | Off 5 ms before, held 50 ms | CLAUDE.md §4.2 | None | Factory type test |
| G6 | T2 | 21-channel cap | Isolation and series resistance | Cap plug. Wire tester | None stated | OI-TCAP-06 | None | Factory; Depot |
| G7 | T2 | 21-channel cap and amplifier | Signal to noise | Phantom head. EEG amplifier | At least 20 dB | NP-FW-HD-001 | FAI-HD04 | Factory |
| G8 | T2 | Focused tDCS | Focus and current share | Saline phantom. Probe array | FWHM at most 25 mm; current ±5 % | NP-FW-HD-001 | FAI-HD03 | Factory type test |
| G9 | T2 | 21-channel tACS driver | Current, balance, fault cut | Resistor phantom. Precision logger | At most 4 mA; 40 µC/cm² per phase | CLAUDE.md §3; OI-TACSDRV-01 | None | Factory; Depot |

### 2.8 Head cable, head board and off-head unit

| Row | Tier | Hardware | What is tested | How connected, with what | Pass limit | Source | Existing check | Who |
|---|---|---|---|---|---|---|---|---|
| H1 | T1 | Head cable | Order, resistance and insulation of 14 contacts and the shield | Both plugs. Wire tester, micro-ohmmeter | Calculated drop 0.22 V at 0.8 m and 0.35 V at 1.5 m, at 2.1 A. No limit stated | split-architecture.md §4.1, §4.2 | None | Factory; Depot |
| H2 | T1 | Head cable | Flex life, pull, crush and heating at both strain reliefs | Flex and pull rigs. Cycler, force gauge, thermocouple | None stated | split-architecture.md §4 | None | Factory qualification |
| H3 | T1 | Head cable, break-away at the head | Release force in every direction, worn on a dummy neck; clothing clip lets go | Force rig, dummy head and neck. Force gauge | Above the hanging cable, about 0.2 N; the upper figure is for Safety and has no source | split-architecture.md §4.4 | None | Factory qualification; sample in production |
| H4 | T1 | Head cable | Fault injection: each conductor open; shorted to its neighbour, to 24 V and to return | Fault box in the cable, loads on every output. Oscilloscope | Outputs stay off or stop; nothing on the head left unsafe | split-architecture.md §4.6 | None | Factory type test |
| H5 | T1 | Power-present tone, USB_OK | Fault injection: stuck, wrong frequency, steady voltage, noise from the data pair; no PD contract; unit too hot | Break-out cable, signal source, USB-A cable. Oscilloscope | Outputs stop, and no start without a contract | split-architecture.md §4.1; safety-circuits.md §3 | None | Factory; Depot |
| H6 | T1 | Head cable | Fault injection: plug pulled at full output, straight and slowly; part-mated | Slow-pull stage, loads on every output. Multi-channel oscilloscope | All outputs off. Under 50 ms is recommended for the whole chain, not decided. Cut end not left live | split-architecture.md §4.4; G2-2 | None | Factory; Depot |
| H7 | T1 | Head cable, link and USB pair | EEG noise with the link, tone and USB at full use, and with a radio beside the cable | Whole helmet on phantom head. EEG amplifier, RF source | Under 5 µVpp | NP-DRV-SHELL-002 | SH2-DRC-16 | Factory type test |
| H8 | T1 | Head cable link | Clear-text, replayed and foreign-unit messages refused; swap of the off-head unit | Break-out cable. Test host | No clear path; no stop signal depends on the link | CLAUDE.md §23; split-architecture.md | None | Factory |
| H9 | T1 | Head board power input | Fault injection: over-voltage, short on each branch, over-voltage gone again | Bench supply on the cable contacts. Oscilloscope | Cut stays latched until 24 V is removed; safety rail never above 5 V | safety-circuits.md §9.1; split-architecture.md §9 | None | Factory type test |
| H10 | T1 | Off-head unit | Surface temperature at the T1 peak: on a desk, on a belt under clothing, fan stopped | Load on the cable. Thermocouples | 42 °C is recommended as the limit, not decided. A hot unit stops the tone | split-architecture.md §6.2 | None | Factory type test |
| H11 | T1 | Off-head unit and head-board cover | Drop, belt clip hold, spray, cover comes off only with a tool | Drop rig, spray room. Gauge, IPX rig | None stated | split-architecture.md §6.2 | None | Factory qualification |
| H12 | T1 | Head isolators | Insulation between cable side and head side | Cable contacts against head ground. Insulation tester | Set by Regulatory once the barrier's place is decided | OI-PWRSRC-10 | None | Factory |
| H13 | T1 | Head hold-up capacitor | eMMC closes its write after the cable is pulled; no output is fed | Break-out cable, write running. Oscilloscope | About 20 ms at 2 W, calculated. No output sees it | split-architecture.md §4.4 | None | Factory type test |

## 3. How the safety cutoffs are tested

**Fault-injection rows:** A12, A13, A14, A19, B5, B6, B7, B8, B9, B18, B30, B33, B39, C5, D3, D5, D6, E3, E4, E5, E6, E7, E8, E9, E10, E11, F4, F9, F12, F17, F19, F23, F25, F26, H4, H5, H6, H9.

1. **The safety MCU is never bypassed.** Each test runs with it fitted, running its production firmware, and owning the enables. The test breaks something around it and watches the outputs.
2. **Real path, dummy body.** Electrical outputs drive a resistor phantom that must pass the real contact check. Light outputs run in a closed box. No person is connected in any row.
3. **A test may remove power or simulate a failure. It may not add a way to grant one.** Rows E4 and E6 short an enable to ground on purpose, because that is the fault under test. The short comes from the fixture. It is never a switch, jumper or command in the product.
4. **Time is measured from the fault to the output,** not to the enable line, with every output on its own channel. Detection time and cutoff time are both recorded.
5. **Bench mode never reaches the safety MCU** and unlocks nothing in it (`NP-FW-BENCH-001`).
6. **No limit is relaxed to make a test possible.** The one lowered setting, the tile's over-temperature threshold, moves toward safe.

### 3.1 USB-C and cable removal (rows D5 to D7, H4 to H6, decision G2-2)

| Step | Fault | What must be seen | Open |
|---|---|---|---|
| 1 | Cable pulled by hand at full output of each modality in turn, and with several at once | Every output off | The time limit. The decision says "immediate" with no number |
| 1a | Head cable pulled at the head, at full output | Every output off, and the cut end dead | The same time limit |
| 2 | VBUS cut by a fast switch with the plug still in | Same result, so that the stop does not depend on the plug's shape | – |
| 2a | `USB_OK` held steady, high and low, with 24 V still present | Every output off | The detector's time |
| 3 | `PWR_FAIL#` open or stuck high | Outputs still off | Needs a second way to notice. An open wire should read as "power lost" |
| 4 | Main MCU halted, then the cable pulled | Safety MCU cuts alone | Needs the signal at both MCUs |
| 5 | Slow sag, short dip, chattering plug | One clean stop. No restart without a new run command | How long a dip may be ignored |
| 6 | 22 F store full, at the end of its tolerance | Outputs off while the store is still charged. The store then empties to a safe level | Store voltage is unknown |

Run step 1 with the store full. A nearly empty store would hide the fault that the decision removes: today the store keeps feeding the outputs.

### 3.2 Over-temperature signal (rows B9 and E10, decision G2-3)

| Step | Fault | What must be seen | Open |
|---|---|---|---|
| 1 | One board heated slowly past the trip point | Cranial light off through the safety MCU, with the main MCU and cluster controller halted | Trip point and its tolerance. It must hold the 42 °C face limit |
| 2 | Same, each of the seven boards alone | Same, on each | Whether the seven signals are separate or share one line |
| 3 | Signal wire open, at the tail and in the node flex | Reads as hot | The circuit must be fail-safe: a healthy board actively says "cool" |
| 4 | Signal wire shorted to ground, to 3.3 V, to its neighbour | Reads as hot, or is found by a self-test before a session | One of the two shorts will look healthy in any simple circuit |
| 5 | Sensor open and shorted | Reads as hot | Sensor type |
| 6 | Board 3.3 V lost | Reads as hot | – |
| 7 | Board cooled again | Stays off until a new, deliberate start | Restart rule |

If the seven signals share one line, a stuck line on one board could hide the other six. **Recommend** a self-test of each board before a session, in either layout. Safety decides.

## 4. Rules for test access

- **Factory and Depot only.** No test point is reachable without opening the head-board cover, the off-head unit or the shell.
- **Debug ports are locked after programming** on production units. Rows that need SWD run before the lock, or stop the processor through its reset or clock instead.
- **A pad on an enable line is a hazard as well as a test point.** Use bare copper pads, no header, spaced away from ground, under the sealed cover, with the pull-up close by. Safety reviews each one.
- **Series links for breaking a net** are 0 Ω parts or cuttable tracks. Fit them only where an open link fails safe, or on factory panels.
- **Pads on EEG and photodiode nets** add leakage and pick up noise. Keep them small, guarded and on the output side of the amplifier.
- **The connector is the first test point.** Dummy tiles, a dummy net and break-out cables reach most nets without any pad.

## 5. What each board must add

This is the list for the schematic sessions.

### 5.1 Head board

| Access | Nets | For rows |
|---|---|---|
| Pads | All ten `EN#` lines and all ten permits after their buffers | E1 to E7 |
| Pads | `PBM_CRANIAL_RB`, `VAULT_FEED_EN`, 24 V feed before and after its switch | E2 to E5 |
| Series link | Pull-up supply, buffer supply, `PBM_CRANIAL_RB` | E3, E5, E6 |
| Pads and link | `V24_HEAD`, `PWR_BAD`, `PWR_FAIL#` (one link to each MCU), tone detector output, stop latch, over-voltage latch | D5 to D7, H4 to H9 |
| Pads | AUX rail and its five sense lines | E18, E19 |
| Pads | Cable side and head side of the isolators, hold-up rail | H12, H13 |
| Pads and link | Over-temperature input or inputs from the shell | E10 |
| Pads and link | Heartbeat SPI, four lines | E7 |
| Pads | Reset and clock of both MCUs, SWD of both, boot pins | D8, E8, E9 |
| Pads | Each rail with a ground beside it | D2, D3 |
| Series link | Every temperature input | D16, E11 |
| Pads | Every impedance input, on the MCU side of its protection | E13, E14 |
| Pads | Delivered-current sense of each stimulation output; DAC output and clear | F11, F15 to F17 |
| Pads | `SAFE_EN[n]`, both cluster I2C buses, `SYNC` | B4, B12 |
| Pads | Microphone bias, goggle permit and seat lines, sleeve lines, vibration drive | F4, F7, F9, F18 |
| Pad | Motion sensor bus, if the sensor is wanted | D17 |

**Off-head board:** pads on `VBUS`, contract-valid, tone gate, store voltage, store discharge path and the unit's temperature sensor (D1, D4 to D7, H5, H10); a coax point in each antenna path (D10).

### 5.2 Cluster board, seven alike

The board is screwed behind the socket frame. **Test it before the frame goes into the shell.** Afterwards only the tail and the sockets reach it.

| Access | Nets | For rows |
|---|---|---|
| Pads | `ALL_SEATED`, seat-gate output, three-input gate output, input of the 24 V switch, switched 24 V | B4, B5, B7, B8 |
| Pads | Eight `SEAT#` inputs, self-test output | B11 |
| Pads | Over-temperature sensor node and output, and a marked place to apply heat | B9 |
| Pads | Amplifier outputs, reference, at each local analogue area | B10 |
| Pads | 3.3 V, 24 V and return, with sense pairs | B8, B13 |
| Pads | SWD and reset of the controller | B12 |
| After assembly | The over-temperature signal needs a self-test the hub can start, or it can never be checked again in service | E10 |

### 5.3 Tile board

| Access | Nets | For rows |
|---|---|---|
| Pad | UPDI, locked after programming | A14 |
| Pads | Gate and current-sense node of each channel | A5, A7, A8 |
| Pad and factory-panel link | `NTC` | A4, A13 |
| None needed | Everything else is on the 20 contacts | A1 to A3 |

### 5.4 Wiring node (PAN), its flex and the head cable

| Access | Nets | For rows |
|---|---|---|
| Pads | Amplifier SPI, both chip selects, shared clock, start, `DRDY#` | B15, C6 |
| Pads | Reference drive, guard | B15 |
| Built-in | Input short and test signal inside the amplifier; one known resistor in a dummy net plug | B15, C1 |
| Pads | I2C and identity memory | B16 |
| Break-out | A substitute for the node flex with every conductor brought out | B6, B17, B18, E10 |
| Break-out | A head cable with every conductor brought out and a switch in each | D5, D7, H1, H4 to H6, H8, H13 |

### 5.5 Accessory and tester boards

| Board | Access | For rows |
|---|---|---|
| Goggle driver | Current sense and reference of each driver group, permit, seat lines, eye-open sensor output | F1, F2, F4, F25, F26 |
| Every accessory plug | ID contact, presence line | C4, F9, F12, F14 |
| Vibration driver | Supply link, output | F18, F19 |
| Module tester, Depot version | A pad on each cover switch | F23 |

## 6. Gaps

- **No bench rig is specified.** `OI-SIMFW-10` is the nearest item. This matrix needs an owner and a rig design: dummy tile, dummy net, resistor phantom, dark box, warm dummy head, loading rig and break-out boards.
- **Limits missing where they matter most:** time to stop after USB-C removal, over-temperature trip point and time, time from a lifted tile to dark, nasal exposure, vibration, lifted-pad cutoff, the cable's break-away force, and the drop height.
- **Nine of ten enables** have no rule for the faults in E6 (S-2). The test can be run, but nothing says what passes beyond "off".
- **Not testable because not built or designed:** Oz halt (E16), delivered-current check (F17), motion sensor (D17), three of the fit parts (B35), all accessory plugs, and the T2 rows for TMS and the tACS driver.
- **Findings with no open item:** S-8, S-9 and S-14. The bench cannot close S-9, because two limits conflict.
- **New open items needed for:** test access as a schematic requirement, the bench rig, the time limit for G2-2, and the trip point and self-test for G2-3.
- **Expected to fail as designed today:** B32 at 30 °C, by 0.3 °C (calculated). B26 passes at worst case by only 0.01 mm, on assumed tolerances.
- **The mapping of tests to partners** was not checked with Service.

## 7. Questions for the principal

They are in [module-tester.md](module-tester.md) §12, one list for all three files.
