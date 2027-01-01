# NeurOne Operations Manual

**Project:** NeurOne

**Document:** NP-MAN-OPS-001

**Revision:** 18

**Date:** 2027-01-01

**Status:** DRAFT

**Effective Date:** —

**Author:** NeurOne Software Engineering

**Approved By:** — (new document)

**References:** [NP-ANALYTICS-001](np_analytics_001.md), [NP-APP-TELEMETRY-001](np_app_telemetry_001.md), [NP-INFRA-001](np_infra_001.md)

**Related Issues:** —

**Gate:** —

**IEC 62304 Class:** —

---

## 1. Purpose and scope

This is the manual for the people who **run** the services [NeurOne](GLOSSARY.md#neurone) operates, as opposed to the people who design them. It holds the steps to configure a service, to check that it is configured, and to keep it that way. It is procedure, not specification: a figure here is a value to set or a result to expect, and the reason for it is in the document it cites.

**Three chapters so far:**

| Chapter | Service | Specification it implements |
|---------|---------|-----------------------------|
| §3 to §7 | Self-hosted PostHog analytics (usage telemetry only) | `NP-ANALYTICS-001`; policy `NP-APP-TELEMETRY-001` |
| §9 | The [SHDR](GLOSSARY.md#shdr) [fleet database](GLOSSARY.md#fleet-database): its audit, the month keys, who holds root (Rev 14) | `NP-INFRA-001` §3.4 items 5 and 6; `REQ-SHDR-23` |
| §10 | The SHDR fleet ingest edge and the ingest service: the deployment's own check of its edge, and its batch measured (Rev 15) | `NP-INFRA-001` §3.3a, §3.3b, §3.4 item 5; `REQ-SHDR-06`, `REQ-SHDR-07` (j) |

The other services ([OTA](GLOSSARY.md#ota) firmware distribution, the consumable shop) are in `NP-INFRA-001` and join this manual when their operating steps are written down. This manual adds to `NP-ANALYTICS-001` and does not replace it: that document says what the stack is and why; this one says what to do, in order, and what to write down.

**What PostHog holds here, and what it does not.** Product-usage events, each tagged with a random anonymous ID. It holds no [UHDR](GLOSSARY.md#uhdr) (User Health Data Record) and no SHDR (System Health Data Record), and the ID is linked to no account (`NP-APP-TELEMETRY-001`). **No host emits an analytics event today** (nothing calls `track`, `OI-ANALYTICS-01`), so a stack that has never received an event has nothing to retain or erase; the checks below use probe events the checks themselves write.

## 2. Before you start

| You need | Why |
|----------|-----|
| A host with Docker and the `docker compose` plugin | The stack is three compose files in `infra/posthog` (PostHog's hobby file at the pinned commit, the pin, NeurOne's layer), selected by `COMPOSE_FILE` in `.env` (`NP-ANALYTICS-001` §2, §7.3) |
| A checkout of this repository at the revision you are deploying | The scripts named below are in `infra/posthog/` and `ci/` |
| `infra/posthog/.env`, made from `.env.example` | Every secret and setting; **never committed** (it is git-ignored) |
| A PostHog personal [API](GLOSSARY.md#api) key, in the shell as `POSTHOG_PERSONAL_API_KEY` | Only `apply_project_settings.py` uses it. Create it under your PostHog user settings. Never pass it as an argument: arguments show in process listings |
| Python 3.10 or later on the machine that runs the scripts | `apply_project_settings.py` and `apply_event_retention.py` are standard-library only |
| A written change log for the deployment | Several steps leave no trace in the stack. The log is the only evidence they were done (§7) |

**Run the scripts from the checkout, against the running stack.** ClickHouse is on the internal compose network only and is not published, so a script on another machine cannot reach it. Either run it in a container on that network (as §4 step 5 does for the relay) or open a shell with `docker compose exec` and use the container's own tools. Do not publish ClickHouse's port to make a script work: `ci/test_posthog_infra.py` (P4, P5) fails a compose file that does.

## 3. Configure PostHog

Do these once for a new stack, and again for a stack that has been recreated, in this order.

0. **Host log retention** (`OI-PRIV-46`, `NP-ANALYTICS-001` §7.6). Every service logs to the host's journald, and journald keeps nothing past the 30 days of `NP-APP-TELEMETRY-001` §5 only if these are installed. As root, from the checkout:
   ```bash
   install -D -m 644 infra/posthog/host/journald-np-analytics.conf /etc/systemd/journald.conf.d/np-analytics.conf
   install -m 644 infra/posthog/host/np-journal-vacuum.service infra/posthog/host/np-journal-vacuum.timer /etc/systemd/system/
   systemctl restart systemd-journald
   systemctl daemon-reload && systemctl enable --now np-journal-vacuum.timer
   ```
   The drop-in sets the journal of the **whole host**, so give the stack a host of its own. A host without systemd-journald cannot run the stack as configured: the compose file's `journald` log driver needs it. Write the date in the change log; §4 step 1 reads both back.
1. **Secrets and version.** `cd infra/posthog && cp .env.example .env && chmod 600 .env`. Fill every empty value, each different, generated as `.env.example` shows; the stack refuses to start without each secret it needs. **There is no version to set:** the version is the PostHog commit in `posthog-pin.json`, moved only by `pin_posthog.py` (`NP-ANALYTICS-001` §7.3). Run `python3 pin_posthog.py --check` (the pin holds) and `python3 pin_posthog.py --fetch-tree` (PostHog's mounted config files, at that commit).
2. **Retention.** Leave `EVENT_RETENTION_DAYS` at **30** unless [the principal](GLOSSARY.md#the-principal) has decided otherwise. The reason is in `.env.example` and `NP-ANALYTICS-001` §7.1: `NP-APP-TELEMETRY-001` §5 promises that a withdrawn person's analytics ID is deleted from the vendor within 30 days, and a value above 30 breaks that promise for each day over.
3. **Start.** `docker compose up -d`, then `docker compose logs -f web` until it serves. The first start runs database migrations and takes several minutes. Caddy, the erasure relay and its ClickHouse version guard always run; the relay's log starts with the guard's line (`version guard: ClickHouse …`), and a relay that exits at once has met a ClickHouse older than 24.10. **Never run PostHog's `bin/deploy-hobby` or `bin/upgrade-hobby`** (they report the install to PostHog, download a GeoIP database and move to that day's `master`).
3a. **Your own ClickHouse user** (Rev 9, `OI-PRIV-47`, `NP-ANALYTICS-001` §7.7 (3), `REQ-SW03-45`). Nobody runs a check as PostHog's `default`: it is PostHog's own credential and holds every right, so a person's reads under it cannot be told from PostHog's in the query log the read log is built from. The access administrator `np_access_admin` (password `ACCESS_ADMIN_CLICKHOUSE_PASSWORD` in `.env`, held by whoever administers the stack) creates the operator role once and a user for each operator:
   ```bash
   ADMIN="docker compose exec -T clickhouse clickhouse-client --user np_access_admin --password $ACCESS_ADMIN_CLICKHOUSE_PASSWORD"
   $ADMIN --multiquery < clickhouse/np-operator-role.sql                       # once per stack, and after an upgrade
   OP_PW=$(python3 -c "import secrets; print(secrets.token_hex(16))")         # give it to the operator, keep no copy
   $ADMIN --query "CREATE USER np_op_<name> IDENTIFIED BY '$OP_PW' HOST IP '127.0.0.1', IP '::1' DEFAULT ROLE np_operator"
   $ADMIN --query "GRANT np_operator TO np_op_<name>"
   ```
   `<name>` names the person (letters, digits and `_`). An operator user connects from inside the ClickHouse container only, and holds only the rights §4's checks need (`clickhouse/np-operator-role.sql`). When someone stops operating the stack, `$ADMIN --query "DROP USER np_op_<name>"`. Record each user created and dropped in the change log.
4. **Organization and project.** `NP-ANALYTICS-001` §3.3: an organization named "NeurOne", a project named "NeurOne App". Note the project number (the `<id>` in `/api/projects/<id>/`) and copy the Project API Key into the build's `POSTHOG_PROJECT_TOKEN`.
5. **Project privacy settings, by script.** From the checkout:
   ```bash
   python3 infra/posthog/apply_project_settings.py --host https://<analytics host> --project-id <id> --apply
   python3 infra/posthog/apply_project_settings.py --host https://<analytics host> --project-id <id> --check
   ```
   Exit 0 on `--check` means the project keeps no client address (`anonymize_ips`), records no sessions and captures nothing automatically. Exit 1 names the setting that differs; exit 2 means it could not be read. **Treat 2 as not met.**
6. **Event retention, by script.** Details and exit codes: the docstring of `apply_event_retention.py`.
   ```bash
   python3 infra/posthog/apply_event_retention.py --url http://<clickhouse> --apply
   python3 infra/posthog/apply_event_retention.py --url http://<clickhouse> --check
   ```
   (It reads `RETENTION_CLICKHOUSE_PASSWORD` and `EVENT_RETENTION_DAYS` from the environment; export both from `.env`. The same runs set and check a 3-day row TTL on PostHog's query archive, `posthog.sharded_query_log_archive_v3`, which keeps the text of every query, the erasure relay's IDs included (`NP-ANALYTICS-001` §7.6); leave `ARCHIVE_RETENTION_DAYS` unset unless `np-privacy.xml`'s query-log TTL changes. It runs as its own ClickHouse user, `np_retention`, and refuses to run as `posthog`: `NP-ANALYTICS-001` §7.7. ClickHouse admits `np_retention` from `analytics-internal` and loopback only (`NP-ANALYTICS-001` §2), so run it in a container on that network, for example `docker run --rm --network neurone-analytics_analytics-internal -v "$PWD/infra/posthog:/w:ro" -e RETENTION_CLICKHOUSE_PASSWORD -e EVENT_RETENTION_DAYS python:3.12-alpine python -I /w/apply_event_retention.py --url http://clickhouse:8123 --check`.)

   **Then stop PostHog's query archive** (`NP-ANALYTICS-001` §7.6, `REQ-SW03-34` (g); the principal, 2026-12-02). PostHog's migrations build a view that copies every finished query, the erasure relay's IDs included, into its archive. `stop_query_archive.py --apply` drops that view and empties the archive; `--check` reads back that no view copies the query log and every archive table is empty. It runs as PostHog's administrator, `default`, in a container on `analytics-internal`, after PostHog has migrated:
   ```bash
   docker run --rm --network neurone-analytics_analytics-internal -v "$PWD/infra/posthog:/w:ro" python:3.12-alpine python -I /w/stop_query_archive.py --url http://clickhouse:8123 --apply
   docker run --rm --network neurone-analytics_analytics-internal -v "$PWD/infra/posthog:/w:ro" python:3.12-alpine python -I /w/stop_query_archive.py --url http://clickhouse:8123 --check
   ```
   The archive's 3-day row TTL above stays as the backstop if a PostHog migration builds the view again.
7. **Person retention, by hand** (`NP-ANALYTICS-001` §3.4, the note under the retention table). Nothing checks it, so record it in the change log.
8. **Heatmaps, web analytics and the Property Filter app** (`NP-ANALYTICS-001` §3.4 and §4). Not covered by any script; do them by hand and verify the denylist as `NP-ANALYTICS-001` §4.4 says.

## 4. The real-stack check

**Why this exists.** Every script above was tested only against a fake. The erasure relay, the retention TTL and the project-settings script each assume a PostHog table name, a field name or a grant that has never been confirmed on a real stack for the pinned PostHog commit (`OI-ANALYTICS-01` (2), `OI-ANALYTICS-02`). **Until each step below has passed on a real stack, no ID can be called erased and retention is a wish, not a control** (`NP-ANALYTICS-001` §3.4). This section is the process for finding out.

**Run once, on a throwaway stack** (2026-12-15, `OI-PRIV-56`): steps 1, 2 and 4 to 7 on the pinned images in a cloud container, with no real person's data; Appendix A is its record, with its deviations. It shows the scripts are right for that commit and that ClickHouse build. **It is not a deployment's run:** a deployment still runs every step on its own stack and keeps its own record.

**Rules for running it.**
- **Use a stack with no real person's data**, or accept that a failure of step 4 or 5 could leave a probe row behind. Every step writes only rows under a throwaway random ID, never under an ID a phone is using.
- **Do the steps in order.** Each needs the one before it. A step that fails stops the run: fix the cause, then start again from that step.
- **Write down the result of every step** in the record of §7, including a failure. A step with no entry did not happen.
- **Never edit a script or a check to make a step pass.** A failure means the stack or the assumption is wrong. If an assumption is wrong (a different table name, a field PostHog renamed), that is a change to the script and its tests, and a new revision of `NP-ANALYTICS-001`.
- All commands run from `infra/posthog/`.
- **ClickHouse is queried from inside its own container** (`docker compose exec clickhouse clickhouse-client`), **as your own operator user** (§3 step 3a), never as PostHog's `default` (Rev 9, `OI-PRIV-47`). Creating and dropping users, the role and the erasure view is done as `np_access_admin` (`$ADMIN`, §3 step 3a). PostHog's users are admitted from `analytics-internal` and loopback only (`clickhouse/np-posthog-users.xml`, `NP-ANALYTICS-001` §2), and so are these, so `exec` needs a shell on the host, which is the access this procedure assumes. Rewritten for PostHog's layout 2026-11-30 (`OI-ANALYTICS-03` (4)).

### Step 1 · The stack is the one you think it is

```bash
docker compose ps                                  # every service running or healthy
docker compose exec web curl -fsS http://localhost:8000/_health    # ok   (not through the proxy: Caddy sends /_health through the operator login)
python3 pin_posthog.py --check                     # the pin holds; posthog-pin.json names the commit
CH="docker compose exec -T clickhouse clickhouse-client --user np_op_<name> --password $OP_PW"     # your own user, §3 step 3a
$CH --query "SELECT version()"
docker compose logs erase-relay | grep 'version guard'            # the relay's guard passed (ClickHouse 24.10 or later)

# The boundary of NP-ANALYTICS-001 §2: from the relay's container, PostHog's passwordless `default` user must be refused.
docker compose exec erase-relay wget -qO- 'http://clickhouse:8123/?user=default&query=SELECT%201'    # must FAIL (authentication)
# Redpanda keeps topics 24 hours (redpanda/.bootstrap.yaml), not its seven-day default, and closes a segment at an hour, not
# its 14 days, so a record leaves within about 25 hours (NP-ANALYTICS-001 §7.6, OI-PRIV-56).
docker compose exec kafka rpk cluster config get log_retention_ms                                    # 86400000
docker compose exec kafka rpk cluster config get log_segment_ms                                      # 3600000
# Logs are kept at most 30 days (§3 step 0): every container logs to journald, journald keeps 29 days, the daily vacuum runs.
docker compose ps -q | xargs docker inspect -f '{{.Name}} {{.HostConfig.LogConfig.Type}}' | grep -v ' journald$'   # prints NOTHING
systemd-analyze cat-config systemd/journald.conf | grep '^MaxRetentionSec'                                     # MaxRetentionSec=29day
systemctl is-enabled np-journal-vacuum.timer && systemctl list-timers np-journal-vacuum.timer --no-pager      # enabled, next run within a day
# Only the system logs NP-ANALYTICS-001 §7.6 names are on.
$CH --query "SELECT name FROM system.tables WHERE database = 'system' AND name LIKE '%\\_log' ORDER BY name"
```

**Pass:** all services up (on the run of Appendix A, seven that carry no events crash-looped for want of an [OIDC](GLOSSARY.md#oidc) provider, [AWS](GLOSSARY.md#aws), a GeoIP file or [IPv6](GLOSSARY.md#ip-address); record any that do), health `ok`, every container logs to `journald`, journald keeps 29 days and the vacuum timer is enabled, the pin holds, ClickHouse is the version the pinned compose file names, the guard's line is in the relay's log, the `wget` is refused, the retention reads `86400000` and the segment age `3600000`, and the system logs listed are `backup_log`, `crash_log`, `query_log` and `session_log` (a table that exists only from before the change, such as `query_log_0`, is recorded, not a failure). **If the `wget` answers `1`:** ClickHouse did not apply `np-posthog-users.xml`; stop, nothing below is protected. **If the retention is `604800000`:** the Redpanda volume predates the bootstrap file; set it with `docker compose exec kafka rpk cluster config set log_retention_ms 86400000` and record that. **If the segment age is `1209600000`:** the same, for the setting added on 2026-12-23; set it with `docker compose exec kafka rpk cluster config set log_segment_ms 3600000` and record that. **Record:** the PostHog commit (`posthog-pin.json`) and ClickHouse's version, and each result above. Every later result is true for that pair only.

### Step 2 · The tables the scripts name are the tables events land in

The relay deletes from five tables, and the retention script sets a TTL on four and checks four more: the data map of `NP-ANALYTICS-001` §7.6, made on a live stack at the pin (Appendix A). Confirm the stack has the same tables.

```bash
$CH --query "SELECT database, name, engine FROM system.tables WHERE name LIKE '%events%' AND database = 'posthog'"
$CH --query "SHOW CREATE TABLE posthog.sharded_events"
# Every table that stores a distinct_id (OI-PRIV-56): the relay and the TTL reach sharded_events alone.
$CH --query "SELECT c.database, c.table, t.engine FROM system.columns AS c JOIN system.tables AS t ON c.database = t.database AND c.table = t.name WHERE c.name = 'distinct_id' AND t.engine LIKE '%MergeTree%' ORDER BY 1, 2"
```

**Pass:** `posthog.sharded_events` is listed, and its columns include `uuid`, `event`, `distinct_id`, `team_id` and `timestamp` (the probe in step 4 inserts exactly those), and **the last query lists exactly the tables Appendix A lists** (A.2). **If `sharded_events` is not there:** find the table the project's events are in (send one event from a test client and `SELECT count() FROM posthog.<candidate>`), and stop. The table name is then wrong in `erase_relay.py`, `apply_erase_view.py`, `apply_event_retention.py`, `ERASE_TABLES` and the user files, and must be changed in all of them, with their tests, before going on. **If the list differs** (a table added, as a new pin can do): stop, and redo the data map **on a throwaway stack at that pin, never on a stack with real data**: capture one event in the app's exact shape through the proxy (A.3), then count the probe in every table with rows, every Redpanda topic, [Postgres](GLOSSARY.md#postgresql), Redis and the volumes, as A.3 and A.4 do. That search reads tables the operator role holds no right on, so it runs as PostHog's `default` from loopback, which is why it is done on a throwaway stack. A table the event lands in joins the relay, the view script, the grants and the TTL, with their tests and a new revision of `NP-ANALYTICS-001`, before going on. **Also record:** whether PostHog's own distributed `posthog.events` table fronts it (a mutation or TTL on the distributed table alone does nothing to the data), and the whole list from the last query, with each table's TTL from `SHOW CREATE TABLE`.

### Step 3 · Project settings take

```bash
POSTHOG_PERSONAL_API_KEY=... python3 apply_project_settings.py --host https://<host> --project-id <id> --check
```

**Pass:** exit 0, and `--apply` followed by `--check` is also 0 (the read-back is what proves the server did not silently ignore a field). **If it exits 2 with "not in the server's answer":** the field name differs in this PostHog version; do not work around it, record the version and raise it against `OI-ANALYTICS-02`.

### Step 4 · The retention TTL takes, and actually deletes

```bash
python3 apply_event_retention.py --url http://<clickhouse> --apply     # exit 0
python3 apply_event_retention.py --url http://<clickhouse> --check     # exit 0
```

Then show that ClickHouse really removes an old row. Use a throwaway ID, a timestamp older than the retention, and a forced merge:

```bash
PROBE=$(python3 -c "import uuid; print(uuid.uuid4())")
$CH --materialized_views_ignore_errors 1 --param_id "$PROBE" --query "INSERT INTO posthog.sharded_events (uuid, event, distinct_id, team_id, timestamp) VALUES (generateUUIDv4(), 'np_retention_probe', {id:String}, 0, now() - INTERVAL 40 DAY)"
$CH --param_id "$PROBE" --query "SELECT count() FROM posthog.sharded_events WHERE distinct_id = {id:String}"   # 1 or 0, see below
$CH --query "OPTIMIZE TABLE posthog.sharded_events FINAL"
$CH --param_id "$PROBE" --query "SELECT count() FROM posthog.sharded_events WHERE distinct_id = {id:String}"   # must be 0
```

(The 40 days must be more than `EVENT_RETENTION_DAYS`; use a larger number if you changed it. `materialized_views_ignore_errors` is needed because PostHog's materialized views on `sharded_events` run with the inserting user's rights and read every column, which the operator role does not hold; without it the INSERT is refused with code 497, as it was on the run of Appendix A. The probe then lands in `sharded_events` alone.)

**Also record** the archive's row TTL: `$CH --query "SHOW CREATE TABLE posthog.sharded_query_log_archive_v3"` must end with `TTL toDateTime(initial_query_start_time) + toIntervalDay(3)` after the column list (the text columns' own three-month TTLs are not it). If the table is not there, the script exits 2: find the table PostHog's archive view writes to (`SELECT name, as_select FROM system.tables WHERE engine = 'MaterializedView' AND database = 'posthog'`) and stop, as for step 2.

**Also stop the archive and check it** (§3 step 6): `stop_query_archive.py --apply`, then `--check`, both exit 0, and record what `--apply` dropped: `$CH --query "SELECT database, name FROM system.tables WHERE engine = 'MaterializedView' AND as_select ILIKE '%system.query_log%'"` must then print nothing, and `$CH --query "SELECT name, engine, total_rows FROM system.tables WHERE database = 'posthog' AND name LIKE '%query_log_archive%'"` must show 0 (or `\N` for a Distributed table) for each. **If `--apply` exits 1 naming a view outside `posthog`:** someone else made it; record it and stop. **If a TRUNCATE is refused for size** (`max_table_size_to_drop`): the archive was larger than 50 GB, which 3 days of query log should not be; record it and stop.

**Pass:** both script runs exit 0 (each prints the tables it set, the tables it checked "at most", and the archive), and the last count is 0. A count of 0 *before* the merge is also fine: ClickHouse may have dropped the row at insert. **If the count stays 1 after the forced merge:** the TTL is present but not deleting (for example `ttl_only_drop_parts` is set, or the table is replicated and the merge ran on another replica). Record it and stop: retention is not a control on this stack. **Record:** the TTL text from `SHOW CREATE TABLE` after the `--apply`.

### Step 5 · The erasure relay deletes

First, the relay's narrow view (`NP-ANALYTICS-001` §7.6, `REQ-SW03-22` (g)): `np_erase` asks it which IDs still have events, and holds no right on the table's columns, so the relay cannot answer anything until the view exists. Create it as the access administrator `np_access_admin` (§3 step 3a), in a container on `analytics-internal`, after PostHog has migrated (step 2 found the table), and check it:

```bash
VIEW="docker run --rm --network neurone-analytics_analytics-internal -e ERASE_VIEW_CLICKHOUSE_PASSWORD=$ACCESS_ADMIN_CLICKHOUSE_PASSWORD -v $PWD:/w:ro python:3.12-alpine python -I /w/apply_erase_view.py --url http://clickhouse:8123"   # runs as np_access_admin and refuses PostHog's users
$VIEW --apply      # exit 0
$VIEW --check      # exit 0
$CH --query "SHOW CREATE TABLE posthog.np_erase_present_sharded_events"
$ADMIN --query "SHOW GRANTS FOR np_erase_definer"       # SHOW USERS is the administrator's, not the operator role's
```

**Pass:** both runs exit 0 and name the five views, one per table the relay erases; each view's definition carries `DEFINER = np_erase_definer SQL SECURITY DEFINER` and the query, which ClickHouse 26.9 prints as `IN ({ids:Array(String)})`, and the definer holds exactly `GRANT SELECT(distinct_id)` on each of the four event tables and `GRANT SELECT(key)` on `posthog.sharded_tophog`. **If `--check` reports a view "is not the narrow view" although the `SHOW CREATE` reads right:** ClickHouse printed the definition differently from its own `formatQuerySingleLine` of the authored query, which the check compares with (on 26.9 the two agree; the authored text itself never matched, found on the run of Appendix A); record both texts and raise it against `OI-ANALYTICS-03`, do not edit the check. **Record:** the `SHOW CREATE` and `SHOW GRANTS` output.

Then the relay itself. The check runs in the relay's container, where ClickHouse admits `np_erase` and nothing else, so it needs a user that may insert, admitted from the same place, for this check only. **Stop the running relay first and wait 20 seconds:** ClickHouse admits both users by the name `erase-relay` and caches what the name resolves to for `dns_cache_update_period` (15 s on the pinned build), so while the relay runs the name still points at the relay's own address and the check's container is refused (seen on the run of Appendix A). The 20 s is that period and a margin. The app keeps every ID it sends meanwhile (`REQ-SW03-19` (b)). Create the user, run the check, drop the user and start the relay in the same sitting:

```bash
CHECK_PW=$(python3 -c "import secrets; print(secrets.token_hex(16))")
$ADMIN --query "CREATE USER np_check IDENTIFIED BY '$CHECK_PW' HOST NAME 'erase-relay'"
for T in sharded_events sharded_events_json sharded_events_recent sharded_events_json_recent sharded_tophog; do
  $ADMIN --query "GRANT INSERT ON posthog.$T TO np_check"    # the check only inserts its probes; it reads through the relay
done
$ADMIN --query "GRANT SELECT ON system.mutations TO np_check"   # to see that no kept erase command names the probe (OI-PRIV-56)
docker compose stop erase-relay && sleep 20
docker compose run --rm --use-aliases \
  -e ERASE_CHECK_CLICKHOUSE_USER=np_check -e ERASE_CHECK_CLICKHOUSE_PASSWORD="$CHECK_PW" \
  erase-relay python /app/erase_relay.py --self-check
$ADMIN --query "DROP USER np_check"
docker compose start erase-relay
```

(`docker compose run` replaces the relay's command, so the version guard does not run first; step 1 checked it.) **Record that `np_check` was dropped and the relay started again.**

The check writes a probe row under a throwaway ID into each of the five tables (with `materialized_views_ignore_errors`, as in step 4), erases it through the relay's own code, and reads each back.

**Pass:** it prints `self-check: seen before the erase True (in 5 of 5 tables), left in the queue 0, seen after False, direct read of the events table refused True, left in the batch table False, named in a kept mutation False` and exits 0 (corrected in Rev 8; the table count added with the five tables, `OI-PRIV-56`; the last two since 2026-12-23, `REQ-SW03-22` (i)). If `seen after` is `True` it names the tables that kept the probe. This confirms the table name, the `np_erase` user's grants, that `np_erase` cannot read the events table itself (`OI-PRIV-48`), the view (the relay's own check reads through it, with the ID passed as a query parameter into the view's parameter) and the mutation for this version. **If it fails reading the view:** `--apply` above has not run, or ClickHouse refused the query parameter inside the view's argument; record the error and stop. **If it fails with a permission error:** `clickhouse/np-erase-user.xml` is not loaded or does not grant `ALTER DELETE` on the table; check that ClickHouse mounted it (`docker compose exec clickhouse ls /etc/clickhouse-server/users.d/`). **If it fails with an authentication error for `np_erase`:** ClickHouse admits that user only from an address the name `erase-relay` resolves to (`OI-PRIV-50`); check that the command carries `--use-aliases`, which gives the check's container that name. **If `direct read of the events table refused` is `False`:** `np_erase` still holds a right on the table's columns, so its password can list the IDs the store holds; `clickhouse/np-erase-user.xml` must grant `ALTER DELETE` on the table and `SELECT` on the view only. **If `seen after` is `True`:** a mutation can lag by seconds on a loaded store; the check waits 30 seconds, so a persisting row is a real failure. **If `left in the batch table` is `True`:** the batch's clean-up did not run or was refused; check that `np-erase-user.xml` grants `ALTER DELETE` on `posthog.np_erase_batch`, and that `apply_erase_view.py --check` passes (it names a batch table that is missing or is not a Memory table). **If `named in a kept mutation` is `True`:** either the grant on `system.mutations` above was not made (the check reads a refusal as `True`), or the relay that ran is a build from before 2026-12-23, whose deletes wrote the IDs into the command; record which and stop.

### Step 6 · The relay answers as the app expects, through the proxy

Step 5 tested the code. This tests the route a phone uses. Insert a probe stamped **now** (not 40 days ago: the retention TTL of step 4 would remove an old row before the relay was tried), then call the relay through Caddy:

```bash
PROBE=$(python3 -c "import uuid; print(uuid.uuid4())")
$CH --materialized_views_ignore_errors 1 --param_id "$PROBE" --query "INSERT INTO posthog.sharded_events (uuid, event, distinct_id, team_id, timestamp) VALUES (generateUUIDv4(), 'np_erase_probe', {id:String}, 0, now())"
```

(`CH` is defined in step 4.)

```bash
curl -sS -o /dev/null -w '%{http_code}\n' -X POST https://<analytics host>/np/erase \
  -H 'Content-Type: application/json' -d "{\"distinct_id\":\"$PROBE\"}"          # 202, then 200
curl -sS -o /dev/null -w '%{http_code}\n' -X POST https://<analytics host>/np/erase \
  -H 'Content-Type: application/json' -d '{"distinct_id":"not-valid"}'           # 400
curl -sS -o /dev/null -w '%{http_code}\n' https://<analytics host>/np/erase      # 405 (a GET)
```

Then `SELECT count()` for the probe as in step 4: **0**.

**Pass:** 202 for the probe (the store holds it, so the relay queues it, `OI-PRIV-48`), then, after the relay's next batch (`ERASE_BATCH_SECONDS`, 60 s by default), 200 when the same request is sent again; 400 and 405 as shown; and the probe is gone from each of the five tables. (Before Rev 13 this said 200 at once, which the relay has not answered for an ID the store holds since `OI-PRIV-48`.) These are the answers `AnalyticsErasureQueue` depends on (`REQ-SW03-19` (b)): a proxy that answers `404` for the route, or `401` in front of it, is a misdeployment and loses nothing, but the relay then does nothing, so the step fails. **Also check, once:** that neither Caddy's access log nor the relay's output contains the probe ID or a client address (`docker compose logs caddy erase-relay | grep "$PROBE"` must print nothing).

### Step 7 · What the mutation leaves behind

`NP-ANALYTICS-001` §7.6 records the residue, as the run of Appendix A found it: ClickHouse kept the text of each finished mutation, with the erased IDs in plain text, one row per table, until 100 later mutations on that table (`finished_mutations_to_keep`), and ZooKeeper's transaction log kept the same command. **Since 2026-12-23 the relay's deletes name a random batch token and no ID** (`REQ-SW03-22` (i), `OI-PRIV-56`), so this step now has a pass.

```bash
$CH --query "SELECT table, command, is_done, create_time FROM system.mutations WHERE database = 'posthog' ORDER BY create_time DESC LIMIT 10"
```

**Pass:** the probe ID from step 6 appears in no `command`; each of the five tables' latest command reads `IN (SELECT id FROM posthog.np_erase_batch WHERE batch = '<32 hex digits>')`. **Record:** whether the probe ID appears in `command` (it did on the run of Appendix A, for each of the five tables, before the change), and how long a finished mutation stays listed. `system.mutations` is a view over the table's live mutation files, so look at when the oldest finished row's `create_time` is and whether it grows without bound; run the query again after an upgrade or restart and note whether finished rows survive. Until 2026-12-23 this step had no pass or fail: its result was the answer to "does the list this feature exists to shorten keep the IDs, and for how long", and it went in `NP-ANALYTICS-001` §7.6 in place of "not verified".

Then confirm what the query log keeps of the relay's work (`NP-ANALYTICS-001` §7.6: ClickHouse fills query parameters into the logged text):

```bash
$CH --param_id "$PROBE" --query "SELECT count() FROM system.query_log WHERE user = 'np_erase' AND position(query, {id:String}) > 0"
$CH --param_id "$PROBE" --query "SELECT count() FROM posthog.sharded_query_log_archive_v3 WHERE position(query, {id:String}) > 0"
```

**Record:** both counts. Above 0 in `system.query_log` is what the source predicts; 0 there would mean this ClickHouse logs parameters unsubstituted, and goes in `NP-ANALYTICS-001` §7.6. **The archive's count must be 0:** step 4 stopped it. Above 0 means a view still copies the query log; run `stop_query_archive.py --check`, record what it names, and stop.

### Step 8 · It all still holds after an upgrade

A PostHog upgrade can recreate the events table, which drops its TTL, or rename it, which breaks the relay. After any move to a new PostHog commit (`NP-ANALYTICS-001` §7.3; and the first time, by rehearsing one on a copy), repeat steps 1 to 6. `apply_event_retention.py --check` is the quick test for the TTL, and `stop_query_archive.py --check` for the archive: PostHog's migration 0391 dropped and rebuilt the archive's view to add a column, so a later one may build it again.

## 5. Maintain PostHog

None of these has a calendar interval: each is tied to an event or to something you can measure. A step that would need a fixed interval to mean anything has none until someone derives one (`CLAUDE.md` §19).

| When | Do |
|------|----|
| **Every time the stack is started or restarted** | `docker compose ps`, then web's `/_health` as in §4 step 1. Both must be clean. |
| **Before and after moving to a new PostHog commit** | Back up (below). Follow the upgrade procedure of `NP-ANALYTICS-001` §7.3 (`pin_posthog.py --commit`, the checks, `--fetch-tree`, `docker compose up -d`), watch `docker compose logs -f web` until it serves, then run steps 1 to 6 of §4. Never `docker compose pull` a floating tag. Do not leave an upgraded stack unchecked: until step 4 and step 5 pass, the 30-day promise is not kept. |
| **When `EVENT_RETENTION_DAYS` changes** | `apply_event_retention.py --apply`, then `--check`; repeat the person-retention step by hand (§3 step 7); write both in the change log. A value above 30 prints the policy warning: that decision is the principal's. |
| **When the project or the stack is recreated** | All of §3, then all of §4. A recreated project starts with PostHog's defaults. |
| **When a disk alarm or `df` shows the volumes filling** | `NP-ANALYTICS-001` §7.5 has the expected usage. At 30-day retention the event storage is about a third of the 90-day figure. Check that step 4's TTL is still present before adding disk. |
| **When a right-to-erasure request reaches you** | A person's own withdrawal needs nothing from you: the app sends the ID to the relay. For a request made another way, `NP-ANALYTICS-001` §7.2. |
| **When a key is suspected exposed** | Rotate the exposed value in `.env` (`POSTHOG_SECRET`, the object-storage keys, `ERASE_CLICKHOUSE_PASSWORD`, `RETENTION_CLICKHOUSE_PASSWORD`, …), then `docker compose up -d`. A rotated retention password also needs `RETENTION_CLICKHOUSE_PASSWORD` re-exported for the script. PostHog's own [Postgres](GLOSSARY.md#postgresql) and ClickHouse passwords are fixed in its files and are not secrets: the network is their boundary (`NP-ANALYTICS-001` §2). The relay's `np_erase` password is the only one the internet-facing relay holds. |

**Backups** (`NP-ANALYTICS-001` §7.4): both volumes, PostgreSQL by `pg_dump` and ClickHouse by `BACKUP DATABASE`. **A backup keeps what retention and the relay delete.** A restored backup brings back events older than the TTL and IDs a person had erased, so: restore only into a stack that will then run step 4's `--apply`, and keep backups no longer than the retention. Store them apart from any UHDR backup, with their own access control.

**What does not need doing:** the relay holds no state to maintain (its counters are in memory), Kafka's 24-hour log retention is set in the compose file, and ClickHouse's system-log TTLs are in `clickhouse/np-privacy.xml`.

## 6. When something fails

| Symptom | Likely cause | What to do |
|---------|--------------|------------|
| `docker compose up` stops with "Set … in .env" | A secret is empty | Fill it as `.env.example` shows. None defaults. |
| The erasure relay exits at once with "version guard: ClickHouse … is older than 24.10" | The ClickHouse running is not the pinned one | Find what overrides the image (`CLICKHOUSE_SERVER_IMAGE`, an edited file); run the pinned stack (`NP-ANALYTICS-001` §7.3) |
| `apply_project_settings.py` exits 2, "refused with [HTTP](GLOSSARY.md#http) 401/403" | The personal API key is wrong or lacks the project | Create a key in PostHog under the user that owns the project |
| `apply_project_settings.py` exits 2, "not in the server's answer" | This PostHog version names the field differently | Record the version, raise it against `OI-ANALYTICS-02`. Do not edit the script to skip the field. |
| `apply_event_retention.py` exits 2, "was not found in the store" | The events table is not `posthog.sharded_events` | §4 step 2 |
| `apply_event_retention.py --check` exits 1 after it passed | An upgrade recreated the table | `--apply`, `--check`, then §4 steps 4 to 6 |
| `stop_query_archive.py --check` exits 1, "copies system.query_log", after it passed | A PostHog migration built the archive's view again | `--apply`, then `--check`; the 3-day TTL bounded the copy meanwhile (§4 step 4) |
| The relay answers `502` | The store refused the mutation (wrong grant, ClickHouse down) | The app keeps the ID and asks again at its next launch, so nothing is lost. Fix the grant (§4 step 5) and watch the relay's counters at shutdown. |
| The relay answers `429` | A flood, or a burst of withdrawals | The app retries at its next launch. Raise `ERASE_RATE_PER_SECOND` only if real traffic needs it. |
| The relay answers `404` or `401` | Caddy is not routing `/np/erase`, or something in front is refusing it | The app keeps every ID on these (`REQ-SW03-19` (b)), so nothing is lost, but nothing is erased either. Fix the route, then §4 step 6. |
| A person says they withdrew and want proof | There is none to give by design: the relay keeps no log of IDs | The ID is on their phone only until the relay accepts it, and after the erase it is on nobody's. Say that (`NP-APP-TELEMETRY-001` §5). |

## 7. The record

Copy this table into the deployment's change log for each run of §4. **A blank line is a step not done.**

| Step | Date | Run by | Result (pass, or what failed) | Evidence (the output that shows it) |
|------|------|--------|-------------------------------|-------------------------------------|
| 1 stack, with the PostHog commit and ClickHouse version, and its logs kept at most 30 days | | | | |
| 2 the tables holding `distinct_id` are those of Appendix A (A.2), and `posthog.sharded_events` is the events table | | | | |
| 3 project settings take | | | | |
| 4 retention TTL takes and deletes | | | | |
| 5 relay `--self-check` | | | | |
| 6 relay through the proxy, and the logs hold no ID | | | | |
| 7 what the mutation leaves behind | | | | |
| 8 repeated after an upgrade | | | | |
| Person retention set by hand (§3 step 7) | | | | |

**When steps 1 to 6 have passed on a real stack,** the person who ran them closes the loop in the repository, in one change: `OI-ANALYTICS-01` (2) and `OI-ANALYTICS-02` in `docs/status/pending-decisions.md` (say which version it was true for), the "not verified" and "NOT YET EXERCISED" notes in `NP-ANALYTICS-001` §3.4 and §7.6, and in the docstrings of `erase_relay.py`, `apply_event_retention.py` and `apply_project_settings.py`, and the step-7 answer in `NP-ANALYTICS-001` §7.6. Only then may an ID be called erased and retention called a control. **A step that fails is not closed by this manual:** it becomes an [open item](GLOSSARY.md#open-item) against the document that owns the assumption.

## 8. Related documents

| Document | What it is for here |
|----------|---------------------|
| `NP-ANALYTICS-001` | The stack's specification: architecture, privacy settings, denylist, relay contract |
| `NP-APP-TELEMETRY-001` | The telemetry policy: what may be collected, and the 30-day deletion promise |
| `NP-INFRA-001` | The other services NeurOne operates, and the choice between PostHog cloud and self-hosted |
| `NP-SW-001` | `REQ-SW03-19`, `-21`, `-22` and `-34`: the app's queue, the settings script, the relay and the retention script |
| `docs/reference/data-architecture-detail.md` | `REQ-SHDR-23`: what §9 sets up, and why each part is required; `REQ-SHDR-06`, `REQ-SHDR-07` (j): what §10 checks |
| `docs/status/pending-decisions.md` | `OI-ANALYTICS-01`, `OI-ANALYTICS-02`, `OI-PRIV-56`; `OI-PRIV-76`, `OI-FLEET-01` (the fleet database) |

## 9. The SHDR fleet database

The fleet database holds the SHDR (System Health Data Record) every registered helmet's phone uploads. Its design and the reasons for each rule below are `NP-INFRA-001` §3.4 items 5 and 6 and `REQ-SHDR-23` (`docs/reference/data-architecture-detail.md` §5.4). The ingest service (`infra/fleet/ingest`) checks the server settings it can read for itself every time it connects, and refuses to run on a server that breaks one, so starting it is the first check. This chapter is what it cannot see: who reads the database and whether that is recorded, where the month keys are, and who can reach both. **Not yet exercised:** no deployment runs the ingest (`OI-FLEET-01` (e)). The reference files are checked by `ci/test_fleet_db_deploy.py`, on a live PostgreSQL with pgaudit, in CI.

### 9.1 Before you start

| You need | Why |
|----------|-----|
| A host for PostgreSQL and the ingest together, with the kernel audit daemon (`auditd`) | The ingest connects over the local socket with peer authentication (`NP-INFRA-001` §3.4 item 5); `auditd` records access to the month keys |
| pgaudit for the server's major version (Ubuntu: `postgresql-<v>-pgaudit`; PostgreSQL licence) | Object auditing (§9.2 step 2) |
| An encrypted file system for `/var/lib/neurone-fleet-ingest` (dm-crypt/LUKS, or the provider's encrypted volume), on its own mount | Overwriting a destroyed key does not erase it from a copy-on-write or wear-levelled disk; the file system's own encryption does |
| The names of the people who will hold root on the host, **at most two**, each approved by the CEO before access is given (`UC-406`) | They are the one account that reaches both staging and the keys (§9.4) |
| A write-once store owned by the Privacy Lead, with a 12-month deletion lock and a deletion rule after it, and a forwarder from the host to it | The audit log (§9.2 step 7), the same arrangement as the analytics read log (`NP-ANALYTICS-001` §7.7) |
| A checkout of this repository at the revision you deploy, and the deployment's change log | The files named below are in `infra/fleet/ingest/deploy/`; the change log is the record (§9.5) |

### 9.2 Set it up

1. **The database.** Install PostgreSQL. Include `deploy/postgresql.conf` and then `deploy/pgaudit.conf` from the server's `postgresql.conf` (`include '…'`). `pgaudit.conf` sets `shared_preload_libraries = 'pgaudit'`: if the server preloads other libraries, list them all on that one line. Restart the server. Load `ci/shdr/shdr_fleet_schema.sql`, then `infra/fleet/ingest/shdr_batch_writer.sql`, then `deploy/roles.sql`, as `postgres`. `roles.sql` sets `np_prediction_return`'s audit exemption, which only a superuser may.
2. **The audit role.** Run `deploy/audit.sql` as `postgres`. It makes `np_auditor`, which nobody logs in as and nobody is granted, and gives it the privileges whose use pgaudit logs. Never grant `np_auditor` to a person: it holds every privilege on the SHDR tables.
3. **People who read.** Each person who reads the fleet database has their own login role, granted `np_shdr_reader`, never a shared one: the audit line names the login. Each person who handles warranty claims has their own login role granted `np_claims_reader`, which reads `predictions_for_claims` and nothing else. **Never grant one person both:** a claim's handling never reads the fleet tables (`REQ-SHDR-26` (c), (d)). No person has a superuser login: `SELECT rolname FROM pg_roles WHERE rolsuper;` returns `postgres` only, and `pg_hba.conf` admits `postgres` only as `local all postgres peer`.
4. **The ingest's account.** Create the OS account `np-ingest`, not in the `postgres` group. Mount the encrypted file system at `/var/lib/neurone-fleet-ingest`; create `keys` under it, owned by `np-ingest`, mode `0700`. Use `deploy/ingest.env` for the service's environment, adding the live-token list's file and key (`NP-INFRA-001` §3.3e). Add `pg_hba.conf`'s `local shdr np_ingest,np_prediction_return peer map=np_fleet`, and in `pg_ident.conf` map `np-ingest` to `np_ingest` and to `np_prediction_return` under the map name `np_fleet` (`deploy/roles.sql` shows the lines). No other account may log in as either: `np_prediction_return`'s reads are not audited.
5. **Backups.** Give every backup of the host `deploy/backup-exclude.txt` as its exclusion list (restic `--exclude-file`, borg `--exclude-from`, rsync `--exclude-from`). A database backup (`pg_basebackup`, `pg_dump`) does not reach the key directory, which is outside the data directory; the database's own backups and [WAL](GLOSSARY.md#wal) archives may be kept, because staging in them is sealed.
6. **The key directory's audit.** Install `deploy/month-keys.rules` in `/etc/audit/rules.d/` and run `augenrules --load`.
7. **The audit log.** Forward the PostgreSQL server log and the kernel audit log's `np-month-keys` lines off the host to the Privacy Lead's write-once store. Nobody who runs the database may edit or delete that store.
8. **Start the ingest.** It refuses to run, and says why, if a setting it reads is wrong or any role but itself and the superusers can reach `np_stage`.

### 9.3 Check it

Run each as the named account and compare with the expected result. A difference is a failure: fix it before the ingest takes uploads.

| # | Check | Expected |
|---|-------|----------|
| 1 | As `postgres`: `SHOW shared_preload_libraries; SHOW pgaudit.role; SHOW pgaudit.log; SHOW pgaudit.log_statement; SHOW pgaudit.log_parameter; SHOW log_line_prefix;` | `pgaudit` (among others), `np_auditor`, `none`, `off`, `off`, a prefix holding `%u` and `%m` |
| 2 | As `postgres`: `SELECT rolcanlogin, (SELECT count(*) FROM pg_auth_members m WHERE m.roleid = r.oid) FROM pg_roles r WHERE rolname = 'np_auditor';` | `f`, `0` |
| 3 | As `postgres`: the query of `ci/test_fleet_db_deploy.py` L5 (every public table against `has_table_privilege('np_auditor', …)` for `SELECT`, `INSERT`, `UPDATE`, `DELETE`) | No row |
| 4 | As your own reader login: `SELECT count(*) FROM devices;` then read the server log | One line `<time> [<pid>] <you>@shdr LOG:  AUDIT: OBJECT,…,READ,SELECT,TABLE,public.devices,<not logged>,<not logged>,1`, with no statement text |
| 5 | Stage one upload through the gateway, then read the server log | No `AUDIT:` line, and no line naming the device |
| 6 | As `postgres`: `SELECT rolname FROM pg_roles WHERE rolsuper;`, then the query of `ci/test_fleet_db_deploy.py` L6 (every right on the predictions), then `SELECT rolname FROM pg_roles WHERE NOT rolsuper AND pg_has_role(oid, 'np_claims_reader', 'MEMBER') AND pg_has_role(oid, 'np_shdr_reader', 'MEMBER');` | `postgres`; `np_prediction_return` with `SELECT` on `predictions`, `np_claims_reader` and the claims handlers with `SELECT` on `predictions_for_claims`, and nobody else; no row |
| 7 | As root: `stat -c '%U %a' /var/lib/neurone-fleet-ingest/keys`; `id -nG np-ingest`; `runuser -u postgres -- ls /var/lib/neurone-fleet-ingest/keys` | `np-ingest 700`; no `postgres`; `Permission denied` |
| 8 | As root: `findmnt -no SOURCE -T /var/lib/neurone-fleet-ingest/keys`, then `lsblk -no TYPE -s <that source>` | `crypt` among the types (or the provider's record that the volume is encrypted) |
| 9 | As root: `auditctl -l \| grep np-month-keys`; `ls /var/lib/neurone-fleet-ingest/keys`; `ausearch -k np-month-keys -ts recent` | The rule; your `ls` recorded under your login |
| 10 | The backup tool's dry run of a full host backup, filtered for `neurone-fleet-ingest/keys` | Nothing |
| 11 | In the Privacy Lead's store: the lines of checks 4 and 9 have arrived; an attempt to delete one is refused | Both present; refused |

### 9.4 What these checks cannot show

**Root on the host reaches both** `np_stage`'s files and the open month's key, and so the open month's arrival order and times, and can stop the kernel audit before it does; a PostgreSQL superuser can turn its own session's pgaudit off (pgaudit's own README: "It is not possible to reliably audit superusers"). That is why root and superuser are kept to the people named in §9.1, and why every one of their sessions should be one they can account for in the change log. A written month is out of everyone's reach once its key is destroyed.

### 9.5 The record

Copy this table into the deployment's change log at setup and after every change to it. **A blank line is a step not done.**

| Step | Date | Run by | Result (pass, or what failed) | Evidence (the output that shows it) |
|------|------|--------|-------------------------------|-------------------------------------|
| Root holders on the host (names, at most two) and the CEO's approval of each | | | | |
| §9.2 steps 1 to 8 | | | | |
| §9.3 checks 1 to 6 (database) | | | | |
| §9.3 checks 7 to 9 (key directory, encryption, kernel audit) | | | | |
| §9.3 check 10 (backup exclusion) | | | | |
| §9.3 check 11 (the audit log reaches the locked store) | | | | |

### 9.6 Maintain it

| When | Do |
|------|----|
| **After every change to the SHDR schema** | Run `deploy/roles.sql` and then `deploy/audit.sql` again, then §9.3 checks 3 and 6. A grant to all tables reaches only the tables that exist when it runs. |
| **When a person joins or leaves the readers or the claims handlers** | Create or drop their own login role; never share one, and never grant one person both roles (§9.3 check 6). |
| **When a root holder changes** | The CEO approves the new holder before access is given; record it as in §9.5. |
| **At least quarterly, and whenever a line below appears** | The Privacy Lead reviews the audit log (`UC-405`). Each of these should never happen and needs a recorded reason: a read of `np_stage` outside a month's batch; a write to the SHDR tables by anyone but `np_ingest`; an `np-month-keys` line; a superuser session. |
| **When pgaudit or PostgreSQL is upgraded** | §9.3 checks 1 to 5. |


## 10. The SHDR fleet ingest edge and the ingest service

The ingest edge is the server in front of `POST /v1/shdr`, which only the [Oblivious HTTP](GLOSSARY.md#ohttp) gateway posts to. It must write the client's address and the device token in no log, write no access-log line for an upload, keep its logs only as long as the operator has chosen, hand the ingest no address, and admit only a gateway over mutual [TLS](GLOSSARY.md#tls) 1.3 (`NP-INFRA-001` §3.3a, §3.3b; `REQ-SHDR-06`, `REQ-SHDR-07` (j)). `infra/fleet/Caddyfile` is the reference, and CI shows the reference does all of this, running (`ci/test_fleet_edge_live.py`). **CI cannot show that a deployment does** (`OI-FLEET-01` (e)): this chapter is how a deployment shows it, and what it writes down. The ingest service behind the edge runs on the database host of §9.

### 10.1 Before you start

| You need | Why |
|----------|-----|
| The edge host, and root on it | The check reads the edge's log files, which only root and the server's own account can read |
| A gateway client certificate and its key, issued by the gateway CA the edge trusts, and the CA the edge's own certificate chains to | The check connects as a gateway does (`NP-INFRA-001` §3.3b) |
| Every log the request path writes: the edge's access and error logs, and any log of a load balancer, firewall or cloud gateway in front of it | A log the check is not given is a log it cannot search (§10.4) |
| A log retention, and the reason for it | How long the edge keeps its logs is the operator's choice, made for each deployment (`OI-FLEET-01` (f), the user 2026-12-21). The reference sets no figure: Caddy refuses it without one. Shorter keeps less for anyone who takes the logs; it must still outlast the time between your reviews of them, or a probe of the edge is gone before anyone reads it. Write the reason down (§10.5) |
| The number of uploads you expect in a month at the deployment's fleet | The batch is measured at that size (§10.3 check 5) |
| The database host of §9 before it holds the fleet's data, or a host of the same size | The batch benchmark stages a synthetic month on a throwaway server there |

### 10.2 Set it up

1. **The edge.** Run `infra/fleet/Caddyfile` with Caddy 2.8 (the version CI validates and runs it with), setting `FLEET_HOST`, `FLEET_UPSTREAM`, `FLEET_TLS_CERT`, `FLEET_TLS_KEY` and `FLEET_CLIENT_CA` as its header says, and `FLEET_LOG_KEEP` to the retention of §10.1 (a Caddy duration such as `72h`; Caddy rounds it up to whole days). Another server (nginx, a cloud API gateway) may be used if it meets `NP-INFRA-001` §3.3a items 1 to 3 and §3.3b's mutual TLS; check 2 is the same for any server, and check 1 applies to Caddy only.
2. **The ingest service.** On the database host, after §9: start `neurone-fleet-ingest` as `np-ingest` with `deploy/ingest.env`. It checks the server's settings itself and refuses to start, saying why, if one is wrong.

### 10.3 Check it

Run each as the named account and compare with the expected result. A difference is a failure: fix it before the edge takes uploads.

| # | Check | Expected |
|---|-------|----------|
| 1 | Caddy only, from a checkout of this repository at the deployed revision: `python3 ci/test_fleet_ingest_config.py --caddyfile <the deployed Caddyfile>` | `fleet ingest: F1-F7 hold` |
| 2 | As root on the edge host: `python3 ci/test_fleet_edge_live.py --deployed <FLEET_HOST>:<port> --server-ca <CA> --client-cert <gateway cert> --client-key <gateway key> --log <access log> --log <error log> [--log <each other log of §10.1>] --client-address <the address the edge sees this host connect from>` | `Deployed fleet ingest edge (E1, E3, E5): PASS`. It sends one probe under a random token that is on no live-token list, so the ingest refuses it and stores nothing (`REQ-SHDR-16`). Its E3 also fails if the probe upload left a line in any log given, or if its request to another path left none |
| 3 | Not Caddy: the server's log configuration | The ingest route writes no access-log line; every log is rolled by age within the retention recorded in §10.5, and by size at 1 MiB or less (`REQ-SHDR-06` (c); `UC-335`) |
| 4 | On the database host: the ingest service's start log | No refusal; it names the key directory and the database it serves |
| 5 | As root on the database host before it holds the fleet's data, or on a host of the same size: `infra/fleet/ingest/bench/batch_month.sh <helmets> 30 80`, with helmets × 30 at least the month of §10.1 | The flush completes; record its `longest_statement_s`, `parts`, `seconds` and `service_peak_rss_kb`. The longest statement must be inside the 600 s the ingest's database client waits (`UC-244`); if it is not, a smaller part size (`UC-417`) is a change to `infra/fleet/ingest`, not to the deployment |

### 10.4 What these checks cannot show

- **That the relay and the gateway are run by different parties**, and that the relay keeps no log (`OI-FLEET-01` (a)). Nothing at the edge can show it.
- **A log the check was not given.** The probe searches the files named in check 2. A load balancer, firewall or cloud gateway in front of the edge that logs requests is part of the edge for this purpose: give its log too, or show it logs nothing.
- **What the ingest was handed** (CI's E2). A deployment's ingest is not watched; the reference shows the edge hands it no address, and check 1 shows a Caddy deployment is the reference.
- **The runtime log's error lines** (CI's E4): provoking one would mean stopping the ingest. Check 1 shows a Caddy deployment's runtime log has the same filter.

### 10.5 The record

Copy this table into the deployment's change log at setup and after every change to it. **A blank line is a step not done.**

| Step | Date | Run by | Result (pass, or what failed) | Evidence (the output that shows it) |
|------|------|--------|-------------------------------|-------------------------------------|
| The edge's server and version, and the logs on the request path (§10.1) | | | | |
| The log retention set (`FLEET_LOG_KEEP`, or the server's own setting) and the reason for it (§10.1) | | | | |
| §10.2 steps 1 and 2 | | | | |
| §10.3 check 1 (Caddy) or check 3 (any other server) | | | | |
| §10.3 check 2 (the live probe) | | | | |
| §10.3 check 4 (the ingest starts) | | | | |
| §10.3 check 5 (the batch at the deployment's month: helmets, longest statement, parts, time, memory) | | | | |

### 10.6 Maintain it

| When | Do |
|------|----|
| **After every change to the edge's configuration, its server's version, or anything in front of it that logs** | §10.3 checks 1 (or 3) and 2 |
| **When the log retention changes** | Record the new figure and its reason (§10.5), then §10.3 check 1 (or 3) |
| **When a month's uploads pass the month measured in check 5** | §10.3 check 5 at the new size |
| **When `infra/fleet/ingest` changes the batch** | §10.3 check 5 |


## Appendix A. Record of the run of 2026-12-15 on a throwaway stack (`OI-PRIV-56`)

**What it was.** The pinned stack, PostHog `b70ceb9c3d423a66e11546a422d9623de69ade6a` (pinned 2026-11-27) with ClickHouse `26.9.5.2-posthog-c73aad4ad67d`, its images pulled by digest, started in a cloud container from a fresh `.env` with random secrets and a project made for the run. **No real person's data**: every ID below is a random value made for the run. **Every result is true for that commit and that ClickHouse build only**, and for an event of the app's capture shape only (A.3). It is the record §7 asks for, kept here because that stack had no deployment change log; it is **not a deployment's run**.

**Deviations from §4, and why.**
- **No journald on that host.** A local override, not in the repository, set every service's logging to `json-file`, so step 1's journald checks could not apply; a deployment's host must pass them.
- **Redpanda refused to start under the container's open-file limit**; the same override raised its `nofile` to 20,000.
- **No real OIDC provider or AWS account**, so `oauth2-proxy`, `read-log-forwarder`, `capture-logs` and `ingestion-logs` crash-looped; so did `feature-flags` (no GeoIP file), `ingestion-error-tracking`, and `property-defs-rs` and `property-defs-ai` (the host had no IPv6). None of them carries the app's events. `/_health` through the proxy answered 503, because Caddy sends that path through the operator login; web's own `/_health` answered `ok` (200) inside its container.
- **The data map (A.2 to A.4) was searched as PostHog's `default` from loopback**, because the operator role may read only the five tables; step 2 now says this search is made on a throwaway stack only.
- **Four faults in NeurOne's files were found and fixed in the same change** (§4's rule: a wrong assumption is a change to the script and its tests): the relay's version guard refused the build suffix, so the relay did not start; `.env.example`'s recipe for `ENCRYPTION_SALT_KEYS` gave a 44-character key, and web's migrations refuse any key but 32 characters; `stop_query_archive.py --apply` truncated a Buffer, which 26.9 refuses (code 48, HTTP 501); and `apply_erase_view.py --check` compared the authored text, which 26.9 never stores as written (it prints `IN ({ids:Array(String)})` and `(key['distinct_id']) IN`), so it failed even on the original view. The check now compares with the server's own `formatQuerySingleLine` of the authored query, which keeps the comparison exact; it is raised against `OI-ANALYTICS-03` as step 5 asks.
- Step 3 was not run (it needs a personal API key and is `OI-ANALYTICS-02`'s, outside `OI-PRIV-56`); step 8 does not apply (no upgrade).

**A.1 The record.**

| Step | Date | Run by | Result (pass, or what failed) | Evidence (the output that shows it) |
|------|------|--------|-------------------------------|-------------------------------------|
| 1 stack, with the PostHog commit and ClickHouse version, and its logs kept at most 30 days | 2026-12-15 | NeurOne Software Engineering (an automated session, for `OI-PRIV-56`) | **Pass, except the log retention, which could not apply** (no journald; above) | `pin_posthog.py --check`: `posthog pin: holds`; `SELECT version()`: `26.9.5.2-posthog-c73aad4ad67d`; relay log: `version guard: ClickHouse 26.9.5.2-posthog-c73aad4ad67d (minimum 24.10)`; `default` from the relay's container: HTTP 401; `log_retention_ms`: `86400000`; system logs: `backup_log crash_log query_log session_log user_query_log` (`user_query_log` is ClickHouse 26.9's per-user view of `query_log`, engine `SystemUserQueryLog`, not a store of its own; the operator role sees only `query_log` in this list, so the line is read as an administrator); 40 services running, 7 restarting (above) |
| 2 the tables holding `distinct_id` (A.2), and `posthog.sharded_events` is the events table | 2026-12-15 | as above | **Pass; the data map made** (A.2 to A.4) | A.2, A.3 |
| 3 project settings take | — | — | **Not run** (above) | — |
| 4 retention TTL takes and deletes | 2026-12-15 | as above | **Pass** | `--apply` and `--check` exit 0: `event retention is 30 days on: posthog.sharded_events, posthog.sharded_events_json, posthog.sharded_tophog, posthog.ingestion_warnings_v2`; `event retention is at most 30 days, by PostHog's own TTL, on: posthog.sharded_events_recent, posthog.sharded_events_json_recent, posthog.events_dead_letter_queue, posthog.duplicate_events`; `query archive retention is 3 days on: posthog.sharded_query_log_archive_v3`. The probe 40 days old, inserted as the operator: refused with code 497 until `--materialized_views_ignore_errors 1` was added; then count 0 before and after `OPTIMIZE … FINAL` (dropped at insert). `stop_query_archive.py --apply` and `--check` exit 0: `PostHog's query archive is stopped: no view copies system.query_log, and every query_log_archive table is empty` |
| 5 relay `--self-check` | 2026-12-15 | as above | **Pass**, with the relay stopped first (step 5) | `apply_erase_view.py --apply` and `--check` exit 0, naming the five views; `SHOW GRANTS FOR np_erase_definer`: `SELECT(distinct_id)` on the four event tables, `SELECT(key)` on `sharded_tophog`; hosts `[] [] [] []`. Self-check: `self-check: seen before the erase True (in 5 of 5 tables), left in the queue 0, seen after False, direct read of the events table refused True`, exit 0. `np_check` dropped; the relay started again. With the relay running, `np_check` was refused (`session_log`: `LoginFailure`), which is why step 5 stops it |
| 6 relay through the proxy, and the logs hold no ID | 2026-12-15 | as above | **Pass** | Probe inserted now; `POST /np/erase` for it: 202, and after one batch 200; `{"distinct_id":"not-valid"}`: 400; `GET`: 405. Count of the probe, as the operator, in each of the five tables: 0. `docker compose logs caddy erase-relay \| grep <probe>`: nothing |
| 7 what the mutation leaves behind | 2026-12-15 | as above | **Recorded (no pass or fail)** | A.5 |
| 8 repeated after an upgrade | — | — | Does not apply | — |
| Person retention set by hand (§3 step 7) | — | — | Not done (a throwaway project) | — |

**A.2 Every ClickHouse table with a `distinct_id` column** (step 2's last query, as `default`; the TTL each has after step 4). 28 tables: `clickhouse_cleanup_orphaned_distinct_ids` and `clickhouse_cleanup_revived_distinct_ids` (14 days); `duplicate_events` (7 days); `events_dead_letter_queue` (4 weeks); `hog_invocation_results_data` and `message_assets_data` (30 days); `ingestion_warnings_v2` (30 days, set; PostHog's 90); `person_distinct_id`, `person_distinct_id2`, `person_distinct_id_overrides`, `sharded_person_group_membership`, `sharded_precalculated_events`, `sharded_precalculated_person_properties`, `sharded_raw_sessions`, `sharded_raw_sessions_v3`, `sharded_session_replay_events` and `sharded_sessions` (none); `sharded_ai_events` (`drop_date`); `sharded_distinct_id_usage` (7 days); `sharded_events` and `sharded_events_json` (30 days, set; PostHog's none); `sharded_events_recent` and `sharded_events_json_recent` (9 days); `sharded_experiment_exposures_preaggregated` and `sharded_experiment_metric_events_preaggregated` (`expires_at`); `sharded_flag_evaluations` (92 days); `sharded_heatmaps` (90 days); `sharded_performance_events` (3 weeks). **The query misses one place:** `sharded_tophog` keeps the ID as the map key `key['distinct_id']`, not as a column, and only the search of A.3 found it. The tables with no TTL or a longer one that the app's events did not reach (A.3) are the ones a change to the capture shape could bring in.

**A.3 Where one event of the app's shape lands.** Probe `40389521-aa45-40ae-b242-0250538a1d58`, sent at 2026-12-15T15:27:55Z to `http://127.0.0.1:8000/capture/` with exactly the body `PostHogAnalyticsBackend` sends (`api_key`, `event`, `distinct_id`, and the properties `$process_person_profile` false and `$geoip_disable` true; no `$session_id`, no timestamp); answer 200 `{"status":"Ok"}`. Then `SELECT count()` of the probe in each table of A.2: 1 in `sharded_events`, `sharded_events_json`, `sharded_events_recent` and `sharded_events_json_recent`, 0 in the other 24. Then a search of the probe's text in every table with rows, in every database: the four above, **5 rows in `sharded_tophog`**, and the query log and query archive, which held only the run's own lookup queries (the archive was then stopped, step 4). The materialized views and Kafka tables explain the path: topic `clickhouse_events_json` feeds `sharded_events`, `sharded_events_json` and `sharded_events_json_recent` (and `person_group_membership` and the usage pre-aggregation, which got nothing); `sharded_events` feeds `sharded_events_recent` and the session tables on insert (nothing, without a `$session_id`); topic `clickhouse_tophog` feeds `sharded_tophog`.

**A.4 Outside ClickHouse.** Redpanda: every topic holding records read from its start, the probe found in `events_plugin_ingestion` (the message key `<token>:<probe>`, the value and a `distinct_id` header), `clickhouse_events_json` (1) and `clickhouse_tophog` (5), and in no other topic; every topic at `retention.ms` 86400000 and `segment.ms` 1209600000 (Redpanda's `log_segment_ms` default) with `segment.bytes` 134217728, all `DEFAULT_CONFIG`. Postgres (`posthog`, `cyclotron_node`, `temporal`, `temporal_visibility`): 0 matches; `posthog_person`, `posthog_persondistinctid` and `posthog_personlessdistinctid` empty. Redis (152 keys) and Valkey: 0. A byte search of every volume: 0 files in the object-storage, [SeaweedFS](GLOSSARY.md#seaweedfs), etcd, Postgres and ZooKeeper volumes at capture time; matches only in ClickHouse's and Redpanda's data. Every container's log: 0. No backup is configured in the stack.

**A.5 What the erase leaves behind** (step 7). `system.mutations` held one finished row per table per batch, its command carrying the erased IDs in plain text, for example `(DELETE WHERE distinct_id IN _CAST(['40389521-aa45-40ae-b242-0250538a1d58', …], 'Array(String)'))` and `(DELETE WHERE (key['distinct_id']) IN _CAST([…], 'Array(String)'))` on `sharded_tophog`; `finished_mutations_to_keep` is 100. ZooKeeper's `/datalog/version-2/log.1` held the ID after the erase (autopurge: 3 snapshots, every hour; the log rolls at ZooKeeper's `snapCount`). `system.query_log`: 30 entries of `np_erase` holding the ID (its lookups and deletes, the parameters filled in), and 106 more from the run's own searches, all under its 3-day TTL; the archive: 0. Outdated parts of `sharded_events` and `sharded_tophog` still held the ID ten minutes after the mutation (`old_parts_lifetime` 480 s) and were gone at the recheck, 16:10 UTC.

---

## Document history

| Rev | Date | Author | Change |
|-----|------|--------|--------|
| 1 | 2026-11-20 | NeurOne Software Engineering | New document. PostHog configuration, the real-stack check for `OI-ANALYTICS-01` (2), maintenance and failure handling. Not yet exercised: every command in §4 is unrun. |
| 2 | 2026-11-27 | NeurOne Software Engineering | **§4 step 5: the relay self-check runs with --use-aliases, because ClickHouse admits np_erase only from an address the name erase-relay resolves to (OI-PRIV-50); what an authentication error means.** |
| 3 | 2026-11-27 | NeurOne Software Engineering | **§3 step 6: the retention script reads `RETENTION_CLICKHOUSE_PASSWORD` and runs as `np_retention`, not with PostHog's ClickHouse password (`OI-PRIV-47`).** |
| 4 | 2026-11-29 | NeurOne Software Engineering | **§2, §3, §4 step 1 and 8, §5, §6, §7: no release tag to set; the version is the pinned commit and moves only by the procedure of NP-ANALYTICS-001 §7.3; the version guard's failure is listed; the ClickHouse commands of §4 are marked as the old layout's until OI-ANALYTICS-03 (4) rewrites them.** |
| 5 | 2026-11-30 | NeurOne Software Engineering | **§3, §4 steps 1, 2, 4 and 5, §5: ClickHouse is queried through docker compose exec; step 1 refuses PostHog's default user from the relay's container and reads back the Redpanda retention and the system logs; step 2 lists every table holding distinct_id (OI-PRIV-56); step 5 uses a temporary np_check user admitted from the relay's host name only; the retention script runs in a container on analytics-internal (OI-ANALYTICS-03 (4)). Also (OI-PRIV-46, #1153): §3 step 0 (new): install the host's journald drop-in and the daily vacuum timer. §4 step 1 reads back that every container logs to journald, the 29-day retention and the enabled timer; the run record's step 1 row names it (OI-PRIV-46).** |
| 6 | 2026-12-01 | NeurOne Software Engineering | **§3 step 6: the retention script also sets the query archive's row TTL. §4 step 4 records that TTL; step 7 records whether the probe ID appears in the query log and the archive.** |
| 7 | 2026-12-01 | NeurOne Software Engineering | **§4 step 5: apply and check the erasure relay's narrow view before the relay's self-check, and what to record (OI-ANALYTICS-03 (5)).** |
| 8 | 2026-12-02 | NeurOne Software Engineering | **§4 step 5: the pass line is corrected to what the self-check prints, and names the refused direct read of the events table and what to do when it is not refused (OI-PRIV-48).** |
| 9 | 2026-12-02 | NeurOne Software Engineering | **§3 step 3a (new): create the operator role and each operator's own ClickHouse user as np_access_admin. §4: checks run as the operator's own user; user, role and view changes as np_access_admin; np_check is given INSERT only (OI-PRIV-47, REQ-SW03-45).** |
| 10 | 2026-12-02 | NeurOne Software Engineering | **§3 step 6, §4 steps 4, 7 and 8, §6: stop PostHog's query archive at setup and check it after every upgrade; step 7's archive count must now be 0 (OI-ANALYTICS-03, REQ-SW03-34 (g)).** |
| 11 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 12 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 13 | 2026-12-15 | NeurOne Software Engineering | **§4 steps 1, 2 and 4 to 7, §5, §7: step 2 checks the tables against the data map and redoes the map on a throwaway stack when they differ; the probe inserts take materialized_views_ignore_errors; step 5 stops the relay before the self-check and grants np_check INSERT on the five tables; step 6 expects 202 then 200; step 7 states what the mutation keeps; the health check asks web directly. Appendix A (new): the record of the run of 2026-12-15 on a throwaway stack, with its deviations (OI-PRIV-56).** |
| 14 | 2026-12-20 | NeurOne Software Engineering | **§1: a second chapter. §9 (new): the SHDR fleet database: what a deployment needs, the eight set-up steps, eleven checks, what they cannot show, the record and the maintenance (`REQ-SHDR-23`, `OI-PRIV-76` (b)). §8: two rows. Not yet exercised.** |
| 15 | 2026-12-21 | NeurOne Software Engineering | **§10 (new): the SHDR fleet ingest edge and the ingest service: what a deployment needs, the set-up, five checks (the file check on a Caddy edge, the live probe of the deployed edge and every log on its path, the log retention of any other server, the ingest's start, and the month's batch measured at the deployment's size against `UC-244`), what they cannot show, the record and the maintenance (`OI-FLEET-01` (e), `REQ-SHDR-06` (d)). §1, §8: the chapter listed. Not yet exercised on a deployment.** |
| 16 | 2026-12-21 | NeurOne Software Engineering | **§10: the log retention is chosen for the deployment with its reason (§10.1), set as `FLEET_LOG_KEEP` (§10.2 step 1) and recorded (§10.5); check 1 expects F1-F7; check 2 also fails on a log line for the probe upload; check 3 asks for no access-log line for an upload and the recorded retention, not 72 hours; a change of retention is recorded and rechecked (§10.6) (`OI-FLEET-01` (f), the user 2026-12-21).** |
| 17 | 2026-12-23 | NeurOne Software Engineering | **§4: step 1 reads back `log_segment_ms` (3600000) and says how to set it on an older Redpanda volume; step 5 grants `np_check` `SELECT` on `system.mutations` and its pass line adds "left in the batch table False, named in a kept mutation False", with what to do when either is `True`; step 7 now has a pass: the probe ID appears in no kept command (`OI-PRIV-56`, `REQ-SW03-22` (i)).** |
| 18 | 2027-01-01 | NeurOne Operations | **§9.2, §9.3 check 6, §9.6: the prediction return's login and its pg_hba.conf and pg_ident.conf lines, the claims handlers' role, never granted to a person who also reads the fleet tables, and running roles.sql again after every schema change.** |
