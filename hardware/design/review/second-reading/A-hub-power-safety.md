# A. Control hub, power tree and safety lines: review notes

**Read at commit:** `b24d0dc0c`.

**Status:** COMPLETE for the scope below. Read-only extraction; it decides nothing.

**Scope:** the control-hub PCB (Rev C, not yet designed), its power tree, and the safety lines that start on it. Tiles are in file B, cluster controllers and shell wiring in C, mechanics in D, EEG and the PAN in E.

**Short names:** HUB = `docs/np_hw_hub_001.md` · SHELL2 = `docs/np_drv_shell_002.md` · HEXTILE = `docs/np_hw_hextile_001.md` · FWHUB = `docs/np_fw_hub_001.md` · HD = `docs/reference/hardware-detail.md` · PWRSRC = `docs/np_pwrsrc_001.md` · BUD = `docs/np_pwr_budget_001.md` · PTH = `docs/np_pwr_therm_001.md` · SMPS = `docs/np_emc_smps_001.md` · SWCI = `docs/np_sw_ci_001.md` · TOOL = `docs/np_tool_hub_001.md` · FAI = `docs/np_fai_hub_001.md` · FMEA = `docs/np_fmea_001.md` · PEND = `docs/status/pending-decisions.md` · CFG = `firmware/safety_mcu/include/np_safety_config.h` · WIRE = `firmware/common/include/np_spi_wire_types.h` · HAL = `firmware/platform/include/np_sw02_platform_hal.h` · HI = `docs/human-input/`.

**Marks.** DECIDED, PROVISIONAL, OPEN and RETIRED are the source's own status. **(inference)** is our reading. **(ST, unchecked)** rests on general knowledge of the ST part or the USB PD standard and must be checked against the datasheet. "Not specified" means no source read gives a value. No costs are given. Every shielding dB figure is a design target, never a measurement. HUB, SHELL2, PWRSRC, BUD, PTH and SMPS are all DRAFT. Names such as LPI2C, LPSPI and SAI3 belong to the retired i.MX RT1062: only the function and count carry over.

## 1. Parts

### 1.1 On the hub PCB

| Function | Part | Qty | Package | Status | Citation |
|---|---|---|---|---|---|
| Main MCU | STM32N657, Cortex-M55, run at 600 MHz. Only N655/N657 have the SAES the RPMB key needs | 1 | X0, VFBGA264; fallback L0, VFBGA223 | Part DECIDED 2026-12-22; package PROVISIONAL | HD §4.1; PEND `OI-FWHUB-56` |
| Main MCU silicon | Revision X only. Not in the part number, so state it on the purchase order and check the marking | – | – | PROVISIONAL | PEND `OI-FWHUB-56`, `-72` |
| Crystal | 48 MHz; fallback 24 MHz; critical gain below 1.95 mA/V | 1 | not specified | PROVISIONAL | PEND `OI-FWHUB-58` |
| Core converter coil | 1 µH ±20 %, saturation > 3,000 mA, DCR < 0.06 Ω, ≥ 1.05 A RMS, shielded. ST names DFE201612P-1R0M and TFM322512ALVA1R0MTAA | 1 | not specified | Criteria set, part OPEN (`OI-EMCSMPS-01`) | SMPS §2.2, §2.4 |
| Core converter capacitors | Output 4 × 15 µF 6.3 V X5R. `VDDSMPS` 2 × 10 µF + 2 × 1 µF + 2 × 100 nF. `VDDCORE` 1 µF at each of nine pins. Damper 2.2 nF 50 V X7R + 2 Ω | 1 set | not specified | ST reference values | SMPS §2.2, §3.3 |
| Safety MCU | STM32G071 (not G031), 64 MHz, 36 KB SRAM, 128 KB flash. Internal oscillator, no crystal | 1 | **none selected** (§4.4) | Part DECIDED; package OPEN (`OI-HUB-C20`) | HD §4.1; HUB §7.2.3, §11 |
| Mass storage | 8 GB industrial eMMC, SLC cache, 30,000+ P/E | 1 | not specified | Capacity set, part OPEN (`OI-FWHUB-63`) | HD §4.1; PEND |
| Radio | BT 5.3 LE Audio + Wi-Fi 6, antennas in the hub, single rear toggle | 1 | not specified | OPEN: no part, no host bus (`OI-FWHUB-43`) | HD §4.1; PEND |
| USB-C receptacle | Not specified | 1 | not specified | OPEN (`OI-PWRSRC-18`) | PWRSRC §17.2, §20 |
| USB PD sink controller | "no PD silicon is named anywhere in the tree" | 1 | not specified | OPEN (`OI-PWRSRC-18`) | PWRSRC §17.2 |
| Inrush / soft-start into the store | Not specified | 1 | not specified | OPEN (`OI-PWRSRC-18`) | PWRSRC §10.4 |
| Energy store | 22 F supercapacitor, sized to allow 50 % ageing over 5 years | 1 | not specified | Value locked; voltage, ESR and cell count not specified | HD §4.5; PWRSRC §10.1 |
| Vault boost | 15–20 V in, 24 V out, ~35 W, ~1.46 A, ~1.8 W loss | 1 | not specified | On the hub PCB, PROVISIONAL 2026-07-30; part OPEN (`OI-HUB-C19`) | HUB §7.4, §11 |
| Vault-feed switch | 24 V series switch, active-high enable, pull-down at the switch | 1 | not specified | Required (HUB-REQ-C07); part OPEN | HUB §7.2.6, `OI-HUB-C22` (vi) |
| Cranial permit buffer | Inverting; I_off (partial-power-down) rated; drives 18 receivers | 1 | not specified | Required (HUB-REQ-C06); part OPEN | HUB §7.2.5, `OI-HUB-C22` |
| Host I2C segment switch | PCA9548A, 8-channel | 4 (32 segments: 18 used, 14 spare) | not specified | In the Rev C contract | HUB §7.4; SHELL2 §3.4, §7.1 |
| I2C-to-differential transceiver | PCA9615 class, hub end | 1 or 4 | not specified | OPEN (`OI-HUB-C15`) | HUB §5.1, §11 |
| Hub NTC | 10 kΩ, B 3950 K, with 10 kΩ fixed resistor; read by the safety MCU only | 1 | not specified | PROVISIONAL, no schematic or datasheet | HD §4.5; `np_thermal_interlock.c` circuit note |
| Audio codec, amplifiers, any piezo high-voltage stage | All amplification is in the hub, none in the cup (REQ-AUDIO-04a) | – | not specified | Location DECIDED 2026-11-09; circuit OPEN (`OI-AUDIOHW-14`) | `np_hw_audio_001.md` §3.1, §8 |
| IMU | "LSM6DSO (or equivalent IMU on the final BOM)" | 1 | not specified | Not selected; board location not stated | `np_priv_rem_001.md`:238 |

