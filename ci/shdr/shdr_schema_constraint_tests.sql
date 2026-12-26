-- NeurOne SHDR Fleet Schema — LIVE CONSTRAINT TESTS
-- Document: NP-FW-EMMC-002 Rev 1 §G.4 / schema Rev D
-- Revision: A — 2026-08-11; TIME-02 cases added 2026-11-21 for schema Rev F (OI-PRIV-52)
--   and 2026-11-22 for Rev G (manufacture dates, OI-PRIV-58; fixtures moved to the first of a month)
--
-- Runs the Rev D schema against a real PostgreSQL and proves each integrity
-- constraint REJECTS the data it exists to reject. Loading a DDL without error
-- proves only that it parses; it says nothing about whether a CHECK bites, and
-- every constraint below guards a defect that is otherwise SILENT — a regressed
-- lifetime counter, a double-counted mate cycle, a sentinel UID accumulating
-- every empty socket in the fleet. None of those surfaces as a visibly wrong
-- query result, so each one has to be falsified here.
--
-- Each negative case is wrapped so the expected rejection is caught and
-- reported; an UNEXPECTED SUCCESS fails the run. Positive controls confirm the
-- valid form of the same row is accepted, so a constraint cannot pass every
-- rejection test by being uniformly hostile — and, in practice, they are also
-- what caught a malformed bytea literal that had been making reject-cases
-- "pass" for the wrong reason during authoring.
--
-- All bytea values are built with decode(hex,'hex') rather than '\x...'::bytea:
-- the escaped-literal form is sensitive to standard_conforming_strings and to
-- psql variable interpolation, and when it misparses it does so by failing the
-- whole statement — which a reject-case scores as a PASS.
--
-- Usage: ci/run_shdr_constraint_tests.sh   (starts a throwaway cluster)
--   or:  psql -v ON_ERROR_STOP=1 -f ci/shdr/shdr_fleet_schema.sql
--        psql -f ci/shdr/shdr_schema_constraint_tests.sql

\set ON_ERROR_STOP on
\pset pager off

CREATE TEMP TABLE _results (
    id       SERIAL PRIMARY KEY,
    name     TEXT NOT NULL,
    kind     TEXT NOT NULL CHECK (kind IN ('reject', 'accept')),
    passed   BOOLEAN NOT NULL,
    detail   TEXT
);

-- must_reject: the statement is expected to raise. Passing means it raised.
CREATE OR REPLACE FUNCTION must_reject(test_name TEXT, stmt TEXT) RETURNS VOID AS $fn$
BEGIN
    BEGIN
        EXECUTE stmt;
        INSERT INTO _results(name, kind, passed, detail)
        VALUES (test_name, 'reject', FALSE, 'UNEXPECTED SUCCESS - constraint did not fire');
    EXCEPTION WHEN others THEN
        INSERT INTO _results(name, kind, passed, detail)
        VALUES (test_name, 'reject', TRUE, left(SQLERRM, 90));
    END;
END;
$fn$ LANGUAGE plpgsql;

-- must_accept: the valid form of the same row must go in.
CREATE OR REPLACE FUNCTION must_accept(test_name TEXT, stmt TEXT) RETURNS VOID AS $fn$
BEGIN
    BEGIN
        EXECUTE stmt;
        INSERT INTO _results(name, kind, passed, detail) VALUES (test_name, 'accept', TRUE, 'ok');
    EXCEPTION WHEN others THEN
        INSERT INTO _results(name, kind, passed, detail)
        VALUES (test_name, 'accept', FALSE, 'UNEXPECTED REJECTION - ' || left(SQLERRM, 70));
    END;
END;
$fn$ LANGUAGE plpgsql;

-- Hex strings only; every use wraps them in decode(...) and renders with %L.
\set hexA '11111111111111111111111111111111111111111111111111111111111111AA'
\set hexB '22222222222222222222222222222222222222222222222222222222222222BB'
\set refA 'AABBCCDDEEFF0011AABBCCDDEEFF0011'
\set refB 'AABBCCDDEEFF0022AABBCCDDEEFF0022'

INSERT INTO devices (warranty_token, device_model, hw_revision, manufacture_date, factory_id, record_seq)
VALUES (decode(:'hexA','hex'), 'NP-T1-HOME-STD', 'RevC', '2026-01-01', 'FAC01', 1),
       (decode(:'hexB','hex'), 'NP-T1-HOME-STD', 'RevC', '2026-01-01', 'FAC01', 1);

