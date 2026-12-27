# D: Mechanical review notes (helmet shell, fit system, hub enclosure, goggles)

Read-only extraction for the CAD sessions. Every source was read at commit `b24d0dc0c`.
`docs/` wins over `cad/CAD_PARTS_LIST.md`, which is derived.

**How to read this file**

- Each entry carries its document and section. "**Inference**" marks anything the sources do not state.
- "not specified" means no source gives a value.
- "Outer bowl" and "inner bowl" are used, never "L0" or "L1" (see C-01 in §7: that label has three meanings).
- EMF layer numbers are never renumbered. EMF L4 (absorber foam) is deleted; L5 stays L5.
- Shielding dB figures are design targets. `EMF-1` has never run.
- No cost figures are given here.

## 1. Mechanical parts

### 1.1 Outer bowl features (`NP-ART-001` A6), from `NP-TOOL-SHELL-002` Rev 11 (DRAFT)

"It invents no geometry… **Shell tooling cannot be released from this revision.**" (`NP-TOOL-SHELL-002` header)

| Feature | What | Qty | State | Cite |
|---|---|---|---|---|
| S2-F01 | Wing anchor boss (temple) | 2 | PROVISIONAL; dimensions given except location (`OI-TSHELL2-09`); INACTIVE (`OI-TSHELL2-08`) | `NP-TOOL-SHELL-002` §3, §3.1 |
| S2-F02 | Outer-bowl loft, moved 3 mm inward | 1 | SPECIFIED as a loft rule only | §3, §3.2 |
| S2-F03 | Rim latches AL, AR, PL, PR with hard-gold BeCu ground-bond fingers | 4 | REQUIREMENTS ONLY, waits on `MECH-1` | §3, §5.1 |
| S2-F04 | Layer-closed Hall/contact sensor at each latch | 4 | REQUIREMENTS ONLY, no electrical owner (`OI-TSHELL2-02`) | §3, §5.2 |
| S2-F05 | Posterior-centre blind-mate boss, local outward emboss | 1 | REQUIREMENTS ONLY (`BOSS-1`) | §3 |
| S2-F06 | Labyrinth rim lip (≥ 2× overlap) and conductive elastomer bead groove | 1 | REQUIREMENTS ONLY (`EMF-3`) | §3 |
| S2-F07 | Helmholtz coil formers | not specified in §3 | REQUIREMENTS ONLY; position is fixed once set, because calibration depends on it | §3 |
| S2-F08 | Non-conductive CFRP TMS window, T2 layups only | not specified in §3 | GATED on `OI-UPG-05` | §3 |

### 1.2 Inner bowl features (`NP-ART-001` A5)

| Feature | What | State | Cite |
|---|---|---|---|
| S2-F09 | Carrier seats: socket bodies, cluster-clamp bosses (`PACK-1`), controller-board seats (`BOARD-1`), fluxgate station | REQUIREMENTS ONLY | `NP-TOOL-SHELL-002` §3 |

`NP-TOOL-SHELL-002` covers only the carrier moulding: latch halves, carrier side of the boss, lip mating face, seats. Laminating the rigid-flex into the carrier belongs to `NP-DRV-SHELL-002` (`NP-TOOL-SHELL-002` §1.2).

### 1.3 Who governs what (`NP-TOOL-SHELL-002` §1.2, §1.3)

| Part | Governing document |
|---|---|
| Outer bowl A6, inner bowl A5, wing anchor boss | `NP-TOOL-SHELL-002` (DRAFT) |
| Hub enclosure and port covers | `NP-TOOL-HUB-001` (BASELINED) |
| Lens rim and goggle arm A10 | `NP-TOOL-LENS-001` (`docs/np_tool_lens_001.docx`); shade body tooling is "a separate" spec that is not named (`NP-TOOL-LENS-001` §3.2) |
| Hex-tile shell | `NP-TOOL-HEXTILE-001` |
| Socket bodies and contact array A3 (20 contacts; the register still says 19, C-10) | none yet; blocked on `OI-SHELL2-03(b)`, and `OI-MMSOCK-12` requires the 19 → 20 contact change before socket tooling |
| Cluster clamp plate and over-centre actuator A7 | none yet; `MECH-2` |
| Temporal stability wing A27 | none: "no geometry and no specification" (`OI-TSHELL2-03`, `NP-TOOL-SHELL-002` §3.1) |
| Blanking plug A26 | `NP-HELMET-GEOM-001` §3.1, §4 |
| Tethered covers A22, hard case A23 | `NP-ART-001` rows A22, A23 |
| Fit frame A24 (forehead bridge, Boa assembly) | none: "`NP-HELMET-GEOM-001` states requirements, not a part"; Boa reel and lace are purchased (`NP-ART-001` A24) |
| Audio cup A11 | `NP-HW-AUDIO-001`: requirements-grade, no dimensioned geometry (`NP-ART-001` A11) |
| Exterior heat spreader | `NP-THERM-SINK-001` `SPEC-SINK-04` states the requirement; no artifact row and no tooling document |

### 1.4 Features removed from the shell

| Retired | Where it went | Cite |
|---|---|---|
| F-01 zone-slot anchor posts ×5 | Not carried. Empty sockets take a blanking plug held by the cluster clamp and socket key; posts would sit on the clamp-boss and seal lands | `NP-TOOL-SHELL-002` §2, §4.1, §4.2 |
| F-02 hub port cover posts ×3 | `NP-TOOL-HUB-001` F-02 | §2 |
| F-03 EEG cable channel 8 × 5 mm | Not carried; re-derive only if `OI-EEGNET-01` goes to the geodesic strut net | §2 |

### 1.5 Part inventory (ID, quantity, material, process, make or buy)

IDs in brackets are the parts list's own mnemonics. The sources almost never state make or buy: where only this review says it, it is marked *(inf.)*.

**Shell**

| Part | Qty | Material | Process | Make/buy | Cite |
|---|---|---|---|---|---|
| Outer bowl A6 (SHELL-OUTER) | 1, bonded, service-only | CFRP 2.5 mm; mu-metal 0.2 mm in PETG laminate; palladium-polyester 0.1 mm on the inner face | Layup and lamination; process not specified | Make *(inf.)* | `NP-HELMET-GEOM-001` §2, §3.3 |
| Inner bowl A5 (SHELL-INNER) | 1 | Glass-filled PBT lead; PA66-GF30 fallback; CFRP and PC-ABS rejected; non-magnetic. "Lead recommendation", not a specification | Moulded carrier with rigid-flex laminated in: a new supplier category (`OI-SHELL2-04`) | Make *(inf.)* | `NP-HELMET-GEOM-001` §3.2; `NP-DRV-SHELL-002` §10.2; `NP-TOOL-SHELL-002` §6 |
| Exterior heat spreader | 1, over the dome | Pyrolytic graphite film ≥ 100 µm + dielectric overwrap | Laminated to the outer bowl's **exterior** | not specified | `NP-THERM-SINK-001` §7, `OI-SINK-01` (BLOCKING) |
| Thermal bosses | one per module pickup; count not specified | BN-filled polymer (`NP-HELMET-GEOM-001` §3.2) or copper, r 4 mm (as analysed): see C-11 | not specified | not specified | `NP-THERM-SINK-001` `OI-SINK-08` |
| Gap pads (candidate) | one per tile, on its boss | Ceramic-filled silicone, insulating and non-magnetic | not specified | not specified | `NP-THERM-COOL-001` §6.9.1, `OI-THCOOL-15` |
| Hex socket | ~80, one repeated feature | as inner bowl *(inf.)* | Moulded in | part of A5 | `NP-HELMET-GEOM-001` §1, §4 |
| Cluster clamp A7 | 18 | not specified | not specified | not specified | `NP-HEX-ZM-001` §5.4a |
| Controller board A4 | 18, one universal capacity-8 SKU | 4-layer rigid-flex, 0.80 ±0.08 mm | Laminated into A5 | see `C-controller-shell-wiring.md` | `NP-DRV-SHELL-002` §3.2 (`PCB-1`) |
| PAN A25 | 1 | PCB | not specified | not specified | `NP-ART-001` A25; `NP-DRV-SHELL-002` §4.2 |
| Rim latch AL, AR, PL, PR | 4 | not specified; fingers hard-gold BeCu | not specified | not specified | `NP-HEX-ZM-001` §5.4; `NP-TOOL-SHELL-002` §5.1 |
| Rim bead | 1 continuous, tethered service part | Conductive elastomer | not specified | not specified | `NP-HEX-ZM-001` §5.3(a); `NP-TOOL-SHELL-002` §5.4 |
| Blanking plug A26 | up to ~80 | Overmoulded PC core + LSR seal face, opaque; PCB insert, hard-gold pads, 1 kΩ from `SEAT#` to `PGND` | Overmould, own mould | Make *(inf.)* | `NP-HELMET-GEOM-001` §3.1; `NP-ART-001` A26 |
| Helmholtz formers | 3 orthogonal pairs | not specified | Built into the outer bowl | not specified | `NP-HEX-ZM-001` §5.3.1 |
| Fluxgates | not specified | Non-magnetic mount | On the inner bowl | Buy *(inf.)*; no part selected | `NP-HEX-ZM-001` §5.3(c); `OI-EMCCAV-11` |

**Fit system**

