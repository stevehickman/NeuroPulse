# C: Cluster controllers, tails and shell wiring (review notes)

**Read at commit:** `b24d0dc0c`.

**Status:** COMPLETE for the nine requested headings; the gaps are in §9.

**Scope:** the 18 cluster-controller boards, their 12-pin tails, and the wiring laminated into the inner bowl (L1). Read-only extraction. It decides nothing.

**Sources and short names**

- **SHELL2** = NP-DRV-SHELL-002 Rev 13 (2026-12-09), `docs/np_drv_shell_002.md`. DRAFT, not a tooling baseline. Its lattice is PROVISIONAL pending `REG-1` / `ACT-1`.
- **HUB** = NP-HW-HUB-001 Rev 13 (2026-12-15), `docs/np_hw_hub_001.md`. DRAFT. Read: §4, §7.4, §8.1 in full; other sections where cited. HUB marks every figure in its §8 VOID (see K-07), so parts from there are indicative.
- **HEXTILE** = NP-HW-HEXTILE-001, `docs/np_hw_hextile_001.md`, only where cited.
- **SVG** = `docs/diagrams/np_hextile_cluster_map.svg`, the only source of cluster membership.
- **MAP** = `hardware/np_socket_map_v1.json`.
- **RISK4** = NP-RISK-004, `docs/np_risk_004.md`.
- **CLAUDE** = `CLAUDE.md`.

**Marks:** DECIDED, PROVISIONAL and OPEN are the source's status. **[INFERENCE]** marks my reading. "Not specified" means these sources give no value. Costs are left out on purpose. Every shielding dB figure is a design target, not a measurement (CLAUDE §4.3).

## 1. Controller parts

| Function | Part | Qty per controller | Package | Status | Citation |
|---|---|---|---|---|---|
| Cluster MCU: I2C slave to hub, I2C master to local switch, 12-bit ADC, timers | STM32G071 | 1 | UFQFPN32 | DECIDED 2026-08-11 | SHELL2 §3.2 |
| Socket spring contacts, three free heights for mating order | not named | up to 8 × 20 | 2.00 mm pitch, two staggered rows (`REQ-SKT-01`) | Count decided; height gaps OPEN (`OI-SHELL2-12`, `OI-HEXTILE-28`) | SHELL2 §3.2, §5.1.4 |
| I2C segment switch, 8 channels | PCA9548A | 1 | TSSOP-24 | Named | SHELL2 §3.2, §3.4, §10.1 |
| Photodiode current mux, 16:1 | 2 × TMUX1308 class (alternative ADG706) | 1 set | not specified | Class named; selection OPEN (`OI-HUB-C02`). Limits: 3.3 V supply, Ron ≤4 Ω, off-leakage ≤±5 nA at 85 °C, charge injection ≤5 pC | SHELL2 §3.2; HUB §6.2 |
| Shared switched-gain transimpedance amplifier | DG2788A switch + zero-drift op-amp, MCP6V51 / OPA378 class | 1 each | DG2788A SOT-23-8 (HUB); op-amp not specified | Class named | SHELL2 §3.2, §3.3, §10.1; HUB §8.1 |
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
| TIA feedback, InGaAs photodiode | 22.1 kΩ in both parts lists; SHELL2 §3.3 writes 22 kΩ | Given | SHELL2 §3.3, §10.1; HUB §6.3 |
| Both feedback resistors | 0.1 %, ≤25 ppm/°C, 0402; 2 per board | Given | SHELL2 §10.1; HUB §8.1 |
| TIA feedback capacitor and timing | Cf ≈ 10 pF, τ ≈ 470 ns, ≤20 µs per sample, 8 averages, 100 ms dose tick | Given | HUB §6.5 |
| I2C pull-ups | one 4.7 kΩ pair per segment (18 segments, 36 resistors) | Given | SHELL2 §3.4 |
| I2C pull-ups per PCA9548A downstream channel | not specified | OPEN (`OI-HUB-C04`) | SHELL2 §3.4 |
| `SEAT#` to `PGND`, on the module and not on the controller | 1 kΩ | Given | SHELL2 §5.1.3(a) |
| `SEAT#` pull-ups on the controller | 8 pieces. Bound only: `R_pu > R_seat × (VCC_3V3 / V_IL,max − 1)`, worst case, `R_seat` = 1 kΩ | Bound DECIDED, value OPEN (`OI-SHELL2-15`) | SHELL2 §3.2, §6.2 (`REQ-SKT-03`) |
| Seat-gate RC filter + bypass diode | 1 set, values not specified | OPEN (`OI-SHELL2-15`) | SHELL2 §3.2 |
| Pull-downs on `SAFE_EN[n]` and `PBM_CRANIAL_PERMIT` at every receiver | required, value not specified | OPEN value | SHELL2 §6 (HUB-REQ-C06 (c)) |
| Bulk decoupling, ceramic + polymer | sized for edges only; value and count not specified | OPEN | SHELL2 §3.2, §9.2 |

