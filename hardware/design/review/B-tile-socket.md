# B — Hex tile and socket: design-input notes

**Read-only extraction. Not a controlled document and not a design.** Every source was read at commit `b24d0dc0c` (2026-12-25).

**Progress:** `np_hw_hextile_001.md` §1–§8.4 extracted. NOT YET MERGED: §8.4.1–§13, the tooling document, the two JSON files, NP-DRV-SHELL-002, the status logs.

**Citation keys**

| Key | Source |
|---|---|
| HT | `docs/np_hw_hextile_001.md`, NP-HW-HEXTILE-001 Rev 37, 2026-12-09, DRAFT |
| TH | `docs/np_tool_hextile_001.md` |
| PM | `hardware/np_pbm_model.json` |
| HV | `hardware/profiles/hw-v1.json` |
| DS | `docs/np_drv_shell_002.md` |
| PD / CD | `docs/status/pending-decisions.md` / `docs/status/completed-decisions.md` |

HT says of itself that every numeric value is "a proposed engineering commitment, not a measured or locked figure" (HT banner). Read every HT figure below that way.

**Scope of HT:** it specifies T1-A and T1-C only. T1-B population is out of scope (HT §1, §4.5). T2-D is out of scope entirely, "laser drive ≠ LED drive" (HT §1).

## 1. Parts per tile type

| Function | T1-A | T1-C | Part / package | Status | Cite |
|---|---|---|---|---|---|
| CH_A emitter, 660–670 nm | 45 | 30 | none selected | OPEN, `OI-HEXTILE-02` | HT §4.2, §4.3 |
| CH_B emitter, 808–830 nm | 45 | 30 | none selected | OPEN, `OI-HEXTILE-02` | HT §4.2, §4.3 |
| CH_C emitter, 1064 nm | 0 | 30 | reference part EPITEX L1064-02AU | provisional | HT §4.2, §4.3 |
| U1 tile MCU | 1 | 1 | ATtiny426/427 class; stated package SOIC-8/SOT-23-8 cannot fit the 8–15 I/O needed | class named, package OPEN, `OI-FWTILE-03` | HT §6.2 |
| Q1–Q3 low-side switch | 2 | 3 | IRLML6344 class, SOT-23 | provisional | HT §6.2 |
| R1–R3 sense | 2 | 3 | 0.5 Ω / 1 Ω, 0402, 1 %; R = V_ref / I_cap | value OPEN, `OI-HEXTILE-24` | HT §6.2 |
| U3 current regulating stage (CH_A, CH_B) | yes | yes | not selected | OPEN, `REQ-TDRV-01` | HT §6.2 |
| U4 gate-duty limiter (CH_A, CH_B) | yes | yes | not selected, must be redesigned | OPEN, `REQ-TDRV-02`, `OI-HEXTILE-30` | HT §6.2 |
| D1, D2 photodiodes PD1, PD2 | 2 | 2 | Hamamatsu G12180-010A or qualified equivalent; package disputed | provisional, `OI-HEXTILE-26` | HT §5, §6.2 |
| U2 dual TIA | see §7 | see §7 | SOT-23-8 | in the table, but tied to D-4, which was not adopted | HT §5.3, §6.2 |
| RT1 NTC | 1 | 1 | 10 kΩ, B25/85 3435 | provisional | HT §6.2 |
| Rigidizer PCB | 1 | 1 | 22 × 14 mm, "FR4, 2-layer" | provisional | HT §6.3, §6.4 |
| Other R/C passives | not specified | not specified | not specified | missing | HT §6.4 |

- **T1-B:** about 22 + 22 emitters, about 44 total; mask not fixed (HT §4.2, §4.5). See the masking table in heading 4.
- **T2-D:** no population in HT (HT §1).

**Emitter design targets at 150 mA** (targets, not datasheet values, `OI-HEXTILE-02`; HT §4.3):

