//! A composite as one timed plan (`OI-NPPS-COMP-01`, option A; `SWR-PL-01`).
//!
//! A composite layers named protocols on one timeline. [`plan`] turns it into the definition of a single protocol: the
//! same shape the protocol compiler and the identity hash read, with every block placed on the composite's clock, run for
//! the length its layer gives it, and its dose scaled. The compiler builds the descriptor from that definition and the
//! identity hashes it, so a composite's identity is the identity of what it delivers and not of how it was written.
//!
//! **Precedence for length runs from the outside in** (`REQ-NPPS-71`; the principal, 2026-12-14, `OI-NPPS-COMP-02`):
//! a composite's arrangement holds over its layers, a layer's length over its protocol's, and a protocol's length over
//! its blocks, each only over what it contains. Where two of them differ, the outer one holds and the difference is a
//! warning, never a refusal ([`length_mismatches`]). The compiler returns those warnings with the descriptor and the
//! validator reports them, both from that one function, so the two cannot disagree. Reuse is the point of a composite,
//! and a part reused at another length may be meant.
//!
//! **The rules. Each refuses and none reshapes (`CLAUDE.md` §3), apart from the lengths above:**
//! * `merge`: layers run at their authored starts, at once where they overlap.
//! * `sequential`: layer N starts when layer N-1 ends. The authored start is not read.
//! * `override`: where a later layer (by start, then by authored order) overlaps an earlier one, the earlier layer's
//!   blocks of every modality type the later layer has stop at the later layer's start, and one that would start after
//!   it does not run.
//! * A layer runs for its `durationSeconds`, or for its protocol's own length when it states none, and its protocol runs
//!   as if it lasted that long: a block still running at the layer's end stops there, a block that would start after it
//!   does not run, and a block that runs until its session ends runs on to the layer's end. A protocol is never
//!   repeated. A protocol timed by `interval_count` has no `duration`, so its layer must state one; its own length, for
//!   the warning, is where its last block ends.
//! * `intensityScale` is above 0 and at most 1 (the validator's range, `VALIDATE_PARAM_LAYER_INTENSITY_SCALE`). It scales
//!   the dose field of each block: irradiance, stimulation current, vibration gain, and an audio level as sound
//!   pressure (a dB figure moves by 20 log10 of the scale). A block with no dose to scale (acquisition) is left alone.
//!   A modality with a dose the compiler cannot scale refuses any scale other than 1.
//! * Two blocks of one modality type that overlap in time and come from different layers are refused, except
//!   transcranial PBM on sockets that share none. That check needs the zone namespace, so it is the compiler's
//!   (`compiler::compile_composite`), not the plan's: an identity is not a validity check.
//! * Only the length changes. An rTMS block's pulses must fit the time it runs in the plan (`REQ-NPPS-70`), which the
//!   compiler and the validator measure there, and the validator checks a protocol that a longer layer runs for longer at
//!   the layer's length (`validate::validate_entry`).

use serde_json::{json, Map, Value};

type R<T> = Result<T, String>;

