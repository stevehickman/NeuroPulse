# Mechanical part candidates: T1 helmet and hub

**Status:** Candidates only. Nothing here is selected, approved or ordered.

**Date:** 2026-12-26

**Scope:** 49 mechanical slots and 169 rows for T1 (Home), three of which record that no part was found, with notes where T2 (Pro) needs room.

**Machine-readable copy:** [mechanical-candidates.csv](mechanical-candidates.csv), same rows and all columns.

**Basis since 2026-12-26:** one shell with a socket frame inside, 34 sockets, 20 tiles as standard ([structure.md](../structure/structure.md)). **Superseded, kept for the two-bowl fallback only:** K-BOSS (§5); S-CLAMP, S-LEVER, S-EJECT, S-LATCH and S-SENSE (§8); E-BEAD and E-FING (§12). In the tables "inner bowl" now means the socket frame, "outer bowl" the shell, and "hub" the head board or the off-head unit. The CSV file has the new names. §19 lists the parts the new shell added.

**Requirements from:** the review notes in [../review/](../review/), [../interfaces/electrical.md](../interfaces/electrical.md), [../interfaces/radial-stack.md](../interfaces/radial-stack.md), and the controlled documents each row names.

## 1. How to read this

- **26 rows were read on the maker's own page or data sheet** (opened "yes"), all from Mill-Max, Harwin, NeoGraf, Global Graphene Group, g.tec and Brain Products. Every other figure comes from a search summary, apart from those marked as read in another project note. Confirm those on the maker's page before using them.
- **"Search result only"** marks those rows. A dash means there was nothing to open.
- **A bare site address** is the maker's own site, given as the place to look. The figure was not read there.
- **Verdicts:** GOOD on reported figures means the reported figures meet the requirements that have numbers, and it still needs its page opened. GOOD on read figures means its page was opened. POSSIBLE has a stated gap. LEAD cannot be judged yet. FAILS gives the reason. NONE means no part was found.
- **"General knowledge"** marks a statement that was not read in a source here. **"Calculated"** and **"inference"** mark our own arithmetic.
- "GOOD" does not mean it works. Nothing has been built or measured.
- Biocompatibility status is the maker's claim for a raw material, never for a finished part.
- No cost figures are recorded here.
- Section 2 has the answers that matter most. Sections 4 to 16 hold the tables.

## 2. Main answers

### 2.1 Tile socket contact

**No contact read meets the whole requirement (`OI-SHELL2-12`).** Mill-Max pages and datasheets were opened. Harwin's product pages were too, but not its datasheets.

- **Now chosen in [structure.json](../structure/structure.json):** the 0921-1 pin with spring 72, one contact height, three rows at 2.54 mm. With a 1.0 mm spacer under the pins, travel is 0.81 mm nominal and 0.31 at worst (0.306 exactly), against 0.30 wanted. The seat contact, 19, has its pad set back 0.30 mm.
- **±0.4 mm (tile seated on its back), one contact height:** the Mill-Max low-force spring 72 works, at 0.27-0.61 N. In the 0921-1 or 0926-1 pin it also fits the wall, if the pads move from 2.00 to about 2.54 mm pitch.
- **±0.4 mm, three heights (1.7 mm):** only the 2.29 mm pins have the stroke. Force then runs from about 0.2 to 1.0 N, and the pin stands 7.67 mm tall.
- **±0.8 mm (tile seated at its front), one height (1.6 mm):** the same pin, with the same force problem.
- **±0.8 mm, three heights (2.5 mm):** only the 3 mm pin, at about 0.4-1.6 N and 9.63 mm tall. Not workable here.
- **What must give:** the 0.3-0.5 N band. Mill-Max holds force only to ±20 g (±0.20 N), so the spread from pin to pin is twice the width of the band before any travel is spent.
- **Recommendation:** seat tiles on their backs, use one contact height and find mating order another way, open the pitch, and restate force as a minimum per contact and a maximum per tile.
- **Wipe:** no maker states one. Mill-Max says to load these pins straight and avoid side loads, so 0.3 mm of wipe cannot be asked of them.

### 2.2 Heat spreader film

**Yes, films that meet the heat target exist (`OI-SINK-11`). No maker gives an upper electrical figure, so the 250 S bound is not yet shown.** The 100 µm PGS sheet gives 0.070 W/K; the film must give about 0.149, or 0.20 to hold six tiles in a 30 °C room.

- One 280 µm sheet of NeoGraf NeoNxGen gives up to 0.28 W/K.
- Three 70 µm sheets of Global Graphene Group AT1100-70 give 0.25 W/K; two give 0.17.
- AT1500-70 and -90 are 2018 data sheets, and the maker's present page no longer lists them.
- **250 S is an assumption in the analysis, not a pass line.** The same section of the thermal document allows 603 S for the main shielding share up to 300 Hz. Two or three 70 µm sheets stay under 603 S even as perfect graphite; one 280 µm sheet could reach 700 S, so it needs a measurement.
- Bend radius: 4 mm for NeoNxGen, 1 mm for AT1100-70. Both are single bends, not a dome.

### 2.3 EEG electrode

**No electrode found is about 4 mm tall, works through hair, and needs little or no gel.**

- Thin ones exist, and their pages were read: g.LADYbird is 3 mm (passive or active) and the Multitrode is 3.8 mm. All need gel, and passive g.LADYbird needs abrasive gel too. g.LADYbird is sold as reusable.
- Dry ones for hair are 5 to 9 mm tall. The one gel-free sponge electrode read is about 16 mm.
- The nearest answer is a 3 mm sintered ring with a small solid-gel or saline sponge insert at the seven haired sites, and a flat dry electrode at Fp1 and Fp2. It would have to be made and tested on hair. See section 13.

### 2.4 Slots with no candidate rated GOOD

| Slot | What is missing |
|---|---|
| K-SKT | A decision on tile seat, contact heights, force band and pitch |
| K-NET | A 16-way connector with no nickel and a stated insulation value |
| S-LEVER, S-CLAMP | A design. No stock lever or plunger fits a 3 to 4 mm station |
| S-LATCH, S-DIAL | Cycle life and materials. The dial's 0.5 mm click and 50,000 cycles are unconfirmed |
| M-SHADE | Pull at a 0.5 mm gap, and a distance to the fluxgates |
| G-WIN, G-SLEEVE | Light passed at our wavelengths |
| H-OUT, H-RIM, H-TRIM | A flammability class for the outer bowl; a plastic that is both skin-safe and V-0 |
| T-FILM, T-PAD, T-POST | Measured samples, repeated-mating data, and a post that separates |
| E-L3 | **A seller.** No palladium-coated fabric was found |
| E-L2 | A formed one-piece bowl. Stock foil is too narrow |
| N-ELEC, N-RES, N-STRUT | See section 2.3; a nickel-free resistor; a mesh in the named material |
| R-BOARD, R-TILE | Largest board size, and a maker who bonds boards into a shell |

M-SEAT, S-EJECT, S-SENSE, G-FOAM, K-TAIL, T-L4, E-L5, E-BEAD, E-FING, N-GUARD, F-FAN, F-CABLE, F-RELIEF and R-TAIL also have no GOOD row. They look ordinary to source once a number is set or a page is read.

## 3. Problems found in the documents

These need a change or a decision in the owning document. Nothing was changed there.

1. The socket contact's travel, force band and wall thickness cannot be met together by any part found (`OI-SHELL2-12`, `OI-HEXTILE-28`).
2. No distance is set between magnets and fluxgates. Twelve goggle magnets, on shades that come off, can swamp the fluxgates' own offset at 100 mm.
3. The mu-metal layer is one unbroken piece that may not be annealed after forming. Stock foil is at most 305 mm wide, and makers advise annealing after severe forming (`OI-THCOOL-06`).
4. The 35 heat posts must cross that same unbroken layer (`OI-SINK-12`).
5. A plain 1 kΩ chip resistor normally has a nickel layer, so the resistor asked for by `REQ-NET-05` could break `REQ-NET-04` (general knowledge; check with the maker).
6. Skin-safe plastic grades and V-0 grades are usually different materials. Documents that ask one part for both should name the wall thickness.
7. The goggle rim asks PA12 for a glass transition of 90 °C or more. Plain PA12 is well below that (general knowledge). Heat deflection may be what was meant.
8. Numbers that are stated nowhere, and that stop a choice: breakaway force, accessory connector cycles, clamp and latch cycles, outer bowl flammability class, cleaning agents, head-mass limit, fan airflow and noise, and cable pull and bend figures.

## 4. Tile socket contacts

Force changes along a spring's travel. The figures below are calculated on a straight line between the two force points in Mill-Max's August 2026 spring guide (start and mid-stroke). Each maker's figure at mid-stroke carries ±20 g (±0.20 N), which is not included.

| Spring | Full stroke, mm | Force at start and mid | Travel inside 0.3-0.5 N | Listed for pitch |
|---|---|---|---|---|
| 72, low force | 1.40 | 15 g, 45 g | 0.48 mm | 2.54 mm |
| 71, in the 838 block | 1.40 | 5 g, 60 g | 0.26 mm | 1.27 mm |
| 77, in 0914 and 0937 | 2.29 | 5 g, 60 g | 0.42 mm | 2.54 mm |
| 89, in 0919 | 3.00 | 25 g, 100 g | 0.41 mm | 2.54 mm |

Two softer 2.29 mm springs exist (62 and 63, 55 g at mid-stroke), but they are listed for 4 mm pitch. The next table centres each range on mid-stroke.

| Assumption (radial-stack.md §5) | Range to cover | Contact that covers it | Force over the range |
|---|---|---|---|
| ±0.4 mm, one height | 0.8 mm | Spring 72 | 0.27-0.61 N |
| ±0.4 mm, one height | 0.8 mm | Spring 77 | 0.40-0.78 N |
| ±0.4 mm, three heights | 1.7 mm | Spring 77 | 0.19-0.99 N |
| ±0.8 mm, one height | 1.6 mm | Spring 77 | 0.21-0.96 N |
| ±0.8 mm, three heights | 2.5 mm | Spring 89 | 0.37-1.59 N |

