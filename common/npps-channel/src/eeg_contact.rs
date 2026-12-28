//! Does an electrode touch? Worked out from the small alternating current the amplifier itself can send through it
//! (NP-SIM-FW-001 §39.7, `REQ-SIMFW-50`). **Not run while recording:** the current sits among the EEG's own frequencies.
//!
//! # The arithmetic
//! The amplifier switches a current of `i` in and out at a fixed number of samples a cycle: a square wave, whose sine part
//! is 4/pi of `i`. [`ContactTone`] reads the voltage at that frequency, and the voltage over the current is the resistance
//! of the whole path: the electrode, and any resistor known to stand before it.
//!
//! # A doubtful value never reads better than it is
//! Everything that is not known makes the electrode look worse:
//! - **The current** is taken at the weak end of its tolerance. TI states ±20 % (SBAS499C, p. 10). With 100 kohm in the path that
//!   alone is ±20 kohm and hides a good electrode, so it reads worse. [`Current::measured`] is the way round: the same
//!   check through a path of known resistance.
//! - **The voltage** is raised by twice the strongest of four frequencies beside it, where there is no current, so what
//!   is found there is EEG, hum or movement. Pure noise beats that about once in 70 times.
//! - **The electrode** may hold back the current like a capacitor, by up to `phase_deg`. Beside a large resistor that hides part
//!   of it, so the worst such electrode that fits the voltage is taken.
//! - **No sign of the current** is not judged at all, because a perfect electrode and a dead current source look alike.

use crate::kit_message::Reading;
use core::f64::consts::PI;

use crate::eeg_math::{sin_cos, sqrt, Tones};

/// `UC-479`: about one second at 500 samples and 16 samples a cycle.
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
    /// What the converter's own filter leaves of the current's frequency.
    kept: f64,
    overload_uv: f64,
    overloaded: bool,
}

/// The voltage found, in microvolts, and how much of it may be something else.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Voltage {
    pub microvolts: f64,
    pub doubt: f64,
    pub overloaded: bool,
}

impl ContactTone {
    /// `samples_per_cycle` is exact, because the amplifier makes the current and the samples from one clock: 16 for the ADS1299 at
    /// 31.25 Hz and 500 samples a second, and 8 at least, or the square wave's own multiples fold back onto it. `overload_uv`: a voltage past this is an overload.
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
        let [at, beside @ ..] = self.tones.squares();
        self.tones.is_full().then(|| Voltage {
            microvolts: sqrt(at) / self.kept,
            doubt: 2.0 * sqrt(beside.into_iter().fold(0.0, f64::max)) / self.kept,
            overloaded: self.overloaded,
        })
    }
}

/// The sine part of the check's current, in nanoamperes, at the weak end of what it may be.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Current {
    weakest: f64,
    seen: bool,
}

impl Current {
    /// The data sheet's current and its tolerance, a part of 1 (the ADS1299: 6 nA and 0.2).
    pub fn nominal(nanoamps: f64, tolerance: f64) -> Result<Current, BadSetting> {
        if !(nanoamps > 0.0 && nanoamps.is_finite() && (0.0..1.0).contains(&tolerance)) {
            return Err(BadSetting);
        }
        Ok(Current { weakest: nanoamps * 4.0 / PI * (1.0 - tolerance), seen: false })
    }

    /// The current as it is now, from its voltage across a known resistance with no electrode in the path that matters. `tolerance` is the
    /// resistance's own and anything that has changed since. `None` when no current can be told from the noise.
    pub fn measured(across: Voltage, kohm: f64, tolerance: f64) -> Result<Option<Current>, BadSetting> {
        if !(kohm > 0.0 && kohm.is_finite() && (0.0..1.0).contains(&tolerance)) {
            return Err(BadSetting);
        }
        // A microvolt over a kilohm is a nanoampere.
        let weakest = (across.microvolts - across.doubt) / kohm * (1.0 - tolerance);
        Ok((!across.overloaded && weakest > 0.0).then_some(Current { weakest, seen: true }))
    }
}

/// Where the words change. `UC-479`.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct ContactLimits {
    /// Up to this, good enough.
    pub good_enough_kohm: f64,
    /// Up to this, usable. Over it, poor.
    pub usable_kohm: f64,
    /// How much like a capacitor an electrode may be: 0 is a pure resistor, 90 a pure capacitor.
    pub phase_deg: f64,
}

