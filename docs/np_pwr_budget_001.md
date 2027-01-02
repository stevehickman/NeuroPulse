# Power Budget — Reverse-Engineered from Safety Ceilings (Design Study)

**Project:** NeurOne

**Document:** NP-PWR-BUDGET-001

**Revision:** 8

**Date:** 2027-01-02

**Status:** DRAFT — design study; not a tooling baseline. Every numeric value below is a derived engineering estimate with its assumption chain stated inline, not a measured or locked figure. See §7 (Decisions) and §8 (Open Items). **Does not modify CLAUDE.md §4.5** — that requires a principal decision (§7).

**Effective Date:** —

**Author:** NeurOne Hardware Engineering

**Approved By:** — (pending design review)

**References:** [CLAUDE.md](../CLAUDE.md) §3 (modality stack), §4.2 (safety architecture), §4.5 (power — the figure this document interrogates); [NP-HW-HEXTILE-001](np_hw_hextile_001.md) Rev 1 §9 (concurrent-tile ceiling, power-derived); [NP-THERM-CFD-R1-001](np_therm_cfd_r1_001.md) Rev 1 (single-tile thermal model, BN-boss export study); [NP-THERM-CFD-001](np_therm_cfd_001.md) (heat-source model, η_wp figures); [NP-ENV-OPRANGE-001](np_env_oprange_001.md) (ambient/duty envelope); [NP-HELMET-GEOM-001](np_helmet_geom_001.md) (scalp area estimate); [NP-DT-001](np_dt_001.md) (DI-PERF-12/13, TMS and 1170nm design inputs); [NP-HW-HEXTILE-001](np_hw_hextile_001.md) Rev 6 (§4.2/§4.3 emitter allocation and irradiance, §6.4 BOM, §8.1 VLED rail, §8.3 logic budget, §9 concurrency ceiling); [NP-OPT-PSF-001](np_opt_psf_001.md) Rev 1 (§3.3 cortical resolution floor); [`docs/pbm_neuro_protocols.md`](pbm_neuro_protocols.md) (efficacy band — the floor added at Rev 2); [`docs/reference/competitive-position.md`](reference/competitive-position.md) (comparative form of §3.7)

**Related Issues:** —

**Gate:** Routes two items to principal decision (§7) before any change to CLAUDE.md §4.5

**IEC 62304 Class:** — (analysis document; no code)

**Supersedes:** — (new document; first attempt to derive CLAUDE.md §4.5 from safety ceilings rather than treat it as a given input)

**Parent Document:** CLAUDE.md §4.5

---

> **⚠ 2026-12-30: the helmet this document was worked for is replaced** ([decision log](status/completed-decisions.md),
> 2026-12-30): one shell with a light socket frame in place of two bowls, and one flat hexagon, 45 mm across flats, in
> 31 sockets in place of ~80 domed 40 mm ones, as helmet version 2 after people have worn a trial shell. It is
> calculated, not built. The software, the protocol library and `hardware/profiles/hw-v1.json` are still version 1, so
> the results here describe what is built today, not the new helmet. The 80-socket and per-tile figures are not
> recomputed for the new module. No limit changes. The cases at +35 °C and above are hotter than any room a module is to
> light in: the stop is +30 °C (decided 2026-12-31, not built; `NP-ENV-OPRANGE-001` §2).

> **Rev 4 (2026-09-23) — figures annotated only (`OI-THCOOL-21`, GitHub #407).** The two dated notes
> quoting `NP-PWR-THERM-001`'s thermal ceiling (§3.2's and §9's) now carry the current values beside the
> published ones: **30.5 / 8.8 / 17.5 W** emitter and **37.5 / 15.8 W** device draw, down ≤ 3 % because the
> Layer 4 deletion's binding 3 mm re-loft shrank the helmet exterior (`NP-THERM-SINK-001` Rev 3 §3a,
> `OI-SINK-10`). **No conclusion of this document changes**, and nothing else is edited.

> **Rev 3 (2026-08-21) — a third TMS power-path option assessed (new §4.4), and a locked-section inconsistency raised. No figure in §3, §4.1–§4.3, §5 or §6 changes; CLAUDE.md §4.5 and §2.2 are both unmodified.**
>
> §4.3 framed the TMS power path as a binary — share the battery-buffered rail, or run mains-tethered and lose Autonomous for T2 — and `OI-PWR-04` records it that way. **A third option was not assessed: keep USB-C for data, programming and all T1 power, and add a second power-only inlet for high-draw T2 sessions.** On §4.4's analysis it dominates both, for one reason: **it scopes the Autonomous loss to the modality that forces it** rather than to the device.
>
> **The form matters more than the idea.** §4.4.1 recommends a **second USB-C PD sink**, not a barrel or proprietary DC inlet, and the decisive argument is not cost but **IEC 60601-1**: a PD sink stays SELV behind a certified charger, while a mains-derived inlet makes **NeurOne the isolation barrier** on a device with conductive applied parts, at the 510(k) tier, with `NP-DT-001` **VE-11** still Open. It also reuses the already-specified USB-C Layer 5 filter and preserves §2.2's *"any PD-compliant charger must work."* `NP-TOOL-HUB-001` **HUB-MDR-04** already specifies two hub port openings with tethered covers, so a third is the same feature again.
>
> **§4.4.2 raises a discrepancy in a locked section, and does not resolve it.** **CLAUDE.md §2.2 ships Pro Full with two 65 W chargers ($26 BOM) while §4.5's T2-peak row negotiates a single 100 W EPR contract.** 130 W is not 100 W, and §2.2's table is otherwise strictly keyed to *"peak draw of configuration."* Either the second brick is an undocumented spare, or a **dual-inlet architecture was assumed and never written down**, or it powers a **separate T2 accessory that has no port, enclosure or power spec anywhere** — which would be consistent with §4's central finding that TMS is absent from the electrical model. **`OI-PWR-11`, principal decision, and it should be resolved first: the answer decides whether §4.4 is a proposal or a specification.**
>
> **Two costs that are new engineering surface, not bookkeeping.** §4.4.3 records that a second inlet carrying up to 5 A of switched current is a materially worse EMF aggressor than a data port, inside the assembly at the occipital arch whose *measured* shielding is the product's primary technical claim — **this must be bench-verified, not argued** (`OI-PWR-12`); and that two live sources need OR-ing, inrush control and defined mid-session hot-plug behaviour, where **the safety MCU today has no concept of total available power at all** (`OI-PWR-13`).
>
> **§4.4.4 states plainly what it does not do: it does not raise T1 PBM concurrency.** §3.2's thermal estimate (4–8 tiles) and the power-derived ceiling (~6) are **coincident**, so relieving power moves the binding constraint to heat. That changes only if `OI-PWR-01`'s multi-tile CFD returns a materially higher thermal ceiling — at which point a second inlet becomes the cheapest way to use the headroom. **Sequence the CFD first.**

---

