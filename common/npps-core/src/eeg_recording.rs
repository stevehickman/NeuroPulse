//! A recording of the EEG kit's signal, made by the app at the wearer's request (NP-SIM-FW-001 §41; `REQ-SIMFW-53`, `REQ-SIMFW-54`;
//! NP-SW-001 `REQ-SW03-92`). For this kit alone: a helmet's own recording is kept as the hub made it (`REQ-SW03-27`).
//!
//! **All of it is the wearer's: UHDR** (User Health Data Record, `CLAUDE.md` §5.1). What comes out of here is not sealed. The app
//! seals each part with `archive.rs` before it touches a disk, and refuses to record where it cannot. No refusal repeats a value.
//!
//! # The parts
//! A recording is a run of parts, each sealed as its own file, so a stop in the middle leaves whole sealed parts and never a plain one.
//! Big-endian. A part is:
//!
//! | bytes | field |
//! |-------|-------|
//! | 4 | `NEKR` |
//! | 1 | version, 1 |
//! | 4 | the part's number, from 0 |
//! | 1 | bit 0: the last part. Bit 1: no person was behind the signal |
//! | 1 | the source, as in an EEG message (`eeg_message.rs`) |
//! | 4 | the day it began, in days from 1970-01-01. The time of day is not kept (`REQ-SW03-06`) |
//! | 8, 1, 8 | the picture's filters when it was made: drift in Hz, mains (50, 60 or 0 for none), the notch's width in Hz |
//! | 27 | for each channel, the contact check's word (0 not checked) and its kilohms (65535: none) |
//! | 48 | the session's description: scale, rate, reference and electrode order (`eeg_message::Description`) |
//! | the rest | each EEG message's content as the kit sealed it, behind a two-byte length |
//!
//! **The readings are the kit's own bytes.** Nothing is filtered, scaled or filled in. A lost sample is a hole in the sample numbers.
//!
//! **The source cannot be lost or changed to live.** It is in every part, inside the seal. A recording holds one source: a message from
//! another closes it. No operation turns a recording into anything a live picture takes: `eegPlay` answers with its own shape.
//!
//! # The EDF+ file
//! [`edf`] writes the copy a wearer exports (EDF+, Kemp and Olivan 2003). Its 16 bits cannot hold the raw range (5.7 µV a step at the kit's
//! 187.5 mV), so slow drift below 0.1 Hz is taken out first, and the header says so. Each channel then has the finest step of
//! [`STEPS`] that cuts nothing. Lost samples hold the lowest number a sample can have, which no reading is given, and an annotation
//! marks each gap; a whole second with nothing in it is left out, and the file then calls itself discontinuous (`EDF+D`).
//! The header has no name, birth date, sex or time of day.

use serde_json::{json, Value};
use zeroize::Zeroizing;

use crate::eeg_contact::Contact;
use crate::eeg_message::{Description, EegMessage, Source, CHANNELS, DESCRIPTION_LEN};
use crate::eeg_signal::{CheckLimits, DisplayFilter, Mains, Traces};
use crate::secret_io::{answer_secret, secret};

type R<T> = Result<T, String>;

const MAGIC: &[u8; 4] = b"NEKR";
const VERSION: u8 = 2;
const LAST: u8 = 1;
const SIMULATED: u8 = 2;
const HEAD_LEN: usize = 4 + 1 + 4 + 1 + 1 + 4 + 8 + 1 + 8 + 8 + 3 * CHANNELS + DESCRIPTION_LEN;
const NO_KOHM: u16 = u16::MAX;

/// `UC-485`: how much one part holds, in seconds. A crash or a lock loses at most the part being filled.
const PART_SECONDS: u64 = 30;
/// `UC-485`: a recording ends by itself here, in seconds, because an export holds all of it in memory.
const MOST_SECONDS: u64 = 30 * 60;

/// What one channel's contact check last found: the word and its kilohms.
pub(crate) type Found = Option<(Contact, Option<u16>)>;

