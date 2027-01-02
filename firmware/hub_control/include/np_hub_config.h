/*
 * NeurOne Hub Control Program — Configuration Constants
 * Document: NP-FW-HUB-001 Rev 1
 * Target: ST STM32N657 (Cortex-M55, 600 MHz), FreeRTOS
 */

#ifndef NP_HUB_CONFIG_H
#define NP_HUB_CONFIG_H

/* ── Protocol binary format ───────────────────────────────────────────────────── */

#define NP_HUB_PROTO_MAGIC          0x4E504850UL   /* "NPHP" — NeurOne Hub Protocol */
/* "NPHR" — the factory-reset blob, the second blob kind on PROTOCOL_UPLOAD (NP-FW-HUB-001 4.7.1, REQ-FWHUB-102).  Encoded
 * as NP_HUB_PROTO_MAGIC is (a little-endian uint32 at offset 0), and differs from it in the last letter, so each
 * verifier refuses the other's blob as BAD_MAGIC first (4.7.2).  Its layout and version are np_reset_cmd.h's. */
#define NP_HUB_RESET_MAGIC          0x4E504852UL
/* "NPHT" — the new-token blob's magic (NP-FW-HUB-001 4.8.1, REQ-FWHUB-110; OI-PRIV-108), RETIRED with the command (the
 * user's ruling of 2026-12-29 on OI-PRIV-119 Q3, T1).  No verifier reads it: an NPHT blob goes to the descriptor path,
 * which refuses it as BAD_MAGIC.  Kept defined so that no later blob kind takes the value and a token blob signed
 * before the retirement can never verify as that kind. */
#define NP_HUB_TOKEN_MAGIC          0x4E504854UL
/* "NPHU" — the profile-unlock blob, the fourth blob kind on PROTOCOL_UPLOAD (NP-FW-HUB-001 4.9.1, REQ-FWHUB-139;
 * OI-PRIV-34 (NP-PRIV-ANALYSIS-004)).  Encoded as the others are, and differs from each in the last letter; each verifier
 * refuses the others' blobs as BAD_MAGIC first (4.9.2).  Its layout and version are np_profile_cmd.h's. */
#define NP_HUB_PROFILE_MAGIC        0x4E504855UL
/* 4.  v4 adds the 16-byte one-time upload challenge to the end of the header (REQ-FWHUB-97, OI-PRIV-31; the principal,
 * 2026-11-23, option A, built on the principal's instruction of 2026-11-29), which lengthens it from 107 to 123 bytes.
 * A v3 blob is refused as BAD_VERSION; no descriptor has shipped (NP-FW-HUB-001 4.5, REQ-FWHUB-10).
 * 3.  v3 adds the wavelength-rules stamp to the header (SWR-HV-03, OI-WRV-01), which lengthens it from 68 to 107
 * bytes.  Following the v2 precedent below (an explicit new field and a bump over reusing header bytes, the principal,
 * #569), a v2 blob is refused as BAD_VERSION; no descriptor has shipped (NP-FW-HUB-001 §4.5).
 * 2.  v1 was the descriptor with the socket-mask target block and np_mod_tdcs_params_t's
 * electrode_area_mcm2 (OI-CHARGE-04).  v2 adds the hardware version to the header (SWR-HV-08), which
 * lengthens it from 64 to 68 bytes.  No descriptor has shipped; the version is bumped all the same
 * because the principal chose an explicit new field and a bump (#569), so a v1 blob is refused as
 * BAD_VERSION (NP-FW-HUB-001 §4.5).                                          */
#define NP_HUB_PROTO_VERSION        0x0004U
/* NP_HUB_PROTO_UUID_LEN and NP_HUB_PROTO_SIG_LEN come from np_app_wire_constants.h, generated from
 * common/npps/constants.json (group HubDescriptorWire), the one source the apps size the blob from. */
#define NP_HUB_PROTO_CMD_MAX        64U            /* max commands per session */
#define NP_HUB_PROTO_PARAMS_MAX     64U            /* max params bytes per command */