With spring 72 at mid-stroke, 20 contacts press at 8.8 N per tile and 53 N per 6-tile plate, inside the 36-60 N the shell document expects. At the tight end of the range it is 73 N.

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| K-SKT | Tile socket, inner bowl | Spring contact, 20 per tile, 35 tiles | Compression on flat gold pads; two staggered rows at 2.00 mm; 0.3-0.5 N each; wipe at least 0.3 mm; at least 1,000 cycles (another document says 500); 50 mΩ or less; 1.0 A continuous, with 0.35 A per 24 V contact and 0.52 A if one is lost; hard gold on both sides. Three free heights for mating order. Blind mate ±0.4 mm sideways, ±0.5 mm in height. About 1.7 mm of travel if the tile seats on its back, 2.5 mm otherwise. Socket wall and flex are 2.0-2.5 mm thick. (Note B §3; interfaces/electrical.md §1; interfaces/radial-stack.md §2, §5) | `OI-SHELL2-12`, `OI-HEXTILE-28`, `OI-HEXTILE-11`, `OI-SHELL2-14` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| K-SKT | 0914-0-15-20-77-14-11-0 long-stroke pin (spring 77) | Mill-Max | Through-hole; 7.67 mm above the board, 2.92 mm tail, 1.83 mm flange. Taller versions in 0.76 mm steps | Full stroke 2.29 ±0.13 mm, rated travel 1.14 mm. 5 g at the start, 60 ±20 g (0.59 ±0.20 N) at 1.14 mm. 20 mΩ maximum; 7 A, 5.6 A derated, in free air (the older catalog says 2 A continuous); up to 1,000,000 cycles at mid-stroke. Beryllium copper spring; 0.51 µm gold over nickel. No wipe figure | Active, no scheduled obsolescence | <https://www.mill-max.com/products/datasheet/0914-0-15-20-77-14-11-0> | yes | POSSIBLE. Works at ±0.4 mm with three heights and at ±0.8 mm with one height, but only if the force band widens to about 0.2-1.0 N. Stands far taller than the wall. Its spring is listed for 2.54 mm pitch |
| K-SKT | 0937-0-15-20-77-14-11-0 long-stroke pin | Mill-Max | Surface mount, 11.05 mm high, 1.83 mm flange | Same spring and travel as 0914; 100,000 to 1,000,000 cycles | Active, no scheduled obsolescence | <https://www.mill-max.com/products/datasheet/0937-0-15-20-77-14-11-0> | yes | FAILS on height |
| K-SKT | 0919-0-15-20-89-14-11-0, 3 mm stroke | Mill-Max | Surface mount, 9.63 mm high, 1.50 mm body | Full stroke 3.00 ±0.13 mm, rated travel 1.50 mm. 25 g at the start, 100 ±20 g (0.98 N) at 1.50 mm. 20 mΩ maximum; 8.8 A derated in free air; 100,000 to 1,000,000 cycles. Stainless steel spring | Active, no scheduled obsolescence | <https://www.mill-max.com/products/datasheet/0919-0-15-20-89-14-11-0> | yes | FAILS on force and height, but it is the only pin read with enough stroke for ±0.8 mm and three heights (2.5 mm). It would press at about 0.4-1.6 N |
| K-SKT | 838-22-0XX-30-002101 low-profile double row | Mill-Max | Surface-mount block, 4 to 20 positions, two rows, 2.007 mm pitch, 5.00 mm free height | Full stroke 1.40 mm, working travel 0.70 mm; 5 g at the start, 60 ±20 g (0.59 N) at 0.70 mm; 30 mΩ maximum; 8 A, 6.4 A derated, per pin in free air; 100,000 cycles minimum; 0.51 µm gold; nylon 4/6 body | Active; introduced September 2025 | <https://www.mill-max.com/products/new/introducing-low-profile-2-mm-pitch-spring-loaded-connectors> | yes | POSSIBLE. The only stock 20-position part read at the right pitch. Covers ±0.4 mm with one height only, at about 0.3-0.8 N. Rows are not staggered; too tall for the wall |
| K-SKT | 0906-4-15-20-72-14-11-0 (low-force spring 72) | Mill-Max | Through-hole; 5.99 mm above the board, 1.75 mm tail, 1.83 mm flange. Other heights exist | Full stroke 1.40 ±0.13 mm, rated travel 0.70 mm. 15 g at the start, 45 ±20 g (0.44 ±0.20 N) at 0.70 mm. 40 mΩ maximum; 4.8 A derated in free air; 100,000 to 1,000,000 cycles. Beryllium copper spring. The 2021 catalog gave 35 g for this spring; the 2026 sheet and guide give 45 g | Active, no scheduled obsolescence | <https://www.mill-max.com/products/datasheet/0906-4-15-20-72-14-11-0> | yes | POSSIBLE, and the best on force. At ±0.4 mm with one contact height it runs at 0.27-0.61 N by nominal figures. Too short for three heights or for ±0.8 mm. Its spring is listed for 2.54 mm pitch |
| K-SKT | 0921-1 and 0926-1 low-profile pins, spring 72 | Mill-Max | The body hangs through a hole in the board. 0921-1: 2.16 mm above, about 3.05 mm below, 1.98 mm flange, 1.78 mm hole. 0926-1: 3.18 mm above, about 2.03 mm below, 2.16 mm flange, 1.88 mm hole | Same spring, stroke, force, resistance and current as 0906 above; up to 1,000,000 cycles | Active, no scheduled obsolescence | <https://www.mill-max.com/products/datasheet/0921-1-15-20-72-14-11-0> | yes | POSSIBLE, and the only parts read that put 1.40 mm of stroke into a 2.0-2.5 mm wall. Gap: the flanges fill or exceed the 2.00 mm pitch, so the pad field must open to about 2.54 mm |
| K-SKT | P70-6000045R | Harwin | Surface mount with peg, 2.8 mm free, 2.1 mm working height, 1.5 mm diameter | 0.7 mm from free to working height; 1 A; brass, gold finish. Force of 0.39 N ±0.09 is still from a search result only. Harwin's datasheet host (content.harwin.com) is blocked, so force, full travel and life were not read | not seen | <https://www.harwin.com/products/P70-6000045R> | yes (product page; datasheet blocked) | POSSIBLE. Right size for the wall. Working travel is 0.7 mm and full travel is not known, so it cannot be shown to cover even ±0.4 mm. The page says 1 A, not the 2 A reported before |
| K-SKT | P70-1100045R and P70-2300045R | Harwin | Surface mount; 6.3 mm free and 5.0 mm working; 6.2 mm free and 4.9 mm working (with peg) | 1.3 mm from free to working height, the longest of eight P70 parts read (the others are 0.5 to 1.1 mm); 2 A; -40 to 85 °C. Harwin's datasheet host (content.harwin.com) is blocked, so force, full travel and life were not read | not seen | <https://www.harwin.com/products/P70-1100045R> | yes (product page; datasheet blocked) | LEAD. Enough travel for ±0.4 mm with one height if the force fits; get datasheet C056XX. As tall as the Mill-Max pins |
| K-SKT | CPG-03-SMT-TR | Same Sky | Surface mount, 2.5 mm working height | Full stroke 1.1 mm, 0.8 mm at mid-point. Force and life not seen. Gold reduced to 10 µin (0.25 µm) minimum in 2026 | Revised 2026 (search result only) | <https://www.sameskydevices.com/product/interconnect/connectors/pogo-pins/cpg-03-smt-tr> | no (search result only) | LEAD. Gold is far below the 0.5 or 0.8 µm asked for |
| K-SKT | P08797PH1 | CCP Contact Probes | 2.9 mm pin, 2.5 mm working height | 45 g ±20 % (0.44 N); 2 A; 10,000 cycles; 0.4 mm of travel from the two heights | not seen | <https://www.ccpcontactprobes.com/en/product/durable-low-profile-29-mm-pogo-pin-25-mm-working-height-p08797ph1> | no (search result only) | FAILS on travel |
| K-SKT | Low-force spring fingers, specification 108-115061 | TE Connectivity | Surface-mount cantilever finger; the wider range runs from 0.8 to 7 mm high | 0.2 N minimum at the top of the working range, about 1 N maximum at the bottom; 50 mΩ maximum; tested to 5,000 and 10,000 cycles; protected side walls | not seen | <https://www.te.com/content/dam/te-com/documents/consumer-devices/global/spring-finger-white-paper.pdf> | no (search result only) | POSSIBLE. A cantilever slides on the pad as it bends, so this type is the likelier route to the 0.3 mm wipe. No wipe figure, pitch fit or 1 A rating seen; one example part is rated 0.5 A |
| K-SKT | S7101-42R spring contact | Harwin | C-shaped clip, 3.5 mm free, 3.0 mm working, 2.5 mm minimum | 0.5 mm of travel to working height, 1.0 mm at most; 3 A; gold contact, tin tail. Force of 1.20 N is from a search result only | not seen | <https://www.harwin.com/products/S7101-42R> | yes (product page; datasheet blocked) | FAILS on travel; the reported force is also over twice the limit |
| K-SKT | SEI and SIB one-piece interfaces | Samtec | Pitch 2.54 mm; SIB 3.8 mm body | SEI 50 g (0.49 N), 100 cycles minimum, 0.46 mm travel. SIB 30 g minimum, about 1 mm travel, cycles not seen | not seen | <https://suddendocs.samtec.com/productspecs/sib.pdf> | no (search result only) | FAILS on pitch; SEI also fails on cycles |
| K-SKT | 78864 battery compression contacts | Molex | 1.6 mm pitch, 1.20 mm working height | 30 mΩ; 30 mating cycles; 0.10 µm gold | not seen | <https://www.molex.com> | no (search result only) | FAILS on cycles and gold |
| K-SKT | Custom spring-probe interposer | Smiths Interconnect | Built to the customer's pitch and board spacing; probes at 1.27 mm staggered are listed | 20,000 to 300,000 cycles by design; blind mate; non-magnetic probes offered for scanner use at over 60,000 cycles | not seen | <https://www.smithsinterconnect.com/Products/Connectors/Contact-Technologies/Spring-Probe> | no (search result only) | POSSIBLE. The route if no stock part meets travel, height and mating order together |

**What this means**

- **No stock part meets every line of the requirement.** The requirement asks a contact for 1.7 mm of travel, a 0.3-0.5 N band and a home in a 2.0-2.5 mm wall. Contacts with that travel stand 7.7 to 11 mm tall.
- **The way out is a design change.** Seat the tile on its back, use one contact height, and hang a low-profile pin through the wall into the 3.5 mm clamp station. Three rows at 2.54 mm pitch would keep 20 contacts within the 20 mm span (calculated, 7 + 7 + 6). Check the clamp plunger for room.
- **Mating order must then come from elsewhere:** for example, a switched supply that waits for `SEAT#`. That is a safety question for the owner of `OI-HEXTILE-28`.
- **Wipe is the least supported line.** Mill-Max says side loading of these pins should be avoided, and points sliding contacts to its ball-tipped type, which is listed for 4 mm pitch. No page gave a wipe distance. Either the 0.3 mm goes, or a finger contact is used.
- **Pins between full and half stroke wear faster.** Mill-Max bases life and resistance on mid-stroke, and warns that working near full compression shortens life.
- **Pitch matters.** Flanges of 1.83 mm leave 0.17 mm between neighbours at 2.00 mm pitch.
- **Nickel and steel.** Catalogue pins have gold over nickel, and some have stainless springs. The socket has no no-nickel rule, but 700 contacts sit beside the fluxgates. Ask for beryllium copper springs and a permeability figure.

## 5. Rear boss connector

**Superseded 2026-12-26:** one shell has no blind connector. The 68 conductors run in a flex that nobody opens, which needs a flex connector at the head board (§19).

One aperture at the back carries everything between the hub and the shell. The count is 68 contacts, itemised in [safety-circuits.md](../interfaces/safety-circuits.md) §11. It was 58 before each board got its own over-temperature line (eight positions) and the latch loop was added (two). It is 112 if eight tails of 14 pass straight through.

**How many matings.** Owners swap modules when they change protocol, and may open the bowls to do it (principal, 2026-12-23, `OI-SVC-15`). No document gives a rate or a service life, so this table is arithmetic on assumed use over five years.

| Assumed use | Matings in 5 years | Days or weeks until 100 matings |
|---|---|---|
| Once a week | 260 | 100 weeks |
| Once a day | 1,825 | 100 days |
| Twice a day | 3,650 | 50 days |

**Working target: 5,000 matings** (twice a day for five years, with about a third to spare). It is an assumption that needs an owner.

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| K-BOSS | Posterior boss, between bowls | Blind-mate connector | 68 contacts, for eight tail positions and the latch loop; 14 conductors per tail, so 112 if eight tails pass straight through. Owners open the bowls to swap modules, so plan for 5,000 matings (assumed, see §5). Four groups with separate returns: power, digital and safety, digital EEG, coils and fluxgates. Four 24 V contacts at up to 0.92 A each with one lost. Tolerance ±0.4 mm sideways, ±0.5 mm in depth. Mates as the bowls close. Depth as small as possible. Low nickel near the fluxgates. (Note D §4.4; interfaces/electrical.md §2, §3) | `OI-SHELL2-02`, `OI-THCOOL-06`, `OI-SVC-15` |
| K-TAIL | Controller board tail end | Tail connector, 14 conductors | 14 ways; `VLED+` about 0.73 A per contact; flex loop 25 mm² or less; no bend within 5 mm of the boss. One per tail, eight positions. (interfaces/electrical.md §2.1) | `OI-SHELL2-02` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| K-BOSS | FX23, 0.5 mm pitch, floating | Hirose | 20 to 120 signal contacts in steps of 20, plus 4 power; stacking height 8 to 30 mm | Float ±0.6 mm in both directions; 3 A per power contact, 0.5 A per signal; signal 70 mΩ, power 30 mΩ maximum; 100 mating cycles | not seen | <https://www.hirose.com/en/product/series/FX23> | no (site refused; search result only) | FAILS on cycles if it parts with the bowls: 100 matings is 100 days at one opening a day. Suits a joint that only service opens |
| K-BOSS | Spring-probe block against gold pads | Smiths Interconnect | Custom block at 1.27 mm or wider, staggered rows possible | Takes up sideways, depth, rotation and tilt error; 20,000 to 300,000 cycles; one probe style listed at 9 A and 48 g | not seen | <https://www.smithsinterconnect.com/Products/Connectors/Contact-Technologies/Spring-Probe> | no (search result only) | POSSIBLE and the best fit on tolerance and cycles. 104 probes at 48 g press with about 49 N (calculated), which latches PL and PR must hold |
| K-BOSS | 838-22-0XX-30-002101 blocks, 4 to 20 positions each, against gold pads | Mill-Max | Surface mount, two rows, 2.007 mm pitch, 5.00 mm free and 4.30 mm at working travel. A 20-way block is about 20 mm long (calculated) | 100,000 cycles minimum; 6.4 A derated per pin in free air; 30 mΩ maximum; full stroke 1.40 mm. At ±0.5 mm of depth: 0.20-0.97 N per pin (calculated). 78 fitted pins press at 46 N at working travel, 76 N at worst | Active; introduced September 2025 | <https://www.mill-max.com/products/new/introducing-low-profile-2-mm-pitch-spring-loaded-connectors> | yes | GOOD on read figures, and the recommended type. At least 20 times the 5,000 matings. Fits the 6 mm gap. One block per group keeps returns apart. Needs its own depth datum: the bowls' worst case of ±1.58 mm is more than its stroke |
| K-BOSS | 827-22-0XX-10-001101 blocks, long stroke | Mill-Max | Through-hole, two rows, 2.54 mm pitch, 64 positions read; 7.67 mm high plus 2.92 mm tail | Full stroke 2.29 mm; up to 1,000,000 cycles; 20 mΩ maximum; 5.6 A derated in free air for its pin. At ±0.5 mm of depth: 0.35-0.82 N per pin; 68 pins press at 40 N at mid-stroke, 56 N at worst (calculated) | Active | <https://www.mill-max.com/products/datasheet/827-22-064-10-001101> | yes | POSSIBLE. Steadier force and more depth tolerance, but taller than the 6 mm gap, so only where the boss is recessed |
| K-BOSS | FX20, 0.5 mm pitch, floating | Hirose | 20 to 140 contacts | Float ±0.6 mm or more. No power contacts seen | not seen | <https://www.hirose.com/en/product/series/FX20> | no (site refused; search result only) | POSSIBLE only for a joint that service opens. No cycle figure seen. No high-cycle floating Hirose part was found |
| K-BOSS | DF40GT, 0.4 mm pitch | Hirose | Small board-to-board part, 1.5 mm class | Up to 3,000 matings, stated for production-test use and without its friction lock. No float seen | not seen | <https://www.hirose.com/eu/additional/pressreleases/df40gt_eu_en/> | no (site refused; search result only) | FAILS as a blind mate the owner makes. Listed because it is the highest Hirose cycle figure found |
| K-BOSS | AX01, 0.635 mm pitch, floating | JAE | 100 positions, 30 mm stacking height at first release | Float ±0.5 mm | not seen | <https://www.jae.com> | no (search result only) | FAILS on height for a shallow boss |
| K-BOSS | Gecko-MT mixed layout | Harwin | 1.25 mm pitch; 2 A signal and 10 A power contacts in one body; screw locks | 1,000 mating cycles and 2.8 A per single contact on Harwin's Gecko page; beryllium copper contacts; -65 to 150 °C. The 10 A power figure is from a search result only | not seen | <https://www.harwin.com/hri-range/gecko> | yes (range page) | FAILS as a blind mate, and 1,000 cycles is under the 5,000 asked. Possible for a fixed joint inside the hub |
| K-BOSS | P70 single pins set in a custom block | Harwin | Single surface-mount pins, 2.4 to 7.3 mm free height | 0.5 to 1.3 mm to working height; 1 or 2 A. No stock multi-way block found. Harwin's datasheet host (content.harwin.com) is blocked, so force, full travel and life were not read | not seen | <https://www.harwin.com/products/P70-1100045R> | yes (product page; datasheet blocked) | LEAD. A second source for the contact, once cycles and force are read |
| K-BOSS | Han-Modular and Scorpion-class modular connectors | HARTING, Positronic | Panel-size frames with guide pins | Float ±2 mm on the docking frame | not seen | <https://www.harting.com> | no (search result only) | FAILS on size |
| K-TAIL | FX23 or similar mezzanine per tail, or tail pads pressed on the probe block | Hirose; Smiths Interconnect | 20 positions per tail, or gold pads on the flex | As above | not seen | <https://www.hirose.com/en/product/series/FX23> | no (search result only) | POSSIBLE. Tail pads that form the boss target themselves remove one connector per tail, but tie boss service to board service |
| K-TAIL | 0.5 mm or 1.0 mm pitch flex connector, 14 to 20 ways | Molex, Hirose, others | Low-height locking part | Not searched in detail. Typical signal contacts are rated about 0.5 A, so `VLED+` at 0.73 A per contact needs doubling or a wider pitch (general knowledge, not read) | not seen | <https://www.molex.com> | no (search result only) | LEAD |