\o /dev/null

-- ===========================================================================
-- SOCKET NUMBERING (NUMBER-1) — socket 0 does not exist
-- ===========================================================================
SELECT must_reject('socket_number = 0 rejected (NUMBER-1; a 0 means a firmware 0-based socket_id leaked past its conversion boundary)',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref) VALUES (%L, 0, %L)',
         decode(:'hexA','hex'), decode(:'refA','hex')));

SELECT must_reject('socket_number = 129 rejected (above the 7-bit major field)',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref) VALUES (%L, 129, %L)',
         decode(:'hexA','hex'), decode(:'refA','hex')));

SELECT must_accept('socket_number = 1 accepted (lowest real socket)',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref, module_part_type) VALUES (%L, 1, %L, %L)',
         decode(:'hexA','hex'), decode(:'refA','hex'), 'T1-A-PBM-BASE'));

-- ===========================================================================
-- MODULE REF (Rev I, OI-PRIV-82 Q5 A) — width
-- ===========================================================================
SELECT must_reject('8-byte module_ref rejected (a raw UID is 8 bytes; a ref is 16)',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref) VALUES (%L, 2, %L)',
         decode(:'hexA','hex'), decode('AABBCCDDEEFF0011','hex')));

SELECT must_reject('15-byte module_ref rejected (an off-length ref aliases one module onto another row)',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref) VALUES (%L, 2, %L)',
         decode(:'hexA','hex'), decode('AABBCCDDEEFF0011AABBCCDDEEFF00','hex')));

SELECT must_accept('NULL module_ref accepted (an empty socket is NULL)',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref) VALUES (%L, 3, NULL)',
         decode(:'hexA','hex')));

-- ===========================================================================
-- OCCUPANCY UNIQUENESS
-- ===========================================================================
SELECT must_reject('second row for the same (device, socket) rejected',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref) VALUES (%L, 1, %L)',
         decode(:'hexA','hex'), decode(:'refB','hex')));

SELECT must_reject('one module in two sockets at once rejected (a ghost occupant)',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref) VALUES (%L, 4, %L)',
         decode(:'hexA','hex'), decode(:'refA','hex')));

SELECT must_accept('the same ref bytes on a DIFFERENT device accepted (refs are per helmet and need not differ)',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref, module_part_type) VALUES (%L, 1, %L, %L)',
         decode(:'hexB','hex'), decode(:'refA','hex'), 'T1-A-PBM-BASE'));

SELECT must_accept('many empty sockets accepted (the partial index must not collide on NULL)',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref) VALUES (%L, 5, NULL), (%L, 6, NULL)',
         decode(:'hexA','hex'), decode(:'hexA','hex')));

-- ===========================================================================
-- module_life — one row per (device, module_ref)
-- ===========================================================================
SELECT must_accept('module_life row accepted',
  format('INSERT INTO module_life (warranty_token, module_ref, module_part_type, module_manufacture_date) VALUES (%L, %L, %L, DATE ''2026-03-01'')',
         decode(:'hexA','hex'), decode(:'refA','hex'), 'T1-A-PBM-BASE'));

SELECT must_reject('duplicate (device, module_ref) row rejected',
  format('INSERT INTO module_life (warranty_token, module_ref, module_part_type, module_manufacture_date) VALUES (%L, %L, %L, DATE ''2026-03-01'')',
         decode(:'hexA','hex'), decode(:'refA','hex'), 'T1-A-PBM-BASE'));

SELECT must_reject('remaining_life_bucket = 5 rejected in module_life (domain is 0..4)',
  format('INSERT INTO module_life (warranty_token, module_ref, module_part_type, module_manufacture_date, remaining_life_bucket) VALUES (%L, %L, %L, DATE ''2026-03-01'', 5)',
         decode(:'hexA','hex'), decode(:'refB','hex'), 'T1-A-PBM-BASE'));

-- ===========================================================================
-- socket_life — socket condition independent of occupancy
-- ===========================================================================
SELECT must_accept('socket_life row accepted for an EMPTY socket (condition outlives occupancy)',
  format('INSERT INTO socket_life (warranty_token, socket_number) VALUES (%L, 7)', decode(:'hexA','hex')));

SELECT must_reject('duplicate socket_life row rejected',
  format('INSERT INTO socket_life (warranty_token, socket_number) VALUES (%L, 7)', decode(:'hexA','hex')));

