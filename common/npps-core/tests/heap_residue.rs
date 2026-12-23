//! Decoded keys and secrets are cleared before the core releases them (SWR-MG-28 (c); OI-PRIV-12).
//!
//! Reading memory after it is released is undefined, so these tests do not. They install an allocator that searches
//! every block **as it is released**, while it is still valid, for a chosen run of bytes (the decoded key), and count
//! the blocks that still held it. A buffer that grows is released too (the allocator moves it by allocate, copy,
//! release), so a secret left behind by a growing buffer is counted as well.
//!
//! What this can and cannot see. It sees the heap, and only the exact bytes named: the decoded key, not the hex text
//! of it in the request, which is the caller's and is in the JSON the core parsed (OI-PRIV-12 stage 2). It does not
//! see the stack.
//!
//! It counts every block released while it searches, whoever released it, so a test here must put no copy of the
//! secret on the heap itself. A secret a test derives for itself, to know what to search for, does that by way of the
//! stack: the derivation's dead frames keep copies of it, and a value made later over them takes their bytes to the
//! heap in its padding. A `serde_json::Value` is 32 bytes and `Value::Bool` writes 2 of them, so a `json!` request built
//! by the test carried 24 bytes of a derived key into a block the test itself released, counted against the core (macOS
//! arm64, debug build; Linux x86-64 CI passed the same code). So such a secret is derived out of line, before any
//! operation that uses a key, and the stack it was derived on is cleared at once ([`clear_the_stack_below`]).

use neurone_npps_core::api::migration_json;
use serde_json::{json, Value};
use std::alloc::{GlobalAlloc, Layout, System};
use std::sync::atomic::{AtomicU8, AtomicUsize, Ordering::SeqCst};
use std::sync::Mutex;

const MAX: usize = 96;
static NEEDLE: [AtomicU8; MAX] = [const { AtomicU8::new(0) }; MAX];
/// The needle's length; 0 means the search is off.
static LEN: AtomicUsize = AtomicUsize::new(0);
static HITS: AtomicUsize = AtomicUsize::new(0);
/// One search at a time.
static ONE: Mutex<()> = Mutex::new(());

struct Searching;

unsafe impl GlobalAlloc for Searching {
    unsafe fn alloc(&self, layout: Layout) -> *mut u8 {
        System.alloc(layout)
    }
    // `realloc` is left as the default (allocate, copy, release), so a buffer that grew is searched as well.
    unsafe fn dealloc(&self, block: *mut u8, layout: Layout) {
        let n = LEN.load(SeqCst);
        if n != 0 && layout.size() >= n {
            let bytes = std::slice::from_raw_parts(block, layout.size());
            if bytes.windows(n).any(|w| w.iter().zip(&NEEDLE).all(|(b, want)| *b == want.load(SeqCst))) {
                HITS.fetch_add(1, SeqCst);
            }
        }
        System.dealloc(block, layout)
    }
}

#[global_allocator]
static ALLOCATOR: Searching = Searching;

/// How many blocks were released still holding `parts` (joined) while `work` ran. The needle is kept out of the heap.
fn released_holding(parts: &[&[u8]], work: impl FnOnce()) -> usize {
    let mut n = 0;
    for b in parts.iter().flat_map(|p| p.iter()) {
        NEEDLE[n].store(*b, SeqCst);
        n += 1;
    }
    HITS.store(0, SeqCst);
    LEN.store(n, SeqCst);
    work();
    LEN.store(0, SeqCst);
    HITS.load(SeqCst)
}

fn ask(v: Value) -> Value {
    serde_json::from_str(&migration_json(&v.to_string()).unwrap()).unwrap()
}

