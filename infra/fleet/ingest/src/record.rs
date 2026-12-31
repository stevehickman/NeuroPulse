//! The SHDR fleet record's parser (`NP-FW-HUB-001` §6.12; `REQ-SHDR-21`, `REQ-SHDR-22`; `OI-FLEET-02`).
//!
//! The hub writes the record (`firmware/hub_control/src/np_shdr_record.c`), the phone uploads it unread, and this turns
//! it into rows of the SHDR fleet schema for [`crate::Ingest::stage`]: `{"devices": [{…}], "<table>": [{…}, …]}`, by
//! the schema's column names, bytea as `\x…` hex and a date as its month's first day. The record names tables and
//! columns by number. [`TABLES`] is schema revision K's list, and a test reads `ci/shdr/shdr_fleet_schema.sql` so the
//! two cannot drift apart.
//!
//! **Two refusals.** A record of a format or schema revision this does not read is [`Refusal::NotRead`] (`503`): an
//! ingest that reads it may come, so the phone keeps it. A record of format 2 and revision K that breaks §6.12 is
//! [`Refusal::Malformed`] (`400`): it is the hub's fault and would be refused every time. The tables' own constraints
//! (a required column left out, a value its `CHECK` refuses) are checked after this, when the rows are loaded
//! (`REQ-SHDR-14` (g)), and also answer `400`.
//!
//! **Every record is one length** (`REQ-FWHUB-152`): the hub fills it with zeros to a multiple of 1 KiB it computes from
//! the longest record it can write, so the length says nothing about the helmet. A record of another length, or with
//! anything but zeros after its last section, breaks the format.
//!
//! **What a record cannot carry:** `id`, `warranty_token` and the month anchors have no number in [`TABLES`], so no
//! record names them. The service writes the header's token into every row, and the batch writes the month.

use crate::{RecordParser, Refusal};
use serde_json::{Map, Value};

/// `NPSR`.
pub const MAGIC: [u8; 4] = *b"NPSR";
/// The layout this reads. Format 1 had no fill.
pub const FORMAT: u8 = 2;
/// Every record's length is a multiple of this (`NP_SHDR_REC_LEN_STEP`): the step the upload is padded to on its way.
pub const LENGTH_STEP: usize = crate::keys::PAD_TO;
/// The schema revision whose column numbers [`TABLES`] holds.
pub const SCHEMA: u8 = b'K';

/// A column's type in the schema, and so its encoding (`NP-FW-HUB-001` §6.12).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Type {
    Boolean,
    SmallInt,
    Integer,
    BigInt,
    Real,
    Double,
    /// `VARCHAR(n)`: at most n bytes, each printable ASCII.
    VarChar(u8),
    Bytea,
    /// Month-granular: a year and a month.
    Date,
}
use Type::*;

/// One SHDR table: its name and its columns in wire order. A column's number is its index plus one.
pub struct Table {
    pub name: &'static str,
    pub columns: &'static [(&'static str, Type)],
}

