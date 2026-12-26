# F: Accessories and T2-only hardware, review notes

**Read-only extraction for the board and CAD sessions. Not a controlled document and not a design.** Every source was read at commit `b24d0dc0c`, not in the working checkout. The controlled documents win over this file.

**How to read it.** Sections F1 to F9 are one accessory each, with headings 1 to 6. Group headings 7 (contradictions), 8 (open items with status) and 9 (missing) follow. "(inference)" and "(computed)" mark what no document states. "not specified" means no source was found. A `§` with no document name refers to the accessory's own specification, named under its title. Costs are left out on purpose.

**Tier rule.** A T1 unit never enables a T2 modality, whatever is attached (`REQ-UPG-01`, CLAUDE.md §1). All stimulation enable lines belong to the safety MCU (CLAUDE.md §4.2).

**Main processor.** CLAUDE.md §4.1 names the STM32N657. Several accessory documents still reason from the retired RT1062.

## Can design start?

| § | Accessory | Tier | Schematic | Layout | CAD | Needed first |
|---|---|---|---|---|---|---|
| F1 | A11 audio cup | T1 | No | No | No | Driver and bone element (`OI-AUDIOHW-04`, `-15`), hub output stage (`-14`), cup geometry (`-05`) |
| F2 | A12 intranasal probe | T1 | Partly: block diagram and signal list | No | Partly: concept only | Mucosal exposure ceiling (`OI-NASAL-02`, BLOCKING), emitters (`-06`), dock values (`-09`) |
| F3 | A13 auricular VNS/HRV clip | T1, plus T2 EEG reference | No | No | No | Pad area (`OI-VNSCLIP-02`), PPG parts (`-05`), geometry (`-03`), connector (`-06`) |
| F4 | A18 tES pads and leads | T1 | No | No | No | A specification (`OI-ART-11`) and a connection point (`OI-MMSOCK-11`) |
| F5 | A14 cervical VNS | T2 | No | No | No | Drive topology (`OI-CVNSHW-02`), R-peak source (`-03`), geometry (`-06`) |
| F6 | A15 TMS coil | T2 | No, blocked | No, blocked | No, blocked | `OI-PWR-02` and `OI-PWRTH-01`, both BLOCKING |
| F7 | A16 21-channel tACS/HD-tDCS driver | T2 | No | No | No | Electrode limits (`OI-TCAP-01`), compliance voltage (`OI-TACSDRV-02`), siting (`-01`) |
| F8 | A17 T-cap | T2 | Partly: channel order and conductor rating are fixed | No | No | Electrode limits (`OI-TCAP-01`), mechanics and connector (`-05`) |
| F9 | A19 to A27 | mixed | A26 insert only | No | A27 boss only | A specification for each |

The per-accessory "6. Readiness" tables give the detail, including the small pieces that can start.

# F1. Audio cup assembly (A11) — T1, Home Standard and up

Source: `docs/np_hw_audio_001.md` (NP-HW-AUDIO-001 Rev 32, 2026-12-15, DRAFT, requirements-grade). `§` and `REQ-`/`OI-` citations below are to that document unless another is named. Configurations: §2.1. The cups take no tile socket, carry no module UID in `np_module_map`, and never enter the socket map (§1, §2).

## F1.1 Parts

| Item | Function | Qty | Part number | Size / package | Status | Citation |
|---|---|---|---|---|---|---|
| A11.1 planar magnetic driver | Over-ear air-conduction audio | 1 per side | none named | **Not fixed.** The 40 mm figure was retired 2026-11-15; the driver may be larger. Off-the-shelf preferred if it meets the specs | Class locked; part open (`OI-AUDIOHW-04`, awaits the principal) | §2, §8.2.7 I, `REQ-AUDIO-02` |
| A11.2 bone-conduction element | Vibration at the mastoid, on a silicone isolator | 1 per side | none named | not specified | Piezo bound for now; electromagnetic / balanced-armature class evaluated in parallel | `REQ-AUDIO-03`, `OI-AUDIOHW-15` |
| A11.3 cup body + foam ear pad | Holds driver and in-cup microphone; pad is a consumable and must be the dominant acoustic leak | 1 per side | none | No geometry of any kind | Open (`OI-AUDIOHW-05`) | §2, `REQ-AUDIO-16` |
| A11.4 mesh frame | Silver-coated nylon mesh, snap-in, replaced by the user without tools, sold as a pair | 1 per side | none | Aperture, open area, coating weight: not specified | Material decided; geometry open | `REQ-AUDIO-05`, §6.3 |
| A11.5 bayonet mount | Joins cup to arm; aluminium, replacing a plastic detent that flattens at 500–1,000 cycles; rated for device lifetime | 1 per side | none | Interface geometry, torque, cycle rating: not specified | Material decided; geometry open (`OI-AUDIOHW-05`) | `REQ-AUDIO-06` |
| In-cup microphone | Front (ear-side) volume; measures the pad seal; measurement only, no anti-noise | 1 per cup | none named | not specified | Presence decided 2026-09-24; analogue or PDM, sensitivity and position open (`OI-AUDIOHW-09`) | `REQ-AUDIO-14` |
| Cleaning brush | Mesh cleaning, ships in the box | 1 (count not stated; inference) | none | not specified | Decided | `REQ-AUDIO-08` |

