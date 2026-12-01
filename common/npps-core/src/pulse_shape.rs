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

/// The one edge curve built so far. Its choice has no derivation (`UC-228`).
pub const CURVE_RAISED_COSINE: &str = "raised_cosine";
/// Every curve the grammar accepts.
pub const CURVES: [&str; 1] = [CURVE_RAISED_COSINE];

const DOMAIN: &str = "neurone.pulse_shape.v1\n";

/// What is wrong with a shape's figures, one message each; empty when it can be rendered. The duty is a percentage of each
/// period the pulse is on, above 0 and at most 100; the ramp is in milliseconds, 0 for a hard edge; the curve is one of
/// [`CURVES`]. Whether the ramp fits at a given pulse rate is [`ramp_fits`], because it needs the rate.
pub fn problems(shape: &Value) -> Vec<String> {
    let mut out = Vec::new();
    match shape["dutyPercent"].as_f64() {
        Some(d) if d.is_finite() && d > 0.0 && d <= 100.0 => {}
        Some(_) => out.push("duty must be above 0% and at most 100%".to_string()),
        None => out.push("duty is required".to_string()),
    }
    match shape["rampMs"].as_f64() {
        Some(r) if r.is_finite() && r >= 0.0 => {}
        Some(_) => out.push("ramp must be 0 ms (a hard edge) or more".to_string()),
        None => out.push("ramp is required".to_string()),
    }
    match shape["curve"].as_str() {
        Some(c) if CURVES.contains(&c) => {}
        Some(c) => out.push(format!("curve '{c}' is not one of: {}", CURVES.join(", "))),
        None => out.push("curve is required".to_string()),
    }
    out
}

/// SHA-256 of the three figures, as 64 lowercase hex digits. The figures are written in fixed units (duty in parts per
/// million of the period, ramp in microseconds) so that two spellings of one value hash alike.
pub fn content_hash(shape: &Value) -> Result<String, String> {
    let p = problems(shape);
    if !p.is_empty() {
        return Err(p.join("; "));
    }
    let duty_ppm = (shape["dutyPercent"].as_f64().unwrap_or(0.0) * 10_000.0).round() as u64;
    let ramp_us = (shape["rampMs"].as_f64().unwrap_or(0.0) * 1_000.0).round() as u64;
    let canon = format!("{DOMAIN}duty_ppm={duty_ppm}\nramp_us={ramp_us}\ncurve={}\n", shape["curve"].as_str().unwrap_or(""));
    Ok(Sha256::digest(canon.as_bytes()).iter().map(|b| format!("{b:02x}")).collect())
}

/// Whether the ramp fits at a pulse rate: each edge takes at most half the on-time, or the pulse never reaches full level.
/// `rate_hz` is the isochronic rate in hertz.
pub fn ramp_fits(shape: &Value, rate_hz: f64) -> bool {
    let (Some(duty), Some(ramp_ms)) = (shape["dutyPercent"].as_f64(), shape["rampMs"].as_f64()) else { return false };
    if !(rate_hz.is_finite() && rate_hz > 0.0) {
        return false;
    }
    let ramp_fraction = ramp_ms / 1000.0 * rate_hz;
    ramp_fraction <= duty / 100.0 * 0.5 + 1e-12
}

#[cfg(test)]
mod tests {
    use super::*;
    use serde_json::json;

    fn shape(duty: f64, ramp: f64) -> Value {
        json!({ "name": "t", "dutyPercent": duty, "rampMs": ramp, "curve": "raised_cosine" })
    }

    // @verifies REQ-NPPS-35#a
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

    // @verifies REQ-NPPS-35#b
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

    // @verifies REQ-NPPS-35#e
    #[test]
    fn the_ramp_must_fit_in_half_the_on_time() {
        // 40 Hz at 50 %: the on-time is 12.5 ms, so a ramp of up to 6.25 ms fits.
        assert!(ramp_fits(&shape(50.0, 6.25), 40.0));
        assert!(!ramp_fits(&shape(50.0, 6.26), 40.0));
        assert!(ramp_fits(&shape(50.0, 0.0), 40.0));
        assert!(!ramp_fits(&shape(50.0, 1.0), 0.0));
    }
}
