//! The SHDR fleet record's parser (`NP-FW-HUB-001` §6.12; `REQ-SHDR-21`, `REQ-SHDR-22`; `OI-FLEET-02`).
//!
//! The hub writes the record (`firmware/hub_control/src/np_shdr_record.c`), the phone uploads it unread, and this turns
//! it into rows of the SHDR fleet schema for [`crate::Ingest::stage`]: `{"devices": [{…}], "<table>": [{…}, …]}`, by
//! the schema's column names, bytea as `\x…` hex and a date as its month's first day. The record names tables and
//! columns by number. [`TABLES`] is schema revision G's list, and a test reads `ci/shdr/shdr_fleet_schema.sql` so the
//! two cannot drift apart.
//!
//! **Two refusals.** A record of a format or schema revision this does not read is [`Refusal::NotRead`] (`503`): an
//! ingest that reads it may come, so the phone keeps it. A record of format 1 and revision G that breaks §6.12 is
//! [`Refusal::Malformed`] (`400`): it is the hub's fault and would be refused every time. The tables' own constraints
//! (a required column left out, a value its `CHECK` refuses) are checked after this, when the rows are loaded
//! (`REQ-SHDR-14` (g)), and also answer `400`.
//!
//! **What a record cannot carry:** `id`, `warranty_token` and the month anchors have no number in [`TABLES`], so no
//! record names them. The service writes the header's token into every row, and the batch writes the month.

use crate::{RecordParser, Refusal};
use serde_json::{Map, Value};

/// `NPSR`.
pub const MAGIC: [u8; 4] = *b"NPSR";
/// The layout this reads.
pub const FORMAT: u8 = 1;
/// The schema revision whose column numbers [`TABLES`] holds.
pub const SCHEMA: u8 = b'G';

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

