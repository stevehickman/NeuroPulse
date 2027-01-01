//! The serializer: models to `.npps` text, the inverse of the parser (OI-NPPS-CORE-01).
//!
//! The input is the shape `api::parse_json` returns: a protocol or composite, a zone, a condition, a
//! `wavelength_rules` set or a `limits` set, in the camelCase the apps' models use. Ids and timestamps are
//! the model's own and are ignored except where the file carries them (`id:`). The output is what the
//! web serializer wrote before this replaced it, byte for byte for everything the shipped library contains
//! (`tests/serialize.rs` holds that to `npps-serialize-golden.json`), with two deliberate differences.
//!
//! A duration of whole hours is written in minutes: the lexer has no hours unit, and the web writer's `1h` was a
//! file its own parser refused.
//!
//! The web `limits` writer derived the key by snake-casing the property name,
//! which gave `max_irradiance_m_wcm2` and `max_frequency_hz`, spellings the parser does not read, so a
//! written ceiling was dropped on the next load. The keys here are the parser's own (the table in
//! `parser/blocks.rs`), so a limits set survives a round trip.

use crate::js::num_string;
use crate::parser::blocks::{camel_modality, describe_invalid, limits_fields, to_socket_set, Conv, MODALITY_LIMITS_KEYS, NP_SOCKET_ID_MAX, NP_SOCKET_ID_MIN};
use serde_json::Value;

const INDENT: &str = "    ";

type R<T> = Result<T, String>;

fn esc(s: &str) -> String {
    s.replace('\\', "\\\\").replace('"', "\\\"").replace('\n', "\\n")
}

fn q(s: &str) -> String {
    format!("\"{}\"", esc(s))
}

fn str_arr(a: &[String]) -> String {
    if a.is_empty() {
        "[]".into()
    } else {
        format!("[{}]", a.iter().map(|s| q(s)).collect::<Vec<_>>().join(", "))
    }
}

fn format_time(seconds: f64) -> String {
    if seconds == 0.0 {
        "0s".into()
    } else if seconds % 60.0 == 0.0 {
        // No hours: the lexer's units are s and m, and the web writer's `1h` was a file its own parser refused.
        format!("{}m", num_string(seconds / 60.0))
    } else {
        format!("{}s", num_string(seconds))
    }
}

fn format_hz(hz: f64) -> String {
    format!("{}Hz", num_string(hz))
}

fn truthy(v: &Value) -> bool {
    match v {
        Value::Null => false,
        Value::Bool(b) => *b,
        Value::Number(n) => n.as_f64().map_or(false, |x| x != 0.0),
        Value::String(s) => !s.is_empty(),
        _ => true,
    }
}

/// A required field of a params object; a model without it cannot be written.
struct Params<'a> {
    modality: &'a str,
    v: &'a Value,
}

impl Params<'_> {
    fn field(&self, k: &str) -> R<&Value> {
        match &self.v[k] {
            Value::Null => Err(format!("{}: {k} is missing — an invalid params object, not a serialization choice.", self.modality)),
            v => Ok(v),
        }
    }
    fn num(&self, k: &str) -> R<f64> {
        self.field(k)?.as_f64().ok_or_else(|| format!("{}: {k} must be a number", self.modality))
    }
    fn n(&self, k: &str) -> R<String> {
        Ok(num_string(self.num(k)?))
    }
    fn s(&self, k: &str) -> R<&str> {
        self.field(k)?.as_str().ok_or_else(|| format!("{}: {k} must be a string", self.modality))
    }
    fn b(&self, k: &str) -> R<bool> {
        self.field(k)?.as_bool().ok_or_else(|| format!("{}: {k} must be true or false", self.modality))
    }
    fn hz(&self, k: &str) -> R<String> {
        Ok(format_hz(self.num(k)?))
    }
    fn opt_num(&self, k: &str) -> Option<f64> {
        self.v[k].as_f64()
    }
    fn strings(&self, k: &str) -> R<Vec<String>> {
        string_list(self.field(k)?, &format!("{}: {k}", self.modality))
    }
}

fn string_list(v: &Value, what: &str) -> R<Vec<String>> {
    v.as_array()
        .ok_or_else(|| format!("{what} must be a list"))?
        .iter()
        .map(|x| x.as_str().map(str::to_string).ok_or_else(|| format!("{what} must be a list of strings")))
        .collect()
}