/// Schema revision K, table by table in the schema's order (a table's number is its index plus one), each table's
/// columns in the schema's order without `id`, `warranty_token` and the month anchor (`last_seen_month`,
/// `ingest_month`).
pub const TABLES: [Table; 20] = [
    Table {
        name: "devices",
        columns: &[("device_model", VarChar(32)), ("hw_revision", VarChar(16)), ("manufacture_date", Date), ("factory_id", VarChar(16)), ("record_seq", Integer), ("factory_reset_count", SmallInt), ("device_transferred", Boolean)],
    },
    Table {
        name: "firmware_history",
        columns: &[("install_seq", Integer), ("fw_version", VarChar(32)), ("safety_mcu_version", VarChar(32)), ("install_method", VarChar(16)), ("signature_verified", Boolean)],
    },
    Table {
        name: "ota_events",
        columns: &[("attempt_seq", Integer), ("from_version", VarChar(32)), ("to_version", VarChar(32)), ("outcome", VarChar(16)), ("failure_reason", VarChar(64))],
    },
    Table {
        name: "module_inventory",
        columns: &[("socket_number", SmallInt), ("module_ref", Bytea), ("module_part_type", VarChar(24)), ("module_fw_version", VarChar(32))],
    },
    Table {
        name: "socket_life",
        columns: &[("socket_number", SmallInt), ("socket_present_in_shell", Boolean), ("contact_resistance_trend_per_cycle", Real), ("contact_degraded_flag", Boolean), ("mate_cycle_limit_flag", Boolean), ("rotation_eligible_flag", Boolean), ("socket_disabled_flag", Boolean), ("remaining_life_bucket", SmallInt)],
    },
    Table {
        name: "module_life",
        columns: &[("module_ref", Bytea), ("module_part_type", VarChar(24)), ("module_hw_revision", VarChar(16)), ("module_manufacture_date", Date), ("pd_ratio_trend_per_session", Real), ("peak_ntc_trend_per_session", Real), ("output_derate_flag", Boolean), ("mate_cycle_limit_flag", Boolean), ("retirement_flag", Boolean), ("remaining_life_bucket", SmallInt)],
    },
    Table {
        name: "emf_shielding_telemetry",
        columns: &[("passive_attenuation_db", Real), ("active_attenuation_db", Real), ("passive_attenuation_trend_db", Real), ("fabric_integrity_ok", Boolean)],
    },
    Table {
        name: "hub_thermal_telemetry",
        columns: &[("ntc_reference_drift_flag", Boolean)],
    },
    Table {
        name: "power_telemetry",
        columns: &[("pd_lowest_watts", SmallInt), ("pd_negotiation_failures", Integer), ("supercap_capacitance_f", Real), ("supercap_esr_ohm", Real), ("supercap_eol_flag", Boolean), ("fan_fault", Boolean)],
    },
    Table {
        name: "accessory_port_auth",
        columns: &[("accessory_slot", SmallInt), ("auth_failed", Boolean)],
    },
    Table {
        name: "calibration_history",
        columns: &[("sensor_id", VarChar(32)), ("coefficient_key", VarChar(32)), ("cal_type", VarChar(16)), ("coefficient_value", Double)],
    },
    Table {
        name: "eeg_impedance_trend",
        columns: &[("electrode_id", VarChar(8)), ("replacement_flag", Boolean)],
    },
    Table {
        name: "shdr_accel_records",
        columns: &[("drop_detected", Boolean), ("maintenance_alert", Boolean)],
    },
    Table {
        name: "shdr_accel_characterisation",
        columns: &[("char_programme_id", SmallInt), ("char_consent_granted", Boolean), ("char_consent_epoch", Integer), ("char_record_seq", Integer), ("impact_g_bin_1", BigInt), ("impact_g_bin_2", BigInt), ("impact_g_bin_3", BigInt), ("impact_g_bin_4", BigInt), ("impact_g_bin_5", BigInt), ("impact_g_bin_6", BigInt), ("impact_g_bin_7", BigInt), ("impact_g_bin_8", BigInt), ("impact_event_count", BigInt), ("gap_index", Integer)],
    },
    Table {
        name: "irlt_telemetry",
        columns: &[("regulatory_cleared", Boolean)],
    },
    Table {
        name: "fault_log",
        columns: &[("fault_seq", Integer), ("fault_type", VarChar(64)), ("fault_source", VarChar(16)), ("fault_cleared", Boolean)],
    },
    Table {
        name: "storage_health",
        columns: &[("pre_eol_info", SmallInt), ("wear_indicator_slc", SmallInt), ("eol_block_flag", Boolean)],
    },
    // Schema revision K: the characterisation window's exact counts (REQ-SHDR-25; OI-PRIV-82 Q4a A).
    Table {
        name: "char_device_counts",
        columns: &[("char_programme_id", SmallInt), ("char_consent_granted", Boolean), ("char_consent_epoch", Integer), ("usb_c_insertion_count", BigInt), ("supercap_cycle_count", BigInt), ("intranasal_sleeve_count", BigInt), ("electrode_hydrogel_count", BigInt), ("vns_clip_pad_count", BigInt), ("audio_cup_foam_count", BigInt), ("irlt_session_count", BigInt)],
    },
    Table {
        name: "char_socket_counts",
        columns: &[("char_programme_id", SmallInt), ("char_consent_granted", Boolean), ("char_consent_epoch", Integer), ("socket_number", SmallInt), ("socket_mate_cycles_observed", BigInt)],
    },
    Table {
        name: "char_module_counts",
        columns: &[("char_programme_id", SmallInt), ("char_consent_granted", Boolean), ("char_consent_epoch", Integer), ("module_ref", Bytea), ("module_session_count", BigInt), ("module_mate_cycles_observed", BigInt), ("module_sessions_present", BigInt), ("module_seconds_present", BigInt), ("module_sessions_used", BigInt), ("module_seconds_used", BigInt)],
    },
];

