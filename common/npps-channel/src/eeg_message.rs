//! What one live EEG message holds, before `hub_session.rs` seals it (NP-SIM-FW-001 §39.3, `REQ-SIMFW-45`).
//!
//! **Everything here is the wearer's: UHDR** (User Health Data Record, `CLAUDE.md` §5.1). It leaves the kit only inside a
//! sealed message, and this module has no way to send it.
//!
//! | bytes | field |
//! |-------|-------|
//! | 4 | the number of the first sample, counted by the amplifier's own beat from the start of the session, lost samples included |
//! | 1 | how many samples follow, 1 or more, with no gap between them |
//! | 1 | the source: 1 electrodes, 2 the amplifier's test signal, 3 the contact check |
//! | 2 | contact: bit 15 says that the kit judged it; bits 0 to 8 a channel, bit 9 the reference, set when it is not to be trusted |
//! | 27 each | one sample: nine channels, each the amplifier's 24-bit two's-complement reading |
//!
//! Numbers are big-endian, as the ADS1299 sends its readings. A sample's value is the amplifier's raw reading. What it means (the
//! scale, the rate, which electrode each channel is) is the same for the whole session, so it is said once, in a sealed message
//! of its own (`REQ-SIMFW-46`, [`Description`]):
//!
//! | bytes | field |
//! |-------|-------|
//! | 4 | the amplifier's reference voltage, in microvolts |
//! | 1 | its gain |
//! | 2 | samples a second, by the amplifier's own clock: nominal, not measured |
//! | 4 | the reference electrode's name: letters and digits, filled up with zeros |
//! | 1 | how many channels follow |
//! | 4 each | each channel's electrode, in the order of the readings |
//!
//! **There is no way to get microvolts without it:** the scale is a function of a [`Description`], and has no default.
//!
//! **PROTOTYPE GRADE** with the rest of the channel (`OI-SIMFW-84`).

use crate::hub_session::{MAX_SEALED_LEN, SEAL_OVERHEAD};

/// The demonstrator's nine sites (`hardware/design/demonstrator/software/software-plan.md` §4.2).
pub const CHANNELS: usize = 9;
/// The length of one sample of every channel.
pub const SAMPLE_LEN: usize = CHANNELS * 3;
/// The fields before the samples.
pub const FIELDS_LEN: usize = 4 + 1 + 1 + 2;
/// The smallest link that carries one sample, sealed.
pub const MIN_ROOM: usize = SEAL_OVERHEAD + FIELDS_LEN + SAMPLE_LEN;

const JUDGED: u16 = 1 << 15;
const CONTACT_BITS: u16 = (1 << (CHANNELS + 1)) - 1;

/// One sample of every channel, as the amplifier read it (24 bits, sign-extended).
pub type Sample = [i32; CHANNELS];

/// Where the signal came from. Only [`Source::Electrodes`] may be shown as live.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u8)]
pub enum Source {
    Electrodes = 1,
    TestSignal = 2,
    ContactCheck = 3,
}

/// The electrodes the kit does not trust: bits 0 to 8 a channel, bit 9 the reference.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Loose(pub u16);

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Refusal {
    /// The link cannot carry one sample: it has `room` bytes for a message, and [`MIN_ROOM`] are needed.
    LinkTooSmall { room: usize },
    /// No samples, or more than one message holds.
    Count,
    /// The sample numbers would pass 2^32 (99 days at 500 a second).
    Number,
    /// A reading that does not fit the amplifier's 24 bits. It is never cut to fit.
    Reading,
    /// A contact bit that names no electrode, or one set while the kit says that it has not judged contact.
    Contact,
    /// A source this version does not know.
    Source,
    /// A length that is not the one its count gives.
    Length,
    /// The caller's buffer is too small.
    Buffer,
    /// A description with no reference voltage, no gain or no rate.
    Scale,
    /// An electrode name that is empty or not letters and digits, or one electrode named twice.
    Name,
}

/// An electrode's name in the 10-20 system, such as `Fp1` or `Oz`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Site([u8; NAME_LEN]);

/// The longest electrode name. The 10-20 system's own (`Fp1`, `FCz`, `AFz`) have three letters; its 10-10 extension has four (`FFC1`).
pub const NAME_LEN: usize = 4;

