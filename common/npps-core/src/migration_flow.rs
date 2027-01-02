//! The backup and device-replacement flows as state machines the core drives and the platform only feeds
//! (`SWR-MG-02…10`; issue #569 package 6e, `CLAUDE.md` §20).
//!
//! The rules of `migration` and `bundle_key` answer one question each. The ORDER in which they are asked is also a rule:
//! open the bundle before taking a claim, verify before confirming, confirm before the old phone clears, key first when it
//! clears. If each app wrote that order itself, five apps (iOS, Android, Windows, macOS, web) would hold five copies of the
//! safety logic. So the order lives here, once, and an app implements only what the core cannot do for it: touching its own
//! storage, its route, its Argon2 and its randomness.
//!
//! # Protocol
//! `{"op":"flow","flow":"backup"|"inspect"|"restore"|"clear","params":{…}}` starts a flow; `{"op":"flow","flow":…,
//! "state":<from the last answer>,"result":<what the effect returned>}` continues it. The answer is either
//! `{"effect":{"type":…,…},"state":…}`, meaning "do this and call me again with the outcome", or `{"done":{…}}`. The state
//! is opaque to the platform, is never persisted by it, and holds the flow's working data (items, the bundle) for the
//! length of the flow only. **No secret of the backup and no key of it is ever in a state**: the driver holds the secret and
//! asks `deriveBundleKey` for the key; the key arrives in a `result`, is used in the same call and is dropped. A driver that has moved to `secret_io` (`SWR-MG-32`) answers `deriveKey` with the handle of a key the core keeps (`deriveBundleKey` with `"keep": "bundle"`), so the `result` names the key and holds none of it.
//!
//! **A flow over a direct link is the one exception, and it is bounded** (`link.rs`, `SWR-MG-28` (d), `SWR-MG-32` (f)):
//! * until the shared key is made: the pairing code, and on the restoring phone the SPAKE2 seed and its own SPAKE2
//!   message, are in the state. They are taken out in the call that makes the shared key;
//! * from then on the state holds **no secret**: the two channel keys (one per direction) are kept in the core and the
//!   state names them by handle, beside their message counts. The shared key itself is never in a state, and the request
//!   a restore starts from is kept without the code and dropped when the restore starts.
//!
//! A host still keeps a link flow's state in memory only, never logged and never persisted: during the pairing it holds
//! the code, and afterwards a persisted state would name keys that no longer exist. A driver that stops a link flow
//! part-way asks `linkRelease` with the last state it holds, so the core wipes that flow's keys.
//!
//! # Effects
//! | type | args | result |
//! |------|------|--------|
//! | `random` | `bytes` | `{bytes: hex}` from the platform's CSPRNG |
//! | `now` | none | `{seconds}` Unix time, for the pairing code's expiry (`link.rs`) |
//! | `deriveKey` | `method`, `kdf` | `{key: hex}`, answered by the DRIVER with the core's own `deriveBundleKey` over the secret the driver holds; a host never implements it ; when the backup was started with a fixed `kdf` (the automatic backup), the driver answers with a fresh handle of the key it keeps sealed (`keyUnseal`), and that `kdf` is the one asked for |
//! | `readKeys` | `keys` | `{values: {key: text}}`, a key this phone holds nothing for left out |
//! | `writeKeys` | `remove`, `set`, in a restore also `item` | `{ok}`: remove every key in `remove`, then write every `key: text` in `set`. With `durable: true` it is answered only once the store has it in storage; one that cannot be written is taken back and answered `{failed: true}`, never thrown. `item` names the item of the bundle a restore writes, and is left out of a write of the flow's own records: a driver tells the app to read its stores again by it (SWR-MG-10) |
//! | `readItems` | `names` | `{items: {name: value}}`, a name this phone holds nothing for left out |
//! | `applyItem` | `name`, `value` | `{ok: true}` |
//! | `getBundle` / `putBundle` | `bundle` (hex) | `{bundle: hex or null}` / `{ok}` |
//! | `readClaim` / `createClaim` | `claim` | `{claim: object or null}` / `{created: bool}` |
//! | `releaseClaim` | none | `{ok}`: remove the claim marker; asked only by a migration backup, after it has written its bundle, for a marker that names an earlier bundle (`OI-PRIV-02`) |
//! | `writeConfirmation` / `readConfirmation` | `confirmation` (`{bundleHash, tag}`) | `{ok}` / `{confirmation: object or null}` |
//! | `runClearStep` | `step`: `destroyEncryptionKey` or `forgetPairingRecord` | `{ok: bool}`, with `keyKept: true` when an erase goes on past a key the platform would not remove |
//! | `listFiles` | none | `{files: [{path, size}]}`: every UHDR-class file the app holds that is still there |
//! | `overwriteFile` | `path`, `offset`, `length`, `random` | `{ok}`: overwrite `length` bytes in place, from `offset` on, with `random` fresh bytes from the platform's CSPRNG, repeated. The DRIVER makes them; a host only writes |
//! | `syncFile` | `path` | `{ok}`: the overwrite has reached storage |
//! | `deleteFile` | `path` | `{ok}`, true also when there was no such file |
//!
//! # Two ways an item is stored
//! An item named in the host's `keyItems` is stored as plain keys in the app's key-value store: the core knows which keys
//! make it up (`common/npps/migration-keys.json`), asks for them with `readKeys` and `writeKeys`, refuses a bundle item
//! that names a key it does not own, and reads back what it wrote. A host implements only get, put and remove. An item
//! named in `hostItems` (consent, and any item an app stores another way) is read and written whole with `readItems` and
//! `applyItem`. An item in neither is not applied, and the report says so.
//!
//! # The epoch
//! The backup location can hand back any bundle it was ever given, so a bundle is sealed with an epoch and a phone refuses
//! one older than it has seen (`SWR-MG-29`; the rule and its limit are in `migration`). The count is the phone's, under a
//! key of the core's own (`np.migration.seen-epoch`) that it reaches through `readKeys` and `writeKeys`, so no app keeps
//! it: a backup reads it, seals with one more and records that before the bundle leaves; a restore reads it before it asks
//! for the key, refuses an older bundle before any claim or write, and records the epoch of the bundle it opened.
//!
//! # The old phone's clear
//! Of the six steps of `clearPlan`, two are the platform's own (the key store and the pairing record) and are the only
//! `runClearStep` effects. The files' overwrite is the core's algorithm over four file calls (below). The other three are
//! storage the core already reaches through `readKeys` and `writeKeys`, so it does them itself and no app writes them: forgetting the last paired helmet id, forgetting every key the lists name,
//! and writing the cleared marker.
//!
//! **A clear that has begun is finished, and no other goes ahead unconfirmed** (`SWR-MG-08`). The core records that it has begun, under a
//! key of its own, before the first step destroys anything, and removes the record last. An app that finds one at its launch asks for
//! the clear with `params.resume`, before anything else reads the store, and so does the person's next try. The confirmation is not
//! asked for again, and could not be: what it is checked against was sealed under the key that is gone. Every try takes all six steps
//! from the first, each being safe to repeat, because the run that failed goes on and may have made a key or a file since; the steps in
//! the record skip nothing. A clear asked for by its `bundleHash` waits for the confirmation whatever record it finds, and an erase
//! writes its own. The record and the marker are in no list: the clear must not forget them with the rest.
//!
//! **An erase** (`SWR-MG-17`) is the same plan asked for by the person with no move under way: `params.erase` is true, `bundleHash`
//! is not needed and the flow does not wait for a confirmation. The order (the key first) is the same. **What differs is what
//! is the warranty owner's.** A user's clear leaves the owner's keys and staged SHDR records, which are sealed under the owner's own
//! key and belong to no user (the principal, 2026-11-30, `OI-PRIV-63`); an erase forgets them with everything else. The record says which
//! of the two it is.
//!
//! **The files' overwrite** (`SWR-MG-06`): the core lists the files, and for each one overwrites every byte, run by run, syncs,
//! then deletes it; a call that fails ends the clear at that step, and the next try lists what is left. A host
//! implements only the four file calls (the `FileStore` role). The app goes on beside these calls, so the core lists again as it
//! goes, and overwrites what was written meanwhile too. Where the app's store is itself a file, it goes last, with the record in it.
//!
//! Releasing a claim is the person's explicit act and is not a flow: the platform calls its route directly (`SWR-MG-07`).

use crate::migration::{all_keys, dispatch, erase_keys, keys_of, OWNER_FILE_PREFIX};
use serde_json::{json, Value};

type R<T> = Result<T, String>;

const CONFIRM_ATTEMPTS: u64 = 3;
/// The one key the app holds for the pairing (`SWR-MG-09`); it is in the `perInstall` list, which a test checks.
const LAST_HUB_KEY: &str = "ble.last-hub-id";
/// The last step's: which clear ran, [`CLEAR`] or [`ERASE`], and what the person has yet to be told of this device ([`KEY_KEPT`],
/// [`BOND_LEFT`]), as words joined by commas. The app says it at every launch until it has been read, and then removes it (`SWR-MG-06`,
/// `SWR-MG-17` (d)), all but [`KEY_KEPT`]: that stays until the key is gone (`SWR-MG-17` (b)). It names no user and no device, and says
/// nothing of the person: it is in the clear on a phone that was emptied. An earlier version wrote `true`, from which the app says nothing.
pub(crate) const CLEARED_MARKER_KEY: &str = "np.migration.cleared";
/// There from before a clear's first step until its last is done (`SWR-MG-08`): [`CLEAR`] or [`ERASE`], and the steps this try has done,
/// joined by commas. An earlier version wrote the steps alone, once the first was done; that one is finished as a user's clear, which
/// leaves the warranty owner's data, because it does not say which it was.
pub(crate) const CLEAR_PROGRESS_KEY: &str = "np.migration.clear-progress";
const CLEAR: &str = "clear";
const ERASE: &str = "erase";
/// An erase went on past a key the platform's key store would not give up.
const KEY_KEPT: &str = "key";
/// The helmet is still to be removed from the operating system's Bluetooth list, by the person.
const BOND_LEFT: &str = "bond";
/// What the old phone records when it seals a migration bundle, and the only thing its clear trusts a confirmation against
/// (`SWR-MG-08`): `{"bundleHash","tag"}` as text. It holds the tag a phone that opened the bundle will write, not the key. It
/// is in the `perInstall` list, so it is sealed at rest, is never carried, and is forgotten with every other key by the clear.
const PENDING_CLEAR_KEY: &str = "np.migration.pending-clear";
/// The highest bundle epoch this phone has sealed or opened, as decimal text (`SWR-MG-29`, `OI-PRIV-09`). A backup seals with
/// one more; a restore refuses a bundle below it. It is in the `perInstall` list: sealed at rest, never carried (the new
/// phone learns the number from the bundle it opens, inside the seal, not from an item), and forgotten by a clear or an
/// erase, after which the phone has seen nothing. The core reads and writes it itself, so no app keeps the count or decides
/// when it rises. Not to be confused with `np.backup.last-epoch`, which is the clock time of the last automatic backup.
const SEEN_EPOCH_KEY: &str = "np.migration.seen-epoch";
/// `REQ-SHDR-10` (s): the same record for the warranty owner's bundle, a key of the owner's tier. The two are counted apart: with one count,
/// a backup of the owner's would make this phone refuse the user's own latest backup as older than one it has seen, and the reverse; and
/// a user's clear, which forgets the user's count, would let an older bundle of the owner's in. Several owners' bundles may have been sealed
/// or opened here, and their counts say nothing of each other, so the value is `id:epoch` for each ([`owner_seen`]).
const OWNER_SEEN_EPOCH_KEY: &str = "np.warranty-owner.seen-epoch";
/// The stored key without which there is nothing of the owner's to back up: a decision counts only beside its helmet's record.
const OWNER_RECORDS_KEY: &str = "np.warranty-owner.records";
/// `REQ-SHDR-10` (s): how this device knows a bundle it may replace without asking, separated by spaces: the salt of each key it has sealed
/// under, which is made on this device for one recovery code and is in the clear in every bundle sealed under it, so its own bundle is known
/// at any place; and the hash of each bundle it restored whole. Any other bundle under the owner's name came from another device.
const OWNER_KNOWN_BUNDLES_KEY: &str = "np.warranty-owner.known-bundles";
/// The id the owner's bundle is named for ([`crate::object_route::owner_bundle_name`]), which the bundle carries.
const OWNER_BUNDLE_ID_KEY: &str = "np.warranty-owner.bundle-id";

/// The newest epoch of the bundle with this `id` that this device has sealed or opened: 0 when none. A value that is there and is not a list
/// of counts is `None`, and the flow stops, as [`seen_epoch`] does.
fn owner_seen(seen: &Value, id: &str) -> Option<u64> {
    let Some(text) = seen.as_str() else { return seen.is_null().then_some(0) };
    let counts: Option<Vec<(&str, u64)>> = text.split(' ').map(|e| e.split_once(':').and_then(|(i, n)| Some((i, n.parse().ok()?)))).collect();
    Some(counts?.into_iter().find(|(i, _)| *i == id).map_or(0, |(_, n)| n))
}

/// The value of [`OWNER_SEEN_EPOCH_KEY`] once `id` has reached `epoch`.
fn with_owner_seen(seen: &Value, id: &str, epoch: &Value) -> String {
    let own = format!("{id}:");
    let others = seen.as_str().into_iter().flat_map(|t| t.split(' ')).filter(|e| !e.starts_with(&own)).map(String::from);
    others.chain([format!("{own}{epoch}")]).collect::<Vec<_>>().join(" ")
}

/// The value of [`OWNER_KNOWN_BUNDLES_KEY`] with `mark`, a salt or a hash, in it.
fn with_known(known: &Value, mark: &Value) -> String {
    let mark = mark.as_str().unwrap_or_default();
    let others = known.as_str().into_iter().flat_map(|t| t.split(' ')).filter(|k| !k.is_empty() && *k != mark);
    others.chain([mark]).collect::<Vec<_>>().join(" ")
}

fn is_known(known: &Value, mark: &Value) -> bool {
    mark.as_str().is_some_and(|m| known.as_str().is_some_and(|t| t.split(' ').any(|k| k == m)))
}

/// The id in an owner's bundle, or `-` when it carries none.
fn owner_id(values: &Value) -> &str {
    values[OWNER_BUNDLE_ID_KEY].as_str().unwrap_or("-")
}

/// Whether the owner's records value holds a record for any helmet. Once the last helmet is passed on, the value keeps its salt and nothing else.
fn holds_a_helmet(records: &Value) -> bool {
    records.as_str().is_some_and(|t| t.lines().any(|l| l.split_once('\t').is_some_and(|(k, v)| k != "#salt" && !k.is_empty() && !v.is_empty())))
}

/// Where the newest epoch seen of this kind of bundle is kept.
fn seen_epoch_key(kind: &Value) -> &'static str {
    if kind == "owner" { OWNER_SEEN_EPOCH_KEY } else { SEEN_EPOCH_KEY }
}

/// `REQ-SHDR-10` (s): whether a bundle of `found` kind is not one a flow started for `asked` may open. The owner's bundle opens only where
/// it was asked for, and a user's never there. Between the user's two kinds the header decides, as it always has.
fn wrong_kind(asked: &Value, found: &Value) -> bool {
    (asked == "owner") != (found == "owner")
}
/// The step that destroys the key, before every other (`SWR-MG-06`).
const KEY_STEP: &str = "destroyEncryptionKey";
/// The step that overwrites and deletes the app's files (`SWR-MG-06`).
const WIPE_STEP: &str = "overwriteAndDeleteFiles";
/// The file a host keeps the app's store in, where that is a file of the app's: `np-app.xml` on Android, `np-app.properties` on a computer,
/// and what either writes beside it. The record that a clear has begun is in it, so it is overwritten after every other.
const STORE_FILE_PREFIX: &str = "np-app.";
/// The file Android keeps the warranty owner's wrapped key in (`AndroidSecretKeyStore.OWNER`). It is the owner's, as what it opens is.
const OWNER_KEY_FILE_PREFIX: &str = "np-owner-key.";
/// How it is cut (`UC-089`). A turn costs what its text holds and is taken on the app's main thread, so one call overwrites a long run, the
/// random bytes for it never come through the core, and the state holds only the next few files, however many there are.
const WIPE_RUN: u64 = 1024 * 1024;
const WIPE_RANDOM: u64 = 16 * 1024;
const WIPE_BATCH: usize = 16;
/// How often the files are gone through (`UC-089`). A file written behind the overwrite is met the next time round, but a host whose delete
/// leaves the file, or an app that writes one again and again, must not keep the clear from ending.
const WIPE_PASSES: u64 = 3;
const TOKEN_BYTES: u64 = 16;
const SALT_AND_NONCE_BYTES: u64 = 32 + 12;

fn effect(state: Value, e: Value) -> R<Value> {
    Ok(json!({ "effect": e, "state": state }))
}

fn done(v: Value) -> R<Value> {
    Ok(json!({ "done": v }))
}

fn refused(reason: &str) -> R<Value> {
    done(json!({ "ok": false, "reason": reason }))
}

/// The epoch this phone holds, from the answer to a `readKeys` of `key` ([`seen_epoch_key`]): 0 when it holds none. A value that
/// is there and is not a count is `None`, and the flow stops: reading it as 0 would let any older bundle in.
fn seen_epoch(result: &Value, key: &str) -> Option<u64> {
    match &result["values"][key] {
        Value::Null => Some(0),
        v => v.as_str().filter(|t| !t.is_empty() && t.bytes().all(|b| b.is_ascii_digit())).and_then(|t| t.parse().ok()),
    }
}

fn s<'a>(v: &'a Value, key: &str) -> R<&'a str> {
    v[key].as_str().ok_or_else(|| format!("'{key}' is required"))
}

pub fn flow(req: &Value) -> R<Value> {
    crate::link::flow(req, objects_then_core)
}

fn objects_then_core(req: &Value) -> R<Value> {
    crate::object_route::flow(req, core_flow)
}

fn core_flow(req: &Value) -> R<Value> {
    let name = s(req, "flow")?;
    // A start carries `params` and no `state`; a continuation carries both `state` and `result`.
    match name {
        "backup" => backup(req),
        "inspect" => inspect(req),
        "restore" => restore(req),
        "clear" => clear(req),
        other => Err(format!("unknown flow '{other}'")),
    }
}

fn step_of(req: &Value) -> &str {
    req["state"]["step"].as_str().unwrap_or("start")
}

/// Ask for what the backup still needs to read, then for the randomness to seal it.
fn gather(mut st: Value) -> R<Value> {
    let keyed: Vec<String> = st["keyed"].as_array().into_iter().flatten().filter_map(Value::as_str).map(String::from).collect();
    if !keyed.is_empty() {
        let keys: Vec<String> = keyed.iter().flat_map(|i| keys_of(i)).collect();
        st["step"] = json!("keys");
        return effect(st, json!({ "type": "readKeys", "keys": keys }));
    }
    let adapter = st["adapter"].clone();
    if adapter.as_array().is_some_and(|a| !a.is_empty()) {
        st["step"] = json!("items");
        return effect(st, json!({ "type": "readItems", "names": adapter }));
    }
    st["step"] = json!("random");
    effect(st, json!({ "type": "random", "bytes": SALT_AND_NONCE_BYTES }))
}

// ─── backup ─────────────────────────────────────────────────────────────────────────────────────────────────────────

