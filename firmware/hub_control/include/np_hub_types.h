/*
 * NeurOne Hub Control Program — Type Definitions
 * Document: NP-FW-HUB-001 Rev 1
 *
 * Defines the protocol binary format, module type enum, per-module parameter
 * structs, session state, telemetry records, and all shared types used by
 * np_module_registry, np_protocol, np_session_runner, and np_session_log.
 */

#ifndef NP_HUB_TYPES_H
#define NP_HUB_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "np_hub_config.h"
#include "../../common/include/np_app_wire_constants.h"   /* NP_GATT_DEVICE_SERIAL_LEN, generated from common/npps/constants.json */

/* ═══════════════════════════════════════════════════════════════════════════════
 * Status codes
 * ═══════════════════════════════════════════════════════════════════════════════ */

typedef enum {
    NP_HUB_OK                       =  0,
    NP_HUB_ERR_GENERIC              = -1,
    NP_HUB_ERR_INVALID_ARG          = -2,
    NP_HUB_ERR_NOT_PRESENT          = -3,   /* module not detected */
    NP_HUB_ERR_BAD_MAGIC            = -4,
    NP_HUB_ERR_BAD_VERSION          = -5,
    NP_HUB_ERR_BAD_SIGNATURE        = -6,   /* Ed25519 verification failed */
    NP_HUB_ERR_WRONG_DEVICE         = -7,   /* protocol serial != this device */
    NP_HUB_ERR_CMD_TOO_MANY         = -8,
    NP_HUB_ERR_PARAMS_TOO_LONG      = -9,
    NP_HUB_ERR_SAFETY_REJECTED      = -10,  /* safety MCU denied enable */
    NP_HUB_ERR_SAFETY_FAULT         = -11,  /* safety MCU reported fault */
    NP_HUB_ERR_TIMEOUT              = -12,
    NP_HUB_ERR_SESSION_ACTIVE       = -13,
    NP_HUB_ERR_NO_SESSION           = -14,
    NP_HUB_ERR_LOG_FULL             = -15,
    NP_HUB_ERR_MOD_INIT             = -16,
    NP_HUB_ERR_MOD_FAULT            = -17,
    NP_HUB_ERR_POWER_BUDGET         = -18,  /* PBM load refused by np_pbm_power_admit (OI-HEXTILE-09) */
    /* OI-UPG-01 / REQ-UPG-01: the protocol uses a T2 modality and the safety
     * MCU reports this unit's signed tier identity as T1.  This is F4
     * (NP-PWRSRC-001 §6.3): no module, supply or purchase for THIS unit clears
     * it, so it must never be presented as a missing module (F1). */
    NP_HUB_ERR_TIER_F4              = -19,
    /* The protocol uses a T2 modality and no valid tier report has arrived
     * from the safety MCU yet.  Not F4 — nothing is known to be wrong; retry
     * after the first heartbeat.  Refused meanwhile: fail closed. */
    NP_HUB_ERR_TIER_UNVERIFIED      = -20,
    /* NP-SOUP-LFS-001 Rev 4 §13 — the Config store (np_cfg_store.h).
     * STORE_BUSY:      a second handle on a file that is already open
     *                  (OI-LFS-06; the condition upstream 488e84bb fixed).
     * STORE_IO:        the block device failed a read.  Reported as an
     *                  ABSENCE, never retried, and the instance is remounted
     *                  before its next use (OI-LFS-09, upstream #1205).
     * STORE_INTEGRITY: the bytes were read and failed the caller's content
     *                  check — also an absence (OI-LFS-09, upstream #1164). */
    NP_HUB_ERR_STORE_BUSY           = -21,
    NP_HUB_ERR_STORE_IO             = -22,
    NP_HUB_ERR_STORE_INTEGRITY      = -23,
    /* NP-SOUP-LFS-001 Rev 7 §13.10 (OI-LFS-11): a UHDR session file with this
     * counter already exists.  Session files are created exclusively and never
     * reopened, so this is how a reused counter is reported — distinctly, so the
     * logger can move to the next unused counter instead of losing the session. */
    NP_HUB_ERR_LOG_EXISTS           = -24,
    /* The factory-reset boot check did not permit UHDR/SHDR this boot
     * (RESUME_FAILED or UNKNOWN), so no stimulation session is admitted:
     * a session is never run without its records (OI-NVRAM-19, option b).
     * Clears only at a boot the check permits. */
    NP_HUB_ERR_BOOT_REFUSED         = -25,
    /* The protocol is ramping up (session start or resume): a pause is not accepted until every ramp has finished.
     * Reaches the app as ATT 0x82, so it can say why (SWR-SS-05). */
    NP_HUB_ERR_RAMPING              = -26,
    /* SWR-HV-08: the protocol was compiled for another hardware version than this helmet's (the one the safety MCU
     * reports from its verified record).  An ordinary refusal with its own status the app can show, not a fault.
     * The statuses -27 and -28 are the principal's decision, 2026-10-29 (SWR-HV-08). */
    NP_HUB_ERR_HW_VERSION_MISMATCH  = -27,
    /* No valid report has arrived from the safety MCU yet, so this helmet's hardware version is not known (the
     * hub's own value is only the SWR-HV-07 default, which would state a layout the helmet may not have).  Not a
     * mismatch: retry after the first heartbeat.  Refused meanwhile: fail closed. */
    NP_HUB_ERR_HW_VERSION_UNVERIFIED = -28,
    /* REQ-FWHUB-64 (OI-FWHUB-27; the Principal, 2026-11-02): the hub holds no socket layout for this helmet's
     * hardware version, or the one it bound at bring-up is another version's, so it does not know which socket
     * addresses this helmet has and runs no session.  Not a protocol mismatch (SWR-HV-08 says the protocol is for
     * another version) and not "retry" (UNVERIFIED): nothing the person sends changes it, and a later heartbeat
     * does not either.  It reaches the app as reason 29 in the upload-check frame (|status|).  OI-HWPROF-01 (1): the
     * same status when the hub holds no hardware profile for the version (np_chan_decl_admit), so it cannot look up
     * the fixed electrode areas: the same cause (the firmware does not know this version) and the same remedy. */
    NP_HUB_ERR_NO_LAYOUT            = -29,
    /* REQ-FWHUB-66 (OI-FWHUB-29; the principal, option A): the protocol drives the goggles photically (photic driving or the combined mode)
     * at a frequency in the photoparoxysmal risk zone, 1 to 65 Hz, which the hub refuses outright until the Oz detector
     * exists.  Refused at load so the person learns it when they send the protocol, not when the session runs.  Nothing
     * the helmet does changes it: the author must change the frequency.  Reason 30 in the upload-check frame. */
    NP_HUB_ERR_PHOTIC_ZONE          = -30,
    /* REQ-FWHUB-64: the protocol names a socket address this helmet does not have.  Was NP_HUB_ERR_INVALID_ARG, which
     * the apps could only call malformed; it is something the author can fix (make the protocol again for this helmet),
     * so it has its own status.  Reason 31 in the upload-check frame. */
    NP_HUB_ERR_BAD_ADDRESS          = -31,
    /* OI-SIMFW-47 (the principal, 2026-11-10: the firmware reports which check failed).  A module driver's own safety check used
     * to refuse with the one code NP_HUB_ERR_SAFETY_REJECTED (-10) whatever it was; each check now has its own, so a screen can
     * say which.  -10 stays for the refusals this list does not split (cervical VNS lockout and re-enable confirm window).
     * These are DEVICE-LOCAL statuses: they reach a caller of the driver (the app, the simulator) and are never written to the
     * SHDR device-health log, whose fault code for a slot-addressed command is the one generic abort reason, so a closed eye or a
     * lost contact is not recorded against the device (CLAUDE.md section 5.1).  Single owner: this header (REQ-FWHUB-77). */
    NP_HUB_ERR_PPX_HALT             = -32,  /* goggles: the photoparoxysmal detector has halted photic driving */
    NP_HUB_ERR_PPX_BLIND            = -33,  /* goggles: photic driving in the zone is permitted but the detector cannot see (REQ-FWHUB-69) */
    NP_HUB_ERR_GOGGLE_LIFT_UNARMED  = -34,  /* goggles: the Hall lift interrupt is not armed, so a lift could not be taken back */
    NP_HUB_ERR_GOGGLES_NOT_SEATED   = -35,  /* goggles: not in the wear position (Hall sensor), or lifted during the command */
    NP_HUB_ERR_EYE_NOT_OPEN         = -36,  /* goggles: a retinal mode with the eye not open (IR proximity) */
    NP_HUB_ERR_MPE_CHECK            = -37,  /* goggles: the IEC 62471 exposure check failed */
    NP_HUB_ERR_SLEEVE_NOT_AUTH      = -38,  /* intranasal probe: the sleeve is not authenticated */
    NP_HUB_ERR_CONTACT_NOT_CONFIRMED = -39, /* auricular VNS clip: contact impedance not finite or outside the window */
    /* REQ-FWHUB-78 (g) (the principal, 2026-11-11: the load-time refusal has a status of its own).  The protocol holds a
     * command whose value is outside a limit the hub holds (a current, a ramp, a duty, a frequency, a level, a gain code),
     * so np_runner_load() refuses the whole protocol and nothing is started.  One status for every such limit: it does not
     * say which.  Was NP_HUB_ERR_INVALID_ARG, which the apps can only call a descriptor built wrongly.  Reason 40 in the
     * upload-check frame.  A driver that meets the same value at dispatch still answers NP_HUB_ERR_INVALID_ARG. */
    NP_HUB_ERR_OUTSIDE_LIMIT        = -40,
    /* REQ-FWHUB-78 (k) (the principal, 2026-11-11: keep the two cervical refusals as STRUCTURAL checks, each with a clear
     * message of its own).  Neither is a limit: each is a block the cervical VNS library cannot represent.
     * TOO_SHORT: the block is no longer than the library's ramp-up plus ramp-down, so it has no time at the authored
     * level (a block with no length at all is this too).  TOO_LONG: the block is longer than the library's 16-bit
     * seconds field can carry (65,535 s).  np_runner_load() refuses the protocol with these, reasons 41 and 42 in the
     * upload-check frame; nothing is started. */
    NP_HUB_ERR_CVNS_BLOCK_TOO_SHORT = -41,
    NP_HUB_ERR_CVNS_BLOCK_TOO_LONG  = -42,
    /* REQ-FWHUB-85 (a), OI-PRIV-37 (NP-PRIV-ANALYSIS-004).  NOT A FAULT.  np_runner_run() returns it for a session that
     * ended early because the person stopped it (NP_ABORT_USER) or because a pause outlasted the owner's limit
     * (NP_ABORT_PAUSE_TIMEOUT).  Both ends were asked for, so neither lights the red fault indicator.  Every other abort
     * reason is a fault and still returns NP_HUB_ERR_SAFETY_FAULT.  It is a session-end status only: it never reaches the
     * upload-check frame or any log record (the record carries abort_reason, unchanged). */
    NP_HUB_ERR_STOPPED              = -43,
    /* REQ-FWHUB-90 (b), (c); OI-PRIV-31 (NP-PRIV-ANALYSIS-004) (the principal, 2026-11-24: the refusal has a status of its own).
     * The helmet cannot read its own device serial, or reads it as all zero (never provisioned, or a blank Config value), so
     * the device-serial replay guard cannot show a descriptor was signed for this helmet and refuses it.  Not WRONG_DEVICE
     * (-7): the protocol is not known to be for another helmet; this helmet does not know which helmet it is.  Nothing the
     * person sends changes it.  Reason 44 in the upload-check frame. */
    NP_HUB_ERR_SERIAL_UNKNOWN       = -44,
    /* REQ-FWHUB-97 (d); OI-PRIV-31 (NP-PRIV-ANALYSIS-004) (the principal, 2026-11-23, option A: a copy of a signed descriptor uploaded
     * again is refused).  The descriptor does not carry the one-time upload challenge this hub consumed when it took the blob from the
     * transport mailbox, or no challenge was outstanding then (none was read on this link, a disconnect or reboot discarded it, an
     * earlier blob used it up, or the TRNG failed).  A re-sent copy, a stale protocol, or one signed before the last upload.  The app
     * reads a fresh challenge and signs the protocol again; resending the same bytes never helps.  Reason 45 in the upload-check frame.
     * Shared with the factory-reset blob's use of the same challenge (NP-FW-HUB-001 4.7.4 step 7; np_reset_cmd.c, REQ-FWHUB-102 (g)). */
    NP_HUB_ERR_CHALLENGE            = -45,
    /* The factory-reset blob's own refusals (NP-FW-HUB-001 4.7.4; REQ-FWHUB-102; OI-PRIV-27 (NP-PRIV-ANALYSIS-004), the
     * principal's rulings of 2026-11-23, -24 and -26).  Each reaches the app as its reason in the upload-check frame, and
     * none erases anything.
     * TRANSPORT_REFUSED (step 3): the blob did not arrive over an encrypted BLE link; USB-C CDC has no encryption
     *   (CLAUDE.md section 23, brief section 11).  Reason 46.
     * UNKNOWN_SIGNER (step 4): `signer_key` is not the Ed25519 key in the hub's admin (warranty owner's) pairing entry,
     *   or it is the protocol public key, or no admin is paired.  Reason 47.
     * PROFILE_SET (step 9): the entries do not name every profile on the helmet each exactly once and no other, or the
     *   helmet could not list its profiles.  Reason 48.
     * EXPORT_UNCONFIRMED (step 10): an entry marked exported does not match an export the hub completed on this link.
     *   Reason 49. */
    NP_HUB_ERR_TRANSPORT_REFUSED    = -46,
    NP_HUB_ERR_UNKNOWN_SIGNER       = -47,
    NP_HUB_ERR_PROFILE_SET          = -48,
    NP_HUB_ERR_EXPORT_UNCONFIRMED   = -49,
    /* REQ-FWHUB-22 (b), (c) (the user, 2026-12-04): a goggles command asks for Invisible Retinal Light Therapy (IRLT; its
     * irlt_enable byte is not zero) while NP_IRLT_REGULATORY_CLEARED is 0, so IRLT is compiled out.  np_runner_load() refuses
     * the whole protocol with it, and the goggles refuse the command at dispatch.  It was run instead as the mode the
     * command also named, with the flag ignored.  The shared core refuses to compile such a block (REQ-NPPS-35), so this
     * is the layer for a descriptor that did not come from it.  Nothing the person
     * does changes it until IRLT is cleared (the RISK-03 Q-13 regulatory opinion).  Reason 50 in the upload-check frame. */
    NP_HUB_ERR_IRLT_NOT_CLEARED     = -50,
    /* REQ-FWHUB-106 (the principal, 2026-12-09; OI-HWPROF-01 (1)): a tDCS command carries a pad area other than this
     * helmet's hardware profile's TES_PAD_AREA_CM2 for the descriptor's version, the figure the shared core compiles in.
     * The descriptor was built against another copy of the profile than this firmware holds, so the app and the helmet's
     * software are out of step; np_runner_load() refuses the whole protocol, and nothing the person changes in the
     * protocol fixes it (the area is not a protocol field, REQ-NPPS-05).  Not NO_LAYOUT: the hub knows this version.
     * Reason 51 in the upload-check frame. */
    NP_HUB_ERR_HW_PROFILE_MISMATCH  = -51,
    /* REQ-FWHUB-110 (e) (NP-FW-HUB-001 4.8.4 step 8; OI-PRIV-108, the user's ruling of 2026-12-09 on OI-PRIV-104 Q3): a
     * new-token blob names an `old_token` that is not the warranty token this helmet holds, or the helmet holds none.  The
     * owner chose to replace the token the registry refused, and this helmet's is another one (an earlier command was
     * accepted and its verdict lost, or the app read the token from another helmet), so nothing is replaced.  The app
     * reads the token again.  Reason 52 in the upload-check frame. */
    NP_HUB_ERR_TOKEN_MISMATCH       = -52,
    /* REQ-FWHUB-124 (NP-FW-HUB-001; OI-PRIV-41 point 10 (NP-PRIV-ANALYSIS-004), the principal, 2026-12-12: refuse until a
     * restart).  The hub could not draw the random ID that names a session's UHDR record (REQ-FWHUB-121): its TRNG seam
     * failed (a health test or a timeout) or gave sixteen equal bytes, or such a draw already failed since boot.  A session
     * is never run without the ID that names its record, so np_runner_load() refuses the protocol and nothing is started,
     * and every later protocol is refused the same way until the hub restarts.  Nothing the person sends changes it.
     * Reason 53 in the upload-check frame. */
    NP_HUB_ERR_NO_SESSION_ID        = -53,
    /* REQ-FWHUB-139 (NP-FW-HUB-001 4.9.4; OI-PRIV-34 (NP-PRIV-ANALYSIS-004)): the profile-unlock blob's refusals once its
     * structure, transport, serial and challenge have passed.  PROFILE_UNKNOWN: no profile on this helmet has the id the
     * blob names (reason 54).  CREDENTIAL: the profile exists and the credential did not open it; the attempt was charged
     * to that profile's count (reason 55).  LOCKOUT: that profile's back-off after repeated failures has not elapsed, so
     * the credential was not tested and nothing was charged (reason 56).  PROFILE_DORMANT: the profile was imported and
     * opens only with its recovery code (NP-FW-EMMC-002 §C.8.4), so no credential was tested (reason 57). */
    NP_HUB_ERR_PROFILE_UNKNOWN      = -54,
    NP_HUB_ERR_CREDENTIAL           = -55,
    NP_HUB_ERR_LOCKOUT              = -56,
    NP_HUB_ERR_PROFILE_DORMANT      = -57,
    /* REQ-SW02-24 (g) (OI-PRIV-32 (NP-PRIV-ANALYSIS-004); docs/human-input/oi-priv-32-normal-boot-floor.md §6, Q2.2 (b),
     * the principal, 2026-12-20).  The bootloader reported that the image running is below the rollback floor: no bank at
     * or above it would boot (np_image_floor.h).  The hub runs no stimulation session until a current image is installed,
     * so np_runner_load() refuses the protocol and every later one until a restart on a current image.  Nothing in the
     * protocol changes it.  Reason 58 in the upload-check frame. */
    NP_HUB_ERR_IMAGE_BELOW_FLOOR    = -58,
    /* REQ-SW02-24 (h) (the principal, 2026-12-21: a durable trial-failed record).  The bootloader handed over an image
     * whose OTA trial failed, because no other bank verified: the last resort, not a current image (np_image_floor.h).
     * The hub runs no stimulation session on it, so np_runner_load() refuses every protocol until a restart on another
     * image.  Updating the helmet's software is what helps.  Reason 59 in the upload-check frame. */
    NP_HUB_ERR_IMAGE_TRIAL_FAILED   = -59,
} np_hub_status_t;