| Channel | V_f | Radiant flux | Efficiency |
|---|---|---|---|
| CH_A | 2.10 V | 95 mW | 30 % |
| CH_B | 1.60 V | 95 mW | 40 % |
| CH_C | 1.40 V | 10 mW | 4.8 % |

**Selection criteria for the 660 nm and 808 nm emitters:**
1. Footprint on the 3.80 mm lattice: a square of at most 3.29 mm fits at any rotation; a rectangle of at most 3.80 × 3.29 mm fits only with its long axis on a lattice row (HT §4.1).
2. Regulated at or below I_cap, irradiance on-time value stays ≤400 mW/cm² at upper tolerance, highest flux bin and coldest junction (HT §6.2 `REQ-TDRV-01`).
3. The rated minimum current must allow the lowest library targets. CH_A targets run 22 to about 322 mW/cm², i.e. 5.2–75.9 mW per emitter at 45 sites (HT §4.3).
4. String fit on 24 V: N·V_f ≥ 22.4 V and ≤ 24 V − V_dropout(min); V_f between 3.00 and 3.20 V has no valid N (HT §8.1.1).
5. Drive of 120–180 mA for L70 of 80,000–100,000 h (HT §2 R-6).

**Candidates examined** (HT §4.1, §4.3, §8.1):

| Part | λ | Body mm | Fits 3.80 mm lattice | At 150 mA, or as stated | Problem |
|---|---|---|---|---|---|
| ams OSRAM GH CSSRM5.24 | 660 | 3.0 sq ±0.1 | yes, 0.19 mm clearance at max material | 1.78 V, ~233 mW, ~990 mW/cm² at 45 sites | I_F min 100 mA, so ≥~663 mW/cm² at 45 sites and 353 at 24: no legal I_cap (`OI-HEXTILE-29`) |
| ams OSRAM GH DASPA2.24 | 660 | 2.2 × 2.6 ±0.05 | any rotation | 98.3 mW at 100 mA | I_F min 30 mA, floor ~125 mW/cm² |
| Luminus MP-2835-1100-DR | 660 | 3.5 × 2.8 ±0.15 | row-aligned only | 63 mW at 60 mA; 28/72/88 mA for 121/322/400 mW/cm² | no rated minimum; lowest targets only by extrapolation at ~5–8.4 mA |
| Lumileds L1SP-DRD0002800000 | 660 | 3.5 × 2.8 | row-aligned only | ~112 mW at 120 mA | curve starts at 25 mA (~99 mW/cm²) |
| ams OSRAM SFH 4718A | 850 centroid | 3.75 sq | no, needs 4.33 mm pitch | 1.41 V, ~110 mW, ~467 mW/cm² | wavelength outside 808–830; footprint |
| ams OSRAM SFH 4703AS | 810 | 3.85 sq | no, needs 4.45 mm | — | footprint |
| Luminus SST-10-IRD-810 / SST-06 | 810 | 3.45 sq (3.65 max) | no, needs 4.21 mm | 2.82 V / 2.85 V, ~220 mW, ~930 mW/cm² | footprint |
| Lumileds L1IZ-0850 | 850 | 1.9 × 1.37 | yes | 2.62–2.87 V, ~162 mW, ~688 mW/cm² | V_f trace fails its own self-check |

No 808–830 nm candidate in the table both fits the lattice and is in band (inference from the rows above). HT Rev 22 calls MP-2835-1100-DR the best of three at the protocol outputs, to be closed on the bench (HT §4.3).

## 2. Tile electrical design

