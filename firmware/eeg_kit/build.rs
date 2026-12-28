//! For the chip: its memory map and an empty interrupt list where cortex-m-rt's linker script finds them, and with the feature `st-radio` the
//! radio side (`radio/`) over ST's libraries. For the computer: the same `radio/radio.c`, for the tests, over a pretend library.
//!
//! **Nothing of ST's is in this repository and nothing here downloads it** (SLA0044, `include/np_kit_radio.h`). With `st-radio` the folder
//! of a copy of STM32CubeWBA is named in `NP_STM32CUBEWBA`, at the commits below and unchanged, or the build stops.

use std::path::{Path, PathBuf};
use std::process::Command;
use std::{env, fs};

/// An STM32WBA55CG: 1 MB of flash, of which the last three pages of 8 KB hold what the kit keeps (`src/wba55.rs`), and 128 KB of RAM.
const MEMORY: &str = "MEMORY\n{\n  FLASH : ORIGIN = 0x08000000, LENGTH = 1000K\n  RAM : ORIGIN = 0x20000000, LENGTH = 128K\n}\n";

/// github.com/STMicroelectronics/STM32CubeWBA and the two of its parts that are used: folder, commit.
const PACKAGE: [(&str, &str); 3] = [
    ("", "da8c6fe9667bdff57c2adb8bf7a76757846f3cbd"),
    ("Middlewares/ST/STM32_WPAN", "fbcadc7651628c0999afac2defc420eb270774a1"),
    ("Drivers/CMSIS/Device/ST/STM32WBAxx", "dd23cde71fa3c6a104908922d5efe6bee770cc10"),
];

const OURS: [&str; 5] = ["include/np_kit_radio.h", "radio/port.c", "radio/port.h", "radio/radio.c", "radio/standin"];

fn main() {
    println!("cargo:rerun-if-changed=build.rs");
    for file in OURS {
        println!("cargo:rerun-if-changed={file}");
    }
    let out = PathBuf::from(env::var_os("OUT_DIR").expect("cargo sets it"));
    if env::var("CARGO_CFG_TARGET_OS").as_deref() != Ok("none") {
        return for_the_tests(&out);
    }
    fs::write(out.join("memory.x"), MEMORY).expect("the build folder is writable");
    fs::write(out.join("device.x"), "").expect("the build folder is writable");
    println!("cargo:rustc-link-search={}", out.display());
    println!("cargo:rustc-link-arg-bins=-Tlink.x");
    if env::var_os("CARGO_FEATURE_ST_RADIO").is_some() {
        with_the_radio(&out);
    }
}

/// What a command says, or a stop.
fn run(command: &mut Command) -> String {
    let got = command.output().unwrap_or_else(|e| panic!("{command:?} does not start: {e}"));
    assert!(got.status.success(), "{command:?} failed:\n{}", String::from_utf8_lossy(&got.stderr));
    String::from_utf8_lossy(&got.stdout).trim().to_owned()
}

/// `radio.c` in an archive, so a test program that has no pretend library leaves it out.
fn for_the_tests(out: &Path) {
    let (object, archive) = (out.join("radio.o"), out.join("libnp_kit_radio.a"));
    run(Command::new("cc")
        .args(["-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-funsigned-char", "-Iinclude", "-Iradio", "-Iradio/standin", "-c"])
        .arg("radio/radio.c")
        .arg("-o")
        .arg(&object));
    let _ = fs::remove_file(&archive);
    run(Command::new("ar").arg("crs").arg(&archive).arg(&object));
    println!("cargo:rustc-link-arg-tests={}", archive.display());
}

