---
task: Hexagonal standardized zone-module redesign (Option A rigid; Option B future)
project: NeurOne
slug: hex-zone-module
effort: E4
phase: plan
progress: 38/122
mode: design-study
started: 2026-07-15
updated: 2026-08-04
---

# Hexagonal Zone-Module Redesign — ISA (NP-HEX-ZM)

> Design-study ISA. This articulates the ideal state of the redesigned zone-module
> subsystem. It is NOT a locked NP-FW/NP-TOOL baseline — the go/no-go gate in
> `## Decisions` governs promotion to tooling. Engineering narrative + [BOM](GLOSSARY.md#bom)/EMF
> detail live in the companion brief **NP-HEX-ZM-001** (`docs/np_hex_zm_001.md`).

> **⚠ Replaced 2026-12-30 ([decision log](status/completed-decisions.md), 2026-12-30):** the module is now one rigid flat
> hexagon, 45 mm across flats and 14 mm deep, in 31 sockets, with a catch of its own; the cluster clamps go, and the two
> bowls are the fallback. All of it is calculated, not built. The criteria below still describe the 40 mm domed module.
> Their text and their check marks are unchanged, and none of them is evidence for the new module.

## Problem

Today each snap-in [zone module](GLOSSARY.md#zone-module) is fitted to the helmet with a position-unique
pin/key shape. That forces [NeurOne](GLOSSARY.md#neurone) to manufacture, inventory, and sell a distinct
module [SKU](GLOSSARY.md#sku) per helmet location, and forces customers to stock position-specific
spares. It multiplies tooling (one mold family per unique module), inventory, and
service complexity — for a device whose whole value proposition includes field
upgradeability. The current design is otherwise mature and "locked", but the
per-position-uniqueness is a structural cost the tiling redesign removes.

## Vision

One universal module SKU (single size, single mold) that can be placed in ANY
socket, tiling the helmet interior like a honeycomb. A clinician or user restocks
from a single part number; NeurOne runs one production line for the mechanical
shell of every module; a module carries its own element inventory and announces
it to the helmet on insertion. The euphoric surprise: standardization does not
foreclose the better mechanical answer — the same socket interface that makes
modules universal is exactly what lets a rigid tile today be swapped for a
semi-flex tile tomorrow with zero shell change.

## Out of Scope

- The mechanical decision is NOT re-opened here: Option A (rigid, median-curved
  hexagon) is the committed baseline; Option B (semi-flex + shell-socket-defined
  curvature) is the future path, not this build.
- Goggle/visual [micro-LED](GLOSSARY.md#micro-led) lenses, intranasal [Y-probe](GLOSSARY.md#y-probe), [auricular VNS](GLOSSARY.md#tavns) clip, and
  audio cups are NOT cranial-tiled and are out of scope — they keep their current
  form factors.
- Per-element intra-module physical offset mapping (sub-position within one
  module) is out of scope; protocol/group resolution operates at socket+type
  granularity.
- [tFUS](GLOSSARY.md#tfus)/LIFU and any non-existing modality are out of scope (see docs/status/pending-decisions.md §13.2b).
- No change to the [UHDR](GLOSSARY.md#uhdr)/SHDR data architecture or the safety-MCU interlock model.

## Principles

- **Standardize the sold part, not the geometry.** Variability the head imposes
  is absorbed by the shell (a made-once, non-inventoried part), never by the SKU.
- **Curvature fit is an optical-coupling budget, not an [EEG](GLOSSARY.md#eeg) one.** Spring-decoupled
  EEG pods self-accommodate ±12 mm; the module-curvature tolerance is set by [PBM](GLOSSARY.md#pbm)
  dose coupling and comfort.
- **A seam is defined by its worst aperture, not its average.** [EMF](GLOSSARY.md#emf) integrity is
  governed by the longest slot in the conductive envelope, not total open area.
- **Fail closed on integrity.** No stimulation/EEG session may run with the
  shielding envelope open or a module un-inventoried.
- **Reliability outranks coverage.** A gain in tile size or coverage that raises
  warranty risk is rejected (principal's explicit ranking).
- **Interface stability is the upgrade path.** The socket contract (mechanical +
  electrical + addressing) is the invariant that lets Option A → Option B be a
  module swap, not a re-architecture.

## Constraints

- One module SKU: all modules identical external size and mount, even when
  element population differs. A module cannot be smaller than the space needed to
  embed its densest element set.
- Two-level HW element address: major = socket (fixed helmet location), minor =
  element on module. Socket field ≥7 bits so addressing never binds before
  geometry (41-tile ceiling; 30 at the 40 mm design point). Sockets
  asymmetrically keyed → single mount
  orientation.
- Rigid (Option A) module curvature is a single fixed radius = curvature-median
  of the vault (R_m ≈ 87 mm).
- Must preserve the measured EMF baseline: ≥35–45 [dB](GLOSSARY.md#db) ELF magnetic, ≥40–60 dB RF
  (single-shell spec). The redesign may not degrade below it.
- Levers to eject/insert modules may not sit on the tiled interior (they would
  break coverage) and may not pierce the passive EMF shield.
- [IPX4](GLOSSARY.md#ip-code) headset target preserved.
- Safety-MCU ownership of all stimulation enables is unchanged.

## Goal

Deliver a validated architecture for a helmet interior tiled with a single
universal rigid hexagonal module SKU (Option A), specified end-to-end —
geometry, 2-level addressing + [NVRAM](GLOSSARY.md#nvram) element map (firmware, done), a two-layer
shell whose EMF seam holds the existing shielding baseline, and a documented
Option-B (semi-flex) upgrade path through the unchanged socket interface — such
that the only remaining precondition to tooling is the curvature-scan go/no-go
bench.

## Criteria

### Geometry (Option A rigid)
- [ ] ISC-1: Recommended module flat-to-flat width is 40 mm (±0 design point), vertex span ≈ 46 mm — stated in the brief with the sizing equation. **(Replaced 2026-12-30: 45 mm; decision log, 2026-12-30.)**
- [ ] ISC-2: Workable width range 34–46 mm is documented with the floor driver (bezel + embedding; the lever-arm floor is removed by cluster clamps, ISC-33) and ceiling driver (rigid fit) named per bound.
- [ ] ISC-3: Module curvature fixed at R_m = 87 mm (curvature-median); dome depth at W=40 computed (~3.1 mm). **(Replaced 2026-12-30: flat face, no dome; decision log, 2026-12-30.)**
- [ ] ISC-4: Worst-case skull-mismatch sagitta at W=40 is ≤1.1 mm (Δs = (W²/6)·Δκ, Δκ=0.0039 mm⁻¹) and shown absorbed by [PDMS](GLOSSARY.md#pdms) window standoff + ≤0.8 mm gasket.
- [ ] ISC-5: Active-coverage fraction at W=40 with 2.5 mm bezel is ≥76%, tabulated across the workable range.
- [x] ISC-6: Module count for a ~420 cm² tileable vault is ⌊420/13.86⌋ = 30 at the 40 mm design point (27–33 for area uncertainty); geometry ceiling 41 at the smallest workable W (34 mm). Derived — not asserted — by `scripts/sync-socket-map.ts`, which fails the build if the shipped lattice disagrees.
- [x] ISC-6.1: The socket count has exactly one definition (`derivedSocketCount()` in `scripts/sync-socket-map.ts`); no doc, zone file, app module, test, or [UI](GLOSSARY.md#ui) string carries an independent literal.
- [ ] ISC-7: Densest module element set (tri-wavelength PBM ~90 elements, or a spring EEG pod) fits within the 40 mm inner field — embedding floor cleared.
- [ ] ISC-8: Anti: no module width is specified small enough that bezel reduces skull element coverage below the single-zone baseline.

### Module-type taxonomy (see brief §4a)

> **Since 2026-12-30 (decision log, 2026-12-30), read the criteria below with two changes.** Their text is kept as it was.
> - **[T1-C](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) (1064 nm) is on hold:** reserved, not offered in the home range for now, and it may return with its socket fit
>   and limits kept. A design with no T1-C does not fail ISC-49, ISC-53, ISC-55, ISC-56 or ISC-62 for that reason.
> - **[T2](GLOSSARY.md#t2) adds no tile type:** a separate applicator delivers 1170 nm, not a T2-D tile. A design with no T2-D does not
>   fail ISC-54 for that reason, and the 1170 nm exception in ISC-55 is no longer used.

- [ ] ISC-49: [T1](GLOSSARY.md#t1)'s cranial modalities are covered by exactly three tile types: [T1-A](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) base PBM (no EEG), T1-B EEG/electrode, T1-C 1064 smart PBM (no EEG).
- [ ] ISC-50: T1-A (base, non-EEG) includes 660–670 + 808–830 nm PBM + PD1/PD2 + [NTC](GLOSSARY.md#ntc), no electrode.
- [ ] ISC-51: T1-B carries a dual-rated Ag/AgCl electrode that both records EEG AND delivers [BES](GLOSSARY.md#bes)/tACS/tDCS — so no separate stim-electrode tile type exists.
- [ ] ISC-52: T1-B retains base 660/808 PBM (reduced [LED](GLOSSARY.md#led) count for pod clearance) so PBM coverage is continuous at electrode sites (no PBM dead spot under electrodes).
- [ ] ISC-53: T1-C (1064 smart) carries 660/808/1064 nm + on-module driver + [InGaAs](GLOSSARY.md#ingaas) PD1/PD2 + NTC and no EEG; a combined EEG+1064 tile is a deferred grow-to-4 option, built only if 1064 zones and EEG sites overlap.
- [ ] ISC-54: [T2](GLOSSARY.md#t2) adds exactly one tile type (T2-D 1170 nm laser + [TEC](GLOSSARY.md#tec)); qEEG-21 / [HD-tDCS](GLOSSARY.md#hd-tdcs) 4×1 / 21-ch clinical [tACS](GLOSSARY.md#tacs) reuse T1-B at higher density; [TMS](GLOSSARY.md#tms) coil and [cervical VNS](GLOSSARY.md#tcvns) are non-tile applicators.
- [ ] ISC-55: Anti: no cranial T1 modality requires a tile type outside {T1-A, T1-B, T1-C}; no scalp T2 modality except 1170 nm requires a type beyond the T1 set.
- [ ] ISC-56: T1-B is allocated ONLY at required electrode positions (~8 for the T1 EEG montage Fp1/2·F3/4·C3/4·P3/4, plus any [tES](GLOSSARY.md#tes) montage sites); the majority of sockets are electrode-free T1-A. A representative build is ~8× T1-B + balance T1-A (+ T1-C at 1–5 depth zones).
- [ ] ISC-57: Anti: no build places an EEG electrode at every socket — EEG-in-every-module (electrode at every location) is rejected as over-provisioning (cost + lost LED area).

### Mixed insertion, placement + protocol maps, cluster clamps (see brief §4a, §5.4a)
- [ ] ISC-58: Tiles are type-agnostic — any type inserts in any socket (orientation-only key, no type keying); identity = socket (fixed position) + module (self-reported type via [UID](GLOSSARY.md#uid)/inventory).
- [x] ISC-59: `np_module_map_check_placement()` validates the live inventory against per-socket type_mask requirements and reports the unmet sockets. — DELIVERED, host-tested.
- [x] ISC-60: Element type NP_ELEM_DUAL_ELECTRODE exists and satisfies BOTH an EEG and a tES placement requirement. — DELIVERED, host-tested.
- [ ] ISC-61: Every protocol carries a required module map — one specifier per socket, either DONT-CARE or a type-subset mask; a protocol is runnable only when the inserted modules match its map (check_placement passes for every non-DONT-CARE socket).
- [ ] ISC-62: NeurOne ships standard maps (All-T1-A; standard T1-A/T1-B mix; deep-PBM with T1-C) and supports user-defined maps; the app enables/disables protocols by matching maps against the current insertion.
- [ ] ISC-63: [OTA](GLOSSARY.md#ota) updates can extend the set of valid module-type specifiers (and push new/updated standard maps) so existing protocols keep matching and new ones can require new types.
- [ ] ISC-64: Visual stimulation is blocked unless an EEG/dual electrode is present at the [Oz](GLOSSARY.md#oz) socket ([photoparoxysmal](GLOSSARY.md#photoparoxysmal-response) halt <200 ms); a visual-stim build carries ~9 electrode tiles (SW-1 wiring open).
- [ ] ISC-65: tES (BES/tACS/tDCS) is blocked unless electrodes are present at all montage sockets (HD-tDCS 4×1 = 5).
- [ ] ISC-66: Smart-socket coverage decided — all sockets [I2C](GLOSSARY.md#i2c)+TIA-capable vs a subset — governing where T1-C can seat (SMART-1).
- [ ] ISC-67: Socket lattice registers to the [10-20 system](GLOSSARY.md#10-20-system) (8–9 T1, ~19 T2 scalp) within tolerance without violating the coverage/bezel budget ([REG-1](GLOSSARY.md#reg-1)).
- [ ] ISC-68: PBM dose at electrode sites is lower (T1-B reduced LEDs) but per-tile PD metering stays accurate; firmware compensates within duty/thermal limits or accepts the ±15–25% non-uniformity.
- [ ] ISC-69: Modules are clamped in clusters (**3–6 realized, 7 the CLUSTER-1 cap** — amended 2026-08-04; the original "3–7" spanned the 3-hex triad, which CLUSTER-1 excludes, and full flowers are largely unavailable under SYM-1, see ISC-92..96) by one over-center lever-throw clamp each (push/pull, not a twist cam) with per-module spring plungers; swapping one module releases only its cluster; a loose/unseated tile is caught by the inventory/contact poll → the placement gate disables dependent protocols ([MECH-2](GLOSSARY.md#mech-2)).
- [ ] ISC-70: Anti: no socket is type-keyed so a tile type can seat only in position-specific sockets (would reintroduce position-unique SKUs) — except the T1-C smart key per SMART-1.
- [ ] ISC-71: The cluster actuator carries the RISK-22 accessibility intent (Parkinson's H&Y II–III / post-stroke): large easy-grip control; a push/pull over-center lever throw (NOT a twist cam); low input force via mechanical advantage; one-handed; ejector springs self-present the module and the plate auto-reseats the whole cluster — so an impaired user makes ONE coarse low-force action, not N precise placements.
- [ ] ISC-72: [HFE](GLOSSARY.md#hfe) formative validates cluster-actuator accessibility with 5 Parkinson's H&Y II–III / post-stroke subjects (NP-TOOL-ZM-001 OI-4 eject-lever study re-pointed at the cluster actuator).
- [ ] ISC-73: Anti: the cluster actuator is not a small recessed twist cam (twisting defeats weak grip / limited forearm rotation / tremor — worse than the per-module lever it replaces).
- [ ] ISC-92: **SYM-1** — the cluster partition is mirror-symmetric about the sagittal midline: every cluster is either self-symmetric (centred on a midline socket) or one of a left/right mirror pair. *Probe:* for every cluster in the partition, the mirror image of its socket set (x → −x) is itself a cluster of the partition.
- [ ] ISC-92.1: The six midline sockets **{2, 13, 29, 46, 62, 74}** each sit in a distinct midline-centred cluster — a forced consequence of ISC-92, not an independent choice (a cluster containing a midline socket must equal its own mirror image, so its centre is self-mirror; only odd-width rows carry a midline socket and a flower spans only rows r−1…r+1, so each such cluster holds exactly one). *Probe:* exactly 6 clusters have a centre at x = 0, and each contains exactly one midline socket.
- [ ] ISC-92.2: SYM-1 is honoured because the cluster is simultaneously the safety-cut domain (NP-HW-HEXTILE-001 D-8) and the I2C segment (D-7) — so a per-cluster safety cut is symmetric across hemispheres, and the inclusive-midline zone-membership rule (a midline socket belongs to BOTH hemisphere zones of its lobe) is never split across two bus segments. *Probe:* no zone in `00-zones.npps` has its midline socket and that socket's hemisphere partners on different bus segments.
- [ ] ISC-93: **CONTIG-1** — every cluster's petals form a contiguous arc around its centre, measured over ring positions that exist in the lattice. *Probe:* for each cluster, the in-cluster flags over existing ring positions are cyclically contiguous. A single missing petal in an otherwise complete ring (a horseshoe plate) passes; an isolated petal does not.
- [ ] ISC-93.1: Anti: **no pendant petal** — no cluster contains a petal whose only in-cluster contact is the centre. Such a petal forces the §5.4a clamp plate onto a ~40 mm cantilever arm necked to ≤23.09 mm (one hex edge) through a corridor between two foreign, independently-clamped modules, following 2.33 mm of dome. Consequences it must prevent: that plunger under-seats (defeating ISC-69's "individual, controlled force"), a re-entrant notch sits on the sole load path, and withdrawal has a snag path whose failure modes are breaking the arm or levering a neighbouring module out of its socket. *Probe:* for every non-centre member of every cluster, at least one other in-cluster member is adjacent to it.
- [ ] ISC-93.2: Anti: CONTIG-1 is not satisfied merely by minimising cluster count. *Probe:* a count-minimal partition is additionally checked against ISC-93/93.1 — the first computed 18-cluster partition was count-minimal and symmetric yet contained four pendant petals (sockets 27, 31, 77, 80).
- [ ] ISC-94: The cluster count is **derived from the live lattice** under CLUSTER-1 + SYM-1 + CONTIG-1, never carried from another lattice generation. At the v1 80-socket lattice it is **18** (six forced midline clusters + six lateral mirror pairs), provably minimal. *Probe:* re-derive from `ROW_WIDTHS` on any REG-1 lattice re-cut or MECH-2 clamp-shape change; the derivation is NP-HW-HEXTILE-001 §8.2.1 and the partition is `docs/diagrams/np_hextile_cluster_map.svg`.
- [ ] ISC-95: Anti: **no downstream quantity is sized off a cluster count from a different lattice generation.** Covers at minimum the safety-MCU VLED high-side switch count, I2C segment and pull-up counts, cluster-controller board count and tier BOM, and Hub [PCB](GLOSSARY.md#pcb) cluster-tail connector positions. *Probe:* each such figure cites the lattice it was derived against. (This is the criterion that would have caught NP-HW-HEXTILE-001 Rev 1 carrying the retired 30-socket lattice's "4–10 clusters" onto the 80-socket lattice.)
- [ ] ISC-96: Cluster sizes stay within the I2C segment capacitance budget with margin. *Probe:* max cluster size ≤ 7 (CLUSTER-1 cap) against the ~10–19 modules-per-segment limit at 400 kHz; realized max is 6.

### Addressing + NVRAM map (firmware — DONE)
- [x] ISC-9: 2-level packed address (7-bit socket : 7-bit element) with pack/unpack round-trip. — `np_hex_addr_pack/unpack`, tested.
- [x] ISC-10: Element type is a 6-bit enum (≤64 types); compile-time asserted. — `np_elem_type_t`, `_np_hexmap_elem_domain`.
- [x] ISC-11: Power-on poll caches per-socket UID+health; a module is re-inventoried ONLY when its UID differs from the one stored for that socket. — `np_module_map_apply_poll`, tests `same-uid → not re-inventoried`, `uid change → re-inventoried`.
- [x] ISC-12: Inventory is fail-closed: bad/oversized/absent inventory leaves the socket not-present. — tests `over-max → CMD_TOO_MANY`, `NULL-cb → NOT_PRESENT`.
- [x] ISC-13: Address→physical resolution returns ~~lobe/side/~~x-y/type; out-of-range/empty → NOT_PRESENT. — `np_module_map_resolve`, tested.
  > **Amended 2026-07-29 (OI-HUB-C14).** `np_physical_loc_t` no longer carries `lobe`/`side` — it returns `{ x_mm, y_mm, elem_type }`. The anatomical fields had zero production readers and no generator; labelling is now an app-side lookup against `socketMap.generated.ts`. The criterion is still met as amended: resolution returns the socket's metric location and element type, and out-of-range/empty still → `NOT_PRESENT`.
- [x] ISC-14: Groups resolve from ~~lobe+side (8 predefined L/R × 4 lobes),~~ socket sets, and address sets, with type include/exclude filter (mask 0 = all). — `np_module_map_resolve_group`~~`/_predefined`~~, tests incl. mask-0 both modes.
  > **Amended 2026-07-29 (OI-HUB-C14).** The eight predefined lobe groups and `np_module_map_predefined()` are RETIRED — they were never delivered functionality (no production caller, no production geometry table, no generator emitting firmware C). Zone membership is data owned by `00-zones.npps` and reaches firmware as a socket bitmap → `NP_GROUP_KIND_SOCKET_SET`. The criterion is still met as amended: socket sets and address sets resolve with the type filter, and the mask-0-both-modes tests were re-expressed over `KIND_SOCKET_SET`. See `docs/np_hw_hub_001.md` §4.5.2 and `docs/np_hex_zm_001.md` §4.
- [x] ISC-15: NVRAM blob is [CRC-32](GLOSSARY.md#crc) integrity-protected; bad magic/version/CRC rejected. — serialize/load done + tested; the live Config-partition [HAL](GLOSSARY.md#hal) is `np_hexmap_nvram.c` over `np_cfg_store`, content-checked on every read (OI-HEXMAP-01 closed 2026-09-28, `NP-FW-NVRAM-001` Rev 11 §4.2.1; `np_cfg_store_tests` case 10).
- [ ] ISC-16: Real module inventory link (I2C/1-wire `inventory_fn`) is implemented and returns element-type list per minor address.
- [ ] ISC-17: Socket field width ≥7 bits verified so addressing never caps below the geometry ceiling.
- [ ] ISC-18: Anti: no user biology is written by the map — module UID is a component identifier (SHDR-class), nothing is UHDR or keyed to user identity.

### Protocol wire format carries sockets (NP Hub Protocol v2 — see brief §4b)
- [x] ISC-74: The compiled hub payload addresses cranial commands by SOCKET, not by the retired five-bit zone-module slot mask. — `hubCompiler.ts` emits a 16-byte socket bitmap; `zoneSlotMask()` is gone.
- [x] ISC-75: The socket target is sized to the firmware socket domain (`NP_HEXMAP_MAX_SOCKETS` = 128 bits), not to the count of sockets this shell wires (80 today, was 78), so a lattice re-cut needs no wire revision.
- [x] ISC-76: The target is a BITMAP, so a socket named by two overlapping zones is delivered exactly once — the midline double-J/cm² hazard is unrepresentable rather than merely avoided.
- [x] ISC-77: 1-based [NPPS](GLOSSARY.md#npps)/app socket ids convert to 0-based firmware ids in exactly one place (`socketBitmap()`), the boundary `np_module_map.h` names as the caller's job.
- [x] ISC-78: A compiled socket target feeds `np_module_map` directly — `np_protocol_socket_expand()` yields the ascending `uint16_t` array `np_group_query_t` wants for `NP_GROUP_KIND_SOCKET_SET`.
- [x] ISC-79: Named zones from `00-zones.npps` resolve to their exact socket lists; the compiler reads the real zone namespace rather than a private copy.
- [x] ISC-80: A `clinician_selected` target refuses to compile without an operator socket selection.
- [x] ISC-81: Every fixed device names its own slot. v1 sent all of them to `slot_mask 0x01` = zone slot 0 = the PBM driver.
- [x] ISC-82: Slots above 7 are addressable. v1's `uint8_t slot_mask` + `(mask >> slot)` dispatch made slots 8–16 unnameable, so the [VNS](GLOSSARY.md#vns) clip, intranasal probe, cervical VNS and every T2 unit were unreachable.
- [x] ISC-83: `np_mod_stim` (BES/tACS + [tDCS](GLOSSARY.md#tdcs)) has probe-table entries; it had externs but no slot, so `np_mod_reg_get()` never returned it.
- [x] ISC-83.1: `np_mod_stim` routes by SLOT — a tDCS command reaches the DC ramp and a BES command the AC waveform. Registering the driver exposed that `state_for_slot()` ignored its argument (both slots resolved to the BES state) and `detect()` discriminated on a slot the driver was never assigned.
- [x] ISC-83.2: Each stim channel holds independent state and de-requests its own safety-MCU enable bit; stopping one does not stop the other.
- [x] ISC-83.3: Module parameter payloads are length-checked for EXACT struct size, and every app encoder's byte count is pinned to the packed `sizeof()` of its firmware struct. (`encodeBESTacs` emitted 8 bytes for a 7-byte packed struct — the comment claimed alignment padding that packed structs do not have.)
- [x] ISC-83.4: The parser requires the command body to be EXACTLY consumed. A `cmd_count` that under-counts silently dropped the tail, and because commands sort by `start_ms`, the tail of an interval protocol is its STOP commands.
- [x] ISC-83.5: The parser rejects `start_ms + duration_ms` wrapping uint32 — a wrapped auto-stop deadline can land on the runner's "no stop pending" sentinel 0, discarding the duration entirely.
- [x] ISC-83.6: Anti: a dropped command never appears in UHDR as delivered. `mods_active_mask` is set only when `dispatch_command()` reports it dispatched, and module faults record on `s_ctx.abort_reason` rather than the record field the session-end block overwrites.
- [x] ISC-84: The parser rejects — not skips — a retired zone slot, an out-of-domain slot, an unknown target kind, a target length disagreeing with its kind, and a slot id on a socket target.
- [x] ISC-85: Anti: no retired five-slot selector (`all`/`front`/`rear`/numeric `custom`) is silently migrated. Their documented meanings conflict (v1 `front` = `0x07` = frontal L/R **+ parietal L** vs `00-zones.npps` "Frontal"; numeric base 0 in `nppsParser.ts` vs 1 in `00-zones.npps`), and the failure mode is wrong-site dosing, so they refuse to compile and name their migration target.
- [x] ISC-86: Anti: no command compiles to an empty target — a zone resolving to zero sockets is refused rather than producing a session that reports a dose while lighting nothing.
- [x] ISC-87: Anti: a socket-addressed command is never dispatched through the legacy slot path. `dispatch_command()` logs and DROPS it (OI-HUB-SOCKET-01) rather than delivering to whatever sits in slot 0.
- [ ] ISC-88: Socket-addressed commands are executed end to end — socket-indexed control registry + per-socket safety-MCU enable. (OI-HUB-SOCKET-01; parse + resolve delivered, dispatch fails closed.) **2026-09-23: the registry is delivered (`src/np_socket_dispatch.c`, NP-FW-HUB-001 Rev 2 §3.4); the per-socket enable was superseded by the single `NP_SAFETY_EN_PBM_CRANIAL` bit (NP-HW-HUB-001 §7.2), which the registry owns. Still unchecked: every drive is refused at the power governor until OI-FWHUB-09 / OI-HEXTILE-09.**
- [ ] ISC-89: The remaining socket-based modalities (1170 nm deep PBM, EEG/qEEG, BES/tACS/tDCS/HD-tDCS) carry socket targets. Blocked on their param types gaining zone refs — EEG names 10-20 channels and tES names electrode pairs today. (OI-HUB-SOCKET-02.)

### Two-layer shell + EMF seam
- [ ] ISC-19: Shell is two nested bowls: outer = complete EMF envelope; inner = module/socket/cluster-clamp carrier nesting inside it.
- [ ] ISC-20: The full passive stack ([CFRP](GLOSSARY.md#cfrp), [mu-metal](GLOSSARY.md#mu-metal) L2, palladium L3) lives UNBROKEN on the outer bowl; the inner bowl carries no passive shield. (Absorber L4 deleted 2026-09-23, `REQ-CAV-04`; number retired.)
- [ ] ISC-21: Module cluster clamps live in the inter-bowl gap (inner-bowl exterior face) and are reached only by unclamping the bowls — they never pierce the outer shield.
- [ ] ISC-22: Layer clamp is a symmetric four-corner pattern (anterior L/R, posterior L/R) at the rim between ear and neck attachment zones; it brackets the front-center and back-center spans with even L/R + front/back force and flanks the forehead bridge.
- [ ] ISC-23: Outer bowl overlaps the inner bowl rim with a labyrinth lip; residual continuous parting-plane slot ≤ λ/20 at 6 GHz (~2.5 mm).
- [ ] ISC-24: Outer-shield-to-system-ground bond crosses the parting plane at the 4 clamp latches via hard-gold BeCu spring fingers / conductive elastomer, ≤50 mΩ.
- [ ] ISC-25: The driven EEG shield (shell bonded to [DRL](GLOSSARY.md#drl)) is preserved: the outer shield is referenced to hub ground through the clamp-point bond when closed.
- [ ] ISC-26: Fluxgate sensors (inner bowl, near scalp) and [Helmholtz coils](GLOSSARY.md#helmholtz-coil) (outer bowl) route to the hub via a standalone posterior-center blind-mate boss (NOT a latch), seated by the flanking PL/PR latches.
- [ ] ISC-27: Layer-closed interlock: a Hall/contact sensor per latch; safety architecture refuses any modality enable unless all latches report closed.
- [ ] ISC-28: Measured attenuation with bowls clamped meets or exceeds the single-shell baseline (≥35–45 dB ELF magnetic, ≥40–60 dB RF) — verified on a prototype.
- [ ] ISC-29: Ground-bond contact resistance is trended in [SHDR](GLOSSARY.md#shdr); a rise flags shield degradation (reuses fleet EMF-attenuation monitoring).
- [ ] ISC-30: The conductive parting-plane gasket is a replaceable/tethered service part (compression-set over clamp cycles).
- [ ] ISC-31: Anti: no session may run with the envelope open — an unclamped or single-latch-open state blocks session start.
- [ ] ISC-32: Anti: no clamp actuator, sensor wire, or fastener creates an un-gasketed aperture through the passive shield.
- [ ] ISC-48: Gasket line-pressure map ([FEA](GLOSSARY.md#fea) or pressure-film bench) shows min seam compression ≥ seal threshold at the back-center (PL–PR) span AND both side (ear) spans under the four-corner AL/AR/PL/PR pattern; a marginal span is fixed by lip/gasket stiffening (or a lateral / restored posterior-center latch), not more corner latches. (Brief §7 EMF-3.)

### Reliability + manufacturing
- [ ] ISC-33: Modules are clamped in clusters (one over-center lever-throw clamp per 3–7-tile cluster, ~4–10 total, with per-module spring plungers) — NOT per-module levers; low one-handed input force (RISK-22 intent), 5–15× fewer moving parts, removing the per-module short-arm problem.
- [ ] ISC-34: Per-hex perimeter gasket seals IPX4 after field swap cycles (per-tile seam-length budget stated).
- [ ] ISC-35: Aggregate whole-vault thermal load with all tiles active stays within the 42 °C scalp limit; per-tile NTC + throttle retained.
- [ ] ISC-36: Single mold produces the universal module shell; element-population variants are [FPC](GLOSSARY.md#fpc)/loadings only.
- [ ] ISC-37: Anti: the redesign introduces no new high-cycle flex on rigid components (Option A tiles are rigid; flex reliability is deferred to Option B).

### Decision gate
- [ ] ISC-38: Curvature-scan bench: 5–95th percentile head curvature map validates the Δκ ≈ 0.0039 mm⁻¹ worst case used to size the tiles.
- [ ] ISC-39: PBM optical-coupling bench: a rigid 40 mm coupon at worst-case (temporal) mismatch meets the J/cm² dose-coupling spec.
- [ ] ISC-40: Go/no-go recorded: PASS → tool Option A; FAIL → Option A is DOA and Option B moves up (see Decisions).
- [ ] ISC-41: Option-B upgrade path is documented as a module swap into the unchanged socket interface (no shell re-tool).

### Cross-artifact
- [ ] ISC-42: Design brief NP-HEX-ZM-001 exists and carries geometry tables, EMF seam detail, BOM deltas, and [open items](GLOSSARY.md#open-item).
- [x] ISC-43: Firmware addressing/NVRAM map builds `-Werror`-clean on [Cortex-M7](GLOSSARY.md#cortex-m) and passes host tests. — 63 checks pass; full 16-binary host suite green.
- [x] ISC-44: The map test is wired into [CMake](GLOSSARY.md#cmake) + CI. — test #12 in `firmware/CMakeLists.txt`; CI triggers on `firmware/hub_control/**`.
- [ ] ISC-45: docs/status/pending-decisions.md + docs/reference/durability-maintenance.md integration deferred until the go/no-go PASS promotes the study to a committed baseline (tracked, not done now).
- [ ] ISC-46: Antecedent: euphoric surprise lands only if a reviewer sees that A→B needs no shell change — the socket-interface invariant is stated explicitly and early.
- [ ] ISC-47: Anti: the ISA never claims the redesign is "locked" while the go/no-go gate is open.

### Socket addressing contract (app + protocol surface)
- [x] ISC-74: `.npps` zone parsing enforces the documented numbering base - a `sockets:` entry outside `[NP_SOCKET_ID_MIN, NP_SOCKET_ID_MAX]`, or non-integer, is a parse error naming the id and the valid range. Covered by `npps-zones-conditions.test.ts` (0, negative, fractional, past-end, both range ends).
- [x] ISC-75: Zone membership and zone unions are deduplicated everywhere app-side through one shared implementation (`common/lib/socketSet.ts`), reused by the parser, eligibility engine, inventory guard and config UI - no call site open-codes validation, dedup or union.
- [x] ISC-76: Anti: no doc, zone file, app module, test or UI string carries an independent socket-count or id-bound literal; all read the generated constants.
- [x] ISC-77: Every zone's socket membership is derived, not authored: the eight lobe zones from skull geography (central sulcus 50%, parieto-occipital 80%, temporal lateral 38-78%), the four aggregates as deduped unions of lobe zones, and "Motor / SMA" from the stated requirement of the only protocol that references it. `sync-socket-map.ts` diffs all thirteen against the lattice and additionally asserts "All" covers every socket.
- [x] ISC-78: The serializer enforces the parser's contract — `serializeZone` canonicalises and rejects out-of-lattice ids, so the app cannot emit a `.npps` file it would refuse to read back.
- [x] ISC-79: Socket-id coercion is strict decimal-integer: `true`, `[5]`, `'0x10'`, `'1e1'`, `''` are rejected rather than silently becoming 1, 5, 16, 10, 0. `socketIdProblem` and `toSocketSet` agree on every input, and the rejected token is preserved verbatim for the error message.
- [ ] ISC-80: REG-1 consequence recorded: a 40 mm tile cannot resolve adjacent 10-20 lines (34.6 mm row pitch vs ~33 mm line spacing), so the lattice registers to alternate lines. Resolve at the curvature/lattice gate: accept a reduced prefrontal montage or revisit W. (On the scanned surface, ISC-85, the wider prefrontal row restores per-hemisphere Fp coverage — reassess against shell [CAD](GLOSSARY.md#cad).)

### Scan-grounded geometry (2026-07-20 — supersedes the geometry BASIS of ISC-1..8, 6.1)
- [x] ISC-81: The tiling surface is measured, not idealized: a Scaniverse LiDAR scan of the reference helmet INTERIOR is the authoritative basis. Metric scale confirmed against the published 273×226 mm exterior (±1.5%); interior confirmed single-surface with radius 1–4 mm inside the exterior (= wall). See brief §3.4.
- [x] ISC-82: The published 207 mm height is packaging, not the helmet — the scan measures ~157 mm rim-to-crown. Any model input derived from 207 mm is wrong.
- [x] ISC-83: Measured over-vertex geodesics are nasion→inion ~465 mm and ear-to-ear peak ~419 mm — ~15% larger than the envelope-minus-wall ellipsoid (404/367), because that ellipsoid shrank a published EXTERIOR by a guessed wall.
- [x] ISC-84: The socket count on the measured surface is ~78–84 at 40 mm (row construction and area quotient agree ~80), exceeding the old 64 firmware bound — the collision is real, not a modelling artifact. REGEN-1 re-cut the artifacts to 80 sockets; `--check` reports "80 sockets".
- [x] ISC-85: The physical socket lattice is a full regular parity-alternating tessellation over the scalp vault (v1 widths 3 6 7 8 9 8 9 8 7 6 5 4 = 80); parity alternation is what makes it tessellate (ISC — no two sockets < 1 tile width apart). Realized in the generated artifacts by REGEN-1; the parity and no-overlap checks pass in both the generator and `protocolEligibility.test.ts`.
- [ ] ISC-86: The ACTIVE SURFACE is software-defined and distinct from the socket lattice: a boundary tile keeps its socket and the firmware disables the low-order element_ids outside the chosen surface, via the existing two-level (socket:element) addressing (same primitive as the zone element filter, extended to a spatial mask).
- [ ] ISC-87: The tiling surface is the INNERMOST emitting-face surface (the clear window), not an offset outboard of it: on a concave bowl, rigid hex prisms presenting a continuous emitting field tessellate at their scalp-facing faces. Module + clear-layer thickness set mechanical depth and dose distance, NOT the socket count (verified: outward offset increases area ~2%/mm).
- [ ] ISC-88: Over-ear audio is preserved: the lattice stops above the ears and the ear-adjacent boundary tiles are element-masked, leaving room for the over-ear planar-magnetic 40 mm drivers + mastoid [bone-conduction](GLOSSARY.md#bone-conduction) (CLAUDE.md §3 modality 7). Anti: no tile is placed such that it forecloses the audio-cup footprint.
- [ ] ISC-89: The active PBM surface is ≥ the Neuronic LIGHT active vault (~500–650 cm² on the same shell); v1 is ~1040 cm². Anti: the active-surface boundary may not undercut the Neuronic active area.
- [x] ISC-90: `NP_HEXMAP_MAX_SOCKETS` set to **128 = the full 7-bit major domain** (`1 << SOCKET_BITS`) — the measured surface holds ~80, above the old 64 ceiling. 96 was tried first but is just a different guessed margin AND broke the firmware invariant that the socket bound spans the whole addressable field (max socket id must be `0x7F`); 128 restores it and leaves ~50 spare addresses for hardware extensions on the same (socket:element) space. Runtime `n_sockets` ~80 is the actual count; 128 is the addressing ceiling (NVRAM ~17.4 KB, ~0.1% of the Config partition). Both invariants are committed host tests; firmware suite green.
- [x] ISC-91: SUPERSEDED by explicit principal direction (REGEN-1, 2026-07-20). The scan-grounded 80-socket lattice HAS now been re-cut into the generated artifacts (`sync-socket-map.ts`, `00-zones.npps`, `socketMap.generated.ts`) as **v1, [PROVISIONAL](GLOSSARY.md#provisional-placeholder-uncalibrated-unvalidated)**. The original anti — "do not bake v1 numbers as FINAL before REG-1/ACT-1" — is preserved in spirit: the artifacts are stamped PROVISIONAL throughout (header banners, zone-file header, `_basis: scan-measured`, `NP_TILE_GEOMETRY` JSDoc), REG-1 and [ACT-1](GLOSSARY.md#act-1) remain open, and the active-surface descriptor is deliberately NOT emitted (that is ACT-2). The failure mode this guards against is treating v1 as locked; it is not.

## Test Strategy

| ISC group | Type | Check | Threshold | Tool |
|-----------|------|-------|-----------|------|
| Geometry (1–8) | analysis | equations + tables present and internally consistent | exact | Read brief |
| Addressing (9–18) | unit | host tests pass; cross-compile clean | 100% | ctest / arm-none-eabi-gcc |
| EMF seam (19–32, 48) | design + bench | architecture specified; prototype attenuation ≥ baseline; gasket compression map ≥ seal threshold | ≥35 dB ELF / ≥40 dB RF | anechoic + [fluxgate](GLOSSARY.md#fluxgate-magnetometer) + pressure-film bench (future) |
| Reliability (33–37) | analysis + [FAI](GLOSSARY.md#fai) | cluster-clamp force, IP, thermal within limits | per row | bench (future) |
| Decision gate (38–41) | bench | curvature scan + coupling coupon | PASS/FAIL | metrology + optical bench (future) |
| Cross (42–47) | inspection | files exist; claims honest | binary | Read / git |

## Features

| name | description | satisfies | depends_on | parallelizable |
|------|-------------|-----------|------------|----------------|
| geometry-spec | sizing tables + curvature math | ISC-1..8 | — | yes |
| fw-addressing-map | np_module_map (done) | ISC-9..18 | — | done |
| two-layer-emf | nested-bowl shell + seam engineering | ISC-19..32 | geometry-spec | yes |
| reliability | cluster clamps, IP, thermal, mold | ISC-33..37 | geometry-spec | yes |
| decision-gate | curvature scan + coupling bench | ISC-38..41 | geometry-spec | no (gates tooling) |
| design-brief | NP-HEX-ZM-001 narrative | ISC-42, 46 | all above | no |

## Decisions

- 2026-08-04 — **SYM-1 and CONTIG-1 recorded; cluster count at the 80-socket
  lattice is 18, not 4–10 or 12 (principal direction).** SYM-1: the cluster
  partition is mirror-symmetric about the sagittal midline. CONTIG-1: a cluster's
  petals must form a contiguous arc — no pendant petal. **CLUSTER-1 is unchanged**;
  both constrain how the unit is applied, not what it is. SYM-1 forces six
  midline-centred clusters (a cluster holding a midline socket must equal its own
  mirror image), which absorb exactly 30 sockets and leave two mirror bands of 25
  needing 6 clusters each — **18 total, provably minimal**, against 12 unconstrained.
  The 50 % increase is accepted because the cluster is both the safety-cut domain
  and the I2C segment, so an asymmetric partition would make a per-cluster safety
  cut asymmetric across hemispheres and split the inclusive-midline membership rule
  across two bus segments. CONTIG-1 was added after the first count-minimal
  symmetric partition was found to contain four pendant petals; it cost **nothing**
  in cluster count (reassignment 73→C16, 75→C18, 27→C8, 31→C9). Criteria:
  ISC-92..96; ISC-69 amended from "3–7" to "3–6 realized, 7 cap".

- 2026-07-20 — **Geometry basis is now a 3D SCAN of the reference helmet
  interior; count is ~80, NOT 30/54 (principal-supplied scans).** Two Scaniverse
  LiDAR scans replaced every idealization. The exterior scan confirmed the metric
  scale (footprint 272×234 mm vs published 273×226) and falsified the 207 mm
  height (packaging; the helmet is ~157 mm rim-to-crown). The interior scan is
  the actual tiling surface (single-sided, radius 1–4 mm inside the exterior =
  wall; [Boa](GLOSSARY.md#boa) dial at the back → front = −ex). Measured over-vertex geodesics
  (nasion→inion 465 mm, ear-to-ear peak 419 mm) are ~15% larger than the
  envelope-minus-guessed-wall ellipsoid, so 40 mm hexes give **~80 sockets**, not
  54. The earlier 30 (skull) and 54 (envelope ellipsoid) models are superseded as
  the BASIS; §3.1–3.3 keep the module-fit math. **Socket lattice and active
  surface are now separated**: a full regular parity-alternating lattice (~80
  sockets), and a software-defined active surface enforced per-element via the
  existing (socket:element) addressing — boundary tiles keep their socket and
  disable out-of-surface elements. This preserves the over-ear audio (lattice
  stops above the ears; ear-adjacent tiles element-masked) and keeps the active
  PBM area (~1040 cm²) above the Neuronic LIGHT baseline. The tiling surface is
  the innermost emitting-face (clear-window) surface, per [the principal](GLOSSARY.md#the-principal)'s
  clear-layer correction: on a concave bowl the count is set there, and module
  thickness projects outward (sets depth/dose-distance, not count). See ISC-81..91,
  brief §3.4. **The generated artifacts are deliberately NOT re-cut yet** —
  gated on REG-1 (10-20 registration vs shell CAD) and ACT-1 (active-surface
  boundary from the audio-cup footprint + coverage targets); baking v1
  LiDAR-derived numbers as final is the failure mode this work prevents (ISC-91).
- 2026-07-21 — **Firmware bound set to 128 = the full 7-bit major domain (committed).** 96 (tried first) was another guessed margin that violated the invariant that the socket bound spans the whole 7-bit field (max socket id = 0x7F), which the round-trip-max test checks; 128 = (1 << SOCKET_BITS) restores it. Supersedes the note below.
- 2026-07-20 — **Firmware bound raised 64 → 96 (committed, principal decision
  "raise the bound").** The scan shows the surface holds ~80 tiles; 64 was a
  guessed ceiling, the same class of unchecked constant that once let a 78-socket
  lattice ship, only here the physics is real. 96 gives margin, fits the 7-bit
  socket field (≤127), NVRAM 6.3→9.5 KB. Chosen over widening the locked 40 mm
  module — let addressing match the physics rather than shrink the physics to a
  guess. Firmware 16/16 green after the change. See ISC-90.
- 2026-07-20 — **The lattice is derived from SKULL ANATOMY, and re-cut from 78
  to 30 (principal request).** [SUPERSEDED as basis by the interior scan above;
  retained for the derivation method.] The helmet is one adult SKU covering 52-62 cm
  (CLAUDE.md §4.4), so the shell is sized to the largest skull in that range:
  62 cm at cephalic index 0.78 gives a 221 x 172 mm skull, a 331 mm
  nasion->inion arc, and a 613 cm2 cranial vault of which ~429 cm2 is tileable.
  The lattice is then CONSTRUCTED: 9 coronal rows at the 34.6 mm hex pitch along
  that arc, each as wide as the ear-to-ear arc at its station, whole tiles only
  -> 1+3+4+5+5+5+4+2+1 = **30**. Corroborated independently by the area quotient
  floor(429/13.86) = 30, and the 429 cm2 reproduces the ~420 cm2 the brief
  carried before the skull model existed.
  Lobes come from real landmarks, not convenience: central sulcus at the C line
  (50% of the arc) divides frontal from parietal, parieto-occipital sulcus at
  the PO line (80%) divides parietal from occipital, and temporal is the LATERAL
  band below the Sylvian fissure (outermost socket of a row, rows >=5 wide,
  38-78% of the arc). Membership: frontal 11, temporal 6, parietal 10,
  occipital 3. Midline sockets 1, 3, 11, 16, 21, 30 belong to both hemispheres.
  All zone definitions were regenerated from this; the four aggregate zones are
  deduped unions of lobe zones and are now themselves diffed against the derived
  lattice, and "Motor / SMA" is derived from the requirements of the ONE
  protocol that uses it (clinical-08-pbm-parkinsons: "bilateral, midline over
  SMA/motor") = row r3 (precentral, 41.4%) minus its temporal sockets = 10, 11,
  12. See ISC-6, ISC-6.1, ISC-77, brief §3.1-3.3.
- 2026-07-20 — **Superseded intermediate: an area-only derivation.** The shipped socket map carried
  78 sockets. At the committed 40 mm module width a hexagon covers
  (sqrt(3)/2)*40^2 = 13.86 cm2, so a ~420 cm2 tileable vault holds
  floor(420/13.86) = **30** tiles. 78 tiles would need W = 24.9 mm - below the
  34 mm workable floor, below the ~90-element embedding floor, and above
  firmware's `NP_HEXMAP_MAX_SOCKETS = 64`. It was never a buildable helmet.
  **The brief's own "~54-64 tile ceiling" was also wrong**: 54-64 tiles implies
  W = 30.0-27.5 mm, likewise below its own 34 mm floor - it reads as "roughly
  double the nominal 27-30" rather than a computed figure. The real ceiling, at
  the smallest workable W (34 mm), is **41**. Both numbers are now derived, not
  asserted: `scripts/sync-socket-map.ts` owns `MODULE_WIDTH_MM`,
  `TILEABLE_VAULT_CM2` and `derivedSocketCount()`, asserts its hex row structure
  sums to the derived count, and emits `NP_SOCKET_COUNT` /
  `NP_SOCKET_NUMBERING_BASE` / `NP_SOCKET_ID_MIN` / `NP_SOCKET_ID_MAX` /
  `NP_TILE_GEOMETRY` to the app and `hardware/np_socket_map_v1.json`.
  **Direction of authority inverted:** skull anatomy is now upstream of
  `00-zones.npps`, which was previously treated as the locked artefact with the
  geometry fitted to it - precisely the inversion that let an impossible lattice
  pass review. See ISC-6, ISC-6.1, brief section 3.
- 2026-07-20 — **Numbering base is enforced, not merely documented.**
  `nppsParser.ts` `parseZoneBlock` now rejects any `sockets:` entry that is not
  an integer in `[NP_SOCKET_ID_MIN, NP_SOCKET_ID_MAX]`, naming the offending id
  and the valid range. Previously the base was documented as 1-based and the
  parser filtered only on `Number.isFinite`, so `[0, ...]`, `[-1]`, `[1.5]` and
  ids past the end of the lattice all parsed cleanly and then addressed nothing
  - or, worse, reached firmware where the major address is 7 bits. See ISC-74.
- 2026-07-20 — **Zone membership and zone unions are sets, enforced by shared
  code.** `common/lib/socketSet.ts` is the single implementation of
  socket-id validation, canonicalisation (dedup + sort) and union; `nppsParser`,
  `protocolEligibility` (`zoneCoverageFor`, `coverageForSockets`,
  `targetSocketsFor`, shortfall aggregation), `helmetInventory` and the
  `HelmetConfig` zone editor all route through it. Midline sockets belong to BOTH
  hemisphere zones of their lobe, so a bilateral protocol referencing a lobe pair
  must address the shared midline socket once; a concatenation double-counted it,
  inflating coverage denominators and double-dosing the site. Fixing
  `zoneCoverageFor` also closed a real defect surfaced by the test suite:
  out-of-lattice ids were being dropped instead of reported as invalid.
  See ISC-75.
- 2026-07-15 — **Mechanical option sequencing (principal decision):** Option A
  (rigid, median-curved 40 mm hexagon) is the committed baseline for the first
  build. Option B (semi-flex tile with rigid center island, curvature imposed by
  the molded socket floor) is the documented FUTURE upgrade path, deliverable as
  a module swap into the unchanged socket interface. Rationale: A honors the
  reliability-first ranking and de-risks the shared/expensive architecture
  (two-layer shell, EMF seam, sockets, addressing) with the simplest, most
  reliable module; the standardized interface keeps B open at no shell cost.
- 2026-07-15 — **Go/no-go still governs A's viability:** the curvature-scan +
  PBM-coupling bench (ISC-38..40) remains the technical gate. PASS → tool A.
  FAIL (real astigmatism worse than Δκ≈0.0039 so rigid can't hit dose coupling
  near the temples) → A is DOA and B is FORCED earlier. The sequencing decision
  does not waive this gate.
- 2026-07-15 — **EMF split placement:** all passive shielding stays on the outer
  bowl (unbroken); the inner bowl carries modules/cluster-clamps/sensors and nests
  inside the envelope. This makes the layer-parting plane a mechanical seam, not
  an aperture in the passive shield. Module cluster clamps are reached by unclamping,
  never by piercing the shield.
- 2026-07-15 — **Firmware addressing/NVRAM map delivered ahead of the mechanical
  gate** (`firmware/hub_control/np_module_map.*`): the addressing contract is
  identical for Option A and Option B, so it is safe to build now. Delegation:
  authored inline (self-contained, fully host+cross verified) rather than via
  Forge — soft delegation floor, show-your-math.
- 2026-07-15 — **Module cluster clamps (principal decision):** modules are clamped
  in clusters (one over-center lever-throw clamp per 3–7-tile cluster with per-module
  spring plungers), NOT per-module levers — a per-module lever does not scale to
  30–41 tiles (interference, short arms, 30–41 failure points). ~4–10 cluster
  actuators, 5–15× fewer moving parts; removes the per-module lever-arm floor on
  hex size. A loose tile is self-detected by the inventory/contact poll → placement
  gate. Cluster size (3–7; 7-flower vs 3-triad) finalized with the lattice work.
  **Accessibility (RISK-22 intent) is carried onto the actuator and likely
  improved**: ejector springs self-present the module and the plate auto-reseats
  the whole cluster, so an impaired user (Parkinson's/post-stroke) makes ONE coarse
  low-force action instead of N precise placements — PROVIDED the actuator is a
  large easy-grip lever-throw, not a small twist cam. Validate by HFE formative.
  See ISC-69/71/72/73, brief §5.4a, gate MECH-2.
- 2026-07-15 — **Protocol ↔ module-map matching (principal design, from user):**
  every protocol carries a required module map (per socket: DONT-CARE or a
  type-subset mask); a protocol is runnable only if the inserted modules match it.
  Standard maps shipped (All-T1-A; standard T1-A/T1-B mix; deep-PBM T1-C) plus
  user-defined; OTA extends valid type specifiers as new types appear. The
  delivered firmware primitive `np_module_map_check_placement()` (per-socket
  type_mask requirements) is exactly this matcher; the safety presence-gates (Oz
  for visual, montage for tES) are mandatory sub-cases. Added NP_ELEM_DUAL_ELECTRODE
  so the T1-B electrode satisfies both EEG and tES requirements. See ISC-58..70,
  brief §4a, gates REG-1/SMART-1/SW-1.
- 2026-07-15 — **T1 module-type taxonomy (principal decision):** three tile
  types — T1-A base PBM (660/808, no EEG), T1-B EEG/electrode (dual-rated Ag/AgCl
  electrode covering EEG + BES/tACS/tDCS, plus reduced 660/808 PBM), T1-C 1064
  smart PBM (no EEG). tES needs no separate type because T1-B's electrode is
  dual-rated; T1-B keeps base PBM for continuous coverage; an EEG+1064 4th type is
  a deferred grow-to-4. T2 adds only T2-D (1170 nm laser); qEEG-21/HD-tDCS/clin-
  tACS reuse T1-B; TMS coil + cervical VNS are non-tile. Enabling decision to
  confirm: adopt dual-rated Ag/AgCl for T1 (currently [semi-dry](GLOSSARY.md#semi-dry-electrode) [hydrogel](GLOSSARY.md#hydrogel)). See
  ISC-49..55 and brief §4a.
- 2026-07-15 — **Clamp-latch pattern (supersedes the earlier 4 = ant-C + PL/PR
  + PC):** symmetric **four-corner AL/AR/PL/PR**. Same latch count, but it
  brackets front-center and back-center spans with even force and flanks the
  forehead bridge, vs. the front-center layout that triple-covered the
  PL/PR-bracketed back and under-served the front. The blind-mate sensor/coil
  connector becomes a **standalone posterior-center boss** (decoupled from the
  clamp pattern — a connector need only mate on closure). Residual weak spots (two
  side spans over the ears; back-center PL–PR span) are verified by the new gasket
  line-pressure gate (ISC-48 / brief EMF-3), not asserted. Supersedes ISC-22/24/26
  and brief §5.3c/§5.4/§5.7.
- 2026-07-15 — **Active-cancellation placement (supports ISC-26):** Helmholtz
  coils on the outer bowl, fluxgate sensors on the inner bowl. Coils need
  enclosing uniformity, co-design with the mu-metal, separation from the µV EEG
  leads they protect, and fixed (never-opened) geometry — all favoring the outer
  bowl; sensors sample near the scalp. Full rationale in NP-HEX-ZM-001 §5.3.1.
- 2026-07-20 — **Protocol wire format v2 — sockets on the wire.** The addressing
  layer (`np_module_map`) shipped ahead of the wire format that feeds it, so the
  compiler still emitted the retired five-bit zone mask and the whole lattice
  stopped at the app boundary. v2 gives each command a variable-length target
  block: `NP_PROTO_TARGET_SOCKET_MASK` carries a 16-byte socket bitmap;
  `NP_PROTO_TARGET_SLOT` keeps the genuinely fixed devices.
  **Bitmap over address list** is the load-bearing choice — inclusive membership
  puts midline sockets in both hemisphere zones, so a union names them twice and
  a list would double-drive those modules (double J/cm²); a bitmap cannot express
  the duplicate, so dedup stops depending on producer discipline.
  **`slot_mask` → `slot_id`** because the mask was a `uint8_t` dispatched by
  `(mask >> slot) & 1`, making slots 8–16 unnameable — which is why every
  non-PBM modality was compiled to `0x01`, the PBM driver's slot. Each remaining
  slot is one device, so an index says what a mask only obscured.
  **Retired selectors refuse to compile** rather than migrating on a guess: v1's
  `front` bitmask and `00-zones.npps`'s stated migration target disagree (the old
  mask cut the parietal pair across front/rear), and `nppsParser.ts` and
  `00-zones.npps` disagree about the numeric base. Both disagreements resolve to
  wrong-site dosing, so the compiler names the migration target and stops. No
  shipped protocol used either form; `defaultParams()` moved to named "All".
  **Scope held at parse + resolve:** `dispatch_command()` fails closed on a
  socket target (OI-HUB-SOCKET-01) because the control registry is slot-indexed
  and the safety-MCU enable bitmap is per-zone-slot; falling back to the slot
  path would deliver stimulation the protocol never named.
  Delegation: authored inline and cross-reviewed by Forge (GPT-5.4) — the work is
  one contract expressed in two languages that must agree byte for byte, which
  splits badly across parallel authors.
- 2026-07-15 — **CLAUDE.md integration deferred:** the redesign is a study; the
  big locked docs/status/pending-decisions.md + docs/reference/durability-maintenance.md tables are not edited until the go/no-go PASS
  promotes it. Prevents recording an un-gated decision as "locked".
- 2026-12-30 — **The helmet's design basis changed (principal decision; decision log, 2026-12-30).** It replaces the
  2026-07-15 entries on Option A, the clamp clusters and the two bowls, which stay above as the record. One shell with a
  screwed-in socket frame; one rigid flat hexagon, 45 mm across flats and 14 mm deep, with one cut corner as its key; 31
  sockets as helmet version 2, after a trial shell; a catch on each module, pressed in by hand and released with a tool.
  The two-bowl design is the fallback if the test piece fails. Calculated, not built.

## Changelog

- conjectured: minimising the number of clusters, subject to the cluster unit
  (CLUSTER-1) and midline symmetry (SYM-1), would fully determine the partition.
  refuted_by: the count-minimal symmetric partition contained four **pendant
  petals** — petals whose only in-cluster contact is the centre (sockets 27, 31,
  77, 80). Count is a property of the partition; *shape* is not constrained by it.
  Because the cluster's structural member is the clamp plate rather than the tile
  group, and the plate cannot bridge a gap owned by an independently-actuated
  neighbouring cluster, a pendant petal forces a ~40 mm cantilever arm necked to
  ≤23.09 mm — which under-seats that plunger and creates a withdrawal snag path.
  learned: an optimisation states its objective and inherits everything else as
  unconstrained. CLUSTER-1's prose ("drop OUTER petals") implies contiguity, but
  implication is not a constraint a solver can see — it had to be stated as one.
  Note the defect also **defeated the metric CLUSTER-1 optimised** (clamp-plate
  stress and deflection, measured via the cluster's longest dimension) without
  breaking CLUSTER-1's stated rule, because a pendant petal does not lengthen the
  cluster. A rule and the reasoning that justifies it can diverge silently.
  criterion_now: ISC-93, ISC-93.1, ISC-93.2.

- conjectured: a cluster count recorded in the parent brief could be reused
  downstream without re-deriving it.
  refuted_by: NP-HEX-ZM-001 §5.4a's "4–10 clusters" was a **30-socket-lattice**
  figure; NP-HW-HEXTILE-001 Rev 1 carried it to the 80-socket lattice and sized the
  safety-MCU VLED switch count, the I2C pull-up count and the cluster-board BOM off
  it. Two further generations of the number (`ceil(n/8)` = 10, and 12) were live in
  peer documents simultaneously, none of them the answer under the standing
  decisions.
  learned: a derived quantity must carry the basis it was derived against, or it
  will be lifted out of context. The fix is not only to correct the consumer but to
  annotate the source — the origin figures now carry a do-not-quote banner.
  criterion_now: ISC-94, ISC-95.

- conjectured: a careful geometric model of the tiling surface (skull anatomy,
  then a helmet-interior ellipsoid from the published envelope) would give the
  right socket count.
  refuted_by: a 3D scan of the actual helmet interior. Every idealization was
  wrong in a specific way — the skull ignored the standoff, the ellipsoid shrank
  a published EXTERIOR by a guessed 3 mm wall, and the published 207 mm height
  was packaging (real ~157 mm). The measured surface is ~15% larger in every
  arc, giving ~80 sockets, not 30 or 54.
  learned: for a physical quantity, a measurement beats any model built on
  published spec sheets and reasonable assumptions — and it retires the
  assumptions wholesale (SHELL_WALL_MM, the ellipsoid, the envelope height, the
  cephalic index). The scan also settled two things no model could: that the
  count exceeds the firmware bound for real (raise the bound, don't shrink the
  physics), and that socket lattice and active surface are DIFFERENT objects —
  the lattice is a full regular tessellation, the active surface a software mask
  over it, so boundaries (rim, ear, coverage) are enforced per-element rather
  than by omitting whole tiles.
  criterion_now: ISC-81..91.

- conjectured: correcting the count was an arithmetic problem — compute
  floor(vault area / hex area) and re-cut the lattice to it.
  refuted_by: an area quotient assumes 100% packing of whole hexes inside an
  arbitrary boundary on a doubly-curved cap. It is a legitimate FALSIFIER (it
  correctly kills 78) but not a generator, and asserting `===` against it shipped
  the theoretical maximum as if it were a design output. An intermediate fix
  papered over this with a hand-picked PACKING_EFFICIENCY constant, which merely
  moved the unexamined number.
  learned: derive the lattice by CONSTRUCTION, not by quotient — place rows at
  the real hex pitch along the real nasion->inion arc and take whole tiles. The
  floor per row is what accounts for boundary waste. Then keep the area quotient
  as an independent bound: two methods that share inputs but not machinery
  agreeing at 30 is evidence; one method asserted as equality is not.
  criterion_now: ISC-6, ISC-6.1.

- conjectured: lobe zones could keep their existing shape (outer columns of the
  widest rows are temporal, bands split by row index) once renumbered.
  refuted_by: that rule is positional convenience, not anatomy — it made
  temporal membership a function of row width alone, so a re-cut lattice
  silently moved the lobe boundaries. Skull geography fixes them: the central
  sulcus is the C line at 50% of the nasion->inion arc, the parieto-occipital
  sulcus is the PO line at 80%, and temporal is a LATERAL band below the
  Sylvian fissure with its own front-to-back extent.
  learned: expressing row position as a fraction of the nasion->inion arc makes
  the lattice register to the 10-20 system by construction, which turns the lobe
  assignment into a lookup against real landmarks AND surfaces a constraint
  nobody had stated: at 34.6 mm row pitch a 40 mm tile cannot resolve adjacent
  10-20 lines (~33 mm apart), so Fp1/Fp2 collapse onto one socket. That is a
  montage constraint the module size imposes, and it belongs in REG-1.
  criterion_now: ISC-77, ISC-80.

- conjectured: the shipped 78-socket lattice was consistent with the geometry
  study, whose stated ceiling of ~54-64 tiles merely needed the count nudged
  down to fit.
  refuted_by: multiplying it out. Hex area (sqrt(3)/2)*W^2 against a ~420 cm2
  vault puts 78 tiles at W = 24.9 mm and 54-64 tiles at W = 30.0-27.5 mm - both
  below the study's OWN 34 mm workable floor. The ceiling was not a bound the
  lattice had exceeded; it was itself unbuildable, and appears to have been
  "double the nominal 27-30" rather than a computed number.
  learned: a derived quantity written down as a literal stops being checkable,
  and every downstream copy makes the error more expensive to find. The count
  had four independent literals (brief, sync script, zone file, tests) and not
  one of them was the arithmetic. The fix is not a better literal but an
  executable derivation with an assertion between it and the artefact - and
  inverting the direction of authority, so geometry constrains the zone file
  rather than the zone file constraining geometry.
  criterion_now: ISC-6, ISC-6.1, ISC-76.

- conjectured: documenting the socket numbering base and the set semantics of
  zones was sufficient for consumers to honour them.
  refuted_by: `parseZoneBlock` filtered on `Number.isFinite` alone, so socket 0
  and out-of-lattice ids parsed cleanly; and zone unions were open-coded per call
  site, so midline sockets - members of both hemisphere zones of their lobe -
  were double-counted. Routing coverage through shared code immediately exposed a
  further defect the docs had not prevented: invalid ids were being dropped
  rather than reported.
  learned: a documented invariant with no executable enforcement is a comment.
  Shared, tested primitives are the enforcement; prose is the explanation of why
  they exist.
  criterion_now: ISC-74, ISC-75.

- conjectured: a single fixed-curvature rigid hexagon cannot fit an astigmatic
  vault within PBM coupling tolerance at a useful size.
  refuted_by: the sagitta math — curving to the curvature-median doubles the
  allowable width vs flat, putting the ≤1.1 mm worst-case mismatch at W≈40 mm,
  inside the PDMS-standoff + gasket budget.
  learned: the fit ceiling and the bezel/lever/embedding floor are set by
  DIFFERENT constraints, so a genuine size sweet spot (38–42 mm) exists.
  criterion_now: ISC-1..5.

## Verification

- **Artifact state (2026-07-20, REGEN-1):** the generated artifacts now hold the
  scan-grounded **80-socket** v1 lattice (widths 3 6 7 8 9 8 9 8 7 6 5 4). `bun
  scripts/sync-socket-map.ts --check` -> "80 sockets - all 8 lobe zones reproduced
  exactly from 00-zones.npps"; web `vitest run` 197/197; firmware `ctest` 16/16
  (firmware untouched). The one-model gap between the ISCs (ISC-81..91) and the
  shipped code is **closed on v1**: on explicit principal direction REGEN-1 re-cut
  `sync-socket-map.ts`, `00-zones.npps`, and `socketMap.generated.ts` from the
  scan-grounded lattice. The artifacts remain **PROVISIONAL** — REG-1 (10-20
  registration vs shell CAD) and ACT-1 (active-surface boundary) are still open,
  and the row/lobe boundaries and active surface must be confirmed there before
  any clinical placement/dosing claim.
- ISC-81, ISC-82, ISC-83, ISC-90: derived from the scan analysis — axial ray
  test (interior single-surface), PCA de-tilt, footprint 272×234 vs published
  273×226 (scale), 157 mm measured height vs 207 mm published, geodesic arcs
  465/419 mm; firmware bound set to 128 (full 7-bit major domain) with `ctest` green.
- ISC-6, ISC-6.1, ISC-76, ISC-77 (interim model): the validator re-derives all
  four aggregate unions and asserts "All" covers every socket - both were
  verified to FAIL loudly against a stale zone file, evidence they are
  load-bearing. "stays within the firmware major-address ceiling" now checks
  NP_SOCKET_ID_MAX <= 128 (full 7-bit major domain, ISC-90).
- ISC-78, ISC-79: `npps-zones-conditions.test.ts` - serializer refuses a zone
  with ids [0, 4, 999] and canonicalises [5,3,5,1] -> [1,3,5] with the output
  re-parsing; `[true, 4]`, `[0x10]`, `[1e1]`, `[[5], 4]` all rejected;
  `socketSet.test.ts` "agrees with toSocketSet on every input" pins the two
  validators together across 12 adversarial values.
- ISC-74: `npps-zones-conditions.test.ts` - socket 0, negative, fractional,
  past-end all throw /is not on this helmet/; the error names both the offending
  id and the range; both range ends accepted. Verified against the derived
  bounds, not literals.
- ISC-75: `socketSet.test.ts` (18 checks) - dedup, sort, invalid separation,
  Set/array/string input, idempotent self-union, union never exceeds the socket
  count; `protocolEligibility.test.ts` asserts each aggregate zone equals
  `unionSockets` of its lobe zones and that a lobe pair's union is strictly
  smaller than the concatenation. Regression found and fixed en route:
  `zoneCoverageFor` dropped out-of-lattice ids instead of reporting them.
- Suite state 2026-07-20: web `vitest run` 184/184 pass across 8 files;
  `tsc --noEmit` clean; firmware `ctest` 16/16 pass.
- ISC-9,10,13,14,43,44: `ctest --test-dir build -R np_module_map_tests` → Passed;
  full host suite 16/16; `arm-none-eabi-gcc -Werror` object build clean.
- ISC-11,12: host tests `same UID → not re-inventoried`, `uid change →
  re-inventoried`, `over-max → CMD_TOO_MANY`, `NULL-cb → NOT_PRESENT` all PASS.
- ISC-15 (partial): serialize/load + CRC reject tests PASS; live Config HAL open.
- ISC-59,60: `np_module_map_check_placement()` + NP_ELEM_DUAL_ELECTRODE — 10
  placement host tests PASS (Oz-present OK, missing-electrode NOT_PRESENT + reported
  socket, dual electrode satisfies EEG and tES, incomplete montage, empty/NULL).
  73/73 map checks; full host suite 16/16; Cortex-M7 `-Werror` clean.
- ISC-74..87: `np_protocol_tests` 56 host checks PASS + `np_mod_stim_tests` 21
  PASS; full firmware host suite **18/18** green. `hubCompiler.test.ts` 41 checks
  PASS against the real `protocols/predefined/00-zones.npps`; app suite
  **199/199**; `tsc --noEmit` clean. `np_protocol.c`, `np_session_runner.c`,
  `np_module_registry.c` and `np_mod_stim.c` compile clean under
  `arm-none-eabi-gcc` Cortex-M7 `-Wall -Wextra -Werror`.
- ISC-83.1..83.3: `np_mod_stim_tests` was regression-checked against the pre-fix
  driver — 11 of its 21 checks fail there, including `control: tDCS drives the DC
  ramp path, not the AC waveform`. The suite earns its place rather than merely
  passing.
- ISC-76 specifically: `dedup: union of both frontal zones selects 19 sockets,
  not 22` (host) and `delivers overlapping zones once per socket` (app) — the two
  frontal zones list 11 sockets each and share midline 1, 5, 13.
- ISC-82 specifically: `slots: every slot above 7 is addressable (v1 could not
  name them)` covers all eleven.
- ISC-88, ISC-89: NOT verified — deliberately out of scope, tracked as
  OI-HUB-SOCKET-01/02 in brief §7.
- Remaining ISCs: pending brief authoring (geometry/EMF/reliability/gate) and
  future hardware benches — tracked, not yet verified.
