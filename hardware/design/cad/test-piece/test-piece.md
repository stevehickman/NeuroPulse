# Three-socket test piece

**Status:** Working draft, 2026-12-29. Not a controlled document. Now 16 mm deep, flat, with the key ([flat-face-change.md](../../structure/flat-face-change.md)).

**Basis:** [structure.md](../../structure/structure.md) §9, with sizes read from [structure.json](../../structure/structure.json), positions from [the draft socket map](../../layout34/np_socket_map_layout34.draft.json), the LEDs and light board of [tile.md](../../tile/tile.md), the tile body of [lighter.md](../../checks/lighter/lighter.md), the heat path of [thermal.md](../../checks/thermal/thermal.md), and parts from [mechanical-candidates.md](../../parts/mechanical-candidates.md).

**Files:** [test_piece.py](test_piece.py) makes the STEP files, the STL files, [the drawing](test-piece-drawing.svg), the views and [results.json](results.json). It uses [geometry.py](geometry.py), [checks.py](checks.py), [output.py](output.py) and [views.py](views.py). `python test_piece.py --check` rebuilds everything in about 80 s and exits 1 on any failure. It builds the solids once, then runs 69 separate jobs, four at a time. Three frames in place of one make it slower than before.

**Nothing here has been printed or measured.** Depth "r" is the distance outward from the tile's light face. All sizes are in mm.

![Assembly](views/assembly.png)

![Three places](views/places.png)

## 1. Results

- **It all fits, on paper.** No two parts overlap when latched, when squeezed, or along the whole way in and out. Every solid is closed and valid.
- **The module is flat and 16 mm deep, with the key corner.** On paper one module seats in all nine sockets of the three places, and all five wrong turns stop at the mouth in each. That is 45 cases.
- **Two more frames were added,** for a typical and a tight place. They are for fit and hands only: no contacts, heat or drop.
- **The ten differences from structure.md are settled.** Every one is now a dimension in structure.md and structure.json, and the solids read it from there (§2).
- **The seat contact now closes at worst case, by 0.11 mm on assumed tolerances.** Its pad is set back 0.15, not 0.30. Safety must agree ([structure.md](../../structure/structure.md) §3).
- **The finger lip now passes 0.30 in front of the window.** It was 0.10, less than a print's usual spread.
- **The tightest place is now the stiff leaf's:** 0.13 to the tile's wall and 0.19 to the window's skirt. The nominal leaf has 0.23 and 0.28.
- **A printed piece cannot settle the contact travel.** It can reject the catch, the seal or the heat path. It cannot prove one shell. A clean run reads "no reason found to leave one shell".

![Drawing](test-piece-drawing.svg)

## 2. The ten differences, now settled

The CAD exposed ten places where structure.md did not work as written. Each was decided, and structure.md, its drawings and the solids now agree.

| # | What was wrong | Decided |
|---|---|---|
| 1 | The leaf passed the light sources by 0.14, not 0.18 | New LED layout, outer edge at 16.97 from the middle. Gap 1.37 |
| 2 | The squeezed leaf ran into the window | Window ends at 17.7 there, in a skirt that reaches back to the light board. The board ends at 17.35. Gap to the skirt 0.28 over most of its depth, 0.20 at its front |
| 3 | The tile's wall left the leaf no room | Wall moved in: outside 18.2 to 18.3, inside 17.45 to 17.5. The driver board stops at 17.3 beside it |
| 4 | The contact pads would hit the floor | Floor open over the contacts, 9.2 × 18.8, joined to the post hole. A 1.0 spacer on the contact board fills it and keeps the board flat |
| 5 | The lip could not fold into its gap | Relief 0.5 deep and 1.1 high on the head side of its groove |
| 6 | The post cap had no seat for its spring and no stop | Collar on the post, 12.8 to 13.6 deep; 1.2 pin in two slots of the cap |
| 7 | Cap travel was 1.40 inward, not 1.50 | 1.40 is the design figure. The worst case needs 1.14 |
| 8 | Hook lead drawn at 51°, calculated at 35° | 35°, with a flat tip of 1.1 |
| 9 | Pocket walls did not reach the skin, and some gaps were too narrow | Walls run up to the skin. Gaps under 1.0 are filled to where they are 1.6 wide |
| 10 | A pushed blank would bottom out its contacts | Its ring runs to 16.75, like a tile |

**Smaller points**