- **Topology:** the driver is on the tile (D-3). Per channel: LED strings from VLED to a low-side N-FET, a sense resistor, U3 current regulation and U4 duty limiting on CH_A and CH_B. CH_C is exempt from U3/U4 at the EE's choice (HT §6.2).
- **FET:** V_GS(th) 0.4–1.0 V, R_DS(on) 27 mΩ, 0.87 mW at 180 mA (HT §6.2).
- **Current command:** `CUR_A` is 8-bit, 0–180 mA, 0.71 mA per step; the compiler writes the same value to both channels (HT §4.3).
- **Unpowered state:** hardware must hold every gate off while U1 is unpowered (HT §6.2, `OI-FWTILE-01`..`-04`).
- **Rail:** VLED 24 V DC (D-6, HT §8.1). No tolerance stated (`OI-HEXTILE-19`). Dropout allocation ≤7 % is not derived and no minimum dropout is specified (`OI-HEXTILE-18`).
- **T1-A peak:** 25.0 W per tile = 1.04 A (CH_A 14.2 W, CH_B 10.8 W) (HT §8.1). HT also says the true peak may be about 18.6 W (`OI-HEXTILE-20`, HT §4.3.1).
- **Strings at the design targets:** CH_A 44 = 4 × 11 (23.1 V); CH_B 42 = 3 × 14 (22.4 V) (HT §8.1).
- **String length from datasheets:** GH CSSRM5.24 13; SFH 4718A 16; Luminus SST 8; L1IZ-0850 8 or 9; MP-2835-1100-DR 11 typical (12/11/10 for bins C3/D3/E3). Most miss the ±2-site slack: GH CSSRM5.24 39/45 and 26/30; SFH 4718A 32, 16; Luminus 40, 24; L1IZ 45 or 40, 27/24; MP-2835 44, 22 (HT §8.1.1).
- **Addressing:** I2C at 400 kHz, dynamic address, UID self-report, no ZONE_ID pin and no UID EEPROM (HT §2 R-2, R-12; §7.2).
- **Tile registers:** 0x00–0x0D, identity block 0x40 sealed with CRC-32, odometer 0xE0; firmware NP-FW-HEXTILE-001 Rev 1, SW-04, Class B. There are no photodiode readback registers (HT §6.5).
- **Photodiodes:** PD1 at lattice site 0 on the emitting face behind the PDMS window; PD2 at the same XY on the opposite, scalp-facing copper layer; co-location is load-bearing. Pads: 1.6 mm annular ring, hard gold ≥0.5 µm, cobalt-alloyed (HT §5). Photocurrent 14–72 µA (HT §7.2). Responsivity ~0.90 A/W at 1064 nm against ~0.47 for silicon at 808 nm; dose claim ±15 % (HT §5).
- **TIA and ADC location:** on the cluster controller, not the tile: switched-gain TIA, PD mux, NTC mux and ADC (`OI-HUB-C17c`, DS §3.3a). This reverses D-4, whose text still stands in HT §5.3 and §6.
- **NTC:** one per tile; routed to socket contact 15 and so to the controller (HT §7.2). HT §6.2 instead says U1 reads it (`OI-FWTILE-01`).
- **Throttle:** a hardware current throttle at 62 °C junction, independent of the hub (HT §2 R-9, §6.5).
- **I2C segments (D-7):** one segment = one cluster = one VLED switching domain. Four controllers, each with one PCA9548A-class 8-channel switch, give 32 segments, 18 used. 400 pF bus limit allows about 10–19 modules per segment; clusters are 3–6 tiles. One 4.7 kΩ pull-up pair per segment, not on the tile or socket (HT §8.2). The basis names the i.MX RT1062, since replaced by the STM32N657 (`OI-FWHUB-55`), so the controller count needs rechecking (inference).
- **Clusters:** 80 sockets in 18 clusters; coronal rows 3,6,7,8,9,8,9,8,7,6,5,4; midline sockets 2, 13, 29, 46, 62, 74; mirror symmetric; each cluster a flower or contiguous partial flower (HT §8.2.1).
- **Cluster tails:** 12 conductors; 20 connector positions, 18 populated (HT §8.2.2).
- **3.3 V budget:** ≤2 mA standby and ≤25 mA active per module; about 310 mA / 1.0 W for the headset. A hard firmware requirement (HT §8.3).
- **VLED gating (D-8):** 18 high-side switches, one per cluster, on the cluster carrier and not on the tile. The on-tile driver gives per-socket control but is not safety-rated (HT §8.4). One Class C policy bit cuts the whole cranial lattice; the 18 switches are Class B (HT §8.4.1).