Not fitted: UID EEPROM and `ZONE_ID` (SHELL2 §5.1.4).

## 2. Circuit blocks and nets

- **Five networks.** N1 power, N2 control, N3 local sense, N4 electrode, N5 safety enable. N3 never leaves a cluster (SHELL2 §3, §5.2).
- **Control tree.** Hub i.MX RT1062 LPI2C1–4 → one PCA9548A-class 8-channel switch per bus (32 segments: 18 used, 14 spare) → one controller per segment → controller PCA9548A → up to 8 sockets. 400 kHz, 400 pF ceiling. Dynamic addresses derived from the UID (D-7). Addressed-read and broadcast-write modes (SHELL2 §3.4). The hub processor has since changed (§7).
- **Photodiode chain.** PD1 and PD2 of up to 8 sockets → 16:1 current mux → one shared TIA, gain set per sample, no hub GPIO. SHELL2 §3.3 calls it a register write over I2C; SHELL2 §7.2 and HUB §6.1 call it a cluster-MCU GPIO. **[INFERENCE]** Compatible: the hub writes a register and the MCU drives the pin (SHELL2 §3.2, §3.3). Photocurrent 14–72 µA (SHELL2 §2.2).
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
| 11 | `SAFE_EN[n]`, active-high | not specified | Driven by the hub, not the safety MCU (K-02). SHELL2 §7.1a speaks of dropping it, leaving 11 pins; not taken (K-03) |
| 12 | `SHLD` | drain / guard reference | not specified |

**`PBM_CRANIAL_PERMIT` is absent from this table, and the board cannot work without it (K-01).**

N3 is absent from the tail, and the N4 lanes are a separate shared bundle (SHELL2 §5.2). Hub side: 18 × 12 = 216 conductors; 20 positions provisioned = 240 (SHELL2 §5.3).

## 4. Cluster table

**Status: PROVISIONAL.** The lattice waits on `REG-1` and `ACT-1` (MAP `_note`), and 18 is the minimum only for this 80-socket lattice (SHELL2 §3.1).

**Where membership comes from.** Neither HUB §4 nor SHELL2 §3.1 lists socket IDs, and MAP holds no cluster field. HUB `OI-HUB-C13` records that no machine-readable partition exists. The table was parsed from the SVG labels, and two separate scripts gave the same result: 80 sockets, each in exactly one cluster, sizes 3 to 6.

**Columns.** Bold = the cluster's centre socket. Position, centroid and "to PAN" are **[INFERENCE]**. Centroids use MAP's interim-ellipsoid millimetres (+x forward, +y right, +z down) and are **not for layout**: neighbouring sockets come out 19 to 58 mm apart there, against a 40 mm module. "To PAN" is a flat-lattice straight line from the middle of the cluster's rearmost row to the rearmost lattice row. It is a rough lower estimate, because the PAN position has no coordinates.