fn backup(req: &Value) -> R<Value> {
    let mut st = req["state"].clone();
    match step_of(req) {
        "start" => {
            let p = &req["params"];
            let kind = s(p, "kind")?;
            let method = s(p, "method")?;
            let inv = dispatch("inventory", &json!({ "kind": kind }))?;
            let offered = dispatch("offerRoutes", &json!({ "kind": kind, "routes": [p["route"].clone()] }))?;
            let id = p["route"]["id"].as_str().unwrap_or_default();
            if !offered["offered"].as_array().is_some_and(|a| a.iter().any(|x| x == id)) {
                return refused("route_not_offered");
            }
            let names = |key: &str| -> Vec<String> { p[key].as_array().into_iter().flatten().filter_map(Value::as_str).map(String::from).collect() };
            let (key_items, host_items) = (names("keyItems"), names("hostItems"));
            let carried: Vec<String> = inv["carried"].as_array().into_iter().flatten().filter_map(Value::as_str).map(String::from).collect();
            let keyed: Vec<String> = carried.iter().filter(|n| key_items.contains(n) && !keys_of(n).is_empty()).cloned().collect();
            let adapter: Vec<String> = carried.iter().filter(|n| host_items.contains(n) && !keyed.contains(n)).cloned().collect();
            let mut st = json!({ "step": "epoch", "kind": kind, "method": method, "omitted": inv["omitted"], "keyed": keyed, "adapter": adapter, "items": {}, "replace": p["replaceOther"], "evenIfEmpty": p["evenIfEmpty"] });
            // A fixed `kdf` (the automatic backup, whose key was derived once and is kept sealed, `OI-PRIV-65`): the bundle is
            // sealed under that salt instead of a fresh one. It must be one the core would make for this method, so a caller
            // cannot ask for a cheaper derivation or another method's block.
            if !p["kdf"].is_null() {
                let salt = p["kdf"]["salt"].as_str().ok_or("kdf has no salt")?;
                let expected = dispatch("bundleKdf", &json!({ "method": method, "salt": salt }))?["kdf"].clone();
                if expected != p["kdf"] {
                    return refused("step_failed");
                }
                st["fixedKdf"] = expected;
            }
            // SWR-MG-29 (b): the bundle is sealed with one more than the highest epoch this phone has sealed or opened.
            let mut keys = vec![seen_epoch_key(&st["kind"])];
            if st["kind"] == "owner" {
                keys.extend([OWNER_KNOWN_BUNDLES_KEY, OWNER_BUNDLE_ID_KEY]);
            }
            effect(st, json!({ "type": "readKeys", "keys": keys }))
        }
        "epoch" => {
            let values = &req["result"]["values"];
            let seen = if st["kind"] == "owner" {
                st["id"] = json!(owner_id(values));
                st["seenAll"] = values[OWNER_SEEN_EPOCH_KEY].clone();
                st["known"] = values[OWNER_KNOWN_BUNDLES_KEY].clone();
                owner_seen(&st["seenAll"], owner_id(values))
            } else {
                seen_epoch(&req["result"], SEEN_EPOCH_KEY)
            };
            let Some(next) = seen.and_then(|seen| seen.checked_add(1)) else {
                return refused("step_failed");
            };
            st["epoch"] = json!(next);
            gather(st)
        }
        "keys" => {
            // Group the stored keys into their items; an item with no stored key is left out of the bundle.
            let values = &req["result"]["values"];
            let keyed: Vec<String> = st["keyed"].as_array().into_iter().flatten().filter_map(Value::as_str).map(String::from).collect();
            for item in keyed {
                let mut o = serde_json::Map::new();
                for k in keys_of(&item) {
                    if let Some(v) = values.get(&k).filter(|v| v.is_string()) {
                        o.insert(k, v.clone());
                    }
                }
                if !o.is_empty() {
                    st["items"][&item] = Value::Object(o);
                }
            }
            // `REQ-SHDR-10` (s): the owner's keys read as absent while the owner is not logged in, and an empty bundle would replace a good one.
            st["keyed"] = json!([]);
            if st["kind"] == "owner" {
                // Only a hand-over asks for one all the same, as the new holder's first (`REQ-SW03-48` (f)); "there" keeps it off any other.
                st["empty"] = json!(!holds_a_helmet(&st["items"]["warrantyOwnerRecords"][OWNER_RECORDS_KEY]));
                if st["empty"] == true && st["evenIfEmpty"] != true {
                    return refused("nothing_to_back_up");
                }
                if st["empty"] == true {
                    // What an ended custody left, a salt or an earlier holder's decisions, is no part of the new holder's backup.
                    if let Some(o) = st["items"]["warrantyOwnerRecords"].as_object_mut() {
                        o.retain(|k, _| k == OWNER_BUNDLE_ID_KEY);
                    }
                }
                st["step"] = json!("there");
                return effect(st, json!({ "type": "getBundle" }));
            }
            gather(st)
        }
        "there" => {
            // `REQ-SHDR-10` (s): another device's bundle may hold helmets this one has never met, so it is replaced only on the owner's word.
            if let Some(bundle) = req["result"]["bundle"].as_str() {
                if st["empty"] == true {
                    return refused("nothing_to_back_up");
                }
                let h = dispatch("readBundleHeader", &json!({ "bundle": bundle }))?;
                let known = is_known(&st["known"], &h["kdf"]["salt"]) || is_known(&st["known"], &h["bundleHash"]);
                if !known && st["replace"] != true {
                    return refused("owner_bundle_present");
                }
            }
            gather(st)
        }
        "items" => {
            if let Some(found) = req["result"]["items"].as_object() {
                for (k, v) in found {
                    st["items"][k] = v.clone();
                }
            }
            st["adapter"] = json!([]);
            gather(st)
        }
        "random" => {
            let bytes = s(&req["result"], "bytes")?;
            if bytes.len() != (SALT_AND_NONCE_BYTES as usize) * 2 {
                return Err("random gave the wrong number of bytes".into());
            }
            let (salt, nonce) = bytes.split_at(64);
            let kdf = if st["fixedKdf"].is_null() {
                dispatch("bundleKdf", &json!({ "method": st["method"], "salt": salt }))?["kdf"].clone()
            } else {
                st["fixedKdf"].clone()
            };
            st["nonce"] = json!(nonce);
            st["kdf"] = kdf.clone();
            let method = st["method"].clone();
            st["step"] = json!("key");
            effect(st, json!({ "type": "deriveKey", "method": method, "kdf": kdf }))
        }
        "key" => {
            let sealed = dispatch(
                "sealBundle",
                &json!({ "kind": st["kind"], "key": req["result"]["key"], "nonce": st["nonce"], "kdf": st["kdf"], "epoch": st["epoch"], "items": st["items"] }),
            )?;
            let written: Vec<String> = st["items"].as_object().map(|o| o.keys().cloned().collect()).unwrap_or_default();
            let mut st2 = json!({ "step": "record", "kind": st["kind"], "bundleHash": sealed["bundleHash"], "written": written, "omitted": st["omitted"] });
            st2["bundle"] = sealed["bundle"].clone();
            // SWR-MG-29 (b): the epoch is recorded before the bundle leaves, so no later bundle from this phone can carry
            // the same or a lower one, whatever happens to the write that follows.
            let mut set = json!({ seen_epoch_key(&st["kind"]): sealed["epoch"].to_string() });
            if st["kind"] == "owner" {
                set[OWNER_SEEN_EPOCH_KEY] = json!(with_owner_seen(&st["seenAll"], s(&st, "id")?, &sealed["epoch"]));
                set[OWNER_KNOWN_BUNDLES_KEY] = json!(with_known(&st["known"], &st["kdf"]["salt"]));
            }
            if st["kind"] == "migrate" {
                // SWR-MG-08: before the bundle leaves, this phone records the tag only a phone that opens the bundle can write.
                // The record is written first: a bundle at the backup location with no record here could never be cleared against.
                let tag = dispatch("confirmationTag", &json!({ "key": req["result"]["key"], "bundleHash": sealed["bundleHash"] }))?["tag"].clone();
                set[PENDING_CLEAR_KEY] = json!(json!({ "bundleHash": sealed["bundleHash"], "tag": tag }).to_string());
            }
            effect(st2, write_keys(&[], set))
        }
        "record" => {
            if req["result"]["ok"] != true {
                return refused("step_failed");
            }
            let bundle = st["bundle"].take();
            st["step"] = json!("put");
            effect(st, json!({ "type": "putBundle", "bundle": bundle }))
        }
        "put" => {
            if st["kind"] != "migrate" {
                return backup_done(st);
            }
            // OI-PRIV-02: a claim marker names the bundle it was taken for, so one that names an earlier bundle is stale once
            // this one has replaced it, and would refuse a restore of this one. It is looked at AFTER the bundle is written, so
            // no restore can claim the bundle being replaced, and a claim for THIS bundle (a restore that began at once) stays.
            st["step"] = json!("claimOld");
            effect(st, json!({ "type": "readClaim" }))
        }
        "claimOld" => {
            let claim = &req["result"]["claim"];
            let stale = claim.is_object() && claim["bundleHash"] != st["bundleHash"];
            if !stale {
                return backup_done(st);
            }
            st["step"] = json!("claimOldGone");
            effect(st, json!({ "type": "releaseClaim" }))
        }
        "claimOldGone" => {
            // The bundle is written either way; a marker left in place would refuse the restore, so the person is told.
            if req["result"]["ok"] != true {
                return refused("step_failed");
            }
            backup_done(st)
        }
        other => Err(format!("unknown backup step '{other}'")),
    }
}

fn backup_done(st: Value) -> R<Value> {
    done(json!({
        "ok": true, "kind": st["kind"], "bundleHash": st["bundleHash"], "written": st["written"], "omitted": st["omitted"],
    }))
}

// ─── inspect ────────────────────────────────────────────────────────────────────────────────────────────────────────

fn inspect(req: &Value) -> R<Value> {
    match step_of(req) {
        "start" => effect(json!({ "step": "bundle", "asked": req["params"]["kind"] }), json!({ "type": "getBundle" })),
        "bundle" => {
            let Some(bundle) = req["result"]["bundle"].as_str() else { return refused("no_bundle") };
            let h = dispatch("readBundleHeader", &json!({ "bundle": bundle }))?;
            if h["ok"] != true {
                return done(json!({ "ok": false, "reason": h["reason"] }));
            }
            if wrong_kind(&req["state"]["asked"], &h["kind"]) {
                return refused("wrong_kind");
            }
            done(json!({ "ok": true, "kind": h["kind"], "method": h["method"], "formatVersion": h["formatVersion"], "bundleHash": h["bundleHash"] }))
        }
        other => Err(format!("unknown inspect step '{other}'")),
    }
}

// ─── restore ────────────────────────────────────────────────────────────────────────────────────────────────────────

/// Work through the bundle's items in order. `st.queue` is what is left; each item is applied, read back and compared.
fn next_item(mut st: Value) -> R<Value> {
    loop {
        let Some(name) = st["queue"].as_array_mut().filter(|q| !q.is_empty()).map(|q| q.remove(0)) else {
            return finish(st);
        };
        let name = name.as_str().unwrap_or_default().to_string();
        let in_list = |list: &str| st[list].as_array().is_some_and(|a| a.iter().any(|x| x == name.as_str()));
        let keyed = in_list("keyItems") && !keys_of(&name).is_empty();
        if !keyed && !in_list("hostItems") {
            if let Some(a) = st["notApplied"].as_array_mut() {
                a.push(json!(name));
            }
            continue;
        }
        st["cur"] = json!(name);
        st["expect"] = st["items"][&name].clone();
        if keyed {
            st["curKind"] = json!("keys");
            st["step"] = json!("applied");
            let (remove, set) = (keys_of(&name), st["expect"].clone());
            // Named, so a driver can tell what it restores from the flow's own records, which change nothing the app shows (SWR-MG-10).
            return effect(st, json!({ "type": "writeKeys", "item": name, "remove": remove, "set": set }));
        }
        st["curKind"] = json!("item");
        if name == "withdrawalState" {
            // SWR-MG-04: the withdrawal state is the union of this phone's and the bundle's.
            st["step"] = json!("wlocal");
            return effect(st, json!({ "type": "readItems", "names": ["withdrawalState"] }));
        }
        st["step"] = json!("applied");
        let value = st["expect"].clone();
        return effect(st, json!({ "type": "applyItem", "name": name, "value": value }));
    }
}

fn finish(st: Value) -> R<Value> {
    let kind = s(&st, "kind")?;
    let applied = st["applied"].clone();
    let report = dispatch("restoreReport", &json!({ "kind": kind, "present": applied }))?;
    // Grants are never carried (ruling, `SWR-MG-04`), so a restore always asks.
    let consent = dispatch("consentAfterRestore", &json!({ "kind": kind, "bundleHasConsentRecord": false }))?;
    let result = json!({
        "ok": true, "kind": kind, "bundleHash": st["hash"], "restored": report["restored"], "missing": report["missing"],
        "omitted": report["omitted"], "notApplied": st["notApplied"], "askConsent": consent["ask"],
        "tellConsentNotRestored": consent["tellChoicesNotRestored"], "confirmed": false,
    });
    if kind == "owner" {
        // Only now, with everything read back: a device that stopped half way holds the bundle's name and perhaps none of its helmets, and
        // must not then take that bundle for one it may replace. If this write fails the records are here all the same; the run then ends as
        // failed, and the next backup asks before it replaces the bundle.
        let known = with_known(&st["known"], &st["hash"]);
        return effect(json!({ "step": "knownW", "result": result }), write_keys(&[], json!({ OWNER_KNOWN_BUNDLES_KEY: known })));
    }
    if kind == "migrate" {
        // SWR-MG-08: the confirmation is the last act, carries the hash and the tag made from the bundle key and nothing
        // else, and is read back.
        let confirmation = json!({ "bundleHash": st["hash"], "tag": st["tag"] });
        return effect(
            json!({ "step": "confirmW", "result": result, "confirmation": confirmation, "attempts": 1 }),
            json!({ "type": "writeConfirmation", "confirmation": confirmation }),
        );
    }
    done(result)
}

/// The bundle is open and its epoch recorded: a migration takes its claim next, a health-data backup goes to its items.
fn opened_and_recorded(mut st: Value) -> R<Value> {
    if st["kind"] == "migrate" {
        st["step"] = json!("token");
        return effect(st, json!({ "type": "random", "bytes": TOKEN_BYTES }));
    }
    if st["kind"] == "owner" {
        // Looked at again, now that the slow derivation is over and nothing is left before the write ([`owner_occupied`]).
        st["step"] = json!("ownerFree");
        return effect(st, json!({ "type": "readKeys", "keys": [OWNER_RECORDS_KEY] }));
    }
    next_item(st)
}

/// `REQ-SHDR-10` (s): whether this device already holds a record of the owner's. A restore never writes over one: it would bring back a
/// consent revoked, or an enrolment ended, since the bundle was made (`REQ-SHDR-09`), and rename every helmet's staged record by its salt.
/// The value counts even with no helmet left in it: that is how a custody that ended here leaves it.
fn owner_occupied(result: &Value) -> bool {
    result["values"][OWNER_RECORDS_KEY].is_string()
}

fn restore(req: &Value) -> R<Value> {
    let mut st = req["state"].clone();
    match step_of(req) {
        "start" => effect(
            json!({ "step": "bundle", "route": req["params"]["route"], "hostItems": req["params"]["hostItems"], "keyItems": req["params"]["keyItems"], "asked": req["params"]["kind"], "skipEmpty": req["params"]["skipEmpty"] }),
            json!({ "type": "getBundle" }),
        ),
        "bundle" => {
            let Some(bundle) = req["result"]["bundle"].as_str() else { return refused("no_bundle") };
            let h = dispatch("readBundleHeader", &json!({ "bundle": bundle }))?;
            if h["ok"] != true {
                return done(json!({ "ok": false, "reason": h["reason"] }));
            }
            // Before the secret is asked for: a person's secret is never tried on the owner's bundle, nor the owner's code on a person's.
            if wrong_kind(&st["asked"], &h["kind"]) {
                return refused("wrong_kind");
            }
            st["bundle"] = json!(bundle);
            st["kind"] = h["kind"].clone();
            st["hash"] = h["bundleHash"].clone();
            st["method"] = h["method"].clone();
            st["kdf"] = h["kdf"].clone();
            // SWR-MG-29 (c): what this phone has seen is read before the key is asked for, because the key is used in the
            // call that brings it and is not kept.
            st["step"] = json!("seen");
            let mut keys = vec![seen_epoch_key(&st["kind"])];
            if st["kind"] == "owner" {
                keys.extend([OWNER_RECORDS_KEY, OWNER_KNOWN_BUNDLES_KEY]);
            }
            effect(st, json!({ "type": "readKeys", "keys": keys }))
        }
        "seen" => {
            let seen = if st["kind"] == "owner" {
                if owner_occupied(&req["result"]) {
                    return refused("owner_records_present");
                }
                st["seenAll"] = req["result"]["values"][OWNER_SEEN_EPOCH_KEY].clone();
                st["known"] = req["result"]["values"][OWNER_KNOWN_BUNDLES_KEY].clone();
                // Which owner's bundle this is stands inside it, so its count is compared once it is open.
                owner_seen(&st["seenAll"], "").map(|_| 0)
            } else {
                seen_epoch(&req["result"], SEEN_EPOCH_KEY)
            };
            let Some(seen) = seen else { return refused("step_failed") };
            st["seen"] = json!(seen);
            st["step"] = json!("key");
            let e = json!({ "type": "deriveKey", "method": st["method"], "kdf": st["kdf"] });
            effect(st, e)
        }
        "key" => {
            // The bundle is opened BEFORE any claim, so a wrong passphrase never costs the person a claim only they can
            // release (SWR-MG-07). The key is used here and not kept.
            // SWR-MG-29 (c): an older bundle than this phone has seen is refused here, whole, before any claim or write.
            let opened = dispatch("openBundle", &json!({ "bundle": st["bundle"], "key": req["result"]["key"], "seenEpoch": st["seen"] }))?;
            if opened["ok"] != true {
                return done(json!({ "ok": false, "reason": opened["reason"] }));
            }
            let items = opened["items"].clone();
            let queue: Vec<Value> = items.as_object().map(|o| o.keys().map(|k| json!(k)).collect()).unwrap_or_default();
            // A keyed item may name only keys it owns, and only text: checked before any claim is taken or key written.
            let owned = |name: &str| st["keyItems"].as_array().is_some_and(|a| a.iter().any(|x| x == name)) && !keys_of(name).is_empty();
            for (name, value) in items.as_object().into_iter().flatten() {
                if owned(name) {
                    let own = keys_of(name);
                    let ok = value.as_object().is_some_and(|o| o.iter().all(|(k, v)| own.contains(k) && v.is_string()));
                    if !ok {
                        return refused("malformed");
                    }
                }
            }
            let owners = &items["warrantyOwnerRecords"];
            if st["kind"] == "owner" {
                if opened["epoch"].as_u64() < owner_seen(&st["seenAll"], owner_id(owners)) {
                    return refused("older_bundle");
                }
                // A new holder's empty first backup: the caller looks for a fuller one under the same code before it takes this.
                if st["skipEmpty"] == true && !holds_a_helmet(&owners[OWNER_RECORDS_KEY]) {
                    return done(json!({ "ok": false, "reason": "no_bundle", "empty": true }));
                }
            }
            let bundle_dropped = json!({
                "kind": st["kind"], "hash": st["hash"], "route": st["route"], "hostItems": st["hostItems"], "keyItems": st["keyItems"],
                "items": items, "queue": queue, "applied": [], "notApplied": [], "known": st["known"],
            });
            let mut st2 = bundle_dropped;
            if st["kind"] == "migrate" {
                // SWR-MG-08: the tag the confirmation will carry is made now, while the key is here; the key is not kept.
                st2["tag"] = dispatch("confirmationTag", &json!({ "key": req["result"]["key"], "bundleHash": st["hash"] }))?["tag"].clone();
                // OI-PRIV-02: likewise the tag a claim of this bundle carries; a marker without it was not made by a key holder.
                st2["claimTag"] = dispatch("claimTag", &json!({ "key": req["result"]["key"], "bundleHash": st["hash"] }))?["tag"].clone();
            }
            // SWR-MG-29 (c): the phone has now opened this epoch, and records it before it takes a claim or changes anything,
            // so a restore that stops part way still leaves it refusing anything older. The same bundle opens again.
            let owner = st["kind"] == "owner";
            if owner || opened["epoch"].as_u64() > st["seen"].as_u64() {
                st2["step"] = json!("epochW");
                let seen = if owner { with_owner_seen(&st["seenAll"], owner_id(owners), &opened["epoch"]) } else { opened["epoch"].to_string() };
                return effect(st2, write_keys(&[], json!({ seen_epoch_key(&st["kind"]): seen })));
            }
            opened_and_recorded(st2)
        }
        "epochW" => {
            if req["result"]["ok"] != true {
                return refused("step_failed");
            }
            opened_and_recorded(st)
        }
        "knownW" => {
            if req["result"]["ok"] != true {
                return refused("step_failed");
            }
            done(st["result"].clone())
        }
        "ownerFree" => {
            if owner_occupied(&req["result"]) {
                return refused("owner_records_present");
            }
            next_item(st)
        }
        "token" => {
            st["token"] = req["result"]["bytes"].clone();
            st["step"] = json!("claim0");
            effect(st, json!({ "type": "readClaim" }))
        }
        "claim0" => {
            let d = dispatch(
                "claimDecision",
                &json!({
                    "kind": st["kind"], "route": { "atomicClaim": st["route"]["atomicClaim"] }, "token": st["token"],
                    "bundleHash": st["hash"], "claimTag": st["claimTag"], "existingClaim": req["result"]["claim"],
                }),
            )?;
            match d["action"].as_str().unwrap_or_default() {
                "already_ours" | "no_claim_needed" => next_item(st),
                "route_not_offered" => refused("route_not_offered"),
                "refuse_claimed" => refused("claimed"),
                "refuse_unauthentic" => refused("claim_unauthentic"),
                _ => {
                    st["step"] = json!("claimW");
                    let claim = json!({ "token": st["token"], "bundleHash": st["hash"], "tag": st["claimTag"] });
                    effect(st, json!({ "type": "createClaim", "claim": claim }))
                }
            }
        }
        "claimW" => {
            st["step"] = json!("claimBack");
            effect(st, json!({ "type": "readClaim" }))
        }
        "claimBack" => {
            let own = dispatch("claimReadback", &json!({ "token": st["token"], "bundleHash": st["hash"], "claimTag": st["claimTag"], "readBack": req["result"]["claim"] }))?;
            if own["owned"] == true {
                next_item(st)
            } else {
                refused("claim_not_owned")
            }
        }
        "wlocal" => {
            let local = req["result"]["items"]["withdrawalState"].clone();
            let local = if local.is_null() { json!({}) } else { local };
            let name = st["cur"].as_str().unwrap_or_default().to_string();
            let merged = dispatch("mergeWithdrawal", &json!({ "local": local, "incoming": st["items"][&name] }))?;
            st["expect"] = merged.clone();
            st["step"] = json!("applied");
            effect(st, json!({ "type": "applyItem", "name": name, "value": merged }))
        }
        "applied" => {
            let name = st["cur"].clone();
            if st["curKind"] == "keys" {
                st["step"] = json!("verifyKeys");
                let keys = keys_of(name.as_str().unwrap_or_default());
                return effect(st, json!({ "type": "readKeys", "keys": keys }));
            }
            st["step"] = json!("verify");
            effect(st, json!({ "type": "readItems", "names": [name] }))
        }
        "verifyKeys" => {
            // Every key written is read back and compared before the confirmation can be written (SWR-MG-08).
            if req["result"]["values"] != st["expect"] {
                return refused("verify_failed");
            }
            let name = st["cur"].clone();
            if let Some(a) = st["applied"].as_array_mut() {
                a.push(name);
            }
            next_item(st)
        }
        "verify" => {
            let name = st["cur"].as_str().unwrap_or_default().to_string();
            // Every applied item is read back and compared before the confirmation can be written (SWR-MG-08).
            if req["result"]["items"][&name] != st["expect"] {
                return refused("verify_failed");
            }
            if let Some(a) = st["applied"].as_array_mut() {
                a.push(json!(name));
            }
            next_item(st)
        }
        "confirmW" => {
            st["step"] = json!("confirmR");
            effect(st, json!({ "type": "readConfirmation" }))
        }
        "confirmR" => {
            let confirmation = st["confirmation"].clone();
            let landed = req["result"]["confirmation"] == confirmation;
            let attempts = st["attempts"].as_u64().unwrap_or(1);
            if landed || attempts >= CONFIRM_ATTEMPTS {
                let mut result = st["result"].clone();
                result["confirmed"] = json!(landed);
                return done(result);
            }
            st["attempts"] = json!(attempts + 1);
            st["step"] = json!("confirmW");
            effect(st, json!({ "type": "writeConfirmation", "confirmation": confirmation }))
        }
        other => Err(format!("unknown restore step '{other}'")),
    }
}