fn modality_fields(kind: &str, params: &Value) -> R<Vec<String>> {
    let p = Params { modality: kind, v: params };
    Ok(match kind {
        "pbm_transcranial" => {
            let mut lines = vec![
                format!("wavelength: {}", q(p.s("wavelength")?)),
                format!("irradiance: {}mW_cm2", p.n("irradianceMWcm2")?),
                format!("frequency: {}", p.hz("frequencyHz")?),
                format!("duty_cycle: {}%", p.n("dutyCyclePercent")?),
            ];
            // `named` and `clinician_selected` are the internal discriminant and only the second is surface syntax.
            if params["zones"] == "clinician_selected" {
                lines.push("zones: clinician_selected".into());
            } else if params["zoneRefs"].as_array().map_or(false, |a| !a.is_empty()) {
                lines.push(format!("zones: {}", str_arr(&p.strings("zoneRefs")?)));
            } else {
                return Err("pbm_transcranial: zones is 'named' but zoneRefs is empty — a named target must list at least one zone. This is an invalid params object, not a serialization choice.".into());
            }
            lines
        }
        "pbm_intranasal" => vec![
            format!("wavelength: {}", q(p.s("wavelength")?)),
            format!("irradiance: {}mW_cm2", p.n("irradianceMWcm2")?),
            format!("frequency: {}", p.hz("frequencyHz")?),
            format!("duty_cycle: {}%", p.n("dutyCyclePercent")?),
        ],
        "eeg_neurofeedback" => {
            let mut lines = vec![format!("band: {}", p.s("band")?)];
            if params["channels"] == "custom" && truthy(&params["customChannels"]) {
                lines.push(format!("custom_channels: {}", str_arr(&p.strings("customChannels")?)));
            } else {
                lines.push(format!("channels: {}", p.s("channels")?));
            }
            lines.push(format!("closed_loop: {}", p.b("closedLoopEnabled")?));
            // Written only when it is not the default, so a protocol that never named a reference reads as it was written.
            if let Some(r) = params["reference"].as_str().filter(|r| *r != "linked_ear") {
                lines.push(format!("reference: {r}"));
            }
            lines
        }
        "bes_tacs" => vec![
            format!("frequency: {}", p.hz("frequencyHz")?),
            format!("intensity: {}mA", p.n("intensityMilliamps")?),
            format!("waveform: {}", p.s("waveform")?),
        ],
        "tdcs" => {
            let pairs = p
                .field("electrodePairs")?
                .as_array()
                .ok_or("tdcs: electrodePairs must be a list")?
                .iter()
                .map(|pair| match (pair[0].as_str(), pair[1].as_str()) {
                    (Some(a), Some(b)) => Ok(format!("[{}, {}]", q(a), q(b))),
                    _ => Err("tdcs: an electrode pair is two names".to_string()),
                })
                .collect::<R<Vec<_>>>()?
                .join(", ");
            vec![
                format!("intensity: {}mA", p.n("intensityMilliamps")?),
                format!("electrode_pairs: [{pairs}]"),
                format!("ramp: {}s", p.n("rampSeconds")?),
            ]
        }
        "vns_hrv" => {
            let mut lines = vec![
                format!("frequency: {}", p.hz("frequencyHz")?),
                format!("intensity: {}mA", p.n("intensityMilliamps")?),
                format!("hrv_protocol: {}", p.s("hrvProtocol")?),
                format!("breathing_rate: {}", p.n("resonanceBreathingRate")?),
            ];
            // The optional study parameters are written only when authored, so a block without them round-trips unchanged.
            for key in ["side", "trigger"] {
                if let Some(v) = params[key].as_str() {
                    lines.push(format!("{}: {v}", snake(key)));
                }
            }
            for key in ["pulseWidthUs", "burstSeconds"] {
                if let Some(n) = p.opt_num(key) {
                    lines.push(format!("{}: {}", snake(key), num_string(n)));
                }
            }
            lines
        }
        "audio_entrainment" => {
            let mut lines = Vec::new();
            if let Some(h) = p.opt_num("binauralBeatsHz") {
                lines.push(format!("binaural_hz: {}", format_hz(h)));
            }
            if let Some(h) = p.opt_num("isochronicTonesHz") {
                lines.push(format!("isochronic_hz: {}", format_hz(h)));
            }
            if let Some(s) = params["shape"].as_str() {
                lines.push(format!("shape: {}", q(s)));
            }
            if let Some(h) = params["shapeHash"].as_str() {
                lines.push(format!("shape_hash: {}", q(h)));
            }
            lines.push(match params["noiseType"].as_str() {
                Some(n) => format!("noise: {n}"),
                None => "noise: none".into(),
            });
            lines.push(format!("carrier_hz: {}", p.hz("carrierHz")?));
            lines.push(format!("volume: {}dB", p.n("volumeDb")?));
            lines.push(format!("eeg_adaptive: {}", p.b("eegAdaptive")?));
            lines.push(format!("bone_conduction_pacer: {}", p.b("boneConductionPacer")?));
            lines
        }
        "visual_stimulation" => vec![
            format!("frequency: {}", p.hz("frequencyHz")?),
            format!("mode: {}", p.s("mode")?),
            format!("emdr_cadence: {}", p.hz("emdrCadenceHz")?),
            format!("enable_irlt: {}", p.b("enableIrlt")?),
        ],
        "qeeg_21ch" => vec![
            format!("montage: {}", p.s("montage")?),
            format!("sloreta_enabled: {}", p.b("sloretaEnabled")?),
            format!("reference: {}", p.s("reference")?),
        ],
        "tms" => vec![
            format!("tms_protocol: {}", p.s("tmsProtocol")?),
            format!("frequency: {}", p.hz("frequencyHz")?),
            format!("intensity_percent_mt: {}", p.n("intensityPercentMT")?),
            format!("target: {}", p.s("target")?),
            format!("pulse_count: {}", p.n("pulseCount")?),
        ],
        "pbm_deep_1170nm" => vec![
            format!("intensity_mw_cm2: {}", p.n("intensityMWcm2")?),
            format!("frequency: {}", p.hz("frequencyHz")?),
            format!("duty_cycle: {}%", p.n("dutyCyclePercent")?),
        ],
        "clinical_tacs" => vec![
            format!("frequency: {}", p.hz("frequencyHz")?),
            format!("intensity: {}mA", p.n("intensityMilliamps")?),
            format!("channel_count: {}", p.n("channelCount")?),
            format!("waveform: {}", p.s("waveform")?),
        ],
        "hd_tdcs" => vec![
            format!("target: {}", p.s("target")?),
            format!("montage: {}", p.s("montage")?),
            format!("intensity: {}mA", p.n("intensityMilliamps")?),
        ],
        "cervical_vns" => vec![
            format!("frequency: {}", p.hz("frequencyHz")?),
            format!("intensity: {}mA", p.n("intensityMilliamps")?),
        ],
        "vibrotactile_40hz" => vec![
            format!("intensity_g: {}", p.n("intensityG")?),
            format!("sync_to_audio: {}", p.b("syncToAudio")?),
            format!("sync_to_visual: {}", p.b("syncToVisual")?),
        ],
        other => return Err(format!("Unknown modality type: {other}")),
    })
}