**What this means**

- **Owners open the bowls, so a 100-cycle connector is ruled out** if the boss parts with them. Spring pins against gold pads are the type that meets the target.
- **Recommended: five Mill-Max 838 blocks in four groups:** 16 for power, 20 + 20 for digital and safety, 16 for EEG, 6 for coils. That is 78 pins for 68 signals, from the stock sizes read (4, 6, 8, 10, 16 and 20).
- **The latches must hold 46 N at working travel and 76 N at worst** for 78 pins (calculated), and an owner must be able to close against it.
- **Pads wear too.** Mill-Max rates the pin, not our pad. Test the pad plating for the same 5,000 matings, with skin oil and dust.
- **Hirose suits the inside of a joint that only service opens.** Its site refused every request, so its figures remain search results.
- **Four physical blocks, not one,** make the separate returns visible on a drawing and let the coil and fluxgate block use low-nickel contacts.

## 6. Accessory connectors

Every accessory shares three needs: no live metal a finger can touch, a plug that pulls free under a snag, and a presence signal that a wearer cannot produce. The last column of this proposal is what stops a stimulation plug from entering any other socket. It is a proposal, not a decision (`OI-MMSOCK-11` and the port items below stay open).

| Accessory | Contacts to plan for | Family proposed | Cannot cross-plug because |
|---|---|---|---|
| Stimulation pads | 6: `STIM_A`, `STIM_B`, shield, `STIM_ID`, two presence | Stimulation family, size 1 | Different shell size from every non-stimulation port |
| Ear clip | 10 to 12 | Stimulation family, size 2, own key | Same family, larger size and own key; not the pads' size |
| Nasal probe | 14 to 16 | Non-stimulation family, key A | Different family |
| Audio cup, each side | 8 to 10 | Non-stimulation family, key B | Different family and key |
| Goggles | 8 to 12 with drivers in the goggle; over 30 without | Non-stimulation family, key C | Different family and key |
| EEG net | 16, at the rear, with series resistors in the electrodes | Its own low-profile part, not a circular plug | Different shape and place |
| Vibration pad | 4 | Non-stimulation family, small size | Different family and size |

Colour and keys help the user. Shell size and family do the safety work, because a key can be forced or cut.

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| K-ACCS | Hub, stimulation ports | Pads and ear clip connectors | Touch-safe on both halves; breakaway; own shape, different from every other port; presence loop; pad identity, because a pad smaller than declared is the unsafe case. Pads 2 mA DC at up to 20 V or more; ear clip up to 40 mA, voltage not set. Leads from separate EEG lines. (interfaces/electrical.md §12, §13; note F F3, F4) | `OI-MMSOCK-11`, `OI-VNSCLIP-06`, `OI-ART-11` |
| K-ACCN | Hub or shell, other ports | Nasal, audio, goggles, vibration connectors | As above without stimulation. Dock and cable cycles not specified; nasal dock is 500 cycles. An unplugged goggle must read as not seated. (interfaces/electrical.md §9 to §11, §14) | `OI-NASAL-07`, `OI-AUDIOHW-07`, `OI-FWHUB-35`, `OI-ACC-11` |
| K-NET | Rear wiring node, inside the helmet | EEG net connector, 16 ways | Presence loop at both ends; guard contacts; no nickel at all (`REQ-NET-04`); insulation at least 10 MΩ dry, 100 kΩ wet; low profile; keyed. (interfaces/electrical.md §4.1) | `OI-EEGNET-11` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| K-ACCS | MEDI-SNAP, breakaway plug | ODU | Round plastic (polysulfone) push-pull; 2 or 3 to 26 contacts by source | Over 2,000 cycles for breakaway and push-pull; up to 5,000 in another listing; touch-proof plastic housing; 3 to 6 mechanical codes and 7 or 8 colours by source; IEC 60601-1 cited | not seen | <https://odu-connectors.com/fileadmin/media/products/circular-connectors/medi-snap/downloads/product-brochure/odu-medi-snap-product-brochures-en.pdf> | no (search result only) | GOOD on reported figures. The only family found that states breakaway, touch-proof and coding together. Mechanical coding on the breakaway plug is partly on request |
| K-ACCS | REDEL P | LEMO | Round plastic push-pull, 14.0 to 21.2 mm diameter, 3 sizes | Several keys and colours; IP50, IP64 or IP66; low-voltage, high-voltage and mixed inserts; steam sterilisable; one 4-contact model at 8 A | not seen | <https://www.lemo.com/int_en/solutions/redel/redel-p-push-pull.html> | no (search result only) | GOOD on reported figures as the second family. No touch-safe or breakaway statement seen; standard push-pull locks against a cable pull, so ask for a breakaway shell |
| K-ACCS | 1.5 mm touch-proof lead connector (DIN 42802) | Stäubli and others | One contact per lead | Made so that patient leads cannot reach mains sockets. The standard is reported as withdrawn or being withdrawn | Standard withdrawn or ending (search result only) | <https://www.staubli.com> | no (search result only) | FAILS for the pads. Any such lead fits any such socket, so EEG and stimulation could be swapped. Do not use |
| K-ACCN | HyperGrip | Smiths Interconnect (one listing now names Molex) | Round plastic, sizes HG2 and HG4 | Finger-safe to IEC 60601; colour coded; breakaway; push-pull. Disposable receptacles 30 cycles; the reusable figure was not seen | Ownership to confirm | <https://www.smithsinterconnect.com> | no (search result only) | POSSIBLE. A different family from the stimulation ports |
| K-ACCN | Eclipta (ECL) | Smiths Interconnect | Plastic shell, two sizes, up to 26 positions | Up to 2,500 cycles on the reusable side; non-magnetic, touch-proof plastic housing | not seen | <https://www.smithsinterconnect.com> | no (search result only) | GOOD on reported figures. Non-magnetic housing suits the ports nearest the shell |
| K-ACCN | MediSpec Medical Plastic Circular | Molex | Round plastic | Stamped contacts, 10,000 cycles | not seen | <https://www.molex.com> | no (search result only) | POSSIBLE. Breakaway and touch safety not seen |
| K-ACCN | LP360 | Fischer Connectors | Low flat round plug, 4 to 7 contacts, any angle | IP68; non-magnetic latch; up to 10,000 cycles on the stainless version | not seen | <https://fischerconnectors.com/en/solutions-services/connectors/freedom-series> | no (search result only) | POSSIBLE for the vibration pad, whose site is on the shell. It has no key, so it must never sit beside a stimulation port. Current rating not seen |
| K-ACCN | MultiMag 6 and 15 | Rosenberger | Magnetic, 6 or 15 rigid pins | 6-way: 24 V, 1 A, 5,000 cycles. 15-way: 12 V, 10,000 cycles, about 14 N to separate | not seen | <https://www.rosenberger.com/magnetic-connectors/> | no (search result only) | FAILS near the helmet: it brings a magnet beside the fluxgates and the coil site. Possible only at the far end of a cable |
| K-NET | Spring pins against gold pads, no nickel | Smiths Interconnect non-magnetic probes; custom | 16 contacts in one flat row | Non-magnetic probes reported for scanners, over 60,000 cycles | not seen | <https://connectorsupplier.com/non-magnetic-spring-probe-solutions-for-mris/> | no (search result only) | POSSIBLE. The only type found with a non-magnetic claim. Insulation wet, and noise at microvolt level, are not stated |
| K-NET | Stock 16-way flat connectors | several | - | Gold over nickel is normal in stock parts | - | - | - | FAILS `REQ-NET-04` unless the maker changes the plating |

**What this means**

- **Use two connector families, one for stimulation and one for everything else.** Two families from two makers cannot be swapped by a mistake with keys.
- **Avoid magnetic plugs** on the helmet and hub (see §7).
- **Presence:** a loop through the first and last contacts to break shows a full mate. It does not show that the part is on the wearer. That still needs the impedance or seat check.
- Breakaway force is not set in any document, so no candidate could be judged on it.

## 7. Magnets

No document sets a distance between a magnet and a fluxgate, or between a magnet and the coil site. The table is calculated for one 5 × 2 mm N42 disc, taking 1.30 T remanence (an assumption) and measuring along its axis. The fluxgate chip in the electronic list has an offset of up to ±8 µT, given here for scale.

| Distance, mm | Field from one disc, µT | Against the ±8 µT offset |
|---|---|---|
| 30 | about 300 | 38 times |
| 50 | about 65 | 8 times |
| 100 | about 8 | Equal |
| 150 | about 2.4 | 0.3 times |

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| M-SHADE | Goggle rim and shade | Shade holding magnets | 5 × 2 mm N42 discs, nickel-copper-nickel plated, six per rim and 12 per headset, with a matching set in the shade; at least 800 g pull per lens at a 0.5 mm gap; at least 10,000 snaps; pocket 5.05 × 2.10 mm. (NP-TOOL-LENS-001 §3.2; note D §2.7) | none |
| M-SEAT | Goggle seat | Magnet for the seating sensor | Not placed or sized in any document | `OI-BENCH-12` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| M-SHADE | N42 disc, 5 × 2 mm, Ni-Cu-Ni | Several magnet makers | 5 mm diameter, 2 mm thick | About 0.63 kg pull on thick steel by one seller, test method not stated. Plain N grade is usually limited to 80 °C; one table says 120 °C | not seen | <https://www.supermagnete.de> | no (search result only) | POSSIBLE. Six per lens should pass 800 g only if the gap loss is small: pull at 0.5 mm was not seen and must be measured |
| M-SHADE | N42SH disc, same size | Arnold Magnetic Technologies and others | Same size, made to order | 1.31 T typical remanence; 150 °C; −0.12 %/°C | not seen | <https://www.arnoldmagnetics.com> | no (search result only) | POSSIBLE. Same pull with more heat margin; helps if a rim is left in a hot car or bonded with a heat-cured adhesive |
| M-SHADE | Samarium-cobalt (2:17) disc, same size | Eclipse Magnetics and others | Same size, made to order | −0.03 to −0.05 %/°C; 300 to 350 °C; weaker than NdFeB at room temperature | not seen | <https://www.eclipsemagnetics.com> | no (search result only) | POSSIBLE. Steadier with temperature, so its field is easier to subtract. It does not remove the field, and needs a check that it still reaches 800 g |
| M-SHADE | Moulded snap or bayonet, no magnet | Made with the rim | PA12 rim feature | No field and no force from a coil pulse. The 10,000 snaps would have to be proved on the chosen plastic | - | - | - | POSSIBLE. The only option that removes the conflict instead of managing it. It changes a locked shade feature, so it is the principal's choice |
| M-SEAT | One small disc of the same grade | As above | 2 to 3 mm | Size follows from the sensor's switching level and the gap, neither set | not seen | - | no (search result only) | LEAD. Place it as far forward as possible |

**What this means**

- **The field of the magnets can be larger than what the fluxgates are there to measure.** A fixed field can be subtracted. The shade comes off, so its field comes and goes, and a sensor near the front would have to be zeroed again each time.
- **Pair the magnets with opposite poles.** Neighbours then partly cancel at a distance. This needs no new part.
- **Ask for a keep-out distance.** About 100 mm from any one disc to the nearest fluxgate brings its field to the size of the sensor's own offset. Twelve discs need more, or need pairing.
- **Coil site (T2).** One disc has a moment of about 0.04 A·m², so it feels a torque of about 0.04 N·m in a 1 T field. Force on the rim during a pulse is stated nowhere. Goggles should come off, or be proved safe, before a focal coil is used.
- **Nothing on the EEG net may be magnetic.** One disc is about 40 million times the net's limit of 1 nA·m² (`REQ-NET-04`).

## 8. Springs, latches, cluster clamp and dial

