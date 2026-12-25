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

**Progress log** (for resuming): see the end of the file.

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
| Lens rim and goggle arm | `NP-TOOL-LENS-001` (`docs/np_tool_lens_001.docx`) |
| Hex-tile shell | `NP-TOOL-HEXTILE-001` |
| Socket bodies and 19-contact array A3 | none yet; blocked on `OI-SHELL2-03(b)`, and `OI-MMSOCK-12` requires the 19 → 20 contact change before socket tooling |
| Cluster clamp plate and over-centre actuator A7 | none yet; `MECH-2` |
| Temporal stability wing A27 | none: "no geometry and no specification" (`OI-TSHELL2-03`, `NP-TOOL-SHELL-002` §3.1) |
| Blanking plug A26 | `NP-HELMET-GEOM-001` §3.1, §4 |
| Tethered covers A22, hard case A23 | `NP-ART-001` rows A22, A23 |

### 1.4 Features removed from the shell

| Retired | Where it went | Cite |
|---|---|---|
| F-01 zone-slot anchor posts ×5 | Not carried. Empty sockets take a blanking plug held by the cluster clamp and socket key; posts would sit on the clamp-boss and seal lands | `NP-TOOL-SHELL-002` §2, §4.1, §4.2 |
| F-02 hub port cover posts ×3 | `NP-TOOL-HUB-001` F-02 | §2 |
| F-03 EEG cable channel 8 × 5 mm | Not carried; re-derive only if `OI-EEGNET-01` goes to the geodesic strut net | §2 |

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

## 3. Radial stack

(filled from `NP-HELMET-GEOM-001` §2)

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

### 4.3 Sockets and blanking plugs (`NP-TOOL-SHELL-002` §4.1, §4.2)

- Sockets are on the inner bowl's scalp-facing face.
- An empty socket takes a blanking plug A26: overmoulded PC core, LSR seal face, opaque, identical hex footprint. It is held by the cluster clamp and the socket key; there is no shell feature.
- The plug asserts `SEAT#`. A cluster's 24 V switch conducts only when every socket reads seated.
- Removed plugs stow in hard case A23, with no tether.

- **Interlock H-2 has no owner.** It is absent from CLAUDE.md §4.2, `firmware/safety_mcu/src/` (no input), `NP-HW-HUB-001`, `NP-DRV-SHELL-002` §7 (no pin or conductor) and §4.3 (no contact group), and `NP-RISK-004` (no hazard row). Four sensor signals crossing at the boss need contact positions and a segregation class (`OI-SHELL2-02`); crossing at the latches, the latches need contacts. To settle before `MECH-1` cuts: `OI-TSHELL2-02` (`NP-TOOL-SHELL-002` §5.2).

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

## 5. Fit, mass, ingress, cleaning, thermal

## 6. Ellipsoid, measured surface, documented dimensions

## 7. Contradictions

- **C-01. "L0/L1" has three meanings.** Radial stations in `NP-HELMET-GEOM-001` §2 (L0 = scalp-contact face, L1 = inner bowl); EMF layers (L1 CFRP, L2 mu-metal, L3 palladium, L5 port filters); old artifact labels (L0 = outer bowl). `NP-TOOL-SHELL-002` §1.4 resolves it by writing "outer bowl", "inner bowl" and "EMF Ln".

- **C-02. Where RISK-20's CFRP seal rims are.** `NP-RISK-002` says the rim "moved from 5 shell slots to ~80 socket rims". Those rims are on the inner bowl, which is glass-filled PBT with co-moulded LSR lands (`NP-HELMET-GEOM-001` §3.1, §3.2). `NP-TOOL-SHELL-002` §5.6 observes that the only CFRP seal seats left are the outer bowl's lip and bead groove, so RISK-20 shrinks to one continuous seat if that holds. It is an observation for `OI-RISK4-05` and does not close RISK-20.

## 8. Open items that block CAD

- **Six items must close before `MECH-1` can cut** (`NP-TOOL-SHELL-002` §5.5): `OI-THCOOL-06`, `OI-SHELL2-02`, `OI-TACSDRV-04`, RISK-20, `OI-UPG-05`, `OI-TSHELL2-02`. Two more verify the result and can move it: `EMF-3` (can add a latch) and `EMF-1` (can reject the stack); both need a first article (`NP-FAI-SHELL-001`). Only H-2's ownership needs a new principal decision.

## 9. Missing

---

## Progress log

- Done: `NP-TOOL-SHELL-002` header to §5.6, and the first rules of §6. Next: §6 rest, §7, §8.