#[derive(Debug, Clone, Copy, PartialEq)]
struct Head {
    simulated: bool,
    source: Source,
    day: i32,
    filter: DisplayFilter,
    contacts: [Found; CHANNELS],
    description: Description,
}

impl Head {
    fn write(&self, part: u32, last: bool, out: &mut Vec<u8>) {
        out.extend_from_slice(MAGIC);
        out.push(VERSION);
        out.extend_from_slice(&part.to_be_bytes());
        out.push(if last { LAST } else { 0 } | if self.simulated { SIMULATED } else { 0 });
        out.push(self.source as u8);
        out.extend_from_slice(&self.day.to_be_bytes());
        out.extend_from_slice(&self.filter.drift_hz.to_be_bytes());
        out.push(self.filter.mains.map_or(0, |m| m.hz() as u8));
        out.extend_from_slice(&self.filter.notch_width_hz.to_be_bytes());
        // 0: nothing is taken away at the top.
        out.extend_from_slice(&self.filter.top_hz.unwrap_or(0.0).to_be_bytes());
        for c in self.contacts {
            out.push(c.map_or(0, |(word, _)| word as u8 + 1));
            out.extend_from_slice(&c.and_then(|(_, kohm)| kohm).unwrap_or(NO_KOHM).to_be_bytes());
        }
        out.extend_from_slice(&self.description.write());
    }
}

// ─── recording ─────────────────────────────────────────────────────────────────────────────────────────────────────────

/// A recording being made: the messages since the last part was taken.
pub(crate) struct Recorder {
    simulated: bool,
    day: i32,
    filter: DisplayFilter,
    contacts: [Found; CHANNELS],
    description: Description,
    source: Option<Source>,
    first: u32,
    next: u64,
    part: u32,
    part_from: u64,
    messages: Zeroizing<Vec<u8>>,
    closed: Option<&'static str>,
}

impl Recorder {
    pub(crate) fn new(simulated: bool, day: i32, filter: DisplayFilter, contacts: [Found; CHANNELS], description: Description) -> Recorder {
        Recorder {
            simulated, day, filter, contacts, description,
            source: None, first: 0, next: 0, part: 0, part_from: 0, messages: Zeroizing::default(), closed: None,
        }
    }

    /// Keep one message's content, byte for byte. Once closed it keeps nothing more.
    pub(crate) fn take(&mut self, plain: &[u8], m: &EegMessage) {
        if self.closed.is_some() {
            return;
        }
        if *self.source.get_or_insert(m.source) != m.source {
            self.closed = Some("source");
            return;
        }
        if self.next == 0 {
            (self.first, self.part_from) = (m.first, m.first as u64);
        }
        self.messages.extend_from_slice(&(plain.len() as u16).to_be_bytes());
        self.messages.extend_from_slice(plain);
        self.next = m.first as u64 + m.samples().count() as u64;
        if self.next - self.first as u64 >= MOST_SECONDS * self.description.rate_hz() as u64 {
            self.closed = Some("limit");
        }
    }

    pub(crate) fn state(&self) -> Value {
        let rate = self.description.rate_hz() as u64;
        json!({
            "seconds": self.next.saturating_sub(self.first as u64) / rate,
            "full": self.next.saturating_sub(self.part_from) >= PART_SECONDS * rate,
            "closed": self.closed,
        })
    }

    /// The part so far, and an empty one after it. `None`: no message came, so there is no recording.
    pub(crate) fn part(&mut self, last: bool) -> Option<Zeroizing<Vec<u8>>> {
        let head = Head {
            simulated: self.simulated, source: self.source?, day: self.day, filter: self.filter, contacts: self.contacts, description: self.description,
        };
        let mut out = Zeroizing::new(Vec::with_capacity(HEAD_LEN + self.messages.len()));
        head.write(self.part, last, &mut out);
        out.extend_from_slice(&self.messages);
        self.messages = Zeroizing::default();
        self.part += 1;
        self.part_from = self.next;
        Some(out)
    }
}

// ─── reading ───────────────────────────────────────────────────────────────────────────────────────────────────────────

