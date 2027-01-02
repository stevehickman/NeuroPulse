# C: Cluster controllers, tails and shell wiring (review notes)

**Read at commit:** `b24d0dc0c`.

**Status:** complete. All nine headings are filled; what the sources do not give is under heading 9.

**Scope:** the 18 cluster-controller boards, their 12-pin tails, and the wiring laminated into the inner bowl (L1). Read-only extraction. It decides nothing.

**Superseded 2026-12-26 (the principal, `OI-HUB-C25`): a 13th tail conductor carries `PBM_CRANIAL_PERMIT`, so the tail is 13 pins, 234 at the hub and 260 at 20 positions; the 12 → 11 reduction is closed, not taken. Every 12-pin, 216 and 240 figure in these notes predates that.**

**Sources and short names**

- **SHELL2** = NP-DRV-SHELL-002 Rev 13 (2026-12-09), `docs/np_drv_shell_002.md`. DRAFT, not a tooling baseline. Its lattice is PROVISIONAL pending `REG-1` / `ACT-1`.
- **HUB** = NP-HW-HUB-001, `docs/np_hw_hub_001.md`. §7.4 and §8.1 were read whole; §3.1, §4.1, §7.2, §7.3, §7.5, §8.3, §11 and the revision banners were read only where cited.
- **HEXTILE** = NP-HW-HEXTILE-001, `docs/np_hw_hextile_001.md`, read only where cited.
- **CLMAP** = `docs/diagrams/np_hextile_cluster_map.svg`, the cluster drawing SHELL2 §3.1 cites.
- **MAP** = `hardware/np_socket_map_v1.json`.
- **PEND** / **DONE** = `docs/status/pending-decisions.md` / `docs/status/completed-decisions.md`.
- **CLAUDE** = `CLAUDE.md`.
- "DONE line 391", "D391" and "P1119" are line numbers in the two logs at that commit.

**Marks:** DECIDED, PROVISIONAL and OPEN are the source's status. **[INFERENCE]** marks my reading. "Not specified" means these sources give no value. Costs are left out on purpose. Every shielding dB figure is a design target, not a measurement (CLAUDE §4.3).

## 1. Controller parts

| Function | Part | Qty per controller | Package | Status | Citation |
|---|---|---|---|---|---|
| Cluster MCU: I2C slave to hub, I2C master to local switch, 12-bit ADC, timers | STM32G071 | 1 | UFQFPN32 | DECIDED 2026-08-11 | SHELL2 §3.2 |
| Socket spring contacts, three free heights for mating order | not named | up to 8 × 20 | 2.00 mm pitch, two staggered rows (`REQ-SKT-01`) | Count decided; height gaps OPEN (`OI-SHELL2-12`, `OI-HEXTILE-28`) | SHELL2 §3.2, §5.1.4 |
| I2C segment switch, 8 channels | PCA9548A | 1 | TSSOP-24 | Named | SHELL2 §3.2, §3.4, §10.1 |
| Photodiode current mux, 16:1 | 2 × TMUX1308 class | 1 set | not specified | Class named | SHELL2 §3.2 |
| Shared switched-gain transimpedance amplifier | Vishay DG2788A switch + zero-drift op-amp, MCP6V51 / OPA378 class | 1 | DG2788A: SOT-23-8 as printed; op-amp not specified | Switch named, op-amp class only | SHELL2 §3.2, §3.3, §10.1; HUB §8.1 |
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
| TIA feedback, InGaAs photodiode | 22 kΩ in §3.3; 22.1 kΩ, 0.1 %, ≤25 ppm/°C, 0402 on the parts lists (see 7.18) | Given | SHELL2 §3.3, §10.1; HUB §8.1 |
| I2C pull-ups | one 4.7 kΩ pair per segment (18 segments, 36 resistors) | Given | SHELL2 §3.4 |
| I2C pull-ups per PCA9548A downstream channel | not specified | OPEN (`OI-HUB-C04`) | SHELL2 §3.4 |
| `SEAT#` to `PGND`, on the module and not on the controller | 1 kΩ | Given | SHELL2 §5.1.3(a) |
| `SEAT#` pull-ups on the controller | 8 pieces, value not specified | OPEN (`OI-SHELL2-15`) | SHELL2 §3.2, §6.2 |
| Seat-gate RC filter + bypass diode | 1 set, values not specified | OPEN (`OI-SHELL2-15`) | SHELL2 §3.2 |
| Pull-downs on `SAFE_EN[n]` and `PBM_CRANIAL_PERMIT` at every receiver | required, value not specified | OPEN value | SHELL2 §6 (HUB-REQ-C06 (c)) |
| Bulk decoupling, ceramic + polymer | sized for edges only; value and count not specified | OPEN | SHELL2 §3.2, §9.2 |

Not fitted: UID EEPROM and `ZONE_ID` (SHELL2 §5.1.4).

### 1.2 Parts the socket requirements add to the controller board

Every row: `REQ-SKT-03` to `REQ-SKT-05`, SHELL2 §6.2. Topology DECIDED 2026-12-09; values, part choices and placement OPEN (`OI-SHELL2-15`).

| Function | Quantity per board | Part | Status |
|---|---|---|---|
| `SEAT#` pull-up | 8 | Value not specified. Lower bound `R_pu > R_seat × (VCC_3V3/V_IL,max − 1)` | OPEN |
| Self-test diode, one per seat line | 8 | Not specified | OPEN |
| All-seated gate | 1 | 74HC4078-class 8-input NOR | PROVISIONAL (class named, no part) |
| Load-switch permit gate | 1 | 3-input AND, part not specified | PROVISIONAL |
| Hold-off RC and bypass diode | 1 set | Not specified. The chosen hold-off needs a row in `unjustified-choices.md` unless derived | OPEN |
| MCU pins for the self-test | 2 | Pin budget "budgeted nowhere" | OPEN |

This board already competes with the clamp boss for the PAN-facing gap (`OI-SHELL2-05`, as cited in SHELL2 §6.2).

### 1.3 Parts list as priced (SHELL2 §10.1), costs left out

SHELL2 §10.1 calls these architecture-level estimates that need EE Lead confirmation (`OI-SHELL2-05`). Its controller lines repeat HUB §8.1 × 18.

| Line | Per board | Per headset | Package or note |
|---|---|---|---|
| STM32G071 cluster MCU | 1 | 18 | UFQFPN32 |
| PCA9548A I2C mux | 1 | 18 | TSSOP-24 |
| TMUX1308-class 8:1 mux, two making one 16:1 photodiode mux | 2 | 36 | Package not specified |
| 8:1 NTC mux | 1 | 18 | Part not named |
| Zero-drift op-amp, MCP6V51 / OPA378 class | 1 | 18 | Package not specified |
| DG2788A gain switch | 1 | 18 | Package not given in this table; HUB §8.1 prints SOT-23-8 |
| Rf 47 kΩ and 22.1 kΩ, 0.1 %, ≤25 ppm/°C | 2 | 36 | 0402 (HUB §8.1) |
| Pull-ups, address straps, decoupling, ESD | about 22 **[INFERENCE: 400/18]** | about 400 | Values not specified. ESD parts are listed nowhere else |
| Cluster PCB, small 4-layer with rigid-flex tail | 1 | 18 | See §5 |
| Low-leakage electrode mux | 1 | 18 | Part not named |
| High-side load switch, 24 V rated | 1 | 18 | Part not named |
| Socket spring-contact array | one per socket | 80 | Priced at 19 contacts; 20 since P-6, "not re-priced here" |
| Cluster tail flex + PAN | n/a | 1 set | Laminated into L1, 18 tails |
| Blind-mate boss contact set | n/a | 1 | 20 tail groups, segregated returns |
| Hub side: 4 × PCA9548A + PCA9615 pair | n/a | 1 set | "D-7 tree + differential link" |

Not on either parts list: the 8-input NOR, the 3-input AND, the self-test diodes, the hold-off RC and its diode, all added by `REQ-SKT-03` to `-05`. **[INFERENCE from comparing SHELL2 §6.2 with §10.1]**

## 2. Circuit blocks and nets

- **Five networks.** N1 power, N2 control, N3 local sense, N4 electrode, N5 safety enable. N3 never leaves a cluster (SHELL2 §3, §5.2).
- **Control tree.** Hub i.MX RT1062 LPI2C1–4 → one PCA9548A-class 8-channel switch per bus (32 segments: 18 used, 14 spare) → one controller per segment → controller PCA9548A → up to 8 sockets. 400 kHz, 400 pF ceiling. Dynamic addresses derived from the UID (D-7). Addressed-read and broadcast-write modes (SHELL2 §3.4). The hub processor has since changed (§7).
- **Photodiode chain.** PD1 and PD2 of up to 8 sockets → 16:1 current mux → one shared TIA, gain set per sample by register write over I2C, no hub GPIO (SHELL2 §3.2, §3.3). Photocurrent 14–72 µA (SHELL2 §2.2).
- **NTC chain.** 8:1 mux → cluster MCU ADC (SHELL2 §3.2).
- **Electrode chain.** Two inputs per socket, `ELEC` and `ELEC_REC`, into the low-leakage mux; output on N4 to the PAN (SHELL2 §3.2, §3.5).
- **Load switch.** The 24 V high-side switch conducts only on `SAFE_EN[n]` AND `PBM_CRANIAL_PERMIT` AND filtered `ALL_SEATED` (SHELL2 §3.2, §6.1).
- **All-seated gate.** Each of eight `SEAT#` inputs is pulled up to `VCC_3V3`, so an open socket reads high; one 8-input NOR forms `ALL_SEATED`. No software in the path. Unpopulated positions are tied asserted on the board, never floating (SHELL2 §6.1, §6.2).
- **Self-test.** 8 series diodes, plus a test output and a read-back on two cluster MCU pins (SHELL2 §3.2, `REQ-SKT-05`).

