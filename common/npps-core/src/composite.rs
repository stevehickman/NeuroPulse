//! A composite as one timed plan (`OI-NPPS-COMP-01`, option A; `SWR-PL-01`).
//!
//! A composite layers named protocols on one timeline. [`plan`] turns it into the definition of a single protocol: the
//! same shape the protocol compiler and the identity hash read, with every block placed on the composite's clock, held
//! to the end of its layer, and its dose scaled. The compiler builds the descriptor from that definition and the
//! identity hashes it, so a composite's identity is the identity of what it delivers and not of how it was written.
//!
//! **The rules, each of which refuses and none of which reshapes (`CLAUDE.md` §3):**
//! * `merge`: layers run at their authored starts, at once where they overlap.
//! * `sequential`: layer N starts when layer N-1 ends. The authored start is not read.
//! * `override`: where a later layer (by start, then by authored order) overlaps an earlier one, the earlier layer's
//!   blocks of every modality type the later layer has stop at the later layer's start. A block that has not ended by
//!   then is refused (below).
//! * A layer runs for its `durationSeconds`, or for its protocol's own length when it states none. It may not run longer
//!   than its protocol, and a protocol timed by `interval_count` has no length, so its layer must state one.
//! * `intensityScale` is above 0 and at most 1 (the validator's range, `VALIDATE_PARAM_LAYER_INTENSITY_SCALE`). It scales
//!   the dose field of each block: irradiance, stimulation current, vibration gain, and an audio level as sound
//!   pressure (a dB figure moves by 20 log10 of the scale). A block with no dose to scale (acquisition) is left alone.
//!   A modality with a dose the compiler cannot scale refuses any scale other than 1.
//! * Two blocks of one modality type that overlap in time and come from different layers are refused, except
//!   transcranial PBM on sockets that share none. That check needs the zone namespace, so it is the compiler's
//!   (`compiler::compile_composite`), not the plan's: an identity is not a validity check.
//! * No block may be ended before its own end, by its layer's `durationSeconds` or by a later layer under `override`, or
//!   removed, on any modality (`REQ-NPPS-71`; the principal ruled it for TMS on 2026-12-13, `OI-NPPS-TMS-02`, and for
//!   every modality on 2026-12-14, `OI-NPPS-COMP-02`). Which of the two values is meant cannot be known, so the composite
//!   is refused with both named. That is a validity check too, so the compiler and the validator make it
//!   ([`layer_blocks`]), not the plan, which still ends a block's span where its layer ends or is taken over.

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
    end_s: f64,
    /// The block's index in its layer's protocol.
    index: usize,
    /// Where the block stops in its own protocol, in s from its layer's start (`compiler::block_end_ms`), which the composite
    /// may not cut (`REQ-NPPS-71`). `None` for a block with no end of its own.
    own_end_s: Option<f64>,
    /// The later layer whose start stops the block under `override`, when one stops it before its own layer ends.
    ended_by: Option<usize>,
}

/// A layer on the composite's timeline: the protocol it names, and its start and length, in s.
struct Layer {
    name: String,
    start_s: f64,
    length_s: f64,
    types: Vec<String>,
}

/// An enabled block of one of a composite's layers, where [`plan`] places it (`REQ-NPPS-71`).
pub struct LayerBlock {
    /// The layer's number, from 1, and the protocol it names (a key of the composite's members).
    pub layer: usize,
    pub layer_name: String,
    /// The block's index in that protocol; the compiler numbers it one more.
    pub index: usize,
    /// The block's modality type.
    pub ty: String,
    /// What would end the block before its own end, if anything would.
    pub cut: Option<Cut>,
}

/// What would end a block before its own end, or remove it (`REQ-NPPS-71`). A refusal names both values, because which of
/// them is meant cannot be known (the principal: for TMS on 2026-12-13, `OI-NPPS-TMS-02`; for every modality on
/// 2026-12-14, `OI-NPPS-COMP-02`).
pub enum Cut {
    /// The layer's length ends the block: the layer runs for `layer_s`, and the block runs to `block_s` in its protocol, both
    /// in s from the layer's start.
    Layer { layer_s: f64, block_s: f64 },
    /// A later layer takes the block's type over under `override`: layer `by` (its number, from 1, and the protocol it
    /// names) starts at `at_s`, and the block runs to `block_s`, both in s on the composite's clock.
    Override { by: usize, by_name: String, at_s: f64, block_s: f64 },
}

