//! The protocol library's rules, once, for every app (`SWR-PL-02/03/06`, `SWR-UP-02`, `SWR-WO-01/02/03`,
//! `SWR-FM-03…07`, `SWR-HV-04`; issue #569 package 4, `CLAUDE.md` §20).
//!
//! The library is storage and screens on each platform. What it may and may not do is decided here, so the five
//! platforms cannot disagree: whether a save is allowed, what a clone is, what an upload outcome marks, which refusal an
//! upload meets. Every operation is a pure function of the JSON it is given; none reads or writes a store, and none
//! produces text for a person (a refusal is a reason code, and the screen words it from the locale files, `CLAUDE.md` §17).
//!
//! # Entries
//! A library entry is summarised as `{"id", "familyId"|null, "used", "version"?, "scope"?, "hardwareVersions"?}`. A
//! protocol with no family id is a family of one, keyed by its own id. A family is used when any variant of it is
//! (`SWR-FM-03`): the flag the library stores is one bit per family (`SWR-WO-02`), which `used_record` shapes.
//!
//! # What a protocol's hardware version is
//! A protocol states none (`NP-NPPS-REF-001` Rev 30). The versions it supports are the layouts in the layout table
//! on which every zone it names has a socket list and every socket the operator chose exists (`supported_versions`).
//! With one layout the table has one entry and every protocol supports it.

use crate::identity;
use serde_json::{json, Map, Value};
use std::collections::{BTreeMap, BTreeSet, HashMap};
use std::sync::OnceLock;

type R<T> = Result<T, String>;

/// `hardware/np_socket_map_v1.json` is the layout of hardware version 1, and version N is `hardware/np_socket_map_v<N>.json`. A later version adds its own file and a line here;
/// the core is the only reader, and every app asks it (`layouts`), so there is one copy.
const LAYOUT_FILES: [(u32, &str); 1] = [(1, include_str!("../../../hardware/np_socket_map_v1.json"))];

fn layouts_table() -> &'static BTreeMap<u32, Vec<Value>> {
    static T: OnceLock<BTreeMap<u32, Vec<Value>>> = OnceLock::new();
    T.get_or_init(|| {
        LAYOUT_FILES
            .iter()
            .map(|(v, text)| {
                let doc: Value = serde_json::from_str(text).expect("the layout file is JSON");
                let sockets = doc["sockets"]
                    .as_array()
                    .expect("a layout file has sockets")
                    .iter()
                    .map(|s| json!({ "id": s["id"], "xMm": s["xMm"], "yMm": s["yMm"], "zMm": s["zMm"] }))
                    .collect();
                (*v, sockets)
            })
            .collect()
    })
}

fn layout_ids(version: u32) -> Option<BTreeSet<u64>> {
    layouts_table().get(&version).map(|s| s.iter().filter_map(|x| x["id"].as_u64()).collect())
}

// ── Entries and families ────────────────────────────────────────────────────────────────────────

fn entries(req: &Value) -> R<&Vec<Value>> {
    req["entries"].as_array().ok_or_else(|| "entries must be an array".to_string())
}

fn id_of(e: &Value) -> &str {
    e["id"].as_str().unwrap_or("")
}

/// The key of the family an entry belongs to: its family id, or its own id when it has none.
fn family_of(e: &Value) -> &str {
    e["familyId"].as_str().filter(|s| !s.is_empty()).unwrap_or_else(|| id_of(e))
}

fn members<'a>(es: &'a [Value], key: &str) -> Vec<&'a Value> {
    es.iter().filter(|e| family_of(e) == key).collect()
}

fn family_used(es: &[Value], key: &str) -> bool {
    members(es, key).iter().any(|e| e["used"] == true)
}

fn find<'a>(es: &'a [Value], id: &str) -> Option<&'a Value> {
    es.iter().find(|e| id_of(e) == id)
}

fn versions_of(e: &Value) -> Vec<u64> {
    e["hardwareVersions"].as_array().into_iter().flatten().filter_map(Value::as_u64).collect()
}

/// `major.minor` as a sortable pair; anything unreadable sorts lowest.
fn version_key(e: &Value) -> (u64, u64) {
    let s = e["version"].as_str().unwrap_or("");
    let mut it = s.split('.');
    let a = it.next().and_then(|x| x.parse().ok()).unwrap_or(0);
    let b = it.next().and_then(|x| x.parse().ok()).unwrap_or(0);
    (a, b)
}

// ── Operations ──────────────────────────────────────────────────────────────────────────────────

/// `SWR-PL-02/03`, `SWR-FM-03`: a save to an entry of a used family is refused and offers a clone of the whole family;
/// a save to an unused one, or to an entry the library does not hold yet, is allowed.
fn save_check(req: &Value) -> R<Value> {
    let es = entries(req)?;
    let id = req["id"].as_str().ok_or("id is required")?;
    let Some(e) = find(es, id) else { return Ok(json!({ "allowed": true })) };
    let key = family_of(e);
    if family_used(es, key) {
        let ids: Vec<&str> = members(es, key).iter().map(|m| id_of(m)).collect();
        return Ok(json!({ "allowed": false, "reason": "family_used", "offer": "clone_family", "familyId": key, "members": ids }));
    }
    Ok(json!({ "allowed": true }))
}

