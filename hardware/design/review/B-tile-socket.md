# B — Hex tile and socket: design-input notes

**Read-only extraction. Not a controlled document and not a design.** Every source was read at commit `b24d0dc0c` (2026-12-25).

**Progress:** complete. All nine headings filled from commit `b24d0dc0c`. Line numbers ("l.N") refer to the documents at that commit.

**Superseded 2026-12-26 (the principal, `OI-HUB-C25`): a 13th tail conductor carries `PBM_CRANIAL_PERMIT`, so the tail is 13 pins, 234 at the hub and 260 at 20 positions; the 12 → 11 reduction is closed, not taken. Every 12-pin, 216 and 240 figure in these notes predates that.**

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

### A. Gating and enable architecture

| Item | As written | Cite |
|---|---|---|
| Status | "✅ DECIDED AND ACCEPTED, 2026-08-16"; closes OI-HEXTILE-13 | HT §8.4.1 |
| Fine gate | per socket (~80), Class B, on-module driver register | HT §8.4.1 |
| Coarse gate | per cluster (18), per-cluster gate enables, for availability management. HT's correction: the gates are hardware risk controls with no 62304 class; "Class B" is the hub software that commands them | HT §8.4.1 |
| Hard gate | whole cranial lattice, Class C, single `NP_SAFETY_EN_PBM_CRANIAL`, in series with everything above | HT §8.4.1 |
| Series rule (R-11) | "the Class C bit is in series, so the safety MCU still physically owns the enable path and no Class B fault can re-energise a cut lattice" | HT §8.4.1 |
| Who drives the cluster gate | HUB-REQ-C05: "the Class B per-cluster gate must be commanded from a tier *above* the cluster controller it gates" | HT §8.4.1 |
| Counts | 18 high-side switches, 1 policy bit; safety-MCU demand "from ~40 to ~23 I/O" | HT §8.4.1, §10 D-8 |
| Connector | "the connector and conductor count remains OI-HEXTILE-14's decision, not this one's" (HT-DRC-20 now records OI-HEXTILE-14 closed) | HT §8.4.1, §12 |
| Cluster | "a clamp-plate and FPC-fan-out boundary"; the socket-to-cluster map changes if MECH-2 changes the clamp or REG-1 re-cuts the lattice | HT §8.4.1 |
| Reopens if | a hazard with an extent of one cluster is found; cluster membership stops being topological; Class B cannot deliver per-cluster availability. "None holds today." | HT §8.4.1 |
| Enable word | Collapse `ZONE_0..4` to one `CRANIAL` bit, bits 1-4 left as holes: "Take it". Recycling bits 1-4 is not safe: bit position = `current_ua[]` slot = charge accumulator index, Class C | HT §8.4.2 |
| Heartbeat frame | 66 bytes, "no reserved field"; per-cluster policy would need 27 bits and does not fit 16 | HT §8.4.2 |

### C. Power, concurrency and governor (HT §9)

- T1 peak headset draw 45–50 W (R-10); non-PBM overhead (processors, EEG, radios, module logic, fan) ~6–8 W; available to PBM emitters ~38–42 W (HT §9.1).
- T1-A tile, full drive, both channels: 25.0 W (HT §9.1, from §8.1). T1-A at CW 200 mW/cm², both channels: 12.5 W, half current (HT §9.1).

| Operating point (within ~40 W) | W per tile | Concurrent tiles | Cite |
|---|---|---|---|
| Dual-channel, 400 mW/cm² peak, 25 % duty (R-4) | 6.25 avg | ~6 | HT §9.2 |
| Dual-channel, 200 mW/cm² CW | 12.5 | ~3 | HT §9.2 |
| Single-channel, 200 mW/cm² CW | ~6.3 | ~6 | HT §9.2 |
| T1-C, three channels, 25 % duty | ~5.9 avg | ~6 | HT §9.2 |

- "Roughly six tiles can be active at once. Not eighty." (HT §9.2). Rev 8 note: "read the rows above as operating points, not as a ceiling"; no authored protocol runs at 6.25 W/tile; measured per-tile draw is 1.3 W (32 concurrent) to 20.0 W (2 concurrent); "The governor must be watts" (HT §9.2).
- "The hex redesign does **not** increase deliverable dose"; dose "is bounded by the USB-C PD envelope and by the 42 °C scalp limit (R-9)"; the gain is "any six-tile subset of ~80 positions" (HT §9.3).
- "A global concurrent-power governor is required in firmware"; an unchecked protocol "would brown out the rail or trip PD negotiation"; "The compiler and the session runner both need a power-budget check against the negotiated USB-C PD contract" (HT §9.3 (1)).
- Governor state: `np_pbm_power_admit()` exists and is consulted before any socket is driven; "It refuses every load" (update 2026-09-23). Waits on OI-SESPWR-03; replacement owned by OI-FWHUB-09 (HT §9.3 (1)).
- "The budget check must be in watts against the negotiated PD contract, with per-tile drive as an input, not a tile-count threshold"; six tiles at full dual-channel drive is 6 × 25.0 W = 150 W, three times R-10's peak. NP-DRV-SHELL-002 SH2-DRC-02b should state the unit (HT §9.3).
- "the power envelope permits ~6 tiles ≈ 64 cm² of active area"; "The thermal risk is *local* (one tile at 42 °C)", owned by the per-tile NTC and Path B1 (NP-THERM-CFD-R1-001) (HT §9.3 (2)).
- "all 80 tiles can be lit simultaneously at ~1.5 % drive for ~30 W"; 20 minutes gives 7.2 J/cm², below the ≥10 J/cm² threshold: "*coverage*, not a therapeutic dose, and must never be presented as one" (HT §9.3 (4), Rev 7).
- **Contradiction:** §9 tables use 25 % duty "(R-4)" and 25.0 W full drive. R-4 no longer carries a duty cap (HT rev. history, Rev 25), and D-9 makes the 150 mA full drive unreachable (HT §11 OI-HEXTILE-25(a)).

### D. Decisions (HT §10: "None is locked; all are proposals for design review")

