# Hardware design work plan

**Status:** stage 1 started 2026-12-26 on the principal's go-ahead.
Working file, not a controlled document. Written 2026-12-25 against `main` at `b24d0dc0c`, updated 2026-12-26.

## 1. What you will get

| Output | Format |
|---|---|
| Circuit boards | KiCad schematic and layout, Gerbers, PDF or SVG drawings, STEP model of each populated board |
| Mechanical parts | CAD built from scripts (CadQuery), exported as STEP, with 2D drawings of key dimensions |
| Parts lists | One master list, plus one per assembly (CSV): part number, quantity, status, source |
| Fit report | Every clash, gap and tolerance result, with pictures |
| Decision list | Every placeholder used, and who or what must settle it |

**These will be provisional designs, not files to send to a factory.** The documents do not yet
support release: no board has a complete specification, and no 660 or 808-830 nm LED is selected. Each
output is marked with one of these levels:

- **Envelope:** the size and connections are right enough to check fit.
- **Provisional:** a complete design that uses labelled placeholder choices.
- **Ready for engineer review:** no placeholders left. A qualified engineer must still check it before fabrication.

## 2. Findings that shape the plan

1. **The socket map does not leave room for the tiles.** A tile is 40 mm across, so neighbouring centres should
   be about 40 mm apart. In `hardware/np_socket_map_v1.json` every one of the 80 sockets has a neighbour closer
   than that; 65 pairs are under 35 mm, and the worst pair (76 and 80, at the rear) is 19.3 mm.
   `NP-HELMET-GEOM-001` §2 says 40 mm on the surface everywhere. Surface curvature cannot explain a gap this
   large at the front and rear. The map is provisional (`REG-1`), but 80 tiles may not fit. This is checked first,
   because the shell, clamps and wiring all depend on it.
2. **The best-specified boards are the cluster controller and the tile driver.** The hub has an interface
   description but no schematic-level design. The goggle driver and the EEG board in the rear of the helmet have
   almost nothing written.
3. **The existing CAD parts list is partly out of date.** For example, sockets now have 20 contacts and the light-sensor
   amplifiers have moved off the tile. It will be corrected against the current documents.
4. **Half of the review is done.** Hub (A), controller and wiring (C) and accessories and T2 hardware (F) are complete.
   Tile (B), mechanical (D) and EEG (E) stop partway.
5. **Helmet size is not settled.** The principal's requirement (2026-12-25) is that the helmet fits at least 75% of adult
   heads, and it may be made larger to do so, taking into account how size and shape affect each modality. A larger shell
   would also give the tiles more room, so size and tile layout are studied together.
