//! The secure channel between an app and the hub, written once for both ends (`OI-SIMFW-71`; `CLAUDE.md` §22, §23).
//!
//! **PROTOTYPE GRADE. Not independently reviewed, and nothing here may ship before it is** (`OI-SIMFW-84`; the principal's
//! ruling of 2026-11-13, design question 4). Of the crates it uses only `aes-gcm` has a stated audit.
//!
//! | module | what it is | heap |
//! |--------|------------|------|
//! | [`hub_pairing`] | an app proves the code printed with the hub, and the two exchange long-term keys (`REQ-SIMFW-40` to `-42`) | `alloc` (`spake2` needs it) |
//! | [`hub_session`] | a fresh session between two paired ends, and its sealed, numbered messages (`REQ-SIMFW-43`, `-44`) | none |
//! | [`eeg_message`] | what one live EEG message holds, and what the session's readings mean, before they are sealed (`REQ-SIMFW-45`, `-46`) | none |
//! | [`eeg_signal`] | from readings to a trace on a screen: gaps, display filters, channel checks (`REQ-SIMFW-47` to `-49`) | none |
//! | [`eeg_contact`] | good, poor or off, from the amplifier's own small current (`REQ-SIMFW-50`) | none |
//! | [`kit_message`] | what the EEG kit says beside the EEG: contact figures, state, why it stopped (`REQ-FWEEG-06`, `-08`) | none |
//! | [`kit_record`] | the seal round what the kit keeps in its own memory (`REQ-FWEEG-07`) | none |
//! | [`eyes_closed`] | the bench check that the kit reads a brain signal at all (`REQ-SIMFW-51`) | none |
//!
//! **Why the signal code is here and not in a crate of its own.** The kit and the apps are its only users and they link this crate
//! already; it reads `eeg_message`'s types and adds no dependency; and the linker leaves out what a program does not call.
//! **The outside review covers the two `hub_` modules and `kit_record`**, which use nothing of the `eeg`, `eyes_closed` and `kit_message` ones, so a changed
//! filter does not reopen it.
//!
//! `no_std`, so that a small processor can link it: `neurone-npps-core`, through which the apps reach it, needs `std`
//! (design §8 of `docs/human-input/oi-simfw-71-secure-channel-design.md`). It has no random source, real or test: every
//! random byte comes from the caller, and no feature, flag or symbol of the crate replaces it. It has no way to send
//! anything unsealed.
//!
//! **Not here:** the radio, the C interface a kit's firmware would call, the apps' bindings, key storage, and the pairing
//! window. Nothing on any wire runs this yet.

#![cfg_attr(not(test), no_std)]
#![cfg_attr(not(test), forbid(unsafe_code))]

extern crate alloc;

pub mod eeg_contact;
mod eeg_math;
pub mod eeg_message;
pub mod eeg_signal;
pub mod eyes_closed;
pub mod hub_pairing;
pub mod hub_session;
pub mod kit_message;
pub mod kit_record;
