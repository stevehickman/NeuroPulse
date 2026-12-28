//! The board layer on the STM32WBA55CG (RM0493 Rev 7, DS14127 Rev 10; pins from the board's net list).
//!
//! **IT COMPILES AND NOTHING MORE IS KNOWN. NO LINE OF THIS FILE HAS RUN ON A CHIP**, and no test covers it. Every address and bit
//! was read from the reference manual or ST's CMSIS header, none was tried. Bring-up goes through it with a logic analyser before anything is trusted.
//!
//! Registers are named by hand, because the program uses few and a register crate would bring more code to review than this file has.
//!
//! **The interrupts:** the radio in the middle of an exchange (level 0), then the converters' data-ready lines (4), then everything else of
//! the radio's (5 and 15; `radio/port.c`). The loop reads the converters, so a pass of the library's own work must stay under the 2 ms of a sample.
//!
//! **Left for the real board:** how long the library holds the loop and the data-ready lines; the lock against debuggers (read-out
//! protection), set by a programmer and not from here.

use core::alloc::{GlobalAlloc, Layout};
use core::cell::{Cell, UnsafeCell};
use core::ptr;
use core::sync::atomic::{AtomicBool, Ordering};

use cortex_m::asm;
use cortex_m::interrupt::{free, CriticalSection, InterruptNumber, Mutex};
use cortex_m::peripheral::NVIC;

use crate::board::{Beats, Board, Broken, Chip, Event, Pin, IMAGE_LEN};
use crate::link::Outgoing;

// ─── registers ─────────────────────────────────────────────────────────────────────────────────────────────────────────

const TIM2: usize = 0x4000_0000;
const IWDG: usize = 0x4000_3000;
const SPI1: usize = 0x4001_3000;
const FLASH: usize = 0x4002_2000;
const ICACHE: usize = 0x4003_0400;
const GPIOA: usize = 0x4202_0000;
const GPIOB: usize = 0x4202_0400;
const RNG: usize = 0x420C_0800;
const SAES: usize = 0x420C_0C00;
const PWR: usize = 0x4602_0800;
const RCC: usize = 0x4602_0C00;
const ADC4: usize = 0x4602_1000;
const EXTI: usize = 0x4602_2000;
/// The 512 bytes the maker writes once.
const OTP: usize = 0x0BF9_0000;

fn read(address: usize) -> u32 {
    // SAFETY: only this file calls it, with the word-aligned register addresses above, all present on this chip.
    unsafe { ptr::read_volatile(address as *const u32) }
}

fn write(address: usize, value: u32) {
    // SAFETY: as `read`. No register written here moves memory that Rust owns.
    unsafe { ptr::write_volatile(address as *mut u32, value) }
}

fn change(address: usize, clear: u32, set: u32) {
    write(address, read(address) & !clear | set);
}

/// Wait until `done`, a tenth of a second at most by the instruction count, for this also runs before the clock does.
fn until(done: impl Fn() -> bool) -> Result<(), Broken> {
    for _ in 0..1_000_000 {
        if done() {
            return Ok(());
        }
        asm::nop();
    }
    Err(Broken)
}

// ─── the clock and the two data-ready lines ────────────────────────────────────────────────────────────────────────────

struct Time {
    high: Cell<u32>,
    last: Cell<u32>,
}

static TIME: Mutex<Time> = Mutex::new(Time { high: Cell::new(0), last: Cell::new(0) });
static BEATS: Mutex<Cell<[Beats; 2]>> = Mutex::new(Cell::new([Beats { count: 0, micros: 0 }; 2]));

/// The crystal, in microseconds. The timer wraps in 71 minutes, and the loop asks thousands of times a second.
fn micros(cs: &CriticalSection) -> u64 {
    let t = TIME.borrow(cs);
    let now = read(TIM2 + 0x24);
    if now < t.last.replace(now) {
        t.high.set(t.high.get().wrapping_add(1));
    }
    (t.high.get() as u64) << 32 | now as u64
}

/// The data-ready lines: U1's is PB14, U2's is PA6. Each has its own interrupt line, and both come here.
unsafe extern "C" fn data_ready() {
    free(|cs| {
        let now = micros(cs);
        let fallen = read(EXTI + 0x10) & (1 << 14 | 1 << 6);
        write(EXTI + 0x10, fallen);
        let beats = BEATS.borrow(cs);
        let mut b = beats.get();
        for (beat, line) in b.iter_mut().zip([14, 6]) {
            if fallen & 1 << line != 0 {
                *beat = Beats { count: beat.count.wrapping_add(1), micros: now };
            }
        }
        beats.set(b);
    });
}

