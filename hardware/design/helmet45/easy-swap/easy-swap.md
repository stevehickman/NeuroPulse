# How little hand force can a module swap need?

**Status:** Study, 2026-12-30. Calculated, not built, not measured. Nothing here is adopted.

**Covers:** the 45 mm module, version 4, with its tool catch.

**Figures:** `easy-swap.json`, written by `easy-swap.ts`. (J) marks a judgement.

## The answer

- **Letting go at 1 N: possible on paper, not proven.** It takes a lever tool with a shaped cam and about 84 mm of hand travel. The figure is 0.8 N if the tool passes on 80 % of the work, and 1.3 N if it passes on half (J).
- **A plain lever of the same size does not get there.** It needs 1.6 N to let go and 1.3 N to press home, 1.9 N at the worst sizes.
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
| Let go | 40 | 2.7 | 53 |
| Press home, usual sizes | 17 | 5.2 | 33 |
| Press home, worst sizes | 25 | 5.2 | 44 |

**These differ from the module file, which says 25 N to let go and 27 N (35 at worst) to press home.**

- **Letting go is harder than the file says.** The file leaves out two things: the back of the blade rubs on the pocket wall (34 N with it), and the small step on the blade must pass the ridge (40 N with both).
- **Pressing home is easier than the file says.** The file adds two peaks that come at different depths. First the hooks climb (14 N), then the pins and post press (17 N).
- Friction is 0.2 (J) in both. Only a test piece can settle it.

## Hand force with a lever

Each cell gives hand force and hand travel. The lever passes on 80 % of the work (J).

| Ratio | Let go | Press home | Press home, worst |
|---|---|---|---|
| None | 40 N, 3 mm | 17 N, 5 mm | 25 N, 5 mm |
| 3:1 | 16.7 N, 8 mm | 7.2 N, 16 mm | 10.4 N, 16 mm |
| 5:1 | 10.0 N, 13 mm | 4.3 N, 26 mm | 6.2 N, 26 mm |
| 10:1 | 5.0 N, 27 mm | 2.2 N, 52 mm | 3.1 N, 52 mm |
| For 1 N, plain lever | 50:1, 133 mm | 22:1, 112 mm | 31:1, 161 mm |
| For 1 N, perfect cam | 67 mm | 42 mm | 55 mm |

The last row is the floor set by the work itself. No lever tool can have less hand travel at 1 N, at this loss. Several short strokes, a screw or a motor share the same work out differently. A screw needs twisting, which is hard for weak hands.

## The tool idea

![Lever tool](easy-swap.svg)

- **One tool, both jobs.** An 80 mm lever swings 60°. A switch chooses press home, or let go and lift.
- **Where the force goes.** Two claws hold in windows of the module's own pocket. The tool pushes the module against that pull. Nothing pushes on the shell, the neighbours or the head. Each claw carries at most 20 N.
- **The lever must also spread the claws.** If the hand had to snap them in, that alone would take several newtons (J).
- **Why new slots.** The claws cannot share the catch slots. While the module still stands out, the catch leaf is in the way.
- **Room.** The body, 50 mm across, clears the next modules by 5 mm. In its best direction the lever can swing down to 15° or lower at every socket. In the worst direction it stops at 39°.
- **One hand.** Once the claws hold, the tool stays by itself, and the hand only pushes the lever. The helmet must rest in its case or a stand.
- **Shaking hands.** A block on the tool finds the module's raised border first, and the slots have slanted mouths. The hand aims at a 45 mm shape and not at a 1 mm slot. The lever takes an open palm or a fist.
- **Sleeves and lost parts.** The lever is on the tool, not on the helmet, so nothing on the helmet can catch a sleeve. The tool is one piece with a place in the case. A plain U tool stays as the backup.
- **Safety of the latch.** The catch stays as strong as it is. Only the tool changes the force.
- **Not checked:** room inside the module for the new slots, the strength of the 0.7 mm wall beside a window, and dirt in the windows.

**A press arm in the case** is another way. It needs no change to the module to press home. But it pushes through the whole frame, and the helmet has to be turned for every socket. In the frame model, 45 N on one module moves the frame 0.39 mm.

## Can the module itself need less?

| Change | Effect | Cost |
|---|---|---|
| No pads for the 3 electrode pins (17, 18, 20), in a light module only | Press home 17 → 16 N | An electrode module still needs all 20 |
| Weaker pin spring, number 62, and 17 pins | 14 N, set by the hooks | A pin presses with 0.30 N, 0.17 at worst. The documents expect 0.3 to 0.5 |
| Also a 15° hook slope and slippery plastic | 10 N | Longer hooks; the plastic must be proven |
| Slippery blades | Let go 40 → 29 N | Coating wears |
| Blade slope 10° instead of 20° | 29 N; 19 N if slippery too | Blade 2.8 mm deeper, which may not fit |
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
| Take out, at most 1 N, with a 3:1 lever | **Cannot be met.** 3:1 gives about 17 N |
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

Friction 0.2 and 0.1 · 80 % and 50 % passed on · lever 80 mm and 60° · tool 80 to 120 g · claw 3 × 0.5 mm, hook 0.5, window 3 × 1.5 · body 50 mm · 15 mm hand room · 2.5 mm cluster travel. Spring 62 is scaled from the maker's percentages (54 % and 25 % lower than standard); whether this pin comes with it is not confirmed.
