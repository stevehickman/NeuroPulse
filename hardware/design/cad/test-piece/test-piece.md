# Three-socket test piece

**Status:** Working draft, 2026-12-26. Not a controlled document.

**Basis:** [structure.md](../../structure/structure.md) §9, with sizes read from [structure.json](../../structure/structure.json), positions from [the draft socket map](../../layout34/np_socket_map_layout34.draft.json), the tile body of [lighter.md](../../checks/lighter/lighter.md), the heat path of [thermal.md](../../checks/thermal/thermal.md), and parts from [mechanical-candidates.md](../../parts/mechanical-candidates.md).

**Files:** [test_piece.py](test_piece.py) makes the STEP files, the STL files, [the drawing](test-piece-drawing.svg), the views and [results.json](results.json). It uses [geometry.py](geometry.py), [checks.py](checks.py), [output.py](output.py) and [views.py](views.py). `python test_piece.py --check` rebuilds everything in about a minute and exits 1 on any failure.

**Nothing here has been printed or measured.** Depth "r" is the distance outward from the tile's light face. All sizes are in mm.

![Assembly](views/assembly.png)

## 1. Results

- **It all fits, on paper.** No two parts overlap when latched, when squeezed, or along the whole way in and out. Every solid is closed and valid.
- **It fits only because the test piece departs from structure.md in ten places.** §2 lists them. None changes a limit.
- **The leaf's 0.18 gap to the light sources is smaller than stated:** 0.14 at the same depth, and 0.09 at the front of the light sources as drawn.
- **The stiffer leaf touches the light sources as drawn.** Choosing it means moving them in.
- **The heat post's cap has nothing to hold it on** when a tile is out. The test piece adds a stop pin.

![Drawing](test-piece-drawing.svg)

## 2. Where structure.md does not work as written

Each row is a difference the CAD exposed. "In the test piece" is what I drew so the piece can be made. The design itself is unchanged.

| # | structure.md or its drawings | What the solids show | In the test piece |
|---|---|---|---|
| 1 | Leaf passes the light sources by 0.18 | That sum takes the leaf as 0.5 thick, but it tapers. True gap 0.14 at r = 0.4, and 0.09 at r = 0.15 | Edge blank at 17.85, at the light board's depth. Gap there 0.15 |
| 2 | Only the light board is notched | The squeezed leaf also runs into the 0.5 window, drawn to 18.0, by just under 0.1 | Window edge cut back to 17.6 at each leaf |
| 3 | Tile wall outside at 18.3, 2.4 deep | Leaves no room beyond the squeezed leaf, and the 1.5 leaf does not fit | Wall moved in by up to 0.35. Its inside face then just meets the 17.5 limit of the driver board |
| 4 | Floor solid from the cap hole to the wall | The contact pads stand 0.19 proud, into the floor. A strip between cap hole and contacts would be hit, and only 0.77 is left for it | Floor open over the contacts and joined to the cap hole. The floor is then 50 % open, as intended |
| 5 | Lip 0.5 thick, folded into a 0.30 gap | It cannot fold flat in 0.30 | Relief 0.5 deep and 1.1 high beside the groove, toward the head |
| 6 | Post cap slides on a spring | No seat for the spring and no stop. A spring that gives 3.0 N, and 3.7 N at 1.14 of travel, stretches 4.9 more when free. The overlap is 4.0, so the cap falls off | Collar on the post; 1.2 pin in two slots of the cap |
| 7 | Cap travel 1.50 each way | Inward, the cap meets the post end after 1.40. The worst case needs 1.14, so it still passes | Drawn at 1.40 |
| 8 | Hook lead 35° in the force sum | It is drawn at about 51°, which would take 44 N to push in, not 29 | 35° |
| 9 | Pocket walls start at 2.5; skin at 1.3 to 2.0 | They do not meet. Between sockets 9 and 19 the walls are only 0.59 apart at the catch, too narrow to mould or clean | Walls run up to the skin; narrow gaps filled |
| 10 | Blank's ring ends at 14.1 | A pushed blank would travel 0.75 to the floor and bottom out its contacts | Ring runs to 14.75, like a tile |

**Smaller points**

