# How many of the 72 predefined protocols work with this helmet

**Working file, calculated, not measured.** 2026-12-31. The library is `protocols/predefined/`: 68 protocols and 4 composites.
No protocol and no limit is changed here.

**Conditions:** the 45 mm home helmet, 76 °F (24.4 °C), a light breeze (0.3 m/s), typical LEDs, and no start above a
calculated 39.5 °C at the module face.

**These counts are for the files as they stand.** Lighting only what each trial lit changes the light rows: [trial-area.md](../trial-area/trial-area.md).
That page also found that the Woźniak-Mitał and Chun files do not describe their trials.

## Count

| Result | Count | Which |
|---|---|---|
| **Can work, no light modules** | **30** | tDCS 29 to 33 and 35 to 40 (11) · tACS 41, 42, 44 to 49 (8) · ear-clip VNS 19 to 25, 27, 28 (9) · presets 11 and 12 (2) |
| **Can work, light modules** | **6** | Parkinson's 08 · Naeser 06 · Maiello 05 · Cassano 04 · Woźniak-Mitał 01 · Stroke 09 (sites chosen by a clinician; not in the heat runs, judged from its lower light level) |
| Needs the Pro model | 12 | TMS 10 to 18 · neck VNS 26 · clinical tACS 43 and 50 |
| Runs too hot | 14 | Presets 01, 02, 03, 05, 06, 07, 08, 13, 14, 15 · Chun 01 · Papi 02 · Schiffer 04 · Wang 05 |
| Light this module does not make | 3 | 1064 nm: preset 04, clinical 03 · 850 nm: autism 07 |
| Refused by an existing rule | 3 | Retinal 09 (needs a regulatory opinion) · EMDR 10 (needs the seizure detector) · tDCS 34 (site TP3 is not on the helmet) |
| Composites | 4 | Each contains Alpha Calm, which runs too hot |
| **Total** | **72** | **36 can work** |

**In still air at 76 °F the 36 become 34:** Cassano and Woźniak-Mitał drop out. With the worst LEDs, up to 6 fewer.

## What "can work" leaves open

- The stimulation pads, ear clip, nasal probe and ear cups are not designed yet. The 30 need them, and so do Naeser, Woźniak-Mitał and Stroke.
- **The standard 16 modules cover Cassano, Maiello and Parkinson's.** Naeser and Woźniak-Mitał light 23.
- **The software refuses four of the six light protocols today** (Cassano, Maiello, Naeser, Stroke): continuous light is held back by a temporary 25 % rule, `OI-HEXTILE-31`, and by the module's old drive circuit rule, `OI-HEXTILE-30`.

## "Over a light limit"

**Only Vascular Baseline is over the average skin limit,** at 2.6 times. It is a NeurOne preset and cites no paper. The others
in the "too hot" row are stopped by module temperature. Where the 400 mW/cm² peak is judged is still open (`OI-HEXTILE-04`).

## The light levels are not all from papers

Of the 14 that run too hot, four state a trial's light level: Chun, Papi, Schiffer and Wang. **The other ten are NeurOne presets
whose level was converted from an old "percent of full power" setting and has no source** (`UC-064`).

**For the four, brightness was copied and area was not.** The files light a whole zone at the brightness a trial used on a small spot:

| Trial | Light in the trial | Light our file asks for | Ratio |
|---|---|---|---|
| Papi | 0.4 W in all | 14 modules, 15 W | about 40 |
| Wang | 0.24 W, a 1 cm spot | 6 modules, 28 W | about 115 |
| Chun | 4,400 J in all | 23 modules, 17,000 J | about 4 |
| Schiffer | one LED cluster per site, area not recorded here | 7 modules per site, 27 W | not known |

Module light field 15.28 cm² ([module.json](../../helmet45/module/module.json)); average light = level × duty × field. Trial figures
are as given in `docs/pbm_neuro_protocols.md` and the protocol files; the papers were not re-read. Zone size is already open as `OI-SESPWR-01`.

**Next check worth doing:** the same trials on one to four modules at the sites they used. Papi asks 1.26 W of heat per module,
the same as Parkinson's, which passes with three modules lit. Schiffer and Wang ask 4.4 and 5.5 W per module and may stay too hot.
Which modules a protocol lights is a Clinical decision.
