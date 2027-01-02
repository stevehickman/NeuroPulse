# A. Control hub, power tree and safety lines

Read at commit `b24d0dc0c`. Extraction only, no design. "(inference)" marks what the documents do not state. "Not specified" means no source was found. Costs are left out.

Peripheral names such as LPI2C and LPADC describe the retired i.MX RT1062 (`OI-FWHUB-55`). `[CFG: …]` is `firmware/safety_mcu/include/np_safety_config.h`; `[PROTO: …]` is `np_safety_protocol.h` beside it.

**Superseded 2026-12-26 (the principal, `OI-HUB-C25`): a 13th tail conductor carries `PBM_CRANIAL_PERMIT`, so the tail is 13 pins, 234 at the hub and 260 at 20 positions; the 12 → 11 reduction is closed, not taken. Every 12-pin, 216 and 240 figure in these notes predates that.**

**Read these five first**

1. **Settled 2026-12-26 (the principal, `OI-HUB-C25`): conductor 13 of each tail carries the permit, and the hub drives `SAFE_EN[n]`.** As read: the permit signal has no wire. Every cluster switch needs `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]`, but the 12-pin tail lists only `SAFE_EN[n]`, and older rows still say the safety MCU drives that, where the latest text says the hub does. Settle this before choosing the connector. [NP-HW-HUB-001 §7.2.5, §7.2.2; NP-DRV-SHELL-002 §5.2, §7.1]
2. Losing USB-C power is an undesigned fault. There is no battery, the 22 F supercapacitor has no stated rail voltage or hold-up time, and no PD sink or inrush part is named. [NP-PWRSRC-001 §10.1, §10.4]
3. Isolation from the USB-C supply to the patient outputs is undecided, with no creepage, clearance or leakage figure for the hub. [NP-PWRSRC-001 §9.3]
4. The safety MCU has no package, and its provisional pin list clashes with itself: the impedance inputs sit on the SPI pins. Its stated ~25 I/O leaves out the impedance inputs. [NP-HW-HUB-001 §7.2.3, §7.2.6; firmware/safety_mcu/include/np_safety_config.h]
5. The hub board has no outline, height limit, mounting or port list, and no accessory connector is chosen. [NP-TOOL-HUB-001 §2, §7]

**Coverage.** Read in full or by section: the hub document, hardware-detail §4.1 to §4.5 and §4.7, the hub-facing parts of the shell, core-supply, enclosure, power-source and power-thermal documents. Searched only: the hub firmware document, the firmware tree, both status logs and the accessory documents. Not read: the archived Rev 2 hub design (Appendix A), and the cooling and CFD studies beyond a search for hub figures.

## 1. Parts

- **Main MCU: STM32N657**, qty 1. Part decided (principal, 2026-12-22). Package **provisional X0, VFBGA264** (principal, 2026-12-23), not locked; some packages cannot use the eMMC (`OI-FWHUB-56`). Silicon revision provisionally X only; the part number does not show it, so the order must state it. Only N655/N657 have the SAES needed for the RPMB key; N645/N647 do not. [hardware-detail §4.1]
- **Safety MCU: STM32G071** (not G031, whose 8 KB SRAM is too small), qty 1, 64 MHz Cortex-M0+, 36 KB SRAM, 128 KB flash. Decided. [hardware-detail §4.1]
- **eMMC: 8 GB industrial**, SLC cache, 30,000+ P/E, qty 1. Part number: not specified in this section. [hardware-detail §4.1]
- **Radios: BT 5.3 LE Audio + Wi-Fi 6**, antennas in the control hub, single rear toggle. Part number: not specified in this section. [hardware-detail §4.1]
- **22 F supercapacitor**, in the hub; absorbs LED duty-cycle transients, sized to allow 50% ageing over 5 years. [hardware-detail §4.5]
- **Hub NTC**, read only by the safety MCU as its hub thermal cutoff. The supercap-ageing use is specified, not built (`OI-HUB-C24`): no SPI frame carries a temperature to the main processor. [hardware-detail §4.5]
- **PCA9615-class I2C-to-differential transceiver**, on the hub PCB. [NP-HW-HUB-001 §3.1, §5.1]
- **Inverting buffer** on the hub PCB: safety MCU `PBM_CRANIAL_EN#` (active-low, pull-up) in, `PBM_CRANIAL_PERMIT` (active-high) out. [NP-HW-HUB-001 §3.1, §7.2.5, HUB-REQ-C06]
- **Not on the hub PCB:** per-socket TIA, ADC, muxes, DG2788A gain switch, PCA9548A, LED drive. These are on the inner-bowl cluster controllers. "the hub PCB has no per-socket signal of any kind". [NP-HW-HUB-001 §3.1]

- Cluster board: one universal SKU, capacity 8 sockets, populated to the cluster shape; a 7-tile flower uses 14 of 16 mux channels and 7 of 8 I2C channels. Decided [NP-HW-HUB-001 §4.4]
- Cluster board + clamp + sockets is one field-replaceable unit [NP-HW-HUB-001 §4.4]
- SUPERSEDED for sizing (use 18, see heading 2): the older controller count by socket count at 8 per cluster: 30 sockets → 4, 42 → 6, 80 (v1 lattice, PROVISIONAL) → 10, 128 (`NP_HEXMAP_MAX_SOCKETS`) → 16; with 7-tile flowers, 19 at 128 sockets [NP-HW-HUB-001 §4.1]
- Per cluster controller: PCA9548A I2C mux, 16:1 current mux for PD1/PD2, one shared TIA with DG2788A gain switch, 8:1 mux + ADC for NTC. See heading 7 for what moved onto the tile [NP-HW-HUB-001 §3.1, §3.4]
- Hub PCB carries no per-socket footprint, no per-socket net, and no constant derived from `n_sockets`. Decided [NP-HW-HUB-001 §4.3]

- Tier 0 I2C-to-differential transceiver: PCA9615-class, one at each end of the hub-to-inner-bowl link (one pair, or four; see heading 7). Provisional class, no final part number. [NP-HW-HUB-001 §5.1]
- PCA9548A 8-channel I2C mux: 18 on the cluster controllers plus 4 on the hub. [NP-HW-HUB-001 §5.2, §7.4]
- Tier 2 pull-ups: 2 × 4.7 kΩ on each cluster controller's local master segment; per-channel pull-ups only if a socket FPC stub proves too capacitive at bench (OI-HUB-C04). [NP-HW-HUB-001 §5.3]
- Hub-side pull-ups: one pair on the segment from the main MCU I2C pins to the transceiver. [NP-HW-HUB-001 §5.3]
- Cluster controllers: 18 at the v1 lattice, from the mirror-symmetric clamp partition of NP-HW-HEXTILE-001 §8.2.1, not ceil(n/8); "up to 16" was retired at Rev 5. [NP-HW-HUB-001 §5.2]

- PD multiplexer, one set per cluster controller: requirement 16:1, low-leakage CMOS, single 3.3 V supply, Ron ≤ 4 Ω, off-leakage ≤ ±5 nA at 85 °C, charge injection ≤ 5 pC. Baseline 2 × TI TMUX1308-class 8:1 (±1 nA typ, dual-sourceable); single-package alternative ADI ADG706. OPEN, `OI-HUB-C02` (leakage and charge-injection bench). [NP-HW-HUB-001 §6.2]
- TIA: one per cluster controller, shared by 16 PD channels (8 sockets × PD1/PD2), muxed as currents ahead of the amplifier at the virtual-ground node; signal 27–72 µA. Amplifier part number: not specified in this section. [NP-HW-HUB-001 §6.2]
- Gain switch: DG2788A, 1 per cluster controller, so 18 at the provisional v1 lattice. "One per cluster" is the specification; the count moves with a `REG-1` re-cut. Section A switches the shared TIA gain, section B is reserved. Rf 47 kΩ / 22.1 kΩ. Decided part, provisional count. [NP-HW-HUB-001 §6.3]
- TIA amplifier: zero-drift CMOS, MCP6V51 / OPA378 class suggested, offset ≤ 200 µV; a class is named, no part is selected: provisional. [NP-HW-HUB-001 §6.4]
- Offset error at Rf 22 kΩ and 27 µA falls from ~0.17 % (1 mV part) to ~0.03 % with a zero-drift part. [NP-HW-HUB-001 §6.4]
- DG2788A section B stays reserved for a possible third gain step. [NP-HW-HUB-001 §6.5]

| Part | Function | Qty | Package | Status | Source |
|---|---|---|---|---|---|
| Safety MCU, STM32G071 | Owns every stimulation enable line | 1 | not specified (the UFQFPN32 named elsewhere is the cluster MCU, a different part) | part decided; package open (OI-HUB-C20) | [NP-HW-HUB-001 §7.2.3] |
| Inverting buffer, active-low in, active-high out | Turns `PBM_CRANIAL_EN#` into `PBM_CRANIAL_PERMIT` for all 18 cluster boards | 1 logical buffer | part number not specified | function decided (HUB-REQ-C06) | [NP-HW-HUB-001 §7.2.5] |
| Series switch on the 24 V vault feed | Second, independent cut of all cranial PBM power, driven by `VAULT_FEED_EN` | 1 | part number, rating not specified | function decided (HUB-REQ-C07) | [NP-HW-HUB-001 §7.2.6] |
| Per-cluster 24 V high-side load switch | Conducts only when `PBM_CRANIAL_PERMIT` AND `SAFE_ENn` are both HIGH | 18 | on the cluster controller board, not the hub | decided | [NP-HW-HUB-001 §7.2.5] |

- The safety MCU runs at 64 MHz from its internal HSI16 oscillator through the PLL. [CFG: NP_SAFETY_SYSCLK_HZ]
- No external crystal is needed for that clock (inference). [CFG: NP_SAFETY_SYSCLK_HZ]

- PCA9548A I2C mux ×4 (32-segment tree, 18 used, 14 spare). Decided by adoption of `NP-DRV-SHELL-002` §3.4. [NP-HW-HUB-001 §7.4]
- 24 V boost converter ×1, new on the hub: no controller or magnetics part named; switching frequency, switch-node edge time and hot-loop area not given (`OI-HUB-C19`). [NP-HW-HUB-001 §7.4]
- `SYNC` driver ×1; part not specified. [NP-HW-HUB-001 §7.4]

Every specific part number in HUB-001 is an open engineering decision, not a locked one [NP-HW-HUB-001 preamble, status note].
NP-HW-HUB-001 §8 carries a banner that its figures are void, because NP-HW-HEXTILE-001 D-3/D-4/D-6/D-7 moved functions on-module. Read both tables as history plus delta, not as a released BOM [NP-HW-HUB-001 §8].

### 1a. Hub PCB (Rev C delta against Rev 2)

| Function | Part | Qty | Package | Status | Source |
|---|---|---|---|---|---|
| Cluster bus I2C to differential transceiver | PCA9615-class | 2 in total: 1 on the hub, 1 at the inner-bowl end | not specified | open (banner) | [NP-HW-HUB-001 §8.2] |
| Cluster bus termination, ESD, pull-ups | not specified | not specified | not specified | open | [NP-HW-HUB-001 §8.2] |
| Host I2C segmentation mux | PCA9548A | 4, on LPI2C1-4 (RT1062 names); 32 segments, 18 used | not specified in the preamble | Rev 6 text | [NP-HW-HUB-001 preamble, Rev 6] |
| Cluster tail connector, hub side | not specified | 18 populated, 20 positions, 12 pins each | not specified | count PROVISIONAL (REG-1/ACT-1) | [NP-HW-HUB-001 preamble, Rev 6] |
| 24 V boost converter | not specified | 1 | not specified | siting on hub PCB provisional, OI-HUB-C19 | [NP-HW-HUB-001 preamble, Rev 7] |
| Removed from Rev 2: TIA gain switch | DG2788A | 5 removed | - | RETIRED | [NP-HW-HUB-001 §8.2] |
| Removed from Rev 2: I2C mux | PCA9546A | 1 removed | - | RETIRED | [NP-HW-HUB-001 §8.2] |
| Removed from Rev 2: pull-ups | - | 12 removed | - | RETIRED | [NP-HW-HUB-001 §8.2] |
| Removed from Rev 2: Rf resistors | - | 20 removed | - | RETIRED | [NP-HW-HUB-001 §8.2] |

### 1b. Inner-bowl cluster controller, per board (NOT on the hub PCB)

**Read this table with §3.3a of the shell document:** the rows marked "deleted" follow the hub document's banner, but the later shell document keeps the TIA, muxes, gain switch and ADC on this board, by principal direction of 2026-08-11 [NP-DRV-SHELL-002 §3.3a].

18 boards at the n = 80 partition; the LED drive stage is excluded from the list [NP-HW-HUB-001 §8.1, §8.2].