// ─── clear (the old phone) ─────────────────────────────────────────────────────────────────────────────────────────

fn plan_next(st: Value) -> R<Value> {
    let plan = dispatch("clearPlan", &json!({ "done": st["done"], "canRemoveOsBond": st["canRemoveOsBond"] }))?;
    let mut st = st;
    if plan["complete"] == true {
        st["step"] = json!("finish");
        return effect(st, durably(write_keys(&[CLEAR_PROGRESS_KEY], json!({}))));
    }
    let step = plan["remaining"][0].clone();
    st["cur"] = step.clone();
    st["step"] = json!("ran");
    // Three steps are storage the core reaches itself (SWR-MG-09): no app keeps a list of what to forget.
    match step.as_str().unwrap_or("") {
        WIPE_STEP => {
            st["wipe"] = json!({ "files": [], "after": null, "pass": 1 });
            wipe_next(st)
        }
        "forgetLastPairedHelmetId" => effect(st, write_keys(&[LAST_HUB_KEY], json!({}))),
        "clearAppHeldState" => {
            // A user's clear leaves the warranty owner's keys (the principal, 2026-11-30, `OI-PRIV-63`); an erase forgets them too.
            let all = if st["kind"] == ERASE { erase_keys() } else { all_keys() };
            let names: Vec<&str> = all.iter().map(String::as_str).collect();
            effect(st, write_keys(&names, json!({})))
        }
        "writeClearedMarker" => {
            let left = [(KEY_KEPT, st["keyKept"] == true), (BOND_LEFT, plan["osBondInstruction"] == true)];
            let words: Vec<&str> = st["kind"].as_str().into_iter().chain(left.into_iter().filter(|(_, said)| *said).map(|(word, _)| word)).collect();
            let marker = words.join(",");
            st["osBondInstruction"] = plan["osBondInstruction"].clone();
            effect(st, write_keys(&[], json!({ CLEARED_MARKER_KEY: marker })))
        }
        _ => effect(st, json!({ "type": "runClearStep", "step": step })),
    }
}

/// Nothing is destroyed before the record that a clear has begun is in storage (`SWR-MG-08`): a clear with no record would be asked for a
/// confirmation that can no longer be checked, for good.
fn begin(mut st: Value) -> R<Value> {
    st["step"] = json!("begun");
    record(st)
}

/// A clear step is finished: say so in the record, for a host that must know whether the key is gone ([`clear_record`]).
fn complete_step(mut st: Value) -> R<Value> {
    let finished = st["cur"].take();
    st["done"].as_array_mut().ok_or("a clear has no steps")?.push(finished);
    st["wipe"] = Value::Null;
    st["step"] = json!("marked");
    record(st)
}

/// Which of the two it is, and the steps that are done. A key that an erase had to leave is not gone, so the word for that stands in the
/// place of its step.
fn record(st: Value) -> R<Value> {
    let kept = st["keyKept"] == true;
    let steps = st["done"].as_array().into_iter().flatten().filter_map(Value::as_str);
    let said = steps.map(|step| if kept && step == KEY_STEP { KEY_KEPT } else { step });
    let words: Vec<&str> = st["kind"].as_str().into_iter().chain(said).collect();
    let text = words.join(",");
    effect(st, durably(write_keys(&[], json!({ CLEAR_PROGRESS_KEY: text }))))
}

/// What the text under [`CLEAR_PROGRESS_KEY`] or [`CLEARED_MARKER_KEY`] says, for a host that must know before it runs any flow. `kind` is
/// null in what an earlier version wrote under either. `onceRead` and `onceKeyIsGone` are the text of the marker after the person has read
/// it and after a key that was kept is gone; with none, there is no marker any more.
pub(crate) fn clear_record(req: &Value) -> Value {
    let text = req["text"].as_str().unwrap_or("");
    let says = |word: &str| text.split(',').any(|w| w == word);
    let without_key: Vec<&str> = text.split(',').filter(|w| *w != KEY_KEPT).collect();
    let kind = [CLEAR, ERASE].into_iter().find(|kind| says(kind));
    json!({
        "begun": !text.is_empty(),
        "kind": kind,
        "keyDestroyed": says(KEY_STEP),
        "keyKept": says(KEY_KEPT),
        "removeOsBond": says(BOND_LEFT),
        "onceRead": if says(KEY_KEPT) { KEY_KEPT } else { "" },
        "onceKeyIsGone": without_key.join(","),
    })
}

fn file_name(path: &str) -> &str {
    path.rsplit(['/', '\\']).next().unwrap_or(path)
}

/// The warranty owner's: a staged SHDR record (`REQ-SHDR-08` (f)), its partial write, or the file with the owner's key.
fn is_owner_file(path: &str) -> bool {
    [OWNER_FILE_PREFIX, OWNER_KEY_FILE_PREFIX].iter().any(|prefix| file_name(path).starts_with(prefix))
}

/// The order the files go in: by their paths, and the one the store is in after every other ([`STORE_FILE_PREFIX`]).
fn wipe_order(path: &str) -> (bool, &str) {
    (file_name(path).starts_with(STORE_FILE_PREFIX), path)
}

fn step_failed(step: &str) -> R<Value> {
    done(json!({ "ok": false, "reason": "step_failed", "step": step }))
}

/// Take up the next files of the overwrite from a fresh listing: in their order ([`wipe_order`]), from the last one deleted on. With none
/// after it, what is listed now was written behind the overwrite, and is gone through from the start ([`WIPE_PASSES`]).
fn wipe_list(mut st: Value, listed: &Value) -> R<Value> {
    // A user's clear leaves the warranty owner's staged SHDR records (`OI-PRIV-63`); an erase overwrites them with the rest.
    let erase = st["kind"] == ERASE;
    let mut files = Vec::new();
    for f in listed.as_array().into_iter().flatten() {
        let path = f["path"].as_str().ok_or("a listed file has no path")?;
        let size = f["size"].as_u64().ok_or("a listed file has no size")?;
        if erase || !is_owner_file(path) {
            files.push((path, size));
        }
    }
    files.sort_unstable_by_key(|(path, _)| wipe_order(path));
    let mut next = st["wipe"]["after"].as_str().map_or(0, |after| files.partition_point(|(path, _)| wipe_order(path) <= wipe_order(after)));
    if next == files.len() {
        let pass = st["wipe"]["pass"].as_u64().unwrap_or(1) + 1;
        if files.is_empty() || pass > WIPE_PASSES {
            return complete_step(st);
        }
        st["wipe"]["pass"] = json!(pass);
        next = 0;
    }
    st["wipe"]["files"] = files[next..].iter().take(WIPE_BATCH).map(|(path, size)| json!({ "path": path, "size": size, "off": 0 })).collect();
    wipe_next(st)
}

/// The next file call of the overwrite: every byte of a file, then a sync, then the delete, file by file (`SWR-MG-06`). An empty file has
/// nothing to overwrite and is only deleted.
fn wipe_next(mut st: Value) -> R<Value> {
    let file = &st["wipe"]["files"][0];
    let (path, size, off) = (&file["path"], file["size"].as_u64().unwrap_or(0), file["off"].as_u64().unwrap_or(0));
    let (step, call) = if file.is_null() {
        ("wipeList", json!({ "type": "listFiles" }))
    } else if off < size {
        let length = WIPE_RUN.min(size - off);
        ("wipeWrote", json!({ "type": "overwriteFile", "path": path, "offset": off, "length": length, "random": WIPE_RANDOM.min(length) }))
    } else if size > 0 && file["synced"] != true {
        ("wipeSynced", json!({ "type": "syncFile", "path": path }))
    } else {
        ("wipeDeleted", json!({ "type": "deleteFile", "path": path }))
    };
    st["step"] = json!(step);
    effect(st, call)
}

fn write_keys(remove: &[&str], set: Value) -> Value {
    json!({ "type": "writeKeys", "remove": remove, "set": set })
}

/// The same, answered only once it is in storage, and taken back if it cannot be: what the store says is then what the next launch reads.
fn durably(mut write: Value) -> Value {
    write["durable"] = json!(true);
    write
}

fn clear(req: &Value) -> R<Value> {
    let mut st = req["state"].clone();
    match step_of(req) {
        "start" => {
            let p = &req["params"];
            let asked = |flag: &str| p[flag].as_bool().unwrap_or(false);
            st = json!({ "kind": CLEAR, "done": [], "canRemoveOsBond": asked("canRemoveOsBond") });
            if asked("erase") {
                // The person asks to erase this device, with no move under way, so there is no bundle and no confirmation to wait
                // for (`SWR-MG-17`). The same ordered plan runs: the key first, the files overwritten, everything forgotten.
                st["kind"] = json!(ERASE);
                return begin(st);
            }
            let key = if asked("resume") {
                st["step"] = json!("resume");
                CLEAR_PROGRESS_KEY
            } else {
                st["bundleHash"] = json!(s(p, "bundleHash")?);
                st["step"] = json!("asked");
                PENDING_CLEAR_KEY
            };
            effect(st, json!({ "type": "readKeys", "keys": [key] }))
        }
        "resume" => {
            // What has begun is finished without asking again: by now the old state is half gone (SWR-MG-08).
            let found = clear_record(&json!({ "text": req["result"]["values"][CLEAR_PROGRESS_KEY] }));
            if found["begun"] != true {
                return refused("no_confirmation");
            }
            if found["kind"] == ERASE {
                st["kind"] = json!(ERASE);
            }
            plan_next(st)
        }
        "asked" => {
            // SWR-MG-08: what this phone recorded when it sealed the bundle; text that does not parse is no record.
            let record = req["result"]["values"][PENDING_CLEAR_KEY].as_str().and_then(|t| serde_json::from_str::<Value>(t).ok());
            st["expected"] = record.unwrap_or(Value::Null);
            st["step"] = json!("conf");
            effect(st, json!({ "type": "readConfirmation" }))
        }
        "conf" => {
            let d = dispatch("clearDecision", &json!({ "bundleHash": st["bundleHash"], "expected": st["expected"], "confirmation": req["result"]["confirmation"] }))?;
            if d["clear"] != true {
                return done(json!({ "ok": false, "reason": d["reason"] }));
            }
            begin(st)
        }
        // An erase goes on without its record: it may be how the person makes room on a full disk, and it asks for no confirmation again.
        "begun" if req["result"]["ok"] != true && st["kind"] != ERASE => step_failed("record"),
        "ran" => {
            if req["result"]["ok"] != true {
                return step_failed(s(&st, "cur")?);
            }
            if req["result"]["keyKept"] == true {
                st["keyKept"] = json!(true);
            }
            complete_step(st)
        }
        "wipeList" => {
            if req["result"]["failed"] == true {
                return step_failed(WIPE_STEP);
            }
            wipe_list(st, &req["result"]["files"])
        }
        step @ ("wipeWrote" | "wipeSynced" | "wipeDeleted") => {
            if req["result"]["ok"] != true {
                return step_failed(WIPE_STEP);
            }
            let files = st["wipe"]["files"].as_array_mut().filter(|f| !f.is_empty()).ok_or("no file is being overwritten")?;
            match step {
                "wipeWrote" => files[0]["off"] = json!(files[0]["off"].as_u64().unwrap_or(0) + WIPE_RUN),
                "wipeSynced" => files[0]["synced"] = json!(true),
                _ => {
                    st["wipe"]["after"] = files.remove(0)["path"].take();
                    // A record the disk had no room for has it now, before the rest goes: an erase with none is not finished by a launch.
                    if st["unrecorded"] == true {
                        st["step"] = json!("noted");
                        return record(st);
                    }
                }
            }
            wipe_next(st)
        }
        // A step that could not be marked is no reason to stop: the record that is there says that the clear has begun.
        step @ ("begun" | "marked" | "noted") => {
            let is_stored = req["result"]["ok"] == true;
            st["unrecorded"] = json!(!is_stored);
            if step != "noted" {
                return plan_next(st);
            }
            // The store can be one of the files that are listed, and it has just become longer.
            if is_stored {
                st["wipe"]["files"] = json!([]);
            }
            wipe_next(st)
        }
        // Not done while the record is there: the next launch would finish the clear again, over what was saved after it.
        "finish" if req["result"]["ok"] != true => step_failed("record"),
        "finish" => done(json!({ "ok": true, "removeOsBond": st["osBondInstruction"] })),
        other => Err(format!("unknown clear step '{other}'")),
    }
}

#[cfg(test)]
mod tests {
    use super::SEEN_EPOCH_KEY;
    use crate::secret_io::test_support::migration_json;
    use serde_json::{json, Value};
    use std::collections::BTreeMap;

    // A route and a phone as an app would implement them: dumb storage that performs the effect it is asked for. The
    // flows are tested here once; each app's own tests only prove its driver and its storage reach the same effects.
    #[derive(Default, Clone)]
    struct Route {
        bundle: Option<String>,
        claim: Option<Value>,
        confirmation: Option<Value>,
        drop_confirmations: u32,
        /// The same route as an object store (`object_route`): name to hex.
        objects: BTreeMap<String, String>,
        /// An object call that answers `failed`, by effect type.
        fail_object: Option<String>,
        /// Route effects asked of the host; an object-store flow asks for none.
        route_calls: u32,
    }

    #[derive(Default, Clone)]
    struct Phone {
        /// The key-value store: the four items that are plain keys live here.
        kv: BTreeMap<String, String>,
        /// Items this phone stores another way (consent), read and written whole.
        items: BTreeMap<String, Value>,
        adapter: Vec<String>,
        key_items: Vec<String>,
        ran: Vec<String>,
        /// The app's files, by path, and everything done to them or around them, in order.
        files: BTreeMap<String, Vec<u8>>,
        events: Vec<String>,
        /// A file call that answers not-ok, by effect type and path.
        fail_file: Option<(String, String)>,
        /// Files the app writes while the overwrite runs: after this event, this file, this many bytes.
        written_meanwhile: Vec<(String, String, usize)>,
        /// A file whose delete answers ok and leaves it.
        stays: Option<String>,
        /// The most files a state held at once.
        files_held: usize,
        fail_on: Option<String>,
        /// A key the platform's key store does not give up, though the step that destroys it goes on.
        key_stays: bool,
        /// The writes of the clear's record asked for so far, its removal included, and which of them, from 0, find the disk full.
        record_writes: usize,
        full_at: Vec<usize>,
        corrupt_on_write: bool,
        counter: u8,
        last_key: String,
    }

    const RECORD: &str = "np.migration.clear-progress";
    const MARKER: &str = "np.migration.cleared";

    /// What the random bytes of an overwrite are here. No file starts with a byte of it.
    const OVERWRITTEN: u8 = 0x99;

    const KEYED: [&str; 3] = ["protocols", "sessionHistory", "limitsProfiles"];

    fn phone(adapter: &[&str], seed: u8) -> Phone {
        Phone {
            adapter: adapter.iter().map(|s| s.to_string()).collect(),
            key_items: KEYED.iter().map(|s| s.to_string()).collect(),
            counter: seed,
            ..Default::default()
        }
    }

    const ADAPTER: [&str; 1] = ["withdrawalState"];
    const SECRET: &str = "a long enough passphrase";
    const ATOMIC: fn() -> Value = || json!({ "id": "memory", "atomicClaim": true, "direct": false, "authenticatedPairing": true });

    fn ask(v: Value) -> Value {
        serde_json::from_str(&migration_json(&v.to_string()).unwrap()).unwrap()
    }

    fn keys_of(item: &str) -> Vec<String> {
        ask(json!({ "op": "itemKeys" }))["carried"][item].as_array().unwrap().iter().map(|k| k.as_str().unwrap().to_string()).collect()
    }

