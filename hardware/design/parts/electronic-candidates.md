# Electronic part candidates: T1 helmet and hub

**Status:** Candidates only. Nothing here is approved or ordered. The one decided item is the 64-pin safety microcontroller (principal, 2026-12-26).

**Date:** 2026-12-26

**Scope:** 71 electronic slots and 193 rows for T1 (Home), two of which record that no part was found, with notes where T2 (Pro) needs room.

**Machine-readable copy:** [electronic-candidates.csv](electronic-candidates.csv), same rows and all columns.

**Basis since 2026-12-26:** one shell, 34 sockets with 20 tiles as standard, seven controller boards, and electronics split into a head board and an off-head board. Where a table here says "hub", H-BST, H-PD, H-RF, H-SC, S-CHG and S-DIS are off the head, H-INR is on both, and the rest are on the head board. The CSV file names the board. §14 lists the parts the split added.

**Requirements from:** the review notes in [../review/](../review/), and the controlled documents each row names.

## 1. How to read this

- **Opened "yes"** means the maker's datasheet was opened and the figures come from it (157 rows; three of these are a product page or selector guide, as marked). Eight more in §14 were opened for [split-architecture.md](../interfaces/split-architecture.md), one of them to its front page only.
- **"Search result only"** means the figures came from a search summary. Confirm them in the datasheet before using them.
- **"As recorded in NP-HW-HEXTILE-001"** means that document states the figures and the datasheet was not opened again here.
- **Verdicts:** GOOD meets the requirements that have numbers, with any limit written beside it. POSSIBLE has a stated gap. LEAD needs its datasheet before it can be judged. FAILS and Avoid give the reason.
- "GOOD" does not mean the circuit works. Nothing has been built or measured.
- Lifecycle marked "addendum" comes from the orderable-parts list at the end of the datasheet, on the datasheet's own date.
- No cost figures are recorded here.
- Section 2 has the answers that matter most. Sections 4 to 11 and 14 hold the tables.

## 2. Main answers

### 2.1 Tile LEDs

**Superseded, 2026-12-26: the tile LEDs are chosen for the bench test.** The tile now has 61 sites at 4.4 mm: **28 near-infrared LEDs in 4 strings of 7, and 24 red in 2 strings of 12** ([tile.md](../tile/tile.md) §3, §4). The standard 20 tiles need 560 and 480.

| Colour | First choice | Efficiency, warm | Limits |
|---|---|---|---|
| Near-infrared | Luminus SST-10-IRD-B130H-V810 | 59 % typical, 45 % at worst | The maker's datasheet has been read (PDS-003127 Rev 05). It sells one light group, 565 mW or more, and **no voltage group can be ordered.** One maker only |
| Red | Cree LED XP-L Photo Red S Line | About 87 % | Its curves stop at 100 mA; the dimmest protocols need 5 to 20 mA |

The rest of this section is the search on the old 3.80 mm lattice with 45 near-infrared sites. It is kept as history.

**808-830 nm: one part can reach the target on paper. None is verified.** The best found is Lumixtar WL-3P3030EP120IR-830, 3.24 × 3.0 mm, which fits the 3.80 mm lattice when lined up with a row.

The table is calculated for the near-infrared channel alone, 45 sites, light on. The target is 95 mW per emitter, about 400 mW/cm². Average heat falls with the duty.

| Part | Drive | Light per emitter | Irradiance | Shortfall | Electrical power per tile | Heat per tile | Sites for 400 mW/cm² |
|---|---|---|---|---|---|---|---|
| Design target | 150 mA | 95 mW | 403 mW/cm² | - | 10.8 W | 6.5 W | 45 |
| Lumixtar 3030, 830 nm | 265 mA | 94 mW | 400 mW/cm² | none | about 19 W | about 15 W | 45 |
| Lumixtar 3030, 830 nm | 180 mA, the command limit | 64 mW | 273 mW/cm² | 32 % | about 13 W | about 10 W | 67 |
| Lumixtar 2835, 810 or 830 nm | 150 mA, its maximum | 60 mW | 254 mW/cm² | 37 % | 12.2 W | 9.5 W | 71 |
| Ushio SMT830 | 100 mA, its maximum | 54 mW | 229 mW/cm² | 43 % | about 7.2 W | about 4.8 W | 79 |
| Ushio SMT830D | 100 mA, its maximum | 50 mW | 212 mW/cm² | 47 % | about 7.2 W | about 5 W | 85 |
| Ushio SMT810 | 100 mA, its maximum | 48 mW | 204 mW/cm² | 49 % | about 7.2 W | about 5 W | 89 |

- The figures use typical flux at 25 °C, scaled in proportion to current where the datasheet gives another current. They take about 1.6 V where no voltage is given at that current. A warm tile gives less light.
- At the lowest flux Lumixtar allows (200 mW at 700 mA), the 3030 part needs about 330 mA.
- **What the 3030 part would cost the design:** a current command above 180 mA, a regulator above 150 mA, about 0.8 A for this channel at 24 V, and about 15 W of heat against 6.5 W. These are design changes, not part choices.
- **Lumixtar's datasheets are weak.** They give no thermal resistance or life data, some contradict themselves, and the same curve shapes appear on different parts. Samples must be measured before anyone relies on them.
- **Ushio is the better-documented maker**, but its parts reach about half the target.

**Lattice option (`OI-HEXTILE-22`), for information only:**

- Keeping 45 near-infrared sites works only with the 3030 part at about 265 mA.
- Holding the drive at 150 mA needs about 71 sites using a 60 mW part. With 45 red sites that is 116 in the same area, a pitch of about 3.35 mm instead of 3.80 mm.
- Lumixtar's 2.0 × 1.6 mm part would fit that pitch. The 2835 red parts would not, so the red LED would have to change too.

**660-670 nm: workable, not closed.** No maker states a minimum current, so `OI-HEXTILE-29` is not settled by a datasheet.

- **Cree JE2835AHR** has the best low-current data. Its curve is nearly straight down to 10 mA, about 41 mW/cm². The lowest target, 22 mW/cm², needs about 5 mA, below the end of the curve.
- Cree sells one wavelength bin, 650-670 nm, so some parts could fall below 660 nm.
- **Luminus MP-2835-1100-DR** is confirmed on the maker's page at 63 mW and 60 mA. Its datasheet host is still blocked.
- A bench run at 5-30 mA is needed for either.

### 2.2 Tile photodiode

**The concern in `OI-HEXTILE-26` is confirmed from the datasheet.** Hamamatsu rates the G12180-010A from 0.9 µm. Its curve starts at 0.8 µm at about 0.1 A/W, and nothing is given at 660 nm.

- **T1-A:** Vishay VEMD4080X02 is a good candidate. It is 2 × 1.25 mm, and its response is about 81 % of peak at 660 nm and 98-99 % at 808-830 nm.
- **T1-C:** the same part sees 1064 nm at about 24 % of peak, roughly 0.15 A/W by calculation. The choice is to accept the weak reading, or to add a second diode type for 1064 nm.
- **One part for 660 to 1064 nm:** none fits. Hamamatsu G10899-01K covers the range but comes in a can. Its surface-mount K12728-010K is 8 mm square. Roithner's LAPD-1-06-17-LCC is still only a lead.
- NP-HW-HEXTILE-001 §5 uses about 0.90 A/W at 1064 nm. The G12180 datasheet gives 0.9 A/W at 1.3 µm, and its curve reads about 0.6 A/W at 1064 nm. The dose figures that use 0.90 need checking.

### 2.3 Slots with no verified candidate

These slots have no candidate that is both rated GOOD and read from an opened datasheet.

| Slot | What is missing |
|---|---|
| LED-A | A low-current bench run, and a wavelength bin that starts at 660 nm |
| LED-B | A bench result. The chosen part is rated from its datasheet only. See section 2.1 |
| C-MUXPD | On-resistance at 3.3 V: TMUX1108 is 8.75 Ω at most, against a 4 Ω limit |
| C-MUXEL | A leakage limit, though the part is likely not needed on T1 |
| H-L, H-MMC, H-I2CD | The makers' sites were blocked or refused. Leads are listed |
| H-STOUT | A compliance voltage, which no document states |
| G-DRV | An answer from the makers on whether full scale is truly continuous current |
| G-LEDR, G-LEDN | A size, current and flux for the goggle micro-LEDs, then a part |
| F-FLX | A sensor for the third axis that fits a 2.0-2.5 mm station |

For H-RF, the only opened good part covers Bluetooth alone. Both single-chip radios are search results only.

## 3. Problems found in the documents

These need a change in the owning document. Nothing was changed there.

1. NP-HW-HUB-001 §8.1 prints DG2788A as SOT-23-8. Its datasheet shows only a 16-lead miniQFN, 2.6 × 1.8 mm.
2. The 32-pin STM32G071 has too few I/O for the recorded need plus six contact-check inputs. **Closed 2026-12-26:** the principal chose the 64-pin package, subject to the pin-map review by Safety (`OI-HUB-C20`, `OI-SWCI-58`). The documents still need the change.
3. The 4 Ω photodiode-multiplexer limit at 3.3 V (`OI-HUB-C02`) rules out the one part opened that passes on leakage. Check where the 4 Ω comes from before searching further.
4. Integrated LED regulators have a resistor-set cap but dim by switching. The document's 8-bit current command needs a discrete circuit, or a change to the command.
5. Nine EEG sites, once Oz is counted, need more than one 8-channel chip.
6. PCA9548A, PCA9615 (DPJ version) and TPS25750 have orderable versions that are ending or not for new designs.
7. Supply voltage for the 22 F store, compliance voltage and isolation class for stimulation, and noise and range for the fluxgate are not stated anywhere read. Parts for those slots cannot be settled until they are.
8. NP-HW-HEXTILE-001 §5 states about 0.90 A/W at 1064 nm for the InGaAs diode; the datasheet curve reads about 0.6 (section 2.2).

## 4. Priority 1: tile LEDs

**Rows without "61-site" in their requirement were judged on the old lattice.** Fit there means the 3.80 mm lattice rule. "mW/cm² at 45 sites" is computed from the flux per emitter over a 10.61 cm² tile, so 400 mW/cm² is about 94.3 mW per emitter. Every such figure here is a calculation, not a measurement.

### Slots

| Slot | Board | Function | Requirement and source | Open item |
|---|---|---|---|---|
| LED-A | T1-A and T1-C tile | CH_A emitter, 660-670 nm | Body ≤3.29 mm square, or ≤3.80 × 3.29 mm aligned to a row. ≤94.3 mW per emitter at the 400 mW/cm² peak; library targets need 5.2-75.9 mW. No rated minimum current above about 5 mA (derived from the 5.2 mW target). N × Vf between 22.4 V and 24 V less driver dropout. Drive 120-180 mA for L70 of 80,000-100,000 h. (Note B §1; NP-HW-HEXTILE-001 §2 R-6, §4.1, §4.3, §8.1.1) | `OI-HEXTILE-02`, `OI-HEXTILE-22`, `OI-HEXTILE-29` |
| LED-B | T1-A and T1-C tile | CH_B emitter, 808-830 nm | Same body, power, minimum-current, string and life rules as LED-A. Design target 1.60 V and 95 mW at 150 mA. (Note B §1; NP-HW-HEXTILE-001 §4.1, §4.3, §8.1) | `OI-HEXTILE-02`, `OI-HEXTILE-22`, `OI-LED-W1` |