| Function | Part | Qty per board | Package | Status | Source |
|---|---|---|---|---|---|
| Cluster MCU | STM32G071 | 1 | UFQFPN32 | open, OI-HUB-C03 (G031 if firmware fits 8 KB) | [NP-HW-HUB-001 §8.1, §8.3] |
| 8-channel I2C mux | PCA9548A | 1 | TSSOP-24 | listed | [NP-HW-HUB-001 §8.1] |
| 16:1 PD current mux | 2 x TMUX1308-class | 2 | not specified | deleted by D-4 per banner | [NP-HW-HUB-001 §8.1, §8 banner] |
| 8:1 NTC mux | not specified | 1 | not specified | deleted per banner | [NP-HW-HUB-001 §8.1, §8 banner] |
| Zero-drift TIA op-amp | MCP6V51 / OPA378 class | 1 | not specified | deleted per banner | [NP-HW-HUB-001 §8.1, §8 banner] |
| TIA gain switch | Vishay DG2788A | 1 | SOT-23-8 | deleted per banner | [NP-HW-HUB-001 §8.1, §8 banner] |
| TIA Rf 47 kohm + 22.1 kohm, 0.1 %, <= 25 ppm/C | not specified | 2 | 0402 | falls with the TIA (inference) | [NP-HW-HUB-001 §8.1] |
| Pull-ups, address straps, decoupling, ESD | not specified | ~22 | not specified | listed | [NP-HW-HUB-001 §8.1] |
| Cluster PCB, small 4-layer + rigid-flex tail | - | 1 | - | listed | [NP-HW-HUB-001 §8.1] |

- The surviving cluster-tier function after D-3/D-4/D-6/D-7 is the electrode analog crosspoint, OI-HUB-C16 [NP-HW-HUB-001 §8 banner].
- The board count must come from the 18-cluster clamp partition, never from dividing socket count by 8 (HUB-DRC-C02) [NP-HW-HUB-001 §8 banner].
- The tier-1 cluster address strap allows 32 controllers [NP-HW-HUB-001 §8.2].
- The module UID EEPROM (24AA02UID class) is on the T1-A/T1-B tiles, not on the hub [NP-HW-HUB-001 §9.5].

### 1c. Hub blocks the firmware and accessory documents place on the hub, with no part chosen

| Function | What is stated | Status | Source |
|---|---|---|---|
| Audio codec | I²S from the hub codec over SAI, driving both the planar and bone paths | no part (`OI-AUDIOHW-14`) | [NP-HW-AUDIO-001 REQ-AUDIO-04; NP-FW-HUB-001 §8.5] |
| Audio amplifiers | All amplification is in the hub, including any high-voltage stage a piezo bone element needs; the ear cup holds passive transducers only. Decided 2026-11-09 | location decided, parts and rail open | [NP-HW-AUDIO-001 REQ-AUDIO-04a] |
| BES/tACS and tDCS output stage | One shared stimulation DAC, separate safety enables; ≤ 1 mA tACS, ≤ 2 mA tDCS | no part, no compliance voltage | [NP-FW-HUB-001 §3.1, §8, §8.3] |
| Auricular VNS stimulator | ≤ 40 mA, a stop-gap limit | no part, no compliance voltage | [NP-FW-HUB-001 §8.4] |
| Cervical VNS current source (T2) | "Stimulation current generated by NeurOne Pro (T2) hub"; the accessory holds no active electronics | no part | [NP-HW-CVNS-001 §2 A14.6] |
| Clinical tACS compliance supply (T2) | Magnetics recommended on the hub PCB; no compliance voltage exists | recommended, not decided (`OI-TACSDRV-01`, `-02`) | [NP-HW-TACSDRV-001 §4.1.1, §3.2] |
| Goggle LED driver | 108 micro-LEDs per lens, 6 zones per eye; no document names the driver or its wiring | missing | [NP-FW-HUB-001 §8.6] |
| Field-cancelling coil drivers and fluxgate front end | Harness crosses the same boss; the driver's board is not stated in the sources read | location not specified | [NP-DRV-SHELL-002 §4.3] |
| Impedance front end (safety MCU) | 1 kHz excitation, 10 kΩ reference leg "UNCALIBRATED"; no excitation source or sense amplifier specified | missing (`OI-SWCI-34`) | [NP-SW-CI-001 OI-SWCI-34; CFG: NP_IMP_*] |
| NTC divider | R25 10 kΩ, B 3950 K, 10 kΩ fixed resistor; no datasheet, no schematic | provisional | [CFG: NP_NTC_R25_OHM, NP_NTC_B_K, NP_NTC_RFIXED_OHM] |

### 1d. Core supply parts for the STM32N657 internal converter

No part is selected (`OI-EMCSMPS-01`); these are ST's values as the document records them.

| Function | Value or named part | Qty | Status | Source |
|---|---|---|---|---|
| Converter coil | 1 µH ±20 %, saturation > 3,000 mA, DC resistance < 0.06 Ω, heating current ≥ 1.05 A RMS at hub temperature, magnetically shielded. ST names DFE201612P-1R0M or TFM322512ALVA1R0MTAA | 1 | open; the two named parts' datasheets were not read | [NP-EMC-SMPS-001 §2.2, §2.4] |
| Output capacitors | 15 µF, 6.3 V, X5R or better, ±20 % | 4 | open | [NP-EMC-SMPS-001 §2.2, §2.4] |
| Switch-node damper | 2.2 nF, 50 V, X7R, ±10 % with 2 Ω rated ≥ 21 mW | 1 set | open | [NP-EMC-SMPS-001 §2.2, §2.4] |
| `VDDSMPS` capacitors | 2 × 10 µF + 2 × 1 µF + 2 × 100 nF; combined ripple rating ≥ 0.53 A RMS at 2.4 MHz | 1 set | open | [NP-EMC-SMPS-001 §2.2, §2.4] |
| `VDDCORE` capacitors | 1 µF | 1 per pin | open | [NP-EMC-SMPS-001 §2.2] |
| 1.8 V supply feeding the converter | ST's example uses a separate 3 A switching supply | 1 | open, not designed | [NP-EMC-SMPS-001 §2.4, §2.7] |

- Hub enclosure fan and heatsink: the hub is the home of the fan-cooled heatsink; fan and heatsink sizing is provisional and no part is named in the tooling document. [NP-TOOL-HUB-001 §2, OI-HTOOL-04]

### 1e. Processor, clock and storage choices recorded in the open-items log

| Function | Choice | Status | Source |
|---|---|---|---|
| Main MCU package | STM32N657X0, VFBGA264. Must be an STM32N657 or N655 (SAES needed). L0 (VFBGA223) is the fallback; A0H3Q, Z0 and A0H3QG are ruled out | provisional, the principal, 2026-12-23 | [pending-decisions `OI-FWHUB-56`] |
| Main MCU silicon revision | Revision X only. The part number does not carry it, so the purchase order must state it and incoming marking is checked | provisional, the principal, 2026-12-23 | [pending-decisions `OI-FWHUB-56`, `OI-FWHUB-72`] |
| Core supply | The part's internal converter, coil on `VLXSMPS`; not an external regulator | provisional, the principal, 2026-12-23; firmware halts until it is confirmed | [pending-decisions `OI-FWHUB-58`] |
| Main crystal | 48 MHz (fallback 24 MHz, which needs a USB clock change); critical gain below the 1.95 mA/V limit with margin | provisional, the principal, 2026-12-23 | [pending-decisions `OI-FWHUB-58`] |
| USB-C PD sink controller, receptacle, inrush controller | no part named anywhere in the tree | missing (`OI-PWRSRC-18`) | [NP-PWRSRC-001 §18 OI-PWRSRC-18] |
| Inrush limiting into the 22 F supercapacitor | Hot-swap controller with soft-start, one per inlet; proposed | open, no part | [NP-PWRSRC-001 §10.4, RISK-PWRSRC-06] |

## 2. Interfaces

- **USB-C**, "USB-C 3.2 Gen1 (default, <1 ms)"; PD input. [hardware-detail §4.1, §4.5]
- **Hub to inner bowl**, through the posterior blind-mate boss: differential I2C (Tier 0), `ATTN#` (open-drain), `PBM_CRANIAL_PERMIT`. "~10 conductors per cluster · ~100 total at n=80". [NP-HW-HUB-001 §3.1]
- **Indicators:** left temple green power LED, right temple amber in-use LED, fault shown as power LED red blink. Safety faults fire even in stealth mode. [hardware-detail §4.7]

- Hub terminates 20 provisioned cluster-peer positions, 18 populated at the v1 lattice (read "up to 16" before Rev 5) [NP-HW-HUB-001 §4.3, §7.4]
- Tier 1 bus: up to 32 cluster controllers, 5-bit strapped address [NP-HW-HUB-001 §4.3]
- Physical address is `(cluster 5 bits : channel 3 bits : element 7 bits)`, used only by the hub HAL and cluster firmware; the logical address is `(socket 7 : element 7)`, 14-bit packed [NP-HW-HUB-001 §4.5]
- Hub holds a 128-byte `socket_id → (cluster_id, channel)` table generated by `scripts/sync-socket-map.ts` [NP-HW-HUB-001 §4.2]
- A star harness is rejected: about 11 conductors per socket gives about 880 at 80 sockets through the single posterior blind-mate boss [NP-HW-HUB-001 §2]

- Tier 0 path: main MCU I2C → differential transceiver → posterior blind-mate boss → inner-bowl backbone → transceiver → cluster controllers. [NP-HW-HUB-001 §5.1]
- Tier 0 is differential because the bus runs millimetres from the Ag/AgCl electrodes; single-ended 400 kHz open-drain was rejected. [NP-HW-HUB-001 §5.1]
- Tier 0 load estimate: about 1 m of harness at ~50 pF/m plus 16 peers at ~10 pF, about 170 pF against the 400 pF I2C ceiling. [NP-HW-HUB-001 §5.1]
- `ATTN#`: shared open-drain line on Tier 0; any controller pulls it low (hot-plug, fault latched), so the hub need not poll at idle. [NP-HW-HUB-001 §5.1]
- Tier 1 addressing per §5.2: each controller's address is strapped by resistors on the inner-bowl FPC, so the controller is one part number. [NP-HW-HUB-001 §5.2]
- Tier 2: each controller is I2C master for up to 8 sockets through one PCA9548A, one channel enabled at a time. [NP-HW-HUB-001 §5.2]
- Every T1-C ATtiny402 sits at fixed I2C address 0x30, not field-configurable; the collision is resolved at Tier 2. [NP-HW-HUB-001 §5]
- Module transactions are tunnelled: the hub writes a relay request (target channel, register, payload) to the cluster controller. [NP-HW-HUB-001 §5.2]

- Cluster tail connectors: 18 populated, 20 positions specified (2 spare absorb a REG-1 lattice re-cut). 12 pins each; 216 pins, 240 if all 20 are fitted. Pinout fixed by `NP-DRV-SHELL-002` §5.2; the 12 → 11 pin reduction is permitted but not taken. [NP-HW-HUB-001 §7.4; NP-HW-HEXTILE-001 §8.2.2]
- `SYNC`: 1 broadcast output, phase-locked to the EEG sample frame. [NP-HW-HUB-001 §7.4]
- `ALERT#`: 1 input per cluster, wire-OR, or one aggregate with I2C interrogation (both forms allowed). [NP-HW-HUB-001 §7.4]
- PDN feed: 1, rated at the vault ceiling, 24 V. [NP-HW-HUB-001 §7.4]
- ADS1299 bank: SPI; the bank sits at the PAN, not on the hub PCB. [NP-HW-HUB-001 §7.4]

- Cluster tail carries bus classes N1 + N2 + N4 + N5 only; N3 (photodiode analog) ends on the carrier and never reaches the hub. The hub interface is the same whether or not TIA + ADC move onto the tile (`OI-HUB-C17`). [NP-HW-HUB-001 §7.4 response 2, §7.5.7]
- Per-cluster hub quantities: 12 conductors, 1 high-side gate, 1 `SAFE_ENn`, 1 `ALERT#`, 1 PCA9548A channel. An extra conductor costs a pin on every tail (18–20 pins); an extra tail position costs 12 pins (the document says two positions cost 24). [NP-HW-HUB-001 §7.4]

- Build baseline stated by the shell document: 20 connector positions, 12-conductor tails, "do not pre-empt it by provisioning 11". [NP-DRV-SHELL-002 §7.1a, §7.3]
- Not needed on the hub PCB: TIA gain switches, `GAIN_SEL` lines (zero), per-socket ZIFs, high-impedance photodiode channels. [NP-DRV-SHELL-002 §7.2]

### 2a. Cluster tail, 12 conductors, hub end to one cluster [NP-DRV-SHELL-002 §5.2]