const NOT_A_PART: &str = "this is not a part of an EEG recording";
const NOT_ONE: &str = "these parts are not one whole run of a recording";

struct Part<'a> {
    head: Head,
    number: u32,
    last: bool,
    messages: Vec<&'a [u8]>,
}

/// Read one part. Anything this version does not know is refused, never guessed: a source above all.
fn read(bytes: &[u8]) -> R<Part<'_>> {
    let (h, mut rest) = bytes.split_at_checked(HEAD_LEN).ok_or(NOT_A_PART)?;
    let mut at = 0;
    let mut next = |n: usize| {
        at += n;
        &h[at - n..at]
    };
    fn array<const N: usize>(b: &[u8]) -> [u8; N] {
        b.try_into().expect("the length asked for")
    }
    if next(4) != MAGIC || next(1) != [VERSION] {
        return Err(NOT_A_PART.into());
    }
    let number = u32::from_be_bytes(array(next(4)));
    let flags = next(1)[0];
    if flags & !(LAST | SIMULATED) != 0 {
        return Err(NOT_A_PART.into());
    }
    let source = source(next(1)[0]).ok_or(NOT_A_PART)?;
    let day = i32::from_be_bytes(array(next(4)));
    let drift_hz = f64::from_be_bytes(array(next(8)));
    let mains = match next(1)[0] {
        0 => None,
        50 => Some(Mains::Hz50),
        60 => Some(Mains::Hz60),
        _ => return Err(NOT_A_PART.into()),
    };
    let notch_width_hz = f64::from_be_bytes(array(next(8)));
    let top_hz = Some(f64::from_be_bytes(array(next(8)))).filter(|hz| *hz != 0.0);
    let mut contacts = [None; CHANNELS];
    for c in &mut contacts {
        let word = next(1)[0];
        let kohm = u16::from_be_bytes(array(next(2)));
        *c = match word {
            0 => None,
            n => Some((*Contact::ALL.get(n as usize - 1).ok_or(NOT_A_PART)?, (kohm != NO_KOHM).then_some(kohm))),
        };
    }
    let description = Description::read(next(DESCRIPTION_LEN)).map_err(|_| NOT_A_PART)?;
    let mut messages = vec![];
    while !rest.is_empty() {
        let (len, after) = rest.split_first_chunk::<2>().ok_or(NOT_A_PART)?;
        let (message, after) = after.split_at_checked(u16::from_be_bytes(*len) as usize).ok_or(NOT_A_PART)?;
        if EegMessage::read(message).map_err(|_| NOT_A_PART)?.source != source {
            return Err(NOT_A_PART.into());
        }
        messages.push(message);
        rest = after;
    }
    let head = Head { simulated: flags & SIMULATED != 0, source, day, filter: DisplayFilter { drift_hz, mains, notch_width_hz, top_hz }, contacts, description };
    Ok(Part { head, number, last: flags & LAST != 0, messages })
}

fn source(byte: u8) -> Option<Source> {
    [Source::Electrodes, Source::TestSignal, Source::ContactCheck].into_iter().find(|s| *s as u8 == byte)
}

fn source_name(s: Source) -> &'static str {
    match s {
        Source::Electrodes => "electrodes",
        Source::TestSignal => "testSignal",
        Source::ContactCheck => "contactCheck",
    }
}

fn samples<'a>(p: &Part<'a>) -> impl Iterator<Item = (u32, [i32; CHANNELS])> + 'a {
    p.messages.clone().into_iter().flat_map(|m| EegMessage::read(m).expect("read above").samples())
}

/// The first part and the last one held: what a list of recordings shows. `complete` is false when the app stopped before the end.
fn info(req: &Value) -> R<Value> {
    let (first, last) = (secret(req, "first", &[])?, secret(req, "final", &[])?);
    let (first, last) = (read(&first)?, read(&last)?);
    if first.head != last.head || first.number != 0 {
        return Err(NOT_ONE.into());
    }
    let from = samples(&first).next().ok_or(NOT_ONE)?.0;
    let to = samples(&last).last().map(|(n, _)| n);
    let rate = first.head.description.rate_hz() as u32;
    Ok(json!({
        "day": first.head.day, "source": source_name(first.head.source), "simulated": first.head.simulated,
        "seconds": to.unwrap_or(from).checked_sub(from).ok_or(NOT_ONE)? / rate, "complete": last.last,
    }))
}

