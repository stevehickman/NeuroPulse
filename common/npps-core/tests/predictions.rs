//! `NP-PREDICTIONS-V1` and the set as the hub serves it (`REQ-SHDR-27`, `REQ-FWHUB-150`; `NP-INFRA-001` §3.3g).
//!
//! `common/testdata/predictions-golden.json` is made here and read by the hub's C tests (`np_prediction_store_tests`), so
//! the hub checks a list by the same rules the core writes and reads it by. This test rebuilds every vector and fails if
//! the file differs; `NPPS_REGEN_PREDICTIONS_GOLDEN=1 cargo test --test predictions` writes it again.

use neurone_npps_core::api::migration_json;
use neurone_npps_core::predictions::{decode, decode_helmet_set, encode, Part, Prediction, Resolution, MAX_ENTRIES, MAX_ENTRY_LEN, MAX_LEN};
use serde_json::{json, Value};

fn p(part: Part, part_type: &str, fault_type: &str) -> Prediction {
    Prediction { part, part_type: part_type.into(), fault_type: fault_type.into(), model_version: "p1-0".into() }
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

/// One of every kind, in the order the form requires.
fn every_kind() -> Vec<Prediction> {
    vec![
        p(Part::Helmet, "SUPERCAP", "capacitance_low"),
        p(Part::Socket(12), "SOCKET", "contact_wear"),
        p(Part::Port(0), "VNS_CLIP", "contact_wear"),
        p(Part::Module([0x11; 16]), "T1-A-PBM-BASE", "derate"),
        p(Part::Module([0x22; 16]), "T1-A-PBM-BASE", "derate"),
        p(Part::Module([0x33; 16]), "T1-A-PBM-BASE", "derate"),
    ]
}

/// The longest list the form can carry: 255 modules, every text at its width.
fn longest() -> Vec<Prediction> {
    (0..MAX_ENTRIES)
        .map(|i| {
            let mut r = [0xEE; 16];
            r[0] = i as u8;
            Prediction { part: Part::Module(r), part_type: "P".repeat(24), fault_type: "f".repeat(64), model_version: "m".repeat(32) }
        })
        .collect()
}

/// Lists a reader must refuse whole, each one change away from a good one.
fn refused() -> Vec<(&'static str, Vec<u8>)> {
    let good = encode(&every_kind()).unwrap();
    let one = |q: Prediction| encode(&[q]).unwrap();
    let edit = |mut v: Vec<u8>, at: usize, to: u8| {
        v[at] = to;
        v
    };
    let helmet = one(p(Part::Helmet, "EMMC", "wear"));
    let socket = one(p(Part::Socket(1), "SOCKET", "wear"));
    let repeated = {
        let mut v = helmet.clone();
        v[5] = 2;
        v.extend_from_slice(&helmet[6..]);
        v
    };
    let out_of_order = {
        let mut v = socket.clone();
        v[5] = 2;
        v.extend_from_slice(&helmet[6..]);
        v
    };
    let mut other_model = repeated.clone();
    *other_model.last_mut().unwrap() = b'9';
    vec![
        ("nothing", vec![]),
        ("wrong_magic", edit(good.clone(), 0, b'X')),
        ("another_format", edit(good.clone(), 4, 2)),
        ("count_above_the_entries", edit(good.clone(), 5, 7)),
        ("count_below_the_entries", edit(good.clone(), 5, 5)),
        ("cut_short", good[..good.len() - 1].to_vec()),
        ("a_byte_after_the_last_entry", [good.clone(), vec![0]].concat()),
        ("no_such_kind", edit(helmet.clone(), 6, 5)),
        ("socket_0", edit(socket.clone(), 8, 0)),
        ("socket_129", edit(socket.clone(), 8, 129)),
        ("slot_32768", edit(one(p(Part::Port(0), "PORT", "wear")), 7, 0x80)),
        ("empty_part_type", { let mut v = helmet.clone(); v.drain(8..12); v[7] = 0; v }),
        ("part_type_25", [&helmet[..7], &[25], &[b'P'; 25][..], &helmet[12..]].concat()),
        ("a_control_character", edit(helmet.clone(), 8, 0x1f)),
        ("repeated", repeated),
        ("repeated_under_another_model", other_model),
        ("out_of_order", out_of_order),
    ]
}

fn golden() -> Value {
    let list = |name: &str, set: &[Prediction]| json!({ "name": name, "hex": hex(&encode(set).unwrap()), "count": set.len(),
        "modules": set.iter().filter(|q| matches!(q.part, Part::Module(_))).count() });
    json!({
        "_comment": "NP-PREDICTIONS-V1 lists (REQ-SHDR-27, REQ-FWHUB-150; NP-INFRA-001 3.3g). Made by common/npps-core/tests/predictions.rs (NPPS_REGEN_PREDICTIONS_GOLDEN=1); read by firmware/hub_control/tests/np_prediction_store_tests.c. A reader takes every list of `lists` and refuses every one of `refused` whole.",
        "lists": [list("empty", &[]), list("every_kind", &every_kind()), list("longest", &longest())],
        "refused": refused().into_iter().map(|(n, v)| json!({ "name": n, "hex": hex(&v) })).collect::<Vec<_>>(),
    })
}

// @verifies REQ-SHDR-27#b,c REQ-FWHUB-150#a
#[test]
fn the_golden_lists_are_the_ones_this_core_writes_and_refuses() {
    let path = concat!(env!("CARGO_MANIFEST_DIR"), "/../testdata/predictions-golden.json");
    let want = golden();
    if std::env::var_os("NPPS_REGEN_PREDICTIONS_GOLDEN").is_some() {
        std::fs::write(path, serde_json::to_string_pretty(&want).unwrap() + "\n").unwrap();
    }
    let have: Value = serde_json::from_str(&std::fs::read_to_string(path).unwrap()).unwrap();
    assert_eq!(have, want, "run with NPPS_REGEN_PREDICTIONS_GOLDEN=1 if the form changed on purpose");
    for (name, list) in refused() {
        assert!(decode(&list).is_err(), "{name} was read");
    }
}

// @verifies REQ-SHDR-27#b,c
#[test]
fn a_set_comes_back_whole_in_one_order_whatever_order_it_was_given_in() {
    let set = every_kind();
    let list = encode(&set).unwrap();
    assert_eq!(decode(&list).unwrap(), set);
    let mut shuffled = set.clone();
    shuffled.reverse();
    shuffled.swap(1, 4);
    assert_eq!(encode(&shuffled).unwrap(), list, "the order the rows were read in shows on the wire");
    assert_eq!(decode(&encode(&[]).unwrap()).unwrap(), vec![], "an empty list is a list");
    let long = encode(&longest()).unwrap();
    assert_eq!(long.len(), MAX_LEN);
    assert_eq!(MAX_LEN, 6 + 255 * MAX_ENTRY_LEN);
    assert_eq!(decode(&long).unwrap(), longest());
}

// @verifies REQ-SHDR-27#b,c
#[test]
fn a_set_the_form_cannot_carry_has_no_list() {
    let one = |q: Prediction| encode(&[q]).is_err();
    assert!(one(p(Part::Socket(0), "SOCKET", "wear")));
    assert!(one(p(Part::Socket(129), "SOCKET", "wear")));
    assert!(one(p(Part::Port(32768), "PORT", "wear")));
    assert!(one(p(Part::Helmet, "", "wear")));
    assert!(one(p(Part::Helmet, &"P".repeat(25), "wear")));
    assert!(one(p(Part::Helmet, "EMMC", &"f".repeat(65))));
    assert!(one(p(Part::Helmet, "EMMC", "us\u{fc}re")));
    assert!(one(Prediction { model_version: "m".repeat(33), ..p(Part::Helmet, "EMMC", "wear") }));
    let twice = Prediction { model_version: "p2-0".into(), ..p(Part::Helmet, "EMMC", "wear") };
    assert!(encode(&[p(Part::Helmet, "EMMC", "wear"), twice]).is_err(), "one part and fault, two model versions");
    let mut many = longest();
    many.push(p(Part::Helmet, "EMMC", "wear"));
    assert!(encode(&many).is_err(), "more than 255 are refused, never cut to 255");
}

fn ask(v: Value) -> Result<Value, String> {
    migration_json(&v.to_string()).map(|s| serde_json::from_str(&s).unwrap())
}

// @verifies REQ-SHDR-27#c
#[test]
fn the_operations_name_each_kinds_own_key_and_no_other() {
    let entries = json!([
        { "kind": "SOCKET", "socket": 12, "partType": "SOCKET", "faultType": "contact_wear", "modelVersion": "p1-0" },
        { "kind": "MODULE", "moduleRef": "11".repeat(16), "partType": "T1-A-PBM-BASE", "faultType": "derate", "modelVersion": "p1-0" },
    ]);
    let list = ask(json!({ "op": "predictionsEncode", "entries": entries })).unwrap();
    assert_eq!(ask(json!({ "op": "predictionsDecode", "list": list["list"] })).unwrap()["entries"], entries);
    for bad in [
        json!({ "kind": "HELMET", "socket": 12, "partType": "EMMC", "faultType": "wear", "modelVersion": "p1-0" }),
        json!({ "kind": "SOCKET", "partType": "SOCKET", "faultType": "wear", "modelVersion": "p1-0" }),
        json!({ "kind": "MODULE", "moduleRef": "11".repeat(8), "partType": "T1-A-PBM-BASE", "faultType": "wear", "modelVersion": "p1-0" }),
        json!({ "kind": "SOCKET", "socket": 65536, "partType": "SOCKET", "faultType": "wear", "modelVersion": "p1-0" }),
    ] {
        assert!(ask(json!({ "op": "predictionsEncode", "entries": [bad] })).is_err(), "{bad}");
    }
    assert!(ask(json!({ "op": "predictionsDecode", "list": "00" })).is_err());
}

fn helmet_set(resolutions: &[(u8, [u8; 8])], list: &[u8]) -> Vec<u8> {
    let mut v = b"NPHF\x01\x01".to_vec();
    v.push(resolutions.len() as u8);
    for (s, val) in resolutions {
        v.push(*s);
        v.extend_from_slice(val);
    }
    v.extend_from_slice(list);
    v
}

// @verifies REQ-FWHUB-150#d,e
#[test]
fn the_helmets_set_says_where_each_module_is_and_never_received_is_not_empty() {
    let list = encode(&every_kind()).unwrap();
    let uid = [0x28, 1, 2, 3, 4, 5, 6, 7];
    let states = [(1u8, [0, 5, 0, 0, 0, 0, 0, 0]), (2, uid), (0, [0; 8])];
    let set = decode_helmet_set(&helmet_set(&states, &list)).unwrap().unwrap();
    let resolved: Vec<_> = set.iter().map(|(_, r)| r.clone()).collect();
    assert_eq!(resolved, [None, None, None, Some(Resolution::Fitted(5)), Some(Resolution::NotFitted(uid)), Some(Resolution::Unknown)]);

    assert_eq!(decode_helmet_set(b"NPHF\x01\x00").unwrap(), None, "no list was ever received");
    assert_eq!(decode_helmet_set(&helmet_set(&[], &encode(&[]).unwrap())).unwrap(), Some(vec![]), "an empty list was");

    let v = ask(json!({ "op": "helmetPredictionsDecode", "set": hex(&helmet_set(&states, &list)) })).unwrap();
    assert_eq!(v["received"], true);
    assert_eq!(v["entries"][3]["fittedSocket"], 5);
    assert_eq!(v["entries"][4]["unfittedUid"], hex(&uid));
    assert!(v["entries"][5].get("fittedSocket").is_none() && v["entries"][5].get("unfittedUid").is_none());
    assert_eq!(ask(json!({ "op": "helmetPredictionsDecode", "set": hex(b"NPHF\x01\x00") })).unwrap()["received"], false);

    for (what, bad) in [
        ("fewer resolutions than modules", helmet_set(&states[..2], &list)),
        ("a fitted module in socket 0", helmet_set(&[(1, [0; 8]), states[1], states[2]], &list)),
        ("bytes beside a socket", helmet_set(&[(1, [0, 5, 0, 0, 0, 0, 0, 1]), states[1], states[2]], &list)),
        ("no UID for a module not fitted", helmet_set(&[states[0], (2, [0; 8]), states[2]], &list)),
        ("a value for an unknown module", helmet_set(&[states[0], states[1], (0, uid)], &list)),
        ("another state", helmet_set(&[states[0], states[1], (3, uid)], &list)),
        ("bytes after never received", b"NPHF\x01\x00\x00".to_vec()),
        ("another format", b"NPHF\x02\x00".to_vec()),
    ] {
        assert!(decode_helmet_set(&bad).is_err(), "{what} was read");
    }
}
