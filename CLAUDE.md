# CLAUDE.md — NeurOne Design program
**Project:** NeurOne — closed-loop multi-modal neuromodulation wearable platform

**Revision:** 113 (current)

**Status:** Pre-tooling design phase. No hardware committed yet. All decisions below are locked unless explicitly noted as pending.

> **This file is the always-loaded core: invariants only.** Each section states the rule and names
> the file that holds the figures, the rationale and the history. A section that names a file is a
> pointer, not a summary you may quote figures from. Read that file when the task needs it.
> The rules that bind only one kind of code (§17, §20, §21, §22) keep a one-line stub here; their full
> text is in `.claude/rules/`, which Claude Code loads when a matching file is read.
>
> **Why an invariant reads the way it does** is `docs/reference/claude-md-revision-history.md`
> (Rev 33 onward; earlier in git history and `docs/status/completed-decisions.md`). Read it before
> assuming why something is the way it is, or before reopening anything a revision settled.
>
> **Three live constraints that decide whether an answer is safe to give:**
> 1. **Every T1 configuration is gross-margin negative and every cost figure is a floor** (§2.1).
>    Retail is unlocked; no new price is set, and none may be set before `OI-HEXTILE-06`
>    (`OI-COST-10`).
> 2. **UHDR is never accessible to NeurOne** (§5). When in doubt about a new field → UHDR.
> 3. **The safety MCU owns every stimulation enable line** (§4.2). No app-side path may bypass it.

---

## 📂 DOCUMENT MAP — where everything lives

Plain paths, not `@import`s: nothing below loads until it is `Read`. **Each section's heading or text names the file
that owns its detail**; this table holds only what no section names.

| Topic | File |
|-------|------|
| **Whether a PBM protocol fits the power envelope; any `.npps` or zone edit** | `docs/np_ses_pwr_001.md` |
| **Naming, signal names, `§N` form, document IDs** (authoring any doc) | `docs/np_conv_001.md` |
| **Any revision number, history row, DHF `Rev` cell, `completed-decisions.md` entry, or edit to `pending-decisions.md` or the `docs/human-input/README.md` index:** a PR writes a fragment (`## <serial>`, `## DHF`, `## LOG`, `## CLAUDE.md`; `## OPEN` and `## INPUT` only through `--convert-open`), never the file itself | `docs/revisions/README.md` |
| **EEG electrode placement / 10-20 fit / T1-B tile / `REG-1`** | `docs/np_hw_eegnet_001.md` |
| PBM optical resolution floor ("targets region X" claims) | `docs/np_opt_psf_001.md` |
| Accessory / applicator hardware: DRAFT, requirements-grade; §3 is not their spec | `docs/np_hw_{audio,nasal,vnsclip,cvns,tms,tacsdrv}_001.md` |
| Accessories + companion SW · durability · service · competitive position · regulatory · clinical · marketing | `docs/reference/{accessories-roadmap,durability-maintenance,service-network,competitive-position,regulatory-strategy,clinical,marketing-notes}.md` |
| Open items · locked-decision log · document + firmware register (frozen history). Large: use each file's grep recipes, never read one whole | `docs/status/{pending-decisions,completed-decisions,document-register}.md` |
| Formal DHF index: the **single maintained index**, gated by `scripts/check-dhf-index.ts` | `docs/np_dhf_001.md` |
| Manufactured artifacts, and which spec / risk register / FAI exists for each | `docs/np_art_001.md` |
| Is this figure / file the current one? | `docs/superseded/README.md` |
| Questions drafted for a human reviewer; not design inputs | `docs/human-input/README.md` |
| **Any document for a party outside NeurOne** lives in `docs/external-facing/`, or is listed in its README if it is a controlled document; every one ships in each installation package | `docs/external-facing/README.md` |

---

## 1. PRODUCT OVERVIEW

Two-tier platform sharing a single chassis, processor stack, app, and USB-C connectivity.

| Tier | Name | Regulatory | Modalities | Price range | Timeline |
|------|------|-----------|------------|-------------|----------|
| T1 | NeurOne Home | FDA-exempt wellness (US); EU/EEA, UK and Canada targets, device status open (`OI-REGSTRAT-02`) | 8 | $449–$1,199 | 12–18 months |
| T2 | NeurOne Pro | FDA 510(k) target; EU/EEA, UK and Canada targets, routes open (`OI-REGSTRAT-01`) | 11 | $4,999–$13,999 + $1,800/yr | 18–36 months post T1 |

