//! The protocol validator (OI-NPPS-CORE-01): the checks of the web, iOS and Android validators, once.
//!
//! A runtime that validates for itself gives a different answer for the same file (the iOS and Android
//! validators divided charge by a sum of electrode areas the safety MCU never uses, and attributed limits
//! differently), so the checks are written here and every app and the simulator calls them.
//!
//! **No text is produced.** The core does not know a locale (CLAUDE.md §17). Each issue carries locale keys
//! and positional arguments; the caller resolves them with its own `t()`. A message is either a plain string
//! (a unit label or a value, never prose) or `{"key": "VALIDATE_…", "args": [message…]}`, and an argument
//! can itself be a message (a layer's prefix wraps the issue it prefixes). Numbers in arguments are already
//! rendered the way JavaScript renders them (`String(n)`, `toFixed(1)`), so every runtime prints the same
//! digits.
//!
//! The limits a protocol is checked against are the hardware ceilings (`common/npps/constants.json`, as
//! `constants::hardware_limits`) and the caller's resolved `NPLimitsSet`.

use crate::js::{js_round, num_string};
use crate::wavelength::{parse_pbm_wavelength, Parsed};
use serde_json::{json, Map, Value};

use crate::constants::hardware_limits as hw;
use crate::constants::hardware_profile::HardwareProfile;
use crate::constants::validation as threshold;

/// Whether the hub permits photic driving in the zone on any helmet. It does not: the hub ships evidence level NONE for its
/// Oz photoparoxysmal detector (`NP_PPX_EVIDENCE_IN_FORCE`, `firmware/hub_control/include/np_ppx_policy.h`), so
/// `np_ppx_zone_permitted()` is false whatever a helmet's detector settings say, and the zone is refused outright
/// (`REQ-FWHUB-65`, `-66`, `-70`). Fixed because that evidence level is fixed in the firmware. When a firmware raises it,
/// whether the zone is permitted becomes a fact about each helmet (its evidence and its clinician override, `REQ-FWHUB-71`),
/// and the validator must learn it from the helmet, not from this constant.
const HUB_PPX_EVIDENCE_IS_NONE: bool = true;

// ─── Messages ──────────────────────────────────────────────────────────────────

fn msg(key: &str, args: Vec<Value>) -> Value {
    if args.is_empty() { json!({ "key": key }) } else { json!({ "key": key, "args": args }) }
}

fn n(x: f64) -> Value {
    Value::String(num_string(x))
}

/// JavaScript's `toFixed(1)`: exact decimal value, ties rounded up (Rust's `{:.1}` rounds ties to even).
fn fixed1(x: f64) -> String {
    let exact = format!("{x:.64}");
    let (int, frac) = exact.split_once('.').unwrap_or((&exact, ""));
    let tail = &frac[1.min(frac.len())..];
    let tie = tail.starts_with('5') && tail[1..].bytes().all(|b| b == b'0');
    if tie && x >= 0.0 {
        let scaled = (format!("{int}{}", &frac[..1]).parse::<f64>().unwrap_or(0.0) + 1.0) / 10.0;
        return format!("{scaled:.1}");
    }
    format!("{x:.1}")
}

/// Two decimals, the way a zone value is shown (`12.74`).
fn fixed2(x: f64) -> String {
    format!("{x:.2}")
}

fn join(list: &Value, sep: &str) -> String {
    list.as_array().map(|a| a.iter().map(crate::js::value_string).collect::<Vec<_>>().join(sep)).unwrap_or_default()
}

fn includes(list: &Value, v: &str) -> bool {
    list.as_array().map_or(false, |a| a.iter().any(|x| x.as_str() == Some(v)))
}

// ─── Issue accumulation ────────────────────────────────────────────────────────

#[derive(Clone, Copy, PartialEq)]
enum Sev {
    Error,
    Warning,
}

struct Issues(Vec<Value>);

impl Issues {
    #[allow(clippy::too_many_arguments)]
    fn push(&mut self, sev: Sev, modality: Option<&str>, key: &str, param: &str, actual: Value, limit: Value, source: &str, message: Value) {
        let mut o = Map::new();
        o.insert("severity".into(), json!(if sev == Sev::Error { "error" } else { "warning" }));
        if let Some(m) = modality {
            o.insert("modality".into(), json!(m));
        }
        o.insert("parameterKey".into(), json!(key));
        o.insert("parameterName".into(), msg(param, vec![]));
        o.insert("actualValueDescription".into(), actual);
        o.insert("limitValueDescription".into(), limit);
        o.insert("limitSource".into(), json!(source));
        o.insert("message".into(), message);
        self.0.push(Value::Object(o));
    }
}

fn s(x: impl Into<String>) -> Value {
    Value::String(x.into())
}

/// A parameter of a modality block; a missing one is NaN, which fails every comparison as `undefined` does.
fn f(p: &Value, k: &str) -> f64 {
    p[k].as_f64().unwrap_or(f64::NAN)
}

/// A dosage ceiling at this limits level, or None when it is not set.
/// A value outside LO–HI is an error that names the range (REQ-NPPS-23). `field` is the block's JSON key and
/// `param` the locale key of its name; an absent field is not checked here.
#[allow(clippy::too_many_arguments)]
fn range_error(out: &mut Issues, kind: &str, p: &Value, field: &str, param: &str, (lo, hi): (f64, f64), unit: &str, message_key: &str) {
    let Some(v) = p[field].as_f64() else { return };
    if v < lo || v > hi {
        out.push(Sev::Error, Some(kind), field, param, s(format!("{} {unit}", num_string(v))),
            s(format!("{}–{} {unit}", num_string(lo), num_string(hi))), "hardware", msg(message_key, vec![n(v), n(lo), n(hi)]));
    }
}

fn lim(l: &Value, k: &str) -> Option<f64> {
    l[k].as_f64()
}

/// `1m 30s`, as every runtime's session-duration messages have always written it.
fn fmt_seconds(s: f64) -> String {
    if s < 60.0 {
        return format!("{}s", num_string(s));
    }
    let (m, sec) = ((s / 60.0).floor(), s % 60.0);
    if sec == 0.0 { format!("{}m", num_string(m)) } else { format!("{}m {}s", num_string(m), num_string(sec)) }
}

fn fmt_hz(hz: f64) -> String {
    format!("{} Hz", num_string(hz))
}

/// A configured `maxSessionDurationSeconds` against the run time of the whole session the compiler would sign
/// (`compiler::session_run_ms`: a duration protocol's length, or an interval-count protocol's computed end). It was compared
/// with one on-interval, so a continuous block was never checked and a block of short bursts passed in a session of any
/// length (`OI-HLIM-16` (1), `REQ-NPPS-62`). Exactly at the limit is inside it. Not checked when the session has no finite
/// length (`session_s` is `None`); the compiler refuses that with its own message. `message` is the modality's own key, which
/// names the modality in its wording.
fn session_duration(out: &mut Issues, kind: &str, l: &Value, session_s: Option<f64>, message: &str) {
    let (Some(max), Some(t)) = (lim(l, "maxSessionDurationSeconds"), session_s) else { return };
    if t > max {
        out.push(Sev::Error, Some(kind), "sessionDuration", "VALIDATE_PARAM_SESSION_DURATION", s(fmt_seconds(t)), s(fmt_seconds(max)),
            "@maxSessionDurationSeconds", msg(message, vec![s(fmt_seconds(t)), s(fmt_seconds(max))]));
    }
}

/// `frequency: 0` is continuous wave, and CW has no duty cycle (OI-SESPWR-03), so a CW block whose duty is
/// anything but 100 % contradicts itself. The parser refuses the same block; this catches one built in an
/// editor, which never passes the parser.
fn continuous_wave(out: &mut Issues, kind: &str, p: &Value) {
    let (freq, duty) = (f(p, "frequencyHz"), f(p, "dutyCyclePercent"));
    if freq == 0.0 && duty != threshold::CW_DUTY_CYCLE_PERCENT as f64 {
        out.push(Sev::Error, Some(kind), "dutyCyclePercent", "VALIDATE_PARAM_DUTY_CYCLE", s(format!("{}%", num_string(duty))), s(format!("{}%", threshold::CW_DUTY_CYCLE_PERCENT)), "hardware",
            msg("VALIDATE_MSG_PBM_CW_DUTY", vec![n(duty)]));
    }
}

/// The study parameters of a `vns_hrv` block (pulse width, side, trigger, burst, intensity basis). All are optional and
/// absent from every block written before them. A value the hub cannot deliver is an error here too, so it is seen
/// before signing and not first at the compiler.
fn vns_study_parameters(p: &Value, out: &mut Issues) {
    use Sev::Error;
    let k = Some("vns_hrv");
    let enum_error = |out: &mut Issues, key: &str, param: &str, value: &str, allowed: &[&str]| {
        out.push(Error, k, key, param, s(value), s(allowed.join("/")), "hardware",
            msg("VALIDATE_MSG_VNS_HRV_ENUM", vec![msg(param, vec![]), s(value), s(allowed.join(", "))]));
    };
    if let Some(side) = p["side"].as_str().filter(|v| !matches!(*v, "left" | "right" | "bilateral")) {
        enum_error(out, "side", "VALIDATE_PARAM_SIDE", side, &["left", "right", "bilateral"]);
    }
    if let Some(w) = p["pulseWidthUs"].as_f64() {
        if !(hw::VNS_MIN_PULSE_WIDTH_US..=hw::VNS_MAX_PULSE_WIDTH_US).contains(&w) {
            out.push(Error, k, "pulseWidthUs", "VALIDATE_PARAM_PULSE_WIDTH", s(format!("{} µs", num_string(w))),
                s(format!("{}–{} µs", num_string(hw::VNS_MIN_PULSE_WIDTH_US), num_string(hw::VNS_MAX_PULSE_WIDTH_US))), "hardware",
                msg("VALIDATE_MSG_VNS_HRV_PULSEWIDTH", vec![n(w), n(hw::VNS_MIN_PULSE_WIDTH_US), n(hw::VNS_MAX_PULSE_WIDTH_US)]));
        }
    }
    let trigger = p["trigger"].as_str().unwrap_or("continuous");
    if !matches!(trigger, "continuous" | "movement_cue") {
        enum_error(out, "trigger", "VALIDATE_PARAM_TRIGGER", trigger, &["continuous", "movement_cue"]);
    } else if trigger == "movement_cue" {
        // Parses and validates as a protocol, but nothing in the hub reads a movement cue yet (OI-NPPS-VNS-01).
        out.push(Error, k, "trigger", "VALIDATE_PARAM_TRIGGER", s(trigger), s("continuous"), "hardware",
            msg("VALIDATE_MSG_VNS_HRV_NOT_DELIVERABLE", vec![msg("VALIDATE_PARAM_TRIGGER", vec![]), s(trigger)]));
    }
    let burst = p["burstSeconds"].as_f64();
    if trigger == "movement_cue" && !burst.map_or(false, |b| b > 0.0) {
        out.push(Error, k, "burstSeconds", "VALIDATE_PARAM_BURST", s("—"), s("> 0 s"), "hardware", msg("VALIDATE_MSG_VNS_HRV_TRIGGER_NEEDS_BURST", vec![]));
    }
    if let (Some(b), "continuous") = (burst, trigger) {
        out.push(Error, k, "burstSeconds", "VALIDATE_PARAM_BURST", s(format!("{}s", num_string(b))), s("—"), "hardware", msg("VALIDATE_MSG_VNS_HRV_BURST_NEEDS_TRIGGER", vec![]));
    }
}