fn with_the_radio(out: &Path) {
    println!("cargo:rerun-if-env-changed=NP_STM32CUBEWBA");
    let Some(st) = env::var_os("NP_STM32CUBEWBA").map(PathBuf::from) else {
        panic!(
            "st-radio needs ST's package, which is not in this repository. Set NP_STM32CUBEWBA to the folder of a clone of \
             github.com/STMicroelectronics/STM32CubeWBA at {}, with its submodules {} and {}. Its licence, SLA0044, has to be accepted first \
             (OI-FWHUB-74).",
            PACKAGE[0].1, PACKAGE[1].0, PACKAGE[2].0
        );
    };
    for (part, commit) in PACKAGE {
        let folder = st.join(part);
        let git = |args: &[&str]| run(Command::new("git").arg("-C").arg(&folder).args(args));
        // A submodule that was never fetched answers with the commit of the package around it.
        assert_eq!(git(&["rev-parse", "HEAD"]), commit, "NP_STM32CUBEWBA: {} is not at the commit this program was written for", folder.display());
        let changed = git(&["status", "--porcelain", "--untracked-files=no", "--ignore-submodules=all"]);
        assert!(changed.is_empty(), "NP_STM32CUBEWBA: {} has been changed:\n{changed}", folder.display());
    }
    let wpan = st.join(PACKAGE[1].0);
    let link_layer = wpan.join("link_layer");
    let host = wpan.join("ble/stack");
    let folders = [
        PathBuf::from("include"),
        PathBuf::from("radio"),
        st.join("Drivers/CMSIS/Core/Include"),
        st.join(PACKAGE[2].0).join("Include"),
        wpan.clone(),
        host.join("include"),
        host.join("include/auto"),
        link_layer.join("ll_cmd_lib/config/ble_peripheral_only"),
        link_layer.join("ll_cmd_lib/inc"),
        link_layer.join("ll_cmd_lib/inc/_40nm_reg_files"),
        link_layer.join("ll_sys/inc"),
    ];
    // ST's own thin sources, compiled where they are. The power table is the one it gives for this board.
    let theirs = [
        host.join("include/auto/ble_wrap.c"),
        link_layer.join("ll_sys/src/ll_sys_cs.c"),
        link_layer.join("ll_sys/src/ll_sys_dp_slp.c"),
        link_layer.join("ll_sys/src/ll_sys_intf.c"),
        link_layer.join("ll_sys/src/ll_sys_startup.c"),
        st.join("Projects/NUCLEO-WBA55CG/Applications/BLE/BLE_p2pServer/STM32_WPAN/Target/power_table.c"),
    ];
    // The last makes no code: it holds the tests' declarations against the package's.
    let ours = ["radio/radio.c", "radio/port.c", "radio/standin/agrees.c"].map(PathBuf::from);
    for source in ours.iter().chain(&theirs) {
        let object = out.join(source.with_extension("o").file_name().expect("a file"));
        let mut c = Command::new("arm-none-eabi-gcc");
        c.args(["-mcpu=cortex-m33", "-mthumb", "-mfpu=fpv5-sp-d16", "-mfloat-abi=hard", "-Os", "-std=gnu11", "-g"]);
        // The library's own needs: its manual, 2.5.
        c.args(["-funsigned-char", "-fshort-enums", "-ffunction-sections", "-fdata-sections"]);
        c.args(["-DSTM32WBA55xx", "-DSTM32WBA5xxx", "-DBLE_LL", "-DBLE_STACK_PERIPHERAL_ONLY=1", "-DBLE_FEATURE_BONDING_UNUSED=1"]);
        // ST's headers use words of these two without naming them.
        c.args(["-include", "cmsis_compiler.h", "-include", "stm32_wpan_common.h"]);
        c.args(if ours.contains(source) { &["-Wall", "-Wextra", "-Werror"][..] } else { &["-w"][..] });
        for folder in &folders {
            // ST's headers are not ours to warn about.
            c.arg(if folder.is_absolute() { "-isystem" } else { "-I" }).arg(folder);
        }
        run(c.arg("-c").arg(source).arg("-o").arg(&object));
        println!("cargo:rustc-link-arg-bins={}", object.display());
    }
    for library in [host.join("lib/stm32wba_ble_stack_full.a"), link_layer.join("ll_cmd_lib/lib/LinkLayer_BLE_Peripheral_Only_V3_0.a")] {
        println!("cargo:rustc-link-arg-bins={}", library.display());
    }
}
