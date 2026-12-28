//! The whole kit, one pass at a time. [`Kit::poll`] is called without rest; nothing in it waits, but for a key exchange and a change of the
//! converters' settings, and samples missed then show as a gap.
//!
//! A session, once an app has started one: the scale and the electrodes' names; the contact check, one electrode at a time; then
//! EEG until the app ends it, the link drops or something is wrong. No message from the app is needed for that. It may ask for
//! something else (`kit_message.rs`, `Ask`).
//!
//! **What the kit refuses, by itself and to every app** (`REQ-FWEEG-09`): anything but the bench's two checks while a protection resistor may
//! be shorted, or while it has no zeros and so could not see one. And with a net plugged in nothing comes before the contact check, the converters'
//! test signal included. With no net it gives the test signal alone, named as that.
//!
//! **None of this protects anybody. The resistors do.** The kit cannot see whether anyone wears the net, and a program can be wrong.

use neurone_npps_channel::eeg_message::{self, Description, Sample, Site, Source, CHANNELS, DESCRIPTION_LEN, FIELDS_LEN, SAMPLE_LEN};
use neurone_npps_channel::hub_session::{Content, MAX_SEALED_LEN, SEAL_OVERHEAD};
use neurone_npps_channel::kit_message::{Ask, KitMessage, Place, Status, Stop, MAX_LEN};
use zeroize::{Zeroize, Zeroizing};

use crate::ads1299::{supply_microvolts, Amplifier, Frame, Mode, Taken, TestSignalCheck, GAIN, RATE_HZ, REFERENCE_MICROVOLTS};
use crate::board::{Board, Broken, Event, Pin};
use crate::contact::{Check, Done};
use crate::link::{Did, Link};
use crate::queue::Queue;
use crate::store::{NoIdentity, Record};

/// Where the kit stops (`hardware/design/demonstrator/safety.md` §6): TI promises nothing under 4.75 V, and the trace can look right there.
///
/// The converter measures its own supply and can read 2 % high, so the stop is at 4.75 V / 0.98, rounded up. At 4.80 V the true supply could be 4.70 V.
pub const SUPPLY_STOP: u16 = 4_850;
/// `UC-494`. Under this the battery is said to be low. From here down the 5 V regulator is out of its range.
pub const BATTERY_LOW: u16 = 5_400;
/// Samples averaged for one supply reading: an eighth of a second.
const SUPPLY_SAMPLES: u32 = 64;
/// `UC-494`. How often the battery is read and the kit's state sent; how long a last word may wait for the radio; how long a press must last.
const STATUS_EVERY: u64 = 1_000_000;
const GOODBYE: u64 = 1_000_000;
const PRESS: u64 = 50_000;
/// `UC-494`. How long a session that may show nothing yet waits for the app to ask for a bench check or the test signal.
const WAIT: u64 = 2_000_000;
/// The self-check's whole time: the test signal's one cycle and a half, twice over.
const CHECK_TIME: u64 = 4_000_000;
/// Samples in the longest message.
const MOST: usize = (MAX_SEALED_LEN - SEAL_OVERHEAD - FIELDS_LEN) / SAMPLE_LEN;

/// The electrodes of the readings, in the order `ads1299.rs` puts them.
pub const SITES: [&str; CHANNELS] = ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"];
pub const REFERENCE_SITE: &str = "FCz";

/// What the readings mean, the same in every session (`REQ-SIMFW-46`).
pub fn description() -> Result<Description, eeg_message::Refusal> {
    let mut channels = [Site::new(REFERENCE_SITE)?; CHANNELS];
    for (c, name) in channels.iter_mut().zip(SITES) {
        *c = Site::new(name)?;
    }
    Description::new(REFERENCE_MICROVOLTS, GAIN, RATE_HZ, Site::new(REFERENCE_SITE)?, channels)
}