/// A request with its secrets beside it as bytes, as a host sends them (`SWR-MG-32`): the answer, and the secrets it carries.
fn beside(v: Value, secrets: &[&[u8]]) -> (Value, Vec<zeroize::Zeroizing<Vec<u8>>>) {
    // Held in buffers that are wiped when dropped, so this helper leaves no copy of a key for the searches to find.
    let mut framed = zeroize::Zeroizing::new(Vec::with_capacity(secrets.iter().map(|s| 4 + s.len()).sum()));
    for s in secrets {
        framed.extend_from_slice(&(s.len() as u32).to_be_bytes());
        framed.extend_from_slice(s);
    }
    let (answer, answered) = neurone_npps_core::api::migration_secret_json(&v.to_string(), &framed).unwrap();
    let mut out = vec![];
    let mut rest: &[u8] = &answered;
    while !rest.is_empty() {
        let len = u32::from_be_bytes([rest[0], rest[1], rest[2], rest[3]]) as usize;
        let mut one = zeroize::Zeroizing::new(Vec::with_capacity(len));
        one.extend_from_slice(&rest[4..4 + len]);
        out.push(one);
        rest = &rest[4 + len..];
    }
    (serde_json::from_str(&answer).unwrap(), out)
}

fn hex(b: &[u8]) -> String {
    b.iter().map(|x| format!("{x:02x}")).collect()
}

/// A 32-byte key no other buffer would hold by chance. The searches look for its first [`PART`] bytes, so a partial copy
/// (the front of the key, left by a buffer that grew) is found as well as a whole one.
const RAW_KEY: [u8; 32] = [
    0xd3, 0x4c, 0x91, 0x7e, 0x02, 0xb8, 0x65, 0xfa, 0x1d, 0xa7, 0x30, 0xc9, 0x5b, 0xe4, 0x86, 0x2f, 0x79, 0x0a, 0xbd, 0x43, 0xe1, 0x58, 0x9c, 0x27, 0xf6, 0x3a, 0x84, 0xcd,
    0x12, 0x6f, 0xb0, 0x55,
];
const PART: usize = 8;
const NONCE: &str = "a0a1a2a3a4a5a6a7a8a9aaab";

/// A recording's own key (`SWR-MG-31`) under [`RAW_KEY`], by the core's recipe, written into `out`: HKDF-SHA-256 with the
/// header's salt as salt and `"np.archive.file-key"` and the header as info. Out of line, so every working copy the
/// derivation makes is in frames below its caller, where [`clear_the_stack_below`] reaches them.
#[inline(never)]
fn file_key_of(header: &[u8], out: &mut [u8; 32]) {
    hkdf::Hkdf::<sha2::Sha256>::new(Some(&header[5..21]), &RAW_KEY).expand_multi_info(&[b"np.archive.file-key", header], out).unwrap();
}

/// Overwrites with zeros the stack below its caller, where the call just made left its dead frames (the module text).
/// 64 KiB reaches far below [`file_key_of`]'s frames, which left eight copies of the key within 4 KiB of its caller and
/// none after this (macOS arm64, debug build, 2026-12-06).
#[inline(never)]
fn clear_the_stack_below() {
    let mut below = [0u8; 64 * 1024];
    zeroize::Zeroize::zeroize(&mut below);
}

// @verifies-none a check of this file's own detector: a buffer released with the bytes in it is counted, and one cleared first is not.
#[test]
fn the_detector_counts_a_block_released_with_the_bytes_in_it() {
    let _one = ONE.lock().unwrap_or_else(|e| e.into_inner());
    assert_eq!(released_holding(&[&RAW_KEY], || drop(std::hint::black_box(RAW_KEY.to_vec()))), 1);
    assert_eq!(released_holding(&[&RAW_KEY], || drop(zeroize::Zeroizing::new(std::hint::black_box(RAW_KEY.to_vec())))), 0);
    // A buffer that grows leaves its earlier copy behind, and that is counted too.
    let grown = released_holding(&[&RAW_KEY], || {
        let mut v = zeroize::Zeroizing::new(std::hint::black_box(RAW_KEY.to_vec()));
        v.reserve(4096);
    });
    assert_eq!(grown, 1);
}