SELECT must_reject('remaining_life_bucket = 5 rejected (domain is 0..4)',
  format('INSERT INTO socket_life (warranty_token, socket_number, remaining_life_bucket) VALUES (%L, 8, 5)', decode(:'hexA','hex')));

-- ===========================================================================
-- LATEST STATE (Rev I, OI-PRIV-82 Q2 A; REQ-SHDR-24 (a)) — one row per key
-- ===========================================================================
-- A second row for a key is refused, so no general table can accumulate into a
-- per-session or per-event log whatever the writer does. Each refusal has its
-- accept control on another key.
SELECT must_accept('power_telemetry: the device row accepted',
  format('INSERT INTO power_telemetry (warranty_token, supercap_capacitance_f, pd_lowest_watts) VALUES (%L, 22.0, 65)', decode(:'hexA','hex')));
SELECT must_reject('power_telemetry: a second row for the device rejected',
  format('INSERT INTO power_telemetry (warranty_token, supercap_capacitance_f) VALUES (%L, 21.0)', decode(:'hexA','hex')));
SELECT must_reject('power_telemetry: an unknown PD level rejected',
  format('INSERT INTO power_telemetry (warranty_token, supercap_capacitance_f, pd_lowest_watts) VALUES (%L, 22.0, 20)', decode(:'hexB','hex')));

SELECT must_accept('accessory_port_auth: a verdict for slot 1 accepted',
  format('INSERT INTO accessory_port_auth (warranty_token, accessory_slot, auth_failed) VALUES (%L, 1, FALSE)', decode(:'hexA','hex')));
SELECT must_accept('accessory_port_auth: a verdict for slot 2 accepted',
  format('INSERT INTO accessory_port_auth (warranty_token, accessory_slot, auth_failed) VALUES (%L, 2, TRUE)', decode(:'hexA','hex')));
SELECT must_reject('accessory_port_auth: a second verdict for slot 1 rejected (no per-insertion log)',
  format('INSERT INTO accessory_port_auth (warranty_token, accessory_slot, auth_failed) VALUES (%L, 1, TRUE)', decode(:'hexA','hex')));
SELECT must_reject('accessory_port_auth: a negative slot rejected',
  format('INSERT INTO accessory_port_auth (warranty_token, accessory_slot) VALUES (%L, -1)', decode(:'hexA','hex')));

SELECT must_accept('fault_log: fault 0 accepted',
  format('INSERT INTO fault_log (warranty_token, fault_seq, fault_type, fault_source) VALUES (%L, 0, ''WATCHDOG_TIMEOUT'', ''MAIN_PROC'')', decode(:'hexA','hex')));
SELECT must_reject('fault_log: a second row for fault 0 rejected (a resend cannot double a fault)',
  format('INSERT INTO fault_log (warranty_token, fault_seq, fault_type, fault_source) VALUES (%L, 0, ''WATCHDOG_TIMEOUT'', ''MAIN_PROC'')', decode(:'hexA','hex')));

SELECT must_accept('firmware_history: install 0 accepted',
  format('INSERT INTO firmware_history (warranty_token, install_seq, fw_version, safety_mcu_version, install_method) VALUES (%L, 0, ''1.0.0'', ''1.0.0'', ''FACTORY'')', decode(:'hexA','hex')));
SELECT must_reject('firmware_history: a second row for install 0 rejected',
  format('INSERT INTO firmware_history (warranty_token, install_seq, fw_version, safety_mcu_version, install_method) VALUES (%L, 0, ''1.0.1'', ''1.0.0'', ''OTA'')', decode(:'hexA','hex')));

SELECT must_reject('shdr_accel_records: a second row for the device rejected (no per-gap rows, OI-EMMC2-11)',
  format('INSERT INTO shdr_accel_records (warranty_token) VALUES (%L), (%L)', decode(:'hexA','hex'), decode(:'hexA','hex')));
SELECT must_accept('shdr_accel_records: the device row accepted',
  format('INSERT INTO shdr_accel_records (warranty_token, drop_detected) VALUES (%L, TRUE)', decode(:'hexA','hex')));

