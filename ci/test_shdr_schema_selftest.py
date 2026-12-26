#!/usr/bin/env python3
"""
Self-test for the SHDR schema CI gate — OI-EMMC2-07
Document: NP-FW-EMMC-002 Rev 1 §G.5

The gate in ci/test_shdr_schema.py asserts that the SHDR fleet DB schema
contains NO raw accelerometer columns (only the two permitted booleans
drop_detected / maintenance_alert). That gate runs against the production
schema and is expected to PASS.

But a PASS from a negative check is only trustworthy if the check actually
has teeth. Two ways it could pass while being broken:

  1. The prohibited-column matcher silently matches nothing (bad regex,
     wrong field, etc.) — every future schema would pass regardless.
  2. The parser stops seeing the accelerometer table (table renamed, DDL
     shape changed, comment-stripping bug) — the check scans zero accel
     columns and passes VACUOUSLY.

This file is the test-of-the-test: it drives the gate's accelerometer
assertion with synthetic BAD schemas and confirms each prohibited raw
column is caught, then confirms the assertion is not vacuous on the real
schema. Pure test code — it imports and exercises the gate's own check
functions; it does not touch the schema.

Runnable two ways:
  python3 ci/test_shdr_schema_selftest.py     # plain runner, exits 0/1
  pytest ci/test_shdr_schema_selftest.py      # pytest discovery (test_*)

CI-Kind: self-test
CI-Covers: ci/test_shdr_schema.py
"""

from __future__ import annotations

import sys
import tempfile
from pathlib import Path

# Import the gate module regardless of the current working directory.
sys.path.insert(0, str(Path(__file__).resolve().parent))

import test_shdr_schema as gate  # noqa: E402
from test_shdr_schema import (  # noqa: E402
    SCHEMA_DEFAULT,
    CHAN_TABLE,
    PROHIBITED_DOSE_COLUMN_PATTERNS,
    CHAN_EXEMPT_COLUMNS,
    check_characterisation_window,
    check_channel_totals_window,
    channel_totals_exempt_columns,
    check_prohibited_dose_columns,
    check_prohibited_time_types as _time01,
    check_pii_columns,
    run_all_checks,
    parse_columns,
    characterisation_exempt_columns,
    check_prohibited_accel_columns,
    check_accel_table_numeric_types,
    check_permitted_accel_columns_present,
    check_prohibited_time_types,
    check_month_anchor_constraints,
    check_no_fleet_wide_order,
    check_no_session_lattice_rows,
    check_accessory_auth_has_no_counter,
    check_latest_state_shape,
    check_single_month_anchor,
    check_no_count_of_use,
    check_module_ref_columns,
    CWIN_TABLES,
    check_window_count_tables,
    window_count_exempt_tables,
    check_predictions,
)

# ---------------------------------------------------------------------------
# Fixtures
# ---------------------------------------------------------------------------

# Every one of these raw-accelerometer column definitions MUST be rejected by
# check_prohibited_accel_columns (ACCEL-01). This is the exact class of column
# NP-FW-EMMC-002 §G.3 forbids from ever reaching the fleet DB — each reveals a
# motor-control / impact profile that is health-inferrable.
PROHIBITED_ACCEL_COLUMN_DDL: list[str] = [
    "accel_x            REAL         NOT NULL",
    "accel_y            REAL         NOT NULL",
    "accel_z            REAL         NOT NULL",
    "g_force            REAL         NOT NULL",
    "peak_g             REAL         NOT NULL",
    "rms_g              REAL         NOT NULL",
    "average_g          REAL         NOT NULL",
    "raw_accel          BYTEA        NOT NULL",
    "orientation_x      REAL         NOT NULL",
    "drop_count         INTEGER      NOT NULL DEFAULT 0",
    "drop_timestamp     DATE         NOT NULL",
    "impact_severity    REAL         NOT NULL",
    "fall_detected      BOOLEAN      NOT NULL DEFAULT FALSE",
]


def _schema_with_accel_column(bad_col_ddl: str) -> str:
    """A minimal, otherwise-valid accel table carrying one prohibited column."""
    return (
        "CREATE TABLE shdr_accel_records (\n"
        "    id                  BIGSERIAL    PRIMARY KEY,\n"
        "    warranty_token      BYTEA        NOT NULL,\n"
        "    drop_detected       BOOLEAN      NOT NULL DEFAULT FALSE,\n"
        "    maintenance_alert   BOOLEAN      NOT NULL DEFAULT FALSE,\n"
        f"    {bad_col_ddl},\n"
        "    gap_index           INTEGER      NOT NULL CHECK (gap_index >= 0)\n"
        ");\n"
    )


# ---------------------------------------------------------------------------
# Tests — the prohibited-column assertion actually catches violations
# ---------------------------------------------------------------------------

# @verifies REQ-SW02-04
def test_each_prohibited_raw_accel_column_is_rejected() -> None:
    """ACCEL-01 must flag every raw-accelerometer column, one at a time."""
    for bad_col_ddl in PROHIBITED_ACCEL_COLUMN_DDL:
        col_name = bad_col_ddl.split()[0]
        sql = _schema_with_accel_column(bad_col_ddl)
        columns = parse_columns(sql)

        # Sanity: the parser must have actually seen the injected column,
        # otherwise the check below would pass for the wrong reason.
        assert any(c.column == col_name for c in columns), (
            f"parser did not extract injected column '{col_name}' — "
            f"fixture or parser is broken, test would be vacuous"
        )

        failures = check_prohibited_accel_columns(columns)
        flagged = {f.location.split(".")[1].split(":")[0] for f in failures}
        assert col_name in flagged, (
            f"raw accelerometer column '{col_name}' was NOT rejected by "
            f"ACCEL-01 — the gate would admit health-inferrable motion data"
        )
        assert all(f.check_id == "ACCEL-01" for f in failures)


# @verifies REQ-SW02-04
def test_numeric_column_in_accel_table_is_rejected() -> None:
    """ACCEL-02 must flag a numeric column in an accel-named table even if
    its name is innocuous (would allow encoding raw values under a rename)."""
    sql = _schema_with_accel_column("motion_magnitude   REAL         NOT NULL")
    columns = parse_columns(sql)
    failures = check_accel_table_numeric_types(columns)
    flagged = {f.location.split(".")[1].split(":")[0] for f in failures}
    assert "motion_magnitude" in flagged, (
        "numeric column in accel table was not rejected by ACCEL-02"
    )


# @verifies REQ-SW02-04
def test_missing_required_boolean_is_rejected() -> None:
    """ACCEL-03 must flag an accel table missing a required boolean field."""
    sql = (
        "CREATE TABLE shdr_accel_records (\n"
        "    id                  BIGSERIAL    PRIMARY KEY,\n"
        "    warranty_token      BYTEA        NOT NULL,\n"
        "    drop_detected       BOOLEAN      NOT NULL DEFAULT FALSE,\n"  # maintenance_alert absent
        "    gap_index           INTEGER      NOT NULL CHECK (gap_index >= 0)\n"
        ");\n"
    )
    failures = check_permitted_accel_columns_present(parse_columns(sql))
    assert any(f.check_id == "ACCEL-03" for f in failures), (
        "missing required boolean 'maintenance_alert' was not caught by ACCEL-03"
    )


