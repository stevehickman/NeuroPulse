//! Puts the chip's memory map and an empty interrupt list where cortex-m-rt's linker script finds them. The computer build needs neither.

use std::{env, fs, path::PathBuf};

/// An STM32WBA55CG: 1 MB of flash, of which the last three pages of 8 KB hold what the kit keeps (`src/wba55.rs`), and 128 KB of RAM.
const MEMORY: &str = "MEMORY\n{\n  FLASH : ORIGIN = 0x08000000, LENGTH = 1000K\n  RAM : ORIGIN = 0x20000000, LENGTH = 128K\n}\n";

fn main() {
    println!("cargo:rerun-if-changed=build.rs");
    if env::var("CARGO_CFG_TARGET_OS").as_deref() != Ok("none") {
        return;
    }
    let out = PathBuf::from(env::var_os("OUT_DIR").expect("cargo sets it"));
    fs::write(out.join("memory.x"), MEMORY).expect("the build folder is writable");
    fs::write(out.join("device.x"), "").expect("the build folder is writable");
    println!("cargo:rustc-link-search={}", out.display());
    println!("cargo:rustc-link-arg-bins=-Tlink.x");
}