| Pin | Signal | Network | Function | Source |
|---|---|---|---|---|
| 1-2 | `VLED+` x2 | N1 | Cluster LED rail feed, hub to cluster | [NP-DRV-SHELL-002 §5.2] |
| 3-4 | `PGND` x2 | N1 | Broadside-coupled return for 1-2 | [NP-DRV-SHELL-002 §5.2] |
| 5 | `V3V3` | N1 | Cluster logic rail | [NP-DRV-SHELL-002 §5.2] |
| 6 | `DGND` | N1 | Logic return | [NP-DRV-SHELL-002 §5.2] |
| 7 | `SDA` | N2 | Branch I2C segment | [NP-DRV-SHELL-002 §5.2] |
| 8 | `SCL` | N2 | Branch I2C segment | [NP-DRV-SHELL-002 §5.2] |
| 9 | `SYNC` | N2 | Broadcast phase reference | [NP-DRV-SHELL-002 §5.2] |
| 10 | `ALERT#` | N2 | Open-drain, wire-OR across the cluster | [NP-DRV-SHELL-002 §5.2] |
| 11 | `SAFE_EN[n]` | N5 | Direct from the safety MCU; conditional, see §7.1a | [NP-DRV-SHELL-002 §5.2] |
| 12 | `SHLD` | - | Drain / guard reference | [NP-DRV-SHELL-002 §5.2] |

- Hub-side total: 18 connectors x 12 pins = 216 conductors; 240 if all 20 positions are populated [NP-DRV-SHELL-002 §5.3; NP-HW-HUB-001 §8.5].
- If `SAFE_EN[n]` becomes a broadcast line: 18 x 11 pins = 198 conductors; 220 at 20 positions [NP-DRV-SHELL-002 §5.3].
- The 12-to-11 reduction is a live question under HUB-REQ-C05; the tail stays at 12 until it closes [NP-HW-HUB-001 preamble, Rev 6].
- The tails pass through the existing posterior blind-mate boss [NP-HW-HUB-001 §8.5].
- N3 terminates on the cluster controller and does not reach the hub in the tail [NP-DRV-SHELL-002 §5.2].
- N4 (electrode analog) lanes are a separate shared bundle, not in the tail [NP-DRV-SHELL-002 §5.2, §3.5].
- N4 lanes go to an ADS1299 bank at the posterior aggregation node, not on the hub PCB [NP-HW-HUB-001 preamble, OI-HUB-C16].
- RETIRED: 5 x 20-pin ZIF, and 12 x 12-pin (144 conductors) [NP-DRV-SHELL-002 §5.3].

| Hub connector | What is stated | Not specified | Source |
|---|---|---|---|
| Posterior blind-mate boss | One aperture shared by cluster tails, EEG digital link and fluxgate/coil harness. Four segregated contact groups with independent returns, star-returned at the hub PCB: N1 power; N2/N5 digital + safety; N4 post-ADC digital; fluxgate/coil | contact count, part, layout (`OI-SHELL2-02`) | [NP-DRV-SHELL-002 §4.3] |
| Auricular VNS clip | 6 conductors; the two former spares carry A1/A2 EEG reference | connector, strain relief, pin order, presence signal (`OI-VNSCLIP-06`) | [NP-HW-VNSCLIP-001 §2 A13.6, REQ-VNSC-06] |
| Cervical VNS (T2) | 4-conductor shielded cable | pin assignment, connector (`OI-CVNSHW-01`) | [NP-HW-CVNS-001 §2 A14.4] |
| Intranasal probe | hub accessory port; optical/resistive pogo sleeve code, photodiode contact sense, 2 wavelengths per side | cable, connector (`OI-NASAL-07`) | [NP-HW-NASAL-001 §2 A12.7; NP-FW-HUB-001 §8.7] |
| Ear cups | passive transducer lines, bone element on its own conductors, in-cup microphone line | cable, connector, microphone type (`OI-AUDIOHW-07`, `-09`) | [NP-HW-AUDIO-001 REQ-AUDIO-04a, §9] |
| Goggles | LED drive, Hall seat sensor, IR eye-open sensor | connector, pin count, routing | [NP-FW-HUB-001 §8.6] |
| USB-C | data device (CDC) and PD sink on one port; host role needed only if a wired-network adapter is adopted (`OI-FWHUB-44`) | receptacle, pin use, filter part | [pending-decisions `OI-FWHUB-44`] |

- USB-C and accessory-port lines each pass a Layer 5 filter, 30–50 dB (design target, never measured). No filter part is named. [hardware-detail §4.3]
- The accessory documents ask for one shared connector decision across ear cup, nasal probe, VNS clip and cervical VNS. [NP-HW-NASAL-001 §9 OI-NASAL-07; NP-HW-VNSCLIP-001 §9 OI-VNSCLIP-06]

- Hub-to-inner-bowl connectors: 18 populated / 20 provisioned, 12 conductors each, 216/240 pins. The earlier 12/16 connectors and 144/192 pins are RETIRED. [NP-HW-HUB-001 §7.5.7]

- Hub external ports are not settled: USB-C charge/data, a "DFU/service" port that no other document describes (DFU runs over USB-C), and the hub accessory ports needed by A12, A13, A14 and the mastoid pad, which the tooling document omits (`OI-HTOOL-08`). [NP-TOOL-HUB-001 §3 F-02, §7]

## 3. Power tree

- **Modes (electrical draw):** Standby 1 W, 5 V/0.5 A · EEG only 2.5 W, 5 V/1 A · Standard T1 ~17–20 W, 15 V/2 A · T1 peak ~45–50 W, 20 V/3 A · T2 standard ~44–46 W, 20 V/3 A · T2 peak ~70–74 W, 20 V/5 A (labelled 100 W EPR). [hardware-detail §4.5]
- **T1 peak is an electrical peak the assembly cannot spend:** T1 device draw thermally admissible 37.5 W distributed / 15.8 W at N=6 after the 2026-09-23 re-loft (`OI-THCOOL-21`; earlier 38.4 / 15.9 W). [hardware-detail §4.5]
- **No TMS row.** `SPEC-TMS-04` puts T2+TMS at ~176 W on 48 V/5 A (240 W EPR), conditional on `OI-PWR-02` (blocking; the other answer is ~2,886 W). TMS and 1170 nm are max(), not sum(). [hardware-detail §4.5]
- **STM32N657 core supply at 600 MHz**, VOS low: external SMPS 143 mA typ, 176 mA max at Tj 25 °C, 789 mA max at 125 °C. Internal converter 141.2 mA typ, 1,051.3 mA max at 125 °C, "the figure to design the converter's parts to". Core supply only, not chip total (`OI-PWR-14`). [hardware-detail §4.1]

- Vault rail: boost, 15–20 V in → 24 V out, ~35 W, ~1.46 A at 24 V. Regulated independently of the negotiated PD voltage. [NP-HW-HUB-001 §7.4; NP-DRV-SHELL-002 §5.4]
- Boost placement: hub PCB, decided provisionally 2026-07-30; revisit if hub thermal budget or EMI bench says otherwise. [NP-HW-HUB-001 §7.4]
- `HUB-REQ-C04`: boost control-loop bandwidth ≥ 10× the highest PBM PWM frequency (kHz class, ≫ 40 Hz), so LED duty modulation stays in the current domain and does not appear as 2–40 Hz rail ripple. Verify alongside EMF-1. [NP-HW-HUB-001 §7.4]
- Hub placement carries ~1.46 A of modulated current across the parting plane, against ~1.75 A if the boost sat at the PAN (~17 % less). [NP-HW-HUB-001 §7.4]

