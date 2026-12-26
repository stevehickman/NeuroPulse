# C: Cluster controllers, tails and shell wiring (review notes)

**Read at commit:** `b24d0dc0c`

**Status:** COMPLETE for the scope below. Gaps are in §9.

**Scope:** the 18 cluster-controller boards, their 12-pin tails, and the wiring laminated into the inner bowl (L1). Read-only extraction. It decides nothing.

**Sources and short names**

- **SHELL2** = NP-DRV-SHELL-002 Rev 13 (2026-12-09), `docs/np_drv_shell_002.md`. DRAFT, not a tooling baseline. Its lattice is PROVISIONAL pending `REG-1` / `ACT-1`.
- **HUB** = NP-HW-HUB-001, `docs/np_hw_hub_001.md`: §3.1, §5, §7.2.2, §7.2.5, §7.2.6, §7.4, §8.1 and §11.
- **MAP** = `hardware/np_socket_map_v1.json`.
- **SVG** = `docs/diagrams/np_hextile_cluster_map.svg`, the only committed record of which socket is in which cluster.
- **HEXTILE** = NP-HW-HEXTILE-001; **RISK4** = NP-RISK-004; **GEOM** = NP-HELMET-GEOM-001. Read only at the sections cited.
- **PEND** / **DONE** = `docs/status/pending-decisions.md` / `docs/status/completed-decisions.md`.
- **CLAUDE** = `CLAUDE.md`.

**Marks:** DECIDED, PROVISIONAL and OPEN are the source's status. **[INFERENCE]** marks my reading. "Not specified" means these sources give no value. Costs are left out on purpose. Every shielding dB figure is a design target, not a measurement (CLAUDE §4.3).

## 1. Controller parts

| Function | Part | Qty per controller | Package | Status | Citation |
|---|---|---|---|---|---|
| Cluster MCU: I2C slave to hub, I2C master to local switch, 12-bit ADC, timers | STM32G071 | 1 | UFQFPN32 | DECIDED 2026-08-11 | SHELL2 §3.2 |
| Socket spring contacts, three free heights for mating order | not named | up to 8 × 20 | 2.00 mm pitch, two staggered rows (`REQ-SKT-01`) | Count decided; height gaps OPEN (`OI-SHELL2-12`, `OI-HEXTILE-28`) | SHELL2 §3.2, §5.1.4 |
| I2C segment switch, 8 channels | PCA9548A | 1 | not specified | Named | SHELL2 §3.2, §3.4 |
| Photodiode current mux, 16:1 | 2 × TMUX1308 class | 1 set | not specified | Class named | SHELL2 §3.2 |
| Shared switched-gain transimpedance amplifier | DG2788A switch + zero-drift op-amp (op-amp not named) | 1 | not specified | Partly named | SHELL2 §3.2, §3.3 |
| NTC mux, 8:1 | not named | 1 | not specified | Part OPEN | SHELL2 §3.2 |
| Electrode mux, low-leakage analog, up to 16 inputs (12 at the 6-tile maximum) | not named | not specified | not specified | OPEN: part, count, on-resistance and leakage (bounded by `SH2-DRC-27`) | SHELL2 §3.2, §3.5 |
| Cluster power gate, high-side load switch, 24 V rated | not named | 1 | not specified | Part OPEN | SHELL2 §3.2 |
| All-seated gate, 8-input NOR | 74HC4078 class | 1 | not specified | Class named; part OPEN (`OI-SHELL2-15`) | SHELL2 §3.2, §6.2 |
| 3-input AND | not named | 1 | not specified | OPEN (`OI-SHELL2-15`) | SHELL2 §3.2 |
| Gate self-test diodes, one in series with each `SEAT#` input | not named | 8 | not specified | OPEN (`REQ-SKT-05`) | SHELL2 §3.2 |

### 1.1 Resistor and capacitor values

