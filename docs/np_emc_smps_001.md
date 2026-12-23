# STM32N657 Core Converter — External Parts, Noise Analysis and Bench Test Procedure

**Project:** NeurOne

**Document:** NP-EMC-SMPS-001

**Revision:** 4

**Date:** 2026-12-23

**Status:** DRAFT — paper analysis and a procedure that has **never been run. This document contains no measured data**, and nothing in it may be quoted as a measurement.

**Effective Date:** —

**Author:** NeurOne EMC / Hardware Engineering

**Approved By:** — (pending Electrical review; the owner of `OI-FWHUB-58`)

**References:** ST documents, cited by revision, table and page and not held in this repository: [DS14791 Rev 12](https://www.st.com/resource/en/datasheet/stm32n657x0.pdf) (STM32N657 datasheet), [RM0486 Rev 5](https://www.st.com/resource/en/reference_manual/rm0486-stm32n647657xx-armbased-32bit-mcus-stmicroelectronics.pdf) (reference manual), [AN5967 Rev 7](https://www.st.com/resource/en/application_note/an5967-getting-started-with-stm32n6-mcus-hardware-development-stmicroelectronics.pdf) (hardware design guide), [ES0620 Rev 5](https://www.st.com/resource/en/errata_sheet/es0620-stm32n6xxxx-device-errata-stmicroelectronics.pdf) (errata), [UM3417 Rev 4](https://www.st.com/resource/en/user_manual/um3417-stm32n6-nucleo144-board-mb1940-stmicroelectronics.pdf) (Nucleo board); TI [SBAS499C](https://www.ti.com/lit/ds/symlink/ads1299.pdf) (ADS1299 datasheet), [SLAU443B](https://www.ti.com/lit/ug/slau443b/slau443b.pdf) (ADS1299 evaluation kit), [SWRS284C](https://www.ti.com/lit/ds/symlink/cc3351.pdf) (CC3351 datasheet); [`NP-HW-HUB-001`](np_hw_hub_001.md) §7.4; [`NP-DRV-SHELL-002`](np_drv_shell_002.md) §9, §11; [`NP-EMC-CAV-001`](np_emc_cav_001.md) §5; [`NP-EMC-EMIRR-001`](np_emc_emirr_001.md) §6; [`docs/reference/hardware-detail.md`](reference/hardware-detail.md) §4.1

**Related Issues:** GitHub PR [#1558](https://github.com/stevehickman/NeuroPulse/pull/1558) (the provisional choice)

**Gate:** N/A — informs `OI-FWHUB-58` (a); sets nothing in firmware

**IEC 62304 Class:** N/A (hardware analysis; no device software)

**Supersedes:** None — new document

**Parent Document:** `NP-HW-HUB-001`

---

## 1. The two questions, answered

[The principal](GLOSSARY.md#the-principal) provisionally chose the [STM32N657](GLOSSARY.md#stm32n657)'s own switching converter to supply its core
(2026-12-23, `OI-FWHUB-58` (a)), and asked for two things to be confirmed.

| Question | Answer |
|---|---|
| 1. *"The coil and capacitors follow ST's reference design and handle the 789 mA maximum."* | **ST's reference parts carry the load on paper. Our board is not confirmed**: it has no schematic, and no part has been selected. **The figure to design to is 1,051 mA, not 789 mA** (§2.1). The peak coil current is about 1.17 A, against a coil ST asks to saturate above 3 A and a converter ST rates at 2.2 A |
| 2. *"The switching frequency and its harmonics don't upset the [EEG](GLOSSARY.md#eeg) or the radios."* | **Not confirmed. It needs hardware.** The analysis finds no reason to reject the converter. It does find that frequency separation cannot be relied on for either the EEG or the radios (§3.2, §3.5), so only filtering, layout and a measurement can settle it. The procedure is §4 |

**Nothing found makes the converter unsuitable.** One ST erratum, with no workaround, restricts the firmware when the
converter is used (§2.6).

---

## 2. Question 1: the coil, the capacitors and the current

### 2.1 The right maximum current is 1,051 mA

The 789 mA figure is from DS14791 Table 34 (p. 149), which is measured with an **external** core supply. ST publishes a
separate table for the core fed by the **internal** converter, Table 35 (p. 150), and its maxima are higher:

| 600 MHz, VOS low, all peripherals enabled, code in [ITCM](GLOSSARY.md#tcm), HSI | Typical | Maximum, [junction](GLOSSARY.md#junction-temperature) 125 °C | Source |
|---|---:|---:|---|
| Core current, external supply | 143 mA | 789 mA | Table 34, p. 149 |
| **Core current, internal converter** | **141.2 mA** | **1,051.3 mA** | Table 35, p. 150 |
| Current into the converter at 1.8 V (`VDDSMPS`) | 78.54 mA | 643.8 mA | Table 40, p. 155 |

ST does not explain why the maxima differ. The highest figure in Table 35 is 1,102.1 mA, at 800 MHz and VOS high, which
[NeurOne](GLOSSARY.md#neurone) does not use.

**What else is on the converter's output.** ST's core current is the sum of `VDDCORE` and `VDDCSI` (p. 138), so the camera
interface's supply, which ST's example connects to `VDDCORE` (AN5967 Figure 6, p. 12), is already counted. Nothing else on
the chip is listed there. Nothing else on the board may be connected to it without redoing §2.3.

**What the figure leaves out.** ST measures with a CoreMark program (p. 146). The datasheet gives no current with the
part's neural processor running. NeurOne's firmware does not use it; if that changes, §2.3 is redone.

### 2.2 What ST specifies

| Item | ST's value | Source |
|---|---|---|
| Converter's maximum output current | 2,200 mA | DS14791 Table 29, p. 144 |
| Reference switching frequency | 2.4 MHz typical; **no minimum or maximum given** | Table 29, p. 144 |
| Output ripple | 30 mVpp maximum, noise above 50 to 100 MHz excluded | Table 29, p. 144 |
| Load step, 1 A in 500 ns | 40 mV maximum | Table 29, p. 144 |
| Input, `VDDSMPS` | 1.62 to 1.89 V; the absolute maximum is also 1.89 V | Table 25, p. 141; Table 22, p. 139 |
| Output at VOS low | 0.782 to 0.842 V | Table 25, p. 141 |
| Coil | 1 µH ±20 %, saturation current above 3,000 mA, DC resistance below 0.06 Ω | AN5967 Table 6, p. 14 |
| Coil parts ST names | DFE201612P-1R0M or TFM322512ALVA1R0MTAA | AN5967 Table 6, p. 14 |
| Output capacitors | 4 × 15 µF, 6.3 V, X5R, ±20 % ceramic | AN5967 Table 6, p. 14 |
| Switch-node damper | 2.2 nF (50 V, X7R, ±10 %) with 2 Ω | AN5967 Table 6, p. 14 |
| `VDDSMPS` capacitors | 2 × 10 µF + 2 × 1 µF + 2 × 100 nF | AN5967 Table 6, p. 13 |
| `VDDCORE` capacitors | 1 µF at each pin | AN5967 Table 6, p. 14 |

ST's own documents disagree on the coil: DS14791 §3.4.4 (p. 26) says 0.9 µH typical, while DS14791 Table 28 (p. 143) and
AN5967 say 1 µH. This document uses 1 µH, the value in the design guide and in its circuit.

### 2.3 Worked check

The peak-to-peak coil ripple of a step-down converter is ΔI = V_out × (1 − V_out / V_in) / (L × f). The worst case takes
the highest V_in (1.89 V), the highest V_out (0.842 V), the lowest coil value (0.8 µH, −20 %) and 2.4 MHz.

| | Typical | 789 mA | **1,051 mA** | ST's limit |
|---|---:|---:|---:|---|
| Ripple ΔI | 0.19 A | 0.24 A | **0.24 A** | — |
| Peak coil current, I + ΔI/2 | 0.23 A | 0.91 A | **1.17 A** | > 3 A coil saturation |
| RMS coil current, √(I² + ΔI²/12) | 0.15 A | 0.79 A | **1.05 A** | none given |
| Load against the converter's rating | 6 % | 36 % | **48 %** | 2.2 A |
| Heat in a 0.06 Ω coil | 1.4 mW | 38 mW | **67 mW** | — |

- **The unstated frequency tolerance does not change the answer.** The peak would reach 2.2 A only if the converter ran at
  about 0.25 MHz, a tenth of its stated frequency.
- **Output capacitors.** Ripple current is 0.07 A RMS in total. The ripple voltage from the capacitance alone is about
  0.3 mV at 48 µF (−20 %) and 0.4 mV at 30 µF, far below ST's 30 mVpp. The capacitance is there for load steps and loop
  stability, for which ST gives no minimum, so it is not reduced on the strength of this figure.
- **Input capacitors** carry about 0.53 A RMS, the largest capacitor current in the circuit.
- **Damper resistor.** It dissipates C × V² × f, about 21 mW at 1.89 V and 2.4 nF.

### 2.4 Selection criteria

These are for Electrical to apply when the schematic is drawn. Each row says why it is there.

| Part | Criterion | Why |
|---|---|---|
| Coil, inductance | 1 µH ±20 % | ST's value. The converter's control loop is ST's and its stability range is not published, so the value is not varied |
| Coil, saturation current | > 3,000 mA | ST's value; 2.6 times the 1.17 A peak of §2.3 |
| Coil, DC resistance | < 0.06 Ω | ST's value |
| Coil, heating current | ≥ 1.05 A RMS at the highest temperature beside the processor inside the hub | §2.3. ST gives no figure. That local temperature is not known (`OI-PWR-14`) |
| Coil, construction | Magnetically shielded | §3.4: an unshielded coil couples its field into nearby loops |
| Output capacitors | 4 × 15 µF, 6.3 V, X5R or better, ±20 % | ST's value. Read the capacitance left at 0.84 V, at temperature and after ageing from the maker's data, and record it; ST gives no minimum to compare it with (`OI-EMCSMPS-01`) |
| Input capacitors | ST's set, with a combined ripple rating ≥ 0.53 A RMS at 2.4 MHz | ST's value and §2.3 |
| Damper resistor | Rated for ≥ 21 mW at temperature | §2.3 |
| 1.8 V supply to `VDDSMPS` | Never above 1.89 V, tolerance, ripple and overshoot included; ≥ 644 mA for the converter alone | Tables 22, 25 and 40. Above 1.89 V is outside the absolute maximum. ST's example uses a 3 A supply (AN5967 Figure 6) |

**Example parts.** ST names the two coils in §2.2. Their datasheets were not read, because the makers' sites could not be
reached when this was written, so neither is confirmed here against the table above. No capacitor part is named, for the
same reason.

### 2.5 Heat

| | Into the converter | Out to the core | Lost |
|---|---:|---:|---:|
| Typical | 141 mW | 114 mW | **27 mW** |
| Maximum, junction 125 °C | 1,159 mW | 852 mW | **307 mW** |

These come from Tables 35 and 40 at 1.8 V in and 0.81 V out. The maxima of two tables need not be from the same part, so
307 mW is an estimate, and ST's efficiency curve (Figure 18, p. 145) suggests less loss, at about 85 % near 1 A. For
comparison, a linear regulator from 1.8 V would lose about 142 mW at 143 mA and 781 mW at 789 mA. So the converter
is the cooler choice at both ends, but its loss at the hot extreme is not negligible. The figures are carried to
`OI-PWR-14`.

### 2.6 An erratum the firmware has to respect

ES0620 §2.2.15 (p. 9): with the internal converter in Run mode, a software reset of the backup domain (`VSWRST` in
`RCC_BDCR`) makes the core voltage drop, and it does not recover when the reset is released. ST gives **no workaround**,
and the table on p. 2 lists it for silicon revisions Z, B and X. NeurOne's firmware does not use `VSWRST` today (searched
2026-12-23, vendor headers excluded). A CI gate now holds that (`scripts/check-n657-errata.ts`,
NP-SW-CI-001 §4.22). Whether ST's boot ROM ever sets it is open (`OI-EMCSMPS-04`).

### 2.7 What stays open until there is a schematic and a layout

- The parts themselves, and their datasheet figures at temperature and voltage.
- The supply that makes 1.8 V. **Choosing the internal converter does not remove every other regulator:** ST's example
  feeds it from a separate 3 A switching supply. That supply is a second noise source.
- The area of the loop from the input capacitors through the converter to ground, and where the coil sits.
- The core voltage at the pins under real load steps, which only a board can show.

---

## 3. Question 2: noise, on paper

### 3.1 Where the parts are

The converter is on the Hub [PCB](GLOSSARY.md#pcb), in the [control hub](GLOSSARY.md#control-hub), with the
[Bluetooth](GLOSSARY.md#bluetooth) and [Wi-Fi 6](GLOSSARY.md#wi-fi-6) radios and their antennas. The
[ADS1299](GLOSSARY.md#ads1299) converters that digitise the [EEG](GLOSSARY.md#eeg) are at the posterior aggregation node in
the helmet (`OI-HUB-C16`), joined to the hub by supply, ground and [SPI](GLOSSARY.md#spi). So the EEG is exposed mainly through
shared supply and ground, and the radios mainly by being close.

### 3.2 Aliasing into the EEG: frequency separation cannot be relied on

The ADS1299 samples at f_MOD = f_CLK / 2 = 1.024 MHz (SBAS499C p. 24). Its digital filter removes almost everything
**except** near multiples of f_MOD, where the passband repeats, and TI says the input filter has to deal with those
frequencies (p. 26). At 500 samples per second the passband is 131 Hz wide (−3 [dB](GLOSSARY.md#db), p. 17). A converter harmonic is a
problem only if it lands within a few hundred hertz of a multiple of 1.024 MHz.

| Harmonic of 2.4 MHz | Frequency | Nearest multiple of f_MOD | Distance | Change in the converter's frequency that would align them |
|---:|---:|---:|---:|---:|
| 1 | 2.4 MHz | 2.048 MHz | 352 kHz | 14.7 % |
| 2 | 4.8 MHz | 5.120 MHz | 320 kHz | 6.7 % |
| **3** | **7.2 MHz** | **7.168 MHz** | **32 kHz** | **0.44 %** |
| 4 | 9.6 MHz | 9.216 MHz | 384 kHz | 4.0 % |
| **5** | **12.0 MHz** | **12.288 MHz** | **288 kHz** | **2.4 %** |

- **At exactly 2.4 MHz the fundamental is harmless.** The digital filter alone reduces it by about 195 dB (TI's Equation 7,
  p. 25, with 2048 for 500 samples per second).
- **The third harmonic can fold straight into the EEG band.** It needs a shift of only 0.44 %. The ADS1299's own internal
  clock is ±0.5 % at 25 °C and ±2.5 % over temperature (p. 10), and ST gives no tolerance at all for the converter. Some
  units will align, or drift through alignment as they warm, and then the digital filter gives no protection.
- **What is left is analog.** For noise arriving at the electrode input, the amplifier's bandwidth at a gain of 24 is 27 kHz
  (Table 5, p. 23). Extended as a single pole, that is about 48 dB at 7.2 MHz. TI does not publish the roll-off that far,
  so this is an assumption (UC-453). Noise arriving through the supply, the reference or ground does not pass through the
  amplifier, so this figure does not apply to it.

**Design consequence.** The input filter (a capacitor across each input pair, SBAS499C p. 68) and the filter on the ADS1299's
analog supply have to be sized for multiples of 1.024 MHz. Neither is designed yet (`OI-EMCSMPS-03`).

### 3.3 Low-frequency content: the processor's load, more than the converter

**Light load.** ST does not describe pulse skipping by that name. It does describe a low-power mode for Stop
(RM0486 p. 358) and a debug register with a "Normal mode" and a "forced [PWM](GLOSSARY.md#pwm) mode" (`SDFPWMEN`, p. 408), which suggests that
Normal mode may not switch at every cycle under light load. ST does not say when. If the converter delivered charge in
bursts and stayed inside its 30 mVpp ripple limit, the burst rate would be I / (C × ΔV). At the lowest typical current in
Sleep, 41.3 mA (Table 42, p. 157), that is about 15 kHz, which the ADS1299's filter reduces by about 119 dB
(C taken as 90 µF: the four output capacitors and 1 µF at each of the nine `VDDCORE` pins, p. 87, at +20 % and rounded up).
Reaching 250 Hz would take a core current below about 0.7 mA, far less than the core draws even in Stop (8.6 mA, Table 44,
p. 158). So bursts are not expected in the EEG band. This rests on the ripple limit holding in that mode, so §4 checks it.

**Load changes.** The current drawn from 1.8 V moves between about 36 and 79 mA (typical) as peripherals switch on
(Table 40). The firmware's own rhythm falls inside the EEG band: the 200 ms heartbeat is 5 Hz. That modulation reaches the
shared supply **whichever way the core is fed**, because it is the load and not the converter. It is smaller with the
converter (42 mA at 1.8 V) than with a linear regulator (76 mA). It matters for the test: comparing the two supplies while
the load varies would not show it, so §4 also holds the load steady.

**Through the ADS1299's analog supply** at these low frequencies the part protects itself well. Rejection is 96 dB at
50 and 60 Hz (p. 9), and TI's curve rises with gain by the same factor as the gain, so it is read here as referred to the
input (Figure 8, p. 13). It would take about 63 mVpp on the analog supply to appear as 1 µVpp of EEG.

### 3.4 How it can get there

| Path | To | What limits it | State |
|---|---|---|---|
| Ripple on the 1.8 V input, back to the supply shared with the helmet | EEG | Input capacitors; a separate, filtered analog supply at the ADS1299 | Neither supply is designed |
| Current in shared ground between the hub and the helmet | EEG | Closing the converter's current loop on the Hub PCB; `VSSSMPS` joined to ground as ST requires (AN5967 p. 13) | Layout |
| SPI lines carrying hub ground noise to the ADS1299 | EEG | Ground reference and filtering at the helmet connector | Layout |
| Coil's magnetic field | Radios, nearby loops | A shielded coil; distance | Part and layout |
| Fast edges on `VLXSMPS` | Radios | Small switch-node copper; ST's damper; distance to the antennas | Layout |

The hub also carries the 24 V boost for the light modules, about 35 W (`NP-HW-HUB-001` §7.4), against at most 1.2 W into
this converter. The boost's switching frequency is not chosen. A clean result for the core converter says nothing about it.

### 3.5 The radios

- **There is always a harmonic in the band.** Harmonics fall every 2.4 MHz: about 35 of them between 2,400 and 2,483 MHz, and
  about eight in any 20 MHz Wi-Fi channel, at 2.4 or 5 GHz.
- **They cannot be steered away.** At the 1,000th harmonic, a 0.1 % change in the switching frequency moves the harmonic by
  2.4 MHz, a whole spacing.
- **How strong they are cannot be computed.** ST does not give the edge time of the switch node. An upper bound can be: even
  a square wave of 1.89 V with instant edges has no more than 1.2 mV peak in each harmonic near 2.4 GHz, or −48 dBm into
  50 Ω, ringing not included. Real edges give less.
- **Why that still matters.** For scale only, one Wi-Fi 6 and Bluetooth part lists a Bluetooth sensitivity of −99.4 dBm and
  needs an interferer in its channel to be 10 dB below the signal (SWRS284C p. 11). Against the bound, that would need
  about 60 dB between the switch node and the antenna. NeurOne has not chosen a radio, so this is not a requirement.
- **ST's emission data does not cover it.** DS14791 Table 63 (p. 169) gives 7 dBµV from 1 to 2 GHz with the converter on, in
  the VFBGA264 package, on a test board. It stops at 2 GHz.

### 3.6 What the analysis supports

The converter is a reasonable choice to take to the bench. Its power is small, it is not beside the EEG inputs, and its
fundamental is well rejected. The analysis cannot show that the EEG or the radios are undisturbed, and no part of it may be
quoted as showing that.

An external regulator is not automatically quieter. A switching one has the same questions with a different frequency.
Only a linear regulator removes this source, at the cost in heat of §2.5.

---

## 4. Bench test procedure

**Two stages.** Stage 1 uses boards that can be bought today and shows whether the effect exists and how large it can be.
**It cannot confirm the hub.** Only Stage 2, on the hub and helmet electronics, answers the principal's question.

| | Stage 1 | Stage 2 |
|---|---|---|
| Processor | ST NUCLEO-N657X0-Q (STM32N657X0, both core supplies by solder bridge; UM3417 pp. 3, 20) | Hub PCB prototype, two assemblies: internal converter, and external core supply |
| EEG converter | A small test board of our own with the intended filters, once the EEG chip is confirmed (`OI-EEGNET-29`) | The ADS1299 bank at the posterior aggregation node |
| Radio | None | The hub's radio, once chosen |
| Answers | Does a harmonic alias when aligned; does light load produce low-frequency noise | `OI-FWHUB-58` (a), question 2 |

### 4.1 Safety of the boards: read before changing the core supply

A wrong combination can destroy the board.

1. The supply is changed by **assembly**, with power off. It is never switched in software or while powered.
2. **External supply:** `VDDSMPS` and `VDDA18PMU` are tied to `VSS` (RM0486 p. 352). ST warns that without this an inrush
   current may irreparably damage the Nucleo board, **and that the board as sold does not do it**, although external
   supply is its default (UM3417 p. 20). Check this with a meter before the first power-on.
3. **External supply:** leave `VLXSMPS` floating and connect `VFBSMPS` to it (AN5967 p. 14). The external rail stays within
   0.782 to 0.842 V.
4. **Internal converter:** the solder bridges are UM3417 Table 7 (p. 20): R22, R20, R11 and R10 on; R103 and R35 off.
5. The bench image's supply setting matches the assembly. The software writes it once after power-on (RM0486 p. 358).
   Bench images are never released. The repository's `NP_BOARD_CORE_SUPPLY` stays as it is.
6. No person is connected to any part of this set-up. Inputs are shorted or driven from a resistor network.

### 4.2 Set-up

> **Rev 4 (2026-12-23) — Stage 1 no longer relies on TI's evaluation kit.** TI offers its software only for Windows XP and
> Windows 7, and its motherboard serves only that software. The samples are read by a small program of our own that works with
> any ADS1299 board (`hardware/bench/ads1299/`, tested against a simulated chip and not yet on hardware). Steps 1 and 2 of §4.4 need no
> EEG converter, so they can run as soon as the two Nucleo boards arrive. What to buy: `PURCHASE-LIST.md` in that folder.

- Feed both assemblies from the same bench supply. Power the ADS1299's analog side from the supply under test in Stage 2, and
  in Stage 1 run it **both** from its own linear supply and from the shared one, which separates the supply path from the
  others.
- ADS1299: 500 samples per second (`CONFIG1` = 0x95, SBAS499C p. 46) and gain 24, the product's settings. Clock it from an external synthesiser
  on `CLK`, which the part accepts from 1.5 to 2.25 MHz (SBAS499C p. 8).
- Record three input conditions: the internal short, a short at the board's input connector, and a resistor network in place
  of electrodes with the real cable. The first isolates the supply path; the others add the input path.
- In Stage 2, record with the light modules and their 24 V boost **off**, then **on**.
- Instruments: oscilloscope with a short ground-spring probe, spectrum analyser with a near-field probe, current probe,
  synthesiser with 1 Hz resolution, thermocouple or thermal camera. Record each one's asset ID and calibration date.

### 4.3 Load conditions

Each uses the same bench image on both supplies.

| Load | What the processor does | Why |
|---|---|---|
| L1 | Asleep, peripherals off | The lightest load in use, where the converter is most likely to leave steady switching |
| L2 | Full load, all peripherals on, steady | The strongest harmonics |
| L3 | L1 and L2 alternating at 10 Hz | Puts the load change in the EEG band, away from mains, as in `NP-EMC-EMIRR-001` §6.1 |
| L4 | The release firmware running a session, with its 5 Hz heartbeat | The real case |

### 4.4 Steps

1. **Power check.** On each assembly, record the core voltage at the pins, its ripple and its response to L3. With the internal
   converter, record the coil's current waveform and its temperature at L2, with the hub at its hottest working condition.
2. **Measure the switching frequency** with the near-field probe at L1 to L4, cold and warm. Record its value, its spread, and
   whether the switching is steady or in bursts. This fills the gap in ST's datasheet.
3. **EEG baseline.** With the processor board unpowered, record at least 10 s per channel, inputs shorted.
4. **EEG at the nominal clock.** Repeat at L1 to L4 on both supplies, with the ADS1299 at 2.048 MHz.
5. **EEG with a harmonic deliberately aligned.** For harmonics 1 to 5, set f_CLK = 2 × n × f_SW / k, using the f_SW measured
   in step 2. At exactly 2.4 MHz these are:

   | Harmonic n | k | f_CLK |
   |---:|---:|---:|
   | 1 | 3 | 1.600 MHz |
   | 2 | 5 | 1.920 MHz |
   | 3 | 7 | 2.057 MHz |
   | 4 | 9 | 2.133 MHz |
   | 5 | 12 | 2.000 MHz |

   Step f_CLK through the spread found in step 2, in steps no larger than 262 / k Hz, so the alias moves by no more than the
   131 Hz passband each time and cannot be stepped over. Keep the worst recording. This is the case the product will meet by
   chance on some units.
6. **Radios (Stage 2).** With each radio receiving at its weakest usable signal, compare packet error rate on every channel in
   use between the two supplies, at L1, L2 and L4. Then measure the noise at the antenna connector with the spectrum
   analyser, radio off, over the bands the chosen radio uses.
7. **Repeat** steps 4 and 5 on the internal converter with the hub at its hottest working condition.

### 4.5 What is recorded

Raw ADS1299 samples, not only summaries; the spectrum of each recording; f_SW and f_CLK for each; core voltage and coil
current waveforms; coil and processor temperatures; packet error rates; photographs of the assembly and solder bridges. The
record holds no user data, because no one wears the set-up.

For each recording, report the peak-to-peak and RMS noise referred to the input, and each tone that stands at least 3 σ above
the external-supply control (the detection rule of `NP-EMC-EMIRR-001` §6.1). Where nothing is found, report the smallest tone
that would have been seen, as an **upper limit**, never as zero.

### 4.6 Pass criteria

| # | Check | Pass | Source |
|---|---|---|---|
| 1 | Core voltage at the pins, every load | 0.782 to 0.842 V | DS14791 Table 25, p. 141 |
| 2 | Core ripple, excluding noise above 50 MHz | ≤ 30 mVpp | DS14791 Table 29, p. 144 |
| 3 | Peak coil current | Below the selected coil's saturation current at that temperature | §2.4 and the coil's datasheet |
| 4 | The bench itself is quiet enough: step 3, internal short, gain 24 | About TI's typical 0.20 µV RMS, 1.39 µVpp, for 500 samples per second. If it is clearly higher, fix the bench before going on | SBAS499C Table 4, p. 17 |
| 5 | **Total** EEG artifact, light modules at full drive, internal converter (Stage 2) | < 5 µVpp | `SH2-DRC-16` (`NP-DRV-SHELL-002` §11) |
| 6 | **The converter's own share** of the EEG artifact, step 5 included | **No limit exists** | `OI-EMCSMPS-02` |
| 7 | Radio packet error rate and noise | **No limit exists; no radio is chosen** | `OI-EMCSMPS-05` |

**How to read the result until rows 6 and 7 have limits.** Above 5 µVpp the converter fails, because it alone breaks row 5.
Below that, the result is a number for [EMC](GLOSSARY.md#emc) and Electrical to judge and not a pass. Row 5 is a limit on everything together,
so meeting it with the converter alone is necessary and not sufficient. `NP-EMC-CAV-001` §5.1 has already allocated 1.0 µVpp
of the 5 to another source, and that share is not the converter's.

**If it fails,** in this order: filtering of the ADS1299's analog supply and inputs, layout, ST's forced PWM setting if ST
agrees to its use (§5), and then an external linear regulator.

---

## 5. Questions for ST

Sent to ST's community forum on 2026-12-23. No answer had been read when this was written.

1. The minimum and maximum switching frequency over temperature and supply, and the clock it comes from.
2. Whether the converter skips pulses in Run mode at light load, and below what current.
3. Whether `SDFPWMEN` (`PWR_CRCFG1`, RM0486 p. 408), which is described as a debug register, may be set in a product.
4. The meaning of `SDDISILM` in the same register. Its name says it disables the current limit, its description says 1 enables
   it, and it resets to 0. As printed, the current limit is off after reset.
5. The rise and fall time of `VLXSMPS`.
6. The smallest inductance and capacitance, after all tolerances, at which the converter is stable, and which coil value is
   right, 0.9 or 1 µH. Also what the values of `SEL_LC[1:0]` mean (`PWR_CRCFG1`, RM0486 p. 407, "External inductor/capacitor
   selection for SD converter"; resets to 0), and whether it must match the fitted parts.
7. Why the core current maxima of Tables 34 and 35 differ.

---

## 6. Open items

| ID | What is open | Owner |
|---|---|---|
| **`OI-EMCSMPS-01`** | **Select the coil and capacitors** against §2.4 from their makers' datasheets, and design the 1.8 V supply that feeds the converter. The questions of §5 were sent to ST on 2026-12-23; the answers bear on the coil, the capacitors and `SEL_LC` | Electrical |
| **`OI-EMCSMPS-02`** | **Set the converter's share of the 5 µVpp EEG artifact budget.** `SH2-DRC-16` limits the total, and `NP-EMC-CAV-001` §5.1 allocates 1.0 µVpp of it to radio-frequency pickup. Nothing allocates a share to the core converter, the 1.8 V supply or the 24 V boost. Without one, row 6 of §4.6 has no pass figure | EMC, with Electrical |
| **`OI-EMCSMPS-03`** | **Design the ADS1299's input and analog-supply filters for multiples of 1.024 MHz** (§3.2), and choose its clock source. The clock choice alone cannot avoid the alias while the converter's frequency tolerance is unknown | Electrical |
| **`OI-EMCSMPS-04`** | **Find out whether ST's boot ROM ever sets `VSWRST`** (§2.6), which would drop the core voltage while the converter feeds the core. *The other half, keeping it out of our firmware, is done (2026-12-23): `scripts/check-n657-errata.ts` fails any source line that names it.* | Firmware |
| **`OI-EMCSMPS-05`** | **Set the radio limits** (row 7 of §4.6) from the chosen radio's datasheet, and run §4: Stage 1 steps 1 and 2 when the Nucleo boards are bought and the rest when the EEG test board exists, Stage 2 on the first hub prototype | Electrical, with EMC |

`OI-FWHUB-58` (a) stays unconfirmed until `OI-EMCSMPS-01` closes and Stage 2 has been run and judged.

---

## 7. Revision history

| Rev | Date | Author | Change |
|-----|------|--------|--------|
| 1 | 2026-12-23 | NeurOne EMC / Hardware Engineering | **Initial issue, for `OI-FWHUB-58` (a).** Checks ST's reference coil and capacitors on paper at 1,051 mA, ST's maximum with the internal converter, and gives selection criteria. Analyses the converter's noise against the EEG converter and the radios. Specifies the bench test. **Contains no measured data.** |
| 2 | 2026-12-23 | NeurOne EMC / Hardware Engineering | **§2.6 and `OI-EMCSMPS-04`: a CI gate keeps `VSWRST` out of the firmware (NP-SW-CI-001 §4.22). What stays open is whether ST's boot ROM sets it.** |
| 3 | 2026-12-23 | NeurOne EMC / Hardware Engineering | **§5 and `OI-EMCSMPS-01`: the questions were sent to ST on 2026-12-23. Question 6 also asks what `SEL_LC` means and whether it must match the fitted parts.** |
| 4 | 2026-12-23 | NeurOne EMC / Hardware Engineering | **§4, §4.2 and `OI-EMCSMPS-05`: Stage 1 uses our own reader program and a test board of our own, not TI's evaluation kit, whose software is for Windows XP and Windows 7. Steps 1 and 2 need no EEG converter and can run first.** |
