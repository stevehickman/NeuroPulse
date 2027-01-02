# How little hand force can a module swap need?

**Status:** Study, 2026-12-30. Calculated, not built, not measured. Nothing here is adopted.

**Covers:** the 45 mm module, version 4.2, with its tool catch.

**Figures:** `easy-swap.json`, written by `easy-swap.ts`. (J) marks a judgement.

## The answer

- **Letting go at 1 N: possible on paper, not proven.** It takes a lever tool with a shaped cam and about 84 mm of hand travel. The figure is 0.85 N if the tool passes on 80 % of the work, and 1.4 N if it passes on half (J).
- **A plain lever of the same size does not get there.** It needs 1.7 N to let go and 1.3 N to press home, 1.8 N at the worst sizes.
- **Pressing home at 1 N by hand, with no lever: not possible.** The pins and the heat post alone push back with 13 to 21 N.
- **The promise covers taking a module out. It gives no figure for putting one in.** A swap needs both.
- **The hand must also lift the tool.** A tool of 80 to 120 g (J) weighs 0.8 to 1.2 N.
- The lever tool needs small new slots in the module and windows in the frame. They do not exist yet.

## What was promised

- [DI-USE-02](../../../../docs/np_dt_001.md): at most 1 N, through a 3:1 sliding lever, for people with Parkinson's (Hoehn and Yahr II to III).
- [DI-PERF-24](../../../../docs/np_dt_001.md): at most 1 N to take a module out, done by the owner. Its connector part is marked as superseded.
- [The usability plan](../../../../docs/np_hfe_001.md), §7.2, tests this at the lever, also with people after a stroke. RISK-22 is open.
- A 3:1 lever at 1 N can only move a load of 3 N. That fitted a connector with no insertion force. This module has 20 spring pins.

## The load at the module

| Job | Most push, N | Loaded travel, mm | Work, mJ |
|---|---|---|---|
| Let go | 43 | 2.7 | 57 |
| Press home, usual sizes | 17 | 4.9 | 32 |
| Press home, worst sizes | 25 | 4.9 | 42 |

**The module file, version 4, had other figures:** 25 N to let go and 27 N (35 at worst) to press home. Version 4.1 corrected them. Version 4.2 changed the catch a little, so letting go rose from 40 to 43 N.

- **Letting go was harder than it said.** It left out two things: the back of the blade rubs on the pocket wall (34 N with it), and the small step on the blade must pass the ridge (40 N with both, if the step is sloped; about 110 N with the square step that was drawn).
- **Pressing home was easier than it said.** It added two peaks that come at different depths. First the hooks climb (10 N), then the pins and post press (17 N).
- **The table is for the lever tool:** short blades with a 20° slope up to the step. The U tool has a longer 12° slope. It needs 33 N, but over 4.6 mm and with more work (76 mJ).
- Friction is 0.2 (J) in both. Only a test piece can settle it.

## Hand force with a lever

Each cell gives hand force and hand travel. The lever passes on 80 % of the work (J).

| Ratio | Let go | Press home | Press home, worst |
|---|---|---|---|
| None | 43 N, 3 mm | 17 N, 5 mm | 25 N, 5 mm |
| 3:1 | 17.8 N, 8 mm | 7.2 N, 15 mm | 10.4 N, 15 mm |
| 5:1 | 10.7 N, 13 mm | 4.3 N, 24 mm | 6.2 N, 24 mm |
| 10:1 | 5.3 N, 27 mm | 2.2 N, 49 mm | 3.1 N, 49 mm |
| For 1 N, plain lever | 53:1, 142 mm | 22:1, 105 mm | 31:1, 151 mm |
| For 1 N, perfect cam | 71 mm | 40 mm | 53 mm |

The last row is the floor set by the work itself. No lever tool can have less hand travel at 1 N, at this loss. Several short strokes, a screw or a motor share the same work out differently. A screw needs twisting, which is hard for weak hands.

## The tool idea

![Lever tool](easy-swap.svg)

