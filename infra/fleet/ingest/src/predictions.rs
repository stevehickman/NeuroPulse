//! A helmet's predicted faults, read for the answer to its upload (`REQ-SHDR-27` (a) to (c); `REQ-SHDR-26` (c);
//! `NP-INFRA-001` §3.3g; `OI-PRIV-126`).
//!
//! **Its own role and its own connection.** `np_prediction_return` can read `predictions` and nothing else, and the
//! upload role `np_ingest` holds nothing on that table, so an upload can neither read another helmet's predictions nor
//! write one of its own (`REQ-SHDR-26` (b)). It is a login role of its own, not one the ingest switches to, because the
//! database audits every read of an SHDR table through the role `pgaudit.role` names (`deploy/audit.sql`): a read under
//! any session where that is set would write one dated line per upload, the docking log that §3.4 exists to prevent.
//! The setting is emptied for this role at login. What is read here is one helmet's rows, under a token the live-token
//! gate just admitted, and nothing of it is written anywhere.
//!
//! [`violations`] checks all of that on every connection, and the service refuses to start when any of it is not so.

use crate::pg::{Pg, PgConfig};
use crate::settings;
use neurone_npps_core::predictions::{encode, Part, Prediction, MODULE_REF_LEN};
use std::sync::Mutex;

pub struct PredictionReader {
    pg: PgConfig,
    /// The role uploads are written under, which must hold nothing on `predictions`.
    ingest_user: String,
    conn: Mutex<Option<Pg>>,
}

fn part(kind: &str, socket: Option<&str>, slot: Option<&str>, module: Option<&str>) -> Option<Part> {
    Some(match (kind, socket, slot, module) {
        ("HELMET", None, None, None) => Part::Helmet,
        ("SOCKET", Some(n), None, None) => Part::Socket(n.parse().ok()?),
        ("PORT", None, Some(n), None) => Part::Port(n.parse().ok()?),
        ("MODULE", None, None, Some(h)) => Part::Module(<[u8; MODULE_REF_LEN]>::try_from(crate::keys::unhex(h)?).ok()?),
        _ => return None,
    })
}

impl PredictionReader {
    /// Connects, and refuses a server where this role reaches anything but `predictions` or the ingest reaches it.
    pub fn start(pg: PgConfig, ingest_user: &str) -> Result<PredictionReader, String> {
        let reader = PredictionReader { pg, ingest_user: ingest_user.into(), conn: Mutex::new(None) };
        let c = reader.connect()?;
        *reader.conn.lock().unwrap() = Some(c);
        Ok(reader)
    }

    fn connect(&self) -> Result<Pg, String> {
        let mut c = Pg::connect(&self.pg).map_err(|e| e.to_string())?;
        let v = violations(&mut c, &self.ingest_user)?;
        if !v.is_empty() {
            return Err(format!("the predictions role is not set up as NP-INFRA-001 §3.3g requires:\n  {}", v.join("\n  ")));
        }
        Ok(c)
    }

    /// Every prediction for this helmet as one list, or an error and no list: never a part of the set.
    pub fn list(&self, token: &str) -> Result<Vec<u8>, String> {
        let mut guard = self.conn.lock().unwrap();
        if guard.as_ref().map_or(true, Pg::is_broken) {
            *guard = Some(self.connect()?);
        }
        let rows = guard
            .as_mut()
            .unwrap()
            .query(
                "SELECT part_kind, socket_number::text, accessory_slot::text, encode(module_ref, 'hex'), part_type, fault_type, model_version \
                 FROM predictions WHERE warranty_token = $1::bytea",
                &[Some(&format!("\\x{token}"))],
            )
            .map_err(|e| e.to_string())?;
        let set = rows
            .iter()
            .map(|r| {
                let v = |i: usize| r.get(i).and_then(|x| x.as_deref());
                let text = |i: usize| v(i).unwrap_or_default().to_string();
                let part = part(v(0).unwrap_or_default(), v(1), v(2), v(3)).ok_or("a prediction names no one part")?;
                Ok(Prediction { part, part_type: text(4), fault_type: text(5), model_version: text(6) })
            })
            .collect::<Result<Vec<_>, String>>()?;
        encode(&set)
    }
}

/// Every way this session is not the role `NP-INFRA-001` §3.3g describes. Empty means none found.
fn violations(pg: &mut Pg, ingest_user: &str) -> Result<Vec<String>, String> {
    let mut out = settings::server_violations(pg)?;
    let mut ask = |sql: &str, params: &[Option<&str>]| -> Result<String, String> {
        pg.value(sql, params).map(Option::unwrap_or_default).map_err(|e| e.to_string())
    };
    let audited = ask("SELECT COALESCE(current_setting('pgaudit.role', true), '')", &[])?;
    if !audited.is_empty() {
        out.push(format!("pgaudit.role = '{audited}' in this role's session: each upload's read would write a dated audit line"));
    }
    if ask("SELECT has_table_privilege('public.predictions', 'SELECT')::text", &[])? != "true" {
        out.push("this role cannot read predictions".into());
    }
    if ask("SELECT has_table_privilege('public.predictions', 'INSERT, UPDATE, DELETE, TRUNCATE')::text", &[])? != "false" {
        out.push("this role can change predictions".into());
    }
    let others = ask(
        "SELECT string_agg(n.nspname || '.' || c.relname, ', ' ORDER BY 1) FROM pg_class c JOIN pg_namespace n ON n.oid = c.relnamespace \
         WHERE n.nspname NOT IN ('pg_catalog', 'information_schema') AND n.nspname !~ '^pg_(toast|temp)' \
           AND c.relkind IN ('r', 'p', 'v', 'm', 'f') AND c.oid <> 'public.predictions'::regclass \
           AND has_table_privilege(c.oid, 'SELECT, INSERT, UPDATE, DELETE, TRUNCATE')",
        &[],
    )?;
    if !others.is_empty() {
        out.push(format!("this role can reach more than predictions: {others}"));
    }
    // The claims view too: it is updatable, so a write through it reaches the table.
    let ingest = "SELECT bool_or(has_table_privilege($1::name, t, 'SELECT, INSERT, UPDATE, DELETE, TRUNCATE'))::text \
                  FROM unnest(ARRAY['public.predictions', 'public.predictions_for_claims']) t";
    if ask(ingest, &[Some(ingest_user)])? != "false" {
        out.push(format!("{ingest_user}, which writes uploads, can reach predictions"));
    }
    Ok(out)
}
