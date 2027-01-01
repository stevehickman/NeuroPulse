# Shell Socket Interconnect Architecture

**Project:** NeurOne

**Document:** NP-DRV-SHELL-002

**Revision:** 16

**Date:** 2027-01-01

**Status:** DRAFT

**Effective Date:** —

**Author:** NeurOne Mechanical + Hardware Engineering

**Approved By:** — (unapproved; see §1.2)

**References:** [NP-HEX-ZM-001](np_hex_zm_001.md) Rev 1 (§3.4 lattice, §4a taxonomy/SMART-1, §5 two-bowl shell + cluster clamps, §7 open items); [NP-HELMET-GEOM-001](np_helmet_geom_001.md) Rev 1 (§0 L0–L3 layer topology, §2 radial stack-up, §3.2 L1 material constraints); **[NP-HW-HUB-001](np_hw_hub_001.md) Rev 5** (§3.1 cluster-controller tier, §5 three-tier I2C, §7.4 interface contract, §7.5 synthesis, §8.1 controller BOM, §8.3 STM32G071 selection, OI-HUB-C07/C15/C17/C18/C19); **[NP-HW-HEXTILE-001](np_hw_hextile_001.md) Rev 3** (D-3 on-module driver, D-4 on-module TIA — **not adopted**, D-5 **19-position** socket, D-6 24 V rail, D-7 32-segment I2C, §7.1–7.2 socket interface, §8.2.1 cluster derivation, §8.2.2 connector options, §8.4.1 enable class split, OI-HEXTILE-13/14); **[NP-THERM-BEZEL-001](np_therm_bezel_001.md) Rev 1** (§4.5 bezel height); **[NP-THERM-CFD-C2-001](np_therm_cfd_c2_001.md) Rev 1** (§7 inter-bowl stagnant-air resistance); [NP-HW-FPC-001](superseded/np_hw_fpc_001.md) Rev 5 (superseded — dual-PD, TIA saturation analysis); [NP-DRV-SHELL-001](superseded/np_drv_shell_001.docx) Rev 2 (superseded — bend-radius basis, EEG separation); [NP-OPT-PSF-001](np_opt_psf_001.md) Rev 1; [CLAUDE.md](../CLAUDE.md) §3, §4.1–4.5, §5.1; [IPC-2223D](https://webstore.ansi.org/standards/ipc/ipc2223d2016); [IEC 60068-2-21](https://webstore.iec.ch/en/publication/59705)

**Related Issues:** —

**Gate:** NP-COORD-001 G2 (pre-tooling) — this document is an input to shell tooling release

**IEC 62304 Class:** N/A (hardware architecture; safety-MCU firmware implications flagged, not specified here)

**Supersedes:** NP-DRV-SHELL-001 Rev 2 (architecture replaced, not revised — see §1.2)

**Parent Document:** None

---

> **⚠ 2026-12-30: the mechanical basis of this document is replaced** ([decision log](status/completed-decisions.md), 2026-12-30).
> It was written for 40 mm domed modules in ~80 sockets on the inner of two bowls, held by cluster clamps. The new design
> has one shell with a light socket frame screwed inside; one rigid flat hexagon, 45 mm across flats and 14 mm deep, for
> every socket; 31 sockets, as helmet version 2
> after people have worn a trial shell; and a catch on each module. The two bowls are the fallback. All of it is
> calculated, not built. The networks, the socket count of version 1, the cluster count, and every requirement, check and
> safety enable below stand as written until this document is revised for the new design.

> **Rev 5 (2026-09-25) — the `SAFE_EN[n]` polarity conflict is resolved (GitHub #437; `NP-RISK-004` §2.2 adopted). No BOM, network, socket or connector change.**
> `SAFE_EN[n]` stays active-high and keeps its name. The "opposite convention" was the safety-MCU
> pin `PBM_CRANIAL_EN#`, on the other side of an inverting buffer that no hardware document
> specified. `NP-HW-HUB-001` **HUB-REQ-C06** now specifies it, together with the active-high
> `PBM_CRANIAL_PERMIT` it drives. §6 is annotated. **SH2-DRC-13 is restated:** it named the
> Safety MCU as `SAFE_EN[n]`'s commander, which HUB-REQ-C05 had already overturned. It now checks
> both nets and the AND, so `NP-REV-SHELL-001` can move it off BLOCKED. RISK-SHELL-03's score is
> not re-assessed here (`NP-RISK-004` OI-RISK4-06).

> **Rev 4 (2026-08-18) — editorial only. No design decision, count, network or BOM figure changed.**
>
> Companion to `NP-HW-HUB-001` Rev 6, which closes **OI-HEXTILE-14**. This document had already adopted `NP-HW-HEXTILE-001` §8.2.2's recommendation at Rev 2 — **18 clusters, 20 provisioned connector positions, D-7's 32-segment tree** — so it was never the open half of that item; the counts here are unchanged and remain correct. **OI-SHELL2-09(ii) is updated** to record that the `NP-HW-HUB-001` §7.4 connector half is now done, and to name the four further places the re-size reached that the item had not listed (HUB-001 §6.3, §5.2, §8.2/§8.5, HUB-DRC-C02).
>
> **Two revision-label defects introduced by `NP-CONV-001`'s letter → integer sweep are fixed:**
>
> 1. **The Hub PCB is `Rev C`, and keeps its letter.** `NP-CONV-001` §4.2 exempts PCB revisions from the integer conversion, but §7's subsections had been converted anyway — §7 was titled *"Hub PCB Rev C interface contract"* while its own subsections read *"What Rev 3 must provide"*. That is not merely inconsistent: this document separately cites `NP-HW-HUB-001` **Rev 3** as a *document*, so "Rev 3" had two referents and a reader could not tell a board from a specification. §7.1/§7.2/§7.3 and the §2 topology diagram now say **Hub PCB Rev C** explicitly.
> 2. **This document's own revision was still written `Rev B` in nine places** after its header had moved to integers — the §5.3 conductor table, the §5.4 rail table, the §9.2 self-field row, the §7.1 contract column, four open items and the head banner. All now read **Rev 2**, and peer citations carrying letters are given integer revisions.
>
> **The 12 → 11 conductor reduction is still not taken**, consistent with Rev 3: OI-HUB-C07's closure unblocks it, but HUB-REQ-C05 leaves open how the Class B per-cluster gate is commanded, so provisioning stays at the more forgiving 12 conductors / 20 positions.

> **Rev 3 (2026-08-16) — OI-HUB-C07 decided; §6 and §7.1/§7.1a reconciled. Documentation only; no BOM, no network, no socket change.**
>
> Safety review closed **OI-HUB-C07** / **OI-HEXTILE-13** (`NP-HW-HUB-001` Rev 4 §7.2.1;
> `NP-HW-HEXTILE-001` Rev 5 §8.4.1). **§7.1a's conditional is now ADOPTED**, which resolves this
> document's own §7.1 row and the §6 layer table.
>
> | Item | Rev 2 | **Rev 3** |
> |---|---|---|
> | Safety-MCU enable GPIO (§7.1) | **18 (20 provisioned)** — or 1, per §7.1a | **1 broadcast Class C line** |
> | Per-cluster `SAFE_EN[n]` gates (§6) | 18, class unstated | **18 retained — IEC 62304 Class B** |
> | §7.1a status | PROPOSED and conditional | **ADOPTED** |
> | Cluster tail conductors | 12 | **12 — unchanged pending OI-HEXTILE-14** |
> | Connector positions | 20 provisioned, 18 populated | **unchanged pending OI-HEXTILE-14** |
>
> **Two things this revision deliberately does NOT do.** (1) It does **not** take the 12 → 11
> conductor reduction or re-open the connector count. §7.1a's own instruction — *"Rev C must be built
> against 20 positions and 12-conductor tails … do not pre-empt it by provisioning 11"* — was
> conditional on OI-HUB-C07, but the count itself belongs to **OI-HEXTILE-14**, which is a separate
> item and is coordinated here, not absorbed. (2) It does **not** resolve `RISK-SHELL-03`, the
> `SAFE_EN[n]` polarity conflict and this programme's only CRITICAL risk entry. That conflict
> **changes basis** under the decision — the disputed line is now a Class B availability gate rather
> than a Class C stimulation enable — and the changed basis is recorded at §6. It is **not
> re-scored**: re-scoring is hazard analysis, not editorial correction (the `NP-FMEA-001` Rev 4
> precedent). Owner remains Safety + EE Lead under **OI-RISK4-01**.
>
> One new requirement lands on this document's hardware: **HUB-REQ-C05** (`NP-HW-HUB-001` §7.2.2) —
> the Class B per-cluster gate must be commanded from a tier *above* the cluster controller that
> carries it (§3.2), or a wedged controller becomes uncuttable at exactly the granularity the gate
> exists to provide.

> **Rev B (2026-08-11) — five Rev 1 positions overtaken by peer decisions. Nothing is silently
> overwritten; each replaced position is stated, sourced, and given its surviving reason.**
>
> Rev 1 was written on 2026-07-29 and has had one commit since. In the same window
> `NP-HW-HUB-001` reached Rev 3, `NP-HW-HEXTILE-001` reached Rev 2, and four principal decisions
> landed. Five Rev 1 positions do not survive that traffic, and other documents had begun to
> inherit them.
>
> | # | Rev 1 position | Rev 2 position | Basis | Where |
> |---|---|---|---|---|
> | 1 | Cluster carrier is **passive** — I2C segment switch, TIA/mux/ADC, electrode mux, power gate, no MCU | Cluster **controller** — adds an **STM32G071 (UFQFPN32)**, PCA9548A, 16:1 PD current mux, one shared switched-gain TIA (DG2788A), 8:1 NTC mux + ADC, cluster power gate | Principal direction 2026-08-11: NP-HW-HUB-001 Rev 3 §3.1/§8.3 prevails. **HUB-001 §3.2's own justification is NOT carried forward** — see §3.2a | §3.2, §3.3, §5, §7, §10.1 |
> | 2 | N1 bus rail **12 V** (est., OI-SHELL2-01) | **24 V** — vault bus current ~2.9 A → **~1.46 A**, I²R quartered, N1 conductor and gate part class re-rated | **OI-HUB-C17b ADOPTED** HEXTILE **D-6**; propagation requested by **OI-HUB-C18**. **OI-SHELL2-01 CLOSES** | §5.1, §5.4, §7.1, §9.3, §10.1, §12 |
> | 3 | **12 clusters** at the 80-socket lattice; **16** connector positions provisioned | **18 clusters**, provably minimal; **20** connector positions provisioned; two-level `8 × ≤2 = 16` I2C tree replaced by D-7's **32-segment** tree | **CLUSTER-1 + SYM-1 + CONTIG-1** (principal, 2026-08-04); derivation NP-HW-HEXTILE-001 §8.2.1; recommendation §8.2.2. **This is OI-HEXTILE-14** | §3.1, §3.4, §5.3, §6, §7.1, §10.1, §11, §12 |
> | 4 | Bezel height not stated; peers split 1.0 mm vs 2.5 mm | **1.0 mm** wherever bezel height binds | Principal direction 2026-08-11. NP-THERM-BEZEL-001 §4.5 is the only **calculated** value; the 2.5 mm figure appears in NP-HEX-ZM-001 §3.1 only as a table column header and was never derived | §4.1 note |
> | 5 | Passive carrier raised no inter-bowl thermal load | Eighteen **active** controller boards dissipate into the inter-bowl gap, which NP-THERM-CFD-C2-001 §7 characterises as **stagnant air (0.231 m²K/W — the dominant term in the outward path)** | New consequence of change 1; nobody owns it | **OI-SHELL2-11** (new), §10.3 |
>
> **The coupling change 1 creates, stated rather than buried.** Rev 1's passive carrier — and
> NP-HW-HUB-001 §7.5.3, which inherited it verbatim ("the carrier stays passive-plus-switches with
> no MCU, which is SHELL-002's model") — were both **conditional on NP-HW-HEXTILE-001 D-4**, which
> moves the TIA and ADC on-module so the carrier loses its analog front end entirely. Keeping the
> front end on the carrier is the opposite of D-4. **This decision therefore effectively resolves
> OI-HUB-C17c against D-4**, and §3.3a records what that costs and what it buys. It is the
> **conservative** side of C17c's own stated worry — ADC drift 25 → 62 °C against the ±15 % dose
> claim (FAI-SM-06), which a cooler carrier-mounted ADC never faces — but **C17c's other half is
> untouched and remains open**: whether continuous on-tile dissipation fits inside the 42 °C face /
> 62 °C junction envelope is a question about the module heat-sink path, and nothing here answers it.
>
> **A sixth change, added during review: the socket contact count is now DECIDED at 19.** It is not
> settled by the MCU decision — that only changes its terms, because NP-HW-HUB-001 §7.5.2's 14–15
> synthesis figures assumed D-4 deletes network N3, and **N3 survives**, so those figures no longer
> apply. §5.1 works the question through from the surviving networks rather than restating three
> stale numbers: `SEAT#` adopted from D-5, `SYNC` and `DGND` retained with reasons, 2 reserved
> dropped, N3 retained → 17; then **`VLED+`/`PGND` = 3+3 by principal decision, 2026-08-11**, under
> the rule *loss of any one contact must still leave ≥2× derating* → **19**. Rev 1's 18, D-5's 16 and
> HUB-001's 14–15 are all superseded, and **`NP-HW-HEXTILE-001` §7.1–7.2 must be co-revised**
> (OI-SHELL2-09). Two consequences: **REQ-SKT-01** makes the two-staggered-row pad array binding
> rather than advisory, and the clamp-plate load — despite two more contacts — lands *below* Rev 1's,
> because the 18-cluster partition caps a plate at 6 tiles rather than 7 (§5.1.6).

> **P-1 and P-6 ([the principal](GLOSSARY.md#the-principal), 2026-09-23, `NP-FW-MMSOCK-001` §7.2; written in by `OI-MMSOCK-12`)
> change the electrode half of this document.** The count is now **20**: the [T1-B](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d) carries two
> electrodes, and the second, recording-only one is `ELEC_REC`, under the shared `ELEC_SHLD`
> (§5.1.4). The per-cluster electrode mux takes two inputs per socket (§3.5). [T1](GLOSSARY.md#t1) [tES](GLOSSARY.md#tes) through the
> lattice is [tACS](GLOSSARY.md#tacs) only, on `ELEC`, where its pod fits the per-phase ceiling; T1 [tDCS](GLOSSARY.md#tdcs) runs on pads
> outside the lattice (P-1). The change lands on both tiers (`REQ-UPG-03`). The 20th pad's position
> (SH2-DRC-05a) and the clamp force at 20 (`OI-SHELL2-03` (b)) are open.

---

> **⚠ DRAFT — NOT A TOOLING BASELINE.** The socket lattice this document routes to is itself
> **[PROVISIONAL](GLOSSARY.md#provisional-placeholder-uncalibrated-unvalidated)** (NP-HEX-ZM-001 §3.4: the ~80-socket v1 lattice is stamped provisional pending
> gates **[REG-1](GLOSSARY.md#reg-1)** and **[ACT-1](GLOSSARY.md#act-1)**). An interconnect cannot be more certain than its lattice. What is
> stable here is the **architecture** — the five-network split, the cluster as the aggregation
> boundary, and the Hub [PCB](GLOSSARY.md#pcb) interface contract — all of which are deliberately expressed in terms
> of *topology* (clusters of ≤8 sockets) rather than *lattice counts*, so a REG-1 re-cut changes
> how many clusters are populated and nothing else. Numeric [BOM](GLOSSARY.md#bom) and force figures are engineering
> estimates requiring EE/ME Lead confirmation and are marked as such throughout.

---

## 1. Purpose and scope

### 1.1 What this document replaces

`NP-DRV-SHELL-001 Rev 2` specified the routing path for **five** discrete zone-module [FPC](GLOSSARY.md#fpc)
bundles: each large (66 × 78 mm) [zone module](GLOSSARY.md#zone-module) carried a 20-pin FPC tail from its fixed
shell-exterior slot, through a dedicated molded channel in the shell interior, to one of five
Hirose FH34S [ZIF](GLOSSARY.md#zif) receptacles on the Hub PCB. It covered bend radius (§3), shell channel geometry
(§4), multi-FPC bundle management (§2.3), EEG-cable-to-FPC separation (§2.4), and a 23-item
design-review checklist (§5).

`NP-HEX-ZM-001` retired that architecture. There is no "Zone 1..5" any more — there is a
universal 40 mm hex tile populating a lattice of **~80 sockets** across the L1 inner bowl. The
retired document's supersession note states the gap plainly: *"no document yet specifies FPC/cable
routing, bend radius, or channel geometry for the ~80-socket [hex-tile lattice](GLOSSARY.md#tile-socket)."* This document
closes that gap.

> **⚠ Replaced 2026-12-30 (decision log, same date): a 45 mm flat module and 31 sockets,** as helmet version 2, after a trial shell.

It also absorbs three residuals that were left explicitly unowned:

| Residual | Source | Where addressed here |
|---|---|---|
| **SMART-1** — every socket must be [I2C](GLOSSARY.md#i2c)/TIA-capable; Hub PCB I2C fan-out for 30–80 sockets "not yet designed" | NP-HEX-ZM-001 §4a, §7 | §3.4, §5, §7 |
| **OI-HUB-SOCKET-01** — per-socket safety enable (today `NP_SAFETY_EN_PBM_ZONE_0..4`) | NP-HEX-ZM-001 §7 | §6 |
| **OI-HEXMAP-02** — module `inventory_fn` (how a module reports [UID](GLOSSARY.md#uid) + elements) | NP-HEX-ZM-001 §7 | §5.4 |

### 1.2 Why a new document number rather than `NP-DRV-SHELL-001 Rev 3`

The repo already distinguishes these two cases and this document follows the existing precedent:

- **Same number, new revision** is used when the parent's decisions are *inherited*. `NP-HW-FPC-001
  Rev 5` is a variant layered on Rev 4 — "all base module FPC decisions … are inherited unchanged.
  Only the differences are documented here."
- **New number** is used when the architecture is *replaced*. `NP-HEX-ZM-001` took a new number
  when it replaced the model in `NP-TOOL-ZM-001`, rather than revising it.

Nothing in NP-DRV-SHELL-001's routing architecture is inherited: the five slots, the five bundles,
the five hub connectors, the per-zone channels, the per-zone DRC items and the per-zone [open items](GLOSSARY.md#open-item)
are all retired outright. Only two *architecture-independent* things carry over, and they are
re-derived here rather than inherited — the [IPC-2223D](GLOSSARY.md#ipc-2223) bend-radius basis (§8) and the [EEG](GLOSSARY.md#eeg) artifact
threshold (§9). A new number therefore keeps `NP-DRV-SHELL-001` cleanly SUPERSEDED in the [DHF](GLOSSARY.md#dhf)
instead of reviving a retired record.

**Status is DRAFT, not BASELINED**, because REG-1 and ACT-1 are open (see the banner above). This
document is releasable as a [design input](GLOSSARY.md#design-input) to Hub PCB Rev C and to shell tooling scoping; it is not
releasable as a tooling baseline.

### 1.3 Out of scope

Shell [CAD](GLOSSARY.md#cad) geometry and molded channel dimensions (successor to NP-TOOL-SHELL-001, authored when
the lattice locks); the Hub PCB Rev C schematic itself (§7 states the interface contract the Hub PCB
Rev C task must meet, not its internals); module-side FPC artwork and pinout for T1-A/B/C (the gap named
in NP-HW-FPC-001's supersession note — §5.1 sizes the socket contact count but releases no
artwork); bus-driver firmware; and any change to the lattice, active surface or [10-20](GLOSSARY.md#10-20-system) registration,
which belong to REG-1/ACT-1/ACT-2.

---

## 2. Architecture selection

### 2.1 The three candidates

**Option 1 — one thin FPC tail per socket, individually routed to a hub connector.**
This is the retired architecture scaled up, and it fails on arithmetic before it fails on physics.

| Metric | Retired (5 slots) | Option 1 at 80 sockets |
|---|---|---|
| Hub-side connectors | 5 × Hirose FH34S-20S | **80** ZIF receptacles |
| Conductors terminating at the Hub PCB | 100 | **1,600** |
| Discrete flex tails in the inter-bowl gap | 5 | **80** |
| ZIF lever access openings requiring 8 mm finger clearance (retired REQ-ST-06) | 5 | **80** |

A Hub PCB edge that seats 80 ZIF receptacles at 0.5 mm pitch needs roughly 80 × 12 mm ≈ **960 mm
of connector edge** — an order of magnitude more than the hub enclosure has (NP-TOOL-HUB-001). And
80 tails must share the inter-bowl gap that NP-HEX-ZM-001 §5.4a reserves for the cluster clamp
plates. **Rejected.**

**Option 2 — a single monolithic rigid-flex backplane spanning the whole L1 inner bowl.**
Electrically attractive (one part, one crossing) and mechanically hostile. L1 is a *compound
doubly-curved* bowl, so a single backplane must either be formed 3D (very high [NRE](GLOSSARY.md#nre) for a low-volume
part) or be a large flat-ish sheet that fights the curvature and pushes the module body depth past
the 18–22 mm L1 subtotal budgeted in NP-HELMET-GEOM-001 §2. Worse, it makes the entire socket layer
a **single non-repairable part**: one damaged socket condemns the whole bowl. It also maximizes the
conductive area on L1, which is the layer NP-HELMET-GEOM-001 §3.2 constrains to *non-magnetic,
low-eddy* precisely because the [fluxgate magnetometers](GLOSSARY.md#fluxgate-magnetometer) mount there. **Rejected as the primary
structure** — though §4 keeps its one genuinely good idea, a laminated (not harnessed) conductor
path.

**Option 3 — cluster carriers (selected).**
Sockets are grouped into clusters; each cluster gets one small rigid-flex **cluster carrier board**
that hosts its sockets and all local conditioning, and presents *one* tail toward the hub.

The cluster is not invented here. NP-HEX-ZM-001 §5.4a already defines it for a purely mechanical
reason — a lever per module does not scale, so modules are clamped in clusters of 3–7 with one
over-centre actuator per cluster. That mechanical unit turns out to be the correct electrical
aggregation boundary for an entirely independent reason (§2.2). The interconnect therefore adds no
new partitioning of the bowl; it electrifies a partition the clamp design already committed to.

### 2.2 Why the cluster is the right electrical boundary

Decompose what actually has to cross the gap between a tile and the Hub PCB, and the signals sort
into three distance classes:

| Class | Signals | Tolerates distance? |
|---|---|---|
| Quasi-DC power | [LED](GLOSSARY.md#led) rail, logic rail, returns | **Yes** — bounded by [IR](GLOSSARY.md#ir) drop and loop area, both engineerable |
| Digital | UID/command I2C, sample sync, fault alert | **Yes** — 400 kHz over ≤300 mm is unremarkable |
| High-impedance analog | PD1/PD2 photocurrent (14–72 µA), [NTC](GLOSSARY.md#ntc), EEG electrode potential (sub-µV) | **No** — susceptibility scales with run length in exactly the band the therapy occupies |

The retired architecture sent **all three** classes down one bundle to the Hub PCB, because with
five modules it could. That inherited choice — *"the Hub PCB is where module signals are
conditioned"* — is what makes SMART-1's residual look unaffordable: it implies ~80 [TIA](GLOSSARY.md#tia) front ends,
~160 high-impedance analog channels crossing the shell, and ~80 DG2788A gain switches on one board.

Retire the choice and the problem stops scaling with socket count. If high-impedance analog is
converted within **≤50 mm** of the tile, the only things that travel are power and digital. The
conversion point must be close to every tile, must already exist mechanically, and must have a
bounded fan-in. The cluster is all three.

**Cost consequence:** [analog front ends](GLOSSARY.md#afe) scale with **cluster count (18)**, not socket count (~80)
— the same order of magnitude as the five the architecture replaced. *(Rev A said ~12; §3.1
corrects the count. The argument is unaffected — 18 is still an order of magnitude below 80.)*

> **Terminology, Rev 2.** Rev 1 called this board the **cluster carrier**. It is now a **cluster
> controller** (§3.2) because it hosts an [MCU](GLOSSARY.md#mcu). Both names appear in this document and in
> `NP-HW-HUB-001`; they denote the same physical board, and "carrier" is retained where the sense is
> mechanical (what carries the sockets and laminates into L1) rather than electrical.

### 2.3 The one-line statement of the change

> The retired architecture gave every module a **tail**. The replacement gives every module a
> **footprint**.

A hex tile has no FPC tail. It presents a contact-pad array on its back face and is seated by the
cluster clamp's own per-module spring plunger (NP-HEX-ZM-001 §5.4a). Everything that follows —
including the disappearance of dynamic flex (§8.2) — falls out of that.

---

## 3. The five networks

Each network is assigned the topology its physics wants, exactly as NP-HEX-ZM-001 §5.3.1 assigned
coils and sensors to the layer each one's physics wanted.

```
                                        ┌──────────────┐
   scalp ── L0 module faces             │  Hub PCB     │  (occipital arch, outside the shield)
        ▢ ▢ ▢ ▢ ▢ ▢ ▢ ▢ ▢ ▢            │  Rev C       │
        │ │ │ │ │ │ │ │ │ │            └──────┬───────┘
   ═════╪═╪═╪═╪══════╪═╪═╪═════  L1           │
     ┌──┴─┴─┴─┴──┐ ┌─┴─┴─┴──┐                 │  blind-mate boss
     │ CLUSTER 1 │ │CLUSTER n│  **×18**        │  (posterior-centre, ONE aperture,
     │ MCU·mux·  │ │         │                 │   SEGREGATED returns — §4.3)
     │ AFE·ADC·sw│ │         │                 │
     └─────┬─────┘ └────┬────┘                 │
           │            │                      │
      ═════╧════════════╧══════════════════════╪═══  N1 power · N2 control · N4 electrode ·
                  posterior aggregation node ──┘     N5 safety      (N3 never leaves a cluster)
```

| # | Network | Carries | Topology | Terminates at |
|---|---|---|---|---|
| **N1** | Power distribution | `VLED+` / `PGND`, `V3V3` / `DGND` | Broadside-coupled **tree** from the posterior aggregation node (PAN); never a ring (§9.4) | Cluster carrier local switch |
| **N2** | Control | `SDA`, `SCL`, `SYNC`, `ALERT#` | Two-level segmented I2C tree (§3.4) + broadcast sync | Per-socket I2C device |
| **N3** | Local sense | `PD1`, `PD2`, `NTC` | Point-to-point, **≤50 mm**, tile → cluster carrier | Cluster [ADC](GLOSSARY.md#adc) — **never leaves the cluster** |
| **N4** | Electrode | EEG record lanes, tES drive lanes | Per-cluster mux onto **N shared guarded lanes** (§3.5) | ADS1299 bank at the PAN |
| **N5** | Safety enable | Two nets: `SAFE_EN[n]`, one per cluster, and `PBM_CRANIAL_PERMIT`, the same net to every cluster *(added 2026-12-26, `OI-HUB-C25`)* | Star through the cluster tails. `SAFE_EN[n]` is commanded by the hub (HUB-REQ-C05); `PBM_CRANIAL_PERMIT` comes from the [Safety MCU](GLOSSARY.md#safety-mcu) through the hub PCB's inverting buffer (HUB-REQ-C06) | Cluster PDN hard gate (§6) |

### 3.1 Cluster definition (topological, not lattice-bound)

A **cluster** is **≤8 sockets** that share one carrier board, one clamp actuator, one I2C segment
and one safety-enable domain. The natural super-cell of a hex lattice is the 7-hex "flower"
(1 centre + 6 neighbours), which NP-HEX-ZM-001 §5.4a already names; ≤8 is stated as the bound so
the boundary clusters that cannot form a complete flower are covered by the same rule.

**⚠ Rev 1 said 12. The count is 18.** Rev 1 computed `ceil(80/7) = 12` from CLUSTER-1's flower alone.
That arithmetic is right and the answer is wrong, because two further standing principal decisions
bind the *shape* of the partition, not only its cell size:

| Decision | Date | Effect on the count |
|---|---|---|
| **CLUSTER-1** | 2026-07-30 | 7-hex flower, partial flower at the lattice boundary |
| **SYM-1** | 2026-08-04 | The partition must be **mirror-symmetric about the sagittal midline** |
| **CONTIG-1** | 2026-08-04 | A cluster's petals must form a **contiguous arc** — no pendant petal on a cantilever arm |

SYM-1 is what costs the clusters. A cluster containing a midline socket must equal its own mirror
image, so its centre must sit *on* the midline; only the six odd-width rows carry one, so **six
midline clusters are forced**, absorbing 30 sockets. The residual 50 sockets form two mirror-image
lateral bands of 25, only 2–3 sockets wide, where most flowers cannot fill — exhaustive
branch-and-bound gives **6 per band**, not the naïve `ceil(25/7) = 4`.

> **6 + 2 × 6 = 18 clusters at the v1 80-socket lattice, and this is provably minimal** — not a
> greedy result. Cluster sizes are 3–6 tiles. Derivation: `NP-HW-HEXTILE-001` §8.2.1. Diagram:
> `docs/diagrams/np_hextile_cluster_map.svg`. Without SYM-1 the minimum is indeed 12; **12 is the
> count of a partition that no longer satisfies the standing decisions.**

**Nothing downstream of this section depends on 80 or on 18.** The tail pinout (§5.2), the hub
interface (§7) and the safety granularity (§6) are all expressed per cluster. A REG-1 re-cut
changes how many cluster controllers are populated — not the architecture, not the Hub PCB
interface, not the firmware addressing. **But the count is no longer free of the connector budget**:
18 does not fit the 16 positions Rev 1 provisioned, and §7.1 resolves that rather than renumbering
around it.

### 3.2 Cluster controller board contents

**⚠ Rev 1 specified this board as passive — explicitly "no MCU". It is now an active controller.**
Principal direction, 2026-08-11: where Rev 1 and `NP-HW-HUB-001` Rev 3 disagree on the cluster tier,
HUB-001's analysis prevails. Rev 3 §3.1 and §8.3 specify a distributed **cluster-controller** tier
with one **[STM32G071](GLOSSARY.md#stm32g071) in UFQFPN32** per board.

| Function | Part class | Qty per controller | Note |
|---|---|---|---|
| **Cluster MCU** | **STM32G071, UFQFPN32** | **1** | **NEW in Rev 2.** I2C slave to the hub, I2C master to the PCA9548A, 12-bit ADC, timers. Rationale §3.2a; part choice HUB-001 §8.3 |
| Socket contacts | spring-contact array | ≤8 × **20** (§5.1) | Seated by the §5.4a clamp plunger. **Three free heights** set the mating order (`NP-HW-HEXTILE-001` §7.3, 2026-12-09); the height gaps wait on `OI-SHELL2-12` (`OI-HEXTILE-28`). **20** (19 until P-6, `OI-MMSOCK-12`) — two staggered rows, REQ-SKT-01 |
| I2C segment switch | **PCA9548A** 8-channel | 1 | Exact fit at capacity 8. Per-socket isolation — resolves the shared-0x30 collision |
| **PD current mux** | **16:1 (2 × TMUX1308 class)** | **1 set** | PD1 + PD2 of ≤8 sockets into one TIA. Rev 1 said "mux" without sizing it |
| PD front end | **one shared switched-gain TIA (DG2788A + zero-drift op-amp)** | 1 | Per-*cluster*, per-sample gain — not per socket (§3.3) |
| **NTC mux + ADC** | **8:1 mux → cluster-MCU ADC** | **1** | Rev 1 folded this into "TIA + mux + ADC"; it is a separate chain |
| Electrode mux | low-leakage analog mux | 1 (part count open) | **Two inputs per socket since P-6, ≤16:** record/stim path select on the `ELEC` inputs, record only on the `ELEC_REC` inputs (§3.5) |
| Cluster power gate | high-side load switch, **24 V-rated** | 1 | Gated by `SAFE_EN[n]` AND `PBM_CRANIAL_PERMIT` AND the filtered `ALL_SEATED` (§6, §6.2). Part class changed by the rail decision (§5.4) |
| **All-seated gate** *(2026-12-09, §6.2)* | 8-input NOR class (74HC4078 class) + 3-input AND class; `SEAT#` pull-ups; RC + bypass diode | 1 + 1; 8 pull-ups; 1 RC | REQ-SKT-02 to REQ-SKT-04. Values and parts open (`OI-SHELL2-15`) |
| **Gate self-test** *(2026-12-09, §6.2)* | series diodes, one per `SEAT#` input | 8 | Test output and read-back on 2 cluster MCU pins (REQ-SKT-05) |
| Local bulk decoupling | ceramic + polymer bulk | — | Sized for edges/carrier only (§9.2) |

> **★ DECIDED 2026-09-21 (principal direction) — PCB-1: the cluster controller board is
> 0.80 mm nominal, ±0.08 (±10 %), 4-layer rigid-flex.** Rev 2 costed it as *"small 4-layer +
> rigid-flex tail, $1.80"* and gave it **no thickness** — which turned out to matter far outside this
> document.
>
> **Why 0.80 and not the default 1.6.** The usual reason to run a 4-layer board at 1.6 mm is
> self-support, and **this board does not need it**: §8.1 makes the carrier *"fixed — laminated into
> L1, never moves"*, so the polymer bowl provides the stiffness. 0.80 mm is a **stock rigid-section
> thickness for 4-layer rigid-flex**, so it carries no fabrication premium.
>
> **Why not thinner.** 0.60 mm is achievable but constrains dielectric and copper-weight options on a
> 4-layer stack-up, and the board carries a **24 V rail at up to the whole vault feed** (§5.4).
> **0.60 is not selected without a fab [DFM](GLOSSARY.md#dfm) review** — the remaining 0.20 mm is worth
> ~0.008 m²K/W and is not worth buying blind.
>
> **What it decides elsewhere.** This board sits on L1's **gap-facing** face (§4.1), so its thickness
> is a term in the **inter-bowl Gap floor** — the largest single term in the outward thermal path.
> **1.0 → 0.80 mm is 0.0077 m²K/W recovered for nothing.** `NP-EMC-CAV-001` §8.7 carries the stack;
> this closes one of the four inputs `OI-EMCCAV-09` was waiting on.

> **★ DECIDED 2026-09-21 (principal direction) — BOARD-1: the cluster controller board sits at the
> cluster's PAN-FACING EDGE, on the cluster's own mirror axis — not at its centroid.** Rev 2 named
> this board's contents and never placed it. `PLATE-1` (`NP-HEX-ZM-001` §5.4a) made the omission
> load-bearing, because the clamp plate now **pockets** over these components and a pocket at the
> plate's centroid is a pocket at maximum bending moment.
>
> **Four independent constraints select the same position, which is why it is a rule and not a
> preference:**
>
> | | Why the PAN-facing edge |
> |---|---|
> | **Plate structure** — the reason it was asked | §5.4a caps the cluster at 7 tiles because an 8th raises **plate-mode deflection ×3.07**, *"the one that matters"*, against a plate already carrying **34.2–57.0 N** over 19 contacts (§5.1.5; 36.0–60.0 N at P-6's 20, §5.1.6). At the **edge** the bending moment is minimal, so `PLATE-1`'s pocket costs nearly nothing; at the centroid it costs the most. **Where the board falls into the inter-tile gap, no pocket is needed at all.** |
> | **Tail length** | All **18** tails converge on the PAN at the occiput centreline (§4.2). PAN-facing siting is the **shortest run for every cluster** — less rigid-flex, lower cost, fewer bend-radius constraints (§8.3). |
> | **Loop area — `REQ-EMI-06`** | N1 is a **tree from the PAN** (§3.1, never a ring per `REQ-EMI-09`), and §9.3 computes loop area **over a 200 mm cluster feed**. Loop area is **linear in feed length**, so shortening the feed shortens the loop by the same fraction. That is margin on the **≤25 mm²** limit §9.5 calls mandatory rather than a refinement — and margin on the self-field §9.5 must subtract. |
> | **`SYM-1`** | Siting on **the cluster's own mirror axis** keeps the six self-symmetric midline clusters self-symmetric and lets the six lateral mirror pairs mirror by construction. `SYM-1` is preserved **without an exception clause**. |
>
> **`REQ-EMI-01` is unaffected:** the board stays inside its cluster footprint, so no electrode-mux
> or TIA lane lengthens — the analog path is still muxed at the cluster and digitised at the PAN.
>
> **One packing conflict this does NOT resolve, and `MECH-2` must.** `NP-HELMET-GEOM-001` §3's
> **cluster-clamp bosses also sit in the inter-tile gaps**, where they *"add mid-span stiffness to
> the scalp-facing plane without costing any module coverage."* For a **midline** cluster the mirror
> axis meets the PAN-facing edge **on an inter-tile boundary**, which is exactly where a boss wants
> to be. **The board and the boss compete for that gap, and the planform packing is not solved
> here.** It is a layout question, not an architectural one — but it is real, and pretending the
> rule lands cleanly everywhere would be wrong.

### 3.2a Why the tier needs local intelligence — and why HUB-001's stated reason is not the reason

`NP-HW-HUB-001` §3.2 argues the tier needs an MCU because **LED drive must distribute**:

> *"It fails on LED drive. T1-A base tiles (the majority population) carry no on-module driver;
> their LED current comes from the hub. Eighty sockets × two channels of 120–180 mA drive cannot be
> star-routed any more than the analog can. Once the LED drive stage has to distribute — and it
> does, unavoidably — the distributed board needs [PWM](GLOSSARY.md#pwm) generation, per-socket current setpoints, and
> per-socket NTC thermal response. That is a microcontroller's job."*

**That premise is false, and it was falsified after Rev 3 was written.** `NP-HW-HEXTILE-001`
**D-3** (2026-08-04) fits an on-module constant-current driver to **every** tile type, not only
T1-C, and marks the decision **irreversible** ("sets the socket pinout and the Hub PCB Rev C
architecture"). No LED drive current crosses the socket at all — the socket carries a DC bus pair
and the tile's own ATtiny generates its PWM. HUB-001's own **OI-HUB-C15** already instructs Rev 3 to
*"drop the cluster-MCU LED-drive rationale in §3.2"*. **This document does not carry it forward, and
readers should not reconstruct it from Rev 3's §3.2 as written.**

**The justification that survives is the analog scan, and it is sufficient on its own:**

> The controller retains a switched-gain TIA, a 16:1 PD current mux, an 8:1 NTC mux and an ADC.
> **Sequencing and scanning that set is an MCU's job.** A 16:1 current mux into one shared TIA
> requires per-sample channel selection, per-sample gain selection matched to the fitted PD, a
> settling delay, a conversion, and per-socket accumulation into a dose figure — at a 10 Hz dose
> tick across ≤8 sockets, phase-aligned to the emitters' ON-window (HUB-REQ-C01) and scheduled
> around the ADS1299 bus-quiet window (HUB-REQ-C03). The alternative — driving those select lines
> from the hub over I2C and returning raw samples — reinstates exactly the per-socket hub-side
> signal count this architecture exists to delete (§2.2), and puts a settling-critical analog
> sequence at the far end of a 400 kHz bus across the parting plane.

Two corollaries worth stating plainly:

- **The MCU is a consequence of keeping the AFE, not an independent addition.** If `D-4` had won and
  the AFE moved on-module, the surviving board would be a PCA9548A, an electrode mux and a power
  gate — and Rev 1's "no MCU" model would have been correct. The two decisions are one decision;
  §3.3a treats them as one.
- **The tier stays [IEC 62304](GLOSSARY.md#iec-62304) Class B.** Adding an MCU does not move the safety boundary: `SAFE_EN[n]`
  remains Safety-MCU-sourced and gates the high-side switch in hardware (§6), so no cluster-MCU
  firmware state can produce emission from a de-energized cluster. This is HUB-REQ-C02 and
  HUB-001 §7.3, and it is what keeps the new firmware unit out of Class C.

### 3.3 What moving the TIA to the cluster resolves

`NP-HW-HUB-001 Rev 2` §3 puts one Vishay DG2788A per zone slot on the Hub PCB, switching TIA
feedback between 47 kΩ (silicon PD) and 22 kΩ ([InGaAs](GLOSSARY.md#ingaas) PD), because InGaAs responsivity at 1064 nm
is ~2× silicon and saturates the 3.3 V rail otherwise. That analysis is physics and survives
unchanged. What does not survive is its *placement*.

Per-cluster placement changes three things:

1. **Gain selection stops being a [GPIO](GLOSSARY.md#gpio) problem.** Rev 2 needed one `GAIN_SEL[n]` line per slot.
   With the TIA at the cluster, gain is a register write to the cluster's own front end over the
   existing I2C — **zero new hub GPIO**, at any socket count.
2. **The high-impedance node shrinks from ~200 mm to ≤50 mm**, which is the actual reason to do
   it. Rev 2's own §8.1 layout note asks for `< 5 mm` from switch to op-amp on the *Hub PCB*; that
   care is wasted if the photocurrent has already crossed the shell.
3. **PD1/PD2 ratio integrity improves.** The RISK-14 Option B dual-PD scheme depends on the
   PD1/PD2 *ratio* (fouling vs LED aging). A ratio taken between two channels on the same small
   carrier, sharing one reference and one thermal environment, is better conditioned than one taken
   across two long shell-crossing runs.

### 3.3a What keeping the front end on the controller costs — OI-HUB-C17c resolved against D-4

`NP-HW-HEXTILE-001` **D-4** takes §3.3's own argument one step further: move the TIA *and* the ADC
onto the tile, so the photocurrent node shrinks from ≤50 mm to ~5 mm and no spring contact sits in
the photocurrent path at all. `NP-HW-HUB-001` §7.5.3 accepted that and, as a consequence, described
this document's carrier as staying *"passive-plus-switches with no MCU"*.

**Rev A's passive carrier and HUB-001 §7.5.3 were therefore both conditional on D-4.** Keeping the
front end here is the opposite of D-4. **Recording the consequence explicitly: this decision
effectively resolves OI-HUB-C17c against D-4.** It should not be discovered later as an implication.

| | D-4 (TIA + ADC on-module) | **This document (AFE on the controller)** |
|---|---|---|
| Photocurrent node | ~5 mm | ≤50 mm (REQ-EMI-01, SH2-DRC-03) |
| Spring contacts in the photocurrent path | none | `PD1_K`, `PD2_K`, `AGND` — contact drift and fretting become dose-error terms (SH2-DRC-09) |
| Network **N3** | deleted | **survives** — and with it three socket contacts (§5.1) |
| ADC location | tile, at 25–62 °C junction | controller, in the inter-bowl gap |
| **ADC drift vs the ±15 % dose claim (FAI-SM-06)** | a **tile-level** spec across 25 → 62 °C | **never faced** — the conservative side |
| N2 bus traffic per 100 ms dose tick | ~18 ms / 18 % duty (80 per-tile reads, HUB-001 §7.5.4) | ~1/8 of that — the controller aggregates ≤8 tiles into one frame |
| Continuous on-tile dissipation inside the 42 °C face envelope | added (U1 + U2, continuous where emitters are duty-cycled) | **avoided** |

**Why this is the conservative call.** OI-HUB-C17c gates on thermal, in two parts. This decision
answers one part in the safe direction — a controller-mounted ADC in the cooler, fan-served
inter-bowl gap never faces the 25 → 62 °C drift question that HUB-001 §7.5.0a calls *"the binding
one"* against a **stated competitive claim**. Under `feedback_conservative_default`, an
architecture that does not need a drift budget to defend a dose claim beats one that does.

**What is *not* resolved, and must not be read as resolved.** C17c's other half — whether
continuous on-tile dissipation fits inside the 42 °C face / 62 °C junction envelope — is a question
about the **module heat-sink path**, and this decision does not touch it. It stays open with
`NP-THERM-CFD-R1-001`, the SR-FAN-01…06 forced-convection interlock, and OI-HEXTILE-06 (PD
population), exactly as HUB-001 §7.5.0a scopes it. What *has* changed is that the thermal load moved
sides: see **OI-SHELL2-11**.

**What is given up, honestly.** D-4's signal-integrity argument was the better one on its merits and
it is not refuted here — it is outweighed. Three contacts, three spring interfaces in a
high-impedance path, and a per-socket gain-coordination problem across mixed silicon/InGaAs tiles
(HUB-001 §7.5.0b) all survive as costs of this choice, and §6.3's per-sample switched gain is what
pays for the last of them.

### 3.4 Control network — the tree, and why the Rev 1 tree cannot reach 18

All modules of a given type present the same I2C address (the retired [smart module](GLOSSARY.md#smart-module) was factory-burned
to 0x30, and a base-tile UID [EEPROM](GLOSSARY.md#eeprom) likewise has a fixed address), so isolation, not addressing, is
the constraint. The tree is:

**⚠ Rev 1's tree tops out at 16 clusters and there are 18.** Rev 1 specified:

```
Hub PCB host I2C
   └── hub-level 8-channel switch ────────── 8 branches
          └── ≤2 cluster carriers per branch  (distinct switch addresses, e.g. 0x70 / 0x71)
                 └── cluster 8-channel switch ── ≤8 sockets
```

`8 branches × 2 clusters × 8 sockets = 128` — which is exactly `NP_HEXMAP_MAX_SOCKETS`, and Rev 1
made much of that agreement. **The socket ceiling is still 128 and is unaffected. The middle term
is what breaks:** `8 × 2 = 16 < 18`. Reaching 18 in Rev 1's tree needs either a third branch tier or
3-deep branches, and Rev 1 provided neither. This is the C2 half of **OI-HEXTILE-14**.

**Resolution: adopt `NP-HW-HEXTILE-001` D-7's 32-segment tree.** It is `NP-HW-HEXTILE-001` §8.2.2
option 3, which that document recommends and which costs nothing new — it is already the standing
requirement in OI-HEXTILE-10.

```
i.MX RT1062 — LPI2C1 … LPI2C4                            (4 host buses)
   └── one PCA9548A-class 8-channel switch per bus        (4 × 8 = 32 segments)
          └── one cluster controller per segment          (18 of 32 used, 56 %)
                 └── controller's own PCA9548A ─────────── ≤8 sockets
```

**4 × 8 = 32 segments; 18 used; 14 spare** — headroom for a REG-1 re-cut with no re-layout. Three
things follow, and the third is the one worth noticing:

1. **The tier count does not grow.** This is still *one* tier of hub-side muxing, not the cascade
   NP-HEX-ZM-001 §4a anticipated, because D-7 removes the **address collision** rather than muxing
   around it: modules take UID-derived dynamic addresses (SMBus-ARP style, keyed on the UID
   `np_module_map` already depends on), so muxing is needed only for bus **capacitance**.
2. **Capacitance is comfortably inside budget either way.** At 400 kHz the 400 pF ceiling permits
   ~10–19 modules per segment; realised cluster sizes under CLUSTER-1 + SYM-1 are **3–6 tiles**,
   ≥1.7× margin even against a full 7-tile flower.
3. **The `= 128` coincidence Rev 1 relied on is gone, and it was never load-bearing.** Under D-7 the
   physical tree reaches `32 × 8 = 256`, well past `NP_HEXMAP_MAX_SOCKETS = 128`. The firmware
   ceiling stands on its own justification (NP-HEX-ZM-001 §3.4: the full 7-bit major domain) and
   does not need the bus tree to reproduce it. Rev 1 presented the agreement as corroboration; it
   was a coincidence of `8 × 2 × 8`, and losing it costs nothing.

**Pull-ups:** one 4.7 kΩ pair per segment, not per socket — **18 segments, 36 resistors**, against
160 for a per-socket scheme (`NP-HW-HEXTILE-001` §8.2). Whether one pair per controller suffices, or
per-PCA9548A-channel pull-ups are needed for socket FPC stub capacitance, is **OI-HUB-C04**.

**Two access modes:**

- **Addressed read** — exactly one branch channel and one cluster channel open. Used for UID /
  element inventory (`np_module_map` power-on poll), PD/NTC readback, and fault interrogation.
- **Broadcast write** — all branch and cluster channels open simultaneously. Every module at the
  same address ACKs the same write together, so a whole-vault start/stop/parameter update is one
  transaction, not 80. This is what keeps session start deterministic; see **OI-SHELL2-06** for the
  dwell-time budget that bounds the addressed-read case.

### 3.5 Electrode network — sized by channel count, not socket count

This is the hardest constraint in the redesign and it is treated in full in §9.1. The sizing rule:

> The electrode network is sized by the **EEG/tES channel count** (8 for T1, ~21 scalp for [T2](GLOSSARY.md#t2)), not
> by socket count. Any socket may host a T1-B tile, but only 8 (T1) / ~21 (T2) are ever
> *simultaneously* electrode-active, because that is the montage.

Each cluster carrier muxes its own sockets' electrode contacts onto the shared guarded lanes; the
lanes run on L1's scalp-facing face under a DRL-driven guard to the ADS1299 bank at the PAN. This
preserves the ADS1299 choice locked in CLAUDE.md §3 modality 3 and keeps electrode analog off the
parting plane entirely.

**Mux width: two electrode inputs per socket since P-6** (the principal, 2026-09-23,
`NP-FW-MMSOCK-001` §3.8, §7.2; written in by `OI-MMSOCK-12`). Each T1-B carries `ELEC` (dual-rated)
and `ELEC_REC` (recording-only), so each cluster's electrode mux takes **two inputs per socket: up
to 16 on the controller's 8 contact sites (§3.2), 12 at the 18-cluster partition's 6-tile maximum**.
The two inputs are not alike:

| Input | Per cluster | Routes to | Gated by |
|---|---|---|---|
| `ELEC` (§5.1.4 contact 13) | ≤8 | an ADS1299 lane **or** a tES driver channel: the record/stim path select. At T1 the tES is tACS only, where the pod fits the per-phase ceiling (P-1) | `SAFE_EN[n]` and the all-seated gate on the stim path (§6, §6.1) |
| `ELEC_REC` (contact 16) | ≤8 | an ADS1299 lane, **and nothing else** | nothing: recording delivers nothing |

**`ELEC_REC` has no path to a tES driver at all, not a path that is switched off.** That is what
P-6's "recording-only" means. It is also why the second electrode adds no charge-monitor channel to
the safety MCU and no Class C frame change (`NP-FW-MMSOCK-001` §3.8). **The lane count does not
change.** It is set by the montage's channel count (8 T1, ~21 T2). A second electrode per socket adds
mux inputs, not simultaneously active channels. Not chosen here: the mux part, its part count, and
its Ron and leakage, which SH2-DRC-27 still bounds. §10.1's BOM row is not re-priced (EE Lead,
`OI-SHELL2-05`).

---

## 4. Physical routing

### 4.1 Layer assignment within L1

| Face of L1 | Carries | Why |
|---|---|---|
| Scalp-facing (inboard) | Sockets; **N4** electrode lanes under a DRL-driven guard plane | Electrode analog gets the quiet face and its own guard |
| Laminate core | **N1** broadside supply/return pairs; **N2**, **N5** | Loop area minimized by construction (§9.3) |
| Gap-facing (outboard) | Cluster **controller** components, incl. the STM32G071; clamp plates (mechanically independent, §8.1) | Serviceable side; components out of the scalp thermal path — but see **OI-SHELL2-11**, because "out of the scalp path" is not the same as "cooled" |

> **Bezel height, where it binds: 1.0 mm** (principal direction, 2026-08-11). Nothing in this
> document's routing or contact geometry is a function of bezel height, so no figure here changes —
> but the value is recorded because peer documents split on it and this one is read alongside them.
> **NP-THERM-BEZEL-001 §4.5 is the only *calculated* figure** ("the knee is around 1.0 mm";
> module-face ceiling ~45.5 °C). The competing **2.5 mm was never derived** — it appears in
> NP-HEX-ZM-001 §3.1 only as a table column header, and `NP-HW-HEXTILE-001` §3 adopted it as the
> conservative-for-irradiance choice while flagging the conflict as **OI-HEXTILE-01**. Resolving to
> 1.0 mm raises the active field area 14.5 % and improves every [irradiance](GLOSSARY.md#irradiance) figure in that document;
> it does not invalidate any conclusion there, by its own §3 note.

The L1 laminate wall itself separates N1 from N4. This *reproduces the retired design's mechanism —
"opposite sides of a wall" — but at ~2–3 mm instead of the 18–22 mm the shell wall gave.* §9.1 states
plainly why that is not sufficient on its own and what has to make up the difference.

### 4.2 Cluster tails to the posterior aggregation node

All **18** cluster tails converge on a **posterior aggregation node (PAN)** on L1 at the occiput
centreline, co-sited with the standalone blind-mate boss that NP-HEX-ZM-001 §5.3c already puts
there for the fluxgate/coil harness. The PAN hosts the inner-bowl end of the cluster bus, the
ADS1299 bank, the tES driver interface, and the PDN feed point. *(Rev A said "~12 tails" and put
the hub-level I2C branch switch here; under §3.4's D-7 tree the hub-side segmentation sits on the
Hub PCB — four PCA9548A on LPI2C1–4 — and the PAN carries the inner-bowl end of the differential
link, per `NP-HW-HUB-001` §5.1.)*

Tails are **laminated into L1**, not harnessed — formed once at assembly and never handled again.
This is Option 2's one good idea kept without Option 2's monolith.

### 4.3 The parting-plane crossing — one aperture, segregated returns

NP-HEX-ZM-001 §5.3a makes the electromagnetic case for minimizing apertures: any continuous
residual slot must stay ≤ λ/20 at 6 GHz ≈ 2.5 mm. Adding a **second** crossing for the module
interconnect would be a second aperture to defend. So the module interconnect **shares the existing
posterior-centre blind-mate boss**.

But sharing an aperture must not become sharing a *return*. The [Helmholtz coils](GLOSSARY.md#helmholtz-coil) are the actuator of
a cancellation loop whose sensor (the fluxgates) sits on L1; if the coil-driver return current and
the LED bus return current share an impedance at the boss, the actuator modulates its own sensor's
reference. The loop closes and the controller chases a field it is itself creating — nulling at the
fluxgate while the field at the brain diverges. That failure has the same shape as FMEA-G07-01: the
sensor reads nominal while the hazard grows.

**Requirement:** the boss presents **segregated contact groups with independent returns** —
{N1 power}, {N2/N5 digital+safety}, {N4 post-ADC digital}, {fluxgate/coil harness} — star-returned
at the Hub PCB, with no shared return conductor between the power group and the fluxgate/coil group.
See **REQ-EMI-05** and **OI-SHELL2-02**. `PBM_CRANIAL_PERMIT` (tail conductor 13, §5.2) crosses in the
{N2/N5 digital+safety} group, on one contact per tail like `SAFE_EN[n]`.

> **Time-boxed.** This is cheap to specify now and expensive later: it constrains the boss contact
> layout, which **MECH-1** tools. It must be settled before MECH-1 cuts the posterior boss.

---

## 5. Electrical interface

### 5.1 Socket contact budget — reconciled against `NP-HW-HEXTILE-001` D-5

**Status: NOT CLOSED, but the terms have changed and two of the three candidate numbers are dead.**
This section replaces Rev 1's 18-contact table. It is the one place where this document and
`NP-HW-HEXTILE-001` §7.1–7.2 specify the *same physical interface* and disagree, so it is worked
through rather than asserted.

#### 5.1.1 First: the 14–15 figures no longer apply

`NP-HW-HUB-001` §7.5.2 offers **15** (`AGND` kept for N4) and **14** (`AGND` also dropped), and
those two numbers have propagated into OI-HUB-C17's summary as *"18 vs 14–15"*. **They are
conditional on D-4 and only on D-4.** §7.5.2's derivation is one sentence long — *"Deleting N3
removes `PD1_K`, `PD2_K`, `NTC` outright"* — and §7.5.1 states the premise plainly: *"N3 is deleted,
not relocated."*

§3.3a keeps the analog front end on the cluster controller. **N3 is therefore not deleted.**
`PD1_K`, `PD2_K` and `NTC` still cross the socket; `AGND` is no longer ambiguous, because it is
N3's sense return again and not merely a possible N4 reference. **14 and 15 are arithmetic on a
premise that no longer holds and must not be quoted forward.** The live pair is **18 vs 16**, and
neither is right.

#### 5.1.2 The two pinouts, aligned

| Signal | Net | Rev 1 (this doc) | HEXTILE **D-5** §7.2 | Agreed? |
|---|---|---|---|---|
| `VLED+` | N1 | **2** | **4** (pins 1–4) | ✗ → **3 ADOPTED** (§5.1.5) |
| `PGND` | N1 | **2** | **4** (pins 5–8) | ✗ → **3 ADOPTED**, paired 1:1 |
| `V3V3` / `VCC_3V3` | N1 | 1 | 1 (pin 9) | ✓ |
| `DGND` | N1 | **1** | **absent** — logic returns on `PGND` | ✗ |
| `SDA` | N2 | 1 | 1 (pin 10) | ✓ |
| `SCL` | N2 | 1 | 1 (pin 11) | ✓ |
| `SYNC` | N2 | **1** | **absent** | ✗ |
| `ALERT#` | N2 | 1 | 1 (pin 12) | ✓ — *HEXTILE Rev 2 called this `/ALERT`; **`ALERT#` adopted**, §5.1.7* |
| `PD1_K` | N3 | 1 | absent (D-4) | ✓ *now* — N3 survives (§5.1.1) |
| `PD2_K` | N3 | 1 | absent (D-4) | ✓ *now* |
| `NTC` | N3 | 1 | absent (D-4) | ✓ *now* |
| `AGND` | N3 | 1 | 1 (pin 15) | ✓ |
| `ELEC` | N4 | 1 | 1 (pin 13) | ✓ |
| `ELEC_SHLD` | N4 | 1 | 1 (pin 14) | ✓ — *Rev A called this `GUARD`; **`ELEC_SHLD` adopted**, §5.1.7* |
| `SEAT#` | — | **absent** | **1** (pin 16) | ✗ |
| reserved | — | **2** | **0** | ✗ |
| | | **18** | **16** | |

The two documents agree on nine signals and disagree on four. **The gap is not 2 contacts; the two
16s and the 18 are different interfaces that happen to differ by two.**

#### 5.1.3 The four disagreements, decided

**(a) `SEAT#` — HEXTILE is right, and this is the strongest single finding.**
Rev A argued *"presence **is** a successful I2C probe"*. HEXTILE §7.2 answers it directly and the
answer is better: *"a **partially** seated tile can answer I2C on two contacts while the PD, NTC, or
electrode contacts are marginal — the failure mode that produces a plausible-looking but wrong dose
reading."* Under §3.3a that objection is **stronger, not weaker**, because N3 survives: the
photocurrent now crosses three spring contacts that a successful I2C probe says nothing about. A
partially-seated tile answering I2C while `PD1_K` sits at elevated contact resistance produces an
*under-read* photocurrent, which firmware reads as low output and compensates by driving harder.
That is a dose-integrity failure against a stated competitive claim (CLAUDE.md §3 modality 1), and
it is silent. **`SEAT#` is adopted.** It is tied to `PGND` on the module through 1 kΩ and placed at
the mechanical extreme of the pad pattern so it is the **last** contact to mate (HEXTILE §7.3).

**(b) `SYNC` — Rev 1 is right, and HEXTILE has an unowned gap here.**
D-5 has no phase-reference contact. But **REQ-EMI-03** requires bus traffic and [PBM](GLOSSARY.md#pbm) pulse phase to
be *deterministic and phase-locked to the EEG/fluxgate sample frame*, with sense-quiet windows —
and **REQ-EMI-04** prohibits the usual [EMC](GLOSSARY.md#emc) escape (dithered PWM) precisely so the artifact stays a
subtractable known line. A broadcast phase reference over I2C carries arbitration and
segment-switch jitter and cannot serve that. `NP-HW-HUB-001` **OI-HUB-C05** independently records
the same hole from the other end — *"T1-C PWM phase sync routing from the on-module ATtiny402 to the
cluster controller is **not yet defined**"*. **`SYNC` is retained**, and OI-HUB-C05 is its consumer.

**(c) `DGND` — Rev 1 is right, for a reason Rev 1 did not give.**
D-5 returns module logic on `PGND`. The obvious objection (ground bounce on the I2C reference) is
weak: at ≤50 mΩ contact resistance and 1.04 A tile current the offset is ~52 mV against a 0.99 V
I2C threshold. **The real reason is REQ-EMI-07**, which forbids the LED return from using *"any
structure other than its paired `PGND` conductor"* — the requirement that makes §9.3's broadside
pair cancel. If logic current also flows in `PGND`, then the current in the return conductor is no
longer the current in the supply conductor, and the broadside pair's cancellation is exact for the
LED term and open-loop for the rest. **`PGND` must be LED return only for REQ-EMI-06/07 to mean
anything.** One contact is a cheap price for keeping a requirement enforceable.

**(d) reserved ×2 — Rev 1 is wrong. Dropped.**
Rev A held two contacts as *"OTA-extensibility margin"*. Two arguments against, either sufficient.
First, the extensibility Rev 1 named — the `§4a` "grow-to-4" tile type — is **already served**:
HEXTILE §1 makes the socket pinout *"the union of every type's needs, including types not specified
in this revision"*, and a fourth wavelength adds no contact, because D-3 puts the driver on the
module and the socket carries only a DC bus pair. Second, contacts are not free in the direction
that matters — every one is spring force on an accessibility budget (§5.1.6). **Speculative margin
loses to a live RISK-22 constraint.** If a future type genuinely needs a conductor, that is a
pinout revision on a pre-tooling interface, which is what §1.3 already scopes.

#### 5.1.4 The reconciled budget — 19

| # | Contact | Qty | Network | Source of the decision |
|---|---|---|---|---|
| 1 | `VLED+` | **3** | N1 | **Principal decision, 2026-08-11** — neither Rev 1's 2 nor D-5's 4. Sized on the *degraded* case, §5.1.5 |
| 2 | `PGND` | **3** | N1 | Paired 1:1 with `VLED+` — REQ-EMI-06 needs full broadside overlap. **LED return only** |
| 3 | `V3V3` | 1 | N1 | Agreed. ≤2 mA standby / ≤25 mA active (HEXTILE §8.3 — *not* Rev 1's ≤50 mA) |
| 4 | `DGND` | 1 | N1 | Retained — §5.1.3(c) |
| 5 | `SDA` | 1 | N2 | Agreed |
| 6 | `SCL` | 1 | N2 | Agreed |
| 7 | `SYNC` | 1 | N2 | Retained — §5.1.3(b); consumer OI-HUB-C05 |
| 8 | `ALERT#` | 1 | N2 | Open-drain, wire-OR per cluster. **`ALERT#` adopted over HEXTILE's `/ALERT` — §5.1.7** |
| 9 | `PD1_K` | 1 | N3 | **Survives** — §3.3a resolves C17c against D-4 |
| 10 | `PD2_K` | 1 | N3 | Survives |
| 11 | `NTC` | 1 | N3 | Survives. 42 °C/62 °C interlock chain |
| 12 | `AGND` | 1 | N3 | Sense return — **separate from `PGND`**, star-referenced at the controller |
| 13 | `ELEC` | 1 | N4 | Agreed. Dual-rated: EEG record **and** tES drive. At T1 the tES is tACS only, where the pod fits the per-phase ceiling; T1 tDCS runs on pads outside the lattice (P-1) |
| 14 | `ELEC_SHLD` | 1 | N4 | DRL-driven shield for contacts 13 **and 16**, shared (P-6). **Renamed from Rev 1's `GUARD` — §5.1.7** |
| 15 | `SEAT#` | **1** | — | **Adopted from D-5** — §5.1.3(a). Last to mate |
| 16 | `ELEC_REC` | **1** | N4 | **P-6** (the principal, 2026-09-23; written in by `OI-MMSOCK-12`). The T1-B's recording-only second electrode; routed to an ADS1299 lane and nothing else (§3.5). Pad position open — SH2-DRC-05a, `NP-HW-HEXTILE-001` HT-DRC-22 |
| | **Total** | **20** *(19 until P-6)* | | |

> **19 is the closed count.** Rev 1's 18, HEXTILE D-5's 16, and `NP-HW-HUB-001` §7.5.2's 14–15 are
> all superseded. **`NP-HW-HEXTILE-001` §7.1–7.2 has been co-revised — Rev 3 (2026-08-11) adopts
> this pinout, and the two documents now agree pin for pin.** Its D-5 becomes a 19-position, two-row,
> 3+3 interface; the pitch (2.00 mm), spring-on-socket choice, ≥0.8 µm hard-gold plating,
> ≤50 mΩ / ≥500-cycle specs and §7.3 mating sequence all carried over unchanged, with `DGND` promoted
> into the first mating group and the N3 sense lines added to the third. HEXTILE **HT-DRC-23** exists
> to keep the two in step. **OI-SHELL2-09(i) closes.**

> **P-6 reopened the count once, by one: 20** (the principal, 2026-09-23, `NP-FW-MMSOCK-001` §7.2;
> written in by `OI-MMSOCK-12`). Contact 16, `ELEC_REC`, is the T1-B's recording-only electrode. It
> shares contact 14's shield, so P-6 costs one contact, not two. `NP-HW-HEXTILE-001` §7.2 numbers it
> pin 20, which keeps `SEAT#` at pin 19, and the two tables still agree pin for pin and name for name
> (HT-DRC-23, SH2-DRC-05b). It lands on both tiers (`NP-REG-UPG-001` `REQ-UPG-03`). **Open:** the
> 20th pad's position (SH2-DRC-05a, `NP-HW-HEXTILE-001` HT-DRC-22) and the clamp force at 20
> (`OI-SHELL2-03` (b)). After socket tooling (`OI-SHELL2-09(i)`) the count is permanent.

**No `ZONE_ID` contact.** SMART-1 retired the resistor ladder; identity is a UID read over I2C.

**No UID EEPROM either — a Rev 1 BOM line that D-3 deletes.** Rev 1 budgeted a 24AA02UID on
T1-A/T1-B because only T1-C had an MCU. `NP-HW-HEXTILE-001` **D-3** fits a driver MCU to **every**
tile type, so every tile can self-report its UID and the EEPROM is redundant. This removes
~$8.50/headset from §10.1 and makes **OI-HEXMAP-02**'s `inventory_fn` a plain I2C read on all types.

#### 5.1.5 `VLED+` redundancy — **3 adopted** (principal decision, 2026-08-11)

> **DECIDED: 3 `VLED+` + 3 `PGND`.** Neither Rev 1's 2+2 nor `NP-HW-HEXTILE-001` D-5's 4+4. The
> analysis below was written as an open question with a recommendation; the recommendation was
> accepted and the section is retained in full, because the *reason* 3 was chosen is the thing that
> must survive into the bench plan (**SH2-DRC-10a**) and into any future proposal to trim contacts.

This is where the 18-vs-16 gap actually lived: HEXTILE allots **4** `VLED+` and **4** `PGND`; Rev 1
allotted **2** and **2**. The rail decision (§5.4) settles the *nominal* case and does not settle
the *degraded* case — and **the degraded case is what set the number.**

At 24 V, T1-A peak instantaneous = 25.0 W → **1.04 A per tile** (HEXTILE §8.1):

| `VLED+` count | Nominal per contact | **On loss of one contact** | Margin vs ≥1.0 A rating | Contacts spent |
|---|---|---|---|---|
| 2 (Rev A) | 0.52 A | **1.04 A** | **at the rating, zero margin** | 4 (with `PGND`) |
| **3 ★ ADOPTED** | **0.35 A** | **0.52 A** | **~2×** | **6** |
| 4 (D-5) | 0.26 A | 0.35 A | ~3× | 8 |

**Pros of 2+2 (this document):** four fewer contacts, ~1.2–2.0 N less per module and ~7–12 N less
per clamp plate, against a **live** accessibility constraint (RISK-22, Parkinson's H&Y II–III,
one-handed input force) that OI-SHELL2-03 exists to close; smaller pad span, so blind-mate tolerance
over a doubly-curved cluster is easier (§5.1.6); and it is sufficient with ~2× derating in the
nominal case, which is the case the tile is specified in.

**Cons of 2+2:** single-contact loss puts the survivor **exactly at its rating**, and a marginal
contact is not a clean open — fretting raises resistance, resistance raises local I²R heating, and
heating accelerates fretting. That is a runaway, and it is the specific wear mode **SH2-DRC-09**
already exists to bound. With 2 contacts there is no margin to absorb it; with 4 there is 3×.

**Pros of 4+4 (D-5):** tolerates a degraded contact with margin; matches the count HEXTILE derived
its own numbers against, so no second reconciliation is needed; and 4-way paralleling reduces
current *imbalance* sensitivity, which 2-way does not.

**Cons of 4+4:** eight contacts on power alone out of a ~19-contact interface, on a mechanism whose
accessibility requirement is stated and whose electrical requirement is met at 2.

**Decision: 3+3, giving a 19-contact interface** *(20 since P-6 added `ELEC_REC`, §5.1.4; the
`VLED+` rule below is unaffected)*. Three preserves ~2× derating *under
single-contact loss* — the failure case that decides this — at half the contact cost of going to
four. It is not a compromise for its own sake: **the binding quantity is the degraded-case margin,
and 3 is the smallest count that keeps it.** Stated as a rule so it survives future trimming:

> **`VLED+` is sized so that the loss of any one contact still leaves ≥2× derating against the
> contact current rating.** At 24 V and 1.04 A/tile that is 3 contacts. If the rail, the tile peak
> power or the contact rating changes, re-derive the count from this rule — do not carry 3 forward
> as a constant.

**What choosing 3 gives up, and what it does not.** It gives up two contacts of accessibility
budget against RISK-22 (+0.6–1.0 N per module, +3.6–6.0 N per 6-tile plate versus 2+2) and it gives
up 4-way paralleling's better tolerance to *current imbalance* between nominally-identical contacts,
which 3-way improves on 2-way but does not match. It does **not** give up the nominal-case margin —
0.35 A against a ≥1.0 A rating is ~3× before any contact degrades.

**This was previously deliberately open**, on the grounds that it trades a bench-measurable
contact-degradation distribution against a human-factors force budget and could not be closed from
electrical reasoning alone. The principal closed it on the conservative side: **the failure mode is
silent, thermal and self-accelerating, and the accessibility cost is small, measurable and
recoverable through the §5.4a actuator's mechanical advantage.** That asymmetry is the argument.

**SH2-DRC-10a is not cancelled by this decision — it is re-pointed.** It no longer selects between
2, 3 and 4; it **verifies that 3 delivers the ≥2× degraded-case margin the rule above asserts**, on
real contacts with real degradation. If the bench shows the survivor exceeding 0.5 A under a
realistic single-contact fault, the rule — not the number — is what governs the response.

#### 5.1.6 Consequences of the count

> **Contact count is an accessibility variable, not only an electrical one.** At 0.3–0.5 N per
> spring contact:
>
> | Count | Per module | Per clamp plate (**max 6 tiles**, §3.1) | *Rev A's stated 7-tile figure* |
> |---|---|---|---|
> | 16 (D-5) | 4.8–8.0 N | 28.8–48.0 N | *33.6–56.0 N* |
> | 17 (2+2 variant) | 5.1–8.5 N | 30.6–51.0 N | *35.7–59.5 N* |
> | 18 (Rev A) | 5.4–9.0 N | 32.4–54.0 N | *37.8–63.0 N* |
> | 19 (3+3, adopted until P-6) | 5.7–9.5 N | 34.2–57.0 N | *39.9–66.5 N* |
> | **20 ★ P-6 (3+3 + `ELEC_REC`)** | **6.0–10.0 N** | **36.0–60.0 N** | *42.0–70.0 N* |
>
> **Two things this table makes visible, and they pull in opposite directions.**
>
> **(1) The adopted 19 is the highest per-module force of the four candidates** — +0.9–1.5 N over
> D-5's 16. That is the accessibility price of the §5.1.5 redundancy rule and it is not hidden.
>
> **(2) It is still below Rev 1's own stated load, because the plate shrank.** Rev 1's
> "~38–63 N per 7-tile clamp plate" overstates for a reason nobody had flagged: **under the
> 18-cluster partition no cluster has 7 tiles.** Sizes are 3–6 (`NP-HW-HEXTILE-001` §8.2.1), so the
> worst plate carries 6. The SYM-1 correction that *raised* the cluster count therefore *lowered*
> worst-case plate load ~14 %, and **34.2–57.0 N at 19 contacts on a 6-tile plate is below Rev 1's
> 37.8–63.0 N at 18 contacts on a 7-tile plate.** The contact-count increase is more than paid for
> by the partition correction — net, the clamp actuator sees *less* load than Rev 1 specified, not
> more.
>
> **(3) P-6's 20 (`OI-MMSOCK-12`) adds 0.3–0.5 N per module and 1.8–3.0 N per 6-tile plate.** At
> 36.0–60.0 N it is still below Rev 1's 37.8–63.0 N, so (2) still holds. Whether it is
> one-handed-achievable is the open question below, now asked at 20 (`OI-SHELL2-03` (b)).
>
> **OI-SHELL2-03's target must still be restated.** Its "dropping 18 → 12 would cut plate load by a
> third" was written against a 7-tile plate and a count that is now 19. The residual accessibility
> question is unchanged in kind — whether 34–57 N (36–60 N at P-6's 20) is one-handed-achievable through the §5.4a
> over-centre actuator for a user at Parkinson's H&Y II–III — and it belongs to [MECH-2](GLOSSARY.md#mech-2) and the [HFE](GLOSSARY.md#hfe)
> formative, not to contact arithmetic.

**Pad geometry consequence — now a requirement, not a suggestion.** D-5 fixes 2.00 mm pitch and
notes `16 × 2.0 = 32 mm across a 40 mm tile; fits with margin`. **At 19 the single-row span is
38 mm**, against a vertex-to-vertex 46.19 mm: it fits only along the long diagonal, and the row
tapers into the hex corners exactly where §7.1's ±0.4 mm lateral blind-mate tolerance is hardest to
hold over a doubly-curved cluster.

> **REQ-SKT-01 (new): the socket's pad array is laid out as two staggered rows**, nominally
> 9 + 10 at 2.00 mm pitch (~18 mm span) for the 19 contacts it was written for, not a single row.
> This keeps the array inside the tile inradius rather than the circumradius, leaves room for §7.1's
> required mis-key asymmetry, and keeps `SEAT#` at a genuine mechanical extreme so §7.3's
> last-to-mate sequencing is real. Verified by **SH2-DRC-05a**. **At P-6's 20 contacts
> (`OI-MMSOCK-12`) the rows stay two, and the split (10 + 10 or 9 + 11) and the 20th pad's position
> are open in CAD** (`NP-HW-HEXTILE-001` HT-DRC-22). A 10 + 10 staggered array centred on the tile is
> symmetric under a 180° rotation, so it would have to take its mis-key asymmetry from the pad
> pattern or an off-centre array (`NP-HW-HEXTILE-001` §7.1).
>
> **⚠ `CURV-1` replaced 2026-12-30 (decision log, same date): the new module and its seat are both flat, so the array's
> datum is a plane and the sagitta below does not arise.** `REQ-SKT-01` and `SH2-DRC-08` stand as written; whether the
> curved pair in `SH2-DRC-08` is still the right test piece is decided when this document is revised.
>
> **★ `CURV-1` (principal direction, 2026-09-21, `NP-HEX-ZM-001` §3.1) — the array's datum is
> CURVED, at the module's own compromise radius `R_m ≈ 87 mm`.** The module is a **median-curved**
> 40 mm hexagon and the socket seating surface now matches it, so these two rows lie on a curved
> datum rather than a plane. **This is load-bearing here, not upstream trivia:** the interface is a
> **compression contact** (§9.1) with **`SH2-DRC-08` wipe ≥ 0.30 mm**, and across this array's
> **~18 mm span** the `R_m` sagitta is `87 − √(87² − 9²)` = **0.467 mm — 1.56× the whole wipe
> budget**. A flat datum would take the end contacts out of compression or bottom the middle ones.
> **`SH2-DRC-08` must therefore be run on a curved pair; flat coupons do not test this interface.**

> **Topology alternatives are recorded in §5.1.6a, not here** — three rows (`ALT-SKT-A`), an outboard
> `SEAT#` (`ALT-SKT-B`), a constant-radius arc (`ALT-SKT-C`), and the net-to-position assignment
> (`ALT-SKT-D`) that is free and **is** taken. `REQ-SKT-01`'s outline is unchanged by all four.

Adopting 3+3 is what converts this from the conditional note Rev 2 first carried ("above ~17
contacts the array *should* go to two rows") into a binding layout requirement — a 19-contact single
row is not viable at 2.00 mm pitch on a 40 mm hex.

#### 5.1.6a Array topology — the alternatives, and the one degree of freedom that is free

**Recorded 2026-09-22 on principal direction.** `REQ-SKT-01` fixes the array's *outline* (two
staggered rows, 9 + 10, ~18 mm) and `CURV-1` fixes its *datum*. Neither fixes the topology, and
three alternatives were raised against it. None is adopted here; **`REQ-SKT-01` stands.** They are
recorded with their numbers and their trigger conditions so the next person does not re-derive them,
and because **one of them is free and should be taken now** (`ALT-SKT-D`).

**The governing identity, which subsumes the row-count question.** On the spherical module cap
`R_m` (§3), depth below the pole is a function of **radius from the module axis alone**:

> `z(ρ) = R_m − √(R_m² − ρ²)`

So the array's height variation is set by its **radial spread**, not by its row count, its span or
its aspect ratio — those only matter through the radii they reach. Two consequences that are not
obvious from the row-count framing: an array's variation is the difference between its outermost and
innermost pad radius, and **any iso-radius locus has ZERO variation, exactly, at any size.** All
figures below are `z(ρ)` at `R_m = 87 mm`, checkable in one line.

| Topology | Span | Radial spread | **Height variation** | vs 0.30 mm wipe | `SEAT#` lever arm |
|---|---|---|---|---|---|
| 1 row (19) | 36 mm | 0 → 18.00 | 1.882 mm | 6.27× | 18.00 mm |
| **2 rows 9 + 10 ★ REQ-SKT-01** | **18 mm** | **0 → 9.04** | **0.471 mm** | **1.57×** | **9.04 mm** |
| 3 rows 7 + 6 + 6 (`ALT-SKT-A`) | 12 mm | 0 → 6.24 | 0.224 mm | 0.75× | 6.24 mm |
| 18-pad core, 3 rows 6 + 6 + 6 (`ALT-SKT-B`) | 10 mm | 0 → 5.29 | 0.161 mm | 0.54× | *outboard* |
| 19 on one arc, ρ = 16 mm (`ALT-SKT-C`) | 36 mm arc | **16.00 → 16.00** | **0.000 mm** | **0×** | 16.00 mm |

> **`ALT-SKT-A` — three rows, 7 + 6 + 6.** Halves the variation (0.471 → 0.224 mm) and leaves span
> far inside `SH2-DRC-05a`'s ≤20 mm. It matters even under `CURV-1`, because form tolerance on the
> moulded curved floor scales with radial spread, not only with flatness. **It costs a third of
> `SEAT#`'s lever arm (9.04 → 6.24 mm)** — spent on the one interlock guarding the *silent* failure
> of §5.1.3(a), which `SH2-DRC-10b` has to clear at any insertion depth. **Not adopted: nothing
> forces the move today, and it pays in the wrong currency.**
>
> **Two constraints that bind if it is ever taken.** **(a) 7 + 6 + 6, never 6 + 7 + 6** — the
> symmetric layout is C2-symmetric about the array centre, so it maps onto itself under 180°
> rotation and the array stops mis-keying itself; §7.1's asymmetry would then need a separate
> feature, where 9 + 10 and 7 + 6 + 6 both carry it intrinsically. 6 + 7 + 6 is the layout anyone
> reaches for first, which is why it is written down. **(b) The middle row is landlocked** — its 6–7
> nets escape between 2.00 mm-pitch pads or on inner layers. Cheap on the module's rigid PCB, less
> cheap on the socket side, which is L1 rigid-flex. **And one question ME must answer first:** if the
> spring beams wipe *transverse* to the rows, the middle row has no free side to cantilever into; if
> they wipe along the rows, the 2.00 mm in-row pitch binds identically in both layouts and there is
> no difference. **Beam orientation is not specified anywhere in the set.**
>
> **Trigger:** adopt if `SH2-DRC-08`, run on a curved pair per `CURV-1`, shows the usable working
> deflection is tighter than the 0.30 mm wipe implies (`OI-SHELL2-12`) — and pair it with
> `ALT-SKT-B`, because the two costs then offset.

> **`ALT-SKT-B` — move `SEAT#` out of the array.** The one structural observation in this section:
> **the two geometric objectives belong to different pins.** Eighteen pads want small radial spread;
> `SEAT#` alone wants a large radius, because its tilt sensitivity is proportional to its lever arm.
> They conflict *only* while all 19 share one outline. Split them and both improve — a genuine
> Pareto move on the two geometric axes:
>
> | | variation | `SEAT#` lever |
> |---|---|---|
> | today (9 + 10) | 0.471 mm | 9.04 mm |
> | 18-pad core 9 + 9, `SEAT#` at ρ = 15 | 0.373 mm (−21 %) | 15.0 mm (**1.66×**) |
> | 18-pad core 6 + 6 + 6, `SEAT#` at ρ = 18 | 0.161 mm (−66 %) | 18.0 mm (**1.99×**) |
>
> The minimal version keeps two rows and moves one pin, so it is cheap to take. **What it spends,
> and why "only improves" is not quite true:** an outboard pad at ρ = 18 sits 2.0 mm inside the
> 20.0 mm inradius — inside the per-tile perimeter gasket's ingress path, against `SH2-DRC-11`
> ([IPX4](GLOSSARY.md#ip-code) after 10 swap cycles) and `FAI-IPX-05`'s per-tile seam budget. **Radius is the dial:** ρ = 15
> still buys 1.66× at 5.0 mm of gasket standoff. It also **routes one net across the socket floor**
> to the perimeter, and it makes the outboard pad carry the mis-key on its own if the core is C2-symmetric.
>
> **What it does NOT fix, and must not be claimed to:** `SEAT#` is a *single-point* detector in both
> arrangements. It sees lift **at itself**; a tilt about an axis through `SEAT#` lifts the core while
> `SEAT#` reads home. Moving it outboard neither creates nor closes that hole — `OI-SHELL2-13`.

> **`ALT-SKT-C` — one constant-radius arc, and why it is the interesting one.** From the identity
> above, **19 pads on a single arc at ρ = 16 mm have exactly ZERO height variation** — not small,
> zero, by construction and independent of `R_m`. At 2.00 mm arc pitch the 18 gaps make a 36.0 mm
> arc subtending 128.9°, entirely inside the 20.0 mm inradius with 4.0 mm of wall clearance, and it
> gives **every** pad a 16 mm lever arm. It is also the arrangement §5.4a's central spring plunger
> most wants: preload at the centre against contacts on a circle is statically balanced, where a
> linear array puts a moment about its own axis. **It dominates every row layout on the quantity
> `CURV-1` was written about.**
>
> **Three costs, and the third is probably decisive.** **(1) Ingress:** it puts the *entire* array
> at ρ = 16, not one pin — the `SH2-DRC-11` objection at full scale. **(2) It must stay a SINGLE
> arc:** two concentric arcs one row-gap apart (ρ = 16.00 / 17.73) reintroduce **0.342 mm** of
> variation and throw the whole benefit away, so the one property that makes this topology worth
> anything is also the easy thing to lose. **(3) Manufacturability:** spring-pin blocks in this class
> are supplied as **rectangular grids**, not arcs. A 19-pin arc is a custom pin field on the socket
> side, against `NP-HW-HEXTILE-001` §7.1's deliberate choice to put the springs in the socket and
> keep the module a passive gold pad. **That is a supplier question, not a geometry question, and it
> is the one to ask before anything else here is costed** — `OI-SHELL2-14`.
>
> **On the record it was raised against:** the set contains no prior consideration of a perimeter or
> partial-perimeter pin arrangement for this interface. The ring-shaped concept that *is* in the
> record is `NP-HW-HEXTILE-001` **D-1**'s 5-ring centred-hexagonal **emitter** lattice, where T1-B is
> a depopulation "around the reserved centre" — emitters on the tile face, not contacts on its back.
> `NP-HFE-002` §7.3's "perimeter completeness" is a *visual* tile-type encoding. Neither is this.

> **★ `ALT-SKT-D` — net-to-position assignment. This one IS free, and it is the answer to "is there
> an arrangement that only improves things?".** **Which net lands at which position in the array is
> specified nowhere.** `REQ-SKT-01` gives the outline; `SH2-DRC-05a` checks span, mis-key and
> `SEAT#`'s extreme; `NP-HW-HEXTILE-001` §7.3 orders mating by **spring-pin height in Z** *(it said "pad-length stagger" until 2026-12-09, which orders nothing at a compression contact; `OI-HEXTILE-28`)*, not by
> position in XY; and the §7.2 pin table is a *numbering*. **So the XY assignment is an unallocated
> degree of freedom** — stating it costs nothing, changes no count, span, force, sequencing or
> outline, and cannot make anything worse.
>
> **It is worth stating because the variation is not uniform across the array.** `z(ρ)` is worst at
> the ends and flat near the centre, so position quality differs by ~0.47 mm end-to-end while the
> pins differ enormously in how much they care:
>
> | | Nets | Why |
> |---|---|---|
> | **Tolerant → give them the ENDS** | `VLED` ×3, `PGND` ×3 | Triple-redundant *by rule* — §5.1.5 sizes them so losing any one still leaves ≥2× derating. They are the only pins on this interface designed to survive a degraded contact |
> | | `SDA`, `SCL`, `SYNC`, `ALERT#`, `VCC_3V3`, `DGND` | Digital: ~52 mV of bounce against a 0.99 V threshold (§5.1.3c) |
> | **Intolerant → give them the CENTRE** | `PD1_K`, `PD2_K`, `AGND` | 14–72 µA photocurrent across a spring contact; drift is a **dose-metering error term**, the cost §7.2 accepted when `OI-HUB-C17c` kept the TIA on the cluster controller. `SH2-DRC-09`'s wear mode lands here |
> | | `NTC` | 42 °C / 62 °C interlock chain (R-9) |
> | | `ELEC`, `ELEC_SHLD` | µV EEG recording **and** tES current on one conductor; keep the shield adjacent |
> | | `ELEC_REC` *(P-6)* | µV EEG recording only. Its exact position, and whether `ELEC_SHLD` sits between it and `ELEC`, is open (`NP-HW-HEXTILE-001` HT-DRC-22) |
> | **Fixed by function** | `SEAT#` | An extreme, by §5.1.3(a) — that is the whole mechanism |
>
> **Rule of record: position by tolerance to contact-resistance drift, not by pin number.** The
> redundant and digital pins take the worst geometry; the singleton sense pins take the best.
>
> **Two constraints it must not break.** Each `VLED` keeps its **broadside `PGND` partner** across
> the rows — `REQ-EMI-07` and §9.3's cancellation depend on supply and return carrying the same
> current in the same pair — and the three `VLED`/`PGND` pairs stay **contiguous**, because splitting
> them to opposite ends lengthens the path-length difference between the three parallel conductors
> and worsens exactly the current *imbalance* §5.1.5 noted 3-way paralleling does not fix. So the
> tolerant group goes to **one** end as paired columns, `SEAT#` takes the other extreme, and the
> analog block moves **inboard of** the digital block — which is the swap this rule actually asks
> for, and it is free.
>
> **Verification:** folded into `SH2-DRC-05a`. **`SH2-DRC-05b`'s pin-for-pin diff is what keeps this
> from decaying** — the assignment lives in two [controlled documents](GLOSSARY.md#controlled-document) and a divergence would read as
> agreement, which is the §5.1.7 failure mode.

#### 5.1.7 Signal naming — one name per conductor (decided 2026-08-11)

**Two conductors carried two names each between `NP-DRV-SHELL-002` and `NP-HW-HEXTILE-001`. Both
are settled here; neither choice has technical content, and both were chosen on a stated hazard
rather than on taste.**

| Conductor | Names in use | **Adopted** | Why |
|---|---|---|---|
| Socket pin 14 / 18 — DRL-driven shield for `ELEC` | `GUARD` (SHELL-002) · `ELEC_SHLD` (HEXTILE, HUB-001 §113) | **`ELEC_SHLD`** | **`GUARD` collides with a different conductor these same documents already name.** §3.5, §4.1 and REQ-EMI-02 all specify a *DRL-driven **guard plane*** on L1's scalp-facing face, under which the N4 shared electrode lanes run. The socket pin is driven **from** that plane but is not it — they are different nets with different extents. Naming the pin `GUARD` makes "the guard" ambiguous in the one document that specifies both. `ELEC_SHLD` names what it shields and pairs typographically with `ELEC` |
| Socket pin 12 / 8 — open-drain module fault | `/ALERT` (HEXTILE) · `ALERT#` (SHELL-002, HUB-001 §7.4/§7.5.1) | **`ALERT#`** | **A leading `/` is the hierarchical-path separator in EDA net naming** (KiCad, Altium): a net literally named `/ALERT` reads as a root-scope hierarchical path and can be silently re-scoped or duplicated on netlist import. That is a mechanism, not a preference. `ALERT#` was also already the majority usage across the document set |

**Why this was worth a decision at all.** A conductor with two names is harmless in prose and is not
harmless in a netlist, a test fixture, or a firmware pin table, where the failure mode is a silent
duplicate net or an unconnected pin — a defect that *reads* as agreement. Both collisions were found
by diffing the two pin tables mechanically rather than by reading them, which is why
**SH2-DRC-05b** / **HT-DRC-23** specify that check as a diff rather than a review.

**A third and fourth name were settled on the same criterion (OI-HEXTILE-17, closed 2026-08-11).**
Both were initially recorded as cosmetic residuals. Checking the codebase showed the first is not
cosmetic at all:

| Conductor | Names in use | **Adopted** | Why |
|---|---|---|---|
| Socket pin 19 — partial-seating detect | `SEAT_N` | **`SEAT#`** | **`_N` already means *cardinality* in this codebase, not [active-low](GLOSSARY.md#active-low-signal).** `firmware/hub_control/tests/np_module_map_tests.c` defines `PBM_TILE_N` and `EEG_TILE_N` as `sizeof(x)/sizeof(x[0])` — so `SEAT_N` reads as *"number of seats"* to anyone who has read the module map. That is a live ambiguity in the same class as the `GUARD` / guard-plane collision above, not a style difference |
| Socket pin 13 / 17 — dual-rated electrode | `ELEC` (HEXTILE §7.2, SHELL-002 §5.1.4) · `ELEC_SIG` (HUB-001 §113/§124) | **`ELEC`** | Two reasons. **Ownership:** the socket interface is defined by the two pin tables; `NP-HW-HUB-001` §7.4 explicitly *adopts* SHELL-002's contract, so it is the consumer — two normative pin tables do not change to match one banner's prose. **Accuracy:** this pin is dual-rated to carry **tES stimulation current** (≤2 mA T1 / ≤4 mA T2), not only a recording signal. `_SIG` biases the reader toward the recording role, which is the half that is *not* safety-relevant. `ELEC` / `ELEC_SHLD` is asymmetric and costs nothing |

> **Rule of record — now programme-wide, in `NP-CONV-001` §1.1: every active-low [NeurOne](GLOSSARY.md#neurone) signal name
> terminates with `#`.** Not `_N` (cardinality), not `_L`/`_R` (Left/Right — `NP-FW-CVNS-001` §5.1),
> not `_B` (channel B), not `_LOW` (threshold), and not a leading `/` (EDA path separator).
> `NP-CONV-001` §1.2 records each with the evidence that took it.
>
> Active-**high** signals take no suffix, so the absence of `#` is meaningful. Applying this beyond
> the socket found one further active-low signal: `NP-HW-HUB-001`'s tier-0 service-request line,
> now **`ATTN#`**. Indices use bracket notation — **`SAFE_EN[n]`**, not `SAFE_EN_n`, because a
> lowercase `_n` is indistinguishable from a polarity marker in a plain-text diff
> (`NP-CONV-001` §1.3).
>
> **⚠ The rule exposed a live safety-architecture conflict, which is raised and not resolved:**
> `SAFE_EN[n]` is written here as active-**high** (§6: LOW removes the rail), while the safety MCU
> specifies the opposite for its enable lines (*"LOW = stimulation enabled"*,
> `np_safety_config.h:7-8`). Both are internally fail-safe; together they are inverted, and
> SH2-DRC-13's "defaults LOW at reset" would flip from *safe* to *stimulation enabled* under the
> firmware's convention. **`NP-CONV-001` OI-CONV-01.**

**`#` is not a legal identifier character, so the doc→firmware mapping is stated rather than left to
whoever writes the driver. The full rule now lives in `NP-CONV-001` §2:**

> **`<SIGNAL>#` maps to `<SIGNAL>_ACTIVE_LOW` in firmware identifiers.**

> **⚠ Correction.** An earlier draft of this section specified **`_L`**. That was wrong: **`_L`
> already means *Left*** — `NP-FW-CVNS-001` §5.1 defines `CVNS_ENABLE_L` / `CVNS_ENABLE_R` as the
> left and right electrode drivers. Every other short candidate is taken as well: `_N` is
> cardinality, `_B` is channel B (`CH_B`, `LED_B`, `NP_BANK_B`), `_LOW` is a threshold
> (`NP_TIA_GAIN_LOW`). `NP-CONV-001` §1.2 records all of them with evidence.

**No firmware change is requested here, and none should be made to satisfy this.** The safety MCU's
ten stimulation enable lines are all active-LOW and carry polarity only in header comments
(`np_safety_config.h:7`, `np_gpio_mgr.c:5`); that is IEC 62304 **Class C** code already owned by
`NP-FMEA-001` **OI-FMEA-01**. §2 of `NP-CONV-001` exists so *new* names converge and so OI-FMEA-01
has a convention to adopt. See `NP-CONV-001` §3.

### 5.2 Cluster tail pinout

| # | Conductor | Network | Function |
|---|---|---|---|
| 1–2 | `VLED+` (×2) | N1 | Cluster LED rail feed |
| 3–4 | `PGND` (×2) | N1 | Broadside-coupled return for 1–2 (§9.3) |
| 5 | `V3V3` | N1 | Cluster logic rail |
| 6 | `DGND` | N1 | Logic return |
| 7 | `SDA` | N2 | Branch I2C segment |
| 8 | `SCL` | N2 | |
| 9 | `SYNC` | N2 | Broadcast phase reference |
| 10 | `ALERT#` | N2 | Open-drain, wire-OR across cluster |
| 11 | `SAFE_EN[n]` | N5 | Class B enable for this cluster, **commanded by the hub** (HUB-REQ-C05, §6). *It read "Direct from the Safety MCU" until 2026-12-26* |
| 12 | `SHLD` | — | Drain / guard reference |
| 13 | `PBM_CRANIAL_PERMIT` | N5 | Class C permit, active-high, the same net on every tail; from the safety MCU through the hub PCB's inverting buffer (HUB-REQ-C06). Pull-down at the cluster end |
| | **13 conductors per cluster tail** | | |

N3 does not appear — it terminates on the controller by design. N4 lanes are a separate shared
bundle (§3.5), not part of the per-cluster tail.

> **★ DECIDED 2026-12-26 (the principal, `OI-HUB-C25` option A) — `PBM_CRANIAL_PERMIT` takes a 13th
> tail conductor.** Each cluster's load switch needs two enables (HUB-REQ-C06 (d)): the hub's Class B
> `SAFE_EN[n]` and the safety MCU's Class C permit. The 12-conductor tail carried only the first, so as
> drawn no cluster could power. Conductors 1 to 12 keep their numbers. **What fails if it is not met:**
> no cranial PBM at all, or, if the permit is tied HIGH or left out of the gate to get round that, the
> Class C cut no longer reaches the lattice (R-11). **The 12 → 11 reduction (§7.1a) is not taken and is
> closed:** it assumed one broadcast enable net, and HUB-REQ-C05 and HUB-REQ-C06 need both.

### 5.3 Conductor count — the honest comparison

| Design | Sockets served | Hub-side connectors | Conductors at the Hub PCB |
|---|---|---|---|
| Retired NP-DRV-SHELL-001 | 5 zone modules | 5 × 20-pin ZIF | 100 (+10 separate EEG cables = 110) |
| Option 1 (per-socket tails) | 80 | 80 × 20-pin ZIF | **1,600** |
| Rev 1 (cluster carriers, 12 clusters) | 80 | *12 × 12-pin* | *144* |
| *Rev 2 until 2026-12-26 (cluster controllers, 18 clusters, no permit conductor)* | *80* | *18 × 12-pin* | *216 (240 at 20)* |
| **Current (13-conductor tail, §5.2)** | **80** | **18 × 13-pin** (20 positions) | **234**, EEG included (260 if all 20 populated) |
| *Not taken: `SAFE_EN[n]` as the one broadcast (§7.1a)* | *80* | *18 × 11-pin* | *198 (220 at 20)* |

The replacement is **~2.1× the retired conductor count while serving 16× the sockets and absorbing
the EEG harness**, and **~7× fewer conductors** than the naive per-socket design. It is *not* a
reduction against the retired design and this document does not claim one — it is a change from
scaling with socket count to scaling with cluster count. **Rev A stated ~1.3× against 144; the
SYM-1 correction moved that to ~2.0× at 216, and the permit conductor (§5.2) to ~2.1× at 234**, and
the comparison is restated rather than left stale.

### 5.4 Power budget — recomputed at 24 V

The load-bearing fact is that **vault PBM power is capped by CLAUDE.md §4.5 regardless of socket
count**: T1 peak ~45–50 W and T2 peak ~70–74 W are *total system* draws, and the per-zone NTC
throttle at 62 °C junction plus the ≤25 % duty cap bound it further. Eighty sockets therefore draw
no more aggregate current than five did; the socket count changes *distribution*, not *magnitude*.

**⚠ Rev 1 computed this table at a 12 V estimate. The rail is 24 V.** `OI-HUB-C17b` **ADOPTED**
`NP-HW-HEXTILE-001` **D-6**, and `OI-HUB-C18` asks for exactly this propagation. D-6 is derived
twice — from contact current (1.04 A/tile at 24 V vs 2.08 A at 12 V) and from **series-string
length** (11 × 660 nm ≈ 23.1 V, keeping linear drive overhead ≤7 %; at 12 V the string halves,
doubling parallel strings and sense resistors on a tile HEXTILE says has no room for them). Rev 1
addressed neither. **OI-SHELL2-01 closes.**

| Quantity | Rev 1 (12 V) | **Rev 2 (24 V)** | Basis |
|---|---|---|---|
| Vault PBM instantaneous ceiling | ~35 W | **~35 W** — unchanged | T1 peak 45–50 W less processor/EEG/audio/hub. Power, not voltage |
| Bus rail | 12 V (est.) | **24 V** | D-6 / OI-HUB-C17b. **Regulated, independent of PD** — see below |
| Vault bus current at ceiling | ~2.9 A | **~1.46 A** | 35 W / 24 V — **halved** |
| I²R in every N1 conductor | 1× | **0.25×** | Same conductor, half the current |
| Per-tile instantaneous allocation | ≤3 W / ~0.25 A | ≤3 W / **~0.125 A** | See the reconciliation note below |
| **Worst-case per-cluster feed** | *~1.75 A (7 tiles)* | **~1.46 A — the whole vault budget** | Corrected; see below |
| Per `VLED+` tail conductor (×2) | *~1.45 A* | **~0.73 A** | Sets N1 conductor sizing |
| Cluster power gate | 12 V-rated high-side switch | **24 V-rated** — part class changes | §3.2 |
| Whole-vault simultaneous full drive | **not permitted** | **not permitted** | Firmware vault-wide budget + PDN feed hard cap |

**Three consequences that are not just arithmetic:**

1. **The 24 V rail is a BOOST, not a buck, and it is new hardware.** CLAUDE.md §4.5 negotiates at
   most 20 V and Standard T1 runs from 15 V/2 A, so the vault rail sits *above* the input in normal
   operation. It must be regulated independently of what PD negotiated — Autonomous runs from any power
   bank. `NP-HW-HUB-001` §7.4 sizes it (15–20 V in → 24 V out, ~35 W, ~1.46 A) and **OI-HUB-C19**
   sites it on the **Hub PCB (provisional, principal 2026-07-30)**: magnetics stay outside the
   shielded envelope away from the fluxgates, the ~1.8 W conversion loss lands on the fan-served
   side, and — the quantitative reason — hub placement carries **~17 % less modulated current across
   the parting-plane boss** (~1.46 A at 24 V vs ~1.75 A at 15–20 V if sited at the PAN), which
   directly helps §9.3. **HUB-REQ-C04** binds: boost control-loop bandwidth ≫40 Hz, so LED duty
   modulation stays in the *current* domain and never becomes 2–40 Hz **rail-voltage** ripple —
   which would be in-band at the [entrainment](GLOSSARY.md#entrainment) frequencies and could masquerade as an EEG entrainment
   response.
2. **The 2-contact `VLED+` budget and the 12 V assumption were mutually inconsistent, and adopting
   24 V is what repairs it.** `NP-HW-HUB-001` §7.5.5 makes the point this document should have made
   itself: at 12 V, 2 contacts carry **1.04 A each — exactly the ≥1.0 A contact rating, zero
   derating**. At 24 V the same 2 contacts carry 0.52 A, ~2× derating. Rev 1's contact count was
   only ever viable at a rail Rev 1 had not adopted. §5.1.5 carries the residual question, which is
   the *degraded*-contact case, not the nominal one.
3. **The per-cluster feed cannot be sized at 1/18 of the vault — it must be sized at the whole
   vault.** Rev 1's "7 tiles hot → ~1.75 A" assumed the hot tiles spread across clusters.
   `NP-HW-HEXTILE-001` §9.2 caps concurrency at **~6 tiles vault-wide** on the power envelope — and
   nothing prevents a protocol from placing all six inside one cluster. So the worst-case cluster
   feed is the vault ceiling itself, **~1.46 A**, not 1/18 of it. This *tightens* N1 conductor sizing
   relative to Rev 1's reading even though the current halved, and it is why the vault-wide budget
   must be enforced in firmware (**OI-HEXTILE-09**, the global concurrent-power governor) and not
   merely assumed from the partition.

**Reconciliation note, flagged not papered over.** Rev 1's ≤3 W per-tile allocation sits *below*
`NP-HW-HEXTILE-001` §9.2's 6.25 W average for a dual-channel tile at the 25 % duty ceiling (25.0 W
instantaneous). The two figures answer different questions — Rev 1's is a sustained thermal share,
HEXTILE's is the duty-cycled electrical average — but they are not reconciled anywhere, and the
conductor sizing depends on which one binds. Routed to **OI-SHELL2-05** alongside the BOM
confirmation.

---

## 6. Safety architecture

CLAUDE.md §4.2 is unambiguous: the Safety MCU **physically owns all stimulation enable GPIO**, so
that an app or main-processor fault cannot cause unsafe stimulation. Today that is
`NP_SAFETY_EN_PBM_ZONE_0..4` — five enables for five zone slots. Eighty sockets cannot each have a
Safety MCU GPIO, and routing enable authority over the I2C bus would put the [main processor](GLOSSARY.md#main-processor) in the
path, destroying the property the architecture exists to guarantee.

**Decision (Rev 3): hardware enable at cluster granularity for *availability*, under IEC 62304
Class B; the Class C safety cut is one broadcast line across the whole cranial lattice; software
enable at socket granularity.**

> **⚠ Rev 2 stated this as "hardware enable at cluster granularity" with the class unstated, and
> §7.1 asked for 18 Safety-MCU GPIO. `NP-HW-HUB-001` Rev 4 §7.2.1 decided OI-HUB-C07 against
> per-cluster *policy*.** The 18 gates are **retained in full** — nothing is deleted from the cluster
> controller BOM (§3.2) — but they are **Class B**, commanded by the hub, with a **single Class C**
> `NP_SAFETY_EN_PBM_CRANIAL` in series. §7.1a's conditional is adopted; §7.1's row becomes 1.

| Layer | Granularity | 62304 class of the *commanding software* | Mechanism | Defeatable by a main-processor or bus fault? |
|---|---|---|---|---|
| Software | Per socket (~80) | B | Module driver register over I2C | Yes — which is why it is not the safety layer |
| Hardware, availability | **Per cluster (18)** | **B** | `SAFE_EN[n]` gates the cluster's 24 V high-side load switch — no rail, no emission. **Commanded by the hub, not by the cluster controller it gates (HUB-REQ-C05)** | Yes — it is a Class B tier, which is why it is not the safety layer either |
| **Hardware, safety** | **Whole cranial lattice** | **C** | **One broadcast Safety-MCU line, in series with all 18 gates** | **No** |
| Global | Whole vault | C | PAN feed cut. **Realised 2026-09-25 as `VAULT_FEED_EN`** (`NP-HW-HUB-001` HUB-REQ-C07): a separate safety-MCU output and series switch on the 24 V vault feed, fail-off. It is driven off when the `PBM_CRANIAL_PERMIT` read-back disagrees with the commanded state. *Until then this row named a tier that no signal, GPIO or firmware implemented* | **No** |

> **⚠ Class attaches to software, not to gates.** IEC 62304 classifies **software items**. The 18
> per-cluster high-side switches are **hardware risk control measures** and carry no 62304 class;
> the column above states the class of the software that *commands* each tier. The Class C row is
> the safety-MCU software ([SW-01](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04)); the per-cluster row is hub software (SW-02). **No item is
> downgraded from C to B** — Rev 2 stated no class for these gates at all. Corrected form at
> `NP-HW-HUB-001` §7.2.1. **The per-cluster gates are not load-bearing for any Class C hazard**:
> the Class C broadcast line is the risk control, and removing all 18 gates would not defeat it.

**Why the safety cut is not per-cluster.** `NP-HW-HUB-001` §7.2.1 records the full argument; the
short form is that **no hazard in the enumerated hazard list has an extent of one cluster** (hazard-list completeness is the named residual assumption — `NP-HW-HUB-001` §7.2.1). Hazard extents are
physical — a tile heats (RISK-26), a modality accumulates charge (FMEA-M03), a rail collapses — while
a cluster is a clamp-plate and FPC-fan-out boundary chosen for one-handed serviceability under
RISK-22. Per-cluster *policy* would also put a topological socket→cluster map behind a certification
boundary, making a MECH-2 or REG-1 re-cut a recertification. **R-11 is preserved**: the Class C line
is in series, so no Class B fault can re-energise a cut lattice.

> **✅ Rev 5 (2026-09-25): the polarity conflict below is RESOLVED** (`NP-RISK-004` §2.2, adopted;
> `NP-HW-HUB-001` **HUB-REQ-C06**). `SAFE_EN[n]` stays active-high. The safety MCU's active-low
> `PBM_CRANIAL_EN#` is inverted on the hub PCB to the active-high `PBM_CRANIAL_PERMIT`, and each
> cluster's load switch conducts only on `PBM_CRANIAL_PERMIT` AND `SAFE_EN[n]`. **RISK-SHELL-03's
> score is not re-assessed here**; that is `NP-RISK-004` OI-RISK4-06. The Rev 3 note below is
> retained as written.

**⚠ `RISK-SHELL-03` changes basis and is NOT resolved here.** The polarity conflict below is now
between a **Class B availability gate** and the safety MCU's convention, not between a Class C
stimulation enable and it. That lowers what is at stake but **does not close the item** — a Class B
gate defaulting to *enabled* at reset still energises a rail, and only the series Class C line makes
that safe. **No risk score is changed** (re-scoring is hazard analysis; `NP-FMEA-001` Rev 4
precedent). Owner: Safety + EE Lead, **OI-RISK4-01**.

Consequences and rationale:

- **Granularity improves, it does not regress — but Rev 1's GPIO claim does not survive the count
  correction, and Rev 3 makes the claim moot.** Five hardware enable domains become **18**, not 12.
  Rev 1 asserted the Safety MCU *"is an STM32G071 with ample GPIO for 12 enables plus the existing
  modality enables"*. **Rev 3 note: at one broadcast Class C line the Safety MCU needs 1 GPIO here,
  not 18, and total demand falls ~40 → ~23 I/O — so the package question this bullet raises is
  unblocked rather than answered. It moves to `NP-HW-HUB-001` OI-HUB-C20.** The rest of this bullet
  is retained for traceability.
  `NP-HW-HEXTILE-001` §8.4 finding 1 shows why that is not demonstrable: **the safety-MCU package is
  not specified anywhere in the document tree** (STM32G071 spans UFQFPN28 at ~22 I/O to LQFP64 at
  ~52), and finding 2 puts demand at 18 enables at **~38–40 I/O** — excluding every ≤32-pin package
  and leaving LQFP48 with almost no margin. **Rev A's "ample" is withdrawn**; the claim is now
  conditional on a package selection that has not been made. Note this is a cost of per-cluster
  *policy*, not of per-cluster *gates* — see §7.1a, which is the cheaper resolution.
- **Fail-safe by construction.** `SAFE_EN[n]` low removes the LED rail from the cluster.
  **✅ Rev 5: the polarity question this bullet raised is resolved, and `SAFE_EN[n]` is
  active-high as stated.** The "opposite convention" was a different net: the safety-MCU pin
  `PBM_CRANIAL_EN#`, which a hub-PCB inverting buffer turns into the active-high
  `PBM_CRANIAL_PERMIT` (`NP-HW-HUB-001` HUB-REQ-C06). **The pull-down this bullet relies on is now
  required**, at every `SAFE_EN[n]` and `PBM_CRANIAL_PERMIT` receiver (HUB-REQ-C06 (c)). The
  text below is retained as the finding.
  **⚠ This polarity is opposite to the safety MCU's house convention and the conflict is unresolved.**
  `np_safety_config.h:7-8` specifies *"All stimulation enable GPIOs are active-LOW open-drain:
  LOW = stimulation enabled, HIGH = disabled"*. Both schemes are internally fail-safe — this one
  relies on a pull-down and a de-energized gate, the firmware's on a pull-up and an open drain —
  but implementing `SAFE_EN[n]` to the firmware's convention would make **SH2-DRC-13's "defaults
  LOW at reset" mean *stimulation enabled at power-on*.** Raised as **`NP-CONV-001` OI-CONV-01**;
  assess with OI-FMEA-01. **(Rev 3: OI-HUB-C07 is closed and no longer an input — but the conflict is
  not, and the safety claim now rests on the reset polarity of the Class C broadcast line rather than
  of `SAFE_EN[n]`. See the RISK-SHELL-03 note above and `NP-RISK-004` §2.1.)** Nothing here is
  changed pending that. No module
  firmware state, no stuck I2C transaction and no main-processor hang can produce emission from a
  de-energized cluster. This preserves the <50 ms all-stimulation cutoff on [watchdog](GLOSSARY.md#watchdog) expiry
  (CLAUDE.md §4.2) because the cut is a rail cut, not a message.
- **`ALERT#` is wire-OR per cluster**, so a module fault reaches the Safety MCU without a bus
  transaction.
- **The single-socket hazard case closes, and coarsening costs availability rather than safety.**
  The obvious objection to cluster granularity is a fault confined to one socket — a module driver
  stuck on while its neighbours run legitimately. Cutting the cluster rail still stops it, because
  the faulted socket is inside the cluster; what per-cluster granularity costs is that seven tiles
  go dark instead of one. That is an **availability** regression, not a safety one, and it is the
  conservative direction. The detection path that closes the loop is unchanged and per-socket:
  per-tile NTC (42 °C/62 °C throttle chain), per-tile PD dose metering, and `ALERT#` wire-OR — all
  of which reach the Safety MCU without needing the main processor or a successful bus transaction.
  No hazard is reachable at socket granularity that cluster-granularity enable cannot stop.
- **This is the interconnect half of OI-HUB-SOCKET-01.** That open item asks for a "socket-indexed
  control registry + per-socket safety-MCU enable." This document supplies the hardware half and
  narrows the ask: per-socket enable is *software*; per-cluster enable is *hardware*. The firmware
  half — the socket-indexed control registry, and the present fail-closed behaviour where
  `dispatch_command()` drops a socket-addressed target rather than falling back to the slot path —
  remains with OI-HUB-SOCKET-01.
- **tES path interlock.** The `ELEC` contact is dual-rated (record + stimulate). The cluster
  carrier's record/stim selector must be gated by `SAFE_EN[n]` as well, so the ≤2 mA (T1) / ≤4 mA
  (T2) drive path cannot be established on a de-energized cluster. The commanded-charge-density
  limit remains where CLAUDE.md §4.2 puts it — in the Safety MCU, not here.

### 6.1 An open socket is never powered — REQ-SKT-02 (2026-12-09, the principal, `NP-TOOL-SHELL-002` OI-TSHELL2-10)

**The hazard.** The sockets face the scalp, and their spring pins (§5.1, springs on the socket) put
`VLED+` (24 V) beside `PGND` at 2.00 mm pitch. A socket left open (blanking plug lost or not fitted)
in a powered cluster exposes them to skin and sweat during a session. No current limit in the design
bounds that current. That is `NP-FMEA-GEOM-001` FMEA-G03-02 and `NP-RISK-004` RISK-SHELL-05, rated
S3 × P3 = [ALARP](GLOSSARY.md#alarp). Nothing in the design detected an omitted plug, because a plug has no UID and the
inventory poll reads it as an empty socket.

> **REQ-SKT-02: each cluster's 24 V high-side load switch conducts only when every socket position
> of that cluster reads `SEAT#` asserted.** The condition is formed in hardware on the cluster
> controller board and is a third input to the load switch's enable, in series with
> `PBM_CRANIAL_PERMIT` AND `SAFE_EN[n]` (SH2-DRC-13). No software, on the cluster MCU or the hub,
> is in the path, and no software can override it. **The record/stim selector of the tES interlock
> above takes the same combined enable**, so an open socket cannot be given a drive path either.
> **Socket positions a cluster does not populate** (a cluster has up to 7 tiles, and the controller
> has 8 contact sites) are tied asserted on the controller board, never left to float. **Every module
> that occupies a socket asserts `SEAT#`**: a tile does already (pin 19, 1 kΩ to `PGND` on the module,
> `NP-HW-HEXTILE-001` §7.2). **So does the blanking plug**: it carries the same `SEAT#` pad and a
> `PGND` pad, joined through the same 1 kΩ, at the same positions as a tile (`NP-ART-001` A26).
> **What fails if it is not met:** an open socket carries 24 V against the scalp during a session.
> **Traces to:** the hazard control for FMEA-G03-02 / RISK-SHELL-05 (`NP-RISK-004` §2.4). Verified by
> **SH2-DRC-29**.

**Why hardware, and why at the cluster switch.** The per-cluster switch already exists (§3.2), so the
control adds a gate input, not 80 switches. A firmware rule refusing `SAFE_EN[n]` would put an S3
hazard behind Class B hub software, which a main-processor or bus fault can defeat (the table above).
A hardware term carries no IEC 62304 class and survives both. A current limit on the cluster feed was
weighed and rejected: it has to pass the LED load of seven tiles, so it cannot bound a current
through skin. The full ALARP analysis is `NP-RISK-004` §2.4.

**What it costs, stated so it is not mistaken for a defect.**
- **One open or part-seated socket darkens its cluster**, up to seven tiles. That is the intended
  direction: the remedy is to fit the plug. Because `SEAT#` mates last and breaks first
  (`NP-HW-HEXTILE-001` §7.3), lifting a tile mid-session cuts the cluster before the supply contacts
  part. **It also hardens `RISK-SHELL-01`**: a part-seated tile now gets no `VLED`, not just a flag.
- **A `SEAT#` false negative now costs a cluster, not a socket** (`NP-RISK-004` RISK-18, an
  availability hazard). `OI-HEXTILE-08`'s debounce requirement has to be met on the gate's input
  too, in hardware.
- **`VCC_3V3` stays live on an open socket.** REQ-SKT-02 removes 24 V, not 3.3 V. Whether 3.3 V
  beside ground needs a control of its own is part of the residual Safety confirms (`NP-RISK-004`
  §2.4 (4)).

**How it is built is §6.2** (`OI-SHELL2-15`, narrowed 2026-12-09).

### 6.2 How REQ-SKT-02 is built — REQ-SKT-03 to REQ-SKT-05 (2026-12-09, the principal, `OI-SHELL2-15`)

Four choices were open under `OI-SHELL2-15`. The principal decided all four on 2026-12-09. Values,
parts and placement remain open (`OI-SHELL2-15`, narrowed).

> **REQ-SKT-03: the gate is digital, two logic gates per cluster.** (1) Each of the controller's
> eight `SEAT#` inputs has a pull-up to `VCC_3V3` on the controller board, so an open socket reads
> high. **Until now no document gave `SEAT#` a receiving side at all.** (2) One 8-input NOR-class
> gate (74HC4078 class) forms `ALL_SEATED`, high only when all eight read low. (3) A 3-input AND-class
> gate combines `ALL_SEATED` (after REQ-SKT-04's filter), `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]` into
> the one enable that drives the 24 V load switch and the tES record/stim selector.
> **The pull-up is a derived bound, not a figure:** a seated module's 1 kΩ (`R_seat`) must pull the
> input below the gate's maximum low-level input voltage, so `R_pu > R_seat × (VCC_3V3 / V_IL,max − 1)`,
> taken at the worst-case resistor tolerances and supply. The bound moves with `R_seat` and with the
> part chosen. EE sets the value above it. **What fails if it is not met:** a seated tile reads open
> and its cluster never powers (availability, RISK-18), or, if the bound is broken the other way by a
> part change, an open socket could read seated. **Traces to:** REQ-SKT-02. Verified by
> **SH2-DRC-30**.

> **REQ-SKT-04: an open reading cuts at once; power returns slowly.** The filter is asymmetric and
> sits on `ALL_SEATED`, one per cluster, not one per socket. **Seated → open adds no delay:** a
> bypass diode discharges the filter, so the cut is as fast as the gates and the load switch. The
> break-first stagger of `SEAT#` (`NP-HW-HEXTILE-001` §7.3) is the only time margin before the
> supply pins part, and its length is not yet dimensioned (`OI-HEXTILE-28`). A filter must not spend
> it. **Open → seated restores power only after `SEAT#` has read seated without a break for a
> hold-off time** (an RC). Contact chatter therefore costs a briefly dark cluster, never a delayed
> cut. **The hold-off time has no value yet;** when EE sets one, it enters
> `docs/status/unjustified-choices.md` unless it is derived (CLAUDE.md §19). **What fails if it is
> not met:** a symmetric filter delays the cut past the stagger margin and 24 V reaches an exposed
> pin; no filter makes a chattering contact flicker the cluster mid-session. **Traces to:**
> REQ-SKT-02; RISK-18. Verified by **SH2-DRC-29** (cut not lengthened) and **SH2-DRC-30**.

> **REQ-SKT-05: the gate is tested at every power-up, and the result is reported per cluster.** A gate
> stuck at "seated" is a latent fault: nothing shows it until a socket is open, and then the hazard
> is back. (1) The cluster MCU has a **test output** that drives every `SEAT#` input toward
> "open" through a series diode per input. **The diodes allow it only to remove power, never to add
> it**: a stuck or runaway test output can darken the cluster, never enable it. It must lift an input
> that a seated module holds low through 1 kΩ above the gate's minimum high-level input voltage,
> after the diode drop: a derived bound on the drive and any series resistance, worked like
> REQ-SKT-03's. (2) It has a
> **read-back input** on `ALL_SEATED`, taken before the filter. (3) After each power-up, once `ALL_SEATED`
> first reads high and before the hub first asserts `SAFE_EN[n]`, the MCU asserts the test output
> and checks that `ALL_SEATED` falls, then releases it and checks that it returns. (4) It reports the result to the hub over I2C, and **the hub does not assert
> `SAFE_EN[n]` for a cluster whose test failed or was not reported**. The app reports that cluster as
> needing service. (5) During a session, the read-back lets the app name a dark cluster as having an
> open or part-seated socket, and list the cluster's sockets with no module as the place to look.
> **Per-socket reading is deferred:** the MCU's spare pins are budgeted nowhere, and naming the exact
> socket is availability, not safety. Two MCU pins, test and read-back. **What the test does not
> see:** one input stuck at "seated" while the others work, and a pull-up failed open on an empty
> socket (a floating input). Both are inside `NP-RISK-004` RISK-SHELL-05's residual (§2.4 (4)).
> **Class:** the test can only withhold power, so a fault in its software leaves the hardware control
> in place and at worst leaves a latent fault unseen. It is written as IEC 62304 Class B (hub and
> cluster MCU, `NP-HW-HUB-001` §7.2.1), and Safety confirms that class with the residual. **What fails
> if it is not met:** a gate stuck at "seated" goes unseen until an open socket carries 24 V.
> **Traces to:** REQ-SKT-02; [IEC 60601-1](GLOSSARY.md#iec-60601-1) single-fault condition (a protective measure whose failure is
> latent). Verified by **SH2-DRC-31**. **Not built:** no cluster MCU or hub firmware does this yet.

**The blanking plug's conductive element (decided 2026-12-09, `NP-ART-001` A26):** a small rigid PCB
insert with two pads in the tile's own plating (hard gold ≥0.8 µm over nickel, `NP-HW-HEXTILE-001`
§7.1) and a 1 kΩ resistor, overmoulded into the PC/LSR plug. The pads sit at a tile's `SEAT#` and
`PGND` positions. **The plug inherits the tile's last-to-mate order from the socket's spring-pin
heights** (`NP-HW-HEXTILE-001` §7.3, corrected 2026-12-09: the order is set by pin height, not pad length),
so its pads are flat like a tile's, and a part-seated plug
reads open, as a part-seated tile does. The plug therefore has the tile's thresholds and wear
behaviour, and REQ-SKT-03's bound needs no second case.

**What these add to the controller board** (§3.2): eight pull-ups, eight test diodes, two logic
gates, one RC and diode, and two MCU pins. They are not costed (`OI-SHELL2-05`), and the board
already competes with the clamp boss for the PAN-facing gap (BOARD-1).

---

## 7. Hub PCB Rev C interface contract

This section is the coordination surface for the parallel Hub PCB Rev C work. It states what Hub PCB
Rev C must provide and — equally important — what SMART-1's residual made it look like Rev C would
need, but does not.

### 7.1 What Hub PCB Rev C must provide

**⚠ Rev 1 provisioned 16 positions and there are 18 clusters. This is the real shortfall in
OI-HEXTILE-14, and it is fixed here rather than renumbered around.** Rev 1's 16 was not a margin
figure — it was `8 branches × 2`, i.e. the §3.4 tree's own ceiling — so the same correction that
breaks the tree (§3.4) breaks the connector count. **Both are replaced.**

| Item | Rev 1 | **Rev 2** | Note |
|---|---|---|---|
| Cluster tail connectors | *12 (16 positions)* | **18 populated, spec 20 positions** | `NP-HW-HEXTILE-001` §8.2.2 **option 1, recommended**. 20 rather than 18 absorbs a REG-1 re-cut without a second re-spin |
| Pins per connector | 12 | **13** *(12 until 2026-12-26)* | Pinout fixed by §5.2. Conductor 13 is `PBM_CRANIAL_PERMIT` (`OI-HUB-C25`) |
| Total interface pins | *144 (192 at 16)* | **234** (260 if all 20 populated) | vs 100 on the retired 5-slot design |
| Host I2C segmentation | *1 × 8-channel branch switch* | **4 × PCA9548A on LPI2C1–4** | D-7's 32-segment tree (§3.4). 18 of 32 used |
| Safety-MCU enable GPIO | *12 (16 provisioned)* | **1** *(Rev 3 — was 18/20 provisioned)* | **One broadcast Class C line**, Safety MCU sourced. §7.1a **ADOPTED** per OI-HUB-C07. The 18 `SAFE_EN[n]` gates remain on the cluster controllers as **Class B**, hub-commanded (**HUB-REQ-C05**). The broadcast line reaches the clusters as `PBM_CRANIAL_PERMIT`, tail conductor 13 (HUB-REQ-C06, which also settled the reset polarity) |
| `SYNC` driver | 1 | 1 | Broadcast, phase-locked to the EEG sample frame (§9.5) |
| `ALERT#` input | 1 per cluster, wire-OR | 1 per cluster, wire-OR | Or one wire-OR aggregate with I2C interrogation |
| PDN feed | *rated at the vault ceiling* | **24 V boost stage**, ~35 W / ~1.46 A | New Hub PCB Rev C hardware — §5.4, OI-HUB-C19 |
| ADS1299 bank interface | [SPI](GLOSSARY.md#spi) | SPI | The bank sits at the **PAN on L1**, not on the Hub PCB (§3.5) |

**Why 20 rather than widening the tail.** Adding *tails* is the cheap axis and adding *conductors*
is the expensive one — §7.3 records that a single extra conductor costs **16 hub pins** (now 18–20),
because it is paid on every tail. Two extra connector positions cost 26 pins once (24 at 12 conductors). This asymmetry is
exactly why `NP-HW-HEXTILE-001` §8.2.2 recommends option 1 and rejects option 7 (pairing clusters
onto shared tails), which would also break "board + clamp + sockets as a single [FRU](GLOSSARY.md#fru)".

### 7.1a The conditional that makes the connector count REG-1-proof — condition now satisfied

> **★ CLOSED 2026-12-26 (the principal, `OI-HUB-C25`): the 12 → 11 reduction is not taken.** This
> section assumes that `SAFE_EN[n]` becomes the one broadcast Class C line. HUB-REQ-C05 and HUB-REQ-C06
> (`NP-HW-HUB-001` §7.2) later made them two nets: a hub-commanded Class B `SAFE_EN[n]` per cluster, and
> the Class C broadcast `PBM_CRANIAL_PERMIT`. Both are in the tail, so it is **13 conductors** (§5.2).
> **Build against 20 positions and 13-conductor tails.** The text below is retained as the record; its
> "12-conductor" build instruction and its referral to OI-HEXTILE-14 are superseded.

> **Status: ✅ ADOPTED 2026-08-16.** OI-HUB-C07 closed in favour of the single Class C bit
> (`NP-HW-HUB-001` Rev 4 §7.2.1; `NP-HW-HEXTILE-001` Rev 5 §8.4.1). Everything below now holds:
> `SAFE_EN[n]` **is** a broadcast, and safety-MCU I/O demand **does** fall to ~23.
>
> **But the count consequence is NOT taken here.** Whether the tail actually drops 12 → 11 conductors
> and whether the connector provisioning changes are **OI-HEXTILE-14's** decision — a separate open
> item with its own arbitration. Until it takes that decision, the closing instruction of this
> section stands unchanged: **build against 20 positions and 12-conductor tails.** The one thing that
> has changed is that the instruction is no longer *conditional* — it is now simply the current
> baseline, held until OI-HEXTILE-14 moves it.
>
> **Also unchanged:** the per-cluster high-side gate stays on the cluster controller (§3.2). It is now
> explicitly **Class B**, and **HUB-REQ-C05** binds it to be commanded from the hub rather than by the
> controller board that carries it.

*(Original Rev 2 text follows.)* **Status: PROPOSED and conditional on OI-HUB-C07. Recorded, not adopted.**

`NP-HW-HEXTILE-001` §8.2.2 option 4 observes something about this document's own tail that this
document had not noticed: **N1 is already a tree, N2 is already a tree, and `SAFE_EN[n]` (N5) is the
only *star* component of the 12-conductor tail** (§3 network table). The star is the structural
reason each cluster must terminate at the hub individually.

If `NP-HW-HEXTILE-001` §8.4.1's proposal is accepted — per-cluster gates retained but owned by
**IEC 62304 Class B** for availability, with a **single Class C `NP_SAFETY_EN_PBM_CRANIAL`** in
series as the hard interlock — then `SAFE_EN[n]` becomes a **broadcast**:

- the tail drops **12 → 11 conductors**;
- clusters can tap a **multi-drop trunk** instead of each running a dedicated star leg;
- **connector count becomes largely insensitive to cluster count**, so a REG-1 re-cut no longer
  threatens the provisioning;
- safety-MCU I/O demand drops from ~38–40 to ~23, closing on a mid-range package with margin;
- the per-cluster high-side gate is **unaffected** — it already sits on the cluster controller
  (§3.2), so local gating survives intact.

**R-11 is preserved either way**: the Class C bit is in series, so the Safety MCU still physically
owns the enable path and no Class B fault can re-energise a cut lattice.

**This is conditional, not decided.** The arbiter is **OI-HUB-C07** (safety review), the same item
`NP-HW-HUB-001` §7.4 and `NP-HW-HEXTILE-001` OI-HEXTILE-13 both route there. Until it closes, **Rev
C must be built against 20 positions and 12-conductor tails** — the expensive-and-safe direction.
Do not pre-empt it by provisioning 11.

### 7.2 What Hub PCB Rev C does **not** need

| Feared requirement | Why it is not needed |
|---|---|
| ~80 × DG2788A TIA gain switches | TIA and its gain select moved to the cluster controllers (§3.3) — **18 DG2788A, one per cluster**, and gain is a cluster-MCU GPIO, not a hub signal |
| ~160 high-impedance analog channels crossing the shell | N3 terminates on the cluster controller and never leaves it |
| ~80 `GAIN_SEL` GPIO | Zero. There is no `GAIN_SEL` line from the [i.MX RT1062](GLOSSARY.md#imx-rt1062) at all |
| Cascaded multi-stage muxing for 80 sockets | **One hub-side tier suffices** — 4 × LPI2C × PCA9548A = 32 segments, 18 used (§3.4). *(Rev A said "two levels, 8 × ≤2 × ≤8 = 128"; that tree tops out at 16 clusters — see §3.4.)* |
| 80 ZIF receptacles | **18 (20 provisioned)** |

The still-reusable content of `NP-HW-HUB-001 Rev 2` is exactly what its own supersession note
predicts: *"the per-socket circuit topology — one DG2788A dual-SPDT switch covering both PD1 and
PD2 TIA gain from a single `GAIN_SEL` line — is component-level and per-socket-independent."*
Correct — and it is replicated onto the cluster carriers, not onto Hub PCB Rev C.

### 7.3 Assumptions the Hub PCB Rev C task should challenge if it disagrees

*(Rev A invited four challenges; `NP-HW-HUB-001` §7.4 answered all four. Their disposition:)*

| # | Rev 1 assumption | Disposition |
|---|---|---|
| 1 | 12 V bus rail (**OI-SHELL2-01**) | **CHALLENGED AND OVERTURNED.** 24 V, per D-6 / OI-HUB-C17b. §5.4. OI-SHELL2-01 closes |
| 2 | 12-conductor tail — adding a conductor costs 16 hub pins | **Accepted, unchallenged.** The cost is now **18–20** hub pins per conductor, which strengthens it. **A 13th was added 2026-12-26 at that cost** (`PBM_CRANIAL_PERMIT`, `OI-HUB-C25`, §5.2) |
| 3 | ADS1299 bank at the PAN, not the Hub PCB | **Accepted, and called the better placement** — keeps µV electrode lanes off the parting-plane boss. Residual **OI-SHELL2-10** stays open |
| 4 | `SAFE_EN[n]` sourced by the Safety MCU, not the i.MX RT1062 | **Accepted and *required*, not merely preferred** — it is HUB-REQ-C02, and it is what keeps the cluster tier IEC 62304 Class B rather than Class C. **Superseded for `SAFE_EN[n]` by HUB-REQ-C05: the hub commands it.** The safety MCU's own line to the clusters is `PBM_CRANIAL_PERMIT` (HUB-REQ-C06, conductor 13) |

**Two new assumptions Rev 2 adds, which the Hub PCB Rev C task should challenge if it disagrees:**

5. **The cluster controller keeps the analog front end** (§3.2, §3.3a) — this resolves OI-HUB-C17c
   against `NP-HW-HEXTILE-001` D-4 and is a principal direction, but the thermal half of C17c that
   motivated the deferral is still open, and it has moved sides (**OI-SHELL2-11**).
6. **20 connector positions, 18 populated** (§7.1) — ~~conditional on OI-HUB-C07 not adopting §7.1a's
   broadcast enable, which would make the count largely irrelevant.~~ **Rev 3: OI-HUB-C07 DID adopt
   the broadcast enable, so this assumption's condition has fired.** The count is now largely
   insensitive to cluster count, and revisiting it — including the 12 → 11 conductor reduction — is
   **OI-HEXTILE-14's** decision. **Settled 2026-12-26 (`OI-HUB-C25`): the reduction is not taken; the
   build baseline is 20 positions and 13-conductor tails.**

---

## 8. Mechanical requirements

### 8.1 Compatibility with the cluster clamp (MECH-2)

The cluster carrier and the cluster clamp plate are **different parts on opposite sides of the same
cluster footprint**, and they must stay decoupled:

- The **carrier is fixed** — laminated into L1, never moves.
- The **clamp plate moves** — lifting it releases 3–7 modules onto their ejector springs.

If the carrier were the clamp plate, every module swap would cycle the electrical connection of an
entire cluster. Keeping them separate means throwing the clamp actuates **no electrical
disconnection anywhere except at the module pads themselves**, which is where a separable interface
belongs. The plate's per-module spring plungers supply socket contact force (§5.1) through
clearance features in the plate; the plate carries no conductors.

### 8.2 Flex — what actually moves

| Path | Flex class | Requirement |
|---|---|---|
| Module ↔ socket | **None** — compression contact | Contact force per §5.1; wipe per **SH2-DRC-08** |
| Cluster carrier ↔ PAN (tails) | **Static only** — formed once at assembly | ≥12.5 mm static bend radius |
| PAN ↔ Hub PCB | **None** — blind-mate, translational | No bend permitted within 5 mm of the boss |
| Fluxgate / Helmholtz harness | Dynamic (unchanged, out of scope here) | ≥25 mm dynamic retained |

**The module interconnect has no dynamic-flex path.** This is the single largest reliability change
against the retired architecture, where every module swap actuated a 20-pin FPC through three bend
segments and the dominant failure mode was fatigue cracking at a stiffener edge over 1,000 swap
cycles (retired §2.2 Segment A/C, "catastrophic, immediate failure").

### 8.3 Bend radius requirements (carried-over basis, re-derived consumers)

The IPC-2223D basis in the retired §3 is architecture-independent and carries over. Its *consumers*
change, so the requirements are restated rather than inherited.

| ID | Requirement |
|---|---|
| **REQ-BR2-01** | Static bend radius ≥ **12.5 mm** at every formed bend in a cluster tail. IPC-2223D Table 4-1 gives 6 × total thickness as the dynamic floor (~1.2 mm at 0.20 mm stack); 12.5 mm is retained from the retired document as the deliberately conservative static value. |
| **REQ-BR2-02** | ≥ **25 mm dynamic** applies to any path that flexes in service. In this architecture that set is **empty** for the module interconnect. If a later revision reintroduces a service loop, this requirement binds it. |
| **REQ-BR2-03** | No bend within **5 mm** of a rigid-flex transition, stiffener edge, blind-mate boss, or cluster carrier edge. Bending at these transitions delaminates the flex from the stiffener rather than merely fatiguing copper. |
| **REQ-BR2-04** | L1 lamination geometry must **enforce** REQ-BR2-01 by construction. A tail must not be capable of taking a tighter radius during L1 assembly. |
| **REQ-BR2-05** | Rigid-flex bend regions must not fall under a cluster clamp plate footprint or under a socket, so clamp load never bears on a formed bend. |

### 8.4 Serviceability

Cluster granularity makes the inner bowl **field-repairable at cluster level** — a damaged
controller board replaces **3–6 sockets** (the realised cluster sizes under the 18-cluster
partition; Rev 1 said 7, which no cluster reaches), not the whole bowl. This is the concrete advantage over Option 2 and it should
be reflected in the service-network tiering (`docs/reference/service-network.md`) — noted as
**OI-SHELL2-08**, not decided here.

---

## 9. EMI, EEG integrity, and the shielding envelope

### 9.1 The EEG separation constraint — the mechanism is gone, the threshold is not

The retired requirement was ≥15 mm PBM-to-EEG separation, verified in CAD (DRC-18a) with a
prototype oscilloscope check that injected EEG artifact stays **< 5 µVpp** (DRC-18c). It was met by
a geometric trick: *"Zone module FPCs (scalp-side) and EEG cables (outer-side) are on opposite sides
of the [CFRP](GLOSSARY.md#cfrp) shell wall,"* achieving 18–22 mm and closing DRC-18 **without a barrier**.

**That trick is unavailable.** EEG electrodes now live *inside* T1-B hex tiles (NP-HEX-ZM-001 §4a),
on the same L1 carrier as PBM drive current, at a distance set by the 40 mm tile — not by the shell
wall. Within L1 the best geometric separation available is the laminate wall, ~2–3 mm.

**Therefore: ≥15 mm is not achievable and this document does not claim it.** Separation was always
a *mechanism*; <5 µVpp is the *end*. The end is retained and met by four mechanisms in combination:

| # | Mechanism | Requirement |
|---|---|---|
| 1 | **Shorten the analog path** — electrode analog is muxed at the cluster onto guarded lanes and digitized at the PAN; N3 never leaves its carrier | REQ-EMI-01 |
| 2 | **Guard, don't separate** — N4 lanes run under a continuous DRL-driven guard plane on L1's scalp-facing face, sandwiched away from N1 by the laminate core | REQ-EMI-02 |
| 3 | **Make the artifact deterministic and therefore subtractable** — §9.5 | REQ-EMI-03/04 |
| 4 | **Minimize the source** — broadside loop-area control, §9.3 | REQ-EMI-06 |

> **Verification changes, the threshold does not.** DRC-18c's oscilloscope test (EEG recording, all
> LEDs at full PWM load, artifact < 5 µVpp) is retained verbatim as **SH2-DRC-16**. It is now a
> harder test to pass and a more important one, because no geometric margin backs it up.

### 9.2 Why the therapeutic band cannot be filtered off the bus

A tempting answer is "decouple it on the tile." The arithmetic refuses:

To hold a 40 Hz / 25 % duty pulse (6.25 ms on-window) at 0.25 A within a 100 mV rail droop:

> C = I·t/ΔV = 0.25 A × 6.25 ms / 0.1 V = **15.6 mF per tile**

That is not placeable on a 40 mm tile. For the PWM carrier (≈20 kHz, 25 µs) the same expression
gives ~62 µF, and for switching edges a 100 nF + 10 µF pair suffices.

**Conclusion:** on-tile decoupling kills the carrier and the edges and **cannot touch the
therapeutic envelope**. The 0.5–100 Hz modulation *is* the therapy (CLAUDE.md §3: seven frequency
presets, 2/6/10/20/40 Hz), and it is by construction bus current in exactly the EEG band and
exactly the ELF band the Helmholtz loop cancels. It must be handled geometrically and
computationally, never by filtering.

### 9.3 Loop-area control — the primary mitigation

| Geometry | Loop area over a 200 mm cluster feed | *Rev 1: 0.25 A @ 40 Hz (12 V)* | **Rev 2: 0.125 A @ 40 Hz (24 V)** |
|---|---|---|---|
| Same-layer pair, 5 mm apart | ~1,000 mm² | *~1.9 µT* | **~0.95 µT** |
| **Broadside pair, 0.1 mm dielectric** | **~20 mm²** | *~37 nT* | **~19 nT** |

*(B ≈ µ₀·I·A / 2πr³, on-axis, order-of-magnitude only — bench confirmation is **SH2-DRC-17**.)*

**The 24 V rail halves every field figure in this table at equal delivered power** — the field is
linear in current and the geometry is unchanged. That is a real second-order benefit of D-6 that
neither `NP-HW-HEXTILE-001` (which derived 24 V from contact current and string length) nor
`NP-HW-HUB-001` (which derived the ~17 % boss-current benefit from *placement*) states: the
therapeutic-band self-field on L1, which §9.5 exists to make subtractable, is halved before any
mitigation is applied.

**The requirement does not relax.** REQ-EMI-06's ≤25 mm² loop-area limit is a *geometry* constraint
and is unaffected by rail voltage; halving the current is margin, not permission. Fifty-fold
remains the ratio between the two constructions. And ~19 nT is still the same order as the ambient
ELF the cancellation loop exists to null, which is precisely why §9.5 stays mandatory rather than a
refinement.

| ID | Requirement |
|---|---|
| **REQ-EMI-06** | Every `VLED+`/`PGND` pair is **broadside-coupled with full overlap** across its entire run, dielectric ≤0.2 mm. Loop area per cluster feed ≤ **25 mm²**. |
| **REQ-EMI-07** | Supply and return travel together for the whole path. **The LED return may not use a plane, a chassis, or any structure other than its paired `PGND` conductor.** |

### 9.4 Two prohibitions

| ID | Prohibition | Reason |
|---|---|---|
| **REQ-EMI-08** | **The shell, the shield stack, the [mu-metal](GLOSSARY.md#mu-metal), and any DRL-driven structure may NOT serve as an LED or tES current return path.** | CLAUDE.md §4.3 bonds the shell to the EEG [DRL](GLOSSARY.md#drl) output — it is a *driven shield*. Returning therapeutic-band current through it injects that current directly into the EEG reference. This is the single most consequential rule in this document. |
| **REQ-EMI-09** | **The N1 power distribution may NOT form a closed ring around L1.** Topology is a tree from the PAN. | A ring is a literal loop antenna at bowl scale and a ground loop; it would defeat REQ-EMI-06 no matter how well each segment is coupled. |

### 9.5 The fluxgate interaction — deterministic, not dithered

NP-HEX-ZM-001 §5.3.1 reason 3 kept the Helmholtz coils *off* L1 because *"the inner carrier holds
the EEG electrodes, tES drivers, and their µV-sensitive FPC leads. A [dB](GLOSSARY.md#db)/dt source millimetres away
injects its drive current and switching harmonics … straight into the recording it exists to
protect."* The N1 bus is a dB/dt source on L1. The rationale that justified the coil/sensor split
does not automatically survive it, and this document must not quietly weaken it.

Three requirements follow, and one of them inverts standard EMC practice:

| ID | Requirement |
|---|---|
| **REQ-EMI-03** | **Bus traffic and PBM pulse phase are deterministic and phase-locked to the EEG/fluxgate sample frame.** Reserve **sense-quiet windows** in which no I2C transaction and no commanded pulse edge occurs during an acquisition aperture. `SYNC` (§5.1 contact 7) exists for this. |
| **REQ-EMI-04** | **Spread-spectrum / dithered PWM is prohibited on the LED drivers.** The reflexive EMC fix smears bus energy into broadband noise across the EEG band, which neither the notch nor subtraction can remove. A deterministic artifact is a *known line* and is subtractable; a dithered one is irreducible noise. |
| **REQ-EMI-05** | **Feed-forward self-field subtraction.** The cancellation controller subtracts a *predicted* self-field rather than chasing the measured one. The prediction must bind to **measured PD/dose telemetry, not commanded current** — LED aging, PD-metered compensation and the 62 °C throttle all make actual current diverge from commanded, and a command-based model goes stale exactly when the throttle is active. This extends the existing "synchronous Helmholtz subtraction from EEG" and TMS-gated cancellation primitives (CLAUDE.md §4.3). |

Plus two structural rules:

| ID | Requirement |
|---|---|
| **REQ-EMI-10** | **No conductive addition to L1 without fluxgate re-qualification.** NP-HELMET-GEOM-001 §3.2 constrains L1 to non-magnetic / low-eddy *because the fluxgates mount there* — CFRP is rejected for L1 on that ground alone. The standard EMC response to bus artifact (guard pours, ferrites, shield cans) would itself violate that invariant. Any added conductive mass on L1 requires re-qualification against the fluxgate accuracy budget. |
| **REQ-EMI-11** | **Cancellation calibration is configuration-dependent.** Because any tile type may occupy any socket (§4a) and blanking plugs may be fitted, the bus current distribution — and therefore the self-field at each fluxgate — changes per configuration. §5.3.1 reason 4's "fixed coil-drive→field transfer" no longer holds unconditionally. Recalibration must be triggered on `np_module_map` rebuild, which already fires on any insertion change. |

### 9.6 The shielding envelope is not breached

Everything in N1–N5 lives **inside** the Faraday envelope: NP-HEX-ZM-001 §5.2 establishes that the
passive stack is entirely on the outer bowl and L1 nests inside it, so the parting plane is a
mechanical seam and not an aperture through the shield. This interconnect adds **no new aperture** —
it shares the existing posterior boss (§4.3). The external RF claim (≥40–60 dB RF, ≥35–45 dB ELF
magnetic) is therefore unchanged in mechanism.

What *is* new is an **internal** emitter inside the envelope. A [Faraday cage](GLOSSARY.md#faraday-cage) does not protect the
EEG electrodes and fluxgates that share the enclosure with the source — which is why §9.1–9.5 are
requirements on the bus itself rather than on the shield. **[EMF-1](GLOSSARY.md#emf-1)**'s acceptance criterion
(prototype two-layer attenuation ≥ single-shell baseline) is necessary but **not sufficient** for
this document; **SH2-DRC-16/17** add the internal measurements it does not cover.

---

## 10. BOM and manufacturing impact

### 10.1 BOM delta (per headset, estimates — EE Lead confirmation required)

> All figures below are **engineering estimates at architecture level**, derived from the component
> classes named in §3.2 and unit costs in NP-HW-HUB-001 Rev 2 §7 / NP-HW-FPC-001 Rev 5 §6.2. They
> are not quotations and must not be carried into a costed BOM without EE Lead confirmation
> (**OI-SHELL2-05**).

**⚠ Rev 1's total ($125–216) was computed at 12 passive carriers. Both inputs changed.** The
controller tier is now costed from `NP-HW-HUB-001` §8.1's component-level derivation × 18, which is
the same **$114.12** that `NP-HW-HEXTILE-001`'s Rev 2 banner records — the two documents agree.

**Controller tier (per `NP-HW-HUB-001` §8.1 × 18):**

| Line | Qty | Unit | Total |
|---|---|---|---|
| **STM32G071 (UFQFPN32) cluster MCU** | **18** | $1.50 | **$27.00** |
| PCA9548A 8-ch I2C mux (TSSOP-24) | 18 | $0.60 | $10.80 |
| 16:1 PD current mux (2 × TMUX1308-class) | 36 | $0.55 | $19.80 |
| 8:1 NTC mux | 18 | $0.35 | $6.30 |
| Zero-drift TIA op-amp (MCP6V51 / OPA378 class) | 18 | $0.60 | $10.80 |
| Vishay DG2788A gain switch | 18 | $0.20 | $3.60 |
| Rf 47 kΩ + 22.1 kΩ, 0.1 %, ≤25 ppm/°C | 36 | $0.02 | $0.72 |
| Pull-ups, address straps, decoupling, [ESD](GLOSSARY.md#esd) | ~400 | — | $2.70 |
| Cluster PCB (small 4-layer + rigid-flex tail) | 18 | $1.80 | $32.40 |
| **Controller-tier subtotal** | | | **$114.12** |

**Interconnect additions this document owns (not in HUB-001 §8.1):**

| Line | Qty | Unit (est.) | Total (est.) | Note |
|---|---|---|---|---|
| Low-leakage electrode mux (N4) | 18 | $0.60–1.20 | $11–22 | Record/stim select |
| High-side load switch, **24 V-rated** | 18 | $0.35–0.50 | $6–9 | Part class changed by §5.4 |
| Socket spring-contact array | 80 | $0.40–0.80 | $32–64 | **19 contacts each when priced**; 20 since P-6 (§5.1.4), **not re-priced here** (EE Lead, `OI-SHELL2-05`); two staggered rows (§5.1, REQ-SKT-01) |
| Cluster tail flex + PAN | 1 set | $8–14 | $8–14 | Laminated into L1, 18 tails |
| Blind-mate boss contact set | 1 | $3–6 | $3–6 | 20 tail groups, segregated returns |
| Hub-side: 4 × PCA9548A + PCA9615 pair | 1 set | — | $4.60 | D-7 tree + differential link |
| ~~Module-side UID EEPROM~~ | ~~71~~ | — | **−$8.50** | **DELETED** — D-3 puts an MCU on every tile (§5.1.4) |
| **Estimated total, all lines** | | | **$175–225** | |
| *Retired architecture removed* | | | *−($18–30)* | 5 × FPC tails + 5 × Hirose FH34S + EEG harness |

Three honest observations, the second of which is new and unflattering:

1. **It is a real increase**, on the order of $150–200 at the L1 level, and it is the price of
   16× the sockets — roughly **$2.20–2.80 per socket**, against ~$4–6 per socket for the retired
   five large modules. Per socket the architecture is still cheaper; per headset it is not.
2. **Rev A understated it by ~40 %, and both corrections push the same way.** The cluster count rose
   12 → 18 (+50 % on every per-cluster line) and the carrier gained a $1.50 MCU it did not have.
   Rev 1's *"$1.30–2.40 per socket"* is superseded. This is stated because Rev 1's number has been
   quoted downstream.
3. **Where it lands still matters, and that argument survives intact.** The cost is concentrated on
   the cluster controllers — ordinary small 4-layer rigid-flex assemblies from a mature supply
   base — rather than on the Hub PCB, where SMART-1's residual implied ~80 analog front ends on a
   single board. `NP-HW-HUB-001` §8.4 makes the same point quantitatively: naively scaling Rev 2 to
   80 sockets costs ~$67 in silicon *and* ~880 conductors through the parting plane. **The cluster
   tier is not more expensive; it is the same money spent where it works.**

> **Not in this table, and much larger than it:** `NP-HW-HEXTILE-001` §6.4 puts on-module driver +
> metering at **~$11.53/tile ≈ $920/headset** at 80 populated sockets, of which **~$10/tile is two
> InGaAs [photodiodes](GLOSSARY.md#photodiode)**. That is ~4× everything above and is orthogonal to this document — it is
> **OI-HEXTILE-06** (PD population), and it should be decided jointly with OI-HEXTILE-09.

### 10.2 Manufacturing impact

| Change | Consequence |
|---|---|
| **L1 becomes an electro-mechanical assembly**, not a molded part | New supplier category — rigid-flex lamination into a molded carrier. Add to `NP-PROC-SUP-001` as a new CAT (alongside CAT-A moulding / CAT-B CFRP / CAT-C [PDMS](GLOSSARY.md#pdms)). **OI-SHELL2-04** |
| **Module tails eliminated** | The T1-A/B/C tile is a sealed body with a back-face pad array. No FPC tail artwork, no ZIF, no stiffener, no per-module bend qualification |
| **80 × IPX4 socket seams** | NP-HEX-ZM-001 §6 already flags the per-tile seam-length budget; a compression contact array under a co-molded LSR land (NP-HELMET-GEOM-001 §3.1) is compatible, but the contact array is a new ingress path to qualify. **SH2-DRC-11** |
| **Cluster-level rework** | A failed socket is a carrier swap (7 sockets), not a bowl scrap. Improves yield economics and field service |
| **No per-zone molded FPC channels** | The retired REQ-ST-01..07 shell channel features are deleted from shell tooling. Net simplification of the shell tool; the complexity moves into the L1 lamination |
| **Contact plating** | Compression contacts need hard gold on both halves; `NP-HW-HEXTILE-001` §7.1 raises the spec to **≥0.8 µm over nickel, both sides** (from the retired ≥0.5 µm cobalt-alloyed precedent, NP-HW-FPC-001 §5.1) and adds ≤50 mΩ contact resistance and ≥500 mating cycles. Fretting is the wear mode, and §5.1.5 makes it the binding term in the `VLED+` count. **SH2-DRC-09** |
| **The cluster board is now an active assembly** | 18 boards carrying a programmed MCU means firmware load, functional test and traceability at the *board* level, not just the headset level. A new IEC 62304 Class B software unit (`NP-HW-HUB-001` §9.6) ships on it. Adds a programming/test step to L1 lamination that Rev 1's passive carrier did not have. **OI-SHELL2-04** |

### 10.3 The thermal load this architecture adds — and nobody owns it

Rev A's passive carrier dissipated essentially nothing, so it raised no thermal question. **Eighteen
active cluster controllers do.** Each carries an STM32G071 plus a zero-drift op-amp, three analog
mux banks and an I2C switch, running **continuously** for the whole session — not duty-cycled like
the emitters.

The reason this is not obviously small is where it lands. `NP-THERM-CFD-C2-001` §7 characterises the
**inter-bowl gap as stagnant air** and puts it at **0.231 m²K/W — the single dominant term in the
entire outward resistance path** (total outward ≈ 0.393 m²K/W, i.e. the gap is ~59 % of it, and the
gap conducts only: Ra ≈ 300 at 6 mm, below the 1708 convection threshold). That analysis was run for
the *fan-off* worst case and concluded the outward path is **~4× more resistive than the inward path
to the perfused scalp** — which is why it predicted NO-GO on Path A and forced Path B1.

**The consequence, stated plainly:** heat added on the gap-facing side of L1 sits behind the most
resistive layer in the outward path, and the preferential direction out of that gap is *inward*,
through the module body and the scalp — the same 42 °C applied-part envelope the whole thermal
programme is defending. Rev 1's §4.1 line that gap-facing components are *"out of the scalp thermal
path"* is **not established** and should not be relied on.

**This document does not size it** — it has no [CFD](GLOSSARY.md#cfd) and no per-board power figure. It raises it:
**OI-SHELL2-11**, cross-referenced to the THERM-1a CFD (`NP-THERM-CFD-001` case matrix, of which
C2 is one row). Two things the CFD case needs that do not exist yet: a measured or budgeted
per-controller dissipation, and a case with the source on the **gap-facing** side of L1 rather than
at the LED junction plane.

---

## 11. Design review checklist

To be completed in CAD/schematic review before this document can move DRAFT → BASELINED (which
additionally requires REG-1 and ACT-1 to close). Each item requires a named reviewer and a
pass/fail with supporting evidence.

| # | Check item | Method | Pass criterion | Owner |
|---|---|---|---|---|
| SH2-DRC-01 | Cluster partition of the lattice covers every socket exactly once, ≤8 per cluster | Generated from `sync-socket-map.ts` | 100 % coverage, no socket in two clusters | FW/ME |
| SH2-DRC-02 | Cluster count within the D-7 segment budget and the provisioned connector positions at the final lattice *(Rev A read "≤16 (8 branches × 2)" — that ceiling is retired with the Rev 1 tree, §3.4)* | Count | **≤32 segments and ≤20 connector positions**; 18 at the v1 lattice | ME/EE |
| SH2-DRC-02a | Cluster partition satisfies **CLUSTER-1 + SYM-1 + CONTIG-1** — mirror-symmetric, flower/partial-flower only, zero pendant petals | Generated from `sync-socket-map.ts` vs `np_hextile_cluster_map.svg` | Matches the 18-cluster partition; re-derive on any REG-1 re-cut | ME/FW |
| SH2-DRC-02b | Worst-case **single-cluster** feed sized at the vault ceiling, not at 1/18 of it (§5.4) | Schematic + firmware budget review | Cluster feed ≥ ~1.46 A; a global power governor present and **denominated in watts against the negotiated PD contract, never in a tile count** (`NP-HW-HEXTILE-001` `OI-HEXTILE-09`, as scoped at its Rev 7). *(Rev 10: this read "global governor present", with no unit.)* | EE/FW |
| SH2-DRC-03 | Every cluster carrier ≤50 mm from its furthest socket (N3 run length) | CAD measurement | ≤50 mm | ME |
| SH2-DRC-04 | Cluster tail static bend radius at every formed bend | CAD measurement | ≥12.5 mm (REQ-BR2-01) | ME |
| SH2-DRC-05 | No bend within 5 mm of any rigid-flex transition, stiffener, boss or carrier edge | CAD | REQ-BR2-03 | ME |
| SH2-DRC-05b | Socket pin table matches `NP-HW-HEXTILE-001` §7.2 pin for pin **and name for name** | Mechanical diff of the two tables, not a review | Identical; zero signals differing only in spelling (§5.1.7) | EE |
| SH2-DRC-05a | **20-contact pad array** *(19 until P-6, `OI-MMSOCK-12`)* **is two staggered rows** and fits inside the tile inradius with mis-key asymmetry and `SEAT#` at a mechanical extreme (**REQ-SKT-01**, §5.1.6). The row split and the 20th pad's position are chosen here, in CAD, and are open. **Also: net-to-position assignment follows §5.1.6a `ALT-SKT-D`** — redundant and digital nets at the array ends, singleton sense nets (`PD1_K`, `PD2_K`, `AGND`, `NTC`, `ELEC`, `ELEC_REC`) mid-array, `VLED`/`PGND` broadside pairs contiguous. **Also (2026-12-09, `NP-HW-HEXTILE-001` §7.3): each socket pin's free height is in its mating group (group 1 tallest, group 3 middle, group 4 `SEAT#` shortest), with each gap above `Δz_max` and the sum within the usable deflection** | CAD | Span ≤20 mm; ±0.4 mm lateral blind-mate tolerance held across a full cluster; no singleton sense net at an end position; pin heights meet §7.3's bound once `OI-SHELL2-12` gives `d_usable` | ME/EE |
| SH2-DRC-06 | No formed bend under a clamp plate footprint or a socket | CAD | REQ-BR2-05 | ME |
| SH2-DRC-07 | Zero dynamic-flex paths in the module interconnect | Design review | Set is empty (REQ-BR2-02) | ME |
| SH2-DRC-08 | Socket contact force, wipe distance, **usable working deflection** and mating cycle rating. **Run on a CURVED pair per `CURV-1`** — flat coupons do not test this interface | Bench | ≥1,000 cycles, wipe ≥0.3 mm; **working deflection range REPORTED, not assumed** — it is the quantity a height error actually spends, and no document states it (`OI-SHELL2-12`) | ME/EE |
| SH2-DRC-09 | Contact plating hard gold ≥0.5 µm both halves; fretting resistance | Coupon | Contact R drift <20 % over cycle life | EE |
| SH2-DRC-10 | Cluster clamp plate load with final contact count vs one-handed input force — **restate against a 6-tile plate, not 7** (§5.1.6) | Bench + HFE | RISK-22 intent met with §5.4a actuator | ME/HFE |
| SH2-DRC-10a | **The adopted 3 `VLED+` deliver the ≥2× degraded-case margin §5.1.5's rule asserts.** *(Re-pointed: this no longer selects between 2/3/4 — 3 is decided. It verifies the rule on real contacts.)* | Bench: force one contact to elevated R, measure current share + local ΔT | Survivor ≤0.5 A (≥2× vs ≥1.0 A rating); no [thermal runaway](GLOSSARY.md#thermal-runaway) over cycle life | EE/ME |
| SH2-DRC-10b | `SEAT#` asserts only when every other contact is home; a partially-seated tile that answers I2C is detected (§5.1.3a) | Bench: partial insertion sweep with PD readback | No plausible-but-wrong dose reading at any insertion depth | EE/FW |
| SH2-DRC-11 | IPX4 maintained at the socket contact array after 10 swap cycles | Test | IPX4 (RISK-16 precedent) | ME |
| SH2-DRC-12 | `SAFE_EN[n]` gates the cluster LED rail and the tES record/stim selector | Schematic + bench | No emission with `SAFE_EN[n]` low, any bus state | EE/Safety |
| SH2-DRC-13 | **Restated Rev 5 (2026-09-25).** `SAFE_EN[n]` and `PBM_CRANIAL_PERMIT` both read **LOW (disabled)** while undriven and through the power-on reset of whichever tier drives them. Each cluster's load switch conducts only when both are HIGH (`NP-HW-HUB-001` HUB-REQ-C06). They arrive on tail conductors 11 (`SAFE_EN[n]`) and 13 (`PBM_CRANIAL_PERMIT`) (§5.2). *Rev 4 read: "`SAFE_EN[n]` defaults LOW at Safety-MCU power-on reset". It named the wrong commander, because HUB-REQ-C05 has the **hub** drive `SAFE_EN[n]`* | Schematic review + [BSP](GLOSSARY.md#bsp) review | Both nets LOW before any modality task starts; pull-downs present at every receiver; the AND is realised in hardware | EE/Safety + FW |
| SH2-DRC-14 | Watchdog expiry removes all cluster rails <50 ms | Bench | <50 ms (CLAUDE.md §4.2) | EE/Safety |
| SH2-DRC-15 | `VLED+`/`PGND` broadside overlap and loop area per cluster feed | CAD/stackup | ≤25 mm², dielectric ≤0.2 mm (REQ-EMI-06) | EE |
| SH2-DRC-16 | **EEG artifact with all LEDs at full PWM load** (retained from retired DRC-18c) | Oscilloscope, prototype | **<5 µVpp**, all frequencies | EE |
| SH2-DRC-17 | Fluxgate self-field from the N1 bus, per module configuration | Bench, magnetometer | Within cancellation-loop budget (**OI-SHELL2-07**) | EE |
| SH2-DRC-18 | No LED/tES return path through shell, shield, mu-metal or DRL structure | Schematic + continuity | REQ-EMI-08 — zero | EE |
| SH2-DRC-19 | N1 topology is a tree; no closed ring on L1 | Netlist inspection | REQ-EMI-09 | EE |
| SH2-DRC-20 | Boss contact groups segregated with independent returns | Schematic + boss layout | REQ-EMI-05 / §4.3 | EE/ME |
| SH2-DRC-21 | Sense-quiet windows honoured; no bus edge inside an acquisition aperture | Logic capture | REQ-EMI-03 | FW |
| SH2-DRC-22 | Spread-spectrum/dither disabled on all LED drivers | FW config review | REQ-EMI-04 | FW |
| SH2-DRC-23 | Feed-forward self-field model binds to measured PD/dose telemetry | Code review | REQ-EMI-05 | FW |
| SH2-DRC-24 | Cancellation recalibration fires on `np_module_map` rebuild | Bench | REQ-EMI-11 | FW |
| SH2-DRC-25 | No conductive addition to L1 beyond the qualified budget | Stackup review | REQ-EMI-10 | EE/ME |
| SH2-DRC-26 | Vault PBM ceiling enforced twice (firmware budget + PAN feed rating) | Bench | ≤ CLAUDE.md §4.5 envelope | EE/FW |
| SH2-DRC-27 | Electrode mux leakage and Ron mismatch impact on EEG [CMRR](GLOSSARY.md#cmrr) | Bench | Leakage <1 nA; CMRR within ADS1299 spec | EE |
| SH2-DRC-28 | Broadcast-write and addressed-read modes verified with a full cluster set | Bench | Whole-vault stop in one transaction | FW |
| SH2-DRC-29 | **An open socket is never powered (REQ-SKT-02, §6.1).** The cluster load switch conducts only when every socket position reads `SEAT#` asserted; unpopulated positions are tied asserted; the tES record/stim selector takes the same enable | Schematic review, then bench: a full cluster with tiles and blanking plugs, each socket in turn left open, part-seated, and lifted mid-session, with `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]` both HIGH | `VLED+` absent at every socket of the cluster whenever any socket is open or part-seated, with no firmware running on the cluster MCU or the hub; a full set of tiles and plugs powers the cluster | EE + Safety |
| SH2-DRC-30 | **The all-seated gate's circuit (REQ-SKT-03, REQ-SKT-04, §6.2).** Pull-up on every `SEAT#` input above `R_seat × (VCC_3V3 / V_IL,max − 1)` at worst-case tolerances; 8-input NOR into a 3-input AND with `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]`; filter on `ALL_SEATED` with a bypass diode on the open edge | Schematic review against the chosen parts' datasheets; bench: `SEAT#` chatter injected on a seated socket, and a tile and a plug each seated through a worst-case contact resistance | A seated tile and a seated plug each read seated; chatter shorter than the hold-off never restores power early; the open edge's cut time equals the unfiltered gate's | EE |
| SH2-DRC-31 | **The gate's power-up self-test (REQ-SKT-05, §6.2).** The test output lifts every input above `V_IH,min` against a seated module's 1 kΩ, through its diode; it can only remove power | Bench: gate output forced stuck at "seated" (fault injection), test output held asserted, test output left floating; firmware host test of the hub's refusal once the firmware exists | A stuck gate fails the test and the hub never asserts `SAFE_EN[n]` for that cluster; a held or floating test output never powers the cluster | EE + FW + Safety |

*(33 items at Rev 2; 28 at Rev 1; the retired document carried 23.)*

---

## 12. Open items

| ID | Description | Owner | Blocking |
|---|---|---|---|
| ~~OI-SHELL2-01~~ | **✅ CLOSED 2026-08-11 — N1 bus rail is 24 V.** Rev 1 assumed 12 V as an explicit estimate against this item. `OI-HUB-C17b` **ADOPTED** `NP-HW-HEXTILE-001` **D-6**, derived twice (contact current 1.04 A/tile; series-string length keeping linear overhead ≤7 %) plus a third argument from `NP-HW-HUB-001` §7.5.5 that Rev 1's own 2-contact `VLED+` budget had **zero derating at 12 V and ~2× at 24 V** — i.e. Rev 1's contact count and its rail were mutually inconsistent. **20 V PD-native was considered and rejected**: Autonomous runs from any PD source and Standard T1 from 15 V, so the rail must be regulated independently of what PD negotiated, which puts a conversion stage back regardless. Propagated at §5.4, §5.1.5, §7.1, §9.3, §10.1. **Residual, tracked as OI-HUB-C19, not here:** sizing and siting the 15–20 V → 24 V boost (provisionally the Hub PCB) and verifying HUB-REQ-C04 | — (closed) | — |
| OI-SHELL2-02 | **Boss contact-group segregation and independent returns** (§4.3). Cheap now, expensive after MECH-1 tools the posterior boss. **Rev 2 changed the input, not the requirement: the boss now carries 20 tail groups rather than 16** (§7.1), and if §7.1a's broadcast enable is adopted the {N2/N5} group loses its per-cluster star leg and becomes a trunk — **which changes the segregation layout, not just its size**. Still time-boxed, and now additionally **gated on OI-HUB-C07** for the group structure | EE + ME Lead | **MECH-1 — time-boxed;** input from OI-HUB-C07 |
| OI-SHELL2-03 | **P-6 (the principal, 2026-09-23; written in by `OI-MMSOCK-12`) moved the count to 20, so (a) now reads 20 and (b) asks about 36.0–60.0 N on a 6-tile plate. (b) stays OPEN for ME and HFE.** `ELEC_REC`, the T1-B's recording-only electrode, shares contact 14's shield (§5.1.4). (d)'s two-row array stands at 20, with the split and the 20th pad's position open (SH2-DRC-05a). Close the contact-count ↔ clamp-input-force coupling (§5.1) jointly with MECH-2 and the §5.4a HFE formative. **Rev 2 re-based it, and the count half is now CLOSED.** (a) **The socket contact count is 19 and is decided** (§5.1.4): `SEAT#` adopted from D-5, `SYNC`/`DGND` retained, 2 reserved dropped, N3 retained, and **`VLED+`/`PGND` = 3+3 by principal decision 2026-08-11** under §5.1.5's rule — *loss of any one contact must still leave ≥2× derating*. Rev 1's 18, D-5's 16 and **`NP-HW-HUB-001` §7.5.2's 14–15 (void — they assumed D-4 deletes N3, and §3.3a keeps N3)** are all superseded. (b) **What remains is the force question only**, and it is a human-factors one: is **34.2–57.0 N** on a 6-tile plate one-handed-achievable through the §5.4a over-centre actuator at Parkinson's H&Y II–III? Note the count increase is **more than paid for by the partition correction** — 19 contacts on a 6-tile plate is *below* Rev 1's 18 on a 7-tile plate (§5.1.6). (c) OI-SHELL2-03's original target ("18 → 12 cuts plate load by a third") was written against a 7-tile plate and must be restated. (d) **REQ-SKT-01 is now binding, not conditional** — a 19-contact single row spans 38 mm and is not viable at 2.00 mm pitch on a 40 mm hex; two staggered rows, verified by **SH2-DRC-05a**. **SH2-DRC-10a is re-pointed** from selecting 2/3/4 to verifying that 3 delivers the asserted margin | ME + HFE + EE | MECH-2; RISK-22 accessibility; **SH2-DRC-05a**, **SH2-DRC-10a** |
| OI-SHELL2-04 | Add a rigid-flex-into-molded-carrier supplier category to NP-PROC-SUP-001. **Rev 2 widened the scope:** the board is no longer passive, so the category must cover MCU placement, firmware load, board-level functional test and IEC 62304 Class B software traceability on an assembly laminated into a molded part (§10.2) | Procurement + Quality | L1 sourcing; SW item registration |
| OI-SHELL2-05 | Confirm §10.1 BOM estimates against quotations. **Also reconcile the per-tile power allocation**: this document's ≤3 W sustained share vs `NP-HW-HEXTILE-001` §9.2's 6.25 W duty-cycled average (25.0 W instantaneous). They answer different questions and are nowhere reconciled; N1 conductor sizing depends on which binds (§5.4) | EE Lead | Costed BOM; N1 conductor sizing |
| OI-SHELL2-06 | Bus dwell-time budget: worst-case addressed-read sweep of all sockets vs closed-loop adaptation cadence | FW | Session timing |
| OI-SHELL2-07 | Set the fluxgate self-field budget the N1 bus must stay within (SH2-DRC-17 pass criterion) | EE Lead | EMF-1/EMF-2 sign-off |
| OI-SHELL2-08 | Reflect cluster-level repair in the service-network tiering | Service | `docs/reference/service-network.md` |
| OI-SHELL2-09 | **Controlled-document updates this architecture implies but does not make:** NP-HEX-ZM-001 §5.3.1/§5.4a (bus on L1 vs reasons 3–4), NP-HELMET-GEOM-001 §2 (L1 module depth assumes a "20-pin FPC"; tiles now have no tail) and §3.2, and a new [FMEA](GLOSSARY.md#fmea) entry for the §4.3 shared-return failure alongside FMEA-G07-01. **Rev 2 added three:** (i) ~~**`NP-HW-HEXTILE-001` §7.1–7.2 (D-5)**~~ — **✅ DONE 2026-08-11, HEXTILE Rev 3.** The 16-position count and pin table are superseded by §5.1.4's 19; the 2.00 mm pitch, spring-on-socket choice, ≥0.8 µm hard-gold plating, ≤50 mΩ / ≥500-cycle specs and §7.3 mating sequence carried over unchanged, and REQ-SKT-01's two-row array is reflected there. HEXTILE Rev 3 also raises **OI-HEXTILE-15** (its §5.3/§6 still read as though D-4 holds — module BOM, not tooling-blocking) and **OI-HEXTILE-16** (`GUARD` vs `ELEC_SHLD`, one conductor two names — pick one before Hub PCB Rev C release). (ii) ~~`NP-HW-HUB-001` §7.4 (12/16 → 18/20 connectors)~~ — **✅ DONE 2026-08-16, HUB-001 Rev 5**, which closes **OI-HEXTILE-14**: §7.4 now reads 18 populated / 20 provisioned, 216/240 pins and 4 × PCA9548A on LPI2C1–4, and the re-size reached four places this item had not named — §6.3 (18 DG2788A, not 10), §5.2 (the `ceil(n/8)` mux rate **and** a 16-controller tier-1 ceiling that 18 actually breaks), §8.2/§8.5 (18 boards; 216 parting-plane conductors, so the headline is ~4.1× not 8.8×) and HUB-DRC-C02. **Still open there:** §3.2 (LED-drive rationale, per OI-HUB-C15), §7.5.2 (14–15 figures void), §7.5.3 (passive-carrier model), and the §5.2 tier-1 *topology* rewrite — **the signal-naming portion is COMPLETE (2026-08-11): `ELEC`/`ELEC_SHLD` in §7.5.2, `ALERT#` and `SEAT#` in §125, and `ELEC_SIG` → `ELEC` in §113/§124 all aligned per §5.1.7. OI-HEXTILE-16 and OI-HEXTILE-17 both closed; no naming residual remains in this document set**. (iii) `NP-HEX-ZM-001` §5.4a MECH-2 (prices the flower at 12 boards / $76.08; actual 18 / $114.12) | Quality | DHF consistency; **(i) blocks socket tooling** |
| OI-SHELL2-10 | Decide whether the ADS1299 bank sits at the PAN (assumed) or the Hub PCB; moves an SPI interface across the boss. `NP-HW-HUB-001` §7.4 response 3 **accepts the PAN** as the better placement; the item stays open only for the Hub PCB Rev C schematic to confirm | EE Lead | Hub PCB Rev C |
| **OI-SHELL2-11** | **NEW — inter-bowl thermal load from 18 active cluster controllers (§10.3).** Rev 1's passive carrier dissipated essentially nothing and raised no thermal question. Eighteen boards each carrying an STM32G071, a zero-drift TIA op-amp, three mux banks and an I2C switch dissipate **continuously** (emitters are duty-cycled; this is not) into the inter-bowl gap, which `NP-THERM-CFD-C2-001` §7 characterises as **stagnant air at 0.231 m²K/W — ~59 % of the entire outward resistance path** (total outward ≈ 0.393 vs inward ≈ 0.108 m²K/W). That analysis already concluded the outward path is **~4× more resistive than the inward path to the perfused scalp**, which is why Path A was NO-GO and Path B1 committed. Heat added on the gap-facing side of L1 therefore sits *behind* the dominant outward resistance, and §4.1's claim that gap-facing components are "out of the scalp thermal path" is **not established**. **Two inputs do not exist yet:** a budgeted per-controller dissipation figure, and a CFD case placing the source on the **gap-facing side of L1** rather than at the LED junction plane. **This is the thermal load that moved sides when OI-HUB-C17c resolved against D-4** (§3.3a) — D-4 would have put this silicon on the tile instead, which is the question C17c's *other*, still-open half asks. The two must be assessed as one budget, not separately | Thermal + EE Lead | **THERM-1a CFD** (`NP-THERM-CFD-001` case matrix); interacts with **OI-HUB-C17c**, SR-FAN-01…06, OI-FAN-01a |
| **OI-SHELL2-12** | **NEW — `SH2-DRC-08` specifies no working DEFLECTION range, and that is the quantity a height error actually spends.** The DRC gives contact force (0.3–0.5 N), wipe (≥0.3 mm) and cycles (≥1,000). `CURV-1` and §5.1.6a both had to compare a sagitta against the **wipe** figure — 0.471 mm vs 0.30 mm — because wipe is the only published *length* at this contact. **Wipe is a proxy and is being used past its warrant:** it is a sliding distance during mating, not the usable compression window, and the two are related only through beam geometry that is also unspecified (§5.1.6a notes beam ORIENTATION is likewise nowhere stated). Until the window is a number, no array-topology decision here can be closed on evidence — `ALT-SKT-A`'s trigger is written against it. **Report it from the `SH2-DRC-08` bench, on a curved pair; do not back-derive it from the wipe spec.** | ME/EE | `SH2-DRC-08`; gates `ALT-SKT-A` |
| **OI-SHELL2-13** | **NEW — `SEAT#` is a SINGLE-POINT detector and `SH2-DRC-10b` asks it a whole-interface question.** §5.1.3(a) places `SEAT#` at a mechanical extreme so it mates last, and `SH2-DRC-10b` requires *"no plausible-but-wrong dose reading at any insertion depth"*. One point sees lift **at itself**: a tilt about an axis through `SEAT#` lifts the core while `SEAT#` reads home, and the §5.4a plunger permits tilt in any direction. **This is a hole in the CURRENT arrangement, not one created by any §5.1.6a alternative** — `ALT-SKT-B` moves the point without closing it. Closing it properly costs contacts (three extremes 120° apart, or a two-pad sense loop across a diameter), and contact count is the one budget §5.1.5 and RISK-22 have already closed. **So either `SH2-DRC-10b`'s criterion is narrowed to the tilt directions one point can see, or the count is reopened with §5.1.5's rule.** Do not let the bench close it by testing only the favourable direction. | ME/EE/FW | `SH2-DRC-10b`; couples to `OI-SHELL2-03` |
| **OI-SHELL2-14** | **NEW — are arc / non-rectangular spring-pin fields available in this class at all?** §5.1.6a's `ALT-SKT-C` is the only topology that drives height variation to **exactly zero**, and its viability turns on a supplier question nobody has asked: spring-pin blocks at this size are supplied as **rectangular grids**, and `NP-HW-HEXTILE-001` §7.1 deliberately puts the springs in the socket to keep the module a passive gold pad. A 19-pin arc is a custom pin field on the wearing half. **Ask this before costing anything else in §5.1.6a** — a "no" closes `ALT-SKT-C` outright and a "yes" makes it the leading candidate, and either answer is cheap to get. Fold into `OI-SHELL2-05`'s quotation round. | EE/Supply | `ALT-SKT-C`; `OI-SHELL2-05` |
| **OI-SHELL2-15** | **NARROWED 2026-12-09 (the principal) — implement REQ-SKT-02 (§6.1).** Raised the same day by `NP-TOOL-SHELL-002` OI-TSHELL2-10. **Decided (§6.2):** (a) the gate is an 8-input NOR (74HC4078 class) into a 3-input AND with `PBM_CRANIAL_PERMIT` and `SAFE_EN[n]`, with a pull-up on each `SEAT#` (REQ-SKT-03); (b) the cluster MCU tests the gate at every power-up through one diode-coupled test output and one read-back, the hub withholds `SAFE_EN[n]` from a cluster that fails, and the app is told per cluster, per-socket reading deferred (REQ-SKT-05); (c) the filter cuts with no added delay and restores only after a hold-off (REQ-SKT-04); (d) the blanking plug's element is an overmoulded PCB insert with hard-gold pads and 1 kΩ, `SEAT#` keeping the tile's last-to-mate stagger (`NP-ART-001` A26). **Still open:** (1) the pull-up value above REQ-SKT-03's bound, the test drive against REQ-SKT-05's, and the parts; (2) the hold-off time (into `docs/status/unjustified-choices.md` unless derived); (3) placement on the 0.80 mm board against the clamp boss (BOARD-1) and the two MCU pins in a pin budget no document holds; (4) the cluster MCU and hub firmware for REQ-SKT-05, not built; (5) a specification for the plug and its insert (none exists, `NP-ART-001` A26); (6) cost (`OI-SHELL2-05`). Original text: implement REQ-SKT-02: the gate's logic part and placement, `SEAT#` routing to the cluster MCU, debounce (`OI-HEXTILE-08`, RISK-18), and the plug's conductive element | EE Lead + ME + FW | SH2-DRC-29 to SH2-DRC-31; cluster controller schematic; blanking plug design |
| **OI-SHELL2-16** | **Raised 2026-12-27 — which net is the outer shield on: the EEG DRL output, or system ground?** `docs/reference/hardware-detail.md` §4.3 bonds the shell to the DRL **output**, a driven node. `NP-HEX-ZM-001` §5.3(b) says the shield must stay referenced to hub/system **ground** through the latch contacts (≤ 50 mΩ), and that this is what makes it a driven shield. `NP-TOOL-SHELL-002` §4.1 L-3 carries both and marks them decided. They are two nets: built as written, the latch contacts short the DRL amplifier's output to ground. **Decide:** (1) the net, and correct the documents that say otherwise; (2) the bond point, series resistor and current limit, none of which is specified; (3) how L1, L2 and L3 connect to each other, since the [PETG](GLOSSARY.md#petg) around the mu-metal insulates it; (4) if the shell is driven, the insulation and leakage limits for a patient-connected conductor on the outside of the helmet, with Safety. **Unchanged either way:** no LED or stimulation return current in the shield (`REQ-EMI-08`). `OI-FWHUB-73`, the DRL amplifier the firmware leaves off, needs this answer first. Found in the hardware document review of 2026-12-25 (`hardware/design/review/G1-emf-thermal.md` §3.4, finding G1-01) | EE Lead + EMC + Safety | DRL circuit; latch contacts; boss contact groups (`OI-SHELL2-02`); `OI-FWHUB-73` |

---

## 13. Cross-references

- **Lattice, clusters, two-bowl shell, SMART-1:** `docs/np_hex_zm_001.md` (NP-HEX-ZM-001 Rev 1)
  §3.4, §4a, §5.1–5.4a, §7
- **L0–L3 layer topology, L1 material constraints:** `docs/np_helmet_geom_001.md`
  (NP-HELMET-GEOM-001 Rev 1) §0, §2, §3.2
- **Superseded predecessor (bend-radius basis §3; EEG separation §2.4; 23-item DRC §5):**
  `docs/superseded/np_drv_shell_001.docx` (NP-DRV-SHELL-001 Rev 2)
- **Hub PCB Rev C — the cluster-controller tier this revision adopts:** `docs/np_hw_hub_001.md`
  (NP-HW-HUB-001 **Rev 5**) §3.1 (decision), §3.2 (**rationale NOT carried forward — see §3.2a**),
  §5 (three-tier I2C), §7.4 (interface contract + 24 V boost), §7.5 (synthesis, OI-HUB-C17),
  §8.1 (controller BOM), §8.3 (STM32G071 selection), §11 (OI-HUB-C07/C15/C17/C18/C19).
  Rev 2's TIA saturation analysis survives in its Appendix A §2 and is unchanged physics
- **Hex-tile electrical spec — the socket interface this revision reconciles against:**
  `docs/np_hw_hextile_001.md` (NP-HW-HEXTILE-001 **Rev 2**) **§7.1–7.2 (D-5, 16-position pinout —
  the counterpart to §5.1)**, D-3 (on-module driver, every type), D-4 (on-module TIA — resolved
  against, §3.3a), D-6 (24 V), D-7 (32-segment tree), §8.2.1 (18-cluster derivation),
  §8.2.2 (connector options), §8.4.1 (enable class split), §9.2 (concurrency ceiling),
  OI-HEXTILE-01/06/09/13/14
- **Bezel height:** `docs/np_therm_bezel_001.md` (NP-THERM-BEZEL-001 Rev 1) §4.5 — 1.0 mm, the only
  calculated value; the competing 2.5 mm is undrived (§4.1 note)
- **Inter-bowl thermal path:** `docs/np_therm_cfd_c2_001.md` (NP-THERM-CFD-C2-001 Rev 1) §7 —
  stagnant-air 0.231 m²K/W, the dominant outward term (§10.3, OI-SHELL2-11)
- **Cluster partition diagram:** `docs/diagrams/np_hextile_cluster_map.svg` — the 18-cluster
  midline-symmetric partition with socket ids and cluster boundaries
- **Superseded hub design (TIA topology and saturation analysis, still valid per socket):**
  `docs/np_hw_hub_001.md` (NP-HW-HUB-001 Rev 2, retained as Appendix A) §2, §3.1–3.3
- **Superseded module FPC (dual-PD architecture, InGaAs PD choice, on-module driver):**
  `docs/superseded/np_hw_fpc_001.md` (NP-HW-FPC-001 Rev 5) §5, §6
- **Optical resolution floor (why sub-module addressing buys little at depth):**
  `docs/np_opt_psf_001.md` (NP-OPT-PSF-001 Rev 1)
- **Firmware addressing and protocol wire format:**
  `firmware/hub_control/include/np_module_map.h`, `src/np_protocol.c`
- **CLAUDE.md:** §3 (modality stack), §4.1 (processor stack), §4.2 (safety architecture),
  §4.3 ([EMF](GLOSSARY.md#emf) shielding), §4.5 (power), §5.1 ([SHDR](GLOSSARY.md#shdr) classification of module UID)

---

## 14. Revision history

| Rev | Date | Author | Description |
|---|---|---|---|
| **5** | **2026-09-25** | NeurOne Systems Engineering + principal | **`SAFE_EN[n]` polarity conflict resolved; SH2-DRC-13 restated (GitHub #437).** `NP-RISK-004` §2.2 was adopted: `SAFE_EN[n]` stays active-high, and the safety MCU's active-low `PBM_CRANIAL_EN#` is inverted to the active-high `PBM_CRANIAL_PERMIT` (`NP-HW-HUB-001` HUB-REQ-C06). §6 annotated. SH2-DRC-13 now checks both nets, the receiver pull-downs and the AND. Its old wording named the Safety MCU as `SAFE_EN[n]`'s commander, contrary to HUB-REQ-C05. No BOM, network or socket change. *(Rev 4, 2026-08-18, is recorded in its banner only.)* |
| **3** | **2026-08-16** | NeurOne Mechanical + Hardware Engineering | **Editorial only — no design decision, count or figure changed.** Rev 2 had already adopted `NP-HW-HEXTILE-001` §8.2.2 in full (18 clusters, 20 provisioned connector positions, D-7's 32-segment tree), so this document was not the open half of **OI-HEXTILE-14**; `NP-HW-HUB-001` was, and closes it at its **Rev 5** (2026-08-16). **OI-SHELL2-09(ii) updated** to record that the §7.4 connector half is done, and to name the four further places the re-size reached that the item had not listed (HUB-001 §6.3, §5.2, §8.2/§8.5, HUB-DRC-C02) alongside what remains open there. **Two revision-label defects from `NP-CONV-001` Rev 3's letter → integer sweep are fixed:** (1) the **Hub PCB keeps its letter** per `NP-CONV-001` §4.2, but §7's subsections had been converted to *"What Rev 3 must provide"* while §7's own title read *"Hub PCB Rev C interface contract"* — and because this file separately cites `NP-HW-HUB-001` **Rev 3** as a document, "Rev 3" had two referents; §7.1/§7.2/§7.3 and the §2 topology diagram now say **Hub PCB Rev C** explicitly; (2) this document's **own** revision was still written `Rev B` in nine places after its header moved to integers (§5.3 conductor table, §5.4 rail table, §9.2 self-field row, §7.1 contract column, OI-SHELL2-03/04/09/13 and the head banner) — all now **Rev 2** — and peer citations carrying letters are given integer revisions (`NP-HW-HUB-001 Rev C` → **Rev 5**, `NP-HW-HEXTILE-001 Rev B` → **Rev 2**). **OI-HUB-C07 / `OI-HEXTILE-13` remains undecided** and §7.1a is still recorded as conditional, not adopted. Status remains DRAFT pending REG-1/ACT-1. |
| **2** | **2026-08-11** | NeurOne Mechanical + Hardware Engineering | **Five Rev 1 positions replaced, each stated with what it was and why it changed (banner at head of file).** (1) **Cluster carrier → cluster controller** — adds an STM32G071 UFQFPN32, PCA9548A, 16:1 PD current mux, one shared switched-gain TIA (DG2788A), 8:1 NTC mux + ADC, 24 V power gate (principal direction 2026-08-11; NP-HW-HUB-001 Rev 3 §3.1/§8.3 prevails). **HUB-001 §3.2's LED-drive justification is explicitly NOT carried forward** — HEXTILE D-3 fitted an on-module driver to every tile type and made it irreversible, and OI-HUB-C15 already directs its removal; the surviving justification is scanning/sequencing the retained TIA + PD mux + NTC mux + ADC (§3.2a). Records that this **effectively resolves OI-HUB-C17c against D-4** — the conservative side of C17c's ADC-drift worry (FAI-SM-06), with C17c's on-tile-dissipation half untouched and still open (§3.3a). (2) **N1 rail 12 V → 24 V** per OI-HUB-C17b / D-6; vault bus current ~2.9 A → **~1.46 A**, I²R quartered, N1 conductor sizing and gate part class re-rated, `VLED+` derating 1.0× → ~2×, §9.3 self-field figures halved; **OI-SHELL2-01 CLOSED**; boost siting noted as OI-HUB-C19 (Hub PCB, provisional). Finds the worst-case **cluster feed is the whole vault budget**, not 1/18 of it. (3) **12 clusters → 18** under CLUSTER-1 + SYM-1 + CONTIG-1, provably minimal; Rev 1's `8 branches × ≤2 = 16` I2C tree **cannot reach 18** and is replaced by D-7's 32-segment tree; connector positions **16 → 20**, tails 12 → 18, interface pins 144 → 216 (OI-HEXTILE-14, §8.2.2 option 1 + 3). §7.1a records option 4 — broadcast cranial enable → 11-conductor tail and a multi-drop trunk — as **conditional on OI-HUB-C07, not decided**. (4) **Bezel 1.0 mm** where it binds (principal direction; NP-THERM-BEZEL-001 §4.5 is the only calculated value). (5) **Socket contact budget reconciled against NP-HW-HEXTILE-001 §7.1–7.2 (D-5) and CLOSED at 19**: `SEAT#` adopted from D-5 (a partially-seated tile answering I2C while `PD1_K` sits at elevated resistance produces a silent dose under-read), `SYNC` retained (REQ-EMI-03 needs a deterministic phase reference; OI-HUB-C05 is its consumer), `DGND` retained (REQ-EMI-07 requires `PGND` to be LED return *only* for §9.3's broadside pair to cancel), 2 reserved dropped, N3 retained → 17; then **`VLED+`/`PGND` = 3+3 by principal decision 2026-08-11** under the stated rule *loss of any one contact must still leave ≥2× derating* (2 leaves the survivor at exactly the rating, into the fretting→resistance→heating runaway SH2-DRC-09 bounds; 4 spends eight contacts against RISK-22) → **19**. Rev 1's 18, D-5's 16 and **HUB-001 §7.5.2's 14–15 (voided — conditional on D-4 deleting N3)** all superseded. New **REQ-SKT-01**: the array is **two staggered rows** (a 19-contact single row spans 38 mm and is not viable at 2.00 mm pitch on a 40 mm hex) — binding, not advisory. Despite two more contacts the 6-tile plate load (34.2–57.0 N) lands *below* Rev 1's 7-tile figure, because the 18-cluster partition caps a plate at 6. **`NP-HW-HEXTILE-001` §7.1–7.2 must be co-revised (OI-SHELL2-09(i) — blocks socket tooling).** New **OI-SHELL2-11** — inter-bowl thermal load from 18 active boards into NP-THERM-CFD-C2-001 §7's stagnant air (0.231 m²K/W, ~59 % of the outward path). BOM restated $125–216 → **$175–225**. DRC grows 28 → 33 items (adds SH2-DRC-02a/02b/05a/10a/10b); 11 open items (1 closed, 5 re-scoped, 1 new). Status remains DRAFT pending REG-1/ACT-1. |
| 1 | 2026-07-29 | NeurOne Mechanical + Hardware Engineering | Initial release. Replaces the retired 5-slot FPC routing architecture of NP-DRV-SHELL-001 Rev 2 with a cluster-carrier interconnect for the ~80-socket hex lattice. Five-network split (N1–N5); cluster as electrical aggregation boundary; two-level I2C tree reaching exactly `NP_HEXMAP_MAX_SOCKETS = 128`; TIA/AFE relocated from Hub PCB to cluster carriers; per-cluster hardware safety enable; Hub PCB Rev C interface contract (12 connectors × 12 pins, 16 positions provisioned); zero dynamic-flex paths; ≥15 mm EEG separation shown unachievable and replaced by four mechanisms retaining the <5 µVpp threshold; 28-item design review checklist; 10 open items. Status DRAFT pending REG-1/ACT-1. |
| 6 | 2026-12-01 | NeurOne Systems Engineering | **The operating modes are called by name (Connected, Programming, Autonomous, Download), not numbered 1 to 4 (the user, 2026-11-30 and 2026-12-01). No other change.** |
| 7 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 8 | 2026-12-09 | NeurOne Systems Engineering | **New §6.1 REQ-SKT-02 (the principal, NP-TOOL-SHELL-002 OI-TSHELL2-10): each cluster's 24 V load switch, and the tES record/stim selector, conduct only when every socket position reads SEAT# asserted, formed in hardware in series with PBM_CRANIAL_PERMIT and SAFE_EN[n]; unpopulated positions tied asserted; the blanking plug asserts SEAT# through 1 kΩ like a tile. §11: SH2-DRC-29 verifies it. §12: OI-SHELL2-15 raised to build it (gate part and placement, SEAT# routing to the cluster MCU, debounce, the plug's conductive element).** |
| 9 | 2026-12-09 | NeurOne Systems Engineering | **New §6.2 (the principal, OI-SHELL2-15): REQ-SKT-03 the gate (SEAT# pull-ups to a derived bound, 8-input NOR, 3-input AND with PBM_CRANIAL_PERMIT and SAFE_EN[n]); REQ-SKT-04 the asymmetric filter (no added delay on the open edge, hold-off on restore); REQ-SKT-05 the power-up self-test (diode-coupled test drive that can only remove power, read-back, hub withholds SAFE_EN[n] on failure, per-cluster report); the plug's overmoulded PCB insert. §3.2: two rows added. §11: SH2-DRC-30, SH2-DRC-31. §12: OI-SHELL2-15 narrowed.** |
| 10 | 2026-12-11 | NeurOne Systems Engineering | **§11 SH2-DRC-02b: the pass condition requires a global power governor denominated in watts against the negotiated PD contract, never in a tile count, as `NP-HW-HEXTILE-001` `OI-HEXTILE-09` scoped it at its Rev 7; it read "global governor present", with no unit.** |
| 11 | 2026-12-11 | NeurOne Systems Engineering | **§5.1.4: 20 contacts (P-6, OI-MMSOCK-12), contact 16 ELEC_REC under the shared ELEC_SHLD. §3.5: the electrode mux takes two inputs per socket, up to 16, and ELEC_REC has no tES path. §3.2, §5.1.5, §5.1.6 (36.0–60.0 N per 6-tile plate), REQ-SKT-01, ALT-SKT-D, SH2-DRC-05a and OI-SHELL2-03 follow; §10.1 marked as priced at 19 and not re-priced. Pad position and clamp force open.** |
| 12 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 13 | 2026-12-09 | NeurOne Systems Engineering | **§3.2: socket contacts in three free heights. §5.1.6a: NP-HW-HEXTILE-001 §7.3 orders mating by pin height, not pad length. §6.2: the blanking plug inherits the last-to-mate order from the socket's pin heights. §11: SH2-DRC-05a also checks each pin's free height against §7.3's bound (NP-HW-HEXTILE-001 OI-HEXTILE-28).** |
| 14 | 2026-12-26 | NeurOne Systems Engineering + principal | **OI-HUB-C25 decided (the principal): §5.2 gains conductor 13, PBM_CRANIAL_PERMIT; §3, §4.3, §5.3, §7.1, §7.3 and SH2-DRC-13 follow (13 pins per tail, 234 populated, 260 at 20 positions). SAFE_EN[n]'s source is corrected to the hub (HUB-REQ-C05). §7.1a: the 12 to 11 reduction is closed, not taken. Not re-costed.** |
| 15 | 2026-12-28 | NeurOne Systems Engineering | **§12: OI-SHELL2-16 raised. The documents bond the outer shield both to the EEG DRL output and to system ground, which are different nets. No requirement or figure changed.** |
| 16 | 2027-01-01 | NeurOne Hardware Engineering | **A note at the top, §1.1, §5.1.6: the mechanical basis is replaced by a flat 45 mm module and 31 sockets, and the array datum is a plane (decision log, 2026-12-30). `REQ-SKT-01`, `SH2-DRC-08` and the safety enables stand as written.** |
