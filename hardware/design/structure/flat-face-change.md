# Flat face, 16 mm sockets and one key

**Status:** Working draft, 2026-12-29. Not a controlled document. Nothing has been printed or measured.

**Basis:** the decision "One module for every socket" (the principal, 2026-12-29) in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8, and [module-shape.md](../module-shape/module-shape.md) §9. Figures come from [structure.json](structure.json) and [results.json](../cad/test-piece/results.json).

**In short:** 16 mm works for the home light module. It cannot be shown for the Pro laser module, which has no design. Every module is moulded 16 mm deep, with no spacer. One cut corner is the key. The helmet grows by 4 mm in length and breadth and by about 60 g.

## 1. What changed

| Item | Before | Now |
|---|---|---|
| Module and seat faces | Flat in these drawings; curved at 87 mm in the controlled documents | Flat, both |
| Module depth, every type | 14 mm | 16 mm |
| Light face, LEDs, light board, catch, seal | | **Not moved** |
| Back, contacts, driver board, post end, frame floor, shell | | 2 mm further out |
| Key | None drawn | One corner cut flat |
| Hub of the heat plate | 1.3 mm | 1.7 mm |
| Module depth of Pro and home | Not settled | The same. No spacer |

**The key.** One corner of the module is cut flat, 20.6 mm from the middle, over the whole depth. That corner of the pocket is filled in at 20.9 mm. The cut is 8.6 mm wide. It lies a quarter turn from the contacts and clear of both catches. A small raised dot on the frame's skin marks it for the finger. All sockets look the same.

- The seal runs round the cut corner. No LED moves.
- **A wrong turn stops at the mouth.** Even leaning by 20°, with all play used, the contact pads stay at least 5.1 mm short of the pins.
- At 45 N on a wrong turn, the key wall sees 18 MPa. The module's own corner starts to yield at about 128 N, and the socket breaks at about 333 N. These are calculated.

## 2. Before and after

| Figure | Before, 14 mm | Now, 16 mm |
|---|---|---|
| Outside of the helmet, length × breadth × crown, mm | 266 × 220 × 171 | 270 × 224 × 173 |
| Outside area, cm² | 1,109 | 1,145 |
| Scalp-side face to outer skin, mm | 25.0 | 27.0 |
| Listed parts, 20 modules, with goggles and cups, g (likely range) | 2,040 (1,930 to 2,260) | 2,100 (1,990 to 2,320) |
| Listed parts, 20 modules, without them, g | 1,840 | 1,910 |
| Listed parts, 34 modules, with goggles and cups, g | 2,260 | 2,340 |
| Home light module in use, g | 19.7 | 21.0 |
| Blank cover, g | 4.0 | 4.2 |
| Frame, g | 229 | 240 |
| Heat path, light board to shell, K/W (target 4.29) | 3.94 to 3.95 | 3.93 |
| Heat path if three layers are half as bad again, K/W | | 4.53, misses |
| Post length, mm | 13.7 | 15.3 |
| **Face, design figures,** worst six of 20 modules, 25 °C and 30 °C room ([thermal.md](../checks/thermal/thermal.md)) | 39.4 and 42.5 °C | 39.2 and 42.3 °C |
| The same in my mesh | 39.1 and 42.2 °C | 39.0 and 42.1 °C |
| Contact travel: nominal, by root sum of squares, worst, mm | 0.81, 0.55 to 1.02, 0.31 to 1.26 | The same |
| Hook to module back, mm, still held to ±0.10 | 11.25 | 13.25 |
| Tilt of a loose module | 2.9° | 2.5° |
| Catch margin at a 200 g drop | 1.6 | 1.6 |

The 60 g or so is: shell and its layers 18, plate 12, frame 11, posts 11, module and blank walls 8.

**Total mass is about 2,150 g, not 2,100.** The rows above are listed parts. [lighter-2.md](../lighter-2/lighter-2.md) §2 found 59 g of small parts missing from the list and 6 g listed twice. The same 53 g belongs on the 14 mm column.

