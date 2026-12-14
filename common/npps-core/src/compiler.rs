//! The hub session-descriptor compiler (NP-FW-HUB-001 §4): a port of
//! common/lib/hubCompiler.ts. The wire format has one writer now. The caller supplies
//! what is not deterministic (the clock, the session UUID) and signs the raw region the
//! blob ends with a zeroed 64-byte slot for.

use crate::constants::hardware_limits as hw;
use crate::constants::hardware_profile::{self, HardwareProfile};
use crate::constants::socket_lattice::{NP_SOCKET_ID_MAX, NP_SOCKET_ID_MIN};
use crate::js::{js_round, num_string};
use crate::wavelength::{resolve_one_channel, Channel, WavelengthRules};
use crate::wavelength_version::{stamp_for, ResolvedSet, Stamp, STAMP_LEN};
use serde_json::Value;
use std::collections::HashMap;

pub const SIG_LEN: usize = 64;
const MAGIC: u32 = 0x4E50_4850;
const VERSION: u16 = 4;
/// 68 bytes through the hardware version and its three reserved bytes, then the 39-byte rules stamp, then the 16-byte
/// one-time upload challenge (v4, `REQ-FWHUB-97`). A literal, because `scripts/check-hub-wire-format.ts` reads it; the
/// assertions below keep it equal to its parts.
const HEADER_LEN: usize = 123;
/// Where the wavelength-rules stamp sits in the header (inside the signed region, `NP-FW-HUB-001` §4.2).
pub const RULES_STAMP_OFFSET: usize = 68;
/// Where the one-time upload challenge sits: the last 16 bytes of the header, inside the signed region (`NP-FW-HUB-001` §4.2,
/// `REQ-FWHUB-97`, `OI-PRIV-31`).
pub const UPLOAD_CHALLENGE_OFFSET: usize = 107;
/// The challenge's length: `common/npps/constants.json` `GattSizes.UPLOAD_CHALLENGE_LEN`.
pub const UPLOAD_CHALLENGE_LEN: usize = crate::constants::gatt_sizes::UPLOAD_CHALLENGE_LEN as usize;
const _: () = assert!(UPLOAD_CHALLENGE_OFFSET == RULES_STAMP_OFFSET + STAMP_LEN);
const _: () = assert!(HEADER_LEN == UPLOAD_CHALLENGE_OFFSET + UPLOAD_CHALLENGE_LEN);
const CMD_HDR_LEN: usize = 14;
const CMD_MAX: usize = 64;
const SOCKET_MASK_BYTES: usize = 16;
const TARGET_SLOT: u8 = 0x00;
const TARGET_SOCKET_MASK: u8 = 0x01;
const SLOT_FIRST_VALID: u32 = 5;
const SLOT_MAX: u32 = 19;
const SLOT_NONE: u8 = 0xFF;

const SLOT_EEG: u32 = 5;
const SLOT_AUDIO: u32 = 6;
const SLOT_VISUAL: u32 = 7;
const SLOT_VNS_HRV: u32 = 8;
const SLOT_INTRANASAL: u32 = 9;
const SLOT_CVNS: u32 = 10;
const SLOT_QEEG: u32 = 11;
const SLOT_TMS: u32 = 12;
const SLOT_PBM_1170NM: u32 = 13;
const SLOT_CLIN_TACS: u32 = 14;
const SLOT_HD_TDCS: u32 = 15;
const SLOT_VIBROTACTILE: u32 = 16;
const SLOT_BES_TACS: u32 = 17;
const SLOT_TDCS: u32 = 18;

const MOD_PBM_BASE: u8 = 0x01;
const MOD_PBM_SMART: u8 = 0x02;
const MOD_INTRANASAL: u8 = 0x03;
const MOD_EEG: u8 = 0x04;
const MOD_BES_TACS: u8 = 0x05;
const MOD_TDCS: u8 = 0x06;
const MOD_VNS_HRV: u8 = 0x07;
const MOD_AUDIO: u8 = 0x08;
const MOD_VISUAL: u8 = 0x09;
const MOD_CVNS: u8 = 0x0A;
const MOD_QEEG_21CH: u8 = 0x0B;
const MOD_TMS: u8 = 0x0C;
const MOD_PBM_1170NM: u8 = 0x0D;
const MOD_CLIN_TACS: u8 = 0x0E;
const MOD_HD_TDCS: u8 = 0x0F;
const MOD_VIBROTACTILE: u8 = 0x10;

const FLAG_T2_TIER: u8 = 1;
const FLAG_AUTONOMOUS: u8 = 1 << 1;

// The values of the enumerated parameter fields, named rather than numbered (NP-CONV-001 section 6.1, OI-CONV-10). Each is the
// firmware's constant of the same name with NP_ in front (np_hub_config.h; the HRV protocols are np_hrv_types.h's
// np_hrv_protocol_t), and scripts/check-hub-wire-format.ts holds the two equal. There is one set per field: the same number
// means different things in different fields (side 0 is bilateral on the intranasal probe, left on the auricular clip and
// right on the cervical accessory). Bit values are written as literals, which the gate reads.
const PBM_CH_1064: u8 = 0x04;
const INS_SIDE_BILATERAL: u8 = 0;
// The notch the compiler writes is always the mains the helmet measures where it is used: a protocol does not know where
// it will run, and the helmet runs with no device connected (the principal, 2026-12-09, OI-NPPS-EEG-01).
const EEG_NOTCH_MAINS: u8 = 3;
const EEG_REF_LINKED_EAR: u8 = 0;
const EEG_REF_CSD: u8 = 1;
const EEG_ADAPT_NONE: u8 = 0;
const EEG_ADAPT_PBM_FREQ: u8 = 0x01;
const EEG_ADAPT_AUDIO_FREQ: u8 = 0x02;
const QEEG_REF_LINKED_EAR: u8 = 0;
const QEEG_REF_CZ: u8 = 1;
const QEEG_REF_AVERAGE: u8 = 2;
const BES_WAVE_SINE: u8 = 0;
const BES_WAVE_BIPHASIC_SQUARE: u8 = 1;
/// The two sites BES/tACS is delivered between. The language gives a `bes_tacs` block no site field, so every BES block
/// has had one montage: F3 and F4, the sites the three-pair code's 0 named, which the compiler always wrote. The wire now
/// names the two sites (`REQ-FWHUB-133`), and the compiler writes these, unchanged (`REQ-NPPS-69`). A way for a block
/// to choose its sites is `OI-NPPS-TES-03`. Nothing derives the montage (`UC-396`).
const BES_SITES: (&str, &str) = ("F3", "F4");
const VNS_SIDE_LEFT: u8 = 0;
const VNS_SIDE_RIGHT: u8 = 1;
const VNS_SIDE_BILATERAL: u8 = 2;
const HRV_PROTO_STANDALONE: u8 = 0;
const HRV_PROTO_TAVNS_SYNC: u8 = 1;
const HRV_PROTO_EEG_DUAL: u8 = 2;
const HRV_PROTO_PBM: u8 = 3;
const AUDIO_MODE_BINAURAL: u8 = 0;
const AUDIO_MODE_ISOCHRONIC: u8 = 1;
const AUDIO_MODE_PINK_NOISE: u8 = 2;
const AUDIO_MODE_BROWN_NOISE: u8 = 3;
const AUDIO_MODE_OFF: u8 = 4;
const VISUAL_MODE_PHOTIC: u8 = 0;
const VISUAL_MODE_EMDR: u8 = 1;
const VISUAL_MODE_RETINAL_PBM: u8 = 2;
const VISUAL_WL_BOTH: u8 = 2;
const VISUAL_SHADE_NONE: u8 = 0;
const VISUAL_SHADE_S1_OPAQUE: u8 = 1;
const CVNS_SIDE_RIGHT: u8 = 0;
const TMS_PROTO_RTMS: u8 = 0;
const TMS_PROTO_TBS: u8 = 1;
const TMS_PROTO_ITBS: u8 = 2;
const STIM_TARGET_DLPFC_L: u8 = 0;
const STIM_TARGET_DLPFC_R: u8 = 1;
const STIM_TARGET_VLPFC_L: u8 = 2;
const STIM_TARGET_ACC: u8 = 3;
const STIM_TARGET_MPFC: u8 = 4;
const STIM_TARGET_M1_L: u8 = 5;
const STIM_TARGET_M1_R: u8 = 6;
const CLIN_TACS_WAVE_SINE: u8 = 0;
const CLIN_TACS_WAVE_BIPHASIC_SQUARE: u8 = 1;
const CLIN_TACS_WAVE_TRIANGLE: u8 = 2;
const HD_MONTAGE_RING_4X1: u8 = 0;
const HD_MONTAGE_BILATERAL_4X1: u8 = 1;
const HD_MONTAGE_STANDARD_2EL: u8 = 2;
const VIBRO_SYNC_AUDIO: u8 = 0x01;
const VIBRO_SYNC_VISUAL: u8 = 0x02;

/// Full-scale irradiance of a channel, mW/cm² (NP-HW-HEXTILE-001 §4.3; register rows UC-064, UC-065). The figures are the
/// target helmet's hardware profile's (`hardware/profiles/hw-v<N>.json`), shared with the web's `pbmDrive.ts`
/// (OI-NPPS-ABS-02): this file holds none.
fn pbm_full_scale(profile: &HardwareProfile, ch: Channel) -> f64 {
    match ch {
        Channel::Led660 => profile.PBM_FULL_SCALE_660_MW_CM2,
        Channel::Led808 => profile.PBM_FULL_SCALE_808_MW_CM2,
        Channel::Led1064 => profile.PBM_FULL_SCALE_1064_MW_CM2,
    }
}

/// The hardware profile of the helmet the descriptor is compiled for: its design constants (pad areas, emitter full scale),
/// which no protocol states. The version is stamped in the header, so the descriptor names the profile it was built from.
/// A version with no profile is refused: compiling against figures of another layout would sign a dose nobody checked.
fn profile(opts: &CompileOptions) -> R<&'static HardwareProfile> {
    if !(1..=15).contains(&opts.hardware_version) {
        return Err(format!(
            "The hardware version {} is not one a helmet can have (1 to 15). Give the version of the helmet the protocol is compiled for.",
            opts.hardware_version
        ));
    }
    hardware_profile::for_version(opts.hardware_version).ok_or_else(|| {
        format!(
            "There is no hardware profile for hardware version {} (hardware/profiles/hw-v{}.json), so its pad areas and emitter figures are unknown. The protocol is refused.",
            opts.hardware_version, opts.hardware_version
        )
    })
}
/// Acoustic output ceiling, dB SPL at the ear: absolute, not a fraction of any driver's range
/// (NP-HW-AUDIO-001 REQ-AUDIO-19). Equals `NP_AUDIO_MAX_LEVEL_HALF_DB` / 2 in `np_hub_config.h`.
const AUDIO_MAX_DB_SPL: f64 = hw::AUDIO_MAX_DB_SPL;
const AUDIO_MAX_TONE_HZ: f64 = hw::AUDIO_MAX_TONE_HZ;
const EPS: f64 = 1e-9;
/// Bits of the clinical tACS channel mask on the hub wire: three bytes (`np_mod_clin_tacs_params_t`, OI-TACS-01). No
/// profile's driver may have more channels than the wire can address.
const CLINICAL_TACS_WIRE_MASK_BITS: f64 = 24.0;

pub type CompileError = String;
type R<T> = Result<T, CompileError>;

pub struct CompileOptions<'a> {
    pub device_serial: Option<&'a [u8]>,
    /// Zone name → its 1-based socket ids.
    pub zones: Option<&'a HashMap<String, Vec<u32>>>,
    pub clinician_sockets: Option<&'a [u32]>,
    pub wavelength_rules: Option<&'a WavelengthRules>,
    /// Autonomous: sets NP_PROTO_FLAG_AUTONOMOUS (NP-FW-HUB-001 §4.1). No firmware reader yet.
    pub autonomous: bool,
    pub now_unix: u32,
    pub session_uuid: [u8; 16],
    /// The hardware version of the helmet the descriptor is compiled for (`SWR-HV-08`), 1 to 15. It is written into the
    /// header, inside the signed region, and the hub compares it with its own at load.
    pub hardware_version: u8,
    /// The ids of the cautions the author has acknowledged (`zones::Block::ack_id`). A protocol in the caution zone
    /// compiles only when every one of its cautions is here; one in the danger zone never compiles.
    pub acknowledged_cautions: &'a [String],
    /// The one-time upload challenge the app read from the hub's `UPLOAD_CHALLENGE` characteristic on this link, right
    /// before this compile (`REQ-FWHUB-97`, `OI-PRIV-31`). Written into the header's last 16 bytes, inside the signed
    /// region; the hub refuses a descriptor that does not carry the challenge it issued for this upload. `None` writes
    /// zeros, as an absent serial does: such a descriptor is for a test or a golden file and no hub accepts it.
    pub upload_challenge: Option<[u8; UPLOAD_CHALLENGE_LEN]>,
    /// The pulse shapes the caller defines, as the parser gives them (a JSON array). A shape an isochronic block names is looked
    /// up here first and then in the shipped library (`pulse_shape::resolve`); one found nowhere is refused (`OI-AUDIOHW-19`).
    pub pulse_shapes: Option<&'a Value>,
}

