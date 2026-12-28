//! The kit's Bluetooth service (`radio/radio.c`) over a pretend copy of ST's library.
//!
//! **What this cannot show.** The library here does what ST's manual says, as we read it. The real one is compiled code of unknown content, and
//! no emulator has the chip's radio: range, timing, the interrupts (`radio/port.c`) and whether the library accepts what it is given are known
//! only on a real board.

use std::collections::VecDeque;
use std::ffi::c_int;
use std::sync::{Mutex, MutexGuard, Once};

const OK: u8 = 0;
const FULL: u8 = 0x64;
const BUSY: u8 = 0x93;
const FAILED: u8 = 0x91;
/// What the pretend library gives out.
const SERVICE: u16 = 0x0C;
const WRITE: u16 = 0x0D;
const NOTIFY: u16 = 0x0F;
const LINK: u16 = 0x0801;

extern "C" {
    fn np_kit_radio_start() -> i32;
    fn np_kit_radio_visible(wanted: u8);
    fn np_kit_radio_run();
    fn np_kit_radio_room() -> u16;
    fn np_kit_radio_limit() -> u16;
    fn np_kit_radio_send(message: *const u8, length: u16) -> i32;
    fn np_kit_radio_next(buffer: *mut u8, capacity: u16, length: *mut u16) -> i32;
    fn BLECB_Indication(data: *const u8, length: u16, ext: *const u8, ext_length: u16) -> u8;
    fn HostStack_Process();
    fn BLEPLAT_Init();
    fn BLEPLAT_TimerStart(id: u16, timeout: u32) -> u8;
    fn BLEPLAT_TimerStop(id: u16);
    fn BLEPLAT_AesEcbEncrypt(key: *const u8, input: *const u8, output: *mut u8);
    fn BLEPLAT_PkaStartP256Key(key: *const u32) -> c_int;
    fn BLEPLAT_PkaStartDhKey(key: *const u32, theirs: *const u32) -> c_int;
}

struct World {
    now: u32,
    drawn: u8,
    restarts: u32,
    /// Every command, by name with what matters of it.
    asked: Vec<String>,
    /// What the next calls of a command answer. Without one, all is well.
    answers: Vec<(&'static str, u8)>,
    config: Vec<(u8, Vec<u8>)>,
    uuids: Vec<[u8; 16]>,
    advert: Vec<u8>,
    events: VecDeque<Vec<u8>>,
    inside: bool,
    /// The notification being put together, and those that went out whole.
    half: Vec<u8>,
    sent: Vec<Vec<u8>>,
    expired: Vec<u16>,
    aes: Option<([u8; 16], [u8; 16])>,
    /// What a start said when each of its steps failed in turn, and at last when none did.
    starts: Vec<i32>,
}

static WORLD: Mutex<World> = Mutex::new(World {
    now: 1_000_000,
    drawn: 0,
    restarts: 0,
    asked: Vec::new(),
    answers: Vec::new(),
    config: Vec::new(),
    uuids: Vec::new(),
    advert: Vec::new(),
    events: VecDeque::new(),
    inside: false,
    half: Vec::new(),
    sent: Vec::new(),
    expired: Vec::new(),
    aes: None,
    starts: Vec::new(),
});

fn world() -> MutexGuard<'static, World> {
    WORLD.lock().unwrap_or_else(|e| e.into_inner())
}

/// One command of the library: noted, never from inside the library's own work, and answered as the test asked.
fn command(name: &'static str, what: String) -> u8 {
    let mut w = world();
    assert!(!w.inside, "{name} was called while the library worked");
    w.asked.push(if what.is_empty() { name.into() } else { format!("{name} {what}") });
    match w.answers.iter().position(|(n, _)| *n == name) {
        Some(i) => w.answers.remove(i).1,
        None => OK,
    }
}

/// SAFETY: `p` holds `n` bytes.
unsafe fn bytes(p: *const u8, n: usize) -> Vec<u8> {
    unsafe { std::slice::from_raw_parts(p, n) }.to_vec()
}

