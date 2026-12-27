//! The secure channel between an app and the hub, written once for both ends (`OI-SIMFW-71`; `CLAUDE.md` §22, §23).
//!
//! **PROTOTYPE GRADE. Not independently reviewed, and nothing here may ship before it is** (`OI-SIMFW-84`; the principal's
//! ruling of 2026-11-13, design question 4). Of the crates it uses only `aes-gcm` has a stated audit.
//!
//! | module | what it is | heap |
//! |--------|------------|------|
//! | [`hub_pairing`] | an app proves the code printed with the hub, and the two exchange long-term keys (`REQ-SIMFW-40` to `-42`) | `alloc` (`spake2` needs it) |
//! | [`hub_session`] | a fresh session between two paired ends, and its sealed, numbered messages (`REQ-SIMFW-43`, `-44`) | none |
//! | [`eeg_message`] | what one live EEG message holds, before it is sealed (`REQ-SIMFW-45`) | none |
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

pub mod eeg_message;
pub mod hub_pairing;
pub mod hub_session;