# ---------------------------------------------------------------------------
# Tests — the assertion is not vacuous on the real production schema
# ---------------------------------------------------------------------------

# @verifies REQ-SW02-04
def test_production_schema_passes_accel_checks() -> None:
    """
    The real schema must PASS all three accelerometer assertions.

    The exemption argument is what run_all_checks passes, and it must be passed
    HERE and nowhere else in this file. Every other case above drives the checks
    with NO exemption, which is the correct way to test them: a synthetic bad
    schema must be rejected on its own terms, not by whatever CHAR-01 happened
    to grant. Only the production schema legitimately carries the §H
    characterisation columns, and only because CHAR-01 currently permits them —
    if it stops permitting them, characterisation_exempt_columns() returns the
    empty set and this assertion fails, which is the intended coupling.
    """
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    columns = parse_columns(sql)
    exempt = characterisation_exempt_columns(sql, columns)
    assert not check_prohibited_accel_columns(columns, exempt)
    assert not check_accel_table_numeric_types(columns, exempt)
    assert not check_permitted_accel_columns_present(columns)


# @verifies REQ-SW02-04
def test_production_accel_assertion_is_not_vacuous() -> None:
    """Guard against a vacuous PASS: the parser must actually be seeing the
    accelerometer table and its two permitted boolean columns. If it isn't,
    'no raw accel columns' is true only because nothing was scanned."""
    columns = parse_columns(SCHEMA_DEFAULT.read_text(encoding="utf-8"))
    accel_cols = {c.column for c in columns if c.table == "shdr_accel_records"}
    assert accel_cols, (
        "parser found NO columns in shdr_accel_records — the ACCEL-01 PASS on "
        "the production schema would be vacuous (nothing scanned)"
    )
    assert {"drop_detected", "maintenance_alert"} <= accel_cols, (
        "expected the two permitted accelerometer booleans to be present and "
        "parsed; the accelerometer assertion is not exercising real columns"
    )


# ---------------------------------------------------------------------------
# Tests — TIME-01 and TIME-02 (OI-PRIV-52): no clock in SHDR, under any type
# ---------------------------------------------------------------------------

def _table(*column_ddl: str) -> str:
    cols = ",\n".join("    " + c for c in ("id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid()",
                                           "warranty_token      BYTEA        NOT NULL") + column_ddl)
    return f"CREATE TABLE fault_log (\n{cols}\n);\n"


# @verifies REQ-SHDR-11#a
def test_time_types_and_clock_named_columns_are_rejected() -> None:
    """TIME-01 must flag a clock whatever type holds it: an interval, or an
    integer whose name says it is a time."""
    bad = {
        "gap_length          INTERVAL     NOT NULL": "gap_length",
        "uploaded_epoch      BIGINT       NOT NULL": "uploaded_epoch",
        "docked_at           INTEGER      NOT NULL": "docked_at",
        "upload_ts           BIGINT       NOT NULL": "upload_ts",
        "seen_unix_ms        BIGINT       NOT NULL": "seen_unix_ms",
        "upload_date         INTEGER      NOT NULL": "upload_date",
        "dock_time_s         INTEGER      NOT NULL": "dock_time_s",
    }
    for ddl, name in bad.items():
        columns = parse_columns(_table(ddl))
        assert any(c.column == name for c in columns), f"parser did not see '{name}' — the test would be vacuous"
        flagged = {f.location.split(".")[1].split(":")[0] for f in check_prohibited_time_types(columns)}
        assert name in flagged, f"'{ddl}' was not rejected by TIME-01"


# @verifies REQ-SHDR-11#a
def test_counters_named_like_clocks_are_not_rejected() -> None:
    """TIME-01 must leave the integer counters that order rows, the consent
    generation, and a DATE manufacture record alone."""
    columns = parse_columns(_table(
        "session_at_install  INTEGER      NOT NULL",
        "char_consent_epoch  INTEGER      NOT NULL CHECK (char_consent_epoch >= 1)",
        "manufacture_date    DATE         NOT NULL",
    ))
    assert len(columns) == 5, "parser did not see the fixture's columns"
    assert not check_prohibited_time_types(columns), "TIME-01 flagged a counter or a DATE column"


# @verifies REQ-SHDR-11#b
def test_month_anchor_without_its_check_is_rejected() -> None:
    """TIME-02 must flag a DATE anchor that is month-granular only by its
    DEFAULT, accept it with the CHECK, and give a manufacture date no exemption
    (schema Rev G, OI-PRIV-58)."""
    anchor = "ingest_month        DATE         NOT NULL DEFAULT DATE_TRUNC('month', NOW())::date"
    check = "CONSTRAINT ck_fault_log_month CHECK (ingest_month = DATE_TRUNC('month', ingest_month)::date)"
    default_only = _table(anchor)
    assert [f.check_id for f in check_month_anchor_constraints(default_only, parse_columns(default_only))] == ["TIME-02"]
    with_check = _table(anchor, check)
    assert not check_month_anchor_constraints(with_check, parse_columns(with_check))
    in_a_comment = _table(anchor, "-- " + check)
    assert check_month_anchor_constraints(in_a_comment, parse_columns(in_a_comment)), \
        "a CHECK that is only a comment was accepted"
    manufacture = _table("manufacture_date    DATE         NOT NULL")
    assert [f.check_id for f in check_month_anchor_constraints(manufacture, parse_columns(manufacture))] == ["TIME-02"], \
        "a day-precise manufacture date was exempted"
    manufacture_checked = _table(
        "manufacture_date    DATE         NOT NULL\n"
        "        CONSTRAINT ck_devices_manufacture_month\n"
        "        CHECK (manufacture_date = DATE_TRUNC('month', manufacture_date)::date)")
    assert not check_month_anchor_constraints(manufacture_checked, parse_columns(manufacture_checked))