**Superseded 2026-12-26, except the dial:** each tile has its own catch, and there are no bowls to latch.

The clamp is the hard one. The station is 3.0 to 4.0 mm high, and the plunger must move at least 2 mm if each board has its own plate shape, or 5.6 mm if one plate shape serves all.

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| S-CLAMP | Cluster clamp plate, one per controller board (7) | Spring plunger, one per tile, 35 in all | 36 to 60 N per six-tile plate, so 6 to 10 N per tile; stroke at least 2 mm; station 3.0 to 4.0 mm; non-magnetic; hand force about 1 N at the lever. (Note D; interfaces/radial-stack.md §4) | `OI-SHELL2-03`, `OI-EEGNET-20` |
| S-LEVER | Cluster clamp plate | Over-centre lever, one per board | Fits the same station; non-magnetic; life not set, tile sockets are 1,000 cycles | `OI-SHELL2-03` |
| S-EJECT | Tile socket | Tile ejector springs | Tile stands on its own springs; force and stroke not set; non-magnetic | `OI-SHELL2-12` |
| S-LATCH | Bowl rim, four places (AL, AR, PL, PR) | Closing latch | Flush, recessed; closes the rim bead and any boss contacts; layer-closed sensing. (Note D) | `OI-TSHELL2-02` |
| S-SENSE | Beside each rim latch | Layer-closed switch | Shows the bowls are closed; no electrical owner yet | `OI-TSHELL2-02` |
| S-DIAL | Back of the head | Fit dial and lace | 10 cm range; 0.5 mm per click; 50,000 cycles; PTFE channel; bend at least 12 times the lace diameter. (Note D; hardware-detail.md §4.4) | `OI-HTOOL-02` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| S-CLAMP | Wave spring in Elgiloy, beryllium copper or phosphor bronze | Smalley | Made to order; flat stacked turns | Maker offers all three alloys. A wave spring gives a coil spring's force in less height. No figure seen for 6 to 10 N at 2 mm | not seen | <https://www.smalley.com> | no (search result only) | POSSIBLE. The best shape for a 3 to 4 mm station. Ask for force at two heights and permeability |
| S-CLAMP | Bantam Mini coil springs in Elgiloy | Lee Spring | Free length 1.0 to 15.9 mm | Non-magnetic by the maker's statement; stock sizes | not seen | <https://www.leespring.com> | no (search result only) | POSSIBLE. Stock part for a first clamp model. A coil that gives 2 mm of travel inside 3 to 4 mm has little height left when solid |
| S-CLAMP | Beryllium copper leaf, one finger per tile, cut from one sheet | Lee Spring or a sheet-metal shop | One flat part per board | Beryllium copper is non-magnetic; one part replaces six plungers | - | <https://www.leespring.com> | no (search result only) | POSSIBLE. Lowest height. Needs a stress calculation at 2 mm |
| S-CLAMP | 22040.0406 spring plunger, plastic body | Halder | M6 thread, 14 mm long | About 12 N at first contact, 17 N at the end | not seen | <https://www.halder.com> | no (search result only) | FAILS on height and force |
| S-CLAMP | 22060.0204 spring plunger | Halder | M4 thread, 15 mm long | 4 to 16 N; 1.5 mm stroke; steel body | not seen | <https://www.halder.com> | no (search result only) | FAILS on height, stroke and steel |
| S-CLAMP | M4 stainless spring plunger | Vlier (sold by Bossard) | M4 thread | 3 to 7.6 N; 1.5 mm stroke | not seen | <https://www.bossard.com> | no (search result only) | FAILS on stroke; too tall for the station |
| S-LEVER | Lever designed with the clamp plate | Made to order | Glass-filled plastic lever on a non-magnetic pin | No stock over-centre part was found below 4 mm high | - | - | - | NONE in stock. Must be designed. At 60 N, a 1 N hand force needs a 60:1 gain before friction, which is a long lever travel (calculated) |
| S-EJECT | Bantam Mini or custom Elgiloy, beryllium copper coil | Lee Spring | As above | Non-magnetic by the maker's statement | not seen | <https://www.leespring.com> | no (search result only) | POSSIBLE once force and stroke are set |
| S-LATCH | 07 Draw Latch | Southco | Over-centre, polypropylene body | 445 N; 310 N with its second catch. Stands proud of the surface | not seen | <https://www.southco.com> | no (search result only) | POSSIBLE for a first model. Not flush; cycles and spring material not seen |
| S-LATCH | Miniature push-to-close paddle latch | Southco | Glass-filled nylon and stainless steel | 90 N; −18 to 100 °C | not seen | <https://www.southco.com> | no (search result only) | POSSIBLE. Nearest to flush. Fails the −20 °C storage limit by 2 °C; stainless grade not seen |
| S-LATCH | M1 flush pull latch | Southco | Flush pull, small stainless or plastic | 135 N flush model; 270 N medium polycarbonate; 545 N small stainless | not seen | <https://www.southco.com> | no (search result only) | POSSIBLE. Flush, but it pulls little on its own, so the bead must be closed first |
| S-SENSE | V4 8318 sealed microswitch | Crouzet | Subminiature, plunger or blade | IP67; −40 to 125 °C on the blade model; no magnet needed | not seen | <https://www.crouzet.com> | no (search result only) | POSSIBLE. Contact and spring materials not seen |
| S-SENSE | Surface-mount detect switch, normally open | C&K (Littelfuse) | Surface mount | IP67; 10 or 50 mA models | not seen | <https://www.littelfuse.com/products/electronic-switches-connectors-and-harnesses/detect.aspx> | no (search result only) | POSSIBLE. Suits a low-current sense line. Part number not seen |
| S-DIAL | L6, M4 and S-Series dials | Boa Technology | Three families; S-Series is the low one and is used in helmets and medical braces | L6 has a replaceable cartridge. No size, step or cycle figure seen | not seen | <https://www.boafit.com> | no (search result only) | LEAD. The 0.5 mm per click and 50,000 cycles in our documents are not confirmed by anything found |
| S-DIAL | TX1.1 or TX4 textile lace with the dial | Boa Technology | Textile; TX1.1 is very thin, TX4 contains Dyneema | No steel, unlike CS1, which is 49 stainless strands in nylon. Diameter not seen | not seen | <https://www.boafit.com> | no (search result only) | POSSIBLE. Better than steel lace near the fluxgates and the coil site |
| S-DIAL | SLW3 and SLW6 dials | Northwave | Shoe dials | Use a wire. Whether they are sold as parts was not seen | not seen | <https://www.northwave.com> | no (search result only) | LEAD. The only second maker found |

**What this means**

- **No threaded plunger fits.** All are over three times taller than the station. Use wave springs or one leaf spring per board.
- **One plate shape per board is worth it.** It cuts the stroke from 5.6 to 2 mm, and nothing found gives 5.6 mm in 4 mm of height.
- **Two latches carry the most.** If the boss uses spring probes, latches PL and PR hold about 50 to 60 N from the boss as well as the bead.
- **Avoid 302 stainless and 17-7 PH springs** near the fluxgates. Makers describe both as slightly magnetic.

## 9. Gaskets, optical window and sleeve materials

Biocompatibility in this section means what the maker says about the raw material. It never covers our finished part, its colour, its cure or its cleaning. Each finished skin part still needs its own evaluation.

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| G-TILE | Tile edge | Tile perimeter gasket | Medical silicone, 40 to 50 Shore A, UV stable; ISO 10993-5; about 20 % compression; IPX4 after at least 10 tile swaps. (Note D; `F-TH-06`) | `OI-HEXTILE-01` |
| G-WIN | Tile face | Optical window, 0.5 to 1.0 mm | Clear at 660, 808 to 830 and 1064 nm; bonds to polyimide through a 75 nm silica layer; skin contact. (Note B) | `OI-HEXTILE-12` |
| G-SLEEVE | Nasal probe | Single-person hygiene sleeve | Contact with mucosa; light passed at both wavelengths is controlled (`REQ-NASAL-14`); thin wall | `OI-NASAL-04`, `OI-NASAL-05`, `OI-NASAL-08` |
| G-FOAM | Ear cups, fit pads | Soft pads against skin | ISO 10993-5 and -10; cleaned often; thickness and firmness not set | `OI-AUDIOHW-06` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| G-TILE | SILPURAN 6000/40 | Wacker | Two-part liquid silicone | 40 Shore A; 9.6 N/mm²; 600 % stretch; selected ISO 10993 tests and USP Class VI | not seen | <https://www.wacker.com> | no (search result only) | GOOD on reported figures. UV stability and compression set not seen |
| G-TILE | Silopren LSR 4040 | Momentive | Two-part liquid silicone | 40 Shore A; medical; very clear | not seen | <https://www.momentive.com> | no (search result only) | GOOD on reported figures as second maker. Test list not seen |
| G-TILE | SILPURAN 6700/40 | Wacker | Self-bonding liquid silicone | 40 Shore A; 8.2 N/mm²; 640 %. Food-contact status only was seen | not seen | <https://www.wacker.com> | no (search result only) | POSSIBLE. Bonds to the tile body without primer; ask for skin tests |
| G-TILE | Liveo Q7-7840 | DuPont | Two-part liquid silicone | 40 durometer; USP Class VI; some ISO 10993 tests | not seen | <https://www.dupont.com> | no (search result only) | POSSIBLE as a third source |
| G-WIN | MED-6215 | NuSil (Avantor) | Clear two-part silicone, 10:1 | Refractive index 1.41; optically clear; may be considered for implants over 29 days | not seen | <https://www.avantorsciences.com> | no (search result only) | POSSIBLE. Best status found for a skin window. No transmission figure seen at any of our wavelengths |
| G-WIN | MED-6033 | NuSil (Avantor) | Clear two-part silicone, 1:1 | Refractive index 1.41; 72,000 cP, so slow to degas in a mould | not seen | <https://www.avantorsciences.com> | no (search result only) | POSSIBLE, same gap |
| G-WIN | SYLGARD 184 | Dow | Clear two-part silicone | Sold for electronics and LED encapsulation; no medical claim. A 2025 safety sheet for its curing agent lists a reproductive-toxicity class (1B) | not seen | <https://www.dow.com> | no (search result only) | FAILS for a skin window until Dow confirms its status. Usable for bench optics |
| G-SLEEVE | Medical liquid silicone, thin moulded | Wacker, Momentive or Elkem | As for the gasket | Same grades as above. Mucosal tests are a longer list than skin tests | not seen | <https://www.wacker.com> | no (search result only) | POSSIBLE. Ask for mucosal contact data and transmission at 660 and 808 to 830 nm |
| G-SLEEVE | Texin RxT80A polyurethane | Covestro | 80 Shore A polyether, extruded or moulded | Certain ISO 10993-1 requirements, including skin contact; sold for clarity | not seen | <https://solutions.covestro.com/en/highlights/articles/stories/2020/new-medical-grade-tpu-materials> | no (search result only) | POSSIBLE. Thinner and tougher than silicone. This class can yellow with UV or radiation sterilising, which would change the light passed |
| G-SLEEVE | Tecoflex and Pellethane polyurethanes | Lubrizol | Film, tube and moulding grades | Medical grades; clarity not rated in what was found | not seen | <https://lubrizol.com/Health/Medical> | no (search result only) | POSSIBLE. Prefer the aliphatic type (Tecoflex), which yellows less (general knowledge) |
| G-FOAM | PORON Medical | Rogers | Fine-cell polyurethane sheet | Medical line, separate from industrial PORON 4701. A skin-contact claim to ISO 10993 was seen on a page covering several products | not seen | <https://rogerscorp.com> | no (search result only) | POSSIBLE. Confirm the exact grade. Do not use 4701, an industrial grade with no skin claim seen |
| G-FOAM | Nitrogen-expanded polyolefin foams | Zotefoams | Closed-cell sheet | Tests listed for cytotoxicity, sensitisation and irritation; maker says no medical-grade resin is used | not seen | <https://www.zotefoams.com> | no (search result only) | POSSIBLE. Closed cells suit wiping clean |
| G-FOAM | Medical open-cell foam | Porex | Pores 90 to over 350 µm | ISO 10993 claim by the maker | not seen | <https://www.porex.com> | no (search result only) | POSSIBLE under a wipeable cover only; open cells hold sweat |

**What this means**

- **The gasket is not a sourcing problem.** Two makers have a 40 Shore A medical silicone. The open question is the groove and the compression.
- **The window is a measurement problem.** Every clear silicone found is described as clear, and none gives a number at 660, 808, 830 or 1064 nm. Measure a cast 0.5 mm and 1.0 mm sample before choosing.
- **Cleaning agents are not listed in any document.** No material here can be cleared for wear until they are.

## 10. Shell materials

