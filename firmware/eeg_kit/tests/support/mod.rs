//! A pretend box: two converters that obey the data sheet's rules and nothing else, a head, a battery, a flash that can fail, a radio, and
//! the app's end of the channel, which is the apps' own code. **No person and no converter is behind it.** What it shows is not evidence about a kit.

#![allow(dead_code)]

use std::cell::{Ref, RefCell, RefMut};
use std::collections::VecDeque;
use std::rc::Rc;

use neurone_eeg_kit::board::{Beats, Board, Broken, Chip, Event, Pin, IMAGE_LEN};
use neurone_eeg_kit::kit::Kit;
use neurone_eeg_kit::link::Outgoing;
use neurone_npps_channel::eeg_message::{Description, EegMessage, Sample, Source};
use neurone_npps_channel::hub_pairing;
use neurone_npps_channel::hub_session::{self, Content, Session, What, MAX_SEALED_LEN};
use neurone_npps_channel::kit_message::{Ask, KitMessage, Reading, Step, Stop, MAX_LEN};
use rand_core::{CryptoRng, RngCore};

pub const CODE: &[u8; 8] = b"31415926";
const CLOCK: f64 = 2.048;

/// One converter. It ignores what the data sheet says it ignores, and stops the test on what the program must never do.
pub struct Converter {
    chip: Chip,
    pub registers: [u8; 24],
    continuous: bool,
    ready_at: Option<f64>,
    started: Option<f64>,
    pub made: u32,
    latched: Vec<u8>,
    /// Faults.
    pub silent: bool,
    pub status: Option<u8>,
    pub deaf_register: Option<u8>,
    pub id: Option<u8>,
}

const RESET: [u8; 24] = [0, 0x96, 0xC0, 0x60, 0, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0, 0, 0, 0, 0, 0, 0, 0x0F, 0, 0, 0];

impl Converter {
    fn new(chip: Chip) -> Converter {
        let mut c = Converter {
            chip,
            registers: RESET,
            continuous: true,
            ready_at: None,
            started: None,
            made: 0,
            latched: vec![0; 27],
            silent: false,
            status: None,
            deaf_register: None,
            id: None,
        };
        c.reset();
        c
    }

    pub fn is_continuous(&self) -> bool {
        self.continuous
    }

    fn channels(&self) -> usize {
        if self.chip == Chip::U1 {
            8
        } else {
            4
        }
    }

    pub fn reset(&mut self) {
        self.registers = RESET;
        self.registers[0] = if self.chip == Chip::U1 { 0x3E } else { 0x3C };
        if self.chip == Chip::U2 {
            self.registers[9..13].fill(0);
        }
        self.continuous = true;
    }

    fn exists(&self, r: usize) -> bool {
        r < 24 && !(self.chip == Chip::U2 && (9..13).contains(&r))
    }

    fn exchange(&mut self, bytes: &mut [u8]) {
        let op = bytes[0];
        match op {
            0x06 => self.reset(),
            0x10 => self.continuous = true,
            0x11 => self.continuous = false,
            0x20..=0x3F if !self.continuous => {
                let first = (op & 0x1F) as usize;
                for (i, b) in bytes[2..].iter_mut().enumerate() {
                    *b = self.registers.get(first + i).copied().unwrap_or(0);
                    if let (0, Some(id)) = (first + i, self.id) {
                        *b = id;
                    }
                }
                assert_eq!(bytes.len(), 2 + bytes[1] as usize + 1, "a read of as many registers as it asked for");
            }
            0x40..=0x5F if !self.continuous => {
                let first = (op & 0x1F) as usize;
                assert_eq!(bytes.len(), 2 + bytes[1] as usize + 1, "a write of as many registers as it said");
                for (i, b) in bytes[2..].iter().enumerate() {
                    let r = first + i;
                    assert!(self.exists(r) && ![0, 0x12, 0x13].contains(&r), "no such register, or read-only: {r:#x}");
                    if self.deaf_register != Some(r as u8) {
                        self.registers[r] = *b;
                    }
                }
            }
            0 if self.continuous => {
                for (b, from) in bytes.iter_mut().zip(self.latched.iter().chain(std::iter::repeat(&0))) {
                    *b = *from;
                }
            }
            _ => bytes.fill(0),
        }
    }

    fn period(&self) -> f64 {
        // 250 samples a second for 110, 500 for 101.
        let rate = self.registers[1] & 7;
        (1u32 << (7 + rate)) as f64 / CLOCK
    }
}