## 3. Socket contact map

**Current count: 20** (HT §7.1, D-5 Rev 3 plus P-6, 2026-09-23). It was 19 before P-6 added `ELEC_REC`, and 16 in Rev 2.

| # | Signal | Current / note | Free-height group |
|---|---|---|---|
| 1–3 | VLED | 24 V; 0.35 A per pin, 0.52 A if one is lost | 3 |
| 4–6 | PGND | LED return only (`REQ-EMI-07`) | 1 |
| 7 | VCC_3V3 | ≤2 mA standby, ≤25 mA active | 3 |
| 8 | DGND | | 1 |
| 9 | SDA | 400 kHz | 3 |
| 10 | SCL | | 3 |
| 11 | SYNC | `REQ-EMI-03` | 3 |
| 12 | ALERT# | open drain, module to socket, wired-OR per segment | 3 |
| 13 | PD1_K | 14–72 µA | 3 |
| 14 | PD2_K | | 3 |
| 15 | NTC | | 3 |
| 16 | AGND | star at the cluster controller; not tied to PGND on the module | 3 |
| 17 | ELEC | dual-rated electrode, bidirectional; ≤2 mA T1, ≤4 mA T2 | 3 |
| 18 | ELEC_SHLD | driven shield / DRL for 17 and 20 | 3 |
| 19 | SEAT# | to PGND on the module through 1 kΩ; last to mate | 4 |
| 20 | ELEC_REC | recording only, module to socket; pad position open (`HT-DRC-22`) | 3 |

(HT §7.2, §7.3.) A pin number names a signal, not a pad position (HT §7.2).

- **Heights:** three spring free heights on the socket. Group 1 tallest, group 3 middle, group 4 shortest; group 2 was retired at Rev 37 (HT §7.3). **No height value is set.** The gaps must exceed Δz_max, g₁ + g₃ + c_min ≤ d_usable, so d_usable ≥ 2·Δz_max + c_min (`OI-HEXTILE-28`, `OI-SHELL2-12`, `SH2-DRC-08`). HT: "Do not set a number from typical pogo-pin practice".
- **Pitch and rows:** 2.00 mm, two staggered rows (`REQ-SKT-01`). At 20 the split is open: 10 + 10 (18 mm row) or 9 + 11 (20 mm row), `HT-DRC-22`. A centred 10 + 10 is 180° symmetric and fails wrong, so it needs an asymmetry (HT §7.1).
- **Sides:** springs on the socket (inner bowl), flat pads on the tile (HT §7.1).
- **Contact spec:** hard gold ≥0.8 µm over nickel both sides; ≥1.0 A continuous; ≤50 mΩ; ≥500 cycles; blind mate ±0.4 mm lateral, ±0.5 mm Z (HT §7.1).
- **Force:** 0.3–0.5 N per contact, 6.0–10.0 N per tile, 36.0–60.0 N per 6-tile clamp plate at 20 contacts; one-handed use not shown (`OI-SHELL2-03(b)`, `OI-EEGNET-20`; HT §7.1).
- **Interlock:** VLED stays unpowered until SEAT# reads seated (`REQ-SKT-02`, HT §7.3).
- **Both tiers use the same socket** (`REQ-UPG-03`, HT §7.1).

## 4. Dimensions, materials, window, seal, plug