# @verifies REQ-SHDR-11#b
def test_production_month_anchors_are_all_checked() -> None:
    """The real schema passes TIME-02, the check sees every anchor (not
    vacuous), and removing one real CHECK makes it fail."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    columns = parse_columns(sql)
    anchors = [c for c in columns if c.col_type.strip().upper().startswith("DATE")]
    assert len(anchors) >= 4, f"TIME-02 sees only {len(anchors)} date columns — the parser has lost tables"
    assert {"manufacture_date", "module_manufacture_date"} <= {c.column for c in anchors}
    assert not check_month_anchor_constraints(sql, columns)
    assert not check_prohibited_time_types(columns)
    broken = sql.replace(
        "    CONSTRAINT ck_devices_month CHECK (last_seen_month = DATE_TRUNC('month', last_seen_month)::date)\n", "")
    broken = broken.replace("DATE_TRUNC('month', NOW())::date,\n);", "DATE_TRUNC('month', NOW())::date\n);")
    assert broken != sql, "the mutation changed nothing — the test and the schema have drifted"
    flagged = {f.location.split(":")[0] for f in check_month_anchor_constraints(broken, parse_columns(broken))}
    assert flagged == {"devices.last_seen_month"}, f"removing ck_devices_month flagged {flagged}"


# @verifies REQ-SHDR-11#c
def test_every_source_of_a_fleet_wide_order_is_rejected() -> None:
    """SEQ-01 must flag each way a row can carry an insert order or a time:
    a SERIAL type, an identity column, a sequence, nextval(), and a UUID drawn
    from a time-based generator."""
    bad = [
        _table("seq_no              BIGSERIAL    NOT NULL"),
        _table("seq_no              SERIAL       NOT NULL"),
        _table("seq_no              BIGINT       GENERATED ALWAYS AS IDENTITY"),
        _table("seq_no              BIGINT       NOT NULL DEFAULT nextval('fault_seq')"),
        "CREATE SEQUENCE fault_seq;\n" + _table(),
        _table("row_key             UUID         NOT NULL DEFAULT uuidv7()"),
        _table("row_key             UUID         NOT NULL DEFAULT uuid_generate_v1()"),
        _table("row_key             UUID         NOT NULL DEFAULT some_time_ordered_uuid()"),
    ]
    for sql in bad:
        assert any(f.check_id == "SEQ-01" for f in check_no_fleet_wide_order(sql, parse_columns(sql))), \
            f"SEQ-01 did not flag:\n{sql}"
    good = _table("row_key             UUID         NOT NULL DEFAULT gen_random_uuid()",
                  "-- an id BIGSERIAL in a comment is not a column")
    assert not check_no_fleet_wide_order(good, parse_columns(good)), "SEQ-01 flagged a random UUID or a comment"


# @verifies REQ-SHDR-11#c
def test_production_schema_has_no_fleet_wide_order() -> None:
    """The real schema passes SEQ-01, its row keys are random UUIDs (the check
    is not vacuous), and putting one BIGSERIAL back makes it fail."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    columns = parse_columns(sql)
    keys = [c for c in columns if c.column == "id"]
    assert len(keys) >= 16 and all(c.col_type.strip().upper().startswith("UUID") for c in keys), \
        f"expected the row keys to be UUIDs, saw {sorted({c.col_type for c in keys})}"
    assert not check_no_fleet_wide_order(sql, columns)
    broken = sql.replace("UUID         PRIMARY KEY DEFAULT gen_random_uuid()", "BIGSERIAL    PRIMARY KEY", 1)
    assert broken != sql, "the mutation changed nothing — the test and the schema have drifted"
    assert any(f.check_id == "SEQ-01" for f in check_no_fleet_wide_order(broken, parse_columns(broken)))


# ---------------------------------------------------------------------------
# Tests — CHAN-01 (REQ-SHDR-13): the per-channel on-time is admitted in one
# table, inside the characterisation window, and nowhere else
# ---------------------------------------------------------------------------

def _chan_table(*, drop: str | None = None, swap: tuple[str, str] | None = None,
                extra: tuple[str, ...] = (), name: str = CHAN_TABLE) -> str:
    """A well-formed per-channel totals table, as REQ-SHDR-13 specifies it. The
    programme id in the marker CHECK is read from the firmware header, so the
    fixture agrees with whatever the build declares."""
    consts, reason = gate.parse_firmware_constants()
    assert consts is not None, reason
    pid = consts["programme_id"]
    cols = [
        "id                      UUID         PRIMARY KEY DEFAULT gen_random_uuid()",
        "warranty_token          BYTEA        NOT NULL",
        "ingest_month            DATE         NOT NULL DEFAULT DATE_TRUNC('month', NOW())::date "
        "CHECK (ingest_month = DATE_TRUNC('month', ingest_month)::date)",
        "module_ref              BYTEA        CHECK (module_ref IS NULL OR octet_length(module_ref) = 16)",
        "port_slot               SMALLINT     CHECK (port_slot IS NULL OR port_slot BETWEEN 0 AND 18)",
        "port_module_type        SMALLINT",
        "channel                 SMALLINT     NOT NULL CHECK (channel BETWEEN 0 AND 3)",
        "channel_emitter_seconds BIGINT       NOT NULL CHECK (channel_emitter_seconds >= 0)",
        "channel_session_count   BIGINT       NOT NULL CHECK (channel_session_count >= 0)",
        f"char_programme_id       SMALLINT     NOT NULL CHECK (char_programme_id = {pid})",
        "char_consent_granted    BOOLEAN      NOT NULL CHECK (char_consent_granted)",
        "char_consent_epoch      INTEGER      NOT NULL CHECK (char_consent_epoch >= 1)",
    ]
    if drop is not None:
        cols = [c for c in cols if not c.startswith(drop + " ")]
    if swap is not None:
        cols = [c.replace(swap[0], swap[1]) for c in cols]
    cols += list(extra)
    body = ",\n".join("    " + c for c in cols)
    return f"CREATE TABLE {name} (\n{body}\n);\n"


def _dose01(sql: str) -> list[str]:
    """The columns DOSE-01 flags, with CHAN-01's exemption derived exactly as
    run_all_checks derives it."""
    columns = parse_columns(sql)
    exempt = channel_totals_exempt_columns(sql, columns)
    return [f.location.split(":")[0] for f in check_prohibited_dose_columns(columns, exempt)]


class _Header:
    """Point the gate at a synthetic firmware header for one block."""

    def __init__(self, enabled: int) -> None:
        real = gate.FIRMWARE_ACCEL_HEADER.read_text(encoding="utf-8")
        old = "#define NP_ACCEL_CHAR_WINDOW_ENABLED       1"
        assert old in real, "the window constant moved — this test and the header have drifted"
        self.text = real.replace(old, f"#define NP_ACCEL_CHAR_WINDOW_ENABLED       {enabled}")

    def __enter__(self) -> None:
        self.dir = tempfile.TemporaryDirectory()
        path = Path(self.dir.name) / "np_accel_shdr.h"
        path.write_text(self.text, encoding="utf-8")
        self.saved = gate.FIRMWARE_ACCEL_HEADER
        gate.FIRMWARE_ACCEL_HEADER = path

    def __exit__(self, *exc) -> None:
        gate.FIRMWARE_ACCEL_HEADER = self.saved
        self.dir.cleanup()


# @verifies REQ-SHDR-13#a,b
def test_the_registered_table_admits_its_on_time_column_inside_the_window() -> None:
    """Positive control for every refusal below: the well-formed table passes
    CHAN-01, and DOSE-01 admits its one on-time column because CHAN-01 passed.
    The same column with no exemption is a DOSE-01 violation, so the PASS is
    the exemption's doing and not a pattern that stopped matching."""
    sql = _chan_table()
    columns = parse_columns(sql)
    assert {c.column for c in columns if c.table == CHAN_TABLE} >= set(CHAN_EXEMPT_COLUMNS), \
        "parser did not see the fixture's on-time column — the test would be vacuous"
    assert not check_channel_totals_window(sql, columns), check_channel_totals_window(sql, columns)
    assert not check_characterisation_window(sql, columns), "CHAR-01 refused the table's markers"
    assert channel_totals_exempt_columns(sql, columns) == {(CHAN_TABLE, "channel_emitter_seconds")}
    assert _dose01(sql) == []
    raw = [f.location for f in check_prohibited_dose_columns(columns)]
    assert any("channel_emitter_seconds" in loc for loc in raw), \
        "without the exemption DOSE-01 must flag the on-time column — the name no longer matches DOSE-01"
    assert not _time01(columns) and not check_pii_columns(columns)


