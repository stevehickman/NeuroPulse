# Evidence for OI-SW03-01: what, below the app, independently enforces each app and core refusal

**Status:** DRAFT, evidence for the request in `oi-sw03-01-app-safety-class.md`; not sent (no addressee named). **Re-verified against the tree on 2026-12-08, with the tests run (§3a); where §3a and §3 differ, §3a is the current reading.** Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#823](https://github.com/stevehickman/NeuroPulse/issues/823)

**From:** [NeurOne](../GLOSSARY.md#neurone) Software (`OI-SW03-01` in `docs/status/pending-decisions.md`; GitHub #823)

**To:** Quality and Safety (the item's owner), as an attachment to the request above.

**Response needed:** the corrections to the table in section 3 (a row that is wrong, a control that exists and was missed, a gap that is accepted), with the reviewer's name, role and date.

**What this is not:** a classification, and not a verification. It was made by reading source on 2026-11-11. Nothing was run, built or tested. It does not decide whether [SW-03](../GLOSSARY.md#sw-01-sw-02-sw-03-sw-04) stays Class B.

## 1. Question this table answers

The request asks whether Class B is still right for SW-03 (the companion app and the shared core). Its rationale reads "SW-01 and SW-02 provide independent stimulation safety" (`NP-SW-001` §3.1). That holds for a given refusal only if SW-01 ([safety MCU](../GLOSSARY.md#safety-mcu), Class C) or SW-02 (hub firmware, Class B) enforces the same limit on a quantity it receives or measures itself. This file records, per refusal, whether it does. It replaces the preliminary eight-row table in section 3 of the request, which was marked unverified.

## 2. What the safety MCU (SW-01) can see

Its inputs are: an enable-request bitmask, the session hash and [Ed25519](../GLOSSARY.md#ed25519) signature, **commanded** current per channel, an electrode area and a phase width per channel (both **declared by the hub**, in a frame protected by a checksum and not a signature), R-peak pulses, [NTC](../GLOSSARY.md#ntc) readings and [contact impedance](../GLOSSARY.md#electrode-impedance).

It receives no [PBM](../GLOSSARY.md#pbm) [irradiance](../GLOSSARY.md#irradiance), duty, frequency or wavelength, no audio level, no visual frequency, no stimulation timing beyond the heartbeat and no session length. A limit on any of those cannot be enforced by it.

Legend for the verdict column:

- **Independent:** SW-01 or SW-02 enforces the same limit on a quantity it receives or measures, so the app's refusal is not the only control.
- **Partial:** something bounds it, but not the same limit, or the bound is not built, or it trusts a value the hub supplies, or it clamps where `CLAUDE.md` §3 says to refuse.
- **App only:** nothing below the app was found.
- **Hardware:** bounded by circuit design, outside SW-01 and SW-02. It does not bear on the software class.

## 3. The table

| # | Refusal in the app or core | Lower-level enforcement found | Verdict |
|---|---|---|---|
| 1 | Session signature: an unsigned protocol is unusable | SW-02 `np_protocol_verify_and_parse` refuses a bad signature (`BAD_SIGNATURE`, `WRONG_DEVICE`). SW-01 `np_session_sig.c` verifies Ed25519 again and withholds `granted_mask` while `SIG_PENDING` | **Independent for integrity and origin.** It does not check that signed content is safe; see row 31 |
| 2 | Tier: a [T2](../GLOSSARY.md#t2) modality on a [T1](../GLOSSARY.md#t1) unit | SW-02 `np_protocol_tier_admit` works from the modality set, not from the app-computed `FLAG_T2_TIER`. SW-01 `np_tier_identity.c` strips T2 enable bits unless its signed [OTP](../GLOSSARY.md#otp) record says T2. Not in force until `OI-UPG-08`: every unit is T1 | **Independent**, fail-closed to T1 |
| 3 | Hardware version: a protocol compiled for another layout | SW-02 `np_protocol_hw_version_admit` (version from the [MCU](../GLOSSARY.md#mcu)'s verified record), `np_layout_admit`, `np_layout_check_protocol_addresses` | **Independent** |
| 4 | Charge per phase, 40 µC/cm² ([BES](../GLOSSARY.md#bes)/tACS, [VNS](../GLOSSARY.md#vns), [cVNS](../GLOSSARY.md#tcvns), clinical [tACS](../GLOSSARY.md#tacs)) | SW-01 `np_charge_monitor.c`: commanded current times phase width divided by area, checked every tick. **Area and phase width are what the hub declares.** `OI-SIMFW-34`: an area raised mid-session moved the budget and the channel was not cut | **Partial.** Independent of the app, not of the hub. Fixed-pad areas are unmeasured constants (`UC-006`, #386) |
| 5 | DC charge, 150 mC/cm² per session ([tDCS](../GLOSSARY.md#tdcs), [HD-tDCS](../GLOSSARY.md#hd-tdcs)) | SW-01 accumulates current times time per channel against 150 times the area. A tDCS command with no declared area arms the geometry gate and the MCU never grants the channel | **Partial**, same caveat as row 4. The 150 is provisional (`OI-CHARGE-06`) |
| 6 | Commanded current: BES at most 1 mA, tDCS at most 2 mA, [auricular VNS](../GLOSSARY.md#tavns) at most 40 mA | SW-02 drivers **clamp** (`STIM_MAX_AMP_BES_UA`, `STIM_MAX_AMP_TDCS_UA`, `NP_VNS_MAX_CURRENT_UA`). SW-01 has no current ceiling, only rows 4 and 5. **Update 2026-11-11: the three drivers now refuse (`NP_HUB_ERR_INVALID_ARG`) at the same values, at dispatch and at upload (`NP-FW-HUB-001` `REQ-FWHUB-78`)** | **Partial.** The hub bounds it by clamping, which §3 says a ceiling must not do. The 40 mA is a stop-gap (#554, #559). **Update 2026-11-11: independent at SW-02 only**, as row 7; the clamping objection is gone |
| 7 | tDCS 30 s ramp, at most 3 electrode pairs | SW-02 `STIM_MIN_RAMP_S` is 30 s in `np_mod_stim.c`. No SW-01 check found. *(This reading missed that the driver raised a shorter ramp to 30 s, a clamp. Since 2026-11-11 it refuses one, `REQ-FWHUB-78` (b); the constant is in `np_cmd_limits.h`.)* | **Independent at SW-02 only** |
| 8 | PBM peak irradiance, 400 mW/cm² | No irradiance value reaches SW-01. The drive stage U3 caps peak current in hardware (`REQ-TDRV-01`). The core's per-channel refusal is the channel's full-scale output (403 mW/cm² at 660 and 808 nm, 28 at 1064 nm), not 400 | **Hardware.** The core's bound differs from the §3 figure (`OI-HWFIT-01`) |
| 9 | PBM time-averaged weighted sum, Σ Ēᵢ/(200 × [C_A](../GLOSSARY.md#c_a)) at most 1 | **Not built** in the core (`OI-HEXTILE-30`, `-31`). U4's average bound is not built. C_A constants are unverified (`OI-BIBPBM-01`) | **App only, and not built there either.** The clearest gap |
| 10 | PBM duty and [continuous wave](../GLOSSARY.md#cw) | The validator rejects duty above `PBM_DUTY_CYCLE_MAX_PERCENT`. Separately `compiler.rs duty_reg` silently clamps the register at 0x32 (25 %). SW-02 `np_mod_pbm.c` clamps to `NP_PBM_DUTY_MAX_REG`. The 25 % cap was retired as policy at Rev 59; these clamps are what `OI-HEXTILE-31` says to remove. **Update 2026-11-11: SW-02 now refuses above 25 % (`REQ-FWHUB-78` (e), interim until `OI-HEXTILE-31`); the core's `duty_reg` clamp is unchanged. Second update 2026-11-11: the core refuses above 25 % too (`REQ-NPPS-33` (a)), so a CW block is refused by the validator, the compiler and SW-02** | **Partial.** Both clamps contradict refuse-never-reshape. **Update 2026-11-11: one clamp is left, the core's. Second update: none is left; three independent refusals at the same interim 25 %** |
| 11 | Scalp temperature, 42 °C | SW-01 `np_thermal_interlock.c` cuts `PBM_CRANIAL` at 62 °C junction. Its table does not match its stated divider (`OI-SIMFW-24`) | **Independent** of any parameter, but a cutoff after the fact. A thermal-dose admission gate is not built (#440) |
| 12 | PBM concurrent power | SW-02 `np_pbm_power_gov.c` refuses every load until `OI-FWHUB-09` | **Independent**, by refusing everything |
| 13 | Audio, 85 [dB](../GLOSSARY.md#db) SPL | SW-02 `np_mod_audio.c` refuses `level_half_db` above 85 dB SPL (`REQ-AUDIO-19`). No SW-01 check. No exposure-duration model (`OI-AUDIOHW-02`) | **Independent at SW-02 only**, for level only |
| 14 | Visual: photic driving at 3 to 30 Hz | SW-02 `np_protocol_photic_admit` at load and `np_mod_visual.c` at dispatch (`REQ-FWHUB-65`, `-66`). The detector is not built (`OI-FWHUB-29`). [IEC 62471](../GLOSSARY.md#iec-62471) exposure: [IR proximity](../GLOSSARY.md#ir-proximity-sensor), [Hall sensor](../GLOSSARY.md#hall-sensor) and a hardware current limit | **Independent at SW-02**, plus hardware |
| 15 | Zone model: danger and caution on current density | The charge-density boundaries equal rows 4 and 5. The RMS and mean current-density boundaries are advisory per `zones.rs`; no SW-01 or SW-02 equivalent found. All are placeholders (`UC-073` to `UC-077`) | **App only** for RMS and mean density. **Partial** for [charge density](../GLOSSARY.md#charge-density) |
| 16 | Caution acknowledgement | Nothing below the app checks it | **App only**, by design (a consent step) |
| 17 | Session finite and non-zero (`SWR-SS-01`) | The hub runner ends a session at the descriptor's `duration_ms`, which the app writes. The hub parse rejects only an overflow of start plus duration (`np_protocol.c`). No session-length cap in SW-01 or SW-02 except cervical VNS (`NP_CVNS_SESSION_MAX_S`, 120 s). The pause limit defaults to no limit (`np_pause_limit.h`). Searched `firmware/hub_control`, `firmware/safety_mcu` and `firmware/common` | **App only**, except cervical VNS. Most modalities have no defined health limit to compare against (#563) |
| 18 | Command count, socket overlap, composite overlap | SW-02 `CMD_TOO_MANY`, address checks, parameter-length checks | **Independent** (structural) |
| 19 | VNS contact impedance, 500 ohm to 5 kohm | SW-01 `np_impedance_check.c`; SW-02 pre-check | **Independent** of the app |
| 20 | Cervical cardiac interlock | SW-01 `np_cardiac_interlock.c`: R-peak monitor, pre-arm hold, staleness cutoff | **Independent** of the app |
| 21 | Unsupported VNS trigger, burst rules, pulse-width and frequency fit | SW-02 parameter handling only | **App only**, but these refuse unsupported behaviour, not a harm limit |
| 22 | Pause and stop (`SWR-SS-05`, `-06`) | SW-02 runner implements both. The independent stop is pulling the [USB-C](../GLOSSARY.md#usb-c) cable (`SWR-SS-08`), whose safety is open (`RISK-PWRSRC-01`) | **Partial.** The app is the only commanded stop |
| 23 | PBM wavelength: an unmapped wavelength is refused, never moved to the nearest channel | `wavelength.rs`, `resolve_one_channel`. The mapping windows are user-editable inputs (`wavelength_rules`); the shipped default is each §3 band widened by 10 nm a side. The hub receives a channel and a drive register, not a wavelength. Versioning of the rules is #564 | **App only** |
| 24 | [TMS](../GLOSSARY.md#tms) (T2): intensity, frequency, pulse count | The core refuses intensity above its 8-bit register but **silently clamps** frequency and pulse count at 65535 (`encode_tms`); the validator checks `maxPulsesPerSession` separately. The hub TMS driver is a stub that returns `NOT_PRESENT` (`np_mod_t2_stubs.c`). SW-01 has the tier gate and an enable line, no dose control. No patient-facing dose control exists (#389, #563) | **App only.** Hardware and driver not built |
| 25 | 1170 nm deep PBM (T2), at most 1000 mW/cm² | The core refuses above 1000; duty clamps as in row 10. The hub driver is a stub. SW-01 has the tier gate and an enable line; its NTC channels are cranial and hub | **App only.** Driver not built |
| 26 | Clinical tACS (T2), at most 4 mA, channel count in range | The core refuses both. Hub driver is a stub. SW-01 charge monitor covers the shared `CLIN_STIM` line using a hub-declared area | **Partial**, as row 4 |
| 27 | HD-tDCS (T2), at most 2 mA | The core refuses above 2 mA. Hub driver is a stub. SW-01 DC charge check with the geometry gate; ring and bilateral montages imply a fixed 3.5 mm electrode area (`OI-CHARGE-02`) | **Partial**, as row 5 |
| 28 | Cervical VNS (T2): current at most 2 mA, frequency at most 25 Hz | The core refuses (`encode_cvns`). SW-02 `np_mod_cvns.c` **refuses**, not clamps, an amplitude above `NP_CVNS_CURRENT_UA_MAX`, a frequency above its maximum and a pulse width outside 200 to 1000 µs, and caps duration at 120 s. SW-01 has the cardiac interlock, the charge check and the tier gate | **Independent.** The one modality with a real hub driver that refuses |
| 29 | Intranasal PBM | The core refuses above the channel's full-scale output. SW-02 `np_mod_intranasal.c` requires an authenticated probe (`SAFETY_REJECTED` otherwise) and clamps duty at 25 % (`INS_DUTY_MAX`); it has no irradiance check. **Update 2026-11-11: it now refuses a duty above 25 % (`REQ-FWHUB-78` (d)).** SW-01 has the enable line only. Scalp ceilings do not apply (`OI-NASAL-02`) | **Partial** (authentication and a duty clamp; irradiance is the drive stage's, outside software) |
| 30 | Vibrotactile accessory: at most 1.2 G | The core refuses outside 0.6 to 1.2 G. No hub driver among `firmware/hub_control/modules/`; no SW-01 enable line for it | **App only.** Hazard class not assessed here |
| 31 | The signing step itself | `HubDescriptorCompiler.compile` runs the core's compile (which holds the refusals above), then `signer.sign` over the unsigned region; nothing is checked after signing. SW-01 and SW-02 verify against an Ed25519 public key in OTP, written at manufacture (provisioning in `NP-FW-OTA-001`, not traced here, including who holds the private key) | **Note on row 1.** The signature proves who signed and that nothing changed. Whatever the signer signs, the helmet accepts. The app is the root of trust for protocol content |

## 3a. Re-verification, 2026-12-08

Every row was re-read against the current tree, and the controls were run where a test exists:

- the firmware host tests: `cmake -DNP_BUILD_TESTS=ON firmware` and `ctest`, **92 of 92 targets pass**, the safety MCU's among them;
- the shared core's tests: `cargo test -p neurone-npps-core`, **465 pass**.

The tests named below exist and pass; a control with no test is said so. Read-only otherwise: no firmware or app code was changed for this section. Git history before 2026-11-21 is not in the clone, so a change is dated "since 2026-11-11" and no more precisely.

**Two findings change the reading of row 1, and through it rows 4, 5, 26 and 27. They are raised as `OI-FWHUB-48`.**

1. **The safety MCU never receives the session signature on the device.** `REQ-FWHUB-18` (`NP-FW-HUB-001` §7.3) has the hub call `np_safety_spi_send_session_sig` after the first RUNNING heartbeat. No production source calls it; the only callers are the simulator harness and a hub test (`OI-SIMFW-74`). The MCU therefore stays in `SIG_PENDING` and grants no line. That fails closed, but the second, Class C signature check is not in the chain today.
2. **Even once called, the check could not pass with an app-signed protocol.** `NP-FW-HUB-001` §7.3 sends "32-byte [SHA-256](../GLOSSARY.md#sha-256) of the signed descriptor portion" and the app's 64-byte signature. `np_session_sig.c` verifies Ed25519 over those 32 bytes. The app (`HubDescriptorCompiler.compile`) signs the raw signed portion, not its hash, and one Ed25519 signature cannot verify over both. The keys do not meet either:
   - the app's key is a fresh random seed per process (`Ed25519ProtocolSigner`; persistence is `OI-UI-KMP-07`);
   - the hub verifies with `NP_CFG_PROTO_PUB_KEY` from its Config partition (`np_protocol.c`), which is defined nowhere and read through a [HAL](../GLOSSARY.md#hal) that traps on target;
   - the MCU verifies with the manufacturing root in OTP (`np_hal_otp.c`).

   Whether these are one key, per unit or per fleet, and who holds the private key, is not specified anywhere read (`NP-FW-OTA-001`, cited for provisioning, does not exist as a file).

| # | Still accurate? | What changed, or what §3 missed | Verdict now | Tests that pass |
|---|---|---|---|---|
| 1 | Partly | SW-02 also refuses an unknown serial, a missing upload challenge and a zero duration. SW-01's check is built but never reached (finding 1), and could not pass (finding 2) | **Independent at SW-02 only.** SW-01's check is absent from the chain | `test_signature_check_arguments`, `test_upload_challenge` (hub); `test_a_bad_signature_is_a_cutoff` (MCU, through the simulator) |
| 2 | Yes | SW-01's tier authority key is all zero, so every unit reads T1 (`OI-UPG-08`) | Independent, fail-closed | `test_tier_admit_matrix`, `test_t2_is_derived_not_flagged`, `np_tier_identity_tests.c` |
| 3 | Yes | New: a version with no hardware profile loads nothing (`np_chan_decl_admit`). The MCU's version record never verifies today, so it reports the default | Independent | `test_hw_version_admit`, `test_a_helmet_whose_version_has_no_hardware_profile_loads_nothing` |
| 4 | Yes, with gaps | Areas now come from hardware profiles (all [PROVISIONAL](../GLOSSARY.md#provisional-placeholder-uncalibrated-unvalidated), `UC-006`). **VNS and cervical VNS have no geometry gate: an undeclared area falls back to 25 cm².** A declared phase of 0 µs counts as no charge and is never cut; two simulator tests pin both as current behaviour. `OI-SIMFW-34` still open. Constant 40 µC/cm² equals §3 | Partial | `test_phase_ceiling_pulse`, `test_decl_gate_*`, `test_bes_geom_gate_*` |
| 5 | Yes | tDCS area from the signed descriptor, smallest wins. Constant 150 mC/cm² equals §3 (provisional, `OI-CHARGE-06`) | Partial | `test_dc_session_limit_enforced`, `test_tdcs_geom_gate_blocks_until_applied` |
| 6 | Yes | Refused at dispatch and at upload. New: BES frequency 0.5 to 40 Hz refused. Constants 1 mA, 2 mA, 40 mA equal §3. The tDCS 0.1 mA floor is not checked at the hub | Independent at SW-02 only | `test_bes_above_the_limit_is_refused_and_starts_nothing`, `test_a_command_outside_a_driver_limit_is_refused_at_upload_and_leaves_nothing` |
| 7 | Partly | The 30 s ramp is refused (`NP_TDCS_MIN_RAMP_S`, equals §3). **"At most 3 electrode pairs" is checked nowhere below the app** | Ramp: independent at SW-02. Pairs: **app only** | `test_tdcs_outside_its_limits_is_refused_and_starts_nothing` |
| 8 | Partly | The validator now refuses above 400; the compiler still refuses only above full scale (403 at 660 and 808 nm). §3 missed `firmware/pbm`: it throttles **measured** aggregate irradiance above 600 mW/cm² by lowering duty in a running session, the reshaping `OI-FWHUB-35` (7) records | Hardware | None for the validator's 400 or the compiler's full-scale refusal |
| 9 | Yes | Nothing: no weighted-sum or C_A code anywhere (`OI-HEXTILE-30`, `-31`) | **App only, not built anywhere** | None |
| 10 | Yes | Three refusals at the interim 25 %: validator, compiler (also refuses continuous wave), hub at dispatch and load. No clamp left on the dispatch path | Independent at SW-02 (interim figure) | `no_silent_clamp.rs`; `np_mod_intranasal_tests.c`; none for a cranial duty refusal |
| 11 | Partly | `OI-SIMFW-24` fixed (the NTC table is computed from the divider); the circuit is PROVISIONAL (`UC-217`). 62 °C junction is stated, not derived, to correspond to 42 °C | Independent, a cutoff after the fact | `np_thermal_interlock_tests.c`, `np_sim_safety_tests.c` |
| 12 | Yes | `np_pbm_power_admit` still refuses everything (`OI-FWHUB-09`) | Independent, by refusing everything | `np_socket_dispatch_tests.c` |
| 13 | Yes | Also refused at upload. New tone ceiling 1,000 Hz (`REQ-AUDIO-25`). The ceiling is a level, not a dose, by design. **§3 cited `OI-AUDIOHW-02` for an exposure model; that item is the [bone-conduction](../GLOSSARY.md#bone-conduction) ceiling** | Independent at SW-02 only (level and tone) | `np_mod_audio_tests.c` (`REQ-AUDIO-19#b`) |
| 14 | **No** | The range is **1 to 65 Hz**, not 3 to 30, and [EMDR](../GLOSSARY.md#emdr) alternation at a cadence of 0.5 Hz or more is refused too (`REQ-FWHUB-65` (b)). Detector code exists but its evidence level is NONE, so the zone stays refused. Equals `CLAUDE.md` §4.2 | Independent at SW-02, plus hardware | `np_mod_visual_tests.c`, `np_runner_load_tests.c` (1, 40, 65 refused; 66 loads), `photic_zone.rs`, `np_ppx_tests.c` |
| 15 | Partly | RMS and mean current density are not advisory: each has a danger boundary the compiler refuses. New caution-only axes (Shannon k; sessions over 7,200 s). Nothing in firmware | App only for RMS and mean density; partial for charge density | `zones.rs` |
| 16 | Yes | The long-session caution also needs an acknowledgement | App only, by design | `zones.rs` |
| 17 | **No** | The hub now **refuses a zero duration**. **The cervical VNS 120 s cap is retired**, so no session-length cap exists anywhere in `firmware/` (searched the whole tree and `common/`; two configured maxima are read by no code). The core's maximum is a configurable limit | Non-zero: independent at SW-02. Upper bound: **app only, for every modality** | `test_rejects_zero_session_duration`, `np_pause_limit_tests.c` |
| 18 | Partly | Overlap is made unrepresentable or overwritten, not refused | Independent (structural) | `test_bitmap_makes_double_drive_unrepresentable`; none for `CMD_TOO_MANY` |
| 19 | Partly | **The MCU's window is 500 Ω to 10 kΩ; the hub's and the app's are 500 Ω to 5 kΩ** | The 5 kΩ ceiling: independent at SW-02 only. SW-01 enforces a looser bound | `test_gate_pending_then_pass`, `test_floor_rejects_zero_and_below` |
| 20 | Yes | New: a hub heart-rate cross-check | Independent of the app | `np_cardiac_interlock_tests.c` |
| 21 | Yes | The hub passes frequency and pulse width to the HAL unchecked | App only (unsupported behaviour, not a harm limit) | `vns_grammar.rs`, `vns_frequency.rs` |
| 22 | Yes | Stop, pause, resume and panic reach the runner; stop and panic need no encryption, pause and resume do. No helmet stop control (`OI-FWHUB-42`) | Partial | `test_stop_write_ends_a_running_or_paused_session`, `test_pause_withdraws_the_enables_stops_the_clock_and_resume_redispatches` |
| 23 | Yes | Rules versioning (#564) is built; the hub refuses only a malformed stamp | App only | `wavelength_version.rs` |
| 24 | **No** | **The core no longer clamps at 65,535**; it carries 32-bit values and refuses beyond them. An unknown `tmsProtocol` encodes as 0 and only the validator's configurable list refuses it. Hub driver still a stub | App only | `no_silent_clamp.rs` |
| 25 | Partly | Duty is refused above 25 %, not clamped. A 1,000 mW/cm² constant exists in `firmware/pbm` but no code reads it | App only | `no_silent_clamp.rs` |
| 26 | Partly | **Clinical tACS declares no area, so the MCU uses the 25 cm² default.** No 4 mA hub constant (only a comment) | Partial, weaker than row 4. Driver is a stub | None |
| 27 | Partly | Ring and bilateral montages declare an area; `standard_2el` does not (25 cm² default). `np_hd_stim` refuses above 2 mA but no protocol reaches it | Partial | An assert in `np_hd_fai_tests.c` |
| 28 | **No** | **The 120 s cap is retired.** Current, frequency and pulse width are refused (equal to `REQ-CVNS-04` and `constants.json`) | Independent for current, frequency, pulse width; no duration cap | `test_control_refuses_out_of_range_descriptor` |
| 29 | Partly | An unauthenticated sleeve is `SLEEVE_NOT_AUTH`; duty above 25 % refused at dispatch and load. No irradiance check | Partial | `np_mod_intranasal_tests.c` |
| 30 | Partly | A hub stub exists (`NOT_PRESENT`), contrary to §3; the safety MCU gates no line for it | App only | `refusals.rs` |
| 31 | Partly | Every platform signs with one Rust-backed `Ed25519ProtocolSigner`, seeded at random per process. See findings 1 and 2 | The note stands; no key path works end to end | — |

**What moved against §4's reading:**
- The clamps of §4 (5) are refusals now, in the core as well as SW-02 (rows 10, 24, 25).
- The app-only set grows by row 7's pair count and row 17's upper bound for every modality (cervical VNS lost its cap).
- Rows 4, 26 and 27 have channels whose area falls back to a default instead of being declared.
- Row 1's SW-01 half is not in force.

## 4. Reading the table

1. **Where SW-01 is independent, it covers electrical channels, on values the hub declares.** Rows 4, 5, 26 and 27 do not depend on the app but do depend on the hub's declared area and phase width (`OI-SIMFW-34`).
2. **PBM, audio, visual, wavelength and timing limits never reach SW-01.** For PBM the independent control is circuit hardware (row 8), and the average-irradiance limit is unbuilt (row 9).
3. **Rows 7, 13, 14 and 18 rest on SW-02 alone.** SW-02 is Class B, the same class as the app. Whether that counts as "independent" for option A is part of the decision.
4. **App only (the app's refusal is the only software control):** rows 9 (not built anywhere), 15 for RMS and mean density, 16, 17, 21, 23, 24, 25 and 30. Rows 24 and 25 are T2 modalities whose hub drivers are stubs, so there is as yet nothing below the app. Rows 9, 15, 16 and 17 bear on T1 as it stands.
5. **Clamps where §3 says refuse:** SW-02 for BES, tDCS, VNS and PBM duty (rows 6, 10, 29), and the core for PBM duty, TMS frequency and TMS pulse count (rows 10, 24). Cervical VNS (row 28) shows the refusing form on a hub driver. **Update 2026-11-11: the SW-02 clamps in this finding are refusals now (`NP-FW-HUB-001` `REQ-FWHUB-78`). The core's remain, with others found since (`OI-FWHUB-35`).**
6. **The signature does not add independence for content** (row 31). It adds integrity and origin.

## 5. What this does not establish

*(Written 2026-11-11. §3a, 2026-12-08, ran the firmware and core tests, compared every hub and safety MCU constant in rows 4 to 7, 13, 14, 25, 26, 28 and 30 with its limit, widened row 17's search to all of `firmware/` and `common/`, and traced row 31's keys as far as the documents go. What is still not established: any control on a device or against a hub; the hex-tile firmware (SW-04); the bootloader and [OTA](../GLOSSARY.md#ota) path; who holds the signing keys.)*

- **Nothing was run.** Read from source and comments. A comment saying a control exists is not evidence that it works; `OI-CHARGE-01` is the example, where the monitor was wired on one side only.
- **Constants were not checked against limits.** I did not compare each hub clamp's constant with the matching limit in `CLAUDE.md` §3.
- **Row 17 is a bounded search.** I searched `firmware/hub_control`, `firmware/safety_mcu` and `firmware/common` for session-length names and read the runner's and parser's duration handling. A cap under another name, or in a file outside those directories, was not looked for.
- **Row 31's key custody is not traced.** I did not trace who holds the signing private key, whether the OTP key is per unit or a fleet key, or how the app's signing key is held (`OI-UI-KMP-07`).
- **Not covered:** the validator's non-PBM rules one by one, the hex-tile firmware (SW-04) beyond what rows 8 and 9 cite, the bootloader and OTA path, and the Swift and Windows signing paths.

## 6. What we need back

1. Corrections: a row that is wrong, a control that exists and was missed, a gap accepted as residual risk.
2. For each **App only** row, whether Quality and Safety treat the absence of a lower-level control as a gap to close before release or an accepted residual risk.
3. For rows resting on SW-02 alone (7, 13, 14, 18), whether a Class B control counts as independent of a Class B app.
4. Reviewer name, role and date.

An answer takes effect only when it is recorded in `NP-SW-001` §3.1 and logged in `docs/status/completed-decisions.md`. Nothing in the repository acts as if an answer has been given.
