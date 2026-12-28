//! The apps' JSON surface over the shared EEG signal code (`common/npps-channel`: `eeg_message`, `eeg_signal`, `eeg_contact`,
//! `eyes_closed`; NP-SIM-FW-001 §39). It marshals and nothing else, but for one rule: a session has one description.
//!
//! **Everything that passes here is the wearer's: UHDR** (User Health Data Record, `CLAUDE.md` §5.1). It stays on the wearer's
//! device: never in a log, a crash report, an analytics event or an error message. No refusal below repeats a value it was given.

use serde_json::{json, Value};

use crate::eeg_contact::{self, Contact, ContactLimits, ContactTone, Current, Voltage, CYCLES};
use crate::eeg_message::{Description, EegMessage, Source, CHANNELS};
use crate::eeg_signal::{Check, CheckLimits, DisplayFilter, Mains, Traces};
use crate::eyes_closed::EyesClosedCheck;

/// The live EEG of one session.
pub struct EegLive {
    filter: DisplayFilter,
    session: Option<(Description, Traces<CHANNELS>)>,
    source: Option<Source>,
}

impl EegLive {
    /// `{"mainsHz": 50 | 60 | null, "showing": bool?}`: the hum to take out of the picture, and whether to show 1 to 30 Hz alone.
    pub fn new(request: &str) -> Result<EegLive, String> {
        let req = parse(request)?;
        let mains = match (&req["mainsHz"], req["mainsHz"].as_u64()) {
            (Value::Null, _) => None,
            (_, Some(50)) => Some(Mains::Hz50),
            (_, Some(60)) => Some(Mains::Hz60),
            _ => return Err("mainsHz is 50, 60 or null".into()),
        };
        let filter = match &req["showing"] {
            Value::Null | Value::Bool(false) => DisplayFilter::demonstrator(mains),
            Value::Bool(true) => DisplayFilter::showing(mains),
            _ => return Err("showing is true or false".into()),
        };
        Ok(EegLive { filter, session: None, source: None })
    }

    /// The content of the session's description message. Returns what a screen and a recording need to name:
    /// `{"referenceMicrovolts", "gain", "rateHz", "reference":"FCz", "channels":["Fp1",…], "filters":{"driftHz", "topHz", "mainsHz",
    /// "notchWidthHz", "settlingSamples"}}`. The same description again changes nothing. **A different one is refused:** the trace
    /// would change size or place with nothing to show for it.
    pub fn description(&mut self, plain: &[u8]) -> Result<String, String> {
        self.description_value(plain).map(|v| v.to_string())
    }

    pub(crate) fn filter(&self) -> DisplayFilter {
        self.filter
    }

    pub(crate) fn has_description(&self) -> bool {
        self.session.is_some()
    }

    pub(crate) fn described(&self) -> Option<&Description> {
        self.session.as_ref().map(|(d, _)| d)
    }

    /// Past this a reading is an overload, in microvolts.
    pub(crate) fn overload_microvolts(&self) -> Option<f64> {
        self.described().map(|d| CheckLimits::demonstrator(d.rate_hz()).overload_part * d.full_scale_microvolts())
    }

    pub(crate) fn description_value(&mut self, plain: &[u8]) -> Result<Value, String> {
        let d = Description::read(plain).map_err(|e| format!("not an EEG description: {e:?}"))?;
        let traces = match &self.session {
            Some((had, traces)) if *had == d => traces,
            Some(_) => return Err("the EEG description changed during the session".into()),
            None => {
                let traces = Traces::new(&d, self.filter, CheckLimits::demonstrator(d.rate_hz())).map_err(|_| "the filters do not fit this sample rate")?;
                &self.session.insert((d, traces)).1
            }
        };
        Ok(json!({
            "referenceMicrovolts": d.reference_microvolts(), "gain": d.gain(), "rateHz": d.rate_hz(),
            "reference": d.reference().name(), "channels": d.channels().each_ref().map(|c| c.name()),
            "filters": {
                "driftHz": self.filter.drift_hz, "topHz": self.filter.top_hz, "mainsHz": self.filter.mains.map(Mains::hz),
                "notchWidthHz": self.filter.notch_width_hz, "settlingSamples": traces.settling_samples(),
            },
        }))
    }

    /// The content of an EEG message, for the screen: `{"first", "source":"electrodes"|"testSignal"|"contactCheck",
    /// "loose":null|[channel indexes, and 9 for the reference], "gap":null|{"first","missing"}, "settling":n, "microvolts":[[a number
    /// for each channel],…], "checks":[null|"noFaultSeen"|"flat"|"noisy"|"overloaded",…]}`. `gap` is just before the first sample.
    /// The first `settling` samples are ones the filters had not settled for. Only "electrodes" may be shown as live.
    ///
    /// **A recording keeps `plain`, the raw readings, and not this.**
    pub fn message(&mut self, plain: &[u8]) -> Result<String, String> {
        self.message_value(plain).map(|v| v.to_string())
    }