/// The parser the service runs.
pub struct ShdrRecord;

impl RecordParser for ShdrRecord {
    fn parse(&self, record: &[u8]) -> Result<Value, Refusal> {
        parse(record)
    }
}

struct Reader<'a> {
    bytes: &'a [u8],
    at: usize,
}

impl<'a> Reader<'a> {
    fn take(&mut self, n: usize) -> Result<&'a [u8], Refusal> {
        let end = self.at.checked_add(n).filter(|&e| e <= self.bytes.len()).ok_or(Refusal::Malformed)?;
        let out = &self.bytes[self.at..end];
        self.at = end;
        Ok(out)
    }

    fn u8(&mut self) -> Result<u8, Refusal> {
        Ok(self.take(1)?[0])
    }

    fn array<const N: usize>(&mut self) -> Result<[u8; N], Refusal> {
        Ok(self.take(N)?.try_into().expect("take returns N bytes"))
    }

    fn value(&mut self, ty: Type) -> Result<Value, Refusal> {
        Ok(match ty {
            Boolean => match self.u8()? {
                0 => Value::Bool(false),
                1 => Value::Bool(true),
                _ => return Err(Refusal::Malformed),
            },
            SmallInt => Value::from(i16::from_be_bytes(self.array()?)),
            Integer => Value::from(i32::from_be_bytes(self.array()?)),
            BigInt => Value::from(i64::from_be_bytes(self.array()?)),
            Real => finite(f64::from(f32::from_be_bytes(self.array()?)))?,
            Double => finite(f64::from_be_bytes(self.array()?))?,
            VarChar(max) => {
                let len = self.u8()?;
                if len > max {
                    return Err(Refusal::Malformed);
                }
                let text = self.take(usize::from(len))?;
                if !text.iter().all(|b| (0x20..=0x7e).contains(b)) {
                    return Err(Refusal::Malformed);
                }
                // Printable ASCII is UTF-8 as it stands.
                Value::String(text.iter().map(|&b| char::from(b)).collect())
            }
            Bytea => {
                let len = self.u8()?;
                let bytes = self.take(usize::from(len))?;
                Value::String(format!("\\x{}", bytes.iter().map(|b| format!("{b:02x}")).collect::<String>()))
            }
            Date => {
                let year = u16::from_be_bytes(self.array()?);
                let month = self.u8()?;
                if !(1..=9999).contains(&year) || !(1..=12).contains(&month) {
                    return Err(Refusal::Malformed);
                }
                Value::String(format!("{year:04}-{month:02}-01"))
            }
        })
    }
}

fn finite(v: f64) -> Result<Value, Refusal> {
    // serde_json has no NaN or infinity, and §6.12 allows neither.
    serde_json::Number::from_f64(v).map(Value::Number).ok_or(Refusal::Malformed)
}