pub struct Compiled {
    /// Header, commands and a zeroed 64-byte signature slot.
    pub blob: Vec<u8>,
    pub is_t2: bool,
    pub cmd_count: usize,
    /// The wavelength-rules stamp written into the header (`SWR-HV-03`): the set the compiler used, as its release when
    /// the hash is in the register and otherwise as an owner set over the newest release.
    pub rules_stamp: Stamp,
}

/// The wavelength-rules stamp a descriptor carries (`SWR-HV-03`, `NP-FW-HUB-001` §4.2). The app reads it from a stored
/// descriptor to say whether the rules in force still map that protocol the way it was compiled.
pub fn descriptor_rules_stamp(blob: &[u8]) -> R<Stamp> {
    if blob.len() < HEADER_LEN + SIG_LEN {
        return Err("a descriptor is at least its header and signature".into());
    }
    if blob[0..4] != MAGIC.to_le_bytes() || blob[4..6] != VERSION.to_le_bytes() {
        return Err("not a version 4 session descriptor".into());
    }
    Stamp::decode(&blob[RULES_STAMP_OFFSET..RULES_STAMP_OFFSET + STAMP_LEN])
}

#[derive(Clone, PartialEq)]
enum Target {
    Slot(u32),
    Sockets(Vec<u32>),
}

#[derive(Clone)]
struct Cmd {
    block: usize,
    mod_type: u8,
    target: Target,
    start_ms: f64,
    duration_ms: f64,
    params: Vec<u8>,
}

struct Encoded {
    mod_type: u8,
    target: Target,
    params: Vec<u8>,
}

fn f(v: &Value, k: &str) -> f64 {
    v[k].as_f64().unwrap_or(f64::NAN)
}
/// An enumerated field's value, or the field table's default when the JSON leaves it out (an absent field takes its
/// default, as the parser gives it; REQ-NPPS-49). The value itself was checked against the table's list in `encode`.
fn choice<'a>(v: &'a Value, ty: &str, k: &str) -> &'a str {
    if let Some(x) = v.get(k).and_then(Value::as_str) {
        return x;
    }
    crate::table::table()
        .modality(ty)
        .and_then(|m| m["fields"].as_array())
        .and_then(|fs| fs.iter().find(|f| f["json"] == k))
        .and_then(|f| f["default"].as_str())
        .unwrap_or("")
}

fn s<'a>(v: &'a Value, k: &str) -> &'a str {
    v[k].as_str().unwrap_or("")
}
fn b(v: &Value, k: &str) -> bool {
    v[k].as_bool().unwrap_or(false)
}

/// A parameter the descriptor cannot encode without. A missing or non-finite one is refused: `f64::min`/`max` return the
/// other operand for NaN, so a missing intensity clamped to its ceiling would otherwise compile to the ceiling.
fn required(v: &Value, k: &str, what: &str) -> R<f64> {
    let x = f(v, k);
    if x.is_finite() {
        Ok(x)
    } else {
        Err(format!("{what}: {k} is required and must be a finite number. The protocol is refused, not given a default."))
    }
}

/// `value × scale`, rounded, as a register that must not exceed `max`. Above it the protocol is refused, never clamped
/// (CLAUDE.md §3: a ceiling refuses a protocol, it does not reshape one).
fn scaled(v: &Value, k: &str, what: &str, scale: f64, max: f64, unit: &str) -> R<f64> {
    let x = required(v, k, what)?;
    let r = js_round(x * scale);
    if x < 0.0 || r > max {
        return Err(format!(
            "{what}: {k} {} {unit} is outside what the drive can deliver (0–{} {unit}). The protocol is refused, not reduced to fit.",
            num_string(x),
            num_string(max / scale)
        ));
    }
    below_one_step(x, r, k, what, 1.0 / scale, unit)?;
    Ok(r)
}

/// As [`scaled`], for a bound that is the width of the wire field and not a limit of the drive: `value × scale`, rounded,
/// must fit `0..=max`. A value the field cannot carry is refused, never capped at the field's largest value and never
/// wrapped modulo its width (REQ-NPPS-33).
fn carried(v: &Value, k: &str, what: &str, scale: f64, max: f64, unit: &str) -> R<f64> {
    let x = required(v, k, what)?;
    let r = js_round(x * scale);
    if x < 0.0 || r > max {
        return Err(format!(
            "{what}: {k} {} {unit} is outside what the descriptor can carry (0–{} {unit}). The protocol is refused, not reduced or wrapped to fit.",
            num_string(x),
            num_string(max / scale)
        ));
    }
    below_one_step(x, r, k, what, 1.0 / scale, unit)?;
    Ok(r)
}

/// A value above zero whose register would be 0. Zero on the wire means something else (off, continuous wave, a firmware
/// default), so the value is refused: raising it to the first step, or dropping it to zero, would each deliver a stimulus
/// nobody authored (REQ-NPPS-33 (c)). Rounding to the nearest step above that is the register's resolution, not a clamp.
fn below_one_step(x: f64, register: f64, k: &str, what: &str, step: f64, unit: &str) -> R<()> {
    if x > 0.0 && register < 1.0 {
        return Err(format!(
            "{what}: {k} {} {unit} is below the smallest step the descriptor can carry ({} {unit}). The protocol is refused, not raised to that step or dropped to zero.",
            num_string(x),
            num_string(step)
        ));
    }
    Ok(())
}

/// The intranasal and 1170 nm pulse-frequency byte (the transcranial tile takes millihertz instead, OI-PBMTILE-01): whole Hz in one byte, 0 for continuous wave. A missing or negative frequency used to
/// become continuous wave and one above 255 Hz wrapped (300 Hz became 44); each is refused (REQ-NPPS-33).
fn freq_code(hz: f64, what: &str) -> R<u8> {
    if !hz.is_finite() {
        return Err(format!("{what}: frequencyHz is required and must be a finite number. The protocol is refused, not given a default."));
    }
    if hz < 0.0 || hz > 255.0 {
        return Err(format!(
            "{what}: frequencyHz {} Hz is outside what the descriptor can carry (0 for continuous wave, or 1–255 Hz). The protocol is refused, not reduced or wrapped to fit.",
            num_string(hz)
        ));
    }
    // The descriptor carries whole hertz in one byte, so a frequency that is not whole would run as another one: 0.75 Hz as
    // 1 Hz, 2.4 Hz as 2 Hz. It is refused, not rounded (the principal, 2026-11-20, OI-NPPS-CLAMP-01 (b)). That also leaves
    // no value above zero that could be written as 0, which is continuous wave.
    if hz.fract() != 0.0 {
        return Err(format!(
            "{what}: frequencyHz {} Hz is not a whole number of hertz, which is all the descriptor carries (one byte, 1–255 Hz, or 0 for continuous wave). The protocol is refused, not rounded to a frequency nobody authored.",
            num_string(hz)
        ));
    }
    Ok(hz as u8)
}

/// The PBM duty register, 0.5 % per step. A duty above `PBM_DUTY_CYCLE_MAX_PERCENT` (25 %) is refused, as the validator
/// and the hub refuse it (REQ-FWHUB-78 (d), (e)); it used to be encoded as 25 %. Continuous wave is 100 % duty and is
/// refused with it. INTERIM: the limit goes with the pre-signing irradiance check of OI-HEXTILE-31, and not before.
fn duty_reg(hz: f64, pct: f64, what: &str) -> R<u8> {
    if !pct.is_finite() {
        return Err(format!("{what}: dutyCyclePercent is required and must be a finite number. The protocol is refused, not given a default."));
    }
    if hz <= 0.0 && pct != 100.0 {
        return Err(format!(
            "frequency 0 selects continuous wave, which has no duty cycle, but the block's duty is {}%. Set the duty to 100 % for CW, or give a pulse frequency above 0.",
            num_string(pct)
        ));
    }
    if pct > hw::PBM_DUTY_CYCLE_MAX_PERCENT {
        let cw = if hz <= 0.0 { " Continuous wave is 100 % duty, so it is refused until that limit is lifted (OI-HEXTILE-31)." } else { "" };
        return Err(format!(
            "{what}: duty cycle {}% exceeds firmware maximum of {}%.{cw} The protocol is refused, not reduced to fit.",
            num_string(pct),
            num_string(hw::PBM_DUTY_CYCLE_MAX_PERCENT)
        ));
    }
    if pct < 0.0 {
        return Err(format!("{what}: duty cycle {}% is below zero. The protocol is refused, not reshaped.", num_string(pct)));
    }
    let r = js_round(pct * 2.0);
    below_one_step(pct, r, "dutyCyclePercent", what, 0.5, "%")?;
    Ok(r as u8)
}

fn irradiance_to_register(irr: f64, full_scale: f64, channel: &str) -> R<u8> {
    if !irr.is_finite() || irr <= 0.0 {
        return Err(format!("PBM irradiance must be positive, got {} mW/cm².", num_string(irr)));
    }
    if irr > full_scale * (1.0 + EPS) {
        return Err(format!(
            "PBM irradiance {} mW/cm² exceeds what {channel} delivers at full drive ({} mW/cm²). The protocol is refused, not reduced to fit.",
            num_string(irr),
            num_string(full_scale)
        ));
    }
    // Register 0 is "channel not driven". An irradiance under half a step used to be raised to register 1, which at
    // 403 mW/cm² full scale is 1.58 mW/cm² whatever was authored; it is refused (REQ-NPPS-33 (c)). The upper bound needs
    // no clamp: the check above holds the register to 255.
    let r = js_round(irr / full_scale * 255.0);
    if r < 1.0 {
        return Err(format!(
            "PBM irradiance {} mW/cm² is below the smallest step {channel} delivers ({} mW/cm²). The protocol is refused, not raised to that step.",
            num_string(irr),
            num_string(js_round(full_scale / 255.0 * 100.0) / 100.0)
        ));
    }
    Ok(r as u8)
}

/// dB SPL at the ear → the wire byte, 2 × dB (0.5 dB steps). Refuses a level that is not positive and finite, or
/// above the ceiling; never reduces one to fit.
fn db_to_level_half_db(db: f64) -> R<u8> {
    if !db.is_finite() || db <= 0.0 || db > AUDIO_MAX_DB_SPL + EPS {
        return Err(format!(
            "Audio level {} dB SPL is outside 0–{} dB SPL, the acoustic output ceiling. The protocol is refused, not reduced to fit.",
            num_string(db),
            num_string(AUDIO_MAX_DB_SPL)
        ));
    }
    // Level byte 0 is "output off". A level under 0.25 dB used to be raised to 0.5 dB; it is refused (REQ-NPPS-33 (c)).
    // The upper bound needs no clamp: the check above holds the byte to 2 × the ceiling.
    let r = js_round(db * 2.0);
    if r < 1.0 {
        return Err(format!(
            "Audio level {} dB SPL is below the smallest step the descriptor can carry (0.5 dB). The protocol is refused, not raised to that step.",
            num_string(db)
        ));
    }
    Ok(r as u8)
}

/// `v` as an unsigned wire field of `max`: a whole number in range, or a refusal. The last check before a value is
/// written, behind the per-field checks that name the authored value in its own unit. It replaces the wrapping
/// conversions (`to_u8`, `to_u16`, `to_u32`) this file used to write with, which reduced a value modulo the field's width
/// (REQ-NPPS-33 (b)).
fn uint(v: f64, max: f64, what: &str) -> R<f64> {
    if v.is_finite() && v >= 0.0 && v <= max && v.fract() == 0.0 {
        Ok(v)
    } else {
        Err(format!(
            "{what}: {} is not a whole number in 0–{}, which is what the descriptor field carries. The protocol is refused, not wrapped or cut to fit.",
            num_string(v),
            num_string(max)
        ))
    }
}

fn put16(buf: &mut [u8], at: usize, v: f64, what: &str) -> R<()> {
    buf[at..at + 2].copy_from_slice(&(uint(v, 65535.0, what)? as u16).to_le_bytes());
    Ok(())
}

fn put32(buf: &mut [u8], at: usize, v: f64, what: &str) -> R<()> {
    buf[at..at + 4].copy_from_slice(&(uint(v, f64::from(u32::MAX), what)? as u32).to_le_bytes());
    Ok(())
}