fn modality(m: &Value, level: usize) -> R<String> {
    let pad = INDENT.repeat(level);
    let kind = m["type"].as_str().ok_or("a modality has no type")?;
    let mut lines = vec![format!("{pad}{kind} {{")];
    for f in modality_fields(kind, &m["params"])? {
        lines.push(format!("{pad}{INDENT}{f}"));
    }
    let iv = &m["interval"];
    let on = iv["intervalOnSeconds"].as_f64().unwrap_or(0.0);
    let off = iv["intervalOffSeconds"].as_f64().unwrap_or(0.0);
    let start = iv["startOffsetSeconds"].as_f64().unwrap_or(0.0);
    if start > 0.0 {
        lines.push(format!("{pad}{INDENT}start: {}", format_time(start)));
    }
    if !(on == 0.0 && off == 0.0) {
        lines.push(format!("{pad}{INDENT}interval_on: {}", format_time(on)));
        lines.push(format!("{pad}{INDENT}interval_off: {}", format_time(off)));
        match iv["repeatCount"].as_f64() {
            Some(n) => lines.push(format!("{pad}{INDENT}repeat: {}", num_string(n))),
            None => lines.push(format!("{pad}{INDENT}repeat: until_end")),
        }
    }
    if m["enabled"] == false {
        lines.push(format!("{pad}{INDENT}enabled: false"));
    }
    lines.push(format!("{pad}}}"));
    Ok(lines.join("\n"))
}