// ─── Per-modality ──────────────────────────────────────────────────────────────

/// The parameters the hub compiler cannot encode without (`compiler::required`): `(key, parameter-name locale key)`.
/// A missing one is `NaN` here, which fails every ceiling comparison below, so without this a block with no intensity
/// would validate clean.
fn required_parameters(kind: &str) -> &'static [(&'static str, &'static str)] {
    const INTENSITY: (&str, &str) = ("intensityMilliamps", "VALIDATE_PARAM_INTENSITY");
    const FREQUENCY: (&str, &str) = ("frequencyHz", "VALIDATE_PARAM_FREQUENCY");
    match kind {
        "pbm_transcranial" | "pbm_intranasal" => &[("irradianceMWcm2", "VALIDATE_PARAM_IRRADIANCE")],
        "pbm_deep_1170nm" => &[("intensityMWcm2", "VALIDATE_PARAM_INTENSITY")],
        "bes_tacs" | "vns_hrv" | "cervical_vns" => &[INTENSITY, FREQUENCY],
        "clinical_tacs" => &[INTENSITY, FREQUENCY, ("channelCount", "VALIDATE_PARAM_CHANNEL_COUNT")],
        "tdcs" | "hd_tdcs" => &[INTENSITY],
        "tms" => &[("intensityPercentMT", "VALIDATE_PARAM_INTENSITY_MT")],
        "vibrotactile_40hz" => &[("intensityG", "VALIDATE_PARAM_INTENSITY")],
        _ => &[],
    }
}