No external SDRAM, PSRAM or serial flash is in the design. A serial NOR for the bootloader is an open question (`OI-FWHUB-57`). [FWHUB:1737; PEND]

### 1.2 Not on the hub PCB

- Photodiode mux, TIA, DG2788A gain switch, NTC mux, per-socket PCA9548A, 24 V cluster load switches: on the 18 cluster controllers. "the hub PCB has no per-socket signal of any kind". [HUB §3.1, §6; SHELL2 §3.2]
- ADS1299 bank: at the posterior aggregation node (PAN). SPI returns to the hub. [HUB §7.4; SHELL2 §7.1]
- Clinical tACS / HD-tDCS sources (T2): RECOMMENDED at the PAN on their own board, with compliance-supply magnetics on the hub. Not decided. [`np_hw_tacsdrv_001.md` §4.1.1, `OI-TACSDRV-01`]
- HUB §8's BOM is declared void. Do not take quantities from it. [HUB §8 banner]

## 2. Interfaces

### 2.1 Hub to helmet

- **Tail connectors:** 18 fitted, 20 positions, 12 pins: 216 pins (240 if all fitted). Series, pitch and rating not specified. Build for 12 pins and 20 positions. [HUB §7.4; SHELL2 §7.1, §7.1a]

| Pin | Net | Notes |
|---|---|---|
| 1–2 | `VLED+` | 24 V. ~0.73 A each: one cluster can carry the whole vault current |
| 3–4 | `PGND` | Broadside pair with 1–2 |
| 5 / 6 | `V3V3` / `DGND` | Cluster logic |
| 7 / 8 | `SDA` / `SCL` | 400 kHz |
| 9 | `SYNC` | Broadcast, phase-locked to the EEG frame |
| 10 | `ALERT#` | Open drain, wire-OR per cluster |
| 11 | `SAFE_EN[n]` | Active-high |
| 12 | `SHLD` | Drain / guard reference |

[SHELL2 §5.2, §5.4]. **No pin carries `PBM_CRANIAL_PERMIT`** (§7, item 1).

- **Blind-mate boss:** one posterior aperture. Four segregated contact groups, each with its own return, star-returned at the hub PCB: {N1 power}, {N2/N5 digital and safety}, {N4 post-ADC digital}, {fluxgate/coil}. No return shared between power and fluxgate/coil. Must be settled before `MECH-1` cuts the boss. [SHELL2 §4.3]
- The tails converge on the PAN, not on the hub PCB. How 18–20 tails map through the boss to the hub is not specified. [SHELL2 §4.2]
- **EEG:** SPI only. Signal list, clock and levels not specified. [HUB §7.4]
- **Quiet window:** cluster-bus traffic only in ADS1299 inter-conversion gaps, 500 Hz, 2 ms (HUB-REQ-C03). [HUB §9.4]

### 2.2 USB-C and enclosure ports

- One USB-C inlet for power, data and programming; T1 has no mains path. [PWRSRC §7.1, §18 note; HI `oi-fwhub-44-usb-ethernet-path.md` §2]
- Any PD-compliant charger must work, at reduced power if needed. The app informs and never blocks. [CLAUDE.md §2.2]
- The STM32N657 `VBUS` pins do nothing (ST ES0620 §2.15.1), so attach must be sensed another way. [SWCI §4.22]
- TOOL lists a second "DFU/service" port that no other document has, and omits the accessory ports. The port inventory is OPEN (`OI-HTOOL-08`). [TOOL §3 F-02, §7]
- USB Ethernet (dual-role port, second port, or not built) is undecided and affects the PD controller choice. [`OI-FWHUB-44`]
- USB-C and accessory ports each carry a Layer 5 filter, 30–50 dB design target. Topology not specified. [HD §4.3]