### 2.1 Further net and supply facts

- **24 V source.** A regulated boost on the hub PCB, 15–20 V in, about 35 W, about 1.46 A. PROVISIONAL, `OI-HUB-C19` (SHELL2 §5.4). `HUB-REQ-C04` asks for loop bandwidth far above 40 Hz (SHELL2 §5.4). Driving the whole vault at once is not permitted; the governor is `OI-HEXTILE-09` (SHELL2 §5.4).
- **Naming.** Active-low nets end in `#`; `SAFE_EN[n]` is active-high; firmware constants use the suffix `_ACTIVE_LOW` (SHELL2 §5.1.7, `OI-CONV-01`).
- **I2C loading.** Two pull-ups on each of 18 upstream segments, 36 in all; bus limit 400 pF; about 10–19 modules per segment at 400 kHz (HEXTILE §8.2). Tile addresses are assigned from the tile's UID, not strapped (HEXTILE §10, D-7).
- **Load switches.** One high-side switch per cluster, 18 in all (HEXTILE §10, D-8). Part not specified.
- **Per-socket self-test readings** are deferred (SHELL2 §6.2).
- **Seat debounce** must be met in hardware, on the gate's input (`OI-HEXTILE-08`; SHELL2 §6.1).

## 3. Pinouts

### 3.1 Socket contacts, 20 (SHELL2 §5.1.4)

