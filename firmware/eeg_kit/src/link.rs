//! Pairing, the session and its seal, over the shared channel code the apps run (`common/npps-channel`; `REQ-FWEEG-07`,
//! `REQ-FWHUB-81`, `REQ-SIMFW-40` to `-46`).
//!
//! **This is the only code that can make something for the radio:** [`Outgoing`] has no public constructor, and the ones here are the
//! channel's own pairing and session-start messages and what [`Session::seal`] and [`Session::end`] made. There is no other way out of the kit, in any build.

use neurone_npps_channel::hub_pairing::{self, HubAwaitingKeys, STATUS_PAIRED};
use neurone_npps_channel::hub_session::{self, Content, HubStarting, Session, What, MAX_SEALED_LEN, SEAL_OVERHEAD};
use neurone_npps_channel::kit_message::{Ask, KitMessage};
use rand_core::{CryptoRng, RngCore};
use zeroize::Zeroizing;

use crate::board::Board;
use crate::store::{Attempts, Record};

/// Bytes the radio may send.
pub struct Outgoing<'a>(&'a [u8]);

impl Outgoing<'_> {
    pub fn bytes(&self) -> &[u8] {
        self.0
    }
}

/// `UC-493`. How long the button opens the pairing window.
pub const WINDOW: u64 = 60_000_000;

/// The random bytes of one step, drawn from the chip before it, so a failed source is seen before anything rests on it.
struct Drawn {
    bytes: Zeroizing<[u8; 128]>,
    at: usize,
}

impl Drawn {
    fn new<B: Board>(b: &mut B) -> Option<Drawn> {
        let mut bytes = Zeroizing::new([0; 128]);
        b.random(&mut bytes[..]).ok()?;
        Some(Drawn { bytes, at: 0 })
    }
}

impl RngCore for Drawn {
    fn next_u32(&mut self) -> u32 {
        let mut b = [0; 4];
        self.fill_bytes(&mut b);
        u32::from_le_bytes(b)
    }
    fn next_u64(&mut self) -> u64 {
        let mut b = [0; 8];
        self.fill_bytes(&mut b);
        u64::from_le_bytes(b)
    }
    /// A step that asked for more than was drawn stops the program: it never repeats a byte and never invents one.
    fn fill_bytes(&mut self, out: &mut [u8]) {
        let to = self.at + out.len();
        out.copy_from_slice(&self.bytes[self.at..to]);
        self.bytes[self.at..to].fill(0);
        self.at = to;
    }
    fn try_fill_bytes(&mut self, out: &mut [u8]) -> Result<(), rand_core::Error> {
        self.fill_bytes(out);
        Ok(())
    }
}
impl CryptoRng for Drawn {}

/// What a message led to.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Did {
    Nothing,
    Paired,
    /// A new session. The one before it, if any, is gone.
    Began,
    Ended,
    Asked(Ask),
}

#[derive(Default)]
pub struct Link {
    window_until: Option<u64>,
    awaiting: Option<HubAwaitingKeys>,
    starting: Option<HubStarting>,
    session: Option<Session>,
}

impl Link {
    pub fn open_window(&mut self, now: u64) {
        self.window_until = Some(now + WINDOW);
    }

    pub fn window_is_open(&self, now: u64) -> bool {
        self.window_until.is_some_and(|until| now < until)
    }

    pub fn in_session(&self) -> bool {
        self.session.is_some()
    }

    /// The link dropped: every key of it goes. The pairing window stays, for a phone often drops once while it pairs.
    pub fn wipe(&mut self) {
        (self.awaiting, self.starting, self.session) = (None, None, None);
    }