### 2.3 Accessory ports

No connector is selected for any of them. Four of the documents ask for one choice across all head-worn accessories.

| Accessory | Hub provides | Conductors | Open item | Citation |
|---|---|---|---|---|
| Audio cups ×2 | Codec and all amplification; at least two planar and one or two independent bone channels; one in-cup measurement microphone per side | not specified | `OI-AUDIOHW-07`, `-14` | `np_hw_audio_001.md` REQ-AUDIO-04a, §8 |
| Auricular VNS clip | Drive, PPG, A1/A2 EEG references; contact window 500–5,000 Ω; a presence signal a wearer cannot produce | 6, no spare | `OI-VNSCLIP-06` | `np_hw_vnsclip_001.md` §4, REQ-VNSC-12 |
| Intranasal Y-probe | Two sides × 660/808 nm drive, tip photodiodes, optical code + resistive sleeve ID; no NFC, no RF | not specified | `OI-NASAL-07` | `np_hw_nasal_001.md` §2, REQ-NASAL-07 |
| Cervical VNS (T2) | The driver; the accessory is passive | 4, shielded; pin order not specified | `OI-CVNSHW-08` | `np_hw_cvns_001.md` A14.4, REQ-CVNS-01 |
| Vibrotactile pad (roadmap) | ~80–120 mW; port "existing 500mA capability". Both figures unsourced | 3 | `UC-260`, `UC-261` | `accessories-roadmap.md` |
| T2 cap | tES drive and EEG terminate at the PAN | not specified | `OI-TCAP-05` | `np_hw_tcap_001.md` §8 |
| TMS coil (T2) | See §3.5. Not the shared accessory connector | not specified | `OI-TMS-06` | `np_hw_tms_001.md` §8 |

A change to an accessory port lands on both tiers or neither (`REQ-UPG-03`). [CLAUDE.md §1]

### 2.4 Safety SPI link

- Main MCU is master, STM32G071 slave. Mode 0, 8-bit, MSB first, full duplex, clock 10 MHz or less, hardware NSS. [`np_safety_spi.c`:131–136; FWHUB §7]
- Frames are told apart only by NSS-delimited length, so NSS must stay asserted for the whole frame: heartbeat 66 B every 200 ms, session signature 134 B, protocol key 40 B, plus 76, 34, 12 and 10 B commands. [WIRE; CFG:192–194]
- No interrupt, ready or reset line between the two MCUs is specified. Pulls on NSS and SCK for a hub in reset: not specified. [CVNS firmware doc `np_fw_cvns_001.md` §5.1]

### 2.5 Indicators and controls

- Left temple: green power LED. Right temple: amber in-use LED. Fault: the power LED blinks red, so that position needs two colours **(inference)**. Stealth hides them; safety faults always show. [HD §4.7; FWHUB §5.5a]
- They sit on the headset, so they need conductors from the hub **(inference)**; none are listed.
- A separate fault indicator belongs to the safety MCU, on a different GPIO port from the enables. [FMEA-M08-04; HUB §7.2.3]
- Rear toggle: circuit not established. Run control (toggle or a new button) is undecided. [PEND `OI-FWHUB-42`; `np_pairing_reset.h`]

## 3. Power tree

### 3.1 Chain

USB-C PD → 22 F store (rail not specified) → 24 V boost → `VAULT_FEED_EN` switch → PAN → per-cluster load switch → `VLED+`. **(inference: assembled from HUB §7.2.5, §7.2.6, §7.4; no source draws it)**

### 3.2 Input contracts (locked table, electrical draw)

| Mode | Draw | Contract |
|---|---|---|
| Standby | 1 W | 5 V / 0.5 A |
| EEG only | 2.5 W | 5 V / 1 A |
| Standard T1 | ~17–20 W | 15 V / 2 A |
| T1 peak | ~45–50 W | 20 V / 3 A |
| T2 standard | ~44–46 W | 20 V / 3 A |
| T2 peak (1170 nm) | ~70–74 W | 20 V / 5 A |
| T2 + TMS (proposed, not in the locked table) | ~176 W | 48 V / 5 A, 240 W EPR; conditional on `OI-PWR-02` |

[HD §4.5; PTH §9]

- T1 peak cannot be sustained: 37.5 W distributed, 15.8 W at six tiles. It is still a real transient the supply must cover. [PTH §3b, §6]
- TMS and 1170 nm never run together: size for the larger, not the sum. [PTH §9]

### 3.3 Rails

| Rail | Figures | Source | Status | Citation |
|---|---|---|---|---|
| 24 V vault | ~35 W, ~1.46 A. Regulated independently of the PD contract. Loop bandwidth ≥ 10× the highest PBM PWM frequency (HUB-REQ-C04) | Boost from 15–20 V | Voltage DECIDED; siting PROVISIONAL | HUB §7.4, §7.5.0 |
| 3.3 V logic | Tile side ~310 mA (6 active, 74 standby); 2.0 A if all 80 active, "over budget". Hub total not specified | not specified | OPEN (`OI-HUB-C11`) | BUD §3.5; HUB §11 |
| 1.8 V to `VDDSMPS` | ≥ 644 mA for the converter alone. Never above 1.89 V, ripple and overshoot included | not specified; ST's example uses a 3 A switcher | Not designed (`OI-EMCSMPS-01`) | SMPS §2.4, §2.7 |
| `VDDCORE` | 0.782–0.842 V; design to **1,051 mA**, not 789 mA; peak coil current 1.17 A. Nothing else on this rail | Internal converter, 2.4 MHz typical | PROVISIONAL 2026-12-23 | SMPS §2.1–§2.3 |
| eMMC I/O | 3.3 V only, up **before** the main MCU leaves reset, and stays up. Software cannot check it. Same source as `VDD` meets this | not specified | OPEN (`OI-FWHUB-62`) | PEND |
| Audio, stimulation compliance, goggles, laser/TEC, fan, coil drive | not specified | not specified | OPEN | §9 |