| Item | Value | Status | Citation |
|---|---|---|---|
| TIA feedback, silicon photodiode | 47 kΩ | Given (quoted from HUB Rev 2 §3) | SHELL2 §3.3 |
| TIA feedback, InGaAs photodiode | 22 kΩ | Given (same) | SHELL2 §3.3 |
| I2C pull-ups | one 4.7 kΩ pair per segment (18 segments, 36 resistors) | Given | SHELL2 §3.4 |
| I2C pull-ups per PCA9548A downstream channel | not specified | OPEN (`OI-HUB-C04`) | SHELL2 §3.4 |
| `SEAT#` to `PGND`, on the module and not on the controller | 1 kΩ | Given | SHELL2 §5.1.3(a) |
| `SEAT#` pull-ups on the controller | 8 pieces, value not specified | OPEN (`OI-SHELL2-15`) | SHELL2 §3.2, §6.2 |
| Seat-gate RC filter + bypass diode | 1 set, values not specified | OPEN (`OI-SHELL2-15`) | SHELL2 §3.2 |
| Pull-downs on `SAFE_EN[n]` and `PBM_CRANIAL_PERMIT` at every receiver | required, value not specified | OPEN value | SHELL2 §6 (HUB-REQ-C06 (c)) |
| Bulk decoupling, ceramic + polymer | sized for edges only; value and count not specified | OPEN | SHELL2 §3.2, §9.2 |

Not fitted: UID EEPROM and `ZONE_ID` (SHELL2 §5.1.4).

## 2. Circuit blocks and nets

- **Five networks.** N1 power, N2 control, N3 local sense, N4 electrode, N5 safety enable. N3 never leaves a cluster (SHELL2 §3, §5.2).
- **Control tree.** Hub i.MX RT1062 LPI2C1–4 → one PCA9548A-class 8-channel switch per bus (32 segments: 18 used, 14 spare) → one controller per segment → controller PCA9548A → up to 8 sockets. 400 kHz, 400 pF ceiling. Dynamic addresses derived from the UID (D-7). Addressed-read and broadcast-write modes (SHELL2 §3.4). The hub processor has since changed (§7).
- **Photodiode chain.** PD1 and PD2 of up to 8 sockets → 16:1 current mux → one shared TIA, gain set per sample by register write over I2C, no hub GPIO (SHELL2 §3.2, §3.3). Photocurrent 14–72 µA (SHELL2 §2.2).
- **NTC chain.** 8:1 mux → cluster MCU ADC (SHELL2 §3.2).
- **Electrode chain.** Two inputs per socket, `ELEC` and `ELEC_REC`, into the low-leakage mux; output on N4 to the PAN (SHELL2 §3.2, §3.5).
- **Load switch.** The 24 V high-side switch conducts only on `SAFE_EN[n]` AND `PBM_CRANIAL_PERMIT` AND filtered `ALL_SEATED` (SHELL2 §3.2, §6.1).
- **All-seated gate.** Each of eight `SEAT#` inputs is pulled up to `VCC_3V3`, so an open socket reads high; one 8-input NOR forms `ALL_SEATED`. No software in the path. Unpopulated positions are tied asserted on the board, never floating (SHELL2 §6.1, §6.2).
- **Self-test.** 8 series diodes, plus a test output and a read-back on two cluster MCU pins (SHELL2 §3.2, `REQ-SKT-05`).

## 3. Pinouts

### 3.1 Socket contacts, 20 (SHELL2 §5.1.4)

Row numbers here are SHELL2's list order. HEXTILE's pin numbers differ: `SEAT#` = 19, `ELEC_REC` = 20, `ELEC` = 13/17, `ELEC_SHLD` = 14/18, `ALERT#` = 12/8.

