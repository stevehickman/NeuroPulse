#!/usr/bin/env python3
"""
SHDR Fleet DB Schema CI Gate — OI-EMMC2-07
Document: NP-FW-EMMC-002 Rev 1 §G.5
Revision: A — 2026-06-03
BLOCKING: must PASS before SHDR fleet DB schema freeze.

Validates ci/shdr/shdr_fleet_schema.sql against all privacy constraints
from NP-FW-EMMC-002 §G.3 and §A.4:

  1. No prohibited accelerometer columns (raw g-force, orientation, drop_count,
     timestamps, impact_*, fall_*).
  2. Permitted accelerometer columns are drop_detected and maintenance_alert only.
  3. No personal-data columns (name, email, address, phone, postal).
  4. No columns of numeric types that could encode raw accelerometer values in
     tables whose name contains 'accel'.
  5. Warranty token is BYTEA — not a readable identifier.
  6. No foreign key references to a warranty registration DB table.
  7. No UHDR key-material columns (UKMD/WKMD ciphertext, Argon2id salt, nonce,
     tag) — the device-local UHDR key record (NP-FW-EMMC-002 §C) and especially
     its per-device salt must never reach the fleet DB (privacy review Finding 4).
  8. No wall-clock timestamp columns (TIME-01). No TIMESTAMP/TIMESTAMPTZ/TIME/
     INTERVAL type anywhere, and no clock-named column of any type (an epoch in a
     BIGINT is a clock too); SHDR carries only a month-granular DATE retention
     anchor and integer counters for ordering. A per-row upload timestamp keyed to
     warranty_token is a docking-time side channel (§5.1 "no timestamps in SHDR").
  9. Every date is month-granular by constraint (TIME-02). Each DATE column
     carries CHECK (col = DATE_TRUNC('month', col)::date), the two manufacture
     dates included since schema Rev G. A DEFAULT is not enough: it applies only
     when an insert omits the column (OI-PRIV-52, OI-PRIV-58, REQ-SHDR-11).
 10. No fleet-wide order (SEQ-01). No SERIAL type, identity column, sequence or
     nextval(), and every UUID default is gen_random_uuid(): a sequence numbers
     rows in insert order across the fleet, a clock by another name, and a
     version 1 or 7 UUID embeds the time (OI-PRIV-53, REQ-SHDR-11 (c)).
 11. Per-channel emitter on-time only inside the characterisation window
     (CHAN-01, REQ-SHDR-13; NP-FW-NVRAM-001 D-39, OI-NVRAM-30). DOSE-01 still
     rejects every on-time column except the one enumerated column of the one
     registered table, and only while that table carries the window's markers
     and the firmware's window is open; dose, energy, irradiance and duty are
     never exempted anywhere.
 12. No per-session, per-socket table (LATTICE-01, REQ-FWHUB-48; schema Rev H),
     and no session or ordering counter in accessory_auth_log (AUTH-01,
     REQ-NASAL-16 (a)).
 13. The general tables are latest state (SHAPE-01), with one month anchor
     (MONTH-01), no count of use (COUNT-01; Rev J removed the last two) and
     no raw module UID (MODREF-01): REQ-SHDR-24, schema Rev I, OI-PRIV-82.

Usage:
  python3 ci/test_shdr_schema.py                  # exits 0 on PASS, 1 on FAIL
  python3 ci/test_shdr_schema.py --verbose        # show all checks
  python3 ci/test_shdr_schema.py --schema PATH    # override schema file path

CI-Kind: gate
CI-Self-Test-Reads-Tree: ci/test_shdr_schema_selftest.py imports this module and drives its checks against the PRODUCTION schema — its vacuity guard asserts the real accel table is being seen, which is the half of the claim a fixture cannot make
CI-Self-Test: python3 ci/test_shdr_schema_selftest.py
CI-Scans: column definitions in the SHDR fleet schema
CI-Scan-Paths: ci/shdr/shdr_fleet_schema.sql firmware/shdr/include/np_accel_shdr.h
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

# ---------------------------------------------------------------------------
# Configuration
# ---------------------------------------------------------------------------

SCHEMA_DEFAULT = Path(__file__).parent / "shdr" / "shdr_fleet_schema.sql"

# Column name patterns that must NEVER appear in the schema.
# Each entry is (pattern, human-readable reason).
PROHIBITED_COLUMN_PATTERNS: list[tuple[str, str]] = [
    (r"\bg_force\b",         "raw g-force value"),
    (r"\baccel_[xyz]\b",     "raw accelerometer axis"),
    (r"\baccel_x\b",         "raw accelerometer x-axis"),
    (r"\baccel_y\b",         "raw accelerometer y-axis"),
    (r"\baccel_z\b",         "raw accelerometer z-axis"),
    (r"\borientation_",      "orientation vector component"),
    (r"\bdrop_count\b",      "cumulative drop count (integer)"),
    (r"\bdrop_timestamp\b",  "individual drop event timestamp"),
    (r"\bimpact_",           "impact metric"),
    (r"\bfall_",             "fall detection metric"),
    (r"\brms_g\b",           "RMS g-force"),
    (r"\bpeak_g\b",          "peak g-force value"),
    (r"\baverage_g\b",       "average g-force"),
    (r"\braw_accel\b",       "raw accelerometer series"),
]

# Personal-data column name patterns prohibited in any SHDR table.
PROHIBITED_PII_PATTERNS: list[tuple[str, str]] = [
    # Word-boundary matches (standalone column names)
    (r"\bfirst_name\b",      "user first name"),
    (r"\blast_name\b",       "user last name"),
    (r"\bfull_name\b",       "user full name"),
    (r"\bowner_id\b",        "owner identifier (use warranty_token instead)"),
    (r"\buser_id\b",         "user identifier"),
    (r"\bcustomer_id\b",     "customer identifier"),
    (r"\bpatient_id\b",      "patient identifier"),
    # OI-PRIV-07 (the principal, 2026-11-20): the study audit trail is UHDR; nothing naming a study,
    # and no research-extract total, may be an SHDR column (data-architecture-detail.md §5.1).
    (r"study",               "research study identifier or field (OI-PRIV-07: UHDR)"),
    (r"descriptor",          "study descriptor field (OI-PRIV-07: UHDR)"),
    (r"extract",             "research extract field (OI-PRIV-07: UHDR)"),
    (r"\bregistrant",        "registrant data"),
    # Substring matches — catch prefixed/suffixed variants like user_email, billing_address
    (r"email",               "email address"),
    (r"address",             "postal address"),
    (r"phone",               "phone number"),
    (r"postal",              "postal code"),
    (r"\bzip\b",             "ZIP code"),
]

# UHDR key-material column name patterns prohibited in any SHDR table.
# The two-layer UHDR key record (NP-FW-EMMC-002 §C) is strictly device-local;
# none of its fields — least of all the per-device Argon2id salt — may ever be
# copied into the fleet DB (privacy review 2026-07-08, Finding 4).  Patterns are
# specific so legitimate columns like 'coefficient_key' and 'warranty_token' are
# not matched.
PROHIBITED_KEY_MATERIAL_PATTERNS: list[tuple[str, str]] = [
    (r"\bukmd",           "UHDR master key material"),
    (r"\bwkmd",           "UHDR wrapper key material"),
    (r"argon2",           "Argon2id KDF field (salt/params)"),
    (r"\bsalt\b",         "per-device KDF salt (device correlator)"),
    (r"master_key",       "master key material"),
    (r"wrapper_key",      "wrapper key material"),
    (r"wrapped_key",      "wrapped key material"),
    (r"key_material",     "key material"),
    (r"ciphertext",       "encrypted key material"),
    (r"\bhuk\b",          "hardware unique key"),
    (r"\bhw_key\b",       "hardware key material"),
    (r"\bkdf_",           "KDF-derived field"),
    # Per-person key store, NP-FW-EMMC-002 §C.8 (OI-PRIV-34, NP-PRIV-ANALYSIS-004).
    # profile_id travels in every export, so it names one person across helmets:
    # UHDR-class, never SHDR.  The recovery code, its salt and key, and the two
    # wraps are key material.
    (r"profile_id",       "per-person profile id (follows the person across helmets)"),
    (r"profile_key",      "per-person profile key material"),
    (r"recovery",         "recovery code, salt or key (per-person key material)"),
    (r"rec_salt",         "recovery-wrap salt (per-person key material)"),
    (r"\bw[12]_",         "profile key wrap (per-person key material)"),
    (r"file_key",         "sealed-file key (per-person key material, §C.8.7)"),
]

# Column TYPES that must never appear anywhere in the SHDR schema.
# SHDR carries no wall clock finer than a month-granular DATE retention anchor
# (ingest_month / last_seen_month); per-row ordering is an integer counter, never
# a clock.  A per-row TIMESTAMP/TIMESTAMPTZ/TIME keyed to warranty_token
# reintroduces a docking-time side channel (uploads happen on USB-C connect),
# which the §5.1 "no timestamps in SHDR" rule and NP-FW-EMMC-002 §G forbid.
# DATE is permitted; DATE columns are expected to be month-truncated by their
# DEFAULT (DATE_TRUNC('month', NOW())::date) — see schema Rev B.
PROHIBITED_TIME_TYPE_PATTERNS: list[tuple[str, str]] = [
    (r"\bTIMESTAMPTZ\b",  "timestamptz — sub-day wall clock"),
    (r"\bTIMESTAMP\b",    "timestamp — sub-day wall clock"),
    (r"\bTIME\b",         "time-of-day column"),
    (r"\bINTERVAL\b",     "interval — a duration between two clock readings"),
]

# TIME-01 also reads the NAME. A clock stored as an integer (`uploaded_epoch
# BIGINT`, `docked_at INTEGER`) passes every type pattern above and is the same
# side channel (OI-PRIV-52). Matched case-insensitively against the column name.
# The `_date` pattern is not applied to DATE columns: those are TIME-02's.
PROHIBITED_CLOCK_NAME_PATTERNS: list[tuple[str, str]] = [
    (r"_at$",                        "an *_at column holds the moment something happened"),
    (r"(^|_)(timestamp|datetime|ts)$", "a timestamp under another type"),
    (r"(^|_)(time|clock)(_|$)",      "a time or clock reading"),
    (r"epoch",                       "seconds or milliseconds since an epoch"),
    (r"unix",                        "a Unix time"),
    (r"(^|_)date$",                  "a date held in a non-DATE type"),
]

# Columns a clock-name pattern matches that are not clocks. Each says why.
CLOCK_NAME_NOT_A_CLOCK: dict[str, str] = {
    # NP-FW-EMMC-002 §H: the consent GENERATION, an integer that counts grants
    # (CHECK >= 1). It orders consents; it reads no clock.
    "char_consent_epoch": "consent generation counter, not a time",
}

# TIME-02: the CHECK that makes a DATE column month-granular, for column `col`.
MONTH_CHECK_TEMPLATE = r"CHECK\s*\(\s*{col}\s*=\s*DATE_TRUNC\(\s*'month'\s*,\s*{col}\s*\)\s*::\s*date\s*\)"
# No DATE column is exempt. The manufacture dates were, until schema Rev G: the
# warranty registry keeps the serial number, and a day of manufacture in SHDR
# narrows a row to the devices made that day if the serial encodes it (OI-PRIV-58).

# SEQ-01: what gives rows a fleet-wide order. Matched against the schema with
# `--` comments removed.
PROHIBITED_SEQUENCE_PATTERNS: list[tuple[str, str]] = [
    (r"\b(?:SMALL|BIG)?SERIAL\b",               "a SERIAL column is a sequence"),
    (r"\bGENERATED\s+(?:ALWAYS|BY\s+DEFAULT)\s+AS\s+IDENTITY\b", "an identity column is a sequence"),
    (r"\bCREATE\s+SEQUENCE\b",                  "a sequence"),
    (r"\bnextval\s*\(",                          "a value drawn from a sequence"),
    (r"\buuid_generate_v1(?:mc)?\s*\(",           "a version 1 UUID embeds the time and the host"),
    (r"\buuidv7\s*\(|\buuid_generate_v7\s*\(",   "a version 7 UUID embeds the time"),
]

# ---------------------------------------------------------------------------
# Rev D (2026-08-10) — socket + module re-key invariants
# ---------------------------------------------------------------------------

# ZONE-01: the retired fixed five-zone addressing must never come back.  It
# appeared in two shapes, and both are prohibited: as a KEY (pbm_zone_telemetry.
# zone_id CHECK BETWEEN 1 AND 5) and as a COLUMN SHAPE (thermal_profiles.
# zone1_peak_ntc_celsius .. zone5_...).  Zones are authored socket SETS in
# protocols/predefined/00-zones.npps and are re-cut with no hardware change
# (ZONE-1), so a zone identifier in a fleet table silently re-points historical
# rows on the next re-cut.  Address hardware by (socket_number, module_uid).
PROHIBITED_ZONE_COLUMN_PATTERNS: list[tuple[str, str]] = [
    (r"^zone_id$",       "fixed zone key (use socket_number + module_uid)"),
    (r"^zone_index$",    "fixed zone key (use socket_number + module_uid)"),
    (r"^zone_number$",   "fixed zone key (use socket_number + module_uid)"),
    (r"^zone\d+_",       "fixed per-zone column shape (use one row per socket+module)"),
    (r"_zone\d+$",       "fixed per-zone column shape (use one row per socket+module)"),
]

# DOSE-01: no per-socket dose / energy / irradiance / on-time / duty column
# anywhere in SHDR.  Per-zone PBM dose (J/cm²) is UHDR (CLAUDE.md §5.1).  This
# check exists because Rev D raises positional resolution from 5 zones to 80
# sockets: at that granularity an energy or duty figure per position
# reconstructs the user's treatment geography, and treatment geography implies
# indication.  SHDR records WHERE a module sits and HOW DEGRADED it is; never
# HOW MUCH ENERGY was delivered there.  Rotation duty optimisation therefore
# runs on-device against UHDR, and only the advice + outcome reach SHDR.
PROHIBITED_DOSE_COLUMN_PATTERNS: list[tuple[str, str]] = [
    (r"dose",          "delivered dose (UHDR — CLAUDE.md §5.1)"),
    (r"joule",         "delivered energy (UHDR)"),
    (r"_j_cm2",        "delivered fluence (UHDR)"),
    (r"irradiance",    "raw irradiance (UHDR — only the PD1/PD2 ratio is SHDR)"),
    (r"mw_cm2",        "raw irradiance (UHDR)"),
    (r"energy",        "delivered energy (UHDR)"),
    (r"on_time",       "per-position emitter on-time (duty proxy → treatment geography)"),
    (r"on_hours",      "per-position emitter on-hours (duty proxy → treatment geography)"),
    (r"duty_",         "per-position duty figure (→ treatment geography)"),
    (r"_duty$",        "per-position duty figure (→ treatment geography)"),
    (r"emitter_second", "per-position emitter seconds (duty proxy)"),
]

# SOCKET-01: socket numbers are 1-BASED project-wide (NUMBER-1, NP-HEX-ZM-001
# §3.3).  Socket 0 does not exist and is rejected, never clamped.  Firmware's
# np_hex_addr_t.socket_id is 0-based INDEX space and converts at its boundary;
# SHDR stores the NUMBER.  A CHECK admitting 0 means the boundary conversion was
# skipped somewhere, which for a table addressing PBM and tES elements is a
# wrong-site question, not a data-quality one.  Upper bound is the 7-bit major
# field (NP_HEXMAP_MAX_SOCKETS = 128); 80 sockets ship in v1.
SOCKET_COLUMN_SUFFIX = "socket_number"
SOCKET_CHECK_RE = re.compile(r"BETWEEN\s+1\s+AND\s+128", re.IGNORECASE)

# MODREF-01 (schema Rev I; OI-PRIV-82 Q5 A; REQ-SHDR-24 (d)): no raw module UID
# reaches the fleet. A module is module_ref, 16 bytes, a keyed hash of its UID
# under a key one helmet holds (NP-MOD-ID-001 §4.1). Opaque BYTEA, and length-
# checked so a truncated or padded ref cannot alias one module onto another's row.
MODULE_UID_COLUMN = "module_uid"
MODULE_REF_COLUMN = "module_ref"
MODULE_REF_LEN_CHECK_RE = re.compile(
    r"octet_length\s*\(\s*module_ref\s*\)\s*=\s*16", re.IGNORECASE
)

# These are the only accelerometer-derived column names permitted anywhere.
#
# DELIBERATELY NOT WIDENED BY THE Rev E CHARACTERISATION PROGRAMME.  Admitting
# the §H extended fields by adding them here would have deleted the protection
# for the whole schema in order to permit them in one table.  The exception is
# implemented instead as a NARROW, CONDITIONAL, SELF-REVOKING exemption computed
# by CHAR-01 below — see characterisation_exempt_columns().
PERMITTED_ACCEL_COLUMNS: frozenset[str] = frozenset({"drop_detected", "maintenance_alert"})

# ---------------------------------------------------------------------------
# Rev E (2026-08-12) — CHAR-01, the characterisation-window exception
# ---------------------------------------------------------------------------
#
# NP-FW-EMMC-002 §H admits a coarsened impact histogram to SHDR for the duration
# of a time-boxed, consented characterisation programme, because §G's two
# thresholds are unvalidated guesses and §G.3 bans every field that could
# validate them.
#
# THE SHAPE OF THE EXCEPTION IS THE POINT.  Three properties, each chosen against
# a specific failure mode:
#
#   1. It is ONE registered table.  Any OTHER table carrying a char_* marker is a
#      failure, so the marker cannot be sprayed around to launder columns
#      elsewhere.
#   2. It is CONDITIONAL on four structural markers AND on the firmware build
#      gate being open — and the gate reads the firmware constants by PARSING
#      the header, so schema and firmware cannot drift.  A missing or
#      unparseable header is a FAILURE, not a skip: guarding against the parse
#      ERRORING is not the same as guarding against it being WRONG, and a
#      renamed constant is the valid-but-wrong case.
#   3. It is SELF-REVOKING.  characterisation_exempt_columns() returns the
#      exempt set ONLY when check_characterisation_window() found nothing.
#      Weaken any marker and the exemption lapses in the same run, so the
#      impact_* columns immediately become ACCEL-01 violations again.  The
#      permission is derived from the check, never declared beside it.

FIRMWARE_ACCEL_HEADER = (
    Path(__file__).parent.parent / "firmware" / "shdr" / "include" / "np_accel_shdr.h"
)

# The single registered characterisation table.  Not a pattern — a name.
CHAR_TABLE = "shdr_accel_characterisation"

# Marker columns, and the CHECK each must carry on its own DDL line.  Asserted
# against the parsed column's raw_line, never by grepping the file: this schema's
# comment blocks discuss every one of these constraints at length, and a file-wide
# grep would be satisfied by the prose explaining why a constraint is required
# while the constraint itself was absent.
CHAR_MARKERS: list[tuple[str, str, str]] = [
    ("char_programme_id",
     r"CHECK\s*\(\s*char_programme_id\s*=\s*{programme_id}\s*\)",
     "programme id pinned by CHECK — consent to programme N must not authorise N+1"),
    ("char_consent_granted",
     r"CHECK\s*\(\s*char_consent_granted\s*\)",
     "consent CHECK satisfiable only by TRUE — a non-consented row must be "
     "UNSTORABLE, not merely unsent"),
    ("char_consent_epoch",
     r"CHECK\s*\(\s*char_consent_epoch\s*>=\s*1\s*\)",
     "consent epoch — a row must not outlive the grant that authorised it"),
    ("char_record_seq",
     r"CHECK\s*\(\s*char_record_seq\s+BETWEEN\s+1\s+AND\s+{budget}\s*\)",
     "record sequence bounded to the firmware budget — this bound IS the window"),
]

# Extended columns admitted in the registered table while CHAR-01 passes.  Every
# one of these deliberately matches a PROHIBITED_COLUMN_PATTERNS entry: naming
# them honestly is what makes this exemption visible in a diff instead of
# smuggling the data past under an innocuous name.
CHAR_EXTENDED_COLUMNS: frozenset[str] = frozenset(
    {f"impact_g_bin_{i}" for i in range(1, 9)} | {"impact_event_count"}
)

# Non-accel columns the registered table legitimately carries.
CHAR_STRUCTURAL_COLUMNS: frozenset[str] = frozenset({
    "id", "warranty_token", "gap_index", "ingest_month",
    "char_programme_id", "char_consent_granted", "char_consent_epoch",
    "char_record_seq",
})

# ---------------------------------------------------------------------------
# CHAN-01 — the per-channel totals, inside the characterisation window only
# ---------------------------------------------------------------------------
#
# NP-FW-NVRAM-001 D-39 (the principal, 2026-11-26) and OI-NVRAM-30: the hub's
# running on-time and session count per emitter drive channel reach the fleet
# only from helmets opted in to the characterisation programme, within its
# window, until the NP-MOD-ID-001 §7.4 review gate rules.  The on-time column
# matches DOSE-01's on-time patterns, which exist because a duty figure per
# position reconstructs treatment geography.  It is admitted the way CHAR-01
# admits the §H histogram, and for the same three reasons:
#
#   1. ONE registered table, a fixed list of columns.  The column keeps a name
#      DOSE-01 matches (channel_emitter_seconds), so the exemption is visible in
#      a diff; renaming it to slip past the pattern makes it an unenumerated
#      column here.
#   2. CONDITIONAL on the window's markers and on the firmware's build gate
#      being open, read by parsing the header.  The firmware has one
#      characterisation build gate, the §H programme's (NP_ACCEL_CHAR_*), and
#      it is the window these fields share: the principal ruled one
#      characterisation opt-in and one window for all the extended content
#      (2026-12-01, NP-FW-NVRAM-001 D-43; answering
#      docs/human-input/oi-nvram-30-map3-char-window.md Q1).  Reading
#      NP_ACCEL_CHAR_* here is the intended reading, not an interim one.
#   3. SELF-REVOKING.  channel_totals_exempt_columns() is empty whenever CHAN-01
#      found anything, so a weak marker or a closed window turns the column back
#      into a DOSE-01 violation in the same run.
#
# Narrower than CHAR-01 in one way: DOSE-01 is narrowed only by its on-time
# patterns, and only for the enumerated column.  Every dose, energy,
# irradiance and duty pattern applies to it still (check_prohibited_dose_columns).
#
# The production schema does not carry the table yet: the hub side of the
# upload is not built (NP-FW-HUB-001 §2.5), and the tile key, module_ref, is
# NP-MOD-ID-001 §8.1's schema change, not yet made.  Until it does, CHAN-01
# passes on nothing and DOSE-01 holds in full.

CHAN_TABLE = "shdr_module_channel_totals"

# The tables a char_* marker may appear in.  CHAR-01 fails a marker anywhere
# else, so the markers cannot be pasted onto a third table.
# CWIN-01 (REQ-SHDR-25, schema Rev K): the window's exact counts of use
# (OI-PRIV-82 Q4a A). Defined here because CHAR-01 must know their names.
# Each table: its key columns (after warranty_token) and its fixed content.
CWIN_TABLES: dict[str, tuple[tuple[str, ...], frozenset[str]]] = {
    "char_device_counts": ((), frozenset({
        "usb_c_insertion_count", "supercap_cycle_count",
        "intranasal_sleeve_count", "electrode_hydrogel_count",
        "vns_clip_pad_count", "audio_cup_foam_count", "irlt_session_count",
    })),
    "char_socket_counts": (("socket_number",), frozenset({"socket_mate_cycles_observed"})),
    "char_module_counts": (("module_ref",), frozenset({
        "module_session_count", "module_mate_cycles_observed",
        "module_sessions_present", "module_seconds_present",
        "module_sessions_used", "module_seconds_used",
    })),
}

CHAR_MARKER_TABLES: frozenset[str] = frozenset({CHAR_TABLE, CHAN_TABLE, *CWIN_TABLES})

# The window's markers for the totals.  No char_record_seq: a row is a snapshot
# of running totals under the upload's month anchor, not a record that spends
# the §H budget (NP-FW-NVRAM-001 §8.5, D-18).
CHAN_MARKERS: list[tuple[str, str, str]] = [m for m in CHAR_MARKERS if m[0] != "char_record_seq"]

# The one column DOSE-01 is narrowed for, and the only patterns it is narrowed by.
CHAN_EXEMPT_COLUMNS: frozenset[str] = frozenset({"channel_emitter_seconds"})
CHAN_EXEMPTIBLE_DOSE_PATTERNS: frozenset[str] = frozenset({r"on_time", r"emitter_second"})

# The table's content: the on-time above and the session count per channel.
CHAN_CONTENT_COLUMNS: frozenset[str] = CHAN_EXEMPT_COLUMNS | {"channel_session_count"}

# Structural columns.  The key is a tile's module_ref (MODID-1, 16 bytes) or a
# port's slot and module type, never the raw module_uid (NP-FW-NVRAM-001 §8.5).
CHAN_STRUCTURAL_COLUMNS: frozenset[str] = frozenset({
    "id", "warranty_token", "ingest_month",
    "module_ref", "port_slot", "port_module_type", "channel",
    *(m[0] for m in CHAN_MARKERS),
})
CHAN_MODULE_REF_CHECK = re.compile(r"octet_length\s*\(\s*module_ref\s*\)\s*=\s*16", re.IGNORECASE)

# Tables containing 'accel' in their name must not have numeric data columns.
NUMERIC_TYPE_PATTERN = re.compile(
    r"\b(REAL|FLOAT|DOUBLE|NUMERIC|DECIMAL|INTEGER|INT|BIGINT|SMALLINT)\b",
    re.IGNORECASE,
)

# Prohibited cross-DB reference patterns (warranty registration table names).
PROHIBITED_CROSS_DB_PATTERNS: list[tuple[str, str]] = [
    (r"\bwarranty_registrations?\b",  "warranty_registration table (cross-DB join risk)"),
    (r"\bregistrants?\b",             "registrant table (cross-DB join risk)"),
    (r"\bwarranty_owners?\b",         "warranty_owner table (cross-DB join risk)"),
]


# ---------------------------------------------------------------------------
# Parser: extract column definitions from SQL DDL
# ---------------------------------------------------------------------------

@dataclass
class ColumnDef:
    table: str
    column: str
    col_type: str
    line_no: int
    raw_line: str


def parse_columns(sql: str) -> list[ColumnDef]:
    """
    Extract column definitions from CREATE TABLE statements.
    Handles multi-line CREATE TABLE blocks and ignores comments,
    constraints, and index lines.
    """
    columns: list[ColumnDef] = []
    current_table: str | None = None

    # Match CREATE TABLE name (
    create_re = re.compile(
        r"^\s*CREATE\s+TABLE\s+(?:IF\s+NOT\s+EXISTS\s+)?(\w+)\s*\(",
        re.IGNORECASE,
    )
    # Match a column definition: leading whitespace, identifier, type keyword
    col_re = re.compile(
        r"^\s{2,}(\w+)\s+([\w\s\(\),]+?)(?:\s+(?:NOT\s+NULL|DEFAULT|CHECK|REFERENCES|PRIMARY|UNIQUE).*)?$",
        re.IGNORECASE,
    )
    # Lines to skip: standalone constraint/keyword lines, closing parens, comments.
    # Use match() with a single anchored group so inline modifiers on column
    # definition lines (e.g. "... NOT NULL REFERENCES devices(...)") are NOT
    # matched — those are parsed by col_re, which already strips trailing modifiers.
    skip_re = re.compile(
        r"^\s*(?:--|CONSTRAINT\b|PRIMARY\s+KEY|FOREIGN\s+KEY|UNIQUE\b|CHECK\b|REFERENCES\b|ALTER\b|CREATE\s+INDEX|\);?\s*$)",
        re.IGNORECASE,
    )

    for line_no, line in enumerate(sql.splitlines(), start=1):
        stripped = line.strip()

        # Track current table
        m = create_re.match(line)
        if m:
            current_table = m.group(1).lower()
            continue

        if current_table is None:
            continue
        if not stripped or stripped.startswith("--"):
            continue
        if skip_re.match(line):
            # Closing paren resets table context
            if re.match(r"^\s*\);?\s*$", line):
                current_table = None
            continue

        # Strip any trailing inline comment BEFORE matching.  col_re's type char
        # class is [\w\s\(\),] — no '-' — and its trailing ".*" only engages
        # after a NOT NULL / DEFAULT / CHECK / REFERENCES / PRIMARY / UNIQUE
        # keyword.  So a NULLABLE column with an explanatory inline comment and
        # no other modifier — e.g.
        #     module_part_type  VARCHAR(24),  -- 'ZM-1064-SMART'
        # — matched NOTHING and was invisible to EVERY column check in this
        # file: PII-01, KEYMAT-01, TIME-01, TOKEN-01 included.  A PII column
        # would have passed the gate purely by being documented.  Found by
        # differential count against an independent enumeration of the DDL
        # while adding the Rev D tables, which introduced the first columns of
        # that shape.  raw_line keeps the original text, because SOCKET-01 and
        # MODUID-01 assert on the CHECK clause it carries.
        col_m = col_re.match(re.sub(r"--.*$", "", line).rstrip())
        if col_m:
            col_name = col_m.group(1).lower()
            col_type = col_m.group(2).strip().upper()
            # Skip SQL keywords that can appear as "column" names in the regex
            if col_name.upper() in {"CONSTRAINT", "PRIMARY", "FOREIGN", "UNIQUE", "CHECK", "INDEX"}:
                continue
            columns.append(ColumnDef(
                table=current_table,
                column=col_name,
                col_type=col_type,
                line_no=line_no,
                raw_line=line.rstrip(),
            ))

    return columns


# ---------------------------------------------------------------------------
# Check functions
# ---------------------------------------------------------------------------

@dataclass
class Failure:
    check_id: str
    description: str
    location: str  # "table.column:line_no" or "line:N"


def parse_firmware_constants(
    header: Path | None = None,
) -> tuple[dict[str, int] | None, str | None]:
    """
    Parse the three §H build-time constants out of firmware/shdr/np_accel_shdr.h.

    `header` defaults to None and resolves FIRMWARE_ACCEL_HEADER at CALL time,
    not at definition time.  Writing it as `header: Path = FIRMWARE_ACCEL_HEADER`
    binds the module global once, when the def is evaluated, so a test that
    swaps FIRMWARE_ACCEL_HEADER to point at a synthetic header silently keeps
    reading the real one — every falsification of the closed-window, renamed-
    constant and schema/firmware-disagreement cases then passes for the wrong
    reason.  That is exactly what happened on 2026-08-12: five of them failed
    loudly on first run because they asserted a rejection that never came.

    Returns (constants, None) or (None, reason).  A missing file, or any one
    constant that does not parse, is a REASON — never a silently-empty dict.
    That distinction is the whole point: 'the parse errored' and 'the parse
    found nothing because someone renamed a constant' look identical from the
    outside, and only the second is the case a fail-open guard misses.

    The values are read from the #define, not from the surrounding prose.  The
    header explains at length why the window is denominated in records, and a
    grep for the number would be satisfied by that explanation.
    """
    header = header if header is not None else FIRMWARE_ACCEL_HEADER
    if not header.exists():
        return None, f"firmware header not found: {header}"

    text = header.read_text(encoding="utf-8")
    wanted = {
        "window_enabled": r"^\s*#define\s+NP_ACCEL_CHAR_WINDOW_ENABLED\s+(\d+)\s*$",
        "programme_id":   r"^\s*#define\s+NP_ACCEL_CHAR_PROGRAMME_ID\s+(\d+)u?\s*$",
        "budget":         r"^\s*#define\s+NP_ACCEL_CHAR_RECORD_BUDGET\s+(\d+)u?\s*$",
    }
    out: dict[str, int] = {}
    for key, pattern in wanted.items():
        m = re.search(pattern, text, re.MULTILINE)
        if not m:
            return None, (
                f"NP_ACCEL_CHAR_{key.upper()} not parseable from {header.name} — "
                f"a renamed or reformatted constant must FAIL this gate, not skip it"
            )
        out[key] = int(m.group(1))
    return out, None


def check_characterisation_window(sql: str, columns: list[ColumnDef]) -> list[Failure]:
    """
    CHAR-01 — the characterisation-window exception (NP-FW-EMMC-002 §H).

    Runs in three situations and answers each differently:

      * No characterisation table, window closed  → PASS, nothing to permit.
      * No characterisation table, window OPEN    → PASS.  The firmware may be
        cut for the window before the schema lands; the reverse order is the
        dangerous one and is caught below.
      * Table present                             → every marker, the firmware
        agreement, AND the window being open are all required.

    The second-to-last of those is the falsification the brief asks for in
    direction (b): a build whose window has closed while the schema still
    carries the extended columns FAILS.  That is what stops the data outliving
    the programme by inattention.
    """
    failures: list[Failure] = []

    char_cols = [c for c in columns if c.table == CHAR_TABLE]

    # The marker must not appear anywhere but the registered table.  Without
    # this, the exemption's own signal could be pasted onto another table.
    for col in columns:
        if col.column.startswith("char_") and col.table not in CHAR_MARKER_TABLES:
            failures.append(Failure(
                check_id="CHAR-01",
                description=(
                    f"characterisation marker '{col.column}' appears in "
                    f"'{col.table}' — the characterisation exceptions are scoped "
                    f"to their registered tables {sorted(CHAR_MARKER_TABLES)} "
                    f"and nowhere else"
                ),
                location=f"{col.table}.{col.column}:{col.line_no}",
            ))

    if not char_cols:
        return failures  # nothing to permit; §G stands unqualified

    consts, reason = parse_firmware_constants()
    if consts is None:
        return failures + [Failure(
            check_id="CHAR-01",
            description=(
                f"{CHAR_TABLE} exists but the firmware constants could not be "
                f"read: {reason}. The schema may not carry §H columns that no "
                f"firmware build agrees to produce"
            ),
            location=str(FIRMWARE_ACCEL_HEADER),
        )]

    # Direction (b): the window has closed but the columns are still here.
    if consts["window_enabled"] == 0:
        failures.append(Failure(
            check_id="CHAR-01",
            description=(
                f"NP_ACCEL_CHAR_WINDOW_ENABLED is 0 — the characterisation "
                f"window is CLOSED — but '{CHAR_TABLE}' is still in the schema. "
                f"§H is retired whole when the window closes; the table goes "
                f"with it. Data must not outlive the programme that consented to it"
            ),
            location=f"{CHAR_TABLE}",
        ))

    by_name = {c.column: c for c in char_cols}

    for name, check_tpl, why in CHAR_MARKERS:
        col = by_name.get(name)
        if col is None:
            failures.append(Failure(
                check_id="CHAR-01",
                description=(
                    f"'{CHAR_TABLE}' is missing required marker '{name}' — {why}"
                ),
                location=CHAR_TABLE,
            ))
            continue
        if "NOT NULL" not in col.raw_line.upper():
            failures.append(Failure(
                check_id="CHAR-01",
                description=f"marker '{name}' is not NOT NULL — {why}",
                location=f"{CHAR_TABLE}.{name}:{col.line_no}",
            ))
        pattern = check_tpl.format(
            programme_id=consts["programme_id"], budget=consts["budget"]
        )
        if not re.search(pattern, col.raw_line, re.IGNORECASE):
            failures.append(Failure(
                check_id="CHAR-01",
                description=(
                    f"marker '{name}' lacks the required CHECK agreeing with the "
                    f"firmware (programme_id={consts['programme_id']}, "
                    f"budget={consts['budget']}) — {why}"
                ),
                location=f"{CHAR_TABLE}.{name}:{col.line_no}",
            ))

    # Positive assertion.  Without this the whole check passes on an EMPTY
    # registered table: every marker loop iterates zero times over the extended
    # set and reports nothing.  A gate that permits an exception must confirm
    # the exception is actually carrying what it was granted for.
    present_extended = {c.column for c in char_cols} & CHAR_EXTENDED_COLUMNS
    if not present_extended:
        failures.append(Failure(
            check_id="CHAR-01",
            description=(
                f"'{CHAR_TABLE}' exists but carries none of the §H extended "
                f"columns. Either it is vestigial and should be dropped, or the "
                f"columns were renamed out from under this gate"
            ),
            location=CHAR_TABLE,
        ))

    # Nothing beyond the enumerated extended set and the structural columns may
    # live in the exempted table — the exemption covers a list, not a location.
    for col in char_cols:
        if col.column in CHAR_EXTENDED_COLUMNS or col.column in CHAR_STRUCTURAL_COLUMNS:
            continue
        failures.append(Failure(
            check_id="CHAR-01",
            description=(
                f"unenumerated column '{col.column}' in '{CHAR_TABLE}'. The §H "
                f"exemption covers a fixed list of columns, not the table as a "
                f"whole; add it to CHAR_EXTENDED_COLUMNS only with a §H revision"
            ),
            location=f"{CHAR_TABLE}.{col.column}:{col.line_no}",
        ))

    return failures


def characterisation_exempt_columns(
    sql: str, columns: list[ColumnDef]
) -> set[tuple[str, str]]:
    """
    The (table, column) pairs ACCEL-01/ACCEL-02 skip — DERIVED, not declared.

    Returns the empty set whenever CHAR-01 found anything at all.  That is what
    makes the exception self-revoking: weaken a marker, close the window, or
    rename a firmware constant, and this returns nothing in the same run, so the
    impact_* columns are ACCEL-01 violations again with no separate step needed
    to withdraw the permission.
    """
    if check_characterisation_window(sql, columns):
        return set()
    return {
        (CHAR_TABLE, c.column)
        for c in columns
        if c.table == CHAR_TABLE and c.column in CHAR_EXTENDED_COLUMNS
    }


def check_channel_totals_window(sql: str, columns: list[ColumnDef]) -> list[Failure]:
    """
    CHAN-01 — the per-channel totals' table is bounded and consented
    (REQ-SHDR-13; NP-FW-NVRAM-001 D-39, OI-NVRAM-30).

      * No table      → PASS: nothing to permit, and DOSE-01 stands unqualified.
      * Table present → the firmware window open, every marker with its CHECK,
                        the exempt column present, module_ref length-checked,
                        and no column outside the list.
    """
    failures: list[Failure] = []
    chan_cols = [c for c in columns if c.table == CHAN_TABLE]
    if not chan_cols:
        return failures

    consts, reason = parse_firmware_constants()
    if consts is None:
        return [Failure(
            check_id="CHAN-01",
            description=(
                f"{CHAN_TABLE} exists but the characterisation build gate could "
                f"not be read: {reason}. The on-time column may not outlive a "
                f"window no firmware build declares open"
            ),
            location=str(FIRMWARE_ACCEL_HEADER),
        )]

    if consts["window_enabled"] == 0:
        failures.append(Failure(
            check_id="CHAN-01",
            description=(
                f"the characterisation window is CLOSED "
                f"(NP_ACCEL_CHAR_WINDOW_ENABLED is 0) but '{CHAN_TABLE}' is "
                f"still in the schema. The per-channel totals flow only within "
                f"the window until the §7.4 gate rules (D-39); the table goes "
                f"with the window"
            ),
            location=CHAN_TABLE,
        ))

    by_name = {c.column: c for c in chan_cols}
    for name, check_tpl, why in CHAN_MARKERS:
        col = by_name.get(name)
        if col is None:
            failures.append(Failure(
                check_id="CHAN-01",
                description=f"'{CHAN_TABLE}' is missing required marker '{name}' — {why}",
                location=CHAN_TABLE,
            ))
            continue
        if "NOT NULL" not in col.raw_line.upper():
            failures.append(Failure(
                check_id="CHAN-01",
                description=f"marker '{name}' is not NOT NULL — {why}",
                location=f"{CHAN_TABLE}.{name}:{col.line_no}",
            ))
        pattern = check_tpl.format(programme_id=consts["programme_id"], budget=consts["budget"])
        if not re.search(pattern, col.raw_line, re.IGNORECASE):
            failures.append(Failure(
                check_id="CHAN-01",
                description=(
                    f"marker '{name}' lacks the required CHECK agreeing with the "
                    f"firmware (programme_id={consts['programme_id']}) — {why}"
                ),
                location=f"{CHAN_TABLE}.{name}:{col.line_no}",
            ))

    if not ({c.column for c in chan_cols} & CHAN_EXEMPT_COLUMNS):
        failures.append(Failure(
            check_id="CHAN-01",
            description=(
                f"'{CHAN_TABLE}' exists but carries no "
                f"{sorted(CHAN_EXEMPT_COLUMNS)}. Either it is vestigial, or the "
                f"on-time column was renamed out from under DOSE-01"
            ),
            location=CHAN_TABLE,
        ))

    ref = by_name.get("module_ref")
    if ref is not None and not (
        ref.col_type.upper().startswith("BYTEA") and CHAN_MODULE_REF_CHECK.search(ref.raw_line)
    ):
        failures.append(Failure(
            check_id="CHAN-01",
            description=(
                "module_ref must be BYTEA with CHECK (octet_length(module_ref) = 16): "
                "a tile is named by its fleet-scoped reference (MODID-1), never by "
                "a value that could be its raw UID"
            ),
            location=f"{CHAN_TABLE}.module_ref:{ref.line_no}",
        ))

    for col in chan_cols:
        if col.column in CHAN_CONTENT_COLUMNS or col.column in CHAN_STRUCTURAL_COLUMNS:
            continue
        failures.append(Failure(
            check_id="CHAN-01",
            description=(
                f"unenumerated column '{col.column}' in '{CHAN_TABLE}'. The "
                f"exemption covers a fixed list (NP-FW-NVRAM-001 OI-NVRAM-30); "
                f"a raw module_uid, a renamed on-time or any new field is not on it"
            ),
            location=f"{CHAN_TABLE}.{col.column}:{col.line_no}",
        ))
    return failures


def channel_totals_exempt_columns(
    sql: str, columns: list[ColumnDef]
) -> set[tuple[str, str]]:
    """
    The (table, column) pairs DOSE-01 narrows its on-time patterns for —
    DERIVED from CHAN-01, never declared.  Empty whenever CHAN-01 found
    anything, so a weak marker or a closed window withdraws the exemption in
    the same run.
    """
    if check_channel_totals_window(sql, columns):
        return set()
    return {
        (CHAN_TABLE, c.column)
        for c in columns
        if c.table == CHAN_TABLE and c.column in CHAN_EXEMPT_COLUMNS
    }


def check_prohibited_accel_columns(
    columns: list[ColumnDef], exempt: set[tuple[str, str]] | None = None
) -> list[Failure]:
    exempt = exempt or set()
    failures: list[Failure] = []
    for col in columns:
        if (col.table, col.column) in exempt:
            continue
        for pattern, reason in PROHIBITED_COLUMN_PATTERNS:
            if re.search(pattern, col.column, re.IGNORECASE):
                failures.append(Failure(
                    check_id="ACCEL-01",
                    description=f"Prohibited accelerometer column '{col.column}' ({reason})",
                    location=f"{col.table}.{col.column}:{col.line_no}",
                ))
    return failures


def check_accel_table_numeric_types(
    columns: list[ColumnDef], exempt: set[tuple[str, str]] | None = None
) -> list[Failure]:
    """
    In any table whose name contains 'accel', numeric column types are
    prohibited (would enable encoding raw values even under renamed columns).

    The §H characterisation table's name contains 'accel' and its histogram
    columns are SMALLINT, so it needs this exemption as well as ACCEL-01's — and
    it comes from the same derived set, so both lapse together.
    """
    exempt = exempt or set()
    failures: list[Failure] = []
    for col in columns:
        if "accel" not in col.table:
            continue
        if (col.table, col.column) in exempt:
            continue
        if col.table == CHAR_TABLE and col.column in CHAR_STRUCTURAL_COLUMNS:
            continue
        if col.column in PERMITTED_ACCEL_COLUMNS:
            continue
        # Well-known non-accel columns (identity, ordering counter, retention anchor)
        if col.column in {"id", "gap_index", "warranty_token",
                          "ingest_month", "last_seen_month",
                          "created_at", "updated_at"}:
            continue
        if NUMERIC_TYPE_PATTERN.search(col.col_type):
            failures.append(Failure(
                check_id="ACCEL-02",
                description=(
                    f"Numeric column '{col.column}' ({col.col_type}) in accel table "
                    f"'{col.table}' — only BOOLEAN permitted for accel-derived fields"
                ),
                location=f"{col.table}.{col.column}:{col.line_no}",
            ))
    return failures


def check_permitted_accel_columns_present(columns: list[ColumnDef]) -> list[Failure]:
    """Verify the required boolean accel columns exist in shdr_accel_records."""
    failures: list[Failure] = []
    accel_table_cols = {
        col.column for col in columns if col.table == "shdr_accel_records"
    }
    for required in PERMITTED_ACCEL_COLUMNS:
        if required not in accel_table_cols:
            failures.append(Failure(
                check_id="ACCEL-03",
                description=(
                    f"Required accelerometer column '{required}' missing from "
                    f"shdr_accel_records — per NP-FW-EMMC-002 §G.2"
                ),
                location="shdr_accel_records",
            ))
    return failures


def check_pii_columns(columns: list[ColumnDef]) -> list[Failure]:
    failures: list[Failure] = []
    for col in columns:
        for pattern, reason in PROHIBITED_PII_PATTERNS:
            if re.search(pattern, col.column, re.IGNORECASE):
                failures.append(Failure(
                    check_id="PII-01",
                    description=f"Personal-data column '{col.column}' ({reason}) in SHDR table",
                    location=f"{col.table}.{col.column}:{col.line_no}",
                ))
    return failures


def check_key_material_columns(columns: list[ColumnDef]) -> list[Failure]:
    """No UHDR key-material columns may appear in any SHDR table (Finding 4)."""
    failures: list[Failure] = []
    for col in columns:
        for pattern, reason in PROHIBITED_KEY_MATERIAL_PATTERNS:
            if re.search(pattern, col.column, re.IGNORECASE):
                failures.append(Failure(
                    check_id="KEYMAT-01",
                    description=(
                        f"UHDR key-material column '{col.column}' ({reason}) in SHDR "
                        f"table — the UKMD record is device-local (NP-FW-EMMC-002 §C)"
                    ),
                    location=f"{col.table}.{col.column}:{col.line_no}",
                ))
    return failures


def check_prohibited_time_types(columns: list[ColumnDef]) -> list[Failure]:
    """
    No wall-clock time columns anywhere in SHDR (TIME-01). Ordering is provided
    by integer counters (session_index / gap_index / *_at_* / *_count); retention
    uses a month-granular DATE anchor. A TIMESTAMP/TIMESTAMPTZ/TIME column keyed
    to warranty_token is a per-row docking-time correlator — prohibited per
    NP-FW-EMMC-002 §G and the §5.1 "no timestamps in SHDR" boundary rule.
    DATE (day/month granularity) is permitted.
    """
    failures: list[Failure] = []
    for col in columns:
        ctype = col.col_type.upper()
        for pattern, reason in PROHIBITED_TIME_TYPE_PATTERNS:
            if re.search(pattern, ctype):
                failures.append(Failure(
                    check_id="TIME-01",
                    description=(
                        f"Prohibited time-type column '{col.column}' ({col.col_type}) "
                        f"in '{col.table}' ({reason}) — use a month-granular DATE "
                        f"retention anchor plus an integer counter for ordering"
                    ),
                    location=f"{col.table}.{col.column}:{col.line_no}",
                ))
                break
        else:
            if col.column in CLOCK_NAME_NOT_A_CLOCK:
                continue
            for pattern, reason in PROHIBITED_CLOCK_NAME_PATTERNS:
                if pattern == r"(^|_)date$" and re.match(r"DATE\b", ctype.strip()):
                    continue
                if re.search(pattern, col.column, re.IGNORECASE):
                    failures.append(Failure(
                        check_id="TIME-01",
                        description=(
                            f"Clock-named column '{col.column}' ({col.col_type}) in "
                            f"'{col.table}' ({reason}) — a clock in an integer is "
                            f"still a clock; use an integer counter for ordering"
                        ),
                        location=f"{col.table}.{col.column}:{col.line_no}",
                    ))
                    break
    return failures


def table_bodies(sql: str) -> dict[str, str]:
    """Each CREATE TABLE's body, with `--` comments removed."""
    out: dict[str, str] = {}
    for m in re.finditer(r"^\s*CREATE\s+TABLE\s+(?:IF\s+NOT\s+EXISTS\s+)?(\w+)\s*\((.*?)^\);",
                         sql, re.IGNORECASE | re.MULTILINE | re.DOTALL):
        body = "\n".join(line.split("--", 1)[0] for line in m.group(2).splitlines())
        out[m.group(1)] = body
    return out


