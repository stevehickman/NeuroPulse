//! A pulse shape: how an isochronic tone's carrier is gated (`OI-AUDIOHW-19`, `REQ-NPPS-34`).
//!
//! A shape is a named component that any number of protocols can name, as a protocol names a zone. It states a duty cycle,
//! an edge ramp and an edge curve, and nothing else that affects the sound: the name, the author and the source are the
//! sender's own words. There are no defaults, because none of the three figures has a source (`OI-AUDIOHW-18`), so a
//! shape that omits one is refused where it is parsed.
//!
//! A shape's identity is its content hash (`content_hash`), over the three figures only. An edited shape is a different
//! shape, so a protocol that names the old hash keeps the old figures, and a protocol that names a hash the shape no longer
//! has is refused rather than playing something else (`REQ-NPPS-34` (c)).

use serde_json::Value;
use sha2::{Digest, Sha256};
use std::sync::OnceLock;

/// The shipped library, read from the one file that defines it (`protocols/predefined/00-pulse-shapes.npps`). The core
/// resolves a shape a protocol names from this file when the caller supplies none of that name, so a protocol that names one
/// of the shipped shapes compiles with no help from the app (`OI-AUDIOHW-19`).
const SHIPPED_SOURCE: &str = include_str!("../../../protocols/predefined/00-pulse-shapes.npps");

/// The shipped shapes, as the parser gives them.
pub fn shipped() -> &'static [Value] {
    static SHIPPED: OnceLock<Vec<Value>> = OnceLock::new();
    SHIPPED.get_or_init(|| crate::parser::parse_file(SHIPPED_SOURCE).expect("the shipped pulse shape library parses").pulse_shapes)
}

/// The shape a protocol names: one the caller supplied, else a shipped one. `supplied` is a JSON array of parsed shapes.
pub fn resolve(name: &str, supplied: Option<&Value>) -> Option<Value> {
    supplied
        .and_then(Value::as_array)
        .and_then(|a| a.iter().find(|s| s["name"].as_str() == Some(name)))
        .or_else(|| shipped().iter().find(|s| s["name"].as_str() == Some(name)))
        .cloned()
}

/// A shape as the hub's audio command carries it (`np_mod_audio_params_t.shape_*`, NP-FW-HUB-001 §4.6).
#[derive(Debug, PartialEq, Eq, Clone, Copy)]
pub struct Wire {
    /// Parts per million of the period the pulse is on: 1 to 1,000,000.
    pub duty_ppm: u32,
    /// 1 raised cosine, 2 linear.
    pub curve: u8,
    /// 0: `ramp` is microseconds. 1: it is parts per million of the period.
    pub ramp_unit: u8,
    pub ramp: u32,
}

/// The wire form of a shape that can be rendered. A figure the wire cannot carry exactly is refused, never rounded to one it can.
pub fn wire(shape: &Value) -> Result<Wire, String> {
    let p = problems(shape);
    if !p.is_empty() {
        return Err(p.join("; "));
    }
    let exact = |x: f64, scale: f64, what: &str| -> Result<u32, String> {
        let v = x * scale;
        let r = v.round();
        if (v - r).abs() > 1e-6 || r < 0.0 || r > u32::MAX as f64 {
            return Err(format!("the {what} of pulse shape {} cannot be carried exactly on the wire", shape["name"].as_str().unwrap_or("")));
        }
        Ok(r as u32)
    };
    let duty_ppm = exact(shape["dutyPercent"].as_f64().unwrap_or(0.0), 10_000.0, "duty")?;
    let (ramp_unit, ramp) = match (shape["rampMs"].as_f64(), shape["rampPercent"].as_f64()) {
        (Some(ms), _) => (0u8, exact(ms, 1_000.0, "ramp")?),
        (_, Some(pct)) => (1u8, exact(pct, 10_000.0, "ramp")?),
        _ => (0u8, 0u32),
    };
    let curve = if shape["curve"].as_str() == Some(CURVE_LINEAR) { 2u8 } else { 1u8 };
    Ok(Wire { duty_ppm, curve, ramp_unit, ramp })
}

/// The curve an edge follows from 0 to full level: a raised cosine, or a straight line. Their choice has no derivation (`UC-228`).
pub const CURVE_RAISED_COSINE: &str = "raised_cosine";
pub const CURVE_LINEAR: &str = "linear";
/// Every curve the grammar accepts.
pub const CURVES: [&str; 2] = [CURVE_RAISED_COSINE, CURVE_LINEAR];

const DOMAIN: &str = "neurone.pulse_shape.v1\n";