- Lay out for the external core-supply build as well if the test plan is kept: `VDDSMPS` and `VDDA18PMU` to `VSS`, `VLXSMPS` floating, `VFBSMPS` to the external rail. Changed by assembly only, never while powered. [SMPS §4.1]
- Firmware halts until the board's core supply is declared. [PEND `OI-FWHUB-58`; `np_boot_supply.c`]
- Non-PBM overhead ~6–8 W as one lump, from the retired-MCU era. [HEXTILE §9.1]
- Tile peak is 25.0 W (1.04 A) or ~18.6 W (0.78 A), undecided (`OI-HEXTILE-20`), and no 660/808 nm emitter is selected (`OI-HEXTILE-02`). Every vault current is therefore provisional. [BUD §3.5; HEXTILE]
- Whole-vault full drive is not permitted: a firmware budget plus a "PDN feed hard cap". Cap value and circuit not specified. [SHELL2 §5.4]

### 3.4 Sequencing, inrush and loss of power

- `VAULT_FEED_EN` stays LOW at boot until the permit reads LOW (HUB-REQ-C07 (c)). [HUB §7.2.6]
- 22 F takes ~7.3 s per volt at 3 A **(inference, C·ΔV/I)**, so soft-start and a defined "charging" state are needed. [PWRSRC §10.4]
- Start-up from a 5 V contract, and whether the 24 V rail is off at 5–9 V, is not specified.
- **No hold-up requirement exists:** no time, energy, rail voltage or usable depth of discharge. There is no battery. `OI-PWRSRC-11` is OPEN and BLOCKING; its question to Safety and EE is an unsent draft. [PWRSRC §10.1, §19, §20; HI `oi-pwrsrc-11-hub-hold-up.md`]
- It matters now: pulling USB-C is the accepted stop when the app link is down (principal, 2026-10-28), and `SWR-SS-08` requires "a bounded, defined termination, not a collapse of the rails". [`np_sw_001.md`:511]
- Options put to Safety/EE: accept the power-loss end if measured safe; store enough to ramp down; or a passive discharge path on every output. [HI `oi-pwrsrc-11` §4]
- The main MCU's own supply monitors do not work for the I/O, USB and core supplies (ES0620 §2.2.29), so power-fail detection there must be external **(inference)**. [SWCI §4.22]

### 3.5 Second inlet, TMS

- A second PD sink on the hub is DECLINED by PTH (a draft; no separate principal ruling found, so PROVISIONAL). The lead option puts the TMS inlet on the TMS driver's own enclosure; the fallback is one 48 V/5 A hub inlet. [PTH §11; BUD §8 `OI-PWR-04`; `OI-PWRTH-07`]
- A 48 V input would turn the 24 V boost into a buck. [PWRSRC §7.3]
- TMS: 169 W average recharge, 176 W with overhead, 28 µF at 1,600 V. No safety case exists for that store. The other answer to `OI-PWR-02` is ~2,886 W. [PTH §8.1; `np_hw_tms_001.md` REQ-TMS-05, `OI-TMS-04`]

### 3.6 Governor

- It must work in watts against the negotiated PD contract, not in tiles. [BUD §7 D-4]
- Firmware has "no PD-contract seam yet", so the shipped governor refuses **all** transcranial PBM. Rev C needs a readable contract, by bus or pins **(inference)**. [`np_pbm_power_gov.c`:21–34]
- PD negotiation belongs to the main MCU (Class B), not the safety MCU. [PWRSRC §16]

## 4. Safety

### 4.1 Enable lines

All ten are **active-LOW, open-drain, external pull-up: LOW enables stimulation.** Pads are high-impedance at reset, so only the external pull-up holds them off. Pull-up value and rail not specified (`OI-SWCI-27`). All pins PROVISIONAL until G1. [CFG:6–11, 113–133; `np_gpio_mgr.c`]

| Pin | Mask bit | Line |
|---|---|---|
| PA0 | 0 | `PBM_CRANIAL_EN#`, all cranial PBM |
| – | 1–4 | Reserved, never reuse |
| PB0 | 5 | BES / tACS |
| PB1 | 6 | tDCS |
| PB2 | 7 | Auricular VNS / HRV |
| PB3 | 8 | Visual |
| PB4 | 9 | Intranasal PBM |
| PB5 | 10 | Cervical VNS (T2) |
| PB6 | 11 | TMS (T2) |
| PB7 | 12 | 1170 nm (T2) |
| PB8 | 13 | Clinical tACS / HD-tDCS (T2) |