/* ═══════════════════════════════════════════════════════════════════════════════
 * Module types
 * ═══════════════════════════════════════════════════════════════════════════════ */

typedef enum {
    NP_MOD_NONE         = 0x00,
    NP_MOD_PBM_BASE     = 0x01,  /* base zone module: 660nm + 808nm */
    NP_MOD_PBM_SMART    = 0x02,  /* smart zone module: +1064nm (ATtiny402 I2C) */
    NP_MOD_INTRANASAL   = 0x03,  /* intranasal Y-probe: 660nm + 808nm bilateral */
    NP_MOD_EEG          = 0x04,  /* ADS1299 8-ch semi-dry, 500Hz, 24-bit */
    NP_MOD_BES_TACS     = 0x05,  /* brainwave entrainment / tACS */
    NP_MOD_TDCS         = 0x06,  /* cortical priming / tDCS */
    NP_MOD_VNS_HRV      = 0x07,  /* auricular VNS + PPG HRV clip */
    NP_MOD_AUDIO        = 0x08,  /* planar magnetic + mastoid bone conduction */
    NP_MOD_VISUAL       = 0x09,  /* 108 micro-LED/lens goggles + EMDR */
    NP_MOD_CVNS         = 0x0A,  /* cervical VNS (T2 accessory) */
    /* ── T2 modalities ─────────────────────────────────────────────────────── */
    NP_MOD_QEEG_21CH    = 0x0B,  /* T2: 21-ch 10-20 wet gel + sLORETA */
    NP_MOD_TMS          = 0x0C,  /* T2: focal figure-8 coil, rTMS/TBS */
    NP_MOD_PBM_1170NM   = 0x0D,  /* T2: 1170nm laser diodes, 35–40mm depth */
    NP_MOD_CLIN_TACS    = 0x0E,  /* T2: 21-ch arbitrary waveform tACS ≤4mA */
    NP_MOD_HD_TDCS      = 0x0F,  /* T2: sLORETA-guided 4×1 ring HD-tDCS */
    /* ── Accessory ──────────────────────────────────────────────────────────── */
    NP_MOD_VIBROTACTILE = 0x10,  /* Accessory: 40Hz ± 0.5Hz vibrotactile pad at the temple (provisional) */
    NP_MOD_TYPE_COUNT   = 0x11,
} np_hub_mod_type_t;