| Cluster | Sockets | Size | Position | Centroid x, y, z (mm) | To PAN (mm) | Mirror |
|---|---|---|---|---|---|---|
| C1 | 1, **2**, 3, 6, 7 | 5 | Front midline | 113, 0, −32 | ~346 | self |
| C2 | 4, 5, 10, **11**, 18, 19 | 6 | Front left | 93, −58, −49 | ~290 | C4 |
| C3 | 12, **13**, 14, 20, 21 | 5 | Upper front midline | 77, 0, −95 | ~277 | self |
| C4 | 8, 9, **15**, 16, 22, 23 | 6 | Front right | 92, 58, −48 | ~290 | C2 |
| C5 | 17, 25, **26**, 34 | 4 | Left side, forward | 44, −101, −54 | ~251 | C7 |
| C6 | 28, **29**, 30, 37, 38 | 5 | Crown front midline | 27, 0, −134 | ~208 | self |
| C7 | 24, **32**, 33, 41 | 4 | Right side, forward | 39, 91, −49 | ~251 | C5 |
| C8 | 27, **35**, 36, 44 | 4 | Upper left | 7, −68, −107 | ~191 | C9 |
| C9 | 31, 39, **40**, 48 | 4 | Upper right | 7, 68, −107 | ~191 | C8 |
| C10 | 42, **43**, 51 | 3 | Left side, aft | −38, −92, −51 | ~197 | C12 |
| C11 | 45, **46**, 47, 54, 55 | 5 | Crown rear midline | −40, 0, −133 | ~139 | self |
| C12 | **49**, 50, 58 | 3 | Right side, aft | −37, 92, −51 | ~197 | C10 |
| C13 | **52**, 53, 59, 60 | 4 | Rear left | −74, −68, −71 | ~137 | C14 |
| C14 | 56, **57**, 64, 65 | 4 | Rear right | −71, 66, −70 | ~137 | C13 |
| C15 | 61, **62**, 63, 68, 69 | 5 | Upper rear midline | −96, 0, −92 | ~69 | self |
| C16 | 66, 67, **72**, 73, 77 | 5 | Occiput left | −118, −39, −21 | ~68 | C18 |
| C17 | **74**, 78, 79 | 3 | Occiput midline | −131, 0, −31 | ~0 | self |
| C18 | 70, 71, 75, **76**, 80 | 5 | Occiput right | −117, 38, −21 | ~68 | C16 |

- No socket is split between clusters. Sockets 73 → C16, 75 → C18, 27 → C8 and 31 → C9 were reassigned by principal direction, 2026-08-04 (HEXTILE §8.2.1).
- One universal board, capacity 8, serves every size (HUB §4.4). **[INFERENCE]** With at most 6 tiles, every board has at least two unused positions, whose `SEAT#` inputs are tied asserted (SHELL2 §6.1).

## 5. Board construction

### 5.1 Controller board

| Item | Value | Status | Citation |
|---|---|---|---|
| Type | 4-layer rigid-flex | DECIDED (PCB-1, 2026-09-21) | SHELL2 §3.2 |
| Rigid thickness | 0.80 mm ±0.08. 0.60 mm needs a fab DFM review first | DECIDED | SHELL2 §3.2 |
| Position | Cluster's PAN-facing edge, on the cluster's own mirror axis, inside the cluster footprint | DECIDED (BOARD-1, 2026-09-21); conflicts with K-05 | SHELL2 §3.2 |
| Clash | Board and clamp bosses compete for the same inter-tile gap, worst on midline clusters | OPEN (`MECH-2`) | SHELL2 §3.2, §6.2 |
| Mounting | Laminated into the inner bowl, never moves; components on the gap-facing side | Stated | SHELL2 §3.2, §4.1, §8.1 |
| Clamp plate | Pockets over the board's components; carries no conductors | Stated (`PLATE-1`) | SHELL2 §3.2, §8.1 |
| Outline, copper weight, laminate, stackup, component height, trace widths, stiffeners | not specified | OPEN | n/a |

### 5.2 Tails and laminated wiring

