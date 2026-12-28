//! From an amplifier's readings to a trace on a screen (NP-SIM-FW-001 §39.6, `REQ-SIMFW-47` to `REQ-SIMFW-49`).
//!
//! **Everything here is the wearer's: UHDR** (User Health Data Record, `CLAUDE.md` §5.1). Nothing here sends or keeps it.
//!
//! - **The picture only.** [`Traces`] takes the raw readings by reference and gives new numbers for the screen. A recording
//!   keeps the raw readings. Nothing may be measured on, or stored from, a filtered trace as if it were the signal.
//! - **A lost sample is a gap.** [`Gaps`] finds it from the sample numbers. No value is ever made up for it, and the filters
//!   start again after it, because what they remember is from before it.
//! - **How many channels** there are, the gain and the rate are the caller's: none is fixed here.
//!
//! # The filters, and what they do to the picture
//! | filter | what it takes away | what else it does |
//! |--------|--------------------|-------------------|
//! | drift: first order, high-pass | slow drift below `drift_hz`; an electrode's steady level, whole | moves slow waves earlier: at 0.5 Hz by 27° at 1 Hz (74 ms), 2.9° at 10 Hz (0.8 ms) |
//! | top: second order, low-pass, only when asked for | what is faster than `top_hz` | moves waves later: at 30 Hz by 28° at 10 Hz (7.8 ms) |
//! | mains: second order, a notch `notch_width_hz` wide | 50 or 60 Hz | moves waves by about 1° at 10 Hz and by up to 90° beside the notch. The mains' 2nd and higher multiples stay |
//!
//! All work forwards only, a sample at a time, so timing read off a trace is wrong by that much. After a start or a gap
//! they need time to settle, and every step says whether they have: `settling` holds until what the start left behind is
//! under 1 % of what it was.
//!
//! **A filter hides hum; it does not make the signal good.** So the noise check is on the reading before the mains filter.
//!
//! No result can be a NaN or an infinity: readings are whole numbers of 24 bits, the scale is checked, and the filters
//! are stable for every setting [`Traces::new`] accepts.

use core::f64::consts::{LN_10, PI, SQRT_2};

use crate::eeg_math::sin_cos;
use crate::eeg_message::Description;

// ─── gaps ──────────────────────────────────────────────────────────────────────────────────────────────────────────────

/// Samples that never came: `missing` of them, from number `first`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Gap {
    pub first: u32,
    pub missing: u32,
}

/// A sample number already passed. The receiver's place does not move.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct NotNext;

/// Finds lost samples from their numbers. The kit counts from 0 at the start of the session, so samples lost before the
/// first message are a gap too.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct Gaps {
    /// Wider than a number, because the one after the last does not fit in 32 bits.
    next: u64,
}

impl Gaps {
    /// The next `count` samples are numbered from `first`. `Some` when samples before them are missing.
    pub fn take(&mut self, first: u32, count: u32) -> Result<Option<Gap>, NotNext> {
        let missing = (first as u64).checked_sub(self.next).ok_or(NotNext)?;
        let gap = (missing > 0).then_some(Gap { first: self.next as u32, missing: missing as u32 });
        self.next = first as u64 + count as u64;
        Ok(gap)
    }
}

// ─── settings ──────────────────────────────────────────────────────────────────────────────────────────────────────────

/// The mains frequency to take out of the picture.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Mains {
    Hz50,
    Hz60,
}

impl Mains {
    pub fn hz(self) -> f64 {
        match self {
            Mains::Hz50 => 50.0,
            Mains::Hz60 => 60.0,
        }
    }
}

/// The filters of the picture. A screen that shows a filtered trace names them.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct DisplayFilter {
    /// Slower than this is drift, and taken away. A sine at this frequency keeps 71 % of its size.
    pub drift_hz: f64,
    /// `None`: hum is left in.
    pub mains: Option<Mains>,
    /// How wide the notch is, between the two frequencies that keep 71 %.
    pub notch_width_hz: f64,
    /// Faster than this is taken away; a sine at this frequency keeps 71 %. `None`: left in.
    pub top_hz: Option<f64>,
}

impl DisplayFilter {
    /// The demonstrator's: `UC-477`. The width leaves room for the amplifier's own clock, 0.5 % off at worst (SBAS499C, p. 10):
    /// 60 Hz then reads as 59.7 to 60.3 and still falls to about 15 %.
    pub fn demonstrator(mains: Option<Mains>) -> DisplayFilter {
        DisplayFilter { drift_hz: 0.5, mains, notch_width_hz: 4.0, top_hz: None }
    }

