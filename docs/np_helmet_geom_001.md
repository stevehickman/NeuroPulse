# NP-HELMET-GEOM-001 — Helmet Layer Geometry & Material Constraints

**Program:** NeurOne chassis / mechanical stack

**Status:** DRAFT — design study; first physical-requirements derivation of the four-station
layer stack. Geometry basis is the scan-grounded inner surface (offset-outward
method, principal decision). NOT a locked tooling baseline; gated by REG-1
(10-20 registration), the PDMS thermal-cycle qual, and FMEA reconciliation (§9).

**Companion ISA:** `docs/np_helmet_geom_isa.md`

**Sources reconciled:** `docs/np_hex_zm_001.md` (§3.4 scan geometry, §5 two-bowl
shell), `CLAUDE.md` §4.2 (interlocks/thermal), §4.3 (EMF stack), §4.5 (power/heat),
`docs/np_fmea_001.md`, `docs/np_opt_psf_001.md`, `docs/np_hw_hub_001.md`.

**Revision:** 2 (Rev 1 was written as Rev A)

**Date:** 2026-09-23 (Rev 1: 2026-07-21)

---

> **⚠ Replaced 2026-12-30: this document describes the design before that date: two bowls, 40 mm domed modules and
> cluster clamps.** [The principal](GLOSSARY.md#the-principal)'s decision ([decision log](status/completed-decisions.md), 2026-12-30) is one shell with a light
> socket frame screwed inside, and one module shape for every socket: a flat hexagon, 45 mm across flats and 14 mm deep.
> A tool releases each module's own catch, so the cluster clamps, their bosses and their levers go. There are 31 sockets
> in place of 80, brought in as helmet version 2 after people have worn a trial shell; version 1 is not edited. Every
> new figure is calculated, and nothing is built or measured. The old text stays readable below, and the two bowls
> are the fallback if the test piece fails. No radial total is given here for the new design, and no limit or gate changes.

## 0. Decision record (2026-07-21)

| Item | Decision | Source |
|------|----------|--------|
| **Single inner transparent shield** | **ABANDONED.** Any socket can hold an electrode module, and electrodes must galvanically contact skin, which a continuous dielectric barrier physically blocks. The skull-facing "surface" is the aggregate of per-module sealed faces + inter-socket gap sealing + plugs/caps. | Principal, Q2 |
| **Layer topology** | Skull→out: **L0** per-module sealed faces (user-swapped) → **L1** socket layer / inner bowl (user-separable, cluster levers on outer face) → **L2+L3** [EMF](GLOSSARY.md#emf) stack + structural shell, bonded into one service-only outer bowl. **Replaced 2026-12-30 by one shell (decision log, same date):** L1 becomes a light socket frame screwed inside the shell, with no clamp levers. This row is the two-bowl fallback. | Principal, Q1 |
| **Geometry basis** | **Offset outward** from the scan-grounded inner datum (np_hex_zm_001 §3.4). No re-derivation of the inner surface. | Principal, Q4 |
| **Ear cups** | **Separate rim-mounted subassembly.** Vault stack terminates at the ear boundary already excluded from the lattice. | Principal, Q3 |
| **Reconciliation** | This stack **is** the committed two-nested-bowl shell (np_hex_zm_001 §5). Inner bowl = L1; outer bowl = L2+L3. No architectural conflict; this brief adds the L0 sealing detail and the full radial/material/MTBF treatment. **Replaced 2026-12-30 (decision log, same date):** the committed structure is one shell with a screwed-in socket frame, and the two nested bowls are the fallback. | This doc |
| **Layer 4 station (2026-09-23)** | **DELETED, with the 3 mm outer-bowl re-loft BINDING** (`REQ-CAV-04`). The L2 absorber station (3.0 mm ±0.5) is removed and the outer bowl moves 3 mm inward; radial total **~30–35 → ~27–32 mm**, outward thermal path 0.410 → 0.335 m²K/W. The Gap and L1 do not move. §2 carries the struck row | Principal, GitHub #391; `NP-EMC-CAV-001` §8.2 |

**Governing environmental envelope (all layers):** split into two distinct envelopes in **NP-ENV-001**
— a **survival/warranty (non-degradation)** envelope (**committed target −20/+60 °C**, qualified −30/+70,
TARGETED pending qual per NP-ENV-001 §2.1; the former 60–110 °F / 0–100 % [RH](GLOSSARY.md#rh) was mis-scoped as operating
and is re-designated survival) and
**operating** envelopes that are per-modality → per-module → per-protocol (⊂ survival). The
scalp-contact cap **42 °C** ([IEC 60601](GLOSSARY.md#iec-60601)) governs emitting zones during operation; repeated [NIR](GLOSSARY.md#nir) flux
660–1170 nm at the L0 faces;
handling flex; food contact + cleaning agents; skin oils. Skin-contact elements meet
[ISO 10993-5](GLOSSARY.md#iso-10993-5)/-10; L0 faces cleanable to a food-contact-grade proxy ([21 CFR 177](GLOSSARY.md#21-cfr-177) /
EU 10/2011).

---

## 1. Datum & method

The **innermost (scalp-facing) surface is the fixed datum**, taken directly from the
LiDAR interior scan (np_hex_zm_001 §3.4): median curvature **R_m ≈ 87 mm**
(κ = 0.0115 mm⁻¹), **rim→crown 157 mm**, tileable vault **~1370 cm²**, one adult [SKU](GLOSSARY.md#sku)
**52–62 cm**, ~80-socket parity-alternating lattice. Every outward layer is a radial
offset from this datum.

> **⚠ Replaced in part 2026-12-30 (decision log, same date).** 87 mm is the curvature of the scanned surface and
> stays as a fact of the scan, as does the 157 mm rim to crown; 87 mm is no longer the radius of a module, whose face is
> now flat. The new design has 31 sockets, not ~80 (helmet version 2, after the trial shell). That one size fits
> 52–62 cm is unproven until a trial shell has been worn; the aim is at least 75 % of adults.

**Concavity works in our favor.** Offsetting a concave bowl *outward* **increases**
surface area (~+2 %/mm; verified in np_hex_zm_001 §3.4). So each outward layer is
strictly roomier than the one inside it — the socket layer is necessarily larger than
the scalp datum (as required), and the shell is larger still. Nothing about the stack
depth reduces the socket count.

---

## 2. PHASE 1 — Radial geometry stack-up

Nominal radii, scalp datum → exterior. Tolerances are design-stage targets pending
tooling [DFM](GLOSSARY.md#dfm).

| Station | Element | Radial (mm) | Tol | Note |
|--------:|---------|------------:|-----|------|
| **L0** | Scalp-contact datum (emitting/electrode face plane) | 0.0 | ref | The scan surface itself |
| | Optical window ([PDMS](GLOSSARY.md#pdms) + [SiO₂](GLOSSARY.md#sio₂) interlayer) or electrode pad | 0.5–1.0 | — | Electrode pods travel ±12 mm on springs; nominal flush |
| | **Sacrificial bezel land** (optical modules; proud of face, §5) | +1.0 | ±0.2 | Impact **and** thermal-decoupling function (NP-THERM-BEZEL-001); electrode-pod aperture is bezel-free |
| **L1** | Module seated body depth ([LED](GLOSSARY.md#led)/PCB/driver + 20-pin [FPC](GLOSSARY.md#fpc)) | 12–16 | ±0.3 | Deepest for [T1-C](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) (on-module driver) / T2-D (laser + [TEC](GLOSSARY.md#tec)) **Replaced 2026-12-30 (decision log, same date):** the new module is 14 mm deep in every socket (calculated), and 1170 nm comes from a separate applicator, not a T2-D module. |
| | Inner-bowl socket wall + FPC channel | 2.0–2.5 | ±0.2 | Non-magnetic polymer. **The [fluxgate magnetometer](GLOSSARY.md#fluxgate-magnetometer) bodies sit in this station, per `NP-HEX-ZM-001` §5.3(c)'s fluxgate-siting paragraph, which owns their siting.** That paragraph also records that **no magnetic keep-out envelope is specified**, and that the fit of a 3-axis part in 2.0–2.5 mm is **unverified** because no part is selected (`OI-EMCCAV-11`). **★ `CURV-1` (2026-09-21): the socket SEATING SURFACE and its contact-array datum carry the module's own compromise curvature, `R_m ≈ 87 mm`** — forced by interchangeability (one module curvature ⇒ one socket curvature), and load-bearing: across `REQ-SKT-01`'s ~18 mm array span the sagitta is **0.467 mm against `SH2-DRC-08`'s ≥0.30 mm wipe**. `NP-HEX-ZM-001` §3.1 **`CURV-1` replaced 2026-12-30 (decision log, same date):** the new module and its seat are both flat. |
| | Cluster-clamp + lever features (outer face) | 3.0–4.0 | ±0.3 | One actuator per 7-hex cluster, gap-facing **Replaced 2026-12-30 (decision log, same date):** each module has its own catch, so the new design has no such station. |
| | **L1 subtotal** | **~18–22** | | Module body dominates |
| **Gap** | ~~Inter-bowl clamp travel~~ ~~+ blind-mate boss~~ ~~+ fluxgates~~ — **closed-state lever footprint + labyrinth lip ONLY** | 5–7 **— UNDER REVIEW, and the floor is now much lower** | ±0.5 | Where cluster clamps and the sensor/coil connector live. **⚠ CORRECTED 2026-09-20 by FLUSH-1 (`NP-HEX-ZM-001` §5.4a):** *travel* is **not** an assembled-state requirement — §5.2 reaches the levers *"by unclamping the bowls"*, so the throw is a bowls-OPEN volume. The 5–7 mm was never derived; what sets it is the **closed** lever footprint, the labyrinth lip, the fluxgates, and the boss — and the boss is a **standalone posterior-center feature** (§5.3c), so it constrains the gap **locally**, not across the vault. **Two further contributors have since left this list.** **`BOSS-1`** (principal, 2026-09-20, `NP-HEX-ZM-001` §5.3(c)) projects the blind-mate boss **OUTWARD** as a local emboss, so it no longer sets the Gap; and the **fluxgates were never in it** — they sit in the inner-bowl socket-wall station above, per **`NP-HEX-ZM-001` §5.3(c)**, the owning statement. **Resolved 2026-09-23 (`OI-EMCCAV-11`, GitHub #404):** `completed-decisions.md` §221's *"fluxgates sit there"* was wrong about the body, and the dated correction entry says so. A fluxgate **keep-out**, if EE ever sets one, is a **planform** exclusion. It can cap gap-pad coverage, but it cannot put the fluxgates back on this list, because only a radial obstruction sets the Gap. **The one way they could return:** a selected part that does not fit the 2.0–2.5 mm station and protrudes gap-ward would become a **local** contributor at its sites. **⚠ But a contributor was MISSING from this row all along:** `NP-DRV-SHELL-002` §4.1 puts the **18 cluster controller boards** on L1's **gap-facing** face, and they — not the lever — set the floor. From the package types that document names, the closed-state stack is **2.75–3.45 mm** (`NP-EMC-CAV-001` §8.7), so **what remains is the controller boards, the closed lever footprint and the labyrinth lip.** **At 0.0385 m²K/W per mm this is the largest unclaimed thermal lever in the set** (`NP-EMC-CAV-001` §8.5). Re-derive under `MECH-2` |
| **L2** | ~~Carbon-loaded absorber foam (EMF L4)~~ **— STATION DELETED 2026-09-23** | ~~3.0~~ **0** | ~~±0.5~~ | **`REQ-CAV-04` taken (principal, GitHub #391).** Its justification (*cavity-resonance suppression*) was refuted by `NP-EMC-CAV-001` §6: `REQ-CAV-02` needs 26.2 [dB](GLOSSARY.md#db) over 420 MHz – 3 GHz, this station supplied 0.26 dB, and the wearer's head supplies 49.8 dB. **The 3 mm re-loft of the outer bowl is BINDING with the deletion** — the Pd liner and everything outboard move 3 mm inward together, so this station is **closed, not vacated** (vacated, it would fill with stagnant air, 54 % worse per mm: outward path 0.410 → 0.450; re-lofted, **0.335**). The Gap is unchanged and L1 does not move; the cluster clamp now reacts against rigid Pd/mu-metal/CFRP, and the clamp's tolerance stack drops **±1.30 → ±0.80** (`NP-EMC-CAV-001` §8.3). **Layer number L4 is retired and held — do not renumber the port filters.** Only documented return: `OI-EMCCAV-08` (`MECH-2`) — if the spring plungers cannot cover ±0.80, a thin electrically insulating, non-magnetic ceramic-filled pad (`REQ-CAV-03`) sized by that stack |
| | Palladium-polyester (EMF L3) | 0.1 | — | Tarnish-immune RF liner |
| | Mu-metal 0.2 mm + [PETG](GLOSSARY.md#petg) laminate (EMF L2) | 0.5 | ±0.1 | ELF magnetic |
| **L3** | [CFRP](GLOSSARY.md#cfrp) structural shell + RF outer (EMF L1) | 2.5 | ±0.3 | Structural **and** 30–50 dB RF — one part serves both |
| | **L2+L3 subtotal (outer bowl)** | **~3** (was ~6 with the absorber) | | Coil formers add local thickness only |
| | **TOTAL scalp → exterior** | **~27–32** (was ~30–35 before the 2026-09-23 Layer 4 deletion) | | Crown exterior ≈ 157 + 29 ≈ **186 mm** (was ≈ 189). **One local exception, plus the global re-loft now applied:** the Layer 4 deletion re-lofted the outer bowl **3 mm inward globally** (`NP-EMC-CAV-001` §8.2, taken 2026-09-23), while **`BOSS-1`** embosses it **outward locally at the occiput centreline** by the blind-mate mating depth. Different locations; they do not conflict. The emboss must stay inside the existing Boa-arch / neck-attach volume or it becomes a new exterior feature |

**Key geometric consequences**
- **Two user-separable interfaces, both physical seams — not shield cuts** (np_hex_zm_001
  §5.2): (i) L0↔L1 module swap, reached from the scalp side; (ii) L1↔outer-bowl, reached
  by unclamping the four corner latches to expose the cluster levers on L1's outer face.
- **Edge + distributed inner attachment (answers the "inner attachment points" question).**
  L1 is reinforced against the outer bowl at the **four rim latches** (the "outer edge"
  attachment) *and* at the **cluster-clamp bosses**, which sit in the inter-tile gaps —
  so they add mid-span stiffness to the scalp-facing plane **without costing any module
  coverage**. That is the inner attachment you asked about, made free by the lattice gaps.
  > **⚠ Replaced 2026-12-30 (decision log, same date): `PACK-1` lapses with the clamp bosses.** The new design has
  > no cluster clamps, so there is no boss to place. Its module is a flat 45 mm hexagon, not the median-curved 40 mm
  > one described below. The text below is kept as the record.
  >
  > **★ `PACK-1` (principal direction, 2026-09-21) — the boss takes the PAN-facing INTERNAL
  > vertex of its cluster, on the cluster's mirror axis.** `BOARD-1` (`NP-DRV-SHELL-002` §3.2)
  > puts the cluster controller board at the **perimeter** end of the same seam, so the two want
  > different **radii** on one axis and do not compete: boss at **a = 23.09 mm** from the cluster
  > centre, board at **2a = 46.19 mm**, **one hex edge apart** (`W/√3`, the same 23.09 mm
  > `NP-HEX-ZM-001` §5.4a calls *"one hex edge"*). Both stay on the mirror axis, so **`SYM-1`
  > survives for both without an exception clause**, and **internal** is exactly what *"mid-span
  > stiffness"* above asks for.
  > **23.09 mm is CONSTANT at every cluster, because it is the tile's own edge and the tile is one
  > universal 40 mm mould** (`NP-ART-001` A1; the modules are interchangeable, so the hexagons are
  > identical by construction). Adjacent socket centres are therefore **40 mm apart ON THE SURFACE**
  > everywhere — they cannot be closer without the parts overlapping. *(An earlier revision claimed
  > the lattice compressed to ~13.9 mm at the rim; that was a 3-space **chord** measured across a
  > surface that turns over, not an on-surface distance, and it is withdrawn — `NP-EMC-CAV-001`
  > §8.8 Rev 12.)* What **does** vary is the **inter-tile gap**, which widens where curvature is
  > highest. ~~so this station has more room at crown and rim~~ **❌ WITHDRAWN 2026-09-21** — that
  > rested on treating the module as **flat**, and it is not: §3.1 of `NP-HEX-ZM-001` committed a
  > **median-curved** 40 mm hexagon (`R_m ≈ 87 mm`, 3.1 mm dome), **one compromise curvature chosen
  > to minimise mismatch across all socket positions**. Its residual is **1.04 mm worst case,
  > ~0.25 mm typical**, and §3.1 already absorbs it in *"the PDMS window standoff + a ≤0.8 mm
  > compliant gasket"* — **radially at L0, not as in-plane gap width**. `NP-EMC-CAV-001` §8.8
  > Rev 13.
- **Ear boundary:** the vault stack ends at the lattice's ear cut-out; the ear-cup
  subassembly mounts to the L3 rim there (separate part family, its own seal).
- **[TMS](GLOSSARY.md#tms) window ([T2](GLOSSARY.md#t2)):** the CFRP L3 is broken by a non-conductive CFRP window at the coil
  site (prevents eddy-current field loss); local L2 [mu-metal](GLOSSARY.md#mu-metal) is routed around it.
  > **2026-09-23: "(T2)" means T2 layups only.** `OI-TACSDRV-06` is decided: a [T1](GLOSSARY.md#t1) unit is never
  > converted to T2 (`NP-REG-UPG-001` Rev 2 §7.0, §7.4 (2)). **T1 outer bowls are laid up without the
  > window, so L2 stays continuous, and every T2 bowl carries it, [Pro Entry](GLOSSARY.md#pro-entry) included.** Pro Entry →
  > [Pro Full](GLOSSARY.md#pro-full) therefore never needs a new bowl. This holds only if the window is a **layup choice**.
  > If it turns out to be a **mould feature**, every bowl has the geometry and the question returns to
  > [the principal](GLOSSARY.md#the-principal). That is `OI-UPG-05`, time-boxed to **MECH-1**.

---

## 3. PHASE 2 — Material & process constraints per station

### 3.1 L0 — skull-facing composite (per-module faces + gap seal + plugs/caps)

L0 is **not one part**. It is four cooperating element classes, each with its own
constraint set. The unifying rule: **each module is individually IP-sealed at its
body**; the *face* is impermeable for optical modules and deliberately conductive
(hence locally non-sealed at the electrode) for electrode modules, with the seal moved
to the pod perimeter.

| L0 element | Hard constraints | Candidate materials | Lead recommendation |
|-----------|------------------|---------------------|---------------------|
| **Optical window** (T1-A/C, visual) | >90 % T at 660–1170 nm; impermeable; anti-fouling; withstand NIR flux + 42 °C + thermal cycle; flex; food/clean; [ISO 10993](GLOSSARY.md#iso-10993); scratch | (a) PDMS + 75 nm SiO₂ interlayer + O₂-plasma (specced); (b) hard-coated polycarbonate; (c) COC/COP (Zeonor); (d) optical LSR | **PDMS (specced)** for scalp-contact anti-fouling where conformal contact matters; **COC** for the visual lens (clarity + low water uptake + autoclavable). PC only if cost forces it (NIR-yellowing risk). |
| **Electrode face** (T1-B, T2) | Galvanic skin contact; low, stable half-cell potential; chloride-corrosion resistant; biocompatible; cleanable | Sintered **Ag/AgCl** (dual-rated, specced) with consumable [hydrogel](GLOSSARY.md#hydrogel) tip (T1) / wet gel (T2) | **Sintered Ag/AgCl**, hydrogel tip a consumable (already in model). Seal is at the **pod perimeter gasket**, not the contact. |
| **Inter-socket gap seal** | Block liquid/solid ingress into L1 around every module; compliant to module swap; cleanable; temp-stable; biocompatible | (a) **Per-socket LSR gasket co-molded to the socket rim**; (b) continuous perforated silicone "grommet sheet" | **Per-socket co-molded LSR land** (§4 trade). Matches the per-module swap model; isolates a leak to one socket. |
| **Blanking plug** (empty/add-on sockets) | Same seal + retention as a live module; identifies socket as inactive; cleanable | Overmolded PC core + LSR seal face, opaque | **Overmolded PC/LSR plug** on the identical hex footprint — an empty socket seals exactly like a filled one. **Since 2026-12-09 it also asserts `SEAT#` as a tile does** (a `SEAT#` pad and a `PGND` pad joined through 1 kΩ, at a tile's pad positions; since 2026-12-09 these are a small [PCB](GLOSSARY.md#pcb) insert in the tile's hard-gold plating, overmoulded, the last-to-mate order coming from the socket's spring-pin heights (`NP-HW-HEXTILE-001` §7.3), `NP-DRV-SHELL-002` §6.2), because each cluster's 24 V switch conducts only when every socket reads seated (`NP-DRV-SHELL-002` REQ-SKT-02, `NP-RISK-004` RISK-SHELL-05). |
| **Electrode fouling/hydration cap** | Protect Ag/AgCl when module uninstalled; hold hydration ([WVTR](GLOSSARY.md#wvtr) <0.5 g/m²/day, existing spec); tethered (loss-proof) | Silicone hydration cap (existing part) | **Reuse the existing moisture-barrier silicone hydration cap**, tethered per the loss-prevention design principle. |

### 3.2 L1 — socket layer / inner bowl (structural module carrier)

| Constraint | Requirement | Why |
|-----------|-------------|-----|
| Dimensional stability | Hold ~80 sockets to [10-20](GLOSSARY.md#10-20-system) registration tolerance across 60–110 °F | [REG-1](GLOSSARY.md#reg-1); ±12 mm pod travel gives margin but the bowl may not creep |
| Stiffness | React head-contact + [Boa](GLOSSARY.md#boa) fit loads; carry cluster clamps + 4 latches | It is the structural backbone of the serviceable assembly |
| **Non-magnetic / low-eddy** | No ferromagnetic or high-conductivity bulk | **Fluxgate magnetometers mount on L1** (np_hex_zm_001 §5.3c); a conductive/ferrous bowl would corrupt [active cancellation](GLOSSARY.md#helmholtz-cancellation) |
| Heat egress | Conduct module heat outward toward the outer bowl / vents | 42 °C scalp cap; ~17–20 W standard over ~1000 cm² ≈ 0.02 W/cm² (modest); peaks 45–74 W are short-duty, supercap-buffered |
| Not skin-contact | Biocompatibility not required (modules are the contact) | Simplifies material choice |

**Candidates:** (a) **PA66-GF30** — stiff, cheap, ~120 °C service, complex-moldable;
(b) **glass-filled [PBT](GLOSSARY.md#pbt)** — best dimensional stability + chemical resistance, slight cost
premium; (c) [PC-ABS](GLOSSARY.md#pcabs) — tough but lower stiffness/heat; (d) CFRP — **rejected here**
(conductive → fluxgate interference; wrong bowl; unnecessary inside the Faraday envelope;
cost). **Lead: glass-filled PBT** for socket-registration stability, **PA66-GF30** as the
cost-down fallback. Add **boron-nitride-filled thermally-conductive polymer bosses** at
module heat pickups + molded vent paths for the peak-power configs.

### 3.3 L2 + L3 — outer bowl (EMF stack + structural shell, bonded)

| Constraint | Requirement | Why |
|-----------|-------------|-----|
| Structure + impact | Primary stiffness, drop/impact protection, mounts ear cups + Boa + latches | It is the "never-opened" body |
| RF/ELF envelope | Unbroken 4-layer stack (L1–L3 on its inner face, L5 at the ports; L4 deleted 2026-09-23); 35–45 dB ELF, 40–60 dB RF combined | np_hex_zm_001 §5.1; mu-metal continuity depends on staying one bowl |
| No rust / lifetime shielding | Corrosion-immune inner liner | **Pd-polyester** chosen over silver for tarnish immunity (permanent-shielding claim) |
| Thermal shock / dissipate | Sink module + coil heat to ambient without cracking | 0–100 % RH, 60–110 °F |
| TMS window (T2) | Non-conductive CFRP patch at coil site | Prevents eddy-current field loss |

**Candidates for the structural + RF-outer role:** (a) **CFRP (specced)** — stiff, light,
30–50 dB RF (doubles as EMF L1), needs the non-conductive TMS window; (b) glass-filled
nylon + full reliance on the metal EMF layers for RF — cheaper, heavier; (c) aluminum —
excellent RF/heat but heavy, eddy issues, cost. **Lead: CFRP as specced** — the permanent
shielding claim and weight budget depend on it; the metal EMF liners (mu-metal, Pd-polyester)
laminate to its inner face. (Absorber foam inboard of those was deleted 2026-09-23, `REQ-CAV-04`; the bowl is re-lofted 3 mm inward in its place.)

---

## 4. PHASE 3 — Key structural elements

Complete inventory of load-bearing features across the stack (▲ = new/refined by this brief):

**Sealing & face plane (L0)**
- ▲ Per-socket co-molded LSR gasket land (environmental seal + sacrificial contact land)
- ▲ Sacrificial bezel standing +0.6 mm proud of each face (impact takes the bezel, not the window/electrode — *your "let the cheaper part take the hit," realized without a shield*)
- ▲ Blanking plugs (empty/add-on sockets) on the module footprint
- ▲ Tethered electrode hydration/fouling caps
- Module retention + asymmetric orientation key (one mount orientation)

**Serviceable core (L1 inner bowl)**
- ~80 keyed socket bodies on the parity-alternating lattice
- Cluster-clamp actuators, one per 7-hex "flower" (~4–12 clusters) on the outer face
- Spring-decoupled electrode pods (80–120 g, ±12 mm, [Shore](GLOSSARY.md#shore-hardness) 30A)
- FPC addressing channels + per-socket power
- Fluxgate magnetometer mounts

**Clamp / seam (L1 ↔ outer bowl)**
- Four rim layer-latches (AL/AR/PL/PR) — symmetric four-corner clamp
- BeCu hard-gold spring fingers at each latch (shield-to-ground bond, ≤50 mΩ)
- Posterior-center blind-mate sensor/coil boss (not a latch)
- Labyrinth rim lip (≤2.5 mm residual slot at 6 GHz) + conductive elastomer bead

**Outer bowl (L2+L3)**
- CFRP structural shell + laminated mu-metal / Pd-polyester (absorber foam deleted 2026-09-23, `REQ-CAV-04`)
- [Helmholtz coil](GLOSSARY.md#helmholtz-coil) formers (fixed geometry — calibration depends on it)
- Non-conductive CFRP TMS window (T2)
- Ear-cup rim mount interface (separate subassembly)

**Fit system (spans L1/L3)**
- Boa occipital dial + PTFE-lined arch (10 cm, 0.5 mm/click, 50 k cycle)
- 5-position forehead bridge (5 mm steps)
- Snap-on temporal stability wings

(Supercapacitor buffering lives in the control **hub**, not the helmet — noted so the
helmet thermal/mass budget excludes it.)

---

## 5. Impact strategy without a shield (design resolution)

With no continuous shield, the module faces are the innermost surface — but they are
**recessed inside a concave bowl**, so on a flat set-down the **L3 rim** contacts first
and the faces never touch the surface. For point impacts *into* the bowl, the
**sacrificial bezel land (+1.0 mm on optical modules)** bridges a flat intruding object
across module boundaries so pressure lands on the cheap, replaceable gasket/bezel rather
than the optical window or electrode. This preserves your stated preference — protect the
more expensive modules, let the cheap part take damage — **without** reintroducing a shield
that would block electrode current. Modules therefore normally make **no structural
contact** with anything inboard; rigidity comes from L1 + the rim/cluster attachment to L3.

**The bezel is dual-purpose (NP-THERM-BEZEL-001).** The same standoff that protects the
window also **thermally decouples the scalp from the module face**, which is what lets a
module run its junction to the 62 °C throttle for dose while the scalp stays ≤ 42 °C. The
value was raised 0.6 → **1.0 mm** on that analysis (negligible optical/EEG cost, ~1.5 K
easier face-cooling target). The **electrode-pod aperture is bezel-free** — electrode
modules contact skin (s = 0), which is harmless because they are the low-power module type.

---

## 6. PHASE 4 — MTBF vs. cost comparison

> **FMEA-RECON done (2026-07-21) — see NP-FMEA-GEOM-001.** Reconciling these estimates against the
> repo showed NP-FMEA-001 is **software-only** ([SW-01](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04) firmware) and hardware failure modes live in
> NP-RISK-001, which had **no layer-stack entries** — so there was nothing to merge into. (That register was superseded 2026-08-11; layer-stack entries now belong in NP-RISK-004.) The
> mechanical failure modes are now expressed in the NP-RM-001 S×P risk framework in
> `docs/np_fmea_geom_001.md`, cross-referenced to existing RISK IDs and software backstops. Two
> results feed back here: (1) a **new un-interlocked failure mode** — fan/vent degradation can push
> heat scalp-ward while the junction [NTC](GLOSSARY.md#ntc) still reads safe (FMEA-G07-01, ties THERM-1 to a safety gap,
> OI-GEOM-FMEA-01); (2) **G06-01 = RISK-20** (CFRP slot-rim Ra, already OPEN/BLOCKING). The tables
> below are retained for the **material trade rationale**; the authoritative risk view is the [FMEA](GLOSSARY.md#fmea) doc.

[MTBF](GLOSSARY.md#mtbf) figures below are **design-stage estimates** (dominant-failure-mode reasoning, order-of-
magnitude); real MTBF/L10 numbers come from the reliability tests named in NP-FMEA-GEOM-001's
"MTBF source" column, not from assertion. Cost is relative ($ lowest → $$$ highest), anchored to the
existing [BOM](GLOSSARY.md#bom) tables where possible.

### 6.1 L0 optical window

| Option | Dominant failure mode | MTBF driver (est.) | Cost | Verdict |
|--------|----------------------|--------------------|------|---------|
| PDMS + SiO₂ interlayer (specced) | Bond peel under thermal cycling; surface scratch | Peel life gated by the 200-cycle [IEC 60068-2-14](GLOSSARY.md#iec-60068-2-14) qual (BLOCKING); anti-fouling extends clean interval | $$ (plasma+sputter process) | **Lead for scalp contact.** Conformal + anti-fouling; qual is the gate. |
| Hard-coated PC | NIR yellowing (years); coat craze | ~years to optical drift; [UV](GLOSSARY.md#uv)/NIR dose dependent | $ | Cost-down only; monitor NIR aging. |
| COC/COP | Brittle crack on point impact | High if bezel-protected (§5) | $$$ | **Lead for the visual lens** (clarity, low water uptake). |

### 6.2 L0 gap seal — per-socket gasket vs. grommet sheet

| Option | Failure mode | System MTBF driver | Cost | Verdict |
|--------|-------------|--------------------|------|---------|
| **Per-socket co-molded LSR land** | Local gasket set/tear at one socket | ~80 seals, but failures **isolated + locally replaceable**; MTBF = per-seal life (high for LSR) | $$ (80 small features, co-molded) | **Recommended.** Matches the per-module swap model; one bad seal ≠ whole-helmet service. |
| Continuous grommet sheet | Tear anywhere; swap-cycle stress concentrates | Fewer install interfaces (higher assembly MTBF) but **any** tear = whole-sheet replacement; every module swap flexes the sheet | $ (one molding) | Rejected. Fewer leak paths, but monolithic replacement fights the modular architecture. |

### 6.3 L1 socket layer material

| Option | Failure mode | MTBF driver | Cost | Verdict |
|--------|-------------|-------------|------|---------|
| **Glass-filled PBT** | Socket-alignment creep over thermal cycles | Low creep → best registration hold | $$ | **Lead.** Stability protects REG-1. |
| PA66-GF30 | Moisture uptake dimensional shift; creep | Moderate (needs conditioning) | $ | Cost-down fallback. |
| PC-ABS | Heat-soften / stiffness loss | Higher drift near 43 °C ambient + module heat | $ | Rejected on stability. |
| CFRP | (n/a — fluxgate interference) | — | $$$ | Rejected (conductive, wrong bowl). |

### 6.4 L1 clamps / latches

| Option | Failure mode | MTBF driver | Cost | Verdict |
|--------|-------------|-------------|------|---------|
| **Cluster clamps (4–12) + 4 rim latches** | Spring/detent fatigue; BeCu finger fretting | **4–10× fewer** moving parts than per-module levers (np_hex_zm_001 §5.4a); hard-gold plating arrests fretting on the ≤50 mΩ bond | $$ | **Recommended** — fewest failure points for the swap function. |
| Per-module levers (30–42) | Same, ×30–42 | 30–42 spring+pin+detent sets = 30–42 failure points | $$$ | Rejected (part count, interference). |

### 6.5 Outer bowl (L2+L3)

| Option | Failure mode | MTBF driver | Cost | Verdict |
|--------|-------------|-------------|------|---------|
| **CFRP + mu-metal + Pd-polyester + foam (specced)** | Impact delamination (rare); liner corrosion | Pd-polyester **tarnish-immune for device life** (permanent-shielding claim); mu-metal PETG-encapsulated | $$$ | **Lead.** Shielding claim + weight depend on it. |
| Glass-nylon + metal shield | Lower stiffness; RF wholly on metal layers | Adequate but heavier; RF margin thinner if a metal layer degrades | $$ | Cost-down only; weakens the permanent-shielding claim. |

### 6.6 Roll-up recommendation

Lead stack: **PDMS/COC L0 windows · sintered Ag/AgCl electrodes with tethered caps ·
per-socket co-molded LSR seals + PC/LSR blanking plugs · glass-filled PBT socket layer ·
cluster clamps + hard-gold BeCu bonds · CFRP outer bowl with the specced 4-layer stack** (Layer 4 absorber deleted 2026-09-23).
This maximizes serviceability MTBF (failures isolated to swappable parts), holds REG-1
registration, and preserves the permanent-shielding and non-magnetic-inner-bowl invariants,
at a mechanical BOM consistent with the [Home Standard](GLOSSARY.md#home-standard) $405 target (the CFRP outer bowl is
the single biggest mechanical line; everything inboard is low-cost polymer + LSR).

---

## 7. Constraints traceability (your requirements → where met)

| Requirement | Met by |
|-------------|--------|
| Impermeable to liquids/solids, permeable to signals | Per-module IP seal (§3.1); optical windows pass 660–1170 nm; electrodes pass current via galvanic contact; pod-perimeter gasket seals around the conductive contact |
| Withstand module radiation, thermal cycles/gradients, flex, food/clean | PDMS 200-cycle qual (§6.1), COC/Ag-AgCl chemical resistance, ISO 10993 + food-contact-grade cleanability (§0) |
| Strength from material + shape + edge/inner attachment to shell | Concave shell stiffness (§1); rim latches (edge) + cluster bosses (inner, gap-sited) (§2) |
| Three parts firm together, comfortable, damage-resistant on head | Four-corner clamp + labyrinth seal (§4); ~27–32 mm protective stack; recessed faces + bezel (§5) |
| Modules may support rigidity, but shield damage over module damage | No shield; modules make no inboard contact; sacrificial bezel takes the hit (§5) |
| Heat dissipation, thermal shock, no rust/crack, ≤110 °F under helmet | 42 °C scalp cap governs (< 110 °F); BN-filled thermal bosses + vents (§3.2); Pd-polyester non-corroding; CFRP/PBT thermal-shock tolerant |
| Add-on modules: attachment + power, sockets plugged when unused | Universal hex socket + power (np_hex_zm_001); blanking plugs + tethered caps (§3.1) |

---

## 8. Open items / gates

- **REG-1** — 10-20 registration must be fixed against shell [CAD](GLOSSARY.md#cad) before socket positions
  (hence L1 tooling) lock. Inherited from np_hex_zm_001.
- **PDMS-QUAL** — 200-cycle IEC 60068-2-14 thermal-cycle qualification of the PDMS–PI bond
  is BLOCKING for the L0 optical window (CLAUDE.md §3 [PBM](GLOSSARY.md#pbm)).
- **SEAL-1** — validate the per-socket LSR land against a full ingress test (IPX-class TBD)
  with modules seated, swapped, and blank-plugged.
- **THERM-1** — *re-specified by NP-THERM-BEZEL-001.* Criterion is now a **module-face-temperature
  ceiling** (~44 °C at 0.6 mm bezel, ~45.5 °C at 1.0 mm) that the **forced-convection** outward path
  (fan + vents + BN bosses) must hold at T1-peak (45–50 W) and T2-peak (70–74 W), treating the scalp
  as near-adiabatic; the junction may run to its 62 °C throttle independently. **THERM-1a first-pass
  analysis DONE (NP-THERM-CFD-R1-001, 1D + rough FD): Path A REJECTED, Path B1 (scalp-facing NTC at PD2)
  selected, provisional SR-FAN-03/04 constants published (NP-REQ-FANHEALTH-001 §4a).** Sub-gates:
  THERM-1a — first-pass done; **verification-grade 2D-axisymmetric [CFD](GLOSSARY.md#cfd) (NP-THERM-CFD-001 §9 step 2)
  remains OPEN**; THERM-1b (scalp-phantom fan-stall bench) and THERM-1c (perfusion assumption) remain
  OPEN. Base thermal design: **BN-boss conductive export to an external heatsink adopted** (keeps the
  junction throttle-free at full flux without ventilating the shielded interior; NP-THERM-CFD-R1-001 §5).
- **BEZEL-1** — *resolved by NP-THERM-BEZEL-001 (PASS with spec change).* Bezel does not degrade PBM
  dose (<1 % geometric, no added Fresnel, closed-loop metered) or [EEG](GLOSSARY.md#eeg) contact (5–8 % of pod travel).
  Value set to **1.0 mm** on optical modules, electrode-pod aperture bezel-free. Remaining physical
  checks BEZEL-1a (comfort/fit 0.6 vs 1.0 mm) and BEZEL-1b (pod seating with offset) are OPEN.
- **FMEA-RECON** — *done (NP-FMEA-GEOM-001).* Mechanical failure modes re-expressed in the NP-RM-001
  S×P framework; cross-referenced to RISK-14/15/20 + software backstops (FMEA-M04/M06). Surfaced the
  new thermal-path gap (FMEA-G07-01 / OI-GEOM-FMEA-01) and confirmed G06-01 = RISK-20 (OPEN/BLOCKING).
  Remaining: author these into NP-RISK-004 (OI-GEOM-FMEA-02; NP-RISK-001 superseded) and fill MTBF numbers as
  reliability tests complete (OI-GEOM-FMEA-03).

## 9. Cross-references

np_hex_zm_001 (§3.4 geometry, §4a module taxonomy, §5 two-bowl shell + EMF seam) ·
CLAUDE.md §4.2 (interlocks), §4.3 (EMF stack), §4.5 (power/heat) · np_opt_psf_001
(optical resolution floor) · **np_therm_bezel_001 (THERM-1/BEZEL-1 coupling)** ·
**np_fmea_geom_001 (layer-stack hardware FMEA)** · np_fmea_001 (SW-01 software FMEA) ·
np_rm_001 / np_risk_002 (risk file index; NP-RISK-004 holds the shell/hub entries — NP-RISK-001 superseded) · np_hw_hub_001 (hub thermal/power).

---

## Revision history

*This document had no revision table before Rev 2. Earlier in-place edits (FLUSH-1, `BOSS-1`, `CURV-1`, `PACK-1`, the 2026-09-23 Layer 4 deletion) are dated inline and recorded in `NP-EMC-CAV-001` §11 and `docs/status/completed-decisions.md`.*

| Rev | Date | Author | Change |
|---|---|---|---|
| 2 | 2026-09-23 | NeurOne Systems Engineering | **`OI-EMCCAV-11` (GitHub #404).** In §2, the socket-wall row now cites `NP-HEX-ZM-001` §5.3(c) as the owner of fluxgate siting, instead of asserting it locally. The Gap row records the resolution: the fluxgate body is inboard of the Gap. §221's reason was wrong, and a dated entry in `completed-decisions.md` corrects it. No keep-out envelope is specified, and a keep-out would be planform, not radial. **The Gap's contributor list is unchanged**, because it already excluded the fluxgates. What it now carries is the one condition that could bring them back: an unverified part fit. No dimension changed. |
| 1 | 2026-07-21 | NeurOne Mechanical Engineering | Initial release (Rev A). |

---

*Rev A is the first physical-requirements derivation of the layer stack. It formalizes,
rather than replaces, the committed two-nested-bowl architecture, and adds the per-module
L0 sealing model mandated by the 2026-07-21 principal decision to abandon the single inner
shield. Nothing here is locked until REG-1, PDMS-QUAL, and FMEA-RECON close.*