mod library {
    use super::*;

    #[no_mangle]
    extern "C" fn np_port_start() -> i32 {
        command("clocks", String::new()) as i32
    }
    #[no_mangle]
    extern "C" fn np_port_run() {}
    #[no_mangle]
    extern "C" fn np_kit_millis() -> u32 {
        world().now
    }
    #[no_mangle]
    extern "C" fn np_kit_restart() {
        world().restarts += 1;
    }
    #[no_mangle]
    unsafe extern "C" fn np_kit_random(out: *mut u8, length: u32) {
        let mut w = world();
        for i in 0..length as usize {
            w.drawn = w.drawn.wrapping_add(1);
            unsafe { *out.add(i) = w.drawn };
        }
    }
    #[no_mangle]
    unsafe extern "C" fn np_kit_aes128(key: *const [u8; 16], block: *const [u8; 16], out: *mut [u8; 16]) {
        unsafe {
            world().aes = Some((*key, *block));
            *out = core::array::from_fn(|i| 0x40 + i as u8);
        }
    }

    #[no_mangle]
    extern "C" fn BleStack_Init(_: *const u8) -> u8 {
        command("init", String::new())
    }
    #[no_mangle]
    extern "C" fn BleStack_Process() -> u8 {
        let next = {
            let mut w = world();
            w.inside = true;
            w.events.pop_front()
        };
        // SAFETY: the event lives through the call.
        let held = next.filter(|e| unsafe { BLECB_Indication(e.as_ptr(), e.len() as u16, std::ptr::null(), 0) } != 0);
        let mut w = world();
        w.inside = false;
        if let Some(e) = held {
            w.events.push_front(e);
        }
        w.events.is_empty() as u8
    }
    #[no_mangle]
    extern "C" fn BLEPLATCB_TimerExpiry(id: u16) {
        world().expired.push(id);
    }
    #[no_mangle]
    unsafe extern "C" fn aci_hal_write_config_data(offset: u8, length: u8, value: *const u8) -> u8 {
        let value = unsafe { bytes(value, length as usize) };
        world().config.push((offset, value));
        command("config", String::new())
    }
    #[no_mangle]
    extern "C" fn aci_hal_set_tx_power_level(_: u8, level: u8) -> u8 {
        command("power", format!("{level:#x}"))
    }
    #[no_mangle]
    unsafe extern "C" fn aci_gap_init(role: u8, privacy: u8, _: u8, service: *mut u16, name: *mut u16, appearance: *mut u16) -> u8 {
        unsafe { (*service, *name, *appearance) = (5, 6, 8) };
        command("gap", format!("role {role} privacy {privacy}"))
    }
    #[no_mangle]
    #[allow(clippy::too_many_arguments)]
    unsafe extern "C" fn aci_gap_set_discoverable(
        _: u8, _: u16, _: u16, address: u8, _: u8, name_length: u8, _: *const u8, length: u8, list: *const u8, _: u16, _: u16,
    ) -> u8 {
        let list = unsafe { bytes(list, length as usize) };
        world().advert = list;
        command("advertise", format!("address {address} name {name_length}"))
    }
    #[no_mangle]
    extern "C" fn aci_gap_set_non_discoverable() -> u8 {
        command("silent", String::new())
    }
    #[no_mangle]
    extern "C" fn aci_gap_delete_ad_type(kind: u8) -> u8 {
        command("leave out", format!("{kind:#x}"))
    }
    #[no_mangle]
    extern "C" fn aci_gap_terminate(connection: u16, _: u8) -> u8 {
        assert_eq!(connection, LINK);
        command("end", String::new())
    }
    #[no_mangle]
    extern "C" fn aci_gatt_init() -> u8 {
        command("gatt", String::new())
    }
    #[no_mangle]
    unsafe extern "C" fn aci_gatt_add_service(_: u8, uuid: *const [u8; 16], _: u8, _: u8, handle: *mut u16) -> u8 {
        unsafe {
            world().uuids.push(*uuid);
            *handle = SERVICE;
        }
        command("service", String::new())
    }
    #[no_mangle]
    #[allow(clippy::too_many_arguments)]
    unsafe extern "C" fn aci_gatt_add_char(
        _: u16, _: u8, uuid: *const [u8; 16], length: u16, properties: u8, _: u8, _: u8, _: u8, _: u8, handle: *mut u16,
    ) -> u8 {
        unsafe {
            world().uuids.push(*uuid);
            *handle = if properties == 0x08 { WRITE } else { NOTIFY };
        }
        command("characteristic", format!("{length} properties {properties:#x}"))
    }
    #[no_mangle]
    unsafe extern "C" fn aci_gatt_update_char_value(_: u16, _: u16, _: u8, length: u8, value: *const u8) -> u8 {
        let name = unsafe { bytes(value, length as usize) };
        command("name", String::from_utf8(name).expect("text"))
    }
    #[no_mangle]
    #[allow(clippy::too_many_arguments)]
    unsafe extern "C" fn aci_gatt_update_char_value_ext(
        connection: u16, service: u16, handle: u16, kind: u8, whole: u16, offset: u16, length: u8, value: *const u8,
    ) -> u8 {
        assert_eq!((connection, service, handle), (LINK, SERVICE, NOTIFY));
        let answer = command("notify", String::new());
        if answer == OK {
            let mut w = world();
            w.half.truncate(offset as usize);
            assert_eq!(w.half.len(), offset as usize, "a piece is missing");
            w.half.extend(unsafe { bytes(value, length as usize) });
            if kind == 1 {
                assert_eq!(w.half.len(), whole as usize);
                let whole = std::mem::take(&mut w.half);
                w.sent.push(whole);
            }
        }
        answer
    }
    #[no_mangle]
    extern "C" fn aci_gatt_exchange_config(_: u16) -> u8 {
        command("size", String::new())
    }
    #[no_mangle]
    extern "C" fn aci_l2cap_connection_parameter_update_req(_: u16, from: u16, to: u16, latency: u16, timeout: u16) -> u8 {
        command("interval", format!("{from} {to} {latency} {timeout}"))
    }
    #[no_mangle]
    extern "C" fn hci_le_set_default_phy(_: u8, _: u8, _: u8) -> u8 {
        command("default rate", String::new())
    }
    #[no_mangle]
    extern "C" fn hci_le_set_phy(_: u16, _: u8, tx: u8, rx: u8, _: u16) -> u8 {
        command("rate", format!("{tx} {rx}"))
    }
    #[no_mangle]
    extern "C" fn hci_le_set_data_length(_: u16, octets: u16, _: u16) -> u8 {
        command("packets", octets.to_string())
    }
}

