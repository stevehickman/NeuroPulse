//! A pretend EEG kit: the kit's end of the pairing, the session and the EEG messages, over standard input and output, for the
//! app's tests (`hardware/design/demonstrator/software/software-plan.md`, the part of work package 7 that the live screen needs).
//!
//! **No person and no amplifier is behind it.** Its signal is a formula. It is an example of this crate, so no app and no
//! firmware links it, and what it shows is not verification evidence of a kit (`REQ-SIMFW-06`).
//!
//! It does nothing by itself: the test sends one command at a time and reads frames until `k`. A frame, both ways, is one
//! letter, a two-byte big-endian length and that many bytes.
//!
//! | command | bytes | what it does |
//! |---------|-------|--------------|
//! | `r` | 32 random bytes | the kit's random source, which must come first; it makes the kit's own key |
//! | `w` | none | opens the pairing window (the kit's button) |
//! | `m` | a message from the app | answers with the kit's `m`, if it has one |
//! | `s` | source (1 to 3, or 0 for the one the app asked for last), then a two-byte count | sends that many samples, `PER_MESSAGE` in each message |
//! | `l` | a two-byte count | makes that many samples and loses their messages on the way |
//! | `o` | channel | that electrode comes off: its input swings far past the range |
//! | `c` | channel, then two bytes of kohm | that electrode's resistance in the contact check |
//! | `t` | none | a contact check, as the kit's own: for each electrode the step, some samples and the figures |
//! | `z` | none | forgets the net's zeros |
//! | `p` | channel, then two bytes of nanofarads | a capacitor across that electrode's resistance |
//! | `b` | none | says that the battery is low |
//! | `q` | a reason, `Stop`'s own number | says why it stopped, and ends the session |
//! | `d` | none | sends the description again |
//! | `e` | none | ends the session |
//!
//! What it says beside the EEG, and the requests it takes, are `kit_message.rs`'s, the code the kit's firmware runs, so the two cannot
//! differ in form. That the firmware also does them in this order is shown by `common/npps-kit-test`. Unlike the firmware it starts
//! no contact check by itself when a session starts, and waits for nothing, so a test can ask for one thing at a time. What the firmware refuses
//! after a possible short, or without zeros, is the firmware's own and is tested with it.
//!
//! It answers `m` with a message to the app, `a` with what the app asked for, `x` with why it refused one, and `k` when a command is done.

use std::f64::consts::PI;
use std::io::{self, Read, Write};

use neurone_npps_channel::eeg_message::{self, Description, Sample, Site, Source, CHANNELS, FIELDS_LEN, SAMPLE_LEN};
use neurone_npps_channel::hub_pairing::{self, AttemptStore, HubAwaitingKeys, StoreError, STATUS_PAIRED};
use neurone_npps_channel::hub_session::{self, Content, HubStarting, Session, What, MAX_SEALED_LEN};
use neurone_npps_channel::kit_message::{Ask, KitMessage, Place, Ratio, Reading, Status, Step, Stop, MAX_LEN, PLACES};
use rand_core::{CryptoRng, RngCore};
use sha2::{Digest, Sha256};

const CODE: &str = "3141 5926";
/// What a Bluetooth message of 244 bytes carries.
const PER_MESSAGE: usize = 7;
const RATE: u16 = 500;
/// The contact check as built: ohms before an electrode and before the bias, the known resistor, and the current in nanoamperes, here 10 % over
/// what the kit states.
const BEFORE_OHM: [f64; 2] = [601e3, 500e3];
const SENSE_OHM: f64 = 201e3;
const NANOAMPS: f64 = 6.6;
const CYCLE: u16 = 64;
/// Past this the amplifier is at the end of its range.
const RANGE_NANOVOLTS: f64 = 187.5e6;

/// SHA-256 of a seed and a count: enough for a test, and not for a kit.
#[derive(Default)]
struct Rng([u8; 32], u64);

