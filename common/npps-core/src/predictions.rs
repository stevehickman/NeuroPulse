//! `NP-PREDICTIONS-V1`: the predicted faults the fleet returns to a helmet (`REQ-SHDR-27`; `NP-INFRA-001` §3.3g;
//! `OI-PRIV-126`), written by the fleet ingest and read by the app and the hub.
//!
//! The list is a helmet's **complete current set**: an empty list is a valid list and means that the fleet predicts
//! nothing. It is read whole or not at all, so one bad byte refuses the whole of it and the reader keeps what it held.
//! It is not signed: what authenticates it is the Oblivious HTTP response it travels in (`ohttp.rs`), and whether it
//! also needs a signature is the cryptography reviewer's question (`OI-EMMC2-02`).
//!
//! ```text
//! 'N' 'P' 'P' 'F'            magic
//! format      1 byte         1
//! count       1 byte         the entries, 0 to 255
//! entry × count, in strictly ascending order of its key (the bytes from `kind` to `fault_type`):
//!   kind      1 byte         1 HELMET, 2 SOCKET, 3 PORT, 4 MODULE
//!   where                    HELMET: nothing. SOCKET: the socket, 2 bytes, 1 to 128. PORT: the accessory slot, 2 bytes,
//!                            0 to 32767. MODULE: the module_ref, 16 bytes
//!   part_type                a length byte, 1 to 24, then that many bytes
//!   fault_type               a length byte, 1 to 64, then that many bytes
//!   model_version            a length byte, 1 to 32, then that many bytes
//! ```
//!
//! Integers are big-endian and text is printable ASCII (0x20 to 0x7E). Nothing follows the last entry. The widths and
//! ranges are the `predictions` table's (`ci/shdr/shdr_fleet_schema.sql`, `REQ-SHDR-26` (a)). The key order makes the
//! encoding of a set unique, so the order the database happened to give the rows in says nothing on the wire, and it
//! makes a repeated (part, fault) a refusal. There is no field for a date, a horizon, a count of use or an era, so
//! none can be sent (`REQ-SHDR-27` (c)).
//!
//! # The set as the hub serves it: `NP-HELMET-PREDICTIONS-V1`
//! The hub keeps the list as it came and serves it to the app behind a header that says whether it ever received one and
//! what it knows of each module (`REQ-FWHUB-150`; `firmware/hub_control/src/np_prediction_store.c` writes it):
//!
//! ```text
//! 'N' 'P' 'H' 'F'            magic
//! format      1 byte         1
//! held        1 byte         0: no list was ever received, and nothing follows. 1: the rest is there
//! modules     1 byte         the MODULE entries of the list, each with one resolution below, in the list's order
//! resolution × modules, 9 bytes each:
//!   state     1 byte         0 unknown to this helmet · 1 fitted · 2 not fitted
//!   value     8 bytes        fitted: the socket in the first two, big-endian, 1 to 128, then zeros. Not fitted: the
//!                            module's UID. Unknown: zeros
//! the list, exactly as above
//! ```
//!
//! | `op` | request | answer |
//! |------|---------|--------|
//! | `predictionsEncode` | `entries` (`[{kind, socket?, slot?, moduleRef?, partType, faultType, modelVersion}]`, in any order) | `{list}` (hex) |
//! | `predictionsDecode` | `list` (hex) | `{entries}` |
//! | `helmetPredictionsDecode` | `set` (hex) | `{received, entries}`; a MODULE entry also has `fittedSocket` or `unfittedUid`, or neither when the helmet does not know it |

use crate::migration::{hex, unhex};
use serde_json::{json, Map, Value};

type R<T> = Result<T, String>;