| Item | Value | Citation |
|---|---|---|
| Scalp-facing side of L1 | Sockets; N4 electrode lanes under a DRL-driven guard plane | SHELL2 §4.1 |
| Laminate core | N1 broadside pairs, N2, N5 | SHELL2 §4.1 |
| Gap-facing side | Controller components, clamp plates | SHELL2 §4.1 |
| N1 to N4 separation | L1 wall only, ~2–3 mm | SHELL2 §4.1 |
| Tail routing | All 18 converge on the PAN at the occiput centreline; formed once, never handled again | SHELL2 §4.2 |
| PAN contents | Inner-bowl end of the cluster bus, ADS1299 bank, tES driver interface, power feed point | SHELL2 §4.2 |
| Static bend | ≥12.5 mm at every formed bend, enforced by the L1 geometry (`REQ-BR2-01`, `-04`) | SHELL2 §8.3 |
| Bend keep-out | None within 5 mm of a rigid-flex transition, stiffener edge, boss or carrier edge; none under a clamp plate or socket (`REQ-BR2-03`, `-05`) | SHELL2 §8.3 |
| Dynamic flex | None in the module interconnect | SHELL2 §8.2 |
| Parting plane | One posterior blind-mate boss, no second aperture; residual slot ≤ λ/20 at 6 GHz ≈ 2.5 mm | SHELL2 §4.3 |
| Boss contact groups | {N1}, {N2/N5}, {N4 after the ADC}, {fluxgate/coil}; independent returns starred at the hub PCB; power and fluxgate/coil share no return | SHELL2 §4.3 |
| Number of separate flex circuits | not specified ("1 set" for 18 tails + PAN) | SHELL2 §10.1 |

### 5.3 Hub-side contract (HUB §7.4, SHELL2 §7.1)

| Item | Value |
|---|---|
| Tail connectors | 18 populated, 20 positions; 12 pins each; 216 pins, 240 if all populated |
| I2C | 4 × PCA9548A on LPI2C1–4, 18 of 32 segments used |
| Enables | One Class C broadcast from the safety MCU, plus 18 hub-commanded Class B gates |
| `SYNC` | One driver, broadcast, locked to the EEG sample frame |
| `ALERT#` | One input per cluster, or one aggregate with I2C interrogation (choice OPEN) |
| 24 V feed | Boost on the hub PCB (siting provisional), ~35 W, ~1.46 A; loop bandwidth ≫40 Hz (`HUB-REQ-C04`) |
| Connector part, pitch, mating type | not specified |

### 5.4 Power and heat

- Worst-case feed to one cluster is the whole vault budget, ~1.46 A, not 1/18 of it; ~0.73 A per `VLED+` tail conductor (SHELL2 §5.4).
- Per-tile power is unreconciled: ≤3 W sustained against 6.25 W average / 25.0 W instantaneous (SHELL2 §5.4, `OI-SHELL2-05`). That sets conductor size.
- Controller dissipation and 3.3 V current: not specified. Heat ownership is OPEN (SHELL2 §10.3, `OI-SHELL2-11`).

### 5.5 Assembly and test

- The inner bowl becomes an electro-mechanical assembly and needs a new supplier category (SHELL2 §10.2, `OI-SHELL2-04`).
- Each board needs firmware load, a functional test and traceability at board level (SHELL2 §10.2).
- Quantities per headset: 18 of each single-fit part, 36 × TMUX1308 class, 36 feedback resistors, ~400 small parts, 80 socket arrays (SHELL2 §10.1). The all-seated gate parts are not in that table (SHELL2 §6.2).
- Programming and test access (pads, fixture): not specified.

## 6. Safety and EMI

### 6.1 Enable chain (SHELL2 §6; HUB §7.2)

| Tier | Signal | Driven by | Acts on |
|---|---|---|---|
| Per socket | Module driver register over I2C | Software, Class B; not a safety layer | One tile |
| Per cluster | `SAFE_EN[n]`, active-high | Hub main processor, Class B (`HUB-REQ-C05`) | The cluster's 24 V switch |
| Whole lattice | `PBM_CRANIAL_EN#` (active-low) → inverting buffer on the hub PCB → `PBM_CRANIAL_PERMIT` (active-high) | Safety MCU, Class C (`HUB-REQ-C06`) | All 18 switches, in series with `SAFE_EN[n]` |
| Whole vault | `VAULT_FEED_EN`, fail-off, separate switch | Safety MCU, Class C (`HUB-REQ-C07`) | The 24 V feed at the hub |