/// What is wrong with a shape's figures, one message each; empty when it can be rendered. The duty is a percentage of each
/// period the pulse is on, above 0 and at most 100. The ramp is the rise and the fall time of each edge, stated either in
/// milliseconds (`rampMs`) or as a percentage of the period (`rampPercent`, which does not change with the pulse rate),
/// never both, and 0 is a hard edge. The curve is one of [`CURVES`]. A ramp stated as a percentage of the period is also
/// checked here against the duty (each edge takes at most half the on-time); one stated in milliseconds needs the pulse rate,
/// so that check is [`ramp_fits`].
pub fn problems(shape: &Value) -> Vec<String> {
    let mut out = Vec::new();
    let duty = shape["dutyPercent"].as_f64();
    match duty {
        Some(d) if d.is_finite() && d > 0.0 && d <= 100.0 => {}
        Some(_) => out.push("duty must be above 0% and at most 100%".to_string()),
        None => out.push("duty is required".to_string()),
    }
    let ms = shape["rampMs"].as_f64();
    let pct = shape["rampPercent"].as_f64();
    match (ms, pct) {
        (Some(_), Some(_)) => out.push("ramp is stated once, in ms or as a percentage of the period, not both".to_string()),
        (Some(r), None) if !(r.is_finite() && r >= 0.0) => out.push("ramp must be 0 ms (a hard edge) or more".to_string()),
        (None, Some(r)) if !(r.is_finite() && r >= 0.0) => out.push("ramp must be 0% (a hard edge) or more".to_string()),
        (None, Some(r)) => {
            if let Some(d) = duty.filter(|d| d.is_finite() && *d > 0.0 && *d <= 100.0) {
                if r > d / 2.0 + 1e-12 {
                    out.push("ramp is longer than half the on-time: each edge takes at most half the duty".to_string());
                }
            }
        }
        (Some(_), None) => {}
        (None, None) => out.push("ramp is required".to_string()),
    }
    match shape["curve"].as_str() {
        Some(c) if CURVES.contains(&c) => {}
        Some(c) => out.push(format!("curve '{c}' is not one of: {}", CURVES.join(", "))),
        None => out.push("curve is required".to_string()),
    }
    out
}

/// SHA-256 of the three figures, as 64 lowercase hex digits. The figures are written in fixed units (duty and a percentage
/// ramp in parts per million of the period, a millisecond ramp in microseconds) so that two spellings of one value hash alike;
/// a hard edge is the same shape whichever unit states it.
pub fn content_hash(shape: &Value) -> Result<String, String> {
    let p = problems(shape);
    if !p.is_empty() {
        return Err(p.join("; "));
    }
    let duty_ppm = (shape["dutyPercent"].as_f64().unwrap_or(0.0) * 10_000.0).round() as u64;
    let ramp = match (shape["rampMs"].as_f64(), shape["rampPercent"].as_f64()) {
        (Some(ms), _) if ms == 0.0 => "ramp_us=0".to_string(),
        (_, Some(pct)) if pct == 0.0 => "ramp_us=0".to_string(),
        (Some(ms), _) => format!("ramp_us={}", (ms * 1_000.0).round() as u64),
        (_, Some(pct)) => format!("ramp_ppm={}", (pct * 10_000.0).round() as u64),
        _ => String::new(),
    };
    let canon = format!("{DOMAIN}duty_ppm={duty_ppm}\n{ramp}\ncurve={}\n", shape["curve"].as_str().unwrap_or(""));
    Ok(Sha256::digest(canon.as_bytes()).iter().map(|b| format!("{b:02x}")).collect())
}

/// Whether the ramp fits at a pulse rate: each edge takes at most half the on-time, or the pulse never reaches full level.
/// `rate_hz` is the isochronic rate in hertz. A ramp stated as a percentage of the period fits at every rate once the shape
/// is valid ([`problems`]); one in milliseconds fits only while it is short enough for the rate.
pub fn ramp_fits(shape: &Value, rate_hz: f64) -> bool {
    let Some(duty) = shape["dutyPercent"].as_f64() else { return false };
    if !(rate_hz.is_finite() && rate_hz > 0.0) {
        return false;
    }
    if let Some(pct) = shape["rampPercent"].as_f64() {
        return pct <= duty / 2.0 + 1e-12;
    }
    let Some(ramp_ms) = shape["rampMs"].as_f64() else { return false };
    ramp_ms / 1000.0 * rate_hz <= duty / 100.0 * 0.5 + 1e-12
}

/// The envelope of a shape at a position in its period: 0 off, 1 full level. The same curve the hub's synthesis renders
/// (`np_audio_synth.c`, `REQ-AUDIO-30`): it is on for the first `duty` of the period, each edge takes `ramp`, and an edge
/// follows a raised cosine or a straight line. `t` is a fraction of the period in [0, 1); `rate_hz` is the pulse rate, which a
/// ramp in milliseconds needs and a ramp in percent does not.
pub fn envelope(shape: &Value, rate_hz: f64, t: f64) -> f64 {
    let duty = shape["dutyPercent"].as_f64().unwrap_or(0.0) / 100.0;
    let ramp = match (shape["rampPercent"].as_f64(), shape["rampMs"].as_f64()) {
        (Some(p), _) => p / 100.0,
        (_, Some(ms)) => ms / 1000.0 * rate_hz,
        _ => 0.0,
    };
    if !(0.0..duty).contains(&t) {
        return 0.0;
    }
    let mut x = 1.0f64;
    if ramp > 0.0 {
        x = (t / ramp).min((duty - t) / ramp).min(1.0);
    }
    if shape["curve"].as_str() == Some(CURVE_LINEAR) {
        x
    } else {
        0.5 - 0.5 * (std::f64::consts::PI * x).cos()
    }
}

