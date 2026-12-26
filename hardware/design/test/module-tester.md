# Module tester: requirements and functional design

**Date:** 2026-12-26

**Status:** Draft design input for schematic session S13. Not a controlled document. Nothing here is built or measured, and no part is selected.

**Decided (the principal, 2026-12-26, PROGRAM_PLAN.md §8, G2-5):** the owner's tester is a USB-C socket used with the app, with a good or replace light and no light-output test. The Depot and factory versions test light inside a closed, interlocked cover.

**Brief:** [scope.md](scope.md) §4, requirements 2 to 4

**Companions:** [module-id.md](module-id.md), [bench-matrix.md](bench-matrix.md), [electrical.md](../interfaces/electrical.md) §1

## 1. The two versions

| | Owner version | Depot and factory version |
|---|---|---|
| For | Warranty owners with several helmets or spare modules | Factory line, Depot |
| Form | A socket on a small box, powered by USB-C, with one simple light. The app gives the detail | The same socket board inside a closed light-tight box, with a 24 V supply and optical reference |
| Can light a module? | **No. It has no 24 V supply at all** | Yes, only with the cover closed |
| Tells you | Which module it is, whether its electronics and contacts are sound, and any stored prediction | Whether its electronics and contacts are sound, light output, driver limits and calibration |
| Does not tell you | **Whether the light output is still good** | Any prediction: the Depot has no owner's store |
| Shared | One socket board, one pin map, one set of non-light checks, one firmware core | Same |

Owners already have a planned route for a light check: the docked `LED` maintenance test in the helmet itself (`NP-FW-HUB-001` §6.9). It is refused today and waits on `OI-FWHUB-20`. A spare can be checked that way once it is fitted.

**Service partners.** Tier B partners may use the owner version for the electronic checks. It opens nothing.

## 2. Requirements

These are local labels, not `REQ-` numbers. A row with no firm source says so.

### 2.1 Both versions

| Label | Requirement | What fails without it | Source |
|---|---|---|---|
| MT-1 | Read the identity block and reject it unless its CRC, format and UID are valid | A mis-read ID attaches a prediction to the wrong module | `NP-HEX-ZM-001` §4.1; scope §4 |
| MT-2 | Read the wear totals and check their CRC against that module's UID | A record copied from another part would be believed | `NP-MOD-ID-001` §5.2 |
| MT-3 | Use the same 20-contact socket, key and contact part as the helmet | A tester pass would not show that the module works in a helmet | Scope §4 |
| MT-4 | Leave every contact unpowered until `SEAT#` reads a seated module, and drop power when it opens | Live contacts under a finger, and a part-seated reading that looks real | `NP-HW-HEXTILE-001` §7.3; `REQ-SKT-02` for the principle |
| MT-5 | Have no path that drives current into the electrode contacts 17, 18 and 20 | A module held against skin could carry stimulation with no safety processor in the path | CLAUDE.md §4.2; scope §4 |
| MT-6 | Count its insertion toward the module's total: send one mate command after a good read, once per insertion | Test insertions wear the contacts unseen | Scope §4; `NP-MOD-ID-001` §5.3.1 (MODID-4a) |
| MT-7 | Write nothing else to the wear record | A tester could alter wear history | `NP-FW-HEXTILE-001` §8.1 |
| MT-8 | Encrypt everything between tester and app, on every transport, with no clear fallback and no key held by NeurOne | Wear totals would cross a cable or radio in the clear. USB serial has no encryption of its own | CLAUDE.md §23, which names the headset and hub; applied here by the scope |
| MT-9 | Keep no module data after the module is removed. Keep only pairing keys and its own insertion count | The tester becomes a log of a household's use | `OI-PRIV-82` Q8 A; `NP-MOD-ID-001` §5.3.1 rule 5 for the principle |
| MT-10 | Never pass a raw UID to the app; pass the module code | The raw ID would leave the device | `NP-MOD-ID-001` §4.1; [module-id.md](module-id.md) §2 |
| MT-11 | Check itself against a reference plug, and say "clean or replace the tester socket" when that fails | A worn tester condemns good modules | §10 |