/// The steps of a start that must succeed.
const STEPS: [&str; 9] = ["clocks", "init", "config", "power", "gatt", "gap", "name", "service", "characteristic"];

/// The one radio of this program, which the tests take in turn: idle, silent and with nothing noted.
struct Radio(#[allow(dead_code)] MutexGuard<'static, ()>);

fn radio() -> Radio {
    static TURN: Mutex<()> = Mutex::new(());
    static START: Once = Once::new();
    let turn = TURN.lock().unwrap_or_else(|e| e.into_inner());
    START.call_once(|| {
        let start = || {
            let said = unsafe { np_kit_radio_start() };
            world().starts.push(said);
        };
        for step in STEPS {
            world().answers.push((step, FAILED));
            start();
        }
        let mut w = world();
        (w.asked, w.config, w.uuids) = Default::default();
        drop(w);
        start();
    });
    Radio(turn)
}

impl Drop for Radio {
    fn drop(&mut self) {
        world().answers.clear();
        self.lose();
        unsafe { np_kit_radio_visible(0) };
        self.pass(3000);
        while self.next().is_some() {}
        let mut w = world();
        (w.advert, w.half, w.sent, w.expired) = Default::default();
        w.restarts = 0;
    }
}

#[derive(Debug, PartialEq)]
enum Got {
    Up,
    Down,
    Message(Vec<u8>),
}

impl Radio {
    fn run(&self) {
        unsafe { np_kit_radio_run() }
    }
    /// So many milliseconds, one pass in each.
    fn pass(&self, millis: u32) {
        for _ in 0..millis {
            world().now += 1;
            self.run();
        }
    }
    fn visible(&self, wanted: bool) {
        unsafe { np_kit_radio_visible(wanted as u8) }
        self.pass(1100);
    }
    fn event(&self, bytes: &[u8]) {
        world().events.push_back(bytes.to_vec());
        // So the link layer tells the kit that the library has work.
        unsafe { HostStack_Process() }
    }
    fn vendor(&self, code: u16, rest: &[u8]) {
        let mut e = vec![4, 0xFF, 2 + rest.len() as u8];
        e.extend(code.to_le_bytes());
        e.extend(rest);
        self.event(&e);
    }
    /// A phone connects, and nothing more.
    fn link(&self) {
        let mut e = vec![4, 0x3E, 31, 0x0A, 0];
        e.extend(LINK.to_le_bytes());
        e.resize(3 + 31, 0);
        self.event(&e);
        self.pass(2);
    }
    /// A connected phone that listens, which the kit has heard of.
    fn connect(&self) {
        self.link();
        assert_eq!(self.next(), Some(Got::Up));
        self.listen(1);
    }
    fn listen(&self, on: u8) {
        self.wrote(NOTIFY + 2, 0, false, &[on, 0]);
        self.pass(2);
    }
    fn lose(&self) {
        let [low, high] = LINK.to_le_bytes();
        self.event(&[4, 0x05, 4, 0, low, high, 0x13]);
        self.pass(3);
    }
    /// The phone's ATT_MTU.
    fn size(&self, mtu: u16) {
        self.vendor(0x0C03, &[LINK.to_le_bytes(), mtu.to_le_bytes()].concat());
        self.pass(2);
    }
    fn wrote(&self, handle: u16, offset: u16, more: bool, data: &[u8]) {
        let offset = offset | (more as u16) << 15;
        let mut e: Vec<u8> = [LINK, handle, offset, data.len() as u16].iter().flat_map(|v| v.to_le_bytes()).collect();
        e.extend(data);
        self.vendor(0x0C01, &e);
    }
    /// The app writes one message, which the library gives in pieces.
    fn write(&self, message: &[u8]) {
        let count = message.len().div_ceil(200);
        for (i, piece) in message.chunks(200).enumerate() {
            self.wrote(WRITE + 1, 200 * i as u16, i + 1 < count, piece);
        }
    }
    fn next(&self) -> Option<Got> {
        let (mut buffer, mut length) = ([0; 512], 0);
        match unsafe { np_kit_radio_next(buffer.as_mut_ptr(), 512, &mut length) } {
            0 => None,
            1 => Some(Got::Up),
            2 => Some(Got::Down),
            _ => Some(Got::Message(buffer[..length as usize].to_vec())),
        }
    }
    fn room(&self) -> u16 {
        unsafe { np_kit_radio_room() }
    }
    fn limit(&self) -> u16 {
        unsafe { np_kit_radio_limit() }
    }
    fn send(&self, message: &[u8]) -> bool {
        unsafe { np_kit_radio_send(message.as_ptr(), message.len() as u16) == 0 }
    }
    fn asked(&self, what: &str) -> usize {
        world().asked.iter().filter(|a| a.starts_with(what)).count()
    }
    fn answer(&self, what: &'static str, with: u8, times: usize) {
        world().answers.extend(std::iter::repeat_n((what, with), times));
    }
}

fn message(length: usize) -> Vec<u8> {
    (0..length).map(|i| (i * 7) as u8).collect()
}

/// @verifies REQ-FWEEG-10#a
#[test]
fn a_start_says_nothing_of_the_kit_and_a_failed_step_is_no_radio() {
    let r = radio();
    let w = world();
    let (last, failed) = w.starts.split_last().expect("started");
    assert_eq!((*last, failed.len()), (0, STEPS.len()));
    assert!(failed.iter().all(|s| *s != 0), "{failed:?}");
    // Drawn anew: the secrets the address on the air is made of, and both fixed addresses. No number of the chip's.
    let of = |offset: u8| w.config.iter().find(|c| c.0 == offset).expect("set").1.clone();
    assert_ne!(of(0x18), of(0x08));
    assert_eq!((of(0x18).len(), of(0x08).len(), of(0x2E).len()), (16, 16, 6));
    assert_eq!((of(0x00), of(0x2E)[5] >> 6), (of(0x2E), 3));
    // Bluetooth's own pairing is off, each way of it.
    assert_eq!(of(0xB0), [0xF0]);
    assert!(w.asked.contains(&"gap role 1 privacy 2".into()) && w.asked.contains(&"name Kit".into()));
    drop(w);
    assert!(unsafe { BLEPLAT_PkaStartP256Key([0; 8].as_ptr()) != 0 && BLEPLAT_PkaStartDhKey([0; 8].as_ptr(), [0; 16].as_ptr()) != 0 });
    drop(r);
}

/// @verifies REQ-FWEEG-10#a
#[test]
fn the_service_is_the_one_the_apps_look_for() {
    let _r = radio();
    let all = include_str!("../../../common/npps/constants.json");
    let after = |from: &str, key: &str| {
        let (_, rest) = all.split_once(from).and_then(|(_, r)| r.split_once(key)).expect("in the file");
        rest.trim_start_matches([':', ' ', '"']).split(['"', ',', '\n']).next().expect("a value").to_owned()
    };
    let base = after("\"GattIds\"", "\"uuidBase\"");
    let uuid = |name: &str| {
        let id: u16 = after(&format!("\"name\": \"{name}\""), "\"value\"").parse().expect("a number");
        let text = base.replacen("-0000-", &format!("-{id:04X}-"), 1).replace('-', "");
        let mut b: [u8; 16] = core::array::from_fn(|i| u8::from_str_radix(&text[2 * i..2 * i + 2], 16).expect("hex"));
        b.reverse();
        b
    };
    let wanted = ["SERVICE_ID", "EEG_KIT_WRITE_ID", "EEG_KIT_NOTIFY_ID"].map(uuid);
    assert_eq!(world().uuids, wanted);
}

/// @verifies REQ-FWEEG-10#a
#[test]
fn it_can_be_found_only_when_wanted_and_alone() {
    let r = radio();
    let before = (r.asked("advertise"), r.asked("silent"));
    r.pass(3000);
    assert_eq!(r.asked("advertise"), before.0);
    r.visible(true);
    assert_eq!(r.asked("advertise address 2 name 0"), before.0 + 1);
    // The service and nothing else, and not the transmit power.
    let advert = world().advert.clone();
    assert_eq!((advert.len(), advert[0]), (17, 7));
    assert!(r.asked("leave out 0xa") > 0);
    // The connection ends the advertising, and it does not begin again beside it.
    r.connect();
    r.pass(3000);
    assert_eq!((r.asked("advertise"), r.asked("silent")), (before.0 + 1, before.1));
    r.lose();
    r.pass(1100);
    assert_eq!(r.asked("advertise"), before.0 + 2);
    r.visible(false);
    assert_eq!(r.asked("silent"), before.1 + 1);
    // A refusal is tried again, once a second.
    r.answer("advertise", BUSY, 2);
    r.visible(true);
    r.pass(2200);
    assert_eq!(r.asked("advertise"), before.0 + 5);
}

/// @verifies REQ-FWEEG-10#b
#[test]
fn a_link_is_asked_for_size_and_speed_and_a_refusal_changes_nothing() {
    let r = radio();
    let asked = || ["rate 2 2", "packets 251", "size", "interval 12 24 0 400"].map(|a| r.asked(a));
    let before = asked();
    r.connect();
    r.pass(100);
    assert_eq!(asked(), before.map(|n| n + 1));
    // 20 until the phone has said what it takes; then the smaller of the two, and never less than the standard's least.
    assert_eq!((r.limit(), r.room()), (20, 20));
    for (theirs, limit) in [(185, 182), (517, 509), (512, 509), (247, 244), (5, 20)] {
        r.size(theirs);
        assert_eq!((r.limit(), r.room()), (limit, limit), "{theirs}");
    }
    r.lose();
    assert_eq!(r.next(), Some(Got::Down));

    for step in ["rate", "packets", "size", "interval"] {
        r.answer(step, FAILED, 200);
    }
    r.connect();
    r.pass(5000);
    assert_eq!(r.limit(), 20);
    assert!(r.send(&message(20)));
    assert_eq!(world().sent, [message(20)]);
    // It gives up asking.
    let after = asked();
    r.pass(5000);
    assert_eq!(asked(), after);
}

/// @verifies REQ-FWEEG-10#c
#[test]
fn a_full_radio_says_so_and_loses_nothing_it_took() {
    let r = radio();
    r.link();
    assert_eq!((r.limit(), r.room(), r.send(&[1])), (0, 0, false), "not before the program has heard of the link");
    assert_eq!(r.next(), Some(Got::Up));
    assert_eq!((r.limit(), r.room()), (20, 0), "nobody listens yet");
    r.listen(1);
    r.size(517);
    let long = message(509);
    assert!(!r.send(&message(510)) && !r.send(&[]));
    assert!(r.send(&long));
    assert_eq!((world().sent.pop(), r.room()), (Some(long.clone()), 509));

    // Full at the first piece, and then in the middle of a message: it waits, whole, and the next is refused.
    for at in 0..2 {
        if at == 1 {
            r.answer("notify", OK, 2);
        }
        r.answer("notify", FULL, 1);
        assert!(r.send(&long));
        assert_eq!((world().sent.len(), r.room(), r.send(&[1])), (0, 0, false));
        // Not asked again at once, but as soon as the library says there is room.
        let asked = r.asked("notify");
        r.run();
        assert_eq!(r.asked("notify"), asked);
        r.vendor(0x0C16, &[0, 0, 0, 0]);
        world().now += 1;
        // Its own work is only done when there is some, and a refusal leaves some.
        r.pass(2);
        assert_eq!((world().sent.pop(), r.room()), (Some(long.clone()), 509));
    }
    // And without a word from it, soon.
    r.answer("notify", BUSY, 3);
    assert!(r.send(&long));
    r.pass(60);
    assert_eq!(world().sent.pop(), Some(long));
    // An app that stops listening is sent nothing.
    r.listen(0);
    assert_eq!((r.limit(), r.room()), (509, 0));
}

/// @verifies REQ-FWEEG-10#c
#[test]
fn a_message_from_the_app_comes_whole_or_not_at_all() {
    let r = radio();
    r.connect();
    let (first, second) = (message(509), message(33));
    // The second waits in the library until the first is fetched.
    r.write(&first);
    r.write(&second);
    r.pass(10);
    assert_eq!(r.next(), Some(Got::Message(first)));
    assert_eq!(r.next(), None);
    r.pass(3);
    assert_eq!(r.next(), Some(Got::Message(second)));

    // A piece out of its place, one too many, a length that is not there, another connection's.
    r.wrote(WRITE + 1, 0, true, &message(50));
    r.wrote(WRITE + 1, 60, false, &message(50));
    for i in 0..4 {
        r.wrote(WRITE + 1, 200 * i, i < 3, &message(200));
    }
    r.vendor(0x0C01, &[1, 8, 14, 0, 0, 0, 90, 0, 1, 2]);
    r.vendor(0x0C01, &[2, 8, 14, 0, 0, 0, 1, 0, 1]);
    r.event(&[4, 0xFF, 200, 1, 0x0C]);
    r.event(&[4]);
    r.event(&[2, 0, 0]);
    r.pass(20);
    // The fourth piece of 200 begins at 600, after the first three were given up.
    assert_eq!(r.next(), None);
    // The link is as good as before.
    r.write(&message(20));
    r.pass(3);
    assert_eq!(r.next(), Some(Got::Message(message(20))));

    // Longer than the program has room for.
    r.write(&message(20));
    r.pass(3);
    let mut length = 9;
    assert_eq!(unsafe { np_kit_radio_next([0u8; 8].as_mut_ptr(), 8, &mut length) }, 0);
    assert_eq!((length, r.next()), (0, None));
}

/// @verifies REQ-FWEEG-10#d
#[test]
fn a_lost_link_takes_everything_with_it() {
    let r = radio();
    r.connect();
    r.size(517);
    r.answer("notify", FULL, 1000);
    assert!(r.send(&message(300)));
    r.write(&message(40));
    r.pass(3);
    // Lost, and another phone there at once: the program hears both, in order, and nothing of the first.
    r.lose();
    world().answers.clear();
    r.link();
    assert_eq!((r.limit(), r.room()), (0, 0));
    assert_eq!((r.next(), r.limit(), r.next(), r.next()), (Some(Got::Down), 0, Some(Got::Up), None));
    // The size and the listening are the new phone's own.
    assert_eq!((r.limit(), r.room()), (20, 0));
    r.listen(1);
    r.pass(100);
    assert_eq!((world().sent.len(), r.room()), (0, 20));
    // Come and gone unseen is only gone.
    r.lose();
    assert_eq!(r.next(), Some(Got::Down));
    r.link();
    r.lose();
    assert_eq!((r.next(), r.next()), (Some(Got::Down), None));
}

/// @verifies REQ-FWEEG-10#d
#[test]
fn an_error_ends_the_link_and_a_broken_library_the_program() {
    let r = radio();
    r.connect();
    let before = r.asked("end");
    r.answer("notify", FAILED, 1);
    // The first try to end it is refused.
    r.answer("end", BUSY, 1);
    assert!(r.send(&message(20)));
    assert_eq!((r.room(), r.send(&[1])), (0, false));
    r.pass(40);
    assert_eq!(r.asked("end"), before + 2);
    // A connection that failed, and an end that did, are neither.
    r.event(&[4, 0x3E, 4, 0x0A, 0x3E, 9, 0]);
    r.event(&[4, 0x05, 4, 0x0C, 1, 8, 0]);
    r.pass(4);
    assert_eq!(r.next(), None);
    assert_eq!(world().restarts, 0);
    r.event(&[4, 0x10, 1, 0]);
    r.pass(2);
    assert_eq!(world().restarts, 1);
}

/// @verifies REQ-FWEEG-10#a
#[test]
fn the_librarys_timers_and_its_cipher_are_as_it_wants_them() {
    let r = radio();
    unsafe {
        BLEPLAT_Init();
        assert_eq!([(1, 50), (2, 80), (3, 60)].map(|(id, ms)| BLEPLAT_TimerStart(id, ms)), [0; 3]);
        // Started again, it counts from now; stopped, it never comes.
        r.pass(40);
        BLEPLAT_TimerStart(1, 50);
        BLEPLAT_TimerStop(3);
        r.pass(30);
        assert_eq!(world().expired, []);
        r.pass(100);
        assert_eq!(world().expired, [2, 1]);
        assert_eq!((10..21).map(|id| BLEPLAT_TimerStart(id, 9)).max(), Some(0));
        assert_ne!(BLEPLAT_TimerStart(30, 9), 0);
        BLEPLAT_Init();

        let (key, block): ([u8; 16], [u8; 16]) = (core::array::from_fn(|i| i as u8), core::array::from_fn(|i| 0x20 + i as u8));
        let mut out = [0; 16];
        BLEPLAT_AesEcbEncrypt(key.as_ptr(), block.as_ptr(), out.as_mut_ptr());
        // The library counts from the last byte, FIPS 197 from the first.
        let turned = |mut b: [u8; 16]| {
            b.reverse();
            b
        };
        assert_eq!(world().aes, Some((turned(key), turned(block))));
        assert_eq!(turned(out), core::array::from_fn(|i| 0x40 + i as u8));
    }
}