The ceiling is 2.0 kg and the target 1.7 kg (the principal, 2026-12-26). The one-shell helmet is about 2.15 kg worn, of which the carbon sandwich is 298 g and the frame 240 g ([structure.md](../structure/structure.md) §8). The two-bowl figures were 2.3 kg, 468 g and 505 g ([radial-stack.md](../interfaces/radial-stack.md) §6), so density matters as much as strength.

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| H-OUT | Outer bowl (EMF layer 1) | Structural conductive shell | Carbon-fibre laminate, 2.5 ±0.3 mm; flammability class not set for the outer bowl; −20 to 60 °C storage. (Note D; HELMET-GEOM §2) | `OI-UPG-05`, `OI-SINK-10` |
| H-IN | Inner bowl | Moulded carrier for the seven controller boards and sockets | Glass-filled PBT leads, PA66-GF30 is the fallback; no carbon and no PC/ABS; non-magnetic and insulating. (Note D; NP-DRV-SHELL-002) | `OI-SHELL2-04` |
| H-TRIM | Wing boss, tile body, skin-side plastics | Moulded covers | PC/ABS, UL94 V-0; notched impact at least 45 kJ/m²; heat deflection at least 90 °C; ISO 10993-5 and -10 where it touches skin. (Note D) | none |
| H-RIM | Goggle rim | Moulded rim | PA12 with 30 % glass; expansion 40 ppm/°C or less; Tg 90 °C or more; impact at least 60 kJ/m². (NP-TOOL-LENS-001) | none |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| H-OUT | Tepex carbon-fabric thermoplastic laminate | Envalior (formerly Lanxess) | Sheet, 0.4 to 2.2 mm by type | UL94 V-0 cards from 0.4 or 0.5 to 2.2 mm; 40 to 54 GPa in bending; 45 to 55 % fibre | not seen | <https://www.envalior.com> | no (search result only) | POSSIBLE. The only carbon laminate found with a V-0 card. Pressed from sheet, so a deep dome needs a draping trial. 2.5 mm is past the thickest listed |
| H-OUT | Woven carbon and epoxy prepreg | Hexcel, Toray | Hand or press lay-up, 2.5 mm | Suits a deep dome. No flammability figure read | not seen | <https://www.hexcel.com> | no (search result only) | LEAD. The normal route for a dome of this depth. Ask for a V-0 resin |
| H-OUT | FR EconomyPlate | DragonPlate | Flat epoxy plate | Sold as flame retardant; limits not stated | not seen | <https://dragonplate.com> | no (search result only) | FAILS for the bowl because it is flat plate. Useful for shielding coupons |
| H-IN | Ultradur B4450 G5 | BASF | 25 % glass PBT | 1.60 g/cm³; V-0 at 1.5 mm, V-2 at 0.4 mm; no halogen or antimony | not seen | <https://plastics-rubber.basf.com> | no (search result only) | GOOD on reported figures for a wall of 1.5 mm or more. It adds about 5 % mass over the grade below |
| H-IN | Ultradur B4300 G6 | BASF | 30 % glass PBT | 1.53 g/cm³ (as used in radial-stack.md); not flame retardant | not seen | <https://plastics-rubber.basf.com> | no (search result only) | POSSIBLE only if the inner bowl needs no flammability class |
| H-IN | PA66 with 30 % glass | several | Moulding grade | Takes up water, so sockets move and the boards see strain (general knowledge) | not seen | - | no (search result only) | POSSIBLE as the fallback. Not searched in detail |
| H-TRIM | Bayblend M850 XF | Covestro | Medical PC/ABS | Certain ISO 10993-1 requirements; HB at 0.85 mm; 48 kJ/m² notched; heat deflection 127/109 °C | not seen | <https://solutions.covestro.com> | no (search result only) | FAILS V-0; good where skin contact matters and V-0 does not |
| H-TRIM | Bayblend FR3010 | Covestro | Flame-retardant PC/ABS | 1.18 g/cm³ (as used in radial-stack.md); V-0 class; no skin claim seen | not seen | <https://solutions.covestro.com> | no (search result only) | POSSIBLE for parts that do not touch skin |
| H-TRIM | Flame-retardant medical grades of Makrolon, Bayblend or Makroblend | Covestro | Medical grades | A maker's guide lists V-0 down to 1.5 mm in medical grades; the grade number was not seen | not seen | <https://solutions.covestro.com> | no (search result only) | LEAD. The only route found to skin status and V-0 in one plastic |
| H-RIM | PA12 with 30 % glass | several | Moulding grade | Not searched. No figure read | - | - | - | LEAD. Ask makers for impact and Tg together: Tg of plain PA12 is far below 90 °C (general knowledge) |

**What this means**

- **A medical grade and a V-0 grade are usually different plastics.** One part that must be both needs a flame-retardant medical grade at 1.5 mm or thicker, or a skin-safe cover over a V-0 part.
- **The outer bowl's flammability class is not written down.** Set it before asking for quotes, because it decides between epoxy and thermoplastic laminate.
- **The goggle rim's Tg line looks unsafe to rely on.** It should be checked against a heat-deflection limit, which may be what was meant.

## 11. Heat spreader films, thermal pads and heat posts

The film needs about 0.149 W/K to meet `SPEC-SINK-04` (0.18 in total), and about 0.20 W/K to hold six spread-out tiles in a 30 °C room (0.23 in total). The figures below are conductivity times thickness, calculated from reported values.

| Film | Reported conductivity, W/m·K | Thickness, µm | One sheet, W/K | Sheets for 0.149 | Sheets for 0.20 |
|---|---|---|---|---|---|
| Panasonic PGS (as read in note G1) | 700 | 100 | 0.070 | 3 | 3 |
| Panasonic PGS (as read in note G1) | 1,000 | 70 | 0.070 | 3 | 3 |
| Panasonic PGS (as read in note G1) | 1,350 | 40 | 0.054 | 3 | 4 |
| Würth WE-TGS | 1,800 | 30 | 0.054 | 3 | 4 |
| Kaneka Graphinity | 1,350 | 40 | 0.054 | 3 | 4 |
| Global Graphene Group AT1500-70 (read) | 1,200 to 1,500 | 70 | 0.084 to 0.105 | 2 | 2 to 3 |
| Global Graphene Group AT1500-90 (read) | 1,200 to 1,500 | 90 | 0.108 to 0.135 | 2 | 2 |
| Global Graphene Group AT1100-70 (read) | 1,200 | 70 | 0.084 | 2 | 3 |
| Global Graphene Group AT1500-17 (read) | 1,500 | 17 | 0.026 | 6 | 8 |
| NeoGraf NeoNxGen N-80 (read) | 900 | 80 | 0.072 | 3 | 3 |
| NeoGraf NeoNxGen N-100 (read) | 1,100 | 100 | 0.110 | 2 | 2 |
| NeoGraf NeoNxGen N-150 (read) | 1,100 | 150 | 0.165 | 1 | 2 |
| NeoGraf NeoNxGen N-270 (read) | 1,100 | 270 | 0.297 | 1 | 1 |
| NeoGraf NeoNxGen 280 µm (read) | up to 1,000 | 280 | up to 0.280 | 1 | 1 |

**Electrical check, calculated.** The ceiling uses 2.5 × 10⁶ S/m, the perfect-graphite limit in [NP-THERM-SINK-001](../../../docs/np_therm_sink_001.md) §7.1. That section allows 603 S for the main (20 dB) shielding share at 300 Hz, and 191 S at 300 Hz or 954 S at 60 Hz for the top (30 dB) share.

| Stack | W/K | Least, from the maker | Ceiling, perfect graphite | Must conduct under this for 250 S |
|---|---|---|---|---|
| Two AT1100-70 | 0.168 | 70 S | 350 S | 1.8 × 10⁶ S/m |
| Three AT1100-70 | 0.252 | 105 S | 525 S | 1.2 × 10⁶ S/m |
| Two AT1500-90 | 0.216 to 0.270 | 90 S | 450 S | 1.4 × 10⁶ S/m |
| One NeoNxGen N-150 | 0.165 | not given | 375 S | 1.7 × 10⁶ S/m |
| One NeoNxGen N-270 | 0.297 | not given | 675 S | 9.3 × 10⁵ S/m |
| One NeoNxGen 280 µm | up to 0.280 | not given | 700 S | 8.9 × 10⁵ S/m |

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| T-FILM | Outside of the outer bowl | Heat spreader | As above; film sheet conductance at or under 250 S, so that it does not disturb the shielding and coils; insulating overwrap; cut-out for the T2 coil; follows a double curve. (SPEC-SINK-04; radial-stack.md §4) | `OI-SINK-01`, `OI-SINK-08`, `OI-SINK-09`, `OI-SINK-11` |
| T-PAD | Tile back to heat post | Gap pad, about 20 mm across | Insulating and non-magnetic; survives tile swaps; low press force. (Note G1) | `OI-THCOOL-15`, `OI-THCOOL-05` |
| T-L4 | Old layer 4 station | Insulating pad, only if one is needed | Ceramic-filled; at least 10¹² Ω·cm; relative permeability 1.01 or less; never an absorber. (`REQ-CAV-03`) | `OI-EMCCAV-08` |
| T-POST | Between the bowls, 35 places | Heat post, 28.9 mm long | 4.3 K/W assumed; must part when the bowls open; no added conductor in the inner bowl (`REQ-EMI-10`); the mu-metal layer must stay whole | `OI-SINK-12`, `OI-SINK-08` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| T-FILM | NeoNxGen N-80, N-100, N-150, N-270 | NeoGraf | 80 ±10, 100 ±10, 150 ±15 and 270 ±25 µm; rolls 240 mm wide (200 mm for N-150 and N-270) | 900 W/m·K in plane for N-80, 1,100 for the rest; 4.5 through; 2.0 g/cm³; V-0; -40 to 400 °C. Bent over 200,000 times at 4 mm radius (N-150 with film on both sides). Typical values, not limits. No electrical figure | Data sheet 600, December 2023. The present product page lists 280 and 500 µm only | <https://www.neograf.com/wp-content/uploads/2023/12/NeoNxGen-TDS600-12_19.pdf> | yes | POSSIBLE. One N-270 gives 0.30 W/K, two N-150 give 0.33. Meets 250 S only if it conducts under 9.3 × 10⁵ S/m (N-270). Ask the maker for that figure and whether these grades are still made |
| T-FILM | NeoNxGen 280 µm | NeoGraf | 280 µm single layer; 500 µm also listed | Up to 1,000 W/m·K, so up to 0.28 W/K. No electrical figure | On the maker's present product page | <https://www.neograf.com/products/thermal-management-solutions/egraf-neonxgen-thermal-management-solutions/> | yes | POSSIBLE, and the simplest answer to `OI-SINK-11`: one sheet passes 0.149 and 0.20 W/K. Meets 250 S only if it conducts under 8.9 × 10⁵ S/m |
| T-FILM | AT1500-70 and AT1500-90 graphene film | Global Graphene Group | 70 ±5 µm; 90 ±5 µm; sheets 23 × 23 or 12 × 26 cm, others to order | Both: 1,200 to 1,500 W/m·K in plane, 3 to 5 through; 2.0 ±0.2 g/cm³; over 5 × 10⁵ S/m, under 0.1 Ω per square. That is at least 35 S and 45 S a sheet, with no upper figure. No bend figure | Data sheets dated 2018. The present page lists AT1100-70 and AT1500-17 instead | <https://www.theglobalgraphenegroup.com/wp-content/uploads/2019/10/TDS-for-AT1500-70.pdf> | yes | POSSIBLE if still made. Two 90 µm sheets give 0.22 to 0.27 W/K at 90 S or more. Ask for the upper figure |
| T-FILM | AT1100-70 graphene film | Global Graphene Group | 70 ±7 µm; other thicknesses to order | 1,200 ±100 W/m·K in plane, 0.084 W/K a sheet; 2.0 ±0.1 g/cm³; over 5 × 10⁵ S/m, so at least 35 S. Bend test at 1 mm radius, 180°; the sheet gives both over 2 × 10⁵ and 1,000 cycles. -40 to 150 °C | Data sheet dated September 2026 | <https://www.theglobalgraphenegroup.com/wp-content/uploads/2026/10/01_TDS-for-AT1100-70.pdf> | yes | POSSIBLE, and the best documented. Two sheets give 0.168 W/K (passes 0.149); three give 0.252 (passes 0.20). Even perfect graphite of that thickness stays under the 603 S limit of the main shielding share |
| T-FILM | AT1500-17 graphite film | Global Graphene Group | 17 ±3 µm roll | 1,500 ±100 W/m·K, 0.026 W/K a sheet; over 4 × 10⁵ S/m | Data sheet dated September 2026 | <https://www.theglobalgraphenegroup.com/wp-content/uploads/2026/10/03_TDS-for-AT1500-17.pdf> | yes | FAILS. Six sheets for 0.149 W/K and eight for 0.20 |
| T-FILM | PGS, five 40 µm sheets | Panasonic | 0.20 mm of film plus bonds | 0.27 W/K; 200 S; 1.80 g/cm³ (as read in note G1) | Several part numbers discontinued; check | <https://industrial.panasonic.com> | no (search result only) | POSSIBLE. The present recommendation in radial-stack.md. Five bonded layers on a dome is the difficulty |
| T-FILM | Multilayer PGS | Panasonic | About 110 µm factory stack | Reported to carry 2.3 times one layer of the same thickness, so perhaps 0.16 to 0.18 W/K (inference) | not seen | <https://industrial.panasonic.com> | no (search result only) | POSSIBLE. Passes 0.149 but not 0.20 by itself |
| T-FILM | WE-TGS graphite sheet | Würth Elektronik | 17 to 70 µm; 37 µm in total with 30 µm of graphite | 1,800 in plane at the top of the family; 1.9 g/cm³; −50 to 120 °C | not seen | <https://www.we-online.com/components/media/o489343v410%20UG015b_Graphite%20Sheet%20-%20WE-TGS_EN.pdf> | no (search result only) | POSSIBLE. Four sheets |
| T-FILM | SPREADERSHIELD natural graphite | NeoGraf | SS400, SS500 and SS600 grades; 0.051 to 0.94 mm | 400, 500 and 600 W/m·K, each ±100. The sheet lists 38, 231 and 203 S/m in plane; those look far too low for graphite, so the unit may be wrong (inference) | Data sheet 321, June 2026 | <https://www.neograf.com/wp-content/uploads/2026/06/TDS-321-6_22_26.pdf> | yes | FAILS on thickness: 0.20 W/K needs about 0.33 mm at 600 W/m·K, or 0.5 mm at 400 |
| T-PAD | GAP PAD TGP 3500ULM | Henkel Bergquist | 0.5 to 3.2 mm | 3.5 W/m·K; very soft (27.5 kPa); V-0 | not seen | <https://www.henkel-adhesives.com> | no (search result only) | POSSIBLE. Softest found, so the clamp works less. No data on repeated mating |
| T-PAD | TGP3000 pad | Honeywell | Sheet | 3.0 W/m·K; 40 Shore 00; 4.8 × 10¹³ Ω·cm | not seen | <https://www.honeywell.com> | no (search result only) | POSSIBLE. Same gap on repeated mating |
| T-PAD | HC3000 with glass-fibre carrier | Henkel Bergquist | Sheet | 3.0 W/m·K; the carrier resists tearing | not seen | <https://www.henkel-adhesives.com> | no (search result only) | POSSIBLE. The carrier suits a pad touched at every tile swap |
| T-L4 | TGP3000 pad | Honeywell | Sheet | 4.8 × 10¹³ Ω·cm passes the 10¹² limit. Permeability not seen | not seen | <https://www.honeywell.com> | no (search result only) | POSSIBLE. Ask for the filler and a permeability figure |
| T-POST | Aluminium nitride rod | several ceramic makers | 8 mm diameter, cut to length | 170 W/m·K; 3.32 g/cm³; insulating. Calculated 3.4 K/W and 4.8 g each, 170 g for 35 | not seen | - | no (search result only) | POSSIBLE. About the same heat path as aluminium, a little heavier, and no added conductor. Brittle; still needs a hole in the mu-metal and two joints inside 0.9 K/W |
| T-POST | Shapal Hi-M Soft machinable ceramic | Tokuyama | Rod, 6 to 20 mm | About 100 W/m·K; calculated 5.7 K/W at 8 mm | not seen | <https://www.tokuyama.co.jp> | no (search result only) | FAILS 4.3 K/W at 8 mm; 10 mm gives 3.7 before joints |
| T-POST | Boron-nitride-filled plastic | 3M filler with a compounder | Moulded | Over 10 W/m·K in plane, up to 4 through | not seen | <https://www.3m.com> | no (search result only) | FAILS. Ten times too low for this length |