**Founding design principles:**
- Shared platform (one production line, two markets)
- Wired-first USB-C default (zero RF at scalp)
- Autonomous closed-loop EEG-adaptive stimulation without phone (primary competitive moat)
- 4-layer EMF shielding + active Helmholtz cancellation, **designed to be measured** (any "only" or
  "measured" claim waits on `OI-BIBEMF-01`, §4.3)
- Modular field-upgradeability via snap-in zone modules
- No mandatory subscription — all core functions offline-capable permanently
- UHDR/SHDR data separation (user health data never accessed by NeurOne)

**T1 → T2 is a new unit, never a conversion** (→ `docs/np_reg_upg_001.md`):
1. **A T1 unit never enables a T2 modality or unlocks a T2 feature, whatever is attached**
   (`REQ-UPG-01`). The gate is a signed tier identity written once at manufacture (`REQ-UPG-02`),
   **not in force** until `OI-UPG-08`: every unit is T1 until then, and the software gate is not
   built (`OI-UPG-01`). `NP_PROTO_FLAG_T2_TIER` is app-computed and decides nothing.
2. **Modules carry over to the purchaser's T2** (`REQ-UPG-03`): a change to a tile socket,
   accessory port or lens mount lands on both tiers or neither.
3. **"Field-upgradeable" means within a tier.** Never present T1 as upgradeable to Pro.

---

## 2. CONFIGURATIONS + PRICING (🔓 retail unlocked; charger policy §2.2 still locked) → `docs/reference/commercial-model.md`

**§2 holds no number: every figure and table is in `docs/reference/commercial-model.md` §2.1–§2.3.** The
six configurations, by tier (§1: T1 is FDA-exempt wellness, T2 a 510(k) target) — **T1:** Core — EEG
only · Home Lite · Home Standard ★ (flagship) · Home Premium. **T2:** Pro Entry · Pro Full.

### 2.1 Integrated system configurations → `docs/reference/commercial-model.md` §2.1

