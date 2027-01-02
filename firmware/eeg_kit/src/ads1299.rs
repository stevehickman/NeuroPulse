//! The two converters as one nine-channel amplifier (NP-FW-HUB-001 §8.2a; `REQ-FWEEG-01` to `-05`).
//!
//! Figures and names are TI's data sheet SBAS499C and `hardware/design/demonstrator/demonstrator.md` §5. U1 makes the clock for
//! both, so their samples stay in step.
//!
//! # Sample numbers
//! A sample's number comes from the count of data-ready falls, and where falls were missed, from the crystal. A sample that was
//! lost, came late or came with a wrong status word leaves its number unused. **Nothing is ever filled in.**

use neurone_npps_channel::eeg_message::{Sample, CHANNELS};
use neurone_npps_channel::kit_message::{Place, Stop};

use crate::board::{Board, Broken, Chip, Pin};

pub const RATE_HZ: u16 = 500;
pub const GAIN: u8 = 24;
/// The converters' own reference.
pub const REFERENCE_MICROVOLTS: u32 = 4_500_000;
/// Microseconds between samples.
pub const PERIOD: u64 = 1_000_000 / RATE_HZ as u64;

/// U1's inputs 1 to 8 in the EEG message's order (Fp1 Fp2 F3 F4 C3 C4 P3 P4 Oz), from the board's net list:
/// Fp1 F3 C3 P3 P4 C4 F4 Fp2. Oz is U2's first input.
const U1_ORDER: [usize; 8] = [0, 2, 4, 6, 7, 5, 3, 1];
const OZ: usize = 8;

/// `UC-490`. How long a converter may be silent, or its status words wrong in a row, before the kit gives up: 0.1 s, 50 samples.
const SILENT: u64 = 100_000;
const BAD_IN_A_ROW: u32 = 50;
/// `UC-490`. The true rate may differ from the stated one by this part. TI gives the converter's clock ±2.5 % over its temperatures.
const RATE_PART: u64 = 33; // one part in 33, 3 %
/// `UC-490`. Samples thrown away after a change of settings, for the board's own filters.
const SETTLE: u32 = 128;

mod command {
    pub const RESET: u8 = 0x06;
    pub const RDATAC: u8 = 0x10;
    pub const SDATAC: u8 = 0x11;
    pub const RREG: u8 = 0x20;
    pub const WREG: u8 = 0x40;
}
/// Register addresses (SBAS499C, table 11).
pub mod register {
    pub const ID: u8 = 0x00;
    pub const CONFIG1: u8 = 0x01;
    pub const CONFIG2: u8 = 0x02;
    pub const CONFIG3: u8 = 0x03;
    pub const LOFF: u8 = 0x04;
    pub const CH1SET: u8 = 0x05;
    pub const LOFF_SENSP: u8 = 0x0F;
    pub const GPIO: u8 = 0x14;
    pub const LAST: u8 = 0x17;
}

/// The registers this program writes, first and count. The two status registers are read-only, and U2 has no channels 5 to 8.
const WRITTEN: [&[(u8, usize)]; 2] = [&[(0x01, 17), (0x14, 4)], &[(0x01, 8), (0x0D, 5), (0x14, 4)]];
/// The low five bits of the ID register.
const IDS: [u8; 2] = [0x1E, 0x1C];

const TEST: u8 = 0x65;
const ELECTRODE: u8 = 0x60;
/// Half the converter's own supply, at gain 1 (channels 1 and 2 only; 3 and 4 show the digital supply).
const SUPPLY: u8 = 0x03;

/// What the converters are set up to read.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Mode {
    TestSignal,
    /// The test current flows through one electrode.
    Contact(Place),
    Electrodes,
}