/// `pulseWidthUs` to `pulse_width_us`: the file's spelling of a model key.
fn snake(camel: &str) -> String {
    let mut out = String::new();
    for c in camel.chars() {
        if c.is_ascii_uppercase() {
            out.push('_');
            out.push(c.to_ascii_lowercase());
        } else {
            out.push(c);
        }
    }
    out
}

fn text<'a>(v: &'a Value, k: &str) -> &'a str {
    v[k].as_str().unwrap_or("")
}

fn references(refs: &[Value]) -> String {
    if refs.is_empty() {
        return "[]".into();
    }
    let one = |r: &Value| match r {
        Value::String(s) => q(s),
        o => format!("[{}, {}]", q(text(o, "label")), q(text(o, "url"))),
    };
    format!("[{}]", refs.iter().map(one).collect::<Vec<_>>().join(", "))
}

/// The header fields `protocol` and `composite` share, in the order the web serializer wrote them.
fn header(_kind: &str, def: &Value, lines: &mut Vec<String>) -> R<()> {
    lines.push(format!("{INDENT}id: {}", q(text(def, "id"))));
    // Identity metadata (SWR-FM-01): written when the model carries it, so a protocol read with a family id is written
    // back with it.
    if !text(def, "familyId").is_empty() {
        lines.push(format!("{INDENT}family_id: {}", q(text(def, "familyId"))));
    }
    // A protocol or composite states no hardware version: only a zone does (SWR-HV-05), and the parser refuses the field
    // on anything else. A model that carries one (a compile-time input, not authored) is written without it.
    lines.push(format!("{INDENT}description: {}", q(text(def, "description"))));
    lines.push(format!("{INDENT}author: {}", q(text(def, "author"))));
    lines.push(format!("{INDENT}version: {}", q(text(def, "version"))));
    if def["isReadOnly"] == true {
        lines.push(format!("{INDENT}readonly: true"));
    }
    // The used flag travels with the protocol in export (SWR-WO-03); it is not part of the content hash.
    if def["isUsed"] == true {
        lines.push(format!("{INDENT}used: true"));
    }
    lines.push(format!("{INDENT}tags: {}", str_arr(&string_list(&def["tags"], "tags")?)));
    if let Some(c) = def["conditions"].as_array().filter(|c| !c.is_empty()) {
        lines.push(format!("{INDENT}conditions: {}", str_arr(&string_list(&Value::Array(c.clone()), "conditions")?)));
    }
    if let Some(r) = def["references"].as_array().filter(|r| !r.is_empty()) {
        lines.push(format!("{INDENT}references: {}", references(r)));
    }
    Ok(())
}

fn single(p: &Value) -> R<String> {
    let mut lines = vec![format!("protocol {} {{", q(text(p, "name")))];
    header("protocol", p, &mut lines)?;
    let tm = &p["timingMode"];
    if tm["type"] == "duration" {
        lines.push(format!("{INDENT}duration: {}", format_time(tm["seconds"].as_f64().ok_or("timingMode.seconds must be a number")?)));
    } else {
        lines.push(format!("{INDENT}interval_count: {}", num_string(tm["count"].as_f64().ok_or("timingMode.count must be a number")?)));
    }
    for (json_key, key) in [("sessionsPerWeek", "sessions_per_week"), ("courseWeeks", "course_weeks")] {
        if let Some(n) = p[json_key].as_f64() {
            lines.push(format!("{INDENT}{key}: {}", num_string(n)));
        }
    }
    for m in p["modalities"].as_array().ok_or("modalities must be a list")? {
        lines.push(String::new());
        lines.push(modality(m, 1)?);
    }
    lines.push("}".into());
    Ok(lines.join("\n"))
}

fn composite(c: &Value) -> R<String> {
    let mut lines = vec![format!("composite {} {{", q(text(c, "name")))];
    header("composite", c, &mut lines)?;
    lines.push(format!("{INDENT}conflict_resolution: {}", text(c, "conflictResolution")));
    for l in c["layers"].as_array().ok_or("layers must be a list")? {
        lines.push(String::new());
        lines.push(format!("{INDENT}layer {} {{", q(text(l, "protocolName"))));
        lines.push(format!("{INDENT}{INDENT}start: {}", format_time(l["startOffsetSeconds"].as_f64().unwrap_or(0.0))));
        if let Some(d) = l["durationSeconds"].as_f64() {
            lines.push(format!("{INDENT}{INDENT}duration: {}", format_time(d)));
        }
        let scale = l["intensityScale"].as_f64().unwrap_or(1.0);
        if (scale - 1.0).abs() > 0.001 {
            lines.push(format!("{INDENT}{INDENT}intensity_scale: {}", num_string(scale)));
        }
        lines.push(format!("{INDENT}}}"));
    }
    lines.push("}".into());
    Ok(lines.join("\n"))
}