| Part | Qty | Material | Cite |
|---|---|---|---|
| Boa dial, lace, PTFE-lined channel | 1; spare cable and hook tool in the box | PTFE liner; the rest not specified. Reel and lace bought | `hardware-detail.md` §4.4; `NP-ART-001` A24 |
| Forehead bridge, 5-position | 1 | not specified | `hardware-detail.md` §4.4 |
| Temporal stability wing A27 | 2, snap-on, own mould | not specified beyond the boss's PC/ABS | `NP-ART-001` A27 |
| Wing anchor boss S2-F01 | 2 | PC/ABS UL94-V0, notched Charpy ≥ 45 kJ/m², HDT ≥ 90 °C | `NP-TOOL-SHELL-002` §6 |
| Electrode pod, spring-decoupled | 8–9 T1, ~19 T2 scalp | Silicone Shore 30A | `hardware-detail.md` §4.4; `cad/CAD_PARTS_LIST.md` §B |

**Hub enclosure A8** (all moulded features come from one housing mould, no separate tool: `NP-TOOL-HUB-001` §6)

| Part | Qty | Material | Make/buy | Cite |
|---|---|---|---|---|
| Housing with dock, posts, channel, door recess | 1 | CFRP-filled polymer, grade not specified | Make | `NP-TOOL-HUB-001` §3, §6 |
| Fan door | 1 | As housing | Make | §3 F-04 |
| Quarter-turn captive fastener | 2 | Catalogue line (Southco-equivalent) | Buy | §3 F-04, §6 |
| Probe-tip insert pad | 2 | Silicone Shore 30–40A, co-moulded or bonded with 3M 9088 | not specified | §3 F-01 |
| Port cover with tether A22 | 2 named; count open (`OI-HTOOL-08`) | Silicone Shore 40–50A | not specified | §3 F-02 |
| Channel liner | 1 | PTFE, same supplier and process as the shell | not specified | §3 F-03; `NP-FAI-HUB-001` FAI-HUB-08 |
| Fan, heatsink | not specified | not specified | not specified | `OI-HTOOL-04` |
| Hub air filter, snap-out | 1 *(inf.)* | 30-micron foam | not specified | `durability-maintenance.md` §7.2; **absent from `NP-TOOL-HUB-001`** |

**Goggles A10** (`NP-TOOL-LENS-001` Rev B, "Pre-Tooling Draft"; all 20 checklist items open)

| Part | Qty | Material | Process | Cite |
|---|---|---|---|---|
| Lens rim | one per lens; one mould for standard and EC | PA12 30 % GF, or CFRP shell with PA12 GF insert; CTE ≤ 40 ppm/°C, Tg ≥ 90 °C, impact ≥ 60 kJ/m² | Groove moulded or machined | §3.1, §3.3, §4 |
| Goggle arm | 2; one mould for standard and EC | Same family as the rim; twist ≤ 0.5° under 5 N lateral | Moulded | §3.3, §4 |
| Magnet, N42 disc | 6 per rim, 12 per headset; the shade carries a mating set | NdFeB, Ni-Cu-Ni | Buy; bonded at ≥ 5 MPa | §3.2 |
| EC contact pad / spring pin | 2 per rim / 2 per arm, EC only | Hard gold ≥ 0.5 µm over nickel ≥ 2 µm / BeCu pogo | Fitted at assembly; pin press-fit | §3.3 |
| Lens | 2 | PC ≥ 380 µm; outer AgNW + 3–5 µm hard coat; inner PDMS 50–100 µm over 75 nm SiO₂; EC lens adds film and an inner hard coat | Coated stack | §3.4–§3.6 |
| Shade S1 / S2 / S3 carrier | 1 in the box / accessory / accessory | Opaque PC+ABS / tinted PC / PC or PA12 | Moulded, own tooling | §4; `modality-stack.md` §3 item 8 |
| Lens-rim guard A22 | 1 per lens | TPU Shore 85A, < 15 g | "a separate tool", no specification | §3.7, §4 |
| Guard lanyard | 1 per arm | 1.5 mm braided polyester, Ø 3 mm snap ring | Buy | §3.7 |

The fit-over goggle (worn over glasses) is a "DEFERRED CONCEPT": it needs no boss, socket or reserved volume (`NP-HW-FITOVER-001` Rev 5 header, §6.3). Do not model it.

**Do not draw** (retired): zone-slot anchor posts, shell port-cover posts, the 8 × 5 mm EEG channel (§1.4 above); braille, numerals and tactile dots on the shell (`cad/CAD_PARTS_LIST.md` §A note, `NP-HFE-002`).

## 2. Dimensions and tolerances

### 2.1 Wing anchor boss S2-F01 (`NP-TOOL-SHELL-002` §3.1)

| Item | Value |
|---|---|
| Region | Temple over the temporal fossa: in front of the ear, above the zygomatic arch, below the inner bowl's tile edge. Not the mastoid or neck muscles. Clear of the temple status LEDs (`DI-USE-03`, readable at ≥ 3 m), goggle arm and audio cup footprint. Exact location open (`OI-TSHELL2-09`) |
| Receiver envelope | 34 × 34 × 5 mm proud; opening Ø 30 mm |
| Snap detent | 0.5 mm undercut bead at 3 mm depth, 360° |
| Release force | 3–6 N axial |
| Unused state | Flush to 0.5 mm below the surface; entry radii ≥ 1.5 mm |
| Connector pocket | 10 × 6 × 4 mm at 6 o'clock, ≥ 1.5 mm clearance |
| Load | 15 N axial and 10 N lateral; FEA or hand calculation before first cut (`OI-TSHELL2-06`) |
| Material | PC/ABS or ABS, 0.5 mm Shore 30A silicone overmould |
| Ingress | IPX4, with tethered dust cover |
| Tether anchor boss | Ø 4.0 × 3.5 mm; through-slot 2.0 mm wide × 2.5 mm deep; base radius ≥ 1.0 mm; draft ≥ 1.5°; tether Shore 30A, 2.0 mm section; location open (`OI-TSHELL2-07`) |
| Interior draft | ≥ 1° |
| Actuator envelope to check | Shortlisted voice-coil actuators are 14–20 mm across and 27–35 mm on the moving axis; `MECH-1` checks clearance beside the goggle arm |

### 2.2 Outer-bowl loft S2-F02 (`NP-TOOL-SHELL-002` §3.2)

- Loft moves 3 mm inward. This is binding with the EMF L4 deletion (`REQ-CAV-04`).
- Outer-bowl subtotal is about 3 mm. Total stack, scalp to exterior, is 27–32 mm.
- Inner surface is the palladium liner over mu-metal and PETG onto CFRP. There is no absorber ply or bonding step.
- The inter-bowl gap is unchanged and the inner bowl does not move.
- Exception: `BOSS-1` embosses outward at the occiput centreline.

### 2.3 Wing boss tolerances (`NP-TOOL-SHELL-002` §7)

| Dimension | Nominal | Tolerance |
|---|---|---|
| Receiver diameter | 30 mm | ±0.3 |
| External envelope | 34 × 34 × 5 mm | ±0.5 |
| Detent undercut / depth | 0.5 mm / 3 mm | +0.0 −0.1 / ±0.3 |
| Connector pocket | 10 × 6 × 4 mm | +0.5 −0.0 |
| Silicone overmould | 0.5 mm | ±0.1 |
| Tether boss Ø 4.0 × 3.5 mm | | ±0.2 dia., +0.3 −0.0 height |
| Tether slot 2.0 × 2.5 mm | | +0.1 −0.0 width, ±0.2 depth |
| Tether base radius | ≥ 1.0 mm | minimum |

These are **the only toleranced dimensions `NP-TOOL-SHELL-002` contains**. Rows for S2-F03 to S2-F08 "are added when `MECH-1` delivers, and not before" (§7). Datum: not specified. Entry-surface finish Ra ≤ 3.2 µm (§9, FAI-TW-02).

### 2.4 Shell datum, lattice and clusters

| Item | Value | Cite |
|---|---|---|
| Datum | Interior scan surface; every layer is a radial offset outward | `NP-HELMET-GEOM-001` §0, §1 |
| Frame | +x forward, +y right, +z down; origin at the rim-plane centre as stated (but see §6.4) | `np_helmet_surface.json` `_frameNote`; `np_socket_map_v1.json` `coordinateFrame` |
| Tile | Regular hexagon, 40 mm across flats, edge 23.09 mm, area 13.8564 cm² | `NP-HELMET-GEOM-001` §2; `np_socket_map_v1.json` |
| Pitch | Centres 40 mm apart on the surface; row pitch 34.64 mm | `NP-HELMET-GEOM-001` §2 (`PACK-1`); `np_socket_map_v1.json` |
| Rows | 12 rows, 3-6-7-8-9-8-9-8-7-6-5-4 = 80 sockets, provisional on `REG-1` | `np_socket_map_v1.json`; `NP-HEX-ZM-001` §7 REGEN-1 |
| Curvature | Tile, socket seat and contact datum all at R_m ≈ 87 mm; 3.1 mm dome; mismatch 1.04 mm worst, ~0.25 mm typical, taken by the window standoff and a gasket of ≤ 0.8 mm | `NP-HELMET-GEOM-001` §2 (`CURV-1`) |
| Clusters | 18 (6 midline + 6 mirror pairs), 3–6 tiles each; midline centres at sockets 2, 13, 29, 46, 62, 74 | `NP-HEX-ZM-001` §5.4a; `NP-DRV-SHELL-002` §3.1 |
| Clamp plate span | 122.2 mm, 89.2° arc, 25.1 mm sagitta for a full 7-tile flower | `NP-HEX-ZM-001` §5.4a |
| Clamp boss / controller board | 23.09 mm / 46.19 mm from the cluster centre, on the cluster's mirror axis toward the PAN; tolerance not specified | `NP-HELMET-GEOM-001` §2 (`PACK-1`, `BOARD-1`) |
| Blind-mate tolerance | ±0.4 mm lateral, ±0.5 mm Z | `NP-HEX-ZM-001` §5.3(c) |