**The 42 °C limit is unchanged and is still missed in a 30 °C room.** That was so before. The miss is now 0.3 °C, not 0.5.

**Flatness needed.** The floor and board under the contacts must be flat within 0.05 mm. Nothing is spare at worst case (0.056). The wall the seal runs on must be straight within 0.15 mm. The rest of the floor needs no figure. An 87 mm dome on a flat floor would stand off by 0.47 mm across the contacts, so **module and seat must change together**.

## 3. Conflicts found

1. **16 mm has no sum behind it.** It is the top of the "12–16" range in NP-HELMET-GEOM-001 §2.
2. **The laser module.** It has no layout, and its heat is the greater doubt: 19 to 21 W through 3.93 K/W is over 70 °C of rise (`OI-PWR-05`, `OI-SINK-08`). More depth does not cure that.
3. **T1-B's sprung electrode pods do not fit in 16 mm.** This folder puts electrodes in the soft net. The controlled documents still show pods on 25 mm springs.
4. **The hook-to-back size grew by 2 mm but its ±0.10 did not.** If the error grows with length, to ±0.12, the worst contact travel is 0.29 against 0.30 wanted.
5. **A flat module's corners stand further from the head than its middle.** Contact with the skin is by the soft net and bezel, not checked again here.

## 4. Controlled clauses a formal change would have to alter

None of these was edited. Line numbers are of today's files.

### The curve: R_m = 87 mm and `CURV-1`

| Document | Place | What it says now |
|---|---|---|
| `docs/np_hex_zm_001.md` (NP-HEX-ZM-001) | Summary, line 69; §3, lines 94 to 98 | Option A is a median-curved module; curvature fixed at 87 mm |
| | §3.1, table and the `CURV-1` block, lines 140 to 175 | 3.1 mm dome, 1.04 mm worst mismatch; seat and contacts carry the same curve; Option B relies on it |
| | §5.4a, lines 1169 to 1190 | Single-tile dome in the cluster table. The cluster figures follow the head, so check them, do not drop them |
| `docs/np_hex_zm_isa.md` | Lines 43, 83, 106 (ISC-3), 384 | Curvature and Option A |
| `docs/np_helmet_geom_001.md` (NP-HELMET-GEOM-001) | §1, line 49; §2, line 110 and the socket wall row | 87 mm median; median-curved module |
| `docs/np_drv_shell_002.md` (NP-DRV-SHELL-002) | §5.1.6, `REQ-SKT-01`, lines 924 to 933 | Contact datum is curved |
| | §5.1.6a, lines 944 to 1040 | Contact layouts compared on the curve; 0.471 mm across 18 mm |
| | §11, `SH2-DRC-08`, line 1890 | Contact test "on a CURVED pair" |
| | `OI-SHELL2-12`, line 1936 | Same test |
| `docs/np_hw_hextile_001.md` (NP-HW-HEXTILE-001) | Line 36; §2, R-1, line 475 | Module cap radius 87 mm |
| | §7.3, line 950; §8.2.1, line 1238 | Curvature left over at the contacts; 2.33 mm dome over the arm |
| `docs/np_hw_hub_001.md` (NP-HW-HUB-001) | Lines 494 to 504 | Repeats the 87 mm and 3.1 mm |
| `docs/np_emc_cav_001.md` (NP-EMC-CAV-001) | §8.8, lines 1255 to 1280; `OI-EMCCAV-15`, line 1368 | Says "the module surface is not flat" and **withdrew the item on that ground**. With flat modules the gaps do widen, so its withdrawal must be looked at again |

**Logs and code that repeat it:** `docs/reference/np-emc-cav-001-revision-history.md` Rev 13 and `docs/status/completed-decisions.md` lines 294 and 295 are history: add a new entry, do not rewrite. `scripts/create_np_db_005.py` lines 341, 827, 828 and 911 write a controlled document. `scripts/check-cavity-q.ts` lines 339 and 1085 check the 23.09 mm edge against the curve. `scripts/pbm-optical-psf.ts` line 28 is about the head, not the module, and stays.