-- ===========================================================================
-- Rev E — shdr_accel_characterisation (NP-FW-EMMC-002 §H)
--
-- The static gate (ci/test_shdr_schema.py CHAR-01) proves the CHECK clauses are
-- WRITTEN. It cannot prove they FIRE: a predicate with a typo parses fine and
-- passes every name-and-type check while admitting exactly the rows it was
-- written to block. These cases make PostgreSQL the judge.
--
-- The consent case is the one that matters most. §H's whole claim is that an
-- unconsented row is UNSTORABLE rather than merely unsent — i.e. that the
-- guarantee does not depend on the uploader behaving. That claim is only true
-- if the database rejects the INSERT, which is what the first case below
-- asserts.
-- ===========================================================================
SELECT must_reject('characterisation row without consent is rejected',
  format('INSERT INTO shdr_accel_characterisation
            (warranty_token, char_programme_id, char_consent_granted,
             char_consent_epoch, char_record_seq, impact_g_bin_6,
             impact_event_count, gap_index)
          VALUES (%L, 1, FALSE, 1, 1, 1, 1, 0)', decode(:'hexA','hex')));

SELECT must_reject('characterisation row from a closed programme is rejected',
  format('INSERT INTO shdr_accel_characterisation
            (warranty_token, char_programme_id, char_consent_granted,
             char_consent_epoch, char_record_seq, impact_g_bin_6,
             impact_event_count, gap_index)
          VALUES (%L, 2, TRUE, 1, 1, 1, 1, 0)', decode(:'hexA','hex')));

SELECT must_reject('characterisation row with a zero consent epoch is rejected',
  format('INSERT INTO shdr_accel_characterisation
            (warranty_token, char_programme_id, char_consent_granted,
             char_consent_epoch, char_record_seq, impact_g_bin_6,
             impact_event_count, gap_index)
          VALUES (%L, 1, TRUE, 0, 1, 1, 1, 0)', decode(:'hexA','hex')));

-- The expiry, enforced by the database as well as by the firmware. Two writers
-- have to agree that the window is finite; this is the second one.
SELECT must_reject('characterisation row past the record budget is rejected',
  format('INSERT INTO shdr_accel_characterisation
            (warranty_token, char_programme_id, char_consent_granted,
             char_consent_epoch, char_record_seq, impact_g_bin_6,
             impact_event_count, gap_index)
          VALUES (%L, 1, TRUE, 1, 513, 1, 1, 0)', decode(:'hexA','hex')));

SELECT must_reject('characterisation row with a zero record_seq is rejected',
  format('INSERT INTO shdr_accel_characterisation
            (warranty_token, char_programme_id, char_consent_granted,
             char_consent_epoch, char_record_seq, impact_g_bin_6,
             impact_event_count, gap_index)
          VALUES (%L, 1, TRUE, 1, 0, 1, 1, 0)', decode(:'hexA','hex')));

-- Positive controls. Without these the five rejections above could all be
-- satisfied by a table that refuses everything, and a uniformly hostile
-- constraint would score five PASSes while breaking the programme.
SELECT must_accept('a valid characterisation row is accepted',
  format('INSERT INTO shdr_accel_characterisation
            (warranty_token, char_programme_id, char_consent_granted,
             char_consent_epoch, char_record_seq, impact_g_bin_6,
             impact_event_count, gap_index)
          VALUES (%L, 1, TRUE, 1, 1, 1, 1, 0)', decode(:'hexA','hex')));

SELECT must_accept('the last row inside the budget is accepted',
  format('INSERT INTO shdr_accel_characterisation
            (warranty_token, char_programme_id, char_consent_granted,
             char_consent_epoch, char_record_seq, impact_g_bin_6,
             impact_event_count, gap_index)
          VALUES (%L, 1, TRUE, 1, 512, 1, 1, 1)', decode(:'hexA','hex')));

SELECT must_accept('a quiet gap with an empty histogram is accepted',
  format('INSERT INTO shdr_accel_characterisation
            (warranty_token, char_programme_id, char_consent_granted,
             char_consent_epoch, char_record_seq, gap_index)
          VALUES (%L, 1, TRUE, 1, 2, 2)', decode(:'hexA','hex')));

-- ===========================================================================
-- TIME-02 (schema Rev F, OI-PRIV-52) — every month anchor refuses a day
-- (since Rev I, OI-PRIV-82 Q3 A, the only ones are devices.last_seen_month and
-- the characterisation window's ingest_month)
-- ===========================================================================
-- A DEFAULT applies only when the insert omits the column. Each table below is
-- given an explicit day-precise date (refused) and the first of that month (the
-- accept control, so a refusal cannot be for some other reason).
SELECT must_reject('devices: day-granular last_seen_month rejected',
  format('INSERT INTO devices (warranty_token, device_model, hw_revision, manufacture_date, factory_id, record_seq, last_seen_month) VALUES (%L, ''NP-T1-HOME-STD'', ''RevC'', ''2026-01-01'', ''FAC01'', 1, DATE ''2026-08-11'')',
         decode('33333333333333333333333333333333333333333333333333333333333333CC','hex')));
SELECT must_accept('devices: month-truncated last_seen_month accepted',
  format('INSERT INTO devices (warranty_token, device_model, hw_revision, manufacture_date, factory_id, record_seq, last_seen_month) VALUES (%L, ''NP-T1-HOME-STD'', ''RevC'', ''2026-01-01'', ''FAC01'', 1, DATE ''2026-08-01'')',
         decode('44444444444444444444444444444444444444444444444444444444444444DD','hex')));

SELECT must_reject('shdr_accel_characterisation: day-granular ingest_month rejected',
  format('INSERT INTO shdr_accel_characterisation (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch, char_record_seq, gap_index, ingest_month) VALUES (%L, 1, TRUE, 1, 400, 900, DATE ''2026-08-11'')', decode(:'hexA','hex')));

SELECT must_accept('shdr_accel_characterisation: month-truncated ingest_month accepted',
  format('INSERT INTO shdr_accel_characterisation (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch, char_record_seq, gap_index, ingest_month) VALUES (%L, 1, TRUE, 1, 400, 900, DATE ''2026-08-01'')', decode(:'hexA','hex')));

-- ===========================================================================
-- record_seq (schema Rev J, OI-PRIV-123 (1)) — required, from 1
-- ===========================================================================
SELECT must_reject('devices: a row without record_seq rejected (an upload could not be placed among the others)',
  format('INSERT INTO devices (warranty_token, device_model, hw_revision, manufacture_date, factory_id) VALUES (%L, ''NP-T1-HOME-STD'', ''RevC'', ''2026-01-01'', ''FAC01'')',
         decode('77777777777777777777777777777777777777777777777777777777777777A1','hex')));
SELECT must_reject('devices: record_seq 0 rejected (the first record is 1)',
  format('INSERT INTO devices (warranty_token, device_model, hw_revision, manufacture_date, factory_id, record_seq) VALUES (%L, ''NP-T1-HOME-STD'', ''RevC'', ''2026-01-01'', ''FAC01'', 0)',
         decode('77777777777777777777777777777777777777777777777777777777777777A2','hex')));

-- ===========================================================================
-- TIME-02, schema Rev G (OI-PRIV-58) — the manufacture dates refuse a day too
-- ===========================================================================
SELECT must_reject('devices: day-granular manufacture_date rejected',
  format('INSERT INTO devices (warranty_token, device_model, hw_revision, manufacture_date, factory_id, record_seq) VALUES (%L, ''NP-T1-HOME-STD'', ''RevC'', ''2026-01-15'', ''FAC01'', 1)',
         decode('55555555555555555555555555555555555555555555555555555555555555EE','hex')));
SELECT must_accept('devices: month-truncated manufacture_date accepted',
  format('INSERT INTO devices (warranty_token, device_model, hw_revision, manufacture_date, factory_id, record_seq) VALUES (%L, ''NP-T1-HOME-STD'', ''RevC'', ''2026-01-01'', ''FAC01'', 1)',
         decode('66666666666666666666666666666666666666666666666666666666666666FF','hex')));
SELECT must_reject('module_life: day-granular module_manufacture_date rejected',
  format('INSERT INTO module_life (warranty_token, module_ref, module_part_type, module_manufacture_date) VALUES (%L, %L, ''PBM_HEX'', DATE ''2026-01-15'')',
         decode(:'hexA','hex'), decode('AABBCCDDEEFF0098AABBCCDDEEFF0098','hex')));
SELECT must_accept('module_life: month-truncated module_manufacture_date accepted',
  format('INSERT INTO module_life (warranty_token, module_ref, module_part_type, module_manufacture_date) VALUES (%L, %L, ''PBM_HEX'', DATE ''2026-01-01'')',
         decode(:'hexA','hex'), decode('AABBCCDDEEFF0099AABBCCDDEEFF0099','hex')));

-- ===========================================================================
-- Rev K — the window's exact counts (REQ-SHDR-25; OI-PRIV-82 Q4a A)
-- ===========================================================================
SELECT must_accept('char_device_counts: an opted-in device''s counts accepted',
  format('INSERT INTO char_device_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch, usb_c_insertion_count, intranasal_sleeve_count) VALUES (%L, 1, TRUE, 1, 4000000000, 12)',
         decode(:'hexA','hex')));
SELECT must_reject('char_device_counts: a second row for one device rejected (latest state)',
  format('INSERT INTO char_device_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch) VALUES (%L, 1, TRUE, 1)',
         decode(:'hexA','hex')));
SELECT must_reject('char_device_counts: consent not granted rejected (unstorable)',
  format('INSERT INTO char_device_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch) VALUES (%L, 1, FALSE, 1)',
         decode(:'hexB','hex')));
SELECT must_reject('char_device_counts: another programme rejected',
  format('INSERT INTO char_device_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch) VALUES (%L, 2, TRUE, 1)',
         decode(:'hexB','hex')));
SELECT must_reject('char_device_counts: consent epoch 0 rejected',
  format('INSERT INTO char_device_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch) VALUES (%L, 1, TRUE, 0)',
         decode(:'hexB','hex')));
SELECT must_reject('char_device_counts: a negative count rejected',
  format('INSERT INTO char_device_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch, supercap_cycle_count) VALUES (%L, 1, TRUE, 1, -1)',
         decode(:'hexB','hex')));
SELECT must_accept('char_socket_counts: a socket''s mating cycles accepted',
  format('INSERT INTO char_socket_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch, socket_number, socket_mate_cycles_observed) VALUES (%L, 1, TRUE, 1, 7, 312)',
         decode(:'hexA','hex')));
SELECT must_reject('char_socket_counts: a second row for one socket rejected (latest state)',
  format('INSERT INTO char_socket_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch, socket_number, socket_mate_cycles_observed) VALUES (%L, 1, TRUE, 1, 7, 313)',
         decode(:'hexA','hex')));
SELECT must_reject('char_socket_counts: socket 0 rejected',
  format('INSERT INTO char_socket_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch, socket_number, socket_mate_cycles_observed) VALUES (%L, 1, TRUE, 1, 0, 1)',
         decode(:'hexA','hex')));
SELECT must_accept('char_module_counts: a module''s counts and exposure totals accepted',
  format('INSERT INTO char_module_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch, module_ref, module_session_count, module_seconds_used) VALUES (%L, 1, TRUE, 1, %L, 40, 72000)',
         decode(:'hexA','hex'), decode(:'refA','hex')));
SELECT must_reject('char_module_counts: a second row for one module rejected (latest state)',
  format('INSERT INTO char_module_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch, module_ref) VALUES (%L, 1, TRUE, 1, %L)',
         decode(:'hexA','hex'), decode(:'refA','hex')));
SELECT must_reject('char_module_counts: an 8-byte raw UID in module_ref rejected',
  format('INSERT INTO char_module_counts (warranty_token, char_programme_id, char_consent_granted, char_consent_epoch, module_ref) VALUES (%L, 1, TRUE, 1, %L)',
         decode(:'hexA','hex'), decode('0123456789ABCDEF','hex')));

-- ===========================================================================
-- Rev K — predictions (REQ-SHDR-26; OI-PRIV-82 Q8 A)
-- ===========================================================================
SELECT must_accept('predictions: a helmet-level prediction accepted',
  format('INSERT INTO predictions (warranty_token, part_kind, part_type, fault_type, model_version) VALUES (%L, ''HELMET'', ''SUPERCAP'', ''capacitance_low'', ''p1-0'')',
         decode(:'hexA','hex')));
SELECT must_accept('predictions: a socket prediction accepted',
  format('INSERT INTO predictions (warranty_token, part_kind, part_type, socket_number, fault_type, model_version) VALUES (%L, ''SOCKET'', ''SOCKET'', 12, ''contact_wear'', ''p1-0'')',
         decode(:'hexA','hex')));
SELECT must_reject('predictions: the same helmet-level prediction twice rejected (one row per part and fault)',
  format('INSERT INTO predictions (warranty_token, part_kind, part_type, fault_type, model_version) VALUES (%L, ''HELMET'', ''SUPERCAP'', ''capacitance_low'', ''p1-1'')',
         decode(:'hexA','hex')));
SELECT must_reject('predictions: a socket prediction with no socket rejected',
  format('INSERT INTO predictions (warranty_token, part_kind, part_type, fault_type, model_version) VALUES (%L, ''SOCKET'', ''SOCKET'', ''contact_wear'', ''p1-0'')',
         decode(:'hexA','hex')));
SELECT must_reject('predictions: a helmet-level prediction naming a slot rejected',
  format('INSERT INTO predictions (warranty_token, part_kind, part_type, accessory_slot, fault_type, model_version) VALUES (%L, ''HELMET'', ''EMMC'', 9, ''wear'', ''p1-0'')',
         decode(:'hexA','hex')));
SELECT must_reject('predictions: a module prediction with no module_ref rejected',
  format('INSERT INTO predictions (warranty_token, part_kind, part_type, fault_type, model_version) VALUES (%L, ''MODULE'', ''T1-A-PBM-BASE'', ''derate'', ''p1-0'')',
         decode(:'hexA','hex')));
SELECT must_reject('predictions: a module prediction naming a socket rejected (a module moves)',
  format('INSERT INTO predictions (warranty_token, part_kind, part_type, socket_number, module_ref, fault_type, model_version) VALUES (%L, ''MODULE'', ''T1-A-PBM-BASE'', 12, %L, ''derate'', ''p1-0'')',
         decode(:'hexA','hex'), decode(:'refA','hex')));
SELECT must_reject('predictions: a raw 8-byte UID as module_ref rejected',
  format('INSERT INTO predictions (warranty_token, part_kind, part_type, module_ref, fault_type, model_version) VALUES (%L, ''MODULE'', ''T1-A-PBM-BASE'', %L, ''derate'', ''p1-0'')',
         decode(:'hexA','hex'), decode('0123456789ABCDEF','hex')));
SELECT must_accept('predictions: a module prediction by module_ref accepted',
  format('INSERT INTO predictions (warranty_token, part_kind, part_type, module_ref, fault_type, model_version) VALUES (%L, ''MODULE'', ''T1-A-PBM-BASE'', %L, ''derate'', ''p1-0'')',
         decode(:'hexA','hex'), decode(:'refA','hex')));
SELECT must_accept('predictions_for_claims: the claims view reads no socket, slot or module',
  $q$DO $d$ BEGIN
     IF EXISTS (SELECT 1 FROM information_schema.columns WHERE table_name = 'predictions_for_claims'
                AND column_name IN ('socket_number', 'accessory_slot', 'module_ref')) THEN RAISE EXCEPTION 'location in the claims view'; END IF;
     IF (SELECT count(*) FROM predictions_for_claims) <> 3 THEN RAISE EXCEPTION 'the view does not show every prediction'; END IF;
   END $d$$q$);

-- ===========================================================================
-- Referential integrity + the no-join boundary
-- ===========================================================================
SELECT must_reject('telemetry for an unknown warranty_token rejected',
  format('INSERT INTO module_inventory (warranty_token, socket_number, module_ref) VALUES (%L, 1, NULL)',
         decode('DEADBEEF00000000000000000000000000000000000000000000000000000000','hex')));

-- ===========================================================================
-- Report
-- ===========================================================================
\o
\echo ''
\echo 'NeurOne SHDR Rev K - live constraint tests (real PostgreSQL)'
\echo ''

SELECT CASE WHEN passed THEN '  PASS  ' ELSE '  FAIL  ' END || rpad(kind, 8) || name ||
       CASE WHEN passed THEN '' ELSE E'\n          <<< ' || detail END AS result
FROM _results ORDER BY id;

\echo ''
SELECT format('RESULT: %s - %s/%s passed (%s reject-cases, %s accept-cases)',
              CASE WHEN bool_and(passed) THEN 'PASS' ELSE 'FAIL' END,
              count(*) FILTER (WHERE passed), count(*),
              count(*) FILTER (WHERE kind = 'reject'),
              count(*) FILTER (WHERE kind = 'accept')) AS summary
FROM _results;

-- Non-zero psql exit when anything failed, so CI can gate on it.
\set ON_ERROR_STOP on
DO $blk$
DECLARE bad INT;
BEGIN
    SELECT count(*) INTO bad FROM _results WHERE NOT passed;
    IF bad > 0 THEN
        RAISE EXCEPTION '% constraint test(s) failed', bad;
    END IF;
END $blk$;
