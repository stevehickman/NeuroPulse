/*
 * Host tests — the working-environment record (REQ-FWHUB-100; NP-FW-NVRAM-001 §8.5.1, OI-NVRAM-24).
 *
 * The Config store is a one-record stub and the sensor is simulated: no part is selected (OI-NVRAM-24 (a)), so there is no
 * driver to test.  Tested: the band index against §8.5.1's edge checks and every 5 °F edge; one count per powered second,
 * into the band of that second's reading or the no-reading count, the counters summing to the seconds counted; saturation;
 * the release gate (nothing read from or written to Config, nothing reported, while the demonstration has not passed); and,
 * with the gate opened by the host-only hook, the record's layout, its hourly and session-end writes, an absent record, an
 * unreadable one, another band layout and a later version.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "np_work_env.h"
#include "np_cfg_store.h"

static int g_failures = 0;
static void check(int cond, const char *name)
{
    if (cond) { printf("PASS: %s\n", name); }
    else      { printf("FAIL: %s\n", name); g_failures++; }
}

/* ── The store stub ──────────────────────────────────────────────────────── */

static uint8_t         g_rec[NP_WENV_RECORD_BYTES];
static bool            g_present;
static np_hub_status_t g_read_rc;
static np_hub_status_t g_write_rc;
static int             g_reads;
static int             g_writes;

np_hub_status_t np_cfg_store_replicated_read(np_cfg_file_t file, uint8_t *payload, size_t len)
{
    g_reads++;
    if (file != NP_CFG_FILE_WORK_ENV || len != sizeof g_rec) { return NP_HUB_ERR_INVALID_ARG; }
    if (g_read_rc != NP_HUB_OK) { return g_read_rc; }
    if (!g_present) { return NP_HUB_ERR_NOT_PRESENT; }
    memcpy(payload, g_rec, len);
    return NP_HUB_OK;
}

np_hub_status_t np_cfg_store_replicated_write(np_cfg_file_t file, const uint8_t *payload, size_t len)
{
    g_writes++;
    if (file != NP_CFG_FILE_WORK_ENV || len != sizeof g_rec) { return NP_HUB_ERR_INVALID_ARG; }
    if (g_write_rc != NP_HUB_OK) { return g_write_rc; }
    memcpy(g_rec, payload, len);
    g_present = true;
    return NP_HUB_OK;
}

static void reset_store(void)
{
    memset(g_rec, 0, sizeof g_rec);
    g_present = false; g_read_rc = NP_HUB_OK; g_write_rc = NP_HUB_OK; g_reads = 0; g_writes = 0;
}

/* ── The simulated sensor ────────────────────────────────────────────────── */

static int16_t g_t_dc;
static bool    g_valid;
static int     g_sensor_reads;

static np_hub_status_t sim_read(void *ctx, int16_t *out_dc)
{
    (void)ctx;
    g_sensor_reads++;
    if (!g_valid) { return NP_HUB_ERR_TIMEOUT; }
    *out_dc = g_t_dc;
    return NP_HUB_OK;
}

static const np_wenv_sensor_t SIM_SENSOR = { sim_read, NULL };