### 2.5 Fit system (`hardware-detail.md` §4.4; `NP-HELMET-GEOM-001` §4)

Boa: 10 cm range, 0.5 mm per click, 50,000 cycles. Forehead bridge: 5 positions at 5 mm. Pods: 80–120 g **contact force**, ±12 mm travel. No other dimension exists for the dial, lace, channel section, bridge, wing or pod body.

### 2.6 Hub enclosure (`NP-TOOL-HUB-001` §3)

| Feature | Dimension | State |
|---|---|---|
| F-01 dock: saddle radius, receptacles, pad positions | none | GATED on `OI-NASAL-09`; "do not invent" |
| F-01 retention | ≤ 2 N in and out; no minimum | `OI-HTOOL-10`: no derivation |
| F-02 anchor post | Ø 1.0 × 0.5 mm protrusion | `OI-HTOOL-09`: borrowed, no derivation, must survive a 10 N pull |
| F-02 tether | ≤ 20 mm free length, hard maximum | hazard control (RISK-HUB-01) |
| F-03 lace channel | Bend radius ≥ 12 × lace OD; no turn sharper than 90° | lace OD not on file, so **no mm value** (`OI-HTOOL-02`) |
| F-04 grille | Slot ≤ 6 mm; two diagonal quarter-turn fasteners | slot-to-blade depth not specified (`OI-HTOOL-11`) |

No general tolerance, datum, wall thickness, draft or finish is given for the hub.

### 2.7 Goggles (`NP-TOOL-LENS-001`)

| Feature | Dimension | Cite |
|---|---|---|
| F-01 T-slot groove in the rim | 2.5 ±0.08 mouth; 4.0 base (±0.10 or ±0.08, C-15); 3.0 ±0.10 deep; flanks Ra ≤ 0.8 µm; length "nominal 38 mm (confirm from lens CAD)" | §3.1, §5 |
| F-02 tongue in the arm | clearance 0.05–0.10 bilateral, or 0.08 +0.05/−0.0 (C-15) | §3.1, §5 |
| Detent | PEEK ball, 1.0 ±0.15 engagement; ≥ 3 N to pull out, ≤ 5 N to disengage; ≥ 500 cycles, force loss ≤ 20 % | §3.1, §5 |
| F-03 magnet pocket | Ø 5.05 +0.00/−0.03 × 2.10 +0.00/−0.05 deep, for a Ø 5 × 2 disc; polymer wall ≥ 1.0 on **every** face (BLOCKING) | §3.2, §5 |
| Shade retention | ≥ 800 g per lens at a 0.5 mm air gap; ≥ 10,000 snap cycles; alignment ±0.5 | §3.2, §7 |
| F-05 EC pad | Ø 4.0 ±0.10, recessed 0.15 ±0.05 in a Ø 5.0 pocket; ≥ 8 from the nearest magnet | §3.3, §5 |
| F-06 spring pin | Barrel Ø 1.4, tip Ø 1.0, stroke 1.5; bore 1.42 +0.00/−0.02 × 8 blind; protrusion 0.80 ±0.10; 150–350 g; bore position ±0.10 | §3.3, §5 |
| F-07 guard hook | Loop 4.0 ±0.20 ID, 1.5 wall, 1 per arm at the superior-posterior corner; draft ≥ 3°; ≥ 4 clear of every shade through full travel; lanyard ≤ 45, routed to the rear | §3.7, §5 |

All in mm unless stated. **No coordinates exist for any of these features**: "exact coordinates from CAD" (§3.3), "confirm geometry in CAD" (§3.2). Lens outline, curvature, thickness and eye relief are not specified.

## 3. Radial stack, scalp to exterior

Source: `NP-HELMET-GEOM-001` Rev 2 (DRAFT, "NOT a locked tooling baseline") §2. Datum: the scalp-contact face plane, which is the scan's interior surface; every layer is a radial offset outward from it (§0, §1). Tolerances are "design-stage targets pending tooling DFM" (§2).

| # | Element | Radial (mm) | Tol. (mm) | Belongs to |
|---|---|---|---|---|
| 0 | Scalp-contact datum (emitting and electrode face) | 0 | ref | module |
| 1 | Optical window (PDMS + SiO₂ interlayer) or electrode pad; pods travel ±12 on springs, nominally flush | 0.5–1.0 | not specified | module |
| 2 | Bezel land, optical modules only, **toward the scalp**, so not part of the outward sum | +1.0 | ±0.2 | module |
| 3 | Module seated body depth; deepest for T1-C and T2-D | 12–16 | ±0.3 | module |
| 4 | Inner-bowl socket wall + FPC channel; fluxgate bodies sit in this station | 2.0–2.5 | ±0.2 | inner bowl |
| 5 | Cluster clamp and lever features on the gap-facing face | 3.0–4.0 | ±0.3 | inner bowl |
| = | **Inner-bowl subtotal** | **~18–22** | | |
| 6 | Gap between bowls: closed lever footprint, labyrinth lip, controller boards | 5–7, "UNDER REVIEW" | ±0.5 | air |
| 7 | EMF L4 absorber: **deleted**, number held | 0 (was 3.0) | | |
| 8 | EMF L3, palladium-polyester liner | 0.1 | not specified | outer bowl |
| 9 | EMF L2, mu-metal 0.2 + PETG laminate | 0.5 total | ±0.1 | outer bowl |
| 10 | EMF L1, CFRP: structure and RF outer in one part | 2.5 | ±0.3 | outer bowl |
| = | **Outer-bowl subtotal** (coil formers add local thickness only) | **~3** (was ~6) | | |
| = | **Total, scalp to exterior** | **~27–32** (was ~30–35) | | |

- **Running sum (inference, arithmetic on the rows).** Rows 1, 3, 4, 5 give 17.5–23.5; after the gap 22.5–30.5; plus 3.1 gives **25.6–33.6 mm**. The source prints 27–32. The CAD envelope should carry the wider range until `MECH-2` fixes the gap.
- **Crown exterior** ≈ 157 + 29 ≈ 186 mm above the rim (§2), on the documented 157 mm rim-to-crown.
- **The gap was never derived.** "5–7 mm" has no derivation (§2 Gap row). `FLUSH-1` removed lever throw from the closed state, `BOSS-1` removed the boss. What remains: closed lever footprint, lip, and 18 controller boards at 2.75–3.45 mm closed-state stack (`NP-EMC-CAV-001` §8.7). Re-derive under `MECH-2`, jointly with `MECH-1`.
- **Clamp tolerance stack** is ±0.80 mm (±1.30 with the absorber). Spring plungers must cover it. If they cannot, the only part allowed back at the L4 station is a thin insulating, non-magnetic, ceramic-filled pad (`OI-EMCCAV-08`, `REQ-CAV-03`), never an absorber (§2; `hardware-detail.md` §4.3).
- **The 18–22 mm inner-bowl depth is unverified.** It was built on a module with a 20-pin FPC tail; tiles have none, and the bowl has since gained 18 controller boards, their tails and the PAN (`cad/CAD_PARTS_LIST.md` L-10c).
- **Offset geometry.** Going outward increases area by about 2 % per mm; stack depth never costs socket count (§1).
- **Do not model a continuous inner liner.** The single transparent inner shield is abandoned; the scalp face is the aggregate of module faces, per-socket seals and plugs (§0).
- **Ear cups** are outside the vault stack: a rim-mounted subassembly with its own seal, on the outer bowl's CFRP rim (§0, §2).
- **Bezel and standoff.** `np_socket_map_v1.json` carries `standoffMm` 23, used only to reconcile rim perimeter with a 620 mm head; `NP-HELMET-GEOM-001` states no scalp-to-face standoff. See §6.4.

## 4. Interfaces

### 4.1 Rim latches: constraints on `MECH-1` (`NP-TOOL-SHELL-002` §5.1)

| Row | Constraint | State |
|---|---|---|
| L-1 | Four symmetric latches at the rim, between the ear (audio) and neck-attach zones; recessed lever, flush when closed | decided |
| L-2 | AL and AR flank the 5-position forehead bridge, not the centreline | decided |
| L-3 | Hard-gold BeCu spring fingers (or conductive elastomer) bond the outer shield to system ground, ≤ 50 mΩ; driven EEG shield bonded to DRL | decided |
| L-4 | ≤ 50 mΩ held over clamp-cycle life, trended in SHDR (`EMF-2`) | open, never run |
| L-5 | Gasket line pressure at the PL–PR span and both ear spans above the seal threshold; otherwise stiffen the lip or gasket, or add a lateral or posterior-centre latch, not more corner latches (`EMF-3`) | open, unmeasured; can move a latch |
| L-6 | Four-point over-constraint absorbed by compliant bowls and gasket | assumed |
| L-7 | Clamp tolerance stack ±0.80 mm (was ±1.30) | decided with `REQ-CAV-04` |
| L-8 | Latches, not the boss, carry bowl-to-bowl reinforcement at the rim | decided |

### 4.2 Layer-closed interlock (`NP-TOOL-SHELL-002` §5.2)

