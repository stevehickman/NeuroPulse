//! Each NPPS visual mode is sent as the hub mode that runs it (`NP-NPPS-REF-001` `REQ-NPPS-35`; the user, 2026-12-02). The hub's
//! visual modes are `np_hub_types.h`'s: 0 photic, 1 EMDR, 2 retinal PBM, 3 combined photic + EMDR. Invisible Retinal Light
//! Therapy (`irlt`) is retinal PBM with the IRLT flag set; it was sent as mode 3, so an IRLT session would have run as combined
//! flashing and EMDR. The hub refuses the flag while IRLT is compiled out (`NP-FW-HUB-001` `REQ-FWHUB-22`).

use neurone_npps_core::api::compile_json;
use serde_json::{json, Value};

const UUID: &str = "00112233445566778899aabbccddeeff";
const HEADER: usize = 68 + 39 + 16; // through the hardware version, the 39-byte rules stamp, then the 16-byte upload challenge (v4)
const CMD_HDR: usize = 14;
const MODE: usize = 0; // np_mod_visual_params_t.mode
const IRLT: usize = 7; // np_mod_visual_params_t.irlt_enable

/// The goggles' parameter block for a visual block with `mode` and `enableIrlt`.
fn visual(mode: &str, enable_irlt: bool) -> Vec<u8> {
    let req = json!({
        "def": { "timingMode": { "type": "duration", "seconds": 600 },
                 "modalities": [{ "type": "visual_stimulation",
                                  "params": { "frequencyHz": 0, "mode": mode, "emdrCadenceHz": 1, "enableIrlt": enable_irlt },
                                  "interval": { "intervalOnSeconds": 0 } }] },
        "clinicianSockets": [1], "nowUnix": 1, "sessionUuidHex": UUID,
    });
    let blob = compile_json(&req.to_string()).unwrap_or_else(|e| panic!("{mode} must compile: {e}"));
    let len = u16::from_le_bytes([blob[HEADER + 10], blob[HEADER + 11]]) as usize;
    let target = blob[HEADER + 13] as usize;
    blob[HEADER + CMD_HDR + target..HEADER + CMD_HDR + target + len].to_vec()
}

// @verifies REQ-NPPS-35#a
#[test]
fn each_visual_mode_is_sent_as_the_hub_mode_that_runs_it() {
    for (mode, hub) in [("binocular", 0u8), ("emdr", 1), ("retinal_pbm", 2), ("irlt", 2)] {
        assert_eq!(visual(mode, false)[MODE], hub, "{mode} is hub mode {hub}");
    }
}

// @verifies REQ-NPPS-35#b
#[test]
fn irlt_is_retinal_pbm_with_the_irlt_flag_whether_or_not_the_block_also_sets_enable_irlt() {
    for enable in [false, true] {
        let p = visual("irlt", enable);
        assert_eq!((p[MODE], p[IRLT]), (2, 1), "irlt with enable_irlt {enable}: mode 2, flag set");
    }
    assert_eq!(visual("retinal_pbm", false)[IRLT], 0, "retinal PBM alone does not ask for IRLT");
    assert_eq!(visual("binocular", true)[IRLT], 1, "enable_irlt on another mode still asks for IRLT, which the hub refuses");
}

// @verifies REQ-NPPS-35#c
#[test]
fn no_npps_mode_is_sent_as_the_combined_mode() {
    for mode in ["binocular", "emdr", "retinal_pbm", "irlt"] {
        for enable in [false, true] {
            assert_ne!(visual(mode, enable)[MODE], 3, "{mode}: mode 3 (combined photic + EMDR) is named by no NPPS mode");
        }
    }
}