- **D-1** 91-site 5-ring centred-hexagonal lattice, 3.80 mm pitch, site 0 reserved, identical on every tile type. Reversible: "FPC artwork only, pre-tooling" (HT §10).
- **D-2** PD1 at the reserved centre site; PD2 co-located in XY on the scalp-facing layer. Reversible (HT §10).
- **D-3** On-module driver on every tile type, not only T1-C. Not reversible: sets the socket pinout and Hub PCB Rev C architecture. The alternative, 240 hub-side channels and ~1,280 power conductors, is not buildable (HT §10).
- **D-4** NOT ADOPTED (OI-HUB-C17c, principal, 2026-08-11): the AFE stays on the cluster controller; `PD1_K`/`PD2_K`/`NTC` at socket pins 13–15. §5.3 and §6 still read as if D-4 holds (HT §10; §11 OI-HEXTILE-15).
- **D-5** (Rev C) "19-position pogo interface, 2.00 mm pitch, two staggered rows, springs on socket. `VLED`/`PGND` = 3 + 3. 20 positions since P-6 (the principal, 2026-09-23; written in by `OI-MMSOCK-12`): pin 20 `ELEC_REC`, the T1-B's recording-only electrode, under the shared `ELEC_SHLD`, on both tiers (`REQ-UPG-03`)". Open: pad position (HT-DRC-22), clamp force (`OI-SHELL2-03` (b)). Rev B was "16 positions, single row, 4 + 4". "pin count is load-bearing and now tooling-blocking". Two rows are forced by 19 at 2.00 mm inside a 40 mm hex (HT §10).
- **D-6** VLED = 24 V; peak contact current "0.35 A/pin (~3× derating nominal, ~2× on loss of one contact)" at 3 VLED pins; linear drive overhead ≤7 %. Rev B said 0.26 A/pin, 4×, at 4 pins. Closed OI-SHELL2-01 against its 12 V estimate (HT §10).
- **D-7** Per-cluster I2C segments, UID-derived dynamic addressing, 18 segments (18 of 32 available), one mux tier (HT §10).
- **D-8** (Rev 4) One Class C policy bit; 18 high-side switches, one per cluster, as Class B availability gates in series. Resolved 2026-08-16; HUB-REQ-C05 binds (HT §10).
- **D-9** (Rev 13) Every CH_A/CH_B drive stage regulated to a fixed hardware reference (U3, `REQ-TDRV-01`) and gate-duty-limited in hardware (U4, `REQ-TDRV-02`): "bound output at ≤ 400 mW/cm² peak and ≤ 200 mW/cm² average per channel, and no firmware, register or stored value can move either". Rev 25: U4's form conflicts with the restated R-4 (it forbids CW and duty above 50 %) and is to be redesigned (OI-HEXTILE-30); U3 stands (HT §10).
- **D-10** (Rev 26, principal, 2026-09-29) "R-4's average term is the laser skin reference in full: Σ Ēᵢ / (200 × C_A(λᵢ)) ≤ 1 over the tile's channels, with no separate per-channel 200". "Margin: zero to the reference at every wavelength. The 42 °C scalp limit and the 62 °C junction throttle (R-9) are unchanged and independent. R-5 (600 mW/cm² aggregate peak) is unchanged." (HT §10).
- D-10 residuals: C_A unverified (OI-BIBPBM-01); counsel on RISK-03 not commissioned; the 400 peak is a hazard control at 1064 nm and "may not be raised or retired while `OI-BIBPBM-03` is open"; skin-type risk (OI-BIBPBM-04). Scalp only: the intranasal probe is outside R-4 "and still has no exposure ceiling" (OI-NASAL-02) (HT §10).
- **Rejected:** scaling the retired 20-pin pinout (sixteen of its twenty pins carry LED drive current; it is not today's 20-position socket); ZONE_ID resistor ladder; per-socket DG2788A gain switch; one PD pair per cluster (breaks per-tile J/cm² metering) (HT §10).
- **Deliberately not asserted (not specified):** intra-tile uniformity %, final emitter part numbers/V_f/flux, exact per-channel emitter counts, T1-B pod clearance and emitter count, bezel width (HT §10).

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

### Current contact count: 20

**Current: 20 contacts per socket** (DS §5.1.4; P-6, the principal, 2026-09-23, written in by `OI-MMSOCK-12`; DS §2 "≤8 × 20 (§5.1)"; HT rev 33). Every other number in the documents is one of the following:

| Number | What it is | Status | Source |
|---|---|---|---|
| 14 / 15 | Pinout conditional on D-4 (on-tile analogue front end) | Dead: D-4 was not adopted | NP-HW-HUB-001 §7.5.2, as reported in DS §5.1.1 |
| 16 | HT D-5 Rev 2/B single row, 4 + 4 power contacts | Superseded | DS rev history l.1939 ("D-5, 16-position pinout") |
| 16 positions | A hub cluster-tail connector size in DS Rev 1, not a socket count | Superseded | DS l.1473, l.342 ("18 does not fit the 16 positions Rev 1 provisioned") |
| 18 | DS Rev 1 / Rev A socket table | Superseded | DS l.674 ("This section replaces Rev 1's 18-contact table") |
| 19 | 3 + 3 power contacts, closed 2026-08-11 | Superseded by P-6 | DS l.842 ("Decision: 3+3, giving a 19-contact interface *(20 since P-6…)*"); HT D-5 Rev C |
| **20** | 19 plus `ELEC_REC` | **Current** | DS §5.1.4; HT §7.2; HT rev 33 |
| 12 | Conductors in one cluster tail, not a socket | Separate interface | DS §5.2 |
| 18 × 12-pin, 20 positions | Hub connectors, not a socket | Separate interface | DS l.1163, l.1480; HT §8.2.2 |
| 5 × 20-pin ZIF | NP-DRV-SHELL-001 hub scheme | Retired | DS l.1160 |

### Numbering hazard: two numbering schemes for the same pads

HT §7.2 numbers the 20 physical contacts 1–20. DS §5.1.4 numbers 16 signal **rows**, with a quantity column. The signals agree; the numbers do not.

| Signal | HT §7.2 contact | DS §5.1.4 row |
|---|---|---|
| VLED+ | 1–3 | 1 (×3) |
| PGND | 4–6 | 2 (×3) |
| DGND | 8 | 4 |
| SDA | 9 | 5 |
| PD1_K | 13 | 9 |
| NTC | 15 | 11 |
| AGND | 16 | 12 |
| ELEC | 17 | 13 |
| ELEC_SHLD | 18 | 14 |
| SEAT# | 19 | 15 |
| ELEC_REC | 20 | 16 |

"Contact 16" is therefore `AGND` in one document and `ELEC_REC` in the other. HT §7.2 is the one that names all 20 physical pads; using it as the footprint numbering is an **inference**, not a recorded decision. DS itself uses the HT number once ("pin 19" for `SEAT#`, DS l.1365).

### Array geometry, force and mating order

| Item | Value | Status | Source |
|---|---|---|---|
| Arrangement | Two staggered rows, 2.00 mm pitch | Specified | `REQ-SKT-01`, DS §5.1.6 |
| Row split | 9 + 10 at 19 contacts, about 18 mm span; split at 20 not specified | Open, chosen in CAD | DS l.914; SH2-DRC-05a, DS l.1869 |
| Position of the 20th pad | Not specified. Must fit inside the tile inradius, keep the mis-key asymmetry, and keep `SEAT#` at a mechanical extreme | Open | SH2-DRC-05a, DS l.1869 |
| Curved datum | R_m about 87 mm | Specified | CURV-1, DS §5.1.6 |
| Single-arc alternative | ρ = 16 mm gives zero height variation for 19 pads, but an arc further out lands "inside the per-tile perimeter gasket's ingress path" | ALT-SKT-A/B/C not adopted, ALT-SKT-D taken | DS l.1003–1013, §5.1.6a |
| Where the springs are | Spring pins on the socket, flat pads on the tile | Specified | HT §7.3; DS §5.1.6 |
| Contact force | 0.3–0.5 N per contact | Specified | SH2-DRC-08 |
| Wipe | ≥ 0.3 mm | Specified | SH2-DRC-08 |
| Mating cycles | ≥ 1,000 (DS) against ≥ 500 (HT) | Conflict, heading 7 row 25 | SH2-DRC-08; HT §7.1 |
| Working deflection range | Not specified | Open, `OI-SHELL2-12` | DS l.1918 |
| Mating order | Set by three spring-pin free heights on the socket, not by pad length; the former group 2 is retired into group 3 | Decided 2026-12-09 | DS l.355; HT rev 37 |
| Free heights in mm | Not specified: "the height gaps wait on OI-SHELL2-12 (OI-HEXTILE-28)" | Open | DS l.355 |
| Total force, 6-tile plate | 36.0–60.0 N at 20 contacts (34.2–57.0 N at 19) | Derived; plate acceptance open for ME and HFE | DS §5.1.5, §5.1.6; `OI-SHELL2-03` (b); `OI-EEGNET-20` |
| Tiles per cluster | ≤ 7; an 8th raises plate deflection ×3.07 | Specified | DS l.397 |
| Catalogue constraint | Spring-pin blocks this size "are supplied as **rectangular grids**"; asked about arc fields only. Whether a staggered two-row block is stock is not stated | Open | `OI-SHELL2-14`, DS l.1920 |

### Tile-to-controller signals

| Item | Value | Source |
|---|---|---|
| Sockets per controller | ≤ 8 scanned | DS l.437 |
| Controller parts named | STM32G071 UFQFPN32, PCA9548A I2C mux, 16:1 photodiode current mux, one shared switched-gain TIA | DS l.1969 |
| Electrode mux | Two inputs per socket, up to 16. `ELEC_REC` has no tES path and goes to an ADS1299 input only | DS §3.5 |
| `SEAT#` on the tile | Tied to PGND through 1 kΩ | HT §7.3 |
| Seat gate | The cluster 24 V load switch and the tES record/stim selector conduct only when every socket position reads `SEAT#` asserted; unpopulated positions are tied asserted | `REQ-SKT-02`, DS §6.1; SH2-DRC-29 |
| Seat gate logic | 8-input NOR (74HC4078 class) into a 3-input AND with `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]`; pull-up values are bound by derivation | DS §6.2; `REQ-SKT-03`; parts and placement open, `OI-SHELL2-15` |
| Why the gate exists | An open socket has VLED+ (24 V) beside PGND at 2.00 mm pitch | DS l.1351 |

### G. What superseded a contact count or tile dimension (HT revision history)

- Socket contacts: 16 (Rev B) → 19 (Rev C) (HT §10 D-5) → **20** (P-6, OI-MMSOCK-12; HT rev. history, Rev 33, 2026-12-11). Rev 33: pin 20 `ELEC_REC` under shared `ELEC_SHLD`; `SEAT#` stays pin 19; pin 17 scoped by P-1; `ELEC_REC` joins mating group 3; contact force 6.0–10.0 N per module; both tiers.
- Rev 37 (2026-12-09): §7.3 mating order set by spring-pin free heights, not pad length; group 2 retired into 3 (HT rev. history).
- No row changes a tile outline dimension. The table starts at Rev 27: "Revisions before the first row below were not recorded in a table" (HT rev. history).
- Bezel height 1.0 mm (NP-THERM-BEZEL-001); lateral width is OI-01. The universal hex-tile mould gains a standard rigidizer cavity (§6.3) (HT §13).
- **Contradiction:** §13 still says NP-DRV-SHELL-002 "12/16 provisioned vs 18"; HT-DRC-20 and OI-14 record that as closed (HT §13, §12, §11).
- Lattice source: `scripts/sync-socket-map.ts` → `hardware/np_socket_map_v1.json`; cluster map: `docs/diagrams/np_hextile_cluster_map.svg` (HT §13).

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

### Seal and blanking plug (NP-DRV-SHELL-002)

| Item | Value | Status | Source |
|---|---|---|---|
| Socket ingress | IPX4 held at the contact array after 10 swap cycles | Requirement, not qualified | SH2-DRC-11, DS l.1877 |
| Seal type | Compression array under a co-moulded LSR land | Named; "the contact array is a new ingress path to qualify" | DS l.1819, citing NP-HELMET-GEOM-001 §3.1 |
| Gasket and retention groove | Must both fit in the bezel width, which is not specified | Open, `OI-HEXTILE-01` | TH F-TH-06, F-TH-07 |
| Blanking plug, electrical | A small rigid PCB insert with two flat pads at a tile's `SEAT#` and `PGND` positions, joined through 1 kΩ, hard gold ≥ 0.8 µm over nickel, overmoulded into the PC/LSR plug | Decided 2026-12-09 (NP-ART-001 A26) | DS §6.2, l.1450 |
| Blanking plug, mating order | Inherited from the socket pin heights | Decided | DS rev 13, §6.2 |
| Blanking plug, body | Constraints only: the same seal and retention as a live module, marks the socket inactive, cleanable. Lead recommendation: overmoulded PC core, LSR seal face, opaque, on the identical hex footprint | Recommendation, not a part | NP-ART-001 A26, reporting NP-HELMET-GEOM-001 §3.1 |
| Blanking plug, specification | None: "a specification for the plug and its insert (none exists, `NP-ART-001` A26)" | Missing | `OI-SHELL2-15` (5), DS l.1921 |
| Blanking plug, EMF | Cancellation calibration depends on configuration, blanking plugs included | Requirement | REQ-EMI-11, DS l.1732 |

### 1. The four items asked about: all exist in TH

| Item | Where | What it says |
|---|---|---|
| F-TH-06 | TH §2 | Co-moulded perimeter gasket. "Shore 40–50 A UV-stable medical-grade silicone (ISO 10993-5), D-section, continuous around the full hex perimeter, compressed ~20 % when seated. No user re-sealing action. Must hold IPX4 after ≥ 10 swap cycles per tile. Section dimensions TBD pending the bezel decision — the gasket and the bezel compete for the same perimeter band." RISK-16, RISK-19. **BLOCKED** |
| F-TH-07 | TH §2 | Gasket retention groove. "0.5 mm undercut around the hex perimeter accepting the gasket D-section heel; silicone primer applied to the groove before co-moulding. Mechanical retention plus chemical bond against delamination". RISK-19. Not marked BLOCKED |
| F-TH-09a | TH §2 | Bezel height, a sacrificial land proud of the emitting face: "`h_b` = 1.0 mm". Source tolerance quoted from NP-HELMET-GEOM-001 §2: "+1.0 ± 0.2 mm". Module-face ceiling "~45.5 °C" (NP-THERM-BEZEL-001 §4.5). "BEZEL-1a (comfort/fit, 0.6 mm fallback) is still open and can move the value." BEZEL-1b (pod seats at 80–120 g with the offset) also open. Not marked BLOCKED |
| THEX-MDR-08 | TH §4 | "F-TH-06 gasket section, F-TH-07 groove and the PDMS window edge bead jointly fit the F-TH-09b perimeter band, and the F-TH-06 compressed gasket height is consistent with the F-TH-09a 1.0 mm land". Status: "Open — BLOCKED, OI-HEXTILE-01 (width)" |

TH internal tension: F-TH-07 has no BLOCKED mark, but THEX-MDR-08 and OI-THEX-02 make it share the undecided F-TH-09b band.

### 2. Scope and universal-tile rules

- In scope: moulded thermoplastic body of the 40 mm hex tile, co-moulded gasket, every mould feature; "One tool, all tile types" (TH §1.1).
- Out of scope: tile FPC, emitters, population (HT); socket, contact array, L1 laminate (DS); clamp plate and actuator (NP-HEX-ZM-001 §5.4a, MECH-2); PDMS window bonding process (NP-FAI-001 §4) (TH §1.1).
- "This specification must not reintroduce a variant. Every T1-A / T1-B / T1-C / T2-D difference is an FPC and element-population difference on an identical moulded body." (TH banner, l.40-43)
- Moulds 1 (was 5 + 1); colours 1 (was 5); service inventory 1 body with N populations (TH §6).

### 3. Other TH §2 mandatory features

| ID | Content |
|---|---|
| F-TH-01 orientation key | Asymmetric feature on the insertion face; prevents seating "in any of the six rotations but one"; engages before the pad array contacts the socket; identical on every type; tactile. RISK-12. No dimensions |
| F-TH-02 pad-array pocket | Back-face recess and datum for the **19-contact** array in **two staggered rows**: "a 19-contact single row spans 38 mm and does not fit a 40 mm hex at 2.00 mm pitch" (REQ-SKT-01). `SEAT#` at a mechanical extreme so it asserts last. Count disagrees with B heading 3, see section 9 |
| F-TH-03 spring-plunger landing | Clamp plate's per-module plunger bears here; load goes into the tile body, not the pad array, window or a formed bend; plate carries no conductors |
| F-TH-04 PD1 baffle wall | Internal moulded wall, height ≥ LED stack + 0.3 mm; aperture aligned to PD1's field of view; "Omission invalidates the dose-metering claim". LED stack height not specified |
| F-TH-05 PD2 aperture | Circular, in the scalp-facing window; 15° inward funnel entry; free of flash and burr (Ra ≤ 1.6 µm interior); co-located in XY with PD1 "on the emitting face". "Position and diameter TBD — OI-RISK3-02". **BLOCKED** |
| F-TH-08 NTC pocket | Per-tile thermistor driving the 62 °C junction hardware throttle, **plus** a scalp-facing NTC co-located with PD2. "Two thermal sensing locations, not one" |
| F-TH-09a, more | Air-gap decoupler between the 62 °C junction and the 42 °C scalp, and the impact land. Same land on every type; thermal job only on T1-A/C and T2-D. T1-B's spring electrode protrudes past the land plane "through its own bezel-free aperture" |
| F-TH-09b bezel lateral width | "No derived value exists." HT §3 assumes 2.5 mm "from an NP-HEX-ZM-001 §3.1 column header, and every §4.3 irradiance figure rests on it". Must hold F-TH-06 and F-TH-07. Owner OI-HEXTILE-01. **BLOCKED** |

Retired predecessor features (TH §1.2), do not reuse:
- F-01 D-section key, F-02 numeral, F-03 braille, F-SM-03 wider key: retired.
- F-04 PD2 aperture (1.2 mm, 15° funnel, X=33.0 / Y=39.0 mm on a 66 × 78 mm array): position void, now F-TH-05.
- F-05 gasket (Shore 40–50 A, 2.5 × 2.0 mm, 20 % compression): now F-TH-06, "re-dimensioned to the hex perimeter".
- F-06 groove (0.5 mm undercut + primer): now F-TH-07, "unchanged in principle". F-07 baffle: now F-TH-04.
- F-08 eject lever (≥3:1, ≤1 N at the tip): retired; replaced by one over-centre clamp per 3–7 tiles with per-module spring plungers. Clamp plate load 34.2–57.0 N, with no equivalent user-force figure (RISK-22 / OI-SHELL2-03(b)).

### 4. Materials (TH §3)

- Body: PC/ABS alloy or equivalent, UL94-V0, single colour across all types.
- Gasket: as F-TH-06. Primer: Dow Corning 1200 or equivalent, on the F-TH-07 groove.
- Window: PDMS bonded to polyimide via 75 nm SiO₂ interlayer + O₂ plasma; qualification NP-FAI-001 §4 (FAI-TC02 BLOCKING), IEC 60068-2-14. Thickness not specified.
- Socket rim: Ra ≤ 1.6 µm on gasket mating surfaces; whether moulded CFRP achieves it is RISK-20, open since 2026-05-06, ~80 rims.

### 5. Mould design review, FAI and gates

THEX-MDR items (TH §4), all twelve Open:
- 01 one tool, no type-specific cavity, insert or colour. 02 key engages before pad contact, tactile in situ.
- 03 two staggered rows fit inside the tile inradius with ±0.4 mm blind-mate tolerance across a 6-tile cluster (cross-check SH2-DRC-05a).
- 04 plunger load path. 05 baffle height ≥ LED stack + 0.3 mm, and its footprint does not push emitter count below the dose requirement (OI-HEXTILE-01, -04).
- 06 opaque-tape test: PD1 reads < 1 % of the normal LED-on signal (first article). 07 PD2 position, BLOCKED OI-RISK3-02. 08 see section 1.
- 09 gasket perimeter length against per-tile seam-length budget, BLOCKED OI-THEX-03. 10 both NTC locations present.
- 11 draft, gate and ejector positions do not intersect the baffle, aperture or groove.
- 12 steel-cut approval: 01–11 closed and GATE-1 and GATE-2 both PASS, BLOCKED.

FAI (TH §5): no FAI checklist can yet be issued (NP-ART-001 §3.2, NP-FAI-HEXTILE-001). PDMS–PI bond: FAI-M01…M03 + FAI-TC01…TC06, FAI-TC02 BLOCKING, never run. Post-service ingress: FAI-IPX-01…05, FAI-IPX-02 BLOCKING, FAI-IPX-05 gated on OI-THEX-03.
Hold: sign-off required before mould design commences; programme gate NP-COORD-001 G2 (TH header).

### 6. TH open items (TH §7)

- OI-THEX-01: GATE-1 (curvature-scan bench validates Δκ ≈ 0.0039 across the 5th–95th percentile head map) and GATE-2 (PBM coupling at the temporal worst case) must pass; blocks steel cut. "a NO-GO changes the part, not the tooling".
- OI-THEX-02: dimension F-TH-09b once OI-HEXTILE-01 derives the width, jointly with the F-TH-06 section and F-TH-07 groove; "engineering work, not a propagation".
- OI-THEX-03: per-tile seam-length budget; "~30 seals in series carry one IPX4 claim and no budget exists".
- OI-THEX-04: re-derive PD2 aperture position and diameter. OI-THEX-05: key tactile in situ, no HFE evidence. OI-THEX-06: supplier category in NP-PROC-SUP-001.

**Not specified in TH:** blanking plug, tile stack height or total thickness, wall thickness, window thickness, corner radii, module cap radius, body tolerances, draft angle, shrink allowance, gate and ejector locations, gasket section, PD2 aperture diameter, LED stack height, rigidizer cavity.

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

### B. Hazard limits and who owns the cut (HT §8.4.1 table)

| Hazard | Response as written | Class |
|---|---|---|
| Scalp >42 °C / junction >62 °C, one tile | on-module NTC throttle, duty → 0 | B |
| Part-seated tile, dose mis-read | PD1/PD2 ratio and `SEAT#` | B |
| Charge density >40 µC/cm² | own `NP_SAFETY_EN_*` bit | C |
| Stale enable mask | fault entry clears all bits | C |
| Heartbeat loss | <50 ms all-stimulation cutoff | C |
| Cardiac (cVNS) | dedicated <100 ms path | C |

### 7. PM values (key path `constants[name=…].value`)

PM `_note`: "Every value is PROVISIONAL or a PLACEHOLDER: none is measured, and none may be quoted as a derived figure".

| Name | Value | Basis |
|---|---|---|
| TILE_W_660_808NM | 25.0 W | T1-A, 45+45 at 150 mA, 2.10 V + 1.60 V, 100 % intensity (OI-HEXTILE-02, -20) |
| TILE_W_1064NM | 6.3 W | 1064 only on T1-C, 1.40 V, 150 mA |
| TILE_W_660_808_1064NM | 22.95 W | T1-C 30/30/30, 150 mA |
| AVAILABLE_W | 40.0 W | R-10 peak 45–50 W less overhead |
| OVERHEAD_W_MIN / _MAX | 6.0 / 8.0 W | 48 W mid-envelope − 8 = AVAILABLE_W |
| THERMAL_BUDGET_W | 28.0 W | conservative interim ceiling; governor applies min(electrical, thermal) (OI-PWRSRC-12) |
| FACE_LIMIT_C | 42.0 degC | status external-limit: "IEC 60601-1 applied-part limit, hardware-enforced: NP-DT-001 DI-SAFE-08 / DI-SAFE-13" |
| T_AMBIENT_NOMINAL_C | 25.0 degC | PBM full dose ≤ +35 °C, derate +35→+43 (NP-ENV-OPRANGE-001) |
| TAU_FACE_LOW / _HIGH | 35.0 / 45.0 min | face time constant |
| R_CAVITY_CONSERVATIVE | 0.41 degC/W | 0.41 m²K/W over ~0.1 m²; not the 0.335 post-Layer-4 path (OI-THCOOL-21) |
| R_CAVITY_OPTIMISTIC | 0.23 degC/W | |
| CALIB_FACE_RISE_C | 5.7 degC | one T1-std tile, 25 °C → face 30.7 °C |
| CALIB_TILE_W | 6.25 W | 100 % intensity, 25 % duty, both channels (HT §9.2) |
| CEM43_REVIEW_LINE / _CONCERN_LINE | 2.0 / 40.0 | placeholders, "LITERATURE VALUE, NOT A PROJECT FIGURE"; no gate may act on them (OI-PWRSRC-02) |

One 660/808 tile at full power (25.0 W) is under the 28.0 W thermal ceiling and two (50.0 W) exceed both ceilings (inference).

### 8. HV values (key path `constants[name=…].value`)

- PBM_FULL_SCALE_660_MW_CM2 **403.0**: peak at register 255, T1-A, 45 emitters × 95 mW over 10.61 cm² at 150 mA; "A DESIGN TARGET" (UC-064, HT §4.3.1). PBM_FULL_SCALE_808_MW_CM2 **403.0**.
- PBM_FULL_SCALE_1064_MW_CM2 **28.0**: T1-C CH_C (HT §4.3.2, OI-HEXTILE-21).
- Off the tile: TES_PAD_AREA_CM2 25.0 (its note puts T1 tDCS and BES/tACS on pads outside the lattice, OI-MMSOCK-11); TDCS_DRIVEN_PAIRS 1; HD_TDCS_ELECTRODE_AREA_CM2 0.0962; CLINICAL_TACS_MAX_CHANNELS 21; INTRANASAL_FULL_SCALE_MW_CM2 100.0.
- HV has no tile dimension and no T1-B electrode area. A socket map `hardware/np_socket_map_v<N>.json` pairs with each profile version (HV note).

## 6. FPC and rigidizer stack-up

### Specified

| Item | Value | Source |
|---|---|---|
| Rigidizer outline | 22 × 14 mm; half-diagonal 13.0 mm against the 20.0 mm tile inradius, "7 mm of margin on every side" | HT §6.3 |
| Rigidizer PCB | FR4, 2-layer | HT §6.4 |
| Rigidizer position | On the reverse (shell-facing) face of the tile FPC, opposite the emitters | HT §6.3 |
| Rigidizer cavity | A standard feature of the universal mould, because every type carries a driver (D-3) | HT §6.3 |
| Contact plating | Hard gold ≥ 0.8 µm over nickel, both sides of the socket interface | HT §7.1, l.870 |
| Design load for the FPC | 24 V, 1.04 A per tile | `OI-HEXTILE-12`, HT §11 |
| Window bond | PDMS with a 75 nm SiO₂ interlayer and O₂ plasma, inherited from NP-HW-FPC-001 Rev 5 §7; 200-cycle IEC 60068-2-14 qualification still BLOCKING | `OI-HEXTILE-12`; HT-DRC-16 |

### Carried by the retired design only (do not treat as current)

HT §6.3 gives "22 × 14 × 0.8 mm FR4 rigidizer in a 24 × 16 × 3.5 mm cavity" as the **retired** design (NP-TOOL-ZM-SM-001 Rev 1 §4). HT carries the 22 × 14 outline forward. It does not restate the 0.8 mm thickness or the 3.5 mm cavity depth for the hex tile, so both are **not specified** for it. Reusing them is an inference.

### Not specified (`OI-HEXTILE-12`, blocks FPC artwork release)

- FPC layer count, base film and thickness, adhesive, coverlay, total thickness: not specified.
- FPC copper weight, trace width and trace spacing: not specified (named open in `OI-HEXTILE-12`).
- Bend radius, stiffener positions, solder-mask and surface finish away from the contact pads: not specified.
- Rigidizer thickness, copper weight, thermal vias, and maximum component height on the shell-facing side: not specified.
- How the rigidizer joins the FPC (rigid-flex lamination, soldered castellation or connector): not specified.
- How the 20 contact pads reach the rigidizer, and which board carries them: not specified in HT §6.3.

### F. Design-rule checklist for board and CAD (HT §12, HT-DRC-NN)

- **Marked met:** 01 91-site lattice, ≥1.0 mm boundary clearance (1.21 mm at 3.80 mm pitch) · 02 by construction, 403 mW/cm² at 150 mA, conditional on OI-02 (403 is above the 400 cap, see OI-25) · 03 T1-C aggregate 566 vs ≤600 mW/cm² · 04 120–180 mA L70 window (150 mA peak, ~75 mA CW) · 07 rigidizer 13.0 mm half-diagonal vs 20.0 mm inradius (HT §12).
- **Marked met:** 08 contact current 0.35 A nominal / 0.52 A degraded vs ≥1.0 A rating, ≤50 % of rating · 09 20 positions cover all tile types · 10 mating sequence (§7.3) · 15 per-tile dose metering · 17 18 clusters · 18 18 of 32 I2C segments, 56 % · 20 (2026-08-18) peers read 18; 20 connector positions bound a re-cut · 21 CONTIG-1 · 23 pinout matches NP-DRV-SHELL-002 §5.1.4, both total 20 (HT §12).
- **Met with a residual:** 11 I2C collision, by UID, but open since Rev 24 on OI-HUB-C15 · 13 enable architecture, MCU package unselected (OI-HUB-C20), needs Hub PCB Rev 4 (OI-10 says Rev C) (HT §12).
- **Open:** 05 36 J/cm² in 21 min · 06 uniformity · 12 3.3 V logic ≤1 W across 80 modules, bench · 14 concurrent-power ceiling checked before signing · 19 safety-MCU GPIO ~23 I/O, package selection · 16 inherited, BLOCKING: PDMS bond + 200 cycles (HT §12).
- **22 OPEN, CAD:** 20-contact pad array in two staggered rows inside the 20.0 mm tile inradius; mis-key asymmetry; `SEAT#` at the extreme of the last-seating row; row split (10 + 10 or 9 + 11); pin 20 location. A centred 10 + 10 is symmetric under 180° rotation (HT §12).

## 7. Contradictions

"State" says whether the documents already settle it. **Settled** means one side is recorded as current and the other is stale text. **Open** means no ruling exists, so a designer must not pick a side.

### 7.1 Electrical

| # | One side | Other side | State |
|---|---|---|---|
| 1 | Photodiode front end on the tile: U2 "Transimpedance amplifier, dual", "fixed gain per fitted PD (D-4)" (HT §6.2), and HT §5.3 | Front end on the cluster controller: "OI-HUB-C17c resolved against D-4" (DS §3.3a) | **Settled** for the controller. HT §5.3 and §6 "still read as though D-4 holds" (`OI-HEXTILE-15`, open). Do not place U2 |
| 2 | RT1 "on-module; read by U1 ADC" (HT §6.2) | NTC goes to socket contact 15 and the cluster controller (HT §7.2); "U1 has no temperature input" (HT head notes, l.85) | **Open**, `OI-FWTILE-01`. As drawn, the local throttle R-9 needs "is unbuildable" (HT l.86). This is a safety function |
| 3 | U1 is "ATtiny426/427-class, SOIC-8/SOT-23-8" (HT §6.2) | "the firmware needs 8–15 I/O, i.e. a 20-pin-class part" (same row, Rev 24 note) | **Open**, `OI-FWTILE-03` |
| 4 | One FET, one sense resistor and one U3 per **channel** (HT §6.2, `REQ-TDRV-01`) | Shorter strings double "the parallel strings and sense resistors", i.e. one per **string** (HT §8.1, §8.1.1) | **Open**, `OI-HEXTILE-27`: "The two readings are different circuits." T1-A has 4 CH_A and 3 CH_B strings |
| 5 | U4 holds conduction to ≤ 50 % over any window ≥ 250 ms (`REQ-TDRV-02`) | The ceiling bounds the average, not the duty, and a protocol's duty and mode are delivered as authored (R-4, HT §2; CD l.419) | **Open**, `OI-HEXTILE-30`: CW protocols and every duty above 50 % "are undeliverable in hardware". Redesign U4 |
| 6 | `OI-HEXTILE-24` (d) still asks for U4 at "≤ 50 %" gate duty | `OI-HEXTILE-30` replaces that bound | **Open** together; work from -30 |
| 7 | U4's replacement bound is written as 200 mW/cm² average (`OI-HEXTILE-30`, HT §11) | The average term is Σ Ēᵢ / (200 × C_A(λᵢ)) ≤ 1, ≈ 329 at 808 nm and ≈ 364 at 830 nm for one channel alone (D-10; PD l.1089; CD l.429) | **Open.** A flat 200 is stricter, not unsafe (inference). It does not bound the weighted sum over two channels (inference) |
| 8 | Full drive is 150 mA, giving 403 mW/cm² per channel (HT §4.3.1; `hw-v1.json`) | Peak ceiling 400 mW/cm² (R-4) | **Settled** by D-9: 150 mA full drive "is at a point that is no longer reachable" (`OI-HEXTILE-25` (a)). `I_cap` will be below 150 mA; its value is open (`OI-HEXTILE-24` (a)) |
| 9 | T1-A peak 25.0 W with both channels at full drive (HT §8.1), i.e. "806 mW/cm²" | R-5, "Three-channel aggregate ceiling 600 mW/cm²" (HT §2) | **Open**, `OI-HEXTILE-20`: does R-5 bind two channels? It sizes the VLED contacts and copper |
| 10 | HT §9.2 tables use "25 % duty (R-4)" and 6.25 W per tile | R-4 has no duty cap since Rev 25 | **Settled**: the tables are stale. HT head notes give real draw as 1.3–20.0 W per tile (l.318) |
| 11 | "The tile clamps duty to 25 % in every mode" (CD l.418, as quoted in l.419) | "A PBM ceiling refuses a protocol and never reshapes it" (CD l.419) | **Settled** for refusal. Removing the clamps from code and documents is `OI-HEXTILE-31`, open |
| 12 | `SAFE_EN[n]` active-high (HT §7.4) | "LOW = stimulation enabled" (`np_safety_config.h:7-8`, quoted in HT §7.4) | **Settled**: "two nets joined by an inverting buffer" (`OI-CONV-01` closed 2026-09-25, CD l.388). The schematic must show that buffer |
| 13 | HT §8.2 and DS l.1564 name the i.MX RT1062 as I2C master (LPI2C1–4) | The main processor is the STM32N657 (CLAUDE.md §4.1) | **Settled** for the STM32N657. The four-bus I2C tree has not been re-derived for it in HT or DS (inference) |

### 7.2 Optical and photodiode

| # | One side | Other side | State |
|---|---|---|---|
| 14 | G12180-010A is fitted to every tile because "InGaAs is broadband (600–1700 nm)" (HT §5.1) | "The part's published range is **0.9–1.7 µm**" (`OI-HEXTILE-26`), so it may not see 660 or 808 nm | **Open**, `OI-HEXTILE-26`. If confirmed, T1-A has no dose sensor |
| 15 | Same part as an SMD ceramic package, 5.0 × 5.0 mm (NP-PROC-FPC-1064-001 §4.2, quoted in HT l.222) | "metal TO-18, φ1.0 mm" (HT l.222, `OI-HEXTILE-26`) | **Open.** The 1.6 mm annular-ring pad (HT §5.1) needs re-checking |
| 16 | `OI-HEXTILE-26` blocks "PD selection for every tile; GATE-2 bench; `NP-FAI-HEXFPC-001`" (HT §11) | It blocks "PD selection, the hex-tile FPC artwork and GATE-2" (PD l.916) | **Open** wording. Treat FPC artwork as blocked (inference, the cautious reading) |
| 17 | Lattice pitch 3.80 mm (HT §4.1) | Square packages clear only at ≤ 3.29 mm; most of the shortlist is 3.45–3.85 mm square and needs ≥ 4.21 to ≥ 4.45 mm, above the 4.04 mm ceiling for the larger two (`OI-HEXTILE-22`). The 660 nm GH CSSRM5.24 fits at 3.0 mm (HT l.538), but at 45 sites it gives ~663 mW/cm² at its rated minimum current, so `I_cap` "has no legal value for this part at this site count" (`OI-HEXTILE-29`) | **Open**, tied to `OI-HEXTILE-02` |
| 18 | CH_C gives 28 mW/cm² at 30 sites (HT §4.3.2) | The 1064 nm flagship protocol asks for 0.25 W/cm² CW, "**9× above** what the tile delivers" (`OI-HEXTILE-21`) | **Open.** "This is an emitter-efficiency wall, not a budget or layout shortfall" |
| 19 | §4 irradiance uses a 2.5 mm bezel width | That figure "has no derivation" (`OI-HEXTILE-01`). At 1.0 mm the area becomes 12.51 cm², +17.9 % | **Open.** All HT §4 irradiance figures depend on it |

### 7.3 Socket and contacts

| # | One side | Other side | State |
|---|---|---|---|
| 20 | Contact counts 14, 15, 16, 18 and 19 | 20 (DS §5.1.4; HT §7.2; P-6) | **Settled** at 20. History in heading 3 |
| 21 | HT §7.2 numbers `ELEC` 17, `ELEC_SHLD` 18, `SEAT#` 19, `ELEC_REC` 20 | DS §5.1.4 numbers them 13, 14, 15, 16 | **Open**: numbering clash, no ruling found. Same signals. Fix one scheme before schematic capture |
| 22 | `OI-HEXTILE-11` puts the EEG signal path at "pin 13" (HT §11) | HT's own §7.2 has `PD1_K` at 13 and `ELEC` at 17; its "Rev 2" column shows `ELEC` was pin 13 then | **Settled** by §7.2; the item's text is stale. The qualification must test `ELEC` and, by inference, `ELEC_REC` |
| 23 | Mating order by pad length (HT head notes, "§7.3's pad-length stagger") | Order set by "spring-pin height in Z"; pad length "orders nothing at a compression contact" (DS l.1040; HT §7.3; `OI-HEXTILE-28`) | **Settled** for pin height, 2026-12-09. Heights open |
| 24 | Cluster-tail connector count "12/16 provisioned vs 18" (HT §13) | 18 populated, 20 provisioned (`OI-HEXTILE-14` closed 2026-08-16; DS §7.1) | **Settled** at 18 / 20. HT §13 is stale |
| 25 | Mating cycles ≥ 500 (HT §7.1) | Mating cycles ≥ 1,000 (SH2-DRC-08) | **Open**, no ruling found. A part rated for 1,000 meets both (inference) |
| 26 | The tile mould's pad pocket is the "recess and datum for the 19-contact array" (TH F-TH-02) | 20 contacts (HT §7.2; DS §5.1.4) | **Settled** at 20; TH is stale. Do not cut CAD from F-TH-02 as written |
| 27 | "**Two thermal sensing locations, not one**": a junction NTC and a scalp-facing NTC beside PD2 (TH F-TH-08, THEX-MDR-10) | One thermistor, RT1 (HT §6.2), and one `NTC` contact, 15 (HT §7.2) | **Open**; no open item found. The second sensor has a pocket, but no part and no contact. It concerns the 42 °C scalp limit |

## 8. Open items

Keys as in the brief. "No entry" means a grep for the ID (full and shortened forms) found nothing.
"(inference)" marks a schematic/layout/CAD/tooling mapping the source does not state in those words.

### Summary

| Item | PD | CD | HT §11 | Net status |
|---|---|---|---|---|
| OI-HEXTILE-01 bezel lateral width | No row of its own; cited l.1360, l.1364 | No closure entry; cited l.1299 | Open, l.1541 | Open |
| OI-HEXTILE-02 emitter selection | No row of its own; discussed l.241, 381, 438, 522, 529, 567, 672, 1112, 1262, 1360 | No closure entry; l.205, 211, 223, 253, 261, 271, 296, 297, 361, 411, 414, 418 | Open, l.1542 | Open, nothing selected |
| OI-HEXTILE-05 T1-B pod body diameter | No row of its own; cited l.897, l.902 | No entry of its own; cited l.261 | Open, l.1545 | Open |
| OI-HEXTILE-11 pogo contact qualification | No entry | No entry | Open, l.1558 | Open, in HT only |
| OI-HEXTILE-12 FPC stack-up | No entry by ID; related row l.913 | Cited l.261 only | Open, BLOCKING, l.1559 | Open |
| OI-HEXTILE-28 mating-order height gaps | No entry | NARROWED 2026-12-09, l.1265; raised l.406 | NARROWED 2026-12-09, l.1566 | Narrowed, no value set |
| GATE-1 curvature-scan bench | No row of its own; cited l.911 | No entry | Not mentioned in HT | Not passed (TH l.134) |
| GATE-2 PBM coupling bench | No row of its own; cited l.916 | No entry | Header l.23; no §11 row | Not passed (TH l.134) |

### OI-HEXTILE-01: bezel lateral width
- **Status:** re-scoped at HT Rev 16, 2026-09-26 (HT l.182). The directed 1.0 mm is the bezel **height**. The lateral width is 2.5 mm, "the working assumption" (HT §3 l.497), with no derivation (UC-022, UC l.123).
- **Blocks:** "FPC artwork; **all §4 irradiance figures**; `NP-TOOL-HEXTILE-001` F-TH-09b, F-TH-06" (HT l.1541). So layout; also tile CAD and mould tooling (inference). TH: F-TH-09b "No derived value exists" (l.99); THEX-MDR-05 open (l.127); THEX-MDR-08 "Open — BLOCKED" (l.130); OI-THEX-02 (l.169).
- **Blocks, per PD:** replacement part numbers, l.1360; gasket section, l.1364 (the gasket, the F-TH-07 groove and the window bead share the bezel band).
- **Closes when:** a derivation fits the co-moulded gasket, retention groove and PDMS window edge bead in the band, and states the effect on A_a, §4.3 irradiance, the §4.1 pitch ceiling, OI-HEXTILE-22 and the §4.4 seam (HT l.1541).

### OI-HEXTILE-02: 660–670 nm and 808–830 nm emitters
- **Status:** "**Nothing is selected.** `OI-HEXTILE-02` stays open." (PD l.672). CD: "NO DESIGN DECISION WAS TAKEN" (l.205, 2026-08-16); "No emitter was selected" (l.296, 2026-09-21); still open 2026-09-28 (l.414). UC-023 `UNMEASURED` (UC l.124).
- **Waits on:** OI-LED-W1, the NIR wavelength decision (HT l.1542); OI-HEXTILE-22, lattice fit (PD l.523, CD l.297); OI-HEXTILE-29, for CH_A (PD l.567, CD l.411).
- **Blocks:** "FPC artwork; emitter procurement; §4.3 validity; `NP-FAI-HEXFPC-001`; `OI-HUB-C08` term U" (HT l.1542). So layout; also the LED string part of the schematic, because the series count N changes with the part's V_f (inference). PD adds the contact count of OI-HEXTILE-20 (l.438), governor constants (l.1262) and replacement part numbers (l.1360). HT-DRC-02's pass is "conditional on OI-HEXTILE-02" (HT l.1581).
- **Candidates, none chosen (HT l.1542):**
  - SST-06/SST-10-IRD-810: 2.82 V at 150 mA, N = 8. No L70; bin 800–830 nm goes below 808 nm; does not fit the §4.1 lattice.
  - GH CSSRM5.24: 1.78 V, N = 13, not 11. Centroid 646–666 nm against 660–670 nm; no L70; the 660 nm primary cannot reach R-4 at 45 sites inside its rated range (OI-HEXTILE-29).
  - SFH 4718A: 1.41 V, N = 16, not 14.
  - L1IZ-0850: 2.62–2.87 V, N = 9 or 8; its trace fails the self-check.
  - GH DASPA2.24 was dropped as lead (CD l.414).
- **Closes when:** the three waits clear and a part is chosen. Still to show: L70, the §8.1.1 string rule at the part's V_f bins, the channel-matching ratio, and the 3–10 mA bench characterisation with Luminus's written confirmation (PD, about l.668–672).

### OI-HEXTILE-05: T1-B spring-electrode pod body diameter
- **Status:** open. The diameter is "not specified anywhere in the current document set" (HT l.680); electrode positions are open with it (HT l.685).
- **Blocks:** "T1-B layout (deferred to Rev 2)" (HT l.1545): the depopulated ring count (§4.5) and the T1-B emitter count. Also T1-B tile CAD (inference). Also OI-MMSOCK-10, the tACS socket target (PD l.902), and NP-FAI-HEXFPC-001 (CD l.261).
- **Scope change:** OI-MMSOCK-01, decided 2026-09-23 (PD l.897). No T1-B pod can carry the tDCS protocols; T1-B stimulates only for tACS, where a pod fits.
- **Closes when:** a pod body diameter is specified. The row gives no further closure text.

### OI-HEXTILE-11: pogo contact qualification
- **Status:** open (HT l.1558). PD: no entry. CD: no entry.
- **Requirement:** "≤50 mΩ over ≥500 cycles **in the EEG signal path** (pin 13). Contact noise in a µV recording chain is not covered by the resistance spec alone".
- **Blocks:** "T1-B EEG performance; FAI" (HT l.1558). Not schematic, layout or tooling by the row's text; it does bear on the contact part choice (inference).
- **Closes when:** the qualification is done. The row gives no further closure text.

### OI-HEXTILE-12: FPC stack-up
- **Status:** open, BLOCKING (HT l.1559; HT-DRC-16, l.1602). PD: no entry by ID. PD l.913 is an open unticked row for the same qualification: "PDMS CAT-C supplier selection + 200-cycle IEC 60068-2-14 thermal cycling qualification (RISK-04 BLOCKING)".
- **Covers:** stack-up, trace width/spacing and copper weight "for a 24 V / 1.04 A tile"; plus PDMS bonding (SiO₂ 75 nm interlayer + O₂ plasma) and the 200-cycle test, inherited from NP-HW-FPC-001 Rev 5 §7. The 1.04 A would be 0.78 A under reading (b) of OI-HEXTILE-20 (HT l.1560).
- **Blocks:** "FPC artwork release" (HT l.1559), so layout. Also NP-FAI-HEXFPC-001 (CD l.261).
- **Closes when:** the stack-up, widths and copper weight are set and the inherited bonding and cycling qualification passes (inference from the row; no separate closure text).

### OI-HEXTILE-28: mating-order height gaps
- **Status:** "NARROWED 2026-12-09 (the principal): mechanism and group count decided; the value waits on `OI-SHELL2-12`" (HT l.1566). CD l.1265, same date: "No value is set". Raised 2026-09-27 from OI-NVRAM-04 (CD l.406). PD: no entry, and none for OI-SHELL2-12 or -13.
- **Decided:** the order is set by spring-pin free height on the socket, not by pad length. Three groups, not four; group 2 is retired into group 3 (REQ-SKT-02).
- **Bound:** each gap `g > Δz_max`; `g₁ + g₃ + c_min ≤ d_usable`; so `d_usable ≥ 2·Δz_max + c_min`. "Do not set a number from typical pogo-pin practice".
- **Blocks:** "Socket spring-pin selection *(was: pad artwork release)*; `SH2-DRC-05a`, `SH2-DRC-10b`; `OI-SHELL2-12`". So the socket side, and no longer the tile pad artwork (CD l.1265).
- **Closes when:** `d_usable` comes from the SH2-DRC-08 bench, `Δz_max` from the chosen array topology and pin part, and the two gaps are written as a socket pin-height requirement (HT l.1566). Coupled to OI-SHELL2-13.

### GATE-1 and GATE-2
- **Status:** "Steel-cut approval: THEX-MDR-01…11 all closed, and **GATE-1 and GATE-2 both PASS** | Open — **BLOCKED**" (TH THEX-MDR-12, l.134). No pass is recorded in PD or CD.
- **Block:** "**Steel cut**" (TH OI-THEX-01, l.168), so tooling. HT also gates its own layout on GATE-2: the LED array must meet the dose spec at the temporal worst case "before this layout is tooled" (HT l.23).
- **GATE-1 closes when:** the curvature-scan bench "validates Δκ ≈ 0.0039 across the 5th–95th percentile head map"; until then a rigid 40 mm tile's seating on a real skull "is unmeasured" (TH l.168). PD l.911 (retired in place 2026-09-25) sends tracking to GitHub #330.
- **GATE-2 closes when:** PBM coupling passes at the temporal worst case. It is also the Option-A-vs-B go/no-go: "a NO-GO changes the part, not the tooling" (TH l.168). It also settles uniformity (HT l.666).
- **GATE-2 waits on:** OI-HEXTILE-26, photodiode response at 660/808 nm (HT l.1568, PD l.916). OI-HEXTILE-04 blocks the bench design (HT l.1544).

### Where the sources disagree
1. **Bezel width (-01), HT against DS.** HT Rev 16: 1.0 mm is the height, "so there was no conflict to propagate". DS l.620–626 still treats 1.0 mm as the competing width: "the only *calculated* figure"; "2.5 mm was never derived". Area gain at 1.0 mm: +17.9 % (HT l.1541) against 14.5 % (DS).
2. **Emitter waits (-02).** HT's status text is dated "Status at Rev 9" and names OI-LED-W1 as the upstream blocker; -22 and -29 appear only in the body. PD and CD list all three as waits.
3. **Emitter row inside PD (-02).** PD l.381 is marked "DONE 2026-09-28 — read for all three named parts", but its body still says "The three parts this item names by name are untouched".
4. **Pod diameter (-05).** PD l.897 carries "⌀11.4 mm body, contingent on `OI-HEXTILE-05`"; HT l.680 says no diameter is specified. HT's Blocking cell omits OI-MMSOCK-10 (PD l.902) and NP-FAI-HEXFPC-001 (CD l.261).
5. **Missing from PD.** -11, -12 and -28 have no PD entry by ID, though HT has them open. -01, -02 and -05 are only cited inside other rows.
6. **Mating order (-28).** HT and CD agree. HT l.163 and l.968 keep the older "pad-length" wording; DS l.355, 1040, 1416 and 1978 are updated.
7. **OI-HEXTILE-26 blocking list.** PD l.916: PD selection, "the hex-tile FPC artwork and GATE-2". HT l.1568: PD selection, GATE-2 bench and NP-FAI-HEXFPC-001, with no FPC artwork.
8. **Gates.** Neither has its own row in HT §11, PD or CD. PD l.977 "gate 2" is a cVNS re-enable gate, unrelated.

### E. Open items (HT §11; "OI-HEXTILE-" omitted from the numbers)

- **01** OPEN. Bezel lateral width: the 2.5 mm working value has no derivation (1.0 mm in NP-THERM-BEZEL-001 is bezel height). Must fit gasket, retention groove (F-TH-06/-07) and PDMS edge bead; 1.0 mm would give 12.51 cm², +17.9 %. Blocks FPC artwork, all §4 irradiance, F-TH-09b, F-TH-06.
- **02** OPEN. Select 660–670 and 808–830 nm emitters; V_f binning ≤±0.1 V; §4.3 figures are design targets. Blocked upstream by OI-LED-W1. SST-06/10-IRD-810: no L70, bin to 800 nm, does not fit the lattice (22). SFH 4703AS discontinued. GH CSSRM5.24 has three open problems (29, OI-LED-03, OI-LED-05). Blocks FPC artwork, procurement.
- **03** OPEN. Verify the 21-minute 1064 nm minimum session (36 J/cm²); since Rev 7 only a protocol-authoring check, after 21.
- **04** OPEN. Illumination model for intra-tile uniformity at 3.80 mm pitch; needs beam angle, diffuser scattering, window standoff.
- **05** OPEN. T1-B spring electrode pod body diameter → depopulated rings and emitter count (deferred to Rev 2).
- **06** OPEN. Principal decision on population/scope (partial population, silicon PD on T1-A, per-cluster PD), with 09.
- **07** CLOSED 2026-09-28 (Rev 24) by NP-FW-HEXTILE-001 Rev 1. Local throttle not buildable until U1 has a temperature input (OI-FWTILE-01); budget ≤2 mA standby / ≤25 mA active.
- **08** OPEN. Re-scope the ZONE_ID debounce (NP-SW-001 §5.2.1 / RISK-18); this interface has no ZONE_ID pin.
- **09** OPEN. Concurrent-power governor in watts against the PD contract. Audit: 2 of 20 protocols fit 40 W, 17 exceed it by 1.25× to 40×, 1 operator-scoped; all 80 at full drive ~2.0 kW. Blocked on OI-SESPWR-03; sequence after OI-SESPWR-01.
- **10** OPEN (count half satisfied 2026-08-18). Hub PCB Rev C must adopt 4× LPI2C + one-tier PCA9548A, 18 per-cluster 24 V high-side switches with safety-MCU enable, 3.3 V budget; deletes `GAIN_SEL[0..4]`, five DG2788A, ZONE_ID sequencing; 20 positions, 18 populated.
- **11** OPEN. Pogo contact ≤50 mΩ over ≥500 cycles "in the EEG signal path (pin 13)". **Contradiction:** pin 13 is now `PD1_K`; `ELEC` moved from Rev 2's pin 13 to pin 17 (HT §7.2), so "pin 13" is stale.
- **12** OPEN, BLOCKING FPC artwork. FPC stack-up, trace width/spacing, copper weight for a 24 V / 1.04 A tile; PDMS bond (SiO₂ 75 nm + O₂ plasma) and 200-cycle IEC 60068-2-14 qualification inherited.
- **13** CLOSED 2026-08-16 (marked Rev 15). Per-cluster enable policy decided against.
- **14** CLOSED 2026-08-16 by NP-HW-HUB-001 Rev 5: 18 populated / 20 provisioned connector positions, 216/240 pins, 4 × PCA9548A on LPI2C1–4, 18 DG2788A (not 10), 216 parting-plane conductors; peers had read 12/10/12. Option 4 (broadcast SAFE_EN) not adopted there. Residual OI-HUB-C15.
- **15** OPEN. §5.3, the §6.2 U2 line and §6.4 still describe on-module conversion though D-4 was not adopted; U2 (dual TIA) may be deleted, U1's ADC requirement relaxes. Socket (§7) is correct; not tooling-blocking.
- **16** CLOSED 2026-08-11. Pin 18 `ELEC_SHLD`, pin 12 `ALERT#`.
- **17** CLOSED 2026-08-11. `SEAT#` (not `SEAT_N`), `ELEC` (not `ELEC_SIG`); active-low takes `#`, never `_N` or a leading `/`; firmware form `<SIGNAL>_L`.
- **18** OPEN (restored Rev 32). The ≤7 % linear-loss allocation is asserted, not derived; `V_dropout(min)` stated nowhere (carried by 24(c)). String bound N·V_f ≥ 22.4 V, true ceiling 24 V − V_dropout(min). CH_B at 1.60 V: N = 15 gives 24.00 V, zero headroom; §8.1 specifies 14.
- **19** OPEN (restored Rev 32). No tolerance on the 24 V rail; at a nominal ±5 % the low corner is 22.8 V against the 22.4 V floor.
- **20** OPEN, tooling-blocking (socket contact count). Two T1-A channels at 403 mW/cm² = 806 mW/cm² against R-5's 600 mW/cm² aggregate; if R-5 binds T1-A, peak is ~18.6 W not 25.0 W and rail current 1.04 A → 0.78 A.
- **21** OPEN. CH_C reaches 28 mW/cm² at 30 sites against 0.25 W/cm² in the flagship protocol (9×); a 90-site tile ~85 mW/cm². Emitter-efficiency wall.
- **22** OPEN, before 02 and 04. 3.80 mm pitch never checked against emitter footprint. Square packages clear only at ≤3.29 mm; general envelope 3.80 × 3.29 mm, long axis on the lattice row. Pitch needed: SST 3.45 mm (3.65 max) ≥4.21 mm; SFH 4718A 3.75 mm ≥4.33; SFH 4703AS 3.85 mm ≥4.45; §4.1 ceiling is 4.04 mm. L1IZ-0850 (1.9 × 1.37 mm) fits; 2835 fits with 0.30 / 0.49 mm clearance; no rotation helps. Placement tolerance and courtyard: not specified. Ways out as listed: n = 4 (61 sites, 5.05 mm), a ≤3.29 mm package, or re-derive the pitch.
- **23** DECIDED 2026-09-24 (D-9): regulated drive stage.
- **24** OPEN, blocks rigidizer tooling. Select U3/U4: (a) `I_cap` giving ≤400 mW/cm² at upper tolerance, highest-flux bin, coldest junction, below 150 mA; (b) R1–R3 = V_ref/I_cap; (c) dropout; (d) U4 ≤50 %, T_w ≥250 ms; (e) area on the 22 × 14 mm rigidizer; (f) CH_C fit; (g) bench test. "Until this closes, the thermal cut is the only non-firmware bound".
- **25** (a), (b) OPEN; (d) answered Rev 24; (c) answered Rev 24, withdrawn Rev 25, now 30/31. 403 mW/cm² at 150 mA is 0.75 % over the cap and no longer reachable; CW at 200 becomes ~50 % PWM at I_cap; `CUR` codes above I_cap saturate.
- **26** OPEN, BLOCKING PD selection on every tile. Does Hamamatsu G12180-010A respond at 660/808 nm? §5.1 says "InGaAs is broadband (600–1700 nm)"; published range 0.9–1.7 µm. Package is metal TO-18, φ1.0 mm, not SMD, so the 1.6 mm annular-ring pad needs re-checking.
- **27** OPEN, blocks U3 selection. Regulation per channel (§6.2, REQ-TDRV-01; ~600 mA at 4 × 150 mA) or per string (§8.1; 7 on T1-A: 4 CH_A + 3 CH_B)?
- **28** NARROWED 2026-12-09, blocks socket spring-pin selection. Mating order set by three spring-pin free heights on the socket, not pad length; group 2 retired into 3; g > Δz_max, g₁ + g₃ + c_min ≤ d_usable (so d_usable ≥ 2·Δz_max + c_min). Values wait on OI-SHELL2-12.
- **29** OPEN. GH CSSRM5.24 minimum 100 mA → ~663 mW/cm² at 45 sites (~990 at 150 mA), over the 400 peak; R-4 needs ≤94.3 mW per emitter; T1-C at 30 sites ~442. Fewer sites withdrawn (Rev 21); GH DASPA2.24 dropped (Rev 22, min 30 mA). MP-2835-1100-DR (2.8 × 3.5 mm) best of three, needs a bench test at 3–10 mA and Luminus' written confirmation. Do not resolve by PWM.
- **30** OPEN, blocks CW, duty >50 % and rigidizer tooling. Redesign U4 to bound time-averaged irradiance: per channel 200 × C_A (200 at CH_A 660 nm, ≈329 at CH_B 808 nm; CH_C held by U3's 400), any duty incl. CW allowed at or below it. A per-channel bound does not enforce the weighted sum (1.61 at 660 + 808). Candidates: (a) two-level limit keyed to I_cw, (b) average-current integrator; none chosen.
- **31** OPEN. Remove the 25 % duty cap everywhere; replace clamps with refusal. Since Rev 28 nothing reshapes a duty, but validator, compiler and hub still hold 25 %. Pre-signing check comes first; C_A constants not released until OI-BIBPBM-01.
- **32** CLOSED 2026-09-29 (Rev 26). Adopted in full as D-10.

- Keys: HT = np_hw_hextile_001.md; DS = np_drv_shell_002.md; PD = pending-decisions.md; CD = completed-decisions.md. Copies at commit b24d0dc0c.
- PD and CD columns list every line where the ID itself appears. Most of these items are defined in HT or DS, not in the logs; the defining row is in the Item column.
- "no entry" = grep for the ID finds nothing in that log. Not every mention line was read in full; see the last section.
- Costs are left out. Reader's judgement is marked "(inference)".

| Item (defining row) | Subject | Status | Blocks | PD l. | CD l. |
|---|---|---|---|---|---|
| OI-HEXTILE-03 (HT l.1543) | Verify the 21-minute 1064 nm minimum session (HT §4.3.2) against `clinical-03-pbm-cognitive-1064.npps` | Open; "retains only the protocol-authoring verification"; "Sequence after `OI-HEXTILE-21`" | None for board or CAD (1064 nm protocol authoring; interacts with REG-1) | no entry | no entry |
| OI-HEXTILE-04 (HT l.1544) | Illumination model for intra-tile uniformity at 3.80 mm pitch | Open; needs beam angle (OI-HEXTILE-02), diffuser scattering, window standoff | "Uniformity claim; GATE-2 bench design". Layout only through the pitch (inference) | no entry | no entry |
| OI-HEXTILE-06 (HT l.1546) | Scope decision: partial socket population / silicon PD on T1-A / per-cluster PD | Open, principal decision; brief "DRAFT, not sent" (PD l.1111) | Programme-level BOM. Schematic and layout through the PD choice (inference) | 30, 112, 1016, 1097, 1110, 1111, 1115, 1248 | 197, 211, 212, 253, 303, 376, 1263 |
| OI-HEXTILE-08 (HT l.1548) | Re-scope the NP-SW-001 §5.2.1 / RISK-18 ZONE_ID debounce; "no ZONE_ID pin exists on this interface (§7.2)" | Open | "NP-SW-001 revision; traceability". None for the board; DS l.1921 links it to the `SEAT#` debounce | no entry | no entry |
| OI-HEXTILE-10 (HT l.1550) | Hub PCB Rev C must adopt this interface: 4x LPI2C + one-tier PCA9548A, 18 per-cluster 24 V high-side switches with safety-MCU enable, §8.3 3.3 V budget, Rev 2 deletions | Count half "is satisfied as of 2026-08-18" (20 positions, 18 populated); the rest "is unchanged and still open" | Schematic (hub): "Hub PCB Rev C; **coordinate before either is released**" | no entry | 210 |
| OI-HEXTILE-15 (HT l.1555) | "§5.3 and §6 still read as though D-4 holds, and D-4 was not adopted": switched-gain TIA, PD mux, NTC mux and ADC stay on the cluster controller; U2 may be deleted from the module; U1's 12-bit-ADC-with-PGA requirement relaxes | Open; text "deliberately not rewritten" (CD l.197) | Schematic: "Module BOM; OI-HEXTILE-06; §6.2 part selection. Not tooling-blocking — the socket interface (§7) is already correct" | no entry | 197 |
| OI-HEXTILE-16 (HT l.1556) | One name per conductor (HT §7.4): pin 18 `ELEC_SHLD` (over `GUARD`), pin 12 `ALERT#` (over `/ALERT`) | "CLOSED 2026-08-11"; leftover naming moved to OI-HEXTILE-17 | None | no entry | 197, 198, 199 |
| OI-HEXTILE-18 (HT l.1553) | ≤7 % linear-loss allocation (HT §8.1) asserted, not derived; no minimum driver dropout; ceiling is `24 V − V_dropout(min)`, floor `N · V_f ≥ 22.4 V` | Open, "Restored Rev 32 (2026-12-11)"; dropout half carried by OI-HEXTILE-24(c); figures stay with the EE Lead | Schematic: "Emitter selection (OI-HEXTILE-02); string topology; sense-resistor values. Not tooling-blocking — the socket interface is unaffected" | 317, 385, 478, 528 | 205, 297 |
| OI-HEXTILE-19 (HT l.1554) | No tolerance stated on the 24 V rail; at ±5 % the low corner is 22.8 V against the 22.4 V floor | Open, restored Rev 32; "The figures stay with the EE Lead" | Schematic: "String topology; HUB-REQ-C04 / OI-HUB-C19 boost specification. Assess jointly with OI-HEXTILE-18" | 317, 385, 479 | 205, 297 |
| OI-HEXTILE-20 (HT l.1560; own entry PD l.1117) | "the 25.0 W/tile peak may not be a legal operating point, and it sets a tooling-blocking contact count"; "both channels together is 806 mW/cm² against R-5's 600 mW/cm² aggregate ceiling"; the true peak may be "~18.6 W" | Open (unchecked box); resolve with `NP-FW-PBM1064-001` as R-5's owner | Tooling, plus schematic and layout (inference): "Socket contact count (D-5) — tooling-blocking" | 76, 438, 1117 | 297 |
| OI-HEXTILE-21 (HT l.1561; sub-entry PD l.1112(c)) | 1064 nm channel CH_C gives 28 mW/cm² against the protocol's 0.25 W/cm²: "9× below its own flagship protocol" | Open; three options, none chosen | "1064 nm claims and protocol authoring; `OI-HEXTILE-02` scope for CH_C. Not tooling-blocking — the lattice is unaffected either way" | 517, 1013, 1112 | 298, 300 |
| OI-HEXTILE-22 (HT l.1569) | 3.80 mm lattice pitch never checked against an emitter package; square packages clear only at ≤ 3.29 mm; 45° rotation closed as a way out (2.69 mm at 45°, CD l.410) | Open; geometry corrected Rev 19, "conclusion stands"; "Sequence before `OI-HEXTILE-02` and `OI-HEXTILE-04`" | Layout and CAD: "§4.1 pitch; all §4.3 irradiance figures; FPC artwork; `OI-HEXTILE-02` part selection; `NP-PROC-FPC-001` §2.3 package requirement" | 482, 523, 561 | 297, 410 |
| OI-HEXTILE-24 (HT l.1563) | Implement D-9: select U3 and U4 and fix their values (`I_cap` ≤ 400 mW/cm² `REQ-TDRV-01`; gate-duty limit ≤ 50 % over ≥ 250 ms `REQ-TDRV-02`; R1–R3; U3 dropout; area on the 22 × 14 mm rigidizer; CH_C) | Open; "until it closes the thermal cut remains the only non-firmware bound" (PD l.1095). Owner EE + Safety. `REQ-TDRV-02` is itself being redesigned under -30 | Schematic, layout, tooling: "`RISK-FWHUB-10`, `RISK-NVRAM-04`; rigidizer tooling; §6.4" | 1043, 1083, 1095 | 270 |
| OI-HEXTILE-25 (HT l.1564) | What D-9 does to the rest of the record | Partly open: "(a) and (b) stay open"; (c) CW half withdrawn Rev 25, now -30/-31 | "§4.3.1, §9.3; `NP-FW-PBM1064-001` §5; `OI-HEXTILE-07`". None directly for the board (inference) | 622, 671, 1095 | 270, 418 |
| OI-HEXTILE-26 (HT l.1568; own entry PD l.916) | Does the fitted photodiode, Hamamatsu G12180-010A (published "0.9–1.7 µm"), respond at 660 and 808 nm? It is a can, "not SMD", so the 1.6 mm annular-ring pad needs re-checking | Open (unchecked box, raised 2026-09-25); "not relaxed, not retired, nothing selected here". Owner EE Lead + Optical | Schematic and layout (inference): "PD selection for every tile; GATE-2 bench; `NP-FAI-HEXFPC-001`" | 916 | 386 |
| OI-HEXTILE-27 (HT l.1565) | Is drive current regulated per channel or per string? HT §6.2 and §8.1 disagree (T1-A: 4 CH_A strings, 3 CH_B strings); "The two readings are different circuits" | Open; "Nothing is decided here". Owner EE + Safety | Schematic: "`OI-HEXTILE-24` (U3 selection); §6.2; §6.4; any per-string drive control" | no entry | no entry |
| OI-HEXTILE-29 (HT l.1567) | 660 nm primary GH CSSRM5.24 cannot meet R-4's 400 mW/cm² at 45 sites inside its rated current (100 mA minimum gives ~663 mW/cm²); "`I_cap` has no legal value for this part at this site count" (PD l.558) | Open; no part selected; needs a 3–10 mA bench characterisation plus the maker's written confirmation (CD l.414); "fewer sites" withdrawn as a way out (PD l.589, CD l.413) | Schematic and layout (inference): "`OI-HEXTILE-24`(a) `I_cap`; §4.2 CH_A allocation; §4.3.1; `OI-HEXTILE-02`" | 558, 567, 589 | 411, 413, 414 |
| OI-HEXTILE-30 (HT l.1570) | Redesign U4 (`REQ-TDRV-02`) to bound time-averaged irradiance, "not the conduction fraction" | Open. Owner EE + Safety. Removing U4 with no replacement is an ISO 14971 decision. Whether U4 bounds the sum or leaves it to the pre-signing check is also open (PD l.1087) | Schematic and tooling: "every CW protocol and every duty above 50 %; `OI-HEXTILE-24`(d); rigidizer tooling" | 1085, 1087, 1089, 1302, 1313, 1314, 1315 | 419, 429 |
| OI-HEXTILE-31 (HT l.1571) | Remove the 25 % duty cap wherever it is enforced and replace each clamp with a refusal; the pre-signing check must come first | Open, partly done: compiler and hub refuse above 25 % (`REQ-FWHUB-78`), "the refusal is interim"; pre-signing check "not built" (CD l.531, PD l.1302) | None for the board (software and firmware): "delivering any protocol at a duty other than 25 %, and any CW protocol" | 1085, 1089, 1091, 1105, 1289, 1302, 1313, 1314, 1315, 1316, 1332, 1343, 1344 | 419, 429, 446, 531, 536, 1109 |
| OI-FWTILE-01 (NP-FW-HEXTILE-001, not in the copies) | "U1 has no temperature input, so R-9's local cut is unbuildable" (RT1 goes to the controller, HT §7.2) | Open; "reach the tile circuit and belong with `OI-HEXTILE-24`" (PD l.1083); also HT l.83, 749, 819, 1547 | Schematic (inference) | 1083 | 418 |
| OI-FWTILE-02 (same) | "U3 has no setpoint path for `CUR`" | Open, as -01 (HT l.83 covers -01 to -04) | Schematic (inference) | no own entry; inside the range at 1083 | no own entry; described at 418 |
| OI-FWTILE-03 (same) | U1's 8-pin package (HT §6.2): "SOIC-8 package carries 6 I/O against 8–15 needed" (CD l.418); HT l.749 says "a 20-pin-class part" | Open, as -01 | Schematic, layout (inference) | 1083 | no own entry; described at 418 |
| OI-FWTILE-04 (same) | "no gate state while U1 is unpowered" | Open, as -01 | Schematic (inference) | no own entry; inside the range at 1083 | no own entry; described at 418 |
| OI-SHELL2-03 (DS l.1909) | Close the coupling of contact count to clamp input force (DS §5.1) jointly with MECH-2 and the §5.4a HFE formative | Partly open: count moved to 20 by P-6 (2026-09-23); (b), "36.0–60.0 N on a 6-tile plate", "stays OPEN for ME and HFE" | CAD and tooling (inference): "MECH-2; RISK-22 accessibility; SH2-DRC-05a, SH2-DRC-10a" | 901, 915, 1360, 1362, 1364 | 128, 195, 196, 1111, 1129 |
| OI-SHELL2-12 (DS l.1918) | `SH2-DRC-08` states no working deflection range for the contact (only force 0.3–0.5 N, wipe ≥0.3 mm, cycles ≥1,000) | "NEW", open; bench measurement on a curved pair required | "`SH2-DRC-08`; gates `ALT-SKT-A`". CD l.1265: "now blocks socket pin selection, not pad artwork" | no entry | 301, 406, 1265 |
| OI-SHELL2-15 (DS l.1921) | Implement the REQ-SKT-02 all-seated gate: pull-up per `SEAT#`, 8-input NOR (74HC4078 class) forming `ALL_SEATED`, 3-input AND with `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]` | "NARROWED 2026-12-09 (the principal)". Open: pull-up value and parts; hold-off time; placement on the 0.80 mm board against the clamp boss (BOARD-1) and two MCU pins; cluster MCU and hub firmware (REQ-SKT-05, not built); plug and insert specification (none exists) | Schematic, layout, CAD: "SH2-DRC-29 to SH2-DRC-31; cluster controller schematic; blanking plug design" | 128 | 1057, 1069 |
| OI-EEGNET-20 (NP-HW-EEGNET-001, not in the copies) | Clamp force at 20 contacts (socket 19 to 20, shared shield) | Open: "Still open in their own items: … the clamp force at 20 (`OI-EEGNET-20`, `OI-SHELL2-03` (b))" (PD l.901) | CAD and tooling; "before socket tooling" (PD l.901) | 901 | 1129 |
| OI-BIBPBM-01 (defined outside the copies) | C_A constants not checked against source: "C_A = 1 at 660 nm, about 1.64 at 808 nm and 5 at 1064 nm (unverified until `OI-BIBPBM-01`)" (PD l.1314) | Open; "now gates the release of the pre-signing check's C_A constants" | None directly; feeds U4's average target, so schematic values (inference) | 1089, 1314 | 429 |
| OI-BIBPBM-03 (defined outside the copies) | Attribution of the 42 °C limit to IEC 60601-1, which states 43 °C; value unchanged | Open; "the 400 peak becomes a hazard control at 1064 nm and may not be retired while `OI-BIBPBM-03` is open" (PD l.1089) | None directly; holds the 400 mW/cm² peak in place | 1089, 1196, 1314, 1344 | 420, 429 |
| OI-CONV-01 (NP-CONV-001, not in the copies) | `SAFE_EN[n]` polarity differed between DS §6 (active-HIGH) and the safety MCU | CLOSED 2026-09-25 (CD l.388): "never two conventions for one line. It is **two nets joined by an inverting buffer**" | None; the inverting buffer belongs in the schematic (inference) | no entry | 200, 277, 388 |

### Limit wording quoted by these items

- PD l.1314: "weighted sum over the channels on one tile, Σ Ēᵢ / (200 × C_A(λᵢ)) ≤ 1, at zero margin at every wavelength, with C_A = 1 at 660 nm, about 1.64 at 808 nm and 5 at 1064 nm (unverified until `OI-BIBPBM-01`), plus a 400 mW/cm² peak. A ceiling refuses a protocol and never reshapes one."

### Contradictions found

- OI-SHELL2-03, inside one row (DS l.1909): older text "The socket contact count is 19 and is decided"; newer text says P-6 "moved the count to 20, so (a) now reads 20".
- OI-HEXTILE-30: HT l.1570 gives U4's target as "**200 mW/cm² average**"; PD l.1089 and CD l.429 (later) make it 200 × C_A of its channel.
- OI-HEXTILE-24 against -30: -24 still asks for the ≤ 50 % gate-duty limit that -30 is replacing (HT l.1563, l.1570).
- OI-HEXTILE-25: CD l.418 says the tile clamps duty to 25 % in every mode; CD l.419 reverses it (the tile stores DUTY as written).
- OI-HEXTILE-27: HT §6.2 and §8.1 disagree on per-channel or per-string regulation; this is the item itself, unresolved.

### Mentions located but not read in full

- HEXTILE-06: PD 112, 1110, 1115; CD 197, 211, 253, 303, 376. HEXTILE-24: CD 270. HEXTILE-31: PD 1085, 1091, 1313, 1315, 1316, 1332.
- SHELL2-03: PD 915, 1362; CD 128, 196, 1111. SHELL2-12: CD 406.

## 9. Missing

Nothing below was found in the documents read for this file. Where an open item owns the gap it is named; "no open item found" means none turned up in HT §11, PD or CD searches, not that none exists.

### 9.1 Needed before a tile schematic

| Missing | Owner |
|---|---|
| 660–670 nm and 808–830 nm emitter part numbers, and so V_f, flux and footprint | `OI-HEXTILE-02` |
| Regulation topology, per channel or per string | `OI-HEXTILE-27` |
| U3 and U4 part numbers, `I_cap`, sense-resistor values, U4 window and limit | `OI-HEXTILE-24`, `-29`, `-30` |
| A tile MCU part number and pin allocation | `OI-FWTILE-03` |
| A temperature input for the tile's own throttle | `OI-FWTILE-01` |
| A part, circuit and contact for the scalp-facing NTC that TH F-TH-08 requires | no open item found |
| A photodiode confirmed to respond at 660 and 808–830 nm, and its package | `OI-HEXTILE-26` |
| 1170 nm laser tile (T2-D): any schematic-level driver, TEC supply or connector description. HT calls it out of the T1 BOM; see heading 1 for what is recorded | no open item found |

### 9.2 Needed before FPC, rigidizer or socket-board layout

| Missing | Owner |
|---|---|
| FPC layers, copper weight, trace width and spacing, coverlay, thickness, bend radius | `OI-HEXTILE-12` |
| Rigidizer thickness, copper weight, component-height limit, and how it joins the FPC | `OI-HEXTILE-12` covers the FPC only; rigidizer: no open item found |
| Row split for 20 contacts and the position of the 20th pad | SH2-DRC-05a; HT-DRC-22 |
| Pad diameter for the socket contacts, pad-to-edge clearance, creepage at 24 V | no open item found |
| Spring-pin part number, free heights in mm, working deflection range | `OI-SHELL2-12`, `OI-SHELL2-14`, `OI-HEXTILE-28` |
| One contact-numbering scheme shared by HT and DS | no open item found |

### 9.3 Needed before tile or socket CAD

| Missing | Owner |
|---|---|
| Bezel lateral width, with gasket, retention groove and window edge bead inside it | `OI-HEXTILE-01` |
| Rigidizer cavity depth for the hex tile (3.5 mm belongs to the retired design) | no open item found |
| T1-B electrode pod diameter, and so the number of depopulated rings and the T1-B emitter count | `OI-HEXTILE-05` |
| A blanking plug specification (constraints and a lead recommendation only) | `OI-SHELL2-15` (5); NP-ART-001 A26 |
| Accepted clamp force on a cluster plate at 20 contacts (36.0–60.0 N on 6 tiles) | `OI-SHELL2-03` (b), `OI-EEGNET-20` |

### 9.4 Evidence that does not exist yet

- Neither GATE-1 nor GATE-2 has a result, and neither has its own row in HT §11, PD or CD. TH carries both as `OI-THEX-01`, which blocks steel cut (TH §7). GATE-2 (PBM coupling bench) must pass "at the temporal worst case before this layout is tooled" (HT, Gate field, l.23).
- Intra-tile irradiance uniformity: not asserted (HT §4.4; `OI-HEXTILE-04`).
- Contact resistance in the EEG path, ≤ 50 mΩ over ≥ 500 cycles: not tested (`OI-HEXTILE-11`). SH2-DRC-08 asks for ≥ 1,000 cycles on the same contacts, so qualify to the larger number (inference).
- PDMS bond and 200-cycle thermal qualification: outstanding, BLOCKING (HT-DRC-16).
- C_A weighting constants: unverified (`OI-BIBPBM-01`). The pre-signing check of the average limit is not built (`OI-HEXTILE-30`, `-31`).

### 9.5 Not covered by this review

- Documents outside the brief were not opened (except NP-ART-001 row A26): figures from NP-HELMET-GEOM-001, NP-HEX-ZM-001, NP-FW-HEXTILE-001, NP-FW-PBM1064-001 and NP-PROC-FPC-1064-001 are as quoted by HT, TH or DS.
- Cost figures are left out on purpose.
- Manufacturer datasheets were not checked. Part data is as the documents state it.