def check_no_fleet_wide_order(sql: str, columns: list[ColumnDef]) -> list[Failure]:
    """
    SEQ-01 — no row carries a fleet-wide order (OI-PRIV-53, REQ-SHDR-11 (c)).
    A sequence numbers rows in insert order across every device: within a month
    it orders every docking and groups one docking's rows in every table, and
    any time anchor turns that back into roughly day-level time. Keys are random
    UUIDs (gen_random_uuid()); ordering is per device (session_index, gap_index).
    """
    failures: list[Failure] = []
    code = "\n".join(line.split("--", 1)[0] for line in sql.splitlines())
    for lineno, line in enumerate(code.splitlines(), 1):
        for pattern, reason in PROHIBITED_SEQUENCE_PATTERNS:
            if re.search(pattern, line, re.IGNORECASE):
                failures.append(Failure(
                    check_id="SEQ-01",
                    description=(
                        f"{reason} — `{line.strip()}`; use "
                        f"`UUID PRIMARY KEY DEFAULT gen_random_uuid()` and order "
                        f"rows by a per-device counter"
                    ),
                    location=f"schema:{lineno}",
                ))
                break
    for col in columns:
        if col.col_type.strip().upper().startswith("UUID"):
            m = re.search(r"\bDEFAULT\s+([\w.]+)\s*\(", col.raw_line, re.IGNORECASE)
            if m and m.group(1).lower() != "gen_random_uuid":
                failures.append(Failure(
                    check_id="SEQ-01",
                    description=(
                        f"UUID column '{col.column}' in '{col.table}' defaults to "
                        f"{m.group(1)}(); only gen_random_uuid() (version 4, no "
                        f"time and no order) is allowed"
                    ),
                    location=f"{col.table}.{col.column}:{col.line_no}",
                ))
    return failures