/// Every register of one chip, as it must read back.
pub fn settings(chip: Chip, mode: Mode) -> [u8; register::LAST as usize + 1] {
    use register::*;
    let mut r = [0; LAST as usize + 1];
    // 500 samples a second, each chip read on its own; U1 also gives out its clock.
    r[CONFIG1 as usize] = if chip == Chip::U1 { 0xF5 } else { 0xD5 };
    // The test signal: 1.875 mV each way, once a second.
    r[CONFIG2 as usize] = if mode == Mode::TestSignal { 0xD0 } else { 0xC0 };
    // The converter's own reference on; its bias amplifier off, for this board drives no bias.
    r[CONFIG3 as usize] = 0xE0;
    // 6 nA, switched at 1/64 of the sample rate.
    r[LOFF as usize] = 0x01;
    let input = if mode == Mode::TestSignal { TEST } else { ELECTRODE };
    match chip {
        Chip::U1 => r[CH1SET as usize..][..8].fill(input),
        // Oz; the reference's own input; the test current across the known resistor; the bias electrode.
        Chip::U2 => r[CH1SET as usize..][..4].copy_from_slice(&[input, SUPPLY, input, input]),
    }
    if let Mode::Contact(place) = mode {
        match (chip, place) {
            (Chip::U1, Place::Channel(c)) => {
                if let Some(input) = U1_ORDER.iter().position(|to| *to == c as usize) {
                    r[LOFF_SENSP as usize] = 1 << input;
                }
            }
            (Chip::U2, Place::Channel(c)) if c as usize == OZ => r[LOFF_SENSP as usize] = 1,
            (Chip::U2, Place::Reference) => {
                r[CH1SET as usize + 1] = ELECTRODE;
                r[LOFF_SENSP as usize] = 2;
            }
            _ => {}
        }
    }
    // The chip's four spare pins stay inputs. SRB1 off, no bias input, no comparator: all 0.
    r[GPIO as usize] = 0x0F;
    r
}

/// The bits of a register that must read back as written: not the bias sense's result, nor the levels on the spare pins.
fn read_back(address: usize) -> u8 {
    match address as u8 {
        register::CONFIG3 => 0xFE,
        register::GPIO => 0x0F,
        _ => 0xFF,
    }
}

/// One sample of everything, in the converters' own steps.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Frame {
    pub number: u32,
    pub channels: Sample,
    /// U2's second input: the reference, or half the supply at gain 1.
    pub second: i32,
    /// The test current across the known resistor.
    pub sense: i32,
    pub bias: i32,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Taken {
    Nothing,
    Frame(Frame),
    Fault(Stop),
}

/// The falls of one converter since it was last looked at, and the window its rate is measured over.
#[derive(Debug, Clone, Copy, Default)]
struct Watch {
    count: u32,
    micros: u64,
    from: Option<(u32, u64)>,
}

impl Watch {
    /// The rate, once in each second. False when it is not the stated one.
    fn rate_ok(&mut self, count: u32, micros: u64) -> bool {
        let Some((c, t)) = self.from else {
            self.from = Some((count, micros));
            return true;
        };
        let elapsed = micros.saturating_sub(t);
        if elapsed < 1_000_000 {
            return true;
        }
        self.from = Some((count, micros));
        let nominal = elapsed / PERIOD;
        (count.wrapping_sub(c) as u64).abs_diff(nominal) <= nominal / RATE_PART
    }
}

pub struct Amplifier {
    /// The bytes read from U2 for each sample: 15 or 27. TI's text gives only the eight-channel part's 216 bits, and its flow chart 24
    /// for each channel and 24 more, so 15 is likely. Either works: the four channels come first, and the select line ends the reading.
    second_frame: usize,
    running: bool,
    mode: Mode,
    next: u32,
    settle_until: u32,
    /// The crystal at the last numbered moment.
    at: u64,
    watch: [Watch; 2],
    bad_in_a_row: u32,
    /// Samples the converters made that were not read whole, since [`Amplifier::renumber`].
    lost: u32,
}