/// A tdcs block's electrode pairs against the target helmet's sites, each problem reported with the reason the compiler
/// would refuse it (`REQ-NPPS-65` to `REQ-NPPS-68`; the reading is `tes_sites::check_pairs`, the compiler's own).
/// `over_language_limit`: the block already has the language's "more than three pairs" error, so the helmet's lower
/// count is not reported again.
fn electrode_pairs(out: &mut Issues, p: &Value, profile: &HardwareProfile, over_language_limit: bool) {
    use crate::tes_sites::{check_pairs, site_names, PairProblem};
    let k = Some("tdcs");
    let field = "electrodePairs";
    let name = "VALIDATE_PARAM_ELECTRODE_PAIRS";
    let pairs_value = &p[field];
    for problem in check_pairs(profile, pairs_value).1 {
        match problem {
            PairProblem::NotAList => out.push(Sev::Error, k, field, name, s(pairs_value.to_string()), s(r#"[["F3", "Fp2"]]"#),
                "hardware", msg("VALIDATE_MSG_TDCS_ELECTRODEPAIRS_LIST", vec![])),
            PairProblem::NoPair => out.push(Sev::Error, k, field, name, s("0"), s("1"), "hardware",
                msg("VALIDATE_MSG_TDCS_ELECTRODEPAIRS_NONE", vec![])),
            PairProblem::MoreThanDriven { count, driven } if !over_language_limit => out.push(Sev::Error, k, field, name,
                s(count.to_string()), s(format!("≤{driven}")), "hardware",
                msg("VALIDATE_MSG_TDCS_ELECTRODEPAIRS_DRIVEN", vec![n(count as f64), n(driven as f64)])),
            PairProblem::MoreThanDriven { .. } => {}
            PairProblem::Shape { index } => out.push(Sev::Error, k, field, name, s(p[field][index].to_string()),
                s(r#"["F3", "Fp2"]"#), "hardware", msg("VALIDATE_MSG_TDCS_ELECTRODEPAIRS_SHAPE", vec![n((index + 1) as f64)])),
            PairProblem::UnknownSite { index, label } => out.push(Sev::Error, k, field, name, s(label.clone()),
                s(site_names(profile)), "hardware",
                msg("VALIDATE_MSG_TDCS_ELECTRODEPAIRS_SITE", vec![n((index + 1) as f64), s(label), s(site_names(profile))])),
            PairProblem::SameSite { index, anode, cathode } => out.push(Sev::Error, k, field, name,
                s(format!("{anode}, {cathode}")), s("≠"), "hardware",
                msg("VALIDATE_MSG_TDCS_ELECTRODEPAIRS_SAME_SITE", vec![n((index + 1) as f64), s(anode), s(cathode)])),
        }
    }
}

fn modality(kind: &str, p: &Value, session_s: Option<f64>, duration: Option<f64>, limits: &Value, profile: &HardwareProfile, out: &mut Issues) {
    use Sev::{Error, Warning};
    let k = Some(kind);
    for (key, name) in required_parameters(kind) {
        if !f(p, key).is_finite() {
            out.push(Error, k, key, name, s("Missing"), s("Required"), "hardware", msg("VALIDATE_MSG_GENERAL_REQUIRED_PARAMETER", vec![msg(name, vec![])]));
        }
    }
    match kind {
        "pbm_transcranial" => {
            let l = &limits["pbmTranscranial"];
            let w = p["wavelength"].as_str().unwrap_or("");
            // One wavelength ("810nm"); the retired combined channel names are invalid. Whether the fitted
            // helmet can deliver it is eligibility, not validity.
            if matches!(parse_pbm_wavelength(w), Parsed::Invalid) {
                out.push(Error, k, "wavelength", "VALIDATE_PARAM_WAVELENGTH", s(w), s("\"810nm\""), "hardware",
                    msg("VALIDATE_MSG_PBM_TRANSCRANIAL_WAVELENGTH", vec![s(w)]));
            }
            let duty = f(p, "dutyCyclePercent");
            let freq = f(p, "frequencyHz");
            let irr = f(p, "irradianceMWcm2");
            continuous_wave(out, kind, p);
            if duty > hw::PBM_DUTY_CYCLE_MAX_PERCENT {
                out.push(Error, k, "dutyCyclePercent", "VALIDATE_PARAM_DUTY_CYCLE", s(format!("{}%", num_string(duty))),
                    s(format!("{}%", num_string(hw::PBM_DUTY_CYCLE_MAX_PERCENT))), "hardware",
                    msg("VALIDATE_MSG_PBM_TRANSCRANIAL_DUTYCYCLEPERCENT", vec![n(duty), n(hw::PBM_DUTY_CYCLE_MAX_PERCENT)]));
            }
            // Irradiance is absolute, so the 400 mW/cm² peak (CLAUDE.md §3) is checked directly.
            if irr > hw::PBM_PULSED_PEAK_MW_CM2 {
                out.push(Error, k, "irradianceMWcm2", "VALIDATE_PARAM_IRRADIANCE", s(format!("{} mW/cm²", num_string(irr))),
                    s(format!("{} mW/cm²", num_string(hw::PBM_PULSED_PEAK_MW_CM2))), "hardware",
                    msg("VALIDATE_MSG_PBM_TRANSCRANIAL_IRRADIANCE", vec![n(irr), n(hw::PBM_PULSED_PEAK_MW_CM2)]));
            }
            if let Some(m) = lim(l, "maxIrradianceMWcm2").filter(|m| irr > *m) {
                out.push(Error, k, "irradianceMWcm2", "VALIDATE_PARAM_IRRADIANCE", s(format!("{} mW/cm²", num_string(irr))),
                    s(format!("{} mW/cm²", num_string(m))), "@maxIrradianceMWcm2", msg("VALIDATE_MSG_PBM_TRANSCRANIAL_IRRADIANCE", vec![n(irr), n(m)]));
            }
            if let Some(m) = lim(l, "maxFrequencyHz").filter(|m| freq > *m) {
                out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", s(format!("{} Hz", num_string(freq))),
                    s(format!("{} Hz", num_string(m))), "@maxFrequencyHz", msg("VALIDATE_MSG_PBM_TRANSCRANIAL_FREQUENCYHZ_2", vec![n(freq), n(m)]));
            }
            if let Some(m) = lim(l, "maxDutyCyclePercent").filter(|m| duty > *m) {
                out.push(Error, k, "dutyCyclePercent", "VALIDATE_PARAM_DUTY_CYCLE", s(format!("{}%", num_string(duty))),
                    s(format!("{}%", num_string(m))), "@maxDutyCyclePercent", msg("VALIDATE_MSG_PBM_TRANSCRANIAL_DUTYCYCLEPERCENT_2", vec![n(duty), n(m)]));
            }
            // Estimated session dose against the configured ceiling: the average irradiance over the session.
            if let (Some(max), Some(dur)) = (lim(l, "maxSessionDoseJCm2"), duration.filter(|d| *d > 0.0)) {
                let average = if freq == 0.0 { irr } else { irr * duty / 100.0 };
                let dose = average * dur / 1000.0;
                if dose > max {
                    out.push(Error, k, "sessionDoseJCm2", "VALIDATE_PARAM_SESSION_DOSE", s(format!("{} J/cm²", fixed1(dose))),
                        s(format!("{} J/cm²", fixed1(max))), "@maxSessionDoseJCm2",
                        msg("VALIDATE_MSG_PBM_SESSION_DOSE", vec![s(fixed1(dose)), s(fixed1(max))]));
                }
            }
        }
        "pbm_intranasal" => {
            let l = &limits["pbmIntranasal"];
            let duty = f(p, "dutyCyclePercent");
            let irr = f(p, "irradianceMWcm2");
            continuous_wave(out, kind, p);
            if duty > hw::PBM_DUTY_CYCLE_MAX_PERCENT {
                out.push(Error, k, "dutyCyclePercent", "VALIDATE_PARAM_DUTY_CYCLE", s(format!("{}%", num_string(duty))),
                    s(format!("{}%", num_string(hw::PBM_DUTY_CYCLE_MAX_PERCENT))), "hardware",
                    msg("VALIDATE_MSG_PBM_INTRANASAL_DUTYCYCLEPERCENT", vec![n(duty), n(hw::PBM_DUTY_CYCLE_MAX_PERCENT)]));
            }
            if let Some(m) = lim(l, "maxIrradianceMWcm2").filter(|m| irr > *m) {
                out.push(Error, k, "irradianceMWcm2", "VALIDATE_PARAM_IRRADIANCE", s(format!("{} mW/cm²", num_string(irr))),
                    s(format!("{} mW/cm²", num_string(m))), "@maxIrradianceMWcm2", msg("VALIDATE_MSG_PBM_INTRANASAL_IRRADIANCE", vec![n(irr), n(m)]));
            }
            session_duration(out, kind, l, session_s, "VALIDATE_MSG_GENERAL_SESSIONDURATION_8");
        }
        "eeg_neurofeedback" => {
            let l = &limits["eegNeurofeedback"];
            if l["requireClosedLoop"].as_bool() == Some(true) && p["closedLoopEnabled"].as_bool() != Some(true) {
                out.push(Error, k, "closedLoopEnabled", "VALIDATE_PARAM_CLOSED_LOOP", s("Disabled"), s("Required"), "@requireClosedLoop",
                    msg("VALIDATE_MSG_EEG_NEUROFEEDBACK_CLOSEDLOOPENABLED", vec![]));
            }
            let band = p["band"].as_str().unwrap_or("");
            if l["allowedBands"].is_array() && !includes(&l["allowedBands"], band) {
                out.push(Error, k, "band", "VALIDATE_PARAM_BAND", s(band), s(join(&l["allowedBands"], "/")), "@allowedBands",
                    msg("VALIDATE_MSG_EEG_NEUROFEEDBACK_BAND", vec![s(band), s(join(&l["allowedBands"], ", "))]));
            }
        }
        "bes_tacs" => {
            let l = &limits["besTacs"];
            let ma = f(p, "intensityMilliamps");
            let freq = f(p, "frequencyHz");
            if ma > hw::BES_TACS_MAX_MILLIAMPS {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(hw::BES_TACS_MAX_MILLIAMPS))), "hardware",
                    msg("VALIDATE_MSG_BES_TACS_INTENSITYMILLIAMPS", vec![n(ma), n(hw::BES_TACS_MAX_MILLIAMPS)]));
            }
            if ma < 0.0 {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("0–{} mA", num_string(hw::BES_TACS_MAX_MILLIAMPS))), "hardware",
                    msg("VALIDATE_MSG_BES_TACS_INTENSITYMILLIAMPS_NEGATIVE", vec![n(ma), n(hw::BES_TACS_MAX_MILLIAMPS)]));
            }
            if freq < hw::BES_TACS_MIN_HZ || freq > hw::BES_TACS_MAX_HZ {
                out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", s(format!("{} Hz", num_string(freq))),
                    s(format!("{}–{} Hz", num_string(hw::BES_TACS_MIN_HZ), num_string(hw::BES_TACS_MAX_HZ))), "hardware",
                    msg("VALIDATE_MSG_BES_TACS_FREQUENCYHZ", vec![n(freq), n(hw::BES_TACS_MIN_HZ), n(hw::BES_TACS_MAX_HZ)]));
            }
            if let Some(m) = lim(l, "maxIntensityMilliamps").filter(|m| ma > *m) {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(m))), "@maxIntensityMilliamps", msg("VALIDATE_MSG_BES_TACS_INTENSITYMILLIAMPS_2", vec![n(ma), n(m)]));
            }
            if let Some(m) = lim(l, "maxFrequencyHz").filter(|m| freq > *m) {
                out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", s(format!("{} Hz", num_string(freq))),
                    s(format!("{} Hz", num_string(m))), "@maxFrequencyHz", msg("VALIDATE_MSG_BES_TACS_FREQUENCYHZ_2", vec![n(freq), n(m)]));
            }
            if let Some(m) = lim(l, "minFrequencyHz").filter(|m| freq < *m) {
                out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", s(format!("{} Hz", num_string(freq))),
                    s(format!("≥{} Hz", num_string(m))), "@minFrequencyHz", msg("VALIDATE_MSG_BES_TACS_FREQUENCYHZ_3", vec![n(freq), n(m)]));
            }
            session_duration(out, kind, l, session_s, "VALIDATE_MSG_GENERAL_SESSIONDURATION_7");
        }
        "tdcs" => {
            let l = &limits["tdcs"];
            let ma = f(p, "intensityMilliamps");
            let pairs = p["electrodePairs"].as_array().map_or(0, Vec::len) as f64;
            let ramp = f(p, "rampSeconds");
            if ma < hw::TDCS_MIN_MILLIAMPS || ma > hw::TDCS_MAX_MILLIAMPS {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{}–{} mA", num_string(hw::TDCS_MIN_MILLIAMPS), num_string(hw::TDCS_MAX_MILLIAMPS))), "hardware",
                    msg("VALIDATE_MSG_TDCS_INTENSITYMILLIAMPS", vec![n(ma), n(hw::TDCS_MIN_MILLIAMPS), n(hw::TDCS_MAX_MILLIAMPS)]));
            }
            if pairs > hw::TDCS_MAX_ELECTRODE_PAIRS {
                out.push(Error, k, "electrodePairs", "VALIDATE_PARAM_ELECTRODE_PAIRS", s(num_string(pairs)),
                    s(format!("≤{}", num_string(hw::TDCS_MAX_ELECTRODE_PAIRS))), "hardware",
                    msg("VALIDATE_MSG_TDCS_ELECTRODEPAIRS", vec![n(pairs), n(hw::TDCS_MAX_ELECTRODE_PAIRS)]));
            }
            electrode_pairs(out, p, profile, pairs > hw::TDCS_MAX_ELECTRODE_PAIRS);
            if ramp < hw::TDCS_RAMP_SECONDS {
                out.push(Error, k, "rampSeconds", "VALIDATE_PARAM_RAMP_TIME", s(format!("{}s", num_string(ramp))),
                    s(format!("{}s", num_string(hw::TDCS_RAMP_SECONDS))), "hardware",
                    msg("VALIDATE_MSG_TDCS_RAMPSECONDS", vec![n(ramp), n(hw::TDCS_RAMP_SECONDS)]));
            }
            // The pad area is a hardware design constant (the hardware profile's TES_PAD_AREA_CM2), not a protocol field.
            // A definition that still carries one is an error, as the compiler refuses it: it says something about the
            // hardware that the descriptor would not.
            if !p["electrodeAreaCm2"].is_null() {
                out.push(Error, k, "electrodeAreaCm2", "VALIDATE_PARAM_ELECTRODE_AREA", s(p["electrodeAreaCm2"].to_string()),
                    s("—"), "hardware", msg("VALIDATE_MSG_TDCS_ELECTRODEAREA", vec![]));
            }
            if let Some(m) = lim(l, "maxIntensityMilliamps").filter(|m| ma > *m) {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(m))), "@maxIntensityMilliamps", msg("VALIDATE_MSG_TDCS_INTENSITYMILLIAMPS_2", vec![n(ma), n(m)]));
            }
            session_duration(out, kind, l, session_s, "VALIDATE_MSG_GENERAL_SESSIONDURATION_6");
        }
        "vns_hrv" => {
            let l = &limits["vnsHrv"];
            let ma = f(p, "intensityMilliamps");
            let freq = f(p, "frequencyHz");
            if ma > hw::VNS_MAX_MILLIAMPS {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(hw::VNS_MAX_MILLIAMPS))), "hardware",
                    msg("VALIDATE_MSG_VNS_HRV_INTENSITYMILLIAMPS", vec![n(ma), n(hw::VNS_MAX_MILLIAMPS)]));
            }
            // No ceiling and no floor above zero: the 25 Hz and 1 Hz bounds were equivalence bounds and are removed
            // (OI-VNSCLIP-08, 2026-10-29 and 2026-10-30). Zero is DC, not a charge-balanced train, so it is refused.
            if freq <= 0.0 {
                out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", s(format!("{} Hz", num_string(freq))),
                    s("> 0 Hz".to_string()), "hardware",
                    msg("VALIDATE_MSG_VNS_HRV_FREQUENCYHZ", vec![n(freq), n(0.0)]));
            }
            if let Some(m) = lim(l, "maxIntensityMilliamps").filter(|m| ma > *m) {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(m))), "@maxIntensityMilliamps", msg("VALIDATE_MSG_VNS_HRV_INTENSITYMILLIAMPS_2", vec![n(ma), n(m)]));
            }
            if let Some(m) = lim(l, "maxFrequencyHz").filter(|m| freq > *m) {
                out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", s(format!("{} Hz", num_string(freq))),
                    s(format!("{} Hz", num_string(m))), "@maxFrequencyHz", msg("VALIDATE_MSG_VNS_HRV_FREQUENCYHZ_2", vec![n(freq), n(m)]));
            }
            session_duration(out, kind, l, session_s, "VALIDATE_MSG_GENERAL_SESSIONDURATION_5");
            let proto = p["hrvProtocol"].as_str().unwrap_or("");
            if l["allowedProtocols"].is_array() && !includes(&l["allowedProtocols"], proto) {
                out.push(Error, k, "hrvProtocol", "VALIDATE_PARAM_HRV_PROTOCOL", s(proto), s(join(&l["allowedProtocols"], "/")), "@allowedProtocols",
                    msg("VALIDATE_MSG_VNS_HRV_HRVPROTOCOL", vec![s(proto), s(join(&l["allowedProtocols"], ", "))]));
            }
            range_error(out, kind, p, "resonanceBreathingRate", "VALIDATE_PARAM_BREATHING_RATE",
                (hw::BREATHING_MIN_BPM, hw::BREATHING_MAX_BPM), "breaths/min", "VALIDATE_MSG_VNS_HRV_BREATHINGRATE");
            vns_study_parameters(p, out);
        }
        "audio_entrainment" => {
            let l = &limits["audioEntrainment"];
            let vol = f(p, "volumeDb");
            if let Some(m) = lim(l, "maxVolumeDb").filter(|m| vol > *m) {
                out.push(Error, k, "volumeDb", "VALIDATE_PARAM_VOLUME", s(format!("{} dB SPL", num_string(vol))),
                    s(format!("{} dB SPL", num_string(m))), "@maxVolumeDb", msg("VALIDATE_MSG_AUDIO_ENTRAINMENT_VOLUMEDB", vec![n(vol), n(m)]));
            }
            // REQ-AUDIO-25: the compiler refuses a binaural or isochronic tone above the bound, the carrier and the carrier
            // plus the beat or pulse rate, so the validator says so before the protocol is compiled and signed. The mode is
            // the compiler's: a binaural beat wins over an isochronic tone, and a noise block has no tone.
            if let Some(c) = p["carrierHz"].as_f64() {
                let beat = p["binauralBeatsHz"].as_f64().or_else(|| p["isochronicTonesHz"].as_f64());
                if let Some(b) = beat {
                    let highest = c.max(c + b);
                    if highest > hw::AUDIO_MAX_TONE_HZ + 1e-9 {
                        out.push(Error, k, "carrierHz", "VALIDATE_PARAM_AUDIO_TONE", s(format!("{} Hz", num_string(highest))),
                            s(format!("{} Hz", num_string(hw::AUDIO_MAX_TONE_HZ))), "hardware",
                            msg("VALIDATE_MSG_AUDIO_ENTRAINMENT_TONEHZ", vec![n(highest), n(hw::AUDIO_MAX_TONE_HZ)]));
                    }
                }
            }
            if let (Some(m), Some(b)) = (lim(l, "maxBinauralBeatsHz"), p["binauralBeatsHz"].as_f64()) {
                if b > m {
                    out.push(Error, k, "binauralBeatsHz", "VALIDATE_PARAM_BINAURAL_BEAT", s(format!("{} Hz", num_string(b))),
                        s(format!("{} Hz", num_string(m))), "@maxBinauralBeatsHz", msg("VALIDATE_MSG_AUDIO_ENTRAINMENT_BINAURALBEATSHZ", vec![n(b), n(m)]));
                }
            }
            // An isochronic tone names a pulse shape, or it is refused (the principal, 2026-12-01, `OI-AUDIOHW-19` (d)): no figure
            // of how the carrier is gated has a default, so a protocol that names none does not say what to play.
            if p["isochronicTonesHz"].as_f64().is_some() && p["binauralBeatsHz"].as_f64().is_none() && p["shape"].as_str().map_or(true, str::is_empty) {
                out.push(Error, k, "shape", "VALIDATE_PARAM_PULSE_SHAPE", s("none".to_string()), s("a named pulse shape".to_string()), "hardware",
                    msg("VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_REQUIRED", vec![]));
            }
            // An isochronic pulse rate of zero is no pulse at all, so it is refused (the principal, 2026-11-24,
            // OI-NPPS-AUDIO-01; np_npps_ref_001 `isochronic_hz`: "Above 0"). A binaural beat of 0 Hz is allowed.
            if let Some(b) = p["isochronicTonesHz"].as_f64().filter(|b| *b <= 0.0) {
                out.push(Error, k, "isochronicTonesHz", "VALIDATE_PARAM_ISOCHRONIC_TONE", s(format!("{} Hz", num_string(b))),
                    s("> 0 Hz".to_string()), "hardware", msg("VALIDATE_MSG_AUDIO_ENTRAINMENT_ISOCHRONICTONESHZ_2", vec![n(b), n(0.0)]));
            }
            if let (Some(m), Some(b)) = (lim(l, "maxIsochronicTonesHz"), p["isochronicTonesHz"].as_f64()) {
                if b > m {
                    out.push(Error, k, "isochronicTonesHz", "VALIDATE_PARAM_ISOCHRONIC_TONE", s(format!("{} Hz", num_string(b))),
                        s(format!("{} Hz", num_string(m))), "@maxIsochronicTonesHz", msg("VALIDATE_MSG_AUDIO_ENTRAINMENT_ISOCHRONICTONESHZ", vec![n(b), n(m)]));
                }
            }
        }
        "visual_stimulation" => {
            let l = &limits["visualStimulation"];
            let freq = f(p, "frequencyHz");
            let fs = s(format!("{} Hz", num_string(freq)));
            if freq > hw::VISUAL_MAX_HZ {
                out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", fs.clone(), s(format!("{} Hz", num_string(hw::VISUAL_MAX_HZ))), "hardware",
                    msg("VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ", vec![n(freq), n(hw::VISUAL_MAX_HZ)]));
            }
            // Photoparoxysmal zone (REQ-NPPS-14 (g); OI-NPPS-PHOTIC-01, the principal, 2026-11-30; edges OI-FWHUB-37 and
            // OI-FWHUB-38). The helmet refuses a protocol that drives the goggles photically inside the zone, at upload
            // (REQ-FWHUB-66) and again at the drive (REQ-FWHUB-65), so the validator gives the same rule as a hardware
            // error, never a warning: photic modes only (`binocular`, the hub's photic driving, and `irlt`, which the compiler refuses but
            // which is counted here so this check does not rest on that refusal; EMDR and retinal PBM do not drive at this
            // frequency, and EMDR's alternation is checked below), and the frequency rounded to whole
            // hertz as the compiler encodes it (`encode_visual`).
            let photic = matches!(p["mode"].as_str(), Some("binocular") | Some("irlt"));
            let whole = js_round(freq);
            if photic && whole >= hw::VISUAL_HIGH_RISK_MIN_HZ && whole <= hw::VISUAL_HIGH_RISK_MAX_HZ {
                let (lo, hi) = (n(hw::VISUAL_HIGH_RISK_MIN_HZ), n(hw::VISUAL_HIGH_RISK_MAX_HZ));
                if HUB_PPX_EVIDENCE_IS_NONE {
                    out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", fs.clone(),
                        msg("VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_3_ARG1", vec![lo.clone(), hi.clone()]), "hardware",
                        msg("VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_3", vec![n(freq), lo, hi]));
                } else if l["blockHighRiskRange"].as_bool() == Some(true) {
                    // Once validated evidence lets a helmet permit the zone, the clinician limit is the per-person refusal
                    // of it (the principal, 2026-11-30). Unreachable while the hub ships evidence NONE.
                    out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", fs.clone(),
                        msg("VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_2_ARG1", vec![lo.clone(), hi.clone()]), "@blockHighRiskRange",
                        msg("VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_2", vec![n(freq), lo, hi]));
                }
            }
            // EMDR alternation in the zone (REQ-NPPS-14 (h); NP-FW-HUB-001 REQ-FWHUB-65 (b), the principal, 2026-12-07,
            // OI-FWHUB-41). The cadence is one full left-right cycle per period, so each lens flashes once a cycle and the
            // field sees two flashes a cycle; each eye's flash reaches both hemispheres, so the rate counted is the field's.
            // Computed from the cadence byte as the compiler encodes it (`encode_visual`: tenths of a hertz, rounded), and
            // refused as the helmet refuses it: a field rate from the zone's lower edge to its upper, inclusive.
            if p["mode"].as_str() == Some("emdr") {
                if let Some(cad) = p["emdrCadenceHz"].as_f64().filter(|c| c.is_finite() && *c > 0.0) {
                    let field_dhz = 2.0 * js_round(cad * 10.0);
                    if field_dhz >= 10.0 * hw::VISUAL_HIGH_RISK_MIN_HZ && field_dhz <= 10.0 * hw::VISUAL_HIGH_RISK_MAX_HZ {
                        let (lo, hi) = (n(hw::VISUAL_HIGH_RISK_MIN_HZ), n(hw::VISUAL_HIGH_RISK_MAX_HZ));
                        let under = n(hw::VISUAL_HIGH_RISK_MIN_HZ / 2.0);
                        let args = vec![n(cad), n(field_dhz / 10.0), lo, hi, under.clone()];
                        let cs = s(format!("{} Hz", num_string(cad)));
                        if HUB_PPX_EVIDENCE_IS_NONE {
                            out.push(Error, k, "emdrCadenceHz", "VALIDATE_PARAM_EMDR_CADENCE", cs,
                                msg("VALIDATE_MSG_VISUAL_STIMULATION_EMDR_ZONE_ARG1", vec![under]), "hardware",
                                msg("VALIDATE_MSG_VISUAL_STIMULATION_EMDR_ZONE", args));
                        } else if l["blockHighRiskRange"].as_bool() == Some(true) {
                            // As for photic driving: once validated evidence lets a helmet permit the zone, the clinician
                            // limit is the per-person refusal of it. Unreachable while the hub ships evidence NONE.
                            out.push(Error, k, "emdrCadenceHz", "VALIDATE_PARAM_EMDR_CADENCE", cs,
                                msg("VALIDATE_MSG_VISUAL_STIMULATION_EMDR_ZONE_ARG1", vec![under]), "@blockHighRiskRange",
                                msg("VALIDATE_MSG_VISUAL_STIMULATION_EMDR_ZONE", args));
                        }
                    }
                }
            }
            if let Some(m) = lim(l, "maxFrequencyHz").filter(|m| freq > *m) {
                out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", fs.clone(), s(format!("{} Hz", num_string(m))), "@maxFrequencyHz",
                    msg("VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_4", vec![n(freq), n(m)]));
            }
            if let Some(m) = lim(l, "minFrequencyHz").filter(|m| freq < *m) {
                out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", fs, s(format!("≥{} Hz", num_string(m))), "@minFrequencyHz",
                    msg("VALIDATE_MSG_VISUAL_STIMULATION_FREQUENCYHZ_5", vec![n(freq), n(m)]));
            }
            let mode = p["mode"].as_str().unwrap_or("");
            if l["allowedModes"].is_array() && !includes(&l["allowedModes"], mode) {
                out.push(Error, k, "mode", "VALIDATE_PARAM_MODE", s(mode), s(join(&l["allowedModes"], "/")), "@allowedModes",
                    msg("VALIDATE_MSG_VISUAL_STIMULATION_MODE", vec![s(mode), s(join(&l["allowedModes"], ", "))]));
            }
            // Invisible Retinal Light Therapy is refused by the compiler until RISK-03 Q-13 clears it (REQ-NPPS-35 (a)). The validator
            // gives the same rule as a hardware error (REQ-NPPS-35 (c)), so the protocol menu shows the protocol red before any
            // upload (NP-SW-001 SWR-TC-05 (a)), not green until the compiler refuses it.
            if mode == "irlt" || p["enableIrlt"].as_bool() == Some(true) {
                out.push(Error, k, "mode", "VALIDATE_PARAM_MODE", s(mode), s("RISK-03 Q-13"), "hardware",
                    msg("VALIDATE_MSG_VISUAL_STIMULATION_IRLT", vec![]));
            }
        }
        // No dedicated hardware limits for qEEG beyond electrode safety, and no dosage limits are defined.
        "qeeg_21ch" => {}
        "tms" => {
            let l = &limits["tms"];
            let pct = f(p, "intensityPercentMT");
            let pulses = f(p, "pulseCount");
            if let Some(m) = lim(l, "maxIntensityPercentMT").filter(|m| pct > *m) {
                out.push(Error, k, "intensityPercentMT", "VALIDATE_PARAM_INTENSITY", s(format!("{}% MT", num_string(pct))),
                    s(format!("{}% MT", num_string(m))), "@maxIntensityPercentMT", msg("VALIDATE_MSG_TMS_INTENSITYPERCENTMT", vec![n(pct), n(m)]));
            }
            if let Some(m) = lim(l, "maxPulsesPerSession").filter(|m| pulses > *m) {
                out.push(Error, k, "pulseCount", "VALIDATE_PARAM_PULSES", s(num_string(pulses)), s(num_string(m)), "@maxPulsesPerSession",
                    msg("VALIDATE_MSG_TMS_PULSECOUNT", vec![n(pulses), n(m)]));
            }
            let proto = p["tmsProtocol"].as_str().unwrap_or("");
            if l["allowedProtocols"].is_array() && !includes(&l["allowedProtocols"], proto) {
                out.push(Error, k, "tmsProtocol", "VALIDATE_PARAM_PROTOCOL", s(proto), s(join(&l["allowedProtocols"], "/")), "@allowedProtocols",
                    msg("VALIDATE_MSG_TMS_TMSPROTOCOL", vec![s(proto), s(join(&l["allowedProtocols"], ", "))]));
            }
            let target = p["target"].as_str().unwrap_or("");
            if l["allowedTargets"].is_array() && !includes(&l["allowedTargets"], target) {
                out.push(Error, k, "target", "VALIDATE_PARAM_TARGET", s(target), s(join(&l["allowedTargets"], "/")), "@allowedTargets",
                    msg("VALIDATE_MSG_TMS_TARGET", vec![s(target), s(join(&l["allowedTargets"], ", "))]));
            }
            if pct > threshold::TMS_HIGH_INTENSITY_PERCENT_MT as f64 {
                out.push(Warning, k, "intensityPercentMT", "VALIDATE_PARAM_INTENSITY_MT", s(format!("{}% MT", num_string(pct))), s(format!("≤{}% MT", threshold::TMS_HIGH_INTENSITY_PERCENT_MT)), "hardware",
                    msg("VALIDATE_MSG_GENERAL_INTENSITYPERCENTMT", vec![n(pct)]));
            }
        }
        "pbm_deep_1170nm" => {
            let l = &limits["pbmDeep1170nm"];
            let i = f(p, "intensityMWcm2");
            let duty = f(p, "dutyCyclePercent");
            if i > hw::PBM_DEEP_MAX_MW_CM2 {
                out.push(Error, k, "intensityMWcm2", "VALIDATE_PARAM_INTENSITY", s(format!("{} mW/cm²", num_string(i.trunc()))),
                    s(format!("{} mW/cm²", num_string(hw::PBM_DEEP_MAX_MW_CM2))), "hardware",
                    msg("VALIDATE_MSG_GENERAL_INTENSITYMWCM2_2", vec![n(i.trunc()), n(hw::PBM_DEEP_MAX_MW_CM2)]));
            }
            continuous_wave(out, kind, p);
            if let Some(m) = lim(l, "maxIntensityMWcm2").filter(|m| i > *m) {
                out.push(Error, k, "intensityMWcm2", "VALIDATE_PARAM_INTENSITY", s(format!("{} mW/cm²", num_string(i))),
                    s(format!("{} mW/cm²", num_string(m))), "@maxIntensityMWcm2", msg("VALIDATE_MSG_PBM_DEEP_1170NM_INTENSITYMWCM2", vec![n(i), n(m)]));
            }
            if duty > hw::PBM_DUTY_CYCLE_MAX_PERCENT {
                out.push(Error, k, "dutyCyclePercent", "VALIDATE_PARAM_DUTY_CYCLE", s(format!("{}%", num_string(duty))),
                    s(format!("{}%", num_string(hw::PBM_DUTY_CYCLE_MAX_PERCENT))), "hardware",
                    msg("VALIDATE_MSG_PBM_DEEP_1170NM_DUTYCYCLEPERCENT", vec![n(duty), n(hw::PBM_DUTY_CYCLE_MAX_PERCENT)]));
            }
            session_duration(out, kind, l, session_s, "VALIDATE_MSG_GENERAL_SESSIONDURATION_4");
        }
        "clinical_tacs" => {
            let l = &limits["clinicalTacs"];
            let ma = f(p, "intensityMilliamps");
            let ch = f(p, "channelCount");
            if ma > hw::CLINICAL_TACS_MAX_MILLIAMPS {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(hw::CLINICAL_TACS_MAX_MILLIAMPS))), "hardware",
                    msg("VALIDATE_MSG_CLINICAL_TACS_INTENSITYMILLIAMPS", vec![n(ma), n(hw::CLINICAL_TACS_MAX_MILLIAMPS)]));
            }
            // OI-TACS-01: an out-of-range count is an error, not a quiet reduction: a clinician who authored 24
            // gets told, not obeyed in part. The driver's channel count is the target helmet's profile's (OI-HWPROF-01 (3)).
            let max_ch = profile.CLINICAL_TACS_MAX_CHANNELS;
            if ch > max_ch || ch < 1.0 {
                out.push(Error, k, "channelCount", "VALIDATE_PARAM_CHANNEL_COUNT", s(num_string(ch)),
                    s(format!("1–{}", num_string(max_ch))), "hardware",
                    msg("VALIDATE_MSG_CLINICAL_TACS_CHANNELCOUNT", vec![n(ch), n(max_ch)]));
            }
            if let Some(m) = lim(l, "maxIntensityMilliamps").filter(|m| ma > *m) {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(m))), "@maxIntensityMilliamps", msg("VALIDATE_MSG_CLINICAL_TACS_INTENSITYMILLIAMPS_2", vec![n(ma), n(m)]));
            }
            session_duration(out, kind, l, session_s, "VALIDATE_MSG_GENERAL_SESSIONDURATION_3");
        }
        "hd_tdcs" => {
            let l = &limits["hdTdcs"];
            let ma = f(p, "intensityMilliamps");
            if ma > hw::HD_TDCS_MAX_MILLIAMPS_PER_ELECTRODE {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(hw::HD_TDCS_MAX_MILLIAMPS_PER_ELECTRODE))), "hardware",
                    msg("VALIDATE_MSG_HD_TDCS_INTENSITYMILLIAMPS", vec![n(ma), n(hw::HD_TDCS_MAX_MILLIAMPS_PER_ELECTRODE)]));
            }
            if let Some(m) = lim(l, "maxIntensityMilliamps").filter(|m| ma > *m) {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(m))), "@maxIntensityMilliamps", msg("VALIDATE_MSG_HD_TDCS_INTENSITYMILLIAMPS_2", vec![n(ma), n(m)]));
            }
            session_duration(out, kind, l, session_s, "VALIDATE_MSG_GENERAL_SESSIONDURATION_2");
            let montage = p["montage"].as_str().unwrap_or("");
            if l["allowedMontages"].is_array() && !includes(&l["allowedMontages"], montage) {
                out.push(Error, k, "montage", "VALIDATE_PARAM_MONTAGE", s(montage), s(join(&l["allowedMontages"], "/")), "@allowedMontages",
                    msg("VALIDATE_MSG_HD_TDCS_MONTAGE", vec![s(montage), s(join(&l["allowedMontages"], ", "))]));
            }
        }
        "cervical_vns" => {
            let l = &limits["cervicalVns"];
            let ma = f(p, "intensityMilliamps");
            let freq = f(p, "frequencyHz");
            // The cardiac interlock is always active at firmware level.
            if ma > hw::CERVICAL_VNS_MAX_MILLIAMPS {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(hw::CERVICAL_VNS_MAX_MILLIAMPS))), "hardware",
                    msg("VALIDATE_MSG_CERVICAL_VNS_INTENSITYMILLIAMPS", vec![n(ma), n(hw::CERVICAL_VNS_MAX_MILLIAMPS)]));
            }
            if let Some(m) = lim(l, "maxIntensityMilliamps").filter(|m| ma > *m) {
                out.push(Error, k, "intensityMilliamps", "VALIDATE_PARAM_INTENSITY", s(format!("{} mA", num_string(ma))),
                    s(format!("{} mA", num_string(m))), "@maxIntensityMilliamps", msg("VALIDATE_MSG_CERVICAL_VNS_INTENSITYMILLIAMPS_2", vec![n(ma), n(m)]));
            }
            if freq < hw::CERVICAL_VNS_MIN_HZ || freq > hw::CERVICAL_VNS_MAX_HZ {
                out.push(Error, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", s(fmt_hz(freq)),
                    s(format!("{}–{}", fmt_hz(hw::CERVICAL_VNS_MIN_HZ), fmt_hz(hw::CERVICAL_VNS_MAX_HZ))), "hardware",
                    msg("VALIDATE_MSG_GENERAL_FREQUENCYHZ_2", vec![s(fmt_hz(freq)), n(hw::CERVICAL_VNS_MIN_HZ), n(hw::CERVICAL_VNS_MAX_HZ)]));
            }
            session_duration(out, kind, l, session_s, "VALIDATE_MSG_GENERAL_SESSIONDURATION");
            // Always say so: the interlock is the safety MCU's and no limit set can lift it.
            out.push(Warning, k, "cardiacInterlock", "VALIDATE_PARAM_CARDIAC_INTERLOCK", msg("VALIDATE_ACTUAL_ALWAYS_ON", vec![]),
                msg("VALIDATE_LIMIT_NON_OVERRIDABLE", vec![]), "hardware", msg("VALIDATE_MSG_GENERAL_CARDIACINTERLOCK", vec![]));
        }
        "vibrotactile_40hz" => {
            let l = &limits["vibrotactile40hz"];
            let g = f(p, "intensityG");
            if g > hw::VIBROTACTILE_MAX_G || g < hw::VIBROTACTILE_MIN_G {
                out.push(Error, k, "intensityG", "VALIDATE_PARAM_INTENSITY", s(format!("{} G", num_string(g))),
                    s(format!("{}–{} G", num_string(hw::VIBROTACTILE_MIN_G), num_string(hw::VIBROTACTILE_MAX_G))), "hardware",
                    msg("VALIDATE_MSG_VIBROTACTILE_40HZ_INTENSITYG", vec![n(g), n(hw::VIBROTACTILE_MIN_G), n(hw::VIBROTACTILE_MAX_G)]));
            }
            // The compiler always asks the pad for 40 Hz; a model that states another frequency is told that it is not
            // used. A `.npps` file cannot state one, so this only fires for a model built in an editor.
            if let Some(freq) = p["frequencyHz"].as_f64().filter(|x| (x - hw::VIBROTACTILE_FREQUENCY_HZ).abs() > hw::VIBROTACTILE_FREQ_TOLERANCE_HZ) {
                out.push(Warning, k, "frequencyHz", "VALIDATE_PARAM_FREQUENCY", s(fmt_hz(freq)),
                    s(format!("{} Hz ±{} Hz", num_string(hw::VIBROTACTILE_FREQUENCY_HZ), num_string(hw::VIBROTACTILE_FREQ_TOLERANCE_HZ))), "hardware",
                    msg("VALIDATE_MSG_GENERAL_FREQUENCYHZ", vec![s(fmt_hz(freq))]));
            }
            if let Some(m) = lim(l, "maxIntensityG").filter(|m| g > *m) {
                out.push(Error, k, "intensityG", "VALIDATE_PARAM_INTENSITY", s(format!("{} G", num_string(g))),
                    s(format!("{} G", num_string(m))), "@maxIntensityG", msg("VALIDATE_MSG_VIBROTACTILE_40HZ_INTENSITYG_2", vec![n(g), n(m)]));
            }
        }
        _ => {}
    }
}

