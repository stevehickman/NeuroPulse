//! NeurOne NPPS core (OI-NPPS-CORE-01).
//!
//! One lexer, parser and field table for every runtime. The reference behaviour is
//! `common/lib/nppsParser.ts`; `tests/differential.rs` diffs this crate's output against
//! what that parser produces for the whole shipped library and the shared fixtures.
//!
//! Covers every block of an `.npps` file (`protocol`, `composite`, `limits`, `zone`, `condition`,
//! `wavelength_rules`) and the descriptor compiler.

#[cfg(test)]
extern crate self as neurone_npps_core;
pub mod active_user_tag;
pub mod analytics;
pub mod archive;
pub mod api;
pub mod at_rest;
pub mod bundle_key;
pub mod compiler;
pub mod composite;
/// Constants shared with every runtime, taken at build time from common/npps/constants.json (see build.rs).
pub mod constants {
    include!(concat!(env!("OUT_DIR"), "/constants.rs"));
}
pub mod current_device;
pub mod eeg;
mod eeg_kit;
mod eeg_recording;
pub mod error;
pub mod identity;
pub mod held;
/// The app-to-hub secure channel, in its own `no_std` crate so that a small processor links the same code (`OI-SIMFW-71`).
pub use neurone_npps_channel::{eeg_contact, eeg_message, eeg_signal, eyes_closed, hub_pairing, hub_session, kit_message};
pub mod js;
pub mod lexer;
pub mod library;
pub mod link;
pub mod mailbox;
pub mod migration;
pub mod migration_flow;
pub mod migration_text;
pub mod object_route;
pub mod ohttp;
pub mod ohttp_key_list;
pub mod parser;
pub mod predictions;
pub mod primitives;
pub mod profile_credential;
pub mod pulse_shape;
pub mod reset_blob;
pub mod resolve;
pub mod qr;
pub mod rpmb_provision;
pub mod salt_card;
pub mod secret_io;
pub mod sigv4;
pub mod serialize;
pub mod shape_library;
pub mod shape_trust;
pub mod table;
pub mod tes_sites;
pub mod tier_record;
pub mod validate;
pub mod warranty_registry;
pub mod wavelength;
pub mod wipe_alloc;
pub mod wavelength_version;
pub mod zones;

pub use error::ParseError;
pub use compiler::{compile_protocol, CompileOptions, Compiled};
pub use parser::{parse_file, parse_npps, Entry, ParsedFile};