### 2.2 Owner version only

| Label | Requirement | What fails without it | Source |
|---|---|---|---|
| MT-12 | Contain no supply able to light an emitter: nothing above the 5 V USB input, and the `VLED+` contacts clamped below 1 V | A person looks into a lit module outside every helmet interlock | Decision G2-5; scope §4. The 1 V clamp is an inference: it is below the forward voltage of a single red or infrared LED (general knowledge) |
| MT-13 | Show and say a condition only: good, wear noted, replace, cannot tell. No count, date, hours or percentage | The owner learns how much someone else used the helmet | `OI-PRIV-82` Q8 A |
| MT-14 | Always say that light output was not tested | "Good" would be read as a promise about dose | Inference, from the limits of the checks |
| MT-15 | Give a verdict that does not rest on colour alone | A person who cannot tell red from green misreads it | Inference. HFE to confirm |
| MT-16 | Send nothing to the fleet | A tester has no helmet key, so a record from it would need a new identity in the fleet that groups one owner's spares | `OI-PRIV-82` Q5 A |

### 2.3 Depot and factory version only

| Label | Requirement | What fails without it | Source |
|---|---|---|---|
| MT-17 | Feed 24 V to the socket only while two independent cover switches both read closed, in hardware, with no software override | An operator's eyes are exposed to bright, mostly invisible light | Decision G2-5; §5 |
| MT-18 | Keep light leaving the closed box within the IEC 62471 Exempt Group, measured at the seams | A light-tight claim nobody checked | IEC 62471, §5 |
| MT-19 | Limit the 24 V supply in hardware to one tile's rated current | A shorted tile burns in a closed box | 1.04 A per tile, `electrical.md` §1 |
| MT-20 | Exercise the tile through its production registers | A bench shortcut would hide a calibration bug | `NP-FW-PBM1064-001` §6.6 |
| MT-21 | Remove heat from the tile, and stop at the tile's own 62 °C limit, never raised | Burns, and readings that drift during the test | CLAUDE.md §4.2; `NP-FW-BENCH-001` §7.1 item 1 |
| MT-22 | Carry traceable light references, with the certificate recorded in each result | The factory calibration is only as good as its reference | `NP-FW-PBM1064-001` §6.6 |

**Left out on purpose:** a battery, a screen, memory of past tests, a clock, and electrode tests in the owner version. Nothing in the record needs them.

## 3. Block diagram

```
                         OWNER VERSION
 USB-C (5 V only) --> input protection --> 3.3 V rail --> controller --> status light
                                             |               |     \---> encrypted link to app
                                             |               |
                       limited switch <------+--- SEAT# -----+   (hardware: no seat, no power)
                             |
   20-contact socket:   V3V3 (7)   I2C (9,10)   SYNC (11)   ALERT# (12)   SEAT# (19)
                        VLED+ (1-3): clamp below 1 V, low-current contact check
                        PGND  (4-6): low-current contact check
                        PD1, PD2, NTC (13-15): small measuring stage, AGND (16)
                        ELEC, SHLD, REC (17,18,20): NOT CONNECTED
   beside the socket:   room-temperature sensor

                   DEPOT AND FACTORY VERSION ADDS
 bench supply --> current limit --> cover switch 1 --> cover switch 2 --> VLED+ (1-3)
                                    (in series; the controller only reads them)
 light-tight box:  tile on heat sink --> integrating sphere or reference detector
 separate probe:   isolation check on contacts 17, 18, 20 with the tile unpowered
```

## 4. Pin map to the tile socket