// ─── Protocol ──────────────────────────────────────────────────────────────────

/// The locale key of a modality's display name, as `MODALITY_<ID>_NAME` (CLAUDE.md §17).
/// A named pulse shape is a defined one, with the figures the protocol pinned, and its edges fit at this rate (`REQ-NPPS-36`).
/// Refused, never reshaped: a ramp is not shortened to fit. Not checked when the caller supplied no shapes.
fn pulse_shape_reference(out: &mut Issues, kind: &str, p: &Value, shapes: Option<&Value>) {
    use Sev::Error;
    let Some(name) = p["shape"].as_str().filter(|n| !n.is_empty()) else { return };
    // A shape the caller supplies, else one the library ships: the same resolution the compiler makes.
    match crate::pulse_shape::resolve(name, shapes) {
        None => out.push(Error, Some(kind), "shape", "VALIDATE_PARAM_PULSE_SHAPE", s(name.to_string()), s("a defined pulse shape".to_string()),
            "hardware", msg("VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_UNDEFINED", vec![s(name.to_string())])),
        Some(shape) => {
            if let (Some(want), Ok(have)) = (p["shapeHash"].as_str(), crate::pulse_shape::content_hash(&shape)) {
                if want != have {
                    out.push(Error, Some(kind), "shapeHash", "VALIDATE_PARAM_PULSE_SHAPE", s(want.to_string()), s(have),
                        "hardware", msg("VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_EDITED", vec![s(name.to_string())]));
                }
            }
            if let (Some(ramp), Some(rate)) = (shape["rampMs"].as_f64(), p["isochronicTonesHz"].as_f64().filter(|r| *r > 0.0)) {
                if !crate::pulse_shape::ramp_fits(&shape, rate) {
                    out.push(Error, Some(kind), "shape", "VALIDATE_PARAM_PULSE_SHAPE", s(format!("{} ms", num_string(ramp))),
                        s("at most half the on-time".to_string()), "hardware",
                        msg("VALIDATE_MSG_AUDIO_ENTRAINMENT_SHAPE_RAMP", vec![s(name.to_string()), n(ramp), n(rate)]));
                }
            }
        }
    }
}

