//! The field table (common/npps/fields.json), loaded once. Every modality's fields, their
//! spellings, kinds and defaults are data here and nowhere in code.

use serde_json::Value;
use std::sync::OnceLock;

static RAW: &str = include_str!("../../npps/fields.json");

pub struct Table(pub Value);

pub fn table() -> &'static Table {
    static T: OnceLock<Table> = OnceLock::new();
    T.get_or_init(|| Table(serde_json::from_str(RAW).expect("common/npps/fields.json is valid JSON")))
}

impl Table {
    pub fn alias(&self, key: &str) -> Option<&str> {
        self.0["aliases"].get(key).and_then(Value::as_str)
    }

    fn list_has(&self, section: &str, key: &str, modality: &str) -> bool {
        self.0[section]
            .get(key)
            .and_then(Value::as_array)
            .map_or(false, |a| a.iter().any(|m| m.as_str() == Some(modality)))
    }

    /// The canonical key `intensity` resolves to for this modality, if any.
    pub fn intensity_target(&self, modality: &str) -> Option<&str> {
        let obj = self.0["intensity_alias"].as_object()?;
        obj.iter()
            .filter(|(k, _)| !k.starts_with('$'))
            .find(|(_, v)| v.as_array().map_or(false, |a| a.iter().any(|m| m.as_str() == Some(modality))))
            .map(|(k, _)| k.as_str())
    }

    /// The hardware profile constant a retired key now is (`hardware_constants`), when `key` is one for this modality.
    pub fn hardware_constant(&self, key: &str, modality: &str) -> Option<&str> {
        let entry = self.0["hardware_constants"].get(key)?;
        let applies = entry["modalities"].as_array().map_or(false, |a| a.iter().any(|m| m.as_str() == Some(modality)));
        if applies { entry["profile"].as_str() } else { None }
    }

    pub fn percent_refused(&self, key: &str, modality: &str) -> bool {
        self.list_has("percent_refused", key, modality)
    }

    pub fn retired_wavelength(&self, value: &str) -> Option<Vec<&str>> {
        self.0["retired_wavelengths"]
            .get(value)
            .and_then(Value::as_array)
            .map(|a| a.iter().filter_map(Value::as_str).collect())
    }

    pub fn is_block_key(&self, key: &str) -> bool {
        self.0["block_keys"].as_array().map_or(false, |a| a.iter().any(|k| k.as_str() == Some(key)))
    }

    pub fn modality(&self, name: &str) -> Option<&Value> {
        self.0["modalities"].get(name)
    }

    /// The refusal of `value` in an enumerated field (one with `values`), or None when the field is not enumerated or
    /// the value is listed. A value that is not a string is refused as well: it is never given the field's default
    /// (REQ-NPPS-49). The message names the field by its `.npps` spelling, so the text and the JSON path read alike.
    pub fn enum_refusal(&self, modality: &str, field: &Value, value: &Value) -> Option<String> {
        let allowed = field["values"].as_array()?;
        if value.as_str().map_or(false, |v| allowed.iter().any(|a| a.as_str() == Some(v))) {
            return None;
        }
        let shown = match value {
            Value::String(v) => format!("'{v}'"),
            other => other.to_string(),
        };
        let list = allowed.iter().filter_map(Value::as_str).collect::<Vec<_>>();
        let list = match list.split_last() {
            Some((last, rest)) if !rest.is_empty() => format!("{} or {last}", rest.join(", ")),
            Some((last, _)) => last.to_string(),
            None => String::new(),
        };
        Some(format!(
            "{modality}: {} {shown} is not {list}. The protocol is refused, not given a default.",
            field["key"].as_str().unwrap_or("")
        ))
    }

    /// The first refusal among a block's enumerated fields, given its params as the normalised JSON (`json` names).
    /// An absent or null field is not refused here: absence takes the default (the parser) or is the encoder's to judge.
    pub fn enum_refusal_in(&self, modality: &str, params: &Value) -> Option<String> {
        let fields = self.modality(modality)?["fields"].as_array()?;
        fields.iter().filter(|f| f.get("values").is_some()).find_map(|f| {
            match params.get(f["json"].as_str().unwrap_or("")) {
                None | Some(Value::Null) => None,
                Some(v) => self.enum_refusal(modality, f, v),
            }
        })
    }

    /// The `quantity` field a short or canonical spelling names, for this modality.
    pub fn quantity_for(&self, modality: &str, key: &str) -> Option<&Value> {
        let m = self.modality(modality)?;
        m["fields"].as_array()?.iter().find(|f| {
            f["kind"] == "quantity" && (f["key"] == key || f["short"] == key)
        })
    }
}