/// How a modality's dose is scaled by a layer.
enum Dose {
    /// A linear dose field: the value is multiplied.
    Linear(&'static str),
    /// A level in dB of sound pressure: the value moves by `20 log10(scale)`.
    Decibel(&'static str),
    /// No dose (acquisition only).
    None,
    /// A dose the compiler has no rule for.
    Unscalable,
}

fn dose_of(ty: &str) -> Dose {
    match ty {
        "pbm_transcranial" | "pbm_intranasal" => Dose::Linear("irradianceMWcm2"),
        "pbm_deep_1170nm" => Dose::Linear("intensityMWcm2"),
        "bes_tacs" | "tdcs" | "vns_hrv" => Dose::Linear("intensityMilliamps"),
        "vibrotactile_40hz" => Dose::Linear("intensityG"),
        "audio_entrainment" => Dose::Decibel("volumeDb"),
        "eeg_neurofeedback" | "qeeg_21ch" => Dose::None,
        _ => Dose::Unscalable,
    }
}

fn scaled_params(ty: &str, params: &Value, scale: f64, layer: &str) -> R<Value> {
    if scale == 1.0 {
        return Ok(params.clone());
    }
    let mut p = params.as_object().cloned().unwrap_or_default();
    let (key, db) = match dose_of(ty) {
        Dose::Linear(k) => (k, false),
        Dose::Decibel(k) => (k, true),
        Dose::None => return Ok(params.clone()),
        Dose::Unscalable => {
            return Err(format!(
                "Layer \"{layer}\" scales a {ty} block by {scale}, and the compiler has no rule for scaling that modality's dose. Use a scale of 1, or leave the modality out of the layer's protocol."
            ))
        }
    };
    let v = p.get(key).and_then(Value::as_f64).ok_or_else(|| format!("Layer \"{layer}\": the {ty} block has no {key} to scale."))?;
    let out = if db { v + 20.0 * scale.log10() } else { v * scale };
    p.insert(key.into(), json!(out));
    Ok(Value::Object(p))
}

struct Block {
    layer: usize,
    ty: String,
    params: Value,
    interval: Map<String, Value>,
    start_s: f64,
    /// Where the plan ends the block's session: its layer's end, or where a later layer takes its type over.
    end_s: f64,
    /// The block's index in its layer's protocol.
    index: usize,
    /// Where the block stops when its protocol runs for its layer's length, in s on the composite's clock: its own windows,
    /// cut at its layer's end. It is the block's start when the block would start at or after that end.
    stops_s: f64,
    /// The later layer whose start stops the block under `override`, when one stops it before `stops_s`.
    ended_by: Option<usize>,
}

/// A layer on the composite's timeline: the protocol it names, its start and length, in s, and its protocol's own length.
struct Layer {
    name: String,
    start_s: f64,
    length_s: f64,
    /// The protocol's own length, in s: its `duration`, or, timed by `interval_count`, where its last block ends. `None`
    /// when it has none: a block of an interval-count protocol that never stops.
    protocol_s: Option<f64>,
    types: Vec<String>,
}

/// A length the composite sets that differs from one its contents set (`REQ-NPPS-71`). The outer one holds, and each is a
/// warning, never a refusal (the principal, 2026-12-14, `OI-NPPS-COMP-02`): [`length_mismatches`] lists them, the compiler
/// returns them with the descriptor and the validator reports them.
pub enum Mismatch {
    /// Layer `layer` (from 1), which names protocol `name`, runs for `layer_s`, and that protocol for `protocol_s`, both in
    /// s. The layer's length holds: its protocol runs as if it lasted `layer_s`.
    Layer { layer: usize, name: String, layer_s: f64, protocol_s: f64 },
    /// Under `override`, layer `by` (from 1, naming `by_name`) takes modality `ty` over at `at_s`, while block `index` (from
    /// 0) of layer `layer` (naming `name`) runs from `start_s` to `stops_s`, all in s on the composite's clock. The later
    /// layer holds: the block stops at `at_s`, or does not run when it would start at or after it.
    Override { layer: usize, name: String, index: usize, ty: String, by: usize, by_name: String, at_s: f64, start_s: f64, stops_s: f64 },
}

/// The single-protocol definition of `composite`. `members` maps a protocol name to its definition (the shape
/// `compile_json` takes as `def`). The result has `timingMode` (a duration, the end of the last block) and `modalities`,
/// each with `type`, `params`, an `interval` that states its absolute `startOffsetSeconds` and its `endOffsetSeconds`, the
/// `layer` it came from (from 0) and its `index` in that layer's protocol. A block the plan leaves no time to start is
/// not in it.
pub fn plan(composite: &Value, members: &Map<String, Value>) -> R<Value> {
    let (mut blocks, _) = place(composite, members)?;
    blocks.retain(|b| b.end_s > b.start_s);
    if blocks.is_empty() {
        return Err("The composite delivers nothing: every block is cut before it starts.".into());
    }
    let total = blocks.iter().map(|b| b.end_s).fold(0.0, f64::max);
    let modalities: Vec<Value> = blocks
        .into_iter()
        .map(|b| {
            let mut interval = b.interval;
            interval.insert("startOffsetSeconds".into(), json!(b.start_s));
            interval.insert("endOffsetSeconds".into(), json!(b.end_s));
            json!({ "type": b.ty, "enabled": true, "params": b.params, "interval": interval, "layer": b.layer, "index": b.index })
        })
        .collect();
    Ok(json!({ "timingMode": { "type": "duration", "seconds": total }, "modalities": modalities }))
}

/// Every length `composite` sets that differs from one its contents set, in the order of its layers (`REQ-NPPS-71`): a
/// layer that runs for longer or shorter than its protocol, then each block a later layer takes over under `override`
/// before that block would stop. The compiler returns these as warnings with the descriptor and the validator reports
/// each, both from here. A composite the plan cannot place is refused as [`plan`] refuses it.
pub fn length_mismatches(composite: &Value, members: &Map<String, Value>) -> R<Vec<Mismatch>> {
    let (blocks, layers) = place(composite, members)?;
    // Exactly equal is no difference; the 1 ns is floating-point noise, not a margin.
    let mut out: Vec<Mismatch> = layers
        .iter()
        .enumerate()
        .filter_map(|(i, l)| {
            let protocol_s = l.protocol_s.filter(|p| (l.length_s - p).abs() > 1e-9)?;
            Some(Mismatch::Layer { layer: i + 1, name: l.name.clone(), layer_s: l.length_s, protocol_s })
        })
        .collect();
    for b in &blocks {
        let Some(by) = b.ended_by else { continue };
        let (layer, taker) = (&layers[b.layer], &layers[by]);
        out.push(Mismatch::Override {
            layer: b.layer + 1,
            name: layer.name.clone(),
            index: b.index,
            ty: b.ty.clone(),
            by: by + 1,
            by_name: taker.name.clone(),
            at_s: taker.start_s,
            start_s: b.start_s,
            stops_s: b.stops_s,
        });
    }
    Ok(out)
}

/// Every block of `composite` on its timeline, each ending where its layer ends or where a later layer takes its type over
/// (`override`), and the layers in authored order. A block cut before it starts is kept here; [`plan`] drops it.
fn place(composite: &Value, members: &Map<String, Value>) -> R<(Vec<Block>, Vec<Layer>)> {
    let mode = composite["conflictResolution"].as_str().unwrap_or("merge");
    if !matches!(mode, "merge" | "sequential" | "override") {
        return Err(format!("Composite conflict resolution \"{mode}\" is not merge, sequential or override."));
    }
    let layers = composite["layers"].as_array().filter(|l| !l.is_empty()).ok_or("A composite needs at least one layer.")?;
    let mut blocks: Vec<Block> = Vec::new();
    let mut cursor = 0.0f64;
    let mut timeline: Vec<Layer> = Vec::new();
    for (li, layer) in layers.iter().enumerate() {
        let name = layer["protocolName"].as_str().ok_or("A composite layer has no protocol name.")?;
        let member = members.get(name).ok_or_else(|| format!("Composite layer \"{name}\" names a protocol that is not in the library."))?;
        let scale = layer["intensityScale"].as_f64().unwrap_or(1.0);
        if !(scale > 0.0 && scale <= 1.0) {
            return Err(format!("Composite layer \"{name}\" has intensity scale {scale}; it must be above 0 and at most 1. The layer is refused, not adjusted."));
        }
        // The layer's length holds over its protocol's, longer or shorter (REQ-NPPS-71): a difference is a warning
        // (`length_mismatches`), never a refusal.
        let natural = (member["timingMode"]["type"] == "duration").then(|| member["timingMode"]["seconds"].as_f64()).flatten();
        let length = match (layer["durationSeconds"].as_f64(), natural) {
            (Some(d), _) => d,
            (None, Some(n)) => n,
            (None, None) => {
                return Err(format!("Composite layer \"{name}\" names a protocol timed by interval_count, which has no length of its own. Give the layer a duration."))
            }
        };
        if !(length > 0.0) {
            return Err(format!("Composite layer \"{name}\" has no length."));
        }
        let start = if mode == "sequential" { cursor } else { layer["startOffsetSeconds"].as_f64().unwrap_or(0.0) };
        if !(start >= 0.0) {
            return Err(format!("Composite layer \"{name}\" starts before the composite does."));
        }
        cursor = start + length;
        let end = start + length;
        let count = (member["timingMode"]["type"] == "interval_count").then(|| member["timingMode"]["count"].clone());
        // The protocol run as if it lasted the layer's length: where each block stops then is where its windows stop, cut at
        // the layer's end (`compiler::block_end_ms`).
        let session = json!({ "timingMode": { "type": "duration", "seconds": length } });
        let mut types = Vec::new();
        for (index, m) in member["modalities"].as_array().into_iter().flatten().enumerate() {
            if m["enabled"] == false {
                continue;
            }
            let ty = m["type"].as_str().ok_or("A modality has no type.")?.to_string();
            let mut interval = m["interval"].as_object().cloned().unwrap_or_default();
            let offset = interval.get("startOffsetSeconds").and_then(Value::as_f64).unwrap_or(0.0);
            if let (Some(c), false) = (&count, interval.contains_key("repeatCount")) {
                interval.insert("repeatCount".into(), c.clone());
            }
            let stops_s = start + crate::compiler::block_end_ms(&session, &Value::Object(interval.clone())).map_or(offset, |ms| ms / 1000.0);
            types.push(ty.clone());
            blocks.push(Block {
                layer: li,
                params: scaled_params(&ty, &m["params"], scale, name)?,
                ty,
                interval,
                start_s: start + offset,
                end_s: end,
                index,
                stops_s,
                ended_by: None,
            });
        }
        let protocol_s = natural.or_else(|| crate::compiler::session_run_ms(member).map(|ms| ms / 1000.0));
        timeline.push(Layer { name: name.to_string(), start_s: start, length_s: length, protocol_s, types });
    }
    if mode == "override" {
        // Layers in the order they take over: by start, then as authored. A later layer stops an earlier one's blocks of the
        // types it has itself. Only a block that runs in its layer and would still be running then has a length the
        // takeover changes; one its layer's end already leaves no time to start is the layer's difference, not this one.
        let mut order: Vec<usize> = (0..timeline.len()).collect();
        order.sort_by(|&a, &b| timeline[a].start_s.partial_cmp(&timeline[b].start_s).unwrap_or(std::cmp::Ordering::Equal).then(a.cmp(&b)));
        for (pos, &later) in order.iter().enumerate() {
            let (cut, types) = (timeline[later].start_s, &timeline[later].types);
            for &earlier in &order[..pos] {
                for b in blocks.iter_mut().filter(|b| b.layer == earlier && types.contains(&b.ty) && cut < b.end_s) {
                    b.end_s = cut;
                    if b.start_s < b.stops_s && cut < b.stops_s - 1e-9 && b.ended_by.is_none() {
                        b.ended_by = Some(later);
                    }
                }
            }
        }
    }
    Ok((blocks, timeline))
}