impl Site {
    pub fn new(name: &str) -> Result<Site, Refusal> {
        let mut b = [0; NAME_LEN];
        b.get_mut(..name.len()).ok_or(Refusal::Name)?.copy_from_slice(name.as_bytes());
        Site::read(b)
    }

    fn read(b: [u8; NAME_LEN]) -> Result<Site, Refusal> {
        let len = b.iter().position(|c| *c == 0).unwrap_or(NAME_LEN);
        if len > 0 && b[..len].iter().all(u8::is_ascii_alphanumeric) && b[len..].iter().all(|c| *c == 0) {
            Ok(Site(b))
        } else {
            Err(Refusal::Name)
        }
    }

    pub fn name(&self) -> &str {
        let len = self.0.iter().position(|c| *c == 0).unwrap_or(NAME_LEN);
        core::str::from_utf8(&self.0[..len]).unwrap_or_default()
    }
}

/// The fields of a description before its channels.
const DESCRIPTION_FIELDS: usize = 4 + 1 + 2 + NAME_LEN + 1;
/// The length of a description, before it is sealed.
pub const DESCRIPTION_LEN: usize = DESCRIPTION_FIELDS + CHANNELS * NAME_LEN;

/// What the readings of this session mean (`REQ-SIMFW-46`). One that exists has a scale, a rate and distinct electrodes.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Description {
    reference_microvolts: u32,
    gain: u8,
    rate_hz: u16,
    reference: Site,
    channels: [Site; CHANNELS],
}

impl Description {
    pub fn new(reference_microvolts: u32, gain: u8, rate_hz: u16, reference: Site, channels: [Site; CHANNELS]) -> Result<Description, Refusal> {
        if reference_microvolts == 0 || gain == 0 || rate_hz == 0 {
            return Err(Refusal::Scale);
        }
        let same = |a: &Site, b: &Site| a.0.eq_ignore_ascii_case(&b.0);
        if channels.iter().enumerate().any(|(i, c)| same(c, &reference) || channels[..i].iter().any(|d| same(c, d))) {
            return Err(Refusal::Name);
        }
        Ok(Description { reference_microvolts, gain, rate_hz, reference, channels })
    }

    pub fn write(&self) -> [u8; DESCRIPTION_LEN] {
        let mut out = [0; DESCRIPTION_LEN];
        out[..4].copy_from_slice(&self.reference_microvolts.to_be_bytes());
        out[4] = self.gain;
        out[5..7].copy_from_slice(&self.rate_hz.to_be_bytes());
        out[7..11].copy_from_slice(&self.reference.0);
        out[11] = CHANNELS as u8;
        for (to, c) in out[DESCRIPTION_FIELDS..].as_chunks_mut::<NAME_LEN>().0.iter_mut().zip(self.channels) {
            *to = c.0;
        }
        out
    }

    /// Read a description's content. One for another number of channels than an EEG message holds is refused.
    pub fn read(plain: &[u8]) -> Result<Description, Refusal> {
        if plain.len() < DESCRIPTION_FIELDS {
            return Err(Refusal::Length);
        }
        if plain[11] as usize != CHANNELS {
            return Err(Refusal::Count);
        }
        let b: &[u8; DESCRIPTION_LEN] = plain.try_into().map_err(|_| Refusal::Length)?;
        let mut channels = [Site([0; NAME_LEN]); CHANNELS];
        for (c, name) in channels.iter_mut().zip(b[DESCRIPTION_FIELDS..].as_chunks::<NAME_LEN>().0) {
            *c = Site::read(*name)?;
        }
        let reference = Site::read([b[7], b[8], b[9], b[10]])?;
        Description::new(u32::from_be_bytes([b[0], b[1], b[2], b[3]]), b[4], u16::from_be_bytes([b[5], b[6]]), reference, channels)
    }

    pub fn reference_microvolts(&self) -> u32 {
        self.reference_microvolts
    }
    pub fn gain(&self) -> u8 {
        self.gain
    }
    pub fn rate_hz(&self) -> u16 {
        self.rate_hz
    }
    pub fn reference(&self) -> Site {
        self.reference
    }
    pub fn channels(&self) -> &[Site; CHANNELS] {
        &self.channels
    }

    /// The largest signal the amplifier reads: its reference voltage over its gain (TI SBAS499C §9.3.1.2).
    pub fn full_scale_microvolts(&self) -> f64 {
        self.reference_microvolts as f64 / self.gain as f64
    }

