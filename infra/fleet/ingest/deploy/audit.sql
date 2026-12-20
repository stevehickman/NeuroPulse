-- NeurOne SHDR fleet database: the audit role pgaudit logs through (NP-INFRA-001 §3.4 item 6, REQ-SHDR-23 (a)).
-- Run as the bootstrap superuser after roles.sql, and again after every change to the SHDR schema (a grant ON ALL
-- TABLES reaches only the tables that exist when it runs; ci/test_fleet_db_deploy.py checks every table is covered).
--
-- np_auditor is never a login and never granted to anyone: pgaudit logs a statement on a table when this role holds
-- the privilege the statement uses, and nobody acts as it. A person granted it could write the SHDR tables.

DO $$ BEGIN
    IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'np_auditor') THEN CREATE ROLE np_auditor NOLOGIN; END IF;
END $$;
ALTER ROLE np_auditor NOLOGIN NOSUPERUSER NOCREATEDB NOCREATEROLE NOINHERIT;

-- Every read and every write of the SHDR tables, by anyone. The ingest writes them only in the month's batch, so its
-- lines say when a batch ran and nothing about any upload.
GRANT SELECT, INSERT, UPDATE, DELETE ON ALL TABLES IN SCHEMA public TO np_auditor;

-- Staging: reads and deletes, which only the month's batch makes (np_batch_ids, np_batch_fetch, np_batch_finish), and
-- anyone else is a person looking at the open month. Never INSERT on np_stage.sealed, and never SELECT on np_stage.batches: every
-- upload makes those (np_stage_begin), and a line each would date every arrival.
GRANT SELECT, DELETE ON np_stage.sealed TO np_auditor;
GRANT INSERT, UPDATE, DELETE ON np_stage.batches TO np_auditor;

-- No USAGE on np_stage: the role could not read staging if anyone became it, and the ingest's own access check
-- (no role but itself and the superusers reaches np_stage, settings.rs) still passes.
REVOKE ALL ON SCHEMA np_stage FROM np_auditor;
