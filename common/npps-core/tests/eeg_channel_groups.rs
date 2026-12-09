//! The 8-channel headset's electrode groups read the electrodes their names say (NP-NPPS-REF-001 REQ-NPPS-50; the
//! principal, 2026-12-09).
//!
//! Until 2026-12-09 three definitions disagreed and none had a source: the compiler read Fp1 Fp2 for `front` and
//! F3 F4 C3 C4 for `central`, the reference said C3 C4 for `central`, and the first app model said Fp1 Fp2 F3 F4 and
//! C3 C4 P3 P4. The groups now follow the 10-20 system's region letters (Fp frontopolar, F frontal, C central, P parietal).

use neurone_npps_core::api::compile_json;
use serde_json::json;

const UUID: &str = "00112233445566778899aabbccddeeff";
const HEADER: usize = 68 + 39 + 16; // through the hardware version, the 39-byte rules stamp, then the 16-byte upload challenge (v4)
const CMD_HDR: usize = 14;
/// np_mod_eeg_params_t.channel_mask: bit n is channel n, in this order (np_hub_types.h).
const LABELS: [&str; 8] = ["Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4"];

fn channel_mask(channels: &str) -> Result<u8, String> {
    let req = json!({
        "def": { "timingMode": { "type": "duration", "seconds": 600 },
                 "modalities": [{ "type": "eeg_neurofeedback",
                                  "params": { "band": "alpha", "channels": channels, "closedLoopEnabled": true },
                                  "interval": { "intervalOnSeconds": 0 } }] },
        "nowUnix": 1, "sessionUuidHex": UUID,
    });
    let blob = compile_json(&req.to_string())?;
    let target = blob[HEADER + 13] as usize;
    Ok(blob[HEADER + CMD_HDR + target])
}

/// The electrodes a channel mask reads, by name.
fn electrodes(mask: u8) -> Vec<&'static str> {
    LABELS.iter().enumerate().filter(|(i, _)| mask & (1 << i) != 0).map(|(_, l)| *l).collect()
}

fn group(channels: &str) -> Vec<&'static str> {
    electrodes(channel_mask(channels).unwrap_or_else(|e| panic!("{channels}: {e}")))
}

// @verifies REQ-NPPS-50#a
#[test]
fn front_reads_the_frontopolar_and_frontal_electrodes() {
    assert_eq!(group("front"), ["Fp1", "Fp2", "F3", "F4"], "was Fp1 Fp2 only");
}

// @verifies REQ-NPPS-50#b
#[test]
fn central_reads_the_central_electrodes_and_no_frontal_one() {
    assert_eq!(group("central"), ["C3", "C4"], "was F3 F4 C3 C4");
}

// @verifies REQ-NPPS-50#c
#[test]
fn no_electrode_is_in_both_groups_and_all_reads_every_one() {
    let front = channel_mask("front").unwrap();
    let central = channel_mask("central").unwrap();
    assert_eq!(front & central, 0, "a group name says one region");
    assert_eq!(group("all"), LABELS);
    // P3 and P4 belong to neither group: a protocol reads them with `custom`, naming them.
    assert_eq!(electrodes(!(front | central)), ["P3", "P4"]);
}