- The boards space is 5.15, not 5.25, because the 0.1 of play is not in the stack. Pin tails clear the shell by 2.1, not 2.2.
- Structure.md calls the hook and back face one moulded part. Here the leaves are separate acetal, as its §9 asks, so one more joint adds to the contact stack. Measure it.
- No document says how a leaf is held, where the board screws go, which way the contacts face, or which two contacts are the seat contacts. I chose two M1.6 screws a leaf, four M2 screws a board, contacts toward the catch flat, and the ends of the row of six.
- The skin is one smooth surface. It misses the pocket edges by up to 0.98, because the three tiles do not lie on one simple curve.
- Structure.md suggests glass-filled nylon. I chose plain PA12, because 0.7 walls are at or below the usual limit for filled powder.

## 3. What to print, make and buy

| Part | File name | Number | Process | Least wall allowed | Least wall found |
|---|---|---|---|---|---|
| Frame with three sockets | frame-segment | 1 | SLS PA12 | 0.7 | 0.70 |
| Base | base | 1 | SLS PA12 | 0.7 | 1.99 |
| Tile body, one spare for pulling | tile-body | 4 | SLS PA12 | 0.7 | 0.80 |
| Blank cover | blank-cover | 1 | SLS PA12 | 0.7 | 0.70 |
| Landing disc, stands in for the shell | landing-disc | 3 | SLS PA12 | 0.7 | 3.50 |
| Pull plate and push tool | pull-plate, push-tool | 1 each | SLS PA12 | 0.7 | 0.90 |
| Leaves, nominal | leaf-nominal | 10 | Milled acetal, 12 mm plate | 0.5 | 0.50 |
| Leaves, soft and stiff | leaf-soft, leaf-stiff | 6 each | Milled acetal, 12 mm plate | 0.5 | 0.50 |
| Window blanks | window-blank, window-heater | 2 and 1 | Milled PETG sheet | 0.4 | 0.40 |
| Seal lip | lip-gasket | 5 | Cast silicone, 40 Shore A | 0.4 | 0.48 |
| Contact board | contact-board | 3 | Bare circuit board, 0.8 | 0.7 | 0.76 |
| Target sheet with 18 pads and two holes | target-sheet | 3 | Thin circuit board, 0.29 with copper | 0.29 | 0.29 |
| Tapered plate | tile-plate | 3 | Milled aluminium | 0.4 | 0.40 |
| Post, cap, collar | post, post-cap, spring-collar | 3 each | Turned aluminium | 0.4 | 0.50 |
| Shell heat insert | heat-insert | 3 | Turned aluminium | 0.5 | 0.50 |
| Squeeze blade | squeeze-blade | 1 | Milled steel | 0.9 | 1.00 |

STL files are in `stl/` for printed, milled plastic and gauge parts. STEP files for every part and the assembly are in `step/`. The wall limits are general process figures, not a supplier's. Ask the print shop to confirm 0.7 for PA12 and 0.5 gaps. The leaves must not be printed, because printed plastic would give a false grip and life.

| Buy | Number | Note |
|---|---|---|
| Mill-Max 0921-1-15-20-72-14-11-0 | 60 | The candidate in mechanical-candidates.md |
| Cap spring, 3.0 N at 3.0 high | 3 | Outside at most 14.8, inside at least 13.4, about 0.6 N/mm, solid height at most 1.5. No part is chosen |
| Pin, 1.2 across, 14.8 long | 3 | Stop for the cap |
| Thermal pad 0.5, 15 across, about 6 W/m·K; thermal grease; thermal epoxy | 3 sets | As in the heat list of structure.md §4 |
| Thin film heater that fits a 33 hexagon and is at most 0.4 thick | 1, then 2 more | Goes in the pocket of window-heater |
| Fine thermocouples | 12 | Holes are 0.8 in the plate and 1.0 in the post |
| Palladium cloth, mu-metal in film, carbon and foam sandwich, graphite film | For three 34 discs | Heat test only; 3.5 thick in all |
| Screws: M1.6 × 3 and M2 × 6 countersunk; M3 × 10 | 20, 12, 6 | With M2 nuts, six M3 heat-set inserts for 4.0 holes, two M6 nuts |
| Ballast at 9 g/cm³ or more | 3.4 g a tile | Brings a dummy tile from 15.6 to 19 g |

**Mass:** a blank with leaves and lip is 4.2 g against 4.0. The post and cap are 6.8 g against 7.3. In the real plastic the three empty sockets would be about 16 g, against the 20 g limit.

## 4. What the printed parts stand for

The real frame is PBT with 30 % glass. SLS PA12 has the same shape and the same 0.7 walls, but is much softer.