/* ── Command target block (v2) ────────────────────────────────────────────────
 * v1 addressed every command with the single `slot_mask` byte, so a cranial
 * command could name only the five legacy zone-module slots. The helmet is now
 * a lattice of 80 sockets (NP-HEX-ZM-001; firmware addressing in
 * np_module_map.h), which does not fit in five bits and is not a slot at all.
 *
 * v2 therefore gives each command an optional variable-length TARGET BLOCK,
 * carried between the command header and params[]:
 *
 *     [np_proto_cmd_hdr_t] [target_len bytes] [params_len bytes]
 *
 * `target_kind` selects how the block is read (np_proto_target_kind_t in
 * np_hub_types.h). NP_PROTO_TARGET_SLOT keeps target_len 0 and dispatches by
 * the header's `slot_id` — correct for the genuinely fixed slots below. Cranial
 * modules use NP_PROTO_TARGET_SOCKET_MASK: a bitmap with one bit per socket.
 *
 * WHY slot_id AND NOT v1's slot_mask. v1 addressed slots with a uint8_t bitmask
 * and dispatched by `(slot_mask >> slot) & 1`, so slots 8 and above could not be
 * named at all — the VNS clip, the intranasal probe, cervical VNS and every T2
 * unit were unreachable, and the only multi-slot use of the mask was the zone
 * mask that sockets now replace. Each remaining slot is a distinct device with
 * its own parameter struct, so a command has exactly one slot or none. A plain
 * index says that; a mask only invited the 0x01 catch-all that sent every
 * modality to the PBM driver in slot 0.
 *
 * WHY A BITMAP AND NOT AN ADDRESS LIST. Under the inclusive zone-membership
 * rule (np_module_map.h), a socket may belong to more than one zone — the ten
 * midline sockets are in BOTH hemisphere zones of their lobe. A protocol
 * naming "Frontal Left" and "Frontal Right" therefore names sockets 1, 5 and 13
 * twice. In a list that is two entries and two drives of the same module: double
 * J/cm² on a real PBM protocol. In a bitmap the duplicate is not expressible.
 * The dedup guarantee stops being something every producer must remember.
 *
 * Sized to NP_HEXMAP_MAX_SOCKETS (128, the full 7-bit socket domain), NOT to the
 * 80 sockets this shell wires — the wire format must not need a revision when a
 * shell wires more of the domain it already addresses.
 *
 * BIT POSITION IS INDEX SPACE, NOT A SOCKET NUMBER. Bit 0 selects socket 1. A
 * socket NUMBER is 1-based project-wide (NUMBER-1, docs/np_hex_zm_001.md §3.3);
 * this bitmap is exempt because a bit position is an offset, and because the
 * exemption is what makes the sizing work — mapping sockets 1..128 onto bits
 * 1..128 would need a 129th bit, i.e. a 17th byte, or a lattice capped at 127.
 * Producers convert once (hubCompiler.socketBitmap, NPSocketMask) and consumers
 * add the base back before any socket number is shown or logged.
 */
#define NP_HUB_SOCKET_MASK_BYTES    16U   /* 128 bits == NP_HEXMAP_MAX_SOCKETS */
#define NP_HUB_PROTO_TARGET_MAX     NP_HUB_SOCKET_MASK_BYTES

/* ── Module slot identifiers ─────────────────────────────────────────────────── */

/*
 * Slots 0-4: RETIRED zone-module FPC connectors. They named the five legacy
 * zone modules, which the socket lattice replaces. They are kept only so slot
 * numbering (and therefore the NP_SAFETY_EN_* bit assignment and the registry
 * probe table) does not shift under the fixed slots. A v2 protocol MUST NOT set
 * slot_id to one of them; np_protocol_verify_and_parse rejects such a blob, so a
 * stale zone target can no longer reach a module driver. Cranial targeting is by
 * socket mask — see the target block above.
 *
 * Slots 5-18: fixed or accessory-port modules detected by their own mechanisms.
 * These are real single-instance devices, not helmet positions, so they remain
 * slot-addressed.
 */
#define NP_HUB_SLOT_ZONE_0          0U    /* RETIRED — see note above */
#define NP_HUB_SLOT_ZONE_1          1U    /* RETIRED */
#define NP_HUB_SLOT_ZONE_2          2U    /* RETIRED */
#define NP_HUB_SLOT_ZONE_3          3U    /* RETIRED */
#define NP_HUB_SLOT_ZONE_4          4U    /* RETIRED */
#define NP_HUB_SLOT_EEG             5U    /* ADS1299 — fixed hardware, always present */
#define NP_HUB_SLOT_AUDIO           6U    /* planar mag + bone conduction — fixed */
#define NP_HUB_SLOT_VISUAL          7U    /* visual goggles — Hall sensor + IR proximity */
#define NP_HUB_SLOT_VNS_HRV         8U    /* auricular VNS+HRV clip — impedance check */
#define NP_HUB_SLOT_INTRANASAL      9U    /* intranasal Y-probe — optical code + pogo */
#define NP_HUB_SLOT_CVNS            10U   /* cervical VNS (T2) — accessory port */
#define NP_HUB_SLOT_QEEG            11U   /* T2: 21-ch qEEG wet-gel cap */
#define NP_HUB_SLOT_TMS             12U   /* T2: TMS focal figure-8 coil */
#define NP_HUB_SLOT_PBM_1170NM      13U   /* T2: 1170nm deep PBM laser unit */
#define NP_HUB_SLOT_CLIN_TACS       14U   /* T2: 21-ch clinical tACS (≤4mA) */
#define NP_HUB_SLOT_HD_TDCS         15U   /* T2: sLORETA-guided 4×1 HD-tDCS (shares CLIN_TACS HW) */
#define NP_HUB_SLOT_VIBROTACTILE    16U   /* Accessory: 40Hz ± 0.5Hz vibrotactile pad */
/* BES/tACS and tDCS share one driver (np_mod_stim.c) but are separate slots:
 * the safety MCU gates them on separate enable bits (NP_SAFETY_EN_BES_TACS /
 * NP_SAFETY_EN_TDCS) and they carry different parameter structs. Appended at the
 * end so no existing slot number — and so no NP_SAFETY_EN_* bit assignment or
 * registry probe-table index — shifts. */
#define NP_HUB_SLOT_BES_TACS        17U   /* brainwave entrainment / tACS */
#define NP_HUB_SLOT_TDCS            18U   /* cortical priming / tDCS */
#define NP_HUB_SLOT_MAX             19U
#define NP_HUB_ZONE_SLOT_COUNT      5U

/* First slot a v2 protocol may name: slots below this are the retired zone
 * slots, whose work sockets now do. */
#define NP_HUB_SLOT_FIRST_VALID     NP_HUB_ZONE_SLOT_COUNT

/* slot_id value meaning "this command is not slot-addressed". Chosen outside the
 * slot domain so it can never be mistaken for slot 0, the way a zeroed mask
 * could. */