| Pin | Net | Owner version | Depot and factory version |
|---|---|---|---|
| 1, 2, 3 | `VLED+` | Clamped below 1 V. A small current goes in at one contact and out at another, and the third senses. Rotating them gives each contact's resistance alone | Same, then 24 V through the limit and both cover switches |
| 4, 5, 6 | `PGND` | Return, and the same three-way contact check | Same |
| 7 | `V3V3` | 3.3 V through a limited switch, current measured | Same |
| 8 | `DGND` | Logic return, joined to `PGND` at one point in the tester | Same |
| 9, 10 | `SDA`, `SCL` | Address `0x30`, 400 kHz. Pull-ups from the switched rail, so that an unpowered tile is not fed through them | Same |
| 11 | `SYNC` | Held low | Driven with a test clock |
| 12 | `ALERT#` | Pull-up from the switched rail, read | Same, with timing |
| 13, 14 | `PD1_K`, `PD2_K` | Leakage, and optional response to room light | Calibrated, 14 to 72 µA range |
| 15 | `NTC` | Resistance, compared with the room sensor | Same, with a temperature step |
| 16 | `AGND` | Measuring return, joined at one point | Same |
| 17, 18, 20 | `ELEC`, `ELEC_SHLD`, `ELEC_REC` | **Not connected** | Isolation check only, tile unpowered, on tile types that have them |
| 19 | `SEAT#` | Pull-up as on the cluster board, read as a resistance | Same |

- The tester's `SEAT#` pull-up should match the cluster board's once that has a value (`OI-SHELL2-15`).
- The place of contact 20 is open (HT-DRC-22), so the socket board cannot be finished before the tile's.
- The tester reads one tile alone, so a shared-bus address scheme does not stop it. It must follow the tile's address rule if that changes (`OI-HUB-C15`, `OI-FWTILE-07`).

## 5. Eye safety

### 5.1 Owner version

It emits no module light. Its only light is its own status light, so no cover is needed.

### 5.2 Why a lit module must be covered

- Tile light may reach 400 mW/cm² peak. The average allowed at 808 nm is about 329 mW/cm², and at 830 nm about 364 (CLAUDE.md §3).
- The infrared eye limit is **10 mW/cm²** for exposures of 1,000 s or more, over 780 to 3,000 nm. Shorter exposures allow more (`NP-BIB-PBMIRR-001` §3.2, from ICNIRP 2013).
- **Estimate (inference).** Treat the 40 mm tile face as an even source of 13.9 cm², seen straight on, with the scalp irradiance as its output. The long-exposure limit is then reached at about 12 cm at 329 mW/cm², 12.5 cm at 364 and 13 cm at 400. A person holding a module up to inspect it is at about that distance. The estimate ignores beam shape, so it is a scale, not a safe distance.
- Infrared at 808 to 1,064 nm is dim or invisible, so a person gets no warning and does not look away. The 660 nm light is bright, and its retinal limits need their own calculation. **No IEC 62471 classification of a tile was found** (`NP-FEAS-PBMCH-001` says no derivation exists).
- A T2-D laser tile also falls under laser safety rules, IEC 60825-1 (general knowledge). Keep it out of the light test until T2 has its own review.

### 5.3 Depot and factory box

| Layer | Design | How it is checked |
|---|---|---|
| 1. Enclosure | Light-tight, with an overlapped seam and a dark interior | Light at seams and holes measured with a tile at full output: Exempt Group |
| 2. Interlock | Two switches of different types in series with 24 V. Opening the cover opens both | Open the cover at full output and measure the time to dark. **No limit is stated; to be measured** |
| 3. Welded switch | The controller compares the two switches before each test and refuses if they disagree | Short each switch in turn |
| 4. Stored energy | Small, bounded capacitance after the switches | Part of the time-to-dark test |
| 5. Safe default | Tile registers reset to off at every power-up, so closing the cover never starts light by itself | `NP-FW-HEXTILE-001` §11 |
| 6. Service | No tool or software setting defeats the cover | Review |

A qualified laboratory must assess the tile and the closed box to IEC 62471 before the first box lights a tile. A new open item is needed.

## 6. Why it cannot stimulate a person