### 6.2 What the board must do

| ID | Requirement | Status |
|---|---|---|
| `HUB-REQ-C06` (c), (d) | Pull-down at every `SAFE_EN[n]` and `PBM_CRANIAL_PERMIT` input; the switch conducts only when both are HIGH | DECIDED; schematic OPEN (`OI-HUB-C22`) |
| `REQ-SKT-02` | An open socket is never powered: the switch conducts only when every position reads seated, in hardware. The tES record/stim selector takes the same combined enable | DECIDED 2026-12-09 |
| `REQ-SKT-03` | 8 pull-ups to `VCC_3V3`, one 8-input NOR, one 3-input AND | Topology DECIDED, values OPEN |
| `REQ-SKT-04` | Filter on `ALL_SEATED`: a cut adds no delay (bypass diode); power returns only after a hold-off | DECIDED, hold-off time OPEN |
| `REQ-SKT-05` | Power-up self-test through 8 series diodes with a read-back before the filter; the hub withholds `SAFE_EN[n]` if it fails or is not reported | DECIDED, firmware not built |
| `HUB-REQ-C01` | Full photodiode scan inside one LED on-window (~2.56 ms against 3.75 ms) | Stated (HUB §6.5) |
| `HUB-REQ-C03` | Bus traffic only in ADS1299 inter-conversion gaps, 2 ms period | Stated (HUB §9.4) |

- **Fail-safe:** with either enable undriven there is no rail. One open socket darkens the whole cluster, by design (SHELL2 §6.1). `VCC_3V3` stays live on an open socket; whether that needs a control is left to Safety.
- **Timing:** watchdog cutoff <50 ms by rail cut (SHELL2 §6). Load-switch turn-off time and `SEAT#` stagger: not specified.
- **Not caught by the self-test:** one input stuck at "seated", and an open pull-up on an empty socket (SHELL2 §6.2; RISK4 RISK-SHELL-05).
- **[INFERENCE]** An unused input tied hard to ground would load the shared self-test output through its diode. The source says only "tied asserted".

### 6.3 EMI and EEG rules

| ID | Rule | Citation |
|---|---|---|
| `REQ-EMI-01` | Electrode analog muxed at the cluster, digitized at the PAN; N3 never leaves its board. Board ≤50 mm from its furthest socket (`SH2-DRC-03`) | SHELL2 §9.1, §11 |
| `REQ-EMI-02` | Continuous DRL-driven guard plane over N4 | §9.1 |
| `REQ-EMI-03` | Bus traffic and pulse edges locked to the EEG/fluxgate frame, none inside an acquisition aperture | §9.5 |
| `REQ-EMI-04` | No spread-spectrum or dithered PWM on LED drivers | §9.5 |
| `REQ-EMI-05` | Predicted self-field subtraction, driven by measured dose telemetry | §9.5 |
| `REQ-EMI-06` | Every `VLED+`/`PGND` pair broadside, full overlap, dielectric ≤0.2 mm, loop ≤25 mm² per cluster feed | §9.3 |
| `REQ-EMI-07` | LED return only in its paired `PGND`; never a plane or chassis | §9.3 |
| `REQ-EMI-08` | No LED or tES return through shell, shield, mu-metal or any DRL-driven structure | §9.4 |
| `REQ-EMI-09` | Power is a tree from the PAN, never a closed ring | §9.4 |
| `REQ-EMI-10` | No conductive addition to L1 (guard pours, ferrites, shield cans) without fluxgate re-qualification | §9.5 |
| `REQ-EMI-11` | Recalibrate cancellation whenever the module map changes | §9.5 |

- The retired ≥15 mm PBM-to-EEG spacing is not achievable and is not claimed. The <5 µVpp EEG artifact limit stays (SHELL2 §9.1; `SH2-DRC-16`).
- The 40 Hz burst cannot be filtered on the board: it needs 15.6 mF per tile. The ≈20 kHz carrier needs ~62 µF, edges 100 nF + 10 µF (SHELL2 §9.2).
- Electrode mux: leakage <1 nA, CMRR within the ADS1299 spec (`SH2-DRC-27`).