#[allow(clippy::large_enum_variant)] // One of these exists, inside the one kit.
enum Phase {
    Idle,
    /// Nothing is sampled and no current flows. `why` is said if the app asks for nothing that may be done.
    Waiting { until: u64, why: Stop },
    Checking { check: Check, purpose: Purpose },
    Streaming,
    /// Nothing more is sampled. The last words are on their way.
    Ending { until: u64 },
}

/// What a contact check is for.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Purpose {
    Session,
    /// The bench's two. No EEG follows them.
    Zeros,
    Recheck,
}

/// The messages that go before the samples. Ten steps, their readings and a state fit with room to spare; when it is full a new one is lost.
struct Outbox {
    waiting: [([u8; MAX_LEN], u8); 8],
    len: usize,
}

impl Outbox {
    fn push(&mut self, message: KitMessage) -> bool {
        let Some((to, len)) = self.waiting.get_mut(self.len) else { return false };
        *len = message.write(to) as u8;
        self.len += 1;
        true
    }

    fn first(&self) -> Option<&[u8]> {
        self.waiting[..self.len].first().map(|(m, len)| &m[..*len as usize])
    }

    fn pop(&mut self) {
        self.waiting[..self.len].rotate_left(1);
        self.len = self.len.saturating_sub(1);
    }

    fn wipe(&mut self) {
        self.waiting.iter_mut().for_each(|(m, _)| m.zeroize());
        self.len = 0;
    }
}

pub struct Kit<'q, B: Board> {
    board: B,
    amplifier: Amplifier,
    record: Result<Record, NoIdentity>,
    link: Link,
    /// Outside the kit, because it is most of the chip's memory and must never pass over the stack.
    queue: &'q mut Queue,
    outbox: Outbox,
    phase: Phase,
    /// What the check at power-up found wrong. The kit sends no signal until it is switched off and on.
    fault: Option<Stop>,
    radio_failed: bool,
    /// The description has gone out in this session, and no reading goes before it.
    described: bool,
    /// The contact check has been done in this session, with the net that is plugged in.
    checked: bool,
    /// A possible short that the flash has not taken yet.
    unsaved: bool,
    supply_sum: i64,
    supply_count: u32,
    supply: u16,
    battery: u16,
    battery_low: bool,
    status_at: u64,
    down_since: Option<u64>,
    pressed: bool,
}