/* ═══════════════════════════════════════════════════════════════════════════════
 * Protocol binary layout (NP Hub Protocol v4; the command layout is v2's)
 *
 * Binary blob received from the app (BLE GATT / USB-C CDC).
 * Ed25519 signature covers bytes [0 .. total_len - NP_HUB_PROTO_SIG_LEN - 1].
 * Hub verifies before parsing any command or enabling any module.
 *
 * Per-command layout (v2):
 *     [np_proto_cmd_hdr_t : 14] [target : target_len] [params : params_len]
 *
 * v1 had no target block and a 12-byte command header; the version word is the
 * discriminator and v1 blobs are rejected outright (NP_HUB_ERR_BAD_VERSION).
 * No device has shipped, so there is no v1 fleet to stay compatible with — see
 * NP-HEX-ZM-001 §4 and the target-block note in np_hub_config.h.
 * ═══════════════════════════════════════════════════════════════════════════════ */

typedef struct __attribute__((packed)) {
    uint32_t magic;                              /* NP_HUB_PROTO_MAGIC             */
    uint16_t version;                            /* NP_HUB_PROTO_VERSION           */
    uint8_t  flags;                              /* bit0=T2_tier; bit1=autonomous  */
    uint8_t  cmd_count;                          /* number of commands that follow  */
    uint8_t  session_uuid[NP_HUB_PROTO_UUID_LEN];/* UHDR key — random, from app   */
    uint32_t compiled_at_unix;                   /* UHDR session timestamp          */
    uint8_t  device_serial[NP_GATT_DEVICE_SERIAL_LEN]; /* replay guard               */
    uint32_t session_duration_ms;                /* total session length            */
    uint8_t  hardware_version;                   /* helmet layout it was compiled for, 1..15 (SWR-HV-08) */
    uint8_t  reserved[3];                        /* zero; refused if not            */
    /* The wavelength rules the descriptor was compiled under (SWR-HV-03, NP-NPPS-REF-001 7a.1): origin (0 not
     * stated, 1 NeurOne release, 2 owner set), release major, release minor, then 36 bytes of windows.  The hub does
     * not read the windows or check the release against a list: it keeps the bytes for the session record, and
     * refuses only a stamp whose shape is wrong (np_protocol_verify_and_parse). */
    uint8_t  rules_stamp[NP_HUB_PROTO_RULES_STAMP_LEN];
    /* v4: the one-time upload challenge the app read from this hub on this link before it signed the descriptor
     * (REQ-FWHUB-97, OI-PRIV-31; NP-FW-HUB-001 4.2).  np_protocol_verify_and_parse() refuses the descriptor unless it
     * equals the challenge consumed when the blob was taken from the transport mailbox. */
    uint8_t  upload_challenge[NP_GATT_UPLOAD_CHALLENGE_LEN];
} np_proto_header_t;

/* compile-time check: header is exactly 123 bytes
 * Layout: 4+2+1+1+16+4+32+4+1+3+39+16 = 123 bytes (packed). */