pub const FORM: &str = "NP-PREDICTIONS-V1";
/// The answer's content type (`NP-INFRA-001` §3.3g (4)).
pub const CONTENT_TYPE: &str = "application/octet-stream";
pub const MAGIC: [u8; 4] = *b"NPPF";
pub const FORMAT: u8 = 1;
pub const HEADER_LEN: usize = 6;
/// The count is one byte, so this is the form's own limit and not a policy (`UC-468`).
pub const MAX_ENTRIES: usize = 255;
pub const PART_TYPE_MAX: usize = 24;
pub const FAULT_TYPE_MAX: usize = 64;
pub const MODEL_VERSION_MAX: usize = 32;
pub const MODULE_REF_LEN: usize = 16;
pub const SOCKET_MAX: u16 = 128;
/// `accessory_slot` is a SMALLINT, never negative.
pub const SLOT_MAX: u16 = i16::MAX as u16;
/// The longest entry: a module's, with every text at its column's width.
pub const MAX_ENTRY_LEN: usize = 1 + MODULE_REF_LEN + (1 + PART_TYPE_MAX) + (1 + FAULT_TYPE_MAX) + (1 + MODEL_VERSION_MAX);
/// The longest list, so the longest body the ingest answers with. The gateway's cap on that answer is computed from it.
pub const MAX_LEN: usize = HEADER_LEN + MAX_ENTRIES * MAX_ENTRY_LEN;

pub const HUB_MAGIC: [u8; 4] = *b"NPHF";
pub const HUB_FORMAT: u8 = 1;
const UID_LEN: usize = 8;

/// Where on the helmet: what kind of part, and the one key that kind has (`REQ-SHDR-26` (a)).
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Part {
    Helmet,
    Socket(u16),
    Port(u16),
    Module([u8; MODULE_REF_LEN]),
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Prediction {
    pub part: Part,
    pub part_type: String,
    pub fault_type: String,
    pub model_version: String,
}

fn put_text(out: &mut Vec<u8>, what: &str, text: &str, max: usize) -> R<()> {
    if text.is_empty() || text.len() > max || !text.bytes().all(|b| (0x20..=0x7e).contains(&b)) {
        return Err(format!("{what} must be 1 to {max} printable ASCII characters"));
    }
    // `max` is at most 64, so the length fits its byte.
    out.push(text.len() as u8);
    out.extend_from_slice(text.as_bytes());
    Ok(())
}

/// One entry as (its key's length, its bytes).
fn encode_entry(p: &Prediction) -> R<(usize, Vec<u8>)> {
    let mut out = Vec::with_capacity(MAX_ENTRY_LEN);
    match &p.part {
        Part::Helmet => out.push(1),
        Part::Socket(n) if (1..=SOCKET_MAX).contains(n) => {
            out.push(2);
            out.extend(n.to_be_bytes());
        }
        Part::Socket(_) => return Err(format!("a socket is 1 to {SOCKET_MAX}")),
        Part::Port(n) if *n <= SLOT_MAX => {
            out.push(3);
            out.extend(n.to_be_bytes());
        }
        Part::Port(_) => return Err(format!("an accessory slot is 0 to {SLOT_MAX}")),
        Part::Module(r) => {
            out.push(4);
            out.extend_from_slice(r);
        }
    }
    put_text(&mut out, "part_type", &p.part_type, PART_TYPE_MAX)?;
    put_text(&mut out, "fault_type", &p.fault_type, FAULT_TYPE_MAX)?;
    let key = out.len();
    put_text(&mut out, "model_version", &p.model_version, MODEL_VERSION_MAX)?;
    Ok((key, out))
}

/// The set as one list, whatever order `set` is in. Nothing is cut short or left out: a value the form cannot carry, a
/// repeated (part, fault) or more than [`MAX_ENTRIES`] is an error and there is no list.
pub fn encode(set: &[Prediction]) -> R<Vec<u8>> {
    if set.len() > MAX_ENTRIES {
        return Err(format!("a list holds at most {MAX_ENTRIES} predictions"));
    }
    let mut entries = set.iter().map(encode_entry).collect::<R<Vec<_>>>()?;
    entries.sort_by(|a, b| a.1[..a.0].cmp(&b.1[..b.0]));
    if entries.windows(2).any(|w| w[0].1[..w[0].0] == w[1].1[..w[1].0]) {
        return Err("two predictions name one part and fault".into());
    }
    let mut out = MAGIC.to_vec();
    out.push(FORMAT);
    out.push(entries.len() as u8);
    entries.iter().for_each(|(_, e)| out.extend_from_slice(e));
    Ok(out)
}

struct Reader<'a>(&'a [u8]);