> **Rev 2 (2026-08-21) — an efficacy FLOOR added to a methodology that had only ceilings (new §3.4); the full-population bound stated for the first time (§3.5); two findings the bound produced (§3.6, §3.7). No figure in §3.1–§3.3, §4, §5 or §6 changes, and CLAUDE.md §4.5 is still not modified.**
>
> Rev 1 §1 classified every modality as *inelastic* (dose-capped) or *elastic* (heat-removal-bound). **Both are ceilings, and a budget bounded only from above cannot say what the power is for** — which is how §3.2 bracketed the tile count without asking what a tile delivers. `docs/pbm_neuro_protocols.md` supplies the missing lower bound: **0.02–0.3 W/cm² at scalp, 10–120 J/cm², 6–30 min**, with *"under-dosing, not mechanism failure, explains most nulls"* as the attached lesson. §3.4 records it.
>
> **§3.5 answers a question the tree had never written down: a fully populated, fully driven 80-tile lattice draws ≈ 2.0 kW** (80 × 25.0 W VLED = 83.3 A at 24 V, plus 6.6 W logic and ~7 W overhead). That is 20× the maximum negotiable USB-C PD contract and 8.3× the entire PD 3.1 EPR ceiling — **but the electrical collision is the mild one.** At η_wp 0.30–0.45 it puts **1.1–1.4 W/cm² at the LED plane, 4–5.6× the worst-case flux modelled anywhere in the tree**, and §3.3's sealed cavity means no supply or fan reaches it. **T1-A, not T1-C, is the worst-case tile** — adding the 1064 nm channel *lowers* per-tile draw, because its V_f is 1.40 V against CH_A's 2.10 V.
>
> **The distinction that makes §3.5 usable, and which is routinely lost: *populated* is not *driven*.** Populating 80 sockets costs BOM and 0.53 W of standby, not LED power; a fully populated helmet under the ~6-tile governor draws what a 20-tile build draws. Full population is `OI-HEXTILE-06`'s cost decision; full *activation* is the impossible one.
>
> **Two findings fall out of the same arithmetic run backwards.** (i) **§3.6 — whole-vault simultaneous illumination is affordable at ~30 W** (1.5 % drive), inside the existing envelope, and is specified nowhere; it matters because the Grade A Alzheimer's protocol asks for *whole-head* geometry, so `NP-HW-HEXTILE-001` §9.3's *"placement options, not capability"* is **too strong**. It is also honestly bounded: at that irradiance a 20-min session delivers 7.2 J/cm², **below** the §3.4 threshold — coverage, not dose. (ii) **§3.7 — local irradiance and total optical output are different quantities.** Total optical is envelope-capped at ~13–14 W *whatever the tile population*; only **coverage** scales with tiles. With `NP-OPT-PSF-001` §3.3's 26.2 mm cortical resolution floor at ~65 % of the tile pitch, the dense lattice buys **irradiance, not spatial precision** — an emitter count is not a capability claim.
>
> **One finding runs against the product.** §3.4 records that the **1064 nm channel delivers 28 mW/cm², 9× below the 0.25 W/cm² its own Grade A cognitive-enhancement protocol specifies**, and a 90-site 1064-only tile would still reach only ~85 mW/cm². That is an η_wp ≈ 4.8 % emitter wall, not a budget shortfall — **more watts cannot fix it.** Raised on the owning document as `OI-HEXTILE-21`.
>
> New open items **OI-PWR-07–10**; new decision **D-4** (governor denominated in watts, not tile count). §3.5 and §3.6 are routed to `OI-HEXTILE-06` and `OI-HEXTILE-09` as decision inputs — this document does not own them and does not decide them.

---