/// A time on the session clock as the descriptor's 32-bit millisecond field. A negative time used to wrap to weeks, one
/// past 2^32 ms wrapped to its remainder, and a time above zero and under 1 ms became 0, which in a command's duration
/// means "until stopped" (REQ-NPPS-33 (b), (c)). Whole milliseconds are the field's resolution.
fn wire_ms(v: f64, what: &str) -> R<u32> {
    if !v.is_finite() || v < 0.0 || v > f64::from(u32::MAX) {
        return Err(format!(
            "{what} {} ms is outside what the descriptor can carry (0–{} ms). The protocol is refused, not wrapped or cut to fit.",
            num_string(v),
            u32::MAX
        ));
    }
    if v > 0.0 && v < 1.0 {
        return Err(format!(
            "{what} {} ms is under the descriptor's 1 ms resolution and would be written as 0. The protocol is refused, not rounded to zero.",
            num_string(v)
        ));
    }
    Ok(v.trunc() as u32)
}

// ── targets ──────────────────────────────────────────────────────────────────

struct SerializedTarget {
    kind: u8,
    slot_id: u8,
    block: Vec<u8>,
}

fn serialize_target(t: &Target) -> R<SerializedTarget> {
    match t {
        Target::Slot(slot) => {
            if *slot < SLOT_FIRST_VALID || *slot >= SLOT_MAX {
                return Err(format!(
                    "Slot {slot} is not addressable: slots below {SLOT_FIRST_VALID} are the retired zone-module slots (cranial targets use sockets), and {SLOT_MAX} is the end of the slot domain."
                ));
            }
            Ok(SerializedTarget { kind: TARGET_SLOT, slot_id: *slot as u8, block: vec![] })
        }
        Target::Sockets(sockets) => {
            if sockets.is_empty() {
                return Err("Command targets no sockets — resolve the zone to at least one socket.".into());
            }
            let mut mask = vec![0u8; SOCKET_MASK_BYTES];
            for &id in sockets {
                if i64::from(id) < NP_SOCKET_ID_MIN || i64::from(id) > NP_SOCKET_ID_MAX {
                    return Err(format!(
                        "Socket {id} is not a socket on this helmet (valid ids are {NP_SOCKET_ID_MIN}–{NP_SOCKET_ID_MAX}). Check the zone's socket list."
                    ));
                }
                let bit = (id - 1) as usize;
                mask[bit >> 3] |= 1 << (bit & 7);
            }
            Ok(SerializedTarget { kind: TARGET_SOCKET_MASK, slot_id: SLOT_NONE, block: mask })
        }
    }
}

// ── public entry ─────────────────────────────────────────────────────────────

/// The zone gate (`docs/reference/safety-zones.md`): danger is refused, and caution is refused until it is acknowledged.
fn zone_gate(proto: &Value, opts: &CompileOptions) -> R<()> {
    use crate::zones::{evaluate, Zone};
    let mut unacknowledged = Vec::new();
    for b in evaluate(proto, profile(opts)?) {
        for a in &b.axes {
            match a.zone() {
                Zone::Danger => {
                    return Err(format!(
                        "{} block {}: {} {} {} is in the danger zone (limit {} {}). The protocol is refused.",
                        b.kind, b.index, a.name, num_string(js_round(a.value * 100.0) / 100.0), a.unit,
                        num_string(a.danger.unwrap_or(f64::NAN)), a.unit
                    ));
                }
                Zone::Caution => {
                    let id = b.ack_id(a);
                    if !opts.acknowledged_cautions.contains(&id) {
                        unacknowledged.push(format!(
                            "{} block {}: {} {} {} (caution from {} {}), acknowledge as \"{id}\"",
                            b.kind, b.index, a.name, num_string(js_round(a.value * 100.0) / 100.0), a.unit, num_string(a.caution), a.unit
                        ));
                    }
                }
                Zone::Safe => {}
            }
        }
    }
    if unacknowledged.is_empty() {
        Ok(())
    } else {
        Err(format!(
            "The protocol is in the caution zone and has not been acknowledged: {}. Pass each id in acknowledgedCautions to compile it.",
            unacknowledged.join("; ")
        ))
    }
}

pub fn compile_protocol(proto: &Value, opts: &CompileOptions) -> R<Compiled> {
    // SWR-HV-08 / UC-080: the version is a nibble of the helmet's tier byte, so 1 to 15; 0 is no version. A value
    // outside it is refused, never clamped, because a descriptor stamped for a layout that cannot exist is a mistake.
    profile(opts)?;
    let timing = &proto["timingMode"];
    let is_duration = timing["type"] == "duration";
    let session_ms = if is_duration { f(timing, "seconds") * 1000.0 } else { 0.0 };
    // SWR-SS-01: a session is finite and non-zero. A zero (or negative, or missing) duration is refused here
    // as well as in the validator, because this is the last place before the descriptor is signed.
    if is_duration && !(session_ms > 0.0) {
        return Err("Session duration must be greater than zero. Give the protocol a duration, or use interval_count with intervals that end.".into());
    }

    // An interval_count session runs each block's interval cycle `count` times unless the block states its own repeat.
    let default_repeats = if is_duration {
        None
    } else {
        let n = f(timing, "count");
        if !(n >= 1.0) || n.fract() != 0.0 {
            return Err(format!(
                "interval_count must be a whole number of 1 or more, got {}. Give the number of times each interval repeats, or use a duration.",
                num_string(n)
            ));
        }
        Some(n)
    };

    let mut cmds: Vec<Cmd> = Vec::new();
    let mut is_t2 = false;
    let empty = Vec::new();
    let mods = proto["modalities"].as_array().unwrap_or(&empty);
    for (block, m) in mods.iter().enumerate() {
        if m["enabled"] == false {
            continue;
        }
        let ty = s(m, "type");
        if matches!(ty, "qeeg_21ch" | "tms" | "pbm_deep_1170nm" | "clinical_tacs" | "hd_tdcs" | "cervical_vns") {
            is_t2 = true;
        }
        let generated = build_commands(ty, &m["params"], &m["interval"], session_ms, default_repeats, opts)?;
        // REQ-NPPS-70: an rTMS block whose pulses do not fit the time it runs is refused here as well as in the validator,
        // because this is the last place before the descriptor is signed.
        if let Some(o) = rtms_overfull(proto, m) {
            return Err(o.refusal(block + 1));
        }
        for mut c in generated {
            c.block = block;
            cmds.push(c);
            if cmds.len() > CMD_MAX {
                return Err(format!(
                    "Protocol exceeds maximum command count ({CMD_MAX}). Reduce interval repeats or the number of enabled modalities."
                ));
            }
        }
    }

    // A parameter the descriptor cannot encode is refused above with its own message; the zone gate then judges the dose.
    zone_gate(proto, opts)?;

    merge_overlapping_pbm(&mut cmds, session_ms)?;

    if cmds.is_empty() {
        return Err("Protocol produces no commands — no enabled modalities".into());
    }

    cmds.sort_by(|a, b| a.start_ms.partial_cmp(&b.start_ms).unwrap_or(std::cmp::Ordering::Equal));

    // The length the descriptor carries. A duration protocol states it. An interval-count protocol does not, so it is
    // computed: the end of the last command (a stop is a command at its own start). A block that starts and never stops
    // (no interval) would run for ever in such a session, and sessions cannot be infinite (SWR-SS-01), so it is refused.
    let session_len_ms = if is_duration {
        session_ms
    } else {
        if let Some(open) = cmds.iter().find(|c| c.duration_ms == 0.0 && !c.params.is_empty()) {
            let ty = proto["modalities"][open.block]["type"].as_str().unwrap_or("a block");
            return Err(format!(
                "Block {} ({ty}) has no interval, so it never stops, and the protocol sets interval_count instead of a duration. A session cannot be infinite: give the protocol a duration, or give the block an interval_on.",
                open.block + 1
            ));
        }
        cmds.iter().map(|c| c.start_ms + c.duration_ms).fold(0.0, f64::max)
    };
    if !(session_len_ms > 0.0) {
        return Err("Session length is zero: the commands end at the moment they start. Give the protocol a duration, or give a block an interval_on greater than zero.".into());
    }

    finish(cmds, session_len_ms, is_t2, opts)
}

/// The descriptor of `cmds`: header, commands and a zeroed signature slot. Shared by a protocol and a composite.
fn finish(cmds: Vec<Cmd>, session_len_ms: f64, is_t2: bool, opts: &CompileOptions) -> R<Compiled> {
    let targets: Vec<SerializedTarget> = cmds.iter().map(|c| serialize_target(&c.target)).collect::<R<_>>()?;
    let times: Vec<(u32, u32)> = cmds
        .iter()
        .map(|c| {
            let n = c.block + 1;
            Ok((
                wire_ms(c.start_ms, &format!("Block {n}: a command's start (startOffsetSeconds and the interval)"))?,
                wire_ms(c.duration_ms, &format!("Block {n}: a command's duration (intervalOnSeconds)"))?,
            ))
        })
        .collect::<R<_>>()?;
    let payload: usize =
        cmds.iter().zip(&targets).map(|(c, t)| CMD_HDR_LEN + t.block.len() + c.params.len()).sum();
    let mut blob = vec![0u8; HEADER_LEN + payload + SIG_LEN];

    // The rules this descriptor was compiled under (SWR-HV-03). A set with a value off the 0.1 pm grid has no canonical
    // form and is never stamped, so the compile is refused with the value named (NP-NPPS-REF-001 §7a.1).
    let default_rules = WavelengthRules::default_rules();
    let rules_stamp = stamp_for(&ResolvedSet::from_rules(opts.wavelength_rules.unwrap_or(&default_rules))?)?;

    let mut flags = 0u8;
    if is_t2 {
        flags |= FLAG_T2_TIER;
    }
    if opts.autonomous {
        flags |= FLAG_AUTONOMOUS;
    }
    blob[0..4].copy_from_slice(&MAGIC.to_le_bytes());
    blob[4..6].copy_from_slice(&VERSION.to_le_bytes());
    blob[6] = flags;
    blob[7] = cmds.len() as u8;
    blob[8..24].copy_from_slice(&opts.session_uuid);
    blob[24..28].copy_from_slice(&opts.now_unix.to_le_bytes());
    if let Some(serial) = opts.device_serial {
        // The field is 32 bytes. A shorter serial is zero-filled (the field's padding); a longer one used to be cut to
        // its first 32 bytes, which names a different device, and is refused (REQ-NPPS-33 (d)).
        if serial.len() > 32 {
            return Err(format!(
                "The device serial is {} bytes and the descriptor carries at most 32. The protocol is refused, not signed for a serial cut to fit.",
                serial.len()
            ));
        }
        blob[28..28 + serial.len()].copy_from_slice(serial);
    }
    let session_wire_ms = wire_ms(session_len_ms, "The session length")?;
    cvns_block_lengths(&cmds, &times, session_wire_ms)?;
    blob[60..64].copy_from_slice(&session_wire_ms.to_le_bytes());
    // The helmet hardware version, then three reserved bytes that stay zero (SWR-HV-08, NP-FW-HUB-001 §4.2).
    blob[64] = opts.hardware_version;
    // The wavelength-rules stamp, inside the signed region, and not in the protocol's content hash (`SWR-HV-01`).
    blob[RULES_STAMP_OFFSET..RULES_STAMP_OFFSET + STAMP_LEN].copy_from_slice(&rules_stamp.encode());
    // The one-time upload challenge (REQ-FWHUB-97), inside the signed region. Zeros when none was given.
    if let Some(challenge) = opts.upload_challenge {
        blob[UPLOAD_CHALLENGE_OFFSET..UPLOAD_CHALLENGE_OFFSET + UPLOAD_CHALLENGE_LEN].copy_from_slice(&challenge);
    }

    let mut off = HEADER_LEN;
    for ((c, t), (start, duration)) in cmds.iter().zip(&targets).zip(&times) {
        blob[off] = c.mod_type;
        blob[off + 1] = t.slot_id;
        blob[off + 2..off + 6].copy_from_slice(&start.to_le_bytes());
        blob[off + 6..off + 10].copy_from_slice(&duration.to_le_bytes());
        blob[off + 10..off + 12].copy_from_slice(&(c.params.len() as u16).to_le_bytes());
        blob[off + 12] = t.kind;
        blob[off + 13] = t.block.len() as u8;
        off += CMD_HDR_LEN;
        blob[off..off + t.block.len()].copy_from_slice(&t.block);
        off += t.block.len();
        blob[off..off + c.params.len()].copy_from_slice(&c.params);
        off += c.params.len();
    }
    Ok(Compiled { blob, is_t2, cmd_count: cmds.len(), rules_stamp })
}

