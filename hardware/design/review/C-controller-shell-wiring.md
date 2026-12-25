# C: Cluster controllers, tails and shell wiring (review notes)

**Read at commit:** `b24d0dc0c`.

**Status:** IN PROGRESS (see "Progress" at the end).

**Scope:** the 18 cluster-controller boards, their 12-pin tails, and the wiring laminated into the inner bowl (L1). Read-only extraction. It decides nothing.

**Sources and short names**

- **SHELL2** = NP-DRV-SHELL-002 Rev 13 (2026-12-09), `docs/np_drv_shell_002.md`. DRAFT, not a tooling baseline. Its lattice is PROVISIONAL pending `REG-1` / `ACT-1`.
- **HUB** = NP-HW-HUB-001, `docs/np_hw_hub_001.md`, §7.4 and §8.1 only.
- **MAP** = `hardware/np_socket_map_v1.json`.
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