- **One tool, both jobs.** An 80 mm lever swings 60°. A switch chooses press home, or let go and lift.
- **Where the force goes.** Two claws hold in windows of the module's own pocket. The tool pushes the module against that pull. Nothing pushes on the shell, the neighbours or the head. Each claw carries at most 21 N.
- **The lever must also spread the claws.** If the hand had to snap them in, that alone would take several newtons (J).
- **Why new slots.** The claws cannot share the catch slots. While the module still stands out, the catch leaf is in the way.
- **Room.** The body, 50 mm across, clears the next modules by 5 mm. In its best direction the lever can swing down to 15° or lower at every socket. In the worst direction it stops at 39°.
- **One hand.** Once the claws hold, the tool stays by itself, and the hand only pushes the lever. The helmet must rest in its case or a stand.
- **Shaking hands.** A block on the tool finds the module's raised border first, and the slots have slanted mouths. The hand aims at a 45 mm shape and not at a 1 mm slot. The lever takes an open palm or a fist.
- **Sleeves and lost parts.** The lever is on the tool, not on the helmet, so nothing on the helmet can catch a sleeve. The tool is one piece with a place in the case. A plain U tool stays as the backup.
- **Safety of the latch.** The catch stays as strong as it is. Only the tool changes the force.
- **Do the slots and windows fit?** See the next section.

**A press arm in the case** is another way. It needs no change to the module to press home. But it pushes through the whole frame, and the helmet has to be turned for every socket. In the frame model, 45 N on one module moves the frame 0.39 mm.

## Do the claw slots and windows fit?

Checked on paper with 21 N on each claw. That is the load for the 5:1 lever (11 N at the hand) and for the cam tool alike. The lever changes the hand force, not the claw force. **Result: they fit today's module with small changes, but not a module with a 1.5 mm border as drawn.**

| Check | Result |
|---|---|
| Slot in the module | 0.75 mm into the edge, 3.4 wide, down to 10.4 mm deep. The module wall behind it moves in |
| Light board and heat plate | Must be cut back from 21.0 to 20.75 mm there. The nearest LED ends at 20.1. **Fits** |
| Driver board, screws, link, contacts | None in the way. **Fits** |
| Seal | The slot ends 1.9 mm before the lip, and the windows lie in front of it. **The seal is not cut** |
| Frame wall, 0.7 mm | Window 3.3 × 1.5, from 4.0 to 5.5 mm deep. The 2 mm bridge above it sees 19 MPa in bending. The frame model shows up to 44 MPa elsewhere, in a shock. **Holds on paper**; print joints and a shock at the window are not calculated |
| Neighbours | Claws pass the nearest module by 0.21 mm on the way in, as tight as the catch blades. **Fits, just** |
| Neighbour's catch behind a window | At sockets 5 and 6 on one of the two pairs of flats. One pair is always free, but whether it is the same pair is open |
| Dirt | The claw has only 0.05 mm to spare when folded in. **A hair of 0.1 mm can jam it.** A slot 0.2 mm deeper would cure that and costs the same again on the light board |
| Border of 1.5 mm later | The window edge would reach 21.2 mm and the LEDs move out. The wall behind the slot has no room. **Does not fit** without moving LEDs |

**For letting go alone, no window is needed.** The claws can hold the module itself, in a small undercut just below its border. The force then closes inside the module, and the frame stays as it is. The undercut lies in front of the light board, so the board is not cut. It fits on paper with today's border, not with 1.5 mm.

| Tool | Let go, hand | Press home, worst | Change needed |
|---|---|---|---|
| 5:1 lever that holds the module | 11 N, 13 mm (8 N, 23 mm with 12° blades) | 25 N by palm | Undercuts in the module |
| 5:1 lever that holds the frame | the same | 6 N, 24 mm | Slots and windows |
| Cam tool that holds the frame | 0.85 N, 84 mm (1.1 N with 12° blades) | 0.6 N, 84 mm | Slots and windows |

## Can the module itself need less?