/// `SWR-FM-05`: a family with a used variant cannot be deleted and can be archived. An unused one can be deleted.
fn delete_check(req: &Value) -> R<Value> {
    let es = entries(req)?;
    let id = req["id"].as_str().ok_or("id is required")?;
    let Some(e) = find(es, id) else { return Ok(json!({ "allowed": true })) };
    if family_used(es, family_of(e)) {
        return Ok(json!({ "allowed": false, "reason": "family_used", "alternative": "archive" }));
    }
    Ok(json!({ "allowed": true }))
}

/// `SWR-FM-03`: the clone of a family is a new family from the moment it is made. It holds a copy of every variant
/// (the caller copies the definitions and gives each the new id and the new family id), none of them used, and records the
/// family it came from for provenance only. `newIds` must supply one id per member, in the order returned.
fn clone_family(req: &Value) -> R<Value> {
    let es = entries(req)?;
    let id = req["id"].as_str().ok_or("id is required")?;
    let e = find(es, id).ok_or_else(|| format!("no entry '{id}'"))?;
    let key = family_of(e);
    let new_family = req["newFamilyId"].as_str().filter(|s| !s.is_empty()).ok_or("newFamilyId is required")?;
    if new_family == key {
        return Err("the clone's family id must be new".into());
    }
    let new_ids: Vec<&str> = req["newIds"].as_array().ok_or("newIds must be an array")?.iter().filter_map(Value::as_str).collect();
    let ms = members(es, key);
    if new_ids.len() != ms.len() {
        return Err(format!("the family has {} variant(s) and {} new id(s) were given", ms.len(), new_ids.len()));
    }
    let mut seen = BTreeSet::new();
    for n in &new_ids {
        if find(es, n).is_some() || !seen.insert(*n) {
            return Err(format!("new id '{n}' is not unique"));
        }
    }
    let clones: Vec<Value> = ms
        .iter()
        .zip(new_ids)
        .map(|(m, n)| json!({ "sourceId": id_of(m), "newId": n, "familyId": new_family, "used": false, "clonedFromFamily": key }))
        .collect();
    Ok(json!({ "clones": clones }))
}

/// `SWR-FM-06`: a variant may be added to a used family, only for a hardware version it has no variant for.
fn add_variant_check(req: &Value) -> R<Value> {
    let es = entries(req)?;
    let key = req["familyId"].as_str().ok_or("familyId is required")?;
    let v = req["hardwareVersion"].as_u64().ok_or("hardwareVersion is required")?;
    let ms = members(es, key);
    if ms.is_empty() {
        return Err(format!("no family '{key}'"));
    }
    if ms.iter().any(|m| versions_of(m).contains(&v)) {
        return Ok(json!({ "allowed": false, "reason": "variant_exists" }));
    }
    // Immutable from creation when the family is used: the screen shows this before the save.
    Ok(json!({ "allowed": true, "immutableFromCreation": family_used(es, key) }))
}

/// `SWR-HV-04`: the variants of a family for the helmet's hardware version, latest first. None: the person decides
/// whether to create one.
fn variant_for(req: &Value) -> R<Value> {
    let es = entries(req)?;
    let key = req["familyId"].as_str().ok_or("familyId is required")?;
    let v = req["helmetVersion"].as_u64().ok_or("helmetVersion is required")?;
    let mut hits: Vec<&Value> = members(es, key).into_iter().filter(|m| versions_of(m).contains(&v)).collect();
    hits.sort_by(|a, b| version_key(b).cmp(&version_key(a)));
    let ids: Vec<&str> = hits.iter().map(|m| id_of(m)).collect();
    Ok(json!({ "variants": ids, "offerCreate": ids.is_empty() }))
}

/// The layouts a protocol can be sent to: every layout in the table on which each named zone has a socket list and
/// each socket the operator chose exists.
fn supported_versions(req: &Value) -> R<Value> {
    let by_v = zones_by_version(&req["zonesByVersion"])?;
    let chosen: Vec<u64> = req["clinicianSockets"].as_array().into_iter().flatten().filter_map(Value::as_u64).collect();
    let mut out = Vec::new();
    for v in layouts_table().keys() {
        let ids = layout_ids(*v).unwrap_or_default();
        if identity::zones_without_version_list(&req["def"], *v, &by_v).is_empty() && chosen.iter().all(|s| ids.contains(s)) {
            out.push(*v);
        }
    }
    Ok(json!({ "versions": out }))
}

fn zones_by_version(v: &Value) -> R<HashMap<String, HashMap<u32, Vec<u32>>>> {
    let mut all = HashMap::new();
    let Some(obj) = v.as_object() else { return Ok(all) };
    for (name, lists) in obj {
        let mut one = HashMap::new();
        for (ver, ids) in lists.as_object().ok_or("zonesByVersion entries must be objects")? {
            let ver: u32 = ver.parse().map_err(|_| format!("zonesByVersion[{name}]: '{ver}' is not a hardware version"))?;
            let ids = ids.as_array().ok_or("a socket list must be an array")?.iter().filter_map(|n| n.as_u64().and_then(|x| u32::try_from(x).ok())).collect();
            one.insert(ver, ids);
        }
        all.insert(name.clone(), one);
    }
    Ok(all)
}