### Candidates

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| LED-A | XLamp XP-L Photo Red S Line | Cree LED | 3.45 mm square, 2.48 ± 0.13 mm high | 1,085-1,185 mW and 1.92 V typical at 700 mA; 1.15 K/W; 125°; 650-670 nm in 5 nm groups. About 87 % at 100-117 mA, 60 °C (calculated). No minimum current stated; curves start at 100 mA | current datasheet, 2025 | <https://downloads.cree-led.com/files/ds/x/XLamp-XPL-PhotoRed.pdf> | yes | GOOD. First choice; bench-test below 100 mA |
| LED-A | GH CSSRM6.24 | ams OSRAM | 3.0 mm square, 2.17 mm high | 1,113 mW and 1.97 V typical at 700 mA; 1.1 K/W; 120°; 660 nm peak. About 88 % at 200 mA, cold. Not below 100 mA (maker), about 342 mW/cm² here | current datasheet v1.2, 2025-01-02 | <https://look.ams-osram.com/m/5d8771543e5fc8f7/original/GH-CSSRM6-24.pdf> | yes | POSSIBLE. Efficient, but its minimum current bars most protocols |
| LED-A | MP-2835-1100-DR | Luminus | 2835, 3.5 × 2.8 mm | 63 mW and 2.0 V at 60 mA, 660 nm peak (maker page). 200 mA maximum, no minimum current, and 655 nm peak on another maker page (search result only). As recorded in NP-HW-HEXTILE-001: 88 mA reaches 400 mW/cm²; lowest targets rest on extrapolation to about 5-8 mA | Listed as a current product (maker page) | <https://www.luminus.com/products/standardmidpower> | yes (product page only; datasheet host blocked) | POSSIBLE. No minimum current was found stated; needs a low-current bench run and the wavelength bin in writing |
| LED-A | JE2835AHR (J Series 2835 photo red) | Cree LED | 2835, 3.5 × 2.8 × 0.7 mm | 130 mW minimum, 138 mW typical at 140 mA; 2.15 V typical, 2.3 V maximum; 250 mA maximum; 9 °C/W. Flux curve is near straight from 250 mA down to 10 mA, where it ends at about 7 % (about 10 mW, 41 mW/cm²). No minimum current is stated. About 95 mA gives 400 mW/cm², at about 2.05 V, so 11 in series is about 22.6 V. One wavelength bin only, 650-670 nm | No notice in the datasheet (Rev 3A) | <https://downloads.cree-led.com/files/ds/j/JSeries-2835-Color.pdf> | yes | POSSIBLE. Best published low-current data. Two gaps: the only wavelength bin allows 650-660 nm, and the lowest target needs about 5 mA, below the end of the curve |
| LED-A | WL-05P2835EP120R-660 | Lumixtar | 2835, 3.5 × 2.8 mm, ±0.1 | 660-665 nm peak; 1.8-2.4 V, 2.0 V typical at 150 mA; 150 mA maximum. Output given in lumens only (5-10 lm). No minimum current, life or thermal-resistance figure | not seen | <https://img.lumixtar.com/wp-content/uploads/2025/10/660nm-Lumixtar-0.5W-2835-smd-led-WL-05P2835EP120R-660-Datasheet.pdf> | yes | POSSIBLE. The only opened datasheet whose peak-wavelength limits stay inside 660-670 nm; radiant output needed |
| LED-A | L1SP-DRD0002800000 | Lumileds | 2835, 3.5 × 2.8 mm | About 112 mW at 120 mA; published curve starts at 25 mA (about 99 mW/cm²) | not seen | <https://lumileds.com> | no (figures as recorded in NP-HW-HEXTILE-001) | POSSIBLE. Behaviour below 25 mA not published |
| LED-A | GH DASPA2.24 | ams OSRAM | 2.2 × 2.6 mm | 98.3 mW at 100 mA; minimum current 30 mA, a floor near 125 mW/cm² | not seen | <https://ams-osram.com> | no (figures as recorded in NP-HW-HEXTILE-001) | FAILS the lowest library targets; fits at any rotation |
| LED-A | GH CSSRM5.24 | ams OSRAM | 3.0 mm square | About 233 mW and 1.78 V at 150 mA; minimum current 100 mA | not seen | <https://ams-osram.com> | no (figures as recorded in NP-HW-HEXTILE-001) | FAILS. No legal current cap (OI-HEXTILE-29) |
| LED-A | VLMD31 series | Vishay | PLCC-2 | 650 nm peak, 648 nm dominant at 10 mA | not seen | <https://www.vishay.com> | yes | FAILS. Outside 660-670 nm |
| LED-B | SST-10-IRD-B130H-V810 | Luminus | 3.45 mm square, 1.98 ± 0.05 mm high | 625 mW and 3.0 V typical at 350 mA; 565 mW least, ±6 %; 2.8-3.2 V; 2.4 K/W; 130°; 810 nm. About 59 % at 90 mA, 60 °C, and 45 % at worst, 80 °C (calculated; curves start at 100 mA). One light group; no voltage group can be ordered. No life figure | Active (product page); datasheet PDS-003127 Rev 05 | <https://download.luminus.com/datasheets/Luminus_SST-10-IRD-BxxH_810_Datasheet.pdf> | yes | GOOD on typical figures, misses 50 % at worst. First choice; bench-test |
| LED-B | WL-3P3030EP120IR-830 | Lumixtar | 3.24 × 3.0 × 0.6 mm, ±0.1 | 825-835 nm; 200-300 mW, 250 typical, and 1.4-1.8 V at 700 mA; 700 mA maximum; 1.2 W. By linear estimate about 265 mA gives 94 mW, 400 mW/cm² at 45 sites. No thermal resistance or life figure; the current axis of its flux curve is misprinted | not seen | <https://img.lumixtar.com/wp-content/uploads/2022/03/830nm-Lumixtar-3W-3030-smd-led-WL-3P3030EP120IR-830-Datasheet.pdf> | yes | POSSIBLE. Best found: fits row-aligned, in band, and reaches the target on paper. Needs about 265 mA against the 180 mA command range, and more heat; little-known maker |
| LED-B | WL-1P3030EP120IR-810 | Lumixtar | 3.24 × 3.0 × 0.6 mm, ±0.1 | 805-810 nm, 807.5 typical; 200-300 mW and 1.6-1.8 V at 700 mA; 700 mA maximum; 1 W, less than 700 mA at 1.7 V. The product page says 100-200 mW at 350 mA | not seen | <https://img.lumixtar.com/wp-content/uploads/2025/11/810nm-Lumixtar-SMD3030-1W-IR-LED-WL-1P3030EP120IR-810-Datasheet.pdf> | yes | FAILS as binned: mostly below 808 nm. Same output as the 830 nm part |
| LED-B | WL-05P2835EP120IR-810 | Lumixtar | 2835, 3.5 × 2.8 × 0.65 mm, ±0.1 | 805-815 nm, 810 typical; 50-70 mW, 60 typical, and 1.6-2.0 V at 150 mA; 150 mA maximum. 254 mW/cm² at 45 sites (212-297). No thermal resistance or life figure | not seen | <https://img.lumixtar.com/wp-content/uploads/2025/06/810nm-Lumixtar-SMD2835-0.5W-IR-LED-WL-05P2835EP120IR-810-Datasheet.pdf> | yes | FAILS the target: 37 % short at its maximum current. Lower wavelength limit is 805 nm |
| LED-B | WL-05P2835EP120IR-830 | Lumixtar | 2835, 3.5 × 2.8 × 0.65 mm, ±0.1 | 825-835 nm; 50-70 mW and 1.6-2.0 V at 150 mA; 150 mA maximum. The 0.2 W power rating is below 150 mA at 1.8 V, so the datasheet contradicts itself | not seen | <https://img.lumixtar.com/wp-content/uploads/2025/06/830nm-Lumixtar-0.5W-2835-smd-led-WL-05P2835EP120IR-830-Datasheet.pdf> | yes | FAILS the target: 37 % short |
| LED-B | WL-05P2016EP140R-810 | Lumixtar | 2.0 × 1.6 × 1 mm, ±0.1 | 805-810 nm, 808 typical; 50-70 mW and 1.4-1.8 V at 150 mA; 150 mA maximum | not seen | <https://img.lumixtar.com/wp-content/uploads/2025/10/810nm-Lumixtar-SMD2016-0.5W-IR-LED-WL-05P2016EP140R-810-Datasheet.pdf> | yes | FAILS the target at 45 sites: 37 % short. Small enough for a finer lattice; lower wavelength limit is 805 nm |
| LED-B | SMT830D | Ushio | 3.5 × 2.7 × 1.8 mm, ±0.2 | 820-840 nm; 18 mW minimum, 25 mW typical, and 1.5 V typical, 1.8 V maximum, at 50 mA; 100 mA maximum; 230 mW; 80 K/W. By linear estimate about 50 mW at 100 mA, 212 mW/cm² at 45 sites (153 at minimum flux) | Current; preliminary datasheet, 2025-10 | <https://www.ushio.co.jp/en/products/product_file/file/SMT830D.pdf> | yes | FAILS the target: 47 % short at its maximum current. Best documented |
| LED-B | SMT810 | Ushio | 3.5 × 2.7 × 1.8 mm, ±0.2 | 800-820 nm; 24 mW and 1.6 V typical, 2.0 V maximum, at 50 mA; 100 mA maximum; 200 mW; 80 K/W. About 48 mW at 100 mA, 204 mW/cm² | Not discontinued: the maker list names it as the successor to SMC810 | <https://www.ushio.co.jp/en/products/product_file/file/SMT810.pdf> | yes | FAILS the target: 49 % short. Lower wavelength limit is 800 nm |
| LED-B | SMT830 | Ushio | not read | 820-840 nm; 27 mW and 1.6 V typical, 1.8 V maximum, at 50 mA; 100 mA maximum; 180 mW; 80 K/W. About 54 mW at 100 mA, 229 mW/cm² | Not on the maker discontinued list, which names it as the successor to SMC830; a search result marks it not for new designs | <https://www.ushio.co.jp/en/products/product_file/file/SMT830.pdf> | yes | FAILS the target: 43 % short |
| LED-B | VSMY98145DS | Vishay | 3.85 × 3.85 × 2.24 mm | 810 nm typical; 1000 mW and 3.3 V typical at 1 A; 1 A maximum | Datasheet Rev 1.1, 2022-01-27 | <https://www.vishay.com/docs/84368/vsmy98145ds.pdf> | yes | FAILS. Does not fit the lattice |
| LED-B | SST-10-IRD-810 and SST-06 | Luminus | 3.45 mm square, 3.65 mm maximum | 810 nm; about 220 mW and 2.82-2.85 V at 150 mA | not seen | <https://www.luminus.com> | no (figures as recorded in NP-HW-HEXTILE-001) | FAILS at 3.80 mm; needs a 4.21 mm pitch |
| LED-B | SFH 4703AS | ams OSRAM | 3.85 mm square | 810 nm | Discontinued (product page) | <https://ams-osram.com> | yes (product page only) | FAILS on size and lifecycle |
| LED-B | VSMG2700 | Vishay | PLCC-2, 3.5 × 2.8 × 1.75 mm | 830 nm; 40 mW, distributor listing | Datasheet no longer on the maker site; absent from the maker selector guide | <https://www.vishay.com/docs/49495/sg2123_emitters_detectors_sensors.pdf> | yes (selector guide only) | FAILS on lifecycle, by inference |

## 5. Priority 2: tile photodiode

Relative response values were read by eye from the datasheet curves, so treat them as ±3 points. Responsivity in A/W is computed from them.

### Slots

| Slot | Board | Function | Requirement and source | Open item |
|---|---|---|---|---|
| PD | T1-A and T1-C tile | PD1 and PD2 dose photodiodes | Usable response at every wavelength the tile emits: 660-670 and 808-830 nm on T1-A, plus 1064 nm on T1-C. PD1 occupies lattice site 0, so it must fit a 3.80 mm site. Photocurrent 14-72 µA; amplifier on the cluster controller. (Note B §1, §2; NP-HW-HEXTILE-001 §5, §7.2) | `OI-HEXTILE-26` |

