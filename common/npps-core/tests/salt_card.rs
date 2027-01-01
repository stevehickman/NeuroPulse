//! The patient salt card's golden vectors and its operations end to end (`REQ-EMMC2-13`, `REQ-EMMC2-14`;
//! `NP-FW-EMMC-002` §C.8.10).
//!
//! `common/testdata/salt-card-golden.json` is made here and read by the apps' own tests (`NPSaltCardTest`), so every
//! platform's binding is checked against the same card. This test rebuilds the file and fails if it differs;
//! `NPPS_REGEN_SALT_CARD_GOLDEN=1 cargo test --test salt_card` writes it again. Every value in it is a TEST value.

use neurone_npps_core::api::migration_secret_json;
use neurone_npps_core::salt_card::{SaltCard, HEADER_LEN};
use serde_json::{json, Value};
use std::path::PathBuf;

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

fn card_key() -> Vec<u8> {
    (0..16u8).map(|i| 0x40 + i).collect()
}
fn serial(n: u8) -> [u8; 32] {
    core::array::from_fn(|i| 0x30 + n * 0x20 + i as u8)
}
fn profile_id(n: u8) -> [u8; 16] {
    core::array::from_fn(|i| 0xD0 + n * 0x10 + i as u8)
}
fn salt(n: u8) -> Vec<u8> {
    (0..32u8).map(|i| 0x60 + n * 0x40 + i).collect()
}

fn card() -> SaltCard {
    let mut c = SaltCard::new(&card_key()).unwrap();
    c.record_created(&serial(0), &profile_id(0), &salt(0)).unwrap();
    c.record_created(&serial(1), &profile_id(1), &salt(1)).unwrap();
    c.stage_change(&serial(1), &profile_id(1), &salt(2)).unwrap();
    c
}

fn golden() -> Value {
    let c = card();
    json!({
        "_comment": "Patient salt card vectors (NP-FW-EMMC-002 C.8.10; REQ-EMMC2-13, REQ-EMMC2-14). Made by common/npps-core/tests/salt_card.rs (NPPS_REGEN_SALT_CARD_GOLDEN=1); read by NPSaltCardTest. TEST values only. Helmet 1 has a staged change: its candidates are the staged salt, then the current one. `absent` is a helmet the card has no entry for.",
        "cardKey": hex(&card_key()),
        "card": hex(&c.to_bytes()),
        "qrText": c.to_qr_text().as_str(),
        "helmets": [
            { "serial": hex(&serial(0)), "profileId": hex(&profile_id(0)), "salts": [hex(&salt(0))] },
            { "serial": hex(&serial(1)), "profileId": hex(&profile_id(1)), "salts": [hex(&salt(2)), hex(&salt(1))] }
        ],
        "absent": hex(&serial(2))
    })
}

// @verifies REQ-EMMC2-13#a
#[test]
fn the_golden_file_is_what_the_card_makes() {
    let path = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("../testdata/salt-card-golden.json");
    let text = serde_json::to_string_pretty(&golden()).unwrap() + "\n";
    if std::env::var("NPPS_REGEN_SALT_CARD_GOLDEN").is_ok() {
        std::fs::write(&path, &text).unwrap();
    }
    let on_disk = std::fs::read_to_string(&path).expect("salt-card-golden.json is missing: regenerate it");
    assert_eq!(on_disk, text, "salt-card-golden.json is stale: NPPS_REGEN_SALT_CARD_GOLDEN=1 cargo test --test salt_card");
}

fn ask(req: Value, secrets: &[&[u8]]) -> (Value, Vec<Vec<u8>>) {
    let mut framed = Vec::new();
    for s in secrets {
        framed.extend_from_slice(&(s.len() as u32).to_be_bytes());
        framed.extend_from_slice(s);
    }
    let (answer, beside) = migration_secret_json(&req.to_string(), &framed).unwrap();
    let mut out = Vec::new();
    let mut i = 0;
    while i < beside.len() {
        let n = u32::from_be_bytes(beside[i..i + 4].try_into().unwrap()) as usize;
        out.push(beside[i + 4..i + 4 + n].to_vec());
        i += 4 + n;
    }
    (serde_json::from_str(&answer).unwrap(), out)
}

