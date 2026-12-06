//! A QR code for a short text, drawn the same on every platform (`OI-AUDIOHW-19` (p), `REQ-NPPS-42`).
//!
//! The creator's public key is shown to a colleague as a QR code so that the colleague adds it to their trusted keys without
//! typing 64 digits. The code is made once, here, and every screen draws the modules it is given, so two platforms cannot show
//! two codes for one key (`CLAUDE.md` §20). The encoder is the `qrcodegen` crate; this module only chooses the settings and
//! refuses what does not fit.
//!
//! The code carries the text it is given and nothing else: for a key, its 64 hexadecimal digits, which is what the trusted-keys
//! field accepts. It has no name, no seed and no URL, so a scan cannot start anything.
//!
//! | `op` | request | answer |
//! |------|---------|--------|
//! | `qrEncode` | `text` | `{size, rows}`: `rows` is `size` strings of `size` characters, `1` for a dark module, `0` for a light one, without the quiet zone (the screen adds four light modules on each side) |

use qrcodegen::{QrCode, QrCodeEcc};
use serde_json::{json, Value};

type R<T> = Result<T, String>;

/// Error correction level. Medium repairs about 15 % of the modules, which survives a smudged screen; a higher level makes the
/// code larger for no stated need, and the key it carries is also shown as a fingerprint to compare by eye.
const ECC: QrCodeEcc = QrCodeEcc::Medium;

/// The modules of the code for `text`, row by row, or why it cannot be made.
pub fn encode(text: &str) -> R<Vec<String>> {
    if text.is_empty() {
        return Err("text is empty".into());
    }
    let code = QrCode::encode_text(text, ECC).map_err(|_| "text is too long for a QR code".to_string())?;
    let size = code.size();
    Ok((0..size).map(|y| (0..size).map(|x| if code.get_module(x, y) { '1' } else { '0' }).collect()).collect())
}

/// The operations of `migration_json` that are the QR code.
pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "qrEncode" => req["text"]
            .as_str()
            .ok_or_else(|| "text is required".to_string())
            .and_then(encode)
            .map(|rows| json!({ "size": rows.len(), "rows": rows })),
        _ => return None,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    // @verifies REQ-NPPS-42#a
    #[test]
    fn a_key_makes_a_square_code_of_a_version_s_size() {
        let key = "ab".repeat(32);
        let rows = encode(&key).unwrap();
        // 64 bytes at Medium needs version 5 (37 modules) or 4 (33); every version is 21 + 4 * (v - 1) modules.
        assert!(rows.len() >= 21 && (rows.len() - 21) % 4 == 0, "{}", rows.len());
        assert!(rows.iter().all(|r| r.len() == rows.len() && r.chars().all(|c| c == '0' || c == '1')));
    }

    // @verifies REQ-NPPS-42#a
    #[test]
    fn the_three_finder_patterns_are_where_every_reader_looks() {
        let rows = encode(&"0f".repeat(32)).unwrap();
        let n = rows.len();
        let dark = |x: usize, y: usize| rows[y].as_bytes()[x] == b'1';
        // Each finder pattern is a 7 by 7 ring with a 3 by 3 centre, in three corners and not the fourth.
        for (ox, oy) in [(0, 0), (n - 7, 0), (0, n - 7)] {
            for i in 0..7 {
                assert!(dark(ox + i, oy) && dark(ox + i, oy + 6) && dark(ox, oy + i) && dark(ox + 6, oy + i));
            }
            assert!(dark(ox + 3, oy + 3) && !dark(ox + 1, oy + 1));
        }
    }

    // @verifies REQ-NPPS-42#a
    #[test]
    fn the_same_text_gives_the_same_code() {
        assert_eq!(encode("same").unwrap(), encode("same").unwrap());
        assert_ne!(encode("same").unwrap(), encode("other").unwrap());
    }

    // @verifies REQ-NPPS-42#b
    #[test]
    fn an_empty_text_and_one_too_long_for_a_code_are_refused() {
        assert!(encode("").is_err());
        assert!(encode(&"x".repeat(4000)).unwrap_err().contains("too long"));
        assert!(op("qrEncode", &json!({})).unwrap().is_err());
    }

    // @verifies REQ-NPPS-42#c
    #[test]
    fn the_operation_answers_size_and_rows() {
        let a = op("qrEncode", &json!({ "text": "hello" })).unwrap().unwrap();
        assert_eq!(a["size"].as_u64().unwrap() as usize, a["rows"].as_array().unwrap().len());
        assert!(op("shapeSign", &json!({})).is_none());
    }
}