/// Reads one record into rows (`NP-FW-HUB-001` §6.12).
pub fn parse(record: &[u8]) -> Result<Value, Refusal> {
    let mut r = Reader { bytes: record, at: 0 };
    if r.array::<4>()? != MAGIC {
        return Err(Refusal::Malformed);
    }
    // A format or revision this does not read says nothing about the rest of the layout: stop here, and keep it.
    let (format, schema) = (r.u8()?, r.u8()?);
    if format != FORMAT || schema != SCHEMA {
        return Err(Refusal::NotRead);
    }
    let sections = r.u8()?;
    if r.u8()? != 0 || sections == 0 || usize::from(sections) > TABLES.len() {
        return Err(Refusal::Malformed);
    }
    let mut out = Map::new();
    let mut last_table = 0u8;
    for _ in 0..sections {
        let number = r.u8()?;
        // Ascending, so each table at most once; the first is devices (1).
        if number <= last_table || usize::from(number) > TABLES.len() || (last_table == 0 && number != 1) {
            return Err(Refusal::Malformed);
        }
        last_table = number;
        let table = &TABLES[usize::from(number) - 1];
        let rows = u16::from_be_bytes(r.array()?);
        if rows == 0 || (number == 1 && rows != 1) {
            return Err(Refusal::Malformed);
        }
        let mut list = Vec::new();
        for _ in 0..rows {
            let fields = r.u8()?;
            if fields == 0 || usize::from(fields) > table.columns.len() {
                return Err(Refusal::Malformed);
            }
            let mut row = Map::new();
            let mut last_column = 0u8;
            for _ in 0..fields {
                let column = r.u8()?;
                if column <= last_column || usize::from(column) > table.columns.len() {
                    return Err(Refusal::Malformed);
                }
                last_column = column;
                let (name, ty) = table.columns[usize::from(column) - 1];
                row.insert(name.to_string(), r.value(ty)?);
            }
            list.push(Value::Object(row));
        }
        out.insert(table.name.to_string(), Value::Array(list));
    }
    if record.len() % LENGTH_STEP != 0 || record[r.at..].iter().any(|&b| b != 0) {
        return Err(Refusal::Malformed);
    }
    Ok(Value::Object(out))
}

#[cfg(test)]
mod tests {
    use super::*;
    use serde_json::json;

    const ROOT: &str = concat!(env!("CARGO_MANIFEST_DIR"), "/../../..");

    // ── A test encoder, written from §6.12 alone ─────────────────────────────────────────────────────────────────

    fn record(sections: &[Vec<u8>]) -> Vec<u8> {
        filled(content(sections))
    }

    /// The zeros after the last section.
    fn filled(mut content: Vec<u8>) -> Vec<u8> {
        content.resize(content.len().div_ceil(1024) * 1024, 0);
        content
    }

    fn content(sections: &[Vec<u8>]) -> Vec<u8> {
        let mut out = MAGIC.to_vec();
        out.extend([FORMAT, SCHEMA, sections.len() as u8, 0]);
        for s in sections {
            out.extend(s);
        }
        out
    }

    fn section(table: u8, rows: &[Vec<u8>]) -> Vec<u8> {
        let mut out = vec![table];
        out.extend((rows.len() as u16).to_be_bytes());
        for r in rows {
            out.extend(r);
        }
        out
    }

    fn row(fields: &[(u8, Vec<u8>)]) -> Vec<u8> {
        let mut out = vec![fields.len() as u8];
        for (column, value) in fields {
            out.push(*column);
            out.extend(value);
        }
        out
    }

    fn text(s: &[u8]) -> Vec<u8> {
        let mut out = vec![s.len() as u8];
        out.extend(s);
        out
    }

    fn date(year: u16, month: u8) -> Vec<u8> {
        let mut out = year.to_be_bytes().to_vec();
        out.push(month);
        out
    }

    fn devices_row() -> Vec<u8> {
        row(&[
            (1, text(b"NP-T1-HOME-STD")),
            (2, text(b"B")),
            (3, date(2026, 11)),
            (4, text(b"F01")),
            (5, 1234i32.to_be_bytes().to_vec()),
        ])
    }

    fn devices() -> Vec<u8> {
        section(1, &[devices_row()])
    }

    fn malformed(bytes: &[u8], why: &str) {
        assert_eq!(parse(bytes), Err(Refusal::Malformed), "{why}");
    }

    // ── The schema, read from its file ───────────────────────────────────────────────────────────────────────────

