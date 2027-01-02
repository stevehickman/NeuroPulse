//! Does an electrode touch? Worked out from the small alternating current the amplifier itself can send through it
//! (NP-SIM-FW-001 §39.7, `REQ-SIMFW-50`). **Not run while recording:** the current sits among the EEG's own frequencies.
//!
//! **This check protects nobody.** What limits the current through a person is the resistors in the kit's leads.
//!
//! # The arithmetic
//! The amplifier switches a current in and out at a fixed number of samples a cycle. [`ContactTone`] reads the voltage at that frequency, its size and
//! its place in the cycle. The kit reads it at the electrode and, in the same samples, where the current goes home through a known
//! resistor. The one over the other is the whole path, as a resistance and a part that acts as a capacitor; less what the same path gave at 0 ohm, it is
//! the electrode ([`judge_reading`]). So the current's own tolerance (TI states ±20 %) drops out, and a resistor is judged as a resistor.
//!
//! # A doubtful value never reads better than it is
//! The size of the electrode is that of both its parts together, and everything not known is added to it: twice the strongest of four frequencies
//! beside the current's, where only EEG, hum or movement can be (pure noise beats that about once in 70 times), at both places; and
//! [`READING_ERROR_KOHM`]. **No sign of the current** is not judged at all, because a perfect electrode and a dead current source look alike.

use crate::kit_message::Reading;
use core::f64::consts::PI;

use crate::eeg_math::{sin_cos, sqrt, Tones};

/// `UC-479`: about four seconds at 500 samples and 64 samples a cycle.
pub const CYCLES: u32 = 32;
/// How far beside the current's frequency noise is looked for, in cycles over the whole reading. Two steps or more, or the window
/// lets the current itself through.
const BESIDE: [i32; 4] = [-5, -3, 3, 5];

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Contact {
    /// Good enough for this showing. Never plain "good": the limit is a choice, not a clinical one.
    GoodEnough,
    /// Usable, with hum.
    Usable,
    Poor,
    /// No steady reading.
    Off,
}

impl Contact {
    /// Best to worst.
    pub const ALL: [Contact; 4] = [Contact::GoodEnough, Contact::Usable, Contact::Poor, Contact::Off];
}

/// The word for an electrode, and the resistance it rests on: what the electrode may be at worst, so the number is never better than
/// the word. `None` for one that is off.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Judged {
    pub contact: Contact,
    pub kohm: Option<f64>,
}

/// A setting that cannot work, or is not a number.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BadSetting;

/// Reads the voltage of the check's current on one channel. A gap means a new one: its cycles no longer line up.
#[derive(Debug, Clone, Copy)]
pub struct ContactTone {
    tones: Tones<5>,
    cycles: u32,
    /// What the converter's own filter leaves of the current's frequency.
    kept: f64,
    overload_uv: f64,
    overloaded: bool,
}

/// The voltage found, in microvolts, and how much of it may be something else. Its two parts mean something only beside those of another taken
/// from the same samples ([`Voltage::against`]).
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Voltage {
    pub real: f64,
    pub imaginary: f64,
    pub doubt: f64,
    pub overloaded: bool,
}

impl Voltage {
    pub fn microvolts(&self) -> f64 {
        sqrt(self.real * self.real + self.imaginary * self.imaginary)
    }

    /// The part in step with `other`, and the part a quarter of a cycle ahead of it: under 0 for a capacitor. 0 and 0 when `other` is nothing.
    pub fn against(&self, other: &Voltage) -> (f64, f64) {
        let size = other.microvolts();
        if size == 0.0 {
            return (0.0, 0.0);
        }
        let (re, im) = (other.real / size, other.imaginary / size);
        (self.real * re + self.imaginary * im, self.imaginary * re - self.real * im)
    }
}

impl ContactTone {
    /// `samples_per_cycle` is exact, because the amplifier makes the current and the samples from one clock: 64 for the ADS1299 at
    /// 7.8 Hz and 500 samples a second, and 8 at least, or the square wave's own multiples fold back onto it. `overload_uv`: a voltage past this is an overload.
    pub fn new(samples_per_cycle: u16, cycles: u32, overload_uv: f64) -> Result<ContactTone, BadSetting> {
        if samples_per_cycle < 8 || !(8..=1024).contains(&cycles) || !(overload_uv > 0.0 && overload_uv.is_finite()) {
            return Err(BadSetting);
        }
        let beside = |i: usize| (cycles as i32 + BESIDE[i]) as u32;
        // The ADS1299's third-order sinc filter (SBAS499C §9.3.2.1): 2 % at 16 samples a cycle, in the direction of a better reading.
        let x = PI / samples_per_cycle as f64;
        let sinc = sin_cos(x).0 / x;
        Ok(ContactTone {
            tones: Tones::new(cycles * samples_per_cycle as u32, [cycles, beside(0), beside(1), beside(2), beside(3)]),
            cycles,
            kept: sinc * sinc * sinc,
            overload_uv,
            overloaded: false,
        })
    }