### The depth

| Document | Place | What it says now |
|---|---|---|
| `docs/np_helmet_geom_001.md` | §2, L1 row "Module seated body depth", ±0.3 | 12–16 mm. Would become 16, with a tolerance that suits the contacts |
| | §2, socket wall, L1 subtotal (~18–22) and stack totals | Follow from it |
| `docs/np_drv_shell_002.md` | `OI-SHELL2-09`, line 1933 | Already lists the L1 module depth as an update it needs |

### The key, seal and catch

| Document | Place | What it says now |
|---|---|---|
| `docs/np_hex_zm_001.md` | §4a, lines 492, 789 and 851 | Orientation-only key, no type key. **The new key agrees.** Its shape is not stated |
| `docs/np_tool_hextile_001.md` (NP-TOOL-HEXTILE-001) | F-TH-01 and `THEX-MDR-02`, line 124 | Key on the insertion face, before the contacts, felt by hand. The cut corner agrees; its size must be written in |
| | F-TH-06, F-TH-07, `THEX-MDR-08`, `THEX-MDR-09` | D-section gasket "around the full hex perimeter": now seven sides, and a lip |
| | F-TH-02, F-TH-03 | Contact pocket and plunger landing |
| `docs/np_drv_shell_002.md` | `SH2-DRC-05a`, line 1887 | Safety against a wrong turn rests on the contact pattern; now the key does it first |
| `docs/np_hw_hextile_001.md` | §7.1, `HT-DRC-22`, lines 868, 881 and 1591 | The same, and where pad 20 sits |
| `docs/reference/durability-maintenance.md` | §7.1, gasket row | Gasket section |
| `docs/status/unjustified-choices.md` | UC-456 | Gasket hardness and squeeze |

F-TH-02, F-TH-03, the gasket and the cluster clamps already differed from this folder before today, because it uses a catch in each module, 2.54 mm contacts and a lip.

`REQ-UPG-03` (`docs/np_reg_upg_001.md`) requires any socket change to land on both tiers. One socket for all does that.

## 5. Other files in this folder

**Rerun for 16 mm on 2026-12-29.** These read the new sizes and failed until they were rerun: [thermal.md](../checks/thermal/thermal.md), [support-arm.md](../accessories/support-arm/support-arm.md), [module-shape.md](../module-shape/module-shape.md) §7 and §8, and the [parts register](../parts/parts-register.md). The old figures quoted in [bench-matrix.md](../test/bench-matrix.md) and [decisions-needed.md](../interfaces/decisions-needed.md) were corrected.

**Still 14 mm, on purpose or not yet done:**

- [radial-stack.ts](../interfaces/radial-stack.ts) stays as the record of two bowls. The studies in `checks/` other than thermal stay as history.
- The packing, light and curve studies in module-shape.md §3 to §6. The inner shape did not change.
- The allowed heat in [tile.md](../tile/tile.md) §5 uses the smaller shell, which is the safe side.
- The shell surface in `cad/`.

## 6. What needs a print or a person

| Question | Who or what |
|---|---|
| Does one module seat in all nine sockets of a flat, a typical and a tight place? | Print: [test-piece.md](../cad/test-piece/test-piece.md) tests 15 to 19 |
| Can ten people find the right turn by feel within 10 s? | People |
| Does a wrong turn at 45 N leave no contact and no mark? | Print, then moulded parts |
| Can 0.7 mm walls be moulded 16 mm deep, and the contact floor flat within 0.05 mm? | A moulder |
| Contact travel at worst case | Machined or moulded parts, not a print |

**Judgement, not sourced:** the key's size and clearance, the 1.0 mm limit on the other corners, the dot, the 20° lean, the 45 N and 100 N hand forces, and the flatness shares.