/// `SWR-HV-04` (H4a): how two layouts overlap. A socket id in both is `both`; one only the first has is `onlyA`. The
/// screen draws both with the positions `layouts` gives.
fn layout_diff(req: &Value) -> R<Value> {
    let a = req["a"].as_u64().and_then(|x| u32::try_from(x).ok()).ok_or("a is required")?;
    let b = req["b"].as_u64().and_then(|x| u32::try_from(x).ok()).ok_or("b is required")?;
    let ia = layout_ids(a).ok_or_else(|| format!("no layout for hardware version {a}"))?;
    let ib = layout_ids(b).ok_or_else(|| format!("no layout for hardware version {b}"))?;
    Ok(json!({
        "both": ia.intersection(&ib).collect::<Vec<_>>(),
        "onlyA": ia.difference(&ib).collect::<Vec<_>>(),
        "onlyB": ib.difference(&ia).collect::<Vec<_>>(),
    }))
}

fn layouts(_: &Value) -> R<Value> {
    let m: Map<String, Value> = layouts_table().iter().map(|(v, s)| (v.to_string(), json!({ "sockets": s }))).collect();
    Ok(Value::Object(m))
}

/// What an upload meets before any byte is sent. Hardware version first (the protocol cannot run on this helmet at all),
/// then the unmodified clone (`SWR-PL-06`). Each refusal is a local decision: nothing is sent and nothing is marked used.
/// `protocolVersions` is `supported_versions`' answer; `sourceHash` is the clone's source's, null when the protocol is not a clone.
fn upload_gate(req: &Value) -> R<Value> {
    // `SWR-PL-01`: only a stored protocol is uploaded, and it is identified by its content hash. `libraryHashes` is the
    // content hash of every protocol the library holds and is required (fail-closed: a caller that does not say is an
    // error, never an allow). A hash the library does not hold is refused first, since nothing stored can be checked
    // against a helmet.
    let hash = req["contentHash"].as_str().ok_or("contentHash is required")?;
    let stored = req["libraryHashes"].as_array().ok_or("libraryHashes is required")?;
    if !stored.iter().any(|h| h.as_str() == Some(hash)) {
        return Ok(json!({ "decision": "refuse", "reason": "not_in_library", "markUsed": false }));
    }
    let helmet = req["helmetVersion"].as_u64().ok_or("helmetVersion is required")?;
    let versions: Vec<u64> = req["protocolVersions"].as_array().ok_or("protocolVersions must be an array")?.iter().filter_map(Value::as_u64).collect();
    if !versions.contains(&helmet) {
        let diffs: Vec<Value> = versions
            .iter()
            .map(|pv| {
                let d = layout_diff(&json!({ "a": pv, "b": helmet })).unwrap_or(Value::Null);
                json!({ "protocolVersion": pv, "diff": d })
            })
            .collect();
        return Ok(json!({ "decision": "refuse", "reason": "hardware_mismatch", "helmetVersion": helmet,
                          "protocolVersions": versions, "layoutDiffs": diffs, "markUsed": false }));
    }
    if req["sourceHash"].as_str() == Some(hash) {
        return Ok(json!({ "decision": "refuse", "reason": "unmodified_clone",
                          "outcomes": ["upload_source", "edit_clone", "cancel"], "markUsed": false }));
    }
    Ok(json!({ "decision": "allow" }))
}

/// `SWR-UP-02`: the three outcomes of an upload that was sent, and what each marks. `helmetStatus` is the hub's
/// `UPLOAD_CHECK` verdict: `accepted`, `refused`, or absent when it never answered. A refusal the helmet gives for a
/// hardware version, an unmodified clone or a tier is not a failed upload and marks nothing (`helmetRefusal`).
fn upload_result(req: &Value) -> R<Value> {
    if req["refusedBeforeSend"] == true {
        return Ok(json!({ "outcome": "not_sent", "markUsed": false }));
    }
    let sent = req["sentHash"].as_str().ok_or("sentHash is required")?;
    let status = req["helmetStatus"].as_str();
    let hash = req["helmetHash"].as_str();
    if status == Some("refused") {
        if let Some(why) = req["helmetRefusal"].as_str() {
            if matches!(why, "hardware_version" | "unmodified_clone" | "tier") {
                return Ok(json!({ "outcome": "not_a_failed_upload", "markUsed": false, "reason": why }));
            }
        }
        return Ok(json!({ "outcome": "confirmed_failed", "markUsed": false }));
    }
    match (status, hash) {
        (Some("accepted"), Some(h)) if h == sent => Ok(json!({ "outcome": "confirmed", "markUsed": true })),
        (_, Some(h)) if h != sent => Ok(json!({ "outcome": "confirmed_failed", "markUsed": false })),
        // No reply, a dead link, a timeout, a verdict still pending: the helmet may hold it.
        _ => Ok(json!({ "outcome": "unknown", "markUsed": true })),
    }
}

