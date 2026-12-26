# Split electronics: head unit, off-head unit and the cable between them

**Status:** Proposal for Safety's review, 2026-12-26. Not a controlled document. Nothing here is built, simulated or measured.

**Basis:** The one-shell layout and the later decisions of 2026-12-26 in [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) §8: power input, 22 F store, fan, radios and storage off the head, on a desk or a belt; the safety processor, its power cut-off and every enable line on the head; every head part as light as it can be; 20 tiles fitted in 34 sockets, with all 34 allowed.

**Companions:** [split-nets.csv](split-nets.csv) (nets that are new, moved or changed; it overrides [nets.csv](nets.csv) where both have a row) and [split-architecture.svg](split-architecture.svg).

**Replaces:** §13 of [safety-circuits.md](safety-circuits.md), and the hub placement in [electrical.md](electrical.md), once accepted.

**Marks:** **(calculated)** comes from the figures stated beside it. **(inference)** is this file's reasoning. **(assumed)** has no source and needs a row in the register of unjustified choices before a controlled document uses it.

**Safety must review all of this. No limit is changed and no control is removed.**

![Block diagram of the split](split-architecture.svg)

## 1. Results

| Question | Recommendation |
|---|---|
| Main processor | **On the head,** beside the safety processor. The heartbeat, the enables and the EEG loop then never cross the cable |
| Storage | **Must move with the main processor,** so it also belongs on the head. This differs from the decision of 2026-12-26 and **needs the principal** (§2.2). It adds about 1 g |
| Off-head unit | USB-C input, 22 F store, 24 V converter, fan, both radios with a small processor, and three hardware monitors. No stimulation output, no enable, no unencrypted user data |
| Cable | 14 contacts and a shield: 24 V, one encrypted data link, one USB pair, and a "USB is present" tone that needs no software |
| Cable pulled or cut through | Outputs off in hardware and latched, in under about 1 ms on the first path, plus the discharge of each output (§4.4) |
| Energy left on the head after a cut | Tens of millijoules (calculated), against 80 J in the store, which stays off the head |
| Head unit mass | **About 95 g nominal** with its share of the cable (§6), against 110 g assumed in [weight-report.md](../checks/weight/weight-report.md) |
| Encryption rule, `CLAUDE.md` §23 | Treat the cable as a transport. The design meets the stricter reading, except for four hardware lines that carry no data (§5) |
| Review faults N1 to N7 | N5 and N7 closed on paper; N1, N2, N3 and N6 have circuits here but no proven values; **N4 stays open** (§9) |

**Faults that do not end in a stop:** listed in §4.6. The main ones are one lost conductor of a doubled pair, and a fault on the USB data pair. Neither leaves an output that the safety processor cannot cut.

## 2. What goes where

### 2.1 Main processor: head or off-head

| Criterion | On the head (recommended) | Off the head |
|---|---|---|
| Heartbeat, 66 bytes every 200 ms | Board trace, as designed | Crosses the cable. Needs four differential pairs, or a relay that must never be able to invent a heartbeat |
| 1.5 s watchdog and "main has stopped" signal | Both local. A reset stops the outputs at once | A cable data fault takes up to 1.5 s to stop, unless "running" also has its own pair |
| `SAFE_EN[n]`, which HUB-REQ-C05 gives to the hub's main processor | Unchanged | Eight wires, or a new processor on the head that drives them, which reopens HUB-REQ-C05 |
| EEG closed loop | Local. Two chips give 54 bytes every 2 ms, 216 kbit/s | Also possible: about 0.05 ms at 10 Mbit/s (calculated). **Latency does not decide this** |
| Seizure stop, under 200 ms | Local | Depends on the cable twice, there and back |
| Memory bus | Short. The STM32N657 boots from outside memory (its datasheet lists a boot ROM and external interfaces, and no program flash), and its eMMC is on a wide clocked bus | Short, if the eMMC goes with it |
| Firmware | The port that `OI-FWHUB-55` already owes | That port, plus a second real-time program on the head: EEG, seven boards, stimulation, goggles, audio |
| What crosses in the clear if the cable is only a trace | Nothing that was not already encrypted by the app | EEG, heart data and protocols, which are user health data |
| Heat | Core supply up to 1.05 A at about 0.8 V, 0.85 W in the worst case. Chip total unknown (`OI-PWR-14`) | Leaves the head. A smaller processor stays |
| Mass | Parts and board area about 3 g (calculated), less about 1 g for the processor it saves | About 2 g lighter |
| Noise near the EEG | Processor and its converter stay on the head, outside the shield as today | Better: they leave. The head processor and the link stay |
| Cable conductors | 14 | About 14 to 20 |
| Data lost, power present | The head can still stop itself in order | The head has lost its commander |

**Recommend the head.** The only gains from moving it are about 2 g, under 1 W and some noise. The price is a safety link, eight enables and user health data on a cable that people pull. That trades safety for mass, which the principal has ruled out.

### 2.2 Storage has to follow the main processor

An eMMC bus needs ten or more fast lines and cannot run down a 1 m cable (inference). The three ways to resolve this:

| Option | What it means | Judgement |
|---|---|---|
| **S1. Processor and storage on the head** | The storage part of the 2026-12-26 decision changes. The chip is 11.5 × 13 × 1 mm, about 0.3 g | **Recommended.** User data stays in the helmet if the cable unit is lost, swapped or lent |
| S2. Processor on the head with a small boot memory; eMMC off the head | The off-head processor serves encrypted blocks over the cable | Obeys the decision to the letter. A cable pull during a write loses more. The rollback counter lives in the eMMC and is needed before the head can start, so start-up would depend on the cable |
| S3. Both off the head | §2.1, right-hand column | Obeys the decision to the letter. Weakest for safety and privacy |

### 2.3 Everything else