| Item | Real part | Printed part | Rule |
|---|---|---|---|
| Frame stiffness | 9,000 MPa, 4,500 over time | About 1,700 MPa (general figure) | Real movement = measured movement × printed stiffness ÷ 9,000. That is about 0.19, or 0.38 over time |
| Tile body stiffness | 2,400 MPa, as structure.ts assumes | About 1,700 MPa | Multiply measured movement by about 0.7 |
| Frame strength | About 130 MPa | About 45 MPa | **Do not scale a break.** Shape, print direction and brittleness all differ |
| Leaves, contacts, spring, silicone, aluminium | As designed | The same material | No scaling. Subtract any frame movement first |

- **Measure the print's own stiffness.** Print three strips, 60 × 10 × 0.7, beside the frame and in the same direction. Bend them and use that figure, not 1,700.
- **Scaling holds only for bending inside the elastic range.** It does not cover long loads, wear, friction, fire rating or impact.
- **Local movement matters most.** Read the ledge with a dial gauge during every pull. The printed ledge moves about five times as far as the real one, so a hold that passes on the print should pass in PBT, but a hold that fails may not.
- This piece is held all round its edge. The 0.16 mm for a pushed tile belongs to the whole helmet and cannot be tested here.

## 5. The three leaves

| Leaf | Root thickness | Squeeze a side, N | Push in, N | Buckles at, N | Margin on 26 N | Margin on 35 N | Gap to light sources as drawn |
|---|---|---|---|---|---|---|---|
| Soft | 1.0 | 4.0 | 23 | 37 | 1.4 | 1.1 | 0.15 |
| Nominal | 1.2 | 6.4 | 29 | 57 | 2.2 | 1.6 | 0.09 |
| Stiff | 1.5 | 11.5 | 43 | 100 | 3.8 | 2.9 | **0.00** |

The stiff leaf is the 1.5 root named in structure.md §9. The soft one is my choice, to learn whether a lighter squeeze cures a slipping finger. It has almost no margin at 35 N, so it is for the grip test, not a proposed design. All three fit the same tile body, so changing leaves takes four screws.

## 6. Putting it together

![Parts](views/parts.png)

1. Seal the printed frame, tile bodies and blank with a thin penetrating coat. Bare SLS nylon is porous and would spoil the drip test.
2. Clear all powder. Check the pockets with a 40.0 gauge and the ledges with a caliper: 40.3 apart.
3. Solder 20 contacts into each board. Screw each board behind its floor with four M2 screws from the tile side, heads flush.
4. Bond the collar to the post at r = 10.8. Grease the post, add the spring and cap, and press the stop pin through the slot. Bond the pad to the cap.
5. Bond the post to the plate, then the plate to the window blank. Feed the thermocouples and heater wires through the tile's back.
6. Put ballast in the two trays. Bond the window blank to the ledge inside the tile's border.
7. Fit two leaves with two M1.6 screws each. Seal the joints round the leaf feet with silicone. Bond the target sheet to the back, with a foil pad in each of its two holes.
8. Stretch the silicone ring into its groove, lip toward the head.
9. Set the landing discs in the base. Screw the frame on with six M3 screws.
10. Press each tile home by its border, never by the window.

**For the grip test, fence off the free sides.** Each tile has one leaf beside another tile and one beside open skin. In the helmet nearly all would have a neighbour. Stick a strip 2.3 high on the skin, 1.9 from the tile's edge, at each open side. Without it the test is too easy.

## 7. Tests and pass limits

"Source" says where each limit comes from. "Proposed" means no document sets it.

