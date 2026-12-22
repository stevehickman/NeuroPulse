# OI-ANALYTICS-03: keep PostHog's query archive at 3 days, or stop it altogether?

**Status:** ANSWERED 2026-12-02 by [the principal](../GLOSSARY.md#the-principal), in session: option B

**From:** the OI-ANALYTICS-03 working session

**To:** the principal

**GitHub issue:** #971 (the erasure-relay issue OI-ANALYTICS-03 grew from; no issue of its own).

## The question

PostHog's own migrations add a query archive, a second copy of ClickHouse's query log, to the analytics store. Since PR #1192
(2026-12-01) [NeurOne](../GLOSSARY.md#neurone)'s retention script limits each of its rows to 3 days, the same as the query log it copies. **Do we keep
the archive at that bound (A), or also stop PostHog from filling it (B, recommended)?** `OI-ANALYTICS-03` and
`NP-ANALYTICS-001` §7.6 record this as the one archive question still open.

## What is known (from PostHog's and ClickHouse's source at the pinned commit `b70ceb9`; nothing run on a live stack)

- **What fills it.** PostHog's hobby migration `0378_hobby_query_log_archive_v3_one_layer` adds a materialized view,
  `posthog.ops_query_log_archive_v3_mv`, that copies every finished query from `system.query_log` into
  `posthog.sharded_query_log_archive_v3` (`posthog/clickhouse/query_log_archive.py`). It copies every query from every user,
  including the erasure relay, NeurOne's operators and people using the PostHog [UI](../GLOSSARY.md#ui).
- **It holds erased IDs.** ClickHouse fills query-parameter values into the logged query text
  (`src/Interpreters/executeQuery.cpp`, `ReplaceQueryParameterVisitor`). So every lookup and batch delete the erasure relay runs
  is logged with the IDs it names, and copied here (#1192).
- **Its retention, as PostHog builds it.** Query and error text are kept three months. Every other column is kept with no limit:
  who ran the query (ClickHouse user, PostHog user and session), the team, which insight or endpoint issued it, the tables
  read, and the row counts.
- **Its retention, as NeurOne now sets it.**
  - `apply_event_retention.py` sets a row TTL of 3 days (`ARCHIVE_RETENTION_DAYS`, 1 to 30, default 3), and the daily drift
    check runs `--check` (`REQ-SW03-34` (f)).
  - `system.query_log` is kept 3 days too (`clickhouse/np-privacy.xml`, `UC-235`).
  - So the archive holds nothing the query log does not already hold for the same time. Rows go when ClickHouse next merges
    their part, not at the moment they expire.
- **Who reads it.** PostHog exposes it as a `query_log` table in its own query language
  (`posthog/hogql/database/schema/query_log_archive.py`), so people using the PostHog UI can query their team's query history.
  A Dagster job exports it to S3 (`posthog/dags/export_query_log_archive_to_s3.py`), but Dagster is not part of the hobby
  stack, so nothing exports it here. No other reader was found in PostHog's source at the pin. Nothing NeurOne builds reads it.
- **It is not the read log.** The read log (`NP-ANALYTICS-001` §7.7, `OI-PRIV-47`) is built from `system.query_log` by
  `read_log.py`, keeps no ID or query value, and goes to write-once storage the Privacy Lead owns. Stopping the archive does not
  touch it.

## Options

**A. Keep the archive, with the 3-day row TTL (what is built).**
- *What remains:* a second place erased IDs live for up to 3 days, plus however long until the next merge.
- *Cost:* none beyond what #1192 built.
- *Risk:* the bound rests on a TTL that a PostHog upgrade can drop by recreating the table. It stays off until the next
  `--check`, which the daily drift check runs once A10 is scheduled (`NP-ANALYTICS-001` §7.8). Until then it runs only in the
  upgrade procedure (§7.3).

**B. Stop the archive as well (recommended).**
- *How:* a NeurOne script drops the materialized view and empties the table (`--apply`), and verifies the view is absent and
  the table empty (`--check`). The upgrade procedure re-runs `--check`, as for the TTL. The 3-day TTL stays, so if a PostHog
  migration recreates the view, the copy is still bounded until `--check` catches it.
- *What is lost:* PostHog's `query_log` table in the UI goes empty. Query history beyond the 3 days of `system.query_log` was
  already gone under A, so in practice the loss is those 3 days of history, through that one table.
- *Cost:* one small script and its CI test.
- *Risk:* a PostHog upgrade can recreate the view. The TTL bounds that, and `--check` reports it.

## Recommendation

**B.** Under A the archive is a copy of the query log with the same retention, so it adds one more place erased IDs live and
one more TTL to keep alive across upgrades, for 3 days of query history that `system.query_log` already holds. Nothing NeurOne
builds uses it. Keeping the TTL beside it means B never leaves the archive less bounded than A.

## What is needed back

- the option;
- a line of rationale (`CLAUDE.md` §18);
- anything that would reopen it (for example, someone at NeurOne needs PostHog's query history page);
- name, role and date.

## Answer

**Option B** (the principal, in session, 2026-12-02). No rationale beyond the brief's was given; the recommendation's stands:
under A the archive is one more place erased IDs live and one more TTL to keep alive across upgrades, for 3 days of query
history that `system.query_log` already holds. Built as `infra/posthog/stop_query_archive.py` (`REQ-SW03-34` (g)); recorded
in `NP-ANALYTICS-001` §7.6 and the decisions log. The 3-day row TTL stays as the backstop. Reopens if someone at NeurOne needs
PostHog's query history page.
