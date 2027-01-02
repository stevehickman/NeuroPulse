# T1 → T2 Upgrade Path — Analysis and Decision

**Project:** NeurOne

**Document:** NP-REG-UPG-001

**Revision:** 30

**Date:** 2027-01-02

**Status:** DRAFT — **§7 DECIDED 2026-09-23 by the principal: (a) new unit, with module carry-over** (§7.0). §2–§6 are the Rev 1 analysis, unchanged except §6.6's question list. §7.4–§7.6 apply the decision. `OI-TACSDRV-06` is **CLOSED**.

**Effective Date:** —

**Author:** NeurOne Systems Engineering

**Approved By:** Principal (decision of 2026-09-23, §7.0). Document approval pending

**References:** [CLAUDE.md](../CLAUDE.md) §1, §2.1, §2.2, §4.1, §4.2, §5.1; [`docs/reference/regulatory-strategy.md`](reference/regulatory-strategy.md); [`docs/reference/service-network.md`](reference/service-network.md) §8.1, §8.2; [`docs/reference/commercial-model.md`](reference/commercial-model.md) §2.1, §2.2; [`docs/reference/hardware-detail.md`](reference/hardware-detail.md) §4.3, §4.5; **[NP-HW-TACSDRV-001](np_hw_tacsdrv_001.md) Rev 2 §4.1.1 (a)–(g), §9**; [NP-HEX-ZM-001](np_hex_zm_001.md) §4a, §5.1, §5.2, §5.5, §5.6; [NP-HELMET-GEOM-001](np_helmet_geom_001.md) §2, §3.3; [NP-DRV-SHELL-002](np_drv_shell_002.md) §3.5, §4.2, §4.3; [NP-HW-HUB-001](np_hw_hub_001.md) §7.4 (`OI-HUB-C16`, `OI-HUB-C19`); [NP-HW-EEGNET-001](np_hw_eegnet_001.md) §6.1, §6.2 (`REQ-NET-16`); [NP-HW-TCAP-001](np_hw_tcap_001.md) §5, §8; [NP-HW-TMS-001](np_hw_tms_001.md) §2, §4; [NP-HW-CVNS-001](np_hw_cvns_001.md); [NP-REG-CVNS-001](np_reg_cvns_001.md) §1; [NP-HW-HEXTILE-001](np_hw_hextile_001.md) (scope note); [NP-PWRSRC-001](np_pwrsrc_001.md) §6.2, §6.7, §14.2, D-9; [NP-THERM-COOL-001](np_therm_cool_001.md) Rev 6; [NP-ENV-OPRANGE-001](np_env_oprange_001.md) §2; [NP-COST-001](np_cost_001.md) §2 (A-1, A-2); [NP-BIB-EMF-001](np_bib_emf_001.md) §7.6; [NP-REG-PBM1064-001](np_reg_pbm1064_001.md) §1, §8; [`firmware/hub_control/include/np_hub_types.h`](../firmware/hub_control/include/np_hub_types.h); [`common/lib/hubCompiler.ts`](../common/lib/hubCompiler.ts)