/// The helmet's `np_hub_status_t` refusal reasons that `np_runner_load()` can give, as a positive number
/// (`firmware/hub_control/include/np_hub_types.h`): the one place the apps read them from.
const REASON_TIER_F4: u64 = 19;
const REASON_TIER_UNVERIFIED: u64 = 20;
const REASON_HW_VERSION_MISMATCH: u64 = 27;
const REASON_HW_VERSION_UNVERIFIED: u64 = 28;
/// `NP_HUB_ERR_NO_LAYOUT` (REQ-FWHUB-64): the hub holds no socket layout for this helmet's hardware version. Not a tier or
/// hardware-version refusal of the protocol and not "retry": it has no refusal kind and is not `notReady`, and it has a cause
/// of its own, `no_layout`, so a screen can say so (`PROTOCOL_MENU_REFUSED_NO_LAYOUT`).
const REASON_NO_LAYOUT: u64 = 29;
/// `NP_HUB_ERR_PHOTIC_ZONE` (REQ-FWHUB-66, `OI-FWHUB-29`): the protocol drives the goggles photically at 1 to 65 Hz, or alternates
/// them for EMDR at a flash rate across the field in that range (REQ-FWHUB-65 (b), `OI-FWHUB-41`), which the helmet refuses until
/// its Oz detector exists. The author can change the frequency or the cadence, so it has a cause of its own, `photic_zone`.
const REASON_PHOTIC_ZONE: u64 = 30;
/// `NP_HUB_ERR_BAD_ADDRESS` (REQ-FWHUB-64): the protocol names a socket this helmet does not have. It was reason 2 (`malformed`); the
/// author can make the protocol again for this helmet, so it has a cause of its own, `bad_address`.
const REASON_BAD_ADDRESS: u64 = 31;
/// `NP_HUB_ERR_OUTSIDE_LIMIT` (REQ-FWHUB-78 (g), `OI-FWHUB-35` (a)): a command in the protocol holds a value outside a limit the helmet's
/// drivers hold. It was reason 2 (`malformed`); the author can change the value, so it has a cause of its own, `outside_limit`
/// (`PROTOCOL_MENU_REFUSED_OUTSIDE_LIMIT`). The compiler refuses the same values before signing (`REQ-NPPS-33` (e)), so a
/// descriptor this core made does not meet it.
const REASON_OUTSIDE_LIMIT: u64 = 40;
/// `NP_HUB_ERR_CVNS_BLOCK_TOO_SHORT` and `NP_HUB_ERR_CVNS_BLOCK_TOO_LONG` (REQ-FWHUB-78 (k)): a cervical VNS block the helmet's
/// library cannot represent, no longer than its ramp-up plus ramp-down, or longer than its 16-bit seconds field. Structural
/// checks, not limits; the author can change the block's length, so each has a cause of its own.
const REASON_CVNS_BLOCK_TOO_SHORT: u64 = 41;
const REASON_CVNS_BLOCK_TOO_LONG: u64 = 42;
/// `NP_HUB_ERR_SERIAL_UNKNOWN` (REQ-FWHUB-90 (b), (c), `OI-PRIV-31` (NP-PRIV-ANALYSIS-004); the principal, 2026-11-24): the helmet
/// cannot read its own device serial, or reads it as all zero, so it cannot show a protocol was signed for it. Not `wrong_device`:
/// the protocol is not known to be for another helmet, and sending it again from a reconnected app does not help.
const REASON_SERIAL_UNKNOWN: u64 = 44;
/// `NP_HUB_ERR_CHALLENGE` (REQ-FWHUB-97 (d), `OI-PRIV-31` (NP-PRIV-ANALYSIS-004); the principal, 2026-11-23, option A): the protocol does
/// not carry the one-time upload challenge the helmet issued for this upload: a copy sent again, or one signed before the last
/// upload. Not `signature` or `damaged`: the bytes are intact and signed, and the fix is to send it again from the app, which reads
/// a fresh challenge and signs the protocol afresh.
const REASON_CHALLENGE: u64 = 45;
/// The factory-reset blob's refusals (REQ-FWHUB-102, `NP-FW-HUB-001` §4.7.4; `OI-PRIV-27` (NP-PRIV-ANALYSIS-004)). They reach the owner's
/// app on the same upload-check frame as a descriptor's verdict. Each erased nothing, and each has a cause of its own because the
/// owner does something different next: connect over Bluetooth (46); reset from the app paired as the owner (47); read the list of
/// profiles again (48); export the selected profiles again on this link (49).
const REASON_TRANSPORT_REFUSED: u64 = 46;
const REASON_UNKNOWN_SIGNER: u64 = 47;
const REASON_PROFILE_SET: u64 = 48;
const REASON_EXPORT_UNCONFIRMED: u64 = 49;
/// `NP_HUB_ERR_IRLT_NOT_CLEARED` (REQ-FWHUB-22 (b); the user, 2026-12-04): the protocol asks the goggles for Invisible Retinal Light
/// Therapy while the helmet's firmware has it switched off, until the regulatory opinion clears it. The author can remove the IRLT
/// setting, so it has a cause of its own, `irlt_not_cleared` (`PROTOCOL_MENU_REFUSED_IRLT_NOT_CLEARED`).
const REASON_IRLT_NOT_CLEARED: u64 = 50;
/// `NP_HUB_ERR_HW_PROFILE_MISMATCH` (REQ-FWHUB-106; the principal, 2026-12-09): a tDCS command carries a pad area other than the
/// helmet's hardware profile's, so the app compiled against another copy of the profile than the helmet's software holds. Nothing
/// in the protocol fixes it (the area is not a protocol field); updating the app and the helmet does, so it has a cause of its own,
/// `hw_profile_mismatch` (`PROTOCOL_MENU_REFUSED_HW_PROFILE_MISMATCH`).
const REASON_HW_PROFILE_MISMATCH: u64 = 51;
/// `NP_HUB_ERR_NO_SESSION_ID` (REQ-FWHUB-124; `OI-PRIV-41` point 10 (NP-PRIV-ANALYSIS-004), the principal, 2026-12-12): the helmet
/// could not draw the random ID that names a session's record, so it refuses the protocol and every later one until it restarts.
/// Nothing in the protocol fixes it and sending it again does not help; restarting the helmet does, so it has a cause of its own,
/// `no_session_id` (`PROTOCOL_MENU_REFUSED_NO_SESSION_ID`).
const REASON_NO_SESSION_ID: u64 = 53;
/// `NP_HUB_ERR_IMAGE_BELOW_FLOOR` (REQ-SW02-24 (g); `OI-PRIV-32` (NP-PRIV-ANALYSIS-004), the principal, 2026-12-20, Q2.2 (b) of
/// `docs/human-input/oi-priv-32-normal-boot-floor.md`): the helmet's bootloader could start only an image older than the rollback
/// floor, so the helmet runs no session until a current image is installed. Nothing in the protocol fixes it, and restarting does
/// not either; updating the helmet's software does, so it has a cause of its own, `image_below_floor`
/// (`PROTOCOL_MENU_REFUSED_IMAGE_BELOW_FLOOR`).
const REASON_IMAGE_BELOW_FLOOR: u64 = 58;
/// `NP_HUB_ERR_IMAGE_TRIAL_FAILED` (REQ-SW02-24 (h); the principal, 2026-12-21): the helmet runs an update whose trial failed,
/// because no other version of its software would start, and runs no session on it. Updating the helmet's software is what
/// helps, so it has a cause of its own, `image_trial_failed` (`PROTOCOL_MENU_REFUSED_IMAGE_TRIAL_FAILED`).
const REASON_IMAGE_TRIAL_FAILED: u64 = 59;
/// `NP_HUB_ERR_CMD_TOO_MANY`: more commands than the helmet can hold. The author can shorten the protocol or split it, so it has a
/// cause of its own, `too_many_commands`, and no longer shares `malformed` with a descriptor the app built wrongly.
const REASON_CMD_TOO_MANY: u64 = 8;

