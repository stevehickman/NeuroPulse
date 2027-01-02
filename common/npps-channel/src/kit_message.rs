//! What the EEG kit and the app say to each other beside the EEG itself: the contact check's own figures, the kit's state, why
//! it stopped, and what the app may ask for (NP-FW-HUB-001 §8.2a, `REQ-FWEEG-06`, `REQ-FWEEG-08`, `OI-SIMFW-89`).
//!
//! **It travels only as the content of a sealed message**, [`crate::hub_session::Content::Command`]. This module has no way to
//! send it. The contact figures are the wearer's: UHDR (User Health Data Record, `CLAUDE.md` §5.1).
//!
//! The first byte names the message, the rest has one length, and every number is big-endian. Anything this version does not know
//! is refused, never guessed.
//!
//! # The contact check's arithmetic
//! The amplifier's test current is only known to ±20 %, and it passes 600 kohm of protection before the electrode. So the kit
//! measures the same current as it goes home through a known resistor (201 kohm), and a contact is the **change of the ratio** of the two voltages
//! since the net was measured with 0 ohm, times the known resistor. The current drops out
//! (`hardware/design/demonstrator/demonstrator.md` §6). Both voltages come from the same samples, so the ratio has two parts: the one in step with the
//! current is a resistance, and the one a quarter of a cycle off it is a capacitor's (under 0) or a filter's.
//!
//! **Nothing here protects the wearer.** The resistors in the leads do; this only says what a measurement found.
//!
//! **PROTOTYPE GRADE** with the rest of the channel (`OI-SIMFW-84`).

use crate::eeg_message::CHANNELS;

/// The longest message here.
pub const MAX_LEN: usize = 35;
/// Every electrode: the channels, the reference and the bias.
pub const PLACES: usize = CHANNELS + 2;

/// One electrode.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Place {
    /// By the EEG message's order of channels, 0 to 8.
    Channel(u8),
    Reference,
    Bias,
}

impl Place {
    pub fn index(self) -> usize {
        match self {
            Place::Channel(c) => c as usize,
            Place::Reference => CHANNELS,
            Place::Bias => CHANNELS + 1,
        }
    }

    pub fn at(index: usize) -> Option<Place> {
        match index {
            0..CHANNELS => Some(Place::Channel(index as u8)),
            CHANNELS => Some(Place::Reference),
            _ if index == CHANNELS + 1 => Some(Place::Bias),
            _ => None,
        }
    }
}

/// One step of the contact check has begun: the samples from `first` on carry the current through `driven`, and no other.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Step {
    pub driven: Place,
    pub first: u32,
    /// The current switched in and out, as the data sheet states it. Measured only by a [`Reading`].
    pub picoamperes: u32,
    pub samples_per_cycle: u16,
    /// The resistance built in before the electrode, as designed.
    pub before_ohm: u32,
}

/// One voltage over another, in millionths: the part in step, and the part a quarter of a cycle ahead.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Ratio {
    pub real: i32,
    pub imaginary: i32,
}

/// One electrode measured: the voltage at the current's frequency there and across the known resistor, each with what may be noise.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Reading {
    pub place: Place,
    pub overloaded: bool,
    /// In step with the current, as the known resistor shows it.
    pub in_phase: i32,
    /// A quarter of a cycle ahead of it.
    pub quadrature: i32,
    /// How far off, in any direction, the two together may be.
    pub doubt: u32,
    /// Across the known resistor. No more than its doubt: nothing shows that a current flowed.
    pub sense_nanovolts: u32,
    pub sense_doubt: u32,
    pub sense_ohm: u32,
    /// The ratio of the two voltages at 0 ohm. `None`: never measured, so no contact can be worked out.
    pub zero: Option<Ratio>,
}

impl Reading {
    pub fn current_seen(&self) -> bool {
        self.sense_nanovolts > self.sense_doubt
    }

    /// The ratio of the two voltages. `None` when nothing shows a current, or the amplifier was overloaded.
    pub fn ratio(&self) -> Option<Ratio> {
        if !self.current_seen() || self.overloaded {
            return None;
        }
        let over = |v: i32| i32::try_from(v as i64 * 1_000_000 / self.sense_nanovolts as i64).ok();
        Some(Ratio { real: over(self.in_phase)?, imaginary: over(self.quadrature)? })
    }