/// The time the cervical VNS library's two ramps take, in seconds: every cervical block ramps up and then down
/// (`NP_CVNS_RAMP_UP_S`, `NP_CVNS_RAMP_DOWN_S`), so a block whose whole seconds are no more than this never holds the
/// authored level, and the hub refuses it at upload (`NP_HUB_ERR_CVNS_BLOCK_TOO_SHORT`, `REQ-FWHUB-78` (k)). A function of
/// the two ramps, never a figure written beside them (`CLAUDE.md` §18): it moves when either ramp moves. The ramps are fixed
/// because the library fixes them (`CERVICAL_VNS_RAMP_UP_SECONDS` in `common/npps/constants.json`).
pub fn cervical_vns_ramps_s(ramp_up_s: f64, ramp_down_s: f64) -> f64 {
    ramp_up_s + ramp_down_s
}

/// The longest cervical VNS block the library can represent, in seconds: its length field is 16 bits
/// (`np_cvns_session_config_t.duration_s`), so a longer block is refused at upload (`NP_HUB_ERR_CVNS_BLOCK_TOO_LONG`,
/// `REQ-FWHUB-78` (k)). The width of a field, not a limit.
const CVNS_BLOCK_MAX_S: u64 = u16::MAX as u64;

/// Each cervical VNS block's length as the hub measures it at upload (`np_cmd_limits_admit`), from the times the descriptor
/// carries: the command's own duration, or, when that is 0, the rest of the session (`np_cmd_authored_ms`), in whole seconds
/// rounded up (`np_cvns_block_s`). A block the cervical library cannot represent is refused here, before signing, never
/// lengthened or cut to fit (`OI-NPPS-CLAMP-01` (h), `REQ-NPPS-61`).
fn cvns_block_lengths(cmds: &[Cmd], times: &[(u32, u32)], session_ms: u32) -> R<()> {
    let (up, down) = (hw::CERVICAL_VNS_RAMP_UP_SECONDS, hw::CERVICAL_VNS_RAMP_DOWN_SECONDS);
    let ramps_s = cervical_vns_ramps_s(up, down);
    for (c, &(start, duration)) in cmds.iter().zip(times) {
        if c.mod_type != MOD_CVNS || c.params.is_empty() {
            continue;
        }
        let authored_ms = if duration != 0 { duration } else { session_ms.saturating_sub(start) };
        let block_s = u64::from(authored_ms).div_ceil(1000);
        let n = c.block + 1;
        if block_s as f64 <= ramps_s {
            return Err(format!(
                "Block {n} (cervical_vns) runs {block_s} s, and the cervical VNS library ramps up for {} s and down for {} s in every block, so a block must be longer than {} s to reach the authored level. The protocol is refused, not lengthened to fit; the helmet would refuse it at upload (cervical_block_too_short).",
                num_string(up),
                num_string(down),
                num_string(ramps_s)
            ));
        }
        if block_s > CVNS_BLOCK_MAX_S {
            return Err(format!(
                "Block {n} (cervical_vns) runs {block_s} s, longer than the {CVNS_BLOCK_MAX_S} s the cervical VNS library's 16-bit length field carries. The protocol is refused, not cut to fit; the helmet would refuse it at upload (cervical_block_too_long)."
            ));
        }
    }
    Ok(())
}

/// Compile a composite (`OI-NPPS-COMP-01`): its layers are laid on one timeline by `composite::plan`, and the descriptor
/// is built from that plan exactly as it is for a protocol (zone gate, PBM tile rule, command limit, signature slot).
/// `members` maps a protocol name to its definition. Two blocks of one modality type that overlap in time and come from
/// different layers are refused, except transcranial PBM on sockets that share none; nothing is summed, taken as a
/// maximum or reduced to fit (`CLAUDE.md` §3).
pub fn compile_composite(composite: &Value, members: &serde_json::Map<String, Value>, opts: &CompileOptions) -> R<Compiled> {
    profile(opts)?;
    // REQ-NPPS-71: a composite may not end a block of any modality before its own end, or remove it, by its layer's length
    // or by a later layer under override (the principal: for TMS on 2026-12-13, OI-NPPS-TMS-02; for every modality on
    // 2026-12-14, OI-NPPS-COMP-02). Which of the two values is meant cannot be known, so the composite is refused with both
    // named, never cut. It is measured before the plan is built, so a composite whose every block would be removed is
    // refused naming them too. A TMS block that is not cut runs its own protocol's windows, so its pulses are measured
    // there, as the validator measures them (REQ-NPPS-70), and refused here too, because this is the last place before the
    // descriptor is signed.
    for t in crate::composite::layer_blocks(composite, members)? {
        let layer = format!("Layer {} (\"{}\")", t.layer, t.layer_name);
        let refused = "A composite may not end a block early, and which of the two is meant cannot be known, so the composite is refused rather than either one chosen; make the two agree.";
        match &t.cut {
            Some(crate::composite::Cut::Layer { layer_s, block_s }) => {
                return Err(format!(
                    "{layer} runs for {} s, but block {} ({}) of its protocol runs to {} s. {refused}",
                    num_string(*layer_s),
                    t.index + 1,
                    t.ty,
                    num_string(*block_s)
                ))
            }
            Some(crate::composite::Cut::Override { by, by_name, at_s, block_s }) => {
                return Err(format!(
                    "Layer {by} (\"{by_name}\") takes over {} at {} s, but block {} ({}) of layer {} (\"{}\") runs to {} s. {refused}",
                    t.ty,
                    num_string(*at_s),
                    t.index + 1,
                    t.ty,
                    t.layer,
                    t.layer_name,
                    num_string(*block_s)
                ))
            }
            None => {}
        }
        if t.ty != "tms" {
            continue;
        }
        let member = members.get(&t.layer_name).ok_or_else(|| format!("{layer} names a protocol that is not in the library."))?;
        if let Some(o) = rtms_overfull(member, &member["modalities"][t.index]) {
            return Err(format!("{layer}: {}", o.refusal(t.index + 1)));
        }
    }
    let def = crate::composite::plan(composite, members)?;
    let session_ms = js_round(f(&def["timingMode"], "seconds") * 1000.0);
    let mods = def["modalities"].as_array().cloned().unwrap_or_default();
    let mut cmds: Vec<Cmd> = Vec::new();
    let mut is_t2 = false;
    let mut spans: Vec<(usize, &str, f64, f64, Option<Vec<u32>>)> = Vec::new();
    for (block, m) in mods.iter().enumerate() {
        let ty = s(m, "type");
        if matches!(ty, "qeeg_21ch" | "tms" | "pbm_deep_1170nm" | "clinical_tacs" | "hd_tdcs" | "cervical_vns") {
            is_t2 = true;
        }
        let generated = build_commands(ty, &m["params"], &m["interval"], session_ms, None, opts)?;
        let sockets = generated.iter().find(|c| !c.params.is_empty()).and_then(|c| match &c.target {
            Target::Sockets(v) => Some(v.clone()),
            Target::Slot(_) => None,
        });
        spans.push((
            m["layer"].as_u64().unwrap_or(0) as usize,
            ty,
            f(&m["interval"], "startOffsetSeconds"),
            f(&m["interval"], "endOffsetSeconds"),
            sockets,
        ));
        for mut c in generated {
            c.block = block;
            cmds.push(c);
            if cmds.len() > CMD_MAX {
                return Err(format!(
                    "Composite exceeds maximum command count ({CMD_MAX}). Shorten the layers or reduce interval repeats."
                ));
            }
        }
    }
    for i in 0..spans.len() {
        for j in (i + 1)..spans.len() {
            let (a, b) = (&spans[i], &spans[j]);
            if a.0 == b.0 || a.1 != b.1 || !(a.2 < b.3 && b.2 < a.3) {
                continue;
            }
            let disjoint_pbm = a.1 == "pbm_transcranial"
                && matches!((&a.4, &b.4), (Some(x), Some(y)) if !x.iter().any(|k| y.contains(k)));
            if !disjoint_pbm {
                return Err(format!(
                    "Layers {} and {} both drive {} from {}s to {}s. Two layers may overlap only on transcranial PBM sockets they do not share; the composite is refused rather than summed or reduced.",
                    a.0 + 1, b.0 + 1, a.1, num_string(a.2.max(b.2)), num_string(a.3.min(b.3))
                ));
            }
        }
    }
    zone_gate(&def, opts)?;
    merge_overlapping_pbm(&mut cmds, session_ms)?;
    if cmds.is_empty() {
        return Err("Composite produces no commands — no enabled modalities".into());
    }
    cmds.sort_by(|a, b| a.start_ms.partial_cmp(&b.start_ms).unwrap_or(std::cmp::Ordering::Equal));
    finish(cmds, session_ms, is_t2, opts)
}

// ── parallel PBM blocks on one tile ──────────────────────────────────────────

fn cur_offsets(mod_type: u8) -> &'static [usize] {
    match mod_type {
        MOD_PBM_BASE => &[5, 6],
        MOD_PBM_SMART => &[5, 6, 7],
        _ => &[3, 4],
    }
}

/// Where a tile block's frequency (a byte range: four bytes of millihertz on the transcranial tile, one byte on the
/// intranasal probe) and its duty byte sit in `params`.
fn timing_offsets(mod_type: u8) -> (std::ops::Range<usize>, usize) {
    if mod_type == MOD_INTRANASAL { (1..2, 2) } else { (0..4, 4) }
}

fn is_pbm_on(c: &Cmd) -> bool {
    matches!(c.mod_type, MOD_PBM_BASE | MOD_PBM_SMART | MOD_INTRANASAL) && !c.params.is_empty()
}

fn sockets_of(c: &Cmd) -> Vec<u32> {
    match &c.target {
        Target::Sockets(s) => s.clone(),
        Target::Slot(slot) => vec![10_000 + slot],
    }
}

fn merge_overlapping_pbm(cmds: &mut Vec<Cmd>, session_ms: f64) -> R<()> {
    let end_of = |c: &Cmd| -> f64 {
        if c.duration_ms > 0.0 {
            c.start_ms + c.duration_ms
        } else if session_ms > 0.0 {
            session_ms
        } else {
            f64::INFINITY
        }
    };
    let mut drop = vec![false; cmds.len()];
    for i in 0..cmds.len() {
        if !is_pbm_on(&cmds[i]) || drop[i] {
            continue;
        }
        for j in (i + 1)..cmds.len() {
            if !is_pbm_on(&cmds[j]) || drop[j] || cmds[i].block == cmds[j].block {
                continue;
            }
            let sa_vec = sockets_of(&cmds[i]);
            let sa: std::collections::HashSet<u32> = sa_vec.iter().copied().collect();
            let sb = sockets_of(&cmds[j]);
            let shared: Vec<u32> = sb.iter().copied().filter(|x| sa.contains(x)).collect();
            let overlap = cmds[i].start_ms < end_of(&cmds[j]) && cmds[j].start_ms < end_of(&cmds[i]);
            if shared.is_empty() || !overlap {
                continue;
            }
            let (a, bb) = (&cmds[i], &cmds[j]);
            let same_sockets = shared.len() == sa.len() && sb.len() == sa.len();
            let same_window = a.start_ms == bb.start_ms && a.duration_ms == bb.duration_ms;
            let (fo, dofs) = timing_offsets(a.mod_type);
            let same_timing = a.mod_type == bb.mod_type
                && a.params.get(fo.clone()) == bb.params.get(fo)
                && a.params.get(dofs) == bb.params.get(dofs);
            let curs = cur_offsets(a.mod_type);
            let disjoint = a.mod_type == bb.mod_type
                && curs.iter().all(|&k| a.params.get(k) == Some(&0) || bb.params.get(k) == Some(&0));
            if !(same_sockets && same_window && same_timing && disjoint) {
                let plural = if shared.len() == 1 { "" } else { "s" };
                let list = shared.iter().take(6).map(u32::to_string).collect::<Vec<_>>().join(", ");
                let more = if shared.len() > 6 { ", …" } else { "" };
                return Err(format!(
                    "Two PBM blocks overlap on socket{plural} {list}{more} from {}s. A tile takes one frequency, one duty and one schedule for all its channels, so blocks sharing a tile must match in timing, frequency and duty and drive different wavelengths. The protocol is refused rather than reshaped.",
                    num_string(a.start_ms.max(bb.start_ms) / 1000.0)
                ));
            }
            let mut merged = a.params.clone();
            for &k in curs {
                merged[k] = if a.params[k] != 0 { a.params[k] } else { bb.params[k] };
            }
            if a.mod_type == MOD_PBM_SMART {
                merged[8] = a.params[8] | bb.params[8];
            }
            let (bblock, bmod, bend) = (bb.block, bb.mod_type, end_of(bb));
            cmds[i].params = merged;
            drop[j] = true;
            if let Some(k) = cmds.iter().position(|c| {
                c.block == bblock && c.params.is_empty() && c.mod_type == bmod && c.start_ms == bend
            }) {
                drop[k] = true;
            }
        }
    }
    let mut k = cmds.len();
    while k > 0 {
        k -= 1;
        if drop[k] {
            cmds.remove(k);
        }
    }
    Ok(())
}

