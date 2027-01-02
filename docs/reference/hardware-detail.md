# Hardware detail — shielding stack, fit system, power table, status indicators

> Relocated from CLAUDE.md §4.1 and §4.2's [cervical VNS](../GLOSSARY.md#tcvns) row (Rev 62) and §4.3, §4.4, §4.5 and §4.7
> (Rev 43), to slim the always-loaded core. Content is verbatim; section numbers are unchanged, so
> an inbound `CLAUDE.md §4.5` citation lands on the same material. **CLAUDE.md §4 keeps §4.2 (the
> safety architecture) and §4.6 (the four operating modes)** — §4.2 is one of the three live
> constraints and is cited more than any other hardware section — plus the invariant of each section
> here.
>
> **Read this file when:** reading processor-stack figures, specifying or reviewing the shielding stack, sizing or fitting the
> headset, budgeting power or selecting a PD source, or working on the status-LED behaviour.
>
> Related: thermal work is `docs/np_therm_*`; the power budget derivation is
> `docs/np_pwr_budget_001.md` and the source analysis `docs/np_pwrsrc_001.md`; charger *policy*
> (which charger ships with which configuration) is `docs/reference/commercial-model.md` §2.2.

### 4.1 Processor stack — detail

> Relocated from CLAUDE.md §4.1 (Rev 62). CLAUDE.md §4.1 keeps the invariants: the part choices, the
> [safety MCU](../GLOSSARY.md#safety-mcu) owning every stimulation enable line, and the separate [UHDR](../GLOSSARY.md#uhdr)/SHDR partitions.

- **Main:** STMicroelectronics [STM32N657](../GLOSSARY.md#stm32n657) · [Cortex-M55](../GLOSSARY.md#cortex-m) · up to 800 MHz, run at 600 MHz · USB-HS
  [OTG](../GLOSSARY.md#otg) with its on-chip high-speed PHY (`USBPHYC`) · SDMMC1/SDMMC2 (the [eMMC](../GLOSSARY.md#emmc) host is assigned in the port) · SAES with a
  derived hardware unique key (DHUK) · FreeRTOS-Kernel V11.3.0 ([LTS](../GLOSSARY.md#lts) 202604.00, vendored `firmware/vendor/freertos/`).
  **Decided by [the principal](../GLOSSARY.md#the-principal) on 2026-12-22**, replacing the [NXP](../GLOSSARY.md#nxp) [i.MX RT1062](../GLOSSARY.md#imx-rt1062).
  Sources: the core (`__CM55_REV`) and the peripherals, ST's public [CMSIS](../GLOSSARY.md#cmsis) device header `stm32n657xx.h`
  (`cmsis-device-n6`) and N6 [HAL](../GLOSSARY.md#hal) `stm32n6xx_hal_cryp.h` (`CRYP_KEYSEL_HW`, *"derived hardware unique key
  (DHUK 256-bit)"*); the key hardware, ST RM0486 Rev 5 (checked 2026-12-22, `docs/human-input/oi-priv-32-rpmb-key-source.md`
  §10). **The clock:** the CPU maximum is 600 MHz at VOS low, and 800 MHz only in overdrive at VOS high (ST datasheet
  DS14791 Rev 12, Table 25, p. 140). The firmware is designed for 600 MHz (the principal, 2026-12-22), so it needs no overdrive.
  **The exact part:** only the STM32N655 and STM32N657 have SAES, which the [RPMB](../GLOSSARY.md#rpmb) key needs; the STM32N645 and STM32N647 have
  none (DS14791 Tables 2–5, pp. 16–22). The package is provisionally X0, VFBGA264
  (the principal, 2026-12-23), not locked; some packages cannot use the eMMC (`OI-FWHUB-56`). The silicon revision is
  provisionally X only (the principal, 2026-12-23); the part number does not show it, so the order must state it.
  **Core supply current at 600 MHz** (VOS low, all peripherals enabled, code in [ITCM](../GLOSSARY.md#tcm), HSI, external SMPS): 143 mA typical,
  176 mA maximum at a [junction temperature](../GLOSSARY.md#junction-temperature) of 25 °C, 789 mA maximum at 125 °C (DS14791 Table 34, p. 149). This is the core
  supply only, not a chip total (`OI-PWR-14`). With the part's internal converter the same case is 141.2 mA typical and
  1,051.3 mA maximum at 125 °C (Table 35, p. 150), the figure to design the converter's parts to (`NP-EMC-SMPS-001` §2.1).
  **Not stated here until sourced or measured:** on-chip [SRAM](../GLOSSARY.md#sram), external memory, CPU load and headroom, [BOM](../GLOSSARY.md#bom) cost
  (`OI-COST-11`, through `docs/np_cost_001.md`), chip-level power and thermal (`OI-PWR-14`). The firmware port
  is not finished: the application and the bootloader build for the STM32N657, several drivers are not written, and nothing
  has run on the part (`OI-FWHUB-55`).
  - **Why it changed.** `OI-PRIV-32`'s [RPMB](../GLOSSARY.md#rpmb) key source (option A) needs three hardware facts about the main processor. For the RT1062,
    [NXP](../GLOSSARY.md#nxp)'s public manual gives one; the other two are only in the security reference manual (IMXRT1060SRM), under
    NDA, which NXP would not release to the principal.
    ST publishes the equivalent facts for the STM32N657 in its public reference manual, RM0486.
  - **Retired figures (i.MX RT1062, for history only; none applies to the STM32N657):** Cortex-M7 · 600 MHz · FPU +
    [DSP](../GLOSSARY.md#dsp) + SIMD · 1 MB on-chip [SRAM](../GLOSSARY.md#sram) + 32 MB LPSDR4 · ~1.1% CPU at full load (98.9% headroom
    for future ML). The CPU-load figure was the RT1062's and is not carried over.
- **Safety MCU:** [STM32G071](../GLOSSARY.md#stm32g071) (NOT G031: the G031 has only 8 KB SRAM, insufficient for the [EMF](../GLOSSARY.md#emf)
  firmware) · Cortex-M0+ · 64 MHz · 36 KB SRAM · 128 KB flash · bare-metal · +$0.45 [BOM](../GLOSSARY.md#bom)
- **Storage:** 8 GB industrial [eMMC](../GLOSSARY.md#emmc) (SLC cache, 30,000+ P/E cycles) · [LittleFS](../GLOSSARY.md#littlefs) · firmware partition
  write-protected
- **Connectivity:** [USB-C](../GLOSSARY.md#usb-c) 3.2 Gen1 (default, zero RF, <1 ms) · BT 5.3 [LE Audio](../GLOSSARY.md#le-audio) · [Wi-Fi 6](../GLOSSARY.md#wi-fi-6) · antennas in
  the [control hub](../GLOSSARY.md#control-hub), not the headset · single rear toggle

### 4.2 Cervical VNS cardiac interlock — where the figures are

> Relocated from CLAUDE.md §4.2's table row (Rev 62). The row's detection and cutoff times are
> **authoritative in `REQ-CVNS-09`** (`docs/np_hw_cvns_001.md` §3) and `NP-FW-CVNS-001` §5.3 (the 18 s
> is derived there). Rev 61 (`OI-CVNS-12`) records why detection and cutoff are stated separately.
> **Do not quote a cutoff time without its detection time**: the old row did, and read as 100 ms
> from the change.

### 4.3 EMF shielding (4-layer passive + active)
- Layer 1: [CFRP](../GLOSSARY.md#cfrp) outer (30–50dB RF)
- Layer 2: 0.2mm [mu-metal](../GLOSSARY.md#mu-metal) liner (15–25dB ELF magnetic) — [PETG](../GLOSSARY.md#petg) laminate encapsulation, silicone RTV sealant at all cutout edges.
  **What actually holds this layer in place is NOT the ELF-attenuation figure above** (`NP-BIB-EMF-001` §4 — ambient ELF at [WHO](../GLOSSARY.md#who) residential levels is 2,000–18,000× below any reported effect, and [EEG](../GLOSSARY.md#eeg), unlike [MEG](../GLOSSARY.md#meg), does not require external magnetic suppression). **Four dependencies do, and they are load-bearing in different ways:**
  | # | Dependency | Why it binds | Owner |
  |---|---|---|---|
  | **D1** | **The [Helmholtz coils](../GLOSSARY.md#helmholtz-coil) are co-designed with the mu-metal as ONE magnetic circuit** — *"the high-permeability mu-metal (outer bowl) shunts and reshapes any nearby coil's flux… co-locating passive shield + active trim on the outer bowl keeps them a single characterized subsystem"* | **Decisive.** The calibrated quantity in the active loop is the **coil-drive → field transfer function, defined WITH the mu-metal present.** Removing L2 does not subtract 15–25 [dB](../GLOSSARY.md#db) from a total — it **invalidates the actuator characterisation on all three axes**, and with it `REQ-EMI-05`'s feed-forward subtraction and `REQ-EMI-11`'s per-configuration recalibration. The active half would need **redesign, not re-measurement** | `NP-HEX-ZM-001` §5.3.1 reason 2 |
  | **D2** | **L2 is the degraded-mode fallback** | `NP-ENV-OPRANGE-001` §2 makes the active-cancellation envelope **SOFT** *because* *"[fluxgate](../GLOSSARY.md#fluxgate-magnetometer) temp drift degrades cancellation; passive 4-layer shield always present."* (read *5-layer* before 2026-09-23 — the Layer 4 deletion does not touch D2: the absorber never contributed to the ELF figure that sentence is about) Remove L2 and **a soft bound becomes a hard one**, re-opening `NP-ENV-001`'s operating range | `NP-ENV-OPRANGE-001` §2 |
  | **D3** | **L2 carries the shell's magnetic-continuity architecture** | Magnetic shields leak at butt-joints, which is why all shielding is consolidated onto **one unbroken outer bowl**. `NP-HELMET-GEOM-001` §89 routes L2 around the [TMS](../GLOSSARY.md#tms) window; `NP-THERM-COOL-001` §6.2 and `OI-THCOOL-06` (closed 2026-08-30, **REOPENED 2026-09-20 against the collar** and BLOCKING again) exist to protect its reluctance at the posterior boss | `NP-HEX-ZM-001` §5.2, §5.3(d) |
  | **D4** | **[IEC 61000-4-8](../GLOSSARY.md#iec-61000-4-8) may REQUIRE it** — unresolved | [IEC 60601-1-2](../GLOSSARY.md#iec-60601-1-2) incorporates power-frequency magnetic immunity (typically 30 A/m ≈ 37.7 µT, far above the 0.1 µT ambient of §4). That is **device immunity, not user protection**, and with fluxgates and a µV front end inside the envelope it is plausibly load-bearing. `regulatory-strategy.md` §8 omitted IEC 60601-1-2 entirely until 2026-12-10, when it was added; **whether its IEC 61000-4-8 test needs L2 is not yet determined** | **`OI-BIBEMF-04` — gates any L2 removal** |
  **And the claim arithmetic moves:** L2 supplies the 15–25 dB half of the combined 35–45 dB ELF figure. Removing it leaves the ELF claim resting on an active loop `OI-PWRTH-05` already records as **off for most of a TMS train**, and CLAUDE.md §1 and §4.3 would both need re-derivation.
  > **The defect this table closes (`NP-BIB-EMF-001` §7.2, 2026-09-15; written in 2026-09-20).** For four revisions this line justified Layer 2 by the **one benefit the evidence does not support** and omitted all four dependencies that actually hold it — *"which is a documentation defect, and it is why the layer looked removable."* **D1–D4 are the reasons. The dB figure is not one of them.** Layer 2 is **not** in the same position as Layer 4 (`NP-EMC-CAV-001`): L4's candidate dependencies turned out to be an unbuilt mould, an unpublished sentence and an inferred function, while L2's are four real ones, of which D1 alone is decisive.
- Layer 3: **Palladium-coated polyester** inner liner (replaces silver — tarnish-immune for device lifetime, 40–60dB RF) — permanent shielding claim, verified by fleet [SHDR](../GLOSSARY.md#shdr) attenuation monitoring
- ~~Layer 4: Carbon-loaded [EMI](../GLOSSARY.md#emi) absorber foam~~ — **DELETED 2026-09-23 (`REQ-CAV-04` taken, GitHub #391). The number is retired and held: Layer 5 is never renumbered**, because every historical citation of "Layer 4" means the absorber. `REQ-CAV-02` (loaded Q ≤ 20 over 420 MHz – 3 GHz, ≥ 26.2 dB at resonance, `NP-EMC-CAV-001` §5) still stands as the cavity requirement — the layer supplied 0.26 dB of it and **the wearer's head supplies 49.8 dB**. **The 3 mm re-loft of the outer bowl is BINDING with the deletion** (`NP-HELMET-GEOM-001` §2): the Pd liner and everything outboard move 3 mm inward, the Gap is unchanged, the outward thermal path goes **0.410 → 0.335 m²K/W** (0.450 had the station been vacated without it), and the radial stack goes **30–35 → 27–32 mm**. The cluster clamp now reacts against rigid Pd/mu-metal/CFRP, and its tolerance stack shrinks **±1.30 → ±0.80**. **Only documented return path:** `OI-EMCCAV-08` (`MECH-2`) — if the spring plungers cannot cover ±0.80, a thin electrically insulating, non-magnetic ceramic-filled pad (`REQ-CAV-03`) sized by that stack, never an absorber
- Layer 5: USB-C + [accessory port](../GLOSSARY.md#accessory-port) filters (30–50dB)
- **Active:** 3-axis fluxgate magnetometers + Helmholtz coil pairs · Combined: 35–45dB ELF magnetic, 40–60dB RF
- Shell bonded to EEG [DRL](../GLOSSARY.md#drl) output (active EEG shield)
- Non-conductive CFRP window at TMS coil site (prevents eddy current field loss)
- Three firmware additions: TMS-gated cancellation · adaptive notch at [BES](../GLOSSARY.md#bes)/tACS stimulus frequency · synchronous Helmholtz subtraction from EEG

> **Every dB figure above is a design target. None has been measured** — `EMF-1` (two-layer attenuation
> ≥ single-shell baseline) has never run, and `EMF-3` and `RISK-20` are open on the
> seams and penetrations that set the real floor. (**`OI-THCOOL-06`** was closed 2026-08-30 — `NP-BIB-EMF-001` then carried it as open in error — and
> was **REOPENED 2026-09-20 against the posterior-boss collar**, where it is **BLOCKING on MECH-1
> cutting the boss** now that **`BOSS-1`** commits to an outward emboss.) **What the stack is for, and which layers earn their
> cost, is `docs/np_bib_emf_001.md` (NP-BIB-EMF-001).** Three findings that bear directly on this list:
>
> - **Layer 2's dB figure is not why Layer 2 is here.** Ambient ELF at WHO residential levels
>   (0.07–0.11 µT) is 2,000–18,000× below where any neural effect is reported, and EEG — unlike MEG —
>   does not require external magnetic-field suppression. **The four dependencies that actually hold
>   the layer are now written into its entry above as D1–D4** (2026-09-20), closing the documentation
>   defect §7.2 raised. **D1 is decisive**: the Helmholtz coils and the mu-metal are one magnetic
>   circuit, so removing L2 invalidates the actuator characterisation rather than subtracting dB.
> - **Layer 4 had a dB figure, did not meet it, and is deleted (2026-09-23).** `OI-BIBEMF-08` is **discharged** by
>   `NP-EMC-CAV-001` (2026-09-20), which names the source `NP-BIB-EMF-001` §7.3 could not find — not
>   radios, but the **18 STM32G071 cluster controllers `NP-DRV-SHELL-002` §3.2 puts inside the
>   envelope** — derives the band (**420 MHz – 3 GHz**, whose lower edge moves 84 MHz with head
>   circumference), and states the requirement as **`REQ-CAV-02`: Q_L ≤ 20, i.e. ≥ 26.2 dB**. Layer 4
>   supplied **0.26 dB** of that: a 3 mm non-magnetic absorber against a conductor is λ/217 at the
>   lowest mode, and in the thin limit its surface impedance is purely reactive *independent of the
>   loading*. **The wearer's head supplies 49.8 dB**, in every state where the sources are energised.
>   So the layer cost 18 % of the outward thermal path and two fixes to a BLOCKING `OI-SINK-01` for
>   1 % of its own stated job. **`REQ-CAV-04`: delete the station, and the 3 mm re-loft of the outer
>   bowl is BINDING** — vacating 3 mm fills it with stagnant air at **0.115 m²K/W against the foam's
>   0.075, 54 % worse per mm**, so without the re-loft the outward path goes 0.410 → **0.450**; with
>   it, **0.335**, the best figure available. **Taken by [the principal](../GLOSSARY.md#the-principal) 2026-09-23 (GitHub #391)**, while no tooling
>   was cut and nothing was published. The residual is mechanical, not [EMC](../GLOSSARY.md#emc) (`OI-EMCCAV-08` /
>   `MECH-2`): if the spring plungers cannot take up the ±0.80 tolerance stack, a **thin
>   ceramic-filled pad sized by that stack** (~0.355) returns to the station. `NP-EMC-CAV-001` §8.2.
> - **The stack is aperture-limited, not layer-limited.** Adding layers above the seam floor buys
>   nothing, which is why `EMF-1` is the measurement that decides every layer's value.

### 4.4 Fit system

> **⚠ The helmet's design basis changed on 2026-12-30** ([decision log](../status/completed-decisions.md), 2026-12-30; every
> figure is calculated, nothing is built). One shell with a light socket frame screwed inside replaces the two bowls, which
> stay as the fallback. One flat hexagonal module, 45 mm across flats and 14 mm deep, fits all 31 sockets, in place of ~80
> sockets for a domed 40 mm one, as helmet version 2 after people have worn a trial shell. A module is pressed in by hand
> and a tool releases its own catch, in place of the cluster clamps. EEG electrodes sit in a soft net and stimulation on
> separate pads, if Clinical agrees (`OI-EEGNET-01`). Most of the hub moves off the head; the safety processor and its
> cut-off, every stimulation enable line, the main processor and the storage stay on it. Where §4.3 says "outer bowl",
> it describes the older shell. **No safety limit changes.**

- Boa-style occipital dial · 10cm range · 0.5mm/click · 50,000-cycle rated · enclosed PTFE-lined cable channel (prevents hair entanglement) · [Boa](../GLOSSARY.md#boa) replacement cable + tool in box · regrease kit available ($4.99 accessory)
- 5-position forehead bridge (5mm steps)
- Spring-decoupled electrode pods (80–120g, ±12mm, [Shore](../GLOSSARY.md#shore-hardness) 30A silicone)
- Temporal stability wings (snap-on, stored in hub dock)
- 1 adult [SKU](../GLOSSARY.md#sku) is meant to cover 52–62cm heads: unproven until people have worn a trial shell, with an aim of at least 75 % of adults (the principal, 2026-12-30; `OI-HFE-09`)

### 4.5 Power

> **⚠ The table below is ELECTRICAL draw only, and two things it does not carry now have numbers.**
> Nothing here is edited — §4.5 is a locked section and the edit is routed as `OI-PWRTH-06` — but a
> figure quoted from it without these is misleading:
>
> - **There is no thermal-bound column, and the thermal bound binds first for [PBM](../GLOSSARY.md#pbm).** Against
>   `NP-THERM-SINK-001` `SPEC-SINK-01`, the sealed cavity admits **31.4 W of emitter power across the
>   whole lattice, 8.9 W at an authored N = 6 montage and 17.9 W at +35 °C ambient** *(**30.5 / 8.8 / 17.5 W** since the 2026-09-23 Layer 4 deletion's 3 mm re-loft shrank the exterior — `NP-THERM-SINK-001` Rev 3 §3a, `OI-THCOOL-21`)*
>   (`NP-PWR-THERM-001` §3). **The T1-peak row is an electrical peak the assembly cannot spend** —
>   38.4 W of device draw fully distributed, 15.9 W at N = 6 *(**37.5 / 15.8 W** since the 2026-09-23 re-loft — `OI-THCOOL-21`)* — so a 45 W supply already covers it and
>   the 65 W rung buys nothing thermally at [T1](../GLOSSARY.md#t1).
> - **There is no TMS row, and the [T2](../GLOSSARY.md#t2) figures were derived for the 1170 nm laser zone only.**
>   `SPEC-TMS-04` puts **T2 + TMS at ~176 W on a 48 V/5 A (240 W [EPR](../GLOSSARY.md#epr)) contract**, 2.4× the T2-peak
>   figure five other documents cite as an input — **conditional on `OI-PWR-02`**, which is BLOCKING
>   and whose other answer is ~2,886 W (`NP-PWR-THERM-001` §7, §9). TMS and 1170 nm are `max()`, not
>   `sum()`: no authored session runs both.
>
> Proposed replacement table with both columns: `docs/np_pwr_therm_001.md` §9. Derivations:
> `docs/np_pwrsrc_001.md` §13, `docs/np_pwr_budget_001.md` §6.

| Mode | Draw | Min [USB-C PD](../GLOSSARY.md#usb-pd) | Power bank runtime (10,000mAh) |
|------|------|-------------|-------------------------------|
| Standby | 1W | 5V/0.5A | ~330 hours |
| EEG only | 2.5W | 5V/1A | ~130 hours |
| Standard T1 ★ | ~17–20W | 15V/2A (45W) | ~95–110 min |
| T1 peak | ~45–50W | 20V/3A (65W) | ~38–42 min |
| T2 standard | ~44–46W | 20V/3A (65W) | ~41–43 min |
| T2 peak | ~70–74W | 20V/5A (100W EPR) | ~24–27 min |

- 22F [supercapacitor](../GLOSSARY.md#supercapacitor) in control hub (absorbs [LED](../GLOSSARY.md#led) [duty-cycle](../GLOSSARY.md#duty-cycle) transients, allows 50% aging over 5 years)
- Hub [NTC](../GLOSSARY.md#ntc) thermistor for supercapacitor aging estimation (logged in SHDR): **specified, not built**
  (`OI-HUB-C24`, `NP-HW-HUB-001` §11). The hub NTC is read only by the safety MCU, as its hub
  thermal cutoff; no [SPI](../GLOSSARY.md#spi) frame carries a temperature to the main processor, which has no read of
  its own, and no ageing model or SHDR record exists. Building it needs a Class C temperature
  report from the safety MCU or a second, Class B read path.

### 4.7 Status indicators
- Left temple: green power LED (breathes at idle)
- Right temple: amber in-use LED (pulse rate mirrors session frequency — caregiver can confirm correct protocol across room)
- Fault: power LED red blink
- Stealth mode: app-controlled suppress (safety faults always fire)