    /// How far the resistance alone reads above its zero, in ohms, with no allowance for noise. Far below 0 is a fault in the net.
    pub fn above_zero_ohm(&self) -> Option<i64> {
        Some((self.ratio()?.real as i64 - self.zero?.real as i64) * self.sense_ohm as i64 / 1_000_000)
    }
}

/// How the kit is, about once a second.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Status {
    /// The next sample's number, and the kit's own crystal at that moment: the two together give the true sample rate.
    pub next: u32,
    pub micros: u64,
    pub battery_millivolts: u16,
    /// The converters' supply, as they measure it. 0 until measured.
    pub supply_millivolts: u16,
    pub battery_low: bool,
    /// Samples the converters made and the kit never read whole.
    pub lost: u32,
    /// Samples read and thrown away because the radio had no room. Both kinds show as gaps in the numbers.
    pub dropped: u32,
}

/// Why the kit stopped, or would not start.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum Stop {
    /// The app asked.
    Asked = 1,
    /// The converters' supply, or the battery, fell under what the converters need.
    SupplyLow = 2,
    /// A converter did not answer as itself, or did not keep a setting.
    Setup = 3,
    /// A converter stopped saying that it has a sample.
    Silent = 4,
    /// The converters' status words were wrong.
    Status = 5,
    /// The samples did not come at the stated rate.
    Rate = 6,
    /// The converters did not read their own test signal right.
    TestSignal = 7,
    /// The contact check's current was not what it should be.
    TestCurrent = 8,
    /// An electrode reads far below its zero, now or since the last [`Ask::Recheck`] that passed: a protection resistor may be shorted. **Do not wear it.**
    ResistorShort = 9,
    /// The zero could not be measured or kept.
    Zero = 10,
    /// The radio link carries messages too short for one sample.
    LinkTooSmall = 11,
    /// The net is not plugged into the box.
    NetOut = 12,
    /// No zeros are kept, so a shorted resistor could not be seen: no electrodes until the bench has measured them.
    NoZeros = 13,
    /// The zeros the app asked for are measured and kept.
    ZerosKept = 14,
    /// The bench's check found every electrode good enough, and a possible short is no longer remembered.
    NetPassed = 15,
    /// The bench's check did not. What was remembered still is.
    NetNotPassed = 16,
}

impl Stop {
    pub const ALL: [Stop; 16] = [
        Stop::Asked,
        Stop::SupplyLow,
        Stop::Setup,
        Stop::Silent,
        Stop::Status,
        Stop::Rate,
        Stop::TestSignal,
        Stop::TestCurrent,
        Stop::ResistorShort,
        Stop::Zero,
        Stop::LinkTooSmall,
        Stop::NetOut,
        Stop::NoZeros,
        Stop::ZerosKept,
        Stop::NetPassed,
        Stop::NetNotPassed,
    ];
}

/// What the app may ask of a kit in a session. Without any, a session runs the contact check and then sends EEG, if the kit may do that at all.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum Ask {
    CheckContact = 1,
    Electrodes = 2,
    /// Not while a net is plugged in that the contact check has not been through in this session.
    TestSignal = 3,
    /// Bench only, with 0 ohm at every electrode: measure and keep the zeros of this board and this net. The session ends with it.
    StoreZeros = 4,
    Stop = 5,
    /// Bench only, the same way: check every electrode, and forget a possible short if all are good enough. The session ends with it.
    Recheck = 6,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum KitMessage {
    Step(Step),
    Reading(Reading),
    Status(Status),
    Stopped(Stop),
    Ask(Ask),
}

/// A message that is cut, too long, or not one this version knows.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct NotKnown;

const STEP: u8 = 1;
const READING: u8 = 2;
const STATUS: u8 = 3;
const STOPPED: u8 = 4;
const ASK: u8 = 5;

struct Writer<'a>(&'a mut [u8; MAX_LEN], usize);

impl Writer<'_> {
    fn put(&mut self, bytes: &[u8]) -> &mut Self {
        self.0[self.1..self.1 + bytes.len()].copy_from_slice(bytes);
        self.1 += bytes.len();
        self
    }
}

struct Reader<'a>(&'a [u8]);