Row numbers here are SHELL2's list order. HEXTILE's pin numbers differ. SHELL2 row → HEXTILE pin: `ALERT#` 8 → 12, `ELEC` 13 → 17, `ELEC_SHLD` 14 → 18, `SEAT#` 15 → 19, `ELEC_REC` 16 → 20 (corrected 2026-12-26, check.md #10).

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
| 11 | `SAFE_EN[n]`, active-high. Table text: "Direct from the Safety MCU"; HUB-REQ-C05 says the hub drives it (see 7.2) | not specified | not specified. Conditional: may drop, leaving 11 pins (§7.1a) |
| 12 | `SHLD` | drain / guard reference | not specified |
| 13 | `PBM_CRANIAL_PERMIT`, active-high. Added 2026-12-26 (`OI-HUB-C25`), after these notes were read | not specified | not specified |

N3 is absent from the tail, and the N4 lanes are a separate shared bundle (SHELL2 §5.2). **As read, `PBM_CRANIAL_PERMIT` was not on this list, and every cluster board needs it (see 7.3); conductor 13 now carries it.** Hub side: 18 × 13 = 234 conductors; 20 positions provisioned = 260 (SHELL2 §5.3; 216 and 240 as read).

### 3.3 PAN link, boss and hub side

- The PAN sits on L1 at the occiput centreline, co-sited with the blind-mate boss. It hosts the inner-bowl end of the cluster bus / differential link, the ADS1299 bank, the tES driver interface and the PDN feed point (SHELL2 §4.2). The tail's inner end is the cluster board; its outer end lands on the PAN (SHELL2 §4.2, §5.2).
- Boss contact groups, each with its own return: {N1 power}, {N2/N5 digital + safety}, {N4 post-ADC digital}, {fluxgate/coil harness}. Returns are star-joined at the Hub PCB; power and fluxgate/coil never share a return (SHELL2 §4.2, §4.3; REQ-EMI-05). Contact numbering, part and pin count: not specified (`OI-SHELL2-02`, OPEN).
- The boss carries 20 tail groups, not 16 (SHELL2 §12, `OI-SHELL2-02`).

Detail taken from SHELL2 §7–§8 and HUB:

- Cluster tail connectors on the hub side: 18 populated, spec 20 positions (option 1 of NP-HW-HEXTILE-001 §8.2.2, "recommended"). Superseded: 12 (16 positions) (SHELL2 §7.1).
- Pins per connector: 12 ("11 if §7.1a"); pinout "Fixed by §5.2" of SHELL2 (table 3.2 above). Total interface pins 216 (240 if all 20 populated). Superseded: 144 (192 at 16) (SHELL2 §7.1).
- Build baseline: "build against 20 positions and 12-conductor tails", held until OI-HEXTILE-14 moves it. The drop 12 -> 11 is NOT taken (SHELL2 §7.1a, §7.3 item 6).
- ZIF receptacles: 18 (20 provisioned), against 80 feared (SHELL2 §7.2). Part number, pitch, contact rating: not specified.
- One added conductor costs 18-20 hub pins (old figure 16) (SHELL2 §7.1, §7.3 row 2).
- ADS1299 bank interface to the hub: SPI (SHELL2 §7.1). Pin list, clock rate, chip selects: not specified.
- Safety lines crossing per this section: 1 broadcast Class C line plus `SAFE_EN[n]` as one of the 12 tail conductors (SHELL2 §7.1, §7.1a). Pin positions: not specified here.
- Blind-mate boss: described as the "parting-plane boss" (SHELL2 §7.3 row 3) and "blind-mate, translational" (SHELL2 §8.2). Pin count, part, current rating: not specified here.

Tail connectors on Hub PCB Rev C (HUB §7.4):
- 18 populated, 20 positions. The two spares absorb a REG-1 lattice re-cut.
- 12 pins each. "Pinout fixed by SHELL-002 §5.2." The pin-by-pin order is not given in HUB §7.4 or §8.1.
- 216 pins total, 240 if all 20 are fitted. For comparison: 100 on the retired 5-slot design, about 880 for a star.
- The 12 -> 11 reduction is "now unblocked but NOT taken".
- One extra conductor costs 18-20 hub pins; two extra tail positions cost 24 pins once.
- Connector part, pitch, mating height, current rating and per-pin current: not specified.
- Blind-mate boss: pin count, part and pin allocation not specified. Current through it about 1.46 A at 24 V, total.

Safety lines:

| Net | Source | Sink | Polarity / default | Class | Citation |
|---|---|---|---|---|---|
| `PBM_CRANIAL_EN#` | safety MCU, open-drain | inverting buffer on hub PCB | active-low, pulled up; pull-up from the same rail as the buffer; value not specified (OI-SWCI-27) | C | HUB §7.2.5 |
| `PBM_CRANIAL_PERMIT` | hub inverting buffer | all 18 cluster boards | active-high; pull-down at every receiver, value not specified | C path | HUB §7.2.5 |
| `SAFE_EN[n]` | hub main processor (HUB-REQ-C05); see 7.2 | cluster n load switch | active-high; pull-down at every receiver | B | HUB §7.2.2, §7.2.5; HUB §7.4 |
| `PBM_CRANIAL_PERMIT` read-back | hub buffer output | safety-MCU input | senses HIGH = permitted | C | HUB §7.2.6 |
| `VAULT_FEED_EN` | safety MCU, separate output | series switch on 24 V vault feed | active-high, pull-down at its switch | C | HUB §7.2.6 |
| `ALERT#` | cluster n | hub | active-low; wire-OR | not specified | HUB §7.4 |
| `SEAT#` | tile socket contact, HEXTILE pin 19, SHELL2 row 15 (corrected 2026-12-26, check.md #9) | cluster board | not a tail net | not specified | HUB revision banner, line 148 |

- Neither HUB §7.4 nor §8.1 names `PBM_CRANIAL_PERMIT`, `PBM_CRANIAL_EN#` or `VAULT_FEED_EN`.
- Voltage levels of the logic nets: not specified in HUB §7.4 or §8.1.

## 4. Cluster table

**The stated source has no assignment.** MAP (`hardware/np_socket_map_v1.json`) lists 80 sockets with `id, row, col, x, y, xMm, yMm, zMm` and carries no cluster field (MAP, all keys checked). The table below was read from CLMAP (`docs/diagrams/np_hextile_cluster_map.svg`, the diagram SHELL2 §3.1 cites) and joined to MAP by socket id.

`*` = centre socket (bold label in CLMAP). Left/right: lattice x < 0 has yMm < 0, which is left (+y is right, MAP `coordinateFrame`). Row 0 is the front, rows 10–11 the occiput (MAP xMm signs).

| Cluster | Sockets served | Socket ids | Rows | Position | Tail route | Tail length |
|---|---|---|---|---|---|---|
| C1 | 5 | 1, 2*, 3, 6, 7 | 0–1 | midline | not specified | not specified |
| C2 | 6 | 4, 5, 10, 11*, 18, 19 | 1–3 | left | not specified | not specified |
| C3 | 5 | 12, 13*, 14, 20, 21 | 2–3 | midline | not specified | not specified |
| C4 | 6 | 8, 9, 15*, 16, 22, 23 | 1–3 | right | not specified | not specified |
| C5 | 4 | 17, 25, 26*, 34 | 3–5 | left | not specified | not specified |
| C6 | 5 | 28, 29*, 30, 37, 38 | 4–5 | midline | not specified | not specified |
| C7 | 4 | 24, 32*, 33, 41 | 3–5 | right | not specified | not specified |
| C8 | 4 | 27, 35*, 36, 44 | 4–6 | left | not specified | not specified |
| C9 | 4 | 31, 39, 40*, 48 | 4–6 | right | not specified | not specified |
| C10 | 3 | 42, 43*, 51 | 6–7 | left | not specified | not specified |
| C11 | 5 | 45, 46*, 47, 54, 55 | 6–7 | midline | not specified | not specified |
| C12 | 3 | 49*, 50, 58 | 6–7 | right | not specified | not specified |
| C13 | 4 | 52*, 53, 59, 60 | 7–8 | left | not specified | not specified |
| C14 | 4 | 56, 57*, 64, 65 | 7–8 | right | not specified | not specified |
| C15 | 5 | 61, 62*, 63, 68, 69 | 8–9 | midline | not specified | not specified |
| C16 | 5 | 66, 67, 72*, 73, 77 | 9–11 | left | not specified | not specified |
| C17 | 3 | 74*, 78, 79 | 10–11 | midline | not specified | not specified |
| C18 | 5 | 70, 71, 75, 76*, 80 | 9–11 | right | not specified | not specified |
| **Total** | **80** | | | | | |

Citation for every row: sockets and centre from CLMAP; row and side from MAP; tail columns searched in SHELL2 §2–§9 and HUB §7.4, §8.1.

- Checks run on the table: 80 sockets, each once; sizes 3–6 as SHELL2 §3.1 states; mirror-symmetric by size; midline centres {2, 13, 29, 46, 62, 74} equal HEXTILE §8.2.1 step 1. The midline/lateral split does **not** match the text (§7 below).
- Four sockets were reassigned on 2026-08-04 so that no petal hangs off another: 73 to C16, 75 to C18, 27 to C8, 31 to C9 (HEXTILE §8.2.1).
- Partition rules: each cluster is a flower or partial flower (CLUSTER-1), the partition is mirror-symmetric (SYM-1), petals form one contiguous arc round the centre (CONTIG-1). 18 is the minimum under these rules (HEXTILE §8.2.1).
- Every controller has capacity for 8 sockets, so 2 to 5 positions per board are unused. Unused `SEAT#` positions are tied asserted, never left floating (SHELL2 §3.1, §6.1). [INFERENCE: the 2 to 5 is 8 minus the sizes above.]
- The only tail lengths in the sources: ≤300 mm for the 400 kHz digital link (SHELL2 §2.2), and a 200 mm example feed used in the loop-area arithmetic (SHELL2 §9.3). Neither is a length for a named cluster.
- Socket coordinates are PROVISIONAL: they come from an interim ellipsoid (semi-axes 133.5 / 114.5 / 157 mm) and are to be replaced from shell CAD before any physical claim, pending gates REG-1 and ACT-1 (MAP `_basis`, `_coordinateBasis`). Do not route tails from them as final. [INFERENCE: tail lengths can be estimated from them, but only as estimates.]

## 5. Board construction

### 5.1 Decided: PCB-1, BOARD-1, PLATE-1, CURV-1

| Item | Value | Status | Citation |
|---|---|---|---|
| Stack-up (PCB-1) | 4-layer rigid-flex | DECIDED 2026-09-21 | SHELL2 §3.2 |
| Thickness | 0.80 mm nominal ±0.08 mm (±10 %) | DECIDED 2026-09-21 | SHELL2 §3.2 |
| Thinner option | 0.60 mm, not selected; needs a fab DFM review first | Rejected unless reviewed | SHELL2 §3.2 |
| Carrier | Laminated into L1 and fixed | DECIDED (repair text conflicts, see 7.8) | SHELL2 §8.1 |
| Board position (BOARD-1) | At the cluster's PAN-facing edge, on the cluster's own mirror axis, inside the cluster footprint | DECIDED 2026-09-21 | SHELL2 §3.2, §4.1 |
| Clamp plate over the board (PLATE-1) | Plate pockets over the components; no pocket where the board falls in the inter-tile gap | DECIDED | SHELL2 §4.1 (cites NP-HEX-ZM-001 §5.4a) |
| Packing conflict | Board against cluster-clamp bosses (MECH-2) in the inter-tile gaps; worst for midline clusters | OPEN | SHELL2 §4.1 |
| Curved datum (CURV-1) | Module and socket datum curved at R_m ≈ 87 mm; array sagitta 0.467–0.471 mm against a 0.30 mm wipe, so SH2-DRC-08 must be run on a curved pair | DECIDED, check outstanding | SHELL2 §4.1 |
| Tile envelope | 40 mm hex; 46.19 mm vertex to vertex; inradius 20.0 mm | DECIDED | SHELL2 §4.1; HEXTILE §8.2.1 |
| Cluster clamp plate | Arm centre to pendant plunger 40.0 mm; neck ≤23.09 mm less clearance; dome sagitta over that span 2.33 mm at R_m 87 mm; horseshoe plates allowed (C2, C4) | Provisional geometry | HEXTILE §8.2.1 |
| Clamp force | 0.3–0.5 N per contact, so 6.0–10.0 N per module at 20 contacts and 36.0–60 N per 6-tile plate | Count DECIDED, force OPEN (`OI-SHELL2-03`) | HEXTILE §8.2.1 |
| Board outline, area, component height limit | Not specified | OPEN | [INFERENCE] from the absence of any figure in SHELL2 §3.2, §4.1, §8 |

### 5.2 What each face of L1 carries

| Face | Content | Citation |
|---|---|---|
| Scalp-facing | Sockets, and N4 electrode lanes under the DRL guard plane | SHELL2 §4.1 |
| Core | N1 broadside power pairs, N2 control, N5 safety enable | SHELL2 §4.1 |
| Gap-facing | Controller components and clamp plates | SHELL2 §4.1 |
| Separation | About 2–3 mm of laminate wall between N1 and N4 | SHELL2 §4.1 |
| Bezel | 1.0 mm high | SHELL2 §4.1 |
| Tails | Laminated into L1, formed once | SHELL2 §4.2 |
| Boss aperture | One. Residual slot ≤ λ/20 at 6 GHz, about 2.5 mm. Must settle before MECH-1 cuts it | SHELL2 §4.3 |

### 5.3 Mechanical detail (SHELL2 §8 and hub-side sections)

- Cluster carrier is fixed: "laminated into L1, never moves" (SHELL2 §8.1).
- Clamp plate is a different part on the opposite side of the same cluster footprint; it moves; lifting it releases "3-7 modules" onto ejector springs; it carries no conductors; its per-module spring plungers supply the socket contact force through clearance features in the plate; force value in 5.1 above (SHELL2 §8.1). Throwing the clamp actuates no electrical disconnection except at the module pads.
- Module <-> socket: compression contact, no flex; wipe per SH2-DRC-08 (SHELL2 §8.2).
- Tails, cluster carrier <-> PAN: static flex only, "formed once at assembly", >=12.5 mm static bend radius (SHELL2 §8.2).
- PAN <-> hub PCB: no flex, blind-mate, translational; no bend permitted within 5 mm of the boss (SHELL2 §8.2).
- Fluxgate / Helmholtz harness: dynamic, >=25 mm dynamic retained; out of scope there (SHELL2 §8.2).
- REQ-BR2-01: static bend radius >=12.5 mm at every formed bend in a cluster tail. Basis: IPC-2223D Table 4-1, 6 x total thickness as the dynamic floor, ~1.2 mm at a 0.20 mm stack; 12.5 mm is a deliberately conservative carry-over (SHELL2 §8.3).
- REQ-BR2-02: >=25 mm dynamic for any path that flexes in service; that set is empty for the module interconnect (SHELL2 §8.3).
- REQ-BR2-03: no bend within 5 mm of a rigid-flex transition, stiffener edge, blind-mate boss or cluster carrier edge (SHELL2 §8.3).
- REQ-BR2-04: L1 lamination geometry must enforce REQ-BR2-01 by construction; a tail must not be able to take a tighter radius during L1 assembly (SHELL2 §8.3).
- REQ-BR2-05: rigid-flex bend regions must not fall under a cluster clamp plate footprint or under a socket (SHELL2 §8.3).
- Tail stack: 0.20 mm total thickness appears only as the worked figure in REQ-BR2-01 (SHELL2 §8.3). Tail length, route, trace width: not specified in §7-§8.
- Repair: field-repairable at cluster level; a damaged controller board replaces 3-6 sockets, not the whole bowl. Service tiering is OI-SHELL2-08, "not decided here" (SHELL2 §8.4). The design aims to keep "board + clamp + sockets as a single FRU" (SHELL2 §7.1). How a laminated carrier is removed: not specified.

- Cluster board: "small 4-layer + rigid-flex tail" (HUB §8.1). Outline, thickness, copper weights, height and bend radius: not specified.
- Boost magnetics and board area on the Hub PCB: OPEN, OI-HUB-C19 (HUB §7.4).
- Boost on the Hub PCB puts its magnetics outside the shielded envelope and away from the inner-bowl fluxgates, and its loss outside the 42 degC scalp envelope (HUB §7.4).
- Tail route, length and bend radius: not specified in HUB §7.4 or §8.1.

- N4 lanes run under a continuous DRL-driven guard plane on L1's scalp-facing face, separated from N1 by the laminate core (SHELL2 §9.1 mechanism 2, REQ-EMI-02).
- Best geometric EEG/PBM separation inside L1 is the laminate wall, ~2–3 mm (SHELL2 §9.1).
- VLED+/PGND pairs: broadside, full overlap, dielectric ≤0.2 mm (SHELL2 §9.3 REQ-EMI-06). The comparison table uses 0.1 mm dielectric.

### 5.4 Layout and mechanical acceptance checks (SHELL2 §11)

| Check | Pass criterion |
|---|---|
| SH2-DRC-01, -02 | Every socket in exactly one cluster, ≤8 per cluster; ≤32 segments and ≤20 connector positions (18 used) |
| SH2-DRC-02b | Each cluster feed carries about 1.46 A or more; governor counts watts against the negotiated PD contract |
| SH2-DRC-03 | Controller ≤50 mm from its furthest socket |
| SH2-DRC-04 | Tail static bend radius ≥12.5 mm |
| SH2-DRC-05 | No bend within 5 mm of a rigid-flex transition, stiffener, boss or carrier edge |
| SH2-DRC-05a | 20 contacts in two staggered rows, span ≤20 mm, ±0.4 mm lateral tolerance across a full cluster, no singleton sense net at an end position, `VLED`/`PGND` pairs contiguous |
| SH2-DRC-05b | Socket pin table identical to NP-HW-HEXTILE-001 §7.2, pin and name |
| SH2-DRC-06, -07 | No formed bend under a clamp plate or socket; no dynamic-flex path |
| SH2-DRC-08 | ≥1,000 mating cycles, wipe ≥0.3 mm, on a curved pair; usable deflection reported |
| SH2-DRC-10a | With one of three `VLED+` contacts degraded, each survivor carries ≤0.5 A |
| SH2-DRC-14 | All cluster rails off in <50 ms on watchdog expiry |
| SH2-DRC-15 | `VLED+`/`PGND` loop ≤25 mm², dielectric ≤0.2 mm |
| SH2-DRC-20 | Boss contact groups segregated, independent returns |
| SH2-DRC-25 | No conductive addition to L1 beyond the qualified budget |
| SH2-DRC-27 | Electrode mux leakage <1 nA; CMRR within the ADS1299 specification |

Manufacturing (SHELL2 §10.2, `OI-SHELL2-04`): L1 becomes a rigid-flex-into-moulded-carrier assembly needing a new supplier category; each of the 18 boards needs firmware load, functional test and traceability at board level, before lamination **[INFERENCE: §10.2 says the step is added "to L1 lamination" and does not give the order]**.

## 6. Safety and EMI

### 6.1 Enable gating: four tiers

| Tier | Scope | Class | Mechanism | Citation |
|---|---|---|---|---|
| Software, per socket | about 80 | B | I2C register; defeatable by firmware | SHELL2 §6 |
| Hardware availability, per cluster | 18 | B | `SAFE_EN[n]` gates the 24 V high-side switch. "Commanded by the hub, not by the cluster controller it gates (HUB-REQ-C05)" | SHELL2 §6 |
| Hardware safety, whole lattice | 1 broadcast line | C | `NP_SAFETY_EN_PBM_CRANIAL` from the safety MCU, in series with all 18 gates; not defeatable | SHELL2 §6 |
| Global, whole vault | 1 | C | `VAULT_FEED_EN` (HUB-REQ-C07): separate safety-MCU output and series switch on the 24 V vault feed, fail-off; driven off when the `PBM_CRANIAL_PERMIT` read-back disagrees with the commanded state | SHELL2 §6; HUB §7.2.5 |

- All 18 gates are retained; the software class attaches to the commanding software. `OI-HUB-C07` is closed. (SHELL2 §6)
- Polarity, resolved 2026-09-25: `SAFE_EN[n]` is active-high. The safety MCU drives active-low open-drain `PBM_CRANIAL_EN#`, which the hub PCB inverts to active-high `PBM_CRANIAL_PERMIT`. The load switch conducts only when both are asserted. (SHELL2 Rev 5 banner, §6; HUB-REQ-C06)
- A pull-down is required at every receiver of both lines, so a broken conductor reads as off. Value not specified. (HUB-REQ-C06 (c))
- The rail cut preserves the <50 ms cutoff. (SHELL2 §6)
- `ALERT#` is wire-OR per cluster and "reaches the Safety MCU without a bus transaction". (SHELL2 §6)
- Per-socket detection: NTC 42 °C and 62 °C throttle, photodiode dose metering, `ALERT#`. (SHELL2 §6)
- Electrical stimulation: the record/stim selector is gated by the same combined enable (REQ-SKT-02). The charge limit stays in the safety MCU. Per-socket enable is software only (`OI-HUB-SOCKET-01`). (SHELL2 §6)

### 6.2 Open-socket interlock (REQ-SKT-02 to -05)

| Requirement | What the board must do | Verified by | Citation |
|---|---|---|---|
| REQ-SKT-02 | `ALL_SEATED` is formed in hardware and is the third series input of the cluster gate, with no software in the path. Unpopulated positions are tied asserted, never left floating. Hazard FMEA-G03-02 / RISK-SHELL-05, S3 × P3, ALARP | SH2-DRC-29 | SHELL2 §6.1 |
| REQ-SKT-03 | One pull-up per `SEAT#` input to `VCC_3V3` on the controller; 8-input NOR (74HC4078 class) forms `ALL_SEATED`; 3-input AND combines filtered `ALL_SEATED`, `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]` into one enable that drives the 24 V load switch **and the tES record/stim selector**. Pull-up bound: `R_pu > R_seat × (VCC_3V3 / V_IL,max − 1)` with `R_seat` = 1 kΩ, at worst-case tolerance and supply | SH2-DRC-30 | SHELL2 §6.2 |
| REQ-SKT-04 | One asymmetric filter per cluster. Seated to open adds no delay (bypass diode); open to seated only after an unbroken hold-off (RC). The hold-off has no value | SH2-DRC-29, -30 | SHELL2 §6.2 |
| REQ-SKT-05 | A test output drives every `SEAT#` input toward open through one series diode each; it must lift an input held by 1 kΩ above V_IH,min after the diode drop. Read-back is on `ALL_SEATED` before the filter. Uses two MCU pins | SH2-DRC-31 | SHELL2 §6.2 |

- The self-test runs after each power-up, before the hub first asserts `SAFE_EN[n]`; the result goes over I2C, and the hub withholds `SAFE_EN[n]` if it failed or was not reported. Firmware not built; Class B, Safety to confirm. (SHELL2 §6.2)
- The self-test does not see one input stuck at seated, or a pull-up failed open on an empty socket. (SHELL2 §6.2, citing NP-RISK-004 §2.4 (4))
- One open socket darkens its whole cluster. (SHELL2 §6.1)
- **`VCC_3V3` stays live on an open socket.** Residual left for Safety. (SHELL2 §6.1, citing NP-RISK-004 §2.4 (4))
- Break-first stagger length is not dimensioned (`OI-HEXTILE-28`), and it is the only time margin. (SHELL2 §6.2)
- A current limit on the cluster feed was weighed and rejected. (SHELL2 §6.1)
- Blanking plug (NP-ART-001 A26): rigid PCB insert, two pads at the `SEAT#` and `PGND` positions, hard gold ≥0.8 µm over nickel, 1 kΩ resistor, overmoulded in PC/LSR. (SHELL2 §6.2)

### 6.3 Safety detail (SHELL2 §7–§8 and hub sections)

- "the Class C bit is in series, so the Safety MCU still physically owns the enable path and no Class B fault can re-energise a cut lattice" (R-11 preserved) (SHELL2 §7.1a).
- Cluster gates are Class B, for availability (SHELL2 §7.1a). Keeping the cluster tier Class B is the stated purpose of sourcing the enable off-board (SHELL2 §7.3 row 4).
- ADS1299 at the PAN "keeps µV electrode lanes off the parting-plane boss" (SHELL2 §7.3 row 3).
- No shielding dB figure appears in SHELL2 §7-§8.

- Therapeutic modulation at 0.5-100 Hz is bus current inside the EEG band. It cannot be filtered: holding a 40 Hz / 25 % pulse would need 15.6 mF per tile. It is handled by loop-area control (SHELL2 §9.3) and crosses the boss under either boost placement (HUB §7.4).
- Moving the boost to the PAN may not be accepted until NP-EMC-CAV-001 §4 and §6 are re-derived with the boost as a source (OI-EMCCAV-03). The §6 margin is 23.6 dB; a source x10 stronger leaves 3.6 dB. These are model figures, not measurements (HUB §7.4).
- Layer 4 absorber is deleted (REQ-CAV-04), so the head is the whole cavity damping. In-envelope cavity sources are the cluster controllers' digital edges (HUB §7.4).
- The ADS1299 bank at the PAN keeps microvolt electrode lanes off the parting-plane boss (HUB §7.4).
- The 16-bit enable word is unchanged; per-cluster bits would overflow it (18+9=27 or 20+9=29) (HUB §7.4).
- HUB-REQ-C02 (HUB §7.3): "each cluster's LED drive rail is gated by the safety MCU's enable, upstream of the cluster controller." Schematic review HUB-DRC-C11, open.
- HUB-REQ-C06(c) (HUB §7.2.5): the buffer shall not source current into its output while unpowered.
- HUB-REQ-C07 (HUB §7.2.6): `VAULT_FEED_EN` uses a different pin and switch from the `PBM_CRANIAL_EN#` path, with no shared driver. It stays LOW at boot until `PBM_CRANIAL_PERMIT` reads LOW. Permit HIGH while commanded disabled on two consecutive reads -> `VAULT_FEED_EN` LOW, fault latched, all grants withheld, recovery by power cycle. The opposite mismatch is reported, not cut.
- "The switch must be downstream of every source of the 24 V vault rail." (HUB §7.2.6)
- Not covered by HUB-REQ-C07: a hung safety-MCU main loop (covered since 2026-09-25 by the built watchdog, `OI-RISK2-05` closed; corrected 2026-12-26, check.md #7) and the other nine enable lines (HUB §7.2.6).

### 6.4 EMI, layer and return-path rules

#### 6.4.1 EEG artifact threshold (SHELL2 §9.1)
- Threshold: injected EEG artifact < 5 µVpp, EEG recording, all LEDs at full PWM load. Verified by SH2-DRC-16 (retains DRC-18c verbatim).
- Superseded: ≥15 mm PBM-to-EEG separation (DRC-18a), met by 18–22 mm across the CFRP shell. "≥15 mm is not achievable and this document does not claim it."
- Four mechanisms: (1) shorten analog path, REQ-EMI-01; (2) guard, don't separate, REQ-EMI-02; (3) make artifact deterministic and subtractable, REQ-EMI-03/04; (4) minimize source, REQ-EMI-06.
#### 6.4.2 Loop area (SHELL2 §9.3)
| Geometry | Loop area over 200 mm cluster feed | Rev 1: 0.25 A @ 40 Hz (12 V), superseded | Rev 2: 0.125 A @ 40 Hz (24 V), current |
|---|---|---|---|
| Same-layer pair, 5 mm apart | ~1,000 mm² | ~1.9 µT | ~0.95 µT |
| Broadside pair, 0.1 mm dielectric | ~20 mm² | ~37 nT | ~19 nT |

B ≈ µ₀·I·A / 2πr³, on-axis, order of magnitude only; bench confirmation is SH2-DRC-17. The distance r is not specified in §9.3. Calculated, not measured. 24 V halves the field but does not relax REQ-EMI-06.
#### 6.4.3 REQ-EMI table
| ID | Exact requirement | Applies to | Source |
|---|---|---|---|
| REQ-EMI-06 | Every `VLED+`/`PGND` pair broadside-coupled with full overlap across its entire run, dielectric ≤0.2 mm; loop area per cluster feed ≤25 mm² | every VLED+/PGND pair; each cluster feed | SHELL2 §9.3 |
| REQ-EMI-07 | Supply and return travel together for the whole path. "The LED return may not use a plane, a chassis, or any structure other than its paired `PGND` conductor." | LED supply/return | SHELL2 §9.3 |
| REQ-EMI-08 | The shell, the shield stack, the mu-metal, and any DRL-driven structure may NOT serve as an LED or tES current return path (shell is bonded to EEG DRL output, a driven shield). "the single most consequential rule in this document" | LED and tES returns | SHELL2 §9.4 |
| REQ-EMI-09 | The N1 power distribution may NOT form a closed ring around L1; tree from the PAN | N1 | SHELL2 §9.4 |
| REQ-EMI-03 | Bus traffic and PBM pulse phase deterministic and phase-locked to the EEG/fluxgate sample frame; sense-quiet windows with no I2C transaction and no commanded pulse edge during an acquisition aperture. `SYNC` (contact 7) exists for this | firmware, `SYNC` net | SHELL2 §9.5 |
| REQ-EMI-04 | Spread-spectrum or dithered PWM prohibited on the LED drivers: dither spreads bus energy across the EEG band, where it cannot be subtracted | LED drivers | SHELL2 §9.5 |
| REQ-EMI-05 | Cancellation subtracts a predicted self-field bound to measured photodiode/dose telemetry, not commanded current | hub firmware | SHELL2 §9.5 |
| REQ-EMI-10 | No conductive addition to L1 without fluxgate re-qualification. Guard pours, ferrites and shield cans all count | every board and pour on L1 | SHELL2 §9.5 |
| REQ-EMI-11 | Cancellation recalibration triggered on `np_module_map` rebuild, since bus current distribution depends on which tiles are fitted | hub firmware | SHELL2 §9.5 |

REQ-EMI-01 and -02 are cited in §6.4.1. The wiring adds no aperture to the shield: it shares the posterior boss, and N1–N5 lie inside the envelope. The bus is a new emitter inside it, so `EMF-1` alone does not prove it; SH2-DRC-16 and -17 do. (SHELL2 §9.6)

### 6.5 Controller heat (SHELL2 §10.3, `OI-SHELL2-11`)

- Eighteen controllers run continuously for the whole session. Per-board dissipation: not specified. No CFD case has the source on the gap-facing side of L1.
- The gap between the bowls is stagnant air at 0.231 m²K/W, out of about 0.393 m²K/W outward in total (NP-THERM-CFD-C2-001 §7, as quoted in SHELL2 §10.3).
- Heat added there flows preferentially inward, toward the 42 °C applied-part limit. The earlier statement in SHELL2 §4.1 that gap-facing parts are "out of the scalp thermal path" is "**not established** and should not be relied on".

## 7. Contradictions between documents

Both sides are quoted or cited. 7.1 to 7.8 are the hub and mechanical conflicts; 7.9 on are the rest.

### 7.1 DG2788A: per socket or per cluster
- SHELL2 §7.2: "18 DG2788A, one per cluster"
- SHELL2 §7.2, quoting its Rev 2 note: "the per-socket circuit topology - one DG2788A dual-SPDT switch covering both PD1 and PD2 TIA gain from a single `GAIN_SEL` line - is component-level and per-socket-independent."
- HUB §8.1 lists x1 per cluster controller. Current value: one per cluster.

### 7.2 Who sources `SAFE_EN[n]`
Hub-commanded, Class B:
- SHELL2 §7.1: "The 18 `SAFE_EN[n]` gates remain on the cluster controllers as **Class B**, hub-commanded (**HUB-REQ-C05**)."
- HUB §7.2.2: "the per-cluster Class B enable must be driven from the **hub** (i.MX RT1062, SW-02), not by the cluster controller it gates."
- HUB §7.4 resolution: "The 18 physical lines survive as IEC 62304 Class B gates, and the Class C line from the Safety MCU becomes a single broadcast enable in series with them (HUB-REQ-C05, §7.2.2)."

Safety MCU sourced:
- SHELL2 §7.3 row 4: "`SAFE_EN[n]` sourced by the Safety MCU, not the i.MX RT1062 | **Accepted and *required*, not merely preferred**"
- HUB §7.4 item 4: "**`SAFE_EN[n]` sourced by the Safety MCU, not the i.MX RT1062** - accepted and **required**, not merely preferred."

Third wording, treating the name as the broadcast itself:
- SHELL2 §7.1a: "`SAFE_EN[n]` **is** a broadcast, and safety-MCU I/O demand **does** fall to ~23."

Reading: the hub-commanded text is the adopted one (it cites the closure of OI-HUB-C07). The other two describe the state before it [INFERENCE]. The name `SAFE_EN[n]` therefore stands for two different things in these texts.

### 7.3 `PBM_CRANIAL_PERMIT` is required at every cluster board, but no tail conductor carries it

**RESOLVED 2026-12-26 (the principal, `OI-HUB-C25`, option A): conductor 13 carries it.** `SAFE_EN[n]` stays on conductor 11, commanded by the hub. The rest of this section is as read, before the decision.

**What requires it at the board**

- HUB §7.2.5, HUB-REQ-C06 (a): the hub buffer "drives the active-high net **`PBM_CRANIAL_PERMIT`** to all 18 cluster boards". (d): each cluster's 24 V switch conducts "**only when `PBM_CRANIAL_PERMIT` AND `SAFE_EN[n]` are both HIGH**". (c): both have a pull-down at every receiver.
- HUB open item table, `OI-HUB-C22` (i): the buffer "must drive 18 receivers over the cluster tails".
- SHELL2 §3.2: the power gate on the controller board is "Gated by `SAFE_EN[n]` AND `PBM_CRANIAL_PERMIT` AND the filtered `ALL_SEATED`". SHELL2 §6, §6.1, §6.2 and SH2-DRC-13, -29, -30 say the same.

**What each printed pinout lists**

| Document and section | What it says the tail carries | `SAFE_EN[n]` | `PBM_CRANIAL_PERMIT` |
|---|---|---|---|
| SHELL2 §5.2, the only pin-by-pin table | 12 conductors: `VLED+` ×2, `PGND` ×2, `V3V3`, `DGND`, `SDA`, `SCL`, `SYNC`, `ALERT#`, `SAFE_EN[n]`, `SHLD` | Pin 11 | **Absent** |
| HUB §7.4 | 12 pins, "Pinout fixed by SHELL-002 §5.2"; no pin list of its own | By reference | **Absent** |
| HUB §3.1 diagram | "~10 conductors per cluster". The hub-side bus is drawn as "LPI2C + ATTN#(open-drain) + PBM_CRANIAL_PERMIT (active-high)", and the board's drive stage as gated by both signals | Drawn at the board only | Drawn on the bus and at the board, with no conductor number |
| HEXTILE §8.2.2 | 12 pins each, citing SHELL2 §7.1; option 4 (11 conductors) drops `SAFE_EN[n]` | One star conductor | **Absent** |

**Result**

- The hub review's report is correct. The one pin table gives `SAFE_EN[n]` a conductor and gives `PBM_CRANIAL_PERMIT` none.
- SHELL2 contradicts itself: §3.2 and §6 need both signals on the board, and §5.2 delivers one.
- The likely cause is order of dates. The table is Rev 2 (2026-08-11); the permit net was created on 2026-09-25 (SHELL2 Rev 5 banner; DONE line 388), and the table was not revisited. **[INFERENCE]**
- One conductor cannot do both jobs: the permit is one Class C broadcast and `SAFE_EN[n]` is 18 separate Class B commands (SHELL2 §6; HUB §7.2.2). **[INFERENCE]**
- The proposed drop to 11 conductors removes `SAFE_EN[n]` (SHELL2 §5.2, §7.1a) and adds no permit, so it does not solve this.
- Keeping the printed 12 and adding the permit gives 13 conductors: 234 hub-side pins at 18 tails, 260 at 20 positions, against 216 and 240. **[INFERENCE: arithmetic only; no document states 13]**
- `OI-HUB-C22` lists the buffer, pull-up rail, pull-downs, AND, read-back and vault switch. It does not list a tail conductor for the permit, and no open item found here does. HUB's Rev 6 banner calls the conductor count "a live question rather than a settled one", but for the `SAFE_EN[n]` command, not the permit.

### 7.4 Which ADC digitises photodiode and NTC signals
- HUB §4.1: "the MCU ADC needs ~4 channels total"
- HUB §8.3, on the STM32G071: "Its 16-channel 12-bit ADC ... comfortable rather than marginal for this workload."
- HUB §3.1 shows only "8:1 mux + ADC", without saying which ADC.
- HUB §8.1 lists no external ADC.
- Current value: the cluster MCU's internal ADC. Still OPEN: OI-HUB-C17c would move TIA and ADC onto the tile module; SHELL2 §7.3 item 5 keeps the front end on the cluster controller for now.

### 7.5 Sockets per cluster
- SHELL2 §8.4: "a damaged controller board replaces **3-6 sockets** (the realised cluster sizes under the 18-cluster partition; Rev 1 said 7, which no cluster reaches)"
- SHELL2 §8.1: "The **clamp plate moves** - lifting it releases **3-7 modules** onto their ejector springs."
- HUB §7.4: capacity 8, "realised at 3-6 tiles".
- HUB §4.1: "A board serving 7 sockets leaves 2 mux channels and 1 I2C channel spare". This reads as an example of spare capacity [INFERENCE].
- Current value: 3-6 realised, 8 board capacity.

### 7.6 Counts and currents
Agree in both: 18 populated / 20 positions, 12 conductors, 24 V, about 35 W, about 1.46 A.
- Safety-MCU enable lines requested. SHELL2 §7.1: "**One broadcast Class C line**, Safety MCU sourced." HUB §7.4 says SHELL-002 §7.1 "asks for **12 discrete `SAFE_EN[n]` GPIO** (18 at its Rev 2, after the cluster-count correction)". HUB describes an older SHELL2 revision; HUB's own table also gives 1.
- Safety-MCU I/O total. SHELL2 §7.1a: "~23". HUB §7.2.6: "**~25 I/O**", after HUB-REQ-C07 added one input and one output. Current value: ~25.
- Conductors. HUB §3.1 diagram: "~10 conductors per cluster", "~100 total at n=80", "inner-bowl cluster bus (multi-drop)", and [CC0]...[CC9]. HUB §8.5: "**12** conductors, not ≈10 ... and there are **18** clusters". Current value: 12 per tail, 216 total, one tail per cluster.
- Differential I2C transceiver. HUB §3.1 places a "PCA9615-class I2C↔differential transceiver" on the hub PCB. HUB §8.1 lists no matching part on the cluster board. Whether the tail I2C is differential is not stated in the sections read.

### 7.7 Hub processor
- SHELL2 §7.2 and §7.3, HUB §7.2.2, §3.1 and §7.4 item 4 all name the i.MX RT1062. STM32N657 does not appear anywhere in the hub export (searched).
- Repository CLAUDE.md §4.1: the main processor is the STM32N657 (principal, 2026-12-22), and text naming the RT1062 "describe[s] the retired part until it is" ported (OI-FWHUB-55).
- Effect on these notes: peripheral names such as LPI2C1-4 are RT1062 names; no STM32N657 mapping is given [INFERENCE].

### 7.8 Cluster board: fixed or repairable
- SHELL2 §8.1: "The **carrier is fixed** - laminated into L1, never moves"
- SHELL2 §8.4: "**field-repairable at cluster level**"
- No removal method for a laminated board is given in SHELL2 §7-§8.

### 7.9 Contact count at the tile socket: 19 or 20

SHELL2 §5.1.4 says "19 is the closed count" and its opening line says "Status: NOT CLOSED". The count was later closed at **20** (PEND line 901, 2026-12-11; DONE lines 196 and 1129). Any 19 still in a table is stale. **[INFERENCE]** Lay out for 20.

### 7.10 Cluster MCU address: fixed or assigned

SHELL2 §3.4 opens with a fixed 0x30 address. HEXTILE D-7 assigns addresses dynamically from the UID.

### 7.11 Polarity of the enable lines: resolved or not

SHELL2 §5.1.7 says "a live safety-architecture conflict, which is raised and not resolved", §6 says "the conflict is unresolved" and §7.1 says "UNRESOLVED". The Rev 5 banner says "RESOLVED" (2026-09-25; NP-RISK-004 §2.2; HUB-REQ-C06), and DONE line 388 closes the polarity. SHELL2 §6 also quotes `np_safety_config.h:7-8`: "All stimulation enable GPIOs are active-LOW open-drain: LOW = stimulation enabled, HIGH = disabled", while `SAFE_EN[n]` is active-high (SHELL2 §5.1.7). **[INFERENCE]** The later, dated entry wins: `SAFE_EN[n]` is active-high.

### 7.12 Power per tile

SHELL2 §5.4 allows ≤3 W, about 0.125 A at 24 V. HEXTILE §9.2 gives a 6.25 W average. Not reconciled; routed to `OI-SHELL2-05`.

### 7.13 Bus current

SHELL2 Rev 1 gave 1.75 A at seven tiles. The present floor is 1.46 A (SHELL2 §5.4; SH2-DRC-02b).

### 7.14 Tiles lost when one cluster drops

SHELL2 §6 and §6.1 say "seven tiles go dark" and "up to 7 tiles". §8.1 says "3-7 modules". The cluster table and §8.4 give 3 to 6.

### 7.15 How the 80 sockets split across the midline

SHELL2 §3.1 and HEXTILE §8.2.1 (steps 2 and 3) state 30 midline, 25 left, 25 right. CLMAP draws 28, 26 and 26. **[INFERENCE]** Sockets 73 and 75 moved to C16 and C18 in the 2026-08-04 reassignment and the text was not updated. The total of 80, and cluster sizes of 3 to 6, hold in both.

### 7.16 Name of the 3.3 V net

`V3V3` in SHELL2 §5.1.4 and §5.2; `VCC_3V3` in SHELL2 §6.1 and §6.2. Pick one before the netlist.

### 7.17 Pin number of `SEAT#`

Row 15 of the table in SHELL2 §5.1.4; pin 19 in SHELL2 §6.1 (HEXTILE numbering); pin 16 in a HUB revision banner (line 148).

### 7.18 Transimpedance resistor

22 kΩ in the SHELL2 circuit text against 22.1 kΩ, 0.1 %, in HUB §8.1.

### 7.19 Electrode current ceiling

SHELL2 §5.1.7 and §6 give `ELEC` ≤2 mA for T1. CLAUDE §3 gives BES/tACS ≤1 mA for T1 and tDCS 0.1 to 2 mA. **[INFERENCE]** Consistent if 2 mA is the tDCS ceiling of a shared net, but SHELL2 does not say so.

### 7.20 `RISK-SHELL-03`: re-scored or not

- SHELL2 revision banner (lines 72–78): the conflict "**changes basis** under the decision — the disputed line is now a Class B availability gate rather than a Class C stimulation enable … It is **not re-scored**: re-scoring is hazard analysis, not editorial correction", owner Safety + EE Lead under `OI-RISK4-01`.
- DONE line 391 (2026-09-25): re-scored CRITICAL to HIGH.
- The log entry is later and specific, so HIGH is the current score and the banner is stale. **[INFERENCE]** See §8.2 for what still holds the risk open.

### 7.21 Contact plating and cycle life

- SHELL2 §11 SH2-DRC-09: hard gold "≥0.5 µm both halves". SHELL2 §10.2: "≥0.8 µm over nickel, both sides (from the retired ≥0.5 µm cobalt-alloyed precedent …)". The check still tests the retired figure.
- Cycles: SHELL2 §10.2 quotes HEXTILE §7.1 at "≥500 mating cycles"; SH2-DRC-08 asks "≥1,000 cycles".

### 7.22 Stale counts inside SHELL2 §10–§11

- §10.2: "A failed socket is a carrier swap (7 sockets)". The current partition has 3 to 6 sockets per cluster (§4 of these notes), and SH2-DRC-10 says "a 6-tile plate, not 7".
- §10.1 prices the boss at "20 tail groups" while the same table gives "18 tails". Twenty is the provisioned position count (SH2-DRC-02), so two positions are spare. **[INFERENCE]**
- §10.2 calls the swap a carrier-level repair, while the controllers are laminated into L1 (see 7.8).

### 7.23 SH2-DRC-20 cites the wrong requirement

SH2-DRC-20 (segregated boss returns) cites "REQ-EMI-05 / §4.3", but REQ-EMI-05 is feed-forward field subtraction (SHELL2 §9.5). §4.3 is the working citation.

### 7.24 Whether the electrode lanes (N4) are in the tail

- SHELL2 §5.2: "N4 lanes are a separate shared bundle (§3.5), not part of the per-cluster tail."
- HUB §7.4 item 2: "The tail is N1+N2+N4+N5 only."
- The SHELL2 pin table has no electrode conductor, so it supports SHELL2's reading. **[INFERENCE]**

### 7.25 Whether the analog front end stays on the controller (`OI-HUB-C17c`)

- HUB §7.5 and its open item table: "**C17c OPEN:** HEXTILE **D-4** (TIA + ADC on-module) deferred".
- SHELL2 §3.3a (2026-08-11): keeping the front end on the controller "effectively resolves OI-HUB-C17c against D-4", by principal direction. DONE lines 197 and 211 also say resolved against D-4.
- The schematic basis is therefore the front end on the controller. What stays open is the thermal half, `OI-SHELL2-11` (SHELL2 §3.3a).

### 7.26 Degraded `VLED+` contact current against its own check

- SHELL2 §5.1.5: three `VLED+` contacts give 0.52 A in each survivor when one is lost, against a ≥1.0 A rating, stated as "~2×".
- SHELL2 §11 SH2-DRC-10a: "Survivor ≤0.5 A (≥2× vs ≥1.0 A rating)".
- At the 1.04 A tile peak the calculated 0.52 A already exceeds the 0.5 A criterion slightly, before contact tolerance. **[INFERENCE from the two figures]**

### 7.27 Board position against the 50 mm sense run

- SHELL2 §3 (N3 row) and SH2-DRC-03 ask for 50 mm or less from the controller to its furthest socket. BOARD-1 (SHELL2 §3.2) and PACK-1 (NP-HELMET-GEOM-001 §2) put the board at the cluster's PAN-facing edge.
- With the board on that edge, 15 of 18 clusters cannot get within 50 mm of their farthest tile centre; their best case is 60–61 mm. Only C10, C12 and C17 pass. **[INFERENCE]** from the table below. BOARD-1 says the analog path is unaffected.

*Edge reach* is the smallest possible straight-line distance, in the flat 40 mm lattice, from any point on the cluster's rear boundary to the farthest tile centre. *Feed* is the approximate surface distance from the cluster's nearest socket to an assumed PAN at the rear rim centreline, on MAP's interim ellipsoid. A routed tail is longer. Both are **[INFERENCE]**, my arithmetic, not source figures.

| Cluster | Edge reach, mm | Feed, mm |
|---|---|---|
| C1 | 61 | 366 |
| C2 | 61 | 282 |
| C3 | 61 | 305 |
| C4 | 61 | 282 |
| C5 | 60 | 209 |
| C6 | 61 | 235 |
| C7 | 60 | 209 |
| C8 | 60 | 186 |
| C9 | 60 | 186 |
| C10 | 46 | 134 |
| C11 | 61 | 161 |
| C12 | 46 | 134 |
| C13 | 60 | 100 |
| C14 | 60 | 100 |
| C15 | 61 | 87 |
| C16 | 60 | 19 |
| C17 | 46 | 24 |
| C18 | 60 | 19 |

### 7.28 Loop area against feed length

- REQ-EMI-06 allows 25 mm² per cluster feed, which is 250 mm of feed at 0.1 mm dielectric and 125 mm at the permitted 0.2 mm. SHELL2 §9.3 works one 200 mm example.
- **[INFERENCE]** from the feeds in 7.27: C1–C4 (282–366 mm) fail even at 0.1 mm; at 0.2 mm only C13–C18 pass.

### 7.29 Tile peak against the vault budget

One tile at its 25.0 W peak draws 1.04 A of the 1.46 A vault budget (SHELL2 §5.1.5, §5.4), so two tiles cannot peak together. **[INFERENCE]**

## 8. Open items that block schematic or layout

Sources, all exports at commit b24d0dc0c: SHELL2 = np_drv_shell_002.md; PEND = pending-decisions.md; DONE = completed-decisions.md.
"P921" = PEND line 921; "D195" = DONE line 195. DONE is append-only and chronological, so a later entry wins.
"undated" = the log entry carries no date I could see in the text read. Cost figures are left out on purpose. Inference is marked [INFERENCE].
The "Blocks" calls are my reading unless a quote is given; treat each as [INFERENCE].

### 8.1 SHELL2 section 12 register, as stated there (L1903-1921)

| ID | Subject | Status stated in SHELL2 | Owner | What it gates, per SHELL2 |
|---|---|---|---|---|
| OI-SHELL2-01 | N1 rail voltage | CLOSED 2026-08-11, 24 V. Residual moved to OI-HUB-C19 | - | - |
| OI-SHELL2-02 | Boss contact-group segregation, independent returns (section 4.3); boss carries 20 tail groups, not 16 | Open | EE + ME Lead | MECH-1 (time-boxed); gated on OI-HUB-C07 |
| OI-SHELL2-03 | Socket contact count and clamp force | Count half CLOSED; (b) force "stays OPEN for ME and HFE"; row split and 20th pad open | ME + HFE + EE | MECH-2, RISK-22, SH2-DRC-05a, -10a |
| OI-SHELL2-04 | Rigid-flex-into-molded-carrier supplier; MCU placement, firmware load, board test, 62304 Class B traceability | Open | Procurement + Quality | L1 sourcing, SW item registration |
| OI-SHELL2-05 | Confirm section 10.1 BOM; reconcile per-tile power 3 W sustained vs 6.25 W duty-cycled average (25.0 W instantaneous) | Open | EE Lead | N1 conductor sizing |
| OI-SHELL2-06 | Bus dwell-time budget | Open | FW | Session timing |
| OI-SHELL2-07 | Fluxgate self-field budget N1 must stay within (SH2-DRC-17 criterion) | Open | EE Lead | EMF-1 / EMF-2 sign-off |
| OI-SHELL2-08 | Cluster-level repair in service tiering | Open | Service | - |
| OI-SHELL2-09 | Controlled-document updates | Partly done: (i) 2026-08-11, (ii) 2026-08-16; HUB rewrites and (iii) open | Quality | row still says "(i) blocks socket tooling" |
| OI-SHELL2-10 | ADS1299 bank at PAN or on Hub PCB | Open only for Hub PCB Rev C schematic to confirm PAN | EE Lead | - |
| OI-SHELL2-11 | Inter-bowl thermal load of 18 active controllers | Open | Thermal + EE Lead | THERM-1a CFD |
| OI-SHELL2-12 | SH2-DRC-08 has no working deflection range | Open | ME/EE | ALT-SKT-A |
| OI-SHELL2-13 | `SEAT#` single-point detector vs SH2-DRC-10b | Open | ME/EE/FW | couples to -03 |
| OI-SHELL2-14 | Are arc / non-rectangular spring-pin fields available? | Open | EE/Supply | ALT-SKT-C, -05 |
| OI-SHELL2-15 | Implement REQ-SKT-02 all-seated gate | NARROWED 2026-12-09 | EE Lead + ME + FW | SH2-DRC-29 to -31, cluster schematic, blanking plug |

RISK-SHELL-03 and SH2-DRC-05a have no row in section 12.

### 8.2 The nine required items

#### OI-SHELL2-02 - boss contact-group segregation and independent returns
- SHELL2: open; EE + ME Lead; time-boxed to MECH-1; gated on OI-HUB-C07 (a broadcast enable would make {N2/N5} a trunk).
- PEND: P921 (unticked; note dated 2026-09-25): "Still open, and now listed in one place (SHELL-002 section 5): MECH-1 geometry (OI-TSHELL2-01) and six inputs that must close before it cuts: OI-THCOOL-06, OI-SHELL2-02, OI-TACSDRV-04, RISK-20 (#6), OI-UPG-05 and OI-TSHELL2-02".
- DONE: D133 (undated, Rev A entry): "Time-boxed: cheap now, expensive once MECH-1 tools the boss". D387 (2026-09-25): "six items must close before MECH-1 cuts", this one among them.
- CURRENT: **OPEN.** Its stated gate OI-HUB-C07 is closed (D206, 2026-08-16).
- Blocks: SCHEMATIC no. LAYOUT partly: the return grouping sets which grounds stay separate at the tail's PAN end, so do not merge returns on the board or in the tail.
- Owner: EE + ME Lead.

#### OI-SHELL2-03 - contact count and clamp force
- SHELL2: count closed at 20; (b) force open, 36.0-60.0 N on a 6-tile plate, one-handed at Parkinson's H&Y II-III; REQ-SKT-01 (3 `VLED+` + 3 `PGND`) binding.
- PEND: P901 (OI-MMSOCK-12, closed 2026-12-11): "The socket has 20 contacts on both tiers ... Still open in their own items: the 20th pad's position (HT-DRC-22, in CAD) and the clamp force at 20 (OI-EEGNET-20, OI-SHELL2-03 (b))". P915 (unticked, HFE formative study, 5 subjects): "that one-handed input force is what OI-SHELL2-03(b) closes". P1360 (unticked): "the clamp's one-handed input force is open (OI-SHELL2-03(b), OI-RISK4-03, OI-HFE-04)".
- DONE: D196 (2026-08-11): "socket contact count CLOSED at 19; VLED+/PGND = 3+3". D1129 (2026-12-11) raises it to 20 and leaves the pad position and the force at 20 open.
- CURRENT: **NARROWED.** Count CLOSED at 20; force OPEN.
- Blocks: SCHEMATIC no (20 nets fixed). LAYOUT partly: force could reopen the pin choice, and the array position is SH2-DRC-05a.
- Owner: ME + HFE + EE.

#### OI-SHELL2-04 - supplier category, assembly and test
- SHELL2: open. PEND: no match in PEND.
- DONE: D135 (undated): "L1 becomes an electro-mechanical assembly, requiring a new rigid-flex-into-molded-carrier supplier category in NP-PROC-SUP-001 (OI-SHELL2-04)".
- CURRENT: **OPEN.**
- Blocks: SCHEMATIC lightly (programming and test access must be provided). LAYOUT yes for release: the board is laminated in, so test pads, load method and fab rules depend on it.
- Owner: Procurement + Quality.

#### OI-SHELL2-05 - BOM confirmation and per-tile power
- SHELL2: open; 3 W sustained vs 6.25 W duty-cycled average (25.0 W instantaneous). PEND: no match in PEND.
- DONE: D135 (undated): "EE Lead confirmation required, OI-SHELL2-05". D195 (2026-08-11) re-scopes 02/03/04/05.
- CURRENT: **OPEN.**
- Blocks: SCHEMATIC no for topology; ratings of the load switch wait on it. LAYOUT yes: N1 copper width and tail conductor sizing. SHELL2 SH2-DRC-02b gives a cluster-feed floor of about 1.46 A to size against meanwhile.
- Owner: EE Lead.

#### OI-SHELL2-11 - inter-bowl thermal load of the controllers
- SHELL2: open; needs a per-controller dissipation figure and a CFD case with the source on the gap-facing side of L1. PEND: no match in PEND.
- DONE: D195 (2026-08-11): "Eighteen active controller boards dissipate continuously ... into the inter-bowl gap ... Two inputs do not exist: a budgeted per-controller dissipation, and a CFD case with the source on the gap-facing side of L1 ... the two must be assessed as one budget" (the other is OI-HUB-C17c's open half).
- CURRENT: **OPEN.**
- Blocks: neither to start. The schematic is what produces the missing dissipation figure; LAYOUT release may change if the CFD needs copper spreading.
- Owner: Thermal + EE Lead (D195 called it "unowned" when raised).

#### OI-SHELL2-12 - spring-pin working deflection
- SHELL2: open; bench on a curved pair, 0.3-0.5 N, wipe at least 0.3 mm, at least 1,000 cycles; do not back-derive from wipe. PEND: no match in PEND.
- DONE: raised D301 (2026-09-22). D406 (2026-09-27): OI-HEXTILE-28 "cannot close before... OI-SHELL2-12 reports the spring pin's working deflection from the SH2-DRC-08 bench". D1265 (2026-12-09): "No value is set: it waits on OI-SHELL2-12's bench measurement".
- CURRENT: **OPEN.**
- Blocks: SCHEMATIC no. LAYOUT: pin part number and free heights, so the pin footprint is provisional; D1265 says pad artwork is not blocked.
- Owner: ME/EE.

#### OI-SHELL2-15 - build the all-seated gate (REQ-SKT-02)
- SHELL2: narrowed 2026-12-09. 8-input NOR (74HC4078 class) into a 3-input AND with `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]`; pull-up on each `SEAT#`; self-test with one diode-coupled drive output and one read-back.
- PEND: P128 (OI-TSHELL2-10, "CLOSED 2026-12-09 (the principal)"): "Building it is NP-DRV-SHELL-002 OI-SHELL2-15".
- DONE: D1057 (2026-12-09): "A cluster with an open or part-seated socket stays dark"; "`VCC_3V3` stays live on an open socket". D1069 (2026-12-09): "NARROWED: the all-seated gate is designed ... Still open: values and parts, the hold-off time, placement and the MCU pin budget, the firmware (not built), the plug's specification, and cost."
- CURRENT: **NARROWED.** Topology decided; values, parts, hold-off, placement, pin budget open.
- Blocks: SCHEMATIC yes (pull-up value, test drive, parts, two MCU pins). LAYOUT yes (placement against the clamp boss).
- Owner: EE Lead + ME + FW.

#### RISK-SHELL-03 - cranial enable fails unsafe
- SHELL2: no section 12 row; section 14 Rev 5 (2026-09-25) records the polarity change. PEND: no match in PEND.
- DONE: D388 (2026-09-25): "polarity RESOLVED: NP-RISK-004 section 2.2 adopted". D391 (2026-09-25): "OI-RISK4-06 DECIDED (principal): a cranial enable read-back is a required control, with an independent actuator. RISK-SHELL-03 re-scored CRITICAL -> HIGH"; "Target MEDIUM on OI-HUB-C22 (schematic), OI-HUB-C23 (firmware and host tests, new) and bench fault injection".
- CURRENT: polarity **CLOSED**; the risk itself **OPEN at HIGH**, waiting on OI-HUB-C22, OI-HUB-C23 and bench fault injection.
- Blocks: SCHEMATIC yes, mostly the PAN / Hub PCB (buffer, read-back, vault-feed switch). On the cluster board: the hardware AND, and a pull-down at every active-high enable receiver. LAYOUT no.
- Owner: not stated in the lines read.

#### SH2-DRC-05a - 20-contact array: row split and 20th pad position
- SHELL2: no section 12 row. L1869: two staggered rows inside the tile inradius, mis-key asymmetry, `SEAT#` at a mechanical extreme; "The row split and the 20th pad's position are chosen here, in CAD, and are open". Pass: span at most 20 mm, +/-0.4 mm lateral blind-mate tolerance. PEND: no match in PEND by this ID (P901 says the same under HT-DRC-22).
- DONE: D196 (2026-08-11) created it to verify REQ-SKT-01. D301 (2026-09-22): place nets "by tolerance to contact-resistance drift, not by pin number": `VLED+`/`PGND` and digital nets at the ends, singleton sense nets at the centre, `SEAT#` at an extreme, each `VLED+` keeping its broadside `PGND` partner.
- CURRENT: **OPEN.** Pin heights also wait on OI-SHELL2-12.
- Blocks: SCHEMATIC no. LAYOUT yes: it is the socket footprint.
- Owner: ME/EE.

### 8.3 Other open items named in the hub and mechanical sections

| ID | State in these texts | What it blocks or covers |
|---|---|---|
| OI-HUB-C15 | open | Recosting; count must come from the partition |
| OI-HUB-C17c | HUB: open. SHELL2 §3.3a and DONE lines 197, 211: resolved against D-4 (see 7.25) | Where the TIA and ADC sit (cluster board or tile) |
| OI-HUB-C04 | open in HUB's open item table; in neither log | "Cluster-board layout": whether each PCA9548A channel needs its own pull-ups |
| OI-HUB-C05 | open in HUB's open item table | Sync from the smart module to the controller; T1-C dose accuracy |
| OI-HUB-C13 | BLOCKED (2026-09-25), HUB's open item table | No machine-readable socket-to-cluster partition exists; the only one is the CLMAP drawing |
| OI-HUB-C19 | open | Boost magnetics and board area; position of the vault-feed switch relative to the boost |
| OI-HUB-C20 | open | Safety-MCU package (~25 I/O); blocks G1 layout |
| OI-HUB-C21 | open | Single-bit enable |
| OI-HUB-C22 | open | HUB-REQ-C06/C07 schematics: buffer, pull-downs, AND at each load switch |
| OI-HUB-C23 | open | HUB-REQ-C07 firmware; blocks RISK-SHELL-03 falling below HIGH, and G1 |
| OI-RISK4-01, OI-CONV-01 | closed 2026-09-25 (DONE line 388); SHELL2 §7.1 still reads "unresolved" | Enable polarity |
| OI-RISK4-06 | decided 2026-09-25 (DONE line 391) | Permit read-back and `VAULT_FEED_EN`, HUB-REQ-C07 |
| OI-HEXTILE-09 | open (PEND line 1119) | Power governor, in watts and not in tiles |
| OI-HEXTILE-08 | open in HEXTILE's open item table | Seat debounce scope |
| OI-HEXTILE-28 | narrowed 2026-12-09 (DONE line 1265) | Socket pin heights; waits on `OI-SHELL2-12` |
| OI-RISK2-05 | closed 2026-09-25 (corrected 2026-12-26, check.md #7) | Independent watchdog built; HUB §7.2.6 text is stale |
| OI-SWCI-27 | open | `PBM_CRANIAL_EN#` pull-up value |
| OI-EMCCAV-03 | closed 2026-09-23 (corrected 2026-12-26, check.md #8) | The condition on moving the boost into the shielded envelope is now on `OI-HUB-C19` |
| OI-SHELL2-08 | open | Service tiering |
| OI-SHELL2-10 | open | ADS1299-at-PAN residual |
| OI-SHELL2-11 | open | Thermal half of the front end on the carrier |
| REG-1 | open | Lattice re-cut; does not block hub tooling (20 positions absorb it) |
| EMF-1 | never run | Bench test that also verifies HUB-REQ-C04 |
| OI-FWHUB-55 | open (CLAUDE.md §4.1) | Firmware port from RT1062 to STM32N657 |
| OI-HEXTILE-14 | closed by the 18/20 re-size (HUB §7.4) | Residual, the 12 -> 11 conductor decision: closed 2026-12-26, not taken (`OI-HUB-C25`) |
| OI-HUB-C07, OI-HEXTILE-13 | closed | One Class C broadcast enable adopted |
| OI-HUB-C17b, OI-HUB-C18, OI-SHELL2-01 | closed | 24 V rail; feed recomputed to about 1.46 A |

## 9. What is missing

Nothing in the sources read gives the following. Each line names the section where the gap shows.

Schematic:
- ~~A tail conductor for `PBM_CRANIAL_PERMIT`~~: settled 2026-12-26, conductor 13 (`OI-HUB-C25`; see 7.3).
- How the hub's `SAFE_EN[n]` command reaches each gate: HUB Rev 6 banner, "a design question this revision has no basis to settle".
- Part numbers for the 24 V load switch, its AND logic, the hub inverting buffer, the vault-feed switch, the 8:1 NTC mux and the boost converter.
- Values for the receiver pull-downs and the `PBM_CRANIAL_EN#` pull-up.
- Logic voltage levels, and where the cluster board's logic supply is regulated.
- I2C address map, bus speed, and whether the tail I2C is differential.
- `ALERT#` scheme: one per cluster or one aggregate.
- STM32N657 pin and peripheral mapping.
- Pin list and clock rate for the ADS1299 SPI link from the PAN.
- Boost switching frequency, switch-node edge time and hot-loop area.

Layout and mechanical:
- Connector part, pitch, height and rating for the tail, the PAN and the blind-mate boss; boss pin count and allocation.
- Per-pin current, trace width and copper weight for the 24 V and return conductors.
- Tail length, route and individual bend radii for each of the 18 clusters (SHELL2 §4.2, §8.2). Only the general limits exist: ≥12.5 mm radius, ≤300 mm digital link.
- Tail stack-up. 0.20 mm appears only as a worked figure (SHELL2 §8.3), and the board is 0.80 mm (SHELL2 §3.2).
- Cluster board outline, area and component height limit (SHELL2 §3.2, §4.1). Thickness and tolerance are given.
- Which conductors sit on which of the four layers, and copper weights (SHELL2 §3.2).
- Lamination process, temperature and order of assembly.
- How a laminated cluster board is removed and replaced (SHELL2 §8.4; `OI-SHELL2-08`).

Values and data:
- `SEAT#` pull-up value, hold-off time, filter parts and self-test diode part (SHELL2 §6.2; `OI-SHELL2-15`).
- Cluster MCU pin assignment and spare-pin budget, including the two self-test pins (SHELL2 §6.2). **[INFERENCE]** The functions listed already need about 18 pins: two I2C ports (4), photodiode mux select (4), gain (1), photodiode ADC (1), NTC select (3), NTC ADC (1), `SYNC` and `ALERT#` (2), seat test and read-back (2). Electrode-mux control and debug come on top, in a 32-pin package.
- Decoupling values and counts, and ESD parts; the parts list gives one combined line of about 400 (SHELL2 §10.1).
- Dissipation of one controller, and a CFD case with the source on the gap side (SHELL2 §10.3; `OI-SHELL2-11`).
- Current on `V3V3`, and voltage and current limits on every logic pin of the tail (SHELL2 §5.2).
- Usable deflection and free heights of the socket pins (SHELL2 §11, SH2-DRC-08; `OI-SHELL2-12`).
- A machine-readable socket-to-cluster table. MAP has none; heading 4 was read from the drawing (HUB §11, `OI-HUB-C13`).
- Final socket positions. MAP's come from an interim ellipsoid (MAP `_basis`).

Not read for these notes: HUB sections other than those named at the top, the tile side of the socket beyond HEXTILE §7.2 and §8, and the documents SHELL2 §13 cross-refers to.