## 7. Contradictions

Nothing here is resolved by these notes. "Current" is the later or explicitly superseding source.

### 7.1 Block or reshape the design

| # | Contradiction | Sources |
|---|---|---|
| K-01 | **`PBM_CRANIAL_PERMIT` has no tail conductor.** HUB sends it to all 18 boards "over the cluster tails" and the board ANDs it with `SAFE_EN[n]`, but the 12-pin table omits it. No open item was found that says so. **[INFERENCE]** If both nets run in the tail, it needs 13 conductors or a reassigned pin | HUB §7.2.5(a), §11 `OI-HUB-C22`; SHELL2 §3.2, §6.2 against SHELL2 §5.2 |
| K-02 | **Who drives `SAFE_EN[n]`.** Tail pin 11 says "Direct from the Safety MCU"; current ruling is the hub main processor | SHELL2 §5.2, §7.3 row 4 against HUB §7.2.2 `HUB-REQ-C05`, SHELL2 §6, §7.1 |
| K-03 | **12 or 11 conductors.** §7.1a calls `SAFE_EN[n]` a broadcast, while §7.1 keeps 18 separate gates. **[INFERENCE]** The net that became a broadcast is the permit, so the 11-pin case looks unsound. The decision is assigned to `OI-HEXTILE-14`, which closed without taking it; HUB sends it to an unnamed successor | SHELL2 §7.1a, §7.1; HEXTILE §11 (`OI-HEXTILE-14` row); HUB Rev 5 preamble note |
| K-04 | **Loop limit against tail length [INFERENCE].** 25 mm² was checked over a 200 mm feed at 0.1 mm dielectric (~20 mm²). The permitted 0.2 mm gives 40 mm² at 200 mm. At 0.1 mm the limit is reached at 250 mm, and C1 to C5 and C7 are at or beyond that on the rough lengths in §4. C1 would need ~0.07 mm | SHELL2 §9.3 against §4 here |
| K-05 | **Board at the edge against the 50 mm analog run [INFERENCE].** With the board on its rearmost socket row, the furthest socket centre is 53 mm away in C1, C3, C6, C11, C15 and 69–72 mm in C2, C4, C5, C7, C8, C9, C16, C18 (flat 40 mm lattice). Only C10, C12, C13, C14, C17 pass. A free position gives ≤41 mm everywhere. "Rearward" is a rough stand-in for "PAN-facing" on side clusters; confirm in CAD | SHELL2 §3.2 BOARD-1 against `SH2-DRC-03` |
| K-06 | **Three `VLED+` contacts miss their own rule [INFERENCE].** The rule is ≥2× derating with one contact lost, and the bench limit is ≤0.5 A. 1.04 A over two contacts is 0.52 A, or 1.92× at a 1.0 A rating. Passes only if the chosen contact is rated ≥1.04 A | SHELL2 §5.1.5, `SH2-DRC-10a` |

### 7.2 Resolved elsewhere, stale text remains

| # | Contradiction | Sources |
|---|---|---|
| K-07 | Front end on the tile or on the controller. HUB §7.5 and §11 still say open, and HUB's §8 VOID banner assumes the tile. Current: the controller, principal direction 2026-08-11 | HUB §7.5.0, §8 against SHELL2 §3.3a, HEXTILE D-4 |
| K-08 | Board position: HUB says the cluster centroid. Current: PAN-facing edge | HUB §4.4 against SHELL2 §3.2 |
| K-09 | `SAFE_EN[n]` polarity shown as unresolved in the hub contract row. Current: resolved 2026-09-25, active-high | SHELL2 §7.1 against §6 |
| K-10 | Contact count of 18, 14–15 or 19 in places. Current: 20 | HUB §7.5.2, SHELL2 §5.1.4 heading against §5.1.4 table |
| K-11 | Bus shape: HUB §5 describes one multi-drop differential bus; current is 4 buses with 32 segments. The rewrite is `OI-HUB-C15` | HUB §3.1, §5 against HUB §7.4, SHELL2 §3.4 |
| K-12 | LED drive and PWM on the controller. SHELL2 calls this false: every tile has its own driver | HUB §3.1, §3.2 against SHELL2 §3.2a |
| K-13 | Processor named i.MX RT1062 in both. Current: STM32N657 since 2026-12-22, so "LPI2C1–4" needs a new mapping | SHELL2 §3.4, HUB §7.2.2 against CLAUDE §4.1 |