> **⚠ READ FIRST — what this document is and is not.**
>
> Every existing document that touches power draw (NP-HW-HEXTILE-001, NP-THERM-CFD-001, NP-THERM-CFD-R1-001, NP-THERM-BEZEL-001, NP-HELMET-GEOM-001) cites `CLAUDE.md §4.5` as an **input** and builds thermal/mechanical analysis *from* it. None of them derive it. This document runs the arithmetic the other direction: given the actual biological/optical/thermal ceilings a user can safely be exposed to, what power budget do they imply — and does the current one ([T1](GLOSSARY.md#t1) peak 45–50 W, [T2](GLOSSARY.md#t2) peak 70–74 W) hold up?
>
> **Answer, short form:** T1's [PBM](GLOSSARY.md#pbm) figure is coincidentally close to a real thermal ceiling, derived for the wrong reason. T2's figure is not close to anything — it was never extended to include [TMS](GLOSSARY.md#tms) at all, and the modality it's actually sized for (1064/1170nm PBM) is well inside the true limit. Both need principal decisions before they can be called "locked" again.

---

## 1. Methodology

Two kinds of constraint govern how much power a modality may safely draw, and they behave completely differently under "give it more battery":

| Constraint type | Examples | Response to more power/battery |
|---|---|---|
| **Inelastic — hard biological ceiling** | 40 µC/cm² [charge density](GLOSSARY.md#charge-density) ([tDCS](GLOSSARY.md#tdcs)/tACS/HD-tDCS), [IEC 62471](GLOSSARY.md#iec-62471) retinal [MPE](GLOSSARY.md#mpe) (visual), [IEC 60825-1](GLOSSARY.md#iec-60825-1) laser class (1170nm) | **None.** No amount of extra battery lets you exceed a dose limit safely. The electrical budget for these modalities is capped at whatever current/optical-power delivers the dose limit, full stop. |
| **Elastic — heat-removal-bound** | PBM scalp contact (42 °C limit), 1170nm [TEC](GLOSSARY.md#tec), TMS coil (if scalp-adjacent windings run warm) | **Scales with cooling capacity**, not raw wattage. The ceiling is "how fast can we move heat away from tissue," which a bigger heatsink, more fan airflow, or a better conductive-export path can genuinely raise. More battery only helps if it's paired with more heat-rejection hardware — batteries store energy, they don't remove heat. |

The right procedure, per modality: (1) identify which bucket it's in; (2) for inelastic modalities, the safety ceiling *is* the power ceiling — done; (3) for elastic modalities, find the actual heat-removal capacity of the current design and back-calculate the electrical power it supports, not the other way around. Only after every modality's true ceiling is known does it make sense to sum concurrent combinations and ask what battery/PD contract the result requires.

## 2. Inelastic modalities — not power-budget-relevant

[BES](GLOSSARY.md#bes)/tACS (≤1 mA), tDCS (≤2 mA, 40 µC/cm²), [VNS](GLOSSARY.md#vns)+[HRV](GLOSSARY.md#hrv) (≤2 mA), clinical [tACS](GLOSSARY.md#tacs) (≤4 mA, 21-ch), [sLORETA](GLOSSARY.md#sloreta) [HD-tDCS](GLOSSARY.md#hd-tdcs) (≤2 mA/electrode, ≤5 of 21 channels live), [cervical VNS](GLOSSARY.md#tcvns) (gel electrode, cardiac-interlocked), and 21-ch [qEEG](GLOSSARY.md#qeeg) (passive ADS1299 sensing) are all current-limited in the low-milliamp range at low compliance voltages. Order-of-magnitude: a handful of channels at a few mA and a few volts compliance is tens to low hundreds of milliwatts, combined. Visual stimulation (216 [micro-LEDs](GLOSSARY.md#micro-led), IEC 62471 hardware MPE at 50% of exempt-group threshold) and neural audio [entrainment](GLOSSARY.md#entrainment) ([planar magnetic](GLOSSARY.md#planar-magnetic-driver) + [bone conduction](GLOSSARY.md#bone-conduction)) are similarly bounded to low single-digit watts by their own safety/output specs, independent of anything in §4.5.

**None of these can move the power budget meaningfully even at their safety ceiling.** They are correctly treated as fixed small overhead. The two modalities that matter are PBM (§3) and TMS (§4) — and the current T2-peak figure turns out to be built for a third, the 1170nm laser (§5), while never accounting for TMS at all.

## 3. PBM — the aggregate thermal ceiling, estimated

NP-HW-HEXTILE-001 §9 already runs this calculation, but backwards: take the *given* T1 peak envelope (45–50 W), subtract non-PBM overhead (~6–8 W), divide by per-tile draw, and conclude "~6 tiles concurrent, not eighty." That's budget → capability. The question this section asks is capability → budget: independent of the 45–50 W figure, how many tiles can the 42 °C scalp limit actually tolerate?

### 3.1 What the existing single-tile model gives us

NP-THERM-CFD-R1-001 §5.1 models one [hex tile](GLOSSARY.md#zone-module) under the adopted base-thermal design (BN-boss conductive via to an external fan-cooled heatsink, ~90% of module heat exported, cavity left stagnant/unventilated to preserve the [EMF](GLOSSARY.md#emf) shield):

| Condition | Face temp | Margin to 42 °C |
|---|---:|---:|
| Worst-case ambient (43.3 °C), T1-std flux | 46.7 °C | **FAIL by 4.7 °C** — but this ambient is already in NP-ENV-OPRANGE-001's block zone (>43 °C), so PBM wouldn't run here anyway |
| **Nominal ambient (25 °C), T1-std flux** | **30.7 °C** | **PASS, +11.3 °C margin** |

The nominal-ambient case is the one that matters for "how many tiles can run during normal use," and it shows substantial headroom on a single, thermally-isolated tile. But the R1 model explicitly assumes a **single periodic hex cell with adiabatic side walls** — it cannot answer the aggregate question by construction, because it assumes zero heat transfer between adjacent tiles. NP-HEX-ZM-001 §6 flags this directly: "whole-vault active tiling raises aggregate scalp thermal load." NP-HW-HEXTILE-001 §9.3 then resolves that concern circularly — because the power budget already caps concurrency at ~6 tiles, and 6 tiles' area resembles the previously-validated 5-slot footprint, the aggregate question is declared bounded, without ever computing it independently.

### 3.2 A first-order aggregate estimate

The BN-boss via exports ~90% of each active tile's heat directly to an external heatsink, bypassing the stagnant cavity almost entirely. The residual 10% is what accumulates in the shared, unventilated cavity — and *that* residual is the real aggregate-concurrency question, because the exported 90% is a heatsink-sizing problem (elastic — see §3.3), not a scalp-safety problem.

**Assumptions (stated, not measured):**
- Per-tile duty-averaged draw at the R-4 pulsed spec (400 mW/cm², 25% duty): 6.25 W (NP-HW-HEXTILE-001 §9.2).
- Residual to cavity per active tile: 10% × 6.25 W = 0.625 W.
- Effective vault surface area for cavity-to-ambient rejection: ~1000 cm² = 0.1 m² (NP-HELMET-GEOM-001 §... "standard over ~1000 cm²").
- Cavity-to-ambient thermal resistance: using the R1 fan-off "outward path" figure (≈0.41 m²K/W total, dominated by the ≈0.23 m²K/W stagnant air gap) as a stand-in, since the cavity itself is never actively ventilated regardless of fan state — the fan cools the external heatsink at the via terminus, not the cavity air.
- Heat from N concurrently active tiles is treated as uniformly distributed across the whole vault area (a simplification — see caveat below).

**Result:** ΔT per active tile ≈ (0.625 W × N / 0.1 m²) × R, giving roughly **2.6 °C/tile at R = 0.41** or **1.4 °C/tile at R = 0.23**. Against the 11.3 °C single-tile margin, that consumes the margin at:

| Resistance assumed | Tiles before margin exhausted |
|---|---:|
| 0.41 m²K/W (conservative, full outward path) | **~4** |
| 0.23 m²K/W (optimistic, air-gap-only) | **~8** |

**This brackets the existing power-derived ~6-tile figure.** That is worth stating plainly: the current concurrency limit, arrived at for the wrong reason (an inherited wattage number, not a thermal calculation), lands inside the range a first-order thermal estimate independently produces. This is not confirmation — it's a rough lumped model against a single-cell [CFD](GLOSSARY.md#cfd) result that wasn't designed to answer this question — but it means the existing ~6-tile rule is probably not leaving large amounts of safe headroom on the table, and is also probably not unsafe by a wide margin either. **It needs the real verification-grade multi-tile CFD (extending OI-R1-01) before either direction can be trusted**, but "redesign the whole power architecture to unlock many more concurrent tiles" is not obviously the right next move based on what's here — improving the export path (§3.3) is more likely to move the number than a bigger battery is.

>  **⚠ Note added 2026-09-03 — `NP-THERM-CFD-N1-001` reverses this subsection's premise; the arithmetic below is unchanged and is left as written.** Three things it found. **(a)** The single-cell result this estimate divides is not a single tile: R1's periodic cell has **adiabatic side walls**, which is the boundary condition of an *infinite array of identically-driven tiles*. The 11.3 °C margin already has every tile in it, so it is not headroom that tile count spends (`NP-THERM-CFD-N1-001` §3). **(b)** That 11.3 °C is itself ~18 % too generous: R1's published temperatures reproduce at **0.649 ×** the flux its own table labels, consistent with η_wp applied twice, which puts the true margin at **9.2 K** (§2.3, `OI-N1-01`). **(c)** The term that actually scales with N is the **shared external heatsink**, not the cavity — with the sink pinned the face moves 0.2 K from N = 1 to N = 80, and at 0.5 K/W it moves 17.6 K (§5). **The 4–8 bracket, and its coincidence with the power-derived ~6, do not survive a model with a heatsink in it.** No tile count should be quoted from this subsection pending `OI-N1-02`.

**Caveat this estimate cannot resolve:** the model spreads N tiles' residual heat uniformly across the *whole* vault area. A protocol that clusters 6 tiles over one region (e.g., bilateral [DLPFC](GLOSSARY.md#dlpfc)) concentrates that residual heat locally rather than spreading it — the true local ΔT for a clustered montage is worse than this whole-vault average suggests, while a spatially-distributed 6-tile activation is better. **The current flat "~6 tiles, anywhere" rule does not distinguish clustered from distributed montages, and this analysis suggests it should.** New [open item](GLOSSARY.md#open-item), §8.

### 3.3 The actual lever: export efficiency, not battery size

Because 90% of each tile's heat already bypasses the scalp-adjacent cavity via the BN-boss/via path to an external, fan-cooled heatsink (idealized as a "perfect sink" in the R1 study), that exported portion is a **heatsink/fan capacity problem** — genuinely elastic, addressable with bigger hardware exactly as the brief for this document invited ("we can adjust battery and power circuits as needed"). But the *cavity* cannot be ventilated without breaching the EMF shield — that's a fixed architectural constraint no battery or fan fixes. The only way to raise the aggregate ceiling beyond what §3.2 estimates is:

1. Improve via export efficiency beyond ~90% (reduces the residual that accumulates in the sealed cavity), or
2. Give the sealed cavity a better non-RF-breaching conductive path to the outer shell (e.g., via the existing [mu-metal](GLOSSARY.md#mu-metal)/palladium-polyester layers, which are already thermally conductive), or
3. Accept montage-dependent concurrency limits (§3.2 caveat) rather than a flat number.

**A bigger battery alone does not raise PBM concurrency** — the bottleneck by this estimate is the sealed cavity's residual-heat export path, not available wattage.

>  **⚠ Note added 2026-09-03 — `NP-THERM-CFD-N1-001` §5.1 finds this section's lever is pointed the wrong way.** Option 1 above ("improve via export efficiency beyond ~90 %") **routes heat away from the cavity and into the shared external heatsink, which is the term that scales with N.** At the design point ~90 % of the heat is already in that term and only ~10 % is in the cavity path this section proposes to attack; above the crossover, raising export efficiency makes the face *hotter*. The correct statement of the lever is **rejection (`R_sink`), not export fraction**. **The conclusion of this section stands, for a different reason:** a bigger battery does not help because the bottleneck is rejection — and rejection is where the design has no specification at all (`OI-N1-02`, BLOCKING). Options 2 and 3 are unaffected; option 3 (montage-dependent limits) is separately answered in the negative by §6 of that document (`OI-PWR-10`).

### 3.4 The constraint this document's methodology omitted — an efficacy floor

§1 frames every modality as bounded from **above**: inelastic (dose-capped) or elastic
(heat-removal-bound). Both are ceilings. **A budget bounded only from above has no lower bound**, so
it cannot distinguish *enough* power from *any* power — which is how §3.2 could bracket the tile
count without once asking what a tile is for. The floor was never missing from the programme, only
from this document's method.

`docs/pbm_neuro_protocols.md` supplies it. The positive trials cluster in a band:

| Quantity | Band | Source |
|---|---|---|
| Scalp [irradiance](GLOSSARY.md#irradiance) | **0.02–0.3 W/cm²** | MASTER SUMMARY, every transcranial row |
| Session dose | **10–120 J/cm²** | ditto |
| Session length | **6–30 min** | ditto |
| Minimum threshold | **≥10–60 J/cm², delivered repeatedly** | dosimetry lesson 1 |

The lesson attached to that table is the load-bearing part: *"Under-dosing, not mechanism failure,
explains most nulls"* — NEST-1/2/3 (808 nm, stroke) and Iosifescu 2022 (830 nm, depression) failed
on delivered energy, not on principle.

**Consequence for this document.** The PBM envelope is not generous headroom above a floor of zero;
it is a ceiling roughly one decade above a floor that matters. §3.2's 4–8 tile estimate should be
read against 0.1–0.3 W/cm² as the thing being bought, and `NP-HW-HEXTILE-001` §4.3.1's design point
(403 mW/cm² per channel at full drive, 200 mW/cm² [CW](GLOSSARY.md#cw)) is the top of the validated band, not an
arbitrary ambition.

**One channel does not clear the floor comfortably.** `NP-HW-HEXTILE-001` §4.3.2 gives the 1064 nm
channel **28 mW/cm²** at 30 sites — inside the band, but **9× below the 0.25 W/cm² that the Grade A
cognitive-enhancement protocol specifies**, and a 90-site 1064-only tile would still reach only
~85 mW/cm². That is an emitter-efficiency wall (η_wp ≈ 4.8 %), not a power-budget one: more watts
cannot fix it, because the tile is already at the R-6 current ceiling. Raised on the owning document
as `OI-HEXTILE-21`; recorded here because it is the one place where the *floor*, not the ceiling,
binds.

### 3.5 Full population at full drive — the bound, stated once

§3.2 asked how many tiles the thermal path tolerates. The inverse — what a **fully populated, fully
driven** lattice would draw — is asked often enough to be worth recording as a bound, and has never
been written down.

Inputs: 80 sockets (`NP-HW-HEXTILE-001` §8.2.1 `ROW_WIDTHS`, **[PROVISIONAL](GLOSSARY.md#provisional-placeholder-uncalibrated-unvalidated)** pending [REG-1](GLOSSARY.md#reg-1)/ACT-1);
the most power-hungry tile type with a specified electrical figure.

**[T1-A](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) is the worst case, and T1-C is not.** Counterintuitively, adding the third channel *lowers*
per-tile draw, because 1064 nm's V_f (1.40 V) is well below CH_A's (2.10 V) and the 30/30/30 split
trades away high-V_f red sites:

| Type | Emitters | Instantaneous at 150 mA | Basis |
|---|---|---|---|
| **T1-A ★** | 45 + 45 | **25.0 W** | `NP-HW-HEXTILE-001` §8.1 |
| T1-C | 30 + 30 + 30 | ~23.0 W | `NP-HW-HEXTILE-001` §8.1 V_f figures × §4.2 counts |
| T1-B | ~44 | ~half of T1-A | `NP-HW-HEXTILE-001` §4.5 |

| Rail | 80 × T1-A, all channels |
|---|---|
| VLED at 24 V | 80 × 25.0 W = **2,000 W → 83.3 A** |
| 3.3 V logic, all modules active (`NP-HW-HEXTILE-001` §8.3) | 80 × 25 mA = 2.0 A → 6.6 W |
| Non-PBM overhead (`NP-HW-HEXTILE-001` §9.1) | ~6–8 W |
| **Total** | **≈ 2.0 kW** |

Time-averaged at the R-4 duty cap: **~514 W**. Dual-channel CW at 200 mW/cm²: **~1,014 W**. The
instantaneous 2 kW still sizes the rail, the contacts and the cluster switches in all three cases —
at 80 tiles this is beyond what the carrier bulk decoupling of `NP-DRV-SHELL-002` §9.2 absorbs.

**Four independent collisions, in increasing order of severity:**

1. **Power delivery.** CLAUDE.md §4.5 tops out at 20 V/5 A = 100 W [EPR](GLOSSARY.md#epr). 2 kW is **20× the maximum
   negotiable contract** and **8.3× the entire [USB-C PD](GLOSSARY.md#usb-pd) 3.1 EPR ceiling** (240 W). At mains it is
   16.7 A on 120 V — over a standard 15 A branch circuit.
2. **Distribution.** 83.3 A must cross the `NP-HEX-ZM-001` §5.3c posterior blind-mate boss and the two-bowl parting
   plane. `NP-HW-HUB-001` OI-HUB-C19 sizes the 15–20 V → 24 V boost at **~35 W / ~1.46 A**; this is
   ~57× that. Each of the 18 Class B cluster gates would carry a 6-tile cluster at 6.25 A.
3. **The 3.3 V budget breaks its own requirement.** `NP-HW-HEXTILE-001` §8.3's ~310 mA / ~1.0 W total assumes 6 active
   and 74 in standby. All-80-active is 2.0 A / 6.6 W — 6.6× a figure that is binding on
   `OI-HEXTILE-07`.
4. **Thermal — the binding one, and it fails by the widest margin.** At η_wp 0.30–0.45 (`NP-THERM-CFD-001`
   §4), 2 kW puts **1,100–1,400 W at the [LED](GLOSSARY.md#led) plane**, or **1.1–1.4 W/cm²** over the
   ~1,000 cm² vault. That is **4–5.6× the worst-case flux modelled anywhere in the tree**
   (0.25–0.35 W/cm², T2 peak, 1170 nm laser zone) and ~7× the T1-peak figure. Even the duty-capped
   514 W case lands at 0.28–0.35 W/cm² — the current worst-zone flux, applied vault-wide instead of
   in one zone. Extending §3.2's lumped model to N = 80 gives a rise of order 100 °C; the model
   breaks down long before that, but the sign and order are unambiguous, and they agree with §3.2's
   own conclusion that the 42 °C limit binds somewhere near 4–8 tiles.

**This is not a "buy a bigger supply" problem, and §3.3 is why.** PBM is elastic, but the elastic
lever is export efficiency, and the residual path terminates in a cavity that cannot be ventilated
without breaching the EMF shield. **A fully populated, fully driven lattice is unsafe before it is
unpowered.**

**The distinction that makes this finding usable: *populated* is not *driven*.** Populating 80
sockets costs [BOM](GLOSSARY.md#bom) (`NP-HW-HEXTILE-001` §6.4, ~$920/headset) and **standby** current (80 × 2 mA =
160 mA / 0.53 W) — not LED power. A fully populated helmet obeying the ~6-tile governor draws
exactly what a 20-tile build draws. **Full population is a cost decision (`OI-HEXTILE-06`); full
activation is the physically impossible one**, and the two are routinely conflated. Routed to
`OI-HEXTILE-06` as a decision input.

### 3.6 A whole-vault low-irradiance mode is affordable, and is not specified anywhere

§3.5's arithmetic runs the other way too, and the result is more interesting than the bound.

Because irradiance scales linearly with drive, the whole 80-tile lattice can be lit simultaneously
provided the per-tile drive is scaled down:

| Target scalp irradiance | Fraction of full drive | 80-tile electrical | Inside the 45–50 W envelope? |
|---|---|---|---|
| 6 mW/cm² (a marketed helmet's *measured* output — see `docs/reference/competitive-position.md`) | 1.5 % | **~30 W** + ~14 W overhead ≈ **44 W** | **Yes**, marginally |
| 20 mW/cm² (bottom of the §3.4 band) | 5.0 % | ~99 W | No |
| 40 mW/cm² | 9.9 % | ~198 W | No |

**So whole-vault simultaneous illumination is a deliverable operating mode at the bottom of the
band, and only there.** This matters because the strongest indication in the evidence base asks for
exactly that geometry: `pbm_neuro_protocols.md` grades Alzheimer's **A** and specifies the site as
*"whole-head + intranasal"*, and cross-cutting principle 4 is *"target the network, not one spot."*
`NP-HW-HEXTILE-001` §9.3 concludes that the lattice buys *"placement options, not capability"* — on
this arithmetic that conclusion is too strong, because a mode exists that six tiles cannot produce
at any drive level.

**It is also the honest limit.** At 6 mW/cm² × 20 min the delivered dose is **7.2 J/cm²**, below
§3.4's ≥10 J/cm² threshold. The affordable whole-vault mode is *coverage*, not a therapeutic dose,
and must never be presented as the latter. What the architecture cannot do is whole-vault coverage
**and** in-band irradiance simultaneously; it must choose, and today it can only express one of the
two choices.

Routed to `OI-HEXTILE-09` (the governor has to permit this shape) and `OI-HEXTILE-06` (it is an
argument *for* populating more sockets that the cost model cannot see). New item `OI-PWR-07`.

### 3.7 Local irradiance and total optical output are different quantities

A distinction that is easy to lose and changes which claims are defensible.

**Total optical output is capped by the power envelope, not by emitter count.** At η_wp ≈ 34 % for
the T1-A mix, the ~38–42 W available to emitters (`NP-HW-HEXTILE-001` §9.1) yields **~13–14 W
optical, whatever the tile population.** Adding sockets redistributes that budget; it does not
enlarge it.

| Quantity | Governed by | Scales with more tiles? |
|---|---|---|
| **Local irradiance** (mW/cm²) | emitter areal density × per-emitter flux | No — set by the tile, not the lattice |
| **Total optical output** (W) | the USB-C PD envelope | **No** |
| **Coverage** (cm² illuminated at once) | envelope ÷ chosen irradiance | **Yes** |

**Only the third scales.** The practical consequence is that for a *whole-head dose target* the
concurrency ceiling barely matters — six bright tiles and eighty dim ones deliver the same joules
per second — while for a *focal high-irradiance protocol* (bilateral DLPFC at ≥60 J/cm²/site,
cognitive PFC at 0.25 W/cm²) the tile-level irradiance is the whole ballgame and coverage is
irrelevant.

**Do not state the emitter count as a capability claim.** `NP-OPT-PSF-001` §3.3 settles the
temptation: the cortical resolution floor is **26.2 mm, ~65 % of the 40 mm tile pitch**, and *"there
is little spatial selectivity left to buy below module granularity."* The 8.6 emitters/cm² lattice
buys **irradiance, not spatial precision.** `docs/reference/competitive-position.md` carries the
comparative form of this finding.

---

## 4. TMS — no power budget exists anywhere in the design

A full search of the document tree (CLAUDE.md, NP-DT-001, NP-HELMET-GEOM-001, NP-HW-HUB-001, NP-ENV-OPRANGE-001, NP-THERM-CFD-*) found **zero** electrical specification for TMS coil drive — no capacitor bank, no discharge voltage, no coil current, no driver topology, no pulse energy. Every reference covers field strength (0.1–0.5 T), coil geometry (focal figure-8), and the EMF-gating interlock timing (5 ms pre-pulse / 50 ms hold) — never power. TMS also does not appear in the hub power architecture or the thermal power-budget table (NP-THERM-CFD-001 §4): the T2-peak figure (70–74 W) is explicitly annotated there as **"worst-zone LED-plane heat flux (1170 laser zone)"** — i.e., it was sized for 1170nm PBM, not for TMS. TMS is simply absent from the electrical model.

### 4.1 Why this is not a small gap

This section uses general TMS device engineering knowledge (not project-specific citations — flagged as an open item requiring a real literature/datasheet source before any number here is trusted) to put an order-of-magnitude bound on what TMS coil drive actually needs, so the gap can be sized rather than just noted.

Clinical figure-8 [rTMS](GLOSSARY.md#rtms) stimulators discharge a capacitor bank (typically ~1600–2000 V, ~150–200 µF, storing on the order of 200–500 J) into the coil over roughly 100–300 µs to produce ~1.5–2.0 T at the coil face — the field level needed for the 120% resting-motor-threshold protocols the project's own evidence base targets (`docs/neuromod_neuro_protocols.md`: "figure-8, left DLPFC, 10Hz, 120% RMT, 3000 pulses"; [iTBS](GLOSSARY.md#itbs) "600 pulses, 3 min"). For a fixed coil geometry, discharge energy scales roughly with the square of peak field (E ∝ I² ∝ B²), so scaling down to [NeurOne](GLOSSARY.md#neurone)'s stated 0.1–0.5 T target range against a ~1.5–2.0 T clinical reference gives:

| NeurOne target field | Scaled energy/pulse (order of magnitude) |
|---|---:|
| 0.1 T (bottom of range) | ~1–2 J |
| 0.5 T (top of range) | ~16–40 J |

**Average power during an active pulse train** (capacitor must recharge between pulses at the protocol's pulse rate):

| Protocol | Rate | At 0.1 T (~1.5 J/pulse) | At 0.5 T (~40 J/pulse) |
|---|---|---:|---:|
| Standard rTMS | 10 Hz | ~15 W | **~400 W** |
| iTBS | 600 pulses / 190 s ≈ 3.2 Hz avg | ~5 W | **~130 W** |

**At the top of NeurOne's own stated field range, sustaining the pulse rate the project's cited clinical protocols require draws more average power than the entire currently-allocated T2-peak budget (70–74 W) — for TMS alone, before any other T2 modality, EMF-shield gating overhead, or safety-MCU load is added.** Even the *low* end of the field range (0.1 T) consumes a meaningful fraction of the existing peak budget for a single modality that isn't in the model at all today.

### 4.2 A second, separate finding: the field target itself may be too low

Independent of power: 0.1–0.5 T is well below the ~1.5–2.0 T that commercial figure-8 coils typically need to reach 120% RMT in most subjects. If NeurOne's 0.1–0.5 T spec is a hard constraint (driven by the wearable form factor, coil size, or Helmholtz-cancellation interaction), the protocols the evidence base cites (`docs/neuromod_neuro_protocols.md` §TMS) may not be achievable at all with this coil, regardless of how the power budget is resolved. This is a coil electromagnetic design question, not a power question, and is out of scope for this document — flagged as a new open item (§8) because it changes what §4.1's energy estimate should even be scaled to.

### 4.3 Recommendation

TMS cannot be assigned a trustworthy power figure today. Per direction from design review, the next step is **quantifying the real requirement**, not picking an architecture yet: (1) resolve §4.2 — confirm the actual field strength needed for the targeted clinical protocols and whether 0.1–0.5 T is real or a placeholder; (2) get an actual coil inductance/geometry estimate so E ∝ B² scaling can be replaced with a real capacitor-bank calculation; (3) only then decide whether TMS shares the main battery-buffered rail (requiring a purpose-built high-energy capacitor bank and a PD contract likely well above the current 100 W EPR ceiling) or is powered externally/mains-tethered for T2 sessions (excluding TMS from [Autonomous operation](GLOSSARY.md#autonomous)). This is routed to principal decision, §7.

### 4.4 A third power-path option §4.3 did not consider — a second inlet alongside USB-C

§4.3 frames the TMS power path as a binary: **share the main battery-buffered rail**, or run
**external/mains-tethered** and lose Autonomous for T2. `OI-PWR-04` records it that way. A third option
exists and was not assessed, and on the evidence below it dominates both.

**The proposal: keep [USB-C](GLOSSARY.md#usb-c) exactly as it is — data, programming, and all T1 power — and add a
second, power-only inlet used for high-draw T2 sessions.**

**The property that makes it better than either recorded option is scoping.** §4.3's tethered option
excludes TMS from Autonomous by excluding *the device* from Autonomous whenever it is powered for T2. A
second inlet excludes only the modality that forces the exclusion:

| | Shared rail (§4.3) | Mains-tethered (§4.3) | **Second inlet** |
|---|---|---|---|
| T1 on a power bank (Autonomous) | Yes | Yes | **Yes — unchanged** |
| T2 1170 nm / TMS headroom | Needs a purpose-built capacitor bank and a contract above 100 W EPR | Yes | **Yes** |
| What loses Autonomous | — | The device, whenever T2-powered | **Only the T2 session that needs it** |
| New isolation ownership | No | **Yes**, if mains-derived | **No**, if the inlet is a PD sink — see below |

CLAUDE.md §1 lists *"wired-first USB-C default (zero RF at scalp)"* and Autonomous operation among the
founding principles; this is the only one of the three options that leaves both intact for T1.

#### 4.4.1 The form matters more than the idea: a second PD sink, not a DC inlet

| | **Second USB-C, PD sink only** | Barrel / proprietary DC inlet |
|---|---|---|
| EMF Layer 5 filter | **Reuses the USB-C filter already specified** (CLAUDE.md §4.3, 30–50 [dB](GLOSSARY.md#db)) | New filter topology, new [EMC](GLOSSARY.md#emc) qualification |
| [IEC 60601-1](GLOSSARY.md#iec-60601-1) isolation | **Stays [SELV](GLOSSARY.md#selv)** — the certified charger is the barrier | **NeurOne becomes the isolation barrier** |
| CLAUDE.md §2.2 EU stance | Preserved — *"any PD-compliant charger must work"* | Contradicts it directly |
| Headroom | 2 × 100 W EPR = **200 W** | As specified |
| Connector qualification | Already done | New |

**The isolation row is the decisive one.** `NP-DT-001` **DI-REG-01** makes IEC 60601-1 binding and
**VE-11** (accredited-lab standards testing, G3, Month 10–14) is still **Open**. Owning a mains
isolation barrier on a device with conductive applied parts — tDCS, tACS, VNS electrodes on skin —
is a materially larger regulatory surface than sinking SELV from a certified brick, and T2 is the
[510(k)](GLOSSARY.md#510k) tier where that surface is scrutinised. **Take the cheap path: two PD sinks.**

**The mechanical precedent already exists.** `NP-TOOL-HUB-001` §3 F-02 and **HUB-MDR-04** specify
**two** hub port openings — USB-C charge/data and a [DFU](GLOSSARY.md#dfu)/service port — each with a molded 1.0 mm
boss, a tethered silicone cover and a compression-fit gasket. A third port opening is the same
feature again, not a new one. Note **FAI-HTOOL-02** (BLOCKING) constrains tether reach so a cover
cannot foul the F-04 fan intake; a third tether inherits that constraint rather than complicating it.

#### 4.4.2 CLAUDE.md §2.2 may already assume this, and nobody wrote it down

**§2.2 ships [Pro Full](GLOSSARY.md#pro-full) with "65 W NeurOne [GaN](GLOSSARY.md#gan) (branded) × 2", BOM $26** — two bricks at $13 each,
against [Pro Entry](GLOSSARY.md#pro-entry)'s single brick at $13. But **§4.5's T2-peak row negotiates a single 20 V/5 A
(100 W EPR) contract.** Two 65 W supplies is 130 W, which a single-inlet device cannot draw and a
100 W contract does not describe.

Three readings, and the document set does not distinguish them:

1. The second brick is an **undocumented spare** — plausible, but §2.2 prices spares nowhere else and
   the charger table is otherwise strictly keyed to *"peak draw of configuration."*
2. A **dual-inlet architecture was assumed** when §2.2 was written and never specified anywhere else.
3. The second brick powers a **separate T2 accessory** (a TMS driver, a 1170 nm laser/TEC assembly)
   that has no enclosure, no port and no power spec in any document — consistent with §4's central
   finding that TMS is absent from the electrical model entirely.

**Reading 2 or 3 would mean this section is documenting an existing intent rather than proposing a
new one.** §2.2 is a **locked** section and this document does not modify it; the inconsistency is
raised as **`OI-PWR-11`** for [the principal](GLOSSARY.md#the-principal) to resolve. **It should be resolved before any design
work starts** — the answer determines whether §4.4 is a proposal or a specification.

#### 4.4.3 Four costs, none fatal, one of which must be measured rather than argued

1. **EMF — bench, not analysis.** CLAUDE.md §4.3 Layer 5 is *"USB-C + [accessory port](GLOSSARY.md#accessory-port) filters
   (30–50 dB)."* A second power inlet carrying up to 5 A of switched current is a materially worse
   aggressor than a data port, and `NP-TOOL-HUB-001` §2 places the hub [PCB](GLOSSARY.md#pcb) at or immediately adjacent
   to the **occipital arch** — inside the assembly whose *measured* shielding is the product's primary
   technical claim (CLAUDE.md §1). **This cannot be closed on paper.** `OI-PWR-12`.
2. **Source arbitration is new safety surface.** Two live sources need OR-ing, inrush control, and
   defined behaviour when either is hot-plugged or removed **mid-session**. A brownout during active
   stimulation is a safety event, not an inconvenience, and the [safety MCU](GLOSSARY.md#safety-mcu) currently has no concept of
   *total available power* at all. `OI-PWR-13`.
3. **The governor gets harder — which argues for building it correctly, not for avoiding it.** **D-4**
   specifies the check as watts against *the negotiated PD contract*; with two inlets it is the sum of
   two contracts, recomputed on hot-plug. A tile-count governor could not express this under any
   reading, which is D-4's point restated.
4. **[UX](GLOSSARY.md#ux).** §2.2's *"power level: reduced… never blocks"* model extends naturally, but a user who
   plugs one supply into either port and finds a T2 session derated needs to be told which port is
   which, and why. Copy problem, not an architecture problem.

#### 4.4.4 What it does not do

> **⚠ 2026-09-15 — the escape clause below fired, and it fired the wrong way for the ladder.**
> `NP-THERM-SINK-001` specified the rejection path and `NP-PWR-THERM-001` §3 re-derived the ceiling
> against it: **31.4 W across the whole lattice, 8.9 W at N = 6, 17.9 W at +35 °C ambient** *(**30.5 / 8.8 / 17.5 W** since the 2026-09-23 Layer 4 deletion's 3 mm re-loft shrank the exterior — `NP-THERM-SINK-001` Rev 3 §3a, `OI-THCOOL-21`)* — not a
> *materially higher* thermal ceiling but a **lower** one, and one that varies with N and ambient in
> a way no configuration-keyed supply can see. §4.4.4's conclusion stands and is no longer
> conditional.

**It does not raise T1 PBM concurrency.** §3.2's thermal estimate (4–8 tiles) and
`NP-HW-HEXTILE-001` §9's power-derived ceiling (~6) are **coincident**, so relieving the power
constraint moves the binding one to heat and gains nothing. §3.3 is the reason: the residual path
terminates in a cavity that cannot be ventilated without breaching the EMF shield, and no inlet
cools it.

**The condition under which that changes is already open.** If `OI-PWR-01`'s verification-grade
multi-tile CFD returns a thermal ceiling materially above the power-derived one, a second inlet
becomes the cheapest way to use that headroom — cheaper than a battery, and it is the only listed
option that adds watts without adding stored energy. **Sequence the CFD first; do not size a power
architecture against a thermal number nobody has measured.**

**Recommendation.** Resolve `OI-PWR-11` (what the second Pro Full charger is for). Do **not** build
this for T1. **Do** carry it into `OI-PWR-04` as the lead option for the T2/TMS power path, subject
to `OI-PWR-12`'s EMF bench result — noting that §4.1's estimate still puts TMS at 15–400 W average
during a pulse train, so even 200 W across two inlets does not settle §4's underlying question. It
widens the envelope; it does not substitute for `OI-PWR-02`/`OI-PWR-03`.

---

## 5. 1170nm deep PBM — the modality T2-peak is actually sized for

NP-THERM-CFD-001 §4 shows the current T2-peak figure (70–74 W) was derived as a thermal budget for the 1170nm laser zone specifically (worst-zone flux ~0.25–0.35 W/cm², annotated "1170 laser zone"). This modality has a real efficiency penalty the LED-based PBM tiles don't: wall-plug efficiency for laser diode + TEC is η_wp ≈ 0.15–0.25, versus 0.30–0.45 for the 660/808/1064nm LEDs — meaning 75–85% of drawn electrical power becomes heat that the TEC must then actively pump away, at additional power cost. This is a genuinely elastic (heat-removal-bound) modality like PBM tiles, but a more expensive one per watt of useful optical output, and its own dedicated thermal validation is still open (FAI-T2-05, "hardware bench — PENDING" per NP-SES-1064-001 §12). The existing T2-peak figure is a reasonable placeholder for this modality specifically; it simply isn't a number that has ever included TMS, per §4.

## 6. What this means for CLAUDE.md §4.5

| Config | Current figure | This analysis |
|---|---|---|
| T1 standard / T1 peak | 17–20 W / 45–50 W | Plausible — §3's independent thermal estimate brackets the existing PBM-driven number (4–8 tiles vs. the assumed 6). Not confirmed to verification grade, but not obviously wrong either. **Rev 2 adds two bounds on either side of it:** the envelope is ~2 % of what a fully populated, fully driven lattice would need (§3.5), and it is sufficient for whole-vault illumination only at the very bottom of the efficacy band (§3.6). Neither changes the figure; both change what it should be read as — a *choice* between coverage and irradiance, not a headroom margin. |
| T2 standard / T2 peak | 44–46 W / 70–74 W | **Not trustworthy as stated.** Built for 1170nm PBM only (§5); does not include TMS (§4), which by itself likely exceeds the entire current T2-peak envelope during an active pulse train at clinically-relevant field strength. **Rev 3:** §4.4's second-inlet option would widen the envelope to ~200 W across two PD sinks, which does **not** settle the question — §4.1 still puts TMS at 15–400 W average during a pulse train, so `OI-PWR-02`/`OI-PWR-03` remain the gating items. Note also that CLAUDE.md §2.2 already ships this tier **two** chargers against a single 100 W contract (`OI-PWR-11`). |

**This document does not propose new locked numbers for §4.5.** T1's figures can likely stand pending the real multi-tile CFD (§3.2). T2's cannot be revised responsibly until §4's two open questions (real field-strength requirement, real coil energy) are answered — at which point the honest range is anywhere from "no change" (if TMS ends up externally powered) to "PD contract and onboard energy storage both need a substantial increase" (if TMS must share the wearable's rail).

> **⚠ 2026-09-15 — both rows have moved, and `NP-PWR-THERM-001` §9 is where the proposal now lives.**
>
> **T1.** "Plausible" is superseded. Against `SPEC-SINK-01` the T1-peak row is an **electrical peak
> the assembly cannot spend**: 38.4 W of device draw at the fully-distributed thermal ceiling *(**37.5 / 15.8 W** since the 2026-09-23 re-loft — `OI-THCOOL-21`)*, 15.9 W
> at an authored N = 6 montage, against ~45–50 W. §3.2's 4–8 tiles and §9's ~6 were never independent
> (both divide the same envelope by the same 6.25 W/tile, `NP-PWRSRC-001` §4.1), and the specified
> ceiling is lower than either. **A 45 W brick already covers it; the 65 W rung buys nothing at T1.**
>
> **T2.** §4's second open question is answered — `SPEC-TMS-01…05` gives the coil an electrical
> specification and the recharge figure is **169 W**, so the T2 + TMS row is **~176 W at a 240 W EPR
> contract**. §4.4's *"~200 W across two PD sinks"* is no longer the relevant widening, because
> `NP-PWR-THERM-001` §11 puts the inlet on the TMS driver rather than on the hub. **The first open
> question — `OI-PWR-02`, the field target — is NOT answered and is now BLOCKING**: at 0.5 T the coil
> is 4.1× short of 120 % RMT, and clinical equivalence at this geometry is ~2,886 W. So the honest
> range §6 describes has collapsed to **two values 17× apart**, and §9 of that study carries the
> lower one **labelled**, never averaged between them.

## 7. Decisions

Recorded so they can be challenged individually. None is locked; all are proposals for design review.

| ID | Decision | Rationale | Reversible? |
|---|---|---|---|
| **D-1** | Frame future power-budget work as elastic (heat-removal-bound) vs. inelastic (dose-capped) per modality, not as a single wattage number | Matches how the constraints actually behave under "add more battery"; prevents re-deriving §4.5 from an inherited figure again | Yes — a documentation/process convention |
| **D-2** | PBM concurrency: keep the existing ~6-tile rule pending verification-grade multi-tile CFD, but add a montage-clustering caveat (§3.2) rather than treating "6 tiles anywhere" as equivalent | The lumped estimate suggests clustered montages carry more local risk than distributed ones, which the current flat rule doesn't capture | Yes |
| **D-4** *(Rev 2)* | **The global concurrent-power governor must be denominated in watts against the negotiated PD contract, not in a tile count.** A fixed "~6 tiles" rule is wrong in both directions: it forbids the ~30 W whole-vault mode of §3.6 (80 tiles, well inside the envelope) and permits 6 tiles at full dual-channel drive (150 W, well outside it) | Tile count is a proxy for power that fails as soon as per-tile drive is variable — and per-tile drive is variable by design, since irradiance is the therapeutic parameter (§3.4). `OI-HEXTILE-09` is the owning item; `NP-DRV-SHELL-002` SH2-DRC-02b's pass condition is currently written as *"global governor present"* and should state the unit | Yes — a firmware/spec convention, not committed hardware |
| **D-5** *(Rev 2)* | **State the efficacy floor alongside every ceiling this document derives.** §1's elastic/inelastic frame is retained unchanged and extended, not replaced | A ceiling-only method cannot distinguish an adequate budget from any budget; §3.4 is the omission being corrected, and it is the reason the T1 envelope reads as tight rather than generous | Yes — a documentation/process convention, like D-1 |
| **D-3** *(scope widened Rev 3)* | TMS power architecture: **not decided.** Quantify field-strength requirement and real coil energy (§4.3) before choosing among the options. **Rev 3: the option set is three, not two** — shared rail, mains-tethered, or **a second PD-sink inlet alongside USB-C** (§4.4), which is the lead candidate because it is the only one that leaves Autonomous intact for T1 | Committing to an architecture before the energy number is real risks building the wrong capacitor bank or wrongly ruling out an option. Rev 3 adds that the binary framing itself was the narrower error — a third option existed and was never assessed | N/A — no decision made yet |

## 8. Open items

| ID | Item | Blocking for |
|---|---|---|
| **OI-PWR-01** | Verification-grade multi-tile aggregate CFD (extends OI-R1-01 to N-tile, non-adiabatic case), including montage-clustering sensitivity. **ADDRESSED, and recommended NARROWED, by `NP-THERM-CFD-N1-001` Rev 1 (2026-09-03).** The aggregate-concurrency and montage-clustering questions are answered on a coupled 80-tile network validated against every published R1 figure; the intra-tile field and mesh-independence return to `OI-R1-01`. **Two findings reverse this row's premise:** R1's adiabatic periodic cell is the N = ∞ boundary condition, so §3.2's 4–8 bracket spends a face margin that was never a function of tile count; and the ceiling is set by the **external heatsink at the via terminus**, which no document specifies (`OI-N1-02`, BLOCKING). A mesh CFD would have returned an answer parameterised on the same unknown | **No longer the gate on §3.2.** `OI-N1-02` is. Disposition of this row is the owner's — `NP-THERM-CFD-N1-001` §11 recommends NARROWED, not closed |
| **OI-PWR-02** | **BLOCKING as of 2026-09-15, and QUANTIFIED rather than resolved (`NP-PWR-THERM-001` §7, PWRTH-D-4).** TMS field-strength requirement: confirm whether 0.1–0.5 T (CLAUDE.md §3) is achievable-and-correct for the 120 % RMT protocols the evidence base targets. **§4.2's concern is confirmed, for a reason §4.2 did not give.** Put through a first-order induced-field comparison against a clinical figure-8 — ratio only, so the geometry factors common to both cancel — the `SPEC-TMS-01` coil at **0.5 T reaches 17 % of the reference coil's maximum cortical field at 20 mm and is 4.1× short of 120 % RMT.** The shortfall is **depth falloff of a 25 mm wing** (0.48 against 0.76 at 20 mm), which §4.2 does not charge it for at all — **not** the peak-field comparison §4.2 does make, and the 1.8× this coil *gains* on pulse width (142 µs against ~250 µs, since the induced field goes as B·ω) is already credited in that 4.1×. Closing it by field alone needs **2.06 T → 613 J/pulse → 2,886 W**, which no PD class, mains accessory or head-worn thermal path in the programme reaches; the other lever is a larger wing, which trades back against the ring period. **Consequence: the TMS supply question has two answers 17× apart and this item decides which**, so it is now the gating item for every T2 power, thermal and mechanical decision | Everything downstream of §4 — and now `NP-PWR-THERM-001` §9's T2+TMS row, which is written at the lower answer and labelled |
| **OI-PWR-03** | ~~Real TMS coil inductance/geometry and capacitor-bank design, replacing the E ∝ B² scaling estimate in §4.1 with an actual calculation~~ **ANSWERED 2026-09-15 by `SPEC-TMS-01…05` (`NP-PWR-THERM-001` §8).** Figure-8, two 25 mm wings in series, 10 turns each, **L = 18.2 µH**, `R_ac` 11.7 mΩ, Q 69; **28 µF at 1,600 V**; **36.0 J/pulse at 0.5 T**; series ring **142 µs**; `I_peak` **1,989 A**; dB/dt 22.1 kT/s. Recharge **169 W** at 10 Hz biphasic-with-recovery (**423 W** monophasic — and no PD class delivers that, which is why the topology is specified rather than left open). **It reproduces §4.1's scaling estimate at both ends of the field range from inputs the estimate shares none of** (1.4 J at 0.1 T against ~1–2 J; 36.0 J at 0.5 T against ~16–40 J; 423 W and 134 W against ~400 W and ~130 W), and `check-power-envelope.ts --validate` pins those correspondences. **Residue: the geometry is chosen by that study, not specified by ME** — wing radius is the single largest lever and sets depth falloff, L, the ring period and the energy at once (`OI-PWRTH-09`, co-decide with `OI-PWR-02`) | **ANSWERED.** Residue is `OI-PWRTH-09` |
| **OI-PWR-04** | **NARROWED 2026-09-15 to (d), or (a) if the applicator must be passive (`NP-PWR-THERM-001` §11, PWRTH-D-7).** With `SPEC-TMS-04`'s **176 W** the option set can be priced for the first time. **(a) shared rail, one inlet — feasible NOW and was not before**: a 240 W EPR contract covers it, and the reason Rev 1 §4.3 rejected it was an *unbounded* requirement, not a large one (the bank is 28 µF). **(b) mains-tethered** — unchanged, and still costs Autonomous device-wide plus IEC 60601-1 isolation ownership. **(c) a second PD sink on the hub** — **DECLINED**: its whole case was *scoping the Autonomous loss to the modality that forces it*, and no power bank sources 176 W, so TMS is outside Autonomous by arithmetic whatever the inlet count is, while `OI-PWR-12`'s cost (a 5 A switched aggressor inside the measured-shielding assembly) stands. **(d) a PD inlet on the TMS driver's own enclosure** — pays none of that: the head-worn hub stays single-inlet so `OI-PWR-12` does not arise, it stays SELV behind a certified brick, `OI-PWR-13`'s arbitration is unneeded for the head-worn assembly, and the 1,600 V bank and the 33 W of winding dissipation are already in the applicator regardless (`NP-PWR-THERM-001` §8.4). **No longer sequenced after `OI-PWR-11`** — §12 answers that item and the answer does not bear on (d). **`OI-PWRTH-07` (passive vs active applicator) is what decides (d) vs (a)** | ME + EE. Gated by `OI-PWR-02`'s field answer, not by `OI-PWR-11` |
| **OI-PWR-05** | 1170nm laser+TEC dedicated thermal/electrical validation (tracks existing FAI-T2-05, still pending bench) | Confirms whether the current T2-peak figure (built for this modality) is itself accurate, independent of the TMS question |
| **OI-PWR-06** | Sourcing for §4.1's clinical TMS energy figures (currently general device knowledge, not a cited datasheet or paper) | Any number in §4 becoming a [design input](GLOSSARY.md#design-input) rather than an order-of-magnitude estimate |
| **OI-PWR-07** | **Is a whole-vault low-irradiance mode a product feature?** §3.6 shows ~30 W buys simultaneous illumination of all 80 sockets at ~6 mW/cm², inside the existing envelope, and that the Grade A Alzheimer's protocol asks for exactly that *geometry*. It is **not** a therapeutic dose at that irradiance (7.2 J/cm² in 20 min, below the §3.4 threshold), so adopting it requires deciding what it is *for* — coverage, comfort, a low-intensity maintenance protocol — and saying so in the protocol library, never as a dose claim | Product + Clinical. Interacts with `OI-HEXTILE-06` (an argument for populating more sockets that the cost model cannot see) and `OI-HEXTILE-09` (the governor must permit the shape) |
| **OI-PWR-08** | **The §3.2 lumped model was never exercised beyond N ≈ 8, and §3.5 extrapolates it to N = 80.** The ~100 °C figure is stated only to fix the sign and order; it is outside the model's validity and must not be quoted as a temperature. Fold the high-N case into `OI-PWR-01`'s verification-grade multi-tile CFD rather than treating it as an independent estimate. **ANSWERED by `NP-THERM-CFD-N1-001` §9** on a node network with no N-range of validity to exceed: **§3.5's sign and order are confirmed and the validity caveat is liftable.** But N = 80 spans **29.4–129.9 °C** across the drive and heatsink range, so the figure is a property of **per-tile drive and `R_sink`, not of population** — a full lattice is thermally unremarkable at the library floor with a good heatsink. §3.5's conclusion should be re-derived on that basis, which removes thermal content from `OI-HEXTILE-06` and leaves its cost content untouched | Any use of §3.5's thermal figure beyond "the 42 °C limit binds long before full population" |
| **OI-PWR-09** | **The efficacy band in §3.4 is drawn from `docs/pbm_neuro_protocols.md`, which is a protocol digest, not a [controlled document](GLOSSARY.md#controlled-document).** It has no serial, no revision, and no [DHF](GLOSSARY.md#dhf) entry, yet Rev 2 now makes it load-bearing for the *lower* bound of the power budget. Either register it or cite its underlying trials directly before any §3.4 figure becomes a design input | Design-control traceability for the floor; `NP-DHF-001` registration |
| **OI-PWR-11** | ~~**CLAUDE.md §2.2 ships Pro Full two 65 W chargers; §4.5 negotiates one 100 W EPR contract. 130 W is not 100 W.**~~ **ANSWERED 2026-09-15 (`NP-PWR-THERM-001` §12, PWRTH-D-8): whatever the second brick is, it is not the TMS supply.** `SPEC-TMS-04` puts the requirement at **176 W**; 2 × 65 = 130 W is **short by 36 %**, and the monophasic figure is 430 W. **Reading 2 — a dual-inlet architecture assumed and never specified — is REFUTED**, so §4.4 was a proposal and not a specification being rediscovered (and §11 of that study declines it on its own merits regardless). **Reading 3 survives only for 1170 nm** (65 W covers a 44–46 W applicator and nothing at TMS). **Reading 1 — an undocumented spare — survives and is the only reading consistent with both §4.5 and `SPEC-TMS-04`.** The residual choice between readings 1 and 3 is a **commercial** question, not a power one, and is `OI-PWRTH-03` with `OI-PWRSRC-15`. **§2.2 remains locked and unmodified** | **ANSWERED.** Residual is `OI-PWRTH-03`, Principal + Commercial |
| **OI-PWR-12** | **EMF qualification of a second power inlet — bench, not analysis.** CLAUDE.md §4.3 Layer 5 is *"USB-C + accessory port filters (30–50 dB)"*. An inlet carrying up to 5 A of switched current is a materially worse aggressor than a data port, and `NP-TOOL-HUB-001` §2 puts the hub PCB at or adjacent to the **occipital arch**, inside the assembly whose **measured** shielding is the product's primary technical claim (CLAUDE.md §1). **The claim is measured, so the qualification must be too** | [EMI](GLOSSARY.md#emi) bench (with [EMF-1](GLOSSARY.md#emf-1)). **Gates §4.4 regardless of how `OI-PWR-11` resolves** |
| **OI-PWR-13** | **Dual-source arbitration, and the safety MCU's missing concept of available power.** Two live supplies need OR-ing, inrush control, and defined behaviour when either is hot-plugged or removed **mid-session** — a brownout during active stimulation is a safety event, not an inconvenience. **The safety MCU has no representation of total available power today**, so this is new [IEC 62304](GLOSSARY.md#iec-62304) surface, not a wiring detail. Interacts with **D-4**: the governor's budget becomes the sum of two negotiated contracts, recomputed on hot-plug | Safety + EE. Follows `OI-PWR-11`; co-decide with `OI-HEXTILE-09` |
| **OI-PWR-10** | **CLAUDE.md §4.5's T1 rows do not distinguish clustered from distributed montages, and Rev 1 §3.2's caveat is still unaddressed.** §3.6 sharpens the case: the same envelope supports 6 clustered tiles or 80 distributed ones with very different local thermal outcomes, so a single wattage row cannot describe both. **ANSWERED and recommended CLOSED by `NP-THERM-CFD-N1-001` §6 (N1-D-2): the answer is no.** Clustered against distributed, at equal N and equal power, is worth **≤ 0.05 K at the design point and ≤ 0.22 K at the envelope edge**, across every authored zone in `00-zones.npps`. The face sits 0.005 m²K/W from the junction and tracks it to within ~1 K (R1 §5.3), the junction is owned by the via, and lateral tissue conduction is ~200× too weak to compete. **§3.2's caveat had the mechanism backwards**: the [CFRP](GLOSSARY.md#cfrp)/µ-metal shell smears cavity residual heat laterally ~13× faster than it rejects it, so clustering cannot concentrate the cavity term. **What is wrong with the flat rule is its unit, not its lack of a geometry term** — see D-4 | Recommended CLOSED with the clustering term dropped. Supersedes D-2's montage-clustering caveat |

## 9. Cross-references

CLAUDE.md §3 (modality stack), §4.5 (power — under interrogation here) · NP-HW-HEXTILE-001 §9 (power-derived concurrency ceiling this document reverses), §4.2/§4.3 (emitter allocation and irradiance — the inputs to §3.5), §6.4 (BOM; `OI-HEXTILE-06`, to which §3.5 and §3.6 are routed), §8.1 (VLED rail, the 25.0 W/tile figure), §8.3 (3.3 V logic budget) · NP-OPT-PSF-001 §3.3 (26.2 mm cortical resolution floor — why §3.7 says density buys irradiance, not precision) · `docs/pbm_neuro_protocols.md` (MASTER SUMMARY + dosimetry lesson 1 — the efficacy floor of §3.4) · `docs/reference/competitive-position.md` (the comparative form of §3.6/§3.7) · NP-TOOL-HUB-001 §2 (hub PCB at the occipital arch), §3 F-02 / HUB-MDR-04 (two hub port openings with tethered covers — the mechanical precedent for §4.4), FAI-HTOOL-02 (tether reach, BLOCKING) · NP-DT-001 DI-REG-01 (IEC 60601-1) and VE-11 (accredited-lab standards testing, Open) · CLAUDE.md §2.2 (charger policy — the `OI-PWR-11` discrepancy), §4.3 (Layer 5 port filters), §1 (wired-first USB-C and Autonomous, the principles §4.4 preserves) · NP-THERM-CFD-R1-001 (single-tile thermal model, BN-boss export study) · NP-THERM-CFD-001 §4 (heat-source model, η_wp, T2-peak = 1170-zone derivation) · NP-HEX-ZM-001 §6 (aggregate thermal concern, raised but not resolved) · NP-ENV-OPRANGE-001 (ambient/duty firmware gate) · `docs/neuromod_neuro_protocols.md` (TMS clinical protocol parameters used in §4.1) · NP-DT-001 DI-PERF-12/13 (TMS and 1170nm design inputs, both still Open/Partial)

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 5 | 2026-12-01 | NeurOne Systems Engineering | **The operating modes are called by name (Connected, Programming, Autonomous, Download), not numbered 1 to 4 (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 6 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 7 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 8 | 2027-01-02 | NeurOne Systems Engineering | **A note at the top: the helmet this document was worked for is replaced (decision log, 2026-12-30). No figure is recomputed and no limit changes.** |