impl<'q, B: Board> Kit<'q, B> {
    /// Switch on: find the kit's identity, check the converters and the supply, and start the radio. `second_frame`: `Amplifier::new`.
    pub fn new(mut board: B, queue: &'q mut Queue, second_frame: usize) -> Kit<'q, B> {
        board.set(Pin::Light, true);
        let record = Record::load(&mut board);
        let mut kit = Kit {
            amplifier: Amplifier::new(second_frame),
            record,
            link: Link::default(),
            queue,
            outbox: Outbox { waiting: [([0; MAX_LEN], 0); 8], len: 0 },
            phase: Phase::Idle,
            fault: None,
            radio_failed: false,
            described: false,
            checked: false,
            unsaved: false,
            supply_sum: 0,
            supply_count: 0,
            supply: 0,
            battery: 0,
            battery_low: false,
            status_at: 0,
            down_since: None,
            // A button already down is a stuck one, and opens nothing until it is let go.
            pressed: true,
            board,
        };
        kit.fault = kit.self_check().err();
        kit.radio_failed = kit.board.radio_start().is_err();
        kit
    }

    /// `REQ-FWEEG-05`: each converter is itself, keeps its settings, comes at the right rate, reads its own test signal right on every
    /// input, and has the supply it needs.
    fn self_check(&mut self) -> Result<(), Stop> {
        self.read_battery()?;
        self.amplifier.power_up(&mut self.board)?;
        self.amplifier.run(&mut self.board, Mode::TestSignal)?;
        let until = self.board.micros() + CHECK_TIME;
        let mut test = TestSignalCheck::new();
        let right = loop {
            match self.amplifier.take(&mut self.board) {
                Taken::Frame(f) => {
                    self.supply_from(&f)?;
                    if let Some(right) = test.push(&f) {
                        break right;
                    }
                }
                Taken::Fault(why) => return Err(why),
                Taken::Nothing => self.board.wait_micros(100),
            }
            if self.board.micros() > until {
                return Err(Stop::TestSignal);
            }
        };
        self.amplifier.stop(&mut self.board)?;
        right.then_some(()).ok_or(Stop::TestSignal)
    }

    /// One pass.
    pub fn poll(&mut self) {
        let mut buffer = [0; MAX_SEALED_LEN];
        while let Some(event) = self.board.radio_event(&mut buffer) {
            match event {
                Event::Up => self.link.wipe(),
                Event::Down => self.finish(),
                Event::Message(len) => self.message(&buffer[..len.min(MAX_SEALED_LEN)]),
            }
        }
        let now = self.board.micros();
        self.button(now);
        // Nobody could do anything with a kit that is paired with no app and has its window shut, so it says nothing (`REQ-FWEEG-10`).
        let of_use = self.record.as_ref().is_ok_and(|r| r.has_apps() || self.link.window_is_open(now));
        self.board.radio_visible(of_use);
        self.waiting(now);
        self.sample();
        self.watch_supplies(now);
        self.send(now);
        self.light(now);
    }

    fn message(&mut self, message: &[u8]) {
        let Ok(record) = &mut self.record else { return };
        match self.link.message(&mut self.board, record, message) {
            Did::Nothing | Did::Paired => {}
            Did::Began => self.begin(),
            Did::Ended => self.finish(),
            Did::Asked(ask) => self.asked(ask),
        }
    }

    fn begin(&mut self) {
        self.clear();
        self.keep_mark();
        let now = self.board.micros();
        self.amplifier.renumber(now);
        self.status_at = now;
        let refused = if self.fault.is_some() {
            self.fault
        } else if self.board.radio_limit() < DESCRIPTION_LEN + SEAL_OVERHEAD {
            Some(Stop::LinkTooSmall)
        } else {
            None
        };
        match refused {
            Some(why) => self.halt(why),
            None => self.admit(),
        }
    }

    /// Go on to the contact check and the electrodes, or wait a moment for the app to ask for what may be done instead.
    fn admit(&mut self) {
        let Ok(record) = &self.record else { return };
        let why = if !self.board.net_plugged() {
            Stop::NetOut
        } else if record.held {
            Stop::ResistorShort
        } else if record.zeros.is_none() {
            Stop::NoZeros
        } else {
            return self.check_contact(Purpose::Session);
        };
        if let Err(why) = self.amplifier.stop(&mut self.board) {
            return self.halt(why);
        }
        self.phase = Phase::Waiting { until: self.board.micros() + WAIT, why };
    }

    fn waiting(&mut self, now: u64) {
        match self.phase {
            Phase::Waiting { until, why } if now > until => self.halt(why),
            // The test signal was for a kit with no net. Now there is one, and somebody may wear it.
            Phase::Streaming if !self.checked && self.board.net_plugged() => self.admit(),
            _ => {}
        }
    }

    fn asked(&mut self, ask: Ask) {
        let net = self.board.net_plugged();
        let zeros = self.record.as_ref().is_ok_and(|r| r.zeros.is_some());
        match (ask, &self.phase) {
            (_, Phase::Idle | Phase::Ending { .. }) => {}
            (Ask::Stop, _) => self.halt(Stop::Asked),
            (Ask::StoreZeros | Ask::Recheck, _) if !net => self.halt(Stop::NetOut),
            (Ask::StoreZeros, _) => self.check_contact(Purpose::Zeros),
            (Ask::Recheck, _) if !zeros => self.halt(Stop::NoZeros),
            (Ask::Recheck, _) => self.check_contact(Purpose::Recheck),
            (Ask::TestSignal, Phase::Waiting { .. }) if !net => self.stream(Mode::TestSignal),
            (_, Phase::Waiting { why, .. }) => self.halt(*why),
            // It ends by itself, and nothing goes round it.
            (_, Phase::Checking { .. }) => {}
            // With no net there is nothing else to show.
            (_, Phase::Streaming) if !self.checked => {}
            (Ask::CheckContact, _) => self.check_contact(Purpose::Session),
            (Ask::TestSignal, _) => self.stream(Mode::TestSignal),
            (Ask::Electrodes, _) => self.stream(Mode::Electrodes),
        }
    }

    fn stream(&mut self, mode: Mode) {
        self.phase = Phase::Streaming;
        if let Err(why) = self.amplifier.run(&mut self.board, mode) {
            self.halt(why);
        }
    }

    fn check_contact(&mut self, purpose: Purpose) {
        self.checked = false;
        let zeros = self.record.as_ref().ok().and_then(|r| r.zeros).filter(|_| purpose != Purpose::Zeros);
        self.drive(Check::new(zeros), purpose);
    }

    /// Send the test current through the check's next electrode, and say which.
    fn drive(&mut self, check: Check, purpose: Purpose) {
        let ran = self.amplifier.run(&mut self.board, Mode::Contact(check.driven()));
        self.outbox.push(KitMessage::Step(check.step(self.amplifier.next())));
        self.phase = Phase::Checking { check, purpose };
        if let Err(why) = ran {
            self.halt(why);
        }
    }

    fn sample(&mut self) {
        if self.amplifier.is_running() && matches!(self.phase, Phase::Idle | Phase::Ending { .. }) {
            // The last stop did not reach a converter.
            let _ = self.amplifier.stop(&mut self.board);
            return;
        }
        match self.amplifier.take(&mut self.board) {
            Taken::Nothing => {}
            Taken::Fault(why) => self.halt(why),
            Taken::Frame(frame) => {
                if let Err(why) = self.frame(&frame) {
                    self.halt(why);
                }
            }
        }
    }

    fn frame(&mut self, f: &Frame) -> Result<(), Stop> {
        self.supply_from(f)?;
        match &mut self.phase {
            Phase::Idle | Phase::Waiting { .. } | Phase::Ending { .. } => {}
            Phase::Streaming => {
                let source = if self.amplifier.mode() == Mode::TestSignal { Source::TestSignal } else { Source::Electrodes };
                self.queue.push(f.number, source, &f.channels);
            }
            Phase::Checking { check, .. } => {
                self.queue.push(f.number, Source::ContactCheck, &f.channels);
                let had_bias = check.found()[Place::Bias.index()].is_some();
                let driven = check.driven();
                if let Some(done) = check.push(f) {
                    let bias = Some(Place::Bias).filter(|p| !had_bias && check.found()[p.index()].is_some());
                    for place in [Some(driven), bias].into_iter().flatten() {
                        if let Some(r) = check.found()[place.index()] {
                            self.outbox.push(KitMessage::Reading(r));
                        }
                    }
                    return self.checked_one(done);
                }
            }
        }
        Ok(())
    }

    fn checked_one(&mut self, done: Done) -> Result<(), Stop> {
        let Phase::Checking { check, purpose } = core::mem::replace(&mut self.phase, Phase::Streaming) else { return Ok(()) };
        match done {
            Done::Fault(why) => return Err(why),
            Done::Next => self.drive(check, purpose),
            Done::All if purpose == Purpose::Session => {
                self.checked = true;
                self.stream(Mode::Electrodes);
            }
            Done::All => {
                // The chip stands still while it writes its flash, so nothing is sampled meanwhile.
                self.amplifier.stop(&mut self.board)?;
                let kept = if purpose == Purpose::Zeros { self.keep_zeros(&check) } else { self.clear_mark(&check) };
                return Err(kept.err().unwrap_or(if purpose == Purpose::Zeros { Stop::ZerosKept } else { Stop::NetPassed }));
            }
        }
        Ok(())
    }

    /// New zeros clear no possible short: that is the other check's.
    fn keep_zeros(&mut self, check: &Check) -> Result<(), Stop> {
        let zeros = check.as_zeros()?;
        let record = self.record.as_mut().map_err(|_| Stop::Zero)?;
        let before = record.zeros.replace(zeros);
        record.save(&mut self.board).map_err(|Broken| {
            record.zeros = before;
            Stop::Zero
        })
    }

    fn clear_mark(&mut self, check: &Check) -> Result<(), Stop> {
        let record = self.record.as_mut().map_err(|_| Stop::NetNotPassed)?;
        if !check.all_good() {
            return Err(Stop::NetNotPassed);
        }
        if record.held {
            record.held = false;
            record.save(&mut self.board).map_err(|Broken| {
                record.held = true;
                Stop::NetNotPassed
            })?;
        }
        self.unsaved = false;
        Ok(())
    }

    /// Write down a possible short, if the flash did not take it before.
    fn keep_mark(&mut self) {
        if let (true, Ok(record)) = (self.unsaved, &mut self.record) {
            self.unsaved = record.save(&mut self.board).is_err();
        }
    }

    fn supply_from(&mut self, f: &Frame) -> Result<(), Stop> {
        if self.amplifier.mode() == Mode::Contact(Place::Reference) {
            // That input holds the reference for these four seconds. The battery is still watched.
            return Ok(());
        }
        let microvolts = supply_microvolts(f.second);
        if microvolts < 1_000_000 {
            // No converter runs on that, so it has lost its settings and reads something else.
            return Err(Stop::Setup);
        }
        self.supply_sum += microvolts;
        self.supply_count += 1;
        if self.supply_count == SUPPLY_SAMPLES {
            let microvolts = self.supply_sum / SUPPLY_SAMPLES as i64;
            (self.supply_sum, self.supply_count) = (0, 0);
            self.supply = u16::try_from(microvolts / 1000).unwrap_or(0);
            if self.supply < SUPPLY_STOP {
                return Err(Stop::SupplyLow);
            }
        }
        Ok(())
    }

    fn read_battery(&mut self) -> Result<(), Stop> {
        // A battery that cannot be read is not known to be good.
        self.battery = self.board.battery_millivolts().unwrap_or(0);
        self.battery_low |= self.battery < BATTERY_LOW;
        (self.battery >= SUPPLY_STOP).then_some(()).ok_or(Stop::SupplyLow)
    }

    fn watch_supplies(&mut self, now: u64) {
        if now < self.status_at + STATUS_EVERY {
            return;
        }
        self.status_at = now;
        let battery = self.read_battery();
        if matches!(self.phase, Phase::Idle | Phase::Ending { .. }) {
            return;
        }
        self.outbox.push(KitMessage::Status(Status {
            next: self.amplifier.next(),
            micros: now,
            battery_millivolts: self.battery,
            supply_millivolts: self.supply,
            battery_low: self.battery_low,
            lost: self.amplifier.lost(),
            dropped: self.queue.dropped(),
        }));
        if let Err(why) = battery {
            self.halt(why);
        } else if !self.board.net_plugged() && (self.checked || matches!(self.phase, Phase::Checking { .. })) {
            self.halt(Stop::NetOut);
        }
    }

    /// Stop sampling, throw away what is not sent, and say why. The session ends once that has gone out.
    fn halt(&mut self, why: Stop) {
        if matches!(self.phase, Phase::Ending { .. }) {
            return;
        }
        // One that fails is tried again on every pass (`Kit::sample`).
        let _ = self.amplifier.stop(&mut self.board);
        self.queue.wipe();
        if let (Stop::ResistorShort, Ok(record)) = (why, &mut self.record) {
            // Before the app is told, so that no power cut comes between.
            self.unsaved |= !core::mem::replace(&mut record.held, true);
            self.keep_mark();
        }
        if !self.outbox.push(KitMessage::Stopped(why)) {
            self.outbox.wipe();
            self.outbox.push(KitMessage::Stopped(why));
        }
        self.phase = Phase::Ending { until: self.board.micros() + GOODBYE };
    }

    /// The session is over: nothing of it stays.
    fn finish(&mut self) {
        self.keep_mark();
        self.link.wipe();
        self.clear();
        self.phase = Phase::Idle;
    }

    fn clear(&mut self) {
        if self.amplifier.is_running() {
            let _ = self.amplifier.stop(&mut self.board);
        }
        self.queue.wipe();
        self.outbox.wipe();
        (self.described, self.checked) = (false, false);
        (self.supply_sum, self.supply_count) = (0, 0);
    }

    fn send(&mut self, now: u64) {
        if !self.link.in_session() {
            return;
        }
        if !self.described {
            let Ok(d) = description() else { return };
            self.described = self.link.send(&mut self.board, Content::Description, &d.write());
        }
        if self.described || matches!(self.phase, Phase::Ending { .. }) {
            while let Some(m) = self.outbox.first() {
                if !self.link.send(&mut self.board, Content::Command, m) {
                    break;
                }
                self.outbox.pop();
            }
        }
        if let Phase::Ending { until } = self.phase {
            if self.outbox.len == 0 && self.board.radio_room() >= SEAL_OVERHEAD {
                self.link.end(&mut self.board);
                self.finish();
            } else if now > until {
                self.finish();
            }
            return;
        }
        while self.described && self.send_samples() {}
    }

    /// Send one message of samples, if the radio has room and it would be a full one, or can grow no longer.
    fn send_samples(&mut self) -> bool {
        let room = self.board.radio_room();
        let Ok(per) = eeg_message::samples_per_message(room) else { return false };
        let count = self.queue.run(per);
        if count == 0 || (count < per && !self.queue.run_is_closed(count)) {
            return false;
        }
        let mut samples: [Sample; MOST] = [[0; CHANNELS]; MOST];
        let mut plain = Zeroizing::new([0; FIELDS_LEN + MOST * SAMPLE_LEN]);
        // Contact is never judged here, so it is sent as not judged.
        let written = self.queue.pop(&mut samples[..count]).map(|(first, source)| eeg_message::write(first, source, None, &samples[..count], &mut plain[..]));
        samples.zeroize();
        match written {
            Some(Ok(len)) => self.link.send(&mut self.board, Content::Eeg, &plain[..len]),
            _ => false,
        }
    }

    fn button(&mut self, now: u64) {
        if !self.board.button_down() {
            (self.down_since, self.pressed) = (None, false);
            return;
        }
        let since = *self.down_since.get_or_insert(now);
        if !self.pressed && now - since >= PRESS {
            self.pressed = true;
            if !self.link.in_session() {
                self.link.open_window(now);
            }
        }
    }

    /// One light: three quick flashes, a fault; fast, the pairing window; steady, a session; the same with a dip each second, battery low; one short
    /// flash every two seconds, ready. With no session a possible short shows as a fault.
    fn light(&mut self, now: u64) {
        let ms = now / 1000;
        let fault = ms % 2000 < 900 && ms % 300 < 150;
        let on = if self.fault.is_some() || self.record.is_err() || self.radio_failed {
            fault
        } else if self.link.window_is_open(now) {
            ms % 250 < 125
        } else if self.link.in_session() {
            !self.battery_low || ms % 1000 >= 300
        } else if self.held() {
            fault
        } else {
            ms % 2000 < 100
        };
        self.board.set(Pin::Light, on);
    }

    pub fn board(&mut self) -> &mut B {
        &mut self.board
    }

    pub fn fault(&self) -> Option<Stop> {
        self.fault
    }

    /// A protection resistor may be shorted, as far as this kit remembers.
    pub fn held(&self) -> bool {
        self.record.as_ref().is_ok_and(|r| r.held)
    }

    pub fn identity(&self) -> Result<(), NoIdentity> {
        self.record.as_ref().map(|_| ()).map_err(|e| *e)
    }

    /// Whether any of the wearer's signal is held.
    pub fn holds_signal(&self) -> bool {
        !self.queue.holds_nothing()
    }
}