| Row | Net | Contacts | Voltage | Current and notes |
|---|---|---|---|---|
| 1 | `VLED+` | 3 | 24 V | Tile peak 25.0 W = 1.04 A; 0.35 A per contact, 0.52 A with one lost; contact rating ≥1.0 A |
| 2 | `PGND` | 3 | return | LED return only, paired 1:1 with `VLED+` |
| 3 | `V3V3` | 1 | 3.3 V | ≤2 mA standby, ≤25 mA active |
| 4 | `DGND` | 1 | return | not specified |
| 5 | `SDA` | 1 | not specified | I2C |
| 6 | `SCL` | 1 | not specified | I2C, 400 kHz |
| 7 | `SYNC` | 1 | not specified | Consumer is `OI-HUB-C05` |
| 8 | `ALERT#` | 1 | not specified | Open drain, wire-OR per cluster |
| 9 | `PD1_K` | 1 | not specified | Photocurrent, 14–72 µA (§2.2) |
| 10 | `PD2_K` | 1 | not specified | As above |
| 11 | `NTC` | 1 | not specified | not specified |
| 12 | `AGND` | 1 | return | Sense return, separate from `PGND`, star at the controller |
| 13 | `ELEC` | 1 | not specified | EEG record + tES; ≤2 mA T1 / ≤4 mA T2 (§5.1.7) |
| 14 | `ELEC_SHLD` | 1 | DRL-driven | Shared by rows 13 and 16 |
| 15 | `SEAT#` | 1 | pulled up to 3.3 V on the controller (§6.2) | Last to mate |
| 16 | `ELEC_REC` | 1 | not specified | Recording only, no path to a tES driver |

Contact rules (SHELL2 §5.1.4 to §5.1.6): ≤50 mΩ, ≥500 cycles, ≥0.8 µm hard gold, 2.00 mm pitch, springs in the socket, gold pads on the module. Power pairs contiguous and broadside at one end, `SEAT#` at the other, analog in the centre (ALT-SKT-D, adopted). Force 0.3–0.5 N per contact: 6.0–10.0 N per module, 36.0–60.0 N per 6-tile plate (`OI-SHELL2-03`(b)). The row split at 20 contacts is OPEN: 10 + 10 has a 180° mis-key problem, 9 + 11 is the alternative.

### 3.2 Controller tail, 12 pins (SHELL2 §5.2)

| Pin | Net | Voltage | Current |
|---|---|---|---|
| 1–2 | `VLED+` | 24 V | ~0.73 A each; worst-case cluster feed ~1.46 A, the whole-vault figure (§5.4) |
| 3–4 | `PGND` | return | Broadside pair with 1–2 |
| 5 | `V3V3` | 3.3 V | not specified for the tail |
| 6 | `DGND` | return | not specified |
| 7 | `SDA` | not specified | not specified |
| 8 | `SCL` | not specified | not specified |
| 9 | `SYNC` | not specified | not specified |
| 10 | `ALERT#` | not specified | not specified |
| 11 | `SAFE_EN[n]`, active-high | not specified | Conditional: may drop, leaving 11 pins (§7.1a) |
| 12 | `SHLD` | drain / guard reference | not specified |

N3 is absent from the tail, and the N4 lanes are a separate shared bundle (SHELL2 §5.2). Hub side: 18 × 12 = 216 conductors; 20 positions provisioned = 240 (SHELL2 §5.3).

## 4. Board, bowl and mechanical limits

### 4.1 Controller board

| Item | Value | Status | Citation |
|---|---|---|---|
| Thickness (PCB-1) | 0.80 mm nominal, ±0.08 mm | DECIDED 2026-09-21 | SHELL2 §3.2 |
| Construction | 4-layer rigid-flex; tail integral | DECIDED 2026-09-21 | SHELL2 §3.2, §10.1 |
| 0.60 mm alternative | Not selected without a fab design review | DECIDED | SHELL2 §3.2 |
| Outline, copper weight, layer assignment, tail thickness | not specified (0.20 mm flex stack is used as an example in REQ-BR2-01) | OPEN | SHELL2 §3.2, §8.3 |
| Position (BOARD-1) | Cluster's PAN-facing edge, on the cluster's mirror axis, not the centroid | DECIDED 2026-09-21 | SHELL2 §3.2 |
| Position against the clamp boss (PACK-1) | Boss 23.09 mm from the cluster centre, board 46.19 mm, on the same axis | DECIDED 2026-09-21 | GEOM §2 |
| Face | Gap-facing (outboard) side of L1 | Given | SHELL2 §4.1 |
| Fixing | Laminated into L1; never moves. The clamp plate is a separate part and carries no conductors | Given | SHELL2 §8.1 |