def check_month_anchor_constraints(sql: str, columns: list[ColumnDef]) -> list[Failure]:
    """
    TIME-02 — every DATE column carries CHECK (col = DATE_TRUNC('month',
    col)::date) in its own table (OI-PRIV-52, OI-PRIV-58, REQ-SHDR-11 (b)). The DEFAULT DATE_TRUNC('month', NOW())::date that each
    anchor also has applies only when an insert omits the column; an ingest
    that writes CURRENT_DATE would otherwise store the docking day.
    """
    failures: list[Failure] = []
    bodies = table_bodies(sql)
    for col in columns:
        if not re.match(r"DATE\b", col.col_type.strip(), re.IGNORECASE):
            continue
        check = MONTH_CHECK_TEMPLATE.format(col=re.escape(col.column))
        if not re.search(check, bodies.get(col.table, ""), re.IGNORECASE):
            failures.append(Failure(
                check_id="TIME-02",
                description=(
                    f"DATE column '{col.column}' in '{col.table}' is not constrained "
                    f"to the first of a month — add CONSTRAINT ck_{col.table}_month "
                    f"CHECK ({col.column} = DATE_TRUNC('month', {col.column})::date); "
                    f"a DEFAULT applies only when the insert omits the column"
                ),
                location=f"{col.table}.{col.column}:{col.line_no}",
            ))
    return failures


