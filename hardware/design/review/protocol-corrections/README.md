# Light protocols corrected to match their trials: for Clinical review

**DRAFT, not sent.** 2026-12-31. No clinical reviewer is named yet. Nothing here is in the shipped library, and no app loads it.
**The rule:** "The protocols should match exactly what the research used" (the principal, 2026-12-31).

Six drafts and their zones. All parse and their references resolve. **None can run yet:** they are written for the 45 mm
helmet, which has no hardware profile, and continuous light is still refused (`OI-HEXTILE-31`).

## The drafts

| Draft | What changes from the shipped file | How close to the trial | Heat, still air, 76 °F / 86 °F (limit 39.5 °C) |
|---|---|---|---|
| [Cassano](draft-04-pbm-depression-cassano.npps) | 4 modules, not 14. 36.2 mW/cm², not 36 | **Close.** 30.6 cm² a side against 28.7. 823 nm on an 810 nm LED | 34.2 / 37.6, runs |
| [Maiello](draft-05-pbm-anxiety-maiello.npps) | 6 modules, not 14 | **Close.** 92 cm² against 80. 830 nm on an 810 nm LED | 35.3 / 38.6, runs |
| [Naeser](draft-06-pbm-tbi.npps) | Two sets of places, 10 min each, not all at once. 633 and 870 nm. No nasal light | Places match. Area is two thirds. **Needs its own LEDs.** The foot place is left out | 33.3 / 36.4, runs (at 810 nm efficiency) |
| [Papi](draft-02-pbm-mci.npps) | One place, Fp2. 850 nm, continuous, 2.5 min. Not 40 Hz | **On hold.** Eleven times the trial's area. **Needs its own LEDs and a small spot** | Whole module 53.7 / 57.0, too hot. Trial's own light 31.8 / 35.1 |
| [Wang](draft-05-pbm-anxiety-wang.npps) | One module near F5, not 6 | **On hold.** The trial lit a 1 cm spot. **Needs a small spot** | Trial's own light 30.9 / 34.2 |
| [Schiffer](draft-04-pbm-depression-schiffer.npps) | One module at a time, not 7 | Area not stated in the paper | 49.4 / 52.7, **too hot.** The trial lamp had its own fan |

Heat from [trial-area.json](../../checks/trial-area/trial-area.json): calculated, typical LEDs, settled.

## Two that cannot be drafted yet

- **Woźniak-Mitał.** Read in full ([paper](https://doi.org/10.1007/s40120-026-00927-x)). **No light was put on the head.** Active patients had tDCS (2 mA, anode F3, cathode F4, 35 cm² pads, 20 min) together with nasal light (850 nm, 40 Hz, 50 % duty, 150 mW from a 5 mm LED). Controls had sham of both. A draft needs a nasal probe with an 850 nm LED and an agreed nasal light limit (`OI-NASAL-02`). Our pads are 25 cm².
- **Chun.** The shipped file mixes two trials: 26 people is the [2025 study](https://doi.org/10.1177/15578550251369575); +3.87 against −0.74 is the [2026 study](https://doi.org/10.1177/13872877261443973) of 80. The 2026 trial lit both dorsolateral prefrontal areas, not the whole head. Whether the light was pulsed, and its area, need the full papers, which are not free to read.

**Recommended:** withdraw these two from the shipped library until they are right. They carry a trial's name and a Grade A claim for something the trial did not do.

## When is a wavelength "significantly" different?

**Proposed working rule: more than 20 nm from the peak of our LED counts as different.**

- **Why not wider:** a [study of 26 people](https://pmc.ncbi.nlm.nih.gov/articles/PMC10240350) gave the same forehead 800 nm and 850 nm light. Several brain blood-flow and metabolism measures changed with 800 and not with 850. So 50 nm matters.
- **Why not narrower:** an LED is not one wavelength. Papi's was 30 nm wide and Schiffer's 40 (full width at half height), so light within 15 to 20 nm of the peak is already in the beam.
- **Not known:** where between 20 and 50 nm the difference starts. The rule treats that gap as different. The study measured healthy young people, one session, not a treatment result. It used lasers.

| Trial | Its light | Gap from ours (810 or 660) | Result |
|---|---|---|---|
| Schiffer · Chun | 810 · 808 | 0 · 2 | Same |
| Wang · Cassano · Maiello | 820 · 823 · 830 | 10 · 13 · 20 | Same; Maiello is at the edge |
| Papi · Fradkin (autism) · Woźniak-Mitał | 850 | 40 | **Different** |
| Naeser | 870 and 633 | 60 and 27 | **Different** |
| Alzheimer's 1064, Memory Boost | 1060 to 1080 | about 250 | **Different** |

**What to build:** one extra module with **850 nm and 633 nm** LEDs would cover Papi, Fradkin and, at the edge of the rule, Naeser's 870. The 1064 nm module is already studied and out of the home range for now. The Woźniak-Mitał light belongs in the nasal probe. It is planned in [module-850.md](../../helmet45/module-850/module-850.md), not costed.

## Questions for Clinical

1. **Are these six drafts the right reading of their trials?** Yes, or which line is wrong.
2. **Papi: 2.5 minutes or 10?** The paper gives both. 60 J at 400 mW, and 42.75 J/cm² at 285 mW/cm², are both 2.5 min of steady light. The draft uses that.
   **And was 285 mW/cm² at the lamp or at the skin?** The lamp was 2 cm away and 4 cm² was irradiated. This decides whether the new module matches.
3. **Is the 20 nm rule acceptable?** Yes, or a figure.
4. **Is a small mismatch in area acceptable:** 15 % more (Maiello), 7 % more (Cassano), a third less (Naeser)?
5. **Naeser's red share** (3.3 of 22.2 mW/cm²) is worked out from the number of LEDs. Accept, or find the true split?
6. **May the drafts for Papi and Wang wait** for a module that can light a small spot? Recommended.
7. **May Woźniak-Mitał and Chun be withdrawn for now?** Recommended.

**Placement:** module numbers are the nearest to each place on the median head, 20 to 26 mm from centre to site. F3 and F4 fall between two modules. It is not tested on real heads (`REG-1`).

**Not covered:** the ten presets and Parkinson's (08). Parkinson's cites Liebert, whose head light was a 4-LED headset (240 J), used with nasal, neck and abdominal light; our file does not reproduce it.
