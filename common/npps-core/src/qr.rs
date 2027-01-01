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
//! | `qrDecode` | `width`, `height`, `luma` (`width * height` brightness bytes, row by row, as hex; 0 black, 255 white) | `{found: false}`, or `{found: true, text}` for the first code in the picture |
//!
//! # Reading a code (`REQ-NPPS-44`)
//! A camera is the platform's, and it hands the core one still picture as brightness bytes. The reading is the `rqrr` crate's,
//! once, here, so no platform carries its own reader (`CLAUDE.md` §22). The core answers the text the code holds and never
//! acts on it: a scan fills the trusted-keys field and the person still compares the fingerprint before trusting the key, so a
//! code that was swapped for another key, or for text that is no key, is caught by the same checks as a typed one.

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

/// The most pixels of a picture the reader takes (`UC-257`). A host scales its camera frame down to fit.
pub const MAX_PIXELS: usize = 2_000_000;

/// The text of the first QR code in a picture of `width` by `height` brightness bytes, or `None` when there is none that reads.
pub fn decode(width: usize, height: usize, luma: &[u8]) -> R<Option<String>> {
    if width == 0 || height == 0 {
        return Err("the picture is empty".into());
    }
    let pixels = width.checked_mul(height).filter(|n| *n <= MAX_PIXELS).ok_or_else(|| "the picture is too large".to_string())?;
    if luma.len() != pixels {
        return Err("luma is not width * height bytes".into());
    }
    let mut img = rqrr::PreparedImage::prepare_from_greyscale(width, height, |x, y| luma[y * width + x]);
    Ok(img.detect_grids().iter().find_map(|g| g.decode().ok().map(|(_, text)| text)))
}

/// The operations of `migration_json` that are the QR code.
pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "qrEncode" => req["text"]
            .as_str()
            .ok_or_else(|| "text is required".to_string())
            .and_then(encode)
            .map(|rows| json!({ "size": rows.len(), "rows": rows })),
        "qrDecode" => decode_op(req),
        _ => return None,
    })
}

fn decode_op(req: &Value) -> R<Value> {
    let dim = |k: &str| req[k].as_u64().map(|n| n as usize).ok_or_else(|| format!("{k} is required"));
    let luma = crate::migration::unhex(req["luma"].as_str().ok_or("luma is required")?, "luma")?;
    Ok(match decode(dim("width")?, dim("height")?, &luma)? {
        Some(text) => json!({ "found": true, "text": text }),
        None => json!({ "found": false }),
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

    /// A picture of a code: each module `scale` pixels square, with a quiet zone, dark 0 and light 255.
    fn picture(text: &str, scale: usize) -> (usize, usize, Vec<u8>) {
        let rows = encode(text).unwrap();
        let w = (rows.len() + 8) * scale;
        let mut px = vec![255u8; w * w];
        for (y, r) in rows.iter().enumerate() {
            for (x, c) in r.bytes().enumerate() {
                if c == b'1' {
                    for dy in 0..scale {
                        for dx in 0..scale {
                            px[((y + 4) * scale + dy) * w + (x + 4) * scale + dx] = 0;
                        }
                    }
                }
            }
        }
        (w, w, px)
    }

    // @verifies REQ-NPPS-44#a
    #[test]
    fn a_picture_of_a_key_s_code_reads_back_as_the_key() {
        let key = "3c".repeat(32);
        let (w, h, px) = picture(&key, 4);
        assert_eq!(decode(w, h, &px).unwrap().as_deref(), Some(key.as_str()));
    }

    // @verifies REQ-NPPS-44#b
    #[test]
    fn a_blank_picture_has_no_code_and_a_wrong_sized_one_is_refused() {
        assert_eq!(decode(40, 40, &vec![255; 1600]).unwrap(), None);
        assert!(decode(0, 5, &[]).is_err());
        assert!(decode(10, 10, &[0; 99]).unwrap_err().contains("width * height"));
        assert!(decode(3000, 3000, &[]).unwrap_err().contains("too large"));
    }

    // @verifies REQ-NPPS-44#c
    #[test]
    fn the_operation_takes_hex_brightness_and_answers_the_text() {
        let (w, h, px) = picture("hello", 3);
        let luma: String = px.iter().map(|b| format!("{b:02x}")).collect();
        let a = op("qrDecode", &json!({"width": w, "height": h, "luma": luma})).unwrap().unwrap();
        assert_eq!((a["found"].clone(), a["text"].clone()), (json!(true), json!("hello")));
        let blank = "ff".repeat(100);
        let b = op("qrDecode", &json!({"width": 10, "height": 10, "luma": blank})).unwrap().unwrap();
        assert_eq!(b["found"], json!(false));
        assert!(op("qrDecode", &json!({"width": 10, "height": 10})).unwrap().is_err());
    }
}