typedef char _np_proto_hdr_size[(sizeof(np_proto_header_t) == 123U) ? 1 : -1];

/* ── Command target kind ─────────────────────────────────────────────────────
 * How to read a command's target block. Values are wire constants: frozen once
 * written, append only, never renumbered.
 *
 * An unknown kind is REJECTED at parse rather than skipped. Skipping would mean
 * running a stimulation command whose target the hub admits it does not
 * understand — the target is the one field that must never be interpreted
 * leniently. Forward compatibility is bought with the version word, not by
 * ignoring fields.
 */
typedef enum {
    /* target_len == 0; slot_id in NP_HUB_SLOT_FIRST_VALID .. NP_HUB_SLOT_MAX-1.
     * Dispatch by slot_id (fixed/accessory devices). */
    NP_PROTO_TARGET_SLOT        = 0x00,
    /* target_len == NP_HUB_SOCKET_MASK_BYTES; slot_id == NP_HUB_SLOT_NONE.
     * One bit per socket, LSB-first:
     * socket_id S is byte S/8, bit S%8. socket_id is 0-BASED, matching
     * np_hex_addr_t; the app's 1-based NPPS socket ids are converted at the
     * compiler boundary (see the numbering-base note in np_module_map.h). */
    NP_PROTO_TARGET_SOCKET_MASK = 0x01,
} np_proto_target_kind_t;

/*
 * Variable-length command record, packed in protocol binary after the header.
 * target_len bytes of target block, then params_len bytes of module-specific
 * parameters, follow each command header.
 */
typedef struct __attribute__((packed)) {
    uint8_t  mod_type;     /* np_hub_mod_type_t                                    */
    uint8_t  slot_id;      /* slot index, or NP_HUB_SLOT_NONE when socket-addressed*/
    uint32_t start_ms;     /* session-relative start time                          */
    uint32_t duration_ms;  /* command active duration; 0 = until next command      */
    uint16_t params_len;   /* byte count of params[] that follow; 0 = stop         */
    uint8_t  target_kind;  /* np_proto_target_kind_t                               */
    uint8_t  target_len;   /* byte count of target[] between header and params[]   */
} np_proto_cmd_hdr_t;

/* compile-time check: command header is exactly 14 bytes
 * Layout: 1+1+4+4+2+1+1 = 14 bytes (packed, no padding). */
typedef char _np_proto_cmd_hdr_size[(sizeof(np_proto_cmd_hdr_t) == 14U) ? 1 : -1];

/* The socket bitmap must cover the whole socket domain np_module_map addresses.
 * If NP_HEXMAP_MAX_SOCKETS ever grows past the bitmap, this fails the build
 * rather than letting high sockets become silently unaddressable on the wire.
 * (np_module_map.h is not included here — np_hub_types.h is the lower layer —
 * so the domain is pinned by value, with the same 128 the header declares.) */
typedef char _np_proto_socket_mask_covers_domain
    [(NP_HUB_SOCKET_MASK_BYTES * 8U >= 128U) ? 1 : -1];

/*
 * Maximum size of a complete signed protocol blob: header + every command
 * (each a command header plus a full target block plus a full params[] payload)
 * + Ed25519 signature.  Sizes the protocol receive/reassembly buffers.  Used
 * only for array sizing, so the sizeof() operands are legal here.
 */
#define NP_HUB_PROTO_BLOB_MAX  (sizeof(np_proto_header_t) +                       \
    (size_t)NP_HUB_PROTO_CMD_MAX * (sizeof(np_proto_cmd_hdr_t) +                  \
                                    NP_HUB_PROTO_TARGET_MAX +                     \
                                    NP_HUB_PROTO_PARAMS_MAX) +                    \
    NP_HUB_PROTO_SIG_LEN)

/* ── Parsed command (held in the runner context in .bss — NP-SW-CI-001 §4.13) ── */

typedef struct {
    np_hub_mod_type_t mod_type;
    uint8_t           slot_id;      /* NP_HUB_SLOT_NONE unless target_kind is SLOT */
    uint32_t          start_ms;
    uint32_t          duration_ms;
    uint16_t          params_len;
    uint8_t           params[NP_HUB_PROTO_PARAMS_MAX];
    /* Target block. target_kind is always one of np_proto_target_kind_t (the
     * parser rejects anything else). socket_mask is meaningful only when
     * target_kind == NP_PROTO_TARGET_SOCKET_MASK, and is zeroed otherwise so a
     * caller that forgets to check the kind reads an empty target, not a stale
     * one — the fail-closed direction. */
    uint8_t           target_kind;
    uint8_t           socket_mask[NP_HUB_SOCKET_MASK_BYTES];
} np_session_cmd_t;

/* ── Parsed session descriptor ────────────────────────────────────────────────── */

typedef struct {
    uint8_t           session_uuid[NP_HUB_PROTO_UUID_LEN];
    uint32_t          compiled_at_unix;
    uint32_t          duration_ms;
    uint8_t           flags;
    uint8_t           cmd_count;
    uint8_t           hardware_version; /* from the signed header; compared with the helmet's at load (SWR-HV-08) */
    uint8_t           rules_stamp[NP_HUB_PROTO_RULES_STAMP_LEN]; /* the wavelength-rules stamp, for the session record (SWR-HV-03) */
    /* What the signature covers and the signature itself, kept from the check at load so the runner can hand both to the
     * safety MCU at session start (REQ-FWHUB-18, NP-FW-HUB-001 §7.3): the SHA-256 of the signed portion, and the 64-byte
     * Ed25519 signature the app made over that digest (OI-FWHUB-48), and the paired app's protocol key that verified
     * it, which the session-signature frame names to the MCU so it verifies once against its own list (OI-FWHUB-49). */
    uint8_t           sig_hash[NP_SHA256_SIZE];
    uint8_t           signature[NP_HUB_PROTO_SIG_LEN];
    uint8_t           signer_key[NP_ED25519_PUBKEY_SIZE];
    np_session_cmd_t  cmds[NP_HUB_PROTO_CMD_MAX];
} np_session_desc_t;

/* ── Protocol flags ───────────────────────────────────────────────────────────── */

/* NP_PROTO_FLAG_T2_TIER (np_app_wire_constants.h, generated) is APP-COMPUTED and carries no authority.  No
 * firmware decision reads it: whether a protocol is T2 is derived from its
 * modality set (np_protocol_uses_t2_modality), and whether this unit may run
 * one is the safety MCU's signed tier identity (np_protocol_tier_admit).  An
 * app that set or cleared this bit changes nothing for a protocol naming a T2
 * modality (RISK-PWRSRC-10).  A T2-tier protocol built only from T1 modalities
 * (NP-PWRSRC-001 §6.2) has no gate yet: the modality set cannot express it. */
#define NP_PROTO_FLAG_AUTONOMOUS    (1U << 1)

/* ═══════════════════════════════════════════════════════════════════════════════
 * Per-module command parameter structs
 * All packed — these map directly over the params[] array in np_session_cmd_t.
 * params_len == 0 is the stop signal (hub calls control(slot, NULL, 0)).
 * ═══════════════════════════════════════════════════════════════════════════════ */

/* ── PBM base zone module (NP_MOD_PBM_BASE) ─────────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint32_t freq_mhz;     /* pulse frequency, millihertz, little-endian; 0 = CW.  The tile takes it as given (OI-PBMTILE-01) */
    uint8_t duty;          /* duty register value ≤ 0x32 (25%); above it the command is refused (REQ-FWHUB-78, interim: OI-HEXTILE-31) */
    uint8_t cur_a;         /* 660nm LED current register */
    uint8_t cur_b;         /* 808nm LED current register */
} np_mod_pbm_base_params_t;

/* ── PBM smart zone module (NP_MOD_PBM_SMART) ───────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint32_t freq_mhz;     /* pulse frequency, millihertz, little-endian; 0 = CW */
    uint8_t duty;          /* ≤ 0x32 for all channels; above it the command is refused (REQ-FWHUB-78) */
    uint8_t cur_a;         /* 660nm */
    uint8_t cur_b;         /* 808nm */
    uint8_t cur_c;         /* 1064nm */
    uint8_t ch_mask;       /* channel enable, NP_PBM_CH_*: the 660, 808 and 1064 nm channels, one bit each */
} np_mod_pbm_smart_params_t;