def check_prohibited_zone_columns(columns: list[ColumnDef]) -> list[Failure]:
    """ZONE-01 — the retired fixed five-zone addressing must not reappear."""
    failures: list[Failure] = []
    for col in columns:
        for pattern, reason in PROHIBITED_ZONE_COLUMN_PATTERNS:
            if re.search(pattern, col.column, re.IGNORECASE):
                failures.append(Failure(
                    check_id="ZONE-01",
                    description=(
                        f"Retired fixed-zone column '{col.column}' in '{col.table}' "
                        f"({reason}) — zones are authored socket sets in "
                        f"00-zones.npps and are re-cut without a hardware change"
                    ),
                    location=f"{col.table}.{col.column}:{col.line_no}",
                ))
                break
    return failures


def check_prohibited_dose_columns(
    columns: list[ColumnDef], exempt: set[tuple[str, str]] | None = None
) -> list[Failure]:
    """DOSE-01 — no per-position dose / energy / irradiance / duty in SHDR.

    `exempt` is CHAN-01's derived set (channel_totals_exempt_columns()).  An
    exempt (table, column) skips ONLY the on-time patterns in
    CHAN_EXEMPTIBLE_DOSE_PATTERNS; every other pattern still applies to it, so
    no exemption can ever admit a dose, energy, irradiance or duty column.
    """
    exempt = exempt or set()
    failures: list[Failure] = []
    for col in columns:
        is_exempt = (col.table, col.column) in exempt
        for pattern, reason in PROHIBITED_DOSE_COLUMN_PATTERNS:
            if is_exempt and pattern in CHAN_EXEMPTIBLE_DOSE_PATTERNS:
                continue
            if re.search(pattern, col.column, re.IGNORECASE):
                failures.append(Failure(
                    check_id="DOSE-01",
                    description=(
                        f"Delivered-energy column '{col.column}' in '{col.table}' "
                        f"({reason}) — at 80-socket resolution a per-position dose "
                        f"or duty figure reconstructs treatment geography"
                    ),
                    location=f"{col.table}.{col.column}:{col.line_no}",
                ))
                break
    return failures