**What this means**

- **Better films exist than the 100 µm PGS sheet.** Two routes: one 280 µm NeoNxGen sheet, or three AT1100-70 sheets. The figures were read on makers' sheets, are typical values, and need a measured sample.
- **Thick is easier to bond but harder to curve.** Graphite does not stretch, so any film goes on a dome as petals. One thick sheet has one set of seams; five thin sheets can stagger theirs. This needs a lay-up trial (`OI-SINK-01`).
- **Ask for the highest electrical conductivity, not the lowest.** Global Graphene Group gives only a minimum and NeoGraf gives none for NeoNxGen. If the film chosen can exceed 250 S, §7.1 of the thermal document must be run again with the real figure.
- **The post is the weaker half of the path.** No film helps if the posts cannot be made (`OI-SINK-12`).

## 12. Shielding materials and grounding

Every decibel figure in the project is a design target and has never been measured (`EMF-1` has not run). No shielding figure from a material seller is used here to support a claim. Layer 1 is the outer bowl (§10). Layer 4 is deleted and is not listed.

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| E-L2 | Under layer 1 | Mu-metal layer | 0.2 mm in a 0.5 mm PETG laminate; one unbroken piece; not annealed after forming. (HELMET-GEOM §2; note G1) | `OI-THCOOL-06`, `OI-BIBEMF-06` |
| E-L3 | Inner side | Palladium-coated polyester | 0.1 mm; palladium, not silver; tarnish-free. (CLAUDE.md §4.3) | none |
| E-L5 | Every port | Port filters | Feed-through type; one per conductor leaving the shielded space. Attenuation target 30 to 50 dB | `OI-SHELL2-02` |
| E-BEAD | Bowl seam | Conductive bead | Continuous; slot 2.5 mm or less; replaceable and tethered. What it touches on each side is not stated. (Note D) | `OI-EMCCAV-16` |
| E-FING | Bowl seam, four latches | Bonding fingers | Beryllium copper with hard gold; 50 mΩ or less over the clamp life | `OI-TSHELL2-02` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| E-L2 | MuMETAL foil | Magnetic Shield Corp | 0.10, 0.15, 0.20 and 0.25 mm; 203 or 305 mm wide; adhesive option to 60 °C | Initial permeability 50,000, peak 350,000; saturates at 0.74 T; 8.7 g/cm³; supplied fully annealed; no new anneal unless severely formed | not seen | <https://www.magnetic-shield.com> | no (search result only) | POSSIBLE. Right thickness. A 305 mm strip cannot cover the dome in one piece, and drawing a dome is severe forming |
| E-L2 | Spun or drawn mu-metal bowl, annealed after forming | Magnetic Shield Corp, MuShield, Vacuumschmelze | Made to order | Forming first and annealing second is the usual order for shaped shields (general knowledge) | not seen | <https://www.mushield.com> | no (search result only) | POSSIBLE. The only route to one unbroken piece with full permeability. It must be laminated after annealing, not before |
| E-L2 | 2705M cobalt amorphous ribbon | Metglas | 20 µm thick, 50.8 mm wide | High permeability without annealing; almost no change under strain | not seen | <https://metglas.com> | no (search result only) | POSSIBLE as many overlapped strips. Breaks the one-piece rule, but tolerates bending better than mu-metal |
| E-L2 | VITROVAC 6025 | Vacuumschmelze | Thin ribbon | Same class as above; figures not read | not seen | <https://www.vacuumschmelze.com> | no (search result only) | LEAD |
| E-L3 | Palladium-coated polyester fabric | none found | - | No maker was found selling palladium-coated fabric. Shielding fabrics found are copper or nickel over copper | - | - | - | NONE |
| E-L3 | Palladium film on polyester, research size | Goodfellow | Small sheets | Palladium on Mylar in catalogue thicknesses. Resistance and wear not seen | not seen | <https://www.goodfellow.com/uk/palladium-thin-film-sizes-group> | no (search result only) | LEAD, for coupons only. Not a production source |
| E-L3 | Custom sputtered palladium on polyester film or fabric | Madico, Dunmore or another roll coater | Roll goods | Madico coats metals on polyester and fabric; palladium is not named. Dunmore lists aluminium and copper | not seen | <https://madico.com/oem/custom-metalization-services> | no (search result only) | LEAD. The likely production route. Ask about palladium, sheet resistance and bending |
| E-L5 | NFM31KC104R1H3L three-terminal capacitor | Murata | 1206 size, surface mount | 0.1 µF; 50 V; 6 A; 3 mΩ | - | <https://www.digikey.ca/en/products/detail/murata-electronics/NFM31KC104R1H3L/4906113> | no (search result only) | POSSIBLE for the 20 V, 3 A input and for 24 V feeds. Loss against frequency not seen |
| E-L5 | NFM21 series, 50 V | Murata | 0805 size | 50 V; 2 A | not seen | <https://www.murata.com> | no (search result only) | POSSIBLE for smaller supplies. Check capacitance on EEG and data lines, which most such parts would load too heavily |
| E-L5 | Bolt-in feed-through filters | TDK | Round, bolted through a wall | Makers claim good loss to above 1 GHz; larger and heavier | not seen | <https://de.tdk-electronics.tdk.com/download/3108000/4f915251169c9003044d464e2a78a811/pdf-feedthrough-filters.pdf> | no (search result only) | POSSIBLE only at the hub's power entry |
| E-BEAD | CHO-SEAL 1287, hollow D profile | Parker Chomerics | Fluorosilicone with silver-aluminium | 70 Shore A material; hollow D shape lowers the closing force | not seen | <https://www.parker.com> | no (search result only) | POSSIBLE. No nickel in the filler. The no-silver rule is written for layer 3 only, but the reason for it (tarnish) applies here too |
| E-BEAD | CHO-SEAL 6307 and other nickel-graphite beads | Parker Chomerics | Silicone with nickel-graphite | Nickel is magnetic | not seen | <https://www.parker.com> | no (search result only) | FAILS near the fluxgates |
| E-FING | 0097-622-10 clip-on fingers | Laird | 4.83 mm high strip | Beryllium copper, gold over nickel | not seen | <https://www.laird.com> | no (search result only) | POSSIBLE. Tall for the rim, and the nickel layer needs a check |
| E-FING | Clip-on beryllium copper fingers | Leader Tech | 1.5 to 6.4 mm high | Low profiles exist; plating to order | not seen | <https://www.leadertechinc.com> | no (search result only) | POSSIBLE. Best height match. Resistance over cycles not seen |
| E-FING | Beryllium copper fingerstock | TE Connectivity (Schlegel) | Strip | Maker says thousands of cycles | not seen | <https://www.te.com> | no (search result only) | POSSIBLE |

**What this means**

- **Layer 3 has no known seller.** The palladium decision is locked and stands. It needs a coating maker, and a sample, before it can be built.
- **Layer 2 cannot be a stock foil in one piece.** Order a formed and annealed bowl, or change the one-piece rule for overlapped strips. The second is a design decision.
- **Carbon fibre and aluminium-filled beads corrode each other when damp** (general knowledge). The bead's contact strip on the bowl needs its own plating or film.

## 13. EEG net

The gap allows about 4 mm for the whole electrode. The fit study says 4 mm works for 77 % of modelled adults, and a 3 mm electrode does about as much good as moving the tiles out by 1 mm (90 %).

