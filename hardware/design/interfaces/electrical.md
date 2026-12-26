# Electrical interfaces, T1 (Home), 34 sockets on seven controller boards

**Status:** Draft for the schematic sessions, 2026-12-26. Not a controlled document. Nothing here is measured.

**Machine-readable companion:** [nets.csv](nets.csv), one row per contact or net, and [split-nets.csv](split-nets.csv) for the head cable, the head board's power entry and the off-head board.

**Basis:** [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8 as changed on 2026-12-26: one shell, 34 sockets with 20 tiles as standard, seven boards, a soft net for EEG only, stimulation on separate pads, T1 first. Also the review notes in `../review/`, the corrections in [check.md](../review/check.md), and the source documents.

**Split electronics:** what was one rear hub is now a head board and an off-head board on a cable ([split-architecture.md](split-architecture.md)). **"Hub" in this file means the head board,** except in §8, §17's radio parts and §18, where the off-head board is named. The cable's own nets are in [split-nets.csv](split-nets.csv).

**Tail conductor count:** 14. Thirteen come from `NP-DRV-SHELL-002` §5.2 and `NP-HW-HUB-001` §7.4, since #1594. The fourteenth is the over-temperature line of decision G2-3.

**Safety circuits:** [safety-circuits.md](safety-circuits.md) proposes a circuit for each gap this file found. Safety has not reviewed it.

## 0. How to read this

- **Decided**: a controlled document or the principal settled it. **Provisional**: a value or choice exists but waits on a gate, or is a recommendation of this file. **Missing**: no source was found.
- **(inference)** marks a calculation or conclusion of this file. **Recommend** marks a choice that is not made. Neither may be drawn as decided.
- Assumed and provisional values here need a row in `docs/status/unjustified-choices.md` before a controlled document uses them. This file does not add those rows.
- Active-low nets end in `#`. Hyphens and brackets are part of the name, as in `SAFE_EN[n]`. Names marked "new" in the CSV source column are proposed here.
- Limits are copied from CLAUDE.md §3 and §4.2 and are not restated as new requirements.
- UHDR is the User Health Data Record and SHDR the System Health Data Record. EEG, impedance per wearer and heart signals are UHDR.

### 0.1 Readiness

| Interface | § | Draw now? | What blocks the rest |
|---|---|---|---|
| Tile socket, 20 contacts | 1 | **Yes**, symbol and nets | Pad place of the 20th contact (HT-DRC-22), contact part, plating figure |
| Cluster tail, 14 conductors | 2 | **Yes**, symbol and nets | Connector part, tail count to fit |
| Cluster load switch and seat gate | 2.2 | **Yes**, topology | Values, `OI-SHELL2-15` |
| Safety link, main MCU to safety MCU | 5 | **Yes**, nets | Safety-MCU pins, `OI-SWCI-58` |
| Cranial permit and vault feed | 6.2 | **Yes**, topology | Parts and pulls, `OI-HUB-C22`, `OI-SWCI-27` |
| The nine other enables | 6.3 | No | Circuit proposed in [safety-circuits.md](safety-circuits.md) §4; Safety's review |
| I2C tree | 7 | Partly | `OI-HUB-C15` |
| Flex from the wiring node to the head board (was the rear boss) | 3 | No | `OI-SHELL2-02`, and I2C and net choices |
| Cable between head and off-head board | split file, §4 | No | Connector not chosen; `OI-PWRSRC-10`, `OI-PWRSRC-11` |
| EEG net and ADC | 4 | No | Channel count `OI-FWHUB-34`, ADC `OI-EEGNET-29`, DRL to ground bond (§4.6) |
| USB-C and PD | 8 | No | `OI-PWRSRC-18`, `OI-PWRSRC-11`, `OI-PWRSRC-10` |
| Goggles, audio, nasal, ear clip, pads, vibration | 9 to 14 | No | No accessory port exists electrically (`OI-NASAL-07`, `OI-AUDIOHW-07`, `OI-VNSCLIP-06`, `OI-MMSOCK-11`) |
| Fluxgates and coils | 15 | No | `OI-EMCCAV-11`, `OI-THBOWL-01` |
| Latch sensors | 16 | Not needed | One shell has no latches. Two wires stay reserved |
| Status LEDs, fan | 17, 18 | Function only | No part, no owner for the temple wiring |

### 0.2 Who owns each circuit

| Circuit | Owner today | Recommendation where none |
|---|---|---|
| Photodiode, NTC and seat front end | Cluster controller (`NP-DRV-SHELL-002` §3.2) | |
| EEG ADC | PAN, the posterior aggregation node (`NP-DRV-SHELL-002` §4.2) | The PAN has no specification of its own. Write one |
| USB-C input, PD, store and its charger, 24 V converter, radios, fan | `NP-HW-HUB-001`, as one hub | **Off-head board** |
| Main and safety processors, storage, permit gates, stop latch, 24 V feeds | `NP-HW-HUB-001`, as one hub | **Head board.** The decision of 2026-12-26 words storage as off head; [split-architecture.md](split-architecture.md) recommends it on the head. The principal decides |
| T1 stimulation source (BES/tACS, tDCS) | No document | Hub PCB |
| Ear-clip stimulator, PPG, reference switch | Hub by implication | Hub PCB, isolated from the EEG path (§12) |
| Nasal LED drive and photodiode front end | Hub (`NP-HW-NASAL-001` §1); absent from `NP-HW-HUB-001` | Hub PCB |
| Audio codec and amplifiers | Hub, decided (`REQ-AUDIO-04a`); absent from `NP-HW-HUB-001` | Hub PCB |
| Goggle LED drivers, 24 channels | No document | Hub PCB, or a small driver board in the goggle arm if 24 drive conductors are too many. Decide with the port |
| Vibration amplifier | Open: hub or pad | Hub PCB, so that the enable gate stays on the hub |
| Coil drivers, fluxgate front end | No document | Coil drivers on the hub PCB; fluxgate converter at the PAN, on its own supply and return |
| DRL amplifier for net, guard and shell bond | No document | PAN |
| Safety-MCU impedance front end | No document (`OI-SWCI-34`) | Hub PCB |
| Latch interlock | No document (`OI-TSHELL2-02`) | Not needed with one shell; for the principal and Safety to confirm |
| Status LED drivers | No document | Hub PCB |

## 1. Tile socket, 20 contacts

Source: `NP-HW-HEXTILE-001` §7.2 for numbers, `NP-DRV-SHELL-002` §5.1.4 for the same set. The socket and its count are the same on both tiers (`REQ-UPG-03`).

| Pin | Net | Direction seen from the tile | Level and current | Notes |
|---|---|---|---|---|
| 1, 2, 3 | `VLED+` | in | 24 V. 1.04 A per tile peak: 0.35 A each, 0.52 A with one lost | Documents also write `VLED` |
| 4, 5, 6 | `PGND` | return | matches `VLED+` | LED return only (`REQ-EMI-07`) |
| 7 | `V3V3` | in | 3.3 V, ≤2 mA standby, ≤25 mA active | HEXTILE name `VCC_3V3`. Live on an open socket |
| 8 | `DGND` | return | logic | Separate from `PGND` |
| 9 | `SDA` | both | 3.3 V, 400 kHz | Behind the board's own switch |
| 10 | `SCL` | in | 3.3 V, 400 kHz | |
| 11 | `SYNC` | in | 3.3 V logic | Phase reference locked to the EEG frame |
| 12 | `ALERT#` | out | open drain | Wire-OR |
| 13 | `PD1_K` | out | 14–72 µA | Forward monitor |
| 14 | `PD2_K` | out | 14–72 µA range given for the pair | Scalp-facing monitor |
| 15 | `NTC` | out | thermistor | 42 °C and 62 °C chain |
| 16 | `AGND` | return | analog | Star at the cluster controller, not tied to `PGND` on the tile |
| 17 | `ELEC` | both | µV; stimulation current on a T1-B only | **Not used on T1** once EEG is in the net, see §4.4 |
| 18 | `ELEC_SHLD` | in | DRL-driven | Same |
| 19 | `SEAT#` | out | 1 kΩ to `PGND` on the tile and on the blanking plug | Last to mate, first to break |
| 20 | `ELEC_REC` | out | µV | Same as 17. Pad position open, HT-DRC-22 |

- **Contacts:** three rows at 2.54 mm (7 + 7 + 6), all one height, the field's middle 12.5 mm from the socket's middle ([structure.md](../structure/structure.md) §3). ≤50 mΩ, rated ≥1.0 A. The two staggered rows at 2.00 mm in the controlled documents are superseded for this helmet. **All 20 touch at one height, so `SEAT#` (contact 19) is last to mate only by a pad set back 0.30 mm;** its return, `PGND` on contact 6, is not set back. At worst case the seat contact has 0.01 mm of travel and may not close, which keeps the socket off. Safety decides whether the hold-off, ID read and fast supply cut are an acceptable equivalent. The documents conflict on ≥500 cycles with ≥0.8 µm gold against ≥1000 cycles with ≥0.5 µm. Not resolved here.
- **Do not remove 17, 18 and 20 to save contacts.** The count is common to both tiers. **Recommend** keeping the pads, with 17 and 20 left unrouted and 18 tied to the board's `SHLD` through a not-fitted link. Owner: EE Lead with `OI-EEGNET-01`.
- **Laser tiles (T2)** have no enable contact in this list. See §19.
- **Open:** `OI-HEXTILE-11` contact noise, `OI-HEXTILE-20` peak power, `OI-HEXTILE-26` photodiode, `OI-HEXTILE-27` driver, `OI-HEXTILE-28` mating heights, `OI-SHELL2-05` tile power.

## 2. Cluster tail and controller board

### 2.1 Tail, 14 conductors

| Pin | Net | Network | Level | Current | Notes |
|---|---|---|---|---|---|
| 1, 2 | `VLED+` | N1 | 24 V | ~0.73 A each if one board carries the whole ~1.46 A feed | |
| 3, 4 | `PGND` | N1 | return | same | Broadside pair with 1 and 2 |
| 5 | `V3V3` | N1 | 3.3 V | tiles ≤150 mA on a six-socket board (inference); board's own draw missing | |
| 6 | `DGND` | N1 | return | | |
| 7, 8 | `SDA`, `SCL` | N2 | 3.3 V, 400 kHz | one 4.7 kΩ pair per segment | |
| 9 | `SYNC` | N2 | 3.3 V | | |
| 10 | `OT_OK[n]` | N5 | HIGH means powered and in range | | New with G2-3, one net per board, to the safety MCU. Pull-down at the hub. Kept away from the permit on 13 ([safety-circuits.md](safety-circuits.md) §11) |
| 11 | `SAFE_EN[n]` | N5 | active-high | | Class B, **commanded by the hub main MCU**, not by the safety MCU and not by the cluster (HUB-REQ-C05). Pull-down at the board |
| 12 | `SHLD` | – | drain | | |
| 13 | `PBM_CRANIAL_PERMIT` | N5 | active-high | | Class C, same net on every tail. Pull-down at the board |
| 14 | `ALERT#` | N2 | open drain | | Wire-OR of the board. On conductor 10 in the controlled pinout; the move is proposed |

- **Seven tails are 98 contacts. Recommend eight tail positions, 112 contacts** (inference). The eighth is a spare for this layout and covers a later small size. The documents still say 18 fitted and 20 positions. Owner: EE Lead, with the lattice cut.
- **Boards A to G carry 6, 6, 6, 3, 5, 5 and 3 sockets** ([board-envelopes.md](board-envelopes.md) §2). One eight-position circuit serves all seven; the outlines differ.
- **Light-sensor lines:** `PD1_K`, `PD2_K` and `NTC` may run 50 mm at most from the socket to the amplifier (`SH2-DRC-03`). **Recommend** one local amplifier area on boards D and G and two on the other five. The longest trace is then 48 mm (calculated). Unused positions are tied asserted on the board, never left floating (`REQ-SKT-02`).
- **Flex:** loop ≤25 mm² with ≤0.2 mm dielectric (`REQ-EMI-06`); bend ≥12.5 mm static and ≥25 mm dynamic; no bend within 5 mm of the boss.

### 2.2 Cluster gate, the last element in the cranial cut

```
SEAT#[0..7] --pull-ups to V3V3--> 8-input NOR --> hold-off filter --> ALL_SEATED --+
PBM_CRANIAL_PERMIT (tail 13, pull-down) -----------------------------------------+-- 3-input AND --> 24 V load switch --> VLED+ to the sockets
SAFE_EN[n]         (tail 11, pull-down) -----------------------------------------+
```

- No processor may sit in, or override, this path (`REQ-SKT-02`, HUB-REQ-C06 (d)).
- Opening a seat acts at once; closing waits out the hold-off (`REQ-SKT-04`). The hold-off, the pull-up and the pull-down have no values (`OI-SHELL2-15`).
- A self-test drives each `SEAT#` toward open through a diode and reads the gate back (`REQ-SKT-05`). The hub holds `SAFE_EN[n]` LOW until the result is in.
- **Open `DGND` (inference, review finding S3).** The tail has one `DGND` conductor. If it opens, the board's ground can rise toward 3.3 V and the switch can turn on. **Recommend** a Schottky diode from `DGND` to `PGND` on each board, and the enable pull-down below taken to `PGND`.
- **Recommend** adding a pull-down at the load switch's own enable input, so that an unpowered AND gate leaves the switch off while 24 V is present (inference, safety finding S-3).

Parts to draw: STM32G071 in UFQFPN32, PCA9548A, two photodiode muxes, one amplifier with a DG2788A gain switch (47 kΩ and 22.1 kΩ) and one NTC mux for each local amplifier area, the gate above, and a 24 V high-side switch. The electrode mux and the record or stimulate selector are not fitted on T1 (§4.4). Add the over-temperature circuit: four quad comparators, a trip divider, eight test pulls, a buffer in the Class B tap and a line driver ([safety-circuits.md](safety-circuits.md) §2).

## 3. Wiring node (PAN) to the head board

**Changed 2026-12-26.** With one shell nobody opens this joint. The 68 conductors stay, but as a flex cable with ordinary board connectors, through one filtered opening in the shield. "Boss" and "boss contact" below mean that flex. The blind-mate connector is kept only for the two-bowl fallback.

One posterior opening carries everything between the head board and the node. Four contact groups have separate returns that join only at the hub PCB star point. Power and coil returns are never shared (`REQ-EMI-05`). This must settle before `MECH-1` cuts the opening (`OI-SHELL2-02`).

**The count is 68 contacts for T1. It is an estimate (inference), not a pinout.** It assumes the two I2C switches sit at the PAN (§7), eight tail positions, and the latch loop crossing here. The itemised list is in [safety-circuits.md](safety-circuits.md) §11. The contact part, its rating and the numbering are missing.

| Group | Nets | T1 contacts | Reserved for T2 or a choice |
|---|---|---|---|
| N1 power | `VLED+` ×4, `PGND` ×4, `V3V3` ×2, `DGND` ×2 | 12 | Four 24 V contacts carry 2.5–2.75 A with one lost at ≤0.92 A each, as G3 R-15 asks. T1 alone needs 1.46 A |
| N2, N5 digital and safety | Two differential I2C links ×4 wires, `SYNC`, `ATTN#`, `I2C_MUX_RST#`, `SAFE_EN[0..7]` ×8, `PBM_CRANIAL_PERMIT` ×8, `OT_OK[0..7]` ×8, two reserved wires (were the latch loop) | 37 | `PBM_1170` permit ×1 to ×8, net presence loop ×2 |
| N4 post-ADC digital | `EEG_SCLK`, `EEG_MOSI`, `EEG_MISO`, `EEG_CS0#`, `EEG_CS1#`, `EEG_DRDY#`, `EEG_START`, `EEG_RST#`, `EEG_PWDN#`, `EEG_3V3`, `EEG_VPRE`, `EEG_DGND` ×2 | 13 | |
| Coils and fluxgates | Three coil pairs ×2 | 6 | Fluxgate wires: count unknown (`OI-EMCCAV-11`) |
| **Total** | | **68** | |
| Unassigned | Temple LEDs ×4; goggles if routed in the shell | – | No owner, §9 and §17 |

- `PBM_CRANIAL_PERMIT` crosses on one contact per tail (`NP-DRV-SHELL-002` §4.3).
- **The documents do not settle whether tails end at the PAN or run through to the hub.** The table works for both if the switches are at the PAN. With the switches on the hub, replace the eight link wires by `SDA` and `SCL` per tail, 16 for eight tails.
- **What the PAN needs and has nowhere:** outline, connector, rail list, analog supply, heat budget, owner document. **Recommend** one PAN specification that owns the ADC, DRL amplifier, net connector, I2C switches, fluxgate converter and the 24 V distribution.

## 4. EEG net

### 4.1 Connector

Working assumption: a soft net, EEG only, nine sites. It ends at one posterior connector on the PAN, with **no pogo contact and no analog mux** in the path (`REQ-NET-16`). The pin order below is a proposal of this file.

| Pin | Net | Kind | Notes |
|---|---|---|---|
| 1 | `NET_LOOP_A` | presence | Loops to pin 16 inside the net plug, at opposite ends so that a tilted plug opens it |
| 2 | `EEG_GUARD` | guard | Carbon-loaded, DRL-driven (`REQ-NET-18`) |
| 3 | `EEG_FP1` | µV | ≥1 kΩ in the electrode holder (`REQ-NET-05`, `REQ-NET-17`) |
| 4 | `EEG_F3` | µV | Same |
| 5 | `EEG_C3` | µV | Same |
| 6 | `EEG_P3` | µV | Same |
| 7 | `EEG_OZ` | µV | Same. The seizure cutoff depends on it, §4.3 |
| 8 | `EEG_REF` | µV | FCz (`REQ-NET-19`) |
| 9 | `EEG_DRL` | driven | Series-limited |
| 10 | `EEG_P4` | µV | As pin 3 |
| 11 | `EEG_C4` | µV | As pin 3 |
| 12 | `EEG_F4` | µV | As pin 3 |
| 13 | `EEG_FP2` | µV | As pin 3 |
| 14 | `EEG_GUARD` | guard | Second contact |
| 15 | `NET_ID` | identity | Read before the session only, so that no clock runs beside the leads. Method open, `OI-EEGNET-11` |
| 16 | `NET_LOOP_B` | presence | |

- **`NP-HW-EEGNET-001` §6.4 counts ten conductors and a guard for eight sites. Nine sites make eleven and a guard** (inference).
- **Materials and layout:** no nickel, including in the connector (`REQ-NET-04`). No ferrite (`REQ-NET-12`). Loop to the reference lead ≤2 cm² (`REQ-NET-13`). Leakage ≥10 MΩ dry and ≥100 kΩ wet (`REQ-NET-09`).
- **Pickup:** the tile drive sits closer to a net than to the old electrode contacts, and the DRL guard plane in the inner shell no longer covers the leads (EEGNET §7.2.1). `SH2-DRC-16`, under 5 µVpp, stays as written and gets harder.

### 4.2 Channels

Nine sites do not fit an eight-channel ADC. `OI-FWHUB-34` is open and Clinical has not ruled.

| Option | Effect |
|---|---|
| A. A second converter, so 12 or 16 channels | Oz always has its own channel. Leaves inputs for A1 and A2. Adds a chip select, a longer frame and supply current |
| B. Oz replaces one of the eight during visual sessions | One chip. Loses a feedback site, and a switch or a protocol rule now decides whether the detector can see |
| C. Eight sites, no Oz | The detector can never see, so the 1–65 Hz refusal is permanent |

**Recommend A.** The seizure signal then depends on no switch. Draw the bus with two chip selects whichever part is chosen (`OI-EEGNET-29`). Present design part: ADS1299, SPI mode 1, 27-byte frame per chip, 500 samples per second. Its supply, bias amplifier and `SRB1` settings are open (`OI-FWHUB-73`), and its inputs need filters that reject multiples of 1.024 MHz (`OI-EMCSMPS-03`).

### 4.3 The Oz path to the goggle cutoff

```
Oz electrode -> EEG_OZ -> net connector -> ADC at PAN -> EEG SPI over the boss -> main MCU detector (Class B)
   -> goggle LED stop (hub)                                       fast, Class B
   -> VISUAL request cleared in the next heartbeat -> safety MCU -> VISUAL_EN# released    slower, Class C
```

- **Not armed today** (`OI-FWHUB-29`, `OI-FWHUB-32`). The refusal of photic driving from 1 to 65 Hz stays (`REQ-FWHUB-65`). Nothing in this file relaxes it.
- **The heartbeat runs every 200 ms.** The safety MCU's own cut can therefore trail the detector by up to one heartbeat (inference). The under-200 ms halt then rests on the Class B stop alone. **Recommend** a direct main-MCU stop line into the goggle gate beside `VISUAL_PERMIT`, able only to turn light off.
- **A missing, loose or reversed net must block visual stimulation in the refused range,** even after the detector is armed (`REQ-FWHUB-69`, `OI-EEGNET-06`).

### 4.4 What happens to the old electrode path

| Item | Before | On T1 with the net |
|---|---|---|
| Socket contacts 17, 18, 20 | T1-B electrodes | Kept in the socket, not routed. T1-B is not a T1 part |
| Electrode mux and record or stimulate selector on each controller | up to 16 inputs | Footprint kept, not fitted (recommend) |
| Network N4 inside the shell | µV lanes from controller to PAN | Not built. The name stays for the digital link from the PAN to the hub |
| PAN | ADC, bus end, stimulation driver interface, 24 V feed | Keeps ADC, bus end and feed. The T1 stimulation interface leaves, because the pads run from the hub |
| Stimulation through a tile (T1-B tACS) | Possible | Gone. BES and tACS use the pads |
| `REQ-NET-10` leakage check before stimulation | Written for a net that stimulates | The net never stimulates, so it has no pair to check. Whether a pad-to-net check is needed goes to Safety |

### 4.5 Presence, orientation and identity

- The hub refuses EEG-dependent work if the net is missing, of the wrong size, loose or back to front.
- `NET_LOOP_A`/`NET_LOOP_B` show that the plug is fully home. `NET_ID` gives size and serial. **Neither shows how the net sits on the head.**
- **Recommend three layers:** a keyed plug and a tail too short to reach when reversed; contact impedance on all nine sites; and a signal check, with the eye-blink deflection larger at Fp1 and Fp2 than at Oz. The third needs Clinical, and it is UHDR.
- **Recommend** taking the presence loop to the safety MCU as well. An independent stop needs it there (`OI-EEGNET-06`), and it costs two boss contacts and one or two pins.

### 4.6 Two conflicts to settle first

1. **DRL and shell.** One source bonds the shell to the DRL output and another keeps the shield at system ground through the latches. Drawn literally, they short the DRL amplifier to ground (note G1 §3.4). EE chooses before the DRL, latch or boss pins are drawn.
2. **A1 and A2.** The linked-ear reference comes from the ear clip, which plugs into the hub. The ADC is at the PAN. So two µV lines would cross the boss that was meant to carry only digital EEG. **Recommend** the net's FCz reference as the T1 baseline, with two guarded contacts reserved in the N4 group. EE and Clinical decide.

## 5. Main MCU to safety MCU

Both sit on the head board, so no safety line crosses the cable. The main MCU is SPI master, ≤10 MHz, 8 bits, most significant bit first.

| Net | From | To | Level | Notes |
|---|---|---|---|---|
| `SAFE_SPI_NSS#` | Main | Safety | 3.3 V, active-low | Held for the whole frame, because frames are told apart by length. Pull-up, so that a main MCU in reset deselects |
| `SAFE_SPI_SCK` | Main | Safety | 3.3 V | Pull-down. Mode 0 assumed, `OI-SWCI-32` |
| `SAFE_SPI_MOSI` | Main | Safety | 3.3 V | |
| `SAFE_SPI_MISO` | Safety | Main | 3.3 V | |
| `RPEAK_IN` | Main | Safety | 3.3 V, active-high 5 ms | Pull-down. T2 function. Timer route is `OI-SWCI-29`, answered in §22.3 |
| `KEY_ENROLL` | Button or contact | Safety | missing | Without it no key can be enrolled and no session can start (`OI-FWHUB-49`) |

- 66-byte heartbeat every 200 ms. After 1.5 s without one, all stimulation goes off in under 50 ms. The safety MCU's own watchdog is 1000 ms nominal, provisional (`OI-SWCI-49`).
- **Both MCUs must run from the same 3.3 V rail, or the link needs level and back-power protection** (inference). A powered main MCU could otherwise feed the safety MCU through its input diodes.

## 6. Stimulation enables, end to end

### 6.1 Polarity, once

- **At the safety MCU:** active-LOW, open drain, external pull-up. LOW enables. Reset leaves the pin floating, so the pull-up holds stimulation off.
- **After the inverting buffer:** active-HIGH permit with a pull-down at every receiver. LOW, open or unpowered means off.
- **`SAFE_EN[n]`** is a different line with a different owner: active-HIGH, from the **hub main MCU**, Class B. It never replaces the permit.

### 6.2 Cranial PBM (the one path that is designed)

| Step | Element | Polarity and default | Status |
|---|---|---|---|
| 1 | Safety MCU PA0, `PBM_CRANIAL_EN#` | active-low, pull-up to the buffer's own rail (HUB-REQ-C06 (b)) | Value missing, `OI-SWCI-27` |
| 2 | Inverting buffer on the hub, output off when unpowered | sources nothing unpowered (HUB-REQ-C06 (c)) | Part missing, `OI-HUB-C22` |
| 3 | `PBM_CRANIAL_PERMIT`, one contact per tail | active-high, pull-down at every board | Decided |
| 4 | Read-back `PBM_CRANIAL_RB`, taken at the buffer **output**, into the safety MCU | HIGH means permitted | Pin missing |
| 5 | Cluster gate, §2.2 | AND of three | Topology decided |
| 6 | `VAULT_FEED_EN` from the safety MCU to a series switch on the 24 V feed | active-high, pull-down at the switch, downstream of every 24 V source, sharing no pin, driver or switch with steps 1 to 3 (HUB-REQ-C07) | Pin and part missing |

At boot the feed stays off until the permit reads LOW. Two wrong HIGH reads in a row cut the feed and latch it until a power cycle.

### 6.3 The nine other lines

| Net at the safety MCU | Pin today | Mask bit | Permit after the buffer (new name) | Receiver | Tier |
|---|---|---|---|---|---|
| `BES_EN#` | PB0 | 5 | `BES_PERMIT` | T1 stimulation source, AC mode | T1 |
| `TDCS_EN#` | PB1 | 6 | `TDCS_PERMIT` | T1 stimulation source, DC mode | T1 |
| `VNS_EN#` | PB2 | 7 | `VNS_PERMIT` | Ear-clip stimulator, both ears | T1 |
| `VISUAL_EN#` | PB3 | 8 | `VISUAL_PERMIT` | Goggle LED supply switch | T1 |
| `INTRANASAL_EN#` | PB4 | 9 | `INTRANASAL_PERMIT` | Nasal LED supply switch, both sides and both wavelengths | T1 |
| `CVNS_EN#` | PB5 | 10 | `CVNS_PERMIT` | Cervical stimulator | T2, held off on T1 |
| `TMS_EN#` | PB6 | 11 | `TMS_PERMIT` | TMS applicator port | T2, held off on T1 |
| `PBM_1170_EN#` | PB7 | 12 | `PBM_1170_PERMIT` | Laser tiles, no conductor exists | T2, held off on T1 |
| `CLIN_STIM_EN#` | PB8 | 13 | `CLIN_STIM_PERMIT` | 21-channel source at the PAN | T2, held off on T1 |

All pins are provisional. Whether any moves depends on the option chosen in §22. Bits 1 to 4 stay reserved.

**Recommend the cranial pattern for all nine:** a buffer that inverts, on the same rail as the pull-up; a pull-down at each receiver; and only the active-high permit on any connector. An active-low line on a connector would read as "enabled" when it is shorted to ground. No document requires this today, and the record decided against read-back on the nine (`NP-HW-HUB-001` §7.2.6). Read-back therefore stays a question for Safety. [safety-circuits.md](safety-circuits.md) §4 asks to reopen the 2026-09-25 decision, to sense each output after its last switch and add a second supply cut. It also gives the version that keeps the decision.

**What each permit must break:** the output stage's supply or its output switch, never only a DAC code or a clock. A DAC holds its last value when its master stops (inference).

## 7. I2C tree for seven controllers

```
STM32N657 I2C1 --> differential link A --> PCA9548A "A" at the PAN --> boards A, C, E, G
STM32N657 I2C2 --> differential link B --> PCA9548A "B" at the PAN --> boards B, D, F, (8th spare)
STM32N657 I2C3 --> head-board parts: codec control, IMU, LED drivers (the PD controller is off head, with its own processor)
STM32N657 I2C4 --> free, or the second tier-0 path if the vibration pad needs one
```

- The MCU has four I2C blocks in ST's pin data for the VFBGA264 package. The documents give all four to the clusters, for 32 segments. **Seven boards need seven segments.**
- **Recommend two host buses with one 8-channel switch each.** One stuck bus then darkens three or four boards, not all seven. The spare segments cover an eighth board. One bus with one switch would also fit, and it would be a single point of failure.
- **Recommend the switches at the PAN.** The boss then carries eight link wires in place of 16, and no 400 pF segment crosses it. It also puts one more clocked part next to the EEG converter, so all traffic must stay in the quiet gaps of the EEG frame (HUB-REQ-C03, `REQ-EMI-03`). `OI-HUB-C15` stays open.
- **`I2C_MUX_RST#`** crosses the boss, so that the hub can free a stuck segment.
- **Pull-ups:** one 4.7 kΩ pair per segment (`OI-HUB-C04`). Address audit: HUB-DRC-C10.
- **Load:** the documents' 18 ms for 80 tiles at 400 kHz scales to about 7.7 ms for 34 tiles in each 100 ms, split over two buses (inference).
- **`ATTN#`** gathers the boards' `ALERT#` in one open-drain line. The hub reads the switches to find the source.

## 8. USB-C and power input

**Moved off the head, 2026-12-26.** The receptacle, PD controller, store, charger and 24 V converter are on the off-head board. The head receives a fixed 24 V, a hardware tone `USB_OK` that says power is present, and an encrypted data link ([split-architecture.md](split-architecture.md) §3 to §5).

| Net | Level | Notes | Status |
|---|---|---|---|
| `VBUS` | 5–20 V, up to 3 A on T1 | T2 reserve 5 A at 20 V | Contracts decided, receptacle missing |
| `CC1`, `CC2` | PD signalling | To the PD controller | Part missing, `OI-PWRSRC-18` |
| `USB_DP`, `USB_DM` | USB 2.0 high speed | The MCU port is 480 Mb/s | Decided |
| `USB_SS_*` | SuperSpeed pairs | CLAUDE.md §4.1 says USB 3.2 Gen1, and the MCU has no such port. **Do not route; ask EE to correct the wording** | Conflict |
| `PD_INT#`, `PD_I2C` | 3.3 V | The power governor needs the live contract. Firmware has no seam for it | Missing |
| `VBUS_SENSE` | divided | The MCU's own `VBUS` pins do nothing (ST ES0620) | Missing |
| `PWR_FAIL#`, `PWR_BAD` | 3.3 V | On the head board, watching the 24 V that arrives by the cable: one tells both MCUs, one turns the permits off in hardware. The `USB_OK` tone replaces the cable-present check on the CC lines, and a latch holds the stop (safety-circuits.md §3) | Proposed, `OI-PWRSRC-11` |

| Mode | Draw | Contract |
|---|---|---|
| Standby | 1 W | 5 V, 0.5 A |
| EEG only | 2.5 W | 5 V, 1 A |
| Standard T1 | ~17–20 W | 15 V, 2 A |
| T1 peak | ~45–50 W | 20 V, 3 A |
| T2 peak | ~70–74 W | 20 V, 5 A |

- Any PD-compliant charger must work, at reduced power if need be. The app informs and never blocks.
- **The 22 F store has no stated rail voltage, inrush limit or hold-up time.** At 3 A it takes about 7.3 s per volt to charge (note A, inference).
- Patient isolation is undecided and blocks the layout (`OI-PWRSRC-10`). Each port also carries a shielding Layer 5 filter, with no topology given.

## 9. Goggles

| Function | Nets | Level | Status |
|---|---|---|---|
| 24 LED drive channels: six zones × two lenses × two wavelengths, about nine micro-LEDs each | `VIS_<lens>_Z<n>_<wavelength>` ×24 and returns | Current is the only brightness control. **No PWM at any rate** (`REQ-FWHUB-105`) | Count decided 2026-12-09, driver part missing |
| Seat sensor | `GOG_HALL_L`, `GOG_HALL_R` | Must raise an interrupt and stop the light at once (`REQ-FWHUB-21`) | Place of sensor and magnet missing, `OI-BENCH-12` |
| Eye-open sensor | `GOG_IRPROX_L`, `GOG_IRPROX_R` | – | Part missing |
| Hardware current limit at the IEC 62471 ceiling | on the driver | Fixed by a part, not by firmware | Circuit missing |
| Enable | `VISUAL_PERMIT` | Breaks the LED supply | §6.3 |
| EC lens | `EC_L`, `EC_R` | – | Option, missing |

- **Owner: none.** 24 drives, returns and sensors make over 30 conductors on a hinged arm (inference). **Recommend** drivers in the goggle on a short control link, with the switched and current-limited LED supply sent from the hub. The control link must not be able to raise the limit.
- **The sensors need their own small supply,** so that the seat is known before `VISUAL_PERMIT` is given (safety-circuits.md §6). That adds three conductors a side.
- An unplugged goggle must read as not seated. Give the seat line a fail-safe level: HIGH only when a powered sensor sees its magnet.

## 10. Audio cups

| Net, per side | Direction | Status |
|---|---|---|
| `AUD_PLANAR_L+`, `AUD_PLANAR_L-` | hub to cup | Levels missing |
| `AUD_BONE_L+`, `AUD_BONE_L-` | hub to cup | Own insulated conductors. High voltage if piezo (`REQ-AUDIO-04a`) |
| `AUD_MIC_L`, `AUD_MIC_BIAS_L`, `AUD_MIC_RTN_L` | cup to hub, bias to cup | Bias must be switchable off (`REQ-AUDIO-15`) |
| `AUD_SHLD_L` | – | Missing |

- **Owner:** the hub, decided for all active parts (`REQ-AUDIO-04a`). The hub document has no audio section.
- One codec on one SAI block, with at least two planar outputs, one or two bone outputs and two microphone inputs. The firmware names SAI1 to SAI3; the MCU has **SAI1 and SAI2 only** in ST's pin data. A block has two sub-blocks, so this is a reassignment.
- No safety enable, by design. The ≤85 dB SPL ceiling is Class B.
- Blocked by `OI-AUDIOHW-04`, `OI-AUDIOHW-07`, `OI-AUDIOHW-09` and `OI-AUDIOHW-14`.

## 11. Nasal probe

| Net | Direction | Notes | Status |
|---|---|---|---|
| `NAS_L660`, `NAS_L808`, `NAS_R660`, `NAS_R808` | hub to probe | Four LED currents, duty ≤25 % | Current and voltage missing |
| `NAS_LED_RTN` | return | | Missing |
| `NAS_PD_L`, `NAS_PD_R`, `NAS_PD_RTN` | probe to hub | Dose and contact | `OI-NASAL-03` |
| `NAS_REF_LED` | hub to probe | Separates sensor drift from LED drift | Missing |
| `NAS_SLEEVE_R`, `NAS_SLEEVE_OPT` | probe to hub | Sleeve identity, resistive and optical | `OI-NASAL-04` |
| `NAS_TEMP_L`, `NAS_TEMP_R`, `NAS_TEMP_RTN` | probe to hub | **No temperature sensor exists, and one is needed before any thermal limit holds.** Circuit proposed in safety-circuits.md §7 | `OI-NASAL-02`, blocking |

- **Owner:** the hub (`NP-HW-NASAL-001` §1), absent from the hub document. `INTRANASAL_PERMIT` switches the common LED supply.
- Contact and sleeve checks run before the enable, so the reference LED and photodiode supply must not hang on the permit.

## 12. Ear clip

| Conductor | Net | Notes | Status |
|---|---|---|---|
| 1 | `VNS_A1` | EEG reference, µV | Decided |
| 2 | `VNS_A2` | EEG reference, µV | Decided |
| 3 to 6 | not assigned | Left and right stimulation with returns, light source and photodiode | Missing, `OI-VNSCLIP-06` |

- **Six conductors look too few** (inference). Two bipolar ears need four wires if the pads for A1 and A2 are not shared, and the heart sensor needs three. Sharing the pads puts up to 40 mA on the µV reference lines, and a switch must then isolate the ADC (`OI-VNSCLIP-01`). **Recommend** asking for ten conductors with shield, before the common accessory connector is chosen. It affects both tiers (`REQ-UPG-03`).
- **Limits:** ≤40 mA (stop-gap), 50–500 µs, 40 µC/cm² per phase. Compliance voltage is missing: 40 mA into the hub's 5 kΩ limit is 200 V (inference). `OI-VNSCLIP-09` owns the current figure.
- **Contact limit conflict:** 500–5000 Ω at the hub, 500 Ω to 10 kΩ at the safety MCU. The two disagree over the range that matters.
- The plug must give a presence signal that a wearer cannot produce.
- **Owner:** none by name. Recommend the hub PCB.

## 13. Stimulation pads

| Net | Notes | Status |
|---|---|---|
| `STIM_A`, `STIM_B` | One pair, two 25 cm² pads (area provisional). Either may be the anode | Port missing, `OI-MMSOCK-11` |
| `STIM_SHLD` | – | Missing |
| `STIM_ID` | Pad type and area. **A pad smaller than declared is the unsafe case** | Missing, `OI-ART-11` |

- **Source:** one, shared by both modalities, with two permits. tDCS 0.1–2 mA DC. BES/tACS 0.5–40 Hz, ≤1 mA peak on T1.
- **Limits:** 150 mC/cm² per session for DC, 40 µC/cm² per phase for charge-balanced drive, both in the safety MCU on commanded dose.
- **Compliance is missing.** 2 mA into the 10 kΩ accept limit needs 20 V (inference).
- **The MCU has no DAC** in ST's pin data. The "stimulation DAC" of the firmware is an external part. **Recommend** one that clears its output when its reset or clear pin is low, and drive that pin from the active permit.
- **Recommend for the schematic:** a DC-blocking path in BES mode; a hardware current limit just above 2 mA; output shorting or disconnection when neither permit is high. None of these exists in a document. Safety decides whether any becomes a requirement.
- **Interlock between modes:** both permits high at once must drive nothing (inference, one shared source).
- **Owner:** none. Recommend the hub PCB with its own accessory port.

## 14. Vibration pad

| Net | Notes | Status |
|---|---|---|
| `VIB_DRV+`, `VIB_DRV-` | 40 Hz sine to a voice coil, amplifier on the hub (recommend) | Part missing, `OI-ACC-11` |
| `VIB_ID` or `VIB_TEMP` | The document's three-pin connector leaves one spare | Missing |

No enable line exists. `OI-HLIM-15` proposes one from the safety MCU. **Recommend** reserving the pin and the gate now (§22). If the amplifier sits in the pad, the link needs at least four conductors. Site: `OI-TSHELL2-09`.

## 15. Fluxgates and coils

| Net | Notes | Status |
|---|---|---|
| `COIL_X+`, `COIL_X-`, `COIL_Y±`, `COIL_Z±` | Three pairs on the shell. Current-mode drive recommended (note G1 §3.1) | Current, turns and resistance missing, `OI-THBOWL-01` |
| `FLUX_*` | Three axes. Part, count and output type missing | `OI-EMCCAV-11` |
| `TMS_GATE` | Cancellation off 5 ms before a pulse and held 50 ms | T2, no pin or code |

- **The coils are on the shell and the head board sits outside it.** Whether the coil wires need the node's flex at all, or go straight to the head board, is worth asking EE and ME (inference).
- Fluxgates sit inside the shell; their mount is not drawn. Their return never joins the LED return before the hub star point.
- Owner: none. Whether active cancellation stays is `OI-BIBEMF-05`, with the principal.

## 16. Latch sensors

**Superseded, 2026-12-26:** one shell has no bowl latches, so there is nothing to sense. Two conductors and the safety processor's two pins stay reserved, for a "socket frame fitted" loop if Safety wants one ([split-architecture.md](split-architecture.md) §8). The text below holds only for the two-bowl fallback.

Four latches, AL, AR, PL and PR, each report closed. `NP-TOOL-SHELL-002` §5.2 says no modality may be enabled unless all four do. No pin, conductor, contact or hazard row carries that (`OI-TSHELL2-02`).

**Recommend** one closed series loop, `LATCH_LOOP_OUT` to `LATCH_LOOP_RTN`, through four normally-open contacts, read by the safety MCU. A cut wire, an open latch or a lost connector all read as open. Which latch is open is then found by a second, Class B sense. A Hall sensor at each latch needs power, and its failed state must be shown to be "open" before it is chosen. This must settle before `MECH-1`. [safety-circuits.md](safety-circuits.md) §9 adds an end resistor, so that a short between the two wires also reads as open.

## 17. Status LEDs

| Net | Place | Behaviour |
|---|---|---|
| `LED_PWR_G` | Left temple | Green power |
| `LED_FAULT_R` | Left temple | Red blink on fault, always shown, also in stealth mode |
| `LED_USE_A` | Right temple | Amber, follows the session frequency. **It must obey the same photic limits as any flashing light near the eye** (question for Safety, inference) |
| `SAFETY_FAULT_LED` | Hub | From the safety MCU, on a port that carries no enable (FMEA-M08-04) |

The wiring from the hub to the temples has no owner, conductor list or boss contact.

## 18. Fan

`FAN_PWR`, `FAN_PWM`, `FAN_TACH`, `FAN_RTN` on the **off-head board**. Speed is logged. Part, voltage and current are missing. The fan cools the off-head unit, not tiles, and follows a temperature sensor there (`OI-HUB-C24`). **A fan on the head is a fallback only,** if more efficient LEDs do not close the heat gap (D23 in [decisions-needed.md](decisions-needed.md)). It has no connector or pin here.

## 19. Positions reserved for T2

| Reserve | Where | T1 state |
|---|---|---|
| `PBM_1170_PERMIT` | Safety MCU PB7, buffer, boss contact, tail, socket | **No conductor exists past the MCU.** The cranial permit must not stand in for it, because that would bypass the tier gate (`REQ-UPG-01`) |
| Laser enable at the socket | No contact of the 20 is free | Open for T2. The safety MCU must own it in hardware. Options: reuse contact 20 on laser tiles, or a separately switched 24 V supply for boards that carry lasers |
| 24 V boss contacts for 2.5–2.75 A | Boss N1 | Fitted (§3) |
| `TMS_PERMIT` and a timing line at least 5 ms ahead of each pulse | Hub, separate port, `OI-TMS-06` | Space only |
| Cervical accessory, four conductors and shield | Hub accessory port, `OI-CVNSHW-01`, `OI-CVNSHW-08` | Space only |
| 21-channel cap and its drivers | PAN, `OI-TACSDRV-01` | Connector place only. The cap map has no Oz |
| 20 V, 5 A inlet | USB-C, PD part and input path | Rate the copper and connector for 5 A |

`CVNS_EN#`, `TMS_EN#`, `PBM_1170_EN#` and `CLIN_STIM_EN#` keep their pull-ups on T1, and their buffers are not fitted.

## 20. Rail current budget, 34 sockets on seven boards

All sums are inferences from the cited per-part figures.

### 20.1 24 V vault feed

| Case | Power | Current at 24 V | Verdict |
|---|---|---|---|
| Feed as specified | ~35 W | ~1.46 A | The limit. Converter not selected, `OI-HUB-C19` |
| One tile, full peak | 25.0 W | 1.04 A | Fits |
| Six tiles, full peak | 150 W | 6.25 A | 4.3 times the feed. Not permitted |
| One six-tile board, full peak | 150 W | 6.25 A | Not permitted |
| All 20 standard tiles, full peak | 500 W | 20.8 A | Not permitted |
| All 34 sockets fitted, full peak | 850 W | 35.4 A | Not permitted |
| 20 tiles sharing 35 W | 1.75 W each | 0.073 A each | Fits the supply, **not the heat limit** below |
| Six tiles sharing 35 W | 5.8 W each | 0.24 A each | Fits the supply, not the heat limit below |
| **Heat limit, 20 tiles together, electrical** | **18.7 W at 25 °C, 13.9 W at 30 °C** | 0.78 A, 0.58 A | [thermal.md](../checks/thermal/thermal.md); calculated, no margin. It binds long before the feed does |

- **Fewer tiles do not ease the feed.** The governor and a hard current limit still set the total. Neither exists: `OI-HEXTILE-09`, and the "feed hard cap" has no value or circuit. The firmware governor refuses all cranial PBM until it can read the PD contract.
- **Recommend** the hard limit in the `VAULT_FEED_EN` switch: a current-limited part, so that a firmware fault cannot overload the boss. Value: EE, after the emitter choice (`OI-HEXTILE-02`).
- **A limit that trips must latch or retry slowly.** A fast retry would pulse the light, and pulse the bus inside the EEG band (inference).

### 20.2 3.3 V

| Load | Current | Basis |
|---|---|---|
| 20 standard tiles in standby; all 34 | 40 mA; 68 mA | 2 mA each |
| Six active and 28 in standby | 206 mA | 25 mA and 2 mA |
| All 20 active; all 34 | 500 mA; 850 mA | 25 mA each |
| Seven controllers | missing | `OI-SHELL2-11` |
| EEG converter, PAN and I2C parts | missing | |
| Main MCU I/O, eMMC, radio, codec, safety MCU | missing | `OI-HUB-C11` |

**Recommend two 3.3 V branches** from one source: one for the hub and safety parts, one switched and current-limited for the shell (inference). A short on a tile then cannot pull down the safety MCU or its pull-ups. The pull-ups, buffers and safety MCU stay together on the hub branch.

### 20.3 The others

| Rail | Figure | Status |
|---|---|---|
| Store rail, 22 F | Off-head board. Voltage missing | `OI-PWRSRC-11` |
| 24 V on the cable | About 2.1 A at T1 peak, two contacts and two returns | [split-architecture.md](split-architecture.md) §4 |
| 1.8 V to `VDDSMPS` | 1.62–1.89 V, ≥644 mA for the converter alone | Not designed, `OI-EMCSMPS-01` |
| `VDDCORE` | 0.782–0.842 V, 1,051 mA design current, nothing else on it | Provisional |
| eMMC, 3.3 V | Up before the main MCU leaves reset | `OI-FWHUB-62` |
| EEG analog supply | missing | **Recommend** a clean pre-regulated feed over the boss and a low-noise regulator at the PAN |
| Stimulation compliance, pads and ear clip | missing | 20 V for the pads, up to 200 V for the ear clip at the accept limits |
| Goggle LED supply, audio, coils, fan, accessory ports | missing | The hub overhead is one lump of ~6–8 W from the earlier MCU |

## 21. Safety-MCU pin demand

| Function | Pins | Kind | T1 or T2 |
|---|---|---|---|
| SPI from the main MCU | 4 | SPI1 | Both |
| Enable lines | 10 | open-drain output | Six T1, four T2 |
| NTCs: five cranial and one hub | 6 | ADC | See finding S-5 |
| Contact impedance: ear clip, tDCS, BES, cervical ×3 | 6 | ADC | Three T1, three T2 |
| Impedance excitation | 1 | TIM3 output | Both |
| R-peak input | 1 | edge capture | T2 |
| `PBM_CRANIAL_RB` read-back | 1 | input | Both |
| `VAULT_FEED_EN` | 1 | output | Both |
| Fault LED, off the enable ports | 1 | output | Both |
| Key enrolment | 1 | input | Both, `OI-FWHUB-49` |
| Debug | 2 | SWD | Both |
| **Needed** | **34** | 12 ADC inputs | |
| `PWR_ADEQUATE` (proposed, `OI-PWRSRC-11`) | 1 | input | Optional |
| Latch loop | 1–4 | input | Optional until `OI-TSHELL2-02` |
| EEG net presence | 1–2 | input | Optional, `OI-EEGNET-06` |
| Vibration enable | 1 | output | Optional, `OI-HLIM-15` |
| Cervical current sense | 1 | ADC | T2, `REQ-CVNS-03` |
| Read-back of the nine others | 9 | input | Optional, a Safety question |
| **With every option** | **up to 52** | 13 ADC inputs | |

ST's pin data lists 46 I/O-type names on the 48-pin part and 62 on the 64-pin part, `NRST` included. **Two of those names on the 64-pin part are second names for PA9 and PA10, so it has 60 I/O pins** (corrected 2026-12-26). The proposals in [safety-circuits.md](safety-circuits.md) §10 add 19 T1 pins, or 26 with the output senses. The 26 fit only if the five cranial temperature inputs retire, which then leaves four. It is the largest STM32G071 package. The 48-pin figure was not checked again. The firmware's linker file names a 32-pin part, which cannot carry this map.

## 22. The pin clash, `OI-SWCI-58`

### 22.1 What is wrong

- **PA4–PA7 are given to both the SPI link and four impedance inputs.** The impedance driver switches them to analog, which breaks the heartbeat.
- **PB0 and PB1 are given to both the BES and tDCS enables and two impedance inputs.** LOW enables stimulation there, so a sense divider on the pin could turn an output on.
- **PB11 is given ADC channel 12.** ST's pin data gives it channel 15. One cranial temperature is read from the wrong source.
- **PA8 has no TIM2 route** in ST's pin data, which bears on `OI-SWCI-29`.

### 22.2 Options (pin routes checked in ST's pin data; Safety and the principal decide, because this changes Class C code)

| | A. 48-pin, rearranged | **B. 64-pin (recommended)** | C. 48-pin with an external analog mux |
|---|---|---|---|
| SPI1 | PA15, PB3, PB4, PB5 | PD9 `NSS`, PD8 `SCK`, PD5 `MISO`, PD6 `MOSI` | Stays PA4–PA7 |
| Impedance | PA4–PA7, PB0, PB1 | PA4–PA7, PC4, PC5 | One ADC pin and three select lines |
| Enables that move | Six: BES, tDCS, VNS, visual, nasal, cervical | **None** | None if the ADC pin is PB2 |
| ADC inputs left | One, PB2 | None: 12 sense inputs, and four shared with enables | None |
| Room for the options in §21 | About 11 pins | **25 pins** | About 13 pins |
| New failure mode | PB3 and PB4 change from enables to SPI, so old firmware on a new board would drive stimulation pins wrongly | None found | One part stands in front of every contact check |
| Cost to the design | Class C change on six enable pins, all to be re-verified | Class C change on SPI and two sense pins; larger footprint | A safety argument for the mux and its select lines |

### 22.3 Proposed map for option B

| Function | Pin | Function | Pin |
|---|---|---|---|
| `PBM_CRANIAL_EN#` | PA0, unchanged | Impedance ear clip, tDCS, BES, cervical | PA4, PA5, PA6, PA7, unchanged |
| `BES_EN#` … `CLIN_STIM_EN#` | PB0 … PB8, unchanged | Impedance cervical left, right | PC4 (ch 17), PC5 (ch 18) |
| NTC 0, 1, 2 | PA1, PA2, PA3, unchanged | Impedance excitation | PC6 (TIM3_CH1) |
| NTC 3 | PB10 (ch 11) | `RPEAK_IN` | PC7 (TIM2_CH4) |
| NTC 4 | PB11, **channel 15** | `PBM_CRANIAL_RB` | PC0 |
| Hub NTC | PB12 (ch 16) | `VAULT_FEED_EN` | PC1 |
| SPI1 | PD9, PD8, PD5, PD6 | `SAFETY_FAULT_LED` | PC8 |
| Debug | PA13, PA14 | `KEY_ENROLL` | PC2 |

- **Why B:** every enable stays where the firmware, tests and FMEA have it, and the fix leaves pins for the net, latch and vibration questions that are still open.
- **Its limit:** the cervical current sense (T2) finds no free ADC input. It needs the combined cervical impedance input given up, or one of the enables on PA0 or PB0 to PB2 moved to a pin without an ADC input.
- **Confirmed in the datasheet (DS12232 Rev 5):** PA8, PB15, PD0 and PD2 may have a pull-down at reset, so none may carry an active-low enable. PC13 to PC15 have weak drive. The boot use of PA14 is still from general knowledge.
- `OI-HUB-C20` closes with this choice.

## 23. Main-MCU pin demand (STM32N657, VFBGA264, provisional `OI-FWHUB-56`)

| Function | Peripheral | Pins | Status |
|---|---|---|---|
| Safety link and `RPEAK_IN` | SPI | 5 | Decided function |
| EEG | SPI, two chip selects, `DRDY#`, start, reset, power-down | 9 | Provisional |
| Clusters | I2C ×2, switch reset, `ATTN#` | 6 | Provisional |
| `SYNC` | timer | 1 | Decided function |
| `SAFE_EN[0..7]` | GPIO | 8 | Provisional count. **Direct pins, not an expander**, so that reset drops them (recommend) |
| Hub I2C, interrupts | I2C | 5 | Provisional |
| eMMC | SDMMC1, 8 bits, and reset | 11 | Provisional, `OI-FWHUB-62` |
| Audio | SAI and microphone bias | 7 | `OI-AUDIOHW-14` |
| Stimulation sources: DAC bus, clear, read-back, ear-side select | SPI, ADC | 14 | Missing |
| Heart sensor and reference switch | ADC, GPIO | 3 | `OI-VNSCLIP-05` |
| Goggles: driver bus, seat ×2, eye ×2, stop | SPI or I2C, interrupt | 9 | Missing |
| Nasal: four drives, two photodiodes, reference LED, sleeve ×2 | timer, ADC | 9 | Missing |
| Coils and fluxgates | timer or DAC, ADC or SPI | 8 | Missing |
| Vibration | audio or timer | 2 | `OI-ACC-11` |
| LEDs, fan, rear toggle, run control | GPIO, timer | 7 | `OI-FWHUB-42` |
| Radio | SDMMC2, UART, control | 13 | `OI-FWHUB-43` |
| USB, crystal, debug, boot | dedicated or fixed | 9 | `OI-FWHUB-59`, `OI-FWHUB-72` |
| **Sum** | | **~126** | (inference) |

- ST's data lists 165 I/O pins and 20 single-purpose I/O pins, so **the count fits**. Pin-function conflicts and I/O voltage groups have not been checked. That is the first schematic task.
- **Blocks present:** four I2C, six SPI, two SAI, two SDMMC, two ADC. **No DAC.** The two SDMMC blocks go to the eMMC and the radio, so neither has a spare.
- Audio and safety SPI must not share a bus with anything.

## 24. Where a lost supply, cable or reset leaves stimulation on

"Today" is the documented design. No row was tested.

| Event | Today | Leaves a path enabled? | Recommendation |
|---|---|---|---|
| Safety MCU resets or hangs | Watchdog resets it, pins float, pull-ups release | No, while the pull-up rail is up | Same rail for pull-ups, buffers and MCU |
| Pull-up rail lost, driver still powered | Cranial: covered. Other nine: no rule | **Yes, possible on nine lines** | §6.3 pattern |
| Safety MCU loses its supply, pull-up rail alive | Its pin diodes may pull the lines LOW | **Yes, possible** | Same single rail |
| Enable shorted to ground | Cranial: read-back cuts the feed. Others: undetected | **Yes, on nine lines** | Safety to weigh read-back, pins exist in option B |
| Tail or boss contact 13 open | Pull-down, board dark | No | |
| Tail conductor 10 or its boss contact open | Reads as a fault, light cut (proposed) | No | safety-circuits.md §2 |
| Tail contact 11 open | Pull-down, board dark | No | |
| Accessory unplugged in use | Active-high permit falls at the far end; the hub output is live on an open connector | Output live at the socket | Presence sense removes the permit; recessed contacts |
| Main MCU resets | `SAFE_EN[n]` falls. The nine others stay granted until the 1.5 s watchdog. A DAC may hold its last output | **Yes, up to 1.5 s** | Clear the DACs and the goggle drivers from the main MCU's reset line |
| USB-C pulled out | **The 22 F store keeps feeding the outputs, then the rails sag in no defined order** | **Yes, for an unknown time** | With the split: the off-head board stops the `USB_OK` tone, and the head board's stop latch cuts every permit in hardware. `PWR_FAIL#` to both MCUs, and a passive discharge. `OI-PWRSRC-11` |
| Head cable pulled or cut | New with the split | No, as proposed: tone and 24 V are both lost, and either one trips the latch | [split-architecture.md](split-architecture.md) §4.6 |
| One wire of the head cable open or shorted | New with the split | Most cases stop. **One lost wire of a doubled pair does not,** and is found only by a check | Fault table in [split-architecture.md](split-architecture.md) §4.6; none tested |
| 24 V feed switch opens | Light fades as board capacitors empty | Briefly | Bound the capacitance |
| Goggles unplugged or lifted | Interrupt, then a cleared request | No, if the seat line fails safe | §9 |
| EEG net unplugged | Lead-off seen in software | Visual could run blind once the detector is armed | §4.3, §4.5 |
| Open NTC | Reads about 1 °C | **Yes, the thermal cut never comes** | Treat out-of-range as a fault. Class C change |
| Pad lifts during a session | Continuous monitoring not built (`OI-FMEA-05`) | **Yes** | Delivered-current check and a hardware limit |

USB-C removal matters most, because pulling the cable is the accepted stop when the app link is down. As a scale only: if the store ran from 5 V down to 3 V it would hold 176 J, about nine seconds at 20 W (inference; the real voltage is unknown).

### 24.1 Safety findings

| # | Finding | Owner item |
|---|---|---|
| S-1 | The pin map can turn BES or tDCS on through a sense divider | `OI-SWCI-58` |
| S-2 | Nine of ten enables have no specified buffer, rail rule, pull-down or read-back | `OI-SWCI-27`, `OI-HUB-C23` |
| S-3 | The cluster AND gate runs on 3.3 V and its switch on 24 V. With 3.3 V lost the switch input needs its own pull-down | `OI-SHELL2-15` |
| S-4 | An open temperature sensor reads as cold, and one sensor is read on the wrong channel | `OI-SWCI-58`, `OI-SWCI-28` |
| S-5 | **The safety MCU expects five cranial temperatures, and no tail or boss conductor carries any.** Tile sensors end at the Class B cluster controller. `OI-FMEA-06` records that the per-tile limit moved to the tile (Class B), but the firmware still polls five channels from the retired five-slot design. With S-4 an unconnected input reads as cold, so the Class C cranial thermal cut passes everything | `OI-FMEA-06`, `OI-SHELL2-02` |
| S-6 | Unplugging USB-C is not a defined stop | `OI-PWRSRC-11` |
| S-7 | The latch interlock covers every modality and has no wire. **Falls away with one shell** | `OI-TSHELL2-02` |
| S-8 | `REQ-CVNS-09` says the cutoff drives the pin "low", which on the built hardware enables it | No item found |
| S-9 | Contact limits differ: 10 kΩ at the safety MCU, 5 kΩ in the ear-clip and cervical requirements | No item found |
| S-10 | The seizure halt's Class C half can trail by one 200 ms heartbeat | `OI-FWHUB-29` |
| S-11 | 3.3 V stays live on an open socket | Left with Safety in `NP-DRV-SHELL-002` §6.1 |
| S-12 | Impedance inputs connect the safety MCU to stimulator outputs of 20 V or more, with no protection specified | `OI-SWCI-34` |
| S-13 | Vibration and audio have no safety line | `OI-HLIM-15` for vibration; audio by design |
| S-14 | If all three `PGND` contacts of a tile opened, LED current would seek `DGND` | No item found (inference) |

**Decision G2-3 has since chosen a hardware signal from each board** ([safety-circuits.md](safety-circuits.md) §2). For S-5, the choices were sensors on their own conductors, a hardware over-temperature output from each board in the safety group, or a recorded decision that the Class B tile throttle is enough. The third would have removed a Class C control, so it is an ISO 14971 decision.

## 25. Decisions this file waits on

| Decision | Who | Recommendation |
|---|---|---|
| Safety-MCU package and pin map, `OI-SWCI-58` | Safety, then the principal (Class C) | Option B, 64 pins |
| The over-temperature circuit and its trip point, S-5 | Safety. The principal has chosen one signal per board (G2-3) | [safety-circuits.md](safety-circuits.md) §2, before `MECH-1` |
| What a USB-C pull must do, `OI-PWRSRC-11` | Safety and EE, then the principal | A defined stop with early warning and passive discharge |
| The cranial buffer pattern on the other nine lines | Safety | Yes |
| Oz channel, `OI-FWHUB-34` | Clinical and EE | A second converter |
| One accessory connector family, and the ear clip's conductor count | EE and ME, both tiers | One family, more than six conductors for the clip |
| Tail count | EE | Eight positions |
| One or two local amplifier areas on each board | EE and EMC | As [board-envelopes.md](board-envelopes.md) §2 |
| Is storage on or off the head? | The principal | On the head, with the main MCU |
| I2C switches at the PAN | EE, `OI-HUB-C15` | Yes, two buses |
| Shell to DRL or to ground | EE | None made here. It must come first |
| A PAN specification, and an accessory section in the hub document | Hardware lead | Write both before the schematics |