def check_socket_number_domain(columns: list[ColumnDef]) -> list[Failure]:
    """
    SOCKET-01 — every socket_number column is CHECK-constrained to 1..128.

    Asserted on the parsed column's own DDL line, not by grepping the file: the
    Rev D comment blocks talk about socket numbering at length, and a file-wide
    grep for "BETWEEN 1 AND 128" would be satisfied by that prose while the
    actual column carried no constraint at all.
    """
    failures: list[Failure] = []
    for col in columns:
        if not col.column.endswith(SOCKET_COLUMN_SUFFIX):
            continue
        if "SMALLINT" not in col.col_type.upper():
            failures.append(Failure(
                check_id="SOCKET-01",
                description=(
                    f"socket column '{col.column}' in '{col.table}' is "
                    f"'{col.col_type}' — must be SMALLINT"
                ),
                location=f"{col.table}.{col.column}:{col.line_no}",
            ))
        if not SOCKET_CHECK_RE.search(col.raw_line):
            failures.append(Failure(
                check_id="SOCKET-01",
                description=(
                    f"socket column '{col.column}' in '{col.table}' lacks a "
                    f"CHECK (... BETWEEN 1 AND 128) — socket numbers are 1-based "
                    f"(NUMBER-1); socket 0 does not exist and a 0 lower bound "
                    f"means a firmware 0-based socket_id leaked past its boundary"
                ),
                location=f"{col.table}.{col.column}:{col.line_no}",
            ))
    return failures