- H-1: a sensor on each of the four latches reports open or closed. Decided.
- H-2: "The safety architecture **refuses to enable any modality** unless all four report closed." Decided as a requirement, but it has no implementation, no electrical path and no hazard row, and must be settled before `MECH-1` (`OI-TSHELL2-02`).
- H-3: every `EMF-1` sweep runs with all four latches closed.
- **Interlock H-2 has no owner.** It is absent from CLAUDE.md §4.2, `firmware/safety_mcu/src/` (no input), `NP-HW-HUB-001`, `NP-DRV-SHELL-002` §7 (no pin or conductor) and §4.3 (no contact group), and `NP-RISK-004` (no hazard row). Four sensor signals crossing at the boss need contact positions and a segregation class (`OI-SHELL2-02`); crossing at the latches, the latches need contacts. To settle before `MECH-1` cuts: `OI-TSHELL2-02` (`NP-TOOL-SHELL-002` §5.2).

### 4.3 Sockets and blanking plugs (`NP-TOOL-SHELL-002` §4.1, §4.2)

- Sockets are on the inner bowl's scalp-facing face.
- An empty socket takes a blanking plug A26: overmoulded PC core, LSR seal face, opaque, identical hex footprint. It is held by the cluster clamp and the socket key; there is no shell feature.
- The plug asserts `SEAT#`. A cluster's 24 V switch conducts only when every socket reads seated.
- Removed plugs stow in hard case A23, with no tether.

### 4.4 Posterior-centre blind-mate boss S2-F05 (`NP-TOOL-SHELL-002` §5.3)

| Row | Constraint | State |
|---|---|---|
| B-1 | Standalone boss at the occiput centreline, not a latch. Mates as the bowls close, seated by latches PL/PR (`NP-HEX-ZM-001` §5.3(c), §5.4) | decided |
| B-2 | `BOSS-1`: projects outward as a local emboss. Planform = boss footprint; depth = the minimum for the blind-mate stack (contact wipe + lead-in chamfer + ±0.4 mm lateral / ±0.5 mm Z) | decided 2026-09-20 |
| B-3 | Stays inside the existing Boa-arch / neck-attach exterior volume, else `NP-HW-FITOVER-001` is affected | constraint |
| B-4 | Must not intersect a Helmholtz coil former (`REQ-EMI-11` keep-outs) | constraint |
| B-5 | Mu-metal chimney collar: drawing EMF L2 work-hardens it and there is no re-anneal after lamination; ELF leakage and permeability cost unmeasured | `OI-THCOOL-06` open, blocks `MECH-1` cutting the boss |
| B-6 | One aperture, segregated contact groups with independent returns: {N1 power}, {N2/N5 digital + safety}, {N4 post-ADC digital}, {fluxgate/coil harness}; star return at the hub PCB; no shared return between power and fluxgate/coil (`NP-DRV-SHELL-002` §4.3, `REQ-EMI-05`). 20 tail groups | `OI-SHELL2-02` open, time-boxed |
| B-7 | 18 cluster tails plus the PAN terminate in the boss, so `MECH-1` blocks A5's FAI as well as A6's (`NP-ART-001` §3.2; `NP-DRV-SHELL-002` §4.2) | dependency |
| B-8 | T2 content fixed at `MECH-1`; T1 carries the contact positions only, unpopulated (`NP-REG-UPG-001` §7.2, §7.4(1); `REQ-UPG-03`) | decided 2026-09-23 |
| B-9 | PAN heat: ~3.4 W worst case at the occiput inside the shield if the 21-ch tACS sources sit at the PAN | `OI-TACSDRV-01` Q2, `OI-TACSDRV-04` open, before `MECH-1` |
| B-10 | Connector deliberately decoupled from the clamp pattern | decided |

### 4.5 Parting plane, lip, seal, formers, TMS window (`NP-TOOL-SHELL-002` §5.4)

- P-1: the outer bowl overlaps the inner rim with a labyrinth lip of ≥ 2× overlap, no line of sight to modules. Any continuous residual slot ≤ λ/20 at 6 GHz ≈ 2.5 mm; a conductive elastomer bead closes the residual (`NP-HEX-ZM-001` §5.3(a)). Decided.
- P-2: the conductive parting-plane gasket is a replaceable, tethered service part; the groove must allow replacement.
- P-3: the lip and the closed-state lever footprint set the Gap, jointly with the 18 controller boards (2.75–3.45 mm closed-state stack). Travel (`FLUSH-1`), boss and fluxgates do not (`NP-HELMET-GEOM-001` §2 Gap row; `NP-EMC-CAV-001` §8.7). Open: re-derive under `MECH-2`, jointly with `MECH-1`.
- P-4: seal-seat surfaces need Ra ≤ 1.6 µm; whether moulded CFRP holds it without a secondary operation needs written confirmation from the tooling manufacturer (`NP-RISK-004` RISK-20; `NP-PROC-SUP-001` SUP-M-07 / SUP-B-01). Open, blocks tooling release.
- C-1: Helmholtz coil formers sit on the outer bowl, add local thickness only, geometry fixed once set (`NP-HELMET-GEOM-001` §2; `NP-HEX-ZM-001` §5.3.1).
- W-1: TMS window: non-conductive CFRP at the coil site, mu-metal routed round it. T1 bowls are laid up without it, every T2 bowl has it (`NP-REG-UPG-001` §7.4(2)). Layup choice or mould feature: `OI-UPG-05`, open, time-boxed to `MECH-1`.
- Boss-root radius on CFRP ≥ 1.0 mm; IPX4 at every boss base, base flush-bonded or overmoulded with silicone sealant (`NP-TOOL-SHELL-002` §6).

### 4.6 Cluster clamp A7 to inner bowl (`MECH-2`)

| Topic | Constraint | Cite |
|---|---|---|
| Actuator | Over-centre push/pull lever, not a twist cam; one per cluster, 18 in all; large one-handed control | `NP-HEX-ZM-001` §5.4a |
| Force | One spring plunger per module; 36.0–60.0 N on a 6-tile plate at 20 contacts; input intent ≤ 1 N one-handed (RISK-22). Achievability not shown | `NP-DRV-SHELL-002` §5.1.6; `OI-SHELL2-03`(b) |
| Plate | Moves; the carrier is fixed. Carries no conductors. Pockets over the controller components (`PLATE-1`). Outline and thickness not specified | `NP-DRV-SHELL-002` §8.1; `NP-EMC-CAV-001` §8.7 |
| Lever | Flush when closed, inside the 3.0–4.0 mm station; thrown only with the bowls apart (`FLUSH-1`) | `NP-HELMET-GEOM-001` §2 |
| Boss | On the PAN-facing internal vertex of the cluster, in the inter-tile gap (`PACK-1`). It competes with the controller board for that gap; planform packing unsolved | `NP-HELMET-GEOM-001` §2; `NP-DRV-SHELL-002` §3.2 |
| Reaction | Against rigid palladium, mu-metal and CFRP since the absorber went; plunger travel must cover ±0.80 mm | `hardware-detail.md` §4.3; `OI-EMCCAV-08` |
| Tile release | Tiles stand on their own ejector springs | `NP-HEX-ZM-001` §5.4a |

### 4.7 Controllers and wiring in the inner bowl

- Faces: sockets and electrode lanes on the scalp side; power and data in the core; controllers and clamp plates on the gap side (`NP-DRV-SHELL-002` §4.1).
- All 18 tails run to the PAN at the occiput centreline, laminated in; one aperture, four segregated groups (§4.2, §4.3).
- Bends: static ≥ 12.5 mm, dynamic ≥ 25 mm; none within 5 mm of a transition, stiffener, boss or carrier edge; none under a clamp plate or socket; the lamination must hold the radius (`REQ-BR2-01` to `-05`, §8.2–§8.3). Fluxgate and Helmholtz harness ≥ 25 mm.
- Component stack 0.80 + 1.45 = 2.25 mm plus 0.5–1.0 mm assumed clearance: 2.75–3.25 mm (`NP-EMC-CAV-001` §8.7).
- Repair is by cluster, 3–6 sockets (§8.4, `OI-SHELL2-08`). The interconnect adds no shield aperture (§9.6).

### 4.8 Hub to shell

**No interface exists.** The hub sits outside the shielded envelope at the occipital arch as a "WORKING ASSUMPTION"; mounting, cable entry, strain relief and EMI bonding are all open (`NP-TOOL-HUB-001` §2, `OI-HTOOL-01`). What constrains it:

- The occiput centreline must hold the boss emboss, the Boa dial and arch, the hub, and rim latches PL/PR. No source gives a layout for all four (`NP-HELMET-GEOM-001` §2 `BOSS-1`; `NP-TOOL-HUB-001` §2). **Inference:** this is the most crowded place on the helmet.
- The enclosed Boa channel must run from shell to hub with no step (`NP-TOOL-HUB-001` §3 F-03).
- Port filters (EMF L5) sit at the USB-C and accessory ports (`hardware-detail.md` §4.3). Antennas are in the hub, not the shell (`NP-TOOL-HUB-001` §2).

### 4.9 Temporal wing to shell

Snap-on, detachable, "stored in hub dock" (`hardware-detail.md` §4.4), but `NP-ART-001` A27 records that `NP-TOOL-HUB-001` "names no wing dock". The wing-to-shell snap is not specified. The S2-F01 boss is on the wing: region is the temple, over the temporal fossa, in front of the ear, above the zygomatic arch, below the tile edge; it must miss the temple status LEDs, the goggle arm and the cup. Coordinate open (`NP-TOOL-SHELL-002` §3, `OI-TSHELL2-09`).

### 4.10 Goggles to shell

**No interface is specified anywhere in the sources read.** `NP-TOOL-LENS-001` covers rim-to-arm and rim-to-shade only; `NP-HELMET-GEOM-001` never mentions goggles; the arm route is "not stated" (`NP-TOOL-SHELL-002` `OI-TSHELL2-09`). A Hall sensor must cut the LEDs when the goggle lifts (`modality-stack.md` §3 item 8), but sensor and magnet are unplaced (`OI-BENCH-12`, `NP-HW-FITOVER-001` §5.1). The 940 nm eye-open sensor looks inboard, so nothing may sit between it and the eye (same).

