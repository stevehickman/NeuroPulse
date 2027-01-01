-- NeurOne PostHog: the operator role (OI-PRIV-47; NP-ANALYTICS-001 §7.7 (3); NP-MAN-OPS-001 §3 step 3a; REQ-SW03-45)
--
-- Exactly the rights the checks of NP-MAN-OPS-001 §4 need, and no more: the version and the system tables they read, the events
-- table's definition, the probe inserts and counts of steps 4 to 7 (which read the distinct_id column of the probes they wrote,
-- in every table the erasure reaches, so step 5 can show the probe gone from each; `key` holds it in posthog.sharded_tophog),
-- the OPTIMIZE that applies the TTL in step 4, and the query archive's query column of step 7. No ALTER DELETE (only np_erase
-- deletes), no user or role management (only np_access_admin), no other table or column.
--
-- Each operator is a ClickHouse user of their own with this role, so every query they run is in ClickHouse's query log under
-- their own name (NP-ANALYTICS-001 §7.8) and none under PostHog's `default`. Apply as np_access_admin, which holds each of these
-- rights WITH GRANT OPTION (np-access-admin-user.xml):
--
--     docker compose exec -T clickhouse clickhouse-client --user np_access_admin --password "$ACCESS_ADMIN_CLICKHOUSE_PASSWORD" \
--       --multiquery < clickhouse/np-operator-role.sql
--
-- ci/test_posthog_read_access.py fails if a right here is not one np_access_admin holds with grant option, or if this file grants
-- a right outside the list it allows.

CREATE ROLE IF NOT EXISTS np_operator;
GRANT SELECT(distinct_id), INSERT ON posthog.sharded_events TO np_operator;
GRANT SELECT(distinct_id) ON posthog.sharded_events_json TO np_operator;
GRANT SELECT(distinct_id) ON posthog.sharded_events_recent TO np_operator;
GRANT SELECT(distinct_id) ON posthog.sharded_events_json_recent TO np_operator;
GRANT SELECT(key) ON posthog.sharded_tophog TO np_operator;
GRANT OPTIMIZE ON posthog.sharded_events TO np_operator;
GRANT SELECT ON system.tables TO np_operator;
GRANT SELECT ON system.columns TO np_operator;
GRANT SELECT ON system.mutations TO np_operator;
GRANT SELECT ON system.query_log TO np_operator;
GRANT SELECT(query) ON posthog.sharded_query_log_archive_v3 TO np_operator;
GRANT SHOW TABLES, SHOW COLUMNS ON posthog.* TO np_operator;