| # | Test | How | Pass | Source |
|---|---|---|---|---|
| 1 | Insertion force | Push tool on the gauge, slowly, 10 times for each leaf type | Nominal leaf about 29 N, 38 at most | structure.md §3 |
| 2 | Letting go | Squeeze blade on each cap, tile pressed in | About 6.4 N and 1.5 mm a side, with about 12 N pressing in | structure.md §3 |
| 3 | Hold | Pull plate in the spare body, for 1 minute | 26 N, no movement | structure.md §9 |
| 4 | Wear | Swap one tile 500 times. Repeat 1 to 3 at 0, 100, 250 and 500 | At 100: hold force at least 90 % of the first. Same mark at 500 | §9 to 100; proposed to 500 |
| 5 | Contact travel, all 60 | Free contact height, less the measured gap from board to pad with the tile latched | 0.30 to 1.27 mm | structure.md §9 |
| 6 | Contact force | Gauge on each contact at its measured travel | 0.25 N or more | structure.md §9 |
| 7 | Seat contact order | Record all 20 lines over 100 swaps, tile tilted on purpose | Power off before any power contact opens | structure.md §9; Safety decides, `OI-HEXTILE-28` |
| 8 | Drip and splash | After 10 swaps, dyed water on the head side, then at 4 m/s. Dry paper behind | No water behind the lip | structure.md §9 |
| 9 | Drop | First a quick 35 N pull. Then a guided drop onto a stop with a sensor, raised step by step to 200 g | No tile lets go. Record cracks in the print, but do not judge PBT by them | Load from structure.md §3; no drop is specified |
| 10 | One-handed release | 10 people, dry then damp fingers, each leaf type, side strips on | All 10 within 10 s, no tool | structure.md §9 |
| 11 | Pressing and rubbing | Wig-covered form, 45 N, 1,000 cycles | No release | structure.md §9 |
| 12 | Hair | 20 swaps on a wig | None caught | structure.md §9 |
| 13 | Cap past the contacts | 100 swaps with marking ink on the cap | Never touches a contact, collar or tail | structure.md §9 |
| 14 | Heat path | See below | 3.89 K/W or less on all three | structure.md §4 and §9; thermal.md §9 row 4 |

**Heat path**

- Replace the printed disc with the real shell layers, 34 across, with the insert. Clamp a cooled aluminium block to the outside through the base opening.
- Lag the tile. Run the heater at about 3 W, wait until it is steady, and repeat at two other powers.
- Read the plate at its middle, side and corner, the post at two depths, and the outer face of the disc.
- Divide the temperature drop by the heat that goes down the post, after taking off what the lagging loses.
- **The limit is 3.89, not 4.29.** The 4.29 includes 0.40 for heat spreading in the full shell, which a 34 disc cannot show. The expected figure is 3.67.
- This is row 4 of the `THERM-1b` list in thermal.md. The other six rows need a full shell or real light, so this piece cannot answer them, including the 42 °C face limit.

## 8. When to go back to two bowls

The rule follows structure.md §9. Go back to two bowls if **any one** of these fails after its one permitted fix, on three samples:

| Test | Fix to try first |
|---|---|
| 3. Hold at 26 N | Stiff leaves, 1.5 root |
| 8. Splash | A second lip |
| 10. One-handed release | A finger relief beside the cap; the soft leaf shows whether force is the cause |
| 11. Pressing and rubbing | A deeper hook |
| 14. Heat path | Move the contacts out and fit an 18 cap |

- **Fixes must work together.** If hold needs the stiff leaf and release needs the soft one, the catch has failed.
- **Do not decide on a printed part's break.** Repeat a cracked wall in machined PBT, or correct for the ledge's movement, before counting a failure.
- The other tests lead to a change and a retest, not to two bowls.
- The principal makes the decision.

## 9. What was checked in code

| Check | Result |
|---|---|
| 21 parts: one valid solid each, closed mesh, mesh volume within 1.5 % | Pass |
| Overlap of all parts latched, all three leaf types at rest and squeezed, and the blank | None over 0.05 mm³ |
| Way in and out: the space each tile sweeps over 18 mm, against frame, boards, contacts and both neighbours | None |
| Parts that must bear on each other: hooks on ledges, boards on floors, pads on discs, discs on base | All touch |
| Socket angles 22°, 12° and 17° | As structure.json |
| Tile to tile | 1.87, against 1.8 for the tightest pair on the helmet |
| Cap to contact collar; cap to board hole | 1.47 and 0.70, as structure.json |
| Tile to pocket wall | 0.30, as structure.json |
| Squeezed nominal leaf to the tile wall | 0.37 |

**Not checked:** tolerances in combination, a tilted tile on the way in, screws and wires, and strength of the print. Walls and gaps are sampled at thousands of points, not proven everywhere. The contact's collar height is my reading of the drawing, not the maker's.

## 10. Questions

1. **For the principal:** may the parts be ordered with the ten changes in §2? I suggest yes, because the piece cannot be built without most of them.
2. **For the tile designer:** can the outer light sources move in by 0.3 mm? It gives the nominal leaf 0.39 and lets the stiff leaf be used.
3. **For the contact designer:** which two of the 20 contacts are the seat contacts, and which way does the field face?
4. **For Safety:** what drop must a tile survive? None is specified.