/// What the converters see.
pub struct Head {
    pub site: [f64; 9],
    /// A capacitor across that resistance, in farads.
    pub site_farad: [f64; 9],
    pub reference: f64,
    pub bias: f64,
    /// Protection resistors, in ohms: 601 k as built.
    pub guard: [f64; 9],
    pub nanoamps: f64,
    pub supply: f64,
}

/// The board's own filter, as a time, on what comes through the protection resistors: it turns every reading a little, at 0 ohm as well.
const FILTER: f64 = 1e-3;

/// The voltage across a resistor with a capacitor of time constant `tau` beside it, over its last value with none, under the switched current:
/// it goes from one end to the other in each half-cycle.
fn charged(made: u32, tau: f64) -> f64 {
    let (at, half) = (((made % 32) as f64 + 0.5) / 500.0, 32.0 / 500.0);
    if tau == 0.0 { 1.0 } else { 1.0 - 2.0 * (-at / tau).exp() / (1.0 + (-half / tau).exp()) }
}

pub struct World {
    pub now: f64,
    pub converters: [Converter; 2],
    beats: [Beats; 2],
    /// The converters' clock over what is written on it.
    pub clock: f64,
    /// Falls the interrupt will miss.
    pub miss: u32,
    pins: [bool; 3],
    pub light: bool,
    pub head: Head,
    pub battery: u16,
    pub button: bool,
    pub net: bool,
    pub images: [Vec<u8>; 2],
    /// Bytes the flash takes before the power goes.
    pub flash_dies_after: Option<usize>,
    pub bench_code: Option<[u8; 8]>,
    pub device: u8,
    pub random_works: bool,
    drawn: u64,
    pub radio_works: bool,
    pub visible: bool,
    pub connected: bool,
    pub limit: usize,
    pub jammed: bool,
    pub bus_dead: bool,
    to_kit: VecDeque<Event2>,
    pub from_kit: VecDeque<Vec<u8>>,
    pub ever_sent: usize,
}

pub enum Event2 {
    Up,
    Down,
    Message(Vec<u8>),
}

/// Site by U1's input: the board's net list, written here a second time on purpose.
const U1_SITES: [usize; 8] = [0, 2, 4, 6, 7, 5, 3, 1];

/// The EEG the pretend head makes, in microvolts, at a converter's own sample number.
pub fn brain(site: usize, made: u32) -> f64 {
    let t = made as f64 / 500.0;
    1000.0 * (site as f64 - 4.0) + (5.0 + site as f64) * (2.0 * std::f64::consts::PI * 10.0 * t).sin()
}

impl World {
    pub fn new() -> World {
        World {
            now: 0.0,
            converters: [Converter::new(Chip::U1), Converter::new(Chip::U2)],
            beats: [Beats::default(); 2],
            clock: 1.0,
            miss: 0,
            pins: [false; 3],
            light: false,
            head: Head { site: [0.0; 9], site_farad: [0.0; 9], reference: 0.0, bias: 0.0, guard: [601e3; 9], nanoamps: 6.6, supply: 5.0 },
            battery: 6100,
            button: false,
            net: true,
            images: [vec![0xFF; IMAGE_LEN], vec![0xFF; IMAGE_LEN]],
            flash_dies_after: None,
            bench_code: Some(*CODE),
            device: 1,
            random_works: true,
            drawn: 0,
            radio_works: true,
            visible: false,
            connected: false,
            limit: 244,
            jammed: false,
            bus_dead: false,
            to_kit: VecDeque::new(),
            from_kit: VecDeque::new(),
            ever_sent: 0,
        }
    }

    fn powered(&self) -> bool {
        self.pins[0]
    }

    /// U2 has a clock only while U1 gives it out.
    fn alive(&self, chip: usize) -> bool {
        self.powered() && self.pins[1] && self.converters[chip].ready_at.is_some_and(|t| self.now >= t)
    }

    fn wake(&mut self) {
        if !self.pins[1] {
            // The reset line resets both, and U1's clock output with them.
            self.converters.iter_mut().for_each(Converter::reset);
        }
        let clocked = [self.powered(), self.powered() && self.converters[0].registers[1] & 0x20 != 0];
        for (c, on) in self.converters.iter_mut().zip(clocked) {
            if !self.pins[0] {
                c.ready_at = None;
            } else if on && c.ready_at.is_none() {
                // 2^18 clocks, counted by the converter itself, so not before it has any.
                c.ready_at = Some(self.now + 128_000.0);
            }
        }
    }