# @verifies REQ-SHDR-13#a,d
def test_an_on_time_column_outside_the_registered_table_still_fails() -> None:
    """The same column in any other table, or another on-time name in the
    registered table, is rejected: the exemption covers one column of one
    table, not the pattern."""
    other = _chan_table(name="module_life_totals")
    assert any(loc.endswith(".channel_emitter_seconds") for loc in _dose01(other)), \
        "an on-time column outside the registered table passed DOSE-01"
    assert any(f.check_id == "CHAR-01" for f in check_characterisation_window(other, parse_columns(other))), \
        "the window's markers were accepted on an unregistered table"
    for col in ("channel_on_time_s      BIGINT       NOT NULL",
                "socket_emitter_seconds BIGINT       NOT NULL",
                "on_hours_total         BIGINT       NOT NULL"):
        sql = _chan_table(extra=(col,))
        name = col.split()[0]
        assert any(loc.endswith("." + name) for loc in _dose01(sql)), f"'{name}' passed DOSE-01 in the registered table"
        assert any(name in f.location for f in check_channel_totals_window(sql, parse_columns(sql))), \
            f"'{name}' is not on CHAN-01's list and was not flagged"


# @verifies REQ-SHDR-13#b,c
def test_the_exemption_lapses_with_the_window_and_with_any_weak_marker() -> None:
    """Close the window, or weaken any marker, and the on-time column is a
    DOSE-01 violation again in the same run."""
    with _Header(enabled=0):
        sql = _chan_table()
        found = check_channel_totals_window(sql, parse_columns(sql))
        assert any("CLOSED" in f.description for f in found), "a closed window with the table present passed CHAN-01"
        assert any(loc.endswith(".channel_emitter_seconds") for loc in _dose01(sql)), \
            "the exemption outlived the window"
    weakened = [
        dict(drop="char_programme_id"),
        dict(drop="char_consent_granted"),
        dict(drop="char_consent_epoch"),
        dict(swap=("CHECK (char_consent_granted)", "")),
        dict(swap=("CHECK (char_consent_epoch >= 1)", "CHECK (char_consent_epoch >= 0)")),
        dict(swap=("NOT NULL CHECK (char_programme_id", "CHECK (char_programme_id")),
        dict(swap=("octet_length(module_ref) = 16", "octet_length(module_ref) = 8")),
    ]
    for w in weakened:
        sql = _chan_table(**w)
        assert check_channel_totals_window(sql, parse_columns(sql)), f"CHAN-01 accepted a weakened table: {w}"
        assert any(loc.endswith(".channel_emitter_seconds") for loc in _dose01(sql)), f"the exemption survived: {w}"
    # And a programme the firmware does not run.
    consts, _ = gate.parse_firmware_constants()
    pid = consts["programme_id"]
    sql = _chan_table(swap=(f"char_programme_id = {pid})", f"char_programme_id = {pid + 1})"))
    assert any(loc.endswith(".channel_emitter_seconds") for loc in _dose01(sql)), "consent to programme N admitted N+1"


# @verifies REQ-SHDR-13#d
def test_no_dose_energy_irradiance_or_duty_column_is_ever_exempted() -> None:
    """Every DOSE-01 pattern but the two on-time ones applies inside the
    registered table, exemption or not, and the exempt column names nothing
    else DOSE-01 forbids."""
    never = [p for p, _ in PROHIBITED_DOSE_COLUMN_PATTERNS if p not in gate.CHAN_EXEMPTIBLE_DOSE_PATTERNS]
    assert {"dose", "joule", "_j_cm2", "irradiance", "energy"} <= set(never)
    import re
    for col in CHAN_EXEMPT_COLUMNS:
        assert not any(re.search(p, col, re.IGNORECASE) for p in never), f"the exempt column '{col}' matches a dose pattern"
    for bad in ("channel_dose_mj_cm2", "channel_energy_j", "channel_irradiance", "channel_duty_pct",
                "channel_j_cm2_total", "channel_joules", "peak_mw_cm2"):
        sql = _chan_table(extra=(f"{bad:<23} BIGINT       NOT NULL",))
        assert any(loc.endswith("." + bad) for loc in _dose01(sql)), f"'{bad}' passed DOSE-01 inside the registered table"
    # Even if CHAN-01 were to admit it by name: the dose patterns are not skipped
    # for an exempt pair.
    columns = parse_columns(_chan_table(extra=("channel_dose_total      BIGINT       NOT NULL",)))
    forced = {(CHAN_TABLE, "channel_dose_total")}
    assert any(f.location.split(":")[0].endswith(".channel_dose_total")
               for f in check_prohibited_dose_columns(columns, forced)), "an exempt pair skipped a dose pattern"


# @verifies REQ-SHDR-13#a
def test_the_registered_table_holds_no_raw_uid_and_no_unlisted_column() -> None:
    """A raw module_uid, or any column not on the list, fails CHAN-01 and so
    withdraws the exemption."""
    for extra in ("module_uid              BYTEA        NOT NULL CHECK (octet_length(module_uid) = 8)",
                  "socket_number           SMALLINT     NOT NULL CHECK (socket_number BETWEEN 1 AND 128)",
                  "pulse_count             BIGINT       NOT NULL"):
        sql = _chan_table(extra=(extra,))
        name = extra.split()[0]
        assert any(name in f.location for f in check_channel_totals_window(sql, parse_columns(sql))), \
            f"'{name}' was accepted in the registered table"
        assert any(loc.endswith(".channel_emitter_seconds") for loc in _dose01(sql)), \
            f"the exemption survived an unlisted '{name}'"