6. **Two hub wiring problems must be solved before the hub and controller schematics** (recorded in #1591). Several safety
   processor pins are assigned twice (`OI-SWCI-58`), and the signal that permits light therapy has no wire to
   the cluster boards (`OI-HUB-C25`).

## 3. Stages

Each row is a separate sub-session with its own context. It reads only its own sources, writes its results to files,
and returns a short summary. This session only coordinates, checks results and reports to you.

### Stage 1: finish the documentation review

| ID | Work |
|---|---|
| R1-R2 | Finish the notes for tile and socket (B) and mechanical (D) |
| R3 | Finish the EEG note (E), and establish how tight the electrode fit must be: contact force, allowed gap and movement, hair, and what the tile design can deliver |
| R4 | New note: goggles, which no review covers yet |
| R5 | Size and layout study: which share of adult heads the current shell fits, how large it must be to reach 75%, how many real 40 mm tiles fit on that surface, and what each option does to each modality. Includes the open question of a flexible inner mesh for parts that need snug contact, such as EEG |
| R6 | Options for the safety processor pin clash (`OI-SWCI-58`). The other hub wiring problem, `OI-HUB-C25`, is recorded as decided on branch `main-9pbu0f`: a 13th wire in each controller tail carries the light-therapy permit (234 hub pins, 260 provisioned). Designs use 13 once that branch is merged |

### Stage 2: parts and shared design basis

| ID | Work |
|---|---|
| P1 | One file of shared dimensions, voltages, pinouts and connector positions that every later sub-session reads |
| P2 | Master parts list, with candidate part numbers from manufacturer datasheets |
| P3 | Power, heat and connector-pin budgets for the whole helmet |

**Checkpoint 1: you review the parts list, the helmet size and layout options, the hub wiring options and the placeholder choices.**

### Stage 3: circuit boards

| ID | Board | Expected level |
|---|---|---|
| B1 | Cluster controller and its flex tail (18 per helmet) | Provisional |
| B2 | Tile driver board and the LED flex for tile types T1-A and T1-C | Provisional, placeholder LEDs |
| B3 | Hub main board: schematic first, then placement and layout | Provisional schematic; layout as far as it can be made to pass checks |
| B4 | EEG board, and the T1-B electrode tile | Envelope or provisional, depending on the EEG fit analysis (R3, R5) |
| B5 | Goggle driver and lens LED flex | Envelope |
| B6 | Small boards: blanking-plug insert, status lights, latch sensors, nasal tip, VNS clip | Envelope |

### Stage 4: mechanical CAD

| ID | Parts | Expected level |
|---|---|---|
| M1 | Inner and outer bowls, built from the measured surface and documented layer thicknesses | Provisional |
| M2 | Tile shell, socket body, gaskets, blanking plug | Provisional; contact heights are placeholders |
| M3 | Cluster clamp plates and levers, rim latches, rear connector boss | Envelope |
| M4 | Hub enclosure and port covers | Provisional |
| M5 | Goggle frame, lens rim and arms | Provisional where documented, otherwise envelope |
| M6 | Audio cups, nasal probe, VNS clip, wings, fit frame | Envelope |

Stages 3 and 4 run side by side and swap board outlines and connector positions through the P1 file.

**Checkpoint 2: you review the first boards and the helmet model.**

### Stage 5: fit checks

| ID | Work |
|---|---|
| F1 | Full assembly: automatic clash check between every pair of parts, boards included |
| F2 | Layer stack, tolerances, flex bend radius, cable routes, connector mating, clamp travel, tool access |
| F3 | The chosen head-size range (at least 75% of adults), clearance to ears and goggles, total mass and balance |

Clashes go back to the board or part that owns them, then the checks run again.

### Stage 6: what else is needed

| ID | Work |
|---|---|
| X1 | Circuit simulation of LED drive, light-sensor amplifier, 24 V supply and safety cutoffs |
| X2 | Safety review: the safety processor owns every stimulation enable line, and each cutoff works with no software |
| X3 | Heat check of the tile, the gap between bowls and the hub |
| X4 | Manufacturability check of every board and moulded part |
| X5 | Independent review by a sub-session that did not do the design |
| X6 | Test-article plan: what to build first, and which open question each article answers |

**Checkpoint 3: you review the full package and the decision list.**

## 4. Working rules

- At most four sub-sessions run at once. Past runs used roughly 200,000-460,000 tokens per review agent, and larger
  groups used up the shared usage window.
- Every sub-session saves as it goes, so a stopped one can resume.
- Locked decisions and safety limits are followed as written. If a design cannot meet one, it is reported, not adjusted.
- A placeholder is always labelled, listed, and tied to its open item. It never becomes a project decision.
- No cost or price figures are produced (`OI-COST-10`).
- Files go under `hardware/design/` (`review/`, `basis/`, `boards/`, `cad/`, `fit/`). The repository has no rule yet
  for controlling CAD and board files; one is needed before any release.
- Work is committed to one branch. No pull request is opened unless you ask.

## 5. Tools

Tested in the cloud container: KiCad 7 created a small board, passed its design rule check, and exported Gerbers
and STEP. CadQuery exported a STEP part. The head scan opens.

Known limits:

- KiCad 7's command line has no electrical rule check for schematics, so another checker is needed (SKiDL is a candidate, untested).
- No automatic router has been tested. Dense boards, the hub above all, may end up placed but only partly routed.
- Five part suppliers' sites are now allowed. LCSC and ams OSRAM answer; DigiKey refuses automated requests, so its data
  may have to come from the manufacturers.

## 6. Decisions taken (the principal, 2026-12-26)

| # | Question | Answer |
|---|---|---|
| 1 | Home (T1) or Pro (T2) first? | **Home first.** The T2 connector positions the documents already require are reserved |
| 2 | How is the work split? | **Sub-sessions.** Labelled placeholders for open choices are used as proposed in section 4 |
| 3 | Which EEG approach? | **Electrodes in the tiles, as a working assumption for now.** It can change, depending on the analysis of how tight a fit to the skull the electrodes need (R3 and R5). `OI-EEGNET-01` stays open |