#[derive(Clone, Copy)]
struct Line(u16);

// SAFETY: 17 and 25 are EXTI6 and EXTI14 in the chip's interrupt list, and both are in the table below.
unsafe impl InterruptNumber for Line {
    fn number(self) -> u16 {
        self.0
    }
}

/// An interrupt nobody asked for stops the program, and the watchdog starts it again.
unsafe extern "C" fn unexpected() {
    cortex_m::peripheral::SCB::sys_reset();
}

const LINES: usize = 72;

#[link_section = ".vector_table.interrupts"]
#[no_mangle]
pub static __INTERRUPTS: [unsafe extern "C" fn(); LINES] = {
    let mut t: [unsafe extern "C" fn(); LINES] = [unexpected; LINES];
    t[17] = data_ready;
    t[25] = data_ready;
    #[cfg(feature = "st-radio")]
    {
        t[61] = st::np_kit_radio_low_irq;
        t[66] = st::np_kit_radio_irq;
    }
    t
};

// ─── the board ─────────────────────────────────────────────────────────────────────────────────────────────────────────

/// Pages 125 to 127: the code the bench wrote, and the two images.
const CODE_PAGE: usize = 125;
const IMAGE_PAGES: [usize; 2] = [126, 127];
const PAGE_LEN: usize = 8192;

/// Steps of 16 bytes in one quiet moment of 1.1 ms: each takes 0.12 ms (DS14127, flash memory programming, typical).
const STEPS: usize = 5;

fn page(number: usize) -> usize {
    0x0800_0000 + number * PAGE_LEN
}

pub struct Wba55(());

static TAKEN: AtomicBool = AtomicBool::new(false);

impl Wba55 {
    /// Set up the clocks and the pins. `None` the second time.
    pub fn take() -> Option<Wba55> {
        if TAKEN.swap(true, Ordering::Relaxed) {
            return None;
        }
        // A step that fails leaves something dead that the kit's own checks then find.
        let _ = clocks();
        pins();
        spi();
        beats();
        let _ = adc();
        write(RNG, 1 << 2);
        // The watchdog: 8 s of the 32 kHz clock over 64 (`UC-494`).
        write(IWDG, 0xCCCC);
        write(IWDG, 0x5555);
        write(IWDG + 0x04, 4);
        write(IWDG + 0x08, 4000);
        Some(Wba55(()))
    }

    /// Tell the watchdog that the loop still turns.
    pub fn alive(&mut self) {
        write(IWDG, 0xAAAA);
    }
}

/// 100 MHz from the board's 32 MHz crystal, whose accuracy the sample rate is measured against.
fn clocks() -> Result<(), Broken> {
    // Power, then the higher core voltage, before the speed.
    change(RCC + 0x94, 0, 1 << 2 | 1 << 5);
    change(PWR + 0x0C, 0, 1 << 16);
    until(|| read(PWR + 0x0C) & 1 << 15 != 0)?;
    change(FLASH, 0xF, 3 | 1 << 8);
    change(RCC + 0x210, 0x3F << 16, crystal_trim() << 16);
    change(RCC, 0, 1 << 16);
    until(|| read(RCC) & 1 << 17 != 0)?;
    // 32 MHz / 2 x 25 / 4. The radio's bus gets a quarter of it.
    write(RCC + 0x28, 3 | 3 << 2 | 1 << 8 | 1 << 18);
    write(RCC + 0x34, 24 | 3 << 24);
    change(RCC + 0x200, 7, 6);
    change(RCC, 0, 1 << 24);
    until(|| read(RCC) & 1 << 25 != 0)?;
    change(RCC + 0x1C, 3, 3);
    until(|| read(RCC + 0x1C) >> 2 & 3 == 3)?;
    write(ICACHE, 1);
    // GPIOA, GPIOB, RNG, SAES; TIM2; SPI1. The random source runs from the 16 MHz oscillator, which stays on.
    change(RCC + 0x8C, 0, 1 | 1 << 1 | 1 << 18 | 1 << 19);
    change(RCC + 0x9C, 0, 1);
    change(RCC + 0xA4, 0, 1 << 12);
    change(RCC + 0xE4, 3 << 12, 2 << 12);
    // One microsecond a step.
    write(TIM2 + 0x28, 99);
    write(TIM2 + 0x2C, u32::MAX);
    write(TIM2 + 0x14, 1);
    write(TIM2, 1);
    Ok(())
}