# @verifies REQ-SHDR-13#c
def test_the_production_schema_carries_no_on_time_column_yet() -> None:
    """Until the hub's upload and module_ref exist the production schema has no
    registered table, CHAN-01 permits nothing, and adding the column to a real
    table fails the whole gate."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    columns = parse_columns(sql)
    assert not any(c.table == CHAN_TABLE for c in columns)
    assert channel_totals_exempt_columns(sql, columns) == set()
    assert not run_all_checks(sql).failures
    anchor = "    ntc_reference_drift_flag BOOLEAN     NOT NULL DEFAULT FALSE,\n"
    assert anchor in sql, "the mutation anchor moved — this test and the schema have drifted"
    broken = sql.replace(anchor, anchor + "    channel_emitter_seconds BIGINT       NOT NULL DEFAULT 0,\n", 1)
    assert any(f.check_id == "DOSE-01" and "channel_emitter_seconds" in f.location
               for f in run_all_checks(broken).failures), "an on-time column in a production table passed the gate"


# ---------------------------------------------------------------------------
# Tests — LATTICE-01 and AUTH-01 (schema Rev H): rulings the schema predated
# ---------------------------------------------------------------------------

def _named_table(name: str, *column_ddl: str) -> str:
    cols = ",\n".join("    " + c for c in ("id                  UUID         PRIMARY KEY DEFAULT gen_random_uuid()",
                                           "warranty_token      BYTEA        NOT NULL") + column_ddl)
    return f"CREATE TABLE {name} (\n{cols}\n);\n"


# @verifies REQ-FWHUB-48
def test_a_per_session_per_socket_table_is_rejected() -> None:
    """LATTICE-01 must refuse the two retired tables by name, and any table that
    pairs a socket with a per-session ordinal whatever it is called; a socket
    with a lifetime count, or a session ordinal with no socket, passes."""
    for retired in ("pbm_module_telemetry", "module_thermal_telemetry"):
        sql = _named_table(retired, "pd1_pd2_ratio_final REAL         NOT NULL")
        assert [f.check_id for f in check_no_session_lattice_rows(parse_columns(sql))] == ["LATTICE-01"], retired
    for ordinal in ("session_index       INTEGER      NOT NULL",
                    "module_session_index INTEGER     NOT NULL",
                    "session_at_reading  INTEGER      NOT NULL"):
        sql = _named_table("tile_readings",
                           "socket_number       SMALLINT     NOT NULL CHECK (socket_number BETWEEN 1 AND 128)",
                           ordinal)
        cols = parse_columns(sql)
        assert len(cols) == 4, "parser did not see the fixture's columns — the test would be vacuous"
        assert any(f.check_id == "LATTICE-01" for f in check_no_session_lattice_rows(cols)), ordinal
    lifetime = _named_table("socket_part_type_wear",
                            "socket_number       SMALLINT     NOT NULL CHECK (socket_number BETWEEN 1 AND 128)",
                            "occupancy_session_count INTEGER  NOT NULL DEFAULT 0")
    no_socket = _named_table("hub_thermal_telemetry", "session_index       INTEGER      NOT NULL")
    for sql in (lifetime, no_socket):
        assert not check_no_session_lattice_rows(parse_columns(sql)), sql


# @verifies REQ-FWHUB-48
def test_production_schema_has_no_per_session_socket_rows() -> None:
    """The real schema passes LATTICE-01 while the check sees its socket tables,
    and putting a session ordinal back into one of them fails the whole gate."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    columns = parse_columns(sql)
    assert len({c.table for c in columns if c.column == "socket_number"}) >= 2, \
        "LATTICE-01 sees too few socket tables — the parser has lost tables"
    assert not check_no_session_lattice_rows(columns)
    anchor = "    socket_present_in_shell"
    assert sql.count(anchor) == 1, "the mutation anchor moved — this test and the schema have drifted"
    broken = sql.replace(anchor, "    session_index           INTEGER      NOT NULL DEFAULT 0,\n" + anchor, 1)
    assert any(f.check_id == "LATTICE-01" and f.location.startswith("socket_life.session_index")
               for f in run_all_checks(broken).failures), "a per-session socket row passed the gate"


# @verifies REQ-NASAL-16#a
def test_accessory_auth_counter_is_rejected() -> None:
    """AUTH-01 must refuse a session or ordering counter in accessory_port_auth,
    and only there."""
    for ddl in ("session_index       INTEGER      NOT NULL",
                "session_count       INTEGER      NOT NULL",
                "insertion_index     INTEGER      NOT NULL",
                "auth_seq            INTEGER      NOT NULL",
                "session_at_auth     INTEGER      NOT NULL"):
        cols = parse_columns(_named_table("accessory_port_auth", "auth_failed         BOOLEAN      NOT NULL", ddl))
        assert len(cols) == 4, "parser did not see the fixture's columns — the test would be vacuous"
        assert [f.check_id for f in check_accessory_auth_has_no_counter(cols)] == ["AUTH-01"], ddl
    elsewhere = parse_columns(_named_table("fault_log", "session_index       INTEGER      NOT NULL"))
    assert not check_accessory_auth_has_no_counter(elsewhere), "AUTH-01 reached a table it does not govern"


# @verifies REQ-NASAL-16#a
def test_production_accessory_auth_has_no_counter() -> None:
    """The real accessory_port_auth passes AUTH-01 while the check sees it, and
    adding a session counter to it fails the whole gate."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    columns = parse_columns(sql)
    assert {c.column for c in columns if c.table == "accessory_port_auth"} >= {"accessory_slot", "auth_failed"}, \
        "AUTH-01 does not see accessory_port_auth — the test would be vacuous"
    assert not check_accessory_auth_has_no_counter(columns)
    anchor = "    auth_failed         BOOLEAN      NOT NULL DEFAULT FALSE,\n"
    assert sql.count(anchor) == 1, "the mutation anchor moved — this test and the schema have drifted"
    broken = sql.replace(anchor, anchor + "    session_index       INTEGER      NOT NULL CHECK (session_index >= 0),\n", 1)
    assert any(f.check_id == "AUTH-01" for f in run_all_checks(broken).failures), \
        "a session counter in accessory_port_auth passed the gate"


# ---------------------------------------------------------------------------
# Tests — SHAPE-01, MONTH-01, COUNT-01, MODREF-01 (schema Rev I, REQ-SHDR-24)
# ---------------------------------------------------------------------------

def _unique(name: str, *column_ddl: str) -> str:
    return _named_table(name, *column_ddl, "CONSTRAINT uq_x UNIQUE (warranty_token)")


# @verifies REQ-SHDR-24#a
def test_a_log_shaped_table_is_rejected() -> None:
    """SHAPE-01 must refuse a removed table by name, an ordinal of sessions or
    events in a general table, and a general table with no UNIQUE key; a
    latest-state table and the window's per-gap rows pass."""
    for retired in ("module_placement_events", "module_rotation_advice", "socket_part_type_wear",
                    "consumable_counts", "accessory_auth_log"):
        sql = _unique(retired, "flag                BOOLEAN      NOT NULL DEFAULT FALSE")
        assert any(f.check_id == "SHAPE-01" for f in check_latest_state_shape(sql, parse_columns(sql))), retired
    for ordinal in ("session_index", "session_at_cal", "gap_index", "placement_index",
                    "power_cycle_index", "advice_index"):
        sql = _unique("fault_log", f"{ordinal:<20}INTEGER      NOT NULL")
        cols = parse_columns(sql)
        assert any(c.column == ordinal for c in cols), "parser did not see the fixture's column"
        assert any(f.check_id == "SHAPE-01" for f in check_latest_state_shape(sql, cols)), ordinal
    no_key = _named_table("power_telemetry", "fan_fault           BOOLEAN      NOT NULL DEFAULT FALSE")
    assert any("UNIQUE" in f.description for f in check_latest_state_shape(no_key, parse_columns(no_key)))
    in_a_comment = _named_table("power_telemetry", "fan_fault           BOOLEAN      NOT NULL DEFAULT FALSE",
                                "-- CONSTRAINT uq_x UNIQUE (warranty_token)")
    assert check_latest_state_shape(in_a_comment, parse_columns(in_a_comment)), "a UNIQUE in a comment was accepted"
    good = _unique("power_telemetry", "fan_fault           BOOLEAN      NOT NULL DEFAULT FALSE")
    window = _named_table("shdr_accel_characterisation", "gap_index           INTEGER      NOT NULL")
    for sql in (good, window):
        assert not check_latest_state_shape(sql, parse_columns(sql)), sql


