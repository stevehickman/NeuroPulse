-- NeurOne SHDR fleet database: roles (NP-INFRA-001 §3.4, REQ-SHDR-15).
-- Run as the database owner, after ci/shdr/shdr_fleet_schema.sql and infra/fleet/ingest/shdr_batch_writer.sql.
--
-- np_ingest      the ingest service. Logs in over the local Unix socket with peer authentication, so it has no
--                password:   pg_hba.conf:  local  shdr  np_ingest  peer
-- np_shdr_reader the people who run the fleet database and read it (grant it to each person's own login role).
--                Reads the SHDR tables; never np_stage. Their access is audited (postgresql.conf, pgaudit).
--
-- The ingest checks at every connection that no role but itself (and superusers) can reach np_stage.

DO $$ BEGIN
    IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'np_ingest') THEN CREATE ROLE np_ingest LOGIN; END IF;
    IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'np_shdr_reader') THEN CREATE ROLE np_shdr_reader NOLOGIN; END IF;
END $$;

-- The ingest stages and writes.
GRANT USAGE ON SCHEMA np_stage TO np_ingest;
GRANT SELECT, INSERT, DELETE ON np_stage.sealed TO np_ingest;
GRANT SELECT, INSERT ON np_stage.batches TO np_ingest;
GRANT SELECT, INSERT, UPDATE ON ALL TABLES IN SCHEMA public TO np_ingest;

-- Readers read the SHDR tables and nothing in np_stage.
GRANT SELECT ON ALL TABLES IN SCHEMA public TO np_shdr_reader;
REVOKE ALL ON SCHEMA np_stage FROM np_shdr_reader;
