//! The program in the demonstrator's EEG kit: a NUCLEO-WBA55CG with a board that holds an ADS1299 (U1) and an ADS1299-4 (U2)
//! (`hardware/design/demonstrator/software/software-plan.md`, work packages 4 and 8; NP-FW-HUB-001 §8.2a).
//!
//! > **THIS PROGRAM HAS NEVER RUN ON A CHIP.** Everything below is tested on a computer, against pretend converters.
//! >
//! > **NOBODY WEARS THE KIT BEFORE THE HUMAN SAFETY REVIEW** (`hardware/design/demonstrator/safety.md` §7).
//! >
//! > **RESISTORS, NOT THIS PROGRAM, PROTECT THE WEARER** (`safety.md` §4). No current limit rests on anything here: a crash, a
//! > wrong register or a changed program must leave the wearer as safe as before. What the program checks finds faults early and
//! > keeps the picture honest. It protects nobody.
//! >
//! > The cryptography is **prototype grade**: not reviewed by anyone outside (`OI-SIMFW-84`).
//!
//! It gives no light to the head and no stimulation. The converters' test current (6 nA) is used for the contact check alone.
//!
//! | module | what it is |
//! |--------|------------|
//! | [`board`] | the thin layer under everything else: pins, one serial bus, clocks, storage, the radio. A trait |
//! | [`ads1299`] | the two converters: start-up, settings, samples and their numbers, faults |
//! | [`contact`] | the contact check, one electrode at a time |
//! | [`queue`] | the samples waiting for the radio |
//! | [`link`] | pairing, the session and its seal. **The only code that can make something for the radio to send** |
//! | [`store`] | what the kit keeps: its key, its code, the paired apps, the net's zeros, and a possible resistor short |
//! | [`kit`] | the whole, one pass at a time |
//! | `wba55` | the board layer on the real chip. Compiled, never run |
//!
//! **Nothing leaves the kit unsealed**, and there is no debug mode: no log, no print, no serial port, no test build that sends in
//! the clear (`CLAUDE.md` §23). The wearer's signal is UHDR (User Health Data Record): it is held in RAM until it is
//! sent, is wiped when a session ends, and is never written to flash.

#![no_std]
#![cfg_attr(not(target_os = "none"), forbid(unsafe_code))]

pub mod ads1299;
pub mod board;
pub mod contact;
pub mod kit;
pub mod link;
pub mod queue;
pub mod store;
#[cfg(target_os = "none")]
pub mod wba55;