    /// Every table of `ci/shdr/shdr_fleet_schema.sql` with its columns as [`TABLES`] should hold them.
    fn schema_tables() -> Vec<(String, Vec<(String, Type)>)> {
        let sql: String = std::fs::read_to_string(format!("{ROOT}/ci/shdr/shdr_fleet_schema.sql"))
            .unwrap()
            .lines()
            .map(|l| l.split("--").next().unwrap())
            .collect::<Vec<_>>()
            .join("\n");
        let mut out = vec![];
        for block in sql.split("CREATE TABLE ").skip(1) {
            let (name, rest) = block.split_once(" (").unwrap();
            // Written by the prediction model, never by an upload: the schema's last table, which no record numbers
            // (REQ-SHDR-26; ci/test_shdr_schema.py PRED-01 keeps it last).
            if name.trim() == "predictions" {
                continue;
            }
            let body = rest.split("\n);").next().unwrap();
            let (mut depth, mut cur, mut parts) = (0i32, String::new(), vec![]);
            for ch in body.chars() {
                match ch {
                    '(' => depth += 1,
                    ')' => depth -= 1,
                    _ => {}
                }
                if ch == ',' && depth == 0 {
                    parts.push(std::mem::take(&mut cur));
                } else {
                    cur.push(ch);
                }
            }
            parts.push(cur);
            let mut columns = vec![];
            for part in parts {
                let p = part.split_whitespace().collect::<Vec<_>>().join(" ");
                let Some((column, ty)) = p.split_once(' ') else { continue };
                if ["CONSTRAINT", "UNIQUE", "PRIMARY", "CHECK"].contains(&column) {
                    continue;
                }
                if ["id", "warranty_token", "last_seen_month", "ingest_month"].contains(&column) {
                    continue;
                }
                let ty = if let Some(n) = ty.strip_prefix("VARCHAR(") {
                    VarChar(n.split(')').next().unwrap().parse().unwrap())
                } else if ty.starts_with("DOUBLE PRECISION") {
                    Double
                } else {
                    match ty.split(' ').next().unwrap() {
                        "BOOLEAN" => Boolean,
                        "SMALLINT" => SmallInt,
                        "INTEGER" => Integer,
                        "BIGINT" => BigInt,
                        "REAL" => Real,
                        "BYTEA" => Bytea,
                        "DATE" => Date,
                        other => panic!("{name}.{column}: a type §6.12 has no encoding for: {other}"),
                    }
                };
                columns.push((column.to_string(), ty));
            }
            out.push((name.trim().to_string(), columns));
        }
        out
    }

    // @verifies REQ-SHDR-21#a
    #[test]
    fn the_column_numbers_are_the_schemas_columns_in_its_order_and_types() {
        let schema = schema_tables();
        assert_eq!(schema.len(), 20, "the schema's tables, as the batch writer lists them");
        assert_eq!(schema.len(), TABLES.len());
        for ((name, columns), table) in schema.iter().zip(TABLES.iter()) {
            assert_eq!(name, table.name, "the tables are numbered in the schema's order");
            let ours: Vec<(String, Type)> = table.columns.iter().map(|(c, t)| (c.to_string(), *t)).collect();
            assert_eq!(&ours, columns, "{name}: the columns in the schema's order, with its types");
            assert!(columns.len() <= 255, "{name}: a column number is one byte");
        }
        // Nothing can carry a token, a row id or a month: none of them has a number.
        for t in &TABLES {
            for (c, _) in t.columns {
                assert!(!["id", "warranty_token", "last_seen_month", "ingest_month"].contains(c), "{}.{c}", t.name);
            }
        }
    }