| Block | Place | Why |
|---|---|---|
| Safety processor, permit gates, stop latch, `VAULT_FEED_EN` and its switch | Head | Decided |
| Seven controller boards, tiles, EEG converters and wiring node | Head | Next to what they serve. µV signals must not cross a cable |
| Stimulation sources (pads, ear clip), goggle limits, nasal drivers | Head | Each enable must break the source's supply. A source off the head would send a live output down the cable, past the last switch |
| Contact check front end | Head | Reads the same electrodes |
| Audio codec, headphone and bone drivers | Head | Driver parts weigh about 0.1 g. Moving them adds eight or more conductors, so the head would get heavier |
| Coil drivers for the field cancellation | Head | Six more conductors carrying changing current past the entry. If `OI-BIBEMF-05` drops active cancellation, this saves about 4.5 g of drivers and their board area, besides the coils |
| **24 V converter** | Off-head | Keeps its coil away from the fluxgates and its loss at the fan, the reasons recorded in `OI-HUB-C19`. It also lets the cable run at 24 V always, whatever the charger gives |
| 22 F store and its charger | Off-head | 80 J at 2.7 V (calculated; the store voltage is not in any document, `OI-PWRSRC-11`). **No path from the store to the head exists except the 24 V cable contacts** |
| USB-C input, PD controller, inrush switch | Off-head | Decided |
| Radios and antennas | Off-head | Zero RF at the scalp. Antennas go at the end of the unit away from the head cable |
| Fan and its control | Off-head | The converter and store are there. Fan speed returns over the link for the record |
| Status LEDs, run control, rear toggle, key-enrolment button | Head | `OI-FWHUB-42` puts the run control on the helmet. Buttons off the head would be commands on the cable |

**On a cut cable,** the 22 F store can feed nothing on the head. The off-head unit sees its head load vanish and turns the 24 V contacts off, so a cut end is not left live. Its passive bleed then empties the store.

### 2.4 What else could leave the head safely

| Item | Saves on the head | Condition |
|---|---|---|
| Stimulation isolators and their supply | About 4 g and 750 mm² (calculated) | Put the patient isolation barrier in the off-head unit instead: one isolated 24 V converter and an isolated link. **Only if `OI-PWRSRC-10` is answered that way** by Regulatory and EE. Barrier space is reserved off-head |
| Vibration amplifier and its port | Under 1 g, plus a port | The pad is not on the helmet. It must then have an enable the safety processor controls, if `OI-HLIM-15` asks for one, so keep it on the head until that closes |
| Accessory connectors | Up to 3 g | Fixed leads for the ear cups and goggles in place of sockets, if service allows |
| The USB data pair | Under 1 g and two contacts | All data would go through the off-head processor. Recovery DFU would then depend on it, so not recommended |

## 3. Power

```
charger or power bank --USB-C--> PD controller --> reverse-blocking switch --+--> 24 V boost --> output switch --> cable --> head eFuse
                                                                             +--> charger <--> 22 F store
head eFuse --+--> VAULT switch (VAULT_FEED_EN) --> seven boards --> tiles
             +--> AUX 5 V converter --> AUX switch (version 2) --> five output switches
             +--> diode --> small hold-up capacitor --> logic converters: 3.3 V, 1.8 V, core, and a separate 3.3 V regulator for the safety rail
```

| Rail | Value | Note |
|---|---|---|
| Cable feed | 24 V, any contract | 5 V at 50 W would be 10 A, so the charger voltage must not go up the cable |
| Head input current | 2.1 A at 50 W; 3.1 A at 74 W; 4.2 A at 100 W | Upper bounds: they give the head the whole USB power (calculated) |
| Vault feed | About 35 W, 1.46 A, unchanged | 20 tiles: 1.75 W each if all are lit. 34 tiles: 1.03 W each. The limit on lit tiles is heat, not supply: 5 at once at 25 °C and 2 at 30 °C, with 2.5 °C of margin ([thermal.md](../checks/thermal/thermal.md), calculated) |
| Logic for tiles | 34 in standby 68 mA; eight active and 26 in standby 252 mA; all active 850 mA | At 2 and 25 mA each. Boards and connectors are sized for 34, not 20 |
| AUX 5 V | New, fixed value | Feeds goggles, nasal light and the stimulation sources. Each source makes its own higher voltage after its switch |
| `V_LINK` | 3.3 V from the off-head unit | Feeds only the cable side of the head's isolators. 3.3 V, so that a 5 V charger is enough |

- **All-34 option:** nothing on the cable changes, because the vault limit is in watts. The app and the governor still refuse a protocol that does not fit.
- **The converter must start and run from a poor 5 V source.** The LM5122 starts at 4.5 V (datasheet), which leaves little margin after a long charger cable. Check on the bench.
- **The off-head output switch has a current limit set by the live contract.** If the charger's power falls, the feed sags, and the head stops in hardware instead of running on a guess. The 22 F store covers short peaks.
- **PD contract gate:** the PD controller's "contract valid" pin gates the `USB_OK` tone, **not** the 24 V. Without a contract the permits stay off, but the head still has power for EEG, data transfer and recovery DFU from a plain computer port. That moves the refusal of USB-A cables from Class B software to hardware (review N9), although the PD controller runs its maker's firmware.

## 4. The cable

### 4.1 Conductors

One connector pattern for both tiers and both uses. Contacts lie in a ring in this order, so each 24 V contact has only 24 V or a return beside it, and the tone pair sits between two returns.

| Contact | Net | Function | Size |
|---|---|---|---|
| 1 | `PGND_CABLE` | 24 V return | AWG 24 |
| 2 | `V24_CABLE` | 24 V feed | AWG 24 |
| 3 | `V24_CABLE` | 24 V feed | AWG 24 |
| 4 | `PGND_CABLE` | 24 V return | AWG 24 |
| 5, 6 | `USB_OK+`, `USB_OK-` | Tone: "USB power is present" | AWG 28 pair |
| 7 | `LINK_RTN` | Return for the cable side of the isolators | AWG 28 |
| 8 | `V_LINK` | 3.3 V for the same | AWG 28 |
| 9, 10 | `LNK_UP+`, `LNK_UP-` | Data, off-head to head | AWG 28 pair |
| 11, 12 | `LNK_DN+`, `LNK_DN-` | Data, head to off-head | AWG 28 pair |
| 13, 14 | `USB_DP_C`, `USB_DM_C` | USB 2.0 from the inlet to the main processor | AWG 28 pair, 90 Ω |
| Shell | `CABLE_SHLD` | Overall shield | Braid or foil |