#define NP_HUB_SLOT_NONE            0xFFU

/* ── FreeRTOS task parameters ────────────────────────────────────────────────── */

#define NP_HUB_TASK_PRIO_HEARTBEAT  4U    /* must never miss the 200ms SPI window */
#define NP_HUB_TASK_PRIO_CONTROL    3U    /* session runner and command dispatch */
#define NP_HUB_TASK_PRIO_TELEMETRY  2U    /* telemetry reads and log routing */
#define NP_HUB_TASK_PRIO_DETECT     1U    /* module insertion scan — idle only */

#define NP_HUB_TASK_STACK_HEARTBEAT 256U  /* words */
#define NP_HUB_TASK_STACK_CONTROL   1024U /* words */
#define NP_HUB_TASK_STACK_TELEMETRY 512U  /* words */
#define NP_HUB_TASK_STACK_DETECT    512U  /* words */

/* ── Safety MCU SPI ──────────────────────────────────────────────────────────── */

#define NP_SAFETY_SPI_TIMEOUT_MS    10U
#include "../../common/include/np_spi_wire_types.h"
#include "../../common/include/np_app_wire_constants.h"

/* The NP_SAFETY_EN_* enable bits are in np_spi_wire_types.h — one definition
 * for both processors.  The safety MCU owns the GPIO that physically gates each
 * channel; the main processor cannot enable stimulation without it granting.
 * Audio alone is hub-side: it is not safety-MCU-gated.                       */
#define NP_SAFETY_EN_AUDIO          0U    /* audio not safety-MCU-gated */

/* Acoustic output ceiling, ABSOLUTE: 85 dB SPL at the ear, in the 0.5 dB units of
 * np_mod_audio_params_t.level_half_db (85 x 2 = 170).  NP-HW-AUDIO-001 REQ-AUDIO-19 (OI-AUDIOHW-01).
 * A command above it is REFUSED, never clamped.  Class B code only; audio has no safety-MCU line. */
#define NP_AUDIO_MAX_LEVEL_HALF_DB  170U

/* Highest planar tone frequency, Hz: carrier_hz, and for a binaural or isochronic command carrier_hz plus the
 * beat or pulse rate.  The flat bound of NP-HW-AUDIO-001 REQ-AUDIO-25.  A command above it is REFUSED,
 * never clamped.  Equals AUDIO_MAX_TONE_HZ in common/npps/constants.json
 * (scripts/check-hub-wire-format.ts holds the two together). */
#define NP_AUDIO_MAX_TONE_HZ        1000U

/* The pulse shape of an isochronic command (np_mod_audio_params_t.shape_*, OI-AUDIOHW-19).  The curve codes and the
 * ramp unit codes are the wire's; a code not listed here is refused. */
#define NP_AUDIO_SHAPE_CURVE_NONE          0U   /* every mode but isochronic */
#define NP_AUDIO_SHAPE_CURVE_RAISED_COSINE 1U
#define NP_AUDIO_SHAPE_CURVE_LINEAR        2U
#define NP_AUDIO_SHAPE_RAMP_US             0U   /* shape_ramp is in microseconds */
#define NP_AUDIO_SHAPE_RAMP_PPM            1U   /* shape_ramp is in parts per million of the period */
#define NP_AUDIO_SHAPE_DUTY_PPM_MAX        1000000U

/* The modes, named by what each does (the user, 2026-12-08; NP-CONV-001 §6.1).  The number is the wire's value of the
 * mode byte and nothing else: no comment, test or document names a mode by it, because a number says nothing about what
 * it names and the same number means different things in different fields (audio 1 is isochronic here and binaural in
 * the simulator's audio model; "Mode 3" was both the Autonomous operating mode and the goggles' combined mode). */

/* np_mod_audio_params_t.mode */
#define NP_AUDIO_MODE_BINAURAL      0U   /* a tone in each ear, the two differing by beat_mhz */
#define NP_AUDIO_MODE_ISOCHRONIC    1U   /* one carrier gated at beat_mhz in the stated pulse shape */
#define NP_AUDIO_MODE_PINK_NOISE    2U
#define NP_AUDIO_MODE_BROWN_NOISE   3U
#define NP_AUDIO_MODE_OFF           4U

/* np_mod_audio_hal_set_noise(type, ...) */
#define NP_AUDIO_NOISE_PINK         0U
#define NP_AUDIO_NOISE_BROWN        1U

/* np_mod_visual_params_t.mode.  Only photic driving, EMDR and retinal PBM are accepted (REQ-FWHUB-78 (m)). */
#define NP_VISUAL_MODE_PHOTIC       0U   /* both lenses flash together at freq_hz */
#define NP_VISUAL_MODE_EMDR         1U   /* the left and right lenses alternate at emdr_cadence_dhz */
#define NP_VISUAL_MODE_RETINAL_PBM  2U   /* steady 808 nm, no flashing and no alternation */
#define NP_VISUAL_MODE_COMBINED     3U   /* combined photic and EMDR: no defined light, refused (OI-FWHUB-46) */

/* ── The values of the other enumerated command fields (np_hub_types.h; NP-CONV-001 §6.1, OI-CONV-10) ──────────────
 * Code compares a field against these, never against a bare number, and a comment or a test message names the value.
 * There is one set per field.  The same number means different things in different fields: side 0 is bilateral on
 * the intranasal probe, left on the auricular clip and right on the cervical accessory, and ref_mode 1 is CSD on the
 * 8-channel headset and Cz on the 21-channel cap.  So two fields share a set only when they share one encoding (the
 * two notch fields, the two electrode_pair fields, the two target fields).  The numbers are the wire's and are
 * unchanged; common/npps-core/src/compiler.rs writes the same numbers. */