/// `points` samples of the envelope over one period, for a preview: the pulse the carrier is gated by. 2 to 4,096 points.
pub fn preview(shape: &Value, rate_hz: f64, points: usize) -> Result<Vec<f64>, String> {
    let p = problems(shape);
    if !p.is_empty() {
        return Err(p.join("; "));
    }
    if !(2..=4096).contains(&points) {
        return Err("a preview has 2 to 4096 points".to_string());
    }
    if !(rate_hz.is_finite() && rate_hz > 0.0) {
        return Err("a preview needs a pulse rate above 0 Hz".to_string());
    }
    Ok((0..points).map(|i| envelope(shape, rate_hz, i as f64 / points as f64)).collect())
}

#[cfg(test)]
mod tests {
    use super::*;
    use serde_json::json;

    fn shape(duty: f64, ramp: f64) -> Value {
        json!({ "name": "t", "dutyPercent": duty, "rampMs": ramp, "curve": "raised_cosine" })
    }

    // @verifies REQ-NPPS-36#a
    #[test]
    fn a_shape_with_a_missing_or_out_of_range_figure_is_refused() {
        assert!(problems(&shape(50.0, 2.0)).is_empty());
        assert!(problems(&shape(100.0, 0.0)).is_empty());
        assert!(!problems(&shape(0.0, 2.0)).is_empty());
        assert!(!problems(&shape(100.5, 2.0)).is_empty());
        assert!(!problems(&shape(50.0, -1.0)).is_empty());
        assert!(!problems(&json!({ "name": "t" })).is_empty());
        assert!(!problems(&json!({ "dutyPercent": 50, "rampMs": 1, "curve": "square" })).is_empty());
    }

    // @verifies REQ-NPPS-36#b
    #[test]
    fn the_hash_follows_the_figures_and_nothing_else() {
        let a = content_hash(&shape(50.0, 2.0)).unwrap();
        assert_eq!(a.len(), 64);
        let mut b = shape(50.0, 2.0);
        b["name"] = json!("another name");
        b["author"] = json!("someone");
        assert_eq!(content_hash(&b).unwrap(), a, "the sender's words are not in the hash");
        assert_ne!(content_hash(&shape(50.0, 2.001)).unwrap(), a);
        assert_ne!(content_hash(&shape(50.1, 2.0)).unwrap(), a);
        assert!(content_hash(&shape(0.0, 2.0)).is_err(), "a shape that cannot be rendered has no identity");
    }

    // @verifies REQ-NPPS-38#e
    #[test]
    fn the_preview_gives_the_three_shipped_waveforms() {
        let by = |name: &str| shipped().iter().find(|s| s["name"] == name).unwrap().clone();
        // Sine wave: (1 - cos 2 pi t) / 2.
        let sine = preview(&by("Sine wave"), 40.0, 400).unwrap();
        assert!((sine[100] - 0.5).abs() < 1e-9 && (sine[200] - 1.0).abs() < 1e-9 && (sine[300] - 0.5).abs() < 1e-9 && sine[0].abs() < 1e-9);
        // Triangle wave: straight lines, 0.5 at a quarter of the period and 1 at half; a raised cosine would be 0.5 there too, so a fifth.
        let tri = preview(&by("Triangle wave"), 40.0, 500).unwrap();
        assert!((tri[100] - 0.4).abs() < 1e-9 && (tri[250] - 1.0).abs() < 1e-9, "a straight line is 0.4 a fifth of the way");
        // Square wave: fully on for the first half, fully off for the second.
        let sq = preview(&by("Square wave"), 40.0, 100).unwrap();
        assert!(sq[..50].iter().all(|v| (*v - 1.0).abs() < 1e-9) && sq[50..].iter().all(|v| v.abs() < 1e-9));
        // A ramp in milliseconds follows the rate: 2 ms is a tenth of a 20 ms period at 50 Hz.
        let ms = json!({ "dutyPercent": 50, "rampMs": 2, "curve": "linear" });
        let p = preview(&ms, 50.0, 200).unwrap();
        assert!((p[10] - 0.5).abs() < 1e-9, "halfway up a 2 ms ramp");
        assert!(preview(&ms, 0.0, 10).is_err() && preview(&ms, 50.0, 1).is_err() && preview(&json!({}), 50.0, 10).is_err());
    }

    // @verifies REQ-NPPS-36#e
    #[test]
    fn the_ramp_must_fit_in_half_the_on_time() {
        // 40 Hz at 50 %: the on-time is 12.5 ms, so a ramp of up to 6.25 ms fits.
        assert!(ramp_fits(&shape(50.0, 6.25), 40.0));
        assert!(!ramp_fits(&shape(50.0, 6.26), 40.0));
        assert!(ramp_fits(&shape(50.0, 0.0), 40.0));
        assert!(!ramp_fits(&shape(50.0, 1.0), 0.0));
    }
}