    /// 1 to 30 Hz, for a showing (`hardware/design/demonstrator/demonstrator.md` §6): the notch alone leaves the mains' multiples, 120 and 180 Hz.
    pub fn showing(mains: Option<Mains>) -> DisplayFilter {
        DisplayFilter { drift_hz: 1.0, top_hz: Some(30.0), ..DisplayFilter::demonstrator(mains) }
    }
}

/// When a channel is not worth believing. `UC-478`.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct CheckLimits {
    /// Less than this, RMS and filtered, is no signal: a broken lead, or an electrode joined to the reference by salt water.
    pub flat_uv: f64,
    /// More than this, RMS with only the average taken away, is not EEG. Hum counts: this is before the mains filter.
    pub noisy_uv: f64,
    /// A reading past this part of the full range is an overload.
    pub overload_part: f64,
    /// How many samples one judgement takes.
    pub window: u16,
}

impl CheckLimits {
    /// The demonstrator's, judged once a second.
    pub fn demonstrator(rate_hz: u16) -> CheckLimits {
        CheckLimits { flat_uv: 1.0, noisy_uv: 200.0, overload_part: 0.8, window: rate_hz }
    }
}

/// What one window of a channel showed. The first that applies, in this order.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Check {
    Overloaded,
    Noisy,
    Flat,
    /// None of the three was seen. That is not a promise that the signal is good.
    NoFaultSeen,
}

/// A setting that cannot work at this rate, or is not a number.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BadSetting;

// ─── the traces ────────────────────────────────────────────────────────────────────────────────────────────────────────

/// The filters' numbers for one rate, the same for every channel.
#[derive(Debug, Clone, Copy)]
struct Coefs {
    /// Drift filter: gain and feedback.
    drift: [f64; 2],
    /// Notch: gain, twice the cosine, and feedback.
    notch: Option<[f64; 3]>,
    /// Low-pass: gain, and two feedbacks.
    top: Option<[f64; 3]>,
}

#[derive(Debug, Clone, Copy, Default)]
struct Channel {
    before: f64,
    drift: f64,
    notch: [f64; 2],
    top: [f64; 2],
    // The window under judgement: the raw readings exactly, the filtered ones as a float.
    sum: i64,
    squares: u64,
    filtered_squares: f64,
    overloaded: bool,
    check: Option<Check>,
}

impl Channel {
    fn clear_window(&mut self) {
        (self.sum, self.squares, self.filtered_squares, self.overloaded) = (0, 0, 0.0, false);
    }
}

/// One sample of every channel, ready to draw.
#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Shown<const N: usize> {
    /// What is missing just before this sample. The screen leaves the space empty.
    pub gap: Option<Gap>,
    /// The filters have not settled since the start or the last gap: the shape here is partly theirs.
    pub settling: bool,
    /// Filtered, for the picture only.
    pub microvolts: [f64; N],
    /// Each channel's last whole window since the start or the last gap. `None`: not judged yet, which is not good news.
    pub checks: [Option<Check>; N],
}

/// The traces of `N` channels.
#[derive(Debug, Clone, Copy)]
pub struct Traces<const N: usize> {
    description: Description,
    limits: CheckLimits,
    coefs: Coefs,
    settle: u32,
    gaps: Gaps,
    /// Samples since the start or the last gap; it stops counting once the filters have settled.
    since: u32,
    /// Samples in the window under judgement.
    judged: u16,
    channels: [Channel; N],
}

impl<const N: usize> Traces<N> {
    pub fn new(description: &Description, filter: DisplayFilter, limits: CheckLimits) -> Result<Traces<N>, BadSetting> {
        let rate = description.rate_hz() as f64;
        let ok = |v: f64, below: f64| if v > 0.0 && v < below { Ok(v) } else { Err(BadSetting) };
        ok(filter.drift_hz, rate / 4.0)?;
        ok(filter.notch_width_hz, rate / 4.0)?;
        ok(limits.flat_uv, limits.noisy_uv)?;
        ok(limits.noisy_uv, f64::INFINITY)?;
        // A reading only reaches the full range by being cut there, so past it no overload would ever be seen.
        ok(limits.overload_part, 1.0)?;
        if limits.window == 0 {
            return Err(BadSetting);
        }
        let tan = |hz: f64| {
            let (s, c) = sin_cos(PI * hz / rate);
            s / c
        };
        let k = tan(filter.drift_hz);
        let drift = [1.0 / (1.0 + k), (1.0 - k) / (1.0 + k)];
        // A first-order filter's memory falls to 1 % in ln(100) time constants. The filters' times are added.
        let mut memory = 1.0 / (2.0 * PI * filter.drift_hz);
        let notch = match filter.mains {
            None => None,
            Some(mains) => {
                ok(mains.hz() + filter.notch_width_hz / 2.0, rate / 2.0)?;
                ok(filter.notch_width_hz / 2.0, mains.hz())?;
                memory += 1.0 / (PI * filter.notch_width_hz);
                let k = tan(filter.notch_width_hz);
                Some([1.0 / (1.0 + k), 2.0 * sin_cos(2.0 * PI * mains.hz() / rate).1, (1.0 - k) / (1.0 + k)])
            }
        };
        let top = match filter.top_hz {
            None => None,
            Some(hz) => {
                ok(hz, rate / 2.0)?;
                ok(filter.drift_hz, hz)?;
                memory += SQRT_2 / (2.0 * PI * hz);
                let k = tan(hz);
                let n = 1.0 / (1.0 + SQRT_2 * k + k * k);
                Some([k * k * n, 2.0 * (k * k - 1.0) * n, (1.0 - SQRT_2 * k + k * k) * n])
            }
        };
        Ok(Traces {
            description: *description,
            limits,
            coefs: Coefs { drift, notch, top },
            settle: (2.0 * LN_10 * memory * rate) as u32 + 1,
            gaps: Gaps::default(),
            since: 0,
            judged: 0,
            channels: [Channel::default(); N],
        })
    }