/* np_mod_pbm_smart_params_t.ch_mask: one bit per LED channel; a bit above NP_PBM_CH_ALL is refused */
#define NP_PBM_CH_660               (1U << 0)
#define NP_PBM_CH_808               (1U << 1)
#define NP_PBM_CH_1064              (1U << 2)
#define NP_PBM_CH_ALL               (NP_PBM_CH_660 | NP_PBM_CH_808 | NP_PBM_CH_1064)

/* np_mod_intranasal_params_t.side */
#define NP_INS_SIDE_BILATERAL       0U
#define NP_INS_SIDE_LEFT            1U
#define NP_INS_SIDE_RIGHT           2U

/* np_mod_eeg_params_t.notch and np_mod_qeeg_21ch_params_t.notch: the mains notch filter.  NP_EEG_NOTCH_MAINS asks the
 * helmet to notch the mains where it is used: it measures the line frequency at the session's start and notches 50 Hz
 * or 60 Hz, or neither when neither shows (the principal, 2026-12-09, OI-NPPS-EEG-01).  It is the only value the
 * compiler writes, because a protocol does not know where it will run and the helmet runs with no device connected
 * (CLAUDE.md §4.6).  The measurement is not built (OI-FWHUB-52): until it is, the driver stores this value as it
 * stores the others, and configures no filter from any of them.  The three fixed values stay for the bench.  Any
 * value above NP_EEG_NOTCH_MAINS is not one the wire names, and is refused at load and at dispatch (REQ-FWHUB-120). */
#define NP_EEG_NOTCH_NONE           0U
#define NP_EEG_NOTCH_50HZ           1U
#define NP_EEG_NOTCH_60HZ           2U
#define NP_EEG_NOTCH_MAINS          3U   /* measured by the helmet at the session's start */

/* np_mod_eeg_params_t.ref_mode: the 8-channel headset's reference, as the protocol authored it (.npps
 * eeg_neurofeedback `reference`, linked ear unless stated).  No driver reads it yet (np_mod_eeg.c ignores the field). */
#define NP_EEG_REF_LINKED_EAR       0U   /* A1 and A2 linked */
#define NP_EEG_REF_CSD              1U   /* current source density */

/* np_mod_qeeg_21ch_params_t.ref_mode: the 21-channel cap's reference.  A different field, with its own encoding. */
#define NP_QEEG_REF_LINKED_EAR      0U   /* A1 and A2 linked */
#define NP_QEEG_REF_CZ              1U
#define NP_QEEG_REF_AVERAGE         2U

/* np_mod_eeg_params_t.adaptive_out: which outputs follow the EEG, one bit each */
#define NP_EEG_ADAPT_NONE           0U
#define NP_EEG_ADAPT_PBM_FREQ       (1U << 0)
#define NP_EEG_ADAPT_AUDIO_FREQ     (1U << 1)

/* np_mod_bes_tacs_params_t.site_a and site_b, np_mod_tdcs_params_t.anode_site and cathode_site: a site code, the site's
 * place in the hardware profile's TES_SITES for the descriptor's version (NP_HW_V<N>_TES_SITE_*, np_hw_profiles.h).  No
 * code is defined here: the codes are the profile's, one list per hardware version.  The three-pair code (F3-F4, P3-P4,
 * Fz-Pz) and the polarity byte it needed are gone; the order of the two sites is the polarity (REQ-FWHUB-133). */

/* np_mod_bes_tacs_params_t.waveform */
#define NP_BES_WAVE_SINE            0U
#define NP_BES_WAVE_BIPHASIC_SQUARE 1U

/* np_mod_vns_hrv_params_t.side: the auricular clip */
#define NP_VNS_SIDE_LEFT            0U
#define NP_VNS_SIDE_RIGHT           1U
#define NP_VNS_SIDE_BILATERAL       2U

/* np_mod_vns_hrv_params_t.hrv_proto is an np_hrv_protocol_t, handed to the HRV library as it stands: its values are
 * NP_HRV_PROTO_* (firmware/hrv_biofeedback/include/np_hrv_types.h), and no second set is defined here. */

/* np_mod_visual_params_t.wl_select: the lens LEDs' wavelength */
#define NP_VISUAL_WL_660            0U
#define NP_VISUAL_WL_808            1U
#define NP_VISUAL_WL_BOTH           2U

/* np_mod_visual_params_t.shade_req */
#define NP_VISUAL_SHADE_NONE        0U
#define NP_VISUAL_SHADE_S1_OPAQUE   1U

/* np_mod_cvns_params_t.side: the cervical accessory.  Not the library's electrode_config, which numbers the same
 * three choices differently (NP_CVNS_ELECTRODES_*, np_cvns_types.h); np_mod_cvns_build_config() maps one to the other. */
#define NP_CVNS_SIDE_RIGHT          0U
#define NP_CVNS_SIDE_LEFT           1U
#define NP_CVNS_SIDE_BILATERAL      2U

/* np_mod_tms_params_t.protocol */
#define NP_TMS_PROTO_RTMS           0U   /* repetitive TMS */
#define NP_TMS_PROTO_TBS            1U   /* theta burst */
#define NP_TMS_PROTO_ITBS           2U   /* intermittent theta burst */

