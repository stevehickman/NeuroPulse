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
//! Numbers are big-endian, as the ADS1299 sends its readings. A sample's value is the amplifier's raw reading: the scale, the rate and
//! which electrode each channel is are **not** in the message (`OI-SIMFW-88`).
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