// @verifies SWR-MG-28#c
#[test]
fn the_data_key_is_cleared_after_a_value_is_sealed_and_after_it_is_opened() {
    let _one = ONE.lock().unwrap_or_else(|e| e.into_inner());
    let key = json!({ "$secret": 0 });
    let mut sealed = Value::Null;
    let n = released_holding(&[&RAW_KEY[..PART]], || {
        sealed = beside(json!({ "op": "sealValue", "key": key, "nonce": NONCE, "name": "np.session.history", "value": "history" }), &[&RAW_KEY]).0;
    });
    assert_eq!(n, 0, "sealValue released the decoded key uncleared");
    let n = released_holding(&[&RAW_KEY[..PART]], || {
        let opened = beside(json!({ "op": "openValue", "key": key, "name": "np.session.history", "sealed": sealed["sealed"] }), &[&RAW_KEY]).0;
        assert_eq!(opened["value"], "history");
    });
    assert_eq!(n, 0, "openValue released the decoded key uncleared");
}

// @verifies SWR-MG-28#c
#[test]
fn the_backup_key_is_cleared_after_a_bundle_and_a_recording_chunk_are_sealed_and_opened() {
    let _one = ONE.lock().unwrap_or_else(|e| e.into_inner());
    let key = json!({ "$secret": 0 });
    let kdf = ask(json!({ "op": "bundleKdf", "method": "recoveryCode", "salt": "5a".repeat(32) }))["kdf"].clone();
    let header = ask(json!({ "op": "archiveStart", "salt": "0102030405060708090a0b0c0d0e0f10" }))["header"].clone();
    // The recording's own key (`SWR-MG-31`) is made from the backup key and the header, and is as much a key: made here
    // by the same recipe before any operation that uses a key, and the stack it was made on cleared, so that every copy of
    // it on the heap is one the core made (the module text).
    let header_bytes: Vec<u8> = (0..header.as_str().unwrap().len()).step_by(2).map(|i| u8::from_str_radix(&header.as_str().unwrap()[i..i + 2], 16).unwrap()).collect();
    let mut file_key = [0u8; 32];
    file_key_of(&header_bytes, &mut file_key);
    clear_the_stack_below();

    let n = released_holding(&[&RAW_KEY[..PART]], || {
        let b = beside(json!({ "op": "sealBundle", "epoch": 1, "kind": "uhdr", "key": key, "nonce": NONCE, "items": {}, "kdf": kdf }), &[&RAW_KEY]).0;
        let opened = beside(json!({ "op": "openBundle", "seenEpoch": 0, "bundle": b["bundle"], "key": key }), &[&RAW_KEY]).0;
        assert_eq!(opened["ok"], true, "{opened}");
        let c = beside(json!({ "op": "archiveSealChunk", "objectId": "recording:r1", "key": key, "header": header, "counter": 0, "last": true, "data": "00ff" }), &[&RAW_KEY]).0;
        let o = beside(json!({ "op": "archiveOpenChunk", "objectId": "recording:r1", "key": key, "header": header, "counter": 0, "last": true, "sealed": c["sealed"] }), &[&RAW_KEY]).0;
        assert_eq!(o["data"], "00ff", "{o}");
    });
    assert_eq!(n, 0, "a bundle or archive operation released the decoded key uncleared");

    let n = released_holding(&[&file_key[..PART]], || {
        let c = beside(json!({ "op": "archiveSealChunk", "objectId": "recording:r1", "key": key, "header": header, "counter": 1, "last": false, "data": "ab" }), &[&RAW_KEY]).0;
        let o = beside(json!({ "op": "archiveOpenChunk", "objectId": "recording:r1", "key": key, "header": header, "counter": 1, "last": false, "sealed": c["sealed"] }), &[&RAW_KEY]).0;
        assert_eq!(o["data"], "ab", "{o}");
    });
    assert_eq!(n, 0, "an archive operation released the file's own key uncleared");
}

// @verifies SWR-MG-28#c
#[test]
fn the_secret_a_passphrase_stands_for_is_cleared() {
    let _one = ONE.lock().unwrap_or_else(|e| e.into_inner());
    // Typed in full-width letters, so the normalised secret (plain ASCII) is not the text of the request: every copy of
    // these bytes on the heap is one the core made.
    let typed = "ｃｏｒｒｅｃｔ ｈｏｒｓｅ ｂａｔｔｅｒｙ";
    let secret = b"correct horse battery";
    let n = released_holding(&[secret], || {
        let (r, answered) = beside(json!({ "op": "passphraseSecret", "passphrase": { "$secret": 0 } }), &[typed.as_bytes()]);
        assert_eq!(answered.len(), 1, "{r}");
        assert_eq!(&answered[0][..], &secret[..], "{r}");
    });
    assert_eq!(n, 0, "passphraseSecret released the normalised passphrase uncleared");
}