impl Amplifier {
    pub fn new(second_frame: usize) -> Amplifier {
        Amplifier {
            second_frame: second_frame.clamp(15, 27),
            running: false,
            mode: Mode::Electrodes,
            next: 0,
            settle_until: 0,
            at: 0,
            watch: [Watch::default(); 2],
            bad_in_a_row: 0,
            lost: 0,
        }
    }

    pub fn lost(&self) -> u32 {
        self.lost
    }

    /// The number the next sample will have, or more.
    pub fn next(&self) -> u32 {
        self.next
    }

    /// Number from 0 again: a new session.
    pub fn renumber(&mut self, now: u64) {
        self.next = 0;
        self.lost = 0;
        self.at = now;
    }

    /// Power up both converters and see that each is itself (SBAS499C §10.1.2, figure 67; the waits are the bench reader's).
    pub fn power_up<B: Board>(&mut self, b: &mut B) -> Result<(), Stop> {
        self.running = false;
        b.set(Pin::Start, false);
        b.set(Pin::Reset, false);
        b.set(Pin::PowerDown, false);
        b.wait_micros(1_000);
        b.set(Pin::PowerDown, true);
        b.set(Pin::Reset, true);
        // TI: 2^18 clocks, 0.13 s.
        b.wait_micros(200_000);
        b.set(Pin::Reset, false);
        b.wait_micros(20);
        b.set(Pin::Reset, true);
        b.wait_micros(100);
        self.command(b, Chip::U1, command::SDATAC)?;
        self.expect_id(b, Chip::U1)?;
        // U1 now gives out its clock. U2's own start-up begins only here.
        self.write(b, Chip::U1, register::CONFIG1, &mut [0, 0, 0xF5])?;
        b.wait_micros(200_000);
        self.command(b, Chip::U2, command::RESET)?;
        b.wait_micros(100);
        self.command(b, Chip::U2, command::SDATAC)?;
        self.expect_id(b, Chip::U2)?;
        self.configure(b, Mode::Electrodes)?;
        // The references settle: TI, 0.15 s.
        b.wait_micros(200_000);
        Ok(())
    }

    /// Power off, both.
    pub fn power_down<B: Board>(&mut self, b: &mut B) {
        self.running = false;
        b.set(Pin::Start, false);
        b.set(Pin::PowerDown, false);
    }

    /// Set both up and start them. The numbers go on from before, past the time this takes, so a change of mode is a gap.
    pub fn run<B: Board>(&mut self, b: &mut B, mode: Mode) -> Result<(), Stop> {
        self.stop(b)?;
        self.configure(b, mode)?;
        for chip in [Chip::U1, Chip::U2] {
            self.command(b, chip, command::RDATAC)?;
        }
        let now = b.micros();
        let past = (now.saturating_sub(self.at) / PERIOD).max(1);
        self.next = self.next.saturating_add(u32::try_from(past).unwrap_or(u32::MAX));
        self.at = now;
        self.settle_until = self.next.saturating_add(SETTLE);
        self.bad_in_a_row = 0;
        self.watch = b.beats().map(|beats| Watch { count: beats.count, micros: now, from: None });
        self.running = true;
        b.set(Pin::Start, true);
        Ok(())
    }

    /// Stop both. A stop that did not reach a converter is an error, is said, and is tried again by the next call (`REQ-FWEEG-01`).
    pub fn stop<B: Board>(&mut self, b: &mut B) -> Result<(), Stop> {
        b.set(Pin::Start, false);
        let first = self.command(b, Chip::U1, command::SDATAC);
        let second = self.command(b, Chip::U2, command::SDATAC);
        first.and(second)?;
        self.running = false;
        Ok(())
    }

    pub fn is_running(&self) -> bool {
        self.running
    }