    /// A reading in microvolts: one step is the full scale over 2^23 (TI SBAS499C §9.5.1, equation 8).
    pub fn microvolts(&self, reading: i32) -> f64 {
        reading as f64 * self.reference_microvolts as f64 / (self.gain as f64 * (1u32 << 23) as f64)
    }
}

/// How many samples one message carries on a link with `room` bytes for a sealed message. A link too small for one sample
/// is refused, never served by an unsealed or split message.
pub fn samples_per_message(room: usize) -> Result<usize, Refusal> {
    if room < MIN_ROOM {
        return Err(Refusal::LinkTooSmall { room });
    }
    Ok((room.min(MAX_SEALED_LEN) - SEAL_OVERHEAD - FIELDS_LEN) / SAMPLE_LEN)
}

/// Write one message into `out` and return its length. `contact` is `None` until the kit has judged it, so an unjudged
/// electrode never reads as a good one.
pub fn write(first: u32, source: Source, contact: Option<Loose>, samples: &[Sample], out: &mut [u8]) -> Result<usize, Refusal> {
    let len = FIELDS_LEN + samples.len() * SAMPLE_LEN;
    if samples.is_empty() || len + SEAL_OVERHEAD > MAX_SEALED_LEN {
        return Err(Refusal::Count);
    }
    first.checked_add(samples.len() as u32 - 1).ok_or(Refusal::Number)?;
    let contact = match contact {
        None => 0,
        Some(Loose(bits)) if bits & !CONTACT_BITS == 0 => JUDGED | bits,
        Some(_) => return Err(Refusal::Contact),
    };
    if samples.iter().flatten().any(|v| !(-(1 << 23)..1 << 23).contains(v)) {
        return Err(Refusal::Reading);
    }
    let out = out.get_mut(..len).ok_or(Refusal::Buffer)?;
    out[..4].copy_from_slice(&first.to_be_bytes());
    out[4] = samples.len() as u8;
    out[5] = source as u8;
    out[6..FIELDS_LEN].copy_from_slice(&contact.to_be_bytes());
    for (to, v) in out[FIELDS_LEN..].as_chunks_mut::<3>().0.iter_mut().zip(samples.iter().flatten()) {
        to.copy_from_slice(&v.to_be_bytes()[1..]);
    }
    Ok(len)
}

/// One EEG message, read from an opened one.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct EegMessage<'a> {
    pub first: u32,
    pub source: Source,
    /// `None` when the kit has not judged contact: unknown, not good.
    pub contact: Option<Loose>,
    readings: &'a [u8],
}

impl<'a> EegMessage<'a> {
    /// Read a message's content. Anything this version does not know is refused, never guessed.
    pub fn read(plain: &'a [u8]) -> Result<EegMessage<'a>, Refusal> {
        if plain.len() < FIELDS_LEN {
            return Err(Refusal::Length);
        }
        let (f, readings) = plain.split_at(FIELDS_LEN);
        let count = f[4];
        if count == 0 {
            return Err(Refusal::Count);
        }
        if readings.len() != count as usize * SAMPLE_LEN {
            return Err(Refusal::Length);
        }
        let first = u32::from_be_bytes([f[0], f[1], f[2], f[3]]);
        first.checked_add(count as u32 - 1).ok_or(Refusal::Number)?;
        let source = match f[5] {
            1 => Source::Electrodes,
            2 => Source::TestSignal,
            3 => Source::ContactCheck,
            _ => return Err(Refusal::Source),
        };
        let bits = u16::from_be_bytes([f[6], f[7]]);
        let contact = match bits & JUDGED != 0 {
            true if bits & !(JUDGED | CONTACT_BITS) == 0 => Some(Loose(bits & CONTACT_BITS)),
            false if bits == 0 => None,
            _ => return Err(Refusal::Contact),
        };
        Ok(EegMessage { first, source, contact, readings })
    }

    /// Each sample with its number, in order.
    pub fn samples(&self) -> impl Iterator<Item = (u32, Sample)> + 'a {
        let first = self.first;
        let samples = self.readings.as_chunks::<3>().0.as_chunks::<CHANNELS>().0;
        // Not `(first..)`: that range overflows after yielding `u32::MAX`, a number `read` allows.
        samples.iter().enumerate().map(move |(i, s)| (first + i as u32, s.map(|[a, b, c]| i32::from_be_bytes([a, b, c, 0]) >> 8)))
    }
}