// @verifies SWR-MG-28#c
#[test]
fn the_prefixed_aws_secret_is_cleared_after_a_request_is_signed() {
    let _one = ONE.lock().unwrap_or_else(|e| e.into_inner());
    let secret = "wJalrXUtnFEMI/K7MDENG/bPxRfiCYEXAMPLEKEY";
    let n = released_holding(&[b"AWS4", secret.as_bytes()], || {
        let r = beside(json!({ "op": "awsSigV4", "method": "GET", "host": "examplebucket.s3.amazonaws.com", "path": "/test.txt", "query": [],
            "headers": {}, "payloadHash": "UNSIGNED-PAYLOAD", "region": "us-east-1", "service": "s3",
            "accessKeyId": "AKIAIOSFODNN7EXAMPLE", "secretAccessKey": { "$secret": 0 }, "amzDate": "20130524T000000Z" }), &[secret.as_bytes()]).0;
        assert!(r["signature"].is_string(), "{r}");
    });
    assert_eq!(n, 0, "awsSigV4 released \"AWS4\" + the secret uncleared");
}

// @verifies SWR-MG-28#c
#[test]
fn a_kept_key_s_working_copy_and_the_pairing_randomness_are_cleared_after_use() {
    let _one = ONE.lock().unwrap_or_else(|e| e.into_inner());
    // A key the core keeps is used through a copy made for the one call. The key itself stays in the table, unreleased,
    // so every block released while it is used that holds its bytes is a working copy left uncleared. (A link's channel
    // keys are used the same way; their bytes are not known outside the core, so a data key stands in for them.)
    let secrets: Vec<u8> = 32u32.to_be_bytes().iter().chain(RAW_KEY.iter()).copied().collect();
    let (imported, _) = neurone_npps_core::api::migration_secret_json(&json!({ "op": "keyImport", "purpose": "data", "key": { "$secret": 0 } }).to_string(), &secrets).unwrap();
    let handle = serde_json::from_str::<Value>(&imported).unwrap()["key"].clone();
    let n = released_holding(&[&RAW_KEY[..PART]], || {
        let s = ask(json!({ "op": "sealValue", "key": handle, "nonce": NONCE, "name": "np.n", "value": "history" }));
        let o = ask(json!({ "op": "openValue", "key": handle, "name": "np.n", "sealed": s["sealed"] }));
        assert_eq!(o["value"], "history", "{o}");
    });
    assert_eq!(n, 0, "using a kept key released a copy of it uncleared");
    // Releasing it wipes the table's own copy before the block goes back.
    let n = released_holding(&[&RAW_KEY[..PART]], || {
        assert_eq!(ask(json!({ "op": "keyRelease", "key": handle })), json!({ "released": true }));
    });
    assert_eq!(n, 0, "a released key was not wiped");

    // The restoring phone's first step: the driver's 96 random bytes become the SPAKE2 randomness.
    let random: Vec<u8> = (0..96u8).map(|i| i.wrapping_mul(151).wrapping_add(43)).collect();
    let start = ask(json!({ "op": "flow", "flow": "restore", "params": { "link": true, "objectStore": true, "pairing": { "code": "12345678" } } }));
    assert_eq!(start["effect"], json!({ "type": "random", "bytes": 96 }), "{start}");
    let n = released_holding(&[&random[..PART]], || {
        let a = ask(json!({ "op": "flow", "flow": "restore", "state": start["state"], "result": { "bytes": hex(&random) } }));
        assert_eq!(a["effect"]["type"], "linkSend", "{a}");
    });
    assert_eq!(n, 0, "the pairing released the driver's random bytes uncleared");
}