/// The single-protocol definition of `composite`. `members` maps a protocol name to its definition (the shape
/// `compile_json` takes as `def`). The result has `timingMode` (a duration, the end of the last block) and `modalities`,
/// each with `type`, `params`, an `interval` that states its absolute `startOffsetSeconds` and its `endOffsetSeconds`,
/// and the `layer` it came from.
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
            json!({ "type": b.ty, "enabled": true, "params": b.params, "interval": interval, "layer": b.layer })
        })
        .collect();
    Ok(json!({ "timingMode": { "type": "duration", "seconds": total }, "modalities": modalities }))
}

/// Each enabled block of each of `composite`'s layers, placed as [`plan`] places it, with what would end it before its own
/// end or remove it (`REQ-NPPS-71`). The compiler refuses a composite with any such cut and the validator reports each
/// one, both from this function, so the two cannot disagree. A composite the plan cannot place is refused as [`plan`]
/// refuses it.
pub fn layer_blocks(composite: &Value, members: &Map<String, Value>) -> R<Vec<LayerBlock>> {
    let (blocks, layers) = place(composite, members)?;
    Ok(blocks
        .iter()
        .map(|b| {
            let layer = &layers[b.layer];
            // Exactly at the cut is not early; the 1 ns is floating-point noise, not a margin.
            let cut = b.own_end_s.filter(|own| layer.start_s + own > b.end_s + 1e-9).map(|own| match b.ended_by {
                Some(by) => Cut::Override { by: by + 1, by_name: layers[by].name.clone(), at_s: layers[by].start_s, block_s: layer.start_s + own },
                None => Cut::Layer { layer_s: layer.length_s, block_s: own },
            });
            LayerBlock { layer: b.layer + 1, layer_name: layer.name.clone(), index: b.index, ty: b.ty.clone(), cut }
        })
        .collect())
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
        let natural = (member["timingMode"]["type"] == "duration").then(|| member["timingMode"]["seconds"].as_f64()).flatten();
        let length = match (layer["durationSeconds"].as_f64(), natural) {
            (Some(d), Some(n)) if d > n => {
                return Err(format!("Composite layer \"{name}\" runs for {d} s, longer than its protocol's {n} s. A layer is cut short, never repeated or stretched."))
            }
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
            // The block's own end, which the composite may not cut (`REQ-NPPS-71`), from its protocol as authored.
            let own_end_s = crate::compiler::block_end_ms(member, &m["interval"]).map(|ms| ms / 1000.0);
            types.push(ty.clone());
            blocks.push(Block {
                layer: li,
                params: scaled_params(&ty, &m["params"], scale, name)?,
                ty,
                interval,
                start_s: start + offset,
                end_s: end,
                index,
                own_end_s,
                ended_by: None,
            });
        }
        timeline.push(Layer { name: name.to_string(), start_s: start, length_s: length, types });
    }
    if mode == "override" {
        // Layers in the order they take over: by start, then as authored. A later layer cuts an earlier one's blocks of the
        // types it has itself.
        let mut order: Vec<usize> = (0..timeline.len()).collect();
        order.sort_by(|&a, &b| timeline[a].start_s.partial_cmp(&timeline[b].start_s).unwrap_or(std::cmp::Ordering::Equal).then(a.cmp(&b)));
        for (pos, &later) in order.iter().enumerate() {
            let (cut, types) = (timeline[later].start_s, &timeline[later].types);
            for &earlier in &order[..pos] {
                for b in blocks.iter_mut().filter(|b| b.layer == earlier && types.contains(&b.ty) && cut < b.end_s) {
                    b.end_s = cut;
                    b.ended_by = Some(later);
                }
            }
        }
    }
    Ok((blocks, timeline))
}