    pub fn advance(&mut self, micros: f64) {
        self.now += micros;
        for i in 0..2 {
            while let Some(at) = self.converters[i].started {
                let next = at + self.converters[i].period() / self.clock;
                if next > self.now || !self.alive(i) {
                    break;
                }
                self.converters[i].started = Some(next);
                self.converters[i].made += 1;
                self.latch(i);
                if self.converters[i].silent || (i == 0 && self.miss > 0) {
                    self.miss = self.miss.saturating_sub(1);
                    continue;
                }
                self.beats[i] = Beats { count: self.beats[i].count.wrapping_add(1), micros: next as u64 };
            }
        }
    }

    fn latch(&mut self, chip: usize) {
        let head = &self.head;
        let [u1, u2] = &self.converters;
        let c = &self.converters[chip];
        let made = c.made;
        let wave = if made % 64 < 32 { 1.0 } else { -1.0 } * head.nanoamps;
        // Who carries the test current.
        let mut into = None;
        for (input, site) in U1_SITES.iter().enumerate() {
            if u1.registers[0x0F] >> input & 1 == 1 {
                assert!(into.replace(*site).is_none(), "one electrode at a time");
            }
        }
        if u2.registers[0x0F] & 1 == 1 {
            assert!(into.replace(8).is_none(), "one electrode at a time");
        }
        let through_reference = u2.registers[0x0F] >> 1 & 1 == 1;
        assert!(!(through_reference && into.is_some()), "one electrode at a time");
        let flows = head.bias.is_finite() && into.is_none_or(|s| head.site[s].is_finite()) && (!through_reference || head.reference.is_finite());
        let current = if flows && (into.is_some() || through_reference) { wave } else { 0.0 };
        let site = |s: usize| {
            if into == Some(s) {
                // Nanoamperes through ohms, in microvolts; or a current source with nowhere to go.
                if flows { wave * (head.guard[s] * charged(made, FILTER) + head.site[s] * charged(made, head.site[s] * head.site_farad[s])) / 1000.0 } else { wave.signum() * 1e9 }
            } else if through_reference {
                if flows { -wave * (601e3 * charged(made, FILTER) + head.reference) / 1000.0 } else { -wave.signum() * 1e9 }
            } else {
                brain(s, made)
            }
        };
        let test = if (made as f64 / 512.0) % 1.0 < 0.5 { 1875.0 } else { -1875.0 };
        let step = 4.5e6 / (24.0 * 8_388_608.0);
        let mut frame = vec![c.status.unwrap_or(0xC0), 0, 0];
        for input in 0..c.channels() {
            let setting = c.registers[5 + input];
            let electrode = match (c.chip, input) {
                (Chip::U1, i) => site(U1_SITES[i]),
                (Chip::U2, 0) => site(8),
                (Chip::U2, 1) => 0.0,
                (Chip::U2, 2) => current * 201.0,
                _ => current * (500e3 * charged(made, FILTER) + head.bias) / 1000.0,
            };
            let value = match setting {
                0x60 => electrode / step,
                0x65 if c.registers[2] == 0xD0 => test / step,
                // Half the supply on inputs 1 and 2, at gain 1.
                0x03 if input < 2 => head.supply / 2.0 / 4.5 * 8_388_608.0,
                _ => 0.0,
            };
            let value = value.clamp(-8_388_608.0, 8_388_607.0) as i32;
            frame.extend_from_slice(&value.to_be_bytes()[1..]);
        }
        self.converters[chip].latched = frame;
    }

    fn start_line(&mut self, high: bool) {
        for i in 0..2 {
            self.converters[i].started = if !high {
                None
            } else {
                // The filter settles first: 16393 clocks.
                self.converters[i].started.or(Some(self.now + 16_393.0 / CLOCK - self.converters[i].period()))
            };
            if high {
                self.converters[i].made = 0;
            }
        }
    }
}

#[derive(Clone)]
pub struct Bench(pub Rc<RefCell<World>>);

impl Bench {
    pub fn new() -> Bench {
        Bench(Rc::new(RefCell::new(World::new())))
    }
    pub fn world(&self) -> RefMut<'_, World> {
        self.0.borrow_mut()
    }
    pub fn look(&self) -> Ref<'_, World> {
        self.0.borrow()
    }
}