def check_module_ref_columns(columns: list[ColumnDef]) -> list[Failure]:
    """
    MODREF-01 — no module_uid column anywhere, and every module_ref is BYTEA,
    length-checked to 16 (REQ-SHDR-24 (d); OI-PRIV-82 Q5 A).

    A raw UID seen in two helmets' rows joins them, so a claim on one helmet
    would reach another household's history through a tile, and a T1 tile
    carried to a T2 would say its owner moved to a medical device.
    """
    failures: list[Failure] = []
    for col in columns:
        if col.column == MODULE_UID_COLUMN:
            failures.append(Failure(
                check_id="MODREF-01",
                description=(
                    f"raw module_uid in '{col.table}' — the fleet holds module_ref, "
                    f"a per-helmet keyed hash, never the UID (OI-PRIV-82 Q5 A)"
                ),
                location=f"{col.table}.{col.column}:{col.line_no}",
            ))
            continue
        if col.column != MODULE_REF_COLUMN:
            continue
        if "BYTEA" not in col.col_type.upper():
            failures.append(Failure(
                check_id="MODREF-01",
                description=f"module_ref in '{col.table}' is '{col.col_type}' — must be BYTEA",
                location=f"{col.table}.{col.column}:{col.line_no}",
            ))
        if not MODULE_REF_LEN_CHECK_RE.search(col.raw_line):
            failures.append(Failure(
                check_id="MODREF-01",
                description=(
                    f"module_ref in '{col.table}' lacks a CHECK on "
                    f"octet_length(module_ref) = 16 — an off-length ref aliases "
                    f"one module onto another's row"
                ),
                location=f"{col.table}.{col.column}:{col.line_no}",
            ))
    return failures


def check_module_life_partition(sql: str) -> list[Failure]:
    """
    LIFE-01 — module_life is one row per (device, module_ref), and never keyed
    on module_ref alone (Rev I).

    module_ref is incomparable across helmets, so a row keyed on it alone could
    only collide by accident; keying per device keeps every row single-writer.
    The grow-only trigger of Rev D went with the accumulators it guarded (the
    module's session and mating-cycle counts, removed under OI-PRIV-82 Q4).

    Checked against the parsed DDL text of the table, not by grepping the file,
    so prose that names a constraint cannot stand in for it.
    """
    failures: list[Failure] = []
    m = re.search(r"CREATE\s+TABLE\s+module_life\s*\((.*?)\n\);", sql,
                  re.IGNORECASE | re.DOTALL)
    if not m:
        return [Failure(
            check_id="LIFE-01",
            description="module_life table not found — per-module condition is the point of the module layer",
            location="shdr_fleet_schema.sql",
        )]
    body = re.sub(r"--.*$", "", m.group(1), flags=re.MULTILINE)
    if not re.search(r"UNIQUE\s*\(\s*warranty_token\s*,\s*module_ref\s*\)", body, re.IGNORECASE):
        failures.append(Failure(
            check_id="LIFE-01",
            description="module_life lacks UNIQUE (warranty_token, module_ref) — one row per device and module",
            location="module_life",
        ))
    if re.search(r"UNIQUE\s*\(\s*module_ref\s*\)", body, re.IGNORECASE):
        failures.append(Failure(
            check_id="LIFE-01",
            description="module_life is keyed UNIQUE (module_ref) alone — key it per device",
            location="module_life",
        ))
    return failures


# ---------------------------------------------------------------------------
# Rev I (2026-12-25) — the OI-PRIV-82 field rulings (REQ-SHDR-24)
# ---------------------------------------------------------------------------

# The window's tables keep what the general tables may not: per-gap rows, exact
# counts, their own month (OI-PRIV-82 Q4a A, Q7 A). Everything else is general.
WINDOW_TABLES: frozenset[str] = frozenset({CHAR_TABLE, CHAN_TABLE})

# SHAPE-01 (REQ-SHDR-24 (a)): no per-session or per-event table. Tables the
# rulings removed are named, so they cannot come back under the same name; any
# ordinal of sessions, gaps, power cycles, placements or advice is refused in
# a general table; and every general table but devices is UNIQUE on a key that
# starts with warranty_token, so the batch writer keeps one row per key.
SHAPE_RETIRED_TABLES: frozenset[str] = frozenset({
    "module_placement_events",
    "module_rotation_advice",
    "socket_part_type_wear",
    "consumable_counts",
    "accessory_auth_log",
})
SHAPE_ORDINAL_RE = re.compile(
    r"(^|_)session_index$|^session_at_|(^|_)gap_index$|(^|_)placement_index$|"
    r"(^|_)power_cycle_index$|(^|_)advice_index$",
    re.IGNORECASE,
)
# NULLS NOT DISTINCT (PostgreSQL 15) makes a key with optional columns, as predictions has, one row per key.
TABLE_UNIQUE_KEY_RE = re.compile(r"UNIQUE\s*(?:NULLS\s+NOT\s+DISTINCT\s*)?\(\s*warranty_token\b", re.IGNORECASE)

# MONTH-01 (REQ-SHDR-24 (b)): devices.last_seen_month is the only month anchor
# of the general tables (OI-PRIV-82 Q3 A).
MONTH_ANCHOR_RE = re.compile(r"_month$", re.IGNORECASE)
MONTH_ANCHOR_ALLOWED: frozenset[tuple[str, str]] = frozenset({("devices", "last_seen_month")})

# COUNT-01 (REQ-SHDR-24 (c)): no count of use in a general table (OI-PRIV-82 Q4
# A). The pattern is the shape every count of use in this schema has had. Since
# schema Rev J none is tolerated: uploads are ordered by devices.record_seq, a
# content-change sequence (OI-PRIV-123 (1)), not by devices.session_count and
# usb_c_insertion_count as before. factory_reset_count is about changes of
# hands, not use (OI-PRIV-82 §5.1, kept).
COUNT_OF_USE_RE = re.compile(
    r"_count$|_sessions$|_uses$|_cycles_observed$|^mate_cycles$|"
    r"_sessions_present$|_sessions_used$|_seconds_present$|_seconds_used$",
    re.IGNORECASE,
)
COUNT_ALLOWED: frozenset[tuple[str, str]] = frozenset({
    ("devices", "factory_reset_count"),
})


def check_latest_state_shape(sql: str, columns: list[ColumnDef]) -> list[Failure]:
    """SHAPE-01 — every general table is latest state (REQ-SHDR-24 (a))."""
    failures: list[Failure] = []
    tables = sorted({c.table for c in columns})
    bodies = table_bodies(sql)
    for table in tables:
        if table in WINDOW_TABLES:
            continue
        if table in SHAPE_RETIRED_TABLES:
            failures.append(Failure(
                check_id="SHAPE-01",
                description=f"'{table}' is back — removed in schema Rev I under OI-PRIV-82 (Q2, Q4, DOSE-01)",
                location=table,
            ))
            continue
        for col in columns:
            if col.table == table and SHAPE_ORDINAL_RE.search(col.column):
                failures.append(Failure(
                    check_id="SHAPE-01",
                    description=(
                        f"{table}.{col.column} orders rows by sessions or events — the "
                        f"general tables are latest state (OI-PRIV-82 Q2 A)"
                    ),
                    location=f"{table}.{col.column}:{col.line_no}",
                ))
        if table != "devices":
            body = re.sub(r"--.*$", "", bodies.get(table, ""), flags=re.MULTILINE)
            if not TABLE_UNIQUE_KEY_RE.search(body):
                failures.append(Failure(
                    check_id="SHAPE-01",
                    description=(
                        f"'{table}' has no UNIQUE key starting with warranty_token — "
                        f"without one, rows accumulate as a log"
                    ),
                    location=table,
                ))
    return failures


def check_single_month_anchor(columns: list[ColumnDef]) -> list[Failure]:
    """MONTH-01 — only devices.last_seen_month among the general tables (REQ-SHDR-24 (b))."""
    return [
        Failure(
            check_id="MONTH-01",
            description=(
                f"{col.table}.{col.column} is a month anchor in a general table — only "
                f"devices.last_seen_month stays (OI-PRIV-82 Q3 A)"
            ),
            location=f"{col.table}.{col.column}:{col.line_no}",
        )
        for col in columns
        if col.table not in WINDOW_TABLES
        and MONTH_ANCHOR_RE.search(col.column)
        and col.col_type.strip().upper().startswith("DATE")
        and (col.table, col.column) not in MONTH_ANCHOR_ALLOWED
    ]