### Candidates

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| PD | VEMD4080X02 | Vishay | 2 × 1.25 × 0.7 mm | Silicon, 0.375 mm² active area. Peak 870 nm. Relative response about 81 % at 660, 98 % at 808, 99 % at 830, 24 % at 1064 nm. 2.3 µA at 1 mW/cm², 850 nm. Dark current ≤3 nA at 10 V. AEC-Q102 | Datasheet Rev 1.2, 2026-11-03 | <https://www.vishay.com/docs/80403/vemd4080x02.pdf> | yes | GOOD for T1-A. For T1-C it sees 1064 nm only weakly, on a steep part of the curve that moves with temperature |
| PD | SFH 2704 | ams OSRAM | 2.0 × 1.8 × 0.6 mm | Silicon, 400-1100 nm, 1.51 mm² active area, peak near 900 nm | not seen | <https://ams-osram.com/products/photodetectors/photodiodes/osram-chip-led-sfh-2704> | no (search result only) | POSSIBLE second source for T1-A; datasheet needed |
| PD | VEMD8080 | Vishay | 4.8 × 2.5 × 0.48 mm | Silicon, 4.6 mm². About 83 % at 660, 98 % at 808, 19 % at 1064 nm | No notice in the datasheet | <https://www.vishay.com/docs/84565/vemd8080.pdf> | yes | FAILS. Longer than one lattice site |
| PD | VEMD6060X01 | Vishay | 4 × 2 × 1.05 mm | Silicon, 0.85 mm², 380-1070 nm, peak 820 nm. Dark current 5 nA maximum | No notice in the datasheet | <https://www.vishay.com/docs/84296/vemd6060x01.pdf> | yes | FAILS the 3.80 mm site by 0.2 mm; possible only if site 0 is relaxed |
| PD | VEMD5060X01 | Vishay | 5 × 4 × 0.9 mm | Silicon, 7.5 mm². About 80-83 % at 660, 100 % at 808, 8 % at 1064 nm | No notice in the datasheet | <https://www.vishay.com/docs/84278/vemd5060x01.pdf> | yes | FAILS on size |
| PD | G12180-010A (part now named) | Hamamatsu | TO-18 can | InGaAs, rated 0.9-1.7 µm. The curve starts at 0.8 µm at about 0.1 A/W; nothing is given at 660 nm. About 0.6 A/W at 1064 nm, read from the curve; 0.9 A/W is its value at 1.3 µm | No notice in the datasheet | <https://www.hamamatsu.com/content/dam/hamamatsu-photonics/sites/documents/99_SALES_LIBRARY/ssd/g12180_series_kird1121e.pdf> | yes | FAILS at 660 nm, and outside its rating at 808-830 nm. A can does not suit the tile face |
| PD | G10899-01K | Hamamatsu | TO-18 can | InGaAs, 0.5-1.7 µm, 1 mm active diameter. 0.22 A/W at 650, 0.45 at 850 nm typical; about 0.7 at 1064 nm, read from the curve | No notice in the datasheet | <https://www.hamamatsu.com/content/dam/hamamatsu-photonics/sites/documents/99_SALES_LIBRARY/ssd/g10899_series_kird1109e.pdf> | yes | One diode covers 660 to 1064 nm, but FAILS on package |
| PD | K12728-010K | Hamamatsu | Ceramic surface mount, 8.0 × 8.0 × 2.4 mm | Silicon over InGaAs, two outputs, 0.32-1.7 µm. About 0.33 A/W at 660 and 0.40 at 808-830 nm, read from the curve; 1064 nm falls where the two halves cross | No notice in the datasheet | <https://www.hamamatsu.com/content/dam/hamamatsu-photonics/sites/documents/99_SALES_LIBRARY/ssd/k12728-010k_kird1128e.pdf> | yes | FAILS on size |
| PD | LAPD-1-06-17-LCC | Roithner | 6-pad ceramic carrier; size not read | InGaAs, 600-1700 nm, 1 mm. Can-packaged sibling: 0.20-0.25 A/W at 650, 0.35-0.40 at 850 nm | not seen | <https://www.roithner-laser.com> | no (search result only) | LEAD for one part on T1-C; size and datasheet needed |

## 6. Priority 3: tile electronics

The regulator meets the fixed ceiling, but none of the integrated parts takes the document's 8-bit analogue current command. That is a circuit choice, not only a part choice.

### Slots

| Slot | Board | Function | Requirement and source | Open item |
|---|---|---|---|---|
| T-U3 | tile | LED current regulator | Conducting current at or below a cap set by a fixed reference that no firmware can raise. Current command 0-180 mA in 8 bits. Low dropout on a 24 V rail. Per string or per channel not decided. (Note B §2; NP-HW-HEXTILE-001 §6.2 REQ-TDRV-01, §8.1.1) | `OI-HEXTILE-24`, `OI-HEXTILE-27`, `OI-HEXTILE-18` |
| T-U4 | tile | Time-average limiter | Must bound the time-average, not only the peak; the existing duty limiter must be redesigned. (Note B §1; NP-HW-HEXTILE-001 §6.2 REQ-TDRV-02) | `OI-HEXTILE-30` |
| T-U5 | T1-A tile | 70 °C cutoff, independent of the microcontroller and of the tile's NTC | Hardware backstop near 70 °C (NP-FMEA-001 FMEA-M04-04). Must stop the light with one transistor shorted. (tile.md §6) | `OI-FMEA-06` |
| T-Q1 | tile | Low-side switch, 2 or 3 per tile | 24 V rail; on at 3.3 V gate; threshold 0.4-1.0 V; 180 mA per string. (Note B §2; NP-HW-HEXTILE-001 §6.2) | none |
| T-U1 | tile | Tile microcontroller | 8 to 15 I/O; 12-bit ADC; I2C target with address-match wake, a second address and arbitration-loss detect; ≤2 mA standby; unique ID; about 128 bytes of rewritable storage for the odometer; about 20 pins. (Note B §1, §2; NP-HW-HEXTILE-001 §6.2, §8.3) | `OI-FWTILE-03` |
| T-RT1 | tile | Tile temperature sensor | 10 kΩ, B25/85 3435. (Note B §1; NP-HW-HEXTILE-001 §6.2) | none |

### Candidates

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| T-U3 | TPS92612-Q1 | Texas Instruments | SOT-23-5, 2.9 × 1.6 mm | 4.5-40 V; 150 mA maximum; cap set by one resistor, ±4.6 %; dropout 700 mV maximum at 150 mA; one per string | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps92612-q1> | yes | GOOD for a per-string fixed cap. Dims by switching only, so the current command needs another way in; 150 mA is below the 180 mA command range |
| T-U3 | TPS92611-Q1 | Texas Instruments | HVSSOP-8 | 300 mA; open and short detection; same resistor-set method | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps92611-q1> | yes | GOOD where strings are paired; same dimming limit |
| T-U3 | TLV9061 op-amp with LM4040 reference, FET and sense resistor | Texas Instruments | X2SON and SC70 2.0 × 1.25 mm | Offset ±0.3 mV typical, 10 MHz, 1.8 V supply; reference to 0.1 % | Active (datasheet package addendum); some LM4040 variants obsolete | <https://www.ti.com/lit/gpn/tlv9061> | yes | GOOD. Takes an analogue command under a fixed ceiling, with more parts on a 22 × 14 mm board |
| T-U4 | TLV7011 or dual TLV7012 comparator with an averaging network | Texas Instruments | X2SON 0.8 × 0.8 mm; dual WSON 2 × 2 mm | 1.6-6.5 V; 260 ns; 5 µA | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tlv7011> | yes | GOOD building block for an average-current trip; circuit not designed |
| T-U4 | SN74LVC1G123 monostable | Texas Instruments | 8-pin small outline | 1.65-5.5 V; retriggerable; up to 100 % duty | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g123> | yes | POSSIBLE. Bounds pulse time only, so it does not meet the need alone |
| T-U5 | TMP390 A2 | Texas Instruments | SOT-563, 1.6 × 1.6 mm | Set by one resistor, 18.7 kΩ for 70 °C; ±1.5 °C to 70 °C; hysteresis 5, 10 or 20 °C; open-drain; trip-test input; 0.5 µA | current datasheet | <https://www.ti.com/lit/ds/symlink/tmp390.pdf> | yes | GOOD. It resets itself when cool; Safety must accept that |
| T-U5 | TMP708 | Texas Instruments | SOT-23-5 | Set by one resistor; ±3 °C maximum from 60 to 100 °C; hysteresis 10 or 30 °C; open-drain; 40 µA | current datasheet | <https://www.ti.com/lit/ds/symlink/tmp708.pdf> | yes | GOOD. Larger; no trip-test input seen |
| T-Q1 | Si2336DS | Vishay | SOT-23 | 30 V; threshold 0.4-1.0 V; 46 mΩ maximum at 2.5 V gate | Datasheet Rev B, 2013 | <https://www.vishay.com/docs/71978/si2336ds.pdf> | yes | GOOD. Matches the stated class and footprint |
| T-Q1 | CSD17382F4 | Texas Instruments | 1.0 × 0.6 × 0.36 mm | 30 V; 67 mΩ at 2.5 V gate; threshold 0.9 V typical; 2.3 A | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/csd17382f4> | yes | GOOD where board space is short |
| T-Q1 | CSD17483F4 | Texas Instruments | 1.0 × 0.6 mm type | 30 V; 240 mΩ at 2.5 V gate; threshold 0.85 V typical | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/csd17483f4> | yes | POSSIBLE; higher loss |
| T-Q1 | IRLML6344 (part now named) | Infineon | SOT-23 | 27 mΩ, as recorded | not seen | <https://www.infineon.com> | no (figures as recorded in NP-HW-HEXTILE-001) | POSSIBLE; current datasheet not opened |
| T-U1 | STM32C011F6 | STMicroelectronics | UFQFPN20 3 × 3 mm; TSSOP20 | 32 KB flash, 6 KB RAM; up to 18 I/O; 12-bit ADC; I2C at 1 MHz with several 7-bit target addresses and wake from Stop; 2.0-3.6 V | Production data | <https://www.st.com/resource/en/datasheet/stm32c011f6.pdf> | yes | GOOD. No EEPROM, so the odometer needs flash emulation; unique ID to confirm |
| T-U1 | MSPM0C1104 | Texas Instruments | 20-pin WQFN 3 × 3 mm; 20-pin VSSOP 5.1 × 4.9 mm | 16 KB flash, 1 KB RAM; 18 I/O; 10 ADC channels; I2C wake from Stop; unique die ID | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/mspm0c1104> | yes | GOOD on I/O; 1 KB RAM is small and the second address was not confirmed |
| T-U1 | MSPM0L1306 | Texas Instruments | 24-pin VQFN 4 × 4 mm (20 I/O); 32-pin 5 × 5 mm (28 I/O) | 64 KB flash, 4 KB RAM; 12-bit ADC; two op-amps and a comparator inside; 1.62-3.6 V | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/mspm0l1306> | yes | GOOD. Its op-amps could serve the regulator, but a firmware-set part cannot be the independent ceiling |
| T-U1 | ATtiny426 (class now named) | Microchip | 20-pin VQFN 3 × 3 mm; SSOP; SOIC | 18 I/O; 12-bit differential ADC; I2C with dual address match and wake; 128 B EEPROM; 10-byte serial number; 4 KB flash, 512 B RAM | not seen | <https://ww1.microchip.com/downloads/en/DeviceDoc/ATtiny424-426-427-824-826-827-DataSheet-DS40002311A.pdf> | yes | GOOD. Covers 15 I/O and the odometer without flash emulation. ATtiny826 or 1626 gives more memory in the same pins |
| T-U1 | ATtiny427 | Microchip | 24-pin VQFN, 4 × 4 mm | 22 I/O; otherwise as ATtiny426 | not seen | <https://ww1.microchip.com/downloads/en/DeviceDoc/ATtiny424-426-427-824-826-827-DataSheet-DS40002311A.pdf> | yes | GOOD; most room. The 14-pin ATtiny424 has 12 I/O, too few for the upper case |
| T-RT1 | NTCS0603E3103*LT | Vishay | 0603 | 10 kΩ; B25/85 3435 ±1 %; 1, 2, 3 or 5 % | No notice in the datasheet | <https://www.vishay.com/docs/29056/ntcs0603e3t.pdf> | yes | GOOD. Exact match |
| T-RT1 | NTCS0402E3103*L1T | Vishay | 0402 | 10 kΩ; B25/85 3490 ±1 % | Current; replaces an older part number | <https://www.vishay.com/docs/29003/ntcs0402e3t.pdf> | yes | POSSIBLE; needs a changed conversion table |

