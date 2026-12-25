# A. Control hub, power tree and safety lines: review notes

Read at commit `b24d0dc0c`. **IN PROGRESS: first part only, more parts are being merged.**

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
## 2. Interfaces
- **USB-C**, "USB-C 3.2 Gen1 (default, <1 ms)"; PD input. [hardware-detail §4.1, §4.5]
- **Hub to inner bowl**, through the posterior blind-mate boss: differential I2C (Tier 0), `ATTN#` (open-drain), `PBM_CRANIAL_PERMIT`. "~10 conductors per cluster · ~100 total at n=80". [NP-HW-HUB-001 §3.1]
- **Indicators:** left temple green power LED, right temple amber in-use LED, fault shown as power LED red blink. Safety faults fire even in stealth mode. [hardware-detail §4.7]
## 3. Power tree
- **Modes (electrical draw):** Standby 1 W, 5 V/0.5 A · EEG only 2.5 W, 5 V/1 A · Standard T1 ~17–20 W, 15 V/2 A · T1 peak ~45–50 W, 20 V/3 A · T2 standard ~44–46 W, 20 V/3 A · T2 peak ~70–74 W, 20 V/5 A (labelled 100 W EPR). [hardware-detail §4.5]
- **T1 peak is an electrical peak the assembly cannot spend:** T1 device draw thermally admissible 37.5 W distributed / 15.8 W at N=6 after the 2026-09-23 re-loft (`OI-THCOOL-21`; earlier 38.4 / 15.9 W). [hardware-detail §4.5]
- **No TMS row.** `SPEC-TMS-04` puts T2+TMS at ~176 W on 48 V/5 A (240 W EPR), conditional on `OI-PWR-02` (blocking; the other answer is ~2,886 W). TMS and 1170 nm are max(), not sum(). [hardware-detail §4.5]
- **STM32N657 core supply at 600 MHz**, VOS low: external SMPS 143 mA typ, 176 mA max at Tj 25 °C, 789 mA max at 125 °C. Internal converter 141.2 mA typ, 1,051.3 mA max at 125 °C, "the figure to design the converter's parts to". Core supply only, not chip total (`OI-PWR-14`). [hardware-detail §4.1]
## 4. Safety
- Safety MCU owns every stimulation enable GPIO; SPI heartbeat, watchdog and cutoff figures. [hardware-detail §4.1, §4.2; exact figures under the hub §7 entries]
- cVNS cardiac interlock figures are authoritative in `REQ-CVNS-09`; never quote a cutoff time without its detection time. [hardware-detail §4.2]
- Shell is bonded to the EEG DRL output; Layer 5 is USB-C and accessory port filters, 30–50 dB (design target, never measured). [hardware-detail §4.3]
## 5. Peripheral demand on the STM32N657
- USB-HS OTG with on-chip HS PHY (`USBPHYC`); SDMMC1/SDMMC2, with the eMMC host instance assigned in the port; SAES with DHUK. [hardware-detail §4.1]
## 6. Mechanical and thermal limits
- Chip-level power and thermal figure: not stated until sourced or measured (`OI-PWR-14`). [hardware-detail §4.1]
- Cranial PBM is thermally bound before it is electrically bound: 30.5 W emitter whole-lattice / 8.8 W at N=6 / 17.5 W at +35 °C. [hardware-detail §4.5]
## 7. Contradictions
- **T2 peak power.** "T2 peak ~70–74 W, 20 V/5 A (100 W EPR)" against ~176 W on 48 V/5 A for T2 with TMS (`SPEC-TMS-04`). Edit of the table is routed as `OI-PWRTH-06`. [hardware-detail §4.5, both sides]
- **USB speed (inference).** "USB-C 3.2 Gen1" against the MCU's only USB being USB-HS OTG, a 480 Mb/s interface. [hardware-detail §4.1, both sides]
- **Cluster board count.** 80 sockets gives 10 boards at 8 per cluster, 128 gives 16, 7-tile flowers give 19 at n=128 [NP-HW-HUB-001 §4.1]; "18 STM32G071 cluster controllers" [hardware-detail §4.3, from NP-DRV-SHELL-002 §3.2].
## 9. What is missing
- Per-socket FPC pinout and LED drive stage: out of scope of NP-HW-HUB-001 and unwritten. [NP-HW-HUB-001 §1]
- STM32N657 on-chip SRAM use, external memory choice, CPU load, chip-level power: not stated until sourced or measured. [hardware-detail §4.1]
