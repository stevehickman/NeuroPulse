# Lighting only what each trial lit

**Calculated, not measured.** 2026-12-31. From [trial-area.ts](trial-area.ts) and [trial-area.json](trial-area.json).
**The rule (the principal, 2026-12-31):** "The protocols should match exactly what the research used."
No protocol file is changed yet. Clinical has to approve each one.

**Result: heat stops being the main problem.** Face temperature in still air, against the 39.5 °C start limit. The second figure is with the worst LEDs the maker may ship.

| Trial | Modules lit | 76 °F (24.4 °C) | 86 °F (30 °C) | Our file today, 77 °F |
|---|---|---|---|---|
| Cassano, depression | 4, was 14 | 34.2 / 36.5 | 37.6 / 39.9 | 40.5 |
| Maiello, anxiety | 6, was 14 | 35.3 / 38.1 | 38.6 / 41.4 | 38.8 |
| Naeser, brain injury | 5, then 6; was 23 | 33.3 / 34.9 | 36.4 / 38.0 | 38.4 |
| Papi, mild impairment, the trial's 0.4 W | part of 1 | 31.8 / 33.0 | 35.1 / 36.3 | 49.4 |
| Papi, one whole module, continuous | 1, was 14 | **53.7** / 66.0 | **57.0** / 69.3 | 49.4 |
| Wang, anxiety, the trial's 0.24 W | part of 1 | 30.9 / 31.6 | 34.2 / 34.9 | 85.0 |
| Chun, pulsed as in our file | 2, was 23 | 36.6 / 40.2 | 40.0 / 43.6 | 54.6 |
| Chun, if the light was continuous | 2 | **57.4** / 71.5 | **60.7** / 74.8 | – |
| Schiffer, depression | 1 at a time, was 7 | **49.4** / 59.5 | **52.7** / 62.8 | 79.8 |

**Corrected the same day,** after more papers were read: F3 and F4 fall between modules 7 and 9, and 8 and 10, not at 3 and 4. Papi's dose needs
continuous light, so a whole module is too hot. Woźniak-Mitał's controls had sham tDCS. Drafts for review: [protocol-corrections](../../review/protocol-corrections/README.md).

Temperatures are settled ones. Schiffer lights each site for 4 minutes, and a module is light enough to get close to its settled temperature in that time (judged).

## What the trials used, and what our files say

| Trial | What the source says | Where our file differs | Source read |
|---|---|---|---|
| **Cassano 2018** | 823 nm, continuous, two windows of 28.7 cm² at F3 and F4, both at once, 20 to 30 min. The methods say 33.2 mW/cm², the abstract 36.2 | Lights 14 modules. Two modules a side are 27.7 to 30.6 cm², nearly exact | Paper, [PMC7864111](https://pmc.ncbi.nlm.nih.gov/articles/PMC7864111) |
| **Schiffer 2009** | 810 nm, continuous, 250 mW/cm², 4 min at F3 and 4 at F4, 4 mm from the skin. **"A cooling fan and heat sink on the LED."** Area not stated | Lights 7 modules a side. The helmet has no fan on the head | Paper, [PMC2796659](https://pmc.ncbi.nlm.nih.gov/articles/PMC2796659) |
| **Naeser 2014** | 633 and 870 nm, continuous, 22.2 mW/cm², heads of 22.48 cm². Eleven scalp places in **two sets of 10 min**, six heads on at once (one on a foot). No nasal light is described | Lights everything at once for 10 min, at 810 nm, and adds the nasal probe | Paper, [PMC4043367](https://pmc.ncbi.nlm.nih.gov/articles/PMC4043367). The 2011 report was not read |
| **Maiello 2019** | 830 nm, continuous, 30 mW/cm², 2.4 W over **80 cm²** of forehead, 20 min | Lights 14 modules, about 200 cm² | Abstract, [PubMed](https://pubmed.ncbi.nlm.nih.gov/31647775/) |
| **Papi 2022** | 850 nm, 400 mW over 1.4 cm², **one point at Fp2**, 42.75 J/cm² | Lights 14 modules at 810 nm | Paper, [PMC9551363](https://pmc.ncbi.nlm.nih.gov/articles/PMC9551363) |
| **Wang 2023** | 820 nm, continuous, 310 mW/cm², a 1 cm spot at F5 | Lights 6 modules | From the protocol file, whose author read the paper |
| **Chun 2026** | 808 nm over **both dorsolateral prefrontal areas**, 80 people, mild impairment due to Alzheimer's | Lights the **whole head**; says 26 people | Abstract, by search summary, [doi](https://doi.org/10.1177/13872877261443973) |
| **Woźniak-Mitał 2026** | 850 nm at 40 Hz **inside the nose**, with tDCS at F3 and F4 (2 mA). Controls had sham of both. No light on the head | Lights **23 head modules**, puts 660 nm in the nose, has no tDCS. The journal in the file is also wrong | Paper, [doi](https://doi.org/10.1007/s40120-026-00927-x) |

**Chun's dose does not fit our pulsing.** 4,400 J in 11 minutes at 300 mW/cm² is 22 cm² if the light was continuous, about two patches of 11 cm². Our 25 % pulsing was derived, not stated. The full paper decides it.

## What an exact match still needs

1. **The full papers** for Chun, Maiello and Wang.
2. **A small spot.** Papi's light covers about 1.4 cm² and Wang's 0.8, against 15 cm² for a module. The present LED strings are spread over the whole module, so lighting one small patch needs a change to the light board. Its heat is small.
3. **Wavelength.** The module's LEDs are 810 nm. Trials used 820, 823, 830, 850 and 633 with 870. An exact match is not possible with one near-infrared LED type. Which differences matter is a Clinical question.
4. **Placement.** The modules nearest each site are read from the layout. How well they land on F3, F4 and the rest on real heads is not tested (`REG-1`).
5. Contact and coverage: our light sits against the hair; Schiffer's sat 4 mm away.

## What it does not fix

- **Ten presets have no trial to match:** 01, 02, 03, 05 to 08 and 13 to 15. Their light levels have no source (`UC-064`). They stay too hot.
- Parkinson's (08) states no trial's light level either. It runs, but it does not reproduce a trial.
- The skin limits still apply. A published trial does not replace them.

**Assumed here:** modules 7, 9, 8, 10 (Cassano), 1 to 4, 7, 8 (Maiello), 1, 2, 11, 14, 29 then 5 to 8, 27, 28 (Naeser), 7 (Schiffer), 3 (Wang), 7 and 8 (Chun), 2 (Papi). The standard 16 are fitted, and for Naeser all 31: it needs 27, 28 and 29 added.