/* ── Intranasal Y-probe (NP_MOD_INTRANASAL) ─────────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint8_t side;          /* NP_INS_SIDE_*: bilateral, left or right */
    uint8_t freq_code;
    uint8_t duty;          /* ≤ 0x32 (INS_DUTY_MAX); above it the command is refused (REQ-FWHUB-78) */
    uint8_t cur_660;       /* 660nm current register */
    uint8_t cur_808;       /* 808nm current register */
} np_mod_intranasal_params_t;

/* ── EEG (NP_MOD_EEG) ───────────────────────────────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint8_t channel_mask;  /* bit n = 1 → enable channel n (n=0..7: Fp1/2 F3/4 C3/4 P3/4) */
    uint8_t gain;          /* ADS1299 PGA: 0=1× 1=2× 2=4× 3=6× 4=8× 5=12× 6=24×; a code above 6 is refused (REQ-FWHUB-78) */
    uint8_t notch;         /* NP_EEG_NOTCH_*: none, 50 Hz, 60 Hz, or the mains the helmet measures; any other is refused (REQ-FWHUB-120) */
    uint8_t ref_mode;      /* NP_EEG_REF_*: linked ear (A1+A2) or CSD; not the 21-channel cap's NP_QEEG_REF_* */
    uint8_t adaptive_out;  /* NP_EEG_ADAPT_* bits: the PBM frequency, the audio frequency, both or neither follow the EEG */
} np_mod_eeg_params_t;

/* ── BES / tACS (NP_MOD_BES_TACS) ─────────────────────────────────────────────── */

/* The two pad sites of a tES command are site codes: each a place in the hardware profile's TES_SITES list for the
 * descriptor's hardware version (hardware/profiles/hw-v<N>.json; NP_HW_V<N>_TES_SITE_* in np_hw_profiles.h), so the wire
 * names any site the pads can be placed at, not one of three fixed pairs (REQ-FWHUB-133, REQ-FWHUB-134).  The hub refuses
 * a code past the end of the version's list at load (REQ-FWHUB-135) and a command naming one site twice at load and at
 * dispatch (REQ-FWHUB-136). */
typedef struct __attribute__((packed)) {
    uint8_t  site_a;         /* TES_SITES code of one pad */
    uint8_t  site_b;         /* TES_SITES code of the other.  A charge-balanced waveform has no anode, so the order states
                              * nothing.  The language gives BES no site field, so the compiler always writes F3 and F4,
                              * the sites the three-pair code's 0 named (NP-NPPS-REF-001 REQ-NPPS-69, OI-NPPS-TES-03) */
    uint16_t freq_mhz;       /* frequency in milli-Hz (1000=1Hz, 40000=40Hz); 500..40000, refused outside (REQ-FWHUB-78) */
    uint16_t amplitude_ua;   /* peak amplitude µA; ≤ 1000 (1mA), refused above, never clamped (REQ-FWHUB-78) */
    uint8_t  waveform;       /* NP_BES_WAVE_*: sinusoidal or biphasic square */
    uint8_t  phase_deg;      /* relative phase 0–359 */
} np_mod_bes_tacs_params_t;

/* ── tDCS (NP_MOD_TDCS) ─────────────────────────────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint8_t  anode_site;     /* TES_SITES code of the anode: the first site of the pair the protocol wrote */
    uint8_t  cathode_site;   /* TES_SITES code of the cathode: the second.  The order is the polarity; there is no
                              * polarity field, so the direction of the current is the author's (REQ-FWHUB-133) */
    uint16_t current_ua;     /* DC current µA; ≤ 2000 (2mA), refused above, never clamped (REQ-FWHUB-78) */
    uint16_t ramp_s;         /* ramp duration; ≥ 30 s, refused below, never lengthened (REQ-FWHUB-78) */
    /* OI-CHARGE-04: area of ONE electrode, milli-cm² (1 unit = 0.001 cm²).
     * The sites name 10-20 positions and say nothing about pad size, so the
     * geometry the charge ceiling divides by is the profile's pad area, carried
     * here and checked at load (REQ-FWHUB-106).  Delivered to the safety MCU on NP_SAFETY_CH_TDCS via
     * np_safety_chan_limit_cmd_t; the density constant stays on the MCU.
     * 0 = not declared, which the OI-CHARGE-04 geometry gate treats as
     * fail-CLOSED (tDCS is never granted), not as "use the 25cm² default". */
    uint16_t electrode_area_mcm2;
} np_mod_tdcs_params_t;

/* ── VNS + HRV auricular clip (NP_MOD_VNS_HRV) ─────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint8_t  side;            /* NP_VNS_SIDE_*: left, right or bilateral */
    uint32_t freq_mhz;        /* stim freq mHz; 32 bits so no frequency the descriptor can author is cut off
                               * (a 16-bit field topped out at 65.535 Hz). The 25 Hz ceiling is removed:
                               * OI-VNSCLIP-08, the principal 2026-10-29. Not a safety limit of any kind. */
    uint32_t amplitude_ua;    /* µA; ≤ 40000 (NP_VNS_MAX_CURRENT_UA), refused above, never clamped (REQ-FWHUB-78). 32 bits so the
                               * field is never the bound: that ceiling is derived from the charge limit and the pad area, and
                               * moves with them (OI-UINT16-01, CLAUDE.md §18) */
    uint16_t pulse_width_us;  /* biphasic pulse width µs; 0=default 250µs. Authored range 50–500 µs
                               * (VNS_MIN/MAX_PULSE_WIDTH_US); widened from 8 bits so the 300 and 500 µs
                               * widths the taVNS studies use can be written. The safety MCU's per-phase
                               * charge check declares this value (np_chan_decl.c). */
    uint8_t  ppg_enable;      /* 1=enable PPG HRV monitoring (808-830nm PPG) */
    uint8_t  eeg_ref_enable;  /* 1=route A1/A2 clip pads to EEG reference */
    uint8_t  hrv_proto;       /* np_hrv_protocol_t, NP_HRV_PROTO_* (np_hrv_types.h), handed to the HRV library as it
                               * stands: standalone, taVNS gated to inspiration, HRV with EEG, or HRV with PBM.  Each but
                               * standalone starts the HRV session; standalone starts none, so its pacer is not run
                               * (OI-SIMFW-78) */
} np_mod_vns_hrv_params_t;

/* ── Audio (NP_MOD_AUDIO) ───────────────────────────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint8_t  mode;           /* NP_AUDIO_MODE_* (np_hub_config.h): binaural, isochronic, pink noise, brown noise, off */
    uint16_t carrier_hz;     /* carrier frequency Hz (binaural/isochronic) */
    uint32_t beat_mhz;       /* beat / modulation frequency mHz; 32 bits so no beat frequency the descriptor can author is cut
                              * off (a 16-bit field topped out at 65.535 Hz, a width no research sets: OI-UINT16-01) */
    uint8_t  level_half_db;     /* ABSOLUTE level, dB SPL at the ear (re 20 uPa) in 0.5 dB steps: 2 x dB.
                                 * 0 = output off; > NP_AUDIO_MAX_LEVEL_HALF_DB is refused (REQ-AUDIO-19,20).
                                 * Never a percentage or any scale relative to a component. */
    uint8_t  bone_conduct_en;/* 1=enable mastoid bone conduction */
    uint8_t  eeg_adaptive;   /* 1=lock beat_mhz to EEG dominant band output */
    /* The pulse shape of an isochronic command: how the carrier is gated at beat_mhz (OI-AUDIOHW-19, REQ-AUDIO-30).
     * No figure has a default, so an isochronic command states all three or is refused; in every other mode all four fields are 0. */
    uint32_t shape_duty_ppm; /* the share of each period the pulse is on, parts per million of the period: 1..1,000,000 */
    uint8_t  shape_curve;    /* NP_AUDIO_SHAPE_CURVE_*: the path an edge follows, NONE in every mode but isochronic */
    uint8_t  shape_ramp_unit;/* NP_AUDIO_SHAPE_RAMP_*: whether shape_ramp is microseconds or parts per million of the period */
    uint32_t shape_ramp;     /* the rise and the fall time of each edge in that unit; 0 is a hard edge */
} np_mod_audio_params_t;

