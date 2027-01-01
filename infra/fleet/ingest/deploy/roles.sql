-- NeurOne SHDR fleet database: roles (NP-INFRA-001 §3.4, REQ-SHDR-15, REQ-SHDR-26 (d)).
-- Run as the bootstrap superuser, after ci/shdr/shdr_fleet_schema.sql and infra/fleet/ingest/shdr_batch_writer.sql, and
-- again after every change to the SHDR schema (a grant ON ALL TABLES reaches only the tables that exist when it runs).
-- One transaction: the grants on every table reach predictions until the revokes below them, and nobody may see that.
--
-- np_ingest            the ingest service. Logs in over the local Unix socket with peer authentication, so it has no
--                      password:   pg_hba.conf:    local  shdr  np_ingest,np_prediction_return  peer  map=np_fleet
--                                  pg_ident.conf:  np_fleet  np-ingest  np_ingest
--                                                  np_fleet  np-ingest  np_prediction_return
-- np_prediction_return the same service, on a second connection, reading the predicted faults it returns with an
--                      admitted upload's 200 (NP-INFRA-001 §3.3g). Reads predictions, and no other table.
-- np_shdr_reader       the people who run the fleet database and read it (grant it to each person's own login role).
--                      Reads the SHDR tables; never np_stage and never the predictions. Their access is audited
--                      (postgresql.conf, pgaudit).
-- np_claims_reader     the people who handle warranty claims (grant it to each person's own login role). Reads
--                      predictions_for_claims, which has no socket, slot or module, and nothing else. Audited too.
--                      Never grant one person this and np_shdr_reader: a claim's handling never reads the fleet tables
--                      (OI-PRIV-82 Q8 A).
--
-- predictions is read by the return to the helmet and by a claim's handling, and by nobody else (REQ-SHDR-26 (d)).
-- No role here writes it: the prediction model does, and its role is made with the model, which is not built.
--
-- The ingest checks at every connection that no role but itself (and superusers) can reach np_stage.

BEGIN;

DO $$ BEGIN
    IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'np_ingest') THEN CREATE ROLE np_ingest LOGIN; END IF;
    IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'np_prediction_return') THEN CREATE ROLE np_prediction_return LOGIN; END IF;
    IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'np_shdr_reader') THEN CREATE ROLE np_shdr_reader NOLOGIN; END IF;
    IF NOT EXISTS (SELECT 1 FROM pg_roles WHERE rolname = 'np_claims_reader') THEN CREATE ROLE np_claims_reader NOLOGIN; END IF;
END $$;

-- The ingest stages and writes.
GRANT USAGE ON SCHEMA np_stage TO np_ingest;
GRANT SELECT, INSERT, DELETE ON np_stage.sealed TO np_ingest;
GRANT SELECT, INSERT ON np_stage.batches TO np_ingest;
GRANT SELECT, INSERT, UPDATE ON ALL TABLES IN SCHEMA public TO np_ingest;

-- Readers read the SHDR tables and nothing in np_stage.
GRANT SELECT ON ALL TABLES IN SCHEMA public TO np_shdr_reader;
REVOKE ALL ON SCHEMA np_stage FROM np_shdr_reader;

-- The predictions leave both: an upload that could write one would let a phone file or erase a fault for its helmet
-- (REQ-SHDR-26 (b)). The view too: it is updatable, so a write through it would reach the table with its owner's rights.
REVOKE ALL ON predictions, predictions_for_claims FROM np_ingest, np_shdr_reader;

-- The return to the helmet reads the whole row; a claim's handling reads the view.
GRANT SELECT ON predictions TO np_prediction_return;
GRANT SELECT ON predictions_for_claims TO np_claims_reader;

-- The return reads predictions at every admitted upload, and an audit line for each would date every arrival, the order
-- REQ-SHDR-14 removes. So this login alone has no audit role: its reads are not logged, and everyone else's read of
-- predictions, a superuser's included, still is (audit.sql). It can read nothing but predictions.
ALTER ROLE np_prediction_return SET pgaudit.role = '';

COMMIT;
