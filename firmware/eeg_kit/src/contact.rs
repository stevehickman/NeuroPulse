//! The contact check, as the board's documents say it (`hardware/design/demonstrator/demonstrator.md` §6, `test-plan.md` §2;
//! `REQ-FWEEG-06`): 6 nA at 7.8 Hz through one electrode at a time, nine sites and then the reference, about four seconds each.
//!
//! The current goes in at the electrode, through the head and home through the bias electrode, 300 kohm of protection and the
//! known 201 kohm, across which U2's third input measures it. So every step also measures the current it used, and the bias
//! electrode is measured from below in the site steps.
//!
//! **The kit judges no electrode on a head.** It sends the figures and the app finds the word. The kit looks for two faults only: a current that is
//! not about 6 nA, and a reading so far under its zero that a protection resistor may be shorted. On the bench, after such a fault, it finds the
//! word too, with the app's own code, before it takes the net for sound again ([`Check::all_good`]).
//!
//! **This check protects nobody. The resistors do.** It may miss a short, for one behind an electrode that touches badly, and it sees none between checks.

use neurone_npps_channel::eeg_contact::{judge_reading, Contact, ContactLimits, ContactTone, Judged, Voltage, CYCLES};
use neurone_npps_channel::eeg_message::CHANNELS;
use neurone_npps_channel::kit_message::{Place, Ratio, Reading, Step, Stop, PLACES};

use crate::ads1299::{microvolts, Frame, GAIN, REFERENCE_MICROVOLTS};

/// 6 nA, as the data sheet states it. The check never relies on it.
const PICOAMPERES: u32 = 6_000;
/// The converters make both the samples and the current from one clock: their sample rate over 7.8125 Hz.
const SAMPLES_PER_CYCLE: u16 = 64;
/// R53, R203 and R204: what the current goes home through.
pub const SENSE_OHM: u32 = 201_000;
/// What stands before each site and the reference, and before the bias electrode's own reading.
const SITE_OHM: u32 = 601_000;
const BIAS_OHM: u32 = 500_000;
/// `UC-491`. A reading this near the end of the range is an overload.
const OVERLOAD: f64 = 0.98;
/// `UC-491`. "About 6 nA": this part more or less. TI's own tolerance is ±20 %.
const CURRENT_PART: f64 = 0.4;
/// The bench's figure (`test-plan.md` §2 step 4): this far under the zero is a shorted resistor, which reads 100 kohm too little.
const SHORT_OHM: i64 = -60_000;
/// `UC-491`. A zero must be the ratio of the resistors as built, within this part.
const ZERO_PART: f64 = 0.1;

fn before(place: Place) -> u32 {
    if place == Place::Bias {
        BIAS_OHM
    } else {
        SITE_OHM
    }
}

/// The zeros of one board and one net. All or none.
pub type Zeros = [Ratio; PLACES];

fn tone() -> ContactTone {
    let full = REFERENCE_MICROVOLTS as f64 / GAIN as f64;
    // Fixed settings, in range: every test that builds a check shows it.
    match ContactTone::new(SAMPLES_PER_CYCLE, CYCLES, full * OVERLOAD) {
        Ok(tone) => tone,
        Err(_) => unreachable!(),
    }
}

/// What a step found, and what comes next.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Done {
    /// Go on with [`Check::driven`]'s new electrode.
    Next,
    All,
    Fault(Stop),
}

pub struct Check {
    zeros: Option<Zeros>,
    driven: usize,
    /// The electrode, the known resistor, and the bias electrode.
    tones: [ContactTone; 3],
    next: Option<u32>,
    found: [Option<Reading>; PLACES],
}

impl Check {
    pub fn new(zeros: Option<Zeros>) -> Check {
        Check { zeros, driven: 0, tones: [tone(); 3], next: None, found: [None; PLACES] }
    }

    /// The electrode that carries the current now: the nine sites, then the reference.
    pub fn driven(&self) -> Place {
        Place::at(self.driven).unwrap_or(Place::Reference)
    }

    pub fn step(&self, first: u32) -> Step {
        let driven = self.driven();
        Step { driven, first, picoamperes: PICOAMPERES, samples_per_cycle: SAMPLES_PER_CYCLE, before_ohm: before(driven) }
    }

    /// Take a sample. A gap starts the step again, for its cycles no longer line up.
    pub fn push(&mut self, f: &Frame) -> Option<Done> {
        if self.next.is_some_and(|n| n != f.number) {
            self.tones = [tone(); 3];
        }
        self.next = Some(f.number.wrapping_add(1));
        let channel = match self.driven() {
            Place::Channel(c) => c as usize,
            // The reference is common to every channel; the site with the least in its own path shows it best.
            _ => self.best_site(),
        };
        let inputs = [f.channels[channel], f.sense, f.bias];
        let mut full = false;
        for (tone, v) in self.tones.iter_mut().zip(inputs) {
            full = tone.push(microvolts(v));
        }
        if !full {
            return None;
        }
        self.next = None;
        let [Some(at), Some(sense), Some(bias)] = core::mem::replace(&mut self.tones, [tone(); 3]).map(|t| t.voltage()) else {
            return None;
        };
        Some(self.judge(at, sense, bias))
    }