fn modality_name_key(kind: &str) -> String {
    format!("MODALITY_{}_NAME", kind.to_ascii_uppercase())
}

/// What a validation may be told beyond the protocol and the resolved limits. No `Default`: a validation always names the
/// hardware profile it checks against, so there is no silent fallback to some version.
pub struct Context<'a> {
    /// Zone name → its socket ids (the namespace, as the compiler takes it). When present, a PBM block that
    /// names a zone the namespace lacks, or names only empty zones, is an error; when absent that is not checked.
    pub zones: Option<&'a Value>,
    /// Where each configured limit came from, as `{"<modalityProperty>": {"<limitField>": "global"|"helmet"|"individual"}}`
    /// (`NPLimitSourceMap` of the retired SwiftUI app). A limit with no entry takes the resolved set's own `level`.
    pub limit_sources: Option<&'a Value>,
    /// The pulse shapes of the namespace, as the parser gives them (`OI-AUDIOHW-19`). When present, an audio block that names a
    /// shape the list lacks, names it by a hash the shape no longer has, or whose edge ramp does not fit at its pulse rate, is an
    /// error; when absent a named shape is not looked up.
    pub pulse_shapes: Option<&'a Value>,
    /// The hardware profile of the target helmet (`hardware/profiles/hw-v<N>.json`): the pad areas the charge checks divide
    /// by. A protocol states none of them.
    pub profile: &'static HardwareProfile,
}