# @verifies REQ-SHDR-24#a
def test_production_schema_is_latest_state() -> None:
    """The real schema passes SHAPE-01 over every general table, and putting a
    session ordinal back, or dropping one table's UNIQUE key, fails the gate."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    columns = parse_columns(sql)
    assert len({c.table for c in columns}) >= 16, "SHAPE-01 sees too few tables — the parser has lost tables"
    assert not check_latest_state_shape(sql, columns)
    anchor = "    fan_fault               BOOLEAN      NOT NULL DEFAULT FALSE,\n"
    assert sql.count(anchor) == 1, "the mutation anchor moved — this test and the schema have drifted"
    broken = sql.replace(anchor, anchor + "    session_index           INTEGER      NOT NULL DEFAULT 0,\n", 1)
    assert any(f.check_id == "SHAPE-01" and "power_telemetry.session_index" in f.location
               for f in run_all_checks(broken).failures), "a session ordinal passed the gate"
    key = "    CONSTRAINT uq_power_device UNIQUE (warranty_token)\n"
    assert sql.count(key) == 1, "the mutation anchor moved — this test and the schema have drifted"
    unkeyed = sql.replace(key, "", 1).replace("    fan_fault               BOOLEAN      NOT NULL DEFAULT FALSE,\n",
                                              "    fan_fault               BOOLEAN      NOT NULL DEFAULT FALSE\n", 1)
    assert any(f.check_id == "SHAPE-01" and f.location == "power_telemetry"
               for f in run_all_checks(unkeyed).failures), "a table with no UNIQUE key passed the gate"


# @verifies REQ-SHDR-24#b
def test_a_second_month_anchor_is_rejected() -> None:
    """MONTH-01 must refuse a month anchor in any general table but devices'
    last_seen_month, and leave the window's own month alone."""
    anchor = "ingest_month        DATE         NOT NULL"
    for table in ("fault_log", "module_life", "devices"):
        sql = _unique(table, anchor)
        assert [f.check_id for f in check_single_month_anchor(parse_columns(sql))] == ["MONTH-01"], table
    for ok in (_named_table("devices", "last_seen_month     DATE         NOT NULL"),
               _named_table("shdr_accel_characterisation", anchor),
               _named_table("module_life", "module_manufacture_date DATE     NOT NULL")):
        assert not check_single_month_anchor(parse_columns(ok)), ok


# @verifies REQ-SHDR-24#b
def test_production_schema_has_one_month_anchor() -> None:
    """The real schema passes MONTH-01 and has devices.last_seen_month, and a
    month anchor added to a child table fails the gate."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    columns = parse_columns(sql)
    assert ("devices", "last_seen_month") in {(c.table, c.column) for c in columns}
    assert not check_single_month_anchor(columns)
    anchor = "    retirement_flag         BOOLEAN      NOT NULL DEFAULT FALSE,\n"
    assert sql.count(anchor) == 1, "the mutation anchor moved — this test and the schema have drifted"
    broken = sql.replace(anchor, anchor + "    last_seen_month         DATE         NOT NULL,\n", 1)
    assert any(f.check_id == "MONTH-01" and f.location.startswith("module_life.last_seen_month")
               for f in run_all_checks(broken).failures), "a child month anchor passed the gate"


# @verifies REQ-SHDR-24#c
def test_a_count_of_use_is_rejected() -> None:
    """COUNT-01 must refuse every shape of count of use the schema has carried,
    in any general table, devices' former upload-order counts included (schema
    Rev J); it tolerates factory_reset_count, the upload sequence and the
    window's tables."""
    for table, ddl in (("devices", "supercap_cycle_count INTEGER     NOT NULL DEFAULT 0"),
                       ("socket_life", "socket_mate_cycles_observed INTEGER NOT NULL DEFAULT 0"),
                       ("module_life", "module_session_count INTEGER     NOT NULL DEFAULT 0"),
                       ("module_life", "distinct_socket_count SMALLINT   NOT NULL DEFAULT 0"),
                       ("irlt_telemetry", "irlt_session_count  INTEGER      NOT NULL DEFAULT 0"),
                       ("power_telemetry", "vns_pad_sessions    INTEGER      NOT NULL DEFAULT 0"),
                       ("power_telemetry", "intranasal_sleeve_uses INTEGER  NOT NULL DEFAULT 0"),
                       ("socket_life", "mate_cycles         INTEGER      NOT NULL DEFAULT 0"),
                       ("fault_log", "session_count       INTEGER      NOT NULL DEFAULT 0"),
                       ("devices", "session_count       INTEGER      NOT NULL DEFAULT 0"),
                       ("devices", "usb_c_insertion_count INTEGER    NOT NULL DEFAULT 0")):
        cols = parse_columns(_unique(table, ddl))
        assert len(cols) == 3, "parser did not see the fixture's columns — the test would be vacuous"
        assert [f.check_id for f in check_no_count_of_use(cols)] == ["COUNT-01"], (table, ddl)
    tolerated = parse_columns(_named_table("devices",
        "record_seq          INTEGER      NOT NULL CHECK (record_seq >= 1)",
        "factory_reset_count SMALLINT     NOT NULL DEFAULT 0"))
    window = parse_columns(_named_table("shdr_accel_characterisation", "impact_event_count  BIGINT       NOT NULL"))
    assert not check_no_count_of_use(tolerated) and not check_no_count_of_use(window)


# @verifies REQ-SHDR-24#c
def test_production_schema_has_no_count_of_use() -> None:
    """The real schema passes COUNT-01 while it sees devices' upload sequence,
    and restoring a Rev H count, or Rev I's session_count, fails the gate."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    columns = parse_columns(sql)
    assert ("devices", "record_seq") in {(c.table, c.column) for c in columns}
    assert not check_no_count_of_use(columns, window_count_exempt_tables(sql, columns))
    seq = "    record_seq              INTEGER      NOT NULL CHECK (record_seq >= 1),\n"
    assert sql.count(seq) == 1, "the mutation anchor moved — this test and the schema have drifted"
    rev_i = sql.replace(seq, seq + "    session_count           INTEGER      NOT NULL DEFAULT 0 CHECK (session_count >= 0),\n", 1)
    assert any(f.check_id == "COUNT-01" and f.location.startswith("devices.session_count")
               for f in run_all_checks(rev_i).failures), "Rev I's session_count passed the gate"
    anchor = "    retirement_flag         BOOLEAN      NOT NULL DEFAULT FALSE,\n"
    broken = sql.replace(anchor, anchor + "    module_session_count    INTEGER      NOT NULL DEFAULT 0,\n", 1)
    assert broken != sql, "the mutation changed nothing — the test and the schema have drifted"
    assert any(f.check_id == "COUNT-01" and "module_session_count" in f.location
               for f in run_all_checks(broken).failures), "a count of use passed the gate"


# @verifies REQ-SHDR-24#d
def test_a_raw_module_uid_or_a_loose_ref_is_rejected() -> None:
    """MODREF-01 must refuse any module_uid column, a module_ref that is not
    BYTEA, and one with no 16-byte length check."""
    for ddl in ("module_uid          BYTEA        NOT NULL CHECK (octet_length(module_uid) = 8)",
                "module_ref          VARCHAR(32)  NOT NULL CHECK (octet_length(module_ref) = 16)",
                "module_ref          BYTEA        NOT NULL",
                "module_ref          BYTEA        NOT NULL CHECK (octet_length(module_ref) = 8)"):
        cols = parse_columns(_unique("module_life", ddl))
        assert len(cols) == 3, "parser did not see the fixture's columns — the test would be vacuous"
        assert any(f.check_id == "MODREF-01" for f in check_module_ref_columns(cols)), ddl
    good = parse_columns(_unique("module_life", "module_ref          BYTEA        NOT NULL CHECK (octet_length(module_ref) = 16)"))
    assert not check_module_ref_columns(good)


# @verifies REQ-SHDR-24#d
def test_production_schema_holds_no_raw_module_uid() -> None:
    """The real schema's module tables carry module_ref and pass MODREF-01, and
    restoring Rev H's raw UID fails the gate."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    columns = parse_columns(sql)
    assert {c.table for c in columns if c.column == "module_ref"} >= {"module_inventory", "module_life"}
    assert not check_module_ref_columns(columns)
    # module_life's line: char_module_counts (Rev K) has the same module_ref line, followed by another column.
    anchor = "    module_ref              BYTEA        NOT NULL CHECK (octet_length(module_ref) = 16),\n    module_part_type"
    assert sql.count(anchor) == 1, "the mutation anchor moved — this test and the schema have drifted"
    broken = sql.replace(anchor, "    module_uid              BYTEA        NOT NULL CHECK (octet_length(module_uid) = 8),\n    module_part_type", 1)
    assert any(f.check_id == "MODREF-01" for f in run_all_checks(broken).failures), "a raw module UID passed the gate"