/// The load the crystal needs to be exact, which the radio does. ST measures it for each board and writes it once, in the last record numbered 0:
/// 16 bytes, the number last and the trim before it. A board without one gets ST's usual value. The rest of the record holds the board's
/// own address, and is not read.
fn crystal_trim() -> u32 {
    (0..32)
        .rev()
        .map(|i| read(OTP + 16 * i + 12) >> 16)
        .find(|end| end >> 8 == 0)
        .map(|end| end & 0xFF)
        .filter(|trim| *trim < 0x40)
        .unwrap_or(0x0C)
}

const INPUT: u32 = 0;
const OUTPUT: u32 = 1;
const OTHER: u32 = 2;
const ANALOG: u32 = 3;

fn mode(port: usize, pin: usize, mode: u32) {
    change(port, 3 << (2 * pin), mode << (2 * pin));
}

fn level(port: usize, pin: usize, high: bool) {
    write(port + 0x18, 1 << (pin + if high { 0 } else { 16 }));
}

fn is_high(port: usize, pin: usize) -> bool {
    read(port + 0x10) & 1 << pin != 0
}

const SELECT: [usize; 2] = [12, 5];

fn pins() {
    // Both select lines high before they are outputs. The converters off, in reset, stopped.
    for pin in SELECT {
        level(GPIOA, pin, true);
        mode(GPIOA, pin, OUTPUT);
    }
    for pin in [0, 9, 15] {
        level(GPIOB, pin, false);
        mode(GPIOB, pin, OUTPUT);
    }
    mode(GPIOA, 1, OUTPUT);
    // SPI1 is alternate function 5 on PA15 (to the converters), PB3 (from them) and PB4 (the clock). The first two are debug pins at reset;
    // the two-wire debug port is not among them.
    for (port, pin) in [(GPIOA, 15), (GPIOB, 3), (GPIOB, 4)] {
        let shift = 4 * (pin % 8);
        change(port + 0x20 + 4 * (pin / 8), 0xF << shift, 5 << shift);
        change(port + 0x0C, 3 << (2 * pin), 0);
        mode(port, pin, OTHER);
    }
    for (port, pin) in [(GPIOB, 14), (GPIOA, 6), (GPIOA, 2), (GPIOA, 11)] {
        mode(port, pin, INPUT);
    }
    mode(GPIOA, 7, ANALOG);
}

/// Mode 1, first bit first, 100 MHz / 64 = 1.6 MHz. The select lines are ours.
fn spi() {
    write(SPI1, 1 << 12);
    write(SPI1 + 0x08, 7 | 5 << 28);
    write(SPI1 + 0x0C, 1 << 22 | 1 << 24 | 1 << 26 | 1 << 31);
}

fn beats() {
    // Line 14 from port B, line 6 from port A; falling.
    change(EXTI + 0x6C, 0xFF << 16, 1 << 16);
    change(EXTI + 0x64, 0xFF << 16, 0);
    change(EXTI + 0x04, 0, 1 << 14 | 1 << 6);
    change(EXTI + 0x80, 0, 1 << 14 | 1 << 6);
    for line in [Line(17), Line(25)] {
        // Under the radio, which has the highest.
        write(0xE000_E400 + (line.0 as usize & !3), read(0xE000_E400 + (line.0 as usize & !3)) & !(0xFF << (8 * (line.0 % 4))) | 0x40 << (8 * (line.0 % 4)));
        // SAFETY: the handler is in the table and shares only what a critical section guards.
        unsafe { NVIC::unmask(line) };
    }
}

fn adc() -> Result<(), Broken> {
    // The bus clock over 4. The longest sampling, for the battery's 75 kohm divider.
    change(ADC4 + 0x308, 0xF << 18, 2 << 18);
    write(ADC4, 1 << 12);
    write(ADC4 + 0x08, 1 << 28);
    until(|| read(ADC4) & 1 << 12 != 0)?;
    change(ADC4 + 0x08, 0, 1 << 31);
    until(|| read(ADC4 + 0x08) & 1 << 31 == 0)?;
    write(ADC4 + 0x14, 7);
    write(ADC4 + 0x28, 1 << 2);
    write(ADC4, 1);
    change(ADC4 + 0x08, 0, 1);
    until(|| read(ADC4) & 1 != 0)
}