- **Seat contacts:** number 19 (SEAT#) and number 6 (PGND), the two ends of the row of six. Only number 19 has its pad set back. The contact field faces the catch flat named in [board-envelopes.json](../../interfaces/board-envelopes.json).
- **Leaf joint.** The leaves here are separate acetal parts, so the joint at the leaf's foot adds to the contact stack. Hook to tile back must hold ±0.10 for the contacts. Measure it.
- **My own choices, still open:** two M1.6 screws a leaf and four M2 screws a contact board.
- **The leaf screws did not get longer.** Their heads sit 2.1 below the tile's back, down a 6.2 hole.
- **The two fit frames** have walls 1.4 thick outside the pockets and no ribs. Every pocket is the same inside. This is for easy printing, not a design.
- **The finger lip** is 0.2 below the tile's border, so that it can pass 0.30 in front of the window.
- **Seat pad.** A 0.20 copper disc in the target sheet's one hole, glue included, sets it 0.15 behind the other pads. Swapping the disc for 0.15 or 0.25 changes the step.
- The skin is one smooth surface. It misses the pocket edges by up to 0.98, because the three tiles do not lie on one simple curve.
- Structure.md suggests glass-filled nylon. I chose plain PA12, because 0.7 walls are at or below the usual limit for filled powder.

## 3. What to print, make and buy

| Part | File name | Number | Process | Least wall allowed | Least wall found |
|---|---|---|---|---|---|
| Frame with three sockets | frame-segment | 1 | SLS PA12 | 0.7 | 0.70 |
| Fit frames, typical and tight places | fit-frame-typical, fit-frame-tight | 1 each | SLS PA12 | 0.7 | 0.70 |
| Base | base | 1 | SLS PA12 | 0.7 | 1.99 |
| Tile body, one spare for pulling | tile-body | 4 | SLS PA12 | 0.7 | 0.70 |
| Blank cover | blank-cover | 1 | SLS PA12 | 0.7 | 0.70 |
| Landing disc, stands in for the shell | landing-disc | 3 | SLS PA12 | 0.7 | 3.50 |
| Pull plate and push tool | pull-plate, push-tool | 1 each | SLS PA12 | 0.7 | 0.80 |
| Leaves, nominal | leaf-nominal | 10 | Milled acetal, 12 mm plate | 0.5 | 0.50 |
| Leaves, soft and stiff | leaf-soft, leaf-stiff | 6 each | Milled acetal, 12 mm plate | 0.5 | 0.50 |
| Window with its skirt | window-blank | 3 | Milled PETG, 4 mm sheet | 0.5 | 0.50 |
| Light board blank, three alike | light-board | 3 | Aluminium sheet, 0.4, cut to outline | 0.4 | 0.40 |
| Contact spacer | contact-spacer | 3 | Bare circuit board, 1.0 | 0.4 | 0.41 |
| Seal lip | lip-gasket | 5 | Cast silicone, 40 Shore A | 0.4 | 0.48 |
| Contact board | contact-board | 3 | Bare circuit board, 0.8 | 0.7 | 0.76 |
| Target sheet with 19 pads and one hole | target-sheet | 3 | Thin circuit board, 0.35 with copper | 0.35 | 0.35 |
| Seat pad disc | seat-shim | 3, and spares of 0.15 and 0.25 | Punched copper, 0.20 | | 0.20 |
| Test strips, for the print's own stiffness | test-strip | 3 | SLS PA12, laid in the frame's direction | 0.7 | 0.70 |
| Mould for the seal lip, two halves | lip-mould-lower, lip-mould-upper | 1 each | Smooth resin print | | 3.12 |
| Tapered plate | tile-plate | 3 | Milled aluminium | 0.4 | 0.40 |
| Post, cap, collar | post, post-cap, spring-collar | 3 each | Turned aluminium | 0.4 | 0.45 |
| Shell heat insert | heat-insert | 3 | Turned aluminium | 0.5 | 0.50 |
| Squeeze blade | squeeze-blade | 1 | Milled steel | 0.9 | 1.00 |

STL files are in `stl/` for printed, milled plastic and gauge parts. STEP files for every part and the assembly are in `step/`. The assembly leaves out the LED envelopes; `leds()` in geometry.py makes them. The wall limits are general process figures, not a supplier's. Ask the print shop to confirm 0.7 for PA12 and 0.5 gaps. The leaves must not be printed, because printed plastic would give a false grip and life.

**Why aluminium light boards.** The heat test must pass on all three tiles, so all three need the same path. A plain 0.4 board adds about 1.4 K/W by itself. An aluminium-core board that thin is not a stock item, so plain sheet stands for it. The real board's insulating layer is left out: about 0.05 K/W, for 0.08 mm at 1.3 W/m·K (assumed). Add it to the result.

**The lip mould.** Pour the silicone into the lower half, close with three M3 × 12 screws, and let the air out at the six corner holes. Use a release agent: some resins stop silicone from setting, so seal the mould and try one lip first.

| Buy | Number | Note |
|---|---|---|
| Mill-Max 0921-1-15-20-72-14-11-0 | 60 | The candidate in mechanical-candidates.md |
| Cap spring, 3.0 N at 3.0 high | 3 | Outside at most 14.8, inside at least 13.4, about 0.6 N/mm, solid height at most 1.5. No part is chosen |
| Pin, 1.2 across, 14.8 long | 3 | Stop for the cap |
| Thermal pad 0.5, 15 across, about 6 W/m·K; thermal grease; thermal epoxy | 3 sets | As in the heat list of structure.md §4 |
| Thin film heater that fits a 33 hexagon and is at most 2.0 thick | 3 | Bonds to the head side of each light board blank, behind the window |
| Fine thermocouples | 12 | Holes are 0.8 in the plate and 1.0 in the post. Six a tile: test one tile after another and move them, or buy 18 |
| Four-channel thermocouple meter | 1, better 2 | Six points a tile; one meter reads four at a time |
| Palladium cloth, mu-metal in film, carbon and foam sandwich, graphite film | For three 34 discs | Heat test only; 3.5 thick in all. The mu-metal is **0.2** between plastic films, 0.5 in all. Two 0.1 foils add a joint and are not the same |
| Cooled aluminium block, 30 across at the face, with ice water or a fan | 1 | Goes in through the base opening. Not drawn |
| Drop guide: tube or rail, 1 m, with a hard stop | 1 | Test 9. Not drawn |
| Shock sensor, 200 g or more, read at 1 kHz or faster | 1 | Test 9 |
| 20-line recorder, 10 µs or faster | 1 | Test 7. A small controller board that can sample 20 pins at once will do. It needs 20 pull-ups |
| Silicone, 40 Shore A, and mould release | 1 set | Five lips |
| Wig, head form, dye, plastic strips 2.3 high | 1 set | Tests 8 and 10 to 12 |
| Screws: M1.6 × 3 and M2 × 6 countersunk; M3 × 10; M3 × 12 | 20, 12, 6, 3 | With M2 nuts, six M3 heat-set inserts for 4.0 holes, two M6 nuts |
| Ballast at 8 g/cm³ or more | 3.8 g a tile | Brings a dummy tile from 17.2 to 21.0 g |

**Mass:** a blank with leaves and lip is 4.6 g against 4.2. The post and cap are 6.4 g against 7.1, which also counts the pin, collar and spring. In the real plastic the three empty sockets would be about 18 g, against the 20 g limit.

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
- This piece is held all round its edge. The 0.14 mm for a pushed tile belongs to the whole helmet and cannot be tested here.

## 5. The three leaves

| Leaf | Root thickness | Squeeze a side, N | Push in, N | Buckles at, N | Margin on 26 N | Margin on 37 N | Gap to skirt | Gap to tile wall | Gap to LEDs |
|---|---|---|---|---|---|---|---|---|---|
| Soft | 1.0 | 3.9 | 23 | 37 | 1.4 | 1.0 | 0.34 | 0.29 | 1.42 |
| Nominal | 1.2 | 6.3 | 30 | 58 | 2.2 | 1.6 | 0.28 | 0.23 | 1.36 |
| Stiff | 1.5 | 11.3 | 44 | 101 | 3.9 | 2.8 | 0.19 | 0.13 | 1.28 |

Gaps are squeezed, from the solids. Structure.md gives 0.20 and 0.11 to the skirt, because it also counts the window's front edge. All pass the window's front by 0.30. **Printed nylon usually varies by 0.2 to 0.3, so measure these gaps on each part before a test counts.** A stiff leaf that rubs on a print may be fine in a moulding, and the reverse.

The stiff leaf is the 1.5 root named in structure.md §9. The soft one is my choice, to learn whether a lighter squeeze cures a slipping finger. It has no margin at 37 N, so it is for the grip test, not a proposed design. All three fit the same tile body, so changing leaves takes four screws.

## 6. Putting it together

![Parts](views/parts.png)

1. Seal the printed frame, tile bodies and blank with a thin penetrating coat. Bare SLS nylon is porous and would spoil the drip test.
2. Clear all powder. Check the pockets with a 40.0 gauge, the key corner with a 20.6 one, and the ledges with a caliper: 40.3 apart.
3. Bond the spacer to the head side of each contact board. Solder 20 contacts into each board. Screw each board behind its floor with four M2 screws from the tile side, heads flush.
4. Bond the collar to the post at r = 12.8. Grease the post, add the spring and cap, and press the stop pin through the slot. Bond the pad to the cap.
5. Bond the post to the plate, then the plate to the light board blank. Feed the thermocouples and heater wires through the tile's back.
6. Put ballast in the two trays. Bond the light board blank to the ledge 3.63 deep. Then bond the window in, with its skirts at the two leaves.
7. Fit two leaves with two M1.6 screws each. Seal the joints round the leaf feet with silicone. Bond the target sheet to the back, with the 0.20 copper disc and its wire in the hole, at seat contact 19. Measure the step: 0.15 ± 0.05.
8. Stretch the silicone ring into its groove, lip toward the head.
9. Set the landing discs in the base. Screw the frame on with six M3 screws.
10. Press each tile home by its border, never by the window.

**For the grip test, fence off the free sides.** Each tile has one leaf beside another tile and one beside open skin. In the helmet nearly all would have a neighbour. Stick a strip 2.3 high on the skin, 1.9 from the tile's edge, at each open side. Without it the test is too easy.

## 7. Tests and pass limits

"Source" says where each limit comes from. "Proposed" means no document sets it.

| # | Test | How | Pass | Source |
|---|---|---|---|---|
| 1 | Insertion force | Push tool on the gauge, slowly, 10 times for each leaf type | Nominal leaf about 30 N, 38 at most | structure.md §3 |
| 2 | Letting go | Squeeze blade on each cap, tile pressed in | About 6.3 N and 1.6 mm a side, with about 13 N pressing in | structure.md §3 |
| 3 | Hold | Pull plate in the spare body, for 1 minute | 26 N, no movement | structure.md §9 |
| 4 | Wear | Swap one tile 500 times. Repeat 1 to 3 at 0, 100, 250 and 500 | At 100: hold force at least 90 % of the first. Same mark at 500 | §9 to 100; proposed to 500 |
| 5 | Contact travel, all 60 | Free contact height, less the measured gap from board to pad with the tile latched | **Recorded, not judged.** Compare the five sizes and the seat step with their shares below | structure.md §9 |
| 6 | Contact force | Gauge on each contact at its measured travel, and at 0.10, 0.31, 0.81 and 1.26 mm | 0.25 N or more at 0.31 mm; at 0.10 mm record it | structure.md §9 |
| 7 | Seat contact order | Record all 20 lines over 100 swaps, tile tilted on purpose | Seat line opens at least 0.1 ms before a whole supply is lost. Count every swap where one power contact opened first. An open, shorted or flickering seat line never reads as seated | structure.md §3; Safety decides, `OI-HEXTILE-28` |
| 8 | Drip and splash | After 10 swaps, dyed water on the head side, then at 4 m/s. Dry paper behind | No water behind the lip | structure.md §9 |
| 9 | Drop | First a quick 37 N pull. Then a guided drop onto a stop with a sensor, raised step by step to 200 g | No tile lets go. Record cracks in the print, but do not judge PBT by them | Load from structure.md §3; no drop is specified |
| 10 | One-handed release | 10 people, dry then damp fingers, each leaf type, side strips on | All 10 within 10 s, no tool | structure.md §9 |
| 11 | Pressing and rubbing | Wig-covered form, 45 N, 1,000 cycles | No release | structure.md §9 |
| 12 | Hair | 20 swaps on a wig | None caught | structure.md §9 |
| 13 | Cap past the contacts | 100 swaps with marking ink on the cap | Never touches a contact, collar or tail | structure.md §9 |
| 14 | Heat path | See below | 3.89 K/W or less on all three | structure.md §4 and §9; thermal.md §9 row 4 |
| 15 | Wrong turn | All five, in all nine sockets, 45 N by hand | Stops at the mouth. No contact, no latch, no mark | structure.md §9 |
| 16 | Right turn by feel | 10 people, all three places, no looking | All 10 within 10 s | structure.md §9, module-shape.md §9 |
| 17 | One module, nine sockets | Each tile and the blank by hand in every socket | Seats, latches, does not rock | module-shape.md §9 |
| 18 | Release beside two others | 10 people, tile bodies in the other two sockets | All 10, no tool | module-shape.md §9 |
| 19 | Inner corners | Feeler gauge between seated modules | 0.5 or more; drawn 1.9, 2.2 and 2.9 | module-shape.md §9, judgement |

Tests 16 and 18 need the four tile bodies with their leaves only. The domed module and the 45 mm size that module-shape.md §9 lists are left out, because the decision of 2026-12-29 closed both.

**Sizes to measure for test 5, on every tile and socket**

| Size | Drawn | Share, ± mm |
|---|---|---|
| Tile's back to its pads | 0.25 | 0.10 |
| Floor to the base of the contact pins | 1.50 | 0.10 |
| Contact height above its base | 2.16 | 0.10 |
| Flatness of the board with its spacer | 0 | 0.05 |
| Hook to tile back | 13.25 | 0.10 |
| Seat pad behind the other pads | 0.15 | 0.05 |

A size outside its share explains a miss. It does not condemn the design, because the real parts are moulded.

**Heat path**

- Replace the printed disc with the real shell layers, 34 across, with the insert. Clamp a cooled aluminium block to the outside through the base opening.
- Lag the tile. Run the heater at about 3 W, wait until it is steady, and repeat at two other powers.
- Read the plate at its middle, side and corner, the post at two depths, and the outer face of the disc.
- Divide the temperature drop by the heat that goes down the post, after taking off what the lagging loses.
- **The limit is 3.89, not 4.29.** The 4.29 includes 0.40 for heat spreading in the full shell, which a 34 disc cannot show. The expected figure is 3.53. Structure.md §9 now states the same limit.
- All three tiles are built alike, with an aluminium light board and a heater each. The result needs all three.
- This is row 4 of the `THERM-1b` list in thermal.md. The other six rows need a full shell or real light, so this piece cannot answer them, including the 42 °C face limit.

## 8. When to go back to two bowls

The rule follows structure.md §9. Go back to two bowls if **any one** of these fails after its one permitted fix, on three samples:

| Test | Fix to try first |
|---|---|
| 3. Hold at 26 N | Stiff leaves, 1.5 root |
| 8. Splash | A second lip |
| 10. One-handed release | A finger relief beside the cap; the soft leaf shows whether force is the cause |
| 11. Pressing and rubbing | A deeper hook |

- **Heat is not on this list.** Two bowls need a longer post and conduct heat worse: 4.3 K/W against 4.1. If test 14 fails, redo the bad bond, then move the contacts out and fit an 18 cap, then lower the power.
- **Contact travel is not on this list.** A print cannot judge it.
- **Passing everything does not prove one shell.** Rim screws, whole-shell stiffness, bonding and moulded walls are not in the piece, and there is no two-bowl sample.
- **Fixes must work together.** If hold needs the stiff leaf and release needs the soft one, the catch has failed.
- **Do not decide on a printed part's break.** Repeat a cracked wall in machined PBT, or correct for the ledge's movement, before counting a failure.
- The other tests lead to a change and a retest, not to two bowls.
- The principal makes the decision.

## 9. What was checked in code

| Check | Result |
|---|---|
| 28 parts: one valid solid each, closed mesh, mesh volume within 1.5 % | Pass |
| Overlap of all parts latched, LEDs, light board and spacer included, all three leaf types at rest and squeezed, and the blank | None over 0.05 mm³ |
| Way in and out: the space each tile sweeps over 18 mm, against frame, boards, spacers, contacts and both neighbours | None |
| Parts that must bear on each other: hooks on ledges, boards on floors, pads on discs, discs on base | All touch |
| Socket angles in the three places | As structure.json |
| Nine sockets: the space a module or blank needs, latched and over 18 mm of travel | Clear of frame and neighbours |
| Five wrong turns in nine sockets, pressed square | All 45 stopped by the key corner, 1.7 into the mouth. A leaning module is in structure.md §3, by calculation |
| Tile to tile | 1.93 flat, 2.18 typical, 2.92 tight; 1.8 for the tightest pair on the helmet |
| Cap to contact collar; cap to board hole | 1.47 and 0.70, as structure.json |
| Tile to pocket wall | 0.30, as structure.json |
| Dome tops to the window; plate to the driver board's space | 0.25 and 3.87, as structure.json |
| Pads of a pressed tile to the spacer | 0.25 |
| Finger lip to the window's front, squeezed; lip behind the tile's border | 0.30 and 0.20, as structure.json |
| Seat pad behind the other pads | 0.15, as structure.json |
| Each mould half against the seal lip, and against the other half | No overlap |
| Every leaf, squeezed, against skirt, wall, light board and LEDs | §5 |

**Not checked:** tolerances in combination, a tilted tile on the way in, screws and wires, and strength of the print. Walls and gaps are sampled at thousands of points, not proven everywhere. The contact's collar height is my reading of the drawing, not the maker's.

## 10. Questions

1. **For the principal:** may the parts, now with two more frames, be ordered once the print shop confirms 0.7 walls and Safety has seen the 0.15 seat step? I suggest yes. No safety limit was changed.
2. **For Safety:** is the 0.15 seat step with hold-off, ID read and fast cut acceptable (`OI-HEXTILE-28`)?
3. **For Safety:** what drop must a tile survive? None is specified.
