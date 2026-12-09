/*
 * NeurOne Hub Control Program — the working-environment record (REQ-FWHUB-100)
 * Document: NP-FW-NVRAM-001 §8.5.1 (OI-NVRAM-24); NP-FW-HUB-001 REQ-FWHUB-100
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * See np_work_env.h.  RAM: two tables of 32 counters (the stored totals and the
 * seconds counted since the last commit), 256 B, and a few words of state.  The
 * record is encoded on the heartbeat task's stack (132 B) at a commit; the store
 * keeps its own envelopes.
 */

#include "np_work_env.h"

#include <string.h>

#include "np_cfg_store.h"

_Static_assert(NP_WENV_RECORD_BYTES == 132U, "NP-FW-NVRAM-001 §8.5.1: the record is 132 B");
_Static_assert(NP_WENV_RECORD_BYTES <= NP_CFG_REPLICA_MAX_PAYLOAD, "the record fits a replicated payload");
_Static_assert(NP_WENV_BANDS == 31U && NP_WENV_COUNTERS == NP_WENV_BANDS + 1U, "31 bands and a no-reading count");

/* ── The sensor until a part is fitted ───────────────────────────────────── */

static np_hub_status_t none_read(void *ctx, int16_t *out_dc)
{
    (void)ctx;
    (void)out_dc;
    return NP_HUB_ERR_NOT_PRESENT;
}

const np_wenv_sensor_t NP_WENV_SENSOR_NONE = { none_read, NULL };

/* ── State ───────────────────────────────────────────────────────────────── */

static const np_wenv_sensor_t *s_sensor = &NP_WENV_SENSOR_NONE;
static uint32_t s_stored[NP_WENV_COUNTERS];   /* the record as last read or written */
static uint32_t s_pending[NP_WENV_COUNTERS];  /* seconds counted since then         */
static bool     s_loaded;                     /* s_stored holds the record          */
static uint8_t  s_version;                    /* the version to write back          */
static bool     s_clock_started;
static uint32_t s_last_ms;
static uint32_t s_carry_ms;                   /* < 1000 after every poll            */
static uint32_t s_since_commit_s;
static volatile bool s_commit_requested;

#ifdef NPTEST_HOST
static bool s_released = (NP_WENV_DEMONSTRATION_PASSED != 0);
void np_wenv_test_set_released(bool released) { s_released = released; }
void np_wenv_test_pending(uint32_t out[NP_WENV_COUNTERS])
{
    memcpy(out, s_pending, sizeof s_pending);
}
#define WENV_RELEASED() (s_released)
#else
#define WENV_RELEASED() (NP_WENV_DEMONSTRATION_PASSED != 0)
#endif

static uint32_t sat_add(uint32_t a, uint32_t b)
{
    return (a > UINT32_MAX - b) ? UINT32_MAX : a + b;
}

/* ── The band index (NP-FW-NVRAM-001 §8.5.1) ─────────────────────────────── */

uint8_t np_wenv_band_index(int16_t t_dc)
{
    /* 100 × °F = 18·t + 3200, and k = floor((°F + 5) / 5), so
     * k = floor((18·t + 3700) / 500).  C division truncates toward zero, so a
     * negative numerator is floored by hand.  |18·t| ≤ 589,824 fits int32. */
    int32_t num = 18 * (int32_t)t_dc + 3700;
    int32_t k   = (num >= 0) ? (num / 500) : -(((-num) + 499) / 500);
    if (k < 0) {
        return 0U;
    }
    if (k >= 29) {
        return 30U;
    }
    return (uint8_t)(k + 1);
}

/* ── The codec ───────────────────────────────────────────────────────────── */

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8) & 0xFFU);
    p[2] = (uint8_t)((v >> 16) & 0xFFU);
    p[3] = (uint8_t)((v >> 24) & 0xFFU);
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void np_wenv_encode(const uint32_t counts[NP_WENV_COUNTERS], uint8_t version,
                    uint8_t out[NP_WENV_RECORD_BYTES])
{
    out[0] = (version == 0U) ? (uint8_t)NP_WENV_RECORD_VERSION : version;
    out[1] = (uint8_t)NP_WENV_BANDS;
    out[2] = (uint8_t)(int8_t)NP_WENV_LOW_EDGE_F;
    out[3] = (uint8_t)NP_WENV_WIDTH_F;
    for (uint32_t i = 0U; i < NP_WENV_COUNTERS; i++) {
        put32(&out[NP_WENV_HDR_BYTES + 4U * i], counts[i]);
    }
}

bool np_wenv_decode(const uint8_t in[NP_WENV_RECORD_BYTES],
                    uint32_t counts[NP_WENV_COUNTERS], uint8_t *version)
{
    if (in[0] == 0U) {
        return false;                         /* version 0 is never written */
    }
    if (in[1] != (uint8_t)NP_WENV_BANDS || (int8_t)in[2] != (int8_t)NP_WENV_LOW_EDGE_F ||
        in[3] != (uint8_t)NP_WENV_WIDTH_F) {
        return false;                         /* another band layout: a converter's job */
    }
    for (uint32_t i = 0U; i < NP_WENV_COUNTERS; i++) {
        counts[i] = get32(&in[NP_WENV_HDR_BYTES + 4U * i]);
    }
    *version = in[0];
    return true;
}