1. **No source.** The owner version has no supply above 5 V and no output stage.
2. **No path.** Contacts 17, 18 and 20 have no conductor in the owner version. In the Depot version they reach only an isolation meter, with the tile unpowered.
3. **No reach.** The socket is a box on a table. It has no accessory port in the first version.
4. **No light** in the owner version, and none outside the closed box in the other.
5. **It does not use, copy or stand in for the safety processor.** It is not connected to a helmet and holds no protocol key, so it cannot start or sign a session.

## 7. Checks and pass limits

"To be measured" means that no source gives a limit. None is invented here.

| # | Check | How | Pass limit | Source of limit | Owner | Depot |
|---|---|---|---|---|---|---|
| C1 | Seated | `SEAT#` resistance | Reads the 1 kΩ link; tolerance to be measured | `NP-HW-HEXTILE-001` §7.2 | Yes | Yes |
| C2 | Not shorted | `V3V3` current at switch-on, limited | At most 2 mA in standby | `NP-HW-HEXTILE-001` §8.3 | Yes | Yes |
| C3 | Identity | MT-1 | Exact | `NP-HEX-ZM-001` §4.1 | Yes | Yes |
| C4 | Module code | Read and check its CRC | Exact | [module-id.md](module-id.md) §2 | Yes | Yes |
| C5 | Wear record | MT-2 | A valid copy is served | `NP-FW-HEXTILE-001` §8.1 | Yes | Yes |
| C6 | Tile firmware | Read the version | A version the app knows | `REQ-FWTILE-13` | Yes | Yes |
| C7 | Fault latch | Read `STATUS` | No fault bit. `RESET_SEEN` alone is normal after power-up | `NP-FW-HEXTILE-001` §5.7 | Yes | Yes |
| C8 | Wear flags | Derate, retire and insertion-limit bits | None set. The insertion bit has no threshold yet | `NP-MOD-ID-001` §5.2, §5.3.1 | Yes | Yes |
| C9 | Power contacts | Three-way low-current measurement on 1 to 3 and 4 to 6 | At most 50 mΩ each; the end-of-life limit is to be measured | `NP-HW-HEXTILE-001` §7.1. `SH2-DRC-09` allows under 20 % drift over cycle life | Yes | Yes |
| C10 | Temperature sensor | Compare with the room sensor after settling | Finite and believable. The hub flags a 1.5 °C offset at rest; whether that suits the tester is to be measured | `durability-maintenance.md` §7.3 | Yes | Yes, with a step |
| C11 | Light sensors, passive | Leakage and response to room light | To be measured. A dark room must not fail a module | None stated | Optional | Yes |
| C12 | Stored prediction | The app looks up the module code | – | [module-id.md](module-id.md) §4 | In the app | No |
| C13 | Local wear rule | The app compares the totals with a signed, versioned rule set | **None exists.** Until one does, "wear noted" comes only from C8 and C12 | CLAUDE.md §5.2 for models sent to devices | Later | Later |
| C14 | Over-temperature path | Set the tile's threshold below room temperature and watch the fault bit and `ALERT#` | Fault set and `ALERT#` low | `NP-FW-HEXTILE-001` §5.7. Needs `OI-FWTILE-01`, and tile firmware that samples temperature with no channel on | Later | Yes |
| C15 | Light output, each colour | In the closed box | Within ±10 % of target | FAI-SM-04 | **No** | Yes |
| C16 | Calibration factors | Integrating sphere | 0.5 to 2.0 times the default value | `NP-FW-PBM1064-001` §6.6 | **No** | Factory |
| C17 | Dose metering | Against the reference | Error at most ±15 % at 100 mW/cm² | FAI-SM-06 | **No** | Yes |
| C18 | Fouling and ageing detection | Attenuate the light as the first article does | Flags as specified | FAI-SM-07, FAI-SM-08 | **No** | Sample |
| C19 | Peak limit held in hardware | Command full current | At most 400 mW/cm² | `REQ-TDRV-01` | **No** | Yes |
| C20 | Average limit held in hardware | Command a long on-time | At most 50 % conduction today; being redesigned | `REQ-TDRV-02`, `OI-HEXTILE-30` | **No** | Yes |
| C21 | Forward voltage at low current | Very low current from the 24 V supply. **It still emits a little, so the cover is closed** | To be measured; no emitter selected (`OI-HEXTILE-02`) | None stated | **No** | Yes |
| C22 | Electrode isolation | Tile types with electrodes, unpowered | To be measured. `SH2-DRC-27` sets under 1 nA for the board's mux, not for a tile | None stated | **No** | Yes |

