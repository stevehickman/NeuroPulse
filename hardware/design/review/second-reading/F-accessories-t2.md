# F. Accessories and T2-only hardware: design-input notes

**Read-only extraction. Not a controlled document and not a design.** Every source was read at commit `b24d0dc0c`. Artifacts A11 to A27.

**How to read it.** Sections 1 to 6 repeat for each accessory: parts, electrical interface, circuit blocks, mechanics, safety limits, readiness. Sections 7 to 9 at the end cover the whole group: contradictions, open items, missing items. "(inference)" marks a reading that the source does not state. "Not specified" means that no value was found. Costs are left out on purpose; read `docs/np_cost_001.md` for them. Statements that nothing was found rest on searches, not on a full read of every document.

**Rules that bind the group.** A T1 unit never enables a T2 modality, whatever is attached [CLAUDE.md §1, `REQ-UPG-01`]. The safety MCU owns every stimulation enable line; audio has none, by design [CLAUDE.md §4.2; NP-HW-AUDIO-001 §5]. No hardware is committed [CLAUDE.md, Status].

## Readiness at a glance

Verdicts and blockers come from section 6 of each block, which holds the citations.

| Artifact | Tier | Schematic | PCB | CAD | First thing that has to be settled |
|---|---|---|---|---|---|
| A11 audio cup | T1 | cup partly; hub stage no | no | no | driver and bone parts (`OI-AUDIOHW-04`, `-15`); hub output stage (`OI-AUDIOHW-14`) |
| A12 intranasal probe | T1 | partly | no | no | exposure and temperature ceiling (`OI-NASAL-02`, BLOCKING) |
| A13 auricular VNS/HRV clip | T1 | partly | no | no | EEG reference on the stimulation pads (`OI-VNSCLIP-01`); current ceiling (`OI-VNSCLIP-09`) |
| A14 cervical VNS | T2 | partly | no | no | pin-out and one or two current sources (`OI-CVNSHW-01`, `-02`) |
| A15 TMS coil | T2 | no | no | no | `OI-PWR-02` and `OI-PWRTH-01`, both BLOCKING |
| A16 clinical tACS driver | T2 | no | no | no | permissible current (`OI-TCAP-01`); compliance voltage (`OI-TACSDRV-02`) |
| A17 T2 cap | T2 | wiring partly | no | no | electrode size (`OI-TCAP-01`); 23 or 44 conductors (`OI-EEGNET-07`) |
| A18 T1 tES pads and leads | T1 | partly | no | no | connection point and hardware (`OI-MMSOCK-11`); pad specification (`OI-ART-11`) |
| A19 40 Hz vibrotactile pad | T1 accessory | partly | no | boss only | actuator (`OI-ACC-11`) |
| A20 chiller, A21 ice pack | accessory | no | no | no | the heatsink they attach to is ruled out |
| A22 covers, A23 case, A24 fit frame, A27 wing | T1 and T2 | n/a | n/a | A22, A24 partly; A27 boss only; A23 no | see each block |
| A25 posterior aggregation node | T1 and T2 | partly | no | no | boss contact layout (`OI-SHELL2-02`); A16 siting (`OI-TACSDRV-01`) |
| A26 blanking plug | T1 and T2 | **yes** | partly | partly | socket coordinates |

## Register status of the accessory artifacts (NP-ART-001 Rev 19, §2.1 to §2.5)

| Artifact | Spec (register text; current document revision) | Tooling spec | Risk register | FAI | Cite |
|---|---|---|---|---|---|
| A11 audio cup | `NP-HW-AUDIO-001`: register says Rev 2, document is Rev 32; DRAFT, requirements-grade, no dimensioned geometry | none (`OI-AUDIOHW-04`, `-05`) | none (`OI-RISK2-02`) | fails F1, F2 | [docs/np_art_001.md:102] |
| A12 intranasal Y-probe + sleeve | `NP-HW-NASAL-001`: register Rev 1, document Rev 7; DRAFT. Only the 15/20/25 mm depth-stop family is dimensioned; `OI-NASAL-02` BLOCKING | none; the hub dock (F-01) is already baselined against probe features nobody has dimensioned | none (`OI-RISK2-02`) | fails F1, F2 | [docs/np_art_001.md:108] |
| A13 auricular VNS/HRV clip | `NP-HW-VNSCLIP-001`: register Rev 1, document Rev 7; DRAFT | none (`OI-VNSCLIP-03`) | none (`OI-RISK2-02`) | fails F1, F2, F4 | [docs/np_art_001.md:109] |
| A14 cervical VNS (T2) | `NP-HW-CVNS-001`: register Rev 1, document Rev 8; DRAFT; four requirements predicate-coupled | none (`OI-CVNSHW-06`) | `NP-RISK-002` §4 (RISK-25) | fails F1, F2 | [docs/np_art_001.md:110] |
| A15 TMS coil (T2) | `NP-HW-TMS-001`: register Rev 1, document Rev 3; DRAFT and GATED; "no mechanical value is set, deliberately" | none (`OI-PWR-02`, `OI-PWRTH-01`, both BLOCKING) | none | fails F1, F2, F4 | [docs/np_art_001.md:111] |
| A16 21-ch tACS driver (T2) | `NP-HW-TACSDRV-001`: register Rev 1, document Rev 7; DRAFT; no silicon, no compliance voltage | n/a (PCB) | none, depends on `OI-TACSDRV-01` | fails F1, F2, F4 | [docs/np_art_001.md:80] |
| A17 T2 electrode cap | `NP-HW-TCAP-001`: register Rev 2, document Rev 4; DRAFT; wiring and channel assignment only, no mechanical content | none | none (`OI-TCAP-06`) | fails F1, F2, F4 | [docs/np_art_001.md:129] |
| A18 to A27 | no governing specification for any | see each block | see each block | all fail F1 | [NP-ART-001 §2.5] |

Net: no artifact in A11 to A27 has a drawing that can go to tooling or a fabrication house. (inference from the rows above) [NP-ART-001 §2, §2.5]

# Part 1. T1 accessories

## A11 Audio cup assembly 

T1, Home Standard and up [NP-HW-AUDIO-001 §2.1]. Source NP-HW-AUDIO-001 Rev 32 (2026-12-15). Status: "DRAFT, requirements-grade. Every geometric and acoustic value an FAI would inspect is absent" [NP-HW-AUDIO-001 header]. Bilateral, mounts to the headset arms, occupies no tile socket, carries no module UID in `np_module_map` [NP-HW-AUDIO-001 §2]. The selection package (§8.2, §9 of the source) follows section 6.

### 1. Parts list

Quantities are per headset.

| Part | Qty | Part number / class | Status |
|---|---|---|---|
| A11.1 planar magnetic driver, over-ear | 2 (one per side) | not specified. Size **not fixed**: the 40 mm figure is RETIRED (principal, 2026-11-15); an off-the-shelf driver is preferred where it meets the performance specs. Impedance, sensitivity, response, magnet grade and diaphragm material not specified | Technology class decided; part OPEN `OI-AUDIOHW-04` [NP-HW-AUDIO-001 §2, §3 REQ-AUDIO-02, §8] |
| A11.2 bone-conduction transducer, mastoid | 2 (one per side) | Piezoelectric element; type, drive level, contact force not specified | Piezo bound by REQ-AUDIO-03, but `OI-AUDIOHW-15` reopens it to evaluate electromagnetic / balanced-armature vibrators; part OPEN `OI-AUDIOHW-04` [NP-HW-AUDIO-001 §2, §3, §8, §9] |
| Silicone isolator for A11.2 | 2 (inference from one element per side) | Durometer "not specified" here; another document states "Shore 20-30A silicone mount absorbs impact" (see contradictions) | Material decided; grade OPEN `OI-AUDIOHW-04`, `-06` [NP-HW-AUDIO-001 §3 REQ-AUDIO-03, §8; docs/reference/durability-maintenance.md line 36] |
| A11.3 cup body | 2 (inference: bilateral) | "No geometry of any kind"; material not specified. Carries A11.1, A11.2, mesh frame and microphone | OPEN `OI-AUDIOHW-05` [NP-HW-AUDIO-001 §2, §8] |
| Foam ear pad (consumable, sold as a set) | 2 (inference: bilateral) | "no foam is specified" | OPEN `OI-AUDIOHW-05`, `-06` [NP-HW-AUDIO-001 §6.1, §8] |
| A11.4 mesh frame (consumable, sold as a pair) | 2 | Silver-coated nylon, snap-in, tool-free. Aperture, open area, coating weight not specified | Material and retention decided; rest OPEN `OI-AUDIOHW-03` [NP-HW-AUDIO-001 §2, §3 REQ-AUDIO-05, §8] |
| A11.5 bayonet mount, cup to arm | 2 (inference: bilateral) | Aluminium, metal-to-metal, replaces a plastic detent | Material decided; interface OPEN `OI-AUDIOHW-05` [NP-HW-AUDIO-001 §2, §3 REQ-AUDIO-06, §8] |
| In-cup microphone | 2 (one per cup) | not specified; analogue or PDM undecided, "narrows toward analogue" under REQ-AUDIO-04a | Presence decided (option B, 2026-09-24); part OPEN `OI-AUDIOHW-09` [NP-HW-AUDIO-001 §3 REQ-AUDIO-04a, §3.1 REQ-AUDIO-14, §8] |
| Mesh cleaning brush, in box | 1 (inference: "a mesh cleaning brush") | not specified | Decided [NP-HW-AUDIO-001 §3 REQ-AUDIO-08] |
| Cup-to-hub cable, connector, strain relief | not specified | not specified | OPEN `OI-AUDIOHW-07` [NP-HW-AUDIO-001 §8] |
| Codec, amplifier, piezo high-voltage stage | in the **hub**, none in the cup | not specified | Location decided 2026-11-09; parts OPEN `OI-AUDIOHW-14` [NP-HW-AUDIO-001 §3 REQ-AUDIO-04a] |

- The cup decomposes for tooling, inspection and consumables "exactly as the five rows" A11.1 to A11.5; one moulding or one inspected part is not compliant [NP-HW-AUDIO-001 §2 REQ-AUDIO-01]
- The cup holds "no amplifier, converter, clock or switching stage" [NP-HW-AUDIO-001 §3 REQ-AUDIO-04a]

### 2. Electrical interface

**Connector and cable:** not specified: "No connector is selected for any head-worn accessory" (`OI-AUDIOHW-07`) [NP-HW-AUDIO-001 §8]. No pinout exists; the table lists only nets the text implies.

| Net (per side) | Direction | Content | Voltage / current / frequency |
|---|---|---|---|
| Planar driver drive | hub to cup | Amplified analogue. "each cup's own tone" in binaural mode, so left and right are separate channels (inference) | V and I not specified. Tones ≤ 1,000 Hz (decided); noise 20 Hz to 20 kHz (decided) [NP-HW-AUDIO-001 §3 REQ-AUDIO-04a, §5.3 REQ-AUDIO-22, -25, -26] |
| Bone element drive | hub to cup | "on its own conductor(s)" so the two paths stay independently drivable; "its voltage is carried to the element on an insulated conductor" | Any piezo high voltage is generated in the hub; value not specified. Frequency: at the carrier [NP-HW-AUDIO-001 §3 REQ-AUDIO-04a(b),(c), §5.2] |
| Microphone signal | cup to hub | One signal per cup to a hub codec input, processed as a block | not specified; conductor count OPEN [NP-HW-AUDIO-001 §6.4.5, §8] |
| Microphone power | hub to cup | Must be switchable: unpowered outside a measurement window | not specified [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-15] |
| Cup shield / ground, mesh bond, cup ID | n/a | not specified | not specified [NP-HW-AUDIO-001 §4, §8: absent] |

- A planar part with higher sensitivity and impedance is preferred because it "lowers the current the cable carries"; REQ-AUDIO-04a reopens only if the selected part needs a current the cable cannot carry acceptably (`OI-AUDIOHW-04` measurement) [NP-HW-AUDIO-001 §3 REQ-AUDIO-04a(d)]
- Two spare hub codec inputs for the microphones: "not recorded" [NP-HW-AUDIO-001 §6.4.5]
- A cable or connector change is a module interface change and lands on both tiers or neither (REQ-UPG-03) [NP-HW-AUDIO-001 §6.4.7]

**Firmware interface (as shipped):**

| Item | Value |
|---|---|
| Hub slot / module type | `NP_HUB_SLOT_AUDIO` = 6 (fixed); `NP_MOD_AUDIO` = 0x08 [NP-HW-AUDIO-001 §4; firmware/hub_control/include/np_hub_config.h line 111] |
| Transport | I²S from the hub codec via SAI; both paths from the same codec; origination, mixing and synthesis are in the hub [NP-HW-AUDIO-001 §3 REQ-AUDIO-04, §4] |
| Command `np_mod_audio_params_t` (packed) | `mode` u8 (0 binaural, 1 isochronic, 2 pink, 3 brown, 4 off) · `carrier_hz` u16 · `beat_mhz` u32 · `level_half_db` u8 (2 × dB SPL at the ear, 0 = off, refused above 170) · `bone_conduct_en` u8 · `eeg_adaptive` u8 · `shape_duty_ppm` u32 · `shape_curve` u8 · `shape_ramp_unit` u8 · `shape_ramp` u32 [firmware/hub_control/include/np_hub_types.h lines 498-514; NP-HW-AUDIO-001 §4, §5.3 REQ-AUDIO-30] |
| HAL calls | codec_init · set_binaural · set_isochronic(carrier_hz, rate_mhz, shape, level_half_db) · set_noise · stop_planar · bone_set(freq_hz, level_half_db) · bone_stop · mesh_impedance (float Ω). All are stubs `OI-AUDIO-01` to `-08`; "the audio HAL functions trap", so no output exists today [firmware/hub_control/modules/np_mod_audio.c lines 20-28; NP-HW-AUDIO-001 §5.3 REQ-AUDIO-23] |
| Bone field, decided 2026-11-12, not built | u32 `bone_level_half_db` replaces `bone_conduct_en` (`OI-AUDIOHW-13` part 2) [NP-HW-AUDIO-001 §5] |
| Safety enable | None: `NP_SAFETY_EN_AUDIO` = 0 [NP-HW-AUDIO-001 §4] |
| Adaptive beat | Follows the dominant EEG frequency; retunes only a running binaural command [NP-HW-AUDIO-001 §4 REQ-AUDIO-18] |
| Shipped content | Every predefined carrier is 440 Hz; app default 200 Hz; shipped levels ≤ 75 dB SPL [NP-HW-AUDIO-001 §5.1, §6.4.3] |

### 3. Circuit blocks needed

All active blocks are on the **hub** PCB (A9), not in the cup [NP-HW-AUDIO-001 §3 REQ-AUDIO-04a].

| Block | Required performance on record | Not specified |
|---|---|---|
| Codec / DAC on SAI | Serves both planar and bone paths; two microphone inputs needed if analogue (inference). Gain steps "are not the 0.5 dB steps of `level_half_db`", so level to drive rounds toward lower output [NP-HW-AUDIO-001 §4, §5.3 term q, REQ-AUDIO-23(c)] | Part, sample rate ("the codec's rate is not recorded"), bit depth, channels: `OI-AUDIOHW-14`, `-18` [NP-HW-AUDIO-001 §5.3, §9] |
| Planar amplifier, L and R | Reach the ceiling with headroom across unit spread. Noise peaks 12 dB above commanded rms pass "without clipping at every level up to the ceiling", i.e. 97 dB SPL equivalent peak (computed) [NP-HW-AUDIO-001 §5.3 Decision 2, REQ-AUDIO-26] | Class, power, rail, output impedance, protection: `OI-AUDIOHW-14` |
| Bone drive stage | Independent of the planar path (`bone_conduct_en` is per command; the breathing cue plays while the planar path carries binaural content) [NP-HW-AUDIO-001 §4 REQ-AUDIO-11] | Voltage, current, topology, isolation: `OI-AUDIOHW-14` |
| Microphone front end | One per cup, front volume, measurement only; hardware must allow it to be unpowered outside a window; "a few hundred milliseconds of arithmetic", any latency tolerated [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-14, -15, §6.4.1] | Bias, gain, noise, bandwidth: `OI-AUDIOHW-09`, `-10` |
| Probe tone (played on the planar driver) | Short, low frequency, once per donning, under the 85 dB SPL ceiling [NP-HW-AUDIO-001 §6.4.1, §6.4.4] | Frequency, level, duration: `OI-AUDIOHW-10` |
| Driver impedance sense (mesh fouling) | Reports float Ω; "weak for a planar driver" [NP-HW-AUDIO-001 §3 REQ-AUDIO-07, §4, §6.4.1] | Excitation, range, accuracy, threshold; HAL is an unimplemented stub (`OI-AUDIO-08`, `OI-ACC-05`) [NP-HW-AUDIO-001 §6.2] |
| Calibration store | Per-unit level-to-drive table, SHDR-class, integrity-checked, in the hub Config/Calibration partition; bound to hub and cup "where the cup carries an identity"; travels with the cup if the cup becomes separately replaceable [NP-HW-AUDIO-001 §5.3 REQ-AUDIO-24] | Whether the cup needs an ID or memory device: `OI-AUDIOHW-07`. Not built |
| ID / authentication | None: no module UID [NP-HW-AUDIO-001 §2] | See calibration store |

- EMC: the cup sits "beside the temporal EEG sites", which is why active or clocked parts are kept out of it. A PDM microphone would add a clock "of the order of a megahertz" there and be a new source for NP-EMC-CAV-001 [NP-HW-AUDIO-001 §3 REQ-AUDIO-04a, §6.4.6]
- Active noise cancelling is excluded: the driver plays no anti-noise and the microphone closes no loop [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-14]

### 4. Mechanics

| Item | On record | Status |
|---|---|---|
| Cup body and ear-pad geometry, clamping force, mass, centre of mass | not specified; "its mass is nowhere stated" | OPEN `OI-AUDIOHW-05` [NP-HW-AUDIO-001 §7, §8] |
| Driver envelope | not specified (40 mm retired) | OPEN `OI-AUDIOHW-04` [NP-HW-AUDIO-001 §3 REQ-AUDIO-02] |
| Bayonet | Aluminium. Reason: "plastic detent flattens at 500-1,000 cycles; metal-to-metal rated for device lifetime". Geometry, torque, cycle rating not specified. User-removable. Pinch or entrapment is a candidate hazard | Material decided; rest OPEN `OI-AUDIOHW-05` [NP-HW-AUDIO-001 §2, §3 REQ-AUDIO-06, §7, §8] |
| Mesh frame | Snap-in, no tools, replaced as a pair; user "pops out, rinses, reinserts or replaces" | Decided; dimensions OPEN [NP-HW-AUDIO-001 §3 REQ-AUDIO-05; docs/reference/durability-maintenance.md line 42] |
| Microphone position | Front (ear-side) acoustic volume. Ear side of the mesh is only a **condition** serving the `OI-ACC-05` candidate, not a requirement | Exact position OPEN `OI-AUDIOHW-09` [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-14, §6.4, §6.4.7] |
| Venting | "The foam seal is the dominant leak from the front volume"; any vent is sized so the seal measurement still resolves the foam; a fully open-back cup does not comply | Decided as a rule; vent size OPEN `OI-AUDIOHW-04` [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-16] |
| Bone element location | Mastoid, on a silicone isolator, needs head contact, usable only while worn. The 40 Hz vibrotactile pad moves off the mastoid and its anchor boss is relocated (`OI-TSHELL2-09`) | Location decided 2026-12-08; contact force and area not specified [NP-HW-AUDIO-001 §2, §3 REQ-AUDIO-03, -10] |
| Materials in skin contact | Ear pad and isolator materials and biocompatibility basis not specified; prolonged skin contact | OPEN `OI-AUDIOHW-06` [NP-HW-AUDIO-001 §8] |
| Foam wear mechanism | Compression set under wear. Function judged is loss of seal (bass level, passive isolation); threshold to be a seal loss in dB | Threshold is a placeholder, 150 sessions, until `OI-ACC-04` [NP-HW-AUDIO-001 §6.1] |
| Ingress, cable bend and strain | not specified | cable and strain relief OPEN `OI-AUDIOHW-07`; ingress has no item [NP-HW-AUDIO-001 §8] |
| Cleaning | Mesh: rinse, brush in box. Cup and pad: not specified | [NP-HW-AUDIO-001 §3 REQ-AUDIO-08; docs/reference/durability-maintenance.md line 42] |
| Factory fixture | Each cup must mount on an ear simulator fixture "as worn" with its best seal | Method decided; simulator standard for a circumaural cup OPEN `OI-AUDIOHW-11` [NP-HW-AUDIO-001 §5.3 REQ-AUDIO-22] |
| Tiles around the ear | Audio cups are "not cranial-tiled and never enter the socket map" | Decided [NP-HW-AUDIO-001 §1] |

### 5. Safety limits and interlocks

**No safety-MCU line exists for audio, deliberately.** Every limit is enforced by the compiler (app) and the Class B hub driver only [NP-HW-AUDIO-001 §5, §3.1 REQ-AUDIO-19].

| Limit | Value | Enforced by | Built? |
|---|---|---|---|
| Planar level at the ear | ≤ **85 dB SPL**, absolute, refused never clamped; a level ceiling only, no dose model | Compiler and hub driver (`NP_AUDIO_MAX_LEVEL_HALF_DB` = 170) | Command check built; delivered level never measured (`OI-AUDIOHW-11`) [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-19, §5.1; firmware/hub_control/include/np_hub_config.h line 168] |
| Command guard band | C = 85 − M, M ≥ m1 + m2 + m3 added arithmetically; sizes open (`UC-133`). At M = 0 today "no unit can be released on it" | Compiler and hub driver | Not built [NP-HW-AUDIO-001 §5.3 REQ-AUDIO-23] |
| Tone frequency | ≤ **1,000 Hz** for carrier, and carrier plus beat or pulse rate; confirmed "for now" | Validator, compiler, hub driver | Built 2026-11-13 [NP-HW-AUDIO-001 §5.3 REQ-AUDIO-25] |
| Noise | 20 Hz to 20 kHz, 12 dB crest, 85 dB SPL unweighted over the band | Hub generation and output stage | Not stated as built; standards texts not read (`OI-AUDIOHW-12`) [NP-HW-AUDIO-001 §5.3 REQ-AUDIO-26] |
| Bone level | L_F,max(f) = RETVFL_mastoid(f) + (85 − RETSPL_air(f)), dB re 1 µN on an IEC 60318-6 artificial mastoid. **Figure not specified** | Compiler and hub driver, by refusal | Not buildable until `OI-AUDIOHW-13` [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-21, §5.2] |
| Both paths together | Refuse when 20·log10(10^(HL_planar/20) + 10^(HL_bone/20)) > 85 dB HL; decided 2026-11-12 | Compiler and hub driver | Not built [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-21(e)] |
| Isochronic command | Rate 0 refused; duty in (0, 100 %]; ramp ≤ half the on-time; all four shape fields stated | Compiler and hub driver | Built in the hub limit check and driver [NP-HW-AUDIO-001 §5.3 REQ-AUDIO-27, -30; firmware/hub_control/include/np_cmd_limits.h line 176 onward] |
| Missing or corrupt calibration | The planar path refuses to output, "never a datasheet default" | Hub | Not built [NP-HW-AUDIO-001 §5.3 REQ-AUDIO-24(b)] |
| Raw microphone audio | Cannot be stored, logged, streamed or transmitted, by structure: unpowered outside the window, buffer reduced and cleared in the same call | Hub hardware and firmware | Not built `OI-AUDIOHW-10` [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-15] |
| Scope guard | Adding an electrode, LED or coil to the cup is a Class C change needing a safety-MCU enable | Design rule | n/a [NP-HW-AUDIO-001 §5 REQ-AUDIO-12] |

- Candidate hazards listed, not analysed (`OI-RISK2-02`): overexposure on either path, probe tone, wrong or third-party mesh, undetected fouling, bayonet failure or pinch, pad dermatitis, mass and centre of mass [NP-HW-AUDIO-001 §7]
- Mesh "40 dB RF" is an unmeasured, unaudited figure on a user-replaceable part; do not design to it (`OI-AUDIOHW-03`) [NP-HW-AUDIO-001 §6.3]

### 6. Readiness

| | Verdict | Blockers |
|---|---|---|
| (a) Schematic | **Cup: partly** (passive transducers plus microphone only, topology decided). **Hub audio section: no** | `OI-AUDIOHW-04` (driver and element impedance, voltage), `-07` (connector, conductors), `-09` (microphone type), `-14` (hub stage, codec) [NP-HW-AUDIO-001 §3 REQ-AUDIO-04a, §8, §9] |
| (b) PCB | **No.** No cup PCB is specified; whether one is needed (microphone, ID) is not stated | `OI-AUDIOHW-04`, `-05`, `-07`, `-09`, `-14` [NP-HW-AUDIO-001 §8, §9] |
| (c) CAD | **No** ("No geometry exists for A11 anywhere") | `OI-AUDIOHW-05` (body, pad, bayonet, force, mass), `-04` (driver envelope), `-03` (mesh), `-06` (materials), `-09` (microphone position), `-07` (cable exit); relocated pad boss `OI-TSHELL2-09` [NP-HW-AUDIO-001 §2, §8] |

- FAI: F1 fails (DRAFT), F2 fails (no dimension), F3 not assessable, F4 fails (no hazard analysis; `OI-RISK2-02` is unblocked) [NP-HW-AUDIO-001 §8.1]

#### A11 selection package (NP-HW-AUDIO-001 §8.2)
T1 and T2 (a change lands on both tiers, `REQ-UPG-03`). Source: NP-HW-AUDIO-001 Rev 32 (2026-12-15), DRAFT "requirements-grade", lines 776-1320 (§8.2, §9, §11). Lines 1-775 are in audio-1.
**No part, class, margin, distortion limit or stray-field limit is selected anywhere; every `SEL-` row below is a parameter to be fixed, not a requirement.** [NP-HW-AUDIO-001 §8.2, §8.2.2]

#### (a) Requirements table

**Already bound (figures a design can use now)**

| Item | Value | Status | Cite |
|---|---|---|---|
| Planar class | Over-ear planar magnetic, one per side. Size **not fixed** (40 mm retired 2026-11-15); off-the-shelf preferred where it meets the specs | decided (class locked) | [§8.2.7 I; `REQ-AUDIO-02`] |
| Planar level ceiling | 85 dB SPL at the ear, unweighted, refused not clamped | decided | [`REQ-AUDIO-19`; §9 OI-AUDIOHW-01] |
| Command ceiling | C = 85 − M; M ≥ m1 + m2 + m3 (simulator chain, table, drift), added arithmetically. M has no size; the shipped 85 is a "zero-margin stand-in" and no unit can be released on it | rule decided, M OPEN (OI-AUDIOHW-11, UC-133) | [`REQ-AUDIO-23`] |
| Planar tone upper bound | 1,000 Hz for `carrier_hz` and for carrier + beat or pulse rate | decided "for now"; built in compiler and hub driver | [`REQ-AUDIO-25`; §11 Rev 14] |
| Planar tone lower bound | none: "no fixed floor on the carrier band, for now" | decided 2026-11-10 | [§8.2.7 E] |
| Noise band (pink, brown; planar path only) | 20 Hz to 20 kHz, level unweighted over that band | decided 2026-11-13; source unverified (UC-183) | [`REQ-AUDIO-26`; §8.2.7 F, G] |
| Noise crest factor | 12 dB peak to rms. The hub output stage must pass peaks 12 dB above commanded rms unclipped at every level up to the ceiling | decided; sourced for pink only, brown has no source (UC-183) | [`REQ-AUDIO-26`; §8.2.7 B] |
| Peak at ceiling | 97 dB SPL equivalent (85 + 12) | computed, "not a limit" | [§8.2.7 G] |
| Bone class | Piezoelectric on a silicone isolator at the mastoid, one per side | bound, but **reopened as pending** (OI-AUDIOHW-15) | [`REQ-AUDIO-03`; §8.2.5] |
| Bone level ceiling | L_F,max(f) = RETVFL_mastoid(f) + (85 − RETSPL_air(f)), dB re 1 µN on an IEC 60318-6 coupler | rule decided, **figure not computed** (OI-AUDIOHW-13 part 1) | [`REQ-AUDIO-21`] |
| Both paths playing | refuse when 20·log10(10^(HL_planar/20) + 10^(HL_bone/20)) > 85 dB HL | decided 2026-11-12, not built | [`REQ-AUDIO-21`(e); §9 OI-AUDIOHW-13] |
| Path independence | bone and planar may not share one channel | decided | [`REQ-AUDIO-11`; §8.2.4 Q4] |
| Amplifier location | all in the hub, including any piezo high-voltage stage; the cup holds "no amplifier, converter, clock or switching stage" | decided 2026-11-09; reopened only by the principal if the cable cannot carry the planar current | [`REQ-AUDIO-04a`] |
| Microphone | one per cup, front (ear-side) volume, measurement only, no anti-noise. No part, type or sensitivity | function decided; part OPEN (OI-AUDIOHW-09) | [`REQ-AUDIO-14`; §9] |
| Seal | the foam seal is the dominant leak; no fully open-back cup. Tolerable vent size not specified | decided; vent OPEN (OI-AUDIOHW-04) | [`REQ-AUDIO-16`; §8.2.2 SEL-P07] |