/// `SWR-UP-02`, `SWR-HV-08`, `REQ-UPG-01`: what an upload report means to a person, decided once for every app. The request is
/// the helmet's last `UPLOAD_CHECK` report as the apps hold it, `{"status": "accepted"|"refused"|absent, "reason": n|absent,
/// "helmetHash": h|absent}`, and, when the screen is about the upload whose bytes hash to `sentHash`, that hash.
///
/// * `refusalKind` is the library's `helmetRefusal` for `uploadResult`: `tier` (19, 20) or `hardware_version` (27, 28) for a
///   refusal, else null. A refusal for any other reason is a failed upload.
/// * `notReady` is true for a refusal only because the helmet had not yet heard its tier or hardware version from the safety
///   MCU (20, 28): it checked nothing, and sending the same protocol again can succeed.
/// * `cause` is what a screen says, grouped by what the person can do next. With `sentHash`, a final report (accepted or
///   refused) for other bytes is `unmatched` whatever it said: it tells nothing about this upload. No answer is null.
///   An accepted upload has no cause. A tier refusal never names a purchase (`NP-PWRSRC-001` §6.3).
fn helmet_cause(req: &Value) -> R<Value> {
    let refused = req["status"].as_str() == Some("refused");
    let reason = if refused { req["reason"].as_u64() } else { None };
    let kind = match reason {
        Some(REASON_TIER_F4 | REASON_TIER_UNVERIFIED) => Some("tier"),
        Some(REASON_HW_VERSION_MISMATCH | REASON_HW_VERSION_UNVERIFIED) => Some("hardware_version"),
        _ => None,
    };
    let not_ready = matches!(reason, Some(REASON_TIER_UNVERIFIED | REASON_HW_VERSION_UNVERIFIED));
    let refusal_cause = reason.map(|r| match r {
        REASON_TIER_F4 => "tier",
        REASON_HW_VERSION_MISMATCH => "hardware_version",
        REASON_TIER_UNVERIFIED | REASON_HW_VERSION_UNVERIFIED => "not_ready",
        6 => "signature",       // NP_HUB_ERR_BAD_SIGNATURE
        7 => "wrong_device",    // NP_HUB_ERR_WRONG_DEVICE
        REASON_SERIAL_UNKNOWN => "serial_unknown", // NP_HUB_ERR_SERIAL_UNKNOWN: this helmet does not know which helmet it is
        REASON_CHALLENGE => "challenge", // NP_HUB_ERR_CHALLENGE: not signed for this upload (a copy sent again, or out of date)
        REASON_TRANSPORT_REFUSED => "transport_refused", // NP_HUB_ERR_TRANSPORT_REFUSED: a reset over anything but encrypted BLE
        REASON_UNKNOWN_SIGNER => "unknown_signer",       // NP_HUB_ERR_UNKNOWN_SIGNER: a reset not signed by the owner's paired key
        REASON_PROFILE_SET => "profile_set",             // NP_HUB_ERR_PROFILE_SET: the reset's list is not the helmet's profiles
        REASON_EXPORT_UNCONFIRMED => "export_unconfirmed", // NP_HUB_ERR_EXPORT_UNCONFIRMED: an export the hub did not send on this link
        5 => "format_version",  // NP_HUB_ERR_BAD_VERSION
        4 => "damaged",         // NP_HUB_ERR_BAD_MAGIC (or shorter than a header and signature)
        2 | 9 => "malformed",   // INVALID_ARG, PARAMS_TOO_LONG: a descriptor the app built wrongly
        REASON_CMD_TOO_MANY => "too_many_commands", // NP_HUB_ERR_CMD_TOO_MANY: more steps than the helmet holds
        REASON_PHOTIC_ZONE => "photic_zone",   // NP_HUB_ERR_PHOTIC_ZONE
        REASON_IRLT_NOT_CLEARED => "irlt_not_cleared", // NP_HUB_ERR_IRLT_NOT_CLEARED: IRLT is switched off in this helmet's firmware
        REASON_BAD_ADDRESS => "bad_address",   // NP_HUB_ERR_BAD_ADDRESS
        REASON_OUTSIDE_LIMIT => "outside_limit", // NP_HUB_ERR_OUTSIDE_LIMIT
        REASON_CVNS_BLOCK_TOO_SHORT => "cervical_block_too_short", // NP_HUB_ERR_CVNS_BLOCK_TOO_SHORT
        REASON_CVNS_BLOCK_TOO_LONG => "cervical_block_too_long",   // NP_HUB_ERR_CVNS_BLOCK_TOO_LONG
        13 => "session_active", // NP_HUB_ERR_SESSION_ACTIVE
        25 => "boot_refused",   // NP_HUB_ERR_BOOT_REFUSED
        REASON_NO_LAYOUT => "no_layout", // NP_HUB_ERR_NO_LAYOUT: the helmet does not know its own hardware version's sockets
        REASON_HW_PROFILE_MISMATCH => "hw_profile_mismatch", // NP_HUB_ERR_HW_PROFILE_MISMATCH: app and helmet hold different profiles
        REASON_NO_SESSION_ID => "no_session_id", // NP_HUB_ERR_NO_SESSION_ID: no session until the helmet restarts
        REASON_IMAGE_BELOW_FLOOR => "image_below_floor", // NP_HUB_ERR_IMAGE_BELOW_FLOOR: no session until its software is updated
        REASON_IMAGE_TRIAL_FAILED => "image_trial_failed", // NP_HUB_ERR_IMAGE_TRIAL_FAILED: the last-resort image; update the helmet
        _ => "other",
    });
    let final_report = matches!(req["status"].as_str(), Some("accepted" | "refused"));
    let cause = match req["sentHash"].as_str() {
        None => refusal_cause,
        Some(_) if !final_report => None,
        Some(sent) => match req["helmetHash"].as_str() {
            None => None,
            Some(h) if h != sent => Some("unmatched"),
            Some(_) => refusal_cause,
        },
    };
    Ok(json!({ "refusalKind": kind, "notReady": not_ready, "cause": cause }))
}