## 7. Priority 4: cluster controller

The one-shell layout puts 34 sockets on seven controller boards. The redrawn boards need one or two local analogue areas each, so C-TIA, C-GAIN and C-MUXNTC rise from 7 to 12 a helmet ([board-envelopes.md](../interfaces/board-envelopes.md) §2). Requirements were written for the older four-to-eighteen controller plans, so counts may change.

### Slots

| Slot | Board | Function | Requirement and source | Open item |
|---|---|---|---|---|
| C-MUXPD | cluster controller | 16:1 photodiode multiplexer | 3.3 V supply; on-resistance ≤4 Ω; off-leakage ≤±5 nA at 85 °C; charge injection ≤5 pC. (Note C §1; NP-HW-HUB-001 §6.2) | `OI-HUB-C02` |
| C-MUXNTC | cluster controller | 8:1 temperature-sensor multiplexer | Eight 10 kΩ sensors; no numeric limit stated. (Note C §1) | none |
| C-MUXEL | cluster controller | Electrode multiplexer, up to 16 inputs | Low leakage; no limit stated. Gate 1 puts EEG electrodes in a soft net and stimulation in separate pads, so no T1 tile carries an electrode and this part is likely not needed on T1. Keep the footprint for T2 or a later T1-B tile. This is an inference until OI-EEGNET-01 closes. (Note C §1; PROGRAM_PLAN.md §8) | `OI-EEGNET-01` |
| C-TIA | cluster controller | Photodiode amplifier | Zero-drift; offset ≤200 µV; 14-72 µA into 22.1 kΩ or 47 kΩ. (Note C §1) | `OI-HEXTILE-26` |
| C-GAIN | cluster controller | Amplifier gain switch | Selects two feedback resistors; the document prints DG2788A in SOT-23-8. (Note C §1; NP-HW-HUB-001 §8.1) | none |
| C-I2C | cluster controller | I2C switch, 8 channels | 400 kHz; one segment per cluster; 3.3 V. (Note C §1; NP-HW-HEXTILE-001 §8.2) | none |
| C-LSW | cluster controller | 24 V load switch | Switches one cluster on the 24 V rail. The whole vault load of about 1.46 A can fall on one cluster. (Note C §1) | `OI-HUB-C18` |
| C-NOR | cluster controller | 8-input NOR | At 3.3 V. (Note C §1) | `OI-SHELL2-15` |
| C-AND | cluster controller | 3-input AND at 3.3 V | At 3.3 V. (Note C §1) | `OI-SHELL2-15` |
| C-MCU | cluster controller | Controller microcontroller | STM32G071 in UFQFPN32, as chosen. (Note C §1) | none |

### Candidates

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| C-MUXPD | TMUX1108, two per board | Texas Instruments | UQFN-16 2.6 × 1.8 mm; TSSOP-16 5 × 6.4 mm | 8:1. At 3.3 V: on-resistance 4 Ω typical, 8.75 Ω maximum; leakage ≤±0.5 nA at 85 °C; charge injection −2 pC. At 5 V: 2.5 Ω typical, 4 Ω maximum at 25 °C, 4.5 Ω to 85 °C | Active (maker product page) | <https://www.ti.com/lit/gpn/tmux1108> | yes | POSSIBLE. Leakage and charge pass; on-resistance misses 4 Ω at 3.3 V. The derivation of the 4 Ω limit should be checked first |
| C-MUXPD | TMUX1308, two per board | Texas Instruments | TSSOP-16; WQFN-16 3.5 × 2.5 mm | 8:1. At 3.3 V: 120 Ω typical, 330 Ω maximum; leakage up to ±45 nA at 85 °C | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tmux1308> | yes | FAILS on resistance and leakage |
| C-MUXPD | ADG706 | Analog Devices | not read | 16:1; no figure read | not seen | <https://www.analog.com> | no | LEAD. Single-chip 16:1; site refused the request |
| C-MUXNTC | TMUX1208 | Texas Instruments | UQFN-16 2.6 × 1.8 mm; TSSOP-16 | 8:1. At 3.3 V: 9 Ω, 15 Ω to 85 °C | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tmux1208> | yes | GOOD |
| C-MUXNTC | TMUX1308 | Texas Instruments | TSSOP-16; WQFN-16 3.5 × 2.5 mm | 8:1. 330 Ω maximum at 3.3 V; protects against injected current from a faulted input | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tmux1308> | yes | GOOD. 330 Ω is small against 10 kΩ, but calibrate for it |
| C-MUXEL | TMUX1108, two per board | Texas Instruments | UQFN-16 2.6 × 1.8 mm | Leakage ≤±0.5 nA at 85 °C, 3.3 V | Active (maker product page) | <https://www.ti.com/lit/gpn/tmux1108> | yes | POSSIBLE for sensing only. A 3.3 V part cannot carry stimulation voltage |
| C-MUXEL | TMUX8212, four switches per chip | Texas Instruments | TSSOP-16; WQFN-16 | 100 V; 5 Ω; 200 mA | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tmux8212> | yes | POSSIBLE if stimulation ever returns to tiles |
| C-TIA | OPA378 | Texas Instruments | SC70 or SOT-23 | Offset 20 µV typical, 50 µV maximum; 900 kHz | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/opa378> | yes | GOOD. Input offset current to 1.1 nA is small against 14 µA |
| C-TIA | OPA388 | Texas Instruments | SOT-23-5, 2.9 × 1.6 mm | Zero-drift; 10 MHz; 2.5-5.5 V; bias current ≤350 pA at 25 °C | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/opa388> | yes | GOOD where speed matters |
| C-TIA | OPA333 | Texas Instruments | small outline types | Offset 10 µV maximum; 17 µA supply; 1.8-5.5 V | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/opa333> | yes | GOOD where power matters; slower |
| C-TIA | MCP6V51 (class now named) | Microchip | not read | not read | not seen | <https://www.microchip.com> | no | POSSIBLE; datasheet not opened |
| C-GAIN | DG2788A | Vishay | miniQFN-16, 2.6 × 1.8 × 0.55 mm | Dual double-throw pair; 0.37 Ω at 2.7 V; 1.8-5.5 V | Datasheet Rev E, 2025-05-05 | <https://www.vishay.com/docs/79391/dg2788a.pdf> | yes | GOOD on function. The package printed in NP-HW-HUB-001 §8.1 is wrong |
| C-GAIN | TMUX1108 used as a selector | Texas Instruments | UQFN-16 2.6 × 1.8 mm | 8.75 Ω maximum at 3.3 V, small against 22.1 kΩ | Active (maker product page) | <https://www.ti.com/lit/gpn/tmux1108> | yes | POSSIBLE; removes one part type |
| C-I2C | TCA9548A | Texas Instruments | TSSOP-24; VQFN-24 | 1.65-5.5 V; 400 kHz; 8 channels | Active, all orderables (addendum) | <https://www.ti.com/lit/gpn/tca9548a> | yes | GOOD; preferred over PCA9548A on lifecycle |
| C-I2C | PCA9548A (class now named) | Texas Instruments | TSSOP-24 | 2.3-5.5 V; 400 kHz | 7 orderables active, 9 not for new designs (addendum) | <https://www.ti.com/lit/gpn/pca9548a> | yes | POSSIBLE; choose the orderable with care |
| C-LSW | TPS27S100 | Texas Instruments | HTSSOP-14; WQFN-16 | 3.5-40 V; 80 mΩ; limit settable 0.5-6 A; current monitor or fault output | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps27s100> | yes | GOOD. Most margin |
| C-LSW | TPS1H200A-Q1 | Texas Instruments | HVSSOP-8, 3 × 3 mm | 3.4-40 V; 200 mΩ; adjustable limit, ±10 % at 1.5 A and above | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps1h200a-q1> | yes | GOOD. Smallest; heat at 1.46 A to check |
| C-LSW | TPS2660 | Texas Instruments | HTSSOP-16; VQFN-24 | 4.2-60 V; 2 A electronic fuse; reverse blocking | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps2660> | yes | GOOD where reverse blocking is wanted |
| C-LSW | IPS160HF | STMicroelectronics | PowerSSO-12 | 8-60 V; 60 mΩ; limit below 2.5 A | not seen | <https://www.st.com/resource/en/datasheet/ips160hf.pdf> | yes | GOOD second maker |
| C-NOR | CD74HC4002 dual 4-input NOR, with one AND gate | Texas Instruments | SOIC-14 8.65 × 3.9 mm; TSSOP-14 5.0 × 4.4 mm | 2-6 V; 8 ns typical at 5 V | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/cd74hc4002> | yes | GOOD. Specified at 3.3 V; two NOR halves joined by one AND |
| C-NOR | SN74LVC1G27 3-input NOR, three per board, with one AND | Texas Instruments | SC70-6 2.0 × 1.25 mm; SON-6 1.0 × 1.0 mm | Specified at 3.3 V; 4.5 ns maximum | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g27> | yes | GOOD. Smallest area; the joining AND can be the enable gate |
| C-NOR | CD4078B 8-input NOR | Texas Instruments | SOIC-14; TSSOP-14 | Limits given only at 5, 10 and 15 V; about 130-170 ns typical at 5 V, read from the curve | 9 orderables active, others obsolete or not for new designs | <https://www.ti.com/lit/gpn/cd4078b> | yes | POSSIBLE. No 3.3 V limits are published |
| C-NOR | SN74HC4078 | Texas Instruments | - | not on the maker site | No page found | <https://www.ti.com/lit/gpn/sn74hc4078> | no | FAILS on availability |
| C-AND | SN74LVC1G11 | Texas Instruments | SC70; SOT-23; SON 1.0 × 1.0 mm | 1.65-5.5 V | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g11> | yes | GOOD. No second maker opened |
| C-MCU | STM32G071KB | STMicroelectronics | UFQFPN32 | 30 I/O on 32 pins; 128 KB flash; 1.7-3.6 V | Full production (datasheet, 2025-06) | <https://www.st.com/resource/en/datasheet/stm32g071cb.pdf> | yes | GOOD. Already the design part; no alternative sought |

## 8. Priority 5: hub

Several hub requirements are not yet numbers. Where that is so, the verdict says what is missing.

### Slots