    // @verifies REQ-SHDR-21#a
    #[test]
    fn a_record_becomes_rows_by_the_schemas_names_in_its_types() {
        // Schema revision J: module_inventory (4), power_telemetry (9), calibration_history (11),
        // shdr_accel_characterisation (14).
        let ref16: Vec<u8> = (1..=16).collect();
        let inventory = row(&[(1, 7i16.to_be_bytes().to_vec()), (2, text(&ref16)), (3, text(b"T1-A-PBM-BASE"))]);
        let power = row(&[
            (1, 65i16.to_be_bytes().to_vec()),
            (2, 4i32.to_be_bytes().to_vec()),
            (3, 22.5f32.to_be_bytes().to_vec()),
            (6, vec![0]),
        ]);
        let calibration = row(&[
            (1, text(b"EEG_CH1")),
            (2, text(b"GAIN_CH1")),
            (3, text(b"FACTORY")),
            (4, (-1.25f64).to_be_bytes().to_vec()),
        ]);
        let accel = row(&[(1, 1i16.to_be_bytes().to_vec()), (2, vec![1]), (5, (1i64 << 40).to_be_bytes().to_vec()), (14, 2i32.to_be_bytes().to_vec())]);
        let bytes = record(&[devices(), section(4, &[inventory]), section(9, &[power]), section(11, &[calibration]), section(14, &[accel])]);
        assert_eq!(
            parse(&bytes).unwrap(),
            json!({
                "devices": [{ "device_model": "NP-T1-HOME-STD", "hw_revision": "B", "manufacture_date": "2026-11-01", "factory_id": "F01",
                              "record_seq": 1234 }],
                "module_inventory": [{ "socket_number": 7, "module_ref": "\\x0102030405060708090a0b0c0d0e0f10", "module_part_type": "T1-A-PBM-BASE" }],
                "power_telemetry": [{ "pd_lowest_watts": 65, "pd_negotiation_failures": 4, "supercap_capacitance_f": 22.5, "fan_fault": false }],
                "calibration_history": [{ "sensor_id": "EEG_CH1", "coefficient_key": "GAIN_CH1", "cal_type": "FACTORY", "coefficient_value": -1.25 }],
                "shdr_accel_characterisation": [{ "char_programme_id": 1, "char_consent_granted": true, "impact_g_bin_1": 1099511627776i64, "gap_index": 2 }],
            })
        );
        // Signed integers stay signed, and a left-out column is left out (the table's default, or NULL).
        let negative = record(&[section(1, &[row(&[(5, (-1i32).to_be_bytes().to_vec())])])]);
        assert_eq!(parse(&negative).unwrap(), json!({ "devices": [{ "record_seq": -1 }] }));
        // Several rows of one table, in the order sent.
        let two = record(&[devices(), section(16, &[
            row(&[(1, 9i32.to_be_bytes().to_vec()), (2, text(b"WATCHDOG_TIMEOUT")), (3, text(b"MAIN_PROC"))]),
            row(&[(1, 10i32.to_be_bytes().to_vec()), (2, text(b"")), (3, text(b"APP")), (4, vec![1])]),
        ])]);
        assert_eq!(parse(&two).unwrap()["fault_log"], json!([
            { "fault_seq": 9, "fault_type": "WATCHDOG_TIMEOUT", "fault_source": "MAIN_PROC" },
            { "fault_seq": 10, "fault_type": "", "fault_source": "APP", "fault_cleared": true },
        ]));
    }