    /// The next sample, if there is one. Call it at least 500 times a second; a late call costs samples, which it counts.
    pub fn take<B: Board>(&mut self, b: &mut B) -> Taken {
        if !self.running {
            return Taken::Nothing;
        }
        let mut beats = b.beats();
        if beats[0].count != self.watch[0].count && beats[1].count == self.watch[1].count {
            // Both fall within a microsecond, but one interrupt runs before the other.
            b.wait_micros(20);
            beats = b.beats();
        }
        let now = b.micros();
        for (w, beat) in self.watch.iter().zip(beats) {
            if beat.count == w.count && now.saturating_sub(w.micros) > SILENT {
                return Taken::Fault(Stop::Silent);
            }
        }
        if beats[0].count == self.watch[0].count {
            return Taken::Nothing;
        }
        let fresh = beats[1].count != self.watch[1].count;
        // A fall the interrupt missed still shows in the crystal's time.
        let falls = beats[0].count.wrapping_sub(self.watch[0].count) as u64;
        let since = beats[0].micros.saturating_sub(self.watch[0].micros);
        let first = self.watch[0].from.is_none();
        let steps = if first { falls } else { falls.max((since + PERIOD / 2) / PERIOD) };
        let mut rate_ok = true;
        for (w, beat) in self.watch.iter_mut().zip(beats) {
            if beat.count != w.count {
                (w.count, w.micros) = (beat.count, beat.micros);
                rate_ok &= w.rate_ok(beat.count, beat.micros);
            }
        }
        if !rate_ok {
            return Taken::Fault(Stop::Rate);
        }
        let skipped = u32::try_from(steps - 1).unwrap_or(u32::MAX);
        let number = self.next.saturating_add(skipped);
        self.next = number.saturating_add(1);
        self.at = beats[0].micros;
        let settling = number < self.settle_until;
        if !settling {
            self.lost = self.lost.saturating_add(skipped);
        }
        match self.read(b, beats[0].count, fresh) {
            Ok(Some(mut frame)) => {
                self.bad_in_a_row = 0;
                frame.number = number;
                if settling {
                    Taken::Nothing
                } else {
                    Taken::Frame(frame)
                }
            }
            Ok(None) => {
                self.bad_in_a_row += 1;
                if !settling {
                    self.lost = self.lost.saturating_add(1);
                }
                if self.bad_in_a_row >= BAD_IN_A_ROW {
                    Taken::Fault(Stop::Status)
                } else {
                    Taken::Nothing
                }
            }
            Err(Broken) => Taken::Fault(Stop::Setup),
        }
    }

    /// Read both frames. `None`: not a whole, good sample of both.
    fn read<B: Board>(&mut self, b: &mut B, beat: u32, fresh: bool) -> Result<Option<Frame>, Broken> {
        let mut u1 = [0; 27];
        let mut u2 = [0; 27];
        b.exchange(Chip::U1, &mut u1)?;
        b.exchange(Chip::U2, &mut u2[..self.second_frame])?;
        // The next sample came while this one was read, so its bytes may be of both.
        let late = b.beats()[0].count != beat;
        // The status word starts 1100 (SBAS499C §9.4.4.2). A dead or loose line gives all ones or all zeros.
        let bad = [&u1, &u2].into_iter().any(|f| f[0] >> 4 != 0b1100);
        if late || bad || !fresh {
            return Ok(None);
        }
        let at = |f: &[u8; 27], i: usize| i32::from_be_bytes([f[3 + 3 * i], f[4 + 3 * i], f[5 + 3 * i], 0]) >> 8;
        let mut channels = [0; CHANNELS];
        for (input, to) in U1_ORDER.into_iter().enumerate() {
            channels[to] = at(&u1, input);
        }
        channels[OZ] = at(&u2, 0);
        Ok(Some(Frame { number: 0, channels, second: at(&u2, 1), sense: at(&u2, 2), bias: at(&u2, 3) }))
    }

