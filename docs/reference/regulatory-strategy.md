# Regulatory Strategy

> Relocated from CLAUDE.md Rev 32 §10 to slim the always-loaded core. Authoritative content for regulatory strategy. Referenced from CLAUDE.md → Document Map.

## T1 — four markets: US, EU/EEA, UK, Canada (DECIDED by the principal, 2026-12-08)

> **[T1](../GLOSSARY.md#t1) launches in the United States, the EU/EEA (every member state at once, with Iceland, Liechtenstein and
> Norway), the United Kingdom and Canada** ([the principal](../GLOSSARY.md#the-principal), 2026-12-08, answering `OI-PRIV-85` P1 and P2; carried into
> this file on the principal's instruction the same day). Until then the strategy was the US general wellness
> policy alone. **The US route below is unchanged. The other three are named, not planned**, and their first
> question is not which route but **whether T1 is a medical device there at all**: the US general wellness policy
> is [FDA](../GLOSSARY.md#fda) enforcement discretion and has no counterpart in these markets' law. The table is an engineering reading
> for regulatory counsel to confirm; every choice in it is open under `OI-REGSTRAT-02`.

| Market | Is T1 a regulated device there? (engineering reading, unconfirmed) | If it is | If it is not |
|---|---|---|---|
| **United States** | No, while it stays within FDA's general wellness policy (intended use, low risk), as below. **Whether its electrical stimulation passes the low-risk test is open (`OI-REGSTRAT-07`)** | — | As below |
| **EU / EEA** | **Probably yes.** [EU MDR](../GLOSSARY.md#eu-mdr) (EU) 2017/745 **Annex XVI** brings brain-stimulation equipment that applies electrical currents or magnetic or electromagnetic fields penetrating the cranium into MDR scope without a medical purpose; Implementing [Regulation (EU) 2022/2346](../GLOSSARY.md#regulation-eu-20222346) sets its common specifications and, as understood here, Implementing [Regulation (EU) 2022/2347](../GLOSSARY.md#regulation-eu-20222347) places it in **Class III**. T1's [BES](../GLOSSARY.md#bes)/tACS and [tDCS](../GLOSSARY.md#tdcs) read as in scope; whether [PBM](../GLOSSARY.md#pbm), the visual and audio modalities and the [EEG](../GLOSSARY.md#eeg) bring other Annex XVI groups in is not checked (`OI-UPG-02`, `NP-REG-UPG-001` §6.5) | [CE marking](../GLOSSARY.md#ce-marking) under the MDR with a notified body, clinical data under the common specifications, the MDR's post-market duties (`NP-PMS-001` §8), an authorised representative if [NeurOne](../GLOSSARY.md#neurone) is established outside the EU; a timeline and cost unlike the US wellness route | CE marking as consumer electrical and radio equipment (the Radio Equipment Directive 2014/53/EU, the [EMC](../GLOSSARY.md#emc) and Low Voltage Directives, [RoHS](../GLOSSARY.md#rohs)), the [General Product Safety Regulation](../GLOSSARY.md#gpsr) (EU) 2023/988 (accident reporting, recalls), WEEE and the Batteries Regulation |
| **United Kingdom** | **Great Britain: not checked.** The UK [Medical Devices Regulations 2002](../GLOSSARY.md#uk-mdr-2002) have, as understood here, no counterpart to Annex XVI, so a product without a medical purpose may fall outside them; the [MHRA](../GLOSSARY.md#mhra) has proposed bringing some such products in. **Northern Ireland: as the EU** (Windsor Framework) | GB: [UKCA](../GLOSSARY.md#ukca) (or CE recognition) and MHRA registration, as for [T2](../GLOSSARY.md#t2). NI: the EU MDR, as above | GB: UKCA or CE marking as electrical and radio equipment (Electrical Equipment (Safety), EMC and Radio Equipment Regulations), general product safety law. NI: as the EU |
| **Canada** | **Not checked.** The Food and Drugs Act defines a device by its use, including modifying a body function; Canada has no published counterpart to FDA's general wellness policy as understood here. Brain stimulation intended to modify neuronal activity may be a device whatever the claims | A Medical Device Licence (Class II or above) with an MDSAP-certified [QMS](../GLOSSARY.md#qms), as for T2 | The Canada Consumer Product Safety Act (incident reporting within two days, s.14), [ISED](../GLOSSARY.md#ised) radio certification, electrical safety certification, English and French labelling |

**Consequences recorded now, open under `OI-REGSTRAT-02`:**
- **The EU/EEA (and Northern Ireland) may make T1 a Class III medical device.** That is the largest regulatory step
  in the programme, larger than T2's [510(k)](../GLOSSARY.md#510k), and the product question it raises (a T1 configuration for the EU without
  the modalities that bring it into Annex XVI, or T1 there as a device) is the principal's, after counsel. Until counsel
  answers, nothing in the EU T1 plan assumes either.
- **"Wellness" positioning and claims are US-specific.** The consumer naming below ("Brainwave [entrainment](../GLOSSARY.md#entrainment)
  stimulation") and the [FTC](../GLOSSARY.md#ftc) claims substantiation answer US law; each other market's advertising and consumer law
  needs its own review.
- **T1's post-market duties outside the US** depend on the answer per market (`NP-PMS-001` §8, `OI-PMS-05`).
- **Commercial figures are US dollars and US-only**, and T1 is gross-margin negative at every configuration
  (`CLAUDE.md` §2.1); a device route in the EU adds cost that nothing has counted.
- **The required-standards line below is the US set.** Radio approval in particular ([FCC Part 15](../GLOSSARY.md#fcc-part-15)) has a counterpart
  in each market (the Radio Equipment Directive, the UK Radio Equipment Regulations, ISED).

### T1 — United States: FDA general wellness pathway
- General wellness device (same category as Muse, sens.ai, Apollo Neuro)
- **Open since 2027-01-01 (`OI-REGSTRAT-07`): the policy covers only low-risk products, and FDA's guidance of 6 January 2026
  (section IV) gives "a neurostimulation product that claims to improve memory" as an example that is not low risk, "due to
  the risks to a user's safety from electrical stimulation".** BES, tDCS and the ear clip's [VNS](../GLOSSARY.md#vns) are electrical stimulation. The
  question for counsel is drafted, not sent: `docs/human-input/oi-regstrat-07-us-wellness-electrical-stimulation.md`
- Consumer naming: "Brainwave entrainment stimulation" (not [tACS](../GLOSSARY.md#tacs)), "Cortical priming stimulation" (not tDCS)
- Required standards: [IEC 60601-1](../GLOSSARY.md#iec-60601-1), [IEC 60601-1-2](../GLOSSARY.md#iec-60601-1-2), [IEC 60601-2-10](../GLOSSARY.md#iec-60601-2-10), [IEC 62471](../GLOSSARY.md#iec-62471), [IEC 62133](../GLOSSARY.md#iec-62133), FCC Part 15
- Cybersecurity: [SBOM](../GLOSSARY.md#sbom), vulnerability disclosure policy, documented [OTA](../GLOSSARY.md#ota) update approach
- FTC claims substantiation: 33-entry bibliography maps each marketing claim to supporting citations
  - **The [EMF](../GLOSSARY.md#emf) shielding claim is not in that bibliography.** CLAUDE.md §1 calls the 4-layer stack (5-layer before the 2026-09-23 Layer 4 deletion) the
    product's primary technical differentiator and `competitive-position.md` carries published copy for
    it, but no entry here, in `clinical.md` or in the 33-entry set covers it. The evidence record is
    **`docs/np_bib_emf_001.md` (NP-BIB-EMF-001)**, added 2026-09-15. Read it before substantiating any
    shielding claim: it establishes that a **[dB](../GLOSSARY.md#db) attenuation figure is a product-performance claim and
    never an efficacy claim**, that no shielded-vs-unshielded outcome evidence exists for any modality,
    and that the FTC has enforced against unsubstantiated EMF-protection claims (WaveShield 2003;
    sticker settlements 2011; 5G-protection warnings 2020).
  - **IEC 60601-1-2 (EMC) was added to the required-standards line above on 2026-12-10** (`OI-BIBEMF-04`,
    first half). Until then the line left it out, though `NP-REG-CVNS-001` §192 names it for the cervical
    [VNS](../GLOSSARY.md#vns) accessory. Its [IEC 61000-4-8](../GLOSSARY.md#iec-61000-4-8) power-frequency magnetic immunity clause may be what actually requires
    shielding Layer 2. **Whether it does is still open** (`OI-BIBEMF-04`, Regulatory + EE), and that item
    still **gates any proposal to remove that layer**. No [design input](../GLOSSARY.md#design-input) carries the standard yet: `NP-DT-001`
    has a row for each of the other five on the line (`DI-REG-01` to `-05`) and none for it (`OI-EMCCAV-05`).

## T2 — four markets: US, EU/EEA, UK, Canada (DECIDED by the principal, 2026-12-08)

> **T2 launches in the United States, the EU/EEA (every member state at once, with Iceland, Liechtenstein and
> Norway), the United Kingdom and Canada** (the principal, 2026-12-08, answering `OI-PRIV-85` P1 and P2,
> `docs/human-input/oi-priv-85-warranty-retention-periods.md` §2). Until then the strategy was the FDA 510(k)
> alone, and `NP-PMS-001` §8 said EU CE marking was not in it. **The US route below is unchanged. The other three
> are named, not planned:** the table gives the route each market has in law, as an engineering reading for
> regulatory counsel to confirm, and every choice inside a route (classification, conformity-assessment route,
> notified or approved body, representatives, clinical evidence, timeline, budget) is open under `OI-REGSTRAT-01`.

| Market | Route in law (engineering reading, unconfirmed) | What the route needs that the US plan does not have | Open |
|---|---|---|---|
| **United States** | FDA 510(k), as below | — | As below |
| **EU / EEA** | CE marking under the Medical Device Regulation (EU) 2017/745: classification by its Annex VIII rules (an active therapeutic device that delivers energy reads as Class IIa, or IIb where the delivery is potentially hazardous, Rule 9), conformity assessment with a notified body (Annexes IX to XI), technical documentation (Annexes II and III) | A clinical evaluation under Art. 61 and Annex XIV, where equivalence to another manufacturer's device needs access to its data, so the 510(k) predicate argument does not carry over; a person responsible for regulatory compliance (Art. 15); an EU authorised representative if NeurOne is established outside the EU (Art. 11); [UDI](../GLOSSARY.md#udi) and [EUDAMED](../GLOSSARY.md#eudamed) registration; a post-market surveillance plan, [PSUR](../GLOSSARY.md#psur) and vigilance (Art. 83 to 92, `NP-PMS-001` §8) | Class per modality and for the system; the notified body; the clinical evidence; whether T1's Annex XVI question (`OI-UPG-02`) changes how T1 and T2 are presented together |
| **United Kingdom** | **Great Britain:** UKCA marking under the UK Medical Devices Regulations 2002 through a UK approved body, with registration with the MHRA; GB has accepted CE-marked devices for a transition period whose end date is to be confirmed. **Northern Ireland:** the EU MDR applies (Windsor Framework): CE marking, with [UKNI](../GLOSSARY.md#ukni) where a UK notified body is used | A UK Responsible Person if NeurOne is established outside the UK; MHRA registration; GB post-market surveillance and vigilance requirements | Whether to rely on CE recognition in GB or seek UKCA; the approved body; NI handled with the EU |
| **Canada** | A Medical Device Licence from Health Canada under the Medical Devices Regulations (SOR/98-282) for a Class II to IV device (classification by Schedule 1), with a quality system certified under [MDSAP](../GLOSSARY.md#mdsap); an establishment licence for importers and distributors | MDSAP certification of the [ISO 13485](../GLOSSARY.md#iso-13485) QMS; English and French labelling; mandatory problem reporting and recall (ss.59 to 65) | The class; the MDSAP auditing organisation; who imports |

**Consequences recorded now, open under `OI-REGSTRAT-01`:**
- **The $2–5M budget and the 18–36 month timeline below are the US 510(k)'s.** Nothing costs or schedules the
  other three; their certification, clinical evidence, representatives and audits are uncosted.
- **The T2 clinical cloud is specified as [HIPAA](../GLOSSARY.md#hipaa), [FHIR](../GLOSSARY.md#fhir) R4 and US** (`CLAUDE.md` §3). In the EU/EEA, the UK and
  Canada the same service falls under the [GDPR](../GLOSSARY.md#gdpr), the [UK GDPR](../GLOSSARY.md#uk-gdpr) and the [DPA 2018](../GLOSSARY.md#data-protection-act-2018), and [PIPEDA](../GLOSSARY.md#pipeda) with provincial
  health-information laws; `NP-LEGAL-BAA-001` is a US instrument (`OI-PRIV-99`).
- **Post-market surveillance becomes active in four regimes:** `NP-PMS-001` §8 is no longer a forward reference.
- **Commercial figures are US dollars and US-only** (`docs/reference/commercial-model.md`); no price is set
  for any other market (`CLAUDE.md` §2).
- **The warranty registry's retention periods are asked of counsel for all four markets** (`OI-PRIV-85`).

### T2 — United States: FDA 510(k)
- Modular predicate: [TMS](../GLOSSARY.md#tms) (NeuroStar K083538, BrainsWay K122288) + tACS (Soterix K142485, Neuroelectrics K173185) + [cervical VNS](../GLOSSARY.md#tcvns) (electroCore gammaCore K163334, K173323)
  - **Four of these six numbers are not the devices named** (`OI-REGSTRAT-03`). On accessdata.fda.gov (read
    2026-12-21), K163334 is a hemodynamic monitor (LiDCO), K173323 a vascular closure clip (LeMaitre) and K173185 a
    pedicle screw system (CTL Medical), and K142485 returns no record. Only the TMS pair is right. An applicant search of
    FDA's 510(k) and De Novo data finds no tACS or tDCS device from Soterix or Neuroelectrics, so the tACS leg may need
    another predicate, not a corrected number. The numbers are left as cited: which predicate or pathway replaces them is
    Regulatory's, and one change then corrects every occurrence (`OI-REGSTRAT-03` (1) and (5)).
  - **The third leg is cervical VNS, not [taVNS](../GLOSSARY.md#tavns)**, as this line said until 2026-12-21. FDA's
    decision summary for gammaCore's De Novo grant, DEN150048, gives its intended use as non-invasive
    [vagus nerve](../GLOSSARY.md#cn-x) stimulation "on the side of the neck". That is the T2 cervical accessory
    (`NP-REG-CVNS-001`), not T1's auricular clip.
- Timeline: 18–36 months from T1 launch, $2–5M budget (the 510(k) only; the EU/EEA, UK and Canadian routes are not in it)
- **QMS ([21 CFR Part 820](../GLOSSARY.md#21-cfr-part-820) / ISO 13485:2016): ESTABLISHED at company formation 2026-05-13** — NP-QMS-001 Rev 1 (manual), NP-DHF-001 Rev 1 ([DHF index](../GLOSSARY.md#dhf-index)), NP-QMS-DC-001 Rev 1 (design controls), NP-RM-001 Rev 1 (risk management), NP-SW-001 Rev 1 ([IEC 62304](../GLOSSARY.md#iec-62304) SW plan), NP-QMS-CAPA-001 Rev 1 ([CAPA](../GLOSSARY.md#capa) procedure). All pre-formation design documents retroactively entered under change control. See Issue #33.
- Pre-Submission (Q-Sub) meeting with FDA at ~Month 20: free, prevents filing on avoidable grounds
- IEC 62304 software classification: [Safety MCU](../GLOSSARY.md#safety-mcu) → **Class C** · [Main processor](../GLOSSARY.md#main-processor) → **Class B** · App → **Class B** — formalized in NP-SW-001 Rev 1
- Clinical data: required for TMS modality; seeded T2 units into research institutions (Years 2–3) generate this data
- [Human factors engineering](../GLOSSARY.md#hfe) (FDA 2016 HFE Guidance): URRA + formative + summative testing — governed by NP-HFE-001 (planned Month 9)

## T1 → T2 transition — how a unit crosses the tier line (added 2026-09-23, `OI-TACSDRV-06`; DECIDED 2026-09-23)

> **DECIDED by the principal, 2026-09-23: (a) new unit** (`NP-REG-UPG-001` Rev 2 §7.0). **No unit ever
> crosses the tier line.** A T2 is built, accepted, labelled and UDI-marked as T2, and a T1 is a
> wellness unit for its whole life. Rows (b) and (c) below are now of record only. Three reasons were
> given: the modules a purchaser bought carry over to their T2; the regulatory issues of (b) and (c)
> are avoided; and a T1 owner cannot assemble T2 capability part by part to get round the T1 → T2
> price differential. **Three regulatory consequences follow, set out in `NP-REG-UPG-001` §7.4–§7.5:**
>
> 1. **Carried modules become 510(k) components.** Until counsel answers Q2 (now *on what
>    conditions*, not *whether*), every module that can carry over is a **tier-common part number
>    built under the QMS from first production** (`OI-UPG-04`). The **A13** clip is the sharpest case,
>    because on T2 it feeds A14's cardiac interlock.
> 2. **A T1-identity unit never enables a T2 modality or unlocks a T2 feature** (`REQ-UPG-01`), and
>    the [tier identity](../GLOSSARY.md#tier-identity) is written once, at manufacture (`REQ-UPG-02`). Without that, a [T2-D](../GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) tile, the
>    [cervical VNS](../GLOSSARY.md#tcvns) accessory or the [qEEG](../GLOSSARY.md#qeeg) cap on a T1 unit is the unwitnessed transition of row (c).
>    **The firmware gate exists (2026-09-24, `NP-REG-UPG-001` §7.7) and is not yet in force.** The
>    safety MCU withholds every T2 enable line unless its signed [OTP](../GLOSSARY.md#otp) identity is T2. The image carries
>    a placeholder key, so every unit is T1 until `OI-UPG-08`. The software-feature gate does not
>    exist (`OI-UPG-01`).
>    **Since 2026-12-30 (decision log, 2026-12-30):** a separate applicator, not a T2-D tile, delivers 1170 nm. `REQ-UPG-01` is
>    unchanged: a home unit never enables it. Where the applicator plugs in is not decided.
> 3. **Promotion.** T1 is never presented as upgradeable to a medical device. *"Your modules carry
>    over to Pro"* is not published until counsel has answered Q1 and Q2.
>
> **Counsel's list is now four questions (Q1, Q2, Q6, Q7).** Q3–Q5 are withdrawn.


**Nothing above said how a T1 unit becomes a T2 unit, and the answer is a regulatory one.** T1 sits
under FDA's general wellness policy, which is enforcement discretion keyed to **intended use**. It is
not a statutory exemption, whatever the shorthand "FDA-exempt" suggests. In the US, T2 is a 510(k) device. So
every upgrade model is an answer to *"when, and by whose act, does a wellness product become a device
intended for a medical purpose?"* The analysis is **`docs/np_reg_upg_001.md` (NP-REG-UPG-001) §6**.
It is an engineering reading, not a regulatory opinion:

| Model | Regulatory consequence, in one line |
|---|---|
| **(a) New unit** (trade-in or second purchase) — **DECIDED 2026-09-23** | No transition happens in the field. Each T2 is built, accepted, labelled and UDI-marked as T2. T1 promotion must not present T1 as upgradeable to a medical device. The residual question is whether T1-released parts may carry over into a T2 |
| **(b) Service conversion** | Manufacturing, not servicing: **depot only**, never a Tier B partner. The 510(k) must cover converted units, and the conversion needs process validation. **Every T1 unit would need DHR-grade build history from day one**, whether or not it is ever converted. It must be a Pre-Submission question |
| **(c) User-installed parts** | The user creates the medical device outside any manufacturing control. It cannot deliver T2 anyway: the tACS driver, the 21-channel ADS1299 bank, the T2 power path and the TMS window are factory-only |

**Four questions for counsel** (Q1, Q2, Q6 and Q7 of `NP-REG-UPG-001` §6.6; Q3–Q5 were withdrawn when (a)
was decided) join the **existing RISK-03 engagement** (GitHub Issue #5), per `NP-REG-PBM1064-001` §1's
single-engagement rule. That is `OI-UPG-02`. One of them, Q6, reaches beyond the upgrade question: **EU MDR
Annex XVI** may bring non-medical brain-stimulation equipment, and so T1, into MDR scope in the EU, and
**Article 16** would make any partner that converts units the manufacturer. Since 2026-12-08 the EU/EEA is a
T1 and a T2 market (above); T1's EU status turns on that question (`OI-REGSTRAT-02`).

**Needed under every model:** a tier identity the device can check. T2-D tiles, the cervical VNS
accessory and possibly the qEEG cap fit interfaces every T1 unit has, so physical absence does not
stop them. *(Since 2026-12-30 the 1170 nm laser is a separate applicator, not a T2-D tile. Where it plugs in is not decided, so
physical absence is not assumed to stop it either.)* `OI-UPG-01` extends `NP-PWRSRC-001` D-9's device-bound entitlement to modality gating.
**Since the decision it is a requirement, `REQ-UPG-01`.** *(2026-09-24:* the firmware half is built
(`NP-REG-UPG-001` §7.7). A signed, UID-bound record in the safety MCU's OTP decides the tier, the [MCU](../GLOSSARY.md#mcu)
withholds every T2 enable line on a unit that is not T2, and `NP_PROTO_FLAG_T2_TIER` is read by
nothing. **It is not in force:** the authority key is a placeholder, so every unit is T1 until the key
ceremony and the programming step exist (`OI-UPG-08`). The app's software-feature gate is not built.*)*