Allowed mask `0x3FE1`. T2 lines stay withheld unless the signed one-time-programmed tier record says T2 (not in force until `OI-UPG-08`). [HUB §7.2; `np_safety_protocol.h`; CLAUDE.md §4.2]
The main MCU has no stimulation enable of its own: it requests over SPI. [CLAUDE.md §4.2]

### 4.2 The cranial cut (decided 2026-09-25, not built)

`PBM_CRANIAL_EN#` → inverting buffer on the hub → `PBM_CRANIAL_PERMIT` (active-high) → 18 cluster switches.

- **HUB-REQ-C05:** `SAFE_EN[n]` is driven by the hub main MCU, never solely by the cluster it gates. [HUB §7.2.2]
- **HUB-REQ-C06:** (a) buffer on the hub PCB; (b) the pull-up and buffer share **one rail**, because losing only the pull-up rail would enable; (c) pull-down at every receiver, and an unpowered buffer sources nothing; (d) each switch needs `PBM_CRANIAL_PERMIT` AND `SAFE_EN[n]`. SHELL2 adds `ALL_SEATED` as a third term. [HUB §7.2.5; SHELL2 §3.2, §6.2]
- **HUB-REQ-C07:** (a) the safety MCU reads the permit back at the buffer **output**; (b) `VAULT_FEED_EN`, active-high with a pull-down, on its own pin, switch and driver, downstream of every 24 V source; (c) held LOW at boot until the permit reads LOW; (d) two consecutive wrong HIGH reads cut the feed, latch, and need a power cycle. [HUB §7.2.6]
- Bench proof required for: pull-up open, pin shorted to ground, buffer supply lost. Feed-off time limit not specified. [HUB §7.2.6]
- The other nine lines get no read-back, by decision. [HUB §7.2.6 (ii)]

### 4.3 Other safety-MCU pins

| Pin | Function | Notes | Citation |
|---|---|---|---|
| PA4 / PA5 / PA6 / PA7 | SPI1 NSS / SCK / MISO / MOSI | No internal pulls | CFG; `np_hal_spi.c` |
| PA8 | `RPEAK_IN` | Active-high, 5 ms pulse from the main MCU, internal pull-down | CFG:136–139 |
| PA1, PA2, PA3, PB10, PB11 | Five cranial NTCs | Count of five is from the retired five-slot design (`OI-FMEA-06`) | CFG:278–292; HUB §7.2.3 |
| PB12 | Hub NTC | ADC channel 16 | CFG:293–295 |

**Required but with no pin assigned:** permit read-back; `VAULT_FEED_EN`; protocol-key enrolment button or contact (until named, no key can be enrolled and no session can start, `OI-FWHUB-49`); fault LED; cervical VNS current sense (REQ-CVNS-03); impedance excitation output; NRST; a `PWR_ADEQUATE` input if adopted (proposed, fail-closed and latched, no ruling found). [HUB §7.2.6; FWHUB §7.3; FMEA-M08-04; `np_hw_cvns_001.md` §3; `np_hal_impedance.c`; PWRSRC §16]

### 4.4 Package

- HUB says ~23 I/O, ~25 with HUB-REQ-C07. Its own list sums to 24, so 26. Adding the unassigned pins gives about 32–34 **(inference)**. [HUB §7.2.3, §7.2.6]
- The linker names STM32G071**KB**, a 32-pin part. The pin map uses PB10–PB12, which that package does not bring out **(ST, unchecked)**. So 48 pins looks like the minimum and 64 gives margin **(inference)**. [`stm32g071_flash.ld`:3]

### 4.5 Timing and limits

| Limit | Value | Citation |
|---|---|---|
| Heartbeat / watchdog | 200 ms / 1,500 ms, then all lines off | `np_shared_constants.h`:53–54 |
| Cutoff | < 50 ms at the pin and at the net; never measured | CLAUDE.md §4.2; FMEA `OI-FMEA-01` |
| Safety-MCU hardware watchdog | 1,000 ms nominal, PROVISIONAL; its reset leaves lines to the pull-ups | CFG:56–65 |
| Thermal | Cut at 62 °C, re-arm at 55 °C. Any cranial NTC cuts all cranial PBM; the hub NTC cuts everything | CFG:249–253; `np_thermal_interlock.c` |
| Charge | DC 150 mC/cm² per session; balanced 40 µC/cm² per phase. Computed from **commanded** current | CLAUDE.md §3; FWHUB §7.1 |
| Impedance before enable | 1 kHz, 50 ms, pass ≤ 10 kΩ, interim | CFG:366–393 |
| Cervical VNS cardiac cut | Change > 15 BPM detected ≤ 18 s from onset, then line off < 100 ms from detection; 30 s lockout | `np_hw_cvns_001.md` REQ-CVNS-09 |
| TMS gate | EMF cancellation off 5 ms before, held 50 ms. No safety-MCU pin or code found | CLAUDE.md §4.2 |

### 4.6 Isolation

- The hub stays SELV; mains never enters it. [PWRSRC §9.1, D-5]
- **Undecided and BLOCKING for VE-11 (`OI-PWRSRC-10`):** chargers are IEC 62368-1, the device has IEC 60601-1 applied parts. Whether the hub must provide patient-side separation has no answer. [PWRSRC §9.3, §20]

## 5. Peripheral demand on the STM32N657

There is **no main-MCU pin map**; only the eMMC has a proposed one. No ball count exists to test the X0 package.