impl<'a> Reader<'a> {
    fn take(&mut self, n: usize) -> R<&'a [u8]> {
        if self.0.len() < n {
            return Err("the list is cut short".into());
        }
        let (a, b) = self.0.split_at(n);
        self.0 = b;
        Ok(a)
    }
    fn byte(&mut self) -> R<u8> {
        Ok(self.take(1)?[0])
    }
    fn u16(&mut self) -> R<u16> {
        let b = self.take(2)?;
        Ok(u16::from_be_bytes([b[0], b[1]]))
    }
    fn text(&mut self, what: &str, max: usize) -> R<String> {
        let n = usize::from(self.byte()?);
        if n == 0 || n > max {
            return Err(format!("{what} is not 1 to {max} characters"));
        }
        let b = self.take(n)?;
        if !b.iter().all(|c| (0x20..=0x7e).contains(c)) {
            return Err(format!("{what} is not printable ASCII"));
        }
        Ok(b.iter().map(|c| char::from(*c)).collect())
    }
}

/// The set a list carries, whole or not at all.
pub fn decode(list: &[u8]) -> R<Vec<Prediction>> {
    let mut r = Reader(list);
    if r.take(4)? != MAGIC {
        return Err("not a prediction list".into());
    }
    if r.byte()? != FORMAT {
        return Err("a prediction list of a format this build does not read".into());
    }
    let count = usize::from(r.byte()?);
    let mut out = Vec::with_capacity(count);
    let mut last: &[u8] = &[];
    for _ in 0..count {
        let start = r.0;
        let part = match r.byte()? {
            1 => Part::Helmet,
            2 => match r.u16()? {
                n if (1..=SOCKET_MAX).contains(&n) => Part::Socket(n),
                _ => return Err("not a socket".into()),
            },
            3 => match r.u16()? {
                n if n <= SLOT_MAX => Part::Port(n),
                _ => return Err("not an accessory slot".into()),
            },
            4 => Part::Module(r.take(MODULE_REF_LEN)?.try_into().map_err(|_| "not a module_ref")?),
            _ => return Err("not a kind of part".into()),
        };
        let part_type = r.text("part_type", PART_TYPE_MAX)?;
        let fault_type = r.text("fault_type", FAULT_TYPE_MAX)?;
        let key = &start[..start.len() - r.0.len()];
        // A key is never empty, so the first one is above the empty slice `last` starts as.
        if key <= last {
            return Err("the entries are not in order, or one is repeated".into());
        }
        last = key;
        let model_version = r.text("model_version", MODEL_VERSION_MAX)?;
        out.push(Prediction { part, part_type, fault_type, model_version });
    }
    if !r.0.is_empty() {
        return Err("bytes after the last entry".into());
    }
    Ok(out)
}

/// What the helmet knows of a module the fleet named by its `module_ref`.
#[derive(Debug, Clone, PartialEq, Eq)]
pub enum Resolution {
    /// The reference is not in the helmet's module book (after a factory reset, for example).
    Unknown,
    Fitted(u16),
    /// The module's UID, to look for among the modules not fitted.
    NotFitted([u8; UID_LEN]),
}

/// The set as the hub serves it: `None` when the helmet never received a list; otherwise each prediction, with the
/// helmet's resolution for each MODULE entry and `None` for every other kind.
pub fn decode_helmet_set(set: &[u8]) -> R<Option<Vec<(Prediction, Option<Resolution>)>>> {
    let mut r = Reader(set);
    if r.take(4)? != HUB_MAGIC {
        return Err("not a helmet's prediction set".into());
    }
    if r.byte()? != HUB_FORMAT {
        return Err("a helmet's prediction set of a format this build does not read".into());
    }
    match r.byte()? {
        0 if r.0.is_empty() => return Ok(None),
        1 => {}
        _ => return Err("not a helmet's prediction set".into()),
    }
    let modules = usize::from(r.byte()?);
    let mut resolved = Vec::with_capacity(modules);
    for _ in 0..modules {
        let state = r.byte()?;
        let value: [u8; UID_LEN] = r.take(UID_LEN)?.try_into().map_err(|_| "not a resolution")?;
        resolved.push(match state {
            0 if value == [0; UID_LEN] => Resolution::Unknown,
            1 if value[2..] == [0; UID_LEN - 2] => match u16::from_be_bytes([value[0], value[1]]) {
                n if (1..=SOCKET_MAX).contains(&n) => Resolution::Fitted(n),
                _ => return Err("not a socket".into()),
            },
            2 if value != [0; UID_LEN] => Resolution::NotFitted(value),
            _ => return Err("not a module's resolution".into()),
        });
    }
    let list = decode(r.0)?;
    if list.iter().filter(|p| matches!(p.part, Part::Module(_))).count() != modules {
        return Err("the resolutions are not the list's modules".into());
    }
    let mut next = resolved.into_iter();
    Ok(Some(list.into_iter().map(|p| {
        let resolution = if matches!(p.part, Part::Module(_)) { next.next() } else { None };
        (p, resolution)
    }).collect()))
}