// ── command generation ───────────────────────────────────────────────────────

fn build_commands(ty: &str, p: &Value, interval: &Value, session_ms: f64, default_repeats: Option<f64>, opts: &CompileOptions) -> R<Vec<Cmd>> {
    // A composite layer's block states where it ends (`endOffsetSeconds`, `composite::plan`). The block is generated as if
    // the session ended there, then anything still running at that moment is cut short and stopped.
    let Some(end_s) = interval["endOffsetSeconds"].as_f64() else {
        return build_commands_to(ty, p, interval, session_ms, default_repeats, opts);
    };
    let end_ms = js_round(end_s * 1000.0);
    let mut out = build_commands_to(ty, p, interval, end_ms, default_repeats, opts)?;
    let mut tail_stops = Vec::new();
    for c in out.iter_mut().filter(|c| !c.params.is_empty()) {
        if c.duration_ms == 0.0 || c.start_ms + c.duration_ms > end_ms {
            c.duration_ms = end_ms - c.start_ms;
            if end_ms < session_ms {
                tail_stops.push(Cmd { block: 0, mod_type: c.mod_type, target: c.target.clone(), start_ms: end_ms, duration_ms: 0.0, params: vec![] });
            }
        }
    }
    out.extend(tail_stops);
    Ok(out)
}

fn build_commands_to(ty: &str, p: &Value, interval: &Value, session_ms: f64, default_repeats: Option<f64>, opts: &CompileOptions) -> R<Vec<Cmd>> {
    let enc = encode(ty, p, opts)?;
    let windows = block_windows(interval, session_ms, default_repeats)?;
    let mk = |start: f64, dur: f64, params: Vec<u8>| Cmd {
        block: 0,
        mod_type: enc.mod_type,
        target: enc.target.clone(),
        start_ms: start,
        duration_ms: dur,
        params,
    };
    let mut out = Vec::new();
    for (start, dur) in windows {
        out.push(mk(start, dur, enc.params.clone()));
        if dur == 0.0 {
            continue; // no interval: the block runs until the session ends, and has no stop of its own
        }
        let stop = start + dur;
        if session_ms == 0.0 || stop < session_ms {
            out.push(mk(stop, 0.0, vec![]));
        }
    }
    Ok(out)
}

/// One block's drive windows on the session clock, `(start, duration)` in ms, before any composite cut: one per on-interval,
/// or a single window of duration 0 (run until the session ends) for a block with no interval. `session_ms` 0 is an
/// interval-count session, which has no end of its own. The compiler builds its commands from these, and `session_run_ms`
/// measures a session from them, so the validator and the compiler cannot disagree on how long a session runs.
fn block_windows(interval: &Value, session_ms: f64, default_repeats: Option<f64>) -> R<Vec<(f64, f64)>> {
    let offset_ms = js_round(interval["startOffsetSeconds"].as_f64().unwrap_or(0.0) * 1000.0);
    if session_ms > 0.0 && offset_ms >= session_ms {
        return Err(format!(
            "A block starts at {}s, at or after the session's end ({}s). It would never run; remove it or lengthen the session.",
            num_string(offset_ms / 1000.0),
            num_string(session_ms / 1000.0)
        ));
    }
    let on_s = f(interval, "intervalOnSeconds");
    if on_s == 0.0 {
        return Ok(vec![(offset_ms, 0.0)]);
    }
    let on_ms = on_s * 1000.0;
    let off_ms = f(interval, "intervalOffSeconds") * 1000.0;
    let period = on_ms + off_ms;
    let max_repeats = match interval["repeatCount"].as_f64() {
        Some(r) => r,
        None if default_repeats.is_some() => default_repeats.unwrap_or(1.0),
        None if session_ms > 0.0 => (session_ms / period).ceil(),
        None => 1.0,
    };
    let mut out = Vec::new();
    let mut i = 0.0;
    while i < max_repeats {
        let start = offset_ms + i * period;
        if session_ms > 0.0 && start >= session_ms {
            break;
        }
        out.push((start, on_ms));
        if out.len() > CMD_MAX {
            // Each window is at least one command and the caller refuses past CMD_MAX; stop expanding so an unbounded
            // repeat cannot run away.
            break;
        }
        i += 1.0;
    }
    Ok(out)
}

/// How long a protocol's session runs, in ms, as the descriptor will carry it: a duration protocol's stated length, or, for
/// an `interval_count` protocol, the end of its last command (as `compile_protocol` computes it). `None` when the compiler
/// would sign no finite length: a duration of zero or less, a count that is not a whole number of 1 or more, a block start
/// it refuses, or an enabled block that never stops; it refuses each of those with its own message. A composite is not
/// measured here: its layers are checked one by one.
pub fn session_run_ms(proto: &Value) -> Option<f64> {
    let timing = &proto["timingMode"];
    if timing["type"] == "duration" {
        let ms = f(timing, "seconds") * 1000.0;
        return (ms > 0.0).then_some(ms);
    }
    let n = f(timing, "count");
    if !(n >= 1.0) || n.fract() != 0.0 {
        return None;
    }
    let mut end = 0.0_f64;
    for m in proto["modalities"].as_array()?.iter().filter(|m| m["enabled"] != false) {
        for (start, dur) in block_windows(&m["interval"], 0.0, Some(n)).ok()? {
            if dur == 0.0 {
                return None;
            }
            end = end.max(start + dur);
        }
    }
    (end > 0.0).then_some(end)
}

/// How long one block of a protocol drives, in ms: its drive windows (`block_windows`, from which the compiler builds its
/// commands), each cut at the session's end, where a window with no interval of its own runs from its start to that end.
/// The session's end is `session_run_ms`'s, so the validator and the compiler measure a block alike. `None` when the session
/// has no finite length or the compiler refuses the block's start; each is refused with its own message. A composite is
/// not measured here: its layers are checked one by one.
pub fn block_run_ms(proto: &Value, interval: &Value) -> Option<f64> {
    let session_ms = session_run_ms(proto)?;
    let timing = &proto["timingMode"];
    // As `compile_protocol` places them: a duration session bounds the windows by its length, and an interval-count
    // session repeats each block's cycle `count` times.
    let (bound_ms, default_repeats) = if timing["type"] == "duration" { (session_ms, None) } else { (0.0, Some(f(timing, "count"))) };
    let windows = block_windows(interval, bound_ms, default_repeats).ok()?;
    Some(
        windows
            .iter()
            .map(|&(start, dur)| {
                let left = (session_ms - start).max(0.0);
                if dur == 0.0 { left } else { dur.min(left) }
            })
            .sum(),
    )
}

/// Where one block of a protocol stops, in ms from the protocol's start: the end of its last drive window
/// (`block_windows`), cut at the session's end in a duration protocol, where a window with no interval of its own runs to
/// that end. An interval-count protocol has no end of its own to cut at, so the block's windows give it, and the block is
/// measured alone: another block that never stops does not hide this one's end. `None` when the block has no end of its
/// own (a window with no interval in an interval-count protocol), the session has no finite length, or the compiler
/// refuses the block's start. A composite may not end a block before this (`REQ-NPPS-71`, `composite::layer_blocks`).
pub fn block_end_ms(proto: &Value, interval: &Value) -> Option<f64> {
    let timing = &proto["timingMode"];
    if timing["type"] == "duration" {
        let session_ms = session_run_ms(proto)?;
        let windows = block_windows(interval, session_ms, None).ok()?;
        return windows.iter().map(|&(start, dur)| if dur == 0.0 { session_ms } else { (start + dur).min(session_ms) }).reduce(f64::max);
    }
    let n = f(timing, "count");
    if !(n >= 1.0) || n.fract() != 0.0 {
        return None;
    }
    let windows = block_windows(interval, 0.0, Some(n)).ok()?;
    if windows.iter().any(|&(_, dur)| dur == 0.0) {
        return None;
    }
    windows.iter().map(|&(start, dur)| start + dur).reduce(f64::max)
}

/// An `rTMS` block whose pulses do not fit the time it runs (`REQ-NPPS-70`), with what a refusal names.
pub struct RtmsOverfull {
    /// The block's `pulseCount`.
    pub pulses: f64,
    /// Its frequency as the descriptor carries it, in whole mHz (`encode_tms`).
    pub mhz: f64,
    /// How long the pulses take at that frequency, in ms.
    pub need_ms: f64,
    /// How long the block runs, in ms (`block_run_ms`).
    pub run_ms: f64,
    /// The most pulses that fit.
    pub fit: f64,
}

impl RtmsOverfull {
    /// The two times in whole seconds, the time needed rounded up and the time available down, so the two never read the
    /// same in a refusal.
    pub fn shown_seconds(&self) -> (f64, f64) {
        ((self.need_ms / 1000.0 - 1e-9).ceil(), (self.run_ms / 1000.0 + 1e-9).floor())
    }

    /// The compiler's refusal of the block, block `number` (from 1) of its protocol.
    pub fn refusal(&self, number: usize) -> String {
        let (need, run) = self.shown_seconds();
        format!(
            "Block {number} (tms): {} pulses at {} Hz take {} s, but the block runs for {} s: at most {} fit. The protocol is refused, not cut short; lengthen the session or lower the pulse count.",
            num_string(self.pulses),
            num_string(self.mhz / 1000.0),
            num_string(need),
            num_string(run),
            num_string(self.fit)
        )
    }
}

/// Whether one block of a protocol is an `rTMS` block whose pulses do not fit the time it runs (`REQ-NPPS-70`). At f Hz one
/// pulse takes one period, 1/f s, so N pulses take N/f s however they are grouped into trains, and a block that runs for less
/// cannot deliver what it states: it is refused, never cut short. The protocol is the one the compiler writes, the field
/// table's default (rTMS) when the block states none, and the time is `block_run_ms`'s, so the validator, which reports it,
/// and the compiler, which refuses it, measure a block alike. Exactly at the bound is inside it; the 1 ns is floating-point
/// noise, not a margin. Theta burst is not checked: how many pulses a burst holds and how bursts are spaced is in no field
/// (OI-HLIM-18). `None` too for a frequency, count or timing the compiler refuses with its own message.
pub fn rtms_overfull(proto: &Value, block: &Value) -> Option<RtmsOverfull> {
    let p = &block["params"];
    if block["type"] != "tms" || choice(p, "tms", "tmsProtocol") != "rTMS" {
        return None;
    }
    let (mhz, pulses) = (js_round(f(p, "frequencyHz") * 1000.0), f(p, "pulseCount"));
    let run_ms = block_run_ms(proto, &block["interval"])?;
    if !(mhz > 0.0) || !pulses.is_finite() {
        return None;
    }
    let need_ms = pulses * 1_000_000.0 / mhz;
    (need_ms > run_ms + 1e-6).then(|| RtmsOverfull { pulses, mhz, need_ms, run_ms, fit: (mhz * run_ms / 1_000_000.0 + 1e-9).floor() })
}

// ── parameter encoding ───────────────────────────────────────────────────────

fn slot(mod_type: u8, slot: u32, params: Vec<u8>) -> Encoded {
    Encoded { mod_type, target: Target::Slot(slot), params }
}

fn encode(ty: &str, p: &Value, opts: &CompileOptions) -> R<Encoded> {
    // A protocol reaches the compiler as JSON as well as through the parser (the apps build it from their models), so the
    // enumerated fields are checked here too, against the same list (REQ-NPPS-49 (b)).
    if let Some(msg) = crate::table::table().enum_refusal_in(ty, p) {
        return Err(msg);
    }
    match ty {
        "pbm_transcranial" => encode_pbm_transcranial(p, opts),
        "pbm_intranasal" => encode_pbm_intranasal(p, opts),
        "eeg_neurofeedback" => encode_eeg(p),
        "bes_tacs" => encode_bes(p, opts),
        "tdcs" => encode_tdcs(p, opts),
        "vns_hrv" => encode_vns(p),
        "audio_entrainment" => encode_audio(p, opts),
        "visual_stimulation" => encode_visual(p),
        "qeeg_21ch" => encode_qeeg(p),
        "tms" => encode_tms(p),
        "pbm_deep_1170nm" => encode_deep(p),
        "clinical_tacs" => encode_clinical_tacs(p, profile(opts)?),
        "hd_tdcs" => encode_hd_tdcs(p),
        "cervical_vns" => encode_cvns(p),
        "vibrotactile_40hz" => encode_vibro(p),
        other => Err(format!("Unknown modality type in hub compiler: {other}")),
    }
}