| Function | Interface | Count and speed | Notes | Citation |
|---|---|---|---|---|
| Safety MCU | SPI master | 1, ≤ 10 MHz, 4 wires | §2.4 | `np_safety_spi.c`:131 |
| EEG bank | SPI master + DRDY, DMA | 1 bus; 8 ch (T1), 24-bit, 500 SPS; T2 21 ch | START, RESET, PWDN, clock source not specified | `np_mod_eeg.c`; HUB §7.4 |
| Cluster control | I2C master, 400 kHz | 4 | Older text says 1 (§7) | HUB §7.4 |
| `SAFE_EN[n]` | Output | 18, 20 provisioned | Direct or expander: not specified | HUB §7.2.2, §7.4 |
| `SYNC` / `ALERT#` | Output / input | 1 / 18–20, or 1 aggregate | Choice open | HUB §7.4 |
| Audio | SAI | Firmware assumes SAI1, SAI2, SAI3 | Candidate packages have at most two SAI blocks | `np_hw_audio_001.md` §8; PEND `OI-FWHUB-56` |
| eMMC | SDMMC, 8-bit | 50 MHz max, 3.3 V, polled | Recommended, not decided: SDMMC1 on VDDIO4: CK PC12, CMD PH2, D0–D7 = PC8, PC9, PC10, PC11, PH9, PC1, PC6, PC7 | PEND `OI-FWHUB-62`; SWCI §4.20 |
| USB | USB-HS OTG, on-chip PHY | 1 | Device now; host only if Ethernet is built | HD §4.1; `OI-FWHUB-59` |
| PD contract, USB attach | Bus or GPIO | 1 | §3.6, §2.2 | `np_pbm_power_gov.c` |
| Radio | Not chosen | 1 | SDIO would take the second SDMMC, on X0 and L0 only | PEND `OI-FWHUB-43`, `-56` |
| Stimulation drive | DAC, internal or external not specified | 1, shared by BES/tACS and tDCS, plus site routing | VNS drive separate | FWHUB §8.3, §8.4 |
| Stimulation read-back | ADC | Current, impedance, charge per site pair; VNS 1; cVNS 2 | | HAL |
| PPG | ADC + LED drive | 200 Hz each, VNS clip and cVNS | | `np_hrv_config.h`; `np_cvns_config.h` |
| Goggles | LED driver interface not specified | 6 zones per eye, 660/808 nm | Duty must be LED current, never switching. Hall sensor needs an interrupt; IR proximity input | FWHUB §8.6; HAL |
| Intranasal | 4 current drives, 4 photodiode ADCs | | Plus detect and authentication | HAL; FWHUB §8.7 |
| `RPEAK_IN` | Output | 1 | 5 ms pulse | CFG:136 |
| Fan | Speed output, tach input **(inference)** | 1 | RPM must be logged | FAI-HUB-25 |
| IMU, LEDs, rear toggle | not specified | | | HAL |

- `GAIN_SEL` and `ZONE_ID` lines: do not route, RETIRED. [HUB §6.1; `np_pbm_hal.h`]
- **Boot:** the default boot device is serial NOR until a factory fuse is set, so first programming needs a path. eMMC boot has no second bootloader copy (`OI-FWHUB-57`); USB recovery is not written (`OI-FWHUB-59`). [PEND]
- `NRST` driver and debug connector: not specified. The `DEV_BOOT` strap opens debug. [PEND `OI-FWHUB-72`, `OI-SEC-02`, `-04`]
- eMMC pins must never see 3.3 V while the 1.8 V range is selected: it damages the part. [SWCI §4.20.1]

## 6. Mechanical and thermal limits

- **Not specified:** board outline, stack-up, thickness, mounting, height limits, connector positions, ingress rating. [TOOL §1, `OI-HTOOL-01`, `-03`]
- The hub sits outside the shielded shell at the occipital arch, next to the Boa dial. A working assumption, not CAD-locked. [TOOL §2]
- The housing is CFRP-filled polymer and also holds the antennas. The effect on the radios is not addressed **(inference: raise it)**. [TOOL §3 F-01]
- Fan behind a quarter-turn door; louvres ≤ 6 mm; port-cover tethers ≤ 20 mm. Fan and heatsink not sized. [TOOL §3 F-02, F-04]
- The hub heatsink takes hub electronics only, not tile heat. [HUB `OI-HUB-C19`]
- Known hub heat: 24 V boost ~1.8 W; core converter 27 mW typical, ~307 mW at the hot extreme (estimate). Total not specified. Main MCU 30.4 °C/W junction to ambient (VFBGA264), 125 °C maximum. [HUB §7.4; SMPS §2.5; PEND `OI-PWR-14`]
- PBM is limited by heat before supply. Emitter ceilings at 25 °C with the graphite spreader: 30.5 W whole lattice, 8.8 W at six tiles, 17.5 W whole lattice at +35 °C. On the bare shell, 4.6 W at six tiles. [PTH §3]
- The boost must stay outside the shielded envelope unless `NP-EMC-CAV-001` §4 and §6 are re-derived. [HUB §7.4]
- **EMC layout:** close the core converter loop on the hub; small `VLXSMPS` copper, far from the antennas; `VSSSMPS` to ground; filter the ADS1299 supply and inputs for multiples of 1.024 MHz. The converter's 7.2 MHz third harmonic is only 0.44 % from an EEG alias. [SMPS §3.2, §3.4]
- No spread-spectrum or dithered PWM on LED drivers; bus traffic and PBM edges locked to the EEG frame. [SHELL2 §9.5 REQ-EMI-03, -04]
- **Checklist rules for this board:** no per-socket net or socket-count constant (C01); positions ≥ cluster count (C02); I2C address audit (C10, open); cluster rails gated upstream of the cluster MCU (C11, open); cluster traffic only in EEG gaps (C14, open). [HUB §12]
- The FAI has no electrical test of the hub board beyond fan telemetry. [FAI §6]