**Related Issues:** `OI-TACSDRV-06` (the item this document answers; **CLOSED** Rev 2); `RISK-PWRSRC-10` (`NP-PWRSRC-001`; shares REQ-UPG-01's mechanism); `OI-MMSOCK-12`; `OI-TACSDRV-01`; `OI-TACS-02`; GitHub Issue #5 (RISK-03 counsel engagement); GitHub Issue #332

**Gate:** NP-COORD-001 G2 (pre-tooling) — §5 names the provisions that must be settled before **MECH-1**

**IEC 62304 Class:** N/A (analysis record, not device software)

**Jurisdiction Scope:** US federal (FDA) as analysed; EU/EEA raised as an open question only (§6.5)

**Change Summary:** Rev 5: **§7.8 records the hub-side refusal of a protocol compiled for another hardware version as decided** (principal, 2026-10-28; requirement row `SWR-HV-08` in `NP-SW-001`). Not built. Rev 4: **the helmet hardware version joins the tier identity** (new §7.8, decided by the principal 2026-10-09 under `OI-UI-KMP-10` H6/H7). It is the upper nibble of the tier byte of the same OTP record, so it is signed, bound to the unit's UID, written once at manufacture and read by the same safety-MCU module. Design only: nothing is built, and no record has ever been written, so the record format changes in place with no compatibility path. New §7.9 designs the factory step that writes and verifies the record (`REQ-UPG-04`, derived from §7.5). Rev 3: **`OI-UPG-01`'s firmware half is IMPLEMENTED** (§7.7). The safety MCU now holds a signed, device-bound tier identity in OTP (new Class C module SW01-M10) and withholds every T2 enable line on a unit that is not a verified T2. The hub refuses a T2 protocol at load as F4, deriving T2-ness from the modality set and never from the app's flag. **It is not yet in force for any unit:** the image carries an all-zero placeholder authority key, so every unit is T1 until the key ceremony and the manufacturing programming step exist (new `OI-UPG-08`). The app half (T2 software features, and getting F4 to the user) stays in `OI-UPG-01`. Rev 2: the principal takes §7.1's recommendation, and adds a purpose the analysis did not weigh — **modules a purchaser bought carry over to their T2**. §7.0 records the decision, §7.4 applies it, §7.5 raises the three requirements it derives (`REQ-UPG-01…03`), and §9 re-scopes `OI-UPG-01…06` and raises `OI-UPG-07`. Rev 1: first issue, analysis and recommendation.

---

> **⚠ 2026-12-30: the bowls this document reasons from are replaced** ([decision log](status/completed-decisions.md),
> 2026-12-30): one shell with a light socket frame in place of two bowls, and one flat hexagon, 45 mm across flats, in
> 31 sockets in place of ~80 domed 40 mm ones, as helmet version 2 after people have worn a trial shell. It is
> calculated, not built. §3.1, §4 and §5 argue from an outer bowl that is never opened and from latches. Whether each
> argument holds for the new shell, the place of the [TMS](GLOSSARY.md#tms) window included, has not been re-worked. **The rulings do not
> depend on it:** `REQ-UPG-01` to `REQ-UPG-03` stand as written.

> **Why this document exists.** `NP-HW-TACSDRV-001` Rev 2 §4.1.1 (g) found that its siting
> recommendation had assumed, without saying so, that **[T2](GLOSSARY.md#t2) is always built as T2**. The record treats a
> [T1](GLOSSARY.md#t1) → T2 upgrade as something that will happen and never says how. That is `OI-TACSDRV-06`. It has
> three candidate answers — a **new unit** (trade-in or second purchase), a **service conversion** of
> the customer's T1 headset, or **user-installed parts** — and it reaches past the [tACS](GLOSSARY.md#tacs) driver to every
> T2 addition that lives in the shell or the hub.
>
> **This document is an engineering reading of the record. It is not a regulatory opinion.** Where it
> reaches a regulatory consequence it states it as a question, and §6.6 routes those questions to the
> counsel engagement that already exists rather than opening another one.

**Summary, for a reader who stops here:**

| | |
|---|---|
| **Decision (principal, 2026-09-23, §7.0)** | **(a) New unit.** A T2 headset is built, tested, labelled and released as T2. A T1 owner reaches T2 by buying one, with trade-in as a commercial option. **No T1 unit is ever converted into a T2 device, by [NeurOne](GLOSSARY.md#neurone), a partner or the user**, and none is upgraded piecemeal. **The modules the purchaser already bought carry over to the T2** (§7.4 (5)) |
| **Why, in one line each** | Two T2 provisions cannot be added after manufacture at all: the PAN's ADS1299 bank is sized per tier (8 vs 21 channels) on the laminated L1 carrier, whose tails are formed once and never handled again, and the [TMS](GLOSSARY.md#tms) window is laid up into an outer bowl that is never opened (§4). A conversion is manufacturing, not service, so no service-network tier can do it (§6.3). And a converted wellness unit is a medical device with a build history that began outside medical-device controls. Only (a) avoids that question entirely (§6). |
| **What it costs** | T1 carries no populated T2 content. It carries only the tooled features one production line gives it anyway. The "customer upgrading T1 → T2" becomes a customer buying a second device, and the commercial case for that is Product's to make (§7.2) |
| **What the decision now requires** (§7.5) | **`REQ-UPG-01`:** a T1 unit enables no T2 modality or T2 feature, whatever is attached, because three T2 parts fit interfaces every T1 unit has (§3.3). **`REQ-UPG-02`:** the tier is written once, at manufacture, and nothing in the field writes it. **`REQ-UPG-03`:** every module interface a T1 configuration ships is kept on every T2 configuration. **None is implemented yet**: the device still holds no tier identity (`OI-UPG-01`) |
| **Still with counsel** | §6.6's questions, now **four** (Q1, Q2, Q6, Q7). Q2 now asks **on what conditions** T1-released modules enter a T2 device, not whether (`OI-UPG-02`, `OI-UPG-04`) |
| **For `OI-TACSDRV-01`** | **Its dependency on `-06` is discharged.** Q1 holds as written and §4.1.1 (e)1's saving holds in full. Q3's hub-side magnetics survive. Q2 is unaffected and still waits on `OI-TACSDRV-04` (§7.3) |

---

## 1. Scope

**In scope:** the three upgrade models; every T2 addition in `CLAUDE.md` §3 that lives in or on the
headset or hub; for each model, what it requires of T1 hardware, of service and of regulatory
status; a recommendation.

**Out of scope, and why:**

| Not here | Why | Where |
|---|---|---|
| Any price, trade-in value or cost figure | `CLAUDE.md` §2.1: no figure may be quoted or acted on before `docs/np_cost_001.md` is read, and **no price may be set before `OI-HEXTILE-06`** (`OI-COST-10`). `NP-COST-001` was read for this analysis; **no figure from it is used**, because the recommendation does not depend on one | `NP-COST-001`; Product |
| A regulatory opinion | Counsel's, not Systems Engineering's | §6.6, `OI-UPG-02` |
| Upgrades **within** a tier (Core → [Home Standard](GLOSSARY.md#home-standard); fitting [T1-C](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d); [Pro Entry](GLOSSARY.md#pro-entry) → [Pro Full](GLOSSARY.md#pro-full)) | Mostly unaffected. Tile additions within T1 are user operations already, and stay so. Pro Entry → Pro Full is discussed where it meets the TMS window (§4.2, §7.1) | §2.2 |
| Any requirement the decision does not derive | `CLAUDE.md` §18. **Rev 1 added no `REQ-`**, because no decision existed to derive one from. Rev 2 adds exactly three, each traced to §7.0 (§7.5). Anything whose strictness turns on counsel's answers stays an [open item](GLOSSARY.md#open-item) | §7.5, §9 |

---

## 2. What the record actually assumes

### 2.1 The two citations are weaker than the item states

`OI-TACSDRV-06` cites two places that assume a T1 → T2 upgrade. Read against their sources, **neither
one requires a conversion:**

| Citation | What it says | What it needs from the upgrade model |
|---|---|---|
| `NP-THERM-COOL-001` Rev 6 (a); `NP-ENV-OPRANGE-001` §2 ‖ | T1's [PBM](GLOSSARY.md#pbm) block moved +38 → +35 °C *"so a customer upgrading T1 → T2 meets the same usage limit rather than a tighter one"*. The operative reason was consistency: *"one sentence now describes the thermal envelope of the entire product line"* | **Nothing.** A customer moving from a T1 to a T2 meets the same envelope whether the T2 is a new unit or a converted one |
| `commercial-model.md` §2.2 (locked) | Charger *"auto-included at every upgrade by serial number tracking"* | **Nothing specific to T1 → T2.** `NP-PWRSRC-001` §14.2 reads the rule as serving **configuration upgrades**: *"Fitting a T1-C module is a serial event."* Those upgrades exist inside T1 under any model. A new T2 unit ships with its own configuration's charger under the same rule |

So the record commits to **configuration upgrades**, which are user-installed tile additions under one
wellness status. It does **not** commit to converting a T1 into a T2. The question is open, not
half-answered.

### 2.2 Upgrades within a tier are already user operations, and that is not in question

`NP-HEX-ZM-001` §4a makes tiles type-agnostic and user-inserted, with software placement checking.
`NP-COST-001` §2 A-2 carries the full L1 carrier (all ~80 sockets, all 18 cluster controllers) in
every configuration, so Core → [Home Lite](GLOSSARY.md#home-lite) → Home Standard adds tiles and changes no base hardware.
`CLAUDE.md` §3 sells T1-C as a snap-in upgrade. **None of this crosses the T1/T2 line.** This
document does not touch it.

---

## 3. Three facts from the record that decide most of the answer

### 3.1 Users already open the parting plane. What they never open is the outer bowl

`NP-HEX-ZM-001` §5.1: the two bowls *"clamp together for use and **separate for module
replacement**"*. The outer bowl carries the whole passive stack and *"is NEVER opened for a module
swap"*. The seam is protected by design for exactly that routine. §5.5 has a Hall/contact sensor on
each of the four latches, and *"the safety architecture refuses to enable any modality unless all four
report closed"*. §5.6 trends the ground-bond contact resistance in [SHDR](GLOSSARY.md#shdr) (System Health Data Record)
and makes the parting-plane gasket a replaceable service part.

**So "a conversion opens the shielded shell" is not what distinguishes a conversion.** Every T1 owner
separates the bowls whenever they swap a tile. `OI-TACSDRV-06` (iii) asks whether a conversion needs
its seams re-verified. That question turns on **which parts** the conversion touches:

| Interface class | Members | Who can work on it |
|---|---|---|
| **User-serviceable** | [Tile sockets](GLOSSARY.md#tile-socket) (via bowl separation); hub accessory ports; the lens; the tool-free hub fan | The user |
| **Factory-only** | The **outer bowl laminate** (L0/L2/L3 stack, Helmholtz formers, TMS window); the **L1 carrier lamination**, including the PAN and the 18 laminated cluster tails (*"formed once at assembly and never handled again"*, `NP-DRV-SHELL-002` §4.2); the **posterior blind-mate boss** (tooled at MECH-1, §4.3); the **Hub [PCB](GLOSSARY.md#pcb)** | Nobody outside a manufacturing process |

The aperture-limited finding of `NP-BIB-EMF-001` §7.6 bites at the boss and the outer bowl, not at the
routine seam. The boss is `OI-THCOOL-06`'s *"a hole in [mu-metal](GLOSSARY.md#mu-metal) is a hole"*, and the outer bowl is
where `RISK-20`'s rim roughness lives.

### 3.2 Tooled features are shared by construction. Populated parts are what vary

`CLAUDE.md` §1 runs *"one production line, two markets"*, and `NP-COST-001` §2 A-2 builds every
configuration on the same L1 carrier. **One mould makes one boss, one outer bowl shape and one hub
enclosure**, so any contact position or cavity that T2 needs exists physically on every T1 unit under
**every** upgrade model. That costs tooling once, not a part per T1 unit.

So "what must every T1 unit be provisioned with?" is a question about **populated components,
laminate schedules and factory-only assemblies**, and it has a different answer per model.

### 3.3 The device holds no tier identity, and "T2 only" is a hardware fact for only some T2 parts

`NP-PWRSRC-001` §6.2: *"Today 'T2 only' is a **hardware fact**. A T1 helmet has no TMS coil and no
1170 nm laser, so a T2 protocol fails the ordinary F1 (missing element) check. Enforcement is physical
— the hardware is simply not there, **which is why nothing reads the flag**."* The flag is
`NP_PROTO_FLAG_T2_TIER` (`np_hub_types.h`). `hubCompiler.ts` sets it when a protocol contains any T2
modality. **No firmware file reads it.** The web app holds the device tier as [UI](GLOSSARY.md#ui) state.

§6.2's premise holds for parts that cannot reach a T1 unit. **It fails for the T2 parts that fit
interfaces every T1 unit has:**

| T2 part | T1 interface it fits | Is "not there" enforcement? |
|---|---|---|
| **T2-D** 1170 nm laser tile | Any socket. Tiles are type-agnostic and user-inserted (`NP-HEX-ZM-001` §4a) | **No**, if T2-D uses the standard socket interface. Unspecified: `NP-HW-HEXTILE-001`'s scope note puts T2-D *"out of scope entirely (laser drive ≠ [LED](GLOSSARY.md#led) drive)"* |
| **[Cervical VNS](GLOSSARY.md#tcvns)** accessory (A14) | The hub accessory port. `CLAUDE.md` §3: *"connects via existing hub accessory port"* | **No** |
| **21-ch [qEEG](GLOSSARY.md#qeeg) cap** | The PAN termination (`REQ-NET-16`), if the connector (`OI-TCAP-05`) is common to both tiers | **Depends on `OI-TCAP-05`** |

> **Since 2026-12-30 (decision log, 2026-12-30): the 1170 nm laser is a separate applicator, not a T2-D tile.** This note covers every
> mention of T2-D in this document; the old text is kept. T2-D is no longer a socket part, so the T2-D row above no longer
> describes a part that will exist. **Where the applicator plugs in is not decided.** If it uses an interface every T1 unit
> has, this section's finding applies to it unchanged: "not there" does not enforce the tier. Regulatory and Safety must
> be asked before that interface is chosen. `REQ-UPG-01` keeps its full force.

That is true under **every** upgrade model, including a new unit. T2 accessories exist in the world,
and a clinic may own both tiers. `NP-PWRSRC-001` D-9 (principal) already chose the mechanism for a
gate that hardware does not back: *"a device-bound signed entitlement"*, redeemed *"in the partition
that owns the enables"*. D-9 was decided for **F4 protocol** gating, not for **modality** gating. The
gap is **`OI-UPG-01`**. What the upgrade model decides is only **when the entitlement is issued**: at
manufacture under (a), at a depot under (b), or on purchase under (c).

---

## 4. Survey — every T2 addition that lives in the shell or hub

### 4.1 Where each one sits

| T2 addition | Where it lives | Interface class (§3.1) | Source |
|---|---|---|---|
| **A16 — 21-ch tACS driver** | Recommended at the **PAN** on L1, inside the shield; digital link, `NP_SAFETY_EN_CLIN_STIM` and a compliance-supply pair through the **boss**; supply magnetics on the **Hub PCB** | Factory-only (PAN, boss, hub) | `NP-HW-TACSDRV-001` §4.1.1 |
| **21-ch ADS1299 bank** (for 21-ch qEEG) | At the **PAN**. N4 is *"sized by channel count (8 T1 / 21 T2)"*. The ADS1299 is an 8-channel part, so T1's PAN carries **one** and T2's needs **three** | **Factory-only.** The PAN is part of the laminated L1 carrier | `NP-DRV-SHELL-002` §3.5, §4.2; `NP-HW-HUB-001` `OI-HUB-C16` closure |
| **21-ch qEEG / [HD-tDCS](GLOSSARY.md#hd-tdcs) cap** | Donned under the helmet. Its tail lands at the PAN, *"no pogo contact and no analog mux"*. The net lives inside the Faraday envelope (`NP-HW-EEGNET-001` §6.1) | User-attachable **if** its connector is reachable from the scalp side. **No connector is selected** (`OI-TCAP-05`), and nothing in the record puts an opening in the outer bowl for it | `REQ-NET-16`; `NP-HW-TCAP-001` §5, §8 |
| **T2-D — 1170 nm laser tile** | A socket | User-serviceable, **if** it fits the 19-contact socket. That is unspecified **Since 2026-12-30: not a socket part, so whether it fits no longer arises (§3.3 note).** The socket has 20 contacts, not 19, since P-6 (2026-09-23, `OI-MMSOCK-12`) | `NP-HEX-ZM-001` §4a; `NP-HW-HEXTILE-001` scope note |
| **TMS — non-conductive [CFRP](GLOSSARY.md#cfrp) window** | **In the outer-bowl laminate.** *"The CFRP L3 is broken by a non-conductive CFRP window at the coil site; local L2 mu-metal is routed around it"* | **Factory-only.** A laminate feature of the never-opened bowl | `NP-HELMET-GEOM-001` §2, §3.3; `hardware-detail.md` §4.3 D3 |
| **TMS — coil applicator (A15) and its supply** | Off the shell. Whether the 28 µF bank and driver are in the applicator is `OI-PWRTH-07`. The supply is ~176 W on a 240 W [EPR](GLOSSARY.md#epr) contract, conditional on `OI-PWR-02` | Applicator: separate article. Supply: **a hub power-path property** | `NP-HW-TMS-001` §2, §4; `hardware-detail.md` §4.5 |
| **Cervical VNS (A14)** | Hub accessory port; separate cable and electrodes. Its cardiac interlock takes R-peaks from **A13's [PPG](GLOSSARY.md#ppg)**, a T1 accessory (`OI-CVNSHW-03`) | User-serviceable | `CLAUDE.md` §3; `NP-HW-CVNS-001` |
| **T2 power path** | Hub PD sink. The T2 peak row is 70–74 W (`CLAUDE.md` §4.5), and TMS adds the 240 W EPR case above | Factory-only (Hub PCB) | `hardware-detail.md` §4.5 |
| **T2 software** ([sLORETA](GLOSSARY.md#sloreta), [FHIR](GLOSSARY.md#fhir) R4, [LSL](GLOSSARY.md#lsl), scripting [API](GLOSSARY.md#api), [HIPAA](GLOSSARY.md#hipaa) cloud) | App and cloud. Enabled on the device by the entitlement in §3.3 | Software | `CLAUDE.md` §3 |

### 4.2 Two findings the survey makes

**(i) The PAN is tier-specific before A16 is placed on it.** The 8-vs-21 ADS1299 bank is on the
laminated L1 carrier. So Pro Entry, which has no TMS, still cannot be reached by conversion without
reworking L1, unless every T1 PAN carries the 21-channel bank populated. `NP-HW-TACSDRV-001` §4.1.1 (g)
did not see this. It makes the PAN a conversion obstacle **with or without A16**.

**(ii) The TMS window cannot be retrofitted.** It is part of the outer-bowl layup, with L2 routed
around it, and that bowl is never opened. Under a conversion model, every bowl carries the window from
manufacture, or a Pro Full conversion replaces the outer bowl. Replacing the outer bowl replaces the
shielding envelope, the Helmholtz formers and the structural shell (`NP-HELMET-GEOM-001` §3.3: *"the
'never-opened' body"*). Putting the window in every bowl puts a routed-around discontinuity in T1's
L2 for a coil T1 never carries. `hardware-detail.md` §4.3 D3 records why that matters: *"Magnetic
shields leak at butt-joints."* **The record does not say whether T1 bowls are laid up with the window
or without it.** It marks the window "(T2)" and runs one production line (`OI-UPG-05`). **The same
question arises for Pro Entry → Pro Full**, which is a T2 → T2 upgrade.

---

## 5. The three models against the survey

### 5.1 What each model requires of every T1 unit

| T2 addition | (a) New unit | (b) Service conversion | (c) User-installed |
|---|---|---|---|
| A16 at the PAN | Nothing populated. Boss positions exist from the shared tool (§3.2) | A PAN mounting and connector for A16 on **every** L1; boss positions; a way to fit a board to the PAN of a laminated carrier. The record has no such procedure | **Not feasible.** The PAN is factory-only |
| 21-ch ADS1299 bank | Nothing (T1 builds one ADS1299) | **Every T1 PAN populated for 21 channels**, or L1 rework on conversion | **Not feasible** |
| qEEG cap connector | Nothing | The T2 cap connector on every T1 PAN | The same, **plus** user mating, if the connector is reachable from the scalp side |
| T2-D tile | Nothing (socket already common) | Nothing beyond the socket, **if** T2-D fits it | The same. The user inserts it like T1-C **Since 2026-12-30: not inserted; a separate applicator (§3.3 note)** |
| TMS window | **T1 bowls laid up without it** (if §4.2 (ii)'s question is answered that way) | **Every T1 bowl laid up with it**, or the outer bowl replaced on conversion | **Not feasible** |
| TMS / T2 power path | Nothing | Every T1 hub built to T2's PD and EPR capability, or a hub swap | Hub swap = a new hub, which is (a) for the hub |
| A16 compliance supply (Q3) | On T2 hubs only | Every T1 hub carries it populated, or a hub swap as well as the PAN work: **two assemblies** | **Not feasible** |
| Cervical VNS | Nothing (port already common) | Nothing | Nothing. The user plugs it in |
| **Tier identity** (§3.3) | Issued at manufacture | Issued at the depot. The identity must be **writable after manufacture** | Issued on purchase. The identity must be **writable by a transaction the user starts** |

### 5.2 Service

| | (a) | (b) | (c) |
|---|---|---|---|
| Who does the work | Nobody. The factory builds a T2 | **Depot only.** §6.3: a conversion is manufacturing, so a Tier B partner doing it would become the manufacturer. `service-network.md` §8.1's Tier B task list has no such task and should not gain one | The user, for the three parts in §3.3 only |
| Seam re-verification | Factory acceptance, as for any unit (`NP-HEX-ZM-001` §5.6's prototype acceptance and `EMF-1` when it runs) | The routine seam is already covered by the latch interlock and the SHDR trend (§3.1). **What needs re-verification is the boss and, if touched, the outer bowl.** That means the depot needs `EMF-1`-class attenuation measurement, which has **never run on anything** (`CLAUDE.md` §4.3) | Unchanged from today's tile swap |
| Trade-in / returned units | Returned T1s are refurbished as T1 or scrapped. **The returned unit holds its user's [UHDR](GLOSSARY.md#uhdr) partition**, and NeurOne never accesses UHDR (`CLAUDE.md` §5.1). The procedure must make it unreadable without the key: destroy the key, never decrypt (`OI-UPG-06`) | The same UHDR constraint, with the unit coming **back** to the user. The depot must convert without ever needing the UHDR key | — |

---

## 6. Regulatory consequences of each path

> This section answers the question *"what are the regulatory effects of each upgrade path?"*. It is an
> engineering reading against the record and general [FDA](GLOSSARY.md#fda) practice, written so counsel can confirm or
> correct it. **It is not a regulatory opinion**, and §6.6 says where the questions go.

### 6.1 The starting point the record uses, stated precisely

`regulatory-strategy.md` calls T1 *"FDA-exempt wellness"*. That is shorthand. FDA's general wellness
policy is **enforcement discretion for low-risk products intended only for general wellness**, set
out in guidance. It is not a statutory exemption. Whether a product qualifies turns on **intended
use**, and intended use is read from labelling, promotion and the product's own features. **That is
why an upgrade path is a regulatory question at all:** each model is a different answer to *"when, and
by whose act, does a wellness product become a device intended for a medical purpose?"* T2 is a [510(k)](GLOSSARY.md#510k)
target on the predicates in `regulatory-strategy.md`. Its TMS predicates (NeuroStar, BrainsWay) are
prescription devices, and the record does not yet state T2's sales channel or prescription status
(§6.6 Q7).

### 6.2 (a) New unit

| Area | Consequence |
|---|---|
| **Device identity** | **One device per serial for life.** Every T2 is manufactured, finally accepted, labelled and UDI-marked under the [QMS](GLOSSARY.md#qms) as the device the 510(k) describes. The question *"what is a converted unit?"* never arises |
| **T1 status** | T1 stays a wellness product for its whole life. **Its labelling and promotion must not present it as upgradeable to a medical device.** That presentation would itself be intended-use evidence (§6.6 Q1) |
| **Build records** | T1 needs no medical-device traceability on the grounds that it might become one. Whether T1 is built under the full QMS anyway is a separate choice and is not forced by the upgrade path |
| **Trade-in** | Returned T1s never enter a T2 build. Refurbishing a wellness product as a wellness product is not medical-device remanufacturing |
| **Carry-over of T1 parts** | **The one residual exposure.** If a T2 buyer keeps T1-released tiles, the A13 clip (which feeds A14's cardiac interlock, `OI-CVNSHW-03`) or the audio cups, those parts become components of a 510(k) device without having been released as such. That is the conversion question on a small scale (`OI-UPG-04`). The clean answer: a T2 ships complete with T2-released parts, and T1 parts carry over only if counsel says a common part number released under the QMS covers both |
| **Postmarket** | A clean split. Complaint handling, MDR reporting and corrections/removals attach to T2 serials, which were always T2 |
| **Q-Sub** | Nothing new to ask |

### 6.3 (b) Service conversion

| Area | Consequence |
|---|---|
| **What the act is** | **Manufacturing, not servicing.** FDA separates servicing, which returns a device to its specifications, from remanufacturing, which changes its performance, safety specifications or intended use. A conversion changes all three by construction. And the input is not yet a medical device, so the act is closer to building one from parts than to refurbishing one |
| **Who may do it** | Only an establishment operating as the manufacturer, under the QMS ([21 CFR 820](GLOSSARY.md#21-cfr-part-820), which incorporates [ISO 13485:2016](GLOSSARY.md#iso-13485) by reference since the [QMSR](GLOSSARY.md#qmsr) took effect on 2026-02-02). In practice, **the depot**. Tier B partners (`service-network.md` §8.1) are excluded, whatever their training |
| **The 510(k)** | The cleared device description must cover converted units, and the submission has to show that a converted unit is equivalent to a factory-built T2. The conversion is a process whose output is not fully verifiable by inspection (seam integrity, shielding), so it needs **process validation** |
| **Build history of every T1** | **The heaviest consequence, and it falls on units that are never converted.** A converted unit's device history record starts with its T1 build. So every component that stays in the unit (outer bowl, L1 carrier, hub) must have DHR-grade traceability **from the day it was built as T1**. That is regulatory provisioning on every T1 unit, alongside the hardware provisioning in §5.1, and it lasts as long as any T1 in the field may still be converted |
| **Used-unit intake** | A T1 comes back with field history: impacts, compression set on the parting-plane gasket, its SHDR ground-bond trend. Conversion needs incoming acceptance criteria and a reject path. **The T2's shielding performance claim has to be established on that unit**, and the stack is aperture-limited (`NP-BIB-EMF-001` §7.6) |
| **Labelling and [UDI](GLOSSARY.md#udi)** | A new label and a T2 device identifier, and the T1 identity retired. SHDR fleet models are *"version-stamped by hardware revision"* (`CLAUDE.md` §5.2), so the conversion also has to decide whether the SHDR device ID continues (`OI-UPG-03`) |
| **Postmarket** | A correction or removal against the T1 design can reach converted units, which are medical devices. Complaint files for a converted unit start before it was a device |
| **Q-Sub** | **Must be a Pre-Submission question** (the ~Month 20 Q-Sub in `regulatory-strategy.md`). FDA's view of a converted wellness unit should come before the provisioning in §5.1 is tooled, not after |

### 6.4 (c) User-installed parts

| Area | Consequence |
|---|---|
| **What the act is** | The person installing the parts **creates the medical device outside any manufacturing control**. There is no final acceptance, no device history record of the assembly, and the base unit is still labelled as a wellness product |
| **Could a 510(k) cover it?** | Only as a kit installed per the [instructions for use](GLOSSARY.md#ifu), with installation validated as a **critical task** under [IEC 62366-1](GLOSSARY.md#iec-62366-1) (`NP-HFE-001`'s summative programme). **Even then, (b)'s build-history problem remains:** the base unit is still a T1 built outside medical-device controls |
| **Reach** | **It cannot deliver T2 as currently defined.** A16, the 21-channel ADS1299 bank, the T2 power path and the TMS window are factory-only (§5.1). Only T2-D, the cap (if its connector is reachable) and cervical VNS are user-installable, and those three are exactly the parts §3.3 finds a T1 unit cannot refuse today **Since 2026-12-30 T2-D leaves this list (§3.3 note).** Whether a user could attach the applicator depends on where it plugs in, which is not decided |
| **Exposure** | The highest of the three models. The regulatory transition happens at a moment NeurOne does not witness. Among the parts it would move, T2-D is a laser, and cervical VNS has its own 510(k) on a prescription predicate (`NP-REG-CVNS-001` §1) |

### 6.5 EU/EEA — raised, not analysed

When this was written, the record's only EU position was the charger note in `commercial-model.md` §2.2. Since
2026-12-08 the EU/EEA is a T1 and a T2 market (`docs/reference/regulatory-strategy.md`; T1's device status there is
`OI-REGSTRAT-02`). **Two points look material and are raised for counsel, not asserted:**

1. [EU MDR](GLOSSARY.md#eu-mdr) ([Regulation (EU) 2017/745](GLOSSARY.md#regulation-eu-2017745)) **Annex XVI** brings certain products without a medical purpose
   into scope, including brain-stimulation equipment that applies electrical currents or magnetic
   fields through the cranium. Implementing acts set common specifications for those products and,
   as understood here, a high risk class. **If that reading is right, T1 is not unregulated in the EU**,
   and the "wellness → medical" transition in §6.2–§6.4 has a different shape there.
2. MDR **Article 16** gives manufacturer obligations to anyone who modifies a device already on the
   market in a way that may affect its compliance. **A partner converting units in the EU would become
   the manufacturer**, which reinforces §6.3's "depot only".

Both are **`OI-UPG-02`** questions. Neither changes the recommendation, and both point the same way.

### 6.6 Where these questions go

`NP-REG-PBM1064-001` §1 is explicit: *"Do not initiate a parallel engagement; add this scope to the
existing instruction"* (RISK-03, GitHub Issue #5, `pending-decisions.md` §13.1). **The questions below
join that one engagement.** **Rev 2:** [the principal](GLOSSARY.md#the-principal) took (a), so Q3–Q5 are **withdrawn**. They stay
listed, struck, so the record shows what was not asked and why. Q2 is reframed by the carry-over
decision (§7.0):

| # | Question for counsel |
|---|---|
| Q1 | Does a T1 built on a shared chassis, with tooled positions for T2 parts but none populated, or promoted as part of a platform with a cleared T2, put T1's general-wellness position at risk? **Rev 2 adds two limbs.** (a) Does promoting **module carry-over to Pro** (§7.4 (8)) do so? (b) May a per-session supervision assertion (`OI-PWRSRC-04`) ever let a T2-tier protocol built only from T1 modalities run on a T1-identity unit (§7.5 note)? |
| Q2 | **Rev 2, reframed.** The principal has decided that T1 modules carry over to a T2 unit (§7.0). **On what conditions may a T1-released module become a component of a 510(k) device?** Does a tier-common part number, released under the QMS from first production (§7.4 (5)), meet them, and does anything attach to the module's first sale as part of a wellness product? If a module cannot meet them, the question returns to the principal for that module (`OI-UPG-04`) |
| ~~Q3~~ | **Withdrawn, Rev 2** ((a) taken). Under (b), is converting a general-wellness unit into a 510(k) device something FDA will accept at all, and what must the submission show about converted units? |
| ~~Q4~~ | **Withdrawn, Rev 2.** Under (b), what build records must a T1 unit carry for its components to enter a T2 device history record later? |
| ~~Q5~~ | **Withdrawn, Rev 2.** Under (c), can a 510(k) cover user installation of T2 parts onto a unit sold as a wellness product? |
| Q6 | EU: §6.5 points 1 and 2 |
| Q7 | Is T2 prescription-use, and through what channel is it sold? The answer decides whether "a customer upgrading T1 → T2" is even the same customer |

---

## 7. Recommendation and decision — **DECIDED 2026-09-23**

### 7.0 The decision (principal, 2026-09-23)

> **The principal takes the recommendation in §7.1: the T1 → T2 upgrade path is a new unit.** All five
> points of §7.1 are accepted as written. `OI-TACSDRV-06` is **CLOSED**.
>
> **The principal's reasons, recorded as given, because §7.4 derives from them:**
>
> 1. **It lets purchasers reuse any modules they bought.** A T1 owner's tiles and accessories go with
>    them to the T2. §7.1 did not have this as an objective. §6.2 had treated carry-over as a residual
>    exposure and defaulted to *"T2 ships complete with T2-released parts."* **The decision makes
>    carry-over an objective, and the design now has to deliver it** (§7.4 (5), `REQ-UPG-03`).
> 2. **It avoids the regulatory issues** of §6.3 and §6.4. No wellness unit becomes a medical device in
>    the field, and no T1 unit needs a medical-device build history.
> 3. **It stops purchasers from getting round the T1 → T2 price differential with a rolling upgrade**,
>    where a T1 owner assembles T2 capability part by part instead of buying the T2 as a whole. §7.1 did
>    not weigh this either. **It is what turns `OI-UPG-01` from a regulatory hedge into a requirement**:
>    three T2 parts fit interfaces every T1 unit has (§3.3), so without a device-side gate a rolling
>    upgrade is not prevented, only undocumented (§7.4 (4), `REQ-UPG-01`).
>
> **Status of what follows.** §7.1–§7.3 are the Rev 1 recommendation, left as written because the
> principal took them as written. §7.4 applies the decision across the design. §7.5 states the three
> requirements it derives. §7.6 lists every document changed. **No price, cost figure or firmware
> constant changes.** The one locked decision touched is `CLAUDE.md` §1, which records the upgrade model
> and the module carry-over as invariants (CLAUDE.md Rev 52).

### 7.1 The recommendation (Rev 1, taken as written)

1. **T1 → T2 is (a), a new unit.** Trade-in is a commercial option, not a manufacturing route. **No T1
   unit is converted**, by the depot, a partner or the user.
2. **T1 carries no populated T2 content.** It carries only what the shared tooling makes anyway (§3.2):
   boss contact positions, socket geometry, hub enclosure features. It carries no A16 mounting or
   connector, no 21-channel ADS1299 population, no T2 cap connector and no compliance supply.
3. **The TMS window is a T2 layup feature.** T1 outer bowls are laid up without it, keeping L2
   continuous. **Every T2 outer bowl carries it**, Pro Entry included, so that **Pro Entry → Pro Full**
   stays an addition of the applicator, its supply and software to a device already built as T2, not
   a new bowl. That depends on the Pro Entry hub's power path. If TMS needs a T2 hub variant
   (`OI-PWR-02`, `OI-PWRTH-07`), Pro Entry → Pro Full is a hub swap, which is a depot task inside one
   cleared device family, not a wellness conversion. **Confirming that the window is a layup choice and
   not a mould feature is `OI-UPG-05`.**
4. **The device's tier is issued at manufacture** as the device-bound signed entitlement
   `NP-PWRSRC-001` D-9 already chose for F4, extended to modality gating (`OI-UPG-01`). It is needed
   under every model. Under (a) it is written once.
5. **The §6.6 questions go to counsel** under the existing RISK-03 engagement (`OI-UPG-02`). Q1, Q2,
   Q6 and Q7 bear on (a) as well.

### 7.2 Why, and what it costs

**For it:**
- **Two provisions cannot be added after manufacture** (§4.2). A conversion model therefore forces
  populated T2 content into every T1 unit, or reworks factory-only assemblies at the depot.
  `CLAUDE.md` §2.1 records every T1 configuration as gross-margin negative, so the first path loads
  cost where the product can least carry it. No figure is stated: `NP-COST-001` cannot price A16,
  its bank or the window, and §1 explains why none is needed.
- **Every T1 unit would carry regulatory provisioning too** (§6.3, build history), not just hardware.
- **It is the only model with no regulatory transition in the field** (§6.2).
- **It keeps T1's shielding simpler**: no window discontinuity in L2 (§4.2 (ii)).
- **It needs no new service capability.** Under (b) the depot would need `EMF-1`-class measurement,
  and `EMF-1` has never run on anything.

**Against it, stated rather than dismissed:**
- **The "customer upgrading T1 → T2" buys a second device.** Whether that is commercially acceptable
  is Product's call. Q7 may make it moot: if T2 is prescription-use and sold to clinics, the T2 owner
  is usually not the T1 owner.
- **Trade-in needs a disposition route** for returned T1s, and a UHDR-safe one (`OI-UPG-06`).
- **The two assuming documents** (§2.1) need no edit, because neither requires conversion. The
  `OI-TACSDRV-06` row's phrase *"the cap connector's shell opening"* assumes an outer-bowl opening that
  nothing in the record puts there (§4.1). It is corrected in `NP-HW-TACSDRV-001` Rev 3.

**What would overturn it:** counsel answering Q3 favourably **and** Product showing that conversion is
worth provisioning every T1 unit for. Both would have to come before **MECH-1**, because the boss and
the outer-bowl layup are fixed there.

### 7.3 What this means for `OI-TACSDRV-01`

| Question | Under the recommendation (a) | If the principal chooses (b) instead |
|---|---|---|
| **Q1: own T2-only board** | **Holds as written, and §4.1.1 (e)1's saving holds in full.** T1 carries no A16 content. It does not even carry a populated connector footprint, only the boss positions the shared tool makes | Holds, with the reduced saving §4.1.1 (g) describes, **plus** the 21-channel ADS1299 population §4.2 (i) adds to every T1 PAN |
| **Q2: sources at the PAN** | **Unaffected.** Still conditional on `OI-TACSDRV-04` (PAN thermal) before MECH-1 | Unaffected in principle. The depot would also need a procedure to fit a board to a laminated carrier, which does not exist |
| **Q3: compliance-supply magnetics on the Hub PCB** | **Survives.** They are populated on T2 hubs only. A T2 hub is a T2 population of A9, a smaller variant than the whole stage (e)1 kept off A9 | **Weakens as (g) said.** Every T1 hub carries the supply populated, or the conversion touches two assemblies (PAN and hub) |
| **`OI-TACSDRV-01`'s dependency on `-06`** | **Discharged (Rev 2): the principal took (a).** `OI-TACSDRV-01` then waits only on the principal's call on §4.1.1 and on `OI-TACSDRV-04` | Stays live. Q3 should then be re-analysed |

### 7.4 The decision applied, across the design

Each row names what the decision changes, where it lands, and what stays open. Where a row is
**settled**, it is settled by §7.0 and needs nothing further. Where it is **open**, the table names
the item that carries it.

| # | Area | What the decision means | Lands in | Settled / open |
|---|---|---|---|---|
| **1** | **T1 hardware carries no populated T2 content** | The T1 PAN carries **one** ADS1299 (8 channels), no A16 mounting or connector and no T2 cap connector. T1 hubs are the T1 population of A9, with no compliance supply. T1 carries only what the shared tools make anyway: boss contact positions, socket geometry, hub enclosure features (§3.2). **`NP-DRV-SHELL-002` §3.5's *"8 T1 / 21 T2"* now describes two build populations, never a field change.** No T1 [BOM](GLOSSARY.md#bom) line moves: Rev 1 costed nothing for provisioning, so there is nothing to remove | `NP-HW-TACSDRV-001` §4.1.1 (g), §9 | **Settled.** `OI-TACSDRV-05` (N4's T2 sizing) is unaffected |
| **2** | **The TMS window is a T2 layup feature** | T1 outer bowls are laid up **without** it, so L2 stays continuous. **Every T2 bowl carries it, Pro Entry included**, so Pro Entry → Pro Full never needs a new bowl | `NP-HELMET-GEOM-001` §2 (note) | **Open until `OI-UPG-05`** confirms it is a layup choice and not a mould feature. **Time-boxed to MECH-1** |
| **3** | **No service tier changes a unit's tier, the depot included** | Nothing in `service-network.md` §8.1 converts T1 to T2. The depot never needs `EMF-1`-class attenuation measurement **for conversion** (§5.2). **Pro Entry → Pro Full stays inside T2.** It adds the applicator, its supply and software to a unit already built as T2. If TMS needs a T2 hub variant (`OI-PWR-02`, `OI-PWRTH-07`), the hub swap is a depot task inside one cleared device family, not a tier change | `service-network.md` §8 note | **Settled.** The Pro Entry hub question stays with `OI-PWR-02` / `OI-PWRTH-07` |
| **4** | **A T1 unit cannot be upgraded piecemeal** (the principal's third reason) | Three T2 parts fit interfaces every T1 unit has: **T2-D** in a socket, **cervical VNS (A14)** on the hub accessory port, and possibly the **qEEG cap** (§3.3). Physical absence stops A16, the 21-channel bank, the T2 power path and the window. It does not stop those three. **So the price differential and the regulatory line both depend on a device-side gate that does not exist yet.** The same applies to T2 **software** (sLORETA, FHIR R4, LSL, the scripting API, HIPAA cloud, the anonymized session tag). Today the app holds the tier as UI state, and `NP_PROTO_FLAG_T2_TIER` is computed by the app and read by nothing **Since 2026-12-30 T2-D is no longer one of the three (§3.3 note).** The 1170 nm applicator joins the list if it plugs into anything a T1 unit has, which is not decided and must be asked. The gate is needed either way | `REQ-UPG-01`, `REQ-UPG-02` (§7.5); `NP-PWRSRC-001` §6.2 note | **Requirement stated; not implemented** (`OI-UPG-01`) |
| **5** | **Modules carry over** (the principal's first reason) | A T1 owner's tiles (T1-A, T1-B, T1-C), the A13 [VNS](GLOSSARY.md#vns)/HRV clip, audio cups, the intranasal [Y-probe](GLOSSARY.md#y-probe) and the lens go with them to the T2 they buy. That constrains three things. **(i) Interfaces.** Every module interface a T1 configuration ships stays compatible on every T2 configuration (`REQ-UPG-03`). One production line makes the *mechanical* interfaces common already. The risk is the other layers: the module inventory protocol, the T2 population of the hub's accessory ports, and a socket revision applied to one tier only. **`OI-MMSOCK-12`'s socket change (19 → 20 contacts, P-6) must land on both tiers before socket tooling**, which the shared tool makes automatic mechanically and `REQ-UPG-03` makes binding in firmware. **(ii) Part release.** A carried module becomes a component of a 510(k) device. Rev 1 §6.2's clean answer was a tier-common part number released under the QMS. **Until counsel answers Q2, every module that can carry over is built as a tier-common part number under the QMS from first production.** That is the conservative reading, and the only one that cannot strand a module already sold. It puts medical-device build controls on **modules**, not on T1 **units**, which is the narrow form of the exposure §6.3 put on every unit. Its cost is not stated here (`OI-UPG-04`). **(iii) The sharpest case.** A carried **A13** clip supplies the R-peaks for A14's cardiac interlock on T2 (`OI-CVNSHW-03`). So a module first sold as wellness hardware becomes part of a hazard control on a 510(k) device. Q2 must answer for A13 by name | `REQ-UPG-03` (§7.5); `NP-FW-MMSOCK-001` `OI-MMSOCK-12`; `NP-HEX-ZM-001` §4a note | **Interfaces: requirement stated.** **Release conditions: open** (`OI-UPG-02` Q2, `OI-UPG-04`) |
| **6** | **What a T1 owner buys when they move to T2** | They buy a whole T2 unit, but not the modules they already own. **`commercial-model.md` §2.1 has no T2 offering without modules**: every configuration there ships with its own box contents. Defining that offering is Product's. **No price is set here or may be set before `OI-HEXTILE-06`** (`OI-COST-10`). The differential the principal's third reason protects is the **unit's** differential: base hardware plus T2 content. Carried modules lower what the owner pays for the move by exactly what they already paid, which is the point of the first reason | `commercial-model.md` §2.2 note | **Open** (`OI-UPG-04`, Product) |
| **7** | **Module identity crossing devices** | A tile's [UID](GLOSSARY.md#uid) is SHDR-class (`NP-HEX-ZM-001` §4). **A UID that turns up first on one device and later on another links those two devices' SHDR records**, which amounts to *"one owner held both, and moved from a wellness unit to a medical one."* SHDR is linked to device ID and [warranty token](GLOSSARY.md#warranty-token) only, never to a person (`CLAUDE.md` §5.1). A cross-device join is the kind of inference §5.1's rule 1 exists to stop. Nothing uploads module UIDs today, so **nothing leaks yet**. The decision makes the case routine, where before it was an edge case. `NP-HW-NASAL-001` §6.2 met the same shape for sleeve serials | `data-architecture-detail.md` §5.1 note | **Open** (`OI-UPG-07`). **Until it closes, no module UID enters an SHDR upload** |
| **8** | **Labelling and promotion** | Rev 1 §6.2 stands: **T1 is never presented as upgradeable to a medical device.** Carry-over adds a second constraint. **That T1 modules carry over to Pro is itself a promotional claim linking a wellness product to a 510(k) device, so it is not published until counsel has answered Q1 and Q2** | `marketing-notes.md` note | **Open** (`OI-UPG-02`) |
| **9** | **The T1 unit, afterwards** | It remains the owner's, a wellness unit for its whole life, with its own UHDR partition. If trade-in is offered, `OI-UPG-06` binds. **The owner's session history reaches the T2 only by the user's own route**: the user-keyed backup in `CLAUDE.md` §5.1, never a NeurOne-mediated migration, because NeurOne never holds the key. Whether a backup restores onto a *different* device is not specified anywhere in the record, so it is added to `OI-UPG-06` | — | **Open** (`OI-UPG-06`) |
| **10** | **Charger** | Unchanged. A T2 ships its own configuration's charger under `commercial-model.md` §2.2, and the T1 keeps its own. A charger is not a module in the sense of reason 1 | `commercial-model.md` §2.2 note | **Settled** |
| **11** | **The two documents that assumed an upgrade** (§2.1) | `NP-THERM-COOL-001` Rev 6 and `NP-ENV-OPRANGE-001` §2 say *"a customer upgrading T1 → T2 meets the same usage limit"*. That stays true under (a), because the customer buying a T2 meets the same envelope. **No edit** | — | **Settled** |
| **12** | **`OI-TACSDRV-01`** | Its dependency on `-06` is discharged (§7.3). It now waits only on the principal's call on `NP-HW-TACSDRV-001` §4.1.1 and on `OI-TACSDRV-04` | `NP-HW-TACSDRV-001` §9 | **Settled** for `-06` |

### 7.5 Requirements the decision derives

`CLAUDE.md` §18 / `NP-CONV-001` §7.1: each row says **what fails** and **where it traces**. Rev 1
raised none, because no decision existed for one to trace to. The first three trace to §7.0; the fourth (added Rev 4) traces to the first two and to §7.8. **What they
do not fix is left open:** how strictly a gate must refuse beyond these floors depends on counsel's
answers, and stays in `OI-UPG-01` / `OI-UPG-02`.

| ID | Requirement | What fails if it is not met | Traceable to | Verification | Status |
|---|---|---|---|---|---|
| **REQ-UPG-01** | **A unit whose tier identity is T1 never has a T2 modality enabled or a T2 software feature unlocked, whatever is attached to it.** Stimulation: the enables for **cervical VNS**, **clinical tACS / HD-tDCS** (`NP_SAFETY_EN_CLIN_STIM`), **1170 nm deep PBM** (T2-D) and **TMS** are never granted on a T1-identity unit. They are refused **in the partition that owns the enables** (`CLAUDE.md` §4.2), not by the app. Software: sLORETA, FHIR R4, LSL, the scripting API, HIPAA cloud and the anonymized session tag unlock only against the device's **signed** tier identity. They never unlock against app UI state or the app-computed `NP_PROTO_FLAG_T2_TIER`. **Fail closed:** a unit whose identity is missing or does not verify is T1. **The refusal is presented as F4** (`NP-PWRSRC-001` §6.3). Nothing the user can buy for this unit clears it, so it must never be presented as a missing module (F1) | **(i)** A T1 unit plus a T2-D tile, the A14 accessory or the qEEG cap delivers T2 therapy on a unit never built, accepted, labelled or cleared as T2. That is the rolling upgrade §7.0 forbids, and it is §6.4's unwitnessed wellness-to-medical transition, with a laser and a prescription-predicate stimulator among the parts. **(ii)** The same through software, with no hardware at all. **(iii)** An app-trusted flag is bypassable by any app that sets it (`RISK-PWRSRC-10`) | **§7.0** (the principal's decision, reasons 2 and 3). §3.3 (which parts physical absence does not stop). `NP-PWRSRC-001` D-9 (principal): the mechanism, a device-bound signed entitlement redeemed where the enables are owned. `RISK-PWRSRC-10` | Test: a T1-identity unit with each of T2-D, A14 and the cap fitted, running a protocol for each T2 modality. The enable is never asserted, and the refusal is reported as F4. The same with the identity erased and with it corrupted. The app with the tier forced to T2 in UI state: nothing unlocks. Analysis: every T2 enable path passes the gate | **Stimulation half IMPLEMENTED in firmware, Rev 3 (§7.7). Not in force:** placeholder authority key, so every unit is T1 (`OI-UPG-08`). **Software half NOT IMPLEMENTED** (`OI-UPG-01`) |
| **REQ-UPG-02** | **The tier identity is written once, at manufacture, bound to the device and signed. No field path writes or changes it**: not the app, [OTA](GLOSSARY.md#ota), a service partner, the depot or a purchase. A path that could write it is a defect | A writable tier identity is a conversion route. By depot it is (b), by purchase or OTA it is (c) or a rolling upgrade by software, and §7.0 rules out all three. It would also re-open every §6.3 obligation for every unit that *could* be written | **§7.0.** `NP-PWRSRC-001` D-9 (*"device-bound"*). §5.1's tier-identity row, which under (a) is *"issued at manufacture"* | Inspection: no write command, OTA payload or service tool that addresses the identity after final acceptance. Test: an attempt to rewrite it through every externally reachable interface is refused | **Firmware IMPLEMENTED, Rev 3 (§7.7)**: [OTP](GLOSSARY.md#otp) record, no write path. **Manufacturing step NOT IMPLEMENTED** (`OI-UPG-08`) |
| **REQ-UPG-03** | **Every module interface a T1 configuration ships is kept, compatible, on every T2 configuration**: the tile socket (mechanical, electrical, and the module inventory and UID protocol), the hub accessory ports that A13, the audio cups and the intranasal probe use, and the [lens mount](GLOSSARY.md#lens-mount). **A change to one of these interfaces is made to both tiers or to neither** | The principal's first reason fails. A T1 owner's modules are stranded on the T2 they bought, which is the one thing §7.0 promised that owner | **§7.0**, reason 1 | Inspection at each interface's design review: one interface specification for both tiers. Test: every T1-released module type is inventoried and runs its T1 protocols on a T2 unit | **Stated.** First application: `OI-MMSOCK-12` (P-6) |
| **REQ-UPG-04** | **No unit leaves manufacture without a tier-identity record that the unit itself has verified, carrying the tier and the helmet hardware version in its build record.** The record is written once, after the unit's own UID has been read, by a step that refuses a unit whose OTP window is not blank, checks the hardware version against the board's revision before it programs, reads the record back, and then accepts the unit only if its own tier report reads reason `OK`, the build record's tier and the build record's hardware version. The debug port is locked after that acceptance (§7.9) | A unit shipped blank behaves as T1 but keeps a window that stays programmable, which is `REQ-UPG-02`'s defect. A record written with a version that does not match the board is permanent, because OTP cannot be corrected, and states a layout the helmet does not have in every session record | `REQ-UPG-01`, `REQ-UPG-02`; §7.8 (the hardware version); `OI-UPG-08` (ii), (iii); `OI-UI-KMP-10` H6 | Inspection of the procedure and its records; test: a unit with a non-blank window, a wrong version, a bad signature and a blank report are each refused before acceptance | **Host part built** (`common/npps-core/src/tier_record.rs`: record builder, firmware-equivalent verifier, the refusals of steps 2, 3, 5 and 6, pinned to the firmware's own signer). **Not built:** the signing service, the programming fixture, the key ceremony and the lock, so the step does not run on any unit (`OI-UPG-08`) |

> **`REQ-UPG-01` after 2026-12-30 (decision log, 2026-12-30): only the part's name changes.** Where the row says T2-D, read the
> separate applicator that delivers 1170 nm. The 1170 nm enable is never granted on a T1-identity unit, whatever carries
> the laser and wherever it plugs in. The requirement, its verification and its status stand word for word, and a T2-D
> tile in a socket would still be refused.

> **What these requirements deliberately do not say.** They do not decide how a per-session
> supervision assertion (`OI-PWRSRC-04`) interacts with tier. An assertion may never grant a T2
> *modality* on a T1-identity unit, because `REQ-UPG-01` already forbids that. Whether it may ever let
> a T2-tier **protocol built only from T1 modalities** (`NP-PWRSRC-001` §6.2's `clinical-03` case) run on
> a T1 unit is a separate question. It is §6.4's intended-use question in a new form, so it is added to
> counsel's **Q1** rather than decided here.

### 7.6 Documents changed by Rev 2

| Document | Change |
|---|---|
| `CLAUDE.md` (Rev 51 → 52) | §1 records the upgrade model, module carry-over and the T1 refusal as invariants. The Document Map gains this document |
| `docs/np_hw_tacsdrv_001.md` (Rev 3 → 4) | `OI-TACSDRV-06` **CLOSED**. `OI-TACSDRV-01`'s dependency discharged. §4.1.1 (g) Rev 4 note |
| `docs/np_pwrsrc_001.md` | §6.2 note: *"'T2 only' is a hardware fact"* fails for three parts. `REQ-UPG-01` is the gate, sharing D-9's mechanism and `RISK-PWRSRC-10` |
| `docs/np_helmet_geom_001.md` | §2 note: the TMS window on T2 layups only, pending `OI-UPG-05` |
| `docs/np_hex_zm_001.md` | §4a note: the tile interface is tier-common (`REQ-UPG-03`). The module UID stays out of SHDR uploads until `OI-UPG-07` closes |
| `docs/np_fw_mmsock_001.md` | `OI-MMSOCK-12`: P-6 lands on both tiers (`REQ-UPG-03`) |
| `docs/reference/regulatory-strategy.md` · `service-network.md` · `commercial-model.md` · `marketing-notes.md` · `data-architecture-detail.md` | Notes recording the decision and each one's row in §7.4 |
| `docs/status/pending-decisions.md` · `completed-decisions.md` · `document-register.md` · `docs/np_dhf_001.md` · `docs/reference/claude-md-revision-history.md` | The decision logged. Items closed, re-scoped and raised |


### 7.7 Implementation (Rev 3) — what `OI-UPG-01` built, and what it did not

**Built: the stimulation gate (`REQ-UPG-01`, first sentence) and the write-once identity
(`REQ-UPG-02`), in firmware.**

| Piece | Where | What it does |
|---|---|---|
| **Tier-identity record** | [STM32G071](GLOSSARY.md#stm32g071) OTP, offset `0x40` (`np_safety_config.h`) | 72 bytes: magic `NPTI`, version, tier code (T1 `0x01` / T2 `0x02`), two reserved bytes, and an [Ed25519](GLOSSARY.md#ed25519) signature over `"NeurOne.TierId.1"` ‖ those 8 bytes ‖ **the part's 96-bit factory UID**. OTP can be programmed once and never erased, and **the firmware contains no OTP write path**, so no field route writes it (`REQ-UPG-02`). The UID in the signed message makes it **device-bound** (D-9): a genuine T2 record copied into another unit names the wrong UID and fails there |
| **Tier authority key** | Compiled into the signed safety image (`NP_TIER_AUTHORITY_PUBKEY_INIT`) | **Not** the OTP root session key. That key's holder signs every [session descriptor](GLOSSARY.md#session-protocol), and a party able to sign sessions must not thereby be able to sign a tier. Compiled in rather than read from OTP, so that nothing on a blank unit's OTP can nominate its own authority. **Today it is an all-zero placeholder, and that fails closed**: no record verifies, so every unit is T1 (`OI-UPG-08`) |
| **SW01-M10 `np_tier_identity`** | `firmware/safety_mcu/src/np_tier_identity.c` (Class C) | At power-on, verifies the record once. **Only a record that verifies, for this UID, naming T2 makes the unit T2.** An image with no key, a blank window, a malformed record, a bad signature, a record from another unit or a signed T1 record all mean T1. The verdict is held as a pattern word and its complement, so a RAM bit-flip reads as not-T2. Every main-loop iteration it strips `NP_SAFETY_EN_T2_MASK` (cervical VNS, TMS, 1170 nm, clinical tACS / HD-tDCS) from the granted mask. It runs after the [watchdog](GLOSSARY.md#watchdog) tick, the only place a grant is made, and before charge accumulation and the [GPIO](GLOSSARY.md#gpio) write. **It withholds, it does not fault:** T1 lines requested alongside stay granted, as the cardiac interlock withholds only cervical VNS |
| **Tier report** | MISO window bytes 20–25 (`np_safety_tier_report_t`, `np_spi_wire_types.h`) | The tier, the reason code, and whether a T2 line was withheld on this beat. **The reason code makes a blank unit visible:** it behaves exactly like a signed T1 unit, and only final acceptance can tell them apart. `REFUSED` records what someone tried to run, so it goes to the user's own app and **never to SHDR** |
| **Hub admission** | `np_protocol_tier_admit()`, called by `np_runner_load()` | Refuses a protocol naming any T2 modality on a unit the [MCU](GLOSSARY.md#mcu) does not report as T2. The result is `NP_HUB_ERR_TIER_F4` (-19), or `NP_HUB_ERR_TIER_UNVERIFIED` (-20) before the first report, which is not F4 and is retried. **T2-ness is derived from the modality set.** `NP_PROTO_FLAG_T2_TIER` is still sent by the app and read by nothing, so setting or clearing it changes nothing. That closes `RISK-PWRSRC-10` **for protocols naming a T2 modality**. It does **not** close it for §6.2's other case, a T2-tier protocol built only from T1 modalities (`clinical-03`). No such protocol is designated yet (`OI-PWRSRC-06`), and whether one may run on T1 under supervision is counsel's Q1. That case needs a signed designation the MCU or hub can read, and the modality set cannot supply it This is the only gate for the **qEEG cap**, which senses, has no enable line, and so cannot be withheld by the MCU |

**Verified on host, not on silicon.** `np_tier_identity_tests` signs records with Monocypher's [RFC 8032](GLOSSARY.md#rfc-8032)
signer under a test key and verifies them with the `np_crypto` verifier the image links. It covers:
blank; signed T2 for this unit; signed T1; a genuine T2 record from another unit; the tier byte edited
after signing; one signature bit flipped; a different signer; a signature made without the domain
string; four format rejections; each T2 line requested alone beside a T1 line; and the report.
`np_tier_identity_nokey_tests` builds the same source with the shipped placeholder, and shows a
perfectly signed T2 record still yields T1 without the record even being read.
`np_hal_platform_tests` covers the two new [HAL](GLOSSARY.md#hal) reads. `np_protocol_tests` covers the hub admission,
including *"clearing the app flag does not get cervical VNS past a T1 unit"*. Mutation-checked:
forcing the verdict to T2 fails 44 checks in the keyed suite and 4 in the no-key suite, and dropping
the UID from the signed message fails the positive case. **The main-loop placement of the gate is
verified by inspection only**: `np_safety_main.c` has no host test. It adds a row to the SW01-M10 [FMEA](GLOSSARY.md#fmea)
(`NP-FMEA-001` §3.10).

**Against §7.5's verification column:**

| Verification asked for | Status |
|---|---|
| T1-identity unit, each of T2-D, A14 and the cap fitted, a protocol per T2 modality: enable never asserted | **Host-tested at the gate** (each T2 line, alone and together) and **at the hub** (each of the six T2 modalities, the cap included). On a unit: not run, and no T2 part exists to fit |
| The same with the identity erased and corrupted | **Host-tested**: blank, all-zero, bad magic / version / reserved / tier code, flipped signature bit, edited tier byte |
| App with the tier forced to T2 in UI state: nothing unlocks | **Stimulation: yes, by construction.** Nothing the app sends reaches the gate. **Software features: not built.** No app code consumes the signed identity yet (`OI-UPG-01`, app half) |
| Analysis: every T2 enable path passes the gate | **Done by inspection.** One grant site (`np_spi_watchdog_tick`), one gate after it, and nothing after the gate adds a bit |
| `REQ-UPG-02` inspection: no write command, OTA payload or service tool addresses the identity | **Firmware: yes.** No OTP write code exists in the safety image, and no [SPI](GLOSSARY.md#spi) frame carries the record. The manufacturing tool that writes it does not exist yet (`OI-UPG-08`) |
| `REQ-UPG-02` test: a rewrite through every external interface is refused | **Not run.** It needs silicon and the debug-port lock state (`OI-UPG-08`) |

**Not built, and why each is not a detail:**

1. **No unit is T2 yet, by design.** The authority key is a placeholder until a key ceremony generates it
   and a T2 image is built with it. The [safety MCU](GLOSSARY.md#safety-mcu) is never updated by automated OTA, so a key rotation
   is a user-confirmed safety-image update. Its custody, and whether the image carries one key or a
   short list, are `OI-UPG-08`'s to decide.
2. **The record is not written by anything.** Manufacturing needs a programming step that writes every
   unit's record, **T1 included**, before final acceptance. The step must reject a unit whose MCU reports
   reason `BLANK`. A T1 unit shipped blank behaves correctly, but its window stays programmable, and a
   window that is programmable in the field is `REQ-UPG-02`'s defect. That, and locking the debug port
   ([RDP](GLOSSARY.md#rdp)), are `OI-UPG-08`.
3. **The app half.** `REQ-UPG-01`'s software sentence (sLORETA, FHIR R4, LSL, the scripting API, HIPAA
   cloud, the anonymized session tag unlock only against the signed identity) has no implementation.
   Neither does F4 presentation. **Nothing carries the hub's load status to the app today, for any
   error**: `np_hub_control_main.c` discards `np_runner_load()`'s return. So `NP_HUB_ERR_TIER_F4` exists
   but cannot yet reach the user as F4. Both stay in `OI-UPG-01`.

**Documents changed by Rev 3:**

| Document | Change |
|---|---|
| `firmware/safety_mcu/` | New SW01-M10 (`src/np_tier_identity.c`), its main-loop gate and report, two HAL reads (`platform/np_hal_otp.c`), record layout and placeholder key (`include/np_safety_config.h`), `NP_SAFETY_EN_T2_MASK` (`include/np_safety_protocol.h`), tests `np_tier_identity_tests` and `np_tier_identity_nokey_tests`, and HAL cases in `np_hal_platform_tests` |
| `firmware/common/include/np_spi_wire_types.h` | Tier codes, reason codes, `np_safety_tier_report_t` (window bytes 20–25) |
| `firmware/hub_control/` | `np_protocol_uses_t2_modality()`, `np_protocol_tier_admit()` and its call in `np_runner_load()`; tier report parsing in `np_safety_spi.c`; `NP_HUB_ERR_TIER_F4` / `NP_HUB_ERR_TIER_UNVERIFIED`; admission cases in `np_protocol_tests` |
| `.github/workflows/` (3) · `firmware/CMakeLists.txt` | Class C selection regex and counts 8 → 10, total 40 → 42 |
| `docs/np_fmea_001.md` (Rev 8 → 9) | §3.10 SW01-M10 |
| `CLAUDE.md` (Rev 53 → 54) · `docs/np_pwrsrc_001.md` · `docs/reference/regulatory-strategy.md` · `docs/status/*` · `docs/np_dhf_001.md` · `docs/reference/claude-md-revision-history.md` | *"No such gate exists"* corrected to what exists, and what is not in force. `RISK-PWRSRC-10` status. `OI-UPG-08` raised |

### 7.8 The helmet hardware version in the tier identity (Rev 4) — decided, not built

**Decided by the principal, 2026-10-09, under `OI-UI-KMP-10` (H6, H7).** The record is the one place a
unit's identity is written once at manufacture, bound to the part and signed. The helmet hardware version
is a fact of the same kind: it says which physical layout carried a session, a socket address names a
place on the head only on a given layout, and nothing in the field may change it. So it joins the record.
The requirement rows are `SWR-HV-06` and `SWR-HV-07` in `NP-SW-001` §6.3.2; this section is the design
they rest on. **Status at Rev 7:** the firmware half is built and host-tested (the byte-5 split, record version `0x02`, the domain string `NeurOne.TierId.2`, the verifier, the version in the tier report, the hub function and the hub-side refusal). The factory step (§7.9, `REQ-UPG-04`) and the default's removal are not. The status cells of `SWR-HV-06`, `SWR-HV-07` and `SWR-HV-08` in `NP-SW-001` §6.3.2 are the record, and the rest of this section is kept as it was decided. The sentence this replaces said none of it was built, which was true at Rev 4.

**What the decision says.**

1. **The hardware version is part of the tier identity.** It is the upper nibble of the tier byte, record
   byte 5. The lower nibble keeps the tier (T1 `0x1`, T2 `0x2`). Four bits give at most 16 hardware
   versions, which is an assumption with no derivation (`UC-080`, `ASSUMED`; a wider field is the safe
   direction, a narrower one is not).
2. **It is read by the processor that reads the tier identity**, the safety MCU (`np_tier_identity.c`),
   and the [main processor](GLOSSARY.md#main-processor) receives it over the SPI link with the tier report. One firmware function
   returns it.
3. **It is a manufacture-written, one-time-programmable value.** It sits inside the signed body (bytes
   0 to 7), so the Ed25519 signature binds it to the unit's 96-bit UID exactly as it binds the tier: a
   record copied onto another board names the wrong UID and fails. Nothing in the field writes or changes
   it (`REQ-UPG-02` applies to it unchanged).
4. **The default is 1 until there is a hardware version 2.** A unit with no readable version (no record,
   a malformed record, one that does not verify, or an upper nibble of 0) reads as version 1 and is not
   faulted. The tier verdict is unchanged: it still fails closed to T1. The two are independent.
5. **The default has an end.** It is removed in the same change that adds the version 2 layout-table
   entry, the version 2 zone lists and the variant-creation automation. That removal is a checked item on
   the increment record, because after version 2 exists an unreadable record would otherwise state a
   layout the helmet may not have. **The item is checked by the build (Rev 7):** the generated
   socket table (`firmware/hub_control/src/np_socket_layouts.generated.c`) is a compile error once it holds a
   second hardware version while `NP_HW_VERSION_DEFAULT` is defined. The apps' two defaults
   (`DEFAULT_HARDWARE_VERSION`, `defaultHardwareVersion`) are outside that build and stay on the item by hand.
6. **The factory step agrees.** The programming step of `OI-UPG-08` writes the version with the tier. It
   checks the version against the board's revision before programming, since OTP cannot be corrected: a
   helmet written with the wrong version is scrap or must be re-labelled. The step reads the record back,
   and the acceptance check refuses a unit whose report does not read the version its build record says.
   The step is designed in §7.9 (`REQ-UPG-04`).
7. **There are no legacy records.** No hardware is built and no record has been written, so the record
   format changes in place. `NP_TIER_RECORD_VERSION` moves from `0x01` and the signing domain string
   `NeurOne.TierId.1` changes to a new 16-character string, with the verifier and `np_tier_identity_tests`
   changed to match. An upper nibble of 0 is not a version; it falls under item 4.

**The increment rule.** The version is incremented with each significant change to the helmet design that
is turned into hardware: a change that affects socket layout, thermal or power characteristics, or anything
else that could affect what is delivered to the wearer. An increment obliges, in the same change: a new
entry in the layout table (`OI-UI-KMP-10` H4a), zone socket lists for the new version (H5), a review of
which protocol families span the old and new versions, and a check on whether any protocol's admissibility
under `docs/np_ses_pwr_001.md` changes with the new thermal and power figures. The decision record per
increment is not specified (open, below).

**What this section changes in §7.7 and what it leaves.** Nothing built in Rev 3 is altered: the gate, the
verdict held as a pattern word and its complement, the key, the tier report and the hub admission all stand.
The additions are the byte-5 split, the new record version and domain string, a version field in the tier
report, and the one function. §7.7's description of the record (*"version, tier code (T1 `0x01` / T2
`0x02`)"*) is the Rev 3 state and is not rewritten: it is a record of what was built.

**Consumers, none built.** The session record the helmet writes at the start of a session carries it
(`SWR-HV-02`); the app reads it before any upload and refuses a protocol for another hardware version
(`SWR-HV-04`); the protocol compiler stamps a protocol with its hardware version and takes zone lists per
version (`SWR-HV-01`, `SWR-HV-05`). How the app reads it from the helmet (a [GATT](GLOSSARY.md#gatt) characteristic) is open.

**Not decided, and not built:**

1. **The wire layout: settled when the code was built (issue #569 package 1).** The window had room. The
   report grew from six bytes to seven, at window bytes 20 to 26 of the 38-byte reply (now bytes 24 to 30 of a 66-byte reply window, `OI-UINT16-01`) the hub already clocks,
   and its checksum now covers bytes 0 to 4, the version included. No transfer and no frame length changed.
   Bytes 27 to 37 stay spare. The text this replaces said the room had not been checked.
2. **The hub-side refusal** of a protocol compiled for another hardware version is **decided** (principal,
   2026-10-28) and stated as `SWR-HV-08` in `NP-SW-001` §6.3.2: it sits with hub admission beside the tier
   check, takes the helmet's version from the safety MCU, and is in addition to the app's refusal. **Built
   since** (`np_protocol_hw_version_admit`, called from the hub's load step; status in the `SWR-HV-08` row).
   At Rev 5 this item read "Not built", because the descriptor then carried no hardware version.
3. **The decision record per increment**, and where it lives (`docs/np_art_001.md` and the [DHF](GLOSSARY.md#dhf) are the
   likely homes).
4. **The board-revision source the factory step checks against.** How the factory knows the board's revision
   is not stated.
5. **What an unverified record's version means once version 2 exists.** After the default is removed, the
   rule for a unit whose record fails to verify (fault, or read as unknown) is to be set in that change.

### 7.9 The factory step that writes and verifies the record (Rev 4) — design, not built

**This is the design for `REQ-UPG-04` and for `OI-UPG-08` (ii) and (iii), extended to carry the hardware
version of §7.8.** It was first pointed at `NP-FAI-001`, and that was the wrong home: `NP-FAI-001` defines how
a [first article inspection](GLOSSARY.md#fai) of a hardware artifact is written and run, and its §1 puts routine production
steps out of scope. This is a production step, so it is specified here, with the open item that owns it. A
standalone manufacturing procedure is the later home once a manufacturer, a programming fixture and a
signing service exist; this section is what that procedure must satisfy. **Nothing here is built, and no
tool, fixture, signing service or key exists.**

**Inputs.** The unit; its build record, which names the tier (T1 or T2), the helmet hardware version and the
board revision; and the tier authority's signing service (key custody is `OI-UPG-08` (i)). The signing
service is separate from the session-signing root key by design (§7.7).

**The step, in order.** Every stage that fails ends the unit's run through the step; nothing is retried on
the same OTP window.

1. **Read the unit.** Read the part's 96-bit factory UID from the unit. The signing service never takes a
   UID it did not read in this run.
2. **Check the window is blank.** Read OTP at offset `0x40` for the 72 bytes. Anything other than the erased
   state ends the run: the unit is quarantined, because a programmed window cannot be programmed again.
3. **Check the build record.** The tier and the hardware version must be values the programme has released
   (a T2 record is signed only against a T2 build record; a version is signed only if it is on the list of
   released hardware versions). **The hardware version must agree with the board's revision**, through a
   mapping owned by the hardware design: board revision to hardware version. How the factory reads the
   board's revision from the unit or its marking is not stated (§7.8, open).
4. **Compose and sign.** Build bytes 0 to 7: magic, record version, the byte-5 value (hardware version in the
   upper nibble, tier in the lower), two reserved zero bytes. The signing service signs the domain string,
   those 8 bytes and the UID read in step 1, and returns the 64-byte signature.
5. **Program.** Write the nine 64-bit double words. Read each back as it is written.
6. **Verify on the unit.** Reset the unit and let its own tier module verify the record. Read the tier
   report. **Accept only if the reason reads `OK`, the tier equals the build record's, and the hardware
   version equals the build record's.** A blank report, a T1 reading where T2 was written, or a wrong
   version refuses the unit. The report field for the version does not exist yet (§7.8).
7. **Lock.** Lock the debug port (read-out protection) only after step 6 passes, so the window cannot be
   reprogrammed or read out in the field. The lock is part of `OI-UPG-08` (ii); its exact setting for the
   part is not established here.
8. **Record.** The unit's production record keeps the UID, the tier, the hardware version, the board
   revision, a hash of the signature, the operator and the time. The UID is a device identity and no user
   exists at this point.

**When a unit is refused.** A unit refused at step 2, 3 or 6 is dispositioned by Quality. One written with a
version that does not match its board cannot be corrected. It is scrap, or it is built into the hardware
version its record names if its board is compatible with that version, which Quality decides. A unit whose
window is blank at the end of manufacture is not shipped, even as T1: a T1 unit left blank behaves
correctly but keeps a programmable window, which is `REQ-UPG-02`'s defect.

**Why the order matters.** Step 3 comes before signing and step 4 before programming, because the signature
is bound to the UID and the byte-5 value and nothing after programming can change either. Step 6 reads the
result from the unit itself, not from the programmer, so the check is the unit's own verdict. Step 7 comes
after step 6 so that a failed run can still be diagnosed.

**Host part built (issue #569 package 8).** The byte-level stages that need no manufacturer exist as `tier_record.rs` in `common/npps-core`: the body and signing message of step 4, the assembly of the 72 bytes from a returned signature, the blank check (step 2), the build-record check (step 3, with the released list and the board's version as inputs), the nine-word programming and read-back check (step 5) and the acceptance check on the unit's own report (step 6), plus a verifier that gives the safety MCU's verdict on every genuine record. Its signature check is stricter than the MCU's in two cases that no genuine record is in (`OI-UPG-10`). It holds no key and no signer, and chooses none of the items below. What waits for a manufacturer, fixture or signing service, and the decisions it needs, are in `docs/human-input/oi-upg-08-factory-step-scoping.md`.

**Not decided:** the manufacturer and fixture; where the signing service runs and who holds the key
(`OI-UPG-08` (i)); the list of released hardware versions and who maintains it; how the board's revision is
read; the exact read-out-protection setting; and the sampling plan, if the unit is verified on a sample
rather than every unit. The writer's reading is that every unit is verified, because the record cannot be
corrected, and no sampling plan is stated.

### 7.10 The factory step that programs the eMMC RPMB key (Rev 11) — design, not built

> **Rev 11 (2026-11-23).** New section, for `OI-PRIV-32` (NP-PRIV-ANALYSIS-004), GitHub #960. The principal put the
> firmware rollback floor in the eMMC's RPMB (2026-11-23, `docs/human-input/oi-priv-32-firmware-rollback-floor-and-dfu.md`
> §8). RPMB authenticates every write with a 32-byte key programmed once into the eMMC, so every unit needs a factory
> step that programs it. **Where the key comes from is not decided** (`docs/human-input/oi-priv-32-rpmb-key-source.md`,
> Q1 to Q3). This section designs what does not depend on that answer, and raises `REQ-RPMBK-01` to `-06`.

> **Rev 17 (2026-12-20).** **The principal answered the key-source brief:**
> - **Key source (Q1 A).** The RT1062 burns a 128-bit TRNG secret into `SW_GP2` with its read and write locks. The bootloader derives the key from it and the eMMC CID through the DCP, then locks the key mux to the SNVS master key before the application runs. This is subject to three reference-manual confirmations, listed in the brief §8.
> - **Re-programming a blank part (Q2).** Only the factory station, re-run at a service centre, programs a blank RPMB; a signed service authorisation comes later.
> - **Derivation language (Q3).** The derivation follows `OI-SW02-01`, answered B on 2026-12-10 (recorded in PR #1427): `no_std` Rust from the shared core, linked into the bootloader. The DCP calls stay in C.
> - **Who touches the floor.** The bootloader alone reads and raises it.
>
> The key source is still not built: `np_rpmb_key_get` stays the failing stub.

> **Rev 23 (2026-12-22) — the main processor is now the STM32N657, and the key source is re-based on it** (the principal, 2026-12-22; `CLAUDE.md` §4.1;
> `docs/human-input/oi-priv-32-rpmb-key-source.md` §10). Two of the three RT1062 facts this section waits on are only in NXP's NDA
> security reference manual, which NXP would not release; ST publishes the equivalent facts in RM0486. The key is to be derived with
> SAES from the STM32N657's derived hardware unique key (DHUK), which no software reads, and the bootloader increments the hide
> protection level (HDPL) before the application runs. No fuse is burned for the key, so the `SW_GP2` burn and locks, the DCP and
> its key mux in this section, `REQ-RPMBK-08` included, are RT1062 history awaiting the port (`OI-PRIV-117`, `OI-FWHUB-55`).
> Open before it is built: `OI-SEC-03` to `OI-SEC-06` and `OI-SW02-05`. Still not built: `np_rpmb_key_get` stays the failing stub.

**Why it is here.** §7.9 is this programme's home for a production step until a manufacturing procedure exists, and the
first brief suggested provisioning the [RPMB](GLOSSARY.md#rpmb) key *"in the same factory step that writes the tier identity record"*. The
two share a station and a pass, and nothing else: the tier record is in the **safety MCU's** OTP (STM32G071, §7.7), and
the RPMB key belongs to the **main processor** ([STM32N657](GLOSSARY.md#stm32n657)) and its [eMMC](GLOSSARY.md#emmc). So this is a second procedure run in the same
pass, after §7.9 step 6 and before §7.9 step 7, so that every lock, the safety MCU's and the main processor's (`OI-SEC-02`), is
applied last.

**Inputs.** The unit, with its hub board, eMMC and bootloader fitted; the version of the firmware image installed at the
factory; and the key source the principal chooses (Q1). Under the recommended option A, the key never leaves the unit,
so the station supplies no key and holds none.

**The step, in order.** Every stage that fails ends the unit's run through the step.

1. **Read the part.** The bootloader reads the eMMC's CID. Under option A the key is bound to it (the brief, §2.4).
2. **Obtain the key** from the key source. Under option A on the [STM32N657](GLOSSARY.md#stm32n657) the unit derives it from its own hardware key
   (`REQ-RPMBK-09`); nothing is burned for it and the station never sees it. Parts arrive BSEC-closed (the brief §10.3 item 2);
   an open one is refused (`REQ-RPMBK-10`). **Blocker for the station procedure:** this step keys the RPMB before the part is locked,
   and whether the hardware key survives the lock unchanged is not known (the brief §11.5). If it does not, every unit keyed here
   refuses every image for life. **Refuse a key that is all zero or all one bits** (`REQ-RPMBK-01` (c)) before
   anything is sent.
3. **Look before programming.** Read the write counter with a fresh nonce. The part answers *key not programmed*
   (blank), or with a MAC that verifies under this unit's key (a re-run after an interruption), or with one that does not
   (some other key). The last is refused and the part quarantined (`REQ-RPMBK-04` (a)); the second skips step 4
   (`REQ-RPMBK-04` (b)).
4. **Program, once.** Only a part that answered *blank* in step 3 of this run is sent the key-programming request, and
   it is sent once (`REQ-RPMBK-02`).
5. **Prove it.** Read the write counter again with a new nonce. Accept only if the result is OK, the counter has not
   expired, the nonce comes back and the MAC verifies under the key (`REQ-RPMBK-03`).
6. **Write the initial floor**: the signed version of the image installed at the factory, as the floor record the store
   defines (`np_rollback_rpmb_encode()`, at RPMB address 0, `REQ-SW02-16`), and read it back through the store's own
   read (`REQ-RPMBK-05`). The bootloader never writes a first record, so this step is the only writer of one. A keyed RPMB with no floor refuses every image,
   so a unit shipped without this step can never be updated.
7. **Prove it across a reset.** Reset the unit. The bootloader obtains the key again from nothing (which shows the
   derivation is stable across a reset) and reads the floor. Accept only if it reads the value written in step 6.
8. **Record.** The unit's production record keeps the unit ID, a hash of the eMMC CID, the floor written, the step's
   outcome, the operator and the time. **It never holds the key**, under any option.

**After the main processor is locked** (`OI-SEC-02`; the lock comes after this step). Remove all power from the unit, the backup
supply included if the board has one, and power it up again. Only then read the life cycle and repeat step 7. Two of the chip's
security registers keep what they were given until the next cold power-on, and ST requires a power cycle after provisioning (ST
ES0620 Rev 5 §2.2.17, p. 10, every silicon revision). An `NRST` or software reset is not enough. A cold reset needs the `VDD` and
`VDDA18AON` supplies removed (ST RM0486 Rev 5 §13.5.1, p. 363; p. 419); ST does not mention the backup supply, so removing it is
caution. The repeated step 7 also catches a unit whose hardware key changed with the lock, before it ships.

**When a unit is refused.** A part holding another key cannot be re-keyed (one programming per part), so the eMMC is
replaced and the step re-run on the new part; the old part is scrap. A refused programming or a failed proof is treated
the same way. A degenerate key (step 2) is a fault in the key source, not the part: the unit is held, and its eMMC is not
replaced, because programming any part with that key would be permanent.

**Why the order matters.** Step 3 comes before step 4 because a second programming request can change nothing and only
puts the key on the bus again. Step 5 is the part's own answer, under the key, to a nonce it has not seen, so a part that
acknowledged programming and kept nothing, or an interposer replaying an earlier answer, is caught. Step 7 comes after
step 6 because the floor is what the field relies on, and it is read the way the field reads it.

**After manufacture.** The device firmware never programs an RPMB key because it found a blank part (`REQ-RPMBK-06`). A
blank or wrong-key RPMB in the field refuses every image (the principal's condition, first brief §8) until a provisioning
the principal approves runs: a return to a station that runs this step, until a signed service authorisation exists
(the principal, 2026-12-20, the brief §8 Q2).

**Built (host model).** `common/npps-core/src/rpmb_provision.rs` (`CLAUDE.md` §22) models steps 2 to 5 against any RPMB
part: the degenerate-key refusal, the look-first read, the single programming request, the authenticated proving read
with nonce and MAC checks, the refusal of another key, and acceptance of a re-run. Its tests drive an in-memory part
(`SimRpmb`) with switches for a part that drops the key, a replayed answer, a tampered MAC, a wrong response type, an
expired counter and a bus failure. The frame layout and codes are checked against OP-TEE's implementation, not JESD84,
which was not read. **Built (device seam).** `firmware/bootloader/include/np_rpmb_key.h` and the device build's
`np_rpmb_key_saes.c` since 2026-12-23. Until the board says how the eMMC is connected (`OI-FWHUB-62`) it gives an error and wipes the
buffer, so every image stays refused.

**Built:** the RPMB MAC, HMAC-SHA256 in `no_std` [Rust](GLOSSARY.md#rust) from `common/npps-boot`, linked into the bootloader
(`OI-SW02-01`, the principal, 2026-12-10). **Built, host-tested and linked into the bootloader, never run on the part:** the key derivation's
software construction in the same crate (`REQ-RPMBK-07`, `src/kdf.rs`, C entry `np_rpmb_key_derive()` in `np_rpmb_kdf.h`),
with the AES-128 block supplied by the caller; and the STM32N657 key source that calls it (`REQ-RPMBK-09`, `REQ-RPMBK-10`,
`REQ-RPMBK-12`; `np_rpmb_key_n6.c`, `np_rpmb_key_saes.c`).

**Decided, not built** (the principal, 2026-12-20, the brief §8): who programs a blank part after manufacture (Q2: the station
now, a signed service authorisation later).

**Built (2026-12-20): the bootloader alone reads and raises the floor**, which is what keeps the key from the application
(the brief, §2.3, accepted by the principal on 2026-12-20; `REQ-SW02-15` (c) to (f), NP-SW-001). The application records a
confirmation and the bootloader raises the floor at the next boot, before it hands over; the application gets an advisory
copy of the floor; the bootloader wipes its RPMB key buffer before the jump. The seal at the hand-over then
keeps the application from deriving the key itself (`REQ-RPMBK-09`).

**Not built, and not decided:** the signed service authorisation's key and its custody; the factory-side write
of the first floor record in step 6 (the record format and the store are built, `REQ-SW02-16`,
`np_rollback_rpmb_encode()`); the station, fixture and authorisation that let a unit enter the step; and secure boot and
the debug-port lock (`OI-SEC-02`).

> **Rev 26 (2026-12-23) — the i.MX RT1062's key driver is removed and `REQ-RPMBK-08` is retired** (`OI-PRIV-117`). The key source is
> `REQ-RPMBK-09` to `-12`. The Rev 17, 19 and 24 notes in this section describe the retired part where they name the DCP or `SW_GP2`.

> **Rev 25 (2026-12-23) — the bootloader links the STM32N657's key source and seals it at the hand-over** (`REQ-RPMBK-12`;
> `REQ-RPMBK-09` (e); NP-SW-CI-001 §4.21). `np_rpmb_key_get()` is no longer a stub. It still gives no key, because the eMMC
> driver refuses until the board says how the eMMC is connected (`OI-FWHUB-62`).

> **Rev 24 (2026-12-23) — the RPMB key source for the STM32N657 is written and host-tested** (`REQ-RPMBK-09` to
> `-11`; the brief §11). It takes the place of the DCP path described above. The bootloader's port links it (`OI-FWHUB-55`); until then
> `np_rpmb_key_get()` is the failing stub, the RT1062 code stays in the tree and in no image (`REQ-RPMBK-08`, `OI-PRIV-117`), and the device refuses every image.

> **Rev 19 (2026-12-21).** **The key derivation's construction is built and host-tested** (`REQ-RPMBK-07`). The
> principal answered the key-source brief on 2026-12-20 (`docs/human-input/oi-priv-32-rpmb-key-source.md` §8): Q1 A, and Q3
> puts the derivation in `no_std` Rust beside the RPMB MAC. It is NIST SP 800-108r1 §4.1 counter mode with CMAC-AES-128 as
> the PRF, in `common/npps-boot` (`src/kdf.rs`), with the AES block supplied by the caller. On the device that is the DCP call
> under the fused `SW_GP2` key, in C, and it is not written. So `np_rpmb_key_get` is still the failing stub until the three
> reference-manual points of the brief §8 are confirmed.

| ID | Requirement | What fails if it is not met | Traceable to | Verification | Status |
|---|---|---|---|---|---|
| **REQ-RPMBK-01** | **The RPMB key source gives this unit's own key or an error, and nothing else.** (a) The bootloader's `np_rpmb_key_get()` returns this unit's key or an error, and on an error leaves no key material in the caller's buffer; an error refuses every image, as an unreadable floor does. (b) No build, test mode or bench mode contains a constant, default, all-zero or build-time RPMB key. (c) The factory step refuses a key that is all zero or all one bits before it sends any request | A key anyone can know lets anyone write a lower floor, which is Finding M5 again. A key programmed into an eMMC can never be changed, so a default key that reaches one part is permanent in that part. An all-zero or all-one key is what a blank fuse field, an erased store or a stub returns | The principal's Q1 conditions (first brief §8: a blank or wrong-key RPMB refuses every image); `REQ-SW02-15` (b); OP-TEE's `CFG_RPMB_TESTKEY`, a hard-coded test key, as the hazard (the brief, §2.4) | (a) test of the device build's source; (b) inspection of every key source and build configuration; (c) test of the host model | **(a) built** (`np_rpmb_key_saes.c`; `np_bootloader_rpmb_key_tests`). **(b)** holds by inspection: no key exists in the tree. **(c) built** in the host model |
| **REQ-RPMBK-02** | **The key is programmed only into a part that reported no key in the same run.** (a) A part that answers *key not programmed* is sent one key-programming request. (b) A part that answers with any key, this unit's included, is never sent a key-programming request | A part programs one key, so a second request cannot help, and it puts the key on the bus in the clear again | JESD84's one-time key (as stated in the task; not read here); OP-TEE's warning that programming outside a controlled environment leaks the key (`mk/config.mk` `CFG_RPMB_WRITE_KEY`) | Test of the host model: request counts on a blank part, a re-run and a part holding another key | **Built** in the host model |
| **REQ-RPMBK-03** | **No part is accepted until an authenticated read proves the key.** The step reads the write counter with a nonce not used before in the run, and accepts only a response of the right type, result OK, counter not expired, the nonce returned and a MAC that verifies under the unit's key | A unit whose part kept no key, kept a different one, or whose counter is exhausted refuses every firmware image in the field, and is found only when its first update fails | The principal's Q1 conditions (a wrong-key RPMB refuses every image); §7.9's rule that the unit's own answer, not the station's, decides acceptance (`REQ-UPG-04`) | Test of the host model: a dropped key, a replayed answer, a tampered MAC, a wrong type, an expired counter, a bus failure, a repeated or zero nonce | **Built** in the host model. On a unit: not run |
| **REQ-RPMBK-04** | **A part already holding a key is judged by the authenticated read.** (a) A part whose answer does not verify under the unit's key is refused and quarantined, and never shipped in that unit. (b) A part whose answer verifies (a run interrupted after programming) is accepted without programming | (a) The unit would refuse every image for life. (b) Refusing it would scrap a good part for an interrupted run | `REQ-RPMBK-02`, `REQ-RPMBK-03` | Test of the host model | **Built** in the host model |
| **REQ-RPMBK-05** | **No unit leaves manufacture without its initial floor in RPMB**: the signed version of the image installed at the factory, written by the floor store and read back by the bootloader after a reset | A keyed RPMB with no floor reads as an error, so the unit refuses every update for life | The floor store's contract (`np_rollback_store.h`: an unprovisioned store is an error) and the principal's Q1 conditions | Test: a unit that skips the write is refused at step 7 | **Not built.** The record format and the store's read are built (`REQ-SW02-16`, `np_rollback_rpmb_encode()`); the factory write is not |
| **REQ-RPMBK-06** | **Device firmware never programs an RPMB key because it found a blank part.** It programs one only inside this factory step, or a field provisioning the principal has approved (the brief, Q2) | An interposer that answers *key not programmed* is handed the key; and a fresh part provisioned on its own starts with no floor, which is the downgrade the floor exists to stop | The principal's Q1 conditions (a blank RPMB refuses every image); OP-TEE `CFG_RPMB_WRITE_KEY` (the brief, §2.4) | Inspection of the RPMB driver and every caller of its key-programming request | **Holds today**: no RPMB driver exists. To be inspected when the driver lands |
| **REQ-RPMBK-07** | **The bootloader derives the RPMB key by one fixed, standard construction, from a hidden hardware key and the eMMC's identity alone.** (a) The key is the 256-bit output of [NIST](GLOSSARY.md#nist) [SP 800-108r1](GLOSSARY.md#nist-sp-800-108) §4.1 (counter mode, a 32-bit counter before the fixed input) with [CMAC](GLOSSARY.md#cmac) over AES-128 as the PRF, keyed by the hidden key (on the STM32N657, the DHUK inside SAES, `REQ-RPMBK-09`), over the fixed input `"NeurOne.RPMB.1" ‖ 0x00 ‖ masked CID ‖ [256]_32`; the software construction is `no_std` Rust in `common/npps-boot` and the [AES](GLOSSARY.md#aes) block is the caller's (on the STM32N657, one SAES block, in C). (b) The CID's PRV byte (CID[55:48], byte 9 of the 16 most significant first) and [CRC](GLOSSARY.md#crc) byte (CID[7:0], byte 15) are zeroed, and no other byte. (c) A CID of all zero or all one bits outside its PRV and CRC bytes is refused (a failed read can leave a value in those two), and the hidden key is not used for it. (d) A failure of the block operation, or any other error, gives no key and leaves none in the caller's buffer (`REQ-RPMBK-01` (a)) | (a) The same unit must derive the same key at the factory step that programs the part and at every boot after it, or the unit refuses every image for life; an ad hoc construction gives no vectors to show it is the function decided. (b) PRV and CRC change when the eMMC's own firmware is updated, so a key bound to them is lost with the update and the unit refuses every image; masking more would let two parts that differ only there share a key. (c) All zero or all one is what a failed register read returns; a key derived from it is bound to no part, and a part programmed with it at the factory becomes unreadable once the CID reads correctly. (d) A partly derived key is a wrong key | The principal's Q1 A and Q3 (`docs/human-input/oi-priv-32-rpmb-key-source.md` §8: `K = KDF(SW_GP2; "NeurOne.RPMB.1" ‖ CID with PRV and CRC masked)` through the DCP, the derivation in `no_std` Rust, `OI-SW02-01`; §10: the DHUK takes the place of `SW_GP2`); NIST SP 800-108r1-upd1 §4.1 and §3 (CMAC an approved PRF); [NIST SP 800-38B](GLOSSARY.md#nist-sp-800-38b) and [RFC 4493](GLOSSARY.md#rfc-4493); OP-TEE's RPMB key derivation (`tee_rpmb_key_gen()`, PRV and CRC bytes masked because eMMC FFU changes them, the brief §2.4); [JEDEC](GLOSSARY.md#jedec) JESD84-B51 §7.2, the CID layout, cited from secondary sources (`OI-SW02-02`); the label is a choice (`UC-419`) | Test of the construction on the host, with a software AES standing in for the engine: RFC 4493's four examples, NIST CAVP's 40 KBKDF vectors for CMAC-AES-128 with a 32-bit counter first, one vector of the whole derivation from an independent implementation (pyca/cryptography), each CID byte changed in turn, blank CIDs, a block failure at every call | **Construction built and host-tested** (`common/npps-boot/src/kdf.rs`, `tests/rpmb_kdf.rs`; the C entry `np_rpmb_key_derive()` in `np_rpmb_kdf.h`, `np_bootloader_rpmb_kdf_tests`). Called by the STM32N657 key source (`REQ-RPMBK-09`). **Not on the device:** `np_rpmb_key_get()` is still the failing stub |
| **REQ-RPMBK-08** | RETIRED (2026-12-23, NP-REG-UPG-001 26: the [i.MX RT1062](GLOSSARY.md#imx-rt1062)'s DCP driver, the only code this row described, is removed with its test (`OI-PRIV-117`). On the STM32N657 `REQ-RPMBK-09`, `REQ-RPMBK-10` and `REQ-RPMBK-12` take its place). It read: **The DCP primitive under the RPMB key derivation encrypts one block under the hidden key and nothing else, and leaves the key mux locked away from SW_GP2.** (a) `np_dcp_aes128_block()` runs one AES-128 ECB encryption of 16 bytes on DCP channel 0 with the OTP key (`KEY_SELECT` 0xFF, [NXP](GLOSSARY.md#nxp)'s packet for `kDCP_OtpKey`), and reports success only when the channel finished with its semaphore at zero and no error. (b) It refuses, and wipes the output, for a null or overlapping buffer, an OTP key not ready, a busy channel, a DCP error or a timeout; on a timeout it stops the engine before wiping. (c) `np_dcp_select_device_key()` points the DCP's OTP key at SW_GP2 and reads it back, and refuses, changing nothing, when the mux is already locked. (d) `np_dcp_lock_snvs_key()` points it back at the [SNVS](GLOSSARY.md#snvs) master key, sets the lock, and reports success only when both read back. (e) `np_dcp_init()` turns the clock on, resets the DCP, refuses a part that does not report the crypto block, and enables channel 0 alone with no context switching | (a) A block under any other key derives a different RPMB key: a part keyed at the factory then refuses every image in the field. (b) A failed or half-finished block that still returns bytes hands the derivation garbage or a stale value as key material; a late [DMA](GLOSSARY.md#dma) write after a wipe puts cipher output back. (c), (d) An application that finds the mux on SW_GP2 can derive the RPMB key and write a lower floor, which is what keeps the key from the application (the brief §2.3); a lock not read back is a lock nobody knows took. (e) Context switching without a context buffer, or other channels enabled, runs work the bootloader did not ask for | The principal's Q1 A (the brief §8); the brief §2.2 (the key mux and its lock, vendored `MIMXRT1062.h`); NXP MCUXpresso [SDK](GLOSSARY.md#sdk) 2.16.0 `fsl_dcp.c` and `fsl_dcp.h` (the packet, its control bits, the init, schedule and wait sequences) and `fsl_clock.h` (`kCLOCK_Dcp`) | None: the code and `np_bootloader_dcp_tests` are removed | **Retired.** Never called by any image |
| **REQ-RPMBK-09** | **The bootloader derives the RPMB key inside the STM32N657's SAES under its derived hardware unique key (DHUK), at one hide protection level (HDPL), and closes that level before the application runs.** (a) The hidden key of `REQ-RPMBK-07` is the DHUK, and each AES-128 block is one SAES encryption in one fixed usage context (secure, privileged, ECB, normal key mode, 128-bit key size). (b) The key is derived only when the HDPL reads `NP_RPMB_KEY_HDPL`, the next-level increment reads 0 and the epoch selection reads `NP_RPMB_KEY_EPOCH_SEL`. (c) SAES is reset before the key is loaded and after every derivation, whatever its outcome. (d) `np_rpmb_key_n6_seal()` raises the HDPL and reports success only when it reads back above `NP_RPMB_KEY_HDPL`. (e) After its last use of the key the bootloader wipes every copy, then seals, and hands over only if the seal succeeded and SAES holds no valid key | (a) The DHUK depends on every part of the context, so a different one gives a different key, and a unit keyed at the factory refuses every image for life. (b), (d), (e) An application that runs at the bootloader's level can derive the RPMB key and write a lower floor; a raise not read back is one nobody knows took; at an unexpected level the derivation would silently give another key. The next-level increment and the epoch change the DHUK while the HDPL still reads right. (c) The boot ROM may leave SAES configured, and a key left in SAES can be used by whatever runs next. **None of this keeps the key secret on a part that is not locked:** a CLOSED_UNLOCKED part runs an image that fails authentication, so anyone's code can run in the bootloader's place and derive the key. The secrecy rests on the CLOSED_LOCKED_PROVD lock, blown and read back before a unit ships (`OI-SEC-02`) | The principal's change of processor (the brief §10) and Q1 A; ST RM0486 Rev 5 §48.4.17 pp. 2338–2339 (the DHUK, unreadable, and its context), §3.4 p. 184 (*"cannot be re-generated during later temporal stages"*), §4.5.20 p. 226 and §14.5.2 pp. 417–418 (a power-on, watchdog, software or lockup reset returns the level), quoted in the brief §10.2; §4.5.21 p. 226 (the increment); §4.3.10 p. 211 and §4.3.8 p. 210 (the next level and the epoch, wired to SAES); ST UM3234 Rev 6 Table 3 p. 4, Table 7 p. 9 and §5.1 p. 35 (the life cycle), the brief §11.4; the brief §2.3 | (a) to (d) test: `np_bootloader_rpmb_key_tests`, the real source and the real derivation against a fake BSEC and SAES. (e) `np_bootloader_app_image_tests` (the order), `np_bootloader_rpmb_key_tests` (the seal on the registers) and a CI step (the seal is in any image that derives the key). On a closed part: the bench checks of the brief §11.5 | **Built and host-tested** (`firmware/bootloader/src/np_rpmb_key_n6.c`; (e) `np_main.c`), in the bootloader's image; not run on the part. The level's value is provisional (`UC-431`, `OI-SEC-06`) |
| **REQ-RPMBK-10** | **The key source refuses when the hardware key cannot be shown to be this unit's own.** (a) The DHUK is loaded only if BSEC reads closed, `HVALID` set and `HKLOCK` clear (closed is not locked: a CLOSED_UNLOCKED part passes, `REQ-RPMBK-09`); an unreadable BSEC or an incomplete binding is refused too. No build has another key for a part that fails this. (b) A key that does not load, an SAES key error (`KEIF`) at the load or at any block, a failed block, or an unreadable or blank CID gives no key. (c) A BSEC status that differs after the derivation from the one read before it gives no key | SAES silently uses a fixed default key when the hardware key is invalid. A key derived from it is the same on every helmet, so anyone could compute it and write a lower floor. A fallback key for an open part would be a software-readable key, which is one mistake from a production unit | `OI-SEC-03`, `OI-SEC-04`; ST RM0486 Rev 5 §4.3.15 p. 213 (*"When the key is invalid the SAES peripheral uses a default fixed value"*) and Table 12, §4.3.7 p. 208 (the DHUK "Unusable" on an open part), the brief §10.3 items 1 and 2; `REQ-RPMBK-01` | Test: `np_bootloader_rpmb_key_tests`, each condition in turn, the key error and the failure at every block | **Built and host-tested**, in the bootloader's image; not run on the part |
| **REQ-RPMBK-11** | **When the bootloader runs and the derived key no longer matches the eMMC's, it refuses every image and sends no key-programming request** | A tamper or an Epoch fuse changes the DHUK for good. (While a confirmed tamper is active the boot ROM stops and no bootloader runs, UM3234 p. 9.) A bootloader that answered a mismatch by reprogramming would put its key on the bus for whatever sits there, and would start a fresh part with no floor | `OI-SEC-05`; ST RM0486 Rev 5 §4.3.17 p. 213 and §4.3.8 p. 210, the brief §10.3 item 3; `REQ-RPMBK-06`; the principal's Q1 conditions (a wrong-key RPMB refuses every image) | Test: `np_bootloader_rpmb_tests`, the real floor store against a fake eMMC that holds another key and counts other requests | **Built and host-tested** (`np_rollback_store_rpmb.c`). Recovery is the station's (Q2 (b)): a new eMMC. Whether the old one could be re-keyed is `OI-SW02-05` |
| **REQ-RPMBK-12** | **The register code under the key source gives it a correct engine or an error.** (a) The random number generator has been started before the first SAES reset, and a reset that did not take, stayed busy or drew no random number is reported before a key is loaded. (b) Before each derivation the engine reproduces a published AES-128 example under a software key. (c) A key that is not valid, a context that does not read back as written, a wait that runs out, or a random-number, key or access error at any block gives no key | (a) SAES draws from the generator after every reset and may not be used after a failed draw. (b) A wrong byte order gives a different key, the same one every time, and passes every other check: a unit keyed with it refuses every image for life once the code is corrected. (c) An ignored write or an unreported error gives the derivation another key or a stale block | `REQ-RPMBK-01`, `REQ-RPMBK-09` (a), `REQ-RPMBK-10`; ST RM0486 Rev 5 pp. 2308, 2335-2341, 2345-2350, 2356-2357; FIPS 197 Appendix C.1 | Test: `np_bootloader_rpmb_key_tests`, the real register code on a model of SAES, BSEC and their clocks | **Built and host-tested** (`np_rpmb_key_saes.c`); not run on the part |

---

## 8. What remains the principal's

- ~~**The model** — (a), (b) or (c).~~ **Taken 2026-09-23: (a)** (§7.0).
- **Whether T1 bowls omit the TMS window.** **Taken with §7.1 (3): they do, if it is a layup choice.**
  What remains is `OI-UPG-05`'s confirmation that it *is* a layup choice. If it is a mould feature,
  the question comes back.
- **Whether a given T1 module carries over, if counsel's answer to Q2 excludes it.** The principal
  has decided that modules carry over (§7.0). A module that counsel finds cannot meet the conditions
  comes back for a per-module decision (`OI-UPG-04`).
- **Whether trade-in is offered at all.** Trade-in is a commercial option under (a), not part of the
  decision. `OI-UPG-06` binds only if it is offered.

---

## 9. Open items

| ID | Description | Owner | Blocking |
|---|---|---|---|
| **OI-UPG-01** | **Implement `REQ-UPG-01` and `REQ-UPG-02`: a signed tier identity written at manufacture, and a T1 refusal of every T2 modality and T2 software feature** (§7.5). **Rev 3: firmware half IMPLEMENTED** (§7.7): SW01-M10 verifies a device-bound Ed25519 record in OTP and withholds every T2 enable line unless it is a verified T2. The hub refuses T2 protocols at load as F4 from the modality set, which closes `RISK-PWRSRC-10`'s app-flag bypass **for protocols naming a T2 modality** (not for a T1-modality protocol designated T2: §7.7). **What remains here, the app half:** (i) T2 software features (sLORETA, FHIR R4, LSL, scripting API, HIPAA cloud, anonymized session tag) unlock only against the signed identity. The app needs the record, or a signed statement of it, over the transport, and the app's tier is UI state today. (ii) **F4 reaches the user.** *Rev 6:* the load-status path now exists (`UPLOAD_CHECK` carries `np_runner_load()`'s status, issue #569 package 9), and the Compose app and the iOS protocol menu show `NP_HUB_ERR_TIER_F4` as *"This protocol requires clinical supervision, and this helmet cannot run it. Nothing will run."*, which names no purchase (`NP-PWRSRC-001` §6.3), and never as F1. **Still open:** iOS Autonomous programming shows no message, Windows and web have no upload path, and the text has no UI test. **The key and the manufacturing step are `OI-UPG-08`**, and nothing here is in force until it closes. Costs stated at design time still hold: (i) Class C scope widened by one module (`NP-FMEA-001` §3.10). (ii) Manufacturing key management, now `OI-UPG-08`. **Counsel's answers (`OI-UPG-02`) may tighten the floor. They cannot remove it** | FW (hub) + App | **T2 software release**; F4 presentation of any tier refusal |
| **OI-UPG-02** | **Put §6.6's questions to counsel under the existing RISK-03 engagement** (GitHub Issue #5; `NP-REG-PBM1064-001` §1 forbids a parallel one). **Rev 2: four questions, not seven.** Q3–Q5 are withdrawn now that (a) is taken. **Q1** gains two limbs: carry-over promotion, and supervision on a T1-identity unit. **Q2** is reframed from *whether* T1 modules carry over to *on what conditions*, with **A13** named, because it feeds A14's cardiac interlock (§7.4 (5)). Q6 includes whether EU MDR Annex XVI puts T1 in scope in the EU, which reaches beyond the upgrade question | Regulatory + CEO | `OI-UPG-04`; carry-over promotion (§7.4 (8)); T1 EU market entry |
| ~~**OI-UPG-03**~~ | ~~**SHDR device identity across a tier change.**~~ **CLOSED 2026-09-23: moot.** It was live only under (b). Under (a) no unit changes tier, so no SHDR device ID has to survive one. The live cross-device identity question is a module's, not a unit's: `OI-UPG-07` | — | — |
| **OI-UPG-04** | **Module carry-over: release conditions and the T2 offering** (§7.4 (5), (6)). **Rev 2: re-scoped.** The principal has decided that modules carry over (§7.0), so this item no longer asks *whether*. It carries three things. **(i) Interim rule, binding until counsel answers Q2:** every module that can carry over (T1-A, T1-B and T1-C tiles, the A13 clip, audio cups, the intranasal Y-probe, the lens) is a **tier-common part number built under the QMS from first production**. Product states its cost against `NP-COST-001`, and no figure is quoted here. **(ii)** When counsel answers, any module that cannot meet the conditions returns to the principal for a per-module decision. **(iii)** Product defines the **T2 offering for a buyer who already owns modules**. `commercial-model.md` §2.1 has none. **No price before `OI-HEXTILE-06`** (`OI-COST-10`) | Product + Regulatory + Quality | T2 box contents; first production of any carry-over module |
| **OI-UPG-05** | **Is the TMS window a layup choice or a mould feature?** `NP-HELMET-GEOM-001` marks it "(T2)", and the line is shared. **Rev 2: the principal has taken §7.1 (3).** If it is a layup choice, T1 bowls omit it and every T2 bowl carries it, Pro Entry included. If it is a mould feature, every bowl has the geometry, and the question returns to the principal as whether T1's layup still keeps L2 continuous across it. **Time-boxed to MECH-1**, which tools the outer bowl | ME | **MECH-1**; `NP-TOOL-SHELL-001` |
| **OI-UPG-06** | **Trade-in disposition, and the owner's history on the new unit.** A returned T1 holds its user's UHDR partition, and NeurOne never accesses UHDR (`CLAUDE.md` §5.1). Specify a user-initiated key destruction before return, and a refurbish-as-T1 or scrap route that never needs the key. **Rev 2 adds:** the owner's history reaches the T2 only through the user-keyed backup in `CLAUDE.md` §5.1, and **nothing in the record says whether a backup restores onto a different device**. Specify that, or state that it does not (§7.4 (9)). **Binds only if trade-in is offered.** The restore question binds regardless | Privacy + Service + App | Trade-in offer; first T2 sale to a T1 owner |
| **OI-UPG-07** | **A module UID seen on two devices links their SHDR records** (§7.4 (7)). Carry-over makes that routine. The link reads as *"one owner held both, and moved from a wellness unit to a medical device"*. That is an inference about a person, drawn from SHDR, which `CLAUDE.md` §5.1 links to device and warranty token only. Decide, before any module UID or per-module history enters an SHDR upload: never upload it, upload a per-device salted form that cannot be joined across devices, or show that the join is harmless. Rule 1 (*when in doubt → UHDR*) applies meanwhile. **Until then, no module UID enters an SHDR upload.** Today none does | Privacy + FW + Data | Any SHDR schema change carrying module identity; per-module [predictive maintenance](GLOSSARY.md#predictive-maintenance) (`CLAUDE.md` §5.2) |
| **OI-UPG-08** | **Tier-authority key and the manufacturing step that writes the identity** (§7.7, raised Rev 3). The firmware gate exists and fails closed, so **until this closes every unit is T1**, including every T2 unit. Four parts. **(i) Key ceremony:** generate the tier-authority Ed25519 key pair, and decide its custody. It is separate from the session-signing root key by design (§7.7). Decide whether the image carries one public key or a short list, for rotation, since a safety-image update is never automated OTA. **(ii) Programming step:** write every unit's record (T1 included) into OTP at `0x40`, signed over the unit's UID, before final acceptance. The UID is read from the unit, and the signing service never takes a UID it did not read. **(iii) Acceptance check:** refuse any unit whose tier report does not read reason `OK` with the tier its build record says. A blank T1 behaves correctly and is therefore invisible to every functional test. **(iv) Debug-port lock:** set RDP so no external interface can program the OTP window afterwards. That is `REQ-UPG-02`'s remaining test, and it also bears on `OI-FMEA-03`'s root key. *(Issue #569 package 8: the host-checkable byte stages of (ii) and (iii) are built as `tier_record.rs`, with no key, signer or fixture. What waits and the seven decisions needed: `docs/human-input/oi-upg-08-factory-step-scoping.md`.)* | Manufacturing + Security + FW (safety) + Quality | **Any T2 unit delivering a T2 modality**; first production of any unit (the T1 record) |
| **OI-UPG-09** | **The helmet hardware version in the tier identity** (§7.8, raised Rev 4). Decided by the principal 2026-10-09. **Built (issue #569 package 1):** the byte-5 split, record version 0x02, the new domain string, the verifier, the tier-report field (the wire had room: 7 bytes in a 38-byte window), the hub function `np_safety_spi_get_hardware_version()` and the tests. **Added at Rev 7:** a host test of the hub's parse of the report, the hub forgetting the version when its link is re-initialised, and a build check on the default's removal (§7.8 item 5). The hub-side refusal (`SWR-HV-08`) has been built since. **Not built:** the factory step (§7.9; no manufacturer, fixture or signing service exists) and the default's removal, which is not due until hardware version 2. Original build list: the byte-5 split and the new record version and domain string in `np_safety_config.h`, the verifier and `np_tier_identity_tests`; a version field in the tier report if the wire has room (not checked); the one function; the factory step of §7.9 (with `OI-UPG-08`) that writes the version and checks it against the board revision; the removal of the default 1 in the change that adds hardware version 2. Open: the wire layout, the hub-side refusal of another version's protocol, the decision record per increment, and the board-revision source | FW (safety) + FW (hub) + Manufacturing | Hardware version 2; the helmet-side refusal; first production of any unit (the version is written with the record) |
| **OI-UPG-10** | **The Rust tier-record check is stricter than the safety MCU's** (§7.9). Both refuse the same public keys. They differ in the signature equation: the MCU's Monocypher check is cofactored, and `verify_record` in `common/npps-core/src/tier_record.rs` (ed25519-dalek) is not. So the MCU accepts, and the Rust check refuses, a record whose R differs from the expected point by a small-order point, or is a non-canonical encoding of it. **No genuine record is in either case:** a standard Ed25519 signer emits neither, and making one takes the authority's private key or an authority key with a small-order component. **It fails closed:** Rust refuses what the MCU would accept, never the reverse, and the MCU's own check is the one that gates the T2 lines. A test pins the difference. **To decide:** accept it as permanent, or make the two checks the same, by a cofactored check in Rust (hand-written, on a new direct dependency) or a stricter one in the MCU (a Class C change). | FW (safety) + Security | `OI-UPG-08`: decide before an authority key is put in force |

> Items owned elsewhere and deliberately not duplicated: **`OI-PRIV-32`** (NP-PRIV-ANALYSIS-004; the RPMB key of §7.10, and its brief `docs/human-input/oi-priv-32-rpmb-key-source.md`), **`OI-SEC-02`** (secure boot and the RT1062 debug-port lock, which every §7.10 key source depends on), **`OI-TACSDRV-06`** (the decision itself;
> `NP-HW-TACSDRV-001` §9; **CLOSED** Rev 2), **`RISK-PWRSRC-10`** and **`OI-PWRSRC-04`** (`NP-PWRSRC-001`;
> the app-flag bypass `REQ-UPG-01` closes, and the supervision assertion), **`OI-MMSOCK-12`** (the
> first interface change `REQ-UPG-03` binds), **`OI-TACSDRV-01`** and **`-04`** (siting and PAN thermal), **`OI-TCAP-05`**
> (the cap connector), **`OI-PWR-02`** and **`OI-PWRTH-07`** (TMS supply and applicator
> architecture), **`OI-CVNSHW-03`** (A14's dependence on A13), **`OI-COST-10`** (no price before
> `OI-HEXTILE-06`).

---

## 10. Cross-references

- **The item and the siting analysis it gates:** `docs/np_hw_tacsdrv_001.md` §4.1.1, §9
- **Bowl separation, latch interlock, seam monitoring:** `docs/np_hex_zm_001.md` §5.1–§5.6
- **TMS window in the outer bowl:** `docs/np_helmet_geom_001.md` §2, §3.3
- **PAN, N4 sizing, the boss:** `docs/np_drv_shell_002.md` §3.5, §4.2, §4.3
- **Tier gating without hardware; D-9:** `docs/np_pwrsrc_001.md` §6.2, §6.7
- **Aperture-limited shielding:** `docs/np_bib_emf_001.md` §7.6
- **Regulatory strategy:** `docs/reference/regulatory-strategy.md`
- **Service tiers:** `docs/reference/service-network.md` §8.1
- **Cost (read, not used):** `docs/np_cost_001.md`

---

## 11. Revision history

| Rev | Date | Author | Description |
|---|---|---|---|
| 6 | 2026-10-29 | NeurOne Systems Engineering | **`OI-UPG-01` (ii) updated: F4 reaches the user in the Compose and iOS apps (issue #569).** The load-status path exists (`UPLOAD_CHECK`), and the apps show the tier refusal as the `NP-PWRSRC-001` §6.3 wording ("requires clinical supervision") with no purchase named. iOS Mode 3 programming, Windows and web remain open. No requirement text changed; (i), the app half for T2 software features, is unchanged. |
| 5 | 2026-10-28 | NeurOne Systems Engineering | **§7.8: the hub-side refusal of a protocol compiled for another hardware version is decided** (principal direction, `OI-UI-KMP-10` H4 (v); requirement `SWR-HV-08`, `NP-SW-001` Rev 113). Nothing is built: the descriptor carries no hardware version and its header has no spare bytes. No locked decision of `CLAUDE.md` changes. |
| 4 | 2026-10-09 | NeurOne Systems Engineering | **The helmet hardware version joins the tier identity (new §7.8, `OI-UPG-09`).** Decided by the principal under `OI-UI-KMP-10` H6/H7: the upper nibble of the tier byte of the OTP record, signed and UID-bound, written once at manufacture, read by the safety MCU, default 1 until a hardware version 2 exists, at most 16 versions (`UC-080`). Design only; nothing is built. **§7.9 and `REQ-UPG-04` design the factory step that writes and verifies the record**, in this document because `NP-FAI-001` is the first-article method and puts routine production steps out of scope. No locked decision of `CLAUDE.md` changes. |
| 3 | 2026-09-24 | NeurOne Systems Engineering + Firmware | **`OI-UPG-01`: firmware half IMPLEMENTED; not in force.** New §7.7. The safety MCU holds a signed, UID-bound tier identity in OTP and withholds every T2 enable line on a unit that is not a verified T2 (new Class C module SW01-M10, `NP-FMEA-001` §3.10). The hub refuses T2 protocols at load as F4, from the modality set and never from the app flag. Host-tested with real RFC 8032 signatures (two new Class C test targets, 8 → 10), and mutation-checked. §7.5's `REQ-UPG-01` / `-02` status cells updated. **Raised `OI-UPG-08`:** the image ships a placeholder authority key, which fails closed, so every unit is T1 until the key ceremony, the OTP programming step, the acceptance check and the debug-port lock exist. `OI-UPG-01` keeps the app half: software-feature unlock, and a load-status path so F4 reaches the user. **No decision changed** |
| 2 | 2026-09-23 | NeurOne Systems Engineering | **`OI-TACSDRV-06` DECIDED by the principal: (a) new unit** (§7.0). All five points of §7.1 taken as written. **Two reasons the analysis had not weighed.** **(1) Modules a purchaser bought carry over to their T2**, where Rev 1 §6.2 had defaulted to *"T2 ships complete with T2-released parts."* **(3) No rolling upgrade round the T1 → T2 price differential.** New **§7.4** applies the decision in twelve rows. New **§7.5** raises three requirements, each traced to §7.0 under `CLAUDE.md` §18. **`REQ-UPG-01`:** a T1-identity unit never enables a T2 modality or unlocks a T2 software feature, refused where the enables are owned, fail-closed, presented as F4. **`REQ-UPG-02`:** the tier identity is written once, at manufacture, and no field path writes it. **`REQ-UPG-03`:** every T1 module interface is kept on every T2, and interface changes land on both tiers or neither. **Neither gate exists yet** (`OI-UPG-01`). **Carry-over's two consequences Rev 1 had no reason to find:** carried modules become 510(k) components, so until counsel answers they are **tier-common part numbers built under the QMS from first production** (`OI-UPG-04`), with the **A13** clip as the sharpest case because it feeds A14's cardiac interlock. And **a module UID seen on two devices links their SHDR records** (`OI-UPG-07`), so no module UID enters an SHDR upload until that is decided. §6.6: Q3–Q5 withdrawn, Q1 gains two limbs, Q2 reframed from *whether* to *on what conditions*. `OI-UPG-03` **closed as moot**. `OI-UPG-01`, `-02`, `-04`, `-05` and `-06` re-scoped. Title *"Analysis and Recommendation"* → *"Analysis and Decision"*. **No price, cost figure or firmware constant changes.** `CLAUDE.md` §1 gains the invariant (Rev 52) |
| 1 | 2026-09-23 | NeurOne Systems Engineering | Initial release, answering **`OI-TACSDRV-06`** with an analysis and a recommendation, **not a decision**. **Recommends (a), a new unit:** T2 is built as T2, and no T1 unit is converted by anyone. **Four findings the item's framing did not have.** (1) **Neither citation that "assumes an upgrade" requires a conversion.** The thermal alignment holds under any model, and the charger rule serves configuration upgrades inside a tier (§2.1). (2) **Users already open the parting plane** for every tile swap, with a latch interlock and SHDR seam trending. So a conversion is distinguished by touching **factory-only** assemblies, the boss and the outer bowl, not the routine seam (§3.1). (3) **The PAN is tier-specific before A16 arrives.** Its ADS1299 bank is 8 channels on T1 and 21 on T2, on the laminated L1 carrier. And **the TMS window is laid up into the never-opened outer bowl**, so neither can be added after manufacture (§4.2). (4) **The device holds no tier identity**: `NP_PROTO_FLAG_T2_TIER` is read by no firmware, and T2-D, cervical VNS and possibly the qEEG cap fit interfaces every T1 unit has. `NP-PWRSRC-001` D-9's entitlement is the mechanism, and it needs extending (§3.3). **§6 sets out the regulatory consequences of each path** as an engineering reading, not an opinion. The heaviest consequence of conversion falls on units that are never converted: each T1 would need DHR-grade build history. §6.5 raises EU MDR Annex XVI and Article 16 for counsel. For **`OI-TACSDRV-01`**: under (a), Q1 holds with its saving in full, Q3 survives, and Q2 is unaffected (§7.3). Raises **OI-UPG-01…06**. **No price, cost figure, requirement, firmware constant or locked decision changes.** |
| 7 | 2026-11-11 | NeurOne Systems Engineering | **§7.8 and the `OI-UPG-09` row brought up to what is built.** §7.8 said none of the hardware version was built and that the tier report's room had not been checked; the firmware half is built, the report is seven bytes at window bytes 20 to 26 with its checksum over bytes 0 to 4, and the hub-side refusal exists. Item 5 records the build check on the default's removal. `REQ-UPG-04` (the factory step) is unchanged: not built. No decision changed. |
| 8 | 2026-11-21 | NeurOne Systems Engineering | **§7.8: the tier report is at window bytes 24 to 30 of a 42-byte reply since `OI-UINT16-01` (was 20 to 26 of 38).** |
| 9 | 2026-11-13 | NeurOne Software Engineering | **§7.9, §7.5 (REQ-UPG-04) and §9 (OI-UPG-08): the byte-level stages of the factory step that need no manufacturer exist as `tier_record.rs` in `common/npps-core` (record builder, firmware-equivalent verifier, refusals of steps 2, 3, 5 and 6, tests pinned to the firmware's signer). No key, signer, fixture or lock exists; what waits and the principal's seven decisions are in a human-input request. No decision changed.** |
| 10 | 2026-11-21 | NeurOne Firmware Engineering | **§7: the tier report is at window bytes 24 to 30 of a 66-byte reply window (was a 42-byte reply); the offsets are unchanged.** |
| 11 | 2026-11-23 | NeurOne Firmware Engineering | **§7.10 (new): the factory step that programs the eMMC RPMB key for the rollback floor (OI-PRIV-32 (NP-PRIV-ANALYSIS-004), GitHub #960), run in the §7.9 pass before the locks; REQ-RPMBK-01 to -06. Built: np_rpmb_key.h with a failing device source, and the host model rpmb_provision.rs. Not decided: the key source, field re-provisioning, C or Rust (brief). §9 cross-references OI-PRIV-32 and OI-SEC-02. No decision changed.** |
| 12 | 2026-12-01 | NeurOne Systems Engineering | **The operating modes are called by name (Connected, Programming, Autonomous, Download), not numbered 1 to 4 (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 13 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 14 | 2026-12-06 | NeurOne Software Engineering | **References: the hub compiler is now `common/lib/hubCompiler.ts` (moved from `app/web/src/lib/`, `OI-UI-KMP-05`).** |
| 15 | 2026-12-09 | NeurOne Systems Engineering | **§6.5: the sentence that the record's only EU position is the charger note now says that was so when §6.5 was written, and that since 2026-12-08 the EU/EEA is a T1 and a T2 market (`docs/reference/regulatory-strategy.md`; T1's device status there is OI-REGSTRAT-02). The two points raised for counsel are unchanged; no requirement changes.** |
| 16 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 17 | 2026-12-20 | NeurOne Firmware Engineering | **§7.10: the principal's answers to the key-source brief recorded in a callout (Q1 A, Q2 (b) now and (a) later, Q3 follows OI-SW02-01, answered B in PR #1427; bootloader-only floor); the not-built list is split into what is decided and what is still open, and the Q2 sentence names the station first; the key source is still not built (OI-PRIV-32 (NP-PRIV-ANALYSIS-004)).** |
| 18 | 2026-12-20 | NeurOne Firmware Engineering | **§7.10: Q3 (C or Rust for the key derivation) follows OI-SW02-01, which is answered: the RPMB MAC is no_std Rust from common/npps-boot (the principal, 2026-12-10).** |
| 19 | 2026-12-21 | NeurOne Firmware Engineering | **§7.10: REQ-RPMBK-07 added, the RPMB key derivation's construction (NIST SP 800-108r1 §4.1 counter mode, CMAC-AES-128 PRF keyed by the fused SW_GP2 secret in the DCP, fixed input "NeurOne.RPMB.1" ‖ 0x00 ‖ CID with PRV and CRC zeroed ‖ [256]_32, a blank CID refused, every error wiping the key), built in common/npps-boot and checked against RFC 4493, NIST CAVP and an independent implementation; a callout records the principal's 2026-12-20 answer it follows. np_rpmb_key_get stays the failing stub (OI-PRIV-32 (NP-PRIV-ANALYSIS-004)).** |
| 20 | 2026-12-21 | NeurOne Firmware Engineering | **§7.10: built, the bootloader alone reads and raises the rollback floor, which keeps the RPMB key from the application (the principal, 2026-12-20; REQ-SW02-15 (c) to (f)); the DCP key-mux lock stays with the unbuilt key source (OI-PRIV-32 (NP-PRIV-ANALYSIS-004)).** |
| 21 | 2026-12-21 | NeurOne Firmware Engineering | **§7.10: new REQ-RPMBK-08, the DCP primitive under the RPMB key derivation (one block under the OTP key; refuses and wipes on any fault, resetting the engine on a timeout; selects SW_GP2 only on an unlocked mux; locks back to the SNVS master key and reads it back); the not-built list now names only the OCOTP side. Built and host-tested, not called; the mux lock's persistence, the DCP's reach into OCRAM2 and SW_GP2's bit order are unchecked on silicon.** |
| 22 | 2026-12-21 | NeurOne Firmware Engineering | **§7.10: the reference-manual checks option A needs were tried on 2026-12-21 and none is confirmed (IMXRT1060RM is behind NXP's sign-in); NXP's fuse map shows SW_GP2 is a BEE key source, so the field holds the RPMB secret only if neither BEE_KEYn_SEL fuse selects it (OI-SEC-02 (c)); check sheet in the key-source brief §9; nothing built (OI-PRIV-32 (NP-PRIV-ANALYSIS-004)).** |
| 23 | 2026-12-22 | NeurOne Firmware Engineering | **§7.10: a callout records that the main processor is now the STM32N657 and the RPMB key is derived with SAES from its DHUK, the bootloader incrementing the HDPL before the application runs; the `SW_GP2` fuse burn, the DCP and `REQ-RPMBK-08` are RT1062 history awaiting the port (`OI-PRIV-117`, `OI-FWHUB-55`). Not built.** |
| 24 | 2026-12-23 | NeurOne Firmware Engineering | **§7.10: REQ-RPMBK-09 to -11 added (the key derived in the STM32N657's SAES under the DHUK at one HDPL and sealed before the application; refusal of an unusable hardware key, with no fallback key; the key is secret only on a part locked to CLOSED_LOCKED_PROVD, and whether it survives that lock blocks the station procedure until measured; a key that no longer matches is never reprogrammed). REQ-RPMBK-07 generalised to a hidden hardware key; REQ-RPMBK-08 marked superseded, to be retired with the bootloader's port. The factory step burns no fuse for the key. Host-tested, in no image.** |
| 25 | 2026-12-23 | NeurOne Firmware Engineering | **§7.10: REQ-RPMBK-12 added, the register code under the STM32N657's key source (random numbers first, a self-test before each derivation, every hardware error refused). REQ-RPMBK-01, -09 and -10 are built into the bootloader's image, the seal at the hand-over included. REQ-RPMBK-07 (c): a CID that differs from blank only in its PRV or CRC byte is refused too; no derived key changes.** |
| 26 | 2026-12-23 | NeurOne Firmware Engineering | **§7.10: REQ-RPMBK-08 retired in place with the i.MX RT1062's DCP driver. The text that described the key source as unbuilt, and the RT1062 checks it waited on, is replaced by the STM32N657's state (OI-PRIV-117).** |
| 27 | 2026-12-23 | NeurOne Firmware Engineering | **§7.10: after the main processor is locked, the factory step removes all power and repeats the proof across a reset (ST ES0620 Rev 5 §2.2.17). The section names the STM32N657 as the part the RPMB key belongs to.** |
| 28 | 2026-12-26 | NeurOne Software Engineering | **§7.9: what the host verifier's verdict is, corrected, and `OI-UPG-10` raised.** The section said that `tier_record.rs` gives the safety MCU's verdict. It gives it on every genuine record, and is stricter on two kinds of signature that no genuine record carries. It now refuses every small-order authority key the MCU refuses. No requirement changed, and no firmware changed. |
| 29 | 2026-12-31 | NeurOne Regulatory Affairs | **§3.3, §4.1, §5.1, §6.4, §7.4 and §7.5: the 1170 nm laser is a separate applicator since 2026-12-30, not a T2-D socket tile. Where it plugs in is not decided and must be asked of Regulatory and Safety. `REQ-UPG-01` stands word for word. §4.1 also notes that the socket has 20 contacts since P-6.** |
| 30 | 2027-01-02 | NeurOne Regulatory Affairs | **A note at the top: the bowls §3.1, §4 and §5 reason from are replaced (decision log, 2026-12-30). `REQ-UPG-01` to `REQ-UPG-03` stand as written.** |