CWIN_MARKERS: list[tuple[str, str, str]] = [m for m in CHAR_MARKERS if m[0] != "char_record_seq"]


def check_window_count_tables(sql: str, columns: list[ColumnDef]) -> list[Failure]:
    """
    CWIN-01 — the window's exact counts are bounded and consented (REQ-SHDR-25;
    OI-PRIV-82 Q4a A, Q7 A; the pattern of CHAN-01, REQ-SHDR-13).

      * No table      → PASS: nothing to permit, and COUNT-01 stands unqualified.
      * Table present → the firmware window open; every marker NOT NULL with its
                        CHECK agreeing with the firmware; UNIQUE on
                        (warranty_token, key); at least one count; and no column
                        outside the table's fixed list.
    """
    failures: list[Failure] = []
    present = sorted({c.table for c in columns if c.table in CWIN_TABLES})
    if not present:
        return failures
    consts, reason = parse_firmware_constants()
    if consts is None:
        return [Failure(
            check_id="CWIN-01",
            description=(
                f"{present} exist but the characterisation build gate could not be "
                f"read: {reason}. Exact counts may not outlive a window no firmware "
                f"build declares open"
            ),
            location=str(FIRMWARE_ACCEL_HEADER),
        )]
    bodies = table_bodies(sql)
    for table in present:
        key, content = CWIN_TABLES[table]
        cols = [c for c in columns if c.table == table]
        by_name = {c.column: c for c in cols}
        if consts["window_enabled"] == 0:
            failures.append(Failure(
                check_id="CWIN-01",
                description=(
                    f"the characterisation window is CLOSED (NP_ACCEL_CHAR_WINDOW_ENABLED "
                    f"is 0) but '{table}' is still in the schema. Exact counts reach the "
                    f"fleet only within the window (OI-PRIV-82 Q4a A); the table goes with it"
                ),
                location=table,
            ))
        for name, check_tpl, why in CWIN_MARKERS:
            col = by_name.get(name)
            if col is None:
                failures.append(Failure(
                    check_id="CWIN-01",
                    description=f"'{table}' is missing required marker '{name}' — {why}",
                    location=table,
                ))
                continue
            pattern = check_tpl.format(programme_id=consts["programme_id"], budget=consts["budget"])
            if "NOT NULL" not in col.raw_line.upper() or not re.search(pattern, col.raw_line, re.IGNORECASE):
                failures.append(Failure(
                    check_id="CWIN-01",
                    description=(
                        f"marker '{table}.{name}' must be NOT NULL with the CHECK agreeing "
                        f"with the firmware (programme_id={consts['programme_id']}) — {why}"
                    ),
                    location=f"{table}.{name}:{col.line_no}",
                ))
        body = re.sub(r"--.*$", "", bodies.get(table, ""), flags=re.MULTILINE)
        want = r"UNIQUE\s*\(\s*warranty_token" + "".join(rf"\s*,\s*{k}" for k in key) + r"\s*\)"
        if not re.search(want, body, re.IGNORECASE):
            failures.append(Failure(
                check_id="CWIN-01",
                description=(
                    f"'{table}' lacks UNIQUE (warranty_token{''.join(', ' + k for k in key)}) — "
                    f"the window's counts are latest state, one row per key"
                ),
                location=table,
            ))
        if not (set(by_name) & content):
            failures.append(Failure(
                check_id="CWIN-01",
                description=f"'{table}' carries none of its counts {sorted(content)}: vestigial, or renamed",
                location=table,
            ))
        allowed = content | set(key) | {"id", "warranty_token"} | {m[0] for m in CWIN_MARKERS}
        for col in cols:
            if col.column not in allowed:
                failures.append(Failure(
                    check_id="CWIN-01",
                    description=(
                        f"unenumerated column '{col.column}' in '{table}'. The exemption "
                        f"from COUNT-01 covers a fixed list (REQ-SHDR-25); a month, an "
                        f"ordinal, a raw UID or any new field is not on it"
                    ),
                    location=f"{table}.{col.column}:{col.line_no}",
                ))
    return failures


def window_count_exempt_tables(sql: str, columns: list[ColumnDef]) -> frozenset[str]:
    """
    The tables COUNT-01 skips — DERIVED from CWIN-01, never declared. Empty
    whenever CWIN-01 found anything, so a weak marker, a stray column or a
    closed window turns every count in them back into a COUNT-01 violation in
    the same run.
    """
    if check_window_count_tables(sql, columns):
        return frozenset()
    return frozenset(c.table for c in columns if c.table in CWIN_TABLES)


def check_no_count_of_use(
    columns: list[ColumnDef], exempt_tables: frozenset[str] = frozenset()
) -> list[Failure]:
    """COUNT-01 — no count of use in a general table (REQ-SHDR-24 (c)).

    exempt_tables is window_count_exempt_tables()'s verdict, never a constant."""
    return [
        Failure(
            check_id="COUNT-01",
            description=(
                f"{col.table}.{col.column} is a count of use — coarsened on the helmet, or "
                f"exact only in a window table (OI-PRIV-82 Q4 A, Q4a A)"
            ),
            location=f"{col.table}.{col.column}:{col.line_no}",
        )
        for col in columns
        if col.table not in WINDOW_TABLES
        and col.table not in exempt_tables
        and COUNT_OF_USE_RE.search(col.column)
        and (col.table, col.column) not in COUNT_ALLOWED
    ]


# ---------------------------------------------------------------------------
# PRED-01 (REQ-SHDR-26, schema Rev K): the predictions table and its claims view
# ---------------------------------------------------------------------------

PRED_TABLE = "predictions"
PRED_VIEW = "predictions_for_claims"
PRED_COLUMNS: frozenset[str] = frozenset({
    "id", "warranty_token", "part_kind", "part_type", "socket_number", "accessory_slot", "module_ref",
    "fault_type", "model_version",
})
# Where on the helmet: read by the return to the helmet, never by a claim's handling (P1 B).
PRED_LOCATION_COLUMNS: frozenset[str] = frozenset({"socket_number", "accessory_slot", "module_ref"})
PRED_VIEW_COLUMNS: tuple[str, ...] = ("warranty_token", "part_kind", "part_type", "fault_type", "model_version")


def check_predictions(sql: str, columns: list[ColumnDef]) -> list[Failure]:
    """
    PRED-01 — predictions hold no horizon and no location a claim can read
    (REQ-SHDR-26; OI-PRIV-82 Q8 A; the user's P1 B and P2 A of 2026-12-26).

      * The table's columns are exactly the list: no date, time to failure,
        count or other field (a horizon is a use rate in another form).
      * It is the schema's last table, so no upload record can number it.
      * The claims view exists and selects exactly the view list from it:
        no socket, slot or module key.
    """
    failures: list[Failure] = []
    cols = [c for c in columns if c.table == PRED_TABLE]
    if not cols:
        return [Failure(check_id="PRED-01", description=f"'{PRED_TABLE}' not found", location="shdr_fleet_schema.sql")]
    for c in cols:
        if c.column not in PRED_COLUMNS:
            failures.append(Failure(
                check_id="PRED-01",
                description=(
                    f"unenumerated column '{c.column}' in '{PRED_TABLE}': a prediction is the part, the "
                    f"fault and the model, with no horizon, date or count (OI-PRIV-82 Q8 A; P2 A)"
                ),
                location=f"{PRED_TABLE}.{c.column}:{c.line_no}",
            ))
    tables_in_order = re.findall(r"^CREATE\s+TABLE\s+(\w+)", re.sub(r"--.*$", "", sql, flags=re.MULTILINE),
                                 re.IGNORECASE | re.MULTILINE)
    if tables_in_order and tables_in_order[-1] != PRED_TABLE:
        failures.append(Failure(
            check_id="PRED-01",
            description=(
                f"'{PRED_TABLE}' is not the schema's last table (last is '{tables_in_order[-1]}'): the record "
                f"numbers tables in this file's order, so a table after it would give it a number an upload can name"
            ),
            location=PRED_TABLE,
        ))
    m = re.search(rf"CREATE\s+VIEW\s+{PRED_VIEW}\s+AS\s+SELECT\s+(.*?)\s+FROM\s+(\w+)\s*;",
                  re.sub(r"--.*$", "", sql, flags=re.MULTILINE), re.IGNORECASE | re.DOTALL)
    if not m:
        failures.append(Failure(
            check_id="PRED-01",
            description=f"the claims view '{PRED_VIEW}' is missing, or is not one SELECT of columns FROM a table",
            location=PRED_VIEW,
        ))
    else:
        selected = tuple(x.strip().lower() for x in m.group(1).split(","))
        if m.group(2).lower() != PRED_TABLE or selected != PRED_VIEW_COLUMNS:
            leaked = sorted(set(selected) & PRED_LOCATION_COLUMNS)
            failures.append(Failure(
                check_id="PRED-01",
                description=(
                    f"'{PRED_VIEW}' selects {list(selected)} from '{m.group(2)}'; it must select exactly "
                    f"{list(PRED_VIEW_COLUMNS)} from '{PRED_TABLE}'"
                    + (f" — {leaked} is where on the helmet, which a claim never reads (P1 B)" if leaked else "")
                ),
                location=PRED_VIEW,
            ))
    return failures


# ---------------------------------------------------------------------------
# Rev H (2026-12-25) — rulings the schema predated (OI-PRIV-82 brief §6)
# ---------------------------------------------------------------------------

# LATTICE-01: no SHDR row written from session data carries a lattice socket
# (REQ-FWHUB-48; the principal's socket-lattice rulings of 2026-09-27, F1, F7,
# F9). At 80-socket resolution a value that exists only for the sockets a
# session lit is the treatment montage. The two Rev D tables that held such
# rows are named, so they cannot come back under the same name, and any table
# that pairs a socket column with a per-session counter is refused whatever it
# is called. A per-session counter is an ordinal of sessions (session_index,
# module_session_index, session_at_*), not a lifetime count of them.
LATTICE_RETIRED_TABLES: frozenset[str] = frozenset({
    "pbm_module_telemetry",
    "module_thermal_telemetry",
})
SOCKET_COLUMN_RE = re.compile(r"(^|_)socket_number$", re.IGNORECASE)
SESSION_ORDINAL_RE = re.compile(r"(^|_)session_index$|^session_at_", re.IGNORECASE)