    /// How many samples the filters take to settle.
    pub fn settling_samples(&self) -> u32 {
        self.settle
    }

    /// Forget what the filters and checks remember. A gap does this by itself; a caller does it when the source changes.
    pub fn restart(&mut self) {
        self.since = 0;
        self.judged = 0;
        self.channels = [Channel::default(); N];
    }

    /// Take the sample with this number. One that is not later than the last is refused, and changes nothing.
    pub fn take(&mut self, number: u32, readings: &[i32; N]) -> Result<Shown<N>, NotNext> {
        let gap = self.gaps.take(number, 1)?;
        if gap.is_some() {
            self.restart();
        }
        let starting = self.since == 0;
        let settling = self.since < self.settle;
        if settling {
            self.since += 1;
        } else {
            self.judged += 1;
        }
        let window_done = self.judged == self.limits.window;
        let mut microvolts = [0.0; N];
        let mut checks = [None; N];
        for (i, c) in self.channels.iter_mut().enumerate() {
            let x = self.description.microvolts(readings[i]);
            if starting {
                // Start from the first reading, so an electrode's steady level does not swing the trace.
                c.before = x;
            }
            let y = filter(&self.coefs, c, x);
            // The checks judge what comes before the low-pass, so their limits mean the same in either band.
            microvolts[i] = low_pass(&self.coefs, c, y);
            if !settling {
                // Past 24 bits no amplifier reads; such a number still counts as the overload it is.
                let r = readings[i].clamp(-(1 << 23), (1 << 23) - 1) as i64;
                c.sum += r;
                c.squares += (r * r) as u64;
                c.filtered_squares += y * y;
                c.overloaded |= x.abs() >= self.limits.overload_part * self.description.full_scale_microvolts();
                if window_done {
                    c.check = Some(judge(c, &self.description, &self.limits));
                    c.clear_window();
                }
            }
            checks[i] = c.check;
        }
        if window_done {
            self.judged = 0;
        }
        Ok(Shown { gap, settling, microvolts, checks })
    }
}

fn filter(coefs: &Coefs, c: &mut Channel, x: f64) -> f64 {
    let [gain, feedback] = coefs.drift;
    c.drift = gain * (x - c.before) + feedback * c.drift;
    c.before = x;
    let Some([gain, cos2, feedback]) = coefs.notch else { return c.drift };
    let y = gain * c.drift + c.notch[0];
    let bend = gain * cos2;
    c.notch = [c.notch[1] - bend * c.drift + bend * y, gain * c.drift - feedback * y];
    y
}

fn low_pass(coefs: &Coefs, c: &mut Channel, x: f64) -> f64 {
    let Some([gain, one, two]) = coefs.top else { return x };
    let y = gain * x + c.top[0];
    c.top = [2.0 * gain * x - one * y + c.top[1], gain * x - two * y];
    y
}

fn judge(c: &Channel, d: &Description, l: &CheckLimits) -> Check {
    let n = l.window as f64;
    // n^2 times the variance, in whole numbers: exact, whatever steady level the readings ride on.
    let spread = (l.window as i128 * c.squares as i128 - c.sum as i128 * c.sum as i128) as f64;
    let step = d.microvolts(1);
    if c.overloaded {
        Check::Overloaded
    } else if spread * step * step > (l.noisy_uv * n) * (l.noisy_uv * n) {
        Check::Noisy
    } else if c.filtered_squares < l.flat_uv * l.flat_uv * n {
        Check::Flat
    } else {
        Check::NoFaultSeen
    }
}