| Slot | Board | Function | Requirement and source | Open item |
|---|---|---|---|---|
| H-BST | hub | 24 V boost | About 24 V, 35 W, 1.46 A from 15-20 V; loop bandwidth at least ten times the highest light-pulse frequency. (Note A; NP-HW-HUB-001 HUB-REQ-C04) | `OI-HUB-C19` |
| H-PD | hub | USB power-delivery sink controller | T1: 20 V at 3 A (65 W). T2: 20 V at 5 A (100 W). Must report the contract so the app can say "power level: reduced". (Note A; CLAUDE.md §2.2, §4.5) | `OI-PWRSRC-18` |
| H-INR | hub | Inrush control and vault feed switch | Limits charging of the 22 F store and gates the vault feed in series. Rail voltage and limit not stated. (Note A; NP-HW-HUB-001 HUB-REQ-C07) | `OI-HUB-C22` |
| H-INV | hub | Inverting enable buffer | Turns the active-low cranial light enable into the permit line; fail-off. (Note A; NP-HW-HUB-001 HUB-REQ-C06) | none |
| H-3V3 | hub | 3.3 V supply | From 5-20 V USB. Current not stated. (Note A) | none |
| H-1V8 | hub | 1.8 V supply for the main processor's own core converter | 1.62-1.89 V including ripple; at least 644 mA; ST example uses a 3 A supply. (Note A; NP-EMC-SMPS-001 §2.2, §2.4) | `OI-FWHUB-58`, `OI-EMCSMPS-01` |
| H-L | hub | Core converter coil | 1 µH ±20 %; saturation above 3 A; resistance below 0.06 Ω; ≥1.05 A RMS; shielded. (Note A) | `OI-EMCSMPS-01` |
| H-MMC | hub | 8 GB storage | Industrial; single-level cache; 30,000 or more program-erase cycles. (Note A; CLAUDE.md §4.1) | `OI-FWHUB-62` |
| H-RF | hub | Wi-Fi 6 and Bluetooth LE Audio radio | Bluetooth 5.3 LE Audio and Wi-Fi 6, antennas in the hub. (CLAUDE.md §4.1; Note A) | none |
| H-SMCU | hub | Safety microcontroller package | STM32G071 in 64 pins: decided by the principal, 2026-12-26, subject to the pin-map review by Safety. (Note A) | `OI-HUB-C20`, `OI-SWCI-58` |
| H-I2CD | hub and cluster controller | Differential I2C link | Differential pair link between hub and controllers; PCA9615 class. (Note A; Note C) | none |
| H-SC | hub | 22 F energy store | 22 F; allows 50 % ageing over five years. Rail voltage and hold-up not stated. (Note A) | `OI-PWRSRC-11`, `OI-HUB-C24` |
| H-STDAC | hub | Stimulation waveform converter | One shared converter for tDCS (≤2 mA), BES/tACS (≤1 mA, 0.5-40 Hz) and auricular VNS (≤40 mA, stop-gap), with separate enables. (Note A; CLAUDE.md §3) | `OI-VNSCLIP-09` |
| H-STOUT | hub | Stimulation output current source | As above. Compliance voltage is not specified, so no part can be passed or failed on it. (Note A) | `OI-VNSCLIP-09`, `OI-ART-11` |
| H-STISO | hub | Stimulation isolation and disconnect | Isolation class not specified. (Note A) | none |
| H-COD | hub | Audio codec | At least two planar and one or two bone-conduction channels; two microphone inputs; independent paths. (Note F; NP-HW-AUDIO-001) | `OI-AUDIOHW-14`, `OI-AUDIOHW-09` |
| H-AMP | hub | Planar driver amplifier | About 0.13 mW and 2 mA per side at the 97 dB peak, from an illustrative 94 dB/mW, 25 Ω driver. (Note F) | `OI-AUDIOHW-14`, `OI-AUDIOHW-04` |
| H-PZO | hub | Bone-conduction driver | High-voltage stage in the hub for a piezo element, no DC to the element; type of vibrator reopened. (Note F) | `OI-AUDIOHW-15`, `OI-AUDIOHW-14` |

### Candidates

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| H-BST | LM5122 | Texas Instruments | HTSSOP-20 | Synchronous boost controller; to 65 V in and 100 V out; 1 MHz | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/lm5122> | yes | GOOD. Lowest loss of the three; two external switches |
| H-BST | TPS55340 | Texas Instruments | WQFN-16 3 × 3 mm; HTSSOP-14 5 × 4.4 mm | Internal 40 V switch, 5.25 A minimum limit; 100 kHz-1.2 MHz | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps55340> | yes | GOOD. Fewest parts; diode loss to check at 35 W |
| H-BST | LM5155 | Texas Instruments | WSON-12, 3 × 2 mm | 3.5-45 V controller; to 2.2 MHz | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/lm5155> | yes | GOOD |
| H-BST | TPS55288 | Texas Instruments | not read | Output 22 V maximum | not seen | <https://www.ti.com/lit/gpn/tps55288> | yes | FAILS. Cannot reach 24 V |
| H-PD | TPS25730 | Texas Instruments | QFN 4 × 4 mm or 4 × 6 mm | Sink only; PD 3.1; set by resistors; 5-20 V; I2C status | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps25730> | yes | GOOD for T1 |
| H-PD | TPS26750 | Texas Instruments | QFN-32, 4 × 4 mm | PD 3.1 with extended power range; 5 A path | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps26750> | yes | GOOD for T1 and T2 with one part |
| H-PD | STUSB4500 | STMicroelectronics | QFN-24, 4 × 4 mm | Sink; three stored profiles to 20 V, 5 A; runs without a host | not seen | <https://www.st.com/resource/en/datasheet/stusb4500.pdf> | yes | GOOD second maker; certified to PD 2.0 |
| H-PD | TPS25750 | Texas Instruments | - | - | 5 orderables not for new designs (addendum) | <https://www.ti.com/lit/gpn/tps25750> | yes | Avoid, on lifecycle |
| H-INR | TPS25947 | Texas Instruments | VQFN-10 | 2.7-23 V; 5.5 A; 28 mΩ; reverse blocking | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps25947> | yes | GOOD on the USB side; not on the 24 V rail |
| H-INR | LM5069 | Texas Instruments | VSSOP-10 | 9-80 V hot-swap controller; external switch | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/lm5069> | yes | GOOD on the 24 V rail |
| H-INR | TPS2660 | Texas Instruments | HTSSOP-16; VQFN-24 | 4.2-60 V; 2 A; reverse blocking | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps2660> | yes | GOOD for the vault feed at 1.46 A |
| H-INV | SN74LVC1G04 | Texas Instruments | SC70; SOT-23; SON | Push-pull inverter; 1.65-5.5 V | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g04> | yes | GOOD |
| H-INV | SN74LVC1G06 | Texas Instruments | SC70; SOT-23; SON | Open-drain inverter; 1.65-5.5 V | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g06> | yes | GOOD with a pull-up. State of an unpowered buffer must be checked for either part |
| H-3V3 | TPS62933 | Texas Instruments | SOT583, 1.6 × 2.1 mm | 3.8-30 V; 3 A; 200 kHz-2.2 MHz | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps62933> | yes | GOOD |
| H-3V3 | L6983 | STMicroelectronics | QFN-16, 3 × 3 mm | 3.5-38 V; 3 A; fixed 3.3 V version | not seen | <https://www.st.com/resource/en/datasheet/l6983.pdf> | yes | GOOD second maker |
| H-3V3 | LMR33630 | Texas Instruments | VQFN-12 3 × 2 mm; HSOIC-8 | 3.8-36 V; 3 A | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/lmr33630> | yes | GOOD |
| H-1V8 | TPS62826 | Texas Instruments | 1.5 × 1.5 mm, 6 pins | 2.4-5.5 V in; 3 A; 1 %; 2.2 MHz | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps62826> | yes | GOOD. Fed from 3.3 V or 5 V. No second maker opened |
| H-L | DFE201612P-1R0M | Murata | not read | Named by ST in its own material | not seen | <https://www.murata.com> | no | POSSIBLE; datasheet not opened |
| H-L | TFM322512ALVA1R0MTAA | TDK | not read | Named by ST in its own material | not seen | <https://product.tdk.com> | no | POSSIBLE; datasheet not looked up |
| H-MMC | EM-30 SFEM008GB2ED1TO-I-5E-111-STD | Swissbit | 153-ball type | −40 to 85 °C; single-level mode; dated 2026-01. No cycle figure seen | not seen | <https://www.swissbit.com> | no (search result only) | LEAD |
| H-MMC | IS21TF08G-JCLI | ISSI | 153-ball | Industrial. No cycle figure seen | not seen | <https://www.issi.com> | no (search result only) | LEAD |
| H-MMC | MKEMF008GT1E-IE | MK | 153-ball, 11.5 × 13 × 1.0 mm | Single-level mode. No cycle figure seen | not seen | <https://www.lcsc.com> | no (search result only) | LEAD |
| H-RF | IW612 | NXP | HVQFN-116; WLCSP-140 | Dual-band Wi-Fi 6; Bluetooth 5.4 with isochronous channels; SDIO and UART | not seen | <https://www.nxp.com> | no (search result only) | LEAD. One chip for both; driver support on the STM32N657 to check |
| H-RF | CYW55513 | Infineon | not read | Wi-Fi 6/6E; Bluetooth 5.4 with isochronous channels and LC3 | not seen | <https://www.infineon.com> | no (search result only) | LEAD. One chip for both |
| H-RF | STM32WBA55 with a separate Wi-Fi part | STMicroelectronics | UFQFPN48, 7 × 7 mm | Bluetooth LE with LE Audio; serial audio port | not seen | <https://www.st.com/resource/en/datasheet/stm32wba55cg.pdf> | yes | GOOD for Bluetooth only; same maker as the main processor |
| H-RF | CC3301 | Texas Instruments | QFN-40, 5 × 5 mm | Wi-Fi 6 at 2.4 GHz; Bluetooth LE 5.4; the datasheet text does not mention LE Audio or isochronous channels | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/cc3301> | yes | POSSIBLE as the Wi-Fi half of the pair above |
| H-SMCU | STM32G071CB | STMicroelectronics | UFQFPN48 or LQFP48, 7 × 7 mm | 44 I/O | Full production (datasheet, 2025-06) | <https://www.st.com/resource/en/datasheet/stm32g071cb.pdf> | yes | Not chosen; the 64-pin package was decided |
| H-SMCU | STM32G071KB | STMicroelectronics | UFQFPN32 or LQFP32 | 30 I/O | Full production (datasheet, 2025-06) | <https://www.st.com/resource/en/datasheet/stm32g071cb.pdf> | yes | Not chosen; too few lines for the recorded need plus six contact-check inputs |
| H-SMCU | STM32G071RB | STMicroelectronics | LQFP64, 10 × 10 mm | 60 I/O | Full production (datasheet, 2025-06) | <https://www.st.com/resource/en/datasheet/stm32g071cb.pdf> | yes | GOOD. DECIDED: the 64-pin package, subject to the pin-map review |
| H-I2CD | PCA9615DPZ | NXP | TSSOP-10 | 1 MHz; datasheet Rev 2, 2021-09-16 | DPJ version discontinued; DPZ replaces it (search result only) | <https://www.nxp.com> | no (search result only) | POSSIBLE; order code must be the replacement |
| H-I2CD | PCA9616 | NXP | TSSOP type | Three-channel version, hot-swap logic | not seen | <https://www.nxp.com> | no (search result only) | POSSIBLE; third channel could carry the alert line |
| H-I2CD | LTC4331 | Analog Devices | QFN-20, 4 × 5 mm | I2C over one pair; ±60 V fault protection; 3-5.5 V; point to point | Active (search result only) | <https://www.analog.com/en/products/ltc4331.html> | no (search result only) | POSSIBLE; needs one pair of chips per controller |
| H-I2CD | P82B96 | Texas Instruments | 8-pin types | 2-15 V; 400 kHz over 20 m; single-ended | Active, 2 orderables obsolete (addendum) | <https://www.ti.com/lit/gpn/p82b96> | yes | FAILS. Not differential |
| H-SC | MAL2220 51017E3 (220 EDLC ENYCAP) | Vishay | 12.5 × 40 mm radial | 22 F, 2.7 V; 28 mΩ maximum; 20 A peak. After 1000 h at 85 °C and 2.3 V: capacitance within ±30 %, resistance below 3 times | Datasheet 2024-06-14 | <https://www.vishay.com/docs/28421/220edlc-enycap.pdf> | yes | GOOD for a 2.7 V rail |
| H-SC | TPL-22/12X35F | Tecate | 12.5 × 37 mm | 22 F, 2.7 V; 30 mΩ at 1 kHz | not seen | <https://www.tecategroup.com> | no (search result only) | POSSIBLE second maker |
| H-SC | JUMT1226MHD | Nichicon | 16 × 31.5 mm | 22 F, 2.7 V; 200 mΩ; 70 °C | not seen | <https://www.nichicon.co.jp> | no (search result only) | POSSIBLE; high resistance |
| H-STDAC | DAC80501 | Texas Instruments | WSON-8; VSSOP-10 | 16-bit; 1 LSB linearity; powers up at zero or mid-scale | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/dac80501> | yes | GOOD |
| H-STDAC | DAC8562 | Texas Instruments | WSON-10 3 × 3 mm; VSSOP-10 | Dual 16-bit | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/dac8562> | yes | GOOD; second output could set the independent limit |
| H-STOUT | OPA462 | Texas Instruments | HSOIC-8 | ±6 to ±90 V; 45 mA; output disable | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/opa462> | yes | POSSIBLE; 45 mA leaves little over 40 mA |
| H-STOUT | OPA454 | Texas Instruments | SO-8 | ±5 to ±50 V; 50 mA; output disable | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/opa454> | yes | POSSIBLE |
| H-STOUT | OPA593 | Texas Instruments | WSON-12 | 8-85 V; 250 mA; settable current limit; output disable | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/opa593> | yes | POSSIBLE; the settable limit is useful as a second barrier |
| H-STISO | ISO7741 | Texas Instruments | wide SOIC-16 | Reinforced, 5000 V RMS; default-low version; IEC 60601-1 listed | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/iso7741> | yes | GOOD for signals |
| H-STISO | ISO6741 | Texas Instruments | wide SOIC-16 | 5000 V RMS; safety documents offered | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/iso6741> | yes | GOOD for signals |
| H-STISO | ISOW7741 | Texas Instruments | wide SOIC-20 | Signals plus isolated power, 110 mA at 5 V; IEC 60601-1 listed | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/isow7741> | yes | GOOD; fewest parts; radiated noise near EEG to check |
| H-STISO | SN6505B with a transformer | Texas Instruments | small outline type | Transformer driver; 2.25-5 V; 1 A | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/sn6505b> | yes | GOOD where a higher voltage is needed |
| H-STISO | UCC12040 | Texas Instruments | SOIC-16, 10.3 × 7.5 mm | 500 mW; 3000 V RMS, basic insulation only | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/ucc12040> | yes | POSSIBLE; basic insulation may not be enough for a patient connection |
| H-STISO | TMUX8212 output disconnect | Texas Instruments | TSSOP-16; WQFN-16 | 100 V; four switches; 5 Ω; 200 mA | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tmux8212> | yes | GOOD for a separate break in each output |
| H-COD | TAC5212 | Texas Instruments | VQFN-24, 4 × 4 mm | Two differential or four single-ended outputs; about 120 dB range; drives headphones to 62.5 mW into 16 Ω; microphone inputs with bias | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tac5212> | yes | GOOD. Four outputs cover planar and bone channels |
| H-COD | TLV320AIC3204 | Texas Instruments | VQFN-32, 5 × 5 mm | Stereo out 100 dB; stereo in 93 dB; headphone driver | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tlv320aic3204> | yes | POSSIBLE; only two independent output channels |
| H-AMP | TPA6130A2 | Texas Instruments | WQFN-20, 4 × 4 mm | 138 mW; 2.5-5.5 V; I2C volume | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tpa6130a2> | yes | GOOD; far more than the estimate needs |
| H-AMP | TPA6120A2 | Texas Instruments | VQFN-14 3.5 × 3.5 mm; HSOP-20 | ±5 to ±15 V; 128 dB | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tpa6120a2> | yes | POSSIBLE; needs split rails |
| H-AMP | TAS2563 | Texas Instruments | QFN 4.5 × 4 mm | 6.1 W switching amplifier | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tas2563> | yes | Avoid; switching noise beside EEG for power not needed |
| H-PZO | LM48560 | Texas Instruments | DSBGA-16 | 30 V peak to peak; bridge output | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/lm48560> | yes | GOOD if 30 V is enough |
| H-PZO | DRV2700 | Texas Instruments | VQFN-20, 4 × 4 mm | ±100 V from 3.3-5.5 V | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/drv2700> | yes | GOOD if more voltage is needed; adds a shock-hazard question |