impl Board for Bench {
    fn micros(&self) -> u64 {
        self.look().now as u64
    }
    fn wait_micros(&mut self, micros: u32) {
        self.world().advance(micros as f64);
    }
    fn set(&mut self, pin: Pin, high: bool) {
        let mut w = self.world();
        match pin {
            Pin::Light => w.light = high,
            Pin::PowerDown => {
                w.pins[0] = high;
                w.wake();
            }
            Pin::Reset => {
                w.pins[1] = high;
                w.wake();
            }
            Pin::Start if w.pins[2] != high => {
                w.pins[2] = high;
                w.start_line(high);
            }
            Pin::Start => {}
        }
    }
    fn exchange(&mut self, chip: Chip, bytes: &mut [u8]) -> Result<(), Broken> {
        let mut w = self.world();
        if w.bus_dead {
            return Err(Broken);
        }
        if w.alive(chip as usize) {
            w.converters[chip as usize].exchange(bytes);
        } else {
            bytes.fill(0);
        }
        w.wake();
        let micros = bytes.len() as f64 * 8.0 / 1.5625 + 3.0;
        w.advance(micros);
        Ok(())
    }
    fn beats(&self) -> [Beats; 2] {
        self.look().beats
    }
    fn button_down(&self) -> bool {
        self.look().button
    }
    fn net_plugged(&self) -> bool {
        self.look().net
    }
    fn battery_millivolts(&mut self) -> Result<u16, Broken> {
        Ok(self.look().battery)
    }
    fn random(&mut self, out: &mut [u8]) -> Result<(), Broken> {
        let mut w = self.world();
        if !w.random_works {
            return Err(Broken);
        }
        w.drawn += 1;
        Bytes(w.drawn.wrapping_mul(0x9E37_79B9_7F4A_7C15)).fill_bytes(out);
        Ok(())
    }
    fn device_key(&mut self, out: &mut [u8; 32]) -> Result<(), Broken> {
        *out = [self.look().device; 32];
        Ok(())
    }
    fn read_image(&mut self, slot: usize, out: &mut [u8; IMAGE_LEN]) -> Result<(), Broken> {
        out.copy_from_slice(&self.look().images[slot]);
        Ok(())
    }
    fn write_image(&mut self, slot: usize, image: &[u8; IMAGE_LEN]) -> Result<(), Broken> {
        let mut w = self.world();
        let good = w.flash_dies_after.unwrap_or(IMAGE_LEN);
        w.images[slot].fill(0xFF);
        w.images[slot][..good].copy_from_slice(&image[..good]);
        if good < IMAGE_LEN {
            Err(Broken)
        } else {
            Ok(())
        }
    }
    fn bench_code(&mut self) -> Option<[u8; 8]> {
        self.look().bench_code
    }
    fn erase_bench_code(&mut self) -> Result<(), Broken> {
        self.world().bench_code = None;
        Ok(())
    }
    fn radio_start(&mut self) -> Result<(), Broken> {
        self.look().radio_works.then_some(()).ok_or(Broken)
    }
    fn radio_visible(&mut self, visible: bool) {
        self.world().visible = visible;
    }
    fn radio_event(&mut self, buffer: &mut [u8]) -> Option<Event> {
        let mut w = self.world();
        w.to_kit.pop_front().map(|e| match e {
            Event2::Up => Event::Up,
            Event2::Down => Event::Down,
            Event2::Message(m) => {
                buffer[..m.len()].copy_from_slice(&m);
                Event::Message(m.len())
            }
        })
    }
    fn radio_room(&self) -> usize {
        let w = self.look();
        if w.connected && !w.jammed && w.from_kit.len() < 4 {
            w.limit
        } else {
            0
        }
    }
    fn radio_limit(&self) -> usize {
        let w = self.look();
        if w.connected {
            w.limit
        } else {
            0
        }
    }
    fn radio_send(&mut self, message: Outgoing) -> bool {
        if self.radio_room() < message.bytes().len() {
            return false;
        }
        let mut w = self.world();
        w.ever_sent += 1;
        w.from_kit.push_back(message.bytes().to_vec());
        true
    }
}

/// Bytes that look random and never repeat. For tests.
pub struct Bytes(pub u64);
impl RngCore for Bytes {
    fn next_u32(&mut self) -> u32 {
        self.next_u64() as u32
    }
    fn next_u64(&mut self) -> u64 {
        self.0 = self.0.wrapping_add(0x9E37_79B9_7F4A_7C15);
        let z = (self.0 ^ self.0 >> 30).wrapping_mul(0xBF58_476D_1CE4_E5B9);
        z ^ z >> 27
    }
    fn fill_bytes(&mut self, out: &mut [u8]) {
        for c in out.chunks_mut(8) {
            c.copy_from_slice(&self.next_u64().to_be_bytes()[..c.len()]);
        }
    }
    fn try_fill_bytes(&mut self, out: &mut [u8]) -> Result<(), rand_core::Error> {
        self.fill_bytes(out);
        Ok(())
    }
}
impl CryptoRng for Bytes {}

