//! The rules for pulse shapes kept in the protocol library (`OI-AUDIOHW-19` (h) to (o), `REQ-NPPS-38`).
//!
//! The library is storage and screens on each platform; what it may and may not do with a shape is decided here, once
//! (`library.rs` says the same of protocols). Every operation is a pure function of the JSON it is given. A shape is described
//! as `{name, hash, active}`; a protocol as `{id, draft, used, shape?, shapeHash?}`.
//!
//! * **Used** (k): a shape named by a used protocol counts as used, and the used flag is derived, never stored. A protocol
//!   names a shape by its name and the hash it pinned, so editing a shape (a different hash) does not make the old one unused.
//! * **Editing clones** (l): an edit makes a new shape with its own hash and no signature (its creator signs it again) and leaves
//!   the original as it was.
//! * **A used shape cannot be deleted** (m); it can be inactivated, and an inactive shape can be re-enabled (n). An inactive
//!   shape cannot be named by a newly defined protocol; a protocol that already names one keeps working and can be signed
//!   again as it stands.
//! * **A draft whose shape is inactivated is erroneous** (o): flagged, never re-pointed; a person clears it by naming another
//!   shape or re-enabling the shape.
//! * **The warranty owner's offering** (i) covers shapes: a shape the owner does not offer on a helmet acts as inactive there.

use serde_json::{json, Value};

type R<T> = Result<T, String>;

fn arr<'a>(req: &'a Value, key: &str) -> R<&'a Vec<Value>> {
    req[key].as_array().ok_or_else(|| format!("{key} must be an array"))
}

fn names_pair(p: &Value) -> Option<(&str, &str)> {
    Some((p["shape"].as_str().filter(|s| !s.is_empty())?, p["shapeHash"].as_str().unwrap_or("")))
}

/// Whether a stored protocol that names `shape` counts it used: the name, and the hash when the protocol pinned one.
fn names(p: &Value, shape: &Value) -> bool {
    match names_pair(p) {
        Some((n, h)) => n == shape["name"].as_str().unwrap_or("") && (h.is_empty() || h == shape["hash"].as_str().unwrap_or("")),
        None => false,
    }
}

fn is_used(shape: &Value, protocols: &[Value]) -> bool {
    protocols.iter().any(|p| p["used"] == true && names(p, shape))
}

/// Each shape with its derived `used` flag.
fn used(req: &Value) -> R<Value> {
    let (shapes, protocols) = (arr(req, "shapes")?, arr(req, "protocols")?);
    Ok(json!({ "shapes": shapes.iter().map(|s| { let mut s = s.clone(); s["used"] = json!(is_used(&s, protocols)); s }).collect::<Vec<_>>() }))
}

fn find<'a>(shapes: &'a [Value], name: &str) -> Option<&'a Value> {
    shapes.iter().find(|s| s["name"].as_str() == Some(name))
}

/// (m): a used shape is not deleted; an unused one is. The alternative offered is to inactivate it.
fn delete_check(req: &Value) -> R<Value> {
    let (shapes, protocols) = (arr(req, "shapes")?, arr(req, "protocols")?);
    let name = req["name"].as_str().ok_or("name is required")?;
    match find(shapes, name) {
        None => Ok(json!({ "allowed": true })),
        Some(s) if is_used(s, protocols) => Ok(json!({ "allowed": false, "reason": "used", "alternative": "inactivate" })),
        Some(_) => Ok(json!({ "allowed": true })),
    }
}

/// Whether a shape may be named by a protocol being defined now: it exists, is active, and the owner offers it on this helmet.
fn pick_check(req: &Value) -> R<Value> {
    let shapes = arr(req, "shapes")?;
    let name = req["name"].as_str().ok_or("name is required")?;
    let withdrawn: Vec<&str> = req["ownerWithdrawn"].as_array().into_iter().flatten().filter_map(Value::as_str).collect();
    Ok(match find(shapes, name) {
        None => json!({ "allowed": false, "reason": "missing" }),
        Some(s) if s["active"] == false => json!({ "allowed": false, "reason": "inactive" }),
        Some(_) if withdrawn.contains(&name) => json!({ "allowed": false, "reason": "not_offered" }),
        Some(_) => json!({ "allowed": true }),
    })
}