### 4.2 Bend and flex rules

| Rule | Value | Citation |
|---|---|---|
| Static bend radius, every formed bend in a tail | ≥12.5 mm (REQ-BR2-01) | SHELL2 §8.3 |
| Dynamic bend radius | ≥25 mm; no module-interconnect path flexes in service (REQ-BR2-02) | SHELL2 §8.2, §8.3 |
| Keep-out from a rigid-flex transition, stiffener, boss or carrier edge | No bend within 5 mm (REQ-BR2-03) | SHELL2 §8.3 |
| L1 geometry enforces the bend radius by construction | REQ-BR2-04 | SHELL2 §8.3 |
| No formed bend under a clamp plate or a socket | REQ-BR2-05 | SHELL2 §8.3 |
| Tile to carrier sense run (N3) | ≤50 mm | SHELL2 §3 (N3 row), SH2-DRC-03 |

### 4.3 The 18 clusters

- The partition is six forced midline clusters plus two mirror-image bands of six; 18 is provably minimal for the v1 lattice. Sizes are 3–6 tiles (HEXTILE §8.2.1; SHELL2 §3.1). PROVISIONAL on `REG-1` / `MECH-2` (HUB §11 `OI-HUB-C13`).
- **MAP holds no cluster data.** It gives 80 sockets with row, column and interim-ellipsoid coordinates. Membership below was read from the SVG text labels: 80 sockets, each in exactly one cluster.
- Columns 5 and 6 are **[INFERENCE]**, my arithmetic, not source figures. *Edge reach* is the smallest possible straight-line distance, in the flat 40 mm lattice, from any point on the cluster's rear boundary to the farthest tile centre. *Feed* is the approximate surface distance from the cluster's nearest socket to an assumed PAN at the rear rim centreline, on MAP's interim ellipsoid. A routed tail is longer.

| Cluster | Centre | Sockets | Tiles | Edge reach, mm | Feed, mm |
|---|---|---|---|---|---|
| C1 | 2 | 1, 2, 3, 6, 7 | 5 | 61 | 366 |
| C2 | 11 | 4, 5, 10, 11, 18, 19 | 6 | 61 | 282 |
| C3 | 13 | 12, 13, 14, 20, 21 | 5 | 61 | 305 |
| C4 | 15 | 8, 9, 15, 16, 22, 23 | 6 | 61 | 282 |
| C5 | 26 | 17, 25, 26, 34 | 4 | 60 | 209 |
| C6 | 29 | 28, 29, 30, 37, 38 | 5 | 61 | 235 |
| C7 | 32 | 24, 32, 33, 41 | 4 | 60 | 209 |
| C8 | 35 | 27, 35, 36, 44 | 4 | 60 | 186 |
| C9 | 40 | 31, 39, 40, 48 | 4 | 60 | 186 |
| C10 | 43 | 42, 43, 51 | 3 | 46 | 134 |
| C11 | 46 | 45, 46, 47, 54, 55 | 5 | 61 | 161 |
| C12 | 49 | 49, 50, 58 | 3 | 46 | 134 |
| C13 | 52 | 52, 53, 59, 60 | 4 | 60 | 100 |
| C14 | 57 | 56, 57, 64, 65 | 4 | 60 | 100 |
| C15 | 62 | 61, 62, 63, 68, 69 | 5 | 61 | 87 |
| C16 | 72 | 66, 67, 72, 73, 77 | 5 | 60 | 19 |
| C17 | 74 | 74, 78, 79 | 3 | 46 | 24 |
| C18 | 76 | 70, 71, 75, 76, 80 | 5 | 60 | 19 |

## 5. Wiring in the inner bowl and the hub interface