/// `SWR-WO-03`: an import merges the used flag by OR. A protocol that arrives used is used; one that arrives unused but
/// whose content hash is already used locally stays used; an import never clears the flag.
fn merge_import(req: &Value) -> R<Value> {
    let local: BTreeSet<&str> = req["usedHashes"].as_array().into_iter().flatten().filter_map(Value::as_str).collect();
    let incoming = req["incoming"].as_array().ok_or("incoming must be an array")?;
    let out: Vec<Value> = incoming
        .iter()
        .map(|e| {
            let hash_used = e["hash"].as_str().is_some_and(|h| local.contains(h));
            json!({ "id": id_of(e), "used": e["used"] == true || hash_used })
        })
        .collect();
    Ok(json!({ "entries": out }))
}

/// `SWR-WO-01`, `SWR-FM-05`: the set offered for use is the owner's, and archiving a family removes it from the offer
/// without losing a variant.
fn offered(req: &Value) -> R<Value> {
    let es = entries(req)?;
    let archived: BTreeSet<&str> = req["archivedFamilies"].as_array().into_iter().flatten().filter_map(Value::as_str).collect();
    let ids: Vec<&str> = es.iter().filter(|e| !archived.contains(family_of(e))).map(id_of).collect();
    Ok(json!({ "offered": ids }))
}

/// `SWR-WO-02`: the stored used flag is the family id and the bit, nothing else: no device, user, clinic, place, count
/// or time. Presence of the record is the bit, and it is never cleared. `valid` checks a stored record has no other field.
fn used_record(req: &Value) -> R<Value> {
    if let Some(rec) = req.get("check") {
        let ok = rec.as_object().is_some_and(|o| o.len() == 1 && o.get("familyId").is_some_and(Value::is_string));
        return Ok(json!({ "valid": ok }));
    }
    let key = req["familyId"].as_str().filter(|s| !s.is_empty()).ok_or("familyId is required")?;
    Ok(json!({ "record": { "familyId": key } }))
}

/// The keys that belong to a variant, not to the family's intent: where the light goes on a given layout
/// (`SWR-FM-04`). Everything else in a definition is intent: frequency, duty, irradiance, wavelength, durations, ordering.
const VARIANT_SPECIFIC: [&str; 4] = ["zones", "zoneRefs", "sockets", "customSockets"];

fn diff_into(path: &mut Vec<Value>, old: &Value, new: &Value, out: &mut Vec<Value>) {
    match (old, new) {
        (Value::Object(a), Value::Object(b)) => {
            let keys: BTreeSet<&String> = a.keys().chain(b.keys()).collect();
            for k in keys {
                if VARIANT_SPECIFIC.contains(&k.as_str()) {
                    continue;
                }
                path.push(json!(k));
                diff_into(path, a.get(k).unwrap_or(&Value::Null), b.get(k).unwrap_or(&Value::Null), out);
                path.pop();
            }
        }
        (Value::Array(a), Value::Array(b)) if a.len() == b.len() => {
            for (i, (x, y)) in a.iter().zip(b).enumerate() {
                // Modalities are matched by position, and only when the type is the same there.
                if x["type"].is_string() && x["type"] != y["type"] {
                    continue;
                }
                path.push(json!(i));
                diff_into(path, x, y, out);
                path.pop();
            }
        }
        _ => {
            if old != new {
                out.push(json!({ "path": path.clone(), "from": old, "to": new }));
            }
        }
    }
}