// ─── playing ───────────────────────────────────────────────────────────────────────────────────────────────────────────

/// A recording being shown again: the filters it was made with, run over the raw readings part by part.
pub(crate) struct Playing {
    head: Head,
    traces: Traces<CHANNELS>,
    part: u32,
}

/// The next part, for a picture that says "recorded": `{"description", "source", "simulated", "contact", "filters", "samples": [[number,
/// settling, [a microvolt number for each channel, or null for an electrode that is off]]…], "last"}`.
pub(crate) fn play(playing: Option<Box<Playing>>, bytes: &[u8]) -> R<(Box<Playing>, Value)> {
    let p = read(bytes)?;
    let d = p.head.description;
    let limits = CheckLimits::demonstrator(d.rate_hz());
    let mut playing = match playing {
        Some(playing) => playing,
        None => Box::new(Playing { head: p.head, traces: Traces::new(&d, p.head.filter, limits).map_err(|_| NOT_A_PART)?, part: 0 }),
    };
    if playing.head != p.head || playing.part != p.number {
        return Err(NOT_ONE.into());
    }
    playing.part += 1;
    let most = limits.overload_part * d.full_scale_microvolts();
    let mut shown = vec![];
    for m in &p.messages {
        let m = EegMessage::read(m).map_err(|_| NOT_A_PART)?;
        let loose = m.contact.map_or(0, |l| l.0);
        for (number, readings) in m.samples() {
            let s = playing.traces.take(number, &readings).map_err(|_| NOT_ONE)?;
            let row: [Option<f64>; CHANNELS] = std::array::from_fn(|c| {
                let off = loose >> c & 1 == 1 || loose >> CHANNELS & 1 == 1 || d.microvolts(readings[c]).abs() >= most;
                (!off).then_some(s.microvolts[c])
            });
            shown.push(json!([number, s.settling, row]));
        }
    }
    let h = &p.head;
    let answer = json!({
        "description": { "rateHz": d.rate_hz(), "reference": d.reference().name(), "channels": d.channels().each_ref().map(|c| c.name()) },
        "source": source_name(h.source), "simulated": h.simulated, "contact": h.contacts.map(found_json),
        "filters": { "driftHz": h.filter.drift_hz, "topHz": h.filter.top_hz, "mainsHz": h.filter.mains.map(Mains::hz) },
        "samples": shown, "last": p.last,
    });
    Ok((playing, answer))
}

/// One channel's contact as every answer spells it: null when it was not judged.
pub(crate) fn found_json(f: Found) -> Value {
    f.map_or(Value::Null, |(word, kohm)| json!({ "word": crate::eeg::contact_name(word), "kohm": kohm }))
}

// ─── the EDF+ file ─────────────────────────────────────────────────────────────────────────────────────────────────────

/// Tenths of a microvolt a digital step can stand for. The largest number still fits the header's eight characters.
const STEPS: [i64; 8] = [1, 2, 5, 10, 20, 50, 100, 200];
/// `UC-486`: what is taken out of the EDF+ copy, so 16 bits can hold the rest. A sine at this frequency keeps 71 %.
const EDF_DRIFT_HZ: f64 = 0.1;
/// The lowest digital number: a sample that never came. No reading is given it.
const MISSING: i16 = i16::MIN;

/// What the file says of where its signal came from, in the header and at time zero.
fn origin(h: &Head) -> &'static str {
    match (h.simulated, h.source) {
        (true, _) => "Simulated signal, no person",
        (_, Source::Electrodes) => "Recorded from electrodes",
        (_, Source::TestSignal) => "Test signal from the kit, no person",
        (_, Source::ContactCheck) => "Contact check, not EEG",
    }
}