- **No enable, permit, heartbeat, EEG or stimulation net crosses.**
- **Head presence needs no contact.** The off-head unit measures the current on `V_LINK`. Outside its window means unplugged, so 24 V stays off.
- **`USB_OK` is a tone, not a level.** A stuck, open or shorted line has no edges, and the head reads "no edges" as a stop. The gate that makes it is hardware only: `VBUS` present, cable present on the CC lines, contract valid, and unit not too hot.

### 4.2 Voltage drop, both directions together

Copper at 20 °C: 84.2 mΩ/m for AWG 24 and 53.0 mΩ/m for AWG 22 (standard tables), two in parallel each way, and 20 mΩ for each contact (assumed).

| Length | Wire | T1, 50 W, 2.1 A | T1 with one feed wire lost | T2, 74 W, 3.1 A | T2, 100 W, 4.2 A |
|---|---|---|---|---|---|
| 0.8 m, belt | AWG 24 | 0.22 V, 0.5 W | 0.34 V | 0.33 V, 1.0 W | 0.45 V, 1.9 W |
| 1.0 m | AWG 24 | 0.26 V, 0.5 W | 0.39 V | 0.38 V, 1.2 W | 0.52 V, 2.2 W |
| 1.5 m, desk | AWG 24 | 0.35 V, 0.7 W | 0.52 V | 0.51 V, 1.6 W | 0.69 V, 2.9 W |
| 1.5 m, desk | AWG 22 | 0.25 V, 0.5 W | 0.37 V | 0.37 V, 1.1 W | 0.50 V, 2.1 W |

**AWG 24 is enough for T1 at either length, under 2.2 % of 24 V.** Use AWG 22 in the T2 cable. Heating of the bundle must be measured.

### 4.3 Parts

