# E: EEG electrodes, ADS1299 front end, posterior aggregation node (PAN)

Read-only review notes for the board and CAD sessions. Every source was read at commit `b24d0dc0c`, not in the working checkout.

**Superseded 2026-12-26 (the principal, `OI-HUB-C25`): a 13th tail conductor carries `PBM_CRANIAL_PERMIT`, so the tail is 13 pins, 234 at the hub and 260 at 20 positions; the 12 → 11 reduction is closed, not taken. Every 12-pin, 216 and 240 figure in these notes predates that.**

**Citation keys.** `Lnnn` is the line number in the file at that commit.

| Key | Document |
|---|---|
| EEGNET | `docs/np_hw_eegnet_001.md` (NP-HW-EEGNET-001 Rev 13, 2026-12-15, DRAFT) |
| SHELL2 | `docs/np_drv_shell_002.md` (NP-DRV-SHELL-002) |
| HUB | `docs/np_hw_hub_001.md` (NP-HW-HUB-001) |
| MOD | `docs/reference/modality-stack.md` |
| HWD | `docs/reference/hardware-detail.md` |
| BENCH | `hardware/bench/ads1299/` |
| MAP | `hardware/np_socket_map_v1.json` |
| ZONES | `protocols/predefined/00-zones.npps` |
| PEND / DONE | `docs/status/pending-decisions.md` / `docs/status/completed-decisions.md` |
| CLAUDE | `CLAUDE.md` |

**Two electrode designs exist. Do not mix them.**

- **[T] Tile path, the main path.** Electrode pods ride on T1-B tiles in the 80-socket lattice.
- **[N] Net, the fallback.** A separate off-lattice electrode net. It was demoted from recommendation to fallback at EEGNET Rev 2. The choice between them is `OI-EEGNET-01`, the principal's, and it is not closed (EEGNET §0, §8).
- Every `REQ-NET-*` and `NET-DRC-*` rule was written for the net. The document never says which of them carry over to the tile. Where the physics plainly applies to both, that is marked as an inference.