/// The whole recording as one EDF+ file. The parts are all of them, in order; a recording that stopped early has no last part, and
/// what there is of it is written.
pub(crate) fn edf(parts: &[Zeroizing<Vec<u8>>]) -> R<Zeroizing<Vec<u8>>> {
    let parts = parts.iter().map(|p| read(p)).collect::<R<Vec<_>>>()?;
    let h = parts.first().ok_or(NOT_ONE)?.head;
    let whole = |(i, p): (usize, &Part)| p.head == h && p.number as usize == i && (!p.last || i + 1 == parts.len());
    if !parts.iter().enumerate().all(whole) {
        return Err(NOT_ONE.into());
    }
    let d = h.description;
    let rate = d.rate_hz() as usize;
    let filter = DisplayFilter { drift_hz: EDF_DRIFT_HZ, mains: None, top_hz: None, ..h.filter };
    let limits = CheckLimits::demonstrator(d.rate_hz());
    let mut traces = Traces::<CHANNELS>::new(&d, filter, limits).map_err(|_| NOT_A_PART)?;
    let from = parts.iter().flat_map(samples).next().ok_or(NOT_ONE)?.0;
    let mut most = [0f64; CHANNELS];
    // Wiped as it goes, like every other copy of the signal here.
    let mut kept = Vec::<Zeroizing<[f64; CHANNELS]>>::new();
    let mut numbers = vec![];
    let mut gaps = vec![];
    for (number, readings) in parts.iter().flat_map(samples) {
        let s = traces.take(number, &readings).map_err(|_| NOT_ONE)?;
        if let Some(gap) = s.gap.filter(|_| number != from) {
            gaps.push((gap.first - from, gap.missing, number - from));
        }
        for (m, v) in most.iter_mut().zip(s.microvolts) {
            *m = m.max(v.abs());
        }
        numbers.push(number - from);
        kept.push(Zeroizing::new(s.microvolts));
    }
    let mut step = [0i64; CHANNELS];
    for (s, m) in step.iter_mut().zip(most) {
        // Half a step of room for the rounding.
        *s = *STEPS.iter().find(|t| m <= 32_766.5 * **t as f64 / 10.0).ok_or("the signal is larger than an EDF+ file can hold")?;
    }

    // The seconds that hold something, and what is written beside each.
    let time = |n: u32| {
        let text = format!("{:.6}", n as f64 / rate as f64);
        text.trim_end_matches('0').trim_end_matches('.').to_string()
    };
    let mut seconds: Vec<(u32, Vec<u8>)> = vec![];
    for n in &numbers {
        let second = n / rate as u32;
        if seconds.last().is_none_or(|(s, _)| *s != second) {
            seconds.push((second, format!("+{second}\x14\x14\0").into_bytes()));
        }
    }
    seconds[0].1.extend_from_slice(format!("+0\x14{}\x14\0", origin(&h)).as_bytes());
    for (first, missing, after) in gaps {
        let at = seconds.partition_point(|(s, _)| *s < after / rate as u32);
        seconds[at].1.extend_from_slice(format!("+{}\x15{}\x14Signal lost\x14\0", time(first), time(missing)).as_bytes());
    }
    let end = numbers[numbers.len() - 1] + 1;
    seconds.last_mut().expect("one at least").1.extend_from_slice(format!("+{}\x14Recording ends\x14\0", time(end)).as_bytes());
    let notes = seconds.iter().map(|(_, n)| n.len()).max().unwrap_or(0).div_ceil(2);
    let whole = seconds.last().expect("one at least").0 as usize + 1 == seconds.len();

    let mut out = Zeroizing::new(Vec::with_capacity(256 * (CHANNELS + 2) + seconds.len() * 2 * (CHANNELS * rate + notes)));
    header(&h, &step, seconds.len(), whole, rate, notes, &mut out);
    let mut at = 0;
    for (second, note) in &seconds {
        let to = at + numbers[at..].partition_point(|n| n / rate as u32 == *second);
        for c in 0..CHANNELS {
            let mut row = Zeroizing::new(vec![MISSING; rate]);
            for i in at..to {
                row[numbers[i] as usize % rate] = (kept[i][c] * 10.0 / step[c] as f64).round() as i16;
            }
            row.iter().for_each(|v| out.extend_from_slice(&v.to_le_bytes()));
        }
        out.extend_from_slice(note);
        out.extend(std::iter::repeat_n(0, 2 * notes - note.len()));
        at = to;
    }
    Ok(out)
}