    fn perform(e: &Value, route: &mut Route, p: &mut Phone, secret: &str) -> Value {
        match e["type"].as_str().unwrap() {
            "random" => {
                let n = e["bytes"].as_u64().unwrap() as usize;
                let bytes: Vec<u8> = (0..n).map(|_| { p.counter = p.counter.wrapping_mul(31).wrapping_add(7); p.counter }).collect();
                json!({ "bytes": bytes.iter().map(|b| format!("{b:02x}")).collect::<String>() })
            }
            "now" => json!({ "seconds": NOW }),
            "deriveKey" => {
                // What every driver does: the core's own derivation over the secret the driver holds.
                let secret_hex: String = secret.bytes().map(|b| format!("{b:02x}")).collect();
                let k = ask(json!({ "op": "deriveBundleKey", "secret": secret_hex, "kdf": e["kdf"] }));
                assert_eq!(k["ok"], true, "{k}");
                p.last_key = k["key"].as_str().unwrap().to_string();
                json!({ "key": p.last_key })
            }
            "readKeys" => {
                let mut m = serde_json::Map::new();
                for k in e["keys"].as_array().unwrap() {
                    if let Some(v) = p.kv.get(k.as_str().unwrap()) {
                        m.insert(k.as_str().unwrap().into(), json!(v));
                    }
                }
                json!({ "values": m })
            }
            "writeKeys" => {
                if e["set"].get(RECORD).is_some() || e["remove"].as_array().unwrap().contains(&json!(RECORD)) {
                    p.record_writes += 1;
                    if p.full_at.contains(&(p.record_writes - 1)) {
                        // A store throws when it cannot write. A driver answers that only for a write it was asked to see into storage.
                        return if e["durable"] == true { json!({ "failed": true }) } else { json!({ "thrown": true }) };
                    }
                }
                for k in e["remove"].as_array().unwrap() {
                    p.kv.remove(k.as_str().unwrap());
                }
                for (k, v) in e["set"].as_object().unwrap() {
                    let text = if p.corrupt_on_write { "garbled".to_string() } else { v.as_str().unwrap().to_string() };
                    p.kv.insert(k.clone(), text);
                }
                json!({ "ok": true })
            }
            "readItems" => {
                let mut m = serde_json::Map::new();
                for n in e["names"].as_array().unwrap() {
                    if let Some(v) = p.items.get(n.as_str().unwrap()) {
                        m.insert(n.as_str().unwrap().into(), v.clone());
                    }
                }
                json!({ "items": m })
            }
            "applyItem" => {
                p.items.insert(e["name"].as_str().unwrap().into(), e["value"].clone());
                json!({ "ok": true })
            }
            "objectGet" | "objectPut" | "objectCreate" | "objectDelete" | "objectList" | "objectSpace"
                if route.fail_object.as_deref() == e["type"].as_str() =>
            {
                json!({ "failed": true })
            }
            "objectGet" => json!({ "data": route.objects.get(e["name"].as_str().unwrap()) }),
            "objectPut" => {
                route.objects.insert(e["name"].as_str().unwrap().into(), e["data"].as_str().unwrap().into());
                json!({ "ok": true })
            }
            "objectCreate" => {
                let name = e["name"].as_str().unwrap().to_string();
                let created = !route.objects.contains_key(&name);
                if created { route.objects.insert(name, e["data"].as_str().unwrap().into()); }
                json!({ "created": created })
            }
            "getBundle" => { route.route_calls += 1; json!({ "bundle": route.bundle }) }
            "putBundle" => { route.route_calls += 1; route.bundle = e["bundle"].as_str().map(String::from); json!({ "ok": true }) }
            "readClaim" => { route.route_calls += 1; json!({ "claim": route.claim }) }
            "releaseClaim" => { route.route_calls += 1; route.claim = None; json!({ "ok": true }) }
            "createClaim" => {
                route.route_calls += 1;
                let created = route.claim.is_none();
                if created { route.claim = Some(e["claim"].clone()); }
                json!({ "created": created })
            }
            "writeConfirmation" => {
                route.route_calls += 1;
                if route.drop_confirmations > 0 { route.drop_confirmations -= 1; } else { route.confirmation = Some(e["confirmation"].clone()); }
                json!({ "ok": true })
            }
            "readConfirmation" => { route.route_calls += 1; json!({ "confirmation": route.confirmation }) }
            "runClearStep" => {
                let step = e["step"].as_str().unwrap().to_string();
                assert!(
                    ["destroyEncryptionKey", "forgetPairingRecord"].contains(&step.as_str()),
                    "the host is asked only for the platform's own steps, not '{step}'"
                );
                if p.fail_on.as_deref() == Some(step.as_str()) { return json!({ "ok": false }); }
                p.events.push(format!("run:{step}"));
                let kept = p.key_stays && step == "destroyEncryptionKey";
                p.ran.push(step);
                json!({ "ok": true, "keyKept": kept })
            }
            "listFiles" => json!({ "files": p.files.iter().map(|(path, b)| json!({ "path": path, "size": b.len() })).collect::<Vec<_>>() }),
            "overwriteFile" | "syncFile" | "deleteFile" => {
                let (kind, path) = (e["type"].as_str().unwrap().to_string(), e["path"].as_str().unwrap().to_string());
                if p.fail_file.as_ref().is_some_and(|(k, f)| *k == kind && *f == path) {
                    return json!({ "ok": false });
                }
                let event = match kind.as_str() {
                    "overwriteFile" => {
                        let (off, len, random) = (e["offset"].as_u64().unwrap() as usize, e["length"].as_u64().unwrap() as usize, e["random"].as_u64().unwrap());
                        p.files.get_mut(&path).unwrap()[off..off + len].fill(OVERWRITTEN);
                        format!("write:{path}:{off}:{len}:{random}")
                    }
                    "syncFile" => format!("sync:{path}"),
                    _ => {
                        let held = if p.stays.as_ref() == Some(&path) { p.files.get(&path).cloned() } else { p.files.remove(&path) };
                        assert!(held.unwrap().iter().all(|b| *b == OVERWRITTEN), "{path} is deleted with bytes that were never overwritten");
                        format!("delete:{path}")
                    }
                };
                for (_, path, size) in p.written_meanwhile.extract_if(.., |(after, ..)| *after == event) {
                    p.files.insert(path, vec![0xEE; size]);
                }
                p.events.push(event);
                json!({ "ok": true })
            }
            other => panic!("unknown effect {other}"),
        }
    }

    /// Drive a flow to its end, and check on every turn that no state holds the secret or the key (SWR-MG-02).
    fn run(flow: &str, params: Value, route: &mut Route, p: &mut Phone, secret: &str) -> Value {
        drive(flow, params, route, p, secret, 400).expect("a flow did not end")
    }

    /// The same for no more than `effects` of its effects. `None` when it had not ended by then: the app was killed there.
    fn drive(flow: &str, params: Value, route: &mut Route, p: &mut Phone, secret: &str, effects: usize) -> Option<Value> {
        let mut a = ask(json!({ "op": "flow", "flow": flow, "params": params }));
        for _ in 0..effects {
            if let Some(d) = a.get("done") {
                return Some(d.clone());
            }
            let state = a["state"].clone();
            let text = state.to_string();
            assert!(!text.contains(secret), "the secret is in a flow state");
            assert!(p.last_key.is_empty() || !text.contains(&p.last_key), "the key is in a flow state");
            p.files_held = p.files_held.max(state["wipe"]["files"].as_array().map_or(0, Vec::len));
            let result = perform(&a["effect"], route, p, secret);
            if result["thrown"] == true {
                return Some(json!({ "ok": false, "reason": "step_failed" })); // what every app makes of a store that throws
            }
            a = ask(json!({ "op": "flow", "flow": flow, "state": state, "result": result }));
        }
        a.get("done").cloned()
    }

    /// What a phone holds that a migration may carry: everything but its own record of the bundle it sealed (`SWR-MG-08`).
    fn carried(p: &Phone) -> BTreeMap<String, String> {
        p.kv.iter().filter(|(k, _)| *k != "np.migration.pending-clear").map(|(k, v)| (k.clone(), v.clone())).collect()
    }

    /// A phone whose restore was refused after the bundle opened: it has recorded the epoch it saw (`SWR-MG-29`) and holds
    /// nothing else, so nothing of the bundle was applied.
    fn holds_only_the_epoch(p: &Phone) -> bool {
        p.kv.keys().map(String::as_str).collect::<Vec<_>>() == [SEEN_EPOCH_KEY]
    }

    fn fill(p: &mut Phone) {
        for item in KEYED {
            for k in keys_of(item) {
                p.kv.insert(k.clone(), format!("value-of-{k}"));
            }
        }
    }

    fn params(p: &Phone, extra: Value) -> Value {
        let mut v = json!({ "route": ATOMIC(), "hostItems": p.adapter, "keyItems": p.key_items });
        for (k, e) in extra.as_object().into_iter().flatten() {
            v[k] = e.clone();
        }
        v
    }

    fn backup(kind: &str, route: &mut Route, p: &mut Phone, route_json: Value) -> Value {
        let params = params(p, json!({ "kind": kind, "method": "passphrase", "route": route_json }));
        run("backup", params, route, p, SECRET)
    }

    fn restore(route: &mut Route, p: &mut Phone, secret: &str) -> Value {
        let params = params(p, json!({}));
        run("restore", params, route, p, secret)
    }

    // ── the warranty owner's bundle (`REQ-SHDR-10` (p), (s)) ──

    const OWNER_KEYS: [&str; 2] = ["np.warranty-owner.records", "np.warranty-owner.decisions"];
    const ID: &str = "0123456789abcdef0123456789abcdef";
    const OWNERS: &str = "np-owner-bundle-0123456789abcdef0123456789abcdef.npbk";

    fn owner_params(extra: Value) -> Value {
        let mut v = json!({ "kind": "owner", "route": { "id": "folder", "atomicClaim": false }, "keyItems": ["warrantyOwnerRecords"], "hostItems": [], "objectStore": true, "ownerBundle": OWNERS });
        for (k, e) in extra.as_object().into_iter().flatten() {
            v[k] = e.clone();
        }
        v
    }

    fn owner_backup(route: &mut Route, p: &mut Phone) -> Value {
        run("backup", owner_params(json!({ "method": "recoveryCode" })), route, p, SECRET)
    }

    fn user_backup(route: &mut Route, p: &mut Phone) -> Value {
        run("backup", params(p, json!({ "kind": "uhdr", "method": "passphrase", "objectStore": true })), route, p, SECRET)
    }

    fn with_owner_choices(p: &mut Phone) {
        for k in OWNER_KEYS {
            p.kv.insert(k.into(), owner_value(k));
        }
        p.kv.insert(super::OWNER_BUNDLE_ID_KEY.into(), ID.into());
    }

    fn owner_value(k: &str) -> String {
        format!("#salt\tab\ncd\tvalue-of-{k}")
    }

    // @verifies REQ-SHDR-10#s
    // @verifies REQ-SHDR-10#f
    #[test]
    fn the_owners_bundle_and_a_users_share_a_medium_and_neither_replaces_the_other() {
        let (mut route, mut old) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut old);
        with_owner_choices(&mut old);
        assert_eq!(user_backup(&mut route, &mut old)["ok"], true);
        let users = route.objects.clone();
        let done = owner_backup(&mut route, &mut old);
        assert_eq!((done["ok"].clone(), done["written"].clone()), (json!(true), json!(["warrantyOwnerRecords"])), "{done}");
        assert_eq!(route.objects.len(), users.len() + 1, "one object of its own");
        assert!(users.iter().all(|(n, b)| route.objects.get(n) == Some(b)), "the user's backup is left as it was");
        let owners = route.objects.get(OWNERS).cloned();
        assert_eq!(user_backup(&mut route, &mut old)["ok"], true);
        assert_eq!(route.objects.get(OWNERS).cloned(), owners, "and so is the owner's");