### 7.3 Still unresolved, smaller

| # | Contradiction | Sources |
|---|---|---|
| K-14 | Differential link ends at the PAN, but the hub switches sit on the hub PCB and the tail carries single-ended `SDA`/`SCL` | SHELL2 §4.2, §5.2, §10.1 |
| K-15 | Electrode lanes in the tail (HUB) or in a separate bundle (SHELL2) | HUB §7.4, §8.5 against SHELL2 §5.2 |
| K-16 | Contact plating ≥0.5 µm in the checklist, ≥0.8 µm in the spec | SHELL2 `SH2-DRC-09` against §10.2 |
| K-17 | Contact cycles ≥1,000 in the checklist, ≥500 in the spec | SHELL2 `SH2-DRC-08` against §10.2 |
| K-18 | `REQ-EMI-05` is cited for boss segregation but defined as self-field subtraction | SHELL2 §4.3, `SH2-DRC-20` against §9.5 |
| K-19 | A guard plane is required on L1, yet guard pours need fluxgate re-qualification. **[INFERENCE]** The copper of 18 boards raises the same question | SHELL2 §9.1 `REQ-EMI-02` against §9.5 `REQ-EMI-10` |
| K-20 | Field-repairable by swapping a board, yet the board is laminated in and never moves. No removal method is given | SHELL2 §8.4, §10.2 against §3.2, §8.1 |
| K-21 | NTC and photodiode faults are said to reach the safety MCU without a bus, but those signals end on the controller | SHELL2 §6 against §3.2, §7.2 |
| K-22 | "~6 tiles" is used to cap the cluster feed; HEXTILE says it is an operating point, not a rule. **[INFERENCE]** Six tiles at full dual-channel drive (~150 W) is ~6.25 A, so 1.46 A relies on the unbuilt governor (`OI-HEXTILE-09`) and the feed's hard cap | SHELL2 §5.4 against HEXTILE §9.2 |
| K-23 | HUB's parting-plane check passes at ≤120 conductors; the design has 216 | HUB `HUB-DRC-C13` against §8.5 |

## 8. Open items

| Item | Status | Decided so far | Still open | Blocks here |
|---|---|---|---|---|
| `OI-SHELL2-02` | OPEN, time-boxed | Four boss groups, separate returns, 20 tail groups | Contact layout; whether {N2/N5} becomes a trunk. Its row still says it waits on `OI-HUB-C07`, which closed 2026-08-16. Owner EE + ME | Boss tooling (`MECH-1`), L1 laminate |
| `OI-SHELL2-03` | PARTLY CLOSED | 20 contacts, 3 + 3 power (2026-08-11, 2026-09-23) | Whether 36.0–60.0 N per 6-tile plate is achievable one-handed at Parkinson's H&Y II–III; the 0.3–0.5 N per contact is an assumption. Owner ME + HFE + EE | Clamp design; the count is permanent after socket tooling |
| `OI-SHELL2-04` | OPEN | Scope widened to MCU load, test and traceability | A supplier category for rigid-flex laminated in a molded carrier. Owner Procurement + Quality | L1 sourcing |
| `OI-SHELL2-05` | OPEN | Nothing | BOM confirmation; ≤3 W against 6.25 W per tile. Contact 20, the two-input electrode mux and the seat-gate parts are not in the BOM. Owner EE Lead | Conductor sizing, BOM |
| `OI-SHELL2-11` | OPEN | Nothing | A dissipation figure per board and a thermal case with the source on the gap side. The gap is stagnant with the fan off. Tracked as RISK-SHELL-02, HIGH. Owner Thermal + EE | No power limit to design to |
| `OI-SHELL2-12` | OPEN | Nothing | Usable contact deflection, measured on a curved pair. Owner ME/EE | Spring-pin choice and the three pin heights (`OI-HEXTILE-28`) |
| `OI-SHELL2-15` | NARROWED 2026-12-09, open | Gate circuit, filter, self-test, blanking plug (§6.2) | Pull-up value and parts; hold-off time; fit on the board; two MCU pins that no document budgets; firmware; plug spec. Owner EE + ME + FW | **The controller schematic** |
| `RISK-SHELL-03` | OPEN, HIGH (was CRITICAL); target MEDIUM | Polarity resolved 2026-09-25: both nets active-high at the board, read-back and an independent feed cut | Schematics (`OI-HUB-C22`), firmware (`OI-HUB-C23`), bench fault injection | Sign-off of the enable circuit |
| `SH2-DRC-05a` | OPEN, not reviewed | Two staggered rows; span ≤20 mm; ±0.4 mm lateral tolerance across a cluster; power pairs contiguous at one end, `SEAT#` at the other, sense nets mid-array; pin heights by mating group | Row split (10 + 10 has a 180° mis-key problem; **[INFERENCE]** an 11-pad row uses the full 20 mm before pad width); position of the 20th pad; pin heights wait on `OI-SHELL2-12`. Owner ME/EE | Socket footprint and tooling |

