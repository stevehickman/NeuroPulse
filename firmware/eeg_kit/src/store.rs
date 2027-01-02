//! What the kit keeps across a power cut (`REQ-FWEEG-07`): its own key, its printed code, the count of failed pairings, the apps it is paired
//! with, the zeros of the net it was measured with, and whether a protection resistor may be shorted. **No signal, ever.**
//!
//! The record is sealed under a key that the chip makes from its own hardware secret and that no other chip can make
//! (`kit_record.rs`; `wba55.rs` for the chip's part). Two images are kept, and the older one is written, so a power cut while writing leaves the
//! other whole.
//!
//! **A possible short is remembered until the bench's check has passed**, whatever app asks and however often the kit is switched off. An image that is
//! damaged, or missing where there was one, may have been the one that said so, and counts as saying it. This memory protects nobody: the resistors do.
//!
//! **What this does not do.** A chip whose debug port is open gives its secrets to a programmer that runs its own code on it. The board must be locked
//! (read-out protection level 1 at least) before a key in it means anything, and that is a bench step nobody has done (NP-FW-HUB-001 §8.2a).

use neurone_npps_channel::hub_pairing::{parse_code, AttemptStore, StoreError, TableEntry, KEY_LEN};
use neurone_npps_channel::kit_message::{Ratio, PLACES};
use neurone_npps_channel::kit_record::{open_record, seal_record};
use zeroize::{Zeroize, Zeroizing};

use crate::board::{Board, Broken, IMAGE_LEN};
use crate::contact::Zeros;

/// `UC-493`. Phones and computers the kit remembers. One more pushes out the oldest.
pub const APPS: usize = 4;
/// The first byte of a record.
const VERSION: u8 = 2;

/// Why the kit has no identity, and cannot be reached.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum NoIdentity {
    /// The storage, the random source or the chip's key failed.
    Broken,
    /// Nobody has written the printed code yet, or what was kept does not open.
    NoCode,
}

#[derive(Clone)]
pub struct Record {
    /// Counts the writes, so the newer of the two images is known.
    turn: u32,
    pub secret: [u8; KEY_LEN],
    pub code: [u8; 8],
    failures: u32,
    apps: [[u8; KEY_LEN]; APPS],
    pub zeros: Option<Zeros>,
    /// A protection resistor may be shorted ([`crate::contact`]).
    pub held: bool,
}

impl Drop for Record {
    fn drop(&mut self) {
        self.secret.zeroize();
        self.code.zeroize();
    }
}

struct Cursor<'a>(&'a mut [u8]);

impl<'a> Cursor<'a> {
    /// The next `n` bytes. The layout is fixed and shorter than an image, which the test of a whole record shows.
    fn next(&mut self, n: usize) -> &'a mut [u8] {
        let (head, rest) = core::mem::take(&mut self.0).split_at_mut(n);
        self.0 = rest;
        head
    }
    fn u32(&mut self) -> u32 {
        self.next(4).iter().fold(0, |v, b| v << 8 | *b as u32)
    }
    fn i32(&mut self) -> i32 {
        self.u32() as i32
    }
}

impl Record {
    /// Read what is kept, or make the kit's key at its first start.
    pub fn load<B: Board>(b: &mut B) -> Result<Record, NoIdentity> {
        let mut key = Zeroizing::new([0; 32]);
        b.device_key(&mut key).map_err(|_| NoIdentity::Broken)?;
        let mut newest: Option<Record> = None;
        // Images that open, their turns' difference, and one that does not and is not empty.
        let (mut whole, mut turns, mut damaged) = (0, 0, false);
        for slot in 0..2 {
            let mut image = Zeroizing::new([0; IMAGE_LEN]);
            b.read_image(slot, &mut image).map_err(|_| NoIdentity::Broken)?;
            let empty = image.iter().all(|b| *b == 0xFF);
            let read = open_record(&key, &mut image[..]).and_then(Record::read);
            damaged |= read.is_none() && !empty;
            if let Some(r) = &read {
                whole += 1;
                turns = r.turn.abs_diff(turns);
            }
            if let Some(r) = read.filter(|r| newest.as_ref().is_none_or(|n| r.turn > n.turn)) {
                newest = Some(r);
            }
        }
        if let Some(mut r) = newest {
            // Both are written at the first start, so there are always two, one write apart.
            r.held |= whole != 2 || turns != 1;
            return Ok(r);
        }
        let code = Zeroizing::new(b.bench_code().ok_or(NoIdentity::NoCode)?);
        if core::str::from_utf8(&code[..]).ok().is_none_or(|c| parse_code(c).is_err()) {
            return Err(NoIdentity::NoCode);
        }
        let mut r = Record { turn: 0, secret: [0; KEY_LEN], code: *code, failures: 0, apps: [[0; KEY_LEN]; APPS], zeros: None, held: damaged };
        b.random(&mut r.secret).map_err(|_| NoIdentity::Broken)?;
        for _ in 0..2 {
            r.save(b).map_err(|_| NoIdentity::Broken)?;
        }
        b.erase_bench_code().map_err(|_| NoIdentity::Broken)?;
        Ok(r)
    }