## 9. Priority 6: EEG front end

Counts assume 8 channels on T1. Counting Oz makes nine sites, one more than a single 8-channel chip.

### Slots

| Slot | Board | Function | Requirement and source | Open item |
|---|---|---|---|---|
| E-AFE | EEG board | EEG amplifier and converter | 8 channels on T1, 21 on T2; 500 samples per second; gain 24. ADS1299 stays the design until another is chosen. (Note E; CLAUDE.md §3) | `OI-EEGNET-29` |

### Candidates

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| E-AFE | ADS1299 (also -4 and -6) | Texas Instruments | TQFP-64, 10 × 10 mm | 8, 6 or 4 channels; 1 µV peak to peak over 70 Hz; 300 pA; gain to 24; 250-16,000 samples per second; bias drive and lead-off test. Needs a 4.75-5.25 V analogue supply | Active, all 14 orderables (addendum and maker page). No end-of-life notice found. Datasheet last revised 2017-01 | <https://www.ti.com/lit/gpn/ads1299> | yes | GOOD. An ADS1299 with an ADS1299-4 would cover nine sites |
| E-AFE | ADS1298 | Texas Instruments | TQFP-64; NFBGA-64 | 8 channels; 4 µV peak to peak over 150 Hz at gain 6; 200 pA; pin-compatible | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/ads1298> | yes | POSSIBLE fallback; noisier, and gain stops at 12 |
| E-AFE | MAX30011 | Analog Devices | 64-ball type, from a forum post | 4 biopotential channels and impedance; about 0.31 µV RMS over 0.05-150 Hz | Recommended for new designs (search result only) | <https://www.analog.com> | no (search result only) | LEAD. The full datasheet is under a non-disclosure agreement; two chips needed for 8 channels |
| E-AFE | ADS131M08 | Texas Instruments | QFN-32; TQFP-32 | 8 channels; 80 dB range at gain 64; no EEG input stage | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/ads131m08> | yes | POSSIBLE only with separate preamplifiers |

## 10. Priority 7: goggles and field cancellation

### Slots

| Slot | Board | Function | Requirement and source | Open item |
|---|---|---|---|---|
| G-DRV | goggles | LED driver, 24 drive channels | 6 zones × 2 lenses × 2 wavelengths. Must dim by LED current, never by switching. Current per micro-LED not specified. (Note F; REQ-FWHUB-105 (a)) | `OI-FWHUB-35`, `OI-NVRAM-31` |
| G-LEDR | goggles | Micro-LED, 660 nm, 54 per lens assumed | 108 per lens over two wavelengths; about 9 per drive channel. Size, current and flux not specified. (Note F; CLAUDE.md §3) | `OI-FWHUB-35` |
| G-LEDN | goggles | Micro-LED, 808-830 nm, 54 per lens assumed | As above. | `OI-FWHUB-35`, `OI-LED-W1` |
| G-HALL | goggles | Seating sensor | Detects that the goggle is seated. (Note F) | `OI-BENCH-12` |
| F-FLX | inner bowl | Fluxgate sensor | Three axes in a 2.0-2.5 mm station. Noise, count and range not specified. (Notes C and D; NP-EMC-CAV-001) | `OI-EMCCAV-11`, `OI-SHELL2-07` |
| F-COIL | not stated | Coil driver, three axes | Three orthogonal pairs; 0-2 W; voltage or current drive not decided. (Note G1) | `OI-THBOWL-01` |

### Candidates

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| G-DRV | PCA9957 | NXP | HVQFN-40, 5 × 5 mm | 24 channels; 8-bit current setting per channel, 125 µA to 31.875 mA; outputs to 5.5 V | Active (search result only) | <https://www.nxp.com/docs/en/data-sheet/PCA9957.pdf> | no (search result only) | POSSIBLE; finest current control. Low output voltage limits series strings |
| G-DRV | LP5853 | Texas Instruments | WQFN-32 | 24 channels; 80 mA; 16 V; 2-bit range and 7-bit current setting per channel | Datasheet 2026-12 | <https://www.ti.com/lit/gpn/lp5853> | yes | POSSIBLE. Ask the maker whether full scale is truly continuous |
| G-DRV | LP5569, three per goggle | Texas Instruments | WQFN-24 | 9 channels each; 8-bit current setting; 25.5 mA | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/lp5569> | yes | POSSIBLE; same question to the maker |
| G-DRV | TLC5951 | Texas Instruments | WQFN-40; HTSSOP-38 | 24 channels; 40 mA; 15 V; 7-bit current setting per channel | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tlc5951> | yes | POSSIBLE; also built round switched dimming |
| G-DRV | LP5024 | Texas Instruments | VQFN-32 | 24 channels; dims each channel by 29 kHz switching | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/lp5024> | yes | FAILS the current-only dimming rule |
| G-LEDR | none found | - | - | One search returned 0402 and 0603 parts at 624-640 nm only | - | - | - | NONE. The goggle document must first state size, current and eye-exposure limits |
| G-LEDN | none found | - | - | One search returned 0402 parts at 940 nm only | - | - | - | NONE. Same supply problem as LED-B |
| G-HALL | DRV5032 | Texas Instruments | SOT-23; X2SON | 1.65-5.5 V; several thresholds | Active, 8 orderables obsolete (addendum) | <https://www.ti.com/lit/gpn/drv5032> | yes | GOOD; threshold depends on the magnet. No second maker opened |
| G-HALL | TMAG5231 | Texas Instruments | SOT-23; X2SON | 1.65-5.5 V; push-pull; 10 or 20 Hz sampling; about 1.8, 2.85 or 3 mT versions; output LOW at the magnet | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tmag5231> | yes | GOOD. Up to 50 ms or 100 ms late; the 80 Hz DRV5032DG is faster. Same maker |
| F-FLX | DRV425, three per station | Texas Instruments | WQFN-20, 4 × 4 mm | One axis; ±2 mT; 1.5 nT/√Hz; offset ±8 µT maximum; 47 kHz | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/drv425> | yes | POSSIBLE for the two in-plane axes. The sensing axis lies in the chip plane, so a chip for the third axis stands on edge and needs 4 mm, more than the station |
| F-FLX | Mag619 | Bartington | 29 × 20 × 11 mm | Three axes; 10-50 pT/√Hz at 1 Hz | not seen | <https://www.bartington.com/products/mag619/> | no (search result only) | FAILS on height; an unpackaged version exists, size not read |
| F-COIL | OPA564 | Texas Instruments | HSOP-20 | 7-24 V; 1.5 A; settable current limit; shutdown | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/opa564> | yes | GOOD for linear current drive |
| F-COIL | OPA569 | Texas Instruments | SO-20 | 2.7-5.5 V; 2 A; current limit | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/opa569> | yes | GOOD on a 5 V rail |

## 11. Safety circuits

These slots come from [safety-circuits.md](../interfaces/safety-circuits.md), which explains each circuit. Safety has not reviewed them. GOOD here rates the part, not the circuit. The Vishay sheets were opened again on 2026-12-26 after the reviewer could not reach them. The site drops some connections, so a second try is sometimes needed.

### Slots