/* np_mod_tms_params_t.target and np_mod_hd_tdcs_params_t.target: the cortical target */
#define NP_STIM_TARGET_DLPFC_L      0U
#define NP_STIM_TARGET_DLPFC_R      1U
#define NP_STIM_TARGET_VLPFC_L      2U
#define NP_STIM_TARGET_ACC          3U
#define NP_STIM_TARGET_MPFC         4U
#define NP_STIM_TARGET_M1_L         5U
#define NP_STIM_TARGET_M1_R         6U

/* np_mod_clin_tacs_params_t.waveform */
#define NP_CLIN_TACS_WAVE_SINE            0U
#define NP_CLIN_TACS_WAVE_BIPHASIC_SQUARE 1U
#define NP_CLIN_TACS_WAVE_TRIANGLE        2U

/* np_mod_vibrotactile_params_t.sync_flags: one bit each */
#define NP_VIBRO_SYNC_AUDIO         (1U << 0)
#define NP_VIBRO_SYNC_VISUAL        (1U << 1)

/* HD-tDCS electrode geometry for the charge-limit command (OI-CHARGE-02): the
 * 3.5mm Ag/AgCl sintered electrode, 0.0962 cm².  OI-HWPROF-01 (1): no longer a
 * constant here.  It is HD_TDCS_ELECTRODE_AREA_CM2 in the hardware profile of
 * each helmet hardware version (hardware/profiles/hw-v<N>.json), and the hub
 * reads it from np_hw_profiles.h, which scripts/sync-constants.ts writes from
 * that file: hd_tdcs_electrode_area_mcm2, in milli-cm² and FLOORED (0.0962 ×
 * 1000 = 96.2 → 96) so the safety MCU's derived limit (40µC/cm² × 96 = 3840nC
 * = 3.84µC) never exceeds the true 40µC/cm² ceiling.                         */

/* ── Electrode geometry for the channels that do not author their own ────────
 *
 * OI-HWPROF-01 (1): THE FIGURES ARE NOT HERE.  Each is a hardware design
 * constant of the helmet hardware version (hardware/profiles/hw-v<N>.json:
 * TES_PAD_AREA_CM2, VNS_ELECTRODE_AREA_CM2, CERVICAL_VNS_ELECTRODE_AREA_CM2),
 * and np_chan_decl.c reads them from np_hw_profiles.h, generated from those
 * files, for the version the descriptor was compiled for.  They used to be
 * hand-written here, agreeing with the apps' figures by inspection only.  What
 * follows is why a fixed part's area may be held by the device at all, and
 * the margins, both unchanged.
 *
 * ⚠ PROVISIONAL — NOT MEASURED.  Recorded as OI-CHARGE-07, and marked here in
 * the same style as NP_IMP_SENSE_R_OHM ("UNCALIBRATED placeholder") and the
 * NTC pin map, because a number that looks like a datasheet value and is not
 * one is worse than an obviously provisional one.
 *
 * WHY THESE ARE FIRMWARE CONSTANTS AT ALL, when OI-CHARGE-04 exists precisely
 * to stop software assuming an electrode area: the tDCS pad is a CONSUMABLE
 * THE USER CHOOSES, so its area is a protocol-authoring fact and must travel
 * in the signed descriptor.  The BES pads, the auricular clip and the cervical
 * collar are FIXED PARTS OF THE PRODUCT — the user cannot substitute them —
 * so their area is a property of the device, which firmware may legitimately
 * hold.  That distinction, not convenience, is the line.
 *
 * FAIL-SAFE DIRECTION: a SMALLER declared area yields a SMALLER charge budget,
 * so these values may be revised DOWN freely and may only be revised UP
 * against a measurement.  They are deliberately at or below the plausible
 * physical size for that reason.
 *
 * What each is up against, at the per-phase ceiling and the modality's rated
 * maximum — the margin is large everywhere except the bottom of the tACS band,
 * which is a real physical result and not a units artifact:
 *   BES/tACS  1 mA, 0.5 Hz sine  → 636 µC/phase ÷ 25 cm² = 25.5 µC/cm² (64% of 40)
 *   BES/tACS  1 mA, 40 Hz sine   →   8 µC/phase ÷ 25 cm² =  0.3 µC/cm²
 *   VNS       2 mA, 250 µs pulse → 0.5 µC/phase ÷ 0.5 cm² = 1.0 µC/cm² (an example dose; the ceiling is now 40 mA, #554)
 *   CVNS      2 mA, 1000 µs      → 2.0 µC/phase ÷ 2.0 cm² = 1.0 µC/cm²
 */
/* OI-MMSOCK-02 (2026-09-23): BES/tACS is now GATED on this area — the hub arms
 * NP_SESSION_STATUS_GEOM_REQ_BES for every BES/tACS session and always sends it
 * (np_chan_decl.c), so the safety MCU never applies its own fallback to BES.
 * It stays a device constant because T1 tES stays on the fixed pads
 * (NP-FW-MMSOCK-001 P-1); a lattice electrode's area comes with a tES socket
 * target (OI-MMSOCK-10), not from here.  On version 1: the tES pad 25 cm²
 * (also the tDCS pad, NP-NPPS-REF-001 §4.5), the auricular clip 0.5 cm², the
 * cervical collar 2 cm², all PROVISIONAL (UC-006).                           */

/* HD-tDCS montage codes (np_mod_hd_tdcs_params_t.montage).  Ring and bilateral
 * 4×1 use the 3.5mm small electrodes; standard 2-electrode uses the default
 * 25cm² pad (no charge-limit override needed).                               */