### 5.1 Routing in L1 (SHELL2 §4.1, §4.2)

| Face | Carries |
|---|---|
| Scalp-facing | Sockets; N4 electrode lanes under a DRL-driven guard plane |
| Laminate core | N1 broadside pairs; N2; N5 |
| Gap-facing | Controller components |

- N1 is separated from N4 by the L1 wall, about 2–3 mm (SHELL2 §4.1).
- All 18 tails run to the PAN at the occiput centreline and are laminated in, not harnessed (SHELL2 §4.2).
- The PAN holds the inner end of the cluster bus, the ADS1299 bank, the tES driver interface and the power feed point (SHELL2 §4.2).

### 5.2 Boss and hub connectors

| Item | Value | Citation |
|---|---|---|
| Crossing | One shared posterior-centre blind-mate boss; no second aperture | SHELL2 §4.3 |
| Contact groups with independent returns | {N1 power}, {N2/N5 digital + safety}, {N4 post-ADC digital}, {fluxgate/coil harness} | SHELL2 §4.3 |
| Shared return between the power and fluxgate/coil groups | Prohibited; star at the Hub PCB | SHELL2 §4.3 |
| Tail connectors at the hub | 18 populated, 20 positions, 12 pins each: 216 pins, 240 if full | SHELL2 §7.1; HUB §7.4 |
| Hub I2C | 4 × PCA9548A, 32 segments, 18 used | SHELL2 §7.1; HUB §7.4 |
| Safety-MCU enable | 1 broadcast Class C line, `PBM_CRANIAL_EN#`, inverted on the hub to `PBM_CRANIAL_PERMIT` | HUB §7.4, §7.2.5 |
| 24 V feed | Boost, 15–20 V in, ~35 W, ~1.46 A, on the Hub PCB (provisional) | HUB §7.4 |
| Boost loop bandwidth | kHz class, ≥10 × the highest PBM PWM frequency (HUB-REQ-C04) | HUB §7.4 |
| Independent feed cut | `VAULT_FEED_EN`, active-high, series switch downstream of every 24 V source (HUB-REQ-C07) | HUB §7.2.6 |
| ADS1299 interface | SPI across the boss; bank at the PAN | HUB §7.4 |

### 5.3 EMI rules that constrain layout (SHELL2 §9.3–§9.5)

| ID | Rule |
|---|---|
| REQ-EMI-06 | Each `VLED+`/`PGND` pair broadside with full overlap; dielectric ≤0.2 mm; loop area ≤25 mm² per cluster feed |
| REQ-EMI-07 | LED return only in its paired `PGND`; no plane or chassis |
| REQ-EMI-08 | No LED or tES return through the shell, shield, mu-metal or any DRL-driven structure |
| REQ-EMI-09 | N1 is a tree from the PAN, never a ring |
| REQ-EMI-03 | Bus traffic and PBM phase locked to the EEG/fluxgate sample frame, with quiet windows |
| REQ-EMI-04 | No spread-spectrum or dithered LED PWM |
| REQ-EMI-05 | Self-field subtraction uses measured dose telemetry, not commanded current |
| REQ-EMI-10 | No conductive addition to L1 without fluxgate re-qualification |
| REQ-EMI-11 | Cancellation recalibrates when the module map is rebuilt |

- Injected EEG artifact limit: <5 µVpp with every LED at full PWM (SHELL2 §9.1, SH2-DRC-16). The old ≥15 mm separation is not achievable and is not claimed (§9.1).
- Holding a 40 Hz pulse on the tile would take 15.6 mF per tile, so the therapeutic band cannot be filtered off the bus (SHELL2 §9.2).

## 6. Power, safety and thermal limits