fn resolve_pbm_sockets(p: &Value, opts: &CompileOptions) -> R<Vec<u32>> {
    match s(p, "zones") {
        "named" => {
            let empty = Vec::new();
            let refs: Vec<&str> =
                p["zoneRefs"].as_array().unwrap_or(&empty).iter().filter_map(Value::as_str).collect();
            if refs.is_empty() {
                return Err("PBM transcranial: zones is 'named' but no zoneRefs were given.".into());
            }
            let Some(zones) = opts.zones else {
                return Err(format!(
                    "PBM transcranial targets named zones ({}) but no zone namespace was passed to compileProtocol — pass NPNamespace.zones as opts.zones.",
                    refs.join(", ")
                ));
            };
            let mut sockets = Vec::new();
            for r in refs {
                let Some(z) = zones.get(r) else {
                    return Err(format!("PBM transcranial references zone \"{r}\", which is not in the zone namespace."));
                };
                sockets.extend(z);
            }
            Ok(sockets)
        }
        "clinician_selected" => match opts.clinician_sockets {
            Some(c) if !c.is_empty() => Ok(c.to_vec()),
            _ => Err("PBM transcranial target is 'clinician_selected': the operator must choose the sockets before this protocol can run. Pass them as opts.clinicianSockets.".into()),
        },
        other => Err(format!("PBM transcranial has an unhandled zone target: {other}")),
    }
}

fn encode_pbm_transcranial(p: &Value, opts: &CompileOptions) -> R<Encoded> {
    let target = Target::Sockets(resolve_pbm_sockets(p, opts)?);
    let hz = f(p, "frequencyHz");
    // The tile takes the frequency itself, in millihertz, 32 bits (OI-PBMTILE-01, the principal, 2026-11-21): no code table,
    // so no whole-hertz rule. 0 is continuous wave; a value the field cannot carry, or below one millihertz, is refused.
    let mhz = (carried(p, "frequencyHz", "PBM", 1000.0, u32::MAX as f64, "Hz")? as u32).to_le_bytes();
    let duty = duty_reg(hz, f(p, "dutyCyclePercent"), "PBM")?;
    let default_rules = WavelengthRules::default_rules();
    let rules = opts.wavelength_rules.unwrap_or(&default_rules);
    let ch = resolve_one_channel(s(p, "wavelength"), rules, &Channel::ALL, "PBM")?;
    let full = pbm_full_scale(profile(opts)?, ch);
    let cur = irradiance_to_register(f(p, "irradianceMWcm2"), full, ch.name())?;
    Ok(match ch {
        Channel::Led660 => Encoded { mod_type: MOD_PBM_BASE, target, params: [&mhz[..], &[duty, cur, 0]].concat() },
        Channel::Led808 => Encoded { mod_type: MOD_PBM_BASE, target, params: [&mhz[..], &[duty, 0, cur]].concat() },
        Channel::Led1064 => Encoded { mod_type: MOD_PBM_SMART, target, params: [&mhz[..], &[duty, 0, 0, cur, PBM_CH_1064]].concat() },
    })
}

fn encode_pbm_intranasal(p: &Value, opts: &CompileOptions) -> R<Encoded> {
    let default_rules = WavelengthRules::default_rules();
    let rules = opts.wavelength_rules.unwrap_or(&default_rules);
    let ch = resolve_one_channel(s(p, "wavelength"), rules, &[Channel::Led660, Channel::Led808], "Intranasal PBM")?;
    let cur = irradiance_to_register(f(p, "irradianceMWcm2"), profile(opts)?.INTRANASAL_FULL_SCALE_MW_CM2, "the intranasal probe")?;
    let hz = f(p, "frequencyHz");
    let fc = freq_code(hz, "Intranasal PBM")?;
    let duty = duty_reg(hz, f(p, "dutyCyclePercent"), "Intranasal PBM")?;
    Ok(slot(
        MOD_INTRANASAL,
        SLOT_INTRANASAL,
        vec![INS_SIDE_BILATERAL, fc, duty, if ch == Channel::Led660 { cur } else { 0 }, if ch == Channel::Led808 { cur } else { 0 }],
    ))
}

/// The 8-channel headset's electrodes in channel-mask bit order (`np_mod_eeg_params_t.channel_mask`, `np_hub_types.h`).
const EEG_LABELS: [&str; 8] = ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4"];

/// The channel-mask bits of the headset electrodes whose 10-20 region letters are one of `regions`. The groups follow the
/// 10-20 system's region letters (Fp frontopolar, F frontal, C central, P parietal: Jasper 1958; ACNS Guideline 2, 2016),
/// so a group reads the electrodes its name says and no others (`REQ-NPPS-50`). The letters are matched whole: `F` is not
/// `Fp`, so the frontal group names both.
fn eeg_region_mask(regions: &[&str]) -> u32 {
    EEG_LABELS.iter().enumerate().fold(0, |m, (i, label)| {
        let letters = label.trim_end_matches(|c: char| c.is_ascii_digit());
        if regions.contains(&letters) { m | 1 << i } else { m }
    })
}

fn encode_eeg(p: &Value) -> R<Encoded> {
    let channels = choice(p, "eeg_neurofeedback", "channels");
    let mut mask: u32 = match channels {
        "all" | "custom" => 0xFF,
        // Fp1 Fp2 F3 F4. Until 2026-12-09 this was Fp1 Fp2 only, and `central` was F3 F4 C3 C4: three
        // definitions (this compiler, the reference and the first app model) disagreed and none had a source.
        "front" => eeg_region_mask(&["Fp", "F"]),
        // C3 C4.
        "central" => eeg_region_mask(&["C"]),
        other => return Err(format!("EEG neurofeedback: channels '{other}' has no electrode group. The protocol is refused, not given all eight.")),
    };
    if channels == "custom" {
        let labels = EEG_LABELS;
        // `custom` reads the electrodes custom_channels names and no others. With none named it used to read all eight.
        let list = match p["customChannels"].as_array() {
            Some(list) if !list.is_empty() => list,
            _ => {
                return Err(format!(
                    "EEG neurofeedback: channels 'custom' names no electrodes: give custom_channels from {}. The protocol is refused, not given all eight.",
                    labels.join(", ")
                ))
            }
        };
        let mut m = 0u32;
        // A label the 8-channel headset does not have is refused; it used to be dropped from the mask without a word.
        for ch in list {
            match labels.iter().position(|l| Some(*l) == ch.as_str()) {
                Some(i) => m |= 1 << i,
                None => {
                    return Err(format!(
                        "EEG neurofeedback: custom channel {ch} is not one of the headset's electrodes ({}). The protocol is refused, not run without it.",
                        labels.join(", ")
                    ))
                }
            }
        }
        mask = m;
    }
    let adaptive = if b(p, "closedLoopEnabled") { EEG_ADAPT_PBM_FREQ | EEG_ADAPT_AUDIO_FREQ } else { EEG_ADAPT_NONE };
    // The reference changes the signal fed back, so it is the author's (absent is linked ear); a name the hub has no value
    // for is refused, never given one.
    let reference = match p.get("reference").and_then(Value::as_str) {
        None | Some("linked_ear") => EEG_REF_LINKED_EAR,
        Some("csd") => EEG_REF_CSD,
        Some(other) => {
            return Err(format!(
                "EEG neurofeedback: reference '{other}' is not linked_ear or csd. The protocol is refused, not given a reference."
            ))
        }
    };
    // Gain 6 is the ADS1299's own PGA code for 24x (a vendor register value, which keeps its number).
    Ok(slot(MOD_EEG, SLOT_EEG, vec![mask as u8, 6, EEG_NOTCH_MAINS, reference, adaptive]))
}

fn encode_bes(p: &Value, opts: &CompileOptions) -> R<Encoded> {
    let freq_mhz = scaled(p, "frequencyHz", "BES/tACS", 1000.0, 65535.0, "Hz")?;
    let amp_ua = scaled(p, "intensityMilliamps", "BES/tACS", 1000.0, 1000.0, "mA")?;
    let wf = match choice(p, "bes_tacs", "waveform") {
        "sinusoidal" => BES_WAVE_SINE,
        "square" => BES_WAVE_BIPHASIC_SQUARE,
        // The language has a triangular waveform and the BES driver does not: it used to be written as a sine.
        other => {
            return Err(format!(
                "BES/tACS: waveform '{other}' cannot be delivered: the hub's BES driver has a sine and a biphasic square only. The protocol is refused, not run as a sine."
            ))
        }
    };
    // The sites are the target helmet's TES_SITES codes. A profile without F3 or F4 cannot deliver the one montage BES
    // has, so the protocol is refused there rather than given other sites.
    let hw_profile = profile(opts)?;
    let site = |label: &str| {
        crate::tes_sites::site_code(hw_profile, label).ok_or_else(|| {
            format!(
                "BES/tACS: hardware version {} has no tES site {label}, and a bes_tacs block is delivered between {} and {} (the language gives it no site field). The protocol is refused.",
                opts.hardware_version, BES_SITES.0, BES_SITES.1
            )
        })
    };
    let mut buf = vec![0u8; 8];
    buf[0] = site(BES_SITES.0)?;
    buf[1] = site(BES_SITES.1)?;
    put16(&mut buf, 2, freq_mhz, "BES/tACS frequencyHz")?;
    put16(&mut buf, 4, amp_ua, "BES/tACS intensityMilliamps")?;
    buf[6] = wf;
    Ok(slot(MOD_BES_TACS, SLOT_BES_TACS, buf))
}

fn encode_tdcs(p: &Value, opts: &CompileOptions) -> R<Encoded> {
    let cur_ua = scaled(p, "intensityMilliamps", "tDCS", 1000.0, 2000.0, "mA")?;
    // The pad area is the denominator of the safety MCU's charge-density ceiling. It is a property of the pads the helmet
    // ships with, so it comes from the target helmet's hardware profile and never from the protocol. A definition that
    // still carries an area is refused rather than ignored: it was written to say something about the hardware, and
    // the descriptor would say something else.
    if !p["electrodeAreaCm2"].is_null() {
        return Err("tDCS: electrodeAreaCm2 is not a protocol field. The pad area is a hardware design constant, taken from the hardware profile of the helmet the protocol is compiled for (TES_PAD_AREA_CM2). Remove it from the protocol.".into());
    }
    let area_cm2 = profile(opts)?.TES_PAD_AREA_CM2;
    let area = (area_cm2 * 1000.0).floor();
    // Under 0.001 cm² the field would be 0, "not declared", which the safety MCU never grants; over 65.535 cm² it does not fit.
    if area < 1.0 || area > 65535.0 {
        return Err(format!(
            "tDCS: the hardware profile's pad area {} cm² is outside what the descriptor can declare (0.001 to 65.535 cm²). The protocol is refused.",
            num_string(area_cm2)
        ));
    }
    // The ramp travels as authored. One under the 30 s minimum (CLAUDE.md §3) used to be raised to 30 s, and a missing
    // one became 30 s; the hub refuses a short ramp (REQ-FWHUB-78 (b)) and so does this, because a longer ramp is also a
    // stimulus nobody authored.
    let ramp_s = required(p, "rampSeconds", "tDCS")?;
    if ramp_s < hw::TDCS_RAMP_SECONDS {
        return Err(format!(
            "tDCS: rampSeconds {} s is below the minimum of {} s. The protocol is refused, not lengthened to fit.",
            num_string(ramp_s),
            num_string(hw::TDCS_RAMP_SECONDS)
        ));
    }
    let ramp = carried(p, "rampSeconds", "tDCS", 1.0, 65535.0, "s")?;
    // The montage is the author's: each label a site of the target helmet's profile, the first of a pair the anode
    // (REQ-NPPS-65 to REQ-NPPS-68). A label that is not a site, a pair at one site, or more pairs than the helmet drives
    // is refused by name. The three-pair code this replaces wrote every pair but P3-P4 and Fz-Pz as F3-F4, anode first,
    // whatever the author had written.
    let hw_profile = profile(opts)?;
    let (pairs, problems) = crate::tes_sites::check_pairs(hw_profile, &p["electrodePairs"]);
    if let Some(first) = problems.first() {
        return Err(crate::tes_sites::describe(first, hw_profile, opts.hardware_version));
    }
    // A tDCS command carries one anode and one cathode. check_pairs has refused more than the profile drives; a profile
    // that drove more would need a descriptor that can carry them, which this one cannot (OI-NPPS-TES-01).
    let [pair] = pairs[..] else {
        return Err(format!(
            "tDCS: the descriptor's tDCS command carries one anode-cathode pair and the protocol names {}. The protocol is refused.",
            pairs.len()
        ));
    };
    let mut buf = vec![0u8; 8];
    buf[0] = pair.anode;
    buf[1] = pair.cathode;
    put16(&mut buf, 2, cur_ua, "tDCS intensityMilliamps")?;
    put16(&mut buf, 4, ramp, "tDCS rampSeconds")?;
    put16(&mut buf, 6, area, "tDCS pad area")?;
    Ok(slot(MOD_TDCS, SLOT_TDCS, buf))
}