    // @verifies REQ-SHDR-21#b
    #[test]
    fn a_record_that_breaks_the_layout_is_malformed() {
        let good = record(&[devices()]);
        assert!(parse(&good).is_ok(), "the control");

        malformed(b"", "nothing");
        malformed(b"NPS", "shorter than the magic");
        malformed(&[b"NPSX".as_slice(), &good[4..]].concat(), "another magic");
        malformed(&good[..7], "a header cut short");
        let mut b = good.clone();
        b[7] = 1;
        malformed(&b, "the reserved byte is not 0");
        let mut b = good.clone();
        b[6] = 0;
        malformed(&b[..8], "no section");
        let mut b = good.clone();
        b[6] = 21;
        malformed(&b, "more sections than tables");
        let mut b = good.clone();
        b[6] = 2;
        malformed(&b, "a section the record does not hold");
        let bare = content(&[devices()]);
        malformed(&bare, "a record with no fill");
        malformed(&[good.as_slice(), &[0]].concat(), "a length that is not a multiple of 1 KiB");
        malformed(&good[..good.len() - 1], "a fill cut short");
        malformed(&bare[..bare.len() - 1], "a value cut short");
        for at in [bare.len(), good.len() - 1] {
            let mut b = good.clone();
            b[at] = 1;
            malformed(&b, "a byte other than 0 in the fill");
        }
        assert_eq!(parse(&[good.as_slice(), &[0u8; 1024]].concat()), parse(&good), "the control: a longer fill, as a later firmware's");

        malformed(&record(&[section(17, &[row(&[(1, 1i16.to_be_bytes().to_vec())])])]), "no devices section");
        malformed(&record(&[section(1, &[devices_row(), devices_row()])]), "two devices rows");
        malformed(&record(&[section(1, &[])]), "a section with no rows");
        let power = section(9, &[row(&[(3, 1.0f32.to_be_bytes().to_vec())])]);
        let faults = section(16, &[row(&[(1, 0i32.to_be_bytes().to_vec()), (2, text(b"X")), (3, text(b"APP"))])]);
        assert!(parse(&record(&[devices(), power.clone(), faults.clone()])).is_ok(), "the control");
        malformed(&record(&[devices(), faults.clone(), power.clone()]), "tables out of order");
        malformed(&record(&[devices(), power.clone(), power.clone()]), "a table twice");
        malformed(&record(&[devices(), section(21, &[row(&[(1, vec![0])])])]), "a table with no number");
        malformed(&record(&[devices(), devices()]), "devices twice");

        malformed(&record(&[section(1, &[vec![0]])]), "a row with no fields");
        malformed(&record(&[section(1, &[row(&[(0, vec![0])])])]), "column 0");
        malformed(&record(&[section(1, &[row(&[(8, vec![0])])])]), "a column the table does not have");
        let mut many = vec![8u8];
        for c in 1..=8u8 {
            many.extend([c, 0]);
        }
        malformed(&record(&[section(1, &[many])]), "more fields than the table has columns");
        malformed(&record(&[section(1, &[row(&[(6, 1i16.to_be_bytes().to_vec()), (5, 1i32.to_be_bytes().to_vec())])])]), "columns out of order");
        malformed(&record(&[section(1, &[row(&[(5, 1i32.to_be_bytes().to_vec()), (5, 2i32.to_be_bytes().to_vec())])])]), "a column twice");

        let value = |table: u8, column: u8, v: Vec<u8>| record(&[devices(), section(table, &[row(&[(column, v)])])]);
        let dev = |column: u8, v: Vec<u8>| record(&[section(1, &[row(&[(column, v)])])]);
        assert!(parse(&dev(7, vec![1])).is_ok(), "the control");
        malformed(&dev(7, vec![2]), "a boolean that is not 0 or 1");
        malformed(&dev(1, text(&[b'A'; 33])), "a string longer than its column (32)");
        assert!(parse(&dev(1, text(&[b'A'; 32]))).is_ok(), "the control: exactly 32");
        for bad in [0x1fu8, 0x7f, 0x80, 0xff] {
            malformed(&dev(1, text(&[b'A', bad])), &format!("a string byte 0x{bad:02x}"));
        }
        malformed(&dev(1, vec![5, b'A']), "a string shorter than its length");
        malformed(&dev(3, date(2026, 0)), "month 0");
        malformed(&dev(3, date(2026, 13)), "month 13");
        malformed(&dev(3, date(0, 1)), "year 0");
        malformed(&dev(3, date(10000, 1)), "year 10000");
        assert!(parse(&dev(3, date(9999, 12))).is_ok(), "the control: the last month");
        malformed(&value(9, 3, f32::NAN.to_be_bytes().to_vec()), "a REAL that is NaN");
        malformed(&value(9, 3, f32::INFINITY.to_be_bytes().to_vec()), "a REAL that is infinite");
        malformed(&value(11, 4, f64::NEG_INFINITY.to_be_bytes().to_vec()), "a DOUBLE that is infinite");
        malformed(&content(&[devices(), section(4, &[row(&[(2, vec![8, 1, 2])])])]), "a bytea shorter than its length");
        malformed(&value(1, 2, vec![255u8]), "devices again, with a length past the end of the record");
    }