/// A zone's socket list is canonicalised on the way out, so the writer holds the contract the reader does: a
/// zone carrying `[0, 4, 4, 999]` is refused here rather than written into a file its own parser rejects.
fn zone(z: &Value) -> R<String> {
    let name = text(z, "name");
    let canonical = |raw: &[Value], what: &str| -> R<Vec<i64>> {
        let (sockets, invalid) = to_socket_set(raw);
        if !invalid.is_empty() {
            return Err(format!(
                "cannot serialize zone \"{name}\"{what}: {} {} on this helmet — ids are whole numbers {NP_SOCKET_ID_MIN}–{NP_SOCKET_ID_MAX}",
                invalid.iter().map(|v| describe_invalid(v)).collect::<Vec<_>>().join(", "),
                if invalid.len() == 1 { "is not a socket" } else { "are not sockets" },
            ));
        }
        Ok(sockets)
    };
    // The socket list for each hardware version. A model with `socketsByVersion` is written from it; one with only
    // `sockets` (every zone before hardware versions) is version 1, which is how an existing zone file migrates: on its
    // next save. A model carrying both must agree on version 1, or an edit made to `sockets` would be dropped silently.
    let flat = canonical(&z["sockets"].as_array().cloned().unwrap_or_default(), "")?;
    let mut versions: Vec<(u32, Vec<i64>)> = Vec::new();
    if let Some(map) = z["socketsByVersion"].as_object().filter(|m| !m.is_empty()) {
        for (k, v) in map {
            let version = k
                .parse::<u32>()
                .ok()
                .filter(|n| *n >= 1)
                .ok_or_else(|| format!("cannot serialize zone \"{name}\": '{k}' is not a hardware version (a whole number of 1 or more)"))?;
            versions.push((version, canonical(v.as_array().ok_or_else(|| format!("cannot serialize zone \"{name}\": socketsByVersion[{k}] must be a list"))?, &format!(" (hardware version {version})"))?));
        }
        versions.sort_by_key(|(v, _)| *v);
        if z["sockets"].is_array() {
            let v1 = versions.iter().find(|(v, _)| *v == 1).map(|(_, s)| s.clone()).unwrap_or_default();
            if v1 != flat {
                return Err(format!(
                    "cannot serialize zone \"{name}\": 'sockets' and socketsByVersion[1] disagree — both are the hardware version 1 list; change one"
                ));
            }
        }
    } else {
        versions.push((1, flat));
    }
    let mut lines = vec![format!("zone {} {{", q(name))];
    if !text(z, "id").is_empty() {
        lines.push(format!("{INDENT}id: {}", q(text(z, "id"))));
    }
    if !text(z, "description").is_empty() {
        lines.push(format!("{INDENT}description: {}", q(text(z, "description"))));
    }
    for (version, sockets) in &versions {
        lines.push(format!("{INDENT}hardware_version {version} {{"));
        lines.push(format!(
            "{INDENT}{INDENT}sockets: [{}]",
            sockets.iter().map(i64::to_string).collect::<Vec<_>>().join(", ")
        ));
        lines.push(format!("{INDENT}}}"));
    }
    if z["types"].is_array() {
        lines.push(format!("{INDENT}types: {}", str_arr(&string_list(&z["types"], "types")?)));
    }
    if truthy(&z["excludeTypes"]) {
        lines.push(format!("{INDENT}exclude_types: true"));
    }
    lines.push("}".into());
    Ok(lines.join("\n"))
}

fn condition(c: &Value) -> R<String> {
    let mut lines = vec![format!("condition {} {{", q(text(c, "name")))];
    if !text(c, "id").is_empty() {
        lines.push(format!("{INDENT}id: {}", q(text(c, "id"))));
    }
    lines.push(format!("{INDENT}link: {}", q(text(c, "link"))));
    if !text(c, "code").is_empty() {
        lines.push(format!("{INDENT}code: {}", q(text(c, "code"))));
    }
    if !text(c, "description").is_empty() {
        lines.push(format!("{INDENT}description: {}", q(text(c, "description"))));
    }
    lines.push("}".into());
    Ok(lines.join("\n"))
}