/* ── Lifecycle ───────────────────────────────────────────────────────────── */

void np_wenv_init(const np_wenv_sensor_t *sensor)
{
    s_sensor = (sensor != NULL && sensor->read_dc != NULL) ? sensor : &NP_WENV_SENSOR_NONE;
    memset(s_stored, 0, sizeof s_stored);
    memset(s_pending, 0, sizeof s_pending);
    s_loaded           = false;
    s_version          = (uint8_t)NP_WENV_RECORD_VERSION;
    s_clock_started    = false;
    s_last_ms          = 0U;
    s_carry_ms         = 0U;
    s_since_commit_s   = 0U;
    s_commit_requested = false;
#ifdef NPTEST_HOST
    s_released         = (NP_WENV_DEMONSTRATION_PASSED != 0);   /* a reboot restores the gate as built */
#endif
}

void np_wenv_request_commit(void)
{
    s_commit_requested = true;
}

/* Read the record if it has not been read.  true when s_stored holds it. */
static bool ensure_loaded(void)
{
    if (s_loaded) {
        return true;
    }
    uint8_t buf[NP_WENV_RECORD_BYTES];
    np_hub_status_t st = np_cfg_store_replicated_read(NP_CFG_FILE_WORK_ENV, buf, sizeof buf);
    if (st == NP_HUB_ERR_NOT_PRESENT) {
        memset(s_stored, 0, sizeof s_stored);   /* never written: every total starts at zero */
        s_version = (uint8_t)NP_WENV_RECORD_VERSION;
        s_loaded  = true;
        return true;
    }
    if (st != NP_HUB_OK) {
        return false;                           /* exists but unreadable: never overwrite */
    }
    uint8_t ver = 0U;
    if (!np_wenv_decode(buf, s_stored, &ver)) {
        memset(s_stored, 0, sizeof s_stored);
        return false;                           /* not a layout this firmware may add to */
    }
    s_version = ver;
    s_loaded  = true;
    return true;
}

np_wenv_commit_t np_wenv_commit(void)
{
    if (!WENV_RELEASED()) {
        return NP_WENV_HELD_UNRELEASED;         /* OI-NVRAM-24 (f): Config holds no UHDR (D-3) */
    }
    if (!ensure_loaded()) {
        return NP_WENV_HELD_UNREADABLE;
    }
    uint32_t next[NP_WENV_COUNTERS];
    for (uint32_t i = 0U; i < NP_WENV_COUNTERS; i++) {
        next[i] = sat_add(s_stored[i], s_pending[i]);
    }
    uint8_t buf[NP_WENV_RECORD_BYTES];
    np_wenv_encode(next, s_version, buf);
    if (np_cfg_store_replicated_write(NP_CFG_FILE_WORK_ENV, buf, sizeof buf) != NP_HUB_OK) {
        return NP_WENV_WRITE_FAILED;
    }
    memcpy(s_stored, next, sizeof s_stored);
    memset(s_pending, 0, sizeof s_pending);
    return NP_WENV_COMMITTED;
}

void np_wenv_poll(uint32_t now_ms)
{
    if (!s_clock_started) {
        s_clock_started = true;
        s_last_ms       = now_ms;
    } else {
        uint32_t elapsed = now_ms - s_last_ms;  /* modular: survives the wrap */
        s_last_ms  = now_ms;
        s_carry_ms = sat_add(s_carry_ms, elapsed);
        uint32_t secs = s_carry_ms / 1000U;
        if (secs > 0U) {
            s_carry_ms -= secs * 1000U;
            int16_t t_dc = 0;
            uint32_t idx = (s_sensor->read_dc(s_sensor->ctx, &t_dc) == NP_HUB_OK)
                               ? (uint32_t)np_wenv_band_index(t_dc)
                               : NP_WENV_NO_READING;
            s_pending[idx]   = sat_add(s_pending[idx], secs);
            s_since_commit_s = sat_add(s_since_commit_s, secs);
        }
    }
    if (s_commit_requested || s_since_commit_s >= NP_WENV_COMMIT_EVERY_S) {
        s_commit_requested = false;
        s_since_commit_s   = 0U;
        (void)np_wenv_commit();
    }
}

bool np_wenv_snapshot(uint32_t out[NP_WENV_COUNTERS])
{
    memset(out, 0, sizeof(uint32_t) * NP_WENV_COUNTERS);
    if (!WENV_RELEASED() || !s_loaded) {
        return false;                           /* reads nothing: only the poll touches the store */
    }
    for (uint32_t i = 0U; i < NP_WENV_COUNTERS; i++) {
        out[i] = sat_add(s_stored[i], s_pending[i]);
    }
    return true;
}
