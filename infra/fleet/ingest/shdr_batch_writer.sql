-- NeurOne SHDR fleet ingest — batch writer (OI-PRIV-76, REQ-SHDR-14)
-- Document: NP-INFRA-001 §3.4 (the batching is the deployment rule there)
-- Loads AFTER ci/shdr/shdr_fleet_schema.sql (schema Rev G), into the same database. The ingest service
-- (infra/fleet/ingest, Rust) is its only caller; ci/test_shdr_batch_writer.py drives it directly.
--
-- WHAT THIS REMOVES. PostgreSQL gives every row a transaction ID (xmin, assigned in commit order across the
-- whole database) and a physical position (ctid, roughly insert order). An ingest that writes each upload in its
-- own transaction leaves xmin ordering every device's dockings within a month, and groups one docking's rows
-- across every table; an outside time anchor (ingest logs, WAL or backup times) turns that order into roughly
-- day-level time beside warranty_token. Schema Rev G removed the sequences (REQ-SHDR-11 (c)); these system
-- columns cannot be removed, so the ingest gives them nothing to say.
--
-- HOW, IN FOUR PARTS.
--   1. STAGING IS SEALED. Each upload arrives, is checked (np_batch_load into this session's temporary tables,
--      which carry the SHDR tables' constraints), and is stored as ONE row of np_stage.sealed: the month and an
--      AES-256-GCM ciphertext the ingest service sealed under that month's key (the shared core's sealValue,
--      CLAUDE.md §22). The key is a file the service holds and the database never sees. np_stage.sealed is an
--      ordinary logged table, so it survives a crash; its rows, the WAL, replicas and backups hold arrival order
--      and arrival time of ciphertext that names no device and no table (padded to 1 KiB, the granularity the
--      Oblivious HTTP relay already shows, NP-INFRA-001 §3.3b). When the month's batch is written the service
--      destroys the key, and every copy of the staged records, wherever it is, is unreadable.
--   2. THE BATCH IS A CLOSED CALENDAR MONTH, WRITTEN IN ONE TRANSACTION. The service opens every sealed row of
--      the month, shuffles the uploads, loads them into this session's temporary tables (never written to the
--      WAL), and calls np_batch_write(month), which writes them into the SHDR tables in random order
--      (INSERT … SELECT … ORDER BY random()), sets every month column to the batch month, records the month in
--      np_stage.batches and deletes the month's sealed rows. Every row the batch writes carries one xmin, and
--      ctid order carries nothing. A batch's xmin then says exactly what ingest_month says (REQ-SHDR-11 holds
--      nothing finer than a month); a batch closed by a count would split a month at a moment set by traffic.
--   3. MERGES IGNORE ARRIVAL ORDER. A device that uploads more than once in a month, or whose older upload
--      arrives after a newer one, is merged by its own counters. Every upload carries exactly one devices row,
--      and its (session_count, usb_c_insertion_count) orders that device's uploads: both are grow-only, and a
--      docking is a USB-C insertion, so two dockings never share the pair. For the tables that hold one row
--      per key (the "snapshot" tables), each key takes its row from the newest upload that carries it, and an
--      upload older than the newest one already stored for its device changes no snapshot row. Grow-only
--      counters also merge by GREATEST, so they never move back (module_life's trigger enforces it).
--   4. A RESENT UPLOAD WRITES NOTHING (OI-PRIV-76 (d)). The phone keeps its record after any answer that is not
--      2xx, so an upload whose 200 was lost is sent again: in the same month (two sealed rows of one upload) or in
--      the next (the first already written). The snapshot tables and the devices row merge a copy harmlessly, but
--      twelve append tables (power_telemetry, fault_log, storage_health and nine others) have no natural key, and
--      would hold the record twice. Part 3's pair names an upload, so a copy is found by it: within the batch, by
--      two uploads with one device's same pair; across batches, by an upload whose pair is the one the device's
--      stored row holds. Either is dropped before anything is written. Nothing is added to the database to do
--      this: no column, no digest, no sequence, nothing that orders or dates a row.
--      WHY NOT A DIGEST OF THE RECORD, checked when it is staged. A plain digest stored beside the sealed row
--      outlives the month key: anyone who later rebuilds a record from the SHDR tables, which hold every value in
--      it, can match the digest to a staged row in an old backup or WAL segment, and so to that row's arrival
--      time, which is exactly what destroying the key removes. A digest keyed under the month key avoids that, but
--      only within the month (the key is gone at the batch), so the next-month case would still need this check.
--      LEFT: an upload older than the device's newest written one, sent again after the newer one was written (a
--      phone whose answer was lost resends it after a second phone's newer record reached a batch), is not told
--      from an older upload never written, which must write its append rows; it is written twice. Telling them
--      apart needs every written pair kept per device, which records how many dockings each month held.
--
-- NO SUBTRANSACTIONS. Nothing below catches an exception around a write (no BEGIN … EXCEPTION, no SAVEPOINT):
-- a subtransaction has its own xid, so rows written inside it would carry their own xmin and the single-xmin
-- property would be gone. A record that cannot be merged is skipped by a filter and counted, never caught.
--
-- WHAT THIS DOES NOT DO: parse the SHDR record (the service does: src/record.rs, NP-FW-HUB-001 §6.12), hold or destroy
-- keys (the service), or check the server's settings (the service, at start; NP-INFRA-001 §3.4).

CREATE SCHEMA IF NOT EXISTS np_stage;
REVOKE ALL ON SCHEMA np_stage FROM PUBLIC;

-- One row per staged upload: the month it arrived in and the sealed record. Nothing else: no device, no table,
-- no size beyond the padded ciphertext length, no key.
CREATE TABLE IF NOT EXISTS np_stage.sealed (
    month   DATE  NOT NULL CHECK (month = DATE_TRUNC('month', month)::date),
    sealed  BYTEA NOT NULL CHECK (octet_length(sealed) >= 28)   -- 12-byte nonce + ciphertext + 16-byte tag
);
CREATE INDEX IF NOT EXISTS np_stage_sealed_month ON np_stage.sealed (month);
REVOKE ALL ON np_stage.sealed FROM PUBLIC;

-- The months whose batch is written. The service destroys a month's key only once its month is here, and
-- np_batch_write refuses a month that is.
CREATE TABLE IF NOT EXISTS np_stage.batches (
    month DATE PRIMARY KEY CHECK (month = DATE_TRUNC('month', month)::date)
);
REVOKE ALL ON np_stage.batches FROM PUBLIC;

-- THE MONTH BOUNDARY. A staging transaction holds a shared lock on its month; the batch for a month takes it
-- exclusively before reading the month's sealed rows. A staging transaction that began before midnight therefore
-- finishes before its month's batch reads, and one that would stage into a month already written is refused
-- (the phone keeps its record and sends it at its next connection, into an open month). Without this, a sealed
-- row committed after the batch read would be deleted unread, or left under a key already destroyed.
CREATE OR REPLACE FUNCTION np_month_lock_key(p_month DATE)
RETURNS INT LANGUAGE sql IMMUTABLE AS $$ SELECT to_char(p_month, 'YYYYMM')::int $$;

-- Called first in every staging transaction, with the month the upload arrived in (the service passes the
-- database's own current month). Returns the month to seal under.
CREATE OR REPLACE FUNCTION np_stage_begin(p_month DATE)
RETURNS DATE LANGUAGE plpgsql AS $$
BEGIN
    PERFORM np_check_month(p_month);
    PERFORM pg_advisory_xact_lock_shared(hashtext('np_stage'), np_month_lock_key(p_month));
    IF EXISTS (SELECT 1 FROM np_stage.batches b WHERE b.month = p_month) THEN
        RAISE EXCEPTION 'the batch for month % is already written; staging into it is refused', p_month;
    END IF;
    RETURN p_month;
END $$;

-- Called first in the batch's transaction: takes the month exclusively and returns its sealed rows. The rows
-- come back in physical order, which is arrival order; the service shuffles them before loading.
CREATE OR REPLACE FUNCTION np_batch_open(p_month DATE)
RETURNS SETOF BYTEA LANGUAGE plpgsql AS $$
BEGIN
    PERFORM np_check_month(p_month);
    PERFORM pg_advisory_xact_lock(hashtext('np_stage'), np_month_lock_key(p_month));
    RETURN QUERY SELECT s.sealed FROM np_stage.sealed s WHERE s.month = p_month;
END $$;

-- Every SHDR table, and how the batch writes it. ci/test_shdr_batch_writer.py requires this to name every
-- table in the schema, so a table added to the schema cannot be silently left out.
--   devices  : one row per device, counters by GREATEST (below).
--   snapshot : one row per key; the newest upload carrying the key wins (keys, grow-only columns, month column).
--   append   : one row per record; a re-delivered record that hits a UNIQUE key is skipped.
CREATE OR REPLACE FUNCTION np_batch_tables()
RETURNS TABLE (target TEXT, kind TEXT, keys TEXT[], grow TEXT[], month_col TEXT, write_order INT)
LANGUAGE sql IMMUTABLE AS $$
    VALUES
        ('devices',                     'devices',  ARRAY['warranty_token'], NULL::text[], 'last_seen_month', 1),
        ('module_life',                 'snapshot', ARRAY['warranty_token','module_uid'],
             ARRAY['module_session_count','module_mate_cycles_observed','distinct_socket_count'], 'last_seen_month', 2),
        ('module_inventory',            'snapshot', ARRAY['warranty_token','socket_number'],
             ARRAY['placement_index'], 'last_seen_month', 2),
        ('socket_life',                 'snapshot', ARRAY['warranty_token','socket_number'],
             ARRAY['socket_mate_cycles_observed','distinct_module_count'], 'last_seen_month', 2),
        ('socket_part_type_wear',       'snapshot', ARRAY['warranty_token','socket_number','module_part_type'],
             ARRAY['mate_cycles','distinct_module_count','occupancy_session_count'], 'last_seen_month', 2),
        ('consumable_counts',           'snapshot', ARRAY['warranty_token'], ARRAY[]::text[], NULL, 2),
        ('module_rotation_advice',      'snapshot', ARRAY['warranty_token','module_uid','advice_index'],
             ARRAY['snooze_count'], 'ingest_month', 2),
        ('firmware_history',            'append',   NULL, NULL, 'ingest_month', 3),
        ('ota_events',                  'append',   NULL, NULL, 'ingest_month', 3),
        ('module_placement_events',     'append',   NULL, NULL, 'ingest_month', 3),
        ('pbm_module_telemetry',        'append',   NULL, NULL, 'ingest_month', 3),
        ('emf_shielding_telemetry',     'append',   NULL, NULL, 'ingest_month', 3),
        ('module_thermal_telemetry',    'append',   NULL, NULL, 'ingest_month', 3),
        ('hub_thermal_telemetry',       'append',   NULL, NULL, 'ingest_month', 3),
        ('power_telemetry',             'append',   NULL, NULL, 'ingest_month', 3),
        ('accessory_auth_log',          'append',   NULL, NULL, 'ingest_month', 3),
        ('calibration_history',         'append',   NULL, NULL, 'ingest_month', 3),
        ('eeg_impedance_trend',         'append',   NULL, NULL, 'ingest_month', 3),
        ('shdr_accel_records',          'append',   NULL, NULL, 'ingest_month', 3),
        ('shdr_accel_characterisation', 'append',   NULL, NULL, 'ingest_month', 3),
        ('irlt_telemetry',              'append',   NULL, NULL, 'ingest_month', 3),
        ('fault_log',                   'append',   NULL, NULL, 'ingest_month', 3),
        ('storage_health',              'append',   NULL, NULL, 'ingest_month', 3)
$$;

CREATE OR REPLACE FUNCTION np_check_month(p_month DATE)
RETURNS VOID LANGUAGE plpgsql IMMUTABLE AS $$
BEGIN
    IF p_month IS NULL OR p_month <> DATE_TRUNC('month', p_month)::date THEN
        RAISE EXCEPTION 'a batch month is the first of a month, got %', p_month;
    END IF;
END $$;

-- The target's columns a record supplies: every column but the random key, which the target draws afresh.
CREATE OR REPLACE FUNCTION np_batch_columns(p_target TEXT)
RETURNS TEXT[] LANGUAGE sql STABLE AS $$
    SELECT array_agg(column_name::text ORDER BY ordinal_position)
      FROM information_schema.columns
     WHERE table_schema = 'public' AND table_name = p_target AND column_name <> 'id'
$$;

-- This session's input tables, one per SHDR table, named pg_temp.np_in_<table>: the target's columns, defaults
-- and CHECKs, plus np_upload (which upload a row came from). Temporary tables are never written to the WAL, are
-- visible to this session only, and are emptied at the end of every transaction, committed or not.
CREATE OR REPLACE FUNCTION np_batch_begin()
RETURNS VOID LANGUAGE plpgsql AS $$
DECLARE
    t RECORD;
BEGIN
    FOR t IN SELECT target FROM np_batch_tables() LOOP
        EXECUTE format(
            'CREATE TEMP TABLE IF NOT EXISTS %I (LIKE public.%I INCLUDING DEFAULTS INCLUDING CONSTRAINTS, '
            'np_upload INT NOT NULL) ON COMMIT DELETE ROWS', 'np_in_' || t.target, t.target);
    END LOOP;
END $$;

-- A row expression of the temporary table's column defaults, in column order (NULL where a column has none).
CREATE OR REPLACE FUNCTION np_default_row(p_temp TEXT)
RETURNS TEXT LANGUAGE sql STABLE AS $$
    SELECT format('ROW(%s)::pg_temp.%I',
                  string_agg(COALESCE(pg_get_expr(d.adbin, d.adrelid), 'NULL') || '::' || format_type(a.atttypid, a.atttypmod),
                             ', ' ORDER BY a.attnum),
                  p_temp)
      FROM pg_attribute a
      LEFT JOIN pg_attrdef d ON d.adrelid = a.attrelid AND d.adnum = a.attnum
     WHERE a.attrelid = to_regclass('pg_temp.' || quote_ident(p_temp)) AND a.attnum > 0 AND NOT a.attisdropped
$$;

-- Loads one upload into the input tables, refusing a record that is not one well-formed upload:
--   {"devices": [ {…} ], "<table>": [ {…}, … ], …}
-- exactly one devices row; every row's warranty_token equal to it; no table outside np_batch_tables(); no
-- column the table does not have; and the tables' own NOT NULL and CHECK constraints. Called once when an
-- upload arrives (the check before it is sealed) and once per upload when its month is written.
CREATE OR REPLACE FUNCTION np_batch_load(p_upload INT, p_record JSONB)
RETURNS VOID LANGUAGE plpgsql AS $$
DECLARE
    tbl    TEXT;
    rows_  JSONB;
    cols   TEXT[];
    token  TEXT;
    bad    TEXT;
BEGIN
    IF jsonb_typeof(p_record) <> 'object' THEN
        RAISE EXCEPTION 'an upload is a JSON object of tables';
    END IF;
    IF jsonb_typeof(p_record->'devices') <> 'array' OR jsonb_array_length(p_record->'devices') <> 1 THEN
        RAISE EXCEPTION 'an upload carries exactly one devices row';
    END IF;
    token := p_record->'devices'->0->>'warranty_token';
    IF token IS NULL THEN
        RAISE EXCEPTION 'the devices row has no warranty_token';
    END IF;
    FOR tbl, rows_ IN SELECT key, value FROM jsonb_each(p_record) LOOP
        IF NOT EXISTS (SELECT 1 FROM np_batch_tables() b WHERE b.target = tbl) THEN
            RAISE EXCEPTION 'an upload names a table the SHDR schema does not have';
        END IF;
        IF jsonb_typeof(rows_) <> 'array' THEN
            RAISE EXCEPTION 'each table in an upload is an array of rows';
        END IF;
        cols := np_batch_columns(tbl);
        SELECT k INTO bad FROM jsonb_array_elements(rows_) r, jsonb_object_keys(r) k
         WHERE k <> ALL (cols) LIMIT 1;
        IF bad IS NOT NULL THEN
            RAISE EXCEPTION 'an upload names a column its table does not have';
        END IF;
        IF EXISTS (SELECT 1 FROM jsonb_array_elements(rows_) r WHERE r->>'warranty_token' IS DISTINCT FROM token) THEN
            RAISE EXCEPTION 'every row of an upload carries the upload''s warranty_token';
        END IF;
        -- A column the row leaves out takes the table's default, as an INSERT that omits it would: the base
        -- record holds each column's default expression (NULL where there is none) and the row overrides it.
        EXECUTE format('INSERT INTO pg_temp.%1$I (%2$s, np_upload) SELECT %3$s, $1 FROM jsonb_array_elements($2) r, '
                       'LATERAL jsonb_populate_record(%4$s, r) x',
                       'np_in_' || tbl,
                       (SELECT string_agg(format('%I', c), ', ') FROM unnest(cols) c),
                       (SELECT string_agg(format('x.%I', c), ', ') FROM unnest(cols) c),
                       np_default_row('np_in_' || tbl))
            USING p_upload, rows_;
    END LOOP;
END $$;

-- Picks, for every key of a snapshot table, the row from the newest upload that carries it, and keeps it only
-- if that upload is not older than the newest upload already stored for its device. Leaves the candidates in
-- pg_temp.np_cand_<table>, in random order. "Newest" is the device's own (session_count,
-- usb_c_insertion_count); a true tie is the same upload delivered twice, and np_upload (a number the service
-- assigns after shuffling) breaks it, so the choice is never arrival order.
CREATE OR REPLACE FUNCTION np_snapshot_candidates(p_target TEXT, p_keys TEXT[])
RETURNS VOID LANGUAGE plpgsql AS $$
DECLARE
    k TEXT := (SELECT string_agg(format('c.%I', x), ', ') FROM unnest(p_keys) x);
BEGIN
    EXECUTE format('DROP TABLE IF EXISTS pg_temp.%I', 'np_cand_' || p_target);
    EXECUTE format($q$
        CREATE TEMP TABLE %1$I ON COMMIT DROP AS
        SELECT * FROM (
            SELECT DISTINCT ON (%2$s) c.*, u.sessions AS np_s, u.insertions AS np_i
              FROM pg_temp.%3$I c JOIN pg_temp.np_uploads u USING (np_upload)
             ORDER BY %2$s, u.sessions DESC, u.insertions DESC, c.np_upload
        ) x
        WHERE NOT EXISTS (SELECT 1 FROM pg_temp.np_prior p
                           WHERE p.warranty_token = x.warranty_token
                             AND (x.np_s, x.np_i) < (p.sessions, p.insertions))
        ORDER BY random()
    $q$, 'np_cand_' || p_target, k, 'np_in_' || p_target);
END $$;

-- Applies the candidates that pass p_filter: an existing key is updated (grow-only columns by GREATEST, the
-- month column by GREATEST with the batch month, every other column from the candidate); an absent key is
-- inserted. Returns the rows changed.
CREATE OR REPLACE FUNCTION np_snapshot_apply(p_target TEXT, p_keys TEXT[], p_grow TEXT[], p_month_col TEXT,
                                             p_month DATE, p_filter TEXT DEFAULT 'true')
RETURNS BIGINT LANGUAGE plpgsql AS $$
DECLARE
    cols  TEXT[] := np_batch_columns(p_target);
    sets  TEXT;
    match TEXT := (SELECT string_agg(format('t.%1$I = c.%1$I', x), ' AND ') FROM unnest(p_keys) x);
    ins   TEXT;
    n_up  BIGINT;
    n_in  BIGINT;
BEGIN
    SELECT string_agg(
             CASE WHEN c = ANY (p_grow) THEN format('%1$I = GREATEST(t.%1$I, c.%1$I)', c)
                  WHEN c = p_month_col  THEN format('%1$I = GREATEST(t.%1$I, $1)', c)
                  ELSE format('%1$I = c.%1$I', c) END, ', ')
      INTO sets FROM unnest(cols) c WHERE c <> ALL (p_keys);
    SELECT string_agg(CASE WHEN c = p_month_col THEN '$1' ELSE format('c.%I', c) END, ', ')
      INTO ins FROM unnest(cols) c;

    IF sets IS NOT NULL THEN
        EXECUTE format('UPDATE public.%I t SET %s FROM pg_temp.%I c WHERE %s AND (%s)',
                       p_target, sets, 'np_cand_' || p_target, match, p_filter) USING p_month;
        GET DIAGNOSTICS n_up = ROW_COUNT;
    ELSE
        n_up := 0;
    END IF;
    EXECUTE format($q$
        INSERT INTO public.%1$I (%2$s)
        SELECT %3$s FROM pg_temp.%4$I c
         WHERE (%5$s) AND NOT EXISTS (SELECT 1 FROM public.%1$I t WHERE %6$s)
         ORDER BY random()
        ON CONFLICT DO NOTHING
    $q$, p_target, (SELECT string_agg(format('%I', c), ', ') FROM unnest(cols) c), ins,
         'np_cand_' || p_target, p_filter, match) USING p_month;
    GET DIAGNOSTICS n_in = ROW_COUNT;
    RETURN n_up + n_in;
END $$;

-- Writes one closed month's batch from this session's input tables. Run it in the transaction that loaded them
-- (the batch is the transaction): all or nothing, and on failure the month's sealed rows are kept for a retry.
-- Returns one row per table: rows loaded for it, and rows written or changed.
CREATE OR REPLACE FUNCTION np_batch_write(p_month DATE)
RETURNS TABLE (target TEXT, loaded BIGINT, written BIGINT)
LANGUAGE plpgsql AS $$
DECLARE
    t      RECORD;
    cols   TEXT[];
    sel    TEXT;
    n_in   BIGINT;
    n_out  BIGINT;
BEGIN
    PERFORM np_check_month(p_month);
    -- A batch is a whole calendar month: an open month is never written, so no batch boundary falls inside one.
    IF p_month >= DATE_TRUNC('month', NOW())::date THEN
        RAISE EXCEPTION 'month % has not closed; a batch is written only after its month ends', p_month;
    END IF;
    IF EXISTS (SELECT 1 FROM np_stage.batches b WHERE b.month = p_month) THEN
        RAISE EXCEPTION 'the batch for month % is already written', p_month;
    END IF;
    IF to_regclass('pg_temp.np_in_devices') IS NULL THEN
        RAISE EXCEPTION 'np_batch_begin() was not called in this session';
    END IF;
    PERFORM pg_advisory_xact_lock(hashtext('np_stage'), np_month_lock_key(p_month));
    -- Every sealed row of the month is one upload, and every upload carries one devices row: the batch must have
    -- loaded them all, because the month's sealed rows are deleted below whether they were loaded or not.
    IF (SELECT count(*) FROM pg_temp.np_in_devices)
       <> (SELECT count(*) FROM np_stage.sealed s WHERE s.month = p_month) THEN
        RAISE EXCEPTION 'the batch for month % loaded % uploads but % are sealed; nothing written',
            p_month, (SELECT count(*) FROM pg_temp.np_in_devices),
            (SELECT count(*) FROM np_stage.sealed s WHERE s.month = p_month);
    END IF;

    -- Each upload's order key, and each device's newest upload already stored (taken before devices changes).
    DROP TABLE IF EXISTS pg_temp.np_uploads;
    CREATE TEMP TABLE np_uploads ON COMMIT DROP AS
        SELECT np_upload, warranty_token, session_count AS sessions, usb_c_insertion_count AS insertions
          FROM pg_temp.np_in_devices;
    DROP TABLE IF EXISTS pg_temp.np_prior;
    CREATE TEMP TABLE np_prior ON COMMIT DROP AS
        SELECT d.warranty_token, d.session_count AS sessions, d.usb_c_insertion_count AS insertions
          FROM public.devices d WHERE d.warranty_token IN (SELECT u.warranty_token FROM pg_temp.np_uploads u);

    -- A RESENT UPLOAD WRITES NOTHING (part 4 of the header). An upload is a copy of one already counted when its
    -- device's (session_count, usb_c_insertion_count) is another upload's in this batch (all but one copy are
    -- dropped, the one with the lowest np_upload, a number the service assigned after shuffling), or is the pair
    -- the device's stored row already holds (the newest upload of an earlier batch). Its rows are removed from
    -- every input table before anything is written, so a table with no natural key does not hold it twice.
    DROP TABLE IF EXISTS pg_temp.np_resent;
    CREATE TEMP TABLE np_resent ON COMMIT DROP AS
        SELECT x.np_upload FROM (
            SELECT u.*, row_number() OVER (PARTITION BY u.warranty_token, u.sessions, u.insertions
                                           ORDER BY u.np_upload) AS copy
              FROM pg_temp.np_uploads u) x
         WHERE x.copy > 1
            OR EXISTS (SELECT 1 FROM pg_temp.np_prior p
                        WHERE p.warranty_token = x.warranty_token
                          AND p.sessions = x.sessions AND p.insertions = x.insertions);
    FOR t IN SELECT b.target FROM np_batch_tables() b LOOP
        EXECUTE format('DELETE FROM pg_temp.%I i USING pg_temp.np_resent r WHERE i.np_upload = r.np_upload',
                       'np_in_' || t.target);
    END LOOP;
    DELETE FROM pg_temp.np_uploads u USING pg_temp.np_resent r WHERE u.np_upload = r.np_upload;

    FOR t IN SELECT b.* FROM np_batch_tables() b ORDER BY b.write_order, b.target LOOP
        EXECUTE format('SELECT count(*) FROM pg_temp.%I', 'np_in_' || t.target) INTO n_in;

        IF t.kind = 'devices' THEN
            -- Grow-only counters by GREATEST; device_transferred is sticky; the identity fields are set when the
            -- row is created. Nothing depends on which upload arrived first.
            INSERT INTO public.devices AS d
                (warranty_token, device_model, hw_revision, manufacture_date, factory_id,
                 session_count, usb_c_insertion_count, supercap_cycle_count,
                 factory_reset_count, device_transferred, last_seen_month)
            SELECT i.warranty_token, min(i.device_model), min(i.hw_revision), min(i.manufacture_date),
                   min(i.factory_id), max(i.session_count), max(i.usb_c_insertion_count),
                   max(i.supercap_cycle_count), max(i.factory_reset_count), bool_or(i.device_transferred), p_month
              FROM pg_temp.np_in_devices i
             GROUP BY i.warranty_token
             ORDER BY random()
            ON CONFLICT (warranty_token) DO UPDATE SET
                session_count         = GREATEST(d.session_count, EXCLUDED.session_count),
                usb_c_insertion_count = GREATEST(d.usb_c_insertion_count, EXCLUDED.usb_c_insertion_count),
                supercap_cycle_count  = GREATEST(d.supercap_cycle_count, EXCLUDED.supercap_cycle_count),
                factory_reset_count   = GREATEST(d.factory_reset_count, EXCLUDED.factory_reset_count),
                device_transferred    = d.device_transferred OR EXCLUDED.device_transferred,
                last_seen_month       = GREATEST(d.last_seen_month, EXCLUDED.last_seen_month);
            GET DIAGNOSTICS n_out = ROW_COUNT;

        ELSIF t.kind = 'snapshot' THEN
            PERFORM np_snapshot_candidates(t.target, t.keys);

            IF t.target = 'module_inventory' THEN
                -- A module sits in one socket (uq_module_inventory_one_socket_per_module), and the index is
                -- checked row by row, so a module that moved would collide with its old socket part-way through.
                -- First, inside the candidates: a module named in two sockets (rows from two uploads) stays in
                -- the socket from the newer upload, then the lower placement_index loses, then the higher socket
                -- number; the other socket is recorded empty. Then, in the stored rows of every device with a
                -- candidate: each socket about to be written, and each socket holding a module about to land
                -- elsewhere, is emptied first. The candidates then fill them.
                UPDATE pg_temp.np_cand_module_inventory c
                   SET module_uid = NULL, module_part_type = NULL, module_fw_version = NULL
                 WHERE c.module_uid IS NOT NULL AND EXISTS (
                       SELECT 1 FROM pg_temp.np_cand_module_inventory o
                        WHERE o.warranty_token = c.warranty_token AND o.module_uid = c.module_uid
                          AND o.socket_number <> c.socket_number
                          AND (o.np_s, o.np_i, o.placement_index, -o.socket_number)
                            > (c.np_s, c.np_i, c.placement_index, -c.socket_number));
                UPDATE public.module_inventory m
                   SET module_uid = NULL, module_part_type = NULL, module_fw_version = NULL
                 WHERE m.module_uid IS NOT NULL AND EXISTS (
                       SELECT 1 FROM pg_temp.np_cand_module_inventory c
                        WHERE c.warranty_token = m.warranty_token
                          AND (c.socket_number = m.socket_number OR c.module_uid = m.module_uid));
                n_out := np_snapshot_apply(t.target, t.keys, t.grow, t.month_col, p_month);

            ELSIF t.target = 'module_rotation_advice' THEN
                -- At most one PENDING advice per (device, module) (uq_rotation_advice_one_pending), also checked
                -- row by row. A PENDING candidate is dropped when another candidate for the same module is
                -- PENDING with a higher advice_index (advice_index is the device's own counter), or when a stored
                -- PENDING row for the module stays PENDING (no candidate changes it). Then every candidate that
                -- leaves PENDING is applied before any candidate that enters it.
                DELETE FROM pg_temp.np_cand_module_rotation_advice c
                 WHERE c.outcome = 'PENDING' AND (
                       EXISTS (SELECT 1 FROM pg_temp.np_cand_module_rotation_advice o
                                WHERE o.warranty_token = c.warranty_token AND o.module_uid = c.module_uid
                                  AND o.outcome = 'PENDING' AND o.advice_index > c.advice_index)
                    OR EXISTS (SELECT 1 FROM public.module_rotation_advice s
                                WHERE s.warranty_token = c.warranty_token AND s.module_uid = c.module_uid
                                  AND s.outcome = 'PENDING' AND s.advice_index <> c.advice_index
                                  AND NOT EXISTS (SELECT 1 FROM pg_temp.np_cand_module_rotation_advice o
                                                   WHERE o.warranty_token = s.warranty_token
                                                     AND o.module_uid = s.module_uid
                                                     AND o.advice_index = s.advice_index
                                                     AND o.outcome <> 'PENDING')));
                n_out := np_snapshot_apply(t.target, t.keys, t.grow, t.month_col, p_month, 'c.outcome <> ''PENDING''')
                       + np_snapshot_apply(t.target, t.keys, t.grow, t.month_col, p_month, 'c.outcome = ''PENDING''');

            ELSE
                n_out := np_snapshot_apply(t.target, t.keys, t.grow, t.month_col, p_month);
            END IF;

        ELSE
            -- Append: every record of every upload, older ones included; the month column is the batch month.
            cols := np_batch_columns(t.target);
            SELECT string_agg(CASE WHEN c = t.month_col THEN '$1' ELSE format('s.%I', c) END, ', ')
              INTO sel FROM unnest(cols) AS c;
            EXECUTE format($q$
                INSERT INTO public.%I (%s)
                SELECT %s FROM pg_temp.%I s
                 ORDER BY random()
                ON CONFLICT DO NOTHING
            $q$, t.target, (SELECT string_agg(format('%I', c), ', ') FROM unnest(cols) AS c),
                 sel, 'np_in_' || t.target) USING p_month;
            GET DIAGNOSTICS n_out = ROW_COUNT;
        END IF;

        target := t.target; loaded := n_in; written := n_out;
        RETURN NEXT;
    END LOOP;

    -- The month is written: record it, and the staged records end with this transaction.
    INSERT INTO np_stage.batches (month) VALUES (p_month);
    DELETE FROM np_stage.sealed s WHERE s.month = p_month;
END $$;