/// (o): the stored protocols that name a shape that is missing, inactive, not offered, or edited since the protocol pinned it.
/// Only a draft is flagged: a protocol already stored and used keeps working.
fn draft_errors(req: &Value) -> R<Value> {
    let (shapes, protocols) = (arr(req, "shapes")?, arr(req, "protocols")?);
    let withdrawn: Vec<&str> = req["ownerWithdrawn"].as_array().into_iter().flatten().filter_map(Value::as_str).collect();
    let mut out = Vec::new();
    for p in protocols.iter().filter(|p| p["draft"] == true) {
        let Some((name, hash)) = names_pair(p) else { continue };
        let reason = match find(shapes, name) {
            None => Some("shape_missing"),
            Some(s) if s["active"] == false => Some("shape_inactive"),
            Some(_) if withdrawn.contains(&name) => Some("shape_not_offered"),
            Some(s) if !hash.is_empty() && s["hash"].as_str() != Some(hash) => Some("shape_edited"),
            Some(_) => None,
        };
        if let Some(r) = reason {
            out.push(json!({ "protocolId": p["id"], "shape": name, "error": r }));
        }
    }
    Ok(json!({ "errors": out }))
}

/// (l): the clone an edit makes. The original is untouched; the clone has the edited figures, a name no other shape has, no
/// creator key and no signature (the editing person signs it), and is active.
fn edit_clone(req: &Value) -> R<Value> {
    let shapes = arr(req, "shapes")?;
    let name = req["name"].as_str().ok_or("name is required")?;
    let original = find(shapes, name).ok_or_else(|| format!("no shape named {name}"))?;
    let mut shape = req["shape"].clone();
    if !shape.is_object() {
        return Err("shape is required".to_string());
    }
    // The figures are the edit's; whatever else the edit carried, the identity and the signature are not inherited.
    for k in ["creatorKey", "signature", "id"] {
        shape.as_object_mut().map(|o| o.remove(k));
    }
    let hash = crate::pulse_shape::content_hash(&shape)?;
    if original["hash"].as_str() == Some(hash.as_str()) {
        return Err("the edit changes no figure, so there is nothing to clone".to_string());
    }
    let taken: Vec<&str> = shapes.iter().filter_map(|s| s["name"].as_str()).collect();
    let base = req["newName"].as_str().filter(|n| !n.is_empty()).map(str::to_string).unwrap_or_else(|| format!("{name} (edited)"));
    let mut candidate = base.clone();
    let mut n = 2;
    while taken.contains(&candidate.as_str()) {
        candidate = format!("{base} {n}");
        n += 1;
    }
    shape["name"] = json!(candidate);
    Ok(json!({ "shape": shape, "hash": hash }))
}

/// A preview of a shape: `points` envelope samples over one period at `rateHz`.
fn preview(req: &Value) -> R<Value> {
    let rate = req["rateHz"].as_f64().ok_or("rateHz is required")?;
    let points = req["points"].as_u64().ok_or("points is required")? as usize;
    let samples = crate::pulse_shape::preview(&req["shape"], rate, points)?;
    Ok(json!({ "samples": samples, "periodMs": 1000.0 / rate }))
}