/// Schema revision G, table by table in the schema's order (a table's number is its index plus one), each table's
/// columns in the schema's order without `id`, `warranty_token` and the month anchor (`last_seen_month`,
/// `ingest_month`).
pub const TABLES: [Table; 23] = [
    Table {
        name: "devices",
        columns: &[("device_model", VarChar(32)), ("hw_revision", VarChar(16)), ("manufacture_date", Date), ("factory_id", VarChar(16)), ("session_count", Integer), ("usb_c_insertion_count", Integer), ("supercap_cycle_count", Integer), ("factory_reset_count", SmallInt), ("device_transferred", Boolean)],
    },
    Table {
        name: "firmware_history",
        columns: &[("fw_version", VarChar(32)), ("safety_mcu_version", VarChar(32)), ("install_method", VarChar(16)), ("signature_verified", Boolean), ("session_at_install", Integer)],
    },
    Table {
        name: "ota_events",
        columns: &[("from_version", VarChar(32)), ("to_version", VarChar(32)), ("outcome", VarChar(16)), ("failure_reason", VarChar(64)), ("session_at_attempt", Integer)],
    },
    Table {
        name: "module_inventory",
        columns: &[("socket_number", SmallInt), ("module_uid", Bytea), ("module_part_type", VarChar(24)), ("module_fw_version", VarChar(32)), ("placement_index", Integer)],
    },
    Table {
        name: "socket_life",
        columns: &[("socket_number", SmallInt), ("socket_present_in_shell", Boolean), ("socket_mate_cycles_observed", Integer), ("distinct_module_count", SmallInt), ("contact_resistance_trend_per_cycle", Real), ("contact_degraded_flag", Boolean), ("mate_cycle_limit_flag", Boolean), ("rotation_eligible_flag", Boolean), ("socket_disabled_flag", Boolean), ("remaining_life_bucket", SmallInt)],
    },
    Table {
        name: "socket_part_type_wear",
        columns: &[("socket_number", SmallInt), ("module_part_type", VarChar(24)), ("mate_cycles", Integer), ("distinct_module_count", SmallInt), ("contact_resistance_delta_per_cycle", Real), ("occupancy_session_count", Integer)],
    },
    Table {
        name: "module_placement_events",
        columns: &[("socket_number", SmallInt), ("module_uid", Bytea), ("module_part_type", VarChar(24)), ("event_kind", VarChar(16)), ("cluster_fault_suspected", Boolean), ("detection", VarChar(12)), ("relocated_within_device", Boolean), ("power_cycle_index", Integer), ("placement_index", Integer), ("module_mate_cycles_observed", Integer), ("socket_mate_cycles_observed", Integer), ("contact_resistance_flag", Boolean), ("inventory_ok", Boolean)],
    },
    Table {
        name: "module_life",
        columns: &[("module_uid", Bytea), ("module_part_type", VarChar(24)), ("module_hw_revision", VarChar(16)), ("module_manufacture_date", Date), ("module_session_count", Integer), ("module_mate_cycles_observed", Integer), ("distinct_socket_count", SmallInt), ("pd_ratio_trend_per_session", Real), ("peak_ntc_trend_per_session", Real), ("output_derate_flag", Boolean), ("mate_cycle_limit_flag", Boolean), ("retirement_flag", Boolean), ("remaining_life_bucket", SmallInt)],
    },
    Table {
        name: "pbm_module_telemetry",
        columns: &[("socket_number", SmallInt), ("module_uid", Bytea), ("module_part_type", VarChar(24)), ("wavelength_nm", SmallInt), ("session_index", Integer), ("module_session_index", Integer), ("placement_index", Integer), ("pd1_pd2_ratio_final", Real), ("fouling_flag", Boolean), ("aging_flag", Boolean), ("cal_source", VarChar(16)), ("driver_fault_count", SmallInt), ("peak_ntc_celsius", Real)],
    },
    Table {
        name: "emf_shielding_telemetry",
        columns: &[("session_index", Integer), ("passive_attenuation_db", Real), ("active_attenuation_db", Real), ("fabric_integrity_ok", Boolean)],
    },
    Table {
        name: "module_thermal_telemetry",
        columns: &[("socket_number", SmallInt), ("module_uid", Bytea), ("session_index", Integer), ("module_session_index", Integer), ("placement_index", Integer), ("peak_ntc_celsius", Real), ("thermal_throttle_flag", Boolean), ("ntc_drift_flag", Boolean)],
    },
    Table {
        name: "hub_thermal_telemetry",
        columns: &[("session_index", Integer), ("hub_ntc_celsius", Real), ("ntc_reference_drift_flag", Boolean)],
    },
    Table {
        name: "module_rotation_advice",
        columns: &[("advice_index", Integer), ("module_uid", Bytea), ("from_socket_number", SmallInt), ("to_socket_number", SmallInt), ("reason_code", VarChar(24)), ("predicted_life_gain_sessions", Integer), ("advice_model_phase", SmallInt), ("advice_model_version", VarChar(24)), ("reminder_class", VarChar(24)), ("snooze_count", SmallInt), ("outcome", VarChar(16)), ("applied_placement_index", Integer)],
    },
    Table {
        name: "power_telemetry",
        columns: &[("session_index", Integer), ("pd_negotiated_watts", SmallInt), ("pd_negotiation_ok", Boolean), ("supercap_capacitance_f", Real), ("supercap_esr_ohm", Real), ("supercap_eol_flag", Boolean), ("fan_rpm", SmallInt), ("fan_fault", Boolean)],
    },
    Table {
        name: "consumable_counts",
        columns: &[("electrode_tip_sessions", Integer), ("vns_pad_sessions", Integer), ("intranasal_sleeve_uses", Integer), ("audio_cup_sessions", Integer), ("audio_cup_mesh_sessions", Integer)],
    },
    Table {
        name: "accessory_auth_log",
        columns: &[("accessory_type", VarChar(32)), ("auth_result", VarChar(8)), ("session_index", Integer)],
    },
    Table {
        name: "calibration_history",
        columns: &[("sensor_id", VarChar(32)), ("cal_type", VarChar(16)), ("coefficient_key", VarChar(32)), ("coefficient_value", Double), ("session_at_cal", Integer)],
    },
    Table {
        name: "eeg_impedance_trend",
        columns: &[("electrode_id", VarChar(8)), ("trend_slope_ohm_per_session", Real), ("replacement_flag", Boolean), ("session_index", Integer)],
    },
    Table {
        name: "shdr_accel_records",
        columns: &[("drop_detected", Boolean), ("maintenance_alert", Boolean), ("gap_index", Integer)],
    },
    Table {
        name: "shdr_accel_characterisation",
        columns: &[("char_programme_id", SmallInt), ("char_consent_granted", Boolean), ("char_consent_epoch", Integer), ("char_record_seq", Integer), ("impact_g_bin_1", BigInt), ("impact_g_bin_2", BigInt), ("impact_g_bin_3", BigInt), ("impact_g_bin_4", BigInt), ("impact_g_bin_5", BigInt), ("impact_g_bin_6", BigInt), ("impact_g_bin_7", BigInt), ("impact_g_bin_8", BigInt), ("impact_event_count", BigInt), ("gap_index", Integer)],
    },
    Table {
        name: "irlt_telemetry",
        columns: &[("irlt_enabled", Boolean), ("irlt_session_count", Integer), ("regulatory_cleared", Boolean)],
    },
    Table {
        name: "fault_log",
        columns: &[("fault_type", VarChar(64)), ("fault_source", VarChar(16)), ("fault_cleared", Boolean), ("session_index", Integer)],
    },
    Table {
        name: "storage_health",
        columns: &[("pre_eol_info", SmallInt), ("wear_indicator_slc", SmallInt), ("littlefs_block_utilisation", Real), ("eol_block_flag", Boolean), ("session_index", Integer)],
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
    if r.at != record.len() {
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
            (6, 56i32.to_be_bytes().to_vec()),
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
        assert_eq!(schema.len(), 23, "the schema's tables, as the batch writer lists them");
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
        let inventory = row(&[(1, 7i16.to_be_bytes().to_vec()), (2, text(&[1, 2, 3, 4, 5, 6, 7, 8])), (5, 3i32.to_be_bytes().to_vec())]);
        let power = row(&[
            (1, 4i32.to_be_bytes().to_vec()),
            (2, 65i16.to_be_bytes().to_vec()),
            (3, vec![0]),
            (4, 22.5f32.to_be_bytes().to_vec()),
        ]);
        let calibration = row(&[
            (1, text(b"EEG_CH1")),
            (2, text(b"FACTORY")),
            (3, text(b"GAIN_CH1")),
            (4, (-1.25f64).to_be_bytes().to_vec()),
            (5, 0i32.to_be_bytes().to_vec()),
        ]);
        let accel = row(&[(1, 1i16.to_be_bytes().to_vec()), (2, vec![1]), (5, (1i64 << 40).to_be_bytes().to_vec()), (14, 2i32.to_be_bytes().to_vec())]);
        let bytes = record(&[devices(), section(4, &[inventory]), section(14, &[power]), section(17, &[calibration]), section(20, &[accel])]);
        assert_eq!(
            parse(&bytes).unwrap(),
            json!({
                "devices": [{ "device_model": "NP-T1-HOME-STD", "hw_revision": "B", "manufacture_date": "2026-11-01", "factory_id": "F01",
                              "session_count": 1234, "usb_c_insertion_count": 56 }],
                "module_inventory": [{ "socket_number": 7, "module_uid": "\\x0102030405060708", "placement_index": 3 }],
                "power_telemetry": [{ "session_index": 4, "pd_negotiated_watts": 65, "pd_negotiation_ok": false, "supercap_capacitance_f": 22.5 }],
                "calibration_history": [{ "sensor_id": "EEG_CH1", "cal_type": "FACTORY", "coefficient_key": "GAIN_CH1", "coefficient_value": -1.25, "session_at_cal": 0 }],
                "shdr_accel_characterisation": [{ "char_programme_id": 1, "char_consent_granted": true, "impact_g_bin_1": 1099511627776i64, "gap_index": 2 }],
            })
        );
        // Signed integers stay signed, and a left-out column is left out (the table's default, or NULL).
        let negative = record(&[section(1, &[row(&[(5, (-1i32).to_be_bytes().to_vec())])])]);
        assert_eq!(parse(&negative).unwrap(), json!({ "devices": [{ "session_count": -1 }] }));
        // Several rows of one table, in the order sent.
        let two = record(&[devices(), section(22, &[
            row(&[(1, text(b"WATCHDOG_TIMEOUT")), (2, text(b"MAIN_PROC")), (4, 9i32.to_be_bytes().to_vec())]),
            row(&[(1, text(b"")), (2, text(b"APP")), (3, vec![1]), (4, 10i32.to_be_bytes().to_vec())]),
        ])]);
        assert_eq!(parse(&two).unwrap()["fault_log"], json!([
            { "fault_type": "WATCHDOG_TIMEOUT", "fault_source": "MAIN_PROC", "session_index": 9 },
            { "fault_type": "", "fault_source": "APP", "fault_cleared": true, "session_index": 10 },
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
        b[6] = 24;
        malformed(&b, "more sections than tables");
        let mut b = good.clone();
        b[6] = 2;
        malformed(&b, "a section the record does not hold");
        malformed(&[good.as_slice(), &[0]].concat(), "a byte after the last section");
        malformed(&good[..good.len() - 1], "a value cut short");

        malformed(&record(&[section(15, &[row(&[(1, 1i32.to_be_bytes().to_vec())])])]), "no devices section");
        malformed(&record(&[section(1, &[devices_row(), devices_row()])]), "two devices rows");
        malformed(&record(&[section(1, &[])]), "a section with no rows");
        let consumables = section(15, &[row(&[(1, 1i32.to_be_bytes().to_vec())])]);
        let faults = section(22, &[row(&[(1, text(b"X")), (2, text(b"APP")), (4, 0i32.to_be_bytes().to_vec())])]);
        assert!(parse(&record(&[devices(), consumables.clone(), faults.clone()])).is_ok(), "the control");
        malformed(&record(&[devices(), faults.clone(), consumables.clone()]), "tables out of order");
        malformed(&record(&[devices(), consumables.clone(), consumables.clone()]), "a table twice");
        malformed(&record(&[devices(), section(24, &[row(&[(1, vec![0])])])]), "a table with no number");
        malformed(&record(&[devices(), devices()]), "devices twice");

        malformed(&record(&[section(1, &[vec![0]])]), "a row with no fields");
        malformed(&record(&[section(1, &[row(&[(0, vec![0])])])]), "column 0");
        malformed(&record(&[section(1, &[row(&[(10, vec![0])])])]), "a column the table does not have");
        let mut many = vec![10u8];
        for c in 1..=10u8 {
            many.extend([c, 0]);
        }
        malformed(&record(&[section(1, &[many])]), "more fields than the table has columns");
        malformed(&record(&[section(1, &[row(&[(6, 1i32.to_be_bytes().to_vec()), (5, 1i32.to_be_bytes().to_vec())])])]), "columns out of order");
        malformed(&record(&[section(1, &[row(&[(5, 1i32.to_be_bytes().to_vec()), (5, 2i32.to_be_bytes().to_vec())])])]), "a column twice");

        let value = |table: u8, column: u8, v: Vec<u8>| record(&[devices(), section(table, &[row(&[(column, v)])])]);
        let dev = |column: u8, v: Vec<u8>| record(&[section(1, &[row(&[(column, v)])])]);
        assert!(parse(&dev(9, vec![1])).is_ok(), "the control");
        malformed(&dev(9, vec![2]), "a boolean that is not 0 or 1");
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
        malformed(&value(14, 4, f32::NAN.to_be_bytes().to_vec()), "a REAL that is NaN");
        malformed(&value(14, 4, f32::INFINITY.to_be_bytes().to_vec()), "a REAL that is infinite");
        malformed(&value(17, 4, f64::NEG_INFINITY.to_be_bytes().to_vec()), "a DOUBLE that is infinite");
        malformed(&value(4, 2, vec![8, 1, 2]), "a bytea shorter than its length");
    }

    // @verifies REQ-SHDR-22#a,b
    #[test]
    fn a_format_or_revision_it_does_not_read_is_kept_not_refused() {
        let good = record(&[devices()]);
        for (at, byte, why) in [(4, 2u8, "format 2"), (4, 0, "format 0"), (5, b'H', "schema revision H"), (5, b'F', "schema revision F")] {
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
    fn the_longest_record_the_hub_writes_stages_to_one_bucket_whatever_its_text() {
        // The longest of the hub's records (its identity columns at their full lengths, every count at its maximum), staged
        // as the service stages it, with each identity string made of the character JSON lengthens most ('"', written as two;
        // the hub writes printable ASCII only, so no character becomes six), is one padding bucket: every upload the hub can
        // write today is one staged length (UC-097).
        let golden: Value = serde_json::from_str(&std::fs::read_to_string(format!("{ROOT}/common/testdata/shdr-record-golden.json")).unwrap()).unwrap();
        let longest = golden["records"].as_array().unwrap().iter().max_by_key(|r| r["hex"].as_str().unwrap().len()).unwrap();
        let mut rows = parse(&crate::keys::unhex(longest["hex"].as_str().unwrap()).unwrap()).unwrap();
        for c in ["device_model", "hw_revision", "factory_id"] {
            let n = rows["devices"][0][c].as_str().unwrap().len();
            rows["devices"][0][c] = json!("\"".repeat(n));
        }
        let text = crate::staged_text(&mut rows, &"f".repeat(64)).unwrap();
        assert!(text.len() <= crate::keys::PAD_TO, "{} bytes staged", text.len());
    }

    // @verifies REQ-SHDR-21#c
    #[test]
    fn the_records_the_hub_wrote_read_back_into_the_values_they_were_written_from() {
        let golden: Value = serde_json::from_str(&std::fs::read_to_string(format!("{ROOT}/common/testdata/shdr-record-golden.json")).unwrap()).unwrap();
        assert_eq!(golden["format"], json!(FORMAT));
        assert_eq!(golden["schema"], json!("G"));
        let records = golden["records"].as_array().unwrap();
        assert!(records.len() >= 4, "the hub's test writes four records");
        for r in records {
            let hex = r["hex"].as_str().unwrap();
            let bytes: Vec<u8> = (0..hex.len()).step_by(2).map(|i| u8::from_str_radix(&hex[i..i + 2], 16).unwrap()).collect();
            assert_eq!(parse(&bytes).unwrap(), r["rows"], "{}", r["name"]);
        }
    }
}
