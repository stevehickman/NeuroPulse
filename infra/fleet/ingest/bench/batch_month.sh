#!/usr/bin/env bash
#
# Times one month's SHDR batch at a chosen fleet size (OI-PRIV-76 (c), UC-244; NP-INFRA-001 §3.4 item 5).
#
# A measurement, not a gate: it starts a throwaway PostgreSQL from this machine's binaries with the reference
# settings (deploy/postgresql.conf, plus track_functions = 'pl' so the server times its own functions), loads the
# SHDR schema and the batch writer, stages a synthetic month with examples/batch_month.rs (sealed exactly as the
# service seals), and runs the service's own flush on it. It prints what the example measures; the results it was
# run for are in NP-INFRA-001 §3.4 item 5.
#
# initdb refuses to run as root, so as root the server runs as the `postgres` user, as ci/run_shdr_constraint_tests.sh
# and infra/fleet/ingest/tests/ingest.rs do. Nothing outside the directory it makes is touched; it is removed at the
# end unless NP_BENCH_KEEP is set.
#
# Usage: infra/fleet/ingest/bench/batch_month.sh DEVICES UPLOADS_PER_DEVICE SOCKETS [PART_UPLOADS]
#   e.g. infra/fleet/ingest/bench/batch_month.sh 1000 30 80
# PART_UPLOADS sets the uploads to a part of the batch (OI-FLEET-03); the service's PART_UPLOADS by default.
set -euo pipefail

DEVICES=${1:?devices}
UPLOADS=${2:?uploads per device}
SOCKETS=${3:?sockets per helmet}
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CRATE="$(cd "$HERE/.." && pwd)"
REPO="$(cd "$CRATE/../../.." && pwd)"
export LC_ALL=C LANG=C

bin() {
    local found
    found=$(command -v "$1" 2>/dev/null || true)
    [[ -n "$found" ]] && { echo "$found"; return; }
    ls -d /usr/lib/postgresql/*/bin/"$1" 2>/dev/null | sort -V | tail -1
}
AS_PG=()
[[ $(id -u) -eq 0 ]] && AS_PG=(runuser -u postgres --)

WORK=$(mktemp -d -t np-batch-bench-XXXXXX)
[[ ${#AS_PG[@]} -gt 0 ]] && chown postgres "$WORK"
DATA="$WORK/data"
cleanup() {
    "${AS_PG[@]}" "$(bin pg_ctl)" -D "$DATA" -m immediate stop >/dev/null 2>&1 || true
    [[ -n "${NP_BENCH_KEEP:-}" ]] || rm -rf "$WORK"
}
trap cleanup EXIT

"${AS_PG[@]}" "$(bin initdb)" -D "$DATA" -U np --auth=trust >/dev/null
{
    cat "$CRATE/deploy/postgresql.conf"
    echo "track_functions = 'pl'"
    echo "listen_addresses = ''"
    echo "unix_socket_directories = '$WORK'"
} >> "$DATA/postgresql.conf"
"${AS_PG[@]}" "$(bin pg_ctl)" -D "$DATA" -l "$WORK/pg.log" -w start >/dev/null
"$(bin createdb)" -h "$WORK" -U np shdr
"$(bin psql)" -h "$WORK" -U np -d shdr -X -q -v ON_ERROR_STOP=1 -f "$REPO/ci/shdr/shdr_fleet_schema.sql"
"$(bin psql)" -h "$WORK" -U np -d shdr -X -q -v ON_ERROR_STOP=1 -f "$CRATE/shdr_batch_writer.sql"

# The month before the server's current month: the batch writes only a closed month.
MONTH=$("$(bin psql)" -h "$WORK" -U np -d shdr -X -tA -c "SELECT (DATE_TRUNC('month', NOW()) - INTERVAL '1 month')::date")
mkdir -p "$WORK/keys" && chmod 700 "$WORK/keys"
export NP_PG_HOST="$WORK" NP_PG_USER=np NP_PG_DB=shdr NP_BENCH_KEY_DIR="$WORK/keys"

cargo build --quiet --release --locked --manifest-path "$CRATE/Cargo.toml" --example batch_month
EXE="$CRATE/target/release/examples/batch_month"
echo "fleet: devices=$DEVICES uploads_per_device=$UPLOADS sockets=$SOCKETS month=$MONTH"
"$EXE" stage --month "$MONTH" --devices "$DEVICES" --uploads "$UPLOADS" --sockets "$SOCKETS"
# The month's staging is checkpointed before the batch, so the WAL measured is the batch's own.
"$(bin psql)" -h "$WORK" -U np -d shdr -X -q -c "CHECKPOINT"
"$EXE" flush --month "$MONTH" ${4:+--part-uploads "$4"}
echo "server: $("$(bin postgres)" --version); $(nproc) CPUs; $(awk '/MemTotal/ {print $2 " kB"}' /proc/meminfo)"
