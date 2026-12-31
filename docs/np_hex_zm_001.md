# Hexagonal Standardized Zone-Module Design Brief

**Project:** NeurOne

**Document:** NP-HEX-ZM-001

**Revision:** 15

**Date:** 2026-12-31

**Status:** DRAFT — design study; Option A committed as baseline, Option B documented as future path. NOT a locked tooling baseline; gated by the curvature-scan go/no-go (§7).

**Effective Date:** 2026-08-04

**Author:** NeurOne Mechanical + Hardware Engineering

**Approved By:** — (design study; principal directions recorded inline)

**References:** [NP-HW-HEXTILE-001](np_hw_hextile_001.md) Rev 2 (electrical/FPC counterpart; §8.2.1 cluster-count derivation); [NP-HW-HUB-001](np_hw_hub_001.md) Rev 3 (cluster-controller tier); [NP-DRV-SHELL-002](np_drv_shell_002.md) Rev 1 (shell interconnect); [NP-OPT-PSF-001](np_opt_psf_001.md) Rev 1 (lateralization model); [NP-THERM-BEZEL-001](np_therm_bezel_001.md) Rev 1 (bezel conflict); [NP-EMC-CAV-001](np_emc_cav_001.md) Rev 18 §5, §7, §8.2 (`REQ-CAV-00`…`-04`, the cavity sweeps); [NP-THERM-COOL-001](np_therm_cool_001.md) `OI-THCOOL-06` (`EMF-1e`); [CLAUDE.md](../CLAUDE.md) §3, §4

**Related Issues:** GitHub #401 (`OI-EMCCAV-04`, §5.6.1); GitHub #399 (`OI-EMCCAV-02`, §5.6.1 `EMF-1-SINK-1`/`-2`)

**Gate:** curvature-scan go/no-go (§7); REG-1 10-20 registration

**IEC 62304 Class:** N/A (mechanical/architectural brief)

**Program:** NeurOne zone-module redesign

**Companion ISA:** `docs/np_hex_zm_isa.md` (NP-HEX-ZM ISA)

**Firmware delivered:** `firmware/hub_control/np_module_map.{h,c}` + `tests/np_module_map_tests.c`; the Config-partition binding `src/np_hexmap_nvram.c` (Rev 8, `OI-HEXMAP-01`)

**Parent of:** NP-HW-HEXTILE-001 (electrical/FPC), NP-DRV-SHELL-002 (interconnect)

---

## Revision History