What limits the driver size now that 40 mm is retired (§8.2.7 I): mass on the head (SEL-P11, `OI-AUDIOHW-05`); stray magnetic field beside the temporal EEG sites (SEL-P09, SEL-P10); the cup envelope (ear, the lattice's ear-adjacent region, arm mount, front volume for the seal measurement); and the cup's own functions. An off-the-shelf headphone cup is not assumed to provide the microphone, user-replaceable mesh, replaceable foam seal or bayonet. Whether a planar driver can be bought as a component at all was not established (§8.2.7 H).

Evidence gathered, **not a selection** (§8.2.7): complete planar headphones run about 91–96 dB/mW at 20–40 Ω. At 94 dB/mW and 25 Ω, 85 dB needs about 0.13 mW and 2 mA, so cable current is a small concern. RadioEar B-81 (an audiometric bone vibrator, a lead only, §8.2.7 H): 12.5 Ω at 1 kHz, 20 g, 16 × 31.7 × 18.2 mm (the drawing also shows 37.7 mm, unresolved), static force 5.4 N.

## F1.2 Electrical interface to the hub or shell

| Item | Value | Citation |
|---|---|---|
| Hub slot / module type | `NP_HUB_SLOT_AUDIO`, `NP_MOD_AUDIO` = `0x08` | §4 |
| Signal source | Hub codec over I²S; both paths from the same codec (`REQ-AUDIO-04`). Firmware assumes SAI1/SAI2 planar and SAI3 bone amplifier | §4, §8.2.1 |
| Cup electronics | **None.** No amplifier, converter, clock or switching stage in the cup; only passive transducers and the microphone line. All amplification, including any piezo high-voltage stage, is in the hub, and high voltage travels on an insulated conductor | `REQ-AUDIO-04a` (2026-11-09) |
| Channels | At least two planar plus one or two bone; the paths drive independently and the bone element has its own conductor(s) | §8.2.4, `REQ-AUDIO-11` |
| Conductors by class | Planar pair per ear; 1–2 bone conductors; microphone signal, bias and return per cup; shield | §8.2.4 Q2 |
| Connector, pinout, cable, strain relief | not specified (`OI-AUDIOHW-07`; blocks A11 tooling) | §9 |
| Voltages, drive current, rails | not specified (`OI-AUDIOHW-14`; bone drive voltage is SEL-B06) | §8.2.2, §9 |
| Microphone supply | Must be unpowered outside the measurement window, so the hub needs a switchable microphone supply (inference) | `REQ-AUDIO-15` |
| Microphone type | Narrowed toward analogue: PDM would put a clock in the MHz range beside the temporal EEG sites | §6.4.6 |
| Detection | not specified. `np_mod_audio_hal_mesh_impedance()` is an unimplemented stub whose value is discarded (`OI-AUDIO-08`) | §6.2 |
| Authentication / cup identity | None specified; the per-unit calibration table needs a cup identity, which is left to `OI-AUDIOHW-07` | `REQ-AUDIO-24` |
| Clocking | Both ears must come from one sample clock (recorded as a consideration, not a requirement) | §8.2.7 E |
| Tier rule | A connector or hub PCB change lands on both tiers or neither | `REQ-UPG-03` |

## F1.3 Circuit blocks needing a board, and which board

- **No board in the cup** (`REQ-AUDIO-04a`). At most a passive interconnect or strain-relief piece (inference).
- **Hub PCB (A9):** codec, planar amplifiers, piezo high-voltage stage and its isolation, microphone preamplifier or ADC input, switchable microphone supply (last item is an inference). Owner item `OI-AUDIOHW-14`, blocks the A9 hub PCB (§9).
- `NP-HW-HUB-001` has **no audio section**: no codec part, channel count, output stage, rail or protection (§8.2.1, §8.2.4 Q4). Two microphone inputs are needed and no spare codec inputs are recorded (§6.4.5).
- The hub output stage must pass peaks 12 dB above rms without clipping, a 97 dB SPL equivalent (computed there as 85 + 12); whether the amplifier and codec can is unverified (`REQ-AUDIO-26`, §8.2.7 G).

## F1.4 Dimensions, materials, cable, mounting, skin contact, cleaning

- Cup geometry, clamping force and assembly mass: not specified (`OI-AUDIOHW-05`).
- Bone element: contact force, isolator durometer and drive level not specified (`REQ-AUDIO-03`). It keeps the mastoid site; the 40 Hz vibrotactile pad moves off the mastoid and its anchor boss is relocated (`OI-ACC-13`, closed 2026-12-08; `OI-TSHELL2-09` in NP-TOOL-SHELL-002).
- Mount: aluminium bayonet, cup to arm (`REQ-AUDIO-06`).
- Skin contact: foam ear pad and silicone isolator are prolonged skin contact; materials and biocompatibility open (`OI-AUDIOHW-06`).
- A fully open-back cup fails: the foam seal must be the dominant leak (`REQ-AUDIO-16`).
- Consumables: foam pad by exposure count, 150 sessions as a placeholder (`OI-ACC-04`); mesh by a condition measurement, not a calendar (`REQ-AUDIO-13`, `OI-ACC-05`).
- Cable length, gauge, jacket: not specified (`OI-AUDIOHW-07`).
- Tolerances: not specified.

## F1.5 Safety limits that constrain the hardware

- **Safety MCU enable: none.** `NP_SAFETY_EN_AUDIO` = 0, correct by design (§5). Adding any current, light or field makes it a Class C change (`REQ-AUDIO-12`).
- **Bone element insulation (SEL-B07, §8.2.2):** dielectric withstand and leakage of the drive voltage across isolator and housing. No value: it depends on the SEL-B06 drive voltage and the applicable patient-leakage limit. A failure puts current into the wearer, which would require a safety-MCU enable line (`REQ-AUDIO-09`, `REQ-AUDIO-12`).
- **Planar ceiling: 85 dB SPL at the ear**, refused, not clamped (`REQ-AUDIO-19`). Commanded ceiling C = 85 − M with M ≥ m1 + m2 + m3, all three open (`REQ-AUDIO-23`). No exposure-duration model (`OI-AUDIOHW-01`).
- **Bone ceiling:** L_F,max(f) = RETVFL_mastoid(f) + (85 − RETSPL_air(f)), dB re 1 µN on an IEC 60318-6 coupler. The rule is decided; **no number exists** (`REQ-AUDIO-21`, `OI-AUDIOHW-13`). Combined ceiling 85 dB HL (`REQ-AUDIO-21`(e)).
- **Per-unit calibration table** measured at an ear simulator, held in the hub's Config/Calibration partition; the planar path refuses output without a valid one (`REQ-AUDIO-22`, `REQ-AUDIO-24`).
- Tones ≤ 1,000 Hz including the beat (`REQ-AUDIO-25`); noise 20 Hz–20 kHz, 12 dB crest (`REQ-AUDIO-26`).
- Whether a hardware output limiter is needed is open (`OI-AUDIOHW-12`).
- Stray field at the EEG sites: no limit set (SEL-P09, SEL-P10); audio is absent from the source table in NP-EMC-CAV-001 (§8.2.2).

## F1.6 Readiness

| Deliverable | Can it start now? | What is needed first |
|---|---|---|
| Hub audio schematic | No | Driver and element selection (`OI-AUDIOHW-04`, `OI-AUDIOHW-15`), codec, rail and channel count (`OI-AUDIOHW-14`), microphone type (`OI-AUDIOHW-09`), connector (`OI-AUDIOHW-07`) |
| Hub audio layout | No | The schematic |
| Cup CAD | No | Driver size, mass budget and mount geometry (`OI-AUDIOHW-05`). A space-claim envelope study is possible (inference) |
| FAI | No | Verdict in §8.1: F1, F2 and F4 fail, F3 not assessable |

Selection work can start: parameters SEL-P01 to SEL-P13 and SEL-B01 to SEL-B12 are listed in §8.2.2, none with values. Bone elements must be measured at 200 and 440 Hz (SEL-B02, SEL-B03, §8.2.7 E); planar candidates need response over 340–540 Hz and left/right matching (§8.2.7).

# F2. Intranasal PBM probe (A12) — T1

Artifact A12: bilateral Y-probe plus a separate single-use hygiene sleeve. Hand-placed, occupies no cranial socket, and is the only applicator that enters a body cavity (NP-HW-NASAL-001 §2). Gate: NP-COORD-001 G2, pre-tooling (NP-HW-NASAL-001 header). Out of scope of that document: protocol authoring, the hub PCB's optical drive electronics (A9), the dock moulding (A8), clinical dosimetry (NP-HW-NASAL-001 §1).

## F2.1 Parts

| Function | Part number | Quantity | Package or size | Status | Citation |
|---|---|---|---|---|---|
| A12.1 Probe tips, 660 nm + 808–830 nm on each | not specified | 2 (one per nostril) | not specified: no tip envelope, no beam geometry | Wavelengths decided; everything else open | NP-HW-NASAL-001 §2 A12.1, REQ-NASAL-04 |
| 660 nm emitter | not specified | not specified per probe | not specified | Open, OI-NASAL-06 | NP-HW-NASAL-001 §2 A12.1, §9 |
| 808–830 nm emitter | not specified | not specified per probe | not specified | Open, OI-NASAL-06 | NP-HW-NASAL-001 §2 A12.1, §9 |
| A12.2 Y-junction body, silicone over-moulded | not specified | 1 (inference: one Y-probe) | OD not specified | Over-mould decided; OD open, OI-NASAL-09 | NP-HW-NASAL-001 §2 A12.2, REQ-NASAL-08 |
| A12.3 Depth-stop rings, silicone over-moulded, wear-resistant, user-selected | not specified | not specified per kit | 15 / 20 / 25 mm; tolerances not specified | Three nominals decided; tolerance and retention open, OI-NASAL-05 | NP-HW-NASAL-001 §2 A12.3, REQ-NASAL-05 |
| A12.4 Photodiode, contact and dose sensing | not specified | one per probe | not specified; no responsivity | Function decided; part open. Single or dual PD open, OI-NASAL-03 | NP-HW-NASAL-001 §2 A12.4, §5.3, REQ-NASAL-06 |
| A12.4 Reference LED | not specified | at probe base; count per probe not specified | not specified | Function decided; part and calibration path open | NP-HW-NASAL-001 §2 A12.4, REQ-NASAL-06 |
| A12.5 Optical-code reader | not specified | not specified | not specified | Method decided; part and code format open | NP-HW-NASAL-001 §2 A12.5, REQ-NASAL-07 |
| A12.5 Pogo pins for resistive sleeve ID | not specified | not specified | not specified | Method decided; pins and resistor values open | NP-HW-NASAL-001 §2 A12.5, REQ-NASAL-07 |
| A12.6 Hygiene sleeve, single-use | not specified | 30-pack | material, fit, barrier property, code format not specified | Separate manufactured consumable: decided. Definition open | NP-HW-NASAL-001 §2 A12.6, REQ-NASAL-01 |
| A12.7 Cable and hub connector | not specified | not specified | not specified | Open, OI-NASAL-07 | NP-HW-NASAL-001 §2 A12.7, §9 |
| Temperature sensor in the probe | none specified | none | not applicable | No NTC exists in the probe; open, OI-NASAL-02 | NP-HW-NASAL-001 §5.2, §9 |
| Hub dock (part of the hub housing, not the probe) | feature of the hub housing mould | 1 cradle, 2 tip receptacles, 1 saddle, 2 insert pads | saddle radius gated; pads Shore 30–40A | BASELINED, probe-contact geometry GATED on OI-NASAL-09 | NP-TOOL-HUB-001 F-01 |

## F2.2 Electrical interface to the hub or shell

- **Connector:** not specified. The probe connects to the hub accessory port; to be decided once across A11, A12, A13 and A14 (NP-HW-NASAL-001 §2 A12.7, OI-NASAL-07). "No accessory-port connector is selected" (accessories-roadmap.md, temporal pad row).
- **Pinout and conductor count:** not specified (NP-HW-NASAL-001 §2 A12.7).
- **Voltage:** not specified (NP-HW-NASAL-001 §8).
- **Current:** not specified. `cur_660` and `cur_808` are uncalibrated 8-bit registers with no mA or mW/cm² scale (NP-HW-NASAL-001 §5.2).
- **Drive channels:** two independently addressable probes, both wavelengths on each; `side` ∈ {bilateral, left, right} (REQ-NASAL-04). This means four separately controllable emitter channels, left/right × 660/808–830 (inference).
- **Drive modulation:** `np_mod_ins_hal_pwm_set(side, cur_660, cur_808, freq, duty)` (NP-HW-NASAL-001 §4). One frequency and one duty are shared by both wavelengths and both sides in a call (inference). HAL entry unimplemented, OI-INS-03 (REQ-NASAL-13).
- **Duty register:** `duty` ≤ `0x32`; protocol `duty_cycle` 1–25 % (REQ-NASAL-11). Register step 0.5 % (firmware test `no_silent_clamp.rs`:359 at b24d0dc0c).
- **PWM frequency range:** not extracted as a number by the accessory document; it passes `freq_code` only (NP-HW-NASAL-001 §4).
- **Presence detection:** the hub polls accessories every 500 ms, `NP_DETECT_ACCESSORY_POLL_MS` (NP-HW-NASAL-001 §4; `np_hub_config.h`:505). The electrical presence signal is not specified. For the VNS clip, a presence signal the wearer cannot produce is asked of the shared connector (NP-HW-VNSCLIP-001 OI-VNSCLIP-06).
- **Contact detection:** `np_mod_ins_hal_pd_contact()` returns a bool; PD threshold not specified; unimplemented (NP-HW-NASAL-001 §4, OI-INS-02 (or -01), REQ-NASAL-13).
- **Authentication:** optical code plus pogo-pin resistive ID. No NFC and no RF anywhere in the applicator (REQ-NASAL-07). `np_mod_ins_hal_auth_check()` returns a bool, so it cannot carry a serial number (NP-HW-NASAL-001 §4, REQ-NASAL-13). It is a type check only: no per-unit identity, consumed state or use counter, so single use is not enforceable (NP-HW-NASAL-001 §6; OI-NASAL-04).
- **Session admission:** both an authentication pass and PD contact confirmation are needed (REQ-NASAL-10).
- **Enable line:** its own safety-MCU enable, `NP_SAFETY_EN_INTRANASAL`, bit 9, not folded into `NP_SAFETY_EN_PBM_CRANIAL`; the hub's check does not substitute for the MCU's refusal (NP-HW-NASAL-001 §4, §5.1; `np_spi_wire_types.h`:149). Physical GPIO, gate device and net: not specified (NP-HW-NASAL-001 §4 gives the bit only).
- **Dose telemetry:** `np_mod_ins_hal_pd_read(side, wl)` returns `uint16_t`, so the PD must be readable per side and per wavelength; units and calibration not specified; unimplemented, OI-INS-05 (NP-HW-NASAL-001 §4, REQ-NASAL-13).
- **Depth-ring telemetry:** none. No sensor reports which ring is fitted and no parameter field carries it (NP-HW-NASAL-001 §2.1).
- **Temperature telemetry:** none (NP-HW-NASAL-001 §5.2).
- **SHDR record:** authentication record holds slot, module type and pass/fail, no session count, same length for pass and fail, failure recorded once per insertion (REQ-NASAL-16).
- **Firmware identity:** slot `NP_HUB_SLOT_INTRANASAL` = 9; type `NP_MOD_INTRANASAL` = `0x03` (NP-HW-NASAL-001 §4; `np_hub_config.h`:114, `np_hub_types.h`:221).
- **Port compatibility:** the hub accessory port the probe uses must stay compatible on every T2 configuration; a change lands on both tiers or neither (NP-REG-UPG-001 REQ-UPG-03).
- **Port EMF filtering:** the accessory port is not in the hub mould's port list although its filtering belongs to shield Layer 5 (NP-TOOL-HUB-001 F-02). Filter parts: not specified.

## F2.3 Circuit blocks needing a board, and which board

No document assigns any of these blocks a schematic. NP-HW-NASAL-001 §1 places the optical drive electronics on the hub PCB (A9, NP-HW-HUB-001). NP-HW-HUB-001 Rev 13 §1 covers the interface to the cranial socket lattice only and never mentions the probe.

| Block | Board named by a document | What is known | Citation |
|---|---|---|---|
| 660 nm and 808–830 nm drivers, left and right | Hub PCB (A9) | Independent per side; duty ≤ 25 %; topology and current not specified | NP-HW-NASAL-001 §1, REQ-NASAL-04, -11 |
| Class C enable gate in the drive path | Hub PCB (inference); owned by the safety MCU | Bit 9; must withhold drive independently of the hub processor | NP-HW-NASAL-001 §5.1 |
| All-off on a partly applied drive command | Hub PCB driver plus SW-02 | Both sides must stop, active state clears, enable request withdrawn, module fault reported | REQ-NASAL-15 |
| Photodiode front end (contact and dose, per side and per wavelength) | not specified (hub or probe) | 16-bit result returned; gain, bandwidth, ADC not specified | NP-HW-NASAL-001 §4, REQ-NASAL-06 |
| Reference LED drive | not specified | At probe base; current and calibration not specified | NP-HW-NASAL-001 §2 A12.4 |
| Resistive ID read through pogo pins | not specified | Values, thresholds not specified | REQ-NASAL-07 |
| Optical code read | not specified | Reader and code format not specified | REQ-NASAL-07 |
| Accessory presence detect | Hub (polled at 500 ms) | Signal not specified | NP-HW-NASAL-001 §4 |
| Emitter and PD carrier inside each probe tip | not specified | No document states whether a rigid or flex board exists in the tip | NP-HW-NASAL-001 §2 A12.1, A12.4 |
| Probe-tip temperature sensing | none | Needed only if OI-NASAL-02 requires a sensor | NP-HW-NASAL-001 §9 |

## F2.4 Dimensions, materials, cable, mounting, skin contact, cleaning

**Probe**
- Insertion-depth stops: 15 / 20 / 25 mm nominal, the only dimensioned family in the artifact; tolerances not given (NP-HW-NASAL-001 §2 A12.3, §8.1 F2).
- The ring is a hard stop: it must prevent insertion beyond nominal depth under any hand force, and must not detach inside the nostril. Neither force is given (REQ-NASAL-02, OI-NASAL-05).
- Tip diameter, length, shape, PD window size and finish: not specified (NP-HW-NASAL-001 §2 A12.1, REQ-NASAL-03).
- Y-junction: silicone over-mould for impact protection (REQ-NASAL-08); OD not specified; no drop, fatigue or cycle requirement (NP-HW-NASAL-001 §7).
- Cable type, length, OD, strain relief: not specified (OI-NASAL-07).

**Materials and contact**
- Rings and Y-junction are silicone; grade not specified. Tip and sleeve material not specified. No material of record, so no biocompatibility basis for tip, ring or sleeve (NP-HW-NASAL-001 §2, §7).
- Contact is nasal mucosa through the sleeve, not intact skin (NP-HW-NASAL-001 §2, §7).
- Sleeve transmittance at both wavelengths, with unit-to-unit tolerance, is a dose parameter to be controlled at incoming inspection; values not specified (REQ-NASAL-14).

**Dock (hub housing, NP-TOOL-HUB-001 F-01)**
- Cradle on the hub housing exterior, two bilateral tip receptacles, central Y-junction saddle. Both tips are identical and either may seat in either receptacle; not keyed (NP-TOOL-HUB-001 F-01).
- Saddle radius is sized to the Y-junction body OD, "not the thinner bilateral leads", so the junction bears its own weight (NP-HW-NASAL-001 §2.2). Value: not specified, OI-NASAL-09.
- Two bonded silicone insert pads, Shore 30–40A, at the tip contact, protecting the PD window and authentication contacts from abrasion (NP-HW-NASAL-001 §2.2; NP-TOOL-HUB-001 F-01).
- Snap-detent ≤ 2 N insertion/extraction force (NP-TOOL-HUB-001 F-01, HUB-MDR-03). The origin of the ≤ 2 N is itself open, OI-HTOOL-10 (NP-TOOL-HUB-001).
- 500-cycle dock/undock durability with no visible wear at the saddle, GATED (NP-TOOL-HUB-001 FAI-HTOOL-01).
- **Four values the probe owes the dock** before the hub mould is cut: Y-junction body OD; probe-tip envelope; location and finish of the PD window; location of the authentication contacts (REQ-NASAL-03).
- Not gated: that the dock exists, its place on the hub exterior, material, pad durometer, bonding process, non-keyed principle (NP-TOOL-HUB-001 F-01).
- The dock ships from day one in every configuration (REQ-NASAL-09).

**Cleaning:** no cleaning or disinfection regime for probe or dock; the dock is a listed cross-contamination route (NP-HW-NASAL-001 §7, OI-NASAL-08). Ingress rating: not specified.

## F2.5 Safety limits that constrain the hardware

| Limit | As written | Status | Citation |
|---|---|---|---|
| Mucosal irradiance ceiling | none exists | Open, BLOCKING, OI-NASAL-02 | NP-HW-NASAL-001 §5.2, §9 |
| Mucosal temperature limit and sensor | none exists; no NTC in the probe | Open, BLOCKING, OI-NASAL-02 | NP-HW-NASAL-001 §5.2, §9 |
| Duty ceiling | 25 % (`INS_DUTY_MAX` = `0x32`); refused, not clamped (`NP_HUB_ERR_INVALID_ARG`), and neither side is written | Interim (OI-HEXTILE-31); inherited from the zone modules, not derived for mucosa | REQ-NASAL-11, NP-HW-NASAL-001 §5.2; `np_cmd_limits.h`:83 |
| Ambient | full dose ≤ +30 °C; derate +30 → +35 °C; block > +35 °C | As stated; source NP-ENV-OPRANGE-001 | REQ-NASAL-12 |
| Enable | Class C enable bit of its own; the safety MCU withholds independently | Decided | NP-HW-NASAL-001 §5.1 |
| Partial drive fault | nothing may be left emitting; both sides stop | Decided | REQ-NASAL-15 |
| Admission | auth pass AND PD contact | Decided | REQ-NASAL-10 |
| RF | no NFC, no RF anywhere in the applicator | Decided | REQ-NASAL-07 |
| Insertion depth | hard stop at nominal 15 / 20 / 25 mm under any hand force | Requirement decided, force open | REQ-NASAL-02 |

- **Scalp figures do not transfer.** NP-HW-NASAL-001 §5.2 says the scalp irradiance limit is not transferable to mucosa by default. Project CLAUDE.md §3 has no intranasal row. Do not size drivers or heat paths to the scalp or 1170 nm numbers.
- **Dose sensing weakness:** one PD plus a reference LED cannot separate window fouling, or a sleeve of the wrong transmittance, from emitter dimming; the cranial tile has PD1 and PD2 (NP-HW-NASAL-001 §5.3, OI-NASAL-03).
- **Hazards named but not scored:** mucosal optical overexposure, mucosal thermal, over-insertion, ring detachment, cross-contamination by reused sleeve and by the dock, dose error through the sleeve, Y-junction fracture, biocompatibility (NP-HW-NASAL-001 §7).

## F2.6 Readiness

| Deliverable | Can it start now | Needed first |
|---|---|---|
| Schematic | **Partly.** Block diagram and signal list only: two sides × two wavelengths, one enable, PD read, reference LED, auth read, presence (REQ-NASAL-04, -06, -07; §4, §5.1) (inference) | Emitters (OI-NASAL-06); exposure ceiling, thermal limit and sensor (OI-NASAL-02); one or two PDs (OI-NASAL-03); sleeve ID scheme (OI-NASAL-04); connector and pinout (OI-NASAL-07); a document that owns the drive circuit (7.3 item 2) |
| Layout | **No** | The schematic; connector; tip envelope; whether a board exists in the tip (NP-HW-NASAL-001 §2, §8) |
| CAD model | **Partly.** Concept only: Y form, three ring depths, non-keyed identical tips, dock principle (NP-HW-NASAL-001 §2; NP-TOOL-HUB-001 F-01) (inference) | The four dock-facing values (OI-NASAL-09); ring retention and tolerances (OI-NASAL-05); emitter size (OI-NASAL-06); cable and strain relief (OI-NASAL-07); materials. The hub housing mould "cannot be cut on this revision" (NP-TOOL-HUB-001 F-01) |

The document's own first-article gate agrees: F1 fails (DRAFT), F2 fails (only the ring family is dimensioned, without tolerances), F3 not assessable, F4 fails (NP-HW-NASAL-001 §8.1).

# F3. Auricular VNS / HRV clip (A13) — T1, and it carries the T2 qEEG reference

Source: `docs/np_hw_vnsclip_001.md` (NP-HW-VNSCLIP-001 Rev 7, 2026-12-15, DRAFT, requirements-grade). `§`, `REQ-` and `OI-` citations are to that document unless another is named. One mechanical part does three jobs: auricular stimulation, PPG heart-rate sensing and EEG reference contact (`REQ-VNSC-01`). It is a different artifact from the cervical accessory A14 (§1).

## F3.1 Parts

| Item | Function | Qty | Part number | Size / package | Status | Citation |
|---|---|---|---|---|---|---|
| A13.1 clip body | Spring clip to the auricle | 1 per ear | none | No geometry, clamping force or ear-size range | Open (`OI-VNSCLIP-03`) | §2, §5.3 |
| A13.2 stimulation contacts | Auricular branch of CN X; carry the pad | not specified | none | Area 0.5 cm², a PROVISIONAL firmware constant, never measured | Target decided; geometry and area open (`OI-VNSCLIP-02`) | §2, §5.2, `REQ-VNSC-02`, `REQ-VNSC-13` |
| A13.3 PPG emitter and detector | HRV, 808–830 nm, in the same clip | not specified | none | not specified | Band decided; parts and optical geometry open (`OI-VNSCLIP-05`) | §2, `REQ-VNSC-05` |
| A13.4 A1/A2 EEG reference tap | Linked-ear reference on the stimulation pads | A1 and A2, one per ear (inference) | none | No conductor pad of its own | Decided, but whether it stays there is open (`OI-VNSCLIP-01`) | §2, §4.3, `REQ-VNSC-06` |
| A13.5 PDMS hydrogel pad | Replaceable contact pad; consumable, 20–40 sessions | 2-pack | none | Formulation, area, adhesion, shelf life: not specified | Material class decided; the rest open (`OI-VNSCLIP-07`) | §2, §6, `REQ-VNSC-09` |
| A13.6 cable and connector | Clip to hub | not specified | none | 6 conductors, zero spares | Conductor count decided; connector open (`OI-VNSCLIP-06`) | §4.2, `REQ-VNSC-12` |

## F3.2 Electrical interface to the hub or shell

| Item | Value | Citation |
|---|---|---|
| Hub slot / module type | Slot 8, `NP_MOD_VNS_HRV` = `0x07` | §4.1 |
| Safety enable | `NP_SAFETY_EN_VNS_HRV`, bit 7 | §4.1 |
| Connector, pinout, cable length, strain relief | not specified, at either end | §4.2, §8 |
| Conductors | 6-pin cable; 2 formerly spare conductors now carry A1/A2. The assignment of the other 4 is not specified. Any added function (temperature, second PPG channel, accelerometer) is a cable change | §4.2, `REQ-VNSC-12` |
| Stimulation current | ≤ 40 mA (`amplitude_ua` ≤ 40000), biphasic charge-balanced | §4.1, `REQ-VNSC-03` |
| Compliance voltage | not specified. (Inference: 40 mA across the permitted 5000 Ω would need 200 V, so the current ceiling and the contact window cannot both be reached by an ordinary output stage; the driver needs a stated compliance limit) | §4.1 gives the two inputs only |
| Pulse width | 16-bit field; default 250 µs; authored range 50–500 µs, assumed (`UC-071`, `OI-VNSCLIP-04`) | §4.1, §8 |
| Frequency | Any positive frequency; no ceiling (`freq_mhz` ≥ 1000 in the command block, i.e. 1 Hz); 0 Hz refused | `REQ-VNSC-03`, §4.1 |
| Detection today | Accessory-port impedance, which reads only through a person | §4.1, `OI-VNSCLIP-06` |
| Detection required | The connector must give the hub a presence signal a wearer cannot produce: loop-back pins, magnet and Hall element, detect switch, or an ID chip in the hub-side plug | `OI-VNSCLIP-06` (Rev 5; `OI-PRIV-84`) |
| Authentication | not specified | — |
| A1/A2 routing | Switched by `np_mod_vns_hal_eeg_ref_route`; a switch in the path is implied (inference) | §4.1 |

## F3.3 Circuit blocks needing a board, and which board

- **Hub PCB (A9, NP-HW-HUB-001):** stimulation and PPG analog front ends are stated to be out of the clip and in the hub (§1). Blocks implied by the interface (inference): biphasic current driver to 40 mA, contact-impedance measurement, A1/A2 reference switch into the EEG front end, PPG LED drive and receiver, presence detect.
- **Safety MCU:** reads clip impedance itself and holds the enable, independently of the hub check (`REQ-VNSC-07`, `REQ-VNSC-08`, §5.1). It therefore needs its own impedance-sensing path (inference).
- **Clip:** no board is specified. The PPG emitter and detector need at least a small carrier or flex (inference).

## F3.4 Dimensions, materials, cable, mounting, skin contact, cleaning

- Dimensions and tolerances: none exist (§8, §8.1 F2).
- Mounting: worn on the auricle, on cartilage, for 5–20 minute sessions; clamping force not specified (§5.3, `OI-VNSCLIP-03`).
- Pad contact area must be the wetted area measured on the pad as manufactured, not the outline, with a tolerance (`REQ-VNSC-13`).
- Skin contact: PDMS hydrogel, repeated prolonged contact, no biocompatibility basis of record (§7, §8, `OI-VNSCLIP-07`).
- Pad replacement trigger is a session count, 20–40, a stated range with no characterised life behind it (§6). It covers the stimulation duty only, not the EEG-reference duty (§4.3).
- Cleaning method: not specified. Cable strain relief: not specified (§7, §8).

## F3.5 Safety limits that constrain the hardware

- **40 µC/cm² per phase**, enforced by the safety MCU against the declared electrode area (`REQ-VNSC-04`). Declared area `NP_VNS_ELECTRODE_AREA_MCM2` = 500 (0.5 cm²), PROVISIONAL (§5.2). It may be revised down freely and up only against a measurement (§5.2).
- **≤ 40 mA**, a stop-gap: 40 µC/cm² × 0.5 cm² ÷ 500 µs. "It is not a sensory, heating or cardiac limit" (`REQ-VNSC-03`; `OI-VNSCLIP-09`). If the measured pad is smaller than 0.5 cm², this figure falls with it (inference).
- **Contact window [500 Ω, 5000 Ω]** before an enable is requested; NaN or infinity is refused; the safety MCU checks independently (`REQ-VNSC-07`, `REQ-VNSC-08`).
- RSA-gated stimulation: opens on inspiration, closes on expiration, **6 s failsafe** (`REQ-VNSC-10`).
- A refused start leaves nothing running; a lost stop is reported, the enable withdrawn, and the stop retried before any new start (`REQ-VNSC-14`).
- PPG optical output at the ear: no ceiling covers this site (§5.3, `OI-VNSCLIP-05`).
- Isolation: not specified in this document.
- Hazard candidates include charge density at the true area, pain or burn between 2 and 40 mA, driver over-delivery, cartilage pressure, partial pad detachment concentrating current, and wrong placement (§7).

## F3.6 Readiness

| Deliverable | Can it start now? | What is needed first |
|---|---|---|
| Hub driver and PPG schematic | Not to completion. Block-level study only (inference) | Measured pad area (`OI-VNSCLIP-02`), current ceiling (`OI-VNSCLIP-09`), pulse-width range (`OI-VNSCLIP-04`), compliance voltage, PPG parts (`OI-VNSCLIP-05`), connector and presence method (`OI-VNSCLIP-06`) |
| Layout | No | The schematic |
| Clip CAD | No | Geometry, clamping force, ear-size range (`OI-VNSCLIP-03`); pad specification (`OI-VNSCLIP-07`); A1/A2 decision (`OI-VNSCLIP-01`), because a separate reference contact needs a seventh conductor |
| FAI | No | §8.1: F1, F2 and F4 fail; F3 not assessable |

# F4. T1 tES stimulation pads and leads (A18) — T1, no specification exists (`OI-ART-11`)

Sources: `docs/np_art_001.md` (NP-ART-001) §2.5 and §6; `docs/np_fw_mmsock_001.md` (NP-FW-MMSOCK-001) P-1 and `OI-MMSOCK-11`; `hardware/profiles/hw-v1.json`; CLAUDE.md §3. These pads carry T1 tDCS and BES/tACS, on conventional pads outside the hex lattice (P-1, accepted 2026-09-23). "It is a shipping T1 part" (NP-ART-001 §2.5).

## F4.1 Parts

| Item | Function | Qty | Part number | Size / package | Status | Citation |
|---|---|---|---|---|---|---|
| Stimulation pad | Delivers tDCS and BES/tACS | At least 2: one pair driven, one anode and one cathode site per command | none | **25 cm²**, PROVISIONAL; shape, thickness, outline not specified | Existence decided; everything else open | `hw-v1.json` `TES_PAD_AREA_CM2`, `TDCS_DRIVEN_PAIRS`; `OI-ART-11` |
| Leads | Pad to device | not specified | none | not specified | Open | `OI-MMSOCK-11` |
| Connector | "no harness or connection point is chosen" | not specified | none | not specified | Open; the hub accessory port is named as a precedent, not a choice | `OI-MMSOCK-11` |
| Conductive interface (sponge, gel, hydrogel) | Skin contact | not specified | none | not specified | Open. MMSOCK line 293 describes the 25 cm² as from "a sponge-pad montage", not as a decision for this part | `OI-ART-11` |

## F4.2 Electrical interface to the hub or shell

| Item | Value | Citation |
|---|---|---|
| Connection point, connector, pinout | not specified | `OI-MMSOCK-11` |
| Hub slots | 17 (BES/tACS) and 18 (tDCS) | `np_hub_config.h` lines 127–128 |
| Safety enables | `NP_SAFETY_EN_BES_TACS` bit 5; `NP_SAFETY_EN_TDCS` bit 6 | `np_spi_wire_types.h` lines 145–146 |
| BES/tACS | 0.5–40 Hz, ≤ 1 mA on T1, charge-balanced biphasic, per-electrode impedance monitoring | CLAUDE.md §3; `modality-stack.md` modality 4 |
| tDCS | 0.1–2 mA DC, 30 s ramp up and down | CLAUDE.md §3; `modality-stack.md` modality 5 |
| Channels | One tDCS channel, one pair at a time | `hw-v1.json` `TDCS_DRIVEN_PAIRS` |
| Sites a protocol may name | The 19 scalp positions of the 10-20 system. Which of them the pads can physically reach is not specified | `hw-v1.json` `TES_SITES`; `pending-decisions.md` line 1334 |
| Compliance voltage, impedance window | not specified in the sources read | — |
| Detection, authentication | not specified | `OI-ART-11` |

## F4.3 Circuit blocks needing a board, and which board

- tDCS source, BES/tACS source, impedance measurement and enable gating belong on the hub PCB (inference: the enables are safety-MCU lines). `NP-HW-HUB-001` does not contain the words tDCS or tACS, so no hardware document owns them.
- Pad and lead: no board known.

## F4.4 Dimensions, materials, cable, mounting, skin contact, cleaning

- Only one figure exists: 25 cm² per pad, provisional (`hw-v1.json`). Until 2026-12-06 shipped tDCS protocols declared 35 cm² for the same pad (`completed-decisions.md` line 963).
- **Area tolerance: the direction needs care, see 7.1 and 7.5.** On the arithmetic, the manufactured and wetted area must never fall **below** the declared 25 cm² (inference).
- Material, retention under the helmet, clearance to the tile lattice, cable, cleaning, biocompatibility: not specified (`OI-ART-11`).
- T1-B tile electrodes cannot substitute: a pod is ≤ 1.02 cm² and the 14 shipped tDCS protocols need 8.0–24.0 cm² (`OI-MMSOCK-01`, closed).

## F4.5 Safety limits that constrain the hardware

- **tDCS: 150 mC/cm² per session**, per electrode (CLAUDE.md §3). On 25 cm² that is 3,750 mC (computed).
- **BES/tACS: 40 µC/cm² per phase** (CLAUDE.md §3). On 25 cm² that is 1,000 µC (computed).
- Both are divided by the declared area, so the pad is safety-relevant geometry (NP-ART-001 §2.5).
- The hub refuses a tDCS area other than its profile's (`REQ-FWHUB-106`, `pending-decisions.md` line 1340). A pad of another area therefore needs a new hardware profile (inference).
- The total across back-to-back tDCS sessions is unbounded: `RISK-TESPAD-01`, unscored, `OI-RISK2-12` (NP-RISK-002 §4.7).

## F4.6 Readiness

| Deliverable | Can it start now? | What is needed first |
|---|---|---|
| Schematic | No | Connection point (`OI-MMSOCK-11`), a hardware owner for the tES sources, compliance voltage |
| Layout | No | The schematic |
| Pad CAD | No | Governing specification with area and one-sided tolerance (`OI-ART-11`), material, retention under the helmet, reachable sites |
| FAI | No | F1 fails, no specification (NP-ART-001 §2.5) |

Writing the pad specification is the step that unblocks the rest, and T1 BES/tDCS release waits on it (`OI-ART-11`).

# F5. Cervical VNS accessory (A14) — T2 only

Source: `docs/np_hw_cvns_001.md` (NP-HW-CVNS-001 Rev 8, 2026-12-15, DRAFT, requirements-grade). `§`, `REQ-` and `OI-` citations are to that document unless another is named. The interlock firmware (`NP-FW-CVNS-001`) is BASELINED and owns its constants (§1). Four requirement rows are predicate-coupled: changing them reopens the 510(k) equivalence argument (§3).

## F5.1 Parts

| Item | Function | Qty | Part number | Size / package | Status | Citation |
|---|---|---|---|---|---|---|
| A14.1 neck module housing | Over-moulded carrier for the electrodes | 1 | none | Shore 30A silicone over-mould; geometry, retention, mass: not specified | Material and process decided; geometry open (`OI-CVNSHW-06`) | §2, `REQ-CVNS-11` |
| A14.2 electrode contacts | Stimulation over the carotid sheath | 2 (`NP_CVNS_ELECTRODE_COUNT`) | none | Material and geometry not specified | Count decided; rest open (`OI-CVNSHW-04`) | §2, `REQ-CVNS-02` |
| A14.3 gel pads | Self-adhesive hydrogel; consumable; reuse allowed while impedance passes | 5-pack | none | 2 cm² declared, PROVISIONAL, never measured | Formulation, adhesion, shelf life open (`OI-CVNSHW-07`) | §2, §5.3, §6 |
| A14.4 cable | Neck module to hub | 1 | none | 4 conductors, shielded; length and gauge not specified | Count and shield decided; pin assignment open (`OI-CVNSHW-01`) | §2, §4.2 |
| A14.5 connector | Hub accessory port | 1 | none | not specified | Open (`OI-CVNSHW-08`) | §2, §8 |
| A14.6 current source and sense | In the hub, not the accessory | — | none | — | Topology open (`OI-CVNSHW-02`) | §2, `REQ-CVNS-01` |

## F5.2 Electrical interface to the hub or shell

| Item | Value | Citation |
|---|---|---|
| Hub slot / module type | Slot 10, `NP_MOD_CVNS` = `0x0A`, detected on the accessory port (method not stated here) | §4.1 |
| Safety enable | `NP_SAFETY_EN_CVNS`, bit 10, requested only after impedance, then cardiac baseline, then MCU grant | §4.1 |
| Enable-line count | One or two, undecided; it follows from the drive topology | §4.3, `OI-CVNSHW-02`, `OI-CVNS-09` |
| Connector / pinout | not specified. The four conductors must carry two drives, a return and per-electrode 1 kHz impedance sense, plus the shield. Changing the count is regulatory-visible | §4.2, `OI-CVNSHW-01` |
| Waveform | Biphasic charge-balanced, cathodic-first, 100 µs inter-phase gap | `REQ-CVNS-03` |
| Current / frequency / pulse width | ≤ 2 mA; 1–25 Hz; 200–1000 µs | `REQ-CVNS-04` |
| Ramps | Up 10 s, down 5 s | `REQ-CVNS-10` |
| Session length | No hardware bound; the signed protocol sets it (60–120 s retired 2026-11-11) | `REQ-CVNS-04` |
| Compliance voltage | not specified. (Inference: 2 mA into 5.0 kΩ per electrode needs at least 10 V, or 20 V if two electrodes are in series) | from `REQ-CVNS-04`, `REQ-CVNS-06` |
| R-peak path | Main processor PPG → Pan-Tompkins → 5 ms pulse on the MCU's R-peak input | §4.1 |
| Side reporting | The hub must report which side of the neck each electrode is on (`CVNS_PAD_STATUS`) | §6, `OI-CVNSHW-01` |
| Authentication | None for the pad (§6); none stated for the accessory | §6 |

## F5.3 Circuit blocks needing a board, and which board

- **Neck module: no electronics.** It is a passive applicator, and moving electronics into it changes the safety architecture (`REQ-CVNS-01`).
- **Hub PCB (A9):** biphasic current source, hardware charge balancing, inter-phase timing, impedance measurement at 1 kHz AC per electrode, side selector or a second source (`REQ-CVNS-01`, `REQ-CVNS-03`, `REQ-CVNS-06`, §4.3).
- **Safety MCU:** enable GPIO (one or two), its own current-sense ADC channel, its own impedance measurement for cross-validation, R-peak input (§2, §4.1, `REQ-CVNS-03`).
- Failure modes differ by topology: with one source, a side-select fault mis-routes current while the enable is still legitimately asserted; two sources mean two enables and a second Class C line (§4.3).

## F5.4 Dimensions, materials, cable, mounting, skin contact, cleaning

- Placement: over the carotid sheath, **2 cm inferior to the angle of the jaw** (`REQ-CVNS-07`).
- Geometry, retention, mass, neck-size range: not specified (`OI-CVNSHW-06`). Tolerances: not specified.
- Materials: Shore 30A silicone over-mould (`REQ-CVNS-11`); electrode material not specified (§8).
- Wetted contact area must be the **pad's**, measured as manufactured, with a tolerance (`REQ-CVNS-13`).
- Skin contact: hydrogel on the neck, repeat application included in the biocompatibility basis (`OI-CVNSHW-07`).
- Cable: no strain relief or breakaway specified; entrapment at the neck is a listed hazard (§7).
- Cleaning: not specified.

## F5.5 Safety limits that constrain the hardware

- **40 µC/cm² per phase** on the declared area `NP_CVNS_ELECTRODE_AREA_MCM2` = 2000 (2 cm²), PROVISIONAL. Revisable down freely, up only against a measurement (`REQ-CVNS-05`, §4.1, `REQ-CVNS-13`). At the parameter maxima the density is 1 µC/cm² (§6).
- **Charge balance hardware-enforced to ±1 µC**, independently monitored by the safety MCU through a current-sense ADC (`REQ-CVNS-03`). (Inference: one phase at the maxima is 2 µC, so ±1 µC is a loose tolerance; worth confirming what it is measured over.)
- **Contact impedance ≤ 5.0 kΩ at 1 kHz AC, per electrode**, before enable (`REQ-CVNS-06`). A 5 cm superior misplacement must read > 5 kΩ (`REQ-CVNS-07`).
- **Single-electrode removal detected within 500 ms** (`REQ-CVNS-08`).
- **Cardiac interlock:** heart-rate change > 15 BPM within 5 s, ending at ≥ 40 BPM → **detected ≤ 18 s from onset** → enable GPIO low **< 100 ms from detection**; then 30 s lockout, app confirmation and repeat impedance (`REQ-CVNS-09`). Never quote the 100 ms without the 18 s. The owner may make it more sensitive (14 or 13 BPM, PROVISIONAL), never less (`REQ-CVNS-14`). **Polarity: the built safety MCU enable lines are active-LOW, so LOW means enabled, the opposite of this wording. Do not draw this line from the wording alone (corrected 2026-12-26, check.md #14).**
- Hub and MCU impedance readings are cross-checked; divergence beyond `NP_CVNS_IMPEDANCE_CROSSVAL_KOHM` faults the session (§4.1).
- **The interlock's heartbeat comes from another accessory**, the auricular clip's PPG (A13). Every cervical session therefore needs A13 worn. Absent PPG fails safe; degraded PPG is unanalysed (§5.2, `OI-CVNSHW-03`).
- T2 only: withheld on a T1 unit (`REQ-UPG-01`, `docs/np_reg_upg_001.md`).

## F5.6 Readiness

| Deliverable | Can it start now? | What is needed first |
|---|---|---|
| Hub driver schematic | No | Drive topology and enable count (`OI-CVNSHW-02`, `OI-CVNS-09`; it blocks PCB layout at G1), conductor assignment (`OI-CVNSHW-01`), pad area (`OI-CVNSHW-04`) |
| Layout | No | The schematic |
| Neck module CAD | No | Geometry, retention, neck range (`OI-CVNSHW-06`), pad (`OI-CVNSHW-07`), connector (`OI-CVNSHW-08`), and whether it carries its own cardiac sensing (`OI-CVNSHW-03`) |
| FAI | No | §8.1: F1 and F2 fail, F3 not assessable, F4 unblocked |

Of the electrical parameters in this group, this accessory's are the most complete (inference), so a topology study can start.

# F6. TMS focal figure-8 coil applicator (A15) — T2 only, blocked

Source: `docs/np_hw_tms_001.md` (NP-HW-TMS-001 Rev 3, 2026-12-15, DRAFT, "requirements-grade, and gated"). `§`, `REQ-` and `OI-TMS-` citations are to that document unless another is named. Two items are BLOCKING: `OI-PWR-02` (is the field therapeutic at all?) and `OI-PWRTH-01` (the coil has no thermal path). The document sets no mechanical value on purpose (`REQ-TMS-10`): "writing them now would be writing them twice" (Status field).

## F6.1 Parts

All electrical figures are design-study grade, on a coil geometry the study chose and ME did not (`REQ-TMS-09`, `OI-PWRTH-09`).

| Item | Function | Qty | Part number | Size / package | Status | Citation |
|---|---|---|---|---|---|---|
| A15.1 coil winding | Figure-8, 2 wings in series | 1 | none | Wing mean radius 25 mm; 10 turns per wing; 6 × 1.5 mm (9 mm²) copper strip; L = 18.2 µH, R_ac = 11.7 mΩ, Q = 69 | Provisional | §2, `REQ-TMS-02` |
| A15.2 housing, potting, body | Applicator body | 1 | none | not specified. 200 g is a calculation input, "not a mass budget" | Open | §2, `REQ-TMS-11` |
| A15.3 thermal path | Remove 33 W from the winding | — | none | None exists | BLOCKING (`OI-PWRTH-01`) | §2, §5.1 |
| A15.4 energy store | Pulse capacitor bank | 1 bank | none | 28 µF at 1,600 V, about 36 J | Provisional; location undecided (`OI-PWRTH-07`) | §2, `REQ-TMS-03`, §6.3 |
| A15.5 pulse driver and charger | Biphasic with bank recovery | 1 | none | 169 W average recharge at 10 Hz | Provisional; location undecided (`OI-PWRTH-07`) | §2, `REQ-TMS-05` |
| A15.6 positioning and retention | Hold the coil over the window | — | none | not specified | Open (`OI-TMS-05`) | §2 |
| A15.7 cable | Kilovolt pulse energy or low-voltage supply | — | none | not specified | Open (`OI-TMS-06`) | §2 |

## F6.2 Electrical interface to the hub or shell

| Item | Value | Citation |
|---|---|---|
| Safety enable | `NP_SAFETY_EN_TMS`, bit 11 | §4 |
| Cancellation gate | Helmholtz cancellation off **5 ms before** each pulse, **50 ms hold** after | §4; CLAUDE.md §4.2 |
| Effect of the gate | 55 ms per pulse: cancellation is off for 55 % of a 10 Hz train, continuously above 18.2 Hz, and for the whole of every iTBS burst | §4.1, `OI-PWRTH-05` |
| Supply | 176 W sustained during a train, in one 240 W EPR contract; monophasic (423 W recharge, 430 W device draw) exceeds every USB-C PD class | §4, `REQ-TMS-05`, `REQ-TMS-07` |
| Pulse | T = 142 µs biphasic ring; I_peak = 1,989 A; dB/dt = 22.1 kT/s | `REQ-TMS-04` |
| Field sensitivity | 0.251 mT per ampere of coil current at the wing centre (corrected 2026-09-25) | `REQ-TMS-02` |
| Connector | not specified. **Not** the shared accessory-port connector | `OI-TMS-06` |
| Hub slot, detection, authentication | not specified in this document | — |

## F6.3 Circuit blocks needing a board, and which board

- **Pulse driver, charger and 1,600 V bank:** a board of its own (inference). Whether it sits in the applicator or off it is `OI-PWRTH-07`; `NP-PWR-THERM-001` §11 places the inlet "on the TMS driver where the bank and the 33 W already are" (quoted in §2). It decides the mass, thermal problem, cable class and hazard set (`REQ-TMS-01`).
- **Power inlet:** 240 W EPR (§4).
- **Hub / safety MCU:** the enable line and the cancellation gate timing (§4).
- Bleed-down, service interlock, creepage and clearance, switch single-fault analysis and cable insulation coordination are all absent and must be specified before any high-voltage schematic (§6.3, `OI-TMS-04`).

## F6.4 Dimensions, materials, cable, mounting, skin contact, cleaning

- Mechanical envelope, mass, retention: deliberately not specified (`REQ-TMS-10`, §8). Only the winding dimensions in heading 1 exist.
- The shell needs a **non-conductive CFRP window** at the coil site (artifact A6). It also rules out a metallic heat spreader (`REQ-TMS-08`). Window size and position: not specified here.
- Mass is coupled: a lighter coil loads the fit system less but allows fewer pulses (`REQ-TMS-11`, `OI-TMS-01`). The fit system was not characterised for a load at this site.
- Wing radius is the largest lever: depth falloff, L, ring period and energy all follow it (`REQ-TMS-09`).
- Skin contact and cleaning: not specified. Tolerances: not specified.

## F6.5 Safety limits that constrain the hardware

- **Field:** 0.1–0.5 T adjustment range, design point 0.5 T (`REQ-TMS-06`).
- **42 °C applied-part limit.** Adiabatic headroom 1,700 J from 25 °C on an assumed 200 g, giving **516 pulses**; a 3,000-pulse rTMS protocol needs 9,888 J (5.8×) and a 600-pulse iTBS block 1,978 J (1.2×) (§5.1; `NP-PWR-THERM-001` §8.4).
- **Field adequacy:** at 0.5 T the coil reaches 17 % of a clinical figure-8's maximum cortical field and is 4.1× short of 120 % RMT. Closing that by field alone needs 2.06 T, 613 J, 2,886 W (§5.1; `NP-PWR-THERM-001` §7).
- **Patient-facing dose limits: none exist** (dose, train, interval, contraindication). The CLAUDE.md §4.2 row is "Coil protection" only. The thermal pulse count must not be presented as the clinical control (§6.2, `OI-TMS-03`).
- **Acoustic:** no output figure, exposure limit or hearing protection for the coil click (§6.1, `OI-TMS-02`).
- **High voltage:** no safety case for 28 µF at 1,600 V on the head (§6.3, `OI-TMS-04`).
- **Tier:** never enabled on a T1 unit (`REQ-UPG-01`, `docs/np_reg_upg_001.md`).

## F6.6 Readiness

| Deliverable | Can it start now? | What is needed first |
|---|---|---|
| Driver schematic | No | `OI-PWR-02` (the two candidate supplies differ by 17×), then `OI-PWRTH-07` (bank location) and `OI-TMS-04` (high-voltage safety case) |
| Layout | No | The schematic |
| Coil and applicator CAD | No | `OI-PWR-02`, `OI-PWRTH-01`, then `OI-PWRTH-09` (ME envelope) with `OI-TMS-01` |
| Shell window CAD | Only as a keep-out reservation (inference) | Coil envelope (`OI-PWRTH-09`) and `OI-TMS-05` |
| FAI | No | §8.1: F1, F2 and F4 fail, F3 not assessable |

Do not design this one. §8.1 says `OI-PWR-02` "asks whether the part should exist in this form".

# F7. 21-channel clinical tACS / HD-tDCS driver stage (A16) — T2 only

Source: `docs/np_hw_tacsdrv_001.md` (NP-HW-TACSDRV-001 Rev 7, 2026-12-15, DRAFT, requirements-grade; no silicon named on purpose). `§`, `REQ-` and `OI-` citations are to that document unless another is named. One stage serves clinical tACS and sLORETA HD-tDCS; there is no separate HD-tDCS hardware (§3.1).

## F7.1 Parts

| Item | Function | Qty | Part number | Size / package | Status | Citation |
|---|---|---|---|---|---|---|
| A16.1 current sources | One per cap electrode, none shared | 21 | none | not specified | Count decided; silicon open (`OI-TCAP-03`) | §2 |
| A16.2 sense paths | Commanded-versus-delivered cross-check, not the interlock input | 21 (one per channel) | none | not specified | No architecture; accuracy waits on `OI-FMEA-09` | §2, `REQ-TACSD-08` |
| A16.3 compliance supply | Headroom over electrode impedance | not specified | none | not specified | Open (`OI-TACSDRV-02`) | §2, §3.2 |
| A16.4 cap-side termination | Connector to the T2 cap | 1 (inference) | none | not specified | Open (`OI-TCAP-05`) | §2 |
| A16.5 board | Carries the stage | 1 | none | not specified | Own T2-only board at the PAN is RECOMMENDED, not decided (`OI-TACSDRV-01`) | §2, §4.1.1 |

## F7.2 Electrical interface to the hub or shell

| Item | Value | Citation |
|---|---|---|
| Per-channel rating | **4 mA continuous, concurrent on all 21 channels** (84 mA aggregate) | `REQ-TACSD-02`, §4.1.1(f) |
| Clinical tACS | ≤ 4 mA peak, 0.5–100 Hz, charge-balanced biphasic; sinusoidal, square or triangular; up to 21 independent | §3.1 |
| HD-tDCS | ≤ 2 mA DC, 30 s ramp; ≤ 5 electrodes (4×1 ring) or 10 (bilateral) | §3.1 |
| Independence | Arbitrary waveform per channel; a single shared generator must be shown to meet the protocol set | `REQ-TACSD-03` |
| Compliance voltage | not specified. Worked figures only: 4 mA × 5 kΩ = 20 V; 4 mA × 10 kΩ (the cap abort threshold at 1 kHz) = **40 V**, so the 24 V rail cannot be assumed to be enough | §3.2, §4.1.1(d) |
| Channel map | Identity, electrode *i* to channel *i* | §4.2 |
| Channel grouping | The mask bytes at 8 and 16 have no electrical meaning; do not group supplies or amplifiers by them | `REQ-TACSD-05` |
| Safety enable | `NP_SAFETY_EN_CLIN_STIM`, bit 13, one bit for both modalities and all 21 channels | §4.2, §5.1 |
| What crosses the parting-plane boss, if sited at the PAN | Compliance-supply pair, the enable line, a digital control and sense link | §4.1.1(c) |
| Link type, connector, pinout, detection | not specified | §8 |
| Tier | T1 carries no A16 content and no populated footprint, only the boss positions the shared tool makes; a T1 unit must never grant bit 13 | §4.1.1(g) Rev 4, `REQ-UPG-01` |

## F7.3 Circuit blocks needing a board, and which board

- **A16, own T2-only board at the posterior aggregation node (PAN):** 21 linear current sources, 21 sense paths, cap connector (recommended, §4.1.1(a) Q1 and Q2).
- **Hub PCB (A9), T2 population only:** compliance-supply switching magnetics, or none if an existing rail suffices (§4.1.1(a) Q3, (d); Rev 4 note).
- **Fallback:** if the PAN cannot reject the heat, the sources move to the hub and the boss must carry 21 analog lanes. This must be settled, or provisioned for, before **MECH-1** tools the boss (§4.1.1(f), `OI-TACSDRV-04`).
- Any per-channel disable is a Class B availability gate, never the safety control (`REQ-TACSD-06`).

## F7.4 Dimensions, materials, cable, mounting, skin contact, cleaning

- Board area, outline, mounting: not specified (§8).
- Position: at the occiput, inside the shield (§4.1.1(f)). The cap tail lands at the PAN from inside the envelope, with no pogo contact and no analog mux (`REQ-NET-16` of NP-HW-EEGNET-001, quoted in §4.1.1(b)).
- Magnetics stay away from the inner-bowl fluxgates, whose harness boss is co-sited with the PAN (§4.1.1(d)).
- Skin contact, cleaning, tolerances: not specified here; the cap is the applied part (inference).

## F7.5 Safety limits that constrain the hardware

- **DC (HD-tDCS): 150 mC/cm² × declared area**, accumulated per electrode (§5.2).
- **Charge-balanced (tACS): 40 µC/cm² × declared area per phase** (§5.2).
- **Fail-closed:** a channel with no declared waveform class is never granted (§5.2). Waveform class must be declarable per session; mixing DC and AC on one channel in a session is "not buildable" (`REQ-TACSD-07`).
- Both ceilings act on commanded dose, never on an ADC reading (§5.3).
- **4 mA is a source rating, not permission to drive 4 mA into a 3.5 mm pellet** (`REQ-TACSD-04`, `OI-TCAP-01`). It "must not reach a silicon selection" until that is resolved (§3.3).
- **Heat:** worst case about V_c × 84 mA, about **3.4 W at 40 V**, at the occiput inside the shield, against the 42 °C scalp limit. No document gives the PAN a thermal budget (§4.1.1(f), `OI-TACSDRV-04`).
- Patient isolation: not specified in this document.

## F7.6 Readiness

| Deliverable | Can it start now? | What is needed first |
|---|---|---|
| Schematic | No | `OI-TCAP-01` (permissible current), then `OI-TACSDRV-02` (impedance and compliance voltage), then `OI-TCAP-03` (silicon) |
| Layout | No | Schematic; `OI-TACSDRV-01` (siting, a G1 decision); `OI-TACSDRV-04` (PAN heat) |
| CAD | No | Siting, board area, `OI-TCAP-05` (connector). A PAN space reservation is possible (inference) |
| FAI | No | `NP-FAI-TACSDRV-001` is a named absence: F1, F2 and F4 fail (§6) |

What can be done now: architecture comparison against §3's envelope, and a PAN heat estimate (inference).

# F8. T2 clinical electrode cap (T-cap) — T2 only

Source: `docs/np_hw_tcap_001.md` (NP-HW-TCAP-001 Rev 4, 2026-12-15, DRAFT). "NP-REG-UPG-001 line N" is a line number of `docs/np_reg_upg_001.md` at the pinned commit.

T2 only. The document covers wiring only: which electrode, conductor and channel, and what current. Cap mechanics, sizing, materials, cable, connector and driver silicon are out of its scope (TCAP §1, §8). The driver is a separate artifact, NP-HW-TACSDRV-001 (Rev 7, 2026-12-15, DRAFT, no silicon named), cited here only where it meets the cap. "TCAP" = NP-HW-TCAP-001; "TACSDRV" = NP-HW-TACSDRV-001; "EEGNET" = NP-HW-EEGNET-001; "PAN" = posterior aggregation node.

## F8.1 Parts

| Function | Part number | Quantity | Package or size | Status | Citation |
|---|---|---|---|---|---|
| Electrode pellet, dual-rated (qEEG record + stimulate) | not specified (Ag/AgCl sintered) | 21, one per site | 3.5 mm diameter, 0.0962 cm² (9.621×10⁻⁶ m²) | Open: diameter is not to reach a cap drawing until OI-TCAP-01 closes | TCAP §2, §4.2, §8 |
| Reference electrode | not specified | 1, net-borne at FCz | not specified | As stated for the net architecture | TCAP §5 (EEGNET §6.6) |
| DRL electrode | not specified | 1, net-borne | not specified | As above | TCAP §5 (EEGNET §6.6) |
| Lead conductors, stimulation-rated | not specified | 21 | 4 mA continuous each | Rating binding; count open | TCAP REQ-TCAP-04, §5 |
| Second (recording) conductor per site | not specified | 0 or 21 | not specified | Open (OI-EEGNET-07) | TCAP §5, REQ-TCAP-06 |
| Guard, carbon-loaded polymer, driven from DRL | not specified | 1 | not specified | Not a metallic braid | TCAP §5 (EEGNET §6.5) |
| Cap tail connector and hub-side mate | not specified | 1 posterior termination | not specified | Open (OI-TCAP-05) | TCAP §5, §8 |
| Cable | not specified | not specified | not specified | Open (OI-TCAP-05) | TCAP §8 |
| Cap fabric or net, electrode housing | not specified | not specified | not specified | Open (OI-TCAP-05, -06) | TCAP §8 |
| Driver stage (not in the cap) | not specified | 21 channels | not specified | Open (OI-TCAP-03, OI-TACSDRV-02) | TCAP §8; NP-ART-001 §2 A16 |

**Electrode sites, conductor and driver channel.** The ordinal is the identity everywhere: electrode i = cap conductor i = driver channel i = mask bit i, i = 0…20, no translation table (REQ-TCAP-01, REQ-TCAP-02, BINDING; TCAP §2, §3). Coordinates are MNI152 mm (Jurcak et al. 2007), **not cap geometry** (TCAP §3).

| i | Site | MNI | i | Site | MNI | i | Site | MNI |
|---|---|---|---|---|---|---|---|---|
| 0 | Fp1 | −21, 66, 5 | 7 | FC3 | −40, 14, 67 | 14 | P7 | −51, −55, −2 |
| 1 | Fp2 | 21, 66, 5 | 8 | FC4 | 40, 14, 67 | 15 | P3 | −35, −55, 64 |
| 2 | F7 | −51, 26, −2 | 9 | T7 | −70, −17, −2 | 16 | Pz | 0, −65, 75 |
| 3 | F3 | −35, 36, 64 | 10 | C3 | −55, 0, 67 | 17 | P4 | 35, −55, 64 |
| 4 | Fz | 0, 31, 75 | 11 | Cz | 0, −10, 83 | 18 | P8 | 51, −55, −2 |
| 5 | F4 | 35, 36, 64 | 12 | C4 | 55, 0, 67 | 19 | O1 | −21, −85, 5 |
| 6 | F8 | 51, 26, −2 | 13 | T8 | 70, −17, −2 | 20 | O2 | 21, −85, 5 |

The earlier 16-channel shared map (Cz/Pz, C4/P4, T8/P8, P7/O1, P3/O2 aliased) is retired; do not reuse it (TCAP §3).

## F8.2 Electrical interface to the hub or shell

| Item | Value | Citation |
|---|---|---|
| Landing point | Cap tail lands at the PAN on the L1 carrier (REQ-NET-16), with "no pogo contact and no analog mux" | NP-REG-UPG-001 line 168 |
| Connector | not specified; "No connector is selected (OI-TCAP-05)", and nothing in the record puts an opening in the outer bowl for it | NP-REG-UPG-001 line 168; TCAP §8 |
| Pinout | Pin numbers not specified. Conductor order is fixed by ordinal 0…20 | REQ-TCAP-01 |
| Conductor count | Open: 21 + ref + DRL = 23 plus guard, or 21×2 + ref + DRL = 44 plus guard if TMS and full 21-channel tES must run together | TCAP §5; OI-EEGNET-07 |
| Channel map | Identity, one driver channel per electrode, no sharing | REQ-TCAP-02 |
| If sharing ever returns | No two electrodes on one channel within one ring radius (~60 mm); runtime check `np_hd_montage_validate()` | REQ-TCAP-03 |
| Channel mask | `channel_mask_lo` 0–7, `channel_mask_hi` 8–15, `channel_mask_ext` 16–20; bits 5–7 of ext reserved, clear. Byte boundaries have no electrical meaning: do not group supplies or sense amplifiers by byte | TCAP §2; REQ-TACSD-05 |
| Current, HD-tDCS | 2 mA DC per electrode; 30 s ramp; up to 5 live (4×1 ring) or 10 (bilateral) | TCAP §4.1 |
| Current, clinical tACS | 4 mA peak, 0.5–100 Hz, charge-balanced biphasic; up to 21 independent channels | TCAP §4.1; TACSDRV §3.1 |
| Conductor rating | Each of 21 stimulation conductors, its termination and every series switch or contact: **4 mA continuous**, per conductor and concurrent on all 21; the montage sums to zero | REQ-TCAP-04, REQ-TCAP-05 |
| Channel independence | Arbitrary waveform per channel, not only amplitude | REQ-TACSD-03 |
| Compliance voltage | not specified; "No compliance voltage appears anywhere in the document set" | TACSDRV §3.2 |
| Supply to the cap | not specified (no active part is described in the cap) | TCAP §1, §8 |
| Impedance check | ≤10 kΩ per electrode or stimulation aborts; measured at 1 kHz AC; per-hemisphere check before a bilateral montage energises | TCAP §4.3 |
| Series element, recording lead | ≥5 kΩ wanted during a TMS pulse. A stimulation lead cannot carry it: 10 kΩ at 2 mA = 20 V and 40 mW in the puck | TCAP §5 |
| Cap-present detection | not specified | no entry in TCAP |
| Authentication | not specified | no entry in TCAP |
| Enable line | `NP_SAFETY_EN_CLIN_STIM`, bit 13, owned by the safety MCU: **one bit for all 21 channels and for both** clinical tACS and HD-tDCS. A per-channel disable is an availability gate, not a safety control | TACSDRV §4.2, §5.1; REQ-TACSD-06 |
| Tier gate | A T1 unit is never granted clinical tACS or HD-tDCS | NP-REG-UPG-001 REQ-UPG-01 |
| Telemetry | Commanded-versus-delivered cross-check (OI-FMEA-09) and an SHDR divergence flag use the driver sense path. Threshold not set, so sense accuracy is not specified | REQ-TACSD-08; TACSDRV §5.3 |

## F8.3 Circuit blocks needing a board, and which board

| Block | Board | Status | Citation |
|---|---|---|---|
| Cap itself | No board described. A ≥5 kΩ series element is wanted in the recording lead during a TMS pulse; its form and place are not specified in TCAP | not specified | TCAP §5, §8 |
| 21 tACS / HD-tDCS current sources and sense paths | At the PAN, on L1 inside the shield, on a T2-only board; 21 drive lanes then never cross the parting-plane boss | RECOMMENDED, not decided (OI-TACSDRV-01) | TACSDRV §4.1.1; NP-REG-UPG-001 line 166 |
| Compliance supply magnetics | Hub PCB (OI-HUB-C19), or none | Recommended, not decided | TACSDRV §4.1.1 |
| Fallback if the PAN fails its thermal budget | Sources on the Hub PCB; the boss must then carry 21 analog lanes. To be answered before MECH-1 tools the boss | Open (OI-TACSDRV-04) | TACSDRV §9 |
| 21-channel EEG front end | At the PAN; ADS1299 has 8 channels, so T2 needs three; factory-only | As stated | NP-REG-UPG-001 line 167 |

## F8.4 Dimensions, materials, cable, mounting, skin contact, cleaning

- Topology: a tree ending at **one posterior connector**; no closed conductive ring at any scale; all leads co-routed in one flat bundle (TCAP §5, from EEGNET §6.2).
- Guard: carbon-loaded polymer driven from DRL, never a metallic braid (TCAP §5, from EEGNET §6.5).
- Electrode: Ag/AgCl sintered pellet, 3.5 mm; used with wet gel (TCAP §2, §4.2; modality-stack.md line 116, 122). Status of the diameter: open (OI-TCAP-01).
- Mounting: cap goes on under the helmet; the net is inside the Faraday envelope (NP-REG-UPG-001 line 168, citing EEGNET §6.1).
- Cap construction, fabric, electrode housing, sizes, cable length, bend life, strain relief: not specified (TCAP §8).
- Cleaning, gel removal, reuse life, biocompatibility evidence: not specified in TCAP.

## F8.5 Safety limits that constrain the hardware

| Limit | Value as written | At the 0.0962 cm² pellet | Citation |
|---|---|---|---|
| L1, HD-tDCS per electrode | 2 mA | 207.9 A/m², 34.6× L2 | TCAP §4.2 |
| L2, current density | 6.0 A/m² | 57.7 µA | TCAP §4.2 |
| L3, charge-balanced | 40 µC/cm² per phase | 3.85 µC per phase; sinusoid peak 6.0 µA at 0.5 Hz, 0.48 mA at 40 Hz, 1.21 mA at 100 Hz | TCAP §4.2 |
| DC session charge (tDCS, HD-tDCS) | 150 mC/cm² per session, against the declared electrode area | not computed in TCAP | TACSDRV §5.2; modality-stack.md line 127 |
| Clinical tACS ceiling | 4 mA peak; "not a statement that 4 mA is permissible into a 3.5 mm pellet" | 415.8 A/m², 69.3× L2 | TACSDRV §3.3 (REQ-TACSD-04); TCAP §4.2 |
| Impedance | ≤10 kΩ or abort | | TCAP §4.3 |
| Ramp | 30 s, entry and exit | | TCAP §4.3 |

- For 2 mA to meet L2 the electrode would need 3.33 cm², 20.6 mm diameter (TCAP §4.2). The document chooses no winner.
- Both charge ceilings are commanded-dose limits enforced by the safety MCU, never from an ADC reading; an undeclared waveform class is not granted (TACSDRV §5.2, §5.3). No DC plus AC blend on a channel in one session (REQ-TACSD-07).

## F8.6 Readiness

| Output | Start now? | Needed first |
|---|---|---|
| Schematic | Partly | Channel order and per-conductor rating are fixed (REQ-TCAP-01, -02, -04). Needed: conductor count (OI-EEGNET-07), connector (OI-TCAP-05), electrode limit (OI-TCAP-01), compliance voltage (OI-TACSDRV-02) |
| Layout | No | Everything above, plus driver siting (OI-TACSDRV-01) and PAN thermal budget (OI-TACSDRV-04) |
| CAD model | No | OI-TCAP-01 (diameter), OI-TCAP-05 (mechanics, sizes, connector). TCAP §4.2 says the present electrode figures "must not reach a cap drawing" |

# F9. Artifacts A17 to A27 (NP-ART-001 §2.5)

Source: `docs/np_art_001.md` §2.5 unless another is named. The audit of 2026-09-25 "found nine artifacts with no row", and "No governing specification is written here, and none is implied"; A26 and A27 were added 2026-12-08. **None of A18 to A27 has a governing specification.** A17 has one for wiring only. A17 is the T-cap section, A18 is the T1 tES pad section. The other nine are below, all ⛔ F1 for first-article inspection.

## F9.1 Parts

| Artifact | Tier | What is named | Part number | Status |
|---|---|---|---|---|
| **A19** 40 Hz vibrotactile pad | T1 accessory | Bench shortlist, in order: Actronika HapCoil-Plus HC171785P (f0 45 Hz); Titan Haptics TacHammer Carlton C-151L337V5R2 (about 35–80 Hz); Grewus HapForce 2. "no datasheet has been read in full" | shortlist only | PROVISIONAL; coin LRA and DRV2605L retired 2026-12-08 (`accessories-roadmap.md`, `OI-ACC-11`) |
| **A20** TEC base-station chiller | accessory | Mains base station, liquid loop to the hub heatsink | none | PROVISIONAL (`accessories-roadmap.md`) |
| **A21** hip ice / PCM pack | accessory | 182 g ice per 30 min at 6 tiles; pump about 1–2 W | none | PROVISIONAL (`accessories-roadmap.md`) |
| **A22** tethered covers | all | Interface covers, accessory-port covers, lens-rim guard | none | Anchors specified, covers not (`NP-TOOL-HUB-001` F-02) |
| **A23** hard clamshell case | all | Also the shipping container; must stow removed blanking plugs | none | not specified |
| **A24** fit frame | all | 5-position forehead bridge, occipital Boa assembly (reel and lace purchased) | none | Requirements only |
| **A25** posterior aggregation node (PAN) | both, tier-specific | On L1 at the occiput centreline; hosts the inner-bowl end of the cluster bus, the ADS1299 bank, the tES driver interface and the PDN feed (`NP-DRV-SHELL-002` §4.2). ADS1299 count: one on T1, three on T2 (`NP-REG-UPG-001` line 167) | ADS1299 | No row owner for its design as a part |
| **A26** blanking plug | all | Overmoulded PC core, LSR seal face, opaque, tile hex footprint, with a PCB insert | none | Lead recommendation; insert decided 2026-12-09 |
| **A27** temporal stability wing | all | ×2, snap-on, stored in the hub dock | none | Only its anchor boss is specified (`NP-TOOL-SHELL-002` S2-F01) |

## F9.2 Electrical interface to the hub or shell

| Artifact | Interface | Citation |
|---|---|---|
| A19 | 3-pin pogo or JST to the hub accessory port. Three pins carry a passive coil but not a pad-side driver with I2C, which needs at least four. Connector not selected. Hub slot 16. Draw 80–120 mW is unsourced and "likely too low" | `accessories-roadmap.md`; `np_hub_config.h` line 121 |
| A19 drive | 40 Hz ± 0.5 Hz sine from a crystal clock into a class-D amplifier (e.g. MAX98357A) or a wideband haptic driver (Renesas DA7280). Amplifier in the hub or the pad: open | `accessories-roadmap.md`, `OI-ACC-11` |
| A20 | Mains, in a separate base station; 56 W at 6 tiles, 188 W at 20. Must be detected by the planner, not declared by the user; method not specified | `accessories-roadmap.md` |
| A21 | USB-C, including a power bank; pump only | `accessories-roadmap.md` |
| A25 | See the T-cap and driver sections; the hub-side link is in the sibling hub and wiring notes | `NP-DRV-SHELL-002` §4.2 |
| A26 | Asserts `SEAT#` as a tile does: a `SEAT#` pad and a `PGND` pad joined through **1 kΩ**, at a tile's pad positions. Each cluster's 24 V switch conducts only when every socket reads seated | NP-ART-001 §2.5; `NP-TOOL-SHELL-002` `OI-TSHELL2-10` |
| A22, A23, A24, A27 | None | — |

## F9.3 Circuit blocks needing a board, and which board

- **A26:** a small PCB insert: two pads in the tile's hard-gold plating and one 1 kΩ resistor. It inherits the last-to-mate order from the socket's spring-pin heights (NP-ART-001 §2.5). Undescribed in any specification (`OI-SHELL2-15` (5)).
- **A25:** a board or a populated region of the L1 laminate. No thermal budget exists (`OI-TACSDRV-04`).
- **A19:** amplifier in the hub or the pad (open).
- **A20:** a mains power supply and TEC controller in the base station (inference). A21: a pump driver (inference).

## F9.4 Dimensions, materials, cable, mounting, skin contact, cleaning

| Artifact | What exists | Citation |
|---|---|---|
| A19 | 30 mm diameter silicone over-moulded pad, Shore 30A contact face. Height open: shortlisted actuators stand 27–35 mm on the moving axis. Site: the temple, on the wing; the mastoid is excluded | `accessories-roadmap.md` |
| A27 boss (S2-F01) | Receiver envelope 34 × 34 × 5 mm proud; opening Ø 30 mm; 0.5 mm undercut bead at 3 mm depth; release 3–6 N axial; connector pocket 10 × 6 × 4 mm at 6 o'clock with ≥ 1.5 mm clearance; load 15 N axial, 10 N shear; PC/ABS or ABS with 0.5 mm Shore 30A over-mould; draft ≥ 1°; IPX4 kept with or without a pad. Boss coordinate open | `NP-TOOL-SHELL-002` §3.1 |
| A27 wing | No geometry | NP-ART-001 §2.5 |
| A22 hub covers | Silicone, Shore 40–50A, compression fit; boss 1.0 mm diameter × 0.5 mm; tether **≤ 20 mm** free length | `NP-TOOL-HUB-001` F-02 |
| A24 | 10 cm dial range, 0.5 mm per click, 50,000 cycles; bridge 5 positions, 5 mm steps; one SKU for 52–62 cm heads | `hardware-detail.md` §4.4 |
| A26 | Same seal and retention as a live module; identical hex footprint; cleanable; stowed in A23 when removed | `NP-HELMET-GEOM-001` §3.1; NP-ART-001 §2.5 |
| A20, A21 | 4 mm liquid line at 0.13 m/s; module face kept at about 32–42 °C, tempering valve mandatory | `accessories-roadmap.md` |
| A23, A25 | not specified | — |

## F9.5 Safety limits that constrain the hardware

- **A19:** no health limit in force (`OI-HLIM-15`). 0.6–1.2 G and ± 0.5 Hz are underived (`UC-258`, `UC-068`). Hazards `RISK-VIBPAD-01` (vestibular) and `-02` (skin), both unscored (NP-ART-001 §2.5). A safety-MCU enable line is proposed, not adopted (`accessories-roadmap.md`).
- **A22:** the ≤ 20 mm tether keeps a cover out of the fan intake; it is a hazard control for `RISK-HUB-01`, verified by `FAI-HUB-23` [BLOCKING] (`NP-TOOL-HUB-001` F-02).
- **A26:** an open socket must leave its cluster with no 24 V, in hardware; residual S3 × P1 is provisional until SH2-DRC-29 (NP-ART-001 §2.5). The plug must read open when part-seated.
- **A20:** mains hardware is never head-worn (`accessories-roadmap.md`). **A20, A21:** the module face must stay above the scalp gap's dew point of about 31 °C.
- **A25:** 42 °C scalp limit against about 3.4 W on T2 (NP-HW-TACSDRV-001 §4.1.1(f)).

## F9.6 Readiness

| Artifact | Schematic | Layout | CAD | First needed |
|---|---|---|---|---|
| A19 | No | No | No | Bench actuator choice (`OI-ACC-11`), limits (`OI-HLIM-15`), boss coordinate (`OI-TSHELL2-09`) |
| A20, A21 | No | No | No | A specification; both are optional purchases |
| A22 | — | — | No | Port inventory and retention method (`OI-HTOOL-08`), boss load derivation (`OI-HTOOL-09`) |
| A23 | — | — | No | Final helmet, hub and accessory envelopes (inference) |
| A24 | — | — | No | A part specification; requirements exist |
| A25 | No | No | No | `OI-TACSDRV-01`, `-04` and the shell wiring notes |
| A26 | Yes, trivial: two pads and 1 kΩ (inference) | After the tile pad positions are fixed | Concept only, from the tile footprint (inference) | `OI-SHELL2-15` |
| A27 | — | — | Boss yes, from S2-F01; wing no | Wing geometry; coordinate; load check (`OI-TSHELL2-06`) |

# 7. Contradictions

### 7.1 Across the group

- **Which pad-size error is unsafe (A18).** NP-ART-001 §2.5, `OI-ART-11`, `hw-v1.json` and `pending-decisions.md` line 917 all say a **larger** pad under-reports charge density. The interlock divides by the declared area, so a larger real pad makes the true density lower than computed and a **smaller** one makes it higher (computed; worked example in F4). The tolerance would go on the wrong side if the text is followed. This is a review finding, not a ruling: EE and Safety to confirm.
- **Clinical tACS is checked against the wrong electrode.** The cap electrode is 0.0962 cm² (`NP-HW-TCAP-001` §2). `pending-decisions.md` line 1340: "the hub declares no area for clinical tACS, so the safety MCU holds it to its 25 cm² default". The ratio is about 260 (computed), in the permissive direction. Waits on `OI-TCAP-01`.
- **Who owns the hub-side accessory circuits.** The accessory specifications put their drivers in the hub (audio `REQ-AUDIO-04a`; nasal §1; cVNS `REQ-CVNS-01`). `NP-HW-HUB-001` line 238 "specifies the NeurOne hub PCB's interface to the cranial socket lattice". A search of it at this commit finds no occurrence of nasal, codec, microphone, tDCS, tACS, TMS or "accessory port", and one of cervical VNS.
- **T2 peak power.** CLAUDE.md §4.5: "~70–74W (100W EPR)". NP-HW-TMS-001 §4: "176 W sustained during a train, within a single 240 W EPR contract".
- **tACS band on T2.** CLAUDE.md §3: "0.5–40 Hz". `NP-NPPS-REF-001` Rev 42 (its line 127) says the 0.5–100 Hz range for clinical tACS "had no derivation, so the validator no longer refuses a value for being outside" it. So neither 40 nor 100 Hz is enforced there (inference). `NP-HW-TACSDRV-001` §3.1 still sizes the driver at 0.5–100 Hz.
- **Hub ports.** `NP-TOOL-HUB-001` F-02 lists USB-C and a DFU/service port and omits the accessory ports that A11 to A14 plug into (`OI-HTOOL-08`).

### 7.2 Audio cup (A11)

- **Driver size.** `REQ-AUDIO-02` retired 40 mm (§8.2.7 I), but §8.2.5 still says "planar 40 mm" and §8.2.7 F "40 mm over-ear role". 40 mm also survives in `docs/np_dt_001.md` (`DI-PERF-15`), `docs/np_hex_zm_001.md` and `docs/np_hex_zm_isa.md` (`ISC-88`). Tracked by `OI-AUDIOHW-16`, whose row also lists `docs/reference/modality-stack.md`; that file now says "size not fixed" (line 79), so that part is done. The hex-lattice masking of ear-adjacent tiles was sized for 40 mm.
- **Sound ceiling.** The §7 hazard row says "No SPL ceiling exists anywhere"; `REQ-AUDIO-19` sets 85 dB SPL.
- **Mesh shielding.** `docs/reference/modality-stack.md` claims 40 dB RF for the mesh; §6.3 records that the claim is outside every audited shielding claim (`OI-AUDIOHW-03`).
- **Main processor.** §6.4.5 and §6.4.6 reason from the RT1062, which CLAUDE.md §4.1 retires for the STM32N657.

### 7.3 Intranasal probe (A12)

All quotes confirmed at commit b24d0dc0c.

1. **PBM scalp limit quoted from an older CLAUDE.md.** NP-HW-NASAL-001 §5.2: "400 mW/cm² peak pulsed (≤ 25 % duty, firmware-enforced) · 200 mW/cm² CW". CLAUDE.md §3: "Time-averaged Σ Ēᵢ / (200 × C_A(λᵢ)) ≤ 1 over the channels on one tile … duty and mode are the protocol's". The 25 % duty limit the probe inherits is no longer a CLAUDE.md scalp limit; REQ-NASAL-11 keeps it as interim.
2. **Drive electronics have no owner.** NP-HW-NASAL-001 §1 assigns the probe's optical drive electronics to the hub PCB, `NP-HW-HUB-001`. NP-HW-HUB-001 §1 "specifies the NeurOne hub PCB's interface to the cranial socket lattice" and puts "the LED drive stage" "Explicitly NOT in scope". It contains no mention of the nasal probe, sleeve or A12.
3. **Stale blocker in the artifact register.** NP-ART-001 §2.4, A12 row: cites "NP-HW-NASAL-001 Rev 1 (2026-09-20)" and blocks tooling on "⛔ OI-NASAL-01". NP-HW-NASAL-001 §9 (Rev 7) closed OI-NASAL-01 on 2026-09-23 and carries the gate as OI-NASAL-09. NP-ART-001's own A8 row uses OI-NASAL-09.
4. **The port the probe plugs into is missing from the hub mould.** NP-HW-NASAL-001 §2 A12.7 connects to the hub accessory port. NP-TOOL-HUB-001 F-02 states that its port list "omits the hub accessory port(s)".
5. **Sleeve record in SHDR.** NP-HW-NASAL-001 §6.2: "SHDR carries no sleeve record". REQ-NASAL-16 and §4 define an SHDR authentication record with pass/fail. Reading them as "no sleeve identity, only a pass/fail" removes the conflict (inference).
6. **Broken internal reference.** NP-HW-NASAL-001 §5.2 says "§2.4 lists a PD and a reference LED". There is no §2.4; the content is row A12.4 of §2.
7. **Citation drift.** NP-HW-NASAL-001 cites CLAUDE.md §3 modality ② for the authentication scheme and dock. CLAUDE.md §3 now says only "PBM intranasal (bilateral Y-probe, authenticated sleeve)"; the detail is in modality-stack.md §3 item 2, which agrees with the accessory document.

### 7.4 Auricular VNS/HRV clip (A13)

- **Pulse-width field, inside NP-HW-VNSCLIP-001.** `REQ-VNSC-11` (§4.1): "`pulse_width_us` is a **`uint8_t`**, so the wire format cannot express a phase longer than 255 µs". The §4.1 table and `OI-VNSCLIP-04`: "16 bits since NP-NPPS-REF-001 Rev 19", authored range 50–500 µs. The table is the later text.
- **Charge margin, inside NP-HW-VNSCLIP-001.** §5.2: "`OI-CHARGE-07` puts VNS at **3 % of the per-phase ceiling** at the provisional area". `REQ-VNSC-03` now allows 40 mA for 500 µs, which is by its own derivation 100 % of that ceiling. The 3 % belongs to the retired 2 mA limit (inference), so "Margin today is not the concern" no longer holds.
- **Frequency floor.** `REQ-VNSC-03` retires the 1 Hz floor ("any positive frequency is accepted"); the §4.1 command block still gives `freq_mhz` "≥ 1000", which is 1 Hz.

### 7.5 T1 tES pads (A18)

- **The stated unsafe direction for pad size looks reversed.** NP-ART-001 §2.5: "A pad made larger than the constant under-reports density, which is the unsafe direction". The same sentence is in `OI-ART-11`, `hw-v1.json` and `pending-decisions.md` line 917. The interlock computes charge ÷ declared area. If the real pad is larger than declared, the true density is **lower** than computed, which is safe. If it is **smaller**, the true density is higher than computed, which is unsafe: a 20 cm² pad against 25 cm² declared would reach 187.5 mC/cm² at the 150 cut-off (computed). `hw-v1.json` is right that the *constant* may be revised down freely. This is arithmetic done for this review, not a ruling. EE and Safety should confirm it before `OI-ART-11` is written, because it sets which side the pad tolerance goes.
- **How many pairs.** CLAUDE.md §3: "≤3 electrode pairs". `hw-v1.json` `TDCS_DRIVEN_PAIRS`: one (the principal, 2026-12-11). Build for one (inference).

### 7.6 Cervical VNS (A14)

- **One source or separable sides, inside NP-HW-CVNS-001 §4.3.** "`REQ-CVNS-02` allows **unilateral** operation, which implies the sides are separable, while `REQ-CVNS-01` puts a single current source in the hub". Tracked by `OI-CVNSHW-02`.
- **Passive accessory against a possible sensor.** `REQ-CVNS-01` says A14 is a passive applicator; `OI-CVNSHW-03` offers giving A14 its own cardiac sensing. Choosing the second changes the first.
- **Consumable word.** §6 opens with "single-use per electrode contact surface"; Rev 2 in the same section says single use "is not enforced". The later text governs.

### 7.7 TMS coil (A15)

- **T2 peak power leaves TMS out.** CLAUDE.md §4.5: "T2 peak ~70–74W (100W EPR)". NP-HW-TMS-001 §4: "176 W sustained during a train, within a single 240 W EPR contract". `NP-PWR-BUDGET-001` (line 456 at this commit) calls the T2 rows "**Not trustworthy as stated**" because they do not include TMS.
- **Is there an audio ceiling to inherit?** NP-HW-TMS-001 §6.1 says "the programme has no acoustic ceiling for the audio modality either". NP-HW-AUDIO-001 `REQ-AUDIO-19` now sets 85 dB SPL. The TMS text is out of date; a pulse-noise limit is still missing.
- **How many blocking items.** `NP-PWR-THERM-001` front matter: "raises `OI-PWRTH-01…09` of which two are BLOCKING". `pending-decisions.md` line 1265: "nine open items `OI-PWRTH-01…09` (one BLOCKING)". `OI-PWRTH-01` is blocking in both.

### 7.8 tACS/HD-tDCS driver (A16)

- **How T2 electrodes reach the PAN.** `NP-DRV-SHELL-002` §3.5 sizes network N4 at "~21 scalp for T2" through the socket mux. `NP-HW-TCAP-001` §5 and `NP-HW-EEGNET-001` `REQ-NET-16` route them on a cap tail through "no pogo contact and no analog mux" (both quoted in §4.1.1(b)). Tracked by `OI-TACSDRV-05`.
- **tACS frequency range.** CLAUDE.md §3 hard-limits table: "BES / tACS | 0.5–40 Hz · ≤1 mA T1 / ≤4 mA T2". This document §3.1, from `NP-NPPS-REF-001` §4.12: clinical tACS "0.5–100 Hz".
- **"No additional stimulation hardware".** CLAUDE.md §3 as quoted in §3.1 says the 21-channel driver is "already in T2". §1 of this document exists because no hardware document, silicon or BOM line for that driver exists.

### 7.9 T-cap (A17)

- **Three limits on one electrode cannot all hold** (TCAP §4.2, `OI-TCAP-01`): 2 mA per electrode, 6.0 A/m² (57.7 µA on this pellet) and 40 µC/cm² per phase (3.85 µC). The 4 mA tACS ceiling exceeds the per-phase limit 660× at 0.5 Hz, 8.3× at 40 Hz and 3.3× at 100 Hz.
- **tACS band** (`OI-TCAP-07`): "CLAUDE.md §3 locks BES/tACS at **0.5–40 Hz**, `NP-NPPS-REF-001` §4.12 accepts **0.5–100 Hz**".
- **Is there a cap impedance figure?** TACSDRV §3.2: "no impedance figure is stated for it in any document". TCAP §4.3: "**≤10 kΩ** per electrode or stimulation aborts", which TACSDRV §4.1.1(d) itself calls "The one impedance figure in the record". The figure is an abort threshold, not a load range.
- **Which reference the T2 EEG uses: read as a switched pair, not a conflict.** TCAP §5: "The reference is net-borne at FCz". NP-HW-VNSCLIP-001 §4.3 calls the clip's A1/A2 the "**linked-ear normative reference**" of the 21-channel qEEG. `NP-HW-EEGNET-001` `REQ-NET-19` joins them: FCz plus a net-borne DRL is the baseline, and A1/A2 are taken from the clip "whenever the clip is worn". The front end needs both inputs (inference).

### 7.10 Artifacts A19 to A27

- **A22 port list.** `NP-TOOL-HUB-001` F-02 lists USB-C and "DFU/service" ports. Four accessory specifications connect to hub accessory ports that F-02 omits, and no other document describes a DFU port (`OI-HTOOL-08`).
- **A22 retention.** F-02: compression-fit silicone. `docs/reference/service-network.md` §8.3, as quoted there: accessory port covers, 3 per headset, "magnetic".
- **A19 against its receiver.** The receiver is 5 mm proud; the shortlisted actuators stand 27–35 mm (`NP-TOOL-SHELL-002` §3.1).
- **A27 storage.** CLAUDE.md-derived text (`hardware-detail.md` §4.4) stores the wings in the hub dock; "`NP-TOOL-HUB-001` names no wing dock" (NP-ART-001 §2.5).

# 8. Open items that block design, with status

Searched in `docs/status/pending-decisions.md` (**P**, line number) and `docs/status/completed-decisions.md` (**C**, line number) at `b24d0dc0c`. "Own document" means the item's row there is open and neither log carries an entry of its own; a log line is then given only where it mentions the item. No item below is closed unless the row says so.

### 8.1 Blocking, or blocking the most work

| Item | Decides | Status at this commit |
|---|---|---|
| `OI-PWR-02` | TMS field strength, so the whole supply | **BLOCKING**, open: P1258, P1121; raised by the study in C271 |
| `OI-PWRTH-01` | Where the coil's 33 W goes | **BLOCKING**, open: P1257; C271 |
| `OI-NASAL-02` | Mucosal exposure ceiling, thermal limit, sensor | **BLOCKING**, open: P1254; dose and duration limb is `OI-HLIM-05`, open, P1180 |
| `OI-TCAP-01` | Permissible current and electrode diameter | Open: own document line 414; P1184 (`OI-HLIM-09`) and P1340 wait on it |
| `OI-TACSDRV-01` | Driver siting | Open: "analysed and recommended, not decided", P1245 |
| `OI-TACSDRV-02` | Cap impedance and compliance voltage | Open: P1245, "must be answered before silicon can be chosen" |
| `OI-TACSDRV-04` | PAN thermal budget | Open: P921, one of the inputs that must close before MECH-1 cuts |
| `OI-ART-11` | T1 tES pad specification | Open: P917; "Blocks T1 BES/tDCS release" |
| `OI-MMSOCK-11` | T1 tES pad connection point | Open: `NP-FW-MMSOCK-001` line 677; named in P1202 and P1334 |
| `OI-CHARGE-07` | Measured electrode areas | Open: P1202 |
| `OI-NASAL-09` | Four dock-facing dimensions | Open: P920; the hub mould cut is gated on it |
| `OI-AUDIOHW-04` | Planar driver and bone element | Open: own document line 1247, "awaits the principal"; package work in C501, C539, C560 |

### 8.2 T1 accessories

| Item | Decides | Status |
|---|---|---|
| `OI-AUDIOHW-05`, `-06` | Cup geometry, mass; skin-contact materials | Open: own document; P115 needs both |
| `OI-AUDIOHW-07` | Cable, connector, strain relief | Open: own document |
| `OI-AUDIOHW-09` | In-cup microphone | Open, narrowed: C503 |
| `OI-AUDIOHW-11` | Calibration method, margin | Partly decided: method decided on paper 2026-11-09, margin open; own document line 1254 |
| `OI-AUDIOHW-12` | Exposure and limiter basis | Open, narrowed 2026-11-09: C499 |
| `OI-AUDIOHW-13` | Bone output ceiling | Open: own document line 1256, part 1 has no source |
| `OI-AUDIOHW-14` | Hub audio output stage | Open: own document; "chooses no codec", C839, C941 |
| `OI-AUDIOHW-15` | Bone element class | Open: own document; C539 |
| `OI-AUDIOHW-16` | 40 mm restatements, lattice masking | Open: own document; C561. Partly done, see 7.2 |
| `OI-AUDIOHW-18` | Pulse shape, codec binding | Open: own document; core built, C839 |
| `OI-AUDIO-08` | Mesh impedance measurement | Not implemented; P118 (`OI-ACC-05`, open) depends on it |
| `OI-NASAL-03`, `-06`, `-07` | PD count; emitters; cable | Open: own document; named as unmade selections in C346 |
| `OI-NASAL-04` | Sleeve authentication | Open: P1254; C383 "stay open" |
| `OI-NASAL-05`, `-08` | Ring retention; cleaning | Open: own document; in neither log |
| `OI-INS-01` to `-05` | Intranasal firmware interface | Unimplemented (`REQ-NASAL-13`); not found as entries in either log |
| `OI-VNSCLIP-01`, `-02` | A1/A2 on stimulation pads; pad area | Open: P1254; C281 |
| `OI-VNSCLIP-03` | Geometry, force | Open: own document; in neither log |
| `OI-VNSCLIP-04` | Pulse-width range | Open: P1174 mentions it |
| `OI-VNSCLIP-05`, `-06` | PPG parts and ceiling; connector, presence | Open: P777 mentions both |
| `OI-VNSCLIP-07` | Hydrogel pad | Open: C383 "stay open" |
| `OI-VNSCLIP-09` | Current ceiling behind the 40 mA stop-gap | Open: P1175, P1187, P1206; C458, C459 |
| `OI-CHARGE-09` | Fail-closed area gate for both VNS channels | Open: P1206. A lost area frame checks the clip 50 times and the collar 12.5 times too loosely |
| `OI-RISK2-10`, `-12` | Hazard for 2 to 40 mA; back-to-back tDCS | Open: `NP-RISK-002` lines 618 and 620; `-12` also P1197 |
| `OI-HEXTILE-02`, `-31` | 660/808 nm emitter; pre-signing PBM check | Open: P1112, P1360; P1105. Both owned by the tile |

### 8.3 T2 hardware

| Item | Decides | Status |
|---|---|---|
| `OI-CVNSHW-01`, `-06` | Conductors; geometry | Open: P121 depends on both |
| `OI-CVNSHW-02`, `-08` | Drive topology; connector | Open: own document; in neither log |
| `OI-CVNSHW-03`, `-04` | R-peak source; pad area | Open: P1254; C281 |
| `OI-CVNSHW-05` | Gel pad consumable row | **Closed 2026-09-22**: own document line 331; P120 |
| `OI-CVNSHW-07` | Gel pad material | Open: own document; C303 mentions it |
| `OI-CVNS-09` | One enable line or two | Open: `NP-FW-CVNS-001` line 891, "PCB layout (G1)"; C192 "Deliberately NOT resolved" |
| `OI-PWRTH-05`, `-07`, `-09` | Cancellation claim; passive or active applicator; ME envelope | Open: P1263, P1261, P1264 |
| `OI-TMS-01`, `-05`, `-06` | Mass; positioning; interconnect | Open: own document; in neither log |
| `OI-TMS-02`, `-03`, `-04` | Acoustic limit; dose limits; high-voltage safety case | Open: P1254; `-03` also P1195 |
| `OI-TCAP-02`, `-03`, `-05`, `-06` | Unused density constant; silicon; mechanics; register row | Open: P1245. `-06`: NP-ART-001 now lists A17, so the row exists; its owner should close it (inference) |
| `OI-TCAP-07` | tACS band | Open: own document; C239 |
| `OI-TACSDRV-03` | Driver risk register | Open: own document; in neither log |
| `OI-TACSDRV-05` | N4 sizing | Open: P1245 |
| `OI-TACSDRV-06` | T1 to T2 path | **Closed 2026-09-23**: P1246, C372. New unit, never a conversion |
| `OI-TACS-02` | Driver source of truth and BOM | Half (i) closed 2026-09-09, rest open: P1245 |
| `OI-EEGNET-07` | Concurrent TMS and 21-channel tES (23 or 44 conductors) | Open: `NP-HW-EEGNET-001` line 1722; P1245 |
| `OI-FMEA-09` | Delivered-current cross-check | Open: P1210, "built except for three gaps" |
| `OI-HUB-C16` | tES current through the analog crosspoint | **Closed 2026-07-30**: `NP-HW-HUB-001` line 1888. P1245 still calls the current rating unresolved |

### 8.4 Artifacts A19 to A27

| Item | Decides | Status |
|---|---|---|
| `OI-ACC-11` | Vibrotactile actuator | Open, narrowed: C997; release gate in P122 |
| `OI-HLIM-15` | Vibrotactile limits | Open, narrowed 2026-12-20: P1192 |
| `OI-TSHELL2-06`, `-07` | Boss load; tether anchor | Open: `NP-TOOL-SHELL-002` lines 477, 478; gate G2 |
| `OI-TSHELL2-09` | Boss coordinate | Open, narrowed 2026-12-08: P127; C1017 |
| `OI-HTOOL-06`, `-07` | Hub mould release; dock route | Open: `NP-TOOL-HUB-001` lines 190, 191; P920. Route (b) recommended, not executed |
| `OI-HTOOL-08` | Port inventory, covers | Open: `NP-TOOL-HUB-001` line 192; P921 mentions it |
| `OI-HTOOL-09`, `-10` | Cover boss strength; dock force origin | Open: own document |
| `OI-SHELL2-15` | Seat gate and blanking plug | Open, narrowed 2026-12-09: C1069; P128 |
| `OI-ART-09` | Raise the accessory specifications to F1 and F2 | Open: P1254 |
| `OI-ART-12` | Re-run the artifact audit against a BOM | Open: NP-ART-001 line 291; in neither log |

# 9. What is missing

### 9.1 Missing across the group

- **Any accessory connector, pinout or presence method.** A11 to A14 each lack one. `OI-NASAL-07`, `OI-VNSCLIP-06` and `OI-CVNSHW-08` say to decide it once across all four. The T-cap (`OI-TCAP-05`), the TMS coil (`OI-TMS-06`) and the tES pads (`OI-MMSOCK-11`) are separate decisions.
- **A hardware owner for the hub-side accessory circuits** (7.1): audio output, intranasal LED drive, auricular and cervical VNS sources, T1 tDCS and BES/tACS sources.
- **Compliance voltage** for every electrical channel in this group.
- **Measured, toleranced electrode areas** for A13, A14 and A18.
- **Applied-part isolation.** No class, leakage limit or isolation barrier was found in the accessory documents read.
- **Dimensioned geometry.** None for any body-worn part. The exceptions are the nasal depth rings, the TMS winding, the cap pellet diameter and the A27 boss.
- **Governing specifications** for A18 to A27 (NP-ART-001 §2.5). A17 has one for wiring only.
- **The 1170 nm deep PBM laser** (T2, `NP_HUB_SLOT_PBM_1170NM`, slot 13) is T2-only hardware but was not in this session's source list. It is not covered here. `NP-REG-UPG-001` places it in a tile socket, "if it fits the 19-contact socket", which is "unspecified". The socket has had 20 contacts since 2026-09-23 (corrected 2026-12-26, check.md #13).
- **`docs/np_tool_lens_001`** exists only as a .docx at this commit and was not read. It holds the lens tether (A22).

### 9.2 Audio cup (A11)

- Hub-side audio design in `NP-HW-HUB-001`; any connector or pinout; cup geometry; mass budget; stray-field limit; piezo drive voltage and leakage limit; bone output ceiling figure; cup identity and presence detection.
- A shared connector decision: the document notes the same gap in `NP-HW-TCAP-001` §8 and `NP-HW-VNSCLIP-001` §8; one shared connector decision across the head-worn accessories is suggested (`OI-AUDIOHW-07`; `OI-VNSCLIP-06` of NP-HW-VNSCLIP-001 says "Worth deciding **once** across A11, A12, A13 and A14").

### 9.3 Intranasal probe (A12)

No document read for this part gives:

- Emitter count, optical power, irradiance at the mucosa, beam angle, forward voltage, drive current or heat load per tip (NP-HW-NASAL-001 §2 A12.1, §8).
- A power budget line for the probe. NP-PWR-BUDGET-001 mentions "whole-head + intranasal" in passing without a probe figure.
- Driver topology, supply rail, current-sense method, fault detection, and the document that will own them (7.3 item 2).
- The hardware point where enable bit 9 cuts the drive, and its cutoff time for this channel (NP-HW-NASAL-001 §5.1 gives the bit only).
- PD part, wavelength response, amplifier, calibration method; reference LED part and wavelength (NP-HW-NASAL-001 §2 A12.4).
- Contact threshold: what PD reading counts as inserted (NP-HW-NASAL-001 §4 returns a bool only).
- Resistor values, pogo-pin count, optical code format and reader for the sleeve (NP-HW-NASAL-001 §2 A12.5, A12.6).
- Connector, pinout, conductor count, shield termination, ESD protection, cable length (NP-HW-NASAL-001 §2 A12.7).
- Whether electrical isolation of the mucosal applied part is required, and its class or leakage limit (not addressed in NP-HW-NASAL-001).
- Tip shape and size, spacing between tips, Y-lead length, bend radius, weight (NP-HW-NASAL-001 §2, §8).
- Sleeve geometry, material, wall thickness, retention on the tip, and how the sleeve and depth ring stack together (NP-HW-NASAL-001 §2 A12.3, A12.6).
- Drop, pull, flex-cycle and ingress requirements for probe and Y-junction (NP-HW-NASAL-001 §7).
- Material grades and a biocompatibility plan for mucosal contact (NP-HW-NASAL-001 §7).

### 9.4 Auricular VNS/HRV clip (A13)

- Any drawing; pinout; compliance voltage; assignment of 4 of the 6 conductors; clamping force; pad material grade; PPG optical ceiling; cleaning method; an EEG-grade acceptance criterion for the pads (§4.3).

### 9.5 T1 tES pads (A18)

- Everything mechanical; connector; lead count; material; reachable sites; compliance voltage; a hardware owner for the tDCS and BES/tACS sources.

### 9.6 Cervical VNS (A14)

- Any drawing; electrode material; compliance voltage; cable length and breakaway; pinout; cleaning method; presence detection method; supplier category for over-moulding and hydrogel (§8.1 F3).

### 9.7 TMS coil (A15)

- Any mechanical dimension beyond the winding; a thermal path; a retention scheme; a cable; a per-artifact risk register (§7); capacitor and switch part selection; an acoustic limit; a clinical dose limit; a high-voltage safety case.

### 9.8 tACS/HD-tDCS driver (A16)

- Silicon; compliance voltage; cap electrode impedance; sense accuracy; patient isolation; PAN thermal budget; board outline; control-link definition; an artifact register row for the PAN itself (§4.1.1(e)).

### 9.9 T-cap (A17)

- Any cap mechanical, sizing, material or connector specification: "the document simply does not exist" (`OI-TCAP-05`). Presence detection; authentication; cleaning and reuse life; biocompatibility evidence.

### 9.10 Artifacts A19 to A27

- A governing specification for every one of A18 to A27; a line-item BOM and a CAD tree, neither of which exists (NP-ART-001 §2.5).