fn encode_vns(p: &Value) -> R<Encoded> {
    // The upper bound is the wire field's width (32-bit mHz), not a safety limit: the 25 Hz ceiling was an equivalence
    // bound and is removed (OI-VNSCLIP-08, the principal, 2026-10-29). The 1 Hz floor is the validator's.
    let freq_mhz = scaled(p, "frequencyHz", "VNS", 1000.0, u32::MAX as f64, "Hz")?;
    // 40 mA = hw::VNS_MAX_MILLIAMPS, derived from the per-phase charge limit (see its note in constants.json).
    let amp_ua = scaled(p, "intensityMilliamps", "VNS", 1000.0, hw::VNS_MAX_MILLIAMPS * 1000.0, "mA")?;
    // What the descriptor cannot yet deliver is refused, never run as something else: a movement-triggered burst run
    // continuously, or a threshold-relative amplitude run as an absolute one, would be a different and stronger stimulus
    // than the one authored (OI-NPPS-VNS-01).
    let trigger = p["trigger"].as_str().unwrap_or("continuous");
    if trigger != "continuous" {
        return Err(format!(
            "VNS: trigger '{trigger}' is not delivered yet: the hub has no movement-trigger input, so the protocol is refused, not run continuously. (OI-NPPS-VNS-01)"
        ));
    }
    if p["burstSeconds"].as_f64().is_some() {
        return Err("VNS: burst_seconds needs trigger: movement_cue; a continuous block has no bursts. The protocol is refused, not reshaped.".into());
    }
    let side = match p["side"].as_str().unwrap_or("left") {
        "left" => VNS_SIDE_LEFT,
        "right" => VNS_SIDE_RIGHT,
        "bilateral" => VNS_SIDE_BILATERAL,
        other => return Err(format!("VNS: side '{other}' is not left, right or bilateral.")),
    };
    // 0 on the wire is the firmware's default (250 µs); an authored width travels as written, inside the studied range.
    let pulse_width_us = match p.get("pulseWidthUs").filter(|v| !v.is_null()) {
        None => 0.0,
        Some(v) => {
            let w = v.as_f64().filter(|w| w.is_finite()).ok_or("VNS: pulseWidthUs must be a number.")?;
            if w < hw::VNS_MIN_PULSE_WIDTH_US || w > hw::VNS_MAX_PULSE_WIDTH_US {
                return Err(format!(
                    "VNS: pulseWidthUs {} µs is outside the authored range {}–{} µs. The protocol is refused, not reduced to fit.",
                    num_string(w),
                    num_string(hw::VNS_MIN_PULSE_WIDTH_US),
                    num_string(hw::VNS_MAX_PULSE_WIDTH_US)
                ));
            }
            js_round(w)
        }
    };
    // A biphasic pulse of width w at f Hz needs 2·w ≤ 1/f. This is geometry, not a limit anyone chose: a waveform that
    // cannot fit in its own period is not a different stimulus, it is not a stimulus. The width on the wire is 0 for the
    // firmware default, 250 µs.
    let effective_pw_us = if pulse_width_us == 0.0 { 250.0 } else { pulse_width_us };
    if 2.0 * effective_pw_us * 1e-6 * (freq_mhz / 1000.0) > 1.0 {
        return Err(format!(
            "VNS: {} Hz with a {} µs pulse does not fit: a biphasic pulse needs two phases inside one period. The protocol is refused, not reduced to fit.",
            num_string(freq_mhz / 1000.0),
            num_string(effective_pw_us)
        ));
    }
    // The hub hands this byte to the HRV library as it stands, so it is the library's np_hrv_protocol_t (np_hrv_types.h
    // NP_HRV_PROTO_*). It was written as combined_pbm 1, tavns_sync 2 and eeg_biofeedback 3, which the library runs as taVNS
    // sync, EEG dual and PBM: every protocol but standalone reached the library as another one (OI-CONV-10). An unknown value used to be
    // written as standalone; it is refused, as the visual mode is (REQ-NPPS-35 (b)). Absent is standalone, the field's
    // default (fields.json).
    let proto = match p["hrvProtocol"].as_str().unwrap_or("standalone") {
        "standalone" => HRV_PROTO_STANDALONE,
        "tavns_sync" => HRV_PROTO_TAVNS_SYNC,
        "eeg_biofeedback" => HRV_PROTO_EEG_DUAL,
        "combined_pbm" => HRV_PROTO_PBM,
        other => {
            return Err(format!(
                "VNS: hrv_protocol '{other}' is not standalone, tavns_sync, eeg_biofeedback or combined_pbm. The protocol is refused, not given a protocol."
            ))
        }
    };
    let mut buf = vec![0u8; 14];
    buf[0] = side;
    put32(&mut buf, 1, freq_mhz, "VNS frequencyHz")?;
    put32(&mut buf, 5, amp_ua, "VNS intensityMilliamps")?;
    put16(&mut buf, 9, pulse_width_us, "VNS pulseWidthUs")?;
    buf[11] = 1;
    buf[12] = 1;
    buf[13] = proto;
    Ok(slot(MOD_VNS_HRV, SLOT_VNS_HRV, buf))
}

fn encode_audio(p: &Value, opts: &CompileOptions) -> R<Encoded> {
    // The beat and the carrier travel as authored. A beat above 65.535 Hz or a carrier above 65535 Hz used to be capped
    // at the field's largest value, and a missing carrier became 65535 Hz; each is refused (REQ-NPPS-33 (a)).
    let mut mode = AUDIO_MODE_OFF;
    let mut beat_mhz = 0.0;
    let mut shape = crate::pulse_shape::Wire { duty_ppm: 0, curve: 0, ramp_unit: 0, ramp: 0 };
    if p["binauralBeatsHz"].as_f64().is_some() {
        mode = AUDIO_MODE_BINAURAL;
        beat_mhz = carried(p, "binauralBeatsHz", "Audio", 1000.0, u32::MAX as f64, "Hz")?;
    } else if p["isochronicTonesHz"].as_f64().is_some() {
        mode = AUDIO_MODE_ISOCHRONIC;
        beat_mhz = carried(p, "isochronicTonesHz", "Audio", 1000.0, u32::MAX as f64, "Hz")?;
        // A pulse rate of zero is no pulse (the principal, 2026-11-24, OI-NPPS-AUDIO-01); a binaural beat of 0 is allowed.
        if beat_mhz <= 0.0 {
            return Err("Audio: isochronicTonesHz must be above 0 Hz. The protocol is refused, not reduced or wrapped to fit.".to_string());
        }
        // An isochronic tone names a pulse shape, or it is refused (the principal, 2026-12-01, OI-AUDIOHW-19 (d)). The shape
        // travels in the descriptor, so the hub needs no library: it is the shape the protocol named, by the hash it pinned.
        let name = p["shape"].as_str().unwrap_or("");
        if name.is_empty() {
            return Err("Audio: an isochronic tone names a pulse shape (shape: \"<name>\"). The protocol is refused, not given a default shape.".to_string());
        }
        let found = crate::pulse_shape::resolve(name, opts.pulse_shapes)
            .ok_or_else(|| format!("Audio: pulse shape \"{name}\" is not defined. Define it, or name one the library ships. The protocol is refused, not given a default shape."))?;
        let have = crate::pulse_shape::content_hash(&found).map_err(|e| format!("Audio: pulse shape \"{name}\" cannot be rendered: {e}"))?;
        if let Some(want) = p["shapeHash"].as_str() {
            if want != have {
                return Err(format!("Audio: pulse shape \"{name}\" was edited since the protocol named it (it names {want}, the shape is {have}). Name it again to use its new figures. The protocol is refused."));
            }
        }
        shape = crate::pulse_shape::wire(&found)?;
        // Each edge takes at most half the on-time (REQ-NPPS-36 (e)); refused, never shortened. A ramp in microseconds depends on the rate.
        if !crate::pulse_shape::ramp_fits(&found, beat_mhz / 1000.0) {
            return Err(format!("Audio: the edge ramp of pulse shape \"{name}\" is longer than half its on-time at {} Hz. The protocol is refused, not shortened to fit.", num_string(beat_mhz / 1000.0)));
        }
    } else if s(p, "noiseType") == "pink" {
        mode = AUDIO_MODE_PINK_NOISE;
    } else if s(p, "noiseType") == "brown" {
        mode = AUDIO_MODE_BROWN_NOISE;
    }
    let vol = db_to_level_half_db(f(p, "volumeDb"))?;
    let carrier = carried(p, "carrierHz", "Audio", 1.0, 65535.0, "Hz")?;
    // REQ-AUDIO-25: every tone the planar path produces is checked, the carrier and, for a binaural or isochronic
    // command, the carrier plus the beat or pulse rate. A noise command produces no tone. Refused, never clamped.
    if mode == AUDIO_MODE_BINAURAL || mode == AUDIO_MODE_ISOCHRONIC {
        let highest = carrier.max(carrier + beat_mhz / 1000.0);
        if highest > AUDIO_MAX_TONE_HZ + EPS {
            return Err(format!(
                "Audio: tone frequency {} Hz is above {} Hz, the highest the planar path may be commanded to produce (REQ-AUDIO-25). The protocol is refused, not reduced to fit.",
                num_string(highest),
                num_string(AUDIO_MAX_TONE_HZ)
            ));
        }
    }
    let mut buf = vec![0u8; 20];
    buf[0] = mode;
    put16(&mut buf, 1, carrier, "Audio carrierHz")?;
    put32(&mut buf, 3, beat_mhz, "Audio beat")?;
    buf[7] = vol;
    buf[8] = b(p, "boneConductionPacer") as u8;
    buf[9] = b(p, "eegAdaptive") as u8;
    // The pulse shape of an isochronic command (np_mod_audio_params_t.shape_*, REQ-AUDIO-30); zeros in every other mode.
    buf[10..14].copy_from_slice(&shape.duty_ppm.to_le_bytes());
    buf[14] = shape.curve;
    buf[15] = shape.ramp_unit;
    buf[16..20].copy_from_slice(&shape.ramp.to_le_bytes());
    Ok(slot(MOD_AUDIO, SLOT_AUDIO, buf))
}

fn encode_visual(p: &Value) -> R<Encoded> {
    // Invisible Retinal Light Therapy (IRLT; invisible 808-830 nm retinal light during normal-looking wear) is refused
    // until RISK-03 Q-13 clears it (REQ-NPPS-35; the principal, 2026-11-30). The hub compiles IRLT out while
    // NP_IRLT_REGULATORY_CLEARED is 0 (NP-FW-HUB-001 REQ-FWHUB-22), so no descriptor can deliver it: `irlt` used to go out
    // as the hub's combined photic and EMDR mode, which ran as steady 660 and 808 nm at 50 % duty with the alternation
    // and which the hub now refuses (NP-FW-HUB-001 REQ-FWHUB-78 (m), OI-FWHUB-46), and the reference's mapping, retinal
    // PBM with the IRLT flag, is a retinal PBM session at 50 % duty, five times IRLT's 10 %, outside the IRLT
    // gate. Either is a stimulus nobody authored, so the block is refused, not reshaped into one of them.
    let mode_name = s(p, "mode");
    if mode_name == "irlt" || b(p, "enableIrlt") {
        return Err(format!(
            "Visual: Invisible Retinal Light Therapy (IRLT; mode \"{mode_name}\", enable_irlt {}) is refused until the RISK-03 Q-13 regulatory opinion clears it. The helmet cannot deliver it, and no other mode is substituted for it.",
            b(p, "enableIrlt")
        ));
    }
    let mode = match mode_name {
        "binocular" => VISUAL_MODE_PHOTIC,
        "emdr" => VISUAL_MODE_EMDR,
        "retinal_pbm" => VISUAL_MODE_RETINAL_PBM,
        // A missing or unknown mode used to be written as 0, photic driving; it is refused (REQ-NPPS-35 (b)).
        other => {
            return Err(format!(
                "Visual: mode \"{other}\" is not binocular, emdr or retinal_pbm. The protocol is refused, not given a mode."
            ))
        }
    };
    // The frequency and the EMDR cadence travel as authored. A frequency above 100 Hz used to be encoded as 100 Hz and a
    // cadence above 25.5 Hz as 25.5 Hz, and a missing one became that largest value; each is refused (REQ-NPPS-33 (a)).
    // 100 Hz is the validator's VISUAL_MAX_HZ; 25.5 Hz is the width of the cadence byte (0.1 Hz per step).
    let freq = scaled(p, "frequencyHz", "Visual", 1.0, hw::VISUAL_MAX_HZ, "Hz")?;
    let emdr = carried(p, "emdrCadenceHz", "Visual", 10.0, 255.0, "Hz")?;
    let shade = if mode == VISUAL_MODE_PHOTIC { VISUAL_SHADE_S1_OPAQUE } else { VISUAL_SHADE_NONE };
    // The IRLT byte is 0: a block that asks for IRLT was refused above.
    Ok(slot(MOD_VISUAL, SLOT_VISUAL, vec![mode, freq as u8, 50, VISUAL_WL_BOTH, 0xFF, 0x0F, emdr as u8, 0, shade]))
}