| Rev | Date | Author | Change |
|---|---|---|---|
| **4** | **2026-09-23** | NeurOne Systems Engineering | **`OI-EMCCAV-11` (GitHub #404): §5.3(c) now owns the fluxgate siting, stated once.** The **sensor body is on L1**, inside `NP-HELMET-GEOM-001` §2's socket-wall + FPC-channel station, and **never in the inter-bowl Gap**. *"Near the scalp"* is comparative: inner bowl rather than outer. So the fluxgates **do not contribute to the Gap**. **No magnetic keep-out envelope is specified anywhere in the record**, and this revision does not invent one. The only fluxgate protections in force are **material** rules (`REQ-EMI-10`, `REQ-NET-04`, `NP-THERM-COOL-001` §6.9.1). A keep-out would be a planform exclusion that could cap gap-pad coverage, never the Gap's radial dimension. Whether one is needed stays open as `OI-EMCCAV-11`, an EE decision, with both readings written up in `NP-EMC-CAV-001` §8.6.1. The siting is recorded but the fit is unverified, because no fluxgate part is selected. §5.4a's FLUSH-1 contributor list gets a dated correction note and is otherwise kept as written. Revisions to §5 since Rev 3 (FLUSH-1, BOSS-1, `PACK-1`, the Layer 4 deletion) were made in place and are recorded in `NP-EMC-CAV-001` §11 and `completed-decisions.md`. |
| **5** | **2026-09-24** | NeurOne Mechanical + Hardware Engineering / EMC | **New §5.6.1: the `EMF-1` test plan, discharging `OI-EMCCAV-04` (GitHub #401).** `EMF-1` had no plan beyond its §7 gate row and the §5.6 acceptance bullet. `NP-EMC-CAV-001` §7 had specified four cavity sweeps to ride its fixture, and none had been written into the plan. **`EMF-1a`–`EMF-1d` are now written here**, each with setup, range, what it measures and a pass criterion traced to `REQ-CAV-01` / `REQ-CAV-02` (with `REQ-CAV-00` for the band). **`EMF-1a` and `EMF-1b` run to 6 GHz** for `OI-EMCCAV-06` (GitHub #402); above 3 GHz the data are recorded, not judged, because no requirement exists there. `EMF-1e` (`NP-THERM-COOL-001` `OI-THCOOL-06`) is listed as riding the fixture and stays owned there. **All sweeps are re-stated against the as-designed stack:** Layer 4 deleted, bowl re-lofted 3 mm (`REQ-CAV-04`). §7's *absorber fitted vs. removed* survives only as its removed half. The re-loft leaves the 23–29 mm dielectric region, and so the band, unchanged. What the sweeps can now establish is that the enclosure without the layer meets `REQ-CAV-02`, which is what would let the deletion's justification be stated as measured. **Principal direction 2026-09-24 (PR #412): run the foam-fitted comparison.** It is written as **`EMF-1f`**, on a second outer bowl at the pre-re-loft radius, with the liner fitted then removed, empty and head-fitted, to 6 GHz. The liner's permittivity is measured, because §6.2's is assumed. A temporary liner in the re-lofted bowl was not used, because it would take 3 mm out of the cavity and shift the modes being compared. That choice of article was made in writing the row, not by the principal. There is no pass criterion: a result against §6.2 or `REQ-CAV-04` goes to the principal. Also flagged for `OI-EMCCAV-06`: the 6 GHz ceiling does not reach Wi-Fi 6E (5.925–7.125 GHz), and internal-probe S₂₁ gives cavity Q, not seam ingress. The §7 `EMF-1` row points here. **Also registers under a revision the Layer 4 strike-throughs PR #397 made to §5.1 and §5.7 while this document stayed at Rev 3** (Rev 4, `OI-EMCCAV-11`, did not record them). **No measurement asserted; `EMF-1` has never run.** |
| **7** | **2026-09-26** | NeurOne Firmware Engineering | **The Protocol v2 bullet's `NP_HUB_PROTO_VERSION` = `0x0002` is superseded.** The hub protocol is `0x0001` until a descriptor ships (`NP-FW-HUB-001` Rev 13 §4.5), and this layout is part of v1. |
| **6** | **2026-09-24** | NeurOne Thermal / EMC | **§5.6.1 lists two sweeps owned by `NP-THERM-SINK-001` Rev 2 §7.1 (GitHub #399, `OI-EMCCAV-02`):** **`EMF-1-SINK-1`** (the spreader film's effect on the Helmholtz coil-drive → field transfer, fluxgate bench) and **`EMF-1-SINK-2`** (external RF with and without the film, edges as built). Listed in the same way as `EMF-1e`: the row points to the owner, and the criterion stays there. No other text in this document changes; nothing measured. |
| **8** | **2026-09-28** | NeurOne Firmware Engineering | **`OI-HEXMAP-01` CLOSED (§7, §4a NVRAM bullet).** The Config-partition NVRAM HAL for the module map is `firmware/hub_control/src/np_hexmap_nvram.c`, over `np_cfg_store` (`npmp.bin`, a rebuild cache), specified and evidenced in `NP-FW-NVRAM-001` Rev 11 §4.2.1. A record restored from it is used for nothing until the power-on poll confirms its socket's UID (`NP-SOUP-LFS-001` `REQ-LFS-02`, enforced in `np_module_map` as D-32). One integration seam remains: `OI-HEXMAP-02`'s `inventory_fn`, which the poll needs before anything calls `restore()`. |
| **9** | **2026-09-28** | NeurOne Firmware Engineering | **`OI-HEXMAP-02` CLOSED (§4 power-on poll bullet, §4.1 new, §7).** The module `inventory_fn` is `firmware/hub_control/src/np_hexmap_inventory.c`: a tile reports its UID and element types in a **CRC-32-sealed identity block** at register `0x40`, read over the socket-indexed `np_pbm_hal_i2c_read()` seam, so it holds whichever transport `OI-HUB-C15` settles. The poll reads the 10-byte header each pass; only a UID new to the socket makes the callback re-read the whole block, which is accepted only if it is intact, names the **same UID and count** as the header, and holds only element types this image knows. Every failure applies the socket as empty. **The block layout is the hub's half of a tile-side contract, handed to `OI-HEXTILE-07` as a binding input** (`NP-HW-HEXTILE-001` Rev 23). Verified by `np_hexmap_inventory_tests` (49 checks against the real `np_module_map`; 10 mutants killed). **New `OI-HEXMAP-03`:** the production call sites (a firmware geometry table, `init` + `restore` + a poll pass at boot, `persist`) are still not built, and wait on #340, a driven I2C seam and that table. |
| **3** | **2026-08-18** | NeurOne Mechanical + Hardware Engineering | **`OI-HEXTILE-14` closed — §5.4a's MECH-2 comparison table given its disposition, and the one place that still quoted a pre-SYM-1 figure as live corrected.** Rev 2 annotated the MECH-2 table *"do not size hardware off this table"* but left the flower row reading 12 boards / $76.08; peers had already sized off it. **Decision: the table is KEPT, not corrected in place, and the design figure is added to it as a fourth row — 18 boards / $114.12 under CLUSTER-1 + SYM-1 + CONTIG-1.** Correcting the flower row would have destroyed the table's purpose (it compares cluster *units* under one fixed no-symmetry assumption, which is the reasoning behind CLUSTER-1); leaving the correction in prose alone had already demonstrably failed. The MECH-2 open item, which still quoted **$76.08** as a live BOM gradient against the triad, now reads **$114.12**. No mechanical, geometric or cluster-shape decision changed — CLUSTER-1, SYM-1 and CONTIG-1 are untouched, and per-board *cost* remains void under `NP-HW-HUB-001` §8 / OI-HUB-C15, so this fixes the count, not the rate. Peer closure: `NP-HW-HUB-001` **Rev 6**, `NP-DRV-SHELL-002` **Rev 4**, `NP-HW-HEXTILE-001` **Rev 6** (HT-DRC-20 ✓). |
| 1 | 2026-07-15 | NeurOne Mechanical Engineering | Initial release. Option A (rigid median-curved 40 mm hexagon) committed as baseline, Option B (semi-flex) recorded as future path. Hex lattice geometry (§3), module-type taxonomy + SMART-1 (§4a), addressing and wire format (§4/§4b), two-layer shell + EMF seam (§5), cluster clamps (§5.4a), gates (§7). **CLUSTER-1 (7-hex flower as the cluster unit) was added to §5.4a on 2026-07-30 without a revision bump** — a bookkeeping lapse corrected at Rev 2, which registers this document into the DHF index for the first time. |
| 10 | 2026-11-03 | NeurOne Mechanical Engineering | **Minor change, `NP-QMS-DC-001` §8.2: the cross-reference to the socket map is corrected, `hardware/np_socket_map.json` is now `hardware/np_socket_map_v1.json`.** No requirement or figure changes. |
| **2** | **2026-08-04** | NeurOne Mechanical + Hardware Engineering | **Front matter brought to `docs/FRONT_MATTER_TEMPLATES.md` (the title carried the revision, and Document/Revision/Effective Date/Author/Approved By/References/Gate/Class fields were absent); revision history added; document registered in NP-DHF-001 §5.2 and `docs/status/document-register.md` for the first time.** Content changes, all in §4a and §5.4a: **two new principal directions recorded — SYM-1** (cluster partition mirror-symmetric about the sagittal midline) and **CONTIG-1** (a cluster's petals must form a contiguous arc; no pendant petal), with their derivations and mechanical rationale. **CLUSTER-1 itself is unchanged.** The §5.4a "30 tiles ≈ 4 clusters / 4–10 cluster clamps" figures are annotated as **retired-30-socket-lattice values that do not rescale** — NP-HW-HEXTILE-001 Rev 1 had carried them to the 80-socket lattice and sized hardware off them; the count under the standing decisions is **18** (six forced midline clusters + six lateral mirror pairs, provably minimal). §4a's `ceil(n/8)` cluster-board cost model reconciled as a *capacity floor* rather than a board count, with board count = cluster count and the tier BOM restated at **$114.12** at n = 80; the §5.4a MECH-2 comparison table annotated as pre-SYM-1 and marked "do not size hardware off this table". Peer documents (NP-HW-HUB-001, NP-DRV-SHELL-002) deliberately **not** modified — their stale counts are routed to their own revisions via OI-HEXTILE-14. No firmware changed. |
| 11 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 12 | 2026-12-11 | NeurOne Systems Engineering | **§4a: P-1 and P-6 written in (OI-MMSOCK-12). T1-B carries two electrodes, one recording-only and one dual-rated. T1 tES through the lattice is tACS only, where a pod fits the per-phase ceiling, and T1 tDCS runs on pads, so the tES site list says so. §3.1 and §5.4a point at the 20-contact socket. Pad position and clamp force open.** |
| 13 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 14 | 2026-12-31 | NeurOne Mechanical Engineering | **§2, §3, §3.1, §4a, §5.1, §5.4a: the module is a flat 45 mm hexagon, 14 mm deep, in 31 sockets, with a catch of its own; `CURV-1`, `CLUSTER-1`, `SYM-1`, `CONTIG-1`, `FLUSH-1` and `PLATE-1` are marked replaced; the two bowls are the fallback (decision log, 2026-12-30). The ≤ 1 N promise is recorded as not met on paper and is for HFE and Safety. Notes only: the older text stays readable, and no limit, requirement, gate or open item changes.** |
| 15 | 2026-12-31 | NeurOne Systems Engineering | **§4a: T1-C (1064 nm) is reserved and on hold since 2026-12-30, and T2-D is retired in place as a tile type because a separate applicator delivers 1170 nm. The earlier text is kept. SMART-1, the socket fit, the limits and `REQ-UPG-01` are unchanged.** |

---

> **⚠ Replaced 2026-12-30: the 40 mm domed module, the ~80-socket lattice, the two bowls and the cluster clamps
> described below are no longer the design** ([decision log](status/completed-decisions.md), 2026-12-30; the principal). The
> new design is one shell with a light socket frame screwed inside, and one rigid flat hexagon for every socket, 45 mm
> across flats and 14 mm deep, with one cut corner as its key. Each module has its own catch: it is pressed in by hand
> and released with a tool. There are 31 sockets, brought in as helmet version 2 after people have worn a trial shell;
> version 1, its map and its 80 sockets are not edited. 1170 nm (T2-D) moves to a separate applicator, and 1064 nm (T1-C)
> is on hold with its socket fit kept. Every new figure is calculated; nothing is built or measured.
>
> **What stays.** The two-bowl design is the fallback if the test piece fails, so its text is kept. The derivations below
> were worked for 40 mm and a dome, and are not recomputed here. No safety limit, gate or open item changes. Moving
> the [EEG](GLOSSARY.md#eeg) electrodes to a soft net waits for Clinical (`OI-EEGNET-01`), so §4a is not marked for it.

## 1. Purpose

Replace position-unique zone modules (a distinct [SKU](GLOSSARY.md#sku) per helmet pin location) with
a **single universal hexagonal module SKU** that tiles the helmet interior. One
mold, one part number, one inventory line for [NeurOne](GLOSSARY.md#neurone) and for customers. This
brief specifies the Option-A (rigid) baseline end-to-end and records the Option-B
(semi-flex) future path.

## 2. Decision record (2026-07-15)

| Item | Decision |
|------|----------|
| **Mechanical option** | **Option A (rigid, median-curved 40 mm hexagon) NOW.** **Replaced 2026-12-30 (decision log, same date):** one rigid flat hexagon, 45 mm across flats and 14 mm deep. |
| **Future path** | **Option B (semi-flex tile + shell-socket-defined curvature) LATER**, as a module swap into the unchanged socket interface — no shell re-tool. |
| **Rejected** | Pure Option C (fixed curvature + accepted gaps) for [PBM](GLOSSARY.md#pbm) tiles — gaps attack the J/cm² dose claim. |
| **Gate** | Curvature-scan + PBM-coupling bench (§7) still governs whether A ships or B is forced earlier. Sequencing does not waive it. |

The strategic point: the **socket interface is the invariant**. Rigid tiles today
and semi-flex tiles tomorrow drop into the same sockets, shell, addressing, and
firmware — so committing to A costs only the (cheap) module mold, not the
expensive shared architecture.

## 3. Geometry (Option A)

> **⚠ Read §3.4 first (2026-07-20).** The tile-count derivations in §3.1–3.3
> below evolved through a skull-area model (30 sockets) and then a helmet-interior
> ellipsoid derived from the Neuronic LIGHT published envelope (54 sockets). Both
> are now **superseded as the geometry basis** by a direct 3D scan of the
> reference helmet interior (§3.4), which measures the actual tiling surface and
> gives a ~80-socket lattice. §3.1–3.3 are retained for the derivation method and
> the module-fit math (curvature, dose coupling, bezel), which are unchanged; the
> **socket count and lattice come from §3.4**. The shipped generated artifacts
> (`00-zones.npps`, `socketMap.generated.ts`) now hold the scan-grounded
> **80-socket v1** lattice (re-cut by REGEN-1, 2026-07-20, on explicit principal
> direction) — still **[PROVISIONAL](GLOSSARY.md#provisional-placeholder-uncalibrated-unvalidated)** pending REG-1 / ACT-1; see §3.4.

> **⚠ Replaced 2026-12-30 (decision log, same date): 31 sockets, not ~80,** as helmet version 2, after people
> have worn a trial shell. The 80-socket v1 lattice and its generated files are not edited and stay in force until then.

Governing relation — for a hexagon of flat-to-flat width **W**, circumradius
a = W/√3, on a spherical module cap R_m against a skull region R_s:

> **Δs ≈ (W²/6)·|1/R_s − 1/R_m|** (peak module-to-scalp mismatch)

- Module curvature fixed at the **curvature-median R_m = 87 mm** (κ = 0.0115 mm⁻¹),
  which symmetrizes the worst-case mismatch across temples (tight, ~65 mm) and
  crown (flat, ~130 mm). Worst-case astigmatic **Δκ ≈ 0.0039 mm⁻¹**.

> **⚠ `CURV-1` and this curvature replaced 2026-12-30 (decision log, same date):** the module face and its seat are
> both flat. The reason that the two must match still holds. The mismatch of a flat face against the scalp is not
> computed here.

### 3.1 Tile count — derived from the largest skull, two ways

The helmet is **one adult SKU covering 52–62 cm** head circumference (CLAUDE.md
§4.4), so the shell — which carries the sockets — is sized to the **largest**
skull in that range. Everything below follows from that skull and the 40 mm tile.

**Skull model (62 cm circumference, cephalic index 0.78, vault height 100 mm):**

| Quantity | Value |
|---|---|
| Skull length × breadth | 221 × 172 mm |
| Nasion→inion arc over the vertex | 331 mm — *the [10-20 system](GLOSSARY.md#10-20-system)'s own longitudinal ruler* |
| Ear-to-ear arc over the vertex | 293 mm |
| Cranial vault (upper half-ellipsoid) | 613 cm² |
| **Tileable vault** (×0.70 for rim, forehead bridge, [Boa](GLOSSARY.md#boa) arch, ear drop) | **429 cm²** |

**Tile geometry.** A regular hexagon of flat-to-flat width W has area
**A = (√3/2)·W²**; offset-packed rows advance by **¾ · 2W/√3**.

| W (flat-to-flat) | Vertex span | Dome depth | Worst-case mismatch | Active coverage (2.5 mm bezel) | Hex area | Row pitch | **Tiles** |
|---|---|---|---|---|---|---|---|
| 34 mm (floor) | 39 mm | 2.2 mm | 0.75 mm | 73% | 10.01 cm² | 29.4 mm | **42** |
| **40 mm ★** | **46 mm** | **3.1 mm** | **1.04 mm** | **77%** | **13.86 cm²** | **34.6 mm** | **30** |
| 42 mm | 48 mm | 3.4 mm | 1.15 mm | 77% | 15.28 cm² | 36.4 mm | 28 |
| 46 mm (ceiling) | 53 mm | 4.0 mm | 1.38 mm | 79% | 18.33 cm² | 39.8 mm | 23 |

> **⚠ Design point replaced 2026-12-30 (decision log, same date): 45 mm across flats, flat, no dome.** The star
> above marks the design it replaces. This table assumes a domed face, so its mismatch and dome columns do not give the
> new module's edge and centre gaps, which have to be computed for a flat face.

**The count is corroborated two independent ways at the 40 mm design point:**

1. **Area quotient** — ⌊429 / 13.86⌋ = **30**. A pure upper bound; it assumes
   perfect packing and is only useful as a falsifier.
2. **Row-by-row construction** — rows spaced 34.6 mm along the 331 mm
   nasion→inion arc, each as wide as the ear-to-ear arc at that station, taking
   only whole tiles: **1 + 3 + 4 + 5 + 5 + 5 + 4 + 2 + 1 = 30**. This one
   accounts for the boundary waste the area quotient ignores.

Both give 30, and the 429 cm² tileable area independently reproduces the
~420 cm² this brief carried before the skull model existed.

> **⚠ Replaced 2026-12-30 (decision log, same date): `CURV-1` lapses, because the module and its seat are both
> flat.** The sagitta argument below, and its contact-array span, apply to the domed module only. The text is kept as the
> record of that design.
>
> **★ DECIDED 2026-09-21 (principal direction) — CURV-1: the module SOCKET seating surface, and
> its contact-array datum, carry the SAME compromise curvature as the module — `R_m ≈ 87 mm`.**
> This table's median-curved tile (Option A) fixed the *module* side; nothing fixed the socket side.
>
> **It is forced, not chosen.** Modules are **interchangeable** — any type into any socket — and all
> share one curvature. So every socket must carry that curvature, and it must be the **same value**.
> The compromise was already made above, across all socket positions; there is no second one to make.
>
> **And it is load-bearing for the contact array, not cosmetic.** The module↔socket interface is a
> **compression contact** with **no connector** (`NP-DRV-SHELL-002` §9.1), seated by the §5.4a clamp
> plunger, and **`SH2-DRC-08` specifies wipe ≥ 0.30 mm** over ≥1,000 cycles. `REQ-SKT-01` lays the
> 19 contacts out as **two staggered rows, 9 + 10 at 2.00 mm pitch — a ~18 mm span.** *(P-6 makes
> it 20 contacts, `OI-MMSOCK-12`: a longest row of 18 mm at 10 + 10 or 20 mm at 9 + 11, the split
> open in [CAD](GLOSSARY.md#cad), `NP-HW-HEXTILE-001` HT-DRC-22. Both are spans "from 18 mm up", so what follows holds.)*
> Across that span the `R_m` sagitta is
>
> > `R − √(R² − (s/2)²)` = `87 − √(87² − 9²)` = **0.467 mm**
>
> — **1.56× the entire specified wipe budget.** A flat socket floor under a curved module back puts
> that straight into contact height: **the end contacts come out of compression, or the middle ones
> bottom.** The sagitta exceeds the wipe at every span from 18 mm up, so no plausible array geometry
> escapes it.
>
> **Two consequences that are not restatements.** **(a) The contact-array datum follows the curved
> surface, not merely the pocket floor** — curving the pocket and leaving the pads on a flat datum
> reproduces the same error inside the array. **(b) `SH2-DRC-08` must be executed on a CURVED pair.**
> Wipe and contact force measured on flat coupons would not be testing this interface. That changes
> how an already-specified bench test is run, not what is tested.
>
> **It does not foreclose Option B.** §1's future path records Option B as *"semi-flex tile +
> **shell-socket-defined curvature**… a module swap into the **unchanged socket interface**"* —
> `CURV-1` states exactly the socket curvature Option B would hold constant while the tile flexes to
> it. It specifies what Option B already assumed.

- **Workable 34–46 mm.** Floor = bezel + element embedding (cluster clamps
  remove the per-module lever-arm floor, §5.4a); ceiling = rigid fit. Ideal
  **38–42 mm**; design point **40 mm**.
- Worst-case 1.04 mm at 40 mm is absorbed by the [PDMS](GLOSSARY.md#pdms) window standoff + a
  ≤0.8 mm compliant gasket; most of the vault sees ~0.25 mm.
- **Replaced 2026-12-30 (decision log, same date): the design point is 45 mm, with a flat face.** It is inside the
  34–46 mm range and near its top, but the range was found for a domed face, so it is not evidence for a flat one.
- **Geometry ceiling = 42 tiles**, at the smallest workable W (34 mm).
- The densest tile (tri-wavelength PBM ~90 elements at ~3.5 mm pitch, or a
  single spring [EEG](GLOSSARY.md#eeg) pod) fits inside the 40 mm inner field.

> **Correction (2026-07-20) — the old "~54–64 tile ceiling" was wrong, and so was
> the 78-socket lattice built against it.** 54–64 tiles requires W = 30.0–27.5 mm,
> *below this table's own 34 mm workable floor*; the figure reads as "roughly
> double the nominal 27–30" rather than a computed one. Worse, the shipped socket
> map carried **78** sockets, which needs W = 24.9 mm — below the workable floor,
> below the ~90-element embedding floor, and above firmware's
> `NP_HEXMAP_MAX_SOCKETS = 64`. No W in the workable range yields 78 tiles, so
> that lattice was never buildable. Note the brief's *nominal* line (~27–30) was
> right all along: three separate guardrails disagreed with 78 and none of them
> was ever checked against it.

### 3.2 The lattice, in 10-20 coordinates

Rows are coronal bands, positioned as a fraction of the nasion→inion arc — which
*is* the 10-20 coordinate, so the lattice registers to anatomy by construction.

| Row | Arc | ~10-20 line | Tiles | Sockets | Lobe band |
|---|---|---|---|---|---|
| r0 | 10.0% | Fp | 1 | 1 | frontal |
| r1 | 20.5% | AF | 3 | 2–4 | frontal |
| r2 | 30.9% | F | 4 | 5–8 | frontal |
| r3 | 41.4% | FC | 5 | 9–13 | frontal — **precentral (motor/SMA)** |
| r4 | 51.9% | C | 5 | 14–18 | parietal — postcentral |
| r5 | 62.4% | CP | 5 | 19–23 | parietal |
| r6 | 72.8% | P | 4 | 24–27 | parietal |
| r7 | 83.3% | PO | 2 | 28–29 | occipital |
| r8 | 93.8% | O | 1 | 30 | occipital — **[Oz](GLOSSARY.md#oz)** |

> **⚠ SUPERSEDED as a mechanism by ZONE-1 (§3.3, 2026-07-30).** The rule below was
> implemented in `scripts/sync-socket-map.ts` as four anatomical constants, and the
> generator used it to re-derive zone membership and diff the result against
> `00-zones.npps`. **That code is deleted.** Nothing in the repo now defines, derives
> or hardcodes a lobe. The rule is retained here as the record of *how a human author
> chose those socket sets* — which is legitimate, and is why several shipped zones are
> named after lobes — not as a mechanism the system runs. The socket ids below are also
> from the retired 30-socket lattice; see the §3 staleness banner and §3.4.

**Lobe assignment used skull geography, not convenience:**

- **Central sulcus ≈ the C line (50% of the arc)** → frontal | parietal.
- **Parieto-occipital sulcus ≈ the PO line (80%)** → parietal | occipital.
- **Temporal is a LATERAL band**, below the Sylvian fissure — the outermost
  socket of a row, only where the row reaches the temporal line (≥5 wide) and
  only across the lobe's own front-to-back extent (F7/T3 at 38% to T5/P5 at 78%).
- **Midline sockets (1, 3, 11, 16, 21, 30) appear in BOTH hemisphere zones** of
  their lobe, so a lobe's two hemispheric zones together cover the whole lobe. (Still
  live, and still why zone unions must deduplicate — but now a property of the
  authored socket lists, not a derived one.)
  > ⚠ **Those ids are the retired 30-socket lattice.** In the shipped 80-socket
  > lattice the midline sockets are **{2, 13, 29, 46, 62, 74}** — only **odd**-width
  > rows have one, because alternate rows are offset half a module (§3.4 parity
  > rule), so r0/r2/r4/r6/r8/r10 do and r1/r3/r5/r7/r9/r11 do not.
  > `00-zones.npps` is authoritative.

Resulting membership: frontal 11, temporal 6, parietal 10, occipital 3 = 30.

> **⚠ REG-1 consequence — a 40 mm tile cannot resolve adjacent 10-20 lines.**
> The row pitch is 34.6 mm; the 10-20 lines are 10% of the arc apart ≈ 33 mm. The
> lattice registers to **alternate** lines at best (Fp, F, C, P, O). Two specific
> impacts, both of which must be confirmed against shell CAD before any clinical
> placement claim:
>
> - The Fp row is only 72 mm of arc wide, so it holds **one** tile. **Fp1 and Fp2
>   cannot each have their own socket** — socket 1 straddles the midline and
>   covers the prefrontal montage as a single site. This narrows the 8-channel
>   [T1](GLOSSARY.md#t1) [neurofeedback](GLOSSARY.md#neurofeedback) montage and is an [open item](GLOSSARY.md#open-item) against REG-1.
> - **Oz does get its own address — ~~socket 30~~ → socket 74** *(corrected
>   2026-07-30; 30 was the retired 30-socket lattice's Oz. In the shipped 80-socket
>   lattice socket 30 sits in row r4 at arc 0.393 — mid-**frontal**, the motor strip.
>   `00-zones.npps` is authoritative: "Socket 74 is Oz — the midline occipital
>   address the [photoparoxysmal](GLOSSARY.md#photoparoxysmal-response) halt depends on")* — so the photoparoxysmal halt has
>   the electrode site it requires (§4a safety presence-gates).
>
> ⚠ **Caveat REG-1 must close:** Oz sits at ~90% of the arc, but the shipped lattice
> brackets it — r10 is at 86.2% (width 5, midline socket 74) and r11 at 94.0%
> (width **4**, and even-width rows have **no** midline socket, because alternate
> rows are offset half a module). Socket 74 is therefore the *nearest* midline
> occipital address, ~3.8% of arc (~18 mm) anterior of the true O line, not a socket
> centred on Oz. Whether that is inside photoparoxysmal-detection tolerance is a
> REG-1 question, not an answered one.

### 3.3 Single point of truth

`scripts/sync-socket-map.ts` is the only place the inputs appear. It derives the
lattice, asserts the row construction never exceeds the area bound, and emits
`NP_SOCKET_COUNT`, `NP_SOCKET_NUMBERING_BASE`, `NP_SOCKET_ID_MIN/MAX` and
`NP_TILE_GEOMETRY` to `common/lib/socketMap.generated.ts` and
`hardware/np_socket_map_v1.json`.

> ### 🔒 NUMBER-1 — DECIDED 2026-08-03 (principal): socket numbers are 1-based, project-wide
>
> **A socket number is 1-based everywhere in this project.** `NP_SOCKET_NUMBERING_BASE = 1`,
> and the valid domain is `1 .. NP_SOCKET_COUNT`. **Socket 0 does not exist** and is rejected,
> not clamped, wherever a socket id is accepted.
>
> This binds every artefact in which a socket is *named* — `.npps` zone files,
> `hardware/np_socket_map_v1.json`, the generated app maps, every app-side [API](GLOSSARY.md#api), every
> error message, log line, [UI](GLOSSARY.md#ui) label and telemetry field, and every wire format that
> carries a socket id as a value (the zone-announce [BLE](GLOSSARY.md#ble) frames convert at their encoder
> and say so).
>
> **Two things inside firmware are NOT socket numbers and are deliberately exempt.**
> Both are *index space* — an offset into a container, which is 0-based in C the way
> every other array is. Neither is ever shown to a human or written to a file:
>
> | Index space | Where | Conversion site |
> |---|---|---|
> | `np_hex_addr_t.socket_id` — a direct index into the geometry table, `0 .. NP_HEXMAP_MAX_SOCKETS-1` | `firmware/hub_control/include/np_module_map.h` | callers, at the boundary; documented in that header |
> | Bit position in the `NP_PROTO_TARGET_SOCKET_MASK` bitmap — bit 0 selects socket 1 | `np_hub_config.h`, `hubCompiler.socketBitmap()`, `NPSocketMask` | exactly one function per producer |
>
> **Why the bitmap bit is not renumbered to match.** 16 bytes is 128 bits. Mapping sockets
> `1..128` onto bits `1..128` needs a bit 128 — a 17th byte — so a 1-based bitmap would
> either grow the mask (breaking `NP_PBM_SOCKET_MASK_BYTES == NP_HUB_SOCKET_MASK_BYTES`
> and its alignment) or cap the lattice at 127 sockets. A bit position is an offset, not a
> number the system quotes; renumbering it would buy nothing and cost a coordinated
> firmware + web + iOS + simulator wire-format release.
>
> **Why `socket_id` is not renumbered either.** Making an array index 1-based means either
> wasting element 0 or writing `- 1` at every access — which moves the conversion *from* one
> documented seam *to* every call site. That is the opposite of what this rule is for.
>
> **The test of a violation** is therefore not "is this value 0-based" but: *does a 0-based
> value escape its conversion site?* Any socket id in a message, a file, a wire field, or an
> app-side type is 1-based, or it is a bug.
>
> Enforced by: `assertNumberingBase()` in `scripts/sync-socket-map.ts` (emission),
> `socketSet.test.ts` and `npps-zones-conditions.test.ts` (web), `NPSocketMaskTests` (iOS),
> and `np_zone_notify_tests.c` (the firmware encoder boundary).

| Constant | Value | Meaning |
|---|---|---|
| `HEAD_CIRCUMFERENCE_MM` | 620 | largest head the single adult SKU covers |
| `CEPHALIC_INDEX` | 0.78 | breadth / length |
| `VAULT_HEIGHT_MM` | 100 | vault above the circumference plane |
| `TILEABLE_FRACTION` | 0.70 | minus rim, bridge, Boa arch, ear drop |
| `MODULE_WIDTH_MM` | 40 | the design point above |
| ~~`CENTRAL_SULCUS_ARC` / `PARIETO_OCCIPITAL_ARC`~~ | ~~0.50 / 0.80~~ | ~~lobe boundaries~~ — **DELETED by ZONE-1 (2026-07-30)**, with `TEMPORAL_ARC_RANGE` and `TEMPORAL_MIN_ROW_WIDTH`. See the banner below. |

> ### ⚠ ZONE-1 — DECIDED 2026-07-30 (principal): lobes are not a system concept
>
> **Nothing in code or in a document may define, derive, or hardcode a lobe.** Zones are
> defined **only** in `protocols/predefined/00-zones.npps`. That file may contain zones whose
> socket sets happen to correspond to human brain lobes — that is a property of how a human
> authored those sets, and of their names, not a concept the system knows about.
>
> **The generator's lobe derivation is redundant AND its justification is circular.**
> `00-zones.npps` is already fully self-contained: 14 zones, each with an explicit
> `sockets: [...]` list. The generator derives lobe membership a second time from four guessed
> anatomical constants (`CENTRAL_SULCUS_ARC`, `PARIETO_OCCIPITAL_ARC`, `TEMPORAL_ARC_RANGE`,
> `TEMPORAL_MIN_ROW_WIDTH`), then diffs the result against the file — and the script claims
> that "check passing is the evidence the model is the real addressing scheme and not a
> guess." It is not. The file is regenerated *from those same constants* whenever they
> disagree, so the check proves only that the file matches the code. **No anatomy is
> validated by it.** Anatomical validation is REG-1, against shell CAD — a physical activity
> no script can perform.
>
> **What the 2026-07-20 authority flip got right, and where it overshot.** That flip made the
> lattice upstream of the zone file, correctly: a physically impossible 78-socket lattice had
> passed review because the zone file was treated as locked. But it took **zone content**
> along with **lattice geometry**, and only the second belongs to code. The correct split —
> the same discriminator as `NP-HW-HUB-001` Rev 3 §4.5.1, generalised from firmware to all
> code:
>
> | Owns | Artefact | Changing it requires |
> |---|---|---|
> | **`sync-socket-map.ts`** | socket ids, count, row/col, x/y, parity — **the lattice** | re-tooling the inner bowl (a hardware fact) |
> | **`00-zones.npps`** | **every zone**, as an authored socket set — including the lobe-named ones | a human editing data |
>
> The generator keeps its **structural** checks on the zone file — every socket id exists,
> `"All"` covers every socket, aggregates are the union of their parts, no duplicates — and
> loses the **content** derivation. Structure is verifiable; anatomy is authored and then
> verified physically.
>
> **Consequences:** the `Lobe` type and the four constants leave `sync-socket-map.ts`; the
> `lobe` field leaves `socketMap.generated.ts` (7 app consumers follow, and `SocketPicker.tsx`
> should group by zone — strictly better, since user-defined zones then appear too); and
> `np_lobe_t` / `np_socket_geom_t.lobe` / `np_physical_loc_t.lobe` / `NP_GROUP_KIND_LOBE`
> leave firmware, which **OI-HUB-C14** already covers. Tracked as **ZONE-1** (§7).
>
> This also removes the model that produced the drift corrected on 2026-07-30 — three
> coexisting lattice generations, a stale midline list, and an Oz reference pointing at a
> mid-frontal socket. Each was a lobe/anatomy restatement kept in a second place.
>
> **Implementation status (this PR):** the generator, generated map and app consumers are
> DONE. Firmware is untouched and remains OI-HUB-C14 — `np_lobe_t`, `np_socket_geom_t.lobe`,
> `np_physical_loc_t.lobe`, `NP_GROUP_KIND_LOBE` and `np_module_map_predefined()` are all
> still present.


~~It also re-derives the eight lobe zones **and every aggregate union** from the
lattice and diffs them against `protocols/predefined/00-zones.npps`~~, with an
extra check that `"All"` covers every socket. **Direction of authority: skull
anatomy is upstream of the zone file** — when they disagree the zone file is
re-cut. *(⚠ Superseded by ZONE-1 above for zone CONTENT — that derivation and diff
are deleted; still correct for lattice GEOMETRY.)* (The previous rule was the
reverse, treating `00-zones.npps` as the locked artefact, which is how an
impossible lattice passed review.)

### 3.4 Scan-grounded geometry — the authoritative basis (2026-07-20)

§3.1–3.3 idealized the tiling surface (a skull, then an ellipsoid derived from
the Neuronic LIGHT *exterior* envelope minus a **guessed** 3 mm wall). Two 3D
scans of a physical reference helmet (Scaniverse LiDAR, metric) replaced the
idealization with measurement.

**The scans, and what each settled:**

1. **Exterior scan** (`HelmetNoPad`). A single-sided outer shell — verified by
   casting rays along the helmet axis (each crossed exactly one surface) and by
   mesh-boundary detection (open edges only at the crown, where it rested on the
   table). PCA recovered the helmet's own axes (it sat inverted, tilted 5.1°).
   Footprint 272 × 234 mm matched the published 273 × 226 to ~1.5%, **confirming
   the metric scale**. It also falsified the published 207 mm height: the helmet
   is **~157 mm rim-to-crown** — 207 mm was the packaging.

2. **Interior scan** (`HelmetInterior`). Captures the actual tiling surface —
   the clear inner window. Confirmed interior (single surface, radius 1–4 mm
   *smaller* than the exterior everywhere = the wall thickness). The Boa dial
   sits at the **back**, so **front = −ex** in the scan frame.

**Measured over-vertex geodesics on the real interior surface:**

| Quantity | Ellipsoid model (§3.1) | **Measured (scan)** |
|---|---|---|
| Nasion→inion arc | 404 mm | **465 mm** |
| Ear-to-ear arc, peak | 367 mm | **419 mm** |
| Rim→crown height | ~157 mm implied | **157 mm** ✓ |
| Vault surface area | 939 cm² | **~1370 cm²** (full mesh) |

The real surface is **~15% larger in every arc** than the envelope-minus-wall
ellipsoid — because that ellipsoid shrank a published *exterior* by a guessed
wall. Laying 40 mm hexes on the measured surface gives **~78–84 sockets**, not
54. Both the row construction and the area quotient agree at ~80.

**The tiling surface is the innermost (emitting-face) surface — the user's
clear-layer correction.** The reference helmet has a continuous clear inner
window; its radiating elements are embedded in a layer *behind* it (further from
the scalp), shining through. NeurOne mirrors this: a module's scalp-facing face
sits **no closer to the head than the clear window**, and the socket/body
projects outward into the shell. On a **concave** bowl, rigid hex prisms that
must present a continuous emitting field tessellate at their **innermost** faces
(they touch at the scalp side and splay into the roomy shell side, where gaps
are harmless). So the socket count is set by the scanned inner surface; module
and clear-layer thickness set the mechanical depth and the face-to-scalp dose
distance, **not** the count. (Verified: offsetting the tessellation surface
outward *increases* area ~2%/mm — thickness does not reduce the count on a
concave interior.)

**Socket lattice ≠ active surface (architecture, principal decision).** These
are now separated:

- The **physical socket lattice** is a full, regular, parity-alternating
  tessellation over the scalp vault (~80 sockets). Row widths must alternate
  parity or the tiles overlap (§3.2 rule); the v1 widths are
  `3 6 7 8 9 8 9 8 7 6 5 4`.
- The **active surface** is **software-defined**, enforced per-element through
  the existing two-level `(socket:element)` addressing. A boundary tile keeps
  its socket and the firmware **disables the low-order element_ids outside the
  chosen active surface**. Because alternate rows are offset half a module, any
  smooth boundary cuts through tiles; masking sub-module elements lets the active
  edge be smooth rather than stair-stepped by whole hexes. This is the same
  primitive as the zone element-type filter (§4a) — extended to a spatial mask.
- **Audio is preserved.** The lattice stops above the ears; the ear-adjacent
  boundary tiles are element-masked so the **over-ear planar-magnetic 40 mm
  drivers + mastoid [bone-conduction](GLOSSARY.md#bone-conduction)** (CLAUDE.md §3 modality 7) keep their space.
- **Active area ≥ Neuronic LIGHT.** The v1 active PBM surface is ~1040 cm²,
  above the Neuronic active vault (~500–650 cm² on the same shell) — a stated
  floor the active-surface boundary may not undercut.

**Firmware bound set to the full 7-bit major domain, 128 (committed).** The old
`NP_HEXMAP_MAX_SOCKETS = 64` was a guessed "physical ceiling" the scan disproved
(the surface holds ~80). It was briefly raised to 96 — but 96 is just a *different*
guessed margin, and it broke the firmware invariant that the socket bound spans
the entire addressable field (`MAX == 1 << SOCKET_BITS`), which the max-address
round-trip test relies on. Set instead to **128** = the full 7-bit major domain:
no arbitrary sub-ceiling to re-justify, the whole field is usable, the max socket
id is `0x7F`, and ~50 spare addresses are left for hardware extensions (audio
cups, [HRV](GLOSSARY.md#hrv)/VNS clip, intranasal probe, goggles) to share the same two-level
(socket:element) space. Runtime `n_sockets` (~80) is the actual count; 128 is the
addressing ceiling ([NVRAM](GLOSSARY.md#nvram) blob ~17.4 KB on the RT1062 [eMMC](GLOSSARY.md#emmc) Config partition,
~0.1% of it). Both invariants are committed host tests. See
`firmware/hub_control/include/np_module_map.h`.

**Status — v1 re-cut into the generated artifacts (REGEN-1, 2026-07-20), still
PROVISIONAL.** On explicit principal direction, `scripts/sync-socket-map.ts`,
`00-zones.npps`, and `socketMap.generated.ts` were re-cut from the scan-grounded
80-socket lattice (widths 3 6 7 8 9 8 9 8 7 6 5 4). The generator now derives the
lattice from the measured constants (nasion→inion 465 mm, ear-to-ear 419 mm,
rim→crown 157 mm, row pitch 34.6 mm, 40 mm module) — the ellipsoid/skull-axes
machinery is deleted. The artifacts are stamped **PROVISIONAL** throughout
(header banners, `_basis: scan-measured`, `NP_TILE_GEOMETRY` JSDoc): the
80-socket lattice, the lobe assignment, and the active/ear/rim boundary come from
a consumer-LiDAR scan plus tiling-margin choices, and the socket-to-10-20
registration is the open **REG-1** gate. These v1 figures are NOT locked. Still
open before this can be treated as final: (a) REG-1 10-20 registration fixing the
row/lobe boundaries against shell CAD; (b) the active-surface boundary set
deliberately from the audio-cup footprint and clinical coverage targets; (c) the
`active_surface` descriptor + firmware element-mask API (new work, ACT-2 — NOT
part of REGEN-1). The physical 80-socket lattice is what REGEN-1 delivered; the
active surface follows at ACT-1/ACT-2.

## 4. Two-level addressing + NVRAM element map (firmware — DELIVERED)

Implemented and verified in `firmware/hub_control/np_module_map.*` (147 host
checks as of 2026-07-29 — the long-stale "63" predated several rounds of coverage;
[Cortex-M7](GLOSSARY.md#cortex-m) `-Werror` clean; CI test #12). Summary:

- **HW address = (socket_id : element_id)** packed 7 + 7 bits. Socket ≥7 bits so
  addressing never binds before the 42-tile geometry ceiling (§3.1); element 7 bits covers
  the densest ~90-element tile. Sockets asymmetrically keyed → one mount orientation.
- **Power-on poll:** the hub polls every socket for module **[UID](GLOSSARY.md#uid) + health**; a
  module is re-inventoried (element-type list per minor address streamed into
  NVRAM) **only when its UID differs** from the one stored for that socket.
  Unchanged modules are never re-inventoried. Fail-closed on bad/oversized/absent
  inventory. *(Rev 9: how a module reports them is §4.1.)*
- **Resolution:** `(socket:element)` → ~~lobe/side/~~x-y/type. **Groups:** ~~8 predefined
  (L/R × frontal/temporal/parietal/occipital) +~~ user socket-sets + address-sets,
  each with an element-type include/exclude filter. Protocol authors manipulate
  individual elements or whole groups.
  > **⚠ SUPERSEDED (2026-07-29) — the 8 predefined lobe groups were never delivered
  > functionality, and are now RETIRED (OI-HUB-C14, closed).** Struck through above
  > rather than erased, per the marking-superseded convention.
  >
  > *Why they were never real:* `np_module_map_predefined()` / `NP_PGROUP_*` had **no
  > production caller**; there was **no production `np_socket_geom_t` table** in the
  > tree (the `lobe`/`side` fields were populated only by test fixtures); and
  > `scripts/sync-socket-map.ts` **emits no firmware C**, so nothing kept a firmware
  > lobe assignment in sync with `00-zones.npps`. Zone membership is **data**, owned
  > by the zone file, and it already reaches firmware correctly by the live path —
  > app compiles `00-zones.npps` → `NP_PROTO_TARGET_SOCKET_MASK` bitmap →
  > `np_protocol_socket_expand()` → `NP_GROUP_KIND_SOCKET_SET` (§4b). The firmware
  > lobe path was a second source of truth with no generator behind it, and would
  > have become a wrong-site-dose hazard the moment anyone called it after REG-1
  > re-cut the lobe boundaries.
  >
  > *What was actually removed:* `NP_GROUP_KIND_LOBE`, the `lobe`/`side` fields of
  > `np_group_query_t`, `np_pgroup_t`, `np_module_map_predefined()`, the
  > `lobe_side_matches()` helper, **and** the `lobe`/`side` fields of both
  > `np_socket_geom_t` and `np_physical_loc_t` — the fields went too, because the
  > ungenerated anatomical store was the hazard and the query kind was merely the one
  > path that read it. `x_mm`/`y_mm` are retained (simulator selection; metric
  > geometry does not go stale on a zone re-cut). Anatomical labelling has no home in
  > code at all — **ZONE-1** (§3.3) deleted the lobe derivation from
  > `sync-socket-map.ts` and the `lobe` field from `socketMap.generated.ts`, so a
  > socket is "frontal" only insofar as a human authored it into a zone named that
  > way in `00-zones.npps`. ZONE-1 names this firmware removal as its firmware share.
  > (`side` survives app-side as lattice structure — midline parity is a re-tool-only
  > hardware fact — and is absent here only for want of a firmware caller.)
  > Resolver properties that had been demonstrated via the lobe path (dedup, type
  > include/exclude, mask-0, overflow, inclusive-midline membership) were
  > re-expressed over `NP_GROUP_KIND_SOCKET_SET`, not dropped.
  >
  > The general rule that fell out: **firmware may hold a socket grouping only if
  > changing it requires re-tooling hardware** — true of cluster membership (inner-bowl
  > [FPC](GLOSSARY.md#fpc) routing), false of lobe membership (a data re-cut). See Rev 3 §4.5.1. The
  > inclusive-midline **zone-authoring** rule now lives in full in
  > `protocols/predefined/00-zones.npps`, which is the file it governs.
- **NVRAM:** CRC-32-protected serialize/load behind an injected [HAL](GLOSSARY.md#hal) (bad
  magic/version/CRC rejected). ~~Two integration seams remain: the module [I2C](GLOSSARY.md#i2c)
  `inventory_fn` and the Config-partition NVRAM HAL (OI-HEXMAP-01).~~ *(Rev 8:
  the HAL is built, `np_hexmap_nvram.c` over `np_cfg_store` — `NP-FW-NVRAM-001`
  Rev 11 §4.2.1 — and a restored record answers nothing until the power-on poll
  confirms its UID, `REQ-LFS-02`. One seam remains: the module I2C
  `inventory_fn`, OI-HEXMAP-02.)* *(Rev 9: `inventory_fn` built, §4.1. What
  remains is the call sites, OI-HEXMAP-03.)*
- **Privacy:** module UID is a component identifier (SHDR-class); nothing is [UHDR](GLOSSARY.md#uhdr).

### 4.1 How a module reports its UID and elements (Rev 9, closes OI-HEXMAP-02)

Every tile type carries a driver [MCU](GLOSSARY.md#mcu) (`NP-HW-HEXTILE-001` **D-3**), so identity is a
register read on every type, with no UID [EEPROM](GLOSSARY.md#eeprom) and no `ZONE_ID` ladder
(`NP-DRV-SHELL-002` §5.1.4). The tile register map (`NP-FW-PBM1064-001` §5.1,
`0x00`–`0x0D`) has no identity registers, so the hub defines them here. **This is the
hub's half of the contract. `OI-HEXTILE-07`'s on-module firmware spec must implement it
byte for byte.** The block starts at **`0x40`**, clear of `0x00`–`0x0D` and of the PD
readback registers **D-4** adds after them. The tile auto-increments the register
pointer across it:

| Offset | Bytes | Field | Rule |
|---|---|---|---|
| 0 | 1 | format | `0x01` |
| 1 | 8 | UID | factory-written; never all-`0x00` (the map's "empty") or all-`0xFF` (a floating bus) |
| 9 | 1 | `elem_count` | 0 … 128 (`NP_HEXMAP_MAX_ELEMENTS`) |
| 10 | n | `elem_type[n]` | `np_elem_type_t`, in `element_id` order |
| 10+n | 4 | [CRC-32](GLOSSARY.md#crc) | [IEEE 802.3](GLOSSARY.md#ieee-8023) reflected, little-endian, over bytes 0 … 9+n (the blob's implementation, `np_hexmap_crc32()`) |

The block describes the part, not its state, so it is immutable and a repeated read
returns the same bytes. At most 142 bytes, so one transaction reads it. **Health is not
in the block.** It is the `STATUS` register (`0x00`), read on every poll.

**How the hub reads it** (`np_hexmap_inventory.c`, over the socket-indexed
`np_pbm_hal_i2c_read()`). The poll reads only the 10-byte header and `STATUS`, and
passes both to `np_module_map_apply_poll()`. That is what keeps an unchanged module from
being re-inventoried. Only when the header names a UID new to the socket does the
`inventory_fn` re-read the whole block from offset 0. It accepts the block only if:

1. the CRC holds, and the format byte inside it is `0x01`;
2. it names the **same UID and count as the header** the poll is about to store. A module
   swapped, or a UID mis-read, between the two reads would otherwise have another
   module's element types stored under its UID, and PBM and [tES](GLOSSARY.md#tes) targets are resolved
   from those types;
3. every element type is one this image knows. An unknown type **rejects the module
   whole**. It is not mapped to `NP_ELEM_NONE`, because that record would be cached
   under the UID and never re-inventoried after a hub update that knows the type, and
   `check_placement()` cannot reason about a type it cannot name.

**Every failure leaves the socket empty**, including a socket that held a module on the
last pass: an I2C error, a bad format, a reserved UID, an oversized count, a CRC or
cross-read mismatch. A socket the hub cannot read never keeps answering from its old
record.

**Topology.** The seam is socket-indexed (`NP-HW-HUB-001` §9.2). Whether the target HAL
tunnels through a cluster controller (HUB §5.2) or drives **D-7**'s LPI2C/PCA9548A tree
with UID-derived addresses is `OI-HUB-C15`'s decision, and nothing here changes with it.
Under D-7 the hub must read this UID *before* the module has its dynamic address. That
is a transport-layer question for `OI-HUB-C15` and `OI-HEXTILE-07`, not a change to the
block.

**What is not built (OI-HEXMAP-03).** No production code calls the poll yet. Three things
are missing:

- a production `np_socket_geom_t` table, because `scripts/sync-socket-map.ts` emits no
  firmware C (§4 above);
- a driven I2C seam. On today's target image `np_pbm_hal_i2c_read()` is the simulated
  stub in `firmware/pbm/src/np_pbm_hal.c`, which refuses any read past register `0x0D`,
  so the header read fails and every socket would be applied as empty. That fails
  closed;
- the Config block device (#340), without which `restore()` and `persist()` have no store.

**Verification.** `np_hexmap_inventory_tests` has 49 checks against the real
`np_module_map` and simulated tiles, run under [ASan](GLOSSARY.md#asan) and [UBSan](GLOSSARY.md#ubsan). They cover: first sight,
no re-inventory across polls, swap, removal, a read fault on a present module, a corrupt
block, a swap between the header and block reads, an unknown type, reserved UIDs, the
full 128-element block, an unwired socket, and a restored record confirmed by the poll
without a re-inventory. **Falsified:** 10 mutants, each removing one guard (UID/count
binding, CRC, block format, header format, type check, all-`0x00` UID, all-`0xFF` UID,
count cap, the fail-closed apply on a read fault). Each one fails at least one check.

### 4b. Protocol wire format carries sockets (NP Hub Protocol v2 — DELIVERED)

The addressing layer above landed ahead of the wire format that feeds it, so
until now `app/web/src/lib/hubCompiler.ts` still compiled every cranial command
down to the retired five-bit zone-module slot mask (`0x1F` / `0x07` / `0x18`).
The lattice, the named zones in `00-zones.npps`, and the `(socket:element)`
scheme all stopped at the app boundary. **Protocol v2 closes that gap.**

- **Command header 12 → 14 bytes**, adding `target_kind` + `target_len`. Each
  command carries an optional variable-length TARGET BLOCK between the header
  and `params[]`. `NP_HUB_PROTO_VERSION` was `0x0002` here. *Rev 7:* it is now `0x0001`, and this layout is
  part of v1 (`NP-FW-HUB-001` Rev 13 §4.5). The reason is the same one given here: no shipped fleet to stay compatible with.
- **`NP_PROTO_TARGET_SOCKET_MASK`** — a 16-byte socket bitmap, one bit per
  socket, LSB-first, 0-based to match `np_hex_addr_t`. Sized to
  `NP_HEXMAP_MAX_SOCKETS` (128, the full 7-bit domain), *not* to the count of
  sockets this shell wires (80 on the current scan-grounded lattice, and it has
  already moved once from 78), so a lattice re-cut needs no wire revision.
- **A bitmap, not an address list — this is the load-bearing choice.** Under the
  inclusive membership rule a midline socket is in BOTH hemisphere zones of its
  lobe, so a protocol naming "Frontal Left" and "Frontal Right" names sockets 1,
  5 and 13 twice. A list carries the duplicate to the driver: double J/cm² on the
  same module. In a bitmap the duplicate cannot be expressed, so the dedup
  guarantee stops depending on every producer remembering it.
- **`slot_mask` → `slot_id`.** v1 addressed slots with a `uint8_t` mask and
  dispatched by `(slot_mask >> slot) & 1`, so **slots 8–16 could not be named at
  all** — the [VNS](GLOSSARY.md#vns) clip, intranasal probe, [cervical VNS](GLOSSARY.md#tcvns) and every [T2](GLOSSARY.md#t2) unit were
  unreachable. That is why the compiler sent every non-PBM modality to `0x01`,
  i.e. zone slot 0, i.e. the PBM driver. Each remaining slot is one device, so
  the header now carries a plain slot index (or `NP_HUB_SLOT_NONE`), and the
  parser rejects a retired zone slot, an out-of-domain slot, an unknown target
  kind, a target length that disagrees with its kind, and a slot id on a
  socket-addressed command.
- **`np_mod_stim` ([BES](GLOSSARY.md#bes)/tACS + [tDCS](GLOSSARY.md#tdcs)) got slots — and had to be fixed to use them.**
  Its externs were declared in the registry but it had no probe-table entry, so
  `np_mod_reg_get()` never returned it and nothing ever called it. Added as slots
  17/18 (appended, so no existing slot number, safety-enable bit, or probe index
  shifts). Registering it exposed two latent defects in the never-executed
  driver: `state_for_slot()` ignored its `slot` argument and returned the BES
  state for both slots, and `detect()` discriminated on `NP_HUB_SLOT_EEG + 1`, a
  slot the driver was never assigned. Left alone, a tDCS command would have taken
  the BES branch — DC priming parameters reinterpreted as an AC waveform at the
  same offsets. Both now switch on the slot; parameter lengths are checked for
  exact struct size rather than "at least".
- **Parser hardening beyond the target block.** The body must now be EXACTLY
  consumed (a `cmd_count` that under-counts silently dropped the tail, and the
  tail of an interval protocol is its STOP commands), and `start_ms +
  duration_ms` may not wrap uint32 (a wrapped auto-stop deadline can land on the
  runner's "no stop pending" sentinel 0, discarding the duration).
- **UHDR no longer records a dropped command as delivered.** `dispatch_command()`
  reports whether it dispatched, and `mods_active_mask` is set only when it did —
  otherwise a session in which every socket-addressed command was dropped would
  have written a dose record asserting PBM ran. Module faults now record on
  `s_ctx.abort_reason`, which the session-end block previously overwrote.
- **Handoff to the map:** `np_protocol_socket_expand()` turns a parsed bitmap
  into the ascending `uint16_t` socket array `np_group_query_t` wants for
  `NP_GROUP_KIND_SOCKET_SET`, so a compiled target feeds
  `np_module_map_resolve_group()` directly.
- **Retired selectors are gone, not retained-and-refused.** `zones: all|front|rear`,
  numeric `zones: [n, ...]` and `custom_zones` no longer parse in any component —
  removed from `PBMTranscranialParams`, `nppsParser.ts`, `hubCompiler.ts` and the
  iOS `NPPBMTarget`. There are no existing users, so nothing needs to keep reading
  them; should a corpus of old files ever need moving, that is a one-shot
  conversion tool, not a permanent parser branch. `zones` now has exactly two
  forms (named zone refs, `clinician_selected`), and the web resolver's `never`
  check makes a third a type error rather than a silent fall-through.

  They were never auto-migrated, and the reason is worth keeping on record: two
  documented meanings conflicted and the consequence was wrong-site dosing. v1's
  `front` mask was `0x07` = frontal L/R **plus parietal L**, while `00-zones.npps`
  named "Frontal" (frontal only) as the equivalent; and `nppsParser.ts` documented
  numeric `custom_zones` as 0-based while `00-zones.npps` documented them as
  1-based. Any conversion tool must resolve that ambiguity by asking, not by
  guessing. See OI-HUB-SOCKET-02.

Verified: `np_protocol_tests` (56 host checks) + `np_mod_stim_tests` (21 checks),
full firmware host suite **18/18**; `np_protocol.c`, `np_session_runner.c`,
`np_module_registry.c` and `np_mod_stim.c` Cortex-M7 `-Werror` clean.
`hubCompiler.test.ts` (41 checks against the real `00-zones.npps`, including a
per-modality params-length table pinned to the packed `sizeof()` of every
firmware param struct), app suite **199/199**, `tsc --noEmit` clean. The stim
tests were regression-checked against the pre-fix driver: 11 of 21 fail.

## 4a. Module-type taxonomy

All tiles share **one size and one mechanical mold**; a "type" differs only by
**element population** on the identical footprint. The firmware auto-inventories
whatever is plugged (`np_module_map` UID-change poll), so type count is a
cost/inventory decision, not a firmware constraint. Only the four cranial-scalp
modalities are tiles; intranasal, [auricular VNS](GLOSSARY.md#tavns)/HRV, audio, and visual goggles
are separate accessories (not tiles).

> **The tile interface is tier-common, and must stay so (2026-09-23).** `OI-TACSDRV-06` is decided
> (`NP-REG-UPG-001` Rev 2 §7.0). A T1 owner reaches T2 by buying a new unit, and **the tiles they
> bought carry over to it**. So every T1 tile type must inventory and run on a T2 socket, and a change
> to the socket (mechanical, electrical, or the `np_module_map` inventory and UID protocol) is made to
> both tiers or to neither (`REQ-UPG-03`). One mould and one socket tool make this true mechanically.
> The requirement binds the firmware and every later socket revision, starting with P-6's 19 → 20
> contacts (`OI-MMSOCK-12`). **The reverse does not hold.** A **T2-D** tile in a T1 unit's socket must
> be refused (`REQ-UPG-01`), because the socket's type-agnosticism is exactly what would otherwise
> let a T1 unit be upgraded piecemeal. **The module UID stays out of [SHDR](GLOSSARY.md#shdr) uploads until `OI-UPG-07`
> closes**, because a UID seen on two devices links them.

> **1064 nm on hold, 1170 nm no longer a tile, since 2026-12-30 (decision log, 2026-12-30).** This note covers the whole of §4a;
> the text it changes is kept as it was.
> - **T1-C (1064 nm) is on hold.** It is out of the home range for now and is not offered. The type stays reserved, its
>   socket fit and its limits are kept, and it may return. SMART-1 below stands. Builds, standard maps and depth zones
>   described here that use T1-C are on hold with it.
> - **T2-D is retired in place as a tile type.** A separate applicator delivers 1170 nm, not a socket module, and it
>   needs a specification of its own, which does not exist yet.
> - **`REQ-UPG-01` is unchanged and keeps its full force:** a home unit never enables 1170 nm, whatever carries the
>   laser. A T2-D tile in a home unit's socket must still be refused.

### T1 — three tile types

| ID | Type | Elements | EEG | Covers |
|----|------|----------|-----|--------|
| **T1-A** | Base PBM | 660–670 + 808–830 nm [LEDs](GLOSSARY.md#led) + PD1/PD2 + [NTC](GLOSSARY.md#ntc) | no | PBM transcranial (bulk scalp coverage) |
| **T1-B** | EEG / electrode | **two Ag/AgCl electrodes: one recording-only, one dual-rated** (P-6) + 660/808 PBM (reduced count for pod clearance) + PD + NTC | yes | EEG on either electrode; **[tACS](GLOSSARY.md#tacs) on the dual-rated electrode only, and only where its pod fits the per-phase ceiling** (P-1); PBM at electrode sites. **T1 tDCS, and tES a pod cannot carry, run on pads outside the lattice** (P-1) |
| **T1-C** | 1064 smart PBM **(reserved, not offered: on hold since 2026-12-30)** | 660/808/**1064 nm** LEDs + on-module driver (ATtiny402 + [FETs](GLOSSARY.md#fet)) + [InGaAs](GLOSSARY.md#ingaas) PD1/PD2 + NTC | no | premium deep PBM (three-tier depth stack) |

**Decisions baked in (flag to change):**
- **T1-B carries two electrodes, one recording-only and one dual-rated** (P-6, and
  P-1 for what the dual-rated one may deliver; [the principal](GLOSSARY.md#the-principal), 2026-09-23,
  `NP-FW-MMSOCK-001` §3.8, §7.2). Still no separate stim-electrode type is needed.
  (T1 EEG is currently [semi-dry](GLOSSARY.md#semi-dry-electrode) [hydrogel](GLOSSARY.md#hydrogel); adopting dual-rated Ag/AgCl for T1 is the
  enabling decision.)

  | | Was | Is | Cause |
  |---|---|---|---|
  | Electrodes per T1-B | one, dual-rated, recording EEG *and* delivering BES/tACS/tDCS | **two**: one recording-only, one dual-rated (P-6) | one contact cannot record and stimulate at once (`NP-FW-MMSOCK-001` §3.4); two electrodes let a tile record on one while the other stimulates |
  | T1 tES through the lattice | all of BES/tACS/tDCS | **tACS only, on the dual-rated electrode, where its pod fits the 40 µC/cm² per-phase ceiling** (≳ 8–10 Hz at 1 mA). **T1 tDCS runs on pads outside the lattice** (P-1) | no T1-B pod can carry any shipped tDCS protocol under the 150 mC/cm² session ceiling (`NP-FW-MMSOCK-001` §3.6.2). No frequency rule is added: the [safety MCU](GLOSSARY.md#safety-mcu)'s per-phase ceiling, checked against the pod's own area, refuses the rest |
  | Socket | 19 contacts | **20**: the second electrode's conductor `ELEC_REC`, under the existing shared shield (`NP-HW-HEXTILE-001` §7.2, `NP-DRV-SHELL-002` §5.1.4) | the recording-only electrode needs its own conductor; the shield is shared |

  **The socket change is made on both tiers** (`REQ-UPG-03`, note above). Two things
  stay open: the 20th pad's position in the array (`NP-HW-HEXTILE-001` HT-DRC-22, in
  CAD), and whether the clamp can seat 20 contacts one-handed (`NP-HW-EEGNET-001`
  `OI-EEGNET-20`, `NP-DRV-SHELL-002` `OI-SHELL2-03` (b)). The T1 tES pads have no
  specification yet (`NP-FW-MMSOCK-001` `OI-MMSOCK-11`, `NP-ART-001` `OI-ART-11`).
- **T1-B keeps base 660/808 PBM** (reduced LED count around the pods) so PBM
  coverage stays continuous at electrode sites, rather than an electrode-only tile
  that leaves PBM dead spots.
- **T1-C carries no EEG.** Deep 1064 PBM *at* an electrode site would need a **4th
  type (EEG + 1064)** — deferred as a "grow-to-4" option, built only if the 1064
  zones and EEG sites actually overlap.

**Allocation — EEG only where it's needed.** The type split exists *precisely so
EEG is not in every module.* Putting EEG in every module would put an electrode
(and its spring pod + Ag/AgCl) at every one of the 30 sockets — unnecessary
cost, and it eats LED area everywhere. Instead:

- The **majority of sockets take T1-A** (base PBM, no EEG) for bulk scalp coverage.
- **T1-B is placed only at electrode positions** — the T1 EEG montage
  (Fp1/2, F3/4, C3/4, P3/4 ≈ 8 sites) plus any tACS site where a pod fits the
  per-phase ceiling (P-1: T1 tDCS sites are pads outside the lattice, not T1-B). NOTE
  §3.2: at 40 mm the Fp row holds a single tile, so Fp1/Fp2 share socket 1 —
  an open item against REG-1.
- **T1-C** goes only at the sockets chosen for 1064 depth (protocol-defined, not capped at a fixed count — see §4a SMART-1).

Representative T1 build: **~8–9 × T1-B** (8 neurofeedback sites + Oz when visual
stim is used) **+ the balance in T1-A**, with T1-C substituted at the configured
depth zones. (High-density EEG or extra tACS sites are just more T1-B placements —
a configuration choice, no new type. Extra T1 tDCS sites are more pads, P-1.)

### T2 — one additional tile type

| ID | Type | Elements | Reuses / notes |
|----|------|----------|----------------|
| **T2-D** | 1170 nm deep-PBM laser **(retired in place as a tile type 2026-12-30: a separate applicator delivers it)** | 1170 nm laser diode + [TEC](GLOSSARY.md#tec) + laser driver | new type (laser ≠ LED) |
| — | qEEG-21 / [HD-tDCS](GLOSSARY.md#hd-tdcs) 4×1 / 21-ch clinical tACS | dual-rated Ag/AgCl electrodes | **reuse T1-B** at higher density; wet-gel vs semi-dry is a consumable, not a type |
| — | [TMS](GLOSSARY.md#tms) focal coil; cervical VNS | — | **non-tile** special applicators (too large / off-scalp) |

**Net: T1 = 3 tile types (grow-to-4); T2 = +1 (T2-D).** Cost-optimal working set
≈ 3 (T1) and 4 (T2). Accessories (nose/ear/audio/goggles + TMS coil + neck VNS)
are separate hardware in every case.

> **Since 2026-12-30 (decision log, 2026-12-30):** T1-C is reserved and not offered, and T2 adds no tile type, so the types to build
> for now are T1-A and T1-B. T1-B's own future is not settled here: it depends on the soft EEG net, if Clinical agrees.

### Mixed insertion + placement validation

Tiles are **type-agnostic**: any type (T1-A/B/C) inserts into any socket — same
size, same mount, orientation-only key (no type keying). Identity is split —
**socket = position** (fixed major address from the geometry map) and
**module = type** (self-reported on insertion via UID → element inventory). So the
helmet always knows what is where with no manual setup; `np_module_map` rebuilds
the map on any change and the bone-conduction announce states position + type
("Frontal-left, EEG connected"). Seal, power, and clamp are identical across
types, so mixing does not affect IP or power.

> **2026-12-30 (decision log, same date):** the clamp named here is replaced by a catch on every module, the same on
> every type, so the sentence holds for seal, power and catch.

**Software placement check (DELIVERED).** Because sockets don't enforce type,
safety-critical and montage requirements are checked in software against the live
inventory — `np_module_map_check_placement()` (firmware, host-tested). Each
requirement is "socket S must hold an element in `type_mask`"; the call returns the
list of unmet sockets so the app can guide the user to fix the placement.

**Protocol ↔ module-map matching.** The check generalizes into the run-gating
model: every protocol carries a **required module map** — one specifier per socket,
either **DONT-CARE** or a **subset of allowed module types** (a `type_mask`;
DONT-CARE = all-types mask, i.e. that socket is simply omitted from the check). A
protocol is **runnable only if the inserted modules match its map** (`check_placement`
passes for every non-DONT-CARE socket). NeurOne ships **standard maps** (All-T1-A;
the standard T1-A/T1-B mix; deep-PBM with T1-C zones; …) and users may **define
their own**. The app enables/disables protocols by matching each protocol's map
against the current insertion — you can only run protocols whose map matches what
is currently inserted. The safety presence-gates below (Oz, tES montage) are
mandatory sub-cases folded into every relevant protocol's map. **OTA-extensible:**
as new module types are introduced, [OTA](GLOSSARY.md#ota) updates extend the set of valid type
specifiers (and can push new/updated standard maps), so existing protocols keep
matching and new ones can require the new types. The firmware primitive already
expresses a map as an array of per-socket `type_mask` requirements.

**Safety presence-gates (firmware enforces before modality enable — SW-1):**
- **Visual stim → EEG element at Oz.** The photoparoxysmal halt (<200 ms, §4.2)
  needs an Oz electrode, and **Oz is NOT in the 8-ch neurofeedback montage** — so a
  visual-stim build needs a T1-B at Oz — **socket 74** in the shipped 80-socket lattice
  (`00-zones.npps`; *corrected 2026-07-30 from "socket 30 in the derived lattice (§3.2)"*,
  which was the retired 30-socket lattice — socket 30 is now mid-**frontal**, so the gate
  named the wrong site). See the §3.2 Oz caveat: 74 is the nearest midline occipital
  address, not one centred on Oz. Visual stim is blocked unless
  `check_placement({Oz, EEG|DUAL})` passes. Firmware does **not** hardcode this number —
  `np_module_map_tests.c` uses a symbolic `SOCK_OL` — so the defect was confined to the
  documents, but both instances were safety text.
- **tES (BES/tACS/tDCS) → electrodes at all montage sockets** (anode + returns;
  HD-tDCS 4×1 = 5) before enable.
- The T1-B electrode is typed `NP_ELEM_DUAL_ELECTRODE`, so it satisfies both EEG
  and tES requirements.

**Smart-socket coverage — DECIDED 2026-07-28 (SMART-1).** T1-C (1064) needs the I2C
bus + switchable-gain [TIA](GLOSSARY.md#tia). **Decision: every socket is I2C/TIA-capable — full
coverage, not a subset.** Rationale: NeurOne's research mission ([SBIR](GLOSSARY.md#sbir) trials,
IRB-approved custom studies, the [research suggestion portal](GLOSSARY.md#research-suggestion-portal) — CLAUDE.md §6.3)
depends on being able to place any current or future [smart module](GLOSSARY.md#smart-module) type at any
socket for arbitrary montage/protocol design, not just the subset that happened to
be wired smart at tooling freeze. A subset-coverage design would permanently
constrain which sockets any future smart module type (not just T1-C) can occupy —
a decision baked into the shell/Hub [PCB](GLOSSARY.md#pcb) tooling, not reversible by a later firmware
or protocol change. Full coverage removes that constraint at the cost of socket
PCB/BOM complexity (below).

**No type-differentiating mechanical key — corrected 2026-07-28.** An earlier
version of this document said T1-C "carries a distinct mechanical key," which
directly contradicted §4a's own placement-validation model just above:
"any type (T1-A/B/C) inserts into any socket — same size, same mount,
orientation-only key (no type keying)." That was a leftover from the retired
per-slot architecture (`NP-TOOL-ZM-SM-001`'s F-SM-03, a physically distinct
smart-module key body ≥2.0mm wider on the lateral face, sized specifically to
block insertion into a Hub PCB slot that lacked the TIA gain switch). SMART-1
removes the hazard that key existed to prevent — with every socket I2C/TIA-capable
by design, there is no "wrong socket" left to key against, for T1-C or any future
smart module type. **Downstream effect:** this also removes the need for
`OI-SM-SHELL-01` (the retired plan's shell Rev 2 with dual base/smart slot-cutout
geometry per zone position) — a single universal socket cutout is sufficient, one
less shell tooling revision. Type identity is established entirely by module
self-report at insertion (UID → element inventory via `np_module_map`), not by
mechanical exclusion. If a *new* hardware-safety hazard from mis-insertion is ever
identified for a future module type, it should be solved the same way SMART-1
solved this one — make every socket capable — rather than reintroducing a
type-differentiating key.

**Cost + architecture — now designed: see NP-HW-HUB-001 Rev 3 (`docs/np_hw_hub_001.md`).**
Every socket (not five) needs I2C bus access and a switchable-gain TIA stage. Hub PCB
Rev B sized this for **five** zone slots (one PCA9546A covering 4 channels plus one
GPIO-muxed fifth), which does not scale. Rev 3's finding is that the binding constraint
is **interconnect, not mux count**: Rev 2 is a star in which every socket's analog *and*
digital lines terminate at the hub — ~11 conductors × 80 sockets ≈ **880 conductors**
through the §5.3c posterior blind-mate boss, plus 160 TIA channels and 80 `GAIN_SEL`
[GPIO](GLOSSARY.md#gpio). A deeper I2C mux tree fixes address collision and leaves all of that intact.

Rev C therefore moves the termination point: a **distributed cluster-controller tier**
on the inner bowl, one small board per **8 sockets** (`ceil(n/8)` boards; 10 at n=80,
16 max — and 16 × 8 = 128 = the full 7-bit `NP_HEXMAP_SOCKET_BITS` domain). Each board
carries one PCA9548A (I2C isolation, exact 8-channel fit), one 16:1 PD current mux into
**one shared switchable-gain TIA** (so the DG2788A count is per-cluster, not per-socket,
and gain is set per *sample* from live UID inventory with **zero hub GPIO**), and the
per-socket LED drive. The hub sees only a differential multi-drop bus.

Two consequences that matter to this brief:
- **The Hub PCB no longer encodes the socket count at all** — no per-socket footprint,
  net, or `n_sockets`-derived constant. **REG-1 can move the lattice anywhere in 30–128
  sockets without a hub re-spin**; only inner-bowl cluster boards move.
- **PD1/PD2 ratio accuracy improves.** Both PDs of a socket now pass through the same
  mux, Rf, op-amp and [ADC](GLOSSARY.md#adc), so gain error is common-mode and cancels in the ratio — the
  discriminant the fouling-vs-aging detection rests on. Rev 2's ≤0.5% per-slot PD1/PD2
  matching requirement disappears.

**Cost:** ~$6.34 per cluster board. `ceil(n/8)` is the **capacity floor**, not the board
count: it assumes every board is filled to its 8-socket capacity, which no real partition
achieves. **The board count equals the *cluster* count**, because NP-HW-HUB-001 Rev 3 §4.4
puts one cluster-controller board per mechanical cluster and the board is **capacity-8, not
exactly-8** — one universal SKU covers a 7-tile flower, an 8-tile patch, or a 3–6-tile
partial boundary cluster at identical cost (no 7-channel I2C switch or 14:1 analog mux
exists to buy instead). The two partitions are therefore deliberately *aligned*, not merely
similar, and the cost scales with cluster count:

| Basis | Boards at n = 80 | Tier [BOM](GLOSSARY.md#bom) |
|---|---|---|
| `ceil(n/8)` capacity floor — **not achievable** | 10 | $63.40 |
| CLUSTER-1 flower, no symmetry constraint | 12 | $76.08 |
| **CLUSTER-1 + SYM-1 (current decisions) ★** | **18** | **$114.12** |

So the figure for the committed design is **$114.12 at n = 80**, plus ≈**+$1.09** net on the
hub PCB itself — against ~$67 for naively scaling Rev 2. The architecture is still the
buildable one (~100 conductors across the parting plane instead of ~880) and the hub still
encodes no socket count, but **the cluster tier is no longer cost-comparable to Rev 2**; it
is ~1.7× it. This has NOT been netted against the retired 5-zone-module drive electronics
already inside the $405 [Home Standard](GLOSSARY.md#home-standard) BOM (OI-HUB-C08). Derivation of 18: §5.4a SYM-1 and
NP-HW-HEXTILE-001 §8.2.1.

**PBM dose islands (accepted).** T1-B has ~half the LED count (pod clearance), so
electrode sites deliver less PBM. Per-tile PD metering stays accurate (the J/cm²
claim is intact — each tile meters itself); firmware may compensate within the 25%
duty / 42 °C limits, or accept the mild non-uniformity (PBM is already ±15–25%).

**10-20 registration (gate — REG-1).** T1-B inserts anywhere but is only *useful*
at 10-20 positions, so the socket lattice must place sockets at (or within
tolerance of) each required site — 8–9 for T1, ~19 scalp for T2. The ±12 mm pod
travel + EEG placement tolerance give margin, but the lattice can't be a naïve
uniform grid and the registration must be verified against the coverage/bezel
budget (§3).

## 5. Two-layer shell + the EMF seam (detailed)

### 5.1 Why two layers

Tiling the interior removes the interior real estate the module clamp mechanism
used to occupy — a mechanism on the tiled face would leave coverage gaps. So the
clamp moves OFF the interior. But a mechanism that pierces the [EMF](GLOSSARY.md#emf) stack (5-layer when written; 4-layer since 2026-09-23)
punches an aperture in the shield. The resolution is a **two-nested-bowl shell**:

> **⚠ Replaced 2026-12-30 (decision log, same date): one shell, with a light socket frame screwed inside it.** The two
> nested bowls, the four latches and the labyrinth seam of §5 are the fallback if the test piece fails. The shielding
> figures below are design targets, as before, and have not been measured for either design.

- **Outer bowl = the complete EMF envelope.** The full passive stack lives on its
  INNER face, unbroken: [CFRP](GLOSSARY.md#cfrp) outer (30–50 [dB](GLOSSARY.md#db) RF) · 0.2 mm [mu-metal](GLOSSARY.md#mu-metal) L2 (15–25 dB
  ELF magnetic) · palladium-polyester L3 (40–60 dB RF) · ~~carbon-loaded absorber
  L4~~ (**deleted 2026-09-23**, `REQ-CAV-04`, with the bowl re-lofted 3 mm inward; number retired). The [Helmholtz cancellation](GLOSSARY.md#helmholtz-cancellation) coils mount here too. This bowl is NEVER opened
  for a module swap.
- **Inner bowl = the module carrier.** It holds the keyed sockets, the module
  **cluster clamps** (§5.4a — one actuator per cluster of tiles, on its OUTER,
  gap-facing face), the [fluxgate](GLOSSARY.md#fluxgate-magnetometer) sensors, and the tiled module field on its
  interior (scalp-facing) face. It **nests inside** the outer bowl.
- The two bowls **clamp together for use** and **separate for module replacement.**

### 5.2 The key insight — the split is not a cut in the shield

Because the passive shield is entirely on the outer bowl and the inner bowl nests
**inside** it, the module carrier lives within the Faraday envelope. The
layer-parting plane is therefore a **mechanical** seam between the shielded outer
bowl and the unshielded inner bowl — **not an aperture through the passive
shield.** The module cluster clamps sit in the inter-bowl gap and are reached by
unclamping the bowls; **they never pierce the shield.** Module swaps never touch
shielding.

### 5.3 The seams that still need real engineering

Four electromagnetic details survive and must be designed:

**(a) Parting-plane / rim slot.** The two bowls meet around the helmet mouth. To
keep this from acting as a slot antenna, the **outer bowl overlaps the inner
bowl's rim with a labyrinth lip** (a ≥2× overlap fold), so there is no
line-of-sight aperture from outside to the modules. Target: any continuous
residual slot ≤ **λ/20 at 6 GHz ≈ 2.5 mm** (the upper [Wi-Fi 6](GLOSSARY.md#wi-fi-6) band bounds the
external RF concern; the headset's own radios live in the hub, not here). A
conductive elastomer bead along the lip closes the residual gap.

**(b) Shield-to-ground bond across the parting plane.** The outer shield must stay
referenced to hub/system ground — this is what makes it a **driven EEG shield**
(the shell is bonded to the [DRL](GLOSSARY.md#drl) output today). With the shield on the outer bowl
and the DRL electronics on the inner-bowl/hub side, that reference has to cross
the parting plane. It is carried by **hard-gold-plated beryllium-copper spring
fingers (or conductive elastomer) at the four clamp latches**, target contact
resistance **≤50 mΩ**. Hard gold resists the fretting/oxidation that would
otherwise raise the bond impedance over clamp cycles.

**(c) Sensor / coil harness crossing.** The active cancellation splits across the
seam by design: **fluxgate magnetometers on the inner bowl** (near the scalp,
where they must sense the field the wearer experiences) and **[Helmholtz coils](GLOSSARY.md#helmholtz-coil) on
the outer bowl** (with the passive shield). Both route to the hub controller via a
**standalone blind-mate boss at the posterior-center** (occiput centerline, NOT a
latch), mated automatically as the bowls draw closed and seated by the flanking
PL/PR latches. Decoupling the connector from the clamp pattern is deliberate — a
blind-mate feature only has to mate on closure; it should not dictate latch count.

> **★ DECIDED 2026-09-20 (principal direction) — BOSS-1: the posterior blind-mate boss projects
> OUTWARD, and only as far as it needs to.** A **local emboss** of the outer bowl at the occiput
> centreline, its planform the boss footprint and its depth the **minimum** the blind-mate stack
> requires (contact wipe + lead-in chamfer + the ±0.4 lateral / ±0.5 Z tolerance). **Not a round
> number, and not a global allocation.**
>
> **What it buys.** The inter-bowl Gap is **decoupled from the boss entirely**. Under `FLUSH-1`
> (§5.4a) *travel* had already left the Gap's requirement list; **`BOSS-1` removes the last local
> feature that could have set it**, so the assembled Gap now falls to the **closed** lever footprint
> and the labyrinth lip alone. At **0.0385 m²K/W per millimetre** on the largest single outward
> thermal term, that is the whole of `FLUSH-1`'s prize unlocked (`NP-EMC-CAV-001` §8.5, §8.6.3).
>
> **Why outward is nearly free here, and it is not special pleading.** `NP-HELMET-GEOM-001` §2
> already records that **"coil formers add local thickness only"** on this bowl — local outward
> thickness variation is an **existing** feature class, not a new one. And §5.3(c) sites the boss
> *"where the internal harness gathers near the occiput (Boa arch / neck attach)"*, the bulkiest part
> of the assembly.
>
> **Three constraints bind it, and none is a blocker:**
>
> 1. **Stay inside the existing exterior volume.** The emboss is free only while it hides within the
>    Boa-arch / neck-attach envelope already there. Break that envelope and it stops being a local
>    detail and becomes a new exterior feature, with the industrial-design and `NP-HW-FITOVER-001`
>    consequences that implies.
> 2. **Do not intersect a Helmholtz coil former.** `NP-HELMET-GEOM-001` §174 makes former geometry
>    **fixed, because calibration depends on it** — and that calibration is the coil-drive → field
>    transfer function which `hardware-detail.md` §4.3's **D1** identifies as Layer 2's *decisive*
>    dependency, re-run per configuration by `REQ-EMI-11`. A former is a **keep-out**, not an
>    obstacle: route the emboss around it, or re-fix and re-calibrate the former deliberately.
> 3. **The mu-metal forming cost is real and is now measured.** Drawing mu-metal over a local dome
>    **work-hardens it**, and it **cannot be re-annealed after lamination** to [PETG](GLOSSARY.md#petg) and CFRP — so the
>    emboss trades Gap millimetres for a local permeability dip in the one layer **D3** depends on.
>    **That cost is largely sunk** (this boss is already the *one aperture* of `NP-DRV-SHELL-002`
>    §4.3, so continuity is interrupted here regardless, and the accepted treatment — a mu-metal
>    chimney collar — is itself a projection). **`OI-THCOOL-06` is reopened against exactly this**
>    and is **BLOCKING on MECH-1 cutting the boss**; `BOSS-1` is what makes that measurement needed
>    rather than merely advisable.

> **★ FLUXGATE SITING — stated once, here (2026-09-23, `OI-EMCCAV-11`, GitHub #404). This paragraph
> owns where the fluxgate magnetometers are; every other document cites it rather than restating it.**
>
> 1. **The sensor body is on L1, the inner bowl, inside `NP-HELMET-GEOM-001` §2's "Inner-bowl socket
>    wall + FPC channel" radial station. It is never in the inter-bowl Gap.** *"Near the scalp"* in
>    (c) above is **comparative** — inner bowl rather than outer, for §5.3.1's reason (*"sensors sample
>    where the brain is"*). It does not put the sensor at the scalp face, which the tiled module field
>    occupies. Every source that sites the body agrees: §5.1, §5.3.1, §5.7; `NP-HELMET-GEOM-001` §2,
>    §3.2, §4; `NP-DRV-SHELL-002` §4.3 and `REQ-EMI-10`; `NP-HW-EEGNET-001` §5.4. **The only contrary
>    statements** are `completed-decisions.md` §221 (line 221 of that log) and `NP-THERM-COOL-001` §6.9.1.
>    Both come from the same 2026-08-31 gap-pad analysis, and both cite **this** section for a claim it
>    never made.
> 2. **So the fluxgates do not contribute to the Gap.** Only a **radial** obstruction sets the Gap
>    (`OI-EMCCAV-09`), and the body sits inboard of it.
> 3. **No magnetic keep-out envelope is specified, and this document does not specify one.** The
>    record has no keep-out radius, volume or planform clearance. It also has no sensor part, package,
>    count or site pattern that one could be derived from. Every fluxgate protection in force is a
>    **material** rule, not a **geometric** one: `REQ-EMI-10` (no conductive addition to L1 without
>    re-qualification), `REQ-NET-04` (the net), and `NP-THERM-COOL-001` §6.9.1 (the gap pad must be
>    electrically insulating and non-magnetic). **A keep-out, if one is ever set, is a planform
>    exclusion.** It cannot set the Gap's radial dimension. It can only cap gap-pad coverage
>    (`OI-THCOOL-15`, `OI-EMCCAV-12`, GitHub #405). **Whether one is needed is left open as the rest
>    of `OI-EMCCAV-11`, an EE decision.** The two readings and what each does to pad coverage are in
>    `NP-EMC-CAV-001` §8.6.1.
> 4. **Condition on item 1: the siting is recorded, but the fit is not verified.** No fluxgate part is
>    selected, so nobody has checked whether a 3-axis sensor fits the 2.0–2.5 mm station. If it does
>    not fit and protrudes gap-ward, it becomes a **local** radial Gap contributor at its sites, and item
>    2 must be revisited. This check rides with the rest of `OI-EMCCAV-11`.

**(d) Magnetic (mu-metal) continuity.** Magnetic shields leak at butt-joints. The
mu-metal L2 stays **entirely on the outer bowl, unbroken**; the inner bowl carries
**no** magnetic layer, so there is no mu-metal seam to leak. (This is the reason
all shielding is consolidated on one bowl rather than split between them.)

### 5.3.1 Rationale: coils on the outer bowl, fluxgate sensors on the inner bowl

The obvious objection is that a cancellation coil placed on the inner carrier
would sit closer to the brain (more field per amp). That is true and it loses —
the split assigns each element to the layer its physics wants. Sensors sample
where the brain is (inner); the actuator wants to be a stable, uniform, separated,
enclosing structure (outer). Five reasons the coils go outer:

1. **Uniformity, not proximity, is the requirement.** Cancellation must null the
   field roughly uniformly across the whole brain volume — a large *enclosing*
   coil (outer) puts the brain in its uniform-field region; a near coil (inner)
   cancels locally and steeply, cleaning one electrode while worsening another.
2. **The coil is co-designed with the mu-metal as one magnetic circuit.** The
   high-permeability mu-metal (outer bowl) shunts and reshapes any nearby coil's
   flux. A coil *inside* that shell (inner bowl) has its field distorted before it
   reaches the brain and becomes hard to calibrate; co-locating passive shield +
   active trim on the outer bowl keeps them a single characterized subsystem.
3. **On the inner bowl the coil sits on top of what it cleans.** The inner carrier
   holds the EEG electrodes, tES drivers, and their µV-sensitive FPC leads. A
   dB/dt source millimeters away injects its drive current and switching harmonics
   (plus notch/TMS-gated transients) straight into the recording it exists to
   protect. Separation decouples the field generator from the pickup.
4. **The inner bowl is the handled/opened/serviced layer.** Cancellation is a
   calibrated loop assuming a fixed coil-drive→field transfer. The outer bowl is
   never opened; its coil geometry stays fixed. The inner bowl gets unclamped and
   levered, so its geometry drifts clamp-to-clamp — a poor home for a precision
   actuator.
5. **Three-axis coils are bulky and compete for tiling real estate.** Three
   orthogonal coil pairs weaving through the serviceable inner bowl would either
   steal element coverage (the redesign's whole point) or add thickness and a heat
   source at the scalp (42 °C limit). They build cleanly into the fixed outer shell.

Reconsider an inner-side trim coil only if *module-generated* fields (stim
currents, LED drivers) prove to dominate over external ELF — but those are killed
at the source by the existing adaptive stim-frequency notch and TMS-gated
cancellation, not by relocating the Helmholtz pair.

### 5.4 The clamp mechanism

- **Four layer-clamp latches, symmetric:** anterior-left, anterior-right,
  posterior-left, posterior-right — a four-corner clamp. All seated at the rim
  **between** the ear (audio) and neck attachment zones so they don't collide
  with those accessories. They reuse the recessed-lever concept (flush when
  closed, no snag).
- **Why this pattern and not a kinematic three-point, or a front-center layout:**
  the parting-plane conductive gasket must stay uniformly compressed all the way
  around the rim for the RF/ground seal to hold — a flange-seal problem, not a
  rigid-body location problem. The symmetric four-corner pattern **brackets both
  the front-center and back-center spans** with even L/R and front/back force
  (least bowl distortion), and AL/AR flank the 5-position forehead bridge instead
  of colliding with it on the centerline. It is strictly better placement than an
  anterior-center + posterior-center layout, which triple-covers the (already
  PL/PR-bracketed) back-center while under-serving the front. The mild
  over-constraint of four points is absorbed by the compliant bowls + gasket.
- The **blind-mate sensor/coil connector is a standalone posterior-center boss**
  (§5.3c), NOT a latch — sited where the internal harness gathers near the occiput
  (Boa arch / neck attach) and seated by the flanking PL/PR latches.
- Each latch integrates the ground-bond spring fingers (§5.3b) so clamping the
  bowls simultaneously closes the shield-to-ground bond.
- **Residual weak points (verified, not asserted — see EMF-3, §7):** the two
  **side spans over the ears** get no rim latch (ear zones forbid it) and the
  **back-center span between PL/PR** has no dedicated latch. Both must be shown
  above the gasket seal-compression threshold by the line-pressure map; if
  marginal, the fix is lip/gasket stiffening (or a temporal-wing lateral latch for
  the sides / restoring a posterior-center latch for the back), not more corner
  latches.

### 5.4a Module cluster clamps (not per-module levers)

> **⚠ This section is replaced 2026-12-30 (decision log, same date) and kept in place as the record.** Each
> module now has its own catch: it is pressed in by hand, and a tool releases it. `CLUSTER-1`, `SYM-1`, `CONTIG-1`,
> `FLUSH-1` and `PLATE-1` lapse as clamp rules. How the boards are grouped electrically, and how many there are, is not
> decided by that entry.
>
> **Open, not loosened:** the promise of 1 N or less to take a module out (`DI-USE-02`, `DI-PERF-24`) is not met by the
> catch on paper (33 N calculated). [HFE](GLOSSARY.md#hfe) and Safety decide it.

A lever *per module* does not scale: at 30 tiles (up to 42 at the small-hex
ceiling) you get 30–42 mechanisms in the inter-bowl gap — mutual interference,
short lever arms, and
a huge moving-part count (each lever = spring + pin + detent = a failure point).
Instead the modules are clamped in **clusters**, one actuator per cluster.

- **Cluster unit from the hex lattice:** the natural super-cell is the **7-hex
  "flower"** (1 center + 6 neighbors) → 30 tiles ≈ **4 clusters**; the smaller
  **3-hex triad** → ~9–10 clusters. (So total actuators ≈ 4 corner layer-latches +
  4–10 cluster clamps, vs 4 + 30–42 with per-module levers — a 4–10× reduction.)

  > ### ⚠ THESE ARE 30-SOCKET-LATTICE FIGURES. DO NOT QUOTE THEM FOR THE SHIPPED LATTICE.
  >
  > **`4`, `9–10` and `4–10` above are counts for the RETIRED 30-socket lattice**
  > and are retained only because the *ratio* argument they support (one actuator
  > per cluster beats one lever per module) is what this bullet exists to make.
  > **They do not rescale** — NP-HW-HEXTILE-001 Rev 1 carried "4–10" across to the
  > shipped ~80-socket lattice and sized the safety-MCU VLED switch count, the I2C
  > pull-up count and the cluster-board BOM off it before the error was caught
  > (corrected in that document's Rev 2, 2026-08-04).
  >
  > **The count for the shipped 80-socket lattice is 18** — six forced midline
  > clusters plus six lateral mirror pairs, provably minimal under CLUSTER-1 +
  > SYM-1 + CONTIG-1. Derivation: the SYM-1 block below and NP-HW-HEXTILE-001
  > §8.2.1. Diagram: `docs/diagrams/np_hextile_cluster_map.svg`.
  >
  > Also note the **3-hex triad is excluded by CLUSTER-1** (decided below), so
  > "~9–10 clusters" describes a rejected option, not a live alternative. Any
  > surviving "3–7 tile" phrasing means *partial flower (3–6) up to full flower
  > (7)*, not a triad.

- **⚠ `CLUSTER-1` replaced 2026-12-30 (decision log, same date):** there are no clamps to group. The text below is the record.
- **★ DECIDED 2026-07-30 (principal direction) — CLUSTER-1: the 7-hex flower is
  the cluster unit wherever the lattice allows one; where a full flower does not
  fit, use a PARTIAL flower.** Not a larger patch, and not a triad. The governing
  reason is mechanical: **the flower minimizes the cluster's longest dimension**,
  and both the clamp-plate stress and the assembly's stored curvature scale off
  that dimension. The flower is the *most compact possible* 7-tile group (7 is the
  centered-hexagonal number), so any 8th tile must attach on the perimeter and
  necessarily lengthens the shape.

  Computed at W = 40 mm (circumradius a = 23.09 mm) against the curvature median
  R_m = 87 mm, by the same sagitta method that yields this brief's own 3.1 mm
  single-tile dome depth (§3.1):

  | Cluster | Longest span | Arc subtended | Dome depth (sagitta) |
  |---|---|---|---|
  | single tile | 46.2 mm | 30.8° | 3.12 mm *(brief: 3.1 mm ✓)* |
  | **7-hex flower ★** | **122.2 mm** | **89.2°** | **25.1 mm** |
  | 8-tile (flower + 1) | 161.8 mm | 136.8° | 55.0 mm |

  **Consequences of the 1.32× span increase an 8th tile forces:**
  - **Clamp-plate bending stress ×1.75**, beam-mode deflection **×2.32**,
    plate-mode (distributed load) deflection **×3.07**. Plate deflection is the
    one that matters: §5.4a's per-module spring plungers exist *because* "a rigid
    plate over a curved cluster could not seat evenly", so plate compliance is
    precisely the failure the design is guarding against. Tripling it attacks the
    mechanism's premise.
  - **Breakage risk from end-to-end lever action** — a longer plate is a longer
    lever arm on the outermost tile and its socket during a throw or a mis-seat.
  - **Stored curvature more than doubles** (25.1 → 55.0 mm dome depth), so a
    cluster sub-assembly is far bulkier to package, stock and ship.
  - **An 8-tile patch subtends 136.8° of the curvature sphere — over a third of it.**
    A rigid clamp plate over that much dome is arguably marginal rather than merely
    suboptimal, and it is a direct hazard to the ≤1 N one-handed input-force intent
    (RISK-22) because plate stiffness must rise to compensate for the span.

- **⚠ `SYM-1` replaced 2026-12-30 (decision log, same date):** it lapses as a clamp rule. Its electrical reasons below are not reopened here. The text below is the record.
- **★ DECIDED 2026-08-04 (principal direction) — SYM-1: the cluster partition is
  MIRROR-SYMMETRIC about the sagittal midline.** Every cluster is either
  self-symmetric (centred on a midline socket) or one of a left/right mirror pair.
  This constrains *which* sockets group together, not the cluster unit — CLUSTER-1
  is unchanged.

  **Consequence — the count is forced, and it is not the one the peer documents
  carry.** A cluster containing a midline socket must equal its own mirror image,
  so its centre must be self-mirror, i.e. **on** the midline. Only odd-width rows
  carry a midline socket (§3.2: sockets **{2, 13, 29, 46, 62, 74}**) and a flower
  spans only rows *r*−1…*r*+1, so each midline cluster holds exactly one of them —
  **six midline clusters, forced, absorbing exactly 30 sockets.** The residual 50
  sockets form two mirror-image lateral bands of 25; exhaustive search over all
  flower/partial-flower covers gives a minimum of **6 clusters per band**.

  | Constraint set | Clusters at n = 80 | Cluster-tier BOM |
  |---|---|---|
  | CLUSTER-1 only (what NP-HW-HUB-001 Rev 3 §4.4 and NP-DRV-SHELL-002 §7.1 carry) | 12 | $76.08 |
  | **CLUSTER-1 + SYM-1 ★** | **18** *(6 midline + 6 mirror pairs; provably minimal)* | **$114.12** |

  **SYM-1 costs 6 clusters and ~$38.** It is worth stating why that is accepted
  rather than traded away: the cluster is simultaneously the **safety cut domain**
  (NP-HW-HEXTILE-001 D-8) and the **I2C segment** (D-7). An asymmetric partition
  would make a per-cluster safety cut asymmetric across hemispheres, and would
  split the inclusive-midline zone-membership rule (§4.5.2 — a midline socket
  belongs to BOTH hemisphere zones of its lobe) across two bus segments. Every
  lateralized protocol in the tree — [EMDR](GLOSSARY.md#emdr) L/R alternation, bilateral montages,
  hemispheric PBM targeting, and the `NP-OPT-PSF-001` §4 lateralization model in
  which a midline module is exactly 50/50 by symmetry — assumes the L/R structure
  the hardware partition should therefore preserve.

- **⚠ `CONTIG-1` replaced 2026-12-30 (decision log, same date):** there is no clamp arm to reach a petal. The text below is the record.
- **★ DECIDED 2026-08-04 (principal direction) — CONTIG-1: a cluster's petals must
  form a CONTIGUOUS ARC around its centre.** No **pendant petal** (a petal whose
  only in-cluster contact is the centre, with foreign sockets on both flanks).
  Dropping *outer* petals per CLUSTER-1 gives this for free; only a
  count-minimising search violates it, and the first computed 18-cluster partition
  did — four pendant petals (sockets 27, 31, 77, 80).

  **The reason is the clamp plate, not the tiles.** Tiles are independent modules
  in independent sockets and are not structurally coupled to one another, so the
  cluster's structural member is the §5.4a clamp plate. The plate cannot bridge a
  gap, because the gap socket belongs to a **different cluster whose plate is
  actuated independently** — so it must reach a pendant petal on a cantilever arm
  **40 mm** long, necked to at most **23.09 mm** (one hex edge, W/√3) where it
  crosses the tile boundary, following **2.33 mm** of dome. That arm (a) is far
  more compliant than the plate body, so its plunger seats at lower force and
  defeats this section's "individual, controlled force" property exactly there;
  (b) carries a re-entrant notch on the sole load path; and (c) must withdraw
  through a corridor between two *seated, foreign* modules against the ±0.4 mm
  lateral / ±0.5 mm Z blind-mate tolerance — a snag path whose failure modes are
  breaking the arm or levering a neighbouring module out of its socket.

  **Note this defeats the metric CLUSTER-1 optimised without breaking its stated
  rule.** CLUSTER-1 rejected the 8-tile patch on clamp-plate bending stress
  (×1.75) and plate deflection (×3.07), measured via the cluster's *longest
  dimension*. A pendant cantilever is a worse **local** plate defect than that, but
  it does not lengthen the cluster, so it is invisible to that metric. CONTIG-1
  closes the gap between the rule and its reasoning.

  **Cost: none.** The four pendant petals were resolved by reassignment to an
  adjacent cluster that already touches them — 73→C16, 75→C18, 27→C8, 31→C9 —
  leaving 18 clusters, mirror-symmetric, max size 6, zero pendants.

  Realised cluster sizes are **3–6 tiles**; full 7-flowers are largely unavailable
  under SYM-1 because the residual lateral bands are only 2–3 sockets wide. This
  does not weaken CLUSTER-1 (the flower remains the unit and the compactness
  argument above is untouched) but it does mean the *typical* cluster is a partial
  flower, not a full one. Diagram and derivation:
  `docs/diagrams/np_hextile_cluster_map.svg`, NP-HW-HEXTILE-001 §8.2.1.

  **⚠ Peer documents are not yet updated** — NP-DRV-SHELL-002 §7.1 provisions 12
  tail connectors (16 positions, which 18 exceeds), NP-HW-HUB-001 §6.3 sizes
  DG2788A at 10, and the MECH-2 table below priced 12. **Both corrected 2026-08-18 — `NP-HW-HUB-001` Rev 5 reads 18 DG2788A and the MECH-2 table now carries the 18-board design figure as its own row; OI-HEXTILE-14 is closed.** Was tracked as
  **OI-HEXTILE-14**.

  **Partial flowers at the boundary.** The socket lattice is set by §3.4 geometry;
  clusters group whatever sockets exist. Where the lattice edge cannot host a full
  flower, drop outer petals rather than reshaping — a partial flower keeps the same
  ≤122 mm envelope, the same plate family, the same actuator, and (per
  NP-HW-HUB-001 Rev 3 §4.1) the same capacity-8 electrical board. Note this is a
  *cluster grouping* decision and is independent of active-surface element masking
  (ACT-1/ACT-2), which concerns which elements on an existing socket emit.

  **Robust to the electrical BOM.** This argument is purely mechanical, so it does
  not move if the cluster-board cost changes — which matters, because that BOM is
  currently under revision (NP-HW-HEXTILE-001 Rev 1 moved the driver and TIA
  on-module; see NP-HW-HUB-001 Rev 3 §11 OI-HUB-C15).
- **⚠ Cluster size is no longer a purely mechanical tradeoff (2026-07-29).**
  NP-HW-HUB-001 Rev 3 §4.4 puts **one electrical cluster-controller board per
  mechanical cluster**, and recommends the two be the same thing. The board is
  **capacity-8, not exactly-8** — a 7-tile flower populates 14 of 16 mux channels
  and 7 of 8 I2C channels on the identical board at the identical cost, because no
  7-channel I2C switch or 14:1 analog mux exists to buy instead. So **one universal
  cluster-board SKU covers a flower, an 8-tile patch, or a 3–6-tile partial boundary
  cluster** — the same "standardize the sold part, not the geometry" move this brief
  makes for the tiles themselves, applied one level up. Consequence for MECH-2: board
  count, hence cluster-tier BOM, is driven by cluster *count*, so **smaller mechanical
  clusters are now materially more expensive**:

  | MECH-2 cluster | Boards at n=80 *(no symmetry constraint)* | Tier BOM | Boards at n=128 | Fits 32-controller bus? |
  |---|---|---|---|---|
  | 3-hex triad | 27 | **$171.18** | 43 | **No** — exceeds the 5-bit address strap |
  | **7-hex flower ★ recommended** | **12** | **$76.08** | 19 | Yes |
  | 8-tile patch | 10 | $63.40 | 16 | Yes |
  | **↳ 7-hex flower under CLUSTER-1 + SYM-1 + CONTIG-1 — THE DESIGN FIGURE** | **18** | **$114.12** | re-derive | **Yes** — 18 of 32 segments, 14 spare |

  > **⚠ Disposition, decided 2026-08-18 (OI-HEXTILE-14): the table is KEPT, with the
  > design figure added to it as the last row — it is not corrected in place, and the
  > annotation is not left to carry the correction on its own.**
  >
  > Correcting the flower row to 18 would destroy what the table is *for*. The three
  > original rows compare **cluster units against each other** under one fixed
  > assumption (no symmetry constraint), and that comparison is what MECH-2 needed:
  > the triad is the expensive option, the 8-tile patch buys its saving with less
  > regular geometry. Overwriting one row with a figure derived under a *different*
  > assumption would make the column incomparable while still looking like a
  > comparison — the failure mode worth avoiding here.
  >
  > But leaving the correction in prose alone had already failed once: this is exactly
  > how `NP-HW-HUB-001` and `NP-DRV-SHELL-002` came to size hardware off 12 and 10.
  > **So the design figure now sits in the table, in the same column, one row down.**
  > **Still do not size hardware off the first three rows** — they are a pre-SYM-1
  > comparison, retained as the reasoning behind CLUSTER-1, not a bill of materials.
  > (Per-board cost is separately void — `NP-HW-HUB-001` §8's banner — so $114.12 is
  > the right *count* at a rate that is still being recosted under OI-HUB-C15.)

  The triad is now the expensive option at 2.2× the flower. The 8-tile patch saves
  $12.68 at n=80 but is not a centred-hex super-cell, buying that saving with less
  regular clamp-plate geometry. Aligning also gives short symmetric FPC tails from a
  centroid-mounted board (matters — the PD lines are current-mode analog and must be
  guarded from LED drive), clean per-cluster "module absent" reporting on clamp
  release, and board + clamp + sockets as a single [FRU](GLOSSARY.md#fru). **MECH-2 still owns the
  decision** (curvature span, plate seating, [HFE](GLOSSARY.md#hfe) formative); Rev 3 only prices it.
- **Mechanism:** one **over-center lever-throw clamp per cluster** — a push/pull
  toggle latch (NOT a twist cam; see accessibility below) — drives a **clamp plate
  carrying a spring-loaded plunger per module.** Throwing it closed compresses every
  plunger → all N modules seated with *individual, controlled force* despite the
  dome curvature; the over-center geometry gives high mechanical advantage near
  close (low one-handed input force) and a positive latched state; releasing it
  lifts the plate → modules pop on their own ejector springs. The per-module
  plungers are the key — a rigid plate over a curved cluster could not seat evenly.
- **This removes the lever-arm floor on hex size** (that was a per-module
  small-lever artifact): the size floor is now bezel + element embedding only (§3).
- **Tradeoff (small):** swapping one module releases its whole cluster (3–7 tiles
  loosen). They don't fall out — the inner bowl faces up when the helmet is open and
  gasket friction holds them; lift out the one you want and re-clamp.
- **A loose module is self-detected:** an unseated tile fails its contact/inventory
  poll → shows "not present" in `np_module_map` → the placement/protocol-map gate
  (§4a) disables any protocol that needs it. A cluster-closed sensor is cheap
  insurance but not strictly required.
- **Accessibility — carries the RISK-22 intent, and likely improves on it.** The
  eject lever existed to serve Parkinson's H&Y II–III / post-stroke hand weakness
  (≤1 N, tool-free). Clustering *can* be a net gain — fewer/larger targets than
  many small recessed levers; **ejector springs make extraction near-zero-force**
  (the module self-presents); and re-throwing the one actuator **auto-reseats the
  whole cluster via the plate + plungers**, replacing N precise placements with one
  coarse action; swaps happen with the helmet off on a surface. But it is a
  requirement, not automatic — the actuator MUST be: a **large easy-grip control**
  (palm/hook, not a fingertip pinch); a **push/pull over-center lever throw — NOT a
  twist cam** (twisting defeats weak grip / limited forearm rotation / tremor);
  **low input force via mechanical advantage** (the RISK-22 low-force intent
  restated as input force, not per-module extraction); **one-handed**, large
  forgiving target, clear open/closed state. **Validate by HFE formative** (5 subjects, Parkinson's
  H&Y II–III / post-stroke) — the NP-TOOL-ZM-001 OI-4 eject-lever study re-pointed
  at the cluster actuator.
- **⚠ `FLUSH-1` replaced 2026-12-30 (decision log, same date):** there is no cluster lever. The text below is the record.
- **★ DECIDED 2026-09-20 (principal direction) — FLUSH-1: the cluster lever is FLUSH when closed,
  and it throws ONLY with the bowls separated.** Two halves, and the second is a statement of fact
  this document already implies without drawing the consequence.

  **(a) The lever never moves in the assembled state.** §5.2 above: *"The module cluster clamps sit in
  the inter-bowl gap and are **reached by unclamping the bowls**."* §5.1: the levers are on L1's outer
  face, exposed by releasing the four corner latches. §5.5: *"During a module swap the bowls are open."*
  **So the lever's swept volume is a bowls-OPEN volume. It is not an assembled-state requirement.**

  **(b) Therefore the lever must be flush — or sub-flush — in its closed position**, within the
  3.0–4.0 mm of L1 outer-face features, and must retain there. This is a new binding requirement on
  the `MECH-2` actuator: the over-center throw already gives a stable closed detent, so flushness is a
  packaging constraint on the closed geometry, not a new mechanism.

  > **What this corrects.** `NP-HELMET-GEOM-001` §2 allocates the inter-bowl gap as
  > *"**inter-bowl clamp travel** + blind-mate boss + labyrinth lip"* at **5–7 mm**. Under FLUSH-1 the
  > first term is **not an assembled-state requirement at all** — travel happens when the bowls are
  > apart, and the gap is closed only after the lever is home. **The line item is mis-named, and the
  > 5–7 mm was never derived from anything.** What actually sets the assembled gap is the **closed**
  > footprint of the lever, the labyrinth lip, the fluxgate sensors on this bowl (§5.3.1), and the
  > blind-mate boss — and the boss is **a standalone posterior-center feature** (§5.3c), so it
  > constrains the gap **locally at the occiput**, not across the vault. A locally-relieved gap — deep
  > at the boss, shallow over the lattice — is available and was not previously on the table.
  >
  > *(**Corrected 2026-09-23, `OI-EMCCAV-11`:** the fluxgate sensors are **not** a Gap contributor.
  > They sit inside L1's socket-wall station, inboard of the Gap, per §5.3(c)'s fluxgate-siting
  > paragraph. The list above was already superseded by `BOSS-1` and `NP-EMC-CAV-001` §8.7. It is kept
  > as written, in the tense of its date.)*

  **Why this matters far beyond the clamp.** The inter-bowl gap is **stagnant air at 0.23 m²K/W — 56 %
  of the entire outward thermal path and its single largest term** (`NP-THERM-COOL-001` §2). At
  k = 0.026 each millimetre of gap is worth **0.0385 m²K/W**, so **narrowing it 2 mm recovers more than
  deleting the entire Layer 4 absorber** (0.077 vs 0.075), and 3 mm recovers **0.115**. Against
  §6.1's sealed-recirculation proposal (0.23 → 0.067, recovery 0.164) narrowing reaches **~70 % of the
  prize with no motor, no power draw and no moving part inside the sealed cavity.** The two interact
  rather than compose — a narrower gap is a smaller volume at higher flow resistance to stir — so they
  must be traded, not stacked. **Dimensioning the assembled gap is `MECH-2`'s, and it is now the
  largest unclaimed thermal lever in the document set.**

- **⚠ `PLATE-1` replaced 2026-12-30 (decision log, same date):** there is no clamp plate. The text below is the record.
- **★ DECIDED 2026-09-21 (principal direction) — PLATE-1: the clamp plate POCKETS over the cluster
  controller components.** Its seated plane is set by its **land areas**, not by the tallest part, so
  the closed-state Gap stack is **max(component plane, plate plane)** rather than their **sum**.

  **What it buys.** With `PCB-1` (0.80 mm, `NP-DRV-SHELL-002` §3.2) the component plane is
  0.80 + 1.45 = **2.25 mm**, and the Gap floor lands at **2.75–3.25 mm** (clearance 0.5–1.0) against
  a *summed* stack's ~3.55 mm — **0.031 m²K/W**, on top of `PCB-1`'s 0.0077.

  > **⚠ And it spends plate section exactly where this section says not to.** The `CLUSTER-1`
  > derivation above caps the cluster at 7 tiles because an 8th raises **plate-mode deflection
  > ×3.07**, and calls that *"the one that matters"* — the per-module spring plungers exist because
  > *"a rigid plate over a curved cluster could not seat evenly."* **Pocketing removes section**, and
  > the plate already carries **34.2–57.0 N** across 19 contacts on a 6-tile plate (`NP-DRV-SHELL-002`
  > §5.1.5); P-6's 20th contact makes it **36.0–60.0 N** (`OI-MMSOCK-12`; whether that is
  > one-handed-achievable is open, `OI-SHELL2-03` (b)). **The pocket geometry must not spend the
  > margin the 7-tile cap bought.**
  >
  > **✅ The mitigation is taken: `BOARD-1` (principal direction, 2026-09-21,
  > `NP-DRV-SHELL-002` §3.2) sites the controller board at the cluster's PAN-FACING EDGE, on the
  > cluster's own mirror axis — not at its centroid.** At the plate **edge** the bending moment is
  > minimal, so the pocket costs nearly nothing; **where the board falls into the inter-tile gap, no
  > pocket is needed at all.** Three further constraints select the same position — shortest tail to
  > the PAN, less `REQ-EMI-06` loop area (linear in feed length), and `SYM-1` preserved without an
  > exception clause. **Ribbing remains the fallback and is no longer the expected case.**
  > `OI-EMCCAV-13` **closed on the structural question**; the residual is a **planform packing
  > conflict with the cluster-clamp bosses**, which also want the inter-tile gaps.

- **Optional alignment:** cluster boundaries may align to the lobe *zones* of
  `00-zones.npps` (a frontal-left cluster ≈ the "Frontal Left" zone), but are ultimately set by
  geometry/curvature — final cluster size is decided with the lattice work (§7
  REG-1 / MECH-2).

### 5.5 Layer-closed interlock (safety + EMF integrity)

A **Hall/contact sensor on each of the four latches** reports closed/open. The
safety architecture **refuses to enable any modality unless all four report
closed** — analogous to the existing goggle-lift Hall cutoff. Consequences:

- Every active session runs with the full passive shield intact AND the active
  cancellation available (fluxgates + coils connected).
- During a module swap the bowls are open and shielding is degraded — but no
  session can run in that state, so the degraded-open condition is never live.

### 5.6 Monitoring + service

- The **ground-bond contact resistance is trended in SHDR**; a rising trend flags
  shield/bond degradation, reusing the existing fleet EMF-attenuation monitoring
  (§5.1/§4.3 of CLAUDE.md). This is device-condition data — no user biology.
- The **conductive parting-plane gasket is a replaceable/tethered service part**
  (conductive elastomer takes compression set over clamp cycles).
- Prototype acceptance: measured attenuation with bowls clamped must **meet or
  exceed the single-shell baseline (≥35–45 dB ELF magnetic, ≥40–60 dB RF)** — the
  redesign may not regress the shielding claim.

### 5.6.1 `EMF-1` test plan — the fixture and the sweeps that ride it

> **Added Rev 5 (2026-09-24, `OI-EMCCAV-04`, GitHub #401).** Before this revision `EMF-1` was defined
> only by the §7 gate row and the acceptance bullet above. `NP-EMC-CAV-001` §7 specified four cavity
> sweeps to ride its fixture (`EMF-1a`–`EMF-1d`) and `NP-THERM-COOL-001` `OI-THCOOL-06` a fifth
> (`EMF-1e`), but none had been written into the plan they ride. This subsection is that plan. A sixth sweep,
> **`EMF-1f`** (the foam-fitted comparison), was added by principal direction on 2026-09-24. **It is
> a plan, not a procedure, and it records no result: `EMF-1` has never run.** Instruments, probe
> positions, calibration, cable entry and data format belong to the test procedure, which does not
> exist yet.

**The article under test is the as-designed stack, not the one `NP-EMC-CAV-001` §7 was written
against.** Every sweep runs with both bowls clamped, all four latches reporting closed (§5.5) and the
posterior boss mated. Every sweep except `EMF-1f` also runs on the **4-layer passive stack as designed
since 2026-09-23**: CFRP, mu-metal
L2, Pd-polyester L3, port filters L5. There is **no Layer 4 station, and the outer bowl is re-lofted
3 mm inward** (`REQ-CAV-04`, `NP-EMC-CAV-001` §8.2). The re-loft moves the conductor onto the face the
foam used to present. So the **23–29 mm** air/dielectric region that `NP-EMC-CAV-001` §2 and §4
computed the modes over is unchanged, and so is `REQ-CAV-00`'s 420 MHz – 3 GHz band.

**§7 specified `EMF-1a` as *absorber fitted vs. absorber removed*, and only the removed half still
describes the design.** The fitted half returns as **`EMF-1f`**, on a separate article (principal
direction 2026-09-24; below). Re-stated against the deleted stack, the sweeps no longer measure
what Layer 4 contributed. What they measure is more useful: **whether the enclosure that will actually
ship meets `REQ-CAV-02` without the layer.** A pass on `EMF-1b`/`EMF-1c` is what lets `REQ-CAV-04`'s
justification be stated as **measured** rather than analysed. A prototype outer bowl built to the
pre-re-loft geometry, with the station left empty, puts the conductor at 26–32 mm. That shifts the
modes, so it is **not** the as-designed article, and any result from one says so.

| ID | Setup | Range | Measures | Pass criterion — and what it traces to |
|---|---|---|---|---|
| **`EMF-1`** | Bowls clamped vs. the single-shell baseline | Not yet specified | Shielding attenuation | ≥ single-shell baseline (≥35–45 dB ELF magnetic, ≥40–60 dB RF), per the §5.6 bullet above: the two-bowl redesign may not regress the CLAUDE.md §4.3 claim. **Unchanged by this revision; its method is still unwritten** |
| **`EMF-1a`** | **Empty cavity** (no phantom), DUT unpowered. S₂₁ between two small probes inside the closed assembly | **300 MHz – 6 GHz** | Frequency of each resolvable mode, and its Q from the −3 dB width. This is the **bare-wall Q** of the as-designed enclosure | **None: characterisation only.** `REQ-CAV-02` is defined with a head phantom fitted, and the empty cavity is a bench/FAI state that no session occupies (`NP-EMC-CAV-001` §6.3). The result is used three ways. **(1)** Coupling proof: `EMF-1b`/`EMF-1c` use the **same probes, positions and calibration**, so a mode that resolves here and not there was damped, not missed. **(2)** Its Q replaces the analysed **409** in `REQ-CAV-02`'s dB equivalence (26.2 dB = 20·log₁₀(409/20)); the Q ≤ 20 criterion itself does not move. **(3)** The 3–6 GHz data go to `OI-EMCCAV-06` (GitHub #402) |
| **`EMF-1b`** | As `EMF-1a`, with a **57 cm tissue-equivalent head phantom** fitted ([IEC 60601-1-2](GLOSSARY.md#iec-60601-1-2) / [IEEE 1528](GLOSSARY.md#ieee-1528) class; mid-range, as `NP-EMC-CAV-001` §6.2) | **300 MHz – 6 GHz** | Whether the modes `EMF-1a` resolved still resolve, and Q_L for any that do | **420 MHz – 3 GHz: no mode with loaded Q > 20 (`REQ-CAV-02`).** A mode `EMF-1a` resolved that does not resolve here counts as over-damped and passes. §6.3 predicts exactly that (Q ≈ 1.3). **3–6 GHz: recorded, not judged.** `REQ-CAV-00` ends at 3 GHz, so no requirement exists there to pass or fail; setting one is `OI-EMCCAV-06`'s job |
| **`EMF-1c`** | As `EMF-1b`, at **52, 57 and 62 cm**: the two ends of the one-SKU range (CLAUDE.md §4.4) and §6.2's mid-range. Each phantom is seated as the fit system seats that head | **420 MHz – 3 GHz** | Q_L of each resolvable mode at each size; lowest-mode frequency | **Every resolvable mode Q_L ≤ 20 at every size (`REQ-CAV-02`).** One size cannot stand for the range, because the resonance is a property of the wearer (§4.1: 422–506 MHz). **Separately:** a resolvable mode below **420 MHz** at 62 cm fails `REQ-CAV-00`'s lower edge. That is a failure of the analysis, not the hardware, and `REQ-CAV-00` is re-derived before any result is judged against it |
| **`EMF-1d`** | Powered and session-active; head phantom fitted at the size `EMF-1c` found worst (highest Q_L; 57 cm if none resolve), because cavity field scales with Q. All 18 cluster controllers running, **all LED drivers at full [PWM](GLOSSARY.md#pwm)** | **420 MHz – 3 GHz** | E-field at the electrode plane | **E ≤ 0.5 V/m peak (`REQ-CAV-01`).** The drive state is the one `SH2-DRC-16`'s 5.0 µVpp budget, and so `REQ-CAV-01`, is derived at (`NP-EMC-CAV-001` §5.1). **Conditions:** the 0.5 V/m moves decade-for-decade with the **60 dB EMIRR assumption**, so `OI-EMCCAV-01` (GitHub #398) is settled and the criterion re-derived **before** this run is judged, not after. Production firmware currently refuses every PBM drive at the closed power governor (`OI-FWHUB-09`, §7), so the procedure names the build it runs. A run that cannot reach full PWM on every LED driver records the state it did reach, and makes no `REQ-CAV-01` compliance claim |
| **`EMF-1e`** | ELF magnetic leakage through the formed mu-metal collar at the posterior boss: a fluxgate/Helmholtz bench, **not** the [VNA](GLOSSARY.md#vna) set-up above | below ~100 Hz | — | **Owned by `NP-THERM-COOL-001` `OI-THCOOL-06`**, including its criterion and its BLOCKING status. It is listed here only because it rides this fixture |
| **`EMF-1f`** | **Foam-fitted comparison** (principal direction 2026-09-24). A **second outer bowl at the pre-re-loft radius**: conductor 3 mm further out, scalp-to-conductor 26–32 mm (`NP-EMC-CAV-001` §2), otherwise the as-designed stack. It is swept in two states: with a **3.0 mm carbon-loaded absorber liner** against L3 at the deleted station (`NP-HELMET-GEOM-001` §2), then with the liner removed. Each state runs **empty and with the 57 cm phantom**, on the same probes, positions and calibration as `EMF-1a`. **The liner's complex permittivity is measured on a coupon from the same lot and recorded**: no absorber material was ever specified, and §6.2's ε = 2.0 − j1.0 is an assumption | **300 MHz – 6 GHz** | Per mode, the change in Q and in peak \|S₂₁\| between liner fitted and removed, empty and head-fitted | **None: comparison only.** The layer is deleted, so no requirement is written against what it contributed. The result is used three ways. **(1) Below 3 GHz** it tests §6.2's prediction at the *measured* permittivity: 0.26 dB at the design loading, < 1 dB below 1 GHz. §6.1 says no loading can do much better, so a larger measured contribution is a finding against the analysis. **(2) Head-fitted, 420 MHz – 3 GHz:** if the liner-fitted state meets `REQ-CAV-02` where the as-designed article in `EMF-1b`/`EMF-1c` does not, that is a finding against `REQ-CAV-04`. Both findings go **to the principal; neither reinstates the layer by itself.** CLAUDE.md §4.3's only documented return path for the station is `OI-EMCCAV-08`'s insulating pad, never an absorber. **(3) 3–6 GHz:** it gives `OI-EMCCAV-06` the size of what the deletion gave up where the foam was electrically thick (§6.2: 11–41 dB at 3 GHz) |
| **`EMF-1-SINK-1`** | *(listed Rev 6, GitHub #399.)* Coil-drive → fluxgate transfer function, magnitude and phase, three axes, **spreader film fitted vs. not**, at one coil temperature. A fluxgate/Helmholtz bench, **not** the VNA set-up above | 10–300 Hz, and to the active loop's bandwidth if one is ever stated | Change in the transfer function the `SPEC-SINK-04` film causes | **Owned by `NP-THERM-SINK-001` §7.1(1)**, including its prediction (`|ΔH/H| ≤ 0.041` at 300 Hz, mostly quadrature) and what it closes |
| **`EMF-1-SINK-2`** | *(listed Rev 6, GitHub #399.)* External illumination, E-field at the electrode plane, **bare outer bowl vs. spreader film fitted with its edges terminated as built**; plus a radiated-emissions pre-scan in both states | As `EMF-1a` (to 6 GHz) | Whether the film's terminations at the rim lip, the `BOSS-1` emboss and the TMS cut-out degrade the RF shielding | **Owned by `NP-THERM-SINK-001` §7.1(2).** Pass: no worse than the bare bowl at any frequency. Needs the film's edge treatment chosen first (`OI-SINK-01`) |

**Order.** `EMF-1a` runs first, because it is the coupling proof for `EMF-1b`/`EMF-1c`. `EMF-1d` runs
last: it needs `EMF-1c`'s worst size and `OI-EMCCAV-01`'s criterion. `EMF-1f` needs only `EMF-1a`'s
probes and calibration, and its own article. It does not gate the deletion or the shell re-scope. §8.2
asked for it before the re-loft is cut into CAD (`OI-ART-01` / #331), and it is cheapest then, while
the pre-re-loft radius is still the current geometry. None of the six gates the Layer 4
deletion, which the principal took without them. `NP-EMC-CAV-001` §6.1's result is structural, so
below 3 GHz no measurement could make the foam matter.

**Two things the 6 GHz extension does not cover (for `OI-EMCCAV-06`, not decided here).** **(i)** The
6 GHz ceiling reaches the 5 GHz Wi-Fi band, whose top edge is ≈5.9 GHz; that is the band §5.3(a)'s
λ/20 bound names. It does not reach **Wi-Fi 6E's 5.925–7.125 GHz** band, which nearby third-party
devices use. **(ii)** `EMF-1a`/`EMF-1b` excite the cavity from inside. They give its Q above 3 GHz,
which sets how much any energy that leaks in is enhanced. They do not measure how much leaks in
through the parting-plane seam. That is an external-illumination measurement (`EMF-1`'s RF half,
`RISK-20`), whose band is not yet specified.

> **✅ DECIDED 2026-09-24 (principal direction, PR #412): the foam-fitted comparison IS run, as
> `EMF-1f` above.** `NP-EMC-CAV-001` §8.2, written before the decision, asked for `EMF-1a` at 6 GHz
> *"with the absorber fitted and removed"*. That half now returns as its own sweep. The reasoning
> that framed the choice is kept as written:
>
> - **For:** above 3 GHz the foam was no longer electrically thin (§6.2 gives 11–41 dB at 3 GHz).
>   That is the only region where the deleted layer did measurable work, and it is the region
>   `OI-EMCCAV-06` asks about.
> - **Against:** below 3 GHz it cannot change anything (§6.1). Above 3 GHz there is no requirement
>   to test the difference against.
> - **The article:** a separate outer bowl built at the **pre-re-loft radius**, not a temporary liner
>   in the as-designed bowl. The re-lofted bowl has no station, so a 3 mm liner there would take
>   3 mm out of the 23–29 mm dielectric region (→ 20–26 mm) and shift the very modes it is meant
>   to compare. Only the pre-re-loft article compares foam against no foam at the same conductor
>   position, which is what §6.2 calculated. **This choice of article was made in writing `EMF-1f`;
>   it was not part of the principal's direction.**

### 5.7 Cross-section (schematic)

```
   outside
 ══════════════  ← outer bowl: CFRP / mu-metal / Pd (unbroken; absorber deleted)  +Helmholtz coils
        )        ← labyrinth overlap lip + conductive bead  (parting-plane seam)
   ┌─cluster─┐   ← inter-bowl gap: module cluster clamp (reached only when unclamped)
 ──────────────  ← inner bowl: sockets + fluxgate sensors
  ▢ ▢ ▢ ▢ ▢ ▢   ← tiled hexagonal module field
 ~~~~~~~~~~~~~~  ← scalp
        ▲
   clamp latch (×4: ant L/R, post L/R — four-corner) → Hall + BeCu ground-bond
   posterior-center BOSS (no latch) = blind-mate sensor/coil connector
```

## 6. Reliability + manufacturing

- **Cluster clamps (not per-module levers, §5.4a):** one over-center lever-throw
  clamp per 3–7-tile cluster (~4–10 total) with per-module spring plungers; low
  one-handed input force (RISK-22 intent). Cuts moving parts 5–15× and removes the
  per-module short-arm problem — so the hex-size floor is now bezel + embedding,
  not lever arm.
- **IP:** each hex needs a perimeter gasket; total seam length rises vs 5 big
  zones, so [IPX4](GLOSSARY.md#ip-code) rides on 30 co-molded gaskets — a per-tile seam-length budget
  is required (RISK-16 gasket precedent).
- **Thermal:** whole-vault active tiling raises aggregate scalp thermal load; keep
  per-tile NTC + hardware throttle (42 °C limit unchanged).
- **Mold:** one universal module-shell mold; element population is FPC/loadings
  only. This is the inventory/tooling win.
- **Option A carries no new high-cycle flex on rigid components** — flex reliability
  is deferred to Option B.

## 7. Open items / gates

| ID | Item | Blocking for |
|----|------|--------------|
| GATE-1 | Curvature-scan bench (5–95th pct head map) validates Δκ≈0.0039 | Tooling |
| GATE-2 | PBM coupling bench: rigid 40 mm coupon at temporal worst case meets dose spec | Tooling; go/no-go A-vs-B |
| ~~OI-HEXMAP-01~~ | ✅ **CLOSED 2026-09-28 (Rev 8).** `np_hexmap_nvram_read/write` are `firmware/hub_control/src/np_hexmap_nvram.c` over `np_cfg_store` (`npmp.bin`, rebuild cache). Every read is content-checked, the replacement is atomic, and a restored record is unused until the poll confirms its UID (`REQ-LFS-02`, `NP-FW-NVRAM-001` Rev 11 §4.2.1, D-32). Call sites wait on OI-HEXMAP-02 and the block device (#340). ~~Config-partition NVRAM HAL for the module map~~ | — (closed) |
| ~~OI-HEXMAP-02~~ | ✅ **CLOSED 2026-09-28 (Rev 9, §4.1).** `np_hexmap_inventory_read` (the `inventory_fn`) and `np_hexmap_poll_socket` are `firmware/hub_control/src/np_hexmap_inventory.c`. They read a CRC-sealed identity block at register `0x40` over the socket-indexed I2C seam, bind the whole-block read to the header's UID and count, reject unknown element types, and apply every failure as an empty socket. The tile side of the block is a binding input to `OI-HEXTILE-07`. ~~Module I2C/1-wire `inventory_fn`~~ | — (closed) |
| OI-HEXMAP-03 | **Production call sites for the module map** (raised Rev 9). A firmware `np_socket_geom_t` table generated from `hardware/np_socket_map_v1.json` (the generator emits no C today). At boot: `np_module_map_init()`, `np_module_map_restore()`, then one `np_hexmap_poll_socket()` pass over every wired socket under the probe lease, then `np_module_map_persist()` once if anything changed. The same pass on hot-plug. Needs #340 (block device), a driven `np_pbm_hal_i2c_read()` (today the target links the simulated stub, which fails closed), and `OI-HEXTILE-07` tile firmware that implements §4.1 | FW integration; UID-keyed calibration on target (`OI-HUB-C06`) |
| REG-1 | Socket lattice registers to 10-20 (8–9 T1, ~19 T2 scalp) within tolerance, without violating the coverage/bezel budget. **§3.4 measured the real interior surface → ~80-socket v1 lattice.** Fix the row boundaries against shell CAD before re-cutting the generated artifacts. **Scope narrowed by ZONE-1 (§3.3, 2026-07-30): row boundaries ONLY.** The four "lobe boundary" constants this row used to also cover are deleted, not re-tuned — lobes are not a system concept. Whether a zone named "Frontal Left" actually covers the frontal lobe is a clinical review of `00-zones.npps` against the registered lattice, not a constant to fix here. **Which row boundaries, concretely:** where each coronal row sits along the nasion→inion arc — set by `ROW_WIDTHS = [3,6,7,8,9,8,9,8,7,6,5,4]` at `ROW_PITCH_MM_MEASURED = 34.6` in `scripts/sync-socket-map.ts`, spanning ~8–94 % of the arc. Post-ZONE-1 that arc placement is **documentation only** — the generator now states outright that "no code reads it, because nothing downstream of the lattice is derived from where a row falls on the arc" — so the row→10-20 mapping is an unverified scan observation, which is precisely what REG-1 must establish against shell CAD plus a measured rim-to-nasion registration. **No longer blocks Hub PCB tooling (2026-07-29):** NP-HW-HUB-001 Rev 3 §4.3 makes the hub socket-count-agnostic across 30–128, so REG-1 moving the count re-tools only inner-bowl cluster boards. | Lattice design; EEG/tES placement; **artifact regeneration**; **clinical-03 evidence-grade claim gate** (`protocols/predefined/clinical-03-pbm-cognitive-1064.npps` — "Grade A"/gold-standard wording withheld until REG-1 lands and the zone is re-authored to the 1–2 module Fp2/F4 footprint the literature actually describes; see `docs/status/pending-decisions.md` §13.2c) |
| SCAN-1 | Confirm `SHELL_WALL_MM` proxy is moot now that the interior is scanned directly; measure the actual clear-window thickness + module face standoff for the emitting-face dose distance (§3.4) | Dose budget; emitting-face position |
| ACT-1 | Set the **active-surface boundary** deliberately from the over-ear audio-cup footprint + clinical coverage targets (≥ Neuronic active area); it defines which boundary tiles are element-masked (§3.4) | Active-surface descriptor; masking |
| ACT-2 | New firmware: `active_surface` descriptor + element-mask API extending `(socket:element)` addressing so boundary tiles disable out-of-surface elements (§3.4) | Masking enforcement |
| REGEN-1 | **DONE (v1, 2026-07-20, principal direction).** Re-cut `sync-socket-map.ts` / `00-zones.npps` / `socketMap.generated.ts` from the scan-grounded 80-socket lattice (widths 3 6 7 8 9 8 9 8 7 6 5 4). Artifacts stamped PROVISIONAL; REG-1 + ACT-1 still confirm the boundaries/active surface before v1 is treated as final. Active-surface descriptor deferred to ACT-2. | Generated artifacts |
| SMART-1 | **DECIDED 2026-07-28: full coverage — every socket I2C/TIA-capable** (research-mission flexibility over per-socket cost; see §4a). **Residual CLOSED 2026-07-29** — the I2C fan-out + TIA gain architecture is designed in **NP-HW-HUB-001 Rev 3** (`docs/np_hw_hub_001.md`, DRAFT): distributed cluster-controller tier, one board per 8 sockets, hub PCB socket-count-agnostic across 30–128. Successor open items OI-HUB-C01…C12 live in that document. | Socket PCB cost/scope; Hub PCB Rev C |
| SW-1 | Wire `np_module_map_check_placement()` presence-gates into modality enable (Oz-before-visual-stim; electrodes-before-tES) | Safety enforcement (primitive delivered) |
| OI-HUB-SOCKET-01 | Dispatch socket-addressed commands: socket-indexed control registry + per-socket safety-MCU enable (today `NP_SAFETY_EN_PBM_ZONE_0..4` is per-zone-slot). Until then `dispatch_command()` logs and DROPS a socket target rather than falling back to the slot path — a missed dose is recoverable, a wrong-site dose is not. **Safety-enable half answered 2026-07-29 by NP-HW-HUB-001 Rev 3 §7:** per-socket enable is *impossible* in the current wire format — the enable mask is 16 bits (`enable_lo`/`enable_hi`, `NP_SAFETY_EN_ALL_MASK = 0x3FFF`, 2 spare) and even per-*cluster* needs 16 bits for clusters alone plus 9 surviving modality bits = 25 > 16. Rev 3 replaces bits 0–4 with a single `NP_SAFETY_EN_PBM_CRANIAL` (bits 1–4 reserved, not reused), arguing the interlock needs to *cut*, not select — per-socket dose shutdown is a Class B duty=0 write, and the per-tile 62 °C throttle is analog hardware. Physical gating still distributes (one gate per cluster on its LED rail). Accepted consequence: safety cuts are all-or-nothing across the lattice — routed to safety review as OI-HUB-C07. **Firmware dispatch half delivered 2026-09-23** — `src/np_socket_dispatch.c` (`NP-FW-HUB-001` Rev 2 §3.4, closing `OI-FWHUB-01`) dispatches socket targets all-or-nothing and owns `NP_SAFETY_EN_PBM_CRANIAL`; every drive is then refused at the closed power governor until `OI-FWHUB-09` / `OI-HEXTILE-09`. Remaining here: the per-cluster Class B gate command (`OI-FWHUB-11`) | Cranial session execution (parse + resolve + dispatch delivered; power admission closed) |
| OI-HUB-SOCKET-02 | Socket-address the remaining socket-based modalities (1170 nm deep PBM, EEG/qEEG, BES/tACS/tDCS/HD-tDCS). They stay slot-addressed today because their param types carry no socket selector — EEG names 10-20 channels, tES names electrode pairs. Needs the param types to gain zone refs first | Per-socket cranial targeting beyond PBM transcranial |
| EMF-1 | Prototype 2-layer attenuation ≥ single-shell baseline. **Test plan: §5.6.1 (Rev 5)**, which adds the cavity sweeps **`EMF-1a`–`EMF-1d`** (`NP-EMC-CAV-001` §7, re-stated against the as-designed 4-layer stack; pass criteria from `REQ-CAV-01` / `REQ-CAV-02`, with `EMF-1a`/`EMF-1b` swept to 6 GHz for `OI-EMCCAV-06`) lists **`EMF-1e`** (`OI-THCOOL-06`), and adds **`EMF-1f`**, the foam-fitted comparison on a pre-re-loft article (principal direction 2026-09-24). **Never run** | Shield claim; `REQ-CAV-04` justification stated as *measured* (`EMF-1b`–`EMF-1d`); `OI-EMCCAV-06` (3–6 GHz data) |
| EMF-2 | Ground-bond ≤50 mΩ over clamp-cycle life; SHDR trend armed | Driven-shield function |
| EMF-3 | Gasket line-pressure map: min compression at back-center (PL–PR) span AND the two side (ear) spans ≥ seal threshold with the four-corner AL/AR/PL/PR pattern; if marginal → lip/gasket stiffening (or lateral/posterior-center latch) | Latch-pattern sign-off; RF seal |
| MECH-1 | Four-corner clamp (AL/AR/PL/PR) + posterior-center connector boss + Hall interlock detail | Shell tooling |
| ZONE-1 | **DECIDED 2026-07-30 (principal): lobes are not a system concept — nothing in code or docs may define, derive or hardcode one.** Zones live only in `protocols/predefined/00-zones.npps`, which is already self-contained (14 zones, explicit `sockets:` lists); a zone whose socket set corresponds to a lobe is an authoring fact, not a system type. Deletes the `Lobe` type + four anatomical constants from `scripts/sync-socket-map.ts` and its lobe-zone diff (redundant, and its "evidence the model is not a guess" claim is circular — the file is regenerated from those same constants); deletes `lobe` from `socketMap.generated.ts` and its 7 app consumers (`SocketPicker.tsx` groups by zone instead — user-defined zones then appear too); firmware side is **OI-HUB-C14**. Generator keeps **structural** zone-file validation (ids exist, `"All"` covers all, aggregates are unions, no dupes) and loses **content** derivation. See §3.3. **CODE SIDE DONE 2026-07-30** — generator, generated map and app consumers landed; `00-zones.npps` socket sets byte-identical (this deleted a redundant derivation, it re-authored no zone); structural checks verified to fail loudly against five deliberately corrupted zone files; app suite 238/238, `tsc --noEmit` clean, firmware host suite 18/18 unchanged. **Firmware share still OPEN under OI-HUB-C14.** | Source-of-truth hygiene; removes the model that produced the 2026-07-30 lattice-generation drift |
| CLUSTER-1 | **DECIDED 2026-07-30 (principal): the 7-hex flower is the cluster unit wherever the lattice allows one; partial flowers at the boundary.** Rationale is mechanical and independent of electrical cost — the flower is the most compact possible 7-group, so an 8th tile lengthens the span 1.32× (122.2 → 161.8 mm), raising clamp-plate bending stress ×1.75 and plate-mode deflection ×3.07, more than doubling stored dome depth (25.1 → 55.0 mm), and subtending 136.8° of the R_m = 87 mm curvature sphere. See §5.4a. Residual for MECH-2: verify plate seating and one-handed input force at the 122 mm flower span | Cluster geometry — **settled**; MECH-2 verifies, does not re-choose |
| MECH-2 | Module cluster-clamp design: **cluster size now fixed by CLUSTER-1 (7-hex flower / partial flower)** — MECH-2 verifies rather than selects it. Remaining: over-center lever-throw actuator (not a twist cam) + per-module spring plungers, curvature span at 122 mm, low one-handed input force. **New input 2026-07-29 (NP-HW-HUB-001 Rev 3 §4.4, §5.4a table above):** the electrical cluster-controller tier places one capacity-8 board per mechanical cluster, so cluster size now carries a BOM gradient — **3-hex triad $171.18 vs 7-hex flower $114.12 at n=80** (the flower figure is the CLUSTER-1 + SYM-1 + CONTIG-1 partition — 18 boards; *$76.08 / 12 boards was the pre-SYM-1 value and is not the design figure*, §5.4a), and the triad's 43 boards at n=128 exceed the 32-controller tier-1 address strap. **Flower recommended**; also raise cluster size to ≤8 only if the clamp plate tolerates it. Decision still MECH-2's (curvature, seating, HFE formative) | Inner-bowl tooling; serviceability; cluster-tier BOM |
| DOC-1 | docs/reference/durability-maintenance.md + docs/status/pending-decisions.md integration once GATE-1/2 PASS | Baseline promotion |

## 8. Cross-references

- ISA: `docs/np_hex_zm_isa.md`
- **Optics: NP-OPT-PSF-001 (`docs/np_opt_psf_001.md`)** — Monte Carlo [point-spread function](GLOSSARY.md#psf)
  for a module at 1064 nm. Establishes the spatial resolution floor at cortical depth
  (edge-spread function 10–90% **~26 mm**, range 24–31 mm across the CSF-thickness sweep;
  a 40 mm module's own edge measures 22.8 mm but that is aperture-limited, not a floor)
  and the contralateral energy fractions used to size zones. Relevant to §3 because it
  shows the chosen module pitch already sits near the optical resolution limit, so
  sub-module addressing granularity buys little at depth. Model: `scripts/pbm-optical-psf.ts`.
- Firmware: `firmware/hub_control/np_module_map.{h,c}`, `tests/np_module_map_tests.c`
- Wire format v2: `firmware/hub_control/include/np_hub_config.h` (target block),
  `include/np_hub_types.h` (`np_proto_target_kind_t`), `src/np_protocol.c`,
  `tests/np_protocol_tests.c`; app side
  `app/web/src/lib/hubCompiler.{ts,test.ts}`
- Predecessors: NP-TOOL-ZM-001 (legacy zone-module tooling), NP-DRV-SHELL-001
  (shell FPC routing), NP-HW-FPC-001 (FPC pinout), CLAUDE.md §3/§4.3/§7 (modality
  stack, EMF shielding, durability).