fn pulse_shape(s: &Value) -> R<String> {
    let problems = crate::pulse_shape::problems(s);
    if !problems.is_empty() {
        return Err(format!("a pulse shape that cannot be rendered is not written: {}", problems.join("; ")));
    }
    let mut lines = vec![format!("pulse_shape {} {{", q(text(s, "name")))];
    if !text(s, "id").is_empty() {
        lines.push(format!("{INDENT}id: {}", q(text(s, "id"))));
    }
    lines.push(format!("{INDENT}duty: {}%", num_string(s["dutyPercent"].as_f64().unwrap_or(0.0))));
    match s["rampPercent"].as_f64() {
        Some(pct) => lines.push(format!("{INDENT}ramp: {}%", num_string(pct))),
        None => lines.push(format!("{INDENT}ramp: {}ms", num_string(s["rampMs"].as_f64().unwrap_or(0.0)))),
    }
    lines.push(format!("{INDENT}curve: {}", text(s, "curve")));
    for k in ["description", "author", "source"] {
        if !text(s, k).is_empty() {
            lines.push(format!("{INDENT}{k}: {}", q(text(s, k))));
        }
    }
    // The creator's signature travels with the shape (REQ-NPPS-37); a shape not signed writes neither.
    for (k, j) in [("creator_key", "creatorKey"), ("signature", "signature")] {
        if !text(s, j).is_empty() {
            lines.push(format!("{INDENT}{k}: {}", q(text(s, j))));
        }
    }
    lines.push("}".into());
    Ok(lines.join("\n"))
}

fn wavelength_rules(w: &Value) -> R<String> {
    let mut lines = vec![format!("wavelength_rules {} {{", q(text(w, "name")))];
    lines.push(format!("{INDENT}level: {}", text(w, "level")));
    if !text(w, "version").is_empty() {
        lines.push(format!("{INDENT}version: {}", q(text(w, "version"))));
    }
    if !text(w, "description").is_empty() {
        lines.push(format!("{INDENT}description: {}", q(text(w, "description"))));
    }
    for c in w["channels"].as_array().ok_or("channels must be a list")? {
        lines.push(String::new());
        lines.push(format!("{INDENT}channel {} {{", q(text(c, "element"))));
        for (k, j) in [("nominal_nm", "nominalNm"), ("min_nm", "minNm"), ("max_nm", "maxNm")] {
            let v = c[j].as_f64().ok_or_else(|| format!("wavelengthRules {j} must be a number"))?;
            lines.push(format!("{INDENT}{INDENT}{k}: {}", num_string(v)));
        }
        lines.push(format!("{INDENT}}}"));
    }
    lines.push("}".into());
    Ok(lines.join("\n"))
}

fn limits(l: &Value) -> R<String> {
    let mut lines = vec![format!("limits {} {{", q(text(l, "name")))];
    lines.push(format!("{INDENT}level: {}", text(l, "level")));
    for (k, j) in [("helmet_id", "helmetId"), ("individual_id", "individualId"), ("description", "description")] {
        if !text(l, j).is_empty() {
            lines.push(format!("{INDENT}{k}: {}", q(text(l, j))));
        }
    }
    for kind in MODALITY_LIMITS_KEYS {
        let block = &l[camel_modality(kind)];
        let Some(obj) = block.as_object() else { continue };
        let mut body = Vec::new();
        let mut written: Vec<&str> = Vec::new();
        for (key, out, conv) in limits_fields(kind) {
            // Several spellings can read into one property; the first is the one written.
            if matches!(conv, Conv::Retired(_)) || written.contains(out) {
                continue;
            }
            let Some(v) = obj.get(*out).filter(|v| !v.is_null()) else { continue };
            written.push(out);
            body.push(match conv {
                Conv::Num => format!("{key}: {}", num_string(v.as_f64().ok_or_else(|| format!("{kind} limits: {out} must be a number"))?)),
                Conv::List => format!("{key}: {}", str_arr(&string_list(v, &format!("{kind} limits: {out}"))?)),
                Conv::Flag => format!("{key}: {}", v.as_bool().ok_or_else(|| format!("{kind} limits: {out} must be true or false"))?),
                Conv::Retired(_) => unreachable!(),
            });
        }
        if body.is_empty() {
            continue;
        }
        lines.push(format!("{INDENT}{kind} {{"));
        lines.extend(body.into_iter().map(|b| format!("{INDENT}{INDENT}{b}")));
        lines.push(format!("{INDENT}}}"));
    }
    lines.push("}".into());
    Ok(lines.join("\n"))
}