Citations: SHELL2 §12 and §11, §5.1.4 to §5.1.6; RISK4 §2 and its register; HUB §11.

**Other open items that bind these boards:** `OI-SHELL2-06` (bus time budget), `-07` (fluxgate self-field budget), `-08` (cluster repair), `-10` (ADS1299 siting confirmation), `-13` (one `SEAT#` cannot see tilt), `-14` (arc-shaped spring-pin supply); `OI-HUB-C02` (photodiode mux), `-C03` (final MCU choice), `-C04` (pull-ups), `-C05` (PWM phase sync), `-C11` (3.3 V budget), `-C12` (bus EMI), `-C13` (cluster data source), `-C15` (bus rewrite), `-C22` (enable schematics).

## 9. Missing information

**Needed before a schematic**

- Tail route for `PBM_CRANIAL_PERMIT` (K-01) and the final conductor count (K-03).
- Pull-up, pull-down, hold-off, test-drive and decoupling values; NTC mux, electrode mux, load switch, logic gate and diode parts.
- Cluster-MCU pin map and pin budget; whether 32 pins are enough.
- The controller's own I2C address, and how its programming port is reached.
- Load-switch turn-off time, inrush and current limit.
- 3.3 V current per board and the tail's logic currents.
- Where `PGND`, `DGND` and `AGND` join. `SEAT#` returns to `PGND`, but its gate runs from the 3.3 V logic rail.
- How the electrode mux connects to the shared N4 bundle: no connector or lane count per board is given.

**Needed before a layout**

- Outline, component-height limit, clamp-pocket depth, and a board position that meets K-05.
- Stackup, copper weight, laminate, trace widths for ~0.73 A, creepage and coating.
- Tail width, thickness, length per cluster, conductor pitch, stiffeners, strain relief and connector part.
- PAN coordinates and shell CAD. MAP's millimetres are not usable for layout.
- Socket footprint: row split, 20th pad, pin heights, spring direction.
- Lamination temperature, pressure and adhesive, and whether populated boards must survive it.
- Dissipation limit per board; fluxgate self-field and L1 conductive-mass budgets.

## 10. Coverage and checks

- SHELL2 §3 to §12 were read, in parts. HUB §4, §7.4 and §8.1 were read in full, other HUB sections only where cited. HEXTILE and RISK4 were read only at the cited places.
- "Not specified" means absent from those readings, backed by searches of SHELL2 for the construction terms. It is not a search of every document in the repository.
- Re-checked against the source during merging: §3 pinouts, the enable chain, K-01 to K-04, K-06, and the cluster table. The K-05 distances were computed twice.
- No cost was read or recorded.
