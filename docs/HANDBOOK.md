# NeurOne New-Employee Handbook

**Status:** Orientation guide. Not a controlled document: no serial, no revision number, and not in the DHF index
(`docs/np_dhf_001.md`). It is a reading guide, not a design input. **Where this handbook and an owning document
disagree, the owning document wins and this handbook is the defect**: fix it in the same change.

**Written:** 2026-12-04

**Reflects:** `CLAUDE.md` Revision 95

---

## How to use this handbook

This is the first thing to read when you join. It explains **what we are building, why it is shaped the way it is,
and how the work gets done here**, and then sends you to the documents that hold the detail.

It deliberately contains **very few numbers**. The design is still moving, and every figure in this project has an
owning document that is kept current. A number copied into an orientation guide goes stale silently, and a stale
number is worse than none. When you need a figure, follow the pointer.

Read it once end to end (about an hour). If you read only one part, read §1.1 and §2.3–§2.4: what the products are for, who they serve and how they are used. Then use §11 ("Your first two weeks") as a reading plan, and come back to
§10 ("Ten ways to get it wrong") before your first [pull request](GLOSSARY.md#pull-request).

---

## 1. What we are building

**[NeurOne](GLOSSARY.md#neurone)** is a closed-loop, multi-modal neuromodulation wearable: a helmet, a [control hub](GLOSSARY.md#control-hub) and a family of
accessories that can stimulate the brain and nervous system in several ways at once, **measure the effect with [EEG](GLOSSARY.md#eeg),
and adapt the stimulation to the brain's state in real time**.

The project began with one question: could a single, individually programmable device combine [photobiomodulation](GLOSSARY.md#pbm),
[vagus nerve stimulation](GLOSSARY.md#vns), [transcranial magnetic stimulation](GLOSSARY.md#tms), [quantitative EEG](GLOSSARY.md#qeeg) and transcranial alternating current
stimulation, in any combination, controlled from an app on any ordinary platform? The original prompt is still at the
bottom of the repository `README.md`. Everything since is the long answer.

The long-term goal, in the README's words, is "a tool that can dynamically adapt to brain state and provide positive
stimulus to move / keep the brain in good health."

### 1.1 The product goals

| Goal | What it means | Where it is stated |
|------|---------------|--------------------|
| **One device, many modalities, one loop** | Replace a shelf of single-modality gadgets with one platform that runs light, current, sound, vision and vagus stimulation together, measures the brain's response with EEG and adapts. Competitors offer one wavelength or one modality, and most have no closed loop. | `CLAUDE.md` §1, §3 · `docs/reference/competitive-position.md` |
| **[T1](GLOSSARY.md#t1): wellness at home** | Support adult wellbeing (focus, relaxation, sleep and general cognitive function) for lay users at home, with no clinical training. **T1 does not diagnose, treat or monitor any medical condition.** | `docs/np_rm_001.md` §6.1 |
| **[T2](GLOSSARY.md#t2): clinical treatment** | A prescription-use medical device for adjunctive treatment of neurological and psychiatric conditions, under clinician supervision. Its indications will be defined per modality in the [510(k)](GLOSSARY.md#510k) submission. | `docs/np_rm_001.md` §6.2 · `docs/reference/regulatory-strategy.md` |
| **Build the evidence** | Seed T2 units in research institutions to generate the clinical data the field lacks, and let users take part in research without NeurOne ever handling their raw data. | `docs/reference/regulatory-strategy.md` · `docs/reference/clinical.md` · `CLAUDE.md` §5.3, §6.3 |
| **Work without us** | Every core function works offline and with no phone, permanently, with no mandatory subscription. The owner can do most service themselves, so they depend on the service network as little as possible. | `CLAUDE.md` §1 · `docs/reference/service-network.md` |
| **Earn trust by construction** | Safety and privacy are enforced by the architecture (a separate safety processor, data NeurOne cannot decrypt), not by policy. | §4 and §5 below |

### 1.2 Where we are today

**Pre-tooling design phase. No hardware is committed.** That fact shapes almost everything you will read:

- The design lives in **controlled documents** (`docs/`) and **code** (`firmware/`, `app/`, `common/`,
  `simulator/`). There is no production line yet.
- Firmware runs in **host tests** and in a **firmware-in-the-loop simulator** (`docs/np_sim_fw_001.md`,
  `simulator/HOWTO.md`), not yet on a production board.
- Many things are **specified but not built**. The documents say so explicitly, item by item. Learn to read
  "not built" as a first-class fact, not a footnote (§4.4).
- Decisions are **locked** unless a document marks them pending. "Locked" means a change goes through the
  decision process (§9.5), not that it can never change.

---

## 2. The product family

### 2.1 Two tiers, one platform

| Tier | Name | Regulatory position | Modalities |
|------|------|---------------------|-----------:|
| T1 | NeurOne Home | FDA-exempt general wellness | 8 |
| T2 | NeurOne Pro | [FDA](GLOSSARY.md#fda) 510(k) target | 11 |

Both tiers share **one chassis, one processor stack, one app and [USB-C](GLOSSARY.md#usb-c) connectivity**: one production line serving
two markets. There are six configurations in all (four T1, two T2). Their names are in `CLAUDE.md` §2. **Their
prices and costs are not in this handbook on purpose** (§2.5).

**T1 → T2 is a new unit, never a conversion** (`docs/np_reg_upg_001.md` §7). A T1 unit never enables a T2 modality,
whatever is attached to it. Modules do carry over to a purchaser's T2, so a change to a [tile socket](GLOSSARY.md#tile-socket), [accessory port](GLOSSARY.md#accessory-port) or
[lens mount](GLOSSARY.md#lens-mount) lands on both tiers or neither. **"[Field-upgradeable](GLOSSARY.md#field-upgradeable)" means within a tier.** Never describe T1 as
upgradeable to Pro, in a document, an app string or a conversation with anyone outside.

### 2.2 The modalities

**T1 (eight):**

1. **PBM transcranial**: red and [near-infrared](GLOSSARY.md#nir) light from a hex-tile emitter lattice, with per-zone dose metering.
2. **PBM intranasal**: a bilateral probe with an authenticated [hygiene sleeve](GLOSSARY.md#hygiene-sleeve).
3. **EEG [neurofeedback](GLOSSARY.md#neurofeedback)**: eight [semi-dry](GLOSSARY.md#semi-dry-electrode) channels. EEG is also the sensor that closes the loop for everything else.
4. **[BES](GLOSSARY.md#bes) / [tACS](GLOSSARY.md#tacs)**: consumer name *Brainwave Entrainment Stimulation*.
5. **[tDCS](GLOSSARY.md#tdcs)**: consumer name *[Cortical Priming Stimulation](GLOSSARY.md#cortical-priming-stimulation)*.
6. **VNS + [HRV](GLOSSARY.md#hrv) + HRV [biofeedback](GLOSSARY.md#biofeedback)**: an auricular clip with a [PPG](GLOSSARY.md#ppg) sensor.
7. **Neural audio [entrainment](GLOSSARY.md#entrainment)**: [planar magnetic](GLOSSARY.md#planar-magnetic-driver) and [bone conduction](GLOSSARY.md#bone-conduction), EEG-adaptive.
8. **Visual stimulation**: [micro-LED](GLOSSARY.md#micro-led) lenses, including [Invisible Retinal Light Therapy](GLOSSARY.md#irlt) (IRLT).

**T2 adds** clinical-grade versions and new modalities: 21-channel wet-gel qEEG, focal TMS, 1170 nm deep PBM,
clinical tACS, sLORETA-guided [HD-tDCS](GLOSSARY.md#hd-tdcs) and a [cervical VNS](GLOSSARY.md#tcvns) accessory, plus clinical data integration.

The consumer names for BES and tDCS matter: T1 is a wellness product, and its language is part of its regulatory
position (`docs/reference/regulatory-strategy.md`).

**Do not answer a modality question from this list.** Wavelengths, limits, materials, consumables, evidence and open
items are in `docs/reference/modality-stack.md`. Accessory hardware has its own draft specifications
(`docs/np_hw_{audio,nasal,vnsclip,cvns,tms,tacsdrv}_001.md`).

### 2.3 Target audience

The intended users come from the human-factors plan (`docs/np_hfe_001.md` §4) and the intended-use statements
(`docs/np_rm_001.md` §6). Design for **all** of them, not only the first row.

| Audience | Tier | Who they are | What it means for the design |
|----------|------|--------------|------------------------------|
| **Home user** | T1 | An adult (18+) seeking wellness support, with **no assumed neurotech experience**. The in-app setup wizard and onboarding consent are the only training. | Every task a lay person does must be safe without training. Fit, placement and session start must be self-explanatory. |
| **Home user with reduced dexterity** | T1 | For example Parkinson's or post-stroke hemiplegia, with reduced grip and fine-motor control. | Zone-module eject is designed and tested for low grip force (`docs/np_hfe_001.md` §7.2). |
| **Blind or colour-vision-deficient user** | T1 | Must identify and place modules with no visual cue. | Tactile landmarks, tactile module marking and app-guided placement (`docs/np_hfe_002.md`). |
| **Caregiver or bystander** | T1 | Not an operator, but needs to see that a session is running. | The amber in-use [LED](GLOSSARY.md#led) is readable from across a room (`CLAUDE.md` §4.7). |
| **Clinician** | T2 | Neurologists, psychiatrists, TMS-clinic staff, trained on clinical protocols and the scripting [API](GLOSSARY.md#api). | A trained user, but training is never the first defence against use error. |
| **Patient under supervision** | T2 | May have the condition being treated (for example depression or [PTSD](GLOSSARY.md#ptsd)). | Cognitive and motor considerations per indication; T2-only modalities are applied or supervised by the clinician. |
| **Remote clinician** | Not tied to a tier in the documents | Primary care and wellness coordinators, neurologists and psychiatrists, TMS clinics, each needing a different depth of data. | Clinicians choose **use cases**, never data elements, and the patient sees in plain language what they can and cannot learn (`CLAUDE.md` §6.1). |
| **Researcher** | T1, T2 | Academic trials and observational studies, under [IRB](GLOSSARY.md#irb) approval. | Anonymized extracts only, produced on the device (`CLAUDE.md` §5.3). |
| **[Warranty owner](GLOSSARY.md#warranty-owner)** | T1, T2 | Whoever registered the device: a purchaser, a family, a clinic or an institution. **Not assumed to be the wearer.** | A separate consent subject with its own data store (`CLAUDE.md` §6.0). |
| **Service partner** | T1, T2 | Opticians, electronics-repair partners, retail triage and NeurOne's own depot. | Most service is designed out so users can do it themselves (`docs/reference/service-network.md`). |

**Who T1 is not for.** The working list is people under 18, people with an active implanted electronic device,
people with a known seizure disorder, and people who are pregnant (`docs/np_rm_001.md` §6.1). **That list is a
draft that has had no clinical review** (`docs/np_ifu_001.md` §2.14, `OI-IFU-07`). Do not quote it as final to anyone
outside the company.

### 2.4 Usage scenarios

The helmet works in three ways, which overlap rather than exclude one another (`CLAUDE.md` §4.6;
`docs/np_fw_hub_001.md` §5.1a):

- **Connected**: a phone, tablet or computer is attached over USB-C, [Bluetooth](GLOSSARY.md#bluetooth) or Wi-Fi and watches the session.
- **Programming**: the app uploads a signed [session protocol](GLOSSARY.md#session-protocol), and an accepted upload starts the session.
- **Autonomous**: the helmet runs on any USB-C power bank with **no device attached at all**, still closed-loop.

The scenarios below are the ones the design is built around. **Several are only partly built**; the last column says
where the state of each is recorded. Use them when you design a feature: ask which scenarios it serves, and which
it might break.

| # | Scenario | What happens | State and detail |
|---|----------|--------------|------------------|
| S1 | **A wellness session at home** | The user picks a protocol in the app. The menu marks each one green (runs completely), yellow (needs a modality the user has not consented to), grey (needs a module the helmet lacks) or red (breaks a legal or medical limit). They consent if needed, the app signs and uploads the protocol, and the session starts while the phone shows progress. | Only the Bluetooth link is built. `CLAUDE.md` §4.6, §6.4 · `docs/np_sw_001.md` §6.3.10 |
| S2 | **Away from the phone** | The user runs a session on a power bank, commuting or travelling, with full EEG-adaptive operation and no device. A control on the helmet starts the last loaded protocol. | **Not built** (`OI-FWHUB-42`). `CLAUDE.md` §4.6 |
| S3 | **Winding down at night** | A sleep or relaxation protocol in a dark bedroom. [Stealth mode](GLOSSARY.md#stealth-mode) suppresses the indicator LEDs, but a safety fault always shows. | `CLAUDE.md` §4.7 |
| S4 | **A shared household** | One helmet, several users. Each has their own health data, keys and consents; one person is the warranty owner, whose data is kept apart from everyone else's. | Parts not built (`OI-PRIV-20`, `OI-PRIV-59`). `CLAUDE.md` §5.1, §6.0 |
| S5 | **A clinic** (T2) | The clinic owns the device and is its warranty owner. Each patient has their own consent store; the clinic's consent covers no patient. A clinician applies the T2-only modalities. | `CLAUDE.md` §6.0 · `docs/np_hfe_001.md` §4 |
| S6 | **A clinician following a patient remotely** | The patient grants a clinician access by use case (adherence, EEG review, full clinical). Access to past data and to future data are separate decisions, each time-limited and revocable. | `CLAUDE.md` §6.1 · `docs/reference/commercial-model.md` §6.1 |
| S7 | **Taking part in research** | The user sets their research consent at onboarding. Study requests reach every subscribed device; the device checks consent, anonymizes on board and sends only the extract. Users can also vote on research topics, register willingness to take part and pledge funding. | The descriptor verifier refuses every study today (`OI-CONSENT-07`). `CLAUDE.md` §5.3, §6.2, §6.3 · `docs/reference/consent-engine.md` |
| S8 | **Adding capability** | The user adds tiles or accessories within their tier. Moving to Pro means buying a new T2 unit, and their modules carry over to it. | `CLAUDE.md` §1 · `docs/np_reg_upg_001.md` §7 |
| S9 | **Looking after the device** | The app prompts replacements only when a measurement shows they are needed, such as a worn sleeve or a drifting sensor, and shows the data that triggered the prompt. Safety-critical reminders block a session until handled. Most repairs are user swaps; the rest go to a service partner or the depot. | `CLAUDE.md` §2.3, §5.2 · `docs/reference/durability-maintenance.md` |
| S10 | **Getting the data out** | After a session the helmet reconnects over USB-C and delivers EEG ([EDF+](GLOSSARY.md#edf)) and parameter logs to the app, encrypted end to end. | No hub path yet; USB-C payload encryption is a known gap. `CLAUDE.md` §4.6, §23 |

**Protocols.** The predefined library (`protocols/predefined/`) holds wellness protocols for T1 (focus, calm, sleep,
flow and HRV coherence, among others) and a clinical library modelled on published trials, which needs T2
modalities or a clinician. A protocol's file name is not a claim: **T1 copy says nothing about treating a condition**
(§6.2; `docs/reference/regulatory-strategy.md`).

### 2.5 The commercial picture, and why we do not quote it

Three things to know, without numbers:

- **Every T1 configuration is currently gross-margin negative, and every cost figure in the document set is a
  floor**, because a key emitter is not yet selected and its cost is not in any total.
- **Retail is unlocked.** The prices you may see quoted are the prices in force, not a decision, and no new price may
  be set until the [open item](GLOSSARY.md#open-item) that gates it closes.
- **No [BOM](GLOSSARY.md#bom), [COGS](GLOSSARY.md#cogs), margin or retail figure may be quoted, cited or acted on without first reading
  `docs/np_cost_001.md`.** This is one of the three live constraints at the top of `CLAUDE.md`. Detail:
  `docs/reference/commercial-model.md`.

Two commercial principles that are *not* about price, and are locked:

- **No mandatory subscription.** Every core function works offline, permanently.
- **Consumable prompts are [measurement-triggered](GLOSSARY.md#measurement-triggered), never calendar-triggered** (`CLAUDE.md` §2.3). If we cannot
  measure that a sleeve is worn, we do not nag the user to replace it. A threshold back-derived from a calendar
  interval is a calendar prompt in disguise, and it is refused. The same honesty applies to chargers: **in the EU
  any PD-compliant charger must work; the app informs ("power level: reduced") and never blocks.**

---

## 3. The founding design principles

Each principle below is a decision with a reason. When a proposal conflicts with one, the principle wins unless the
decision itself is reopened (§9.5).

| Principle | What it means in practice | Owning detail |
|-----------|---------------------------|---------------|
| **One shared platform** | Two markets, one production line. A mechanical interface change lands on both tiers or neither. | `CLAUDE.md` §1 · `docs/np_reg_upg_001.md` |
| **Wired-first: zero RF at the scalp** | USB-C is the default link. Antennas live in the control hub, never in the headset. | `CLAUDE.md` §4.1 · `docs/reference/hardware-detail.md` |
| **Closed loop without a phone** | The helmet adapts stimulation to EEG on its own. This is the primary competitive moat, so the phone is a window, not a dependency. | `CLAUDE.md` §4.6 · `docs/reference/competitive-position.md` |
| **Shielding designed to be measured** | Four passive layers plus [active cancellation](GLOSSARY.md#helmholtz-cancellation). The [dB](GLOSSARY.md#db) figures are **targets** until the measurement runs. | `CLAUDE.md` §4.3 · `docs/np_bib_emf_001.md` |
| **Modular, field-upgradeable within a tier** | Snap-in [zone modules](GLOSSARY.md#zone-module), tiles and accessories. | `docs/np_hex_zm_001.md` · `docs/reference/accessories-roadmap.md` |
| **No mandatory subscription** | Offline-capable, permanently. Recurring revenue comes from consumables and optional clinical tiers. | `docs/reference/commercial-model.md` |
| **[UHDR](GLOSSARY.md#uhdr)/SHDR separation** | Data about the person belongs to the person and NeurOne never sees it. Data about the device is ours, and never linked to a person. | `CLAUDE.md` §5 |

The rest of this handbook is mostly these principles worked out in detail: safety (§4), privacy (§5), and the
engineering discipline that keeps both honest (§6, §9).

---

## 4. Safety philosophy

A neuromodulation device puts light, current and magnetic fields into a person's head. The safety design starts
from one assumption: **software fails**. Apps crash, phones disconnect, protocols get corrupted, people write
mistakes. The device must stay safe when any of those happens.

### 4.1 The safety MCU owns every stimulation enable line

The helmet has two processors (`CLAUDE.md` §4.1, §4.2):

- **[Main processor](GLOSSARY.md#main-processor)** ([STM32N657](GLOSSARY.md#stm32n657), firmware port pending; [FreeRTOS](GLOSSARY.md#freertos)): runs sessions, EEG, the closed loop and communications. [IEC 62304](GLOSSARY.md#iec-62304)
  **Class B**.
- **[Safety MCU](GLOSSARY.md#safety-mcu)** ([STM32G071](GLOSSARY.md#stm32g071), bare metal): small, simple and separately certified at IEC 62304 **Class C**. It
  **physically owns every [GPIO](GLOSSARY.md#gpio) line that enables stimulation.**

The main processor must send a heartbeat; if it stops, the safety MCU cuts all stimulation. The safety MCU enforces
the [charge ceilings](GLOSSARY.md#charge-ceiling) in hardware, checks electrode contact before VNS, and runs the thermal and other interlocks
(table in `CLAUDE.md` §4.2). **No app-side path may bypass it.** This is the third of the three live constraints at
the top of `CLAUDE.md`. If a design ever lets software above the safety MCU turn stimulation on by itself, the design
is wrong.

Every session protocol is **cryptographically signed** by the app; the headset rejects anything unsigned or corrupted.

### 4.2 A ceiling refuses; it never reshapes

This is the most distinctive rule in the safety design, and it surprises most new engineers:

> **A protocol outside a limit is rejected before it is signed. It is never clamped, scaled, wrapped or trimmed to
> fit.**

Why: a pulse train clamped to fit a ceiling is a **different stimulus** from the one its author wrote. If we silently
deliver something else, nobody knows what was actually applied, and the record of what the person received is false.
The principal's standing ruling is **no silent clamping anywhere**: in the shared compiler, in the hub firmware, in the
app. If the hardware cannot deliver a protocol inside the limits, the protocol is refused, and if that matters enough,
the hardware is redesigned (`CLAUDE.md` §3; `docs/np_npps_ref_001.md`).

Related habits you will see everywhere:

- **Fail closed.** An electrical channel whose [waveform class](GLOSSARY.md#waveform-class) was not declared is never granted. A device with no
  valid [tier identity](GLOSSARY.md#tier-identity) is T1. A feature whose safety detector is not built is refused outright rather than allowed
  without it: for example, until the [photoparoxysmal](GLOSSARY.md#photoparoxysmal-response) (seizure-risk) detector exists, the goggles refuse photic
  driving in its frequency band entirely, including protocols people want (`CLAUDE.md` §4.2).
- **Two charge ceilings, never mixed.** DC channels have a per-session limit; [charge-balanced](GLOSSARY.md#charge-balanced-biphasic) channels have a
  per-phase limit. Comparing one with the other is a category error (`CLAUDE.md` §3; `docs/np_dt_001.md` §3.2.1).
- **External limits are never stripped.** [IEC 60601-1](GLOSSARY.md#iec-60601-1), [IEC 62471](GLOSSARY.md#iec-62471) and the charge ceilings are not up for "simplification".
  Removing a safety control is an [ISO 14971](GLOSSARY.md#iso-14971) decision (`docs/np_rm_001.md`), not an edit.

### 4.3 Risk management and the quality system

NeurOne adopted a [QMS](GLOSSARY.md#qms) at company formation, built to [ISO 13485](GLOSSARY.md#iso-13485) and [21 CFR Part 820](GLOSSARY.md#21-cfr-part-820) so that T2 can be submitted and T1
is built to the same standard (`docs/np_qms_001.md`). The pieces you will meet first:

| Document | What it governs |
|----------|-----------------|
| `docs/np_qms_001.md` | QMS manual and quality policy |
| `docs/np_qms_dc_001.md` | Design controls procedure |
| `docs/np_rm_001.md` | ISO 14971 risk management plan |
| `docs/np_risk_002.md` – `docs/np_risk_004.md` | Risk registers |
| `docs/np_sw_001.md` | IEC 62304 software development plan |
| `docs/np_qms_capa_001.md` | Corrective and preventive action |
| `docs/np_dhf_001.md` | The [Design History File](GLOSSARY.md#dhf) index |

### 4.4 Say what is built, and what is not

Throughout the documents you will see sentences like "**Not built** (`OI-FWHUB-42`)" or "specified, not built". This
is deliberate. A specification that reads as if it were implemented is a safety hazard, because the next person
relies on it. **Every claim about the system says whether it exists.** Do the same in everything you write,
including pull-request descriptions.

---

## 5. Privacy philosophy

### 5.1 Two records, and one question that decides between them

There are exactly two kinds of health data record, and every reference names one (`CLAUDE.md` §5, §16):

| | **UHDR**: User Health Data Record | **[SHDR](GLOSSARY.md#shdr)**: System Health Data Record |
|---|---|---|
| Owner | The user, unconditionally | NeurOne |
| NeurOne access | **Never**: not for support, engineering, research or a regulatory submission | Yes, for fleet health and [predictive maintenance](GLOSSARY.md#predictive-maintenance) |
| Linked to | The person | The device and an opaque [warranty token](GLOSSARY.md#warranty-token), **never** a person |
| Defining test | Does it tell us something about the **person**? | Does it tell us about the **device's condition**, revealing nothing of the user's biology? |
| Consent subject | The user | The warranty owner |

**When in doubt, it is UHDR.** Moving a field to SHDR needs positive proof that it carries no user biology. This is
the second live constraint at the top of `CLAUDE.md`. Field-by-field rulings: `docs/reference/data-architecture-detail.md`.

Never write "HDR" or "Health Data Record" on its own: the whole point of the design is *whose* record it is, and the
bare term hides exactly that.

### 5.2 How the separation is enforced, not just promised

- **Separate storage from the first firmware line**: separate [eMMC](GLOSSARY.md#emmc) partitions, separate encryption.
- **UHDR is encrypted under a key derived from the user**, which NeurOne does not hold. Backups are local or
  [end-to-end encrypted](GLOSSARY.md#e2e) with a user-held key.
- **Reading UHDR requires the person's presence** on every platform the app holds it on (the [presence gate](GLOSSARY.md#presence-gate),
  `docs/np_app_presence_001.md`). Parts of this are not yet built, and the documents say which.
- **A conditional redaction leaks its condition.** If a field is blanked only when something sensitive is true, the
  blank itself reveals it. Redactions are unconditional, or their pattern must not reveal the predicate
  (`CLAUDE.md` §5; enforced by `scripts/check-redaction-shape.ts`).
- **Nothing uploads or downloads in the clear**, on any transport, for any kind of data. A path is conformant only when
  it is shown to be encrypted; one recovery path is a recorded, conditional exception (`CLAUDE.md` §23;
  `docs/np_fw_hub_001.md` §2.5).

### 5.3 Protection only goes up

UHDR protection and transfer encryption are **never made weaker**: not in a release, a test mode or a bench mode, and
not "temporarily". Making them stronger is always fine. An erase is not a weakening; it destroys the data and returns
the device to factory state. Any change that would lower a protection is **the principal's decision**, never a detail
settled in a pull request.

### 5.4 Research and consent

NeurOne wants to support research without ever touching a person's raw data. The design (`CLAUDE.md` §5.3, §6;
`docs/reference/consent-engine.md`):

- **Anonymization happens on the device**, before anything leaves it. Studies arrive as signed descriptors, and the
  device checks them itself rather than trusting the server. Small groups are suppressed by the device's own rule.
- **NeurOne builds no invitation list and filters no one.** Every research request goes to every subscribed device,
  and each device decides locally which of its users' consents match.
- **Consent is layered.** [Category consent](GLOSSARY.md#l1-l2-l3-l4) (scope) is different from [blanket consent](GLOSSARY.md#blanket-consent) (posture); selecting every
  category never switches blanket consent on. Withdrawal works at study, category and blanket level, and
  "never asked" stays distinguishable from "said stop".
- **The warranty owner and the user are separate consent subjects.** A clinic registering a device has consented for
  no patient. The two consent gates are structurally independent in the code, and the owner's data has its own store.
- **Treatment consent** is one consent covering every modality, given in general or modality by modality. A protocol
  that uses a modality without consent is refused, never run in part (`CLAUDE.md` §6.4; `docs/np_sw_001.md` §6.3.10).

If you will work on anything that touches personal data, read `docs/reference/data-architecture-detail.md` and the
privacy analyses (`docs/np_priv_analysis_00*.md`) before you design.

---

## 6. Intellectual honesty as an engineering practice

The most important cultural trait of this project is that **it refuses to let a document say more than it knows**.
Several rules make this mechanical rather than a matter of good intentions.

### 6.1 Targets are not measurements

A design target is written as a target until something measures it. The [EMF](GLOSSARY.md#emf) shielding figures are the standing
example: they are targets because the measurement (`EMF-1`) has never run, and no dB figure may be published as
measured. The same goes for marketing: a shielding dB figure is a product-performance claim, never an efficacy claim
(`docs/np_bib_emf_001.md`; `docs/reference/regulatory-strategy.md`).

### 6.2 Evidence before claims

T1 is a wellness product, and its claims are substantiated against a bibliography under [FTC](GLOSSARY.md#ftc) rules. When the evidence
changes, the claims change: for example, after a pivotal trial of 40 Hz light and sound missed its primary endpoint,
related marketing copy was withdrawn (`docs/reference/clinical.md`; `docs/reference/marketing-notes.md`). Read
`docs/reference/competitive-position.md` with care: several claims there are marked **blocked** or **retired**, and the
reasons are the lesson.

### 6.3 A requirement must be required

Before a number, limit, tolerance or "shall" enters a controlled document, it must answer two questions: **what fails
if it is not met, and where is that traceable?** (a standard, a measurement, a derivation or a hazard control)
(`CLAUDE.md` §18; `docs/np_conv_001.md` §7.1). A figure nothing requires rejects usable parts. Such a requirement is
retired in place, never silently deleted.

But note the guard rail: **"I could not find the derivation" means raise an open item, never retire.** This rule never
reaches an external safety limit or a hazard control.

Derived bounds are **computed from their foundational value**, not written beside it, so they move when it moves. When
a limit rests on economics rather than research, its reason and its cost of change are written beside it, so the next
decision is made knowing the price.

### 6.4 The unjustified-choices register

**Every choice with no derivation, measurement or external citation has a row** in
`docs/status/unjustified-choices.md`, kept current in the same change that alters it (`CLAUDE.md` §19). If you
introduce a constant you picked because it seemed reasonable, that is fine, but it gets a row, so it can be revisited.
Marking a value `PROVISIONAL` or `PLACEHOLDER` in code without a row fails CI.

### 6.5 Tests name the requirement they verify

Every test carries a `@verifies REQ-…` tag (`CLAUDE.md` §21; header of `scripts/req-trace.ts`). A test with no
requirement to name means a requirement is missing, and the fix is to write the requirement properly, not to invent
one. Tests are written for behaviour that exists, so the report of untested requirements is an honest picture of what
is built.

---

## 7. System architecture: a guided tour

### 7.1 Hardware

| Area | In one line | Owning detail |
|------|-------------|---------------|
| Processors | Main STM32N657 (Class B; port from the [i.MX RT1062](GLOSSARY.md#imx-rt1062) not finished, `OI-FWHUB-55`) + safety STM32G071 (Class C) | `CLAUDE.md` §4.1 · `docs/reference/hardware-detail.md` |
| Storage | Industrial eMMC, [LittleFS](GLOSSARY.md#littlefs), write-protected firmware, separate UHDR and SHDR partitions | `docs/np_fw_emmc_002.md` · `docs/np_soup_lfs_001.md` |
| Connectivity | USB-C default; [Bluetooth LE](GLOSSARY.md#ble) and Wi-Fi from the hub, never the headset | `CLAUDE.md` §4.1 |
| Control hub | Cranial socket interface, [I2C](GLOSSARY.md#i2c) fan-out, PD front end | `docs/np_hw_hub_001.md` · `docs/np_fw_hub_001.md` |
| PBM tiles | Hex-tile emitter lattice with dose metering | `docs/np_hw_hextile_001.md` · `docs/np_fw_hextile_001.md` |
| EEG | Electrode network and [10-20](GLOSSARY.md#10-20-system) fit | `docs/np_hw_eegnet_001.md` |
| Shielding | Layers 1, 2, 3 and 5 plus active cancellation. **Layer 4 was deleted; never renumber** | `CLAUDE.md` §4.3 · `docs/np_emc_cav_001.md` |
| Fit | One adult size across the supported head range | `CLAUDE.md` §4.4 |
| Power | [USB-C PD](GLOSSARY.md#usb-pd) only; charger policy keyed to peak draw | `CLAUDE.md` §4.5 · `docs/np_pwr_budget_001.md` · `docs/np_ses_pwr_001.md` |
| Thermal | Bowl, sink, bezel and [CFD](GLOSSARY.md#cfd) analyses | `docs/np_therm_*_001.md` |
| Indicators | Power, in-use and fault LEDs; stealth mode never hides a safety fault | `CLAUDE.md` §4.7 |
| Manufactured artifacts | Which spec, risk register and first-article inspection exists for each | `docs/np_art_001.md` |

### 7.2 Software

| Area | Where it lives | What to know |
|------|----------------|--------------|
| Hub and safety firmware | `firmware/` | C. Safety MCU in `firmware/safety_mcu/`. Build and test: `BUILDING.md` |
| Shared real-time and crypto core | `common/npps-core` ([Rust](GLOSSARY.md#rust)) | Written **once** and reached from every platform ([JNI](GLOSSARY.md#jni), C [ABI](GLOSSARY.md#abi), [WebAssembly](GLOSSARY.md#webassembly)) (`CLAUDE.md` §22) |
| Shared app code and data | `app/NeurOneShared/`, `common/` | **One home per file**; never copy (`CLAUDE.md` §20) |
| [User interface](GLOSSARY.md#ui) | `app/NeurOneUI/` (Compose Multiplatform) | Written once for all platforms. A one-platform screen is a defect |
| Platform apps | `app/android`, `app/NeurOneUI/iosApp`, `app/NeurOneUI/desktop`, `app/NeurOneUI/web` | iOS, Android, Windows and Mac, and the browser (the React app, `app/web`, is deleted) |
| Protocol language ([NPPS](GLOSSARY.md#npps)) | `npps/grammar/`, `protocols/predefined/` | Session protocols are written in NPPS, compiled and signed (`docs/np_npps_ref_001.md`) |
| Simulator | `simulator/` | 3D helmet, session timeline, firmware in the loop (`simulator/HOWTO.md`) |
| Fleet and analytics infrastructure | `infra/`, `ci/` | SHDR fleet ingestion, warranty registry and its no-join tests |
| User-facing text | `locales/<bcp47>.json` | **Code carries only a key.** Eleven locales; the platform string files are generated (`CLAUDE.md` §17) |

Two rules from this table that catch new people:

- **Firmware renders no text.** If a user-facing string appears under `firmware/`, that is a design decision, not a
  detail.
- **No [JVM](GLOSSARY.md#jvm) code runs on the helmet.** Kotlin is companion-app code. A Kotlin, Swift, C# or TypeScript implementation of
  a cryptographic or real-time primitive needs an open item first. No copyleft ([GPL](GLOSSARY.md#gpl), [AGPL](GLOSSARY.md#agpl)) library is added.

---

## 8. Language and naming

Words carry design decisions here. The conventions document is `docs/np_conv_001.md`; the glossary is
`docs/GLOSSARY.md`: a term's first use in every document links its entry there (NP-CONV-001 §4.5).

- **UHDR / SHDR**, never "HDR" for a health record. Spell both out on first use in each document.
- **Consumer names on T1**: *Brainwave Entrainment Stimulation* (BES) and *Cortical Priming Stimulation*.
- **Never "T1 upgradeable to Pro".** "Field-upgradeable" means within a tier.
- **Targets are "targets"**, not "measured" or "only".
- **Section references are `§N` with no space**, and cross-document references name the document first:
  `` `NP-FW-HUB-001` §2.5 ``. `scripts/check-section-refs.ts` checks the form.
- **Document IDs** are `NP-<DOMAIN>-<NNN>`, and **the filename is the serial**: `NP-HW-HUB-001` lives in
  `docs/np_hw_hub_001.md`. Revisions are integers in the `**Revision:**` field only.
- **Identifier families**: open items `OI-<DOC>-<NN>`, requirements `REQ-<AREA>-<NN>`, gates such as `REG-1` or
  `EMF-1`. All are **append-only and never renumbered**: a closed item is struck through and kept, because other
  documents point at it.
- **Active-low signals end in `#`** (`docs/np_conv_001.md` §1).
- **"The principal"** in the documents is the person with final design authority (currently the CEO; see the
  front matter of `docs/np_qms_001.md`). "The principal, 2026-11-20" marks a decision made by them on that date.

---

## 9. How the work gets done

### 9.1 The document system

| Kind | Where | What it is |
|------|-------|------------|
| Controlled documents | `docs/np_*_NNN.md` (and some `.docx`) | [Design inputs](GLOSSARY.md#design-input) and outputs, under change control, indexed in the DHF |
| [DHF index](GLOSSARY.md#dhf-index) | `docs/np_dhf_001.md` | **The single maintained index** of controlled documents, gated by `scripts/check-dhf-index.ts` |
| Reference files | `docs/reference/` | Detail relocated from `CLAUDE.md`, plus long revision histories |
| Open items | `docs/status/pending-decisions.md` | Every unresolved question, by owning document |
| Decisions log | `docs/status/completed-decisions.md` | Append-only record of what was decided, when and by whom |
| [Unjustified choices](GLOSSARY.md#unjustified-choice) | `docs/status/unjustified-choices.md` | §6.4 above |
| Superseded | `docs/superseded/` | Replaced documents, retained because live decisions cite them. **Never a design input** |
| Questions for a person | `docs/human-input/` | Drafted questions for a clinical, regulatory or principal ruling. **Not decisions** until recorded |
| External-facing | `docs/external-facing/` | Every document for a party outside NeurOne; each ships in every installation package |

The three files in `docs/status/` are large. Each opens with grep recipes; use them rather than reading the file whole.

### 9.2 Revision numbers are assigned when a change merges

You **do not** hand-edit a controlled document's revision number, its history row or its DHF index cell. A pull
request adds one **[revision fragment](GLOSSARY.md#revision-fragment)** under `docs/revisions/pending/`, describing the change for each document it
touches, plus any decisions-log entry and open-item edits. The `assign-revisions` workflow numbers everything at merge.
This exists because parallel branches kept taking the same number. Read `docs/revisions/README.md` before your first
change to a controlled document; CI (`check-revision-fragments`) will tell you what you missed.

A **new** controlled document starts at its first revision by hand, with its row in the DHF index.

### 9.3 CI gates encode the rules

Almost every rule in this handbook has a script behind it in `scripts/` (named `check-*.ts`), run by the workflows in
`.github/workflows/`. The project's own motto, from `docs/np_conv_001.md`: *a convention worth writing down is worth a
script*. Each checker carries a self-test that proves it can fail. Run the gates locally before you push;
`BUILDING.md` lists the commands CI runs, so a green local run predicts a green pull request.

When a gate fails, **the gate is usually right.** Read its header comment: most explain the incident that created them.

### 9.4 Working with Claude

Much of this project's design and code is developed with Claude, and the repository is organised for that.
`CLAUDE.md` at the root is the always-loaded core: **invariants only**, each with a pointer to the file that holds the
figures and history. It is also the best single summary of the design for a human, and reading it is part of your
first week. Why each invariant reads the way it does is in `docs/reference/claude-md-revision-history.md`.
`editscripts/` holds generated document-editing scripts and is not meant for human reading.

AI-written work is held to exactly the same gates and review as anyone else's.

### 9.5 Changing a locked decision

1. Read the owning document **and** the revision history that explains why the decision is the way it is. Many
   "obvious improvements" were tried and reversed, and the record says why.
2. Raise or reopen the open item in the owning document.
3. If the decision needs a person (clinical, regulatory, the principal), draft the question in `docs/human-input/`,
   following its README. Do not act as if it were answered.
4. When decided, update the owning document and record the decision through the revision fragment's `## LOG`
   section. Never edit the decisions log directly.

### 9.6 Git and pull requests

Work on a branch and open a pull request; `main` is protected by required checks (`ci/required-checks.txt`). Keep a
pull request to one coherent change, describe what it changes, what it does **not** change, and what is still not
built. Never skip, disable or weaken a test to make CI green.

---

## 10. Ten ways to get it wrong

The commonest first-month mistakes, each with the rule it breaks:

1. **Quoting a price, cost or margin** without reading `docs/np_cost_001.md`. (§2.5)
2. **Clamping a value to fit a limit** instead of refusing it. (§4.2)
3. **Adding any path that enables stimulation** without the safety MCU. (§4.1)
4. **Putting a field in SHDR because it "seems technical"**: when in doubt, UHDR. (§5.1)
5. **Adding a test-mode or debug shortcut that weakens encryption or the presence gate.** Protection only goes up.
   (§5.3)
6. **Writing a measured-sounding claim from a target.** (§6.1)
7. **Adding a constant with no derivation and no register row**, or deleting a limit because you could not find its
   derivation. (§6.3, §6.4)
8. **Hardcoding user-facing text**, or editing a generated platform string file. (§7.2)
9. **Hand-editing a revision number, the decisions log or the open-items page.** Use the fragment. (§9.2)
10. **Renumbering anything**: an open item, a requirement, a `CLAUDE.md` section, shielding Layer 5. (§8)

---

## 11. Your first two weeks

A reading plan. Read for the shape of the reasoning, not to memorise figures.

**Days 1–2: the whole picture**

- This handbook, then `README.md` and `CLAUDE.md` in full.
- `docs/GLOSSARY.md`, skimmed, then kept open.
- `docs/np_conv_001.md` §4 to §7: how documents, identifiers and requirements work.
- `docs/revisions/README.md`: how a change gets its revision.

**Days 3–5: the product**

- `docs/np_rm_001.md` §6 and `docs/np_hfe_001.md` §4: intended use, intended users and use environments.
- `docs/reference/modality-stack.md`: what each modality does and its limits.
- `docs/reference/hardware-detail.md`: the hardware behind `CLAUDE.md` §4.
- `docs/reference/data-architecture-detail.md` and `docs/reference/consent-engine.md`: data and consent.
- `docs/reference/regulatory-strategy.md`, `docs/reference/competitive-position.md`, `docs/reference/clinical.md`:
  the market and the evidence, including what we may **not** claim.
- Run the simulator (`simulator/HOWTO.md`) and watch a predefined protocol from `protocols/predefined/`.

**Week 2: your area**

| If you work on | Read |
|----------------|------|
| Firmware | `BUILDING.md`, `docs/np_fw_hub_001.md`, `docs/np_sw_001.md`, `docs/np_sim_fw_001.md`; the safety MCU sources |
| Apps and UI | `app/NeurOneUI/BUILDING.md`, `docs/reference/engineering-rules.md`, `docs/reference/localization.md`, `docs/np_app_presence_001.md` |
| Protocols and PBM | `docs/np_npps_ref_001.md`, `docs/np_ses_pwr_001.md`, `docs/np_opt_psf_001.md` |
| Hardware and mechanical | `docs/np_art_001.md`, `docs/np_hw_hub_001.md`, `docs/np_hw_hextile_001.md`, `docs/np_hw_eegnet_001.md`, `cad/README.md` |
| [EMC](GLOSSARY.md#emc) and shielding | `docs/np_bib_emf_001.md`, `docs/np_emc_cav_001.md` |
| Quality and regulatory | `docs/np_qms_001.md`, `docs/np_qms_dc_001.md`, `docs/np_rm_001.md`, `docs/np_dhf_001.md`, `docs/np_reg_upg_001.md` |
| Privacy and security | `docs/np_priv_analysis_00*.md`, `docs/np_fw_hub_001.md` §2, `docs/np_soup_rust_001.md` |
| Commercial | `docs/np_cost_001.md` first, then `docs/reference/commercial-model.md` |

Then pick one open item in your area from `docs/status/pending-decisions.md`, read everything it cites, and talk it
through with someone. It is the fastest way to learn how decisions are actually made here.

---

## 12. Keeping this handbook current

This handbook summarises; it does not decide. When a principle summarised here changes in `CLAUDE.md` or an owning
document, update the matching paragraph here in the same change, and move the **Reflects** line at the top to the
`CLAUDE.md` revision you checked it against. Keep figures out: point to the owning file instead.