/// The tier a configured limit is attributed to: its entry in the source map, else the resolved set's level.
fn dosage_source(ctx: &Context, limits: &Value, modality: &str, field: &str) -> String {
    let named = ctx
        .limit_sources
        .and_then(|m| m[crate::parser::blocks::camel_modality(modality)][field].as_str())
        .filter(|t| matches!(*t, "global" | "helmet" | "individual"));
    named.or_else(|| limits["level"].as_str().filter(|t| matches!(*t, "global" | "helmet" | "individual"))).unwrap_or("global").to_string()
}

/// A PBM block's named zones against the namespace: the first the namespace lacks, or none resolving to a socket.
fn zone_target(out: &mut Issues, params: &Value, zones: &Value) {
    if params["zones"] == "clinician_selected" {
        return; // unresolvable by design until the operator picks sockets at session start
    }
    let refs: Vec<&str> = params["zoneRefs"].as_array().map(|a| a.iter().filter_map(Value::as_str).collect()).unwrap_or_default();
    let display = refs.join(", ");
    if let Some(unknown) = refs.iter().find(|z| zones[**z].is_null()) {
        out.push(Sev::Error, Some("pbm_transcranial"), "target", "VALIDATE_PARAM_TARGET_ZONES", s(display), msg("VALIDATE_LIMIT_NAMED_ZONE", vec![]), "hardware",
            msg("SOCKET_ERR_UNKNOWN_ZONE", vec![s(*unknown)]));
        return;
    }
    let any = refs.iter().any(|z| zones[*z].as_array().map_or(false, |a| !a.is_empty()));
    if !any {
        out.push(Sev::Error, Some("pbm_transcranial"), "target", "VALIDATE_PARAM_TARGET_ZONES", s(display.clone()), msg("VALIDATE_LIMIT_ONE_SOCKET", vec![]), "hardware",
            msg("VALIDATE_MSG_GENERAL_TARGET_2", vec![s(display)]));
    }
}