fn encode_qeeg(p: &Value) -> R<Encoded> {
    // Absent is linked ear; a name the hub has no value for is refused, where it used to become linked ear.
    let reference = match p.get("reference").and_then(Value::as_str) {
        None | Some("linked_ear") => QEEG_REF_LINKED_EAR,
        Some("cz") => QEEG_REF_CZ,
        Some("average") => QEEG_REF_AVERAGE,
        Some(other) => {
            return Err(format!(
                "qEEG: reference '{other}' is not linked_ear, cz or average. The protocol is refused, not given a reference."
            ))
        }
    };
    let mut buf = vec![0u8; 8];
    buf[0..4].copy_from_slice(&0x1F_FFFFu32.to_le_bytes());
    buf[4] = 6; // the ADS1299 PGA code for 24x, a vendor register value
    buf[5] = EEG_NOTCH_MAINS;
    buf[6] = reference;
    buf[7] = b(p, "sloretaEnabled") as u8;
    Ok(slot(MOD_QEEG_21CH, SLOT_QEEG, buf))
}

fn target_index(ty: &str, t: &str) -> R<u8> {
    Ok(match t {
        "DLPFC_L" => STIM_TARGET_DLPFC_L,
        "DLPFC_R" => STIM_TARGET_DLPFC_R,
        "VLPFC_L" => STIM_TARGET_VLPFC_L,
        "ACC" => STIM_TARGET_ACC,
        "MPFC" => STIM_TARGET_MPFC,
        "M1_L" => STIM_TARGET_M1_L,
        "M1_R" => STIM_TARGET_M1_R,
        // Every listed target is above; anything else was refused in `encode`. It used to be written as DLPFC_L.
        other => return Err(format!("{ty}: target '{other}' has no stimulation target. The protocol is refused, not given DLPFC_L.")),
    })
}

fn encode_tms(p: &Value) -> R<Encoded> {
    let proto = match choice(p, "tms", "tmsProtocol") {
        "rTMS" => TMS_PROTO_RTMS,
        "TBS" => TMS_PROTO_TBS,
        "iTBS" => TMS_PROTO_ITBS,
        other => return Err(format!("TMS: tms_protocol '{other}' is not rTMS, TBS or iTBS. The protocol is refused, not run as rTMS.")),
    };
    // The frequency, pulse count and inter-train interval travel as authored. Each used to be capped at 65535 (so a
    // missing frequency or pulse count became 65535), and a frequency under 0.1 Hz was raised to 0.1 Hz for the
    // interval; each is refused (REQ-NPPS-33 (a)).
    let freq_mhz = carried(p, "frequencyHz", "TMS", 1000.0, u32::MAX as f64, "Hz")?;
    let hz = f(p, "frequencyHz");
    let intensity = scaled(p, "intensityPercentMT", "TMS", 1.0, 255.0, "% MT")?;
    let pulses = required(p, "pulseCount", "TMS")?;
    if pulses < 0.0 || pulses > 4294967295.0 || pulses.fract() != 0.0 {
        return Err(format!(
            "TMS: pulseCount {} is not a whole number the descriptor can carry (0–4294967295). The protocol is refused, not reduced or cut to fit.",
            num_string(pulses)
        ));
    }
    // The timing follows the protocol the block runs, as the protocol byte does: a block that states none runs the field
    // table's default, rTMS (NP-NPPS-REF-001 §4.10). The timing read the field itself, so such a block was written with the
    // rTMS byte and theta-burst timing, a 200 ms interval and a 50 Hz burst (REQ-NPPS-49 (c)).
    let tbs = proto != TMS_PROTO_RTMS;
    let inter = if tbs {
        200.0
    } else {
        // rTMS: the interval is one period, 1000 / f ms, in a 16-bit field.
        let inter = js_round(1000.0 / hz);
        if !(hz > 0.0) || inter > 65535.0 {
            return Err(format!(
                "TMS: frequencyHz {} Hz gives rTMS an inter-train interval the descriptor cannot carry (1000 / frequency must be at most 65535 ms, so at least 0.016 Hz). The protocol is refused, not run at another interval.",
                num_string(hz)
            ));
        }
        inter
    };
    // pulse_count is 32 bits (OI-UINT16-01), so the inter-train interval and the burst frequency follow it.
    let mut buf = vec![0u8; 14];
    buf[0] = proto;
    buf[1] = target_index("tms", choice(p, "tms", "target"))?;
    put32(&mut buf, 2, freq_mhz, "TMS frequencyHz")?;
    buf[6] = intensity as u8;
    put32(&mut buf, 7, pulses, "TMS pulseCount")?;
    put16(&mut buf, 11, inter, "TMS inter-train interval")?;
    buf[13] = if tbs { 50 } else { 0 };
    Ok(slot(MOD_TMS, SLOT_TMS, buf))
}

fn encode_deep(p: &Value) -> R<Encoded> {
    let intensity = scaled(p, "intensityMWcm2", "1170 nm PBM", 1.0, 1000.0, "mW/cm²")?;
    let hz = f(p, "frequencyHz");
    let fc = freq_code(hz, "1170 nm PBM")?;
    let duty = duty_reg(hz, f(p, "dutyCyclePercent"), "1170 nm PBM")?;
    let mut buf = vec![0u8; 5];
    put16(&mut buf, 0, intensity, "1170 nm PBM intensityMWcm2")?;
    buf[2] = fc;
    buf[3] = duty;
    Ok(slot(MOD_PBM_1170NM, SLOT_PBM_1170NM, buf))
}

fn encode_clinical_tacs(p: &Value, hw_profile: &HardwareProfile) -> R<Encoded> {
    let freq_mhz = scaled(p, "frequencyHz", "Clinical tACS", 1000.0, u32::MAX as f64, "Hz")?;
    let amp_ua = scaled(p, "intensityMilliamps", "Clinical tACS", 1000.0, 4000.0, "mA")?;
    let wf = match choice(p, "clinical_tacs", "waveform") {
        "sinusoidal" => CLIN_TACS_WAVE_SINE,
        "square" => CLIN_TACS_WAVE_BIPHASIC_SQUARE,
        "triangular" => CLIN_TACS_WAVE_TRIANGLE,
        // Anything else, absence included, used to be written as a triangle.
        other => return Err(format!("Clinical tACS: waveform '{other}' is not sinusoidal, square or triangular. The protocol is refused, not run as a triangle.")),
    };
    let n = required(p, "channelCount", "Clinical tACS")?;
    let n = js_round(n);
    // The driver's channel count is the target helmet's profile's (OI-HWPROF-01 (3)); the wire bound is a guard, since no
    // profile may exceed it.
    let max_ch = hw_profile.CLINICAL_TACS_MAX_CHANNELS.min(CLINICAL_TACS_WIRE_MASK_BITS);
    if !(1.0..=max_ch).contains(&n) {
        return Err(format!(
            "Clinical tACS: channelCount {} is outside 1–{}. The protocol is refused, not reduced to fit.",
            num_string(n),
            num_string(max_ch)
        ));
    }
    let mask: u32 = if n == 0.0 { 0 } else { (1u64 << (n as u64)) as u32 - 1 };
    let mut buf = vec![0u8; 10];
    put32(&mut buf, 0, freq_mhz, "Clinical tACS frequencyHz")?;
    put16(&mut buf, 4, amp_ua, "Clinical tACS intensityMilliamps")?;
    buf[6] = (mask & 0xFF) as u8;
    buf[7] = ((mask >> 8) & 0xFF) as u8;
    buf[8] = ((mask >> 16) & 0x1F) as u8;
    buf[9] = wf;
    Ok(slot(MOD_CLIN_TACS, SLOT_CLIN_TACS, buf))
}

fn encode_hd_tdcs(p: &Value) -> R<Encoded> {
    let montage = match choice(p, "hd_tdcs", "montage") {
        "ring_4x1" => HD_MONTAGE_RING_4X1,
        "bilateral_4x1" => HD_MONTAGE_BILATERAL_4X1,
        "standard_2_electrode" => HD_MONTAGE_STANDARD_2EL,
        other => return Err(format!("HD-tDCS: montage '{other}' is not ring_4x1, bilateral_4x1 or standard_2_electrode. The protocol is refused, not run as a 4x1 ring.")),
    };
    let cur = scaled(p, "intensityMilliamps", "HD-tDCS", 1000.0, 2000.0, "mA")?;
    let mut buf = vec![0u8; 6];
    buf[0] = target_index("hd_tdcs", choice(p, "hd_tdcs", "target"))?;
    buf[1] = montage;
    put16(&mut buf, 2, cur, "HD-tDCS intensityMilliamps")?;
    put16(&mut buf, 4, 30.0, "HD-tDCS ramp")?;
    Ok(slot(MOD_HD_TDCS, SLOT_HD_TDCS, buf))
}

fn encode_cvns(p: &Value) -> R<Encoded> {
    // 1–25 Hz is an economic bound: the 510(k) rests on equivalence to the predicate's fixed 25 Hz (NP-REG-CVNS-001 section 3.2); a
    // frequency outside it would need a new equivalence analysis. See CERVICAL_VNS_MIN_HZ in constants.json for the cost of change.
    // The floor is refused here by name and not left to the validator: a definition built in an editor never passes the
    // validator, and the hub refuses below it at upload, after signing (np_cmd_limits_check, NP_CVNS_FREQ_HZ_MIN;
    // OI-NPPS-CLAMP-01 (e), REQ-NPPS-60).
    let hz = required(p, "frequencyHz", "Cervical VNS")?;
    if hz < hw::CERVICAL_VNS_MIN_HZ {
        return Err(format!(
            "Cervical VNS: frequencyHz {} Hz is below the {} Hz minimum (CERVICAL_VNS_MIN_HZ). The protocol is refused, not raised to fit.",
            num_string(hz),
            num_string(hw::CERVICAL_VNS_MIN_HZ)
        ));
    }
    let freq_mhz = scaled(p, "frequencyHz", "Cervical VNS", 1000.0, hw::CERVICAL_VNS_MAX_HZ * 1000.0, "Hz")?;
    let amp_ua = scaled(p, "intensityMilliamps", "Cervical VNS", 1000.0, 2000.0, "mA")?;
    let mut buf = vec![0u8; 10];
    // The grammar has no side field, so every cervical block runs on the right alone (OI-CVNS-16).
    buf[0] = CVNS_SIDE_RIGHT;
    put16(&mut buf, 1, freq_mhz, "Cervical VNS frequencyHz")?;
    put16(&mut buf, 3, amp_ua, "Cervical VNS intensityMilliamps")?;
    put16(&mut buf, 5, 0.0, "Cervical VNS pulse width")?;
    put16(&mut buf, 7, 10.0, "Cervical VNS ramp")?;
    buf[9] = 1;
    Ok(slot(MOD_CVNS, SLOT_CVNS, buf))
}

fn encode_vibro(p: &Value) -> R<Encoded> {
    let g = required(p, "intensityG", "Vibrotactile")?;
    if !(0.6..=1.2).contains(&g) {
        return Err(format!(
            "Vibrotactile: intensityG {} is outside 0.6–1.2 G. The protocol is refused, not reduced to fit.",
            num_string(g)
        ));
    }
    let gain = js_round((g - 0.6) / 0.6 * f64::from(0x7Fu8));
    let sync = (if b(p, "syncToAudio") { VIBRO_SYNC_AUDIO } else { 0 }) | (if b(p, "syncToVisual") { VIBRO_SYNC_VISUAL } else { 0 });
    let mut buf = vec![0u8; 4];
    buf[0] = uint(gain, f64::from(0x7Fu8), "Vibrotactile intensityG")? as u8;
    buf[1] = sync;
    put16(&mut buf, 2, 40000.0, "Vibrotactile frequency")?;
    Ok(slot(MOD_VIBROTACTILE, SLOT_VIBROTACTILE, buf))
}