| Function | Candidate | Key figures | Read? |
|---|---|---|---|
| Data link, head end | [ISO1452](https://www.ti.com/lit/gpn/iso1452), TI | Full duplex, 50 Mbit/s, 5 kV RMS isolation, receiver settles HIGH when the line is open, shorted or idle; 3 to 5.5 V on the cable side; 10.3 × 10.3 mm | Datasheet |
| Tone receiver, head end | [ISO1450](https://www.ti.com/lit/gpn/iso1450), TI | Same family, half duplex | Datasheet |
| Data link and tone, off-head end | [THVD1452](https://www.ti.com/lit/gpn/thvd1452), TI | Full duplex, 50 Mbit/s, 3 to 5.5 V. Bus pins stand ±18 V at most, **so a short to 24 V can destroy it** | Datasheet |
| Quieter alternative for the link | [SN65MLVD203B](https://www.ti.com/lit/gpn/sn65mlvd203b), TI | Multipoint LVDS, lower swing; not isolated, so it needs a separate isolator | Datasheet opened, front page only |
| USB pair, head end | [ISOUSB211](https://www.ti.com/lit/gpn/isousb211), TI | USB 2.0 at all three speeds, isolated; certified to IEC 60601-1 according to its maker; 10.3 × 7.5 mm | Datasheet |
| USB pair, off-head end | [TUSB211A](https://www.ti.com/lit/gpn/tusb211a), TI | Signal conditioner, for cables to 5 m | Datasheet |
| Tone detector | [SN74LVC1G123](https://www.ti.com/lit/gpn/sn74lvc1g123), TI | Retriggerable one-shot | Datasheet |
| Head eFuse | [TPS2663](https://www.ti.com/lit/gpn/tps2663), TI | 4.5 to 60 V, 0.6 to 6 A, 31 mΩ | Datasheet |
| Off-head processor and Bluetooth | [STM32WBA55](https://www.st.com/resource/en/datasheet/stm32wba55cg.pdf), ST | Bluetooth LE Audio, own flash, AES, random numbers, 7 × 7 mm | Datasheet |
| Wi-Fi | [CC3301](https://www.ti.com/lit/gpn/cc3301), TI | Wi-Fi 6; SDIO **or SPI**, so the processor above can drive it | Datasheet. Driver support not checked |
| Head connector | ODU MEDI-SNAP, 14 contacts, break-away version | 4 A for one contact, 5,000 matings | **Search extract only.** The maker's site could not be opened |
| Head connector | Fischer Freedom LP360 | Mates at any angle | **Search extract only.** Seven contacts, so too few |

**Data rate:** 10 Mbit/s carries everything the radios need. The link stays far slower than its parts allow, with slow edges, because it ends beside the EEG. The USB pair can run at full speed, 12 Mbit/s, if high speed disturbs the EEG: half an hour of raw EEG is at most about 49 MB, about a minute (calculated).

### 4.4 Connectors, snagging and time

| Item | Desk | Belt |
|---|---|---|
| Length | 1.5 m (assumed) | 0.8 m (assumed); nape to waist, seated or standing |
| Off-head end | Straight latched plug | Same plug, leaving downwards |
| Strain relief | Clip on clothing 0.3 m below the nape; anchor on the desk edge or chair, so that a pull on the table end does not reach the neck | Clip at the collar; slack held in a loop |
| Snag | The plug at the head releases on a straight pull | Same. The clip must let go before the cable tightens round anything |
| Charger lead | Any PD charger lead, plugged into the unit | Short lead to a power bank in the same pouch |

- **The break-away is at the head,** at the lower rear edge. The part left on the head is short, and has no store behind it.
- **The release force must be above the pull of the hanging cable** (0.3 m weighs about 0.2 N) **and below what hurts the neck.** No source gives the upper figure. Safety sets it.
- **Not a USB-C connector.** Otherwise someone will plug a charger into the helmet.
- **The connector must be keyed, touch-safe on the cable half, and have a shield contact.** Some plastic families have no metal shell (inference), which would need a fifteenth contact.
- **First to mate, last to break:** returns. **Last to mate, first to break:** `V_LINK`, so that 24 V is off before the power contacts part.

| Stop | Path | Time |
|---|---|---|
| Cable cut or pulled at the head | Tone stops → one-shot runs out → stop latch → permits fall | One-shot 0.3 ms with a 10 kHz tone and three missed periods (assumed). Gates: nanoseconds. Switches: 2 to 3 µs |
| Same, second path | The feed falls through the supervisor's trip point → `PWR_BAD` | At most 50 ms if the head's bus capacitance is 568 µF or less and the load is at least 1 W; 9 ms at 100 µF (calculated, 24 V to a 20 V trip point, assumed) |
| USB-C unplugged at the far end | Hardware monitors stop the tone, then as above | Fall of `VBUS` and CC filter: **missing** (`OI-PWRSRC-11`) |
| Same, second path | The 24 V output is timed off after a short save period | Save period: missing |
| Link silent, all else well | Main processor ends the session in order | **Recommend 1.5 s,** the heartbeat rule's figure. No document sets one for this link |
| Main processor resets | `MAIN_STOPPED`, on the head board | At once, unchanged |
| Main processor hangs | Heartbeat watchdog | 1.5 s, then under 50 ms. Unchanged |
| Safety processor hangs | Its own watchdog | 1 s nominal, provisional (`OI-SWCI-49`). Unchanged |

**No document limits the time from unplugging to outputs off. Recommend the existing "under 50 ms" for the whole chain, head and far end.** Safety decides (G2-2).

**Hold-up on the head:** the logic converters run from a small capacitor behind a diode, so the eMMC can close its write. About 170 µF gives 2 W for 20 ms (calculated, 23 to 8 V). It cannot feed any output, because the vault and AUX feeds branch off before the diode.

### 4.5 Shield and filters at the head

- **Order at the entry:** connector, shield clamp all round, surge parts, common-mode chokes, then the isolators and eFuse. All sit in a small closed compartment outside the shielded shell.
- **Everything the cable brings must be filtered there:** radio energy picked up along the cable, the converter's ripple and the charger's noise. This is the place of shielding Layer 5, which has no topology yet.
- **Do not tie the cable shield to the shell until the DRL question is settled** (electrical.md §4.6). If the shell is driven by the DRL amplifier, a metre of shield on it would load the amplifier and act as an antenna into the EEG reference.
- **Tie the shield to ground at one end only, and through a capacitor at the other.** Tied at both ends it would carry feed current and hide an open return.
- **Feed and return are twisted together or coaxial.** Light pulses make the feed current pulse inside the EEG band, now along a metre of cable. Test it with the fluxgates and EEG running (`EMF-1`).
- The chokes contain ferrite. Keep them away from the fluxgates and the EEG net (`REQ-NET-12`).

### 4.6 Fault table

"Stop" means that the permits fall in hardware and the latch holds them off.

| Fault | Open | Shorted to a neighbour or to its partner |
|---|---|---|
| One `V24_CABLE` wire | **Runs on.** The other wire carries all the current. Off-head measures each wire and refuses the next session | To the return: feed collapses, stop |
| Both `V24_CABLE` | Stop, by the falling feed | – |
| One `PGND_CABLE` wire | **Runs on,** as above | Contact 4 to `USB_OK+`: a stop, or the tone still gets through and still tells the truth. Contact 1 to USB: data lost |
| Both `PGND_CABLE` | Stop. The isolators leave the head current no other way back, so its ground is not dragged by the signals | – |
| `USB_OK+` or `USB_OK-` | Stop: the receiver settles to a fixed level | To each other: stop. To a return: as above |
| `LINK_RTN` or `V_LINK` | Isolators lose supply; tone lost. Stop, and off-head cuts 24 V | Same |
| `LNK_UP` or `LNK_DN`, any wire | Link silent. Orderly stop at 1.5 s, by Class B | Same |
| `USB_DP_C` or `USB_DM_C` | **No stop.** Same as a computer that was unplugged | Same |
| `CABLE_SHLD` | **No stop.** More noise; the EEG check may see it | To 24 V: the current limit trips, stop |

| Event | Result |
|---|---|
| Cable cut through | Stop. If the blades join wires first, any joined pair above also stops or is harmless |
| Half-cut, wires failing one after another | Runs on at most until the tone, a supply or both wires of a pair fail. Then stops. The latch holds the first stop, so a loose contact cannot chatter |
| Unplugged at the head | Stop. `V_LINK` parts first and off-head removes 24 V |
| Unplugged at the off-head end | Same as cut |
| USB-C pulled, everything else well | Stop by the tone. The timed 24 V cut follows |
| USB-C pulled, tone gate stuck "present" | The link message, Class B, and the timed 24 V cut stop it. **Late:** the time is the save period |
| Power without data | Tone alive, link silent: orderly stop at 1.5 s |
| Data without power | Stop, by the falling feed. The isolators keep live data from feeding the unpowered head |
| 24 V touching a signal wire (needs a crushed cable, not adjacent contacts) | The cable side of an isolator fails. Tone lost: stop. The head's logic is behind the barrier |
| Tone pair touching a data pair | Data edges could imitate the tone. The detector must accept only the tone's own frequency. **A simple one-shot does not.** Open for the schematic |
| Off-head converter fails high | The eFuse opens. Rated to 60 V |
| Off-head processor hangs or is altered | It cannot make the tone, raise a permit or reach the safety processor. Link silent or records refused: orderly stop |
| One-shot stuck "present" | Falling feed still acts on a cut. **Test at each plug-in:** off-head drops the tone on request, and `STOPPED` must rise while `PWR_FAIL#` still says "good" |

**What does not end in a safe stop:** one wire of a doubled pair (found by the current check, at the next start), the USB pair, and the shield. The first does not raise any output. The others are not in a stop path.

## 5. The encryption rule, `CLAUDE.md` §23

The rule covers "every upload to, and every download from, the headset or the control hub ... on every transport".

| | Reading A: internal | Reading B: a transport |
|---|---|---|
| Argument | Head and off-head units are one device in two boxes. The cable is a long board trace. USB-C ends at the off-head unit | The text names the headset **and** the control hub. This cable joins them, is outside both boxes, and can be tapped, swapped or fitted to another unit |
| What follows | Only the link from the app to the device is encrypted | Data on this cable is encrypted too |
| Weak point | Once a radio removes its own encryption off the head, a protocol or a recording crosses in the clear | Needs keys in both units and a pairing step |

**This design meets reading B:**

1. **App to head, end to end.** The app's secure channel (`OI-SIMFW-71`) ends in the main processor on the head. The off-head unit passes records it cannot read. This covers Bluetooth, Wi-Fi and USB alike. **It is not built,** so no app path is conformant until it is.
2. **Head to off-head.** All other traffic on the data pairs, such as radio control, contract, fan speed and off-head updates, travels in a second encrypted and authenticated channel between the two processors. Bluetooth link keys cross here if the Bluetooth host runs on the head, so this layer is needed even with layer 1. Written in Rust in `common/npps-core` (`CLAUDE.md` §22).
3. **No clear fallback.** If the second channel does not start, the radios stay unavailable and no session may start from them.
4. **Keys are held by the two units only,** never by NeurOne. How a replacement unit is paired is open. A physical action at the head is recommended.
5. **Recovery DFU** keeps its recorded exception and its four conditions. It uses the USB pair straight to the head, as today. **The exception does not cover the off-head processor,** which is updated only through the encrypted channel, with a signed image.
6. **App stop and panic** stay possible without app pairing (`REQ-FWHUB-81` (c)). They cross inside layer 2.

**Not encrypted: 24 V, `V_LINK`, their returns and the `USB_OK` tone.** They carry one fact, that power is present. Encrypting the tone would put software in a hardware stop. **The principal should confirm that this is not an "upload or download".**

**Off-head stores nothing about a person.** No session data, name or protocol is kept there, encrypted or not, beyond records in transit.

**For the principal:** choose A or B. **Recommend B.** The cost is one key exchange and one software layer. Choosing A later would lower a protection, so the choice should be recorded now.

## 6. Mass and heat

### 6.1 Head unit

Volumes from package sizes and one density for each kind of part (assumed: 1.9 g/cm³ for chips, 5 for coils). Board 1.0 mm thick at 1.9 g/cm³ with copper.

| Item | Mass, g | Note |
|---|---|---|
| Head board, bare | 11 | 5,900 mm², §7.1. A 1.6 mm board would be 18 g |
| Parts on it | 26 | Largest: accessory connectors 5.1, coil drivers 4.5, isolators and isolated supply 3.8 |
| of which main processor, eMMC, their supplies | 2 | |
| of which filters and chokes at the entry | 1.6 | |
| of which cable isolators | 1.4 | |
| Shield lid over the entry and converters | 5 | 0.3 mm aluminium over about 60 cm² (assumed) |
| Cover | 15 | 1.2 mm plastic, about 107 cm² |
| Connector half on the head | 8 | Assumed. No maker's mass was read |
| Plug half on the cable | 8 | Same |
| Strain relief and screws | 5 | Assumed |
| Cable carried by the head | 17 | 0.3 m to the clothing clip, at 58 g/m |
| **Total** | **About 95** | Likely 75 to 130 (inference). The weight report assumed 110, within 60 to 190 |

The cable's 58 g/m is 15 of copper, 21 of jacket, 8 of insulation and 15 of braid (calculated for a 6.5 mm cable). A foil shield and a 5.5 mm jacket would bring it near 45, at some cost to shielding and wear.

**Ways to go lower, in order of gain:**

| Change | Saves, g | Cost |
|---|---|---|
| Make the cover part of the shell's own rear edge | 5 to 10 | Mechanical design |
| Drop active cancellation (`OI-BIBEMF-05`, the principal) | About 6 here, and the coils | A shielding decision, not a mass decision |
| Barrier off the head (§2.4) | About 5 | `OI-PWRSRC-10` |
| Foil shield, thinner jacket | 4 | Shielding and life test |
| Fixed leads in place of accessory sockets | Up to 3 | Service |
| A smaller STM32N657 package | Under 1 | `OI-FWHUB-56`: some cannot use the eMMC |

**Not offered:** thinner feed wires below AWG 24, one feed pair in place of two, or leaving out the isolators. Each would weaken a fault case in §4.6.

### 6.2 Off-head unit

| Item | Mass, g |
|---|---|
| Board, 1.6 mm, and parts | 18 |
| Store, one 12.5 × 40 mm cell | About 7 (assumed density) |
| Fan | 10 (assumed) |
| Housing, 110 × 70 × 28 mm, 2 mm walls | 62 |
| Heat plate, belt clip, connectors | 35 (assumed) |
| **Total** | **About 130** |

A power bank in the same pouch is extra, and usually heavier than the unit.

**Surface temperature.** Still air, no fan, 10 W/m²K (assumed), whole surface at one temperature:

| Heat inside | Desk, half the base covered | Belt, one large face covered |
|---|---|---|
| 1.5 W, standard session | +7 °C | +8 °C |
| 3.5 W | +16 °C | +20 °C |
| 5 W | +23 °C | +28 °C |

- At T1 peak the unit makes about 3.5 to 5 W: 5 % of 50 W in the converter, and 1 to 2 W for the rest (estimate).
- **Against the body in a 35 °C room, T1 peak does not work without the fan.** 3.5 W would give about 55 °C.
- **Design for the belt case:** a stand-off clip with a 5 mm air gap, an insulated inner face, vents on the outer and upper edges that clothing cannot cover, and the heat plate facing out.
- **Treat the body side as a contact surface.** IEC 60601-1 was not opened. Until Regulatory gives its figure, **recommend 42 °C, the scalp limit, as the design limit**.
- **Two steps when hot:** the off-head processor asks the head for a lower power level (which never reshapes a running protocol: the session ends in order if it does not fit). Then a hardware comparator stops the tone. **This second step matters:** today the safety processor's hub sensor watches the converter and the store, and both have left the head.
- **Power bank:** never enclose it with the unit without its own air space. Its surface is not under our control, and the instructions must say so.

### 6.3 Head heat

The converter's loss of about 1.8 W and the fan's and radios' power leave the head. The entry parts add about 0.15 W at 2.1 A (31 mΩ eFuse, calculated). What remains is the main processor, two converters, the stimulation, audio and coil drivers. **No total can be given:** `OI-PWR-14` and `OI-HUB-C11` are open. The board has no fan now, so its heat must go into the cover and must not warm the shell's rear tiles.

## 7. Boards after the split

### 7.1 List

Areas include 0.25 mm all round each part, both sides used, and 50 % fill, as in [board-envelopes.md](board-envelopes.md). Parts without a chosen device use that file's allowances.

| Board | Place | Function | Outline needed | Heat |
|---|---|---|---|---|
| **Head board** | Rear of the shell, outside the shield | Main and safety processors, eMMC, cable entry, feeds, permit gates, stop latch, stimulation, audio, nasal, goggle limits, coil drivers | 5,900 mm², for example 95 × 62 mm; as two boards with a flex joint, 48 × 62 each, to follow the curve | Total missing |
| **Off-head board** | Desk or belt unit | USB-C, PD, store charger, 24 V converter, radios, fan control, monitors, link | 2,150 mm², for example 62 × 35 mm. The T2 converter and the isolation barrier need more | 3.5 to 5 W at T1 peak |
| Wiring node | Inside the shell, rear | Tails, two I2C switches, 24 V spread | 60 × 20 mm, unchanged | Unchanged |
| EEG board | Same place | Two converters, DRL, net connector | 60 × 20 mm, unchanged | Unchanged |
| Controllers ×7 | Shell | 34 sockets | Boards must be drawn again for the 34-socket layout | Unchanged |
| Tile boards, blanks, goggle, nasal, ear clip, plugs, tester | – | – | Unchanged | Unchanged |
| Cable, two lengths | – | §4 | – | 0.5 to 0.7 W at T1 peak |

**The head board is not small.** It loses the power input, the 24 V converter, radios and fan, but gains the cable entry and the safety parts that the old 100 × 64 mm hub had no room for. T2 parts need about 500 mm² more. **The weight and the rear space should be planned on this figure, not on "a small safety board".**

**Between the head board and the node** the 68 conductors of [safety-circuits.md](safety-circuits.md) §11 remain. With one shell they can be a flex cable that nobody opens, not a blind connector. They pass the shield through one filtered opening. The latch loop's two wires stay reserved (§8).

### 7.2 Nets that cross

| Boundary | Nets |
|---|---|
| Off-head to head | The 14 in §4.1 and the shield. Nothing else |
| Head board to node and EEG board | The 68 of safety-circuits.md §11, unchanged |
| No longer on the head | `VBUS`, `CC1`, `CC2`, `PD_INT#`, `PD_I2C`, `VBUS_SENSE`, `CABLE_LOST`, `FAN_*`, store and radio nets |
| Same name, new source | `PWR_BAD` and `PWR_FAIL#`: now made on the head from the 24 V feed. The trip point no longer depends on the charger's contract |
| New on the head | `USB_OK`, a third input to the stop latch in place of `CABLE_LOST` |

## 8. Safety-processor pins

**The split adds no pin and moves none.** Everything the safety processor owns stays beside it. `USB_OK` goes to the hardware latch, and the processor sees it as `STOPPED` HIGH with `PWR_FAIL#` HIGH.

| Signal | Pin, version 1 | Pin, version 2 | Change with the split |
|---|---|---|---|
| Ten enables | PA0, PB0 to PB8 | Same | None |
| `PBM_CRANIAL_RB`, `VAULT_FEED_EN` | PC0, PC1 | Same | None. **The decision of 2026-09-25 is kept in both** |
| `VAULT_FEED_RB` | PC14 | PA1 * | None |
| Link to the main processor | PD5, PD6, PD8, PD9 | Same | None: still a board trace |
| `OT_OK[0..7]` | PB9, PB13, PB14, PC3, PC9 to PC12 | Same | None. Seven used for 34 sockets |
| `PWR_FAIL#` | PD1 | Same | Source is the 24 V feed on the head |
| `STOPPED` | PD3 | Same | Also shows loss of the tone |
| `STOP_ARM` | PA15 | PA3 * | None |
| `GOG_OK_L`, `GOG_OK_R`, `NAS_TEMP_OK` | PD0, PD2, PA8 | Same | None |
| `LATCH_DRV`, `LATCH_OK` | PB15, PC13 | Same | The four latches are gone. **Keep both** for a "frame fitted" loop until Safety rules on `OI-TSHELL2-02` |
| `IMP_EXC`, `IMP_CONN`, `IMP_CAL` | PC6, PF0, PF1 | Same | None |
| Contact inputs | PA4 to PA7, PC4, PC5 | Same | None |
| `NTC_HUB` | PB12 | Same | Watches the head board. The off-head unit has its own hardware trip (§6.2) |
| Five old cranial temperature inputs | PA1 to PA3, PB10, PB11 | Retired | Only after circuit 1 is accepted (`OI-FMEA-06`) |
| `AUX_FEED_EN`, `AUX_FEED_RB` | – | PA15, PA2 * | None |
| `OUT_PAD`, `OUT_CLIP`, `OUT_GOG_L`, `OUT_GOG_R`, `OUT_NAS` | – | PA9 to PA12, PD4 | None |
| `RPEAK_IN`, `KEY_ENROLL`, `SAFETY_FAULT_LED`, debug | PC7, PC2, PC8, PA13, PA14 | Same | None |
| **Added to the base map** | **19** | **26** | |
| **Free** | **6:** PA9 to PA12, PD4, PC15 | **4:** PB10, PB11, PC14, PC15 | If "frame fitted" is not needed, two more |

\* Freed by retiring the old temperature inputs. PA1 to PA3 are used twice in nets.csv, once for each version. This table separates them. The T2 shortfall in safety-circuits.md §10 is unchanged.

## 9. The review's faults N1 to N12 under this split

| # | Answer here | State |
|---|---|---|
| N1 Senses must read two voltages | AUX is now a fixed 5 V. Each sense gets a 1:1 divider and a comparator that trips at 1.0 V. The real feed reads 2.5 V, the test level about 1.4 V, off reads 0 V (calculated). The processor pin sees only the comparator | Circuit proposed. **Version 2 only.** Tolerances and Safety's view owed |
| N2 Test supply too weak | 330 Ω and a diode from 3.3 V, in place of 33 kΩ, connected only while `AUX_FEED_EN` is LOW. Five switches at 150 µA drop 0.25 V. A dead short takes at most 10 mA (calculated). The rail then sits near 2.75 V, against minimums of 1 V for TPS22918 and 2.5 V for TPS2553, so the margin is thin. Each source's own converter must stay off below about 4 V, or it pulls the test level down | Proposed. **Whether 3 V and 10 mA behind an output is harmless is Safety's to judge:** it could light a red LED faintly |
| N3 Normal stop reads as a stuck switch | Every switched output gets an active discharge: under the sense level within 10 ms, two reads after 25 ms, feed cut inside 50 ms. Example: 47 µF at 5 V needs 230 Ω or less; 100 µF at 24 V needs 40 Ω or less (calculated) | Method closed. The split of the 50 ms is assumed. **The boards' and tiles' capacitance must be bounded** |
| N4 Thin ground-diode margins | The cable avoids the problem: isolated signals. The **tails** keep it | **Open.** Bench test as the review asks. One shell allows fixed tails, so a second `DGND` conductor (15 in all) is worth asking again |
| N5 Over-voltage cut does not latch | A flip-flop with its own small supply taken **before** the eFuse. Over-voltage on the safety rail sets it, and it holds the eFuse off until 24 V is removed. The store has no other path to the head. A separate regulator from 5 V feeds the safety rail, so one shorted part puts at most 5 V on it, not 24 V | Closed on paper. The clamp must still hold 4.0 V, and must take the hold-up capacitor's energy |
| N6 No detector in the contact check | A two-way analog switch such as [SN74LVC1G3157](https://www.ti.com/lit/gpn/sn74lvc1g3157), driven by `IMP_EXC`, turns the 1 kHz square wave into a steady voltage equal to its height. The firmware's formula then holds. Phase shift at a poor contact lowers the reading, which refuses it | Circuit proposed. Settling time, tolerance and a simulation owed |
| N7 Neighbours of `OT_OK[n]` | Series resistor in its driver; `SYNC` held HIGH in the steps that expect LOW; permit pull-down stronger than the `ALERT#` pull-up | Closed on paper, as the review proposed |
| N8 Eye-open sensor light | Not touched by the split | Stays with Safety |
| N9 Who refuses a cable without PD | The PD controller's "contract valid" pin gates the tone, so no permit can rise without a contract | Hardware path proposed; the controller runs the maker's firmware |
| N10 No self-test order for version 1 | Below | Proposed |
| N11 Decoder and supply for the contact switches | Supply: the head's 5 V rail, ahead of the AUX switch. Decoder: not drawn | Half open |
| N12 Latch stuck at "run" | Tone test and `STOPPED` at each plug-in find it | Hidden until then. Stated in §4.6 |

**Self-test order, version 1:** (1) At power-up every enable is withdrawn, `STOPPED` HIGH, and the cranial and vault read-backs LOW. (2) Off-head sends the tone. Arm the latch; `STOPPED` falls. Drop the tone on request; `STOPPED` must rise. Arm again. (3) Goggles raised: both seat lines LOW. Lowered: both HIGH. (4) Nasal, latch or frame, and contact-check tests. (5) The five over-temperature steps of safety-circuits.md §2. (6) Permits LOW, every `SAFE_EN[n]` LOW: pulse the vault feed, and its read-back must follow. Version 1 cannot see its five other outputs, which stays a stated gap.

### What stays for Safety

1. The whole partition, and the removal of the converter and store from the safety processor's own temperature sensor (§6.2).
2. The time limit from unplugging to off, and the save period.
3. Whether a silent link must stop a session, and whether 1.5 s in Class B is enough.
4. N1, N2 and N4; version 1 or 2; the trip points.
5. What replaces the latch interlock in one shell (`OI-TSHELL2-02`).
6. The break-away force, and the hazard of a cable round the neck. No risk row was found for a head cable.
7. An immediate stop of tDCS without its ramp, now also on a cable snag (`OI-FMEA-15`). A break-away makes this event more likely.

## 10. What changes elsewhere

| Topic | Effect of the split |
|---|---|
| Charger modes | None for the user. Any PD charger works and the app reports "power level: reduced". The contract reaches the main processor over the link. If no fresh contract arrives, the governor refuses PBM, as today |
| Charger policy | Unchanged. USB-C is on the off-head unit |
| Autonomous, with a power bank | Works with every radio off. Needs the run control on the head and a stored protocol, neither built (`OI-FWHUB-42`). The desk or belt unit must be present: it is the only power path |
| Connected | Bluetooth and Wi-Fi end off-head and USB passes through. All data ends on the head |
| Firmware update | Head: as planned. Off-head processor: new, a second signed image with its own rollback floor, sent over the encrypted channel |
| Recovery DFU | Unchanged, over the USB pair to the head. Power and USB must work with a dead off-head processor, so the PD controller must run by itself. TPS26750 loads its settings from an EEPROM (datasheet) |
| Ageing of the store (`OI-HUB-C24`) | Easier: the off-head processor can read the store's own sensor, a Class B path that did not exist |
| Hub placement (`OI-HTOOL-01`) | The working assumption "at the occipital arch" no longer holds. The base station idea in `NP-PWRSRC-001` §8 was rejected for the hub because the hub was inside the assembly. The off-head unit is not, but **mains stays out of it** |
| Module tester | Unchanged |
| Bench | Needs a cable break-out box, a pull test and fault insertion on each of the 14 lines |

**Reserved for T2**

| Item | Reserve |
|---|---|
| 100 W input | Receptacle, copper and PD part for 5 A at 20 V. Converter place for 74 W, 100 W at most |
| Cable | Same connector; AWG 22 feed. At 100 W one contact would carry 4.2 A if its partner opened, above the 4 A seen in the search extract. **T2 needs a check of the contact or a third pair** |
| Laser tiles | `PBM_1170_PERMIT` from the head board to the node, with its own switched 24 V supply for laser boards. Never on the cranial permit (`REQ-UPG-01`) |
| TMS | A port on the **head** board for `TMS_PERMIT` and `TMS_PULSE_PRE`, because the permit may not leave through the off-head unit. TMS power stays on its own enclosure. If `OI-PWRTH-07` ends with a passive applicator at 48 V, this cable cannot feed it |
| Cervical stimulator, 21-channel cap | Head board and EEG board, places only |
| Isolation barrier | Clear strip across the off-head board (`OI-PWRSRC-10`) |

## 11. Decisions needed

| # | Decision | Who | Recommendation |
|---|---|---|---|
| 1 | Main processor on the head, **and storage with it,** against the 2026-12-26 wording | The principal, after Safety | Yes, option S1. It adds about 1 g for the storage |
| 2 | Is the cable a transport under §23? | The principal | Yes, reading B. Confirm that power and the tone carry no data |
| 3 | The partition and the cable faults | Safety | Review §4.6 and §9 together |
| 4 | Time from unplugging to off | Safety | Under 50 ms, the existing figure |
| 5 | Patient isolation barrier: head or off-head | Regulatory and EE (`OI-PWRSRC-10`) | Settle before layout. Off-head is lighter |
| 6 | Surface limit on the belt, and belt use at T1 peak | Regulatory and Safety | 42 °C until answered |
| 7 | Two cable lengths, 0.8 and 1.5 m | The principal | Yes, same connectors |

## 12. Edits other files will need

None was made here.

| File | Edit |
|---|---|
| [electrical.md](electrical.md) | §0.2 owners, §3 boss count wording, §5, §8, §18, §20.3, §24 |
| [safety-circuits.md](safety-circuits.md) | §3 (`CABLE_LOST` becomes `USB_OK`; trip point), §4 (AUX 5 V, test supply), §5 (detector), §9.1 (latch), §13 |
| [nets.csv](nets.csv) | Mark the moved rows; separate the pins of versions 1 and 2 |
| [board-envelopes.md](board-envelopes.md) and its script | Hub becomes two boards; seven controllers for 34 sockets |
| [weight-report.md](../checks/weight/weight-report.md) | Head end of the cable: 95 g itemised here |
| [electronic-candidates.md](../parts/electronic-candidates.md) | The parts of §4.3 not yet listed |
| [decisions-needed.md](decisions-needed.md), [PROGRAM_PLAN.md](../PROGRAM_PLAN.md) | §11 above; the storage wording |
| [scope.md](../test/scope.md) and the bench matrix | Cable tests |
| Controlled documents, after acceptance | `NP-HW-HUB-001`, `NP-TOOL-HUB-001` §2, `NP-FW-HUB-001` §2.5 (a new path), `NP-PWRSRC-001` §8, `NP-ART-001`, `NP-FMEA-001` and the risk file (cable rows), `CLAUDE.md` §4.1 and §4.5 (the principal) |

## 13. Values assumed here, for the register

| Value | Used for |
|---|---|
| Cable lengths 0.8 and 1.5 m; clip at 0.3 m | §4.4, §6 |
| 20 mΩ for each contact; AWG 24 and 22 | §4.2 |
| Tone 10 kHz, three missed periods | §4.4. The frequency must not disturb the EEG or its 1.024 MHz clock |
| Feed trip point 20 V; 1 W minimum load | §4.4 |
| Link silence limit 1.5 s | §4.4 |
| 10, 25 and 50 ms for discharge, reads and cut; 330 Ω test supply; 1.0 V sense level | §9 |
| Part densities, connector, lid, cover, fan and clip masses | §6 |
| 10 W/m²K; 3.5 to 5 W off-head loss; unit 110 × 70 × 28 mm | §6.2 |
| 50 % fill, 0.25 mm spacing, part allowances | §7.1 |

## 14. What was read

- **Opened:** the files named in the text; datasheets of ISO1450/1452, THVD1452, ISOUSB211, TUSB211A, SN74LVC1G123, TPS2663, LM5122, TPS22918, TPS2553, TPS26750, CC3301, STM32WBA55 and STM32N657, for the figures quoted only.
- **Not opened:** the connector makers' sites (outside this session's network rules), IEC 60601-1, the USB-C and USB 2.0 standards, and the STM32N657 boot manual.
- **Not verified:** that the ST Bluetooth part can serve as a radio for a host on the head; that USB high speed passes the whole chain of two cables, conditioner and isolator.