**Every cost figure in the document set is a FLOOR** — each excludes the uncosted term **U**, because
`OI-HEXTILE-02` has selected no 660/808 nm emitter and **OI-HUB-C08 therefore cannot be closed**.
Retail prices are the prices in force, **not a decision** (the preamble's constraint 1). **No BOM, COGS, GM% or retail figure may be quoted, cited or acted on without first
reading `docs/np_cost_001.md`.**

### 2.1a Implied retail ladder (implied, NOT set) → `docs/reference/commercial-model.md` §2.1a

**Break-even binds before margin does** (every T1 break-even already exceeds its price in force). The
T1 and T2 ladders collide (`OI-COST-08`) and every competitive price claim is live again
(`OI-COST-09`). Ladder and reasoning: `docs/reference/commercial-model.md` §2.1a.

### 2.2 Charger policy (locked) → `docs/reference/commercial-model.md` §2.2

**Keyed to peak draw (§4.5), not price — unaffected by the retail unlock**; auto-included at every
upgrade by serial-number tracking. **EU:** chargers are branded recommendations, never proprietary
requirements; **any PD-compliant charger must work, and the app informs ("power level: reduced"),
never blocks.**

### 2.3 Consumables + recurring revenue → `docs/reference/commercial-model.md` §2.3

Intranasal hygiene sleeves are the **only authenticated consumable** and the primary MRR driver.
**Every consumable replacement prompt is measurement-triggered (§5.2), never calendar-triggered**,
and a calendar trigger is unimplementable anyway (no RTC backup, §4.5). A consumable with no
measurement gets no prompt, and inventing a trigger is design work, not a documentation edit. **A
threshold back-derived from a calendar interval is a calendar prompt.** A new prompt needs a
Trigger-column row before it ships (`scripts/check-consumable-triggers.ts`). Service and calibration
visits are outside the rule. The admissible trigger kinds, the scope carve-out and every row:
`docs/reference/commercial-model.md` §2.3.

---

## 3. MODALITY STACK (all locked) → `docs/reference/modality-stack.md`

**T1 — 8 modalities:** ① PBM transcranial (660–670 + 808–830 nm; the 1064 nm smart-module upgrade is on hold since 2026-12-30, its socket fit kept) · ② PBM intranasal
(bilateral Y-probe, authenticated sleeve) · ③ EEG neurofeedback (8-ch semi-dry, 500 Hz) · ④ BES / tACS *(consumer name:
Brainwave Entrainment Stimulation)* · ⑤ tDCS *(consumer name: Cortical Priming Stimulation)* · ⑥ VNS + HRV + HRV
biofeedback (auricular clip, PPG, 4 protocols) · ⑦ neural audio entrainment (planar magnetic + bone conduction,
EEG-adaptive) · ⑧ visual stimulation (108 micro-LEDs/lens, 6 zones/eye, Invisible Retinal Light Therapy (IRLT) NIR
retinal walk, snap-on shade system, EC lens option).

**T2 adds:** 21-ch qEEG wet gel · focal figure-8 TMS (0.1–0.5 T) · 1170 nm deep PBM (35–40 mm, by a separate applicator, not a socket module) ·
clinical tACS (≤4 mA, 21-ch) · sLORETA-guided HD-tDCS (4×1 ring) · cervical VNS accessory · HIPAA
cloud + FHIR R4 + LSL + scripting API · anonymized session tag.

**Hard limits that constrain any protocol or firmware work** (enforcement in §4.2):

| Modality | Ceiling |
|----------|---------|
| PBM scalp | **Time-averaged Σ Ēᵢ / (200 × C_A(λᵢ)) ≤ 1 over the channels on one tile** (one channel alone: 200 mW/cm² at 660 nm, ≈ 329 at 808, ≈ 364 at 830) · **400 mW/cm² peak** (a design figure; above ≈ 850 nm it binds the average too) · duty and mode are the protocol's · 42 °C limit (IEC 60601-1 states 43 °C, `OI-BIBPBM-03`) |
| PBM deep (T2) | ≤1,000 mW/cm² (1170 nm, TEC-stabilised) |
| BES / tACS | 0.5–40 Hz · ≤1 mA T1 / ≤4 mA T2 · charge-balanced biphasic · **40 µC/cm² per phase** |
| tDCS | 0.1–2 mA DC · **150 mC/cm² per session** hardware limit · 30 s ramp · ≤3 electrode pairs |
| VNS (auricular) | biphasic charge-balanced · **40 µC/cm² per phase** · **≤40 mA**, a stop-gap derived from that charge limit, not a sensory, heating or cardiac limit (`OI-VNSCLIP-09`) · **no frequency ceiling and no floor above zero** (`OI-VNSCLIP-08`); 0 Hz is DC, a different waveform class, and is refused |
| Visual | IEC 62471 MPE at 50% of exempt-group threshold · photoparoxysmal halt <200 ms |

**A PBM ceiling refuses a protocol. It never reshapes one**: a pulse train clamped to fit is a different stimulus from
the one authored. A protocol outside a ceiling is rejected before it is signed, and if the hardware cannot deliver one
inside them, the hardware is redesigned.

**Two controls that bind PBM work** (derivation and build status in the owning file):
- **The weighted sum is the whole average term, at zero margin at every wavelength.** There is no
  separate per-channel 200. The C_A constants are unverified (`OI-BIBPBM-01`); the pre-signing check
  is not built (`OI-HEXTILE-30`, `OI-HEXTILE-31`).
- **The 400 peak is a hazard control at 1064 nm** (it alone holds 1064 nm to 400, not 1000) and may
  not be raised or retired while `OI-BIBPBM-03` is open (§18).

**The charge ceiling is two ceilings, one per waveform class.** DC channels (tDCS, HD-tDCS) have **150 mC/cm² per
session** per electrode; charge-balanced channels (BES/tACS, VNS, cVNS, clinical tACS) have **40 µC/cm² per phase** per
electrode. Never compare a per-phase limit with a session integral. Both are **commanded-dose** limits, enforced against
the electrode area in the signed descriptor. Derivation, and why the 150 is provisional: `docs/np_dt_001.md` §3.2.1.

**Do not answer a modality question from this roster alone:** read the owning file.

---

## 4. HARDWARE SPECIFICATIONS (all locked)

### 4.1 Processor stack
- **Main:** STMicroelectronics STM32N657 (Cortex-M55, up to 800 MHz, run at 600 MHz) · FreeRTOS · USB-HS OTG (the principal, 2026-12-22;
  replaces the NXP i.MX RT1062, two of whose key-hardware facts NXP publishes only under NDA). **The firmware port is not
  finished** (`OI-FWHUB-55`): the images build for it, and nothing has run on it. Code and documents that still name the RT1062 describe the retired part
- **Safety MCU:** STM32G071 (**NOT G031**, whose 8 KB SRAM is too small for the EMF firmware) ·
  bare-metal · **owns all stimulation GPIO enable lines**
- **Storage:** 8 GB industrial eMMC · LittleFS · firmware partition write-protected · **separate
  UHDR/SHDR partitions from the first firmware line**
- **Connectivity:** USB-C 3.2 Gen1 is the default (zero RF) · BT 5.3 LE Audio · Wi-Fi 6 · **antennas
  in the control hub, not the headset**

Versions, clocks, memory sizes, CPU headroom, BOM delta and cycle counts: `docs/reference/hardware-detail.md` §4.1.

### 4.2 Safety architecture
- Safety MCU physically owns all stimulation enable GPIO — app crash cannot cause unsafe stimulation
- SPI heartbeat from main processor every 200ms; 1.5s watchdog → all-stimulation cutoff <50ms
- Dual-processor isolation: IEC 62304 Class C (safety MCU, bare-metal) + Class B (main processor) separately certified
- Session protocol cryptographically signed by app — headset rejects unsigned or corrupted protocols

**Modality-specific interlocks:**
| Modality | Interlock | Implementation |
|----------|-----------|----------------|
| EEG + Visual | Photoparoxysmal detection → goggle halt | **Detector not built** (`OI-FWHUB-29`; Oz electrode, <200ms, once built). **Until then the goggles refuse outright photic driving at 1–65 Hz** (40 Hz gamma included) **and EMDR alternation whose flash rate across both eyes is in that range** (a cadence of 0.5 Hz or more); no clinician unlock exists. `REQ-FWHUB-65`, `docs/np_fw_hub_001.md` |
| BES / tDCS / VNS / cVNS | Waveform-aware commanded-charge ceiling (§3) | Safety MCU hardware — app cannot override. Fail-closed: an electrical channel whose waveform class was not declared is never granted |
| Visual / retinal | IEC 62471 MPE ceiling | IR proximity + Hall sensor + hardware current limit (3 independent layers) |
| PBM scalp | IEC 60601 42°C limit | NTC per zone → hardware current throttle at 62°C junction |
| TMS | Coil protection | EMF cancellation gated off 5ms before pulse, 50ms hold |
| VNS | Contact confirmation | Safety MCU reads impedance; holds if contacts not confirmed |
| Cervical VNS (T2) | Cardiac rhythm interlock | Safety MCU owns enable GPIO and monitors R-peak GPIO; a heart-rate step cuts the enable GPIO; lockout, app confirm and repeat impedance before re-enable. **A cutoff time is never quoted without its detection time.** Figures: `REQ-CVNS-09` (`docs/np_hw_cvns_001.md` §3) |
| T2 lines (cVNS, TMS, 1170 nm, clinical stim) | Tier identity (`REQ-UPG-01`) | Safety MCU withholds unless its signed, UID-bound OTP record says T2; fail-closed to T1. Not in force until `OI-UPG-08` |
| All | Firmware anti-fragility | CSPRNG session protocol signing |

### 4.3 EMF shielding (4-layer passive + active) → `docs/reference/hardware-detail.md`

Four passive layers (**1, 2, 3 and 5**) plus active fluxgate + Helmholtz cancellation. The design
target is **35–45 dB ELF magnetic / 40–60 dB RF**. **These are design targets, never measurements:**
`EMF-1` has never run, so no dB figure may be published as measured. Rules that bind other work:

- Layer 3 is **palladium, not silver**: tarnish-immune, and fleet SHDR attenuation verifies it. That is what
  makes the claim *permanent*.
- The shell is bonded to the EEG DRL output. The TMS coil site needs a **non-conductive CFRP
  window**.
- **Layer 4 (absorber foam) is deleted** (`REQ-CAV-04`), and only an insulating, non-magnetic pad may
  ever return to that station, never an absorber (`OI-EMCCAV-08`). **Never renumber:** `L5` stays
  `L5`, because every historical "Layer 4" means the absorber.

Before quoting a shielding claim or changing the stack, read `docs/np_bib_emf_001.md` (the evidence
supports EEG signal quality, not therapeutic outcome) and `docs/np_emc_cav_001.md` (cavity).

### 4.4 Fit system → `docs/reference/hardware-detail.md`

**1 adult SKU is meant to cover 52–62cm heads, unproven until people have worn a trial shell** (the principal,
2026-12-30; the aim is at least 75 % of adults; what "covers" means is `OI-HFE-09`). Boa occipital dial, 5-position
bridge, spring-decoupled pods. Ranges, ratings, materials: §4.4 of the detail file. Whether one SKU can register a 10-20 montage
across that range is `docs/np_hw_eegnet_001.md`, not this section.

### 4.5 Power → `docs/reference/hardware-detail.md`

USB-C PD only. **T1 peak ~45–50W (65W PD) · T2 peak ~70–74W (100W EPR)** — the two figures §2.2's
charger policy is keyed to. 22F hub supercapacitor absorbs LED duty-cycle transients; a hub NTC ageing estimate logged in SHDR is
specified, not built (`OI-HUB-C24`). Full mode/draw/PD/runtime table: §4.5 of the detail file.

### 4.6 Operating modes → `docs/np_fw_hub_001.md` §5.1a
- **Connected:** a phone, tablet or computer is connected, over USB-C, Bluetooth or Wi-Fi alike, and sees session progress. Only the Bluetooth link is built
- **Programming:** the app uploads a session protocol <5s; an accepted upload starts the session at once
- **Autonomous:** no device connected, from any USB-C PD power bank, with full closed-loop EEG-adaptive operation; a run control on the helmet starts the last loaded protocol (`OI-PRIV-31` §1a). **Not built** (`OI-FWHUB-42`): no run control, and no protocol is kept after a session
- **Download:** USB-C reconnect → EDF+ + parameter logs to app (no hub path yet)

**These are not mutually exclusive states**: the hub has one state machine, the session runner, and separately whether a
device is connected.

### 4.7 Status indicators → `docs/reference/hardware-detail.md`

Green power LED · amber in-use LED (pulse mirrors session frequency) · red blink on fault.
**Stealth mode suppresses the indicators; safety faults always fire.** Detail: §4.7 of the detail
file.

---

## 5. DATA ARCHITECTURE — UHDR / SHDR (all locked)

### 5.1 Definitions

**UHDR — User Health Data Record**
- Owner: user unconditionally
- NeurOne access: **NEVER** — not for support, engineering, research, or regulatory submission
- Clinician access: per-element, per-use-case, time-limited, audited, revocable
- Researcher access: anonymized aggregate only, separate IRB + explicit research consent
- Defining test: does this record tell us something about the **person**? If yes → UHDR
- Storage: on-device eMMC UHDR partition, AES-256 with a user biometric-derived key NeurOne does not hold; nightly incremental backup to USB-C local or E2E-encrypted cloud (user-held key)
- Presence (`OI-PRES-01` to `OI-PRES-05`): **on every platform the app holds UHDR on, reading it requires the person's presence** (the device credential binds the data key; a host with none uses a passphrase and says so). The browser is the one exception, because it keeps nothing at rest (`OI-PRES-08`). Only the device tier of `docs/np_app_presence_001.md` §4 is readable locked. **Built but not in force:** no host offers the gate until its device runs pass (`OI-PRES-06`, `OI-PRES-07`). Until it is on, the apps seal UHDR under a key the device releases without the person.
- **Protection only goes up: UHDR protection is never made weaker; stronger is fine.** Once on, the presence gate cannot be turned off, sealed UHDR never moves back to a key the device releases alone, a gated install has no unsealed or ungated fallback, and the passphrase rule never gets shorter or easier. **An erase is not a weakening:** it destroys the gated data and returns the device to factory state, gate included. Lowering any UHDR protection is the principal's decision, never made as a detail (`REQ-PRES-09`).

**SHDR — System Health Data Record**
- Owner: NeurOne. **Registering a helmet's warranty is the owner's contract for predictive maintenance, and its price is the SHDR** (`OI-PRIV-101`). **Ending the registration erases the owner, never the SHDR.** **No standing link between the fleet and the registry** (`OI-PRIV-82` Q10 A, Q11 B; not built, `OI-PRIV-118`): the registry holds a commitment to the helmet that only the owner's secret opens, at a claim, and the fleet keys on an ID the helmet does not print. Reporting, retention, helmet history, recalls and status: `docs/reference/data-architecture-detail.md` §5.2
- Linked to: device ID + opaque TRNG warranty token **only** — never to user identity. No record carries the device ID yet, so today the token is the only link (`REQ-SHDR-02`, `OI-PRIV-118`)
- **Consent subject: warranty owner**, who may be a clinic, institution or purchaser and is NOT assumed to be the wearer (§6.0)
- Defining test: does this tell us about the **device's condition**, with nothing that reveals user biology? If yes → SHDR
- Storage: separate eMMC partition and encryption; uploaded to the fleet database on USB-C connect, with warranty-owner consent

**Two rules that decide most new fields:**

1. **When in doubt → UHDR.** Reclassification requires positive demonstration of no user biology content.
2. **A redaction applied conditionally on a sensitive predicate leaks that predicate.** It must be
   unconditional, or its pattern must not reveal the predicate (`scripts/check-redaction-shape.ts`).

**`docs/reference/data-architecture-detail.md` §5.1 lists each record's contents and is authoritative
per field.** A field on neither list is decided by the tests above, then added there.

### 5.2 Predictive maintenance system (SHDR-based) → `docs/reference/data-architecture-detail.md`

Three phases: population-average survival analysis (0–1,000 devices) → fleet-trained LSTM
(1,000–10,000) → Bayesian personalization (10,000+); all models version-stamped by hardware revision,
deployed back by OTA. **Reminder engine:** safety-critical reminders cannot be dismissed and block
session start; performance-critical snooze ×3; comfort/longevity snooze ×5; every reminder is
measurement-triggered and carries the data that triggered it. The §H characterisation cohort, its
non-coercion invariant (CHAR-4), the selection-bias limit and the known gap in the Phase 2 premise
are in `docs/reference/data-architecture-detail.md` §5.2.

### 5.3 Research data anonymization architecture (locked) → `docs/reference/data-architecture-detail.md`

**All anonymization happens on-device, in the app, before anything leaves the device**; NeurOne never
holds the key. Studies arrive as signed descriptors (k≥10, date rounding ≥1 week, a signed expiry day).
**Suppression is the device's own rule, never a descriptor field:** a record whose group is smaller than
k is dropped, not sent. Only the anonymized extract leaves; no linkage table exists, and **no device
identifier reaches the research store** (`OI-PRIV-67`). **Withdrawal permanently blocks future extracts
for every data period, including sessions predating withdrawal**; published extracts cannot be removed
(irreversibility notice at consent). The audit trail is **UHDR**, and SHDR names no study (`OI-PRIV-07`).
**Tracking over time is declared up front in the signed descriptor, default none, and fixed for the
study** (`OI-PRIV-70`); when declared, the identifier is unique to one person and one study. Data flow,
tracking and delivery: `docs/reference/data-architecture-detail.md` §5.3.

---

## 6. CLINICAL CONSENT ENGINE (all locked) → `docs/reference/consent-engine.md`

### 6.0 Two consent subjects (locked)

| Subject | Who | Data | Consent granted at | Managed by |
|---------|-----|------|--------------------|------------|
| **Warranty owner** | Entity that registered the device (clinic, institution or individual), **not assumed to be the user** | SHDR only | Warranty registration | `SHDRUploader` |
| **User** | Person wearing the device | UHDR | Research consent flow (L1–L4) | `ConsentStore` (per user, on-device) |

- A clinic registering a warranty has **not** consented for any patient; each patient has their own
  `ConsentStore`.
- The two gates are structurally independent: `SHDRUploader` has no reference to `ConsentStore`, and
  revoking either consent does not affect the other.
- Withdrawing from a study or category stops only that flow. **Withdrawing blanket consent (L3)
  stops all research flows and tears down research analytics.**
- **Warranty-owner consent is per helmet:** it opens no upload for another helmet, and none with no
  helmet connected (`REQ-SHDR-08`). Revoking it ends that helmet's characterisation enrolment, and a
  later grant does not restore the enrolment (`REQ-SHDR-09`).
- **The warranty owner's data has its own store, sealed under the owner's key, never travels with a
  user's, and opens only at the owner's login** (`REQ-SHDR-10`; one exception, SHDR upload after a
  past consent: `consent-engine.md` §6.0). **Each person on an install has their own sealed state** that
  neither a clinic's operator nor the warranty owner reads (`REQ-SW03-47`).
- **"Never asked" and "said stop" must stay distinguishable.** `blanketConsentWithdrawnAt` is set by
  the store, never by a screen, and outranks stale L2 ticks at the §6.3 gate.

### 6.1 Use case subscription tiers → `docs/reference/commercial-model.md`

Four clinician tiers (prices are in the owning file). **Clinicians select *use cases*, never data
elements.** The system derives the minimum UHDR elements, and the user gets a plain-language
statement of what the clinician can and cannot learn. **Retroactive and prospective access are
always separate decisions**, so a grant's reach is scoped in time and never derived from its tier
alone.

### 6.2 A priori research consent (4 layers, 2 onboarding screens)

**Layers are not screens.** L1–L4 are data-model units; "L3" always means blanket consent.
L1 contact · L2 category (9 research areas) · L3 blanket · L4 results (including null results).
Screen **S1** carries L4 + L1 ("what you get back"); **S2** carries L2 + L3 ("what you share").

Binding invariants (rationale, per-layer table: `consent-engine.md` §6.2–§6.2.5):
- **L2 is scope, L3 is posture.** All nine L2 categories is not blanket consent;
  **select-all never auto-enables L3.**
- **L4-first must not become an inducement:** conditional framing, null results named,
  non-coercion stated on the screen.
- **Withdrawal stays at study, category and blanket granularity.** Analytics teardown fires on a
  **true→false transition** at `updateResearchConsent` (`scripts/check-consent-reachability.ts` guards it).
- **L3 carries an irreversibility notice whenever it is on**; per-project consent repeats it for
  vulnerable populations (45 CFR 46).
- **An L3 engagement notification is not a consent request:** silence means opposite things in
  each. An L3 user's opt-out is a withdrawal, not a decline.

### 6.3 Research suggestion portal (three functions) → `docs/reference/consent-engine.md`

Research agenda voting · pre-identified subject pool · crowdfunding pledges (intent, not charges).
**NeurOne builds no invitation list and filters nothing: it publishes each request to every
subscribed device** (`OI-PRIV-68`). Only a device *current* for one of its users subscribes, and the
subscription names no user, study or consent; consents are matched on the device only
(`docs/reference/data-architecture-detail.md` §5.3 step 1a). **The device does not trust the
server:** it verifies the signed descriptor, and `ConsentEngine.admit()` re-checks k≥10, the ≥1-week
floor, L1 and the user's L2/L3 state before showing anything. What a study cannot see is **computed
as the complement** of what it asked for. The only shipped `StudyDescriptorVerifier` refuses
everything (`OI-CONSENT-07`).

### 6.4 Treatment consent (locked, the principal, 2026-12-03) → `docs/np_sw_001.md` §6.3.10

**One consent to treatment covers every modality, IRLT included, until counsel specifically directs that a modality needs
its own.** One screen states what is known about each modality, and the person consents in general or modality by modality.
`.npps` protocols may use any modality. **A protocol that uses a modality without consent is refused, never run in part**,
and the app offers the consent screen (menu states: `SWR-TC-05`). The EEG biometric-data consent stays separate. The wording
is a draft held for Clinical and Regulatory review (`OI-IFU-07`).

---

## 16. NAMING CONVENTION → `docs/np_conv_001.md`

**Never name a health data record "HDR" or "Health Data Record"**: the term does not say whose record it is, which is
what §5 turns on. There are exactly two: `UHDR` = User Health Data Record (user's property, never accessed by NeurOne) ·
`SHDR` = System Health Data Record (NeurOne property, device-linked only, never user-linked). Both appear in full on first
use in each document, abbreviated thereafter. (`HDR` meaning a binary *header* is a different word and is fine.)
**A mode is named by what it does, never by its number** ("Autonomous", not "Mode 3"), and code compares against a named
constant (NP-CONV-001 §6.1). **A term's first use in a document links to its definition, a term used in more than one
document has an entry in `docs/GLOSSARY.md` (at most two sentences, citing the original definition), and every reference
the `**References:**` field lists is a link** (NP-CONV-001 §4.5; `scripts/check-term-links.ts --fix` writes them). Signal
names, document IDs, `§N` citation form and the other identifier families are in the same document.

## 17. LOCALIZED STRINGS — CODE GENERATION RULE (locked) → `docs/reference/localization.md`

**Non-firmware code carries only a key; user-facing text goes in all eleven `locales/<bcp47>.json`, and
firmware renders no text.** The full rule (the tutorial exception, key tables, gates) is
`.claude/rules/17-localized-strings.md`, loaded when app, common, simulator, locale or tutorial files are
read. **Read it before adding user-facing text.**

## 18. REQUIREMENTS — A REQUIREMENT MUST BE REQUIRED (locked) → `docs/np_conv_001.md` §7.1

**Do not write a requirement unless something requires it.** Before a number, limit, tolerance or
"shall" enters a controlled document, its row must answer two questions. **What fails if it is not
met?** **Where is that traceable?** (a standard, a measurement, a derivation, or a hazard control).
A Notes cell that restates the requirement is not a derivation. **Retire a row nothing requires; do not
downgrade it. Mark it retired in place, and do not delete it.**

**This does not license stripping limits.** It never reaches an external limit (IEC 60601-1 42 °C,
IEC 62471, the §3 charge ceilings), a hazard control, or a requirement whose derivation exists but is
uncited. **"I could not find the derivation" means raise an open item, never retire.** Removing a
safety control is an ISO 14971 decision.

**A derived bound is computed from its foundational value, never stated beside it**, and a fixed
foundational value has the reason it is fixed written beside its definition. A limit rests on research,
an external standard, a mechanical or implementation reason, or an economic reason (the weakest, with
its cost of change written beside it); a limit with none of these is a default, not an enforced limit.

## 19. UNJUSTIFIED CHOICES — THE REGISTER IS KEPT CURRENT (locked) → `docs/status/unjustified-choices.md`

**Every choice that has no derivation, no measurement and no external citation has a row in
`docs/status/unjustified-choices.md`, and the row is kept current in the same change that adds, finds,
alters, justifies or retires it.** An internal document that restates the figure is not a citation. Justifying
or retiring a choice moves its row to "Justified or retired"; **a row is never deleted and its ID is
never reused.** `scripts/check-unjustified-register.ts` fails a value marked `PROVISIONAL`,
`PLACEHOLDER`, `UNCALIBRATED` or `UNVALIDATED` that the register does not name. It cannot see an
unmarked one: marking it, or adding the row, is the author's duty. What a row cites, and when a marker
outlives its row: the register's preamble.

## 20. SHARED FILES — ONE HOME EACH: `app/NeurOneShared/` and `common/` (locked) → `scripts/check-shared-placement.ts`

**Content common to more than one app lives in `app/NeurOneShared/`; content shared by an app and a
non-app build (simulator, firmware) lives in `common/`.** Move, never copy. The full rule is
`.claude/rules/20-shared-files.md`, loaded when app, common, simulator or firmware files are read. **Read
it before creating a file in any of those trees.**

## 21. TESTS NAME THE REQUIREMENT THEY VERIFY (locked) → `scripts/req-trace.ts`

**Every test carries `@verifies REQ-X-NN#a` directly above it; a test with no requirement to name means a
requirement is missing.** The full rule is `.claude/rules/21-tests-name-requirements.md`, loaded when a
test file is read. **Read it before writing a test.**

## 22. RUST FIRST — REAL-TIME AND CRYPTOGRAPHIC CODE (locked) → `docs/np_soup_kotlin_001.md` §2a

**Real-time and cryptographic code is written in Rust, once, in `common/npps-core`; no JVM code runs on the
helmet; no copyleft (GPL, AGPL) library.** The full rule is `.claude/rules/22-rust-first.md`, loaded when
app, common, firmware, simulator, infra or Rust files are read. **Read it before writing such code.**

---

## 23. ENCRYPTED TRANSFER — NOTHING UPLOADS OR DOWNLOADS IN THE CLEAR (locked, the principal, 2026-11-11) → `docs/np_fw_hub_001.md` §2

**Every upload to, and every download from, the headset or the control hub is encrypted, on every transport, and no unencrypted path exists for protocols, session data, logs, configuration, calibration, firmware or user data.** Encryption is separate from the session-protocol signature (§4.2) and never replaces it: a path is both signed and encrypted. **A path is conformant only when it is shown to be encrypted**; until then it is a known gap, listed per path in §2.5 of that file (USB-C CDC has no link-layer encryption and is not assumed covered).

- **One recorded exception: recovery USB DFU**, download only, carrying nothing but a signed firmware image, on the four conditions in §2.5 of that file. No other path is excepted.
- **Protection only goes up.** No encrypted path is made weaker, replaced by a clear one, or given an unencrypted fallback, in a release, a test mode or a bench mode. Lowering any protection a transfer has is the principal's decision, never a detail.
- **The keys are held by the two ends and never by NeurOne** (§5.1). Cryptographic code follows §22.

---

*When a locked decision changes, update the owning file, log it in
`docs/status/completed-decisions.md` (through the `## LOG` section of the PR's revision fragment: the entry is
appended when the PR merges, never by hand, `docs/revisions/README.md`), and add an entry to
`docs/reference/claude-md-revision-history.md` (through the fragment's `## CLAUDE.md` section, which also numbers this
file's revision at merge; never set `**Revision:**` by hand). Keep every section number (§1–§6, §16–§23) and every
subsection number in place, even when the content moves. `bun scripts/check-section-refs.ts` guards
the citations that point at them.*