# AUTH-01: the accessory authentication record holds slot, module type and
# pass/fail, and no session count (REQ-NASAL-16 (a)). The intranasal probe is
# inserted once per intranasal session, so any per-row session or ordering
# counter is a timeline of that modality. Refused by name shape: a session
# anything, or an *_index / *_seq / *_at_* ordinal.
AUTH_TABLE = "accessory_port_auth"   # Rev I; accessory_auth_log in Rev H
AUTH_COUNTER_RE = re.compile(r"session|(^|_)index$|(^|_)seq$|_at_", re.IGNORECASE)


def check_no_session_lattice_rows(columns: list[ColumnDef]) -> list[Failure]:
    """LATTICE-01 — no per-session, per-socket table (REQ-FWHUB-48)."""
    failures: list[Failure] = []
    by_table: dict[str, list[ColumnDef]] = {}
    for col in columns:
        by_table.setdefault(col.table, []).append(col)
    for table, cols in by_table.items():
        if table in LATTICE_RETIRED_TABLES:
            failures.append(Failure(
                check_id="LATTICE-01",
                description=(
                    f"'{table}' is back — removed in schema Rev H: its per-session, "
                    f"per-socket rows are UHDR or never stored (F1, F7, F9; REQ-FWHUB-48)"
                ),
                location=table,
            ))
            continue
        sockets = [c for c in cols if SOCKET_COLUMN_RE.search(c.column)]
        ordinals = [c for c in cols if SESSION_ORDINAL_RE.search(c.column)]
        if sockets and ordinals:
            failures.append(Failure(
                check_id="LATTICE-01",
                description=(
                    f"'{table}' pairs a socket ({sockets[0].column}) with a per-session "
                    f"counter ({ordinals[0].column}) — a row per session per socket "
                    f"reconstructs the montage (REQ-FWHUB-48)"
                ),
                location=f"{table}.{ordinals[0].column}:{ordinals[0].line_no}",
            ))
    return failures


def check_accessory_auth_has_no_counter(columns: list[ColumnDef]) -> list[Failure]:
    """AUTH-01 — accessory_auth_log carries no session or ordering counter (REQ-NASAL-16 (a))."""
    return [
        Failure(
            check_id="AUTH-01",
            description=(
                f"{AUTH_TABLE}.{col.column} is a session or ordering counter — the "
                f"authentication record is slot, type and pass/fail only (REQ-NASAL-16)"
            ),
            location=f"{col.table}.{col.column}:{col.line_no}",
        )
        for col in columns
        if col.table == AUTH_TABLE and AUTH_COUNTER_RE.search(col.column)
    ]


def check_cross_db_references(sql: str) -> list[Failure]:
    """Detect any reference to warranty registration DB table names."""
    failures: list[Failure] = []
    for line_no, line in enumerate(sql.splitlines(), start=1):
        stripped = line.strip()
        if stripped.startswith("--"):
            continue
        for pattern, reason in PROHIBITED_CROSS_DB_PATTERNS:
            if re.search(pattern, stripped, re.IGNORECASE):
                failures.append(Failure(
                    check_id="NOJOIN-01",
                    description=f"Cross-DB reference: {reason}",
                    location=f"line:{line_no}",
                ))
    return failures


def check_warranty_token_type(columns: list[ColumnDef]) -> list[Failure]:
    """Warranty token must be BYTEA (opaque binary) in all tables."""
    failures: list[Failure] = []
    for col in columns:
        if col.column == "warranty_token":
            if "BYTEA" not in col.col_type.upper():
                failures.append(Failure(
                    check_id="TOKEN-01",
                    description=(
                        f"warranty_token in '{col.table}' is '{col.col_type}' — "
                        f"must be BYTEA (opaque 32-byte binary per NP-FW-EMMC-002 §A.2)"
                    ),
                    location=f"{col.table}.{col.column}:{col.line_no}",
                ))
    return failures


# ---------------------------------------------------------------------------
# Runner
# ---------------------------------------------------------------------------

@dataclass
class CheckResult:
    passed: list[str] = field(default_factory=list)
    failures: list[Failure] = field(default_factory=list)
    # What the parser actually saw. Printed on both the PASS and FAIL paths so a
    # result can never be read without the population it was computed over.
    scanned: dict[str, int] = field(default_factory=dict)


def check_parse_not_vacuous(columns: list[ColumnDef]) -> list[Failure]:
    """
    VACUITY-01 — the parser must actually be seeing the schema.

    Most checks here are negative: they pass when nothing prohibited is found,
    iterating the parsed column list to do it. An empty list satisfies all of
    them. That is precisely how TOKEN-01 in this file passed vacuously until
    #118 — skip_re had one unanchored alternation branch and the call site used
    re.search(), so every column with an inline REFERENCES modifier was dropped.

    ci/test_shdr_schema_selftest.py already asserts the accel population is
    non-empty. This puts the same guard in the gate itself, so it holds on every
    run rather than only where the self-test happens to look.
    """
    if columns:
        return []
    return [Failure(
        check_id="VACUITY-01",
        description=(
            "parse_columns() returned 0 columns — every column-iterating check "
            "in this gate is passing over nothing"
        ),
        location="shdr_fleet_schema.sql:parse_columns",
    )]


def run_all_checks(sql: str, verbose: bool = False) -> CheckResult:
    result = CheckResult()
    columns = parse_columns(sql)

    def run(name: str, fn, *args) -> None:
        found = fn(*args)
        if found:
            result.failures.extend(found)
            if verbose:
                print(f"  FAIL  {name}: {len(found)} violation(s)")
        else:
            result.passed.append(name)
            if verbose:
                print(f"  PASS  {name}")

    # CHAR-01 runs FIRST because ACCEL-01/ACCEL-02 consume its verdict.  The
    # exemption is the output of the check, not a constant beside it — so a
    # CHAR-01 failure withdraws the permission in the same run.
    exempt = characterisation_exempt_columns(sql, columns)
    # CHAN-01's verdict is DOSE-01's exemption, the same way.
    chan_exempt = channel_totals_exempt_columns(sql, columns)

    run("CHAR-01: §H characterisation window is bounded and consented",
        check_characterisation_window, sql, columns)
    run("CHAN-01: per-channel totals only inside the characterisation window",
        check_channel_totals_window, sql, columns)
    run("ACCEL-01: no prohibited accelerometer columns",
        check_prohibited_accel_columns, columns, exempt)
    run("ACCEL-02: no numeric types in accel tables",
        check_accel_table_numeric_types, columns, exempt)
    run("ACCEL-03: required boolean accel columns present",
        check_permitted_accel_columns_present, columns)
    run("PII-01:   no personal-data columns",
        check_pii_columns, columns)
    run("KEYMAT-01: no UHDR key-material columns",
        check_key_material_columns, columns)
    run("TIME-01:  no wall-clock timestamp columns",
        check_prohibited_time_types, columns)
    run("TIME-02:  every date is month-granular by CHECK",
        check_month_anchor_constraints, sql, columns)
    run("SEQ-01:   no fleet-wide order (no sequence, no time-ordered key)",
        check_no_fleet_wide_order, sql, columns)
    run("NOJOIN-01: no cross-DB table references",
        check_cross_db_references, sql)
    run("TOKEN-01: warranty_token is BYTEA",
        check_warranty_token_type, columns)
    run("ZONE-01:  no retired fixed-zone columns",
        check_prohibited_zone_columns, columns)
    run("DOSE-01:  no per-position dose/energy/duty columns",
        check_prohibited_dose_columns, columns, chan_exempt)
    run("SOCKET-01: socket_number is SMALLINT CHECK 1..128",
        check_socket_number_domain, columns)
    run("MODREF-01: no raw module UID; module_ref is BYTEA, length-checked to 16",
        check_module_ref_columns, columns)
    run("LIFE-01:  module_life keyed per device and module",
        check_module_life_partition, sql)
    run("SHAPE-01: every general table is latest state",
        check_latest_state_shape, sql, columns)
    run("MONTH-01: one month anchor among the general tables",
        check_single_month_anchor, columns)
    run("CWIN-01:  the window's exact counts only inside the characterisation window",
        check_window_count_tables, sql, columns)
    run("COUNT-01: no count of use in a general table",
        check_no_count_of_use, columns, window_count_exempt_tables(sql, columns))
    run("PRED-01:  predictions hold no horizon, and claims read no location",
        check_predictions, sql, columns)
    run("LATTICE-01: no per-session, per-socket table",
        check_no_session_lattice_rows, columns)
    run("AUTH-01:  accessory authentication carries no counter",
        check_accessory_auth_has_no_counter, columns)
    run("VACUITY-01: parser sees the schema",
        check_parse_not_vacuous, columns)

    result.scanned = {
        "columns": len(columns),
        "tables": len({c.table for c in columns}),
    }
    return result


def _scanned_line(result: CheckResult) -> str:
    """The machine-readable population line. `scanned: <int>` leading the line is
    the contract scripts/check-gate-coverage.ts probes for — a PASS that names no
    population is the shape #118 shipped in."""
    s = result.scanned
    if not s:
        return "scanned: 0 columns (not recorded)"
    return f"scanned: {s['columns']} column(s) across {s['tables']} table(s)"


def main() -> int:
    parser = argparse.ArgumentParser(description="SHDR schema CI gate (OI-EMMC2-07)")
    parser.add_argument("--schema", type=Path, default=SCHEMA_DEFAULT,
                        help="Path to SHDR fleet DB schema SQL file")
    parser.add_argument("--verbose", "-v", action="store_true",
                        help="Show all check results including PASS")
    args = parser.parse_args()

    if not args.schema.exists():
        print(f"ERROR: Schema file not found: {args.schema}")
        return 1

    sql = args.schema.read_text(encoding="utf-8")

    print(f"NeurOne SHDR Schema CI Gate — OI-EMMC2-07")
    print(f"Schema: {args.schema}")
    print(f"Checks: NP-FW-EMMC-002 Rev 1 §G.3, §G.4, §A.4")
    print()

    if args.verbose:
        print("Running checks:")

    result = run_all_checks(sql, verbose=args.verbose)

    if args.verbose:
        print()

    if result.failures:
        print(f"RESULT: FAIL — {len(result.failures)} violation(s) found")
        print(_scanned_line(result) + "\n")
        for f in result.failures:
            print(f"  [{f.check_id}] {f.description}")
            print(f"         at {f.location}")
        print()
        print("Schema freeze is BLOCKED until all violations are resolved.")
        print("Reference: NP-FW-EMMC-002 Rev 1 §G.5 (OI-EMMC2-07)")
        return 1

    checks_run = len(result.passed)
    print(f"RESULT: PASS — {checks_run} check(s) passed, 0 violations")
    print(_scanned_line(result))
    print()
    print("SHDR fleet DB schema freeze gate is CLEARED.")
    print("OI-EMMC2-07: PASS — this result must be recorded in NP-COORD-001.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