/// What the app has had from the kit.
#[derive(Default)]
pub struct Had {
    pub description: Option<Description>,
    pub samples: Vec<(u32, Source, Sample)>,
    pub messages: Vec<KitMessage>,
    pub missing: u64,
    pub ended: bool,
    /// Messages that did not open. A test that expects none looks here.
    pub refused: usize,
    /// Sealed bytes of the EEG messages, to look for a reading in the clear.
    pub sealed: Vec<Vec<u8>>,
}

impl Had {
    pub fn steps(&self) -> Vec<Step> {
        self.messages.iter().filter_map(|m| if let KitMessage::Step(s) = m { Some(*s) } else { None }).collect()
    }
    pub fn readings(&self) -> Vec<Reading> {
        self.messages.iter().filter_map(|m| if let KitMessage::Reading(r) = m { Some(*r) } else { None }).collect()
    }
    pub fn stopped(&self) -> Option<Stop> {
        self.messages.iter().find_map(|m| if let KitMessage::Stopped(s) = m { Some(*s) } else { None })
    }
    pub fn of(&self, source: Source) -> Vec<(u32, Sample)> {
        self.samples.iter().filter(|s| s.1 == source).map(|s| (s.0, s.2)).collect()
    }
    /// Pairs of neighbours between which numbers are missing.
    pub fn gaps(&self) -> Vec<(u32, u32)> {
        self.samples.windows(2).filter(|w| w[1].0 != w[0].0 + 1).map(|w| (w[0].0, w[1].0)).collect()
    }
}

/// The app: the shared channel code, called as the apps' core calls it.
pub struct App {
    pub secret: [u8; 32],
    pub kit: Option<[u8; 32]>,
    pub session: Option<Session>,
    pub had: Had,
    rng: Bytes,
}

impl App {
    pub fn new(who: u8) -> App {
        App { secret: [who; 32], kit: None, session: None, had: Had::default(), rng: Bytes(who as u64) }
    }

    fn open(&mut self, m: &[u8]) {
        let Some(session) = &mut self.session else { panic!("the kit sent {m:?} with no session") };
        let mut plain = [0; MAX_SEALED_LEN];
        let Ok(opened) = session.open(m, &mut plain) else {
            self.had.refused += 1;
            return;
        };
        self.had.missing += opened.missing;
        match opened.what {
            What::End => self.had.ended = true,
            What::Message(Content::Description, n) => {
                let d = Description::read(&plain[..n]).expect("a description");
                assert!(self.had.description.replace(d).is_none(), "said once");
            }
            What::Message(Content::Eeg, n) => {
                assert!(self.had.description.is_some(), "no reading before the description");
                let e = EegMessage::read(&plain[..n]).expect("an EEG message");
                assert_eq!(e.contact, None, "the kit judges no contact");
                self.had.samples.extend(e.samples().map(|(i, s)| (i, e.source, s)));
                self.had.sealed.push(m.to_vec());
            }
            What::Message(Content::Command, n) => self.had.messages.push(KitMessage::read(&plain[..n]).expect("a kit message")),
        }
    }

    pub fn ask(&mut self, ask: Ask) -> Vec<u8> {
        let mut plain = [0; MAX_LEN];
        let n = KitMessage::Ask(ask).write(&mut plain);
        let mut sealed = vec![0; MAX_SEALED_LEN];
        let len = self.session.as_mut().expect("a session").seal(Content::Command, &plain[..n], &mut sealed).expect("sealed");
        sealed.truncate(len);
        sealed
    }
}

/// The kit on the bench, with an app in range.
pub struct Test {
    pub bench: Bench,
    pub kit: Kit<'static, Bench>,
}

impl Test {
    pub fn new() -> Test {
        Test::on(Bench::new())
    }

    pub fn on(bench: Bench) -> Test {
        // One a test, and the test is a process: the queue is as static as on the chip.
        let kit = Kit::new(bench.clone(), Box::leak(Box::default()), 15);
        Test { bench, kit }
    }