/* The pulse shape as the audio HAL takes it: the same four figures, unpacked (OI-AUDIOHW-19). */
typedef struct {
    uint32_t duty_ppm;
    uint8_t  curve;          /* NP_AUDIO_SHAPE_CURVE_* */
    uint8_t  ramp_unit;      /* NP_AUDIO_SHAPE_RAMP_* */
    uint32_t ramp;
} np_audio_pulse_shape_t;

/* ── Visual stimulation goggles (NP_MOD_VISUAL) ─────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint8_t  mode;           /* NP_VISUAL_MODE_* (np_hub_config.h): photic driving, EMDR or retinal PBM; the combined mode
                              * and any value the wire does not name are refused (REQ-FWHUB-78 (m)) */
    uint8_t  freq_hz;        /* photic drive Hz (0.5–100); 0 for EMDR/PBM only */
    uint8_t  duty_pct;       /* duty cycle 0–100 */
    uint8_t  wl_select;      /* NP_VISUAL_WL_*: 660 nm, 808 nm or both; retinal PBM always runs 808 nm */
    /* The zone mask is 12 bits.  zone_mask_lo carries bits 0–7.  Bits 0–3 of zone_mask_hi carry bits 8–11.  Bits 4–7
     * of zone_mask_hi are RESERVED and must be zero: a descriptor that sets one is refused, at load and at dispatch
     * (REQ-FWHUB-78 (l); the principal, 2026-11-11).  What the twelve bits mean per eye is NOT stated anywhere and is
     * open (OI-FWHUB-35): CLAUDE.md section 3 gives 6 zones per eye, and this comment used to say "12-bit per-eye zone
     * mask".  The driver passes all twelve to np_mod_visual_hal_led_set() and gives them no meaning of its own. */
    uint8_t  zone_mask_lo;   /* mask bits 0–7 */
    uint8_t  zone_mask_hi;   /* mask bits 8–11 in bits 0–3; bits 4–7 reserved, must be 0 (refused otherwise) */
    /* EMDR left-right alternation cadence in tenths of a hertz (0.1 Hz per step, 0 to 25.5 Hz), one full left-right
     * cycle per period; 0 runs no alternation.  It was named emdr_rate_mhz, but it never carried millihertz: the core writes
     * cadence x 10 (encode_visual).  Inside the photic zone when counted across the field (NP_VISUAL_PPX_EMDR_ZONE). */
    uint8_t  emdr_cadence_dhz;
    uint8_t  irlt_enable;    /* 1=Invisible Retinal Light Therapy (IRLT; NIR, 808-830nm); refused while compiled out (REQ-FWHUB-22) */
    uint8_t  shade_req;      /* NP_VISUAL_SHADE_*: none or the S1 opaque shade */
} np_mod_visual_params_t;

/* ── Cervical VNS T2 (NP_MOD_CVNS) ─────────────────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint8_t  side;            /* NP_CVNS_SIDE_*: right, left or bilateral.  No .npps field sets it, so the compiler
                               * always writes NP_CVNS_SIDE_RIGHT (OI-CVNS-16) */
    uint16_t freq_mhz;        /* mHz; safety MCU enforces cardiac interlock */
    uint16_t amplitude_ua;    /* µA; ≤ 2000, refused above, never clamped */
    uint16_t pulse_width_us;  /* µs; refused outside 200–1000 (0 → 250 default) */
    uint16_t ramp_s;          /* NOT USED: the library ramps at its fixed NP_CVNS_RAMP_UP_S (OI-FWHUB-35) */
    uint8_t  baseline_req;    /* 1=safety MCU must establish HR baseline before enable */
} np_mod_cvns_params_t;

/* ── T2: 21-ch qEEG (NP_MOD_QEEG_21CH) ─────────────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint32_t channel_mask;  /* 21 LSBs; bit n = channel n; 0x1FFFFF = all */
    uint8_t  gain;          /* ADS1299 PGA: 0=1× 1=2× 2=4× 3=6× 4=8× 5=12× 6=24× */
    uint8_t  notch;         /* NP_EEG_NOTCH_*, as for the 8-channel headset; any other is refused at load (REQ-FWHUB-120) */
    uint8_t  ref_mode;      /* NP_QEEG_REF_*: linked ear (A1+A2), Cz or average; not the headset's NP_EEG_REF_* */
    uint8_t  sloreta_en;    /* 1=run sLORETA source imaging (buffers on-chip, §4.13) */
} np_mod_qeeg_21ch_params_t;

/* ── T2: TMS focal figure-8 coil (NP_MOD_TMS) ──────────────────────────────── */

typedef struct __attribute__((packed)) {
    uint8_t  protocol;          /* NP_TMS_PROTO_*: rTMS, theta burst or intermittent theta burst */
    uint8_t  target;            /* NP_STIM_TARGET_*: left or right DLPFC, left VLPFC, ACC, MPFC, left or right M1 */
    uint32_t freq_mhz;          /* stim freq mHz (10000=10Hz, 50000=50Hz for TBS); 32 bits, no frequency the descriptor can author is
                                 * cut off (a 16-bit field topped out at 65.535 Hz: OI-UINT16-01) */
    uint8_t  intensity_pct_mt;  /* % motor threshold.  No ceiling is enforced here or on the safety MCU, which gates the TMS
                                 * enable line (NP_SAFETY_EN_TMS) and reads no intensity.  The validator refuses a value above
                                 * a limits block's max_intensity_pct_mt and warns above TMS_HIGH_INTENSITY_PERCENT_MT (UC-067);
                                 * the compiler refuses one above 255, the field's width.  No patient-facing TMS limit is
                                 * specified yet (NP-HW-TMS-001 OI-TMS-03). */
    uint32_t pulse_count;       /* total pulses this command; 32-bit so no count can overflow (OI-UINT16-01) */
    uint16_t inter_train_ms;    /* inter-train interval ms */
    uint8_t  tbs_burst_hz;      /* burst freq for TBS/iTBS (50); 0 for rTMS */
} np_mod_tms_params_t;

/* ── T2: 1170nm deep PBM laser (NP_MOD_PBM_1170NM) ────────────────────────── */

typedef struct __attribute__((packed)) {
    uint16_t intensity_mw_cm2;  /* mW/cm²; limit 1000. No driver exists (np_mod_t2_stubs.c); when built it REFUSES above the
                                 * limit and never clamps (REQ-FWHUB-78 (i)) */
    uint8_t  freq_code;         /* 0x00=CW; freq in Hz for pulsed modes */
    uint8_t  duty;              /* ≤ 0x32 (25%), interim (OI-HEXTILE-31); to be refused above, never clamped, when built */
    uint8_t  tec_target_c;      /* TEC stabilization target °C; 0=auto (37°C) */
} np_mod_pbm_1170nm_params_t;

/* ── T2: 21-ch clinical tACS (NP_MOD_CLIN_TACS) ────────────────────────────── */

/* OI-TACS-01 (closed 2026-09-07): the mask is 21 bits, not 16.  The driver has
 * carried one channel per cap electrode since 2026-08-05 (NP_HD_DRIVER_CHANNELS
 * = 21, firmware/sloreta_hdtdcs/include/np_hd_config.h), but this struct stopped
 * at channel_mask_hi, so channels 16–20 could not be enabled over the hub wire
 * and every encoder clamped to 16 to match.  channel_mask_ext carries them.
 *
 * The channel count is a hardware design constant: the hardware profiles'
 * CLINICAL_TACS_MAX_CHANNELS (hardware/profiles/hw-v<N>.json), generated into
 * np_app_wire_constants.h as NP_CLINICAL_TACS_MAX_CHANNELS while every profile
 * agrees on it (OI-HWPROF-01 (3)).  The sLORETA/HD-tDCS module's
 * NP_HD_DRIVER_CHANNELS is the same macro, so the hub and the module no longer
 * spell 21 separately; np_protocol_tests.c still asserts them equal.  The mask
 * itself is three bytes, so no profile may give more than 24 channels.
 *
 * This is NOT the safety MCU's NP_SAFETY_MAX_CHANNELS (14).  That count is one
 * entry per NP_SAFETY_EN_* enable line — the whole clinical-stim driver is a
 * single safety channel (NP_SAFETY_CH_CLIN_STIM) — and is unrelated to how many
 * electrodes that driver energises. */