    pub(crate) fn message_value(&mut self, plain: &[u8]) -> Result<Value, String> {
        let m = EegMessage::read(plain).map_err(|e| format!("not an EEG message: {e:?}"))?;
        let (_, traces) = self.session.as_mut().ok_or("no EEG description yet, so these readings have no scale")?;
        let mut traces_now = *traces;
        if self.source != Some(m.source) {
            // The filters' memory is of another signal.
            traces_now.restart();
        }
        let (mut gap, mut settling, mut checks) = (None, 0, [None; CHANNELS]);
        let mut microvolts = Vec::new();
        for (number, readings) in m.samples() {
            let shown = traces_now.take(number, &readings).map_err(|_| "samples already passed")?;
            gap = gap.or(shown.gap);
            settling += shown.settling as u32;
            checks = shown.checks;
            microvolts.push(shown.microvolts);
        }
        (*traces, self.source) = (traces_now, Some(m.source));
        Ok(json!({
            "first": m.first,
            "source": match m.source {
                Source::Electrodes => "electrodes",
                Source::TestSignal => "testSignal",
                Source::ContactCheck => "contactCheck",
            },
            "loose": m.contact.map(|l| (0..=CHANNELS).filter(|i| l.0 >> i & 1 == 1).collect::<Vec<_>>()),
            "gap": gap.map(|g| json!({ "first": g.first, "missing": g.missing })),
            "settling": settling,
            "microvolts": microvolts,
            "checks": checks.map(|c| c.map(|c| match c {
                Check::NoFaultSeen => "noFaultSeen",
                Check::Flat => "flat",
                Check::Noisy => "noisy",
                Check::Overloaded => "overloaded",
            })),
        }))
    }
}

/// See `api::eeg_json`. The operations:
/// - `contact`: `{"microvolts":[…], "samplesPerCycle":16, "overloadMicrovolts", "beforeKohm", "current": {"nanoamps", "tolerance"} |
///   {"microvolts":[…], "kohm", "tolerance"}, "goodEnoughKohm"?, "usableKohm"?, "phaseDeg"?}` gives `{"contact": "goodEnough"|"usable"|"poor"|"off"|null, "kohm"}`.
///   `current` is the data sheet's, or the same check through a known resistance. `null` is "not judged", never good.
/// - `eyesClosedCheck`: `{"microvolts":[…], "rateHz"}` gives `{"band", "neighbours", "seconds"}` or `null`. For the bench alone: it
///   says nothing about the wearer.
pub fn eeg_json(request: &str) -> Result<String, String> {
    let req = parse(request)?;
    match req["op"].as_str() {
        Some("contact") => {
            let voltage = |v: &Value| -> Result<Voltage, String> {
                let samples = numbers(&v["microvolts"])?;
                let mut tone = ContactTone::new(req["samplesPerCycle"].as_u64().and_then(|n| u16::try_from(n).ok()).unwrap_or(0), CYCLES, number(&req["overloadMicrovolts"])?)
                    .map_err(|_| BAD_CHECK)?;
                samples.iter().for_each(|x| {
                    tone.push(*x);
                });
                tone.voltage().ok_or_else(|| "too few samples for the contact check".into())
            };
            let c = &req["current"];
            let current = if c["microvolts"].is_null() {
                Some(Current::nominal(number(&c["nanoamps"])?, number(&c["tolerance"])?).map_err(|_| BAD_CHECK)?)
            } else {
                Current::measured(voltage(c)?, number(&c["kohm"])?, number(&c["tolerance"])?).map_err(|_| BAD_CHECK)?
            };
            let or = |v: &Value, default: f64| if v.is_null() { Ok(default) } else { number(v) };
            let d = ContactLimits::DEMONSTRATOR;
            let limits = ContactLimits { good_enough_kohm: or(&req["goodEnoughKohm"], d.good_enough_kohm)?, usable_kohm: or(&req["usableKohm"], d.usable_kohm)?, phase_deg: or(&req["phaseDeg"], d.phase_deg)? };
            let (v, before) = (voltage(&req)?, number(&req["beforeKohm"])?);
            let contact = match current {
                Some(current) => eeg_contact::judge(v, before, current, limits).map_err(|_| BAD_CHECK)?,
                None => None,
            };
            Ok(json!({ "contact": contact.map(|j| contact_name(j.contact)), "kohm": contact.and_then(|j| j.kohm) }).to_string())
        }
        Some("eyesClosedCheck") => {
            let rate = req["rateHz"].as_u64().and_then(|n| u16::try_from(n).ok()).unwrap_or(0);
            let mut check = EyesClosedCheck::new(rate).map_err(|_| "rateHz is a whole number from 40 to 65535")?;
            numbers(&req["microvolts"])?.into_iter().for_each(|x| check.push(x));
            Ok(json!(check.powers().map(|p| json!({ "band": p.band, "neighbours": p.neighbours, "seconds": p.seconds }))).to_string())
        }
        _ => Err("unknown EEG operation".into()),
    }
}

/// The word for a contact, as every answer spells it.
pub(crate) fn contact_name(c: Contact) -> &'static str {
    match c {
        Contact::GoodEnough => "goodEnough",
        Contact::Usable => "usable",
        Contact::Poor => "poor",
        Contact::Off => "off",
    }
}

const BAD_CHECK: &str = "the contact check's settings cannot work";

fn parse(request: &str) -> Result<Value, String> {
    // Without serde's own message, which can quote the request.
    serde_json::from_str(request).map_err(|_| "EEG request is not JSON".into())
}

/// A thousand volts, in microvolts: past anything an electrode gives, and small enough that no square overflows.
const MOST: f64 = 1e9;

fn number(v: &Value) -> Result<f64, String> {
    v.as_f64().filter(|x| x.abs() <= MOST).ok_or_else(|| "an EEG request needs a number, of 1e9 at most".into())
}

fn numbers(v: &Value) -> Result<Vec<f64>, String> {
    v.as_array().ok_or("an EEG request needs a list of numbers")?.iter().map(number).collect()
}