#define NP_HD_MONTAGE_RING_4X1       0U
#define NP_HD_MONTAGE_BILATERAL_4X1  1U
#define NP_HD_MONTAGE_STANDARD_2EL   2U

/* ── Cervical VNS re-enable manager (OI-CVNS-HUB-01) ──────────────────────────
 * The hub asserts NP_SESSION_STATUS_CVNS_REENABLE only when ALL THREE gates
 * pass: 30s lockout elapsed since the hub observed the cardiac cutoff +
 * explicit app confirmation + fresh hub-side impedance check passed.        */

/* Gate 1: hub-side lockout, measured from the heartbeat reply in which the hub
 * first observed NP_SAFETY_STATUS_CARDIAC.  The duration is the safety MCU's own
 * NP_CARDIAC_LOCKOUT_MS (np_shared_constants.h, one definition); because the hub observation lags the MCU cutoff by
 * ≤1 heartbeat (200ms), the hub window always contains the MCU window.      */
/* (No separate hub constant: the lockout is NP_CARDIAC_LOCKOUT_MS.)         */

/* Gate 3: max wait for the hub-side impedance measurement to complete before
 * failing closed (back to AWAIT_CONFIRM).                                   */
#define NP_CVNS_REENABLE_IMP_TIMEOUT_MS    5000U

/* Bounded assertion: max time the re-enable bit may stay asserted while the
 * safety MCU has not cleared CARDIAC (10 heartbeats).  On expiry the hub
 * deasserts and requires a fresh confirmation + impedance pass.             */
#define NP_CVNS_REENABLE_ASSERT_TIMEOUT_MS 2000U

/* SHDR cervical VNS event codes for np_log_shdr_fault().  Flags only — no HR/RR
 * values.  Only a code that reports the DEVICE may be written: a safety interlock
 * that trips on a reading of the wearer is UHDR (the principal, 2026-11-23,
 * OI-PRIV-22 (NP-PRIV-ANALYSIS-004); data-architecture-detail.md §5.1).  Callers pass 0 for the timestamp
 * argument, but note that is belt-and-braces, NOT the mechanism: np_log_shdr_fault()
 * discards `session_ms` for EVERY caller and every fault type (see
 * np_session_log.c), because fault event timing is UHDR.  The suppression here
 * is therefore UNCONDITIONAL — it does not depend on the fault being cardiac,
 * and so discloses nothing about which fault occurred.  Contrast the fault-latch
 * defect corrected 2026-08-12, where zeroing a field only for cardiac faults made
 * the redaction itself a cardiac oracle (CLAUDE.md §5.1).                    */
/* 0xC1 (CUTOFF) is RETIRED and never reused (REQ-FWHUB-91; the principal's ruling
 * on OI-PRIV-22 (NP-PRIV-ANALYSIS-004), 2026-11-23).  It said a heart-rate step
 * cut neck stimulation: an interlock tripped by a reading of the wearer.  SHDR
 * now learns only that a session or channel stopped early, for any cause
 * (REQ-FWHUB-89 (c)).  A firmware image older than this change may have
 * written 0xC1; fleet ingest must not give it a new meaning. */
/* 0xC2–0xC6 are RETIRED and never reused (OI-PRIV-28 of NP-PRIV-ANALYSIS-004,
 * REQ-FWHUB-91).  They were
 * CONFIRM_OPEN, IMP_FAILED, IMP_TIMEOUT, REENABLED and ASSERT_TIMEOUT: the
 * re-enable lifecycle after a cardiac cutoff.  Each follows a cutoff, and four
 * of them only after the wearer confirmed resumption, so in sequence they told
 * SHDR whether the person resumed neck stimulation after a cardiac event and
 * how often skin contact failed — a fact about the person, not the device
 * (CLAUDE.md §5.1).  They are written nowhere now; the app sees the live
 * re-enable state in CVNS_FAULT_STATUS byte 1 (np_cvns_fault_summary.h).
 * Since 2026-11-23 no lifecycle event reaches SHDR (0xC1 retired above).  A
 * firmware image older than this change may still have written 0xC2–0xC6;
 * fleet ingest must not give them a new meaning. */
/* 0xC7 — RETIRED, never reused (OI-PRIV-40, NP-PRIV-ANALYSIS-004, GitHub #968;
 * NP-FW-HUB-001 §6.3).  It was NP_CVNS_SHDR_EV_IMP_CROSSVAL, the flag that the
 * hub-side and safety-MCU per-electrode impedance measurements disagreed
 * (OI-CVNS-HUB-11).  The principal ruled on 2026-11-23 that the in-session
 * impedance check, and everything derived from it, is UHDR: it measures through
 * the wearer and cannot tell a device fault from placement.  The fail-closed
 * block stays (np_mod_cvns.c cvns_impedance_crossval_fail); nothing about it is
 * written to SHDR.  A firmware image older than this change may still have
 * written 0xC7; fleet ingest must not give it a new meaning.                  */