    pub fn save<B: Board>(&mut self, b: &mut B) -> Result<(), Broken> {
        let mut key = Zeroizing::new([0; 32]);
        b.device_key(&mut key)?;
        let mut nonce = [0; 12];
        b.random(&mut nonce)?;
        let turn = self.turn.checked_add(1).ok_or(Broken)?;
        let mut image = Zeroizing::new([0; IMAGE_LEN]);
        self.write(turn, &mut image[12..IMAGE_LEN - 16]);
        if !seal_record(&key, &nonce, &mut image[..]) {
            return Err(Broken);
        }
        let slot = (turn % 2) as usize;
        b.write_image(slot, &image)?;
        // What was written is read back, so a worn page is an error now and not at the next start.
        let mut back = Zeroizing::new([0; IMAGE_LEN]);
        b.read_image(slot, &mut back)?;
        if back[..] != image[..] {
            return Err(Broken);
        }
        self.turn = turn;
        Ok(())
    }

    fn write(&self, turn: u32, plain: &mut [u8]) {
        let mut c = Cursor(plain);
        c.next(1)[0] = VERSION;
        c.next(4).copy_from_slice(&turn.to_be_bytes());
        c.next(KEY_LEN).copy_from_slice(&self.secret);
        c.next(8).copy_from_slice(&self.code);
        c.next(4).copy_from_slice(&self.failures.to_be_bytes());
        for app in &self.apps {
            c.next(KEY_LEN).copy_from_slice(app);
        }
        for z in self.zeros.unwrap_or([Ratio { real: 0, imaginary: 0 }; PLACES]) {
            c.next(4).copy_from_slice(&z.real.to_be_bytes());
            c.next(4).copy_from_slice(&z.imaginary.to_be_bytes());
        }
        c.next(1)[0] = self.held as u8;
    }

    fn read(plain: &mut [u8]) -> Option<Record> {
        let mut c = Cursor(plain);
        if c.next(1)[0] != VERSION {
            return None;
        }
        let mut r = Record { turn: c.u32(), secret: [0; KEY_LEN], code: [0; 8], failures: 0, apps: [[0; KEY_LEN]; APPS], zeros: None, held: true };
        r.secret.copy_from_slice(c.next(KEY_LEN));
        r.code.copy_from_slice(c.next(8));
        r.failures = c.u32();
        for app in &mut r.apps {
            app.copy_from_slice(c.next(KEY_LEN));
        }
        let zeros = [0; PLACES].map(|_: u32| Ratio { real: c.i32(), imaginary: c.i32() });
        r.zeros = zeros.iter().all(|z| z.real != 0).then_some(zeros);
        r.held = c.next(1)[0] != 0;
        Some(r)
    }

    /// Whether any app is paired.
    pub fn has_apps(&self) -> bool {
        self.apps.iter().any(|a| *a != [0; KEY_LEN])
    }

    pub fn knows(&self, app: &[u8; KEY_LEN]) -> bool {
        // An empty place holds zeros, which no app's key is.
        *app != [0; KEY_LEN] && self.apps.contains(app)
    }

    /// Remember an app, newest first. The oldest goes when all places are taken.
    pub fn add<B: Board>(&mut self, b: &mut B, entry: &TableEntry) -> Result<(), Broken> {
        let before = self.apps;
        let from = self.apps.iter().position(|a| *a == entry.x25519_pub).unwrap_or(APPS - 1);
        self.apps[..=from].rotate_right(1);
        self.apps[0] = entry.x25519_pub;
        self.save(b).inspect_err(|_| self.apps = before)
    }
}

/// The pairing's count of failures, kept before a reply leaves (`REQ-SIMFW-41` (e)).
pub struct Attempts<'a, B: Board>(pub &'a mut Record, pub &'a mut B);

impl<B: Board> AttemptStore for Attempts<'_, B> {
    fn failures(&self) -> Result<u32, StoreError> {
        Ok(self.0.failures)
    }

    fn set_failures(&mut self, failures: u32) -> Result<(), StoreError> {
        let before = core::mem::replace(&mut self.0.failures, failures);
        self.0.save(self.1).map_err(|_| {
            self.0.failures = before;
            StoreError
        })
    }
}