| Need | Gel or paste ring, 3 to 3.8 mm (read) | Dry comb or multipin | Sponge or solid gel in a 3 mm ring |
|---|---|---|---|
| About 4 mm tall | Yes | No: 5 to 9 mm for those found | Yes, if made to fit |
| Works through hair | Yes, hair parted first | Yes | Likely with hair parted; not proved here |
| Little or no gel | No | Yes | Yes, but damp |
| Sold today | Yes | Yes | No finished part found |

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| N-ELEC | Net, 9 sites plus reference and driven ground | EEG electrode | About 4 mm tall in all; through hair; little or no gel; silver chloride surface; no nickel or iron, 1 nA·m² or less (`REQ-NET-04`); at least 1 kΩ in series at the electrode (`REQ-NET-05`); soft puck, 30 Shore A, 80 to 120 g. (Note E; NP-HW-EEGNET-001) | `OI-EEGNET-01`, `OI-EEGNET-06`, `OI-EEGNET-11` |
| N-RES | Inside each electrode puck | 1 kΩ series resistor | At least 1 kΩ; no nickel layer | `OI-EEGNET-11` |
| N-STRUT | Net between sites | Struts or mesh | 0.5 mm or less; undyed PTFE or FEP, PET as fallback; blocks 8 % of light or less; passes 97 % or more; no metal film. (`REQ-NET-01`, -02, -06) | `OI-EEGNET-01` |
| N-GUARD | Around each lead | Guard conductor | Carbon-loaded, not metal (`REQ-NET-18`) | `OI-EEGNET-11` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| N-ELEC | g.LADYbird passive | g.tec | 3 mm high, 18 mm diameter, 8 mm opening | Sintered silver chloride; no electronics. Abrasive gel required, then recording gel, for under 5 kΩ; reusable, made for repeated cleaning; 120 cm cable | not seen | <https://www.gtec.at/product/gladybird-passive-tms-eeg-electrodes/> | yes | POSSIBLE. The thinnest read. Fails the low-gel wish as sold, and abrasive gel is not a home procedure. Its 8 mm opening could hold a gel or sponge insert. Metal content not stated |
| N-ELEC | g.LADYbird active | g.tec | 3 mm high, 18 mm diameter, 5 mm opening, 3.8 g with cable | Sintered silver chloride with an amplifier inside. Needs gel but no abrasion; works at higher contact resistance; reusable | not seen | <https://www.gtec.at/product/gladybird-active-tms-eeg-electrodes/> | yes | POSSIBLE as a proof that 3 mm active electrodes exist. Still needs gel. Its amplifier and maker's connector would have to be replaced and checked against `REQ-NET-04` |
| N-ELEC | Multitrode | Brain Products (EasyCap) | 3.8 mm high, 14 mm diameter, large central opening (6 mm in a search result) | Sintered silver chloride ring; passive, gel-based; cap described as robust and fast to clean | not seen | <https://www.brainproducts.com/solutions/braincap/> | yes | POSSIBLE. Same limit: needs gel. Smaller across than g.LADYbird, so it shades less light. 0.8 mm taller |
| N-ELEC | actiCAP slim and snap | Brain Products | Slim 7.5 mm typical, 8 mm at most (the same page also says 6 mm); snap 5.5 mm typical, 6 mm at most, plus a 2 mm holder; about 13 mm diameter | Active gel electrode with a silver chloride pellet | not seen | <https://www.brainproducts.com/solutions/acticap/> | yes | FAILS on height, and needs gel |
| N-ELEC | R-Net sponge electrode | Brain Products | About 16 mm high, about 13 mm diameter | Silver chloride pellet with a sponge wetted in potassium chloride solution; no gel; fastest preparation of the maker's systems | not seen | <https://www.brainproducts.com/solutions/r-net/> | yes | FAILS on height by four times. It shows that a wet sponge works without gel, which supports the insert idea below |
| N-ELEC | waveguard touch dry multipin | ANT Neuro | Soft polyurethane pins with silver chloride coating; pins of 6 and 3 mm and a flat forehead shape in one study; about 9 mm in all | Works dry through hair | not seen | <https://www.ant-neuro.com> | no (search result only) | POSSIBLE at Fp1 and Fp2 with the flat or 3 mm-pin shape. FAILS on height over hair |
| N-ELEC | TDE-210 comb | Florida Research Instruments, sold by OpenBCI | 5 mm prongs, 10.3 mm diameter, snap | About 10 uses | not seen | <https://shop.openbci.com> | no (search result only) | FAILS on height, life and probably on the metal snap |
| N-ELEC | g.SAHARA Hybrid | g.tec | 8 pins, 7 mm long; total height not stated | Conductive polymer pins; dry or with gel; amplifier in the clip | not seen | <https://www.gtec.at/product/g-sahara-hybrid-eeg-electrodes/> | yes | FAILS on height: the pins alone are 7 mm |
| N-ELEC | g.SCARABEO | g.tec | Compact moulded housing; size not stated | Active wet electrode, sintered silver chloride | not seen | <https://www.gtec.at/product/g-scarabeo-eeg-electrodes/> | yes | LEAD. Needs gel; no height given |
| N-ELEC | Drytrode | Neuroelectrics | 10 points over 1.3 cm²; height not seen | Silver chloride coating | not seen | <https://neuroelectrics.com/product-page-1/drytrode> | no (search result only) | LEAD. Ask for height |
| N-ELEC | Foretrode | Neuroelectrics | Pellet, about 0.13 cm² contact (the listing may be for another part) | Bare skin only; dry or with a little gel | not seen | <https://www.neuroelectrics.com/product-page-1/foretrode-1> | no (search result only) | LEAD for Fp1 and Fp2. Ask for height |
| N-ELEC | Flex sensor | CGX (Cognionics) | Spider-shaped soft legs | Dry, through hair; needs an amplifier at the electrode. Height not seen | not seen | <https://www.cgxsystems.com/technology> | no (search result only) | LEAD. Ask for height when pressed flat |
| N-ELEC | SoftPulse | Datwyler | Soft conductive-rubber brush or comb | No figure found. Maker offers custom shapes | not seen | <https://datwyler.com> | no (search result only) | LEAD. A maker to ask for a custom 3 mm shape |
| N-ELEC | 3 mm sintered ring with a solid-gel or saline sponge insert | Ring from g.tec or EasyCap; insert made to order | 3 to 4 mm in all | Published work reports about 5 kΩ for over 20 hours with a saline sponge, and solid gel close to paste. A pre-gelled type read 43 kΩ against 8 kΩ wet, and hair had to be moved aside | not seen | - | no (search result only) | POSSIBLE and the closest to all needs. It is a design, not a product; test on hair first |
| N-RES | Non-magnetic thin-film resistor, 0402 or 0603 | several | Surface mount without the usual nickel layer | Such parts are sold for scanners (general knowledge, not searched) | - | - | - | LEAD. A standard chip resistor has nickel under its solder and would break `REQ-NET-04` |
| N-STRUT | Fluortex ETFE mesh | Sefar | Openings 70 to 2,000 µm | To 150 °C. No skin status seen | not seen | <https://mono.ipros.com/product/detail/2000340716> | no (search result only) | POSSIBLE. ETFE is a close relative of the FEP asked for, but not the material named. Thread size and light passed not seen |
| N-STRUT | ETFE plain weave | Goodfellow | Openings 38 to 710 µm; 25 to 500 µm thick | No skin status seen | not seen | <https://www.goodfellow.com/global/etfe-plain-weave-gauze-group> | no (search result only) | POSSIBLE for samples |
| N-STRUT | MEDIFAB polyamide mesh | Sefar | Openings 5 to 20 µm; open area 1 to 14 % | USP Class VI and ISO 10993 | not seen | <https://sefar-pl.vercel.app/en/solutions/markets/medical> | no (search result only) | FAILS on open area in the listed types |
| N-STRUT | PTFE or FEP single thread, 0.5 mm or less, tied into a net | several | Thread or tube | Medical PTFE resins with USP Class VI exist. Very slippery, so knots and joints are the difficulty | not seen | <https://www.zeusinc.com> | no (search result only) | LEAD. Matches the requirement's own material |
| N-GUARD | SILBIONE LSR Select EC 70 conductive silicone | Elkem | Moulded or coated | Passed ISO 10993-5 and -10. Resistance and hardness not seen | not seen | <https://www.elkem.com/media/news-articles/new-biocompatible-electro-conductive-silbione-LSR/> | no (search result only) | POSSIBLE. Could also be the soft puck. Best skin status found for a conductive rubber |
| N-GUARD | Carbon-fibre or carbon-wire lead | several | Lead wire | Used for EEG in scanners; about 1,000 Ω per lead in one older study | not seen | <https://pmc.ncbi.nlm.nih.gov/articles/PMC2593942> | no (search result only) | POSSIBLE for the lead itself, and could supply part of the 1 kΩ. Carbon against skin drifts more than silver chloride, so use it only behind the electrode |

**What this means**

- **No electrode found does all three: about 4 mm tall, through hair, and little or no gel.** Dry parts get through hair by being long. Thin parts get through by using gel.
- **Recommended test:** 3 mm sintered rings with a small sponge or solid-gel insert at the seven haired sites, and a flat dry electrode at Fp1 and Fp2. Measure impedance on short, long and dense hair, with 80 to 120 g on the puck.
- **What is available as "sensing class":** every electrode named here is sold for recording, not for stimulation. That matches the EEG-only net. None may be used as a stimulation pad.
- **Damp inserts dry out.** The presence check must catch that before the session, not only a missing net (`OI-EEGNET-06`).

## 14. Stimulation pads

The 25 cm² size is provisional. The safety limit divides by that area, so a pad that touches with less than its declared area is the unsafe case. By calculation, 2 mA for 30 minutes through 25 cm² is 144 mC/cm², against the limit of 150, so there is almost no room for a dry edge.

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| P-PAD | On the head, outside the shell lattice | Stimulation pad, 25 cm² | 0.1 to 2 mA direct current; up to 1 mA alternating on T1; wetted area never below the declared area; pad identity; skin tests ISO 10993-5 and -10. Material, shape and life not set. (Note F F3; NP-ART-001 A18) | `OI-ART-11`, `OI-MMSOCK-11` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| P-PAD | Sponstim 25 | Neuroelectrics | Round sponge, 25 cm², carbon-rubber core | Used with saline; 100 hours of stimulation stated; nickel-plated brass pin | not seen | <https://neuroelectrics.com/product-page-1/sponstim> | no (search result only) | GOOD on reported figures for area and life. Made for this use. Skin status not seen; the sponge must be wetted right each time |
| P-PAD | UltraStim USXPB5050 | Axelgaard | 5 × 5 cm, self-adhesive gel | Two gel layers over a patterned conductive film that spreads the current | not seen | <https://www.orthocanada.com/documents/2019-pdfs/AMC_Electrode_Guide.pdf> | no (search result only) | POSSIBLE on bare skin only. Gel does not work through hair. Direct-current use not seen: these are sold for pulsed muscle stimulation |
| P-PAD | PALS 895220 | Axelgaard | 5 × 5 cm, self-adhesive gel | Stainless conductive fabric, two gel layers | not seen | <https://mms.mckesson.com/product/1177217/Axelgaard-Manufacturing-895220> | no (search result only) | POSSIBLE for alternating current on bare skin. Direct current through stainless steel can corrode it (general knowledge) |
| P-PAD | 5 × 5 cm rubber electrode with sponge pocket | neuroConn, Soterix Medical and others | Square rubber and saline sponge | Common in published studies. Product pages not found | not seen | <https://www.soterixmedical.com> | no (search result only) | LEAD. Get the product sheets |
| P-PAD | Carbon-rubber electrode, bare | TOP-RANK | Various | Under 10 Ω·cm; 50 to 60 Shore A; claims ISO 10993-5 and -10 | not seen | <https://www.etop-rank.com/electrode-pad/body-part/carbon-rubber-electrodes.html> | no (search result only) | POSSIBLE as the core. The listing gives two resistance figures that do not agree |
| P-PAD | Custom core in SILBIONE LSR Select EC 70 | Elkem | Moulded to any shape | Passed ISO 10993-5 and -10 | not seen | <https://www.elkem.com/media/news-articles/new-biocompatible-electro-conductive-silbione-LSR/> | no (search result only) | POSSIBLE. Lets the pad, its connector and its identity part be one moulding |

**What this means**

- **A round pad is the better shape.** It has no corners for current to crowd at (general knowledge).
- **Saline spreads.** Too much wets hair outside the pad and enlarges the area; too little shrinks it. Only the second is unsafe under the current limit, but both change the dose. A visible fill mark or a pre-wetted pad would help.
- **Never use an adhesive muscle pad for direct current** until its maker says it is allowed.
- **The pad needs a specification before it needs a supplier** (`OI-ART-11`).

## 15. Fan, fasteners, strain relief and USB-C

The hub has no environmental rating yet (`OI-HTOOL-03`), so candidates that are sealed are marked, not required.

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| F-FAN | Hub | Fan | Speed signal and speed control; size, airflow and noise not set; 30-micron foam filter; hub heat about 1.8 W of converter loss plus electronics. (Note A; note G1) | `OI-HTOOL-04`, `OI-HTOOL-11` |
| F-QTR | Hub lid, 2 places | Quarter-turn captive fastener | Stays with the lid; Southco or equal. Load and cycles not set | `OI-HTOOL-01` |
| F-SCREW | Near fluxgates, coil site and tiles | Non-magnetic screws | Non-magnetic; sizes not set | `OI-UPG-05` |
| F-USB | Hub | USB-C receptacle | 20 V 3 A for T1; 5 A for T2, so fit the 5 A part now; USB 2.0 High-Speed data only; no brand limits on chargers. (Note A) | `OI-PWRSRC-18`, `OI-PWRSRC-10` |
| F-CABLE | Hub to charger | USB-C cable | E-marked for 5 A (T2); must pull free without tipping the wearer | `OI-PWRSRC-18` |
| F-RELIEF | Hub wall, accessory leads | Strain relief | Pull and bend figures not set | `OI-HTOOL-01` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| F-FAN | CFM-4010B-050-195-22 series | Same Sky | 40 × 40 × 10 mm, 5 V | Speed output and speed control options; one 6,500 rpm variant is 25.1 dBA | not seen | <https://www.sameskydevices.com/product/thermal-management/dc-fans/axial-fans/cfm-4010b-050-195-22> | no (search result only) | POSSIBLE. The only one found with both signals. Confirm which suffix carries them, and the variant that the noise figure belongs to |
| F-FAN | MB40100V2-0000-A99 | Sunon | 40 × 40 × 10 mm, 5 V | About 7 CFM; 5,800 rpm; 27 dBA; 0.9 W | not seen | <https://uk.farnell.com/sunon/mb40100v2-0000-a99/fan-40x40x10mm-5vdc-7cfm-27dba/dp/1824255?st=1824255> | no (search result only) | POSSIBLE on size and flow. This suffix is likely two-wire, without speed signals; ask for the variant that has them |
| F-FAN | MF40100V1-10000-A99 | Sunon | 40 × 40 × 10 mm, 5 V, ball bearing | 27.3 dB | not seen | <https://www.buerklin.com/en/p/sunon/axial-fans/mf40100v1-10000-a99/90B573/?view=GRID> | no (search result only) | POSSIBLE. Same question. Ball bearings tolerate any mounting angle better (general knowledge) |
| F-QTR | NYLATCH NY-N6 | Southco | Plastic, push to fasten, quarter turn to release | Reusable; no separate receptacle; slot or wing head | not seen | <https://southco.com/en_gb_int/NY-N6> | no (search result only) | GOOD on reported figures. Non-metal. Load and cycles not seen |
| F-QTR | DZUS D1 and D2 plastic studs and retainers | Southco | Plastic stud, small retainer (size 3.5) | Sold for light duty in volume | not seen | <https://shop.southco.com/en_us/d1-004-050-030> | no (search result only) | POSSIBLE |
| F-QTR | DZUS small steel stud | Southco | Steel | 440 N working load | not seen | <https://southco.com> | no (search result only) | POSSIBLE only if the hub is not mounted near the fluxgates |
| F-SCREW | PEEK machine screws | several, including McMaster-Carr and Accu | M2, M2.5 and up | One seller's sheet: M2 breaks at 165 N; twists off at 0.071 N·m, tighten to half of that | not seen | <https://cdn.shopify.com/s/files/1/0544/4557/2291/files/PEEK_Fastener_Data_Sheet_1d22fc41-ed11-42cc-a80e-2098a4fc5fea.pdf> | no (search result only) | GOOD for light joints. Non-magnetic and insulating. Not for joints opened often |
| F-SCREW | Titanium screws with brass inserts | several | M2 to M3 | Titanium and unplated brass are non-magnetic (general knowledge). Not searched in detail | not seen | - | no (search result only) | LEAD for joints that carry load |
| F-USB | IPX8 USB-C receptacle | TE Connectivity | Board mount | 5 A, 100 W; 10,000 cycles; data to 10 Gb/s | not seen | <https://www.mouser.ca/te-ipx8-waterproof-usb-type-c-receptacle> | no (search result only) | GOOD on reported figures. Covers T1 and the 5 A of T2 |
| F-USB | 202410 mid-mount receptacle, IPX8 | Molex | Mid-board mount, 24 contacts | 5 A at up to 48 V; up to 10,000 cycles for the family. A USB 2.0 top-mount part with the same rating exists | not seen | <https://www.content.molex.com/dxdam/c9/c924179b-a897-4f79-a5ae-cfdc94fc73cb/987651-4081.pdf> | no (search result only) | GOOD on reported figures as second maker. The USB 2.0 version is the closest match to the need |
| F-USB | DX07 waterproof receptacle | JAE | Board mount | 5 A; 10,000 cycles | not seen | <https://www.elektormagazine.com/news/jae-waterproof-usb-type-c-receptacle?view=print> | no (search result only) | GOOD on reported figures as third maker |
| F-USB | Waterproof USB-C line, mid-mount | Amphenol | Mid-mount and others | 20 V, 5 A; IPX2 to IPX8 by model | not seen | <https://www.mouser.in/en/new/amphenol/amphenol-waterproof-usb-type-c/> | no (search result only) | POSSIBLE. USB 2.0 version not confirmed |
| F-CABLE | 240 W USB-C cable with side screws, S2CEPR2M-USBSL | StarTech | 2 or 3 m, silicone and braided jacket, 4.7 mm diameter | 5 A, 48 V, e-marked. Bend and insertion figures disagree between listings | not seen | <https://startech.com/en-us/cables/s2cepr3m-usbsl-cable> | no (search result only) | POSSIBLE with its screws removed. FAILS with them fitted: a locked plug passes a snag to the head |
| F-CABLE | Plain 5 A e-marked USB-C cable, soft jacket | several | Straight or right-angle plug | Not searched in detail | - | - | - | LEAD. A plain plug pulls out by itself, but no pull-out force was read |
| F-CABLE | Magnetic breakaway USB-C adapter | several | Adapter | A magnet at the hub, and open contacts; outside the USB rules (general knowledge) | - | - | - | FAILS. Do not use |
| F-RELIEF | Snap-in bushing or moulded boot | Heyco, icotek and others | By cable diameter | Not found in the searches made | - | <https://www.heyco.com> | no (search result only) | LEAD. A moulded boot is made with the cable, so set pull and bend figures first |