**Derived relations (symbols are measured or vendor values)**
- D1 planar drive: V85(f) = 10^((85 − S(f))/20) V rms, S = dB SPL per V rms at the ear, in the cup, mesh fitted, worst allowed seal. Clean drive needed ≥ V85 · 10^(H_P/20), H_P = H_tol + H_seal + H_crest; current = voltage / |Z(f)|. H_tol and H_seal **not set**; for noise H_crest can use the decided 12 dB. [§8.2.2 D1; §8.2.7 D.3]
- D2 planar band: [f_c − b, f_c + b] for every carrier f_c and beat b. Computed at the 440 Hz carrier: 340-540 Hz (b = 100), 400-480 Hz (b = 40). Noise adds 20 Hz-20 kHz. [§8.2.2 D2; `REQ-AUDIO-26`]
- D3 bone force: at least L_F,max(f_c) + H_B dB re 1 µN, on an IEC 60318-6 artificial mastoid at running static force; F = 10^(L/20) µN; V_B = F_req / K_F. H_B **not set**. [§8.2.2 D3]
- D4 bone band: the authorable carrier range, plus 150-880 Hz if the zone announcement stays (OI-FWHUB-18). The drive must pass a 0.067-0.117 Hz breathing envelope (4-7 breaths/min) "without a DC term reaching the element". [§8.2.2 D4; §8.2.1]

**Planar driver (A11.1): parameters to fix. No value is set in any row.**

| ID | Must specify | Status of the number | Cite |
|---|---|---|---|
| SEL-P01 | Impedance magnitude and phase over D2, unit and temperature spread (the fouling check needs this baseline) | not specified | [§8.2.2] |
| SEL-P02 | Sensitivity at the ear, dB SPL per V and per mW, at each shipped carrier, mesh on, worst seal | not specified | [§8.2.2] |
| SEL-P03 | Response over D2 with tolerance; left-right match in level and phase at the carrier | match tolerance "not set" | [§8.2.2] |
| SEL-P04 | THD at 85 dB SPL at each carrier and band edge | limit "not set" | [§8.2.2] |
| SEL-P05 | Max continuous and peak V, W, A; damage threshold; thermal limit in the cup | not specified; whether a hardware limit is needed is OI-AUDIOHW-12 | [§8.2.2] |
| SEL-P06 | Linear excursion and low-frequency output at 85 dB SPL in pink and brown noise | not specified; band and crest now fixed | [§8.2.2; `REQ-AUDIO-26`] |
| SEL-P07 | Back-wave treatment, rear acoustic resistance and compliance | not specified | [§8.2.2] |
| SEL-P08 | Mesh insertion loss at the carrier, clean and fouled | not specified | [§8.2.2] |
| SEL-P09 | Static stray field versus distance, on axis, at temporal EEG sites, L2 mu-metal and fluxgate positions | limit "not set", to be derived by EMC | [§8.2.2] |
| SEL-P10 | Audio-frequency electric and magnetic emission; class D edges. The 440 Hz carrier is above the Nyquist rate of the 500 Hz ADS1299 sampling | alias behaviour unanswered, "an EMC question" | [§8.2.2] |
| SEL-P11 | Mass, centre of mass, frame outer size and thickness | no budget exists (OI-AUDIOHW-05) | [§8.2.2] |
| SEL-P12 | Sensitivity drift over temperature, humidity, sweat, life; how monitored | not specified | [§8.2.2] |
| SEL-P13 | Terminals, conductor gauge, polarity, strain relief | fixed with OI-AUDIOHW-07 | [§8.2.2] |

**Bone element (A11.2): parameters to fix. No value is set in any row.**

| ID | Must specify | Status of the number | Cite |
|---|---|---|---|
| SEL-B01 | Construction (bimorph, stack, diaphragm-coupled) and coupling to the isolator | not specified | [§8.2.2] |
| SEL-B02 | Force per volt K_F(f), µN/V, IEC 60318-6, at running static force, over D4 | not specified; must be measured at 200 and 440 Hz | [§8.2.2; §8.2.4 rec. 4] |
| SEL-B03 | Max clean force level and THD at each carrier | limit "not set"; same measurement | [§8.2.2] |
| SEL-B04 | Static contact force and area of the above; K_F versus static force | force from the clamp, OI-AUDIOHW-05 | [§8.2.2] |
| SEL-B05 | Resonance free and loaded, Q, relative to carriers | not specified | [§8.2.2] |
| SEL-B06 | Capacitance, dissipation factor, max peak drive voltage, tolerated DC bias | not specified | [§8.2.2] |
| SEL-B07 | Dielectric withstand and leakage, isolator and housing | patient-leakage limit "not read here" | [§8.2.2] |
| SEL-B08 | Isolator Shore durometer, thickness, loss factor | "not set" (material OI-AUDIOHW-06) | [§8.2.2] |
| SEL-B09 | Mass, mounting, contact pressure on the mastoid | pressure limit "not in the record" | [§8.2.2] |
| SEL-B10 | Airborne sound radiated into the cup at the force ceiling | not specified | [§8.2.2] |
| SEL-B11 | Electric field (and magnetic, for an EM class) near the `A1`/`A2` reference pads and temporal sites | not specified | [§8.2.2] |
| SEL-B12 | Lead termination, fatigue, K_F drift | not specified | [§8.2.2] |

**Microphone and amplifier: the package has no `SEL-` table for either.**
- Microphone: only the analogue-or-PDM choice, one codec input per cup, conductors, position in the front volume, and whether it sits on the ear side of the mesh are named. Sensitivity, noise, package: not specified. [§9 OI-AUDIOHW-09; §8.2.4 Q3]
- Amplifier and codec: class, rail, power, codec part, channel count, protection: not specified. "`NP-HW-HUB-001` has no audio section." Needs listed: planar current over the cable, piezo HV stage and its isolation, at least 2 planar + 1 or 2 bone channels, 85 dB SPL headroom unclipped, EMC on the hub PCB. [§8.2.1; §9 OI-AUDIOHW-14]
- Level map: each HAL conversion rounds toward lower output; a missing or corrupt calibration table means the planar path refuses to output. Not built. [`REQ-AUDIO-23`(c), `REQ-AUDIO-24`(b); §9 OI-AUDIOHW-11]

#### (b) Candidate classes and named parts
**No candidate is named as such; the record lists leads and comparison products.** Except the B81 sheet and SMPTE ST 2095-1 (read in full), values are search-result summaries, "a lead to check", not datasheet values. [§8.2.3; §8.2.7]

**Over-ear class**

| Class | Evidence | Fit or fail | Cite |
|---|---|---|---|
| Planar magnetic | Low impedance, low sensitivity, "needs current rather than voltage", impedance nearly flat; heavier; larger stray field; open back common, closed back needs deliberate damping | **Locked class.** Fits on bandwidth; mass, stray field and `REQ-AUDIO-16` back-wave unproven | [§8.2.3 A] |
| Dynamic | Lighter, smaller field source; published 40 mm parts 15 Hz-28 kHz (M-Audio HDH40), 10 Hz-22 kHz (BL-40 Pro), 10 Hz-35 kHz (Behringer BH40) | Covers the band; excluded because it reopens CLAUDE.md §3 modality 7 | [§8.2.3 A; §8.2.7 F] |
| Balanced armature | Very small, weak at strong bass, in-ear class | Least likely to carry brown noise; also reopens §3 | [§8.2.3 A; §8.2.7 F] |

**Planar products cited (finished headphones, not components; manufacturer claims)**

| Product | Figures | Meaning | Cite |
|---|---|---|---|
| QUAD ERA-1 | 10 Hz-40 kHz; ≤ 0.2 % THD at 1 kHz and 100 dB | bandwidth ample | [§8.2.7 C] |
| HiFiMAN HE400se, Audeze LCD1 | 20 Hz-20 kHz | bandwidth ample | [§8.2.7 C] |
| Sundara | 6 Hz-75 kHz | bandwidth ample | [§8.2.7 C] |
| Group (attribution per product not given) | about 91-96 dB/mW at 20-40 Ω | "Illustration only": 94 dB/mW at 25 Ω gives 85 dB with about 0.13 mW, about 2 mA (computed); cable current concern "small for a part like this". Excludes the 12 dB crest, cup, mesh and seal | [§8.2.7 C] |
| Oppo PM-1 (54 mm class) | dip near 400 Hz at a driver resonance (Stereophile measurement) | warning: a planar resonance near 440 Hz is possible; request response at 340-540 Hz | [§8.2.7 C] |
| Any 40 mm planar component | none found | superseded: search is now any size | [§8.2.7 H, I] |
| Any OEM planar driver sold as a part | "not established" | whether one can be bought other than inside a headphone is open | [§8.2.7 I] |

**Bone class**