impl RngCore for Rng {
    fn next_u32(&mut self) -> u32 {
        rand_core::impls::next_u32_via_fill(self)
    }
    fn next_u64(&mut self) -> u64 {
        rand_core::impls::next_u64_via_fill(self)
    }
    fn fill_bytes(&mut self, out: &mut [u8]) {
        for chunk in out.chunks_mut(32) {
            self.1 += 1;
            let block = Sha256::new().chain_update(self.0).chain_update(self.1.to_be_bytes()).finalize();
            chunk.copy_from_slice(&block[..chunk.len()]);
        }
    }
    fn try_fill_bytes(&mut self, out: &mut [u8]) -> Result<(), rand_core::Error> {
        self.fill_bytes(out);
        Ok(())
    }
}
impl CryptoRng for Rng {}

#[derive(Default)]
struct Count(u32);

impl AttemptStore for Count {
    fn failures(&self) -> Result<u32, StoreError> {
        Ok(self.0)
    }
    fn set_failures(&mut self, failures: u32) -> Result<(), StoreError> {
        self.0 = failures;
        Ok(())
    }
}

#[derive(Default)]
struct Kit {
    rng: Rng,
    secret: [u8; 32],
    window: bool,
    count: Count,
    pairing: Option<HubAwaitingKeys>,
    paired: Vec<[u8; 32]>,
    starting: Option<HubStarting>,
    session: Option<Session>,
    next: u32,
    off: [bool; CHANNELS],
    /// The channels, the reference and the bias.
    kohm: [f64; PLACES],
    nanofarads: [f64; PLACES],
    /// The electrode that carries the check's current.
    driven: usize,
    no_zeros: bool,
    asked: Option<Source>,
}

fn send(letter: u8, bytes: &[u8]) {
    let mut out = io::stdout().lock();
    let len = (bytes.len() as u16).to_be_bytes();
    out.write_all(&[letter, len[0], len[1]]).and_then(|_| out.write_all(bytes)).and_then(|_| out.flush()).expect("the test is reading");
}

