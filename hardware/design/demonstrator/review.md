# EEG demonstrator: independent design review

**Status:** Review of schematic draft A, 2026-12-27. A desk review by a second Claude session, not by an engineer. Not a controlled document.

**Scope:** The electronics, battery box and net of the [demonstrator](demonstrator.md). The software is left out, except for what it needs from the hardware.

**Verdict:** **Not ready for layout. Not ready to be worn.** The wiring is right and matches the maker's pin table. Seven things must change first. After that it is ready for a human engineer's check.

## 1. Must fix before layout

| No. | Finding | Evidence | Proposed fix |
|---|---|---|---|
| L1 | **One fault can pass more than the 50 µA direct-current limit.** The safety analysis stops at 5.25 V, but the converter makes its own higher voltage inside | TI's figure for the sister part ADS1298 is supply plus 1.9 V on pin 55. A TI forum table gives 6.9 V. At 7.15 V, seven sites high and one low give **62.7 µA**, where [safety.md](safety.md) §4 gives 46.0. How much current that inner supply can give is not known | Raise the resistors (§5). Ask TI how much current pin 55 can supply. Until then, treat this as a fail |
| L2 | **A shorted regulator breaks all three analog chips at once.** The clamp D4 holds about 7 V. The converters may see at most 5.5 V and the buffer U3 at most 6 V | SBAS499C §7.1; OPA388 sheet §6.1; SMAJ5.0A breakdown 6.4 to 7.0 V (distributor data). A failure caused by the first fault counts as part of it, so "two faults" in safety.md is not a safe reading. Worst pattern: **381 µA at the reference**, 99 at the bias electrode, 68 at a site | Two regulators in series, or a circuit that switches the supply off below 5.5 V. D4 alone cannot do it. Do the same for the 3.3 V side: D5 also holds 7 V, and the limit there is 3.9 V |
| L3 | **A wet electrode line that touches the battery line passes up to about 570 µA.** The reference has only 10 kΩ, so the body feeds current back into the 5 V supply through U3 | Own sum: static clamp at 8.5 V, body at zero ohms, 0.6 V input diodes. Return at the reference is 292 µA. At a 7.2 V battery the total is 307 µA. A line that touches the 5 V supply is only 26 µA | Raise the reference resistors. Put the battery in its own dry compartment, away from the net socket. Coat the input side. Keep a wide gap between battery copper and skin-side copper |
| L4 | **The kit connector J4 is a mirror image.** The board cannot plug on top of the kit with its parts facing up | Placement file: pins 1, 14, 15, 32 at (75.5, 7.7), (111.1, 7.7), (111.1, 56.0), (66.4, 56.0). That runs clockwise from above. ST's UM3301 figures 6 and 26 run the other way. KiCad's stock footprint has this shape | Put J4 on the bottom side, or draw a new footprint from UM3301 figure 6. Print it at full size and lay it on a real kit |
| L5 | **The kit's antenna lies under the converters.** Layer 2 is unbroken ground there | UM3301 figure 3: the antenna sticks out past the D15 end, midway between the sockets. That is about x 50 to 60, y 32 on our board (scaled from the photo). U1 and U2 are at x 52. The kit's radio board also stands between the sockets, right under ours | Turn or move our board so that nothing covers the antenna, or join the two with a short cable. Measure the height of the radio board first |
| L6 | **Fuse F1 is rated for 6 V on a 10 V battery** | Three distributors list the 1206L050YR at 6 V direct current. The exact "HF" part was not found with a voltage. The second source, Bourns MF-NSMF050-2, is listed at 13.2 V | Littelfuse 1206L050/15YR, listed at 15 V, or the Bourns part. Put a fuse at the battery holder too: today the battery wires have none |
| L7 | **The "off until told" resistors are too weak on paper.** Three 100 kΩ pull-downs hold the shared start, reset and power-down lines | SBAS499C §7.5: each digital input may leak up to 10 µA. Two chips through 100 kΩ is up to 2 V. A sure "low" needs 0.66 V or less. Real leakage is usually far lower | 10 kΩ for R15, R16 and R17 |