fn get_path<'a>(v: &'a Value, path: &[Value]) -> Option<&'a Value> {
    let mut cur = v;
    for p in path {
        cur = match p {
            Value::String(k) => cur.get(k)?,
            Value::Number(n) => cur.get(n.as_u64()? as usize)?,
            _ => return None,
        };
    }
    Some(cur)
}

fn set_path(v: &mut Value, path: &[Value], to: &Value) -> bool {
    let Some((last, head)) = path.split_last() else { return false };
    let mut cur = v;
    for p in head {
        let next = match p {
            Value::String(k) => cur.get_mut(k),
            Value::Number(n) => n.as_u64().and_then(|i| cur.get_mut(i as usize)),
            _ => None,
        };
        match next {
            Some(n) => cur = n,
            None => return false,
        }
    }
    match last {
        Value::String(k) => cur.as_object_mut().map(|o| o.insert(k.clone(), to.clone())).is_some(),
        Value::Number(n) => match (n.as_u64(), cur.as_array_mut()) {
            (Some(i), Some(a)) if (i as usize) < a.len() => {
                a[i as usize] = to.clone();
                true
            }
            _ => false,
        },
        _ => false,
    }
}

/// `SWR-FM-04`: an edit to a variant of an editable family is offered to the other variants, per variant and per
/// field, showing what would change in each. Intent fields are offered; sockets and zone references stay with the variant.
/// A sibling on the other side of the line between an owner's protocols and a user's private ones (`scope`) is never offered.
/// A change of structure (a modality added, removed or of another type at its position) is not offered.
fn propagation_offer(req: &Value) -> R<Value> {
    let source_scope = req["scope"].as_str().unwrap_or("owner");
    let mut changes = Vec::new();
    diff_into(&mut Vec::new(), &req["old"], &req["new"], &mut changes);
    let siblings = req["siblings"].as_array().ok_or("siblings must be an array")?;
    let mut out = Vec::new();
    for s in siblings {
        if s["scope"].as_str().unwrap_or("owner") != source_scope {
            continue;
        }
        let offers: Vec<Value> = changes
            .iter()
            .filter_map(|c| {
                let path = c["path"].as_array()?;
                let current = get_path(&s["def"], path)?;
                if current == &c["to"] {
                    return None; // already the same: nothing to offer
                }
                Some(json!({ "path": path, "from": current, "to": c["to"] }))
            })
            .collect();
        if !offers.is_empty() {
            out.push(json!({ "id": id_of(s), "changes": offers }));
        }
    }
    Ok(json!({ "offers": out }))
}

/// Apply the changes the editor accepted to a sibling's definition. A path that does not exist there is refused, not created.
fn apply_changes(req: &Value) -> R<Value> {
    let mut def = req["def"].clone();
    for c in req["changes"].as_array().ok_or("changes must be an array")? {
        let path = c["path"].as_array().ok_or("a change needs a path")?;
        if path.iter().any(|p| p.as_str().is_some_and(|k| VARIANT_SPECIFIC.contains(&k))) {
            return Err("a socket or zone reference is never propagated".into());
        }
        if !set_path(&mut def, path, &c["to"]) {
            return Err("a change names a field the variant does not have".into());
        }
    }
    Ok(json!({ "def": def }))
}

/// `SWR-FM-07`: the creation of a variant is automated by mapping a source variant onto the target layout. There is
/// one layout, so there is nothing to map and the answer says so; the mapping is built when a second version exists.
fn map_variant(req: &Value) -> R<Value> {
    let from = req["sourceVersion"].as_u64().and_then(|x| u32::try_from(x).ok()).ok_or("sourceVersion is required")?;
    let to = req["targetVersion"].as_u64().and_then(|x| u32::try_from(x).ok()).ok_or("targetVersion is required")?;
    if from == to || layouts_table().len() < 2 {
        return Ok(json!({ "status": "nothing_to_map", "changes": [] }));
    }
    if !layouts_table().contains_key(&to) {
        return Err(format!("no layout for hardware version {to}"));
    }
    Ok(json!({ "status": "not_supported" }))
}

// ── Families, releases and variants (`SWR-FM-01`, `SWR-FM-02`) ──────────────────────────────────────

/// `SWR-FM-02` part b: a release is `major.minor`, both whole numbers written in digits and nothing else
/// (`NP-NPPS-REF-001` §3). Anything else is not a release: it is reported, never guessed at.
fn release_of(e: &Value) -> Option<(u64, u64)> {
    let (a, b) = e["version"].as_str()?.split_once('.')?;
    let whole = |x: &str| if !x.is_empty() && x.bytes().all(|c| c.is_ascii_digit()) { x.parse::<u64>().ok() } else { None };
    Some((whole(a)?, whole(b)?))
}

/// Every content hash an entry summary carries: `hashes` (`{"1": "…", "2": "…"}`, one per hardware version) and `hash`.
fn hashes_of(e: &Value) -> BTreeSet<&str> {
    let mut h: BTreeSet<&str> = e["hashes"].as_object().into_iter().flatten().filter_map(|(_, v)| v.as_str()).collect();
    h.extend(e["hash"].as_str());
    h
}