Inside the assembly (`NP-TOOL-LENS-001` §3): the lens slides on a rail, superior to inferior, with a PEEK ball detent; shades attach by six magnets per lens; the EC lens adds two pads and two spring pins; the guard hooks to the arm. The lens mount must be identical on T1 and T2 (`REQ-UPG-03`, `NP-REG-UPG-001` §7.5).

### 4.11 Other mounts

| Interface | What is stated | Cite |
|---|---|---|
| Audio cup to shell | On the outer bowl's CFRP rim, own seal, aluminium bayonet. Footprint not specified (sets `ACT-1`). The 40 mm driver size is no longer binding | `NP-HELMET-GEOM-001` §0; `durability-maintenance.md` §7.2; `NP-HW-AUDIO-001` §8 |
| Probe to hub | Two receptacles + junction saddle, ≤ 2 N, not keyed | `NP-TOOL-HUB-001` §3 F-01 |
| Plugs to case | Case A23 must stow removed plugs; no case specification | `NP-ART-001` A23; `NP-FMEA-GEOM-001` §4 G03-02 |
| Status LEDs | Green left temple, amber right temple; readable at ≥ 3 m; no size, aperture or position | `hardware-detail.md` §4.7; `NP-TOOL-SHELL-002` §3 |

## 5. Fit, mass, ingress, cleaning, thermal

### 5.1 Size and adjustment

| Item | Value | Cite |
|---|---|---|
| Size range | One adult SKU, 52–62 cm circumference | `hardware-detail.md` §4.4 |
| Boa occipital dial | 10 cm range, 0.5 mm per click, 50,000 cycles | `hardware-detail.md` §4.4 |
| Forehead bridge | 5 positions, 5 mm steps | `hardware-detail.md` §4.4 |
| Electrode pods | 80–120 g contact force, ±12 mm travel, Shore 30A, independent of dial tension | `NP-HELMET-GEOM-001` §4 |
| Eyewear | The goggles are not worn over glasses; S3 prescription insert only | `NP-HW-FITOVER-001` §1; `modality-stack.md` §3 item 8 |
| 10-20 fit over the range | not shown; `REG-1` open | `NP-HEX-ZM-001` §7 |

The shells are rigid. How one fixed bowl takes up a 10 cm spread of head sizes, beyond the ±12 mm pods, is not specified in the sources read.

### 5.2 Mass and centre of gravity