- 24 V vault rail: adopted 2026-07-30 as HUB-C17b (`NP-HW-HEXTILE-001` D-6). `NP-DRV-SHELL-002` was recomputed at 24 V on 2026-08-11 and `OI-HUB-C18` is closed (corrected 2026-12-26, check.md #4). [NP-HW-HUB-001 §7.5.0]

- 20 V PD-native vault rail was considered and rejected: Standard T1 runs from 15 V/2 A, so the rail must be regulated and independent of PD. [NP-HW-HUB-001 §7.5.5]
- `VLED+` contact current per T1-A tile (3 contacts, ≥ 1.0 A rating): 0.35 A at 24 V, 0.52 A with one contact lost (corrected 2026-12-26, check.md #3). [NP-DRV-SHELL-002 §5.1.5] NP-HW-HUB-001 §7.5.5 still shows the retired two-contact figures.

- A cluster feed must be sized at the whole vault budget (~1.46 A), not 1/18 of it: nothing stops a protocol putting all ~6 concurrent tiles in one cluster. [NP-DRV-SHELL-002 §5.4]
- The hub feed needs a hard cap as well as a firmware vault budget (`OI-HEXTILE-09`, the concurrent-power governor). The cap's value and circuit are not specified. [NP-DRV-SHELL-002 §5.4]

| Item | Value | Source |
|---|---|---|
| Vault LED bus rail | 24 V regulated, independent of the PD contract (D-6, OI-HUB-C17b) | [NP-DRV-SHELL-002 §5.4] |
| 24 V source | Boost, 15-20 V in, 24 V out, ~35 W, ~1.46 A | [NP-DRV-SHELL-002 §5.4; NP-HW-HUB-001 §7.4] |
| Vault PBM instantaneous ceiling | ~35 W | [NP-DRV-SHELL-002 §5.4] |
| Vault bus current at ceiling | ~1.46 A | [NP-DRV-SHELL-002 §5.4] |
| Worst-case feed to one cluster | ~1.46 A (the whole vault budget may sit in one cluster) | [NP-DRV-SHELL-002 §5.4] |
| Current per `VLED+` tail conductor (x2) | ~0.73 A | [NP-DRV-SHELL-002 §5.4] |
| Cluster power gate | 24 V-rated high-side switch, on the cluster controller | [NP-DRV-SHELL-002 §5.4, §3.2] |
| Boost conversion loss | ~1.8 W | [NP-DRV-SHELL-002 §5.4] |
| PD input limits | PD negotiates at most 20 V; Standard T1 runs from 15 V / 2 A | [NP-DRV-SHELL-002 §5.4] |

- Siting the boost on the hub PCB keeps its magnetics outside the shielded envelope and its loss on the fan-served side; provisional, OI-HUB-C19 [NP-DRV-SHELL-002 §5.4; HUB-001 preamble, Rev 7].
- Siting the boost inside the helmet envelope would need NP-EMC-CAV-001 §4 and §6 re-derived first [NP-HW-HUB-001 preamble, Rev 7].
- HUB-REQ-C04: boost control-loop bandwidth must be much greater than 40 Hz, so LED duty modulation does not become 2-40 Hz rail ripple [NP-DRV-SHELL-002 §5.4].
- Whole-vault simultaneous full drive is not permitted; the limit is a firmware vault budget plus a feed hard cap [NP-DRV-SHELL-002 §5.4].

- Vault LED rail (`VLED+`, hub to PBM tiles): 24 V (adopted 2026-07-30, HUB-C17b; corrected 2026-12-26, check.md #2); tolerance not specified (`OI-HEXTILE-19`); "regulated and independent of what PD negotiated"; Boost stage in the hub from the USB-C PD input; PBM hex tiles, 11 × 660 nm string ≈ 23.1 V, linear overhead ≤7 %; 1.04 A per T1-A tile (25.0 W instantaneous); 0.35 A per `VLED+` contact ×3, 0.52 A if one is lost (corrected 2026-12-26, check.md #3); not specified in A (average held under the hardware-detail §4.5 cap); decided (`OI-SHELL2-01` closed 2026-08-11) [NP-HW-HUB-001 §7.5.5; NP-DRV-SHELL-002 §5.1.5]
- A 20 V PD-native vault LED rail was considered and not recommended: Standard T1 runs from 15 V/2 A, and a rail riding PD would lose its LED string at 15 V or 9 V. [NP-HW-HUB-001 §7.5.5]
- PBM pulse current comes from the tile carrier's local bulk decoupling, not from the hub cable. [NP-HW-HUB-001 §7.5.5]
- N2 bus traffic must not collide with the EEG quiet window; 1 MHz Fm+ is the mitigation considered. [NP-HW-HUB-001 §7.5.6]

- Core rail: STM32N657 internal step-down converter; output 0.782–0.842 V at VOS low; core current 141.2 mA typical, 1,051.3 mA maximum at 600 MHz and 125 °C junction; converter limit 2,200 mA. Nothing else may be hung on this output. [NP-EMC-SMPS-001 §2.1, §2.2]
- 1.8 V rail to `VDDSMPS`: 1.62–1.89 V, never above 1.89 V including ripple and overshoot (also the absolute maximum); ≥ 644 mA for the converter alone. [NP-EMC-SMPS-001 §2.2, §2.4]
- Core converter limits: 2.4 MHz typical with no tolerance given; ripple ≤ 30 mVpp; 1 A in 500 ns load step ≤ 40 mV. Peak coil current 1.17 A at worst case. [NP-EMC-SMPS-001 §2.2, §2.3]
- Total T2 + TMS draw is put at ~176 W, needing 48 V/5 A (240 W EPR), conditional on `OI-PWR-02`. The adopted answer gives the TMS drive its own PD inlet, so it does not come through the hub (inference); the fallback is not excluded. [NP-PWR-THERM-001 §9, §14 PWRTH-D-7]
- Proposed replacement power table (not applied, `OI-PWRTH-06`): Standby 1 W; EEG only 2.5 W; Standard T1 ~17–20 W; T1 peak ~45–50 W; T2 standard ~44–46 W; T2 peak ~70–74 W. [NP-PWR-THERM-001 §9]

- No battery and no coin cell; the only stored energy is the 22 F supercapacitor, specified for LED duty-cycle transients and not for hold-up. Its rail voltage and usable depth of discharge are not specified in any controlled document. [NP-PWRSRC-001 §10.1]
- Losing the last source is treated as a fault with "fail-closed discharge of every stimulation output"; the discharge path is asked to be passive and rail-independent, or the 30 s tDCS ramp needs a power-loss exception. Not designed (`OI-PWRSRC-11`). [NP-PWRSRC-001 §10.1, §10.3]
- If a second inlet is ever added: ideal-diode ORing in hardware, highest negotiated contract takes the load, one hot-swap controller per inlet. [NP-PWRSRC-001 §10.4]
- 20 V contract into the 24 V rail is a boost; a 48 V EPR contract would be a buck, resized from ~40 W to ~232 W with ~19 W lost inside the hub (`OI-PWRSRC-09`). [NP-PWRSRC-001 §7.3]
- STM32N657 I/O supplies: VDDIO2 (PO0-5, PP0-15), VDDIO3 (PN0-12), VDDIO4 (PC1, PC6-12, PH2, PH9), VDDIO5 (PC0, PC2-5, PE4), rest on VDD. The supply that feeds the eMMC pins must be at 3.3 V before the part leaves reset and stay up, because the chip's own monitor of these supplies does not work; feeding it from the VDD source meets this. [pending-decisions `OI-FWHUB-62`, citing ST ES0620 §2.2.29]

## 4. Safety

- Safety MCU owns every stimulation enable GPIO; SPI heartbeat, watchdog and cutoff figures. [hardware-detail §4.1, §4.2; exact figures under the hub §7 entries]
- cVNS cardiac interlock figures are authoritative in `REQ-CVNS-09`; never quote a cutoff time without its detection time. [hardware-detail §4.2]
- Shell is bonded to the EEG DRL output; Layer 5 is USB-C and accessory port filters, 30–50 dB (design target, never measured). [hardware-detail §4.3]

### 4.1 Signal table

"Safe state" is the state on MCU reset or power loss.

| Signal | Pin (PROVISIONAL, pending PCB layout) | Active level | Driver | Receiver | Pull | Safe state | Source |
|---|---|---|---|---|---|---|---|
| `PBM_CRANIAL_EN#` | PA0 | LOW = enabled, open-drain | Safety MCU | Inverting buffer on the hub PCB | Pull-up, from the SAME rail as the buffer; value not specified (NP-SW-CI-001 OI-SWCI-27) | HIGH = disabled | [NP-HW-HUB-001 §7.2.5; CFG: NP_EN_PBM_CRANIAL_PIN] |
| `PBM_CRANIAL_PERMIT` | none (buffer output) | HIGH = permitted | Inverting buffer on the hub PCB | All 18 cluster boards, and the safety MCU read-back input | Pull-down at every receiver; value not specified | LOW = disabled when undriven or unpowered | [NP-HW-HUB-001 §7.2.5] |
| Permit read-back (net sensed is `PBM_CRANIAL_PERMIT`) | not specified | HIGH = permitted | Buffer output, sensed on the hub PCB, not at the MCU pin | Safety MCU input | see `PBM_CRANIAL_PERMIT` | LOW | [NP-HW-HUB-001 §7.2.6] |
| `VAULT_FEED_EN` | not specified | HIGH = 24 V vault feed on | Safety MCU, a separate output | Series switch on the 24 V vault feed | Pull-down at the switch; value not specified | LOW = feed off when undriven or unpowered | [NP-HW-HUB-001 §7.2.6] |
| `SAFE_ENn` (n = one per cluster, 18) | not specified | HIGH = enabled | Hub main MCU (SW-02, Class B), NOT the cluster controller it gates | High-side switch on cluster board n | Pull-down at every receiver; value not specified | LOW = disabled | [NP-HW-HUB-001 §7.2.2, §7.2.5] |
| `NP_EN_BES` | PB0 | LOW = enabled, open-drain | Safety MCU | not specified | external pull-up implied by open-drain (inference); value not specified | HIGH = disabled | [CFG: NP_EN_BES_PIN] |
| `NP_EN_TDCS` | PB1 | LOW = enabled, open-drain | Safety MCU | not specified | as above | HIGH = disabled | [CFG: NP_EN_TDCS_PIN] |
| `NP_EN_VNS` | PB2 | LOW = enabled, open-drain | Safety MCU | not specified | as above | HIGH = disabled | [CFG: NP_EN_VNS_PIN] |
| `NP_EN_VISUAL` | PB3 | LOW = enabled, open-drain | Safety MCU | not specified | as above | HIGH = disabled | [CFG: NP_EN_VISUAL_PIN] |
| `NP_EN_INTRANASAL` | PB4 | LOW = enabled, open-drain | Safety MCU | not specified | as above | HIGH = disabled | [CFG: NP_EN_INTRANASAL_PIN] |
| `NP_EN_CVNS` (T2) | PB5 | LOW = enabled, open-drain | Safety MCU | not specified | as above | HIGH = disabled | [CFG: NP_EN_CVNS_PIN] |
| `NP_EN_TMS` (T2) | PB6 | LOW = enabled, open-drain | Safety MCU | not specified | as above | HIGH = disabled | [CFG: NP_EN_TMS_PIN] |
| `NP_EN_PBM_1170` (T2) | PB7 | LOW = enabled, open-drain | Safety MCU | not specified | as above | HIGH = disabled | [CFG: NP_EN_PBM_1170_PIN] |
| `NP_EN_CLIN_STIM` (T2) | PB8 | LOW = enabled, open-drain | Safety MCU | not specified | as above | HIGH = disabled | [CFG: NP_EN_CLIN_STIM_PIN] |
| R-peak input | PA8 | HIGH, 5 ms pulse | Main MCU | Safety MCU timer capture (TIM2, 1 MHz) | not specified | not specified | [CFG: NP_RPEAK_IN_PIN, NP_RPEAK_PULSE_MS, NP_CARDIAC_TIM_HZ] |

### 4.2 Enable rules

- There are ten safety-MCU enable outputs: one cranial PBM and nine others. [CFG: NP_EN_* pins]
- "Power loss or reset drives HIGH = safe (stimulation off)" is the firmware's contract for every enable pin. [CFG: file header]
- That contract holds only while the pull-up rail is up. HUB-REQ-C06(b) exists because losing the pull-up rail alone would drive PERMIT HIGH, which is enabled, from a single fault. [NP-HW-HUB-001 §7.2.5]
- The enable mask is 16 bits (`enable_lo` + `enable_hi`). [NP-HW-HUB-001 §7.1]
- `NP_SAFETY_EN_ALL_MASK` is 0x3FE1. Bit 0 is `NP_SAFETY_EN_PBM_CRANIAL`. Bits 1 to 4 are reserved and not reused. [PROTO: NP_SAFETY_EN_ALL_MASK]
- Enable-bit position does not equal pin number; the map is in `np_gpio_mgr_apply()`. [CFG: enable GPIO comment]
- The safety cut of cranial PBM is all-or-nothing across the whole lattice. This is accepted. [NP-HW-HUB-001 §7.2]
- The one logical cranial enable is buffered to one gate transistor per cluster, on each cluster's LED drive rail. [NP-HW-HUB-001 §7.2]
- HUB-REQ-C02: each cluster's LED drive rail is gated by the safety MCU's enable UPSTREAM of the cluster controller. [NP-HW-HUB-001 §7.3]
- HUB-REQ-C05: a cluster controller may request its own de-energisation but must not be the sole authority over its `SAFE_ENn`. [NP-HW-HUB-001 §7.2.2]
- HUB-REQ-C06(c): the buffer must not source current into its output while unpowered. [NP-HW-HUB-001 §7.2.5]
- PA1 to PA3 no longer carry enables (the per-zone PBM enables are RETIRED); they are now NTC inputs 0 to 2. [CFG: PBM cranial enable comment]
- PA4 is SPI1 NSS only. Its former second use as an enable is RETIRED (HUB-DRC-C12 closed). [NP-HW-HUB-001 §7.2]

### 4.3 Permit read-back and vault-feed cut (HUB-REQ-C07)

- `VAULT_FEED_EN` must share no pin, switch or driver with the EN# → buffer → `SAFE_ENn` path. [NP-HW-HUB-001 §7.2.6]
- At boot `VAULT_FEED_EN` stays LOW until read-back shows PERMIT LOW while the pin is commanded disabled. [NP-HW-HUB-001 §7.2.6]
- PERMIT HIGH while commanded disabled, on two consecutive main-loop reads: `VAULT_FEED_EN` goes LOW, the fault latches, all grants are withheld, and recovery needs a power cycle. [NP-HW-HUB-001 §7.2.6]
- PERMIT LOW while commanded enabled is an availability fault: report it, do not cut. [NP-HW-HUB-001 §7.2.6]
- The feed switch must be downstream of every source of the 24 V vault rail. [NP-HW-HUB-001 §7.2.6]
- Bench fault injection is required for three faults: pull-up open, pin shorted to GND, buffer supply lost. Each is measured to feed-off. The pass time is not specified. [NP-HW-HUB-001 §7.2.6]
- Not covered: the nine non-cranial enable lines have no read-back (FMEA-M01-05). [NP-HW-HUB-001 §7.2.6]
- Not covered: with a hung safety-MCU main loop, `VAULT_FEED_EN` and every enable pin hold their last state. See section 7 on the IWDG. [NP-HW-HUB-001 §7.2.6]

### 4.4 Watchdogs and cutoffs

- The safety MCU's own independent watchdog (IWDG) is 1000 ms nominal at LSI 32 kHz, about 941 to 1085 ms over 29.5 to 34 kHz. PROVISIONAL (OI-SWCI-49). [CFG: NP_SAFETY_IWDG_TIMEOUT_MS]
- Loss of heartbeat or watchdog expiry cuts all stimulation in under 50 ms. [NP-HW-HUB-001 §7.2.1]
- Fault entry clears all enable bits. [NP-HW-HUB-001 §7.2.1]
- Per-socket thermal control is a hardware current throttle at 62 °C junction, from the NTC. [NP-HW-HUB-001 §7.2]
- The 42 °C surface limit is an interlock on the safety MCU. [NP-HW-HUB-001 §7.2]
- Per-socket dose shutdown is a Class B duty = 0 command, not a safety-MCU cut. [NP-HW-HUB-001 §7.2]

### 4.5 Software safety class of what drives each line

- Safety MCU software is SW-01, IEC 62304 Class C. [NP-HW-HUB-001 §7.2.1]
- Hub software that commands `SAFE_ENn` is SW-02, Class B. [NP-HW-HUB-001 §7.2.1]
- Cluster firmware is Class B on condition that HUB-REQ-C02 is met in hardware. [NP-HW-HUB-001 §7.2.1]

- Safety-MCU PBM enable: 1 broadcast Class C line; the 18 per-cluster gates are Class B. [NP-HW-HUB-001 §7.4, §7.2.1]

- `SAFE_ENn` is commanded by the hub main processor (Class B), and the Class C gate is `PBM_CRANIAL_PERMIT` from the safety MCU (corrected 2026-12-26, check.md #1). [HUB-REQ-C05, NP-HW-HUB-001 §7.2.2, §7.2.5] The older §7.4 response 4 says the safety MCU sources `SAFE_ENn`; HUB-REQ-C05 replaces it.
- Per-cluster enable policy decided against 2026-08-16; the 16-bit enable word stays as it is, because 18 + 9 = 27 bits (29 at 20 positions) would not fit. One policy bit `NP_SAFETY_EN_PBM_CRANIAL`. [NP-HW-HUB-001 §7.4, §7.2.1]

- `REQ-SKT-02`: each cluster's 24 V switch conducts only when every socket position reads `SEAT#` asserted, in series with `PBM_CRANIAL_PERMIT` AND `SAFE_EN[n]`. Built in hardware on the cluster board, not the hub. [NP-DRV-SHELL-002 §6.1]
- `REQ-SKT-05`: the hub does not assert `SAFE_EN[n]` for a cluster whose power-up seat-gate test failed or was not reported over I2C. [NP-DRV-SHELL-002 §6.2]
- `V3V3` stays live on an open socket; whether it needs its own control is part of the residual Safety confirms. [NP-DRV-SHELL-002 §6.1]

- HUB-REQ-C06: the safety MCU output `PBM_CRANIAL_EN#` (active low) is inverted on the hub PCB to `PBM_CRANIAL_PERMIT` (active high) [NP-HW-HUB-001 preamble, Rev 8; §7.2.5].
- HUB-REQ-C06: the pull-up and the inverting buffer share one rail, and every enable receiver has a pull-down [NP-HW-HUB-001 preamble, Rev 8; §7.2.5].
- HUB-REQ-C06: each cluster load switch conducts only on `PBM_CRANIAL_PERMIT` AND `SAFE_ENn` [NP-HW-HUB-001 preamble, Rev 8; §7.2.5].
- HUB-REQ-C07: the safety MCU reads back `PBM_CRANIAL_PERMIT` itself, not its own output pin (OI-HUB-C23) [NP-HW-HUB-001 preamble, Rev 8; §7.2.6].
- HUB-REQ-C07: an independent Class C cut of the vault feed, `VAULT_FEED_EN`, is needed; boot holds the feed off until the permit reads LOW, and a permit stuck enabled cuts the feed [NP-HW-HUB-001 preamble, Rev 8; §7.2.6].
- Safety MCU I/O need rises from ~23 to ~25 (OI-HUB-C20) [NP-HW-HUB-001 preamble, Rev 8].
- HUB-REQ-C05: a Class B gate is commanded from a tier above the cluster controller it gates [NP-HW-HUB-001 preamble, Rev 4].
- HUB-REQ-C02 / HUB-DRC-C11: the LED rail is gated by the safety MCU enable upstream of the cluster MCU; schematic review open [NP-HW-HUB-001 §12].
- `NP_EN_PBM_CRANIAL_*` is on safety MCU PA0; this removed a clash with SPI1 NSS on PA4 [NP-HW-HUB-001 §9.1].
- `NP_SAFETY_EN_PBM_ZONE_0..4` are replaced by `NP_SAFETY_EN_PBM_CRANIAL`; bits 1-4 are reserved and `NP_SAFETY_EN_ALL_MASK` is 0x3FE1 (0x3FFF is RETIRED) [NP-HW-HUB-001 §9.1; HUB-DRC-C12].
- Cluster-controller firmware is IEC 62304 Class B only if HUB-REQ-C02 holds [NP-HW-HUB-001 §9.6].

- Isolation: no isolation barrier between USB-C and the patient-connected outputs is specified. The "certified charger is the barrier" position names no standard; a commodity brick is IEC 62368-1, and IEC 60601-1 patient-leakage limits are "substantially tighter". Three ways out are listed and none is chosen (`OI-PWRSRC-10`, BLOCKING for `VE-11`). [NP-PWRSRC-001 §9.3]
- Creepage and clearance: not specified for the hub. The TMS document says its 28 µF, 1,600 V store has "no creepage/clearance statement" and no bleed-down requirement (`OI-TMS-04`). [NP-HW-TMS-001 §6.3]
- Patient-leakage limit values: not specified in the sources read. [NP-PWRSRC-001 §9.3]
- All ten enable lines rest on external pull-ups alone between power-up and the first safety-MCU instruction; the pull-up value and its supply rail are a PCB-review item. [NP-SW-CI-001 OI-SWCI-27]
- NTC reading: cut at 62 °C, re-arm at 55 °C. [CFG: NP_NTC_CUTOFF_DEG_C, NP_NTC_REARM_DEG_C]
- The safety MCU also needs 6 impedance sense inputs (4 channels plus 2 cervical electrodes) and a TIM3 1 kHz excitation output, which its I/O count leaves out (inference from comparing the two lists). [CFG: NP_IMP_*; NP-HW-HUB-001 §7.2.3]

- `PWR_ADEQUATE`: proposed latched Class C input that tells the safety MCU the source is still adequate, with a passive discharge path, against RISK-PWRSRC-01 (stimulation into a collapsing rail). Adds a safety-MCU input beyond the ~25 I/O count (inference). [NP-PWRSRC-001 RISK-PWRSRC-01, D-6]
- What drives the main MCU's `NRST` (safety MCU, a button) is open. [pending-decisions `OI-FWHUB-72` (2)]

## 5. Peripheral demand on the STM32N657

- USB-HS OTG with on-chip HS PHY (`USBPHYC`); SDMMC1/SDMMC2, with the eMMC host instance assigned in the port; SAES with DHUK. [hardware-detail §4.1]

- I2C master(s) for Tier 0: one instance per §5.1, four per §7.4 (documents name the retired RT1062 LPI2C). [NP-HW-HUB-001 §5.1, §7.4]
- One GPIO input with interrupt for `ATTN#` (the interrupt capability is an inference). [NP-HW-HUB-001 §5.1]
- A bus-quiet window synchronised to EEG conversion (ADS1299 at 500 Hz) is required of the firmware, verified by HUB-DRC-C14; it needs a timing reference from the EEG data-ready signal (inference). [NP-HW-HUB-001 §5.1, §9.4]

- No `GAIN_SEL` line from the main MCU, and no shift register or I2C expander for it: the gain pin is a GPIO on the cluster-controller MCU that also steps the mux, set per sample in the scan loop. The hub needs no gain signal. [NP-HW-HUB-001 §6.1, §6.3]
- Gain is looked up from the module type learned at inventory by UID (`np_module_map`), not from the retired ZONE_ID resistor ladder, so the hub needs no ZONE_ID ADC channels for it (last clause is an inference). [NP-HW-HUB-001 §6.3]
- PD1 and PD2 of one socket share mux die, Rf, op-amp and ADC, so gain, Rf tolerance, offset and ADC gain errors cancel in the PD1/PD2 ratio; the Rev B "matched ≤ 0.5 %" TIA-pair requirement disappears. Surviving requirement: Rf stable between two samples microseconds apart. [NP-HW-HUB-001 §6.4]
- Scan timing: TIA (Rf 47 kΩ, Cf ≈ 10 pF, τ ≈ 470 ns) + mux settling + ADC acquisition ≤ 20 µs per sample; 8 samples averaged per channel per dose tick; full cluster scan 16 × 8 ≈ 2.56 ms; PD1 to PD2 skew ≈ 20–40 µs; dose tick 100 ms. This load is on the cluster controller, not the STM32N657. [NP-HW-HUB-001 §6.5]
- `HUB-REQ-C01`: the full-cluster PD scan runs inside a single LED ON window; shortest window 3.75 ms (40 Hz at 15 % duty), margin ~1.2 ms; reduce averaging before relaxing the requirement. [NP-HW-HUB-001 §6.5]
- T1-A/T1-B: the cluster controller generates its cluster's PWM, so no hub phase-distribution signal is needed. [NP-HW-HUB-001 §6.5, §3.2]

- The rows below about the safety MCU are its own I/O budget, not the main MCU's. [NP-HW-HUB-001 §7.2.3]

| Safety-MCU need | I/O | Notes | Source |
|---|---|---|---|
| SPI1 slave to the main MCU | 4 | PA5 SCK, PA6 MISO, PA7 MOSI, PA4 NSS (hardware NSS, load-bearing) | [NP-HW-HUB-001 §7.2.3; CFG: SPI1 pins] |
| R-peak capture | 1 | PA8 | [NP-HW-HUB-001 §7.2.3; CFG: NP_RPEAK_IN_PIN] |
| Non-cranial enables | 9 | PB0 to PB8 | [NP-HW-HUB-001 §7.2.3; CFG: NP_EN_* pins] |
| Cranial enable | 1 | PA0 | [NP-HW-HUB-001 §7.2.3] |
| NTC ADC channels | 6 | 5 zones + 1 hub, inherited from the retired 5-slot count; to be re-derived (OI-FMEA-06) | [NP-HW-HUB-001 §7.2.3] |
| Fault indicator | 1 | must be on a different port from the enables (FMEA-M08-04) | [NP-HW-HUB-001 §7.2.3] |
| SWD | 2 | debug | [NP-HW-HUB-001 §7.2.3] |
| Permit read-back + `VAULT_FEED_EN` | 1 in + 1 out | brings the document's total to about 25 | [NP-HW-HUB-001 §7.2.6] |

- The main MCU must supply an SPI master with chip select to the safety MCU. [CFG: SPI1 pins]
- The main MCU must supply one R-peak output, 5 ms active-high pulse. [CFG: NP_RPEAK_PULSE_MS]
- The main MCU side must drive 18 independent `SAFE_ENn` lines from the hub; direct GPIO or expander is not specified. [NP-HW-HUB-001 §7.2.2]

- 4 I2C controllers for the segment tree, named LPI2C1–4 after the retired RT1062; mapping to the STM32N657 not specified. [NP-HW-HUB-001 §7.4]
- 1 SPI to the ADS1299 bank at the PAN; 1 `SYNC` timer output; `ALERT#` inputs (18, or 1 if aggregated). [NP-HW-HUB-001 §7.4]

- If the tile keeps TIA + ADC, per-tile I2C traffic (~18 ms per 100 ms tick at 400 kHz) must fit the EEG quiet slices, needing ~36 ms of wall time; 1 MHz Fast-mode Plus is the stated mitigation, so the host I2C and muxes should support 1 MHz (inference). [NP-HW-HUB-001 §7.5.4]

- 18 `SAFE_EN[n]` outputs (20 at full provision), commanded by the hub under `HUB-REQ-C05`; whether they are main-MCU GPIO, an expander or a bus command is not decided (inference from the conflict listed under heading 7). [NP-DRV-SHELL-002 §7.1; NP-HW-HUB-001 §7.2.2]

The source text uses RT1062 peripheral names. No pin map exists here and none is given.

- I2C: 4 host controllers (LPI2C1-4), each feeding one PCA9548A [NP-HW-HUB-001 preamble, Rev 6].
- Cluster frame rate: one transaction per cluster per 10 Hz dose tick, plus status polls every 5 s [NP-HW-HUB-001 §9.3, §9.4].
- Cluster frame content: PD1, PD2, NTC and status for 8 sockets, module-present, UID-changed, fault latch, TIA gain [NP-HW-HUB-001 §9.3].
- HUB-REQ-C03: cluster-bus traffic runs only in ADS1299 inter-conversion gaps; at 500 Hz the period is 2 ms. The host therefore needs an ADS1299 conversion-timing input (inference) [NP-HW-HUB-001 §9.4].
- No per-socket net, footprint or I2C peripheral is allowed on the hub PCB (HUB-DRC-C01) [NP-HW-HUB-001 §10, §12].
- No `GAIN_SEL` net runs between the host MCU and any socket (HUB-DRC-C09) [NP-HW-HUB-001 §12].
- An I2C address audit against the existing hub peripherals is still open (HUB-DRC-C10) [NP-HW-HUB-001 §12].
- Module calibration storage: record 175 bytes, blob 22.4 KiB, in the 16 MiB Config partition of the eMMC [NP-HW-HUB-001 §9.5].

One row per hub signal group the firmware expects. No pin map is given or implied; quantities marked (inference) are read from the function names.

| Need | Peripheral class | Rate or limit | Source |
|---|---|---|---|
| Safety MCU link | SPI master, mode 0, 8-bit, MSB first, chip select | ≤ 10 MHz; 66 bytes every 200 ms | [firmware/hub_control/src/np_safety_spi.c np_safety_spi_init; NP-FW-HUB-001 §7.1] |
| R-peak to safety MCU | GPIO output | 5 ms pulse | [CFG: NP_RPEAK_PULSE_MS] |
| EEG converter bank | SPI with DMA, data-ready interrupt (inference) | 8 channels, 24-bit, 500 Hz; T2 21 channels at 500 Hz | [NP-FW-HUB-001 §8.2; firmware/hub_control/include/np_hub_config.h NP_QEEG_SAMPLE_RATE_HZ] |
| Cluster buses | 4 I2C masters, 1 MHz capable (inference) | one frame per cluster per 100 ms | [NP-HW-HUB-001 §7.4, §7.5.4, §9.3] |
| `SYNC` | timer output locked to the EEG sample frame | not specified | [NP-HW-HUB-001 §7.4] |
| `SAFE_EN[n]` | 18–20 GPIO, or an expander | not specified | [NP-HW-HUB-001 §7.2.2] |
| `ALERT#` | 1–18 interrupt inputs | not specified | [NP-HW-HUB-001 §7.4] |
| eMMC | SDMMC, 8-line, 10 pins | 3.3 V | [pending-decisions `OI-FWHUB-62`] |
| Audio | SAI to I²S codec, plus codec control bus (inference); mesh-impedance measurement | not specified | [NP-FW-HUB-001 §8.5; firmware/platform/include/np_sw02_platform_hal.h np_mod_audio_hal_*] |
| tACS/tDCS | DAC output, current, charge and impedance read-back (ADC) | not specified | [firmware/platform/include/np_sw02_platform_hal.h np_mod_stim_hal_*] |
| VNS and HRV | stimulator control, impedance ADC, EEG reference switch, PPG ADC | PPG 200 Hz | [firmware/platform/include/np_sw02_platform_hal.h np_mod_vns_hal_*; firmware/hrv_biofeedback/include/np_hrv_config.h] |
| Cervical VNS (T2) | accessory-present input, impedance measurement | not specified | [firmware/platform/include/np_sw02_platform_hal.h np_cvns_hal_*] |
| Goggles | LED drive channels, Hall interrupt (must not be polled), IR eye-open input | not specified | [NP-FW-HUB-001 §8.6 REQ-FWHUB-21] |
| Intranasal | PWM for 2 wavelengths × 2 sides, photodiode ADC, sleeve code read, contact input | not specified | [NP-FW-HUB-001 §8.7; firmware/platform/include/np_sw02_platform_hal.h np_mod_ins_hal_*] |
| Status LEDs | 2 dimmable outputs, green and amber, plus red fault (inference on dimming) | breathes; tracks session frequency | [hardware-detail §4.7; NP-FW-HUB-001 §5.5a] |
| Hub fan | tachometer input, speed output (inference) | not specified | [NP-REQ-FANHEALTH-001 §2 SR-FAN-05; NP-FAI-HUB-001 FAI-HUB-25] |
| Bluetooth 5.3 LE and Wi-Fi 6 | module interface not chosen; Wi-Fi has no firmware driver | not specified | [pending-decisions `OI-FWHUB-43`, `OI-FWHUB-56`] |
| USB | on-chip high-speed USB with PHY | 480 Mb/s class (inference) | [hardware-detail §4.1] |
| Run control | 1 input: the rear toggle or a new button | undecided | [pending-decisions `OI-FWHUB-42`] |

- Firmware must not use `VSWRST` (`RCC_BDCR`) with the internal converter: the core voltage drops and does not recover (ES0620 §2.2.15, no workaround). [NP-EMC-SMPS-001 §2.6]
- ADS1299 filters must reject multiples of 1.024 MHz, because the 2.4 MHz converter has no stated tolerance (`OI-EMCSMPS-03`). The bank is at the PAN, but its clock source is still to be chosen. [NP-EMC-SMPS-001 §6]

- eMMC: 1 SDMMC controller, 8-line bus, 10 pins, 3.3 V only as the driver stands; optional card reset pin undecided. SDMMC1 on VDDIO4 is recommended in the log, not decided: SDMMC2 with 8 lines would need two I/O supplies, which the driver refuses. [pending-decisions `OI-FWHUB-62`]
- Audio: at least 1 SAI block; each candidate package has at most two. [pending-decisions `OI-FWHUB-56`]
- Wi-Fi module on SDIO, if chosen, takes the second SDMMC, which only X0 and L0 have; the module's interface is not chosen (`OI-FWHUB-43`). [pending-decisions `OI-FWHUB-56`]
- USB: PHY needs a 24 MHz reference; at 48 MHz the reset clock settings already give it. Whether the chip's own USB-C controller negotiates power is open. [pending-decisions `OI-FWHUB-58`, `OI-FWHUB-72` (3)]
- `PC13-15`, `PH0` and `PH1` cannot be used for the eMMC. [pending-decisions `OI-FWHUB-62`]

## 6. Mechanical and thermal limits

- Chip-level power and thermal figure: not stated until sourced or measured (`OI-PWR-14`). [hardware-detail §4.1]
- Cranial PBM is thermally bound before it is electrically bound: 30.5 W emitter whole-lattice / 8.8 W at N=6 / 17.5 W at +35 °C. [hardware-detail §4.5]

- Socket lattice may move within 30–128 sockets with no hub Gerber change; only the inner-bowl cluster-board count and FPC fan-outs move, so REG-1 does not block hub PCB tooling [NP-HW-HUB-001 §4.3]
- Cluster shape decided (CLUSTER-1, 2026-07-30): 7-hex flower where possible, partial flowers of 3–6 tiles at the boundary [NP-HW-HUB-001 §4.4]
- Flower at W = 40 mm, R_m = 87 mm: span 122.2 mm, arc 89.2°, dome depth 25.1 mm (an 8-tile cluster: 161.8 mm, 136.8°, 55.0 mm); a single tile is 3.1 mm deep [NP-HW-HUB-001 §4.4]
- Cluster board sits at its cluster's centroid in the inter-bowl gap beside the clamp actuator, on short symmetric FPC tails; photodiode lines are current-mode analog and must be guarded away from LED drive (HUB-DRC-C15) [NP-HW-HUB-001 §4.4]
- MECH-2 verifies the flower only: plate seating, one-handed ≤1 N input force, RISK-22, at the 122 mm span [NP-HW-HUB-001 §4.4]

- Boost conversion loss ~1.8 W lands on the hub's fan-served side, outside the 42 °C scalp envelope. [NP-HW-HUB-001 §7.4]
- Moving the boost inside the helmet envelope is barred until `NP-EMC-CAV-001` §4 and §6 are re-derived with it as a source (`OI-EMCCAV-03`); hub siting triggers nothing. [NP-HW-HUB-001 §7.4]

- If TIA + ADC move onto the tile, they sit inside the 42 °C scalp / 62 °C junction envelope beside ~25 W instantaneous, ~6.25 W average of emitters; on the carrier they sit in the cooler inter-bowl gap. Open (`OI-HUB-C17` item c), deferred to the module heat-sink design. [NP-HW-HUB-001 §7.5.0a]

- Boost loss of ~1.8 W is dissipated on the fan-served hub side [NP-DRV-SHELL-002 §5.4].
- Connector positions on the hub: 20, for 18 clusters; re-derive after any REG-1 re-cut (HUB-DRC-C02) [NP-HW-HUB-001 §12].

- Cluster tails are laminated into the inner bowl and converge on the posterior aggregation node at the occiput centreline; they are not a harness. [NP-DRV-SHELL-002 §4.2]
- No residual slot in the shell may exceed ~2.5 mm (λ/20 at 6 GHz), so the hub link shares the one posterior aperture. [NP-DRV-SHELL-002 §4.3]
- The boss contact grouping must be settled before MECH-1 cuts the posterior boss. [NP-DRV-SHELL-002 §4.3]
- The 18 cluster controllers dissipate continuously into a stagnant inter-bowl gap, and no per-board power figure exists (`OI-SHELL2-11`). This argues for keeping functions on the hub where there is a choice (inference). [NP-DRV-SHELL-002 §10.3]

- PBM emitter aggregate ceiling for the sealed cavity (study model): 27.6 W at 0.41 m²K/W (conservative), 49.1 W at 0.23 m²K/W (optimistic). Applies to PBM emitters only, not the hub. [NP-PWRSRC-001 §4.1]
- Hub electronics, fan, Helmholtz coils and EEG front end sit in a "Hub enclosure, externally ventilated"; their heat is "Small and fixed (~6–8 W)". [NP-PWRSRC-001 §4.4]

- Hub placement: externally mounted at the occipital arch, outside the shielded shell, beside the Boa dial. This is a working assumption, not a CAD lock (`OI-HTOOL-01`). [NP-TOOL-HUB-001 §2]
- Core converter loss: 27 mW typical, ~307 mW at the hot extreme (estimate); coil up to 67 mW, damper ~21 mW. [NP-EMC-SMPS-001 §2.3, §2.5]
- Air temperature beside the processor inside the hub is not known (`OI-PWR-14`). [NP-EMC-SMPS-001 §2.4]
- T1 peak ~45–50 W is "NOT REACHABLE" thermally: 37.5 W distributed, 15.8 W at 6 tiles (after its Rev 2). This limit is in the vault, not the hub. [NP-PWR-THERM-001 §9]

- Hub enclosure features the board must leave room for: probe dock (outside), Boa cable channel with bend radius ≥ 12 × lace diameter, fan/heatsink cavity behind a quarter-turn door with louvre slots ≤ 6 mm. The Boa channel must be kept thermally and mechanically apart from the fan cavity. [NP-TOOL-HUB-001 §3 F-01, F-03, F-04]
- Hub fan and sink carry the hub's own electronics load, not the tile heat path: fan loss leaves the tile sink resistance unchanged. [NP-TOOL-HUB-001 §3 F-04 note of 2026-09-08, citing NP-THERM-SINK-001 §2.3, §11]
- Fan RPM must be read by the hub and logged to SHDR; a commanded speed change must be trackable. This needs a tachometer input and a speed-control output (inference). [NP-FAI-HUB-001 §6 FAI-HUB-25]
- Port-cover tethers ≤ 20 mm, unable to reach the fan grille in any orientation; this constrains connector position relative to the fan. [NP-TOOL-HUB-001 §4 HUB-MDR-05]

- STM32N657 junction-to-ambient resistance: 30.4 °C/W for VFBGA264 (31.9 VFBGA223, 32.0 VFBGA198, 27.8 VFBGA178); maximum junction 125 °C. [pending-decisions `OI-PWR-14`]
- Hub power and thermal figures still carry the RT1062's draw; no chip-level total exists for the STM32N657, only core current (`OI-PWR-14`, not started). [pending-decisions `OI-PWR-14`]

- Safety MCU cuts on the hub NTC at 62 °C (`np_thermal_interlock.c`, `NP_NTC5`, ADC1 channel 16). [NP-HW-HUB-001 §11 OI-HUB-C24]

## 7. Contradictions

- **T2 peak power.** "T2 peak ~70–74 W, 20 V/5 A (100 W EPR)" against ~176 W on 48 V/5 A for T2 with TMS (`SPEC-TMS-04`). Edit of the table is routed as `OI-PWRTH-06`. [hardware-detail §4.5, both sides]
- **USB speed (inference).** "USB-C 3.2 Gen1" against the MCU's only USB being USB-HS OTG, a 480 Mb/s interface. [hardware-detail §4.1, both sides]
- **Cluster board count.** 80 sockets gives 10 boards at 8 per cluster, 128 gives 16, 7-tile flowers give 19 at n=128 [NP-HW-HUB-001 §4.1]; "18 STM32G071 cluster controllers" [hardware-detail §4.3, from NP-DRV-SHELL-002 §3.2].

- Where the TIA, gain switch and LED drive sit. NP-HW-HUB-001 §3.1/§3.4 puts the TIA, DG2788A and LED drive on the cluster board; §4.4 says the cost argument built on that per-board BOM is void because `NP-HW-HEXTILE-001` Rev 1 moved the driver and TIA onto the module (OI-HUB-C15). Board designer must settle this before drawing a cluster board [NP-HW-HUB-001 §3.1, §3.4, §4.4]

- **Tier 0/1 topology.** §5.1 and §5.2 describe one I2C instance and a single shared bus with address-strapped controllers; §7.4 describes 4 × LPI2C with one PCA9548A each, 32 segments, 18 used and 14 spare (adopted by NP-DRV-SHELL-002 Rev 2 §3.4). OI-HUB-C15 owns rewriting §5.2 to the two-level UID-addressed tree, and leaves open whether there is one PCA9615 pair or four. Neither is short of capacity at 18 controllers. [NP-HW-HUB-001 §5.1, §5.2, §7.4]

- Resolved, historical: Rev 4 and earlier put the DG2788A count at 10 at n = 80; Rev 5 corrected it to 18, one per controller (`NP-HW-HEXTILE-001` §8.2.1, clusters of 3–6 tiles). Any "10" still found elsewhere is superseded. [NP-HW-HUB-001 §6.3]
- Amplifier count: §6.4 says "10 amplifiers instead of 160"; §6.3 gives one per cluster, which is 18 at the v1 lattice. The 10 looks like a stale count from before the 18-controller revision (inference). [NP-HW-HUB-001 §6.3 vs §6.4]
- §6.5 sizes the scan for pulsed PBM at 2–40 Hz and ≤ 25 % duty, while duty and mode are stated to be the protocol's own; a protocol with an ON window under ~2.56 ms would break `HUB-REQ-C01` (inference). [NP-HW-HUB-001 §6.5 vs CLAUDE.md §3]

- Safety-MCU watchdog. NP-HW-HUB-001 §7.2.6 says a hung main loop leaves pins in their last state because there is no IWDG (OI-RISK2-05); the firmware at the same commit defines an IWDG of 1000 ms. [NP-HW-HUB-001 §7.2.6] vs [CFG: NP_SAFETY_IWDG_TIMEOUT_MS]
- Cluster count. §7.3 costs "× 16" clusters; §7.2.1 and §7.2.5 say 18. [NP-HW-HUB-001 §7.3] vs [NP-HW-HUB-001 §7.2.5]
- Cluster count in firmware. The PA0 comment says "12–16 physical enable lines fanned out from one policy bit"; the hardware document says 18. [CFG: NP_EN_PBM_CRANIAL_PIN comment] vs [NP-HW-HUB-001 §7.2.5]
- Safety-MCU I/O total. §7.2.3 states about 23; its own listed items add to 24 (inference), so about 26 with the two added lines (inference), against the stated about 25. [NP-HW-HUB-001 §7.2.3] vs [NP-HW-HUB-001 §7.2.6]
- `SAFE_ENn` polarity. §7.2.4 says the polarity conflict is "not closed"; §7.2.5 says it was resolved 2026-09-25: two different nets joined by an inverting buffer. §7.2.5 is the later text. [NP-HW-HUB-001 §7.2.4] vs [NP-HW-HUB-001 §7.2.5]
- Enable port comment. The comment says "PB0..PB7", but `NP_EN_CLIN_STIM` is PB8. [CFG: enable GPIO comment] vs [CFG: NP_EN_CLIN_STIM_PIN]
- Main MCU name. §7.2.2 says `SAFE_ENn` is driven by the i.MX RT1062, which is RETIRED; the hub MCU is now the STM32N657. [NP-HW-HUB-001 §7.2.2]

- Socket contact count depends on an open choice: 18 contacts if the carrier keeps the analog front end, 14–15 if it moves to the tile. [NP-HW-HUB-001 §7.5.0a, §7.5.2]
- Host-side read load depends on the same open choice: with TIA + ADC on the tile, per-tile reads take ~18 ms per 100 ms tick at 400 kHz (18 % bus duty; ~7 ms at 1 MHz) for 80 tiles; a cluster-side ADC cuts the transaction count ~8×. [NP-HW-HUB-001 §7.5.4 vs §9.3]
- Cluster board has "no MCU" (carrier "stays passive-plus-switches") in §7.5.3, but carries an STM32G071 in §8.1. [NP-HW-HUB-001 §7.5.3 vs §8.1]

- Who drives `SAFE_EN[n]`: "Direct from the safety MCU" [NP-DRV-SHELL-002 §5.2] and "sourced by the Safety MCU … required" [NP-HW-HUB-001 §7.4 response 4; NP-DRV-SHELL-002 §7.3 row 4], against "remain on the cluster controllers as Class B, hub-commanded" with one safety-MCU line in total [NP-DRV-SHELL-002 §7.1; NP-HW-HUB-001 §7.2.2]. The latest text (SH2-DRC-13, restated 2026-09-25) says the hub drives it and calls the older wording wrong [NP-DRV-SHELL-002 §11 SH2-DRC-13], so the "direct from the safety MCU" rows look stale (inference).
- Permit line on the tail: each load switch needs `PBM_CRANIAL_PERMIT` AND `SAFE_ENn` [NP-HW-HUB-001 §7.2.5], but the 12-pin tail lists only `SAFE_EN[n]` and no permit pin [NP-DRV-SHELL-002 §5.2]. Two signals, one pin (inference).
- Front-end location: "HUB-C17c — OPEN" [NP-HW-HUB-001 §7.5.0], against "this decision effectively resolves OI-HUB-C17c against D-4", front end stays on the controller [NP-DRV-SHELL-002 §3.3a].
- Reset polarity: "Reset polarity unresolved — `RISK-SHELL-03` / OI-RISK4-01" [NP-DRV-SHELL-002 §7.1], against the active-low enable, inverter and pull-downs of `HUB-REQ-C06` [NP-HW-HUB-001 §7.2.5].
- `VLED+` contacts at the socket: 2 [NP-HW-HUB-001 §7.5.5], against 3 + 3 `PGND`, decided 2026-08-11 [NP-DRV-SHELL-002 §5.1.5]. The tail still has 2 + 2 [NP-DRV-SHELL-002 §5.2].
- `HUB-REQ-C06` sends `PBM_CRANIAL_PERMIT` "to all 18 cluster boards" [NP-HW-HUB-001 §7.2.5 (a)]; the 12-pin tail has no contact for it [NP-DRV-SHELL-002 §5.2]. A 13th signal, or a pin reassignment, is needed before the connector is chosen (inference).

- Parting-plane conductors: HUB-DRC-C13 says "<= 120 at n = 80", marked passed [NP-HW-HUB-001 §12]; the tail count is 216 [NP-HW-HUB-001 §8.5].
- Cluster frames per tick: "10 frames per 100 ms tick" at n = 80 [NP-HW-HUB-001 §9.3]; the partition has 18 clusters [NP-HW-HUB-001 §8.2].
- LED rail voltage: "e.g. 12 V", regulated per cluster [NP-HW-HUB-001 §8.5]; 24 V regulated [NP-DRV-SHELL-002 §5.4].
- Hub bus count: "one" cluster bus on the hub [NP-HW-HUB-001 §10]; 4 x PCA9548A on LPI2C1-4 with 18 used segments [NP-HW-HUB-001 preamble, Rev 6].
- PCA9615 count: 2, one per end of one bus [NP-HW-HUB-001 §8.2]; a per-cluster branch segment `SDA`/`SCL` in every tail [NP-DRV-SHELL-002 §5.2]. The two do not describe the same topology (inference) [NP-HW-HUB-001 §8.2; NP-DRV-SHELL-002 §5.2].
- N4 in the tail: 12 conductors are N1 + N2 + N4 + N5 [NP-HW-HUB-001 §8.5]; N4 is a separate shared bundle and the 12th conductor is `SHLD` [NP-DRV-SHELL-002 §5.2].
- Cluster board contents: TIA, PD mux, NTC mux and gain switch listed [NP-HW-HUB-001 §8.1]; driver and TIA+ADC are on-module [NP-HW-HUB-001 §8 banner, citing NP-HW-HEXTILE-001 D-3/D-4].
- Per-tile power: <= 3 W instantaneous, ~0.125 A [NP-DRV-SHELL-002 §5.4]; 6.25 W average / 25.0 W instantaneous for a dual-channel tile at 25 % duty [NP-HW-HEXTILE-001 §9.2]. Open as OI-SHELL2-05 [NP-DRV-SHELL-002 §5.4].

- **Safety-MCU impedance inputs share the SPI pins.** Impedance channels 4 to 7 are set up as analog pins GPIOA 4 to 7 (`np_hal_imp_configure` uses `1U << IMP_ADC_CH[i]` on `NP_IMP_SENSE_PORT`) [firmware/safety_mcu/platform/np_hal_impedance.c np_hal_imp_configure; CFG: NP_IMP0..3_ADC_CH], while "PA5=SCK, PA6=MISO, PA7=MOSI, PA4=NSS" are the SPI link to the main MCU [CFG: SPI1 comment]. As written, the first impedance test would take the heartbeat pins (inference). All of these pins are provisional. Confirmed and recorded as `OI-SWCI-58` (corrected 2026-12-26, check.md #6).
- **Cervical impedance inputs, likely clash.** Channels 8 and 9 are assigned to the two cervical electrodes [CFG: NP_IMP_CVNS_L_ADC_CH, NP_IMP_CVNS_R_ADC_CH]. On the STM32G0 family these inputs are normally on PB0 and PB1, which are the BES and tDCS enables [CFG: NP_EN_BES_PIN, NP_EN_TDCS_PIN] (confirmed in `OI-SWCI-58` against the STM32G071 datasheet; corrected 2026-12-26, check.md #6).
- **NTC channel 4, likely wrong number.** PB11 is paired with ADC channel 12 [CFG: NP_NTC4_PIN, NP_NTC4_ADC_CH]; on this family channel 12 is normally the internal temperature sensor and PB11 is channel 15 (confirmed in `OI-SWCI-58` against the datasheet; corrected 2026-12-26, check.md #6).
- **R-peak capture.** The interface header describes TIM2 input capture on PA8; the driver uses a plain interrupt because nothing in the tree confirms PA8 has a TIM2 route [firmware/safety_mcu/platform/np_hal_rpeak.c header comment; NP-SW-CI-001 OI-SWCI-29].
- **Independent watchdog.** NP-HW-HUB-001 §7.2.6 describes a hung safety-MCU loop with no watchdog; the log records the watchdog built on 2026-09-25 and `OI-RISK2-05` closed [completed-decisions 2026-09-25 `OI-RISK2-05`]. The log and code are the later sources.
- **Accessory ports.** The enclosure document lists USB-C and DFU/service ports; the accessory documents need hub accessory ports it leaves out [NP-TOOL-HUB-001 §7 OI-HTOOL-08; NP-HW-NASAL-001 §2 A12.7].

- Vault LED rail voltage. Settled at 24 V (corrected 2026-12-26, check.md #4). NP-HW-HUB-001 §7.5.5 still describes the earlier 12 V estimate in NP-DRV-SHELL-002; NP-HW-HEXTILE derives 24 V twice (contact current and string length). At 12 V one tile takes 2.08 A, 1.04 A per `VLED+` contact, with no margin on the ≥1.0 A rating. [NP-HW-HUB-001 §7.5.5]
- `VLED+` contacts per tile. Settled at 3, with 3 `PGND`, by the principal on 2026-08-11 (corrected 2026-12-26, check.md #3). The 2 and 4 in NP-HW-HUB-001 §7.5.5 are both retired. [NP-DRV-SHELL-002 §5.1.4, §5.1.5]

- T1 peak: "T1 peak ~45–50W (65W PD)" [CLAUDE.md §4.5; hardware-detail §4.5], against "NOT REACHABLE — 38.4 W distributed, 15.9 W at N = 6" [NP-PWR-THERM-001 §9]. The table edit is routed to `OI-PWRTH-06`.
- Converter coil value: 0.9 µH typical (DS14791 §3.4.4) against 1 µH (DS14791 Table 28, AN5967); the document uses 1 µH. [NP-EMC-SMPS-001 §2.2]
- Core current maximum: 789 mA with an external supply (Table 34) against 1,051.3 mA with the internal converter (Table 35); the larger governs. [NP-EMC-SMPS-001 §2.1]
- Hub location of the EEG connector: "Hub PCB EEG connector → occipital arch main trunk" [NP-TOOL-HUB-001 §2, citing NP-DRV-SHELL-001 Rev 2], against the ADS1299 bank at the PAN and no EEG connector on the hub PCB [NP-DRV-SHELL-002 §7.1; NP-HW-HUB-001 §7.4].

- Fan purpose: the enclosure rationale ties fan loss to "scalp face > 42 °C" [NP-TOOL-HUB-001 §3 F-04; NP-FAI-HUB-001 §6], but the fan is found not to be in the tile heat path [NP-TOOL-HUB-001 §3 F-04 note, citing SPEC-SINK-03].
- Probe-dock retention, port count and ingress rating are all gated, so the hub mould cannot be cut. [NP-TOOL-HUB-001 §3 F-01 gate, §7 OI-HTOOL-06]

- Standby: the 1 W "Standby" mode of the power table cannot use the chip's Standby mode. [pending-decisions `OI-PWR-14`, against hardware-detail §4.5]
- Hub non-PBM overhead: "~6–8 W" [NP-PWRSRC-001 §4.4, §7.3] was measured against RT1062 assumptions, none of which carry to the STM32N657 [pending-decisions `OI-PWR-14`].

## 8. Open items

- `OI-HUB-C02`: PD mux selection, leakage and charge-injection bench. [NP-HW-HUB-001 §6.2]

- `OI-HUB-C05`: PWM sync routing from a T1-C smart module (on-module ATtiny402 owns PWM, `CONFIG` bit2 `sync_enable` reserved) to the cluster controller is "not yet defined"; blocks T1-C dose accuracy. [NP-HW-HUB-001 §6.5; NP-FW-PBM1064-001 §5.1]

| ID | What it blocks | Source |
|---|---|---|
| OI-HUB-C20 | Safety-MCU package and pin count, so its symbol and footprint | [NP-HW-HUB-001 §7.2.3] |
| OI-HUB-C19 | Position of the feed switch relative to the 15–20 V → 24 V boost | [NP-HW-HUB-001 §7.2.6] |
| OI-HUB-C22 | Schematic review of Hub PCB Rev C and cluster board against HUB-REQ-C06 and C07 | [NP-HW-HUB-001 §7.2.5, §7.2.6] |
| OI-HUB-C23 | Firmware and host tests for read-back and `VAULT_FEED_EN` | [NP-HW-HUB-001 §7.2.6] |
| OI-FMEA-06 | NTC channel count; also reopens the one-bit cranial policy if it finds a one-cluster hazard | [NP-HW-HUB-001 §7.2.1, §7.2.3] |
| OI-HEXTILE-14 | CLOSED 2026-08-16 (18 connectors, 20 positions). The conductor count is now `OI-HUB-C25` (corrected 2026-12-26, check.md #5) | [NP-HW-HEXTILE-001 §11; NP-HW-HUB-001 §11] |
| OI-SWCI-27 | Pull-up value on `PBM_CRANIAL_EN#` | [NP-HW-HUB-001 §7.2.5] |
| OI-SWCI-49 | Final IWDG timeout | [CFG: NP_SAFETY_IWDG_TIMEOUT_MS] |
| OI-RISK2-05 | CLOSED 2026-09-25: the watchdog is built (corrected 2026-12-26, check.md #5) | [NP-RISK-002 §7] |

### Status in the two logs at the same commit

| Items | Status in the logs | Source |
|---|---|---|
| `OI-HUB-C02`, `C03`, `C04`, `C10`, `C11`, `C12`, `C13` | No entry in either log. Open only in the hub document | [NP-HW-HUB-001 §11; pending-decisions; completed-decisions] |
| `OI-HUB-C05`, `C15`, `C20`, `C21`, `C22`, `C23` | No entry in the pending log. Mentioned in the completed log as raised or left open, not closed | [completed-decisions 2026-08-16 and 2026-09-25 entries; NP-HW-HUB-001 §11] |
| `OI-HUB-C17` item c | The hub document says open; the completed log says it was "effectively" resolved against D-4 on 2026-08-11, thermal half still open | [completed-decisions; NP-DRV-SHELL-002 §3.3a] |
| `OI-HUB-C06`, `C08`, `C19`, `C24` | Pending log names them; open | [pending-decisions] |
| `OI-HUB-C07`, `OI-RISK2-05`, `OI-RISK4-01`, `OI-RISK4-06` | Closed or decided | [completed-decisions 2026-08-16, 2026-09-25] |
| `OI-HEXTILE-14` | Hub document says closed at Rev 6; the shell document and the 2026-08-16 log entry still give it the 12 → 11 conductor decision | [NP-HW-HUB-001 preamble Rev 6; NP-DRV-SHELL-002 §7.1a; completed-decisions 2026-08-16] |
| `OI-FWHUB-42`, `-43`, `-44`, `-56`, `-58`, `-62`, `-72`, `OI-PWR-14` | Pending, each with its own row | [pending-decisions] |
| `OI-PWR-02`, `OI-PWRSRC-10`, `OI-PWRSRC-11`, `OI-PWRTH-06`, `OI-PWRTH-07` | Pending | [pending-decisions] |
| `OI-PWRSRC-09`, `OI-PWRSRC-18`, `OI-SHELL2-05`, `-10`, `-11`, `OI-HTOOL-03`, `OI-SWCI-27`, `-49`, `OI-FMEA-06`, `OI-EMCCAV-03` | No entry in the pending log; open in their own documents, except where a completed-log entry mentions them | [pending-decisions; NP-PWRSRC-001; NP-DRV-SHELL-002 §12; NP-TOOL-HUB-001 §7; NP-SW-CI-001] |

### Further items that block the hub schematic

| ID | What is open | Blocks | Source |
|---|---|---|---|
| `OI-SWCI-34` | Whole impedance front end | Safety-MCU analog schematic and pins | [NP-SW-CI-001 OI-SWCI-34] |
| `OI-SWCI-27`, `-28`, `-29` | Enable pull-up value and rail; NTC pins; R-peak pin route | Safety-MCU schematic | [NP-SW-CI-001] |
| `OI-FWHUB-42` | Which control starts a session without a device | One input and its placement | [pending-decisions `OI-FWHUB-42`] |
| `OI-FWHUB-43` | Wi-Fi role and module interface | Radio schematic, second SDMMC | [pending-decisions `OI-FWHUB-43`] |
| `OI-AUDIOHW-14` | Hub audio output stage, rail and codec | Audio schematic | [NP-HW-AUDIO-001 REQ-AUDIO-04a, §9] |
| `OI-VNSCLIP-06`, `OI-NASAL-07`, `OI-AUDIOHW-07`, `OI-CVNSHW-01` | Accessory connectors, cables, pin orders | Connector schematic | [NP-HW-VNSCLIP-001 §9; NP-HW-NASAL-001 §9; NP-HW-AUDIO-001 §9; NP-HW-CVNS-001 §9] |
| `OI-TACSDRV-02` | T2 compliance voltage | T2 supply | [NP-HW-TACSDRV-001 §3.2] |
| `OI-SHELL2-02` | Boss contact groups and returns | Hub-to-shell connector | [NP-DRV-SHELL-002 §4.3] |

- C17 (vault backplane and LED rail choice) "blocks socket tooling and the carrier schematic; it does not block the Hub PCB". [NP-HW-HUB-001 §7.5.7]

| ID | What is open | Blocks | Source |
|---|---|---|---|
| `OI-EMCSMPS-01` | Coil, capacitors, and the 1.8 V supply; questions sent to ST 2026-12-23, no answer read | Core supply schematic | [NP-EMC-SMPS-001 §6] |
| `OI-EMCSMPS-02` | No share of the 5 µVpp EEG artifact budget given to the core converter, the 1.8 V supply or the 24 V boost | Supply filter and layout targets | [NP-EMC-SMPS-001 §6] |
| `OI-EMCSMPS-03` | ADS1299 filter and clock source | EEG front end | [NP-EMC-SMPS-001 §6] |
| `OI-HTOOL-01` | Hub-to-shell mount, cable entry, strain relief, EMI bonding | Board outline and connector positions (inference) | [NP-TOOL-HUB-001 §7] |
| `OI-HTOOL-03` | Hub ingress rating | Gasket, connector sealing (inference) | [NP-TOOL-HUB-001 §7] |
| `OI-HTOOL-08` | Which ports the hub carries | Connector schematic (inference) | [NP-TOOL-HUB-001 §7] |
| `OI-PWRTH-06` | Correct the locked power table | Supply sizing basis | [NP-PWR-THERM-001 §16] |
| `OI-PWRTH-07` | TMS applicator passive or active; decides whether TMS power passes the hub | T2 power path (inference) | [NP-PWR-THERM-001 §16] |

| ID | Log status | Blocks | Source |
|---|---|---|---|
| `OI-FWHUB-56` | Open; package X0 provisional | Main MCU symbol, footprint, fan-out | [pending-decisions `OI-FWHUB-56`] |
| `OI-FWHUB-58` | Open; internal converter and 48 MHz provisional; EEG and radio noise not measured | Core supply and crystal schematic | [pending-decisions `OI-FWHUB-58`] |
| `OI-FWHUB-62` | Open, "Not decided" | eMMC pins and I/O supply | [pending-decisions `OI-FWHUB-62`] |
| `OI-FWHUB-72` | Started; `NRST` source and USB-C PD role open | Reset and USB-C schematic | [pending-decisions `OI-FWHUB-72`] |
| `OI-PWR-14` | Open, "Not started" | Regulator and thermal sizing | [pending-decisions `OI-PWR-14`] |
| `OI-PWRSRC-11` | Open, BLOCKING (Safety + EE) | Supercapacitor rail, hold-up and discharge path | [NP-PWRSRC-001 §10.1; pending-decisions] |
| `OI-PWRSRC-10` | Open, BLOCKING: which standard the charger's isolation is certified to | Patient isolation concept for the USB inlet | [pending-decisions] |
| `OI-PWRSRC-18` | Open: PD sink has no part or parts-list line | USB-C front end | [NP-PWRSRC-001] |
| `OI-PWR-02` | Open, BLOCKING for T2 power | T2 power path | [pending-decisions] |

Hub items, as NP-HW-HUB-001 §11 states them at Rev 13. Status-log cross-check follows in the next table.

| ID | What is open | Blocks | Source |
|---|---|---|---|
| `OI-HUB-C20` | Safety MCU STM32G071 package not selected; need is ~25 I/O; NTC channel count to be re-derived first (`OI-FMEA-06`) | Safety-MCU schematic symbol, G1 layout | [NP-HW-HUB-001 §11] |
| `OI-HUB-C22` | Realise the permit net: pick an inverting buffer with partial-power-down rating that drives 18 receivers; one named rail for pull-up and buffer; receiver pull-down values; AND at each 24 V load switch; permit read-back route; 24 V vault-feed series switch and its pull-down | Schematic | [NP-HW-HUB-001 §11] |
| `OI-HUB-C23` | Safety firmware for permit read-back and `VAULT_FEED_EN`: pins, boot gate, mismatch check, fault slot | G1; RISK-SHELL-03 | [NP-HW-HUB-001 §11] |
| `OI-HUB-C19` | 24 V boost: siting provisional (hub PCB); converter and magnetics unselected | Schematic, layout area | [NP-HW-HUB-001 §11, §7.4] |
| `OI-HUB-C15` | Merge with the shell and tile documents; tier-1 bus topology still inconsistent | Hub I2C schematic (inference) | [NP-HW-HUB-001 §11, §5.2] |
| `OI-HUB-C17` item c | TIA + ADC on the tile or on the carrier | Socket tooling and carrier schematic; not the hub PCB | [NP-HW-HUB-001 §11, §7.5.7] |
| `OI-HUB-C11` | Hub 3.3 V and cluster-rail current budget; still written for 16 clusters | 3.3 V regulator sizing (inference); pre-prototype | [NP-HW-HUB-001 §11] |
| `OI-HUB-C12` | EMI proof of differential signalling plus bus-quiet window | EMF-1; EEG noise floor | [NP-HW-HUB-001 §11] |
| `OI-HUB-C21` | Enable word uses one bit per modality, Hamming distance 1 from "enabled"; raised, not resolved | Safety SPI format, not the board (inference) | [NP-HW-HUB-001 §11] |
| `OI-HUB-C24` | Hub NTC reaches only the safety MCU ADC (`NP_NTC5`, channel 16), which reports a flag, no temperature; supercapacitor ageing log cannot be built as wired | A second read path or a new SPI field, if the log is wanted (inference) | [NP-HW-HUB-001 §11] |
| `OI-HUB-C13`, `OI-HUB-C10` | No generated socket → cluster table exists | Tail-to-cluster net naming (inference) | [NP-HW-HUB-001 §11] |
| `OI-HUB-C08` | Cluster-tier cost not netted against the retired design | Parts-list sign-off | [NP-HW-HUB-001 §11] |
| `OI-HUB-C02`, `C03`, `C04`, `C05`, `C06` | Cluster-board items: PD mux part, cluster MCU part, pull-ups, T1-C sync, calibration keyed to module UID | Cluster board, not the hub PCB | [NP-HW-HUB-001 §11] |

- Closed hub items: `OI-HUB-C01`, `C07`, `C09`, `C14`, `C16`, `C18`. [NP-HW-HUB-001 §11]
- Open hub checklist rows: `HUB-DRC-C01`, `C03`, `C06`, `C10`, `C11`, `C14`, `C15`. [NP-HW-HUB-001 §12]

## 9. What is missing

- Per-socket FPC pinout and LED drive stage: out of scope of NP-HW-HUB-001 and unwritten. [NP-HW-HUB-001 §1]
- STM32N657 on-chip SRAM use, external memory choice, CPU load, chip-level power: not stated until sourced or measured. [hardware-detail §4.1]

- No sync line or connector contact is defined for T1-C smart-module PWM phase. [NP-HW-HUB-001 §6.5]

- Contact count, part and pinout of the posterior boss connector: not specified. The boss is said to carry 20 tail groups, so about 240 tail contacts plus the EEG link and the fluxgate/coil harness (the sum is an inference). [NP-DRV-SHELL-002 §4.3, §12 OI-SHELL2-02]
- Compliance voltage for the tACS, tDCS, auricular VNS and cervical VNS outputs: not specified in the sources read. The clinical tACS document says no such figure appears anywhere in the set. [NP-HW-TACSDRV-001 §3.2]
- Hub creepage, clearance and patient-leakage figures: not specified. [NP-PWRSRC-001 §9.3; NP-HW-TMS-001 §6.3]
- Analog rails for the stimulation, audio, PPG and safety-MCU front ends: not specified. [hardware-detail §4.5; NP-HW-HUB-001 §7.4]
- Radio module, antenna type and antenna keep-out: not specified. [hardware-detail §4.1; pending-decisions `OI-FWHUB-43`]
- Fan part, voltage and connector: not specified. [NP-TOOL-HUB-001 §3 F-04]
- Goggle LED driver and its channel count: not specified. [NP-FW-HUB-001 §8.6]
- External RAM: whether the STM32N657 needs any is not stated. [hardware-detail §4.1]
- Programming and test access for either processor on the hub, beyond two SWD pins for the safety MCU: not specified. [NP-HW-HUB-001 §7.2.3]

- Hub board outline, mounting holes, component height limit and board stack: not specified; the tooling document excludes PCB layout and has no CAD lock. [NP-TOOL-HUB-001 §1, §2, §7 OI-HTOOL-01]
- The 1.8 V supply, its part and its noise limit: not specified. [NP-EMC-SMPS-001 §2.7]

- USB-C PD sink controller, USB-C receptacle, inrush and over-voltage parts: no part is named in any document. [NP-PWRSRC-001 OI-PWRSRC-18]
- Supercapacitor rail voltage, topology and charge current: not specified. [NP-PWRSRC-001 §10.1]

- No I2C address map or audit for the hub (`HUB-DRC-C10` open). [NP-HW-HUB-001 §12]
- No current budget for the hub 3.3 V rail or the cluster logic rail at 18 clusters. [NP-HW-HUB-001 §11 OI-HUB-C11]
- No package for the safety MCU anywhere in the tree. [NP-HW-HUB-001 §11 OI-HUB-C20]
- No part for the 24 V boost, permit buffer, vault-feed switch, tail connector or `SYNC` driver. [NP-HW-HUB-001 §7.4, §11]