/// The content hash of an entry's variant for one hardware version: its `hashes` entry for that version, else `hash`
/// when the entry supports that version alone. Null when the caller gave none.
fn variant_hash(e: &Value, version: u64) -> Value {
    if let Some(h) = e["hashes"].get(version.to_string()).filter(|h| h.is_string()) {
        return h.clone();
    }
    if versions_of(e) == [version] && e["hash"].is_string() {
        return e["hash"].clone();
    }
    Value::Null
}

/// `SWR-FM-02`: one family as its releases, latest first, and each release as its variants, one for each hardware
/// version, in version order. A variant is `{hardwareVersion, id, hash}`: the entry that supplies the content for that
/// version, and that content's own hash. The family id is the only link between variants: nothing in a variant names
/// another, so a change to one changes that variant's node and no other. Two entries of one release that both supply a
/// hardware version are a `conflict` and neither is listed as the variant, because the core never picks one silently.
/// An entry whose `version` is not `major.minor` is in no release and is listed under `unreleased`.
fn family_tree(req: &Value) -> R<Value> {
    let es = entries(req)?;
    let key = req["familyId"].as_str().filter(|s| !s.is_empty()).ok_or("familyId is required")?;
    let ms = members(es, key);
    if ms.is_empty() {
        return Err(format!("no family '{key}'"));
    }
    let mut releases: BTreeMap<(u64, u64), BTreeMap<u64, Vec<&Value>>> = BTreeMap::new();
    let mut unreleased = Vec::new();
    for m in &ms {
        match release_of(m) {
            Some(r) => {
                let by_hw = releases.entry(r).or_default();
                for v in versions_of(m).into_iter().collect::<BTreeSet<u64>>() {
                    by_hw.entry(v).or_default().push(m);
                }
            }
            None => unreleased.push(id_of(m)),
        }
    }
    let mut out = Vec::new();
    let mut conflicts = Vec::new();
    for ((major, minor), by_hw) in releases.iter().rev() {
        let version = format!("{major}.{minor}");
        let mut variants = Vec::new();
        for (hw, holders) in by_hw {
            if let [one] = holders.as_slice() {
                variants.push(json!({ "hardwareVersion": hw, "id": id_of(one), "hash": variant_hash(one, *hw) }));
            } else {
                let ids: Vec<&str> = holders.iter().map(|h| id_of(h)).collect();
                conflicts.push(json!({ "version": version, "hardwareVersion": hw, "ids": ids }));
            }
        }
        out.push(json!({ "version": version, "major": major, "minor": minor, "variants": variants }));
    }
    Ok(json!({ "familyId": key, "releases": out, "unreleased": unreleased, "conflicts": conflicts }))
}

/// `SWR-FM-01`: an import merges by family id. An arriving entry whose family id the library already holds joins that
/// family (`existing`); any other id is a family the library did not have (`new`). The id is taken as it arrives and is
/// never rewritten, so it is stable across an export and an import. `sameContentAs` names the local members of that
/// family whose content hash equals an arriving one: identical compiled content is the same version (`SWR-HV-01`), so
/// the library can see it already holds it. An arriving entry with no family id is a family of one, keyed by its own id.
/// What the library then stores is its own; this decides only which family each arriving entry belongs to.
fn import_families(req: &Value) -> R<Value> {
    let es = entries(req)?;
    let incoming = req["incoming"].as_array().ok_or("incoming must be an array")?;
    let out: Vec<Value> = incoming
        .iter()
        .map(|e| {
            let key = family_of(e);
            let ms = members(es, key);
            let arriving = hashes_of(e);
            let same: Vec<&str> = ms.iter().filter(|m| !arriving.is_disjoint(&hashes_of(m))).map(|m| id_of(m)).collect();
            json!({ "id": id_of(e), "familyId": key, "family": if ms.is_empty() { "new" } else { "existing" }, "sameContentAs": same })
        })
        .collect();
    Ok(json!({ "entries": out }))
}

/// One entry point for every binding: `{"op": "...", ...}` in, JSON out. A binding does marshalling and nothing else.
pub fn library_json(request: &str) -> R<String> {
    let req: Value = serde_json::from_str(request).map_err(|e| format!("library request is not JSON: {e}"))?;
    let op = req["op"].as_str().ok_or("op is required")?;
    let out = match op {
        "saveCheck" => save_check(&req)?,
        "deleteCheck" => delete_check(&req)?,
        "cloneFamily" => clone_family(&req)?,
        "addVariantCheck" => add_variant_check(&req)?,
        "variantFor" => variant_for(&req)?,
        "supportedVersions" => supported_versions(&req)?,
        "layouts" => layouts(&req)?,
        "layoutDiff" => layout_diff(&req)?,
        "uploadGate" => upload_gate(&req)?,
        "uploadResult" => upload_result(&req)?,
        "helmetCause" => helmet_cause(&req)?,
        "mergeImport" => merge_import(&req)?,
        "offered" => offered(&req)?,
        "usedRecord" => used_record(&req)?,
        "propagationOffer" => propagation_offer(&req)?,
        "applyChanges" => apply_changes(&req)?,
        "mapVariant" => map_variant(&req)?,
        "familyTree" => family_tree(&req)?,
        "importFamilies" => import_families(&req)?,
        other => match crate::shape_library::op(other, &req) {
            Some(answer) => answer?,
            None => return Err(format!("unknown library operation '{other}'")),
        },
    };
    Ok(out.to_string())
}