| Item | Value | Citation |
|---|---|---|
| Vault PBM instantaneous ceiling | ~35 W, ~1.46 A at 24 V | SHELL2 §5.4 |
| Worst-case feed for one cluster | The whole vault budget, ~1.46 A; never 1/18 of it | SHELL2 §5.4, SH2-DRC-02b |
| Tile peak | 25.0 W, 1.04 A | SHELL2 §5.1.5 |
| Power governor | Vault-wide, in watts against the negotiated PD contract, never a tile count | SHELL2 SH2-DRC-02b |
| Series enable for each load switch | `PBM_CRANIAL_PERMIT` AND `SAFE_EN[n]` AND filtered `ALL_SEATED`; the tES selector takes the same enable | SHELL2 §6.1, §6.2 |
| Who drives `SAFE_EN[n]` | The hub (Class B), not the cluster controller it gates | HUB §7.2.2 (HUB-REQ-C05) |
| Cutoff on watchdog expiry | All cluster rails off in <50 ms | SHELL2 SH2-DRC-14 |
| Permit buffer | Pull-up and buffer on the same rail; pull-down at every receiver; output must not source current when unpowered | HUB §7.2.5 |
| Permit read-back | Two consecutive mismatched reads cut `VAULT_FEED_EN`; recovery needs a power cycle | HUB §7.2.6 |
| `SEAT#` pull-up bound | `R_pu > 1 kΩ × (VCC_3V3 / V_IL,max − 1)` at worst-case tolerance | SHELL2 §6.2 (REQ-SKT-03) |
| Seat filter | No added delay on opening; hold-off on re-seating, value not specified | SHELL2 §6.2 (REQ-SKT-04) |
| Seat-gate self-test | Every power-up, before `SAFE_EN[n]`; the hub withholds the enable on a failure or a missing report. Not built | SHELL2 §6.2 (REQ-SKT-05) |
| Open socket | 24 V is removed; `VCC_3V3` stays live | SHELL2 §6.1 |
| Controller dissipation | not specified; continuous, not duty-cycled | SHELL2 §10.3 |
| Inter-bowl gap | Treated as stagnant air, 0.231 m²K/W, ~59 % of the outward resistance. Heat put there tends to flow inward | SHELL2 §10.3 |

- `RISK-SHELL-03` is **HIGH**, re-scored from CRITICAL on 2026-09-25; the target is MEDIUM once HUB-REQ-C07 is verified (RISK4 §2.3; DONE line 391).
- An open socket is `RISK-SHELL-05`. Its residual, S3 × P1, is provisional until SH2-DRC-29 passes and Safety confirms (PEND line 128).

## 7. Contradictions