## 2. Must fix before anyone wears it

| No. | Finding | Evidence | Proposed fix |
|---|---|---|---|
| W1 | **The bias loop becomes unstable when the reference electrode dries out** | Own simulation, with 50 pF of lead wiring. Good contact: 60° to 78° of margin. Reference at 300 kΩ: 20° to 30°. At 500 to 700 kΩ: none left. At 1 MΩ it oscillates. The original deck stopped at 100 kΩ and never varied the reference. The resistors hold the current to 12.5 µA, so it is mainly a signal fault | C56 of 22 nF kept at least 37° in every case tried up to 1 MΩ. It cuts the 60 Hz help from about 2.9 times to 0.7. Firmware must stop the bias drive when the reference is poor |
| W2 | **The two monitor channels do not measure their own electrodes** when current is sent into them | Own simulation, 6 nA. The reference monitor reads 599 µV at 0, 5, 20 kΩ and 1 MΩ alike, because the buffer follows the electrode. The bias monitor also stays near 598 µV up to 20 kΩ, and 562 at 1 MΩ | No new parts. **Reference:** send current into the reference monitor and read any site: 30 µV at 5 kΩ, 120 at 20 kΩ. **Bias:** send current into any site and read the bias monitor: 60 µV at 10 kΩ. Write this into the software plan and the test plan |
| W3 | **USB is the one path to the mains, and the plate is its only guard.** The resistors do not help here | The static clamps sit before the resistors. If the box's ground rises, they conduct straight to the skin. A laptop fault at 120 V through 1 kΩ of body is about 120 mA. The limit is 0.5 mA | Leave the USB extension and its hole out. Load the program with the case open and the battery out. The plate then guards nothing vital |
| W4 | **The net plug fits laboratory equipment.** It is a common 16-way, 2.54 mm ribbon plug | Parts list: 302-S161 | Use a shape found on no other equipment, with every contact set back. Check that it still pulls free |
| W5 | **Salt water can join Fpz to Fp1 and Fp2** | Net table: 26 mm between centres in the small size. Holders are 22 mm wide, so 4 mm of skin is left. A joined pair shows a false trace. It is not a shock risk | Narrower holders on the forehead, or gel there. Check with the wet leakage test, pair by pair |
| W6 | **Cleaning is not described** | No text in [net.md](net/net.md). Makers' advice differs: some allow a short soak in 1 % bleach, others only wiping | One wearer for each set of sponges. New sponges each time. Follow the ring maker's sheet. The reviewer approves the written steps |
| W7 | **Straps at the throat, and small parts** | The chin strap and the 600 mm bundle. No break-away force is stated. The sponge is 6 mm across | A chin strap that opens by itself, or none. Set and test a pull-out force. Keep the net away from small children at showings |

## 3. Minor

| No. | Finding | Proposed fix |
|---|---|---|
| M1 | U2's clock input floats until firmware starts U1's clock | 100 kΩ from net `CLK` to ground |
| M2 | R2 would have to burn off 0.47 W if the regulator shorts. It is a 0.1 W part. D4 would take about 1 W | A fusible or larger resistor. Test what gets hot |
| M3 | Q1's second source, SI2301CDS, allows 8 V on its gate. A fresh battery gives about 10 V | Strike it out. The first choice, AO3401A, allows 12 V |
| M4 | Murata 1 µF (GRM188R71E105KA12D) is listed as end of life, 390 pF (GRM1885C1H391JA01D) as not for new designs, and 100 µF (GRM31CR60J107ME39L) as the same by some sellers | Choose current parts. GRM1885C2A391JA01D is offered for the 390 pF |
| M5 | D4 may leak up to 0.8 mA at its rated 5 V | Goes away with the fix for L2 |
| M6 | TI asks for the charge pump supply, pin 54, to be joined at one star point, and for 10 µF and 0.1 µF at each supply. The 0.1 µF parts on the analog supply are missing at both converters | Add 100 nF at pins 54, 56 and 59 of each converter. Make the star in layout |
| M7 | Several capacitors stand far from their pins in the placement study: pin 55 to C40 is 10 mm, and pin 24 to C36 is 10.5 mm | Move the small ones closest |
| M8 | The ceramic 100 µF on pin 28 can turn vibration into noise (SBAS499C §11) | Tap test. Keep room for a tantalum part |
| M9 | At a gain of 24 the input range is ±187 mV. Mixed or dried electrodes can use it up | Show "off scale". Drop to a gain of 12 if it is seen |
| M10 | Nickel cells sit near 1.2 V each, so 7.2 V in all. The 7.0 V stop leaves little of their charge range. The 20 hours are not safe to state for them | Measure with nickel and alkaline cells |
| M11 | At 120 g on a 13 mm ring, pressure is about 9 kPa, or 67 mmHg, if the ring carries it all | Aim lower. Look at the skin after 10 and 30 minutes |
| M12 | One resistor of a pair can fail short and nobody would know | Compare the contact-check zero for each site before every session |