fn exchange(bytes: &mut [u8]) -> Result<(), Broken> {
    write(SPI1 + 0x04, bytes.len() as u32);
    change(SPI1, 0, 1);
    change(SPI1, 0, 1 << 9);
    let mut sent = 0;
    let mut got = 0;
    let mut patience = 1_000_000u32;
    while got < bytes.len() {
        let state = read(SPI1 + 0x14);
        if state & 1 << 1 != 0 && sent < bytes.len() {
            // SAFETY: the data register takes a byte for a byte.
            unsafe { ptr::write_volatile((SPI1 + 0x20) as *mut u8, bytes[sent]) };
            sent += 1;
        }
        // What came is behind what went, so the byte it replaces has been sent.
        if state & 1 != 0 && got < sent {
            // SAFETY: as above.
            bytes[got] = unsafe { ptr::read_volatile((SPI1 + 0x30) as *const u8) };
            got += 1;
        }
        patience -= 1;
        if patience == 0 {
            break;
        }
    }
    let ended = until(|| read(SPI1 + 0x14) & 1 << 3 != 0);
    write(SPI1 + 0x18, 0xFF8);
    change(SPI1, 1, 0);
    ended.and(if got == bytes.len() { Ok(()) } else { Err(Broken) })
}

/// The radio's interrupts draw from the same source, so each word is taken whole.
fn random(out: &mut [u8]) -> Result<(), Broken> {
    for chunk in out.chunks_mut(4) {
        let word = Cell::new(0);
        until(|| {
            free(|_| {
                let ready = read(RNG + 0x04) & 1 != 0;
                if ready {
                    word.set(read(RNG + 0x08));
                }
                ready
            })
        })?;
        // A failed health check, now or just before; or the 0 that RM0493 §24.3.5 says not to take.
        if read(RNG + 0x04) & (1 << 1 | 1 << 2 | 1 << 5 | 1 << 6) != 0 || word.get() == 0 {
            return Err(Broken);
        }
        chunk.copy_from_slice(&word.get().to_be_bytes()[..chunk.len()]);
    }
    Ok(())
}

/// Do one change of the flash. The processor stands still meanwhile, so once the radio runs the link layer is asked for the time first, as ST
/// does it, and a change it finds no time for is not made. `micros` is ST's own time for the change, and a tenth of a millisecond over.
fn in_quiet(micros: u32, change: impl FnOnce() -> Result<(), Broken>) -> Result<(), Broken> {
    #[cfg(feature = "st-radio")]
    if st::STARTED.load(Ordering::Relaxed) {
        // SAFETY: called from the one loop, and outside the library.
        if unsafe { st::np_kit_radio_quiet(micros) } != 0 {
            return Err(Broken);
        }
        let done = change();
        // SAFETY: the quiet moment was given just above.
        unsafe { st::np_kit_radio_quiet_end() };
        return done;
    }
    let _ = micros;
    change()
}

fn flash_unlock() {
    if read(FLASH + 0x28) & 1 << 31 != 0 {
        write(FLASH + 0x08, 0x4567_0123);
        write(FLASH + 0x08, 0xCDEF_89AB);
    }
}

fn flash_done() -> Result<(), Broken> {
    // An erase takes milliseconds: longer than `until` waits, and counted here instead.
    for _ in 0..10 {
        if until(|| read(FLASH + 0x20) & (1 << 16 | 1 << 17) == 0).is_ok() {
            let errors = read(FLASH + 0x20) & 0x20FA;
            write(FLASH + 0x20, errors | 1);
            return if errors == 0 { Ok(()) } else { Err(Broken) };
        }
    }
    Err(Broken)
}

fn flash_erase(number: usize) -> Result<(), Broken> {
    flash_unlock();
    let _ = flash_done();
    let done = in_quiet(4_100, || {
        write(FLASH + 0x28, 1 << 1 | (number as u32) << 3);
        change(FLASH + 0x28, 0, 1 << 16);
        flash_done()
    });
    write(FLASH + 0x28, 1 << 31);
    forget_cached();
    done
}