| Class | Evidence | Fit or fail | Cite |
|---|---|---|---|
| Piezo (bound) | Resonance reported about 1 kHz or higher (US 8,107,646), weak below; needs higher voltage at low frequency; capacitive load; no magnet; small and light. One 2024 actuator reached 75 dB re 1 µN, called too low (different metric from the B71's). Flextensional patent claims near-constant force 250 Hz-8 kHz (claim only) | "The bound class and the shipped bone content meet where piezo is weakest." Not a finding that it fails. **No element datasheet found** | [§8.2.3 B; §8.2.7 C, H] |
| Electromagnetic (B71, B81) | About 120-128 dB peak force level 500-2,000 Hz, B81 about 5 dB higher; tone bursts reproduced only down to about 400 Hz; output falls above 6-8 kHz; B250 better at low frequency. Coil, high current, EMI-susceptible, magnet beside `A1`/`A2` | Evaluated in parallel (OI-AUDIOHW-15); would change `REQ-AUDIO-03` | [§8.2.3 B; §8.2.7 C; §9] |
| Balanced-armature-type | Lower resonance and distortion claimed in patents; no size or datasheet | Same reopening | [§8.2.3 B; §8.2.7 H] |

**Radioear B81 (item 8506737), the only datasheet read in full. "A lead, not a candidate"** [§8.2.7 H, all rows]

| Quantity | Vendor value | Condition |
|---|---|---|
| Sensitivity | 119 dB re 1 µN | 1 V rms, 1 kHz |
| THD | 1.1 % | 1 V rms, 1 kHz |
| Impedance | 12.5 Ω | 1 kHz |
| Mass | 20 g | |
| Outline | 16 H × 31.7 L × 18.2 W mm | the drawing also shows 37.7 mm; "not resolved" |
| Method | B&K 4930, 5.4 N static | whether the 4930 meets IEC 60318-6 is OI-AUDIOHW-12 |
| Max output, 250 Hz | median 48 dB HL | can be raised 5-20 dB within 5.5 % THD or 6 V rms |
| Force level (eye-read) | about 98 dB at 100 Hz, peak about 125 near 400 Hz | approximate |
| THD at max output (eye-read) | about 8 % at 125-160 Hz, about 2 % by 315 Hz, 1-1.5 % from about 500 Hz | approximate |

- Not shown by the sheet: wearable fitness, output at the bone ceiling, or a `SEL-B02`/`B03` result. [§8.2.7 H]
- The sheet's mastoid thresholds (250 Hz 67.0, 315 Hz 64.0, 400 Hz 61.0, 500 Hz 58.0, 630 Hz 52.5 dB re 1 µN; ANSI S3.6-2010) are "applied nowhere"; do not compute a ceiling from them. [§8.2.7 H; UC-187]
- Vendor request list, ready to send once candidates exist: §8.2.6 (planar, bone, and raw IEC 60318-4 / 60318-6 curves with lot spread). [§8.2.6]

#### (c) Interface questions the selection forces

| # | Question | State | Cite |
|---|---|---|---|
| Q1 | Amplifier location | DECIDED: all in the hub | [`REQ-AUDIO-04a`; §8.2.4] |
| Q2 | Cable conductors | OPEN: planar pair per ear; 1 or 2 bone conductors; mic signal, bias, return per cup (analogue) or clock and data (PDM); shield. Total "not counted here". Crosstalk between mic and loaded planar line is a reasoned case | [§8.2.4 Q2; OI-AUDIOHW-07] |
| Q3 | Microphone type | OPEN; recommended analogue. PDM clock is of the order of 1 MHz beside temporal EEG sites | [§8.2.4 Q3, rec. 3; OI-AUDIOHW-09] |
| Q4 | Codec channels | OPEN: ≥ 2 planar + 1 or 2 bone out; one mic input per cup | [§8.2.4 Q4; §9 OI-AUDIOHW-09, -14] |
| Q5 | Hardware limit behind 85 dB | OPEN; the ceiling is Class B code alone today | [§8.2.4 Q5; OI-AUDIOHW-12] |
| Q6 | Tier landing | cup connector and conductor changes land on both tiers | [§8.2.4 Q6; `REQ-UPG-03`] |

- HAL shape: `np_mod_audio_hal_bone_set(freq_hz, level_half_db)`, one tone and one level, so "one mono bone drive feeding both elements is the shipped behaviour"; separate left and right bone drive is not stated. [§8.2.1 gap 3]
- Both planar channels must come from one sample clock: separate clocks would turn a 0.1 Hz carrier mismatch into 5 % of a 2 Hz beat. This is "a consideration, not a requirement". [§8.2.7 E]
- Firmware assumes SAI1/SAI2 planar and SAI3 bone. [§8.2.1; firmware/zone_announce/include/np_zone_announce_config.h:70]
- Zone-announce bone tones: 150, 200, 440, 880 Hz, 8 kHz, 16-bit mono, −6 dBFS; output is tri-stated at stop to avoid DC bias through the piezo (OI-ZA-04). [np_zone_announce_config.h:75-102; np_zone_announce.h:151]

#### (d) Awaiting the principal
1. The choice of any planar or bone part. The vendor search comes first (decided 2026-11-12); no candidate exists yet. [§8.2.5; §9 OI-AUDIOHW-04]
2. Bone class after `SEL-B02`/`B03` are measured on each class at 200 and 440 Hz: keep piezo, change class, or restrict the bone carrier range. None chosen. [§9 OI-AUDIOHW-15]
3. Whether the bone element is driven per side or mono, i.e. 3 or 4 output channels (gap 3). [§8.2.1; §8.2.5]
4. Scope of the 1,000 Hz bound toward the bone path, listed as still open on 2026-11-12. [§8.2.5]
5. Isochronic duty cycle and edge ramp basis; whether the edge curve is acceptable. [§9 OI-AUDIOHW-18; UC-228]
6. Creator key rotation and revocation (software only). [§9 OI-AUDIOHW-20]
7. Class B ceiling alone or a hardware limit, and calibration record signed or CRC-bound: ISO 14971 decisions (OI-RISK2-02). [§9 OI-AUDIOHW-11, -12]
8. Recommendations 3-5 of §8.2.4 are recorded as "awaiting the principal". Of rec. 5, the carrier floor and the noise band have since been decided. [§8.2.4; §8.2.7 E, G]

#### (e) Bounds that size the parts

| Bound | Value | Status | Cite |
|---|---|---|---|
| Shipped carrier | 440 Hz in all 13 predefined uses; app default 200 Hz | verified | [protocols/predefined/*.npps; common/npps/fields.json:98] |
| Shipped beats and pulse rates | binaural 6, 10, 20, 40 Hz; isochronic 6, 8, 20, 40 Hz | verified | [protocols/predefined/*.npps] |
| Shipped levels | 60 to 75 dB SPL (authored `volume`) | "provisional dB SPL (UC-066)" in the files; under the ceiling | [protocols/predefined/*.npps] |
| Highest planar tone | 1,000 Hz including beat | decided | [`REQ-AUDIO-25`] |
| Binaural usefulness | beats heard up to about 1 kHz, best near 400 Hz, separation about 30-40 Hz | literature, via summaries | [§8.2.7 A] |
| Isochronic carrier in studies | 10 kHz (mouse, patent summary); 160 Hz (human, Methods read, level not stated) | first is refused by `REQ-AUDIO-25`; bound kept 2026-11-13 | [§8.2.7 A, D] |
| Noise | 20 Hz-20 kHz, 12 dB crest, 97 dB SPL peak | decided / computed | [§8.2.7 G] |
| A-weighting versus unweighted | pink −2.9, brown −12.8, white −2.0 dB; −4.1 dB at 440 Hz; +1.27 dB at 2.5 kHz | computed, formula from memory (OI-AUDIOHW-12) | [§8.2.7 B] |
| Noise levels in studies | about 40-60 dB SPL | summaries | [§8.2.7 B] |
| Bone tones | carrier (200, 440 Hz); 150-880 Hz announcements | code | [§8.2.1] |
| Bone practical floor | EM about 400 Hz; piezo weak below 1 kHz | evidence, "not chosen here" | [§8.2.7 D.1] |
| Pulse shapes shipped | sine (duty 100 %, ramp 50 %, raised cosine), square (50 %, 0 ms hard edge), triangle (100 %, 50 %, linear) | shipped, no source (UC-249) | [protocols/predefined/00-pulse-shapes.npps; completed-decisions.md:917] |
| What binds planar size | mass, stray field, cup envelope and front volume, and room for mic, mesh frame, foam, bayonet | no figure for any | [§8.2.7 I] |

## A12 Intranasal bilateral Y-probe and hygiene sleeve (T1)

Source: `docs/np_hw_nasal_001.md` (NP-HW-NASAL-001 Rev 7, 2026-12-15). Status DRAFT, requirements-grade: "No probe geometry, no emitter selection and no mucosal exposure limit exist". [NP-HW-NASAL-001 header]
T1 shipping modality; also carries over to T2 on the same accessory port. [NP-HW-NASAL-001 preamble; NP-REG-UPG-001 REQ-UPG-03]

### 1. Parts list

| Part | Qty | Part number / class | Package | Status | Cite |
|---|---|---|---|---|---|
| A12.1 probe tips | 2 (one per nostril) | each carries 660 nm + 808–830 nm | not specified | wavelengths decided; geometry OPEN (OI-NASAL-09) | [NP-HW-NASAL-001 §2, REQ-NASAL-04] |
| 660 nm emitter | at least 1 per tip (inference); count not specified | not specified | not specified | OPEN (OI-NASAL-06, with OI-HEXTILE-02) | [NP-HW-NASAL-001 §8, §9] |
| 808–830 nm emitter | at least 1 per tip (inference); count not specified | not specified | not specified | OPEN (OI-NASAL-06) | [NP-HW-NASAL-001 §8, §9] |
| Photodiode (contact and dose) | 1 per probe | not specified; no responsivity | not specified | topology decided, sufficiency OPEN (OI-NASAL-03) | [NP-HW-NASAL-001 §2 A12.4, §5.3, REQ-NASAL-06] |
| Reference LED | at the probe base; count not specified | not specified; wavelength not specified | not specified | topology decided, part not selected | [NP-HW-NASAL-001 §2 A12.4, REQ-NASAL-06] |
| Temperature sensor | 0: "The probe has no NTC" | none | none | absence is a BLOCKING finding (OI-NASAL-02) | [NP-HW-NASAL-001 §5.2] |
| A12.2 Y-junction body | 1 | silicone over-mould | not applicable | material decided, OD and wall OPEN (OI-NASAL-09) | [NP-HW-NASAL-001 §2, REQ-NASAL-08] |
| A12.3 depth-stop rings | 3 sizes: 15 / 20 / 25 mm; quantity per size (one or a pair) not specified | silicone over-moulded, wear-resistant | not applicable | depths decided; retention, stop strength, tolerance OPEN (OI-NASAL-05) | [NP-HW-NASAL-001 §2, REQ-NASAL-05] |
| A12.5 authentication contacts | not specified | optical code + pogo-pin resistive sleeve ID; no NFC, no RF | not specified | scheme decided; code format and per-unit identity OPEN (OI-NASAL-04) | [NP-HW-NASAL-001 §2, REQ-NASAL-07] |
| Optical-code reader | not specified | no reader part or emitter/detector is named | not specified | not specified | [NP-HW-NASAL-001 §2 A12.5] |
| A12.6 hygiene sleeve | consumable, single use, 30-pack | material, fit, barrier property and code format not specified | not applicable | separately manufactured artifact with its own supplier and inspection (REQ-NASAL-01); OPEN (OI-NASAL-03, -04) | [NP-HW-NASAL-001 §2, §6.1] |
| A12.7 cable and hub connector | 1 | "Nothing selected" | not specified | OPEN (OI-NASAL-07) | [NP-HW-NASAL-001 §2, §8] |

### 2. Electrical interface

- Connects to the hub accessory port. Connector, pin count, pinout, cable, voltage and current: not specified. The gap is shared with A11, A13, A14 ("Worth deciding once"). OPEN, OI-NASAL-07. [NP-HW-NASAL-001 §8, §9]
- "No document specifies the accessory port electrically: no supply voltage, current limit, pin count or connector". The "existing 500mA capability" figure elsewhere is UNVERIFIED-SOURCE. [docs/status/unjustified-choices.md UC-261]
- The hub board document NP-HW-HUB-001 Rev 13 contains no text on the probe or on an accessory port, though NASAL-001 §1 assigns it the probe's "optical drive electronics (artifact A9)". Verified by search. [NP-HW-NASAL-001 §1; docs/np_hw_hub_001.md, grep "nasal", "accessory port": 0 hits]
- Pogo pins in this accessory are the sleeve-to-probe ID contacts; nothing says they are the probe-to-hub connector. [NP-HW-NASAL-001 §2 A12.5, A12.7]

Functions that need a conductor or multiplex (no netlist exists; this list is derived from the HAL):

| Function | Direction | Electrical values | Firmware handle | Cite |
|---|---|---|---|---|
| Left 660, left 808, right 660, right 808 drive (4 channels) | hub to probe | current and voltage not specified; 8-bit "uncalibrated" registers `cur_660`, `cur_808` | `np_mod_ins_hal_pwm_set(side, cur_660, cur_808, freq_code, duty)`, `np_mod_ins_hal_pwm_stop(side)` (OI-INS-03, -04) | [NP-HW-NASAL-001 §4, §5.2; firmware/hub_control/modules/np_mod_intranasal.c] |
| PD dose signal, left and right, read per wavelength | probe to hub | 16-bit result; full scale, bandwidth and responsivity not specified | `np_mod_ins_hal_pd_read(side, wl)` returns `uint16_t` (OI-INS-05) | [NP-HW-NASAL-001 §4] |
| PD contact confirmation | probe to hub | one `bool`, not per side; threshold not specified | `np_mod_ins_hal_pd_contact()` (OI-INS-02) | [NP-HW-NASAL-001 §4; firmware/platform/include/np_sw02_platform_hal.h:305] |
| Sleeve authentication | probe to hub | one `bool`, not per side; resistance values and optical code not specified | `np_mod_ins_hal_auth_check()` (OI-INS-01) | [NP-HW-NASAL-001 §4, §6.2] |
| Reference LED drive | hub to probe | not specified | no HAL entry point exists for it | [firmware/platform/include/np_sw02_platform_hal.h:299-310] |

Firmware identifiers:
- Hub slot 9 (`NP_HUB_SLOT_INTRANASAL`), module type `0x03`. [NP-HW-NASAL-001 §4]
- Command block, 5 bytes in order: `side` (0 bilateral, 1 left, 2 right), `freq_code`, `duty`, `cur_660`, `cur_808`. [firmware/hub_control/include/np_hub_types.h:420-426; np_hub_config.h:221-224]
- HAL `side` differs from the command `side`: 0 left, 1 right. [firmware/platform/include/np_sw02_platform_hal.h:300-303]
- Safety enable bit 9 `NP_SAFETY_EN_INTRANASAL`, realised on safety MCU PB4, active low, open drain, external pull-up holds it off (granted writes 0, default 1). [NP-HW-NASAL-001 §4; firmware/safety_mcu/include/np_safety_config.h:97, 124-125; include/np_safety_hal.h:300-306; src/np_gpio_mgr.c:36, 66-67]
- One enable covers both sides and both wavelengths. [firmware/safety_mcu/src/np_gpio_mgr.c:66-67]
- Accessory poll 500 ms; `detect()` needs authentication and PD contact both true, so sensing must work before the stimulation enable is granted (inference). [NP-HW-NASAL-001 §4; np_mod_intranasal.c `np_mod_intranasal_detect`]
- Pulse frequency: 0 (CW) or a whole-Hz value; the former 0.5–100 Hz range is a default, not a limit. [NP-NPPS-REF-001 §4.2]
- Duty 1–25 %; register max `0x32` = 25 %. CW is refused until OI-HEXTILE-31. [NP-HW-NASAL-001 REQ-NASAL-11; NP-NPPS-REF-001 §4.2]
- Protocols state irradiance in mW/cm² at one wavelength per block (the example is 60 mW/cm²); 1064 nm is refused. No calibration from mW/cm² to the drive register is stated. [NP-NPPS-REF-001 §4.2; NP-HW-NASAL-001 §5.2 item 1]

### 3. Circuit blocks needed

| Block | Required performance on record | Status | Cite |
|---|---|---|---|
| 4-channel LED driver (2 sides x 2 wavelengths), PWM, 8-bit current set, independent stop per side | peak current, compliance voltage, rise time, accuracy: not specified | HAL unimplemented (OI-INS-03, -04) | [NP-HW-NASAL-001 §4, REQ-NASAL-04, REQ-NASAL-13] |
| Hardware enable gating of all emitters by PB4 (active low) | gate or load-switch circuit and pull state: not specified | firmware bit built; circuit not specified | [NP-HW-NASAL-001 §5.1; np_gpio_mgr.c:66] |
| Photodiode front end and ADC, 2 PDs, wavelength-separated readings | gain, bandwidth, dark offset, sample timing: not specified; needed for "real-time J/cm² dose metering" | OPEN (OI-NASAL-03) | [NP-HW-NASAL-001 §4, §5.3] |
| Reference-LED drive, to separate PD drift from emitter drift | not specified | no HAL, no circuit | [NP-HW-NASAL-001 §5.3; np_sw02_platform_hal.h:299-310] |
| Tissue-contact detection from the PD | threshold and ambient rejection: not specified | unimplemented (OI-INS-02) | [NP-HW-NASAL-001 §4, REQ-NASAL-10] |
| Sleeve ID: resistive reader through pogo pins | resistance set, tolerance, ADC: not specified | unimplemented (OI-INS-01); scope OPEN (OI-NASAL-04) | [NP-HW-NASAL-001 §6.2] |
| Sleeve ID: optical code reader | not specified | as above | [NP-HW-NASAL-001 §2 A12.5] |
| Temperature sensing at the tip | none in the design; required before any thermal limit can be enforced | OPEN, BLOCKING (OI-NASAL-02) | [NP-HW-NASAL-001 §5.2 item 2] |
| Probe identity (separate from sleeve ID), calibration storage | not specified; "no calibration path" | not specified | [NP-HW-NASAL-001 §2 A12.4] |
| Supply rails, ESD, port EMI filter | accessory-port filters are EMF Layer 5, target 30–50 dB; everything else not specified | design target | [docs/reference/hardware-detail.md:78] |

### 4. Mechanics

- Insertion depths 15 / 20 / 25 mm, user-selected. Tolerances not specified. No sensor or protocol field reports which ring is fitted. [NP-HW-NASAL-001 §2.1, REQ-NASAL-05]
- The ring is "a hard stop, not a guide": no insertion beyond nominal depth under any hand force, and no detachment in the nostril. Forces not specified (OI-NASAL-05). [NP-HW-NASAL-001 REQ-NASAL-02]
- Minimum bend radius 20 mm, marked on the probe shaft. [docs/reference/durability-maintenance.md:37]
- Y-junction: silicone over-mould for impact protection; "Y-probe dropped probe-first fractures junction". No drop, fatigue or cycle requirement exists. [NP-HW-NASAL-001 REQ-NASAL-08, §7; docs/reference/durability-maintenance.md:11]
- Not dimensioned: tip envelope, Y-junction body OD, PD-window location and finish, authentication-contact location. This document owes them to the hub dock (REQ-NASAL-03, OI-NASAL-09). [NP-HW-NASAL-001 §2.2]
- Not specified: mass, cable length and OD, conductor count, strain relief, tip material, optical window material, contact area, ingress rating. [NP-HW-NASAL-001 §2, §8]
- Biocompatibility: "no material of record" for probe tip, ring or sleeve, all mucosa-contacting. [NP-HW-NASAL-001 §7]
- Cleaning and disinfection of probe and dock: not specified (OI-NASAL-08). [NP-HW-NASAL-001 §8]
- Sleeve transmittance at 660 nm and 808–830 nm and its unit tolerance are dose parameters for incoming inspection (REQ-NASAL-14); no values (OI-NASAL-03). The sleeve covers emitter and PD paths. [NP-HW-NASAL-001 §6.3]
- Hub dock (A8, NP-TOOL-HUB-001 F-01, BASELINED but probe-contact geometry GATED): two identical tip receptacles, central Y-junction saddle, Shore 30–40A silicone pads, snap detent ≤ 2 N, non-keyed, either tip in either receptacle. [NP-TOOL-HUB-001 §3 F-01]
- The ≤ 2 N figure has no derivation and there is no retention floor (OI-HTOOL-10). Dock life test: 500 cycles (gated). [NP-TOOL-HUB-001 §5, §7]
- OI-HTOOL-07 route (b), RECOMMENDED, NOT EXECUTED: the hub allocates a pocket envelope and the probe must then fit it. Until taken, the probe owes the hub the four values. [NP-HW-NASAL-001 §2.2; NP-TOOL-HUB-001 §7]
- Ambient: operating −10 to +35 °C (provisional), full dose to +30 °C, derate +30 to +35 °C, block above +35 °C. [NP-HW-NASAL-001 REQ-NASAL-12; NP-ENV-OPRANGE-001 line 141]

### 5. Safety limits and interlocks

| Limit / interlock | Value | Enforced by | Built? | Cite |
|---|---|---|---|---|
| Mucosal irradiance ceiling | none exists; scalp figures are "not transferable by default" | nobody | no; OI-NASAL-02 BLOCKING for T1 release | [NP-HW-NASAL-001 §5.2] |
| Mucosal temperature ceiling | none stated, and "no sensor in the design can observe it" | nobody | no; OI-NASAL-02 | [NP-HW-NASAL-001 §5.2] |
| Dose, session duration, per-day limit | none | nobody | no; OI-HLIM-05 | [docs/reference/health-limits.md row 2] |
| Duty ceiling | 25 % (`INS_DUTY_MAX` 0x32), refused not clamped; inherited, "not derived"; interim until OI-HEXTILE-31 | main MCU driver and compiler | built | [NP-HW-NASAL-001 REQ-NASAL-11; UC-016] |
| Class C enable, bit 9 | off unless granted | safety MCU | bit built; hardware not designed | [NP-HW-NASAL-001 §5.1] |
| Admission: sleeve authenticated AND PD contact | both true | main MCU (hub-side gate) | logic built, HAL sensing unimplemented | [NP-HW-NASAL-001 REQ-NASAL-10, REQ-NASAL-13] |
| Partial-failure shutdown: any side's write fails, both sides stop and the enable is withdrawn | fail closed | main MCU | built | [NP-HW-NASAL-001 REQ-NASAL-15; np_mod_intranasal.c] |
| Insertion depth | ring only; outside protocol, safety MCU and UHDR | mechanical | not dimensioned (OI-NASAL-05) | [NP-HW-NASAL-001 §2.1] |
| Single-use of the sleeve | not enforceable by the sleeve's authentication | nobody at the hardware level | OI-NASAL-04 | [NP-HW-NASAL-001 §6.2] |
| Authentication record | slot, type, pass/fail only; no session count; a failure logged once per insertion | main MCU, SHDR | built | [NP-HW-NASAL-001 REQ-NASAL-16] |

### 6. Readiness

- (a) Schematic: **partly**. The function list and firmware shapes are fixed; blocked on emitters (OI-NASAL-06), PD topology (OI-NASAL-03), sleeve ID scheme (OI-NASAL-04), connector and port supply (OI-NASAL-07), thermal sensor (OI-NASAL-02). [NP-HW-NASAL-001 §9]
- (b) PCB: **no**. No part, connector or board envelope exists. Same blockers. [NP-HW-NASAL-001 §8]
- (c) CAD: **no** for the tip and Y-junction (OI-NASAL-09, which waits on -06, -03, -07). Only the 15/20/25 mm depths and 20 mm bend radius are numeric. Ring retention waits on OI-NASAL-05. [NP-HW-NASAL-001 §2.2, §8.1]
- FAI (NP-FAI-NASAL-001) "still cannot be written"; F1, F2, F4 fail. [NP-HW-NASAL-001 §8.1]

## A13 Auricular VNS / HRV clip (T1)

Source: `docs/np_hw_vnsclip_001.md` (NP-HW-VNSCLIP-001 Rev 7, 2026-12-15). Status DRAFT, requirements-grade: electrode area "is a PROVISIONAL firmware constant and its geometry is unspecified". [NP-HW-VNSCLIP-001 header]
One bilateral ear clip does three jobs: taVNS stimulation, PPG heart-rate sensing, and the A1/A2 EEG reference (used by the T1 EEG and by the T2 21-channel qEEG). [NP-HW-VNSCLIP-001 §2, REQ-VNSC-01, §2.1]
It also supplies the R-peak source for the T2 cervical VNS cardiac interlock (OI-CVNSHW-03). [NP-HW-CVNS-001 §5.2]

### 1. Parts list

| Part | Qty | Part number / class | Package | Status | Cite |
|---|---|---|---|---|---|
| A13.1 spring clip body | one per ear (2) | not specified | not applicable | OPEN (OI-VNSCLIP-03) | [NP-HW-VNSCLIP-001 §2] |
| A13.2 stimulation contacts | count per ear not specified | target: auricular branch of CN X; material not specified | not specified | target decided; geometry and area OPEN (OI-VNSCLIP-02) | [NP-HW-VNSCLIP-001 §2, REQ-VNSC-02] |
| A13.3 PPG emitter, 808–830 nm | not specified (one or both ears not stated) | not specified | not specified | wavelength decided, part OPEN (OI-VNSCLIP-05) | [NP-HW-VNSCLIP-001 §2, REQ-VNSC-05] |
| A13.3 PPG detector | not specified | not specified | not specified | OPEN (OI-VNSCLIP-05) | [NP-HW-VNSCLIP-001 §2] |
| A13.4 A1/A2 reference tap | 2 (one per ear) | the stimulation pads themselves; no separate pad | not applicable | dual-rating decided; whether it stays is OPEN (OI-VNSCLIP-01) | [NP-HW-VNSCLIP-001 §2, §4.3] |
| A13.5 PDMS hydrogel pad | consumable, 2-pack, 20–40 sessions | formulation, adhesion, shelf life not specified | not applicable | type decided; specification OPEN (OI-VNSCLIP-07) | [NP-HW-VNSCLIP-001 §2, §6, REQ-VNSC-09] |
| A13.6 cable | 1 (one shared or one per ear not stated) | 6 conductors, zero spares | not specified | conductor count decided | [NP-HW-VNSCLIP-001 §4.2, REQ-VNSC-12] |
| Connectors, both ends | 2 ends | not specified | not specified | OPEN (OI-VNSCLIP-06) | [NP-HW-VNSCLIP-001 §4.2, §8] |

### 2. Electrical interface

- Plugs into the hub accessory port, hub slot 8, module type `NP_MOD_VNS_HRV` = `0x07`. Connector and pinout not specified (OI-VNSCLIP-06). [NP-HW-VNSCLIP-001 §4.1, §4.2]
- The accessory port has no electrical specification: "no supply voltage, current limit, pin count or connector". [docs/status/unjustified-choices.md UC-261]
- The connector "must also give the hub a presence signal a wearer cannot produce" (loop-back pins, magnet and Hall element, detect switch, or ID chip in the hub-side plug). Not chosen. [NP-HW-VNSCLIP-001 §9 OI-VNSCLIP-06]

Cable, 6 conductors. Only 2 of 6 are assigned by any text:

| Conductor | Function | Direction | Values | Cite |
|---|---|---|---|---|
| 1 | A1 EEG reference | clip to hub | µV-scale; "< 5 µVpp" artifact threshold is the relevant EEG quantity, not measured here | [NP-HW-VNSCLIP-001 §4.2, §4.3, REQ-VNSC-06] |
| 2 | A2 EEG reference | clip to hub | as above | [NP-HW-VNSCLIP-001 §4.2, REQ-VNSC-06] |
| 3–6 | not specified; by elimination, stimulation and PPG (inference) | not specified | see below | [NP-HW-VNSCLIP-001 §4.2] |

- Four conductors must serve independent left/right stimulation with returns, and PPG emitter and detector. Whether six is enough cannot be shown from the record (inference). No shield or DRL conductor is mentioned. [NP-HW-VNSCLIP-001 §4.2]

| Function | Electrical values on record | Firmware handle | Cite |
|---|---|---|---|
| Stimulation | biphasic charge-balanced; ≤ 40 mA; pulse width 50–500 µs, default 250 µs; any frequency > 0 Hz; 0 Hz refused | `np_mod_vns_hal_stim_set(side, freq_mhz, amp_ua, pw_us)`, `np_mod_vns_hal_stim_stop(side)` (OI-VNS-02, -03) | [NP-HW-VNSCLIP-001 REQ-VNSC-03, §4.1; firmware/platform/include/np_sw02_platform_hal.h:355-357] |
| Hub contact impedance | window 500–5000 Ω; one value for the whole clip | `np_mod_vns_hal_impedance_check()` returns float (OI-VNS-01) | [NP-HW-VNSCLIP-001 REQ-VNSC-07, §4.1; np_sw02_platform_hal.h:354] |
| Safety-MCU contact impedance | 1 kHz AC, 50 ms, pass 500–10 000 Ω, output off during the test; one ADC input for the clip | channel 0, `NP_IMP0_ADC_CH` = 4 | [firmware/safety_mcu/include/np_safety_config.h:366-413; src/np_impedance_check.c:1-20] |
| PPG | 200 Hz, 12-bit samples (0–4095) | `np_mod_vns_hal_ppg_start()`, `_ppg_stop()` (OI-VNS-04, -05) | [firmware/hrv_biofeedback/include/np_hrv_config.h:16; np_hrv_ppg.h:27-33] |
| A1/A2 routing to the EEG front end | on/off switch at the hub | `np_mod_vns_hal_eeg_ref_route(enable)` (OI-VNS-06) | [NP-HW-VNSCLIP-001 §4.1] |

- Command fields, packed: `side` u8 (0 left, 1 right, 2 bilateral), `freq_mhz` u32, `amplitude_ua` u32, `pulse_width_us` u16, `ppg_enable` u8, `eeg_ref_enable` u8, `hrv_proto` u8. [firmware/hub_control/include/np_hub_types.h:476-494; np_hub_config.h:263-265]
- Amplitude is one value for both ears; no per-ear current field exists. [np_hub_types.h:476-494]
- Safety enable bit 7 `NP_SAFETY_EN_VNS_HRV`, safety MCU PB2, active low, open drain. One enable for both ears. [NP-HW-VNSCLIP-001 §4.1; np_safety_config.h:97, 120-121]
- Library defaults for the breath-synchronised protocol: 25 Hz, 0.5 mA; library minimum 100 µA. [NP-FW-HRV-001 §3.5, §5.2]

### 3. Circuit blocks needed

| Block | Required performance on record | Status | Cite |
|---|---|---|---|
| Biphasic constant-current stimulator, left/right/bilateral | up to 40 mA, 50–500 µs per phase, 40 µC/cm² per phase; compliance voltage, resolution, balance error, DC-leakage limit not specified | HAL unimplemented | [NP-HW-VNSCLIP-001 REQ-VNSC-03, -04, §4.1] |
| Compliance consequence | 40 mA into the 5000 Ω hub contact limit is 200 V; into 10 000 Ω, 400 V. No document reconciles this (inference, arithmetic) | unaddressed | [NP-HW-VNSCLIP-001 REQ-VNSC-03, REQ-VNSC-07] |
| Breath gating | gate opens on inspiration, closes on expiration, 6 s failsafe | library built; nothing feeds it PPG (OI-HRV-07) | [NP-HW-VNSCLIP-001 REQ-VNSC-10; NP-FW-HRV-001 §5.2, §11] |
| Hardware enable gate from PB2 | cutoff path to the stimulator output not specified | OPEN | [np_safety_config.h:120-121] |
| Hub impedance measurement | 500–5000 Ω, method not specified; also used for detection every 500 ms | HAL unimplemented | [NP-HW-VNSCLIP-001 §4.1; firmware/hub_control/include/np_hub_config.h:505] |
| Safety-MCU impedance front end, independent of the hub's | 1 kHz TIM3 excitation, 10 kΩ reference leg "UNCALIBRATED"; source, amplifier and pins "ALL PROVISIONAL" | OPEN (OI-SWCI-34) | [np_safety_config.h:396-413] |
| PPG LED driver and photodiode amplifier/ADC | 200 Hz, 12-bit; LED current, wavelength tolerance, ambient rejection not specified; no optical ceiling | OPEN (OI-VNSCLIP-05) | [NP-FW-HRV-001 §3.1; NP-HW-VNSCLIP-001 §5.3] |
| Reference switch, A1/A2 to EEG front end | must isolate EEG inputs from up to 40 mA on the same pads (inference); isolation, leakage, noise not specified | OPEN (OI-VNSCLIP-01) | [NP-HW-VNSCLIP-001 §4.3] |
| Presence / identity at the plug | presence independent of a wearer | OPEN (OI-VNSCLIP-06, OI-PRIV-84, OI-FWHUB-39) | [NP-HW-VNSCLIP-001 §9; docs/status/pending-decisions.md:777] |
| Supply rails, ESD, patient isolation | not specified; accessory-port filters are EMF Layer 5, target 30–50 dB | design target only | [docs/reference/hardware-detail.md:78] |

- R-peak from the PPG reaches the safety MCU as a 5 ms active-high pulse from the main processor on PA8; the clip has no direct line to the safety MCU for it. [np_safety_config.h:136-139]

### 4. Mechanics

- Clip geometry, clamping force, ear-size range: not specified (OI-VNSCLIP-03). "Nothing. No geometry, no clamping force, no size range across ear anatomy". [NP-HW-VNSCLIP-001 §2, §5.3, §8]
- Pad contact area: 0.5 cm² declared, PROVISIONAL, never measured. The required quantity is wetted contact area as manufactured, with a tolerance (REQ-VNSC-13, OI-VNSCLIP-02). [NP-HW-VNSCLIP-001 §5.2; hardware/profiles/hw-v1.json `VNS_ELECTRODE_AREA_CM2`]
- The area may be revised down freely and up only against a measurement. [NP-HW-VNSCLIP-001 §5.2]
- Wear time: 5–20 minute sessions on cartilage; no pressure-injury consideration exists. [NP-HW-VNSCLIP-001 §5.3]
- Pad life 20–40 sessions; mechanism is electrochemical degradation from VNS current; threshold provenance unstated. App threshold 30 is a placeholder midpoint. [NP-HW-VNSCLIP-001 §6; UC-043]
- Biocompatibility: "no material of record" for any skin-contacting surface (OI-VNSCLIP-07). [NP-HW-VNSCLIP-001 §8]
- Strain relief at clip and hub, cable length, OD, flex life, mass, ingress rating, cleaning method: not specified. [NP-HW-VNSCLIP-001 §7, §8]
- Placement: no verification beyond impedance that the clip is on the right ear structure. [NP-HW-VNSCLIP-001 §7]
- Ambient 0 to +45 °C (provisional; soft, set by PPG perfusion). [NP-ENV-OPRANGE-001 lines 60, 142]

### 5. Safety limits and interlocks

| Limit / interlock | Value | Enforced by | Built? | Cite |
|---|---|---|---|---|
| Charge per phase | 40 µC/cm², on declared area: 20 µC per phase at 0.5 cm² (arithmetic) | safety MCU, commanded dose | built; divides by an unmeasured area | [NP-HW-VNSCLIP-001 REQ-VNSC-04, §5.2] |
| Current | ≤ 40 mA; stop-gap = 40 µC/cm² x 0.5 cm² ÷ 500 µs; "not a sensory, heating or cardiac limit" | hub driver refuses above; app validator | built; provisional (OI-VNSCLIP-09, UC-079) | [NP-HW-VNSCLIP-001 REQ-VNSC-03; NP-FW-HUB-001 §8.4] |
| RMS current density (app zones) | caution 1.0, danger 3.0 mA/cm² (danger refused); PLACEHOLDER | app compiler | built | [UC-075; OI-ZONE-01] |
| Mean current density (app zones) | caution 100, danger 300 µA/cm²; PLACEHOLDER | app compiler | built | [UC-076; OI-ZONE-01] |
| Frequency | no ceiling, no floor above 0; 0 Hz (DC) refused | app, hub, HRV library | built | [NP-HW-VNSCLIP-001 REQ-VNSC-03] |
| Pulse width | 50–500 µs, ASSUMED | app validator and compiler | built; OI-VNSCLIP-04 | [NP-HW-VNSCLIP-001 §8; UC-071] |
| Contact confirmation 1 | 500–5000 Ω; NaN or infinity refused | hub | logic built, HAL not | [NP-HW-VNSCLIP-001 REQ-VNSC-07] |
| Contact confirmation 2 | 500–10 000 Ω at 1 kHz, before the enable, not during the session | safety MCU | code built on a provisional front end | [np_impedance_check.c:1-20; np_safety_config.h:366-393] |
| Breath-gate failsafe | 6 s maximum open | HRV library (main MCU) | built, unfed (OI-HRV-07) | [NP-HW-VNSCLIP-001 REQ-VNSC-10] |
| Refused start / lost stop | stop everything, withdraw enable, retry on next stop or start | hub | built | [NP-HW-VNSCLIP-001 REQ-VNSC-14] |
| PPG optical output at the ear | none exists | nobody | no; OI-VNSCLIP-05 | [NP-HW-VNSCLIP-001 §5.3] |
| Session duration / cumulative dose | none | nobody | no; OI-HLIM-10 | [docs/reference/health-limits.md row 6] |
| Cardiac interlock | none for this artifact; it exists only for cervical VNS | not applicable | not applicable | [NP-HW-VNSCLIP-001 §1] |
| Clamping force | none | nobody | no; OI-VNSCLIP-03 | [NP-HW-VNSCLIP-001 §5.3] |

### 6. Readiness

- (a) Schematic: **partly**. Function list, 6-conductor budget, waveform limits and firmware shapes exist. Blocked by A1/A2 topology (OI-VNSCLIP-01), PPG parts (OI-VNSCLIP-05), connector and presence signal (OI-VNSCLIP-06), current ceiling and so compliance (OI-VNSCLIP-09), safety impedance front end (OI-SWCI-34). [NP-HW-VNSCLIP-001 §8, §9]
- (b) PCB: **no**. No parts, connector or clip envelope; it is not stated whether the clip contains a board. [NP-HW-VNSCLIP-001 §8]
- (c) CAD: **no**. "No dimension exists". Blocked by OI-VNSCLIP-02, -03, -06, -07. [NP-HW-VNSCLIP-001 §8.1]
- FAI (NP-FAI-VNSCLIP-001) "still cannot be written". [NP-HW-VNSCLIP-001 §8.1]

# Part 2. T2-only hardware

## A14 Cervical VNS accessory

**Tier:** T2. **Source:** `docs/np_hw_cvns_001.md`, NP-HW-CVNS-001 Rev 8 (2026-12-15). **Status:** "DRAFT — requirements-grade. The electrode assembly is undimensioned and its area is a PROVISIONAL firmware constant". Citation short forms: `HW` = NP-HW-CVNS-001; `FW` = NP-FW-CVNS-001; `REG` = NP-REG-CVNS-001; `cfg` = `firmware/safety_mcu/include/np_safety_config.h`.

### 1. Parts list

| ID | Part | Qty | Part number / class | Package | Status | Source |
|---|---|---|---|---|---|---|
| A14.1 | Neck module housing, "Shore 30A silicone over-moulded unit; bilateral gel electrode assembly" | 1 | not specified (material class only) | n/a | Durometer and process decided; "No geometry, no retention method, no mass" (`OI-CVNSHW-06`) | [HW §2] |
| A14.2 | Electrode contact | 2 (`NP_CVNS_ELECTRODE_COUNT`) | not specified | n/a | Count decided; "No electrode material, geometry or measured area" (`OI-CVNSHW-04`) | [HW §2, §8] |
| A14.3 | Gel pad, self-adhesive hydrogel, sold as a 5-pack | 2 per bilateral use (inference: one per contact) | not specified | n/a | "No formulation, adhesion or impedance specification" (`OI-CVNSHW-07`) | [HW §2, §6] |
| A14.4 | Cable, "4-conductor shielded cable to NeurOne hub accessory port" | 1 | not specified | n/a | Conductor count and shielding decided, and regulatory-visible; pin-out OPEN (`OI-CVNSHW-01`) | [HW §2, §4.2; REG §2.4] |
| A14.5 | Connector, hub accessory port | 1 | "Not selected. The shared accessory-connector gap" | not specified | OPEN (`OI-CVNSHW-08`) | [HW §2, §8] |
| A14.6 | Current source and sense | hub-side | not specified | not specified | "The driver is not in the accessory"; topology OPEN (`OI-CVNSHW-02`) | [HW §2, §4.3] |

- `REQ-CVNS-01`: A14 is a "passive applicator: electrodes, over-mould, cable, connector". Siting electronics in the neck module "is a change to the safety architecture, not a packaging choice". [HW §2]

### 2. Electrical interface

| Item | Value | Status | Source |
|---|---|---|---|
| Plugs into | Hub accessory port (T2 use); hub slot 10, `NP_MOD_CVNS` = `0x0A` | decided | [HW §4.1] |
| Conductors | 4, plus shield | decided | [HW §4.2; REQ-CVNS-11 §3] |
| What they must carry | "two electrode drives, a return path, per-electrode impedance sense at 1 kHz, and a shield" | decided | [HW §4.2] |
| Pin / conductor assignment | not specified. "two drives, one common return, one sense or guard" is called one consistent assignment and is explicitly not assigned | OPEN `OI-CVNSHW-01` | [HW §4.2] |
| Side mapping | Impedance arrays: electrode 0 = left, 1 = right in firmware; the conductor-to-side mapping waits on the pin-out | firmware only; OPEN `OI-CVNSHW-01` | [cfg lines 414-415; HW §6, §9] |
| Drive current | ≤ 2 mA; peak or RMS not stated in the row | decided, predicate-coupled | [HW §3 REQ-CVNS-04] |
| Frequency | 1–25 Hz | decided; an economic (equivalence) bound | [HW §3 REQ-CVNS-04; CLAUDE.md §18] |
| Pulse width | 200–1000 µs per phase | decided, predicate-coupled | [HW §3 REQ-CVNS-04] |
| Waveform | Biphasic charge-balanced, cathodic-first, 100 µs inter-phase gap, then an anodic recovery phase of the same width | decided, predicate-coupled | [HW §3 REQ-CVNS-03; FW §7.1] |
| Ramp | up 10 s, down 5 s; only the block's own timer ramps down. An external stop does not ramp | decided | [HW §3 REQ-CVNS-10; FW §7.2] |
| Session length | No hardware bound (the 60–120 s part is RETIRED). The signed protocol authors it. Structural refusals only: ≤ 15 s (ramps) or > 65,535 s | decided | [HW §3 REQ-CVNS-04; NP-FW-HUB-001 §8.8] |
| Output voltage / compliance | not specified | missing | [HW, whole document] |
| Accessory presence signal | Hub software calls `np_cvns_hal_accessory_present()`, a HAL stub (`OI-CVNS-HUB-04`). No electrical presence line is specified | stub | [`firmware/hub_control/modules/np_mod_cvns.c` lines 54-55, 679-687] |
| Accessory-port supply | A14 needs none of record (inference from "no active electronics of record") | inference | [HW §2] |

**Firmware and safety signals**

| Signal | Detail | Status | Source |
|---|---|---|---|
| `NP_SAFETY_EN_CVNS` | Heartbeat bit 10, requested only after impedance, then cardiac baseline, then MCU grant | decided in firmware | [HW §4.1] |
| `NP_EN_CVNS` | STM32G071 PB5, one line, active-LOW open-drain (LOW = enabled) with external pull-up | "provisional pending PCB layout (G1 gate)"; `OI-CVNS-08`, `OI-CVNS-09` | [cfg lines 7, 97, 126-127; `firmware/safety_mcu/platform/np_hal_gpio.c` line 13] |
| `RPEAK_IN` | STM32G071 PA8, active-high 5 ms pulse from the main processor; edges timed by TIM2 at 1 MHz; 30 µs debounce | pin provisional | [cfg lines 136-142; FW §5.2] |
| `np_mod_cvns_params_t` | 10-byte parameter block in the signed descriptor (side, frequency, current, pulse width, baseline request). No burst field | decided | [FW §14.9; NP-FW-HUB-001 §8.8] |
| `NP_SAFETY_CMD_HR_REPORT` (0x05) | 12-byte hub to MCU frame, once a second, carrying the hub's heart-rate estimate | built, host-tested | [FW §14.7] |
| MCU impedance report | Per-electrode kΩ × 100, [0] = left, [1] = right, in the heartbeat reply window | built, uncalibrated front end | [`firmware/common/include/np_spi_wire_types.h` lines 515-526; `np_impedance_check.c` lines 236-263] |
| `np_platform_cvns_*` drive hooks | "Platform HAL stubs … must be implemented before integration testing" | not built (`OI-CVNS-01`) | [FW §14] |

### 3. Circuit blocks needed (all hub-side)

| Block | Required performance | Status | Source |
|---|---|---|---|
| Biphasic current source | 0–2 mA, 200–1000 µs per phase, 1–25 Hz; one source with a side selector or two independent sources | topology OPEN `OI-CVNSHW-02`; compliance not specified | [HW §3, §4.3] |
| Side selection | Bilateral or unilateral (`REQ-CVNS-02`). One source: "a side-select fault mis-routes current with the enable still legitimately asserted". Two sources: "two enables and a second Class C line" | OPEN `OI-CVNSHW-02`, `OI-CVNS-09` | [HW §4.3] |
| Charge integrator | Hardware-enforced balance to ±1 µC; "the driver circuit integrates charge delivery and terminates the recovery phase when cumulative charge returns to zero" | decided; circuit not specified | [HW §3 REQ-CVNS-03; FW §7.1] |
| Independent charge sense | Safety MCU, "a dedicated current-sense ADC channel" | required; no channel assigned in `cfg` (see contradictions) | [HW §3 REQ-CVNS-03; FW §7.1] |
| Impedance front end | 1 kHz AC, per electrode; ≤ 5.0 kΩ pass; 50 ms test; open electrode detected within 500 ms | requirement decided; "no excitation source, no sense amplifier, no reference resistor and no pin assignment" exists (`OI-SWCI-34`) | [HW §3 REQ-CVNS-06, -08; `firmware/safety_mcu/platform/np_hal_impedance.c` lines 11-30] |
| Placeholder impedance front end | TIM3 excitation, 10 kΩ reference leg ("UNCALIBRATED"), ADC channels 7 (combined gate), 8 (left), 9 (right) | PROVISIONAL | [cfg lines 397-415] |
| Impedance reporting latency | MCU reports to the main processor within 200 ms of measurement completion (CV01-D) | acceptance criterion, bench pending | [FW §9 FAI-CV01] |
| Hub-side impedance measurement | A second 1 kHz per-electrode measurement; must agree with the MCU within 1.0 kΩ (`NP_CVNS_IMPEDANCE_CROSSVAL_KOHM`) or the session faults | firmware built, HAL stub (`OI-CVNS-HUB-09`) | [HW §4.1; `firmware/cervical_vns/include/np_cvns_config.h` line 42; `np_mod_cvns.c` lines 58-61] |
| Cardiac sensing | PPG 808–830 nm in the **A13 auricular clip**, sampled at 200 Hz by the main processor, Pan-Tompkins, pulse on `RPEAK_IN` | decided as built; dependency OPEN `OI-CVNSHW-03` | [HW §5.2; FW §6.2; `np_cvns_config.h` line 81] |
| ID / authentication | None in the accessory of record; pads are "not authenticated at all" | see contradictions | [HW §2, §6] |
| EMC filter | Accessory-port filters are shielding Layer 5, 30–50 dB | design target, unmeasured | [`docs/reference/hardware-detail.md` §4.3] |

### 4. Mechanics

| Item | Value | Status | Source |
|---|---|---|---|
| Placement | Over the carotid sheath, 2 cm inferior to the angle of the jaw, left and/or right | decided | [HW §3 REQ-CVNS-07] |
| Housing material | Shore 30A silicone over-mould | decided | [HW §3 REQ-CVNS-11] |
| Geometry, retention, mass, neck-size range | not specified | OPEN `OI-CVNSHW-06` | [HW §8] |
| Contact area | 2 cm² (2000 mcm²) declared, "PROVISIONAL — NOT MEASURED". The area that matters is "the pad's wetted area, not the electrode's" | OPEN `OI-CVNSHW-04`, `OI-CHARGE-07`; may be revised down freely, up only against a measurement | [HW §4.1, §5.3; `hardware/profiles/hw-v1.json` lines 35-39] |
| Area tolerance | Required by `REQ-CVNS-13`; value not specified | OPEN `OI-CVNSHW-04` | [HW §5.3] |
| Application force | About 2 N, as an FAI test condition only | test condition | [FW §9 FAI-CV01] |
| Strain relief, breakaway | "no strain relief or breakaway specified"; cable entrapment at the neck is a listed candidate hazard | OPEN `OI-CVNSHW-08` (strain relief); breakaway has no item | [HW §7, §8] |
| Pad life | Guaranteed for one application, reuse permitted while impedance passes; not enforced | decided 2026-09-22 | [HW §6] |
| Pad biocompatibility | Must cover repeat application | OPEN `OI-CVNSHW-07` | [HW §7, §9] |
| Cable length, outer diameter, bend life; ingress; cleaning; tolerances | not specified | missing | [HW, whole document] |
| Interface stability | A change to an accessory port is made to both tiers or neither (`REQ-UPG-03`) | decided | [NP-REG-UPG-001 §7.5] |

### 5. Safety limits and interlocks

| Limit | Value | Enforced by | Built? | Source |
|---|---|---|---|---|
| Charge per phase | 40 µC/cm² against the declared area. At the maxima on 2 cm² the commanded density is 1 µC/cm² | Safety MCU, on **commanded** current | built; not live on a T2 unit | [HW §3 REQ-CVNS-05, §6; `np_charge_monitor.c` lines 26-39] |
| Current | ≤ 2 mA | Hub refuses, never clamps | built | [HW §3 REQ-CVNS-04; NP-FW-HUB-001 `REQ-FWHUB-78`] |
| Contact impedance | ≤ 5.0 kΩ at 1 kHz per electrode, before enable | Requirement places it on the safety MCU; the 5.0 figure is applied only in hub-side code | partly; see contradictions | [HW §3 REQ-CVNS-06, §6] |
| Impedance floor | 500 Ω (rejects a front-end fault) | Safety MCU | built, interim value | [cfg lines 386-391] |
| Lifted electrode mid-session | Open or out of range within 500 ms | not stated who; no running-session check was located in the MCU impedance unit, whose driver runs "while stimulation output is disabled" | not shown built | [HW §3 REQ-CVNS-08; `np_hal_impedance.c` lines 8-9] |
| Misplacement | 5 cm superior must read > 5 kΩ and block. Does not distinguish anatomy at correct depth | impedance gate | bench pending FAI-CV01 | [HW §3 REQ-CVNS-07, §7] |
| Cardiac cutoff | HR change > 15 BPM within 5 s, ending at ≥ 40 BPM: **detected ≤ 18 s from onset**, then enable removed **< 100 ms from detection** | Safety MCU | built, host-tested; FAI-CV02 PENDING | [HW §3 REQ-CVNS-09; FW §9] |
| Owner sensitivity | Level 1 = 14 BPM, level 2 = 13 BPM; never less sensitive | Safety MCU | PROVISIONAL (`UC-126`) | [HW §3 REQ-CVNS-14] |
| Pre-arm hold | Enable withheld until 8 fresh R-R intervals | Safety MCU | built | [FW §5.4 step 3] |
| R-peak loss | No edge for 3 s cuts and latches | Safety MCU | built | [FW §5.4 step 4] |
| Heart-rate cross-check | Hub and MCU differ by > 5 BPM: cut and latch | Safety MCU | built, host-tested; constants underived (`OI-CVNS-15`) | [FW §5.4 step 5, §14.7] |
| Re-enable | 30 s lockout, app confirmation, repeat impedance, fresh baseline | Safety MCU and hub | built, host-tested | [HW §3 REQ-CVNS-09; FW §3.5] |
| Tier gate | T2 only. Until `OI-UPG-08`, "every unit is T1" and CVNS is withheld | Safety MCU | firmware built, no identity provisioned | [NP-REG-UPG-001 §7.7, `OI-UPG-08`] |
| Risk entry | RISK-25 cardiac reflex, S5 × P2 = ALARP | n/a | verification pending | [FW §13] |

### 6. Readiness

| Deliverable | Can it start? | What blocks it |
|---|---|---|
| (a) Schematic | Partly. The accessory is passive, so its sheet is four nets and a shield; the hub drive waveform is specified | `OI-CVNSHW-01` (pin-out), `OI-CVNSHW-02` (one or two sources), `OI-SWCI-34` (impedance front end), `OI-CVNS-08` and `-09` (pin map, enable count), missing output compliance [HW §4.2-4.3, §9; FW §14] |
| (b) PCB | No. No board exists in the accessory of record; the hub-side area is blocked at "PCB layout (G1)" | `OI-CVNSHW-02`, `OI-CVNS-08`, `OI-CVNS-09`, `OI-CVNSHW-08` [HW §9; FW §14] |
| (c) CAD | No. "No geometry exists for A14 anywhere" | `OI-CVNSHW-06`, `OI-CVNSHW-04`, `OI-CVNSHW-07`, `OI-CVNSHW-08` [HW §8] |

- FAI: `NP-FAI-CVNS-001` remains unwritable because the specification is DRAFT with nothing dimensioned (F1 and F2 fail). [HW §8.1]

## A15 TMS focal figure-8 coil applicator

**Tier:** T2. **Source:** `docs/np_hw_tms_001.md`, NP-HW-TMS-001 Rev 3 (2026-12-15). **Status:** "DRAFT — requirements-grade, and gated. Two BLOCKING items (`OI-PWRTH-01`, `OI-PWR-02`) sit upstream of every mechanical value". `SPEC-TMS-01…05` live in `docs/np_pwr_therm_001.md` §8 (NP-PWR-THERM-001 Rev 5, DRAFT design study). Citation short forms: `HW` = NP-HW-TMS-001; `THERM` = NP-PWR-THERM-001; `BUDGET` = NP-PWR-BUDGET-001.

### The two blockers, stated precisely

| | `OI-PWR-02` (BLOCKING) | `OI-PWRTH-01` (BLOCKING) |
|---|---|---|
| Asks | "confirm whether 0.1–0.5 T (CLAUDE.md §3) is achievable-and-correct for the 120 % RMT protocols the evidence base targets" | "the TMS coil has no thermal path. … Specify a cooling path, a duty-cycle-aware thermal model, or a firmware pulse-count/train-gap governor" |
| Owner | not specified in the BUDGET row or in HW; THERM §7 routes the decision to the principal | Thermal + ME + FW |
| Evidence | At 0.5 T the 25 mm wing gives 0.174 of a clinical figure-8's maximum cortical field at 20 mm; target 0.72 (120 % RMT, with RMT at 60 % of maximum); **4.1× short** (3.4–4.8× over the clinical RMT range) | 3.30 J per pulse, 33 W in a 10 Hz train; 1,700 J of adiabatic headroom from 25 °C to 42 °C on an assumed 200 g, about 100 J/K; **516 pulses** admissible against 3,000 (5.8× over) or iTBS 600 (1.2× over) |
| The two outcomes | Field range kept: 0.5 T, 36.0 J, 169 W recharge (176 W with device). Clinical equivalence by field alone: 2.06 T, 613 J, 2,886 W, "not head-worn at all" (17× apart). Third lever: a larger wing, which raises L and lengthens the pulse | Active cooling, or a thermal model, or a pulse governor. Each "sets the housing". A metallic spreader is foreclosed by the non-conductive window |
| Leaves undefined | peak field; wing radius, turns, conductor section; L; bank capacitance, voltage and energy; peak current; ring period; charger power and PD contract; cable class; whether the part is head-worn | coolant or conduction path; housing and potting; thermal mass and therefore mass; pulses per session; train and inter-train gap; coil temperature sensing; duty-cycle model; surface-temperature verification method |
| Source | [BUDGET open-items table, line 494; THERM §7; HW §5.1] | [THERM §8.4, §16; HW §5.1] |

- `OI-PWR-02` is "now the gating item for every T2 power, thermal and mechanical decision". [THERM §7, PWRTH-D-4]
- The 176 W and 2,886 W answers are "never averaged between them, and never quoted without the label". [THERM §7]

### 1. Parts list

| ID | Part | Qty | Part number / class | Package | Status | Source |
|---|---|---|---|---|---|---|
| A15.1 | Coil winding, figure-8, 2 wings in series, 25 mm mean radius, 10 turns per wing, 6 × 1.5 mm (9 mm²) copper strip | 1 | not specified (custom) | n/a | design-study grade; "geometry chosen by the study" (`OI-PWRTH-09`, `UC-026`) | [HW §2; THERM §8.1 SPEC-TMS-01] |
| A15.2 | Coil housing, potting, applicator body | 1 | "Nothing" | n/a | OPEN (`OI-PWRTH-09`, `OI-TMS-01`) | [HW §2] |
| A15.3 | Thermal path | not specified | "None exists" | n/a | BLOCKING `OI-PWRTH-01` | [HW §2] |
| A15.4 | Energy store, 28 µF at 1,600 V | capacitor count not specified | not specified | not specified | value design-study grade; location "Undecided" (`OI-PWRTH-07`) | [HW §2; THERM §8.1 SPEC-TMS-02] |
| A15.5 | Pulse driver and charger | 1 | switch type, charger topology not specified | not specified | location undecided (`OI-PWRTH-07`); PD inlet on the TMS driver enclosure is the resolved preference | [HW §2; THERM §11 PWRTH-D-7] |
| A15.6 | Positioning and retention | not specified | "Nothing" | n/a | OPEN `OI-TMS-05` | [HW §2, §8] |
| A15.7 | Cable / interconnect | not specified | "Nothing" | not specified | OPEN `OI-TMS-06`; explicitly **not** the shared accessory-port connector | [HW §2, §9] |
| (A6 feature) | Shell window, non-conductive CFRP, T2 bowls only | 1 | n/a | n/a | layup choice or mould feature OPEN (`OI-UPG-05`) | [HW §4; `docs/np_tool_shell_002.md` S2-F08, W-1] |

### 2. Electrical interface

| Item | Value | Status | Source |
|---|---|---|---|
| Inductance / resistance / Q | L = 18.2 µH, R_ac = 11.7 mΩ, Q = 69 (at the ring frequency) | design-study grade | [HW §3 REQ-TMS-02; THERM §8.1, §8.4] |
| Field constant | 0.251 mT per **ampere** of coil current (10 turns) at the wing centre; the former "per amp-turn" is corrected | design-study grade | [HW §3 REQ-TMS-02] |
| Peak coil current | 1,989 A at 0.5 T (398 A at 0.1 T; 1,194 A at 0.3 T) | design-study grade | [THERM §8.1, §8.2] |
| Bank | 28 µF, 1,600 V, 36.0 J per pulse at 0.5 T (1.4 J at 0.1 T) | design-study grade | [THERM §8.1, §8.2] |
| Pulse | Series-LC ring, 142 µs biphasic (about 71 µs monophasic); dB/dt 22.1 kT/s | design-study grade | [HW §3 REQ-TMS-04] |
| Topology | Biphasic with bank recovery, "specified, not preferred"; η_net 0.40, η_psu 0.85 | decided (PWRTH-D-9), conditional | [HW §3 REQ-TMS-07; THERM §8.1] |
| Supply | 169 W recharge at 10 Hz and 0.5 T; 176 W with about 7 W of device; 48 V / 5 A, 240 W USB-C EPR | conditional on `OI-PWR-02` | [HW §3 REQ-TMS-05, §4; THERM §9] |
| Other rates | Biphasic: 1 Hz 17 W; iTBS (600 pulses / 190 s) 53 W average | design-study grade | [THERM §8.2] |
| Rejected topology | Monophasic: 423 W recharge, 430 W device draw; "no USB-C PD class delivers it" | rejected | [HW §3 REQ-TMS-07] |
| Not summed with | 1170 nm: the T2 row is `max()`, not `sum()`; both together would need 243 W | decided, constraint on protocols | [THERM §9] |
| Autonomous use | None: "No power bank sources 176 W" | consequence | [THERM §11] |
| Inlet | (d) PD inlet on the TMS driver's own enclosure; fallback (a) one shared 240 W EPR inlet if the applicator must be passive | principal-level decision PWRTH-D-7, turns on `OI-PWRTH-07` | [THERM §11] |
| Connector, pins, conductors, cable | not specified. Either "kilovolt pulse energy or low-voltage supply" | OPEN `OI-TMS-06`, `OI-PWRTH-07` | [HW §2, §9] |
| Trigger / control link from hub to pulse driver | not specified (only an enable line exists) | missing | [HW §4] |

**Firmware and safety signals**

| Signal | Detail | Status | Source |
|---|---|---|---|
| `NP_SAFETY_EN_TMS` | Heartbeat bit 11; slot 12, `NP_MOD_TMS` = `0x0C` | decided in firmware | [HW §4; `firmware/common/include/np_spi_wire_types.h` line 151; `np_hub_config.h` line 117; `np_hub_types.h` line 231] |
| `NP_EN_TMS` | STM32G071 PB6, active-LOW open-drain (LOW = enabled) | "provisional pending PCB layout (G1 gate)" | [`firmware/safety_mcu/include/np_safety_config.h` lines 7, 97, 128-129] |
| `np_mod_tms_params_t` | protocol, target, frequency (mHz), intensity (% motor threshold), pulse count, inter-train gap (ms), burst Hz | struct only | [`np_hub_types.h` lines 571-584] |
| Hub driver | `np_mod_t2_stubs.c`: "Nothing decodes their parameter structs today" | **not built** | [NP-FW-HUB-001 §8.9] |
| Cancellation gate | Off 5 ms before each pulse, 50 ms hold after | requirement decided; no gate code or pin found, only a telemetry flag `emf_gate_active` | [CLAUDE.md §4.2; HW §4; `np_hub_types.h` line 748] |

### 3. Circuit blocks needed

| Block | Required performance | Status | Source |
|---|---|---|---|
| USB-C PD sink, EPR | 48 V / 5 A, 176 W sustained during a train | conditional `OI-PWR-02` | [THERM §9, §11] |
| Capacitor charger | 169 W average to 1,600 V at 10 pulses/s | conditional; topology not specified | [HW §3 REQ-TMS-05] |
| Pulse switch | 1,600 V, 1,989 A peak, 142 µs biphasic; ratings margin and single-fault behaviour not specified | device not specified; `OI-TMS-04` | [HW §3, §6.3] |
| Bank energy recovery | Reproduces η_net 0.40 | circuit not specified | [THERM §8.1] |
| Field / intensity control | 0.1–0.5 T adjustment range, design point 0.5 T. "an adjustment range whose bottom is not an operating point". Resolution and accuracy not specified | partly | [HW §3 REQ-TMS-06] |
| Hard enable from the safety MCU | One line; what it must break (charger, gate drive or both) not specified | missing | [HW §4] |
| Cancellation gate output | 55 ms off per pulse | requirement only | [HW §4, §4.1] |
| Coil temperature sensing | not specified; governor is one of the `OI-PWRTH-01` options | BLOCKING `OI-PWRTH-01` | [HW §5.1] |
| Bleed-down, service interlock, creepage/clearance, insulation coordination | "The record contains no …" | OPEN `OI-TMS-04` | [HW §6.3] |
| Coil presence / ID / calibration store | not specified | missing | [HW, whole document] |

### 4. Mechanics

| Item | Value | Status | Source |
|---|---|---|---|
| Wing mean radius | 25 mm; "the single largest lever in the specification" | assumed by the study, not ME; `OI-PWRTH-09`, `UC-026` | [HW §3.1 REQ-TMS-09] |
| Conductor | 6 × 1.5 mm strip, 10 turns per wing | assumed | [HW §3 REQ-TMS-02] |
| Winding outer size, build height, wing centre spacing, wing angle | not specified | OPEN `OI-PWRTH-09` | [HW §8] |
| Housing, potting, envelope | "No mechanical envelope, mass, retention scheme or thermal solution is specified in this revision, and that is a decision" | gated | [HW §5.1 REQ-TMS-10] |
| Mass | not specified. 200 g "is **not a mass budget**"; it is a calculation input. Lighter means fewer admissible pulses | OPEN `OI-TMS-01` | [HW §5.2 REQ-TMS-11] |
| Contact surface limit | 42 °C applied part | decided | [HW §5.1; THERM §8.4] |
| Mounting | "a dedicated applicator, not a socket-mounted module", too large for the tile lattice; mates against the TMS window | decided class; retention OPEN `OI-TMS-05` | [`cad/CAD_PARTS_LIST.md` line 176; HW §2] |
| Shell window | Non-conductive CFRP; CFRP broken locally and L2 mu-metal routed around it; no size, outline or location given | OPEN `OI-UPG-05`, time-boxed to MECH-1 | [`docs/np_helmet_geom_001.md` §3.3; `docs/np_tool_shell_002.md` §5.4 W-1] |
| Tier | T1 bowls are laid up without the window; every T2 bowl, Pro Entry included, carries it | decided, pending `OI-UPG-05` | [NP-REG-UPG-001 §7.4 (2)] |
| Coil-to-scalp gap | not specified. The field comparison uses 20 mm depth and does not state a shell or housing standoff | missing | [THERM §7] |
| Pulse force on winding and housing; cable length, mass, bend; ingress; cleaning | not specified | missing | [HW, whole document] |

### 5. Safety limits and interlocks

| Limit | Value | Enforced by | Built? | Source |
|---|---|---|---|---|
| Coil surface | 42 °C | nobody: "**No verification defined**" | no; `OI-PWRTH-01` | [HW §7; THERM §15 RISK-PWRTH-01] |
| Pulse count (thermal) | 516 adiabatic, first-order; not a clinical limit | none | no | [HW §5.1, §6.2] |
| Cancellation gating | Off 5 ms before, 50 ms hold: off 55 % of a 10 Hz train, continuously above 18.2 Hz and for every iTBS burst | safety MCU per CLAUDE.md | no implementation found | [HW §4.1; CLAUDE.md §4.2] |
| Dose, train, inter-train, contraindication | "no dose or train limit, no inter-train interval floor, no cumulative-pulse bound, no contraindication interlock" | none | no; `OI-TMS-03`, `OI-HLIM-18` | [HW §6.2] |
| Intensity | No ceiling on hub or safety MCU, which "reads no intensity". The validator warns above 120 % MT and refuses only a limits-block breach | app-side validator only | advisory only | [`np_hub_types.h` lines 576-580; `docs/status/unjustified-choices.md` UC-067] |
| Acoustic | None. No output figure, exposure limit or hearing protection | none | no; `OI-TMS-02` | [HW §6.1] |
| Stored energy | None. 28 µF at 1,600 V with no safety case | none | no; `OI-TMS-04` | [HW §6.3] |
| Class C enable | `NP_SAFETY_EN_TMS`; cutoff conditions not stated | safety MCU | line built, driver not | [HW §6.2] |
| Tier gate | T2 only; every unit is T1 until `OI-UPG-08` | safety MCU | firmware built, no identity provisioned | [NP-REG-UPG-001 §7.7, `OI-UPG-08`] |
| Risk register | "A15 has **no risk register entry of any kind**" beyond `RISK-PWRTH-01`, `-03`, `-05` in the thermal study | n/a | no | [HW §7; THERM §15; `docs/np_risk_002.md` line 177] |

### 6. Readiness

| Deliverable | Can it start? | What blocks it |
|---|---|---|
| (a) Schematic | No for release. `SPEC-TMS` gives a coherent LC, voltage, current and power set, so a bench or simulation study is supportable (inference) | `OI-PWR-02`, `OI-PWRTH-07`, `OI-TMS-04`, `OI-TMS-03`, `OI-TMS-06` [HW §5.1, §9] |
| (b) PCB | No | The same, plus no creepage/clearance basis (`OI-TMS-04`) and undecided enclosure (`OI-PWRTH-07`) [HW §6.3, §8] |
| (c) CAD | No. "cannot be sized"; `REQ-TMS-10` withholds every mechanical value by decision | `OI-PWR-02`, `OI-PWRTH-01`, `OI-PWRTH-07`, `OI-PWRTH-09`, `OI-TMS-01`, `OI-TMS-05`; window `OI-UPG-05` [HW §5.1, §8; `cad/CAD_PARTS_LIST.md` line 403] |

- What can be done now: ME can return a coil envelope to `OI-PWRTH-09`, and "every figure in §3" re-runs through one script (`scripts/check-power-envelope.ts`). [HW §3.1; THERM status]
- FAI: F1, F2 and F4 fail and F3 is not assessable; `NP-FAI-TMS-001` cannot be written. [HW §8.1]

## A16 21-channel clinical tACS driver stage (T2 only)
Source: `docs/np_hw_tacsdrv_001.md` = NP-HW-TACSDRV-001 Rev 7 (2026-12-15), **DRAFT, requirements-grade, no approver**. Short form below: [TACSDRV §n]. The stage drives clinical tACS and HD-tDCS; there is "no additional stimulation hardware" for HD-tDCS [TACSDRV §3.1]. Cost content omitted.

### 1. Parts list
| Part | Qty | Part no. / class / package | Status | Cite |
|---|---|---|---|---|
| A16.1 current sources | 21, one per cap electrode, no sharing either direction | not specified (no silicon) | count fixed by `REQ-TCAP-02`; silicon OPEN `OI-TCAP-03` | [TACSDRV §2] |
| A16.2 sense paths | 21 (per channel) | not specified | "No architecture", OPEN `OI-TCAP-03` | [TACSDRV §2] |
| A16.3 compliance supply | not specified | not specified | "Unspecified", OPEN `OI-TACSDRV-02` | [TACSDRV §2] |
| A16.4 cap-side termination / connector | not specified | not specified; no connector selected on the cap side either | OPEN `OI-TCAP-05` | [TACSDRV §2, §8] |
| A16.5 board | 1 own T2-only board | layer count, area, outline not specified | RECOMMENDED, not decided, OPEN `OI-TACSDRV-01` | [TACSDRV §2, §4.1.1] |
- T1 carries **no A16 content**: no populated connector footprint, only the boss positions the shared tool makes. DECIDED 2026-09-23 (`OI-TACSDRV-06`) [TACSDRV §4.1.1(g) Rev 4 note]

### 2. Electrical interface
| Net / group | Direction | Voltage, current, frequency | Status | Cite |
|---|---|---|---|---|
| 21 drive lanes, driver to cap electrodes | out | up to 4 mA peak each, concurrent on all 21; voltage not specified | 4 mA is a modality ceiling, NOT a statement that it is permissible into the electrode (`OI-TCAP-01`) | [TACSDRV §3.1, §3.3] |
| 21 sense returns | in | not specified | OPEN | [TACSDRV §2] |
| `NP_SAFETY_EN_CLIN_STIM` | in, from safety MCU | bit 13; one line gates all 21 channels, both modalities | bit fixed | [TACSDRV §4.2, §5.1] |
| same line, MCU pin | out of safety MCU | GPIOB bit 8 (PB8); logic level and polarity at the driver not specified | in code | [firmware/safety_mcu/include/np_safety_config.h:132-133] |
| Digital control/sense link hub to PAN | bidirectional | bus type, rate, pins not specified | only "a digital control/sense link" | [TACSDRV §4.1.1(c)] |
| Compliance-supply pair hub to PAN | in | not specified | follows Q3 recommendation; OPEN | [TACSDRV §4.1.1(c),(d)] |
- Plugs into: cap tail at the PAN (cap side) and through the single posterior parting-plane boss to the Hub PCB, if the recommendation is taken [TACSDRV §4.1.1(c)]
- Cap tail reaches the PAN through "no pogo contact and no analog mux"; the stage does NOT use the N4 socket crosspoint [TACSDRV §4.1.1(b); NP-HW-EEGNET-001 §6.2 `REQ-NET-16`]
- Boss contact groups today: {N1 power}, {N2/N5 digital+safety}, {N4 post-ADC digital}, {fluxgate/coil harness}, independent returns star-returned at the Hub PCB; no group is assigned to an A16 supply pair [NP-DRV-SHELL-002 §4.3]. The missing assignment is an (inference) from that list.
- Firmware frame `np_mod_clin_tacs_params_t`: **10 bytes packed**: `freq_mhz` u32 (mHz) @0, `amplitude_ua` u16 (peak µA per channel, limit 4000) @4, `channel_mask_lo` (ch 0-7) @6, `channel_mask_hi` (8-15) @7, `channel_mask_ext` (16-20 in bits 0-4, 5-7 reserved = 0) @8, `waveform` @9 [firmware/hub_control/include/np_hub_types.h:619-628]. Offsets counted from the struct.
- One frequency, one amplitude and one waveform per command, applied to a channel mask; no phase field exists [firmware/hub_control/include/np_hub_types.h:619-628]
- Waveform codes: 0 sine, 1 biphasic square, 2 triangle [firmware/hub_control/include/np_hub_config.h:299-302]
- Frame `np_mod_hd_tdcs_params_t`: target u8, montage u8, `current_ua` u16 (limit 2000), `ramp_s` u16 (minimum 30) [firmware/hub_control/include/np_hub_types.h:632-641]
- Channel map: identity, electrode i = channel i (`REQ-TCAP-02`); count 21 = `CLINICAL_TACS_MAX_CHANNELS` in the hardware profile [TACSDRV §4.2]
- Hub slots 14 (clinical tACS) and 15 (HD-tDCS); both drivers are stubs returning `NP_HUB_ERR_NOT_PRESENT` [firmware/hub_control/modules/np_mod_t2_stubs.c:5-20]

### 3. Circuit blocks needed
| Block | Required performance | Status | Cite |
|---|---|---|---|
| Current source ×21 | "rated for **4 mA continuous**... per channel and concurrent on all 21" (`REQ-TACSD-02`); 84 mA aggregate source current | binding in DRAFT; falls if `OI-TCAP-01` resolves by capability reduction | [TACSDRV §3.1, §3.3, §4.1.1(f)] |
| Waveform generation | charge-balanced biphasic, `sinusoidal`/`square`/`triangular`, 0.5-100 Hz; **arbitrary-waveform independence** per channel (`REQ-TACSD-03`): "nothing constrains 21 channels to share a phase"; a single shared generator must be shown to meet the protocol set | binding in DRAFT; the 0.5-100 Hz range is stale, see contradictions | [TACSDRV §3.1] |
| DC mode (HD-tDCS) | ≤2 mA DC, 30 s ramp; ≤5 channels (4×1 ring), 10 (bilateral) | as stated | [TACSDRV §3.1] |
| Mode control | waveform class **declarable per session**; no DC/AC mixing on a channel in one session (`REQ-TACSD-07`) | binding in DRAFT | [TACSDRV §5.2] |
| Sense path ×21 | rated 4 mA continuous like the source; purpose is the `OI-FMEA-09` commanded-vs-delivered cross-check and SHDR divergence flag, **not** the interlock input (`REQ-TACSD-08`) | accuracy, bandwidth, ADC: not specified; accuracy "follows from the divergence threshold", which is "not yet set" | [TACSDRV §3.1, §5.3] |
| Compliance supply | V_c not specified "anywhere in the document set". Indicative only: 4 mA × 5 kΩ = 20 V; 4 mA × 10 kΩ (abort threshold at 1 kHz) = 40 V. PAN 24 V rail usable only if V_c ≤ ~20 V; "cannot be assumed to be enough" | OPEN `OI-TACSDRV-02` | [TACSDRV §3.2, §4.1.1(d)] |
| Supply magnetics | on the Hub PCB, away from the inner-bowl fluxgates; or none if an existing rail serves | RECOMMENDED | [TACSDRV §4.1.1(d)] |
| Per-channel disable (optional) | must be specified as a **Class B availability gate**, never a safety control (`REQ-TACSD-06`) | binding in DRAFT | [TACSDRV §5.1] |
| Topology ban | no grouping of supplies or sense amplifiers by 0-7 / 8-15 / 16-20 (`REQ-TACSD-05`) | binding in DRAFT | [TACSDRV §4.2] |
| Accuracy, resolution, DC offset, output impedance, crosstalk, noise, THD, open/short protection, ESD, isolation | not specified | absent | [TACSDRV §3, §8: none stated] |
| ID / authentication | not specified | absent | [TACSDRV: none stated] |

### 4. Mechanics
- Dimensions, mass, materials, enclosure, mounting, ingress, cleaning, cable strain: not specified [TACSDRV §2, §8]
- Board area is explicitly "not bounded" [TACSDRV §8]

**Siting analysis outcome (§4.1.1). RECOMMENDED, NOT DECIDED (`OI-TACSDRV-01` OPEN, a G1 PCB-layout decision)**
| Question | Recommendation | Deciding reasons | Cite |
|---|---|---|---|
| Q1 artifact | **Own T2-only board**; A16 keeps its register row, no fold into A9 (Hub PCB) | T1 would otherwise carry a T2-only stage; Hub PCB is not at the PAN; A9 already has 19 open items | [TACSDRV §4.1.1(a),(e)] |
| Q2 location of 21 sources + sense | **At the posterior aggregation node (PAN)**, inside the shield | cap tail lands there; else 21 in-band analog lanes cross the one parting-plane aperture as a fifth contact group; drive length exposed to TMS dB/dt is tail only; A16.4 and the cap connector become one interface on one board | [TACSDRV §4.1.1(c)] |
| Q3 compliance switching stage | **Hub PCB**, or nowhere if an existing rail serves | magnetics away from fluxgates; loss on the fan-served side (`OI-HUB-C19` precedent) | [TACSDRV §4.1.1(d)] |
- Magnetic-field argument between sitings is "neutral" [TACSDRV §4.1.1(c)]
- **Falsifier, heat at the PAN:** worst case V_c × 84 mA, ~3.4 W at 40 V, "at the occiput, inside the shielded envelope where the 42 °C scalp limit applies"; no thermal document covers the PAN. If it cannot be rejected, Q2 falls to the Hub PCB and the boss carries 21 analog lanes (`OI-TACSDRV-04`). Must be settled before **MECH-1** tools the boss [TACSDRV §4.1.1(f)]
- `OI-TACSDRV-01` closes on two things only: the principal takes the recommendation, and `OI-TACSDRV-04` discharges Q2 [TACSDRV §9]

**PAN (posterior aggregation node), the proposed host**
- Location: on L1 at the occiput centreline, co-sited with the standalone blind-mate boss for the fluxgate/coil harness [NP-DRV-SHELL-002 §4.2]
- Hosts: inner-bowl end of the cluster bus, ADS1299 bank, tES driver interface, PDN feed point; all 18 cluster tails converge there, laminated into L1 [NP-DRV-SHELL-002 §4.2]
- Tier-specific already: ADS1299 bank 8 channels on T1, 21 on T2 [TACSDRV §4.1.1(g)]
- Factory-only assembly, on a laminated carrier [TACSDRV §4.1.1(g)]
- Artifact register: the PAN now has a row, **A25** (added 2026-09-25): governing spec "none", drawing package "PCB", no risk register, F1 fails; "recorded against `OI-TACSDRV-03`, and conditional on `OI-TACSDRV-01`" [NP-ART-001 §2.5 line 137, §9 line 312]
- PAN outline, height, available area, thermal path: not specified in the source [TACSDRV §4.1.1(f), §9 `OI-TACSDRV-04`]

### 5. Safety limits and interlocks
| Limit | Value | Enforced by | Built? | Cite |
|---|---|---|---|---|
| Clinical tACS amplitude | ≤4 mA peak per channel | main MCU, "when built it REFUSES above the limit and never clamps" | hub driver not built | [TACSDRV §3.1; np_hub_types.h:622-623] |
| HD-tDCS current | ≤2 mA DC per electrode | `np_hd_stim_start` refuses above | library yes; hub driver not built | [np_hub_types.h:632-640] |
| DC charge | 150 mC/cm² × declared area per session, per electrode, commanded | safety MCU | in firmware | [TACSDRV §5.2] |
| Charge-balanced | 40 µC/cm² × declared area per phase, commanded; no session integral | safety MCU | in firmware, but see area finding below | [TACSDRV §5.2] |
| Undeclared waveform class | held out of `granted_mask` (fail-closed) | safety MCU | in firmware | [TACSDRV §5.2] |
| Class C cutoff | `NP_SAFETY_EN_CLIN_STIM`, all-or-nothing for 21 channels | safety MCU | line defined; no driver to receive it | [TACSDRV §5.1] |
| Tier gate | T1-identity unit must never grant the line (`REQ-UPG-01`) | safety MCU | not in force until `OI-UPG-08` | [TACSDRV §4.1.1(g) Rev 4; CLAUDE.md §4.2] |
| Commanded vs delivered cross-check | threshold not set | hub (Class B) | built, but "unvalidated placeholders" and the delivered-current read "is a HAL stub with no hardware behind it" | [TACSDRV §5.3; NP-FMEA-001 lines 443-449] |
| Montage distinctness | `np_hd_montage_validate()` | main MCU | in firmware | [TACSDRV §4.2] |
- **Unsatisfiable row:** 4 mA into the 0.0962 cm² pellet exceeds the 40 µC/cm² per-phase limit by 660× at 0.5 Hz and 3.3× at 100 Hz; 2 mA is 34.6× the 6.0 A/m² limit. "It must not reach a silicon selection" (`OI-TCAP-01`, `REQ-TACSD-04`) [TACSDRV §3.3]

### 6. Readiness
| Deliverable | Ready? | Blocked by |
|---|---|---|
| Schematic | **No** | silicon `OI-TCAP-03`; compliance voltage and electrode impedance `OI-TACSDRV-02`; permissible current `OI-TCAP-01`; sense accuracy `OI-FMEA-09`; connector `OI-TCAP-05` [TACSDRV §8]. A block diagram from §3 above can be drawn (inference) |
| PCB | **No** | the above, plus siting `OI-TACSDRV-01` and PAN heat `OI-TACSDRV-04` [TACSDRV §9] |
| CAD | **No** | no dimension exists; siting `OI-TACSDRV-01`; boss contacts before MECH-1 [TACSDRV §6, §9] |
- FAI: `NP-FAI-TACSDRV-001` is a "named absence", failing F1, F2, F4; "No FAI item anywhere inspects the driver" [TACSDRV §6]

## A17 T2 clinical electrode cap, 21-channel wet gel (T2 only), with the A25 host node
Source: `docs/np_hw_tcap_001.md` = NP-HW-TCAP-001 Rev 4 (2026-12-15), **DRAFT, no approver**. Short form: [TCAP §n]. It specifies **wiring only**; mechanics, sizing, materials, cable and connector are out of its scope [TCAP §1, §8]. "§3 binds immediately" [TCAP front matter, Gate]. Cost content omitted.
Register row A17: "DRAFT, no mechanical content", no drawing, no risk register, FAI `NP-FAI-TCAP-001` a named absence failing F1, F2, F4 [NP-ART-001 §2.5 line 129].

### 1. Parts list
| Part | Qty | Part no. / class | Status | Cite |
|---|---|---|---|---|
| Scalp electrode, dual-rated (qEEG + stimulation) | 21 | Ag/AgCl sintered pellet, 3.5 mm dia, 0.0962 cm²; no part number | dia OPEN: "3.5 mm is an EEG-electrode dimension carried into a stimulation duty" (`OI-TCAP-01`) | [TCAP §2, §4.2, §8] |
| Reference electrode | 1, net-borne at FCz | not specified | baseline | [TCAP §5] |
| DRL electrode | 1, net-borne | site and part not specified | baseline | [TCAP §5] |
| Conductors | **23** or **44**, plus guard | carbon-loaded polymer guard; conductor material not specified | OPEN `OI-EEGNET-07` | [TCAP §5] |
| Cap connector | 1 posterior | not selected | OPEN `OI-TCAP-05` | [TCAP §5, §8] |
| Fabric/net, electrode housings | not specified | not specified | OPEN `OI-TCAP-05`, `OI-TCAP-06` | [TCAP §8] |
| Gel | not specified (type "wet gel") | not specified | no entry | [docs/reference/modality-stack.md:116] |

### 2. Electrical interface

**BINDING electrode-to-driver-channel map (`REQ-TCAP-02`, identity, complete)** [TCAP §3]
"One electrode, one channel, no sharing in either direction." The mask column is derived from TCAP §2's byte split.

| Ordinal | Electrode | MNI (x, y, z) mm | Driver channel | Wire mask byte : bit |
|---|---|---|---|---|
| 0 | Fp1 | (−21, 66, 5) | 0 | `channel_mask_lo` : 0 |
| 1 | Fp2 | (21, 66, 5) | 1 | `channel_mask_lo` : 1 |
| 2 | F7 | (−51, 26, −2) | 2 | `channel_mask_lo` : 2 |
| 3 | F3 | (−35, 36, 64) | 3 | `channel_mask_lo` : 3 |
| 4 | Fz | (0, 31, 75) | 4 | `channel_mask_lo` : 4 |
| 5 | F4 | (35, 36, 64) | 5 | `channel_mask_lo` : 5 |
| 6 | F8 | (51, 26, −2) | 6 | `channel_mask_lo` : 6 |
| 7 | FC3 | (−40, 14, 67) | 7 | `channel_mask_lo` : 7 |
| 8 | FC4 | (40, 14, 67) | 8 | `channel_mask_hi` : 0 |
| 9 | T7 | (−70, −17, −2) | 9 | `channel_mask_hi` : 1 |
| 10 | C3 | (−55, 0, 67) | 10 | `channel_mask_hi` : 2 |
| 11 | Cz | (0, −10, 83) | 11 | `channel_mask_hi` : 3 |
| 12 | C4 | (55, 0, 67) | 12 | `channel_mask_hi` : 4 |
| 13 | T8 | (70, −17, −2) | 13 | `channel_mask_hi` : 5 |
| 14 | P7 | (−51, −55, −2) | 14 | `channel_mask_hi` : 6 |
| 15 | P3 | (−35, −55, 64) | 15 | `channel_mask_hi` : 7 |
| 16 | Pz | (0, −65, 75) | 16 | `channel_mask_ext` : 0 |
| 17 | P4 | (35, −55, 64) | 17 | `channel_mask_ext` : 1 |
| 18 | P8 | (51, −55, −2) | 18 | `channel_mask_ext` : 2 |
| 19 | O1 | (−21, −85, 5) | 19 | `channel_mask_ext` : 3 |
| 20 | O2 | (21, −85, 5) | 20 | `channel_mask_ext` : 4 |
- Checked: all 21 rows agree with firmware; `bun scripts/check-tcap-map.ts` returned PASS on this checkout [scripts/check-tcap-map.ts; TCAP §6 `REQ-TCAP-07`]
- The ordinal is the electrode's identity everywhere: enum, name/MNI index, mask bit and **the cap's physical conductor ordinal**; "There is no second numbering and no translation table" (`REQ-TCAP-01`) [TCAP §2]
- `channel_mask_ext` bits 5-7 reserved, written clear; byte boundaries carry no meaning and nothing may be grouped by them [TCAP §2]
- If the document and firmware disagree, "the firmware is wrong" [TCAP §6]
- If sharing is ever reintroduced: no two electrodes on one channel within one ring radius (~60 mm) (`REQ-TCAP-03`) [TCAP §3]
- A two-conductor site keeps one ordinal and one driver channel; the second conductor is a recording path (`REQ-TCAP-06`) [TCAP §5]
- Connector pinout: not specified; no pin order is stated beyond the conductor ordinal rule [TCAP §2, §8]

| Conductor group | Direction | Level | Cite |
|---|---|---|---|
| 21 stimulation conductors | driver to electrode | **4 mA continuous** each, termination and every series switch or contact included (`REQ-TCAP-04`), **concurrent on all 21** (`REQ-TCAP-05`); voltage not specified (`OI-TACSDRV-02`) | [TCAP §4.1, §8] |
| Recording path (same conductor at 23; 21 separate at 44) | electrode to ADS1299 bank at the PAN | EEG level; 500 Hz sampling | [TCAP §5; NP-FW-HD-001 §3.1] |
| Reference (FCz), DRL | in / out | not specified | [TCAP §5] |
| Guard | driven from the DRL | not specified | [TCAP §5] |

| Conductor count case | Count | Cite |
|---|---|---|
| Concurrent TMS **and** full 21-channel tES required | 21 × 2 + ref + DRL = **44** + guard | [TCAP §5] |
| Not required | 21 + ref + DRL = **23** + guard | [TCAP §5] |
- Reason for two conductors: recording wants ≥5 kΩ series resistance during a TMS pulse; stimulation cannot have it (10 kΩ at 2 mA = 20 V and 40 mW in the puck) [TCAP §5]; stimulation path wanted <50 Ω [NP-HW-EEGNET-001 §6.4]
- Plugs into: the **posterior aggregation node (A25)** on L1, where the ADS1299 bank sits; "no pogo contact and no analog mux", never crosses the parting-plane boss (`REQ-NET-16`) [NP-HW-EEGNET-001 §6.2]
- ADS1299 count at the PAN: T1 one, T2 three (8-channel part) [NP-REG-UPG-001 line 167]
- Nothing in the record puts an outer-bowl opening for the cap connector [NP-REG-UPG-001 line 168]
- A1/A2 linked-ear reference comes from the VNS clip pads over its 6-pin cable, not from the cap [NP-HW-EEGNET-001 §6.6]

### 3. Circuit blocks needed
| Block | Required performance | Status | Cite |
|---|---|---|---|
| Drive | A16 driver stage, see tacsdrv part | no silicon `OI-TCAP-03` | [TCAP §8] |
| Impedance check | per electrode, **1 kHz AC**, abort above **10 kΩ**; per-hemisphere check before a bilateral montage | figures carried from NP-FW-HD-001; injection circuit not specified | [TCAP §4.3] |
| Ramp | 30 s in and out | firmware | [TCAP §4.3] |
| Inter-electrode impedance matrix | safety MCU measures it before any tES enable (`REQ-NET-10`); applies to the net architecture | hardware path from the PAN to the safety MCU not specified | [NP-HW-EEGNET-001 §5.5] |
| Series resistance in puck | in the puck, not at the connector (`REQ-NET-17`); ≥5 kΩ recording lead for T2 | value for T2 not fixed | [NP-HW-EEGNET-001 §6.3, §6.4] |
| Cap identity / authentication / presence | not specified | absent | [TCAP: none stated] |

### 4. Mechanics
- Topology: a **tree** to one posterior connector, **no closed conductive ring at any scale**, all leads co-routed in one flat bundle [TCAP §5]
- Guard is resistive (carbon-loaded polymer), not metallic braid [TCAP §5]
- Dimensions, head sizing, size count, materials, mass, ingress, cleaning, bend/strain relief, tail length: not specified (`OI-TCAP-05`) [TCAP §8]
- Donned under the helmet, inside the Faraday envelope [NP-REG-UPG-001 line 168]
- Electrode enlargement scale: 2 mA inside 6.0 A/m² needs 3.33 cm², a **20.6 mm** diameter pellet; one of three resolutions, not chosen [TCAP §4.2]
- Net rules said to bind the cap's **topology** are EEGNET §6.2; the EEGNET §5 rules below are for the T1 net, with the T2 net "Out of scope here... same architecture", so their force on the cap is an (inference) [TCAP §5; NP-HW-EEGNET-001 §5 line 1391]

| EEGNET §5 rule | Value | Cite |
|---|---|---|
| REQ-NET-01 | net occludes ≤8 % of any tile aperture | [NP-HW-EEGNET-001 §5.1] |
| REQ-NET-02 | ≥97 % transmittance at 660, 810, 1064, 1170 nm for elements in an aperture | [NP-HW-EEGNET-001 §5.2] |
| REQ-NET-04 | zero ferromagnetic content, ≤1 nAm² remanent; no nickel underplate, connector included | [NP-HW-EEGNET-001 §5.4] |
| REQ-NET-05 / -06 | conductors ≥1 kΩ end to end / no continuous metallic film | [NP-HW-EEGNET-001 §5.4] |
| REQ-NET-08 / -09 | creepage ≥25 mm between stimulating pucks / leakage ≥10 MΩ dry, ≥100 kΩ after sweat soak | [NP-HW-EEGNET-001 §5.5] |
| REQ-NET-11 / -12 / -13 | electrode rise ≤2 °C under rTMS / no ferrite / loop ≤2 cm² | [NP-HW-EEGNET-001 §5.6] |

### 5. Safety limits and interlocks
| Limit | On the 3.5 mm pellet | Enforced by | Built? | Cite |
|---|---|---|---|---|
| L1: 2 mA per electrode (HD-tDCS) | 207.9 A/m² | main MCU (`np_hd_stim.c` rejects above) | yes in library; T2 hub driver a stub | [TCAP §4.2] |
| Clinical tACS 4 mA | 415.8 A/m² | app/compiler; hub driver not built | partly | [TCAP §4.1, §4.2] |
| L2: 6.0 A/m² | permits **57.7 µA** | **nobody**: "no production consumer at all" (`OI-TCAP-02`) | no | [TCAP §4.2] |
| L3: 40 µC/cm² per phase = 3.85 µC | sine peak: **6.0 µA** at 0.5 Hz, **0.48 mA** at 40 Hz, **1.21 mA** at 100 Hz | safety MCU | in firmware, but clinical tACS declares no area (see contradictions) | [TCAP §4.2] |
| DC: 150 mC/cm² per session = 14.4 mC | "reached in seconds"; at 2 mA about 7.2 s (inference, 14.4 mC / 2 mA) | main MCU at 95 % trip + safety MCU | in firmware | [NP-FW-HD-001 §3.3; docs/status/pending-decisions.md:1184 `OI-HLIM-09`] |
| Impedance ≤10 kΩ at 1 kHz | abort | HD-tDCS module | library; no hardware | [TCAP §4.3] |
| Distinct electrode and channel per montage | n/a | `np_hd_montage_validate()` | yes | [TCAP §3] |
- **The three limits cannot all hold.** "This document does not pick a winner." 2 mA is 34.6× L2; 4 mA is 69.3× L2 and exceeds L3 by 660× / 8.3× / 3.3× at 0.5 / 40 / 100 Hz. "It is a specification defect that must not reach a cap drawing." (`OI-TCAP-01`) [TCAP §4.2]

### 6. Readiness
| Deliverable | Ready? | Blocked by |
|---|---|---|
| Schematic / wiring diagram | **Partly**: the 21-row map, 4 mA rating, reference, DRL and tree topology are usable | count `OI-EEGNET-07`; connector `OI-TCAP-05`; voltage rating `OI-TACSDRV-02` [TCAP §5, §8] |
| PCB (tail flex, connector, A25 landing) | **No** | above, plus A25 has no specification and depends on `OI-TACSDRV-01` [NP-ART-001 line 137] |
| CAD | **No** | electrode diameter `OI-TCAP-01` ("any cap drawing"); mechanics, sizing `OI-TCAP-05` [TCAP §9] |

### A25 Posterior aggregation node (PAN): siting outcome relevant to the cap
- Governing spec: **none**; risk register: none; F1 fails; PCB drawing package; conditional on `OI-TACSDRV-01` [NP-ART-001 §2.5 line 137]
- Position: L1 at the occiput centreline, co-sited with the fluxgate/coil blind-mate boss; hosts the ADS1299 bank, inner end of the cluster bus, tES driver interface, PDN feed; 18 cluster tails land there [NP-DRV-SHELL-002 §4.2]
- Siting analysis: driver on its **own T2-only board at the PAN**, compliance magnetics on the Hub PCB (or none). **RECOMMENDED, not decided** [NP-HW-TACSDRV-001 §4.1.1]
- Consequence for the cap: A16.4 termination and the cap connector "become one interface" on one board, and drive length exposed to TMS is the tail only [NP-HW-TACSDRV-001 §4.1.1(c)]
- Falsifier: PAN heat, about V_c × 84 mA (~3.4 W at 40 V); if it fails, the drivers go to the Hub PCB and the boss carries 21 analog lanes; answer before MECH-1 (`OI-TACSDRV-04`) [NP-HW-TACSDRV-001 §4.1.1(f)]
- The cap tail lands at the PAN under either outcome [NP-HW-TACSDRV-001 §4.1.1(c)]

# Part 3. Artifacts A18 to A27

## A18 T1 tES stimulation pads and leads (tDCS; BES/tACS)

T1. **No governing specification exists** (register: spec "none", tooling "none", risk "partial only", FAI fails F1). The part exists only as a decision (P-1, accepted 2026-09-23) and as constants in the hardware profile. [NP-ART-001 §2.5 A18; NP-FW-MMSOCK-001 Rev 2 banner P-1]
The register calls it "the one that matters now": "safety-relevant geometry with no specification, no tolerance and no incoming inspection". [NP-ART-001 §2.5 note]

### 1. Parts list

| Part | Quantity | Part number / package | Status | Cite |
|---|---|---|---|---|
| tES pad, 25 cm² each, one part shared by tDCS and BES/tACS | One pair is driven at a time (2 pads). Quantity in the box not specified; no pad is named in the Home Standard box contents | not specified | PROVISIONAL area; everything else absent | [hardware/profiles/hw-v1.json:7-11, `TDCS_DRIVEN_PAIRS`; commercial-model.md §2.1 box contents] |
| Lead(s) | not specified | not specified | OPEN `OI-MMSOCK-11` | [NP-FW-MMSOCK-001 §10] |
| Connector | not specified | not specified | OPEN `OI-MMSOCK-11`; `OI-NASAL-07` asks for one accessory connector decision "once across A11, A12, A13 and A14", and does not list A18 | [NP-FW-MMSOCK-001 §10; NP-HW-NASAL-001 §9 OI-NASAL-07] |
| Pad holder or retention on the head | not specified ("the pad clipped to a site" is the only wording) | not specified | absent | [NP-NPPS-REF-001 §4.5] |
| Skin interface (sponge, saline, hydrogel, gel holder) | not specified | not specified | absent. The record only notes that conventional tES separates metal from skin with "a sponge or a gel-filled holder" | [NP-FW-MMSOCK-001 §3.6.2] |

### 2. Electrical interface

| Item | Value | Status | Cite |
|---|---|---|---|
| Topology | Pads sit **outside the hex lattice**. The helmet's only electrode network (N4) does not serve them | decided 2026-09-23 | [NP-FW-MMSOCK-001 P-1, §10 OI-MMSOCK-11] |
| Where it plugs in | Not chosen. The hub accessory port "as cervical VNS does, is the precedent" (not a decision) | OPEN `OI-MMSOCK-11` | [NP-FW-MMSOCK-001 §10] |
| Pins, conductors, shield, cable length | not specified | OPEN | [NP-FW-MMSOCK-001 §10] |
| tDCS current | 0.1 to 2 mA DC; hub refuses above 2000 µA | decided, built in hub | [CLAUDE.md §3; firmware/hub_control/include/np_cmd_limits.h:37] |
| BES/tACS current | ≤ 1 mA, amplitude is **peak**; hub refuses above 1000 µA | decided, built in hub | [np_cmd_limits.h:36; firmware/hub_control/include/np_hub_types.h:447-454] |
| BES/tACS frequency, waveform | 0.5 to 40 Hz (500 to 40000 mHz); sine or biphasic square | decided | [np_cmd_limits.h:43-44; np_hub_config.h:259-260] |
| tDCS ramp | ≥ 30 s up and down, commanded by the hub | decided, built in hub | [np_shared_constants.h:62; modality-stack.md §3 item 5] |
| Pairs driven | **1** (principal, 2026-12-11), although the language allows 3 | decided for version 1 | [hw-v1.json `TDCS_DRIVEN_PAIRS`; OI-NPPS-TES-01] |
| Sites a pad may be commanded to | 19 scalp 10-20 positions: Fp1 Fp2 F7 F3 Fz F4 F8 T7 C3 Cz C4 T8 P7 P3 Pz P4 P8 O1 O2 (wire codes 0 to 18). Earlobes excluded: "a 25 cm² pad does not fit on an earlobe" | Principal's ruling, "not derived from the pad hardware" (`UC-395`) | [hw-v1.json `TES_SITES`; NP-NPPS-REF-001 §4.5] |
| BES/tACS sites today | The compiler **always writes F3 and F4**; the language has no BES site field | as built (`OI-NPPS-TES-03`) | [np_hub_types.h:446-450] |
| Polarity | tDCS: first site is the anode, no polarity field. The lead set must therefore let the hub route either pad as anode (inference) | built in software | [NP-FW-HUB-001 REQ-FWHUB-133] |
| Command frames | `np_mod_tdcs_params_t` (anode_site, cathode_site, current_ua, ramp_s, electrode_area_mcm2; 8 bytes); `np_mod_bes_tacs_params_t` (site_a, site_b, freq_mhz, amplitude_ua, waveform, phase_deg; 8 bytes) | built | [np_hub_types.h:447-472; NP-FW-HUB-001 REQ-FWHUB-133(c)] |
| Enable lines (safety MCU, active-low open-drain) | BES/tACS PB0, enable bit 5; tDCS PB1, enable bit 6 | built in firmware | [firmware/safety_mcu/include/np_safety_config.h:96-119; firmware/common/include/np_spi_wire_types.h:145-146] |
| Impedance sense | ADC channel 5 (tDCS) and 6 (BES/tACS), 1 kHz excitation from TIM3 | "ALL PROVISIONAL" (`OI-SWCI-34`) | [np_safety_config.h, "Impedance analog front end"] |

### 3. Circuit blocks needed

| Block | Required performance on record | Status | Cite |
|---|---|---|---|
| Stimulation current source | One DAC shared by tDCS and BES/tACS ("both use the same stimulation DAC hardware"), two separate enables. No part, topology, resolution, accuracy or bandwidth | HAL stubs `OI-STIM-01` to `-04`, not built | [firmware/hub_control/modules/np_mod_stim.c:1-30] |
| Compliance supply | **not specified** for T1 tES. Implied floor: 2 mA into the 10 kΩ accept limit is 20 V (inference) | absent | [np_safety_config.h `NP_IMPEDANCE_MAX_OHM`; np_cmd_limits.h:37] |
| Pad routing switch or fixed wiring | Software hands the driver two site codes; what maps a site to a conductor is not specified. If the wearer places the pads by hand no switch is needed, only polarity (inference) | absent | [NP-FW-HUB-001 REQ-FWHUB-134] |
| Impedance measurement | 1 kHz AC for 50 ms before enable; pass 1 Ω to 10 kΩ. The 1 Ω floor rejects only a 0 Ω fault reading. Reference leg 10 kΩ "UNCALIBRATED" | limits built; analog front end specified nowhere (`OI-SWCI-34`, `OI-FMEA-14`) | [np_safety_config.h, "Impedance check"] |
| Delivered-current sense | Reads µA per pair; compared with the command. Placeholder trip: 10 %, 100 µA floor, 3 consecutive 1 s snapshots | read is a stub (`OI-STIM-06`); thresholds PLACEHOLDER | [np_mod_stim.c:26-29; np_hub_config.h:445-447] |
| Charge read | session total in µC | stub `OI-STIM-07` | [np_mod_stim.c:30] |
| Hardware current limit | not specified | absent | [no entry found; FMEA-M03-02 calls driver-stuck-on "the residual hazard inherent to a commanded-dose control", NP-FMEA-001 §3.3] |
| Accessory ID | not specified | absent | [NP-ART-001 §2.5 A18] |

### 4. Mechanics

- **Pad contact area: 25.0 cm² per electrode, PROVISIONAL, not measured.** Source `hardware/profiles/hw-v1.json:7-8` (`TES_PAD_AREA_CM2`); generated as `NP_HW_V1_TES_PAD_AREA_MCM2 25000U` in `firmware/common/include/np_hw_profiles.h`. [hw-v1.json:7-11]
- Area tolerance: not specified. The direction is fixed: the specification must have "the area tolerance on the safe side of the constant". The interlock divides by the constant, so a pad **smaller** than declared is under-protected in density; see Raw contradictions for the record's opposite wording. [NP-ART-001 OI-ART-11]
- The area is one electrode, "not the montage total". [NP-NPPS-REF-001 §4.5]
- Room to shrink the declared area is small: `08-adhd-focus` (1.5 mA, 40 min, 3.60 C) needs **24.0 cm²** at 150 mC/cm²; `clinical-30` needs 20.0 cm². BES/tACS at 1 mA, 0.5 Hz sits at 25.5 of 40 µC/cm² (64 %). [NP-FW-MMSOCK-001 §3.6.2; np_hub_config.h:349] A declared area below 24.0 cm² would cut that shipped protocol short (inference).
- Shape, thickness, radius of curvature, edge treatment, materials, mass, retention force, lead exit and strain relief: not specified. [NP-ART-001 OI-ART-11: "no drawing, tolerance, material or incoming inspection"]
- Contact with hair, cleaning, reuse count and biocompatibility: not specified. A18 has no consumable row (the "PDMS hydrogel pads" row belongs to the VNS clip). [commercial-model.md §2.3; modality-stack.md §3 item 6]
- How a 25 cm² pad fits under the inner bowl with tiles seated: not specified anywhere. "No document yet says where those pads can be placed". A 25 cm² pad is larger than a 40 mm hex face (13.85 cm²). [hw-v1.json `TES_SITES` note; NP-FW-MMSOCK-001 §3.6.2]

### 5. Safety limits and interlocks

| Limit | Value | Enforced by | Built? | Cite |
|---|---|---|---|---|
| tDCS session charge | **150 mC/cm² per session per electrode** × 25 cm² = 3750 mC per session (product is inference). At 2 mA one session reaches it "in roughly 31 min on a standard pad" | Safety MCU, commanded dose | yes; figure PROVISIONAL pending Regulatory (`OI-CHARGE-06`) | [np_safety_mcu_constants.h:13; NP-RISK-002 §4.7] |
| BES/tACS phase charge | **40 µC/cm² per phase** × 25 cm² = 1000 µC per phase (product is inference) | Safety MCU | yes | [np_safety_config.h:327, 363-364] |
| Area must be declared | Channel stays off until a valid area arrives, for both channels | Safety MCU geometry gate, fail-closed | yes; BES arm "pending SW-01 review" | [firmware/safety_mcu/src/np_charge_monitor.c:299-326; NP-FW-MMSOCK-001 front matter] |
| tDCS area in descriptor must equal the profile | Whole protocol refused, reason 51 | Hub | yes | [NP-FW-HUB-001 REQ-FWHUB-106; np_chan_decl.c:34] |
| Contact impedance | Enable withheld until 1 Ω to 10 kΩ passes | Safety MCU | logic yes, analog front end no | [np_impedance_check.c; np_safety_config.h] |
| Mid-session contact loss | Written as 1 Hz monitoring with cutoff above 5× baseline | nobody: "its continuous monitoring is not in the code" | **no** (`OI-FMEA-05`) | [NP-FMEA-001 §3.6 FMEA-M06-03, §4 summary row SW01-M06] |
| tDCS ramp | 30 s | Hub, validator and compiler; "The safety MCU enforces no ramp", and every safety cutoff is a step at the electrode | hub yes; hazard FMEA-M01-06 unscored (`OI-FMEA-15`) | [modality-stack.md §3 item 5; NP-FMEA-001 §3.1] |
| Back-to-back sessions | No limit. Count resets each session and on device reset | nobody | none (`RISK-TESPAD-01`, unscored, `OI-RISK2-12`; `OI-HLIM-17`) | [NP-RISK-002 §4.7] |

The pad's own hazards, area included, have no risk entry. [NP-RISK-002 §4.7 "Not entered"]

### 6. Readiness

| | Start today? | Blocked by |
|---|---|---|
| Schematic | **Partly.** Current ranges, enables, measurement method and accept limits are known | compliance voltage and current-sense accuracy absent; connector and port `OI-MMSOCK-11`; impedance front end `OI-SWCI-34`; HAL `OI-STIM-01` to `-07` |
| PCB | **No** | no parts, connector or board assignment (`OI-MMSOCK-11`) |
| CAD | **No.** Only a 25 cm² face area exists | `OI-ART-11`, `OI-MMSOCK-11`; no shape, thickness, material or retention; no proven space under the bowl |

---

## A19 40 Hz vibrotactile pad (accessory, T1)

- **What it is:** a provisional wellness accessory delivering a 40 Hz stimulus to the skin at the temple; rank 1 of 19. Release waits on bench, limits and risk file, and a tolerability study. [accessories-roadmap.md "40Hz Vibrotactile Pad"; NP-ACC-PRIORITY-001 §5, OI-ACC-10]
- **Actuator:** the coin LRA and the DRV2605L are **retired** (2026-12-08): they cannot produce 40 Hz. Bench shortlist of voice coils, in order: Actronika HapCoil-Plus HC171785P (f0 45 Hz, about 20 × 35 mm); Titan Haptics TacHammer Carlton C-151L337V5R2 (about 35 to 80 Hz, 14 × 34 mm); Grewus HapForce 2 (16.6 × 16.6 × 27 mm). Figures are from search snippets, no datasheet read. OPEN. [NP-ACC-PRIORITY-001 OI-ACC-11]
- **Drive:** 40 Hz ± 0.5 Hz crystal-derived **sine**; candidate amplifiers MAX98357A class D or Renesas DA7280; ramp 2 s (no source, `UC-403`). Amplifier in hub or in pad is open. [accessories-roadmap.md, "Drive", "Firmware"]
- **Output:** 0.6 to 1.2 G peak at the skin, 100 % duty, 20 min target; range has no derivation (`UC-258`). [accessories-roadmap.md "Output spec"]
- **Electrical interface:** "3-pin pogo or JST" to the hub accessory port; no connector selected. A pad-side I2C driver "needs at least four conductors". Power 80 to 120 mW and port 500 mA both unsourced (`UC-260`, `UC-261`); a comparable voice coil is rated about 245 mW. [accessories-roadmap.md "Form factor", "Power draw"]
- **Form:** 30 mm diameter silicone overmould, Shore 30A contact face, height not fixed. [accessories-roadmap.md "Form factor"]
- **Mating boss (S2-F01, specified, marked INACTIVE):** 2 bosses, one per wing. Receiver Ø 30 ± 0.3 mm; envelope 34 × 34 × 5 ± 0.5 mm; detent undercut 0.5 +0.0/−0.1 mm at 3 ± 0.3 mm depth; release 3 to 6 N; connector pocket 10 × 6 × 4 +0.5/−0.0 mm at 6 o'clock with ≥ 1.5 mm clearance; 0.5 ± 0.1 mm Shore 30A overmould; 15 N axial and 10 N shear (analysis owed, `OI-TSHELL2-06`); PC/ABS UL94-V0. [NP-TOOL-SHELL-002 §3.1, §7]
- **Location:** temple region set; coordinate open until the wing has geometry (`OI-TSHELL2-09`). Must clear the temple LEDs, goggle arm and audio cup; the mastoid is excluded. [NP-TOOL-SHELL-002 §3.1]
- **Limits:** none in force. Proposed, not adopted: ≤ 1.2 G (0.64 G if the source's 0.2 mm is peak to peak), contact force ≤ 3.0 N, face ≤ 42 °C, and a safety-MCU enable line "it has none today" (`OI-HLIM-15`). [health-limits.md §9]
- **Firmware:** slot 16, driver is a stub, not gated by the safety MCU. [np_hub_config.h:121; np_mod_t2_stubs.c:99-105; np_session_runner.c:168]
- **Risk:** `RISK-VIBPAD-01` (vestibular), `RISK-VIBPAD-02` (skin), unscored. [NP-ART-001 §2.5 A19]
- **Absent:** actuator choice, pad height, connector, cable, ID, EEG pickup limit, mass.
- **Readiness:** schematic partly (sine and amplifier path; blocked by `OI-ACC-11`, `OI-NASAL-07`, `OI-HLIM-15` enable line). PCB no. CAD: boss yes in isolation, pad and boss placement no (`OI-ACC-11`, `OI-TSHELL2-09`).

## A20 TEC base-station chiller (accessory)

- **What it is:** a mains-powered, separate attached base station with a thermoelectric chiller; rank 5. Never in the head-worn assembly or the hub. [accessories-roadmap.md "Thermal Remote-Sink Accessories"]
- **Facts:** electrical draw 56 W at 6 tiles, 188 W at 20; rejects 90 W to the room at 6 tiles; continuous; Autonomous operation not possible with it. [NP-THERM-COOL-001 §6.7]
- **Coolant loop:** thermostatic tempering valve **mandatory**; module face must stay about 32 to 42 °C (scalp-gap dew point 31.1 °C); external chilled lines need closed-cell insulation. [NP-THERM-COOL-001 §6.7.3]
- **Interface:** cooling presence by accessory-port UID; effectiveness by coolant-return thermistor and pump-current check; absent or stale means "cooling NOT confirmed"; a manual entry may never raise a ceiling. Scheme unconfirmed (`OI-THCOOL-14`). [NP-THERM-COOL-001 §6.8]
- **Contradicted premise:** it attaches to "the hub heatsink that the BN-boss conductive via already terminates in", but SINK-D-2 states no such heatsink exists. See Raw contradictions.
- **Absent:** TEC part, pump, coolant, fittings, hose, enclosure, mains supply and its safety class, controls, thermal interface to the helmet, risk entry.
- **Readiness:** schematic no, PCB no, CAD no.

## A21 Hip ice / PCM pack (accessory)

- **What it is:** a hip-worn latent-heat pack with a liquid loop; rank 15; extends the ambient envelope only and does not shorten sessions on a 45 W brick. [accessories-roadmap.md]
- **Facts:** pump about 1 to 2 W from USB-C, power bank included; 182 g ice per 30 min at 6 tiles; 34 W through a 4 mm line at 0.13 m/s; pump hydraulic power under a milliwatt. [NP-THERM-COOL-001 §6.7]
- Same tempering, insulation, UID and return-temperature needs as A20; planning for a depleting store is open (`OI-THCOOL-12`). [NP-THERM-COOL-001 §6.7.3, §6.8]
- **Absent:** pack mass and envelope, PCM type, pump, connectors, harness, body-side temperature limit, risk entry; same missing heatsink interface as A20.
- **Readiness:** schematic no, PCB no, CAD no.

## A22 Tethered covers

| Cover | Facts that exist | Cite |
|---|---|---|
| Hub port covers | One anchor boss per port, Ø 1.0 mm × 0.5 mm; tether **≤ 20 mm free length, a hazard control** against the fan intake (`RISK-HUB-01`); silicone Shore 40 to 50A, compression fit | [NP-TOOL-HUB-001 §3 F-02] |
| Accessory port covers (3 per headset) | Shore 40A TPE + encapsulated steel disc + Shore 20A silicone fins; N42 magnetic, about 400 g pull; 3 fitted + 2 spare | [service-network.md §8.3] |
| Lens rim guard (2 per headset) | Shore 85A UV-stable TPU, clear; snap fit, retention ≥ 5 N and extraction ≤ 20 N; < 15 g; ΔE ≤ 2 after 200 h UVB | [NP-TOOL-LENS-001 §3.7, §4; service-network.md §8.3] |
| Guard tether and hook | Hook loop 4.0 ± 0.20 mm ID, 1.5 mm wall, one per goggle arm; lanyard 1.5 mm braided polyester, ≤ 45 mm free length, ≥ 50 N, Ø 3 mm snap ring; ≥ 4 mm clear of any shade | [NP-TOOL-LENS-001 §3.7 F-07, §5] |
| Wing dust cover (S2-F01) | Anchor Ø 4.0 × 3.5 mm, slot 2.0 × 2.5 mm; loop length open (`OI-TSHELL2-07`) | [NP-TOOL-SHELL-002 §3.1, §7] |

- The five zone-slot plugs are retired with the zone-module architecture. [service-network.md §8.3 note]
- **Absent:** a specification for any cover; the hub's port list and its connectors (`OI-HTOOL-08`); any proof that the 1.0 × 0.5 mm boss holds the 10 N pull (`OI-HTOOL-09`).
- **Readiness:** schematic and PCB not applicable. CAD: rim guard partly (needs the lens rim profile); port covers no (`OI-HTOOL-08`, `OI-HTOOL-09`, tether sweep `OI-HTOOL-05`).

## A23 Hard clamshell case

- **What it is:** in the box, replaces a soft pouch, doubles as the shipping container. [durability-maintenance.md §7.1; commercial-model.md §2.1]
- **Inputs on record:** stow removed blanking plugs (A26). The headset, hub and cables all ship in it for service. [NP-ART-001 §2.5 A23; docs/external-facing/service-depot.md:31]
- **Absent:** size, material, foam, mass, drop or ingress rating, latches, how many plugs it holds, transport test standard. Helmet exterior is about 186 mm crown radius, which bounds the cavity. (inference) [NP-HELMET-GEOM-001 §2 total row]
- **Readiness:** schematic and PCB not applicable. CAD no: needs the helmet and hub exterior; no open item owns the specification.

## A24 Fit frame: 5-position forehead bridge and occipital Boa assembly

- **Facts:** one adult size, 52 to 62 cm heads. Bridge: 5 positions, 5 mm steps. Boa dial: 10 cm range, 0.5 mm per click, 50,000 cycles; enclosed PTFE-lined lace channel. Reel and lace are purchased. [hardware-detail.md §4.4; NP-HELMET-GEOM-001 §4]
- **Hub segment of the channel:** CFRP-filled polymer wall with PTFE liner; bend radius ≥ 12 × lace OD, OD not on file (`OI-HTOOL-02`); no turn under 90°; isolated from the fan cavity. [NP-TOOL-HUB-001 §3 F-03]
- **Loads:** L1 must react head contact and Boa loads; no force value. The outer bowl also "mounts ear cups + Boa + latches". [NP-HELMET-GEOM-001 §3.2, §3.3 tables]
- **Registration:** no concentricity requirement exists; landing error is about 0.9 mm per 1 mm of head displacement, the dominant registration term (`OI-EEGNET-14`). [NP-HW-EEGNET-001 §8 OI-EEGNET-14]
- **Absent:** Boa part number, bridge geometry, lock method, pad material ("Material and contact not stated in any document read"), clamping pressure limit, drawing, risk entry. [docs/human-input/oi-ifu-09-body-contact-cleaning.md:34]
- **Readiness:** schematic and PCB not applicable. CAD partly: ranges and steps only; blocked by the lace OD and `OI-EEGNET-14`.

## A25 Posterior aggregation node (PAN)

- **What it is:** the board on L1 at the occiput centreline where all 18 cluster tails converge, co-sited with the blind-mate boss. It carries the inner end of the cluster bus, the ADS1299 bank, the "tES driver interface" and the 24 V PDN feed point. [NP-DRV-SHELL-002 §4.2]
- **Tier-specific:** T1 one ADS1299 (8 channels), T2 21 channels; no A16 mounting or T2 cap connector on T1. [NP-REG-UPG-001 §7.4 item 1; NP-HW-TACSDRV-001 §4.1.1 note]
- **Power:** vault feed about 35 W, 1.46 A at 24 V, from a boost stage on the hub PCB; switched by `VAULT_FEED_EN` from the safety MCU, fail-off. [NP-DRV-SHELL-002 §7, §6 tier table]
- **Topology rules:** power is a tree from the PAN, never a ring (`REQ-EMI-09`). Boss contact groups are segregated with independent returns: N1 power, N2/N5 digital and safety, N4 post-ADC digital, fluxgate/coil (`OI-SHELL2-02`, must settle before `MECH-1`). [NP-DRV-SHELL-002 §4.3]
- **Mechanics:** cluster tails static only, ≥ 12.5 mm bend radius; no bend within 5 mm of the boss; PAN to hub is blind-mate, no cable. [NP-DRV-SHELL-002 §8 bend table]
- **T2 option:** A16's 21 current sources recommended here, not decided. Worst-case dissipation V_c × 84 mA (about 3.4 W at 40 V), and **the PAN has no thermal budget** (`OI-TACSDRV-04`). [NP-HW-TACSDRV-001 §4.1.1, §9]
- **Absent:** outline, stack-up, connector to the boss, pin list, component list, thermal budget, a register specification.
- **Readiness:** schematic partly (T1: one ADS1299, N1 to N5 terminations; `OI-SHELL2-10` confirms the bank's site). PCB no (`OI-SHELL2-02`, `MECH-1`). CAD no.

## A26 Blanking plug for empty hex sockets

- **What it is:** fills an empty socket with the seal and retention of a live module, on the identical 40 mm flat-to-flat hex footprint. [NP-HELMET-GEOM-001 §3.1; NP-HW-HEXTILE-001 R-1]
- **Construction (lead recommendation):** overmoulded PC core, LSR seal face, opaque; separate mould from the A1 tile shell. [NP-HELMET-GEOM-001 §3.1; NP-ART-001 §2.5 A26]
- **Conductive insert (decided 2026-12-09):** small rigid PCB with two flat pads at a tile's `SEAT#` (pin 19) and `PGND` positions, joined by **1 kΩ**; hard gold ≥ 0.8 µm over nickel; last-to-mate order comes from the socket's spring-pin heights. [NP-DRV-SHELL-002 §6.2; NP-HW-HEXTILE-001 §7.1, §7.2]
- **Safety function:** an open or part-seated socket keeps its whole cluster's 24 V off, in hardware (REQ-SKT-02). Pull-up bound: R_pu > 1 kΩ × (VCC_3V3 / V_IL,max − 1). `VCC_3V3` stays live on an open socket. Residual S3 × P1 unverified until SH2-DRC-29. [NP-DRV-SHELL-002 §6.1, §6.2]
- **Retention:** cluster clamp and socket key; no tether; stowed in A23 when removed. [NP-TOOL-SHELL-002 §4.2]
- **Absent:** plug height, insert outline, resistor package and tolerance, seal compression, plug count per unit, inactive marking, specification (`OI-SHELL2-15` item 5).
- **Readiness:** schematic **yes** (two pads and one resistor). PCB partly: pad coordinates follow the socket layout, still open in CAD (`NP-HW-HEXTILE-001` HT-DRC-22). CAD partly: outline yes, height and seal follow the tile shell.

## A27 Temporal stability wing ×2

- **What it is:** snap-on wings that help centre the headset and carry the S2-F01 boss. A separate PC/ABS moulding with its own mould. [NP-HELMET-GEOM-001 §4; NP-TOOL-SHELL-002 §1.2, OI-TSHELL2-03]
- **Facts:** only the boss is specified (see A19). Boss material PC/ABS UL94-V0, Charpy notched ≥ 45 kJ/m², HDT ≥ 90 °C, draft ≥ 1°. [NP-TOOL-SHELL-002 §3.1, §6]
- **Constraint:** the boss gates the **wing's** first cut, not the shell's. [NP-TOOL-SHELL-002 §3, OI-TSHELL2-09]
- **Wiring:** the boss has a 10 × 6 × 4 mm connector pocket, but no lead route from the wing to the hub accessory port is described. [NP-TOOL-SHELL-002 §3.1]
- **Absent:** wing body geometry, snap interface to the outer bowl, snap force, skin-contact material, hub dock, risk entry. [NP-ART-001 §2.5 A27]
- **Readiness:** schematic and PCB not applicable. CAD no, except the boss.

# Part 4. Across the whole group

## 7. Contradictions

### 7.1 The ones that would put an error on a board or a drawing

Each of these was checked against the source a second time. The full lists follow in 7.2 to 7.10.

1. **Safety MCU pin clash.** Impedance sensing for VNS, tDCS, BES and cervical VNS uses ADC channels 4 to 7, and the driver sets GPIOA pins 4 to 7 to analog [firmware/safety_mcu/include/np_safety_config.h:408-413; platform/np_hal_impedance.c, `np_hal_imp_configure`]. The same file gives PA4 to PA7 to SPI1, the heartbeat link [np_safety_config.h:49, 275]. As written, the first impedance check would take the heartbeat pins away (inference). The cervical left and right channels, 8 and 9, would be PB0 and PB1 on the STM32G071 (inference; check the datasheet), which are the BES and tDCS enables [np_safety_config.h:117-119, 414-415]. The whole impedance front end is marked provisional (`OI-SWCI-34`), but no text found records the clash.
2. **Cervical VNS cutoff polarity.** `REQ-CVNS-09` says "enable GPIO low < 100 ms from detection" [NP-HW-CVNS-001 §3]. The enable lines are "active-LOW open-drain", so low means stimulation on [np_safety_config.h:96; NP-FW-CVNS-001 §5.1]. A board built to the requirement's wording would invert the cardiac interlock.
3. **Pad area: the record states the unsafe direction backwards.** `OI-ART-11` and the A18 note say a pad **larger** than the constant is unsafe [NP-ART-001 §2.5 note, §6]. NP-FMEA-001 says the hazard is an area "smaller than declared" [FMEA-M03-02, FMEA-M03-05]. Density is charge over real area, so the FMEA is right (inference): the pad's lower tolerance limit must not fall below the constant.
4. **4 mA does not fit the T2 electrode.** The driver and cap are rated for 4 mA on a 3.5 mm, 0.0962 cm² electrode. The density limit and the per-phase charge limit both forbid it, by up to 660× at 0.5 Hz [NP-HW-TCAP-001 §4.2, `OI-TCAP-01`].
5. **Clinical tACS declares no electrode area.** The hub declares its waveform and phase but no area [firmware/hub_control/src/np_chan_decl.c:157-169], so the safety MCU uses its 25 cm² default, about 260× the electrode [docs/human-input/oi-sw03-01-refusal-independence-table.md:114]. The driver is a stub, so nothing is live today. No owning open item was found.
6. **The T2 cap has no Oz.** The binding 21-channel map has O1 and O2 only [NP-HW-TCAP-001 §3]. The T2 montage and the photoparoxysmal cutoff both name Oz [docs/reference/modality-stack.md:96, 116; NP-DT-001 DI-PERF-02, DI-SAFE-04]. All 21 channels are taken, so Oz would be a 22nd (inference).
7. **Cervical contact limit.** `REQ-CVNS-06` needs ≤ 5.0 kΩ per electrode [NP-HW-CVNS-001 §3]. The safety MCU gate passes up to 10 kΩ on one combined reading [np_safety_config.h:370; np_impedance_check.c].
8. **T2 peak power.** CLAUDE.md §4.5 gives about 70 to 74 W; with TMS it is about 176 W [NP-PWR-THERM-001 §9; `OI-PWRTH-06`].
9. **Chiller and ice pack have nothing to attach to.** Both are described onto a hub heatsink [NP-THERM-COOL-001 §6.7]; "none is to be specified" [NP-THERM-SINK-001 SINK-D-2].
10. **NP-HW-HUB-001 is named as home of the accessory electronics but holds none of them.** A search of it finds no audio stage, intranasal driver, VNS stage or accessory-port pin-out [NP-HW-AUDIO-001 §8.2; NP-HW-NASAL-001 §1; NP-HW-VNSCLIP-001 §1].

### 7.2 A11 audio cup (interfaces, safety)

1. **Bone path receives the planar number.** REQ-AUDIO-21(a) says the bone level is "never the planar level number" [NP-HW-AUDIO-001 §3.1]; the shipped driver calls `np_mod_audio_hal_bone_set(p->carrier_hz, p->level_half_db)` with the planar level [firmware/hub_control/modules/np_mod_audio.c line 160]. The document acknowledges it [NP-HW-AUDIO-001 §5].
2. **Isolator durometer.** "no isolator durometer" of record [NP-HW-AUDIO-001 §2, §8] versus "Shore 20-30A silicone mount absorbs impact" [docs/reference/durability-maintenance.md line 36].
3. **40 mm driver.** Retired 2026-11-15 [NP-HW-AUDIO-001 §3 REQ-AUDIO-02] but still stated in docs/np_dt_001.md line 154 (`DI-PERF-15`), docs/np_hex_zm_001.md line 446 and docs/np_hex_zm_isa.md line 245 (tile masking keeps room for "40 mm drivers"). Tracked by `OI-AUDIOHW-16` [NP-HW-AUDIO-001 §9].
4. **Piezo bound versus reopened.** REQ-AUDIO-03 binds a piezoelectric element [NP-HW-AUDIO-001 §3]; `OI-AUDIOHW-15` reopens it because piezo is weakest below about 1 kHz [NP-HW-AUDIO-001 §9]. The §3 row does not say so.
5. **Bayonet life.** "rated for device lifetime rather than a cycle count" [NP-HW-AUDIO-001 §3 REQ-AUDIO-06] versus "the replacement has no cycle rating of its own" [NP-HW-AUDIO-001 §7].
6. **Mesh trigger.** Driver impedance "detects" fouling and RF loss [NP-HW-AUDIO-001 §3 REQ-AUDIO-07; docs/reference/modality-stack.md modality 7] versus "It does not, today": stub HAL, value discarded [NP-HW-AUDIO-001 §6.2].
7. **Mesh 40 dB RF** stated in docs/reference/modality-stack.md modality 7 but absent from the CLAUDE.md §4.3 stack and the NP-BIB-EMF-001 audit [NP-HW-AUDIO-001 §6.3].
8. **Stale ceiling text.** "No SPL ceiling exists anywhere" and "the ceiling `OI-AUDIOHW-01` has not set" [NP-HW-AUDIO-001 §7], and the §8 row routing it to `OI-AUDIOHW-01`/`-02`, versus the 85 dB SPL ceiling set in Rev 6 [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-19, §5.1]. The latest text is 85 dB SPL.
9. **Command block.** The §4 table omits the four `shape_*` fields that REQ-AUDIO-30 and the header carry [NP-HW-AUDIO-001 §4, §5.3; firmware/hub_control/include/np_hub_types.h lines 508-513], although §4 says the interface is "fully determined" by the code. It also shows `bone_conduct_en`, which the 2026-11-12 decision removes [NP-HW-AUDIO-001 §5].
10. **Main processor.** §6.4.5 and §6.4.6 describe the RT1062 [NP-HW-AUDIO-001 §6.4.5, §6.4.6]; the main processor is now STM32N657 and firmware is unported (`OI-FWHUB-55`) [CLAUDE.md §4.1].
11. **Isochronic pulse-shape defaults.** REQ-AUDIO-29 gives duty and ramp "no default" [NP-HW-AUDIO-001 §5.3], and `OI-AUDIOHW-18` still says the shape has no source and nothing calls the synthesis [NP-HW-AUDIO-001 §9], while REQ-AUDIO-30 puts the shape on the wire. See selection part for current state.
12. **SAI allocation.** "both paths from the same codec" [NP-HW-AUDIO-001 §4] versus firmware that uses SAI3 for a separate "bone conduction amplifier" and reserves SAI1/SAI2 for planar, on RT1062 addresses [firmware/zone_announce/include/np_zone_announce_config.h lines 70-72; np_zone_announce.h OI-ZA-02].
13. **Second, uncapped source on the bone element.** The zone-announce firmware plays tones at 8 kHz sample rate and a fixed −6 dBFS (`NP_ZA_AUDIO_AMPLITUDE_Q15` 0x4000) [firmware/zone_announce/include/np_zone_announce_config.h lines 75-86], a component-relative scale, versus "every audio level, on every interface, is an absolute" level [NP-HW-AUDIO-001 §3.1 REQ-AUDIO-20]. Whether it stays reachable is `OI-FWHUB-18` [NP-HW-AUDIO-001 §8.2]. It also warns of DC bias through the piezo at stop [np_zone_announce.h OI-ZA-04].

### 7.3 A11 audio cup (part selection)

1. **The unbounded-carrier gap is stale.** §8.2.1 says the carrier range is "unbounded on the wire" and OI-AUDIOHW-04 still lists it as a gap needing a decision; `REQ-AUDIO-25` bounds planar tones at 1,000 Hz and is built. Current: 1,000 Hz, no floor. [§8.2.1 gap 1; §9 OI-AUDIOHW-04 / `REQ-AUDIO-25`; np_cmd_limits.h:180-186]
2. **EEG-adaptive band map is removed.** §8.2.1 still lists the 2/6/10/20/40 Hz map and D2 derives 400-480 Hz from a 40 Hz adaptive maximum; the hub now follows the dominant EEG frequency itself, refused only if carrier + beat exceeds 1,000 Hz. The 0.5-100 Hz authorable beat range is also retired as an enforced limit, so 340-540 Hz is not a worst case. [§8.2.1, §8.2.2 D2 / NP-FW-HUB-001 §8.5, §4.6; UC-082]
3. **40 mm restatements survive** in NP-DT-001 `DI-PERF-15`, NP-HEX-ZM-001 and `ISC-88`; the lattice ear masking was sized around it. modality-stack.md is already corrected although OI-AUDIOHW-16 lists it as owed. The §8.2.5 decision text also still says "planar 40 mm". [§9 OI-AUDIOHW-16; np_dt_001.md:154; np_hex_zm_001.md:446; np_hex_zm_isa.md:245; modality-stack.md:79]
4. **PDM is offered but looks excluded.** `REQ-AUDIO-04a` says the cup holds no converter or clock; OI-AUDIOHW-09 still says "Decide analogue vs digital (PDM)". The REQ says it only "narrows toward analogue". [`REQ-AUDIO-04a` / §9 OI-AUDIOHW-09]
5. **Mesh fouling by impedance.** `REQ-AUDIO-07` and SEL-P01 rely on driver impedance; OI-ACC-05 calls the route "weak for a planar magnetic driver because its impedance barely responds to acoustic load", and §8.2.3 itself cites planar impedance as nearly flat. [§8.2.2 SEL-P01; §8.2.3 / pending-decisions.md:118]
6. **EM vibrator low-frequency limit.** §8.2.7 C says B71/B81 reproduce tone bursts "down to about 400 Hz only"; §8.2.7 H reads about 98 dB re 1 µN at 100 Hz from the B81 sheet and says the class "reaches a high force level at 200 and 440 Hz" (with eye-read THD up to 8 % at 125-160 Hz). [§8.2.7 C / §8.2.7 H]
7. **Bone path can exceed the planar tone bound.** The hub checks 1,000 Hz only for binaural and isochronic modes; in noise mode the driver still plays the bone tone at an unchecked `carrier_hz`, at the planar level number (code reading). All four shipped protocols that enable the bone pacer (05, 10, 11, 15) also author a noise type, at 440 Hz. `bone_conduct_en = 1` is deliberately not refused in the interim. [np_cmd_limits.h:181-186; np_mod_audio.c control(); §9 OI-AUDIOHW-13(e)]
8. **Wire block sizes in OI-AUDIOHW-13 are stale.** It says the block goes "8 to 11 bytes"; the block is 20 bytes today. The `uint32` bone field is not in it. [§9 OI-AUDIOHW-13 / np_hub_types.h:498-514; NP-FW-HUB-001 §4.6]
9. **OI-AUDIOHW-19 text lags the code.** §9 says "nothing built" and the library "ships empty"; grammar, signing, hub wire and three shipped shapes exist. The audio driver still does not call the synthesis. [§9 OI-AUDIOHW-19 / completed-decisions.md:917, 925, 941]
10. **Noise band source.** §8.2.7 G rests 20 Hz-20 kHz on IEC 60268-1; §8.2.7 B marks that attribution "not confirmed", and SMPTE gives 10 Hz-22.4 kHz. The decided figure stands. [§8.2.7 B / G; UC-183]
11. **SAI assignment predates the MCU change.** SAI1/2/3 and base address 0x4038C000 come from firmware written for the RT1062; CLAUDE.md §4.1 now names the STM32N657 and says such code describes the retired part. Do not route from it. (inference) [np_zone_announce_config.h:70-71 / CLAUDE.md §4.1]
12. **Mass and size preference pulls against EEG.** Off-the-shelf larger drivers are preferred, yet larger magnets worsen stray field and mass, neither of which has a limit; stated in the source as binding but unquantified. [§8.2.7 I]

### 7.4 A12 intranasal probe

1. Hub dock is BASELINED and stated against probe features (OD, tip envelope, window, contacts) that no document dimensions; now marked gated, so the hub mould steel cut is blocked through OI-HTOOL-06. [NP-TOOL-HUB-001 §3 F-01, §7 vs NP-HW-NASAL-001 §2.2]
2. NASAL-001 §5.2 quotes the CLAUDE.md scalp row as "≤ 25 % duty, firmware-enforced · 200 mW/cm² CW"; the current CLAUDE.md §3 row is a time-averaged weighted sum, 400 peak, with duty the protocol's. The conclusion (no intranasal row) still holds. [NP-HW-NASAL-001 §5.2 vs CLAUDE.md §3]
3. NASAL-001 §6.2 says there is "no use counter anywhere"; the hub counts sleeve sessions as consumable kind 0, and IFU-13 says the app will not start a session until a new sleeve is fitted and marked replaced (a user-declared gate). [NP-HW-NASAL-001 §6.2 vs firmware/hub_control/include/np_consumables.h:18; docs/np_ifu_001.md IFU-13]
4. Authentication: "optical code + pogo-pin resistive" reads as two mechanisms; the firmware comment treats it as one, "optical code (resistive pogo-pin sleeve ID)". [NP-HW-NASAL-001 REQ-NASAL-07 vs firmware/hub_control/modules/np_mod_intranasal.c header]
5. "Two independently addressable probes", but the contact and authentication HAL calls return one bool for the pair, so one uncovered or unseated tip cannot be reported by side. [NP-HW-NASAL-001 REQ-NASAL-04 vs np_sw02_platform_hal.h:304-305]
6. NASAL-001 §1 places the probe's drive electronics in NP-HW-HUB-001, which does not mention them. [NP-HW-NASAL-001 §1 vs docs/np_hw_hub_001.md]
7. "Real-time J/cm² dose metering" is claimed for PBM; the driver's value is (pd_660 + pd_808) x 0.001, "placeholder K", compared with nothing. [NP-HW-NASAL-001 §5.3 vs np_mod_intranasal.c telemetry; docs/reference/health-limits.md row 2]
8. NP-TOOL-HUB-001 F-02's port list omits the accessory port(s) the probe plugs into; the service document sells 3 port covers. [NP-TOOL-HUB-001 §3 F-02, OI-HTOOL-08; docs/reference/service-network.md:48]

### 7.5 A13 auricular VNS/HRV clip

1. **Reference conductors and pads.** VNSCLIP-001 A13.4: A1/A2 has "no separate conductor or pad of its own". Same document, §4.2 and REQ-VNSC-06: A1/A2 uses "2 spare conductors". EEGNET-001 says the clip does it "not by dual-rating" but "on separate conductors in one cable". So separate wires to a shared pad is the likely reading (inference). [NP-HW-VNSCLIP-001 §2 vs §4.2; docs/np_hw_eegnet_001.md:224-229]
2. **Impedance window.** Hub accepts 500–5000 Ω; the safety MCU accepts to 10 000 Ω. A 5–10 kΩ contact passes the independent check. [NP-HW-VNSCLIP-001 REQ-VNSC-07 vs np_safety_config.h:370]
3. **Safety MCU pins (code, verified).** The impedance sense inputs for VNS, tDCS, BES and cervical VNS are ADC channels 4–7, configured as analog on GPIOA pins 4–7, which are also SPI1 NSS, SCK, MISO, MOSI, the heartbeat link. No document records this clash; OI-SWCI-34 covers only the missing front end. [np_safety_config.h:49, 409-413; platform/np_hal_impedance.c:143-145; platform/np_hal_spi.c:85-91]
4. **Pulse-width field.** REQ-VNSC-11 says `pulse_width_us` is `uint8_t`, 255 µs maximum; §4.1, §8, OI-VNSCLIP-04 and the code say 16 bits, 50–500 µs. Latest is 16 bits. [NP-HW-VNSCLIP-001 §4.1 REQ-VNSC-11 vs §9; np_hub_types.h:484]
5. **Frequency floor.** §4.1 says `freq_mhz` "≥ 1000"; REQ-VNSC-03 says the 1 Hz floor is retired and any positive frequency is accepted. Latest is no floor. [NP-HW-VNSCLIP-001 §4.1 vs REQ-VNSC-03]
6. **HRV library current range.** NP-FW-HRV-001 §5.2 item 3 gives 100–40 000 µA; item 4 still says 100–2000 µA. [NP-FW-HRV-001 §5.2]
7. **Charge margin.** "3 % of the per-phase ceiling" is for 2 mA at 250 µs. At the current 40 mA and 500 µs limits the channel sits at 100 %, because the 40 mA was derived that way. [NP-HW-VNSCLIP-001 §5.2 vs REQ-VNSC-03]
8. **Current ceiling versus zones.** 40 mA is allowed by the hub; the app refuses above 3 mA/cm² RMS, a placeholder. So the usable current depends on duty and on which layer is asked. [REQ-VNSC-03 vs UC-075]
9. **Power budget** still states VNS ≤ 2 mA. [docs/np_pwr_budget_001.md:90 vs NP-HW-VNSCLIP-001 REQ-VNSC-03]
10. **Presence.** The clip is "detected by accessory-port impedance", which reads only through a wearer, so an unworn clip looks unplugged, and its presence reaches SHDR (OI-PRIV-84). The clip therefore cannot be detected before it is worn. [NP-HW-VNSCLIP-001 §4.1 vs OI-VNSCLIP-06; docs/status/pending-decisions.md:777]
11. **Breath-synchronised protocol.** The gate runs at library defaults (25 Hz, 0.5 mA) whatever the protocol authored. [NP-FW-HRV-001 §11 OI-HRV-08]

### 7.6 A14 cervical VNS

1. **Impedance limit, 5 kΩ or 10 kΩ.** `REQ-CVNS-06` requires ≤ 5.0 kΩ, and HW §6 says the "safety MCU refuses enable" at that figure. The safety MCU applies one limit to all channels, `NP_IMPEDANCE_MAX_OHM` = 10,000 Ω, with no cervical value. 5.0 kΩ is applied only in the cervical library and hub, whose own comment calls the MCU's refusal "the AUTHORITATIVE impedance gate". A pad between 5 and 10 kΩ passes the Class C gate. [HW §3, §6; cfg line 370; `np_impedance_check.c` line 145; `np_cvns_stim.c` line 235; `np_mod_cvns.c` lines 182-190, 419]
2. **Per electrode, or one combined reading.** `REQ-CVNS-06` says "per electrode, before enable". The MCU's gate tests a single reading (ADC channel 7); the left and right readings are "additive to (not replacing) the single-value enable gate" and are only reported. [HW §3; `np_impedance_check.c` lines 159-172]
3. **Enable polarity.** `REQ-CVNS-09` states the cutoff as "enable GPIO **low** < 100 ms from detection", and FAI-CV02 measures the `CVNS_ENABLE_L` *falling* edge. The firmware lines are active-LOW: "LOW = stimulation enabled; HIGH = disabled". FW §5.1 also calls the line active-low. A board built to the wording of `REQ-CVNS-09` would invert the interlock. [HW §3; FW §5.1, §9 FAI-CV02; `np_safety_main.c` line 14]
4. **One enable or two.** FW §5.1's Rev 1 table has `CVNS_ENABLE_L` (PA5) and `CVNS_ENABLE_R` (PA6); the firmware has one `NP_EN_CVNS` on PB5. FAI-CV02 still probes `CVNS_ENABLE_L`, a line that does not exist. [FW §5.1, §9; HW §4.3]
5. **Pin map.** FW §5.1's table disagrees with `np_safety_config.h` "on every row" (for example `RPEAK_IN` PB0 against PA8) and is marked "do not build to this table". [FW §5.1, `OI-CVNS-08`]
6. **Impedance ADC pins collide with used pins** (inference from the file's own mapping: PA1-PA3 = channels 1-3, PB10 = channel 11, so channels 4-7 = PA4-PA7 and 8-9 = PB0-PB1; check the STM32G071 datasheet). PA4-PA7 are SPI1, and PB0 and PB1 are the BES and tDCS enables. The file states that only PA1-PA3 and PB10-PB12 remain with an ADC input, and the NTCs take all six. [cfg lines 115-119, 275-297, 410-415; `np_hal_adc.c` lines 84-89]
7. **Charge monitoring, measured or commanded.** `REQ-CVNS-03` and FW §7.1 say the safety MCU independently monitors charge "via a dedicated current-sense ADC channel". The monitor's source says "COMMANDED, NOT DELIVERED … never an ADC measurement". No current-sense channel is defined in `cfg`. [HW §3; FW §7.1; `np_charge_monitor.c` lines 26-39]
8. **Charge-balance tolerance against pulse charge** (inference, arithmetic). ±1 µC is half of the largest permitted phase charge (2 mA × 1000 µs = 2 µC) and exceeds the 0.375 µC phase of the one predefined cervical protocol, so it cannot detect a fully unbalanced pulse there. [HW §3 REQ-CVNS-03, -04; FW §14.9]
9. **Authenticated or not.** The accessory has "no active electronics of record", but NP-FW-HUB-001 lists "the cervical VNS cuff" among "Accessories that do authenticate", and the driver logs an authentication pass on presence alone. [HW §2; NP-FW-HUB-001 §3.2, line 858; `np_mod_cvns.c` lines 679-719]
10. **Waveform against the predicate.** HW §3 marks `REQ-CVNS-03` "waveform topology matches the predicate". FW §7.1 (Rev 31) now says "Not the predicate's waveform": the predicate's trials used a 5 kHz sine burst of 1 ms at 25 Hz, at 24 V and 60 mA peak. The shipped `clinical-26` protocol names those bursts; the hardware requirements exclude them. [HW §3; FW §7.1, §14.9 `OI-CVNS-17`; REG §3.2]
11. **Bilateral capability, unilateral use.** The hardware is a bilateral assembly, but every compiled cervical block runs on the right side only, because no protocol field selects a side. [HW §3 REQ-CVNS-02; FW §14 `OI-CVNS-16`]
12. **Session length.** REG §2.4 still describes "session duration 60–120 seconds"; `REQ-CVNS-04`'s session part is retired. [REG §2.4; HW §3]
13. **Who generates the pulses.** FW §7.3: "The safety MCU drives the actual pulse generation"; HW §2 and REG §2.4: current is generated by the hub and the safety MCU owns the enable GPIO. No pulse output pin is assigned to the MCU in `cfg`. [FW §7.3; HW §2; cfg]
14. **Pad row in the commercial record.** HW §6's first paragraphs say there is no consumables row; its Rev 2 block says it was added. Rev 2 is current. [HW §6]

### 7.7 A15 TMS coil

1. **Where the 1,600 V bank sits.** THERM §11 says (d) puts "1,600 V a cable-length away from the scalp", and in the same section that the 33 W "and a 28 µF / 1,600 V bank [are] in the applicator regardless of where the inlet is". Whether the driver and bank are in the applicator is `OI-PWRTH-07`, still open. If the bank is a cable-length away, the cable carries the kilovolt pulse. [THERM §11; HW §2]
2. **"No electrical specification exists".** `cad/CAD_PARTS_LIST.md` line 176 and lines 401-403, the CAD dependency graph and NP-PWRSRC-001 line 370 still say TMS has none. `SPEC-TMS-01…05` (2026-09-15) supersedes them; NP-PWRSRC-001 carries a later correction at line 1323, the CAD list does not. [THERM §8; `cad/CAD_PARTS_LIST.md`]
3. **Shared rail or mains tether.** The CAD list gives those as the two open options under `OI-PWR-04`. `OI-PWR-04` is narrowed to a PD inlet on the TMS driver, or a shared 240 W EPR rail; mains is declined. [`cad/CAD_PARTS_LIST.md` line 176; THERM §11 PWRTH-D-7]
4. **T2 peak draw.** CLAUDE.md §4.5 gives T2 peak as about 70–74 W (100 W EPR). With TMS it is about 176 W (240 W EPR), 2.4×. The edit is `OI-PWRTH-06`. Two 65 W chargers (130 W) do not cover it. [CLAUDE.md §4.5; THERM §9, §12]
5. **Field range against protocols.** CLAUDE.md §3 sets 0.1–0.5 T; the evidence base runs 120 % RMT and 3,000 pulses. The coil reaches 17 % of the reference maximum and the thermal budget 516 pulses. [THERM §7, §8.4]
6. **One window, several targets.** The record has "**the** coil site" and one TMS window; the descriptor carries left and right DLPFC, left VLPFC, ACC, MPFC, left and right M1. No document located says which site the window serves. [`np_hub_types.h` line 573; `cad/CAD_PARTS_LIST.md` line 74; HW §2]
7. **Who gates cancellation.** CLAUDE.md §4.2 and `modality-stack.md` line 117 put the 5 ms / 50 ms gate on the safety MCU. No gate output is in the safety MCU pin map and no code implementing it was found under `firmware/`; the 5 ms lead also needs a pulse-timing signal that nothing specifies. [CLAUDE.md §4.2; `np_safety_config.h`]
8. **Interlock title.** CLAUDE.md §4.2 names its TMS row "Coil protection", yet the described action switches the Helmholtz cancellation, and no patient-facing control is named. [HW §6.2]
9. **Stale quote.** HW §4 quotes the enable bit's comment as "gates TMS coil; EMF cancellation gated off per `NP-FW-HUB-001` §4.2" from `np_hub_config.h`. The bit is now defined in `np_spi_wire_types.h` line 151 with no such comment. [HW §4]

### 7.8 A16 clinical tACS driver

1. **Wire struct size.** TACSDRV §4.2 says "**8 bytes**... `waveform` at offset 7"; the code is 10 bytes with a 32-bit frequency, waveform at offset 9 [TACSDRV §4.2 and §6 vs np_hub_types.h:619-628]
2. **Frequency range.** TACSDRV §3.1 gives 0.5-100 Hz from NPPS-REF §4.12; that section now says "Above 0 (the former 0.5-100 was a default with no source, `UC-082`)", and code refuses only 0 Hz (floor 1 mHz) [TACSDRV §3.1 vs NP-NPPS-REF-001 §4.12; np_cmd_limits.h:46-50]. The driver's bandwidth therefore has no current source (inference).
3. **Wire floor inside the code.** The struct comment says "below 500 refused at load"; the limit constant is 1 mHz [np_hub_types.h:620 vs np_cmd_limits.h:50]
4. **Channel independence vs wire.** `REQ-TACSD-03` requires arbitrary-waveform independence per channel; the wire frame has one frequency, amplitude and waveform for the masked channels and no phase [TACSDRV §3.1 vs np_hub_types.h:619-628]. Whether several commands can run at once was not checked.
5. **"Declared area" for clinical tACS.** TACSDRV §5.2 and CLAUDE.md §3 say 40 µC/cm² × the declared electrode area; the code says clinical tACS "declares no geometry" and is never held by the geometry gate, and the MCU default for a channel with no geometry is 25 cm², about 260× the pellet's area [TACSDRV §5.2 vs np_chan_decl.c:157-169; np_charge_monitor.c:55-68, 299-305; np_safety_config.h:356-360]. So the per-phase check would run at ~1,000 µC, not ~3.85 µC (inference).
6. **N4 sizing.** NP-DRV-SHELL-002 §3.5 sizes N4 at "~21 scalp for T2" through the socket mux; the cap tail bypasses N4 (`OI-TACSDRV-05`) [TACSDRV §4.1.1(b)]
7. **PAN duties.** NP-DRV-SHELL-002 §4.2 already lists "the tES driver interface" at the PAN; TACSDRV treats a driver there as undecided [NP-DRV-SHELL-002 §4.2 vs TACSDRV §4.1.1]
8. **PAN register row.** TACSDRV §4.1.1(e) and `OI-TACSDRV-03` say the PAN has no artifact row; NP-ART-001 registered it as A25, which is current [TACSDRV §4.1.1(e), §9 vs NP-ART-001 §2.5 line 137]
9. **Same-doc §4.1 vs §4.1.1.** Rev 1's crosspoint-rating objection to the PAN remains in the §4.1 table but "does not attach to this stage" since Rev 2; the latter is current [TACSDRV §4.1, §4.1.1(b)]

### 7.9 A17 T2 cap

1. **Oz is not on the cap.** The binding 21-row map has O1 and O2 but **no Oz** [TCAP §3]; the T2 montage is stated as "Full 10-20 + FC3/FC4 ... + **Oz** (photoparoxysmal detection)" [docs/reference/modality-stack.md:116; NP-DT-001 DI-PERF-02 line 141], and photoparoxysmal detection is specified at the Oz electrode for T1+T2 [NP-DT-001 DI-SAFE-04 line 174]. 19 + 2 fills all 21 channels, so Oz would be a 22nd (inference). No open item found by grep.
2. **Electrode area for clinical tACS.** Limits are declared-area based (CLAUDE.md §3), but clinical tACS declares no geometry and the safety MCU falls back to 25 cm², about 260× the pellet [np_chan_decl.c:157-169; np_safety_config.h:356-360; docs/human-input/oi-sw03-01-refusal-independence-table.md:114]
3. **What enforces L3.** TCAP §4.2 says L3 is checked "against accumulated session charge rather than per phase"; the current safety MCU has a per-phase check and HD-tDCS has its own 150 mC/cm² session ceiling, so the TCAP text is stale [TCAP §4.2 vs np_charge_monitor.c:55-60, 132-138; NP-FW-HD-001 §3.3]
4. **Frequency band.** 0.5-100 Hz in TCAP §4.1; "Above 0" now in NP-NPPS-REF-001 §4.12, floor 1 mHz in code; CLAUDE.md §3 gives 0.5-40 Hz for BES/tACS. `OI-TCAP-07` records the older form of this [TCAP §4.1, §9 vs NP-NPPS-REF-001 §4.12; np_cmd_limits.h:46-50]. L3 permits less current as frequency falls, so 6.0 µA at 0.5 Hz is no longer the worst case (inference).
5. **Conductor count.** TCAP §5 and `OI-EEGNET-07` leave 23 or 44 open; EEGNET §6.4 also states 44 flatly for T2 "because TMS is present" [TCAP §5 vs NP-HW-EEGNET-001 §6.4]
6. **Conductor resistance.** EEGNET `REQ-NET-05` wants every net conductor ≥1 kΩ end to end; its §6.4 wants a T2 stimulation path <50 Ω [NP-HW-EEGNET-001 §5.4 vs §6.4]
7. **Creepage vs site spacing.** `REQ-NET-08` ≥25 mm between stimulating pucks; on the TCAP §3 coordinates FC3-C3 and FC4-C4 are 20.5 mm apart and F3-FC3 and F4-FC4 22.8 mm (inference: straight-line distance on MNI coordinates, not net surface path) [NP-HW-EEGNET-001 §5.5 vs TCAP §3]
8. **Register status.** TCAP §8 and `OI-TCAP-06` say the cap has no artifact row; it is now A17 [TCAP §8 vs NP-ART-001 line 129, 286]

### 7.10 A18 to A27

1. **Unsafe direction of the pad area.** OI-ART-11, the A18 note and hw-v1.json say a pad made **larger** than the constant under-reports density and is the unsafe direction [NP-ART-001 §2.5 note, §6 OI-ART-11; hw-v1.json:11]. NP-FMEA-001 names "electrode area **smaller** than declared" and "Electrode area declared larger than the physical electrode" as the hazard [NP-FMEA-001 §3.3 FMEA-M03-02, -05]. The hub header agrees with the FMEA: constants are "deliberately at or below the plausible physical size" [np_hub_config.h:341-344]. Density is charge divided by true area, so the FMEA is right: a physical pad **smaller** than 25 cm² is the unsafe case. (inference) A tolerance written "on the safe side" from OI-ART-11's wording would be set the wrong way: it should be the constant that is no larger than the smallest acceptable pad. (inference)
2. **The constant's name is stale.** NP-ART-001, OI-MMSOCK-10 and OI-CHARGE-07 cite `NP_BES_ELECTRODE_AREA_MCM2` in `np_hub_config.h`; no code at this commit defines it. The live source is `TES_PAD_AREA_CM2` in hw-v1.json, read through `np_hw_profiles.h`. [NP-ART-001 §2.5 note; np_hub_config.h:315-345; hw-v1.json:7]
3. **Fixed part or user's consumable.** The hub header still says "the tDCS pad is a CONSUMABLE THE USER CHOOSES" [np_hub_config.h:334; also status/pending-decisions.md:1202 OI-CHARGE-07]; the profile and language say it is the product's own pad, shared with BES [hw-v1.json:11; NP-NPPS-REF-001 §4.5]. Latest: the profile (2026-12-06).
4. **Library authored at 35 cm², pad is 25 cm².** The §3.6.2 table records 35 cm² authored in every shipped protocol [NP-FW-MMSOCK-001 §3.6.2]; the area is now 25 cm² for all [NP-NPPS-REF-001 Rev 61]. At 25 cm², `08-adhd-focus` runs at 96 % of the session ceiling (24.0 / 25). (inference)
5. **Pairs.** CLAUDE.md §3 "≤3 electrode pairs"; the hardware profile drives one. [CLAUDE.md §3; hw-v1.json `TDCS_DRIVEN_PAIRS`; OI-NPPS-TES-01]
6. **Where T1 tES connects.** The PAN hosts "the tES driver interface" and N4 selects "a tES driver channel" [NP-DRV-SHELL-002 §3.5, §4.2]; P-1 puts T1 tES on pads outside the lattice with no connection point [NP-FW-MMSOCK-001 §10 OI-MMSOCK-11]. Whether the T1 current source sits at the PAN or the hub is not stated.
7. **Mid-session impedance cutoff.** NP-FMEA-GEOM-001 FMEA-G02-01 and FMEA-M06-03 credit 1 Hz monitoring with a 5× cutoff; NP-FMEA-001's summary says it "is not in the code". [NP-FMEA-GEOM-001 §4; NP-FMEA-001 §4, OI-FMEA-05]
8. **Hub heatsink for A20 and A21.** Both attach to "the via's hub heatsink" [NP-THERM-COOL-001 §6.7; accessories-roadmap.md]; "**There is no hub heatsink for the tile field, and none is to be specified.** The via terminates on the outer bowl" [NP-THERM-SINK-001 SINK-D-2, §2]. As written, A20 and A21 have nothing to attach to. (inference)
9. **Port covers.** Magnetic with a steel disc, 3 per headset [service-network.md §8.3] against compression-fit silicone on two ports, USB-C and "DFU/service" [NP-TOOL-HUB-001 F-02]; no other document has a DFU/service port. `OI-HTOOL-08`.
10. **Anchor boss sizes.** Hub Ø 1.0 × 0.5 mm, borrowed from an alignment boss, against Ø 4.0 × 3.5 mm slotted on the wing, sized for tether capture. `OI-HTOOL-09`. [NP-TOOL-HUB-001 §3 F-02; NP-TOOL-SHELL-002 §3.1]
11. **Vibrotactile pad and receiver.** Receiver 5 mm proud with a pocket sized for the retired coin LRA; shortlisted actuators stand 27 to 35 mm. [NP-TOOL-SHELL-002 §3.1]
12. **A19 names.** NP-ART-001 still calls A19 a "mastoid vibrotactile LRA pad", and so does the firmware [np_hub_config.h:121]; both the LRA and the mastoid site are withdrawn. [accessories-roadmap.md]
13. **Probe and wing storage.** The case "Includes probe dock" [durability-maintenance.md §7.1], the hub also has a probe dock [NP-TOOL-HUB-001 F-01]. Wings are "stored in hub dock" [hardware-detail.md §4.4]; the hub tooling document "names no wing dock" [NP-ART-001 §2.5 A27].
14. **Register is behind its documents.** Rows A11 to A17 quote old revisions (for example A11 Rev 2, document Rev 32). [NP-ART-001 §2; front matter of each NP-HW document]

## 8. Open items that block a schematic, PCB or CAD model

### 8.1 Decisions that hold up more than one artifact

Status was checked against `docs/status/pending-decisions.md` (PD) and `docs/status/completed-decisions.md` (CD) at `b24d0dc0c`. Most accessory items are tracked only in their owning document, so "no closure found" there means that neither log records one.

| Open item | What it holds up | Status at this commit |
|---|---|---|
| `OI-AUDIOHW-07`, `OI-NASAL-07`, `OI-VNSCLIP-06`, `OI-CVNSHW-08`: one accessory connector, cable and strain relief, to be decided once | A11 to A14, and in practice A18 and A19, whose items do not join that decision | open; no closure found |
| `OI-PWR-02`: is 0.1 to 0.5 T the right field? | every T2 power, thermal and mechanical value for A15 | open, BLOCKING [PD line 1258] |
| `OI-PWRTH-01`: 33 W in the coil with no thermal path | A15 housing, mass and pulse limits | open, BLOCKING [PD line 1257] |
| `OI-PWRTH-07`: is the TMS applicator passive or active? | where the 1,600 V bank sits, the cable and the inlet | open [PD line 1261] |
| `OI-TCAP-01`: current, density and charge limits cannot all hold | A16 current rating, A17 electrode size | open; no closure found |
| `OI-TACSDRV-01`, `-02`, `-04`: siting, compliance voltage, PAN heat | A16, A25 and the shell boss before `MECH-1` | open under `OI-TACS-02` [PD line 1245] |
| `OI-CHARGE-07`: three pad areas never measured | contact areas of A13, A14 and A18 | open [PD line 1202] |
| `OI-SWCI-34`: impedance front end specified nowhere | hub side of A13, A14 and A18 | open; the manual test is MT-18 [docs/status/manual-test-index.md:41] |
| `OI-NASAL-02`: no mucosal exposure or temperature ceiling | A12 emitters, sensor and duty | open, BLOCKING [PD line 1254] |
| `OI-VNSCLIP-09`: is any current ceiling needed? | A13 output stage and its voltage | open; the 2 mA limit is removed and 40 mA stands in [PD line 1198] |
| `OI-TACSDRV-06`: T1 to T2 path | no T2 parts on T1 boards | **closed** 2026-09-23: a new unit [PD line 1246] |
| `OI-ART-04`: owning documents for A11 to A16 | none now | **closed**; succeeded by `OI-ART-09` [PD line 1254] |

### 8.2 A11 audio cup (interfaces, safety)

| OI | One line | Blocks |
|---|---|---|
| `OI-AUDIOHW-01` | Output ceiling: decided, 85 dB SPL | nothing [NP-HW-AUDIO-001 §5.1, §9] |
| `OI-AUDIOHW-02` | Bone ceiling: decided as a rule | nothing (figure is `-13`) [NP-HW-AUDIO-001 §5.2, §9] |
| `OI-AUDIOHW-03` | Is the mesh 40 dB a claim or a supplier figure; mesh aperture and coating | CAD (mesh) [NP-HW-AUDIO-001 §6.3, §8] |
| `OI-AUDIOHW-04` | Select planar driver and bone element | schematic, PCB, CAD [NP-HW-AUDIO-001 §8] |
| `OI-AUDIOHW-05` | Cup, pad and bayonet geometry, force, mass | CAD [NP-HW-AUDIO-001 §8] |
| `OI-AUDIOHW-06` | Pad and isolator materials, biocompatibility | CAD (partly); hazard analysis [NP-HW-AUDIO-001 §8] |
| `OI-AUDIOHW-07` | Cable, connector, strain relief; cup identity | schematic, PCB, CAD [NP-HW-AUDIO-001 §5.3 REQ-AUDIO-24, §8] |
| `OI-AUDIOHW-08` | Microphone or noise cancelling: decided, option B | nothing [NP-HW-AUDIO-001 §6.4] |
| `OI-AUDIOHW-09` | Select microphone, type and position; confirm codec inputs | schematic, PCB, CAD [NP-HW-AUDIO-001 §6.4, §8] |
| `OI-AUDIOHW-10` | Seal-measurement firmware and containment | nothing (but sets the microphone power switch) [NP-HW-AUDIO-001 §6.4, §8] |
| `OI-AUDIOHW-11` | Calibration at the ear: method decided, measurement and margin open | nothing; blocks release [NP-HW-AUDIO-001 §5.3] |
| `OI-AUDIOHW-12` | Check cited standards against their texts | nothing [NP-HW-AUDIO-001 §5.1] |
| `OI-AUDIOHW-13` | Bone ceiling figure and wire field | nothing directly; bounds bone stage drive (inference) [NP-HW-AUDIO-001 §5, §5.2] |
| `OI-AUDIOHW-14` | Hub codec, amplifiers, rails, high-voltage stage | schematic and PCB (hub) [NP-HW-AUDIO-001 §3 REQ-AUDIO-04a, §9] |
| `OI-AUDIOHW-15` to `-20` | See the selection list below (`-15` bone technology affects schematic and CAD; `-18` needs the codec) | see the selection list below [NP-HW-AUDIO-001 §9] |
| `OI-AUDIO-01` to `-08` | Audio HAL stubs unimplemented | nothing [firmware/hub_control/modules/np_mod_audio.c lines 20-28] |
| `OI-ACC-04` | Foam seal threshold in dB | nothing (vent and microphone must support it) [NP-HW-AUDIO-001 §6.1] |
| `OI-ACC-05` | Mesh fouling trigger does not exist | schematic (impedance sense or microphone route) [NP-HW-AUDIO-001 §6.2] |
| `OI-RISK2-02` | A11 hazard analysis owed | nothing; blocks FAI [NP-HW-AUDIO-001 §7, §8.1] |
| `OI-TSHELL2-09` | Relocate vibrotactile pad boss off the mastoid | CAD (shell) [NP-HW-AUDIO-001 §2] |
| `OI-NPPS-AUDIO-01` | Isochronic rate 0 refused: decided | nothing [NP-HW-AUDIO-001 §5.3 REQ-AUDIO-27] |

### 8.3 A11 audio cup (part selection)

| OI | Status and gist | Blocks |
|---|---|---|
| -01 | DECIDED 2026-11-09: 85 dB SPL | nothing |
| -02 | DECIDED as a rule 2026-11-09; figure in -13 | nothing itself |
| -03 | OPEN: mesh frame "40 dB RF" is outside the audited stack; programme claim or supplier figure | mesh material spec, shielding claim; not schematic |
| -04 | OPEN: package ready, vendor search first, no part | schematic (load), CAD (cup), tooling, FAI F1/F2 |
| -05 | OPEN: cup body, pad, bayonet geometry, clamp force, mass | CAD; bone static force |
| -06 | OPEN: ear pad and isolator materials, biocompatibility | CAD material, hazard analysis, T1 release |
| -07 | OPEN: cup-to-hub cable, connector, strain relief; decide once across head-worn accessories (OI-NASAL-07, OI-VNSCLIP-06, OI-CVNSHW-08) | schematic, hub PCB, CAD |
| -08 | DECIDED 2026-09-24: measurement-only mic, no anti-noise | nothing |
| -09 | OPEN: mic part, analogue or PDM, position, codec input per cup | schematic, CAD position, OI-ACC-04 |
| -10 | OPEN: seal-measurement firmware, probe level, capture window | nothing on hardware; OI-ACC-04 |
| -11 | PART DECIDED (method); OPEN: m1-m3 sizes, simulator standard, calibration record and fail-closed check. Its item (4) 1,000 Hz refusal is built (§11 Rev 14) | T1 release; not schematic |
| -12 | NARROWED, OPEN: paywalled standards (IEC 62368-1 cl. 10.6, EN 50332, ISO 389, IEC 60318-1/-4, 60268-1); Class B sufficiency | hazard analysis; schematic if a hardware limit is required (inference) |
| -13 | Part 1 OPEN (no bone figure, no source for RETVFL/RETSPL); parts 2 and 3 decided, not built; part 4 OPEN (hardware) | bone HAL, bone drive sizing, T1 release |
| -14 | OPEN: hub audio output stage: codec, amps, rails, HV stage, isolation, EMC | hub (A9) schematic and PCB |
| -15 | OPEN: evaluate EM or balanced-armature vibrator beside piezo | bone tooling; amp topology in -14 |
| -16 | OPEN: reconcile 40 mm restatements; lattice ear masking | CAD clearance, lattice sign-off |
| -17 | FIXED 2026-11-25: pulse rate reaches the HAL | nothing; the codec path is owed under -14 |
| -18 | OPEN: pulse duty, ramp and codec sample rate; synthesis not wired in | firmware; codec selection |
| -19 | OPEN on paper, largely built (contradiction 9) | nothing on hardware |
| -20 | OPEN: creator key rotation and revocation | nothing on hardware |

[all rows: §9; status searched in docs/status, no later closure of an open row found there]
Neighbours: OI-ACC-04 (seal criterion in dB), OI-ACC-05 and OI-AUDIO-08 (mesh measurement, HAL stub), OI-AUDIO-01 to -08 (trapping HAL stubs), OI-FWHUB-18 (zone announcement kept or not), OI-RISK2-02 (hazard analysis, unblocked). [§8.2.1; §9; pending-decisions.md:115, 118]

### 8.4 A12 intranasal probe

| ID | One line | Blocks | Cite |
|---|---|---|---|
| OI-NASAL-01 | CLOSED 2026-09-23; carried forward as OI-NASAL-09 | nothing | [NP-HW-NASAL-001 §9] |
| OI-NASAL-02 | BLOCKING T1 release: no irradiance or thermal ceiling, and no sensor to enforce one | schematic, PCB, CAD | [NP-HW-NASAL-001 §9] |
| OI-NASAL-03 | Single PD + reference LED versus dual PD; sleeve transmittance | schematic, PCB, CAD | [NP-HW-NASAL-001 §9] |
| OI-NASAL-04 | Sleeve authentication asserts type, or unit with consumed state | schematic, CAD (sleeve and contacts) | [NP-HW-NASAL-001 §9] |
| OI-NASAL-05 | Ring retention, stop strength, tolerances | CAD | [NP-HW-NASAL-001 §9] |
| OI-NASAL-06 | Select 660 and 808–830 nm emitters | schematic, PCB, CAD | [NP-HW-NASAL-001 §9] |
| OI-NASAL-07 | Cable, connector, strain relief to the accessory port (shared A11–A14) | schematic, PCB, CAD | [NP-HW-NASAL-001 §9] |
| OI-NASAL-08 | Cleaning and disinfection of probe and dock | CAD materials (inference) | [NP-HW-NASAL-001 §9] |
| OI-NASAL-09 | Dimension the four probe features the dock needs | CAD, and hub mould cut | [NP-HW-NASAL-001 §9] |
| OI-INS-01…05 | HAL entry points unimplemented | nothing in hardware; their shapes are the contract | [NP-HW-NASAL-001 REQ-NASAL-13] |
| OI-HTOOL-07 | Wait for the probe, or let the hub allocate the envelope | CAD (which side leads) | [NP-TOOL-HUB-001 §7] |
| OI-HLIM-05 | No dose or duration limit | nothing directly | [docs/status/pending-decisions.md:1180] |
| OI-RISK2-02 | Hazard analysis owed; inputs in §7 | nothing directly | [NP-HW-NASAL-001 §7] |

The "blocks" column is this extraction's reading except where the source's own Blocking column says so (inference).

### 8.5 A13 auricular VNS/HRV clip

| ID | One line | Blocks | Cite |
|---|---|---|---|
| OI-VNSCLIP-01 | Does A1/A2 stay on the stimulation pads; EEG-grade criterion and trigger if so. If not, the cable lacks a conductor | schematic, PCB, CAD | [NP-HW-VNSCLIP-001 §9] |
| OI-VNSCLIP-02 | Specify and measure wetted pad area with tolerance | CAD; Class C safety argument | [NP-HW-VNSCLIP-001 §9] |
| OI-VNSCLIP-03 | Clip geometry, clamping force, ear sizes | CAD | [NP-HW-VNSCLIP-001 §9] |
| OI-VNSCLIP-04 | Auricular pulse-width range | schematic (driver), inference | [NP-HW-VNSCLIP-001 §9] |
| OI-VNSCLIP-05 | PPG emitter, detector, optical ceiling | schematic, PCB, CAD | [NP-HW-VNSCLIP-001 §9] |
| OI-VNSCLIP-06 | Connector, strain relief, presence signal (shared A11–A14) | schematic, PCB, CAD | [NP-HW-VNSCLIP-001 §9] |
| OI-VNSCLIP-07 | Pad formulation, adhesion, shelf life, biocompatibility, life | CAD materials | [NP-HW-VNSCLIP-001 §9] |
| OI-VNSCLIP-08 | Frequency ceiling removed (decided); frequency-dependent dose stays open | nothing | [docs/status/pending-decisions.md:1174] |
| OI-VNSCLIP-09 | Whether any current ceiling is needed, and its form. Cited in REQ-VNSC-03 but absent from the document's own §9 table | schematic (output stage rating) | [NP-HW-VNSCLIP-001 REQ-VNSC-03; docs/human-input/oi-vnsclip-09-current-ceiling.md] |
| OI-CHARGE-07 | Three electrode areas are unmeasured constants | see OI-VNSCLIP-02 | [docs/status/pending-decisions.md:1202] |
| OI-VNS-01…10 | HAL entry points | nothing in hardware | [NP-HW-VNSCLIP-001 §4.1] |
| OI-SWCI-34 | Safety-MCU impedance front end does not exist on paper | schematic, PCB (hub side) | [docs/np_sw_ci_001.md:5249] |
| OI-PRIV-84 | Presence derived from a body measurement reaches SHDR | schematic (presence circuit) | [docs/status/pending-decisions.md:777] |
| OI-NPPS-VNS-01 | Movement-cue trigger refused: "the hub has no input that reads a cue" | nothing for the clip | [docs/status/pending-decisions.md:1168] |
| OI-HRV-07, -08 | PPG never reaches the HRV library; gate ignores authored dose | nothing (firmware) | [NP-FW-HRV-001 §11] |
| OI-CVNSHW-03 | Cervical VNS safety case depends on this clip being worn and working | nothing for T1; raises PPG quality need | [NP-HW-CVNS-001 §5.2] |
| OI-RISK2-02 | Hazard analysis owed; inputs in §7 | nothing directly | [NP-HW-VNSCLIP-001 §7] |

The "blocks" column is this extraction's reading except where the source's Blocking column says so (inference).

### 8.6 A14 cervical VNS

| ID | Asks | Blocks |
|---|---|---|
| `OI-CVNSHW-01` | Assign the four conductors; confirm per-electrode 1 kHz sense and 500 ms open detection; fixes the side mapping | schematic, PCB, CAD (connector) [HW §9] |
| `OI-CVNSHW-02` | One source with a side selector, or two sources | schematic, PCB [HW §9] |
| `OI-CVNSHW-03` | State A13 worn and working as a precondition, or give A14 its own cardiac sensing | schematic and CAD if own sensing is chosen [HW §9] |
| `OI-CVNSHW-04` | Specify and measure pad wetted area with tolerance | CAD; Class C safety argument [HW §9] |
| `OI-CVNSHW-05` | CLOSED 2026-09-22; single use not enforced | nothing [HW §9] |
| `OI-CVNSHW-06` | Neck module geometry, retention, mass, neck-size range | CAD [HW §9] |
| `OI-CVNSHW-07` | Gel pad formulation, adhesion, shelf life, biocompatibility for repeat use | CAD (pad stack, inference); 510(k) [HW §9] |
| `OI-CVNSHW-08` | Connector and strain relief; decide once across A11-A14 | schematic, PCB, CAD [HW §9] |
| `OI-CVNS-08` | STM32G071 pin map unresolved | PCB (G1) [FW §14] |
| `OI-CVNS-09` | One enable line or two; follows from `OI-CVNSHW-02` | schematic, PCB (G1) [FW §14; HW §4.3] |
| `OI-CVNS-01` | Drive and SPI HAL stubs | nothing (integration test) [FW §14] |
| `OI-CVNS-06`, `-07` | FAI-CV02 and FAI-CV01 benches on a T2 prototype | nothing (needs a prototype) [FW §14] |
| `OI-CVNS-13`, `-15` | False-trip rate and underived cross-check constants | nothing [FW §14] |
| `OI-CVNS-16`, `-17` | Side field; burst waveform nothing can carry | schematic if the burst is built (it would change `REQ-CVNS-03`, `-04`) [FW §14.9] |
| `OI-CHARGE-07` | Three unmeasured electrode areas; the cervical limb closes with `OI-CVNSHW-04` | CAD [HW §5.3; `docs/status/pending-decisions.md` line 1202] |
| `OI-SWCI-34` | Impedance analog front end unspecified and uncalibrated | schematic, PCB [cfg lines 394-406] |
| `OI-ACC-07` | Tell the wearer which pad failed; app side done, hub side waits on `OI-CVNSHW-01` | nothing [HW §6] |
| `OI-UPG-08` | Tier identity provisioning; every unit is T1 until then | nothing on the drawing; blocks operation [NP-REG-UPG-001 `OI-UPG-08`] |

### 8.7 A15 TMS coil

| ID | Asks | Blocks |
|---|---|---|
| `OI-PWR-02` | BLOCKING: is 0.1–0.5 T correct for 120 % RMT protocols | schematic, PCB, CAD [BUDGET line 494] |
| `OI-PWRTH-01` | BLOCKING: coil thermal path | CAD; schematic (sensing, governor) [THERM §16] |
| `OI-PWRTH-07` | Passive or active applicator | schematic, PCB, CAD [THERM §16] |
| `OI-PWRTH-09` | ME returns a coil envelope; co-decide with `OI-PWR-02` | CAD; every electrical value re-runs [THERM §16] |
| `OI-PWRTH-05` | Active-shielding claim unqualified for TMS | nothing [THERM §16] |
| `OI-PWRTH-06` | Add the T2 + TMS row to `hardware-detail.md` §4.5 | nothing [THERM §16] |
| `OI-PWR-04` | Narrowed to inlet (d), or (a) | schematic, PCB [THERM §11] |
| `OI-TMS-01` | Mass is coupled to thermal budget and fit system | CAD [HW §9] |
| `OI-TMS-02` | No acoustic requirement; couples to the A11 cups | CAD (inference: housing damping); T2 release [HW §9] |
| `OI-TMS-03` | Patient-facing dose, train and contraindication controls | schematic if hardware-enforced (inference); T2 release, 510(k) [HW §9] |
| `OI-TMS-04` | Energy-store safety case under IEC 60601-1 | schematic, PCB, CAD [HW §9] |
| `OI-TMS-05` | Positioning, retention, target registration | CAD [HW §9] |
| `OI-TMS-06` | Applicator interconnect | schematic, PCB, CAD [HW §9] |
| `OI-UPG-05` | Window is a layup choice or a mould feature (outer bowl, A6) | outer-bowl CAD [`docs/np_tool_shell_002.md` §5.4] |
| `OI-HLIM-18` | Whether Rossi 2009 train tables become a pre-signing check | nothing in hardware [`docs/status/pending-decisions.md` line 1195] |
| `OI-UPG-08` | Tier identity provisioning | nothing on the drawing; blocks operation [NP-REG-UPG-001] |

### 8.8 A16 clinical tACS driver

| OI | One line | Blocks | Cite |
|---|---|---|---|
| OI-TACSDRV-01 | site the stage; recommended, not decided | PCB, CAD | [TACSDRV §9] |
| OI-TACSDRV-02 | electrode impedance range and compliance voltage, one decision; neither number exists | schematic | [TACSDRV §9] |
| OI-TACSDRV-03 | risk register for A16; PAN's missing artifact row | nothing (FAI F4) | [TACSDRV §9] |
| OI-TACSDRV-04 | PAN has no thermal budget; ~3.4 W at 40 V; before MECH-1 | PCB, CAD | [TACSDRV §9] |
| OI-TACSDRV-05 | N4 T2 sizing vs cap tail | nothing here; SHELL-002 N4 | [TACSDRV §9] |
| OI-TACSDRV-06 | upgrade path; CLOSED 2026-09-23, new unit | nothing | [TACSDRV §9] |
| OI-TCAP-01 | three limits cannot all hold on 0.0962 cm² | schematic (current rating) | [TACSDRV §3.3] |
| OI-TCAP-03 | driver silicon and topology | schematic, PCB | [TACSDRV §8] |
| OI-TCAP-05 | cap connector | schematic, PCB, CAD | [TACSDRV §8] |
| OI-FMEA-09 | divergence threshold, so sense accuracy | schematic (sense path) | [TACSDRV §5.3] |
| OI-TACS-02 | driver source of truth; stays OPEN until the four above close | umbrella | [TACSDRV §7; docs/status/pending-decisions.md:1245] |
| OI-EEGNET-07 | cap tail conductor count, 23 or 44 | connector pin count | [TACSDRV §7, §9] |
| OI-HUB-C16 residual | tES rating of the analog crosspoint; does not attach to this stage | nothing here | [TACSDRV §4.1.1(b)] |
| OI-TCAP-04 | cost re-scope | nothing | [TACSDRV §7] |

### 8.9 A17 T2 cap

| OI | One line | Blocks | Cite |
|---|---|---|---|
| OI-TCAP-01 | three limits unsatisfiable on 3.5 mm; enlarge, lower current, or revisit basis | CAD; schematic rating | [TCAP §9] |
| OI-TCAP-02 | density limit has no production consumer | nothing | [TCAP §9] |
| OI-TCAP-03 | driver silicon, compliance, sense path | schematic, PCB (driver side) | [TCAP §9] |
| OI-TCAP-04 | cost re-scope | nothing | [TCAP §9] |
| OI-TCAP-05 | no mechanical, sizing or connector specification | CAD, PCB, connector | [TCAP §9] |
| OI-TCAP-06 | artifact row; row now exists as A17, remainder is mechanical spec, risk register, gate | nothing (FAI) | [TCAP §9; NP-ART-001 line 286] |
| OI-TCAP-07 | tACS band disagreement | nothing; input to -01 | [TCAP §9] |
| OI-EEGNET-07 | concurrent TMS + 21-ch tES? 23 vs 44 conductors | schematic, connector, tail | [TCAP §5] |
| OI-TACSDRV-02 | electrode impedance range and compliance voltage | insulation/connector voltage rating | [TCAP §8] |
| OI-HLIM-09 | HD-tDCS session ceiling reached in seconds on this electrode | electrode size (follows OI-TCAP-01) | [docs/status/pending-decisions.md:1184] |

### 8.10 A18 to A27

| ID | One line | Blocks |
|---|---|---|
| `OI-ART-08` | A17 cap: mechanical specification, risk register, gate | CAD |
| `OI-ART-09` | Bring the six hardware specifications to F1/F2 maturity | schematic, PCB, CAD |
| `OI-ART-10` | Supplier checklist still scoped to the retired shell | nothing (procurement) |
| `OI-ART-11` | A18 pad specification with area tolerance, and a risk entry; blocks T1 BES/tDCS release | CAD |
| `OI-ART-12` | Confirm sub-parts scoped into parent rows; re-audit against a BOM | nothing |
| `OI-MMSOCK-11` | Where T1 tES pads connect, and their hardware | schematic, PCB, CAD |
| `OI-MMSOCK-10` | tACS on a T1-B lattice electrode; area must travel with the command | nothing for A18 |
| `OI-CHARGE-07` | The 25, 0.5 and 2 cm² areas have never been measured | CAD |
| `OI-CHARGE-06` | 150 mC/cm² pending Regulatory sign-off | nothing |
| `OI-NPPS-TES-01`, `-03` | More than one tDCS pair; no BES site field | schematic (scope) |
| `OI-STIM-01` to `-07` | Stimulation HAL, all stubs | schematic |
| `OI-SWCI-34` | Impedance analog front end specified nowhere | schematic, PCB |
| `OI-FMEA-05`, `-14`, `-15` | Mid-session impedance; tES impedance floor; rating of a tDCS ramp step | schematic (sense path) |
| `OI-RISK2-12`, `OI-HLIM-17` | Rate back-to-back tDCS; whether a per-day limit exists | nothing |
| `OI-ACC-11` | A19 actuator, by bench | schematic, PCB, CAD |
| `OI-ACC-12`, `OI-HLIM-15` | A19 tolerability study; limits and an enable line | schematic (enable) |
| `OI-TSHELL2-05`, `-06`, `-07`, `-09` | Boss DFM, load analysis, tether anchor, boss coordinate | CAD |
| `OI-NASAL-07` | One shared accessory connector, cable and strain relief | schematic, PCB, CAD |
| `OI-THCOOL-11` to `-14` | Fog detection, depleting-sink planning, dose re-run, accessory UID and thermistor | schematic (A20, A21) |
| `OI-HTOOL-02`, `-05`, `-08`, `-09` | Lace OD; tether sweep; hub port list; cover boss size | CAD |
| `OI-EEGNET-14` | Seating concentricity unspecified and unmeasured | CAD (A24, A27) |
| `OI-SHELL2-02`, `-10`, `OI-TACSDRV-01`, `-04` | Boss contact layout; ADS1299 site; A16 site; PAN thermal budget | PCB, CAD (A25) |
| `OI-SHELL2-15` | Seat gate values; plug and insert specification | PCB, CAD (A26) |

Closed: `OI-ART-01`, `-02`, `-03`, `-04`, `-05`, `-06`, `-07`. [NP-ART-001 §6]

## 9. Missing, with no open item found

### 9.1 Gaps that several artifacts share

These are drawn from the lists below; the citations are there.

- **Output voltage (compliance).** No figure exists for A13, A14 or A18, and no open item asks for one. A16 has one (`OI-TACSDRV-02`).
- **The hub accessory port.** No pin-out, supply rail, current budget or port count. The connector items ask for a part, not for the port's electrical definition.
- **How the hub knows what is plugged in.** No hardware detection or identity scheme for A14, A15, A17 or A18. A13 is detected only when worn.
- **Patient-side electrical safety.** No isolation, leakage current, DC blocking or applied-part class for A12, A13, A14, A16 or A17.
- **A hardware current limit** independent of commanded dose: none stated for A18, and none found for A13 or A14.
- **Environment.** No ingress rating, cable length, flex life or drop requirement for the accessories that touch the body.
- **Coexistence with EEG.** No rule for running stimulation while the same conductor or pad records EEG (A13, A17), and none for TMS pulses beside the EEG front end.

### 9.2 A11 audio cup (interfaces, safety)

"No open item" is judged from §1 to §8.1 and a scan of §9 and the §8.2 rows; the driver's stray magnetic field is not listed because the part-selection list covers it (`SEL-P09`).

- Ingress rating and sweat or liquid resistance of the cup, transducers and microphone [NP-HW-AUDIO-001 §1 to §8: absent]
- Electrical bonding of the silver-coated mesh and the aluminium bayonet (to shell, DRL or ground), needed for any RF claim and for ESD [NP-HW-AUDIO-001 §6.3: absent]
- Arm-side interface: which arm part takes the bayonet, load, and how the cable crosses a rotating, user-removable joint [NP-HW-AUDIO-001 §2, §8: absent]
- Cup adjustment range (height, swivel) against the 52 to 62 cm head range [NP-HW-AUDIO-001 §2, §8: absent; CLAUDE.md §4.4 for the range]
- Means of holding the bone element on the mastoid while an over-ear pad seals around the ear; contact force and pressure are the open part (`OI-AUDIOHW-04`, `-05`) [NP-HW-AUDIO-001 §2, §8: absent]
- Open, short and unplugged-cup detection for transducers, and hardware fault protection against DC or amplifier failure. With no safety-MCU line, software refusal is the only control on record [NP-HW-AUDIO-001 §5, §7: absent]
- Frequency bound for the bone path: REQ-AUDIO-25 binds only the planar path, and the hub check bounds `carrier_hz` only in binaural and isochronic modes, so a bone tone in noise or off mode is unbounded in frequency [NP-HW-AUDIO-001 §5.3 REQ-AUDIO-25; firmware/hub_control/include/np_cmd_limits.h line 176 onward; np_mod_audio.c line 158 onward]
- Operating and storage temperature range, drop and impact requirement [NP-HW-AUDIO-001 §1 to §8: absent]

### 9.3 A11 audio cup (part selection)

- Total conductor count per cup, and a pinout or net list: "not counted here". OI-AUDIOHW-07 selects a cable and connector but does not list this. [§8.2.4 Q2]
- Microphone performance: sensitivity, noise, overload level, bandwidth, supply. OI-AUDIOHW-09 names none of them. [§9 OI-AUDIOHW-09]
- Microphone preamplifier and ADC in the hub: OI-AUDIOHW-14 lists only the output stage. [§9 OI-AUDIOHW-14]
- Circuit that measures driver impedance for the mesh check (excitation, sense, range): only a HAL returning float Ω. [np_mod_audio.c; §8.2.2 SEL-P01]
- Codec sample rate and bit depth, audio-band noise floor. The noise floor is assigned in prose to the hub amplifier and codec but no figure or criterion is asked for in OI-AUDIOHW-14. [§8.2.7 F; §9]
- Contact pressure limit at the mastoid: "a question for human-factors", with no item raised. [§8.2.2 SEL-B09]
- Fault protection for the cup lines (short, open, unplug, DC at the driver) beyond the single word "protection" in OI-AUDIOHW-14. [§9 OI-AUDIOHW-14]
- Safe discharge of a piezo HV line on unplug. [no mention in §8.2, §9]
- Accept or reject limit for stray field: assigned to EMC in SEL-P09 but owned by no OI. [§8.2.2]
- Left-right match limits, THD limits, H_tol, H_seal, H_B: "not set"; only implied by OI-AUDIOHW-04. [§8.2, §8.2.2]

### 9.4 A12 intranasal probe

- Reference LED: wavelength, drive, firmware entry point. [np_sw02_platform_hal.h:299-310]
- Drive current range and the mapping from protocol mW/cm² to the 8-bit registers for this probe. [NP-HW-NASAL-001 §5.2 item 1]
- Per-side contact and per-side sleeve authentication. [np_sw02_platform_hal.h:304-305]
- Probe-seated-but-not-in-use state: detection is by tissue contact and sleeve only, so a connected bare probe is indistinguishable from none. [np_mod_intranasal.c `np_mod_intranasal_detect`]
- Location of any electronics: whether drivers and PD amplifier are in the hub, the Y-junction or the tips. [NP-HW-NASAL-001 §1, §2]
- Ambient-light rejection for the PD contact and dose readings. [NP-HW-NASAL-001 §4]
- Sensing of which depth ring is fitted: stated as absent, with no item to add it. [NP-HW-NASAL-001 §2.1]
- Drop, flex-fatigue and mating-cycle requirements for junction and cable. [NP-HW-NASAL-001 §7]
- Ingress rating, mass and cable length. [NP-HW-NASAL-001 §8]
- Electrical-safety classification of a mucosa-contacting part (leakage, isolation). [absent from NP-HW-NASAL-001]

### 9.5 A13 auricular VNS/HRV clip

- Assignment of conductors 3–6, the return path for each ear, and any shield. [NP-HW-VNSCLIP-001 §4.2]
- Number of stimulation electrodes per ear, and whether bilateral drive is two channels or one across both ears. [NP-HW-VNSCLIP-001 §2]
- Stimulator compliance voltage, charge-balance error, residual DC, output isolation. [NP-HW-VNSCLIP-001 §4.1]
- Per-ear contact confirmation: both impedance checks return one number for a bilateral clip. [np_sw02_platform_hal.h:354; np_safety_config.h:410]
- Contact loss during a session: the safety check is pre-enable only; partial detachment is listed as a hazard with no control. [np_impedance_check.c:9-12; NP-HW-VNSCLIP-001 §7]
- Whether stimulation and EEG reference may run at the same time, and how the front end recovers. [NP-HW-VNSCLIP-001 §4.3]
- Pin clash PA4–PA7 on the safety MCU (contradiction 3). [np_safety_config.h:49, 409-413]
- PPG signal-quality requirement for its role in the cervical VNS interlock. [NP-HW-CVNS-001 §5.2]
- Location of drive and PPG electronics: §1 places the front ends in NP-HW-HUB-001, which contains nothing on this accessory or on an accessory port. [NP-HW-VNSCLIP-001 §1; docs/np_hw_hub_001.md, search 0 hits]
- Cable length, OD, flex life; clip mass; ingress; cleaning method. [NP-HW-VNSCLIP-001 §8]

### 9.6 A14 cervical VNS

- Output compliance voltage and maximum load the current source must drive. [HW, whole document]
- DC-blocking, leakage-current and single-fault current limits for a neck electrode; the applied-part type under IEC 60601-1. [HW, whole document]
- Current accuracy, resolution and pulse-timing tolerance. [HW, whole document]
- Accessory detect mechanism in hardware (only the `OI-CVNS-HUB-04` software stub). [`np_mod_cvns.c` line 55]
- Cable length, diameter, conductor gauge, flex life, shield termination. [HW §4.2]
- Cable breakaway force at the neck (listed as a hazard, no item names it). [HW §7]
- Ingress rating, cleaning agents, storage of partly used pads. [HW, whole document]
- An open item for the 5 kΩ / 10 kΩ gate mismatch and for the `REQ-CVNS-09` polarity wording (targeted greps of `np_fmea_001.md`, `np_risk_002.md` and `pending-decisions.md` found none). [see contradictions 1, 3]

### 9.7 A15 TMS coil

- TMS window outline, size and location on the bowl, and which of the seven targets it serves. `OI-UPG-05` asks only how the window is made. [`docs/np_tool_shell_002.md` §5.4; `np_hub_types.h` line 573]
- Coil-to-scalp standoff through the shell, and its effect on the 4.1× shortfall. [THERM §7]
- Pulse trigger and timing interface between hub, driver and cancellation gate. [HW §4]
- What `NP_SAFETY_EN_TMS` physically interrupts, and the safe state of a charged bank after a cutoff. The bleed-down half is in `OI-TMS-04`; the enable half is not. [HW §4, §6.3]
- EMC: the effect of 22.1 kT/s and 1,989 A pulses on the EEG front end, fluxgates, Helmholtz coils and the hub. [HW, whole document]
- Mechanical pulse force on winding, potting and window. [HW, whole document]
- Field accuracy, resolution, repeatability and coil calibration; mapping from % motor threshold (descriptor) to tesla or bank voltage. [HW §3; `np_hub_types.h` line 576]
- Coil presence detection and identity. [HW, whole document]
- Capacitor life in pulses and any service limit. [HW, whole document]

### 9.8 A16 clinical tACS driver

- Output accuracy, resolution, slew, DC offset / residual net charge, channel crosstalk and noise requirements [TACSDRV §3: none stated]
- Reference/return definition: how the sum of channel currents is closed (which electrode or node returns it) beyond "charge balance across a montage bounds the sum" [TACSDRV §3.1]
- Digital link type, rate, pins and the boss contact allocation for the supply pair, link and enable [TACSDRV §4.1.1(c)]
- Enable-line polarity, level and cutoff response time at the driver [TACSDRV §5.1: none stated]
- Lead-off / open-electrode detection hardware and impedance measurement source at the driver [TACSDRV: none stated]
- Patient isolation, leakage, fault-current limit and applied-part classification [TACSDRV: none stated]
- EEG recording coexistence: how the ADS1299 inputs on the same conductors are protected from the driver [TACSDRV: none stated]
- Whether 4 mA is per command across a mask while two commands run together, i.e. how independent waveforms are delivered on the wire [np_hub_types.h:619-628]
- Electrode area declaration for clinical tACS (the 25 cm² default, contradiction 5): listed only in a human-input table, `docs/human-input/oi-sw03-01-refusal-independence-table.md:114`; no owning OI found by grep
- Aggregate supply power budget for the stage against the T2 rail [TACSDRV: none stated]

### 9.9 A17 T2 cap

- Oz channel for T2 photoparoxysmal detection (contradiction 1) [TCAP §3]
- Cap presence, identity and tier detection signals to the hub [TCAP: none stated]
- Gel type, volume, filling access and cleaning/reuse or single-use status [TCAP: none stated]
- DRL electrode site; electrode part and contact area of FCz reference and DRL [TCAP §5]
- Stimulation-lead insulation and voltage rating, leakage and isolation [TCAP §4: current only]
- Tail length and bend radius; how the tail is reached and mated at the PAN by the user [TCAP §8: only connector and cable listed, under `OI-TCAP-05`]
- Switching or protection that lets one conductor record µV EEG and carry 4 mA in the 23-conductor case [TCAP §5]
- Coexistence with PBM tiles: whether EEGNET occlusion and transmittance rules bind the cap [NP-HW-EEGNET-001 §5 line 1391 puts the T2 net out of scope]

### 9.10 A18 to A27

- A18: T1 tES compliance voltage; an independent hardware current limit; whether the driver sits on the hub PCB or the PAN.
- A18: skin interface and electrolyte, pad materials, biocompatibility, cleaning and reuse, and a consumable row. `OI-ART-11` asks for "material" in general only.
- A18: how a 25 cm² pad is held on the head with the inner bowl and tiles seated, at any of the 19 sites.
- A18: pad and lead count in the box; no box-contents list names them.
- A18: how the hub knows the pads are fitted, and that a pad is at the commanded site.
- A20 and A21: any specification item, and a mechanical attachment now that no hub heatsink exists.
- A23: any item that would specify the case, including how many plugs it holds.
- A24: Boa part number, maximum fit pressure and pad material.
- A25: an item that creates a PAN specification; `OI-TACSDRV-03` records only the missing row, which now exists.
- A27: wing body geometry, its snap interface, its hub dock, and the A19 lead route from wing to hub.