fn protocol(def: &Value, limits: &Value, ctx: &Context) -> Vec<Value> {
    use Sev::{Error, Warning};
    let mut out = Issues(Vec::new());
    let enabled: Vec<&Value> = def["modalities"].as_array().map(|a| a.iter().filter(|m| m["enabled"] != false).collect()).unwrap_or_default();
    let kind_of = |m: &Value| m["type"].as_str().unwrap_or("").to_string();

    if enabled.is_empty() {
        out.push(Error, None, "modalities", "VALIDATE_PARAM_MODALITIES", s("0"), s("≥1"), "hardware", msg("VALIDATE_MSG_GENERAL_MODALITIES", vec![]));
    }

    let timing = &def["timingMode"];
    let duration = if timing["type"] == "duration" { timing["seconds"].as_f64() } else { None };
    // The run time of the whole session, as the compiler will carry it (interval-count sessions included).
    let session_s = crate::compiler::session_run_ms(def).map(|ms| ms / 1000.0);
    if let Some(dur) = duration {
        if dur <= 0.0 {
            // A zero or negative duration is nonsensical (ISC-47): an error, where a short one is only a warning.
            out.push(Error, None, "duration", "VALIDATE_PARAM_DURATION", s(format!("{}s", num_string(dur))), s("> 0s"), "hardware",
                msg("VALIDATE_MSG_GENERAL_DURATION_3", vec![]));
        } else if dur < threshold::SESSION_SHORT_WARNING_SECONDS as f64 {
            out.push(Warning, None, "duration", "VALIDATE_PARAM_DURATION", s(format!("{}s", num_string(dur))), s(format!("{}s", threshold::SESSION_SHORT_WARNING_SECONDS)), "hardware",
                msg("VALIDATE_MSG_GENERAL_DURATION", vec![]));
        }
        // A session with a non-audio block that is past the boundary is a caution to acknowledge instead (`SWR-SS-02`,
        // the zone loop below). The advisory stays for what that rule leaves out: a session of audio alone.
        let acknowledged_instead = enabled.iter().any(|m| kind_of(m) != crate::zones::AUDIO_KIND);
        if dur > threshold::SESSION_LONG_WARNING_SECONDS as f64 && !acknowledged_instead {
            out.push(Warning, None, "duration", "VALIDATE_PARAM_DURATION", s(format!("{}m", num_string((dur / 60.0).floor()))), s(format!("{}m", threshold::SESSION_LONG_WARNING_SECONDS / 60)), "hardware",
                msg("VALIDATE_MSG_GENERAL_DURATION_2", vec![]));
        }
    }

    // The course a protocol is delivered over is metadata, but a count that is not a positive whole number is a typo.
    for (key, param) in [("sessionsPerWeek", "VALIDATE_PARAM_SESSIONS_PER_WEEK"), ("courseWeeks", "VALIDATE_PARAM_COURSE_WEEKS")] {
        if let Some(x) = def[key].as_f64().filter(|x| !(*x >= 1.0 && x.fract() == 0.0)) {
            out.push(Error, None, key, param, s(num_string(x)), s("≥ 1"), "hardware",
                msg("VALIDATE_MSG_GENERAL_POSITIVE_WHOLE", vec![msg(param, vec![]), n(x)]));
        }
    }

    // DC per-session charge density (OI-CHARGE-04, OI-CHARGE-05). It is PER ELECTRODE: the full session
    // current passes through each electrode of a pair, so the denominator is one electrode's area, not the
    // sum. `I(mA) × t(s) / A(cm²)` is mC/cm², and the check is `>=` because the safety MCU trips at `>=`
    // (np_charge_monitor.c), so a protocol landing exactly on the ceiling would be cut by the enforcer.
    if let Some(dur) = duration.filter(|d| *d > 0.0) {
        for m in &enabled {
            if kind_of(m) != "tdcs" {
                continue;
            }
            let area = ctx.profile.TES_PAD_AREA_CM2;
            let density = (f(&m["params"], "intensityMilliamps") * dur) / area;
            if density >= hw::TDCS_MAX_SESSION_CHARGE_DENSITY_MC_CM2 {
                out.push(Error, Some("tdcs"), "chargeDensityMCcm2", "VALIDATE_PARAM_CHARGE_DENSITY",
                    s(format!("{} mC/cm²", fixed1(density))), s(format!("{} mC/cm²", num_string(hw::TDCS_MAX_SESSION_CHARGE_DENSITY_MC_CM2))), "hardware",
                    msg("VALIDATE_MSG_TDCS_CHARGEDENSITY", vec![s(fixed1(density)), n(hw::TDCS_MAX_SESSION_CHARGE_DENSITY_MC_CM2)]));
            }
        }
    }

    // Pulsed / AC per-phase charge density (OI-CHARGE-05 (b)). BES/tACS, VNS, cervical VNS and clinical tACS
    // are charge-balanced biphasic, so what has a damage threshold is charge PER PHASE, which is what the
    // safety MCU enforces. The phase is the half-period of a periodic waveform and the pulse width of a pulse
    // train; VNS and cervical VNS author no pulse width, so the firmware's own 250 µs default is used.
    {
        // A sinusoid delivers 2/π of a rectangular phase of the same duration and peak; the safety MCU applies
        // the same factor, and omitting it would make the app 57 % stricter than the enforcer at 0.5 Hz.
        let sine_phase_factor = 2.0 / std::f64::consts::PI;
        for m in &enabled {
            let kind = kind_of(m);
            let p = &m["params"];
            let half_period = |hz: f64| if hz > 0.0 { 1.0 / (2.0 * hz) } else { 0.0 };
            let (amplitude, phase, area, waveform) = match kind.as_str() {
                "bes_tacs" => (f(p, "intensityMilliamps"), half_period(f(p, "frequencyHz")), ctx.profile.TES_PAD_AREA_CM2, p["waveform"].as_str().unwrap_or("")),
                "clinical_tacs" => (f(p, "intensityMilliamps"), half_period(f(p, "frequencyHz")), ctx.profile.TES_PAD_AREA_CM2, p["waveform"].as_str().unwrap_or("")),
                // The phase is the authored pulse width when there is one (it travels in the descriptor and the safety MCU declares
                // it), and the firmware's own default when there is none.
                "vns_hrv" => {
                    let width = p["pulseWidthUs"].as_f64().filter(|w| w.is_finite() && *w > 0.0).map_or(hw::VNS_DEFAULT_PULSE_WIDTH_SECONDS, |us| us * 1e-6);
                    (f(p, "intensityMilliamps"), width, ctx.profile.VNS_ELECTRODE_AREA_CM2, "square")
                }
                "cervical_vns" => (f(p, "intensityMilliamps"), hw::VNS_DEFAULT_PULSE_WIDTH_SECONDS, ctx.profile.CERVICAL_VNS_ELECTRODE_AREA_CM2, "square"),
                _ => continue,
            };
            if !(amplitude > 0.0) || !(phase > 0.0) || !(area > 0.0) {
                continue;
            }
            // mA × s = mC; × 1000 → µC.
            let rectangular = amplitude * phase * 1000.0;
            let phase_uc = if waveform == "sinusoidal" { rectangular * sine_phase_factor } else { rectangular };
            let density = phase_uc / area;
            // `>=`, matching the safety MCU's comparator exactly.
            if density >= hw::PULSED_MAX_PHASE_CHARGE_DENSITY_UC_CM2 {
                out.push(Error, Some(&kind), "phaseChargeDensityUCcm2", "VALIDATE_PARAM_PHASE_CHARGE_DENSITY",
                    s(format!("{} µC/cm²", fixed1(density))), s(format!("{} µC/cm²", num_string(hw::PULSED_MAX_PHASE_CHARGE_DENSITY_UC_CM2))), "hardware",
                    msg("VALIDATE_MSG_PULSED_PHASECHARGE", vec![msg(&modality_name_key(&kind), vec![]), s(fixed1(density)), n(hw::PULSED_MAX_PHASE_CHARGE_DENSITY_UC_CM2)]));
            }
        }
    }

    // An rTMS block's pulses against the time it runs (REQ-NPPS-70), measured as the compiler measures it (`rtms_overfull`,
    // which says why and how), and refused by the compiler too. A frequency or count the descriptor cannot carry is refused by
    // the compiler with its own message.
    for m in &enabled {
        let Some(o) = crate::compiler::rtms_overfull(def, m) else { continue };
        let (need, run) = o.shown_seconds();
        out.push(Error, Some("tms"), "pulseCount", "VALIDATE_PARAM_PULSES", s(num_string(o.pulses)), s(num_string(o.fit)), "hardware",
            msg("VALIDATE_MSG_TMS_PULSES_TIME", vec![n(o.pulses), n(o.mhz / 1000.0), s(fmt_seconds(need)), s(fmt_seconds(run)), n(o.fit)]));
    }

    // The zone model (docs/reference/safety-zones.md): an axis in its caution band is a warning the author must
    // acknowledge before the compiler will sign it, and an axis past a danger boundary is an error. The danger on charge
    // per phase and on session charge is reported above as the hardware ceiling it is, so it is not repeated.
    for b in crate::zones::evaluate(def, ctx.profile) {
        for a in &b.axes {
            let shown = |x: f64| s(format!("{}{}{}", fixed2(x), if a.unit.is_empty() { "" } else { " " }, a.unit));
            match a.zone() {
                // The session-length caution names the level and the amount over it, and says no health limit is defined.
                crate::zones::Zone::Caution if a.id == crate::zones::SESSION_DURATION_AXIS => out.push(Warning, Some(&b.kind), a.id, "VALIDATE_PARAM_ZONE", shown(a.value), shown(a.caution), "hardware",
                    msg("VALIDATE_MSG_LONG_SESSION_CAUTION", vec![shown(a.value), shown(a.caution), shown(a.value - a.caution), s(b.ack_id(a))])),
                crate::zones::Zone::Caution => out.push(Warning, Some(&b.kind), a.id, "VALIDATE_PARAM_ZONE", shown(a.value), shown(a.caution), "hardware",
                    msg("VALIDATE_MSG_ZONE_CAUTION", vec![msg(&modality_name_key(&b.kind), vec![]), msg(a.name_key, vec![]), shown(a.value), shown(a.caution), s(b.ack_id(a))])),
                crate::zones::Zone::Danger if !a.danger_is_hardware_ceiling() => {
                    let limit = a.danger.unwrap_or(f64::NAN);
                    out.push(Error, Some(&b.kind), a.id, "VALIDATE_PARAM_ZONE", shown(a.value), shown(limit), "hardware",
                        msg("VALIDATE_MSG_ZONE_DANGER", vec![msg(&modality_name_key(&b.kind), vec![]), msg(a.name_key, vec![]), shown(a.value), shown(limit)]));
                }
                _ => {}
            }
        }
    }

    // Cross-modality checks.
    let has = |t: &str| enabled.iter().any(|m| kind_of(m) == t);
    let (bes, tdcs, tms, clin) = (has("bes_tacs"), has("tdcs"), has("tms"), has("clinical_tacs"));
    if bes && tdcs {
        out.push(Warning, None, "cross_modality", "VALIDATE_PARAM_CROSS_MODALITY", s("BES + tDCS"), s("Separate electrode paths"), "hardware",
            msg("VALIDATE_MSG_GENERAL_CROSS_MODALITY", vec![]));
    }
    if tms && (bes || tdcs || clin) {
        out.push(Warning, None, "cross_modality_tms", "VALIDATE_PARAM_CROSS_MODALITY", s("TMS + electrical stim"), s("Sequential recommended"), "hardware",
            msg("VALIDATE_MSG_GENERAL_CROSS_MODALITY_TMS", vec![]));
    }

    for m in &enabled {
        let kind = kind_of(m);
        if let (Some(zones), "pbm_transcranial") = (ctx.zones, kind.as_str()) {
            zone_target(&mut out, &m["params"], zones);
        }
        if kind == "audio_entrainment" {
            pulse_shape_reference(&mut out, &kind, &m["params"], ctx.pulse_shapes);
        }
        modality(&kind, &m["params"], session_s, duration, limits, ctx.profile, &mut out);
    }
    // A configured limit is attributed to a tier now that the modality it belongs to is known.
    for i in &mut out.0 {
        if let Some(field) = i["limitSource"].as_str().and_then(|t| t.strip_prefix('@')).map(str::to_string) {
            let modality = i["modality"].as_str().unwrap_or("").to_string();
            i["limitSource"] = json!(dosage_source(ctx, limits, &modality, &field));
        }
    }
    out.0
}