    /// Take a sample in microvolts, unfiltered. True when there is enough.
    pub fn push(&mut self, microvolts: f64) -> bool {
        // What is not a number is no better than an overload.
        self.overloaded |= !self.tones.is_full() && (microvolts.is_nan() || microvolts.abs() >= self.overload_uv);
        self.tones.push(microvolts)
    }

    /// `None` until there is enough.
    pub fn voltage(&self) -> Option<Voltage> {
        let [_, beside @ ..] = self.tones.squares();
        let (real, imaginary) = self.tones.phasor(self.cycles);
        self.tones.is_full().then(|| Voltage {
            real: real / self.kept,
            imaginary: imaginary / self.kept,
            doubt: 2.0 * sqrt(beside.into_iter().fold(0.0, f64::max)) / self.kept,
            overloaded: self.overloaded,
        })
    }
}

/// Where the words change. `UC-479`.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct ContactLimits {
    /// Up to this, good enough.
    pub good_enough_kohm: f64,
    /// Up to this, usable. Over it, poor.
    pub usable_kohm: f64,
}

impl ContactLimits {
    pub const DEMONSTRATOR: ContactLimits = ContactLimits { good_enough_kohm: 40.0, usable_kohm: 100.0 };
}

/// How far the kit's figure for a contact may be off, all its errors against us: the stored zero, the resistors' drift, the body
/// (`hardware/design/demonstrator/demonstrator.md` §6). It is added to every figure, so a number shown is the most the contact may be.
pub const READING_ERROR_KOHM: f64 = 7.8;

/// Judge one electrode from the kit's own figures (`kit_message.rs`): the voltage there, in step with the current and a quarter of a cycle off it;
/// the same current across the known resistor; and the ratio of the two at 0 ohm, which stands for everything built in before the electrode.
///
/// Off is an overload, or a voltage lost in what is beside it though the current is known to flow.
///
/// `None`: not judged, and never to be shown as good. No current was seen, the kit has no zero for this net, or the resistance is further below its
/// zero than its error.
pub fn judge_reading(r: &Reading, limits: ContactLimits) -> Result<Option<Judged>, BadSetting> {
    if r.sense_ohm == 0 || !(limits.good_enough_kohm > 0.0 && limits.good_enough_kohm < limits.usable_kohm && limits.usable_kohm.is_finite()) {
        return Err(BadSetting);
    }
    const OFF: Judged = Judged { contact: Contact::Off, kohm: None };
    if r.overloaded {
        return Ok(Some(OFF));
    }
    let (true, Some(zero)) = (r.current_seen(), r.zero) else { return Ok(None) };
    let (known, sense, sense_doubt, doubt) = (r.sense_ohm as f64 / 1e3, r.sense_nanovolts as f64, r.sense_doubt as f64, r.doubt as f64);
    let size = |re: f64, im: f64| sqrt(re * re + im * im);
    let path = [r.in_phase, r.quadrature].map(|v| v as f64 / sense);
    let at = size(path[0], path[1]);
    // The noise may turn and stretch the electrode's figure by this much, whichever way is worst.
    let error = (doubt + at * sense_doubt) / (sense - sense_doubt) * known + READING_ERROR_KOHM;
    let resistance = (path[0] - zero.real as f64 / 1e6) * known;
    if resistance + error < 0.0 {
        return Ok(None);
    }
    if at * sense <= doubt {
        return Ok(Some(OFF));
    }
    let worst = size(resistance, (path[1] - zero.imaginary as f64 / 1e6) * known) + error;
    let contact = if worst <= limits.good_enough_kohm {
        Contact::GoodEnough
    } else if worst <= limits.usable_kohm {
        Contact::Usable
    } else {
        Contact::Poor
    };
    Ok(Some(Judged { contact, kohm: Some(worst) }))
}