## 7. Contradictions

1. **The tail has no conductor for the permit.** HUB §7.2.5 (a) sends `PBM_CRANIAL_PERMIT` "to all 18 cluster boards"; (d) ANDs it there with `SAFE_EN[n]`. SHELL2 §5.2's 12 pins, adopted by HUB §7.4, have one enable, pin 11. The tail needs a 13th pin, a re-used pin or another path **(inference)**. It bears on the boss, which `MECH-1` tools.
2. **Who drives `SAFE_EN[n]`.** HUB §7.4 response 4: "sourced by the Safety MCU … accepted and **required**"; SHELL2 §5.2: "Direct from the Safety MCU". HUB §7.2.2: "must be driven from the **hub**". SH2-DRC-13 (2026-09-25) says the older wording "named the wrong commander", so the main MCU drives it.
3. **Star or broadcast.** SHELL2 §7.1a: "`SAFE_EN[n]` **is** a broadcast". HUB §7.4: 18 per-cluster gates commanded by the hub.
4. **I2C topology.** HUB §5.1: one host bus, one differential pair. HUB §7.4 and SHELL2 §7.1: four buses, four PCA9548A, with plain `SDA`/`SCL` in the tail. §7.4 is the later contract; the transceiver count is OPEN (`OI-HUB-C15`).
5. **Safety-MCU pin clash.** PA4–PA7 are SPI1 (CFG), and the impedance driver sets the same pins to analog (`np_hal_impedance.c`:143–145; channels at CFG:410–413). Its channels 8 and 9 share pads with the BES and tDCS enables **(ST, unchecked)**. `OI-SWCI-34` covers the undesigned front end but does not name the clash.
6. **NTC4 channel.** PB11 is given ADC channel 12 (CFG:290–292). On this part PB11 is channel 15 and channel 12 is the internal temperature sensor **(ST, unchecked)**. One cranial zone would then read the chip, not the scalp side.
7. **Open NTC.** FMEA-M04-02: an open sensor is "treated as hardware fault, zone immediately disabled". Code: a count above the 0 °C entry "reads 1 °C", so stimulation continues. [`np_thermal_interlock.c` RANGE note]
8. **Current sense.** REQ-CVNS-03 requires a safety-MCU current-sense ADC. `OI-FMEA-04`: "There is no current-sense ADC in this design and never was".
9. **Conductor count.** HUB-DRC-C13: "≤ 120 at n = 80", ticked, citing §8.5. §8.5 says 216. HUB §3.1 says ~100.
10. **USB speed.** HD §4.1: "USB-C 3.2 Gen1", and "USB-HS OTG" for the MCU's only port, which is 480 Mb/s.
11. **"100 W EPR".** HD §4.5 labels 20 V/5 A as EPR. In USB PD it is the top of the standard range **(standard, unchecked)**. This decides whether an EPR controller is needed for 1170 nm.
12. **T1 and T2 peak.** HD §4.5: 45–50 W and 70–74 W. PTH: 37.5 W is the most T1 can sustain, and T2 with TMS is ~176 W. The table edit is `OI-PWRTH-06`.
13. **Hub inside or outside the shield.** PWRSRC §8: "**inside** that same assembly". TOOL §2: "outside the shielded shell envelope". HUB's boost siting relies on outside.
14. **tDCS ramp at power loss.** CLAUDE.md §3 gives a 30 s ramp and PWRSRC §10.1 calls it hardware-enforced. FWHUB §5.5: "A stop is therefore a cut, tDCS included."
15. **`GAIN_SEL`.** FWHUB §2.1 and `np_safety_spi.c`:135 drive five lines, "binding". HUB §6.1: no such net exists.
16. **Audio streams.** Firmware names SAI1, SAI2 and SAI3; candidate packages have at most two SAI blocks. Each block may carry more than one stream **(ST, unchecked)**, so this is a re-assignment, not proof the part cannot do it.
17. **Boost size.** ~35 W (HUB §7.4) against 38–42 W available to emitters (HEXTILE §9.1). Not reconciled.
18. **Governor stop-gap.** `OI-PWRSRC-12` calls 28 W conservative; PTH §3 gives 8.8 W at six tiles.
19. **Stale text; use the second figure.** Heartbeat 42 B (`np_safety_spi.h`) → 66 B (WIRE). "No IWDG" (HUB §7.2.6) → exists. Net `ATTN#` (HUB §5.1) → `ALERT#`. 12 V rail (HUB §8.5) → 24 V. 10 or 16 clusters (HUB §9.3, §11) → 18, with 20 positions. 31.4 / 8.9 W (PTH headline) → 30.5 / 8.8 W. 32 MB external SDRAM (HD §4.1, retired MCU line) → none.

## 8. Open items that block the board