**Marks.** `[decided]`, `[provisional]`, `[open]`, `[inference]` (mine, not a source's). "Not specified" means I found no value in the sources read. Costs are left out on purpose.

## 1. Parts

No EEG part is on a released bill of materials. HUB §8 (L1629–1748) has no line for the ADS1299, the electrode mux or the PAN board, and every part number in HUB is an open decision (HUB banner L227–232).

### 1.1 PAN board and the parts on or beside it

| Item | Value | Status | Source |
|---|---|---|---|
| PAN board | "hosts the inner-bowl end of the cluster bus, the ADS1299 bank, the tES driver interface, and the PDN feed point" | [decided] function; board itself undefined, see §3 | SHELL2 §4.2 L636–637 |
| EEG converter | ADS1299, "bank" | [decided] by the locked modality list, but [open] under `OI-EEGNET-29` | MOD §3 L38–44; PEND L764 |
| ADS1299 channel count | 8 (T1), 21 (T2) | [decided] | HUB §11 L1888; MOD §3 L38–44 |
| ADS1299 quantity | Not specified. One 8-channel device for T1 and three for T2 follows from 8 channels per device | [inference] | Channel count per device: BENCH README, quoting TI SBAS499C |
| ADS1299 package, suffix, variant | Not specified | [open] | SHELL2 §3.5 L583 names only a "bank" |
| Alternative converters under review | ADI MAX30011 (leading; 4 channels, so two for T1; figures **not read at source**), GX1299 / GX3028 (no noise figure), ADS1298, ADS131M08 plus amplifiers | [open]; "No chip is chosen, and the ADS1299 stays the design" | PEND L764; DONE L1297 |
| tES driver interface at the PAN | Pins, connector and driver location not specified | [open] | SHELL2 §4.2 L636–637 |
| Blind-mate boss contact set | 1 set, 20 tail groups, segregated returns; part not specified | [provisional] | SHELL2 §10.1 L1786 |
| Cluster tail connectors at the PAN | 12-pin, 18 populated, 20 provisioned; part not specified | [provisional] | SHELL2 §7.1; §7.1a L1505 |
| Cluster tail flex plus PAN | 1 set, laminated into L1 | [provisional] | SHELL2 §10.1 L1785 |

### 1.2 Per-cluster EEG parts (on the cluster controller, 18 per helmet)

| Item | Value | Status | Source |
|---|---|---|---|
| Electrode mux | "low-leakage analog mux", up to 16 inputs, 1 per controller; "part count open"; part, on-resistance and leakage "not chosen here" | [open] | SHELL2 §3.2 L360; §3.5 L602–604; §10.1 L1782 |
| Record / stimulate selector on `ELEC` | Gated by `SAFE_EN[n]` and by the all-seated gate; part not specified | [open] part | SHELL2 §3.5 L595; §6 L1343–1346; §6.1 L1357–1362 |
| All-seated gate | 74HC4078-class NOR plus 3-input AND; exact parts open | [provisional] | SHELL2 §3.2 L362 |
| Cluster MCU | STM32G071, UFQFPN32, 18 total | [provisional] | SHELL2 §3.2 L354; §10.1 L1767 |
| Controller board | 0.80 ±0.08 mm, 4-layer, rigid-flex tail, laminated into L1, ×18 | [decided] 2026-09-21 (PCB-1) | SHELL2 §3.2 L366–374; §10.1 L1775 |

The photodiode TIA, its muxes and the NTC mux on the same board (SHELL2 §3.2 L357–359) are network N3, not EEG. They belong to the tile and controller reviews.

### 1.3 Electrodes

| Item | Value | Status | Source |
|---|---|---|---|
| Electrodes per T1-B tile [T] | 2: `ELEC` (record and tES) and `ELEC_REC` (record only), one shared shield | [decided] 2026-09-23 | EEGNET §0; EEGNET §8 L1734; DONE L1129 |
| T1-B tiles in the Home Standard model | 9 of 30 tiles | [provisional], cost-model assumption | EEGNET §1.7 (`OI-COST-01`) |
| T2 stimulation electrode | Sintered Ag/AgCl, 3.5 mm diameter, ≤2 mA, ≤6 A/m² | [open]: the three cannot all be met, `OI-TCAP-01`, see §4.5 (corrected 2026-12-26, check.md #11) | MOD §3 L122, L127 |
| T1 electrode diameter and part | Not specified | [open] | MOD §3 L38–44; EEGNET §8 L1731 |
| Ear references A1/A2 | 2 spare conductors in the 6-pin auricular VNS clip cable | [provisional] | EEGNET §0 Rev 8 note; MOD §3 L61 |
| Off-lattice net [N] | Fallback only; its parts are in EEGNET §5–§6 | [open] `OI-EEGNET-01` | EEGNET §8 L1716 |

Electrode materials and mechanics are in §4.

### 1.4 Reference, DRL and protection parts

| Item | Value | Status | Source |
|---|---|---|---|
| Reference electrode | FCz, linked ears when the clip is worn; written for the net [N] | [provisional] | EEGNET §6.6 L1563–1565 (REQ-NET-19) |
| Reference for the tile path [T] | Not specified | — | — |
| DRL amplifier and drive electrode | Not specified. The ADS1299 has a bias amplifier; whether the design uses it is not stated | — | BENCH README (bias amplifier off on the bench) |
| Input ESD, clamp and RC filter parts | Not specified. EEGNET says only that the series resistance and the RC low-pass "must be bounded" | [open] | EEGNET §6.3 L1523–1524 |
| Series resistor in the electrode puck [N] | ≥1 kΩ end to end | [provisional], net only | EEGNET §5 L1438; §6.3 L1507–1509 |
| PAN regulators, clock source, digital isolator | Not specified | — | — |

### 1.5 Bench parts (not product parts)

| Item | Value | Status | Source |
|---|---|---|---|
| Purpose of the bench folder | Converter-noise test for NP-EMC-SMPS-001 §4. "Not yet run on hardware"; "No person is connected to any input." | — | BENCH README |
| Purchase list | On hold until after Christmas 2026; nothing ordered | [open] | BENCH PURCHASE-LIST |
| EEG test board | "cannot be listed yet"; "It waits for the EEG chip decision (`OI-EEGNET-29`)" | [open] | BENCH PURCHASE-LIST §D |
| TI ADS1299EEGFE-PDK | Not recommended; an own small battery-powered test board is (quantity 2) | [provisional] | BENCH PURCHASE-LIST §D |

## 2. Signal chain, electrode to hub

### 2.1 Hops, tile path [T]

| # | Hop | What happens | Status | Source |
|---|---|---|---|---|
| 1 | Scalp to electrode | Semi-dry contact, source impedance 5–50 kΩ, which dominates the noise | [provisional] | EEGNET §6.3 L1519–1520 |
| 2 | Tile to socket | `ELEC` (pin 17), `ELEC_SHLD` (18), `ELEC_REC` (20) through spring contacts | [decided] at 20 positions; pad position of the 20th open | SHELL2 §5.1.4 L762–794; §5.1.7 L1083–1099 |
| 3 | Socket to cluster mux | 2 mux inputs per socket: 12 at 6 tiles, 16 at 8 sites | [decided] shape, [open] part | SHELL2 §3.5 L587–590 |
| 4 | Record / stimulate select | On `ELEC` only. `ELEC_REC` goes "to an ADS1299 lane and nothing else" and has "no path to a tES driver at all" | [decided] | SHELL2 §3.5 L595–600; §5.1.4 L779 |
| 5 | Shared lanes (N4) | "N shared guarded lanes", N set by the channel count (8 for T1, about 21 for T2), under a DRL-driven guard on the scalp-facing side of L1. A separate bundle, not in the cluster tail | [decided] shape | SHELL2 §3 L307; §3.5 L578–585; §5.2 L1152 |
| 6 | PAN | ADS1299 bank digitises | [decided] | SHELL2 §3.5 L583–585 |
| 7 | PAN to Hub PCB | Digital SPI through the posterior blind-mate boss | [decided] | SHELL2 §4.3 L660; §7.1 L1488; HUB §7.4 L1287 |
| 8 | Hub | Main processor reads EEG. HUB still names the RT1062; the part is now STM32N657, not yet ported | [open] `OI-FWHUB-55` | HUB L200, L1282; CLAUDE §4.1; PEND L753 |

The net path [N] differs: its tail ends at the PAN with "no pogo contact and no analog mux" (EEGNET §6.2 L1501–1503).

**Pin numbers.** The rows in SHELL2 §5.1.4 are not physical pins. Physical pins are 17 `ELEC`, 18 `ELEC_SHLD`, 19 `SEAT#`, 20 `ELEC_REC` (SHELL2 L792–794, L1083–1099). Rows 13/14/15 as `ELEC`/`ELEC_SHLD`/`AGND` in EEGNET and the HUB banner (L211–215) are an older numbering.

### 2.2 Limits

| Quantity | Limit | Status | Source |
|---|---|---|---|
| Sample rate | 500 samples/s, 8 channels sampled together, 24 bits | [decided] | PEND L764; CLAUDE §3 |
| ADS1299 noise | ≈140 nV rms over 100 Hz (project figure); 0.20 µV rms typical, input shorted (TI SBAS499C Table 4) | Two figures at different bandwidths, see §7 | EEGNET §6.3 L1511–1517; BENCH README |
| Series resistance noise | 1 kΩ: 41 nV (+4 %). 5 kΩ: 93 nV (+20 %). 10 kΩ: 131 nV (+37 %) | Calculated | EEGNET §6.3 L1511–1517 |
| Bandwidth | −3 dB at 131 Hz at 500 samples/s (converter only) | Datasheet | BENCH README |
| Front-end RC corner | Not specified; "must be bounded" | [open] | EEGNET §6.3 L1523–1524 |
| Socket contact resistance | ≤50 mΩ, binding only on `ELEC` and `ELEC_SHLD`. Contact **noise** in the µV path is not covered | [provisional]; noise is `OI-HEXTILE-11` | SHELL2 §5.1.4 L782–788; HUB §7.5 L1509–1528; EEGNET §0 |
| Mux leakage | <1 nA, with "CMRR within ADS1299 spec" | [provisional] (SH2-DRC-27) | SHELL2 §11 L1893 |
| Mux on-resistance | Not specified; a selector for pod count would re-run SH2-DRC-27 | [open] | SHELL2 §3.5 L602–604; EEGNET §8 L1737 |
| EEG artifact from LEDs | <5 µVpp with all LEDs at full PWM | [provisional] (SH2-DRC-16) | SHELL2 §11 L1882; §9.1 L1642–1658 |
| Leakage across the scalp side [N] | ≥10 MΩ dry, ≥100 kΩ after sweat soak | [provisional], net only | EEGNET §5 L1449–1450 (REQ-NET-09) |
| Pickup loop area [N] | ≤2 cm², tree topology, no closed ring | [provisional], net only | EEGNET §5 L1467; §6 L1496 |
| Guard drive [N] | ~10 kΩ/m, ~100 pF/m, ~150 kHz | [provisional], net only | EEGNET §6.5 L1551–1557 |
| Contact-impedance limit, total noise budget, CMRR figure | Not specified | — | — |

### 2.3 Bus traffic near the electrodes

| Item | Value | Status | Source |
|---|---|---|---|
| Quiet window | Cluster-bus traffic only in ADS1299 inter-conversion gaps (2 ms at 500 Hz) | [open] HUB-DRC-C14 | HUB §5 L737–740; L1794–1796; L1920 |
| Dose traffic | ~18 ms per 100 ms at 400 kHz; ~7 ms at 1 MHz | Calculated | HUB §7.5 L1552–1560 |
| Bus proximity | Runs "millimetres from Ag/AgCl electrodes and their µV-level FPC leads"; differential I2C (PCA9615 class) and controlled slew | [provisional] | HUB §5 L724–731 |
| Frame lock | `SYNC` is phase-locked to the EEG frame | [decided] shape | SHELL2 §7.1; §9.5 L1723 |
| Self-calibration | Internal, at each session start | [decided] | MOD §3 L38–44 |

At 400 kHz the dose traffic does not fit one 2 ms gap, so it has to be split over several gaps [inference from the two rows above].

## 3. Posterior aggregation node (PAN) board

There is no PAN specification document. Everything below comes from passing statements in SHELL2 and HUB.

### 3.1 What is stated

| Item | Value | Status | Source |
|---|---|---|---|
| Function | Inner end of the cluster bus, ADS1299 bank, tES driver interface, power feed point | [decided] | SHELL2 §4.2 L636–637 |
| Location | On L1 (the inner bowl), occiput centreline, co-sited with the blind-mate boss | [decided] | SHELL2 §4.2 L634–636 |
| Moving parts | None. Carriers laminated into L1 never move, and the clamp plate carries no conductors | [decided] | SHELL2 §8.1 L1587–1594 |
| Input: cluster tails | 18, laminated into L1, 20 positions provisioned, 12 pins each (216 / 240 pins) | [provisional] | SHELL2 §4.2 L634–642; §7.1a L1505; §8 L1601 |
| Input: EEG lane bundle (N4) | Separate from the tails; conductor count, order and connector not specified | [open] | SHELL2 §5.2 L1152 |
| Output | Blind-mate to the Hub PCB, no flex | [decided] | SHELL2 §8 L1602 |
| Boss contact groups | {N1 power}, {N2/N5 digital and safety}, {N4 post-ADC digital}, {fluxgate and coil harness}, each with its own return, star point at the Hub PCB | [decided] | SHELL2 §4.3 L659–662 |
| Boss slot | ≤λ/20 at 6 GHz, about 2.5 mm | [provisional] | SHELL2 §4.3 L647–648 |
| Power tree | Root at the PAN. N1 is a tree from the PAN, never a ring | [decided] | HUB §7.4 L1277–1287; SHELL2 §9.4 L1709 |
| 24 V feed | ~35 W, ~1.46 A, from a boost on the Hub PCB | [provisional], see §7 | SHELL2 §5.4 L1188–1208; HUB §7.4 L1319–1331 |
| Feed rating | It is the second ceiling on PBM output | [open] | SHELL2 §11 L1892 |
| Feed switch | `VAULT_FEED_EN`, fails off; series switch not selected | [open] `OI-HUB-C22`, `-C23` | SHELL2 §6 L1259; HUB §11 L1878–1879 |
| I2C segmentation | Hub-side parts are on the Hub PCB; the PAN carries the inner end of the differential link | [decided] | SHELL2 §4.2 L637–640 |
| Bend limits near the PAN | Static ≥12.5 mm; dynamic ≥25 mm; none within 5 mm of a boss, stiffener or carrier edge | [decided] REQ-BR2-01 to -03 | SHELL2 §8.3 L1617–1619 |
| Clearance | The controller board and the clamp boss compete for the PAN-facing gap | [open] BOARD-1 | SHELL2 §6.2 L1460–1461 |

### 3.2 Cluster tail pinout at the PAN (12 conductors, no EEG)

1–2 `VLED+`, 3–4 `PGND`, 5 `V3V3`, 6 `DGND`, 7 `SDA`, 8 `SCL`, 9 `SYNC`, 10 `ALERT#`, 11 `SAFE_EN[n]`, 12 `SHLD` ("Drain / guard reference"). Source: SHELL2 §5.2 L1138–1150.

### 3.3 Converter facts a schematic can start from (ADS1299, if kept)

These describe the bench setup from TI SBAS499C as quoted in BENCH README, not a product setting.

| Item | Value |
|---|---|
| Interface | SPI mode 1, 2 MHz on the bench, 27-byte frame, 3.3 V digital |
| Signals | `SCLK`, `DIN`, `DOUT`, `CS`, `DRDY`, `RESET`, `START`, `GND`, `CLK` |
| Clock | External 1.5–2.25 MHz; bench 2.048 MHz; 500 samples/s is f_CLK / 4096 |
| Gain and reference | Gain 24, internal 4.5 V reference, bias amplifier off |
| Start-up | tPOR 2^18 clocks; reference settles in about 150 ms |

"One footprint cannot take both the ADS1299 and the MAX30011" (PEND L764). Decision step 3 there may put the converter on its own small board, which would decouple the PAN outline from the chip choice.

### 3.4 Still undefined

- Outline, thickness, layer count, stackup, mounting and keep-outs.
- Connector parts and pinouts for the tails, the EEG lanes and the boss.
- Analog and digital supply rails, regulators and grounding split. The ADS1299 analog supply appears nowhere.
- SPI pin list to the hub: chip selects, `DRDY`, clock rate, levels and isolation.
- Converter clock source, and synchronisation of three devices at T2.
- Number of post-ADC digital conductors through the boss. No pin count in SHELL2 or HUB includes them [inference from HUB L1372–1376, L1736–1739].
- tES driver location and interface pins.
- Where the EEG analog return and tail pin 12 `SHLD` terminate.
- Thermal budget. The inter-bowl gap is stagnant air at 0.231 m²K/W, and the claim that it is "out of the scalp thermal path" is "not established" (SHELL2 §10.3 L1832–1843). PAN silicon adds heat to it [inference].

## 4. Electrode and pod mechanics

### 4.1 T1 pod on the tile [T]

| Item | Value | Status | Source |
|---|---|---|---|
| Electrodes per T1-B tile | Two: `ELEC` (record and stimulate) and `ELEC_REC` (record only), inside one shared shield | [decided] by the principal, 2026-09-23 (P-1, P-6) | EEGNET §0; `OI-MMSOCK-12` closed 2026-12-11, PEND L901 |
| Why two | One contact cannot record and stimulate at the same time | [decided] | NP-FW-MMSOCK-001 §3.4, via EEGNET §0 |
| Pod diameter | **Not specified** | [open] `OI-HEXTILE-05`; it is also the registration budget, `OI-EEGNET-16` | EEGNET §1.4 |
| Pod diameter candidates | ⌀11.4 mm (offset up to ±14.5 mm, 84 emitters left); ⌀19.0 (±10.7, 72); ⌀26.6 (±6.9, 54); ⌀34.2 (±3.1, 30) | Candidates only | EEGNET §1.4 |
| Multi-pod option | Four ⌀11.4 mm pods at 14.51 mm radius, 20.5 mm apart, 29.0 mm on the diagonal, 62 to 63 emitters left | Not adopted | EEGNET §1.7.1, §1.9.1 |
| Pod travel | ±12 mm, spring-decoupled | [decided] | CLAUDE §4.4; HWD §4.4 L119; EEGNET §1.1 |
| Travel needed | Mean head radius runs 82.8 to 98.7 mm over 520 to 620 mm heads, a 15.9 mm spread | Computed; leaves about −4 mm radial margin at the smallest head, unresolved | EEGNET §1.1 |
| Contact force | 80 to 120 g per pod, whether or not that pod is selected | Stated | MOD §3 L38–44; EEGNET §1.10.7 L1062–1063 |
| Total force | Nine tiles: 0.7 to 1.1 kg with one pod each; 4.3 to 6.5 kg with six | Computed | EEGNET §1.10.7 L1063–1064 |
| Spring rate, spring part, free length | Not specified | | |
| Contact material | Ag/AgCl, semi-dry, hydrogel | [decided] | MOD §3 L38–44 (semi-dry, hydrogel); EEGNET §1.8.3 L714 (Ag/AgCl) |
| Contact diameter and area (T1) | Not specified | [open] | MOD §3 L38–44 |
| Compliant body | Shore 30A silicone | Stated | HWD §4.4 L119 for the tile pod; EEGNET §2.3 L1138–1140 for the net |

### 4.2 Tile envelope the pod must fit [T]

| Item | Value | Source |
|---|---|---|
| Hex tile | 40 mm across flats, 46 mm across vertices, 1,385 mm² face | EEGNET §1.4 |
| Active field circumradius | 20.21 mm | EEGNET §1.4 |
| Lattice | 80 sockets, 40 mm pitch, 34.64 mm row pitch | EEGNET §1.4; MAP |
| Standoff | 23 mm, [provisional] pending `REG-1` and `ACT-1` | MAP |
| Emitters left with N pods | 84 on the one-pod variant tile; 90 − 7N on a universal tile | EEGNET §1.10.7 L1060–1061 |
| Six or more pods | Keeps 53 % of emitters or fewer; PBM called "marginal" | EEGNET §1.10.7 L1067–1068 |
| Occlusion limit | 8 % or less; transmittance 97 % or more. Written for the net | EEGNET §5.1 L1401–1408 [N] |

### 4.3 Tile-to-socket contacts that carry EEG [T]

| Item | Value | Status | Source |
|---|---|---|---|
| Direction | Spring pins on the socket, flat pads on the tile (D-5) | [decided] | EEGNET §1.7.2 |
| Count | 20 contacts per socket, both tiers; it was 19 before `ELEC_REC` | [decided]; permanent once socket tooling is cut, `OI-SHELL2-09(i)` | EEGNET §0; SHELL2 §5.1.4; NP-HW-HEXTILE-001 §7.2 |
| Position of the 20th pad | Not specified | [open], HT-DRC-22 | EEGNET §1.7.3 |
| Pitch and rows | 2.00 mm; two staggered rows; longest row 10 pads, 18 mm, inside a 20.0 mm budget (`REQ-SKT-01`) | Stated | EEGNET §1.7.2–1.7.3 |
| Force | 0.3 to 0.5 N per contact; 36.0 to 60.0 N per six-tile plate at 20 contacts | [open] `OI-EEGNET-20`, `OI-SHELL2-03(b)`; blocks MECH-2 | EEGNET §1.7.2 |
| Lateral tolerance | ±0.4 mm | Stated | EEGNET §1.7.2 |
| Contact resistance | 50 mΩ or less | Stated. **Contact noise in the µV path has no limit**, `OI-HEXTILE-11` | EEGNET §1.7.2 |
| Cycles and gold | At least 500 cycles, at least 0.8 µm; elsewhere at least 1,000 and at least 0.5 µm | Conflict, see §7 | SHELL2 L785–786, L1822 against L1872–1873 |
| Make order | Ground and shield first, power next, µV electrode last | Proposal only | EEGNET §1.7.2 |
| Rotation | About 2.5° today, about 1.4° with an edge-following ring. What the key actually holds is stated nowhere | [open] | EEGNET §1.7.3 |

### 4.4 Consumables and hydration

| Item | Value | Source |
|---|---|---|
| Hydrogel tip | Snap-off bayonet, 30 to 60 sessions | MOD §3 L38–44 |
| Hydration cap | WVTR below 0.5 g/m²/day; storage 24 months or more | MOD §3 L38–44 |
| Replacement prompt | Must be triggered by a measurement, never by the calendar | CLAUDE §2.3 |
| Tip part, supplier, bayonet geometry | Not specified | |

### 4.5 T2 wet-gel cap

| Item | Value | Source |
|---|---|---|
| Electrode | Sintered Ag/AgCl, 3.5 mm diameter, 0.0962 cm² | MOD §3 L122–127 |
| Stimulation limits | 2 mA or less and 6 A/m² or less are recorded as "not mutually satisfiable", `OI-TCAP-01`, open; it "must not reach a cap drawing" | MOD §3; PEND L1184, L1245 |
| Cap tail | 23 or 44 conductors, depending on `OI-EEGNET-07` | PEND L1245; EEGNET §6.4 L1536–1547 |

### 4.6 Fallback net [N]: geometry, only if `OI-EEGNET-01` reverses

| Item | Value | Source |
|---|---|---|
| Puck | Shore 30A dome, 80 to 120 g, 3.0 to 5.0 mm travel, hard stop at 5.0; 5.0 mm proud | EEGNET §2.3–2.4 L1138–1160 |
| Struts | 0.5 mm or less over an aperture; undyed PTFE or FEP, PET as fallback | EEGNET §2.4 L1157, §2.5 L1172–1178 |
| Clearance | 7.0 mm or more from module face to scalp at every site on the 620 mm head (NET-CAD-01). **Never done** | EEGNET §2.4 L1163–1166 |
| Sizes | One mould family, three sizes as baseline | EEGNET §3 L1240–1251 |
| Position error budget | 8.7 mm RSS | EEGNET §3 L1257–1261 |

## 5. Montage

### 5.1 Status in one paragraph

No document maps the 10-20 positions to sockets. One assignment exists: socket 74 is Oz (ZONES L180, L188). `REG-1` has not been run and still gates the lattice coordinates. A board can be drawn against the 80-socket lattice, but the site-to-socket table cannot be written yet.

### 5.2 Sites required

| Item | Value | Status | Source |
|---|---|---|---|
| T1 neurofeedback sites | Fp1, Fp2, F3, F4, C3, C4, P3, P4 (eight) | [decided] | MOD §3 L38-44 |
| T1 interlock site | Oz, for photoparoxysmal detection; makes nine sites on an 8-channel ADC (see 7.4) | [open] | MOD §3 L96; CLAUDE §4.2 |
| T2 sites | "Full 10-20 + FC3/FC4 ... + Oz ... + A1/A2"; the 21 channels are not enumerated | [open] | MOD §3 L116 |
| T2 site spacing | about 33 mm on a 40 mm lattice, so neighbouring sites often share a nearest socket | — | EEGNET §1.10.6 L1017-1018 |
| Channel selection | N4 switches any socket's `ELEC` onto 8 or 21 channels, a number set by the ADS1299 bank | [decided] | EEGNET §1.7.5 L649 |
| Binding limit at T1 | "At T1 the 8-channel ADC binds before the tile does" | — | EEGNET §8 L1734 |

### 5.3 Lattice coordinates that do exist

Frame: +x forward, +y right, +z down; origin at the ellipsoid centre in the rim plane; semi-axes 133.5 / 114.5 / 157 mm; row pitch 34.64 mm; 23 mm standoff. The file marks itself PROVISIONAL pending `REG-1` and `ACT-1`. Fields per socket: `id, row, col, x, y, xMm, yMm, zMm` (MAP header).

| Row | Arc % | Line label | Sockets | Midline socket (x, y, z mm) |
|---|---|---|---|---|
| r0 | 8.0 | Fp | 1-3 | 2 (119.13, 0, -34.43) |
| r1 | 15.8 | AF | 4-9 | none |
| r2 | 23.6 | F | 10-16 | 13 (87.38, 0, -91.14) |
| r3 | 31.5 | FC | 17-24 | none |
| r4 | 39.3 | C (precentral) | 25-33 | 29 (40.11, 0, -134.76) |
| r5 | 47.1 | CP | 34-41 | none |
| r6 | 54.9 | P | 42-50 | 46 (-26.93, 0, -142.16) |
| r7 | 62.7 | none | 51-58 | none |
| r8 | 70.5 | PO | 59-65 | 62 (-86.48, 0, -109.39) |
| r9 | 78.4 | none | 66-71 | none |
| r10 | 86.2 | O | 72-76 | 74 = Oz (-120.86, 0, -51.00) |
| r11 | 94.0 | none | 77-80 | none |

Rows and labels: ZONES L58-74. Coordinates: MAP. Only alternate rows have a midline socket (ZONES L96-100).

**Do not read the T1 sites off the row labels.** Standard 10-20 puts F, C and P at 30, 50 and 70 % of the nasion-inion arc, not at 23.6, 39.3 and 54.9 % [inference].

### 5.4 Known site conflicts

| Item | Value | Status | Source |
|---|---|---|---|
| Socket 74 against true Oz | Socket at 86.2 % of arc, O line at about 94 %, so the socket is about 18 mm anterior. True Oz is still inside the socket's active field (18 < 20.21 mm) | [provisional] | EEGNET §1.1-1.5 |
| Fp1 and Fp2 | "cannot each have their own socket" with centre-only electrodes; offsets of about ±18 mm in adjacent tiles recover both | [open] | EEGNET §1.10.6 L1032-1036 |
| Site to socket to pod table | Needs 10-20 coordinates, waits on `REG-1` (`OI-EEGNET-28`) | [open] | EEGNET §1.10.6 L1050-1053 |
| Oz gate | Needs contact impedance at a physical site (`OI-EEGNET-06`) | [open] | EEGNET §1.6; §8 L1721 |

### 5.5 Registration accuracy needed

| Item | Value | Status | Source |
|---|---|---|---|
| Target, T1 | ±10 mm, a design target, "not a clinical claim" | [provisional] | EEGNET §1.1-1.5; §3 L1263-1266 |
| Target, T2 | Tighter than T1; figure not established (`OI-EEGNET-15`) | [open] | EEGNET §1.10.6 L1008-1012; §8 L1730 |
| Ambiguity limit | ±16.5 mm | — | EEGNET §3 |
| Manual placement error, for comparison | 5-10 mm | — | EEGNET §3 L1263-1266 |
| Head-size error | about 1.6 mm; size and shape together about 3.4 mm | [provisional], 2D sagittal model only | EEGNET §1.1-1.5; `OI-EEGNET-17` L1732 |
| Seating concentricity error | about 0.9 mm per 1 mm of head displacement. A 10 mm sink gives +8.3 mm at Fp and -9.1 mm at O | [provisional] | EEGNET §1.1-1.5 |
| Concentricity requirement on the fit system | None exists; "unspecified and unmeasured" (`OI-EEGNET-14`) | [open] | EEGNET §8 L1729 |
| Coronal plane | Not computed (`OI-EEGNET-17`) | [open] | EEGNET §8 L1732 |
| Net fallback budget [N] | 4 / 5 / 5 / 3 mm, 8.7 mm RSS; anchored at nasion, inion, preauriculars | [provisional] | EEGNET §3 L1257-1261; §2 L1125-1129 |

Seating concentricity is the largest single term: a 10 mm sink uses almost the whole ±10 mm budget. It lands on the CAD fit system, not on the electrode board.

### 5.6 How the pod pattern changes the montage

| Pattern on tile | Mean sockets in reach | % single socket at ±10 mm | % single socket at ±15 mm |
|---|---|---|---|
| Centre only | 1.00 | about 100 | 98.0 |
| Ring of 5 | 1.17 | 83.9 | 48.8 |
| Centre + ring of 5 | 1.26 | 75.4 | 35.3 |
| Centre + ring of 7 | 1.33 | 68.7 | 30.2 |

Source: EEGNET §1.10.6 L1025-1030.

- Centre + ring of 7 has a covering radius of 9.4 mm, so 0.6 mm of margin to ±10 mm (EEGNET §1.10.6 L1011-1012).
- `OI-EEGNET-27`: p95 is 7.4-10.3 mm against a 9.4-17.3 mm worst case over nine sites (EEGNET §8 L1740).
- One universal tile (option B) is one part. Site-specific tiles (option A) are 7-8 types that touch and sight cannot tell apart (EEGNET §1.10.8 L1077-1080).
- `np_module_map_check_placement()` checks element type only. A tile of the wrong geometry passes silently, socket 74 included (`OI-EEGNET-26`, EEGNET §1.10.8 L1082-1089).
- The build map that would record which pod sits where has no home (`OI-EEGNET-24`, EEGNET §1.10.8 L1091-1098).

### 5.7 Status of `REG-1`

| Item | Value | Source |
|---|---|---|
| Run? | **Not run. Still gating.** | PEND L111, L156; DONE L113, L118, L122 |
| What it gates | Lattice coordinates; the clinical-03 evidence-grade claim; `OI-SESPWR-01` | PEND L156; ZONES L39-47; EEGNET §1.9.2 |
| `ACT-1` | Also gates the lattice; no PEND entry | DONE L122, L162; ZONES L45 |
| `NET-1` [N] | 33 head-forms, then n = 25 per size | EEGNET §3 L1294-1311 |
| `NET-2` | PD2 albedo ranging, fail-closed; does not close `REG-1` | EEGNET §4 L1322-1349, L1367-1372 |

## 6. EMI and safety

### 6.1 DRL and shell bonding

| Item | Value | Status | Source |
|---|---|---|---|
| Shell bond | Shell bonded to the EEG DRL output, used as an active shield | [decided] | HWD §4.3 L80; CLAUDE §4.3 |
| Driver, bond point, series resistor, current limit | Not specified | — | — |
| DRL in the hub document | Not mentioned | — | HUB (search of whole file) |
| Electrode lane guard | Short analog path (REQ-EMI-01); continuous DRL-driven guard plane over the N4 lanes (REQ-EMI-02). Conflicts with REQ-EMI-10, see 7.3 | [decided], contradicted | SHELL2 §9.1 L1651-1652 |
| `ELEC_SHLD` | DRL-driven shared shield at the socket | [decided] | SHELL2 §5.1 L777 |
| `AGND` | N3 return, separate from `PGND`, star point at the controller | [decided] | SHELL2 §5.1 L775 |
| Net guard sheath [N] | Carbon-loaded, DRL-driven | [provisional] | EEGNET §2 L1172-1178; §6 L1551-1557 |
| TMS coil site | Non-conductive CFRP window in the shell | [decided] | CLAUDE §4.3 |
| Electrical return through structure | No LED or tES return through shell, shield, mu-metal or DRL structure (REQ-EMI-08, DRC-18) | [decided] | SHELL2 §9.4 L1708; §11 L1884 |

### 6.2 PBM coupling into the EEG

| Item | Value | Status | Source |
|---|---|---|---|
| PBM to EEG separation | 15 mm "is not achievable"; the real gap is about 2-3 mm of laminate. The < 5 µVpp limit is kept (DRC-16) | [decided] | SHELL2 §9.1 L1642-1658; §11 L1882 |
| Why filtering fails | PBM modulation is 0.5-100 Hz, inside the EEG band. PWM carrier about 20 kHz. Filtering at the tile would need 15.6 mF | — | SHELL2 §9.2 L1664-1675 |
| Power loop geometry | `VLED+` and `PGND` broadside, dielectric ≤ 0.2 mm, loop ≤ 25 mm² (REQ-EMI-06) | [decided] | SHELL2 §9.3 L1701 |
| Size of the effect | Same layer, 5 mm apart: about 1,000 mm², 0.95 µT. Broadside at 0.1 mm: about 20 mm², 19 nT | — | SHELL2 §9.3 L1679-1684 |
| LED return | Only in the paired `PGND` (REQ-EMI-07) | [decided] | SHELL2 §9.3 L1702 |
| N1 topology | Tree (REQ-EMI-09, DRC-19) | [decided] | SHELL2 §9.4 L1709; §11 L1885 |
| Timing | Bus and pulse edges phase-locked to sampling, with sense-quiet windows (REQ-EMI-03); no dithered PWM (REQ-EMI-04) | [decided] | SHELL2 §9.5 L1723-1724 |
| Self-field | Feed-forward subtraction (REQ-EMI-05 as used in §9.5) | [decided] | SHELL2 §9.5 L1725 |
| Additions to L1 | No guard pours, ferrites, shield cans or CFRP without fluxgate requalification (REQ-EMI-10) | [decided] | SHELL2 §9.5 L1731 |
| Map rebuild | Recalibrate (REQ-EMI-11) | [decided] | SHELL2 §9.5 L1732 |
| Hub quiet window | HUB-REQ-C03, DRC-C14 | [decided] | HUB §5 L737-740; §12 L1920 |
| Boost loop | Bandwidth ≥ 10 × the highest PBM PWM frequency (HUB-REQ-C04). Otherwise 2-40 Hz ripple "could masquerade as an EEG entrainment response" | [decided] | HUB §7.4 L1333-1338; SHELL2 §5.4 L1208-1211 |
| Boost converter near the PAN | Would cut cavity margin from 23.6 to 3.6 dB | — | HUB §7.4 L1319-1331 |
| Residual path | PBM bus current in band is "irreducible"; the control is loop area. Noise can still reach the front end through shared supply and ground | [open] | HUB §7.4 L1311-1317; PEND L756 |
| Internal shield | N1-N5 all run inside the Faraday envelope, so the shell does not protect electrodes from the internal bus | — | SHELL2 §9.6 L1736-1746 |
| Firmware measures | TMS-gated cancellation, adaptive notch, Helmholtz subtraction from the EEG | [decided] | HWD §4.3 L82 |
| Attenuation figures | Design targets only; `EMF-1` has never run | [open] | HWD §4.3 L84; CLAUDE §4.3 |

### 6.3 Electrical stimulation on the EEG electrodes

| Item | Value | Status | Source |
|---|---|---|---|
| Shared conductor | `ELEC` records EEG and carries tES: ≤ 2 mA T1, ≤ 4 mA T2 | [decided] | SHELL2 §5.1 L776, L1099 |
| What a tile may stimulate | tACS only, and only where the pod area fits 40 µC/cm² per phase (about 8-10 Hz and up at 1 mA) | [decided] | EEGNET §0 |
| T1 tDCS | Pads outside the lattice (P-1). No T1-B pod can carry a shipped tDCS protocol under 150 mC/cm² | [decided] | EEGNET §0, citing NP-FW-MMSOCK-001 §3.6.2 |
| Selector gate | Closed only with `SAFE_EN[n]` and the all-seated enable (REQ-SKT-02) | [decided] | SHELL2 §3.5 L595; §6 L1343-1346; §6.1 L1357-1362 |
| `ELEC_REC` | Record position; has no path to tES | [decided] | SHELL2 §3.5 L596-600 |
| Partly seated tile | Can answer I2C while its electrode contacts are marginal | — | HUB banner L148 |
| `SEAT#` | Last contact to mate, 1 kΩ to `PGND` | [decided] | SHELL2 §5.1.3 L728-729 |
| Watchdog | Removes cluster rails in < 50 ms | [decided] | SHELL2 §11 L1880; CLAUDE §4.2 |
| Charge ceilings | 150 mC/cm² per session (DC); 40 µC/cm² per phase (charge-balanced). Safety MCU enforces them; an undeclared waveform class is never granted | [decided] | CLAUDE §3, §4.2 |
| Switch current rating for tES | Unresolved | [open] | PEND L1245 (`OI-HUB-C16` residual) |

### 6.4 Photic interlock

The photoparoxysmal detector on Oz is not built (`OI-FWHUB-29`); target < 200 ms. Until it exists the goggles refuse photic driving at 1-65 Hz (CLAUDE §4.2). The presence primitive is Class C, < 200 ms, and blocks T2 visual and all tES (`OI-EEGNET-06`, EEGNET §8 L1721). Extending the safety heartbeat frame is constrained: 66 bytes, zero spare (EEGNET §1.7.5; L1800).

### 6.5 Limits stated only for the net fallback [N]

None of these has a counterpart for the tile path.

| Item | Value | Source |
|---|---|---|
| Creepage | ≥ 25 mm (REQ-NET-08) | EEGNET §5 L1448 |
| Leakage resistance | ≥ 10 MΩ dry, ≥ 100 kΩ after sweat soak (REQ-NET-09) | EEGNET §5 L1449-1450 |
| Impedance matrix | Safety MCU measures it before tES enable (REQ-NET-10); threshold not specified | EEGNET §5 L1451-1454 |
| TMS pickup | dB/dt about 5 × 10³ T/s, about 1 V in 2 cm² | EEGNET §5 L1461-1463 |
| Electrode heating | ≤ 2 °C rise (REQ-NET-11) | EEGNET §5 L1465 |
| Magnetic parts | No ferrite or saturable parts; no nickel underplate, gold over palladium; remanent moment ≤ 1 nAm² (REQ-NET-04) | EEGNET §5 L1435-1437, L1466 |
| Shield film | No continuous metallic film | EEGNET §5 L1439 |
| T2 line impedance | Record ≥ 5 kΩ during TMS; stimulation < 50 Ω | EEGNET §6 L1536-1537 |

### 6.6 Patient protection: not specified

No source read gives any of these: patient leakage current limit, isolation barrier, patient fault-current limit, applied-part classification, defibrillation protection, electrode ESD protection, ADC input protection while tES runs, or isolation between the tES source and the ADS1299. HUB §6 does not cover EEG at all. Two near misses: SHELL2 §10.1 L1774 lists ESD parts with the bus pull-ups and address straps, not for electrodes; EEGNET §6.4 L1531-1533 says series resistance limits fault current if a T1 tES driver fails, but sets no limit.

## 7. Contradictions between documents

### 7.1 Where the ADS1299 bank sits

**Verdict: the location is consistent. Every design statement puts the bank at the PAN on L1 (the inner bowl), and none puts it on the hub board.**

| Source | What it says | Citation |
|---|---|---|
| Shell | "the analog path is still muxed at the cluster and digitised at the PAN" | SHELL2 §3.2 L402-403 |
| Shell | PAN digitising "keeps electrode analog off the parting plane entirely" | SHELL2 §3.5 L583-585 |
| Shell | "The bank sits at the **PAN on L1**, not on the Hub PCB" | SHELL2 §7.1 L1488 |
| Hub | "accepted, and it is the better placement. It keeps the µV electrode lanes from crossing the parting-plane boss" | HUB §7.4 L1377-1379 |
| Hub | Hub text treats the bank as off the board | HUB banner L187-189; §7.5.1 L1504 |
| EEG net | Same placement | EEGNET §6.2 L1501-1502 |

Two leftovers:

- `OI-SHELL2-10` still reads "Decide whether the ADS1299 bank sits at the PAN (assumed) or the Hub PCB" (SHELL2 §12 L1916). It waits on Hub PCB Rev C to confirm. [open]
- HUB §6 is the photodiode front end (TIA and gain switching), not the EEG front end (HUB §6 L798-915). The hub's EEG placement text is in §7.4 and §7.5.

What is **not** consistent is which conductors cross the parting plane once the bank is at the PAN. See 7.2.

### 7.2 Conductors crossing the parting-plane boss

| Topic | One side | Other side | Consequence |
|---|---|---|---|
| Electrode analog (N4) | Does not cross the boss (HUB §7.4 L1377-1379; SHELL2 §3.5 L583-585) | N4 is still counted in the 12-conductor tail "N1+N2+N4+N5 only" at the parting plane (HUB §7.4 L1372-1376, §8 L1736-1739) | With the bank at the PAN, N4 should leave that count [inference] |
| EEG in the tail pins | "216, EEG included" (SHELL2 §5.3 L1163) | EEG is not in the tail (SHELL2 §5.2 L1152) | Pin map cannot be drawn until settled |
| Where tails end | At the PAN (SHELL2 §8 L1601-1602) | "each cluster must terminate at the hub individually" (SHELL2 §7.1 L1480, §7.1a L1518) | Decides whether the PAN is a wiring hub or only the EEG digitiser |
| Tail conductor count | 12 (SHELL2 §7.1a L1502-1507) | 11 (SHELL2 §12 L1915) | 18 clusters, so one conductor is 18 pins |
| Parting-plane total | ≤120 (HUB §12 L1919) | 216 or 240 (HUB §8 L1732); about 100 (HUB §3 L320) | Boss connector cannot be sized |
| Digital link PAN to hub | SPI to the hub (HUB §7.4 L1287) | Not itemised in any of the pin counts above [inference] | Add SPI, sync, supply and ground lines to the count |

### 7.3 Within the shell document

| Topic | One side | Other side | Consequence |
|---|---|---|---|
| Guard on N4 | A guard plane is called for (SHELL2 §9 L1652) | Guard pours "would itself violate that invariant" (SHELL2 §9 L1731) | Settle before the flex stackup: REQ-EMI-02 against REQ-EMI-10 |
| `REQ-EMI-05` | Used for one rule (SHELL2 §4.3 L659-662, §11 L1886) | Used for a different rule (SHELL2 §9 L1725) | Cite it with its line until renumbered |
| `SAFE_EN[n]` source | "direct from the Safety MCU" (SHELL2 §3 L308, §7.3 L1564) | "**Class B**, hub-commanded" (SHELL2 §7.1 L1484, §11 L1879) | Hub-commanded, Class B, is current (`HUB-REQ-C05`). The safety MCU holds the separate Class C permit (`HUB-REQ-C06`) (corrected 2026-12-26, check.md #12) |
| `SAFE_EN[n]` polarity | Active-high here, while the safety MCU firmware says "LOW = stimulation enabled"; "raised and not resolved" (both SHELL2 §5.1 L1112-1117) | "both read **LOW (disabled)**" while undriven, so HIGH enables (SHELL2 §11 L1879) | Settled 2026-09-25 (DONE L388, `OI-CONV-01` closed): `SAFE_EN[n]` stays active-high, LOW is safe, and each 24 V load switch conducts only on `PBM_CRANIAL_PERMIT` AND `SAFE_EN[n]` (`HUB-REQ-C06`). The older text at L1112-1117 is out of date |
| Contact life and gold | ≥500 cycles, ≥0.8 µm (SHELL2 §5.1 L785-786, §10.2 L1822) | ≥1,000 cycles, ≥0.5 µm (SHELL2 §11 L1872-1873) | Contact cannot be specified to a supplier |
| Contact count per socket | "19 and is decided" | "moved the count to 20" (both SHELL2 §12 L1909) | Use 20, see 7.5 |

### 7.4 Montage

| Topic | One side | Other side | Consequence |
|---|---|---|---|
| T1 and Oz | The photoparoxysmal interlock needs Oz (MOD §3 L96) | The T1 montage does not list Oz (MOD §3 L39) | "the 8 T1 neurofeedback sites plus Oz" (`scripts/create_np_db_005.py` L856) is nine sites, and one ADS1299 has eight channels |
| T2 count | 21 channels | The listed sites come to 22 scalp sites plus A1 and A2 [inference from MOD §3 L116] | The T2 channel list must be enumerated |
| C line position | 50 % (ZONES L84) | Row at 39.3 % (ZONES L67) | Sockets do not land on 10-20 rows |
| PO line position | 80 % (ZONES L85) | Row at 70.5 % (ZONES L71) | Same |
| A1 and A2 | Ear sites (EEGNET §1.10 L1044) | Used for nasion and inion (EEGNET §2 L1127-1128) | Do not use the second meaning as net names |
| Landmarks | "three landmark anchors" (EEGNET §2 L1121) | "four features" (EEGNET §2 L1131) | Registration jig datum count is unclear |

### 7.5 Within the EEG net document

| Topic | One side | Other side | Which to use |
|---|---|---|---|
| Electrodes per T1-B tile and contacts | One electrode, 19 contacts (EEGNET §1.9.5; §7.3 L1679, L1681) | Two electrodes, 20 contacts (EEGNET §8 L1734-1735) | Two and 20, the later decision |
| Pins freed | Three pins leave (EEGNET §7.1.2 L1584) | Frees two (EEGNET §7.3 L1674) | Not settled in the document |
| Series resistance | Every conductor ≥1 kΩ, REQ-NET-05 (EEGNET §5 L1438) | T2 stimulation path <50 Ω (EEGNET §6 L1537) | One conductor cannot do both |
| tDCS charge limit | 40 µC/cm² (EEGNET §5 L1387, L1456) | 150 mC/cm² per session for DC (CLAUDE §3) | CLAUDE §3. The 40 µC/cm² figure is per phase, for charge-balanced waveforms |
| Guard drive | "at the signal's potential" (EEGNET §6 L1554) | DRL-driven (EEGNET §6 L1551) | A DRL-driven guard is not at signal potential [inference] |
| Emitters, rings 0-3 | About 44 (EEGNET §1.7.1) | 54 (EEGNET §1.4) | Not settled |
| Emitters left on T1-B | "A 1-pod variant keeps 84 emitters" (EEGNET §1.10.7 L1060) | "90 − 7N" for a universal tile (EEGNET §1.10.7 L1061), so 83 at N = 1; the table at L955 also gives 83/90 | The two layouts differ. Neither count is stated for the two-electrode tile; the formula gives 76 [inference] |
| Cephalic index (head shape) range | "roughly 0.70–0.85" (EEGNET §3 L1272) | NET-1 head-forms are 0.72, 0.78 and 0.85 (EEGNET §3 L1294) | The narrow end, 0.70, is not tested. Net path only |
| T1-B peak power | 25.0 W per tile, 806 mW/cm² | Limit R-5 of 600 mW/cm²; alternative 18.6 W (all EEGNET §8 L1735) | Do not size N1 on 25.0 W |
| Pod travel | Pods travel ±12 mm (EEGNET §1.1 L246) | The smallest head "demands ~15.9 mm of inward travel and receives 12" (EEGNET §1.1 L248) | About 4 mm short at the smallest head. See section 4 |

### 7.6 Hub document

| Topic | One side | Other side | Consequence |
|---|---|---|---|
| Cluster controller | Open (HUB banner L221-225); "no MCU" (HUB §7.5 L1542) | An MCU on each controller (SHELL2 §3 L307-335) | Decides who drives the electrode mux |
| Boost siting | Open (HUB §7.4 L1301) | Provisionally on the hub board (HUB §7.4 L1303) | Sets how far switching noise is from the PAN |
| `AGND` and contact numbering | `AGND` at pin 15, older numbering (HUB banner L211-215) | Counts of 18, 15 and 14 (HUB §7.5 L1509-1516) | Take the socket pinout from SHELL2 only |
| Main processor | RT1062 (HUB L200, L283, L312, L721, L1282, L1380, L1915) | STM32N657 (CLAUDE §4.1) | SPI, sync and I²C assignments for the PAN must be worked out again [inference] |

Not a contradiction, but easy to misread as one: `HUB-REQ-C04` asks for a boost control-loop bandwidth of "≫ 40 Hz", explained in the same note as at least 10 times the highest PBM PWM frequency (HUB §7.4 L1333-1334). SHELL2 repeats only the "≫40 Hz" (SHELL2 §5.4 L1208). Its purpose is to keep PBM modulation off the rail at 2-40 Hz, which would sit in the EEG band (HUB §7.4 L1335-1336).

### 7.7 Other

| Topic | One side | Other side | Consequence |
|---|---|---|---|
| EEG chip | ADS1299, under a locked heading (CLAUDE §3) | Reopened by `OI-EEGNET-29`, due "before the EEG hardware is locked" (PEND L764) | Treat the part as provisional |
| ADS1299 noise | About 140 nV rms over 100 Hz (EEGNET §6.3 L1511-1517) | 0.20 µV rms (BENCH README, from TI Table 4) | Different bandwidths, so not a direct conflict. State the bandwidth with any figure |
| Pogo and mux in the electrode path | "no pogo contact and no analog mux", REQ-NET-16 (net) | The tile path has both (SHELL2 §3.2 L402-403) | The net's noise budget does not carry over to the tile path |
| `OI-HUB-C16` | Closed 2026-07-30 (HUB §11 L1888) | Open in the logs (PEND L756, L1245) | Ask the owner which is current |

## 8. Open items that block schematic, layout or CAD

PEND and DONE were searched for each item at `b24d0dc0c`. "No entry" means zero hits in that log. An item with no entry in either log is open only in its own document, so nobody reading the logs will see it.

### 8.1 Blocks the PAN and front-end schematic

| Item | Blocks | PEND | DONE |
|---|---|---|---|
| `OI-EEGNET-29`: the EEG chip. ADS1299 supply life unknown, MAX30011 is the leading alternative | PAN schematic and footprint. Due "before the EEG hardware is locked" | Open, raised 2026-12-23 (L764) | Mentioned (L1293, L1297), not closed |
| `OI-EEGNET-01`: EEG-only net, EEG and tES net, or tES deleted from T1 | "Blocks all" (EEGNET §8 L1716) | No entry | Mentioned (L214), not closed |
| `OI-SHELL2-10`: ADS1299 bank at the PAN or on the hub board (SHELL2 §12 L1916) | Whether SPI or µV lines cross the boss. HUB already accepts the PAN (HUB §7.4 L1377-1379) | No entry | No entry |
| `OI-HUB-C16`: electrode mux network N4 and its end point. HUB §11 L1888 says closed 2026-07-30, with the ADS1299 bank at the PAN | One part survives: the tES current rating through the analog crosspoint is "unresolved" | Placement at the PAN restated (L756); current rating unresolved (L1245) | No entry |
| `OI-SHELL2-15`: cluster controller schematic and the all-seated gate (SHELL2 §12 L1921) | Mux drive, `SAFE_EN` gating | Open (L128) | Narrowed 2026-12-09, "the all-seated gate is designed" (L1057, L1069) |
| `OI-HUB-C11`: hub 3.3 V and cluster-rail current budget (HUB §11 L1891) | PAN supply; the PAN is not in the budget [inference] | No entry | No entry |
| `OI-FWHUB-55`: firmware port to STM32N657 | SPI, sync and I²C pin assignment for the PAN [inference] | Open (L725, L753) | Mentioned (L1271, L1279) |
| `OI-HUB-C19`: boost converter siting | Distance from switching noise to the PAN | Mentioned (L1011, L1020), not closed | Provisional 2026-07-30, on the hub board (L195); also an EMC decision (L282) |
| `OI-EMCSMPS-03`: converter noise test, tied to the EEG chip | Filter values and the noise budget | Open (L764) | No entry |
| `OI-HUB-C15`: merge HUB with SHELL-002 and HEXTILE-001 (HUB §11 L1887) | Which document's pin map governs | No entry | Mentioned (L195, L210), open |

### 8.2 Blocks T1-B tile and electrode layout

| Item | Blocks | PEND | DONE |
|---|---|---|---|
| `OI-HEXTILE-05`: pod body diameter, and `OI-EEGNET-16`, which says it is also the registration budget | T1-B layout, stated (EEGNET §8 L1731) | `OI-HEXTILE-05` open (L897, L902). `OI-EEGNET-16` no entry | No entry for `OI-EEGNET-16` |
| `OI-EEGNET-23`: several manufactured pod-count variants, or one tile that selects its pods | T1-B layout, stated (EEGNET §8 L1737) | No entry | No entry |
| `OI-EEGNET-19`: two electrodes per T1-B, 20 contacts, shared DRL-driven shield | T1-B layout and pad CAD (EEGNET §8 L1734). Decided in part on 2026-09-23 | L899, L901 | L1129 |
| `OI-HEXTILE-02`: 660 and 808 nm emitters not selected | Space left round the pods | Open (L241, L381) | L205, L211 |
| `OI-HEXTILE-20`: the 25.0 W tile peak may break the 600 mW/cm² limit R-5 (EEGNET Rev 4 banner L130) | Per-pin current, so the socket contact count that `ELEC` and `ELEC_REC` share | Open (L76, L438) | L297 |
| `OI-HEXTILE-11`: pogo contact noise on the electrode line | Socket contact choice | No entry | No entry |
| `OI-EEGNET-21`: an electrode-only tile, T1-E (EEGNET §8 L1743), depends on `OI-HFE2-10` | Whether another tile outline is needed | No entry for either | No entry for either |
| `OI-EEGNET-22`: fNIRS pair needs a third photodiode | T1-B sensor positions | No entry | No entry |
| `OI-EEGNET-04`: dose calibration may depend on net size | Net path only | No entry for `OI-EEGNET-04` | No entry for `OI-EEGNET-04` |
| `OI-TCAP-01`: electrode area of the T2 cap, declared as 0.0962 cm² | T2 cap drawing; "must not reach a cap drawing" | Open (L1184, L1245) | L239, L1059 |

### 8.3 Blocks socket, boss and shell CAD

| Item | Blocks | PEND | DONE |
|---|---|---|---|
| `OI-EEGNET-20` and `OI-SHELL2-03`: socket clamp force at 20 contacts. 6.0-10.0 N per module, 36.0-60.0 N on a six-tile plate, at an assumed 0.3-0.5 N per contact (EEGNET §8 L1735; SHELL2 §12 L1909) | Socket tooling, `MECH-2`, `RISK-22` | Open (L901, L915) | L128, L195, L1129 |
| `OI-SHELL2-02`: boss contact groups and separate returns (SHELL2 §12 L1908) | Boss tooling, `MECH-1`. "Cheap now, expensive after MECH-1" | Open (L921) | L133, L387 |
| `OI-SHELL2-12`: no working deflection range for the spring contacts (L1918) | Socket height stack | No entry | Raised, waits for a bench test (L301, L406) |
| `OI-SHELL2-13`: `SEAT#` tests one point, not the whole interface (L1919) | Seat detection | No entry | Raised (L301) |
| `OI-SHELL2-05`: tile power share, 3 W sustained against 6.25 W average and 25.0 W peak, "nowhere reconciled" (SHELL2 §12 L1911) | N1 conductor sizing, so the L1 copper and the room left for guarded N4 lanes [inference] | No entry | Mentioned (L135) for the parts estimate |
| `OI-SHELL2-09`: documents this architecture implies but does not change, among them the L1 module depth (L1915) | L1 outline | L899, L901 | L136, L196 |
| `OI-SHELL2-11`: heat from 18 cluster controllers between the bowls (L1917) | PAN thermal design; PAN heat is not in it [inference] | No entry | L195 |
| `OI-HUB-C10`, `OI-HUB-C13`: no machine-readable socket-to-cluster table (HUB §11 L1883, L1890) | Tail and N4 lane routing | No entry | No entry |
| `OI-HUB-C17`: socket tooling and carrier schematic (HUB §7.5 L1619-1620, §11 L1884) | Carrier schematic | L262 | L195, L197. Part C17c resolved 2026-08-11 |
| `OI-EEGNET-10`: inner transparent shield reopened (EEGNET §8 L1725) | Inner shell, `SEAL-1` | No entry | No entry |

### 8.4 Blocks the montage and registration

| Item | Blocks | PEND | DONE |
|---|---|---|---|
| `REG-1`: registration test | The map from 10-20 positions to sockets. Not run | Gating (L111, L156) | L113, L118, L122 |
| `OI-SESPWR-01`: no zone exists for a single 10-20 site; the finest frontal target is a 20-socket half-lobe. Blocked on `REG-1` | Any F3 or F4 target built on sockets | Open (L1103) | No entry |
| `OI-EEGNET-14`: seating concentricity. The dominant term, about 0.9 mm of landing error for each 1 mm of head displacement (EEGNET §8) | Fit-system CAD | No entry | "blocking measurement" (L214) |
| `OI-EEGNET-15`: one ±10 mm tolerance, or one per modality | T2 accuracy target | No entry | No entry |
| `OI-EEGNET-17`: the coronal plane is not modelled | Landing error off the midline | No entry | No entry |
| `OI-EEGNET-24`, `-26`: no build map, and the placement check cannot express a pod count | Assembly data | No entry | No entry |
| `OI-EEGNET-27`, `-28`: pattern fit for the real montage, and whole-montage assignment | Which sockets get T1-B. `-27` waits for `REG-1` | No entry | No entry |
| `ACT-1` | The socket lattice, and so any moulded part made per socket | No entry | L122, L162 |
| `OI-COST-01`: tile population per configuration never decided | Quantity of T1-B | Open (L1115) | L211 |

### 8.5 Safety and test items that shape the hardware

| Item | Blocks | PEND | DONE |
|---|---|---|---|
| `OI-FWHUB-29`: photoparoxysmal detector on Oz, not built | Oz must be a recorded channel | Open (L713, L715) | L484, L485 |
| `OI-EEGNET-06`: new presence signal for the photoparoxysmal and tES gates, Class C, under 200 ms (EEGNET §8 L1721) | "Blocks T2 visual + all tES" | No entry | No entry |
| `OI-EEGNET-07`: is TMS at the same time as full 21-channel tES required? It doubles the T2 tail | T2 conductor count | Open (L1245) | L239 |
| `OI-HUB-C12`: cluster-bus noise against the EEG noise floor (HUB §11 L1892) | `EMF-1`; bus and N4 spacing | No entry | No entry |
| `OI-SHELL2-07`: fluxgate self-field budget for the N1 bus | `EMF-1`, `EMF-2` | No entry | No entry |
| `OI-SHELL2-06`: bus dwell time against the closed-loop rate | Bus-quiet window during EEG sampling [inference] | No entry | No entry |
| `OI-HUB-C20`: safety MCU package | Hub board layout | No entry | Open (L206, L391) |
| `OI-HUB-C22`, `-C23`: vault feed switch and its read-back | Hub and cluster boards, `RISK-SHELL-03` | No entry | Open (L388, L391) |
| `OI-EEGNET-08`: bezel thermal model with a net fitted (EEGNET §8 L1723) | Net path only, `THERM-1` | No entry | No entry |

### 8.6 Closed, listed so nobody reopens them

| Item | Result | Source |
|---|---|---|
| `OI-SHELL2-01` | N1 is 24 V | SHELL2 §12 L1907 |
| `OI-EEGNET-25` | Pod-pattern coverage computed | EEGNET §8 L1739 |
| `OI-MMSOCK-12` | Closed 2026-12-11 | PEND L901; DONE L370, L374 |
| `OI-MMSOCK-01` | T1 tES goes on pads outside the lattice; T1-B stimulates only for tACS where a pod fits. Decided 2026-09-23 | PEND L897 |
| `OI-MMSOCK-09` | Two electrodes per T1-B, decided 2026-09-23. Its part (b), the stimulation artifact at the recording pad, stays open (EEGNET §8 L1734) | PEND L899 |
| `OI-CONV-01` | `SAFE_EN[n]` polarity resolved 2026-09-25 | DONE L388 |

## 9. What is missing

Each line is something a schematic, layout or CAD session needs and that I did not find in the sources read. The citation shows where the gap appears, or the nearest text. "Search" means a text search of the sources in the brief, with no hit.

### 9.1 PAN board

| Missing | Evidence |
|---|---|
| A specification for the PAN itself. No document defines it as a board; it appears only as a network end point | SHELL2 §3.5 L583-585; HUB §7.4 L1377-1379 |
| Outline, thickness, stackup, mounting, weight and thermal budget | Not specified. Search |
| Connectors and pinout, on both the shell side and the hub side | Not specified. Search |
| Supply rails, regulators and current budget. Neither the hub budget (`OI-HUB-C11`) nor SHELL2 mentions the PAN's supply | HUB §11 L1891 |
| ADS1299 count, variant, package, gain, analog supply voltages and clock source for the product | Only bench settings exist (section 3) |
| SPI pin list, and the count of post-ADC conductors through the boss | SPI is named at HUB §7.4 L1287; no pin count itemises it (section 7.2) |
| An ADS1299, reference or DRL line in a parts list. The PAN has one line only, lumped with the tails: "Cluster tail flex + PAN, 1 set" | SHELL2 §10.1 L1785 |

### 9.2 Electrode lanes

| Missing | Evidence |
|---|---|
| N4 bundle: conductor order, width, spacing, guard capacitance limit, connector and spares | SHELL2 §3.5 L574-610 |
| Mux part and on-resistance: "Not chosen here". Only leakage is bounded, below 1 nA, with no temperature given | SHELL2 §3.5 L574-608; SHELL2 §11 L1893 |
| Current rating of that mux for tES | PEND L1245, "unresolved" |
| Where N4 returns, and what terminates tail pin 12 `SHLD` | Pin list at SHELL2 §5.2 L1138-1150 |
| Contact-impedance limit and total input-referred noise limit | Not specified. Search |
| A CMRR figure. The only rule is "CMRR within ADS1299 spec" | SHELL2 §11 L1893 |
| Threshold for the impedance-check matrix | Not specified. Search |

### 9.3 Reference, DRL, protection and isolation

| Missing | Evidence |
|---|---|
| DRL amplifier part, place and drive-current limit | Not specified (section 1) |
| How the DRL and reference electrodes reach the head on the tile path | Not specified. The net path has them (section 4) |
| Shell-to-DRL bond point and series resistor | Bond is required (HWD §4.3; CLAUDE §4.3); no drawing or value |
| ESD parts, input RC filter, patient fault-current limit | Not specified (section 6.6) |
| Patient isolation barrier: where it sits, and its rating | Not specified (section 6.6) |
| tES driver place and pins | Not specified in these sources. `OI-TACSDRV-01` lists the PAN as one option for the T2 stage (PEND L1245) |

### 9.4 Electrode and tile mechanics

| Missing | Evidence |
|---|---|
| T1 electrode pad diameter and pod body diameter. "is unspecified anywhere in the document set" | EEGNET §7 L1595-1596; `OI-HEXTILE-05` |
| Where the second pod sits on T1-B | EEGNET §8 L1734 |
| Position of the 20th socket contact, `ELEC_REC` | HT-DRC-22, "in CAD" (PEND L901; EEGNET §8 L1734) |
| Force and travel for a pod at the smallest head, where travel is about 4 mm short | EEGNET §1.1 L246-248 |

### 9.5 Montage and registration

| Missing | Evidence |
|---|---|
| A table from 10-20 positions to sockets, with coordinates | Not specified; waits for `REG-1` (section 5) |
| A run of `REG-1` | PEND L111, L156 |
| A concentricity requirement for the fit system | `OI-EEGNET-14`: "unspecified and unmeasured" |
| Registration accuracy for T2 | One ±10 mm figure for every use (`OI-EEGNET-15`) |
| The 21 T2 sites written out against connector pins | Not specified. Search |

### 9.6 Alternative EEG chip and bench data

| Missing | Evidence |
|---|---|
| Production-life information for the ADS1299 | PEND L764 |
| MAX30011 figures read from its datasheet, how two four-channel chips are synchronised, and supply power | DONE L1297, "figures not yet read at source" |
| Bench data. The ADS1299 bench folder holds code and a purchase list only; nothing has been measured | BENCH README, "Not yet run on hardware" |

### 9.7 Not covered by this review

- Documents outside the brief that these notes point to were not read: `docs/np_fw_mmsock_001.md`, `docs/np_emc_smps_001.md`, `docs/np_hw_tacsdrv_001.md`, `docs/np_hw_hextile_001.md`. Statements about them are second-hand, through the cited source.
- SHELL2 was read only for the PAN, electrode routing and leakage, as the brief asked.
- Socket pins, cluster controller and shell CAD are in the sibling notes `B-tile-socket.md`, `C-controller-shell-wiring.md` and `D-mechanical.md`. This file was not reconciled with them.
- Costs were left out.