/// The instruction cache also holds data read from flash.
fn forget_cached() {
    change(ICACHE, 0, 1 << 1);
    let _ = until(|| read(ICACHE + 0x04) & 1 == 0);
}

impl Board for Wba55 {
    fn micros(&self) -> u64 {
        free(micros)
    }

    fn wait_micros(&mut self, wait: u32) {
        let from = self.micros();
        while self.micros() - from <= wait as u64 {}
    }

    fn set(&mut self, pin: Pin, high: bool) {
        match pin {
            Pin::PowerDown => level(GPIOB, 0, high),
            Pin::Reset => level(GPIOB, 9, high),
            Pin::Start => level(GPIOB, 15, high),
            Pin::Light => level(GPIOA, 1, high),
        }
    }

    fn exchange(&mut self, chip: Chip, bytes: &mut [u8]) -> Result<(), Broken> {
        level(GPIOA, SELECT[chip as usize], false);
        let done = exchange(bytes);
        // 4 of the converter's clocks (2 us) from the last bit to the select line, and 2 before the next.
        self.wait_micros(2);
        level(GPIOA, SELECT[chip as usize], true);
        self.wait_micros(1);
        done
    }

    fn beats(&self) -> [Beats; 2] {
        free(|cs| BEATS.borrow(cs).get())
    }

    fn button_down(&self) -> bool {
        !is_high(GPIOA, 2)
    }

    fn net_plugged(&self) -> bool {
        !is_high(GPIOA, 11)
    }

    fn battery_millivolts(&mut self) -> Result<u16, Broken> {
        write(ADC4, 1 << 2);
        change(ADC4 + 0x08, 0, 1 << 2);
        until(|| read(ADC4) & 1 << 2 != 0)?;
        // A quarter of the battery, against the kit's 3.3 V, which is taken as exact. The converters' own reading is the true check.
        Ok(((read(ADC4 + 0x40) & 0xFFF) * 4 * 3300 / 4095) as u16)
    }

    fn random(&mut self, out: &mut [u8]) -> Result<(), Broken> {
        random(out)
    }

    /// Two fixed blocks, wrapped by the secure AES engine under the chip's own hardware key (DHUK), which no program can read
    /// (RM0493 §26.4.14, "Key wrapping").
    fn device_key(&mut self, out: &mut [u8; 32]) -> Result<(), Broken> {
        const LABEL: &[u8; 32] = b"NeurOne EEG kit record key v1   ";
        write(SAES, 0);
        until(|| read(SAES + 0x04) & 1 << 3 == 0)?;
        // ECB encryption, a key of 256 bits, wrapped-key mode, from the hardware key.
        let settings = 1 << 18 | 1 << 24 | 1 << 28;
        write(SAES, settings);
        until(|| read(SAES + 0x04) & 1 << 7 != 0)?;
        write(SAES, settings | 1);
        let mut done = Ok(());
        for (to, from) in out.chunks_exact_mut(16).zip(LABEL.chunks_exact(16)) {
            for w in from.chunks_exact(4) {
                write(SAES + 0x08, u32::from_be_bytes([w[0], w[1], w[2], w[3]]));
            }
            done = done.and(until(|| read(SAES + 0x304) & 1 != 0));
            for w in to.chunks_exact_mut(4) {
                w.copy_from_slice(&read(SAES + 0x0C).to_be_bytes());
            }
            write(SAES + 0x308, 1);
        }
        let failed = read(SAES + 0x304) & 0xE != 0;
        write(SAES, 0);
        done.and(if failed || out == LABEL || *out == [0; 32] { Err(Broken) } else { Ok(()) })
    }

    fn read_image(&mut self, slot: usize, out: &mut [u8; IMAGE_LEN]) -> Result<(), Broken> {
        let from = page(*IMAGE_PAGES.get(slot).ok_or(Broken)?);
        for (i, w) in out.chunks_exact_mut(4).enumerate() {
            w.copy_from_slice(&read(from + 4 * i).to_le_bytes());
        }
        Ok(())
    }