### 7.1 What each check is worth

- **C3 to C8 cost only firmware,** and with C12 they answer the principal's request.
- **C9 is the best extra check.** Insertion wears contacts, and no helmet check found here measures them alone.
- **C10 uses contacts that are already there.** It finds a broken sensor that would otherwise read cold (finding S-4 in `electrical.md`).
- **C11 is weak.** It depends on the room, and PD1 sits behind the window.
- **C21 looks harmless but needs a full LED-string voltage,** which is why the owner version leaves it out.

### 7.2 The verdict

| Verdict | When | Light |
|---|---|---|
| **Good** | C1 to C10 pass and no prediction is stored | Good signal |
| **Wear noted** | A stored prediction says "plan to replace", or the derate or insertion flag is set | Good signal, slow pulse |
| **Replace** | Identity or the wear record fails, a fault will not clear, a sensor is broken, contacts are out of limit, the retire flag is set, or a stored prediction says "replace now" | Replace signal |
| **Cannot tell** | Not seated, not paired, unknown type, or the tester failed its own check | Neither; the app explains |

A lost wear record is a "replace" only if the module cannot write a new one. A tile with a valid ID and an empty record is a new tile. A blanking plug (seated, no supply current, no answer) shows as "Blanking plug, link resistor good".

## 8. Power and link