| Slot | Board | Function | Requirement and source | Open item |
|---|---|---|---|---|
| S-OTC | cluster controller, hub | Window comparator: tile, nasal and latch lines | Two per sensor; 3.3 V; offset small against about 18 mV per °C near 62 °C (calculated); output joins others; same rail as its pull-up. (safety-circuits.md §2, §7, §9; G2-3) | `OI-FMEA-06` |
| S-OTR | cluster controller | Trip-point divider for the over-temperature comparators | Ratio stable against temperature; no separate reference when it shares the sensors' 3.3 V. (safety-circuits.md §2) | `OI-FMEA-06` |
| S-OTD | cluster controller | Driver for the over-temperature line | Drives tail and rear connector; output off when unpowered. (safety-circuits.md §2) | `OI-SHELL2-02` |
| S-PWR | hub | USB power-loss supervisor, two paths | Senses the USB side of the blocking switch, 5-20 V through a divider; acts without software; trip point and time limit not stated. (G2-2; safety-circuits.md §3) | `OI-PWRSRC-11` |
| S-KILL | hub | Enable buffer that power loss and main-processor stop can also turn off | Inverts the active-low enable; HIGH only when every input is driven LOW; output off when unpowered. (safety-circuits.md §4; NP-HW-HUB-001 HUB-REQ-C06) | `OI-SWCI-27`, `OI-HUB-C23` |
| S-SW | hub, goggles | Supply switch: auxiliary feed, goggle and nasal light | Off when its input is open; breaks the supply, not a command. Rail voltages not stated. (safety-circuits.md §4, §6, §7) | `OI-HUB-C23`, `OI-FWHUB-35` |
| S-CHG | hub | Charger for the 22 F store | Limits charge current; store voltage and hold-up not stated. (safety-circuits.md §3) | `OI-PWRSRC-11` |
| S-DIS | hub | Discharge path for the 22 F store | Passive path always on, and a switched path held off while USB power is present; energy and time not stated. (G2-2; safety-circuits.md §3) | `OI-PWRSRC-11` |
| S-IMPS | hub | Isolating switch for the contact check | Off by default; blocks the stimulator voltage, also when unpowered. That voltage is not stated; 200 V is the inferred ear-clip case. (safety-circuits.md §5) | `OI-SWCI-34` |
| S-IMPA | hub | Amplifier for the contact check | Reads a 1 kHz test signal across the reference resistor, as the firmware expects; output inside the safety processor's 3.3 V range. (np_safety_config.h; safety-circuits.md §5) | `OI-SWCI-34` |
| S-CLMP | hub | Input clamps for the contact check | Holds the amplifier inside its rating; leakage small beside a 10 kΩ reading. (safety-circuits.md §5) | `OI-SWCI-34` |
| S-GLIM | hub | Current-limited supply for each goggle | Fixed by a resistor, not by firmware; one per side. Limit not stated: no ceiling calculation exists. (CLAUDE.md §4.2; safety-circuits.md §6) | `OI-FWHUB-35` |
| S-EYE | goggles | Eye-open sensor | 940 nm; one per side; checks before the light is allowed. Distance and thresholds not stated. (CLAUDE.md §4.2; NP-FW-HUB-001 §8.6) | `OI-FWHUB-35` |
| S-NTMP | nasal probe | Temperature sensor in each nasal tip | 0402 size; open and short must be told from a reading; no limit exists. (safety-circuits.md §7) | `OI-NASAL-02` |
| S-DAC | hub | Stimulation converter that clears by a pin | Clears to zero current when the main processor stops. (electrical.md §13; safety-circuits.md §8) | `OI-VNSCLIP-09` |
| S-SREG | hub | Supervised input register, only if pins run out | Three pins for eight senses; parallel load; spare inputs for a fixed check pattern. (safety-circuits.md §10) | `OI-HUB-C20` |
| S-GTIE | cluster controller, goggles | Diode that holds a board's ground if its wire opens | Low forward voltage at the board's 3.3 V current; blocks in normal use. (safety-circuits.md §2, §6) | `OI-SHELL2-15` |
| S-OVP | hub | Over-voltage cut ahead of the 3.3 V safety rail | Survives a 20 V contract; own reference; latches; fast enough to keep the rail under the processor's 4.0 V maximum with a clamp. (safety-circuits.md §9.1) | `OI-PWRSRC-11` |
| S-LATCH | hub | Stop latch | A stop always wins; re-arms only on an edge from the safety processor; output off when unpowered. (safety-circuits.md §3; NP-PWRSRC-001 §16) | `OI-PWRSRC-11` |