    fn write_image(&mut self, slot: usize, image: &[u8; IMAGE_LEN]) -> Result<(), Broken> {
        let number = *IMAGE_PAGES.get(slot).ok_or(Broken)?;
        flash_erase(number)?;
        flash_unlock();
        write(FLASH + 0x28, 1);
        let mut done = Ok(());
        for (part, bytes) in image.chunks(16 * STEPS).enumerate() {
            done = done.and_then(|()| {
                in_quiet(1_100, || {
                    let mut done = Ok(());
                    for (i, four) in bytes.chunks_exact(16).enumerate() {
                        // The four words of one step must not be parted.
                        free(|_| {
                            for (j, w) in four.chunks_exact(4).enumerate() {
                                write(page(number) + 16 * (part * STEPS + i) + 4 * j, u32::from_le_bytes([w[0], w[1], w[2], w[3]]));
                            }
                        });
                        done = done.and(flash_done());
                    }
                    done
                })
            });
        }
        write(FLASH + 0x28, 1 << 31);
        forget_cached();
        done
    }

    fn bench_code(&mut self) -> Option<[u8; 8]> {
        let mut code = [0; 8];
        for (i, w) in code.chunks_exact_mut(4).enumerate() {
            w.copy_from_slice(&read(page(CODE_PAGE) + 4 * i).to_le_bytes());
        }
        (code != [0xFF; 8]).then_some(code)
    }

    fn erase_bench_code(&mut self) -> Result<(), Broken> {
        flash_erase(CODE_PAGE)
    }

    #[cfg(feature = "st-radio")]
    fn radio_start(&mut self) -> Result<(), Broken> {
        random(&mut [0; 4])?;
        // SAFETY: called once, from the one loop, as include/np_kit_radio.h asks.
        if unsafe { st::np_kit_radio_start() } != 0 {
            return Err(Broken);
        }
        st::STARTED.store(true, Ordering::Relaxed);
        Ok(())
    }

    #[cfg(feature = "st-radio")]
    fn radio_visible(&mut self, visible: bool) {
        // SAFETY: it takes and keeps nothing but the number.
        unsafe { st::np_kit_radio_visible(visible as u8) }
    }

    #[cfg(feature = "st-radio")]
    fn radio_event(&mut self, buffer: &mut [u8]) -> Option<Event> {
        let capacity = u16::try_from(buffer.len()).unwrap_or(u16::MAX);
        let mut length = 0;
        // SAFETY: the pointer and the capacity are of one live buffer, and the C side keeps neither.
        let what = unsafe {
            st::np_kit_radio_run();
            st::np_kit_radio_next(buffer.as_mut_ptr(), capacity, &mut length)
        };
        match what {
            1 => Some(Event::Up),
            2 => Some(Event::Down),
            3 => Some(Event::Message(length.min(capacity) as usize)),
            _ => None,
        }
    }

    #[cfg(feature = "st-radio")]
    fn radio_room(&self) -> usize {
        // SAFETY: it takes and keeps nothing.
        unsafe { st::np_kit_radio_room() as usize }
    }

    #[cfg(feature = "st-radio")]
    fn radio_limit(&self) -> usize {
        // SAFETY: it takes and keeps nothing.
        unsafe { st::np_kit_radio_limit() as usize }
    }

    #[cfg(feature = "st-radio")]
    fn radio_send(&mut self, message: Outgoing) -> bool {
        let m = message.bytes();
        let Ok(length) = u16::try_from(m.len()) else { return false };
        // SAFETY: the C side copies the bytes before it returns.
        unsafe { st::np_kit_radio_send(m.as_ptr(), length) == 0 }
    }

    // Without ST's library there is no radio, and nothing takes its place.
    #[cfg(not(feature = "st-radio"))]
    fn radio_start(&mut self) -> Result<(), Broken> {
        Err(Broken)
    }
    #[cfg(not(feature = "st-radio"))]
    fn radio_visible(&mut self, _: bool) {}
    #[cfg(not(feature = "st-radio"))]
    fn radio_event(&mut self, _: &mut [u8]) -> Option<Event> {
        None
    }
    #[cfg(not(feature = "st-radio"))]
    fn radio_room(&self) -> usize {
        0
    }
    #[cfg(not(feature = "st-radio"))]
    fn radio_limit(&self) -> usize {
        0
    }
    #[cfg(not(feature = "st-radio"))]
    fn radio_send(&mut self, _: Outgoing) -> bool {
        false
    }
}

/// `include/np_kit_radio.h`: what the radio side in C (`radio/`) offers, and what it asks of the program.
#[cfg(feature = "st-radio")]
mod st {
    use core::sync::atomic::AtomicBool;