fn secret_at(answer: &Value, beside: &[Vec<u8>]) -> Vec<u8> {
    beside[answer["$secret"].as_u64().expect("a $secret") as usize].clone()
}

// @verifies REQ-EMMC2-14#a
#[test]
fn issue_edit_print_scan_and_match_through_the_core_boundary() {
    // Issue: a new card, then the create's entry.
    let (a, b) = ask(json!({ "op": "saltCardNew", "cardKey": { "$secret": 0 } }), &[&card_key()]);
    assert_eq!(a["ok"], true, "{a}");
    let empty = secret_at(&a["card"], &b);
    assert_eq!(empty.len(), HEADER_LEN);
    let (a, b) = ask(
        json!({ "op": "saltCardEdit", "action": "recordCreated", "card": { "$secret": 0 }, "serial": hex(&serial(0)),
                "profileId": hex(&profile_id(0)), "salt": { "$secret": 1 } }),
        &[&empty, &salt(0)],
    );
    assert_eq!((a["ok"].clone(), a["entries"].clone()), (json!(true), json!(1)), "{a}");
    let issued = secret_at(&a["card"], &b);

    // Print it, photograph it, read it back.
    let (q, b) = ask(json!({ "op": "saltCardQr", "card": { "$secret": 0 } }), &[&issued]);
    let size = q["size"].as_u64().unwrap() as usize;
    let modules = secret_at(&q["modules"], &b);
    let scale = 4;
    let w = (size + 8) * scale;
    let mut luma = vec![255u8; w * w];
    for y in 0..size {
        for x in 0..size {
            if modules[y * size + x] == 1 {
                for dy in 0..scale {
                    for dx in 0..scale {
                        luma[((y + 4) * scale + dy) * w + (x + 4) * scale + dx] = 0;
                    }
                }
            }
        }
    }
    let (s, b) = ask(json!({ "op": "saltCardScan", "width": w, "height": w, "luma": { "$secret": 0 } }), &[&luma]);
    assert_eq!((s["found"].clone(), s["ok"].clone()), (json!(true), json!(true)), "{s}");
    let scanned = secret_at(&s["card"], &b);
    assert_eq!(scanned, issued);

    // The tablet in front of helmet 0 finds its entry; in front of another it finds none and sends nothing.
    let (c, b) = ask(json!({ "op": "saltCardCandidates", "card": { "$secret": 0 }, "serial": hex(&serial(0)) }), &[&scanned]);
    assert_eq!(c["ok"], true, "{c}");
    assert_eq!(c["candidates"][0]["profileId"], hex(&profile_id(0)));
    assert_eq!(secret_at(&c["candidates"][0]["salt"], &b), salt(0));
    let (c, _) = ask(json!({ "op": "saltCardCandidates", "card": { "$secret": 0 }, "serial": hex(&serial(2)) }), &[&scanned]);
    assert_eq!(c, json!({ "ok": false, "reason": "no_entry" }));

    // A picture with no code in it, and a code that is no card.
    let (s, _) = ask(json!({ "op": "saltCardScan", "width": 8, "height": 8, "luma": { "$secret": 0 } }), &[&[255u8; 64]]);
    assert_eq!(s, json!({ "found": false }));
    let (s, _) = ask(json!({ "op": "saltCardCandidates", "card": { "$secret": 0 }, "serial": hex(&serial(0)) }), &[b"not a card"]);
    assert_eq!(s, json!({ "ok": false, "reason": "malformed" }));
}

// @verifies REQ-EMMC2-14#a
#[test]
fn the_golden_card_offers_the_staged_salt_first() {
    let c = card();
    let v = c.candidates(&serial(1)).unwrap();
    assert_eq!(v.iter().map(|c| c.salt.to_vec()).collect::<Vec<_>>(), vec![salt(2), salt(1)]);
    assert_eq!(v[0].profile_id, profile_id(1));
}