    /// A message from the radio. One that is wrong in any way is answered by nothing.
    pub fn message<B: Board>(&mut self, b: &mut B, record: &mut Record, message: &[u8]) -> Did {
        match message.first() {
            Some(&hub_pairing::KIND_START) => self.pairing_starts(b, record, message),
            Some(&hub_pairing::KIND_KEYS) => self.pairing_ends(b, record, message),
            Some(&hub_session::KIND_START) => self.session_starts(b, record, message),
            Some(&hub_session::KIND_CONFIRM) => match self.starting.take().map(|s| s.confirmed(message)) {
                Some(Ok(session)) => {
                    self.session = Some(session);
                    self.window_until = None;
                    Did::Began
                }
                _ => Did::Nothing,
            },
            _ => self.opened(message),
        }
    }

    fn pairing_starts<B: Board>(&mut self, b: &mut B, record: &mut Record, message: &[u8]) -> Did {
        self.awaiting = None;
        let open = self.window_is_open(b.micros());
        let Some(mut drawn) = Drawn::new(b) else { return Did::Nothing };
        let (secret, code) = (Zeroizing::new(record.secret), Zeroizing::new(record.code));
        let Ok(code) = core::str::from_utf8(&code[..]) else { return Did::Nothing };
        let replied = hub_pairing::hub_reply(code, &mut Attempts(record, b), open, message, &secret, &mut drawn);
        if let Ok((awaiting, reply)) = replied {
            if b.radio_send(Outgoing(&reply)) {
                self.awaiting = Some(awaiting);
            }
        }
        Did::Nothing
    }

    fn pairing_ends<B: Board>(&mut self, b: &mut B, record: &mut Record, message: &[u8]) -> Did {
        let open = self.window_is_open(b.micros());
        let Some(awaiting) = self.awaiting.take() else { return Did::Nothing };
        let Ok((entry, answer)) = hub_pairing::hub_take_keys(awaiting, &mut Attempts(record, b), open, message) else {
            return Did::Nothing;
        };
        // Kept before the app hears that it is. A kit that could not keep it says nothing, and the app tries again.
        if record.add(b, &entry).is_err() {
            return Did::Nothing;
        }
        self.window_until = None;
        b.radio_send(Outgoing(&hub_pairing::hub_result(answer, STATUS_PAIRED)));
        Did::Paired
    }

    fn session_starts<B: Board>(&mut self, b: &mut B, record: &Record, message: &[u8]) -> Did {
        self.starting = None;
        let Some(mut drawn) = Drawn::new(b) else { return Did::Nothing };
        if let Ok((starting, answer)) = hub_session::hub_answer(message, &record.secret, |app| record.knows(app), &mut drawn) {
            if b.radio_send(Outgoing(&answer)) {
                self.starting = Some(starting);
            }
        }
        Did::Nothing
    }

    fn opened(&mut self, message: &[u8]) -> Did {
        let Some(session) = &mut self.session else { return Did::Nothing };
        let mut plain = Zeroizing::new([0; MAX_SEALED_LEN]);
        match session.open(message, &mut plain[..]).map(|o| o.what) {
            Ok(What::End) => {
                self.session = None;
                Did::Ended
            }
            Ok(What::Message(Content::Command, len)) => match KitMessage::read(&plain[..len]) {
                Ok(KitMessage::Ask(ask)) => Did::Asked(ask),
                _ => Did::Nothing,
            },
            _ => Did::Nothing,
        }
    }

    /// Seal one message and give it to the radio. Nothing is sealed, and no number spent, unless the radio has room for it.
    pub fn send<B: Board>(&mut self, b: &mut B, content: Content, plain: &[u8]) -> bool {
        let Some(session) = &mut self.session else { return false };
        if b.radio_room() < plain.len() + SEAL_OVERHEAD {
            return false;
        }
        let mut sealed = [0; MAX_SEALED_LEN];
        match session.seal(content, plain, &mut sealed) {
            Ok(len) => b.radio_send(Outgoing(&sealed[..len])),
            Err(_) => false,
        }
    }

    /// Say goodbye, sealed, and wipe the session's keys.
    pub fn end<B: Board>(&mut self, b: &mut B) {
        if let Some(Ok(end)) = self.session.take().map(|mut s| s.end()) {
            b.radio_send(Outgoing(&end));
        }
    }
}