    use aes::cipher::{generic_array::GenericArray, BlockEncrypt, KeyInit};

    pub static STARTED: AtomicBool = AtomicBool::new(false);

    /// Never less than was asked for: a source that fails starts the kit again, and the start then finds it and says so with the light.
    #[no_mangle]
    unsafe extern "C" fn np_kit_random(out: *mut u8, length: u32) {
        // SAFETY: the C side gives a buffer of this length.
        let out = unsafe { core::slice::from_raw_parts_mut(out, length as usize) };
        if super::random(out).is_err() {
            np_kit_restart();
        }
    }

    #[no_mangle]
    unsafe extern "C" fn np_kit_aes128(key: *const [u8; 16], block: *const [u8; 16], out: *mut [u8; 16]) {
        // SAFETY: the C side gives three live arrays of 16 bytes.
        unsafe {
            let mut b = GenericArray::from(*block);
            aes::Aes128::new(GenericArray::from_slice(&*key)).encrypt_block(&mut b);
            *out = b.into();
        }
    }

    #[no_mangle]
    extern "C" fn np_kit_millis() -> u32 {
        (cortex_m::interrupt::free(super::micros) / 1000) as u32
    }

    #[no_mangle]
    extern "C" fn np_kit_restart() {
        cortex_m::peripheral::SCB::sys_reset();
    }

    extern "C" {
        pub fn np_kit_radio_start() -> i32;
        pub fn np_kit_radio_visible(wanted: u8);
        pub fn np_kit_radio_quiet(micros: u32) -> i32;
        pub fn np_kit_radio_quiet_end();
        pub fn np_kit_radio_run();
        pub fn np_kit_radio_room() -> u16;
        pub fn np_kit_radio_limit() -> u16;
        pub fn np_kit_radio_send(message: *const u8, length: u16) -> i32;
        pub fn np_kit_radio_next(buffer: *mut u8, capacity: u16, length: *mut u16) -> i32;
        pub fn np_kit_radio_irq();
        pub fn np_kit_radio_low_irq();
    }
}

// ─── the heap, for the pairing alone ───────────────────────────────────────────────────────────────────────────────────

/// The pairing's elliptic-curve crate needs a heap (`common/npps-channel`). It allocates a few small blocks and frees them all within one
/// step, so memory is handed out from the bottom up and taken back when the last block is freed. **Every block is wiped when it is freed**
/// (`OI-SIMFW-86`).
const HEAP_LEN: usize = 4096;

#[repr(align(8))]
struct Heap {
    bytes: UnsafeCell<[u8; HEAP_LEN]>,
    used: Mutex<Cell<(usize, usize)>>,
}

// SAFETY: `used` is guarded by a critical section, and hands no byte out twice before `dealloc` has taken it back.
unsafe impl Sync for Heap {}

#[global_allocator]
static HEAP: Heap = Heap { bytes: UnsafeCell::new([0; HEAP_LEN]), used: Mutex::new(Cell::new((0, 0))) };

// SAFETY: a block given out lies inside `bytes`, is aligned as asked and overlaps no live block.
unsafe impl GlobalAlloc for Heap {
    unsafe fn alloc(&self, layout: Layout) -> *mut u8 {
        free(|cs| {
            let used = self.used.borrow(cs);
            let (end, live) = used.get();
            let base = self.bytes.get() as usize;
            let at = (base + end).next_multiple_of(layout.align()) - base;
            match at.checked_add(layout.size()) {
                Some(end) if end <= HEAP_LEN => {
                    used.set((end, live + 1));
                    (base + at) as *mut u8
                }
                _ => ptr::null_mut(),
            }
        })
    }

    unsafe fn dealloc(&self, block: *mut u8, layout: Layout) {
        for i in 0..layout.size() {
            // SAFETY: the caller gives back a block `alloc` made, of this size.
            unsafe { ptr::write_volatile(block.add(i), 0) };
        }
        free(|cs| {
            let used = self.used.borrow(cs);
            let (end, live) = used.get();
            used.set(if live <= 1 { (0, 0) } else { (end, live - 1) });
        });
    }
}

/// A program that has lost its way starts again. The start wipes the memory that held any signal, and the session's keys are gone.
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! {
    cortex_m::peripheral::SCB::sys_reset()
}
