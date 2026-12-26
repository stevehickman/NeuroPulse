# Question for regulatory counsel: OI-REGSTRAT-01, OI-REGSTRAT-02 and OI-UPG-02, is T1 a medical device outside the US, how is each T2 modality classed, and what bodies, representatives, marks and languages each market needs

**Status:** DRAFT, not sent. Drafted 2026-12-10 as one request to regulatory counsel for three [open items](../GLOSSARY.md#open-item). F1 to F3 (§4.1)
are for [the principal](../GLOSSARY.md#the-principal) before it is sent. It proposes no route, class, timeline or budget, and every legal statement in
it is an engineering reading for counsel to confirm. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1597](https://github.com/stevehickman/NeuroPulse/issues/1597) (`OI-REGSTRAT-01`) and
[#1598](https://github.com/stevehickman/NeuroPulse/issues/1598) (`OI-REGSTRAT-02`). `OI-UPG-02` is tracked under
[#390](https://github.com/stevehickman/NeuroPulse/issues/390) (the [T1](../GLOSSARY.md#t1) → [T2](../GLOSSARY.md#t2) decisions), and the RISK-03 engagement it is
routed to under [#5](https://github.com/stevehickman/NeuroPulse/issues/5).

**From:** [NeurOne](../GLOSSARY.md#neurone) Systems Engineering (`OI-REGSTRAT-01`, `OI-REGSTRAT-02` and `OI-UPG-02` in
`docs/status/pending-decisions.md`; `NP-REG-UPG-001` Rev 15 §6.5, §6.6). Drafted 2026-12-10 from
`docs/reference/regulatory-strategy.md`, which records the markets the principal chose on 2026-12-08.

**To:** regulatory counsel (no name assigned), through the principal, for D1 to D4, M1 to M4, E1 to E4 and UPG-Q1,
UPG-Q2, UPG-Q6 and UPG-Q7 (§4.2 to §4.5), with:
- the principal, before it is sent, on F1 to F3 (§4.1: which engagement asks, where NeurOne is established, whether the
  upgrade questions are asked for each market), and after counsel on the product question a device answer for T1 in the
  EU would raise (`OI-REGSTRAT-02` (2));
- the CEO on `OI-UPG-02`, whose decision owner is "Regulatory + CEO", and who commissions the RISK-03 engagement
  (`docs/human-input/oi-risk2-04-counsel-engagement.md`);
- the Regulatory Lead (post unfilled), who records the answers.

**Response needed:** from the principal, F1 to F3 before sending. From counsel, for each question and each market: the
answer, the instrument and provision it rests on (`CLAUDE.md` §18 wants a source for every class and figure), what it
assumes about NeurOne or the product, and anything that would change it. A name, role and date for each answer.

## 1. The question

On 2026-12-08 the principal decided that T1 and T2 both launch in the United States, the EU/EEA (every member state at
once, with Iceland, Liechtenstein and Norway), the United Kingdom and Canada (answering `OI-PRIV-85` P1 and P2;
`docs/reference/regulatory-strategy.md` "T1 — four markets" and "T2 — four markets"). Until then the regulatory plan was
the US alone: [FDA](../GLOSSARY.md#fda)'s general wellness policy for T1 and a [510(k)](../GLOSSARY.md#510k) for T2. The strategy file now names a route for each new
market, as an engineering reading for counsel to confirm. Nothing inside those routes is chosen.

Three open items wait on counsel:
- **`OI-REGSTRAT-02`:** whether T1 is a medical device in the EU/EEA, the UK and Canada at all. Its US route is FDA
  enforcement discretion keyed to intended use, not a statutory exemption (`NP-REG-UPG-001` §6.1), and the strategy file
  records that it has no counterpart in these markets' law.
- **`OI-REGSTRAT-01`:** T2's class, bodies and representatives in the same three markets.
- **`OI-UPG-02`:** the four questions `NP-REG-UPG-001` §6.6 already routes to counsel about the T1 → T2 decision (a new
  unit, with module carry-over). One of them, UPG-Q6, is the EU half of `OI-REGSTRAT-02`.

This request asks the parts of the three items that only counsel can answer and that the later decisions wait on. It
asks nothing about timeline or cost: those follow the answers (`OI-REGSTRAT-01` (6), `OI-REGSTRAT-02` (6)).

Plain form: **outside the US, is the Home helmet a medical device, how is each Pro modality classed, and which bodies,
representatives, marks and languages does each market need?**

## 2. What is known (read on `main`, 2026-12-10)

### 2.1 The product

T1 (NeurOne Home) has 8 modalities and T2 (NeurOne Pro) 11 (`CLAUDE.md` §1). **T2 is a new unit, never a conversion:**
each T2 is built, accepted, labelled and UDI-marked as T2, and the modules a T1 owner bought carry over to the T2 they
buy (`NP-REG-UPG-001` §7.0, `REQ-UPG-03`). T1's configurations differ by modality, from [Core (EEG only)](../GLOSSARY.md#core--eeg-only) up (`CLAUDE.md`
§2). [Pro Full](../GLOSSARY.md#pro-full) adds the [TMS](../GLOSSARY.md#tms) applicator to [Pro Entry](../GLOSSARY.md#pro-entry) (`NP-REG-UPG-001` §7.1 (3)).

| # | T1 modality | What it does (`CLAUDE.md` §3; `docs/reference/modality-stack.md` "T1 — 8 modalities") |
|---|---|---|
| ① | [PBM](../GLOSSARY.md#pbm) transcranial | Red and [near-infrared](../GLOSSARY.md#nir) [LEDs](../GLOSSARY.md#led) (660–670 and 808–830 nm) on tiles against the scalp. A 1064 nm LED module is an accessory |
| ② | PBM intranasal | 660 and 808–830 nm light from a probe in each nostril, worn with a [hygiene sleeve](../GLOSSARY.md#hygiene-sleeve) |
| ③ | [EEG](../GLOSSARY.md#eeg) [neurofeedback](../GLOSSARY.md#neurofeedback) | 8-channel recording from the scalp. It measures and delivers no energy; it drives the closed loop |
| ④ | [BES](../GLOSSARY.md#bes) / [tACS](../GLOSSARY.md#tacs) ("Brainwave Entrainment Stimulation") | Alternating current through scalp electrodes: 0.5–40 Hz, at most 1 mA, [charge-balanced](../GLOSSARY.md#charge-balanced-biphasic) |
| ⑤ | [tDCS](../GLOSSARY.md#tdcs) ("[Cortical Priming Stimulation](../GLOSSARY.md#cortical-priming-stimulation)") | Direct current through scalp electrodes: 0.1–2 mA, 30 s ramps, at most 3 electrode pairs |
| ⑥ | [VNS](../GLOSSARY.md#vns) + [HRV](../GLOSSARY.md#hrv) + HRV [biofeedback](../GLOSSARY.md#biofeedback) | Electrical stimulation of the auricular branch of the [vagus nerve](../GLOSSARY.md#cn-x) by an ear clip, with heart-rate sensing ([PPG](../GLOSSARY.md#ppg)) in the same clip |
| ⑦ | Neural audio [entrainment](../GLOSSARY.md#entrainment) | Over-ear [planar magnetic drivers](../GLOSSARY.md#planar-magnetic-driver) and [bone conduction](../GLOSSARY.md#bone-conduction) at the mastoid: beats, tones and noise |
| ⑧ | Visual stimulation | Goggles with 108 [micro-LEDs](../GLOSSARY.md#micro-led) per lens (660 and 808–830 nm): photic driving, [EMDR](../GLOSSARY.md#emdr) alternation and near-infrared retinal light ([IRLT](../GLOSSARY.md#irlt)). The protocol compiler refuses IRLT until the RISK-03 opinion clears it (`OI-NPPS-IRLT-01`) |

| T2 addition | What it does (`CLAUDE.md` §3; `docs/reference/modality-stack.md` "T2 additions") |
|---|---|
| 21-channel [qEEG](../GLOSSARY.md#qeeg) (wet gel cap) | Full [10-20](../GLOSSARY.md#10-20-system) recording with targeting and reference sites. The same cap carries the [HD-tDCS](../GLOSSARY.md#hd-tdcs) electrodes |
| Focal figure-8 TMS | Magnetic pulses of 0.1–0.5 T, [rTMS](../GLOSSARY.md#rtms) and [theta burst](../GLOSSARY.md#tbs), through a non-conductive window in the shell |
| 1170 nm deep PBM | Laser diodes, at most 1,000 mW/cm², temperature-stabilised, aimed at 35–40 mm depth |
| Clinical tACS | Alternating current up to 4 mA on 21 channels, arbitrary waveform |
| sLORETA-guided HD-tDCS | Direct current through a 4×1 ring of 3.5 mm Ag/AgCl cap electrodes, placed from a source map the software computes |
| [Cervical VNS](../GLOSSARY.md#tcvns) (accessory) | Electrical stimulation of the cervical vagus through gel electrodes on the neck, over the carotid sheath. A cardiac rhythm interlock cuts it (`CLAUDE.md` §4.2) |
| Software | A clinical cloud that holds health data only as ciphertext, [FHIR](../GLOSSARY.md#fhir) R4, [LSL](../GLOSSARY.md#lsl), a scripting [API](../GLOSSARY.md#api) and an anonymized session tag |

The US 510(k) plan rests on a modular predicate: TMS, tACS and electroCore VNS clearances (`regulatory-strategy.md` "T2
— United States"). The TMS predicates are prescription devices, and T2's prescription status is open (`NP-REG-UPG-001`
§6.1, UPG-Q7). The US consumer names of ④ and ⑤ answer US law only (`regulatory-strategy.md` "T1 — United States";
"Consequences recorded now").

### 2.2 What the record reads, per market (every entry the record's reading, unconfirmed)

| Market | T1 (`regulatory-strategy.md` T1 table) | T2 (`regulatory-strategy.md` T2 table) |
|---|---|---|
| **EU/EEA** | **Probably a device.** MDR Annex XVI brings brain-stimulation equipment that applies electrical currents or magnetic or electromagnetic fields through the cranium into scope without a medical purpose. Implementing [Regulation (EU) 2022/2346](../GLOSSARY.md#regulation-eu-20222346) sets its common specifications, and 2022/2347 is understood to place it in Class III. ④ and ⑤ read as in scope; whether PBM, the visual and audio modalities and the EEG bring other Annex XVI groups in is not checked (also `NP-REG-UPG-001` §6.5 point 1) | [CE marking](../GLOSSARY.md#ce-marking) under the MDR with a notified body (Annexes IX to XI). Classification by Annex VIII: an active therapeutic device that delivers energy reads as Class IIa, or IIb where the delivery is potentially hazardous (Rule 9). A person responsible for regulatory compliance (Art. 15); an authorised representative if NeurOne is established outside the EU (Art. 11); [UDI](../GLOSSARY.md#udi) and [EUDAMED](../GLOSSARY.md#eudamed) |
| **Northern Ireland** | As the EU (Windsor Framework) | The [EU MDR](../GLOSSARY.md#eu-mdr): CE marking, with [UKNI](../GLOSSARY.md#ukni) where a UK notified body is used |
| **Great Britain** | **Not checked.** The [UK MDR 2002](../GLOSSARY.md#uk-mdr-2002) have, as understood here, no counterpart to Annex XVI, so a product without a medical purpose may fall outside them. The [MHRA](../GLOSSARY.md#mhra) has proposed bringing some such products in | [UKCA](../GLOSSARY.md#ukca) under the UK MDR 2002 through a UK approved body, with MHRA registration. GB accepts CE-marked devices for a transition period whose end date is to be confirmed. A UK Responsible Person if NeurOne is established outside the UK |
| **Canada** | **Not checked.** The Food and Drugs Act defines a device by its use, including modifying a body function, and has no published counterpart to the wellness policy as understood here. Brain stimulation meant to modify neuronal activity may be a device whatever the claims | A Medical Device Licence under SOR/98-282 for a Class II to IV device, classed by Schedule 1, with an MDSAP-certified quality system; an establishment licence for importers and distributors; English and French labelling |

### 2.3 Where NeurOne is established: not recorded

The strategy file and `NP-PMS-001` §8 write each representative as needed "if NeurOne is established outside" the
market. No document says where it is established. The quality system was set up at company formation on 2026-05-13
under [21 CFR 820](../GLOSSARY.md#21-cfr-part-820) and [ISO 13485:2016](../GLOSSARY.md#iso-13485) (`regulatory-strategy.md` "T2 — United States"), which does not say where. F2 asks
the principal.

### 2.4 The upgrade questions already routed to counsel (`OI-UPG-02`)

`NP-REG-UPG-001` §6.6 lists seven questions for counsel. Since the principal chose a new unit on 2026-09-23 (§7.0), Q3
to Q5 are withdrawn and Q1, Q2, Q6 and Q7 remain (§6.6; `regulatory-strategy.md` "T1 → T2 transition"). This request
calls them **UPG-Q1, UPG-Q2, UPG-Q6 and UPG-Q7**. The RISK-03 brief, `NP-REG-PBM1064-001`, numbers its own questions Q1
to Q18 for the same engagement, with Q13 reserved for IRLT (`oi-risk2-04-counsel-engagement.md` §3, §4), so a bare "Q1"
would name two questions in one instruction. This request's own questions use the letters F, D, M and E.

### 2.5 The engagement

The RISK-03 engagement (GitHub #5) is not commissioned: `oi-risk2-04-counsel-engagement.md` is DRAFT, not sent, and
says "the existing instruction" is a draft only (§3). `NP-REG-PBM1064-001` §1 asks that new scope join that engagement
rather than open a parallel one, and `NP-REG-UPG-001` §6.6 follows the rule. On 2026-12-08 the principal made one
exception: the warranty retention questions went to privacy and consumer-law counsel (`OI-PRIV-85` P3).

## 3. What the answers change

| Answer | What it changes |
|---|---|
| **T1 is a device in the EU/EEA and Northern Ireland, Class III as the record reads** | The largest regulatory step in the programme, larger than T2's 510(k) (`regulatory-strategy.md`, T1 consequences). The principal's product question follows: T1 there as a device, or an EU configuration without the modalities that bring it in (`OI-REGSTRAT-02` (2)). The MDR's post-market duties apply from T1's first EU sale (`NP-PMS-001` §8). Nothing in the EU T1 plan assumes either answer |
| **T1 is not a device in a market** | The consumer-product route applies there, with its own reporting duties (`NP-PMS-001` §8; `OI-REGSTRAT-02` (3), not asked here) |
| **Which modalities bring T1 in (D1 to D4)** | Whether a configuration without them can be sold in that market. The configurations already differ by modality (`CLAUDE.md` §2) |
| **T2's class per market (M1 to M4)** | The conformity-assessment route and body (E1), the post-market report or [PSUR](../GLOSSARY.md#psur) cadence (`NP-PMS-001` §8) and the clinical evidence needed (`OI-REGSTRAT-01` (3), not asked here) |
| **Where NeurOne is established (F2) and E2** | Which representatives must be appointed before the first unit is placed on each market |
| **GB's mark (E3)** | Whether Great Britain needs a certificate of its own |
| **Languages (E4)** | The label, the [instructions for use](../GLOSSARY.md#ifu) and, if the app's screens count as labelling, the app's locales. These are eleven today (`CLAUDE.md` §17), chosen as languages, not markets (`OI-PRIV-85` §2). Of the EU/EEA's official languages only English and French have a locale, beside a Latin American Spanish (`es-419`) |
| **UPG-Q1 and UPG-Q2** | Whether "your modules carry over to Pro" may be published (held until Q1 and Q2 are answered, `NP-REG-UPG-001` §7.4 (8)); whether a tier-common part number under the [QMS](../GLOSSARY.md#qms) meets the release conditions (`OI-UPG-04`); and the A13 clip, which on T2 feeds the cervical VNS cardiac interlock (§7.4 (5) (iii)) |
| **UPG-Q7** | Whether T2 is prescription-use, which decides whether a T1 owner is even T2's buyer (`NP-REG-UPG-001` §7.2) |

## 4. Questions

### 4.1 For the principal, before sending (F1 to F3)

**F1. Which engagement asks these questions?**
- **A. Join the RISK-03 regulatory engagement (GitHub #5) as one instruction (recommended).** It is what
  `NP-REG-PBM1064-001` §1 asks, and `NP-REG-UPG-001` §6.6 already routes `OI-UPG-02` there. *Cost:* it waits until that
  engagement is commissioned (`OI-RISK2-04`, DRAFT, not sent), and counsel chosen for PBM [irradiance](../GLOSSARY.md#irradiance) may need colleagues
  who practise in the EU, the UK and Canada.
- **B. A separate market-access engagement for D, M and E, with the UPG questions left with RISK-03.** *Cost:* D1 and
  UPG-Q6 point 1 are one question (is T1 within the MDR), which two engagements would answer twice or split. It is a
  second instruction to manage, as `OI-PRIV-85` P3 already made one.
- **C. Another choice you name.**

**F2. Where is NeurOne established?** The country, and that of any other entity that will place units on these
markets. E2 turns on it, and no document records it (§2.3).

**F3. Are UPG-Q1 and UPG-Q2 asked for each market?** Both were written for the US: the general wellness position and
the components of a 510(k) device. Since 2026-12-08 the carry-over promise (`REQ-UPG-03`) holds in four markets.
- **A. Ask them for each market (recommended).** A carried T1 module becomes part of a T2 wherever T2 is sold, and in
  the EU its first sale may be under Annex XVI or consumer law rather than under a wellness policy.
- **B. Ask them for the US only, as written.**

### 4.2 T1: is it a medical device, and which modalities bring it in (D1 to D4; `OI-REGSTRAT-02` (1), UPG-Q6 point 1)

- **D1. EU/EEA, with Northern Ireland.** Is T1 within the EU MDR, through Annex XVI or otherwise? If so, which
  modalities bring it in, which Annex XVI group each falls in, and which class follows (the record reads Class III
  through Implementing [Regulation (EU) 2022/2347](../GLOSSARY.md#regulation-eu-20222347), unconfirmed)? Does Northern Ireland follow the EU answer (the record
  reads yes)?
- **D2. Great Britain.** Is T1 a medical device under the UK MDR 2002, sold with no medical purpose? The record reads that
  the UK MDR have no Annex XVI counterpart and that the MHRA has proposed bringing some such products in. Is any such
  change in force, or expected before launch?
- **D3. Canada.** Is T1 a device under the Food and Drugs Act? The record reads that the definition turns on use,
  including modifying a body function, so wellness claims may not take a brain stimulator outside it. If it is a device,
  which class does Schedule 1 give?
- **D4. Configurations and claims.** In a market where only some modalities bring T1 in: would a configuration without
  them be outside the device regime? Do the claims, the consumer names or the closed loop (EEG-adaptive stimulation)
  change the answer? D4 is what the principal needs for `OI-REGSTRAT-02` (2); the product choice itself is not asked.

For counsel to fill in (one cell per market: device or not, and, where a device, the group or class and the provision):

| T1 modality | EU/EEA and Northern Ireland | Great Britain | Canada | The record's reading |
|---|---|---|---|---|
| ① PBM transcranial | | | | Not checked |
| ② PBM intranasal | | | | Not checked |
| ③ EEG neurofeedback | | | | Not checked |
| ④ BES / tACS | | | | EU: in scope of Annex XVI (unconfirmed) |
| ⑤ tDCS | | | | EU: in scope of Annex XVI (unconfirmed) |
| ⑥ VNS + HRV (auricular) | | | | Not checked |
| ⑦ Neural audio entrainment | | | | Not checked |
| ⑧ Visual stimulation | | | | Not checked |
| T1 as sold (each configuration) | | | | EU: probably a device, Class III (unconfirmed) |

### 4.3 T2: the class of each modality and of the system (M1 to M4; `OI-REGSTRAT-01` (1))

- **M1. EU MDR Annex VIII.** The class and rule for each T2 addition, and for T1's eight modalities as part of a T2. The
  record reads Rule 9 for active therapeutic devices that deliver energy (IIa, or IIb where potentially hazardous),
  unconfirmed. It has no reading for the qEEG, the 1170 nm laser or the software.
- **M2. UK MDR 2002.** The same for Great Britain. Northern Ireland follows M1 on the record's reading.
- **M3. Canada, Schedule 1.** The same. The record reads only "Class II to IV".
- **M4. The system.** Is T2 classed as one device, or as a system whose parts are classed separately (the cervical VNS
  accessory, the qEEG cap, the TMS applicator, the 1170 nm module, carried T1 modules)? Is the software ([sLORETA](../GLOSSARY.md#sloreta)
  targeting, the clinical cloud, LSL, the scripting API) a device, or part of one, and of which class? Do Pro Entry and
  Pro Full differ?

For counsel to fill in (class and rule per market):

| T2 part | EU/EEA (Annex VIII) | Great Britain (UK MDR 2002) | Canada (Schedule 1) | The record's reading |
|---|---|---|---|---|
| 21-channel qEEG | | | | None |
| Focal figure-8 TMS | | | | EU: Rule 9, IIa or IIb (unconfirmed) |
| 1170 nm deep PBM (laser) | | | | None |
| Clinical tACS | | | | EU: Rule 9, IIa or IIb (unconfirmed) |
| sLORETA-guided HD-tDCS | | | | EU: Rule 9, IIa or IIb (unconfirmed) |
| Cervical VNS accessory | | | | EU: Rule 9, IIa or IIb (unconfirmed) |
| T1's eight modalities on a T2 | | | | None |
| Software | | | | None |
| The system (Pro Entry, Pro Full) | | | | Canada: Class II to IV (unconfirmed) |

### 4.4 Bodies, representatives, marking and languages (E1 to E4; `OI-REGSTRAT-01` (2), (4), (5), (10), `OI-REGSTRAT-02` (7))

- **E1. Conformity-assessment bodies.** For the classes in M (and in D, where T1 is a device): which
  conformity-assessment route applies, and what designation a notified body (EU), a UK approved body (GB) and an [MDSAP](../GLOSSARY.md#mdsap)
  auditing organisation (Canada) must hold. Can one body cover T1 and T2, and Northern Ireland with the EU? Does the
  MDSAP audit also serve the other markets' quality-system needs? Counsel is not asked to choose a body.
- **E2. Representatives and operators.** Given F2: which of the EU authorised representative (MDR Art. 11), the person
  responsible for regulatory compliance (Art. 15), the UK Responsible Person and the Canadian importer and establishment
  licence NeurOne needs, per tier, before the first unit is placed on each market. Where T1 is not a device, its
  consumer-law counterparts belong to the consumer route (`OI-REGSTRAT-02` (3)), not asked here.
- **E3. Great Britain's mark.** For T2, and for T1 if D2 makes it a device: rely on CE recognition or seek UKCA? The
  record reads that GB accepts CE-marked devices for a transition period whose end date is to be confirmed. What is the
  end date, as counsel understands it, and what does each choice require (a second certificate, a UK approved body)?
- **E4. Languages.** For each market and tier: which languages the label, the instructions for use and safety notices
  must be in (Canada English and French, as recorded; each EU/EEA state's own rule; Great Britain). May the
  instructions be given electronically? Do the app's screens count as labelling, so that they must be in those
  languages too?

### 4.5 The upgrade questions (`OI-UPG-02`), as `NP-REG-UPG-001` §6.6 states them

Under F3 A each is asked for each market: "general-wellness position" then reads as T1's status there (D1 to D3), and
"510(k) device" as the T2 device there.

- **UPG-Q1.** Does a T1 built on a shared chassis, with tooled positions for T2 parts but none populated, or promoted as
  part of a platform with a cleared T2, put T1's general-wellness position at risk? (a) Does promoting module carry-over
  to Pro (§7.4 (8)) do so? (b) May a per-session supervision assertion (`OI-PWRSRC-04`) ever let a T2-tier protocol
  built only from T1 modalities run on a T1-identity unit (§7.5 note)?
- **UPG-Q2.** The principal has decided that T1 modules carry over to a T2 unit (§7.0). On what conditions may a
  T1-released module become a component of a 510(k) device? Does a tier-common part number, released under the QMS from
  first production (§7.4 (5)), meet them, and does anything attach to the module's first sale as part of a wellness
  product? If a module cannot meet them, the question returns to the principal for that module (`OI-UPG-04`). **Answer
  for the A13 VNS/HRV clip by name:** on T2 it supplies the R-peaks for the cervical VNS cardiac interlock (§7.4 (5)
  (iii), `OI-CVNSHW-03`).
- **UPG-Q6.** EU: §6.5's two points. (1) Does Annex XVI bring T1 into MDR scope? This is D1. (2) MDR Article 16 gives
  manufacturer obligations to anyone who modifies a device on the market in a way that may affect its compliance, so a
  partner converting units in the EU would become the manufacturer. *Drafter's note:* since 2026-09-23 no unit is
  converted (§7.0), so point 2 now reaches only what a partner still does to a unit in the EU, such as service
  (`docs/reference/service-network.md` §8.1). Counsel may find it moot.
- **UPG-Q7.** Is T2 prescription-use, and through what channel is it sold? The answer decides whether "a customer
  upgrading T1 → T2" is even the same customer.

### 4.6 Not asked here, and where each stays open

- **`OI-REGSTRAT-01`:** (3) the EU clinical evidence (Art. 61), where the US predicate equivalence does not carry over,
  and whether the UK and Canada accept the same; (6) timeline and budget; (7) the T2 clinical cloud outside the US
  (`OI-PRIV-99` asks the US question); (8) post-market duties (`NP-PMS-001` §8, `OI-PMS-05`); (9) how T1 and T2 are
  presented together, which follows D1 and UPG-Q1.
- **`OI-REGSTRAT-02`:** (2) the product choice, the principal's after D1 and D4; (3) the consumer-product route where T1
  is not a device; (4) the US-specific parts (wellness naming, [FTC](../GLOSSARY.md#ftc) substantiation, [FCC Part 15](../GLOSSARY.md#fcc-part-15)); (5) post-market duties
  (`OI-PMS-05`); (6) timeline and cost.

Each stays open on its item. `OI-PMS-05` asks counsel which post-market duties apply once the regime is known, and can
go in the same pass once D and M are answered.

## 5. Recommendation

**F1 A, F3 A; F2 is a fact for the principal.** The reasons are engineering ones:
- **F1 A** keeps one question, whether T1 is within the MDR, in one engagement (D1 and UPG-Q6 point 1), and follows the
  single-engagement rule the record already applies to `OI-UPG-02`.
- **F3 A** follows the carry-over promise into every market where T2 is sold.
- **If the engagement must be staged, send D1 first.** It decides the largest regulatory step and the product question
  behind `OI-REGSTRAT-02` (2), and UPG-Q6 goes with it.
- **Ask counsel to fill in the two tables** (§4.2, §4.3), so each answer lands on one modality in one market.

Nothing here recommends a route, a class or a market answer. Those are counsel's.

## 6. What follows a ruling (not started)

1. **Record the answers** in `docs/reference/regulatory-strategy.md` (each "engineering reading" replaced by the answer
   and its source) and, for the UPG questions, in `NP-REG-UPG-001` §6.5 and §6.6, a controlled document, through a
   [revision fragment](../GLOSSARY.md#revision-fragment) (`docs/revisions/README.md`).
2. **If D1 makes T1 a device in the EU:** the principal's product question (`OI-REGSTRAT-02` (2)).
3. **Post-market additions per market** in `NP-PMS-001` §8 (`OI-PMS-05`).
4. **Languages:** the label, the instructions and, if E4 says the app's screens count, the locale set (`CLAUDE.md` §17).
5. **Timeline and budget per market** (`OI-REGSTRAT-01` (6), `OI-REGSTRAT-02` (6)), counted from the answers. None is
   set here.
6. **Carry-over:** lift or keep the promotion hold (`NP-REG-UPG-001` §7.4 (8)), and confirm or change the tier-common
   part-number rule (`OI-UPG-04`).
7. **Records:** an entry in the decisions log through the fragment's `## LOG`. Each item closes only on its own "Closes
   when": a route chosen per market with its class, bodies, representatives, clinical-evidence plan, timeline and
   budget, confirmed by counsel.

## 7. What I need back

- From the principal, before sending: F1, F2 and F3.
- From counsel: D1 to D4 and M1 to M4, with the two tables filled in; E1 to E4; UPG-Q1, UPG-Q2, UPG-Q6 and UPG-Q7.
- For each answer: the instrument and provision it rests on, what it assumes, and what would change it.
- A name, role and date for each answer.