impl ContactLimits {
    pub const DEMONSTRATOR: ContactLimits = ContactLimits { good_enough_kohm: 40.0, usable_kohm: 100.0, phase_deg: 45.0 };
    /// For the kit's own figures ([`judge_reading`]). At 45 degrees the 30 kohm resistor of the kit's bench test would read 42 and not
    /// "good enough" (`hardware/design/demonstrator/demonstrator.md` §1); at 30 it reads 35.
    pub const KIT: ContactLimits = ContactLimits { phase_deg: 30.0, ..ContactLimits::DEMONSTRATOR };
}

/// How far the kit's figure for a contact may be off, all its errors against us: the stored zero, the resistors' drift, the body
/// (`hardware/design/demonstrator/demonstrator.md` §6). So no smaller number is ever shown.
pub const READING_ERROR_KOHM: f64 = 7.8;

/// Judge one electrode. `before_kohm` is the resistance known to stand in the same path, as built.
///
/// Off is an overload, or a voltage lost in what is beside it though the current is known to flow and has a resistor to pass.
///
/// `None`: not judged, because nothing shows that the current flows. The voltage is less than the known resistor alone gives; or
/// `current` was not measured, and the voltage is no stronger than its doubt or has no known resistor to answer for it. Never
/// show it as good.
pub fn judge(v: Voltage, before_kohm: f64, current: Current, limits: ContactLimits) -> Result<Option<Judged>, BadSetting> {
    if !(before_kohm >= 0.0
        && before_kohm.is_finite()
        && limits.good_enough_kohm > 0.0
        && limits.good_enough_kohm < limits.usable_kohm
        && limits.usable_kohm.is_finite()
        && (0.0..=90.0).contains(&limits.phase_deg))
    {
        return Err(BadSetting);
    }
    const OFF: Judged = Judged { contact: Contact::Off, kohm: None };
    if v.overloaded {
        return Ok(Some(OFF));
    }
    let path = (v.microvolts + v.doubt) / current.weakest;
    if path < before_kohm || (!current.seen && (before_kohm == 0.0 || v.microvolts <= v.doubt)) {
        return Ok(None);
    }
    if before_kohm > 0.0 && v.microvolts <= v.doubt {
        return Ok(Some(OFF));
    }
    // The electrode, at `phase_deg` to the resistor, that makes the whole path this large.
    let (s, c) = sin_cos(limits.phase_deg * PI / 180.0);
    let worst = sqrt(path * path - before_kohm * before_kohm * s * s) - before_kohm * c;
    let contact = if worst <= limits.good_enough_kohm {
        Contact::GoodEnough
    } else if worst <= limits.usable_kohm {
        Contact::Usable
    } else {
        Contact::Poor
    };
    Ok(Some(Judged { contact, kohm: Some(worst) }))
}

/// Judge one electrode from the kit's own figures: the voltage there, the same current measured across the known resistor, and the
/// ratio of the two at 0 ohm, which stands for everything built in before the electrode (`kit_message.rs`).
///
/// `None`: not judged. No current was seen, the kit has no zero for this net, or the figure is further below its zero than its error.
pub fn judge_reading(r: &Reading, limits: ContactLimits) -> Result<Option<Judged>, BadSetting> {
    let volts = |nanovolts: u32, doubt: u32| Voltage { microvolts: nanovolts as f64 / 1e3, doubt: doubt as f64 / 1e3, overloaded: false };
    let (at, sense, sense_kohm) = (volts(r.nanovolts, r.doubt), volts(r.sense_nanovolts, r.sense_doubt), r.sense_ohm as f64 / 1e3);
    if r.overloaded {
        return Ok(Some(Judged { contact: Contact::Off, kohm: None }));
    }
    let (Some(current), Some(zero)) = (Current::measured(sense, sense_kohm, 0.0)?, r.zero) else { return Ok(None) };
    let before = zero as f64 / 1e6 * sense_kohm;
    let short = before - (at.microvolts + at.doubt) / current.weakest;
    if short > READING_ERROR_KOHM {
        return Ok(None);
    }
    // A little under the zero is an error of the zero, not an electrode of less than nothing.
    let at = Voltage { microvolts: at.microvolts + short.max(0.0) * current.weakest * (1.0 + 1e-12), ..at };
    Ok(judge(at, before, current, limits)?.map(|j| Judged { kohm: j.kohm.map(|k| k.max(READING_ERROR_KOHM)), ..j }))
}