| Item | Value | Cite |
|---|---|---|
| Tile flat to flat | 40.00 mm | HT §3 |
| Circumradius / area | 23.09 mm / 13.86 cm² | HT §3 |
| Bezel lateral width | 2.50 mm, ASSUMED (`OI-HEXTILE-01`) | HT §3 |
| Active field flat to flat / circumradius | 35.00 mm / 20.21 mm | HT §3 |
| Active area / fraction | 10.61 cm² / 76.6 % | HT §3 |
| Active area if the width were 1.0 mm | 12.51 cm² | HT §3 |
| Bezel height (face-to-scalp standoff) | 1.0 mm, settled; a different dimension from the width | HT §3, TH F-TH-09a |
| Module cap radius | R_m = 87 mm | HT §2 R-1 |
| Emitter lattice | 5-ring centred hex, 91 sites, site 0 reserved, 3.80 mm pitch; array circumradius 19.00 mm; 1.2 mm to the active boundary | HT §4.1 |
| Placement tolerance and courtyard | not specified (`OI-HEXTILE-22`) | HT §4.1 |
| Rigidizer | 22 × 14 mm; half-diagonal 13.0 mm in a 20.0 mm inradius, 7 mm margin; z binds | HT §6.3 |
| Rigidizer position | reverse (shell-facing) face of the tile FPC; cavity is a mould feature | HT §6.3 |
| Retired rigidizer, for reference | 22 × 14 × 0.8 mm FR4 in a 24 × 16 × 3.5 mm cavity | HT §6.3 |
| Seam between neighbouring active fields | 5 mm unpopulated | HT §4.4 |

- **Mechanical key:** orientation only; it does not encode tile type (HT §1).
- **T1-B centre clearing** (HT §4.5): rings 0–1 leaves 84 sites, 7.6 mm clear; 0–2 leaves 72, 15.2 mm; 0–3 leaves 54, 22.8 mm. T1-B carries two pods, `ELEC_REC` and `ELEC` (P-6), so it needs two clearings; positions and pod diameter are open (`OI-HEXTILE-05`).

## 5. Thermal and optical limits

These are safety limits, recorded as written (HT §2):

- **R-4:** time-averaged weighted sum Σ Ēᵢ / (200 × C_A(λᵢ)) ≤ 1 over the channels on one tile. One channel alone: 200 mW/cm² at 660 nm, ≈329 at 808, ≈364 at 830, 400 at 1064 (where the peak limit binds).
- **R-4 peak:** 400 mW/cm². A design figure with no standards counterpart. A protocol outside the ceiling is refused, never reshaped.
- **R-5:** three-channel aggregate 600 mW/cm² (NP-FW-PBM1064-001 Rev 2).
- **R-9:** hardware current throttle at 62 °C junction; scalp face ≤42 °C.
- **R-7 dose:** 60 J/cm² at 660/808 nm, 36 J/cm² at 1064 nm.
- **R-10 headset power:** T1 standard about 17–20 W, peak about 45–50 W.
- **R-11:** the safety MCU owns the enable.

Figures at the design targets (HT §4.3.1, §4.3.2): T1-A gives 403 mW/cm² per channel at 150 mA, 0.75 % over the peak limit, so I_cap ≈148.9 mA before tolerance and flux bin. T1-C gives 269 / 269 / 28, aggregate 566 against 600; its 1064 nm dose needs 21 min (`OI-HEXTILE-03`). 1064 nm is about 9× short of the 0.25 W/cm² flagship protocol (`OI-HEXTILE-21`). Uniformity is not asserted; GATE-2 settles it (`OI-HEXTILE-04`, HT §4.4).

## 6. FPC and rigidizer stack-up

- Specified: rigidizer outline 22 × 14 mm, FR4, 2-layer (HT §6.3, §6.4); it mounts on the shell-facing side of the tile FPC (HT §6.3).
- Not specified: see `OI-HEXTILE-12`, heading 8.

## 7. Contradictions

_Pending; working list held until the remaining sources are read._

## 8. Open items

_Pending._

## 9. Missing

_Pending._