/// Validate one entry against the resolved limits. `all_protocols` is the library a composite's layers
/// resolve against; `None` skips layer-reference checks, as the web does when it has no library to offer.
/// The one issue a validation for a helmet of hardware version `version` returns when no hardware profile defines that
/// version (`hardware/profiles/hw-v<N>.json`): the pad areas and full-scale figures every check divides by are unknown, so
/// the protocol is refused rather than checked against another version's figures (`REQ-NPPS-05`).
pub fn no_profile_issues(version: u8) -> Vec<Value> {
    let mut out = Issues(Vec::new());
    out.push(Sev::Error, None, "hardwareVersion", "VALIDATE_PARAM_HARDWARE_VERSION", s(version.to_string()), s("—"), "hardware",
        msg("VALIDATE_MSG_NO_HARDWARE_PROFILE", vec![n(f64::from(version))]));
    out.0
}

pub fn validate_entry(entry: &Value, limits: &Value, all_protocols: Option<&[Value]>, ctx: &Context) -> Vec<Value> {
    use Sev::{Error, Warning};
    if entry["kind"] == "single" {
        return protocol(&entry["protocol"], limits, ctx);
    }
    if entry["kind"] != "composite" {
        return Vec::new();
    }
    let c = &entry["composite"];
    let mut out = Issues(Vec::new());
    let layers = c["layers"].as_array().cloned().unwrap_or_default();
    if layers.is_empty() {
        out.push(Error, None, "layers", "VALIDATE_PARAM_LAYERS", s("0"), s("≥1"), "hardware", msg("VALIDATE_MSG_GENERAL_LAYERS", vec![]));
    }
    // The composite's members, when the caller offers the library, and the plan the compiler builds from them. A composite the
    // plan cannot place is refused by the compiler with its own message, and nothing below is measured on a plan.
    let members: Option<Map<String, Value>> = all_protocols.map(|all| {
        let mut members = Map::new();
        for layer in &layers {
            let name = layer["protocolName"].as_str().unwrap_or("");
            if let Some(p) = all.iter().find(|p| p["kind"] == "single" && p["protocol"]["name"].as_str() == Some(name)) {
                members.entry(name.to_string()).or_insert_with(|| p["protocol"].clone());
            }
        }
        members
    });
    let planned = members.as_ref().and_then(|m| crate::composite::plan(c, m).ok());
    for layer in &layers {
        let name = layer["protocolName"].as_str().unwrap_or("");
        let found = all_protocols.and_then(|all| all.iter().find(|p| p["kind"] == "single" && p["protocol"]["name"].as_str() == Some(name)));
        match (found, all_protocols) {
            (None, Some(_)) => out.push(Error, None, "layer_ref", "VALIDATE_PARAM_LAYER_REFERENCE", s(name), s("Known protocol"), "hardware",
                msg("VALIDATE_MSG_GENERAL_LAYER_REF", vec![s(name)])),
            (Some(p), _) => {
                // A layer runs its protocol as if it lasted the layer's length (REQ-NPPS-71 (a)). A layer longer than a
                // protocol timed by duration runs it longer than authored, so the protocol is checked at the layer's length,
                // against the limits and zones a session that long meets; a shorter layer's protocol is checked as
                // authored, which can only over-state what the layer delivers.
                let own = (p["protocol"]["timingMode"]["type"] == "duration").then(|| p["protocol"]["timingMode"]["seconds"].as_f64()).flatten();
                let as_run = match (layer["durationSeconds"].as_f64(), own) {
                    (Some(d), Some(o)) if d > o => {
                        let mut longer = p["protocol"].clone();
                        longer["timingMode"]["seconds"] = json!(d);
                        longer
                    }
                    _ => p["protocol"].clone(),
                };
                for mut i in protocol(&as_run, limits, ctx) {
                    // REQ-NPPS-70 in a composite is measured in the time the plan gives a block (below), as the compiler
                    // measures it, not in the block's own protocol: the layer's length holds over the protocol's.
                    if planned.is_some() && i["message"]["key"] == "VALIDATE_MSG_TMS_PULSES_TIME" {
                        continue;
                    }
                    let inner = i["message"].take();
                    i["message"] = msg("VALIDATE_LAYER_PREFIX", vec![s(name), inner]);
                    out.0.push(i);
                }
            }
            (None, None) => {}
        }
        let scale = f(layer, "intensityScale");
        if scale < 0.0 || scale > 1.0 {
            out.push(Error, None, "layer_intensity_scale", "VALIDATE_PARAM_LAYER_INTENSITY_SCALE", s(num_string(scale)), s("0–1"), "hardware",
                msg("VALIDATE_MSG_GENERAL_LAYER_INTENSITY_SCALE", vec![s(name), n(scale)]));
        }
    }
    let Some(members) = members else { return out.0 };
    // REQ-NPPS-71: a length the composite sets that differs from one its contents set is a warning, never a refusal, and
    // names both and which holds (the principal, 2026-12-14, OI-NPPS-COMP-02). The compiler returns the same warnings, from
    // the same function (`composite::length_mismatches`), so the two cannot disagree.
    for m in crate::composite::length_mismatches(c, &members).unwrap_or_default() {
        match &m {
            crate::composite::Mismatch::Layer { layer_s, protocol_s, .. } => out.push(Warning, None, "layer_duration", "VALIDATE_PARAM_LAYER",
                s(fmt_seconds(*layer_s)), s(fmt_seconds(*protocol_s)), "hardware", length_warning(&m)),
            crate::composite::Mismatch::Override { ty, at_s, stops_s, .. } => out.push(Warning, Some(ty), "layer_override", "VALIDATE_PARAM_LAYER",
                s(fmt_seconds(*at_s)), s(fmt_seconds(*stops_s)), "hardware", length_warning(&m)),
        }
    }
    // REQ-NPPS-70 in the time the plan gives each block, as the compiler measures it (`compiler::compile_composite`): an rTMS
    // block its layer cuts short may no longer fit its pulses, and one its layer runs on may fit them now.
    for m in planned.iter().flat_map(|def| def["modalities"].as_array().into_iter().flatten()) {
        let Some(o) = planned.as_ref().and_then(|def| crate::compiler::rtms_overfull(def, m)) else { continue };
        let name = layers.get(m["layer"].as_u64().unwrap_or(0) as usize).and_then(|l| l["protocolName"].as_str()).unwrap_or("");
        let (need, run) = o.shown_seconds();
        let inner = msg("VALIDATE_MSG_TMS_PULSES_TIME", vec![n(o.pulses), n(o.mhz / 1000.0), s(fmt_seconds(need)), s(fmt_seconds(run)), n(o.fit)]);
        out.push(Error, Some("tms"), "pulseCount", "VALIDATE_PARAM_PULSES", s(num_string(o.pulses)), s(num_string(o.fit)), "hardware",
            msg("VALIDATE_LAYER_PREFIX", vec![s(name), inner]));
    }
    out.0
}

/// The warning for a length a composite sets that differs from one its contents set (`REQ-NPPS-71`): both lengths, and
/// which holds. The validator reports it and the compiler returns it with the descriptor (`compiler::Compiled::warnings`).
pub fn length_warning(m: &crate::composite::Mismatch) -> Value {
    match m {
        crate::composite::Mismatch::Layer { layer, name, layer_s, protocol_s } => msg(
            if layer_s < protocol_s { "VALIDATE_MSG_LAYER_SHORTER" } else { "VALIDATE_MSG_LAYER_LONGER" },
            vec![n(*layer as f64), s(name), s(fmt_seconds(*layer_s)), s(fmt_seconds(*protocol_s))],
        ),
        crate::composite::Mismatch::Override { layer, name, index, ty, by, by_name, at_s, start_s, stops_s } => {
            let kind = msg(&modality_name_key(ty), vec![]);
            let (block, layer) = (n((index + 1) as f64), n(*layer as f64));
            if start_s >= at_s {
                msg("VALIDATE_MSG_LAYER_TAKES_OVER_BEFORE_START",
                    vec![n(*by as f64), s(by_name), kind, s(fmt_seconds(*at_s)), block, layer, s(name), s(fmt_seconds(*start_s))])
            } else {
                msg("VALIDATE_MSG_LAYER_TAKES_OVER",
                    vec![n(*by as f64), s(by_name), kind, s(fmt_seconds(*at_s)), block, layer, s(name), s(fmt_seconds(*stops_s))])
            }
        }
    }
}