**What this means**

- **USB-C is not a risk.** Three makers have 5 A sealed parts. Buy the USB 2.0 version, because the hub's data speed is High-Speed only.
- **Choose the fan by its signals first.** Without a speed signal the hub cannot tell that the fan has stopped.
- **Measure noise in the helmet.** 25 to 27 dBA is a maker's figure in free air, and the fan sits near the ears of someone listening to quiet audio.

## 16. Flex and rigid-flex suppliers

These are makers and published limits, not parts. The bend figures below are calculated from the common rules that searches returned, for the thicknesses in our documents.

| Part | Thickness, mm | Radius at 6 times | Radius at 10 times | Our limit | Result |
|---|---|---|---|---|---|
| Tail, bent once | 0.20 | 1.2 mm | 2.0 mm | 12.5 mm | Large margin |
| Tail, bent often | 0.20 | - | Often 100 times, 20 mm (general knowledge) | 25 mm | Passes |
| Rigid board area, 0.80 mm | 0.80 | Not allowed to bend | Not allowed to bend | Follows the dome | Rigid parts must be small flats joined by flex |

### Slots

| Slot | Where | Function | Requirement and source | Open item |
|---|---|---|---|---|
| R-BOARD | Seven controller boards | 4-layer rigid-flex, laminated into a moulded bowl | 0.80 ±0.08 mm; parts to 1.45 mm high; survives lamination or moulding; can be tested before it is fixed for good. (Note C; NP-DRV-SHELL-002 §3.2, §7 to §8) | `OI-SHELL2-04` |
| R-TAIL | Seven tails | Flex tail, 14 conductors | 0.20 mm; bend at least 12.5 mm once, 25 mm moving; none within 5 mm of a joint; loop area 25 mm² or less, so 0.2 mm or less between feed and return | `OI-SHELL2-02` |
| R-TILE | Tile | Tile flex circuit | 24 V at 1.04 A; bonds to the silicone window | `OI-HEXTILE-12` |

### Candidates

| Slot | Candidate | Manufacturer | Form and size | Key figures against requirement | Lifecycle, if seen | Page | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| R-BOARD | Rigid-flex service | Cicor | Rigid-flex and 3D moulded circuits | Offers both the board and moulded interconnect. No limit read | not seen | <https://www.cicor.com> | no (search result only) | LEAD. One of few makers with both skills |
| R-BOARD | Rigid-flex service | Würth Elektronik | Rigid-flex and semi-flex | The one limit read is for semi-flex: 4 mm least radius with one copper layer in the bend | not seen | <https://www.we-online.com/files/pdf1/design-rules-semiflex-cbt-en-v1.pdf> | no (search result only) | LEAD. Semi-flex bends once only and suits a formed board, but one copper layer cannot carry a 13-conductor bus and its return |
| R-BOARD | Rigid-flex service | Epec | Rigid-flex | At least 3 mm of flex between rigid parts; warns that a bend made only once can still crack | not seen | <https://cdn.hackaday.io/files/1644617036299424/Common-Rigid-Flex-PCB-Design-Flaws.pdf> | no (search result only) | LEAD. The 3 mm limit is useful for the board layout now |
| R-BOARD | Low-volume rigid-flex | PCBWay, JLCPCB | Prototype service | JLCPCB gives general guidance that more layers in a bend need a larger radius | not seen | <https://jlcpcb.com/blog/rigid-flex-circuit-guide> | no (search result only) | POSSIBLE for the first boards. Not a medical production source; quality papers not checked |
| R-BOARD | Flex formed with heat into a curved shape | makers of thermoformed flex | Polyimide base | About 10 times thickness for one copper layer; layers should be one material family | not seen | <https://resources.altium.com/p/how-thermoformed-flex-pcbs-are-designed-and-fabricated> | no (search result only) | POSSIBLE for tails and joining strips. A double curve such as a dome cannot be formed from flat film without cuts or wrinkles (general knowledge) |
| R-BOARD | Moulding plastic over the finished board | in-mould specialists | Injection moulding | Studies have moulded over copper on polyimide at 280 °C melt. One protected ordinary boards by keeping mould pressure near 1 MPa | not seen | <https://www.ncbi.nlm.nih.gov/pmc/articles/PMC9611355/> | no (search result only) | LEAD, with high risk. PBT melts above solder's melting point, so parts could float. Bonding a tested board into a finished bowl is safer |
| R-TAIL | Flex tail, 2 layers | Any flex maker above; Minco | Polyimide | 0.20 mm and 14 conductors are ordinary (general knowledge) | not seen | <https://www.minco.com> | no (search result only) | POSSIBLE. No special limit found |
| R-TILE | Polyimide flex with thick copper | Any flex maker above | Polyimide | Silicone bonding is the special step, and no maker was found offering it | not seen | - | no (search result only) | LEAD |

**What this means**

- **The rigid parts must be flat islands.** A 0.80 mm board does not follow a dome. One small island per tile, with 3 mm or more of flex between, is the shape the published limits allow.
- **Fix the board in after moulding.** Test each board first, then bond it. A failed board in a moulded-over bowl scraps the bowl.
- **Largest board size was not found for any maker.** It decides whether a six-tile board can be made in one piece. Ask this first.

## 17. Sites that could not be opened

A second session opened www.mill-max.com, www.harwin.com, www.neograf.com, www.theglobalgraphenegroup.com, www.gtec.at and www.brainproducts.com, so they are no longer listed. www.hirose.com is now allowed by the network, but the site itself refused (error 403). content.harwin.com, which holds Harwin's datasheets, is blocked by the network rules. No other route was tried after a refusal.

| Result | Sites |
|---|---|
| Blocked by this session's network rules: connectors | content.harwin.com, www.smithsinterconnect.com, www.ingun.com, www.ptr-hartmann.com, www.samtec.com, www.te.com, www.molex.com, www.amphenol-cs.com, www.yokowo.com, www.cfeconn.com, www.pogopin.com, www.everett-charles.com, www.lemo.com, www.fischerconnectors.com, www.odu-connectors.com, odu-usa.com, www.rosenberger.com, www.jae.com, www.gct.co |
| Blocked: magnets, latches, springs, dial, fasteners, strain relief | www.kjmagnetics.com, www.supermagnete.de, www.arnoldmagnetics.com, www.duramag.com, www.boafit.com, www.southco.com, www.leespring.com, www.pemnet.com, www.icotek.com, www.heyco.com |
| Blocked: heat films and pads | www.neotech.com, www.panasonic.com, industrial.panasonic.com, na.industrial.panasonic.com, www.kaneka.com, www.kaneka.co.jp, www.graftech.com, www.dexmet.com, www.tglobaltechnology.com, www.fujipoly.com, www.laird.com, www.henkel-adhesives.com, www.3m.com, www.sekisui.com, www.nitto.com, www.we-online.com, www.wurth.com |
| Blocked: silicones, plastics, laminates | www.dow.com, www.wacker.com, www.elkem.com, www.avantorsciences.com, nusil.avantorsciences.com, www.covestro.com, www.basf.com, www.sabic.com, www.toraytac.com, www.hexcel.com, www.sigmaaldrich.com |
| Blocked: shielding | www.magnetic-shield.com, www.mushield.com, www.vacuumschmelze.com, www.statex.de, www.swift-textile.com, www.lessemf.com, www.schaffner.com, www.shieldextrading.net, www.parker.com, www.bal-seal.com, www.balseal.com, www.leadertechinc.com, www.gtweed.com |
| Blocked: electrodes and pads | www.wearablesensing.com, www.wearable-sensing.com, www.antneuro.com, www.ant-neuro.com, www.easycap.de, www.neuroelectrics.com, www.cgxsystems.com, www.openbci.com, shop.openbci.com, www.florida-research-instruments.com, www.dattsys.com, datwyler.com, www.idunguardian.com, www.spesmedica.com, www.bio-medical.com, www.biopac.com, www.soterixmedical.com, www.neurocaregroup.com, www.axelgaard.com |
| Blocked: fans, flex, sellers | www.sunon.com, www.sanyodenki.com, www.nmbtc.com, www.delta-fan.com, www.epectec.com, www.pcbway.com, www.taiflex.com, www.minco.com, www.tekscan.com, www.cicor.com, www.mouser.com |
| Reached, but the site refused | www.digikey.com, www.hirose.com |

Other sites named in the tables came from later searches and were not tried.

## 18. Next steps

1. Decide the tile seat, the number of contact heights, the force band and the pitch before any contact is ordered (`OI-SHELL2-12`).
2. Ask Mill-Max about spring 72 pins at 2.00 mm pitch; read Harwin datasheet C056XX; ask NeoGraf and Global Graphene Group for the highest electrical conductivity. Set the boss mating count (`OI-SVC-15`).
3. Order samples and measure: film conductivity and sheet resistance; clear silicone at 660, 808, 830 and 1064 nm; magnet pull at a 0.5 mm gap.
4. Build three trial electrodes and test them on hair.
5. Ask roll coaters about palladium, and shield makers about a formed, annealed bowl.
6. Ask flex makers for their largest rigid-flex size and whether they bond boards into a shell.
7. State the missing numbers in section 3, item 8.

## 19. Parts the one-shell helmet added

None of these was searched for in detail. **Still with no part:** the 68-way flex connector between the wiring node and the head board, the detachable joints of the goggles and ear cups, the shell's heat insert, and the cap spring. The contact spacer is plain 1.0 mm FR4, 8.6 × 18.2 mm, cut by any board maker. The heat post's aluminium form is a new row in slot T-POST, and its spring has the new slot T-SPRING:

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| T-POST | Aluminium post, 13 mm, with a sliding 15 mm cap | Made to order | 13 mm solid post, 15.3 mm long, 3 N spring | 3.93 K/W with a tapered plate and a 20 mm shell insert (calculated, structure.md §4); 7.1 g a tile | not seen | - | - | POSSIBLE. Not tested. 4.53 K/W, a miss, if three thin layers are 50 % worse |
| T-SPRING | Cap spring | none found | Stacked wave spring is the likeliest form | No stock part was found. A round-wire coil would have one or two turns and tilt | - | - | - | NONE in stock. Ask a wave-spring maker for a quote |

### Slots

| Slot | Board | Function | Requirement and source | Open item |
|---|---|---|---|---|
| K-CABLE | Head board and off-head unit | Head cable connector, 14 contacts and shield | Break-away at the head on a straight pull, force for Safety; 2.1 A over two contacts (4.2 A if one opens on T2 at 100 W); keyed; touch-safe on the cable half; not USB-C. (split-architecture.md §4.1, §4.4) | `OI-HUB-C19` |
| H-LEAF | Tile, two a tile | Catch leaf | 12 × 12.1 mm, 1.2 mm thick at the root and 0.5 at the tip; 1.1 % strain; 100 swaps and more; non-magnetic. (structure.md §3) | `OI-SVC-15` |
| F-RIM | Socket frame to shell rim | Rim screw and bonded insert, 12 a helmet | M3; non-magnetic; 125 N on the worst one in a 200 g drop, assumed. (structure.md §2) | `OI-UPG-05` |

### Candidates

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| K-CABLE | MEDI-SNAP, 14 contacts, break-away | ODU | Round plastic, size not read | 4 A for one contact; 5,000 matings | not seen | <https://odu-connectors.com> | no (search result only) | POSSIBLE. Release force, shield contact and touch safety to be asked |
| K-CABLE | Freedom LP360, 7 contacts | Fischer Connectors | Low round plug | Mates at any angle | not seen | <https://www.fischerconnectors.com> | no (search result only) | FAILS. Seven contacts, and 14 are needed |
| H-LEAF | Acetal (POM) moulded leaf | several | Moulded to our drawing | Known for spring clips (general knowledge). Not searched | not seen | - | - | LEAD. Creep under a steady hook load and cleaning agents to be checked |
| F-RIM | Titanium M3 screw with a titanium or brass insert | several | M3 | Non-magnetic (general knowledge). Not searched in detail | not seen | - | - | LEAD |