impl Reader<'_> {
    fn take<const N: usize>(&mut self) -> Result<[u8; N], NotKnown> {
        let (head, rest) = self.0.split_first_chunk().ok_or(NotKnown)?;
        self.0 = rest;
        Ok(*head)
    }
    fn u8(&mut self) -> Result<u8, NotKnown> {
        self.take().map(|[b]| b)
    }
    fn u16(&mut self) -> Result<u16, NotKnown> {
        self.take().map(u16::from_be_bytes)
    }
    fn u32(&mut self) -> Result<u32, NotKnown> {
        self.take().map(u32::from_be_bytes)
    }
    fn i32(&mut self) -> Result<i32, NotKnown> {
        self.take().map(i32::from_be_bytes)
    }
    fn flag(&mut self) -> Result<bool, NotKnown> {
        match self.u8()? {
            0 => Ok(false),
            1 => Ok(true),
            _ => Err(NotKnown),
        }
    }
    fn place(&mut self) -> Result<Place, NotKnown> {
        Place::at(self.u8()? as usize).ok_or(NotKnown)
    }
}

impl KitMessage {
    /// Write it into `out`, and return its length.
    pub fn write(&self, out: &mut [u8; MAX_LEN]) -> usize {
        let mut w = Writer(out, 0);
        match self {
            KitMessage::Step(s) => w
                .put(&[STEP, s.driven.index() as u8])
                .put(&s.first.to_be_bytes())
                .put(&s.picoamperes.to_be_bytes())
                .put(&s.samples_per_cycle.to_be_bytes())
                .put(&s.before_ohm.to_be_bytes()),
            KitMessage::Reading(r) => w
                .put(&[READING, r.place.index() as u8, r.overloaded as u8])
                .put(&r.in_phase.to_be_bytes())
                .put(&r.quadrature.to_be_bytes())
                .put(&r.doubt.to_be_bytes())
                .put(&r.sense_nanovolts.to_be_bytes())
                .put(&r.sense_doubt.to_be_bytes())
                .put(&r.sense_ohm.to_be_bytes())
                // 0 says none: no real path has it.
                .put(&r.zero.map_or(0, |z| z.real).to_be_bytes())
                .put(&r.zero.map_or(0, |z| z.imaginary).to_be_bytes()),
            KitMessage::Status(s) => w
                .put(&[STATUS, s.battery_low as u8])
                .put(&s.next.to_be_bytes())
                .put(&s.micros.to_be_bytes())
                .put(&s.battery_millivolts.to_be_bytes())
                .put(&s.supply_millivolts.to_be_bytes())
                .put(&s.lost.to_be_bytes())
                .put(&s.dropped.to_be_bytes()),
            KitMessage::Stopped(why) => w.put(&[STOPPED, *why as u8]),
            KitMessage::Ask(what) => w.put(&[ASK, *what as u8]),
        }
        .1
    }

    pub fn read(plain: &[u8]) -> Result<KitMessage, NotKnown> {
        let mut r = Reader(plain);
        let message = match r.u8()? {
            STEP => KitMessage::Step(Step {
                driven: r.place()?,
                first: r.u32()?,
                picoamperes: r.u32()?,
                samples_per_cycle: r.u16()?,
                before_ohm: r.u32()?,
            }),
            READING => KitMessage::Reading(Reading {
                place: r.place()?,
                overloaded: r.flag()?,
                in_phase: r.i32()?,
                quadrature: r.i32()?,
                doubt: r.u32()?,
                sense_nanovolts: r.u32()?,
                sense_doubt: r.u32()?,
                sense_ohm: r.u32()?,
                zero: Some(Ratio { real: r.i32()?, imaginary: r.i32()? }).filter(|z| z.real != 0),
            }),
            STATUS => KitMessage::Status(Status {
                battery_low: r.flag()?,
                next: r.u32()?,
                micros: r.take().map(u64::from_be_bytes)?,
                battery_millivolts: r.u16()?,
                supply_millivolts: r.u16()?,
                lost: r.u32()?,
                dropped: r.u32()?,
            }),
            STOPPED => {
                let why = r.u8()?;
                KitMessage::Stopped(Stop::ALL.into_iter().find(|s| *s as u8 == why).ok_or(NotKnown)?)
            }
            ASK => KitMessage::Ask(match r.u8()? {
                1 => Ask::CheckContact,
                2 => Ask::Electrodes,
                3 => Ask::TestSignal,
                4 => Ask::StoreZeros,
                5 => Ask::Stop,
                6 => Ask::Recheck,
                _ => return Err(NotKnown),
            }),
            _ => return Err(NotKnown),
        };
        r.0.is_empty().then_some(message).ok_or(NotKnown)
    }
}