/// The operations of `library_json` that are about shapes.
pub(crate) fn op(name: &str, req: &Value) -> Option<R<Value>> {
    Some(match name {
        "shapeUsed" => used(req),
        "shapeDeleteCheck" => delete_check(req),
        "shapePickCheck" => pick_check(req),
        "shapeDraftErrors" => draft_errors(req),
        "shapeEditClone" => edit_clone(req),
        "shapePreview" => preview(req),
        "shapeHash" => crate::pulse_shape::content_hash(&req["shape"]).map(|h| json!({ "hash": h })),
        _ => return None,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn shape(name: &str, hash: &str, active: bool) -> Value {
        json!({ "name": name, "hash": hash, "active": active })
    }

    // @verifies REQ-NPPS-38#a
    #[test]
    fn a_shape_is_used_when_a_used_protocol_names_it_by_the_hash_it_pinned_and_a_used_shape_cannot_be_deleted() {
        let shapes = json!([shape("A", "h1", true), shape("B", "h2", true)]);
        let protocols = json!([{ "id": "p1", "used": true, "shape": "A", "shapeHash": "h1" }, { "id": "p2", "used": false, "shape": "B", "shapeHash": "h2" }]);
        let u = used(&json!({ "shapes": shapes, "protocols": protocols })).unwrap();
        assert_eq!((u["shapes"][0]["used"].clone(), u["shapes"][1]["used"].clone()), (json!(true), json!(false)), "an unused protocol does not make a shape used");
        let d = |name: &str| delete_check(&json!({ "name": name, "shapes": shapes, "protocols": protocols })).unwrap();
        assert_eq!((d("A")["allowed"].clone(), d("A")["alternative"].clone()), (json!(false), json!("inactivate")));
        assert_eq!(d("B")["allowed"], true, "an unused shape can be deleted");
        // A protocol that pinned another hash does not make this shape used.
        let other = json!([{ "id": "p1", "used": true, "shape": "A", "shapeHash": "old" }]);
        assert_eq!(delete_check(&json!({ "name": "A", "shapes": shapes, "protocols": other })).unwrap()["allowed"], true);
    }

    // @verifies REQ-NPPS-38#b
    #[test]
    fn an_inactive_or_withdrawn_shape_cannot_be_named_by_a_new_protocol_and_can_be_re_enabled() {
        let mut shapes = json!([shape("A", "h1", false), shape("B", "h2", true)]);
        let pick = |name: &str, s: &Value, w: Value| pick_check(&json!({ "name": name, "shapes": s, "ownerWithdrawn": w })).unwrap();
        assert_eq!(pick("A", &shapes, json!([]))["reason"], "inactive");
        assert_eq!(pick("B", &shapes, json!(["B"]))["reason"], "not_offered", "the owner's withdrawal acts as an inactivation for that helmet");
        assert_eq!(pick("B", &shapes, json!([]))["allowed"], true);
        assert_eq!(pick("C", &shapes, json!([]))["reason"], "missing");
        shapes[0]["active"] = json!(true);   // re-enabling is a store write; the rule is that nothing stops it
        assert_eq!(pick("A", &shapes, json!([]))["allowed"], true);
    }

    // @verifies REQ-NPPS-38#c
    #[test]
    fn only_a_draft_whose_shape_is_gone_inactive_withdrawn_or_edited_is_flagged() {
        let shapes = json!([shape("A", "h1", false), shape("B", "h2", true), shape("E", "new", true)]);
        let protocols = json!([
            { "id": "d1", "draft": true, "shape": "A", "shapeHash": "h1" },
            { "id": "d2", "draft": true, "shape": "B", "shapeHash": "h2" },
            { "id": "d3", "draft": true, "shape": "Z" },
            { "id": "d4", "draft": true, "shape": "E", "shapeHash": "old" },
            { "id": "s1", "draft": false, "used": true, "shape": "A", "shapeHash": "h1" },
            { "id": "d5", "draft": true, "shape": "B", "shapeHash": "h2" }
        ]);
        let r = draft_errors(&json!({ "shapes": shapes, "protocols": protocols, "ownerWithdrawn": ["B"] })).unwrap();
        let got: Vec<(String, String)> = r["errors"].as_array().unwrap().iter().map(|e| (e["protocolId"].as_str().unwrap().into(), e["error"].as_str().unwrap().into())).collect();
        assert_eq!(got, [("d1".into(), "shape_inactive".into()), ("d2".into(), "shape_not_offered".into()), ("d3".into(), "shape_missing".into()),
                         ("d4".into(), "shape_edited".into()), ("d5".into(), "shape_not_offered".into())]);
        // A stored, used protocol that names an inactive shape keeps working: it is not a draft, so it is not flagged.
        assert!(!got.iter().any(|(id, _)| id == "s1"));
    }

    // @verifies REQ-NPPS-38#d
    #[test]
    fn editing_a_shape_clones_it_with_a_new_name_and_no_signature_and_never_changes_the_original() {
        let original = json!({ "name": "A", "dutyPercent": 50, "rampMs": 2, "curve": "raised_cosine", "creatorKey": "ab", "signature": "cd" });
        let h = crate::pulse_shape::content_hash(&original).unwrap();
        let shapes = json!([{ "name": "A", "hash": h, "active": true }, { "name": "A (edited)", "hash": "x", "active": true }]);
        let mut edit = original.clone();
        edit["rampMs"] = json!(3);
        let r = edit_clone(&json!({ "name": "A", "shape": edit, "shapes": shapes })).unwrap();
        assert_eq!(r["shape"]["name"], "A (edited) 2", "a name no other shape has");
        assert!(r["shape"]["creatorKey"].is_null() && r["shape"]["signature"].is_null(), "the clone is signed again by whoever edited it");
        assert_ne!(r["hash"].as_str().unwrap(), h);
        assert!(edit_clone(&json!({ "name": "A", "shape": original, "shapes": shapes })).is_err(), "an edit that changes nothing clones nothing");
        assert!(edit_clone(&json!({ "name": "Nope", "shape": edit, "shapes": shapes })).is_err());
    }
}
