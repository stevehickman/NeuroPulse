# Hub Control Program — Firmware Specification

**Project:** NeurOne

**Document:** NP-FW-HUB-001

**Revision:** 173

**Date:** 2027-01-02

**Status:** **DRAFT — pending approval** (`OI-FWHUB-06`). Issued as a design output under `21 CFR §820.30(d)`, which expects design outputs to be reviewed and approved before release; `Approved By` is blank, so this record does not claim a completed review (Rev 7 — it read RELEASED until then). **Written against the firmware that exists**, not ahead of it — see the banner below for what that means and what it does not.

**Effective Date:** 2026-09-23

**Author:** NeurOne Firmware Engineering

**Approved By:** — (pending design review; `FWHUB-DRC-01…12` in §10.3 are the review checklist)

**References:** [CLAUDE.md](../CLAUDE.md) §1 (product tiers), §3 (modality roster and its hard limits), §4.1 (processor stack), §4.2 (safety architecture), §4.6 (operating modes), §5 (UHDR/SHDR), §17 (firmware carries no locale key); [`NP-SW-001`](np_sw_001.md) Rev 5 §3.2 (SW-02 Class B rationale), §5.2 (SW-02 module inventory), §9.4 (SOUP); [`NP-HW-HUB-001`](np_hw_hub_001.md) Rev 4 §7.2–§7.2.2 (`PBM_CRANIAL_EN#`, per-cluster gates, `HUB-REQ-C05`); [`NP-FW-EMMC-001`](np_fw_emmc_001.docx) Rev 2 §4 (partitions), §9 (Config/Calibration), §12 (session data classification); [`NP-FW-EMMC-002`](np_fw_emmc_002.md) Rev 3 §C (UHDR key + mount), §F (Invisible Retinal Light Therapy (IRLT)); [`NP-FW-CVNS-001`](np_fw_cvns_001.md) Rev 1 §6 (cardiac interlock); [`NP-FW-NVRAM-001`](np_fw_nvram_001.md) Rev 2 §4 (power-loss atomicity), §9 (Class B argument); [`NP-SOUP-LFS-001`](np_soup_lfs_001.md) Rev 1 (LittleFS SOUP record + hazard analysis); [`NP-HEX-ZM-001`](np_hex_zm_001.md) Rev 3 §7 (`OI-HUB-SOCKET-01`); [`NP-HW-HEXTILE-001`](np_hw_hextile_001.md) §8.4 (D-8), §9.3 (`OI-HEXTILE-09`, the concurrent-power governor); [`NP-SES-PWR-001`](np_ses_pwr_001.md) (the protocol power audit, `OI-SESPWR-03`); [`NP-HW-HUB-001`](np_hw_hub_001.md) Rev 4 §9.2 (socket-indexed HAL signatures), §9.3 (`np_hub_cluster_read_frame`); [`NP-NPPS-REF-001`](np_npps_ref_001.md) (`.npps` grammar, the compiler's input); [`NP-MOD-ID-001`](np_mod_id_001.md) Rev 1; [`NP-PRIV-REM-001`](np_priv_rem_001.md) Rev 3 STEP-33 (adaptation events); [`NP-CONV-001`](np_conv_001.md) Rev 6 §4, §5, §6, §8; [`firmware/hub_control/`](../firmware/hub_control/); [`common/lib/hubCompiler.ts`](../common/lib/hubCompiler.ts)

**Related Issues:** #339 (`OI-DOC-01`), #69 (original implementation), #179, #298

**Gate:** G2-14 (SW-02 design outputs documented) — this document is the missing half of that gate.

**IEC 62304 Class:** **SW-02 Class B.** Argued in §9. The Class C item is the separate safety MCU program (`firmware/safety_mcu/`, `NP-SW-001` SW-01); nothing in this document is Class C and no change here may add a bit to a Class C wire format without SW-01 review.

**Supersedes:** None — new document. It does **not** supersede `NP-FW-REQ-001` (already SUPERSEDED) and does not absorb `NP-FW-CVNS-001`, `NP-FW-EMMC-001/002` or `NP-FW-NVRAM-001`, which remain the governing documents for what they specify.

**Parent Document:** `NP-SW-001`

---

> **Rev 161 (2026-12-09) — the firmware half of the protocol-key arrangement is built: each pairing entry holds its app's protocol key, the hub verifies against them, and the safety MCU keeps its own key list, enrolled only in a window its own physical-action input opens (§2.6, §7.3; `REQ-FWHUB-94` (g), (h), `REQ-FWHUB-76` (c), `REQ-FWHUB-18`, `REQ-FWHUB-108`, `REQ-FWHUB-109`; `OI-FWHUB-49`, narrowed; the user, 2026-12-09).** The pairing record is version 2 (780 B), and the admin's protocol key is separate from its factory-reset key. `NP_CFG_PROTO_PUB_KEY` and its HAL seam are retired. The session-signature frame carries the signer's key (134 bytes, not 102), and a new 40-byte command enrols, removes or clears a key in the MCU's list. The MCU reports its list in the heartbeat reply. In the simulator, a protocol from a paired app is granted with no test aid once the MCU has enrolled the app's key through its window. **Not yet on a device:** the action input has no pin, so the MCU takes no key; the pairing channel that would send the key is not built (`OI-SIMFW-71`); nor is the app's persistent key (`OI-UI-KMP-07`).
>
> **Rev 160 (2026-12-21) — on a boot below the rollback floor the hub runs no stimulation session (§5.2; `REQ-SW02-24` (g); `OI-PRIV-32` (NP-PRIV-ANALYSIS-004), the principal, 2026-12-20).** The bootloader's normal boot prefers a bank at or above the floor but never refuses one; when only an older bank boots, it says so in the hand-over block. The hub reads that once at bring-up, writes one SHDR fault record, and refuses every protocol with `NP_HUB_ERR_IMAGE_BELOW_FLOOR` (reason 58) until it restarts on a current image. An unreadable floor runs sessions as before (Q2.1 (a)). The same holds, with reason 59, on an image whose OTA trial failed, which the bootloader boots only when no other bank verifies (`REQ-SW02-24` (h), the principal, 2026-12-21).

> **Rev 156 (2026-12-20) — the profile-unlock command is specified and built (§4.9; `REQ-FWHUB-139`; `OI-PRIV-34` (NP-PRIV-ANALYSIS-004), `NP-FW-EMMC-002` §C.8).** A fourth blob kind on `PROTOCOL_UPLOAD`, magic `"NPHU"`, 104 bytes: the app names a person's profile by its opaque id and sends that person's credential after the phone's memory-hard stage; the hub checks the structure, that the blob came over the encrypted BLE link, the serial and the one-time challenge, refuses it while a session is loaded or running, finds the profile, and opens it with the profile store's unlock (the hub stage, the fused-key bind and the per-profile attempt limit, `REQ-EMMC2-05`). One profile is open at a time, for the link that opened it: a close, another open, or the link's end closes it, and an open whose link ended while the KDF ran is refused and leaves nothing open. The mailbox now records which link each blob came over. Four new statuses: `PROFILE_UNKNOWN` (54), `CREDENTIAL` (55), `LOCKOUT` (56), `PROFILE_DORMANT` (57). **Not built:** the salt the phone's stage needs reaches no app yet (§4.9.6), so no app can build a credential the hub accepts; nothing reads the open profile yet (the log backend, the guest list); the app's builder and screens.

> **Rev 154 (2026-12-15) — the confirmation that lets cervical VNS resume after a cardiac cutoff is to be accepted only from the app whose protocol key signed the running session, or from a physical action on the helmet (`REQ-FWHUB-138`, §2.5, §2.6; `OI-FWHUB-53`, the user, 2026-12-15).** Specified, not built: the app binding waits for the `OI-SIMFW-71` session and the per-app protocol keys (`OI-FWHUB-49`), and the helmet path for a control whose function is established (`OI-FWHUB-42`), which Regulatory confirms against `REQ-CVNS-09`'s "app confirmation" before it is built. Until one is built the hub keeps accepting `CVNS_REENABLE_CONFIRM` from any central on an encrypted link (the user's answer to Q2). The lockout and the repeat impedance check are unchanged. No code changed.
>
> **Rev 152 (2026-12-14) — each UHDR session is named by a random 128-bit ID, the cervical fault summary names its sessions by it, no session count is used twice, and a session that cannot be named is not run (`REQ-FWHUB-121`, `REQ-FWHUB-122`, `REQ-FWHUB-123`, `REQ-FWHUB-124`; §5.2, §5.3, §6.1, §6.5, §6.6, §10.1; `OI-PRIV-41` Q1 and points 9 and 10, the principal, 2026-11-23, 2026-12-11 and 2026-12-12).** The ID is drawn from the hub's TRNG seam when `np_runner_load()` admits the session's protocol, and names the session's UHDR file `/uhdr/sessions/<id>`, 32 lowercase hex digits. A session whose ID cannot be drawn (the draw fails, or its bytes are all one value) is refused with `NP_HUB_ERR_NO_SESSION_ID`, reason 53, and so is every later one until the hub restarts: a session is never run without the ID that names its record (`REQ-FWHUB-124`). The device session count still increments and is committed first, and it is SHDR's alone: no UHDR file or record carries it, so a disclosed UHDR session joins to nothing in SHDR. `CVNS_FAULT_STATUS` goes to version 3, whose records carry the ID (20 bytes each, 84 bytes for four), the hub's stored blob to version 2, and `NP_GATT_VALUE_MAX` to 84. The person's own session order is the app's (`NP-SW-001` `REQ-SW03-83`). A drawn ID whose file cannot be created still names the session, so a cervical fault in it is still recorded (`REQ-FWHUB-121` (f)). With the count no longer naming a file, no file name stepped it past a count already used: it is now saved to Config and to a copy beside the SHDR log, bring-up starts from the larger, and a save that fails is recorded in SHDR (`0x89`, `REQ-FWHUB-123`).

> **Rev 146 (2026-12-12) — every Ed25519 public key of small order is refused, not only the all-zero one (§2.6, §4.7.3, §4.7.4, §4.8.4; `REQ-FWHUB-76` (b), `REQ-FWHUB-94` (f), `REQ-FWHUB-96` (d), `REQ-FWHUB-102` (o)).** The vendored check, Monocypher 4.0.2's `crypto_ed25519_check`, is cofactored, so under a key of order dividing 8 the signature R = [1]B, S = 1 verifies for every message. The protocol verifier and the pairing table refused only the all-zero key, so the identity `01 00…00`, among thirteen other encodings, passed: an owner whose app registered one would have a helmet anyone could erase. Both now call `np_ed25519_pubkey_is_small_order()` (`np_crypto.h`), the list `np_ed25519_verify` uses for the safety MCU, which changed with it. No hub was exposed: nothing on any wire fills the admin entry yet (`OI-SIMFW-71`).

> **Rev 144 (2026-12-11) — the tES blocks name their two pad sites, and tDCS's order is its polarity (§4.6, §5.4; `REQ-FWHUB-133` to `REQ-FWHUB-137`; `OI-NPPS-CLAMP-01` (d), the principal, 2026-12-10).** The BES/tACS and tDCS blocks carried a three-pair code (F3-F4, P3-P4, Fz-Pz) and tDCS a polarity byte, so the compiler wrote every other montage as F3-F4, anode first. Each block now opens with two site codes from the `TES_SITES` list of the hardware profile for the descriptor's version (`hardware/profiles/hw-v<N>.json`, `NP_HW_V<N>_TES_SITE_*`): tDCS names its anode then its cathode (8 bytes, unchanged length), and BES/tACS grows from 7 to 8 bytes and is always written F3 and F4. Load refuses a code the version's list does not have and a command naming one site twice; the HAL seams take the two sites in place of a pair and a polarity, and the tDCS stop's ramp-down, which passed "anode at the pair's first site" whatever the command said, now keeps the command's own poles. The site list (the 19 scalp positions of the 10-20 system, T3 to T6 accepted as the older names of T7, T8, P7 and P8) and one driven tDCS pair are the principal's rulings of 2026-12-11 (`UC-395`); the hub has one tDCS channel, and delivering more pairs is `OI-NPPS-TES-01`. BES cannot choose its sites (`UC-396`, `OI-NPPS-TES-03`). No version bump: no descriptor has shipped (`REQ-FWHUB-10`). No safety MCU change.

> **Rev 141 (2026-12-11) — a notch value the wire does not name is refused, at load and at dispatch (`REQ-FWHUB-120`; §8, §8.2, §8.9, §13; `OI-FWHUB-52` (3)).** `np_cmd_limits_check()` refuses an 8-channel EEG command whose `notch` is above `NP_EEG_NOTCH_MAINS` (3), the highest of the four values `np_hub_config.h` names, and gains a case for the 21-channel cap, which refuses the same at load; that driver is a stub no command reaches. The EEG driver used to store any notch byte as authored. Nothing the shared core compiles is refused: it writes `NP_EEG_NOTCH_MAINS` on both blocks (`NP-NPPS-REF-001` `REQ-NPPS-48`). The measurement and the filter are still not built (`OI-FWHUB-52` (1), (2), (4) and (5) stay open), so no driver filters on any notch value.

> **Rev 140 (2026-12-10) — the new-token command is specified and built, and no hub accepts one yet (§4.8; `REQ-FWHUB-110`, `REQ-FWHUB-111`; `OI-PRIV-108`, from the user's ruling of 2026-12-09 on `OI-PRIV-104` Q3).** A third blob kind on `PROTOCOL_UPLOAD`, magic `"NPHT"`, 184 bytes: the warranty owner's app names the token the warranty registry refused and signs the blob with the admin pairing's Ed25519 key; the hub verifies it in the reset blob's order (structure, encrypted BLE only, the admin key and not the protocol key, the signature, the serial, the one-time challenge), checks that the named token is the one it holds and can read, draws a new token from the TRNG and writes `wtoken.rec`, the only record written. A write that fails puts the old record back and drops the RAM copy, so the hub never reports a token its store does not hold (§4.8.5 states what the store's two copies allow). The verdict is published after the write. One new status, `TOKEN_MISMATCH` (reason 52). The warranty token's module gains a lock, because a second task now reaches it. The builder and signer is `common/npps-core` `token_blob`, and its golden vectors are read by the hub's C tests. **Not built:** the `OI-SIMFW-71` channel that fills the admin pairing entry (so step 4 refuses every blob on a device, as it does every reset blob), and the app's offer when the registry refuses.

> **Rev 139 (2026-12-09) — §13: `OI-FWHUB-52` raised, the hub measures the mains for the EEG notch (`OI-NPPS-EEG-01`, closed; the principal, 2026-12-09).** The compiler now asks for the mains the helmet measures (`NP_EEG_NOTCH_MAINS`, new in `np_hub_config.h`) where it wrote 60 Hz. The driver stores it as it stores the other notch values and filters on none of them, so no behaviour changes until the measurement and the filter are built.
>
> **Rev 138 (2026-12-09) — the goggles have 24 drive channels, one per zone per lens per wavelength (`OI-FWHUB-35` (k); the principal, 2026-12-09).** Six zones × two lenses × 660 nm and 808–830 nm, about nine micro-LEDs a channel: the smallest grouping that realises every command the 12-bit mask and `wl_select` can express. It fills the accessory ports' row exactly, so `NP-FW-NVRAM-001`'s record does not change (`OI-NVRAM-31`). Still owed: the driver part, its output table, the micro-LEDs' drive current and the bit-to-channel map. A driver shortlist for EE is recorded in (k); every candidate must dim by current (`REQ-FWHUB-105` (a)). No code changes.
>
> **Rev 137 (2026-12-09) — evidence only: Brown et al. read in full for `OI-FWHUB-47`; no decision changes (`REQ-FWHUB-105` (a), §8.6).** The accepted manuscript of Brown, Foulsham, Lee and Wilkins (*Lighting Research & Technology* 52(3):371–376, online 2019, issue 2020, doi:10.1177/1477153519852391), which Rev 133 cited from its abstract, used the source most like a goggle LED: a 1 arc-minute LED at 10,000 cd/m² against a dark surround, switched at full depth and 50 % duty. Individual observers saw the phantom array up to 12.4 kHz, and the authors predict it visible up to about 18 kHz for a 58-degree saccade. Miller et al. 2023 (*Lighting Research & Technology* 55:5–35), a review read in full, states IEEE 1789-2015's no-observable-effect line two ways, neither the 0.0333 × f of the committee chair's talk, and calls the standard not strict enough above 400 Hz for the phantom array. Both strengthen current only; nothing in the firmware changes beyond the contract comment.
>
> **Rev 136 (2026-12-09) — the protocol-signing keys are decided: each paired app signs with its own key, and the safety MCU trusts a key only if it was added during a physical action the MCU senses itself (§7.3; `OI-FWHUB-48`, closed; the principal, 2026-12-09).** A session protocol is signed by the app that uploads it, with an Ed25519 key kept on that device, whose public half the helmet learns when the app is paired (§2.6). NeurOne signs no protocol and holds no protocol-signing key, and signing needs no network. The hub verifies against its paired apps' keys, replacing the undefined `NP_CFG_PROTO_PUB_KEY`. The safety MCU keeps its own list in its own flash and adds a key only during a physical action at the helmet that it senses on its own input, so a hub that misbehaves cannot add one at other times. OTP keeps room for a post-quantum root, and ML-DSA verification is measured on the STM32G071 before the OTP layout is fixed. Nothing is built: `OI-FWHUB-49` builds the arrangement, `OI-FWHUB-50` binds the MCU's check to the protocol actually run, and `OI-FWHUB-51` reserves the OTP room and measures ML-DSA. No code path changes.
>
> **Rev 135 (2026-12-09) — an `ACTIVE_USER` write is to be accepted only from a paired app inside a secure-channel session (`REQ-FWHUB-107`, §2.5, §2.6; `OI-PRIV-29` (NP-PRIV-ANALYSIS-004); the user, 2026-12-09).** Specified, not built: the `OI-SIMFW-71` session it binds to does not exist, so until stage 3 is built the write keeps link encryption only and any central that has encrypted the link can name a tag. The rule is written now so that the channel's build carries it.
>
> **Rev 134 (2026-12-09) — the hub refuses a tDCS pad area other than its hardware profile's (`REQ-FWHUB-106`; the principal, 2026-12-09; `OI-HWPROF-01` (1)).** The tDCS area travels in the signed descriptor, compiled by the shared core from the profile's `TES_PAD_AREA_CM2` (`NP-NPPS-REF-001` `REQ-NPPS-05`), and the hub used to enforce whatever figure the descriptor carried. A descriptor compiled against another copy of the profile than this firmware holds would then be enforced at its own figure: a larger area is a looser charge budget than the helmet's pad allows. At load, after the profile admission, `np_chan_decl_check_areas()` holds every tDCS command's area equal to the profile's for the descriptor's version, and refuses the whole protocol otherwise with a new status, `NP_HUB_ERR_HW_PROFILE_MISMATCH` (-51, reason 51; the apps' cause is `hw_profile_mismatch`, which tells the person to update the app and the helmet's software). No figure, wire byte or safety MCU change. §5.4.
>
> **Rev 133 (2026-12-09) — the goggles' HAL realises a duty as LED current only, never by switching; the switching floor is retired (`REQ-FWHUB-105` (a), §8.6; `OI-FWHUB-47`, closed; the principal, 2026-12-09).** Reading the sources `OI-FWHUB-47` owed changed the answer. The IEEE 1789-2015 committee chair's talk confirms both lines (0.08 × f for normal populations, 0.0333 × f for special populations, and 100 % flicker allowed from 1,250 Hz). But the phantom array, flicker made visible by eye movements, was seen with full-depth PWM at every rate tested up to 11 kHz, with group-mean thresholds of 4 to 10 kHz, and observers who saw it reported more visual discomfort (Kang et al. 2023, *Scientific Reports* 13:11576, doi:10.1038/s41598-023-38477-z; Brown et al. 2019, *Lighting Research & Technology* 52(3):371–376, doi:10.1177/1477153519852391; Roberts and Wilkins 2013, *Lighting Research & Technology* 45(1):124–132, doi:10.1177/1477153512436367). No rate has been shown invisible, so a duty is set as current. No evidence was found that kHz flicker provokes seizures: Binnie et al. 1979 saw no paroxysms from 100 Hz fluorescent flicker in 20 photosensitive patients. `NP_VISUAL_HAL_MIN_SWITCH_HZ` is removed. No code path changes: (a) binds a device HAL, which does not exist.
>
> **Rev 132 (2026-12-09) — `REQ-FWHUB-65` and §8 catch up with `OI-FWHUB-46` (Rev 128).** `REQ-FWHUB-65` points to `REQ-FWHUB-105` (a) for how retinal PBM's duty is realised, not to the closed `OI-FWHUB-45`. §8's table of driver limits gains the goggles' mode limit (`REQ-FWHUB-78` (m)). No requirement, figure or behaviour changes.
>
> **Rev 131 (2026-12-08) — the goggles' and the audio modes are named by what they do, not by number (`NP-CONV-001` §6.1; the user, 2026-12-08).** `REQ-FWHUB-65`, `-66` and `-78` (m), §4.6's audio note, §8.5 and §8.6 say "photic driving", "EMDR", "retinal PBM", "the combined photic and EMDR mode", "binaural" and "isochronic" where they said modes 0 to 4; the firmware compares against `NP_VISUAL_MODE_*` and `NP_AUDIO_MODE_*` (`np_hub_config.h`). `REQ-FWHUB-75` no longer lists "the photic half of combined" or "the EMDR half of a combined command": the combined mode is refused before any LED call (`REQ-FWHUB-78` (m), Rev 128) and the driver has no combined path. No behaviour, limit or wire value changes.

> **Rev 128 (2026-12-08) — the goggles accept visual modes 0, 1 and 2 only: mode 3 (combined photic and EMDR) and every higher mode are refused at load and at dispatch (`REQ-FWHUB-78` (m); `OI-FWHUB-46`, closed; the principal, 2026-12-08).** Mode 3 had no defined light: the hub sent it one LED call and one EMDR call and nothing said how they combined, so the MPE check could not judge what it would emit, and nothing authors it (the compiler writes only modes 0 to 2; the one time mode 3 ran, `irlt` had been compiled to it by mistake, `NP-NPPS-REF-001` Rev 51). A mode above 3 passed every check, and the driver stopped the LEDs, then marked the session active and requested the visual enable, so a protocol naming one ran dark with no error. Both are refused by `np_cmd_limits_check()` (`NP_VISUAL_MODE_MAX`), the predicate `np_runner_load()` runs over the whole descriptor and each driver runs first, with nothing lit and no enable requested; the driver's default branch now fails closed. The photic-zone test still counts mode 3, so the zone refusal does not rest on this one.
>
> **Rev 127 (2026-12-08) — the goggles' HAL switches at 3,000 Hz or more, not 1,250 (`REQ-FWHUB-105` (a), §8.6; `OI-FWHUB-47`; the principal, 2026-12-08).** A duty switched rather than set as LED current now switches at `NP_VISUAL_HAL_MIN_SWITCH_HZ` = 3,000 Hz or more: IEEE 1789-2015's no-observable-effect line (modulation % ≤ 0.0333 × f, so full-depth modulation from about 3,000 Hz), chosen over its low-risk line (0.08 × f, 1,250 Hz) because the goggles put the source at the eye of a wearer no photoparoxysmal detector watches (`OI-FWHUB-29`). Both lines are still read from secondary sources (`OI-FWHUB-47`). No code path changes: (a) binds a device HAL, which does not exist.
>
> **Rev 126 (2026-12-08) — the goggles' HAL contract: no flicker the hub cannot see, and an MPE check that judges the drive (`REQ-FWHUB-105`, §8.6; `OI-FWHUB-45`, closed; the principal, 2026-12-08).** A duty is realised as LED current, or as switching at 1,250 Hz or more synchronised to the drive, never as switching below it (IEEE 1789-2015's low-risk boundary, from secondary sources, `OI-FWHUB-47`). `np_mod_visual_hal_emdr_set()` now carries each flash's zones, wavelength and duty, and its cadence is one full left-right cycle. `np_mod_visual_control()` builds the whole drive once, `np_mod_visual_hal_mpe_check()` judges it before any LED call, and the LED calls are given that drive and nothing else: the check took no argument and ran before the drive existed. Mode 3's combination of photic drive and alternation stays undefined and gets its own item (`OI-FWHUB-46`). New items: `OI-FWHUB-46`, `OI-FWHUB-47`.
>
> **Rev 125 (2026-12-08) — the fixed electrode areas the hub declares to the safety MCU are the hardware profile's, generated from `hardware/profiles` (§5.4; `REQ-FWHUB-104`; `OI-HWPROF-01` (1)).** The BES/tACS pad, auricular clip, cervical collar and HD-tDCS electrode areas were hand-written in `np_hub_config.h` and agreed with the figures the apps compile against by inspection only. They are now read from `firmware/common/include/np_hw_profiles.h`, which `scripts/sync-constants.ts` writes from `hardware/profiles/hw-v<N>.json` (the file the apps and the shared core use), for the version the descriptor was compiled for. A helmet whose version has no hardware profile is refused at load with `NP_HUB_ERR_NO_LAYOUT`, the status for a version the firmware does not know, beside the layout admission; a descriptor that reached the scan without one declares the smallest area the field carries, never 0. The HD-tDCS module's `NP_HD_ELECTRODE_AREA_CM2` is version 1's figure from the same header. No figure changes (version 1: 25 cm², 0.5 cm², 2 cm², 96 milli-cm²) and no wire or safety MCU change.
>
> **Rev 124 (2026-12-07) — the photic refusal zone ends at 65 Hz, not 60 (`OI-FWHUB-40`, closed; the principal, 2026-12-07).** `REQ-FWHUB-65` and `-66` now refuse photic driving, visual modes 0 and 3, at every whole hertz from 1 to 65 until the Oz detector is built and validated, so only continuous light (0 Hz) and 66 to 100 Hz remain drivable photically. EMDR's alternation, counted across the field (`REQ-FWHUB-65` (b), Rev 123), is checked against the same edges, so it is now refused to a flash rate of 65 Hz; every cadence of 0.5 Hz or more was already refused, so no EMDR protocol changes. Of 170 photosensitive patients, 49 % responded at 50 Hz, 15 % at 60 Hz and 4 % at 65 Hz, the highest rate tested (Harding and Jeavons, *Photosensitive Epilepsy*, 1994, as replotted in Fig. 3 of Jordan and Vanderheiden, *ACM TACCESS* 2024;17(3), PMC11872230, read in full 2026-12-07; the book is not read), the same data that sets the lower edge at 1 Hz on 2 %; ISO 9241-391 allows flashing only above 65 per second, as Jordan and Vanderheiden report it (the standard is not read); and the 2005 Epilepsy Foundation review's abstract gives 1–65 Hz (Fisher et al., *Epilepsia* 2005;46:1426-41, whose full text is still not read). 60 Hz is where the European laboratory method stops testing, a limit of the test and not of the response. The data stops at 65 Hz with 4 % still responding, so 65 Hz is the end of the evidence, not a measured safe rate. No predefined protocol drives the goggles photically, so nothing that ships changes. The edge is `VISUAL_HIGH_RISK_MAX_HZ` in `common/npps/constants.json`, generated into the firmware.
>
> **Rev 123 (2026-12-08) — EMDR's left-right alternation is refused in the photic zone, counted across the field (`REQ-FWHUB-65` (b), `REQ-FWHUB-66`; the principal, `OI-FWHUB-41`, closed).** Until the Oz detector is built and validated, the goggles refuse an EMDR alternation (modes 1 and 3) whose flash rate across the whole field is from 1 to 60 Hz, at upload and at the drive, with `NP_HUB_ERR_PHOTIC_ZONE`. The cadence byte is tenths of a hertz, one full left-right cycle per period; each lens flashes once a cycle, and each eye's flash reaches both hemispheres, so the field sees two flashes a cycle and a cadence of 0.5 Hz or more is refused. The shipped `10-ptsd-emdr-support` (1 Hz) is refused whole and is left as authored (the principal, over removing its visual block or lowering its cadence). The field `emdr_rate_mhz` is renamed `emdr_cadence_dhz`: it never carried millihertz. Retinal PBM is unchanged; how the HAL dims it, and each EMDR flash, is `OI-FWHUB-45`.
>
> **Rev 117 (2026-12-04) — the hub refuses an IRLT command while IRLT is compiled out (`REQ-FWHUB-22` (b), (c); the user, 2026-12-04).** The shared core already refuses to compile an IRLT block (`NP-NPPS-REF-001` `REQ-NPPS-35`), so no descriptor it signs asks for IRLT. The hub used to ignore the `irlt_enable` byte while `NP_IRLT_REGULATORY_CLEARED` is 0 and run the command's other mode; a descriptor that sets it, from any other source, is now refused whole at upload and again at dispatch, with a status of its own, `NP_HUB_ERR_IRLT_NOT_CLEARED` (-50, reason 50; the apps' cause is `irlt_not_cleared`). §8.6.
>
> **Rev 115 (2026-12-01) — the physical pairing reset is built, with no toggle bound (§2.6; `REQ-FWHUB-103`; `OI-SIMFW-71`, ruling Q8).** Holding the control hub's rear toggle for 10 s clears the pairing table and nothing else: the user chose a pairing-only reset on a ~10 s hold on 2026-12-01. It is armed only after a released reading since boot, clears once per press, and a refused clear leaves the table untrusted. `task_protocol_rx` samples the toggle every 100 ms between mailbox takes, so the table keeps its one task. The toggle's pin is not named, so the hub binds a toggle that never has a reading and nothing triggers the reset on a device. The 10 s and the 100 ms are choices (`UC-245`, `UC-246`).
> **Rev 109 (2026-11-29) — the factory-reset command is built, and no hub accepts a reset yet (§4.7; `REQ-FWHUB-102`, `REQ-FWHUB-101`; `OI-PRIV-27` (NP-PRIV-ANALYSIS-004), GitHub #955).** `task_protocol_rx` sends a blob with the reset magic (`"NPHR"`) to its own verifier, which runs §4.7.4's steps 1 to 10 in order and, on acceptance, publishes the verdict and calls `np_factory_reset_execute()`. The mailbox now records the transport that delivered each blob (`np_transport_feed()` takes a source); a reset over anything but the encrypted BLE link is refused. Four new statuses: `TRANSPORT_REFUSED` (46), `UNKNOWN_SIGNER` (47), `PROFILE_SET` (48), `EXPORT_UNCONFIRMED` (49). The export receipts are cleared at disconnect. The blob is built and signed once in the shared Rust core (`reset_blob`), and its golden vectors are read by the hub's C tests. **Not built:** the `OI-SIMFW-71` channel that fills the admin pairing entry (so step 4 refuses every blob on a device), and the owner's list, export and confirm screens and the export's wire command.
> **Rev 108 (2026-11-29) — the general-SHDR content gate (`REQ-FWHUB-98`, §6.11.1; `NP-FW-NVRAM-001` `OI-NVRAM-28` (1), D-42).** The hub now has the decision that keeps a field above the warranty owner's agreed content level out of an SHDR record: never-class fields are refused, baseline fields pass under general consent, and the extended content (`throttle_count`, the per-channel totals, the temperature bands, `NP-MOD-ID-001` §7.2's fields) passes only inside the characterisation window, marked as the window's, until a content set the owner agreed to names it. It is a pure function with no RAM. Nothing calls it yet, because the hub builds no fleet record (§2.5); the stored record of the owner's level and the source of the window state are not built.

> **Rev 107 (2026-11-29) — the one-time upload challenge is built (`REQ-FWHUB-97`, §4.2, §4.4, §4.5, §2.5; `OI-PRIV-31` (NP-PRIV-ANALYSIS-004), GitHub #959).** The hub publishes `UPLOAD_CHALLENGE` (0x0024, read, encrypted link only): each read draws 16 bytes from the TRNG and replaces any earlier challenge. The descriptor header gains the challenge as its last 16 bytes (107 → 123 bytes) and `NP_HUB_PROTO_VERSION` goes 3 → 4. Taking any blob from the transport mailbox consumes the challenge, whatever follows, and `np_protocol_verify_and_parse()` refuses a descriptor that does not carry the challenge consumed with it, or when none was outstanding, with `NP_HUB_ERR_CHALLENGE` (-45, reason 45), after the signature and the serial. A disconnect and a reboot discard it; a TRNG failure issues none. The compiler takes the challenge as an input and the Compose app reads it on the link right before it compiles and signs each upload. A USB-C CDC upload cannot read one and is refused: a known gap (§2.5). The principal's 2026-11-23 sequencing (wait for `OI-SIMFW-62`, one wire version) is overridden by the principal's instruction of 2026-11-29 to build it now; payload encryption will be a later version bump.
>
> **Rev 106 (2026-11-30) — one copy of a protocol, not two, and one Config envelope buffer, not three (§2.3, §6.10).** `task_protocol_rx` verifies the blob in the transport's mailbox under a lease (`np_transport_take()` / `np_transport_release()`) instead of copying it into `g_proto_buf`, which is removed; the mailbox stays occupied until the verdict, so the single-slot rule holds, and the release zeroes the blob (`REQ-FWHUB-84` (a)). `np_cfg_store.c` reads each replica in turn into one envelope buffer and builds the write in it, instead of two read buffers and a write envelope. Together 30,784 B of the STAGING region (arm-none-eabi-gcc 13.2, Release): 336,436 → 305,652 B, 74.67 % → 67.84 % of the 440 KiB reservation.

> **Rev 105 (2026-11-29) — the hub tells the app that a helmet's characterisation window has ended (`REQ-FWHUB-99`, §2.5; `NP-FW-NVRAM-001` `OI-NVRAM-26`).** A new characteristic, `CHAR_WINDOW` (0x0023), READ, 3 bytes, on an encrypted link only: the hub's programme id (little-endian `uint16`) and one byte, ended or not ended. Ended only for a helmet whose intact enrolment record was granted in that programme and whose record budget is spent or whose programme is built out (`np_accel_char_window_ended()`, beside the record CRC in the new `firmware/shdr/src/np_accel_char_window.c`); every doubt, an unreadable record included, reads not ended. It carries nothing of a user and is read afresh each time (no RAM, nothing written). The apps read it at every link and end the warranty owner's enrolment for that helmet once (`CharacterisationWindowWiring`), which makes prompt 1 due (`REQ-SHDR-12` (a)). The session descriptor wire format (§4) is unchanged.

> **Rev 104 — the working-environment record is built, with its release gate shut (`REQ-FWHUB-100`; `NP-FW-NVRAM-001` §8.5.1, `OI-NVRAM-24` (e), (f)).** `np_work_env.c` counts every powered second into one of 31 bands of working temperature (5 °F, −5 to 140 °F, two saturating end bands) or a no-reading count, reads the sensor through an interface (no part is selected, so the hub binds one that never has a reading), and writes one 132 B replicated Config record hourly and after a session end. Until the worn and not-worn demonstration passes and `OI-NVRAM-24` (f) is decided, a compile-time gate keeps the counts in RAM: nothing is read from or written to Config and nothing is reported.

> **Rev 100 (2026-11-29) — the pairing table of the `OI-SIMFW-71` secure channel is built, and the channel is not (§2.6; `REQ-FWHUB-94`, `REQ-FWHUB-95`, `REQ-FWHUB-96`).** The hub keeps up to eight paired apps, each with a role and its X25519 key, and the one admin (the warranty owner) with its Ed25519 signing key, in one replicated Config record (`NP_CFG_FILE_PAIRING`). At most one admin; re-pairing replaces an entry and, for the admin, its key; the admin removes any entry and a user only itself; a physical reset clears all; a full table refuses a new app. An unreadable or refused record, or a refused write, leaves no entry trusted. The reset verifier's lookup (`np_pairing_is_admin_signing_key()`) is built; the verifier, the pairing and the handshake are not, and no wire path adds an entry, so on a device the table is empty. A factory reset clears it with no new step: it lives in Config, which R-7 zeroes.

> **Rev 98 (2026-11-29) — the photic refusal zone starts at 1 Hz, not 3 (`OI-FWHUB-38` part 2; the principal, 2026-11-29).** `REQ-FWHUB-65` and `-66` now refuse photic driving, visual modes 0 and 3, at every whole hertz from 1 to 60 until the Oz detector is built and validated. Because the descriptor carries whole hertz, only continuous light (0 Hz) and 61 to 100 Hz remain drivable photically; EMDR and retinal PBM are unchanged, and no predefined protocol drives the goggles photically (Rev 97). The 3 Hz edge was the broadcast rule of 3 flashes per second, which was set for screen content covering part of the field, as an acceptably small risk and not a safe level; the data has no break there: about 2 % of photosensitive patients respond at 1 Hz, 2 % at 2 Hz and 3 % at 3 Hz (Harding and Jeavons 1994, as replotted by Jordan and Vanderheiden, *ACM TACCESS* 2024;17(3), PMC11872230), and 4 of 48 untreated patients responded at 2 Hz, the lowest frequency tested (Kasteleijn-Nolst Trenité et al., *Drugs Real World Outcomes* 2025;12:503-20, PMC12381318). Chosen over 2 Hz, because the data does not separate 1 Hz from 2 Hz, and over keeping 3 Hz. The edge is `VISUAL_HIGH_RISK_MIN_HZ` in `common/npps/constants.json`, generated into the firmware (part 3).

> **Rev 97 (2026-11-26) — the four predefined protocols inside the photic zone no longer drive the goggles (the principal, 2026-11-26, `OI-NPPS-LIMITS-01`).** Rev 92 said those protocols "lose their visual block"; in fact `np_runner_load()` refuses the **whole** protocol at upload (`REQ-FWHUB-66`), so `01-gamma-focus`, `13-focus-prime`, `14-gamma-theta-coupled` and `15-full-t1-immersive`, and the composites `composite-01-full-rct` and `composite-03-calm-to-focus` that layer the first two, ran nothing at all. Their visual blocks are removed (not retuned outside the zone: no evidence supports the stimulus at another rate), each description says so, and the rest of each protocol runs. `NP-NPPS-REF-001` `REQ-NPPS-18` now holds the library to the zone. No firmware, limit or wire format changes.
>
> **Rev 96 (2026-11-26) — emitter use per drive channel is built, and dose is off Config (`REQ-FWHUB-93` (j), §6.11; `NP-FW-NVRAM-001` `OI-NVRAM-23`, D-40, D-41).** Each module now keeps, per emitter drive channel, a running on-time and a count of the sessions in which the channel was driven. A tile counts the dose ticks in which each wavelength was lit (`np_mod_pbm_socket_lit_channels()`, `np_pst_channel_usage()`). The intranasal probe's driver reports which of its four channels it lit (`np_mod_intranasal_lit_channels()`). The 1170 nm unit has one channel. The goggles count none until `OI-FWHUB-35` says what their zone bits drive. To give these room, Map 3 is two records, one per key kind: the tiles' (`NP_CFG_FILE_MODULE_USAGE`, 12,288 B, 128 rows of 83 B) and a new one for the accessory ports (`NP_CFG_FILE_MODULE_PORTS`, 4,849 B, 19 rows of 91 B). A record that cannot be read blocks only its own table. `dose_accum` and `np_mu_dose_mJ_cm2()` are removed: Config may hold nothing of UHDR class, and the person's dose per wavelength is built by the app from their own UHDR session files. The fleet upload is still not built.

> **Rev 92 (2026-11-25) — the photic refusal zone is 3 to 60 Hz, not 3 to 30 (`OI-FWHUB-37`, closed; the principal, 2026-11-25).** The goggles now refuse the 40 Hz gamma protocols until the Oz detector is built and validated. The 30 Hz edge had no source (`UC-121`); the European photic-stimulation method tests photosensitivity up to 60 Hz (Kasteleijn-Nolst Trenité et al., *Epilepsia* 2012;53:16-24, already cited for `REQ-FWHUB-67`), and an Epilepsy Foundation review reports about 49 % of photosensitive patients responding at 50 Hz and 15 % at 60 Hz (Fisher et al., *Epilepsia* 2005;46:1426-41). HOPE Phase 3 adds a weak signal (seizures 0.9 % on the device vs 0.3 % on sham). `REQ-FWHUB-65` and `-66` carry the new edge; the three predefined protocols that drive the goggles at 40 Hz (`01-gamma-focus`, `14-gamma-theta-coupled`, `15-full-t1-immersive`) now lose their visual block, as `13-focus-prime` already did at 20 Hz, and are a clinical decision, not edited here. The citations are checked by `OI-FWHUB-38` (closed 2026-11-30).
>
> **Rev 90 (2026-11-26) — the warranty owner's reset key is ruled (§4.7.3; `OI-PRIV-27` (NP-PRIV-ANALYSIS-004), GitHub #955; brief §13, the principal, 2026-11-26).** The warranty owner is the `OI-SIMFW-71` Q8 admin pairing (Q10), and that pairing carries an Ed25519 signing key, sent inside the SPAKE2-authenticated channel at pairing and stored in the admin's table entry (Q9 A). §4.7.4 step 4 checks `signer_key` against that entry. Nothing is built: the pairing table belongs to the `OI-SIMFW-71` secure channel.
>
> **Rev 89 (2026-11-25) — the per-module running totals are Map 3, with the rest of its row (`REQ-FWHUB-93` (f) to (i), §6.11; `NP-FW-NVRAM-001` `OI-NVRAM-20`).** Each row gains mate cycles, a tile's metered dose (`dose_accum`, mJ/cm² summed over its wavelengths), its throttle count, `fault_flags` and `detail_lost`, as running totals or sticky bits. An accessory whose port gets a new occupant while the hub runs counts one mate (the boot scan counts none); the tiles' mates wait for the inventory poll (`OI-HEXMAP-02`). The record keeps one length, 12,288 B, so a later firmware's longer row is still read and this firmware's rewrite carries its newer fields through. The snapshot reports an unreadable table as unknown. The retired per-session journal codec (`np_map3_record`) is removed. Who sees which field is `NP-FW-NVRAM-001` §8.5: dose and throttle reach the fleet only under `NP-MOD-ID-001` §7's opt-in, `fault_flags` bit 0 never leaves the app, and the hub side of the upload is still not built.
>
> **Rev 88 (2026-11-25) — the factory-reset command's wire format is specified, not built (new §4.7; `OI-PRIV-27` (NP-PRIV-ANALYSIS-004), GitHub #955).** A reset blob is a second blob kind on the protocol upload path (0x0008), with its own magic (`"NPHR"`), the device serial, the one-time upload challenge decided under `OI-PRIV-31` (reused, not a second nonce), the warranty owner's signing key and one signed entry per profile on the helmet, each marked exported (with the export's SHA-256) or destroy. §4.7.4 fixes the verification order before any dispatch and the refusals: not BLE, unknown signer, bad signature, wrong serial, stale or replayed challenge, session active, a profile list that is no longer the helmet's, an export the hub did not send. §4.7.5 hands off to the list, export and wipe flow of `NP-FW-EMMC-002` §B.2 and §B.3. The owner's key depends on `OI-SIMFW-71` Q8 and is put to the principal (brief §13); the command is built with or after per-person profiles (`NP-FW-EMMC-002` §C.8). No code, no requirement row and no test changes.
>
> **Rev 64 (2026-11-21) — no protocol, session record or biosignal stays in hub RAM once it is no longer needed (`REQ-FWHUB-84`, new §6.10; `OI-PRIV-39` (NP-PRIV-ANALYSIS-004), GitHub #967).** The transport zeroes its reassembly buffer when the consumer takes a blob, when a blob is dropped and when a partial frame is abandoned. At every session end the runner zeroes the parsed protocol and the session records (keeping only what `SESSION_PROGRESS` reports after a session), the logger zeroes its UHDR record buffer, the adaptation ring and the backend's UHDR staging block, and the photoparoxysmal detector's per-channel signal state is zeroed with its latch kept. The HRV and sLORETA libraries zero their FFT scratch and session signals at their own session end. Every clear goes through a volatile `memset` pointer so the compiler cannot remove it. **Not built:** a pass at `np_uhdr_key_background()`, which nothing in the hub firmware calls (§6.10).
>
> **Rev 58 (2026-11-11) — the hub's drivers refuse a value outside a limit; none clamps one (`REQ-FWHUB-78`; the principal, 2026-11-11: no silent clamping anywhere).** Five clamps are now refusals with `NP_HUB_ERR_INVALID_ARG`, at the same numeric limits: BES/tACS amplitude above 1 mA, tDCS current above 2 mA, a tDCS ramp shorter than 30 s (it was lengthened), auricular VNS amplitude above 40 mA, and PBM and intranasal duty above `0x32`. Each refusal is made before anything is driven, enabled or published to the safety MCU, and `np_runner_load()` makes the same check for the whole protocol at upload, with a status of its own (`NP_HUB_ERR_OUTSIDE_LIMIT`, reason 40; the principal, 2026-11-11). **The 25 % duty refusal is interim** and goes with `NP-HW-HEXTILE-001` `OI-HEXTILE-31`. No limit value changes, the descriptor format does not change, and the safety MCU is untouched. §8 (new opening rule), §8.1, §8.3, §8.3.1, §8.4, §8.7, §10.1, §13 (`OI-FWHUB-30`, new `OI-FWHUB-35`). **Also in this revision:** audio and cervical VNS join the load-time check; BES/tACS is refused outside 0.5–40 Hz and clinical tACS below 0.5 Hz, so the phase declared to the safety MCU is never the clamped one; an EEG gain code above 6 is refused; and the T2 stubs' "firmware cap" comments now say refuse (`REQ-FWHUB-78` (h) to (j); §8.2, §8.9). **And, on the principal's answers of 2026-11-11:** the load-time refusal has a status of its own, `NP_HUB_ERR_OUTSIDE_LIMIT` (reason 40); a cervical VNS block runs for the length the protocol authored and the hardcoded 60–120 s session bounds are retired (part (k), §8.8); a reserved bit in the goggles' zone mask is refused (part (l), §8.6). **And:** the two cervical block checks are structural, each with a status and message of its own (reasons 41 and 42); and the 2 s clamp on the declared phase is removed from the hub and from the safety MCU, replaced there by compile-time assertions (a Class C change whose change control is owed, `OI-FWHUB-35` (d)).
>
> **Part 12 of the change in Rev 31 (2026-11-03) — the PBM library's address validator is installed: `np_hub_pbm_cal_bridge_install()` is called at bring-up (`REQ-FWHUB-64` part (a), `OI-FWHUB-27`; the Principal).** `np_hub_control_app_main()` calls it straight after `np_layout_bind()` (§2.1 row 1b), which is where `np_pbm_cal_bridge.h` said it belongs (after the module map is bound, before any session) and was not called before only because the module map had no production call site. **What it installs is three things, not one:** the address validator (`np_pbm_session_desc_expand()` now refuses an address past the helmet's layout, `NP_PBM_ERR_INVALID_ADDRESS`, before counting it), the socket-to-UID resolver and the calibration provider. **The last two change nothing today:** the inventory poll that would fill the UID and calibration records still has no caller, so both answer "none" and the library keeps its firmware defaults, as before. **It needs no second install:** the bridge reads the module map each time it is asked, so a rebind to the reported version (Rev 31) is followed, and a report that unbinds the map makes it refuse every address (fail closed). The bring-up gate holds two new orderings (`np_layout_bind` before the install, the install before `np_mod_reg_scan`), and was shown to reject the install placed before the bind. **Verified:** `np_pbm_cal_bridge_tests` runs the sequence: the library accepts the first and last address of the bound layout, refuses the first one past it, refuses everything after a report naming a version with no layout, and accepts again after a report naming version 1, with one install throughout. The hub's own socket path is unaffected: it is covered by the load check and the placement check, and does not use the library's session path. **Not changed:** the library session path itself (`np_pbm_session_start`) is still reached only from `np_pbm_t2_combined.c`, which the hub does not yet call. Class B; no Class C file touched.
>
> **Part 11 of the change in Rev 31 (2026-11-03) — the apps have a message for `NP_HUB_ERR_NO_LAYOUT` (reason 29) (`OI-FWHUB-27`; the Principal).** The shared core now names reason 29's cause `no_layout` (it was `other`, a failed upload), and each app says so: the Compose app (`HelmetRefusalCause.NO_LAYOUT`, `SessionTab.kt`), the Apple app (`HelmetRefusalCause.noLayout`, `ProtocolUploadFlow.refusalMessage`) and the Windows core wrapper (`HelmetCause`, which only names the cause). The text is `PROTOCOL_MENU_REFUSED_NO_LAYOUT`: *"The helmet's software does not recognise this version of the helmet, so it will not run any session. Update the helmet's software, then send the protocol again. Nothing will run."* It tells the person what is true and the one thing they can do, and it does not say their protocol is for another helmet, which is what the hardware-version message would have said. **English only:** the key is in all eleven locale files as the repository's workflow requires, the other ten holding the English until translators supply them (`bun scripts/translations.ts fill`, stale-tracked, `docs/reference/localization.md` §17.7). **Verified:** the shared core's library tests (the cause table and the refusal-kind table) and the locale gates (`check-locale-strings`, `sync-locales --verify-untracked`) pass, and the generated Android resources carry the key. **Not verified here, stated plainly:** the Kotlin, Swift and C# changes were not compiled or run, because Gradle cannot resolve its dependencies offline in this environment and there is no Swift or .NET toolchain; they are one enum case, one map or switch entry and one test row each, and I found no other exhaustive `when` or `switch` over the cause, but their first compile is in CI. Class B firmware untouched.
>
> **Part 10 of the change in Rev 31 (2026-11-03) — the socket layout follows the safety MCU's first report (`REQ-FWHUB-64` part (a), `OI-FWHUB-27`; the Principal).** Bring-up binds the `SWR-HV-07` default (version 1), because no report can arrive before the scheduler runs; `np_layout_follow_report(version, report_received, &rebound)` makes the binding follow the report. `task_module_detect` calls it at the top of every pass, **under the same lease hold as a probe**, so no session is loaded or running while the module map is re-initialised: with no report nothing changes; with a report naming the bound version nothing changes and the module map is not touched; otherwise it rebinds to the reported version. A version with no layout rebinds to nothing, and **a failed bind now also unbinds the module map** (`np_module_map_unbind()`), so the old version's geometry cannot go on answering: no address is valid, and every placement check and poll fails closed. `np_layout_admit()` still compares the bound row with the reported version, so a session is refused in the window before the detect pass runs (at most `NP_DETECT_ACCESSORY_POLL_MS`, 500 ms), which fails closed. **Verified:** `np_socket_layouts_tests` for the no-report, same-version, no-layout and recovery cases and the discarded inventory; and, because only version 1 exists, a **temporary version 2 (78 valid addresses in a table of 79, a hole in it)** was generated, registered, and run through the same test, whose loop over every pair of layouts passed in both directions before the temporary file and its registration were removed. The simulator has a `report <version>` command that runs the same firmware path and found a defect in its own harness (a NULL layout in an error message), fixed. **What a rebind costs:** the module map's inventory is discarded and must be polled again; no production code polls inventory yet (`np_hexmap_inventory` has no caller), so nothing is lost today, and the poll, when it exists, must re-run after a rebind. **Still open:** the app message for reason 29, the runtime power and heat limits, and the items listed in `OI-FWHUB-27`. Class B; no Class C file touched.
>
> **Part 9 of the change in Rev 31 (2026-11-03) — `NP-IFU-001` `IFU-02` is corrected to 34 hours (`OI-FWHUB-13`).** The Rev 31 banner said `IFU-02` still read "about 49 hours" and was not edited; the Principal instructed the correction, made in `NP-IFU-001` Rev 10. `OI-FWHUB-13` now records the IFU as carrying the corrected figure and still held. Nothing else changes.
>
> **Part 8 of the change in Rev 31 (2026-11-02) — §6.6's recording limit is corrected: about 34 hours, not 49 (`OI-FWHUB-13`).** The 49 hours assumed that EEG, at 12,000 B/s, is the only large UHDR stream. It is not once sockets are lit: `np_pst_log_telemetry()` writes one 40-byte UHDR record for every tracked socket each second (`NP_RUNNER_TELEM_INTERVAL_MS`), and Rev 31 removed the 32-socket bound, so a session can track every address. With EEG recording the per-session file cap is reached in about **49.7 h with no socket tracked, 39.2 h with all 80 sockets of the version 1 lattice, and 34.8 h with all 128 addresses** (`2,147,483,647 / (12,000 + 40 × N)`). §6.6 now states the worst case, **about 34 hours**, so that no helmet version is over-promised, with the arithmetic beside it; the proposed IFU text says 34. **What this does not touch:** the 49 h EEG-rate figures in `np_log_backend.h` and `NP-SOUP-LFS-001` §13 state the EEG rate alone and remain true. **For the document owners:** `NP-IFU-001` **IFU-02** carries "about 49 hours" and now over-promises; it is a labelling document with its own review and was not edited here. §6.6 and `OI-FWHUB-13` still say no IFU exists, which `NP-IFU-001` contradicts; `OI-FWHUB-13` records it. **Not checked:** T2's 21-channel qEEG, which would be a larger EEG rate (31,500 B/s at 500 Hz and 3 B); whether the firmware records it, and what limit follows, was not determined.
>
> **Part 7 of the change in Rev 31 (2026-11-02) — the 32-socket bound is removed: capacity is the 7-bit address domain, 128 (`REQ-FWHUB-64` part (d), `OI-FWHUB-27`, register row `UC-119` retired).** `NP_PBM_SESSION_MAX_ACTIVE_SOCKETS` is now `NP_PBM_SOCKET_DOMAIN` and `NP_PST_MAX_TRACKED` is `NP_HEXMAP_MAX_SOCKETS`: one entry for every address the descriptor can name, the width of the addressing scheme (`NP_HEXMAP_SOCKET_BITS` = 7) and not an estimate of how many sockets a session usually lights. Compile-time assertions tie the two and require the pool to cover every address. A session or command is no longer refused for want of capacity; `np_pbm_session_desc_expand()` still takes a capacity argument and still refuses a descriptor that exceeds it, fail closed, rather than truncating. **Found by measuring, before changing anything:** (1) no stored format depended on the 32: `np_pbm_shdr_summary_t` is "built and never written" and `np_pbm_session_record_t` is not serialized, and the hub's UHDR socket records are written one per socket, so the question about record formats raised at Rev 31 does not arise. (2) RAM is not a reason for a small bound: at 128 the telemetry pool is 15.9 KB, `np_pbm_session_ctx_t` 20.3 KB (5.3 KB at 32) and `np_pbm_session_record_t` 2.1 KB. **Verified:** the real dispatch path drives all 80 sockets of the version 1 lattice in one command in the simulator and refuses an address past it as not present; `np_pbm_socket_telem_tests` tracks all 128 addresses and refuses 128; `np_pbm_session_desc_tests` starts a session naming all 128. **Consequences this surfaced, not yet dealt with:** (a) `§6.6`'s "about 49 hours" per session assumes EEG at 12,000 B/s dominates; each lit socket adds one 40-byte UHDR record per second, so with all 80 sockets lit the rate is about 15,200 B/s and the per-session file cap is reached in about 39 hours (about 35 with 128), and **the proposed IFU text would over-promise** (`OI-FWHUB-13`). (b) `NP-SES-1064-001` §6.7 and `NP-FW-PBM1064-001` still state "32" entries; their owners should correct them. (c) The dose tick reads every driven socket each period; its cost at 80 or 128 sockets was **not measured** (it is hardware-dependent: the cluster-controller reads). Class B; no Class C file touched.
>
> **Part 6 of the change in Rev 31 (2026-11-02) — the address validity check is built, and "no layout for this helmet's version" has a status of its own, `NP_HUB_ERR_NO_LAYOUT` (-29) (`REQ-FWHUB-64` part (a), `OI-FWHUB-27`; the Principal).** **Validity.** One definition of a valid address, `np_module_map_address_valid()` (the bound geometry: true only for an index inside it whose entry is wired). Three readers answer from it: the dispatcher's placement check as before; `np_layout_check_protocol_addresses()`, which `np_runner_load()` calls after the layout admission and which refuses a protocol naming any socket address the helmet lacks, whole, with `NP_HUB_ERR_INVALID_ARG`; and the PBM library's address validator (`np_pbm_session_set_address_validator()`, installed by `np_hub_pbm_cal_bridge_install()`), under which `np_pbm_session_desc_expand()` returns the new `NP_PBM_ERR_INVALID_ADDRESS` (-17) **before counting the bit**, so an address that is not a socket neither uses capacity nor is reported as a capacity refusal. `np_protocol_socket_count()` is documented as a count of set bits, which nothing in production uses to count capacity. **The status.** The Principal ruled that a helmet whose version has no bound layout is refused with a status of its own. `NP_HUB_ERR_NO_LAYOUT` is not the protocol-mismatch status (that says the protocol is for another helmet) and not "retry". `np_layout_admit()` returns it. On the wire it is reason 29 in the upload-check frame (`|status|`), and the shared core reads 29 as a failed upload (no refusal kind, not "not ready"): **the apps have no message of their own for it yet, and one needs the eleven locales** (`OI-FWHUB-27`). **One honest limit:** `np_hub_pbm_cal_bridge_install()` has no caller in the hub, so the PBM library's validator is inert until the library is wired in; the hub's own socket path is covered by the load check and the placement check. `NP-SES-1064-001` §6.7 and `NP-FW-PBM1064-001` describe `np_pbm_session_desc_expand()`; their owners should add the new refusal. **Still open:** the 32-socket bound and the 32-entry records, and rebinding on the first report. Host tests: `np_module_map_tests`, `np_pbm_session_desc_tests`, `np_pbm_cal_bridge_tests`, `np_socket_layouts_tests`, `np_runner_load_tests` (floors raised to the measured values), and `library.rs` in the shared core. Class B; no Class C file touched.
>
> **Part 5 of the change in Rev 31 (2026-11-02) — bring-up binds the helmet's socket layout, and a session is refused on a helmet whose version has none (`REQ-FWHUB-64` part (a), `OI-FWHUB-27`; the Principal).** New `np_layout_bind` (`np_layout_bind()`, `np_layout_bound()`, `np_layout_admit()`). `np_hub_control_app_main()` calls `np_layout_bind(np_safety_spi_get_hardware_version())` at §2.1 row 1a, after `np_safety_spi_init()` and before the registry scan, and `np_runner_load()` calls `np_layout_admit()` after the hardware-version admission and before anything is requested of the safety MCU. **A version with no layout binds nothing and refuses every session; a failed bind forgets an earlier one, so nothing is admitted on a stale binding.** The bring-up gate (`scripts/check-hub-bringup-order.ts`) holds the two orderings and was shown to reject the call moved after the scan. **Two limits, stated because the code does not hide them:** (1) at bring-up the version is the `SWR-HV-07` default, because no report can arrive before the scheduler runs, so while version 1 is the only layout the binding is the whole truth, and a version-2 helmet would boot bound to the default and **fail closed**, because `np_layout_admit()` compares the bound row with the version the helmet *reports*; **rebinding on the first report is not built** and is required before a second layout exists (`NP-REG-UPG-001` §7.8 item 5: the default ends in the change that adds version 2). (2) The refusal uses `NP_HUB_ERR_HW_VERSION_MISMATCH`, the nearest existing status; the app shows it as a hardware-version refusal. A status of its own changes the wire contract on every platform and was not made. **Still not built:** the address count in `np_protocol_socket_count()` and `np_pbm_session_desc_expand()` is not yet a validity check against the bound row; the 32-socket bound and the 32-entry records remain. The simulator now binds through `np_layout_bind()`. Host tests: `np_socket_layouts_tests` (bind, refuse, mismatch) and `np_runner_load_tests` (a layout refusal leaves nothing behind, and the version-unverified refusal comes first). Class B; no Class C file touched.
>
> **Part 4 of the change in Rev 31 (2026-11-02) — the firmware socket table is built and every hardware version's map is named `hardware/np_socket_map_v<N>.json`, version 1 included (`REQ-FWHUB-64` part (a), `OI-FWHUB-27`; the Principal).** The Principal ruled the naming and agreed that a version the hub holds no layout for is refused. **Built:** `np_socket_layouts.h` and `.c` with a generated table (`np_socket_layouts.generated.c`), one row per hardware version holding the version, the count of valid addresses, the table length and the geometry; `np_socket_layout_find()` and `np_socket_layout_valid_address()`; generated by `scripts/sync-socket-map.ts` from every `hardware/np_socket_map_v<N>.json`, which also fails if `LAYOUT_FILES` in `common/npps-core/src/library.rs` names different files; the host test `np_socket_layouts_tests` (Class B, floor 93). **Renamed:** `hardware/np_socket_map.json` is now `hardware/np_socket_map_v1.json`; every code, script, workflow and generated-header reference was updated and the generated outputs rebuilt. The cross-references in live documents were corrected as a **minor change** (`NP-QMS-DC-001` §8.2; revision numbers unchanged; the list is in `NP-DHF-001`'s history row for Rev 234); history rows, banners and `docs/superseded/` keep the name they were written with. **Not built:** nothing calls the table. The hub still binds no geometry at boot (`np_module_map_init()` has no caller outside tests and the simulator), no check refuses a protocol address that is not valid, and the session and SHDR records are still sized to 32. `OI-FWHUB-27` carries all three.
>
> **Part 3 of the change in Rev 31 (2026-11-02) — each hardware version's socket map lives in `hardware/`, beside `np_socket_map.json` (`OI-FWHUB-27`, question 1; the Principal).** The Principal ruled where a version's lattice is defined. **That is already the convention, and it is built on the app side:** `common/npps-core/src/library.rs` (`LAYOUT_FILES`) says `hardware/np_socket_map.json` is the layout of hardware version 1, that a later version adds its own file and a line in that table, and that the core is the only reader. So version 1's map stays where it is, and a version's map is a file in `hardware/` registered in that table. **What the ruling does not yet reach, found while recording it:** the hub firmware has no such table. `np_module_map_init()` has no caller in the firmware outside the host tests and the simulator, so the hub binds no socket geometry at boot, and the "const flash table on target" its header describes does not exist. `REQ-FWHUB-64`'s valid address therefore has no data source in the hub today. **Nothing is built or changed by this Rev**; `OI-FWHUB-27` records the work.
>
> **Part 2 of the change in Rev 31 (2026-11-02) — the socket count follows the helmet hardware version (`REQ-FWHUB-64`, `OI-FWHUB-27`; the Principal).** The Principal ruled that the number of sockets is a property of the helmet **version**, so the count the hub works to is the one defined for the version it is in, read at runtime, and not a constant: it may change with a version, and it may also stay the same across versions. **What is on file today:** the version stamp exists (`np_safety_spi_get_hardware_version()`, 1 to 15, from the safety MCU's verified record; `SWR-HV-08`, `np_protocol_hw_version_admit()`), but the lattice is one file (`hardware/np_socket_map.json`: 80 sockets, numbered from 1, provisional) with no per-version table, and `NP_HEXMAP_MAX_SOCKETS` (128) is the 7-bit address-domain ceiling, not any version's count. **Nothing is built or changed by this Rev.** `OI-FWHUB-27` gains the questions this raises.
>
> **Part 1 of the change in Rev 31 (2026-11-01) — a requirements gap is recorded: the hub bounds the sockets it drives at once at 32, and nothing requires that (`REQ-FWHUB-64`, `OI-FWHUB-27`).** Found by running the hub firmware in the helmet simulator (`NP-SIM-FW-001` §12): a command lighting 40 base tiles returned `NP_HUB_ERR_MOD_FAULT` with nothing driven, and 80 did the same. The bound is `NP_PBM_SESSION_MAX_ACTIVE_SOCKETS` (`firmware/pbm/include/np_pbm_config.h`), which `NP_PST_MAX_TRACKED` (`np_pbm_socket_telem.h`) is asserted equal to; its stated reason is that a session "realistically only touches a handful of sockets", an assumption about typical use. It conflicts with `NP-PWR-BUDGET-001` §3.6 (whole-vault simultaneous illumination, 80 tiles, at about 30 W). **The requirement, as ruled by the Principal on 2026-11-01:** the only limits on simultaneously driven modules are the number of sockets the helmet version has, **and that an address names one of them** (a socket count is not a count of addresses: a protocol's addresses must each be valid), how many are filled (a runtime fact), and the power and heat limits in force at that moment, which depend on the power sources and how they are being used and so are determined at runtime. **Nothing is built or changed by this Rev**: no firmware constant, no record format. `OI-FWHUB-27` carries the work. Register row `UC-119`.
> **Rev 30 (2026-11-01) — the run loop wakes when a stop or a pause is posted (`np_session_runner.c`; `SWR-SS-06`, `SWR-SS-05`).** The loop's sleep was `vTaskDelay`, up to `NP_RUNNER_TELEM_INTERVAL_MS` (1 s), although its header said an abort "unblocks the loop immediately". An app stop, a pause and the hub-side fault bits were therefore acted on up to 1 s after they were posted, and until `np_safety_spi_disable_all()` ran, every output the hub's own stop withdraws stayed enabled. The running loop and the start gate's loop now sleep in `xEventGroupWaitBits` on the stop bits (`NP_EV_SESSION_ABORT`, `_SAFETY_FAULT`, `_THERMAL_FAULT`, `_EEG_PPX`, `_POWER_FAULT`), and the running loop also on `NP_EV_SESSION_PAUSE`. The bits are not cleared by the wait, so only a bit the loop consumes before it sleeps again may be named, else it spins. The paused loop keeps its 5 ms poll, whose pause-limit count assumes one tick per pass, and the shutdown wait stays a plain delay. **No latency bound is stated:** the scheduler's latency replaces the sleep's, but no requirement says how long a stop may take (the figure would have to come from the hazard analysis). The safety-MCU, Hall-edge and photoparoxysmal cutoffs never depended on the loop and are unchanged. `np_runner_run_tests`: the kernel double now models a wait that ends when a scripted callback sets one of its bits; every stop bit and a pause are acted on at the moment they are posted, and a session with a pause has no wait that returns with no time passing. Removing the wake bits, removing the pause bit, or naming a bit the loop does not consume each fails it.
>
> **Rev 29 (2026-10-30) — `np_runner_run()` has a host test (`np_runner_run_tests`, issue #569; `REQ-FWHUB-12`, `REQ-FWHUB-39`, `REQ-FWHUB-63`, `SWR-SS-05`, `SWR-SS-07`), and it found two defects, both fixed.** The runner, lease, protocol parser, session clock, ramp plan and channel declaration are linked real. The loop's one blocking call, `vTaskDelay`, is a double that advances a virtual clock and fires scripted moments (a pause, an abort bit, a resume) inside the wait, so a whole session runs in one thread, deterministically. The suite asserts the run to its duration, the start record and fitting before any command, a refused command logged refused and not counted delivered, the reason each stop event gives and the worst one winning, the shutdown order (`REQ-FWHUB-63`), the lease held until the final state, pause and resume (the enables withdrawn, the clock standing still, the owner's pause limit), the commanded-versus-delivered divergence flag, the electrode geometry reaching the safety MCU before any enable, and the routing of slot and socket commands. **Defect 1 (`REQ-FWHUB-12`):** `np_runner_abort(reason)` wrote `abort_reason` and the loop's final `else` then overwrote it with `NP_ABORT_USER`, so the goggles' photoparoxysmal halt (`np_mod_visual_ppx_halt()`) was recorded as a user stop. The reason given is now kept in its own field, `abort_request`, and the loop uses it when no event bit names a reason. **Defect 2 (`SWR-SS-07`):** the length a session ran was read after the 5 s shutdown wait, so every record and the progress frame stated the running time plus 5 s (a paused or aborted session included). It is now read right after the clock is closed. **Not changed, reported:** a stop is acted on at the loop's next wake, up to `NP_RUNNER_TELEM_INTERVAL_MS` (1 s) after it is posted, and no requirement states a bound. **Not covered:** the start gate with a tDCS or cervical VNS ramp, and the cervical VNS tick cap.
>
> **Rev 28 (2026-10-30) — `np_runner_load()` has a host test (`np_runner_load_tests`, issue #569; `REQ-FWHUB-03`, `REQ-FWHUB-62`, `REQ-UPG-01`).** The runner, the session lease and the protocol parser are linked real on the host, with the Ed25519 verifier, the safety MCU, the boot flag, the event group, the kernel calls and the run loop's module and logging seams as doubles. It tests the order in which a protocol is admitted or refused (boot flag, lease, signature and format, tier, hardware version) and that every refusal leaves nothing behind: lease released, descriptor cleared, runner idle, no event posted, nothing asked of the safety MCU. A refusal for an earlier reason also precedes a later one. No requirement text changed. The run loop (`np_runner_run()`) was still in no host test at Rev 28; it has one from Rev 29.
>
> **Rev 27 (2026-10-29) — the VNS parameter block is 12 bytes; the auricular frequency ceiling is gone (§4.6; `OI-VNSCLIP-08`, the principal).** `np_mod_vns_hrv_params_t.freq_mhz` is 32 bits, widened from 16, so no frequency the descriptor can author is cut off (a 16-bit field topped out at 65.535 Hz) now that the 25 Hz equivalence bound is removed (`CLAUDE.md` Rev 76). Every later field moves two bytes; the §4.6 row, `np_hub_types.h`, the platform HAL signature (`np_mod_vns_hal_stim_set`) and the compiler change together and `check-hub-wire-format.ts` passes with the compiler run. The HRV taVNS gate (`np_hrv_tavns_init`) drops its 25 Hz upper bound and keeps the 1 Hz floor. **Version skew:** `NP_HUB_PROTO_VERSION` is not bumped (`REQ-FWHUB-10`: no descriptor has shipped); a 10-byte block from an older app is refused by `np_mod_vns_control` (`len < sizeof`), so it fails closed, and a 12-byte block sent to older firmware would be misread, so flash the hub and update the app together. The cervical device's `freq_mhz` and its 1–25 Hz are unchanged.
>
> **Rev 26 (2026-10-28) — the hub refuses a protocol compiled for another hardware version (`SWR-HV-08`, issue #569, second pull request).** `np_runner_load()` calls the new `np_protocol_hw_version_admit()` beside the tier check, with the helmet's version from `np_safety_spi_get_hardware_version()` and whether a valid safety MCU report has arrived (`np_safety_spi_get_tier_report()`). A different stamp is refused with the new `NP_HUB_ERR_HW_VERSION_MISMATCH` (-27); before the first report it is refused with `NP_HUB_ERR_HW_VERSION_UNVERIFIED` (-28, retry), because the hub's own value is then only the `SWR-HV-07` default. The refusal clears the descriptor and releases the lease, as the tier refusal does (§5.2, `REQ-FWHUB-62`). **The two status values and the fail-closed rule before the first report are the principal's decision, 2026-10-29** (they were an open point of `SWR-HV-08`; the principal kept both). The apps do not yet map them to the library's upload rule. `np_runner_load()` is host-tested by `np_runner_load_tests` (Rev 28): the order at load, and that a refusal leaves the lease released and the descriptor cleared, are asserted; the run loop is still in no host test.
>
> **Rev 25 (2026-10-28) — the descriptor header carries the hardware version (`SWR-HV-08`, `OI-UI-KMP-10` H4 (v), issue #569).** `np_proto_header_t` is 68 bytes, not 64: after `session_duration_ms` it has `hardware_version` (one byte, 1 to 15) and three reserved bytes that are zero, all inside the signed region. `NP_HUB_PROTO_VERSION` is 2 (§4.5). The principal chose an explicit field and a version bump (2026-10-28). `np_protocol_verify_and_parse` refuses a stamp outside 1 to 15 or a non-zero reserved byte (`REQ-FWHUB-61`, the writer's inference, see below) and keeps the stamp in `np_session_desc_t`. **The load step does not yet compare it with the helmet's version**: that refusal is the second pull request of `SWR-HV-08` and is not built. The core (`common/npps-core`) writes the stamp from the request's `hardwareVersion`, 1 when absent (`SWR-HV-07`), and refuses a value outside 1 to 15.
>
> **Rev 24 (2026-10-13) — `REQ-FWHUB-60`: the hub refuses a zero session duration (`SWR-SS-01`).** `np_protocol_verify_and_parse` now returns `NP_HUB_ERR_INVALID_ARG` for `session_duration_ms == 0`, because the session runner treats 0 as no limit and a session cannot be infinite. Any finite non-zero value is accepted.
>
> **Rev 23 (2026-10-12) — ten requirement rows for behaviour the host tests already pin (§10.1, `REQ-FWHUB-50…59`).**
> The safety SPI frame layouts, the Config store, the pinned littlefs configuration and its power-loss behaviour, the
> consumable counters, the cervical fault summary, the GATT server contract, module inventory and the module map, the log
> backend, and the module drivers' enable-drop rule each had host tests and no row. Every row restates a rule already
> binding in `CLAUDE.md`, `NP-SOUP-LFS-001`, `NP-SW-FAULTMSG-001` or `NP-HEX-ZM-001`, and none adds a figure. **No code
> or test changed.**

> **Rev 22 (2026-10-07) — the VNS parameter block is 10 bytes (§4.6; `NP-NPPS-REF-001` Rev 19, `OI-NPPS-VNS-01`).**
> `np_mod_vns_hrv_params_t.pulse_width_us` is 16 bits, widened from 8 so a 300 or 500 µs pulse can be written (the 8-bit field
> capped it at 255 µs). Every later field moves one byte; the §4.6 row, `np_hub_types.h`, the platform HAL signature and the
> compiler change together and `check-hub-wire-format.ts` passes. The safety MCU's per-phase charge declaration
> (`np_chan_decl.c`) already read this field, so an authored width is what it divides by; `np_chan_decl_tests` gains the 300 and
> 500 µs cases. **Version skew:** the descriptor `VERSION` is not bumped (as for the earlier layout changes; no unit is in the field). A 9-byte block from an older app is refused by `np_mod_vns_control` (`len < sizeof`), so it fails closed. A 10-byte block sent to older firmware would be misread: the 16-bit width's high byte lands on `ppg_enable` and every later field shifts. Flash the hub and update the app together until a version check exists.

> **Rev 19 (2026-09-27) — the HRV session record reaches UHDR (§6.1, §8.4; `NP-FW-HRV-001` Rev 3,
> `OI-HRV-03`).**
> - **The VNS driver's HRV `end_cb` discarded the record.** No HRV session summary was ever stored.
> - **Built:** `np_log_hrv_session()` (`include/np_log_hrv.h`), a UHDR-only record with the new tag
>   `0x1B`, written under the logger lock. `vns_hrv_session_end_cb()` calls it. The record lands in
>   the session it describes because the runner stops every module before `np_log_session_end()`.
>   `np_log_backend_tests` gains its layout, routing and lock cases. No new host target.

> **Rev 18 (2026-09-27) — the goggle Hall cutoff is now an interrupt (§8.6).**
> - **`REQ-FWHUB-21` was listed as met and was not.** No ISR existed. The only in-session cutoff
>   ran in `np_mod_visual_telemetry()`, so a lifted goggle emitted until the next telemetry tick.
>   `RISK-FWHUB-09` was **Accepted** on the interrupt as its control.
> - **Built:** a platform seam, `np_mod_visual_hal_hall_irq_register()` (a trap like every other
>   seam; census 102 → 103). An ISR in `np_mod_visual.c` stops the LEDs and clears the visual
>   enable request through the new `np_safety_spi_request_disable_from_isr()`. A goggle whose
>   interrupt cannot be armed never emits (D-42). A latch closes the window between `control()`'s
>   seated read and its enable request. The telemetry cut stays, as a backstop.
> - **`RISK-FWHUB-09` is no longer Accepted.** It is **Open until `OI-FWHUB-26`**: the edge's
>   source is a trap, the element has no position (`OI-BENCH-12`), and no edge-to-dark time has
>   been measured.

> **Rev 17 (2026-09-27) — emitting maintenance tests are dock-only, and all maintenance data is
> SHDR (#384; §6.9).**
> - **The LED-emission test runs only in a dock the hub detects from hardware**, and never on a
>   head. The head-presence route of Rev 16 is dropped (principal).
> - **All maintenance data is SHDR** (D-41), adopting the principal's Rev 16 proposal. It holds
>   because no maintenance output can come from a person: an emitting test measures only the dock,
>   and the dock physically excludes a head. Away from the dock a test keeps a verdict and discards
>   the raw reading. Classification still never rests on a claim, which `NP-FW-BENCH-001` D-9
>   requires: "docked" is a hardware signal the hub reads itself.
> - **New hardware dependency:** the dock and its detection, which do not exist (`OI-FWHUB-25`).
>   The LED test stays refused until they do.

> **Rev 16 (2026-09-27) — maintenance self-tests for the warranty owner, and F9 back to SHDR (#384;
> new §6.9).**
> - **Maintenance self-tests** (`np_pst_maint_run()`, §6.9). The warranty owner picks tiles and tests
>   from the app. The non-emitting tests (I²C probe, calibration source, NTC plausible) run here, on
>   or off head. The **LED-emission** test must run as a signed maintenance session, with the
>   head-presence gate passing or the helmet in a detected dock (principal, 2026-09-27). Neither
>   exists yet, so it is refused (`REQ-FWHUB-49`, `OI-FWHUB-20`). **The automatic idle pass no
>   longer tries to emit.** It runs the non-emitting tests on every occupied tile.
> - **The tile record is latest state, not a log.** `0x87` drops the session count and gains one
>   verdict per test, so the fleet upserts one row per (device, socket). A maintenance run writes no
>   SHDR of its own. The next pass records the whole lattice, never the subset a person chose to
>   test (D-38).
> - **F9 is SHDR as originally decided**: the PD1/PD2 ratio trend slope and the fouling/aging flag,
>   per tile, through the latest-state record only. No code computes them yet (`OI-FWHUB-24`).
> - **Pending, not adopted:** the principal proposed that all maintenance data go to SHDR. That
>   conflicts with CLAUDE.md §5.1 and `NP-FW-BENCH-001` D-9 for any biology-bearing output measured
>   on a head. No test in the catalogue has such an output, so nothing built here depends on the
>   answer (§6.9).

> **Rev 15 (2026-09-27) — the socket lattice is metered, and what it records follows the
> principal's field rulings (#384, `OI-FWHUB-10` closed; new §6.8).**
> - **Dose metering on the socket path** (`src/np_pbm_socket_telem.c`, `REQ-FWHUB-47`). Every driven
>   socket gets a `np_pbm_dose_tick()` every 100 ms against its module's UID-keyed calibration. A
>   wavelength that reaches its limit is latched off, and an NTC at 62 °C, or one that can't be
>   read, latches the whole tile off. **Before a socket is lit** its NTC is checked, and it gets a
>   metering slot. A socket that fails either is not driven (`REQ-FWHUB-46`).
> - **Where each field goes** was ruled field by field (§6.8, F1–F14). The rule that decides it: at
>   80 sockets, a per-socket value that exists only for lit sockets reconstructs the treatment
>   montage. So the session writes one UHDR record per socket (`0x1A`) and, to SHDR, only counts
>   with no location (`0x88`, every session, PBM or not) and faults with no socket. Per-socket SHDR
>   comes only from an **idle pass over every occupied socket** (`0x87`: tile kind, probe,
>   calibration source, PD1-only self-test). `REQ-FWHUB-48`.
> - **The PD1/PD2 ratio is UHDR** (F9). PD2 is scalp backscatter. The PBM library's SHDR write of it
>   is removed, and so is its field in `np_pbm_socket_shdr_t` (`NP-FW-PBM1064-001` Rev 5).
> - **Not closed here.** The self-test emits nothing until someone decides it may light a tile outside
>   a session (`OI-FWHUB-20`). The PBM library's session summary still lists active sockets and must
>   not be written as shaped (`OI-FWHUB-21`). The dose model integrates every wavelength from one PD
>   pair (`OI-FWHUB-22`). The cluster frame behind the two new seams is target HAL, and it traps
>   today. New host target `np_pbm_socket_telem_tests` (Class B 42 → 43, total 53 → 54).

> **Rev 14 (2026-09-26) — the session logger has a lock, and the heartbeat never waits on it
> (#384, `OI-FWHUB-19` closed; new §6.7).**
> - **Every logger entry point holds one recursive lock** (`np_log_set_lock()`; a FreeRTOS
>   recursive mutex on target), and so do the adaptation ring's functions. A runner record can no
>   longer land inside `task_telemetry`'s drain, and a detect-task auth record can no longer tear an
>   SHDR record under construction (`REQ-FWHUB-44`).
> - **`np_log_shdr_fault()` never takes that lock** (`REQ-FWHUB-45`). The heartbeat calls it, and
>   the holder can be inside an eMMC sync. It copies the record into a 32-entry queue under a
>   critical section a few stores long, and the next caller to take the lock writes it. The SHDR
>   record layout is unchanged. A full queue keeps the faults it holds and counts the rest.
> - **What this costs.** The runner now waits for `task_telemetry`'s periodic sync when it logs
>   during one (priority inheritance lifts telemetry for the wait). It already waited for its own
>   syncs on buffer overflow. §2.2's "the runner never blocks on eMMC" was never true, and it is
>   corrected.
> - **Not closed here:** the heartbeat's worst case is still unmeasured (`FWHUB-DRC-02`, hardware).
>   The lock is not in any host test's scheduler, so what the host tests show is that the lock is
>   *held* at every entry and every medium operation, not that FreeRTOS enforces it.

> **Rev 12 (2026-09-26) — module detection is kept off a session by exclusion, the EEG logger path
> refuses an ISR caller, and the dead zone-announce hooks are gone (#384).**
> - **`OI-FWHUB-17` closed** (§2.2, `REQ-FWHUB-03` now met). A **session lease**
>   (`src/np_session_lease.c`) is claimed by `np_runner_load()` before it touches the descriptor
>   and released when `np_runner_run()` has set the final state. `task_module_detect` wraps each
>   single-slot rescan in the lease's lock. No probe starts while the lease is held, and a claim
>   arriving mid-probe waits for that one probe. The lease also covers the gap between a load and
>   the run. The state still reads `IDLE` there, and until now a second blob landing in that gap
>   replaced the loaded descriptor. New host target `np_session_lease_tests` (Class B 40 → 41,
>   total 51 → 52).
> - **`OI-FWHUB-14` closed by decision** (§8.2, `REQ-FWHUB-43`). **The EEG DMA ISR never calls the
>   logger.** It queues each completed buffer to a task, and that task calls
>   `np_log_eeg_sample_block()`. The function now refuses an ISR caller before it touches any logger
>   state, and the target's check asserts. The ISR-to-task queue itself waits for the DMA driver
>   (`OI-EEG-03`), which does not exist.
> - **`OI-FWHUB-18` closed.** `np_hub_zone_insert_cb()` and `np_hub_zone_remove_cb()` are deleted.
>
> **Raised: `OI-FWHUB-19`.** Taking the ISR out of the logger does not make it single-context.
> Four tasks already call it with no lock: `task_telemetry`'s periodic `np_log_flush()` can be
> preempted mid-drain by the runner's records, and the heartbeat and detect tasks write SHDR. A
> logger mutex is not a free fix, because it would put the heartbeat task (`REQ-FWHUB-02`) behind an
> eMMC sync. That trade needs its own analysis, so it is raised rather than patched here.

> **Rev 9 (2026-09-25) — the hub builds the three controls `OI-FMEA-09` names (GitHub #386).**
> `NP-FMEA-001` FMEA-M03-02 scores its residual against a hub check of delivered current against
> commanded current. The safety MCU cannot make that check, because its charge monitor integrates
> commanded current only. That check had never been built.
> - **Commanded-dose record** (§6.1, `REQ-FWHUB-39`): every dispatched command is written to UHDR
>   with its signed parameters and whether the registry accepted it. Until now the device log held
>   no protocol parameters at all, so the commanded dose could not be rebuilt from it.
> - **Commanded-versus-delivered cross-check** (§8.3.1, `REQ-FWHUB-41`): `src/np_stim_xcheck.c`
>   compares the BES/tACS and tDCS delivered-current read-back with the commanded current. It
>   raises one SHDR divergence flag per channel per session on a sustained excess, and it holds the
>   previous level through a tDCS ramp-down.
> - **Dirty-session marker** (§6.1, `REQ-FWHUB-40`): session start writes an SHDR `SESSION_OPEN`
>   record and syncs it, together with the UHDR start record, before anything is dispatched. An OPEN
>   with no END is a session that ended uncleanly.
>
> **Not closed by this revision.** The divergence thresholds are **unvalidated placeholders**; no
> threshold has been derived. The delivered-current read (`OI-STIM-06`) is a HAL stub with no
> hardware behind it. Cervical and auricular VNS have no delivered-current read to check. Those
> remain `OI-FMEA-09`, so FMEA-M03-02's residual stays conditional. New host target
> `np_stim_xcheck_tests`; `np_mod_stim_tests` and `np_log_backend_tests` gain cases.

> **Rev 8 (2026-09-25) — `OI-FWHUB-16` closed: an accessory attached after boot is registered
> again.** `task_module_detect` re-probed slots 7–18 through a rescan that refused every slot ≥ 5, and
> it discarded the return value. So goggles, the auricular VNS clip, the intranasal probe, cervical VNS
> and every T2 unit were seen only by the boot scan. The rescan is now `np_mod_reg_rescan_slot()`. It
> accepts slots 5–18, refuses the retired zone slots 0–4, and re-initialises a slot **only when its
> presence or type changes**. Widening the bound alone would have re-run `init()` twice a second on
> every attached module, writing an SHDR auth record each time from the intranasal and cervical VNS
> drivers (§3.2, D-30). The idle check now also covers LOADING, VERIFYING, PAUSED and STOPPING, and is
> re-read before every slot (§2.2, D-31). New `np_module_registry_tests` (Class B 34 → 35) fails
> 120 checks against the old registry. **What gets worse:** detection now actually probes, so
> `REQ-FWHUB-03`'s rule — no probe during a session — is live for the first time. It holds only by a
> state check, not by exclusion (`OI-FWHUB-17`).

> **Rev 7 (2026-09-25) — the wire format is diffed, the scan stops writing made-up SHDR records,
> the PBM stub takes a socket index, and `OI-FWHUB-04` is recorded closed (#384).** None of this
> changes whether transcranial PBM runs: it still does not, and `OI-FWHUB-09` still carries that
> (blocked on #335).
> - **`OI-FWHUB-03`:** new §4.6 tabulates every modality's code, parameter struct, byte count and
>   target. `scripts/check-hub-wire-format.ts` checks it, §4.1/§4.3/§4.5, `np_hub_config.h`,
>   `np_hub_types.h` and **the compiler's actual output**, decoded at the firmware's struct offsets,
>   against each other. It is falsified on 15 single perturbations spread across the three corners
>   (`REQ-FWHUB-28` is now met).
> - **`OI-FWHUB-04`:** closed. Rev 5 (#425) already made every path append and **then** sync
>   through `uhdr_drain()`/`shdr_drain()`, but left the item open in §13; Rev 7 records it.
> - **`OI-FWHUB-05`:** `np_mod_reg_scan()` no longer writes a "zone auth" record per retired zone slot.
>   Those records were classified from the ZONE_ID ladder that Rev 3 hardware does not carry, and the
>   stub reported five "pass" results on every boot. Nothing on the lattice is authenticated, so
>   there is no socket equivalent to write (§3.2).
> - **`OI-FWHUB-12`:** the PBM library's HAL stub is addressed over the 128-socket domain, so a smart
>   tile at socket 77 now completes its driver startup instead of failing `NP_PBM_ERR_I2C_WRITE`.
>
> `OI-FWHUB-06` is half done: the Status line above now says DRAFT, and the approval itself is still
> the Principal's. `OI-FWHUB-10` and `-11` stay open with the dependencies §13 names.
>
> **Rev 6 (2026-09-24) — `OI-FWHUB-15` closed: adaptation events queued at session end reach their
> session's file.** `np_log_session_end()` now drains the adaptation ring before it writes the
> session-end record and closes the file. Until now the runner's following `np_log_flush()` drained
> the ring into a closed file, and the events were lost without a trace. `np_log_backend_tests` gains
> 1 case, and removing the drain fails it (§6.5, §13).

> **Rev 5 (2026-09-24) — the session logger appends before it syncs, and keeps a UHDR session file
> in the order records were logged (§6.1, §6.5).** Two defects in `np_session_log.c` predate
> `OI-LFS-11` and were found while working on it. First, a full 4 KiB buffer was synced *before* it
> was appended, so the sync covered none of the bytes it followed. Second, EEG sample blocks went
> straight to the HAL ahead of records still buffered. Fixing the second exposed a third:
> `np_log_flush()` synced UHDR only when the buffer held something, so EEG data could wait past the
> 30 s bound. All three are fixed, and `np_log_backend_tests` gains 4 cases, falsified five ways.
> Raised: `OI-FWHUB-14`, because the EEG path's documented ISR context cannot share the logger's
> state, and `OI-FWHUB-15`, because adaptation events still queued at session end are lost.

> **Rev 3 (2026-09-23) — BES/tACS gets its own fail-closed geometry gate, and a latent defect in the
> area hand-off is fixed.** `NP-FW-MMSOCK-001` P-5 (principal, 2026-09-23) took Class C change C-1:
> `NP_SESSION_STATUS_GEOM_REQ_BES` (bit 4) and a third arm of `np_charge_monitor_geom_gate()`, so the
> safety MCU no longer applies its 25 cm² fallback to BES/tACS on trust (§5.4, §7.4, `REQ-FWHUB-36`).
> **Pending SW-01 review.** Writing it found that the runner sent the area frame **only** when a
> session held HD-tDCS or tDCS, so the fixed BES, VNS (0.5 cm²) and cervical-VNS (2 cm²) areas were
> computed and dropped in every other session and the MCU enforced 25 cm² instead — **50× looser than
> designed on the auricular clip** (`RISK-FWHUB-15`). The scan is now `src/np_chan_decl.c`, extracted
> from the ARM-only runner so it is host-tested (`np_chan_decl_tests`, Class B 31 → 32, total 39 → 40),
> and it sends every area it computes (`REQ-FWHUB-37`). No wire-format change: the BES pad area stays
> the fixed device constant `OI-CHARGE-07` made it, because T1 tES stays on pads (`NP-FW-MMSOCK-001` P-1).
>
> **Rev 2 (2026-09-23) — `OI-FWHUB-01` is closed: the socket-indexed dispatch registry exists, and
> transcranial PBM still does not run, now for exactly one named reason.**
>
> `src/np_socket_dispatch.c` (§3.4) is the missing half of `OI-HUB-SOCKET-01`. `dispatch_command()`
> now routes a `NP_PROTO_TARGET_SOCKET_MASK` command to it, and it checks placement against the live
> inventory, drives **every named socket or none**, owns the one `NP_SAFETY_EN_PBM_CRANIAL` bit, and
> keeps per-socket auto-stops. **What it will not do is admit a drive command today.** Opening the path
> made a gap that had been latent live: `NP-HW-HEXTILE-001` §9.3 requires a concurrent-power governor
> in the session runner, and `scripts/check-pbm-power.ts` finds **20 of 23** predefined transcranial
> protocols over the 40 W emitter budget, all of which compile clean. That governor cannot be written
> yet (`OI-HEXTILE-09`, blocked on `OI-SESPWR-03`), so `np_pbm_power_admit()` ships **refusing every
> load** — complete, and closed by default, like the `StudyDescriptorVerifier` of CLAUDE.md §6.3.
> Replacing that one function body is `OI-FWHUB-09`, which inherits the blocking status. Three other
> items the new path does not yet discharge are raised rather than absorbed: socket-path telemetry and
> dose metering (`OI-FWHUB-10`), the Class B per-cluster gate command `HUB-REQ-C05` asks of this
> processor (`OI-FWHUB-11`), and the five-slot bound in the PBM library's I²C stub (`OI-FWHUB-12`).
>
> **⚠ READ FIRST — this document was written last, and three things it found say so.**
>
> NP-FW-HUB-001 has been cited as the governing specification of `firmware/hub_control/` since
> 2026-05-16. It was registered in `NP-DHF-001` §5.4, named at the top of `firmware/CMakeLists.txt`
> and `app/web/src/lib/hubCompiler.ts`, and referenced from 48 files. **It had never been written.**
> The code was its own only description, and `hubCompiler.ts` — which must emit a wire format the hub
> accepts — had nothing to compile against but the C it was trying to match. That is `OI-DOC-01`,
> raised 2026-08-05, and this document closes it.
>
> **What this document is.** A design output describing `firmware/hub_control/` **as it is on `main`
> at 2026-09-13**, issued as a new record at Rev 1. Nothing is back-dated: the register's Rev 1 dated
> 2026-05-16 recorded a document that did not exist, and the honest repair is a Rev 1 dated today, not
> a fabricated history. Where the code embodies a decision, this document states the decision and its
> reason. **Where the code is incomplete, this document says so in the same voice** — a specification
> written after the fact earns its place by being falsifiable against the tree, and the fastest way to
> make it worthless would be to describe intent as though it were behaviour.
>
> **Four things did not survive being written down.**
>
> 1. **Cranial PBM — modality ① of CLAUDE.md §3, the product's primary optical modality — has no
>    dispatchable path in the shipped firmware at all.** Two independently-documented facts compose
>    into one nobody had stated. (a) `np_mod_pbm_*` is reachable **only** through slots 0–4
>    (`k_slot_probes`, `np_module_registry.c`), and those five slots are the retired zone-module
>    slots, which `np_protocol_verify_and_parse()` **rejects** — `slot_id < NP_HUB_SLOT_FIRST_VALID`
>    fails the blob. (b) The replacement addressing, `NP_PROTO_TARGET_SOCKET_MASK`, parses and
>    resolves correctly through `np_module_map`, and is then **dropped** by `dispatch_command()`,
>    which handles no target kind but `NP_PROTO_TARGET_SLOT`. Each half is a deliberate fail-closed
>    choice and each is individually recorded (the parser rejection in `np_hub_config.h`; the drop as
>    `OI-HUB-SOCKET-01`). **Their conjunction is not recorded anywhere, and it is that a transcranial
>    PBM protocol cannot execute.** Intranasal PBM (slot 9) is unaffected and works. §3.3, §5.6,
>    `OI-FWHUB-01` — the only **blocking** item this document raises. **Rev 2: the dispatch half is
>    resolved (§3.4); the blocking status moves to the power governor, `OI-FWHUB-09`.**
> 2. **Three source files cite a revision of this document that has never existed.**
>    `modules/np_mod_t2_stubs.c`, `src/np_adaptation_log.c` and `include/np_adaptation_log.h` head
>    their banners *"NP-FW-HUB-001 Rev 2"*. There was no Rev 1 to be a second revision of. The
>    citations are re-pointed in this change to Rev 1 with anchors that resolve (§8.9 and §6.4
>    respectively); nothing about the code changed. Recorded rather than fixed silently, because a
>    revision citation invented against an absent document is exactly the failure `OI-DOC-01` is
>    about, in miniature.
> 3. **`NP_HUB_PROTO_VERSION` is at 3 and the register said Rev 1 described it.** The wire format has
>    been revised twice since the register entry was written — v2 replaced the five-bit `slot_mask`
>    with `slot_id` plus a target block (80 sockets do not fit in five bits), v3 grew
>    `np_mod_tdcs_params_t` by the declared electrode area that `OI-CHARGE-04` requires. A register
>    entry naming a document that cannot be read cannot go stale visibly, which is the property that
>    makes the absence expensive rather than merely untidy. §4.5 is now the versioned record.
>
> 4. **Writing the bring-up table found a live ordering defect, and fixing it is part of this
>    change.** `np_mod_reg_scan()` was called with the SHDR zone-auth callback *before*
>    `np_log_init()`, so each record was stamped with `s_device_session_count` while it was still
>    **0** — the count is read later — and was then **discarded outright** when `np_log_init()` set
>    `s_shdr_pos = 0U`. Boot-time module authentication never reached SHDR, for two independent
>    reasons, under a comment three lines away asserting the log files open *"before the session
>    logger writes any record"*. Not a hazard — SHDR is device-condition fleet telemetry and nothing
>    on the device reads it back — and near-inert today because the zone slots those records describe
>    are themselves retired, but it would have bitten the moment the callback follows the socket
>    lattice. The logger now comes up before the scan (§2.1). The same pass found the banner
>    declaring *"four tasks"* where the code creates five — `task_protocol_rx` was omitted, and the
>    document register had inherited the undercount verbatim (§2.2).
>
>    **Both are now gated rather than merely fixed.** `np_hub_control_app_main()` is ARM-cross-only,
>    so no unit test can reach it and nothing had ever read its call order — which is how the defect
>    survived. `scripts/check-hub-bringup-order.ts` asserts the four ordering constraints and the
>    task count against the function itself, and was **falsified against the pre-fix commit**, not
>    only against fixtures: it reports exactly these two violations on it (`NP-CONV-001` §8).
>    `OI-FWHUB-07` and `OI-FWHUB-08`, both closed.
>
> **What is NOT claimed.** This document does not verify the firmware, does not close any `OI-*` item
> belonging to another document, and adds no requirement the code does not already meet — every
> `REQ-FWHUB-*` in §10 is traceable to a named file and line-level construct, and §10.2 marks the four
> that the code **does not** currently satisfy. A requirement invented here and not implemented would
> be a second `OI-DOC-01` pointing the other way.

---

## 1. Scope

**In scope:** the hub control program — the [SW-02](GLOSSARY.md#sw-01-sw-02-sw-03-sw-04) [FreeRTOS](GLOSSARY.md#freertos) application that runs on the [STM32N657](GLOSSARY.md#stm32n657)
[main processor](GLOSSARY.md#main-processor). Its task structure and bring-up order; the app↔hub transport framing; the signed
session-descriptor wire format and everything verification rejects; the module registry; the session
runner's execution model; the [UHDR](GLOSSARY.md#uhdr)/SHDR session logger and its durability model; the safety-MCU [SPI](GLOSSARY.md#spi)
interface and the cervical-VNS re-enable manager that rides on it; and the nine module drivers.

**Out of scope, and governed elsewhere:**

| Thing | Governing document |
|---|---|
| The [safety MCU](GLOSSARY.md#safety-mcu) program itself (Class C) | `NP-SW-001` SW-01, `firmware/safety_mcu/` |
| [eMMC](GLOSSARY.md#emmc) partitioning, [LittleFS](GLOSSARY.md#littlefs) instances, at-rest encryption, key custody | `NP-FW-EMMC-001`, `NP-FW-EMMC-002` |
| The socket lattice, zone membership, `np_module_map`'s inventory blob | `NP-HEX-ZM-001`, `NP-FW-NVRAM-001` |
| [Cervical VNS](GLOSSARY.md#tcvns) safety library and its cardiac interlock | `NP-FW-CVNS-001` |
| The `.npps` source language the app compiles from | `NP-NPPS-REF-001` |
| Bootloader, [OTA](GLOSSARY.md#ota), signature-key provisioning | `NP-FW-OTA-001`, `firmware/bootloader/` |
| Whether a given protocol fits the optical power envelope | `NP-SES-PWR-001` |

**Boundary rule this document must not cross.** The hub is Class B and the safety MCU is Class C.
Every stimulation enable line is physically owned by the safety MCU (CLAUDE.md §4.2). Nothing
specified here may be argued to *substitute* for that ownership, and nothing here is a safety
control in its own right — the hub *requests*, the [MCU](GLOSSARY.md#mcu) *grants*. §9 turns that into the Class B
argument.

**Localization.** The hub renders no text. It carries no locale key and includes no locale file, per
CLAUDE.md §17 — the device speaks in [LEDs](GLOSSARY.md#led), tones and numeric status, and the app does the wording. A
locale reference appearing under `firmware/hub_control/` means that boundary moved, which is a
decision and not a detail.

---

## 2. Program structure

### 2.1 Entry point and bring-up order

`np_hub_control_app_main()` (`src/np_hub_control_main.c`) is called by the post-bootloader
application startup code **after** clocks, eMMC mount and [USB-C PD](GLOSSARY.md#usb-pd) negotiation are complete. It is
not an `main()`; it never returns.

Bring-up order is load-bearing, and `REQ-FWHUB-01` binds the constraints marked **binding**
below. This is the order the code runs. *(Rev 20: row 3a is new. The table lists the steps the
constraints name, not every call. `np_session_count_load()`, `np_cvfs_init()`, `np_cons_init()` and
`np_gatt_init()` run between rows 4 and 6.)*

| # | Call | Note |
|---|---|---|
| 1 | `np_safety_spi_init()` | configures SPI3 **and drives `GAIN_SEL[0..4]` LOW** before any probe (`OI-PBM-HW-01` sequencing) — **binding** |
| 1b | `np_hub_pbm_cal_bridge_install()` | **(Rev 31)** gives the [PBM](GLOSSARY.md#pbm) library its address validator, socket-to-UID resolver and calibration provider, all answered from the module map row 1a just bound. Must follow row 1a and precede row 7 — **binding**. With no inventory or calibration record yet the last two answer "none" and the library keeps its defaults |
| 1a | `np_layout_bind(np_safety_spi_get_hardware_version())` | **(Rev 31)** binds the socket layout of the helmet's hardware version to the module map (`REQ-FWHUB-64`). The version is the `SWR-HV-07` default at this point; a version with no layout binds nothing and every session is refused. Must follow row 1 and precede row 7 — **binding** |
| 2 | `np_cvns_reenable_init()` | the re-enable manager starts `IDLE` |
| 3 | `np_transport_init()` | creates the consumer wait primitive before any task can feed it |
| 3a | `np_factory_reset_boot_check()`, read through `np_factory_reset_boot_permits_data()` | completes a factory reset a power loss interrupted (`NP-FW-NVRAM-001` §3.4.1, D-27). Must precede row 4 and every step that reads Config or UHDR, because completing a reset erases them — **binding** (Rev 20, `OI-NVRAM-17`) |
| 4 | `np_log_backend_init()`, **or** `np_log_backend_refuse()` when row 3a does not permit | opens the [SHDR](GLOSSARY.md#shdr) log file (UHDR files are per session); a refusal opens nothing and every UHDR/SHDR write fails closed — **binding** |
| 5 | `np_log_init(device_session_count)` | reads the SHDR device session count that stamps SHDR records, **and zeroes both log buffers** — **binding** |
| 6 | `np_mod_reg_init()` | zeroes the registry — **binding** |
| 7 | `np_mod_reg_scan()` | populates it; the intranasal and cervical VNS drivers write their SHDR auth records from `init()` (Rev 7: the scan's own per-zone-slot callback is removed, `OI-FWHUB-05`) |
| 8 | `xEventGroupCreate()` then `np_runner_init()` | the runner requires the event group to exist |
| 9 | five `xTaskCreate()` calls, then `vTaskStartScheduler()` | which does not return |

**Step 3a before everything that touches data** (Rev 20). The [SNVS](GLOSSARY.md#snvs) reset flag does not survive a
power loss, because there is no `VBAT` rail, so a factory reset cut by a power loss is found only
by the boot check reading Config's durable marker. On `RESUME_FAILED` or `UNKNOWN` the hub opens
neither UHDR nor SHDR for that boot, and the cervical fault summary is RAM-only
(`np_cvfs_init_unpersisted()`). Until #340 binds a block device the check always reads `UNKNOWN`,
so every boot refuses. That is intended and fail-closed. The gate's when-present rule requires
#340's `np_cfg_store_bind()` to come before the check. **A refused boot admits no session**
(`NP-FW-NVRAM-001` `OI-NVRAM-19`, principal decision option b). `np_runner_load()` returns
`NP_HUB_ERR_BOOT_REFUSED` before claiming the lease, and the gate's rule 3 holds that order.
Until #340, no boot admits a session.

**Step 1 before step 7** is not stylistic. The PBM gain-select lines float at reset; probing a zone
slot with `GAIN_SEL` undriven reads an indeterminate transimpedance gain, and the detect result is
then a function of board leakage rather than of what is plugged in.

**Step 5 before step 7 is the constraint this section was written to find.** Until 2026-09-14 the
scan ran *first*, and its records were lost twice over: `np_log_shdr_zone_auth()` stamped each one
with `s_device_session_count` while it was still **0**, because the count is read at step 5, and then
`np_log_init()` set `s_shdr_pos = 0U` and discarded the buffer they had been written into. Boot-time
module authentication reached SHDR not at all — under a source comment, three lines below the scan,
asserting that the log files open *"before the session logger writes any record"*. `OI-FWHUB-07`,
fixed in the same change that issued this document. *(Rev 7: the zone-slot records themselves are
gone, `OI-FWHUB-05`, §3.2. The constraint still binds, because the accessory auth records written
during the scan need the same count and the same buffer.)*

**The order is gated, because nothing could test it.** `np_hub_control_app_main()` is ARM-cross-only
— `firmware/hub_control/src/` is in `HUB_SOURCES`, which compiles under the arm-none-eabi toolchain
and in no host test — so no unit test can reach this sequence, and that is precisely why the defect
survived from 2026-05-16. `scripts/check-hub-bringup-order.ts` parses the function and asserts all
four constraints plus §2.2's task count. Per `NP-CONV-001` §8 it was falsified before it was trusted,
and against the **pre-fix commit** rather than only against fixtures: it reports exactly the two
violations this change repairs.

### 2.2 The four tasks

**There are five, not four.** The source banner and the document register both said "four tasks"
from 2026-05-16 to 2026-09-14; `task_protocol_rx` is the fifth, and it is the one that blocks on the
transport. Corrected in all three places, and the banner's declared count is now **counted against
`xTaskCreate()` by `scripts/check-hub-bringup-order.ts`** rather than read — a miscount in the one
comment a reader starts from is cheap to make and invisible to every other check. `OI-FWHUB-08`.

| Task | Priority | Stack (words) | Duty |
|---|---|---|---|
| `task_safety_heartbeat` | 4 (`NP_HUB_TASK_PRIO_HEARTBEAT`) | 256 | one SPI heartbeat every `NP_SAFETY_HEARTBEAT_MS` (200 ms); mirrors the cVNS re-enable bit; hands the granted mask, MCU status and MCU impedance report to `np_mod_cvns`; posts `NP_EV_SAFETY_FAULT` on a fault reply |
| `task_hub_control` | 3 (`..._PRIO_CONTROL`) | 1024 | waits on `NP_EV_SESSION_START`, then `np_runner_run()` until the session completes or aborts |
| `task_protocol_rx` | 2 (`..._PRIO_CONTROL - 1`) | 1024 | blocks in `np_transport_take()` on `portMAX_DELAY`; on a blob calls `np_runner_load()` on the lent mailbox buffer (which verifies the signature and posts `NP_EV_SESSION_START`), then `np_transport_release()` **zeroes the blob** and frees the mailbox, so no plaintext protocol is left in RAM (§2.3) |
| `task_telemetry` | 2 | 512 | `np_log_flush()` every `NP_LOG_UHDR_FLUSH_MS` (30 s), under the logger lock (§6.7). **(Rev 14.** This row said "so the runner never blocks on eMMC". It does: on its own buffer overflows, and now on this task's sync when it logs during one. `NP_LOG_SHDR_FLUSH_MS` is defined and not used by any task.) |
| `task_module_detect` | 1 | 512 | every `NP_DETECT_ACCESSORY_POLL_MS` (500 ms), re-probes accessory slots 7–18 with `np_mod_reg_rescan_slot()` (§3.2) while the runner is `IDLE`, `COMPLETE` or `FAULT`. The state is re-read before each slot, and the pass stops as soon as a session is in flight. **(Rev 8.** It used to skip only `RUNNING`, and every rescan it issued was refused: `OI-FWHUB-16`.) |

Receiving and running are **separate tasks on purpose**: `np_runner_run()` blocks for the whole
session, so a single task doing both could not accept the next protocol until the current one
finished, and the transport's single-slot mailbox (§2.3) would then backpressure for the session's
duration rather than for the handoff.

`REQ-FWHUB-02`: the heartbeat task holds the **highest** priority in the program and must never
block for longer than one heartbeat period. Its deadline is not a performance target — missing it
for `NP_SAFETY_WATCHDOG_MS` (1500 ms) is what makes the safety MCU cut every stimulation channel.
The priority ordering below it is a consequence: telemetry and detection exist to be preempted.

`REQ-FWHUB-03`: `task_module_detect` must not run a probe concurrently with a session. Probing
drives `GAIN_SEL` and reads impedance on lines a running session owns. **Rev 12: held by exclusion**
(`OI-FWHUB-17`, closed; D-32). `np_runner_load()` claims a **session lease**
(`np_session_lease.c`) before it touches the descriptor. `np_runner_run()` releases it once the
final state is set, and any load failure releases it at once. Each single-slot rescan runs inside
`np_lease_probe_begin()` / `np_lease_probe_end()`, which hold the lease's lock for that one probe.
So no probe starts while a session holds the lease, and a claim that arrives mid-probe waits for
that probe to end. The lock is a FreeRTOS mutex. Its priority inheritance lifts the lowest-priority
detect task over a waiting `task_protocol_rx` for one `detect()`, and the lease is taken per slot,
not per pass. The lease also covers the gap between a load and the run, where the state still reads
`IDLE`. Rev 8's state check, re-read per slot (D-31), narrowed the window to one probe but could
not close it.

### 2.3 Transport framing

Both transports — [BLE](GLOSSARY.md#ble) 5.3 LE [GATT](GLOSSARY.md#gatt) characteristic writes and [USB-C](GLOSSARY.md#usb-c) [CDC-ACM](GLOSSARY.md#usb-cdc) bulk — deliver the same
framing, and `np_transport.c` is the single reassembler (`REQ-FWHUB-04`):

```
┌──────────────────────────┬────────────────────────────────────┐
│ length prefix (4 B, LE)  │ protocol blob (`length` bytes)      │
└──────────────────────────┴────────────────────────────────────┘
```

`length` is the exact byte count of the signed blob that follows and must lie in
`[1, NP_HUB_PROTO_BLOB_MAX]`. A malformed prefix discards the partial frame and restarts
reassembly; it never advances a partial parse.

**One blob at a time, by construction.** A single-slot mailbox holds one completed blob. While it is
occupied, `np_transport_feed()` refuses new bytes with `NP_HUB_ERR_SESSION_ACTIVE`. This is the
backpressure mechanism for a client that pipelines protocols, and it is preferred to a queue for a
reason worth stating: a queue of session descriptors is a queue of things that could each start
stimulation, and the depth of that queue would become a safety parameter.

**The consumer verifies the blob where it lies (Rev 106).** `task_protocol_rx` does not copy the blob
out. `np_transport_take()` lends it the mailbox's own buffer, and the mailbox stays occupied for the whole lease: the
task hashes the bytes, `np_runner_load()` verifies and parses them, and only then does `np_transport_release()` zero the
blob (`REQ-FWHUB-84` (a)) and free the slot. While the blob is lent, `np_transport_feed()` refuses new bytes exactly as
it does while a blob waits for pickup, so nothing writes the bytes under the hash or the verifier, and there is still
one slot. The backpressure now lasts until the verdict, not until the copy: a client that sends a second protocol
while the first is being verified is told the hub is busy (`NP_ATT_APP_BUSY`) rather than having it latched. Until
Rev 106 the task copied the blob into its own `g_proto_buf` first, which kept a second
`NP_HUB_PROTO_BLOB_MAX`-byte plaintext copy of every protocol in the STAGING region and a second buffer to zero.
`np_hal_proto_queue_receive()`, a take, a copy and a release, remains for a caller that wants its own copy.

`np_transport_feed()` runs in **task** context — the BLE host-stack callback task or the CDC RX task
— never a raw [ISR](GLOSSARY.md#isr), because the mailbox handoff is guarded by a task-level critical section. Both
common stack families already defer received data to a task, so this holds; a port that does not
must add the deferral rather than relax the guard (`REQ-FWHUB-05`).

**The mailbox records who delivered the blob (`REQ-FWHUB-102` (c)).** Each `np_transport_feed()` call names its source: the GATT upload handler passes `NP_TRANSPORT_SRC_BLE_ENCRYPTED`, and only while the one link is encrypted; a CDC caller passes `NP_TRANSPORT_SRC_CDC`. The first bytes of a frame name its source, and bytes from another source make the frame `MIXED`. The take (`np_transport_take()`) hands the source over with the blob, in the same critical section. Only the factory-reset verifier reads it (§4.7.4 step 3); a descriptor's checks do not depend on it.

**The BLE binding, and what the apps write (`REQ-FWHUB-80`, `OI-SIMFW-49`).** The protocol upload
characteristic (0x0008) is published, write-only, on an encrypted link, and takes writes of 1 to 512
bytes (`NP_GATT_PROP_STREAM`, `NP_GATT_STREAM_WRITE_MAX`); each write is handed to
`np_transport_feed()` as it arrives. The apps write **this framing and no other**, on BLE as on USB-C:
the 4-byte little-endian length, then the blob, as one byte stream cut into writes of at most the
link's write length, with **no per-write header**; a write boundary means nothing to the hub, which
reassembles by the length. **The app sizes its writes to the link:** the negotiated ATT_MTU less 3
bytes (a write request's payload), which an app reads from its stack (Android `onMtuChanged`, iOS
`maximumWriteValueLength(for: .withResponse)`), 20 bytes on a link that negotiated none (the default
ATT_MTU of 23), and never above 512; the hub accepts any write of 1 to 512 bytes, so no [MTU](GLOSSARY.md#mtu) is
required of the link (`OI-SIMFW-63`). (An earlier app framing, a one-byte START, CONT,
END or SINGLE header with a two-byte length on START, was never reassembled by any hub and is
retired.) The transport's status is the [ATT](GLOSSARY.md#att) result: accepted is success; a malformed length is
`NP_ATT_APP_REFUSED` and reassembly restarts; the last blob still waiting is `NP_ATT_APP_BUSY` (0x83),
and the bytes are dropped. When the link goes down, `np_gatt_on_disconnect()` drops a partial blob
and keeps a completed one. `common/testdata/upload-stream-golden.json` holds the exact writes of
several blobs; the Kotlin and Swift chunkers are tested against it and the simulator feeds it to the
hub's GATT server.

### 2.4 Fault philosophy

**The hub is not the last line of defence, and must never be written as though it were.**

The safety MCU independently cuts all stimulation when the 200 ms heartbeat stops for
`NP_SAFETY_WATCHDOG_MS`, in under 50 ms (CLAUDE.md §4.2). Therefore the correct hub response to an
unrecoverable internal fault — a FreeRTOS stack-overflow hook, a malloc-failed hook, an assertion,
a platform trap — is to **stop heartbeating and halt**, not to attempt recovery, and not to keep
running degraded. `src/np_hub_freertos_hooks.c` and `firmware/platform/include/np_platform_trap.h`
implement exactly that, and `REQ-FWHUB-06` binds it: **no hub fault path may contrive to keep the
heartbeat alive.** A hub that keeps beating while its own state is unsound is a hub that keeps
stimulation enabled while its own state is unsound.

Recoverable faults are handled without halting: a module `control()` returning non-`NP_HUB_OK`
records `NP_ABORT_MOD_FAULT` and an SHDR fault record, and the **session continues** — the safety
MCU owns the hard cutoff, and aborting a whole session on one module's transient would trade a
recoverable outcome for a worse one.

---

### 2.5 Transfers and what encrypts them (CLAUDE.md §23, `REQ-FWHUB-81`)

The rule is locked ([the principal](GLOSSARY.md#the-principal), 2026-11-11): every upload and every download is encrypted, on every transport, for data privacy and against malware
injection, and a path counts as conformant only when it is shown to be encrypted; USB-C CDC is not assumed covered. **The rule is not met.** What the
hub does today is link-layer encryption of its BLE characteristics; no payload is encrypted end to end on either transport, and USB-C has no encryption
at all. Which layer carries the rule is not decided (`OI-SIMFW-70`). This table is the audit of every path the tree has or names, made 2026-11-11 from
`np_gatt_server.c`, `np_transport.c`, `firmware/ota`, `firmware/edf`, `firmware/shdr` and the apps' characteristic table
(`common/npps/constants.json`, group `GattIds`). The audit missed the bootloader's [USB DFU](GLOSSARY.md#dfu) path, which is built; its row was added on
2026-11-21 (OI-PRIV-32 (NP-PRIV-ANALYSIS-004), Finding M6).

**What binds every path.** Encryption is separate from the session-protocol signature (`CLAUDE.md` §4.2) and never replaces it: a path is both signed and encrypted. **Protection only goes up:** an encrypted path is never made weaker, replaced by a clear one, or given an unencrypted fallback, in a release, a test mode or a bench mode, and a change that would lower any protection a transfer has is the principal's decision and is not made as a detail. **The keys are held by the two ends and never by [NeurOne](GLOSSARY.md#neurone):** transport encryption must not give NeurOne access to UHDR (`CLAUDE.md` §5.1), and the key rules of `CLAUDE.md` §5 are unchanged. Cryptographic code follows `CLAUDE.md` §22 ([Rust](GLOSSARY.md#rust), once, in `common/npps-core`).

**The mechanism.** Every row of the hub's GATT table that carries a protocol, a session, a log, user data or an identifier has `NP_GATT_PROP_ENC`: the stack
refuses access at the permission, and `np_gatt_server.c` refuses it again against the link state the stack reports (`np_gatt_set_link_encrypted`), with
ATT 0x0F (Insufficient Encryption) for a read, a write, and no notification. The link state starts unencrypted and a disconnect clears it, so the refusal is
the default and the encrypted link is what must be shown. The state describes one link: the hub serves one central at a time, a second link
is refused, and while two are up neither is treated as encrypted (`np_gatt_on_connect`, `REQ-FWHUB-81` (d)). The platform glue should also configure the
stack for one concurrent connection. "Encrypted" is all the hub is told: whether the pairing behind the key was authenticated
(passkey or numeric comparison, not Just Works) is not checked, and by the ruling of 2026-12-11 it need not be (`OI-SIMFW-72`;
`docs/human-input/oi-simfw-71-secure-channel-design.md` §15): authentication is the `OI-SIMFW-71` channel's, and [Bluetooth](GLOSSARY.md#bluetooth)
pairing stays LE Secure Connections Just Works, kept as defence in depth. An operation that needs authentication travels
inside a record of the channel's session, never as a bare GATT read or write taken because a session is live on the link: a
man in the middle of a Just Works pairing can relay the handshake, which it cannot read, and add its own write. Which
characteristics need the session is still open (`OI-SIMFW-72`). Until the session is built, link encryption is all these
rows have, and a central that pairs by Just Works passes it.

| Path | Direction | What it carries | Today | Not covered |
|---|---|---|---|---|
| BLE `PROTOCOL_UPLOAD` (0x0008) | app to hub | the signed protocol: a session | link encryption required, ATT 0x0F otherwise (`REQ-FWHUB-80`, `-81`); the signature is integrity and authenticity, not secrecy | payload encryption |
| BLE `UPLOAD_CHECK` (0x0018) | hub to app, read and notify | the [SHA-256](GLOSSARY.md#sha-256) of the protocol received and the verdict | link encryption required | payload encryption |
| BLE `SESSION_PROGRESS` (0x0019), `SESSION_HOLD` (0x001f) | hub to app, read and notify | where a person's session is, and why it is held | link encryption required | payload encryption |
| BLE `CVNS_FAULT_STATUS` (0x0014) | hub to app, read and notify | a cervical cardiac cutoff summary: user health data | link encryption required | payload encryption |
| BLE `ACTIVE_USER` (0x0016), `CVNS_REENABLE_CONFIRM` (0x0015) | app to hub, write | the active user's tag; the re-enable confirmation | link encryption required | payload encryption; for `ACTIVE_USER`, that the writer is a paired app (`REQ-FWHUB-107`, specified 2026-12-09, waits for the `OI-SIMFW-71` session): until then any central on an encrypted link can name any tag; for `CVNS_REENABLE_CONFIRM`, that the sender is the app whose protocol key signed the running session, or a physical action on the helmet (`REQ-FWHUB-138`, specified 2026-12-15, waits for the `OI-SIMFW-71` session and `OI-FWHUB-49`, or for `OI-FWHUB-42`): until then any central on an encrypted link can confirm a re-enable |
| BLE `CONSUMABLE_STATUS` (0x0007) | hub to app, read, notify and write | use counts and their reset | link encryption required | payload encryption |
| BLE `WARRANTY_TOKEN` (0x0010), `DEVICE_SERIAL` (0x0017), `HARDWARE_VERSION` (0x001c), `DEVICE_TIER` (0x001d) | hub to app, read | device identifiers and facts | link encryption required | payload encryption |
| BLE `UPLOAD_CHALLENGE` (0x0024) | hub to app, read | the one-time upload challenge: 16 random bytes, a credential for one upload (§4.2, `REQ-FWHUB-97`) | link encryption required, ATT 0x0F otherwise; each read issues a fresh challenge and replaces the last; a [TRNG](GLOSSARY.md#trng) failure answers `NP_ATT_APP_UNAVAILABLE` and leaves none | payload encryption |
| BLE `PAUSE_LIMIT` (0x001b), `PPX_CONFIG` (0x001e), `PPX_SENSITIVITY` (0x0020), `CARDIAC_SENSITIVITY` (0x0021) | both | configuration | link encryption required | payload encryption |
| BLE `STEALTH` (0x0022) | both | whether the wearer has hidden the indicators (a fact about the person, §5.5a) | link encryption required (`REQ-FWHUB-86` (c)) | payload encryption |
| BLE `CHAR_WINDOW` (0x0023) | hub to app, read | whether this helmet's characterisation window has ended: the programme id and one byte (the [warranty owner](GLOSSARY.md#warranty-owner)'s, SHDR-class; nothing of a user) | link encryption required (`REQ-FWHUB-99` (c)); readable by any central that has encrypted the link, as `WARRANTY_TOKEN` is (`OI-PRIV-33` (NP-PRIV-ANALYSIS-004)) | payload encryption |
| BLE `PREDICTED_FAULTS` (0x0025) | hub to app, read; the write only names the page to read | the faults the fleet predicts for this helmet, and for a module not fitted now its [UID](GLOSSARY.md#uid) (§6.14; SHDR-class, nothing of a user) | link encryption required (`REQ-FWHUB-150` (d)); readable by any central that has encrypted the link, as `CHAR_WINDOW` is. No write over this row changes the set: a list is taken only in the admin pairing's session of the secure channel, which is not built (`OI-SIMFW-71`) | payload encryption |
| BLE `SESSION_STOP` (0x000f), `SESSION_PAUSE` panic (0x001a, code 0x03) | app to hub, write | one command byte | **not encrypted, on purpose**: a stop or a panic that a failed pairing could refuse does not stop (`REQ-FWHUB-81` (c), `OI-SIMFW-73`); on an unencrypted link each answers OK whatever came of it, so its answer says nothing of the wearer's session (`REQ-FWHUB-81` (f), `OI-PRIV-72`); they stay open, and pause does not (the principal, 2026-11-23, `OI-PRIV-24` Q1) | link and payload |
| BLE `SESSION_PAUSE` pause (0x01) and resume (0x02) | app to hub, write | one command byte; a resume **restarts stimulation**, and a pause is its pair | link encryption required, ATT 0x0F otherwise, refused before any handler and whatever holds the session (`REQ-FWHUB-81` (e), `OI-PRIV-24` (NP-PRIV-ANALYSIS-004)); the row itself stays open for panic. **Encrypted is not authenticated:** a central that pairs by Just Works can still resume (`OI-SIMFW-72`) | payload encryption; an authenticated link for a detector hold (`OI-PRIV-24` (NP-PRIV-ANALYSIS-004)) |
| BLE `PROTOCOL_UPLOAD` (0x0008), reset blob (§4.7) | app to hub | the warranty owner's signed factory-reset command | link encryption required, as for a descriptor; the verifier also refuses a blob the mailbox did not record as delivered over the encrypted BLE link, so a reset over USB-C CDC, or a frame mixing the two, is refused (`NP_HUB_ERR_TRANSPORT_REFUSED`, §4.7.4 step 3, `REQ-FWHUB-102` (c)) until USB-C carries payload encryption. Built; no hub accepts one yet (no admin pairing entry, §4.7.3) | payload encryption |
| BLE `PROTOCOL_UPLOAD` (0x0008), token blob (§4.8) | app to hub | the warranty owner's signed new-token command, naming the helmet's current [warranty token](GLOSSARY.md#warranty-token) | link encryption required, as for a descriptor; the verifier refuses a blob the mailbox did not record as delivered over the encrypted BLE link (`NP_HUB_ERR_TRANSPORT_REFUSED`, §4.8.4 step 3, `REQ-FWHUB-110` (c)) until USB-C carries payload encryption. Built; no hub accepts one yet (no admin pairing entry, §4.7.3) | payload encryption |
| BLE `PROTOCOL_UPLOAD` (0x0008), profile blob (§4.9) | app to hub | a person's profile id and their credential after the phone's stage, to open that profile on this helmet; or a close | link encryption required, as for a descriptor; the verifier refuses a blob the mailbox did not record as delivered over the encrypted BLE link (`NP_HUB_ERR_TRANSPORT_REFUSED`, §4.9.4 step 3, `REQ-FWHUB-139` (b)) until USB-C carries payload encryption. Built | payload encryption |
| USB-C CDC protocol upload (`np_transport_feed` from the CDC RX task) | app to hub | the same signed protocol | **none**: USB-C has no link-layer encryption, and the CDC driver is a platform seam not built in this tree. **Refused today for want of a challenge** (`REQ-FWHUB-97`): CDC has no request and response path in this tree, so an app on USB-C cannot read the one-time upload challenge, and a descriptor taken from the mailbox without it is refused (`NP_HUB_ERR_CHALLENGE`). Fail closed, and a known gap, not a conformant path: a CDC read of the challenge is owed with the CDC driver and its payload encryption (`OI-SIMFW-62`, `OI-SIMFW-71`) | link and payload: **not covered**; the challenge read over CDC |
| Download: [EDF+](GLOSSARY.md#edf) and parameter logs (`EDF_REQUEST`, 0x0009) | hub to app | session recordings: user health data | **no path exists**: the hub has an EDF writer and its anonymisation gate (`firmware/edf`) and publishes no characteristic and no CDC reply for it | everything, when it is built (`OI-SIMFW-71`) |
| OTA (`OTA_COMMAND`, `OTA_STATUS`) | app to hub | a firmware image | **no transfer path exists**: `firmware/ota` is the staging and swap record, and the bootloader verifies the image's [Ed25519](GLOSSARY.md#ed25519) signature (authenticity, not secrecy) and refuses a signed version below the rollback floor (`REQ-SW02-15`) | the transfer, link and payload (`OI-SIMFW-71`) |
| USB DFU 1.1 recovery (`firmware/bootloader/src/np_dfu.c`, added by OI-PRIV-32 (NP-PRIV-ANALYSIS-004)) | host to bootloader, over USB-C | a firmware image | **built, and not encrypted.** Each `DFU_DNLOAD` block is written to Scratch as received, in plaintext; at the manifest step the whole image is SHA-256 and Ed25519 verified, and checked against the rollback floor, before any byte is written to a bank (`REQ-SW02-15`). The floor is stored in the eMMC's [RPMB](GLOSSARY.md#rpmb) (the principal, 2026-11-23), by an authenticated store (`REQ-SW02-16`, NP-SW-001); its nonce entropy source (`OI-SW02-03`) and its MAC (`no_std` [Rust](GLOSSARY.md#rust) from `common/npps-boot`, `OI-SW02-01`) are built, and until its RPMB key is built the device build refuses every DFU image. The signature is integrity and authenticity, not secrecy | link and payload: **not covered, by a recorded exception** (the principal, 2026-11-23; `CLAUDE.md` §23). Conditions: DFU stays download only (no `DFU_UPLOAD` handler is ever added); every image passes the Ed25519 check and the rollback floor before any bank write; nothing but a signed firmware image ever travels over it; revisited when the `OI-SIMFW-71` secure channel exists or firmware secrecy becomes a requirement (`docs/human-input/oi-priv-32-firmware-rollback-floor-and-dfu.md` §8) |
| Calibration, [zone module](GLOSSARY.md#zone-module) status, SHDR upload status, session state and status, [HRV](GLOSSARY.md#hrv), pacer, impedance result, socket map, firmware version, CVNS pad status | either | various | **not published by the hub** (the table holds only what the hub produces); when one is, the host test fails unless it requires an encrypted link or is named as an exception | whatever is published |
| Wi-Fi: pairing, protocol upload, reset blob, and every download | either | anything the BLE and USB-C paths carry | **no path exists**: the hub [PCB](GLOSSARY.md#pcb) carries a [Wi-Fi 6](GLOSSARY.md#wi-fi-6) module (`docs/reference/hardware-detail.md` §4.1), and no firmware drives it, no processor is named for it, and the mailbox has no Wi-Fi source (`np_transport_src_t`) | everything, when it is built (`OI-FWHUB-43`) |
| System Health Data Record (SHDR) from hub to fleet | hub, via the app, to the [fleet database](GLOSSARY.md#fleet-database) | device condition | the record's format is §6.12 (Rev 155), and `np_shdr_record_build()` writes it; the hub side of the transfer (the hub to the app) does not exist; the app to the fleet leg is not audited here | not audited |

**What this says about the apps.** A central's operating system pairs when the hub's permission demands it, and no app code reads the link's
encryption state or the pairing method (`OI-SIMFW-72`): no central exposes it. What the Compose app does instead (`REQ-SW03-31`, NP-SW-001; `OI-PRIV-16`)
is hold the protocol upload until a read of `DEVICE_SERIAL` has succeeded on the same link, and report a write the link refuses to its hub manager.
That read is refused by a genuine hub unless the link is encrypted, so the app no longer writes a protocol to a hub that has not encrypted the link, or to
a peer that cannot answer the read. **It is not a check of the link and not authentication of the peer:** a peripheral that publishes the same
characteristic without demanding encryption answers the read in the clear and is then written the protocol. The table's "Not covered" column is unchanged.

**Who may read the warranty token (`OI-PRIV-33` (NP-PRIV-ANALYSIS-004), open).** An encrypted link is not the warranty owner's link. `WARRANTY_TOKEN`
(0x0010) is served to any central that has encrypted the link, and a Just Works pairing needs no secret (`OI-SIMFW-72`), so a patient's or a borrower's
phone on a clinic helmet reads the clinic's token: the one value that links the helmet's fleet records to its [warranty registration](GLOSSARY.md#warranty-registration) (`NP-FW-EMMC-002`
§A.1, §A.4). The hub has no notion of an owner's link to restrict it to; which mechanism should, and what the token is to be once one exists, is a
decision owed (`docs/human-input/oi-priv-33-warranty-token-release.md`). What the app does meanwhile: it stores a hub-delivered token only for a
helmet whose warranty owner has consented on that install (`REQ-SHDR-08` (e)). That limits where an honest app keeps the token, not who can read it.

### 2.6 The pairing table of the secure channel (`OI-SIMFW-71`; `REQ-FWHUB-94`, `REQ-FWHUB-95`, `REQ-FWHUB-96`, `REQ-FWHUB-103`)

> **Built 100 (2026-11-29): the table only.** The `OI-SIMFW-71` secure channel is not built: not the
> [SPAKE2](GLOSSARY.md#spake2) pairing on the printed code, not the Noise IK handshake, not the record layer (they wait on conditions of
> their own: three Noise crates were checked for `no_std` on 2026-12-11 and two passed, `snow` and `clatter`, which of them stage 3 takes being decided when it is built, `NP-SIM-FW-001` §38.4, ruling Q6; the rear-toggle pairing action is conditional, Q3).
> **No wire path adds an entry**, so on a device the table stays empty and nothing trusts an entry. §2.5's rows are
> unchanged.

The hub keeps a list of the apps paired with it, each with a role (`docs/human-input/oi-simfw-71-secure-channel-design.md`
§4.2, §7, §14 Q8 and its addendum of 2026-11-26; §4.7.3 here). `np_pairing_table.c`, `np_pairing_table.h`.

| Part | What is built | Source |
|---|---|---|
| Entry | a role (admin or user), the app's [X25519](GLOSSARY.md#x25519) static public key (32 B), the app's Ed25519 protocol-signing public key (32 B, every entry; Rev 161, `OI-FWHUB-49`) and, for the admin only, an Ed25519 signing public key for the factory reset (32 B). Neither signing key is ever one of small order (`REQ-FWHUB-94` (f), (g)). A protocol key may not be the admin's reset key or another entry's protocol key, so one key signs one kind of message for one app (`REQ-FWHUB-94` (g)). The X25519 key is the only identity the hub has for an app, so it is what "the same app" means: re-pairing an app that presents the same key replaces its entry | design §4.2; §4.7.3 |
| Capacity | `NP_PAIRING_CAPACITY` = 8 entries; a full table refuses a new app. A choice with no derivation (`UC-232`, range 4 to 16) | design §4.2, §13, §14 |
| Admin | at most one. It is the warranty owner's pairing, and its Ed25519 key is the one a factory-reset blob's `signer_key` must equal (§4.7.4 step 4), and a new-token blob's (§4.8.4 step 4). A second admin is refused while one is paired, so replacing the admin with another app takes the admin removing itself or a physical reset | §14 Q8, addendum; §4.7.3 |
| Re-pairing | replaces the app's entry in place: its role and, for the admin, its signing key. An admin key that was replaced no longer matches | §14 Q8; §4.7.3 |
| Removal | the admin may remove any entry, itself included; a user only itself; an app not in the table nothing. The requester is the X25519 key of the app on the session, once the handshake exists to authenticate one | §14 Q8 |
| Physical reset | `np_pairing_clear_all()` removes every entry and writes an empty record, over an unreadable one too (an erase is not a weakening, `CLAUDE.md` §5.1). A hold of the rear toggle calls it, and clears nothing else (`REQ-FWHUB-103`, below); **no toggle pin is named yet**, so on a device nothing calls it | §14 Q8; the user, 2026-12-01 |
| Lookup | `np_pairing_is_admin_signing_key()` for the reset verifier (§4.7.4 step 4) and the new-token verifier (§4.8.4 step 4): true only for the admin entry's Ed25519 key in a trusted table, by a comparison with no early exit; false with no admin, an untrusted table, a NULL key, or a key of small order (the all-zero key among them; `REQ-FWHUB-96` (d)). Also `np_pairing_get_admin()` and `np_pairing_list()` | §4.7.4 |
| Add | `np_pairing_add()`, internal: for pairing stage 2, which is not built. Only the host tests call it | design §4.2 |

**Persistence and failing closed.** The table is one `REPLICATED` Config record, `NP_CFG_FILE_PAIRING` (`ra/` and
`rb/pairing.rec`, 780 B: version 2, count, two reserved bytes, then eight 97-byte slots; version 1 had 65-byte slots with no protocol key, and is refused, `REQ-FWHUB-94` (g)), replaced whole on each
change, so a power loss leaves the old table or the new one. It is one record, not one per entry, because a change
(a re-pairing that moves the admin role, a removal) must land whole; eight X25519 keys alone fill the store's 256-byte
limit, so `np_cfg_store` admits this file up to its table limit, as it does the two module-usage tables. It holds
public keys and roles, nothing about a person (`CLAUDE.md` §5.1) and no secret. Loaded at bring-up after the Config
store is bound (`np_hub_control_main.c`). **An absent record is an empty table. A record that cannot be read, or that
fails any content check** (version, count, reserved bytes, a role that is neither, an all-zero key, an admin signing key of small order, a signing key on a
user or none on the admin, one app in two entries, two admins, a byte in an unused slot), **leaves the table
untrusted:** no key matches, list and get-admin refuse, and no add or remove is made until a later load succeeds. A
write the store refuses leaves it untrusted too, because a failed replicated write may have landed one copy. Before any
add or remove the record is read again and must hold the table the hub holds, or the change is refused: the store
reports an unmounted Config partition as an absent record (`np_cfg_store.c`), so without this a table that loaded
empty before Config could be mounted (no block device is bound yet, #340) could be written over entries a later mount
shows.

**A factory reset needs no step of its own.** The record lives in Config, which R-7 zeroes; R-10 formats Config and
writes only the salt, the warranty token and the defaults (`NP-FW-EMMC-002` §B.3), so after the reset the record is
absent and the table loads empty, and the old owner's key signs no reset. Between R-7 and R-10 the store is unmounted,
so nothing can be added. `np_cfg_store_tests` shows this on the real store and medium (`REQ-FWHUB-96` (c)). The design's
§7 proposed a reset that also clears the table and makes a new hub key pair; the clear is this, and the hub key pair
belongs to the channel, which is not built.

**The physical pairing reset (`REQ-FWHUB-103`; the user, 2026-12-01).** Ruling Q8's "physical reset" is a reset of
its own that clears the pairings and keeps everything else, not the factory reset: the user chose it on 2026-12-01 for
a lost admin phone, or a hub handed to a new owner, without erasing anyone's data. **Holding the [control hub](GLOSSARY.md#control-hub)'s rear
toggle for `NP_PAIRING_RESET_HOLD_MS` (10 s, `UC-245`) calls `np_pairing_clear_all()`**, and nothing else is written:
users' data, the stored settings and every other Config record stay. `np_pairing_reset.c`, `np_pairing_reset.h`.

| Rule | What is built |
|---|---|
| The hold | a press read at every poll for 10 s clears the table, once; any released reading, or a poll with no reading, ends the hold, so a shorter or broken hold clears nothing |
| One per press | holding on clears nothing more until a released reading |
| Armed after a release | the reset is armed only once a released reading has been seen since boot, so a toggle held, stuck or latched at power-on clears nothing, at that boot or a later one, until it is released |
| A refused clear | leaves the table untrusted (above) and is not retried until the next press |
| The toggle | read through `np_rear_toggle_t`, bound at bring-up. Its electrical function is not established (`docs/reference/hardware-detail.md` §4.1 says only "single rear toggle"; `OI-FWHUB-42` (1)), so no pin is named and the hub binds `NP_REAR_TOGGLE_NONE`, which never has a reading: **on a device nothing triggers the reset** until the board binds a reader |
| The task | `task_protocol_rx`, the table's one task: its mailbox wait times out every `NP_PAIRING_RESET_POLL_MS` (100 ms, `UC-246`) and it samples the toggle between takes, so every table call stays on one task |

Anyone holding the hub can clear its pairings and then pair as the new admin. The design already accepts that for
pairing itself, which a physical action at the hub opens (design §3, §4.1); what an admin can do with the hub's data is
unchanged, since an admin pairing is not consent to read any person's data (ruling Q8). The 3 s hold that opens pairing
(ruling Q3, conditional) is not built; when it is, a hold released between 3 s and 10 s opens pairing and a hold that
reaches 10 s clears the table. Nothing tells the person that the clear happened (no indicator is assigned to it).

**Not built, and owed:** the rear toggle's pin and reader (the EE, once the toggle's function is established) and an
indication that the pairings were cleared; pairing stage 2, which calls `np_pairing_add()` and decides the role of each
new pairing; the session handshake that gives a removal its authenticated requester; and the warranty-token release
that `OI-PRIV-33` may tie to the admin role; and the binding of `ACTIVE_USER` writes to a paired app on a session
(`REQ-FWHUB-107`), which needs the handshake to say who is writing; and the binding of `CVNS_REENABLE_CONFIRM` to the
pairing whose protocol key signed the running session (`REQ-FWHUB-138` (a)), which needs the handshake and the per-app keys
(`OI-FWHUB-49`). Every call is made from `task_protocol_rx` (not reentrant): the reset
verifier (§4.7.4), the new-token verifier (§4.8.4) and the physical reset; the channel's build will name its own task and, if it is another, add a lock.

## 3. Module registry

### 3.1 The slot table

The registry (`src/np_module_registry.c`) is a flat array of `np_mod_entry_t`, one per slot,
`NP_HUB_SLOT_MAX` = 19 entries. Each present entry carries the module type and four function
pointers: `init`, `control`, `telemetry`, `shutdown`.

| Slot | Name | Status | Driver |
|---|---|---|---|
| 0–4 | `NP_HUB_SLOT_ZONE_0..4` | **RETIRED** — see §3.3 | `np_mod_pbm` |
| 5 | `EEG` | fixed hardware, always present | `np_mod_eeg` (§8.2) |
| 6 | `AUDIO` | fixed hardware | `np_mod_audio` (§8.5) |
| 7 | `VISUAL` | Hall + [IR](GLOSSARY.md#ir) detected | `np_mod_visual` (§8.6) |
| 8 | `VNS_HRV` | accessory-port impedance | `np_mod_vns` (§8.4) |
| 9 | `INTRANASAL` | optical code + pogo | `np_mod_intranasal` (§8.7) |
| 10 | `CVNS` | [accessory port](GLOSSARY.md#accessory-port) ([T2](GLOSSARY.md#t2)) | `np_mod_cvns` (§8.8) |
| 11–16 | `QEEG`, `TMS`, `PBM_1170NM`, `CLIN_TACS`, `HD_TDCS`, `VIBROTACTILE` | **stubs** | `np_mod_t2_stubs` (§8.9) |
| 17 | `BES_TACS` | shares the stim driver | `np_mod_stim` (§8.3) |
| 18 | `TDCS` | shares the stim driver | `np_mod_stim` (§8.3) |

**Why slots 0–4 are retained though retired.** Deleting them would shift every slot number above
them, and a slot number is not just an array index: it is the bit position of the corresponding
`NP_SAFETY_EN_*` enable, and enable-bit position **is** the safety MCU's charge-monitor channel index
into `current_ua[]` and `s_charge_nc[]`. That index is Class C. A renumbering on the Class B side
would silently re-aim a Class C charge accumulator. `REQ-FWHUB-07`: **slot numbers are append-only
and must never be reused or compacted.** The same rule governs enable bits 1–4, which are reserved
and not reused, and which the safety MCU strips via `NP_SAFETY_EN_ALL_MASK` as defence in depth
against a future authoring error.

**Why `BES_TACS` and `TDCS` are two slots on one driver.** They share the stimulation [DAC](GLOSSARY.md#dac) and the
driver file, but the safety MCU gates them on **separate** enable bits and they carry different
parameter structs. One slot would have made the gate coarser than the hardware.

### 3.2 Probe, scan and rescan

`np_mod_reg_scan()` walks `k_slot_probes[]`, calls each slot's `detect()`, and on
`NP_HUB_OK` installs the four control pointers and calls `init()`. A slot may resolve to more than
one type — the PBM entry serves both `NP_MOD_PBM_BASE` and `NP_MOD_PBM_SMART` — so `detect()` returns
the type it actually found and the registry stores it.

**The scan writes no SHDR record of its own** (Rev 7, `OI-FWHUB-05`). Until Rev 7 every zone-slot
probe emitted a "zone auth" record through an `np_mod_reg_shdr_cb_t` callback. Those slots are
retired, and on Rev 3 hardware their probe reads a ZONE_ID resistor ladder that does not exist
(`np_pbm_hal_adc_read_zone_id()`, *"retained only to keep the host-test build linking"*). The stub
classified all five as present, so every boot sent SHDR five authentication **passes** for modules
nobody plugged in. The callback and its parameter are removed rather than left pointing at nothing.

**Nothing follows the socket lattice instead, because nothing on the lattice is authenticated.**
A tile is identified by its [UID](GLOSSARY.md#uid) in the `np_module_map` inventory, not by a pass/fail challenge, so
there is no result to log. A per-socket inventory record in SHDR would be a **new SHDR field**, and
that is a CLAUDE.md §5.1 classification question (which socket a tile sits in can show how the
headset is fitted), not a logging detail. It belongs with the other socket-path telemetry in
`OI-FWHUB-10`. **(Rev 15: answered.** The principal ruled occupancy and tile kind SHDR-class, written
only by the idle pass over every occupied socket, with no UID: `0x87`, §6.8.) Accessories that do authenticate, the intranasal probe and the cervical VNS cuff,
write `np_log_shdr_zone_auth()` from their own `init()`. **(Rev 75, `OI-PRIV-38` (NP-PRIV-ANALYSIS-004) part 3,
`REQ-NASAL-16`.)** The `0x83` record is tag, slot, module type and pass: four bytes, the same for a pass
and a fail, and **no session count**. One record per insertion of the intranasal probe is one per
intranasal session, so a count in it made a per-session timeline of that modality, the shape F14
forbids for tiles. `init()` runs only after `detect()` has required authentication, so its failure
branch could not report a sleeve that fails; `np_mod_intranasal_detect()` now writes that failure,
once per insertion and not once per poll (D-30). *Residual, not closed by this:* the records still sit
in order among the session-open records, which carry the count, so their position places an insertion
between two sessions. Whether the record becomes a lifetime total instead is a question for the
principal (`docs/human-input/oi-priv-38-map3-journal-and-insertion-records.md`). **(Rev 81:
ruled by the principal 2026-11-23. The event stays as it is.** The time of an insertion is not the time of
use: a clinic fits a helmet for the day, and an accessory may not be used in the first session. The
zone-announce entry (`np_zone_announce.c`) drops its session count to the same shape.)

`np_mod_reg_rescan_slot()` re-probes one slot without a full rescan. `task_module_detect` calls it
for slots 7–18 while idle (§2.2). **(Rev 8, `OI-FWHUB-16`.** It was `np_mod_reg_rescan_zone()`, which
refused every slot ≥ `NP_HUB_ZONE_SLOT_COUNT`. The detect task discarded the refusal, so no
accessory attached after boot was ever registered.) The contract:

| Detect result vs. registry entry | Action | Returns |
|---|---|---|
| slot 0–4, or ≥ `NP_HUB_SLOT_MAX` | nothing — `detect()` is not called | `INVALID_ARG` |
| unchanged, absent | nothing | `NOT_PRESENT` |
| unchanged, present | nothing beyond `detect()` | `OK`, or `MOD_INIT` if its `init()` had failed |
| newly present | register; call `init()` | `OK` / `MOD_INIT` |
| removed | `shutdown()` if it was initialised; deregister | `NOT_PRESENT` |
| type changed | `shutdown()` the old occupant; `init()` the new one | `OK` / `MOD_INIT` |

**Why only on a change (D-30).** A rescan that re-ran `init()` every poll would write an SHDR auth
record twice a second for as long as the intranasal probe or cervical VNS unit stayed attached, since
both drivers write one from `init()` (§8.7, §8.8). It would also re-run ADS1299 self-calibration and
zero both stimulation channels' state (`np_mod_stim_init()` clears [BES](GLOSSARY.md#bes) and [tDCS](GLOSSARY.md#tdcs) together). **Only
`detect()` repeats** on an unchanged slot. A failed `init()` is **not retried** until the module is
removed and re-seated, which bounds the auth records a faulty accessory can write to one per
insertion. The entry fails closed meanwhile, because `np_mod_reg_get()` requires `initialized`.

**The fixed slots are harmless to rescan.** [EEG](GLOSSARY.md#eeg), audio, BES/tACS and tDCS always report present, so
a rescan of any of them calls only `detect()`. The loop still starts at `VISUAL`, so EEG (an ADS1299
ID read) and audio are not polled. `BES_TACS` and `TDCS` fall inside the loop and are no-ops.

**The retired zone slots are refused.** The parser rejects them as targets, so a re-probe could only
re-initialise a driver nothing can address. The boot scan still probes them; since Rev 7 it writes
no SHDR record for them (`OI-FWHUB-05`). `np_hub_zone_insert_cb()` used to be the only caller in 0–4.
It and `np_hub_zone_remove_cb()` had no caller, because `np_za_init()` is never called by the hub.
Rev 12 deletes both (`OI-FWHUB-18`). If the ZONE_ID path returns, it is wired to the socket
lattice, not to slots 0–4.

**Write order on a change.** `initialized` is cleared before any other field and set only after
`init()` succeeds, so a reader in `task_hub_control` gets `NULL`, not a half-written entry. That is
an ordering argument, not a lock. Since Rev 12 it is no longer the only protection: a rescan never
overlaps a session, because the session lease excludes it (§2.2).

Pinned by `np_module_registry_tests`, which links the production registry against per-slot driver
doubles: hot-plug on every accessory slot, 100 unchanged polls → one `init()`, removal → one
`shutdown()`, type change, failed-init no-retry, fixed-slot no-op, retired-slot refusal. Built with
`-DRESCAN_FN=np_mod_reg_rescan_zone` against the Rev 7 registry, it fails 120 checks.

### 3.3 The two registries that have never been joined

**This is the root of `OI-FWHUB-01` and it is worth stating structurally rather than as a symptom.**

There are two module inventories in this program and they do not know about each other:

| | `np_module_registry` (§3) | `np_module_map` (`NP-FW-NVRAM-001`) |
|---|---|---|
| Indexed by | **slot**, 0–18, fixed at compile time | **socket**, a UID auto-inventory over the 80-socket lattice |
| Holds | four function pointers per slot | `(socket:element)` addresses, element types, calibration |
| Populated by | `detect()` probes at boot | UID enumeration, persisted as the `"NPMP"` blob |
| Reachable from a command | yes — `dispatch_command()` calls `control()` | **no — nothing dispatches through it** |

The socket lattice replaced the five zone-module [FPC](GLOSSARY.md#fpc) slots as the cranial addressing scheme. The
**wire format** followed it (§4.3: `NP_PROTO_TARGET_SOCKET_MASK`), the **parser** followed it
(`np_protocol_socket_expand()` emits exactly the list `np_group_query_t` wants), and the **map**
followed it. The **dispatch path did not.** `dispatch_command()` still resolves a command through
`np_mod_reg_get(cmd->slot_id)`, and there are no socket-indexed entries to resolve.

So the PBM driver sits in slots the parser refuses, and the addressing the parser accepts reaches no
driver. Both halves fail closed, correctly and deliberately — the alternative to the drop would be
delivering an eleven-socket frontal-left command to whatever occupies slot 0, and a wrong-site dose
is not recoverable where a missed one is. What is missing is not a guard; it is the socket-indexed
dispatch registry itself. §5.6 states the consequence; `OI-FWHUB-01` owns it.

**Rev 2: joined — §3.4.** The table above still describes the two inventories; what changed is that
the right-hand column is now reachable from a command, through a third structure that sits beside
`np_module_registry` rather than inside it.

### 3.4 The socket dispatch registry (Rev 2, `OI-FWHUB-01`)

`src/np_socket_dispatch.c` holds one record per socket in the full 7-bit domain
(`NP_HEXMAP_MAX_SOCKETS`, 128) — active, module type, the params it was driven with, and its
auto-stop time. It has no FreeRTOS dependency and is host-tested by `np_socket_dispatch_tests`.
`dispatch_command()` sends every socket-addressed command here and every slot-addressed command to
`np_module_registry`; **neither falls through to the other** (`REQ-FWHUB-31`).

**Admission — every step all-or-nothing, in this order:**

| # | Gate | Refusal | Why it is all-or-nothing |
|---|---|---|---|
| 1 | `mod_type` is `NP_MOD_PBM_BASE` or `NP_MOD_PBM_SMART` | `INVALID_ARG` | nothing else occupies a lattice socket as a *driven* emitter; [tES](GLOSSARY.md#tes) and EEG sockets are not dispatched here (`REQ-FWHUB-33`) |
| 2 | the mask selects ≥ 1 socket | `INVALID_ARG` | — |
| 3 | **a stop (`params_len == 0`) is admitted here, unconditionally** | never | stopping is always safe; it is never gated on placement or power |
| 4 | `params_len` is exactly the struct its `mod_type` defines | `INVALID_ARG` | a short block is read past its end; a long one means producer and firmware disagree about the struct |
| 5 | the params light ≥ 1 emitter, and a smart `ch_mask` names no channel above bit 2 | `INVALID_ARG` | a drive that lights nothing would still enter UHDR as a delivered modality |
| 6 | **placement:** every socket holds every emitter the params light (`np_module_map_check_placement`, one requirement per socket × emitter) | `NOT_PRESENT` | driving the capable subset would dose fewer sites than the protocol named while UHDR recorded the protocol — the same rule `np_pbm_session_desc_expand()` states: *a missed dose is recoverable, a partially-honoured session is not* |
| 7 | **power:** `np_pbm_power_admit(cmd, current)` | `POWER_BUDGET` | §5.6 — the production definition refuses everything |
| 8 | drive each socket in ascending order; on any driver fault, stop every socket this command touched | `MOD_FAULT` | the rollback is what makes step 8 all-or-nothing too (`REQ-FWHUB-32`) |

A socket already driven by the *other* module type is stopped before it is re-driven — base and smart
tiles are reached through different hardware paths, and reprogramming one does not quiesce the other.
A socket re-driven with the same type is simply reprogrammed, and its stop time overwritten, which is
the slot path's semantics.

**The cranial enable is owned here, and is reference-counted by active sockets** (`REQ-FWHUB-34`).
`NP_SAFETY_EN_PBM_CRANIAL` is one bit for the whole lattice (`NP-HW-HUB-001` §7.2). It is requested
only after every socket of a command is configured, and released only when **no** socket remains
active — so one command's stop cannot cut the gate under another command's running sockets, which
would leave UHDR recording as delivered a dose the safety MCU had cut. **The exception is a stop that
fails:** firmware has then lost control of an emitter, so every socket is stopped and the bit released
at once, and the safety MCU's whole-lattice cut is what guarantees the emitter goes dark. (The slot
path's `np_mod_pbm_control()` drops the bit on every stop; that was only ever safe because the slot
path is unreachable.)

**The driver seam** is two functions added to `modules/np_mod_pbm.c` (registry idiom, declared in
`np_socket_dispatch.h`): `np_mod_pbm_socket_drive()` and `np_mod_pbm_socket_stop()`. Smart ([T1-C](GLOSSARY.md#t1-a-t1-b-t1-c-t2-d))
tiles use the same `np_pbm_drive` register sequence as the slot path with the socket index as the
address, which the [HAL](GLOSSARY.md#hal) tunnels through the socket's cluster controller (`NP-HW-HUB-001` §9.2). Base
(T1-A) tiles have no on-module MCU; their [PWM](GLOSSARY.md#pwm) comes from the cluster controller through a new platform
seam, `np_mod_pbm_hal_socket_pwm_set()` (`OI-PBM-HAL-04`; SW-02 census 97 → 98). Neither touches the
safety enable.

**What this registry does not do yet** — each raised, none silently absorbed: ~~per-socket telemetry and
dose metering (`OI-FWHUB-10`)~~ (Rev 15: done by the driver and `np_pbm_socket_telem.c`, §6.8), commanding the per-cluster Class B gate (`OI-FWHUB-11`), and anything
on hardware at all, since every seam beneath it is a platform trap.

---

## 4. Session descriptor wire format

This section is the specification `common/lib/hubCompiler.ts` compiles against. Where the two
disagree, **this section and `np_protocol.c` are the same artifact seen twice**, and the compiler is
wrong (`REQ-FWHUB-08`).

### 4.1 Blob layout

```
┌────────────────────┬──────────────────────────────┬──────────────────────┐
│ np_proto_header_t  │ command body (cmd_count cmds)│ Ed25519 sig (64 B)   │
└────────────────────┴──────────────────────────────┴──────────────────────┘
                     └──────── signed region ───────┘
  signature = Ed25519 over SHA-256(buf[0 .. len - NP_HUB_PROTO_SIG_LEN - 1])
```

**The signature covers the SHA-256 of the signed region, not the region itself** (Rev 129, `OI-FWHUB-48`).
The hub checks it over that digest at load (`REQ-FWHUB-76`), and the safety MCU, which is handed only the digest and the
signature, checks it again at session start (§7.3, `REQ-FWHUB-18`); a signature over the raw region could not verify at
the MCU. The app's compiler signs the digest (`HubDescriptorCompiler.signedMessage`).

Each command in the body is:

```
[np_proto_cmd_hdr_t] [target_len bytes] [params_len bytes]
```

Constants (`np_hub_config.h`): magic `NP_HUB_PROTO_MAGIC` = `0x4E504850` (`"NPHP"`); version
`NP_HUB_PROTO_VERSION` = 4; [UUID](GLOSSARY.md#uuid) 16 B; serial 32 B ASCII; upload challenge 16 B; signature 64 B; at most
`NP_HUB_PROTO_CMD_MAX` = 64 commands; at most `NP_HUB_PROTO_PARAMS_MAX` = 64 params bytes per
command; target block at most `NP_HUB_PROTO_TARGET_MAX` = 16 B.

### 4.2 Header

The header carries the magic, the version, the 16-byte session UUID (which is the UHDR key for this
session's records), the 32-byte device serial, `compiled_at_unix`, and `cmd_count`. It is 123 bytes: bytes
64 to 67 are `hardware_version` (offset 64, one byte, 1 to 15) and three reserved bytes (offsets 65 to 67) that are
zero, offsets 68 to 106 are the 39-byte wavelength-rules stamp, and the last 16 (offsets 107 to 122) are the one-time
upload challenge (v4, below).

**The wavelength-rules stamp is the rules the descriptor was compiled under** (`SWR-HV-03`, `NP-NPPS-REF-001`
§7a.1, `OI-WRV-01`): one origin byte (0 not stated, 1 a [NeurOne](GLOSSARY.md#neurone) release, 2 an owner set), the release major and
minor, then 36 bytes of windows (three channels of nominal, minimum and maximum as little-endian `u32` counts of
0.1 pm, twelve zero bytes for a channel with no rule). It is in the signed region, so an edit after signing fails
the signature check, and it is **not** in the protocol's content hash, so a rules change never changes a
protocol's identity (`SWR-HV-01`). The hub does not look the release up and does not read the windows: it keeps the
39 bytes in the session descriptor for the session record (`REQ-FWHUB-83`). It refuses, as a malformed descriptor
(`NP_HUB_ERR_INVALID_ARG`), a stamp whose shape no writer produces: an origin above 2, or origin 0 (which states
nothing) with any non-zero byte after it. The compiler writes origin 1 or 2 always, because it always knows the
rules it used; origin 0 is for a writer that cannot state them.

**The hardware version is the layout the descriptor was compiled for** (`SWR-HV-08`). The compiler stamps
the version of the helmet the protocol is authored for, and the stamp is in the signed region, so an edit
after signing fails the signature check. A socket address names a place only on a given layout, which is why
the stamp exists. The hub reads it at parse and keeps it in the session descriptor; comparing it with the
helmet's own version, taken from the safety MCU (`np_safety_spi_get_hardware_version()`), is the load
step's, beside the tier check (§5.2, *Rev 26*). A stamp outside 1 to 15 (a nibble of the tier byte,
`UC-080`) or a non-zero reserved byte is a malformed descriptor and is refused with `NP_HUB_ERR_INVALID_ARG`
(`REQ-FWHUB-61`).

**The serial is a replay guard, not an identifier.** A descriptor signed for one device is refused
by every other (`NP_HUB_ERR_WRONG_DEVICE`). Without it, a validly-signed protocol captured from one
headset would run on any headset.

**The guard fails closed** (`REQ-FWHUB-90`). A helmet that cannot read its own serial, or reads back
all zero, refuses every descriptor with `NP_HUB_ERR_SERIAL_UNKNOWN` (-44, reason 44): it cannot show
that the descriptor was signed for it. It is not `WRONG_DEVICE`, because the descriptor is not known to
be for another helmet; this helmet does not know which helmet it is, and sending again does not help
(the principal, 2026-11-24, `OI-PRIV-31`). A provisioned helmet given a serial-less descriptor still
answers `WRONG_DEVICE`. All zero is also what a compiler writes when it has no serial, so a zero stored
serial would otherwise accept every serial-less descriptor. Before `OI-PRIV-31`
(NP-PRIV-ANALYSIS-004) both cases skipped the comparison. **The guard is cross-device only.** It does
not stop a descriptor captured from this helmet being loaded on this helmet again: the header has
no counter, and `compiled_at_unix` is copied for the session record and never checked (the hub has no
[RTC](GLOSSARY.md#rtc) backup, CLAUDE.md §4.5). The one-time upload challenge, below, is what refuses that copy.

**The one-time upload challenge refuses a copy sent again** (`REQ-FWHUB-97`; the principal, 2026-11-23,
option A, `OI-PRIV-31` (NP-PRIV-ANALYSIS-004); built on the principal's instruction of 2026-11-29, ahead of
`OI-SIMFW-62`, whose payload encryption will be a later version bump). Before each upload the app reads
`UPLOAD_CHALLENGE` (0x0024, read, 16 B, `NP_GATT_PROP_ENC`) on the link, and the compiler writes the value
into the header's last 16 bytes, inside the signed region. Its rules (`np_upload_challenge.c`):

- **One outstanding, from the TRNG.** Each read draws 16 bytes from the hub's TRNG seam
  (`np_warranty_hal_trng_generate()`, the one TRNG driver the hub has) and replaces any earlier challenge. A draw that
  fails, or whose bytes are all the same (a stuck source; all zero is also what a compiler writes for "no challenge"),
  issues nothing, discards the earlier one, and the read answers `NP_ATT_APP_UNAVAILABLE`: every upload is then refused
  until a read succeeds (fail closed).
- **Used once, at the take.** Taking any blob from the transport mailbox (`np_transport_take()`, and so `np_hal_proto_queue_receive()`, inside the
  mailbox's critical section) consumes the current challenge, whatever the blob's kind, size or outcome, so a refused
  upload cannot be retried with the same challenge and one challenge never serves two blobs. A wake with no blob
  consumes nothing.
- **Checked after the signature and the serial.** `np_protocol_verify_and_parse()` refuses, with `NP_HUB_ERR_CHALLENGE`
  (-45, reason 45), a descriptor whose challenge is not the one consumed with it, or any descriptor when none was
  outstanding (§4.4). A forged blob or one for another helmet is refused for that first.
- **RAM only, discarded at disconnect and at boot.** Nothing is written to storage: no flash wear, and no record of when
  the person uploaded (CLAUDE.md §5). `np_gatt_on_disconnect()` and bring-up clear it; a blob completed on a link that
  went down and taken after it finds none and is refused.
- **16 bytes:** an uploader that has not read the challenge guesses it at 2⁻¹²⁸ per upload, the strength
  `NIST SP 800-57 Part 1` assigns to AES-128 (§4.7.1; checking that citation belongs to `OI-EMMC2-02`).

**It gates uploads, never a repeat run** (the principal, 2026-11-23, brief §1a). The helmet runs the last uploaded
protocol repeatedly with no other device or app involved. The check lives in the upload path only
(`task_protocol_rx` → `np_runner_load()` → `np_protocol_verify_and_parse()`, which take the challenge consumed at the
take). No repeat-run path exists in the firmware (`NP_PROTO_FLAG_AUTONOMOUS` is read by nothing); when one is built it
must not pass a taken challenge or call `np_runner_load()`, and if it re-verifies the stored descriptor it does so
without this check (the serial guard, which reads only the helmet's own serial, is compatible). The wearer can reload
any protocol at any time: the app signs it afresh for that upload, so only a re-sent copy fails. **A descriptor can no
longer be signed ahead of time for a later upload**, which would reopen the decision (brief §4). **USB-C CDC** cannot
read a challenge in this tree, so a CDC upload is refused (§2.5, a known gap). The factory-reset blob (§4.7) uses the
same challenge, unchanged.

**How the app learns it (`OI-AND-WIRE-02`).** The hub publishes it as the `DEVICE_SERIAL` GATT
characteristic (`0x0017`, READ, 32 B), served from `np_proto_hal_get_device_serial()`, the same
seam `np_protocol_verify_and_parse()` compares against, so the value read is the value checked. The
row carries `NP_GATT_PROP_ENC`, which the platform must enforce: a stable hardware serial readable by
any central in range would be a tracking identifier, and the replay guard needs no secrecy from the
paired phone, only from passers-by. The app keeps it in memory for the link and never persists,
uploads or displays it. A hub whose HAL cannot produce it answers `NP_ATT_APP_UNAVAILABLE`, never a
zero serial.

### 4.3 The target block

`target_kind` (`np_proto_target_kind_t`) selects how the variable-length target block is read.

| Kind | `target_len` | `slot_id` | Meaning |
|---|---|---|---|
| `NP_PROTO_TARGET_SLOT` | 0 | a valid slot in `[5, 18]` | dispatch to that fixed slot |
| `NP_PROTO_TARGET_SOCKET_MASK` | `NP_HUB_SOCKET_MASK_BYTES` = 16 | `NP_HUB_SLOT_NONE` (`0xFF`) | a 128-bit socket bitmap |

Three properties of the socket bitmap are decisions, not encodings, and §4.3 is where they are of
record:

1. **A bitmap, not an address list, because zone membership is inclusive.** A socket may belong to
   more than one zone — the ten midline sockets are in *both* hemisphere zones of their lobe — so a
   protocol naming "Frontal Left" and "Frontal Right" names sockets 1, 5 and 13 twice. In a list
   that is two entries and **two drives of the same emitter: double J/cm² on a real PBM protocol**.
   In a bitmap the duplicate is not expressible. The dedup guarantee stops being something every
   producer must remember.
2. **Sized to 128 bits, not 80.** 128 is the full 7-bit socket domain (`NP_HEXMAP_MAX_SOCKETS`). The
   wire format must not need a revision when a later shell wires more of the domain it already
   addresses.
3. **Bit position is index space, not a socket number.** Bit 0 selects socket 1. Socket numbers are
   1-based project-wide (`docs/np_hex_zm_001.md` §3.3); this bitmap is the exemption, and the
   exemption is what makes the sizing work — mapping sockets 1…128 onto bits 1…128 needs a 129th bit,
   i.e. a 17th byte, or a lattice capped at 127. Producers convert once
   (`hubCompiler.socketBitmap`, `NPSocketMask`); consumers add the base back before a socket number
   is displayed, logged or transmitted. **Nothing in `np_protocol.c` performs that conversion**, by
   design — one conversion site, at the edge.

`slot_id` is a plain index and not v1's `slot_mask` bitmask. The mask could not name slot 8 or above
at all, which made the [VNS](GLOSSARY.md#vns) clip, the intranasal probe, cervical VNS and every T2 unit unreachable;
and its zero value invited the `0x01` catch-all that sent every modality to the PBM driver in slot 0.
Each remaining slot is a distinct device with its own parameter struct, so a command has exactly one
slot or none, and a plain index says that.

### 4.4 What verification rejects

`np_protocol_verify_and_parse()` verifies the Ed25519 signature **before parsing any command**, using
the same [RFC 8032](GLOSSARY.md#rfc-8032) verifier as the bootloader (`np_signature.c`), then the device serial, then the one-time upload
challenge, then rejects a blob for any of:

| Check | Error | Why it is a check and not a tolerance |
|---|---|---|
| magic / version | `BAD_MAGIC` / `BAD_VERSION` | §4.5 |
| signature | `BAD_SIGNATURE` | the only thing that makes a descriptor trustworthy |
| serial ≠ device serial | `WRONG_DEVICE` | replay across devices (`REQ-FWHUB-90`) |
| device serial unreadable or all zero | `SERIAL_UNKNOWN` | the replay guard fails closed (`REQ-FWHUB-90`) |
| header `upload_challenge` ≠ the challenge consumed when the blob was taken, or none was outstanding | `CHALLENGE` | a copy of a descriptor sent again to this helmet, or one signed before the last upload (`REQ-FWHUB-97`) |
| `cmd_count` > 64 | `CMD_TOO_MANY` | fixed `.bss` descriptor |
| `params_len` > 64 | `PARAMS_TOO_LONG` | fixed per-command storage |
| unknown `target_kind`, or `target_len` ≠ that kind's exact length | `INVALID_ARG` | a variable-length field whose length is not pinned is a parser gadget |
| `SLOT` target with `slot_id` outside `[5, 18]` | `INVALID_ARG` | **a v1 zone target decodes to slot 0–4; this is what stops it reaching a driver** |
| non-`SLOT` target with `slot_id` ≠ `0xFF` | `INVALID_ARG` | a producer confusion, caught at the edge |
| `start_ms + duration_ms` wraps `uint32` | `INVALID_ARG` | a wrapped auto-stop deadline lands on the runner's "no stop pending" sentinel 0 — the stop is then **never issued** |
| command body not **exactly** consumed by `cmd_count` commands | `INVALID_ARG` | trailing bytes mean `cmd_count` under-counts, silently dropping the tail — **and the tail of an interval protocol is its STOP commands** |

The last two rows are the ones to keep. Both are cases where a lenient parser produces a session that
starts stimulation it never stops, and in both the lenient reading looks like robustness.

`REQ-FWHUB-09`: **any failure leaves `*desc_out` undefined and the caller must not use it.** The
parser does not partially populate.

### 4.5 Versioning

**Four versions, none shipped** (*Rev 13*, *Rev 25*, the wavelength-rules stamp, and the upload challenge). No session has been created on any device. The two
reshapes in the v1 row were numbered v2 and v3 while in development and are **part of v1**. Version 2 is
the header change for the hardware version (*Rev 25*): the principal chose a new explicit field and a bump
over reusing header bytes, so a v1 blob is refused as `NP_HUB_ERR_BAD_VERSION` like any other value. Version 3 (the
wavelength-rules stamp) follows that precedent: it was not separately ruled, and three reserved bytes are too few for a
39-byte stamp in any case. Version 4 (the one-time upload challenge, `REQ-FWHUB-97`) follows the same precedent: no
descriptor has shipped, so `REQ-FWHUB-10` allows the change with a bump. No app built before it exists to be refused. A
hub that sees 5 refuses it.

| Version | Content |
|---|---|
| 1 | `slot_id` + variable target block with socket-mask targeting (was pre-release v2: 80 sockets do not fit in five bits, and are not slots); `np_mod_tdcs_params_t` with `electrode_area_mcm2`, 8 B (was pre-release v3, `OI-CHARGE-04`). The original `slot_mask` byte addressing never shipped and has no number |
| 2 | The header gains `hardware_version` (one byte) and three reserved zero bytes after `session_duration_ms`: 64 → 68 bytes (`SWR-HV-08`). Nothing else in the layout changes. A v1 blob is refused as `NP_HUB_ERR_BAD_VERSION`. |
| 3 | The header gains the 39-byte wavelength-rules stamp after the reserved bytes: 68 → 107 bytes (`SWR-HV-03`, `REQ-FWHUB-83`). Nothing else in the layout changes. A v2 blob is refused as `NP_HUB_ERR_BAD_VERSION`. |
| **4** | The header gains the 16-byte one-time upload challenge after the stamp: 107 → 123 bytes (`REQ-FWHUB-97`, `OI-PRIV-31`). Nothing else in the layout changes. A v3 blob is refused as `NP_HUB_ERR_BAD_VERSION`. §23's payload encryption (`OI-SIMFW-62`) will be a later version |

`REQ-FWHUB-10`: **from the first shipped descriptor on, any change to a per-modality parameter
struct's length bumps `NP_HUB_PROTO_VERSION`.** Before that, a length change keeps the version at 1,
because no shipped blob exists in the older shape. The reason for bumping still holds once a
descriptor ships: a stale descriptor then fails at header verification as `NP_HUB_ERR_BAD_VERSION`,
not at dispatch as `NP_HUB_ERR_INVALID_ARG`, which reads as corruption. The rule is length, not semantics — a struct that changes meaning at the
same length is caught by the signature only if the app also changed, which is not a guarantee.

### 4.6 Per-modality parameter blocks *(Rev 7, `OI-FWHUB-03`)*

A command's `params_len` is **exactly** its modality's packed struct size, and the drivers check it
exactly: a longer block is refused, and a shorter one would leave fields unread. `params_len` 0 is
the stop command. Each modality has exactly one target form.

| Code | `mod_type` | Parameter struct (`np_hub_types.h`) | Bytes | Target |
|---|---|---|---|---|
| `0x01` | `NP_MOD_PBM_BASE` | `np_mod_pbm_base_params_t` | 7 | socket mask |
| `0x02` | `NP_MOD_PBM_SMART` | `np_mod_pbm_smart_params_t` | 9 | socket mask |
| `0x03` | `NP_MOD_INTRANASAL` | `np_mod_intranasal_params_t` | 5 | `NP_HUB_SLOT_INTRANASAL` (9) |
| `0x04` | `NP_MOD_EEG` | `np_mod_eeg_params_t` | 5 | `NP_HUB_SLOT_EEG` (5) |
| `0x05` | `NP_MOD_BES_TACS` | `np_mod_bes_tacs_params_t` | 8 | `NP_HUB_SLOT_BES_TACS` (17) |
| `0x06` | `NP_MOD_TDCS` | `np_mod_tdcs_params_t` | 8 | `NP_HUB_SLOT_TDCS` (18) |
| `0x07` | `NP_MOD_VNS_HRV` | `np_mod_vns_hrv_params_t` | 14 | `NP_HUB_SLOT_VNS_HRV` (8) |
| `0x08` | `NP_MOD_AUDIO` | `np_mod_audio_params_t` | 20 | `NP_HUB_SLOT_AUDIO` (6) |
| `0x09` | `NP_MOD_VISUAL` | `np_mod_visual_params_t` | 9 | `NP_HUB_SLOT_VISUAL` (7) |
| `0x0A` | `NP_MOD_CVNS` | `np_mod_cvns_params_t` | 10 | `NP_HUB_SLOT_CVNS` (10) |
| `0x0B` | `NP_MOD_QEEG_21CH` | `np_mod_qeeg_21ch_params_t` | 8 | `NP_HUB_SLOT_QEEG` (11) |
| `0x0C` | `NP_MOD_TMS` | `np_mod_tms_params_t` | 14 | `NP_HUB_SLOT_TMS` (12) |
| `0x0D` | `NP_MOD_PBM_1170NM` | `np_mod_pbm_1170nm_params_t` | 5 | `NP_HUB_SLOT_PBM_1170NM` (13) |
| `0x0E` | `NP_MOD_CLIN_TACS` | `np_mod_clin_tacs_params_t` | 10 | `NP_HUB_SLOT_CLIN_TACS` (14) |
| `0x0F` | `NP_MOD_HD_TDCS` | `np_mod_hd_tdcs_params_t` | 6 | `NP_HUB_SLOT_HD_TDCS` (15) |
| `0x10` | `NP_MOD_VIBROTACTILE` | `np_mod_vibrotactile_params_t` | 4 | `NP_HUB_SLOT_VIBROTACTILE` (16) |

**The [auricular VNS](GLOSSARY.md#tavns) current is 32 bits, end to end (`OI-UINT16-01`, the principal, 2026-11-20).** `np_mod_vns_hrv_params_t.amplitude_ua` was 16 bits, which would have made 65.535 mA the bound whenever the 40 mA ceiling (`NP_VNS_MAX_CURRENT_UA`, derived from the charge limit and the provisional pad area) moved with the pad. The VNS block is 14 bytes (was 12), the platform HAL's `np_mod_vns_hal_stim_set`, the taVNS sync and the hub's published commanded current are 32 bits, and so is every `current_ua[]` entry of the safety heartbeat (§7.1). The 40 mA refusal itself is unchanged.

**The transcranial PBM frequency is 32-bit millihertz and the tile takes it as given (`OI-PBMTILE-01`, the principal, 2026-11-21).** `np_mod_pbm_base_params_t.freq_mhz` and `np_mod_pbm_smart_params_t.freq_mhz` replace the one-byte `freq_code` (base 4 to 7 bytes, smart 6 to 9, every later field moves three bytes). 0 is [CW](GLOSSARY.md#cw). The hub writes the value to the tile's `FREQ_A/B/C` registers (`NP-FW-PBM1064-001` §5.2) and reads each back, so a tile that refuses a frequency fails the command (`NP_PBM_ERR_FREQ_REFUSED` → `NP_HUB_ERR_MOD_FAULT`) and is never started at another one; the HAL seams `np_mod_pbm_hal_pwm_set` and `np_mod_pbm_hal_socket_pwm_set` take the 32-bit value and return an error rather than round it. The intranasal probe and the 1170 nm block keep their whole-hertz byte. `NP_HUB_PROTO_VERSION` is not bumped (`REQ-FWHUB-10`: no descriptor has shipped). The range the tile can realise is open (`OI-PBMTILE-03`).

**The [TMS](GLOSSARY.md#tms), clinical [tACS](GLOSSARY.md#tacs) and audio frequencies are 32 bits (`OI-UINT16-01`, the principal, 2026-11-20).** `np_mod_tms_params_t.freq_mhz`, `np_mod_clin_tacs_params_t.freq_mhz` and `np_mod_audio_params_t.beat_mhz` were 16 bits, which topped out at 65.535 Hz, a width no research sets. The three blocks grow by two bytes (TMS 12 to 14, clinical tACS 8 to 10, audio 8 to 10), every later field moves with them, and `NP_HUB_PROTO_VERSION` is not bumped (`REQ-FWHUB-10`: no descriptor has shipped). The unsourced authoring ranges (`TMS_MAX_HZ`, `CLINICAL_TACS_MAX_HZ`, `AUDIO_BEAT_MAX_HZ` and their floors) are defaults and no longer enforced (`UC-082`, the principal, 2026-11-20); `np_chan_decl_half_period_us` takes the 32-bit frequency, so a clinical tACS frequency above 65.535 Hz declares its true half period.

**The audio command carries its pulse shape (`OI-AUDIOHW-19`, `REQ-AUDIO-30`; the principal, 2026-12-02).** `np_mod_audio_params_t` grows from 10 to 20 bytes: after `eeg_adaptive` come `shape_duty_ppm` (u32, the share of each period the pulse is on, in parts per million, 1 to 1,000,000), `shape_curve` (u8: 1 raised cosine, 2 linear), `shape_ramp_unit` (u8: 0 microseconds, 1 parts per million of the period) and `shape_ramp` (u32, the rise and fall time of each edge in that unit, 0 for a hard edge). They are meaningful only in an isochronic command, where all four are required: the hub refuses a duty of 0 or above 100 %, a curve or unit it does not name, and an edge ramp longer than half the on-time (`shape_ramp_unit` 0 against `beat_mhz`, 1 against the duty), before any state changes. In every other mode all four are 0, and a stray figure is refused because nothing would read it. The shape is the one the protocol named, by the hash it pinned: the compiler resolves it and writes the figures, so the hub keeps no shape library. Per `REQ-FWHUB-10` the version stays at 4: no descriptor has shipped, and a block of the old length is refused as `NP_HUB_ERR_INVALID_ARG`.

**The tES blocks name their two pad sites, and tDCS's order is its polarity (Rev 144; `OI-NPPS-CLAMP-01` (d), the principal, 2026-12-10; `REQ-FWHUB-133` to `REQ-FWHUB-137`).** `np_mod_bes_tacs_params_t` and `np_mod_tdcs_params_t` carried a three-pair code (`NP_TES_PAIR_F3_F4`, `_P3_P4`, `_FZ_PZ`), and tDCS a polarity byte, so the descriptor could say three montages and the compiler wrote every other pair as F3-F4 with the anode at F3. Each block now opens with two site codes. A site code is the site's place in the `TES_SITES` list of the hardware profile for the descriptor's `hardware_version` (`hardware/profiles/hw-v<N>.json`, generated into `np_hw_profiles.h` as `NP_HW_V<N>_TES_SITE_*` and into the shared core), so the hub and the compiler read one list. **tDCS** is `[anode_site u8, cathode_site u8, current_ua u16, ramp_s u16, electrode_area_mcm2 u16]`, 8 bytes as before: the first site is the anode and the second the cathode, and there is no polarity field, so the direction of the current is the order the protocol wrote. **BES/tACS** is `[site_a u8, site_b u8, freq_mhz u16, amplitude_ua u16, waveform u8, phase_deg u8]`, 7 to 8 bytes. A [charge-balanced](GLOSSARY.md#charge-balanced-biphasic) waveform has no anode, so its order says nothing, and the language gives a `bes_tacs` block no site field, so the compiler writes F3 and F4, the montage it always wrote (`NP-NPPS-REF-001` `REQ-NPPS-69`; a site field is `OI-NPPS-TES-03`). The hub refuses at load a code past the end of the version's list (`REQ-FWHUB-135`) and, at load and at dispatch, a command naming one site twice (`REQ-FWHUB-136`). The HAL seams take the two sites in place of a pair and a polarity (`REQ-FWHUB-134`), and every ramp-down of a running tDCS command names its own anode and cathode (`REQ-FWHUB-137`). **What the list is:** the 19 scalp positions of the international [10-20 system](GLOSSARY.md#10-20-system), with T3, T4, T5 and T6 accepted as the older names of T7, T8, P7 and P8. It is the principal's ruling (2026-12-11), which is not a derivation (`UC-395`): the [T1](GLOSSARY.md#t1) pads (`NP-ART-001` A18) have no specification (`OI-ART-11`) and where their leads connect is open (`OI-MMSOCK-11`), so no hardware document yet says which sites they reach. **Version skew:** `NP_HUB_PROTO_VERSION` is not bumped (`REQ-FWHUB-10`: no descriptor has shipped). A 7-byte BES block from an older app is refused by its length. An older tDCS block is the same length with another meaning: its pair code is read as an anode and the low byte of its current as a cathode, which load refuses whenever that byte is 19 or more and otherwise reads as a stimulus of a few microamps between other sites. Flash the hub and update the app together, as for Rev 27.

**This table, `np_hub_types.h` and `hubCompiler.ts` are diffed, not read.** `scripts/check-hub-wire-format.ts`
checks three sources against each other. The first is this section's constants (§4.1), target kinds (§4.3),
current version (§4.5) and this table. The second is the firmware: the `np_hub_config.h` defines, the
`np_hub_types.h` enums, and every packed struct's size and field offsets computed from its declaration.
The third is **the compiler's output**: the check runs `compileProtocol()` for each modality and decodes
the blob using the firmware's field offsets, so what is compared is what the compiler actually writes.
Its self-test perturbs one corner at a time and must fail on each (`NP-CONV-001` §8). **A change to
any of the three without the other two fails CI.** `REQ-FWHUB-10` still applies: a length change in
this table bumps §4.5's version.

### 4.7 The factory-reset command: the reset blob *(built, Rev 109; `OI-PRIV-27` (NP-PRIV-ANALYSIS-004); `REQ-FWHUB-102`, `REQ-FWHUB-101`)*

> **Rev 109 (2026-11-29): built (`REQ-FWHUB-102`, `REQ-FWHUB-101`), and no hub accepts a reset yet.** The dispatcher, the verifier
> (steps 0 to 10 below, in order), the transport record, the four new statuses and the hand-off to `np_factory_reset_execute()` are
> `np_reset_cmd.c`, `np_transport.c`, `np_gatt_server.c` and `task_protocol_rx`; the builder and signer is `common/npps-core` `reset_blob`, and its
> vectors are `common/testdata/reset-blob-golden.json`, which the hub's tests read. Per-person profiles, the profile list and the export receipts it
> checks are built (`NP-FW-EMMC-002` §C.8.8). **What still stops every reset:** nothing on any wire fills the admin pairing entry, because the
> `OI-SIMFW-71` secure channel is not built, so step 4 refuses every blob on a device (fail closed). **Not built either:** the export's wire command
> (no hub sends an export, so no receipt exists on a device), and the owner's list, select, confirm and export screens. The rest of this callout is the
> specification as written on 2026-11-25, kept for its reasoning.
>
> **Specified 88 (2026-11-25); nothing in this subsection was built then.** It is the wire format of
> `NP-FW-EMMC-002` §B.3 R-1 and R-2, which until now named a signed `FACTORY_RESET` command that no document specified.
> It follows the principal's rulings: the command form (`docs/human-input/oi-priv-27-factory-reset-command.md` §3
> option A, accepted 2026-11-24, §11), and the flow (warranty owner only, every user listed first, current users
> exported by default, the wipe only after every selected export succeeds: brief §8 and §11, `NP-FW-EMMC-002` §B.2).
> **It is built with per-person profiles (`NP-FW-EMMC-002` §C.8) or after them** (brief Q6): the hub cannot list its
> users, or check an export, before profiles exist. **It also waits on** the profile export
> (`NP-FW-EMMC-002` §C.8.4) and the warranty owner's signing key in the `OI-SIMFW-71` admin pairing (below; ruled 2026-11-26, not built). Until all of these are
> built, a blob with the reset magic is refused as `NP_HUB_ERR_BAD_MAGIC` like any other unknown magic.

**The reset is a second blob kind on the protocol upload path, not a new characteristic.** It is written to
`PROTOCOL_UPLOAD` (0x0008) in the §2.3 framing (a 4-byte length, then the blob), reassembled by `np_transport.c` into
the same single-slot mailbox, and answered on `UPLOAD_CHECK` (0x0018) with the blob's SHA-256 and a verdict, as a
descriptor is. No frozen UUID is added (`REQ-SW03-01`).

#### 4.7.1 Layout

All fields packed, multi-byte integers little-endian, as `np_proto_header_t`.

| Offset | Size | Field | Value and rule |
|---|---|---|---|
| 0 | 4 | `magic` | `NP_HUB_RESET_MAGIC` = `0x4E504852` (`"NPHR"`), encoded as `NP_HUB_PROTO_MAGIC` is. Differs from the descriptor's `"NPHP"` |
| 4 | 2 | `version` | 1. Any other value is refused (`NP_HUB_ERR_BAD_VERSION`). Versioned apart from §4.5: the two kinds never share a version number |
| 6 | 1 | `request` | `0x01` = factory reset. Every other value is refused (`NP_HUB_ERR_INVALID_ARG`): one blob kind carries one request |
| 7 | 1 | `entry_count` | the number of profile entries that follow, 0 to `NP_UHDR_PROFILE_MAX` (24, `UC-204`). 0 means the helmet holds no profile |
| 8 | 32 | `device_serial` | the helmet's serial, as in the descriptor header (§4.2) |
| 40 | 16 | `challenge` | the one-time upload challenge of `OI-PRIV-31`, read from the hub on this link before the blob is signed. The same mechanism and the same value a descriptor carries, not a second nonce |
| 56 | 32 | `signer_key` | the Ed25519 public key that signed the blob: the key the warranty owner's pairing holds (§4.7.3) |
| 88 | 49 × `entry_count` | `entries[]` | one per profile on the helmet, in any order, each: `profile_id` (16 B, `NP_UHDR_PROFILE_ID_LEN`, the opaque identifier, `NP-FW-EMMC-002` §C.8.2), `disposition` (1 B: `0x01` exported, `0x02` destroy), `export_digest` (32 B: the SHA-256 of that profile's export as the app received it for `0x01`; all zero for `0x02`) |
| 88 + 49 × `entry_count` | 64 | `signature` | Ed25519 (RFC 8032) over every preceding byte, by `signer_key` |

The blob is 152 bytes with no entry and 1,328 with 24, within `NP_HUB_PROTO_BLOB_MAX`; its length must equal
`88 + 49 × entry_count + 64` exactly, as a descriptor's body must be consumed exactly (§4.4).

- **The challenge is 16 bytes** because the `OI-PRIV-31` decision (option A) fixes it there. Derivation: an uploader
  that has not read the current challenge must guess it, which succeeds with probability 2⁻¹²⁸ per upload: the
  128-bit strength `NIST SP 800-57 Part 1` assigns to AES-128 and above, the same floor `NP-FW-EMMC-002` §C.8.2 takes
  for the recovery code. Checking that citation belongs to `OI-EMMC2-02`.
- **The entries list every profile, including those to be destroyed.** A deselected person is named in the signed
  blob (`0x02`), not left out, so the hub can tell "the owner chose to destroy this profile" from "the owner's app
  never saw it" (§4.7.4). It is the wire form of the confirmation step that names every deselected person (brief §11).
- **No name and no data.** An entry carries the opaque identifier and a digest of a sealed export the warranty owner
  cannot open (§C.8.4). The label the owner's app shows for a profile stays in the app (brief Q4, §12 Q8).
- **A user whose only data is a safety-MCU cardiac-cutoff record has no profile and no entry.** The app's list shows
  that person, marked (brief Q5); what the reset does to the record is `OI-PRIV-25`'s.

#### 4.7.2 Why a type confusion is impossible by construction

1. **Distinct magics, each checked first by its own verifier.** The descriptor path (§4.4) refuses `"NPHR"` as
   `NP_HUB_ERR_BAD_MAGIC` before anything else, and the reset path refuses `"NPHP"` the same way. The dispatcher selects
   a verifier by the first four bytes; selecting the wrong one only produces that refusal.
2. **Distinct keys.** A descriptor verifies only against the paired apps' protocol keys (`REQ-FWHUB-76` (c)); a reset
   verifies only against the reset key held by the warranty owner's pairing. The pairing table holds no key as both
   (`REQ-FWHUB-94` (g)), and the reset verifier refuses a `signer_key` that is a paired app's protocol key. A signature made for one
   kind therefore never verifies as the other, even over identical bytes.
3. **The magic is in the signed region of both kinds**, so changing it after signing fails the signature.
4. **A reset never reaches the runner or the safety MCU.** It is not a session: no command is parsed, no session
   descriptor is populated and no session signature frame (§7.3) is sent. A descriptor never reaches the reset.

#### 4.7.3 The warranty owner's key (ruled 2026-11-26)

The reset is signed by a key bound to the warranty owner's pairing (brief §11). **The principal ruled on 2026-11-26**
(`docs/human-input/oi-priv-27-factory-reset-command.md` §13, Q9 option A and Q10 yes):

- **The warranty owner is the admin pairing of `OI-SIMFW-71` Q8** (Q10). The one admin pairing a hub holds, which may
  remove any other, is the warranty owner's. No other pairing, and no user's pairing, can sign a reset.
- **The admin pairing carries an Ed25519 signing key** (Q9 A). At pairing, the owner's app makes an Ed25519 key pair and
  sends the public key inside the SPAKE2-authenticated channel together with its X25519 key, bound to the same
  transcript (`docs/human-input/oi-simfw-71-secure-channel-design.md` §4.1, §4.2); the hub stores it in that pairing's
  table entry (32 bytes more per entry). The private key stays in the owner's app and is never exported. `signer_key`
  must equal the key in the admin entry (§4.7.4 step 4). A signing key of small order, under which anyone can sign, is
  refused at pairing and at load, matches nothing, and is refused by the signature check itself (`REQ-FWHUB-94` (f),
  `REQ-FWHUB-96` (d), `REQ-FWHUB-76` (b)).

The blob therefore stays verifiable on its own, whatever transport carried it, and the same check holds over USB-C
once its payload is encrypted. **Not built:** the `OI-SIMFW-71` secure channel that fills the admin entry. The pairing
table that holds it, and the lookup the reset verifier calls (`np_reset_cmd.c`, `REQ-FWHUB-102` (d)), are built (100, §2.6); no wire path adds
an entry, so no hub holds an admin entry, and no reset is accepted.
A re-pairing of the admin replaces the entry and its key, so a reset signed by an admin key that was replaced is
refused as an unknown signer.

#### 4.7.4 Verification, in order, before any dispatch

The hub takes the blob from the mailbox and runs these checks in this order. The first that fails refuses the blob,
publishes the verdict on `UPLOAD_CHECK`, erases nothing and changes nothing but the challenge (step 0). Step 0 and
step 7 are the properties this command needs of the `OI-PRIV-31` challenge (one outstanding, used once, held in RAM
only). That challenge is built with exactly these rules (`REQ-FWHUB-97`, §4.2): the mailbox take consumes it for any blob,
and the reset verifier compares `challenge` with the value the take handed it.

| Step | Check | Refusal | What it stops |
|---|---|---|---|
| 0 | Taking any blob from the mailbox consumes the current challenge, whatever the blob's kind or outcome | — | a refused reset retried with the same challenge; one challenge used by two blobs |
| 1 | the first four bytes are `"NPHR"`; any other magic goes to §4.4, which refuses all but `"NPHP"` | `BAD_MAGIC` | — |
| 2 | length ≥ 152; `version` = 1; `request` = `0x01`; `entry_count` ≤ 24; length = `88 + 49 × entry_count + 64` | `BAD_VERSION` / `INVALID_ARG` | a field whose length is not pinned (§4.4's reason) |
| 3 | the blob arrived over BLE on an encrypted link. The mailbox records which transport delivered the blob; today `np_transport_feed()` does not, and gains that with this build | **not BLE**: `NP_HUB_ERR_TRANSPORT_REFUSED` | a reset over USB-C CDC, which has no encryption (`CLAUDE.md` §23, brief §11). Lifted when USB-C carries payload encryption (`OI-SIMFW-71`), and not before |
| 4 | `signer_key` equals the Ed25519 key in the hub's admin pairing entry, which is the warranty owner's (§4.7.3), and is not a paired app's protocol key | **unknown signer**: `NP_HUB_ERR_UNKNOWN_SIGNER` | a reset by any other paired app, including a person's own: no user may reset (`NP-FW-EMMC-002` §B.2) |
| 5 | the Ed25519 signature verifies under `signer_key`, which is not of small order (`REQ-FWHUB-76` (b)) | `BAD_SIGNATURE` | an altered or unsigned blob, or one forged under a key of small order, which anyone can make |
| 6 | the helmet reads its own serial, it is not all zero, and it equals `device_serial` | **wrong serial**: `WRONG_DEVICE`; `SERIAL_UNKNOWN` (`REQ-FWHUB-90`'s rule, unchanged) | a reset signed for another helmet |
| 7 | `challenge` equals the challenge consumed at step 0, and one was outstanding | **stale or replayed challenge**: `NP_HUB_ERR_CHALLENGE` | a recorded reset replayed on this helmet; one signed before the last upload |
| 8 | the session lease is claimed (`np_lease_claim()`) | **session active**: `SESSION_ACTIVE` | a wipe under a running session. The lease is then held to the reboot at R-12, so no session can load between this check and R-4 (R-4 is made real by exclusion) |
| 9 | the entries name every profile on the helmet, each exactly once, and no other | `NP_HUB_ERR_PROFILE_SET` | the destruction of a profile created or imported after the owner's list was read, which the owner never saw |
| 10 | every `0x01` entry's `export_digest` equals the SHA-256 of an export of that profile the hub completed on this link | `NP_HUB_ERR_EXPORT_UNCONFIRMED` | a wipe after a selected export failed or was never received (brief §11, consequence 1) |

Steps 1 to 5 read nothing but the length, the fixed header and the key before the signature is checked; the entries
are interpreted only after it. The order puts the cheap structural refusals and the transport refusal before the
signature, and every check that compares the blob with the helmet's own state after it. **The new statuses, as built
(Rev 109):** `NP_HUB_ERR_TRANSPORT_REFUSED` (-46, reason 46), `NP_HUB_ERR_UNKNOWN_SIGNER` (-47, reason 47),
`NP_HUB_ERR_PROFILE_SET` (-48, reason 48) and `NP_HUB_ERR_EXPORT_UNCONFIRMED` (-49, reason 49); `NP_HUB_ERR_CHALLENGE` (-45, reason 45) is shared with
the descriptor's use of the same challenge (`REQ-FWHUB-97`). The shared core names them `transport_refused`, `unknown_signer`, `profile_set` and
`export_unconfirmed`, and each has its message in all eleven locales (`FACTORY_RESET_REFUSED_*`, `CLAUDE.md` §17).

**Three readings the table leaves open, as built** (`REQ-FWHUB-102`): a length below 152, a `request` other than 0x01 and an `entry_count` above 24 are
`INVALID_ARG`, and only a wrong `version` is `BAD_VERSION`; a profile list the helmet cannot read whole is `PROFILE_SET` (the hub cannot show the
entries are its profiles); and at step 10 a `0x02` entry whose digest is not all zero, or an entry whose disposition is neither `0x01` nor `0x02`, is
`INVALID_ARG` (§4.7.1 fixes both, so such a blob is malformed, not unconfirmed). A signer key that equals the protocol key, or a protocol key the helmet
cannot read, is `UNKNOWN_SIGNER`. After acceptance the lease is never released: a wipe that returns a failure leaves it held, and the next boot finishes
the wipe (`np_factory_reset_boot_check()`).

**What the hub keeps for steps 9 and 10.** The profile set is read from the profile store at the check. For each
profile it exports (§C.8.4), the hub computes the SHA-256 of the bytes it sends as it sends them and keeps the
profile identifier and the digest in RAM for the link: at most 24 entries of 48 bytes, cleared at disconnect and at
reboot, never written to storage. An export on an earlier link, or before a reboot, does not count. The digest is of a
sealed object, so it reveals nothing about the person, and it is held only until the link ends.

> **Rev 99 (2026-11-29): what steps 9 and 10 read is built; the reset command still is not
> (`OI-PRIV-34` (NP-PRIV-ANALYSIS-004)).** `NP-FW-EMMC-002` §C.8.8: the profile list (`np_uhdr_export_list()`, each
> profile's identifier and size bucket, failing whole if any slot cannot be read), the streamed export that hashes the
> bytes it produces, and the receipt table above (`np_uhdr_export_receipt_matches()`, at most 24 entries, refusing a
> 25th profile rather than evicting one; `REQ-EMMC2-10`). **Not wired:** the call that clears the table at disconnect
> (`np_uhdr_export_receipts_clear()`), which belongs to the link layer, and every wire command of §4.7.
>
> **Rev 109 (2026-11-29): wired.** `np_gatt_on_disconnect()` clears the receipts (`REQ-FWHUB-102` (k)); the table moved, unchanged in
> behaviour, to `firmware/uhdr_key/src/np_uhdr_export_receipts.c` so the link layer links it alone. The reset verifier reads it at step 10. The
> export's own wire command is still not built.

#### 4.7.5 Hand-off to the list, export and wipe flow

| Stage | Where it happens | What the reset blob has to do with it |
|---|---|---|
| 1. List | The warranty owner's app reads every profile on the helmet (identifier and size bucket, §C.8.1) and shows each with the owner's own label; the list is shown even when empty | The blob's entries are this list, signed. Step 9 refuses a blob whose list is no longer the helmet's |
| 2. Select | Current users start selected, others deselected (`NP-FW-EMMC-002` §B.2). Deselecting everyone means wipe everything. When the helmet goes to a new owner, everyone is selected and nobody can be deselected (the principal, 2026-12-26) | Each entry's `disposition` is the selection |
| 3. Confirm | The app names every deselected person: their data will be destroyed and cannot be recovered | Every `0x02` entry is a person so named |
| 4. Export | Each selected profile is exported (§C.8.4) on the same link; the app keeps each export and computes its SHA-256 | Each `0x01` entry carries that digest. Step 10 refuses the blob unless the hub sent exactly that export on this link |
| 5. Reset | Only after every selected export is held, the app reads the challenge, builds and signs the blob, and writes it | Steps 0 to 10 |

> **Rev 130 (2026-12-09) — unclaimed guest logs (designed, not built; the user, 2026-12-08, `OI-PRIV-83` (2),
> brief `docs/human-input/oi-priv-83-guest-holder-key-and-statements.md` Q4 A; `NP-FW-EMMC-002` §B.2).** Stage 1 also
> shows one `guest` row, the number of unclaimed guest logs and nothing else. It is never exported, so stage 2 cannot
> select it, and stage 3 names it with the deselected users. The blob is to carry that count, signed, and the verifier is
> to refuse a blob whose count is no longer the helmet's, as step 9 refuses a stale profile list, so a guest session run
> after the list was read is never erased unseen. The field's place in §4.7.1's layout and its refusal status are fixed
> when the guest log is built (`NP-FW-EMMC-002` §C.8.3); until then the helmet writes no guest log and the blob is
> unchanged.
| 6. Wipe | The hub calls `np_factory_reset_execute()`: `NP-FW-EMMC-002` §B.3 R-3 to R-12, with SANITIZE at R-7a (`REQ-SW02-13`) | The blob's verification is R-1 and R-2. After `UPLOAD_CHECK` reports acceptance, nothing the app sends stops the wipe; the link ends at R-12 |

A failed export, a refused blob or a lost link at any stage before 6 erases nothing (brief §11). The owner starts
again from stage 1, and a new challenge is needed.

**Requirement rows (Rev 109):** `REQ-FWHUB-102` (the hub's dispatch, verification and hand-off: stages 5 and 6 as the hub sees them)
and `REQ-FWHUB-101` (the builder and signer in the shared core), §10.1, written with the code that meets them (`CLAUDE.md` §18, §21). Stages 1 to 4
are the owner's app and the export's wire command, which are not built and have no row.

### 4.8 The new-token command: the token blob *(built, Rev 140; `OI-PRIV-108`; `REQ-FWHUB-110`, `REQ-FWHUB-111`)*

> **Rev 140 (2026-12-10): specified and built, and no hub accepts one yet.** The ruling is the user's of 2026-12-09 on
> `OI-PRIV-104` Q3 (`docs/human-input/oi-priv-104-warranty-registration-api.md` §11; `NP-FW-EMMC-002` §A.4a (3)). The dispatcher, the verifier
> (steps 1 to 7 below), the replacement (steps 8 to 10) and the status are `np_token_cmd.c`, `np_warranty_token.c` and `task_protocol_rx`; the
> builder and signer is `common/npps-core` `token_blob`, and its vectors are `common/testdata/token-blob-golden.json`, which the hub's tests read.
> **What still stops every new token on a device:** nothing on any wire fills the admin pairing entry, because the `OI-SIMFW-71` secure channel is
> not built, so step 4 refuses every blob (fail closed), as §4.7.3 says of the reset blob. **Not built either:** the app's offer when the registry
> refuses, its screens and their text (`OI-PRIV-103` (1)).

> **Rev 168 (2026-12-31) — RETIRED, and removed.** The user's ruling of 2026-12-29 on `OI-PRIV-119` Q3 (T1)
> retires this command: the registry no longer holds a token (`REQ-WARR-18`), so nothing can refuse one, and the token is
> now the fleet's era key, renewed at a change of hands by the transfer secret's commit (§6.13 (d), `REQ-FWHUB-146`).
> Removed: the dispatch in `task_protocol_rx` and the simulator, `np_token_cmd.c` and `np_token_cmd.h`,
> `np_token_cmd_tests`, `np_warranty_token_replace()` (its replacement steps live on, private, under
> `np_warranty_token_renew()`), the shared core's `token_blob` and `common/testdata/token-blob-golden.json`.
> `REQ-FWHUB-110` and `REQ-FWHUB-111` are retired in place. **An `NPHT` blob now goes to the descriptor path, which refuses
> it as `BAD_MAGIC`**, and `NP_HUB_TOKEN_MAGIC` stays defined so that no later blob kind takes the value. No hub ever
> accepted one (step 4 refused every blob while no admin pairing could be made), so nothing in the field changes. The
> section below is retained as written (`NP-CONV-001` §7).

**Why a command exists.** The warranty registry keeps one token per registration: the token is `UNIQUE` and an ended registration is final
(`REQ-WARR-08`). A helmet keeps its token until a factory reset (`NP-FW-EMMC-002` §A.3, §A.6), so a helmet registered again without a reset, by
its owner after ending a registration or by a new owner, would be refused by the registry for ever. The ruling gives such a helmet a new token
on a command signed by the admin pairing's Ed25519 key, the warranty owner's (§4.7.3). **It is the one exception to §A.3's rule that a readable
token is never replaced, and it is never automatic:** nothing on the hub issues it, and the app sends it only on the owner's choice, after the
registry has refused the token the command names.

**It is a third blob kind on the protocol upload path, not a new characteristic,** as the reset blob is (§4.7): written to `PROTOCOL_UPLOAD`
(0x0008) in the §2.3 framing, reassembled into the same single-slot mailbox, and answered on `UPLOAD_CHECK` (0x0018) with the blob's SHA-256 and a
verdict. No frozen UUID is added (`REQ-SW03-01`).

#### 4.8.1 Layout

All fields packed, multi-byte integers little-endian, as `np_proto_header_t`. The blob is always 184 bytes.

| Offset | Size | Field | Value and rule |
|---|---|---|---|
| 0 | 4 | `magic` | `NP_HUB_TOKEN_MAGIC` = `0x4E504854` (`"NPHT"`), encoded as `NP_HUB_PROTO_MAGIC` is. Differs from the descriptor's `"NPHP"` and the reset blob's `"NPHR"` |
| 4 | 2 | `version` | 1. Any other value is refused (`NP_HUB_ERR_BAD_VERSION`). Versioned apart from §4.5 and §4.7.1 |
| 6 | 1 | `request` | `0x01` = new warranty token. Every other value is refused (`NP_HUB_ERR_INVALID_ARG`): one blob kind carries one request |
| 7 | 1 | `reserved` | 0. Any other value is refused (`NP_HUB_ERR_INVALID_ARG`), so no byte of the blob is unpinned (§4.4's reason). It holds the place of the reset blob's `entry_count`, so `device_serial`, `challenge` and `signer_key` sit at the same offsets in both admin-signed kinds |
| 8 | 32 | `device_serial` | the helmet's serial, as in the descriptor header (§4.2) |
| 40 | 16 | `challenge` | the one-time upload challenge of `OI-PRIV-31` (`REQ-FWHUB-97`), read from the hub on this link before the blob is signed: the same mechanism, value and 16-byte length as the reset blob's (§4.7.1 states the derivation) |
| 56 | 32 | `signer_key` | the Ed25519 public key that signed the blob: the key the warranty owner's admin pairing holds (§4.7.3) |
| 88 | 32 | `old_token` | the warranty token the registry refused, as the app read it from this helmet's `WARRANTY_TOKEN` (0x0010): `NP_WARRANTY_TOKEN_LEN`, 256 bits (`NP-FW-EMMC-002` §A.2) |
| 120 | 64 | `signature` | Ed25519 (RFC 8032) over every preceding byte, by `signer_key` |

- **The blob names the token it replaces** (`old_token`). Without it, the hub would replace whatever token it holds when the command arrives, and
  that need not be the token the owner was shown refused. The case that happens: the hub accepts a command, the link drops before the app hears the
  verdict, and the app, reading a new challenge, sends the command again. Without `old_token` the second command replaces the token the first one
  drew, which the app may already have registered, orphaning that registration, which is the harm §A.3's rule exists to prevent. With it, the
  second command is refused (`TOKEN_MISMATCH`), and the app reads the token and finds the first one landed.
- **No name, no identity and nothing about a person.** The token is the helmet's pseudonym (SHDR-class, §A.3), already readable on the same
  encrypted link, and it travels back to the helmet that holds it.

#### 4.8.2 Why a type confusion is impossible by construction

1. **Distinct magics, each checked first by its own verifier.** The dispatcher selects a verifier by the first four bytes: `"NPHR"` to the reset
   verifier, `"NPHT"` to this one, anything else to the descriptor path. The descriptor path (§4.4) refuses all but `"NPHP"` as
   `NP_HUB_ERR_BAD_MAGIC`; the reset verifier all but `"NPHR"`; this verifier all but `"NPHT"`. Selecting the wrong one only produces that refusal.
2. **The descriptor's key is not this key.** A descriptor verifies only against the paired apps' protocol keys (`REQ-FWHUB-76` (c)); a
   token blob only against the admin pairing's key, and this verifier refuses a `signer_key` that is a paired app's protocol key.
3. **A reset and a new token share the admin key, so the magic is what separates them, and the magic is signed.** Both are signed by the same
   Ed25519 key, so a signature does not say which kind it was made for; the bytes it covers do. The magic is in the signed region of every kind, so
   relabelling a signed token blob as a reset, or the reverse, fails the signature. The lengths refuse it first: a reset blob is `152 + 49n`
   bytes, and 184 is not one of them; a token blob is 184, and no reset blob is.
4. **A token blob never reaches the runner, the safety MCU or the wipe.** It is not a session and not a reset: no command is parsed, no session
   descriptor is populated, no session signature frame (§7.3) is sent, and `np_factory_reset_execute()` is not called. A descriptor or a reset blob
   never reaches the token's replacement.

#### 4.8.3 Replay

Three fields together refuse a recorded command: `challenge` (one outstanding, consumed at the take, used once: `REQ-FWHUB-97`, step 0 and step 7)
refuses it on this helmet after any later upload; `device_serial` (step 6) refuses it on another helmet; `old_token` (step 8) refuses it once the
token it names has been replaced, even if a challenge were somehow reused. A command replayed on the helmet that accepted it is therefore refused
twice over.

#### 4.8.4 Verification, in order, before anything is written

The hub takes the blob from the mailbox and runs these checks in this order. The first that fails refuses the blob, publishes the verdict on
`UPLOAD_CHECK` and writes nothing. Steps 0 to 7 are the reset blob's (§4.7.4) with this kind's structure at step 2.

| Step | Check | Refusal | What it stops |
|---|---|---|---|
| 0 | Taking any blob from the mailbox consumes the current challenge, whatever the blob's kind or outcome | — | a refused command retried with the same challenge; one challenge used by two blobs |
| 1 | the first four bytes are `"NPHT"` | `BAD_MAGIC` | — |
| 2 | length ≥ 184; `version` = 1; `request` = `0x01`; `reserved` = 0; length = 184 | `INVALID_ARG` / `BAD_VERSION` | a field whose length or value is not pinned (§4.4's reason) |
| 3 | the blob arrived over BLE on an encrypted link, as the mailbox recorded it (§2.3, `REQ-FWHUB-102` (c)) | `TRANSPORT_REFUSED` | a command over USB-C CDC, which has no encryption (`CLAUDE.md` §23). Lifted when USB-C carries payload encryption (`OI-SIMFW-71`), and not before |
| 4 | `signer_key` equals the Ed25519 key in the hub's admin pairing entry (`np_pairing_is_admin_signing_key()`, §2.6), and is not a paired app's protocol key | `UNKNOWN_SIGNER` | a new token by any other paired app, a person's own included: the token is the warranty owner's link to the registry (§A.4a (3)) |
| 5 | the Ed25519 signature verifies under `signer_key`, which is not of small order (`REQ-FWHUB-76` (b)) | `BAD_SIGNATURE` | an altered or unsigned blob, one forged under a key of small order, and one signed as another kind (§4.8.2 point 3) |
| 6 | the helmet reads its own serial, it is not all zero, and it equals `device_serial` | `WRONG_DEVICE`; `SERIAL_UNKNOWN` (`REQ-FWHUB-90`'s rule, unchanged) | a command signed for another helmet |
| 7 | `challenge` equals the challenge consumed at step 0, and one was outstanding | `CHALLENGE` | a recorded command replayed on this helmet; one signed before the last upload |
| 8 | the helmet's stored token can be read and passes §A.3's content checks, and equals `old_token` (a comparison with no early exit) | **token mismatch**: `NP_HUB_ERR_TOKEN_MISMATCH`, also when the helmet holds no token; a token that cannot be read: `STORE_IO` / `STORE_INTEGRITY` | replacing a token the owner was not shown refused (§4.8.1); overwriting a token that cannot be read, which §A.3 forbids and this command does not except |
| 9 | a new token is drawn from the TRNG (`np_warranty_hal_trng_generate()`, §A.3's source and health tests, `REQ-SW02-20`): the draw succeeds, its bytes are not all the same, and it differs from the old token | `GENERIC` | a stuck or failed source handing out a token shared by many helmets (the check §A.3's first draw makes), or a "new" token the registry would refuse again |
| 10 | the new record is written (§4.8.5) | the write's status | — |

Steps 1 to 5 read nothing but the length, the fixed header and the key before the signature is checked, and nothing before step 8 reads the
store. Steps 8 to 10 run under the token module's lock (§4.8.5). **The new status, as built:** `NP_HUB_ERR_TOKEN_MISMATCH` (-52, reason 52). A
store failure at step 8 or 10 reaches the app as its own reason (22 or 23); the shared core names neither, so an app shows it as `other`, and the
app's offer, when built, names what it shows. **No session lease is claimed:** a token is not session state, and nothing a session does reads or
writes it, so a new token may land during a session; it changes only what the next `WARRANTY_TOKEN` read returns.

#### 4.8.5 The replacement, and how it fails closed

`np_warranty_token_replace()` (steps 8 to 10) writes one record: `NP_CFG_FILE_WARRANTY_TOKEN` (`ra/` and `rb/wtoken.rec`), the §A.2 record of
the new token, the device session count at the draw and zero reserved bytes. **No other Config record is written.** The verdict is published on
`UPLOAD_CHECK` after the write, so `ACCEPTED` means the new token is durable in both copies; any other verdict tells the app to read the token
again before it registers anything.

**A failed write keeps the old token wherever the store allows it, and the hub never reports a token its store does not hold.** The replicated
write is not a transaction across its two copies (`np_cfg_store.h`): it writes copy A, then copy B, each whole or not at all, and a read keeps the
copy with the higher generation. So:

| What happened | What the store holds | What the hub does | Verdict |
|---|---|---|---|
| the write succeeded | the new token, in both copies | keeps the new token in RAM | `ACCEPTED` |
| the write failed before copy A | the old token | writes the old record back once (harmless), drops the RAM copy | refused, the write's status |
| the write failed after copy A, before copy B | the new token in A (newer), the old in B: a read would return the new token | writes the old record back once, which returns both copies to the old token; drops the RAM copy | refused, the write's status |
| as above, and the write back failed too | whichever copy is newer, as a read resolves it | drops the RAM copy, so the next read answers from the store | refused, the write's status |

In the last row the helmet may hold the new token though the verdict refused: the old one was refused by the registry anyway, and the app reads
the token again after any refusal, so what it registers is what the helmet holds. A power loss during the write leaves the same states without a
write back, and the next read resolves them the same way. What the hub never does is answer a read from a RAM copy the store does not hold, or
write over a record it could not read.

**Two tasks reach the token, so it has a lock.** The BLE host task reads it for `WARRANTY_TOKEN` (`np_warranty_token_get()`, which provisions it on
a first read, §A.3), and `task_protocol_rx` replaces it here. Each holds the module's lock across its whole read, draw and write, so a read never
sees a token half replaced and a replacement never acts on a token a first read is provisioning. It is a mutex of its own
(`np_warranty_token_set_lock()`, bound at bring-up before the GATT service), not the Config store's, which the store takes inside every call.

#### 4.8.6 The app's side, and what is not built

| Stage | Where it happens | What the token blob has to do with it |
|---|---|---|
| 1. Refusal | The registry answers "token already registered" or "registration ended" (`NP-FW-EMMC-002` §A.4a (1), (3)) | The token it refused is the blob's `old_token` |
| 2. Offer | On the admin pairing's session, the app offers a new token and says that the helmet's earlier reports stay under the old token until the fleet links them (`OI-PRIV-105`) | Nothing is sent unless the owner chooses it |
| 3. Command | The app reads the challenge, builds and signs the blob with the admin key (`token_blob::build_signed`), and writes it | Steps 0 to 10 |
| 4. Register | On `ACCEPTED`, the app reads `WARRANTY_TOKEN` and registers the new token; on any refusal it reads the token and starts again from what it finds | A registration under the new token for the same serial is a transfer (`REQ-WARR-07`) |

**Not built:** the `OI-SIMFW-71` channel that fills the admin entry, without which no app can sign a blob step 4 accepts; and stages 1, 2 and 4
in the app, with their text in the eleven locales (`OI-PRIV-103` (1)). No binding ([JSON](GLOSSARY.md#json) op, [JNI](GLOSSARY.md#jni), C [ABI](GLOSSARY.md#abi)) exposes `token_blob` yet, for the same
reason as `reset_blob`: the screens that would call it are not built.

**Requirement rows:** `REQ-FWHUB-110` (the hub's dispatch, verification and replacement) and `REQ-FWHUB-111` (the builder and signer in the shared
core), §10.1, written with the code that meets them (`CLAUDE.md` §18, §21).

### 4.9 The profile-unlock command: the profile blob *(built, Rev 156; `OI-PRIV-34` (NP-PRIV-ANALYSIS-004); `REQ-FWHUB-139`)*

> **Rev 156 (2026-12-20): specified and built; no app can use it yet.** The design is `NP-FW-EMMC-002` §C.8, which the principal's
> rulings of 2026-11-23 and 2026-11-24 on `OI-PRIV-34` (NP-PRIV-ANALYSIS-004) fix (`docs/human-input/oi-priv-34-several-users-one-helmet.md` §8,
> §10): one key per person on a shared helmet, opened on this helmet by that person's credential. The dispatcher, the verifier (steps 1 to 6),
> the open (steps 7 to 9) and the open profile are `np_profile_cmd.c`, `np_profile_open.c` and `task_protocol_rx`; the store's unlock is
> `np_uhdr_profile.c` (§C.8.6). **What still stops every open on a device:** no command creates a profile, and no app calls the phone's
> stage (§4.9.6).

> **Rev 157 (2026-12-20): the salt is decided, and the helmet serves none** (the user, 2026-12-20, `OI-PRIV-34`
> (NP-PRIV-ANALYSIS-004)). The app keeps each profile's phone salt; the record's salt stays on the helmet for the hub's stage
> (`NP-FW-EMMC-002` §C.8.9). The phone stage, the app's salt book and this blob's builder are built in the shared core, with golden
> vectors this verifier's tests read (§4.9.6).

> **Rev 159 (2026-12-21): a C2 patient's salts travel on a patient salt card** (the user, 2026-12-20, `OI-PRIV-34`
> (NP-PRIV-ANALYSIS-004); `NP-FW-EMMC-002` §C.8.10), so any of a clinic's tablets can open their profile and the clinic keeps no salt.
> The card is read by the tablet's camera and never sent to the helmet; this verifier is unchanged (§4.9.6).

**Why a command exists.** A person's UHDR on a shared helmet is sealed under that person's profile key, which the helmet opens only with that
person's credential (`NP-FW-EMMC-002` §C.8.2). Until this command, nothing on the hub opened a profile (§C.8.8, "Not built" (b)), so nothing
could be written to or read from a person's UHDR under their own key.

**It is a fourth blob kind on the protocol upload path, not a new characteristic,** as the reset and token blobs are (§4.7, §4.8): written to
`PROTOCOL_UPLOAD` (0x0008) in the §2.3 framing, reassembled into the same single-slot mailbox, and answered on `UPLOAD_CHECK` (0x0018) with the
blob's SHA-256 and a verdict. No frozen UUID is added (`REQ-SW03-01`).

#### 4.9.1 Layout

All fields packed, multi-byte integers little-endian, as `np_proto_header_t`. The blob is always 104 bytes.

| Offset | Size | Field | Value and rule |
|---|---|---|---|
| 0 | 4 | `magic` | `NP_HUB_PROFILE_MAGIC` = `0x4E504855` (`"NPHU"`), encoded as `NP_HUB_PROTO_MAGIC` is. Differs from `"NPHP"`, `"NPHR"` and `"NPHT"` |
| 4 | 2 | `version` | 1. Any other value is refused (`NP_HUB_ERR_BAD_VERSION`) |
| 6 | 1 | `request` | `0x01` = open the named profile; `0x02` = close the open profile. Every other value is refused (`NP_HUB_ERR_INVALID_ARG`) |
| 7 | 1 | `reserved` | 0. Any other value is refused (`NP_HUB_ERR_INVALID_ARG`), so no byte of the blob is unpinned (§4.4's reason) |
| 8 | 32 | `device_serial` | the helmet's serial, as in the descriptor header (§4.2) |
| 40 | 16 | `challenge` | the one-time upload challenge (`REQ-FWHUB-97`), read from the hub on this link, as for the reset and token blobs |
| 56 | 16 | `profile_id` | open: the opaque id of the profile to open (`NP_UHDR_PROFILE_ID_LEN`, `NP-FW-EMMC-002` §C.8.2). Close: all zero |
| 72 | 32 | `credential` | open: the person's credential after the phone's memory-hard stage, [Argon2id](GLOSSARY.md#argon2) with the profile's phone salt, which the app keeps, 32 bytes (`REQ-EMMC2-08`, `REQ-EMMC2-11`, `NP-FW-EMMC-002` §C.8.9). Close: all zero |

- **No signature.** A blob signed by an app would prove which app sent it, not which person; a user pairing holds no signing key (§2.6), and the
  person is proved by the credential. A close carries nothing to prove: it only narrows what is open.
- **The profile is named by its opaque id, never by a slot and never by a name.** The slot is the hub's; the id is the profile record's
  (§C.8.2). The app's active-user tag never opens a profile (§C.8.2, `OI-PRIV-29` (NP-PRIV-ANALYSIS-004)).
- **The credential is a secret on the wire.** It travels only over the encrypted BLE link (step 3), sits in the mailbox only while the blob is
  lent, and is zeroed with it at release (`REQ-FWHUB-84` (a)). The hub copies it nowhere.

#### 4.9.2 Why a type confusion is impossible by construction

1. **Distinct magics, each checked first by its own verifier.** The dispatcher sends `"NPHR"` to the reset verifier, `"NPHT"` to the token
   handler, `"NPHU"` to this one and anything else to the descriptor path; each refuses every magic but its own as `NP_HUB_ERR_BAD_MAGIC`.
2. **The lengths differ too.** A profile blob is 104 bytes; a token blob is 184; a reset blob is `152 + 49n`.
3. **A profile blob never reaches the runner, the safety MCU, the wipe or the token.** It is not a session: no command is parsed and no session
   signature frame (§7.3) is sent. It writes nothing but the named profile's own attempt count (§C.8.6).

#### 4.9.3 Replay

`challenge` (one outstanding, consumed at the take, used once: `REQ-FWHUB-97`) refuses a recorded blob on this helmet after any later upload,
and `device_serial` refuses it on another helmet. A recorded open is in any case only as good as the credential it carries, which the per-profile
attempt limit already treats as a guess if it is wrong.

#### 4.9.4 Verification, in order

The hub takes the blob from the mailbox and runs these checks in this order. The first that fails refuses the blob and publishes the verdict on
`UPLOAD_CHECK`. Steps 0 to 5 change nothing; a refusal at steps 7 to 9 leaves no profile open.

| Step | Check | Refusal | What it stops |
|---|---|---|---|
| 0 | Taking any blob from the mailbox consumes the current challenge | — | a refused blob retried with the same challenge |
| 1 | the first four bytes are `"NPHU"` | `BAD_MAGIC` | — |
| 2 | length ≥ 104; `version` = 1; `request` is `0x01` or `0x02`; `reserved` = 0; length = 104; a close's `profile_id` and `credential` are all zero | `INVALID_ARG` / `BAD_VERSION` | a field whose length or value is not pinned |
| 3 | the blob arrived over BLE on an encrypted link, as the mailbox recorded it (§2.3, `REQ-FWHUB-102` (c)) | `TRANSPORT_REFUSED` | a credential over USB-C CDC, which has no encryption (`CLAUDE.md` §23). Lifted when USB-C carries payload encryption (`OI-SIMFW-71`), and not before |
| 4 | the helmet reads its own serial, it is not all zero, and it equals `device_serial` | `WRONG_DEVICE`; `SERIAL_UNKNOWN` (`REQ-FWHUB-90`'s rule) | a blob written for another helmet |
| 5 | `challenge` equals the challenge consumed at step 0, and one was outstanding | `CHALLENGE` | a recorded blob replayed on this helmet |
| 6 | no session is loaded or running (the session lease is not held) | `SESSION_ACTIVE` | a command changing whose session is running (§4.9.5) |
| — | a close closes the open profile, if any, and is `ACCEPTED`. An open closes the open profile first, then: | | |
| 7 | a profile with `profile_id` is on this helmet (`np_uhdr_profile_find()`); a slot that cannot be read means the id cannot be ruled out | `PROFILE_UNKNOWN`; `STORE_IO` | — |
| 8 | the store's unlock (§C.8.6): the profile is LIVE; its back-off has elapsed; the attempt is charged to its count before the credential is tested; the credential opens wrap 1 | `PROFILE_DORMANT` (imported, opens only with its recovery code, §C.8.4); `LOCKOUT` (not tested, not charged); `CREDENTIAL` (charged to that profile only); `STORE_IO` (record unreadable, malformed or rolled back) | an online guess at a credential faster than `REQ-EMMC2-05` allows, and one person's failures locking out another |
| 9 | the link the blob came over has not ended while step 8 ran (the mailbox's link record, §4.9.5) | `CHALLENGE` | a profile left open for a link that is gone, or handed to the central that connects next |

**The new statuses, as built:** `NP_HUB_ERR_PROFILE_UNKNOWN` (-54, reason 54), `NP_HUB_ERR_CREDENTIAL` (-55, reason 55), `NP_HUB_ERR_LOCKOUT`
(-56, reason 56), `NP_HUB_ERR_PROFILE_DORMANT` (-57, reason 57). The shared core names none of them yet, so an app shows each as `other` until its
screens are built. **What a refusal tells the sender:** whether a profile id is on the helmet, whether it is dormant, and whether it is locked
out. The ids are 128 random bits and the warranty owner's list already names them (§4.7.5), so nothing is told that a guesser could use; how
long the back-off has left is not told (`np_uhdr_key_unlock_wait_ms()` has no profile counterpart yet).

#### 4.9.5 The open profile

- **One profile is open at a time, and only for the link that opened it** (`REQ-FWHUB-139` (d), (e)). The hub serves one central (`REQ-FWHUB-81`
  (d)), and the guest ruling makes an open profile a property of the connection: the guest list is served "only to an app that has opened a
  profile on this helmet in the current connection", and every session run with no app connected is a guest session, whoever last unlocked
  (`NP-FW-EMMC-002` §C.8.3, `OI-PRIV-83`). So the profile closes when the link ends (`np_gatt_on_disconnect()`), when a close arrives, and when
  another open arrives, which closes it **before** its own attempt, so a refused open leaves nothing open.
- **An open is committed only if its link is still up** (`REQ-FWHUB-139` (f)). Step 8 runs the hub's Argon2id stage, which takes long enough for
  the link to drop and another central to connect. The mailbox therefore records, with each blob, which link it came over: a count of the
  transport resets the link layer makes at every disconnect, taken when the blob completed (`np_transport_lent_link_current_locked()`). The open
  is committed only if no reset has happened since, and the check and the commit are one critical section, the one the reset itself takes. A
  blob completed on a link that dropped before the take is already refused at step 5, because the disconnect discards the challenge
  (`REQ-FWHUB-97` (e)).
- **No command changes whose session is running** (`REQ-FWHUB-139` (g)). While the session lease is held, an open and a close are both refused
  and the open profile stays as it is. What happens to a session's UHDR when its link ends mid-session is the log backend's question, decided
  with it (`NP-FW-EMMC-002` §C.8.8).
- **The key lives in one place.** The open profile's key is in `np_profile_open.c`'s static context, in [SRAM](GLOSSARY.md#sram), read and written only inside the
  mailbox's critical section, and zeroed at every close. `np_profile_open_id()` reports which profile is open and never the key.

#### 4.9.6 The app's side, and what is not built

| Stage | Where it happens | What the profile blob has to do with it |
|---|---|---|
| 1. Salt | The phone's stage needs a salt and its Argon2id parameters (`REQ-EMMC2-08`) | **Decided: the app keeps the salt, and the helmet serves nothing** (the user, 2026-12-20, `OI-PRIV-34` (NP-PRIV-ANALYSIS-004); `NP-FW-EMMC-002` §C.8.9). The app draws a phone salt at create, re-bind and credential change and keeps it per helmet serial and profile id; the parameters are the shared core's constants. The record's salt never leaves the helmet. With no salt kept the app sends nothing, and the profile opens only by its recovery code. Built in the shared core (`REQ-EMMC2-11`, `REQ-EMMC2-12`); the platforms' storage of the book is not |
| 2. Credential | The phone (C1) or a passphrase on the clinic's tablet (C2) gives the credential, and the phone's stage runs over it | The stage is built in the shared core (`profilePhoneStage`); what C1 yields is not (`NP-FW-EMMC-002` §C.8.1) |
| 1a. Salt at a clinic | A C2 patient at any of a clinic's tablets | **Decided: the patient carries a salt card** (the user, 2026-12-20, `NP-FW-EMMC-002` §C.8.10): one card, issued at enrolment with the recovery code, with an entry for every helmet the patient is enrolled on, each sealed under a key the helmet's serial gives. The tablet reads it with its camera, finds the entry for the helmet whose serial it reads, and keeps nothing after the session. With no entry it sends nothing: no salt is ever tried against this verifier to find the right one, since each wrong one is a charged attempt (step 8). Nothing on the helmet changes: the card never crosses the link. Built in the shared core (`REQ-EMMC2-13`, `REQ-EMMC2-14`) with the tablet's session holder (`REQ-EMMC2-15`); the camera, print and screens are not |
| 3. Command | The app reads the challenge, builds the blob and writes it | The builder is the shared core's (`profileOpenBlob`, `profileCloseBlob`); steps 0 to 9 here |
| 4. Use | On `ACCEPTED`, the profile is open on this link | Nothing reads it yet: the log backend does not seal under it, and the guest list is not built (§C.8.8) |

**Not built either:** creating a profile, re-binding a dormant one with its recovery code, and changing a credential over the wire; the store
does each (§C.8.6), and each needs a command of its own. **Each of the three must carry the phone stage's output under a salt the app drew
for that command and never one the hub served** (§C.8.9), and **create must return the new profile id with the recovery code**, so the app can
file its salt under it. The shared core's builder writes the profile blob, and `common/testdata/profile-blob-golden.json`, which it
makes, is read by `np_profile_cmd_tests`, so the builder and this verifier agree on the bytes.

**Requirement row:** `REQ-FWHUB-139`, §10.1, written with the code that meets it (`CLAUDE.md` §18, §21).

---

## 5. Session runner

### 5.1 States

`np_session_state_t`: `IDLE` → `LOADING` → `VERIFYING` → `RUNNING` → `STOPPING` →
`COMPLETE` | `FAULT`, plus `PAUSED`.

These are **enum values and never bit flags.** `np_safety_session_status_bits()` exists because
writing a state enum into the heartbeat's `session_status` byte was a live bug: `NP_SESSION_RUNNING`
(= 3) asserts `ACTIVE|CVNS_REENABLE`, and `NP_SESSION_PAUSED` (= 4) asserts `GEOM_REQUIRED`.
`REQ-FWHUB-11`: **the `session_status` byte is only ever built by
`np_safety_session_status_bits()`, followed by `np_safety_session_status_with_seq()`**, which places
the heartbeat sequence counter in bits 5–7 (Rev 11, §7.1).

That mapping carries one non-obvious rule. `ACTIVE` is asserted for `RUNNING`, `PAUSED` **and**
`STOPPING`. The safety MCU resets per-session state — session signature, charge accumulator,
impedance checks — on the `ACTIVE` 0→1 transition. If `PAUSED` dropped `ACTIVE`, a pause/resume cycle
would **zero the charge accumulator mid-session**, which is charge-limit circumvention by an
ordinary user action. `STOPPING` stays active through the shutdown wait (§5.5).

### 5.1a The operating modes are not states (2026-11-30)

`CLAUDE.md` §4.6 names four operating modes: **Connected**, **Programming**, **Autonomous** and **Download**. They are not
mutually exclusive states, and the hub holds no variable for any of them. What the hub has is the session runner (§5.1)
and, separately, whether a device is connected; a change of connection never changes the session state. The four names label parts
of that picture, and they overlap:

| Name | What it is in the hub | Built? |
|------|-----------------------|--------|
| **Connected** | The helmet is connected to a device (phone, tablet or computer), whatever the link: USB-C, Bluetooth or Wi-Fi (the user, 2026-12-01). Any session state can be connected. **Only Bluetooth is built:** `np_gatt_on_connect` (`np_gatt_server.c`) tracks an encrypted BLE link; no USB-C CDC driver or host detection exists, and nothing for Wi-Fi (§2.5, `OI-FWHUB-43`). The device is notified `SESSION_PROGRESS` and `SESSION_HOLD`; there is no EEG or HRV stream, so the "<1 ms streaming" of §4.6 is not built. | Bluetooth: yes. USB-C, Wi-Fi, streaming: no |
| **Programming** | One event, not a state: a protocol upload (`PROTOCOL_UPLOAD`), which passes through `LOADING` and `VERIFYING` and, when it is accepted, **starts the session at once**. There is no separate Start command (`np_runner_load` posts `NP_EV_SESSION_START`; `task_hub_control` runs it). An upload while a session holds the lease is refused (`NP_HUB_ERR_SESSION_ACTIVE`). | Yes |
| **Autonomous** | The helmet running with no device connected. A run control on the helmet starts **the last loaded protocol**, with no device involved, as many times as the wearer likes (the principal, 2026-11-23, `docs/human-input/oi-priv-31-protocol-freshness.md` §1a; the user, 2026-12-01). A session started from a device also carries on when the device goes (SWR-SS-05). **Not built** (`OI-FWHUB-42`): the hub has no run control (the control hub's "single rear toggle" has no stated function), the protocol is wiped at every session end (`REQ-FWHUB-84`, `wipe_session_plaintext`) and stored nowhere, and the header's `NP_PROTO_FLAG_AUTONOMOUS` bit is read by no firmware. What power-up after a cable pull does is not specified. | Carrying on without a device: yes. Starting without one: no |
| **Download** | Retrieving EDF+ and parameter logs after a session. The hub writes the EDF+ session file but publishes no characteristic and no CDC reply for it (§2.5), so no download path exists. | No |

The diagram shows each state and each transition, with one line for every combination of party and action: the warranty
owner, the user (wearer), or the hub itself. The parties are the documented roles (SWR-SS-05 pause, resume and stop are
the user's; SWR-SS-09 panic is whoever administers the session; a factory reset is the warranty owner's alone,
`NP-FW-EMMC-002` §B; the admin pairing is the owner's, `OI-SIMFW-71` Q8). **The hub does not tell the parties apart**:
any app on an encrypted link may send any of these writes (`OI-FWHUB-32`). Source: `docs/diagrams/np_operating_states.dot`.

![The hub's operating states: the session runner's states with and without an app linked, and the transitions between them by warranty owner, user and hub; the four operating-mode names label overlapping parts of the picture](diagrams/np_operating_states.svg)

### 5.2 Load

`np_runner_load()` refuses while `RUNNING` or `STOPPING` (`NP_HUB_ERR_SESSION_ACTIVE`), then parses,
checks the tier (`np_protocol_tier_admit()`, `REQ-UPG-01`) and the hardware version
(`np_protocol_hw_version_admit()`, `REQ-FWHUB-62`, *Rev 26*), the layout and addresses (`REQ-FWHUB-64`), the
photic zone (`REQ-FWHUB-66`) and, last, every command against the limits the drivers hold
(`np_cmd_limits_admit()`, `REQ-FWHUB-78` (g), *Rev 58*), each clearing the descriptor and releasing the lease
on a refusal, sorts by `start_ms` (`np_protocol_sort_cmds()`), and posts `NP_EV_SESSION_START`. *(Rev 152,
`REQ-FWHUB-124`; `OI-PRIV-41` point 10, the principal, 2026-12-12: after the limits, the last check draws the session's
UHDR ID, `np_log_session_draw_id()`, and a protocol whose session cannot be named is refused with
`NP_HUB_ERR_NO_SESSION_ID`, reason 53, the same way. Once one has been refused, every load is refused with that status
first, straight after the boot refusal and before the lease is claimed, until the hub restarts.)* *(Rev 160, `REQ-SW02-24` (g) (`NP-SW-001`); `OI-PRIV-32` (NP-PRIV-ANALYSIS-004), the principal, 2026-12-20, Q2.2 (b) of `docs/human-input/oi-priv-32-normal-boot-floor.md`: when the bootloader handed over an image below the rollback floor (`np_image_floor.h`, read once at bring-up after `np_log_init()`, which writes one SHDR fault record with code 58), every load is refused with `NP_HUB_ERR_IMAGE_BELOW_FLOOR`, reason 58, straight after the session-ID refusal and before the lease is claimed, until the hub restarts on a current image. An unreadable floor, or no sealed hand-over, runs sessions as before. Likewise when the hand-over says the image is a candidate whose OTA trial failed, booted as the last resort (`REQ-SW02-24` (h), the principal, 2026-12-21): one SHDR fault record with code 59, and every load refused with `NP_HUB_ERR_IMAGE_TRIAL_FAILED`, reason 59, after the floor's refusal.)* The descriptor
lives in the statically-allocated `np_runner_ctx_t` in `.bss` — which the application linker script
places in the OCRAM2 staging reservation. **There is no external [SDRAM](GLOSSARY.md#sdram) on this device**
(`OI-SWCI-46`), and three comments in this codebase once described a placement the compiler was never
asked for.

### 5.3 Run loop

```
reset cVNS re-enable manager   ← no cutoff/confirm state may cross a session boundary
state := RUNNING; start_tick := now
write UHDR session-start + SHDR SESSION_OPEN, both synced   ← §6.1, Rev 9
    no ID for it → end now: nothing asked of the safety MCU, no record, FAULT   ← REQ-FWHUB-124 (b), Rev 152
reset the commanded-vs-delivered cross-check                ← §8.3.1, Rev 9
send per-channel electrode geometry to the safety MCU   ← §5.4
loop:
    if NP_EV_SESSION_ABORT | NP_EV_SAFETY_FAULT  → break
    dispatch every command with start_ms ≤ elapsed_ms   ← slot → registry; socket → §3.4
        and write each to UHDR as a commanded-dose record (accepted or refused)   ← Rev 9
    process_stops(elapsed_ms); np_sock_disp_process_stops(elapsed_ms)
    every NP_RUNNER_TELEM_INTERVAL_MS: telemetry() each present slot → np_log_telemetry()
        → np_stim_xcheck_observe(); on a new divergence, one SHDR flag   ← §8.3.1, Rev 9
    if a cVNS command is active: np_mod_cvns_tick(hal_now_ms, hal_now_unix)
    sleep ms_until_next_event(), clamped to ≥ NP_RUNNER_TICK_MS (5 ms)
                                 and to ≤ NP_CVNS_STIM_TICK_MS while cVNS is active
```

Each dispatched command registers an auto-stop at `start_ms + duration_ms` in `stop_at_ms[slot]`; a
later command for the same slot **overwrites** the stop time rather than stacking. `process_stops()`
calls `control(slot, NULL, 0)` — the stop convention — and de-requests that slot's safety enable bit.

Two details that are decisions:

- **`stop_at_ms[slot] == 0` is the "no stop pending" sentinel**, which is why §4.4 rejects a wrapping
  `start_ms + duration_ms` at the parser. The guard is at the edge because by the time the runner
  holds the value, 0 is indistinguishable from "none".
- **The cVNS tick uses the CVNS HAL clocks, not the runner's session-relative clock.** The
  Pan-Tompkins R-R timing depends on being in the same free-running millisecond domain the [PPG](GLOSSARY.md#ppg) ISR
  stamps samples with. Two clocks that merely agree in rate are not the same clock.

### 5.4 Electrode geometry hand-off (`OI-CHARGE-02` / `-04`)

Before **any** enable is requested, the runner scans the already-verified descriptor for the two
modalities whose electrode geometry the safety MCU cannot infer, and sends per-channel electrode
**area** via `np_safety_spi_send_channel_limits()`.

**Area only — never a pre-computed limit.** Both density constants (150 mC/cm² per session, 40 µC/cm² per phase) stay resident on the
Class C safety MCU, which derives the limit itself. Sending a limit would move a Class C constant
onto the Class B side.

| Channel | Source of the area | Behaviour |
|---|---|---|
| `NP_SAFETY_CH_CLIN_STIM` (13) | implied by the [HD-tDCS](GLOSSARY.md#hd-tdcs) montage code — ring / bilateral 4×1 use 3.5 mm electrodes | fixed `NP_HD_SMALL_ELECTRODE_AREA_MCM2` = 96 milli-cm², **floored** so the derived limits can only err low |
| `NP_SAFETY_CH_TDCS` (6) | the signed descriptor (`electrode_area_mcm2`), which carries the pad area of the hardware profile the descriptor was compiled for (`TES_PAD_AREA_CM2`, `hardware/profiles/hw-v<N>.json`; `NP-NPPS-REF-001` §4.5). A protocol states none | **the smallest declared area wins** across several tDCS commands |
| `NP_SAFETY_CH_BES_TACS` (5) — **Rev 3** | the fixed pad constant `NP_BES_ELECTRODE_AREA_MCM2` (25 cm², [PROVISIONAL](GLOSSARY.md#provisional-placeholder-uncalibrated-unvalidated), `OI-CHARGE-07`) | **gated** on its own bit (`OI-MMSOCK-02`): a pad is a fixed product part, so firmware may hold its area — but the MCU is no longer left to assume it |
| `NP_SAFETY_CH_VNS_HRV` (7), `NP_SAFETY_CH_CVNS` (10) | fixed constants, 0.5 cm² and 2 cm² (`OI-CHARGE-07`) | not gated; **sent in every session that commands them** (Rev 3 — see below) |

**The scan is `np_chan_decl_build()` (Rev 3).** It was inline in `np_runner_run()`, which is ARM-cross-only
and reached by no host test, and it arms Class C gates — so it was extracted to `src/np_chan_decl.c` and
is tested by `np_chan_decl_tests`. The runner arms the gates it returns, then sends the area frame, then
the waveform frame, in that order.

**Every area it computes is sent (Rev 3, `REQ-FWHUB-37`).** Until Rev 3 the area frame went out only
when the session held an HD-tDCS or tDCS command. The fixed BES, VNS and cervical-VNS areas were computed
into the frame and then **dropped in every other session**, and the safety MCU enforced its 25 cm²
fallback: 50× looser than designed on the 0.5 cm² auricular clip, 12.5× on the cervical collar. At rated
VNS parameters the per-phase charge is ~3 % of even the intended ceiling, so no dose exceeded a limit —
but the Class C argument that divides by 0.5 cm² (`OI-CHARGE-07`, `NP-HW-VNSCLIP-001` §5.2) was not what
ran. `RISK-FWHUB-15`. Falsified: restoring the old send rule fails the VNS-only and cervical-VNS-only cases.

T1 tDCS pad area is not implied by anything else the descriptor carries — `electrode_pair` names
10-20 sites, not pad sizes — so it travels in the signed descriptor, and the app pre-flight and this
enforcer divide by the same declared number.

**Where a fixed part's area comes from (Rev 125, `REQ-FWHUB-104`).** The BES/tACS pad, the auricular clip,
the cervical collar and the HD-tDCS electrode are fixed parts, so their areas are hardware design constants of the helmet
hardware version, held in `hardware/profiles/hw-v<N>.json` with the other design constants (`OI-HWPROF-01`). The apps compile
and validate against that file, and `scripts/sync-constants.ts` writes `firmware/common/include/np_hw_profiles.h` from it, so
`np_chan_decl_build()` declares the area the app checked the protocol against, for the version the descriptor was compiled
for (load has held that equal to the helmet's, `SWR-HV-08`). The runner refuses a helmet whose version has no profile at
load (`np_chan_decl_admit()`, beside `np_layout_admit()`), with `NP_HUB_ERR_NO_LAYOUT`: the cause and the remedy are the
layout refusal's (the firmware does not know this version). A descriptor that reached the scan without one declares
`NP_CHAN_DECL_AREA_UNKNOWN_MCM2` (1 milli-cm², the smallest the field carries) for every fixed part, never 0, which would be
the MCU's 25 cm² default: the strictest budget, so the channel is cut. The tDCS area is not a fixed part's in this sense:
it travels in the signed descriptor, compiled from the same profile figure (`NP-NPPS-REF-001` §4.5). **The runner holds it to
that figure at load (Rev 134, `REQ-FWHUB-106`; the principal, 2026-12-09):** `np_chan_decl_check_profile()`
refuses a protocol any of whose tDCS commands carries an area other than the profile's for the descriptor's version, with
`NP_HUB_ERR_HW_PROFILE_MISMATCH`, and leaves nothing behind. Such a descriptor was compiled against another copy of the
profile, so the app and the helmet's software are out of step; enforcing it at its own figure would give a larger area a
looser budget than the pad allows. The same check refuses, with the same status, a tDCS or BES/tACS command naming a site
code the version's `TES_SITES` list does not have (Rev 144, `REQ-FWHUB-135`): the core writes no such code, so
one was compiled against another site list, and the hub would drive a site nobody chose.

**The fail-closed gates are the point.** A tDCS command declaring **no** area leaves `area_mcm2` at 0
("keep default" to the MCU) *while still arming the tDCS geometry gate*, so the MCU never grants
`TDCS` at all. Silently running such a protocol against the 25 cm² fallback is the fail-**open**
behaviour `OI-CHARGE-03` rejected. The **three** gates are deliberately **separate flags**
(`set_geom_required` for `CLIN_STIM`, `set_geom_required_tdcs` for `TDCS`, and — Rev 3 —
`set_geom_required_bes` for `BES_TACS`) because the gates are per-channel: declaring tDCS geometry must
not gate off clinical tACS, which shares the `CLIN_STIM` enable bit and declares no geometry, and a tDCS
area must not open the BES gate.

### 5.5 Shutdown

On completion or abort: `state := STOPPING` → `np_safety_spi_disable_all()` → `control(slot, NULL, 0)`
on **every** slot (each module's own stop) → `np_sock_disp_stop_all()` on every active socket → wait `NP_RUNNER_SHUTDOWN_MS` (5 s) → flush all
stops → finalise the UHDR and SHDR records → `np_log_session_end()` → `np_log_flush()` →
`COMPLETE` or `FAULT`.

`np_safety_spi_disable_all()` comes **first**, before the module stops. The enable lines are the
thing that matters, and because every request goes first, the next heartbeat takes every line away
whatever a module's stop asks of its hardware. **A stop is therefore a cut, tDCS included.** The
tDCS driver's stop asks the hardware for a 30 s ramp to zero, but it withdraws its own enable request
in that same call (`np_mod_stim.c`), so a tDCS command that ends mid-session (`process_stops`) is cut
the same way. Only a pause ramps tDCS down, with the enable held (`SWR-SS-05`). What a stop should do
is not decided here: `NP-DT-001` `DI-SAFE-07` states a 30 s ramp down that no stop path performs, and
`OI-FMEA-08` asks what that input binds.

`REQ-FWHUB-12`: `abort_reason` is authoritative on `s_ctx`, not on the record. The session-end block
overwrites `uhdr.abort_reason` from `s_ctx.abort_reason` unconditionally, so a driver writing the
record field directly has its value erased before it is ever logged. The abort reason goes to the
UHDR record only. The SHDR record gets no duration, abort reason or modality mask (`REQ-FWHUB-89`, §6.1).

### 5.5a How a session's end reaches the status indicators, and stealth mode (`REQ-FWHUB-85`, `REQ-FWHUB-86`)

> **Rev 74 (2026-11-21), `OI-PRIV-37` (NP-PRIV-ANALYSIS-004, finding M12).** Before this revision every
> abort reason but `NONE` returned `NP_HUB_ERR_SAFETY_FAULT`, so a person pressing Stop, or a pause outlasting the owner's
> limit, lit the red fault indicator; and stealth mode (CLAUDE.md §4.7) did not exist in the firmware.

**The end status.** `np_runner_run()` returns `np_runner_end_status(abort_reason)`: `NP_HUB_OK` for `NONE`,
**`NP_HUB_ERR_STOPPED`** for `NP_ABORT_USER` and `NP_ABORT_PAUSE_TIMEOUT`, and `NP_HUB_ERR_SAFETY_FAULT` for every other
reason. The list of non-faults is closed: a reason added later is a fault until it is decided otherwise. Both ends were
asked for (by the person, or by the owner's limit), so neither is a fault. What is **not** changed: the session state is
still `FAULT` for any reason but `NONE`, and the `SESSION_PROGRESS` frame the app reads carries that state; whether a stop
should end `COMPLETE` instead is an app-visible change and is left open in `OI-PRIV-37`. The records keep `abort_reason`
unchanged.

**The indicators** (`np_status_led.c`, the only caller of `np_hal_status_led_set`). It keeps what the hub is doing
(idle, in a session, or a fault latched until the next session starts) and whether stealth is on, and shows:

| Hub | Stealth off | Stealth on |
|---|---|---|
| idle | `NP_LED_IDLE` | `NP_LED_OFF` |
| session | `NP_LED_SESSION` | `NP_LED_OFF` |
| fault latched | `NP_LED_FAULT` | **`NP_LED_FAULT`** |

**Every fault fires,** not a chosen subset: CLAUDE.md §4.7 says safety faults always fire, `NP-IFU-001` IFU-10 says stealth
never hides a fault, `NP-DT-001` DI-SAFE-09 says safety faults cannot be suppressed by stealth, and `NP-SW-FAULTMSG-001` §1
has one fault state for every fault. A stealth change neither hides nor clears a latched fault. The heartbeat task's
non-recoverable safety fault goes through the same module (`np_status_led_fault()`).

**Stealth is set** over `STEALTH` (0x0022, READ/WRITE 1 byte, encrypted link only, §2.5): bit 0 on; any other bit is
refused. **It is held in RAM only and every boot starts with it off**, so the indicators are visible after a restart. A
stealth preference is a fact about the person (CLAUDE.md §5.1: when in doubt, UHDR), so it is not written to Config or
SHDR; where it would persist, if it ever does (the UHDR partition), and how an Autonomous session started after a power cycle
keeps it, are open in `OI-PRIV-37`. Failing visible is the conservative direction.

**Not built, and recorded in `OI-PRIV-37`:** the amber pulse that mirrors session frequency (`hardware-detail.md` §4.7;
when built it is a session indicator, so stealth suppresses it); the indicators stealth must never suppress (the [IRLT](GLOSSARY.md#irlt)
triple pulse, `NP-FW-EMMC-002` §F; the bench-mode state, `NP-FW-BENCH-001` D-8; the gated-protocol annunciator,
`NP-PWRSRC-001` §6.12); the app's stealth control, its locale keys, and which person the app lets set it. The LED HAL is
`OI-HUB-MAIN-02`.

### 5.6 What the runner cannot dispatch — and the power gate (Rev 2)

**Rev 1 recorded here that `dispatch_command()` handled `NP_PROTO_TARGET_SLOT` and nothing else**, so
that no transcranial PBM command of either addressing form could reach an emitter (`OI-FWHUB-01`).
Rev 2 routes socket-addressed commands to the registry of §3.4. What remains true, and is the reason
this section keeps its number:

**A refused command is logged and kept out of UHDR.** Any command the socket registry refuses — at
placement, at power, or on a driver fault — is logged as an SHDR fault **against
`NP_HUB_SLOT_NONE`** with the refusing gate's status as the fault code, sets `NP_ABORT_MOD_FAULT`, and
does **not** set its bit in `uhdr.mods_active_mask`. UHDR is the patient's dose record; a command that
was refused must not appear in it as delivered. A socket **stop** that succeeds is dispatched but
delivers nothing, so it does not set the bit either. A target kind the parser does not know is
unreachable (§4.4) and is refused the same way.

**Every transcranial drive command is refused today, at the power gate, and that is deliberate.**
`NP-HW-HEXTILE-001` §9.3: *"A global concurrent-power governor is required in firmware … The compiler
and the session runner both need a power-budget check against the negotiated USB-C PD contract."*
While no socket command could reach an emitter, that requirement was latent. §3.4 removes the barrier
that made it latent, and the protocol library would not survive the change: `NP-SES-PWR-001` found
17 of 20 transcranial protocols over the 40 W emitter budget by 1.25×–40×, and
`scripts/check-pbm-power.ts`, re-run on the live library at this revision, reads **20 of 23 over, 2
within, 1 indeterminate** — every one of which compiles clean.

The governor cannot be written yet, and a plausible one would be worse than none:

- it must be denominated in **watts against the negotiated PD contract**, not a tile count — per-tile
  draw spans 1.3–25.0 W, so the concurrent ceiling spans 1–32 tiles (`OI-HEXTILE-09`,
  `NP-PWR-BUDGET-001` D-4) — and there is no PD-contract seam on this processor yet;
- its input is **undefined** for `frequency: 0Hz` combined with `duty_cycle:`, a 4× swing across a
  fifth of the library (`OI-SESPWR-03`, which blocks `OI-HEXTILE-09`);
- its per-tile watts derive from emitters that are **not selected** (`OI-HEXTILE-02`), so every
  coefficient would be a design target presented as a limit.

So `src/np_pbm_power_gov.c` defines `np_pbm_power_admit()` to **refuse every load**, and
`np_socket_dispatch_tests` asserts that the definition which ships does so (`REQ-FWHUB-35`). The
dispatch path is complete and closed by default — the shape of the `StudyDescriptorVerifier` that
ships refusing everything (CLAUDE.md §6.3), so the path cannot be opened without supplying the check
it exists to hold. **Consequence, stated plainly:** a transcranial PBM protocol still does not execute
on this firmware; the reason is now one function body rather than a missing registry. `OI-FWHUB-09`,
blocking. Stops never reach the governor.

---

## 6. Session log

### 6.1 Buffers and record tags

Two 4 KiB static buffers (`s_uhdr_buf`, `s_shdr_buf`), each record prefixed by a one-byte tag:

| UHDR tags | | SHDR tags | |
|---|---|---|---|
| `0x10` session start | `0x15` stim | `0x80` session end | `0x83` zone auth |
| `0x11` session end | `0x16` visual | ~~`0x81` PBM health~~ *(retired)* | `0x84` [NTC](GLOSSARY.md#ntc) peak |
| `0x12` EEG band | `0x17` EEG impedance | `0x82` fault | ~~`0x85` EEG calibration~~ *(retired)* |
| `0x13` PBM dose | `0x18` adaptation event | | `0x86` session open *(Rev 9)* |
| `0x14` VNS/HRV | `0x19` command *(Rev 9)* | `0x87` PBM tile health *(Rev 15)* | `0x88` PBM session counts *(Rev 15)* |
| `0x1A` PBM socket *(Rev 15)* | `0x1B` HRV session *(Rev 19)* | `0x89` count unsaved *(Rev 152)* | |

**`0x19` command — the [commanded dose](GLOSSARY.md#commanded-dose) (Rev 9, `OI-FMEA-09`).** The runner writes one record per
dispatched command: `session_ms` (4), `mod_type`, `target_kind`, `slot_id`, `accepted` (1 each),
`params_len` (2), the signed `params`, and for a socket command its socket mask. `accepted` is
false when the registry refused the command, so a refused drive is on the record as refused and
never as delivered. The module caps are fixed firmware constants, so this record and the firmware
version reproduce the commanded current the safety MCU integrated. UHDR only: it is the treatment
the person received ("protocol parameters used", `data-architecture-detail.md` §5.1).

**`0x16` visual (Rev 71, `OI-PRIV-22` of NP-PRIV-ANALYSIS-004, `REQ-FWHUB-88`).** One record per goggles telemetry tick: `session_ms` (4), `eye_open` (1), `ppx_halt` (1). The [photoparoxysmal](GLOSSARY.md#photoparoxysmal-response) halt is a byte of every record, set or clear, and is never written to SHDR. Until this revision a set halt also wrote a `0x82` fault record (code `0xEE`, without the fault queue's modality byte) to SHDR on every tick while it latched: a record that existed only when a neurological predicate was true (`CLAUDE.md` §5.1 rule 2). That write is removed; the halt's device-side effects (LEDs cut, enable withdrawn, session held) are unchanged.

**`0x1B` HRV session (Rev 19, `OI-HRV-03`).** `np_mod_vns.c`'s HRV `end_cb` writes one record when
the HRV library ends its session: the library's `np_hrv_session_record_t`, serialized field by field
in 35 bytes with the tag (`OI-UINT16-01`). Its layout and reader rules are `NP-FW-HRV-001` §8.1.1. The library does not
set `session_start_unix`, so that field is not written. UHDR only: coherence, [RMSSD](GLOSSARY.md#rmssd) and the R-R count
describe the person. The tag is defined with the others in `np_session_log.h`. The declaration is in
`np_log_hrv.h`, so the logger's main header does not depend on the HRV library's types.

**`0x86` session open — the dirty-session marker (Rev 9, `OI-FMEA-09`).** `np_log_session_start()`
writes `SESSION_OPEN` with the device session count. It then appends and syncs both it and the UHDR
start record before it returns, so before the runner dispatches anything. A clean end writes `0x80`
for the same count. **An OPEN with no matching END is a session that did not end cleanly**, whether
from power loss, a hard fault or a [watchdog](GLOSSARY.md#watchdog) reset. A UHDR session file with a start record and no end
record says the same. Without the marker, a truncated log cannot tell "the record was never written"
from "nothing happened", and a reader then has to infer state from an absence (CLAUDE.md §5.1).
The record carries the count only. Its classification is recorded in `data-architecture-detail.md`
§5.1.

**`0x89` count unsaved (Rev 152, `REQ-FWHUB-123`).** The device session count is saved twice at
session start, to Config and to a copy beside the SHDR log (`/shdr.cnt`), because it no longer names the UHDR file
(`REQ-FWHUB-121`) and no file name steps it past a count already used. Bring-up starts from the larger of the two, so
a Config commit that failed before a restart, or a lost Config record, brings no count back, and `0x86` and `0x80`
still pair one to one. When a save fails the session still runs, and `np_log_session_start()` writes `0x89` straight
after `0x86`, durable with it: the count (4) and which save failed (1: bit 0 Config, bit 1 the copy). It carries
nothing about the person or the session. Its classification is recorded in `data-architecture-detail.md` §5.1.

**`0x80` session end — the count, the firmware version and a cause-free stop bit, nothing else (`REQ-FWHUB-89`;
`OI-PRIV-21` and `OI-PRIV-22` (NP-PRIV-ANALYSIS-004), GitHub #949, #950).** The SHDR session-end record is 10 bytes: the
tag, the device session count (4), the packed firmware version (4) and `stopped_early` (1). It used to carry the session's duration, its
abort reason and the mask of modalities that ran as well. All three describe the person's session:
duration is "session timestamps and duration", the mask is which treatments were received, and the
abort reason names a photoparoxysmal halt (`NP_ABORT_EEG_SEIZURE`), a user stop and a pause
timeout. They are UHDR and stay in the `0x11` record. Consumables are counted from the UHDR mask
(`np_cons_on_session_end()`), so nothing on the device read them from SHDR. The fleet schema
(`ci/shdr/shdr_fleet_schema.sql`) never had a column for them. The rulings are in
`data-architecture-detail.md` §5.1.

**`stopped_early` (Rev 85; the principal, 2026-11-23, `OI-PRIV-22` (NP-PRIV-ANALYSIS-004)).** 0 or 1, in every record. It is 1 when the session
ended on any abort, when a cervical VNS fault stopped that channel (`np_runner_note_early_stop()`, whatever the fault
reason), or when the safety MCU withdrew a grant the hub was still requesting (`np_safety_spi_take_grant_withdrawn()`,
whatever the cause: a cardiac cutoff, a contact check, a [charge ceiling](GLOSSARY.md#charge-ceiling), the tier gate, a corrupt reply). A grant
dropped after the hub's own stop is not a withdrawal. No cause is kept anywhere on the SHDR side: the principal ruled
that SHDR should know a stop happened, because a stop changes the hardware's usage, and should not know why. A cardiac
cutoff, a person's stop, a panic and a hardware fault therefore write the same byte. It replaces the cervical VNS cutoff
code `0xC1` and the fault reasons `cvns_fault_cb` used to write (§6.3, `REQ-FWHUB-91`).

**Retired: `0x81` PBM health and `0x85` EEG calibration (`REQ-FWHUB-89` (b)).** Both were written
from session telemetry on every tick. `0x85` carried the count only, no calibration data, so the
number of records per count was the session's length in seconds. `0x81` took the zone-slot PD
ratio, NTC peak, throttle count and fault mask from session data, which F9 (§6.8) forbids, and its
presence said PBM ran. `np_log_telemetry()` now writes UHDR only for EEG and zone-slot PBM; a
driver fault still reaches SHDR through `np_log_shdr_fault()` with its time discarded (§6.3). The
tag values are not reused. The visual module's conditional photoparoxysmal-halt `0x82` write in the
same function is `OI-PRIV-22` (NP-PRIV-ANALYSIS-004), not this change.

The high bit separates the two spaces, which is not decorative: a tag byte misrouted between
partitions is then a visibly invalid tag rather than a plausible one.

EEG sample blocks **bypass** the buffer and go straight to the HAL — 500 Hz × 8 ch × 3 B = 12 000 B/s
would otherwise be copied through a 4 KiB intermediate for no benefit. **They skip the copy, not the
queue** (Rev 5). `np_log_eeg_sample_block()` first drains the adaptation ring, then hands `s_uhdr_buf`
down with an append and no sync. Every UHDR record logged before a block therefore precedes it in the
session file (§6.5).

**The session file as a reader walks it** *(Rev 151, `OI-NVRAM-29`; NP-SW-001 `REQ-SW03-80`).* A session
file holds no record lengths, so a reader steps from one record to the next by the length this logger writes for each tag.
The table declares those lengths as `np_session_log.c` writes them today; it changes no byte the hub writes. Fields are
little-endian, as the [Cortex-M7](GLOSSARY.md#cortex-m) stores them, and floats are [IEEE](GLOSSARY.md#ieee) 754 single precision, except the EEG block's header.
`common/testdata/session-file-golden.json` holds the logger and the app's reader (`Map2SessionFile`, `common/core`) to this
layout: `np_log_backend_tests` runs three sessions through the logger and must write their bytes exactly, and the
reader's tests walk the same bytes (`NP-CONV-001` §8). A change to any record below fails that test first.

| Tag | Record | Bytes, with the tag | Fields after the tag |
|---|---|---|---|
| `0x10` | session start | 25 | session uuid (16), start time (4), active modality mask (4); always the first record of a file |
| `0x11` | session end | 26 | session uuid (16), duration (4), abort reason (1), active modality mask (4); always the last |
| `0x12` | EEG band | 26 | `session_ms` (4), dominant band (1), five band powers (20) |
| `0x13` | zone-slot PBM dose | 30 | `session_ms` (4), slot (1), a dose per zone slot (5 × 4), [irradiance](GLOSSARY.md#irradiance) (4) |
| `0x14` | VNS/HRV | 21 | `session_ms` (4), RMSSD (4), coherence (4), [heart rate](GLOSSARY.md#heart-rate) (4), impedance (4) |
| `0x15` | stimulation | 18 | `session_ms` (4), slot (1), current (4), charge (4), impedance (4) |
| `0x16` | visual | 7 | `session_ms` (4), eye open (1), photoparoxysmal halt (1) |
| `0x17` | EEG impedance | 37 | `session_ms` (4), an impedance per channel (8 × 4) |
| `0x18` | adaptation event | **not declared** | the whole `np_adaptation_event_t`, padding included, so its size is the compiler's: 28 on the host build |
| `0x19` | command | 11 + n, + 16 when socket-addressed | `session_ms` (4), modality, target kind, slot, accepted (1 each), n (2, at most `NP_HUB_PROTO_PARAMS_MAX`), the n parameter bytes, then the socket mask (16) when the target kind is `NP_PROTO_TARGET_SOCKET_MASK` |
| `0x1A` | PBM socket | 40 | §6.8 (`np_log_pbm_socket()`) |
| `0x1B` | HRV session | 35 | `NP-FW-HRV-001` §8.1.1 |
| `0x1C` | fitting | 43 + n | the fitting frame (`np_session_fitting.h`): format (1, value 2), hardware version (1), rules stamp (39), n (1, 1 to 128), n module bytes |
| `0x1D` | pause | 8 | `session_ms` (4), paused or resumed (1), sockets not restored (2) |
| `0xEE` | EEG sample block | 7 + 24 × n | `session_ms` (4) and n (2), both **big-endian**, then n samples × 8 channels × 3 bytes |

**The adaptation event is the one record a reader cannot step over.** `np_log_adapt_event()` writes the struct whole, so
its length depends on the compiler's enumeration size and alignment, which no build flag fixes: the host build writes 28
bytes after the tag. The app's reader stops at the first one and says so (`REQ-SW03-80` (b)), so a closed-loop session's
dose after its first adaptation is not read. **Owed (Firmware, `OI-NVRAM-29`):** write it field by field with a declared
length, as the HRV session record was (`OI-UINT16-01`), and add its row here.

### 6.2 The routing rule

Routing follows `NP-FW-EMMC-001` Rev 2 §12, and the rule this section enforces is CLAUDE.md §5's:

- **UHDR** — session UUID and timestamps, PBM dose, HRV, coherence, impedance, EEG band power, EEG
  waveforms, eye state, the protocol parameters actually used, adaptation events.
- **SHDR** — device-condition only. **No HR values, no EEG amplitudes, and no timestamps** — only the
  unsigned device session count.

`REQ-FWHUB-13`: **a field on neither list is UHDR** until a positive demonstration that it carries no
user biology is recorded in `docs/reference/data-architecture-detail.md` §5.1. The hub does not get
to decide a new field's class locally.

### 6.3 The unconditional timestamp suppression

`np_log_shdr_fault()` **discards `session_ms` for every caller and every fault type.** Callers pass
0 as belt-and-braces; the discard is the mechanism, and it is unconditional.

This is CLAUDE.md §5.1's second general rule made concrete, and the reason is a defect this programme
already paid for: zeroing `tick_ms` only for `NP_SAFETY_STATUS_CARDIAC` made `count > 0 && tick_ms ==
0` a **self-interpreting one-bit cardiac oracle**. A redaction applied conditionally on a sensitive
predicate leaks that predicate. `REQ-FWHUB-14`: **no SHDR suppression in this program may be made
conditional on the event being suppressed.** This section is the rule `scripts/check-redaction-shape.ts`
is derived from. Since `OI-PRIV-40` (NP-PRIV-ANALYSIS-004) the gate finds every function in device
firmware that calls an SHDR sink and fails one that is not a declared reporting path. It fails a declared
path that names a sensitive status bit or copies a whole safety status word. Writers that [open items](GLOSSARY.md#open-item)
already own are listed by name, each failing once its item closes. **Its reach is partial:** it matches
names, not data flow, and cannot tell whether a field is UHDR (a session duration passes it). Declaring a
path is a review claim that every field has a §5.1 ruling, which the gate checks only in part.

No cervical VNS SHDR code is written any more: `0xC7` (`IMP_CROSSVAL`) was retired under `OI-PRIV-40` (`REQ-FWHUB-92`, below), and `0xC1` by the revision that follows.
**Rev 85 (`REQ-FWHUB-91`; the principal, 2026-11-23, `OI-PRIV-22` (NP-PRIV-ANALYSIS-004)): a safety interlock that trips on a reading of the wearer is UHDR.**
`0xC1` (the cardiac cutoff) is retired and never reused, `np_cvns_reenable_shdr_code()` and `log_cvns_event()` are removed, and
`cvns_fault_cb` no longer writes the fault reason (`HR_CHANGE`, `DATA_LOSS`, `WATCHDOG`, `IMPEDANCE`, `SAFETY_MCU`) as an
SHDR code. Every cervical VNS fault, whatever its reason, sets the session-end record's cause-free `stopped_early` bit
instead (§6.1).
**Rev 66 (`OI-PRIV-28` (NP-PRIV-ANALYSIS-004), `REQ-FWHUB-91`):** of the §7a re-enable lifecycle, only the cutoff was written to SHDR (until the revision above, which retired it too).
`0xC2`–`0xC6` (confirmation window open, contact check failed, contact check timed out, re-enable complete, assertion
timed out) are retired and written nowhere. Each follows a cutoff, and four follow only the wearer's confirmation, so in
sequence they told SHDR whether the person resumed neck stimulation after a cardiac event and how often skin contact
failed. This is not a conditional redaction in the sense above: those events are never written, whatever happened, so
their absence says nothing. The app still sees the live re-enable state, in `CVNS_FAULT_STATUS` byte 1.
So is `NP_STIM_SHDR_EV_DELIVERY_DIVERGENCE` (`0xD1`, Rev 9, §8.3.1): which slot diverged, never by
how much.
Raw per-electrode impedance is UHDR (patient tissue) and is **never** written to SHDR. The divergence flag
`IMP_CROSSVAL` (`OI-CVNS-HUB-11`) was SHDR until the principal ruled on 2026-11-23 (`OI-PRIV-40`
(NP-PRIV-ANALYSIS-004)) that the in-session impedance check, and everything derived from it, is UHDR. The
fail-closed block it accompanies stays. **Rev 79 (`REQ-FWHUB-92`):** the SHDR write is removed and
`0xC7` is retired, never reused. The fault it causes is logged as a safety-MCU enable refusal is, with the generic
`SAFETY_MCU` reason, so SHDR cannot tell the two apart. A device-only impedance test is a maintenance test (§6.9, `OI-FWHUB-36`).

### 6.4 Adaptation event log

*(This is the anchor `np_adaptation_log.c/.h` should cite; they currently cite a non-existent Rev 2 —
see the banner, finding 2.)*

`np_adaptation_log` is a per-session ring buffer of `np_adaptation_event_t`, one record per
closed-loop parameter change, drained to **UHDR only** by `np_adapt_log_flush()`. `NP-PRIV-REM-001`
STEP-33. There is no SHDR routing and none may be added: the *fact* that a parameter was adapted, and
when, is a statement about the person, not the device.

Two properties are binding. **Values are scaled integers (×100) or typed enums** — never a raw EEG or
HRV float, so the record carries the classification (`NP_ADAPT_TRIGGER_EEG_ALPHA_LOW`) rather than the
measurement. And **enum values are frozen once written to UHDR**: new triggers are additive only and
existing values must never be renumbered, because UHDR is read back by an app that may be older or
newer than the firmware that wrote it (`REQ-FWHUB-15`).

`np_adapt_log_reset()` clears the buffer at session start. A full buffer drops the event and
increments an SHDR fault count — dropping the record is preferred to blocking the runner.

### 6.5 Durability model

`np_log_backend.c` backs the four HAL entry points (`OI-LOG-01…04`) with a block-coalescing append
writer over the lower LittleFS-file HAL (`OI-LOG-05…07`).

- Appends coalesce into `NP_LOG_STAGE_BYTES` (512 B) program-block-sized writes, to limit eMMC write
  amplification and wear.
- Between flushes only whole blocks are written; a flush commits the exact buffered tail **without
  padding** and issues a block-device sync.
- The log file is append-mode, so **a flush never rewrites a previously committed byte.**
- Therefore: **at most the records appended since the last flush are lost on power loss** — bounded by
  `NP_LOG_UHDR_FLUSH_MS` (30 s) and `NP_LOG_SHDR_FLUSH_MS` (5 s).

**This layer writes plaintext and must continue to.** Encryption is transparent at the mounted
block-device layer — UHDR is mounted AES-256-XTS under the user biometric-derived UKMD by
`np_uhdr_key_unlock()`; SHDR under the [HKDF](GLOSSARY.md#hkdf) manufacturing key at boot. `REQ-FWHUB-16`: **the log
backend never touches key material.** Confining the UHDR key to `np_uhdr_key` is a privacy invariant,
not a layering preference — NeurOne does not hold that key (CLAUDE.md §5.1), and every module that
could see it is a module that would have to be argued about.

**The durability claim above rests on LittleFS, and that dependency is weaker than it reads.**
`OI-NVRAM-12` raised it as the only Class B [SOUP](GLOSSARY.md#soup) item neither vendored, version-pinned nor
anomaly-evaluated. `NP-SOUP-LFS-001` Rev 1, issued in the same change as this document, brings it
under SOUP management and finds something stronger: **LittleFS is not in the tree at all** — the only
`lfs_` tokens in `firmware/` are the two comments in this header naming the `OI-LOG-06/07` seams. The
durability model above is therefore **specified but unverified**, and `OI-LFS-01` (pin and vendor) is
**still blocking any reliance on it**. That item is not closed by this document and must not be read
as closed.

> **Update 2026-09-14 — `OI-LFS-01` is closed, and the durability model is no better off.**
> `NP-SOUP-LFS-001` Rev 2 pins littlefs at `v2.11.3` and vendors it, so the "not in the tree"
> half above is resolved: the component exists, with per-file SHA-256 and a recorded, tested
> configuration. **The blocking status moved rather than lifted.** What §6.5 needs is a NeurOne
> power-loss injection test against claims `L-1…L-4`, falsified in both directions — that is
> `OI-LFS-02`, which now carries `OI-LFS-01`'s BLOCKING status and is open. The model is still
> **specified and unverified**, and a populated `firmware/vendor/littlefs/` is not evidence for
> it (`NP-SOUP-LFS-001` §7.5).
>
> Two things from Rev 2 bear on this section specifically. **`OI-LFS-05`:** `EMMC-FS-01` states
> instance parameters for the **Config** partition only, and `L-1`/`L-2` — the two claims §6.5
> rests on — are about the **log** partitions, whose parameters no document states. **`OI-LFS-06`:**
> the pinned tag was chosen for an upstream fix to corruption caused by two open write handles on
> one file, which makes "one writer per log file" a requirement the `OI-LOG-05..07` glue has to
> keep rather than something that happens to be true.

> **Update 2026-09-14 (second) — `OI-LFS-02` is closed, and §6.5 is unblocked *to a stated depth*.**
> `NP-SOUP-LFS-001` Rev 3 performs the §7.1.2 anomaly evaluation (§11) and runs the power-loss
> injection test this section was waiting for (§12): `np_lfs_powerloss_tests` sweeps a cut across
> every medium-touching op of a flushed-append sequence under three tear models — **90 interrupted
> runs for `L-1`/`L-2`, 0 violations** — and `L-1` is checked in a **sharper** form than §6.5
> writes it: the recovered length must be an exact flush boundary, because *"a flush commits the
> exact buffered tail"* forbids a partial batch becoming visible. It was observed committing
> exactly one batch and not the next.
>
> **Three qualifications, and §6.5 must not be read past them.** (1) The test interrupts the
> `struct lfs_config` **contract**, not the eMMC behind the [XTS](GLOSSARY.md#xts) layer — `OI-LFS-07`, and it needs
> hardware. (2) It mounts the **Config** instance, because `OI-LFS-05` is still open and the log
> partitions still have no stated parameters; `L-1` and `L-2` are claims about those. (3) A
> post-power-loss **hang** is invisible to a sweep (upstream #1211), and on this device it is
> fail-safe only because the SPI heartbeat stops. So §6.5's durability model is **verified in
> shape and unverified on its own medium**.

> **Update 2026-09-24 — `OI-LFS-05` and `OI-LFS-06` are closed (`NP-SOUP-LFS-001` Rev 4 §13).**
> Qualification (2) above is lifted: the log partitions now have parameters — `EMMC-FS-01`'s own
> UHDR and SHDR columns, which the Rev 2 note above wrongly said did not exist, with one deviation
> (`read_size`/`prog_size` 512, the XTS data unit, `ECR-EMMC-002`) — applied and validated by
> `np_lfs_log_instance`, and `L-1`/`L-2` are swept on the **real** 1,767,168- and 131,072-block
> geometry: 132 interrupted runs, 0 violations. Qualifications (1) and (3) stand. **Two new ones
> bear on §6.5:** the specified UHDR `lookahead_size` means one whole-filesystem allocator
> traversal per 16 MiB written, during which the writer waits — counted on the host (≈ 0.5 reads
> per block in use), timed only on hardware (`OI-LFS-07`); and §6.5's single append-mode log file
> per partition cannot exceed littlefs's 2 GiB `file_max`, under a third of UHDR (`OI-LFS-11`,
> for `OI-LOG-05`). "One writer per log file" is now enforced for the Config instance by a
> registry and a CI gate; the log glue joins that gate's caller list when it is written.

> **Update 2026-09-24 — `OI-LFS-11` closed (`NP-SOUP-LFS-001` Rev 7 §13.10).** §6.5's *"the log
> file"* is, for UHDR, **one file per session** — `/uhdr/sessions/<count>`, as `NP-FW-EMMC-001`
> `EMMC-UHDR-12`/`-13` specify — opened by `np_log_session_start()` and closed by
> `np_log_session_end()`, created exclusively and never reopened. The durability model above holds
> per file: a flush commits the exact tail of the session file it was written to. SHDR keeps one
> file. UHDR is no longer opened at bring-up (it is not mounted until the user unlocks it), and
> nothing is written to UHDR outside a session. The device session count increments at session
> start but is not persisted (`OI-LFS-12`); the logger steps past a count whose file exists.
> *(`OI-LFS-12` closed the same day, `NP-SOUP-LFS-001` §13.13: the count is persisted in the Config
> partition by `np_session_count`, committed before each session's file is created and loaded at
> bring-up; `np_hal_get_device_session_count()` is retired.)* *(Rev 152, `OI-PRIV-41` Q1: the count no
> longer names a file, so no file steps it; it is saved to Config and beside the SHDR log, and bring-up starts from
> the larger, `REQ-FWHUB-123`.)*

> **Update 2026-12-14 (Rev 152) — the session file is named by a random ID, not the count (`REQ-FWHUB-121`;
> `OI-PRIV-41` Q1).** `/uhdr/sessions/<count>` above is now `/uhdr/sessions/<id>`, the session's random 128-bit ID as 32
> lowercase hex digits. The count still increments at session start and is committed first, but it is SHDR's only. A
> session whose ID cannot be drawn is refused before anything is counted or written (`REQ-FWHUB-124`). A name
> that exists gets a fresh draw where the count was stepped past; the file is still created exclusively and never
> reopened, so the durability model above is unchanged. With no file name to step it, a count could come back after a
> failed commit and a restart, or a lost Config record, so it is now also copied beside the SHDR log, and bring-up starts
> from the larger of the two (`REQ-FWHUB-123`).

> **Update 2026-09-24 (Rev 5) — the logger now feeds the backend in the order this model assumes.**
> "At most the records appended since the last flush are lost" describes the backend. The logger
> above it was breaking that assumption in three ways. Each is fixed in `np_session_log.c`, and each
> has a case in `np_log_backend_tests` that fails when its fix is reverted:
>
> 1. **Sync before append on overflow.** When a 4 KiB buffer filled, `uhdr_write()` and
>    `shdr_write()` synced first and appended the buffer afterwards. The sync therefore covered none
>    of the ~4 KiB it was there for, and those bytes waited for the next flush: up to 30 s for UHDR
>    and 5 s for SHDR. Each partition now has one helper, `uhdr_drain()` or `shdr_drain()`, which
>    appends and then syncs. That helper is the only way a buffer becomes durable; overflow, session
>    boundaries and `np_log_flush()` all use it. Records are serialized one field at a time, so an
>    overflow can fall inside a record. The sync covers the part already handed down, and the rest
>    follows in order.
> 2. **EEG blocks overtook buffered records.** `np_log_eeg_sample_block()` appended straight to the
>    HAL. Records still in `s_uhdr_buf` therefore landed *after* an EEG block logged later than
>    them. So did adaptation events, which reach `s_uhdr_buf` only when the ring is drained. The EEG
>    path now drains the ring and hands the buffer down before writing its header. It appends only:
>    order needs no sync, and syncing would cost one per block. The samples still skip the copy. A
>    UHDR session file is now in the order its records were logged.
> 3. **The periodic flush skipped EEG data** (found by the test for (2)). `np_log_flush()` synced
>    UHDR only when `s_uhdr_buf` was non-empty. EEG bytes sit in the backend's 512 B staging, where
>    that check cannot see them. With (2) in place the buffer is empty after every block, so the
>    30 s bound would never have held for EEG. UHDR now syncs on every `np_log_flush()`. SHDR has no
>    bypass path and keeps its conditional.
>
> The host model gains `np_log_test_synced_len()`, which reports how much of a file the last sync
> covered. **Not changed:** the backend, the record formats and the flush cadence. **Two things this
> does not settle.** First, the ordering guarantee holds only when every logger call runs in one
> context. §8.2 says `np_log_eeg_sample_block()` runs in the [DMA](GLOSSARY.md#dma) ISR. From there it would race the
> task-side logger on `s_uhdr_buf`, the adaptation ring and the backend staging; the old direct
> append already raced on the staging. No caller exists yet, and the function is absent from the
> linked `np_application.elf`, so this is `OI-FWHUB-14`, not a live defect. Second, adaptation events
> still in the ring when a session ends are dropped. `np_session_runner` calls
> `np_log_session_end()`, which closes the session file, before `np_log_flush()` drains the ring
> (`OI-FWHUB-15`).

> **Update 2026-09-24 (Rev 6) — `OI-FWHUB-15` closed.** `np_log_session_end()` now drains the
> adaptation ring first, while the session's file is still open. Events queued at session end
> therefore land in that session's file, ahead of the session-end record, which ends each file. The
> runner's `np_log_flush()` that follows finds the ring empty. A test asserts both properties, and
> both fail when the drain is removed. It also checks that nothing from the ended session reaches
> the next session's file.

---

### 6.6 Per-session recording limit — proposed IFU text *(Rev 4)*

Since `OI-LFS-11` (`NP-SOUP-LFS-001` Rev 7 §13.10) each session's UHDR record is **one file**,
`/uhdr/sessions/<id>` (the session's random ID, `REQ-FWHUB-121`), and littlefs caps one file at `file_max` = 2,147,483,647 B
(`NP-FW-EMMC-001` Rev 3 `EMMC-FS-01`). What that means for the person using the device:

| | Value | Derivation |
|---|---|---|
| Per-session file cap | 2,147,483,647 B (2 GiB − 1) | `NP_LOG_SEGMENT_MAX_BYTES` = `file_max` |
| Largest data rate: EEG | ≈ 12,000 B/s | 8 EEG channels × 500 Hz × 3 B (`NP_EEG_CHANNELS`, `NP_EEG_SAMPLE_BYTES`) |
| Per tracked socket *(Rev 31)* | 40 B/s | one UHDR PBM-socket record per tracked socket per second (`NP_RUNNER_TELEM_INTERVAL_MS`, `np_pst_log_telemetry()`): tag 1 + session ms 4 + socket 1 + type 1 + flags 1 + NTC 4 + NTC peak 4 + dose 3 × 4 + irradiance 3 × 4 = 40 B (`np_log_pbm_socket()`). A socket is tracked from its first drive until the session ends, driven or not. Every other UHDR record is small beside these |
| Continuous recording per session | **≈ 34 hours** with EEG recording, at the worst case | 2,147,483,647 / (12,000 + 40 × N) B/s: **N = 0 ≈ 49.7 h; N = 80 (the version 1 lattice) ≈ 39.2 h; N = 128 (every address of the 7-bit domain) ≈ 34.8 h.** The count of sockets follows the helmet's hardware version (`REQ-FWHUB-64`), so the figure stated is the one for the largest the addressing allows, rounded down, so that no helmet version is over-promised |
| What happens at the limit | **recording stops for the rest of that session; the session itself is not stopped** | `np_log_*()` return nothing and `np_runner_run()` does not check them — the limit ends the record, not the stimulation, which is still governed by the safety MCU and the protocol's own duration limits |
| Effect on other sessions | none — the next session starts a new file; earlier sessions are untouched | per-session files, created exclusively (§6.5 update) |

**Proposed [IFU](GLOSSARY.md#ifu) text** — for the instructions for use and the in-app help when those documents
exist (`NP-QMS-DC-001` lists device labelling and IFU as *TBD*, so there is no IFU to edit yet;
`OI-FWHUB-13` carries this text to it). Plain language, second person, no internal identifiers:

> **How long a session can record.** Your NeurOne saves each session's recording — brain-activity
> (EEG) data, heart-rate data and session events — in its own file on the device. A single session
> can record for about 34 hours. If one session runs longer than that, the device stops recording
> for the rest of that session. The session itself is not stopped, and your earlier sessions and
> your next session are not affected. Most sessions are far shorter than this limit.
>
> This is a limit on one session. The device's total storage is separate: the app tells you when
> the device's storage for your own data is nearly full.

The last sentence points at the existing `EMMC-WE-02` notification (*"UHDR storage approaching
capacity"*), so the two limits are not confused. **Not added:** an in-app warning at protocol
authoring. Every protocol longer than 2 hours already draws `VALIDATE_MSG_GENERAL_DURATION_2`,
far below this limit, and a new locale key needs all eleven locales (CLAUDE.md §17). If a protocol
ever legitimately runs near 34 hours, that key becomes worth adding, and this section is where its
figure comes from.

### 6.7 Concurrency — the logger lock and the fault queue *(Rev 14, `OI-FWHUB-19`)*

**Who calls the logger.** Four tasks, on the linked image:

| Task | Priority | Logger calls |
|---|---|---|
| `task_safety_heartbeat` | 4 | none since `OI-PRIV-22` (NP-PRIV-ANALYSIS-004) removed `log_cvns_event()` (`REQ-FWHUB-91`); the queue below stays, because `np_log_shdr_fault()` may still be called from any context |
| `task_hub_control` (runner) | 3 | session start and end, `np_log_command()`, `np_log_telemetry()`, `np_log_shdr_fault()` (and module drivers' faults), `np_log_flush()` |
| `task_telemetry` | 2 | `np_log_flush()` every 30 s |
| `task_module_detect` | 1 | `np_log_shdr_zone_auth()` through accessory `init()`, and through `np_mod_intranasal_detect()` for an authentication failure |

The EEG drain task (§8.2) will be a fifth when the DMA driver exists (`OI-EEG-03`).

**The rule.** Every entry point that touches logger state holds **one recursive lock** for its
whole body: `np_log_session_start()`, `_session_end()`, `_command()`, `_telemetry()`,
`_eeg_sample_block()`, `_shdr_zone_auth()`, `_adapt_event()`, `_flush()` and `_init()`. So do
`np_adapt_log_event()`, `_flush()` and `_reset()`. The lock must be recursive, because
`np_log_flush()` drains the adaptation ring and the ring writes each event through
`np_log_adapt_event()`. On target it is a FreeRTOS recursive mutex. It is installed by
`np_hub_control_app_main()` after the registry scan and before the first `xTaskCreate()`. Bring-up
is single-context, and a recursive mutex taken before the scheduler has a current task would see a
NULL holder equal to a NULL current task. `np_log_eeg_sample_block()` makes its ISR check before it
takes the lock, because a mutex cannot be taken from an interrupt (`REQ-FWHUB-43`).

**The exception: SHDR faults.** The heartbeat must never block beyond one period
(`REQ-FWHUB-02`), and the lock's holder can be inside an eMMC sync. `np_log_session_start()` alone
syncs twice and can probe up to `NP_LOG_SESSION_PROBE_MAX` file names. So `np_log_shdr_fault()`
never takes the lock, for any caller. It stamps the record with the session count in force and
copies it into a queue of `NP_LOG_FAULT_QUEUE_MAX` (32) entries. The copy runs under a critical
section that raises BASEPRI (`portSET_INTERRUPT_MASK_FROM_ISR`) for a few stores. That is legal from
a task or from an ISR at or below `configMAX_SYSCALL_INTERRUPT_PRIORITY`. The **outermost** take of
the lock moves the queue into `s_shdr_buf`, in order. So queued faults are written at the runner's
tick rate during a session, ahead of the record the taker is about to write. In particular they are
written before `SESSION_END` for the session they were logged in. Idle, they are written by the next
periodic flush.

**What changes in SHDR.** The record layout does not change. A fault record can now follow an SHDR
record that was logged after it, within one drain. SHDR records carry the session count and no
timestamp (§6.3), so no reader could order records within a session anyway. A fault still precedes
its session's `SESSION_END`, which is the ordering `REQ-FWHUB-40`'s OPEN/END pairing depends on.

**A full queue** keeps the faults it holds and counts the newer ones it refuses
(`np_log_shdr_fault_dropped()`, cleared by `np_log_init()`). The first fault of a burst is the
diagnostic one. The refused count is **not** written to SHDR, because that would be a new SHDR
field and would need classifying under CLAUDE.md §5.1 first. The queue does not fill in practice:
the heartbeat logs cVNS re-enable *transitions*, a handful per cutoff under a 30 s lockout, and the
runner drains the queue every tick.

**What it costs the runner.** A runner record logged during `task_telemetry`'s sync waits for that
sync. Priority inheritance lifts telemetry to 3 for the wait. The runner already waited for its own
syncs on a 4 KiB overflow, so this adds a wait of the same kind, once per 30 s. Stimulation safety
does not depend on the runner's tick: the safety MCU owns every enable line (CLAUDE.md §4.2).

**Verified on the host** by `np_log_backend_tests`, with a counting stub lock and an I/O hook in
the backend's host model. Each entry above takes the lock and releases it balanced.
`np_log_shdr_fault()` takes it zero times. No eMMC append or sync runs with it free. A fault
injected at the point a heartbeat would preempt `task_telemetry`'s UHDR sync neither takes the lock
nor touches the SHDR stream, and the next holder writes it once, with the count it was logged
under. A fault queued in a session precedes that session's `SESSION_END`. A full queue keeps the
oldest 32 faults in order and counts 8 drops of 40. **Falsified:** seven mutants each fail it: the
command record unlocked, the flush unlocked, the ring's producer unlocked, a fault that takes the
lock, a fault written straight into the buffer, a take that does not drain the queue, and a full
queue that overwrites its oldest entry. **Not verified:** that FreeRTOS enforces the lock (no host
test runs the tasks), and the heartbeat's worst case on hardware (`FWHUB-DRC-02`).

### 6.8 Socket-path PBM telemetry and its classification *(Rev 15, `OI-FWHUB-10`)*

**The field rulings.** The principal ruled each field on 2026-09-27. Rulings apply to the socket
lattice. The slot path's `0x13` / `0x81` records are unreachable and are left as the historical
format. The rulings are also recorded in `data-architecture-detail.md` §5.1.

| # | Field | Ruling | Why |
|---|---|---|---|
| F1 | IDs of the sockets driven (the montage) | UHDR | Where on the head was treated; the cVNS pad-side precedent |
| F2 | Cumulative dose, J/cm², per socket per wavelength | UHDR | "PBM dose per zone"; fleet schema DOSE-01 |
| F3 | Measured irradiance per socket per wavelength | UHDR | Treatment received |
| F4 | Dose limit reached, per socket per wavelength | UHDR | Treatment received |
| F5 | Raw PD1/PD2 counts per sample | Not stored | Dose is derived on the device; PD2 is tissue signal |
| F6 | [TIA](GLOSSARY.md#tia) gain used per sample | Not stored | Auto-ranging follows PD2 |
| F7 | Per-socket NTC, now and session peak | UHDR | Scalp-contact temperature, and a hot socket is a lit socket |
| F8 | Which socket throttled or was refused as hot | UHDR | A lit socket |
| F9 | PD1/PD2 ratio **trend slope** against `K_ratio_nom`, and the fouling/aging flag | **SHDR** (Rev 16: as originally decided, `NP-FW-PBM1064-001` §9.3; ruled UHDR and reversed the same day) | Per tile, only in the idle latest-state record, never from session data. The per-session ratio series stays UHDR. *Residual:* §5.1 rule 1's positive demonstration is not on file, and PD2 is scalp backscatter. Not yet computed (`OI-FWHUB-24`) |
| F10 | PD1 alone, against `K_PD1`, from the **LED-emission maintenance test** (Rev 16; was an idle self-test) | SHDR | Forward emission only, and the warranty owner runs it outside sessions (§6.9) |
| F11 | Driving faults (OCP, driver, STATUS register) | SHDR as modality + code, no socket | Happen only on lit sockets |
| F11b | [I²C](GLOSSARY.md#i2c) probe failure, from a probe of every occupied socket | SHDR with socket | Independent of what was lit |
| F12 | Calibration source per module | SHDR, at inventory time | Device state |
| F13 | Per-session event counts | SHDR | Counts with no location |
| F13b | Number of sockets active in a session | UHDR | A protocol parameter; derivable from the `0x1A` records |
| F14 | Occupancy: tile kind, module changed | SHDR-class, idle pass only | "Where a module sits" (fleet schema); no UID (`OI-UPG-07`) |

**Session side — `np_pbm_socket_telem.c`, runner context.**
- `np_mod_pbm_socket_drive()` reads the socket's NTC first. At or over `NP_PBM_THERMAL_CUTOFF_C`
  (65 °C), or unreadable, the drive is refused before the tile is written. It then takes a metering
  slot (`np_pst_track()`, 32 slots, the PBM library's own session bound). With no slot, the drive
  is refused too, so no socket is lit unmetered (`REQ-FWHUB-46`). A refusal writes nothing to SHDR
  except its count. The dispatcher rolls the command back as it does any driver fault (§3.4).
- `np_pst_dose_poll()`, every runner iteration, runs `np_pbm_dose_tick()` for each driven socket
  once per `NP_PBM_DOSE_TICK_MS` (100 ms). It catches up at most 10 ticks. Past that the gap is not
  integrated, so dose is under-counted, never over-counted. Calibration is loaded by module UID
  when the socket is first driven in the session (OI-HUB-C06). A newly reached wavelength limit
  latches that channel (`np_mod_pbm_socket_disable_channel()`, 660 → A, 808 → B, 1064 → C).
  `np_pbm_dose_tick()` stops at the first new limit, so each further limit follows within a tick.
  An NTC at or over `NP_PBM_THERMAL_FAULT_C` (62 °C), or unreadable, latches every channel and
  counts one throttle (`REQ-FWHUB-47`). The hardware limits below this processor are unaffected.
- **"Not measured" is not zero.** A PD that cannot be read clears that wavelength's `PD_VALID`
  bit, books no dose, and writes irradiance 0. A base tile's 1064 nm row is always not measured,
  because the tile has no 1064 nm emitter.
- **`0x1A` PBM socket (UHDR)**, one per tracked socket at the runner's 1 s telemetry interval and
  once more at session end: `session_ms` (4), socket (1), kind (1), flags (1: PD valid ×3, limit
  ×3, throttled, NTC valid), NTC (4), NTC peak (4), dose ×3 (12), irradiance ×3 (12). That is
  40 B with the tag.
- **`0x88` PBM session counts (SHDR)**, at **every** session end, PBM or not: session count (4),
  throttle events (4), pre-drive refusals (4), drive faults (4), 17 bytes with the tag (each count was 2 bytes: `OI-UINT16-01`, no count saturates). Written unconditionally so that
  its presence is not a function of the modality (CLAUDE.md §5.1 rule 2).
- **A driving fault** reaches SHDR through `np_log_shdr_fault()` as `NP_HUB_SLOT_NONE`, the
  modality and `NP_PBM_SHDR_EV_DRIVE_FAULT` (`0xE2`; `0x02` until `REQ-FWHUB-151` (b)). The PBM library's own fault seam
  (`np_pbm_hal_shdr_log_fault()`, a stub) now states the same contract for its target
  implementation.

**Idle side — `task_module_detect`, under the session lease.** `np_pst_health_step()` checks one
socket per lease hold. The pass is pending from boot, and `np_pst_health_request()` asks for
another. It runs the **non-emitting** maintenance tests (§6.9) on every occupied PBM tile and writes
that tile's **latest state** as **`0x87` PBM tile health (SHDR)**: socket (1), kind (1), flags (1:
first pass since boot, module changed since the last pass), four verdicts (probe, calibration, NTC,
LED; `np_maint_verdict_t`), calibration source (1), PD1 ×3 (3, 255 = not measured). That is 12 B.
**Rev 16:** the session count is gone, so the fleet can upsert one row per (device, socket) without
the rows becoming a timeline (D-38). The pass **never emits**: the LED verdict and PD1 values are
the latest from a maintenance run, and today always `NOT_RUN`, `REFUSED` or not measured. No module
UID is written (`OI-UPG-07`). **The pass reads no session state**, so the bytes it writes are the
same whichever sockets a session lit, and a test pins that. The module map has no production call
site yet (`OI-HEXMAP-02`), so on today's image the pass finds no occupied socket and writes
nothing.

**Two new platform seams** (census 100 → 102): `np_mod_pbm_hal_socket_ntc_read()` and
`np_mod_pbm_hal_socket_selftest_pd1()`. Both are served by the socket's cluster controller from
`np_hub_cluster_read_frame()` (`NP-HW-HUB-001` §9.3). Both trap on today's image, as every
undriven seam does. The socket path is closed at the power gate (`OI-FWHUB-09`), so nothing
reaches the NTC seam in a session. **The self-test seam must return an error without driving the
tile until `OI-FWHUB-20` is decided.**

**Verified on the host** by `np_pbm_socket_telem_tests` (Rev 16: 36 checks; the real logger,
backend host model, dose model and session lease; the module map, driver and seams as doubles) and
by four new cases in `np_mod_pbm_chlatch_tests`. **Falsified:** 16 mutants in Rev 15 and 8 more in
Rev 16 (§6.9), each caught. They cover:
- the health pass skipping a socket a session lit;
- the socket record written to SHDR;
- the counts skipped for a session with no PBM;
- an unreadable NTC treated as cool, in the tick and before the drive;
- a base tile booking 1064 nm;
- a full pool admitting a drive, and a failed track ignored;
- a dose limit not latched;
- `PD_VALID` set before the reads;
- a stopped socket still ticked, and a stop that does not untrack;
- an electrode tile given a health record;
- a module swap not flagged;
- a drive fault carrying its socket, and the pre-drive check removed.

**Not verified:** any of it on hardware, including CLAUDE.md §3's dual-PD dose-metering claim.
The [photodiode](GLOSSARY.md#photodiode) may not respond at 660/808 nm at all (`OI-HEXTILE-26`, #435), in which case those
rows read "not measured".

### 6.9 Maintenance self-tests *(Rev 16)*

**What the principal decided (2026-09-27).** There is a self-test function outside sessions. It is
selected from a maintenance section of the app, over **all tiles or any subset**, and **all tests
or any subset**. It is for warranty owners to diagnose their own device. The four design questions
were answered as follows:

| Question | Decision | Consequence |
|---|---|---|
| How does an emitting test reach the hardware? | **As a signed maintenance session**, through the normal session path | The safety MCU, charge ceilings, thermal cutoff and signature check apply unchanged. No Class C change, and no app-side path around the safety MCU (CLAUDE.md §4.2). Non-emitting tests need no session |
| Which tests may emit? | **Non-emitting tests anywhere. Emitting tests only in a dock the hub detects from hardware — never on a head** (Rev 17; Rev 16 also allowed the head-presence gate) | A bare-bench LED test would shine an invisible 808 nm source at whoever holds the helmet, and an on-head one would measure the wearer. In a closed dock it measures only the dock |
| How are results recorded? | **One latest-state row per tile in SHDR, and no per-run log** | `0x87` carries no session count and no run identifier. A run writes no SHDR of its own; the next idle pass writes every occupied tile (D-38). What remains is a diff between two uploads, which is far coarser than a log |
| Who may run tests and see results? | **The warranty owner only** | An app-side gate. The hub cannot tell who holds the phone, and the gate is not a safety control, because no test here emits or drives current |

**The catalogue** (`np_maint_test_t`). Every output is a device verdict. The NTC test keeps a verdict
and discards the reading.

| Test | Emits? | Runs where | Output | Class |
|---|---|---|---|---|
| `PROBE` — I²C probe of a smart tile's MCU | no | anywhere | pass / fail / n.a. (base tile) | SHDR (F11b) |
| `CAL` — the module's calibration source | no | anywhere | pass = factory, fail = defaults | SHDR (F12) |
| `NTC` — reads, is finite, is below `NP_PBM_THERMAL_FAULT_C` | no | anywhere | pass / fail; **reading discarded** | SHDR (verdict) |
| `LED` — PD1 per wavelength at a fixed test setpoint | **yes** | signed maintenance session, **docked only** | PD1 × `K_PD1`, percent of expected | SHDR (F10) — **refused in this build** |
| `IMP` — [electrode impedance](GLOSSARY.md#electrode-impedance) per stimulation channel through a known load | drives a 1 kHz excitation current | signed maintenance session, **in a harness or dock the hub detects, never on a head** | pass / fail against the load's expected value | SHDR (D-41) — **not built** (`OI-FWHUB-36`; the principal, 2026-11-23) |

**`np_pst_maint_run()`** takes a 128-bit socket mask and a test mask. It runs the selected tests on
each selected socket that holds a PBM tile, **one socket per session-lease hold**, so a load waits
for one tile at most and no test runs while a session holds the lease. Empty and non-PBM sockets are
skipped. It reports each tile's state through a callback for the app to display. The emitting test
is answered `REFUSED`, and a verdict already earned is kept. It then requests a health pass. **Not
built:** the transport message, the result notification and the app's maintenance section, with its
warranty-owner gate (`OI-FWHUB-23`); and the maintenance session kind and the emitting path
(`OI-FWHUB-20`).

**All maintenance data is SHDR (Rev 17, D-41).** The principal ruled that everything a maintenance
run produces is SHDR. The Rev 16 objection was that a biology-bearing measurement taken on a head
says the same about the wearer in a maintenance run as in a therapy session. That objection falls
away once no maintenance output can be taken from a person, which three conditions guarantee:
1. **An emitting test runs only in the dock**, and the dock physically excludes a head, for example
   by closing over the inner bowl. PD1, PD2 and every emitter then see the dock's surfaces, not a
   scalp.
2. **"Docked" is a hardware signal the hub reads itself**, never the app's or the user's say-so. That
   is what keeps this compatible with `NP-FW-BENCH-001` D-9, which forbids classifying by a claimed
   mode: the condition is physical, and the hub verifies it.
3. **Away from the dock, a test keeps a verdict and discards the raw reading.** The NTC test already
   works this way, and a future non-emitting test that reads electrode impedance, or anything else
   that touches skin, must too.

A test that cannot meet all three does not belong in the maintenance catalogue.

**Verified on the host** by `np_pbm_socket_telem_tests`. **Falsified:** 8 mutants, each caught. They
cover:
- a run writing SHDR per run;
- the session count put back in `0x87`;
- a run ignoring the lease;
- a run ignoring the socket selection;
- a run ignoring the test selection;
- the emitting test not refused;
- the idle pass writing only the tested tiles;
- the NTC test ignoring the fault threshold.

### 6.10 No session plaintext stays in RAM (`REQ-FWHUB-84`, `OI-PRIV-39`)

The partitions encrypt below the logger (§6.5), so a record is plaintext only in RAM, and RAM is what is left when the
UHDR key is dropped. A copy kept after it is needed is readable by anyone who can read RAM afterwards: over a debug
port, from a later fault that dumps memory, or by code that reads a buffer it does not own. **Every buffer that holds a
protocol, a session record or the person's signal is zeroed at the point it stops being needed.** The clear is a call
to `memset` through a `volatile` function pointer (the `firmware/uhdr_key` convention, because
`memset_explicit()` is C23 and the firmware is C11), so the compiler cannot remove it as a dead store.

| Buffer | Holds | Zeroed when | Where |
|---|---|---|---|
| `s_blob` (transport) | the uploaded protocol, plaintext | the consumer releases the blob (`np_transport_release()`, after `np_runner_load()` returns, §2.3), a blob too large for a copying consumer is dropped, a partial frame is abandoned or reset | `np_transport.c` |
| ~~`g_proto_buf` (`task_protocol_rx`)~~ | *(removed, Rev 106: the task verifies the blob in `s_blob` under the mailbox lease, §2.3, so there is no second copy to zero)* | — | — |
| `s_ctx.desc`, `s_ctx.uhdr`, `s_ctx.shdr`, slot and stop tracking (runner) | the parsed protocol: commands and parameters, the session UUID, the modality mask | every session end, after the outputs are stopped and the records closed; also when a load is refused after parsing | `np_session_runner.c` |
| `s_uhdr_buf` (logger) | UHDR records not yet handed down, and the bytes of every earlier hand-down until overwritten | every session end, whole, after the session-end record is drained | `np_session_log.c` |
| adaptation ring | EEG-derived adaptation events | every session end, after it is drained into the session file | `np_adaptation_log.c` |
| backend UHDR staging block | the tail of the UHDR records, plaintext above the encrypted partition | every session end, after the tail is committed or refused | `np_log_backend.c` |
| photoparoxysmal detector channels | the running mean, variance, background and spike history of the person's EEG | every session end | `np_ppx_detect.c` |
| HRV interpolation and [FFT](GLOSSARY.md#fft) scratch, EEG segment and FFT scratch, and the HRV session's signal buffers | the R-R series, its spectrum, EEG segments, bands and coherence | `np_hrv_session_stop()` after the record goes to `end_cb`, and `np_hrv_session_destroy()` | `firmware/hrv_biofeedback` |
| [sLORETA](GLOSSARY.md#sloreta) FFT and spectrum scratch, covariances, channel means, source power map | the person's EEG statistics and the map computed from them | an HD-tDCS session's completion or abort, after the record goes to `end_cb`, and `np_hd_session_destroy()` | `firmware/sloreta_hdtdcs` |

**What is kept, and why.** After a session the runner keeps its state, the length the session ran, the authored length
and the end reason, because `SESSION_PROGRESS` reports them after the session (`SWR-SS-07`). The detector keeps its
latched discharge, its parameters, roles, sensitivity and halt function: a found discharge stays found until the next
`np_ppx_init()`, and none of those is the person's signal. Every channel is untrusted after the clear, so the detector
reports BLIND, never CLEAR, until it has warmed up on new samples. The HRV session keeps the pacer (its personalised rate
is for the platform to persist) and the taVNS state, whose force-disable is a safety gate. The HD session keeps the
sLORETA result until it is destroyed, for `np_hd_session_get_sloreta_result()`. The window and twiddle tables are
constants and are kept.

**Nothing a running interlock needs is zeroed.** Every clear above happens after the outputs it served have stopped:
the runner's after `np_safety_spi_disable_all()`, the module stops and the shutdown wait; the HRV session's after the
taVNS gate is forced closed; the HD session's after stimulation is stopped. The clear is the same at every session end,
whatever the session did and however it ended, so it says nothing about the session (CLAUDE.md §5.1).

**Not built: a pass at `np_uhdr_key_background()`.** `NP-FW-EMMC-002` §C zeroes the UKMD when the app moves to the
background, and `OI-PRIV-39` asked for this pass there too. Nothing in the hub firmware calls
`np_uhdr_key_background()` today (only its own tests do), so there is no point to attach a pass to. Once it is wired,
the session-end pass above already leaves nothing to clear outside a running session, and what a running session holds
it still needs: whether a running session should end when the key is dropped is not decided, and is recorded in
`OI-PRIV-39`.

### 6.11 Per-module running totals (`REQ-FWHUB-93`; the principal, 2026-11-24)

**Rev 86.** Every module the helmet has seen keeps running totals of its own wear, so its place in its
warranty lifetime is known and fleet maintenance can model it. `np_module_usage.c` keeps them; the runner feeds it.

| Total | What adds to it | Why it is kept |
|---|---|---|
| Sessions present | Each session the module is fitted for at its start (the socket map's UIDs; the registry's present accessories) | Presence is exposure: hair, skin oil and sweat reach a fitted module whether or not it is driven |
| Time present | The session's running time (pauses excluded), for each module present | Sessions differ in length, so a count alone does not measure exposure |
| Sessions used | Each session the module is driven in | Each use is an on/off and a ramp up and down |
| Time used | A tile: its dose ticks (`np_pst_usage()`). An accessory: each interval from an accepted drive command to its stop, a pause or the session end, on the session clock | Drive time is wear, and sessions differ in length |
| Faults per code | Each `np_log_shdr_fault()` against an accessory slot: four codes by name, then a count of any other | Only device faults reach that log: an interlock that trips on a reading of the wearer writes nothing to SHDR (`REQ-FWHUB-91`, the principal, 2026-11-23), so it adds to no total either. A fault with no slot (a PBM fault carries none, F11) belongs to no module |
| Mate cycles *(Rev 89)* | An accessory port whose occupant changes while the hub runs (`np_mod_reg_rescan_slot()`); never the boot scan's first look (`NP-MOD-ID-001` MODID-4a rule 2). A tile's mate is decided by the inventory poll under MODID-4a, which has no caller yet (`OI-HEXMAP-02`) | Insertion wears the contacts, which are rated in cycles. A total only: no event is kept (`NP-FW-NVRAM-001` D-20) |
| ~~`dose_accum`~~ *(Rev 89; removed Rev 96, `NP-FW-NVRAM-001` `OI-NVRAM-23`)* | *Nothing, since Rev 96: Config may not hold UHDR (`NP-FW-NVRAM-001` D-3), so the sum and `np_mu_dose_mJ_cm2()` are removed. The person's dose per wavelength is built by the app from their own UHDR session files (0x1A, F2; `NP-FW-NVRAM-001` D-41, `OI-NVRAM-29`).* Was: a tile's metered dose for the session, mJ/cm² summed over its wavelengths | The person's own dose record, for the app (Map 2). **Never reaches the fleet, opted in or not**, and is to be kept **per wavelength**, UHDR, off Config (the principal, 2026-11-26, `NP-FW-NVRAM-001` §8.5, D-38, D-3; not built, `OI-NVRAM-23`; `NP-MOD-ID-001` §7.2, `DOSE-01`). *Rev 89 to Rev 92 said it reached the fleet under the opt-in* |
| `throttle_count` *(Rev 89)* | One for each session in which a tile's thermal throttle tripped (the dose meter latches it once per socket per session) | Thermal stress. Reaches the fleet only from helmets opted in to `NP-MOD-ID-001` §7's characterisation, within its window, until the §7.4 review gate sets what general SHDR consent covers (`NP-FW-NVRAM-001` D-39, the principal, 2026-11-26; corrected Rev 95 from an "either consent" reading) |
| On-time and sessions per emitter channel *(Rev 93, specified; built Rev 96, `REQ-FWHUB-93` (j))* | Per drive channel of a tile (three, one per wavelength) or of an accessory port: its drive time, and one for each session in which it was driven. A tile: the dose ticks in which the channel was lit (enabled, current and duty above zero, not latched off; `np_mod_pbm_socket_lit_channels()`, `np_pst_channel_usage()`). The intranasal probe: the four channels its driver reports lit at each accepted drive (left and right × 660 and 808 nm; `np_mod_intranasal_lit_channels()`), each from when it lit to when it went dark, the slot stopped, a pause or the session end. The 1170 nm unit: one channel whenever its slot is driven. The goggles: none yet, because what their zone bits drive is open (`OI-FWHUB-35`; `NP-FW-NVRAM-001` `OI-NVRAM-31`) | Emitter wear, per emitter as the principal ruled on 2026-11-26 (`NP-FW-NVRAM-001` §8.5, D-38). SHDR, reaching the fleet only from helmets opted in to `NP-MOD-ID-001` §7's characterisation, within its window, until the §7.4 review gate sets what general SHDR consent covers; never a user's consent (D-39; corrected Rev 95). Not built: `NP-FW-NVRAM-001` `OI-NVRAM-23` |
| `fault_flags` *(Rev 89)* | Sticky bits. Bit 0: a session closed with the module no longer seated (`NP-FW-NVRAM-001` D-29). Nothing sets it yet, because the hub cannot see a tile leave its socket until the inventory poll has a caller | Reconciliation against the module's own odometer. Never leaves the app (§6.5.1 of that document) |
| `detail_lost` *(Rev 89)* | Set for good on a row that took another module's place in a full table, and on a module whose contribution was dropped because the record could not be read | The app must not read a restarted or short total as the growth since its last download (`NP-FW-NVRAM-001` §6.3) |

**Which module a row is.** A tile reports its UID, so its row follows the part. An accessory reports no identity the
hub can read (its authentication is a pass or fail), so its row is keyed by slot and module type and counts whatever
accessory was in that port. A part-level total for an accessory needs an identity on the accessory: `OI-FWHUB-39`.

**Totals, never sessions.** The totals are two fixed-size records, one per key kind, each upserted once at each session
end (REPLICATED, the store's two records above 256 bytes; Rev 96, `NP-FW-NVRAM-001` §3.3.1.7, D-40): the
tiles' (`NP_CFG_FILE_MODULE_USAGE`, 12,288 B, 128 rows of 83 B) and the accessory ports' (`NP_CFG_FILE_MODULE_PORTS`,
4,849 B, 19 rows of 91 B). Their layout and version rule are `NP-FW-NVRAM-001` §3.3.1.7 and §7.2. *(Rev 89 to
Rev 95: one 12,288-byte record of 147 rows of 64 B.)* No row is appended, nothing carries a session number or a
time, and nothing is written to the SHDR log: a snapshot logged per session would let the difference between two
snapshots say which module was used in which session, which is the treatment's montage (UHDR). The totals are SHDR and
reach the fleet only as the upload's snapshot under its month anchor (`NP-FW-NVRAM-001` §8.5). The hub side of that
upload does not exist yet (§2.5, the SHDR row of its audit), and the record's format has no column for most of what
the totals hold (§6.12), so today the totals are kept and not sent. An unreadable record is never
overwritten: that session's totals are dropped and counted, not written over a lifetime the store could not read.

**Two per-session records it stands in for.** The cervical VNS session summary (`NP-FW-CVNS-001` §4.6, retired under
`OI-PRIV-22`, `OI-CVNS-04` closed) and the HD-tDCS session summary (`NP-FW-HD-001` §8.2, retired under `OI-PRIV-75`)
would each have put one record per session of their modality into SHDR. Both modalities now reach SHDR through these
totals, as every modality does.

#### 6.11.1 What an SHDR record may carry: the general-SHDR content gate (`REQ-FWHUB-98`; `NP-FW-NVRAM-001` D-39, D-42)

**Rev 108, `NP-FW-NVRAM-001` `OI-NVRAM-28` (1).** The warranty owner agrees to general SHDR consent at a
content level, the version of the general content set they said yes to; the app keeps it per helmet
(`WarrantyOwnerRecord.contentLevel`). Content the `NP-MOD-ID-001` §7.4 review gate adds is never sent under a grant made for
less (`REQ-SHDR-12` (d)), and the app cannot hold that line, because its uploader sends the hub's record as delivered
(`REQ-SHDR-03` (c)). So the hub decides, field by field, before a field enters the record (`np_shdr_content.c`, no state):

| Class | Fields | Admitted |
|---|---|---|
| Never | `fault_flags` bit 0 (`NP-FW-NVRAM-001` §6.5.1, D-29). No helmet record holds delivered dose at all (D-41) | Never, under any consent |
| Baseline | Sessions present, time present, sessions used, time used, faults per code, mate cycles, `detail_lost` | Under general consent, at every level (version 0 of the content set) |
| Extended | `throttle_count`, on-time and sessions per emitter channel, the 5 °F bands (built with the gate shut, so nothing is kept or reported, `REQ-FWHUB-100`; Rev 143: this read "not built"), `NP-MOD-ID-001` §7.2's per-socket fields | (i) From a helmet within its characterisation window, carried only with the window's markers (`REQ-SHDR-13`); or (ii) under general consent once a content set at or below the owner's level names the field. No set names any until the gate rules, so (ii) admits nothing in this build |

**Where it sits.** At the one point where the hub builds the SHDR record it hands the app for the fleet. That builder
(§6.12, `np_shdr_record_build()`) writes only the `devices` row and the consumable counts, none of which is a field this
gate classes, so nothing calls the gate yet; a builder that writes one of its fields calls `np_sc_admit()` for each
field and leaves a refused field **out of the record**, never sending it as zero or as a placeholder, which the fleet
would read as a module with no wear. A field admitted as the window's goes only to the window's table, with its markers.

**The owner's level on the helmet.** The hub keeps it as `np_sc_grant_t`, one per helmet in Config, SHDR class, written
only through an encrypted configuration path (`CLAUDE.md` §23) and destroyed by factory reset with the warranty token,
so a new owner starts at the baseline. That path is not built, so the record is not yet stored. A record that is missing
or of another format reads as the baseline. The firmware names its content sets as the app does: `NP_SC_VERSION_SHIPPED`
is the app's `GeneralShdrContent.shipped` version (0), and each extended field has the id the app's set would name it by.
A level above what a build knows names nothing that build can send, so a mismatch between app and helmet only under-sends.

**What it does not decide.** Whether general consent is open is the app's gate on the upload (`REQ-SHDR-01` (b),
`REQ-SHDR-08`). Whether the characterisation window is open is the caller's argument. **Which window it is was ruled
Rev 111** (the principal, 2026-12-01, `NP-FW-NVRAM-001` D-43): one characterisation opt-in covers all the
extended content, so "inside the characterisation window" in (i) and in `REQ-FWHUB-98` (d) means the accelerometer
programme's one window, and the caller passes `np_accel_char_window_open()` on the helmet's enrolment record
(`NP-FW-EMMC-002` §H.3.2, §H.3.4): the build gate, programme 1 and 512 records per helmet. `NP-MOD-ID-001` §7 has no
window of its own.

### 6.12 The SHDR fleet record: its wire format (`REQ-FWHUB-125` to `REQ-FWHUB-127`; `OI-FLEET-02`)

> **Rev 155 (2026-12-20) — the record's wire format is specified, the hub writes it from what it keeps, and the
> fleet ingest reads it** (`OI-FLEET-02`; `REQ-FWHUB-125` to `REQ-FWHUB-127`; `REQ-SHDR-21`, `REQ-SHDR-22`). Until Rev
> 155 no document said how a record's bytes map onto the fleet schema's rows, and the ingest refused every
> record. **The hub still sends none:** it keeps no identity (model, hardware revision, manufacture month, factory) and no
> USB-C insertion count, both of which every record must carry, and the transfer to the app is not built (§2.5).

The record is the bytes the hub stages for the fleet and the app uploads unread (`REQ-SHDR-03` (c)). The fleet ingest
(`infra/fleet/ingest`) turns it into rows of the SHDR fleet schema (`ci/shdr/shdr_fleet_schema.sql`, revision K) and
files every row under the upload's token header. The record names the schema's tables and columns by number, in the
schema's types. It carries no token, no time and no row id.

**Layout.** Big-endian throughout, with no padding and no alignment.

| Bytes | Field | Value |
|---|---|---|
| 0–3 | magic | `NPSR` (0x4E 0x50 0x53 0x52) |
| 4 | format | 2, this layout (1 had no fill) |
| 5 | schema | the revision letter whose column numbers the record uses: `K` (0x4B) |
| 6 | sections | how many sections follow, 1 to 20 |
| 7 | reserved | 0 |
| 8 on | the sections | |
| after the last section | the fill | 0, to the record's fixed length |

- **A section** is the table's number (1 byte, from the table below), its row count (2 bytes, 1 to 65,535), then its rows.
  Sections come in ascending table number, each table at most once. The first is `devices` (1), with exactly one row.
- **A row** is its field count (1 byte, 1 up to the table's column count), then its fields in ascending column number,
  each column at most once. A field is the column's number (1 byte), then its value.
- **A column a row leaves out** takes the schema's default, or NULL where the column has none. A row that leaves out a
  column the schema requires (`NOT NULL` with no default) is refused by the table, so the record is malformed.
- **Every record is one length** (`REQ-FWHUB-152`; the user, 2026-12-31, `docs/human-input/oi-priv-123-fleet-record-length.md`
  Q1 A). Zero bytes fill it to `NP_SHDR_REC_LEN`: the longest record the firmware can write, rounded up to 1 KiB, computed at
  build time (today 4,532 bytes, so 5,120). Nothing else follows the last section. The relay sees an upload's length beside
  the phone's address, and the fleet's staging keeps it, so a length that followed the content would say how many modules a
  helmet has and when that or its faults change. A table added to the record lengthens every helmet's alike.

| Schema type | Value bytes |
|---|---|
| `BOOLEAN` | 1: 0 is false, 1 is true |
| `SMALLINT`, `INTEGER`, `BIGINT` | 2, 4, 8: two's complement |
| `REAL`, `DOUBLE PRECISION` | 4, 8: IEEE 754 binary32, binary64; never NaN or infinite |
| `VARCHAR(n)` | a length (1 byte, 0 to n), then that many bytes, each printable ASCII (0x20 to 0x7E) |
| `BYTEA` | a length (1 byte), then that many bytes |
| `DATE` | a year (2 bytes, 1 to 9999), then a month (1 byte, 1 to 12). The day is the first: every date column is month-granular (schema revision F onward) |

**What the record cannot carry.** Three kinds of column have no number, so no record can send them:

- **`id`:** the database draws it at random.
- **`warranty_token`:** the token is the upload's header, so a record cannot file itself under another device
  (`REQ-SHDR-14` (g)).
- **The month anchors `last_seen_month` and `ingest_month`:** the batch writes its own month into every one
  (`REQ-SHDR-14` (c)), and the hub has no clock.

**The record carries no helmet serial number and no signature.** Every SHDR record is to carry the serial, signed with the
helmet's own key, so that the fleet can join one helmet's eras across its tokens (`OI-PRIV-105`, the principal,
2026-12-09; `docs/reference/data-architecture-detail.md` §5.1). Building that is `OI-PRIV-103` (4), which waits on this
format, on the factory region the serial is read from (`OI-RESET-07`) and on the helmet's key (`OI-PRIV-106`). Schema
revision K also has no column for the serial. When they are built, the serial and the signature are a new format number:
an ingest that reads format 2 would refuse them as bytes in the fill, so the two cannot share a number. Until
then the ruling's fallback applies: a record with no valid signature has its rows kept under its token alone.

> **Rev 168 (2026-12-31):** the paragraph above is replaced in design by §6.13 (b): format 3 (2 until the fill took that number) carries the
> unprinted [helmet ID](GLOSSARY.md#helmet-id), not the serial (the user's ruling on `OI-PRIV-82` Q11 B), and its signature block waits on the
> principal's choice of key (`OI-PRIV-119`). Nothing is built.

> **Rev 164 (2026-12-25) — schema revisions H, I and J** (`OI-PRIV-82` brief §6, §11; `OI-PRIV-123`).
> Revision H removed `pbm_module_telemetry` and `module_thermal_telemetry`, whose per-session, per-socket rows F1, F7,
> F9 and `REQ-FWHUB-48` keep out of SHDR, and `accessory_auth_log.session_index` (`REQ-NASAL-16`). Revision I applies
> the user's `OI-PRIV-82` field rulings: every general table is latest state, one month anchor, no count of use but
> the two that ordered uploads, and `module_ref` in place of the raw module UID (`REQ-SHDR-24`); the tables are
> renumbered (17 in all), and the record carries the `devices` row alone (`REQ-FWHUB-127`: no consumable counts).
> Revision J replaces those last two counts with `record_seq`, which the helmet advances only when the record's
> content changes (`REQ-FWHUB-126`, `REQ-SHDR-14` (d); the user, 2026-12-25). The hub writes schema byte `J`; a record
> of an earlier revision is answered `503`. No hub has sent a record, so nothing is lost.
>
> **Revision K** (2026-12-26; `OI-PRIV-123` (3), `REQ-SHDR-25`) adds three tables at the end, so no earlier table is
> renumbered: `char_device_counts` (18), `char_socket_counts` (19) and `char_module_counts` (20), the exact counts of
> use that reach the fleet only from helmets in the characterisation window until the rated-life buckets are chosen
> (`OI-PRIV-82` Q4a A). Each carries the window's three markers, and the schema gate refuses them while the window's
> build gate is closed. The hub writes none of them yet; it writes schema byte `K`.

**The tables and their columns.** The rows below are schema revision K. A column's number is its place among its table's
columns in the schema, with those three left out. **req** marks a column the schema requires, and *null* one that may be
NULL; any other column has a default. *Kind* is how the batch writes the table (`infra/fleet/ingest/shdr_batch_writer.sql`):

- **snapshot:** one row per key, and a key takes its row from the newest record that carries it. **So a record carries
  every row the hub holds of each snapshot table it writes**: a key the record leaves out keeps an older record's row.
- **append:** every row is kept.

| No. | Table | Kind | Columns, by number |
|---|---|---|---|
| 1 | `devices` | devices | 1 `device_model` VARCHAR(32) **req** · 2 `hw_revision` VARCHAR(16) **req** · 3 `manufacture_date` DATE **req** · 4 `factory_id` VARCHAR(16) **req** · 5 `record_seq` INTEGER **req** · 6 `factory_reset_count` SMALLINT · 7 `device_transferred` BOOLEAN |
| 2 | `firmware_history` | snapshot | 1 `install_seq` INTEGER **req** · 2 `fw_version` VARCHAR(32) **req** · 3 `safety_mcu_version` VARCHAR(32) **req** · 4 `install_method` VARCHAR(16) **req** · 5 `signature_verified` BOOLEAN |
| 3 | `ota_events` | snapshot | 1 `attempt_seq` INTEGER **req** · 2 `from_version` VARCHAR(32) **req** · 3 `to_version` VARCHAR(32) **req** · 4 `outcome` VARCHAR(16) **req** · 5 `failure_reason` VARCHAR(64) *null* |
| 4 | `module_inventory` | snapshot | 1 `socket_number` SMALLINT **req** · 2 `module_ref` BYTEA *null* · 3 `module_part_type` VARCHAR(24) *null* · 4 `module_fw_version` VARCHAR(32) *null* |
| 5 | `socket_life` | snapshot | 1 `socket_number` SMALLINT **req** · 2 `socket_present_in_shell` BOOLEAN · 3 `contact_resistance_trend_per_cycle` REAL *null* · 4 `contact_degraded_flag` BOOLEAN · 5 `mate_cycle_limit_flag` BOOLEAN · 6 `rotation_eligible_flag` BOOLEAN · 7 `socket_disabled_flag` BOOLEAN · 8 `remaining_life_bucket` SMALLINT *null* |
| 6 | `module_life` | snapshot | 1 `module_ref` BYTEA **req** · 2 `module_part_type` VARCHAR(24) **req** · 3 `module_hw_revision` VARCHAR(16) *null* · 4 `module_manufacture_date` DATE **req** · 5 `pd_ratio_trend_per_session` REAL *null* · 6 `peak_ntc_trend_per_session` REAL *null* · 7 `output_derate_flag` BOOLEAN · 8 `mate_cycle_limit_flag` BOOLEAN · 9 `retirement_flag` BOOLEAN · 10 `remaining_life_bucket` SMALLINT *null* |
| 7 | `emf_shielding_telemetry` | snapshot | 1 `passive_attenuation_db` REAL **req** · 2 `active_attenuation_db` REAL **req** · 3 `passive_attenuation_trend_db` REAL *null* · 4 `fabric_integrity_ok` BOOLEAN |
| 8 | `hub_thermal_telemetry` | snapshot | 1 `ntc_reference_drift_flag` BOOLEAN |
| 9 | `power_telemetry` | snapshot | 1 `pd_lowest_watts` SMALLINT *null* · 2 `pd_negotiation_failures` INTEGER · 3 `supercap_capacitance_f` REAL **req** · 4 `supercap_esr_ohm` REAL *null* · 5 `supercap_eol_flag` BOOLEAN · 6 `fan_fault` BOOLEAN |
| 10 | `accessory_port_auth` | snapshot | 1 `accessory_slot` SMALLINT **req** · 2 `auth_failed` BOOLEAN |
| 11 | `calibration_history` | snapshot | 1 `sensor_id` VARCHAR(32) **req** · 2 `coefficient_key` VARCHAR(32) **req** · 3 `cal_type` VARCHAR(16) **req** · 4 `coefficient_value` DOUBLE PRECISION **req** |
| 12 | `eeg_impedance_trend` | snapshot | 1 `electrode_id` VARCHAR(8) **req** · 2 `replacement_flag` BOOLEAN |
| 13 | `shdr_accel_records` | snapshot | 1 `drop_detected` BOOLEAN · 2 `maintenance_alert` BOOLEAN |
| 14 | `shdr_accel_characterisation` | append | 1 `char_programme_id` SMALLINT **req** · 2 `char_consent_granted` BOOLEAN **req** · 3 `char_consent_epoch` INTEGER **req** · 4 `char_record_seq` INTEGER **req** · 5 `impact_g_bin_1` BIGINT · 6 `impact_g_bin_2` BIGINT · 7 `impact_g_bin_3` BIGINT · 8 `impact_g_bin_4` BIGINT · 9 `impact_g_bin_5` BIGINT · 10 `impact_g_bin_6` BIGINT · 11 `impact_g_bin_7` BIGINT · 12 `impact_g_bin_8` BIGINT · 13 `impact_event_count` BIGINT · 14 `gap_index` INTEGER **req** |
| 15 | `irlt_telemetry` | snapshot | 1 `regulatory_cleared` BOOLEAN |
| 16 | `fault_log` | snapshot | 1 `fault_seq` INTEGER **req** · 2 `fault_type` VARCHAR(64) **req** · 3 `fault_source` VARCHAR(16) **req** · 4 `fault_cleared` BOOLEAN |
| 17 | `storage_health` | snapshot | 1 `pre_eol_info` SMALLINT **req** · 2 `wear_indicator_slc` SMALLINT **req** · 3 `eol_block_flag` BOOLEAN |
| 18 | `char_device_counts` | snapshot | 1 `char_programme_id` SMALLINT **req** · 2 `char_consent_granted` BOOLEAN **req** · 3 `char_consent_epoch` INTEGER **req** · 4 `usb_c_insertion_count` BIGINT *null* · 5 `supercap_cycle_count` BIGINT *null* · 6 `intranasal_sleeve_count` BIGINT *null* · 7 `electrode_hydrogel_count` BIGINT *null* · 8 `vns_clip_pad_count` BIGINT *null* · 9 `audio_cup_foam_count` BIGINT *null* · 10 `irlt_session_count` BIGINT *null* |
| 19 | `char_socket_counts` | snapshot | 1 `char_programme_id` SMALLINT **req** · 2 `char_consent_granted` BOOLEAN **req** · 3 `char_consent_epoch` INTEGER **req** · 4 `socket_number` SMALLINT **req** · 5 `socket_mate_cycles_observed` BIGINT **req** |
| 20 | `char_module_counts` | snapshot | 1 `char_programme_id` SMALLINT **req** · 2 `char_consent_granted` BOOLEAN **req** · 3 `char_consent_epoch` INTEGER **req** · 4 `module_ref` BYTEA **req** · 5 `module_session_count` BIGINT *null* · 6 `module_mate_cycles_observed` BIGINT *null* · 7 `module_sessions_present` BIGINT *null* · 8 `module_seconds_present` BIGINT *null* · 9 `module_sessions_used` BIGINT *null* · 10 `module_seconds_used` BIGINT *null* |

**What the hub writes** (`np_shdr_record.c`, `REQ-FWHUB-126`, `REQ-FWHUB-127`, `REQ-FWHUB-142`, `REQ-FWHUB-151` to `REQ-FWHUB-154`):
only what it keeps, in six tables.

- **`devices`:** `device_model`, `hw_revision`, `manufacture_date` and `factory_id` from the helmet's identity, which
  the hub does not keep, so the builder takes it from its caller; and `record_seq`, the upload order (`REQ-FWHUB-126`
  (e); `OI-PRIV-123` (1), the user, 2026-12-25). The builder encodes the record's content with `record_seq` written
  as 0 and compares it with the last record built from the caller's sequence state: a changed content takes the next
  number, an unchanged one the same number, so an unchanged helmet sends the same `record_seq` and the fleet keeps one
  copy while marking it seen (`REQ-SHDR-14` (d)). It counts changes of the record's content, never sessions or
  dockings. Given no identity or no state, the builder builds nothing. **The state is kept** (`REQ-FWHUB-140`,
  `np_shdr_seq_store.c`): in Config as `shdrseq.rec`, `REPLICATED`, 36 B (the last `record_seq` and the SHA-256 of the
  content it was given to; the content itself until 2026-12-31, when it outgrew the store's 256-byte record), so a factory reset's R-7 zeroes it with the warranty token it orders. `np_shdr_seq_build_persisted()`
  commits the advanced state before it hands the record over, and a failed commit hands over nothing, so no
  `record_seq` leaves the helmet that a later build could give to other content. A state the store cannot read, or
  refuses by its form, builds nothing: only a state never written starts again at 1, because a restart would put the
  helmet's later uploads behind the one the fleet holds. Both copies lost at once still read as never written (a known
  gap). Nothing calls it yet: the hub keeps no identity, and the transfer to the app is not built. **Until schema revision I** the row carried `session_count` and
  `usb_c_insertion_count` instead, counts of use that ordered the uploads and that `OI-PRIV-82` Q4 removes.
- **No consumable count** (`REQ-FWHUB-127`). Until schema revision H the record carried the four consumable counts
  the hub keeps; they are counts of use, so under `OI-PRIV-82` Q4 A and Q4a A they stay on the helmet, coarsened once
  the rated-life buckets are chosen and exact only from helmets in the characterisation window, whose tables are not
  built (`OI-PRIV-123` (3)). The builder does not read them.
- **The per-module totals (§6.11) are not in it.** They have no column in revision K's general tables for most of what they hold: time
  present, time used, faults per code and the accessory ports' rows, and their exposure totals are Q4 counts.
  `module_life` requires a part type and a manufacture month that the totals do not carry. Its `module_ref` the hub
  can now derive (`REQ-FWHUB-141`, `np_module_ref.c`): `NP-MOD-ID-001` §4.1's HMAC-SHA256 of the 8-byte UID, truncated
  to 16 bytes, written in `no_std` Rust in `common/npps-boot` (`CLAUDE.md` §22), under a 32-byte key the helmet draws
  from its TRNG the first time a reference is asked for and keeps in Config (`modref.key`, `REPLICATED`), so a factory
  reset's R-7 destroys it and every reference after the reset is unrelated to those before (`NP-MOD-ID-001` §4.3). The
  key is per helmet (`OI-PRIV-82` Q5 A), so §4.3's enrolment of a second helmet does not apply. As for the warranty
  token, a key is drawn only when none is stored: a key that cannot be read, or is refused, gives no reference and is
  never replaced. Not called yet: no module table is written. The hub image links the Rust library since
  Rev 170, for the [transfer secret](GLOSSARY.md#transfer-secret).
- **A module no longer fitted** (`REQ-FWHUB-143`, `np_modref_book.c`; the user, 2026-12-26). A prediction names a
  module by the `module_ref` the fleet saw from this helmet, the last one it was in. The hub finds a fitted module by
  hashing the fitted UIDs. For one taken out it looks the reference up in its own table of every reference it gave out
  and the UID it was made from (`modref.bok`, `REPLICATED`, 128 entries, `UC-459`), so the app can tell the warranty owner
  which module ID to look for among the modules they keep; a test bench reads modules until one matches (hardware
  being designed elsewhere). `module_ref` cannot be reversed, so without the table nothing could. A module moved into
  another helmet has that helmet's reference and its own predictions there. A factory reset clears the table with the
  key. **Open:** clearing it at a change of owner without a reset (`OI-PRIV-119`); a module whose last helmet is gone,
  broken or reset, which only the module's own record (`NP-MOD-ID-001` MODID-4) can identify on a bench; and how the
  owner reads the ID (a short form printed on the module's label, which the fleet's per-helmet reference makes harmless,
  or the bench alone).
- **`accessory_port_auth` (10), a row for every slot** (`REQ-FWHUB-142`, `np_port_auth.c`). The hub keeps each
  accessory slot's latest authentication verdict, one bit per slot, noted by `np_log_shdr_zone_auth()` and kept in
  Config (`portauth.rec`, `REPLICATED`), and the record carries a row for each of the 19 slots (`accessory_slot`,
  `auth_failed`), whatever was ever inserted. An unreadable verdict store sends no section rather than rows saying no
  slot failed. The fleet ingest stages the record itself, not
  its rows (`OI-PRIV-123` (6), the user, 2026-12-26).
- **`fault_log` (16), `module_inventory` (4), `irlt_telemetry` (15), `storage_health` (17):** the table below names the
  source of each. Each is left out while its source is unknown.
- **The other tables** are listed next, each with what fills it and what it waits on.

> **Rev 169 (2027-01-01) — what fills each table** (`OI-PRIV-123` (6); `REQ-FWHUB-151`). The hub now keeps its faults
> as latest state, every record is one length (`REQ-FWHUB-152`), and the table below names each table's source. Two PBM fault codes were renumbered, because
> they also said "command refused".

**What fills each table but `devices` and `accessory_port_auth`.** The first four are in the record; the hub writes no row
of the others.

| Table | Source on the hub | Waits on |
|---|---|---|
| `fault_log` (16) | **Written:** `np_fault_state.c` (`REQ-FWHUB-151`), one row per kind of fault. `fault_type` is the module type's name and the code (`PBM_BASE_E1`); `fault_source` is `MAIN_PROC`. No section when there is no fault or the table is unknown | — |
| `module_inventory` (4) | **Written when the caller supplies it:** `np_shdr_inventory_read()` (`REQ-FWHUB-154`), from the module map: a row for every socket, empty ones included, the `module_ref` through `np_modref_book_note()` and the part type from the module's elements | A caller of the inventory poll (`OI-HUB-C15`); the Rust library in the hub image (`REQ-FWHUB-141`) |
| `irlt_telemetry` (15) | **Written:** the build flag `NP_IRLT_REGULATORY_CLEARED` | — |
| `storage_health` (17) | **Written when it was read:** `np_storage_health.c` (`REQ-FWHUB-153`), the eMMC's `EXT_CSD` bytes 267 (`PRE_EOL_INFO`) and 268 (`DEVICE_LIFE_TIME_EST_TYP_A`), read once at bring-up; `eol_block_flag` is `PRE_EOL_INFO` 3 | The board's eMMC wiring (`OI-FWHUB-62`), without which the driver refuses and the section is left out |
| `socket_life` (5) | None for its verdicts: nothing measures contact resistance, and the hub counts a module's insertions, not a socket's | A measurement, and a mating count kept per socket |
| `module_life` (6) | The per-module totals (§6.11) and the module's own odometer (`NP-MOD-ID-001` MODID-4) for the mating limit | The module's manufacture month, which the row requires and the tile's identity block (`NP-FW-HEXTILE-001` §7) does not hold |
| `firmware_history` (2) | None: the row requires the safety MCU's version, which no SPI frame carries, and the install method, which nothing records | Both |
| `ota_events` (3) | None: the boot hand-over says only that a trial failed, not from which version or why | An attempt record kept across the reboot |
| `emf_shielding_telemetry` (7), `power_telemetry` (9) | None: no firmware measures attenuation, the [supercapacitor](GLOSSARY.md#supercapacitor), the fan or the PD level | The drivers |
| `hub_thermal_telemetry` (8) | None: only the safety MCU reads the hub NTC | `OI-HUB-C24` |
| `calibration_history` (11) | None that may be sent. **A module's own coefficients never go in:** its nine measured values are as good as a serial number, the same in every helmet the module visits, which is the link `module_ref` exists to prevent (`OI-PRIV-82` Q5 A) | A coefficient of the helmet itself |
| `eeg_impedance_trend` (12) | None: the only impedance measured goes through the wearer, so it is UHDR | The device-only test (`OI-FWHUB-36`) |
| `shdr_accel_records` (13) | `np_accel_shdr.c`'s two booleans, `drop_detected` to be kept as `REQ-FWHUB-151` keeps a fault, so a later gap without a drop does not erase it | The motion sensor's driver; a caller |

**The characterisation window's three count tables** (18 to 20) have no writer either, and four of their counts have no
counter: `OI-PRIV-142`. Their sections would bring the longest record to about 24 KB, for every helmet.

**A row is written only from what the hub knows.** The schema gives most flags the default `FALSE`, which the fleet reads
as "not degraded", so a table whose flags nothing measures is left out rather than sent on its defaults.

**Integers.** The hub's counts are unsigned 32-bit, and `INTEGER` is signed. A count above 2,147,483,647 is never
wrapped: the builder refuses the whole record. So does a string longer than its column or outside printable ASCII, which
is never cut short, and a buffer the record does not fit, which is left holding nothing.

**What the ingest does with a record** (`REQ-SHDR-21`, `REQ-SHDR-22`).

- **It reads format 2 of schema revision K.**
- **A record of another format or revision gets `503`** and is not stored. The phone keeps it until an ingest that reads
  it is deployed. A change to the schema's columns (added, removed or moved) is a new revision letter, and a change to
  this layout is a new format number.
- **A record of format 2 and revision K that breaks this section or a table's constraint gets `400`.** It is the hub's
  fault, and it would be refused every time it is sent.

**A record refused as malformed (`400`)** is kept by the phone, as anything not taken is (`REQ-SHDR-16` (e)). The next
record the phone stages for that helmet replaces it, because staging holds one record per helmet (`FileShdrStaging`).
So a malformed record is sent again at each connection only until the hub's next record, and malformed records never
accumulate. Each record carries every snapshot table in full, so the next accepted record restores everything a
snapshot holds; the append rows of the refused record are lost. The phone does not drop a record on `400`, for two
reasons. A `400` can only mean "malformed" for a format this ingest reads, which the phone cannot see from the answer.
And replacement already bounds the cost.

**The golden record.** `common/testdata/shdr-record-golden.json` holds records `np_shdr_record_encode()` wrote, with the
values they were written from. The hub's host test checks that the writer still writes exactly those bytes, and the
ingest's tests check that its parser reads them back into those values (`REQ-FWHUB-125` (e), `REQ-SHDR-21` (c)). A record
the ingest reads is therefore one the hub produced, not one the ingest's authors wrote.

### 6.13 The helmet ID and the transfer secret (`OI-PRIV-119`; `REQ-FWHUB-144` to `REQ-FWHUB-146`; the secret's store and hand-over built, the rest designed)

> **Rev 168 (2026-12-31) — designed; the transfer secret's record and the hand-over are built.** The user's
> ruling of 2026-12-24 on `OI-PRIV-82` (Q10 A, Q11 B) fixed what the [helmet ID](GLOSSARY.md#helmet-id) and the [transfer secret](GLOSSARY.md#transfer-secret) must do
> (`NP-FW-EMMC-002` §A.7 (2), (5)); this section is how the hub does it. **Three choices were asked and ruled by the user
> on 2026-12-29, each as recommended** (`docs/human-input/oi-priv-119-helmet-id-and-transfer-secret.md` §4): Q1 **K**, a
> factory reset keeps `e`; Q2 **D2**, two helmet keys, each certified naming only what its reader holds; Q3 **T1**, the
> warranty token stays as the fleet's era key, drawn anew at a change of hands, and the new-token command (§4.8) is
> retired. **Built:** `np_transfer_secret.c` (`REQ-FWHUB-145` (a) to (d), `REQ-FWHUB-146`), with the digest in
> `common/npps-boot`, tested by `np_transfer_secret_tests`, and linked into the hub over the retained store (Rev 170, `OI-PRIV-127`).
> **Not built:** the helmet ID, the blobs and their verifier, the serving of `e`, format 2, the keys. The cryptographic
> forms (the blobs' exact bytes, the certificate) are the cryptography reviewer's (`OI-EMMC2-02`; `OI-PRIV-118` (2)), and
> their code goes in `common/npps-core` (`CLAUDE.md` §22).

**(a) The [helmet ID](GLOSSARY.md#helmet-id)** (`REQ-FWHUB-144`).

| Property | Design | Why |
|---|---|---|
| Length | 128 bits (16 bytes) | It must be unique across the fleet, because the fleet joins a helmet's eras by it: with n helmets the chance that two share an ID is at most n²/2¹²⁹ (the birthday bound), below 2⁻⁸⁰ for ten million. It must not be guessable from anything printed, and 128 random bits are not. The [helmet commitment](GLOSSARY.md#helmet-commitment) does not lean on it: `r` is 256 bits (§A.7 (1)) |
| Drawn | by the helmet's own [TRNG](GLOSSARY.md#trng) (`NP-FW-EMMC-002` §A.3), at the manufacturing step that writes the tier record (`REQ-UPG-04`) | The station never chooses the value, so no station record could have been the source of it. The station keeps no record pairing it with the serial (`REQ-FWHUB-144` (b)) |
| Written | once, into storage that no reset step (R-5 to R-10) touches and that no field path can write. **Recommended: the [STM32N657](GLOSSARY.md#stm32n657)'s [one-time-programmable](GLOSSARY.md#otp) fuses**, read by the main processor that builds the record; **fallback: the eMMC factory region** (`OI-RESET-07`). Not the safety MCU's OTP beside the tier record: the safety MCU has no use for it, and reading it from there would put a Class C change on the path of an SHDR field | Fuses also survive a replacement of the storage chip (`OI-SVC-03`); a region on the eMMC would not, and a helmet with a new chip would start a second history. **Open, part-specific:** which fuse words are free to the application on this part, whether they can be hidden from the debug port after provisioning, and how many bits the part spends on redundancy; none is read from ST's RM0486 yet, so the placement is chosen when they are (`OI-PRIV-119`) |
| Read by | **the admin pairing only** (§2.6), on a session whose handshake authenticated that pairing's key, for the helmet commitment (§A.7 (1)) and a claim (§A.7 (3)); and the record builder, which writes it into the fleet record ((b)). The secure channel is not built (`OI-SIMFW-71`), so nothing reads it on a device until it is | A user's pairing has no use for it, and an ID an app read for a wearer could be kept beside that person. Repair's read from a returned helmet is the depot's procedure (`OI-PRIV-124`) and the claim's (`OI-PRIV-121`); a reader wider than the admin pairing is decided there |
| Never | in the advertisement or the device name, the [USB](GLOSSARY.md#usb) descriptors (`iSerialNumber` included), a log, a diagnostic export, an EDF+ file, a UHDR export, or anything printed on or shipped with the helmet | Q11 B: a value that appears beside the serial, or in a file that leaves with the person, is a printed ID |

**(b) Its field in the fleet record: format 3** (§6.12; this design said 2 until the fill of `REQ-FWHUB-152` took that
number). Format 2 carries no helmet identity. Format 3 adds, after the
eight-byte header, the 16-byte helmet ID once, and after the last section, before the fill, a signature block over every preceding byte
of the record. The fleet keys a helmet on the ID in place of the serial `OI-PRIV-105` Q1 named (`REQ-SHDR-02`, restated
when built), and a record whose block does not verify joins no eras (the `OI-PRIV-105` Q3 rule, kept). The record still
carries no token (§6.12: the token is the upload's header). **The block follows Q2 D2:** the helmet's fleet key signs
it, and the key's factory certificate, which names the helmet ID and not the serial, travels with it, so the fleet
checks it against the factory authority's public key and needs no list; the certificate's bytes are the reviewer's. Schema revision L re-keys the fleet tables on the ID (`REQ-SHDR-24` to `-26`
restated), and is built with the format. Because the record carries the ID, the record's transfer to the app (§2.5, not
built) is served to the admin pairing only, as the ID is.

**(c) The [transfer secret](GLOSSARY.md#transfer-secret)** (`REQ-FWHUB-145`). A 256-bit value from the same TRNG. The hub keeps a current `e` (none
before the first registration) and at most one pending `e′`, together, in one record written whole, so a power
loss leaves the old pair or the new one. **Q1 K: a factory reset keeps it**, so the record lives outside Config, in a store
the reset does not touch and the hub can write (`np_xfer_hal_store_read()` and `_write()`). Config is
wiped by R-7, and the factory region of `OI-RESET-07` is write-once, so it is a store of its own, the
[retained store](GLOSSARY.md#retained-store) (`NP-FW-NVRAM-001` §3.6, `REQ-FWHUB-148`, `REQ-FWHUB-149`), and the hub image links
both. The record (`np_transfer_secret.h`) is magic `NPXS`, version 1, flags (e held, e′ held, a
hand-over owed), two zero bytes, `e`, `e′`: 72 bytes, refused whole when any check fails, and never written over then.

A registration is two admin-signed commands, a fourth blob kind on the protocol upload path with its own magic and the
same steps 0 to 7 as the new-token command (§4.8.4: the challenge, the encrypted link, the admin pairing's key, the
signature, the serial):

1. **Prepare.** The blob names `SHA-256(e)` of the current secret (or 32 zero bytes when the hub has none). The hub
   refuses it if that is not the secret it holds and can read. If an `e′` is already pending it keeps it; otherwise it
   draws one and writes the pair before it answers. A retry after a lost answer therefore gets the same `e′`, and the
   registry, which already holds its digest, answers `commitment_registered` (`409`) to the same commitment.
2. **The app's part.** The app reads `SHA-256(e′)` (never `e′`) and, when the hub had one, `e`, sends the registry the
   digest and `priorTransferSecret` (§A.7 (2)), and waits for `registered`.
3. **Commit.** Sent only after `registered`, the blob names `SHA-256(e′)`. The hub refuses it unless that is the pending
   value, then writes `e′` as current with nothing pending. A commit replayed after it landed names a value no longer
   pending and is refused; the app reads the current digest and finds it landed.
4. **Discard.** An admin-signed blob naming the pending digest drops it, for a registration the owner abandons. Nothing
   else drops a pending `e′`: a refused registration leaves it for the next attempt.
5. **Start over** (Rev 170; the user, 2026-12-31, `OI-PRIV-127` Q4 S2). When the record can no longer be read, for
   example after the main board was replaced, every step above is refused for good. An admin-signed blob then clears it
   (`np_xfer_start_over()`, `REQ-FWHUB-155`), and the next registration is a first one. The hub refuses it for a record
   that reads, and for one it could not read this time. The app says before it is sent that an earlier registration stays
   until its own date or until its owner ends it.

**The blobs' layout (proposed, for the cryptography reviewer; not built).** One blob kind for every step, laid
out as the retired token blob was (§4.8.1) so that the verifier's steps 0 to 7 are the reset blob's and the token blob's
without change. Little-endian, packed, 184 bytes:

| Offset | Size | Field | Value and rule |
|---|---|---|---|
| 0 | 4 | `magic` | `"NPHE"` (`0x4E504845`), distinct from `"NPHP"`, `"NPHR"`, `"NPHU"` and the retired `"NPHT"` |
| 4 | 2 | `version` | 1; any other value refused |
| 6 | 1 | `request` | `0x01` prepare, `0x02` commit, `0x03` discard, `0x04` start over; any other value refused |
| 7 | 1 | `reserved` | 0, so `device_serial`, `challenge` and `signer_key` sit at the offsets of the other admin-signed kinds |
| 8 | 32 | `device_serial` | the helmet's serial, checked by `REQ-FWHUB-90`'s rule |
| 40 | 16 | `challenge` | the one-time upload challenge (`REQ-FWHUB-97`) |
| 56 | 32 | `signer_key` | the admin pairing's Ed25519 key (§2.6), never a protocol key |
| 88 | 32 | `named_digest` | prepare: `SHA-256(e)` of the current secret, or 32 zero bytes when none is held; commit and discard: `SHA-256(e′)` of the pending one; start over: 32 zero bytes, since the hub can name nothing |
| 120 | 64 | `signature` | Ed25519 over bytes 0 to 119 by `signer_key` |

The magic and the request are inside the signed region, so a signed blob of one step, or of another kind under the same
key, cannot be relabelled. The answer goes on `UPLOAD_CHECK` with the blob's SHA-256 and a verdict, as for every kind; a
prepare's answer also has to give the app `SHA-256(e′)`, which `UPLOAD_CHECK` does not carry, so the app reads the digest
from the characteristic that serves it. **Left to the reviewer:** whether a domain string belongs in the signed region,
whether the commit should carry anything from the registry's answer (as proposed it carries only the owner's word, which
the hub cannot check), and the exact bytes; the builder goes in `common/npps-core` (`CLAUDE.md` §22) with vectors the
hub's tests read, as `token_blob` had.

`e` is served only to the admin pairing, on an authenticated session, and only for step 2: whoever holds `e` can end the
current owner's registration by registering over it. A digest registers nothing, so whether the depot's look-up, which
asks the registry by `SHA-256(e)`, reads it on another pairing is `OI-PRIV-124`'s to decide. Until the secure channel exists nothing is
served and every blob is refused at step 4, as §4.8 is.

**(d) What a commit that replaces an earlier `e` does** (`REQ-FWHUB-146`). It is the only moment the hub learns its
registration changed hands: the registry marked the earlier registration transferred in the transaction that took the
new one (`REQ-WARR-07`). So that commit's own write also marks a **hand-over owed**, and `np_xfer_settle()`, called after
the commit and at every bring-up once Config is mounted, does it: it empties the module book (`np_modref_book_clear()`,
`REQ-FWHUB-143` (d)), whose look-ups would otherwise tell the new owner about modules they never had, and draws a new
warranty token (`np_warranty_token_renew()`; Q3 T1), so the fleet starts a new era for a sale without a reset. It clears
the mark only when both have succeeded, so a power cut or a failed write between the commit and either step leaves it
owed for the next settle. Each step may run twice harmlessly. A first registration (no earlier `e`) owes nothing. A re-registration
by the same owner after ending their own also clears the book: the hub cannot tell owners apart, and the cost is the
look-ups of modules no longer fitted.

**(e) The helmet's keys (Q2 D2).** `OI-PRIV-106` (4) gave the helmet one Ed25519 key, listed by serial and used for the
recall record and the SHDR record; held beside the serial and beside the helmet ID it rejoins them. Under D2 the helmet
holds **two** keys, made on the hub at the factory: a **recall key**, whose certificate names the serial and which signs
the recall record, and a **fleet key**, whose certificate names the helmet ID and which signs the fleet record and a
claim's challenge (a claim discloses the helmet ID by design, `NP-FW-EMMC-002` §A.7 (3)). The fleet keeps no per-serial
list, and the factory authority keeps no issuance log pairing the serial, the helmet ID and the two keys. Nothing about
either key is built here.

### 6.14 The fleet's predicted faults on the helmet (`REQ-FWHUB-150`; `OI-PRIV-126`)

> **Rev 171 (2026-12-31) — new.** The hub's half of `NP-SW-001` §6.3.11 (`SWR-PF-02`, `SWR-PF-04`) and
> `NP-INFRA-001` §3.3g. Built in `np_prediction_store.c` and `np_prediction_resolve.c`, but for the two things named at the
> end.

The fleet answers a helmet's upload with the faults it predicts for that helmet. The list is kept on the helmet (the user's
answer Q3 A of 2026-12-29), so everyone who connects sees the same one, whoever's phone uploaded. The hub decides nothing
from it: a prediction is never safety-critical, and no session waits on one.

- **It is replaced whole.** `np_pred_replace()` checks the list by the rules of `NP-PREDICTIONS-V1`, writes it as one file,
  and only then serves it. A list that breaks a rule, or a write that fails, leaves the set as it was. A list equal to the
  one held writes nothing, which is what most uploads bring. An empty list is a list; "none was ever received" is a
  different state, and the app shows the two differently (`SWR-PF-05` (c)).
- **It is kept in a file of its own on the [SHDR](GLOSSARY.md#shdr) partition**, with a [CRC-32](GLOSSARY.md#crc) of the list, so a factory
  reset clears it with the partition (R-6). A boot that may not mount SHDR neither reads nor writes it. A file that cannot
  be read, or is damaged, is unknown: the read is refused, not answered "never received", until the next list replaces it.
- **Only the admin pairing replaces it**, over the encrypted link. That is the warranty owner's pairing (§2.6), whose app
  uploads the record. Without that check any phone that pairs could put a fault in front of the owner, or hide one.
- **Any pairing reads it**, on `PREDICTED_FAULTS` (0x0025) over an encrypted link. The set is longer than one value, so it is
  read in pages: the app writes a page number and reads that page, which carries the CRC-32 and the length of the whole
  set with up to 76 bytes of it. A page of a set that was replaced meanwhile has another CRC, and the app starts again.
- **The hub says where each module is.** The fleet names a module by its `module_ref`, which only this helmet can resolve
  (§6.12, `REQ-FWHUB-143`). For each module entry the hub gives the socket the module is fitted in now, numbered from 1; or,
  for one not fitted, its UID, to look for among the modules kept aside; or that it does not know the reference, as after a
  factory reset. It resolves them each time page 0 is chosen, so a module moved since the last connection is right.

**Not built.** *The write.* The hub cannot tell which pairing is on the link until the secure channel's session exists, and
an operation that needs an authenticated sender travels inside that session, never as a bare GATT write (§2.5;
`OI-SIMFW-71`). So nothing calls `np_pred_replace()`, and no characteristic takes a list; the host tests run it. The resolution is in the
image: `np_hub_control_app_main()` reads the module book and installs the resolver on a boot that may mount SHDR. Whether a list also needs a signature the hub could check is the
cryptography reviewer's (`OI-EMMC2-02`).

## 7. Safety MCU interface

The hub is always SPI master; the [STM32G071](GLOSSARY.md#stm32g071) is slave. Two frame types.

### 7.1 Extended heartbeat — 66 bytes, every 200 ms

Hub sends `np_safety_tx_ext_frame_t`: magic (`0xBE`, `0xA7`), enable mask, `session_status` bits,
`channel_count`, checksum, `current_ua[14]` (32 bits each), extended checksum. The MCU simultaneously returns its
8-byte reply and its reports at their fixed window offsets; the hub reads the 66-byte window. **The frame grew from 42 to 66 bytes (`OI-UINT16-01`, the principal, 2026-11-20):** the commanded current is 32 bits, so no current a descriptor can carry is cut off at 65.535 mA on its way to the safety MCU. `current_ua[]` is 56 bytes (was 28), the extended checksum covers bytes 8 to 63, and the 4-byte zero tail that widened the reply window (added at 38 to 42, `OI-UINT16-01`, 2026-11-12) is gone, because the window is now larger than the reports need: they still sit at window bytes 8 to 41, and bytes 42 to 65 are zero. The reply-window offsets of the impedance, cardiac-status, tier and withhold reports are unchanged. The safety MCU's per-phase charge arithmetic was rewritten so the widest product, 2^32 − 1 µA times 2^32 − 1 µs, fits `uint64` (the former form multiplied by 2000 and could not); it gives the same value for every input the old form handled, and a `_Static_assert` proves the bound from the field types.

**Heartbeat sequence counter (Rev 11, `NP-FMEA-001` OI-FMEA-12 (a)).** Bits 5–7 of `session_status`
carry a 3-bit counter (`NP_SESSION_STATUS_SEQ_*`, `np_spi_wire_types.h`) that
`np_safety_spi_heartbeat()` advances on **every** frame it builds, including one whose transfer fails,
so a retry is never a repeat. `REQ-FWHUB-42`: **the hub never sends two consecutive heartbeats with
the same counter.** The safety MCU resets its heartbeat watchdog only once the counter has made two
consecutive forward steps of 1–3 (`np_spi_watchdog_seq_accept()`), so a hung hub whose SPI keeps
re-sending one buffer, or alternating two, trips the 1.5 s watchdog. Consequences for the hub: the
first grant after a safety-MCU reset, or after three or more consecutive lost frames, arrives two
heartbeats later (400 ms); and the watchdog now tolerates at most **four** consecutive lost
heartbeats, not six. The counter is not a predicate: it carries no hub state, so it does not open the
path `NP-FW-BENCH-001` §7.2 closes.

`current_ua[]` carries **commanded** current magnitudes from the session descriptor — **not**
ADC-measured values. This matters for classification: a commanded magnitude is a device-configuration
fact (SHDR class); a measured one would be a statement about tissue.

Reply status bits (`NP_SAFETY_STATUS_*`): `FAULT`, `WATCHDOG`, `CUTOFF`, `IMPEDANCE`, `THERMAL`,
`CHARGE`, `CARDIAC`, `SIG_PENDING`.

### 7.2 Requested vs granted masks

`REQ-FWHUB-17`: **the heartbeat transmits the *requested* mask, never the granted echo.**
Transmitting the granted mask would mean a newly-requested enable never reaches the safety MCU — the
hub would ask only for what it already has. `np_safety_spi_get_granted_mask()` is read-only state
for the hub's own decisions.

The relationship is one-directional and is the whole safety architecture in one line: **the hub
requests; the MCU grants; the MCU owns the [GPIO](GLOSSARY.md#gpio).** A granted bit absent from the request is
impossible; a requested bit absent from the grant is routine and must be handled as "not enabled".

### 7.3 Session signature — 134 bytes, once per session

Ordering is a requirement (`REQ-FWHUB-18`), because each step establishes the precondition of the next:

1. heartbeat with `session_state = RUNNING` → MCU observes `ACTIVE` 0→1, sets `SIG_PENDING`, and resets its
   per-session state, the channel declarations included
2. `np_safety_spi_send_session_sig(signer, hash, sig)` — the 32-byte public key of the paired app whose key verified at
   load (Rev 161, `REQ-FWHUB-18` (c); the frame was 102 bytes without it), the 32-byte SHA-256 of the signed
   descriptor portion, and the 64-byte Ed25519 signature over that digest (§4.1). The MCU's reply *during this transfer is
   discarded.*
3. the **second heartbeat reply after the signature frame** is the definitive result: `SIG_PENDING` cleared =
   verified; still set = **rejected → abort the session and request no enables**. (Rev 129: this read
   "the next heartbeat reply". The MCU stages each reply for the *next* transfer (`np_hal_spi_send_reply`), so the first
   reply after the frame was staged before the MCU processed it.)

`np_safety_spi_request_enable()` with a non-zero mask must not be called before step 3 succeeds, and the channel
declarations (the per-channel areas and waveforms, `REQ-FWHUB-36`) are sent after it, since step 1's reset would wipe any sent before.

**Built (Rev 129, `OI-FWHUB-48`, closing `OI-SIMFW-74`):** `np_runner_run` does this before anything is
declared or requested (`session_sig_handshake`, `np_session_runner.c`), counting heartbeat replies through
`np_safety_spi_get_reply_count()`. It sends the signature once the third reply after the state turned RUNNING shows
`SIG_PENDING` (one transfer may be in flight carrying the old state, and the next reply was staged before the MCU saw
RUNNING), and reads the verdict in the second reply after the frame. Each wait is bounded by the MCU's own watchdog,
`NP_SAFETY_WATCHDOG_MS`: replies that have not come by then mean the link is down and the MCU has cut every line. A
refusal, an MCU that never marks the start, or a failed transfer ends the session as `NP_ABORT_SAFETY_MCU`; no replies,
as `NP_ABORT_WATCHDOG`. The session clock starts again after the verdict, so no command is late by the handshake's
length (about five heartbeats). Tests: `np_runner_run_tests` (order, refusal, no start, silence, real heartbeat
timing) and `NP-SIM-FW-001` §31 (a line granted with no test aid; a protocol signed with another key refused).
**The keys (decided by the principal, 2026-12-09; `OI-FWHUB-48` part 3, closed; `docs/human-input/oi-fwhub-48-protocol-signing-keys.md` §7).**

1. **Who signs.** Each app paired with the helmet through the secure channel (§2.6: the printed code, opened by a physical
   action) has its own Ed25519 protocol-signing key. The key is made and kept on that device, and the private half never
   leaves it. The app sends the public half at pairing, inside the authenticated channel, and the helmet keeps one per
   paired app. The key belongs to one app installation, not to a person or a fleet. NeurOne signs no protocol, sees none in
   order to sign it, and holds no protocol-signing private key, so signing works offline (`CLAUDE.md` §5.1, §23).
   *Rejected:* one fleet key in [OTP](GLOSSARY.md#otp) with NeurOne signing (NeurOne sees every protocol, and one recovered key signs for every
   helmet). A per-unit key with NeurOne signing (NeurOne still sees protocols, and every new protocol needs its service
   online). The OTP root certifying each app key (NeurOne online at every pairing).
2. **The hub** verifies a protocol against the protocol keys of its paired apps. This replaces `NP_CFG_PROTO_PUB_KEY`,
   which nothing defines (read through `np_proto_hal_get_proto_pubkey`, a HAL stub).
3. **The safety MCU's trust is its own.** The MCU keeps its own list of protocol keys in its own flash. It adds a key
   only while it senses, on an input wired to the MCU itself and not reported by the hub, a physical action at the helmet.
   A hub that misbehaves therefore cannot enrol a key at any other moment, so the Class C check does not reduce to the
   hub's Class B one (`OI-SW03-01`).
   *Rejected:* mirroring the hub's table (the MCU would then catch only corruption). The OTP root's holder signing each
   enrolment (NeurOne online at every pairing).
   *Limit, accepted:* during the action itself, a hub that misbehaves could pass its own key in place of the app's. The
   action narrows that window but does not close it.
   The OTP root no longer verifies protocols.
4. **Room for another algorithm.** OTP reserves room for the 32-byte SHA-256 of a future post-quantum (ML-DSA, [FIPS 204](GLOSSARY.md#fips-204))
   root key beside the Ed25519 one. ML-DSA-44 verification time and RAM on the STM32G071 are measured before the OTP
   layout is fixed.

**Built (Rev 161, `OI-FWHUB-49`, the firmware half; the user, 2026-12-09):**

- *The hub.* Every pairing entry holds its app's protocol key (§2.6, `REQ-FWHUB-94` (g), (h)). `np_protocol_verify_and_parse`
  tries the paired apps' protocol keys in table order; the first that verifies is the signer, kept with the digest and the
  signature for step 2. With no app paired, or a table that is not trusted, every protocol is refused as a bad signature
  (`REQ-FWHUB-76` (c)). `NP_CFG_PROTO_PUB_KEY` and `np_proto_hal_get_proto_pubkey` are retired. The reset and new-token verifiers refuse any
  paired app's protocol key as a signer. `np_safety_spi_send_proto_key` frames the 40-byte protocol-key command, and
  `np_safety_spi_get_key_report` reads the MCU's key report (`REQ-FWHUB-109`).
- *The safety MCU* (`np_proto_keys.c`, SW01-M12; `REQ-FWHUB-108`). Its own list of up to `NP_PROTO_KEY_CAPACITY` keys, in
  two 2 KB flash pages of its own (pages 60 and 61, `0x0801E000` to `0x0801EFFF`, below its NV pages; the image region shrinks
  from 124 to 120 KB). Each page holds a whole snapshot, the [CRC](GLOSSARY.md#crc) written last, so a power loss leaves the other page. A rising
  edge on its own action input, `np_hal_proto_key_action()`, opens a window of `NP_PROTO_KEY_ENROL_WINDOW_MS` (180 s, not
  derived, `UC-426`) that admits one key. REMOVE and CLEAR need no action. Every change is made only between sessions. The
  session-signature check looks up the signer the frame names and verifies once: an empty list is `NP_FAULT_SLOT_UNPROV`,
  a list that is not trusted or whose RAM copy fails its CRC is `NP_FAULT_SLOT_KEY_CRC`, and an unknown signer is
  `NP_FAULT_SLOT_SIG_FAIL`, counted towards the hard lock as a bad signature is. UNPROV and KEY_CRC now clear at the next
  session start, because enrolling a key can remove their cause; a line is still granted only on a verified signature. The OTP
  root takes no part in it (its use is `OI-FWHUB-51`).
- *The simulator* (`NP-SIM-FW-001`): the safety harness sends both frames through the hub's own senders, and `proto_enrol`
  has the hub send the TEST app's key as the end of pairing will. From an MCU with an empty list, an action at the helmet
  and an enrolment let the paired app's protocol run; with no action the MCU takes no key and grants nothing; a protocol
  from an unpaired app is refused by the hub (`np_sim_hub_run_tests`).

**Still not built** (`OI-FWHUB-49` stays open): the app's persistent key in the browser, which has no keystore (on Android, iOS and the desktop it was built 2026-12-11, `NP-SW-001` `REQ-SW03-73`, `OI-UI-KMP-07`); the pairing channel and the
callers that would send ENROL, REMOVE and CLEAR (stage 2, a removal, the physical reset; `OI-SIMFW-71`); and the action
input's pin. On the STM32G071 `np_hal_proto_key_action()` returns false, so until EE names the line and its debounce no key
can be enrolled on a device, and no device can start a session (fail-closed).

**What the MCU's check does not cover** (`OI-FWHUB-50`): the MCU receives the 32-byte digest and the signature, never
the protocol, and keeps no replay record. A hub that misbehaves could present an old, validly signed digest while
running something else, whichever key signed it.

**The OTP room and the ML-DSA measurement:** `OI-FWHUB-51`.
The MCU verifying the same signature the hub verified is not redundancy for its own sake: it is what
makes "the headset rejects unsigned or corrupted protocols" (CLAUDE.md §4.2) a Class C claim rather
than a Class B one.

### 7.4 Geometry gates

While `set_geom_required` / `set_geom_required_tdcs` / `set_geom_required_bes` is set, every heartbeat
carries the corresponding `session_status` bit (2, 3, 4) and the MCU keeps that channel **out of
`granted_mask`** until it has applied a valid electrode-area command. A lost or delayed area command
therefore fails **closed**. All three are cleared on session end/abort and by
`np_safety_spi_disable_all()`. Bits 5–7 of `session_status` carry the heartbeat sequence counter
(Rev 11, §7.1); no flag bit is free. See §5.4.

**Withhold report — why a gate held a line (`REQ-FWHUB-82`, `OI-SIMFW-61`).** A gate that holds a
requested line clears it from `granted_mask` with status `OK` and no fault slot, so the hub could not tell
an undeclared [waveform class](GLOSSARY.md#waveform-class) or a missing electrode geometry from any other withhold. The MCU now says,
in the spare bytes of its reply window (`np_safety_withhold_report_t`, `np_spi_wire_types.h`): window
bytes 31 to 41, straight after the tier report (24 to 30) and the last report in the window (its bytes 42 to 65 are zero), are a magic byte
`0x8E` and four 16-bit masks, then the additive 16-bit checksum of bytes 0 to 8 that the other reports
use. Bit *n* is the line's `NP_SAFETY_EN_*` bit. Two masks are **conditions**: the lines the hub
**requested** for which the **waveform-declaration gate**'s condition holds (`np_charge_monitor_decl_gate`:
no class declared) and for which the **electrode-geometry gate**'s holds (`np_charge_monitor_geom_gate`:
the session needs a geometry and none is applied). A line both gates hold is in both. Two masks are
**decided**: the lines among those that **no other check the MCU evaluates holds**, so that fixing the
one gate releases the line. A line a gate holds that something else also holds is in its condition mask
and not in its decided mask, which is how a reader tells the deciding cause from one that is true but not
enough. A line held by both gates is decided by neither. "Something else" is read as conditions from state
the MCU already keeps, in the terms of the checks themselves (`np_safety_main.c`, `other_refusals_for_report`):
the heartbeat grant's all-channel refusals (`FAULT`, `THERMAL`, `CHARGE`, a pending session signature, a
heartbeat timeout; `np_spi_watchdog.c:137`), the cardiac block (a cutoff, a lockout, and the interlock's
pre-arm and hub cross-check holds, which raise no flag; `np_cardiac_interlock_held_mask`), the impedance
gate (`np_impedance_check_held_mask`), the tier gate (`np_tier_identity_is_t2`) and the other charge gate.
Nothing the MCU does not evaluate is named. **The MCU's order in a loop iteration**, for the record
(`np_safety_main.c`): the heartbeat grant (`np_spi_watchdog_tick`, line 399, only on a heartbeat), the
thermal tick (514), the impedance poll (515), the cardiac tick (521), the geometry gate (529), the
declaration gate (535), the impedance gate (541), the tier gate (548), then the decision (552). The two
charge gates run *before* the impedance and tier gates, so "no earlier check refused it" could never let the
tier gate or a failed contact check be the deciding cause; the report reads every other check as a
condition instead, which is the question a person fixing the line asks. All four masks are recomputed on
every loop iteration from the request and the conditions, because the gates run on every iteration while
`granted_mask` is re-granted only when a heartbeat arrives, so they are steady across the 200 ms. The
frame length, the 8-byte reply and the heartbeat timing were unchanged by this report, which filled the 38-byte
frame's spare window exactly; since `OI-UINT16-01` the frame is 66 bytes (§7.1) and the window ends in 24 zero bytes
(Rev 142: this read as if the frame were still 38 bytes). Nothing is deployed, so no earlier layout is kept (the first build of this report,
7 bytes with the two condition masks only, was never released). `np_safety_spi_get_withhold_report()`
returns the four masks and `false` when the last reply carried no valid report (wrong magic, wrong
checksum, or a decided line outside its condition mask), so a stale cause is never shown. The report is
about device geometry and declaration state, not a person, and is **not** written to SHDR.

### 7a. Cervical VNS re-enable manager

`np_cvns_reenable.c` decides when the hub may assert `NP_SESSION_STATUS_CVNS_REENABLE` after the
safety MCU's cardiac interlock has cut cervical VNS. It is **pure C with no FreeRTOS dependency**,
which is why it is host-testable (`np_cvns_reenable_tests.c`, 548 lines).

**All three gates, in order, or the bit is not asserted:**

1. `NP_CARDIAC_LOCKOUT_MS` (30 s) since the hub **observed** the cutoff — the first heartbeat
   reply with `CARDIAC` set. Because the hub's observation lags the MCU's cutoff by at most one
   heartbeat period (200 ms), **the hub's window always fully contains the MCU's own
   `NP_CARDIAC_LOCKOUT_MS` window**; the MCU can never see the bit while its lockout is active. The
   containment is the argument — not the equality of the two constants.
2. Explicit operator/user confirmation via the app. Confirmations are **single-use**, accepted only
   *after* the lockout has elapsed — a stale pre-lockout tap is **rejected, never queued** — and are
   consumed by step 3.
3. A **new** hub-side impedance check, started by the confirm, that **passed**. Fail, garbage or
   timeout (`NP_CVNS_REENABLE_IMP_TIMEOUT_MS`, 5 s) all return to `AWAIT_CONFIRM`.

```
IDLE ──CARDIAC rising edge──▶ LOCKOUT ──30s──▶ AWAIT_CONFIRM
  ▲                                                  │ confirm()
  │                                                  ▼
  │◀─CARDIAC cleared / session not running──   IMPEDANCE
  │                     pass │   fail/timeout └──▶ AWAIT_CONFIRM
  │                          ▼
  └──CARDIAC cleared──── ASSERTING ──2s, CARDIAC still set──▶ AWAIT_CONFIRM
```

`ASSERTING` is the **single** bit-emitting state and every anomaly exits it. The assertion is
bounded: `NP_CVNS_REENABLE_ASSERT_TIMEOUT_MS` (2 s, ten heartbeats) — if the MCU has not cleared
`CARDIAC` by then, the hub deasserts and requires a fresh confirmation **and** a fresh impedance pass.

`REQ-FWHUB-19`: `np_cvns_reenable_bit_active()` is the **only** legitimate source of the bit. The
heartbeat task mirrors it into `np_safety_spi_set_cvns_reenable()` once per beat, and
`np_runner_run()` hard-resets the manager at session start so no cutoff, confirmation or assertion
state crosses a session boundary.

**Recoverable vs not.** A heartbeat with `CARDIAC` and **none** of
`NP_CVNS_NONRECOVERABLE_FAULTS` (`FAULT | WATCHDOG | THERMAL | CHARGE`) is a *recoverable* cardiac
cutoff: the hub holds the session and runs this flow instead of aborting. `CUTOFF` and `IMPEDANCE` are
expected companions of a cardiac event and do not force an abort by themselves.

**Safety backstop.** The Class C safety MCU independently ignores the re-enable bit while its own
lockout is active (`np_cardiac_interlock_reenable()` denies during `s_lockout_active`). All of §7a is
therefore a *usability and dose* mechanism layered over a Class C denial, which is why it can be
Class B.

---

## 8. Module drivers

Every driver implements the same five functions — `detect`, `init`, `control`, `telemetry`,
`shutdown` — and exposes **no per-module header**: the registry is the single wiring point (the
"registry idiom"). `control(slot, NULL, 0)` is the universal stop.

Each driver's hardware seam is a named `OI-*` HAL stub. Those stubs are the hardware-bring-up backlog
and are listed per driver in the source banners; they are **not** repeated here, because a list
duplicated between a spec and a header is a list that will disagree.

**A driver refuses a value outside a limit it holds. It never clamps one (`REQ-FWHUB-78`).** A clamped
command is a different stimulus from the one authored (CLAUDE.md §3; `NP-NPPS-REF-001` `REQ-NPPS-23`
(c)), so a command above a ceiling, or below a floor, returns `NP_HUB_ERR_INVALID_ARG` and nothing
else happens. Until Rev 58 five of these were clamps. The limits kept their values:

| Driver | Limit (unchanged) | Before | Now |
|---|---|---|---|
| `np_mod_stim.c`, BES/tACS | amplitude ≤ 1000 µA (`STIM_MAX_AMP_BES_UA`) | driven as 1000 µA | refused |
| `np_mod_stim.c`, tDCS | current ≤ 2000 µA (`STIM_MAX_AMP_TDCS_UA`) | ramped to 2000 µA | refused |
| `np_mod_stim.c`, tDCS | ramp ≥ 30 s (`STIM_MIN_RAMP_S`) | lengthened to 30 s | refused |
| `np_mod_vns.c` | amplitude ≤ 40 mA (`NP_VNS_MAX_CURRENT_UA`, the stop-gap of `OI-VNSCLIP-09`) | driven as 40 mA | refused |
| `np_mod_intranasal.c` | duty ≤ `0x32`, 25 % (`INS_DUTY_MAX`) | written as `0x32` | refused (**interim**) |
| `np_mod_pbm.c`, slot and socket paths; `np_socket_dispatch.c`; `np_pbm_drive_set_duty()`; `np_pbm_session_start()` | duty ≤ `0x32`, 25 % (`NP_PBM_DUTY_MAX_REG`) | written as `0x32` | refused (**interim**) |
| `np_mod_stim.c`, BES/tACS | frequency 0.5–40 Hz (`NP_BES_FREQ_MHZ_MIN`, `_MAX`; CLAUDE.md §3) | no hub limit: any value reached the DAC | refused outside |
| `np_mod_eeg.c` | gain code 0–6 (`NP_EEG_GAIN_CODE_MAX`; the wire definition, §4.6) | masked into the 3-bit field: code 8 ran as 1× | refused above |
| `np_mod_eeg.c`; load-time check only for the 21-channel cap (driver not built) | notch one of the four values the wire names, none, 50 Hz, 60 Hz and the measured mains (`NP_EEG_NOTCH_MAX`, which is `NP_EEG_NOTCH_MAINS`; `REQ-FWHUB-120`, `OI-FWHUB-52` (3)) | stored as authored; no driver filters on any notch value yet | refused above |
| `np_mod_visual.c` | the photic, [EMDR](GLOSSARY.md#emdr) and retinal PBM modes only (`NP_VISUAL_MODE_MAX`; `REQ-FWHUB-78` (m), Rev 128) | not checked: the combined photic and EMDR mode drove a light nothing defined, and a mode the encoding does not name lit nothing while the session was marked running | refused |
| load-time check only (driver not built) | clinical tACS frequency above 0 Hz (`NP_CLIN_TACS_FREQ_MHZ_MIN`, 1 mHz; the 0.5 Hz floor had no source, `UC-082`) | not checked | refused below |

- **One predicate, two places.** `np_cmd_limits_check()` (`np_cmd_limits.h`, header-only and pure) is
  called first in each driver's `control()`, and `np_cmd_limits_admit()` runs it over every command in
  `np_runner_load()`, after the photic check (§5.2). So the person learns of the refusal when the
  protocol is sent. **The load-time status is its own: `NP_HUB_ERR_OUTSIDE_LIMIT` (-40), reason 40 in
  the upload-check frame (the principal, 2026-11-11).** It was `NP_HUB_ERR_INVALID_ARG`, reason 2,
  which the apps can only call a descriptor built wrongly. There is one status for every limit: the
  helmet does not say which value or which limit (`OI-FWHUB-35` (a)). The descriptor format is
  unchanged; the upload-check frame already carries any status as its reason byte. A driver that meets
  the same value at dispatch still answers `NP_HUB_ERR_INVALID_ARG`, as every driver refusal of a
  parameter does. **The apps:** the cause is named `outside_limit`, with the message
  `PROTOCOL_MENU_REFUSED_OUTSIDE_LIMIT` in all eleven locales, in the Kotlin `HelmetRefusalCause`
  (Compose: Android, desktop, the shared iOS host), the Swift `HelmetRefusalCause` and the Windows
  wrapper's list. **The shared core maps reason 40 to that name** (`helmetCause` in
  `common/npps-core/src/library.rs`; it answered `other` until the core's own change, the one after
  this, `NP-NPPS-REF-001` `REQ-NPPS-33`).
- **A refusal leaves nothing behind.** The check runs before any HAL call, enable request, published
  commanded current, cross-check bound, metering slot, SHDR write or driver state. A command that was
  already running is left exactly as it was. That differs from a write that fails part way
  (`REQ-VNSC-14`, `REQ-NASAL-15`, `REQ-FWHUB-75`), where the hardware state is in doubt and everything
  is stopped. Socket-addressed PBM is refused by the dispatcher for the whole command, before placement
  and power, so a refusal is not rolled back as a module fault that would stop sockets an earlier
  command lit.
- **What the runner does with a dispatch-time refusal** is what it does with any refused command
  (§5.3): the command is logged as commanded and refused (`np_log_command`, `OI-FMEA-09`), it never
  enters UHDR's delivered mask, `abort_reason` becomes `NP_ABORT_MOD_FAULT`, and the session
  continues without it. With the load-time check this is reachable only for a descriptor that changed
  after load, which nothing does.
- **The 25 % duty refusal is interim.** The cap is retired as policy (CLAUDE.md Rev 59: duty is the
  protocol's), but it is the only firmware bound in force until the pre-signing check of
  `NP-HW-HEXTILE-001` `OI-HEXTILE-31` is built. The refusal is removed with that item, not before.
- **Audio and cervical VNS are in the load-time check too.** Both drivers already refused at dispatch
  (`REQ-AUDIO-19`; `np_mod_cvns_build_config`, `REQ-NPPS-23` (c)). They now call the same predicate, so
  an audio level above 85 [dB](GLOSSARY.md#db) SPL, or a cervical VNS frequency outside 1–25 Hz, amplitude above 2 mA,
  pulse width outside 200–1000 µs (0 is the 250 µs default) or unknown side, refuses the protocol when
  it is sent. The ranges and the dispatch-time behaviour are unchanged.
- **The declared phase is the true one, and nothing clamps it (`REQ-FWHUB-78` (j); the principal,
  2026-11-11: "On phase clamp: remove it and add the compile time check").** Both processors used to
  clamp the phase declared to the safety MCU at `NP_CHARGE_MAX_PHASE_US` (2 s). A clamp shortens the
  declaration, so below 0.25 Hz the per-phase charge check ran on a phase shorter than the one the DAC
  drove. Two things changed. The hub refuses BES/tACS outside 0.5–40 Hz and clinical tACS below 0.5 Hz
  (the only two modalities that declare a half period; auricular and cervical VNS declare a pulse
  width). And the clamp is removed from both processors: `np_chan_decl_half_period_us()` returns the
  exact half period, at most 500,000,000 µs at 1 mHz, which fits the wire's 32-bit field; the safety
  MCU stores the phase as declared, and `np_charge_monitor.c` proves at compile time, from the types
  in use, that current × phase, the widest product it forms, fits 64 bits (4,294,967,295 × 4,294,967,295
  ≈ 1.8 × 10^19, below 2^64 ≈ 1.84 × 10^19 by about 2^33): the current is 32 bits since `OI-UINT16-01`, and the
  sine path applies its 2/π with no intermediate larger than that product (Rev 142: this read
  current × phase × 2000, 65,535 × 4,294,967,295 × 2,000 ≈ 5.6 × 10^17, the bound for a 16-bit current). `NP_CHARGE_MAX_PHASE_US` no longer exists. For 0 Hz, which has no half period
  and which the hub refuses first, the function returns the longest phase the field carries, so the
  MCU's verdict is the strictest. **The safety MCU half is a Class C change made on the principal's
  decision; its change control is not complete** (`OI-FWHUB-35` (d) lists what is owed).
- **The limits that restate a shared constant are checked against it.** `NP_BES_FREQ_MHZ_MIN`/`_MAX`,
  `STIM_MAX_AMP_BES_UA` and `STIM_MAX_AMP_TDCS_UA` are the values of
  `common/npps/constants.json` (`BES_TACS_MIN_HZ`, `BES_TACS_MAX_HZ`,
  `BES_TACS_MAX_MILLIAMPS`, `TDCS_MAX_MILLIAMPS`) in the wire's unit. (`NP_CLIN_TACS_FREQ_MHZ_MIN` is 1 mHz and restates no constant: the clinical tACS range was removed, `UC-082`.) The hub does not take the JSON
  at build time, so `scripts/check-hub-wire-format.ts` (check E) fails if they differ.
- **Two more reshapes, removed on the principal's answers of 2026-11-11 (`REQ-FWHUB-78` (k), (l)).**
  The goggles' driver masked off the upper four bits of `zone_mask_hi`; they are reserved, and a
  descriptor that sets one is refused (§8.6). The cervical VNS driver gave the library 120 s for every
  command, so a longer block was cut short; the block now runs for the length the protocol authored,
  and the hardcoded 60–120 s bounds are retired (§8.8).
- **Still open (`OI-FWHUB-35`):** what the twelve zone-mask bits mean per eye; the cervical driver
  ignores the descriptor's `ramp_s` and `baseline_req`; and whether the helmet should say which limit
  a refused protocol was outside.

### 8.1 PBM zone modules — `np_mod_pbm.c`

Base (660 nm + 808 nm, direct PWM) and smart (+1064 nm, on-module MCU over I²C) through one function
table; the registry entry's type discriminates. Delegates detection to `np_pbm_detect.c`, [smart-module](GLOSSARY.md#smart-module)
I²C driving to `np_pbm_drive.c`, dose metering to `np_pbm_dose.c`.

Per-slot state carries `ntc_peak_c` and `throttle_count`. The 42 °C [IEC 60601](GLOSSARY.md#iec-60601) limit and the 62 °C
junction throttle are enforced in hardware per zone (CLAUDE.md §4.2); this driver records that they
fired, it does not implement them.

**A duty above `NP_PBM_DUTY_MAX_REG` (`0x32`, 25 %) is refused, on the slot path and the socket path**
(`REQ-FWHUB-78` (e); it was clamped). On the socket path the dispatcher refuses the whole command
first (§3.4), and `np_mod_pbm_socket_drive()` refuses again before its pre-drive step, so no metering
slot is taken and no pre-drive refusal is counted. `np_pbm_drive_set_duty()` refuses the same write
and changes no register, and `np_pbm_session_start()` refuses a preset above the limit before any
hardware is touched. **Interim:** the refusal goes with `OI-HEXTILE-31` (§8).

**The slot entry points are reachable only through slots 0–4, which the parser rejects (§3.3).** Rev 2
adds `np_mod_pbm_socket_drive()` / `np_mod_pbm_socket_stop()`, the socket-indexed entry points the
dispatch registry calls (§3.4). They never touch the safety enable, and they keep their own per-socket
module type and smart-driver state, sized to the 128-socket domain.

### 8.2 EEG — `np_mod_eeg.c`

ADS1299, 8 channels, 500 Hz, 24-bit. **Fixed hardware: `detect()` always returns OK.** **A gain code
above 6 is refused with `NP_HUB_ERR_INVALID_ARG`** before any state or register changes, at dispatch
and at load (`REQ-FWHUB-78` (h)): `np_mod_eeg_params_t` defines codes 0–6 (1× to 24×), and a higher
code used to be masked into the register's 3-bit field, so code 8 was written and recorded as 1×. **So is a
notch value the wire does not name** (`REQ-FWHUB-120`, `OI-FWHUB-52` (3)): `np_hub_config.h` names four (none,
50 Hz, 60 Hz and `NP_EEG_NOTCH_MAINS`, the mains the helmet measures, the only one the compiler writes), and a value
above `NP_EEG_NOTCH_MAINS` used to be stored as authored. The driver still configures no filter from any of them
(`OI-FWHUB-52` (1), (2)). Waveform data
is DMA-driven. **The DMA ISR does not call the logger** (Rev 12, `OI-FWHUB-14` closed by decision,
D-33). It queues each completed buffer to a task, and that task calls `np_log_eeg_sample_block()`.
The function touches the adaptation ring, `s_uhdr_buf` and the backend staging, none of which is
safe from an interrupt. `REQ-FWHUB-43`: called from an ISR, it returns `NP_HUB_ERR_GENERIC` before
touching any of them. The ISR check is the hook set by `np_log_set_isr_check()`. On target that is
`xPortIsInsideInterrupt()` behind a `configASSERT`, so a violation halts at bring-up rather than
silently dropping a block. `np_log_backend_tests` pins the refusal. **Not built:** the queue and
the task that drains it. They wait on the DMA driver (`OI-EEG-03`), and no call site exists. The
queue must be deep enough to absorb the drain task waiting on a UHDR sync. **The task side is not
single-context either** (`OI-FWHUB-19`, closed in Rev 14): the drain task takes the logger lock
like every other caller (§6.7). This driver handles
configuration, impedance reads and band-power computation for adaptive feedback.
**A stop that is lost is reported and retried** (`REQ-FWEEG-01`, `OI-SIMFW-16`): the HAL's stop returns a status, the driver keeps its recording flag when the status is not OK, and the next stop or shutdown calls the HAL again.
**The converter is set to the rate every consumer assumes** (Rev 162, `REQ-FWEEG-02`): `CONFIG1` = 0x95, 500 samples per second at
the ADS1299's nominal 2.048 MHz clock (TI SBAS499C p. 46). The driver used to write 0x96, the reset value, which is 250, so every
frequency downstream would have read double: a 10 Hz rhythm as 20 Hz. No recording was affected, because the DMA driver is not built.
**The bias ([DRL](GLOSSARY.md#drl)) amplifier is off** in the `CONFIG3` value the driver writes; the right value depends on the board (`OI-FWHUB-73`).

Self-calibration at session start routes the ADS1299 internal reference to all channels for one
epoch; gain/offset coefficients are stored in the Config partition (SHDR class) per
`NP-FW-EMMC-001` Rev 2 §9.

The [Oz](GLOSSARY.md#oz) channel is meant to be the photoparoxysmal detector that halts the goggles (§8.6). **This module does no Oz analysis.** The detector is `np_ppx_detect.c` (`REQ-FWHUB-67`), fed by a sample task that is not built and not armed (`OI-FWHUB-29`, `OI-FWHUB-32`).

### 8.2a The demonstrator's EEG kit — `firmware/eeg_kit/`

> **Rev {NP-FW-HUB-001 to} ({date}) — new.** **This program has never run on a chip. Nobody wears the kit before the human safety
> review. The kit's resistors protect the wearer, not this program** (`hardware/design/demonstrator/safety.md`).

A bench kit, not a helmet: an ST NUCLEO-WBA55CG with an ADS1299 (U1) and an ADS1299-4 (U2), nine channels, on batteries. It
has no stimulation. It is a [Rust](GLOSSARY.md#rust) crate with a lock file of its own, in the folder that work package 8 of
`hardware/design/demonstrator/software/software-plan.md` names. It shares no code with `np_mod_eeg.c`, which is C for another
chip. It uses the app's own secure channel (`common/npps-channel`), and the two message formats that both ends need are there too:
`kit_message.rs` and `kit_record.rs`.

| Part | What it does | Tested on a computer |
|---|---|---|
| `ads1299.rs` | Set-up, read-back, sample numbers, faults (`REQ-FWEEG-03` to `-05`) | Yes, against two simulated converters |
| `contact.rs` | The contact check (`REQ-FWEEG-06`, `-09`) | Yes, against a simulated head |
| `link.rs`, `store.rs`, `queue.rs` | Pairing, sessions, sealing, the sealed record, waiting samples (`REQ-FWEEG-04`, `-07`, `-09`) | Yes, against the app's own channel code |
| `kit.rs` | The order of it all (`REQ-FWEEG-05`, `-08`, `-09`) | Yes |
| `wba55.rs`, `main.rs` | The chip's registers, behind the `Board` interface | **No.** They compile and link, and nothing else is known |
| `radio/radio.c` (C) | The Bluetooth service over ST's library, behind `include/np_kit_radio.h` (`REQ-FWEEG-10`) | Yes, against a pretend library (`tests/radio.rs`). What ST's own does is known from its manual only |
| `radio/port.c` (C) | The radio's clocks, interrupts and quiet moments, for ST's link layer | **No.** It compiles and links, and nothing else is known |

**The contact check starts by itself** when a session starts. The app can ask for it again (`NP-SIM-FW-001` §40). For each electrode the kit sends
which one carries the current, the current and the resistor, the raw samples, and then the figures, the voltage in its two parts. The app finds
the word (`OI-SIMFW-89`).

**What the kit refuses, to every app** (`REQ-FWEEG-09`). **None of it protects anybody: the resistors do.** The kit cannot see whether anyone wears the net.

| The kit | What a session does |
|---|---|
| Remembers a possible resistor short, or finds its record damaged | Only the bench's two checks. Its light shows a fault |
| Has no saved zeros | Only the bench's zero reading |
| Has zeros and a net | The contact check, then the electrodes. The test signal only after that check |
| Has no net plugged in | Only the test signal, named as that. Plugging a net in ends it |

- **The bench's zero reading** keeps the zeros and ends the session. It clears no possible short.
- **The bench's re-check** finds the word for all eleven places with the app's own code (`judge_reading`). It forgets the possible short only when all are good
  enough, and ends the session. The app clears its own mark on the same check, from the figures it saw itself (`NP-SW-001` `REQ-SW03-89` (i)).
- **When nothing may be shown,** the kit waits two seconds for a request that it may grant, with no current and no samples, then says why and stops.

**The radio library is not in this repository.** ST gives it only as compiled files under its licence SLA0044 (Rev 6): for ST's own
processors only, with no open-source terms put on it. The principal accepted it on 2026-12-28 for this kit and nothing else
(`OI-FWHUB-74`). A build with the radio (`--features st-radio`) takes the folder of a copy of STM32CubeWBA from `NP_STM32CUBEWBA`. It stops
when the copy is missing, changed or at another commit than `build.rs` names. No build job has a copy, so none proves that the radio side links.
Without the library the program has no radio, and its light shows a fault.

**The radio beside the converters.**

- *Interrupts:* the radio in the middle of an exchange goes first, then the converters' data-ready lines, then all other radio work.
- *The loop* reads the converters and does the library's background work in turn. A pass must stay under the 2 ms of a sample. Only a real board shows whether it does.
- *Flash:* a change of the flash stops the processor, so the kit first asks the link layer for time without radio work, as ST does. If none comes
  in half a second, the change is not made and the step that needed it is refused.
- *Sleep:* none. The kit's battery feeds the converters all the time in any case.

**Memory, from the linked program** (release, 2026-12-28): 187 KB of [flash](GLOSSARY.md#flash) of 1,000 KB, and 48.5 KB of fixed RAM of 128 KB. Of that RAM,
24.6 KB are waiting samples, 4 KB the heap and about 20 KB the radio. The deepest stack seen is 8.3 KB, at a session start, in an emulator without interrupts or radio.
ST's own example reserves 4 KB of stack for its library. **About 67 KB are left.** ST's smallest link-layer library is used; the next larger one adds 15 KB of flash
and 0.4 KB of RAM.

### 8.3 Stimulation — `np_mod_stim.c` (BES/tACS + tDCS)

One driver, two slots (§3.1), because both use the same stimulation DAC. Firmware-layer limits:
BES/tACS ≤ 1000 µA, tDCS ≤ 2000 µA, minimum 30 s ramp. **A command outside one is refused with
`NP_HUB_ERR_INVALID_ARG`, never clamped** (`REQ-FWHUB-78` (a), (b)): before Rev 58 a
5 mA BES command was driven as 1 mA, a 3 mA tDCS command was ramped to 2 mA, and a 10 s ramp ran as
30 s. The refusal comes before the DAC or ramp write, the enable request, the published commanded
current and the cross-check bound, so a running command, a tDCS ramp-down in progress included, is
left as it was. `np_mod_stim_tdcs_ramp_up_ms()` returns 0 for a command the driver will refuse, so the
start gate (§5.3) waits for no ramp. **BES/tACS frequency is refused outside 0.5–40 Hz**
(`REQ-FWHUB-78` (j); the driver had no frequency limit), by the same predicate and in the same place.

`REQ-FWHUB-20`: **these are secondary limits, and must always be stated as such.** The binding limit is
the safety MCU's hardware commanded-charge ceilings (150 mC/cm² per session for DC, 40 µC/cm² per phase for charge-balanced), which the app cannot override. A firmware
cap that is described as *the* limit invites someone to relax it.

#### 8.3.1 Commanded-versus-delivered cross-check — `np_stim_xcheck.c` *(Rev 9, `OI-FMEA-09`)*

**Why it exists.** The safety MCU's charge monitor integrates the **commanded** current the hub
publishes. That is a signature-independence choice (`NP-SW-001` SW01-M03), and it means the monitor
cannot see a driver delivering more than it was told to. That hazard is `NP-FMEA-001` FMEA-M03-02,
and this is its control.

**What it compares.** The driver calls `np_stim_xcheck_commanded()` beside every
`np_safety_spi_set_channel_current()`, with the same value, except at a tDCS stop, which calls `np_stim_xcheck_cut()`
(below). Since Rev 58 that value
is the authored one: a command above a limit is refused before either call (`REQ-FWHUB-78`), so the
number the DAC is given, the number the MCU integrates and the number this check holds delivery to
are one number, and a refused command changes none of them. *(Until then the three were the capped
value: a BES command authored at 5 mA was driven, published and held at 1 mA.)* At each telemetry snapshot the runner passes the record to `np_stim_xcheck_observe()`.
An **excess** is `|delivered| > bound + max(bound × TOL_PCT %, FLOOR_UA)`. A non-finite reading
counts as an excess, because it cannot show delivery is in bounds. **The finiteness test is `np_float_is_finite`, on the float's exponent bits read back through a `volatile`** (`firmware/common/include/np_float_class.h`), not `isfinite()`. The hub is built with `-ffast-math`, which folds `isfinite()` away, can fold a plain test on the bits as well (Apple clang does), and leaves the NaN outcome of the magnitude comparison to the compiler's choice of condition code. The `volatile` read cannot be folded. `np_stim_xcheck_nonfinite_tests` tests it under the device's flags (`OI-SIMFW-31`). `NP_STIM_XCHECK_CONSECUTIVE`
excesses in a row raise **one** SHDR flag for that channel for the session. An in-bound snapshot
resets the run.

**The bound through a ramp.** tDCS reaches a lower target by ramping, over `ramp_s`, and a pause ramps
it down to zero with the enable held (§5.5). While a ramp runs, the previous level stays the bound, so
a ramp-down is not flagged as over-delivery against the new target. The hold is anchored at the first
snapshot after the command, which can lengthen it by up to one telemetry interval and never shortens
it. BES/tACS steps, so it has no hold. An increase is the bound at once.

**The bound after a stop** *(Rev 150)*. A stop is not a ramp. It withdraws the enable
request, and the safety MCU takes the line away at its next heartbeat (§5.5). The driver tells this
check of the cut (`np_stim_xcheck_cut()`), not of the ramp to zero it asks the DC output for, which the
cut overtakes. The previous level stays the bound for `NP_STIM_XCHECK_CUT_HOLD_MS`, anchored like a
ramp's hold, and after that the bound is the commanded zero, so a channel still delivering is flagged
as a driver the cut did not stop. **The hold is derived, not chosen:** the withdrawn request goes out on
the next heartbeat, at most `NP_SAFETY_HEARTBEAT_MS` (200 ms) later, and the MCU drops the line within
`NP_SAFETY_CUTOFF_MS` (50 ms) of that beat. That is the bound CLAUDE.md §4.2 and `NP-DT-001` DI-SAFE-02
set for a watchdog expiry, and it holds for a withdrawn request because the MCU polls for a beat and
checks its watchdog in the same loop pass, and writes every enable line at that pass's end. It is
specified, not measured (`NP-FMEA-001` `OI-FMEA-01`). A stop during a pause's ramp-down ends that hold
at the cut if the cut comes sooner, and a cut never lengthens a hold. **What the read-back may show
once the line is off** (the output falling to zero, the sense path settling) has neither a derivation
nor a measurement, so no allowance is made for it: `OI-FMEA-09` (5). *(Until this revision a stop was
told to this check as a 30 s ramp to zero, so the previous level stayed the bound for 30 s with the
line already off.)*

**No hold crosses a session.** The runner's shutdown withdraws every enable request before it stops
any module, then waits `NP_RUNNER_SHUTDOWN_MS` (5 s). That is longer than a stop's hold, and longer
than the one telemetry interval by which a ramp's hold can outlast its ramp (`np_stim_xcheck.c`
asserts both). So no hold can be in force when a session starts, and session start
(`np_stim_xcheck_reset()`) clears every hold with the latch and the debounce run. It keeps the
commanded level, which is the driver's state, not the session's. *(It used to re-anchor a running hold
to the new session's clock for its full duration again, so a channel still delivering after a stop
went unflagged through the next session's first 30 s as well.)*

**Only the excess direction.** Under-delivery reduces dose. It is not the FMEA-M03-02 hazard, and
flagging it would spend the flag on electrode contact, which the impedance checks already cover.

**Coverage, stated narrowly.** Only BES/tACS and T1 tDCS have a delivered-current read
(`np_mod_stim_hal_read_current()`, `OI-STIM-06`, which for BES returns the peak magnitude, the same
quantity as `amplitude_ua`). Cervical VNS puts its **commanded** current in `current_ua`, so a check
there would compare a number with itself, and it is excluded by name. Auricular VNS reports no
current at all. T2 clinical stimulation waits for `NP-HW-TACSDRV-001` A16.2's sense path.

**What this does not settle.** `NP_STIM_XCHECK_TOL_PCT`, `_FLOOR_UA` and `_CONSECUTIVE` are
**unvalidated placeholders**, marked as such in `np_hub_config.h`, and they are not requirements
(`NP-CONV-001` §7.1). A derived threshold needs the sense path's measured accuracy and the charge
headroom the ceiling can spend before the flag fires. The flag is also **only a flag**: it does not
stop the channel. The spec calls for no more, and whether a divergence should also cut the channel
is a Safety decision. Both remain `OI-FMEA-09`.

### 8.4 VNS + HRV — `np_mod_vns.c`

Auricular clip on slot 8, detected by accessory-port impedance. Delegates HRV [biofeedback](GLOSSARY.md#biofeedback) to
`firmware/hrv_biofeedback/` (`np_hrv_session`), which runs as its own FreeRTOS thread; this driver is
the start/stop interface.

**Contact confirmation precedes the enable request**: impedance must fall in
`[VNS_CONTACT_MIN_OHM, VNS_CONTACT_MAX_OHM]` = [500 Ω, 5000 Ω] before `np_mod_vns_control()` requests
`NP_SAFETY_EN_VNS_HRV`. **A non-finite reading (NaN, infinity) is refused with the same status as an out-of-range one** (`OI-SIMFW-17`, `REQ-VNSC-07`). The driver tests finiteness with `np_float_is_finite`, which reads the float's exponent bits back through a `volatile`. The hub is built with `-ffast-math`, which may fold `isfinite()`, a NaN comparison or a plain test on the bits (`OI-SIMFW-31`). The safety MCU independently holds the enable if contacts are not confirmed
(CLAUDE.md §4.2) — the hub check exists to avoid asking, not to substitute for the MCU's refusal.

**An amplitude above `NP_VNS_MAX_CURRENT_UA` (40 mA, the stop-gap of `OI-VNSCLIP-09`; GitHub #554, #559) is refused with `NP_HUB_ERR_INVALID_ARG`, never clamped** (`REQ-FWHUB-78` (c)). It was driven, and published to the safety MCU, as 40 mA. The check is the first thing after the length check: before the impedance read, the EEG reference routing, the PPG, the HRV session and the stimulator, so it starts nothing and a session already running is left as it was. The 40 mA value is unchanged.

**A refused start leaves nothing running, and a lost stop is reported and retried (`OI-SIMFW-18`, `REQ-VNSC-14`).** If `np_mod_vns_hal_stim_set` fails, the driver stops the PPG, the A1/A2 EEG reference routing and the HRV session it started, tells the stimulator to stop (the failed write may have partly landed), requests no enable, and returns `NP_HUB_ERR_MOD_FAULT`; a session the command interrupted stops with it, because the stimulator state is unknown. A stimulator stop that fails returns `NP_HUB_ERR_MOD_FAULT` from the stop command (and from `np_mod_vns_shutdown`), but the safety enable is still withdrawn, the published current cleared and the rest stopped. The stop stays pending: the next stop and the next start command attempt it again, and a start is refused (nothing started) while it is lost. One attempt per call; there is no timer or count (`UC-129`). Class B only; `np_mod_vns_hal_stim_stop` already returned a status, so no HAL signature changed.

The HRV session uses `np_mod_vns_hal_now_ms()`, the same free-running millisecond clock the session
start/stop/tick timing uses — see the §5.3 note on clock domains.

**The HRV session record is committed to UHDR (Rev 19, `OI-HRV-03`).** The library's `end_cb` fires
from `np_hrv_session_stop()`, which `control(NULL)` reaches. It calls `np_log_hrv_session()` (§6.1,
`0x1B`). The runner's shutdown stops every module before `np_log_session_end()`, so the record is in
the session's file ahead of `SESSION_END`. **Nothing feeds the library PPG samples or ticks it**
(`NP-FW-HRV-001` `OI-HRV-07`): the banner's "separate FreeRTOS thread" does not exist. Until it does,
every record has zero statistics and `rr_sample_count = 0`.

### 8.5 Audio — `np_mod_audio.c`

Over-ear [planar magnetic](GLOSSARY.md#planar-magnetic-driver) (binaural beats, isochronic tones, pink/brown noise) and mastoid bone
conduction, both from the hub I²S codec via SAI.

**Not safety-MCU gated** — `NP_SAFETY_EN_AUDIO` is 0, deliberately, and `slot_to_safety_bit()`
returns 0 for it so no enable is requested. Audio delivers no current, no light and no field.

**Level.** The command's level is absolute: dB SPL at the ear × 2 (`level_half_db`), never a percentage. The driver refuses a level above `NP_AUDIO_MAX_LEVEL_HALF_DB` (85 dB SPL) before anything changes; the HAL owns each component's calibration (`NP-HW-AUDIO-001` `REQ-AUDIO-19`, `-20`).

EEG-adaptive mode retunes the binaural **beat** to the dominant EEG **frequency**, which the EEG layer posts via `np_mod_audio_set_eeg_dominant_freq()` (millihertz). No EEG band picks the beat: the former `np_mod_audio_set_eeg_band()` and its band→beat table (`k_band_beat_mhz`, delta/theta/alpha/beta/gamma to 2/6/10/20/40 Hz) are removed (the principal, 2026-11-20), because a band is a label for a range and never the choice. A frequency of 0, or one that would put carrier plus beat above the planar tone bound (`REQ-AUDIO-25`), is refused and the beat stays as it was. The EEG module's HAL reports a dominant **band** today, so nothing calls the new function until the EEG layer can report a dominant frequency (open item). **Only a running binaural command is retuned; any other mode is left as commanded** (`OI-SIMFW-19`, `REQ-AUDIO-18`). **`volume_pct` above 100 is refused with `NP_HUB_ERR_INVALID_ARG` before anything is commanded** (`REQ-AUDIO-17`); new host test `np_mod_audio_tests`.

### 8.6 Visual — `np_mod_visual.c`

108 [micro-LEDs](GLOSSARY.md#micro-led) per lens, 6 zones per eye.

**The zone mask is 12 bits, and its reserved bits are refused (`REQ-FWHUB-78` (l); the principal,
2026-11-11).** `zone_mask_lo` carries bits 0–7 and bits 0–3 of `zone_mask_hi` carry bits 8–11. Bits 4–7
of `zone_mask_hi` are reserved and must be zero: a descriptor that sets one is refused, at load
(`NP_HUB_ERR_OUTSIDE_LIMIT`) and at dispatch (`NP_HUB_ERR_INVALID_ARG`), before any other check. The
driver used to mask them off, so such a descriptor lit a different set of zones from the one it
named. The driver passes all twelve bits to `np_mod_visual_hal_led_set()` unchanged and gives them no
meaning of its own. **What the twelve bits mean per eye is not stated anywhere and is open**; per-eye
meaning: see the findings in `docs/human-input/oi-fwhub-35-zone-mask-and-cvns-duration.md`.
**How many drive channels the goggles have is not stated either** (`OI-FWHUB-35` (k)): no document names
the LED driver or how its outputs are wired to zones, lenses and wavelengths, so the goggles count no channel in
Map 3 (§6.11; `NP-FW-NVRAM-001` `OI-NVRAM-31`).

**How the light is made is a contract on the HAL (`REQ-FWHUB-105`; the principal, 2026-12-08, `OI-FWHUB-45`).** The zone check of `REQ-FWHUB-65` reads two numbers, `freq_hz` and the EMDR cadence, so any other way of making the light flicker would drive the zone unseen. A device HAL realises a duty as LED current, never as switching, so within a drive period and an EMDR flash the light is steady and the only modulation is the drive's own `freq_hz` and cadence, which the hub has judged (the principal, 2026-12-09, `OI-FWHUB-47`). Switching at any rate is ruled out, not only switching in the zone: the phantom array, flicker made visible by eye movements, was seen with full-depth PWM at every rate tested up to 11 kHz, with group-mean thresholds of 4 to 10 kHz, and observers who saw it reported more visual discomfort (Kang et al. 2023, *Scientific Reports* 13:11576, doi:10.1038/s41598-023-38477-z; Brown et al. 2019, *Lighting Research & Technology* 52(3):371–376, doi:10.1177/1477153519852391; Roberts and Wilkins 2013, *Lighting Research & Technology* 45(1):124–132, doi:10.1177/1477153512436367). Read in full, Brown et al. used the source most like a goggle LED, a 1 arc-minute LED at 10,000 cd/m² against a dark surround: individual observers saw the array up to 12.4 kHz, and the authors predict it visible up to about 18 kHz for a 58-degree saccade (Rev 137). The switching floor this replaces (1,250 Hz at Rev 126, 3,000 Hz at Rev 127, [IEEE 1789-2015](GLOSSARY.md#ieee-1789)'s lines) guarded the seizure hazard but not that one. `np_mod_visual_hal_emdr_set()` carries each flash's zone mask, wavelength and duty, and each lens flashes the zones of the mask that are its own; its cadence is one full left-right cycle per period, so the field sees two flashes a cycle (`UC-259`). The driver builds the whole commanded drive once (`np_mod_visual_drive_t`): `np_mod_visual_hal_mpe_check()` judges it before any LED call, and the LED and EMDR calls are given its fields and nothing else, so a drive the check refuses is never configured. Until this revision the check took no argument and ran before the drive existed, so it could not judge what it approved. No mode receives both calls: the combined photic and EMDR mode, whose light was never defined, is refused at load and at dispatch with every mode above 2 (`REQ-FWHUB-78` (m); the principal, 2026-12-08, `OI-FWHUB-46`). **Not settled:** the check's criterion, including the exposure time behind the [IEC 62471](GLOSSARY.md#iec-62471) figure (`OI-HLIM-11`); which zone bits are whose lens (`OI-FWHUB-35`). Every visual descriptor the compiler writes today asks for a duty of 50 %, both wavelengths and all twelve zones, because a visual block cannot author them (`NP-NPPS-REF-001` §4.1b).

**Four interlock layers are specified, three of them built, and an interim refusal stands in for the fourth**
(one more than CLAUDE.md §4.2's table names for this modality; the fourth, below, is **not built**, `OI-FWHUB-29`):

1. [IR proximity](GLOSSARY.md#ir-proximity-sensor) — eye-open detection before enable
2. [Hall sensor](GLOSSARY.md#hall-sensor) — goggle lift → instant LED cutoff, **GPIO interrupt, not polled** (Rev 18)
3. hardware current limit at the IEC 62471 [MPE](GLOSSARY.md#mpe) ceiling, enforced by the safety MCU
4. ADS1299 Oz photoparoxysmal detection → `np_mod_visual_ppx_halt()`, < 200 ms — **built, not armed (`OI-FWHUB-29`, `OI-FWHUB-32`)**: `np_ppx_detect.c` exists and `np_mod_visual_ppx_notify` is registered as its halt, but nothing feeds it (the EEG sample task and the channel roles are not defined) and its evidence level is NONE. **Interim (`REQ-FWHUB-65`, the principal, option A):** `np_mod_visual_control()` refuses photic driving (the photic and the combined modes) from `NP_VISUAL_PPX_RISK_MIN_HZ` to `NP_VISUAL_PPX_RISK_MAX_HZ`, 1 to 65 Hz inclusive (65 since 2026-12-07, `OI-FWHUB-40`; 60 from 2026-11-25, `OI-FWHUB-37`; 1 since 2026-11-29, `OI-FWHUB-38`), before any other check; nothing is driven and no enable is requested. There is no clinician unlock until the detector exists

Layer 2 being an interrupt rather than a poll is the requirement (`REQ-FWHUB-21`): at
`NP_DETECT_VISUAL_POLL_MS` = 200 ms, a polled Hall would allow up to a full poll period of emission
into a lifted goggle.

**Until Rev 18 layer 2 was a poll.** The only in-session cutoff was in `np_mod_visual_telemetry()`,
and no seam could deliver an interrupt. It is now built as follows:

- **The seam.** `np_mod_visual_hal_hall_irq_register(isr)` in `np_sw02_platform_hal.h`. The
  platform calls `isr` on every transition of `np_mod_visual_hal_goggle_seated()` from true to false,
  and on any fault that leaves the element unreadable. The predicate is positive-sense, and so is
  the edge: losing the sensor fires it. The not-seated edge is not debounced. The interrupt is
  kernel-aware, `np_mod_visual_hal_led_stop()` must be callable from it, and `NULL` disarms it. The
  seam says what the edge means, not which pin carries it. That is why it can be specified while
  `OI-BENCH-12` (where the element and its magnet are) is open.
- **The handler.** `hall_unseated_isr()` stops the LEDs, then clears `NP_SAFETY_EN_VISUAL` through
  `np_safety_spi_request_disable_from_isr()`. The task variant takes `taskENTER_CRITICAL`, which is
  illegal in an interrupt. The next heartbeat carries the cleared bit. The LEDs are dark before that.
  The ISR can only take emission away; there is no ISR-side enable.
- **Fail-closed arming (D-42).** `init()` registers the handler. If registration fails, the goggle
  is still detected and still reports telemetry, but `control()` refuses every emitting command.
- **The window.** `control()` clears a latch before its seated read and checks it after its enable
  request. An edge between the two would otherwise have its cut undone by the `led_set()` and
  `request_enable()` that follow it. Re-reading `goggle_seated()` would not close this window,
  because the goggle can be lifted and lowered again inside it.
- **Re-seating never resumes emission.** A new command is needed. The telemetry check stays as a
  backstop for a missed edge, and it clears the session's `active` flag after an edge.

`np_mod_visual_tests` pins all of this. Built against the Rev 17 driver, it fails 8 of 13 checks.

**Not established:** the edge's source. The seam is a trap, the element has no position, and no
edge-to-dark time exists (`OI-FWHUB-26`). Until those exist, `REQ-FWHUB-21` is met by SW-02 and by
nothing beneath it.

**IRLT ([NIR](GLOSSARY.md#nir) retinal walk) is gated at compile time**: `NP_IRLT_REGULATORY_CLEARED` is **0** and
must stay 0 until the `RISK-03` Q-13 regulatory opinion letter is received
(`NP-REG-PBM1064-001` Q-13, `NP-FW-EMMC-002` Rev 2 §F). `REQ-FWHUB-22`: a compile-time flag, not a
runtime setting — a runtime gate on an uncleared regulatory question is a gate someone can turn on.

**An IRLT command is refused while the flag is 0** (`REQ-FWHUB-22` (b), (c); the user, 2026-12-04).
The shared core refuses to compile a block that asks for IRLT (`NP-NPPS-REF-001` `REQ-NPPS-35`; the
principal, 2026-11-30), so no descriptor it signs sets `irlt_enable`. The hub is the second layer, for a
descriptor from any other source: `np_runner_load()` refuses a protocol holding any goggles command
whose `irlt_enable` is not zero, whole, with `NP_HUB_ERR_IRLT_NOT_CLEARED` (-50, reason 50 in the
upload-check frame), and `np_mod_visual_control()` refuses the same command at dispatch, before any
other goggles check; nothing is driven and no enable is requested. Both use `NP_VISUAL_IRLT_REFUSED`.
Until 2026-12-04 the flag was ignored and the command ran as the mode it also named.

### 8.7 Intranasal — `np_mod_intranasal.c`

Bilateral [Y-probe](GLOSSARY.md#y-probe), 660 nm + 808–830 nm per side. Authentication is an **optical/resistive pogo-pin
sleeve code — no [NFC](GLOSSARY.md#nfc), no RF, no [EMF](GLOSSARY.md#emf) at the scalp**, consistent with CLAUDE.md §1's wired-first
principle. Duty ceiling `INS_DUTY_MAX` = 25 %, the same ceiling as the cranial tiles. **A duty above
it is refused with `NP_HUB_ERR_INVALID_ARG`, never clamped** (`REQ-FWHUB-78` (d); duty 200 used to
reach the emitters as `0x32`), before either side is written or the enable requested. **Interim:** the
refusal goes with the 25 % cap when `OI-HEXTILE-31` is built (§8).

Detection requires **both** `auth_check()` and `pd_contact()`. This is the only authenticated
consumable path in the firmware (CLAUDE.md §2.3 — [hygiene sleeves](GLOSSARY.md#hygiene-sleeve)).

**A drive command that fails on either side leaves nothing emitting** (`OI-SIMFW-21`, `REQ-NASAL-15`): a bilateral command writes the left side and then the right, and a failed write stops both sides, clears the driver's active state and withdraws the enable request before reporting `NP_HUB_ERR_MOD_FAULT`. Authentication is still read once, at `init()`; when it must be read again is not specified (`OI-SIMFW-21` point 1, open).

### 8.8 Cervical VNS (T2) — `np_mod_cvns.c`

The only glue between the hub module framework and the standalone cervical VNS safety library
(`firmware/cervical_vns/`). It owns the three library contexts and translates a signed
`np_mod_cvns_params_t` into a validated `np_cvns_session_config_t`.

**A cervical block runs for the length the protocol authored (`REQ-FWHUB-78` (k); the principal,
2026-11-11: "move the limit to the protocol definition and the hardcode be retired with a risk-file
entry").** The driver used to give the library `NP_CVNS_SESSION_MAX_S` (120 s) for every command, so a
longer block was cut short without a word. The authored length is in the signed descriptor already:
the command header's `duration_ms`, or, when that is 0, the rest of the session (§5.3: such a command registers no auto-stop). It is not in
`np_mod_cvns_params_t`, and `control()` does not receive the header, so the runner tells the driver
with `np_mod_cvns_set_block_ms()` immediately before it dispatches the start, and the driver gives the
library that length in whole seconds, rounded up. **No wire field was added.** A start with no
length told is refused, never defaulted. The hardcoded bounds `NP_CVNS_SESSION_MIN_S` and `_MAX_S` are
retired (`NP-HW-CVNS-001` `REQ-CVNS-04`, session part; `NP-RISK-002` hazard 25-f, evaluation pending).
**Two structural checks remain (the principal, 2026-11-11: "keep the geometric cervical refusals as
structural checks. Error messages should be clear when either of these is violated").** They are not
limits; each is a block the library cannot represent:

| Check | Refused when | Load status | App cause and message |
|---|---|---|---|
| Too short | the block is no longer than the library's ramp-up plus ramp-down (`NP_CVNS_RAMP_UP_S` + `NP_CVNS_RAMP_DOWN_S`), so it has no time at the authored level; a block with no length is this case | `NP_HUB_ERR_CVNS_BLOCK_TOO_SHORT`, -41, reason 41 | `cervical_block_too_short`, `PROTOCOL_MENU_REFUSED_CERVICAL_BLOCK_TOO_SHORT` |
| Too long | the block is more whole seconds than the library's 16-bit seconds field carries (65,535 s) | `NP_HUB_ERR_CVNS_BLOCK_TOO_LONG`, -42, reason 42 | `cervical_block_too_long`, `PROTOCOL_MENU_REFUSED_CERVICAL_BLOCK_TOO_LONG` |

The driver makes the same two checks at dispatch (`NP_HUB_ERR_INVALID_ARG`). The messages name no
number: the apps' refusal messages take no parameter, so the ramp total is not stated in them. The
shared core maps reasons 41 and 42 to those names (`helmetCause`; done in the core's own change, `NP-NPPS-REF-001` `REQ-NPPS-33`). **The descriptor carries the block's length, not a separate maximum for it:** a
block cannot run longer than its authored length, so the two are the same number at the helmet.
Whether the language should state a maximum apart from the length is a question for the core
(`OI-FWHUB-35` (h)).

It bridges **two** safety channels and handles both:

- The unified heartbeat enable (`NP_SAFETY_EN_CVNS`) is requested **only once** the library has
  cleared its own pre-stimulation gate — impedance → cardiac baseline → MCU grant — and is actually
  delivering. It is dropped the instant the library faults, the session ends, or the runner stops the
  command.
- A cardiac cutoff surfaces two independent ways: the library's own PPG/Pan-Tompkins pipeline fires
  the fault callback, **and** `NP_SAFETY_STATUS_CARDIAC` arrives in the heartbeat reply and is
  consumed by the hub-global re-enable manager (§7a). The second path is not this driver's concern.

**Two configuration facts are safety-critical and cannot be waived by a descriptor** (`REQ-FWHUB-23`):
the PPG sample rate is pinned to `NP_CVNS_PPG_SAMPLE_RATE_HZ` and **compile-time asserted**, because
the Pan-Tompkins timing constants depend on it; and the **cardiac baseline is mandatory** — a
descriptor asking to skip it (`baseline_req == 0`) is ignored, and the driver never requests the
unified enable before the library reports an active stimulation stage.

Cross-validation (`OI-CVNS-HUB-11`): the heartbeat task hands the MCU's per-electrode impedance report
to this driver, which compares it against the hub's own measurement. Divergence beyond
`NP_CVNS_IMPEDANCE_CROSSVAL_KOHM` faults the library before delivery and is logged as a safety-MCU refusal, with nothing of its own
(`REQ-FWHUB-92`, §6.3; it wrote the flag `0xC7`, now retired, until the principal ruled the in-session impedance check
UHDR on 2026-11-23).

### 8.9 T2 and accessory stubs — `np_mod_t2_stubs.c`

*(This is the anchor `np_mod_t2_stubs.c` should cite; it currently cites a non-existent Rev 2 — see
the banner, finding 2.)*

Slots 11–16 (`QEEG`, `TMS`, `PBM_1170NM`, `CLIN_TACS`, `HD_TDCS`, `VIBROTACTILE`) are placeholder
implementations whose `detect()` returns `NP_HUB_ERR_NOT_PRESENT` and whose `control()` returns the
same. **Nothing decodes their parameter structs today.**

This matters for two live open items elsewhere and is why the stub state is worth specifying rather
than dismissing: `OI-TACS-02`'s 21-channel `np_mod_clin_tacs_params_t` and `OI-TCAP-01/02`'s
mutually-unsatisfiable current/density/charge constants are both *latent* precisely because these are
stubs. `REQ-FWHUB-24`: **any change from stub to real driver re-opens those items before it ships**,
not after.

**When one of these drivers is built it refuses; it does not clamp (`REQ-FWHUB-78` (i)).** The limits
their parameter structs name (1170 nm intensity ≤ 1000 mW/cm² and duty, clinical tACS amplitude
≤ 4 mA, HD-tDCS current ≤ 2 mA and ramp ≥ 30 s, TMS, the [qEEG](GLOSSARY.md#qeeg) gain code) were described in
`np_hub_types.h` as "firmware cap" and "firmware minimum enforced", which reads as a clamp. No code
clamps them, because no code reads them. The comments now say what the driver must do: refuse a
value outside its limit with `NP_HUB_ERR_INVALID_ARG`, before anything is driven, and join
`np_cmd_limits_check()` so the same refusal is made at load. The two T2 checks that exist today are
at load only: the clinical tACS frequency floor (§8) and the 21-channel cap's notch (`REQ-FWHUB-120` (c)). A stub
detects nothing, so the registry never hands it a command to refuse at dispatch.

---

## 9. IEC 62304 classification

**SW-02 Class B.** The hub control program cannot by itself cause an unacceptable risk, because it
cannot enable stimulation.

The argument, in the four steps that carry it:

1. **No electrical path.** Every stimulation enable line is a GPIO physically owned by the STM32G071
   safety MCU (CLAUDE.md §4.2, `NP-HW-HUB-001` Rev 4 §7.2). The hub's only influence is the
   *requested* mask in a 66-byte SPI frame. A hub that requests everything gets what the MCU grants.
2. **No stored value widens a grant.** Nothing the hub persists — calibration, the module map, the
   log — is read by the safety MCU. Its limits are resident constants (both charge-density ceilings, HR-change
   cutoff, lockout duration) and the hub supplies *inputs* to them (electrode **area**, §5.4), never
   the limits themselves.
3. **Every failure path fails closed.** The watchdog cuts on heartbeat loss in < 50 ms; §2.4 forbids
   a fault path that keeps beating; unknown target kinds drop; retired slots reject; missing geometry
   gates the channel off; the cVNS re-enable machine exits its single asserting state on every
   anomaly.
4. **The Class C claims are made on the Class C side.** Signature verification is performed by the
   MCU (§7.3) as well as by the hub; the cardiac lockout is denied by the MCU independently of §7a.

**Residual, and it is the honest one.** The hub commands the 18 per-cluster PBM gates
(`HUB-REQ-C05`, `NP-HW-HUB-001` Rev 4 §7.2.2) — they are Class B and are commanded by *this*
processor, not by the safety MCU and not by the cluster controller. The accepted consequence is
all-or-nothing cranial PBM: the MCU's `NP_SAFETY_EN_PBM_CRANIAL` is one bit for the whole lattice. The
corresponding per-tile *drive magnitude* question is `OI-NVRAM-10` — whether a Class C bound on
per-tile emitter drive current exists independently of the module map's ranges — and if it does not,
a wrong range is bounded only by the 62 °C thermal cutoff, **a thermal limit standing in for an
optical one.** This classification must be re-derived before any tile variant with differing ranges
ships. It is carried, not closed, by this document.

**Test evidence.** `firmware/hub_control/tests/` — 4,412 lines of host tests across eight files covering the module map,
cVNS module, protocol parser, cVNS re-enable machine, stim module, PBM calibration bridge, transport
and log backend. `wc -l firmware/hub_control/tests/*.c` is the source of truth for that figure, not
this line.

---

## 10. Requirements

### 10.1 Binding requirements, all met by the code as of 2026-09-23 (Rev 2 adds 31–35)

| ID | Requirement | Where |
|---|---|---|
| `REQ-FWHUB-01` | Bring-up order per §2.1 — every **binding** constraint, including `np_log_init()` before `np_mod_reg_scan()` and (Rev 20) the factory-reset boot check before anything opens UHDR/SHDR or reads Config | `np_hub_control_main.c`; gated by `scripts/check-hub-bringup-order.ts` |
| `REQ-FWHUB-02` | Heartbeat task holds highest priority and never blocks beyond one heartbeat period | §2.2 |
| `REQ-FWHUB-03` | Module detection does not probe while a session is running | §2.2; **(Rev 12)** by exclusion, the session lease (`np_session_lease.c`); `np_session_lease_tests` |
| `REQ-FWHUB-04` | One reassembler, one framing, both transports | `np_transport.c` |
| `REQ-FWHUB-05` | `np_transport_feed()` is called from task context, never a raw ISR | `np_transport.h` |
| `REQ-FWHUB-06` | No hub fault path keeps the heartbeat alive | `np_hub_freertos_hooks.c`, `np_platform_trap.h` |
| `REQ-FWHUB-07` | Slot numbers and enable-bit positions are append-only; never reused or compacted | §3.1 |
| `REQ-FWHUB-08` | `hubCompiler.ts` emits exactly §4; on disagreement the compiler is wrong | `hubCompiler.ts` |
| `REQ-FWHUB-09` | A failed parse leaves the descriptor undefined; no partial population | `np_protocol.c` |
| `REQ-FWHUB-10` | From the first shipped descriptor, a parameter-struct length change bumps `NP_HUB_PROTO_VERSION` (1 until then) | §4.5 |
| `REQ-FWHUB-11` | `session_status` is built only by `np_safety_session_status_bits()`, then `np_safety_session_status_with_seq()` (Rev 11) | `np_safety_spi.h` |
| `REQ-FWHUB-12` | `abort_reason` is authoritative on the runner context, not the record | `np_session_runner.c` |
| `REQ-FWHUB-13` | A field on neither classification list is UHDR | §6.2 |
| `REQ-FWHUB-14` | No SHDR suppression is conditional on the event being suppressed | §6.3 |
| `REQ-FWHUB-15` | Adaptation trigger enum values are frozen once written to UHDR; additive only | §6.4 |
| `REQ-FWHUB-16` | The log backend never touches key material | §6.5 |
| `REQ-FWHUB-17` | The heartbeat transmits the requested mask, never the granted echo | §7.2 |
| `REQ-FWHUB-18` | Session-signature ordering per §7.3; no non-zero enable before `SIG_PENDING` clears; the signature frame names the paired app's key that signed (Rev 161, `OI-FWHUB-49`: the MCU verifies only with a key in its own list) | `np_safety_spi.c`, `np_session_runner.c` (`session_sig_handshake`, Rev 129) |
| `REQ-FWHUB-19` | `np_cvns_reenable_bit_active()` is the only source of the re-enable bit | §7a |
| `REQ-FWHUB-20` | Firmware stimulation caps are secondary to the MCU charge-density limit and are stated as such | §8.3 |
| `REQ-FWHUB-21` | Goggle Hall cutoff is interrupt-driven, not polled. **(Rev 18)** Listed here as met until Rev 18, when no interrupt existed. *Fails without it:* up to one `NP_DETECT_VISUAL_POLL_MS` (200 ms) of emission into a lifted goggle. *Traceable to:* `RISK-FWHUB-09`; CLAUDE.md §4.2 (visual interlock layers) | §8.6; `np_mod_visual_tests`. The edge source beneath the seam is `OI-FWHUB-26` |
| `REQ-FWHUB-22` | (a) IRLT is compile-time gated at `NP_IRLT_REGULATORY_CLEARED` = 0. (b) *(Rev 117, the user, 2026-12-04)* While it is 0, `np_runner_load()` refuses a protocol holding any goggles command whose `irlt_enable` is not zero, whole, with `NP_HUB_ERR_IRLT_NOT_CLEARED` (-50, reason 50 in the upload-check frame), and leaves nothing behind (no lease, no descriptor, no event). (c) The goggles refuse the same command at dispatch with the same status, before any other goggles check: no LED is driven and no visual enable is requested. *Fails without (b), (c):* the flag was ignored and the command ran as the mode it also named, so a descriptor that asked for IRLT drove a stimulus nobody authored, with no word to anyone. The shared core refuses to compile such a block (`NP-NPPS-REF-001` `REQ-NPPS-35` (a)), so this is the layer for a descriptor that did not come from it. *Traced to:* `DI-SAFE-11` (IRLT emits nothing until the `RISK-03` Q-13 opinion); `NP-FW-EMMC-002` §F.1; `SWR-UP-02` (an upload report that says what the person can do next); `REQ-FWHUB-66` (the load-time precedent). *Tested in:* `np_mod_visual_tests` (a, c), `np_protocol_tests` and `np_runner_load_tests` (b); `np_sim_visual_tests` is evidence only | §8.6 |
| `REQ-FWHUB-23` | cVNS PPG rate is compile-time asserted; cardiac baseline is not descriptor-waivable | §8.8 |
| `REQ-FWHUB-24` | Promoting a T2 stub to a real driver re-opens `OI-TACS-02` and `OI-TCAP-01/02` first | §8.9 |
| `REQ-FWHUB-28` | **(Rev 7)** The wire format has a mechanical agreement check against `hubCompiler.ts`, falsified in both directions per `NP-CONV-001` §8. *Fails without it:* the two implementations agree only by inspection, and a length or offset drift surfaces on a device as `INVALID_ARG` | §4.6; `scripts/check-hub-wire-format.ts` (15 perturbation fixtures) |
| `REQ-FWHUB-29` | Every SHDR record a boot emits is durably buffered and carries the true device session count | §2.1; gated |
| `REQ-FWHUB-30` | The file banner's declared task count equals the number of `xTaskCreate()` calls | §2.2; gated — counted, not read |
| `REQ-FWHUB-31` | A socket-addressed command is dispatched only through the socket registry and a slot-addressed one only through the slot registry; neither falls back to the other | §3.4, `np_session_runner.c` `dispatch_command()`; `np_socket_dispatch_tests` |
| `REQ-FWHUB-32` | A socket-addressed drive command drives every named socket or none — placement, power and driver faults all leave no socket of that command driven | §3.4; `np_socket_dispatch_tests` (placement, rollback) |
| `REQ-FWHUB-33` | Only `NP_MOD_PBM_BASE` / `NP_MOD_PBM_SMART` are socket-addressable | §3.4 gate 1; `np_socket_dispatch_tests` |
| `REQ-FWHUB-34` | A socket stop is always admitted; `NP_SAFETY_EN_PBM_CRANIAL` is requested only after a command's sockets are all configured and released only when none is active — or at once, with every socket stopped, when a stop fails | §3.4; `np_socket_dispatch_tests` |
| `REQ-FWHUB-35` | No socket drive command is admitted without `np_pbm_power_admit()`, and the definition that ships refuses every load until the `OI-HEXTILE-09` governor exists | §5.6; `np_socket_dispatch_tests` links the production definition and asserts it |
| `REQ-FWHUB-36` | **(Rev 3)** A session containing a BES/tACS command arms `NP_SESSION_STATUS_GEOM_REQ_BES`, so the safety MCU grants BES/tACS only after an area for that channel has been applied. *Fails without it:* BES/tACS is enforced against the 25 cm² fallback on trust — 24× permissive on a T1-B lattice electrode (`NP-FW-MMSOCK-001` §3.6.1). *Traced to:* DI-SAFE-01a; `OI-MMSOCK-02` | §5.4, §7.4; `np_chan_decl_tests`, `np_charge_monitor_tests`, `np_safety_spi_proto_tests` |
| `REQ-FWHUB-37` | **(Rev 3)** Every electrode area the runner computes is sent to the safety MCU. *Fails without it:* the MCU enforces its 25 cm² fallback in place of the fixed VNS / cervical-VNS / BES areas — 50× looser than designed on the auricular clip. *Traced to:* DI-SAFE-01a; `OI-CHARGE-07` | §5.4; `np_chan_decl_tests` (falsified against the old send rule) |
| `REQ-FWHUB-38` | **(Rev 8)** While no session is in flight, every accessory slot (7–18) is re-probed, and a slot is re-initialised only when its presence or type changes. *Fails without it:* an accessory attached after boot is never usable (CLAUDE.md §1's [field-upgradeable](GLOSSARY.md#field-upgradeable) modules; `OI-FWHUB-16`). Re-initialising unchanged slots instead writes an SHDR auth record twice a second per attached intranasal or cervical VNS unit (§5 SHDR, `NP-FW-EMMC-002` §G wear) | §3.2; `np_module_registry_tests` |
| `REQ-FWHUB-39` | **(Rev 9)** Every dispatched command is written to UHDR as a commanded-dose record (§6.1 `0x19`), refused commands marked refused. *Fails without it:* the device log cannot reconstruct what was commanded, so FMEA-M03-02's cross-check has no record to be audited against (`OI-FMEA-09` (a)) | `np_session_runner.c`, `np_log_command()`; `np_log_backend_tests` (layout, UHDR-only) |
| `REQ-FWHUB-40` | **(Rev 9)** Session start makes an SHDR `SESSION_OPEN` marker and the UHDR start record durable before any command is dispatched. *Fails without it:* an unclean session end cannot be told from a clean one in a truncated log, and a reader infers state from an absence (CLAUDE.md §5.1; `OI-FMEA-09` (c)) | `np_log_session_start()`; `np_log_backend_tests` (synced before return, OPEN/END pairing) |
| `REQ-FWHUB-41` | **(Rev 9)** Delivered BES/tACS or tDCS current exceeding commanded raises an SHDR divergence flag: once per channel per session, a flag with no magnitude or timestamp, and not raised by a ramp-down the driver is still running. **(Rev 150) A stop is not a ramp-down:** once the safety MCU has taken the line away (`NP_STIM_XCHECK_CUT_HOLD_MS` after the stop, derived from the heartbeat period and the specified cutoff), the bound is the commanded zero, and no hold carries from one session into the next. **A non-finite delivered reading (NaN, infinity: an absent or failed DAC) counts as an excess, whatever the compiler does with the magnitude comparison** (`OI-SIMFW-31`). *Fails without it:* FMEA-M03-02's residual score rests on a control that does not exist (`NP-FMEA-001` §3.3), and a driver still on after a stop goes unflagged for as long as a hold outlasts the cut. The thresholds are placeholders and are not part of this requirement (§8.3.1) | `np_stim_xcheck.c`; `np_stim_xcheck_tests`, `np_stim_xcheck_nonfinite_tests`, `np_mod_stim_tests` |
| `REQ-FWHUB-42` | **(Rev 11)** Consecutive heartbeats never carry the same `session_status` sequence counter (bits 5–7): it advances on every frame built, including one whose transfer failed. *Fails without it:* the safety MCU's sequence gate (`NP-FMEA-001` FMEA-M02-03) rejects the repeat as a stuck buffer, so a retried frame stops resetting the watchdog and a live hub trips a 1.5 s all-channel cutoff. *Traceable to:* `NP-FMEA-001` FMEA-M02-03, OI-FMEA-12 (a); verified by `np_cvns_reenable_tests` (*seq:* checks) and by the counter increment in `np_safety_spi_heartbeat()` preceding the transfer | `np_safety_spi.c` |
| `REQ-FWHUB-43` | **(Rev 12)** `np_log_eeg_sample_block()` called from an ISR is refused before it touches the adaptation ring, `s_uhdr_buf` or the backend staging. *Fails without it:* a block landing during a task's `uhdr_write()` corrupts the UHDR record under construction, and the session file is no longer parseable past it (§6.5). Traceable to §6.5's ordering argument, which holds only for callers that cannot interrupt one another | §8.2; `np_log_backend_tests` |
| `REQ-FWHUB-44` | **(Rev 14)** Every session-logger and adaptation-ring entry point that touches logger state holds the logger lock for its whole body, and every eMMC append and sync runs under it. *Fails without it:* `task_hub_control` preempts `task_telemetry` mid-drain and writes `s_uhdr_buf` / `s_uhdr_pos` under it, tearing a UHDR record or losing buffered bytes, and the session file is not parseable past the tear (§6.5's ordering argument holds only for callers that cannot interleave). Traceable to §6.5 and to `OI-FWHUB-19`'s four-task census (§6.7) | §6.7; `np_log_backend_tests` |
| `REQ-FWHUB-45` | **(Rev 14)** `np_log_shdr_fault()` never takes the logger lock. It queues the record under a critical section and returns. The next lock holder writes it, before the `SESSION_END` of the session it was logged in. *Fails without it:* the heartbeat waits behind an eMMC sync, and a wait past `NP_SAFETY_WATCHDOG_MS` makes the safety MCU cut every channel (`REQ-FWHUB-02`). A fault written after `SESSION_END` would read as belonging to no session (`REQ-FWHUB-40`) | §6.7; `np_log_backend_tests` |
| `REQ-FWHUB-46` | **(Rev 15)** A lattice socket is lit only after its NTC reads below `NP_PBM_THERMAL_CUTOFF_C` and it holds a metering slot. An unreadable NTC refuses the drive. *Fails without it:* a tile already at cutoff is re-lit, which the slot path's pre-drive check prevented and the socket path lacked (`OI-FWHUB-10`). And a socket lit without metering has no per-wavelength dose limit (`NP-FW-PBM1064-001` §6.5). *Traceable to:* §8.1's slot-path check; `NP-FW-PBM1064-001` §6.5 | §6.8; `np_mod_pbm_chlatch_tests` |
| `REQ-FWHUB-47` | **(Rev 15)** Every driven lattice socket is metered each `NP_PBM_DOSE_TICK_MS`. A wavelength that reaches its dose limit is latched off, and an NTC at or over `NP_PBM_THERMAL_FAULT_C`, or unreadable, latches every channel. *Fails without it:* `NP-FW-PBM1064-001` §6.5's per-wavelength dose limits and the run-time thermal throttle are not enforced anywhere on the lattice. *Traceable to:* `NP-FW-PBM1064-001` §6.5; `NP-HW-HUB-001` §9.3 (the 10 Hz dose tick) | §6.8; `np_pbm_socket_telem_tests` |
| `REQ-FWHUB-48` | **(Rev 15)** No SHDR record written from session data carries a lattice socket. Per-socket SHDR comes only from the idle pass over every occupied socket, and the PBM session-count record is written at every session end. *Fails without it:* SHDR reconstructs the treatment montage and, from it, the indication (CLAUDE.md §5.1 rule 2; fleet schema DOSE-01; principal rulings F1, F8, F11, F13b of 2026-09-27) | §6.8; `np_pbm_socket_telem_tests` (the pass is byte-identical before and after a session), `np_mod_pbm_chlatch_tests` |
| `REQ-FWHUB-49` | **(Rev 16; Rev 17: docked only)** A maintenance test that emits runs only as a signed maintenance session with the helmet in a dock the hub detects from hardware, never on a head; until that path exists it is refused. No maintenance test runs while a session holds the lease, and away from the dock a maintenance test records a verdict, never a raw reading. *Fails without it:* an app request lights a tile outside every session interlock, contrary to CLAUDE.md §4.2's "no app-side path may bypass" the safety MCU; off the dock an invisible 808 nm source faces whoever holds the helmet (`NP-FW-BENCH-001` §7.1 rows 4–5); and a reading taken from a person would be SHDR under D-41, whose premise is that none is. *Traceable to:* CLAUDE.md §4.2, §5.1; IEC 62471; `NP-FW-BENCH-001` §7.1, D-9; principal decisions 2026-09-27 | §6.9; `np_pbm_socket_telem_tests` |
| `REQ-FWHUB-50` | **(Rev 23)** The safety SPI frame layouts (sizes, field offsets, magic values, checksums, the command and fault-slot constants, the `session_status` bit assignments and the enable-word layout) are one contract with the safety MCU. Frame lengths are distinct so a frame classifies by length, and no `session_status` bit overlaps another. *Fails without it:* the two MCUs misparse each other's frames, or a bit is read as the wrong control. *Traced to:* `CLAUDE.md` §4.2; `NP-SW-001` §7.1; `REQ-FWHUB-11`, `REQ-FWHUB-42`. | *(in the text)* |
| `REQ-FWHUB-51` | **(Rev 23)** The Config store refuses a second handle on an open file and a file kept under a different policy, verifies the content of every read (presence is not durability), bounds create and delete churn, repairs a replicated record from its twin, orders its writes to survive power loss, and keeps the session count and the reset marker durable. ~~A Map 3 journal written under version *n* loses no record when read under *n+1*.~~ *(Retired Rev 91, `NP-FW-NVRAM-001` `OI-NVRAM-21`: the journal was never written and is removed with the store's journal [API](GLOSSARY.md#api); Map 3's version rule is `REQ-FWHUB-93` (h).)* *Fails without it:* a stale or torn read returns success, or a session record is lost across an update. *Traced to:* `NP-SOUP-LFS-001` §11, §13; `NP-FW-NVRAM-001` §7.2; `REQ-LFS-01`, `REQ-LFS-02`. | *(in the text)* |
| `REQ-FWHUB-52` | **(Rev 23)** The littlefs in force is the one recorded: the vendored files match their recorded SHA-256, the build configuration equals the SOUP record, the instance parameters are pinned, the log instances hold the L1/L2 contract, and a configuration with any one parameter perturbed is rejected. *Fails without it:* the anomaly analysis in the SOUP record describes a library that is not the one that ships. *Traced to:* `NP-SOUP-LFS-001` §6.2, §13.1; `NP-FW-EMMC-001`. | *(in the text)* |
| `REQ-FWHUB-53` | **(Rev 23)** A log append is power-safe, a blob replace is atomic, ~~and a torn journal write costs at most one record,~~ each shown with a fault injector that is itself shown to fire. *(The journal clause is retired Rev 91, `NP-FW-NVRAM-001` `OI-NVRAM-21`: no Config file is tail-additive, and `NP-SOUP-LFS-001` retires claim `L-4`.)* *Fails without it:* a power loss mid-write corrupts the record being written or the ones before it. *Traced to:* `NP-SOUP-LFS-001` §11; `REQ-LFS-01`. | *(in the text)* |
| `REQ-FWHUB-54` | **(Rev 23)** The consumable counters read zero on a new device, count by the stated increment rule, survive a reboot, reset on a replacement, saturate rather than wrap, retry a failed write without overwriting a newer count, and notify only on change. An unreadable store reads as unknown, never as zero. *Fails without it:* a replacement prompt fires, or is withheld, on a count the device did not measure. *Traced to:* `CLAUDE.md` §2.3, §5.2; `docs/reference/commercial-model.md` §2.3. | *(in the text)* |
| `REQ-FWHUB-55` | **(Rev 23)** The cervical fault summary keeps the newest four faults per user, oldest first, builds the `CVNS_FAULT_STATUS` frame byte for byte as the apps parse it, persists across power loss, starts empty on a corrupt blob, retries a failed save, notifies only on change, and never writes UHDR before the record is persisted. *Fails without it:* a user is not told of a cardiac cutoff that happened while no phone was connected, or is told of another user's. *Traced to:* `NP-SW-FAULTMSG-001` §9.6; `DI-SAFE-09`; `CLAUDE.md` §6.0. | *(in the text)* |
| `REQ-FWHUB-56` | **(Rev 23)** The GATT server's UUIDs, attribute table and access rules are the published contract. The warranty token is provisioned once on first read, is never regenerated over an unreadable token, and leaves nothing behind when provisioning fails. The device serial, the active-user write and the fault-status read and notify agree. *Fails without it:* the apps read a different table from the one the hub serves, or a warranty token changes under the warranty owner. *Traced to:* `NP-SW-FAULTMSG-001` §9.3; `CLAUDE.md` §5.1, §6.0. | *(in the text)* |
| `REQ-FWHUB-57` | **(Rev 23)** A module is inventoried on first sight and not again while its UID stays. Every failure (a bad [CRC](GLOSSARY.md#crc), a read fault, a swap between the header read and the block read, a count mismatch, an unknown type, a malformed header) leaves the socket empty, including one that held a module. The module map resolves addresses, zones and groups from that inventory, fails closed on an invalid group kind or an overflow, and ties a calibration to the module's UID, so it follows the module and is cleared when the occupant changes. *Fails without it:* a command reaches a module that is not the one inventoried, or a calibration is applied to another module. *Traced to:* `NP-HEX-ZM-001` §4.1; `REQ-FWHUB-31`; `REQ-LFS-02`. | *(in the text)* |
| `REQ-FWHUB-58` | **(Rev 23)** The log backend writes UHDR and SHDR as independent streams, one UHDR file per session named by the session's random ID (`REQ-FWHUB-121`; by the session count before Rev 152), created exclusively and capped per file. A write failure latches a fault and stops further records, a full partition returns `NP_HUB_ERR_LOG_FULL`, and an EEG block lands in time order after the UHDR records logged before it. *Fails without it:* a session's records mix with another's, or a torn write is followed by records that look valid. *Traced to:* `CLAUDE.md` §4.1, §5; `NP-FW-EMMC-001` §12; `REQ-FWHUB-44`. | *(in the text)* |
| `REQ-FWHUB-59` | **(Rev 23)** A module driver drops its enable request on stop, on the terminal stage and on a fault, and logs a fault with its kind. A command to a module that is not initialised or a slot the driver does not own is refused. A latched channel is released only by an explicit clear. *Fails without it:* a stopped or faulted module keeps requesting its enable. *Traced to:* `CLAUDE.md` §4.2; `REQ-FWHUB-17`; `REQ-FWHUB-47`. | *(in the text)* |
| `REQ-FWHUB-60` | **(Rev 24)** The hub refuses a protocol descriptor whose `session_duration_ms` is 0, and accepts any finite non-zero value, however long. *Fails without it:* a descriptor with no length runs with no limit, because the runner reads 0 as unlimited. *Traced to:* `SWR-SS-01` (`NP-SW-001`); `REQ-NPPS-22`. | *(in the text)* |
| `REQ-FWHUB-61` | **(Rev 25)** The hub reads the hardware version stamp from the descriptor header into the session descriptor, and refuses, as a malformed descriptor (`NP_HUB_ERR_INVALID_ARG`), one whose stamp is 0 or above 15 or whose three reserved bytes are not zero. *Fails without it:* a stamp that no helmet can have is carried to the load step as if it were a layout, and a reserved byte that is not zero cannot later be given a meaning without the older hubs having ignored it. *Traced to:* `SWR-HV-08` (`NP-SW-001`); the range is the nibble of `REQ-UPG-02`. The reserved-byte rule is the writer's inference (`OI-UI-KMP-10`). | *(in the text)* |
| `REQ-FWHUB-62` | **(Rev 26)** The hub's load step refuses a protocol whose hardware version stamp is not the helmet's, with `NP_HUB_ERR_HW_VERSION_MISMATCH`, and refuses every protocol with `NP_HUB_ERR_HW_VERSION_UNVERIFIED` until the safety MCU's first valid report has arrived. The helmet's version is the safety MCU's, never the app's and never a flag in the protocol. A refusal clears the descriptor and releases the lease. *Fails without it:* a protocol authored for one layout runs on another, where a socket address names a different place, and a helmet that has not yet heard from the safety MCU states a layout it may not have (the `SWR-HV-07` default). *Traced to:* `SWR-HV-08`, `SWR-HV-06` (`NP-SW-001`); `CLAUDE.md` §4.2 (the app is not the safety boundary). *Tested by:* `np_protocol_tests` (the admit function), `np_runner_load_tests` (the load step). The two status values and the rule before the first report are the principal's decision, 2026-10-29. | *(in the text)* |
| `REQ-FWHUB-63` | **(Rev 29)** When a session ends, however it ends, the runner withdraws every stimulation enable at the safety MCU first (`np_safety_spi_disable_all()`), and only then tells each module and each lattice socket to stop; it then waits `NP_RUNNER_SHUTDOWN_MS`, with no line left enabled to ramp down (§5.5), closes the session records, and releases the lease after the final state is set. *Fails without it:* a module that is slow to stop, or that faults while stopping, keeps its output enabled for the length of its own stop, because the software stop is not the safety boundary. *Traced to:* `CLAUDE.md` §4.2 (the safety MCU owns every enable line); `REQ-FWHUB-03` (the lease). | *(in the text)* |
| `REQ-FWHUB-64` | **(Rev 31) PARTLY MET at Rev 31 — see `OI-FWHUB-27`.** Met: the layout is bound per hardware version at bring-up; a helmet whose version has none is refused with `NP_HUB_ERR_NO_LAYOUT`; a protocol that names an address the helmet lacks is refused at load with `NP_HUB_ERR_BAD_ADDRESS` (reason 31; it was `NP_HUB_ERR_INVALID_ARG`), and the PBM library refuses one before counting it; and no count fixed at build time limits it, because capacity is the 7-bit address domain (Rev 31). Not met: power and heat limits determined at runtime (the governor that ships refuses every load, `OI-HEXTILE-09`, and heat has no runtime input for a whole-vault load). The number of modules the hub drives at once is bounded only by (a) the sockets the helmet version has, **each of which a protocol must address validly**, where **the count and the set of addresses are defined per helmet hardware version and read at runtime for the version the helmet is** (a version may change them or leave them as they were; no count is fixed in code): an address is valid only if it names a socket of this helmet version, and a protocol that names an address that is not one is refused for that, as an invalid address, and its addresses are never counted as capacity used, so counting the addresses or set bits in a protocol is not a measure of anything the helmet can do, (b) how many of those sockets are filled, which is known at runtime, and (c) the power and heat limits in force at that moment, which depend on the power sources and how they are being used and are therefore determined at runtime. No count fixed at build time, and no array sized for a typical session, is a limit. A drive refused for want of capacity is refused for one of those reasons (not a valid address, not filled, power, heat), and the status says which. *Fails without it:* a count of addresses stands in for the helmet's real limits, so an address that is not a socket can use up capacity that a real one needed, or pass a bound that only valid addresses should; and a signed protocol that asks for the whole vault (`NP-PWR-BUDGET-001` §3.6) is refused for a reason that is no property of the helmet or of its supply, and the limit the hardware really has (power or heat, which change with the source and the load) is hidden behind a constant that does not. *Traced to:* the Principal's rulings of 2026-11-01 and 2026-11-02 (`docs/status/completed-decisions.md`); `SWR-HV-08` (the version the helmet reports); `NP-PWR-BUDGET-001` §3.6; `np_pbm_power_admit()` (`np_socket_dispatch.h`, `OI-HEXTILE-09`) is where the power limit is decided, and the NTC pre-drive check and throttle (`np_mod_pbm.c`) are where heat is. | *(in the text)* |
| `REQ-FWHUB-65` | **(Rev 34)** The visual module refuses a drive inside the photoparoxysmal zone, from `NP_VISUAL_PPX_RISK_MIN_HZ` (1) to `NP_VISUAL_PPX_RISK_MAX_HZ` (65) Hz inclusive: no LED is driven, no alternation is started and no visual enable is requested. (a) Photic driving, in the photic and the combined modes, at any whole-hertz `freq_hz` in the zone (the combined mode is refused before the zone is looked at since Rev 128, `REQ-FWHUB-78` (m); the zone test still counts it). (b) *(Rev 123, the principal, 2026-12-08, `OI-FWHUB-41`)* EMDR alternation, in the EMDR and the combined modes, whose flash rate across the whole field is in the zone. `emdr_cadence_dhz` is tenths of a hertz, one full left-right cycle per period; each lens flashes once a cycle, so the field sees 2 × cadence flashes a second, and a cadence of 0.5 Hz or more is refused (`NP_VISUAL_PPX_EMDR_ZONE`). It is counted across the field, not per eye, because each eye's flash reaches both hemispheres and no source exempts one-eye or alternating flashing: covering one eye reduces the risk and does not remove it (`NP-RM-001` hazard input (4)). Retinal PBM, which neither flashes at `freq_hz` nor alternates, is not affected; how its duty is realised is `REQ-FWHUB-105` (a). *Fails without it:* the photoparoxysmal risk zone is driven with no detector. The Oz detector that would halt it is not built (`OI-FWHUB-29`), and the protocol validator's check is a warning an author can dismiss, although its text tells the author that the device firmware requires a clinician unlock. *Traced to:* `CLAUDE.md` §4.2 (the EEG + Visual interlock) and `NP-RM-001` (seizure from photostimulation is S3, a sustained seizure S4); the principal's ruling on `OI-FWHUB-29`, option A, 2026-11-05; the zone is `VISUAL_HIGH_RISK_MIN_HZ` and `_MAX_HZ` in `common/npps/constants.json`. **The upper edge is 65 Hz, not 60, since 2026-12-07** (the principal, `OI-FWHUB-40`): of 170 photosensitive patients, 49 % responded at 50 Hz, 15 % at 60 Hz and 4 % at 65 Hz, the highest rate tested (Harding and Jeavons, *[Photosensitive Epilepsy](GLOSSARY.md#photosensitive-epilepsy)*, 1994, as replotted in Fig. 3 of Jordan and Vanderheiden, *ACM TACCESS* 2024;17(3), PMC11872230, read in full 2026-12-07; the book is not read), the same data that sets the lower edge at 1 Hz on 2 %; [ISO 9241-391](GLOSSARY.md#iso-9241-391) allows flashing only above 65 per second, as Jordan and Vanderheiden report it (the standard is not read); the 2005 review's abstract gives 1–65 Hz (Fisher et al., *Epilepsia* 2005;46:1426-41, full text not read). The data stops at 65 Hz with 4 % still responding, so the edge is the end of the evidence, not a measured safe rate. **It was 60 Hz, not 30, from 2026-11-25** (the principal, `OI-FWHUB-37`): the European photic-stimulation method tests photosensitivity up to 60 Hz (Kasteleijn-Nolst Trenité et al., *Epilepsia* 2012;53:16-24, already cited for `REQ-FWHUB-67`), and the Epilepsy Foundation's updated review gives "provocative flash frequencies vary from 3 to 60 per second" and reports the 2005 Epilepsy Foundation panel's hazard band as "between 3 and 60 Hz" (Fisher et al., *Epilepsia* 2022;63:739-68; the panel is Harding et al., *Epilepsia* 2005;46:1423-5), so 40 Hz gamma driving is inside the range. Both were read in full on 2026-11-29 (`OI-FWHUB-38`, part 1); the earlier citation of Fisher et al., *Epilepsia* 2005;46:1426-41 for 49 % at 50 Hz and 15 % at 60 Hz was not confirmed and is withdrawn. `UC-121` (the 30 Hz edge had no source) is justified by these citations. The 60 Hz edge was where that laboratory method stops testing, a limit of the test and not of the response (`OI-FWHUB-40`). **The lower edge is 1 Hz, not 3, since 2026-11-29** (the principal, `OI-FWHUB-38` part 2): the 3 Hz edge was the broadcast rule of 3 flashes per second, and the photosensitivity data has no break there (about 2 % of photosensitive patients respond at 1 Hz, 2 % at 2 Hz and 3 % at 3 Hz, Harding and Jeavons 1994 as replotted by Jordan and Vanderheiden, *ACM TACCESS* 2024;17(3); 4 of 48 untreated patients responded at 2 Hz, the lowest frequency tested, Kasteleijn-Nolst Trenité et al., *Drugs Real World Outcomes* 2025;12:503-20). With whole hertz on the wire, continuous light (0 Hz) and 66 Hz and above are the only photic drives left. **(b) is counted across the field (the principal, 2026-12-08):** chosen over counting per eye (refusing a cadence of 1 Hz or more), which credits a one-eye reduction no source quantifies for this stimulus, over refusing every EMDR cadence, and over keeping the exemption. The shipped `10-ptsd-emdr-support` (cadence 1 Hz, two flashes a second across the field) is refused whole and left as authored (the principal, over removing its visual block or lowering its cadence to 0.4 Hz). Ends when the detector is built and validated and a clinician unlock is defined, by a new ruling. | *(in the text)* |
| `REQ-FWHUB-66` | **(Rev 36)** `np_runner_load()` refuses a protocol that drives the goggles photically, in the photic or the combined mode, at a whole-hertz frequency from 1 to 65 inclusive (65 since 2026-12-07, `OI-FWHUB-40`; 60 from 2026-11-25, `OI-FWHUB-37`; 1, not 3, since 2026-11-29, `OI-FWHUB-38`), or that alternates them, in the EMDR or the combined mode, at an EMDR cadence whose flash rate across the field is in that range (since 2026-12-08, `OI-FWHUB-41`, `REQ-FWHUB-65` (b)), with the status `NP_HUB_ERR_PHOTIC_ZONE` (reason 30 in the upload-check frame), before anything is requested of the safety MCU, and leaves nothing behind (no lease, no descriptor, no event). A command with an empty parameter block names no frequency and is not checked. It uses the same rule as the goggles' own refusal at dispatch (`NP_VISUAL_PPX_ZONE`, `REQ-FWHUB-65` (a) and (b)). *Fails without it:* the person learns that the helmet will not drive their protocol only when the session runs, as a refused command and a session that ends as a module fault, with no explanation, and has no way to tell it from a fault. *Traced to:* `OI-FWHUB-29` (the principal, option A, 2026-11-05, and the instruction to refuse at upload); `SWR-UP-02` (an upload report that says what the person can do next); `REQ-FWHUB-65`. | *(in the text)* |
| `REQ-FWHUB-67` | **(Rev 37) BUILT, NOT ARMED.** The detector halts photic stimulation at the **first appearance of a generalised epileptiform discharge** (spike-wave or polyspike-wave) during photic stimulation, whether or not the discharge would end by itself. Whether it also halts on **occipital-only spikes** is a clinician's configuration, on by default (`REQ-FWHUB-71`). The halt is a **pause that needs a second step**, never an automatic resume, and an automated halt errs toward stopping. **The second step is stop only:** the hub refuses a resume while the detector holds the session (`np_runner_resume`, `NP_HUB_ERR_PPX_HALT`; a resume posted before the halt and taken after it is dropped) (the principal, 2026-11-23, `OI-PRIV-24` (NP-PRIV-ANALYSIS-004) Q2). Pairing is not authenticated (`OI-SIMFW-72`), so a central that can pair is not a person who may restart photic stimulation after a detected discharge; revisit when an authenticated link exists. It was "stop, or resume from where it paused" until then. The halt-to-LEDs-off budget is under 200 ms (`CLAUDE.md` §4.2). *Fails without it:* the interlock listed in `NP-RM-001` does not exist. *Traced to:* `OI-FWHUB-29` (the principal, 2026-11-05, on the clinical definition: Kasteleijn-Nolst Trenité et al., *Epilepsia* 2001;42:692-701, and the European (*Epilepsia* 2012;53:16-24) and Canadian guidelines, which stop at the first generalised discharge). **Not confirmed against the 2001 paper:** the definitions of its grades 2 and 3. **Built (2026-11-06):** `np_ppx_detect.c` (header: what it computes, in terms of spike, involved and generalised, every number a parameter). Synthetic-signal tests in `np_ppx_tests`: a generalised discharge halts within one 40 ms block of the event; an occipital-only one halts only with the switch on; one non-occipital channel alone halts nothing; 30 minutes of synthetic background gave no false halt; eight mutants caught. The halt (`np_mod_visual_ppx_halt`) cuts the LEDs at once and holds the session paused through the panic (`REQ-FWHUB-72`) instead of aborting it; after a halt the goggles refuse every later drive in the session. **Not armed:** the evidence level is NONE (`REQ-FWHUB-70`), the parameter set is provisional (`UC-122`), `np_ppx_feed()` has no caller because the EEG sample task is not built, and the channel roles (which ADS1299 channel is Oz, which are the other leads) are not defined anywhere, so a real detector has no roles and cannot see. **Known limit:** it reads the spike component only, not the slow wave, so a sharp artefact on many channels reads as a discharge; that errs toward stopping. | *(in the text)* |
| `REQ-FWHUB-68` | **(Rev 37) NOT BUILT.** The detector's sensitivity is a configuration the clinician can adjust, and an adjustment never takes the detector below the floor its validation supports. The same mechanism is considered for the cervical cardiac cutoff (`REQ-CVNS-09`, `OI-CVNS-13`). The range and the default are not set here: they are set by the validation of `REQ-FWHUB-70` and entered in the [unjustified-choices register](GLOSSARY.md#unjustified-choice) until then. *Fails without it:* one sensitivity must serve every wearer, so it is either too blind for a sensitive one or halts the sessions of everyone else. *Traced to:* `OI-FWHUB-32` (the principal, 2026-11-05). **Built (2026-11-08), the detector:** a level from 0 to `NP_PPX_SENS_MAX` (3). **Level 0 is the validated setting and there is no level below it**, so the floor of "what validation supports" is the validated parameter set itself and no range of less sensitive settings had to be invented. Each level above 0 multiplies the spike threshold (`spike_k`) by a fixed factor (0.9, 0.8, 0.7; PROVISIONAL, `UC-123`), so the detector halts on smaller steps. It is the hardware owner's setting, in the same Config record as the switches (record version 2), on its own characteristic `PPX_SENSITIVITY` (0x0020, encrypted link only, read two bytes: the level and the highest level; write one byte), so an app that knows only `PPX_CONFIG` is not broken. **Raising it reaches a detector already watching; lowering it waits for the next session** (`np_ppx_set_sensitivity` only raises; `np_ppx_init` starts every session at 0). A level the firmware does not offer is refused on write and not believed on load. **What it costs, measured on synthetic white noise (10 uV), recorded in `np_ppx_tests` and not a validation:** a 70 uV step across three channels halted 4, 11, 21 and 27 of 30 events at levels 0 to 3; levels 0 to 2 raised no false halt in 30 minutes of background and level 3 raised four. Tested in `np_ppx_tests` and `np_ppx_config_tests` (seven mutants caught). **The cervical cardiac cutoff has the same mechanism, built separately:** `REQ-FWHUB-74`. | *(in the text)* |
| `REQ-FWHUB-69` | **(Rev 37) BUILT, NOT ARMED.** When the detector cannot see, it fails closed. With no valid Oz signal (lead-off, off-head, saturated, a flat line, a signal too noisy to judge) it **refuses to start** a session that drives the goggles photically, and **halts one already running**, by the same pause as a detection (`REQ-FWHUB-67`), whose only second step is likewise a stop (the principal, 2026-11-23, `OI-PRIV-24` (NP-PRIV-ANALYSIS-004) Q2). "Cannot see" is judged by a check of its own, running before and throughout the drive. *Fails without it:* the halt is vacuous off-head (`NP-FW-BENCH-001`) and a lost electrode looks like a calm recording. *Traced to:* `OI-FWHUB-29` (the principal, 2026-11-05); `CLAUDE.md` §4.2 (fail-closed). **Built (2026-11-06):** a channel is trusted only after a warm-up and while it is neither flat, saturated nor noisier than a ceiling; the detector sees only with a trusted occipital channel and enough trusted others, and with no roles it sees nothing. The goggles refuse a zone drive unless `np_ppx_seeing()`, and `np_mod_visual_ppx_notify` halts a zone drive when the detector that could see cannot. A detector that never saw raises no halt of its own (the refusal to start is the goggles'). Tested in `np_ppx_tests` and `np_mod_visual_tests`; the ceilings and floors are provisional (`UC-122`). | *(in the text)* |
| `REQ-FWHUB-70` | **(Rev 37) POLICY BUILT; VALIDATION NOT DONE.** When the Oz photoparoxysmal detector exists it is validated before it is armed, and the validation decides what it may replace. **(a) Bench validation**: recorded photoparoxysmal EEG, synthetic signals, or both, with the detection and false-halt rates reported against the criterion of `REQ-FWHUB-67`. With (a) alone, the refusal of `REQ-FWHUB-65` / `REQ-FWHUB-66` stays and is lifted only for a protocol whose clinician has set the manual override in configuration (`REQ-FWHUB-71`). **(b) A clinical study** may replace the refusal outright. A detector whose parameters are not marked validated cannot be armed. *Fails without it:* a detector nobody has measured gives false assurance and the refusal is lifted on its word. *Traced to:* `OI-FWHUB-29` (the principal, 'validation via recorded photoparoxysmal EEG, synthetic signals, or both; a clinical study can replace the refusal; less than that requires manual clinician override in configuration', 2026-11-05); `NP-RM-001` (S3, S4). **Built (2026-11-06):** `np_ppx_policy.c` decides whether the refusal may be lifted: NONE never, BENCH only with the clinician's override, CLINICAL always; an unknown level is refused. The level in force, `NP_PPX_EVIDENCE_IN_FORCE`, is **NONE**, so the refusal of `REQ-FWHUB-65` / `-66` stands exactly as before. `np_protocol_photic_admit` and the goggles ask the policy. **No validation exists:** the synthetic harness is in `np_ppx_tests`, but there is no recorded photoparoxysmal EEG and no report of detection and false-halt rates against a criterion Clinical has accepted. Raising the level is a deliberate edit that cites the validation. | *(in the text)* |
| `REQ-FWHUB-71` | **(Rev 37) PARTLY BUILT.** The clinician's configuration carries two switches the hub enforces: **stop on occipital-only spikes** (on by default) and the **manual override** that lifts the refusal of `REQ-FWHUB-65` / `REQ-FWHUB-66` when the detector has only bench validation (`REQ-FWHUB-70`). Both are the **hardware owner's** setting, in one replicated Config record, as the pause limit is (the principal asked for the app switch; the signed-descriptor alternative was not taken, because it would change the wire format and make the setting per protocol). *Fails without it:* a clinician has no way to apply their judgement, and an override anyone can set is no override. *Traced to:* the principal, 2026-11-05; `SWR-WO-01`. **Built (2026-11-08):** `np_ppx_config.c`: the record (`NP_CFG_FILE_PPX_CONFIG`), written from the heartbeat poll and never from the write; the characteristic `PPX_CONFIG` (0x001E, encrypted link only, read two bytes: the flags then the evidence level, write one byte: the flags); the policy and the detector take the flags. **Safe on every failure:** an absent, unreadable or unknown record leaves stop-on-occipital ON and the override OFF, and an unreadable record is never overwritten. **No pre-set override:** a write that sets it while the evidence level is NONE is refused, and a stored override is not applied while it is NONE, so it cannot be set ahead of the evidence and take effect unasked when a later firmware raises the level. **Asymmetry:** turning stop-on-occipital ON reaches a detector already watching; turning it OFF waits for the next session. Tested in `np_ppx_config_tests` (six mutants caught) and `np_gatt_server_tests`. **Open (`OI-FWHUB-32`):** the hub accepts the write from any bonded, encrypted link, so restricting it to the warranty owner is the app's, and whether the hub should demand a signed owner credential for a setting that can lift a safety refusal is not decided; and `np_ppx_init()` has no caller yet, so "the next session reads the switch" is the contract and not yet a running path. | *(in the text)* |
| `REQ-FWHUB-72` | **(Rev 38)** The hub accepts a **panic** (`SESSION_PAUSE` write of `0x03`, `np_runner_panic()`) whenever a session is running or paused, **a ramp-up included**, and at the run loop's next wake it withdraws every enable request, stops every driven module and every lit socket **at once**, tDCS included (the enable is withdrawn as a stop does it: no ramp-down), closes any open ramp gate, stops the session clock and holds the session PAUSED. What a gate had not yet started is held for the resume. A panic from PAUSED also cuts a tDCS ramp-down an ordinary pause left. A panic is refused only with no session. The second step is the existing stop (`SESSION_STOP`) or resume (`SESSION_PAUSE` `0x02`), except for a hold the detector made, which only a stop ends (`REQ-FWHUB-67`), and a resume after a panic is a full start-up (every ramp from zero, the cervical VNS checks again, every safety MCU grant as for a fresh command). *Fails without it:* a person who sees something wrong while the protocol ramps up can only end the session, since a pause is refused then (`NP_HUB_ERR_RAMPING`), and a pause ramps tDCS down over seconds with its enable held. *Traced to:* the principal (2026-11-06, `SWR-SS-09`); `SWR-SS-05`, `SWR-SS-06`; `CLAUDE.md` §4.2 (the safety MCU owns every enable line: the panic only withdraws requests). *Tested by:* `np_runner_run_tests` (panic in a start ramp, while running, from paused, in a resume ramp; four mutants caught) and `np_gatt_server_tests`. **Not exercised by a host test:** a start gate closed by a panic before its second ramped modality had started (the cervical VNS ramp model is idle in that suite), which marks the modality delivered at the resume (`s_panic_from_start`). **Hold cause (2026-11-08):** the hub says why a session is held on its own characteristic, `SESSION_HOLD` (0x001F, READ/NOTIFY, one byte: 0 not held, 1 the person paused, 2 the person pressed panic, 3 the detector found a discharge, 4 the detector could no longer see), so the app can put the Stop / Resume question to the person for a halt the helmet made on its own. It is not a byte of `SESSION_PROGRESS`, whose length the frozen iOS app checks exactly. A detector cause outranks a person's and is never lowered by one; it clears when the session runs again or ends. The detector's halt is `np_runner_halt(cause)`, and `np_runner_panic()` is `np_runner_halt(NP_HOLD_USER_PANIC)`. Tested in `np_session_hold_tests` and `np_runner_run_tests` (four mutants caught). | *(in the text)* |
| `REQ-FWHUB-74` | **Built (2026-11-08).** The cervical cardiac cutoff has a sensitivity setting, `REQ-CVNS-14`. A level from 0 to `NP_SAFETY_CARDIAC_SENS_MAX` (2); level 0 is the validated 15 BPM and there is no level below it. It is the hardware owner's setting in its own replicated Config record (`np_cardiac_sens.c`, record version 1) and its own characteristic `CARDIAC_SENSITIVITY` (0x0021, encrypted link only, read two bytes: the level and the highest level; write one byte), so an app that does not know it is not broken. The hub sends the level to the safety MCU in the word of the 12-byte HR report that was reserved (`cardiac_sens`), every second during CVNS; an out-of-range level is sent as 0. The MCU raises its level at once and lowers it only at the next CVNS request. *Fails without it:* the cutoff's one threshold must serve every wearer. *Traced to:* the principal (2026-11-08). *Tested in:* `np_cardiac_sens_tests`, `np_safety_spi_tests`, `np_mod_cvns_tests`, `np_gatt_server_tests`, and `np_cardiac_interlock_tests` on the MCU side (seven mutants caught). **Hub and MCU update together:** an MCU without this change rejects a report whose word is not zero. **Not built:** restricting the setting to the owner (as `OI-FWHUB-32`). | *(in the text)* |
| `REQ-FWHUB-75` | **Built (2026-11-09).** `np_mod_visual_control` checks the status of every `np_mod_visual_hal_led_set` it issues (retinal PBM, photic, and IRLT where compiled in). A command that does not return `NP_HUB_OK` **fails closed**: the LEDs are stopped, the visual enable is withdrawn and never requested, the session is not marked active, and the HAL's status is returned to the caller unchanged. A running session whose replacement command fails is stopped. No irradiance, duty, timing or photic-zone limit changes. *Fails without it:* a failed LED command reports success and requests the safety enable with nothing lit, so the session and the enable request say the goggles are running when they are not (`OI-SIMFW-20`; found by the firmware-in-the-loop simulator). *Traced to:* CLAUDE.md §4.2 (visual interlock; fail-closed). *Tested in:* `np_mod_visual_tests`, and `np_sim_visual_tests` (simulator evidence only). Class B driver only; the safety MCU is unchanged and still owns the enable line. | *(in the text)* |
| `REQ-FWHUB-76` | (a) `np_protocol_verify_and_parse()` checks the Ed25519 signature (RFC 8032) over the SHA-256 of every byte of the blob except its trailing 64-byte signature (Rev 129, `OI-FWHUB-48`: before, over those bytes themselves, which the safety MCU could not check; the digest and the signature are kept in the parsed descriptor for §7.3), against the protocol keys of the paired apps ((c)), **with the key first and the message second**, for a message of any length up to `NP_HUB_PROTO_BLOB_MAX`. The check is `np_proto_verify_signature()` (`np_proto_verify.h`), declared once for its definition and its caller. (b) (Rev 146) `np_proto_verify_signature()` refuses a public key of small order before anything else, whatever the signature and the message: any of the eight points of order dividing 8, in any of the fourteen encodings the vendored decoder accepts (`np_ed25519_pubkey_is_small_order()`, `np_crypto.h`, the same refusal `np_ed25519_verify` makes; the all-zero key, the only one refused before, is one of them). The reset verifier (§4.7.4 step 5) and the new-token verifier (§4.8.4 step 5) call it too. (c) (Rev 161, `OI-FWHUB-49`) The keys are the protocol keys of the paired apps, each tried in table order: the first that verifies is the signer and is kept for §7.3, and with no app paired, or a table not trusted, every protocol is refused. Before, the one key was what the platform HAL reported, `NP_CFG_PROTO_PUB_KEY`, which nothing defined. *Fails without it:* (a) a call that passes the message as the key, or a verifier that refuses a message over 256 bytes (the cap of `np_ed25519_verify`, which is shared with the safety MCU and the bootloader and is not changed for the hub), refuses every protocol, and a hub that skipped the check would run an unsigned one. (b) Monocypher 4.0.2's `crypto_ed25519_check` checks the cofactored equation [8](S·B − h·A − R) = 0, and [8]·h·A is the identity for any h when A has order dividing 8, so under such a key R = [1]B, S = 1 verifies for every message: anyone could sign a protocol under a protocol key provisioned as one, or a factory reset or a new token under such an admin key. (c) no paired app's protocol verifies, or one from an app that is not paired does. *Traced to:* (a) RFC 8032; the Rev 25 rule of §4.4 that the signature is verified before any command is parsed; the finding of `OI-SIMFW-42` in `NP-SIM-FW-001`; (b) RFC 8032 §5.1.7 (the check of [8]-multiples it permits); Monocypher 4.0.2 (`crypto_eddsa_check_equation`); libsodium's small-order list, which the bootloader already refuses (`NP-SW-001` `REQ-SW02-06`); the independent read of the `OI-SIMFW-71` pairing (#1402); (c) the principal's ruling of 2026-12-09 (`OI-FWHUB-48`, §7.3). | `np_proto_verify.c`, `np_crypto.c`; `np_protocol_tests`, `np_reset_cmd_tests`, `np_token_cmd_tests`, `np_crypto_tests`, `NP-SIM-FW-001` §26 |
| `REQ-FWHUB-77` | **Built (2026-11-10; the principal's ruling on `OI-SIMFW-47`: the firmware reports which check failed).** A module driver's own safety check refuses with its own `np_hub_status_t`, and no two checks share one. (a) The goggles' driver: a halted photoparoxysmal detector `NP_HUB_ERR_PPX_HALT` (−32), photic driving in the 1 to 65 Hz zone `NP_HUB_ERR_PHOTIC_ZONE` (−30, the status `np_runner_load` already gives it), a detector that cannot see `NP_HUB_ERR_PPX_BLIND` (−33), a Hall interrupt not armed `NP_HUB_ERR_GOGGLE_LIFT_UNARMED` (−34), a goggle not seated or lifted during the command `NP_HUB_ERR_GOGGLES_NOT_SEATED` (−35), the eye not open in a retinal mode `NP_HUB_ERR_EYE_NOT_OPEN` (−36), the exposure check `NP_HUB_ERR_MPE_CHECK` (−37), and, since Rev 117, a command that asks for IRLT while it is compiled out `NP_HUB_ERR_IRLT_NOT_CLEARED` (−50, the status `np_runner_load` gives it, `REQ-FWHUB-22`). (b) The intranasal driver: an unauthenticated sleeve `NP_HUB_ERR_SLEEVE_NOT_AUTH` (−38). (c) The auricular VNS driver: a contact impedance not finite or outside the window `NP_HUB_ERR_CONTACT_NOT_CONFIRMED` (−39). (d) These statuses are device-local: a slot-addressed command a module refuses is recorded as the one generic module fault, and its status is never written to the SHDR device-health log. `NP_HUB_ERR_SAFETY_REJECTED` (−10) is no longer returned by these three drivers; the cervical VNS lockout and its re-enable confirm window still return it. **Fails if not met:** a screen cannot tell the person which check refused the drive, so a closed eye, a lifted goggle and a halted detector read alike; and a status that told the SHDR log a closed eye or a lost contact would put a fact about the person into the device record (`CLAUDE.md` §5.1, rule 2). | `np_hub_types.h` (the single owner of the numbers); `np_mod_visual.c`, `np_mod_intranasal.c`, `np_mod_vns.c`; `np_session_runner.c`; `np_mod_visual_tests`, `np_mod_vns_tests`, `np_mod_intranasal_tests`, `np_runner_run_tests`; `NP-SIM-FW-001` §25 |
| `REQ-FWHUB-78` | **(Rev 58) Built (2026-11-11). A hub driver refuses a command whose value is outside a limit it holds, with `NP_HUB_ERR_INVALID_ARG`, and never reduces, raises or rounds it to fit.** (a) A BES/tACS command whose amplitude is above 1000 µA is refused. (b) A tDCS command whose current is above 2000 µA, or whose ramp is shorter than 30 s, is refused, and `np_mod_stim_tdcs_ramp_up_ms()` reports no ramp for it. (c) An auricular VNS command whose amplitude is above `NP_VNS_MAX_CURRENT_UA` (40 mA) is refused. (d) An intranasal command whose duty is above `INS_DUTY_MAX` (`0x32`) is refused. (e) A transcranial PBM command whose duty is above `NP_PBM_DUTY_MAX_REG` (`0x32`) is refused: by the slot path, by the socket path, by the dispatcher for the whole command before any socket is touched, by `np_pbm_drive_set_duty()` with no register written, and by `np_pbm_session_start()` for any preset; parts (d) and (e) are interim and are removed with `NP-HW-HEXTILE-001` `OI-HEXTILE-31`. (f) A refusal is made before anything is driven, enabled, published to the safety MCU, given to the cross-check, metered or logged to SHDR: nothing is started, and a command already running is left exactly as it was; a value exactly at the limit is accepted and driven as authored. (g) `np_runner_load()` refuses a protocol that holds any such command, whole, with a status of its own, `NP_HUB_ERR_OUTSIDE_LIMIT` (-40; reason 40 in the upload-check frame; the principal, 2026-11-11; it was `NP_HUB_ERR_INVALID_ARG`, reason 2), one status for every limit, and leaves nothing behind (no lease, no descriptor, no event); "any such command" is every refusal of (a) to (e), (h) and (j), and the two the drivers already made at dispatch: an audio level above `NP_AUDIO_MAX_LEVEL_HALF_DB` (`REQ-AUDIO-19`) and a cervical VNS frequency, amplitude, pulse width or side outside what `np_mod_cvns_build_config` accepts (`REQ-NPPS-23` (c)). (h) An EEG command whose gain code is above 6, the highest the wire definition gives, is refused, not masked into the register field. (i) A T2 or accessory driver that is a stub today (1170 nm, clinical tACS, HD-tDCS, TMS, qEEG, vibrotactile) refuses a value outside the limit its parameter struct names when it is built, and never clamps it; not built, so not tested. (j) A BES/tACS command whose frequency is outside 0.5–40 Hz is refused, and a clinical tACS command of 0 Hz is refused at load (the 0.5 Hz floor it had had no source: `UC-082`, the principal, 2026-11-20), and the phase the hub declares to the safety MCU is the exact half period for every frequency: nothing clamps it (the 2 s clamp `NP_CHARGE_MAX_PHASE_US` is removed from both processors: the principal, 2026-11-11). (k) A cervical VNS block runs for the length the signed descriptor authored (the command's `duration_ms`, or the rest of the session when that is 0): the runner gives the driver that length before the start, the driver gives it to the library, a start with no length is refused and never defaulted; no hardcoded session maximum applies (the principal, 2026-11-11). Two STRUCTURAL checks remain, kept by the principal's decision of 2026-11-11 and each with a status and a message of its own, because the library cannot represent the block and not because a limit forbids it: a block no longer than the library's ramp-up plus ramp-down is refused at load with `NP_HUB_ERR_CVNS_BLOCK_TOO_SHORT` (-41, reason 41), and one longer than the library's 16-bit seconds field with `NP_HUB_ERR_CVNS_BLOCK_TOO_LONG` (-42, reason 42); the driver refuses both at dispatch too. (l) A goggles command with any of the upper four bits of `zone_mask_hi` set is refused, at load and at dispatch, and never masked; `0x0F` and `0x00` in that byte, and the `0xFF 0x0F` the shared core writes, are accepted (the principal, 2026-11-11). (m) *(Rev 128, the principal, 2026-12-08, `OI-FWHUB-46`)* A goggles command whose `mode` is not photic driving, EMDR or retinal PBM (`NP_VISUAL_MODE_PHOTIC`, `_EMDR`, `_RETINAL_PBM`; above `NP_VISUAL_MODE_MAX`) is refused, at load and at dispatch, before any other goggle check, with nothing lit and no enable requested. This refuses the combined photic and EMDR mode (`NP_VISUAL_MODE_COMBINED`) and every value the wire does not name. No limit value changes in (a) to (j): (j) enforces at the hub the range CLAUDE.md §3 states and the validator already holds (`BES_TACS_MIN_HZ`, `BES_TACS_MAX_HZ`, `CLINICAL_TACS_MIN_HZ` in `common/npps/constants.json`), and (h) the range the wire definition states. *Fails without it:* a value over a limit is delivered as a different stimulus with no word to anyone (5 mA BES ran as 1 mA, 60 mA VNS as 40 mA, 50 % duty as 25 %, a 10 s tDCS ramp as 30 s), the record of the session says the authored protocol ran, and the commanded current published to the safety MCU is not the one authored. *Traced to:* CLAUDE.md §3 ("a PBM ceiling refuses a protocol; it never reshapes one"; the hard-limits table for the values); `NP-NPPS-REF-001` `REQ-NPPS-23` (c) (a driver refuses and starts nothing, it does not clamp); `NP-SW-001` `SWR-SS-03`; the principal, 2026-11-11 (no silent clamping anywhere; duty refused above 25 % for now); `REQ-FWHUB-66` (the load-time precedent); `NP-HW-HEXTILE-001` `OI-HEXTILE-31`. *Fails without (h) to (j):* a gain code the field cannot hold is recorded as a different gain; a new driver copies the "cap" wording and clamps; and a BES frequency below 0.25 Hz is driven with a phase longer than the one declared to the safety MCU, so the per-phase charge check passes a phase it never saw. *Fails without (k), (l):* a cervical block longer than 120 s is cut short and one with no length is given 120 s, with no word to anyone; and a descriptor that sets a reserved mask bit lights zones other than the ones it named. *Fails without (m):* the combined mode is sent one LED call and one EMDR call with nothing defining how they combine, so `REQ-FWHUB-105` (d)'s MPE check approves a light it cannot know, and a value the wire does not name starts a session that lights nothing, requests the visual enable and reports success. *Traced to (m):* `REQ-FWHUB-105` (the HAL contract defines the light of photic driving, EMDR and retinal PBM only); IEC 62471 and CLAUDE.md §3 (the MPE ceiling the check holds); `NP-NPPS-REF-001` `REQ-NPPS-35` (b) (the compiler writes those three and refuses any other); the principal, 2026-12-08 (`OI-FWHUB-46`). *Tested in:* `np_mod_cvns_tests`, `np_runner_run_tests` and `np_runner_load_tests` (k), `np_mod_visual_tests` and `np_runner_load_tests` (l, m), `np_mod_eeg_tests` (h), `np_chan_decl_tests` (j), `np_mod_stim_tests` (a, b, f, j), `np_mod_vns_tests` (c, f), `np_mod_intranasal_tests` (d, f), `np_mod_pbm_chlatch_tests`, `np_socket_dispatch_tests` and `np_pbm_session_desc_tests` (e, f), `np_runner_load_tests` (g); the simulator suites `np_sim_stim_tests`, `np_sim_vns_tests` and `np_sim_intranasal_tests` are evidence only. Class B drivers only; the safety MCU's ceilings are independent and unchanged. | *(in the text)* |
| `REQ-FWHUB-80` | **The protocol upload is the transport's byte stream, on both transports.** (a) The hub publishes the protocol upload (0x0008) as an encrypted write-only stream and hands every write of 1 to `NP_GATT_STREAM_WRITE_MAX` (512) bytes to `np_transport_feed()`, so a blob cut into writes of any size reassembles to exactly its bytes; an empty write, a write over 512 bytes and a write with no data are refused before the transport sees them. (b) The transport's status is the ATT result: accepted is success, a malformed length prefix is `NP_ATT_APP_REFUSED`, and a write while the last blob waits to be taken is `NP_ATT_APP_BUSY`. (c) `np_gatt_on_disconnect()` drops a partially reassembled blob and keeps a completed one. (d) The apps write a 4-byte little-endian length and then the blob, cut into writes of at most the link's write length (the negotiated ATT_MTU less 3, 20 at the default ATT_MTU of 23, never above 512) and nothing else added, the same on BLE and USB-C (§2.3). *Fails without it:* (a) an app's upload finds no characteristic, or the hub loads a blob that is not what was sent; (b) an app cannot tell a refusal from a wait and retries a refused blob forever or abandons one that would have gone; (c) the first bytes of the next link are read as the end of the last link's blob, and a session loads from a mixture; (d) the two ends frame the stream differently and no upload verifies, which is what the simulator found at the first run (`OI-SIMFW-49`), or an app writes more than the link carries and the stack refuses the first write (`OI-SIMFW-63`). | `np_gatt_server.c`, `np_transport.c`; `ProtocolChunker.kt`, `ProtocolChunker.swift`; `common/testdata/upload-stream-golden.json`; `REQ-FWHUB-04`; `REQ-SIMFW-19` |
| `REQ-FWHUB-81` | **Every BLE characteristic that carries data requires an encrypted link, and the link state fails closed.** (a) Every row of the GATT table has `NP_GATT_PROP_ENC` except the stop and the pause/panic writes, and those two only; on a link that is not encrypted a read and a write of every encrypted row are refused with ATT 0x0F and a write reaches no handler, a notification of an encrypted row is not sent, and on an encrypted link none is refused for encryption. A row added to the table is encrypted unless a test names it as an exception. (b) The link is unencrypted until the stack reports it encrypted (`np_gatt_set_link_encrypted`), and a disconnect clears it. (c) The stop write, and the panic code (0x03) of the pause write, are not refused for want of encryption, so a failed pairing never stops a stop. (d) The link state belongs to one link: the hub serves one central at a time (`np_gatt_on_connect`). A link reported while another is up is refused; while two are up neither is encrypted and an encryption report is not honoured; and the link left after one goes down is unencrypted until the stack reports it encrypted again. (e) **(`OI-PRIV-24` (NP-PRIV-ANALYSIS-004))** The resume code (0x02) and the pause code (0x01) of the pause write are refused with ATT 0x0F on a link that is not encrypted and reach no handler, whatever the session is in or held for (a person's pause, a panic or a detector halt), so the refusal reveals nothing of the session (CLAUDE.md §5.1 rule 2). Pause is refused with resume because the two are a pair: a person who pauses means to resume, or they would stop (the principal, 2026-11-23, `OI-PRIV-24` Q1). (f) **(`OI-PRIV-72`, #1011)** On a link that is not encrypted, a well-formed stop or panic is acted on as on any link and is answered OK whatever came of it (a session or none, a runner bound or not); a malformed one is refused, the same in every state, and reaches no handler. On an encrypted link the answer is exact. *Fails without it:* (a) a person in radio range reads a session, a cardiac summary or an identifier, or writes a protocol, from a link nobody encrypted (CLAUDE.md §23); (b) a link that was never encrypted, or the next link after one that was, is taken as encrypted; (c) a panic waits on a key; (d) the flag is one global, so on a stack that allows two links a second, unpaired central in range inherits the first one's encryption and is served as if it were encrypted (CLAUDE.md §23; `OI-PRIV-41` (NP-PRIV-ANALYSIS-004) point 6); (e) a person in radio range, never paired, restarts stimulation the wearer paused, including a session the photoparoxysmal detector halted (`REQ-FWHUB-67` requires that halt to wait for a second step; the reason for (c), that the write can only reduce stimulation, does not hold for a resume); and a pause offered without its resume leaves a person on an unpaired link holding a session they cannot resume, where the app offers neither without pairing. (f) anyone in range who never paired learns from the refusal codes whether the wearer has a session running (0x80) (CLAUDE.md §5.1 rule 2). **(e) is not authentication:** a central that pairs by Just Works gets an encrypted link (`OI-SIMFW-72`). **This requirement is link encryption of BLE only and does not make the rule of §2.5 met**: no payload is encrypted and USB-C has no encryption. | `np_gatt_server.c`; `np_gatt_server_tests`; `fw-bridge.test.js`; §2.5; `REQ-FWHUB-80`; `REQ-SIMFW-19`; (e) `OI-PRIV-24` (NP-PRIV-ANALYSIS-004 H4); (f) `OI-PRIV-72` (#1011) |
| `REQ-FWHUB-82` | **Built (2026-11-11; the safety MCU owner approved `OI-SIMFW-61` as proposed, then chose to report every condition that holds plus the gate that decides, and said the frame or reply may change if needed because nothing is manufactured or deployed; the 38-byte frame is unchanged).** The safety MCU reports which gate held a requested line, and which gate decides it. (a) In the reply window (bytes 31 to 41 of the 66-byte window, §7.4; bytes 27 to 37 of the 38-byte frame when built) the MCU carries a magic byte, the mask of requested lines its waveform-declaration gate's condition holds for, the mask for its electrode-geometry gate, the decided mask of each (the lines of that condition mask that nothing else the MCU evaluates holds), and the additive checksum of bytes 0 to 8; a line the hub never requested is in no mask, and a beat with nothing held carries zero masks. (b) Each mask is recomputed on every loop iteration from the request and the conditions, so a line whose waveform class or geometry arrives leaves the report on the next beat, and a line both gates hold is in both condition masks. (c) The reply is still the 8-byte reply, and the report ends at byte 41 of the 66-byte window, whose bytes 42 to 65 are zero (when built it ended at byte 37 and filled the 38-byte frame's spare window exactly; `OI-UINT16-01` then widened the impedance report and the current array, Rev 142). (d) The hub reads the report only when its magic and checksum are valid and every decided line is in its condition mask, reads no report otherwise (a stale cause is never reported), and the simulator and the helmet view carry it. (e) A gate DECIDES a line when its condition holds for the line and nothing else the MCU evaluates holds the line: not the other gate, not a fault, thermal, charge, pending-signature or heartbeat refusal, not the cardiac block (a cutoff, a lockout, or the pre-arm and hub cross-check holds), not the impedance gate, not the tier gate; a line held by both gates is decided by neither, and the decided masks are steady across the 200 ms between heartbeats. **What fails if not met:** a screen cannot tell a person that a modality is held for want of a waveform declaration or an electrode geometry, so a line the MCU withholds with status OK reads like any other withhold; a report of conditions alone names a true cause that is not enough (a T1 unit's cervical VNS line is held by the tier gate whether or not a class is declared, so a person who declares one is not told it will not release the line); a hub that guesses the cause from what it declared can name the wrong one, because a declaration sent before the session starts is wiped by the session-start reset (`NP-SIM-FW-001` §23); and a frame that grew or a report that went stale would break the heartbeat window the other reports share. | `np_spi_wire_types.h` (`np_safety_withhold_report_t`); `np_charge_monitor.c` (the gates, `np_charge_monitor_withhold_decide` and `np_charge_monitor_build_withhold_report`); `np_cardiac_interlock.c` (`np_cardiac_interlock_held_mask`); `np_impedance_check.c` (`np_impedance_check_held_mask`); `np_safety_main.c`; `np_safety_spi.c`; `np_charge_monitor_tests`, `np_safety_spi_tests`, `np_sim_safety_tests`; `NP-SIM-FW-001` §25 |
| `REQ-FWHUB-83` | **The descriptor header carries the wavelength-rules stamp, and the hub keeps it and refuses a malformed one.** (a) The 39-byte stamp (§4.2) is in the signed region at offsets 68 to 106, and is not in the protocol's content hash. (b) The hub copies it unchanged into the session descriptor, for the session record, and does not look the release up or read the windows. (c) It refuses, with `NP_HUB_ERR_INVALID_ARG`, an origin above 2, and origin 0 followed by any non-zero byte. (d) A v2 descriptor is refused as `NP_HUB_ERR_BAD_VERSION`. *Fails without it:* the session record would state a rules set that is not the one that chose the descriptor's channels (history could not say how a wavelength was mapped), a stamp edited after signing would be believed, or a bare zero stamp could be read as a version. *Traced to:* `SWR-HV-03` (`NP-SW-001`), `OI-UI-KMP-10` H3, `OI-WRV-01` Q1 to Q8; the shape refusal in (c) is the writer's inference, as `REQ-FWHUB-61`'s reserved-byte rule is. *Built (hub parse, 2026-11-13):* `np_protocol_verify_and_parse`, `test_rules_stamp`; the copy into the UHDR session record is not built. | *(in the text)* |
| `REQ-FWHUB-84` | **No protocol, session record or biosignal stays in hub RAM once it is no longer needed: each buffer that holds one is zeroed, by a clear the compiler cannot remove, at the point it stops being needed, and nothing a running interlock needs is zeroed (§6.10).** (a) The transport's reassembly buffer is zeroed when the consumer takes a blob, when a blob is dropped, and when a partial frame is abandoned or reset. (b) At every session end, after every output is stopped, the runner zeroes the parsed protocol and the session's UHDR and SHDR records, keeping only the state, the length run, the authored length and the end reason that `SESSION_PROGRESS` reports. (c) At every session end the logger zeroes its UHDR record buffer whole, the adaptation ring after draining it, and the backend's UHDR staging block, whether or not the write succeeded. (d) At session end the photoparoxysmal detector's per-channel signal state is zeroed and its latched discharge is kept. (e) The HRV library zeroes its interpolation, EEG segment and FFT scratch and the session's signal buffers at session stop and at destroy. (f) The sLORETA library zeroes its FFT and spectrum scratch, covariances and channel means, and the HD session its source power map, at session completion or abort and at destroy. *Fails without it:* the person's protocol, dose record and EEG and HRV signals stay readable in plaintext RAM after the session and after the UHDR key is dropped, so the at-rest encryption of the UHDR partition does not protect them from anyone who can read RAM (a debug port, a memory dump, a buffer overread), which CLAUDE.md §5.1 forbids (NeurOne never accesses UHDR). *Traced to:* CLAUDE.md §5.1; `NP-FW-EMMC-002` §C (the UKMD is zeroed with `memset_explicit` when the key is dropped); §2.2 (`task_protocol_rx` already zeroed `g_proto_buf` for this reason; since Rev 106 it verifies in `s_blob` and there is no `g_proto_buf`); `NP-PRIV-ANALYSIS-004` Finding L1, `OI-PRIV-39`. *Built (2026-11-21):* `np_transport_tests`, `np_runner_run_tests`, `np_log_backend_tests`, `np_ppx_tests`, `np_hrv_session_tests`, `np_hd_fai_tests`. Not built: a pass at `np_uhdr_key_background()`, which nothing calls (§6.10). | *(in the text)* |
| `REQ-FWHUB-85` | **A session that ends because it was asked to end is not a fault.** (a) A session ended by the person's stop (`NP_ABORT_USER`) or by a pause outlasting the owner's limit (`NP_ABORT_PAUSE_TIMEOUT`) returns `NP_HUB_ERR_STOPPED` from `np_runner_run()`, and the status indicators go back to idle and do not show the fault state. (b) Every other non-`NONE` abort reason, including one added to `np_abort_reason_t` later, returns `NP_HUB_ERR_SAFETY_FAULT` and shows the fault state. *Fails without it:* (a) the red fault indicator, which `NP-IFU-001` IFU-10 tells the wearer means "a fault. Stop the session", lights on every ordinary stop, so a person learns to ignore it and a carer across the room reads a fault that did not happen; (b) a real fault ends dark. *Traced to:* CLAUDE.md §4.7; `docs/reference/hardware-detail.md` §4.7; `NP-IFU-001` IFU-10; `NP-SW-FAULTMSG-001` §1; `OI-PRIV-37` (NP-PRIV-ANALYSIS-004 M12). §5.5a. | *(in the text)* |
| `REQ-FWHUB-86` | **[Stealth mode](GLOSSARY.md#stealth-mode) darkens the status indicators and never hides a fault.** (a) With stealth on, the indicators show `NP_LED_OFF` where they would show idle or session, at once when stealth is turned on and for as long as it stays on. (b) A latched fault shows the fault state whether stealth is on or off, and turning stealth on or off neither hides nor clears it. (c) Stealth is set over the `STEALTH` characteristic (0x0022), one byte, bit 0, on an encrypted link only; a write with any other bit set, or of another length, is refused and changes nothing; a read returns the state in force. (d) Stealth is held in RAM only: nothing is written to any partition, and every boot starts with it off. *Fails without it:* (a) the wearer cannot hide that a neuromodulation session is running (CLAUDE.md §4.7: stealth suppresses the indicators); (b) stealth hides a fault the wearer or a carer must see (CLAUDE.md §4.7, IFU-10, `NP-DT-001` DI-SAFE-09); (c) a person in radio range reads or sets a fact about the wearer (CLAUDE.md §23, §5.1), or a bit a later firmware defines is half-taken; (d) a fact about the person lands in a store whose class is not decided (CLAUDE.md §5.1, when in doubt UHDR), or a restart leaves the indicators dark for someone who did not set stealth. *Traced to:* CLAUDE.md §4.7, §5.1, §23; `REQ-FWHUB-81`; `NP-IFU-001` IFU-10; `NP-DT-001` DI-SAFE-09; `OI-PRIV-37` (NP-PRIV-ANALYSIS-004 M12). §5.5a. | *(in the text)* |
| `REQ-FWHUB-87` | **(Renumbered from a duplicate `REQ-FWHUB-65`, 2026-11-21.)** **(Rev 35)** A cervical VNS session whose cardiac baseline is valid requests the enable from the interlock **once**, and then waits for the safety MCU's grant without faulting; when the grant comes the session goes on to the ramp. *Fails without it:* every session faults one tick after its baseline completes (`abort_reason` `NP_CVNS_ERR_SESSION_ACTIVE`), grant or no grant, so cervical VNS never delivers. *Traced to:* `NP-FW-CVNS-001` §8.1 (the session workflow); reproduced by `NP-SIM-FW-001` `OI-SIMFW-22`, verified by `np_mod_cvns_tests`. | *(in the text)* |
| `REQ-FWHUB-88` | **(Rev 71) The photoparoxysmal halt is recorded in UHDR and in no SHDR record.** (a) No SHDR record's presence, count, length or content depends on the goggles' halt latch (`ppx_halt`): logging a visual record writes nothing to SHDR, with the halt set or clear, on every telemetry tick. (b) The halt is the last byte of every UHDR visual record (`0x16`: `session_ms` (4), `eye_open` (1), `ppx_halt` (1)), 1 when set and 0 when clear, so the record has one length whatever the halt. *Fails without it:* a record written only when a photoparoxysmal discharge was detected publishes that neurological event to NeurOne under the device token, and, repeated every second while the halt latches, the time since it (`CLAUDE.md` §5.1 rule 2; the same shape as the 2026-08-12 [fault-latch](GLOSSARY.md#fault-latch) cardiac oracle, §6.3). *Traced to:* `CLAUDE.md` §5.1 rules 1 and 2; `data-architecture-detail.md` §5.1 (photoparoxysmal halt row); `REQ-FWHUB-14`; `OI-PRIV-22` (NP-PRIV-ANALYSIS-004, Finding H2). **Built:** `np_session_log.c`, `NP_MOD_VISUAL` branch; `np_log_backend_tests` (`test_ppx_halt_writes_nothing_to_shdr`, `test_ppx_halt_is_a_byte_of_every_uhdr_visual_record`), which fail on the earlier code. | *(in the text)* |
| `REQ-FWHUB-89` | **SHDR holds nothing about a session but its count and whether it stopped early.** (a) The SHDR session-end record (`0x80`) is the device session count, the firmware version and the `stopped_early` byte, and no other field: two sessions that differ in duration, abort reason or the modalities that ran, and agree on `stopped_early`, write the same SHDR bytes apart from the count. (b) Session telemetry writes no SHDR record on a tick: EEG and zone-slot PBM telemetry are logged to UHDR only. (c) **(Rev 85; the principal, 2026-11-23, `OI-PRIV-22` (NP-PRIV-ANALYSIS-004))** `stopped_early` is one byte, 0 or 1, in every record. It is 1 if the session ended on any abort, if a channel's driver stopped it early (a cervical VNS fault, whatever its reason), or if the safety MCU withdrew a grant the hub still requested, whatever the cause; a grant dropped after the hub's own stop, or before the session began, does not count. No cause is written. *Fails without (c):* either the fleet cannot see stops that change the hardware's usage, or, written with its cause, SHDR says which wearer had a cardiac cutoff. *Fails without it:* NeurOne, which can re-derive the SHDR key (`NP-FW-NVRAM-001` §3.2), reads how long each session ran, which treatments it delivered and whether it ended on a seizure halt or a user stop, from every device, on write; and a per-tick record restores the duration by its count. *Traced to:* CLAUDE.md §5.1 (defining test, "when in doubt → UHDR"; rule 2 for (c)); `data-architecture-detail.md` §5.1 ("session timestamps and duration", "protocol parameters used" are UHDR; F9 for the PD ratio; the safety-interlock line and the session-end row for (c)); `OI-PRIV-21` (NP-PRIV-ANALYSIS-004 H1), GitHub #949; `OI-PRIV-22` (NP-PRIV-ANALYSIS-004 H2), GitHub #950 | `np_log_session_end()`, `np_log_telemetry()`, `np_runner_run()`, `np_safety_spi_take_grant_withdrawn()`; `np_log_backend_tests`, `np_runner_run_tests`, `np_safety_spi_tests` |
| `REQ-FWHUB-90` | **The device-serial replay guard fails closed.** `np_protocol_verify_and_parse()` refuses (a) with `NP_HUB_ERR_WRONG_DEVICE` a descriptor whose header serial differs from the helmet's own, and with `NP_HUB_ERR_SERIAL_UNKNOWN` (-44, reason 44 in the upload-check frame; the principal, 2026-11-24) (b) every descriptor when the helmet cannot read its own serial (`np_proto_hal_get_device_serial()` does not return `NP_HUB_OK`), and (c) every descriptor when the serial it reads is all zero. The shared core names reason 44 `serial_unknown` (`helmetCause`), and every app shows `PROTOCOL_MENU_REFUSED_SERIAL_UNKNOWN` for it. *Fails without it:* a helmet whose serial read fails, or whose serial was never provisioned, skips the guard and runs a validly-signed descriptor captured from any other helmet (§4.2: "without it, a validly-signed protocol captured from one headset would run on any headset"); and because all zero is what a compiler writes when it has no serial, a zero stored serial would accept every serial-less descriptor. *Traced to:* §4.2 (the serial is the cross-device replay control), `NP-PRIV-ANALYSIS-004` Finding M4, `OI-PRIV-31` (NP-PRIV-ANALYSIS-004). (a) was already met; (b) and (c) are the repair. *Built (2026-11-21):* `np_protocol_verify_and_parse`, `np_protocol_tests` (`test_serial_guard_fails_closed`). Same-device replay is not covered by this row: the one-time upload challenge covers it (`REQ-FWHUB-97`). | `np_protocol.c` (`np_protocol_verify_and_parse`); `np_protocol_tests`, `simulator/server/fw-bridge.test.js` |
| `REQ-FWHUB-91` | **No cervical VNS interlock trip reaches SHDR: not the cutoff, not the re-enable lifecycle, not a fault reason.** (a) A cervical VNS fault (`cvns_fault_cb`), whatever its reason (`HR_CHANGE`, `DATA_LOSS`, `WATCHDOG`, `IMPEDANCE`, `SAFETY_MCU`), writes no SHDR record, and sets the session-end record's cause-free `stopped_early` bit once, the same for every reason (`REQ-FWHUB-89` (c)). (b) No re-enable lifecycle event, the cutoff included, is written to SHDR. Codes `0xC1` to `0xC6` are retired and never reused. *Fails without it:* SHDR, which NeurOne holds linked to the device, records that the wearer had a cardiac event (`0xC1`, `HR_CHANGE`), or whether they resumed neck stimulation after one and how many skin-contact attempts it took. Those are facts about the person, not the device. *Traced to:* CLAUDE.md §5.1 (the defining test; when in doubt → UHDR); `data-architecture-detail.md` §5.1 (the safety-interlock line, narrowed by the principal, 2026-11-23, `OI-PRIV-22` (NP-PRIV-ANALYSIS-004); the re-enable lifecycle and cervical VNS summary rows); `OI-PRIV-28` (NP-PRIV-ANALYSIS-004 M1, GitHub #956); `OI-PRIV-22` (GitHub #950). *Built (2026-11-21, widened Rev 85):* `np_mod_cvns.c` `cvns_fault_cb()` calls `np_runner_note_early_stop()` and no SHDR sink; `log_cvns_event()` and `np_cvns_reenable_shdr_code()` are removed; `np_mod_cvns_tests` (`test_every_fault_reason_writes_nothing_to_shdr_and_notes_one_stop`); `scripts/check-redaction-shape.ts` lists no cervical VNS SHDR writer (`0xC7` was retired by `OI-PRIV-40`). | *(in the text)* |
| `REQ-FWHUB-92` | **(Rev 79) The cervical VNS impedance cross-validation still fails closed, and SHDR records it only as a safety-MCU refusal.** (a) When the hub's per-electrode measurement and the safety MCU's report diverge beyond `NP_CVNS_IMPEDANCE_CROSSVAL_KOHM`, the driver drives the library to FAULT, the session never reaches delivery and the unified enable is never requested. (b) It is handled exactly as a safety-MCU enable refusal is: since `REQ-FWHUB-91` (Rev 85) that is no SHDR record and one cause-free early-stop note (`REQ-FWHUB-89` (c)), the same for every cervical VNS fault; the retired code `0xC7` is never written or reused, and the event is not handled differently from a refusal. *Fails without it:* (a) stimulation is enabled on mismatched impedance sensing (`OI-CVNS-HUB-11`); (b) SHDR, which NeurOne holds linked to the device, records the result of a contact check that measures through the wearer, which the principal ruled UHDR, either by its own code or by being handled differently from a refusal (`CLAUDE.md` §5.1 rule 2). *Traced to:* `OI-CVNS-HUB-11`; `CLAUDE.md` §5.1; `data-architecture-detail.md` §5.1 (in-session electrode impedance check → UHDR, the principal, 2026-11-23, `OI-PRIV-40` (NP-PRIV-ANALYSIS-004)). *Built:* `cvns_impedance_crossval_fail()` and `cvns_fault_cb()` in `np_mod_cvns.c`; `np_mod_cvns_tests` (`test_hb_impedance_crossval_diverges`, `test_hb_impedance_crossval_boundary`, `test_hb_impedance_crossval_logs_as_refusal`). | *(in the text)* |
| `REQ-FWHUB-93` | **(Rev 86) Every module keeps running totals of its own wear, and SHDR gets them only as totals.** (a) Each module has one row, keyed by its UID when it reports one and otherwise by its slot and module type, holding sessions present, time present, sessions used, time used and fault counts per code. (b) A module fitted at a session's start counts one session present and the session's running time; a driven module counts one session used and its drive time on the session clock (a tile's dose ticks; an accessory's intervals from an accepted drive to its stop, a pause or the session end). (c) The totals are fixed-size replicated records, one per key kind (Rev 96; one record until then), each upserted once per session end and never appended, and nothing is written to the SHDR log for them. (d) An absent record starts every total at zero; a record that exists but cannot be read is never overwritten. (e) A fault logged against an accessory slot adds to that port's count for its code; a fault with no slot adds to no module. (f) **(Rev 89, `OI-NVRAM-20`)** Each row also holds mate cycles, ~~a tile's metered dose (`dose_accum`, mJ/cm² summed over its wavelengths)~~ *(removed Rev 96: no row holds any dose, because Config may hold nothing of UHDR class, `NP-FW-NVRAM-001` D-3, D-41)*, its throttle count (one for each session in which its thermal throttle tripped) and `fault_flags`, each a running total or a sticky bit: an accessory port whose occupant changes while the hub runs counts one mate and the boot scan's first look counts none (`NP-MOD-ID-001` MODID-4a rule 2); a module that closes a session unseated sets `fault_flags` bit 0 for good. (g) A row known to fall short carries `detail_lost`: a row that took another module's place in a full table, and a module whose contribution was dropped because the record could not be read, at the next commit that succeeds. (h) Each record has one fixed length. It is read at any version from 1 and any row length from its version-1 row to the most that fits (Rev 96: tiles 83 to 95 bytes in 12,288; ports 91 to 255 bytes in 4,849; was 64 to 83 in one record), with the version-1 fields at fixed offsets, and a rewrite carries every byte after them unchanged (zero in a row the rewrite creates). (i) The download's snapshot reports a table that could not be read as unknown, never as a table with no rows, and reading it changes nothing on the helmet. (j) **(Rev 96, `NP-FW-NVRAM-001` `OI-NVRAM-23`)** Each module keeps, per emitter drive channel, a running total of the time the channel was driven and a count of the sessions in which it was driven at all (not pulses): a tile per wavelength, from the dose ticks in which that channel was lit; an accessory port per channel its driver reports lit at an accepted drive, until the channel goes dark, the slot stops, a pause or the session end; no channel for a module whose channel map is not known. *Fails without it:* a module's warranty lifetime is unknown, fleet maintenance has no exposure or use to model, or (c) a per-session record reveals which modules a person used in each session (UHDR), or (d) a torn read restarts a module's lifetime at zero; (f) the row lacks the wear `NP-FW-NVRAM-001` §8.5 lists: insertions on contacts rated in cycles, the throttling the warranty and the opt-in fleet model need, and the dose total the person's app keeps (UHDR, never the fleet, and per wavelength once `NP-FW-NVRAM-001` `OI-NVRAM-23` is built: the principal, 2026-11-26, `NP-FW-NVRAM-001` §8.5); (g) the app's difference reads a restarted total as growth, or a dropped session as none, and nothing says so (`NP-FW-NVRAM-001` D-7, D-12); (h) a firmware update or a rollback makes the record unreadable, so every later session's totals are dropped, or a rewrite discards a newer firmware's totals (`NP-FW-NVRAM-001` RISK-NVRAM-01); (i) an unreadable table reaches Map 2 as zero and drives its totals backwards (D-7); (j) the wear of each emitter, which the principal ruled is kept per drive channel (how long it was driven, and how often it was switched on and off), is unknown, so fleet maintenance cannot model emitter ageing per emitter (`NP-FW-NVRAM-001` §8.5, D-38; the principal, 2026-11-26, `OI-NVRAM-25` (a)). *Traced to:* `CLAUDE.md` §5.1, §5.2; `data-architecture-detail.md` §5.1 (per-module running totals, the principal, 2026-11-24); `NP-FW-NVRAM-001` §8.5, §3.3.1.6, §6, §6.3, §7.2; `NP-MOD-ID-001` §5.3.1; §6.11. *Built:* `np_module_usage.c`, the runner's hooks (`np_session_runner.c`), `np_pst_usage()`, `np_pst_channel_usage()`, `np_pst_get_record()`, `np_mod_pbm_socket_lit_channels()`, `np_mod_intranasal_lit_channels()`, the registry's mate (`np_module_registry.c`), `NP_CFG_FILE_MODULE_USAGE`, `NP_CFG_FILE_MODULE_PORTS`; tests `np_module_usage_tests`, `np_runner_run_tests`, `np_module_registry_tests`, `np_cfg_store_tests`, `np_pbm_socket_telem_tests`, `np_mod_pbm_chlatch_tests`, `np_mod_intranasal_tests`. *Not built:* a tile's mate and `fault_flags` bit 0 have no caller until the inventory poll does (`OI-HEXMAP-02`); the goggles' channels (`NP-FW-NVRAM-001` `OI-NVRAM-31`); the fleet columns for (j) (`OI-NVRAM-30`). | *(in the text)* |
| `REQ-FWHUB-94` | **(Rev 100) The pairing table holds what ruling Q8 and §4.7.3 put in it, and trusts nothing it did not read.** (a) Each entry holds a role, admin or user, and the app's X25519 static public key; the admin entry also holds an Ed25519 signing public key and a user entry none; an add with an all-zero key, a signing key for a user, none for the admin, or another role is refused. (b) At most one entry is admin: a second admin is refused while one is paired. (c) A table of `NP_PAIRING_CAPACITY` (8) entries refuses a new app; an app already paired (the same X25519 key) re-pairs in place, its role and, for the admin, its signing key replaced, in no new slot. (d) The table is one replicated Config record and survives a reboot; an absent record is an empty table; a record that cannot be read, or fails a content check (version, count, reserved bytes, role, an all-zero or repeated key, a signing key on a user or none on the admin, two admins, a byte in an unused slot), leaves the table untrusted (no key matches, list and get-admin refuse, nothing is added or removed, the record is not overwritten) until a read succeeds. (e) A change is made only when the record read just before it holds the table the hub holds, and takes effect only after the store accepts it; otherwise no entry is trusted until the record is read again. (f) (Rev 146) The admin's Ed25519 signing key is never one of small order: an add with one, in any of the fourteen encodings (`np_ed25519_pubkey_is_small_order()`, `np_crypto.h`; the all-zero key is one), is refused as `NP_PAIRING_ERR_INVALID_ARG` and writes nothing, and a record that holds one fails the content check of (d). (g) (Rev 161, `OI-FWHUB-49`) Every entry holds its app's Ed25519 protocol-signing key, never one of small order (as (f)); no protocol key equals the admin's reset key or another entry's protocol key, and an add or a stored record that breaks any of these is refused; re-pairing an app replaces its protocol key. (h) The record is version 2 (97-byte slots); a version-1 record (65-byte slots, no protocol key) is refused as an unknown version, and no device can hold one, because no wire path ever added an entry. *Fails without it:* (a) the reset verifier has no owner key to check, or a zero key matches a zero `signer_key`; (b) two apps could each sign the owner's factory reset; (c) a full table silently displaces an app, or re-pairing leaves the old entry and the old admin key trusted; (d) a power cycle unpairs every app, or a damaged record is trusted, or is replaced by an empty table that lets anyone pair as admin; (e) a table that loaded empty while Config was unmounted is written over the owner's entry, or a write that half-landed is trusted as if it had not; (f) anyone can forge a factory reset or a new token under such a key (`REQ-FWHUB-76` (b)), so a helmet whose owner registered one, by a fault or on purpose, could be erased by anyone who reaches its link; (g) the hub has no key to verify an app's protocol against, or a leaked protocol key also resets the helmet, or one app's key signs as another; (h) a version-1 record is read as if its slots held a protocol key. *Traced to:* `docs/human-input/oi-simfw-71-secure-channel-design.md` §4.2, §7, §14 Q8 and its addendum (2026-11-26); §4.7.3, §4.7.4 step 4; `CLAUDE.md` §23; `NP-SOUP-LFS-001` §13 (`REQ-LFS-01`, the replicated policy); for (f), §4.7.4 steps 4 and 5 and `REQ-FWHUB-76` (b); for (g) and (h), the principal's ruling of 2026-12-09 (`OI-FWHUB-48`) and the user's of the same day (a separate protocol key, `OI-FWHUB-49`). *Built:* `np_pairing_table.c`, `NP_CFG_FILE_PAIRING`; tests `np_pairing_table_tests`. *Not built:* every caller of the add (pairing stage 2, `OI-SIMFW-71`). | §2.6 |
| `REQ-FWHUB-95` | **(Rev 100) Who may remove whom (ruling Q8).** (a) A requester that is not in the table removes nothing. (b) The admin may remove any entry, itself included. (c) A user may remove only itself. (d) Clear-all, the physical reset, removes every entry and writes an empty record, over a record that cannot be read too. *Fails without it:* (a) an app that never paired revokes the owner; (b) a lost or replaced phone cannot be revoked by the owner; (c) a patient on a clinic helmet revokes the clinic or another patient; (d) a helmet whose record is damaged, or whose owner lost the admin phone, can never be paired again. *Traced to:* `docs/human-input/oi-simfw-71-secure-channel-design.md` §7 (revoking, lost phone), §14 Q8; `CLAUDE.md` §5.1 (an erase is not a weakening). *Built:* `np_pairing_remove()`, `np_pairing_clear_all()`; tests `np_pairing_table_tests`. *Not built:* the authenticated session that names the requester, and the physical action that calls clear-all (§2.6). | §2.6 |
| `REQ-FWHUB-96` | **(Rev 100) The factory-reset verifier's owner key.** (a) `np_pairing_is_admin_signing_key()` is true only for the Ed25519 key in the admin entry of a trusted table, compared with no early exit; false with no admin, an untrusted table, a NULL or an all-zero key, or any other key (an X25519 key, another app's). (b) A re-paired or removed admin's old key no longer matches. (c) After a factory reset (R-7 zeroes Config, R-10 formats it) the table is empty and trusted, and the old admin key matches nothing. (d) (Rev 146) No key of small order matches, in any of the fourteen encodings: the table never holds one (`REQ-FWHUB-94` (f)), and the lookup refuses one itself. *Fails without it:* (a) a reset signed by any other key, or by none, passes §4.7.4 step 4, or the comparison's time tells an attacker how much of the owner's key they have; (b) a key that was replaced still erases the helmet (§4.7.3); (c) the previous owner can still sign a reset of a helmet that was sold or returned (§7, resale); (d) a reset signed under such a key, which anyone can forge (`REQ-FWHUB-76` (b)), passes step 4. *Traced to:* §4.7.3, §4.7.4 step 4; `docs/human-input/oi-priv-27-factory-reset-command.md` §13 Q9 A, Q10; `docs/human-input/oi-simfw-71-secure-channel-design.md` §7; `NP-FW-EMMC-002` §B.3 R-7, R-10; for (d), §4.7.4 step 4 and `REQ-FWHUB-76` (b). *Built:* `np_pairing_is_admin_signing_key()`; tests `np_pairing_table_tests`, `np_cfg_store_tests`. *Not built:* the reset verifier that calls it (§4.7). | §2.6 |
| `REQ-FWHUB-97` | **(Rev 107) A signed descriptor is accepted once: the hub issues a one-time upload challenge and refuses a descriptor that does not carry it.** (a) The hub publishes `UPLOAD_CHALLENGE` (0x0024) read-only with `NP_GATT_PROP_ENC`; each read draws 16 bytes from the TRNG seam and replaces any earlier challenge; a draw that fails or whose bytes are all the same issues none, discards the earlier one and answers `NP_ATT_APP_UNAVAILABLE`. (b) At most one challenge is outstanding; it is held in RAM only, and none is outstanding at boot. (c) Taking any blob from the transport mailbox consumes the outstanding challenge, inside the mailbox's critical section, whatever the blob's kind, size or outcome. (d) `np_protocol_verify_and_parse()` refuses, after the signature and the serial, a descriptor whose `upload_challenge` is not the challenge consumed when it was taken, and every descriptor when none was outstanding, with `NP_HUB_ERR_CHALLENGE` (-45, reason 45 in the upload-check frame); the shared core names reason 45 `challenge` (`helmetCause`) and every app shows `PROTOCOL_MENU_REFUSED_CHALLENGE` for it. (e) A disconnect discards the outstanding challenge. (f) The descriptor compiler writes the challenge it is given whole into the header's last 16 bytes and refuses one of any other length; the apps read `UPLOAD_CHALLENGE` on the link right before they compile and sign each upload, and send nothing without a 16-byte answer. (g) The check gates accepting an upload only: no repeat run of the stored protocol passes through it (not built: no repeat-run path exists). *Fails without it:* a copy of a protocol once signed for this helmet, captured from a bonded link or USB-C, is uploaded again in place of the one the wearer loaded and the helmet runs it, on its own once the repeat-run path exists (`RISK-HUB-05`, `NP-RISK-004`); without (c) a refused upload could be retried with the same challenge; without (g) the helmet could not run the stored protocol with no phone present, which the principal ruled it must. *Traced to:* the principal's decision of 2026-11-23, option A, and ruling §1a (`docs/human-input/oi-priv-31-protocol-freshness.md` §5); `NP-PRIV-ANALYSIS-004` Finding M4; `OI-PRIV-31`; the hazard control for `RISK-HUB-05`; the 16 bytes, `NIST SP 800-57 Part 1` (§4.7.1). *Built (2026-11-29):* (a) to (f); (g) is held by construction (the check is in `np_runner_load()`'s upload path only) and has no test because the repeat-run path does not exist. A USB-C CDC upload cannot read a challenge and is refused (§2.5). | `np_upload_challenge.c`, `np_transport.c` (`np_transport_take`), `np_protocol.c` (`np_protocol_verify_and_parse`), `np_gatt_server.c`; `np_gatt_server_tests`, `np_protocol_tests`, `np_runner_load_tests`, `common/npps-core/tests/compiler.rs`, `simulator/server/fw-bridge.test.js` |
| `REQ-FWHUB-98` | **(Rev 108, `NP-FW-NVRAM-001` `OI-NVRAM-28` (1)) The hub puts into an SHDR record only the fields the warranty owner's consent covers.** (a) A field of class never (`fault_flags` bit 0) is refused at every content level, inside the characterisation window or not. (b) A baseline field (sessions present, time present, sessions used, time used, faults per code, mate cycles, `detail_lost`) is admitted under general consent at every level. (c) An extended field (`throttle_count`, on-time and sessions per emitter channel, the 5 °F bands, `NP-MOD-ID-001` §7.2's per-socket fields) is admitted under general consent only when a content set at or below the owner's agreed version names it; until the §7.4 gate rules no set names one. (d) Otherwise an extended field is admitted only for a helmet within its characterisation window, and marked as the window's, so it is carried only with the window's markers (`REQ-SHDR-13`). (e) A record of the owner's level that is missing or of another format reads as the baseline. (f) A refused field is absent from the record, never sent as zero or as a placeholder. *Fails without it:* (a) a field the principal ruled never leaves the app reaches the fleet; (b) the predictive-maintenance baseline every owner agreed to is withheld; (c) content the gate adds is sent under a grant made for less, which `REQ-SHDR-12` (d) forbids and which the app cannot prevent because its uploader sends the hub's record as delivered (`REQ-SHDR-03` (c)); (d) the extended content flows past the window's end, against the firmware stop `NP-MOD-ID-001` §7.3 keeps for it, or reaches a table without the markers that make an unconsented row unstorable; (e) a corrupt record opens content no owner agreed to; (f) the fleet reads a withheld total as a module with no wear. *Traced to:* `NP-FW-NVRAM-001` §8.5, D-39 (the principal, 2026-11-26), D-42; `REQ-SHDR-12` (d); `REQ-SHDR-03` (c); `NP-MOD-ID-001` §7.3, §7.5; `CLAUDE.md` §5.1, §6.0; §6.11.1. *Built:* `np_shdr_content.c` (the classes, the content-set table, the decision); tests `np_shdr_content_tests`. *Not built:* (f) and the call itself, because the hub builds no fleet record (§2.5); the stored record of the owner's level and the encrypted path that writes it; the call that passes the window state, which is `np_accel_char_window_open()` on the helmet's enrolment record (the principal, 2026-12-01, `NP-FW-NVRAM-001` D-43: one opt-in and one window for all the extended content; the Config read of that record, `np_config_read_char_enrolment`, is still a platform trap, `OI-NVRAM-26` (i)). | *(in the text)* |
| `REQ-FWHUB-99` | **The hub tells the app when a helmet's characterisation window has ended, and says nothing else** (2026-11-29, `NP-FW-NVRAM-001` `OI-NVRAM-26`). (a) The `CHAR_WINDOW` characteristic (0x0023) reports ended exactly when the helmet's enrolment record verifies, is enrolled in the hub's current programme with a consent epoch of at least 1, and either has spent its record budget or the programme is built out (`NP_ACCEL_CHAR_WINDOW_ENABLED` 0); in every other case, a record that cannot be read included, it reports not ended. (b) The value is 3 bytes, the hub's programme id (little-endian `uint16`) and the state byte, and carries nothing else of the record (no epoch, no record count) and nothing of any user; a read writes nothing and keeps nothing in RAM; nothing in the field writes it. (c) It is read on an encrypted link only. *Fails without it:* (a) the warranty owner's prompt 1 never fires, because the window's end is decided only in firmware (`REQ-SHDR-12` (a)); an end reported in doubt cannot be taken back, since the helmet is never enrolled in that programme again (`REQ-SHDR-09` (b), `REQ-SHDR-12` (f)); (b) the signal reveals more than the SHDR path already allows, or a fact about a person (`CLAUDE.md` §5.1); (c) a transfer in the clear (`CLAUDE.md` §23, `REQ-FWHUB-81`). *Traced to:* `REQ-SHDR-12`; D-39 (`NP-FW-NVRAM-001`); `NP-FW-EMMC-002` §H.3.4; `NP-MOD-ID-001` §7.3; `CLAUDE.md` §5.1, §6.0, §23; §2.5. *Built:* `np_accel_char_window_ended()` (`firmware/shdr/src/np_accel_char_window.c`), `np_char_window.c`, the GATT row; the apps' read (`GattParser.parseCharWindow`, `NeurOneGattManager.characterisationWindow`, `CharacterisationWindowWiring`); tests `np_gatt_server_tests`, `CharacterisationWindowWiringTests`, `CharacterisationWindowTest`. *Not built:* the app's write of the enrolment record to the helmet, so no helmet's record is enrolled and no end is reported in the field yet (`OI-NVRAM-26`); the hub's call of `np_accel_shdr_process_session_gap()` after a session, which spends the budget (no hub source calls it yet); the Config read seam itself (`np_config_read_char_enrolment`, a platform trap until the Config driver is written). | *(in the text)* |
| `REQ-FWHUB-100` | **(Rev 104) The working-environment record counts powered time per temperature band, and nothing of it reaches Config before the demonstration.** (a) A reading in tenths of a degree Celsius maps to one of 31 bands by `NP-FW-NVRAM-001` §8.5.1: below −5 °F; 29 bands of 5 °F from −5 to 140 °F, each edge a multiple of 5 °F; 140 °F or above. (b) Each powered second the heartbeat sees counts once: into the band of that second's reading, or into the no-reading count when the sensor has none; the 32 counters add up to the seconds counted (saturation aside). (c) Each counter is a `uint32_t`, stored whole and added with saturation. (d) The totals are one replicated Config record of 132 B per helmet (`NP_CFG_FILE_WORK_ENV`), written whole after every 3,600 counted seconds and at the first poll after a session end, never appended. (e) The reader takes any version from 1 with this firmware's band layout, and the writer keeps the version it read; version 0, or another band count, lowest edge or width, is refused and never written over; an absent record starts at zero; one that cannot be read is never written over, and the seconds counted meanwhile are added once it can be. (f) While `NP_WENV_DEMONSTRATION_PASSED` is 0, nothing is read from or written to Config and no total is reported; the seconds stay in RAM. *Fails without it:* (a) a band edge moves off the 5 °F grid, so 95 °F and 140 °F, the ambient block and the hot survival limit, stop being edges and a reading in specification is counted as one outside it; (b) time is lost or counted twice, or a failed sensor reads as a hot room (its fail-safe value reads 110 °C), so the record no longer measures exposure; (c) a total wraps and a helmet's exposure restarts at zero; (d) an appended or per-session record makes a per-window series NeurOne can date, which D-18 keeps out of the fleet, or a power cut loses more than an hour; (e) a firmware update, a rollback or a torn read restarts the totals at zero or writes this firmware's bands over another layout (`NP-FW-NVRAM-001` §7.2, RISK-NVRAM-01); (f) a reading that may carry the wearer's body heat is disclosed to NeurOne at the write, because Config's key is one NeurOne can re-derive (`NP-FW-NVRAM-001` §3.2, D-3; `CLAUDE.md` §5.1 rule 1). *Traced to:* the principal's rulings of 2026-11-26 (`NP-FW-NVRAM-001` §8.5 ruling 5, D-38, D-39) and 2026-11-29 (`docs/human-input/oi-nvram-24-working-environment-sensor.md` §8, `docs/human-input/oi-nvram-24-environment-sensing-cost.md` §7); `NP-FW-NVRAM-001` §8.5.1 (the derived range, `NP-ENV-001` §2.1), §7.2, §3.2, D-3, D-18; `CLAUDE.md` §5.1 rules 1 and 2; `OI-UINT16-01`. The 5 °F width, the powered time base and the hour are the principal's or unjustified choices (UC-215, UC-218, UC-219). *Built:* `np_work_env.c`, `NP_CFG_FILE_WORK_ENV`, the heartbeat's poll (`np_hub_control_main.c`) and the runner's request at session end (`np_session_runner.c`); tests `np_work_env_tests`, `np_runner_run_tests`. *Not built:* the sensor's driver (`OI-NVRAM-24` (a)), the humidity record (`NP-FW-NVRAM-001` §8.5.1, waits on the part), the download and the fleet columns. | *(in the text)* |
| `REQ-FWHUB-101` | **(Rev 109) The reset blob is built and signed once, in the shared [Rust](GLOSSARY.md#rust) core, and checked against the hub's verifier through shared vectors.** (a) `common/npps-core` `reset_blob` writes §4.7.1's bytes exactly from a serial, a challenge, the signer's Ed25519 seed (or an external signer's signature over `signing_message`) and the entries, with `signer_key` the public key of the signing seed and the signature over every preceding byte. (b) It refuses to build what the hub always refuses and the owner never means: more than 24 entries, or one profile named twice. (c) `common/testdata/reset-blob-golden.json` holds one valid blob, one for a helmet with no profile and one invalid blob per refusal of §4.7.4 that a blob alone can cause, each with the status the hub must give; the core's test regenerates and compares it, and the hub's C test reads it and checks every status. *Fails without it:* (a) each app writes its own reset encoder and one disagrees with the hub, so a valid reset is refused or an unintended one is built (`CLAUDE.md` §22: cryptographic work once, in Rust); (b) an app signs a blob the hub is sure to refuse, after the owner has exported and confirmed; (c) the builder and the verifier drift apart and both their tests still pass. *Traced to:* §4.7.1, §4.7.3; `CLAUDE.md` §22; `OI-PRIV-27`. *Built (2026-11-29):* (a) to (c); no binding (JSON op, JNI, C ABI) exposes it yet, because the owner's screens that would call it are not built. | `common/npps-core/src/reset_blob.rs`; `common/npps-core` unit tests, `common/npps-core/tests/reset_blob.rs`, `np_reset_cmd_tests`, `np_sim_hub_run_tests` |
| `REQ-FWHUB-102` | **(Rev 109) The factory-reset command: the hub verifies the warranty owner's reset blob (§4.7.1) by §4.7.4, in that order, before anything is erased.** (a) `task_protocol_rx` sends a blob whose first four bytes are `NP_HUB_RESET_MAGIC` (`"NPHR"`, read as `NP_HUB_PROTO_MAGIC` is) to the reset verifier and every other blob to `np_runner_load()`; each verifier refuses the other's magic as `BAD_MAGIC` before anything else, and a reset never reaches the runner or the safety MCU. (b) Step 2: length ≥ 152, `version` = 1 (else `BAD_VERSION`), `request` = 0x01, `entry_count` ≤ 24 and length = 88 + 49 × `entry_count` + 64, else `INVALID_ARG`. (c) Step 3: the transport mailbox records which transport delivered each blob (`np_transport_feed()` takes a source; the GATT upload handler passes `BLE_ENCRYPTED` only on the one encrypted link; CDC passes `CDC`; a frame from two sources is `MIXED`), hands it over with the blob at the take, and the verifier refuses anything but `BLE_ENCRYPTED` with `NP_HUB_ERR_TRANSPORT_REFUSED` (-46, reason 46). (d) Step 4: `signer_key` must be the Ed25519 key in the admin pairing entry (`np_pairing_is_admin_signing_key()`) and must not be a paired app's protocol key (`np_pairing_is_proto_key()`), and an untrusted table refuses; else `NP_HUB_ERR_UNKNOWN_SIGNER` (-47, reason 47). (e) Step 5: the Ed25519 signature over every preceding byte verifies under `signer_key` with `np_proto_verify_signature()` (`REQ-FWHUB-76`), else `BAD_SIGNATURE`. (f) Step 6: the device-serial rule of `REQ-FWHUB-90`, unchanged and shared (`np_protocol_check_serial()`): `WRONG_DEVICE` or `SERIAL_UNKNOWN`. (g) Step 7: `challenge` equals the challenge the take consumed (`REQ-FWHUB-97` (c)), and one was outstanding, else `CHALLENGE`; the same blob written again is refused. (h) Step 8: the session lease is claimed (`np_lease_claim()`), else `SESSION_ACTIVE`; on acceptance it is never released, so no session loads before R-12; a refusal at step 9 or 10 releases it. (i) Step 9: the entries name every profile `np_uhdr_export_list()` returns, each exactly once, and no other; a list that cannot be read whole refuses too: `NP_HUB_ERR_PROFILE_SET` (-48, reason 48). (j) Step 10: each `0x01` entry's digest matches a receipt of an export completed on this link (`np_uhdr_export_receipt_matches()`), else `NP_HUB_ERR_EXPORT_UNCONFIRMED` (-49, reason 49); a `0x02` entry with a digest that is not all zero, or any other disposition, is `INVALID_ARG`. (k) A disconnect clears the export receipts (`np_gatt_on_disconnect()` calls `np_uhdr_export_receipts_clear()`). (l) The first check that fails, in the order 1 to 10, is the verdict; steps 1 to 5 read only the length, the header and the key, and nothing before step 9 reads the profile store. (m) Any refusal erases nothing and is published on `UPLOAD_CHECK` as a descriptor's is; acceptance is published, then `np_factory_reset_execute()` runs once (`NP-FW-EMMC-002` §B.3 R-3 to R-12); a wipe that returns a failure keeps the lease. (n) The shared core names reasons 46 to 49 `transport_refused`, `unknown_signer`, `profile_set` and `export_unconfirmed` (`helmetCause`), the apps' `HelmetRefusalCause` has each, and each has its message in all eleven locales (`FACTORY_RESET_REFUSED_*`). (o) (Rev 146) A blob whose `signer_key` is of small order is refused, whatever its signature: at step 4, because no admin entry holds one (`REQ-FWHUB-96` (d)), and at step 5 by `np_proto_verify_signature()` (`REQ-FWHUB-76` (b)) should a lookup ever match one; a reset under `01 00…00` signed by nobody (R = [1]B, S = 1) is `BAD_SIGNATURE` and erases nothing. *Fails without it:* without (a) a reset blob is refused as a malformed descriptor, or a descriptor reaches the wipe (§4.7.2); (b) a field whose length is not pinned is read past (§4.4's reason); (c) a reset carried over USB-C CDC, which has no encryption, erases the helmet (`CLAUDE.md` §23; brief §11 Q1: BLE only until USB-C carries payload encryption); (d) any paired app, a person's own included, or the protocol signing service resets the helmet (brief §8, §14 Q9, Q10; `NP-FW-EMMC-002` §B.2); (e) an altered or unsigned blob erases it; (f) a reset signed for one helmet erases another; (g) a recorded reset is replayed; (h) the wipe runs under a session, or a session loads between the check and R-4; (i) a profile created or imported after the owner read the list, which the owner never saw, is destroyed (§4.7.4 step 9); (j) the wipe runs after a selected export failed (brief §11 consequence 1); (k) an export on an earlier link counts; (l) a later check's answer hides an earlier refusal, or the profile store is read for a blob nobody authorised; (m) a refusal erases something, or the app never learns the outcome; (n) a refused reset shows a key or nothing (`CLAUDE.md` §17); (o) anyone erases a helmet whose admin key is of small order, because Monocypher accepts R = [1]B, S = 1 under it for every blob. *Traced to:* §4.7.1 to §4.7.5; the principal's rulings of 2026-11-23 (warranty owner only, every user listed, the wipe only after every selected export), 2026-11-24 (Q1 command form, BLE only, Q6 built with profiles) and 2026-11-26 (Q9 A, Q10 yes), `docs/human-input/oi-priv-27-factory-reset-command.md` §8, §11, §14, §15; `NP-FW-EMMC-002` §B.2, §B.3 R-1, R-2; `CLAUDE.md` §23; `NP-PRIV-ANALYSIS-004` Finding H7; `OI-PRIV-27`; for (o), `REQ-FWHUB-76` (b), `REQ-FWHUB-94` (f), `REQ-FWHUB-96` (d). *Built (2026-11-29):* all of (a) to (n); (o) built Rev 146. **No hub accepts a reset yet:** nothing on any wire fills the admin pairing entry (the `OI-SIMFW-71` secure channel is not built), so step 4 refuses every blob on a device; the owner's list, select, confirm and export screens and the export's wire command are not built. | `np_reset_cmd.c`, `np_transport.c`, `np_gatt_server.c`, `np_hub_control_main.c` (`task_protocol_rx`), `np_protocol.c` (`np_protocol_check_serial`); `np_reset_cmd_tests`, `np_gatt_server_tests`, `np_sim_hub_run_tests`, `common/npps-core/tests/library.rs`, `GattParserTests.kt` |
| `REQ-FWHUB-103` | **(Rev 115) A hold of the rear toggle clears the pairing table, and nothing else (§2.6; the user, 2026-12-01).** (a) A press read at every poll for `NP_PAIRING_RESET_HOLD_MS` (10 s) calls `np_pairing_clear_all()` once, and no other Config record is written. (b) Any released reading, or a poll with no reading, ends the hold, so a shorter or broken hold clears nothing; the hub binds `NP_REAR_TOGGLE_NONE`, which never has a reading, until a pin is named. (c) One clear per press: holding on clears nothing more until a released reading. (d) The reset is armed only once a released reading has been seen since boot; a toggle held or latched at power-on clears nothing. (e) A clear the store refuses leaves the table untrusted and is not retried until the next press. (f) The toggle is sampled on `task_protocol_rx`, the pairing table's one task, at least every `NP_PAIRING_RESET_POLL_MS` (100 ms) while it waits on the mailbox. *Fails without it:* a hub whose admin phone is lost, or that changes hands, can be re-paired only by a factory reset that erases every user's data, and a factory reset needs the admin's key, which is the thing lost (§4.7.4 step 4); without (d) a toggle latched on at power-on would clear the pairings at every boot; without (e) a half-landed write could be trusted; without (f) the table, which is not reentrant, would be changed from two tasks. *Traced to:* ruling Q8 ("a physical reset clears all", `docs/human-input/oi-simfw-71-secure-channel-design.md` §14) and the user's decision of 2026-12-01 that it is a pairing-only reset on a ~10 s hold of the rear toggle; `REQ-FWHUB-96` (fail closed); `np_pairing_table.h` (one task). *Built (2026-12-01):* all six parts, with no toggle bound; (f) by construction in `np_hub_control_main.c`, untested. | `np_pairing_reset.c`, `np_hub_control_main.c` (`task_protocol_rx`); `np_pairing_reset_tests` |
| `REQ-FWHUB-104` | **(Rev 125) The area the hub declares to the safety MCU for a fixed part (the BES/tACS pad, the auricular VNS clip, the cervical VNS collar, the HD-tDCS electrode) is the hardware profile's, for the version the descriptor was compiled for.** (a) The figures come from `firmware/common/include/np_hw_profiles.h`, generated by `scripts/sync-constants.ts` from `hardware/profiles/hw-v<N>.json`, in milli-cm² floored; no firmware file states one by hand. (b) The runner refuses at load, with `NP_HUB_ERR_NO_LAYOUT`, a helmet whose version has no profile, and leaves nothing behind. (c) A descriptor whose version has no profile that reaches `np_chan_decl_build()` anyway declares `NP_CHAN_DECL_AREA_UNKNOWN_MCM2` for every fixed part, never 0. *Fails without it:* the area the safety MCU divides by is a hand-written copy that nothing holds to the figure the app validated against, so the two drift apart unseen, and a second hardware version would be declared the first version's parts. *Traced to:* `OI-HWPROF-01` (1); `OI-CHARGE-07`; `REQ-NPPS-05`; DI-SAFE-01a | §5.4; `np_chan_decl_tests`, `np_runner_load_tests`; `sync-constants.ts --check` |
| `REQ-FWHUB-105` | **(Rev 126) The goggles' HAL makes no flicker the hub cannot see, and the MPE check judges the drive that is then commanded (§8.6; the principal, 2026-12-08, `OI-FWHUB-45`).** (a) A duty is realised as LED current, never as switching, so every drive period and every EMDR flash carries steady light at the level the duty sets (Rev 133, the principal, 2026-12-09, `OI-FWHUB-47`; switching at 1,250 Hz or more was allowed at Rev 126 and at 3,000 Hz or more at Rev 127). (b) `np_mod_visual_hal_emdr_set()` receives each flash's zone mask, wavelength and duty as the descriptor carries them, and each lens flashes the zones of the mask that are its own. (c) `cadence_dhz` is one full left-right cycle per period: each lens flashes once a cycle and the field twice. (d) `np_mod_visual_control()` builds one `np_mod_visual_drive_t` holding the whole commanded drive, passes it to `np_mod_visual_hal_mpe_check()` before any LED or EMDR call, and gives those calls its fields and nothing else; a drive the check refuses is never configured. *Fails without it:* without (a) a HAL that dimmed by switching at 1 to 65 Hz, or by switching that beat with the drive into that range, would drive the photic zone with no detector armed and unseen by `REQ-FWHUB-65`, which reads only `freq_hz` and the cadence, and a HAL that dimmed by switching at any rate tested up to 11 kHz would put a phantom array in front of the wearer's eyes; without (b) an EMDR flash's light is the HAL's choice and neither the protocol nor the MPE check knows it; without (c) `REQ-FWHUB-65` (b) would count a flash rate other than the one the field sees; without (d) the MPE check, called with no argument before the drive existed, approved a drive it had not seen. *Traced to:* `REQ-FWHUB-65` (the photic-zone hazard control while `OI-FWHUB-29` is open); the phantom-array studies (Kang et al. 2023, *Scientific Reports* 13:11576, doi:10.1038/s41598-023-38477-z; Brown et al. 2019, *Lighting Research & Technology* 52(3):371–376, doi:10.1177/1477153519852391; Roberts and Wilkins 2013, *Lighting Research & Technology* 45(1):124–132, doi:10.1177/1477153512436367; the first two read in full (Brown et al. from the accepted manuscript, Rev 137), the third as an abstract), chosen by the principal, 2026-12-09, `OI-FWHUB-47`; IEC 62471 and CLAUDE.md §3 (the MPE ceiling); the principal's decisions of 2026-12-08 (`OI-FWHUB-45`). *Built (2026-12-08):* (b) and (d) in the driver, with the signatures in `np_sw02_platform_hal.h`; (a) and (c) bind a device HAL, which does not exist (every goggle call traps in `np_platform_stub.c`), so they are untested. | `np_sw02_platform_hal.h`, `np_mod_visual.c`; `np_mod_visual_tests` |
| `REQ-FWHUB-106` | **(Rev 134; the principal, 2026-12-09) The runner refuses at load a protocol whose tDCS command carries a pad area other than the hardware profile's, for the descriptor's version.** (a) Every tDCS command's `electrode_area_mcm2` must equal the profile's `tes_pad_area_mcm2` (`TES_PAD_AREA_CM2` in milli-cm², floored, the figure the shared core compiles in); one that differs, larger or smaller, refuses the whole protocol with `NP_HUB_ERR_HW_PROFILE_MISMATCH` (-51), reason 51 in the upload-check frame, and leaves nothing behind (no lease, no descriptor, nothing asked of the safety MCU). (b) The check runs after the profile admission (`REQ-FWHUB-104` (b)), so a version with no profile is the no-layout refusal, not a mismatch. (c) The apps name reason 51 with a cause of its own, `hw_profile_mismatch`, whose message tells the person to update the app and the helmet's software. *Fails without it:* The tDCS area is the one fixed-part figure that travels in the descriptor, and the safety MCU derives the tDCS charge budget from it. A descriptor compiled against another copy of the profile (an app and a helmet built from different profiles) would be enforced at its own figure, and a larger area is a looser budget than the pad allows, the permissive direction `NP-ART-001` §3 warns of. A smaller one is a stimulus the author did not get. Nothing in the protocol fixes it, because the area is not a protocol field (`NP-NPPS-REF-001` `REQ-NPPS-05`). *Traced to:* `OI-HWPROF-01` (1); `OI-CHARGE-04`, `OI-CHARGE-07`, `OI-ART-11`; CLAUDE.md §3 (charge ceilings). | §5.4; `np_chan_decl.c`, `np_session_runner.c`; `np_chan_decl_tests`, `np_runner_load_tests` |
| `REQ-FWHUB-107` | **(Rev 135; the user, 2026-12-09; carried in a record since Rev 145, the user, 2026-12-11, `OI-SIMFW-72`) Once the `OI-SIMFW-71` secure channel is built, an `ACTIVE_USER` (0x0016) write is accepted only from an app in the pairing table, carried in a record of a session that app's handshake authenticated.** (a) A write carried in a record of a live session whose initiator is in a trusted pairing table, in either role (admin or user), is accepted under today's rules (4 bytes, neither reserved value, forwarded between sessions). (b) Any other write is refused and changes nothing: a bare ATT write to 0x0016, whether or not a session is live on the link, with ATT Insufficient Authentication (0x05, Bluetooth Core Specification Vol 3 Part F §3.4.1.1), and a record whose session has ended or whose pairing table is untrusted (`REQ-FWHUB-94`); no tag reaches `np_hub_set_active_user()`, so the safety MCU keeps whoever it last knew. (c) There is no fallback to link encryption alone, in a release, a test mode or a bench mode, once (a) is built (protection only goes up, CLAUDE.md §23). (d) Until the session exists this requirement is not met and the write keeps link encryption only (§2.5); nothing on the wire stands in for it. *Fails without it:* any central that can encrypt the link names any tag. Naming a tag that has never been named lets a person whose cervical VNS is withheld under their own tag past that hold, with neither of the app's two warnings, which are `NP-RISK-002` hazard 25-c's control C6; and naming a person's tag reads their fault records (`CVNS_FAULT_STATUS`). The per-helmet tag (`NP-SW-FAULTMSG-001` `REQ-FAULTMSG-01`) makes a person's tag unguessable, so the second is mostly closed; the first is not, because any fresh value is unblocked. And were a bare write taken because a session is live on the link, a man in the middle of a Just Works pairing would relay the handshake, which it cannot read, and add its own write. *Traced to:* `OI-PRIV-29` (NP-PRIV-ANALYSIS-004) and its Safety brief (`docs/human-input/oi-priv-29-active-user-tag-safety.md` §4, option D); `NP-RISK-002` 25-c; CLAUDE.md §5.1, §23; `OI-SIMFW-71` design §4.3 (the session); the record, `OI-SIMFW-72` (the user, 2026-12-11; `docs/human-input/oi-simfw-71-secure-channel-design.md` §15.3). Whether 25-c holds without device-side enforcement is still Safety's question (the brief's Q1). | §2.5, §2.6; not built (waits for `OI-SIMFW-71` stage 3) |
| `REQ-FWHUB-108` | **(Rev 161; the principal and the user, 2026-12-09, `OI-FWHUB-48`, `OI-FWHUB-49`) The safety MCU trusts a protocol key only if it holds it in its own list, and adds one only in a window its own action input opened.** (a) The list is kept in the MCU's own flash, in two pages each holding a whole snapshot with its CRC written last; it is trusted only after a load found a valid snapshot or two erased pages, and a load that finds neither, or a write that fails, leaves it untrusted: no key matches, and only CLEAR changes it. (b) A rising edge on the MCU's own action input opens an enrolment window of `NP_PROTO_KEY_ENROL_WINDOW_MS`; ENROL is accepted only while it is open, and the window closes at the first key accepted or at its end; an action held from power-on opens nothing. (c) REMOVE and CLEAR are accepted with no action. (d) Every change is accepted only while no session is active and no line is granted. (e) The session signature is verified once, with the key the frame names, and only if that key is in a trusted list: an empty list faults as `UNPROV`, a list not trusted as `KEY_CRC`, a key not held as `SIG_FAIL`. (f) Before every verification the RAM copy of the list is checked against its CRC, and a mismatch makes it untrusted. (g) The MCU reports the window, the trust, the count and the last command's result in the key report of the heartbeat reply. (h) Until EE names the action input's pin, the STM32G071 platform reads the action as absent, so no key is enrolled on a device. *Fails without it:* (a) a power loss during a change loses every key, or a damaged list is trusted; (b) a misbehaving hub enrols its own key at any time, and the MCU's check reduces to the hub's (constraint 2 of the ruling); (c) an unpaired app's key stays trusted by the MCU; (d) a flash write stalls the MCU during stimulation; (e) the MCU verifies with a key nobody enrolled, or runs a session with none; (f) a RAM upset changes the trusted key unseen (FMEA-M07-02); (g) the pairing flow cannot tell whether the MCU took the key; (h) a floating input enrols keys. *Traced to:* §7.3; `docs/human-input/oi-fwhub-48-protocol-signing-keys.md` §7 Q3; `NP-FMEA-001` FMEA-M07-02; `CLAUDE.md` §4.2. *Built:* `np_proto_keys.c`, `np_session_sig.c`, `np_hal_proto_key.c`, `np_hal_nv.c`; tests `np_proto_keys_tests`, `np_hal_platform_tests`, `np_sim_hub_run_tests`. | §7.3 |
| `REQ-FWHUB-109` | **(Rev 161; `OI-FWHUB-49`) The hub frames the MCU's protocol-key command and reads its key report as it does the other frames.** (a) `np_safety_spi_send_proto_key` sends the 40-byte `np_safety_proto_key_cmd_t` (op, key, checksum over bytes 0 to 37) and refuses, before sending, an unknown op, an all-zero or missing key with ENROL or REMOVE, and a key with CLEAR. (b) The key report is read only when its magic and checksum hold and its count is in range; a beat without one, or a corrupt reply, reads as no report. *Fails without it:* (a) the MCU misparses the command, or is sent one it must refuse; (b) a stray window byte is read as a key count or a result. *Traced to:* §7.3; `REQ-FWHUB-50`. *Built:* `np_safety_spi.c`; tests `np_safety_spi_tests`. *Not built:* every production caller (pairing stage 2, a removal, the physical reset; `OI-SIMFW-71`). | §7.3 |
| `REQ-FWHUB-110` | RETIRED (Rev 168; the user's ruling of 2026-12-29 on `OI-PRIV-119` Q3, T1): the registry no longer holds a token (`REQ-WARR-18`), so nothing refuses one, and the token is renewed at a change of hands by the transfer secret's commit (`REQ-FWHUB-146`); the command, its code and its tests are removed, and its magic `NPHT` is kept defined so no later blob kind takes it (§4.8). Retained as written: **(Rev 140) The new-token command: the hub replaces the warranty token only on a token blob (§4.8.1) that the admin pairing signed and that names the token the helmet holds, verified by §4.8.4 in that order, and fails closed.** (a) `task_protocol_rx` sends a blob whose first four bytes are `NP_HUB_TOKEN_MAGIC` (`"NPHT"`) to the new-token handler, a reset blob to the reset verifier and every other blob to `np_runner_load()`; each verifier refuses the others' magics as `BAD_MAGIC` first. (b) A blob shorter than 184 bytes, with a `request` other than 0x01, a non-zero `reserved` byte or a length other than 184 is `INVALID_ARG`, and a `version` other than 1 is `BAD_VERSION`; a token blob relabelled as a reset, or bytes signed as a reset relabelled as a token blob, are refused and erase or replace nothing. (c) A blob the mailbox did not record as delivered over the encrypted BLE link is `TRANSPORT_REFUSED`. (d) In this order: a `signer_key` that is not the admin pairing's Ed25519 key, or is a paired app's protocol key, or any key while the pairing table is not trusted, is `UNKNOWN_SIGNER`; a signature that does not verify is `BAD_SIGNATURE`; the serial is checked by `REQ-FWHUB-90`'s rule; a challenge other than the one the take consumed, or none, is `CHALLENGE`, so the same blob is accepted at most once. (e) A blob whose `old_token` is not the helmet's stored token, or sent to a helmet with no token, is `TOKEN_MISMATCH` (-52, reason 52), and nothing is provisioned; a stored token that cannot be read, or that fails §A.3's content checks, refuses with the store's status (`STORE_IO`, `STORE_INTEGRITY`) and nothing is written. (f) A TRNG draw that fails, whose bytes are all the same, or that equals the old token is `GENERIC` and nothing is written; otherwise the hub writes the §A.2 record of the new token (the session count, zero reserved bytes) to `NP_CFG_FILE_WARRANTY_TOKEN` and to no other record, and every later `WARRANTY_TOKEN` read returns the new token. (g) A write that fails returns its status after writing the old record back once and dropping the RAM copy, so a write that failed after copy A landed leaves the old token when the write back succeeds, and the next read answers from the store in every case; the token's read and replacement each hold the module's lock across their whole store access. (h) The verdict is published on `UPLOAD_CHECK` after the write: `ACCEPTED` only when the new token was written, otherwise `REFUSED` with the status as its reason. *Fails without it:* (a) a token blob reaches the runner or the wipe, or a descriptor reaches the token's replacement; (b) an unpinned byte, or a signature made for one admin-signed kind accepted as the other, so an owner's new-token command erases the helmet or a reset gives it a new token; (c) a command over USB-C CDC, which has no encryption (`CLAUDE.md` §23); (d) any paired app, a person's own included, changes the warranty owner's link to the registry, or a recorded command is replayed; (e) a command whose verdict was lost and that is sent again replaces a token the app already registered, orphaning that registration, or a token that cannot be read is overwritten, the harm `NP-FW-EMMC-002` §A.3 forbids; (f) a stuck TRNG gives many helmets one token, or a command changes Config beyond the token; (g) the hub reports a token its store does not hold, so the app registers a token the helmet loses at the next boot, or a read and a replacement on two tasks interleave; (h) the app registers a token that was never written. *Traced to:* §4.8; `NP-FW-EMMC-002` §A.2, §A.3, §A.4a (3); `REQ-WARR-08`; `OI-PRIV-108`; the user's ruling of 2026-12-09 on `OI-PRIV-104` Q3. *Built (2026-12-10):* (a) to (h); unreachable on a device until the `OI-SIMFW-71` channel fills the admin entry. | `np_token_cmd.c`, `np_warranty_token.c` (`np_warranty_token_replace`), `np_hub_control_main.c` (`task_protocol_rx`, the token's lock); `np_token_cmd_tests`; removed Rev 168 |
| `REQ-FWHUB-111` | RETIRED (Rev 168; the user's ruling of 2026-12-29 on `OI-PRIV-119` Q3, T1): the registry no longer holds a token (`REQ-WARR-18`), so nothing refuses one, and the token is renewed at a change of hands by the transfer secret's commit (`REQ-FWHUB-146`); the command, its code and its tests are removed, and its magic `NPHT` is kept defined so no later blob kind takes it (§4.8). Retained as written: **(Rev 140) The token blob is built and signed once, in the shared Rust core, and checked against the hub's verifier through shared vectors.** (a) `common/npps-core` `token_blob` writes §4.8.1's 184 bytes exactly from a serial, a challenge, the signer's Ed25519 seed (or an external signer's signature over `signing_message`) and the token to replace, with `signer_key` the public key of the signing seed and the signature over every preceding byte. (b) It refuses to name a token whose bytes are all the same, which the hub never holds (`NP-FW-EMMC-002` §A.3), and to assemble a signature of the wrong length. (c) `common/testdata/token-blob-golden.json` holds one valid blob and one invalid blob per refusal of §4.8.4 that a blob alone can cause, each with the status the hub must give; the core's test regenerates and compares it, and the hub's C test reads it and checks every status. *Fails without it:* (a) each app writes its own encoder and one disagrees with the hub, so the owner's command is refused or names the wrong token (`CLAUDE.md` §22: cryptographic work once, in Rust); (b) an app signs a command the hub is sure to refuse; (c) the builder and the verifier drift apart and both their tests still pass. *Traced to:* §4.8.1, §4.7.3; `CLAUDE.md` §22; `OI-PRIV-108`. *Built (2026-12-10):* (a) to (c); no binding (JSON op, JNI, C ABI) exposes it yet, because the app's offer that would call it is not built. | `common/npps-core/src/token_blob.rs`; `common/npps-core/tests/token_blob.rs`, `np_token_cmd_tests`; removed Rev 168 |
| `REQ-FWHUB-120` | **(Rev 141) An EEG or qEEG command whose notch is not a value the wire names is refused, at load and at dispatch, and never stored (`OI-FWHUB-52` (3)).** (a) An 8-channel EEG command whose `notch` is above `NP_EEG_NOTCH_MAINS` (3), the highest of the four values `np_hub_config.h` names (none, 50 Hz, 60 Hz and the mains the helmet measures), is refused by `np_mod_eeg_control()` with `NP_HUB_ERR_INVALID_ARG` before any state or register changes: nothing is stored, no channel register is written, acquisition is not started, and an acquisition already running is left as it was. (b) `np_runner_load()` refuses a protocol that holds such a command, whole, with `NP_HUB_ERR_OUTSIDE_LIMIT` (reason 40), and leaves nothing behind, as for every refusal of `REQ-FWHUB-78` (g). (c) A 21-channel qEEG command whose `notch` is above `NP_EEG_NOTCH_MAINS` is refused at load in the same way. Its driver is a stub that detects nothing, so the registry hands it no command at dispatch; when it is built, its `control()` calls the same predicate first (`REQ-FWHUB-78` (i)). (d) Each of the four named values, `NP_EEG_NOTCH_MAINS` included, is accepted on both blocks. One predicate, `np_cmd_limits_check()`, makes every refusal of (a) to (c), so load and dispatch cannot disagree. *Fails without it:* a notch byte nobody defined is stored as authored and, once the digital notch of `OI-FWHUB-52` (2) is built, read as a filter nobody chose, or as none, with no word to anyone, while the record says the authored protocol ran. *Traced to:* `NP-NPPS-REF-001` `REQ-NPPS-48` (the compiler writes `NP_EEG_NOTCH_MAINS` on every EEG and qEEG block, so the wire names four values and the compiler uses one); the principal, 2026-12-09 (`OI-NPPS-EEG-01`: the helmet measures the mains); `REQ-FWHUB-78` (h) (the precedent: a code the wire definition does not give is refused, not stored); CLAUDE.md §3 (refuse, never reshape). *Built (2026-12-11):* (a) to (d). The measurement and the filter are not (`OI-FWHUB-52` (1), (2)). | `np_cmd_limits.h`, `np_mod_eeg.c`; `np_mod_eeg_tests` (a, d), `np_runner_load_tests` (b, c, d) |
| `REQ-FWHUB-121` | **(Rev 152) Each UHDR session is named by a random 128-bit ID the hub draws when it admits the session's protocol, never by the device session count (`OI-PRIV-41` Q1, the principal, 2026-11-23).** (a) `np_log_session_draw_id()` draws 16 bytes (`NP_LOG_UHDR_SESSION_ID_LEN`) from the hub's TRNG seam, `np_warranty_hal_trng_generate()` (on target the RT1062 TRNG every TRNG seam reads, `np_platform_trng.c`), when `np_runner_load()` admits the protocol (`REQ-FWHUB-124` (a)), and `np_log_session_start()` names the session's UHDR file `/uhdr/sessions/<id>`, the ID as 32 lowercase hex digits (`np_log_uhdr_session_name()`). The device session count still increments and is saved before the file is created (`OI-LFS-12`, `REQ-FWHUB-123`), and it goes to SHDR only (`REQ-FWHUB-89`): no UHDR file name or record carries it. (b) A name that already exists is never reopened: the logger draws again, up to `NP_LOG_SESSION_PROBE_MAX` times. (c) A draw that fails, or whose 16 bytes are all one value (what a stuck or unclocked source reads), names nothing, and no other name stands in for the random one: the session is refused (`REQ-FWHUB-124`). (d) The ID is held in RAM until the next session starts (`np_log_session_uhdr_id()`), so a fault reported after the session's end still names it; a refused session starts nothing, so the last session's ID stays. The ID is never written to SHDR. (e) The firmware twin names its files the same way (`np_sim_storage.c`). (f) A drawn ID whose file cannot be created for another reason (UHDR not mounted, full, an I/O error) still names the session, though no file has it: it joins to nothing, and a cervical fault in the session is still recorded under it (`REQ-FWHUB-122` (a); the principal, 2026-12-11). An ID that named an existing file on every try is another session's, and is never kept. The length is derived, not chosen: two of a billion sessions share a 128-bit random ID with a chance under 10⁻²⁰ (the birthday bound, n²/2¹²⁹), so IDs drawn on different helmets do not collide; it is also the length of the sealed file's random ID (`NP-FW-EMMC-002` §C.8, `NP_UHDR_FILE_ID_LEN`). *Fails without it:* a disclosed UHDR session joins exactly to the helmet's SHDR history by the count both carry, and one person's sessions on two helmets share numbers. *Traced to:* `CLAUDE.md` §5.1; `docs/reference/data-architecture-detail.md` §5.1, "UHDR session identity"; `docs/human-input/oi-priv-41-session-ordinal-and-cardiac-cause.md` §Ruling Q1. *Built (2026-12-14):* (a) to (f). | `np_session_log.c`, `np_log_backend.c`, `np_sim_storage.c`; `np_log_backend_tests` (a, b, c, d, f), `np_sim_hub_run_tests` (a, e) |
| `REQ-FWHUB-122` | **(Rev 152) The cervical fault summary names each record's session by the session's UHDR ID, never by the device session count (`OI-PRIV-41` Q1).** (a) When a cervical session stops on a fault, the cervical module records it under the ID the logger holds for the session (`np_log_session_uhdr_id()`). The ID names the session even when its UHDR file could not be created (`REQ-FWHUB-121` (f)). A session whose ID could not be drawn does not run (`REQ-FWHUB-124`), so a cervical session always has an ID to name; were none held, the fault would add no record: what is lost is the explanation, not the control, since the safety MCU still holds any cutoff and the frame's flags still report it. (b) `np_cvfs_record_fault()` refuses a NULL ID, or one whose 16 bytes are all one value, and stores nothing. (c) The `CVNS_FAULT_STATUS` frame is version 3: per record, oldest first, the 16-byte ID, the fault kind, the pad-side mask and two reserved zero bytes, 20 bytes, so four records make an 84-byte frame. The wire constants are generated from `common/npps/constants.json` (`CvfsWire`), which the apps' parser reads too. (d) The stored blob is version 2, each entry holding the ID; a version 1 blob, which held the count, is discarded like any blob that does not read, so the list starts empty, and a stored ID of one repeated byte discards the blob. (e) `NP_GATT_VALUE_MAX` is 84, so the GATT server holds, notifies and serves the whole four-record frame; it is above the default ATT_MTU, as the 36-byte frame before it was, so a notification goes whole or not at all and the app reads the value on connect. *Fails without it:* a disclosed fault record joins to SHDR by the count, and the app cannot number a person's sessions across helmets (`NP-SW-001` `REQ-SW03-83`). *Traced to:* as `REQ-FWHUB-121`; `NP-SW-FAULTMSG-001` §9.6; `REQ-FWHUB-55`. *Built (2026-12-14):* (a) to (e). | `np_mod_cvns.c`, `np_cvns_fault_summary.c`/`.h`, `np_gatt_server.h`, `constants.json`; `np_mod_cvns_tests` (a), `np_log_backend_tests` (a: a session whose file failed), `np_cvns_fault_summary_tests` (b, c, d), `np_gatt_server_tests` (e) |
| `REQ-FWHUB-123` | **(Rev 152) No session count is used twice: the hub saves each new count twice, and bring-up starts from the larger saved value (`OI-PRIV-41` point 9; the principal, 2026-12-11).** (a) At session start, before anything of the session is written, `np_log_session_start()` saves the new count to Config (`np_session_count_commit()`, `OI-LFS-12`) and to a copy beside the SHDR log (`np_log_backend_count_save()`: `/shdr.cnt` on the SHDR partition, 4 bytes little-endian, replaced whole). (b) `np_log_init()` starts from the larger of the Config record (0 when absent or unreadable) and the copy (nothing when it cannot be read), so a Config commit that failed before a restart, or a lost Config record, brings no count back; a count is used twice only if both saves of it are lost. (c) A save that fails does not stop the session: an SHDR `COUNT_UNSAVED` record (`0x89`: the count, and which save failed, bit 0 Config, bit 1 the copy) follows the `SESSION_OPEN` marker and is made durable with it; it carries nothing about the person or the session. (d) After the boot check refuses SHDR (`np_log_backend_refuse()`), the copy is neither read nor written. (e) The firmware twin keeps the copy the same way, in a file of its own beside its SHDR log (`np_sim_storage.c`), opened and closed within each call, so no file has two handles (`OI-LFS-06`). *Fails without it:* the count stopped naming the UHDR file (`REQ-FWHUB-121`), and with it went the file-name guard that stepped a count past one already used. After a failed commit and a restart, or a lost Config record, two sessions carry one count: the `0x86` open and `0x80` end records pair across them (`REQ-FWHUB-40`, `OI-FMEA-09`), a session that did not end cleanly looks clean, and every SHDR record keyed by the count is misattributed. *Traced to:* `REQ-FWHUB-40`; `OI-FMEA-09`; `NP-SOUP-LFS-001` §13.13; `docs/reference/data-architecture-detail.md` §5.1. *Built (2026-12-14):* (a) to (e). | `np_session_log.c`, `np_log_backend.c`, `np_sim_storage.c`, `np_platform_stub.c`; `np_log_backend_tests` (a, b, c, d), `np_sim_hub_run_tests` (e) |
| `REQ-FWHUB-124` | **(Rev 152) A session whose UHDR ID cannot be drawn is refused, and so is every later session until the hub restarts (`OI-PRIV-41` point 10; the principal, 2026-12-12).** (a) `np_runner_load()` draws the session's ID (`np_log_session_draw_id()`, `REQ-FWHUB-121` (a)) as its last check, after the limits. A draw that fails or is degenerate (`REQ-FWHUB-121` (c)) refuses the protocol with `NP_HUB_ERR_NO_SESSION_ID` (-53), reason 53 in the upload-check frame, and leaves nothing behind: no lease, no descriptor, nothing asked of the safety MCU. A protocol refused before the draw draws nothing. (b) A session that reaches its start without an ID (its name was in use and a fresh draw failed, or every try named an existing file) is refused there. `np_log_session_start()` returns the status and writes no record. A refusal before the count is saved counts nothing; one after a name in use comes after the count was saved, so that count names no session and no `SESSION_OPEN` marks it. `np_runner_run()` then ends the session before any signature, declaration or enable goes to the safety MCU and before any command: it drops every enable, wipes the protocol (`REQ-FWHUB-84`), shows the app the fault state (`SWR-SS-07`), releases the lease, and returns the status, which lights the fault indicator. (c) The refusal holds until the hub restarts. Once a draw has failed, `np_runner_load()` refuses every protocol with the same status first, straight after the boot refusal (`NP_HUB_ERR_BOOT_REFUSED`) and before the lease is claimed, and no draw is tried; only `np_log_init()`, at boot, clears it. A source that failed is not trusted again before a restart, whatever a later draw would give; the TRNG's own failures also hold until reset (`NP-SW-001` `REQ-SW02-20`). The apps name the refusal `no_session_id` and tell the person to restart the helmet (`NP-SW-001` `SWR-UP-02`). *Fails without it:* a session runs with no UHDR record. The person loses their record of it, the commanded-dose record included (`OI-FMEA-09`), and a cervical fault in it adds nothing to the summary that the app's cervical restart block reads (`REQ-FWHUB-122` (a), `NP-SW-001` `REQ-SW03-83`). *Traced to:* `CLAUDE.md` §5.1; `OI-PRIV-41` point 10 (the principal's ruling, 2026-12-12, GitHub #1400); the same TRNG failure already refuses every upload, since no upload challenge can be issued (`np_upload_challenge_issue()`, `REQ-FWHUB-97`). *Built (2026-12-14):* (a) to (c). | `np_session_log.c`, `np_session_runner.c`, `np_hub_types.h`; `np_runner_load_tests` (a, c), `np_log_backend_tests` (a, b, c), `np_runner_run_tests` (b) |
| `REQ-FWHUB-125` | **(Rev 155) The SHDR fleet record the hub writes is exactly §6.12's wire format (`OI-FLEET-02`).** (a) The header is `NPSR`, format 2, schema `K`, the section count and a zero byte; a section is the table's number, a 16-bit row count and its rows; a row is its field count and its fields, each a column number and a value; zero bytes follow the last section (`REQ-FWHUB-152`). (b) Values are encoded by the column's schema type: integers big-endian two's complement, a string as a length byte and its bytes, a date as a 16-bit year and a month. (c) Sections are in ascending table number, the first is `devices` with exactly one row, and columns are in ascending number. (d) The record carries no token, no row id and no month: the writer has no number for any of them. (e) The records in `common/testdata/shdr-record-golden.json` are exactly what `np_shdr_record_encode()` writes for the values beside them, and the fleet ingest reads them back into those values (`REQ-SHDR-21` (c)) | `np_shdr_record.c`; `np_shdr_record_tests` |
| `REQ-FWHUB-126` | **(Rev 164; Rev 155 read: "the record's devices row carries the helmet's identity, its session count and its USB-C insertion count") The record's `devices` row carries the helmet's identity and its upload order, `record_seq`, and the hub writes no value it cannot write exactly (§6.12; `OI-PRIV-123` (1)).** (a) The row carries `device_model`, `hw_revision`, `manufacture_date`, `factory_id` and `record_seq`, and no count of use. (b) Given no identity or no sequence state, which the hub does not yet keep, the builder writes nothing and answers `NP_HUB_ERR_NOT_PRESENT`. (c) A `record_seq` of 0 or above 2,147,483,647, an empty or missing string, a string longer than its column or with a byte outside printable ASCII, a month outside 1 to 12 or a year outside 1 to 9999 refuses the whole record, never wrapped or cut short. (d) A buffer the record does not fit is refused and left zeroed, with a length of 0. (e) `record_seq` advances by one exactly when the record's content, with `record_seq` left out, differs from the last record built from the same state (their SHA-256 digests are compared), and stays when it does not; the first is 1; a refused build leaves the state as it was. *Fails without it:* a record the fleet cannot order merges an older upload over a newer one, or keeps a resend twice (`REQ-SHDR-14` (d)); a sequence that advanced per session or per docking would be the count of use `OI-PRIV-82` Q4 removed | `np_shdr_record.c`; `np_shdr_record_tests` |
| `REQ-FWHUB-127` | **(Rev 169; Rev 166 read, for (b): "The record holds the `devices` row and, when the slots' verdicts are known, `accessory_port_auth` (`REQ-FWHUB-142`), and no other table"; Rev 164 read, for (b): "The record is the `devices` row alone: its section count is 1 and it ends with that row"; Rev 155 read: "the record carries the consumable counts the hub keeps, all of them, or none") The record carries no consumable count (§6.12; `OI-PRIV-82` Q4 A, Q4a A).** (a) The builder does not read the hub's consumable counts, which stay on the helmet. (b) The record holds the `devices` row and, each when its source is known, `module_inventory`, `accessory_port_auth`, `irlt_telemetry`, `fault_log` and `storage_health`, and no other table. *Fails without it:* the fleet holds an exact per-helmet count of each consumable, which is how often the household uses intranasal PBM, VNS and audio, kept for good (`OI-PRIV-101`) and joined to a name at a claim (`OI-PRIV-82` §10.4 (1)) | `np_shdr_record.c`; `np_shdr_record_tests` |
| `REQ-FWHUB-133` | **(Rev 144; `OI-NPPS-CLAMP-01` (d), the principal, 2026-12-10) A tES command names its two pad sites, and a tDCS command's first site is its anode.** (a) `np_mod_tdcs_params_t` opens with `anode_site` and `cathode_site`, and `np_mod_bes_tacs_params_t` with `site_a` and `site_b`: each a site code, the site's place in the `TES_SITES` list of the hardware profile for the descriptor's version (`NP_HW_V<N>_TES_SITE_*` in `np_hw_profiles.h`, generated from `hardware/profiles/hw-v<N>.json`). (b) A tDCS block has no polarity field: the current flows from the first site to the second, in the order the protocol wrote. (c) BES/tACS is 8 bytes and tDCS 8 (§4.6). *Fails without it:* the descriptor can say three montages, so every other authored pair is delivered at F3 and F4, and a montage whose anode is the second site of one of the three (clinical-35's F4 to F3) is delivered with the current reversed. *Traced to:* the principal, 2026-12-10 (encode every valid tDCS site so that every pair can be encoded); `NP-NPPS-REF-001` `REQ-NPPS-67` (the compiler writes the pair as authored); CLAUDE.md §3 (refuse, never reshape). | §4.6; `np_hub_types.h`, `np_hub_config.h`; `np_mod_stim_tests` |
| `REQ-FWHUB-134` | **(Rev 144) The stimulation driver hands the hardware the command's two sites as the command carries them.** Every `np_mod_stim_hal_*` seam names two sites in place of a pair and a polarity: `dac_set` and `dac_stop` the BES/tACS command's `site_a` and `site_b`; `dc_set` and `dc_ramp` the tDCS command's anode then its cathode; the three reads the running command's two sites (`np_sw02_platform_hal.h`). *Fails without it:* the hardware layer is handed a pair number it must map to pads, so the site the author wrote reaches the pads only if a second table agrees with the first, and a polarity argument can disagree with the order of the sites. *Traced to:* `REQ-FWHUB-133`; `OI-STIM-01` to `OI-STIM-07` (the HAL, not built); `OI-MMSOCK-11` (where the T1 pad leads connect, not specified). | §4.6; `np_mod_stim.c`, `np_sw02_platform_hal.h`; `np_mod_stim_tests` |
| `REQ-FWHUB-135` | **(Rev 144) The runner refuses at load a protocol any of whose tES commands names a site code the version's site list does not have.** A tDCS or BES/tACS command whose site code is at or past the profile's `tes_site_count` refuses the whole protocol with `NP_HUB_ERR_HW_PROFILE_MISMATCH` (reason 51) and leaves nothing behind, in the same check as the pad area (`np_chan_decl_check_profile()`, `REQ-FWHUB-106`). *Fails without it:* the shared core writes no such code, so one was compiled against another copy of the site list, and the hub would drive pads at a site nobody chose, or a code the hardware layer cannot route. *Traced to:* `REQ-FWHUB-133`; `REQ-FWHUB-106` (the precedent: a profile figure the descriptor carries is held to the helmet's profile); `NP-NPPS-REF-001` `REQ-NPPS-65`. | §5.4; `np_chan_decl.c`, `np_session_runner.c`; `np_chan_decl_tests`, `np_runner_load_tests` |
| `REQ-FWHUB-136` | **(Rev 144) A tES command naming one site twice is refused, at load and at dispatch.** `np_cmd_limits_check()` refuses a BES/tACS command whose two sites are one code and a tDCS command whose anode and cathode are one code: `np_runner_load()` refuses the protocol with `NP_HUB_ERR_OUTSIDE_LIMIT` (reason 40) and leaves nothing behind (`REQ-FWHUB-78` (g)), and `np_mod_stim_control()` refuses the command with `NP_HUB_ERR_INVALID_ARG` before the DAC, the enable, the published current or the cross-check is touched. *Fails without it:* two pads at one site are no pair and an anode and a cathode at one site are no current path; the command would enable a channel and publish a current to the safety MCU that no electrode path can carry, so the cross-check would read the open circuit as a fault the author did not write. *Traced to:* `NP-NPPS-REF-001` `REQ-NPPS-66` (the compiler refuses the same pair before signing); `REQ-FWHUB-78` (a refused command starts nothing). | §4.6; `np_cmd_limits.h`, `np_mod_stim.c`; `np_mod_stim_tests`, `np_runner_load_tests` |
| `REQ-FWHUB-137` | **(Rev 144) Every hardware call made for a running tES command names that command's own two sites, in its order.** A tDCS pause's ramp-down, the fallback when it cannot be commanded, a resume and a stop each call `np_mod_stim_hal_dc_ramp()` with the running command's anode then its cathode, and a BES/tACS stop calls `np_mod_stim_hal_dac_stop()` with its two sites. A command naming the same sites the other way round is a new command, not a resume of a ramp-down in progress. *Fails without it:* the stop's ramp-down passed polarity 0 ("anode at the pair's first site") whatever the command had said, so stopping a command whose anode was the pair's second site asked the hardware for the opposite current during the ramp-down. *Traced to:* `REQ-FWHUB-133`; `SWR-SS-05` (a pause ramps down at the slope, a resume reverses it). | §4.6; `np_mod_stim.c`; `np_mod_stim_tests` |
| `REQ-FWHUB-138` | **(Rev 154; the user, 2026-12-15, `OI-FWHUB-53`) A confirmation that lets cervical VNS resume after a cardiac cutoff is accepted only from the app whose protocol key signed the running session, or from a physical action on the helmet.** (a) Once the `OI-SIMFW-71` secure channel (stage 3) and the per-app protocol keys (`OI-FWHUB-49`) are built, a `CVNS_REENABLE_CONFIRM` (0x0015) write is accepted only when it is carried in a record of a live session whose initiator is the pairing whose protocol key signed the running session; the hub keeps which pairing that was for the session. (b) Once the helmet has a physical control whose function is established (`OI-FWHUB-42`), an action on it defined as the confirmation also counts; this is the only path in a session no device started. Before (b) is built, Regulatory confirms that it meets `REQ-CVNS-09`'s "app confirmation" as presented to [FDA](GLOSSARY.md#fda), or `REQ-CVNS-09` is revised first. (c) Any other confirmation is refused and changes nothing: a bare ATT write to 0x0015, whether or not a session is live on the link, with ATT Insufficient Authentication (0x05, Bluetooth Core Specification Vol 3 Part F §3.4.1.1), a record from another pairing, and a record whose session has ended or whose pairing table is untrusted (`REQ-FWHUB-94`); the re-enable stays in `AWAIT_CONFIRM` and no `CLR` is written. (d) The lockout and the repeat impedance check of `REQ-CVNS-09` gate either path unchanged; neither path replaces them. (e) Once (a) is built there is no fallback to link encryption alone, in a release, a test mode or a bench mode (protection only goes up, CLAUDE.md §23). (f) Until (a) or (b) is built this requirement is not met, and the hub keeps accepting the confirmation from any central on an encrypted link (§2.5; the user, 2026-12-15, `OI-FWHUB-53` Q2 A); nothing on the wire stands in for it. *Fails without it:* the confirmation is the wearer's informed decision to resume cervical stimulation after a cardiac event, and it also clears that person's held cutoff, and every unattributable one, in the safety MCU's flash. Taken from any encrypted central, it lets a phone that is not the wearer's app, once that app has disconnected, resume stimulation without the explanation the app shows and erase the record of the cutoff. *Traced to:* `NP-HW-CVNS-001` `REQ-CVNS-09` (the app confirmation); `NP-RISK-002` RISK-25 control C3; `OI-FWHUB-53` and its brief (`docs/human-input/oi-fwhub-53-reenable-confirm-sender.md` §7); `OI-FWHUB-48` (the per-app protocol key); `REQ-FWHUB-107` (the same binding for `ACTIVE_USER`). | §2.5, §2.6; not built ((a) waits for `OI-SIMFW-71` stage 3 and `OI-FWHUB-49`; (b) for `OI-FWHUB-42`) |
| `REQ-FWHUB-139` | **(Rev 156) The profile-unlock command: the hub opens a person's profile only on a profile blob (§4.9.1) that names it and carries the credential that opens it, verified by §4.9.4 in that order, holds one open profile for the link that opened it, and fails closed.** (a) `task_protocol_rx` sends a blob whose first four bytes are `NP_HUB_PROFILE_MAGIC` (`"NPHU"`) to the profile handler; it refuses every other magic as `BAD_MAGIC` first, and an `"NPHU"` blob is neither a reset nor a token blob. (b) A blob of a length other than 104, with a `request` other than 0x01 or 0x02, a non-zero `reserved` byte, or a close carrying any non-zero `profile_id` or `credential` byte is `INVALID_ARG`, and a `version` other than 1 is `BAD_VERSION`; a blob the mailbox did not record as delivered over the encrypted BLE link is `TRANSPORT_REFUSED`; the serial is checked by `REQ-FWHUB-90`'s rule; a challenge other than the one the take consumed, or none, is `CHALLENGE`; each of these is published `REFUSED` with its reason, leaves the open profile as it was, and charges no attempt. (c) An open naming a profile on this helmet with the credential that opens it makes that profile the open one and is published `ACCEPTED` after it is; a credential that does not open it is `CREDENTIAL` (-55), charged to that profile's count and no other; an id on no slot is `PROFILE_UNKNOWN` (-54) and charges nothing; a slot that cannot be read, when no readable slot holds the id, is `STORE_IO`, never `PROFILE_UNKNOWN`; inside that profile's back-off the attempt is `LOCKOUT` (-56), untested and uncharged, and another profile still opens; an imported profile is `PROFILE_DORMANT` (-57), untested and uncharged. (d) At most one profile is open: an open closes the open profile before its own attempt, so a second open replaces the first and a refused one leaves nothing open; a close closes the open profile and is `ACCEPTED`, with or without one open. (e) The end of the link closes the open profile (`np_gatt_on_disconnect()`). (f) An open whose link ended after the blob completed and before the open was committed is refused (`CHALLENGE`) and leaves no profile open; the check and the commit are one critical section with the reset the disconnect makes. (g) While a session is loaded or running (the session lease is held), an open and a close are both `SESSION_ACTIVE`, the open profile stays as it was, and nothing is charged. *Fails without it:* (a) a profile blob reaches the runner, or a descriptor reaches the profile store; (b) an unpinned byte, a credential sent over USB-C CDC, which has no encryption (`CLAUDE.md` §23), a blob written for another helmet, or a recorded blob replayed; (c) a person's UHDR opened without their credential, one person's wrong guesses locking out another, or a guess that escapes the attempt limit (`REQ-EMMC2-05`); (d) two people's profiles open at once, or a refused attempt leaving an earlier person's profile open for the next writer; (e), (f) a person's profile left open for a central that is not theirs, after their app has gone (`NP-FW-EMMC-002` §C.8.3: an open profile belongs to the current connection); (g) a command changing whose UHDR a running session is written under. *Traced to:* §4.9; `NP-FW-EMMC-002` §C.8.2, §C.8.3, §C.8.6 (`REQ-EMMC2-02`, `REQ-EMMC2-05`); `CLAUDE.md` §5.1, §23; `OI-PRIV-34` (NP-PRIV-ANALYSIS-004) and the principal's rulings of 2026-11-23 and 2026-11-24; `OI-PRIV-83` (the guest ruling). *Built (2026-12-20):* (a) to (g); no app can open a profile until a command creates one and an app calls the shared core's phone stage with the salt it keeps (§4.9.6, `NP-FW-EMMC-002` §C.8.9). | `np_profile_cmd.c`, `np_profile_open.c`, `np_transport.c` (the link record), `np_gatt_server.c` (`np_gatt_on_disconnect`), `np_uhdr_profile.c` (`np_uhdr_profile_find`), `np_hub_control_main.c` (`task_protocol_rx`); `np_profile_cmd_tests`, `np_gatt_server_tests` |
| `REQ-FWHUB-140` | **(Rev 166) The fleet record's sequence state is kept across a reboot, is committed before a record leaves the hub, and an unknown state builds no record (§6.12; `OI-PRIV-123` (1)).** (a) The state `REQ-FWHUB-126` (e) advances is kept in Config (`NP_CFG_FILE_SHDR_SEQ`, `REPLICATED`), so a record built after a reboot continues the sequence; Config's erase at factory reset zeroes it, and the next record is 1. (b) The advanced state is committed before the record is handed over; a failed commit hands over nothing, zeroed, and leaves the stored state as it was. (c) Only a state never written starts at 1: a store that cannot be read, or a stored state with `record_seq` 0 and a digest, above 0 without one, or above 2,147,483,647, builds nothing and writes nothing. *Fails without it:* a sequence restarted at each boot, or at a lost read, puts every later upload behind the newest the fleet holds, which ignores an older one (`REQ-SHDR-14`, its merge rule), so the helmet is never updated again; a record handed over before its state is kept lets the next build give its `record_seq` to other content, which the fleet drops as a resend | `np_shdr_seq_store.c`; `np_shdr_record_tests` |
| `REQ-FWHUB-141` | **(Rev 166) The hub names a module to the fleet by `module_ref`, a keyed hash of its UID under a key the helmet draws once and keeps, never by the raw UID (§6.12; `NP-MOD-ID-001` §4.1, §4.3; `OI-PRIV-82` Q5 A; `OI-PRIV-123` (7)).** (a) `np_module_ref_of()` gives the first 16 bytes of HMAC-SHA256 of the module's 8-byte UID under the helmet's 32-byte key, computed by `np_module_ref_derive()` in `common/npps-boot` (`CLAUDE.md` §22): one module has one reference on a helmet, and another module another; a NULL argument is refused with the output zeroed. (b) The key is drawn from the TRNG seam the first time a reference is asked for and kept in Config (`NP_CFG_FILE_MODULE_REF_KEY`, `REPLICATED`), so later references use it and no draw is made; Config's erase at factory reset destroys it, and the next reference draws a new key. (c) A key the store cannot read, or a stored key it refuses (one of 32 identical bytes included), gives no reference, and nothing is drawn or written. (d) A draw that fails or whose 32 bytes are all one value, or a key that cannot be written, keeps nothing and gives no reference; the next call tries again. *Fails without it:* the raw UID in the fleet joins one module's history across helmets and owners (`OI-EMMC2-08`, MODREF-01); a key not kept gives the same module a new reference at each boot, so its condition history splits; a key replaced over one that could not be read does the same once; a key that survived a reset would join the helmet's history before and after it by its modules (`NP-MOD-ID-001` §4.2) | `np_module_ref.c`, `common/npps-boot/src/module_ref.rs`; `np_shdr_record_tests`, `common/npps-boot/tests/module_ref.rs` (a) |
| `REQ-FWHUB-142` | **(Rev 166) The hub keeps each accessory slot's latest authentication verdict, and the fleet record can carry it as a row for every slot (§6.12; `ci/shdr/shdr_fleet_schema.sql` `accessory_port_auth`; `OI-PRIV-82` §11.5 R2; `OI-PRIV-123` (6)).** (a) `np_log_shdr_zone_auth()` notes each result in `np_port_auth` before it writes its `0x83` record: a failure sets the slot's bit, a pass clears it, a slot at or above `NP_HUB_SLOT_MAX` is ignored; the mask is kept in Config (`NP_CFG_FILE_PORT_AUTH`, `REPLICATED`, 4 bytes), written once per change and read back at bring-up, and a store that holds none (a new or reset helmet) means no slot has failed. (b) `np_shdr_seq_build_persisted()` writes a changed mask before it builds; a failed write does not stop the record and is tried again at the next build. (c) A stored mask that cannot be read, or that has a bit at or above slot 19, leaves the verdicts unknown: nothing is reported, no note is written over the store, and only a later boot that reads it, a factory reset or `np_port_auth_reset()` makes them known again. (d) Given known verdicts, the encoder writes `accessory_port_auth` (10) after `devices`, with a row for each of slots 0 to 18 (`accessory_slot`, `auth_failed`), whatever was ever inserted, and refuses a mask with a bit at or above 19. (e) The builder writes the section whenever the verdicts are known (`NP_SHDR_REC_PORTS_WIRED` 1), and a changed verdict advances `record_seq` while a repeated one does not. This waited on the fleet ingest staging the record itself rather than its rows (`OI-PRIV-123` (6), the user's choice of 2026-12-26; `REQ-SHDR-14`): as JSON its 19 rows took three 1 KiB padding buckets (`UC-097`), so a record with them would have been told apart by its staged length; since `REQ-FWHUB-152` every record is one length. *Fails without it:* without the verdict the fleet has the per-insertion events the ruling keeps on the helmet, or nothing; a verdict held in RAM alone tells the fleet after a reboot that a slot whose last authentication failed is fine; a row only for slots that were used says which accessories the household uses (`CLAUDE.md` §5.1 rule 2); an unknown mask reported as empty clears a failure only the unread store holds | `np_port_auth.c`, `np_session_log.c`, `np_shdr_record.c`, `np_shdr_seq_store.c`; `np_shdr_record_tests`; `infra/fleet/ingest/tests/ingest.rs` (the rows written) |
| `REQ-FWHUB-143` | **(Rev 166) The hub keeps, on the helmet, the module UID each `module_ref` it gave out was made from, so a prediction for a module no longer fitted can name the module to look for (§6.12; `OI-PRIV-123` (8); the user's module naming A of 2026-12-26).** (a) `np_modref_book_note()` derives the fitted module's `module_ref` (`REQ-FWHUB-141`) and, if the table does not hold it, adds the pair and writes the table; a module noted again writes nothing; `np_modref_book_lookup()` gives back the UID for a reference the table holds and nothing for one it does not, and the table is kept in Config (`NP_CFG_FILE_MODREF_BOOK`, `REPLICATED`) across a reboot. (b) It holds `NP_MODREF_BOOK_ENTRIES` (128, `UC-459`) entries; when full, the entry first noted longest ago is replaced, and that order survives a reboot. (c) A stored table that cannot be read, or that has a wrong magic or version, a count above 128, a byte past its entries or two entries for one reference, is unknown: the reference is still given, but nothing is added or found. (d) A factory reset clears it with the key (Config's erase), so a reference made before the reset resolves to nothing and the module has a new one; `np_modref_book_clear()` empties it for a change of owner without a reset (not called: how the hub learns of a transfer is `OI-PRIV-119`), and a clear that could not be written leaves the table unknown, not empty. The UID never enters the fleet record (`MODREF-01`). *Fails without it:* `module_ref` is a one-way hash, so a prediction for a module taken out of the helmet names nothing the owner can find; a table that kept a previous owner's modules would tell a new owner about modules they never had; one reported empty when unread would lose every look-up | `np_modref_book.c`; `np_shdr_record_tests` |
| `REQ-FWHUB-144` | **(Rev 168) The helmet ID is 128 bits the helmet draws itself, written once where neither a reset nor any field path reaches, and read by the admin pairing alone (§6.13 (a); `OI-PRIV-119` (a); the user's ruling on `OI-PRIV-82` Q11 B).** (a) It is 16 bytes from the helmet's own TRNG, drawn at the manufacturing step that writes the tier record (`REQ-UPG-04`), and written once into one-time storage that no step of the factory reset (`NP-FW-EMMC-002` §B.3 R-5 to R-10) touches and that the firmware has no path to write after manufacture. (b) No factory record holds it beside the serial number. (c) The hub serves it only to the admin pairing on a session whose handshake authenticated that pairing's key, and puts it in no advertisement, device name, USB descriptor, log, diagnostic export, EDF+ file or UHDR export. *Fails without it:* an ID shorter than 128 bits, or chosen by the station, can be shared by two helmets or guessed, and the fleet joins the wrong helmets' histories; one a reset rewrote would split a helmet's history at every resale; one a station recorded beside the serial, or that a user's app or an exported file carried, is a printed ID, and the fleet would be keyed on the serial in all but name | §6.13; not built (the fuse words wait on the part's manual; the read waits for `OI-SIMFW-71` stage 3) |
| `REQ-FWHUB-145` | **(Rev 168) The transfer secret changes only by an admin-signed prepare and commit, and never while the registry's answer is unknown (§6.13 (c); `OI-PRIV-119` (c); `NP-FW-EMMC-002` §A.7 (2)).** (a) The hub keeps the current secret `e` and at most one pending `e′`, each 256 bits from the TRNG, in one record written whole. (b) A prepare blob signed by the admin pairing's key and naming the digest of the current `e` (zero when none) draws `e′` only when none is pending, and keeps a pending one otherwise; one naming another digest, or arriving when `e` cannot be read, writes nothing. (c) A commit blob signed by the same key makes `e′` current only if it names the pending value's digest. (d) A discard blob naming the pending digest drops it; nothing else does. (e) `e` is served only to the admin pairing on an authenticated session; `e′` is never served, only its digest. (f) A factory reset keeps the record (the user, 2026-12-29, `OI-PRIV-119` Q1 K). *Fails without it:* a secret replaced before the registry took the new one leaves the helmet holding neither registration's secret, so the next owner cannot end the earlier registration; a fresh `e′` per attempt orphans a registration whose answer was lost; any app that can read `e` can end the owner's registration by registering over it | §6.13; (a) to (d) `np_transfer_secret.c` (the blobs that call it are not built), `np_transfer_secret_tests`; (e) not built (`OI-SIMFW-71` stage 3); (f) over the retained store (`REQ-FWHUB-148`, `REQ-FWHUB-149`), `np_retained_driver_tests` |
| `REQ-FWHUB-146` | **(Rev 168) A commit that replaces an earlier transfer secret hands the helmet over: it empties the module book and renews the warranty token (§6.13 (d); `REQ-FWHUB-143` (d); the user, 2026-12-29, `OI-PRIV-119` Q3 T1).** (a) The commit of `REQ-FWHUB-145` (c) that replaced a current `e` marks a hand-over owed in its own write; `np_xfer_settle()` then calls `np_modref_book_clear()` and `np_warranty_token_renew()` and clears the mark; a commit with no earlier `e` owes nothing. (b) The mark is cleared only when both steps succeeded, so a power cut or a failed write leaves the hand-over owed, and the next settle, at bring-up or after the next commit, finishes it; neither failure undoes the commit. *Fails without it:* the hub has no other sign that its registration changed hands, so a helmet sold without a reset would go on naming the seller's modules to the buyer, and the buyer's records would join the seller's era in the fleet, against `OI-PRIV-105` Q5 | §6.13; `np_transfer_secret.c`, `np_warranty_token.c` (`np_warranty_token_renew()`); `np_transfer_secret_tests` |
| `REQ-FWHUB-148` | **(Rev 170) What a factory reset leaves alone is a fixed list of whole records, none of them about a person (`NP-FW-NVRAM-001` §3.6; `OI-PRIV-127`).** (a) The retained store reads and writes only the records its list names, each at its one length; any other id or length is refused before the medium is touched. (b) A write succeeds only when both copies hold the new record and were read back, and a power cut at any byte of it leaves the old record or the new one; a read returns the later whole copy and repairs the other. (c) A record is reported absent only when one of its slots was never written and neither slot was unreadable; two damaged copies, an unreadable slot or an unavailable key are reported as unknown, and nothing is written over them except by `REQ-FWHUB-155`. (d) A record, a caller of the store or a header an owning file includes that is not admitted by name in `scripts/check-retained-store.ts` fails CI. *Fails without it:* (a), (d) anything may outlive a reset, so the reset is none, and something about the last wearer can reach the next owner (`CLAUDE.md` §5.1); (b) a cut during a registration leaves neither secret, and the earlier registration can never be ended (`REQ-WARR-07`); (c) a passing read fault reads as a helmet never registered, and a new secret replaces a good one. | `NP-FW-NVRAM-001` §3.6; `np_retained_store.c`; `np_retained_store_tests`; `scripts/check-retained-store.ts` |
| `REQ-FWHUB-149` | **(Rev 170) The retained store is on a partition no reset reaches, sealed under a key only this helmet can make (`NP-FW-NVRAM-001` §3.6; the user, 2026-12-31, `OI-PRIV-127` Q1 A, Q2 K1).** (a) Its partition overlaps no other (checked at build time) and no erase or zeroing of a factory reset, a boot or an update is given it; a record's two copies are at least 512 KiB apart. (b) Each copy is AES-256-GCM, its header authenticated, under a 256-bit key derived in the secure [AES](GLOSSARY.md#aes) engine from the hidden key of the application's own protection level with the label `NeurOne.RETAINED.1`, and a random nonce for every seal; the key is wiped after each use, and the application image holds no code that asks for the RPMB key. (c) No card, no key (a part not closed, a hidden key invalid or locked, another level or epoch, an engine error) or no random numbers is an unknown record and never a default key. *Fails without it:* (a) a reset takes the secret with it, and the earlier owner stays in the registry for a helmet they sold (`REQ-WARR-07`), or one torn write takes both copies; (b) a card read on a bench, or by NeurOne from a returned one, gives the secret that ends the current owner's registration; (c) a fixed fallback key is no key, and a passing fault would read as damage and invite starting over. *Not run on the part:* the driver refuses until `OI-FWHUB-62`; the level is `OI-SEC-06`'s bench check; the construction is the reviewer's (`OI-EMMC2-02`); a lock with the random generator is needed before a second task uses the store (`OI-FWHUB-65`) | `NP-FW-NVRAM-001` §3.6; `np_platform_retained.c`, `np_rpmb_key_n6.c` and `np_rpmb_key_saes.c` as the application builds them, `common/npps-boot/src/retained.rs`; `np_retained_driver_tests`, `np_app_key_tests`, `common/npps-boot/tests/retained.rs` |
| `REQ-FWHUB-150` | **(Rev 171) The hub keeps the faults the fleet predicts for this helmet, whole, and serves them to every pairing with each module resolved (§6.14; `SWR-PF-02`, `SWR-PF-04`, `REQ-SHDR-27`; `OI-PRIV-126`).** (a) A list is taken only if every byte of it is `NP-PREDICTIONS-V1`, and it replaces the whole set; a refused list changes nothing, an empty list is a set, and one equal to the set held writes nothing. (b) Only the admin pairing replaces the set, over the encrypted BLE link; no GATT write does. (c) The set is a file of its own on the SHDR partition, served only once it is written, kept across a reboot and cleared by a factory reset; a boot refused SHDR touches nothing, and a file that cannot be read or fails its check is unknown, never "none received". (d) `PREDICTED_FAULTS` serves it to any pairing on an encrypted link, in pages that each carry the whole set's CRC-32 and length; each link starts at page 0. (e) Each module entry is served with the socket the module is fitted in now, or the UID of one not fitted, or as unknown, resolved when page 0 is chosen. *Fails without it:* (a) part of a list hides faults, and a set merged with the last one shows a withdrawn fault for ever; (b) any phone that pairs puts faults in front of the owner; (c) a set kept per phone goes stale on every phone but the uploader's, a new owner reads the earlier owner's set after a reset, and a damaged file tells the owner that nothing is predicted; (d) pages of two sets are read as one; (e) a prediction names a module nobody can find. **Not met on a device:** nothing calls the write until the secure channel exists (`OI-SIMFW-71`), so no list is there to serve | §6.14; `np_prediction_store.c`, `np_prediction_resolve.c`; `np_prediction_store_tests`, `np_gatt_server_tests` |
| `REQ-FWHUB-155` | **(Rev 170) A transfer secret that can no longer be read may be started over, by the owner's signed command and in no other case (§6.13 (c); the user, 2026-12-31, `OI-PRIV-127` Q4 S2; (b) 2027-01-01).** (a) Only a record both of whose copies were read and refused is cleared; one that reads, one with a good copy, one never written, and one the card or the key could not answer for are refused with nothing changed; a power cut leaves the record unreadable still, or cleared. (b) The module book is emptied and the warranty token renewed (`REQ-FWHUB-146`) before the record is cleared, and a failure of either leaves the record, so the command can be sent again. (c) Only a command the admin pairing signed starts it. *Fails without it:* a helmet whose main board was replaced can never be registered or transferred again; (a) a passing read fault would discard a good secret, and the earlier registration could then never be ended by a transfer; (b) the hub cannot tell a new owner from the old one, and would go on naming the last owner's modules and joining their era | §6.13 (c); (a), (b) `np_retained_discard()`, `np_xfer_start_over()`; `np_retained_store_tests`, `np_transfer_secret_tests`, `np_retained_driver_tests`; (c) not built, with the other three commands (`OI-PRIV-119`) |
| `REQ-FWEEG-01` | **A lost EEG stop is reported and retried** (`OI-SIMFW-16`). (a) `np_mod_eeg_hal_stop_continuous()` returns `np_hub_status_t`, and a stop that does not return `NP_HUB_OK` is returned by `np_mod_eeg_control()` to its caller. (b) The driver clears its recording flag only on `NP_HUB_OK`; after a lost stop the flag stays set, so the next stop calls the HAL again (one attempt per call, no timer and no count), and a command received meanwhile reconfigures the channels without starting the converter a second time. (c) `np_mod_eeg_shutdown()` reports a lost stop and is retried by the next shutdown. (d) A clean start, command and stop are unchanged: a stop with nothing recording makes no HAL call. *Fails without it:* the hub reports an idle EEG front end while the converter is still sampling and the DMA still filling, and because the flag is already clear no later stop is ever sent. **Traceable to:** `CLAUDE.md` §4.2 (the hub must not leave an actuating or sampling path it cannot account for); the retry policy is `UC-130` | §8.2; `np_mod_eeg_tests` |
| `REQ-FWEEG-02` | **The EEG converter samples at the rate every consumer of the stream assumes.** `np_mod_eeg_init()` sets the ADS1299's `CONFIG1` to `NP_EEG_SAMPLE_RATE_HZ` (500) at the part's nominal clock, and no later command changes it. *Fails without it:* the band powers, the closed loop, the photoparoxysmal detector (`np_ppx_detect.c`, once armed) and the recorded file all compute frequency from 500 samples per second, so at another rate every EEG frequency is wrong by the ratio. The driver wrote 250, which reads alpha as beta. **Traceable to:** `CLAUDE.md` §3 (modality 3, 500 Hz); TI SBAS499C p. 46 for the register value | §8.2; `np_mod_eeg_tests`; a compile-time assertion in `np_mod_eeg.c` |
| `REQ-FWEEG-03` | **(Rev {NP-FW-HUB-001 to})** **The EEG kit's two converters are set up as the board needs, and prove it.** (a) U1 starts first and gives U2 its clock; U2 is reset by command only after its own start-up time on that clock. (b) Both run at 500 samples a second, with SRB1 open, no bias drive, and no test current while EEG is recorded, and every register written is read back. (c) Each chip must identify itself as the part the board has in that place. *Fails without it:* the two chips drift apart and one sample mixes two moments; an electrode is tied to another or driven; or a wrong setting makes a trace that looks normal. **Traceable to:** TI SBAS499C (start-up, daisy and clock, register map); `hardware/design/demonstrator/demonstrator.md` §5; `safety.md` §2 (no bias loop) | §8.2a; `firmware/eeg_kit/tests/amplifier.rs`, `tests/kit.rs` |
| `REQ-FWEEG-04` | **(Rev {NP-FW-HUB-001 to})** **A sample is what the converters gave, at the moment it was taken, or it is missing.** (a) Its number comes from the count of data-ready pulses and the crystal. A lost sample shows as a gap, and nothing is filled in. (b) A sample with a wrong status word is not sent. (c) When the queue is full, new samples are dropped, counted and shown as a gap. (d) The channels leave in the order the session's description names them. *Fails without it:* the app draws a made-up or shifted signal as the wearer's EEG, or the right signal under the wrong electrode's name. **Traceable to:** `REQ-SIMFW-45`, `REQ-SIMFW-46` (the app counts gaps from the numbers); `hardware/design/demonstrator/eeg-board/` net list | §8.2a; `firmware/eeg_kit/tests/amplifier.rs`, `tests/kit.rs` |
| `REQ-FWEEG-05` | **(Rev {NP-FW-HUB-001 to})** **The kit refuses to start, or stops, when its readings cannot be trusted.** (a) It refuses when a chip's identity, settings, rate, test signal, supply, random source or own key fails the self-check. (b) It stops when a converter goes silent, sends wrong status words, runs at a wrong rate or loses its settings. (c) It stops when the converters' supply reads under 4.85 V (4.75 V true, less the reading's 2 %), and says "battery low" before that. *Fails without it:* the trace looks normal and is wrong: TI promises nothing under 4.75 V. **Traceable to:** `hardware/design/demonstrator/safety.md` §6; `engineer-brief.md` item 7; TI SBAS499C (supply range) | §8.2a; `firmware/eeg_kit/tests/amplifier.rs`, `tests/kit.rs` |
| `REQ-FWEEG-06` | **(Rev {NP-FW-HUB-001 to})** **The contact check measures one electrode at a time and tells the app which.** (a) Before an electrode's samples, the kit sends its name, the current, the samples in a cycle and the known resistor. (b) It sends the raw samples and the figures, and judges no electrode on a head. A contact is the change of the voltage ratio since the zero, times 201 kΩ. Each voltage goes in two parts, in step with the current across the known resistor and a quarter of a cycle off it, both read from the same samples, so a resistor is told from a capacitor. (c) It stops when the measured current is not about 6 nA, or when an electrode reads 60 kΩ or more under its zero. (d) Zeros are kept only when the app asks and only when they fit the resistors on the board, in both parts. *Fails without it:* the app names the wrong electrode, a ±20 % current is read as a contact, or a shorted protection resistor goes unseen. **Traceable to:** `hardware/design/demonstrator/demonstrator.md` §6; `test-plan.md` §2; `safety.md` §6; TI SBAS499C (lead-off current) | §8.2a; `firmware/eeg_kit/tests/kit.rs` |
| `REQ-FWEEG-07` | **(Rev {NP-FW-HUB-001 to})** **The kit talks only to a paired app, and only in sealed messages.** (a) Pairing is open only for a short time after its button is pressed. (b) Nothing leaves but the steps of a pairing or a session start and sealed messages. There is no other mode, for tests or bench included. (c) Its key, code, pairings and count of failed tries are kept only sealed under a key made by the chip. They survive a write cut short, and a power cut does not give new tries. (d) Waiting samples and session keys are wiped when a session ends, the link drops, a fault stops it or the kit starts. No signal is stored or printed. *Fails without it:* a person near the wearer reads their EEG, which is [UHDR](GLOSSARY.md#uhdr), or guesses the code by cutting the power. **Traceable to:** `CLAUDE.md` §5.1, §23; `REQ-SIMFW-43`, `REQ-SIMFW-44`. (c) holds only on a locked chip (`OI-FWHUB-74` (c)) | §8.2a; `firmware/eeg_kit/tests/kit.rs`; `common/npps-channel/tests/kit_record.rs` |
| `REQ-FWEEG-08` | **(Rev {NP-FW-HUB-001 to})** **The kit says what state it is in.** (a) Its state, its stop reasons and the app's requests are sealed messages of one fixed length each, and an unknown one is refused. (b) A battery that runs low is told while the trace still runs. (c) The light shows a fault, an open pairing window, a session and a low battery, each in its own way. *Fails without it:* a stopped or failing kit looks to the user like a lost radio link. **Traceable to:** `hardware/design/demonstrator/software/software-plan.md` package 8; `demonstrator.md` §5 | §8.2a; `firmware/eeg_kit/tests/kit.rs`; `common/npps-channel/tests/kit_message.rs` |
| `REQ-FWEEG-09` | **(Rev {NP-FW-HUB-001 to})** **The kit itself gives no electrode session that its own readings speak against, whichever app asks.** (a) A possible shorted resistor (`REQ-FWEEG-06` (c)) is written to flash before the app is told. It holds across restart, pairing and every app, and only the bench's re-check clears it, when all eleven places are good enough at 0 ohm by the app's own rule. (b) A damaged or missing record counts as that mark. (c) With no saved zeros the kit refuses electrode sessions, because it could not see a short. (d) With a net plugged in, the contact check comes before any other signal, the converters' test signal included. With none it gives the test signal alone, named as that. *Fails without it:* a net that one app was told not to use is put on again with another app, or after a restart, as the kit would start; or it is worn with a short that nothing looked for. **This protects nobody: the resistors do.** **Traceable to:** `hardware/design/demonstrator/safety.md` §4, §6 (refuse to start); `test-plan.md` §2 (the zero reading); `NP-SW-001` `REQ-SW03-89` (i); `NP-CONV-001` §7.1. The two-second wait is `UC-494` | §8.2a; `firmware/eeg_kit/tests/kit.rs`; `common/npps-kit-test/tests/firmware.rs` |
| `REQ-FWEEG-10` | **(Rev {NP-FW-HUB-001 to})** **The kit's radio side gives nothing away, takes what the phone offers, and never passes on half a message.** (a) The kit can be found only while it is paired with an app or its window is open, and nobody is connected. What it sends then is the service the apps look for, under a private address that changes. Its name is the same for every kit, and no number of the chip's is used. Bluetooth's own pairing is refused. A start with a failed step is no radio. (b) On each link it asks once for the fast rate, long packets, a larger message and a shorter interval. A phone may refuse any of them, and the link goes on. (c) One message waits at a time, and while it waits no other is taken, so a slow radio becomes a counted gap (`REQ-FWEEG-04` (c)). A message goes, or comes, whole or not at all. (d) A lost link takes every waiting byte with it, and the program hears of the loss before it hears of the next link. An error in sending ends the link, and a library that reports itself broken restarts the kit. *Fails without it:* a stranger follows a wearer by the kit's address or name; a phone without the fast rate gets nothing; or a piece of one phone's message reaches the next. **Traceable to:** `CLAUDE.md` §5.1, §23; `REQ-FWEEG-04`, `REQ-FWEEG-07`; `hardware/design/demonstrator/software/software-plan.md` package 4; Bluetooth Core Specification Vol 3 Part C §10.7 (private addresses). The figures are `UC-495` | §8.2a; `firmware/eeg_kit/tests/radio.rs`, `tests/kit.rs` |

### 10.2 Requirements the code does NOT currently meet

Stated separately and deliberately. A specification written after the code that quietly matched the
code everywhere would be describing, not specifying.

| ID | Requirement | Gap | Item |
|---|---|---|---|
| `REQ-FWHUB-25` | A verified socket-addressed command reaches the addressed emitters | **Rev 2: the path exists (§3.4, `REQ-FWHUB-31…34`) and every drive is refused at the power gate (§5.6).** Was: `dispatch_command()` dropped every non-`SLOT` target kind (`OI-FWHUB-01`, closed) | **`OI-FWHUB-09`** (blocking) |
| `REQ-FWHUB-26` | Every modality in CLAUDE.md §3's T1 roster has a dispatchable path | as `REQ-FWHUB-25`: transcranial PBM is dispatchable and not admitted | **`OI-FWHUB-09`** |
| `REQ-FWHUB-27` | Every source file's `Document:` banner cites a revision of this document that exists | three files cite Rev 2 | `OI-FWHUB-02` (fixed in this change) |
| `REQ-FWHUB-147` | **(Rev 167) A module whose own light calibration is missing or damaged does not light (the principal, 2026-12-31, "Refuse to light"; `NP-FW-PBM1064-001` §6.2, §6.6).** (a) A protocol that lights a [PBM](GLOSSARY.md#pbm) module whose calibration record is absent, or fails its check code, is refused before it starts; it is not run on the firmware defaults, on another module's values, or on the hub's cached copy. (b) It is refused whole, not run with that module left dark (`CLAUDE.md` §3: a protocol is refused, never reshaped). (c) The refusal names the socket, so the person knows which module to change. (d) A protocol that does not use that module is not affected. *Fails without it:* the module's light output and its dose reading are a guess, shown to the person as a treatment. | **Not built:** no module stores a record yet, so today every module runs on the hub's record or the firmware defaults (`OI-HUB-C06`). Building this before the factory writes records would refuse every light protocol. Safety has not reviewed it. | `OI-HUB-C06` |
| `REQ-FWHUB-151` | **(Rev 169) The hub keeps its faults as latest state, one entry per kind of fault, for the fleet's `fault_log` (§6.12; `REQ-SHDR-24` (a); `OI-PRIV-123` (6)).** (a) One entry per module type and fault code, with a `fault_seq` given in the order each kind first happened; a fault that happens again while its entry stands changes nothing, and the entry holds no slot, socket, session or time. The logger notes each fault as it writes the fault's `0x82` record, never in the caller's context, so a fault the full queue refused is in neither. (b) A fault code names one thing: a tile over temperature is `0xE1` and a drive the driver could not complete `0xE2`, neither of which is the code of a refused command. (c) The table is kept in Config (`fltstate.rec`, `REPLICATED`), read at bring-up before the first fault, and written when it changed at the next `np_log_flush()`; none stored means no fault; one that cannot be read, or is refused by its form, leaves the faults unknown, and then nothing is noted, reported or written over it. A factory reset clears it. (d) A fault stands until a service action clears it; one that happens again after that is a new entry. (e) The table holds as many entries as one replicated Config record does (35, computed). When full it gives up the cleared entry with the lowest `fault_seq`, or with none cleared the standing one; a `fault_seq` is never wrapped. *Fails without it:* (a) an entry per occurrence is the log of use `REQ-SHDR-24` (a) keeps on the helmet. (b) Until this revision `0x01` and `0x02` also meant a refused command, so the fleet would have counted hot tiles that were not. (c) A fault forgotten at a reboot, or a store that cannot be read, tells the fleet that nothing failed. (d) A flag that falls when the part next works rises and falls with its use. (e) A wrapped number files a new fault under an old one's row | `np_fault_state.c`, `np_session_log.c`, `np_pbm_socket_telem.h`; `np_shdr_record_tests`, `np_log_backend_tests`, `np_mod_pbm_chlatch_tests`. Nothing calls the clear | `REQ-SHDR-24`; `OI-PRIV-82` Q2 A, Q6 A |
| `REQ-FWHUB-152` | **(Rev 169) Every SHDR fleet record the hub writes is one length, whatever it carries (§6.12; `OI-PRIV-123` (6); the user, 2026-12-31).** (a) A record is its content, then zero bytes to `NP_SHDR_REC_LEN`: a bare helmet's, one with every table full, and one from a helmet in the characterisation window are the same length on one firmware. (b) That length is computed at build time: the longest content the firmware can write (every table it writes, full, every string at its longest), rounded up to 1 KiB, the step the upload is padded to on its way (`UC-097`). (c) A table the record cannot carry whole refuses the record, and is never cut short: more sockets than the largest layout the build knows, more faults than the table holds, socket numbers or `fault_seq`s that do not ascend, or a `pre_eol_info` outside 1 to 3. (d) The builder carries each table whose source is known and leaves out one whose source is not. *Fails without it:* (a) the relay sees each upload's length beside the phone's address, and the fleet's staging keeps it until the month is written, so either could tell how many modules a helmet has, when that or its faults change, and which helmets are in the window. (b) A length set by hand is passed by the next table added, and that helmet's records then stand out or are refused. (c) Rows cut to fit tell the fleet that a module was taken out or a fault did not happen. (d) A row written from a source that was not read says that nothing is wrong | `np_shdr_record.c`; `np_shdr_record_tests`; `infra/fleet/ingest/src/record.rs`, `common/npps-core/src/ohttp.rs` (one length staged and sealed) | The user's ruling, `docs/human-input/oi-priv-123-fleet-record-length.md` Q1 A; `REQ-SHDR-07`; `REQ-SHDR-24` |
| `REQ-FWHUB-153` | **(Rev 169) The hub reports the storage chip's own wear verdicts, and only when it read them (§6.12; `storage_health`; `OI-PRIV-123` (6)).** (a) `PRE_EOL_INFO` and `DEVICE_LIFE_TIME_EST_TYP_A` are read once at bring-up, before any task exists; `eol_block_flag` is true exactly when `PRE_EOL_INFO` is 3, the value at which `EMMC-WE-02` blocks session start. (b) A read that fails, or a `PRE_EOL_INFO` outside 1 to 3, leaves them unknown, and the record carries no `storage_health`. *Fails without it:* (a) the eMMC driver takes no lock, so a read beside another caller interleaves commands on one bus. (b) A chip that was never read is reported as healthy | `np_storage_health.c`, `np_platform_emmc.c`; `np_shdr_record_tests`. On a device every read fails until the board declares the eMMC (`OI-FWHUB-62`) | `REQ-SHDR-24`; `NP-FW-NVRAM-001` D-2 (`EMMC-WE-02`) |
| `REQ-FWHUB-154` | **(Rev 169) The hub's `module_inventory` is a row for every socket the helmet has, or nothing (§6.12; `OI-PRIV-82` Q5 A; `OI-PRIV-123` (6)).** (a) Each wired socket has a row, an empty one its number alone; a fitted module is its `module_ref`, never its UID, and is entered in the helmet's own table as it is named (`REQ-FWHUB-143`); the part type comes from the module's elements, and a kind the schema does not name has none. (b) A lattice not wholly polled since boot, a reference that could not be made or kept, more sockets than a record can carry, or a helmet with no layout gives no inventory at all. *Fails without it:* (a) a missing row keeps the fleet's old one, so a module taken out stays fitted there; a raw UID links helmets; a prediction could name a module the helmet cannot find. (b) A socket not yet asked, or a module that could not be named, reads as empty, which tells the fleet the module was taken out | `np_shdr_inventory.c`; `np_shdr_record_tests`. Nothing calls it, and it is not in the device build: nothing polls the lattice (`OI-HUB-C15`) and no hub image links Rust (`REQ-FWHUB-141`) | `REQ-SHDR-24`; `REQ-FWHUB-141`, `REQ-FWHUB-143` |
| ~~`REQ-FWHUB-03`~~ | *Moved to §10.1 in Rev 12: met by exclusion (the session lease, §2.2).* Was: held by a state check re-read per slot, not by exclusion | — | `OI-FWHUB-17` (closed) |
| ~~`REQ-FWHUB-28`~~ | *Moved to §10.1 in Rev 7 — met.* | — | `OI-FWHUB-03` (closed) |

### 10.3 Design review checklist

`FWHUB-DRC-01` bring-up order asserted by a test, not by reading · `FWHUB-DRC-02` heartbeat worst-case
latency measured under full session load · `FWHUB-DRC-03` transport backpressure exercised with a
pipelining client · `FWHUB-DRC-04` every §4.4 rejection has a negative test ·
`FWHUB-DRC-05` wrapping `start_ms + duration_ms` rejected, proven by injection ·
`FWHUB-DRC-06` `cmd_count` under-count with trailing STOP commands rejected, proven by injection ·
`FWHUB-DRC-07` pause/resume does not reset the MCU charge accumulator ·
`FWHUB-DRC-08` geometry gate fails closed for a tDCS command declaring no area ·
`FWHUB-DRC-09` `SIG_PENDING` still set after send → session aborts and no enable is requested ·
`FWHUB-DRC-10` a pre-lockout cVNS confirmation is rejected and not queued ·
`FWHUB-DRC-11` no SHDR record in the tree carries a timestamp — grep, not review ·
`FWHUB-DRC-12` `NP_IRLT_REGULATORY_CLEARED` is 0 in every build configuration ·
`FWHUB-DRC-13` the bring-up gate is run by CI and its self-test with it — a gate nothing runs is `OI-DOC-01`'s shape in miniature.

---

## 11. Decisions

| # | Decision | Rationale in |
|---|---|---|
| D-1 | Four tasks, heartbeat highest, detection lowest and session-suspended | §2.2 |
| D-2 | A hub fault stops the heartbeat rather than attempting recovery | §2.4 |
| D-3 | A module `control()` failure does not abort the session | §2.4 |
| D-4 | Single-slot transport mailbox, not a queue | §2.3 |
| D-5 | Slot numbers and enable-bit positions are append-only | §3.1 |
| D-6 | BES/tACS and tDCS are two slots on one driver | §3.1 |
| D-7 | Socket targeting is a 128-bit bitmap, index space, not an address list | §4.3 |
| D-8 | A parser leniency that could produce an unstopped session is rejected | §4.4 |
| D-9 | A parameter-struct length change bumps the protocol version | §4.5 |
| D-10 | `ACTIVE` covers `PAUSED` so a pause cannot zero the charge accumulator | §5.1 |
| D-11 | Electrode **area** crosses to the MCU; the density constant never leaves it | §5.4 |
| D-12 | Two separate geometry gates, not one widened gate | §5.4 |
| D-13 | Enables are dropped before the graceful module ramp, not after | §5.5 |
| D-14 | A dropped command does not appear in `mods_active_mask` | §5.6 |
| D-15 | SHDR timestamp suppression is unconditional | §6.3 |
| D-16 | Adaptation events are UHDR-only, scaled integers, frozen enum | §6.4 |
| D-17 | The log backend writes plaintext; encryption is at the mount | §6.5 |
| D-18 | The heartbeat transmits the requested mask | §7.2 |
| D-19 | The MCU verifies the session signature independently of the hub | §7.3 |
| D-20 | cVNS re-enable has one bit-emitting state and a bounded assertion | §7a |
| D-21 | Audio is deliberately not safety-MCU gated | §8.5 |
| D-22 | IRLT is compile-time gated, not runtime | §8.6 |
| D-23 | This document is issued at Rev 1 dated today, not back-dated to 2026-05-16 | banner |
| D-24 | Socket dispatch is a separate registry beside the slot registry, with no fallback between them | §3.4 |
| D-25 | A socket drive command is all-or-nothing across placement, power and driver faults | §3.4 |
| D-26 | The dispatcher owns `NP_SAFETY_EN_PBM_CRANIAL` and releases it only when no socket is active, except on a failed stop | §3.4 |
| D-27 | The power governor ships refusing every load rather than as a plausible approximation | §5.6 |
| D-28 | **(Rev 3)** BES/tACS is gated on its own bit, with its area the fixed pad constant rather than an authored field — no wire-format change while T1 tES stays on pads (`NP-FW-MMSOCK-001` P-1) | §5.4 |
| D-29 | **(Rev 3)** The runner's geometry scan is a pure, host-tested function rather than inline in an ARM-only loop | §5.4 |
| D-30 | **(Rev 8)** The accessory rescan acts only on a presence or type change, and does not retry a failed `init()` until the module is re-seated. Retired zone slots 0–4 are refused, not re-probed | §3.2 |
| D-31 | **(Rev 8)** Detection runs only in `IDLE`, `COMPLETE` and `FAULT`, and re-reads the state before each slot — not only outside `RUNNING`. **Superseded by D-32 (Rev 12)** | §2.2 |
| D-32 | **(Rev 12)** Detection and the session exclude each other through a lease claimed at load and released at session end, with the lock held across each single-slot probe. A mutex, not a binary semaphore, so the waiting loader lends its priority to the probe | §2.2 |
| D-33 | **(Rev 12)** The EEG DMA ISR hands blocks to a task through a queue and never calls the logger. The alternative, an ISR-safe logger lock, would mean a critical section around a path that appends to eMMC staging | §8.2 |
| D-35 | **(Rev 15)** LED health reaches SHDR from an idle self-test over every occupied socket, not from session data. A session-derived value would upload an update pattern that follows the lit sockets. Principal decision, 2026-09-27 | §6.8 |
| D-37 | **(Rev 16)** **Supersedes D-35.** LED health comes from the warranty owner's LED-emission maintenance test, run as a signed maintenance session in a detected dock (Rev 17: docked only), not from an automatic idle self-test. The idle pass never emits. Principal decision, 2026-09-27 | §6.9 |
| D-41 | **(Rev 17)** All maintenance data is SHDR, because no maintenance output can come from a person: emission only in a hub-detected dock that physically excludes a head, and verdicts only away from it. Principal decision, 2026-09-27 | §6.9 |
| D-38 | **(Rev 16)** The tile record is latest state: one row per (device, socket), no session count, no run identifier, written by the idle pass over every occupied tile and never by a maintenance run. Principal decision, 2026-09-27 | §6.8, §6.9 |
| D-42 | **(Rev 18)** A goggle whose Hall interrupt cannot be armed never emits. Detection and telemetry still run. Rejected: falling back to the telemetry poll, which is the defect `REQ-FWHUB-21` exists to exclude | §8.6 |
| D-39 | **(Rev 16)** Maintenance tests are the warranty owner's, gated in the app. The gate is not a safety control and the hub does not enforce it | §6.9 |
| D-40 | **(Rev 16)** F9 is SHDR as originally decided (`NP-FW-PBM1064-001` §9.3): the ratio trend slope and fouling/aging flag, per tile, through the latest-state record only. Principal, 2026-09-27, reversing that day's UHDR ruling | §6.8 |
| D-36 | **(Rev 15)** A socket that cannot be metered, or whose NTC cannot be read, is not lit. Both fail closed, like the power governor (D-27) | §6.8 |
| D-34 | **(Rev 14)** One recursive logger mutex for every task, plus a critical-section fault queue that the heartbeat uses instead of the mutex. Rejected: moving the periodic flush into the runner, which removes one of four callers and leaves the heartbeat and detect tasks racing; and a queue for every record, which copies the 12 KB/s EEG path | §6.7 |

---

## 12. Risk register

| ID | Hazard | Sev | Mitigation | Residual |
|---|---|---|---|---|
| `RISK-FWHUB-01` | A socket-addressed command is dispatched through the slot path and delivers stimulation to a site the protocol never named | **High** | **Rev 2:** `dispatch_command()` routes by target kind to two registries with no fallback (`REQ-FWHUB-31`); the parser independently rejects retired slots; `np_socket_dispatch_tests` asserts the socket registry refuses a slot-kind command | **None on wrong-site.** The residual is still no dose at all — now at the power gate (`OI-FWHUB-09`) |
| `RISK-FWHUB-12` | An admitted lattice load exceeds the negotiated PD contract and browns out the rail | **High** | governor ships closed (§5.6, `REQ-FWHUB-35`) — **no drive is admitted**, so the hazard is not reachable on this firmware | **Open until `OI-FWHUB-09`** — becomes reachable the moment that function body admits anything |
| `RISK-FWHUB-13` | One command's stop cuts the lattice gate under another command's running sockets, and UHDR records their undelivered dose | Medium | cranial bit reference-counted by active sockets (`REQ-FWHUB-34`) | Accepted |
| `RISK-FWHUB-14` | A command reaches only the capable subset of its sockets and UHDR records the full protocol | Medium | placement checked for every socket before any is driven; driver faults roll back (`REQ-FWHUB-32`) | Accepted |
| `RISK-FWHUB-02` | Hub hangs with stimulation enabled | High | MCU watchdog cuts in < 50 ms on heartbeat loss; §2.4 forbids a beating fault path | Accepted (Class C backstop) |
| `RISK-FWHUB-03` | A protocol runs with no stop, from a wrapped deadline or an under-counted `cmd_count` | High | both rejected at parse (§4.4); `FWHUB-DRC-05/06` | Accepted with the checks in place |
| `RISK-FWHUB-04` | Charge limit circumvented by pause/resume | High | `ACTIVE` covers `PAUSED` (§5.1) | Accepted |
| `RISK-FWHUB-05` | tDCS runs against the 25 cm² default with small electrodes | High | geometry gate arms even when no area is declared, so the MCU never grants (§5.4) | Accepted |
| `RISK-FWHUB-06` | A cardiac re-enable happens before the MCU lockout expires | High | hub window strictly contains the MCU window; MCU denies independently (§7a) | Accepted |
| `RISK-FWHUB-07` | An SHDR record discloses user biology by redaction *shape* | Medium | unconditional suppression (§6.3); `check-redaction-shape.ts`; `FWHUB-DRC-11` | Accepted |
| `RISK-FWHUB-08` | Log records lost on power loss | Low | bounded to one flush interval (§6.5) — **the bound is now exercised against the `lfs_config` contract and still not against the medium.** `NP-SOUP-LFS-001` Rev 2 pins and vendors littlefs `v2.11.3` (closing `OI-LFS-01`), which resolves "not in the tree" and resolves nothing about the bound; `OI-LFS-02` now blocks reliance on it. The log partitions' own instance parameters are additionally unstated — `OI-LFS-05` | **Open until `OI-LFS-02`** **Update 2026-09-14: `OI-LFS-02` closed** — `NP-SOUP-LFS-001` §12, 90 interrupted runs on the flushed-append path, 0 violations, falsified in both directions. What remains open is narrower and is stated as such: the eMMC behind the XTS layer (`OI-LFS-07`), the log partitions’ own instance parameters (`OI-LFS-05`), and a post-power-loss hang, which a sweep cannot see. |
| `RISK-FWHUB-09` | Emission into a lifted goggle | High | Hall cutoff is a GPIO interrupt, plus three independent layers (§8.6). **Rev 18: the interrupt did not exist until this revision**, and the only in-session cutoff was the telemetry poll. It is now a seam, an ISR and a fail-closed arming rule (D-42), pinned by `np_mod_visual_tests` | **Open until `OI-FWHUB-26`** (was Accepted on a control that did not exist). The edge source is a trap; the element has no position (`OI-BENCH-12`); edge-to-dark time unmeasured |
| `RISK-FWHUB-11` | Boot-time module authentication is not evidenced in fleet telemetry | Low | **was unmitigated — the records were discarded.** Fixed 2026-09-14 (§2.1) and held by `scripts/check-hub-bringup-order.ts`, falsified against the pre-fix commit | Accepted; records-integrity only, no emission path |
| `RISK-FWHUB-10` | Per-tile PBM drive magnitude bounded only by a thermal cutoff | Medium | carried, not closed — `OI-NVRAM-10`; re-derive §9 before a differing tile variant ships. **2026-09-24: control decided** — a hardware peak-current reference and gate-duty limit per tile channel (`NP-HW-HEXTILE-001` D-9, `REQ-TDRV-01`/`-02`, `NP-SOUP-LFS-001` §13.14). This row closes when `OI-HEXTILE-24` verifies them on hardware | **Open** (control decided, not built) |
| `RISK-FWHUB-15` | **(Rev 3)** A fixed electrode area (VNS 0.5 cm², cervical VNS 2 cm², BES 25 cm²) is computed and not sent, so the Class C per-phase ceiling is enforced against the 25 cm² fallback | Medium — **was live** in every session without HD-tDCS or tDCS; no rated dose reached even the intended ceiling (VNS ~3 %) | **Fixed in Rev 3**: every computed area is sent (`REQ-FWHUB-37`), held by `np_chan_decl_tests`, falsified against the old rule | Accepted |
| `RISK-FWHUB-18` | **(Rev 15)** The UHDR lattice dose is wrong, because the dose model integrates every wavelength from one PD pair | Medium — the user's dose record; the per-wavelength limits trip early (conservatively), not late | Recorded as measured, per wavelength, with `PD_VALID`; a base tile's 1064 nm row is not measured (§6.8) | **Open until `OI-FWHUB-22`** |
| `RISK-FWHUB-17` | **(Rev 14)** An SHDR fault record is lost because the fault queue was full | Low — records-integrity only; the fault's interlock acted regardless | 32-entry queue drained on every lock take (§6.7); the oldest faults are kept; refusals counted by `np_log_shdr_fault_dropped()` | Accepted. The count is not in SHDR (a new SHDR field, CLAUDE.md §5.1) |
| `RISK-FWHUB-16` | **(Rev 3)** BES/tACS reaches an electrode smaller than 25 cm² and is enforced against the fallback | High | **not reachable** — tES is not socket-addressable (`REQ-FWHUB-33`); own geometry gate, fail-closed (`REQ-FWHUB-36`); a lattice electrode's area arrives with a tES socket target (`NP-FW-MMSOCK-001` P-2) | Accepted pending SW-01 review |

---

## 13. Open items

| ID | Description | Owner | Blocking |
|---|---|---|---|
| ~~**`OI-FWHUB-01`**~~ | ✅ **CLOSED 2026-09-23 (Rev 2).** *Was:* transcranial PBM had no dispatchable path — `np_mod_pbm_*` reachable only through the rejected slots 0–4, socket commands dropped by `dispatch_command()`. **Resolved by the socket dispatch registry (§3.4)**, the firmware half of `OI-HUB-SOCKET-01`, with `np_socket_dispatch_tests` (Class B 30 → 31). **The blocking status moves rather than lifts:** every drive is refused at the power gate until `OI-FWHUB-09` | — (closed) | — |
| **`OI-FWHUB-09`** | **The concurrent-power governor `np_pbm_power_admit()` refuses every load.** Deliberately (§5.6). Replace its body with the watts-against-PD-contract governor `NP-HW-HEXTILE-001` §9.3 requires. Needs: `OI-HEXTILE-09` designed; `OI-SESPWR-03` (`0Hz` + duty) defined; a PD-contract seam on SW-02; per-tile watts from selected emitters (`OI-HEXTILE-02`). The compiler-side half of the same check is `OI-HEXTILE-09`'s, not this document's. When it lands, `REQ-FWHUB-35`'s second clause is rewritten, not deleted, and `RISK-FWHUB-12` is re-scored | FW + EE Lead | **BLOCKING — any T1 transcranial PBM session; `REQ-FWHUB-25`, `-26`** |
| ~~**`OI-FWHUB-10`**~~ | ✅ **CLOSED 2026-09-27 (Rev 15).** The socket path has metering, a pre-drive NTC check, a UHDR socket record and SHDR counts, and an idle tile health pass. Each field is classified by the principal's rulings (§6.8, F1–F14; `REQ-FWHUB-46…48`). The SHDR inventory question moved here from `-05` is answered: occupancy and kind are SHDR-class, from the idle pass only, with no UID. **The claim this item blocked is still not verified on hardware.** The cluster frame behind the two new seams is target HAL, and the photodiode may not respond at 660/808 nm (`OI-HEXTILE-26`). What remains is `OI-FWHUB-20…22`. *Was:* Socket-path telemetry and dose metering do not exist. The runner's telemetry loop and `np_telem_pbm_t` are slot-indexed (five zone entries); no per-socket NTC, PD1/PD2 or J/cm² reaches SHDR or UHDR, and the slot path's pre-drive NTC over-temperature check has no socket equivalent. Needs `np_hub_cluster_read_frame()` (`NP-HW-HUB-001` §9.3) and a socket-indexed telemetry record. The 42 °C / 62 °C hardware limits are unaffected — they are enforced below this processor. Blocks CLAUDE.md §3's dual-PD dose-metering claim for the lattice, not safety. *Rev 7:* also owns whether a per-socket **inventory** record reaches SHDR (moved here from `OI-FWHUB-05`) — a new SHDR field, so classified under CLAUDE.md §5.1 first. The PBM HAL stub now serves PD reads over the socket domain (`OI-FWHUB-12`), so the accessor this item needs no longer stops at socket 4 | — (closed) | — |
| **`OI-FWHUB-20`** | **Rev 16: re-scoped by the principal's decisions (§6.9).** The LED-emission test is allowed, as a signed maintenance session, **in a hub-detected dock only** (Rev 17). **Build:** (a) the maintenance session kind in the descriptor (§4) and `hubCompiler.ts`, verified like any protocol; (b) its start condition: the dock, read by the hub (`OI-FWHUB-25`), checked at start and throughout, with loss of the dock ending the test; (c) the test setpoint, pulse and PD1 normaliser, derived rather than placeholders; (d) the power admission for a one-tile test pulse while the governor refuses every load (`OI-FWHUB-09`). Until then the test is `REFUSED` (`REQ-FWHUB-49`) and `np_mod_pbm_hal_socket_selftest_pd1()` has no caller. | FW + EE + Safety | Any LED-emission maintenance test |
| **`OI-FWHUB-33`** | **A sensitivity setting for the cervical cardiac cutoff: built (2026-11-08, the principal asked); the Risk re-score is owed.** `REQ-FWHUB-74`, `REQ-CVNS-14`, `NP-FW-CVNS-001` §14.8. Only more sensitive levels exist (14 and 13 BPM, `UC-126`); level 0 is `REQ-CVNS-09` unchanged. **Owed:** the Quality Lead / Risk re-score of hazard 25-e (a setting raises the nuisance-cutoff rate, `OI-CVNS-13`; the synthetic costs are in §14.8); FAI-CV02/CV03 at each level; the [ARM](GLOSSARY.md#arm) build and silicon timing of the Class C change; hub and MCU shipped together; who may write the setting (as `OI-FWHUB-32`). | FW (hub + safety MCU) + Risk | Risk |
| **`OI-FWHUB-32`** | **The detector's build, its configuration and its sensitivity (the principal's rulings, 2026-11-05).** Criterion: `REQ-FWHUB-67`. Cannot see: `REQ-FWHUB-69`. Validation: `REQ-FWHUB-70`. Switches: `REQ-FWHUB-71`. Sensitivity: `REQ-FWHUB-68`, and the same for the cervical cardiac cutoff. **Built (2026-11-06):** (1) the detector in the hub, in C (`np_ppx_detect.c`, `np_ppx_policy.c`; `REQ-FWHUB-67`, `-69`, `-70`), parameters as data, unarmed (evidence NONE), tested on synthetic signals. **Open, in build order:** (1a) **the EEG sample task**, which calls `np_ppx_feed()` with microvolts (nothing does); **the channel roles are now data (2026-11-08, `np_ppx_roles.c`): a montage (which site each [ADC](GLOSSARY.md#adc) channel carries) and a role table (which sites are occipital and which judge a discharge generalised), edited by Clinical and not in code; the T1 montage resolves to "cannot see" because it has no occipital channel, see `OI-FWHUB-34`**; (1b) ~~wiring the halt into the app~~ **done (2026-11-08): the Stop / Resume dialog opens for an automated halt (`SESSION_HOLD`, `SWR-SS-09`)**; (2) the recorded-EEG corpus for the validation, which needs data we do not have (the synthetic generator is in `np_ppx_tests`); (3) ~~where the two switches live~~ **done (2026-11-08): the hardware owner's Config record and characteristic, with the Compose switches on the Helmet owner screen** (`REQ-FWHUB-71`, `SWR-WO-04`); still open: **who may set them** (the hub accepts any bonded encrypted link, and the app cannot tell the owner from anyone else holding the phone; a signed owner credential is not decided) and iOS if the [SwiftUI](GLOSSARY.md#swiftui) app is unfrozen; (5) ~~sensitivity ranges and defaults~~ **done for the detector (2026-11-08): level 0 is the validated setting and nothing is below it; the factors above it are provisional (`UC-123`)**, and for the cervical cutoff see `OI-FWHUB-33`. The 1 to 65 Hz refusal stays until `REQ-FWHUB-70` allows otherwise. | FW (hub) + App + Clinical | Validation data; the principal on where the switches live |
| **`OI-FWHUB-34`** | **The detector's channel roles: the T1 montage has no occipital channel, and the role table is an engineering proposal Clinical has not ruled on (2026-11-08).** `np_ppx_roles.h` holds the roles as data: a montage and a table. **(1) No ADC channel carries Oz.** `NP_EEG_CHANNELS` is 8 (Fp1/2, F3/4, C3/4, P3/4); the hex-tile documents place Oz as a ninth site (`NP-HEX-ZM-001`, `NP-HFE-002`, `OI-EEGNET-27`) and nothing digitises it. The shipped T1 montage therefore resolves to no occipital channel and the detector can never see, so the 1 to 65 Hz refusal stands for a reason beyond the evidence level. Either Oz replaces one of the eight in photic sessions, or a ninth input exists, or the T1 goggles do not drive photically; that is Systems and Clinical's decision, with the cost to the [neurofeedback](GLOSSARY.md#neurofeedback) montage. **(2) The ADC channel order is not documented**; the montage lists the sites in the order the documents name them (`UC-125`). **(3) The role table is the engineering proposal (`UC-125`):** O1, O2, Oz occipital; C3, C4, Cz, P3, P4, Pz judge generalisation; Fp1, Fp2 do not (blink and frontalis artefact would read as a simultaneous spike); **F3, F4, Fz are Clinical's call** and default to not judging. **(4) Whether the judging channels must come from both hemispheres** (so one bad electrode cannot read as generalised) is a rule the detector does not have. **(5) The 4-channel Core** has Oz plus three, which satisfies `min_other_channels` (2) with no spare channel. Tested in `np_ppx_roles_tests` (four mutants caught). Nothing calls it yet. | Systems + Clinical + FW | Clinical; Systems |
| **`OI-FWHUB-35`** | **What the removal of the hub's clamps left open (2026-11-11, `REQ-FWHUB-78`; the principal: no silent clamping anywhere).** **(a) ✅ DECIDED AND BUILT 2026-11-11 (the principal: "Give it a status of its own"): `NP_HUB_ERR_OUTSIDE_LIMIT`, -40, reason 40; the apps name the cause `outside_limit` and have a message in every locale. Two things are owed: the shared core must map reason 40 to `outside_limit` in `helmetCause` (`common/npps-core/src/library.rs`, not edited here; until then the apps show the general refusal), and whether the helmet should also say WHICH limit was exceeded (a second byte in the upload-check frame, or a status per limit) is not built and is a question for the principal.** *Was:* The load-time refusal shares reason 2. A protocol with a value outside a driver limit is refused at upload as `NP_HUB_ERR_INVALID_ARG`, which the apps show as a descriptor built wrongly. That is accurate while the shared core is the only producer, because the core refuses the same values first. A status of its own (as the photic zone has, reason 30) is a new wire status with a string in every app, and is the principal's decision; it was not taken here. **(b) ✅ CLOSED 2026-11-11 (later the same day): audio and cervical VNS are in the load-time check, through the predicate their drivers now call (`REQ-FWHUB-78` (g)).** *Was:* Audio and cervical VNS are not in the load-time check. Both drivers already refuse at dispatch (`REQ-AUDIO-19`; `np_mod_cvns_build_config`, `REQ-NPPS-23` (c)), so an over-range command there is still learned mid-session. Adding them to `np_cmd_limits_check()` is small; it was left out because this change converts clamps and does not move existing refusals. **(c) The 25 % duty refusal is interim** (PBM and intranasal): remove it with `NP-HW-HEXTILE-001` `OI-HEXTILE-31`, when the pre-signing check exists, and not before. **(d) DECIDED AND BUILT 2026-11-11 (the principal: "On phase clamp: remove it and add the compile time check"): the clamp is removed from the safety MCU and from the hub, `NP_CHARGE_MAX_PHASE_US` is deleted, and `np_charge_monitor.c` carries compile-time assertions that the per-phase arithmetic fits 64 bits for the types in use. Register row `UC-146` is retired. The proposal file keeps the options as history. **This is a Class C (SW-01) change and its change control is NOT complete; nothing is marked reviewed or approved. Owed, none of it done or verified here:** the independent review by the safety MCU's owner; whether the MCU image carries a CRC or version record that must change; the Class C release procedure; whether `NP-FMEA-001` or any other SW-01 document cites the clamp (a search of `docs/` for the constant's name found none outside this document and the logs, but the [FMEA](GLOSSARY.md#fmea) rows were not read for the behaviour); the cross-compiled build (no ARM toolchain in the session); and the revision of `NP-SW-001` (SW01-M03 note added here, by fragment) and `NP-DT-001` (`DI-SAFE-01a`) by their owners.** *History, before the decision:* ✅ HUB HALF CLOSED 2026-11-11; the safety MCU's half is the safety owner's. The hub now refuses BES/tACS outside 0.5–40 Hz and clinical tACS below 0.5 Hz (`REQ-FWHUB-78` (j)), so no command the hub admits reaches the clamp in `np_chan_decl.c` (proved exhaustively in `np_chan_decl_tests`); the clamp stays there as a guard. **The safety MCU's own clamp at `np_charge_monitor.c` (`NP_CHARGE_MAX_PHASE_US`) is unchanged and is now unreachable from the hub: whether it stays as a guard, becomes a refusal (withhold the channel) or is removed is the safety owner's decision (SW-01, Class C), and nothing here decides it. A proposal for the owner is drafted, nothing applied: `docs/human-input/oi-fwhub-35-safety-mcu-phase-clamp-proposal.md` (why the clamp exists: its own comment calls it bounds-checking against overflow and not a safety control, and gives 2 s only as "below the 0.5 Hz floor"; the options keep, refuse by withholding the channel, or remove; the refusal recommended). The constant is register row `UC-146`.** *Was:* A declared phase is still clamped. `np_chan_decl_half_period_us()` clamps the phase duration it declares to the safety MCU at `NP_CHARGE_MAX_PHASE_US` (2 s), and the MCU applies the same clamp (`np_charge_monitor.c`). For a BES/tACS frequency below 0.25 Hz the declared phase is then shorter than the driven one, so the per-phase charge check under-states it. The hub driver has no frequency limit (CLAUDE.md §3 gives 0.5–40 Hz; the validator enforces it before signing). Refusing below a frequency floor at the hub is a new limit, and the clamp is half of a Class C wire contract, so neither was changed here. **(e) HALF CLOSED 2026-11-11.** The EEG gain code is refused above 6, the range the wire definition states (`REQ-FWHUB-78` (h)). **The visual `zone_mask_hi` mask is DECIDED AND BUILT (the principal, 2026-11-11: "accept the recommendation"): the upper four bits are reserved and a descriptor that sets one is refused, `REQ-FWHUB-78` (l). What the twelve bits mean per eye is still open; the agent's reading is in the human-input file and is not a decision.** *Was, before the decision:* the visual `zone_mask_hi` mask is still open: the wire definition gives a 12-bit mask and does not say what the upper four bits of the byte must be, so no limit was invented; the question is `docs/human-input/oi-fwhub-35-zone-mask-and-cvns-duration.md` (Q1). *Was:* Two masks drop bits of a commanded field: `np_mod_eeg.c` writes `(gain << 4) & 0x70`, so a gain code above 7 is recorded as another gain, and `np_mod_visual.c` keeps only the low nibble of `zone_mask_hi`. Neither is a stimulation amplitude; each should refuse a value outside its field. **(f) The shared core still clamps** (`common/npps-core/src/compiler.rs`): `duty_reg` at `0x32` (so a 100 % CW duty is encoded as `0x32`), `encode_tms` frequency and pulse count at 65535, `encode_tdcs` raises a ramp below 30 s to 30 s, `encode_audio` carrier and beat at 65535, `encode_visual` frequency at 100 Hz and EMDR cadence at 255. Out of scope for the hub change; listed in `docs/status/pending-decisions.md`. **DONE 2026-11-11, the change after this one (`NP-NPPS-REF-001` `REQ-NPPS-33`):** each of these is a refusal, with the wrapping conversions, the register floors and the serial cut the same reading found; `common/npps-core/tests/no_silent_clamp.rs` reads this document's limit constants from the hub headers and checks that the core refuses at each one first. What that left open is `OI-NPPS-CLAMP-01`. **(g) The PBM library's throttle cascades reduce duty in a running session** (`np_pbm_dose_apply_throttle`, `np_pbm_t2_combined.c`). That is a reaction to a measured excess, not a clamp of a commanded value, but it does deliver less than was authored; whether CLAUDE.md §3's rule reaches it is a Safety decision **(h) The cervical block length is DECIDED AND BUILT (the principal, 2026-11-11: "move the limit to the protocol definition and the hardcode be retired with a risk-file entry"): the block runs for its authored length, `REQ-FWHUB-78` (k); `NP_CVNS_SESSION_MIN_S` and `_MAX_S` are retired (`NP-HW-CVNS-001` `REQ-CVNS-04`); the risk entry is `NP-RISK-002` hazard 25-f, its evaluation pending Quality and Safety; `NP-REG-CVNS-001` §3.2 carries a note that its session-duration row is no longer a hardware bound and the argument needs review. Still open: the descriptor carries the block's length and no separate maximum (does the language need one, in the core?), and the unused `ramp_s` and `baseline_req`.** *Was:* Cervical VNS fields the driver does not honour (found 2026-11-11). `np_mod_cvns_build_config` ignores the descriptor's `ramp_s` (the library ramps at its fixed `NP_CVNS_RAMP_UP_S`) and `baseline_req` (the baseline is mandatory), and sets the library's duration to `NP_CVNS_SESSION_MAX_S` (120 s), so the library ends stimulation 120 s after it starts whatever the block's length. The first two are safe by construction (the core writes 10 and 1); the third shortens a longer block with no word. No document states a maximum block length for the language to refuse at, so none was added: Q2 of the same human-input file. **(i) The T2 drivers must refuse when built** (`REQ-FWHUB-78` (i), §8.9): the "firmware cap" comments in `np_hub_types.h` are corrected; nothing to build yet. **(j) Limits with no derivation, now in the register (CLAUDE.md §19):** BES/tACS 1 mA (`UC-141`), tDCS 2 mA (`UC-142`) and the BES/tACS 0.5–40 Hz range (`UC-143`) trace only to CLAUDE.md §3 and `NP-DT-001` `DI-PERF-07`/`-09`, which cite it back; no external source or derivation was found in the document set. They are the locked §3 values and are not changed; a source is owed. **(k) What the zone bits drive, counted per drive channel (Rev 102, for `NP-FW-NVRAM-001` `OI-NVRAM-31`): no document fixes it, and settling the bit meaning alone would not.** Read: `CLAUDE.md` §3 item 8, `docs/reference/modality-stack.md` §3 item 8, `NP-DT-001` `DI-PERF-16`, `NP-HW-FITOVER-001` §4.2, `NP-TOOL-LENS-001` (lens and goggle tooling only; its companion pointer to `NP-HW-FPC-001` for the lens LED array names the PBM tile FPC, which has no lens content), `NP-PWR-BUDGET-001` (216 micro-LEDs in all), §8.6, `np_hub_types.h`, `np_mod_visual.c` and the HAL seam. They fix 108 micro-LEDs per lens, two wavelengths (660 nm and 808–830 nm), six zones per eye and two lenses. None names an LED driver, its outputs, or which zones, lenses and wavelengths are switched separately. The command (one 12-bit mask beside `wl_select`, passed to one `np_mod_visual_hal_led_set()` call) says what a protocol can ask for, not what the hardware switches separately. So 6, 12 (six zones × two eyes) or 24 (× two wavelengths) drive channels all fit what is written, and nothing chooses between them. Any count up to 24 fits the accessory ports' record (four slots plus 20 spare) without resizing it; per-LED drive (216) would not. **Missing:** the goggles' electrical design, which no document holds: the LED driver, how its outputs are wired to zones, lenses and wavelengths, and which are switched independently. **Decides it:** EE, in a goggles electrical specification; FW (hub) + Software then fix the bit-to-channel map in the wire definition (§4.6, §8.6) and the HAL. Asked in `docs/human-input/oi-fwhub-35-zone-mask-and-cvns-duration.md` Q3. No count is invented meanwhile (`CLAUDE.md` §18). **Count answered 2026-12-09:** the principal chose 24 drive channels, one per zone per lens per wavelength (six zones × two lenses × 660 nm and 808–830 nm, about nine LEDs a channel; Q3 option C). It is the smallest grouping that realises every command the descriptor can express: the mask names each zone of each eye and `wl_select` chooses 660 nm, 808 nm or both, so a grouping that tied the eyes or the wavelengths together could not honour some commands. It fills the accessory ports' row exactly (four slots plus 20 spare), so that record does not change (`NP-FW-NVRAM-001` `OI-NVRAM-31`). **Still owed (EE, then FW (hub) + Software):** the driver part, the table of its outputs against zone, lens and wavelength, the micro-LEDs' drive current, the bit-to-channel map in the wire definition, and the goggles' driver reporting its lit channels. **Driver shortlist (2026-12-09, background for EE, not a choice):** the driver must dim by LED current, never by switching (`REQ-FWHUB-105` (a)). TI LP5853 (datasheet SLVSMR2 read): 24 sinks, outputs to 16 V, up to 80 mA, a global 2-bit range (5 to 80 mA in four bands) and a 7-bit current per channel, SPI, 4 × 4 mm; its PWM is 16-bit at 10 to 50 kHz, and the datasheet does not say whether full brightness (FFFFh) is continuous or leaves one clock in 65,536 off, which TI must answer before it qualifies. TI LP5569 (datasheet read): 9 channels, an 8-bit current per channel in 100 µA steps to 25.5 mA, its PWM register's FFh stated as 100 % duty; three would be needed, and its charge pump would need checking for ripple at the LEDs. [NXP](GLOSSARY.md#nxp) PCA9957: 24 channels, an 8-bit current DAC per channel from 125 µA to 31.875 mA, an output state that is fully on with no PWM, outputs to 5.5 V, from NXP's product summary and distributor listings (the datasheet was not read: NXP's site refused the download); at about 32 mA a channel, nine LEDs in parallel get at most about 3.5 mA each. Excluded: TI TLC5947 (datasheet read), whose one IREF resistor sets every output's current, so it can dim only by PWM. None is costed: `NP-COST-001` does not cost the goggles' driver. | FW (hub) + App + Safety; (a) and (g) the principal; (d) the safety MCU's owner; (j) Clinical + Regulatory; (k) EE, then FW (hub) + Software | (c) `OI-HEXTILE-31`; (d) SW-01 review |
| **`OI-FWHUB-36`** | **A device-only electrode impedance test (the principal, 2026-11-23, from `OI-PRIV-40` (NP-PRIV-ANALYSIS-004)).** The in-session contact check is UHDR because it measures through the wearer and cannot tell a device fault from placement or anything worn. Device condition needs the same measurement through a **known load with no person in the circuit**: extend the test harness (or the maintenance dock, `OI-FWHUB-25`) with a reference load per stimulation channel (VNS/HRV, tDCS, BES/tACS, cervical VNS), a hardware presence signal a wearer cannot produce, and an `IMP` entry in the §6.9 catalogue run as a signed maintenance session, since it drives an excitation current. The load values, the pass window and the accessory fixtures (auricular clip, cervical pads) are [design inputs](GLOSSARY.md#design-input) not yet chosen. Depends on the impedance front end, which is not designed (`OI-SWCI-34`). **Brief, 2026-12-06:** the open design questions (owner's dock or service harness; load at the electrode or at the port; pass/fail from the unchanged in-session gate, ohms returned to the hub, or the safety MCU reading the dock signal; whether `IMP` needs more than `OI-FWHUB-20` (b)'s dock rule; how the loads and window will be derived) are in `docs/human-input/oi-fwhub-36-device-only-impedance-test.md` (#1057). The port presence signal `OI-PRIV-84` asks for is a different signal from the dock's; the brief separates them. Nothing is decided | EE + ME + FW | Any impedance-derived SHDR field |
| ~~**`OI-FWHUB-37`**~~ | **CLOSED 2026-11-25 (the principal): the refusal zone is 3 to 60 Hz until the detector is armed.** *As raised (2026-11-23, from the HOPE Phase 3 read-out):* 40 Hz photic driving was outside the 3 to 30 Hz refusal zone, and HOPE (Spectris, 40 Hz light and sound, n = 673, biomarker-confirmed mild-to-moderate Alzheimer's disease, 12 months) reported seizures in 0.9 % of the active arm against 0.3 % on sham. **(a) Decided: `NP-RM-001` takes it as a hazard input**, with the stronger input beside it: the 30 Hz edge had no source (`UC-121`), and the photosensitivity literature puts 40 Hz inside the range. the European photic-stimulation method tests photosensitivity up to 60 Hz (Kasteleijn-Nolst Trenité et al., *Epilepsia* 2012;53:16-24, already cited for `REQ-FWHUB-67`), and an Epilepsy Foundation review reports about 49 % of photosensitive patients responding at 50 Hz and 15 % at 60 Hz (Fisher et al., *Epilepsia* 2005;46:1426-41). HOPE alone is a handful of events and shows no causation; the literature is why the edge moved. **(b) Decided: the zone's upper edge is 60 Hz**, not 30, until the Oz detector is built and validated (`REQ-FWHUB-65`, `-66`; `NP_VISUAL_PPX_RISK_MAX_HZ`, `VISUAL_HIGH_RISK_MAX_HZ`). The principal chose it over keeping 30 Hz with a screening question and warning (most photosensitive epilepsy is undiagnosed until a first seizure, so screening misses it) and over recording the input alone. **Consequence:** the goggles refuse the 40 Hz visual block of `01-gamma-focus`, `14-gamma-theta-coupled` and `15-full-t1-immersive`, at upload and at the drive, as they already did for `13-focus-prime` at 20 Hz. The protocols are not edited: that is the clinical decision of `OI-NPPS-LIMITS-01` (**decided 2026-11-26:** the visual blocks are removed; the refusal at upload was of the whole protocol, not only the block). Above 60 Hz (up to the 100 Hz hardware maximum) photic driving is still allowed. **Successor:** `OI-FWHUB-38` | **CLOSED** — was Safety + risk owner; the principal for (b) | — |
| ~~**`OI-FWHUB-38`**~~ | **CLOSED 2026-11-30: the citations behind the photic refusal zone were checked against text read in full (part 1), the principal set the lower edge at 1 Hz (part 2), and the C and JSON copies of the edges are one (part 3).** *As raised (2026-11-25, by the closure of `OI-FWHUB-37`):* check the citations that justify the 3 to 60 Hz zone, and the lower edge; make the two copies one. **(1) The citations, checked 2026-11-29.** *Confirmed:* Kasteleijn-Nolst Trenité et al., *Epilepsia* 2012;53:16-24, read in full (the copy the ILAE hosts): the standard series is 1–2–8–10–15–18–20–25–40–50–60 Hz, and after a generalized response it restarts at 60 Hz and descends (60–50–40–25 Hz; 60–50–40–30–25 Hz at the higher level) to find the upper threshold. The method tests to 60 Hz and no higher. It also says "most patients are sensitive between 10 and 30 Hz", and that the 1 and 2 Hz steps detect progressive myoclonic epilepsies. *Not confirmed, and withdrawn:* the 49 % at 50 Hz and 15 % at 60 Hz figures attributed to Fisher et al., *Epilepsia* 2005;46:1426-41, whose full text could not be reached from the session that did the check (its abstract stays cited for the 1–65 Hz range). In their place is Fisher et al., *Epilepsia* 2022;63:739-68, the Epilepsy Foundation's updated review, read in full: "Provocative flash frequencies vary from 3 to 60 per second, but 15–20 flashes per second are maximally provocative". It reports that the 2005 Epilepsy Foundation panel (Harding et al., *Epilepsia* 2005;46:1423-5) "concluded that a flash is a potential hazard if it ... flashes or changes color at a frequency between 3 and 60 Hz". Corrected in `REQ-FWHUB-65`, the upper edge's note in `common/npps/constants.json` (and so the generated headers), `NP-RM-001`'s hazard input (1) and `UC-121`. **(2) The lower edge.** **Decided 2026-11-29 (part 2, the principal): the lower edge is 1 Hz.** Evidence put to the decision (brief in the `OI-FWHUB-38` log entry): about 2 % of photosensitive patients respond at 1 Hz, 2 % at 2 Hz and 3 % at 3 Hz, with the steep rise at 4 to 5 Hz (Harding and Jeavons, *Photosensitive Epilepsy*, 1994, n = 170, read from the replot in Jordan and Vanderheiden, *ACM TACCESS* 2024;17(3):1-35, PMC11872230; the book's table is not read); 4 of 48 untreated patients responded at 2 Hz, the lowest frequency tested (Kasteleijn-Nolst Trenité et al., *Drugs Real World Outcomes* 2025;12:503-20, PMC12381318, full text); the range is 1-65 Hz (Fisher et al. 2005, abstract); a PPR at 1 to 3 Hz is a hallmark of CLN2 (Specchio et al., *Epilepsia* 2017;58:1380-8, abstract) and has preceded diagnosis in adults (Guellerin et al., *J Clin Neurophysiol* 2012;29:160-4, abstract). The 3 per second rule of [ITU-R BT.1702](GLOSSARY.md#itu-r-bt1702), Ofcom, ISO 9241-391 and [WCAG](GLOSSARY.md#wcag) 2.3.1 counts flashes on a screen with an area limit (25 % of the screen, or 0.006 sr) that a full-field goggle always exceeds, and the 2005 consensus counts a flash at 3 Hz or more as a hazard (Harding et al., *Epilepsia* 2005;46:1423-5, abstract); none of these standards was read in its own text. Chosen over 2 Hz (the data does not separate 1 from 2 Hz) and over keeping 3 Hz. Nothing that ships drove photically below 20 Hz, and since Rev 97 no predefined protocol drives the goggles photically at all. **(3) Done 2026-11-26:** `scripts/sync-constants.ts` generates `NP_VISUAL_PPX_RISK_MIN_HZ` and `NP_VISUAL_PPX_RISK_MAX_HZ` into `firmware/common/include/np_app_wire_constants.h` from the JSON; `sync-constants.ts --check` fails a stale or hand-edited header and `check-firmware-constants` a second definition ([#1088](https://github.com/stevehickman/NeuroPulse/pull/1088)). **Successor:** `OI-FWHUB-40`, the upper edge. *Numbering:* the accessory-identity row below held this number first; on 2026-11-30 the principal kept it here and that row was renumbered `OI-FWHUB-39` ([#1134](https://github.com/stevehickman/NeuroPulse/pull/1134)). | **CLOSED** — was Safety + Clinical | — |
| **`OI-FWHUB-39`** | **Accessories report no identity, so their running totals follow the port, not the part (2026-11-24, from `REQ-FWHUB-93`; numbered `OI-FWHUB-38` until Rev 101, when it was found to share that ID with the photic citation check and was renumbered).** The PBM tiles report a UID and their totals follow the module; cervical and auricular VNS, the intranasal probe, the goggles, audio, the stimulation electrodes and the T2 accessories authenticate with a pass or fail only, so §6.11 keys their row by slot and module type, and an accessory moved to another helmet, or replaced, starts or continues the wrong row. A part-level warranty lifetime for an accessory needs an identity the hub can read on each accessory (a UID in its authentication chip, or the tiles' self-report scheme, `NP-MOD-ID-001`), and the row would then move to the UID key. Hardware and firmware; the part, its cost and its interface are design inputs not yet chosen | EE + FW | Accessory warranty tracking per part |
| ~~**`OI-FWHUB-40`**~~ | **CLOSED 2026-12-07 (the principal): the photic refusal zone's upper edge is 65 Hz until the detector is armed.** *As raised (2026-11-30, by the closure of `OI-FWHUB-38`):* the zone was 1 to 60 Hz; the 2005 Epilepsy Foundation review's abstract gives a range of 1–65 Hz and its full text had not been read. **Evidence put to the decision (read 2026-12-07):** Jordan and Vanderheiden, *ACM TACCESS* 2024;17(3):1-35 (PMC11872230), read in full with its Fig. 3: of 170 photosensitive patients (Harding and Jeavons, *Photosensitive Epilepsy*, 1994; the book is not read), 49 % responded at 50 Hz, 15 % at 60 Hz and 4 % at 65 Hz, the highest rate plotted; the text says "the risk of PPR is low with fast flashing over 65 Hz" and that ISO 9241-391 is the only display standard with an upper limit, allowing flashing above 65 per second (the standard is not read). The 49 % and 15 % withdrawn by `OI-FWHUB-38` part 1 were Harding and Jeavons' figures, cited through the 2005 review. The full texts of Kasteleijn-Nolst Trenité et al. 2025 (PMC12371629, PMC12530017), Strzelecka et al. 2022 (PMC9267825), Tychsen and Thio 2020 (PMC7023866), Gasparini et al. 2026 (PMC13160388) and Schwartzman et al. 2026 (PMC13667818) say only that laboratory testing stops at 60 Hz, and Schwartzman et al. that the review evidence sets no universally safe upper rate. Critical flicker fusion, typically 50–90 Hz (as Jordan and Vanderheiden report it), is perception, not a seizure threshold. **Not read:** Fisher et al., *Epilepsia* 2005;46:1426-41 in full (the publisher's site serves a challenge page to this environment, the paper is not in PubMed Central, and mirror copies were not fetched); whether its 1–65 Hz rests on Harding and Jeavons is therefore not confirmed. **Decided:** raise the edge to 65 Hz (`VISUAL_HIGH_RISK_MAX_HZ`, `NP_VISUAL_PPX_RISK_MAX_HZ`; `REQ-FWHUB-65`, `-66`), chosen over keeping 60 Hz and over keeping 60 Hz until the 2005 review is read: 4 % responding at 65 Hz is more than the 2 % at 1 Hz that set the lower edge (`OI-FWHUB-38` part 2), and the 60 Hz edge is where the laboratory method stops, not where responses stop. **Consequence:** photic driving remains only at 66–100 Hz, besides continuous light; no predefined protocol drives the goggles photically, so nothing that ships changes. The data stops at 65 Hz with 4 % still responding, so 65 Hz is the end of the evidence, not a measured safe rate. **Reopens if:** the 2005 review or the 1994 book is read and reports responses above 65 Hz, or a stimulus unlike the goggles behind the 65 Hz figure; the goggles' luminance is measured; or the detector is built and validated, which ends the interim refusal by a new ruling. No risk owner or clinical reviewer is recorded as taking part. | **CLOSED** — was Safety + Clinical; the principal | — |
| ~~**`OI-FWHUB-41`**~~ | **CLOSED 2026-12-08 (the principal): EMDR's alternation is refused in the photic zone, counted across the field (`REQ-FWHUB-65` (b), `REQ-FWHUB-66`; `NP-NPPS-REF-001` `REQ-NPPS-14` (h)).** **Facts established from the code:** the cadence byte is tenths of a hertz (`encode_visual` writes cadence × 10; the field was misnamed `emdr_rate_mhz` and is now `emdr_cadence_dhz`), 0 to 25.5 Hz. In mode 1 the driver passes only the cadence to `np_mod_visual_hal_emdr_set`; the duty (50 %), wavelength (both) and zone mask (all twelve) the core writes never reach the HAL in that mode, and the HAL is a stub (`OI-VIS-05`), so the luminance, duty, wavelength and LEDs of each EMDR flash, and whether "cadence" counts full cycles or single switches, were defined nowhere. Mode 3 checked only `freq_hz`, so a combined command at 0 Hz or 61 to 100 Hz alternated with no check. Retinal PBM (mode 2) drives 808 nm at `freq_hz` 0 with a duty and does not flash at the protocol level. **Evidence:** `NP-RM-001` hazard input (4): covering one eye reduces the risk and does not remove it (Fisher et al. 2022, read in full); the hemispheres act independently and hemifield flicker provokes discharges in the opposite hemisphere; each eye's flash reaches both hemispheres; no study of alternating left-right eye flashing at low rates, and no EMDR photosensitivity data, was found. **Decided:** (1) the cadence is one full left-right cycle per period and the rate counted is across the field, two flashes a cycle, so a cadence of 0.5 Hz or more is refused, by the hub at upload and at the drive, in modes 1 and 3, and by the validator as a hardware error (over counting per eye, refusing every cadence, or keeping the exemption); while the detector may stand in for the refusal, the detector guards an EMDR zone drive as it does a photic one; (2) `10-ptsd-emdr-support` is left as authored and is refused whole, shown red (over removing its visual block or lowering its cadence); (3) retinal PBM keeps its exemption, and how the HAL realises a duty is `OI-FWHUB-45`. Reading the cadence as full cycles is the conservative reading: if the HAL counts single switches, the rule refuses more than the field count needs (`UC-259`). *As raised:* **EMDR flashing is not checked against the photic zone (raised 2026-11-30, by `OI-NPPS-PHOTIC-01`).** `REQ-FWHUB-65` and `-66` refuse photic driving at 1 to 60 Hz in modes 0 and 3 and exempt EMDR (mode 1) as not driving at `freq_hz`. EMDR alternates the left and right LEDs at `emdr_rate_mhz` (`np_mod_visual_hal_emdr_set`; the descriptor's cadence byte reaches 25.5 Hz), so each eye can see up to 25 flashes a second, and the whole field twice that, with no detector armed. Nothing checks the cadence: not the hub, not the validator (`NP-NPPS-REF-001` `REQ-NPPS-14` (g) follows the hub and exempts EMDR). The shipped EMDR protocol (`10-ptsd-emdr-support`) runs at a 1 Hz cadence, which is on the zone's lower edge since `OI-FWHUB-38` moved it to 1 Hz (2026-11-29), and two flashes a second across the field. **Owed ([ISO 14971](GLOSSARY.md#iso-14971), `CLAUDE.md` §18):** whether alternating flashes are photic risk at the zone's frequencies, counted per eye or across the whole visual field, and if so where they are refused and in which quantity, and what that means for the shipped EMDR protocol. No behaviour changes until then (the principal, 2026-11-30). | **CLOSED** — was Risk + Clinical; the principal for the change to a safety control | — |
| ~~**`OI-FWHUB-45`**~~ | **CLOSED 2026-12-08 (the principal): the goggles' HAL contract is written (`REQ-FWHUB-105`, §8.6).** **Facts found:** `np_mod_visual_hal_mpe_check()` took no argument and ran before the drive was configured, so it could not judge what it approved; in mode 1 the driver passed `np_mod_visual_hal_emdr_set()` the cadence alone; the compiler writes a duty of 50 %, both wavelengths and all twelve zones for every visual block (`encode_visual`), so retinal PBM is a 0 Hz drive at 50 % and its dimming is exactly this question; no goggle LED driver is chosen. **Decisions (the principal, 2026-12-08):** (1) a duty is realised as current, or as switching at 1,250 Hz or more synchronised to the drive (IEEE 1789-2015's low-risk boundary), chosen over current only (narrows the choice of driver for no safety gain over synchronised switching that high) and over switching just above 65 Hz (a seizure-risk edge, not a comfort limit; 66 Hz to about 1 kHz at full depth is outside IEEE 1789's low-risk region); **the same day the principal raised the figure to 3,000 Hz, the standard's no-observable-effect line (Rev 127, `OI-FWHUB-47`); superseded 2026-12-09: a duty is LED current only, never switching (Rev 133, `OI-FWHUB-47`)**; (2) the EMDR call carries the descriptor's zones, wavelength and duty, chosen over constants fixed in the contract (the protocol is the protocol's); (3) the MPE check is given the whole commanded drive before any LED call, chosen over a separate item; (4) mode 3 is kept as it is, its zone checks unchanged, and its meaning gets its own item (`OI-FWHUB-46`), chosen over refusing it (**superseded the same day: mode 3 is refused, Rev 128, `OI-FWHUB-46`**). (c) needed no decision: the zone check is safe under either reading of the cadence, and the contract writes the one it assumes. **Built:** (b) and (d), in the driver, the stub, the simulator and `np_mod_visual_tests`. **Not done:** (a) and (c) bind a device HAL that does not exist; the check's criterion and the exposure time behind it stay with `OI-HLIM-11`; the switching figure (1,250 Hz here, 3,000 Hz at Rev 127) went to `OI-FWHUB-47`, which retired switching altogether. **As raised:** **How the goggles' HAL realises a duty and an EMDR flash is not specified, and either could flicker inside the photic zone (raised 2026-12-08, by `OI-FWHUB-41`).** Retinal PBM (mode 2) calls `np_mod_visual_hal_led_set(zone, 808 nm, 0, duty)`: continuous at the protocol level, but a duty at 0 Hz implies dimming, and nothing says whether it is done by current or by switching, or at what rate. Switching at 1 to 65 Hz would drive the zone with no detector armed, unchecked by `REQ-FWHUB-65`, which reads only `freq_hz` and the cadence. The same holds for photic driving above 65 Hz with a duty, and for each EMDR flash, whose luminance, duty, wavelength and LEDs `np_mod_visual_hal_emdr_set(cadence_dhz)` is not told at all (the core writes 50 %, both wavelengths and all twelve zones, and the driver passes none of them in mode 1), nor whether the cadence counts full left-right cycles, as `REQ-FWHUB-65` (b) assumes, or single switches. **Owed:** a HAL contract, before any device HAL is written (`OI-VIS-01`, `OI-VIS-05`), that (a) a duty is realised as current or as switching above the zone's upper edge, never as switching from 1 to 65 Hz; (b) the EMDR call carries, or the contract fixes, each flash's luminance, duty, wavelength and LEDs, so the goggles' IEC 62471 MPE check (`np_mod_visual_hal_mpe_check`, `OI-VIS-06`) covers it; (c) the cadence is one full left-right cycle per period. No behaviour changes until then. | Firmware + Safety; the principal | — |
| ~~**`OI-FWHUB-46`**~~ | **CLOSED 2026-12-08 (the principal): the goggles accept visual modes 0, 1 and 2 only; mode 3 and every higher mode are refused at load and at dispatch (`REQ-FWHUB-78` (m)).** **Facts found:** nothing authors mode 3 (the compiler maps `binocular`, `emdr` and `retinal_pbm` to modes 0 to 2 and refuses any other, `NP-NPPS-REF-001` `REQ-NPPS-35` (b)); the one time it ran was a defect, `irlt` compiled to it (`NP-NPPS-REF-001` Rev 51). A mode above 3 passed `np_cmd_limits_check()` too, and the driver's default branch stopped the LEDs and then marked the session active and requested the visual enable, so a protocol naming one ran dark and reported success. **Decisions (the principal, 2026-12-08):** (1) mode 3 is refused, chosen over defining its light (design work for a stimulus nothing authors; a combined stimulus, if one is wanted, comes back as an [NPPS](GLOSSARY.md#npps) mode with its light defined) and over leaving it open; (2) every mode above 2 is refused in the same check, chosen over a separate item. **Built (Rev 128):** `NP_VISUAL_MODE_MAX` in `np_cmd_limits_check()`, so `np_runner_load()` refuses the descriptor whole with `NP_HUB_ERR_OUTSIDE_LIMIT` and the driver refuses the command with `NP_HUB_ERR_INVALID_ARG` before any other check, a running command left as it was; the driver's default branch fails closed; the photic-zone test still counts mode 3, so the zone refusal does not rest on this one. Tested in `np_mod_visual_tests` and `np_runner_load_tests`; `np_sim_visual_tests` is evidence only. **As raised:** **Mode 3 (combined photic and EMDR) has no defined light (raised 2026-12-08, by `OI-FWHUB-45`).** The hub accepts mode 3 and, under `REQ-FWHUB-105`, sends it one `np_mod_visual_hal_led_set()` and one `np_mod_visual_hal_emdr_set()` with the same zones, wavelength and duty, but nothing says how the two combine: whether the photic drive runs in the lens the alternation has lit, in both lenses throughout, or otherwise. The compiler never emits mode 3 (`encode_visual` maps only `binocular`, `emdr` and `retinal_pbm`), so only a descriptor from another source reaches it, and both zone checks of `REQ-FWHUB-65` apply to it. **Owed:** before any device HAL is written, a definition of mode 3's light that the MPE check can judge, or the principal's decision to refuse mode 3 at load and dispatch. No behaviour changes until then. | Firmware + Safety; the principal for a change to a safety control | — |
| ~~**`OI-FWHUB-47`**~~ | **CLOSED 2026-12-09 (the principal): a duty is realised as LED current only, never by switching; the switching floor is retired (`REQ-FWHUB-105` (a), Rev 133).** **Sources read:** (1) Miller and Lehman, "Flicker: understanding the new IEEE recommended practice", LightFair 2015 (Brad Lehman chaired the IEEE PAR1789 group), read in full from energy.gov: "% Flicker ≤ Flicker Freq x 0.08 (normal populations), or % Flicker ≤ Flicker Freq x 0.0333 (special populations)", "At 1250 Hz or higher, 100% flicker is allowed", with percent flicker 100 × (A − B)/(A + B). It never states 3,000 Hz: full depth meets the 0.0333 line from 100/0.0333 ≈ 3,003 Hz, so Rev 127's 3,000 Hz was 0.1 % short of its own line (the principal had chosen to derive it, 3,004 Hz, before the next finding made it moot). The talk lists retinal area, central field, brightness, contrast and deep red as making flicker worse, all of which the goggles have, and gives no figure for a source at the eye. The standard itself was not read (paywalled; inactive-reserved since 2026-03-26). (2) Kang et al. 2023, *Scientific Reports* 13:11576, doi:10.1038/s41598-023-38477-z, read in full: with full-depth 50 % PWM of a small LED at 8,600 cd/m², the phantom array was seen at every rate tested from 1 to 11 kHz, with subgroup-mean thresholds of 4.0 to 10.0 kHz, rising with saccade speed. (3) Brown et al. 2019, *Lighting Research & Technology* 52(3):371–376, doi:10.1177/1477153519852391, abstract: "a few observers were reliably able to discriminate 11 kHz from 60 kHz"; the average threshold was about 6 kHz; observers who saw the array "tended reliably to report more symptoms of visual discomfort in everyday life". (4) Roberts and Wilkins 2013, *Lighting Research & Technology* 45(1):124–132, doi:10.1177/1477153512436367, abstract: flicker discriminated during saccades at frequencies that "averaged 1.98 kHz" in 11 observers; "intrasaccadic stimulation [may interfere] with ocular motor control". (5) Binnie, de Korte and Wisman 1979, *Epilepsia* 20(6):725–727, doi:10.1111/j.1528-1157.1979.tb04856.x, abstract: "In no patient did the 100‐Hz flicker of normally functioning tubes elicit paroxysmal activity" (20 photosensitive patients), while 50 Hz modulation of 50 % or more did in 8 of 13 sensitive to 50 Hz, inside the zone the hub already refuses. **Finding:** a switching floor guards the seizure hazard (no evidence was found that kHz flicker provokes seizures) but not the visible artefact: no rate has been shown invisible to everyone. **Decision (the principal, 2026-12-09):** a duty is LED current only, chosen over keeping 3,004 Hz with the artefact as a new item, and over a higher floor with no source. This reverses `OI-FWHUB-45` decision (1), which judged current only to narrow the choice of driver "for no safety gain": the gain is no phantom array and less discomfort; the cost is a driver that dims by current. **Built:** the contract text in `np_sw02_platform_hal.h`; `NP_VISUAL_HAL_MIN_SWITCH_HZ` removed. (a) binds a device HAL that does not exist, so it is untested. **Added 2026-12-09 (evidence only; the decision stands):** (3) read in full from the accepted manuscript. Study 1 used a 1 arc-minute LED at 10,000 cd/m² against a dark surround, switched at full depth and 50 % duty: 7 of 14 observers saw 3 kHz in every trial, and thresholds ran from 1.8 to 12.4 kHz. In study 2 one observer saw every rate from 1 to 11 kHz and was at chance only at 13 kHz; the other good observers ran from 2.1 to 12.1 kHz, mean 5.8 kHz. The authors predict the array visible up to about 18 kHz for a 58-degree saccade. Seeing it was associated with visual discomfort in everyday life; the study does not show that it causes it. (6) Miller et al. 2023, *Lighting Research & Technology* 55:5–35, a review read in full from pnnl.gov: it states IEEE 1789-2015's no-observable-effect line as a 2.5-fold reduction of the low-risk line (full depth from about 3,125 Hz) and as 0.025 × f (full depth from 4,000 Hz), neither of them the 0.0333 × f of source (1), and calls the standard not strict enough above 400 Hz for the phantom array. The discrepancy is moot, since no switching floor remains. Both sources strengthen the finding: the source in (3) is the kind a goggle LED in a shaded eyecup is, and its predicted limit is above every rate a switching floor had used. **Not settled:** whether a near-eye source, out of focus at a few centimetres, shows the array less; no source was found. **As raised:** **The 3,000 Hz switching floor is cited from secondary sources (raised 2026-12-08, by `OI-FWHUB-45`, against 1,250 Hz; the floor raised to 3,000 Hz at Rev 127).** `REQ-FWHUB-105` (a) cites IEEE 1789-2015 for the rate above which full-depth modulation shows no observable effect. **The principal chose that line (2026-12-08)** over the standard's low-risk line, which Rev 126 cited, because the goggles put the source at the eye of a wearer no photoparoxysmal detector watches (`OI-FWHUB-29`). The standard was not read: it is paywalled, and IEEE lists it as inactive-reserved. The low-risk line (0.08 × f %, full depth from 1,250 Hz) comes from the US Department of Energy's summaries of the standard (energy.gov, "Flicker: understanding the new IEEE recommended practice", and Miller and Lehman, LightFair 2015). The no-observable-effect line (0.0333 × f %, full depth from about 3,000 Hz) was taken from search summaries of the same material; no page stating it was read in full. The standard addresses general lighting, not a light source at the eye. **Owed:** both lines and the 3,000 Hz figure checked against the standard itself, and whether a near-eye source needs more. Until then the figure stands as cited. | Firmware + Safety | — |
| **`OI-FWHUB-42`** | **Build Autonomous start: a run control on the helmet that starts the last loaded protocol with no device connected (raised 2026-12-01; the behaviour is the principal's ruling of 2026-11-23, `OI-PRIV-31` §1a).** Today a session starts only on an upload, so nothing runs without a phone. Four things are owed, the first two decisions before any build. **(1) The control (EE, ME; the principal).** The control hub has a "single rear toggle" with no stated function (`docs/reference/hardware-detail.md` §4.1), and `OI-SIMFW-71` Q3 proposes holding it about 3 s to open pairing. Is it the run control (a press runs, a hold pairs), or is the run control a new button on the helmet? A new control at an accessory port or on the shell lands on both tiers (`REQ-UPG-03`). **(2) Where the last protocol is kept: decided 2026-12-01 (the user), in helmet flash.** The stored protocol is not associated with any user: all the helmet knows is that it was loaded, not whether in guest mode or by a named user, so storing it raises no privacy concern and it is not kept as User Health Data Record (UHDR) data. Proposed: the hub's Config store, never uploaded, so it is not fleet SHDR either; the copy is replaced at each accepted upload and erased by a factory reset. Today the hub wipes the protocol at every session end (`REQ-FWHUB-84`) and the helmet has no battery, so nothing survives a cable pull: the build changes that, for this one copy. **(3) What a run re-checks (FW).** Each run passes every admission check a fresh upload meets except the upload challenge, which a repeat run never takes (`REQ-FWHUB-97`; the fail-closed serial guard `REQ-FWHUB-90` is compatible); the photic zone; the cervical VNS lockout after a cutoff (`NP-SW-FAULTMSG-001` P1, P1b); and which user the session's UHDR record belongs to (the active-user tag, set only between sessions). **(4) Power-up and stopping (FW, Clinical).** Whether power-up waits for a press (proposed) or runs; stopping stays the cable pull (`SWR-SS-08`) unless the control also stops. Either party can press a physical control, and the hub cannot tell them apart (`OI-FWHUB-32`). | EE + ME + FW; the principal for (1) | Autonomous start without a device |
| **`OI-FWHUB-52`** | **The hub measures the mains for the EEG notch: not built (raised 2026-12-09, by `OI-NPPS-EEG-01`; the principal, 2026-12-09).** Every `eeg_neurofeedback` and `qeeg_21ch` block now carries `NP_EEG_NOTCH_MAINS` (`NP-NPPS-REF-001` `REQ-NPPS-48`), which asks the helmet to measure the line frequency where it is used, at the session's start, and notch 50 Hz or 60 Hz, or neither when neither shows. A protocol does not know where it will run and the helmet runs with no device connected (`CLAUDE.md` §4.6), which is why the helmet decides. Today `np_mod_eeg.c` stores a named notch value and configures nothing from it, for any value, and the ADS1299 has no notch of its own, so the filter is the main processor's. **Owed:** (1) the measurement: which channels, how long a window before the first sample is fed back, and the margin that decides 50, 60 or neither, each with its derivation or a register row (`CLAUDE.md` §19); (2) the digital notch for 50 Hz and 60 Hz and their harmonics in the EEG path, and what the 8-channel and 21-channel drivers do with it; (3) **done (Rev 141, `REQ-FWHUB-120`):** a notch value the wire does not name is refused, as the gain is (`REQ-FWHUB-78` (h)): at load and at dispatch on the 8-channel headset, at load on the 21-channel cap, whose driver is a stub no command reaches; (4) where the measured frequency is recorded, and whether it is UHDR (it says where the helmet was used, `CLAUDE.md` §5.1); (5) tests, and the simulator's twin. **Closes when:** a session started with `NP_EEG_NOTCH_MAINS` filters the mains the helmet measured, with tests. | FW; Software for (4) | Nothing today: no driver filters on any notch value, so no signal fed back rests on it |
| **`OI-FWHUB-43`** | **Pairing and uploads over Wi-Fi: no path exists (raised 2026-12-01, the user).** The user asked that any connectivity work for pairing and uploads, not Bluetooth alone, and §5.1a counts a device connected "whatever the link: USB-C, Bluetooth or Wi-Fi" (the user, 2026-12-01). The hub PCB carries a Wi-Fi 6 module (`docs/reference/hardware-detail.md` §4.1), but no firmware drives it, no processor is named for it (`NP-SIM-FW-001` §28, `OI-SIMFW-46`), and the mailbox knows two sources, BLE and USB-C CDC (`np_transport_src_t`, §2.3). **What carries over unchanged:** the secure channel's pairing (SPAKE2 on the printed code) and its sessions run over the same byte stream as an upload (`docs/human-input/oi-simfw-71-secure-channel-design.md` §4.1), so a Wi-Fi byte stream would carry pairing, uploads and the reset blob without a protocol of its own; the pairing window still opens only by a physical action at the hub (ruling Q3). **What Wi-Fi adds, to decide first (the principal; App, FW):** (1) **The mode:** the hub joins a network (station) or makes its own (access point), or both. (2) **Discovery:** how an app finds the hub on a network, and what the hub announces there (an announced name or serial is visible to everyone on the network). (3) **Network credentials:** if the hub joins a network, it holds that network's name and password, which can locate a person; whether they are User Health Data Record (UHDR) or Config data, who may set and erase them, and that a factory reset erases them (`NP-FW-EMMC-002` §B.3). (4) **Reach:** whether the hub may talk only to apps on the local network, never to the internet or to NeurOne (§23: keys stay with the two ends). (5) **Encryption (§23):** a shared network gives no protection between devices on it, so, as for USB-C, the `OI-SIMFW-71` record layer is the only protection and no Wi-Fi path is conformant until it exists. (6) **What Wi-Fi may carry before then:** a descriptor needs the one-time upload challenge, which Wi-Fi has no path to read today (as USB-C, `REQ-FWHUB-97`), and a reset blob is accepted only from the encrypted BLE link (§4.7.4 step 3, `REQ-FWHUB-102` (c)); both refuse a Wi-Fi delivery as built, and each is widened only by decision. (7) **One link at a time:** the hub serves one BLE central (`np_gatt_server.h`) and holds one blob; how a Wi-Fi connection sits beside a BLE or USB-C one. (8) **RF:** Wi-Fi is RF from the hub, beside the wired-first, zero-RF-at-the-scalp default (`CLAUDE.md` §1, §4.1); the antennas stay in the hub. **Then to build (EE, FW, App):** the module's part and the processor that drives it; a transport source `NP_TRANSPORT_SRC_WIFI` and a byte-stream service that feeds `np_transport_feed()`; a request and response path for the challenge; the app's Wi-Fi transport beside its BLE one; and the simulator's transport model (`OI-SIMFW-46`). Nothing is decided and nothing is built. | the principal for (1) to (8); EE + FW + App for the build | Pairing and uploads over Wi-Fi |
| **`OI-FWHUB-44`** | **A wired network path through a USB-C Ethernet adapter (raised 2026-12-07, the user, while closing `OI-PRIV-93`).** USB-C to Ethernet adapters are common, so a clinic could reach a helmet on its wired network by plugging one into the hub's USB-C port. That avoids RF at the scalp altogether, which suits the wired-first default (`CLAUDE.md` §1, §4.1) better than Wi-Fi. NP-API-001's direct session socket would ride on it, carrying the `OI-SIMFW-71` secure channel (NP-API-001 §4.1, `OI-PRIV-93`). **To decide (EE + FW, the principal for (5)):** (1) the hub's one USB-C port is a [USB](GLOSSARY.md#usb) device to the app (CDC) and a PD sink, and an adapter needs the hub to be USB host while still taking power, so either an adapter with PD pass-through and a dual-role port (the RT1062's USB-HS controller is [OTG](GLOSSARY.md#otg); `docs/reference/hardware-detail.md` §4.1), or a second port; (2) the adapter class the firmware supports (CDC-NCM, CDC-ECM) and an IP stack on the main processor, as new third-party software (`CLAUDE.md` §22 for anything cryptographic; the stack is SOUP); (3) the same questions `OI-FWHUB-43` asks of Wi-Fi: discovery and what the hub announces, local network only, one link at a time beside BLE and USB-C, and what may cross before the channel exists (nothing); (4) the USB-C port's Layer 5 filter (`docs/reference/hardware-detail.md` §4.3) with a network cable attached; (5) on the direct endpoint, what NP-API-001's API key adds beside the channel's pairing, and how a helmet would check it with no NeurOne server. Nothing is decided and nothing is built. | EE + FW; the principal for (5) | A wired network path to the helmet |
| **`OI-FWHUB-31`** | **The pause control is not yet a panic button (audit, 2026-11-05).** The principal asked for a modality-independent control that pauses at once and then needs a second step (stop, or resume where it paused). `SWR-SS-05` / `-06` give pause, resume and stop, but: **(1)** a pause is **refused while the protocol is ramping up** (`NP_ATT_APP_RAMPING`, `NP_HUB_ERR_RAMPING`), so in that window only End is available; **(2)** a pause **ramps tDCS down at the slope it rose** with the enable held, so current is not cut at once; **(3)** the app offers Pause only when the helmet is running and not ramping. The stop path itself is not refused (`SWR-SS-06`). **Built (2026-11-06):** the hub half (`REQ-FWHUB-72`: `SESSION_PAUSE` `0x03`, never refused for a ramp, no ramp-down, a resume is a full start-up) and the Compose app half (`SWR-SS-09`: the control in the lower left corner of every screen, the Stop / Resume choice a centred modal dialog). **Not built:** the control does not yet appear for an automated halt (the detector is not built, `OI-FWHUB-32`); the Kotlin was not compiled or run where it was written, so CI is its first run; the iOS SwiftUI app is frozen and has nothing. The ordinary pause is unchanged: it is still refused during a ramp-up and still ramps tDCS down. | FW (hub) + App | The principal on whether a resume after a panic may reverse a tDCS ramp (as built, it cannot) |
| **`OI-FWHUB-30`** | **Upload failures without a status of their own: what was fixed, and what is left (audit, 2026-11-05).** **Fixed:** the photoparoxysmal-zone refusal (`NP_HUB_ERR_PHOTIC_ZONE`, 30, `REQ-FWHUB-66`); a socket address the helmet lacks, which shared reason 2 with a descriptor built wrongly, now `NP_HUB_ERR_BAD_ADDRESS` (31); and `NP_HUB_ERR_CMD_TOO_MANY` (8), which the apps lumped into `malformed`, now has the cause `too_many_commands`. Each of the three is something the author can change, so each has a string in every app. **Left as one cause on purpose** (the person's next step is the same, update the app and send again): reason 2 for an unknown target kind, a target length or slot that does not agree, a start plus duration that wraps, a zero session duration and a hardware stamp out of range, **and (Rev 58) a command whose value is outside a limit a hub driver holds (`REQ-FWHUB-78` (g)), which the shared core refuses before signing, so only a descriptor the core did not make carries one. That shared reason 2 for a few hours and has had a status of its own since the principal's ruling the same day: `NP_HUB_ERR_OUTSIDE_LIMIT`, reason 40 (`OI-FWHUB-35` (a))**; reason 9; reason 4 for a blob shorter than a header and signature or with a wrong magic. **Not reachable yet:** the transport discards a frame whose length prefix is 0 or above the blob maximum and refuses a second blob while one waits (`np_transport_feed`), and a link that drops mid-blob never completes; none of these writes an upload-check report, so the app times out as "unknown". The upload characteristic is not bound to `np_transport_feed` (`OI-HUB-MAIN-01`), so none of it can happen today; when the binding is built each must report a refusal with a status of its own. **Accepted at upload and refused later, by design:** a socket-addressed PBM drive is refused at dispatch while the power governor refuses every load (`OI-HEXTILE-09`); a protocol that names a module slot with nothing attached is refused at dispatch, because an accessory may be attached after the upload (Autonomous). `np_runner_load_tests` checks that the refusals the load gives here are ones the apps name; a gate for the whole set is not built. | FW (hub) + App | The transport reports (with `OI-HUB-MAIN-01`) |
| **`OI-FWHUB-29`** | **DECIDED 2026-11-05 (the principal): option A, then option C. A is built; C is owed.** **The Oz photoparoxysmal detector, listed as an ocular interlock (`CLAUDE.md` §4.2, `NP-RM-001`, §8.6), is not built, and three of the runner's five stop bits have no producer.** No code detects a photoparoxysmal pattern; `np_mod_visual_ppx_halt()` has no caller anywhere. The protocol validator's 3–30 Hz check is an error only if the clinician limit `blockHighRiskRange` is set and a warning otherwise, and the hub did not enforce it. **A (built):** `CLAUDE.md` Rev 79 §4.2 and `NP-RM-001` say the detector is not built; the hub refuses photic driving at 3–30 Hz outright (`REQ-FWHUB-65`, `np_mod_visual_tests`, five mutants caught); the zone is 3–60 Hz since 2026-11-25 (`OI-FWHUB-37`) 1–60 Hz since 2026-11-29 (`OI-FWHUB-38`) and 1–65 Hz since 2026-12-07 (`OI-FWHUB-40`). **Consequence:** `protocols/predefined/13-focus-prime.npps` drove its visual block at 20 Hz, so the hub refused that block at the drive and, from the upload refusal below, the whole protocol; that protocol was a clinical decision (`OI-NPPS-LIMITS-01`) and was not edited here. **Update 2026-11-26 (the principal, `OI-NPPS-LIMITS-01`):** its visual block, and the 40 Hz visual blocks of `01-gamma-focus`, `14-gamma-theta-coupled` and `15-full-t1-immersive`, are removed; the rest of each protocol runs, and `REQ-NPPS-18` keeps the library out of the zone. **The refusal is also at upload** (`REQ-FWHUB-66`, 2026-11-05): `np_runner_load()` refuses such a protocol with `NP_HUB_ERR_PHOTIC_ZONE` (reason 30), the shared core names the cause `photic_zone`, and each app shows a string of its own, so the person learns it when they send the protocol, not when the session runs; the goggles' refusal at dispatch (`REQ-FWHUB-65`) stays as the second line. **C (owed):** build the detector. It waits on a clinically defined detection criterion, latency budget and off-head behaviour (`docs/human-input/oi-fwhub-29-c-detection-criterion.md`), which engineering cannot invent; until it is built and validated the refusal in A stays, and the clinician unlock does not exist. **Also:** `NP_EV_EEG_PPX` duplicates the halt's route and could be dropped; `NP_EV_THERMAL_FAULT` is covered by the safety MCU's thermal interlock and the PBM socket latch (the only loss is that `NP_ABORT_THERMAL` can never be recorded); `NP_EV_POWER_FAULT` has no input to read (no negotiated USB-C PD contract, `OI-HEXTILE-09`) and the power governor refuses every load. | FW (hub) + Risk + Clinical | The criterion, then the detector (C) |
| **`OI-FWHUB-28`** | **The app's stop and pause have no latency bound, and no document says one is needed.** The run loop wakes when a stop or pause is posted (Rev 30), so the hub's part is the next heartbeat, at most `NP_SAFETY_HEARTBEAT_MS` (200 ms), plus the safety MCU's loop iteration (not measured) and the app-to-hub transport (not the hub's). The accepted way to stop in a hurry is pulling the cable (`IFU-01`); its output-to-zero time is `OI-PWRSRC-11`'s measurement. A figure would be a requirement and needs a hazard it traces to (`CLAUDE.md` §18), which no document names. **Owed:** Risk decides (A) no bound, (B) a bound from a named hazard, or (C) an out-of-cycle heartbeat, which needs a Class C review (`docs/human-input/oi-fwhub-28-app-stop-latency.md`). Nothing is built or changed by this item. | FW (hub) + Risk | A bound, if one is decided |
| **`OI-FWHUB-27`** | **(Rev 31, brought up to date at Rev 31) Only addressable sockets, how many are filled, and power and heat limits determined at runtime may limit how many modules the hub drives at once (`REQ-FWHUB-64`).** **Built:** the socket layout per hardware version (generated table, Rev 31), bound at bring-up and refused when absent with `NP_HUB_ERR_NO_LAYOUT` (Rev 31, Rev 31); the validity check at load, in the module map and in the PBM library (Rev 31); the 32-socket bound removed, capacity the 7-bit domain (Rev 31). **Remaining:** (1) ~~rebinding on the safety MCU's first valid report~~ **built at Rev 31** (`np_layout_follow_report()`, called by `task_module_detect` under the lease); its one consequence to carry is that a rebind discards the module map's inventory, which the inventory poll, once it has a caller, must repopulate. (2) ~~An app message for reason 29~~ **built at Rev 31** in English, the other ten locales holding the English until translators supply them. (3) **The power and heat limits** (`REQ-FWHUB-64` part (c)): the shipped governor refuses every load (`OI-HEXTILE-09`, `OI-SESPWR-03`) and heat has no runtime input for a whole-vault load (`NP-PWR-BUDGET-001` §3.6); owned there, listed here because this requirement depends on them. (4) **§6.6's recording limit**: each lit socket adds one 40-byte UHDR record per second, so with all 80 lit and EEG recording the per-session file cap is reached in about 39 hours, not 49, and the proposed IFU text over-promises (`OI-FWHUB-13`). (5) **Six documents were corrected once the revision scheme could number them.** `NP-SES-1064-001` (§1 and §6.7) and `NP-FW-PBM1064-001` stated 32 entries and now state 128, the 7-bit address domain, with the rule that a session is limited by the addresses the helmet's version has; `NP-HW-HUB-001`, `NP-HW-HEXTILE-001`, `NP-HW-EEGNET-001` and `NP-FW-CVNS-001` cited `hardware/np_socket_map.json` and now cite `hardware/np_socket_map_v1.json`. None of the six had a history table, so the scheme could not number a change to any of them; the Principal ruled (2026-11-03) that the scheme be taught to start one, and `scripts/assign-revisions.ts` now appends a `## Revision history` section, with its first row, to a document that has none. (6) **Not measured:** the dose tick's time and the eMMC write rate at 80 or 128 driven sockets; both are hardware-dependent. (7) ~~The PBM library's address validator is inert until `np_hub_pbm_cal_bridge_install()` has a caller~~ **installed at Rev 31**; the library's session path itself is still reached only from `np_pbm_t2_combined.c`, which the hub does not call. **Not part of this item:** any change to a Class C wire format or to a safety ceiling  | Firmware Engineering for the sizing; the record owners of `NP-SES-1064-001` and `NP-FW-EMMC-002` for the formats; the Principal for the requirement | Closes when each remaining item above is decided or built, and a drive of every socket of the largest lattice is refused only for absence, power or heat |
| **`OI-FWHUB-26`** | **(Rev 18) The goggle Hall edge has no source.** SW-02 now handles the edge (§8.6), and `np_mod_visual_hal_hall_irq_register()` is a trap. Needs: (a) the element and its magnet placed (`OI-BENCH-12`), because an element that a shade magnet actuates fires on the wrong event; (b) the part and its output, and whether that output can raise a GPIO edge. An analogue or I²C sensor needs a comparator or a threshold interrupt, and a latency of its own; (c) the driver behind the seam, meeting its contract; (d) a measured edge-to-dark time on hardware. Per `NP-CONV-001` §7.1, no latency figure is stated until something derives one: `REQ-FWHUB-21`'s only derived bound is "less than one poll period". `RISK-FWHUB-09` stays open until (a)–(d) close | EE + ME + FW | `RISK-FWHUB-09`; any visual session on hardware |
| **`OI-FWHUB-25`** | **The maintenance dock does not exist.** D-41 and `REQ-FWHUB-49` rest on two properties of it. (1) **It physically excludes a head**: it closes over the inner bowl so that no scalp, face or eye can face a tile, and light does not escape (IEC 62471 then need not be derived for an open tile). (2) **The hub detects it from hardware**, for example a keyed contact, a Hall element with a dedicated magnet, or an ID on the dock's USB-C or pogo interface. The signal must be one a person cannot produce while wearing the helmet, fail closed to "not docked", and be readable by the hub continuously. Needs mechanical and electrical design, a seam in `np_sw02_platform_hal.h`, and a hazard row (`NP-RISK-004`) for a dock detected as present when it is not | ME + EE + FW | Any LED-emission maintenance test (`OI-FWHUB-20`) |
| **`OI-FWHUB-21`** | **The PBM library's session summary is not SHDR-writable as shaped.** `np_pbm_shdr_summary_t` (`firmware/pbm`, `NP-FW-PBM1064-001` §7) lists each session's active sockets, which is F1 and F13b, both UHDR. Its SHDR write is omitted today. Reshape it to counts with no location (F13, as `0x88` does), or retire it in favour of the hub's records. *(Rev 16: the fouling/aging flag is no longer reopened, because F9 is SHDR as originally decided. Its computation is `OI-FWHUB-24`.)* | FW | Before the PBM library's session engine writes SHDR |
| **`OI-FWHUB-23`** | **The app side of maintenance self-tests is not built.** Needs: a transport message carrying a `np_maint_request_t` (not a session blob) and serviced in `task_module_detect` under the lease; a result notification; the app's maintenance section on web, iOS and Android, with tile and test selection, result display and the warranty-owner gate (D-39); and locale keys in all eleven locales (CLAUDE.md §17). The fleet schema needs an upserted per-(device, socket) table for `0x87` | App + FW | The warranty owner running a self-test |
| **`OI-FWHUB-24`** | **F9 is SHDR and nothing computes it.** The PD1/PD2 ratio **trend slope** and the fouling/aging flag need a per-module ratio history ([NVRAM](GLOSSARY.md#nvram), keyed by UID like the calibration record), a slope over it (`NP-FW-PBM1064-001` §9.3 says 30 sessions), and a field in `0x87`. They reach SHDR only through the idle latest-state record, because a per-socket value from session data says which sockets were lit. *Residual carried with the ruling:* CLAUDE.md §5.1 rule 1's positive demonstration of no user biology content is not on file, and PD2 is scalp backscatter | FW | F9 reaching SHDR |
| **`OI-FWHUB-22`** | **The dose model integrates every wavelength from one PD pair.** `np_pbm_dose_tick()` reads PD channels 0 and 1 for each of the three wavelengths, so on a smart tile the whole optical reading is booked three times, once per wavelength. The per-wavelength limits therefore trip early, which is conservative, and the UHDR dose per wavelength is wrong (`RISK-FWHUB-18`). A per-wavelength reading needs the cluster frame to time-multiplex the channels, or a model that splits one reading. It is `NP-HW-HUB-001` §9.3's and `NP-FW-PBM1064-001` §6's to specify | FW + EE | Before a lattice dose figure is shown to a user or cited |
| **`OI-FWHUB-11`** | **`HUB-REQ-C05` is not implemented.** `NP-HW-HUB-001` §7.2.2 requires the per-cluster Class B `SAFE_EN[n]` gate to be commanded by this processor, not by the cluster controller it gates. The dispatcher does not command it: that needs the `socket_id → (cluster, channel)` table (`OI-HUB-C10`, not yet generated) and a settled gate polarity (`OI-RISK4-01`). Availability only — the Class C cranial bit is in series | FW + EE Lead | Hardware bring-up |
| **`OI-FWHUB-13`** | **The per-session recording limit must reach the user documentation.** §6.6 states it (**about 34 hours per session since Rev 31**, previously 49; recording stops, the session does not) and gives proposed IFU text. **An IFU document exists (`NP-IFU-001`) and carries this text as `IFU-02`, corrected to 34 hours at its Rev 10 (2026-11-03); it is still held behind its release gate.** §6.6's earlier "no IFU exists" no longer describes the state. The figure is re-derived if `file_max`, the EEG data rate, the per-socket record or the socket count changes (the last follows the helmet's hardware version, `REQ-FWHUB-64`). T2's 21-channel recording is not covered and was not checked | FW + Regulatory | IFU authoring |
| ~~**`OI-FWHUB-12`**~~ | ✅ **CLOSED 2026-09-25 (Rev 7).** *Was:* `firmware/pbm/src/np_pbm_hal.c` bounded its I²C shadow and PD reads to `slot < 5`, so a smart tile above socket 4 failed its driver startup (`NP_PBM_ERR_I2C_WRITE`) and metered no dose. The stub now takes a socket index over `NP_PBM_SOCKET_DOMAIN` (128, derived from `NP_PBM_SOCKET_MASK_BYTES`). `np_pbm_hal.h` records that the tunnelled HAL replacing it keeps the socket index (`NP-HW-HUB-001` §9.2). `np_pbm_session_desc_tests` drives socket 77 end to end and refuses 128, and fails four checks against the pre-fix stub. `np_module_map_tests` pins `NP_PBM_SOCKET_DOMAIN == NP_HEXMAP_MAX_SOCKETS` | — (closed) | — |
| ~~**`OI-FWHUB-14`**~~ | ✅ **CLOSED 2026-09-26 (Rev 12) by decision (D-33).** The EEG DMA ISR queues each block to a task and never calls the logger. `np_log_eeg_sample_block()` refuses an ISR caller before it touches any logger state (`REQ-FWHUB-43`, pinned by `np_log_backend_tests`), and the target's ISR check asserts. The queue and its drain task wait on the DMA driver (`OI-EEG-03`). The task-side race is `OI-FWHUB-19`. *Was:* The EEG sample path's documented calling context is incompatible with the logger. §8.2 and `np_mod_eeg.c` say `np_log_eeg_sample_block()` is called from the DMA ISR. That function now drains the adaptation ring and `s_uhdr_buf` (§6.5, Rev 5), and it has always appended to the backend's staging. All three are shared with the task-side logger and none is synchronized. From an ISR, a block landing during a task's `uhdr_write()` corrupts the record under construction. No caller exists, and the function is not in the linked image. Decide the hand-off: an ISR-to-task queue that calls the logger from the session runner's context, or a lock that the logger's hot path can afford | FW | — |
| ~~**`OI-FWHUB-15`**~~ | ✅ **CLOSED 2026-09-24 (Rev 6)** — `np_log_session_end()` drains the adaptation ring before the session-end record (§6.5); pinned by `np_log_backend_tests`. *Was:* **Adaptation events still queued when a session ends are lost.** `np_session_runner` calls `np_log_session_end()` and then `np_log_flush()`. The session-end call closes the session's UHDR file (`OI-LFS-11`). The flush then drains the adaptation ring into `s_uhdr_buf`, and its append is refused with `NP_HUB_ERR_NO_SESSION`. The next session start discards that buffer before it opens its own file. The events reach no file, and nothing reports the loss. Before `OI-LFS-11` they landed after the session-end record in the single UHDR file: out of order, but kept. Likely fix: drain the ring at the top of `np_log_session_end()`, so the events precede the session-end record | — (closed) | — |
| ~~**`OI-FWHUB-16`**~~ | ✅ **CLOSED 2026-09-24 (Rev 8)** — `np_mod_reg_rescan_slot()` accepts slots 5–18 and re-initialises only on a change (§3.2, D-30); pinned by `np_module_registry_tests`, which fails 120 checks against the old registry. *Was:* **no accessory attached after boot was ever registered.** `task_module_detect` looped slots 7–18 through `np_mod_reg_rescan_zone()`, which returned `INVALID_ARG` for any slot ≥ 5, and discarded the return. Only the boot scan saw goggles, the VNS clip, the intranasal probe, cervical VNS or a T2 unit. Nothing caught it because the registry had no host test and the caller is ARM-only | — (closed) | — |
| ~~**`OI-FWHUB-17`**~~ | ✅ **CLOSED 2026-09-26 (Rev 12)** — the session lease (§2.2, D-32): claimed by `np_runner_load()`, released at session end, and its lock held across each single-slot rescan. `REQ-FWHUB-03` is met by exclusion. Pinned by `np_session_lease_tests`, which each of four mutants fails. *Was:* Detection is kept off a session by a state check, not by exclusion (`REQ-FWHUB-03`). `task_module_detect` is the lowest priority. A session can start between its state read and a `detect()`, and the registry entry it rewrites is read by `task_hub_control` without a lock. Rev 8 re-reads the state per slot and orders the entry writes so a reader sees `NULL` rather than a torn entry, which narrows the window to one probe. Close it with a lock the runner holds from `np_runner_load()` to session end, which the detect task takes around each rescan. Dormant until Rev 8, because every accessory rescan was refused | FW | — |
| ~~**`OI-FWHUB-18`**~~ | ✅ **CLOSED 2026-09-26 (Rev 12)** — both hooks deleted from `np_hub_control_main.c`; absent from the linked `np_application.elf`. *Was:* The retired zone-announce hooks are dead code. `np_hub_zone_insert_cb()` / `np_hub_zone_remove_cb()` have no caller (`np_za_init()` is never called by the hub) and no declaration. Rev 8 made the insert hook a documented no-op instead of letting it call a rescan that now refuses slots 0–4. Delete both with the `firmware/zone_announce/` ZONE_ID path, or wire them to the socket lattice if that path returns | FW | — |
| ~~**`OI-FWHUB-19`**~~ | ✅ **CLOSED 2026-09-26 (Rev 14, D-34).** Every logger and adaptation-ring entry point holds one recursive lock (`REQ-FWHUB-44`). `np_log_shdr_fault()` never takes it: it queues the record under a critical section, and the next lock holder writes it (`REQ-FWHUB-45`, §6.7). Pinned by `np_log_backend_tests`, falsified by seven mutants. **Still open elsewhere:** the heartbeat's worst case on hardware is `FWHUB-DRC-02`. *Was:* The session logger is shared by four tasks without a lock. `np_session_log.c` and the adaptation ring assume one context (§6.5), and until Rev 12 `np_adaptation_log.c` said "runner task only. No mutex required". The linked image calls them from four tasks. `task_telemetry` (prio 2) runs `np_log_flush()`, which drains the ring and `s_uhdr_buf`. `task_hub_control` (prio 3) can preempt it mid-drain with `np_log_command()` / `np_log_telemetry()`, which write `s_uhdr_buf` and `s_uhdr_pos` under it. `task_safety_heartbeat` (prio 4) writes SHDR through `log_cvns_event()` → `np_log_shdr_fault()`. `task_module_detect` writes SHDR auth records through accessory `init()`, and the session lease keeps it off a session but not off the flush. Any interleaving can tear a record or lose buffered bytes. **A logger mutex is the obvious fix and not a free one.** The heartbeat must never block beyond one period (`REQ-FWHUB-02`), and a mutex would put it behind an eMMC sync. `np_log_session_start()` alone can sync twice and probe up to `NP_LOG_SESSION_PROBE_MAX` file names. Decide between a mutex plus an SHDR event queue for the heartbeat, moving the periodic flush into the runner's context, or another scheme. Then measure the heartbeat's worst case (`FWHUB-DRC-02`). The EEG drain task (§8.2) inherits this | — (closed) | — |
| ~~`OI-FWHUB-02`~~ | ✅ **CLOSED 2026-09-13 in the same change.** Three files cited `NP-FW-HUB-001 Rev 2` against a document with no Rev 1. Re-pointed to Rev 1 §8.9 and §6.4 | FW | — |
| ~~**`OI-FWHUB-03`**~~ | ✅ **CLOSED 2026-09-25 (Rev 7).** *Was:* no mechanical agreement check between §4 and `hubCompiler.ts`. **§4.6** now tabulates the per-modality blocks. **`scripts/check-hub-wire-format.ts`** diffs §4's constants and table, the `np_hub_config.h`/`np_hub_types.h` defines, enums and packed-struct layouts, and **the compiler's own output**, which it runs for all 16 modality encodings and decodes at the firmware's field offsets. Falsified on 15 single-corner perturbations (a field reordered, a struct grown or unpacked, a table byte count, a compiler buffer one byte long, a stale compiler version, and so on). The self-test passes an unperturbed copy first. Wired as `tooling-ci.yml:hub-wire-format` (`REQ-FWHUB-28`) | — (closed) | — |
| ~~**`OI-FWHUB-04`**~~ | ✅ **CLOSED 2026-09-25 (Rev 7) — reordered, by Rev 5.** *Was:* on overflow, `uhdr_write()`/`shdr_write()` flushed *before* appending the full buffer, so the sync covered none of it. **Fixed in Rev 5 (#425):** every path now appends and then syncs through `uhdr_drain()`/`shdr_drain()`, and `np_log_backend_tests` covers it (§6.5). Rev 5 left this row open, so Rev 7 records the closure. No further code change | — (closed) | — |
| ~~**`OI-FWHUB-07`**~~ | ✅ **CLOSED 2026-09-14.** Boot-time SHDR zone-auth records were written before the logger was initialised — stamped with session count 0, then discarded by `np_log_init()`'s `s_shdr_pos = 0U`. `np_log_backend_init()` and `np_log_init()` now precede `np_mod_reg_scan()`, which keeps `np_safety_spi_init()`'s `GAIN_SEL` precedence intact, and the misleading comment is corrected. Held by `scripts/check-hub-bringup-order.ts`, **falsified against the pre-fix commit**, not only fixtures | — (closed) | — |
| ~~**`OI-FWHUB-08`**~~ | ✅ **CLOSED 2026-09-14.** The banner and the register said "four tasks"; the code creates five. All three corrected, and the banner's count is now **counted against `xTaskCreate()`** by the same gate rather than read | — (closed) | — |
| ~~**`OI-FWHUB-05`**~~ | ✅ **CLOSED 2026-09-25 (Rev 7).** *Was:* the scan's SHDR auth callback fired per zone slot. **Answer: no records are expected for slots 0–4, and there is nothing to follow on the lattice** (§3.2). The retired slots' records were classified from a ladder Rev 3 hardware lacks (every boot logged five passes). Tiles are inventoried by UID, not authenticated. The callback and its parameter are removed from `np_mod_reg_scan()` / `np_mod_reg_rescan_zone()`. A per-socket SHDR inventory record, if wanted, is a new SHDR field and goes to `OI-FWHUB-10` | — (closed) | — |
| **`OI-FWHUB-06`** | **This document has no approver.** Issued as a design output with `Approved By` blank pending review against §10.3. `21 CFR §820.30(d)` expects design outputs to be reviewed and approved before release. **Rev 7: the labelling half is done.** The header Status, `NP-DHF-001` and the document register now say **DRAFT — pending approval** instead of RELEASED. **Open: the review and the approval**, which only the Principal can give | Principal | Design-control completeness |

---

## 14. Deliverable summary

**What the program is.** The SW-02 FreeRTOS application on the STM32N657: four tasks, one
reassembling transport, one signed-descriptor parser, one slot registry, one session runner, one
UHDR/SHDR logger, one SPI channel to a Class C safety MCU that owns every enable line, and nine
module drivers behind a five-function interface.

**What decides everything.** The hub *requests*; the safety MCU *grants*. Every design choice worth
writing down is downstream of that: why the heartbeat carries the requested mask and not the granted
echo, why electrode area crosses the boundary and the density constant does not, why a hub fault
stops the heartbeat instead of recovering, and why this program can be Class B at all.

**Two rules the code follows that a reader would not guess.** Slot numbers are append-only because a
slot number *is* a Class C charge-monitor channel index. And SHDR timestamp suppression is
unconditional because a conditional redaction leaks its own predicate — the programme has already
paid once for learning that.

**The gap this document exists to make visible.** The socket lattice replaced the zone slots
everywhere except in dispatch. The parser followed, the wire format followed, the module map
followed; `dispatch_command()` did not. The two halves each fail closed, correctly — and their
composition is that **no transcranial PBM protocol can execute on the shipped firmware.** Nothing in
the repository said so before this document, because the document that would have said it did not
exist. That is the shape of the cost `OI-DOC-01` was tracking, and it is why option (1) — author the
specification — was the right resolution rather than retiring the number.

**What writing it down was worth, concretely.** Two live defects in `np_hub_control_app_main()` — a
bring-up ordering that silently discarded every boot-time SHDR zone-auth record, and a banner that
undercounted the task set — neither of which any test could have found, because that function is
ARM-cross-only and nothing had ever read it. Both are fixed here, and both are now held by
`scripts/check-hub-bringup-order.ts`, falsified against the pre-fix commit rather than against
fixtures alone.

**What Rev 2 changed.** The registry the gap named now exists (§3.4): socket commands are dispatched,
all-or-nothing, through their own registry, which owns the cranial enable. **And transcranial PBM still
does not run** — because the same change that removed the barrier exposed the power governor
`NP-HW-HEXTILE-001` §9.3 had always required, which cannot yet be written, and which therefore ships
refusing everything (§5.6, `OI-FWHUB-09`). A gap that had two halves, each documented and neither
connected, is now one function body with its reason written above it.

**What Rev 7 changed.** The wire format's two implementations are now diffed rather than trusted
(§4.6, `scripts/check-hub-wire-format.ts`). The boot scan no longer sends SHDR five authentication passes for zone
modules that cannot exist. And the PBM stub can address a smart tile above socket 4. None of this
lets transcranial PBM run.

**What is deliberately not here.** No verification, no approval, and no requirement the code does not
meet except the four in §10.2 that are marked unmet and carried as open items — chiefly
`OI-FWHUB-01`, which is a capability absence and genuine design work, not a defect this change could
have absorbed.

---

## 15. Revision history

The revision table (Rev 1 – Rev 20, and the Rev 21 row recording this move) is in `docs/reference/np-fw-hub-001-revision-history.md`, moved verbatim. It is history, not requirements: nothing else in this document depends on reading it. Read it before reopening a decision a revision settled.