**Not specified. No document owns either** (`cad/CAD_PARTS_LIST.md` L-10d; this review's search of `docs/`, `cad/` and `hardware/` agrees). Fragments only:

- Exterior spreader about 27–28 g (`NP-THERM-SINK-001` §7).
- Lens-rim guard < 15 g (`NP-TOOL-LENS-001` §3.7).
- `NP-HW-AUDIO-001` notes that cup mass loads the fit system and that no mass budget exists (`OI-AUDIOHW-05`).
- The supercapacitor is excluded from the helmet's mass because it is in the hub (`NP-HELMET-GEOM-001` §4). **Inference:** if the hub mounts on the occipital arch the head still carries it.

### 5.3 Ingress

| Location | Rating | State | Cite |
|---|---|---|---|
| Headset as a whole | IPX4 "target" | A target in the durability table; no test record | `durability-maintenance.md` §7.2 |
| Each tile socket | IPX4 after ≥ 10 swap cycles | Gasket section TBD, blocked on the bezel width | `NP-TOOL-HEXTILE-001` F-TH-06; `SH2-DRC-11` |
| Vault (`SEAL-1`) | "IPX-class TBD" | Open, in neither status log | `NP-HELMET-GEOM-001` §8 |
| Boss bases, wing seal | IPX4 | Carried rule | `NP-TOOL-SHELL-002` §6 |
| Hub | **None set by any document** | `OI-HTOOL-03`; decides the fan-door gasket | `NP-TOOL-HUB-001` §3 F-04, §7 |
| Goggles | not specified | | `NP-TOOL-LENS-001` |

Sealing is per module, never a whole-shell seal: one leak must not spread (`NP-HELMET-GEOM-001` §0, §3.1; `NP-FMEA-GEOM-001` G03-01).

### 5.4 Cleaning

- Scalp faces: cleanable to a food-contact proxy (21 CFR 177 / EU 10/2011); skin parts to ISO 10993-5 and -10 (`NP-HELMET-GEOM-001` §0).
- Cleaning scratches the scalp face (`NP-FMEA-GEOM-001` G01-02); the control is a hard coat or self-healing PDMS plus the proud bezel.
- **Open:** wipe-down chemistry against the exposed gold contact array has no requirement and no owner (`cad/CAD_PARTS_LIST.md` L-10e).
- Hub: user cleans the fan with air or a soft brush through the door (`NP-TOOL-HUB-001` §3 F-04). Cup mesh snaps out (`durability-maintenance.md` §7.2). Tinting-lens contacts are wiped when the app prompts (`NP-TOOL-LENS-001` §3.3).
- Named cleaning agents: not specified.

### 5.5 Thermal path

- **Heat leaves through the outer bowl's own skin.** Each tile's via ends on the outer bowl, about 29 mm out. "There is no hub heatsink for the tile field, and none is to be specified" (`NP-THERM-SINK-001` `SINK-D-2`, §13).
- **An exterior spreader is required** (`SINK-D-4`; `SPEC-SINK-04`): in-plane Σk·t ≥ 0.18 W/K, met by ≥ 100 µm pyrolytic graphite film with dielectric overwrap, laminated on the exterior. Without it the bare shell holds 1 tile at the protocol library's floor (2 before the re-loft) (`OI-SINK-10`). Its lamination process, EMF effect, edge treatment and ingress are open and BLOCKING (`OI-SINK-01`), as is its TMS-window cut-out (`OI-SINK-09`). **It is in no radial stack, tooling document, artifact row or parts list.**
- Exterior area used: 0.113 m²; sink 1.14 K/W (`SPEC-SINK-01`). The fault case is covering the vault (hood, bedding), not losing the fan (`SPEC-SINK-03`). **Inference:** no cover, trim or insulating finish may be drawn over the dome.
- **The re-loft may be reversed on the outside.** It shrinks the exterior 4.6 %. `OI-SINK-10` asks the principal to accept it, or to re-loft only the inner face and keep the exterior (a thicker bowl), or something else.
- Limits: scalp ≤ 42 °C; LED junction throttle 62 °C (`NP-HELMET-GEOM-001` §5). Module face about 45.5 °C at the 1.0 mm bezel (`NP-THERM-BEZEL-001` §4.5).
- Bowl runs at 41.3–41.9 °C, coils at ~42.1–42.2 °C, under the 42 °C face limit (`NP-THERM-BOWL-001` §1). Coil drive topology and conductor not specified (`OI-THBOWL-01`).
- The gap is still air at 0.0385 m²K/W per mm (`NP-HELMET-GEOM-001` §2). Gap pads are recommended, one per tile, about 20 mm across (22.7 % coverage), and not decided (`NP-THERM-COOL-001` §6.9.1, `OI-THCOOL-15`).
- 18 controller boards dissipate into that gap; their heat has not been sized (`NP-DRV-SHELL-002` §10.3, `OI-SHELL2-11`).
- Hub: about 1.8 W boost loss plus electronics (`OI-HUB-C19`); fan and heatsink sizes not specified (`OI-HTOOL-04`).

### 5.6 Environment

Survival and warranty −20 to +60 °C committed, −30 to +70 °C targeted (`NP-HELMET-GEOM-001` §0). Goggle parts −10 to +45 °C (`NP-TOOL-LENS-001` §4). Drop or impact rating: none exists; the lens drop figure (< 1 % strain at 1 m) is an estimate (`docs/status/unjustified-choices.md` UC-053; `docs/human-input/oi-svc-04-impact-inspection-checklist.md` U5).

## 6. Ellipsoid, measured surface, documented dimensions

Computed for this review from `hardware/np_helmet_surface.json` and `hardware/np_socket_map_v1.json` at `b24d0dc0c`: same origin, same axes, no fitting. The numbers below are this review's arithmetic, not a document's, unless cited.

### 6.1 What each geometry is

| Geometry | What it is | Status |
|---|---|---|
| Ellipsoid | Semi-axes 133.5 fore-aft, 114.5 lateral, 157 vertical (mm): half of the documented 267 × 229 interior, and rim-to-crown | "a description, not a fact" (`np_socket_map_v1.json` `_coordinateBasis`) |
| Measured surface | Interior of a **reference helmet** from a consumer LiDAR scan (`cad/HelmetScan.3dm`), radius on a 5° grid | "PROVISIONAL… not NeurOne CAD. Supersede with exact CAD when it exists" (`np_helmet_surface.json` `_note`) |
| Documented dimensions | 267 × 229 interior, 157 rim to crown, 465 sagittal arc, 419 coronal arc, ~1370 cm² vault | `NP-HEX-ZM-001` §3.4; `np_socket_map_v1.json` `geometry` |

Frame, both files: +x forward, +y right, +z down; origin stated as the centre of the rim plane.

### 6.2 The socket map is already on the measured surface

- **All 80 socket positions sit on the scan** (radial difference 0.0 mm at every socket). They do not sit on the ellipsoid: their radius as a fraction of the ellipsoid's in the same direction runs 0.787 to 1.085, where 1 is on it.
- The generator says so: "Socket positions come from the LiDAR interior scan, not from the ellipsoid… The ellipsoid survives ONLY as a parametrisation" (`scripts/sync-socket-map.ts`, comment above `measuredRadius`).
- The map's own labels are out of date: `_basis` says "INTERIM ellipsoid for 3-space coordinates", and `_note` says "positions in 3-space on the modelled ellipsoid". So does an earlier comment block in the same script ("This code has not yet been moved onto that scan"). See C-03.
- **For CAD:** a shell lofted on the ellipsoid puts sockets up to 29 mm off their mapped positions.

### 6.3 Scan against ellipsoid, radial (scan minus ellipsoid, 916 measured cells)

| Region | Difference (mm) |
|---|---|
| All | median −9.9, mean −9.5, rms 11.2, range −29.4 to +14.9 |
| Front / right / back / left, mean | −12.4 / −9.7 / −6.8 / −7.8 |
| Crown (elevation ≥ 65°), mean | −10.6 (sd 1.7) |
| Largest inward | −29.4 at azimuth −10°, elevation 30° (forehead) |
| Largest outward | +14.9 at azimuth −50°, elevation 30° |

- The scan is the smaller surface nearly everywhere. After the best rigid shift, (−1.9, −1.4, 17.6) mm, the rms falls from 10.8 to 6.5 mm: more than half the variance is a vertical datum offset, the rest is shape.
- Surface normals differ by a median of 10.6°, 95th percentile 47°, at the sockets.
- Left and right differ: median −0.3 mm, rms 4.6 mm, range −22 to +17 mm (368 cell pairs measured on both sides).

### 6.4 Dimensions side by side

| Quantity | Ellipsoid | Scan | Documented |
|---|---|---|---|
| Fore-aft (mm) | 267 | 277.6 on the grid; `crossChecks` says 286 | 267 (`NP-HEX-ZM-001` §3.4) |
| Lateral (mm) | 229 | 225.2 measured cells, 233.9 all cells; `crossChecks` says 227; the extractor's header says 180 | 229 |
| Rim to crown (mm) | 157 | 145.7 on the grid; `crossChecks` says 162 | 157 |
| Sagittal arc (mm) | 457 | 454 | 465 |
| Coronal arc (mm) | 429 | 441 | 419 |
| Area (cm²) | 1141 | 1168 | ~1370 |
| Rim perimeter (mm) | 780 | 779 | not specified |

- **The scan's crown height disagrees with itself.** 162 mm is the 1st-to-99.5th percentile height span. The grid origin is the centroid of a slab reaching 12 mm above the rim, not the rim plane (`scripts/extract-helmet-surface.ts` lines 129–135). The grid therefore measures from a higher point, which accounts for part of the 16 mm. **Inference:** the origin is not "the centre of the rim plane" as `_frameNote` states, and material below it is not in the grid.
- **The area does not close.** 80 tiles × 13.8564 cm² is 1108.5 cm² (`np_socket_map_v1.json` `tiledAreaCm2`). That is 81 % of the documented 1370 cm² but 95 % of the scan grid's 1168 cm². The 1370 is a "full mesh" figure (`scripts/sync-socket-map.ts` header). **Inference:** if the usable vault is nearer 1168 cm², 80 rigid hexes on a doubly curved surface have almost no room left for gaps.
- **Socket spacing.** `PACK-1` requires neighbours 40 mm apart on the surface everywhere (`NP-HELMET-GEOM-001` §2). In the map the nearest-neighbour chord is 19.3 mm at worst (sockets 76 and 80), median 32.1, maximum 39.5; 77 of 80 are below 39 mm. A 40 mm tile overlaps its neighbour at almost every mapped position, worst in the last rows (72, 73, 75–80). The map's `_note` calls the coordinates provisional: "replace from shell CAD before any physical claim". **They cannot be used as socket centres.**
- **Rim against head size.** Rim perimeter 779 mm less 2π × the 23 mm standoff is 635 mm, against a 620 mm head (`np_socket_map_v1.json` `geometry`).

### 6.5 Quality of the scan as a CAD surface

- 72.5 % of the solid angle was measured. At the rim only 22 of 72 cells were, and none at the crown apex. 452 of 1368 cells are interpolated.
- The gaps are "exactly where the lateral sockets are" (`scripts/extract-helmet-surface.ts` header (a)): the ear regions that `ACT-1` depends on. Sockets 10, 25, 38 and 52 rest wholly on interpolated cells, 21 more partly.
- Neighbouring cells step by up to 27 mm (azimuth −40° to −35° at elevation 25°: 137.2 to 110.1). **Inference:** it needs smoothing or a rescan before any loft; it cannot be a tooling surface as it is.
- Front and back were fixed by a principal direction of 2026-07-31, not found in the data (`_frameNote`). An error there would mirror every socket front to back.

### 6.6 What each choice changes for the shell

| Choice | Consequence |
|---|---|
| Loft on the ellipsoid | Smooth, symmetric and dimensioned, but ~10 mm larger than the scan on average and 29 mm larger at the forehead; the mapped sockets do not lie on it |
| Loft on the scan | Follows a real helmet, but asymmetric (rms 4.6 mm), 28 % unmeasured, and stepped; `SYM-1` needs a mirror-symmetric lattice (`NP-HEX-ZM-001` §5.4a), so it must be symmetrised |
| Documented extents | 157 mm sets crown exterior 186 mm; the scan's 162 would make it ~191, the grid's 145.7 ~175 (inference: same 29 mm stack) |

**No source names which surface the shell is lofted from.** `NP-HELMET-GEOM-001` §1 names the scan as datum and quotes 157 mm; `REG-1` (open) is the gate that settles it.

## 7. Contradictions

- **C-01. "L0/L1" has three meanings.** Radial stations in `NP-HELMET-GEOM-001` §2 (L0 = scalp-contact face, L1 = inner bowl); EMF layers (L1 CFRP, L2 mu-metal, L3 palladium, L5 port filters); old artifact labels (L0 = outer bowl). `NP-TOOL-SHELL-002` §1.4 resolves it by writing "outer bowl", "inner bowl" and "EMF Ln".

- **C-02. Where RISK-20's CFRP seal rims are.** `NP-RISK-002` says the rim "moved from 5 shell slots to ~80 socket rims". Those rims are on the inner bowl, which is glass-filled PBT with co-moulded LSR lands (`NP-HELMET-GEOM-001` §3.1, §3.2). `NP-TOOL-SHELL-002` §5.6 observes that the only CFRP seal seats left are the outer bowl's lip and bead groove, so RISK-20 shrinks to one continuous seat if that holds. It is an observation for `OI-RISK4-05` and does not close RISK-20.

**Shell and lattice**

- **C-03. Is the socket map on the ellipsoid or the scan?** The map's `_basis` says "INTERIM ellipsoid for 3-space coordinates" and `_note` "positions in 3-space on the modelled ellipsoid". `scripts/sync-socket-map.ts` carries both "This code has not yet been moved onto that scan" and "Socket positions come from the LiDAR interior scan, not from the ellipsoid". The numbers settle it: all 80 are on the scan (§6.2). The labels are stale. `C-controller-shell-wiring.md` and `E-eeg-pan.md` quote the stale label.
- **C-04. Socket spacing.** `NP-HELMET-GEOM-001` §2 `PACK-1`: centres 40 mm apart on the surface "everywhere". `np_socket_map_v1.json`: nearest chords 19.3 to 39.5 mm (§6.4). The map cannot be used for socket centres.
- **C-05. Radial total.** `NP-HELMET-GEOM-001` §2 prints ~27–32 mm; its own subtotals add to 26–32 and its row limits to 25.6–33.6 (arithmetic, §3).
- **C-06. Bezel height.** `NP-HELMET-GEOM-001` §4 says "+0.6 mm proud"; §2, §5 and §8 say +1.0. `NP-FMEA-GEOM-001` §2 also uses 0.6. Use 1.0 ±0.2.
- **C-07. Cluster count.** "~4–12 clusters" (`NP-HELMET-GEOM-001` §4, §6.4) and "4–12 actuators" (`NP-FMEA-GEOM-001` G05-01) against 18 (`NP-HEX-ZM-001` §5.4a). Use 18. "7-hex flower" in `NP-HELMET-GEOM-001` §2 is the unit's name; built clusters hold 3–6.
- **C-08. Temperature range.** `NP-HELMET-GEOM-001` §3.2 and §3.3 design to 60–110 °F; its §0 calls that range "mis-scoped as operating" and sets survival at −20/+60 °C. Use §0.
- **C-09. Pendant sockets.** `NP-HEX-ZM-001` §5.4a lists them as 27, 31, 77, 80, then resolves "73→C16, 75→C18, 27→C8, 31→C9". 77/80 and 73/75 do not match. Take cluster membership from the final partition, not that list.
- **C-10. Contacts per socket.** 20 (`NP-DRV-SHELL-002` §5.1.4) against 19 (`NP-ART-001` A3; `NP-TOOL-HEXTILE-001` F-TH-02). Use 20; see `B-tile-socket.md`.

**Thermal**

- **C-11. Thermal boss material.** `NP-HELMET-GEOM-001` §3.2: BN-filled polymer bosses (k about 1–10). `NP-THERM-SINK-001` analysed copper, r 4 mm (k 400), "~50×" better on the leg carrying about 90 % of the heat. Only copper has been analysed (`OI-SINK-08`, in neither status log).
- **C-12. Where tile heat goes.** `NP-TOOL-HUB-001` §2: the hub is "the physical home of this fan-cooled heatsink". `NP-HELMET-GEOM-001` §8: export to an external heatsink, face ceiling held by "fan + vents". `NP-THERM-BEZEL-001` §4.4: forced convection "is therefore load-bearing". `NP-THERM-SINK-001` `SINK-D-2`: no hub heatsink for the tile field, the fan is not on that path. The last is the principal's and governs.
- **C-13. Vents.** "Molded vent paths" and "fan + vents" (`NP-HELMET-GEOM-001` §3.2, §8) against "without ventilating the shielded interior" (§8, same document). Do not draw vents.
- **C-14. Coil heat.** Booked in the hub (`NP-PWRSRC-001` §4.4) but the coils are on the outer bowl (`NP-HEX-ZM-001` §5.3.1) (`OI-THBOWL-04`).

**Goggles (`NP-TOOL-LENS-001`, all within one document)**

- **C-15. Rail fit.** Groove base ±0.10 (§3.1) or ±0.08 (§5). Tongue clearance 0.05–0.10 (§3.1, §7) or 0.08 +0.05/−0.0, which is 0.08–0.13 (§5).
- **C-16. Magnet wall.** "≥ 1.0 mm on every face including outer" (§3.2) against a magnet recessed 0.1 mm below the outer face, and a pull force rated at a 0.5 mm air gap. With a 1.0 mm wall on each part the gap is at least 2 mm (inference), so the 800 g figure does not apply to the drawn geometry.
- **C-17. Magnet layout.** Six per lens, but the "3-2-1 pattern" text names three positions (§3.2).
- **C-18. How shades attach.** By magnets (§3.2) or by "common rail geometry on all three shade bodies" (§3.1). `modality-stack.md` §3 item 8 says snap-on shades and a rail for the lens.
- **C-19. Rail profile and axis.** "T-slot" and "dovetail-style" (§3.1). The rail runs the "full width" of the rim while the lens travels superior to inferior.
- **C-20. EC hold power.** "~15 mW hold" (`modality-stack.md` §3 item 8) against power "during transition only" (§3.3).
- **C-21. Checklist length.** "18-item" (§9) against 20 rows (§6). Revision is "B" in the document and "Rev 2" in `NP-ART-001` A10.

**Fit, hub, goggles interface**

- **C-22. Pod figure.** 80–120 g is contact force in `NP-HELMET-GEOM-001` §4 and read as pod mass in `NP-THERM-SINK-001` §2.2 ("spends the budget several times over"); `hardware-detail.md` §4.4 does not say which. Force fits the spring context (inference).
- **C-23. Bridge.** "Forehead bridge" (`hardware-detail.md` §4.4; latches AL and AR flank it) against the nose bridge (`NP-HW-FITOVER-001` §4.3). Two different parts; only the forehead bridge is specified.
- **C-24. Wing storage.** "Stored in hub dock" (`hardware-detail.md` §4.4) against `NP-TOOL-HUB-001`, which has no wing dock (`NP-ART-001` A27).
- **C-25. Wing boss depth.** Envelope 5 ±0.5 mm (`NP-TOOL-SHELL-002` §7) against "receiver depth ≥ 5 mm" (§8 TS2-02). And a 5 mm, "flush or recessed" receiver against actuators 27–35 mm tall (§3.1).
- **C-26. Hub ports.** `NP-TOOL-HUB-001` F-02 names USB-C and a "DFU/service" port no other document has, and omits the accessory ports four accessory documents use. `service-network.md` §8.3 lists three magnetic covers per headset; F-02 is compression-fit (`OI-HTOOL-08`).
- **C-27. Hub louvre basis.** The 6 mm limit is justified by a finger probe that is 12 mm across (`OI-HTOOL-11`). The limit is conservative and stands.
- **C-28. Hub "baselined" but not cuttable.** Status BASELINED (`NP-TOOL-HUB-001` header) against "The hub mould therefore cannot be cut on this revision" (§3 F-01).
- **C-29. Hub air filter.** A snap-out 30-micron filter is a locked design change (`durability-maintenance.md` §7.2); the hub tooling document has none.
- **C-30. EEG cable channel.** Listed as a live design change, 8 × 5 mm on the **outer** CFRP surface (`durability-maintenance.md` §7.1); retired in `NP-TOOL-SHELL-002` §2 F-03. Do not draw.
- **C-31. Shielding "measured".** `NP-HW-FITOVER-001` §4.4 calls the dB figure "measured"; `EMF-1` has never run (`hardware-detail.md` §4.3). Every dB figure is a target.

### 7.1 Stale entries in `cad/CAD_PARTS_LIST.md` (rev 2, 2026-08-11)

| Entry | Says | Current | Cite |
|---|---|---|---|
| SHELL-OUTER | Crown exterior ≈ 189 mm, ~32 mm stack | ≈ 186 mm, ~27–32 mm | `NP-HELMET-GEOM-001` §2 |
| SHELL-OUTER | No exterior spreader | Spreader required | `NP-THERM-SINK-001` `SINK-D-4` |
| SHELL-INNER | 60–110 °F | −20/+60 °C survival | `NP-HELMET-GEOM-001` §0 |
| SOCKET-CONTACT, L-1 | 18, 16, 15 or 14 contacts; reserve 18 | 20 | `NP-DRV-SHELL-002` §5.1.4 |
| SOCKET-GASKET | D-section 2.5 × 2.0 mm | Struck; section TBD | `durability-maintenance.md` §7.1; `NP-TOOL-HEXTILE-001` F-TH-06 |
| BLANK-PLUG | No electrical content | 1 kΩ `SEAT#` insert with gold pads | `NP-HELMET-GEOM-001` §3.1 |
| BLIND-MATE-BOSS | No emboss, no collar | Outward emboss; mu-metal collar | `NP-TOOL-SHELL-002` §5.3 |
| TMS-WINDOW | "T2 only" | Every T2 bowl incl. Pro Entry; none on T1 | `NP-REG-UPG-001` §7.4 |
| PORT-COVER-ANCHOR (shell) | 3 on the shell, Ø 4.0 × 3.5 mm | Retired from the shell; hub F-02, Ø 1.0 × 0.5 mm | `NP-TOOL-SHELL-002` §2; `NP-TOOL-HUB-001` §3 |
| TEMPORAL-WING-BOSS | On the mastoid, LRA pad, "pending HOPE Phase 3" | On the temple; LRA retired; feature inactive but still tooled | `NP-TOOL-SHELL-002` §3 |
| HEATSINK-ASSY | End of the module heat path | Hub electronics only | `NP-THERM-SINK-001` `SINK-D-2` |
| PORT-COVER (hub) | Tethered to the shell anchor | Tethered to the hub's own posts | `NP-TOOL-HUB-001` §3 F-02 |
| L-0e | CFRP slot rims | Outer-bowl lip and bead groove only | `NP-TOOL-SHELL-002` §5.6 |
| L-3 | 12 connectors, 16 positions provisioned | 18 clusters + PAN, 20 tail groups | `NP-DRV-SHELL-002` §10.1 |
| EARCUP-HOUSING | 40 mm driver | Size no longer binding | `NP-HW-AUDIO-001` §8 |
| Whole list | HEXTILE Rev 2, DRV-SHELL-002 Rev 1, HUB Rev 3 | Rev 37, Rev 13, Rev 13 | document headers |

Still right: the retired marks on EEG-ROUTE-CHANNEL and ZONE-PLUG-ANCHOR; bezel height 1.0 mm; 18 clamps.

## 8. Open items that block CAD

- **Six items must close before `MECH-1` can cut** (`NP-TOOL-SHELL-002` §5.5): `OI-THCOOL-06`, `OI-SHELL2-02`, `OI-TACSDRV-04`, RISK-20, `OI-UPG-05`, `OI-TSHELL2-02`. Two more verify the result and can move it: `EMF-3` (can add a latch) and `EMF-1` (can reject the stack); both need a first article (`NP-FAI-SHELL-001`). Only H-2's ownership needs a new principal decision.

Status at `b24d0dc0c`. **P** = `docs/status/pending-decisions.md`, **C** = `docs/status/completed-decisions.md`, with line numbers. "Neither" means the ID is in neither log and is open only in its own document.

### 8.1 Test and design gates

| ID | What it settles | Status | Blocks | Log |
|---|---|---|---|---|
| `MECH-1` | Outer-bowl geometry: latches, boss, sensors, lip | Open, not delivered | All outer-bowl tooling, and A5's FAI | P921; C214 |
| `MECH-2` | Clamp plate, lever, plungers, gap | Open | Inner-bowl tooling; the gap, so the outer loft | P1278, P1282, P915; C195, C285 |
| `REG-1` | Lattice registered to 10-20 against shell CAD | Open | Socket positions, cluster shapes, inner-bowl tooling | P1103, P156, P111; C122, C154, C195, C210 |
| `ACT-1` | Active boundary from the cup footprint | Open | Edge sockets, cup placement | C195, C201, C210 |
| `EMF-1` | Shield attenuation | Never run; needs a first article | Every shield claim; can reject the stack | P921, P1272, P1366, P1367; C284 |
| `EMF-2` | ≤ 50 mΩ bond over life | Open | Latch finger design | Neither (`NP-HEX-ZM-001` §7) |
| `EMF-3` | Gasket pressure at the weak spans | Open, unmeasured | Latch count and position | P1267, P1271; C282–284 |
| `SEAL-1` | Vault ingress class | Open, "IPX-class TBD" | Socket seal | Neither (`NP-HELMET-GEOM-001` §8) |
| `BEZEL-1a`, `-1b` | Comfort of the 1.0 mm bezel; pod seating | Open | Tile face height | Neither (`NP-HELMET-GEOM-001` §8) |
| `GATE-1`, `GATE-2` | Curvature and coupling benches | Open | Tile and socket curvature | P911; P916 |

### 8.2 Shell, thermal and fit

| ID | Item | Status | Log |
|---|---|---|---|
| `OI-THCOOL-06` | Mu-metal collar at the posterior boss | Reopened 2026-09-20, BLOCKING `MECH-1` | P921, P1267; C288, C387 |
| `OI-SHELL2-02` | Boss contact layout | Open, before `MECH-1` | P921; C133, C387 |
| `OI-TACSDRV-04` | Heat of the tACS sources at the PAN | Open, before `MECH-1` | P921, P1245; C387 |
| RISK-20 | Ra ≤ 1.6 µm on CFRP seal seats | Open, BLOCKING; supplier letter needed | P44, P912; C287, C387 |
| `OI-UPG-05` | TMS window: layup or mould feature | Open, before `MECH-1` | P921, P1246; C375, C387 |
| `OI-TSHELL2-02` | Layer-closed interlock has no electrical owner | Open, before `MECH-1` | P921; C387 |
| `OI-TSHELL2-01` | Deliver `MECH-1` geometry | Open | P921 |
| `OI-TSHELL2-09` | Wing boss coordinate | Narrowed 2026-12-08; waits on wing, cup and arm geometry | P125, P127; C1017 |
| `OI-SINK-01` | Exterior spreader: process, EMF, ingress | BLOCKING | P1011, P1023; C271 |
| `OI-SINK-10` | Accept or redo the 3 mm re-loft | Open, principal; **can change the outer loft** | P1286 |
| `OI-SINK-09` | Spreader cut-out at the TMS window | Open | P1023 |
| `OI-SINK-08` | Boss: polymer or copper | Open | Neither |
| `OI-EMCCAV-08` | Pad at the old absorber station if plungers fall short | Answered in the log ("no longer gates"); plunger travel stays with `MECH-2` | P1278; C371, C382 |
| `OI-EMCCAV-09` | Gap floor inputs: plate thickness, clearance | Two inputs open, with `MECH-2` | P1278, P1282; C289, C290 |
| `OI-EMCCAV-11` | Fluxgate part, count, keep-out | Siting closed; part and keep-out open | P1358; C380 |
| `OI-SHELL2-03`(b) | Clamp force at 20 contacts | Open | P901; C1129 |
| `OI-SHELL2-04`, `-11` | Inner-bowl supplier; controller heat in the gap | Open in the document | C135; C195 |
| `OI-HEXTILE-01` | Bezel width, so the gasket section | Open | P1360; C1299 |
| `OI-HEXTILE-05` | Electrode pod body diameter | Open | P897 |
| `OI-PWR-02`, `-04` | TMS supply, so coil size and window size | Open | P1030, P1035, P1121; C271 |
| `OI-AUDIOHW-05` | Cup mass on the fit system | Open | P115; C561 |

### 8.3 Hub enclosure (`NP-TOOL-HUB-001` §7)

| ID | Item | Status | Log |
|---|---|---|---|
| `OI-HTOOL-01` | Hub-to-shell mounting, cable entry, EMI bond | Open, "pending CAD lock" | P919; C120 |
| `OI-HTOOL-02` | Boa lace diameter, so channel bend radius | Open | C120 |
| `OI-HTOOL-03` | Hub ingress rating | Open | Neither |
| `OI-HTOOL-04` | Fan and heatsink cavity | Open, after `THERM-1b` | Neither |
| `OI-HTOOL-05` | Tether reach sweep; BLOCKING FAI | Open | Neither |
| `OI-HTOOL-06` | Steel-cut approval | Blocked on all 11 checklist items | P920; C346 |
| `OI-HTOOL-07` | Release F-01 by moving probe surfaces to bonded inserts | Recommended, not executed | P920; C346 |
| `OI-HTOOL-08` | Port list, cover type, post count | Open | P921; C355–356 |
| `OI-HTOOL-09` to `-11` | Post size; dock force limits; louvre basis | Open | `-09` C355; `-10`, `-11` neither |
| `OI-NASAL-09` | Probe geometry the dock copies | Open | P920; C346 |

The parts-list task that covers the hub document is ticked done in P919; that marks the document as written, not these items as closed.

### 8.4 Goggles

`NP-TOOL-LENS-001` §6 and §8: checklist rows MR-01 to MR-20 all open; OI-1 to OI-8 and OI-10 open, OI-9 closed. OI-1 and OI-3 are BLOCKING; OI-4 is the lens rim and arm CAD assembly that every coordinate waits on. Also `OI-BENCH-12`: goggle Hall sensor and magnet unplaced (neither log).

### 8.5 Parts-list gaps L-10b to L-10e

None of the four IDs appears in either log. `cad/CAD_PARTS_LIST.md` L-10 lists them as gaps with "no owning open item".

| Gap | Status now |
|---|---|
| L-10b, height tolerance from tile pad to shell datum | Open, no owner. `NP-HW-HEXTILE-001` §7.1 gives ±0.4 mm lateral, ±0.5 mm Z per contact only |
| L-10c, inner-bowl depth 18–22 mm | Open. Named by `OI-SHELL2-09` as a `NP-HELMET-GEOM-001` update "implied, not made" |
| L-10d, mass and centre of gravity | Open, no owner (§5.2) |
| L-10e, cleaning chemistry on the gold contacts | Open, no owner |

## 9. Missing

### 9.1 Parts with no dimensioned specification

| Part | What exists | Cite |
|---|---|---|
| Outer bowl A6 | Layer thicknesses only. No loft, rim outline, ear cut-out, lip profile, latch or boss coordinates | `NP-TOOL-SHELL-002` §5, §7 |
| Inner bowl A5 | Station depths, lattice rule. No outline, socket pocket, key, draft or tolerance | `NP-HELMET-GEOM-001` §2, §4 |
| Cluster clamp A7 | Span and force. No plate outline, thickness, lever, plunger rate or travel | `NP-HEX-ZM-001` §5.4a |
| Rim latch | Count and zone. No size, travel, force or coordinates | `NP-HEX-ZM-001` §5.4 |
| Posterior boss, mu-metal collar | Position and tolerance. No footprint, depth, connector or collar height | `NP-HEX-ZM-001` §5.3(c) |
| Lip and conductive bead | ≥ 2× overlap, ≤ 2.5 mm slot. No section, compound or groove | `NP-HEX-ZM-001` §5.3(a) |
| Helmholtz formers, fluxgates | Nothing dimensional | `NP-HEX-ZM-001` §5.3.1; `OI-EMCCAV-11` |
| Exterior spreader | Film thickness and conductance. No outline or edge detail | `NP-THERM-SINK-001` §7 |
| Thermal bosses | None in the shell document; r 4 mm in the analysis | `OI-SINK-08` |
| TMS window | None | `NP-TOOL-SHELL-002` §5.4 |
| Blanking plug A26 | Hex footprint only | `NP-ART-001` A26 |
| Temporal wing A27 | None; only its boss is dimensioned | `NP-ART-001` A27 |
| Fit frame A24: dial, lace, channel, bridge | Travel figures only; lace diameter not on file | `NP-ART-001` A24; `OI-HTOOL-02` |
| Electrode pod body | Force and travel; diameter open | `OI-HEXTILE-05` |
| PAN A25 | None (see `E-eeg-pan.md`) | `NP-ART-001` A25 |
| Hub housing A8 | Four features. No envelope, wall, draft, tolerance, datum, port positions or mounting | `NP-TOOL-HUB-001` §3 |
| Hub fan, heatsink, door | Slot width only | `OI-HTOOL-04` |
| Lens outline, curvature; shade bodies | None; shade tooling document is not named | `NP-TOOL-LENS-001` §3.2 |
| Goggle mount to helmet | None | §4.10 |
| Covers A22 (incl. lens-rim guard), case A23 | Material and a few limits | `NP-ART-001` A22, A23 |
| Audio cup A11 | Requirements only | `NP-HW-AUDIO-001` |

### 9.2 Missing information that is not a part

- The surface the shell is lofted from (§6.6).
- Head-borne mass and centre of gravity, target or estimate (§5.2).
- `REG-1`'s registration tolerance as a number (not in `NP-HELMET-GEOM-001`).
- A layout of the occiput with boss, dial, hub and latches together (§4.8).
- Hub ingress rating; vault IPX class; cleaning agents (§5.3, §5.4).
- Drop, impact and fit loads; creep limit; clamp cycle life (`NP-FMEA-GEOM-001` §4).
- Status-light apertures and light pipes (`hardware-detail.md` §4.7).
- How the wing snaps to the shell, and where it is stored (§4.9).
- First-article records for either bowl (`NP-FAI-SHELL-001`, `NP-FAI-L1-001`) and for the lens (`NP-FAI-LENS-001`): none created (`NP-TOOL-SHELL-002` §9; `NP-TOOL-LENS-001` §7).
- The supplier category for an electronics-laminated inner bowl (`OI-SHELL2-04`).

### 9.3 Not covered by this review

- `NP-TOOL-LENS-001` was read as text converted from its `.docx`; figures or drawings embedded in it were not examined.
- `NP-HW-AUDIO-001`, `NP-HW-HUB-001` and `NP-TOOL-HEXTILE-001` were searched for shell-side facts, not read whole. `NP-HW-TMS-001` was not opened. See `A-hub-power-safety.md`, `B-tile-socket.md` and `F-accessories-t2.md`.
- `cad/HelmetScan.3dm` was not opened; §6 uses the extracted JSON.
- Costs are left out. No cost figure was read into these notes.