#define NP_CLIN_TACS_CHANNELS       NP_CLINICAL_TACS_MAX_CHANNELS
#define NP_CLIN_TACS_MASK_EXT_BITS  (NP_CLIN_TACS_CHANNELS - 16U)  /* 5 */

typedef struct __attribute__((packed)) {
    uint32_t freq_mhz;          /* mHz; adaptive EMF notch enforced by safety MCU; below 500 refused at load (REQ-FWHUB-78); 32 bits, a
                                 * 16-bit field topped out at 65.535 Hz (OI-UINT16-01) */
    uint16_t amplitude_ua;      /* peak µA per channel; limit 4000. No driver exists (np_mod_t2_stubs.c); when built it
                                 * REFUSES above the limit and never clamps (REQ-FWHUB-78 (i)) */
    uint8_t  channel_mask_lo;   /* channels 0–7 enable bitmask */
    uint8_t  channel_mask_hi;   /* channels 8–15 enable bitmask */
    uint8_t  channel_mask_ext;  /* channels 16–20 in bits 0–4; bits 5–7 reserved, must be 0 */
    uint8_t  waveform;          /* NP_CLIN_TACS_WAVE_*: sinusoidal, biphasic square or triangular */
} np_mod_clin_tacs_params_t;    /* 10 bytes packed */

/* ── T2: sLORETA-guided 4×1 HD-tDCS (NP_MOD_HD_TDCS) ──────────────────────── */

typedef struct __attribute__((packed)) {
    uint8_t  target;            /* NP_STIM_TARGET_*, as for NP_MOD_TMS */
    uint8_t  montage;           /* NP_HD_MONTAGE_*: 4×1 ring, bilateral 4×1 or standard two-electrode */
    uint16_t current_ua;        /* DC µA; limit 2000 (np_hd_stim_start refuses above). No hub driver exists
                                 * (np_mod_t2_stubs.c); when built it REFUSES above the limit and never clamps
                                 * (REQ-FWHUB-78 (i)). The safety MCU holds the DC session charge ceiling. */
    uint16_t ramp_s;            /* ramp seconds; minimum 30 s. To be refused below, never lengthened, when built */
} np_mod_hd_tdcs_params_t;

/* ── Accessory: 40Hz vibrotactile pad (NP_MOD_VIBROTACTILE) ─────────────────── */

typedef struct __attribute__((packed)) {
    uint8_t  gain_reg;          /* drive level 0x00–0x7F (0x00≈0.6G, 0x7F≈1.2G); named for a driver IC since retired (OI-ACC-11) */
    uint8_t  sync_flags;        /* NP_VIBRO_SYNC_* bits: start and stop with the audio, the visual, both or neither */
    uint16_t freq_mhz;          /* drive freq mHz; the compiler writes 40000. The driver is a stub (np_mod_t2_stubs.c); when built it
                                 * REFUSES a value outside 40000 ± 500 and never changes it to fit (REQ-FWHUB-78 (i)) */
} np_mod_vibrotactile_params_t;

/* ═══════════════════════════════════════════════════════════════════════════════
 * Session state
 * ═══════════════════════════════════════════════════════════════════════════════ */

typedef enum {
    NP_SESSION_IDLE       = 0,
    NP_SESSION_LOADING    = 1,   /* receiving protocol blob from app */
    NP_SESSION_VERIFYING  = 2,   /* Ed25519 verify in progress */
    NP_SESSION_RUNNING    = 3,
    NP_SESSION_PAUSED     = 4,
    NP_SESSION_STOPPING   = 5,   /* graceful shutdown of all active modules */
    NP_SESSION_COMPLETE   = 6,
    NP_SESSION_FAULT      = 7,
} np_session_state_t;

/* ── Session abort reason (UHDR only: it names seizure halts and user stops) ── */

typedef enum {
    NP_ABORT_NONE           = 0,
    NP_ABORT_USER           = 1,   /* user stopped session via app */
    NP_ABORT_SAFETY_MCU     = 2,   /* safety MCU asserted fault */
    NP_ABORT_WATCHDOG       = 3,   /* heartbeat watchdog fired */
    NP_ABORT_THERMAL        = 4,   /* over-temperature on any module */
    NP_ABORT_POWER          = 5,   /* USB-C PD negotiation failed */
    NP_ABORT_EEG_SEIZURE    = 6,   /* photoparoxysmal detection at Oz */
    NP_ABORT_MOD_FAULT      = 7,   /* module reported unrecoverable fault */
    NP_ABORT_LOG_FAIL       = 8,   /* UHDR write failure (eMMC) */
    NP_ABORT_PAUSE_TIMEOUT  = 9,   /* a pause outlasted the hardware owner's limit (SWR-SS-05) */
} np_abort_reason_t;

/* ═══════════════════════════════════════════════════════════════════════════════
 * Telemetry records
 *
 * Each module's np_mod_telemetry_fn fills one np_telemetry_record_t per tick.
 * The session logger routes it to UHDR or SHDR per the data classification
 * table in NP-FW-EMMC-001 Rev 1 §12.
 * ═══════════════════════════════════════════════════════════════════════════════ */

/* Session telemetry: none of it is written to SHDR (REQ-FWHUB-89 (b)).  The
 * PD ratio trend reaches SHDR only from the idle latest-state record, never
 * from session data (NP-FW-HUB-001 §6.8, F9); the fields below marked
 * "device condition" are read in session for control, not logged to SHDR. */
typedef struct {
    /* PD1/PD2 ratio per zone — device condition; not logged from a session. */
    float   pd_ratio[NP_HUB_ZONE_SLOT_COUNT];
    /* Per-zone NTC temperature peak — not logged from a session. */
    float   ntc_peak_c[NP_HUB_ZONE_SLOT_COUNT];
    /* Cumulative dose per zone (sum of wavelengths) — UHDR. */
    float   dose_J_cm2[NP_HUB_ZONE_SLOT_COUNT];
    /* Aggregate irradiance mW/cm² — UHDR. */
    float   irradiance_mW_cm2;
    /* Throttle event count since session start — not logged from a session. */
    uint32_t throttle_events;   /* a count: 32-bit, never saturates (OI-UINT16-01) */
    uint8_t  fault_mask;   /* bit n = 1 → slot n has active fault (faults reach SHDR via np_log_shdr_fault) */
} np_telem_pbm_t;

typedef struct {
    /* EEG waveform ring buffer (DMA-driven, NOT in this snapshot) — UHDR. */
    /* Impedance per channel (kohm) — UHDR. */
    float    impedance_kohm[NP_EEG_CHANNELS];
    /* EEG adaptive output: current dominant band — UHDR. */
    uint8_t  dominant_band;  /* np_eeg_band_t value */
    float    band_power_db[5]; /* delta/theta/alpha/beta/gamma (UHDR) */
} np_telem_eeg_t;

typedef struct {
    float    rmssd_ms;          /* HRV RMSSD — UHDR */
    float    coherence_score;   /* LF/(LF+HF)×10 — UHDR */
    float    hr_bpm;            /* instantaneous HR — UHDR */
    uint32_t impedance_ohm;     /* electrode contact impedance — UHDR; 32-bit, never narrowed (OI-UINT16-01) */
    bool     contact_confirmed; /* UHDR, never SHDR: derived from the contact impedance check, which measures
                                 * through the wearer (OI-PRIV-40, NP-PRIV-ANALYSIS-004;
                                 * data-architecture-detail.md §5.1).  A bool is no safer than the reading. */
} np_telem_vns_hrv_t;