### Candidates

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| S-OTC | TLV7044 | Texas Instruments | WQFN-16 3 × 3 mm; TSSOP-14 | Quad, open drain; 1.6-6.5 V; ±8 mV offset maximum; 3 µs; output off (reads HIGH) below its minimum supply | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tlv7044> | yes | GOOD as a building block. Its pull-up must share its supply, or an unpowered part reads as well |
| S-OTC | MCP6569 | Microchip | TSSOP-14; SOIC-14 | Quad, open drain; 1.8-5.5 V; ±10 mV offset maximum; 56 ns falling, typical | not seen | <https://ww1.microchip.com/downloads/en/DeviceDoc/MCP6566-6R-6U-7-9-1.8V-Low-Power-Open-Drain-Output-Comparator-DS20002143G.pdf> | yes | GOOD second maker; larger package, so check the board area |
| S-OTR | TNPW0402 e3 thin-film resistors | Vishay | 0402 | ±0.1 % and ±25 ppm/K available, 47 Ω to 100 kΩ | not seen | <https://www.vishay.com/docs/28758/tnpw_e3.pdf> | yes | GOOD. Values wait for Safety's trip point |
| S-OTR | LM4040 | Texas Instruments | SOT-23; SC-70 | Shunt reference, 2.048, 2.5 or 3 V and others; 0.1 % grade | Active, 4 orderables obsolete (addendum) | <https://www.ti.com/lit/gpn/lm4040> | yes | POSSIBLE. Only if the sensors do not share the divider's supply |
| S-OTD | SN74LVC1G17 | Texas Instruments | SC70; SOT-23; SON | Schmitt buffer, push-pull; 1.65-5.5 V; partial-power-down output, ±10 µA maximum | Active, 1 orderable obsolete (addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g17> | yes | GOOD |
| S-OTD | SN74LVC1G08 | Texas Instruments | SC70; SOT-23; SON | Two-input AND, push-pull; 1.65-5.5 V; partial-power-down output, ±10 µA maximum | Active, 1 orderable obsolete (addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g08> | yes | GOOD; its second input can take the permit. No second maker opened |
| S-PWR | TPS3890 | Texas Instruments | WSON-6, 1.5 × 1.5 mm | 1 % threshold, adjustable down to 1.15 V; 8-18 µs to act (nominal); 40 µs-30 s release delay; open drain; 1.5-5.5 V | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps3890> | yes | POSSIBLE. Its output is undefined below 0.8 V of supply, so an unpowered part may read as well; TPS3895 is preferred |
| S-PWR | MIC2779 | Microchip | SOT-23-5 | ±2 % thresholds, high and low set apart; 5 µs typical; 140 ms minimum release delay; push-pull; 1.5-5.5 V | not seen | <https://ww1.microchip.com/downloads/en/DeviceDoc/MIC2779-Voltage-Monitor-with-Adjustable-Hysteresis-DS20006116A.pdf> | yes | GOOD for the hardware path, in its active-high version, rated to 85 °C. Clamp its inputs, which sit near their limit at 20 V |
| S-PWR | TPS3895 | Texas Instruments | USON-6, 1.45 × 1.0 mm | 0.5 V threshold, 1 %; output driven HIGH only when good; 16 µs typical on a fall; 1.7-6.5 V | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps3895> | yes | GOOD, first choice for the processor path: LOW behind a pull-down when it has no power |
| S-KILL | SN74LVC1G27 | Texas Instruments | SC70-6; SOT-23-6 | Three-input NOR; 1.65-5.5 V; partial-power-down output | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g27> | yes | GOOD. Already on the controller board |
| S-KILL | SN74LVC1G02 | Texas Instruments | SC70-5; SOT-23-5 | Two-input NOR; 1.65-5.5 V; partial-power-down output | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g02> | yes | GOOD if the two stop signals are joined first. No second maker opened |
| S-SW | TPS22810 | Texas Instruments | SOT-23-6; WSON-6 | 2.7-18 V; 2 or 3 A; 79 mΩ; adjustable output discharge | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps22810> | yes | GOOD for the auxiliary feed below 18 V; not on a 20 V input |
| S-SW | TPS22918 | Texas Instruments | SOT-23-6 | 1-5.5 V; 2 A; 52 mΩ; adjustable output discharge | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps22918> | yes | GOOD for goggle and nasal supplies at 5.5 V or less. Add a pull-down at its input. No second maker opened |
| S-CHG | BQ25173 | Texas Instruments | WSON-8, 2 × 2 mm | 1-4 cells in series; 10-800 mA; 3-18 V input, tolerates 40 V; ±1 % voltage | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/bq25173> | yes | GOOD on read figures, if the store is one cell stack. Its input must not see a 20 V contract |
| S-CHG | TPS61094 | Texas Instruments | WSON-12, 2 × 3 mm | Charges one store at 2.5-600 mA and boosts from it; 0.7-5.5 V input | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps61094> | yes | POSSIBLE. By design it keeps the output alive after input loss, so the output cut must come first |
| S-DIS | Si2302CDS with a series resistor | Vishay | SOT-23 | 20 V N-channel MOSFET; threshold 0.40-0.85 V; 75 mΩ maximum at 2.5 V drive | not seen | <https://www.vishay.com/docs/68645/si2302cds.pdf> | yes | GOOD for the switched path; stops working near its threshold, so the passive path finishes |
| S-DIS | CRCW2512-HP e3 pulse-proof resistor | Vishay | 2512 | 1 Ω to 1 MΩ; 1.5 W, or 2 W with the terminals held at 105 °C | not seen | <https://www.vishay.com/docs/20043/crcwhpe3.pdf> | yes | GOOD for the passive path. In the switched path, check its pulse curve against the first second |
| S-IMPS | TMUX7412F | Texas Instruments | TSSOP-16; WQFN-16 | Four switches; blocks up to ±60 V powered or not; 8.3 Ω; 8-44 V or ±5 to ±22 V supply | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tmux7412f> | yes | POSSIBLE. Good for the pads at 20 V; not for 200 V. Needs a supply above 8 V |
| S-IMPS | TMUX8212 | Texas Instruments | TSSOP-16; WQFN-16 | Four switches; 100 V; 5 Ω; pull-down inside each control input | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tmux8212> | yes | POSSIBLE. Higher voltage, but no unpowered blocking seen in the features read |
| S-IMPS | TPSI2072-Q1 | Texas Instruments | SOIC-11, 10.3 × 7.5 mm | Two isolated switches; 600 V; 65 Ω; 3750 V RMS isolation; 4.5-20 V supply, 9 mA | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tpsi2072-q1> | yes | GOOD, first choice. Covers the 200 V case. Needs a supply above 4.5 V |
| S-IMPA | INA826 | Texas Instruments | VSSOP-8; SOIC-8; WSON-8 | 3-36 V supply; inputs protected to ±40 V beyond the supplies; 1 MHz at gain 1 | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/ina826> | yes | GOOD. Input protection inside the part. Clamp its output if its supply is above 3.3 V |
| S-IMPA | INA333 | Texas Instruments | VSSOP-8; WSON-8 | 1.8-5.5 V supply; 50 µA | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/ina333> | yes | POSSIBLE. Runs on 3.3 V, so its output cannot over-drive the processor. Its inputs rely on the outside clamps |
| S-CLMP | TPD2E2U06 | Texas Instruments | SOT, 1.6 × 1.2 mm | Two lines; breakdown 6.5 V minimum; 10 nA leakage maximum at 2.5 V | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tpd2e2u06> | yes | POSSIBLE. An ESD part: steady current must be held off by the switch and resistors |
| S-CLMP | BAV99 | Vishay | SOT-23 | Two diodes in series, to the rails; 70 V; 100 nA maximum at 70 V | not seen | <https://www.vishay.com/docs/86378/bav99.pdf> | yes | GOOD. Clamp current goes into the 3.3 V rail, which must be able to take it |
| S-GLIM | TPS2553 | Texas Instruments | SOT-23-6; WSON-6 | 2.5-6.5 V; 75-1700 mA by one resistor; ±6 % at 1.7 A, and 110-150 mA at the 130 mA setting; 2 µs to a short; latch-off version | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps2553> | yes | GOOD. Use the latch-off version, so that a retry cannot pulse the light |
| S-GLIM | MIC2544 | Microchip | MSOP-8; SOIC-8 | 2.7-5.5 V; 0.1-1.5 A by one resistor; fault flag; latching MIC2548 version | not seen | <https://ww1.microchip.com/downloads/en/DeviceDoc/mic2544.pdf> | yes | POSSIBLE second maker. Old datasheet; confirm that it is still made |
| S-EYE | VCNL36825T | Vishay | 2.0 × 1.25 × 0.5 mm | 940 nm laser diode and detector; I2C and interrupt; 2.64-3.6 V; labelled laser class 1 | not seen | <https://www.vishay.com/docs/80235/vcnl36825t.pdf> | yes | POSSIBLE. Proximity part: telling an open eye from a lid is not shown. Its light adds to the eye exposure |
| S-EYE | VCNL4040 | Vishay | 4.0 × 2.0 × 1.1 mm | 940 nm LED and detector, with ambient-light sensor; I2C and interrupt; 2.5-3.6 V | not seen | <https://www.vishay.com/docs/84274/vcnl4040.pdf> | yes | POSSIBLE; same gap. No second maker opened |
| S-NTMP | TMP61 | Texas Instruments | 0402 (X1SON); 0603 | 10 kΩ, ±1 %; resistance rises with heat; 0.6 s response; −40 to 125 °C | Active, 2 orderables obsolete (addendum) | <https://www.ti.com/lit/gpn/tmp61> | yes | GOOD. Hot and open both read high |
| S-NTMP | NTCS0402E3103*L1T | Vishay | 0402, 1.0 × 0.5 mm | 10 kΩ, ±1 to ±5 %; B 3490 ±1 % | not seen | <https://www.vishay.com/docs/29003/ntcs0402e3t.pdf> | yes | GOOD; same family as the tile sensor, so open reads as cold and needs the second comparator |
| S-DAC | DAC8563 | Texas Instruments | WSON-10 3 × 3 mm; VSSOP-10 | Dual, 16 bits; 2.7-5.5 V; clear pin loads mid-scale in 100 ns, on the falling edge only; DAC8562 clears to zero-scale | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/dac8563> | yes | GOOD as the second layer. The pin does not hold the output, so the permit stays the main cut |
| S-DAC | MCP4922 | Microchip | TSSOP-14; SOIC-14; PDIP-14 | Dual, 12 bits; shutdown pin acts on both outputs for as long as it is LOW | not seen | <https://ww1.microchip.com/downloads/en/devicedoc/22250a.pdf> | yes | POSSIBLE. Level-acting, but only 12 bits, and the output needs a resistor to zero while off |
| S-LATCH | SN74LVC1G74 | Texas Instruments | VSSOP-8; SM8; QFN | Flip-flop with preset and clear, both outputs; clear acts without a clock; 1.65-5.5 V; partial-power-down output | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g74> | yes | GOOD. The stop goes to its clear input |
| S-LATCH | SN74LVC1G175 | Texas Instruments | SC70-6; SOT-23-6; SON | Flip-flop with clear, one output; 1.65-5.5 V; partial-power-down output | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/sn74lvc1g175> | yes | GOOD, but needs an inverter for the stop line. No second maker opened |
| S-OVP | TPS2660 | Texas Instruments | VQFN-24, 5 × 4 mm; HTSSOP-16 | 4.2-60 V, 62 V maximum; adjustable over-voltage input; 6 µs delay; reverse blocking; latch-off mode | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps2660> | yes | GOOD. The clamp still has to be sized |
| S-OVP | TPS25940 | Texas Instruments | WQFN-20 | 2.7-18 V, 20 V maximum; over-voltage input ±2 %; 2 µs delay; reverse blocking; latching L version | Active (datasheet package addendum) | <https://www.ti.com/lit/gpn/tps25940> | yes | POSSIBLE. Faster, but has no margin at a 20 V contract. No second maker opened |
| S-GTIE | SS14 | Vishay | SMA | 1 A Schottky, 40 V; 0.50 V maximum at 1 A | not seen | <https://www.vishay.com/docs/88746/ss12.pdf> | yes | POSSIBLE. Low enough on paper; larger than wanted. No second maker opened |
| S-SREG | SN74LV165A | Texas Instruments | TSSOP-16; VQFN-16 | 8 inputs, true and inverted serial output; 2-5.5 V; partial-power-down output | Active; 2 orderables obsolete, others last-time buy (addendum) | <https://www.ti.com/lit/gpn/sn74lv165a> | yes | GOOD. Choose an active orderable |
| S-SREG | SN74HC165 | Texas Instruments | TSSOP-16; SOIC-16 | 8 inputs, true and inverted serial output; 2-6 V | Active; some orderables last-time buy (addendum) | <https://www.ti.com/lit/gpn/sn74hc165> | yes | POSSIBLE. No partial-power-down output seen. No second maker opened |

## 12. Sites that could not be opened

Datasheets on these sites were not opened. No other route was tried after a refusal.

| Result | Sites |
|---|---|
| Blocked by this session's network rules | download.luminus.com (the 810 nm datasheet has been read since), tech-led.com, roithner-laser.com, infineon.com, murata.com, swissbit.com, datasheet.lcsc.com, and others |
| Reached, but the site refused the download | www.analog.com, www.nxp.com, www.digikey.com |
| Allowed, but the datasheet was not found there | look.ams-osram.com (SFH 2704), lumileds.com (2835 line page has no datasheet link) |
| Worked | www.ti.com, www.st.com, www.vishay.com, img.lumixtar.com, www.ushio.co.jp, downloads.cree-led.com, www.hamamatsu.com, ww1.microchip.com; product pages only on ams-osram.com, www.luminus.com and www.lcsc.com |

A few candidates came from searches and their sites were not tried: ISSI, MK, Tecate, Nichicon, Bartington and TDK.

## 13. Next steps

1. Ask Luminus for a written limit on how much lots may differ (`OI-LED-06`), and for output at 5 to 100 mA. Ask Cree for output at 5 to 30 mA and for a bin that starts at 660 nm.
2. Bench-test LED samples at low and full current, warm and cold. This is needed to close `OI-HEXTILE-02` and `OI-HEXTILE-29`.
3. Settle the near-infrared wavelength (`OI-LED-W1`) before ordering samples.
4. State the missing numbers in section 3, item 7.

## 14. Parts the split added

The figures come from [split-architecture.md](../interfaces/split-architecture.md) §4.3 and were not read again here. The off-head processor and the Wi-Fi part are in slot H-RF (§8). **Still with no part:** the 5 V converter for the AUX feed, and the separate 3.3 V regulator for the safety rail.

### Slots

| Slot | Board | Function | Requirement and source | Open item |
|---|---|---|---|---|
| L-DATA | head board | Isolated data link transceiver, head end of the cable | Full duplex, about 10 Mbit/s; reads HIGH when the line is open, shorted or idle; survives a cable fault. (split-architecture.md §4.3, §4.6) | `OI-SIMFW-71` |
| L-TONE | head board | Isolated receiver for the power-present tone | No edges on an open, shorted or stuck line. (split-architecture.md §4.1) | `OI-PWRSRC-11` |
| L-OFF | off-head board | Data link and tone transceiver, off-head end | As the head end, without isolation. (split-architecture.md §4.3) | `OI-SIMFW-71` |
| L-USBH | head board | Isolated USB 2.0 pair | Passes full speed and high speed; isolation class not set. (split-architecture.md §4.3) | `OI-PWRSRC-10` |
| L-USBO | off-head board | USB 2.0 signal conditioner | Makes up for two cables in a row. (split-architecture.md §4.3) | `OI-SIMFW-71` |
| L-DET | head board | Tone detector | Output drops when edges stop; about 0.3 ms at 10 kHz, assumed. (split-architecture.md §4.4) | `OI-PWRSRC-11` |
| L-FUSE | head board | 24 V input fuse switch | 24 V, 2.1 A for T1, 4.2 A at most for T2. (split-architecture.md §3) | `OI-PWRSRC-11` |
| L-DEMOD | head board | Contact-check detector | Two-way analog switch worked by IMP_EXC at 1 kHz, 3.3 V. (safety-circuits.md §5) | `OI-SWCI-34` |

### Candidates

| Slot | Candidate | Manufacturer | Package and body size | Key figures against requirement | Lifecycle, if seen | Datasheet | Opened | Verdict |
|---|---|---|---|---|---|---|---|---|
| L-DATA | ISO1452 | Texas Instruments | 10.3 × 10.3 mm | Full duplex; 50 Mbit/s; 5 kV RMS isolation; receiver settles HIGH on an open, shorted or idle line; 3-5.5 V on the cable side | not seen | <https://www.ti.com/lit/gpn/iso1452> | yes (for split-architecture.md) | GOOD |
| L-DATA | SN65MLVD203B | Texas Instruments | not read | Multipoint LVDS, lower swing, so quieter beside the EEG; not isolated | not seen | <https://www.ti.com/lit/gpn/sn65mlvd203b> | front page only (for split-architecture.md) | POSSIBLE. Needs a separate isolator |
| L-TONE | ISO1450 | Texas Instruments | As ISO1452 | Same family, half duplex | not seen | <https://www.ti.com/lit/gpn/iso1450> | yes (for split-architecture.md) | GOOD. No second maker opened |
| L-OFF | THVD1452 | Texas Instruments | not read | Full duplex; 50 Mbit/s; 3-5.5 V; bus pins stand ±18 V at most | not seen | <https://www.ti.com/lit/gpn/thvd1452> | yes (for split-architecture.md) | POSSIBLE. A short to 24 V in the cable can destroy it, so its failure must read as a stop |
| L-USBH | ISOUSB211 | Texas Instruments | 10.3 × 7.5 mm | USB 2.0 at all three speeds; certified to IEC 60601-1 according to its maker | not seen | <https://www.ti.com/lit/gpn/isousb211> | yes (for split-architecture.md) | GOOD. The isolation class asked for is not stated |
| L-USBO | TUSB211A | Texas Instruments | not read | Signal conditioner for cables to 5 m | not seen | <https://www.ti.com/lit/gpn/tusb211a> | yes (for split-architecture.md) | GOOD. The whole chain of two cables, conditioner and isolator is not checked |
| L-DET | SN74LVC1G123 | Texas Instruments | As slot T-U4 | Retriggerable one-shot; time set by one resistor and capacitor | not seen | <https://www.ti.com/lit/gpn/sn74lvc1g123> | yes (for split-architecture.md) | GOOD as a building block. Tone frequency not chosen |
| L-FUSE | TPS2663 | Texas Instruments | not read | 4.5-60 V; 0.6-6 A; 31 mΩ | not seen | <https://www.ti.com/lit/gpn/tps2663> | yes (for split-architecture.md) | GOOD. The over-voltage latch is a separate part with its own supply |
| L-DEMOD | SN74LVC1G3157 | Texas Instruments | not read | Two-way analog switch | not seen | <https://www.ti.com/lit/gpn/sn74lvc1g3157> | no (named in split-architecture.md) | LEAD. Settling time and tolerance owed |