| Change | Effect | Cost |
|---|---|---|
| No pads for the 3 electrode pins (17, 18, 20), in a light module only | Press home 17 → 16 N | An electrode module still needs all 20. **Since 2026-12-31 contact 20 carries the face sensor; only 17 and 18 may go** |
| Weaker pin spring, number 62, and 17 pins | 12 N | A pin presses with 0.30 N, 0.17 at worst. The documents expect 0.3 to 0.5 |
| Also a 15° hook slope and slippery plastic | 10 N | Longer hooks; the plastic must be proven |
| Slippery blades | Let go 43 → 31 N | Coating wears |
| Blade slope 12° instead of 20° | 33 N; 22 N if slippery too | Done for the U tool: blade 1.9 mm deeper, it fits. At 10° it touches the leaf |
| Weaker catch leaf | Falls in step | Less hold in a drop or a hair pull. Not advised |
| Weaker post spring (3 N) | Up to 3 N less | Worse heat path; not measured |

Together these can halve the load. They cannot bring it near 1 N. Today's pins already press with only 0.28 N at the worst sizes.

## The old cluster lever, compared fairly

- One lever held six modules. The documents give 36 to 60 N for the pins alone.
- With today's pins and post springs it is 76 N, and 127 N at the worst sizes.
- A 10:1 lever would then need 10 to 16 N at the hand. For 1 N it would need 96:1 to 159:1, and about 240 mm of travel or more.
- Opening could be light, because the springs push the plate off once the lever is past its middle. Closing could not.
- The user also had to open four latches on the bowl first.
- So the cluster lever would not have met 1 N for the whole swap either. It never had a calculated force.

## What published sources say

I could read these only through search results, not in full. Check them before use.

- [US access rules, 309.4](https://www.access-board.gov/ada/guides/chapter-3-operable-parts/): one hand, no tight grasping, pinching or twisting, at most 5 lbf (22 N).
- [Arthritis Foundation packaging guide](https://arthritis.org/getmedia/d390375f-8a63-4f1c-b4e6-f4f71c19c237/arthritisfoundation_components-final-print.pdf): under 3 lbf (13 N) for one finger or a pinch.
- [Parkinson's and grip](https://eprints.soton.ac.uk/375836): each further stage goes with 3.9 kg less grip strength.
- [Parkinson's and pinch](https://e-jmd.org/journal/view.php?number=455): tip pinch 5.8 kg, against 7.5 kg without the disease. [Another study](https://www.degruyterbrill.com/document/doi/10.1515/med-2016-0004/html) found no clear difference.
- I found no source for 1 N. The sources point to aiming and shaking as well as strength. None covers the hand after a stroke.

## What can be met

| Part of the promise | Result |
|---|---|
| Take out, at most 1 N, with a 3:1 lever | **Cannot be met.** 3:1 gives about 18 N |
| Take out, at most 1 N, any lever | **Perhaps**, with the cam tool. No margin if losses are high |
| Put in, at most 1 N | **Not promised.** 0.5 to 1.0 N on paper with the same tool |
| One hand, no pinch, no twist | **Can be met** by the tool idea, to be tested |
| Done by the owner alone | **Open.** Only the test with users can show it |

## What must be decided

- **HFE:** Is 1 N meant at the lever only, or for lifting and placing the tool too? Which figure holds for putting a module in? Is a long, light stroke easier than a short, firmer one for these users? One hand or two?
- **Safety:** Does RISK-22 stay open for this catch? Is a tool that opens the latch with so little force acceptable near children?
- **Both:** May the new slots and windows go into the module and the frame? That has to be settled before tooling.

**A helper or the service can also do the swap.** That is an option for some users. It does not fulfil the promise that owners do it themselves.

## Values with no source

Friction 0.2 and 0.1 · 80 % and 50 % passed on · lever 80 mm and 60° · tool 80 to 120 g · claw 3 × 0.5 mm, hook 0.5, window 3.3 × 1.5, slot and undercut sizes, wall 0.8 and 0.2 beside the light board · body 50 mm · 15 mm hand room · 2.5 mm cluster travel. Spring 62 is scaled from the maker's percentages (54 % and 25 % lower than standard); whether this pin comes with it is not confirmed.