/// The header: 256 bytes, and 256 for each channel and for the annotations. Fields are ASCII, filled up with spaces.
fn header(h: &Head, step: &[i64; CHANNELS], records: usize, whole: bool, rate: usize, notes: usize, out: &mut Vec<u8>) {
    let mut field = |text: &str, width: usize| {
        debug_assert!(text.len() <= width && text.is_ascii());
        out.extend_from_slice(format!("{text:<width$.width$}").as_bytes());
    };
    let (year, month, day) = date(h.day);
    let name = ["JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"][month as usize - 1];
    field("0", 8);
    // No code, sex or birth date, and the fixed name of `REQ-SW02-02`.
    field("X X X NeurOne_User", 80);
    let origin = origin(h);
    field(&format!("Startdate {day:02}-{name}-{year} X X NeurOne_EEG_kit {}", origin.replace(',', "").replace(' ', "_")), 80);
    field(&format!("{day:02}.{month:02}.{:02}", year % 100), 8);
    // The time of day is not kept.
    field("00.00.00", 8);
    field(&(256 * (CHANNELS + 2)).to_string(), 8);
    field(if whole { "EDF+C" } else { "EDF+D" }, 44);
    field(&records.to_string(), 8);
    field("1", 8);
    field(&(CHANNELS + 1).to_string(), 4);
    let tenths = |v: i64| if v % 10 == 0 { (v / 10).to_string() } else { format!("{}{}.{}", if v < 0 { "-" } else { "" }, v.abs() / 10, v.abs() % 10) };
    let mut row = |width: usize, channel: &dyn Fn(usize) -> String, note: &str| {
        (0..CHANNELS).for_each(|c| field(&channel(c), width));
        field(note, width);
    };
    let reference = h.description.reference();
    row(16, &|c| format!("EEG {}-{}", h.description.channels()[c].name(), reference.name()), "EDF Annotations");
    row(80, &|_| origin.into(), "");
    row(8, &|_| "uV".into(), "");
    row(8, &|c| tenths(-32_768 * step[c]), "-1");
    row(8, &|c| tenths(32_767 * step[c]), "1");
    row(8, &|_| "-32768".into(), "-32768");
    row(8, &|_| "32767".into(), "32767");
    row(80, &|_| format!("HP:{EDF_DRIFT_HZ}Hz Slow drift removed for this file"), "");
    row(8, &|_| rate.to_string(), &notes.to_string());
    row(32, &|_| String::new(), "");
}

/// Year, month and day of a count of days from 1970-01-01.
fn date(days: i32) -> (i64, u32, u32) {
    // Hinnant's civil_from_days: years that begin in March, in cycles of 400 years.
    let z = days as i64 + 719_468;
    let of_cycle = z.rem_euclid(146_097);
    let year = (of_cycle - of_cycle / 1460 + of_cycle / 36_524 - of_cycle / 146_096) / 365;
    let of_year = of_cycle - (365 * year + year / 4 - year / 100);
    let m = (5 * of_year + 2) / 153;
    let month = if m < 10 { m + 3 } else { m - 9 };
    (year + z.div_euclid(146_097) * 400 + (month <= 2) as i64, month as u32, (of_year - (153 * m + 2) / 5 + 1) as u32)
}

pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "eegRecordingInfo" => info(req),
        "eegRecordingEdf" => (|| {
            let named = req["parts"].as_array().ok_or("parts is required")?;
            let parts = named.iter().map(|p| secret(&json!({ "part": p }), "part", &[])).collect::<R<Vec<_>>>()?;
            Ok(json!({ "file": answer_secret(&edf(&parts)?)? }))
        })(),
        _ => return None,
    })
}