    // @verifies REQ-SHDR-26#b
    #[test]
    fn no_record_can_name_the_predictions_table() {
        // predictions is the schema's last table and has no number (TABLES ends at char_module_counts, 20), so a
        // section naming 21 is a table with no number: malformed, never written.
        assert_eq!(TABLES.len(), 20);
        assert!(TABLES.iter().all(|t| t.name != "predictions"));
        let mut b = content(&[devices()]);
        b[6] = 2;
        b.extend([21u8, 0, 1, 1, 1, 0]);
        assert_eq!(parse(&filled(b)), Err(Refusal::Malformed));
    }

    // @verifies REQ-SHDR-22#a,b
    #[test]
    fn a_format_or_revision_it_does_not_read_is_kept_not_refused() {
        let good = record(&[devices()]);
        for (at, byte, why) in [(4, 1u8, "format 1"), (4, 3, "format 3"), (4, 0, "format 0"), (5, b'L', "schema revision L"), (5, b'J', "schema revision J")] {
            let mut b = good.clone();
            b[at] = byte;
            assert_eq!(parse(&b), Err(Refusal::NotRead), "{why}");
            // Whatever follows: a later layout is not this one.
            assert_eq!(parse(&b[..6]), Err(Refusal::NotRead), "{why}, nothing after the header's first six bytes");
        }
        assert_eq!(parse(b"NPSR"), Err(Refusal::Malformed), "a record that ends before saying its format");
    }

    // @verifies REQ-SHDR-14#e
    #[test]
    fn every_record_the_hub_writes_stages_to_one_length() {
        // An upload is staged as the record itself (OI-PRIV-123 (6), staging A), and the hub writes every record at one
        // length (REQ-FWHUB-152; the user, 2026-12-31), so a staged row's length says nothing of the helmet: not how many
        // modules it has, nor whether it has a fault (UC-097). The golden records run from a bare helmet to every table.
        let token = "f".repeat(64);
        let golden: Value = serde_json::from_str(&std::fs::read_to_string(format!("{ROOT}/common/testdata/shdr-record-golden.json")).unwrap()).unwrap();
        let lengths: std::collections::BTreeSet<usize> = golden["records"]
            .as_array()
            .unwrap()
            .iter()
            .map(|r| crate::staged_form(&token, &crate::keys::unhex(r["hex"].as_str().unwrap()).unwrap()).len())
            .collect();
        assert_eq!(lengths.len(), 1, "staged lengths {lengths:?}");
        // The rows would not have been one length: a row per accessory slot alone is three buckets as JSON.
        let mut rows = json!({ "accessory_port_auth": (0..19).map(|s| json!({ "accessory_slot": s, "auth_failed": false })).collect::<Vec<_>>() });
        assert!(crate::staged_text(&mut rows, &token).unwrap().len() > crate::keys::PAD_TO, "the reason for staging A is gone");
    }

    // @verifies REQ-SHDR-21#c
    #[test]
    fn the_records_the_hub_wrote_read_back_into_the_values_they_were_written_from() {
        let golden: Value = serde_json::from_str(&std::fs::read_to_string(format!("{ROOT}/common/testdata/shdr-record-golden.json")).unwrap()).unwrap();
        assert_eq!(golden["format"], json!(FORMAT));
        assert_eq!(golden["schema"], json!("K"));
        let records = golden["records"].as_array().unwrap();
        assert!(records.len() >= 6, "the hub's test writes six records, the last with every table it keeps");
        for r in records {
            let hex = r["hex"].as_str().unwrap();
            let bytes: Vec<u8> = (0..hex.len()).step_by(2).map(|i| u8::from_str_radix(&hex[i..i + 2], 16).unwrap()).collect();
            assert_eq!(parse(&bytes).unwrap(), r["rows"], "{}", r["name"]);
        }
    }
}