| # | Conflict | Where | Why it matters |
|---|---|---|---|
| X1 | **RESOLVED 2026-12-26 (the principal, `OI-HUB-C25`): a 13th tail conductor, so 13 pins per tail, 234 at the hub, 260 at 20 positions. Every 12-pin, 216 and 240 figure in these notes predates it.** As read: **`PBM_CRANIAL_PERMIT` has no conductor in the tail.** Every cluster board must receive it as well as `SAFE_EN[n]`. The 12-pin table has `SAFE_EN[n]` on pin 11 and no permit pin. Without a spare pin the tail becomes 13 | HUB §7.2.5 (a), (d) and SHELL2 §6.1 against SHELL2 §5.2 | The Class C cut cannot reach the load switches as drawn. Tracked by `OI-HUB-C25`, raised 2026-12-25 on `main` (#1591), after the commit these notes were read at. `OI-HUB-C22` assumes the net runs "over the cluster tails" |
| X2 | **The 12 → 11 pin reduction assumes `SAFE_EN[n]` becomes the broadcast.** HUB-REQ-C05 and REQ-SKT-05 need it per cluster, so the hub can withhold one cluster | SHELL2 §7.1a against HUB §7.2.2 and SHELL2 §6.2 | **[INFERENCE]** The reduction looks unavailable; X1 pushes the count the other way. Closed with X1: the reduction is not taken |
| X3 | **Board position against the 50 mm sense run.** With the board on the PAN-facing edge, 15 of 18 clusters cannot get within 50 mm of their farthest tile centre; the best case is 60–61 mm | SHELL2 §3.2 (BOARD-1), GEOM §2 (PACK-1) against SHELL2 §3, SH2-DRC-03 | **[INFERENCE]** from §4.3. Only C10, C12 and C17 pass. BOARD-1 says the analog path is unaffected |
| X4 | **Loop area against feed length.** 25 mm² allows 250 mm of feed at 0.1 mm dielectric and 125 mm at the permitted 0.2 mm. SHELL2 works one 200 mm example | SHELL2 §9.3 | **[INFERENCE]** C1–C4 (282–366 mm) fail even at 0.1 mm; at 0.2 mm only C13–C18 pass |
| X5 | **Where the tails end.** 18 tails converge on the PAN, yet 18 × 12 conductors land on hub connectors; HUB §3.1 draws a differential multi-drop bus through the boss | SHELL2 §4.2, §7.1; HUB §3.1, §5.1 | Sets the boss contact count. One transceiver pair or four is undecided (HUB §5.2, `OI-HUB-C15`) |
| X6 | **`SAFE_EN[n]` driver.** Pin table and N5 row say "direct from the Safety MCU"; HUB-REQ-C05 says the hub. SHELL2 §7.3 row 4 and HUB §7.4 response 4 still carry the old answer | SHELL2 §3, §5.2, §7.3; HUB §7.2.2, §7.4 | HUB-REQ-C05 is the later decision |
| X7 | **Hub processor.** Both documents specify the i.MX RT1062 and LPI2C1–4. It was replaced by the STM32N657 on 2026-12-22 | SHELL2 §3.4, §7; HUB §3.1, §7.4; CLAUDE §4.1 | Four hub I2C buses must be re-confirmed on the new part |
| X8 | **Tile power.** ≤3 W sustained per tile here; HEXTILE has 6.25 W average and 25.0 W peak | SHELL2 §5.4 | Conductor sizing depends on it (`OI-SHELL2-05`). **[INFERENCE]** One tile at peak uses 1.04 A of a 1.46 A budget, so two cannot peak together |
| X9 | **Contact plating.** ≥0.5 µm in SH2-DRC-09; ≥0.8 µm in §5.1.4 and §10.2 | SHELL2 | The checklist would pass an under-plated part |
| X10 | **Degraded contact.** §5.1.5 gives 0.52 A after losing one `VLED+`; SH2-DRC-10a passes at ≤0.5 A | SHELL2 | 1.04 A / 2 = 0.52 A, so the adopted count fails its own check |
| X11 | **Mating cycles.** ≥500 in §5.1.4; ≥1,000 in SH2-DRC-08 | SHELL2 | Affects contact selection |
| X12 | Segregated boss returns are cited as REQ-EMI-05, which is the self-field subtraction rule | SHELL2 §4.3, SH2-DRC-20 against §9.5 | The return-segregation rule has no ID of its own |
| X13 | The 3.3 V net is `V3V3` in the pin tables and `VCC_3V3` in §5.1.6a and §6 | SHELL2 | Two names for one conductor, which §5.1.7 forbids |
| X14 | HUB §8 marks its whole BOM void because it assumed the front end moved to the tile. SHELL2 §3.3a kept the front end on the controller, and §10.1 still uses the HUB §8.1 list | HUB §8; SHELL2 §3.3a, §10.1 | The part list is usable as a function list only |

## 8. Open items

### 8.1 The nine requested

| Item | State | Needed to close | Citation |
|---|---|---|---|
| `OI-SHELL2-02` boss segregation | OPEN, time-boxed: one of six inputs that must close before `MECH-1` cuts | Contact-group layout | SHELL2 §12; PEND line 921; DONE line 387 |
| `OI-SHELL2-03` contact count and clamp force | Count CLOSED (19, then 20). Part (b) OPEN | One-handed study at 36.0–60.0 N on a 6-tile plate | SHELL2 §12; PEND lines 901, 915; DONE lines 196, 1129 |
| `OI-SHELL2-04` supplier category | OPEN; no later log entry | A rigid-flex-into-moulding supplier that can place, program and test boards | SHELL2 §12; DONE line 135 (raised) |
| `OI-SHELL2-05` quotations and tile power | OPEN; no later log entry | Quotes; reconcile X8 | SHELL2 §12; DONE line 135 (raised) |
| `OI-SHELL2-11` controller heat in the gap | OPEN; no later log entry | Dissipation per board, and a thermal case with the source on the gap side | SHELL2 §12; DONE line 195 (raised) |
| `OI-SHELL2-12` contact working deflection | OPEN | Bench measurement on a curved pair | SHELL2 §12; DONE lines 406, 1265 |
| `OI-SHELL2-15` all-seated gate | NARROWED 2026-12-09 | Pull-up value, parts, hold-off time, placement, MCU pin budget, firmware, plug specification, cost | SHELL2 §12; DONE line 1069 |
| `RISK-SHELL-03` | Polarity RESOLVED; HIGH | Build and verify HUB-REQ-C07 | RISK4 §2.3; DONE lines 388, 391 |
| `SH2-DRC-05a` pad array | OPEN check | Row split, 20th pad position, three pin heights | SHELL2 §11; DONE line 301 |

`OI-SHELL2-04`, `-05`, `-11` and `-12` do not appear in PEND. Their only open record is SHELL2 §12.

### 8.2 Others that block the controller or the wiring

| Item | Blocks | Citation |
|---|---|---|
| `OI-HUB-C02`, `-C03`, `-C04` | Photodiode mux, final MCU, I2C pull-ups | HUB §11 |
| `OI-HUB-C05` | What `SYNC` drives on smart tiles | HUB §11 |
| `OI-HUB-C10`, `-C13` | Machine-readable socket-to-cluster table | HUB §11 |
| `OI-HUB-C11` | 3.3 V current budget | HUB §11 |
| `OI-HUB-C15` | Bus topology rewrite (X5) and recost | HUB §5.2, §11 |
| `OI-HUB-C19` | 24 V boost sizing and parts | HUB §11 |
| `OI-HUB-C20`, `-C22`, `-C23` | Safety-MCU package (~25 I/O); permit and feed-cut schematic; its firmware | HUB §11 |
| `OI-SHELL2-06`, `-07` | Bus dwell-time budget; self-field budget | SHELL2 §12 |
| `OI-SHELL2-13` | `SEAT#` sees lift only at its own position, so a tilted tile can read seated | SHELL2 §12 |
| `OI-HEXTILE-28` | Spring-pin height gaps and pin selection | SHELL2 §3.2; DONE line 1265 |

## 9. What is missing

- **A schematic for the controller.** Only function lists exist.
- **Board outline and component area**, so its fit at the 46.19 mm station is unchecked.
- **Named parts** for the op-amp (MCP6V51 / OPA378 class only), NTC mux, electrode mux, load switch, AND gate and diodes.
- **An MCU pin budget** (SHELL2 `OI-SHELL2-15` says no document holds one). **[INFERENCE]** The functions listed already need about 18 pins: two I2C ports (4), photodiode mux select (4), gain (1), photodiode ADC (1), NTC select (3), NTC ADC (1), `SYNC` and `ALERT#` (2), seat test and read-back (2). Electrode-mux control and debug come on top, in a 32-pin package.
- **How `SAFE_EN[n]` is generated at the hub:** 18 outputs, no part or pins given.
- **Tail stack-up:** copper weight, conductor width, spacing and `VLED+` voltage-drop budget.
- **Connector part numbers** for the hub tail connectors and the boss contacts.
- **3.3 V source, budget and per-tail current.**
- **PAN board definition.** SHELL2 lists what it hosts, but gives no outline, parts or position beyond "occiput centreline".
- **N4 lane details:** pitch, guard geometry and total conductor count.
- **ESD and fault protection** on the socket contacts beyond a cost-line mention (SHELL2 §10.1).
- **Costs**, left out: `docs/np_cost_001.md` was not read for these notes.
