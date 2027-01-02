//! The bench check that the kit reads a brain signal at all: with the eyes closed, the EEG at the back of the head gains strength
//! between 8 and 12 Hz (NP-SIM-FW-001 §39.8, `REQ-SIMFW-51`; `hardware/design/demonstrator/demonstrator.md` §2).
//!
//! **It checks the kit. It says nothing about the wearer.** Not their health, sleep, mood, attention or ability. Some healthy
//! people show little or no rise, so no rise is not a fault in the kit either, and never one in the person. Its numbers are not
//! shown to an audience, not kept as a score and not used to steer anything. They are the wearer's all the same: UHDR
//! (`CLAUDE.md` §5.1).
//!
//! The strength beside the band is given with it, because a clenched jaw or a moving lead raises everything at once. Only a rise that
//! the neighbours do not share counts. What makes a pass is the test plan's to say, not this module's.

use crate::eeg_math::Tones;

/// 8 to 12 Hz, then the neighbours: 4 to 6 and 14 to 16 Hz (`UC-480`). A tone at 8 or 12 Hz spreads 1 Hz to each side under the window,
/// so 7 and 13 Hz belong to neither.
const HZ: [u32; 11] = [8, 9, 10, 11, 12, 4, 5, 6, 14, 15, 16];
const BAND: usize = 5;

/// A setting that cannot work.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BadRate;

/// Mean power, in square microvolts for each hertz.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Powers {
    pub band: f64,
    pub neighbours: f64,
    /// How many whole seconds they are the mean of.
    pub seconds: u32,
}

/// One channel, a second at a time.
#[derive(Debug, Clone, Copy)]
pub struct EyesClosedCheck {
    empty: Tones<11>,
    now: Tones<11>,
    band: f64,
    neighbours: f64,
    seconds: u32,
}

impl EyesClosedCheck {
    /// At least 40 samples a second, so that 16 Hz is well inside what the rate can carry.
    pub fn new(rate_hz: u16) -> Result<EyesClosedCheck, BadRate> {
        if rate_hz < 40 {
            return Err(BadRate);
        }
        let empty = Tones::new(rate_hz as u32, HZ);
        Ok(EyesClosedCheck { empty, now: empty, band: 0.0, neighbours: 0.0, seconds: 0 })
    }

    /// Take a sample in microvolts, unfiltered. One that is not a finite number is a lost one.
    pub fn push(&mut self, microvolts: f64) {
        if !microvolts.is_finite() {
            return self.gap();
        }
        if self.now.push(microvolts) {
            let squares = self.now.squares();
            let sum = |s: &[f64]| s.iter().sum::<f64>();
            self.band += sum(&squares[..BAND]);
            self.neighbours += sum(&squares[BAND..]);
            self.seconds += 1;
            self.now = self.empty;
        }
    }

    /// Samples are missing here: the second they fall in is left out.
    pub fn gap(&mut self) {
        self.now = self.empty;
    }

    /// `None` until one whole second is in.
    pub fn powers(&self) -> Option<Powers> {
        // A sine's power is half its amplitude squared, and the window spreads it over three bins that add up to 3/2 of it.
        let mean = |sum: f64, bins: usize| sum / (3.0 * bins as f64 * self.seconds as f64);
        (self.seconds > 0).then(|| Powers {
            band: mean(self.band, BAND),
            neighbours: mean(self.neighbours, HZ.len() - BAND),
            seconds: self.seconds,
        })
    }
}