/// One item of a serialize request: `{"kind":"single","protocol":…}`, `{"kind":"composite","composite":…}`,
/// `{"kind":"zone","zone":…}`, `{"kind":"condition","condition":…}`,
/// `{"kind":"wavelengthRules","wavelengthRules":…}` or `{"kind":"limits","limits":…}`.
pub fn serialize_item(item: &Value) -> R<String> {
    let kind = item["kind"].as_str().ok_or("a serialize item needs a kind")?;
    let body = |k: &str| match &item[k] {
        Value::Null => Err(format!("a '{kind}' item needs a '{k}'")),
        v => Ok(v),
    };
    match kind {
        "single" => single(body("protocol")?),
        "composite" => composite(body("composite")?),
        "zone" => zone(body("zone")?),
        "condition" => condition(body("condition")?),
        "pulseShape" => pulse_shape(body("pulseShape")?),
        "wavelengthRules" => wavelength_rules(body("wavelengthRules")?),
        "limits" => limits(body("limits")?),
        other => Err(format!("unknown serialize item kind '{other}'")),
    }
}

// ── The share form (NP-SW-001 SWR-WO-07; OI-PRIV-11 part 2, the principal, 2026-11-16) ──────────────────────────────────

/// Mints the new ids of one share export from the caller's random bytes. The core has no entropy source of its own
/// (as for a session uuid, the caller supplies it); each id is 16 bytes of HKDF-SHA-256 output over those bytes, written
/// as a version 4 UUID, so one 32-byte seed serves a file of any length and no id repeats.
pub struct ShareIds {
    seed: [u8; 32],
    minted: u32,
    families: Vec<(String, String)>,
}

impl ShareIds {
    pub fn new(seed: [u8; 32]) -> Self {
        Self { seed, minted: 0, families: Vec::new() }
    }

    fn mint(&mut self) -> String {
        let mut b = [0u8; 16];
        let info = [b"neurone share id ".as_slice(), &self.minted.to_be_bytes()].concat();
        hkdf::Hkdf::<sha2::Sha256>::new(None, &self.seed).expand(&info, &mut b).expect("16 bytes is a valid HKDF output length");
        self.minted += 1;
        b[6] = (b[6] & 0x0f) | 0x40;
        b[8] = (b[8] & 0x3f) | 0x80;
        let h: String = b.iter().map(|x| format!("{x:02x}")).collect();
        format!("{}-{}-{}-{}-{}", &h[0..8], &h[8..12], &h[12..16], &h[16..20], &h[20..32])
    }

    /// The new family id for `old`: variants of one family in one file stay one family.
    fn family(&mut self, old: &str) -> String {
        if let Some((_, new)) = self.families.iter().find(|(o, _)| o == old) {
            return new.clone();
        }
        let new = self.mint();
        self.families.push((old.to_string(), new.clone()));
        new
    }
}

/// An item as it is written for someone else. A protocol or composite loses its used flag and gets a new `id`, and a new
/// `family_id` where it has one, so a copy says nothing about what the sender ran and cannot be matched to the sender's
/// library or to another recipient's copy by id. A limits set keeps its level and loses `helmet_id` and `individual_id`.
/// Every other field, and every other kind of item, is written as it is: the name, description, author, tags and
/// conditions are the sender's own words. The content is unchanged, so the content hash is too.
pub fn share_item(item: &Value, ids: &mut ShareIds) -> R<Value> {
    let kind = item["kind"].as_str().ok_or("a serialize item needs a kind")?;
    let mut out = item.clone();
    match kind {
        "single" | "composite" => {
            let key = if kind == "single" { "protocol" } else { "composite" };
            let def = out[key].as_object_mut().ok_or_else(|| format!("a '{kind}' item needs a '{key}'"))?;
            def.remove("isUsed");
            def.insert("id".into(), Value::String(ids.mint()));
            let family = def.get("familyId").and_then(Value::as_str).unwrap_or("").to_string();
            if !family.is_empty() {
                def.insert("familyId".into(), Value::String(ids.family(&family)));
            }
        }
        "limits" => {
            let l = out["limits"].as_object_mut().ok_or("a 'limits' item needs a 'limits'")?;
            l.remove("helmetId");
            l.remove("individualId");
        }
        _ => {}
    }
    Ok(out)
}
