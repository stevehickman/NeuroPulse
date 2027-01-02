# Modality stack — full specifications (T1 + T2)

> Relocated from CLAUDE.md §3 (Rev 40) to slim the always-loaded core. Content is verbatim and the
> headings are unchanged, so a `CLAUDE.md §3` citation lands on the same material. CLAUDE.md §3
> keeps the modality roster and the hard limits; everything below is the detail.
>
> **All modalities are locked.** Optional/provisional accessories (40 Hz vibrotactile pad,
> Apple Watch sync app) live in `docs/reference/accessories-roadmap.md`.
>
> **Read this file when:** specifying, implementing or reviewing any modality; authoring `.npps`
> protocols; or answering "what wavelength / current / limit does X use?". For whether a protocol
> fits the power envelope, read `docs/np_ses_pwr_001.md` as well.

### T1 — 8 modalities

**1. [PBM](../GLOSSARY.md#pbm) Transcranial**
- 660–670nm + 808–830nm [LEDs](../GLOSSARY.md#led) (base module)
- **1064nm snap-in smart zone module upgrade (accessory):** **On hold since 2026-12-30** (decision log, 2026-12-30): not offered in the home range for now, and not to be used in sales text. The module type stays reserved, its socket fit and every limit are kept, and it may return. The description that follows is of the design as it stood. Path B smart module architecture — on-module Microchip ATtiny402 [I2C](../GLOSSARY.md#i2c) slave + 3× Infineon IRLML6344 N-FETs drives 660nm (CH_A), 808nm (CH_B), and 1064nm (CH_C) independently from existing 20-pin [FPC](../GLOSSARY.md#fpc) connector. 550 LEDs per module (200+200+150). [InGaAs](../GLOSSARY.md#ingaas) PDs (Hamamatsu G12180-010A) for dose metering. Base modules unchanged. [BOM](../GLOSSARY.md#bom) delta +$23–28, retail $149–199/zone. **Hub-side addressing is NOT what earlier revisions of this bullet claimed — three mechanisms are retired, not current design:** (a) ZONE_ID 3.3kΩ resistor detection, (b) a dedicated LPI2C3 bus enabled per slot, and (c) the Hub [PCB](../GLOSSARY.md#pcb) Rev B per-slot Vishay DG2788A [TIA](../GLOSSARY.md#tia) gain switch (OI-PBM-HW-01). Modules are discovered by UID-based auto-inventory (`np_module_map`), and reached through NP-HW-HUB-001 Rev 3's cluster-controller fan-out — one differential cluster bus with transactions tunnelled through a cluster controller's PCA9548A, no per-socket I2C peripheral. SMART-1 requires every socket to be I2C/TIA-capable, which reopened the hub TIA-gain design as a Rev 3 item. None of the hub-side fan-out is implemented yet (OI-HUB-C01..C19). See NP-FW-PBM1064-001 Rev 3 (supersession banner), NP-HW-HUB-001 Rev 3 §5, NP-HW-FPC-001 Rev 5.
- **[T2](../GLOSSARY.md#t2) combined 1064nm + 1170nm session:** 1064nm smart zone modules (cortical depth) + existing 1170nm laser system (subcortical depth) coordinated by session orchestrator. Three-tier penetration stack: 660nm surface → 1064nm cortical → 1170nm deep. Thermal throttle priority: 1170nm throttled first, then 1064nm CH_C, then CH_B. See NP-FW-PBM1064-001 §8 and NP-SES-1064-001 §6.
- Tiled across the [hex-socket lattice](../GLOSSARY.md#tile-socket) (NP-HEX-ZM-001) — zones are protocol-defined sets of sockets (`00-zones.npps`), not a fixed hardware slot count. Total LED count scales with how many [T1-A](../GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) (base PBM) tiles are populated in a given build/config.
- 6mm inter-LED pitch → ±15–25% [irradiance](../GLOSSARY.md#irradiance) variation (near-uniform field)
- 120–180mA per LED → L70 80,000–100,000 hours
- **Time-averaged Σ Ēᵢ / (200 × [C_A](../GLOSSARY.md#c_a)(λᵢ)) ≤ 1 over the channels on one tile (one channel alone: 200 mW/cm² at 660 nm, ≈ 329 at 808, ≈ 364 at 830); 400 mW/cm² peak (a design figure, which binds 1064 nm at 400)**, at whatever duty and mode the protocol specifies (CLAUDE.md Rev 60; basis `NP-BIB-PBMIRR-001` §3.1, unverified until `OI-BIBPBM-01`). *Rev 60: the reference is adopted in full and the per-channel 200 is removed (`OI-HEXTILE-32` closed, `NP-HW-HEXTILE-001` D-10, which lists the residuals it was decided with).* *Until Rev 59 this read "400 mW/cm² peak pulsed (≤25% [duty cycle](../GLOSSARY.md#duty-cycle), firmware-enforced) / 200 mW/cm² [CW](../GLOSSARY.md#cw) max". The duty cap is retired, because a clamped pulse train is a different stimulus. A protocol outside a ceiling is refused, never reshaped. The code still clamps: `NP-HW-HEXTILE-001` `OI-HEXTILE-30`/`-31`.*
- **Dual [photodiode](../GLOSSARY.md#photodiode) dose-metering (RISK-14 Option B):** PD1 behind [PDMS](../GLOSSARY.md#pdms) window (measures forward emission) + PD2 on scalp-facing surface (measures backscattered tissue power). PD1/PD2 ratio separates PDMS fouling from LED aging in firmware. Pin 19 (PD2_CATHODE). BOM +$0.75–1.50/headset. [T1](../GLOSSARY.md#t1) and T2 use identical [zone module](../GLOSSARY.md#zone-module) mold.
- Plasma-activated anti-fouling PDMS optical windows. **PDMS–PI bond uses 75 nm [SiO₂](../GLOSSARY.md#sio₂) interlayer (RF magnetron sputter) + O₂ plasma activation — achieves 174–860 N/m peel force.** 200-cycle [IEC 60068-2-14](../GLOSSARY.md#iec-60068-2-14) thermal cycling qualification required before production (BLOCKING).
- Real-time J/cm² dose metering — primary differentiator over Vielight
- 7 frequency presets: Gamma clarity (40Hz), Alpha calm (10Hz), Theta memory (6Hz), Sleep deep (2Hz), Gamma+theta coupled (40+6Hz split-zone), Focus prime (20Hz), Vascular baseline (CW)

**2. PBM Intranasal**
- Bilateral [Y-probe](../GLOSSARY.md#y-probe) · 660nm + 808–830nm per probe
- 15/20/25mm silicone over-molded depth stop rings (wear-resistant)
- Photodiode contact/dose sensing + reference LED at probe base
- Optical code + pogo pin resistive sleeve authentication (no [NFC](../GLOSSARY.md#nfc), no [EMF](../GLOSSARY.md#emf))
- Hub dock storage (in hub tooling from day one — prevents Y-junction fracture)
- [Hygiene sleeve](../GLOSSARY.md#hygiene-sleeve) consumable: 30-pack $19/pack or $19/mo subscription
- Silicone over-mold at Y-junction for impact protection

**3. [EEG](../GLOSSARY.md#eeg) [Neurofeedback](../GLOSSARY.md#neurofeedback)**
- 8-ch semi-dry [hydrogel](../GLOSSARY.md#hydrogel) · Fp1/2, F3/4, C3/4, P3/4
- 500Hz · 24-bit [ADC](../GLOSSARY.md#adc) (ADS1299)
- **ADS1299 internal reference self-calibration at every session start** (eliminates gain/offset drift)
- Spring-decoupled electrode pods: 80–120g contact force, ±12mm travel, independent of dial tension
- Replaceable hydrogel tips: snap-off bayonet, 30–60 sessions, $12–16/8-pack
- Moisture-barrier silicone hydration caps ([WVTR](../GLOSSARY.md#wvtr) <0.5 g/m²/day) — extend storage life to 24+ months

**4. BES / [tACS](../GLOSSARY.md#tacs) (consumer name: Brainwave Entrainment Stimulation)**
- 0.5–40Hz · ≤1mA · [charge-balanced biphasic](../GLOSSARY.md#charge-balanced-biphasic)
- Per-electrode impedance monitoring
- Adaptive EMF notch firmware prevents [Helmholtz cancellation](../GLOSSARY.md#helmholtz-cancellation) of therapeutic signal
- Regulatory naming avoids [FDA](../GLOSSARY.md#fda) medical device classification trigger

**5. [tDCS](../GLOSSARY.md#tdcs) (consumer name: Cortical Priming Stimulation)**
- 0.1–2mA DC · **150 mC/cm² per session** per electrode, hardware limit ([safety MCU](../GLOSSARY.md#safety-mcu) enforced, app cannot override; [commanded dose](../GLOSSARY.md#commanded-dose) against the declared pad area — CLAUDE.md §3, NP-DT-001 DI-SAFE-01). The retired single 40 µC/cm² figure was a per-PHASE pulsed limit misapplied to a DC session integral — see OI-CHARGE-05.
- 30s ramp up/down: the validator and the hub refuse a shorter authored ramp and never reshape it, and the hub commands the ramp (`NP-FW-HUB-001` `REQ-FWHUB-78` (b)). The safety MCU enforces no ramp: the slope check specified for it is not built (`NP-DT-001` `DI-SAFE-07`, `OI-SIMFW-27` Q6 B), and whether a safety cutoff ramps down is `OI-FMEA-08`
- ≤3 electrode pairs

**6. [VNS](../GLOSSARY.md#vns) + [HRV](../GLOSSARY.md#hrv) + HRV [Biofeedback](../GLOSSARY.md#biofeedback)**
- Auricular clip · auricular branch [CN X](../GLOSSARY.md#cn-x)
- biphasic charge-balanced · **no frequency ceiling** (the 25 Hz was an equivalence bound carried over from the cervical predicate and is removed, Rev 76, `OI-VNSCLIP-08`; the 1 Hz floor was removed too, Rev 77, `UC-118`; any positive frequency is accepted, and 0 Hz is DC and is refused) · **≤ 40 mA** (Rev 68 stop-gap, `VNS_MAX_MILLIAMPS`). It is the strictest current the 40 µC/cm² per-phase charge limit permits at any allowed pulse width (40 µC/cm² × 0.5 cm² ÷ 500 µs); the pad area is provisional (`UC-006`), and it is not a sensory, heating or cardiac limit. Replaced the 2 mA (removed in Rev 67). Whether any ceiling is needed, and whether it should depend on pulse width and frequency: GitHub #554 and #559, `OI-VNSCLIP-09`, `UC-079`
- [PPG](../GLOSSARY.md#ppg) HRV (808–830nm) in same clip
- **A1/A2 EEG references on clip contact pads** (2 spare conductors in existing 6-pin cable, +$15 BOM)
- PDMS hydrogel pads: 20–40 sessions, $8/2-pack
- Force contact confirmation
- **HRV Biofeedback Protocol (software only, no additional hardware):**
  - [Resonance frequency breathing](../GLOSSARY.md#resonance-breathing) pacer: default 6 breaths/min (0.1 Hz); personalized to user's peak HRV frequency during first-session sweep (4–7 breaths/min range)
  - Breathing cue delivery: visual ring expanding/contracting in app + optional [bone conduction](../GLOSSARY.md#bone-conduction) audio cue (uses existing audio hardware)
  - Real-time coherence score: LF peak power / (LF + HF total power), displayed 0–10 color-coded
  - [RMSSD](../GLOSSARY.md#rmssd) displayed per session; session trend graph over 30 sessions
  - **Four protocols:**
    - Standalone coherence training (5–20 min, breathing pacer + coherence display)
    - HRV + [taVNS](../GLOSSARY.md#tavns) synchronized: stimulation pulses timed to inspiration phase (PPG [R-R interval](../GLOSSARY.md#r-r-interval) detects respiratory cycle); optimises noradrenergic modulation window
    - HRV + EEG dual biofeedback: coherence score + EEG band power displayed simultaneously; closed-loop EEG-adaptive frequency adjusts to both signals
    - HRV + PBM: PBM running during HRV coherence training (replicates 2025 multi-modal [RCT](../GLOSSARY.md#rct) protocol: PBM + [qEEG](../GLOSSARY.md#qeeg) NF + HRV biofeedback)
  - [UHDR](../GLOSSARY.md#uhdr): HRV time series, coherence scores, session logs
  - [SHDR](../GLOSSARY.md#shdr): coherence trend slope (no user biology)
  - Evidence: meta-analysis 24 RCTs (d=0.83 anxiety reduction, d=0.65 depression); 2025 multi-modal RCT (PBM + qEEG NF + HRV combined, nationally conducted RCT)

**7. Neural Audio Entrainment**
- Over-ear [planar magnetic](../GLOSSARY.md#planar-magnetic-driver) (size not fixed: the 40 mm figure was retired 2026-11-15, `NP-HW-AUDIO-001` §8.2.7 I; off-the-shelf preferred where it meets the specs) + bone conduction at mastoid
- Binaural beats + isochronic tones + pink/brown noise
- EEG-adaptive frequency (closed-loop)
- **User-replaceable snap-in mesh frame** (silver-coated nylon, 40dB RF, $9.99/pair annual)
- Aluminium bayonet mount (replaces plastic — wear-resistant)
- Driver impedance monitors mesh fouling (detects both acoustic degradation AND RF shielding loss simultaneously)
- Mesh cleaning brush in box
- Silicone isolator for bone conduction piezoelectric element
- In-cup microphone per side, **measurement only** — foam seal and in-cup level; **no noise cancelling**; raw audio never stored or transmitted (decided 2026-09-24, `NP-HW-AUDIO-001` §3.1 `REQ-AUDIO-14`–`16`, `OI-AUDIOHW-08`)

**8. Visual Stimulation**
- 108 [micro-LEDs](../GLOSSARY.md#micro-led) per lens (660nm + 808–830nm) · 6 zones per eye
- Inner PDMS diffuser film (plasma-activated anti-fouling)
- **[AgNW](../GLOSSARY.md#agnw) (silver nanowire) outer conductive coating** — replaces [ITO](../GLOSSARY.md#ito) (ITO has 0.5% strain-to-failure; AgNW tolerates 5–10% flex)
- [IR proximity sensors](../GLOSSARY.md#ir-proximity-sensor) (940nm) — eye-open detection
- [Hall sensor](../GLOSSARY.md#hall-sensor): goggle lift = instant LED cutoff
- [IEC 62471](../GLOSSARY.md#iec-62471) hardware [MPE](../GLOSSARY.md#mpe) limit (50% of exempt group threshold)
- Photoparoxysmal EEG detection at [Oz](../GLOSSARY.md#oz) → goggle halt <200ms
- **[Invisible Retinal Light Therapy](../GLOSSARY.md#irlt) (IRLT) (invisible [NIR](../GLOSSARY.md#nir) retinal walk):** 808–830nm daily retinal PBM during normal-looking wear
- [EMDR](../GLOSSARY.md#emdr) L/R alternation · photic driving 0.5–100Hz

**Snap-on shade system:**
- S1 opaque (<0.5% VLT, included in box, instant cutoff for immersive sessions)
- S2 polarising (~12% VLT, $24, standard lens only)
- S3 prescription clip ($49 carrier + $49–139 Rx insert, compatible with both standard and EC lenses, 12–24 month renewal)
  - **This is the ONLY path for corrective-eyewear users, by decision (principal, 2026-09-14).** Users who need correction buy prescription lenses **for** the goggle assembly; **the goggle assembly is not designed to be worn over the user's own glasses, and there is no intent to build one that is.** A fit-over assembly is specified as a deferred concept in `docs/np_hw_fitover_001.md` (`NP-HW-FITOVER-001`) and held at the bottom of the accessory priority set behind a demand gate. The reason is a safety finding, not sizing: a user-supplied spectacle lens would sit **inside** the 940 nm [IR](../GLOSSARY.md#ir) eye-open interlock path, where no snap-on shade ever does — so `NP-HFE-001` CT-03's *"safety is not shade-dependent"* argument does not extend to it.
- 6× [N42](../GLOSSARY.md#neodymium-magnet) neodymium magnets in lens rim (N42 not N52 — better impact tolerance, −$0.80 BOM)
- Sliding rail lens mount (user self-install, eliminates alignment jig requirement, +$1.20 BOM)

**EC lens (premium, +$89 upgrade / $129 standalone):**
- Bistable [electrochromic](../GLOSSARY.md#electrochromic) 5–75% VLT · 2s transition · ~15mW hold
- Clears to 75% on power restore (safety failsafe)
- 3–5µm hard coat over EC film (scratch protection, standard in automotive EC mirrors)
- EC driver monitors transition time as contact resistance proxy (detects rim contact corrosion)

### T2 additions

- **21-ch qEEG wet gel:** Full [10-20](../GLOSSARY.md#10-20-system) + FC3/FC4 (M1 [TMS](../GLOSSARY.md#tms) targeting) + Oz ([photoparoxysmal](../GLOSSARY.md#photoparoxysmal-response) detection) + A1/A2 (linked-ear normative reference, on VNS clips)
- **TMS focal figure-8 coil:** 0.1–0.5T · [rTMS](../GLOSSARY.md#rtms) + [TBS](../GLOSSARY.md#tbs) · non-conductive [CFRP](../GLOSSARY.md#cfrp) window at coil site · TMS-gated EMF cancellation (safety MCU gates Helmholtz off 5ms pre-pulse, 50ms post-pulse hold)
- **1170nm deep PBM:** Laser diodes · 35–40mm subcortical depth · [TEC](../GLOSSARY.md#tec) stabilisation · ≤1,000 mW/cm²
  - **Since 2026-12-30** (decision log, 2026-12-30): delivered by a separate applicator, not by a socket module. The limit is unchanged, and a [T1](../GLOSSARY.md#t1) unit never enables it (`REQ-UPG-01`).
- **Clinical tACS:** ≤4mA · 21-ch arbitrary waveform (one channel per cap electrode)
- **sLORETA-guided [HD-tDCS](../GLOSSARY.md#hd-tdcs):**
  - 4×1 ring montage: center anode + 4 return cathodes positioned by [sLORETA](../GLOSSARY.md#sloreta) source map — provides ~3–5× spatial focality vs standard 2-electrode tDCS
  - Electrode: Ag/AgCl sintered 3.5mm diameter, dual-rated for EEG recording AND stimulation current (simultaneous or sequential); part of T2 qEEG wet-gel cap
  - Current sourcing: 21-ch tACS driver (already in T2) provides independently controlled channels — one per cap electrode, no sharing — no additional stimulation hardware
  - Workflow: (1) T2 21-ch qEEG resting-state session → (2) sLORETA computes cortical source map (real-time or post-session) → (3) app identifies target region (e.g., [DLPFC](../GLOSSARY.md#dlpfc) hypoactivity, anterior cingulate hyperactivation) → (4) firmware maps [MNI](../GLOSSARY.md#mni) target to nearest 10-20 electrode positions → (5) configures 4×1 current distribution automatically → (6) delivers personalized tDCS session
  - **Localization ≠ reachability:** sLORETA resolves deep sources, but a 4×1 ring is focal only for cortical-surface targets (~1.5 cm [FWHM](../GLOSSARY.md#fwhm) at 10 mm depth). ACC sits 47.1 mm from its nearest scalp electrode and is not focally reachable from any electrode position; a 4×1 there is indirect network modulation. Targets carry a `NP_HD_TARGET_DEPTH_SURFACE`/`_DEEP` class and deep targets must never be presented as focal stimulation. See NP-FW-HD-001 §2.3.
  - Montage options: 4×1 ring (most focal, ~1.5cm FWHM), bilateral 4×1 (dual hemisphere), standard 2-electrode (T1-compatible fallback)
  - Safety: HD-tDCS is DC, so the **150 mC/cm² per-session** ceiling applies (NP-DT-001 DI-SAFE-01), against the 0.0962 cm² declared electrode area; clinical tACS on the same enable bit is charge-balanced and takes the **40 µC/cm² per-phase** ceiling (DI-SAFE-01a). Both enforced by the safety MCU. ≤2mA per electrode; focal electrode density ≤6 A/m² (within Bikson lab safety limits for 3.5mm electrode geometry) — but see OI-TCAP-01: those three limits are not mutually satisfiable on this electrode.
  - Clinical evidence: Jog/UCLA 2025 (n=71, personalized MRI-guided HD-tDCS, significant depression improvement + gray matter changes)
  - **BRIGhTMIND 2024 is no reason for a personalized target.** It was cited here as showing that personalized targeting outperforms a fixed F3 site, and it did not show that, so this reason falls away. The trial ([Morriss et al., Nat Med 2024;30:403-413](https://doi.org/10.1038/s41591-023-02764-z), PubMed 38228914, n=255) compared connectivity-guided [iTBS](../GLOSSARY.md#itbs) with rTMS at F3, both magnetic stimulation guided by [MRI](../GLOSSARY.md#mri), and found no difference between the arms over 26 weeks (adjusted mean −0.31, 95 % CI −1.87 to 1.24, P = 0.689). What follows for this feature is open for Clinical (`OI-CLIN-04`)
  - BOM delta: Ag/AgCl dual-rated electrodes in T2 cap specification; no additional driver hardware; +$0 software
- **[Cervical VNS](../GLOSSARY.md#tcvns) (tcVNS) — T2 accessory:**
  - Neck-worn accessory stimulating cervical vagus trunk (higher activation than auricular branch CN X)
  - Gel electrodes applied to skin overlying carotid sheath; bilateral or unilateral
  - Indication: cluster headache + migraine (FDA-cleared precedent: electroCore gammaCore K163334, K173323); extending to depression, [PTSD](../GLOSSARY.md#ptsd), post-stroke rehabilitation
  - Safety MCU ownership: current path near carotid → safety MCU reads impedance + cardiac rhythm monitor before enable; automatic cutoff if [HR](../GLOSSARY.md#heart-rate) changes >15 BPM within 5 s: detected within 18 s of onset for a change ending at ≥ 40 BPM, then [GPIO](../GLOSSARY.md#gpio) cut < 100 ms after detection (CLAUDE.md §4.2; `NP-FW-CVNS-001` Rev 10 §5.3, OI-CVNS-12)
  - Regulatory: [510(k)](../GLOSSARY.md#510k) predicate = electroCore gammaCore (K163334 cluster headache, K173323 migraine); separate 510(k) required for T2 product launch; T1 uses auricular-only (no carotid proximity). **Neither number, here or in the Indication line above, is a gammaCore record**; which predicate replaces them is Regulatory's (`OI-REGSTRAT-03`, which holds FDA's records)
  - Connects via existing [hub accessory port](../GLOSSARY.md#accessory-port); separate cable + electrode assembly; gel pad consumable (5-pack), guaranteed for one use, reused until it fails the pre-enable impedance check — consumables row in `docs/reference/commercial-model.md` §2.3 (`OI-ACC-03`, closed 2026-09-22)
  - BOM delta: +$35–55 for cervical tcVNS accessory module
- **[HIPAA](../GLOSSARY.md#hipaa) cloud + [EHR](../GLOSSARY.md#ehr)** (the cloud holds UHDR only as ciphertext under keys the person and their granted clinician hold; [NeurOne](../GLOSSARY.md#neurone) holds no key: [the principal](../GLOSSARY.md#the-principal), 2026-12-07, `OI-PRIV-96`; a sealed mailbox in which the patient's app signs a clinician's protocol and seals the granted data, [FHIR](../GLOSSARY.md#fhir) built on the clinic's side, 2026-12-08, NP-API-001 §3; NeurOne's HIPAA role is with counsel, `OI-PRIV-99`; a live view is in the room only, `docs/reference/consent-engine.md` §6.5)**:** FHIR R4 · multi-patient dashboard · sLORETA source imaging (also drives HD-tDCS targeting) · [LSL](../GLOSSARY.md#lsl) streaming · scripting [API](../GLOSSARY.md#api)
- **anonymized session tag:** Random session identifier for clinical multi-patient environments — clinic holds patient-to-tag mapping, NeurOne cannot cross-reference

---

### §3 — PBM scalp ceiling: what the figures rest on

> Relocated verbatim from CLAUDE.md §3 (Rev 62). CLAUDE.md §3 keeps the ceilings table, the rule that
> a ceiling refuses a protocol and never reshapes one, and the two hazard-control sentences (zero
> margin; the 400 peak). Derivation: `docs/np_bib_pbmirr_001.md`.

- **Each wavelength is independently controlled, but not independent for safety** (principal,
  2026-09-29). A protocol commands each wavelength on its own; the safety terms still sum them.
- **The average is the bound.** The laser skin exposure limit, 200 × C_A mW/cm² time-averaged, is the
  conventional reference for LED arrays, not a legal limit. It adds across wavelengths on the same
  tissue. C_A is 1 at 660 nm, ≈ 1.64 at 808 nm and 5 at 1064 nm. These are working-knowledge figures,
  unverified until `OI-BIBPBM-01`.
- **The reference is adopted in full** (principal, 2026-09-29, `OI-HEXTILE-32`, Rev 60). There is
  no separate per-channel 200: the weighted sum is the whole average term, and it runs at **zero
  margin** to the reference at every wavelength. Its inputs were still open when it was decided
  (`OI-BIBPBM-01`, `-03`, `-04`, counsel on RISK-03), so the C_A constants gate the pre-signing
  check (`OI-HEXTILE-31`).
- **The 400 peak has no counterpart in the standards and no recorded derivation.** It is the
  design point the tile is sized to (RISK-03). **Since Rev 60 it is also the only thing holding
  1064 nm to 400 and not 1000**, so it is a hazard control there and may not be raised or retired
  while `OI-BIBPBM-03` is open (CLAUDE.md §18).
- **Still not built:** the code, the language and U4 clamp (`OI-HEXTILE-30`, `-31` in
  `docs/np_hw_hextile_001.md`).

---
