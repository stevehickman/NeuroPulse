//! The deployment settings the ingest checks for itself before it accepts an upload (`NP-INFRA-001` §3.4,
//! `REQ-SHDR-15`).
//!
//! A document that says "set `log_statement = none`" cannot see the server it describes. These are the settings that
//! would undo the batching, or lose an upload the phone was told was kept, and that a connected session can read, so
//! the service reads them on every connection it opens and refuses to run when one is wrong. What it cannot read is
//! listed in `NP-INFRA-001` §3.4 and stays a deployment duty.

use crate::pg::Pg;

/// One rule: the setting, the values it may have (an unset custom setting counts as `""`), and why.
pub struct Rule {
    pub setting: &'static str,
    pub allowed: &'static [&'static str],
    pub why: &'static str,
}

pub const RULES: &[Rule] = &[
    Rule { setting: "log_statement", allowed: &["none"], why: "a logged statement is a timestamped line per upload" },
    Rule { setting: "log_min_duration_statement", allowed: &["-1"], why: "logs the statement and its values when slow" },
    Rule { setting: "log_min_duration_sample", allowed: &["-1"], why: "logs sampled statements and their values" },
    Rule { setting: "log_transaction_sample_rate", allowed: &["0"], why: "logs every statement of a sampled transaction" },
    Rule { setting: "log_parameter_max_length_on_error", allowed: &["0"], why: "logs a failed statement's values, the device token among them" },
    Rule { setting: "log_error_verbosity", allowed: &["terse"], why: "at default verbosity a refused row is logged in full (DETAIL: Failing row contains …)" },
    Rule { setting: "track_commit_timestamp", allowed: &["off"], why: "records a commit time for every row" },
    Rule { setting: "auto_explain.log_min_duration", allowed: &["", "-1"], why: "auto_explain logs statements and their values" },
    Rule { setting: "pgaudit.log", allowed: &["", "none"], why: "pgaudit would log the ingest's statements; audit the people who read, not the ingest" },
    Rule { setting: "fsync", allowed: &["on"], why: "an upload answered 200 must survive a crash" },
    Rule { setting: "synchronous_commit", allowed: &["on", "remote_write", "remote_apply", "local"], why: "with it off, a crash loses uploads already answered 200" },
];

/// The rules every connection the service opens is held to, whatever its role: [`RULES`], and the local socket.
pub fn server_violations(pg: &mut Pg) -> Result<Vec<String>, String> {
    let mut out = vec![];
    for r in RULES {
        let v = pg.value("SELECT COALESCE(current_setting($1, true), '')", &[Some(r.setting)]).map_err(|e| e.to_string())?.unwrap_or_default();
        if !r.allowed.contains(&v.as_str()) {
            out.push(format!("{} = '{}' (must be {}): {}", r.setting, v, r.allowed.iter().map(|a| format!("'{a}'")).collect::<Vec<_>>().join(" or "), r.why));
        }
    }
    // Over the local socket, peer authentication: no password exists, and the server sees no network peer.
    let socket = pg.value("SELECT (inet_client_addr() IS NULL)::text", &[]).map_err(|e| e.to_string())?;
    if socket.as_deref() != Some("true") {
        out.push("the ingest is connected over TCP; it must use the local Unix socket with peer authentication".into());
    }
    Ok(out)
}

/// Every way this session's server is not set up as `NP-INFRA-001` §3.4 requires. Empty means none found.
pub fn violations(pg: &mut Pg) -> Result<Vec<String>, String> {
    let mut out = server_violations(pg)?;
    // Staging is the ingest's alone. A superuser can read everything and is not listed. PostgreSQL's built-in roles
    // (pg_read_all_data and the like) reach every schema but cannot log in; a role granted one of them reaches
    // np_stage through it and is listed by name, as is any role granted np_stage directly or through membership.
    let readers = pg
        .query(
            "SELECT r.rolname FROM pg_roles r WHERE NOT r.rolsuper AND r.rolname <> current_user \
             AND r.rolname !~ '^pg_' AND has_schema_privilege(r.oid, 'np_stage', 'USAGE') ORDER BY 1",
            &[],
        )
        .map_err(|e| e.to_string())?;
    if !readers.is_empty() {
        let names: Vec<String> = readers.into_iter().filter_map(|r| r.into_iter().next().flatten()).collect();
        out.push(format!("roles other than the ingest can reach np_stage: {}", names.join(", ")));
    }
    let public = pg.value("SELECT has_schema_privilege('public', 'np_stage', 'USAGE')::text", &[]).map_err(|e| e.to_string())?;
    if public.as_deref() != Some("false") {
        out.push("PUBLIC can reach np_stage".into());
    }
    Ok(out)
}