// ── The operations ───────────────────────────────────────────────────────────────────────────────────────────────

fn number(v: &Value, key: &str) -> R<Option<u16>> {
    match &v[key] {
        Value::Null => Ok(None),
        n => n.as_u64().and_then(|n| u16::try_from(n).ok()).map(Some).ok_or_else(|| format!("{key} is a number, 0 to 65535")),
    }
}

/// One prediction from the shape `predictionsEncode` takes. A kind takes its own key and no other, as the table does.
fn prediction_in(v: &Value) -> R<Prediction> {
    let text = |k: &str| v[k].as_str().map(str::to_string).ok_or_else(|| format!("{k} is required"));
    let (socket, slot) = (number(v, "socket")?, number(v, "slot")?);
    let module = match &v["moduleRef"] {
        Value::Null => None,
        m => Some(unhex(m.as_str().ok_or("moduleRef is hex")?, "moduleRef")?),
    };
    let part = match (text("kind")?.as_str(), socket, slot, module) {
        ("HELMET", None, None, None) => Part::Helmet,
        ("SOCKET", Some(n), None, None) => Part::Socket(n),
        ("PORT", None, Some(n), None) => Part::Port(n),
        ("MODULE", None, None, Some(m)) => Part::Module(m.try_into().map_err(|_| "a module_ref is 16 bytes")?),
        _ => return Err("a prediction names its kind's own key and no other".into()),
    };
    Ok(Prediction { part, part_type: text("partType")?, fault_type: text("faultType")?, model_version: text("modelVersion")? })
}

fn prediction_out(p: &Prediction) -> Map<String, Value> {
    let mut m = Map::new();
    let kind = match &p.part {
        Part::Helmet => "HELMET",
        Part::Socket(n) => {
            m.insert("socket".into(), json!(n));
            "SOCKET"
        }
        Part::Port(n) => {
            m.insert("slot".into(), json!(n));
            "PORT"
        }
        Part::Module(r) => {
            m.insert("moduleRef".into(), json!(hex(r)));
            "MODULE"
        }
    };
    m.insert("kind".into(), json!(kind));
    m.insert("partType".into(), json!(p.part_type));
    m.insert("faultType".into(), json!(p.fault_type));
    m.insert("modelVersion".into(), json!(p.model_version));
    m
}

fn bytes(req: &Value, key: &str) -> R<Vec<u8>> {
    unhex(req[key].as_str().ok_or_else(|| format!("{key} is required"))?, key)
}

fn encode_op(req: &Value) -> R<Value> {
    let set = req["entries"].as_array().ok_or("entries is required")?.iter().map(prediction_in).collect::<R<Vec<_>>>()?;
    Ok(json!({ "list": hex(&encode(&set)?) }))
}

fn decode_op(req: &Value) -> R<Value> {
    let set = decode(&bytes(req, "list")?)?;
    Ok(json!({ "entries": set.iter().map(prediction_out).collect::<Vec<_>>() }))
}

fn decode_helmet_op(req: &Value) -> R<Value> {
    let Some(set) = decode_helmet_set(&bytes(req, "set")?)? else {
        return Ok(json!({ "received": false, "entries": [] }));
    };
    let entries: Vec<_> = set
        .iter()
        .map(|(p, r)| {
            let mut m = prediction_out(p);
            match r {
                Some(Resolution::Fitted(n)) => drop(m.insert("fittedSocket".into(), json!(n))),
                Some(Resolution::NotFitted(uid)) => drop(m.insert("unfittedUid".into(), json!(hex(uid)))),
                Some(Resolution::Unknown) | None => {}
            }
            m
        })
        .collect();
    Ok(json!({ "received": true, "entries": entries }))
}

pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "predictionsEncode" => encode_op(req),
        "predictionsDecode" => decode_op(req),
        "helmetPredictionsDecode" => decode_helmet_op(req),
        _ => return None,
    })
}