        let mut fresh = phone(&ADAPTER, 2);
        let r = run("restore", owner_params(json!({})), &mut route, &mut fresh, SECRET);
        assert_eq!((r["ok"].clone(), r["restored"].clone()), (json!(true), json!(["warrantyOwnerRecords"])), "{r}");
        for k in OWNER_KEYS {
            assert_eq!(fresh.kv[k], owner_value(k));
        }
        assert!(fresh.kv.keys().all(|k| k.starts_with("np.warranty-owner.")), "nothing of a user's came with it");
    }

    // @verifies REQ-SHDR-10#s
    #[test]
    fn the_owners_backups_and_a_users_are_counted_apart() {
        let (mut route, mut p) = (Route::default(), phone(&ADAPTER, 3));
        fill(&mut p);
        with_owner_choices(&mut p);
        user_backup(&mut route, &mut p);
        for _ in 0..3 {
            owner_backup(&mut route, &mut p);
        }
        assert_eq!((p.kv[SEEN_EPOCH_KEY].as_str(), p.kv["np.warranty-owner.seen-epoch"].clone()), ("1", format!("{ID}:3")));
        let r = run("restore", params(&p, json!({ "objectStore": true })), &mut route, &mut p, SECRET);
        assert_eq!(r["ok"], true, "the user's own latest backup still opens here: {r}");
        for _ in 0..5 {
            user_backup(&mut route, &mut p);
        }
        p.kv.remove("np.warranty-owner.records");
        assert_eq!(run("restore", owner_params(json!({})), &mut route, &mut p, SECRET)["ok"], true, "and so does the owner's");

        let older = route.objects[OWNERS].clone();
        assert_eq!(owner_backup(&mut route, &mut p)["ok"], true, "a restored bundle is one this device may replace");
        route.objects.insert(OWNERS.into(), older);
        p.kv.remove("np.warranty-owner.records");
        assert_eq!(run("restore", owner_params(json!({})), &mut route, &mut p, SECRET)["reason"], "older_bundle");
    }

    // @verifies REQ-SHDR-10#s
    #[test]
    fn with_no_owner_record_to_read_nothing_is_written_and_an_earlier_bundle_stays() {
        let (mut route, mut p) = (Route::default(), phone(&ADAPTER, 4));
        with_owner_choices(&mut p);
        owner_backup(&mut route, &mut p);
        let before = (route.objects.clone(), p.kv["np.warranty-owner.seen-epoch"].clone());
        // As the owner's keys read while the owner is not logged in; a decision with no record beside it counts for nothing.
        // So does the value as the last helmet passed on leaves it: a salt, and no helmet.
        p.kv.insert(OWNER_KEYS[0].into(), "#salt\tab".into());
        assert_eq!(owner_backup(&mut route, &mut p)["reason"], "nothing_to_back_up");
        for gone in OWNER_KEYS {
            p.kv.remove(gone);
            assert_eq!(owner_backup(&mut route, &mut p)["reason"], "nothing_to_back_up");
        }
        assert_eq!(before, (route.objects.clone(), p.kv["np.warranty-owner.seen-epoch"].clone()));
    }

    // @verifies REQ-SHDR-10#s
    // @verifies REQ-SW03-48#f
    #[test]
    fn each_owners_bundle_is_an_object_of_its_own_and_only_a_well_formed_name_is_one() {
        let (mut route, mut p) = (Route::default(), phone(&ADAPTER, 4));
        with_owner_choices(&mut p);
        owner_backup(&mut route, &mut p);
        let earlier = route.objects[OWNERS].clone();
        let next = ask(json!({ "op": "ownerBundleName", "id": "f".repeat(32) }))["name"].as_str().unwrap().to_string();
        let params = |name: &str| owner_params(json!({ "method": "recoveryCode", "ownerBundle": name }));
        assert_eq!(run("backup", params(&next), &mut route, &mut p, SECRET)["ok"], true, "nothing stands under the new name");
        assert_eq!(route.objects[OWNERS], earlier, "the earlier holder's is left as it was");
        assert_eq!(route.objects.len(), 2);
        let before = route.objects.clone();
        for bad in ["np-migration-bundle.npbk", "np-owner-bundle-.npbk", "np-owner-bundle-0123456789ABCDEF0123456789abcdef.npbk", "np-owner-bundle-0123456789abcdef0123456789abcdef (1).npbk", ""] {
            for flow in ["backup", "inspect", "restore"] {
                assert_eq!(run(flow, params(bad), &mut route, &mut p, SECRET)["reason"], "no_bundle", "{flow} {bad}");
            }
        }
        assert_eq!(route.objects, before);
        assert_eq!(ask(json!({ "op": "ownerBundleName", "id": "../x" }))["name"], Value::Null);
    }

    // @verifies REQ-SHDR-10#s
    // @verifies REQ-SW03-48#f
    #[test]
    fn an_empty_first_backup_is_written_when_asked_for_and_never_over_another() {
        let (mut route, mut p) = (Route::default(), phone(&ADAPTER, 4));
        let first = owner_params(json!({ "method": "recoveryCode", "evenIfEmpty": true }));
        // What an ended custody leaves: a salt with no helmet, and an earlier holder's decisions. Neither is the new holder's.
        p.kv.insert(OWNER_KEYS[0].into(), "#salt\tab".into());
        p.kv.insert(OWNER_KEYS[1].into(), "the earlier holder's".into());
        assert_eq!(owner_backup(&mut route, &mut p)["reason"], "nothing_to_back_up");
        assert_eq!(run("backup", first.clone(), &mut route, &mut p, SECRET)["ok"], true);
        let mut fresh = phone(&ADAPTER, 5);
        let skipped = run("restore", owner_params(json!({ "skipEmpty": true })), &mut route, &mut fresh, SECRET);
        assert_eq!((skipped["empty"].clone(), fresh.kv.len()), (json!(true), 0), "{skipped}");
        assert_eq!(run("restore", owner_params(json!({})), &mut route, &mut fresh, SECRET)["ok"], true, "it opens, with nothing in it");
        assert!(OWNER_KEYS.iter().all(|k| !fresh.kv.contains_key(*k)), "so a fuller one may still be restored here");
        with_owner_choices(&mut p);
        assert_eq!(owner_backup(&mut route, &mut p)["ok"], true, "the next one takes its place");
        let full = route.objects.clone();
        for k in OWNER_KEYS {
            p.kv.remove(k);
        }
        assert_eq!(run("backup", first, &mut route, &mut p, SECRET)["reason"], "nothing_to_back_up");
        assert_eq!(route.objects, full);
    }

    // @verifies REQ-SHDR-10#s
    #[test]
    fn another_devices_bundle_is_replaced_only_on_the_owners_word() {
        let (mut route, mut a, mut b) = (Route::default(), phone(&ADAPTER, 8), phone(&ADAPTER, 9));
        with_owner_choices(&mut a);
        with_owner_choices(&mut b);
        owner_backup(&mut route, &mut a);
        let (theirs, before) = (route.objects.clone(), b.kv.clone());
        assert_eq!(owner_backup(&mut route, &mut b)["reason"], "owner_bundle_present");
        assert_eq!((&route.objects, &b.kv), (&theirs, &before), "nothing was changed");

        // A write that fails leaves the bundle that was there, and this device may still replace that one.
        route.fail_object = Some("objectPut".into());
        assert_eq!(owner_backup(&mut route, &mut a)["reason"], "route_unavailable");
        route.fail_object = None;
        assert_eq!(owner_backup(&mut route, &mut a)["ok"], true);

        let replace = owner_params(json!({ "method": "recoveryCode", "replaceOther": true }));
        assert_eq!(run("backup", replace, &mut route, &mut b, SECRET)["ok"], true);
        assert_eq!(owner_backup(&mut route, &mut b)["ok"], true, "it is this device's own now");
        assert_eq!(owner_backup(&mut route, &mut a)["reason"], "owner_bundle_present", "and the other device's no longer");
    }

    // @verifies REQ-SHDR-10#s
    #[test]
    fn a_device_knows_its_own_bundle_at_every_place_and_under_every_code() {
        let (mut folder, mut stick, mut p) = (Route::default(), Route::default(), phone(&ADAPTER, 8));
        with_owner_choices(&mut p);
        for _ in 0..2 {
            assert_eq!(owner_backup(&mut folder, &mut p)["ok"], true);
            assert_eq!(owner_backup(&mut stick, &mut p)["ok"], true);
        }
        // Each backup here has a salt of its own, as each new code has.
        assert_eq!(p.kv[super::OWNER_KNOWN_BUNDLES_KEY].split(' ').count(), 4);
    }

    // @verifies REQ-SHDR-10#s
    #[test]
    fn a_restore_that_stopped_half_way_never_lets_the_device_replace_the_bundle_unasked() {
        let (mut route, mut old, mut new) = (Route::default(), phone(&ADAPTER, 8), phone(&ADAPTER, 9));
        with_owner_choices(&mut old);
        owner_backup(&mut route, &mut old);
        let full = route.objects.clone();
        assert_eq!(run("restore", owner_params(json!({})), &mut route, &mut new, SECRET)["ok"], true);
        // As it stands when the write of the record itself did not happen: the name is here, and no helmet.
        new.kv.remove(OWNER_KEYS[0]);
        new.kv.remove(super::OWNER_KNOWN_BUNDLES_KEY);
        with_owner_choices(&mut new);
        assert_eq!(owner_backup(&mut route, &mut new)["reason"], "owner_bundle_present");
        assert_eq!(route.objects, full);
        // The order the flow writes in: the known bundles only once the records have been read back.
        let st = json!({ "step": "verifyKeys", "kind": "owner", "hash": "h", "cur": "warrantyOwnerRecords", "expect": { "k": "v" }, "queue": [], "applied": [], "notApplied": [] });
        let turn = |values: Value| ask(json!({ "op": "flow", "flow": "restore", "state": st, "result": { "values": values } }));
        assert_eq!(turn(json!({}))["done"]["reason"], "verify_failed");
        assert_eq!(turn(json!({ "k": "v" }))["effect"]["set"], json!({ super::OWNER_KNOWN_BUNDLES_KEY: "h" }));
    }

    // @verifies REQ-SHDR-10#s
    #[test]
    fn the_count_of_one_owners_bundle_refuses_no_other_owners() {
        let (mut route, mut a, mut b) = (Route::default(), phone(&ADAPTER, 8), phone(&ADAPTER, 9));
        with_owner_choices(&mut a);
        for _ in 0..4 {
            owner_backup(&mut route, &mut a);
        }
        let other = "f".repeat(32);
        let theirs = json!({ "method": "recoveryCode", "ownerBundle": format!("np-owner-bundle-{other}.npbk") });
        with_owner_choices(&mut b);
        b.kv.insert(super::OWNER_BUNDLE_ID_KEY.into(), other.clone());
        assert_eq!(run("backup", owner_params(theirs.clone()), &mut route, &mut b, SECRET)["ok"], true);
        a.kv.remove(OWNER_KEYS[0]);
        assert_eq!(run("restore", owner_params(theirs), &mut route, &mut a, SECRET)["ok"], true, "its first, on a device that has counted four of another");
        assert_eq!(a.kv[super::OWNER_SEEN_EPOCH_KEY], format!("{ID}:4 {other}:1"));
        for bad in ["4", "a:b", "", "x:1 "] {
            b.kv.insert(super::OWNER_SEEN_EPOCH_KEY.into(), bad.into());
            assert_eq!(owner_backup(&mut route, &mut b)["reason"], "step_failed", "{bad:?} is no list of counts");
        }
    }

    // @verifies REQ-SHDR-10#s
    #[test]
    fn a_restore_writes_the_owners_record_last_so_one_that_stops_half_way_can_be_run_again() {
        let set = json!({ OWNER_KEYS[0]: "r", OWNER_KEYS[1]: "d", "np.warranty-owner.bundle-id": "i" });
        let st = json!({ "step": "ownerFree", "kind": "owner", "queue": ["warrantyOwnerRecords"], "keyItems": ["warrantyOwnerRecords"], "items": { "warrantyOwnerRecords": set } });
        let r = migration_json(&json!({ "op": "flow", "flow": "restore", "state": st, "result": { "values": {} } }).to_string()).unwrap();
        let effect = &r[r.find("\"set\"").unwrap()..];
        for k in [OWNER_KEYS[1], "np.warranty-owner.bundle-id"] {
            assert!(effect.find(k).unwrap() < effect.find(OWNER_KEYS[0]).unwrap(), "the record is what makes a device refuse a restore");
        }
    }

    // @verifies REQ-SHDR-10#s
    // @verifies REQ-SHDR-09#d
    #[test]
    fn a_restore_never_writes_over_an_owners_record_here() {
        let (mut route, mut p) = (Route::default(), phone(&ADAPTER, 7));
        with_owner_choices(&mut p);
        owner_backup(&mut route, &mut p);
        // A consent revoked since the backup, and a helmet passed on since it: the value stays, with no helmet in it.
        for since in ["revoked", "#salt\tab"] {
            p.kv.insert(OWNER_KEYS[0].into(), since.into());
            p.last_key.clear();
            let before = p.kv.clone();
            assert_eq!(run("restore", owner_params(json!({})), &mut route, &mut p, SECRET)["reason"], "owner_records_present");
            assert_eq!(p.kv, before);
            assert!(p.last_key.is_empty(), "refused before the code is asked for");
        }
        // A record made while the key was being derived is found too.
        let st = json!({ "step": "ownerFree", "kind": "owner", "queue": ["warrantyOwnerRecords"] });
        let r = ask(json!({ "op": "flow", "flow": "restore", "state": st, "result": { "values": { "np.warranty-owner.records": "new" } } }));
        assert_eq!(r["done"]["reason"], "owner_records_present");
    }

    // @verifies REQ-SHDR-10#s
    #[test]
    fn an_owners_bundle_opens_only_where_it_is_asked_for_and_a_users_never_there() {
        let (mut route, mut p) = (Route::default(), phone(&ADAPTER, 5));
        fill(&mut p);
        with_owner_choices(&mut p);
        user_backup(&mut route, &mut p);
        owner_backup(&mut route, &mut p);
        // Each put under the other's name, as a person who picks the wrong file does.
        let (user, owner) = (route.objects["np-migration-bundle.npbk"].clone(), route.objects[OWNERS].clone());
        route.objects.insert("np-migration-bundle.npbk".into(), owner);
        route.objects.insert(OWNERS.into(), user);
        for flow in ["inspect", "restore"] {
            let mut fresh = phone(&ADAPTER, 6);
            for ps in [params(&fresh, json!({ "objectStore": true })), owner_params(json!({}))] {
                assert_eq!(run(flow, ps, &mut route, &mut fresh, SECRET)["reason"], "wrong_kind", "{flow}");
            }
            assert!(fresh.last_key.is_empty(), "no secret was tried on it");
            assert!(fresh.kv.is_empty(), "and nothing was written");
        }
    }

    /// The automatic backup seals every bundle under the one salt its kept key was derived under (`OI-PRIV-65` (2)), and the
    /// bundle still restores with the passphrase alone. A block the core would not make for the method is refused before
    /// anything is read or written.
    // @verifies SWR-MG-32#i
    #[test]
    fn a_backup_started_with_a_fixed_kdf_seals_under_it_and_restores_with_the_passphrase() {
        let (mut route, mut old, mut new) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50));
        fill(&mut old);
        let fixed = ask(json!({ "op": "bundleKdf", "method": "passphrase", "salt": "6b".repeat(32) }))["kdf"].clone();
        let header = |route: &Route| ask(json!({ "op": "readBundleHeader", "bundle": route.bundle.clone().unwrap() }));
        for _ in 0..2 {
            let params = params(&old, json!({ "kind": "uhdr", "method": "passphrase", "route": ATOMIC(), "kdf": fixed }));
            assert_eq!(run("backup", params, &mut route, &mut old, SECRET)["ok"], true);
            assert_eq!(header(&route)["kdf"], fixed, "the bundle is sealed under the fixed salt, every time");
        }
        assert_eq!(restore(&mut route, &mut new, SECRET)["ok"], true, "the passphrase alone restores it");

        let before = route.bundle.clone();
        let other = ask(json!({ "op": "bundleKdf", "method": "recoveryCode", "salt": "6b".repeat(32) }))["kdf"].clone();
        let mut cheaper = fixed.clone();
        cheaper["memoryKiB"] = json!(8);
        for bad in [other, cheaper, json!({ "salt": 5 })] {
            let params = params(&old, json!({ "kind": "uhdr", "method": "passphrase", "route": ATOMIC(), "kdf": bad }));
            // Refused at the start: a `done` with `step_failed`, or an error for a block with no salt at all. Never an effect.
            match crate::secret_io::test_support::migration_json(&json!({ "op": "flow", "flow": "backup", "params": params }).to_string()) {
                Ok(text) => {
                    let first: Value = serde_json::from_str(&text).unwrap();
                    assert_eq!(first["done"]["reason"], "step_failed", "{first}");
                }
                Err(e) => assert!(e.contains("salt"), "{e}"),
            }
        }
        assert_eq!(route.bundle, before, "nothing was written");
    }

    // @verifies SWR-MG-07
    #[test]
    fn a_migration_backup_removes_the_marker_of_the_bundle_it_replaces_and_keeps_one_for_its_own() {
        let (mut route, mut old, mut first, mut second) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50), phone(&ADAPTER, 90));
        fill(&mut old);
        backup("migrate", &mut route, &mut old, ATOMIC());
        assert_eq!(restore(&mut route, &mut first, SECRET)["ok"], true);
        assert!(route.claim.is_some(), "the first migration's claim stands until released");
        // A new migration backup to the same place: the earlier bundle's marker goes, so the new bundle is not refused.
        let done = backup("migrate", &mut route, &mut old, ATOMIC());
        assert_eq!(done["ok"], true, "{done}");
        assert!(route.claim.is_none(), "the earlier bundle's marker is removed");
        assert_eq!(restore(&mut route, &mut second, SECRET)["ok"], true);
        // A marker for the bundle now on the place is not touched by a backup that did not write that bundle.
        let before = route.claim.clone();
        assert!(before.is_some());
        // A health-data backup takes no part: it is never claimed and leaves a marker alone.
        let mut uhdr = Route::default();
        uhdr.claim = Some(json!({"token":"x","bundleHash":"00","tag":"aa"}));
        backup("uhdr", &mut uhdr, &mut old, ATOMIC());
        assert!(uhdr.claim.is_some());
    }

    // @verifies SWR-MG-07
    #[test]
    fn a_planted_marker_is_refused_as_unauthentic_and_left_in_place() {
        let (mut route, mut old, mut fresh) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50));
        fill(&mut old);
        backup("migrate", &mut route, &mut old, ATOMIC());
        let planted = json!({"token":"anyone","bundleHash":"00"});
        route.claim = Some(planted.clone());
        let r = restore(&mut route, &mut fresh, SECRET);
        assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("claim_unauthentic")));
        assert_eq!(route.claim, Some(planted), "the restore does not touch it");
        assert!(holds_only_the_epoch(&fresh));
        // A claim a key holder made is claimed, not planted.
        let (mut other, mut first) = (Route::default(), phone(&ADAPTER, 90));
        backup("migrate", &mut other, &mut old, ATOMIC());
        assert_eq!(restore(&mut other, &mut first, SECRET)["ok"], true);
        assert_eq!(restore(&mut other, &mut fresh, SECRET)["reason"], "claimed");
    }

    // @verifies SWR-MG-02
    // @verifies SWR-MG-08
    #[test]
    fn a_migration_moves_every_carried_item_and_the_route_holds_ciphertext_a_claim_and_a_confirmation() {
        let (mut route, mut old, mut fresh) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50));
        fill(&mut old);
        let done = backup("migrate", &mut route, &mut old, ATOMIC());
        assert_eq!(done["ok"], true, "{done}");
        let bytes = route.bundle.clone().unwrap();
        assert!(!bytes.contains(&"value-of-np.session.history".bytes().map(|b| format!("{b:02x}")).collect::<String>()), "plaintext on the route");

        let r = restore(&mut route, &mut fresh, SECRET);
        assert_eq!(r["ok"], true, "{r}");
        assert_eq!(fresh.kv, carried(&old));
        assert_eq!(r["confirmed"], true);
        let confirmation = route.confirmation.clone().unwrap();
        assert_eq!(confirmation.as_object().unwrap().keys().map(String::as_str).collect::<Vec<_>>(), ["bundleHash", "tag"], "the hash, the tag and nothing else");
        assert_eq!(confirmation["bundleHash"], done["bundleHash"]);
        // The old phone recorded the same tag when it sealed the bundle, and kept the tag, not the key.
        let record: Value = serde_json::from_str(&old.kv["np.migration.pending-clear"]).unwrap();
        assert_eq!(record, confirmation);
        assert!(!fresh.kv.contains_key("np.migration.pending-clear"), "the record never moves");
        let claim = route.claim.clone().unwrap();
        assert_eq!(claim.as_object().unwrap().keys().map(String::as_str).collect::<Vec<_>>(), ["bundleHash", "tag", "token"]);
    }

    // @verifies SWR-MG-01
    #[test]
    fn only_the_keys_of_a_carried_item_move_and_per_install_keys_never_do() {
        let (mut route, mut old, mut fresh) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50));
        fill(&mut old);
        for k in ["np.research.device-token", "np.warranty.consent-granted", "ble.last-hub-id", "np.consumable.snooze-counts"] {
            old.kv.insert(k.into(), "secret-to-this-phone".into());
        }
        backup("migrate", &mut route, &mut old, ATOMIC());
        assert_eq!(restore(&mut route, &mut fresh, SECRET)["ok"], true);
        for k in ["np.research.device-token", "np.warranty.consent-granted", "ble.last-hub-id", "np.consumable.snooze-counts"] {
            assert!(!fresh.kv.contains_key(k), "{k} must not move");
        }
        assert_eq!(fresh.kv.len(), carried(&old).len() - 4);
    }

    // @verifies SWR-MG-03
    // @verifies SWR-MG-07
    #[test]
    fn the_nightly_backup_leaves_out_protocols_and_limits_and_is_never_claimed() {
        let (mut route, mut old, mut fresh) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50));
        fill(&mut old);
        let rj = json!({ "id": "usb", "atomicClaim": false, "direct": false, "authenticatedPairing": true });
        let done = backup("uhdr", &mut route, &mut old, rj);
        assert_eq!(done["ok"], true, "{done}");
        let written: Vec<&str> = done["written"].as_array().unwrap().iter().map(|v| v.as_str().unwrap()).collect();
        assert_eq!(written, ["sessionHistory"]);
        assert!(done["omitted"].as_array().unwrap().iter().any(|v| v == "protocols"));

        let r = restore(&mut route, &mut fresh, SECRET);
        assert_eq!(r["ok"], true, "{r}");
        assert!(!fresh.kv.contains_key("np.user-protocols.npps") && fresh.kv.contains_key("np.session.history"));
        assert!(route.claim.is_none(), "a UHDR-only bundle is not claimed");
        assert_eq!((r["confirmed"].clone(), r["askConsent"].clone(), r["tellConsentNotRestored"].clone()), (json!(false), json!(true), json!(true)));
        assert!(route.confirmation.is_none());
    }

    // @verifies SWR-MG-10
    #[test]
    fn a_route_without_an_atomic_claim_cannot_carry_a_migration_and_nothing_is_written() {
        let (mut route, mut old) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut old);
        let r = backup("migrate", &mut route, &mut old, json!({ "id": "usb", "atomicClaim": false }));
        assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("route_not_offered")));
        assert!(route.bundle.is_none());
    }

    // @verifies SWR-MG-07
    #[test]
    fn a_wrong_secret_opens_nothing_and_does_not_take_the_claim() {
        let (mut route, mut old, mut fresh) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50));
        fill(&mut old);
        backup("migrate", &mut route, &mut old, ATOMIC());
        let r = restore(&mut route, &mut fresh, "a different passphrase");
        assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("authentication_failed")));
        assert!(route.claim.is_none(), "a typing slip must not leave a claim only the person can release");
        assert!(fresh.kv.is_empty());
    }

    // @verifies SWR-MG-07
    #[test]
    fn a_second_phone_cannot_restore_a_claimed_bundle_until_the_person_releases_it() {
        let (mut route, mut old, mut first, mut second) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50), phone(&ADAPTER, 90));
        fill(&mut old);
        backup("migrate", &mut route, &mut old, ATOMIC());
        assert_eq!(restore(&mut route, &mut first, SECRET)["ok"], true);
        let r = restore(&mut route, &mut second, SECRET);
        assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("claimed")));
        assert!(holds_only_the_epoch(&second));
        route.claim = None; // the person's explicit release
        assert_eq!(restore(&mut route, &mut second, SECRET)["ok"], true);
    }

    // @verifies SWR-MG-08
    #[test]
    fn a_confirmation_that_does_not_land_is_written_again_and_an_unconfirmed_restore_says_so() {
        let (mut route, mut old) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut old);
        backup("migrate", &mut route, &mut old, ATOMIC());
        route.drop_confirmations = 2;
        let r = restore(&mut route, &mut phone(&ADAPTER, 50), SECRET);
        assert_eq!(r["confirmed"], true, "the third write lands");

        let (mut route2, mut old2) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut old2);
        backup("migrate", &mut route2, &mut old2, ATOMIC());
        route2.drop_confirmations = 3;
        let r2 = restore(&mut route2, &mut phone(&ADAPTER, 50), SECRET);
        assert_eq!((r2["ok"].clone(), r2["confirmed"].clone()), (json!(true), json!(false)));
        assert!(route2.confirmation.is_none(), "no confirmation, so the old phone clears nothing");
    }

    // @verifies SWR-MG-08
    #[test]
    fn a_key_that_does_not_read_back_as_written_stops_the_restore_before_any_confirmation() {
        let (mut route, mut old) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut old);
        backup("migrate", &mut route, &mut old, ATOMIC());
        let mut fresh = phone(&ADAPTER, 50);
        fresh.corrupt_on_write = true;
        let r = restore(&mut route, &mut fresh, SECRET);
        assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("verify_failed")));
        assert!(route.confirmation.is_none());
    }

    // @verifies SWR-MG-01
    #[test]
    fn a_bundle_item_that_names_a_key_it_does_not_own_is_refused_before_any_claim_or_write() {
        // Seal a bundle by hand whose sessionHistory item carries another item's key: the core refuses it on restore.
        let mut route = Route::default();
        let salt = "5a".repeat(32);
        let kdf = ask(json!({ "op": "bundleKdf", "method": "passphrase", "salt": salt }))["kdf"].clone();
        let secret_hex: String = SECRET.bytes().map(|b| format!("{b:02x}")).collect();
        let key = ask(json!({ "op": "deriveBundleKey", "secret": secret_hex, "kdf": kdf }))["key"].clone();
        let items = json!({ "sessionHistory": { "np.session.history": "ok", "np.warranty.consent-granted": "true" } });
        let sealed = ask(json!({ "op": "sealBundle", "epoch": 1, "kind": "migrate", "key": key, "nonce": "11".repeat(12), "kdf": kdf, "items": items }));
        route.bundle = sealed["bundle"].as_str().map(String::from);
        let mut fresh = phone(&ADAPTER, 50);
        let r = restore(&mut route, &mut fresh, SECRET);
        assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("malformed")));
        assert!(route.claim.is_none() && fresh.kv.is_empty());
    }

    // @verifies SWR-MG-04
    #[test]
    fn a_restore_never_resets_a_withdrawal_and_an_item_with_nowhere_to_go_is_reported_not_applied() {
        let (mut route, mut old) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut old);
        old.items.insert("withdrawalState".into(), json!({ "blanketConsentWithdrawnAt": "2026-03-01#000001", "studyWithdrawals": { "study-a": "2026-02-01#000001" }, "categoryWithdrawals": {} }));
        backup("migrate", &mut route, &mut old, ATOMIC());

        // The new phone already holds a LATER blanket withdrawal and another study's.
        let mut fresh = phone(&ADAPTER, 50);
        fresh.items.insert("withdrawalState".into(), json!({ "blanketConsentWithdrawnAt": "2026-06-01#000001", "studyWithdrawals": { "study-b": "2026-05-01#000001" }, "categoryWithdrawals": {} }));
        let r = restore(&mut route, &mut fresh, SECRET);
        assert_eq!(r["ok"], true, "{r}");
        let merged = &fresh.items["withdrawalState"];
        assert_eq!(merged["blanketConsentWithdrawnAt"], "2026-06-01#000001");
        assert_eq!(merged["studyWithdrawals"], json!({ "study-a": "2026-02-01#000001", "study-b": "2026-05-01#000001" }));
        assert!(!fresh.items.contains_key("consentGrants"), "grants are never carried");
        assert_eq!((r["askConsent"].clone(), r["tellConsentNotRestored"].clone()), (json!(true), json!(true)));

        // A phone with nowhere to put the withdrawal records says so rather than dropping them silently.
        let (mut route, mut old) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut old);
        old.items.insert("withdrawalState".into(), json!({ "blanketConsentWithdrawnAt": "2026-03-01#000001" }));
        backup("migrate", &mut route, &mut old, ATOMIC());
        let mut bare = phone(&[], 60);
        let r = restore(&mut route, &mut bare, SECRET);
        assert_eq!(r["notApplied"], json!(["withdrawalState"]), "{r}");
    }

    // @verifies SWR-MG-05
    #[test]
    fn the_kind_and_how_the_key_was_made_are_read_before_any_secret_is_asked() {
        let (mut route, mut old) = (Route::default(), phone(&ADAPTER, 1));
        let none = run("inspect", json!({}), &mut route, &mut old, SECRET);
        assert_eq!(none["reason"], "no_bundle");
        fill(&mut old);
        backup("uhdr", &mut route, &mut old, ATOMIC());
        let found = run("inspect", json!({}), &mut route, &mut old, SECRET);
        assert_eq!((found["kind"].clone(), found["method"].clone(), found["formatVersion"].clone()), (json!("uhdr"), json!("passphrase"), json!(1)));
    }

    fn confirmed_route() -> (Route, Phone, String) {
        let (mut route, mut old) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut old);
        let hash = backup("migrate", &mut route, &mut old, ATOMIC())["bundleHash"].as_str().unwrap().to_string();
        (route, old, hash)
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    // @verifies SWR-MG-09
    #[test]
    fn the_old_phone_clears_only_after_the_matching_confirmation_key_first_and_pairing_included() {
        let (mut route, mut old, hash) = confirmed_route();
        let none = run("clear", json!({ "bundleHash": hash, "canRemoveOsBond": false }), &mut route, &mut old, SECRET);
        assert_eq!((none["ok"].clone(), none["reason"].clone()), (json!(false), json!("no_confirmation")));
        assert!(old.ran.is_empty(), "nothing is cleared without a confirmation");

        assert_eq!(restore(&mut route, &mut phone(&ADAPTER, 50), SECRET)["ok"], true);
        let other = run("clear", json!({ "bundleHash": "not-this-bundle", "canRemoveOsBond": false }), &mut route, &mut old, SECRET);
        assert_eq!(other["reason"], "other_bundle");
        assert!(old.ran.is_empty());

        let ok = run("clear", json!({ "bundleHash": hash, "canRemoveOsBond": false }), &mut route, &mut old, SECRET);
        assert_eq!((ok["ok"].clone(), ok["removeOsBond"].clone()), (json!(true), json!(true)));
        assert_eq!(old.ran[0], "destroyEncryptionKey", "the key goes first");
        assert_eq!(old.ran, ["destroyEncryptionKey", "forgetPairingRecord"], "the host does only the platform's own steps");
        // The core forgets every stored key itself, the per-install ones and the helmet id included, so no app keeps a list.
        assert_eq!(
            old.kv.keys().map(String::as_str).collect::<Vec<_>>(),
            ["np.migration.cleared"],
            "everything stored is forgotten but the proof that the clear ran; the progress key goes with the plan"
        );
    }

    // @verifies SWR-MG-29#b
    #[test]
    fn each_backup_is_sealed_one_epoch_later_and_the_phone_records_it_before_the_bundle_leaves() {
        let (mut route, mut old) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut old);
        for (n, kind) in [(1u64, "uhdr"), (2, "migrate"), (3, "uhdr")] {
            assert_eq!(backup(kind, &mut route, &mut old, ATOMIC())["ok"], true);
            assert_eq!(old.kv[SEEN_EPOCH_KEY], n.to_string(), "one count across both kinds");
            let bundle = route.bundle.clone().unwrap();
            let opened = ask(json!({ "op": "openBundle", "seenEpoch": 0, "bundle": bundle, "key": old.last_key }));
            assert_eq!(opened["epoch"], n);
        }
        // The epoch is recorded before the bundle is handed to the route: a bundle that never arrives still used its number.
        let mut route = Route { fail_object: Some("objectPut".into()), ..Default::default() };
        let b = run("backup", object_params(&old, json!({ "kind": "uhdr", "method": "passphrase" })), &mut route, &mut old, SECRET);
        assert_eq!(b["reason"], "route_unavailable");
        assert_eq!(old.kv[SEEN_EPOCH_KEY], "4");
        // The count is the phone's own and is never carried as an item: it is in the per-install list.
        let lists = ask(json!({ "op": "itemKeys" }));
        assert!(lists["perInstall"].as_array().unwrap().contains(&json!(SEEN_EPOCH_KEY)));
        assert!(lists["sealedAtRest"].as_array().unwrap().contains(&json!(SEEN_EPOCH_KEY)));
    }

    // The backup location keeps every bundle it was given and can hand back any of them (privacy review of `common/`,
    // 2026-11-15, Finding 23; `OI-PRIV-09`).
    // @verifies SWR-MG-29#c
    #[test]
    fn a_phone_handed_an_older_bundle_than_it_has_seen_refuses_it_and_changes_nothing() {
        let (mut route, mut phone_a) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut phone_a);
        backup("uhdr", &mut route, &mut phone_a, ATOMIC());
        let before_the_change = route.bundle.clone();
        phone_a.kv.insert("np.limits.global".into(), "a tighter limit, set after the first backup".into());
        backup("uhdr", &mut route, &mut phone_a, ATOMIC());
        let held = phone_a.kv.clone();

        route.bundle = before_the_change.clone();
        let r = restore(&mut route, &mut phone_a, SECRET);
        assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("older_bundle")));
        assert_eq!(phone_a.kv, held, "nothing was written");
        assert!(route.claim.is_none() && route.confirmation.is_none());

        // The same on a migration bundle: refused before any claim, so it costs the person nothing to release.
        let (mut route, mut phone_b) = (Route::default(), phone(&ADAPTER, 20));
        fill(&mut phone_b);
        backup("migrate", &mut route, &mut phone_b, ATOMIC());
        let first = route.bundle.clone();
        backup("migrate", &mut route, &mut phone_b, ATOMIC());
        route.bundle = first;
        assert_eq!(restore(&mut route, &mut phone_b, SECRET)["reason"], "older_bundle");
        assert!(route.claim.is_none(), "an older bundle takes no claim");

        // The bundle a phone last sealed opens on it again: equal is not older.
        let (mut route, mut phone_c) = (Route::default(), phone(&ADAPTER, 30));
        fill(&mut phone_c);
        backup("uhdr", &mut route, &mut phone_c, ATOMIC());
        assert_eq!(restore(&mut route, &mut phone_c, SECRET)["ok"], true);
    }

    // @verifies SWR-MG-29#c
    #[test]
    fn a_restore_records_the_epoch_it_opened_so_the_new_phone_seals_later_and_refuses_earlier() {
        let (mut route, mut old, mut fresh) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50));
        fill(&mut old);
        backup("uhdr", &mut route, &mut old, ATOMIC());
        let first = route.bundle.clone();
        backup("uhdr", &mut route, &mut old, ATOMIC());
        backup("uhdr", &mut route, &mut old, ATOMIC());
        assert_eq!(restore(&mut route, &mut fresh, SECRET)["ok"], true);
        assert_eq!(fresh.kv[SEEN_EPOCH_KEY], "3", "learned from inside the bundle, not carried as an item");
        // Now that it has seen epoch 3, the first bundle is refused on it.
        route.bundle = first;
        assert_eq!(restore(&mut route, &mut fresh, SECRET)["reason"], "older_bundle");
        // And its own next backup is later than anything the old phone sealed.
        backup("uhdr", &mut route, &mut fresh, ATOMIC());
        assert_eq!(fresh.kv[SEEN_EPOCH_KEY], "4");
    }

    // The limit of the epoch, pinned so that nothing claims more for it (`SWR-MG-29` (d)).
    // @verifies SWR-MG-29#d
    #[test]
    fn a_phone_that_has_seen_nothing_restores_an_old_bundle_and_the_old_phone_does_not_clear_against_it() {
        let (mut route, mut old, mut fresh) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50));
        fill(&mut old);
        backup("migrate", &mut route, &mut old, ATOMIC());
        let before = route.bundle.clone();
        old.items.insert("withdrawalState".into(), json!({ "blanketConsentWithdrawnAt": "2026-11-01T00:00:00Z" }));
        let latest = backup("migrate", &mut route, &mut old, ATOMIC())["bundleHash"].as_str().unwrap().to_string();

        // The backup location serves the bundle from before the withdrawal to a new phone, which has nothing to compare with.
        route.bundle = before;
        let r = restore(&mut route, &mut fresh, SECRET);
        assert_eq!(r["ok"], true, "a phone that has seen nothing cannot tell: {r}");
        assert!(fresh.items.get("withdrawalState").is_none_or(|w| w["blanketConsentWithdrawnAt"].is_null()), "the withdrawal did not arrive");

        // What still holds: the old phone clears only against the bundle it last sealed, so it keeps the newer state.
        let c = run("clear", json!({ "bundleHash": latest, "canRemoveOsBond": false }), &mut route, &mut old, SECRET);
        assert_eq!((c["ok"].clone(), c["reason"].clone()), (json!(false), json!("other_bundle")));
        assert!(old.ran.is_empty(), "the old phone is not cleared");

        // A phone after an erase has seen nothing either: the erase forgets the count with every other key.
        let (mut route, mut again) = (Route::default(), phone(&ADAPTER, 70));
        fill(&mut again);
        backup("uhdr", &mut route, &mut again, ATOMIC());
        let first = route.bundle.clone();
        backup("uhdr", &mut route, &mut again, ATOMIC());
        assert_eq!(run("clear", json!({ "erase": true, "canRemoveOsBond": true }), &mut route, &mut again, SECRET)["ok"], true);
        assert!(!again.kv.contains_key(SEEN_EPOCH_KEY));
        route.bundle = first;
        assert_eq!(restore(&mut route, &mut again, SECRET)["ok"], true);
    }

    // @verifies SWR-MG-29#c
    #[test]
    fn a_stored_epoch_that_is_not_a_count_stops_the_backup_and_the_restore_and_is_not_read_as_zero() {
        let (mut route, mut old) = (Route::default(), phone(&ADAPTER, 1));
        fill(&mut old);
        backup("uhdr", &mut route, &mut old, ATOMIC());
        for bad in ["", "garbled", "-1", "1.5", " 2", "99999999999999999999999999"] {
            old.kv.insert(SEEN_EPOCH_KEY.into(), bad.into());
            let r = restore(&mut route, &mut old, SECRET);
            assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("step_failed")), "restore with '{bad}'");
            let b = backup("uhdr", &mut route, &mut old, ATOMIC());
            assert_eq!((b["ok"].clone(), b["reason"].clone()), (json!(false), json!("step_failed")), "backup with '{bad}'");
            assert_eq!(old.kv[SEEN_EPOCH_KEY], bad, "left as found");
        }
        // The count cannot wrap round to a low number.
        old.kv.insert(SEEN_EPOCH_KEY.into(), u64::MAX.to_string());
        assert_eq!(backup("uhdr", &mut route, &mut old, ATOMIC())["reason"], "step_failed");
    }

    fn with_files(old: &mut Phone) {
        old.files.insert("a-big.db".into(), vec![0xAA; 2_500_000]);
        old.files.insert("b-empty.db".into(), vec![]);
        old.files.insert("c-small.db".into(), vec![0xCC; 100]);
    }

    // Anyone who can write to the backup location can compute the bundle hash from the ciphertext there. The old phone must
    // not clear on it (privacy review of `common/`, 2026-11-15, Finding 1).
    // @verifies SWR-MG-08
    #[test]
    fn a_confirmation_forged_at_the_backup_location_clears_nothing() {
        let (mut route, mut old, hash) = confirmed_route();
        let before = old.kv.clone();
        for forged in [json!({ "bundleHash": hash }), json!({ "bundleHash": hash, "tag": "00".repeat(32) })] {
            route.confirmation = Some(forged);
            let r = run("clear", json!({ "bundleHash": hash, "canRemoveOsBond": false }), &mut route, &mut old, SECRET);
            assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("no_confirmation")));
        }
        // A bundle put there by someone else, with a confirmation that is right for it, is not the bundle this phone sealed.
        let (mut theirs, mut attacker) = (Route::default(), phone(&ADAPTER, 77));
        fill(&mut attacker);
        let their_hash = backup("migrate", &mut theirs, &mut attacker, ATOMIC())["bundleHash"].as_str().unwrap().to_string();
        assert_eq!(restore(&mut theirs, &mut phone(&ADAPTER, 78), SECRET)["confirmed"], true);
        let r = run("clear", json!({ "bundleHash": their_hash, "canRemoveOsBond": false }), &mut theirs, &mut old, SECRET);
        assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("other_bundle")));
        // A phone that holds no record (it sealed nothing) clears against nothing.
        let mut blank = phone(&ADAPTER, 79);
        fill(&mut blank);
        let r = run("clear", json!({ "bundleHash": their_hash, "canRemoveOsBond": false }), &mut theirs, &mut blank, SECRET);
        assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("no_confirmation")));
        assert!(old.ran.is_empty() && blank.ran.is_empty());
        assert_eq!(old.kv, before, "nothing is erased");
    }

    // @verifies SWR-MG-17#a
    #[test]
    fn an_erase_runs_the_whole_plan_with_no_backup_and_no_confirmation_and_the_key_first() {
        let (mut route, mut old, _hash) = confirmed_route();
        with_files(&mut old);
        let r = run("clear", json!({ "erase": true, "canRemoveOsBond": false }), &mut route, &mut old, SECRET);
        assert_eq!(r["ok"], true, "{r}");
        assert_eq!(old.ran, ["destroyEncryptionKey", "forgetPairingRecord"], "the key first, then the pairing record");
        assert!(old.files.is_empty(), "the files are overwritten and gone");
        assert_eq!(old.kv.keys().map(String::as_str).collect::<Vec<_>>(), ["np.migration.cleared"], "every stored key is forgotten");
    }

    fn with_owner_state(old: &mut Phone) {
        old.kv.insert("np.warranty-owner.records".into(), "owner-sealed".into());
        old.kv.insert("np.warranty-owner.decisions".into(), "decisions-sealed".into());
        old.kv.insert("np.warranty-owner.role".into(), "role-sealed".into());
        old.kv.insert("np.warranty-owner.backup-key".into(), "backup-key-sealed".into());
        old.kv.insert("np.shdr.device-token".into(), "token-sealed".into());
        old.kv.insert("np.warranty-owner.seen-epoch".into(), "epoch-sealed".into());
        old.kv.insert("np.warranty-owner.bundle-id".into(), "id-sealed".into());
        old.kv.insert("np.warranty-owner.known-bundles".into(), "known-sealed".into());
        old.kv.insert("np.warranty-owner.schedule".into(), "schedule-sealed".into());
        old.files.insert(format!("files/{}{}.bin", super::OWNER_FILE_PREFIX, "ab".repeat(32)), vec![0x5A; 64]);
        old.files.insert(format!("files\\{}{}.bin.part", super::OWNER_FILE_PREFIX, "cd".repeat(32)), vec![0x5B; 8]);
        old.files.insert("shared_prefs/np-owner-key.xml".into(), vec![0x5C; 40]);
    }

    fn is_owners(name: &str) -> bool {
        name.starts_with("np.warranty-owner.") || name == "np.shdr.device-token" || name.contains(super::OWNER_FILE_PREFIX) || name.contains("np-owner-key.")
    }

    /// Everything a clear had to take is gone, and the owner's is where it was unless the clear was an erase.
    fn assert_cleared(p: &Phone, erase: bool, case: &str) {
        let user_kv: Vec<&String> = p.kv.keys().filter(|k| !is_owners(k) && *k != MARKER).collect();
        let user_files: Vec<&String> = p.files.keys().filter(|f| !is_owners(f)).collect();
        assert!(user_kv.is_empty() && user_files.is_empty(), "{case}: left {user_kv:?} {user_files:?}");
        assert!(p.kv.contains_key(MARKER), "{case}: the proof that it ran");
        let owners = p.kv.keys().filter(|k| is_owners(k)).count() + p.files.keys().filter(|f| is_owners(f)).count();
        assert_eq!(owners, if erase { 0 } else { 12 }, "{case}: what is the owner's");
    }

    fn clear_of(hash: &str) -> Value {
        json!({ "bundleHash": hash, "canRemoveOsBond": false })
    }

    /// What the next launch asks for, and the person's next try.
    fn resume(p: &mut Phone) -> Value {
        p.ran.clear();
        run("clear", json!({ "resume": true, "canRemoveOsBond": false }), &mut Route::default(), p, SECRET)
    }

    /// An old phone whose move the new phone has confirmed, holding everything a clear or an erase can meet.
    fn moved_phone() -> (Route, Phone, String) {
        let (mut route, mut old, hash) = confirmed_route();
        with_files(&mut old);
        with_owner_state(&mut old);
        assert_eq!(restore(&mut route, &mut phone(&ADAPTER, 50), SECRET)["confirmed"], true);
        (route, old, hash)
    }

    /// Records a clear can have left behind. The first two are an earlier version's: the steps it had done, and nothing before them.
    const LEFT_BEHIND: [&str; 6] = [
        "destroyEncryptionKey", "destroyEncryptionKey,overwriteAndDeleteFiles,forgetPairingRecord", "clear", "clear,destroyEncryptionKey", "erase,destroyEncryptionKey",
        "erase,key,overwriteAndDeleteFiles",
    ];

    // @verifies REQ-SHDR-10#e
    // @verifies SWR-MG-09
    // @verifies REQ-SW03-48#c
    #[test]
    #[cfg_attr(feature = "refuse-hex-keys", ignore = "uses a secret as hex text, the form SWR-MG-32 (h) refuses")]
    fn a_users_clear_leaves_the_warranty_owners_keys_and_staged_records() {
        let (mut route, mut old, hash) = confirmed_route();
        with_files(&mut old);
        with_owner_state(&mut old);
        let owner_files: Vec<String> = old.files.keys().filter(|p| is_owners(p)).cloned().collect();
        assert_eq!(restore(&mut route, &mut phone(&ADAPTER, 50), SECRET)["ok"], true);
        let r = run("clear", json!({ "bundleHash": hash, "canRemoveOsBond": false }), &mut route, &mut old, SECRET);
        assert_eq!(r["ok"], true, "{r}");
        assert_eq!(old.ran, ["destroyEncryptionKey", "forgetPairingRecord"]);
        assert_eq!(old.files.keys().cloned().collect::<Vec<_>>(), owner_files, "the user's files are gone; the owner's staged records and the file Android keeps the owner's key in stay");
        assert_eq!(
            old.kv.keys().map(String::as_str).collect::<Vec<_>>(),
            [
                "np.migration.cleared",
                "np.shdr.device-token",
                "np.warranty-owner.backup-key",
                "np.warranty-owner.bundle-id",
                "np.warranty-owner.decisions",
                "np.warranty-owner.known-bundles",
                "np.warranty-owner.records",
                "np.warranty-owner.role",
                "np.warranty-owner.schedule",
                "np.warranty-owner.seen-epoch"
            ],
            "every user and install key is forgotten and the owner's are left (OI-PRIV-63), the role record included (OI-PRIV-89)"
        );
        assert_eq!(old.kv["np.warranty-owner.records"], "owner-sealed", "left as it was");
        assert_eq!(old.kv["np.warranty-owner.role"], "role-sealed", "the role record is left as it was (REQ-SW03-48 (c))");
    }

    // @verifies SWR-MG-17#a
    #[test]
    #[cfg_attr(feature = "refuse-hex-keys", ignore = "uses a secret as hex text, the form SWR-MG-32 (h) refuses")]
    fn an_erase_forgets_the_warranty_owners_keys_and_staged_records_too() {
        let (mut route, mut old, _hash) = confirmed_route();
        with_files(&mut old);
        with_owner_state(&mut old);
        let r = run("clear", json!({ "erase": true, "canRemoveOsBond": false }), &mut route, &mut old, SECRET);
        assert_eq!(r["ok"], true, "{r}");
        assert!(old.files.is_empty(), "every file, the owner's staged records included");
        assert_eq!(old.kv.keys().map(String::as_str).collect::<Vec<_>>(), ["np.migration.cleared"], "everything the app keeps is forgotten");
    }

    // @verifies SWR-MG-17#a
    #[test]
    fn without_the_erase_flag_a_clear_still_waits_for_the_matching_confirmation() {
        let (mut route, mut old, hash) = confirmed_route();
        let r = run("clear", json!({ "bundleHash": hash, "canRemoveOsBond": false }), &mut route, &mut old, SECRET);
        assert_eq!(r["reason"], "no_confirmation");
        assert!(old.ran.is_empty());
    }

    // @verifies SWR-MG-06
    #[test]
    fn the_files_are_overwritten_in_full_synced_and_deleted_after_the_key_is_destroyed() {
        let (mut route, mut old, hash) = confirmed_route();
        with_files(&mut old);
        assert_eq!(restore(&mut route, &mut phone(&ADAPTER, 50), SECRET)["ok"], true);
        let r = run("clear", json!({ "bundleHash": hash, "canRemoveOsBond": true }), &mut route, &mut old, SECRET);
        assert_eq!(r["ok"], true);
        assert!(old.files.is_empty(), "the files are gone");
        let key = old.events.iter().position(|e| e == "run:destroyEncryptionKey").unwrap();
        let first_file_call = old.events.iter().position(|e| e.starts_with("write:") || e.starts_with("sync:") || e.starts_with("delete:")).unwrap();
        assert!(key < first_file_call, "the key goes first, so what the overwrite misses is unreadable");
        // Every byte of each file was written, in order, before its sync, and the sync came before its delete.
        for (path, size) in [("a-big.db", 2_500_000usize), ("c-small.db", 100)] {
            let writes: Vec<(usize, usize)> = old.events.iter().filter_map(|e| {
                let p: Vec<&str> = e.split(':').collect();
                (p[0] == "write" && p[1] == path).then(|| (p[2].parse().unwrap(), p[3].parse().unwrap()))
            }).collect();
            let mut at = 0;
            for (off, len) in &writes { assert_eq!(*off, at, "{path}: contiguous"); at += len; }
            assert_eq!(at, size, "{path}: every byte written");
            let sync = old.events.iter().position(|e| *e == format!("sync:{path}")).unwrap();
            let del = old.events.iter().position(|e| *e == format!("delete:{path}")).unwrap();
            let last_write = old.events.iter().rposition(|e| e.starts_with(&format!("write:{path}:"))).unwrap();
            assert!(last_write < sync && sync < del, "{path}: written, then synced, then deleted");
        }
        assert!(!old.events.iter().any(|e| e.contains("b-empty.db") && !e.starts_with("delete:")), "an empty file is only deleted");
    }

    fn erase(p: &mut Phone) {
        let r = run("clear", json!({ "erase": true, "canRemoveOsBond": false }), &mut Route::default(), p, SECRET);
        assert_eq!(r["ok"], true, "{r}");
    }

    // A turn is taken on the app's main thread and costs what its text holds, so a long file is a few long calls and a large folder does
    // not grow the state. The random bytes are only asked for here; the driver makes them.
    // @verifies SWR-MG-06
    #[test]
    fn a_long_file_is_overwritten_in_long_runs_and_a_large_folder_is_gone_through_a_few_files_at_a_time() {
        let mut old = phone(&ADAPTER, 1);
        old.files = (0..50).map(|n| (format!("session_{n:02}.edf"), vec![0xAA; 10])).collect();
        old.files.insert("a-long.edf".into(), vec![0xAA; 2_500_000]);
        let paths: Vec<String> = old.files.keys().cloned().collect();
        erase(&mut old);
        let long: Vec<&String> = old.events.iter().filter(|e| e.starts_with("write:a-long.edf")).collect();
        assert_eq!(long, ["write:a-long.edf:0:1048576:16384", "write:a-long.edf:1048576:1048576:16384", "write:a-long.edf:2097152:402848:16384"]);
        assert!(old.events.contains(&"write:session_00.edf:0:10:10".to_string()), "no more random bytes than there is to overwrite");
        let deleted: Vec<&str> = old.events.iter().filter_map(|e| e.strip_prefix("delete:")).collect();
        assert_eq!(deleted, paths, "every file, each once");
        assert!((1..=16).contains(&old.files_held), "{} files in one state", old.files_held);
    }

    // The app goes on beside the overwrite, so it can write a file that was not there when the files were listed.
    // @verifies SWR-MG-06
    #[test]
    fn a_file_written_while_the_overwrite_runs_is_overwritten_too_wherever_it_is_in_the_order() {
        let mut old = phone(&ADAPTER, 1);
        with_files(&mut old);
        old.written_meanwhile = vec![
            ("sync:a-big.db".into(), "a-before.db".into(), 30),
            ("delete:c-small.db".into(), "a-big.db".into(), 20),
            ("delete:c-small.db".into(), "d-after.db".into(), 10),
        ];
        erase(&mut old);
        assert!(old.written_meanwhile.is_empty() && old.files.is_empty(), "left: {:?}", old.files.keys());
        for event in ["write:a-before.db:0:30:30", "write:a-big.db:0:20:20", "write:d-after.db:0:10:10"] {
            assert!(old.events.iter().any(|e| e == event), "{event}: {:?}", old.events);
        }
    }

    // @verifies SWR-MG-06
    #[test]
    fn a_file_that_does_not_go_does_not_keep_the_clear_from_ending() {
        let mut old = phone(&ADAPTER, 1);
        with_files(&mut old);
        old.stays = Some("b-empty.db".into());
        erase(&mut old);
        assert_eq!(old.files.keys().collect::<Vec<_>>(), ["b-empty.db"]);
        assert_eq!(old.events.iter().filter(|e| *e == "delete:b-empty.db").count(), 3, "it is tried again, and not for ever");
        assert_eq!(old.events.iter().filter(|e| *e == "delete:c-small.db").count(), 1);
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-08
    #[test]
    fn a_file_call_that_fails_stops_the_clear_at_that_step_and_every_further_try_starts_with_the_key_again() {
        let (mut route, mut old, hash) = confirmed_route();
        with_files(&mut old);
        assert_eq!(restore(&mut route, &mut phone(&ADAPTER, 50), SECRET)["ok"], true);
        for (n, call) in ["overwriteFile", "syncFile", "deleteFile"].into_iter().enumerate() {
            old.fail_file = Some((call.into(), "c-small.db".into()));
            let r = if n == 0 { run("clear", clear_of(&hash), &mut route, &mut old, SECRET) } else { resume(&mut old) };
            assert_eq!((r["ok"].clone(), r["step"].clone()), (json!(false), json!("overwriteAndDeleteFiles")), "{call}");
            assert_eq!(old.files.keys().collect::<Vec<_>>(), ["c-small.db"], "{call}: what was not reached is left");
            assert_eq!(old.ran, ["destroyEncryptionKey"], "{call}: the run may have made a key since; the pairing waits for the files");
        }
        old.fail_file = None;
        assert_eq!(resume(&mut old)["ok"], true);
        assert!(old.files.is_empty());
        assert_eq!(old.ran, ["destroyEncryptionKey", "forgetPairingRecord"]);
    }

    // The old run goes on after a clear that failed, and can save what it had in flight: a new key, a value, a file.
    // @verifies SWR-MG-08
    #[test]
    fn a_clear_that_stopped_is_finished_from_its_first_step_without_asking_again() {
        let (mut route, mut old, hash) = moved_phone();
        old.fail_on = Some("forgetPairingRecord".into());
        let r = run("clear", clear_of(&hash), &mut route, &mut old, SECRET);
        assert_eq!((r["ok"].clone(), r["step"].clone()), (json!(false), json!("forgetPairingRecord")));
        assert_eq!(old.kv[RECORD], "clear,destroyEncryptionKey,overwriteAndDeleteFiles", "what it is, and the steps it has done");

        old.fail_on = None;
        old.files.insert("saved-since.db".into(), vec![0xDD; 9]);
        fill(&mut old);
        let r = resume(&mut old); // on a route that no longer answers
        assert_eq!((r["ok"].clone(), r["removeOsBond"].clone()), (json!(true), json!(true)), "{r}");
        assert_eq!(old.ran, ["destroyEncryptionKey", "forgetPairingRecord"]);
        assert_cleared(&old, false, "resumed");
    }

    // @verifies SWR-MG-08
    // @verifies SWR-MG-17#a
    #[test]
    fn wherever_the_app_is_killed_the_next_launch_finds_nothing_changed_or_finishes_what_had_begun() {
        let (route, old, hash) = moved_phone();
        for (asked, erase) in [(clear_of(&hash), false), (json!({ "erase": true, "canRemoveOsBond": false }), true)] {
            let mut finished_later = 0;
            for effects in 0.. {
                let (mut route, mut killed) = (route.clone(), old.clone());
                let ended = drive("clear", asked.clone(), &mut route, &mut killed, SECRET, effects);
                let case = format!("erase {erase}, killed after {effects}");
                if killed.kv.contains_key(RECORD) {
                    assert_eq!(resume(&mut killed)["ok"], true, "{case}");
                    assert_eq!(killed.ran, ["destroyEncryptionKey", "forgetPairingRecord"], "{case}");
                    finished_later += 1;
                } else if ended.is_none() {
                    assert!(killed.ran.is_empty() && killed.kv == old.kv && killed.files == old.files, "{case}: something is gone and nothing says so");
                    continue;
                }
                assert_cleared(&killed, erase, &case);
                assert!(!killed.kv.contains_key(RECORD), "{case}");
                if ended.is_some() {
                    break;
                }
            }
            assert!(finished_later > 15, "only {finished_later} of the kills came while it was under way");
        }
    }

    // Shown on 2026-12-26: a phone that was used again made a new backup, and its clear erased the only copy.
    // @verifies SWR-MG-08
    #[test]
    fn what_a_stopped_clear_left_behind_never_stands_in_for_the_new_phones_confirmation() {
        let (route, mut old, hash) = confirmed_route();
        with_files(&mut old);
        for left in LEFT_BEHIND {
            let (mut route, mut again) = (route.clone(), old.clone());
            again.kv.insert(RECORD.into(), left.into());
            let before = again.kv.clone();
            let r = run("clear", clear_of(&hash), &mut route, &mut again, SECRET);
            assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("no_confirmation")), "{left}");
            assert!(again.ran.is_empty() && again.kv == before && again.files == old.files, "{left}: nothing is erased");
        }
    }

    // @verifies SWR-MG-08
    #[test]
    fn a_clear_that_has_not_begun_is_never_finished_without_the_confirmation() {
        let (_, mut old, _) = moved_phone();
        let before = old.kv.clone();
        let r = resume(&mut old);
        assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("no_confirmation")));
        assert!(old.ran.is_empty() && old.kv == before);
    }

    // Shown on 2026-12-26: the erase skipped the steps the clear had done, and left the key, the owner's key and what was written since.
    // @verifies SWR-MG-17#a
    #[test]
    fn an_erase_does_every_step_whatever_an_earlier_clear_left_behind() {
        let (_, old, _) = moved_phone();
        for left in LEFT_BEHIND {
            let mut again = old.clone();
            again.kv.insert(RECORD.into(), left.into());
            erase(&mut again);
            assert_eq!(again.ran, ["destroyEncryptionKey", "forgetPairingRecord"], "{left}");
            assert_cleared(&again, true, left);
        }
    }

    // Shown on 2026-12-26: a disk that was full right after the key had gone left a clear every later try was refused.
    // @verifies SWR-MG-08
    #[test]
    fn whichever_write_of_the_record_finds_the_disk_full_the_clear_can_still_be_finished() {
        let (route, old, hash) = moved_phone();
        const REMOVAL: usize = 7; // one write before the first step, one after each of the six, and then it is removed
        for full in 0..=REMOVAL {
            let (mut route, mut again) = (route.clone(), old.clone());
            again.full_at = vec![full];
            let r = run("clear", clear_of(&hash), &mut route, &mut again, SECRET);
            let begun = again.kv.contains_key(RECORD);
            match full {
                0 => {
                    assert_eq!((r["reason"].clone(), begun), (json!("step_failed"), false));
                    assert!(again.ran.is_empty() && again.kv == old.kv && again.files == old.files, "nothing goes before the record is there");
                    assert_eq!(run("clear", clear_of(&hash), &mut route, &mut again, SECRET)["ok"], true, "asked again, and confirmed as it was");
                }
                REMOVAL => {
                    assert_eq!((r["reason"].clone(), r["step"].clone()), (json!("step_failed"), json!("record")), "asked for, and answered, in storage");
                    assert!(begun, "the next launch would erase what was saved after a 'done'");
                    assert_eq!(resume(&mut again)["ok"], true);
                }
                _ => assert_eq!(r["ok"], true, "write {full}: the record that is there still says that it has begun"),
            }
            assert_cleared(&again, false, &format!("write {full}"));
            assert!(!again.kv.contains_key(RECORD));
        }
    }

    // Erasing is how the person makes room on a full phone.
    // @verifies SWR-MG-17#a
    #[test]
    fn an_erase_goes_on_when_its_record_cannot_be_written() {
        let (_, mut old, _) = moved_phone();
        old.full_at = vec![0, 1];
        erase(&mut old);
        assert_cleared(&old, true, "full disk");
    }

    // The key is gone by then, so a launch that found no record would open an app that looks new, over what is left of the old one.
    // @verifies SWR-MG-17#a
    #[test]
    fn an_erase_that_found_the_disk_full_is_recorded_once_a_deleted_file_has_made_room() {
        let (_, old, _) = moved_phone();
        let mut finished_later = 0;
        for effects in 0.. {
            let mut killed = old.clone();
            killed.full_at = vec![0, 1];
            // The store is one of the files on some hosts, and the record makes it longer once it has been listed.
            killed.written_meanwhile = vec![("delete:a-big.db".into(), "c-small.db".into(), 200)];
            let ended = drive("clear", json!({ "erase": true, "canRemoveOsBond": false }), &mut Route::default(), &mut killed, SECRET, effects);
            if ended.is_some() {
                break;
            }
            let deleted = killed.events.iter().filter(|e| e.starts_with("delete:")).count();
            assert!(deleted < 2 || killed.kv.contains_key(RECORD), "killed after {effects}: {:?}", killed.events);
            if killed.kv.contains_key(RECORD) {
                assert_eq!(resume(&mut killed)["ok"], true);
                assert_cleared(&killed, true, &format!("killed after {effects}"));
                finished_later += 1;
            }
        }
        assert!(finished_later > 10, "only {finished_later}");
    }

    // @verifies SWR-MG-17#b
    // @verifies REQ-PRES-11#b
    #[test]
    fn an_erase_that_had_to_leave_a_key_records_that_and_not_that_the_key_is_gone() {
        let (_, mut old, _) = moved_phone();
        (old.key_stays, old.fail_on) = (true, Some("forgetPairingRecord".into()));
        let r = run("clear", json!({ "erase": true, "canRemoveOsBond": false }), &mut Route::default(), &mut old, SECRET);
        assert_eq!(r["step"], "forgetPairingRecord", "it went on past the key");
        let record = ask(json!({ "op": "clearRecord", "text": old.kv[RECORD] }));
        assert_eq!((record["keyKept"].clone(), record["keyDestroyed"].clone()), (json!(true), json!(false)), "{}", old.kv[RECORD]);
    }

    // An earlier version wrote the steps alone, and only once the first was done. It did not say which of the two it was.
    // @verifies SWR-MG-08
    // @verifies REQ-SHDR-10#e
    #[test]
    fn a_record_of_an_earlier_version_counts_as_begun_and_is_finished_with_the_owners_data_left() {
        let (_, old, _) = moved_phone();
        for left in &LEFT_BEHIND[..2] {
            let mut again = old.clone();
            again.kv.insert(RECORD.into(), left.to_string());
            assert_eq!(resume(&mut again)["ok"], true, "{left}");
            assert_eq!(again.ran, ["destroyEncryptionKey", "forgetPairingRecord"], "{left}");
            assert_cleared(&again, false, left);
        }
    }

    // On Android and on a computer the app's store is one of the files, and in it is the record that a clear has begun.
    // @verifies SWR-MG-08
    #[test]
    fn the_stores_own_file_is_overwritten_after_every_other() {
        let stores = ["np-app.properties", "shared_prefs/np-app.xml", "shared_prefs/np-app.xml.bak"];
        let mut others: Vec<String> = (0..40).map(|n| format!("recordings/{n:02}.edf")).collect();
        others.extend(["files/UHDR/a.edf".into(), "shared_prefs/np-data-key.xml".into(), "z.db".into()]);
        others.sort();
        let mut old = phone(&ADAPTER, 1);
        old.files = others.iter().cloned().chain(stores.map(String::from)).map(|path| (path, vec![0xAA; 10])).collect();
        erase(&mut old);
        let deleted: Vec<&str> = old.events.iter().filter_map(|e| e.strip_prefix("delete:")).collect();
        assert_eq!(deleted[..others.len()], others, "every other file, each once");
        assert_eq!(deleted[others.len()..], stores);
    }

    // @verifies SWR-MG-06
    // @verifies SWR-MG-17#d
    #[test]
    fn the_marker_says_what_was_done_and_what_is_left_to_say_and_nothing_about_the_person() {
        let (_, moved, _) = moved_phone();
        let said = |erase: bool, can_remove: bool, key_stays: bool| {
            let mut p = moved.clone();
            p.key_stays = key_stays;
            p.kv.insert(RECORD.into(), if erase { "erase" } else { "clear" }.into());
            assert_eq!(run("clear", json!({ "resume": true, "canRemoveOsBond": can_remove }), &mut Route::default(), &mut p, SECRET)["ok"], true);
            ask(json!({ "op": "clearRecord", "text": p.kv[ask(json!({ "op": "itemKeys" }))["clearedMarkerKey"].as_str().unwrap()] }))
        };
        let what = |r: &Value| (r["kind"].clone(), r["keyKept"].clone(), r["removeOsBond"].clone());
        assert_eq!(what(&said(false, false, false)), (json!("clear"), json!(false), json!(true)));
        assert_eq!(what(&said(false, true, false)), (json!("clear"), json!(false), json!(false)));
        assert_eq!(what(&said(true, false, true)), (json!("erase"), json!(true), json!(true)));
        // What is still to be done outlives what was to be read, and the other way round.
        let left = said(true, false, true);
        let then = |once: &str| ask(json!({ "op": "clearRecord", "text": left[once] }));
        assert_eq!(what(&then("onceRead")), (Value::Null, json!(true), json!(false)));
        assert_eq!(what(&then("onceKeyIsGone")), (json!("erase"), json!(false), json!(true)));
        assert_eq!(said(true, false, false)["onceRead"], "", "with nothing left, there is no marker");
        // What an earlier version wrote says only that a clear ran, and no notice is made up from it.
        assert_eq!(what(&ask(json!({ "op": "clearRecord", "text": "true" }))), (Value::Null, json!(false), json!(false)));
    }

    // @verifies SWR-MG-08
    // @verifies REQ-PRES-11#b
    #[test]
    fn a_host_can_read_from_the_record_what_has_begun_and_whether_the_key_is_gone() {
        for (text, begun, kind, key_destroyed) in [
            ("", false, Value::Null, false),
            ("clear", true, json!("clear"), false),
            ("erase,destroyEncryptionKey", true, json!("erase"), true),
            ("destroyEncryptionKey,overwriteAndDeleteFiles", true, Value::Null, true),
        ] {
            let r = ask(json!({ "op": "clearRecord", "text": text }));
            assert_eq!((r["begun"].clone(), r["kind"].clone(), r["keyDestroyed"].clone()), (json!(begun), kind, json!(key_destroyed)), "{text}");
        }
    }

    // @verifies SWR-MG-09
    #[test]
    fn the_helmet_id_the_core_forgets_is_a_key_the_lists_own() {
        let m = ask(json!({ "op": "itemKeys" }));
        assert!(m["perInstall"].as_array().unwrap().contains(&json!("ble.last-hub-id")));
    }

    // @verifies SWR-MG-08
    #[test]
    fn a_phone_that_is_reused_and_cleared_again_starts_its_clear_from_the_first_step() {
        let (mut route, mut old, hash) = confirmed_route();
        assert_eq!(restore(&mut route, &mut phone(&ADAPTER, 50), SECRET)["ok"], true);
        let first = run("clear", json!({ "bundleHash": hash, "canRemoveOsBond": true }), &mut route, &mut old, SECRET);
        assert_eq!(first["ok"], true);
        old.ran.clear();
        // The clear forgot the record of the first bundle with every other key, so the old confirmation clears nothing now.
        let stale = run("clear", json!({ "bundleHash": hash, "canRemoveOsBond": true }), &mut route, &mut old, SECRET);
        assert_eq!((stale["ok"].clone(), stale["reason"].clone()), (json!(false), json!("no_confirmation")));
        assert!(old.ran.is_empty());
        // Reused: it holds data again, is moved again and confirmed again.
        fill(&mut old);
        let mut route2 = Route::default();
        let hash2 = backup("migrate", &mut route2, &mut old, ATOMIC())["bundleHash"].as_str().unwrap().to_string();
        assert_eq!(restore(&mut route2, &mut phone(&ADAPTER, 60), SECRET)["confirmed"], true);
        let again = run("clear", json!({ "bundleHash": hash2, "canRemoveOsBond": true }), &mut route2, &mut old, SECRET);
        assert_eq!(again["ok"], true);
        assert_eq!(old.ran[0], "destroyEncryptionKey");
    }

    fn object_params(p: &Phone, extra: Value) -> Value {
        let mut v = params(p, extra);
        v["objectStore"] = json!(true);
        v
    }

    // @verifies SWR-MG-10
    // @verifies SWR-MG-11
    // @verifies SWR-MG-07
    #[test]
    fn a_migration_runs_over_a_plain_object_store_and_a_second_restore_is_refused() {
        let (mut route, mut old, mut fresh, mut other) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50), phone(&ADAPTER, 90));
        let done = run("backup", object_params(&old, json!({ "kind": "migrate", "method": "passphrase" })), &mut route, &mut old, SECRET);
        assert_eq!(done["ok"], true);
        let names = ask(json!({ "op": "objectNames" }));
        let held: Vec<&str> = route.objects.keys().map(String::as_str).collect();
        assert_eq!(held, [names["bundle"].as_str().unwrap()], "the bundle is the only object after a backup");

        let r = run("restore", object_params(&fresh, json!({})), &mut route, &mut fresh, SECRET);
        assert_eq!((r["ok"].clone(), r["confirmed"].clone()), (json!(true), json!(true)));
        assert_eq!(fresh.kv, carried(&old));
        let claim: Value = serde_json::from_slice(&crate::migration::unhex(&route.objects[names["claim"].as_str().unwrap()], "claim").unwrap()).unwrap();
        let confirmation: Value =
            serde_json::from_slice(&crate::migration::unhex(&route.objects[names["confirmation"].as_str().unwrap()], "confirmation").unwrap()).unwrap();
        assert_eq!(confirmation["bundleHash"], done["bundleHash"]);
        assert!(claim.is_object());

        let again = run("restore", object_params(&other, json!({})), &mut route, &mut other, SECRET);
        assert_eq!((again["ok"].clone(), again["reason"].clone()), (json!(false), json!("claimed")));
        assert_eq!(route.route_calls, 0, "an object-store flow asks the host for no route effect");
    }

    // @verifies SWR-MG-11
    #[test]
    fn an_object_call_that_fails_ends_the_flow_with_the_route_unavailable() {
        for failing in ["objectPut", "objectGet", "objectCreate"] {
            let (mut route, mut old, mut fresh) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50));
            if failing != "objectCreate" {
                route.fail_object = Some(failing.into());
            }
            let b = run("backup", object_params(&old, json!({ "kind": "migrate", "method": "passphrase" })), &mut route, &mut old, SECRET);
            if failing == "objectPut" {
                assert_eq!((b["ok"].clone(), b["reason"].clone()), (json!(false), json!("route_unavailable")));
                continue;
            }
            route.fail_object = None;
            let b = run("backup", object_params(&old, json!({ "kind": "migrate", "method": "passphrase" })), &mut route, &mut old, SECRET);
            assert_eq!(b["ok"], true);
            route.fail_object = Some(failing.into());
            let r = run("restore", object_params(&fresh, json!({})), &mut route, &mut fresh, SECRET);
            assert_eq!((r["ok"].clone(), r["reason"].clone()), (json!(false), json!("route_unavailable")), "{failing}");
            assert!(holds_only_the_epoch(&fresh) || fresh.kv.is_empty(), "nothing is applied when the route fails");
        }
    }

    /// One end of a flow, stepped by hand so that two ends can run against each other.
    struct Peer {
        flow: String,
        state: Value,
        effect: Option<Value>,
        done: Option<Value>,
    }

    impl Peer {
        fn take(flow: &str, a: Value) -> Peer {
            Peer { flow: flow.into(), state: a["state"].clone(), effect: a.get("effect").cloned(), done: a.get("done").cloned() }
        }
        fn start(flow: &str, params: Value) -> Peer {
            Peer::take(flow, ask(json!({ "op": "flow", "flow": flow, "params": params })))
        }
        fn advance(&mut self, result: Value) {
            let a = ask(json!({ "op": "flow", "flow": self.flow, "state": self.state, "result": result }));
            *self = Peer::take(&self.flow.clone(), a);
        }
    }

    /// The time the test clock reads, and the code the serving phone shows.
    const NOW: u64 = 1_000;
    const CODE: &str = "12345678";

    fn link_params(p: &Phone) -> Value {
        link_params_with(p, CODE)
    }

    fn link_params_with(p: &Phone, code: &str) -> Value {
        let mut v = object_params(p, json!({}));
        v["link"] = json!(true);
        v["pairing"] = json!({ "code": code });
        v
    }

    fn serve_params(expires_at: u64, tries: u64) -> Value {
        json!({ "pairing": { "code": CODE, "expiresAt": expires_at, "triesLeft": tries } })
    }

    /// Run `client` against `server` over two byte queues that deliver `piece` bytes at a time. The client's effects other
    /// than the link's go to its phone; the server's go to the object store it serves.
    fn over_link(client: &mut Peer, c_phone: &mut Phone, server: &mut Peer, store: &mut Route, s_phone: &mut Phone, piece: usize) {
        over_link_cut(client, c_phone, server, store, s_phone, piece, usize::MAX, json!(null));
    }

    /// As `over_link`, but once the client has sent `cut_after` frames its next receive gets `closing` instead of the bytes.
    #[allow(clippy::too_many_arguments)]
    fn over_link_cut(client: &mut Peer, c_phone: &mut Phone, server: &mut Peer, store: &mut Route, s_phone: &mut Phone, piece: usize, cut_after: usize, closing: Value) {
        over_link_watched(client, c_phone, server, store, s_phone, piece, cut_after, closing, &mut |_, _| {});
    }

    /// As `over_link_cut`, and `watch` is shown each end (0 the client, 1 the server) after every step it takes.
    #[allow(clippy::too_many_arguments)]
    fn over_link_watched(client: &mut Peer, c_phone: &mut Phone, server: &mut Peer, store: &mut Route, s_phone: &mut Phone, piece: usize, cut_after: usize, closing: Value, watch: &mut dyn FnMut(usize, &Peer)) {
        let mut sent = 0usize;
        let mut inbox: [Vec<u8>; 2] = [vec![], vec![]];
        let mut scratch = Route::default();
        for _ in 0..20000 {
            let mut moved = false;
            for side in 0..2 {
                let (me, other) = if side == 0 { (&mut *client, server.done.is_some()) } else { (&mut *server, client.done.is_some()) };
                let Some(e) = me.effect.clone().filter(|_| me.done.is_none()) else { continue };
                let result = match e["type"].as_str().unwrap() {
                    "linkRecv" if side == 0 && sent >= cut_after => closing.clone(),
                    "linkSend" => {
                        if side == 0 {
                            sent += 1;
                        }
                        inbox[1 - side].extend(crate::migration::unhex(e["frame"].as_str().unwrap(), "frame").unwrap());
                        json!({ "ok": true })
                    }
                    "linkRecv" if !inbox[side].is_empty() => {
                        let n = piece.min(inbox[side].len());
                        let chunk: Vec<u8> = inbox[side].drain(..n).collect();
                        json!({ "chunk": chunk.iter().map(|b| format!("{b:02x}")).collect::<String>() })
                    }
                    "linkRecv" if other => json!({ "chunk": null }),
                    "linkRecv" => continue,
                    _ if side == 0 => perform(&e, &mut scratch, c_phone, SECRET),
                    _ => perform(&e, store, s_phone, SECRET),
                };
                me.advance(result);
                watch(side, me);
                moved = true;
            }
            if client.done.is_some() && server.done.is_some() {
                return;
            }
            assert!(moved, "the two ends are each waiting for the other");
        }
        panic!("a link did not end");
    }

    // @verifies SWR-MG-10
    // @verifies SWR-MG-11
    // @verifies SWR-MG-07
    #[test]
    fn a_migration_runs_over_a_direct_link_in_small_pieces_and_a_second_restore_is_refused() {
        let (mut store, mut old, mut fresh, mut other) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50), phone(&ADAPTER, 90));
        let (mut srv_phone, mut quiet) = (phone(&ADAPTER, 3), phone(&ADAPTER, 4));
        fill(&mut old);
        let done = run("backup", object_params(&old, json!({ "kind": "migrate", "method": "passphrase" })), &mut store, &mut old, SECRET);
        assert_eq!(done["ok"], true);

        for (phone_in, expect_ok) in [(&mut fresh, true), (&mut other, false)] {
            let mut client = Peer::start("restore", link_params(phone_in));
            let mut server = Peer::start("serve", serve_params(NOW + 120, 3));
            over_link(&mut client, phone_in, &mut server, &mut store, &mut srv_phone, 7);
            let r = client.done.clone().unwrap();
            assert_eq!(r["ok"], expect_ok, "{r}");
            if expect_ok {
                assert_eq!(r["confirmed"], true);
                assert_eq!(phone_in.kv, carried(&old));
            } else {
                assert_eq!(r["reason"], "claimed");
            }
            assert_eq!(server.done.clone().unwrap(), json!({ "ok": true, "reason": "closed", "paired": true, "triesLeft": 2 }));
        }
        let names = ask(json!({ "op": "objectNames" }));
        assert!(store.objects.contains_key(names["claim"].as_str().unwrap()), "the serving phone arbitrated the claim");
        assert!(store.objects.contains_key(names["confirmation"].as_str().unwrap()));
        assert_eq!(store.route_calls, 0);
        assert!(quiet.kv.is_empty() && srv_phone.kv.is_empty(), "the link wrote nothing to the key-value stores");
        quiet.kv.clear();
    }

    /// Every object key in `v`, at any depth.
    fn object_keys(v: &Value, out: &mut Vec<String>) {
        match v {
            Value::Object(o) => o.iter().for_each(|(k, v)| {
                out.push(k.clone());
                object_keys(v, out);
            }),
            Value::Array(a) => a.iter().for_each(|v| object_keys(v, out)),
            _ => {}
        }
    }

    // @verifies SWR-MG-28#d
    #[test]
    fn once_two_phones_are_paired_neither_state_holds_the_code_the_seed_or_the_request_it_came_in() {
        let (mut store, mut old, mut fresh, mut srv_phone) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50), phone(&ADAPTER, 3));
        fill(&mut old);
        let done = run("backup", object_params(&old, json!({ "kind": "migrate", "method": "passphrase" })), &mut store, &mut old, SECRET);
        assert_eq!(done["ok"], true);
        let mut client = Peer::start("restore", link_params(&fresh));
        let mut server = Peer::start("serve", serve_params(NOW + 120, 3));
        assert_eq!(client.state["code"], CODE, "the restoring phone needs the code until the other phone's reply");
        assert!(client.state["origin"]["params"]["pairing"].is_null(), "and keeps it once, not also in the request it will start the restore from");

        // (states seen once the channel exists, states that broke the rule)
        let (mut paired, mut wrong) = ([0usize; 2], Vec::<String>::new());
        over_link_watched(&mut client, &mut fresh, &mut server, &mut store, &mut srv_phone, 7, usize::MAX, json!(null), &mut |side, peer| {
            let st = &peer.state;
            let (who, mut keys) = (["restoring", "serving"][side], vec![]);
            object_keys(st, &mut keys);
            let has = |name: &str| keys.iter().any(|k| k == name);
            // The restoring phone has made the channel keys once `keys` is there, the serving phone once `after` is.
            let channel = !st["ctx"].is_null() || !st["keys"].is_null() || !st["after"].is_null();
            if !st.is_null() && channel {
                paired[side] += 1;
                for gone in ["code", "seed", "key", "hello", "a", "b"] {
                    if has(gone) {
                        wrong.push(format!("the {who} phone's state holds '{gone}' after the channel keys exist"));
                    }
                }
                // The request the restore starts from (without the code) is needed until the server's `ok`, and not after.
                if has("origin") && !st["ctx"].is_null() {
                    wrong.push(format!("the {who} phone's state holds the originating request once the channel is in use"));
                }
                if st.to_string().contains(CODE) {
                    wrong.push(format!("the {who} phone's state holds the code after the channel keys exist"));
                }
            }
            // The code a person typed never reaches the inner flow's state, paired or not.
            if side == 0 && has("pairing") {
                wrong.push("the restoring phone's state holds the pairing it was started with".into());
            }
        });
        assert_eq!(client.done.clone().unwrap()["ok"], true, "the migration still runs");
        assert!(paired[0] > 10 && paired[1] > 10, "both ends were watched through the transfer: {paired:?}");
        wrong.sort();
        wrong.dedup();
        assert!(wrong.is_empty(), "{}", wrong.join("\n"));
    }

    // @verifies SWR-MG-10
    #[test]
    fn a_wrong_code_expired_or_spent_code_pairs_nothing_and_each_session_costs_a_try() {
        let (mut store, mut old, mut srv) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 3));
        fill(&mut old);
        run("backup", object_params(&old, json!({ "kind": "migrate", "method": "passphrase" })), &mut store, &mut old, SECRET);
        // (the client's code, the code's expiry, the tries left) -> (the client's reason, the server's reason, the tries after)
        let cases = [
            ("87654321", NOW + 120, 3, "wrong_code", "closed", 2),
            ("12345678", NOW - 1, 3, "code_expired", "code_expired", 3),
            ("12345678", NOW + 120, 0, "code_spent", "code_spent", 0),
        ];
        for (code, expires, tries, client_reason, server_reason, left) in cases {
            let mut fresh = phone(&ADAPTER, 50);
            let mut client = Peer::start("restore", link_params_with(&fresh, code));
            let mut server = Peer::start("serve", serve_params(expires, tries));
            over_link(&mut client, &mut fresh, &mut server, &mut store, &mut srv, 5);
            let c = client.done.clone().unwrap();
            assert_eq!((c["ok"].clone(), c["reason"].clone()), (json!(false), json!(client_reason)), "{code}");
            let sv = server.done.clone().unwrap();
            assert_eq!(sv["reason"], server_reason, "{sv}");
            assert_eq!((sv["paired"].clone(), sv["triesLeft"].clone()), (json!(false), json!(left)), "{sv}");
            assert!(fresh.kv.is_empty(), "nothing was restored");
        }
        let names = ask(json!({ "op": "objectNames" }));
        assert!(!store.objects.contains_key(names["claim"].as_str().unwrap()), "a phone that never paired claimed nothing");
    }

    // @verifies SWR-MG-10
    #[test]
    fn a_restore_over_a_link_with_no_code_is_refused_before_anything_is_sent() {
        let fresh = phone(&ADAPTER, 50);
        for pairing in [json!(null), json!({ "code": "1234567" }), json!({ "code": "abcdefgh" })] {
            let mut p = object_params(&fresh, json!({}));
            p["link"] = json!(true);
            p["pairing"] = pairing;
            let c = Peer::start("restore", p);
            assert_eq!(c.done, Some(json!({ "ok": false, "reason": "no_authenticated_pairing" })));
        }
    }

    // Everything is restored and read back before the confirmation is written, so a route that fails at that point undoes none of it.
    // @verifies SWR-MG-08
    // @verifies SWR-MG-11
    #[test]
    fn a_route_that_fails_at_the_confirmation_leaves_a_restore_that_was_not_confirmed() {
        let (mut route, mut old, mut fresh) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 50));
        fill(&mut old);
        let b = run("backup", object_params(&old, json!({ "kind": "migrate", "method": "passphrase" })), &mut route, &mut old, SECRET);
        // The confirmation is all that a restore puts: its claim is created.
        route.fail_object = Some("objectPut".into());
        let r = run("restore", object_params(&fresh, json!({})), &mut route, &mut fresh, SECRET);
        assert_eq!((r["ok"].clone(), r["confirmed"].clone()), (json!(true), json!(false)), "{r}");
        assert_eq!(fresh.kv, carried(&old));

        // The clear reads the same object, and a route that fails there is still said as that.
        route.fail_object = Some("objectGet".into());
        let c = run("clear", object_params(&old, json!({ "bundleHash": b["bundleHash"], "canRemoveOsBond": true })), &mut route, &mut old, SECRET);
        assert_eq!((c["ok"].clone(), c["reason"].clone()), (json!(false), json!("route_unavailable")));
        assert!(old.ran.is_empty());
    }

    // The old phone may be cleared from the moment it holds the confirmation. The answer to it can be lost, and a new phone that called the
    // restore a failure then would not have its running app read what it now holds the only copy of.
    // @verifies SWR-MG-08
    // @verifies SWR-MG-10
    #[test]
    fn wherever_a_link_breaks_a_new_phone_whose_confirmation_arrived_says_it_has_everything() {
        let confirmation = ask(json!({ "op": "objectNames" }))["confirmation"].as_str().unwrap().to_string();
        let (mut not_told, mut not_confirmed) = (0, 0);
        // Two frames are the pairing's. The link breaks one answer later each time, until it holds to the end.
        for cut_after in 3.. {
            let (mut store, mut old, mut srv, mut fresh) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 3), phone(&ADAPTER, 50));
            fill(&mut old);
            run("backup", object_params(&old, json!({ "kind": "migrate", "method": "passphrase" })), &mut store, &mut old, SECRET);
            let mut client = Peer::start("restore", link_params(&fresh));
            let mut server = Peer::start("serve", serve_params(NOW + 120, 3));
            over_link_cut(&mut client, &mut fresh, &mut server, &mut store, &mut srv, 64, cut_after, json!({ "chunk": null }));
            let d = client.done.clone().unwrap();
            if d["confirmed"] == true {
                break;
            }
            if store.objects.contains_key(&confirmation) {
                not_confirmed += 1;
                assert_eq!(d["ok"], true, "the old phone was told, and after frame {cut_after} the new one says {d}");
                assert_eq!(fresh.kv, carried(&old));
            } else {
                not_told += 1;
                assert_eq!((d["ok"].clone(), d["reason"].clone()), (json!(false), json!("route_unavailable")));
                assert!(fresh.kv.is_empty() || holds_only_the_epoch(&fresh), "nothing is applied when the route fails");
            }
        }
        assert!(not_told > 0 && not_confirmed > 0, "{not_told} {not_confirmed}");
    }

    // @verifies SWR-MG-11
    #[test]
    fn a_link_that_closes_or_breaks_during_a_restore_ends_it_with_the_route_unavailable() {
        for closing in [json!({ "chunk": null }), json!({ "failed": true })] {
            let (mut store, mut old, mut srv) = (Route::default(), phone(&ADAPTER, 1), phone(&ADAPTER, 3));
            fill(&mut old);
            run("backup", object_params(&old, json!({ "kind": "migrate", "method": "passphrase" })), &mut store, &mut old, SECRET);
            // Two frames are the pairing's (hello, confirm); the third is the first request, whose answer never comes.
            let mut fresh = phone(&ADAPTER, 50);
            let mut client = Peer::start("restore", link_params(&fresh));
            let mut server = Peer::start("serve", serve_params(NOW + 120, 3));
            over_link_cut(&mut client, &mut fresh, &mut server, &mut store, &mut srv, 64, 3, closing.clone());
            let d = client.done.clone().unwrap();
            assert_eq!((d["ok"].clone(), d["reason"].clone()), (json!(false), json!("route_unavailable")), "{closing}");
            assert!(fresh.kv.is_empty());
        }
        // Before the pairing finishes the same break is the link's, not the route's.
        let mut fresh = phone(&ADAPTER, 50);
        let mut scratch = Route::default();
        let mut c = Peer::start("restore", link_params(&fresh));
        for _ in 0..100 {
            if c.done.is_some() { break; }
            let e = c.effect.clone().unwrap();
            let r = match e["type"].as_str().unwrap() {
                "linkSend" => json!({ "ok": true }),
                "linkRecv" => json!({ "chunk": null }),
                _ => perform(&e, &mut scratch, &mut fresh, SECRET),
            };
            c.advance(r);
        }
        assert_eq!(c.done, Some(json!({ "ok": false, "reason": "link_failed" })));
    }

    // @verifies SWR-MG-01
    #[test]
    fn the_key_map_names_each_key_once_and_every_carried_item_is_one_the_core_knows() {
        let m = ask(json!({ "op": "itemKeys" }));
        let mut all: Vec<String> = vec![];
        for (_, ks) in m["carried"].as_object().unwrap() {
            all.extend(ks.as_array().unwrap().iter().map(|k| k.as_str().unwrap().to_string()));
        }
        for list in ["consent", "perInstall", "warrantyOwner", "unsorted"] {
            all.extend(m[list].as_array().unwrap().iter().map(|k| k.as_str().unwrap().to_string()));
        }
        let mut sorted = all.clone();
        sorted.sort();
        sorted.dedup();
        assert_eq!(sorted.len(), all.len(), "a key in two lists would move and not move at once");
        let carried = ask(json!({ "op": "inventory", "kind": "migrate" }))["carried"].clone();
        for item in m["carried"].as_object().unwrap().keys() {
            assert!(carried.as_array().unwrap().iter().any(|c| c == item.as_str()), "{item} is not an item of the migrate kind");
        }
    }

    // @verifies SWR-MG-02
    #[test]
    fn an_unknown_flow_or_step_is_refused() {
        assert!(migration_json(&json!({ "op": "flow", "flow": "teleport" }).to_string()).is_err());
        assert!(migration_json(&json!({ "op": "flow", "flow": "backup", "state": { "step": "nope" }, "result": {} }).to_string()).is_err());
    }
}