typedef struct {
    float    current_ua;        /* actual delivered current — UHDR */
    float    impedance_kohm;    /* electrode impedance — UHDR */
    uint32_t charge_uC;         /* cumulative charge this session, µC — UHDR; 32-bit, never saturates (OI-UINT16-01) */
    bool     ramp_active;       /* SHDR */
} np_telem_stim_t;

typedef struct {
    uint8_t  active_mode;       /* current mode — SHDR */
    bool     goggle_seated;     /* Hall: goggles in wear position — SHDR */
    bool     eye_open;          /* IR proximity — UHDR */
    bool     ppx_halt;          /* photoparoxysmal halt in effect — UHDR, never SHDR (REQ-FWHUB-88) */
} np_telem_visual_t;

typedef struct {
    /* Per-channel impedance (UHDR); 21 elements for T2 wet-gel cap. */
    float    impedance_kohm[NP_QEEG_CHANNELS];
    uint32_t channel_mask;      /* active channel bitmask — SHDR */
    bool     sloreta_active;    /* SHDR */
} np_telem_qeeg_t;

typedef struct {
    uint32_t pulse_count;       /* pulses delivered this command — SHDR; 32-bit (OI-UINT16-01) */
    uint8_t  coil_temp_c;       /* coil temperature °C — SHDR */
    bool     emf_gate_active;   /* Helmholtz cancellation gate state — SHDR */
} np_telem_tms_t;

typedef struct {
    float    intensity_mw_cm2;  /* actual delivered irradiance — UHDR */
    float    dose_J_cm2;        /* cumulative dose this session — UHDR */
    float    tec_temp_c;        /* TEC measured temperature — SHDR */
    bool     throttle_active;   /* SHDR */
} np_telem_pbm_1170nm_t;

typedef struct {
    float    current_ua;        /* actual delivered current — UHDR */
    float    impedance_kohm;    /* electrode impedance — UHDR */
    bool     ramp_active;       /* SHDR */
} np_telem_clin_tacs_t;

typedef struct {
    uint8_t  gain_reg;          /* actual drive level register — SHDR */
    bool     sync_locked;       /* sync signal detected — SHDR */
} np_telem_vibrotactile_t;

/* Union of all module telemetry types, discriminated by mod_type. */
typedef struct {
    np_hub_mod_type_t mod_type;
    uint8_t           slot;
    uint32_t          session_ms;   /* session-relative timestamp */
    union {
        np_telem_pbm_t          pbm;
        np_telem_eeg_t          eeg;
        np_telem_vns_hrv_t      vns_hrv;
        np_telem_stim_t         stim;
        np_telem_visual_t       visual;
        np_telem_qeeg_t         qeeg;
        np_telem_tms_t          tms;
        np_telem_pbm_1170nm_t   pbm_1170nm;
        np_telem_clin_tacs_t    clin_tacs;   /* also used for hd_tdcs (shared HW) */
        np_telem_vibrotactile_t vibrotactile;
    } data;
} np_telem_record_t;

/* ═══════════════════════════════════════════════════════════════════════════════
 * UHDR / SHDR session record (written at session end)
 * ═══════════════════════════════════════════════════════════════════════════════ */

typedef struct {
    uint8_t  session_uuid[NP_HUB_PROTO_UUID_LEN]; /* from protocol (UHDR key) */
    uint32_t start_unix;         /* session start epoch (UHDR) */
    uint32_t duration_s;         /* actual elapsed (UHDR) */
    uint8_t  abort_reason;       /* np_abort_reason_t (UHDR) */
    uint32_t mods_active_mask;   /* bitmask: bit n = NP_MOD_* n was active (UHDR);
                                  * uint32 required — NP_MOD_VIBROTACTILE = 0x10 */
} np_session_uhdr_record_t;

/* The SHDR session-end record: the device session count, the firmware version
 * and whether the session stopped early, and nothing else (REQ-FWHUB-89,
 * OI-PRIV-21 and OI-PRIV-22 (NP-PRIV-ANALYSIS-004)).  Duration, abort reason,
 * the modalities that ran and the cause of any stop describe the person's
 * session and are UHDR only (np_session_uhdr_record_t above;
 * data-architecture-detail.md §5.1).  Add nothing here without a §5.1 ruling. */
typedef struct {
    uint32_t device_session_count; /* unsigned; no timestamp (SHDR) */
    uint8_t  firmware_version[4];  /* semver packed */
    uint8_t  stopped_early;        /* 1 if the session or any channel stopped before
                                    * its scheduled end, for ANY cause; never the
                                    * cause (REQ-FWHUB-89 (c)) */
} np_session_shdr_record_t;

/* ═══════════════════════════════════════════════════════════════════════════════
 * Module control function pointer types
 * ═══════════════════════════════════════════════════════════════════════════════ */

/*
 * init:     Called once when module is detected; allocates HAL resources.
 * control:  Called by session runner when a command becomes due.
 *           params==NULL, params_len==0 → stop.  For tDCS a cut, not a
 *           ramp-down: its enable request is withdrawn at once
 *           (np_mod_stim.c); only a pause ramps tDCS down.
 * telemetry:Called by telemetry task; fills *out with a snapshot.
 * shutdown: Called on session abort or module removal; immediate stop.
 */
typedef np_hub_status_t (*np_mod_init_fn)    (uint8_t slot);
typedef np_hub_status_t (*np_mod_control_fn) (uint8_t slot,
                                               const void *params,
                                               uint16_t    params_len);
typedef np_hub_status_t (*np_mod_telemetry_fn)(uint8_t          slot,
                                                np_telem_record_t *out);
typedef np_hub_status_t (*np_mod_shutdown_fn)(uint8_t slot);

/* ═══════════════════════════════════════════════════════════════════════════════
 * Safety MCU SPI frame
 * ═══════════════════════════════════════════════════════════════════════════════ */

typedef struct __attribute__((packed)) {
    uint8_t  magic[2];        /* NP_SAFETY_BEAT_MAGIC_0 / _1 */
    uint8_t  session_status;  /* NP_SESSION_STATUS_* bit flags (2 bits used) */
    uint8_t  enable_lo;       /* requested enable bitmask bits 0-7 */
    uint8_t  enable_hi;       /* bits 8-15 */
    uint8_t  reserved;
    uint16_t checksum;        /* sum of bytes [0..5]; wrapping uint16 */
} np_safety_tx_frame_t;

typedef struct __attribute__((packed)) {
    uint8_t  status;          /* NP_SAFETY_STATUS_* flags */
    uint8_t  granted_lo;      /* actually-granted enable bitmask bits 0-7 */
    uint8_t  granted_hi;
    uint8_t  fault_slot;      /* slot that caused fault; 0xFF=none */
    uint8_t  reserved[2];
    uint16_t checksum;
} np_safety_rx_frame_t;

/* np_safety_sig_cmd_t and all session-signature command frame constants
 * (NP_SAFETY_CMD_MAGIC_0/1, NP_SAFETY_CMD_SESSION_SIG, NP_SAFETY_CMD_FRAME_LEN,
 * NP_SESSION_HASH_LEN, NP_ED25519_SIG_SIZE) come from:
 *   firmware/common/include/np_spi_wire_types.h
 * which is included transitively via np_hub_config.h above.
 * Single source of truth — no duplicate definition in this file. */

/* ── SW-02 application entry point ────────────────────────────────────────────
 * Defined by src/np_hub_control_main.c; called by main() in
 * firmware/application/src/np_app_main.c after the SDK startup has run
 * SystemInit(), copied .data and zeroed .bss.  Declared here rather than by an
 * `extern` in the caller so the definition and the call are compared by the
 * compiler — NP-SW-CI-001 §4.8.  Does not return: it ends in
 * vTaskStartScheduler().  Not marked noreturn, because the function's own last
 * statement is an explicit `for(;;)` that documents the same thing and a
 * noreturn attribute here would be a promise about FreeRTOS rather than about
 * this code. */
void np_hub_control_app_main(void);

#endif /* NP_HUB_TYPES_H */