fn description() -> Description {
    let site = |n: &str| Site::new(n).expect("a 10-20 name");
    Description::new(4_500_000, 24, RATE, site("FCz"), ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"].map(site)).expect("the kit's own")
}

impl Kit {
    fn seal(&mut self, content: Content, plain: &[u8], lose: bool) {
        let mut out = [0u8; MAX_SEALED_LEN];
        let Some(session) = &mut self.session else { return send(b'x', b"NoSession") };
        match session.seal(content, plain, &mut out) {
            Ok(_) if lose => {}
            Ok(len) => send(b'm', &out[..len]),
            Err(why) => send(b'x', format!("{why:?}").as_bytes()),
        }
    }

    fn message(&mut self, m: &[u8]) -> Result<(), String> {
        let name = |e: &dyn std::fmt::Debug| format!("{e:?}");
        match m.first() {
            Some(&hub_pairing::KIND_START) => {
                let (awaiting, reply) = hub_pairing::hub_reply(CODE, &mut self.count, self.window, m, &self.secret, &mut self.rng).map_err(|e| name(&e))?;
                self.pairing = Some(awaiting);
                send(b'm', &reply);
            }
            Some(&hub_pairing::KIND_KEYS) => {
                let awaiting = self.pairing.take().ok_or("NoPairing")?;
                let (entry, answer) = hub_pairing::hub_take_keys(awaiting, &mut self.count, self.window, m).map_err(|e| name(&e))?;
                self.paired.push(entry.x25519_pub);
                self.window = false;
                send(b'm', &hub_pairing::hub_result(answer, STATUS_PAIRED));
            }
            Some(&hub_session::KIND_START) => {
                let paired = &self.paired;
                let (starting, answer) = hub_session::hub_answer(m, &self.secret, |app| paired.contains(app), &mut self.rng).map_err(|e| name(&e))?;
                self.starting = Some(starting);
                send(b'm', &answer);
            }
            Some(&hub_session::KIND_CONFIRM) => {
                self.session = Some(self.starting.take().ok_or("NoStart")?.confirmed(m).map_err(|e| name(&e))?);
                self.next = 0;
                self.seal(Content::Description, &description().write(), false);
            }
            _ => {
                let mut out = [0u8; MAX_SEALED_LEN];
                let session = self.session.as_mut().ok_or("NoSession")?;
                let what = session.open(m, &mut out).map_err(|e| name(&e))?.what;
                if let What::Message(Content::Command, len) = what {
                    return self.asked(KitMessage::read(&out[..len]).map_err(|e| name(&e))?);
                }
                if session.has_ended() {
                    self.session = None;
                    send(b'x', b"Ended");
                }
            }
        }
        Ok(())
    }

    fn say(&mut self, m: KitMessage) {
        let mut plain = [0; MAX_LEN];
        let len = m.write(&mut plain);
        self.seal(Content::Command, &plain[..len], false);
    }

    fn asked(&mut self, m: KitMessage) -> Result<(), String> {
        let KitMessage::Ask(ask) = m else { return Err("NotARequest".into()) };
        send(b'a', format!("{ask:?}").as_bytes());
        match ask {
            Ask::Electrodes => self.asked = Some(Source::Electrodes),
            Ask::TestSignal => self.asked = Some(Source::TestSignal),
            Ask::CheckContact => self.check(false),
            // With anything at an electrode it is no zero, and the kit says so.
            Ask::StoreZeros if self.kohm.iter().any(|k| *k > 50.0) => self.stop(Stop::Zero),
            Ask::StoreZeros => {
                self.check(true);
                self.stop(Stop::ZerosKept);
            }
            Ask::Recheck if self.no_zeros => self.stop(Stop::NoZeros),
            Ask::Recheck => {
                self.check(false);
                // The app's own rule, for resistors: good enough with the reading's error on top.
                let good = self.kohm.iter().all(|k| *k < 32.0);
                self.stop(if good { Stop::NetPassed } else { Stop::NetNotPassed });
            }
            Ask::Stop => self.stop(Stop::Asked),
        }
        Ok(())
    }

    fn check(&mut self, keep_zeros: bool) {
        for driven in 0..PLACES - 1 {
            self.driven = driven;
            let place = Place::at(driven).expect("an electrode");
            self.say(KitMessage::Step(Step { driven: place, first: self.next, picoamperes: 6000, samples_per_cycle: CYCLE, before_ohm: BEFORE_OHM[0] as u32 }));
            self.samples(Source::ContactCheck, PER_MESSAGE, false);
            self.say(KitMessage::Reading(self.reading(place, keep_zeros)));
            if driven == 0 {
                self.say(KitMessage::Reading(self.reading(Place::Bias, keep_zeros)));
            }
        }
        self.no_zeros &= !keep_zeros;
        self.asked = Some(Source::Electrodes);
    }

    fn reading(&self, place: Place, no_zero: bool) -> Reading {
        let before = BEFORE_OHM[(place == Place::Bias) as usize];
        // The sine part of a switched current is 4/pi of it. A nanoampere through an ohm is a nanovolt.
        let nanovolts = |ohm: f64| NANOAMPS * 4.0 / PI * ohm;
        let ohm = self.kohm[place.index()] * 1000.0;
        // At 7.8125 Hz, 2 pi of them in a second.
        let turn = 2.0 * PI * RATE as f64 / CYCLE as f64 * ohm * self.nanofarads[place.index()] * 1e-9;
        let (at, behind) = (nanovolts(before + ohm / (1.0 + turn * turn)), nanovolts(ohm * turn / (1.0 + turn * turn)));
        Reading {
            place,
            overloaded: at > RANGE_NANOVOLTS,
            in_phase: at as i32,
            quadrature: -behind as i32,
            doubt: 600,
            sense_nanovolts: nanovolts(SENSE_OHM) as u32,
            sense_doubt: 300,
            sense_ohm: SENSE_OHM as u32,
            zero: (!no_zero && !self.no_zeros).then_some(Ratio { real: (before / SENSE_OHM * 1e6) as i32, imaginary: 0 }),
        }
    }

    fn stop(&mut self, why: Stop) {
        self.say(KitMessage::Stopped(why));
        self.end();
    }

    fn end(&mut self) {
        if let Some(Ok(end)) = self.session.take().map(|mut s| s.end()) {
            send(b'm', &end);
        }
    }

    /// One channel in microvolts: slow waves, a ten-a-second rhythm that comes and goes, noise, and a blink at the front every four seconds.
    fn microvolts(&mut self, source: Source, channel: usize) -> f64 {
        let t = self.next as f64 / RATE as f64;
        let c = channel as f64;
        let sine = |hz: f64, phase: f64| (2.0 * PI * hz * t + phase).sin();
        match source {
            Source::ContactCheck => {
                // A microvolt is a nanoampere through a kilohm. Through the one electrode, and at every site when it is the reference's.
                let on = self.driven == channel || self.driven == CHANNELS;
                let current = if self.next % CYCLE as u32 >= CYCLE as u32 / 2 { -NANOAMPS } else { NANOAMPS };
                if on { (current * (BEFORE_OHM[0] / 1000.0 + self.kohm[self.driven])).clamp(-187_000.0, 187_000.0) } else { 0.0 }
            }
            // The amplifier's own: a square wave, one a second.
            Source::TestSignal => 100.0 * if t.fract() < 0.5 { 1.0 } else { -1.0 },
            Source::Electrodes if self.off[channel] => 187_000.0 * sine(0.3, 0.0).signum(),
            Source::Electrodes => {
                let noise = (self.rng.next_u32() as f64 / u32::MAX as f64 - 0.5) * 12.0;
                let rhythm = (3.0 + 2.5 * c) * sine(10.0, 0.3 * c) * (0.6 + 0.4 * sine(0.35, 0.0));
                let since_blink = (t + 2.0) % 4.0 - 0.15;
                let blink = if channel < 2 { 110.0 * (-(since_blink / 0.08) * (since_blink / 0.08)).exp() } else { 0.0 };
                1500.0 * (c - 4.0) + 9.0 * sine(1.7, c) + 7.0 * sine(4.3, 2.0 * c) + rhythm + noise + blink
            }
        }
    }

    fn samples(&mut self, source: Source, mut count: usize, lose: bool) {
        let step = description().full_scale_microvolts() / (1u32 << 23) as f64;
        while count > 0 {
            let n = count.min(PER_MESSAGE);
            let first = self.next;
            let mut samples = [[0i32; CHANNELS]; PER_MESSAGE];
            for s in samples[..n].iter_mut() {
                *s = std::array::from_fn::<_, CHANNELS, _>(|c| (self.microvolts(source, c) / step) as i32) as Sample;
                self.next += 1;
            }
            let mut plain = [0u8; FIELDS_LEN + PER_MESSAGE * SAMPLE_LEN];
            let len = eeg_message::write(first, source, None, &samples[..n], &mut plain).expect("a message that fits");
            self.seal(Content::Eeg, &plain[..len], lose);
            count -= n;
        }
    }
}

fn main() {
    let mut kit = Kit { kohm: [2.0; PLACES], ..Kit::default() };
    let mut head = [0u8; 3];
    // The end of the test closes the pipe.
    while io::stdin().read_exact(&mut head).is_ok() {
        let mut body = vec![0u8; u16::from_be_bytes([head[1], head[2]]) as usize];
        io::stdin().read_exact(&mut body).expect("a whole command");
        let two = |at: usize| u16::from_be_bytes([body[at], body[at + 1]]);
        match head[0] {
            b'r' => {
                kit.rng = Rng(body[..].try_into().expect("32 bytes"), 0);
                kit.rng.fill_bytes(&mut kit.secret);
            }
            b'w' => kit.window = true,
            b'm' => {
                if let Err(why) = kit.message(&body) {
                    send(b'x', why.as_bytes());
                }
            }
            b's' => {
                let source = [kit.asked.unwrap_or(Source::Electrodes), Source::Electrodes, Source::TestSignal, Source::ContactCheck][body[0] as usize];
                kit.samples(source, two(1) as usize, false);
            }
            b'l' => kit.samples(Source::Electrodes, two(0) as usize, true),
            b'o' => kit.off[body[0] as usize] = true,
            b'c' => kit.kohm[body[0] as usize] = two(1) as f64,
            b'p' => kit.nanofarads[body[0] as usize] = two(1) as f64,
            b'd' => kit.seal(Content::Description, &description().write(), false),
            b'e' => kit.end(),
            b't' => kit.check(false),
            b'z' => kit.no_zeros = true,
            b'b' => kit.say(KitMessage::Status(Status { next: kit.next, micros: kit.next as u64 * 2000, battery_millivolts: 5300, supply_millivolts: 5000, battery_low: true, lost: 0, dropped: 0 })),
            b'q' => kit.stop(Stop::ALL.into_iter().find(|s| *s as u8 == body[0]).expect("a reason")),
            _ => send(b'x', b"UnknownCommand"),
        }
        send(b'k', &[]);
    }
}