    /// Cut the power and switch on again. Flash stays; everything else goes.
    pub fn power_cycle(self) -> Test {
        {
            let mut w = self.bench.world();
            let fresh = World::new();
            w.converters = fresh.converters;
            w.beats = fresh.beats;
            w.pins = fresh.pins;
            w.connected = false;
            w.to_kit.clear();
            w.from_kit.clear();
            w.now = 0.0;
        }
        Test::on(self.bench)
    }

    /// Let time pass, the kit's loop turning every 0.4 ms, and give the app what the radio carried.
    pub fn run(&mut self, seconds: f64, mut app: Option<&mut App>) {
        let until = self.bench.look().now + seconds * 1e6;
        while self.bench.look().now < until {
            self.kit.poll();
            self.bench.world().advance(400.0);
            if let Some(app) = app.as_deref_mut() {
                while let Some(m) = self.take() {
                    app.open(&m);
                }
            }
        }
    }

    /// The oldest message on the air, unless the radio is jammed.
    pub fn take(&mut self) -> Option<Vec<u8>> {
        let mut w = self.bench.world();
        if w.jammed {
            return None;
        }
        w.from_kit.pop_front()
    }

    pub fn tell(&mut self, m: &[u8]) {
        self.bench.world().to_kit.push_back(Event2::Message(m.to_vec()));
        self.kit.poll();
    }

    pub fn connect(&mut self) {
        let mut w = self.bench.world();
        w.connected = true;
        w.to_kit.push_back(Event2::Up);
    }

    pub fn drop_link(&mut self) {
        {
            let mut w = self.bench.world();
            w.connected = false;
            w.from_kit.clear();
            w.to_kit.push_back(Event2::Down);
        }
        self.kit.poll();
    }

    pub fn press(&mut self) {
        self.run(0.01, None);
        self.bench.world().button = true;
        self.run(0.1, None);
        self.bench.world().button = false;
        self.run(0.01, None);
    }

    /// Pair, as the apps do. `None`: the kit did not answer.
    pub fn pair(&mut self, app: &mut App, code: &str) -> Option<()> {
        let (state, start) = hub_pairing::app_start(code, hub_pairing::ROLE_USER, &app.secret, &[0; 32], &mut app.rng).expect("a start");
        self.tell(&start);
        let reply = self.take()?;
        let (state, keys) = hub_pairing::app_reply(state, &reply).ok()?;
        self.tell(&keys);
        let paired = hub_pairing::app_result(state, &self.take()?).expect("the kit holds its key");
        app.kit = Some(paired.hub_x25519_pub);
        Some(())
    }

    /// Start a session. `None`: the kit did not answer.
    pub fn start(&mut self, app: &mut App) -> Option<()> {
        app.had = Had::default();
        let (state, start) = hub_session::app_start(&app.secret, &app.kit?, &mut app.rng).expect("a start");
        self.tell(&start);
        let (session, confirm) = hub_session::app_finish(state, &self.take()?).ok()?;
        app.session = Some(session);
        self.tell(&confirm);
        Some(())
    }

    /// One of the bench's checks, with the net joined at 0 ohm by whoever calls this, and how it ended.
    pub fn bench_check(&mut self, app: &mut App, ask: Ask) -> Option<Stop> {
        self.start(app).expect("started");
        let ask = app.ask(ask);
        self.tell(&ask);
        self.run(46.0, Some(app));
        assert!(app.had.of(Source::Electrodes).is_empty(), "no EEG from a bench check");
        assert!(app.had.ended, "it ends by itself");
        app.had.stopped()
    }

    /// A paired app and a kit fresh from the bench, with no zeros yet.
    pub fn paired() -> (Test, App) {
        let mut t = Test::new();
        assert_eq!((t.kit.fault(), t.kit.identity()), (None, Ok(())));
        let mut app = App::new(7);
        t.connect();
        t.press();
        t.pair(&mut app, "3141 5926").expect("paired");
        (t, app)
    }

    /// The same, with its zeros measured and a session begun.
    pub fn in_session() -> (Test, App) {
        let (mut t, mut app) = Test::paired();
        assert_eq!(t.bench_check(&mut app, Ask::StoreZeros), Some(Stop::ZerosKept));
        t.start(&mut app).expect("started");
        (t, app)
    }

    /// The same, past the contact check, with EEG running.
    pub fn streaming() -> (Test, App) {
        let (mut t, mut app) = Test::in_session();
        t.run(46.0, Some(&mut app));
        assert_eq!(app.had.stopped(), None);
        assert!(!app.had.of(Source::Electrodes).is_empty(), "EEG runs");
        app.had.samples.retain(|s| s.1 == Source::Electrodes);
        (t, app)
    }
}