Most `OI-HUB` rows live in HUB §11, not in the status logs. State is as of the commit read.

| ID | Blocks | State |
|---|---|---|
| `OI-HUB-C20`, `OI-FMEA-06` | Safety-MCU package; gates G1 layout | OPEN; freeze the I/O list first |
| `OI-HUB-C22`, `-C23` | Permit buffer, pulls, read-back, vault switch, two pins | OPEN; C22 blocks Rev C |
| `OI-SWCI-27`, `-28`, `-34` | Enable pull-ups; NTC pins; impedance front end | OPEN, G1 |
| `OI-FWHUB-49` | Key-enrolment pin; every session on real hardware | OPEN |
| `OI-PWRSRC-11` | Hold-up, output discharge | OPEN, BLOCKING; question not sent |
| `OI-PWRSRC-10` | Isolation architecture | OPEN, BLOCKING for VE-11 |
| `OI-PWRSRC-18` | PD controller, receptacle, inrush parts | OPEN |
| `OI-HUB-C19`, `-C11` | 24 V boost part and thermal; 3.3 V budget | OPEN |
| `OI-HUB-C15`, `-C12` | I2C topology; bus noise against EEG | OPEN |
| `OI-HUB-C24` | Hub temperature path to the main MCU | OPEN, two options [PEND:859] |
| `OI-FWHUB-55`, `-56`, `-58`, `-62`, `-63` | MCU port, package, core supply and crystal, eMMC pins and part | OPEN; provisional choices for package, supply and crystal |
| `OI-FWHUB-57`, `-59`, `-72`; `OI-SEC-02`, `-04` | Boot flash, USB recovery, `NRST`, debug lock | OPEN |
| `OI-FWHUB-42`, `-43`, `-44` | Run control, radio, USB Ethernet | OPEN |
| `OI-FWHUB-73` | EEG bias amplifier is off in firmware; the shell bond depends on it | OPEN [PEND:763] |
| `OI-EMCSMPS-01` to `-05` | Core converter parts, EEG noise share, filters, radio limits | OPEN; bench never run |
| `OI-AUDIOHW-07`, `-14` | Audio stage and connector | OPEN |
| `OI-HTOOL-01`, `-08` | Board envelope; port inventory | OPEN |
| `OI-HEXTILE-02`, `-20` | Emitter choice and tile peak, hence the vault current | OPEN |
| `OI-PWR-02`, `OI-PWRTH-07` | TMS supply; whether the hub needs 48 V | OPEN; `OI-PWR-02` BLOCKING for T2 |

**Closed, do not reopen:** `OI-HUB-C07` (one cranial safety bit), `-C09`, `-C16`, `-C18`; `OI-HEXTILE-14` (18 clusters, 20 positions); `OI-RISK4-01`, `-06`. [HUB §11; `completed-decisions.md`]

## 9. What is missing

**Power**
- PD controller, contract list, dead-battery behaviour, and how the main MCU reads the contract.
- Supercapacitor rail, voltage, cell count and balancing, ESR, charge limit, service discharge.
- Hold-up time or energy, and which loads must stay alive.
- Input fuse, TVS, over- and under-voltage limits, brown-out levels, start-up from 5 V.
- Boost switching frequency, soft-start, current limit, ripple limit; vault hard-cap value.
- Per-rail budget for the STM32N657 design. Audio, stimulation compliance, goggle, laser, TEC, fan and coil-drive rails.
- Safety-MCU supply: own regulator or shared, decoupling, reset, BOOT0.

**Circuits**
- Hub-side audio, stimulation DAC and output stages, goggle driver, intranasal driver, PPG front end.
- Fluxgate read-out and Helmholtz drive: no circuit, part, rail, connector or firmware interface found, although shielding relies on it.
- Receivers for the nine non-cranial enables: buffer or direct, logic level.
- How the hub drives 18–20 `SAFE_EN[n]` lines, and their state at reset.
- Values for every pull-up and pull-down on safety, I2C and `ALERT#` nets; hub I2C address map.

**Interfaces**
- Tail, boss and accessory connector parts, ratings and pin orders. USB ESD and CC wiring.
- LED conductors to the temples. Conductors for the five cranial NTCs, and where those sensors sit.
- Radio host bus and antenna feed.
- How the safety MCU is programmed on the board.

**Board**
- Main-MCU pin map, stack-up, outline, height, test points, hub electrical FAI, total dissipation and a board temperature limit.

## 10. Coverage of this review

- **Read in full:** HUB §1–§12; BUD; PTH; SMPS §1–§3; TOOL and FAI bodies; the safety-MCU pin, GPIO, thermal and impedance code.
- **Read in part:** PWRSRC (not §5 except §5.7, §6, §14, §15, §17.3, §22), FWHUB (§2, §5.5a–§5.6, §7, §8), SHELL2, HEXTILE, and the accessory documents.
- **Not opened:** `docs/np_tool_lens_001.docx` (goggles) and `docs/np_fw_emmc_001.docx`. ST, TI and USB documents were not opened either; ST and TI figures are as the project quotes them.
- "Not specified" rests on targeted searches in the partly read documents.
- Written from six parallel reads plus one direct read. Contradictions 1, 2, 5, 7, 9 and 15, the 66-byte frame, the missing PD-contract input and the hold-up gap were then re-checked against the source text.