    fn configure<B: Board>(&mut self, b: &mut B, mode: Mode) -> Result<(), Stop> {
        for chip in [Chip::U1, Chip::U2] {
            let want = settings(chip, mode);
            for &(first, count) in WRITTEN[chip as usize] {
                let first_at = first as usize;
                let mut bytes = [0; 2 + 17];
                bytes[2..2 + count].copy_from_slice(&want[first_at..first_at + count]);
                self.write(b, chip, first, &mut bytes[..2 + count])?;
            }
            // Read back in one go, after all the writes: a write that spoiled another register shows too.
            let mut got = [0; 2 + register::LAST as usize + 1];
            got[0] = command::RREG;
            got[1] = register::LAST;
            b.exchange(chip, &mut got).map_err(|_| Stop::Setup)?;
            for &(first, count) in WRITTEN[chip as usize] {
                for a in first as usize..first as usize + count {
                    if (got[2 + a] ^ want[a]) & read_back(a) != 0 {
                        return Err(Stop::Setup);
                    }
                }
            }
        }
        self.mode = mode;
        Ok(())
    }

    pub fn mode(&self) -> Mode {
        self.mode
    }

    fn command<B: Board>(&self, b: &mut B, chip: Chip, command: u8) -> Result<(), Stop> {
        b.exchange(chip, &mut [command]).map_err(|_| Stop::Setup)
    }

    fn write<B: Board>(&self, b: &mut B, chip: Chip, first: u8, bytes: &mut [u8]) -> Result<(), Stop> {
        bytes[0] = command::WREG | first;
        bytes[1] = (bytes.len() - 3) as u8;
        b.exchange(chip, bytes).map_err(|_| Stop::Setup)
    }

    fn expect_id<B: Board>(&self, b: &mut B, chip: Chip) -> Result<(), Stop> {
        let mut bytes = [command::RREG | register::ID, 0, 0];
        b.exchange(chip, &mut bytes).map_err(|_| Stop::Setup)?;
        (bytes[2] & 0x1F == IDS[chip as usize]).then_some(()).ok_or(Stop::Setup)
    }
}

/// The converters' supply from [`Frame::second`] in every mode but [`Place::Reference`]'s: twice what it reads, at gain 1.
pub fn supply_microvolts(second: i32) -> i64 {
    second as i64 * 2 * REFERENCE_MICROVOLTS as i64 / (1 << 23)
}

/// A channel's reading in microvolts, at the gain of [`GAIN`].
pub fn microvolts(reading: i32) -> f64 {
    reading as f64 * (REFERENCE_MICROVOLTS as f64 / (GAIN as f64 * (1u32 << 23) as f64))
}

/// Looks at one second of the converters' own test signal on every channel.
pub struct TestSignalCheck {
    low: [i32; CHANNELS + 2],
    high: [i32; CHANNELS + 2],
    seen: u32,
}

/// The swing of the test signal: 1.875 mV each way.
const TEST_SWING: f64 = 3750.0;
/// `UC-490`. TI: the test signal is within 2 %, and the gain within 0.2 %. The rest is room for noise.
const TEST_PART: f64 = 0.05;
/// More than one whole cycle, which is 2^21 of the converter's clocks: 1.024 s.
const TEST_SAMPLES: u32 = 600;

impl TestSignalCheck {
    #[allow(clippy::new_without_default)]
    pub fn new() -> TestSignalCheck {
        TestSignalCheck { low: [i32::MAX; CHANNELS + 2], high: [i32::MIN; CHANNELS + 2], seen: 0 }
    }

    /// `Some` when it has seen enough: whether every channel read it right.
    pub fn push(&mut self, f: &Frame) -> Option<bool> {
        let inputs = f.channels.iter().chain([&f.sense, &f.bias]);
        for (v, (low, high)) in inputs.zip(self.low.iter_mut().zip(&mut self.high)) {
            *low = (*low).min(*v);
            *high = (*high).max(*v);
        }
        self.seen += 1;
        (self.seen >= TEST_SAMPLES).then(|| {
            self.low.iter().zip(&self.high).all(|(l, h)| {
                let swing = microvolts(h - l);
                (swing - TEST_SWING).abs() <= TEST_SWING * TEST_PART
            })
        })
    }
}