# ---------------------------------------------------------------------------
# Tests — CWIN-01, the window's exact counts (schema Rev K, REQ-SHDR-25)
# ---------------------------------------------------------------------------

def _cwin_table(name: str = "char_module_counts", *, drop: str | None = None,
                swap: tuple[str, str] | None = None, extra: tuple[str, ...] = ()) -> str:
    """The production schema's table `name`, mutated. Taken from the real file so
    the fixture cannot drift from what the gate passes."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    start = sql.index(f"CREATE TABLE {name} (")
    body = sql[start:sql.index("\n);", start) + 4]
    lines = body.split("\n")
    if drop is not None:
        lines = [ln for ln in lines if not ln.strip().startswith(drop + " ")]
    body = "\n".join(lines)
    if swap is not None:
        assert swap[0] in body, f"swap anchor {swap[0]!r} not in {name}"
        body = body.replace(swap[0], swap[1], 1)
    if extra:
        body = body.replace("\n    CONSTRAINT", "".join(f"\n    {e}," for e in extra) + "\n    CONSTRAINT", 1)
    return body + "\n"


def _count01(sql: str) -> list[str]:
    cols = parse_columns(sql)
    return [f.location for f in check_no_count_of_use(cols, window_count_exempt_tables(sql, cols))]


# @verifies REQ-SHDR-25#a,b
def test_the_window_tables_admit_their_counts_inside_the_window() -> None:
    """Positive control: each production window table passes CWIN-01 and CHAR-01,
    and COUNT-01 admits its counts only because CWIN-01 passed — the same
    columns with no exemption are COUNT-01 violations."""
    for name, (_key, content) in CWIN_TABLES.items():
        sql = _cwin_table(name)
        cols = parse_columns(sql)
        assert {c.column for c in cols} >= set(content), f"parser did not see {name}'s counts — vacuous"
        assert not check_window_count_tables(sql, cols), check_window_count_tables(sql, cols)
        assert not check_characterisation_window(sql, cols), f"CHAR-01 refused {name}'s markers"
        assert _count01(sql) == [], _count01(sql)
        raw = {f.location.split(":")[0] for f in check_no_count_of_use(cols)}
        assert raw == {f"{name}.{c}" for c in content}, \
            f"without the exemption COUNT-01 must flag every count of {name}: {raw}"


# @verifies REQ-SHDR-25#a
def test_a_window_table_holds_no_unlisted_column_and_keeps_its_key() -> None:
    """A month, an ordinal, a raw UID or any count not on the table's list is
    refused, and so is a table without its UNIQUE key."""
    for name, col in (("char_device_counts", "ingest_month DATE NOT NULL CHECK (ingest_month = DATE_TRUNC('month', ingest_month)::date)"),
                      ("char_module_counts", "module_uid BYTEA NOT NULL CHECK (octet_length(module_uid) = 8)"),
                      ("char_socket_counts", "session_index INTEGER NOT NULL"),
                      ("char_device_counts", "session_count BIGINT CHECK (session_count >= 0)")):
        sql = _cwin_table(name, extra=(col,))
        bad = col.split()[0]
        assert any(bad in f.location for f in check_window_count_tables(sql, parse_columns(sql))), (name, bad)
        assert any(bad in loc for loc in _count01(sql)) or "session_count" not in bad, \
            f"{bad} passed COUNT-01 in a window table that failed CWIN-01"
    sql = _cwin_table("char_module_counts", swap=("UNIQUE (warranty_token, module_ref)", "UNIQUE (warranty_token)"))
    assert any("lacks UNIQUE" in f.description for f in check_window_count_tables(sql, parse_columns(sql)))
    sql = _cwin_table("char_device_counts").replace("CREATE TABLE char_device_counts", "CREATE TABLE device_counts")
    assert any(f.check_id == "CHAR-01" for f in check_characterisation_window(sql, parse_columns(sql))), \
        "the window's markers were accepted on an unregistered table"
    assert any("usb_c_insertion_count" in loc for loc in _count01(sql)), "a count outside the window tables passed"


# @verifies REQ-SHDR-25#b,c
def test_the_count_exemption_lapses_with_the_window_and_with_any_weak_marker() -> None:
    """Close the window, or weaken any marker, and every count in the table is a
    COUNT-01 violation again in the same run."""
    with _Header(enabled=0):
        sql = _cwin_table()
        found = check_window_count_tables(sql, parse_columns(sql))
        assert any("CLOSED" in f.description for f in found), "a closed window with the table present passed CWIN-01"
        assert any(loc.startswith("char_module_counts.module_session_count") for loc in _count01(sql)), \
            "the exemption outlived the window"
    consts, _ = gate.parse_firmware_constants()
    pid = consts["programme_id"]
    for w in (dict(drop="char_programme_id"), dict(drop="char_consent_granted"), dict(drop="char_consent_epoch"),
              dict(swap=("NOT NULL CHECK (char_consent_granted)", "NOT NULL")),
              dict(swap=("CHECK (char_consent_epoch >= 1)", "CHECK (char_consent_epoch >= 0)")),
              dict(swap=("NOT NULL CHECK (char_programme_id", "CHECK (char_programme_id")),
              dict(swap=(f"char_programme_id = {pid})", f"char_programme_id = {pid + 1})"))):
        sql = _cwin_table(**w)
        assert check_window_count_tables(sql, parse_columns(sql)), f"CWIN-01 accepted a weakened table: {w}"
        assert any(loc.startswith("char_module_counts.module_session_count") for loc in _count01(sql)), \
            f"the exemption survived: {w}"


# @verifies REQ-SHDR-25#d
def test_the_time_totals_are_counts_of_use_in_a_general_table() -> None:
    """COUNT-01 names the four exposure totals (Rev K): in a general table each
    is refused."""
    for ddl in ("module_sessions_present BIGINT", "module_seconds_present BIGINT",
                "module_sessions_used BIGINT", "module_seconds_used BIGINT"):
        cols = parse_columns(_unique("module_life", ddl))
        assert len(cols) == 3, "parser did not see the fixture's columns — the test would be vacuous"
        assert [f.check_id for f in check_no_count_of_use(cols)] == ["COUNT-01"], ddl


# @verifies REQ-SHDR-25#a,c
def test_production_schema_window_counts_pass_the_whole_gate() -> None:
    """The real schema carries the three window tables and passes every check;
    closing the window fails it."""
    sql = SCHEMA_DEFAULT.read_text(encoding="utf-8")
    assert {c.table for c in parse_columns(sql)} >= set(CWIN_TABLES)
    assert not run_all_checks(sql).failures
    with _Header(enabled=0):
        fails = {f.check_id for f in run_all_checks(sql).failures}
    assert {"CWIN-01", "COUNT-01"} <= fails, fails


# ---------------------------------------------------------------------------
# Tests — PRED-01, the predictions table and its claims view (REQ-SHDR-26)
# ---------------------------------------------------------------------------

def _pred(sql_mut) -> list[str]:
    sql = sql_mut(SCHEMA_DEFAULT.read_text(encoding="utf-8"))
    return [f.description for f in check_predictions(sql, parse_columns(sql))]


# @verifies REQ-SHDR-26#a
def test_a_prediction_with_a_horizon_or_any_other_field_is_refused() -> None:
    """Positive control, then a time to failure, a date, a count and a raw module
    UID are each refused (P2 A; a module is its module_ref)."""
    assert _pred(lambda s: s) == [], _pred(lambda s: s)
    anchor = "    model_version       VARCHAR(32)  NOT NULL,\n"
    for extra in ("    days_to_failure     SMALLINT,\n",
                  "    predicted_month     DATE CHECK (predicted_month = DATE_TRUNC('month', predicted_month)::date),\n",
                  "    sessions_left       INTEGER,\n",
                  "    module_uid          BYTEA CHECK (octet_length(module_uid) = 8),\n"):
        found = _pred(lambda s, e=extra: s.replace(anchor, anchor + e, 1))
        assert any("unenumerated column" in d for d in found), extra


# @verifies REQ-SHDR-26#b
def test_predictions_must_be_the_last_table() -> None:
    """A table after predictions would number it on the wire, so an upload could
    name it."""
    found = _pred(lambda s: s + "\nCREATE TABLE later_table (\n    id UUID PRIMARY KEY DEFAULT gen_random_uuid()\n);\n")
    assert any("not the schema's last table" in d for d in found), found


# @verifies REQ-SHDR-26#c
def test_the_claims_view_shows_no_location() -> None:
    """The view must select exactly the fault, the part type and the model: a
    socket or slot, or a view over another table, is refused."""
    real = "    SELECT warranty_token, part_kind, part_type, fault_type, model_version\n    FROM predictions;"
    for bad in ("    SELECT warranty_token, part_kind, part_type, socket_number, fault_type, model_version\n    FROM predictions;",
                "    SELECT warranty_token, part_kind, part_type, accessory_slot, fault_type, model_version\n    FROM predictions;",
                "    SELECT warranty_token, part_kind, part_type, module_ref, fault_type, model_version\n    FROM predictions;",
                "    SELECT warranty_token, part_kind, part_type, fault_type, model_version\n    FROM socket_life;",
                "    SELECT *\n    FROM predictions;"):
        found = _pred(lambda s, b=bad: s.replace(real, b, 1))
        assert any("predictions_for_claims" in d for d in found), bad
    found = _pred(lambda s: s.replace("CREATE VIEW predictions_for_claims AS\n" + real, "", 1))
    assert any("is missing" in d for d in found), found

# ---------------------------------------------------------------------------
# Plain runner (no pytest dependency required in CI)
# ---------------------------------------------------------------------------

def _main() -> int:
    tests = [
        test_each_prohibited_raw_accel_column_is_rejected,
        test_numeric_column_in_accel_table_is_rejected,
        test_missing_required_boolean_is_rejected,
        test_production_schema_passes_accel_checks,
        test_production_accel_assertion_is_not_vacuous,
        test_time_types_and_clock_named_columns_are_rejected,
        test_counters_named_like_clocks_are_not_rejected,
        test_month_anchor_without_its_check_is_rejected,
        test_production_month_anchors_are_all_checked,
        test_every_source_of_a_fleet_wide_order_is_rejected,
        test_production_schema_has_no_fleet_wide_order,
        test_the_registered_table_admits_its_on_time_column_inside_the_window,
        test_an_on_time_column_outside_the_registered_table_still_fails,
        test_the_exemption_lapses_with_the_window_and_with_any_weak_marker,
        test_no_dose_energy_irradiance_or_duty_column_is_ever_exempted,
        test_the_registered_table_holds_no_raw_uid_and_no_unlisted_column,
        test_the_production_schema_carries_no_on_time_column_yet,
        test_a_per_session_per_socket_table_is_rejected,
        test_production_schema_has_no_per_session_socket_rows,
        test_accessory_auth_counter_is_rejected,
        test_production_accessory_auth_has_no_counter,
        test_a_log_shaped_table_is_rejected,
        test_production_schema_is_latest_state,
        test_a_second_month_anchor_is_rejected,
        test_production_schema_has_one_month_anchor,
        test_a_count_of_use_is_rejected,
        test_the_window_tables_admit_their_counts_inside_the_window,
        test_a_window_table_holds_no_unlisted_column_and_keeps_its_key,
        test_the_count_exemption_lapses_with_the_window_and_with_any_weak_marker,
        test_the_time_totals_are_counts_of_use_in_a_general_table,
        test_production_schema_window_counts_pass_the_whole_gate,
        test_a_prediction_with_a_horizon_or_any_other_field_is_refused,
        test_predictions_must_be_the_last_table,
        test_the_claims_view_shows_no_location,
        test_production_schema_has_no_count_of_use,
        test_a_raw_module_uid_or_a_loose_ref_is_rejected,
        test_production_schema_holds_no_raw_module_uid,
    ]
    print("SHDR schema gate self-test — OI-EMMC2-07 (no raw accelerometer columns; TIME-01, TIME-02, SEQ-01, CHAN-01, LATTICE-01, AUTH-01, SHAPE-01, MONTH-01, COUNT-01, MODREF-01)")
    print()
    failed = 0
    for t in tests:
        try:
            t()
        except AssertionError as e:
            failed += 1
            print(f"  FAIL  {t.__name__}")
            print(f"        {e}")
        else:
            print(f"  PASS  {t.__name__}")
    print()
    if failed:
        print(f"RESULT: FAIL — {failed}/{len(tests)} self-test(s) failed")
        print("The accelerometer assertion in ci/test_shdr_schema.py is not sound.")
        return 1
    print(f"RESULT: PASS — {len(tests)}/{len(tests)} self-tests passed")
    print("The 'no raw accelerometer columns' and 'no clock' assertions are proven to have teeth.")
    return 0


if __name__ == "__main__":
    sys.exit(_main())