/* ── Commanded-versus-delivered stimulation cross-check (OI-FMEA-09) ──────────
 *
 * np_stim_xcheck.c compares delivered current (OI-STIM-06) against commanded
 * current, and raises NP_STIM_SHDR_EV_DELIVERY_DIVERGENCE on a sustained
 * excess.  FMEA-M03-02's residual score depends on it (NP-FMEA-001 §3.3).
 *
 * ⚠ UNVALIDATED PLACEHOLDERS — NOT DERIVED.  No threshold has been set for this
 * cross-check (NP-HW-TACSDRV-001 §5.3: "follows from the divergence threshold
 * OI-FMEA-09 sets, which is not yet set").  The values below were chosen only
 * to be clear of plausible read-back error and to reject a single noisy
 * sample.  They trace to no measurement, so this block is NOT a requirement
 * (NP-CONV-001 §7.1).  They get replaced once a threshold is derived from the
 * sense path's measured accuracy and the charge headroom the ceiling can spend
 * before the flag.  That derivation is the open part of OI-FMEA-09.
 *
 * Excess = delivered > bound + max(bound × TOL_PCT / 100, FLOOR_UA).        */
#define NP_STIM_XCHECK_TOL_PCT          10U   /* % of commanded — PLACEHOLDER  */
#define NP_STIM_XCHECK_FLOOR_UA         100U  /* µA absolute floor — PLACEHOLDER */
#define NP_STIM_XCHECK_CONSECUTIVE      3U    /* snapshots (1 s apart) — PLACEHOLDER */

/* After a stop the cross-check holds the previous level this long and no longer (np_stim_xcheck_cut()): until the safety
 * MCU takes the line away.  A stop withdraws the channel's enable request, and
 *   - the withdrawn request goes out on the next heartbeat, at most NP_SAFETY_HEARTBEAT_MS later: the heartbeat task sends
 *     the requested mask on every beat, at that period (np_hub_control_main.c, vTaskDelayUntil);
 *   - the MCU drops the line within NP_SAFETY_CUTOFF_MS of that beat.  It polls for a beat and checks its watchdog in the
 *     same loop pass and writes every enable line at that pass's end (np_safety_main.c, np_gpio_mgr_apply), so the cutoff
 *     bound CLAUDE.md §4.2 and NP-DT-001 DI-SAFE-02 set for a watchdog expiry holds for a withdrawn request too.  The bound
 *     is specified, not measured (NP-FMEA-001 OI-FMEA-01 measures it on the bench).
 * The hold is derived, so it moves with either figure.  Once the line is off the bound is the commanded zero.  What the
 * read-back may show after that (the output falling to zero, the sense path settling) has no derivation or measurement, so
 * no allowance is made for it: OI-FMEA-09 (5). */
#define NP_SAFETY_CUTOFF_MS             50U
#define NP_STIM_XCHECK_CUT_HOLD_MS      (NP_SAFETY_HEARTBEAT_MS + NP_SAFETY_CUTOFF_MS)

/* SHDR event code for np_log_shdr_fault(): delivered stimulation current
 * exceeded commanded on this slot.  A flag only: no current, no magnitude, no
 * timestamp (the logger discards session_ms for every caller).  Distinct from
 * the 0xC_ cervical VNS codes and from the negated np_hub_status_t codes the
 * runner logs for refused commands.                                          */
#define NP_STIM_SHDR_EV_DELIVERY_DIVERGENCE 0xD1U

/* Safety MCU status bits that make a fault NON-recoverable in-session.  A
 * heartbeat reply with NP_SAFETY_STATUS_CARDIAC set and none of these bits is
 * a recoverable cardiac cutoff: the hub holds the session and runs the CVNS
 * re-enable flow instead of aborting.  (CUTOFF and IMPEDANCE are expected
 * companions of a cardiac event and do not force an abort by themselves.)   */
#define NP_CVNS_NONRECOVERABLE_FAULTS   (NP_SAFETY_STATUS_FAULT    | \
                                         NP_SAFETY_STATUS_WATCHDOG | \
                                         NP_SAFETY_STATUS_THERMAL  | \
                                         NP_SAFETY_STATUS_CHARGE)

/* NP_SAFETY_STATUS_* (heartbeat reply flags) are in np_spi_wire_types.h. */

/* ── Session runner ───────────────────────────────────────────────────────────── */

#define NP_RUNNER_TICK_MS           5U    /* runner loop granularity */
#define NP_RUNNER_TELEM_INTERVAL_MS 1000U /* per-module telemetry snapshot rate */
#define NP_RUNNER_SHUTDOWN_MS       5000U /* max wait for graceful module shutdown */

/* ── Logging ──────────────────────────────────────────────────────────────────── */

#define NP_LOG_UHDR_FLUSH_MS        30000U /* UHDR flush to eMMC interval */
#define NP_LOG_SHDR_FLUSH_MS        5000U  /* SHDR flush interval */
#define NP_LOG_RECORD_MAX_LEN       512U

/* EEG ring buffer — 500Hz × 8ch × 3 bytes (24-bit) = 12000 bytes/s. */
#define NP_EEG_RING_SAMPLES         4000U  /* ~8s headroom before oldest data overwritten */
#define NP_EEG_SAMPLE_BYTES         3U     /* 24-bit ADS1299 output */

/* T2 qEEG — 21-channel wet-gel 10-20 + FC3/4 + Oz + A1/A2 */
#define NP_QEEG_CHANNELS            21U
#define NP_QEEG_SAMPLE_RATE_HZ      500U

/* ── Module detection (idle-mode polling intervals) ───────────────────────────── */

#define NP_DETECT_ZONE_POLL_MS      50U
#define NP_DETECT_ACCESSORY_POLL_MS 500U  /* VNS, intranasal, CVNS */
#define NP_DETECT_VISUAL_POLL_MS    200U  /* Hall sensor poll */