- **Power:** USB-C, 5 V only, no power negotiation. A tile draws at most 2 mA in standby and 25 mA active, so any USB port is enough.
- **Encryption:** reuse the ruled channel of `OI-SIMFW-71`: pairing with a printed 8-digit code, keys made at both ends, then a fresh session at each connection. It runs under any transport. Cryptographic code is the shared Rust core (CLAUDE.md §22). A button on the tester opens pairing.
- **The pairing code on the tester is secret. The code on a module is not.** Labels must make the difference plain.
- **Transport is a real choice.** The decision says USB-C and the app. An iPhone app cannot normally open a USB serial device (general knowledge; confirm with Apple's current rules). Bluetooth reaches every phone, and the zero-radio rule is about the scalp, where the tester is never worn. **Recommend** USB-C for power and for data where the host allows it, plus Bluetooth for phones, both under the same encrypted channel.
- **App role:** the warranty owner's login only, because the lookup lives in the owner's sealed store.

## 9. Which T1 accessories could it also accept?

| Accessory | What could be checked without driving a person | Recommendation |
|---|---|---|
| Nasal probe | ID, sleeve type code, sensor leakage | Second stage. Its light test is Depot only |
| Audio cups | ID, coil resistance, microphone bias | Second stage |
| Ear clip | ID, wire continuity | Second stage. **No stimulation, and no impedance check on an ear** |
| Stimulation lead and pads | ID and type, wire continuity | Second stage |
| EEG net | ID, size, presence loop, lead continuity into a shorting block | Second stage. The size check is worth most |
| Goggles | ID only | Depot for the rest |
| Vibration pad | ID, coil resistance | Second stage |

**Recommend tiles and blanking plugs only in the first version.** No accessory connector exists yet (`OI-NASAL-07`, `OI-AUDIOHW-07`, `OI-VNSCLIP-06`, `OI-MMSOCK-11`). When one common connector is chosen, leave board space for one read-only port: ID line, ground and a low-voltage continuity check, with no driver. MT-5 would then apply to that port too.

## 10. Contact wear

- The documents conflict: at least 500 cycles with 0.8 µm gold (`NP-HW-HEXTILE-001` §7.1), or at least 1,000 with 0.5 µm (`SH2-DRC-08`, `SH2-DRC-09`). Neither test has run.
- Each test takes one insertion from the module's life. **Recommend** testing when a module comes out of storage, after a move, or when the app asks, never as a routine.
- The tester's socket sees every module, so it wears first. Make the contact block replaceable, count its insertions, and use MT-11's reference plug to tell tester wear from module wear.
- 20 contacts push back with about 9 N in all, at 0.46 N each ([structure.md](../structure/structure.md) §7, calculated). In the helmet a tile also has to bend its two catch leaves, which takes about 29 N, 38 at worst. The box needs a lid or lever that presses evenly on the tile's border, not its window. **It should not use the tile's catch,** so that a test does not wear it. It should work one-handed, as `RISK-22` asks.
- Hold the tile by its rim so that nothing touches the window.

## 11. Parts outline

No part is chosen. Existing parts are named so that one part can serve twice.

| Function | Outline | Reuses |
|---|---|---|
| Socket | The helmet's spring-contact block on a replaceable board | Same contact part and pattern as the helmet's socket frame: three rows at 2.54 mm, one contact height ([structure.json](../structure/structure.json); `OI-SHELL2-12`) |
| Controller | Small processor with USB, Bluetooth if accepted, and protected key storage | – |
| 3.3 V supply and limited switch | Regulator and current-limited load switch | – |
| Sensor stage | One amplifier and mux channel | Cluster controller front end (`electrical.md` §2.2) |
| Contact check | Small current source, clamp and amplifier | – |
| Room sensor | Same thermistor type as the tile | Tile part, once chosen |
| Status light, pairing button | A light that can show pattern as well as colour | – |
| Reference plug | A plug with known resistors on more pads | Blanking plug body (A26) |
| Lid with lever | Moulded | M10 |
| Depot: 24 V supply and limit | One tile's rating, 1.04 A | – |
| Depot: cover and two switches | Different types, in series | – |
| Depot: optics | Integrating sphere and traceable detector at 660, 808 and 1,064 nm | The factory calibration fixture |

## 12. Questions for the principal

The full list for this session, for all three files. The owner tester's form and the absence of a light test are already decided (G2-5).

| # | Question | Recommendation |
|---|---|---|
| Q1 | Which parts beyond tiles get an ID? | **Nasal probe, each audio cup, goggles, ear clip, stimulation lead, EEG net, vibration pad, and the shell through its wiring node.** Not plugs, sleeves, gel pads, shades, the prescription insert, cables or chargers |
| Q2 | May each module carry a printed code? | **Yes: random, seven characters,** never given to the fleet or registry |
| Q3 | May the owner's app keep each module's code and last known place, never uploaded? | **Yes.** It is the only way found to follow a moved or loose module without telling the fleet |
| Q4 | Does the app show wear as a word only, never a count, gauge or percentage? | **Yes.** It follows from `OI-PRIV-82` Q8 A, though "battery tester" suggests a gauge |
| Q5 | Do tester readings ever go to NeurOne? | **No.** The cost is that the fleet never learns how stored modules age |
| Q6 | Bluetooth as well as USB-C in the owner's tester? | **Yes.** Without it iPhone users are probably shut out |
| Q7 | Tiles only at first, or accessories too? | **Tiles and blanking plugs first,** with board space for one read-only accessory port |
| Q8 | Should each tile carry its own factory light calibration? | **Yes,** on both tiers. Otherwise a spare or moved tile runs on default values |
| Q9 | Who may use bench access to a safety line? | **Factory and Depot only,** in fixtures, never a partner or owner tool ([bench-matrix.md](bench-matrix.md) §4) |

## 13. Doubts

- **"Good" is a narrow word here.** The owner version cannot find a module whose light has faded since its last session. The wording in the app matters as much as the circuit.
- **Regulatory has not said what the tester is.** It is not worn, but it is sold for use with the helmet, and a Pro owner may use it.
- **C9 through worn tester contacts** may not separate the two halves well. It needs a bench trial before the check is promised.
- **The eye figures in §5.2 are estimates** from simple geometry in this file.