    fn judge(&mut self, at: Voltage, sense: Voltage, bias: Voltage) -> Done {
        let driven = self.driven();
        let reading = self.reading(driven, at, sense);
        self.found[driven.index()] = Some(reading);
        // The sine part of a switched current is 4/pi of it.
        let nominal = PICOAMPERES as f64 / 1e6 * SENSE_OHM as f64 * core::f64::consts::FRAC_1_PI * 4.0;
        if sense.microvolts() - sense.doubt > nominal * (1.0 + CURRENT_PART) {
            return Done::Fault(Stop::TestCurrent);
        }
        // Less is an electrode that does not touch, unless it is so at every site.
        let good = !sense.overloaded && sense.microvolts() >= nominal * (1.0 - CURRENT_PART);
        if good && self.found[Place::Bias.index()].is_none() {
            self.found[Place::Bias.index()] = Some(self.reading(Place::Bias, bias, sense));
        }
        if self.found.iter().flatten().any(|r| r.above_zero_ohm().is_some_and(|ohm| ohm <= SHORT_OHM)) {
            return Done::Fault(Stop::ResistorShort);
        }
        if self.driven == CHANNELS - 1 && self.found[Place::Bias.index()].is_none() {
            // The current got home from no site: the bias electrode is off, or the current is dead. Nothing can be judged.
            return Done::Fault(Stop::TestCurrent);
        }
        if self.driven == Place::Reference.index() {
            return Done::All;
        }
        self.driven += 1;
        Done::Next
    }

    fn reading(&self, place: Place, at: Voltage, sense: Voltage) -> Reading {
        // Under 0.2 V in nanovolts. The cast holds at the ends.
        let nanovolts = |v: f64| (v * 1000.0) as u32;
        // The reference stands on the other side of every channel, so its voltage has the other sign.
        let sign = if place == Place::Reference { -1000.0 } else { 1000.0 };
        let (in_phase, quadrature) = at.against(&sense);
        Reading {
            place,
            overloaded: at.overloaded || sense.overloaded,
            in_phase: (in_phase * sign) as i32,
            quadrature: (quadrature * sign) as i32,
            doubt: nanovolts(at.doubt),
            sense_nanovolts: nanovolts(sense.microvolts()),
            sense_doubt: nanovolts(sense.doubt),
            sense_ohm: SENSE_OHM,
            zero: self.zeros.map(|z| z[place.index()]),
        }
    }

    fn best_site(&self) -> usize {
        (0..CHANNELS).min_by_key(|c| self.found[*c].and_then(|r| r.ratio()).map_or(i32::MAX, |r| r.real)).unwrap_or(0)
    }

    pub fn found(&self) -> &[Option<Reading>; PLACES] {
        &self.found
    }

    /// The ratios just measured, as zeros. Refused when one is missing or is not what the resistors give, so a net on a head or a
    /// broken net is not taken for 0 ohm, and one so far under it that a resistor may be shorted is said. **It cannot tell a few kohm of contact from
    /// none:** the bench must see to that.
    pub fn as_zeros(&self) -> Result<Zeros, Stop> {
        let mut zeros = [Ratio { real: 0, imaginary: 0 }; PLACES];
        let mut fault = None;
        for (i, (to, reading)) in zeros.iter_mut().zip(&self.found).enumerate() {
            let (Some(ratio), Some(place)) = (reading.as_ref().and_then(|r| r.ratio()), Place::at(i)) else {
                fault = fault.or(Some(Stop::Zero));
                continue;
            };
            let built = before(place) as f64 / SENSE_OHM as f64 * 1e6;
            let off = ratio.real as f64 - built;
            if off * SENSE_OHM as f64 / 1e6 <= SHORT_OHM as f64 {
                return Err(Stop::ResistorShort);
            }
            if off.abs() > built * ZERO_PART || (ratio.imaginary as f64).abs() > built * ZERO_PART {
                fault = Some(Stop::Zero);
            }
            *to = ratio;
        }
        fault.map_or(Ok(zeros), Err)
    }

    /// Every electrode, the reference and the bias were measured and are good enough by the app's own rule and limits. Bench only, at 0 ohm.
    pub fn all_good(&self) -> bool {
        let good = |r: &Option<Reading>| {
            let judged = r.as_ref().map(|r| judge_reading(r, ContactLimits::DEMONSTRATOR));
            matches!(judged, Some(Ok(Some(Judged { contact: Contact::GoodEnough, .. }))))
        };
        self.found.iter().all(good)
    }
}