/* The photoparoxysmal risk zone for photic driving, in whole hertz, inclusive (OI-FWHUB-29, REQ-FWHUB-65):
 * NP_VISUAL_PPX_RISK_MIN_HZ to NP_VISUAL_PPX_RISK_MAX_HZ, 1 to 65 Hz.  The two edges are not written here: they are
 * VISUAL_HIGH_RISK_MIN_HZ / VISUAL_HIGH_RISK_MAX_HZ in common/npps/constants.json, the numbers the protocol validator and
 * the apps use, and scripts/sync-constants.ts generates them into np_app_wire_constants.h (included above), so the firmware
 * and the validator cannot disagree (OI-FWHUB-38).  The goggles refuse photic driving inside the zone until the Oz detector
 * exists.  The upper edge is 65 Hz since 2026-12-07 (the principal, OI-FWHUB-40; 60 Hz from 2026-11-25, OI-FWHUB-37, and
 * 30 Hz before), and the lower edge 1 Hz, not 3, since 2026-11-29 (the principal, OI-FWHUB-38 part 2); the citations are in
 * the JSON notes (OI-FWHUB-38 part 1, OI-FWHUB-40). */
#if !defined(NP_VISUAL_PPX_RISK_MIN_HZ) || !defined(NP_VISUAL_PPX_RISK_MAX_HZ)
#error "np_app_wire_constants.h must define the photic zone edges: run bun scripts/sync-constants.ts"
#endif

/* Photic driving in the zone: photic driving and the combined mode drive at freq_hz, in whole hertz.  Evaluates its
 * arguments more than once.  The combined mode is refused at load and at dispatch since 2026-12-08 (REQ-FWHUB-78 (m),
 * OI-FWHUB-46); it stays in this macro and the next so the zone refusal does not rest on that one. */
#define NP_VISUAL_PPX_PHOTIC_ZONE(mode, hz)                                           \
    ((((mode) == NP_VISUAL_MODE_PHOTIC) || ((mode) == NP_VISUAL_MODE_COMBINED)) &&    \
     ((hz) >= NP_VISUAL_PPX_RISK_MIN_HZ) && ((hz) <= NP_VISUAL_PPX_RISK_MAX_HZ))

/* EMDR alternation in the zone (REQ-FWHUB-65 (b), the principal, 2026-12-07, OI-FWHUB-41): EMDR and the combined mode
 * alternate the left and right lenses at emdr_cadence_dhz, in tenths of a hertz, one full left-right cycle per
 * period.  Each lens flashes once a cycle and each eye's flash reaches both hemispheres, so the rate counted is the flash
 * rate across the whole field, two flashes a cycle: 2 x cadence, here in tenths of a hertz.  It is in the zone when it is
 * from NP_VISUAL_PPX_RISK_MIN_HZ to NP_VISUAL_PPX_RISK_MAX_HZ inclusive, so a cadence of 0.5 Hz (one flash a second
 * across the field) is refused and 0.4 Hz is not.  A cadence of 0 runs no alternation.  Evaluates its arguments more than
 * once. */
#define NP_VISUAL_EMDR_FIELD_DHZ(cadence_dhz)  (2U * (uint32_t)(cadence_dhz))
#define NP_VISUAL_PPX_EMDR_ZONE(mode, cadence_dhz)                                    \
    ((((mode) == NP_VISUAL_MODE_EMDR) || ((mode) == NP_VISUAL_MODE_COMBINED)) &&      \
     (NP_VISUAL_EMDR_FIELD_DHZ(cadence_dhz) >= 10U * (uint32_t)NP_VISUAL_PPX_RISK_MIN_HZ) && \
     (NP_VISUAL_EMDR_FIELD_DHZ(cadence_dhz) <= 10U * (uint32_t)NP_VISUAL_PPX_RISK_MAX_HZ))

/* The rule itself, used by the load check (np_protocol_photic_admit, REQ-FWHUB-66) and by the goggles at dispatch
 * (np_mod_visual_control, REQ-FWHUB-65): a goggles command is in the zone when it drives photically there (photic driving
 * and the combined mode) or alternates there (EMDR and the combined mode).  Retinal PBM neither flashes at freq_hz nor alternates; how its duty is
 * dimmed is OI-FWHUB-45.  Evaluates its arguments more than once. */
#define NP_VISUAL_PPX_ZONE(mode, hz, cadence_dhz)                                     \
    (NP_VISUAL_PPX_PHOTIC_ZONE((mode), (hz)) || NP_VISUAL_PPX_EMDR_ZONE((mode), (cadence_dhz)))

/* ── IRLT regulatory gate ───────────────────────────────────────────────────── */

/* Invisible Retinal Light Therapy (IRLT; NIR retinal walk, 808-830nm daily retinal PBM) must be gated by this
 * compile-time flag. Must remain 0 until the RISK-03 Q-13 regulatory opinion
 * letter is received. See NP-FW-EMMC-002 Rev 1 §F and NP-REG-PBM1064-001 Q-13. */
#define NP_IRLT_REGULATORY_CLEARED  0

/* REQ-FWHUB-22 (b), (c): true for a goggles parameter block that asks for IRLT while it is compiled out.  Used by the load
 * check (np_protocol_irlt_admit) and by the goggles at dispatch (np_mod_visual_control), so the two cannot disagree. */
#define NP_VISUAL_IRLT_REFUSED(irlt_enable)  ((NP_IRLT_REGULATORY_CLEARED == 0) && ((irlt_enable) != 0U))

#endif /* NP_HUB_CONFIG_H */