## 4. Currents through the wearer

**Method:** Own node sums in Python, checked against the original deck. Body and electrodes count as zero ohms.

**Limits:** IEC 60601-1, patient auxiliary current, types B and BF. **None was read in the standard.** All come from search extracts.

| Kind | Normal | One fault | Where seen |
|---|---|---|---|
| Direct | 10 µA | 50 µA | [Test laboratory document](https://www.advancedenergy.com/getmedia/40d608e1-4f83-49d0-ad8b-545b7e26842c/en-certification-IEC60601-1-04-25.pdf). Same figures as safety.md |
| Alternating, B and BF | 100 µA | 500 µA | [Copy in a public FDA docket](https://downloads.regulations.gov/FDA-2020-D-1138-0085/attachment_1.pdf) |
| Alternating, CF (heart contact) | 10 µA | 50 µA | [Power supply maker's guide](https://psu.deltaww.com/uploads_delta/698ec66eab1a4LeakageCurrentConsiderationsforMedicalPowerSupplies.pdf), for patient leakage |

| Case | Current, µA | Limit, µA | Result |
|---|---|---|---|
| Normal, direct: all chip and clamp leakage together | At most 0.13 | 10 | Pass |
| Normal, alternating: bias drive at full swing | 12.5 | 100 | Pass |
| Normal, alternating: contact check, one site; all nine | 0.007; 0.065 | 100 | Pass |
| Firmware picks the largest contact-check current | 28.8 at one site | 50 direct | Pass |
| Bias output stuck at either end | Under 0.2 | 50 | Pass |
| One line on the 5 V supply | 26.3 | 50 | Pass |
| One line on ground, static clamp shorted | 26.3 | 50 | Pass |
| U1 fails, 5.25 V, seven high and one low | 46.0 | 50 | Pass, 8 % margin |
| **U2 fails, 5.25 V, at the bias electrode.** Not in safety.md | 45.1 | 50 | Pass, 10 % margin |
| **U1 fails, with its inner 7.15 V** | 62.7 | 50 | **Fail** (L1) |
| **U2 fails, with its inner 7.15 V** | 61.4 | 50 | **Fail** (L1) |
| **Regulator shorts and breaks the chips** | 68 to 381 | 50 | **Fail** (L2) |
| **One line on the battery, wet box** | 307 to 574 | 50 | **Fail** (L3) |
| One series resistor shorts, all else healthy | No change | 10 | Pass, but hidden (M12) |
| Battery reversed | None. Q1 blocks it | 50 | Pass |
| Healthy grounded laptop on USB, plate beaten | Its earth and leakage reach the skin | 100 alternating | **Not acceptable** |
| Mains fault through USB, plate beaten | About 120,000 through 1 kΩ | 500 alternating | **Can kill** (W3) |

**Static discharge:** the clamp's rating is 12 kV contact and 15 kV air, as stated. After it, 100 kΩ keeps the converter's input current near 0.1 mA and 10 kΩ keeps U3's near 1 mA. Both chips allow 10 mA. That covers the chips, not the wearer's comfort or the finished box. No test exists.

## 5. Resistor choice, for the engineer

| Sites and monitors | Bias | Reference | U1 or U2 fails, 7.15 V | Noise with converter, 0.5 to 100 Hz |
|---|---|---|---|---|
| 99.8 kΩ (now) | 200 kΩ | 9.98 kΩ | 62.7 µA | 0.47 µV RMS |
| 130 kΩ | 300 kΩ | 49.8 kΩ | 48.1 µA | 0.58 |
| 150 kΩ | 300 kΩ | 49.8 kΩ | 41.7 µA | 0.61, just over the 0.6 target |

- **No row fixes L2 by itself.** At 150 kΩ the reference would still see 137 µA. The supply must be held below 5.5 V.
- **C24 and the bias loop must be worked out again** for any new value.

## 6. Noise, hum and supply, rerun

| Question | Theirs | Mine | Agree? |
|---|---|---|---|
| Resistor and buffer noise, inputs joined | 0.43 µV RMS | 0.43 | Yes |
| With the converter | 0.47 | 0.47 | Yes |
| Bias loop, good reference contact | 160 to 189 Hz, 64° to 79° | 158 to 186 Hz, 63° to 78° | Yes |
| Bias loop, poor reference contact | Not run | Unstable above 500 to 700 kΩ | **New** (W1) |
| Common signal turned into difference, 60 Hz, site at 1, 10, 30, 60 kΩ | -68, -75, -69, -59 dB | -61, -67, -67, -55 dB | **Mine is worse:** I add 50 pF of lead wiring. The 60 dB target still holds at 10 kΩ, and fails near 60 kΩ |
| Lowest regulator input at a 7.0 V battery | Not stated | 6.6 V | Enough for 5 V |
| Battery ripple from radio bursts | 60 mV | 60 mV | Yes |

Coupling through copper and air was not modelled by either of us. With the antenna under the converters (L5), it could be the largest noise source.

## 7. The battery box

- **The plate's shape is sound.** On the drawing's own sizes, no position opens both holes.
- **Ways round it:** a small magnetic USB adapter left in the port, a bent or loose plate, a side gap, or an open case.
- **Other ways to reach the mains:** a bench supply or charger clipped to the battery wires, a programmer or oscilloscope on the kit's pins, and the net plug in other equipment (W4).
- **Metal on the switch, button or light** is a further path for touch and static. Use plastic ones.

## 8. The net

| Point | View |
|---|---|
| Sites | The nine and their plug order match the interface sheet. The bias pin has a different name there, `EEG_DRL` |
| FCz as reference | Sound. It lowers the signal at F3, F4, C3 and C4, which sit near it |
| Fpz as bias | Sound. Bare skin and easy to see. See W5 for the gap |
| Salt water for one hour | **Doubtful.** Published work says that such sponges dry quickly, but gives no figure for this ring. Run one hour on the dummy head, then on skin, with a contact check every ten minutes |
| Materials | Ask for skin-contact papers for silicone, epoxy, elastic and sponge. Choose latex-free elastic |

## 9. What a human must decide

1. Whether 10 and 50 µA are the right limits, read in the current standard, and which applied-part type fits.
2. Whether a shorted regulator and the chips that it breaks count as one fault. This review says yes.
3. Whether the converter's inner 6.9 V must be assumed on every input after a failure. This review says yes, until TI answers.
4. How much margin is enough. Even 48 µA against 50 is thin.
5. Whether water inside the box is a fault to design for. With salt water beside it, This review says yes.
6. Whether any USB opening is allowed in a box that is worn.
7. The skin materials, the pressure, the cleaning steps and the pull-out force.

## 10. What I confirmed

- **Wiring:** 141 parts, 474 pins and 96 joined nets, rebuilt from the four schematic files with my own program. No difference from their netlist.
- **All 64 pins of the ADS1299** match TI's table in SBAS499C §6: supplies, reference, the four inner-supply capacitors, clock choice, reserved pins, unused bias pins and spare digital pins.
- **Clock and start:** U1 makes the clock and U2 takes it. Separate selects are allowed with `DAISY_EN` at 1. The register values 0xF5, 0xD5, 0xE0 and 0xEC mean what the design says. The warning about the shared reset pin is right: U2 needs its clock, then a wait of about 130 ms, then a reset command.
- **Bias amplifier:** channel 4 with both inputs on the buffer does give the common signal. BIASIN tied to BIASOUT is harmless.
- **Kit pins (UM3301 Rev 4, table 14):**

| Use | Header pin | Chip pin | Free by default? |
|---|---|---|---|
| Clock, data in, data out | D13, D12, D11 | PB4, PB3, PA15, all SPI1 | Yes. PB4 also drives light LD1 |
| Select 1, select 2 | D10, A4 | PA12, PA5 | Yes |
| Start, reset, power-down | D8, D7, D6 | PB15, PB9, PB0 | Yes. PB15 and PB9 reach the debug chip only if bridges are changed |
| Data ready 1, data ready 2 | D5, A1 | PB14, PA6 | Yes, on different interrupt lines |
| Net loop, button, light, battery | D4, A2, A3, A0 | PA11, PA2, PA1, PA7 | Yes. PA7 is an analog input |

- **Voltage:** the kit runs at 3.3 V and takes 7 to 12 V on VIN with jumper JP1 on 5-6. The converter accepts 3.3 V.
- **Pins and packages** of LP2985, OPA388 and TPD4E05U06, against their TI sheets. AO3401A's gate rating.
- **Parts seen for sale with the right value and size:** 49.9 kΩ and 4.99 kΩ 0.1 %, 4.7 nF, 390 pF, 10 µF, 100 µF, SMAJ5.0A, both net sockets, the header kit.

## 11. What I could not confirm

| Item | Why |
|---|---|
| **ADS1299-4 pins 1 to 8** | TI's table lists them for the larger parts only and says nothing for this one. TI forum answers differ: one says ground, another says supply for a sister part. The other 56 pins have the same names. **Ask TI** |
| Current available from pin 55 | Not in the sheet. The 6.9 V itself is from forum answers and the sister part |
| Exact ratings of the 1206L050YRHF | Only the part without "HF" was found |
| 1 nF, 47 pF, 10 nF and 100 nF Murata numbers; the RC0603 resistors; JST connector; all TDK, Vishay and Microchip second sources but SI2301CDS | Not found, or not looked up. The number codes read correctly |
| Pin length of the header kit against the radio board's height | No drawing opened |
| The IEC limits | The standard is not free to read, and the copies found could not be opened |
| The antenna's exact place | Scaled from ST's photo |
| KiCad's own electrical check | Not in version 7's command line |

**Outside sources read:** [TI SBAS499C](https://www.ti.com/lit/ds/symlink/ads1299.pdf), [TI OPA388](https://www.ti.com/lit/ds/symlink/opa388.pdf), [TI LP2985](https://www.ti.com/lit/ds/symlink/lp2985.pdf), [TI TPD4E05U06](https://www.ti.com/lit/ds/symlink/tpd4e05u06.pdf), ST UM3301 Rev 4. Seen in search extracts only: [TI forum pin voltages](https://e2e.ti.com/cfs-file/__key/communityserver-discussions-components-files/73/Pins-Voltage.pdf), [TI forum on unused ADS1299-4 inputs](https://e2e.ti.com/support/data-converters-group/data-converters/f/data-converters-forum/1107813/ads1299-4-how-should-i-wire-redundant-channels-which-aren-t-on-the-4-channel-chip-channels-5---8), [electrode cleaning](https://www.brainproducts.com/support-resources/how-to-disinfect-your-brain-products-eeg-equipment/), [sponge electrodes drying](https://www.andrew.cmu.edu/user/skkelly/Papers/Krishnan_Sponge_EMBC_2020.pdf).
