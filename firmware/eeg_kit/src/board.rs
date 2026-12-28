//! What the program needs from the box. The real one is `wba55.rs`; the tests' one is pretend.

use crate::link::Outgoing;

/// The two converters, each with its own select line. They share the clock, the data lines, RESET, PWDN and START.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Chip {
    /// U1, the ADS1299: eight channels, and the clock for both.
    U1 = 0,
    /// U2, the ADS1299-4.
    U2 = 1,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Pin {
    /// High: the converters are powered. Low: off.
    PowerDown,
    /// Low resets both. It also stops U1's clock, so U2 is reset by command instead.
    Reset,
    Start,
    Light,
}

/// The falls of one converter's data-ready line, counted by the chip's interrupt and not by the program's loop, so a loop that is late
/// still learns how many samples it missed.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct Beats {
    pub count: u32,
    /// The board's crystal at the last one.
    pub micros: u64,
}

/// A part of the box did not do what it was told.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Broken;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Event {
    /// A phone or computer has connected.
    Up,
    /// It is gone, with or without a goodbye.
    Down,
    /// One whole message, of this length, in the buffer given.
    Message(usize),
}

/// The length of one stored image. Two are kept.
pub const IMAGE_LEN: usize = 320;

pub trait Board {
    fn micros(&self) -> u64;
    fn wait_micros(&mut self, micros: u32);
    fn set(&mut self, pin: Pin, high: bool);
    /// One exchange with a converter, its select line low from the first byte to the last: SPI mode 1, 2 MHz at most, which also
    /// keeps the 4 clocks TI asks for between the bytes of a command.
    fn exchange(&mut self, chip: Chip, bytes: &mut [u8]) -> Result<(), Broken>;
    fn beats(&self) -> [Beats; 2];
    fn button_down(&self) -> bool;
    fn net_plugged(&self) -> bool;
    fn battery_millivolts(&mut self) -> Result<u16, Broken>;

    /// Random bytes from the chip's own source, with its health checks passed. Never anything else.
    fn random(&mut self, out: &mut [u8]) -> Result<(), Broken>;
    /// A key that this chip alone can make, the same at every start.
    fn device_key(&mut self, out: &mut [u8; 32]) -> Result<(), Broken>;
    /// One of the two images, all 0xFF when never written.
    fn read_image(&mut self, slot: usize, out: &mut [u8; IMAGE_LEN]) -> Result<(), Broken>;
    fn write_image(&mut self, slot: usize, image: &[u8; IMAGE_LEN]) -> Result<(), Broken>;
    /// The printed code, as the bench wrote it for the first start, or none.
    fn bench_code(&mut self) -> Option<[u8; 8]>;
    fn erase_bench_code(&mut self) -> Result<(), Broken>;

    /// Start the radio, silent. An error leaves the kit with no way to be reached, and it says so with its light.
    fn radio_start(&mut self) -> Result<(), Broken>;
    /// Whether the kit may be found. While somebody is connected it never is.
    fn radio_visible(&mut self, visible: bool);
    fn radio_event(&mut self, buffer: &mut [u8]) -> Option<Event>;
    /// The longest message the radio would take now. 0: its queue is full, or nobody is connected.
    fn radio_room(&self) -> usize;
    /// The longest message the link carries when nothing is waiting. 0: nobody is connected.
    fn radio_limit(&self) -> usize;
    /// False: not taken. What is given is always sealed, or a step of the pairing or the session start (`link.rs`).
    fn radio_send(&mut self, message: Outgoing) -> bool;
}