static uint32_t rec32(size_t i)
{
    const uint8_t *p = &g_rec[NP_WENV_HDR_BYTES + 4U * i];
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t sum(const uint32_t c[NP_WENV_COUNTERS])
{
    uint32_t s = 0U;
    for (uint32_t i = 0U; i < NP_WENV_COUNTERS; i++) { s += c[i]; }
    return s;
}

/* Boot with the simulated sensor at `t_dc`, and start the clock at 0. */
static void boot(int16_t t_dc, bool released)
{
    np_wenv_init(&SIM_SENSOR);
    np_wenv_test_set_released(released);
    g_t_dc = t_dc; g_valid = true; g_sensor_reads = 0;
    np_wenv_poll(0U);
}

/* Poll every 200 ms (the heartbeat) from `from_ms` for `n` beats; returns the last time polled. */
static uint32_t beat(uint32_t from_ms, uint32_t n)
{
    uint32_t t = from_ms;
    for (uint32_t i = 0U; i < n; i++) { t += 200U; np_wenv_poll(t); }
    return t;
}

/* ── (a) The band index ──────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-100#a */
static void test_the_band_index_meets_the_edge_checks_and_puts_every_5f_edge_in_place(void)
{
    check(np_wenv_band_index(600) == 30U, "band: +60.0 °C (140 °F) is the top end band");
    check(np_wenv_band_index(599) == 29U, "band: +59.9 °C is the last band in range, 135 to 140 °F");
    check(np_wenv_band_index(350) == 21U, "band: +35.0 °C (95 °F) starts the band k = 20, index 21");
    check(np_wenv_band_index(349) == 20U, "band: +34.9 °C is in the band below 95 °F");
    check(np_wenv_band_index(-205) == 1U, "band: −20.5 °C is k = 0, the first band in range");
    check(np_wenv_band_index(-206) == 0U, "band: −20.6 °C is below −5 °F, the bottom end band");
    check(np_wenv_band_index(INT16_MIN) == 0U && np_wenv_band_index(INT16_MAX) == 30U,
          "band: the int16 extremes saturate into the end bands");
    check(np_wenv_band_index(0) == 8U, "band: 0 °C (32 °F) is in the band 30 to 35 °F, index 8");

    /* Every edge E = 5k − 5 °F, k = 0 … 29: the first tenth of a degree at or above E is index k + 1 (30 for E = 140 °F),
     * and the tenth below it is index k.  The edge in dC is (E − 32) · 50 / 9, rounded up. */
    int bad = 0;
    for (int k = 0; k <= 29; k++) {
        int e_f = 5 * k - 5;
        int num = (e_f - 32) * 50;
        int at  = (num >= 0) ? (num + 8) / 9 : -((-num) / 9);   /* ceil(num / 9) */
        uint8_t want = (k <= 28) ? (uint8_t)(k + 1) : 30U;
        if (np_wenv_band_index((int16_t)at) != want || np_wenv_band_index((int16_t)(at - 1)) != (uint8_t)k) { bad++; }
    }
    check(bad == 0, "band: every multiple of 5 °F from −5 to 140 °F is an edge, to the tenth of a degree");

    int nonmono = 0;
    for (int32_t t = INT16_MIN; t < INT16_MAX; t++) {
        if (np_wenv_band_index((int16_t)(t + 1)) < np_wenv_band_index((int16_t)t)) { nonmono++; }
    }
    check(nonmono == 0, "band: the index never falls as the temperature rises, over every int16 reading");
}

/* ── (b) One count per powered second ────────────────────────────────────── */

/* @verifies REQ-FWHUB-100#b */
static void test_each_powered_second_counts_once_in_its_band_or_as_no_reading(void)
{
    reset_store();
    boot(220, false);                                  /* 22.0 °C = 71.6 °F, index 16 (70 to 75 °F) */
    uint32_t p[NP_WENV_COUNTERS];
    np_wenv_test_pending(p);
    check(sum(p) == 0U && g_sensor_reads == 0, "count: the first poll only starts the clock");

    uint32_t t = beat(0U, 4U);                         /* 800 ms: no whole second yet */
    np_wenv_test_pending(p);
    check(sum(p) == 0U && g_sensor_reads == 0, "count: nothing is counted before a whole second");
    t = beat(t, 1U);                                   /* 1000 ms */
    np_wenv_test_pending(p);
    check(p[16] == 1U && sum(p) == 1U && g_sensor_reads == 1, "count: the first second is counted into the band of its reading");

    t = beat(t, 50U);                                  /* 10 more seconds at 200 ms */
    np_wenv_test_pending(p);
    check(p[16] == 11U && sum(p) == 11U, "count: one count per second, one sensor read per second counted");

    g_valid = false;
    t = beat(t, 15U);                                  /* 3 s with no valid reading */
    np_wenv_test_pending(p);
    check(p[NP_WENV_NO_READING] == 3U && p[16] == 11U, "count: a second with no valid reading counts as no reading, in no band");

    g_valid = true; g_t_dc = 610;                      /* hot: the top end band */
    t = beat(t, 10U);
    g_t_dc = -300;                                     /* cold: the bottom end band */
    t = beat(t, 10U);
    np_wenv_test_pending(p);
    check(p[30] == 2U && p[0] == 2U, "count: readings outside the survival envelope land in the end bands");
    check(sum(p) == t / 1000U, "count: the 32 counters add up to every second counted");

    /* A late poll: 3.5 s since the last one counts three seconds now and carries the half second. */
    g_t_dc = 220;
    np_wenv_poll(t + 3500U);
    np_wenv_test_pending(p);
    check(p[16] == 14U, "count: seconds a late poll skipped are counted into the band of the reading it takes");
    np_wenv_poll(t + 4000U);
    np_wenv_test_pending(p);
    check(p[16] == 15U && sum(p) == (t + 4000U) / 1000U, "count: and the part second it carried is not lost");

    /* The millisecond clock wraps: the elapsed time is modular. */
    np_wenv_init(&SIM_SENSOR);
    np_wenv_poll(UINT32_MAX - 499U);
    np_wenv_poll(500U);                                /* 1000 ms across the wrap */
    np_wenv_test_pending(p);
    check(p[16] == 1U && sum(p) == 1U, "count: a second across the clock's wrap counts once");

    /* With no sensor bound, every second is a second with no valid reading. */
    np_wenv_init(NULL);
    np_wenv_poll(0U);
    np_wenv_poll(2000U);
    np_wenv_test_pending(p);
    check(p[NP_WENV_NO_READING] == 2U && sum(p) == 2U, "count: with no sensor fitted every second counts as no reading");
    np_wenv_init(&NP_WENV_SENSOR_NONE);
    np_wenv_poll(0U);
    np_wenv_poll(1000U);
    np_wenv_test_pending(p);
    check(p[NP_WENV_NO_READING] == 1U, "count: NP_WENV_SENSOR_NONE never has a reading");
}

/* ── (c) Saturation ──────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-100#c */
static void test_a_counter_saturates_and_never_wraps(void)
{
    reset_store();
    uint32_t c[NP_WENV_COUNTERS] = { 0 };
    c[16] = UINT32_MAX - 1U;
    np_wenv_encode(c, 1U, g_rec);
    g_present = true;
    boot(220, true);
    (void)beat(0U, 25U);                               /* 5 s */
    check(np_wenv_commit() == NP_WENV_COMMITTED && rec32(16) == UINT32_MAX,
          "saturate: a stored total plus the seconds counted stops at 2^32 − 1");
    (void)beat(5000U, 5U);
    check(np_wenv_commit() == NP_WENV_COMMITTED && rec32(16) == UINT32_MAX, "saturate: and stays there");
}

/* ── (d) The record and when it is written ───────────────────────────────── */

/* @verifies REQ-FWHUB-100#d */
static void test_the_record_is_132_bytes_written_whole_hourly_and_after_a_session_end(void)
{
    reset_store();
    boot(220, true);
    uint32_t t = beat(0U, 5U * 600U);                  /* 600 s */
    check(g_writes == 0, "record: nothing is written before an hour of powered time");
    np_wenv_request_commit();
    check(g_writes == 0, "record: a session end's request writes nothing itself");
    t = beat(t, 1U);
    check(g_writes == 1 && g_present, "record: the first poll after a session end writes the record");
    check(g_rec[0] == 1U && g_rec[1] == 31U && (int8_t)g_rec[2] == -5 && g_rec[3] == 5U,
          "record: the header is version 1, 31 bands, lowest edge −5 °F, width 5 °F");
    check(rec32(16) == 600U && rec32(NP_WENV_NO_READING) == 0U, "record: band totals in seconds, little-endian, the no-reading count at byte 128");

    t = beat(t, 5U * 3599U);                           /* 3599 s more: one short of the hour since the last write */
    check(g_writes == 1, "record: the hour counts from the last write");
    t = beat(t, 5U);
    check(g_writes == 2 && rec32(16) == 600U + 3600U, "record: and the record is rewritten whole after an hour of powered seconds");

    np_wenv_init(&SIM_SENSOR);                              /* a reboot: the record is loaded and added to */
    np_wenv_test_set_released(true);
    np_wenv_poll(0U);
    (void)beat(0U, 10U);
    np_wenv_request_commit();
    np_wenv_poll(2200U);
    check(g_writes == 3 && rec32(16) == 600U + 3600U + 2U, "record: after a restart the stored totals are added to, never restarted");
}

/* ── (e) Reading the record ──────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-100#e */
static void test_an_absent_record_starts_at_zero_and_an_unreadable_one_is_never_overwritten(void)
{
    reset_store();
    boot(220, true);
    (void)beat(0U, 10U);
    check(np_wenv_commit() == NP_WENV_COMMITTED && rec32(16) == 2U, "read: an absent record starts every total at zero");

    /* Exists but cannot be read (I/O, then integrity): never written over; the seconds are held and added later. */
    uint32_t c[NP_WENV_COUNTERS] = { 0 };
    c[16] = 1000U;
    reset_store();
    np_wenv_encode(c, 1U, g_rec);
    g_present = true;
    g_read_rc = NP_HUB_ERR_STORE_IO;
    boot(220, true);
    (void)beat(0U, 15U);
    check(np_wenv_commit() == NP_WENV_HELD_UNREADABLE && g_writes == 0, "read: a record that cannot be read is not overwritten");
    uint32_t s[NP_WENV_COUNTERS];
    check(!np_wenv_snapshot(s) && sum(s) == 0U, "read: and no total is reported while the stored one is unknown");
    g_read_rc = NP_HUB_ERR_STORE_INTEGRITY;
    check(np_wenv_commit() == NP_WENV_HELD_UNREADABLE && g_writes == 0, "read: nor one whose copies were all refused");
    g_read_rc = NP_HUB_OK;
    check(np_wenv_commit() == NP_WENV_COMMITTED && rec32(16) == 1003U, "read: once it can be read, the held seconds are added to it");
    check(np_wenv_snapshot(s) && s[16] == 1003U, "read: and the snapshot reports the totals");

    /* A write that fails keeps the seconds for the next commit. */
    g_write_rc = NP_HUB_ERR_STORE_IO;
    (void)beat(3000U, 5U);
    check(np_wenv_commit() == NP_WENV_WRITE_FAILED && rec32(16) == 1003U, "read: a failed write changes nothing stored");
    g_write_rc = NP_HUB_OK;
    check(np_wenv_commit() == NP_WENV_COMMITTED && rec32(16) == 1004U, "read: and its seconds reach the next write");

    /* Version 0 and another band layout are refused whole and never written over. */
    reset_store();
    np_wenv_encode(c, 1U, g_rec);
    g_rec[0] = 0U;
    g_present = true;
    boot(220, true);
    (void)beat(0U, 5U);
    check(np_wenv_commit() == NP_WENV_HELD_UNREADABLE && g_writes == 0, "read: version 0 is never written, so it is refused");
    const uint8_t layouts[3][3] = { { 15U, (uint8_t)(int8_t)-5, 10U }, { 31U, 0U, 5U }, { 31U, (uint8_t)(int8_t)-5, 4U } };
    int over = 0;
    for (int i = 0; i < 3; i++) {
        reset_store();
        np_wenv_encode(c, 1U, g_rec);
        memcpy(&g_rec[1], layouts[i], 3U);
        g_present = true;
        boot(220, true);
        (void)beat(0U, 5U);
        if (np_wenv_commit() != NP_WENV_HELD_UNREADABLE || g_writes != 0) { over++; }
    }
    check(over == 0, "read: a record of another band count, lowest edge or width is refused and not written over");

    /* A later version with this layout is read, added to, and keeps its version. */
    reset_store();
    np_wenv_encode(c, 7U, g_rec);
    g_present = true;
    boot(220, true);
    (void)beat(0U, 5U);
    check(np_wenv_commit() == NP_WENV_COMMITTED && g_rec[0] == 7U && rec32(16) == 1001U,
          "read: a later version with this band layout is added to and keeps its version");

    uint8_t v = 0U;
    uint32_t d[NP_WENV_COUNTERS];
    np_wenv_encode(c, 0U, g_rec);
    check(g_rec[0] == 1U && np_wenv_decode(g_rec, d, &v) && v == 1U && d[16] == 1000U, "read: the codec writes version 0 as 1 and round-trips");
}

/* ── (f) The release gate ────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-100#f */
static void test_before_the_demonstration_nothing_reaches_config_and_nothing_is_reported(void)
{
    check(NP_WENV_DEMONSTRATION_PASSED == 0, "gate: the build's gate is shut (OI-NVRAM-24 (c), (f) are open)");

    reset_store();
    np_wenv_init(&SIM_SENSOR);                              /* the gate as built: init restores it, no hook */
    g_t_dc = 220; g_valid = true;
    np_wenv_poll(0U);
    uint32_t t = beat(0U, 5U * 3600U);                 /* an hour: the hourly commit comes due */
    np_wenv_request_commit();
    (void)beat(t, 1U);
    check(g_reads == 0 && g_writes == 0, "gate: an hour of counting and a session end read nothing from Config and write nothing to it");
    check(np_wenv_commit() == NP_WENV_HELD_UNRELEASED && g_reads == 0 && g_writes == 0, "gate: a commit is held");
    uint32_t s[NP_WENV_COUNTERS];
    check(!np_wenv_snapshot(s) && sum(s) == 0U, "gate: no total is reported");
    uint32_t p[NP_WENV_COUNTERS];
    np_wenv_test_pending(p);
    check(p[16] == 3600U, "gate: the seconds are kept in RAM only");
    np_wenv_init(&SIM_SENSOR);
    np_wenv_test_pending(p);
    check(sum(p) == 0U && g_writes == 0, "gate: and a restart loses them, having written nothing");

    /* A record already in Config (written after a demonstration) is neither read nor added to by a build whose gate is shut. */
    reset_store();
    uint32_t c[NP_WENV_COUNTERS] = { 0 };
    c[16] = 50U;
    np_wenv_encode(c, 1U, g_rec);
    g_present = true;
    boot(220, false);
    (void)beat(0U, 10U);
    check(np_wenv_commit() == NP_WENV_HELD_UNRELEASED && g_reads == 0 && g_writes == 0 && rec32(16) == 50U,
          "gate: a shut gate leaves a stored record untouched");
}

int main(void)
{
    test_the_band_index_meets_the_edge_checks_and_puts_every_5f_edge_in_place();
    test_each_powered_second_counts_once_in_its_band_or_as_no_reading();
    test_a_counter_saturates_and_never_wraps();
    test_the_record_is_132_bytes_written_whole_hourly_and_after_a_session_end();
    test_an_absent_record_starts_at_zero_and_an_unreadable_one_is_never_overwritten();
    test_before_the_demonstration_nothing_reaches_config_and_nothing_is_reported();
    printf("\n%s: %d failure(s)\n", g_failures == 0 ? "ALL PASS" : "FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}
