/*
 * NeurOne Hub Control — Session Log eMMC Backing Host Tests (OI-LOG-01..04)
 * Document: NP-FW-HUB-001 Rev 1 §6, NP-FW-EMMC-001 Rev 1 §12
 *
 * Host-native tests for the block-coalescing append writer that backs the four
 * np_log_hal_* entry points:
 *   - append/flush round-trip; exact byte fidelity per partition
 *   - block coalescing (auto-commit at NP_LOG_STAGE_BYTES; sub-block tail only
 *     written on flush)
 *   - large-append passthrough (EEG sample blocks bypass staging)
 *   - UHDR/SHDR isolation (independent streams + sync counts)
 *   - write-failure fault latch (torn write stops further records)
 *   - capacity guard → NP_HUB_ERR_LOG_FULL
 *   - OI-LFS-11: UHDR one file per session (EMMC-UHDR-12/-13), created
 *     exclusively; the tail belongs to the file it was written in; the
 *     per-file cap (littlefs file_max) fails one session, not the next;
 *     SHDR stays one file
 *   - §6.5 at the logger: an EEG sample block lands after every UHDR record
 *     logged before it (buffered or still in the adaptation ring), and a full
 *     4 KiB buffer is appended before the sync that must cover it
 *   - OI-FWHUB-14: an EEG block logged from an ISR is refused before it
 *     touches any logger state
 *   - OI-FWHUB-19: every logger entry point holds the logger lock, every
 *     medium operation happens under it, and np_log_shdr_fault() never takes
 *     it: a heartbeat fault landing mid-sync is queued, drained by the next
 *     holder with the count it was logged under, ahead of SESSION_END, and a
 *     full queue keeps the oldest and counts the rest
 *   - OI-PRIV-21 (NP-PRIV-ANALYSIS-004): the SHDR session-end record is the
 *     count and firmware version only, and session telemetry writes no SHDR
 *     record (REQ-FWHUB-89)
 *   - OI-HRV-03: the HRV session record reaches this session's UHDR file, in
 *     its documented layout, ahead of SESSION_END, and nowhere in SHDR; outside
 *     a session it is lost, never written into the next session's file
 *
 * No FreeRTOS, no hardware; the LittleFS-file HAL is host-modeled in
 * np_log_backend.c (NPTEST_HOST).  IEC 62304 Class B — SW-02 hub control.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/np_log_backend.h"
#include "../include/np_session_log.h"
#include "../include/np_cvns_fault_summary.h"   /* REQ-FWHUB-122 (a): the summary the kept ID reaches */
#include "../include/np_session_fitting.h"
#include "../include/np_log_hrv.h"

/* REQ-FWHUB-93: np_log_shdr_fault() hands each fault to the per-module running totals; that module has its own
 * suite (np_module_usage_tests), so here the hand-off is only counted. */
#include "np_module_usage.h"
static unsigned g_mu_faults;
void np_mu_note_fault(uint8_t slot, uint8_t mod_type, uint8_t code) { (void)slot; (void)mod_type; (void)code; g_mu_faults++; }

static int g_failures = 0;

static void check(int cond, const char *name)
{
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        g_failures++;
    }
}

/* ── The TRNG double (REQ-FWHUB-121) ─────────────────────────────────────────────
 * Each draw is a fresh ID: a fixed pattern with the draw number in the last four bytes, so no two draws match and
 * none is all one byte.  A test can make the next draws fail, come out all one byte, or repeat the first draw. */
static unsigned g_trng_draws;
static unsigned g_trng_fail;
static unsigned g_trng_stuck;
static unsigned g_trng_repeat;
static uint8_t  g_trng_first[NP_LOG_UHDR_SESSION_ID_LEN];

np_hub_status_t np_warranty_hal_trng_generate(uint8_t *buf, size_t len)
{
    g_trng_draws++;
    if (g_trng_fail > 0U)  { g_trng_fail--; return NP_HUB_ERR_GENERIC; }
    if (g_trng_stuck > 0U) { g_trng_stuck--; memset(buf, 0x00, len); return NP_HUB_OK; }
    if (g_trng_repeat > 0U && len == sizeof g_trng_first) { g_trng_repeat--; memcpy(buf, g_trng_first, len); return NP_HUB_OK; }
    for (size_t i = 0U; i < len; i++) { buf[i] = (uint8_t)(0x5AU ^ (uint8_t)(i * 7U)); }
    if (len >= 4U) {
        buf[len - 4U] = (uint8_t)(g_trng_draws >> 24); buf[len - 3U] = (uint8_t)(g_trng_draws >> 16);
        buf[len - 2U] = (uint8_t)(g_trng_draws >> 8);  buf[len - 1U] = (uint8_t)g_trng_draws;
    }
    if (g_trng_draws == 1U && len == sizeof g_trng_first) { memcpy(g_trng_first, buf, len); }
    return NP_HUB_OK;
}

static void trng_reset(void)
{
    g_trng_draws = 0U; g_trng_fail = 0U; g_trng_stuck = 0U; g_trng_repeat = 0U;
    memset(g_trng_first, 0, sizeof g_trng_first);
}

/* A session ID for the backend tests: `n` in byte 0 and a fixed pattern after it, so two n never give one ID.  A
 * rotating buffer, so up to eight are live at once. */
static const uint8_t *tid(uint8_t n)
{
    static uint8_t ids[8][NP_LOG_UHDR_SESSION_ID_LEN];
    static unsigned next;
    uint8_t *id = ids[next++ % 8U];
    for (unsigned i = 0U; i < NP_LOG_UHDR_SESSION_ID_LEN; i++) { id[i] = (uint8_t)(0xA0U + i); }
    id[0] = n;
    return id;
}

static bool last_uhdr_file_is(const uint8_t *id)
{
    const uint8_t *last = np_log_test_last_segment(NP_LOG_PART_UHDR);
    return last != NULL && memcmp(last, id, NP_LOG_UHDR_SESSION_ID_LEN) == 0;
}

/* Reset host capture + backend state to a clean baseline with a UHDR
 * session open (UHDR has no file outside a session — OI-LFS-11). */
static void fresh(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    (void)np_log_backend_session_begin(tid(1U));
}

static bool cap_equals(np_log_part_t part, const uint8_t *expect, size_t len)
{
    return np_log_test_captured_len(part) == len &&
           memcmp(np_log_test_captured(part), expect, len) == 0;
}

/* ── Tests ────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-FWHUB-58 */
static void test_init_ok(void)
{
    /* Runs first in main(), so this is the state at reset (OI-NVRAM-19). */
    check(!np_log_backend_admits_sessions(),
          "init: no session is admitted before bring-up has decided");
    np_log_test_reset();
    check(np_log_backend_init() == NP_HUB_OK, "init: opens the SHDR log");
    check(np_log_backend_admits_sessions(), "init: a permitted boot admits sessions");
    check(np_log_test_open_count(NP_LOG_PART_SHDR) == 1U &&
          np_log_test_open_count(NP_LOG_PART_UHDR) == 0U,
          "init: SHDR opened, UHDR NOT opened at boot (not mounted until unlock)");
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == 0U,
          "init: UHDR starts empty");
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) == 0U,
          "init: SHDR starts empty");
}

/* OI-NVRAM-17: when the factory-reset boot check does not permit UHDR or SHDR
 * to be mounted, bring-up calls np_log_backend_refuse() instead of init.
 * Nothing is opened, nothing is written, and a session cannot open a UHDR
 * file — until np_log_backend_init() is called again. */
/* @verifies REQ-FWHUB-58 */
static void test_refuse_opens_nothing(void)
{
    const uint8_t rec[] = { 0x10, 0x20, 0x30 };

    (void)np_log_backend_init();       /* a refusal must override a prior init */
    np_log_test_reset();
    np_log_backend_refuse();
    check(!np_log_backend_admits_sessions(),
          "refuse: no stimulation session is admitted (OI-NVRAM-19, option b)");
    check(np_log_test_open_count(NP_LOG_PART_SHDR) == 0U &&
          np_log_test_open_count(NP_LOG_PART_UHDR) == 0U,
          "refuse: neither partition's log file is opened");
    check(np_log_backend_session_begin(tid(1U)) == NP_HUB_ERR_STORE_IO &&
          np_log_test_open_count(NP_LOG_PART_UHDR) == 0U,
          "refuse: session_begin opens no UHDR file");
    check(np_log_hal_uhdr_append(rec, sizeof rec) != NP_HUB_OK &&
          np_log_hal_shdr_append(rec, sizeof rec) != NP_HUB_OK,
          "refuse: UHDR and SHDR appends fail closed");
    check(np_log_hal_uhdr_flush() != NP_HUB_OK &&
          np_log_hal_shdr_flush() != NP_HUB_OK,
          "refuse: UHDR and SHDR flushes fail closed");
    check(np_log_backend_session_end() == NP_HUB_OK,
          "refuse: session_end with nothing open is harmless");
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == 0U &&
          np_log_test_captured_len(NP_LOG_PART_SHDR) == 0U &&
          np_log_test_sync_count(NP_LOG_PART_UHDR) == 0U &&
          np_log_test_sync_count(NP_LOG_PART_SHDR) == 0U,
          "refuse: nothing reaches either partition");

    /* The logger on top: a session start writes nothing to either. */
    np_session_uhdr_record_t urec;
    np_session_shdr_record_t srec;
    memset(&urec, 0, sizeof urec);
    memset(&srec, 0, sizeof srec);
    np_log_init(0U);
    np_log_session_start(&urec);
    np_log_flush();
    np_log_session_end(&urec, &srec);
    check(np_log_test_open_count(NP_LOG_PART_UHDR) == 0U &&
          np_log_test_captured_len(NP_LOG_PART_UHDR) == 0U &&
          np_log_test_captured_len(NP_LOG_PART_SHDR) == 0U,
          "refuse: a whole session through the logger writes nothing");

    /* init is the only way back, and it clears the refusal. */
    np_log_test_reset();
    check(np_log_backend_init() == NP_HUB_OK &&
          np_log_backend_session_begin(tid(2U)) == NP_HUB_OK,
          "refuse: a later init clears the refusal");
    check(np_log_backend_admits_sessions(), "refuse: and admits sessions again");
    (void)np_log_backend_session_end();
}

/* @verifies REQ-FWHUB-58 */
static void test_append_flush_roundtrip(void)
{
    fresh();
    const uint8_t rec[] = { 0x10, 0xDE, 0xAD, 0xBE, 0xEF };
    check(np_log_hal_uhdr_append(rec, sizeof rec) == NP_HUB_OK,
          "roundtrip: append ok");
    /* Sub-block record is buffered, not yet written. */
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == 0U,
          "roundtrip: sub-block buffered before flush");
    check(np_log_hal_uhdr_flush() == NP_HUB_OK, "roundtrip: flush ok");
    check(cap_equals(NP_LOG_PART_UHDR, rec, sizeof rec),
          "roundtrip: captured bytes match input");
    check(np_log_test_sync_count(NP_LOG_PART_UHDR) == 1U,
          "roundtrip: one sync issued");
}

/* @verifies REQ-FWHUB-58 */
static void test_coalesce_small_appends(void)
{
    fresh();
    uint8_t expect[600];
    for (size_t i = 0; i < sizeof expect; i++) {
        expect[i] = (uint8_t)(i & 0xFFU);
        uint8_t b = expect[i];
        (void)np_log_hal_uhdr_append(&b, 1U);
    }
    /* One full block (512) auto-committed; 88-byte tail still staged. */
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == NP_LOG_STAGE_BYTES,
          "coalesce: one block auto-committed at 512 bytes");
    check(np_log_hal_uhdr_flush() == NP_HUB_OK, "coalesce: flush tail");
    check(cap_equals(NP_LOG_PART_UHDR, expect, sizeof expect),
          "coalesce: full 600-byte stream intact after flush");
}

/* @verifies REQ-FWHUB-58 */
static void test_large_append_passthrough(void)
{
    fresh();
    uint8_t big[1100];
    for (size_t i = 0; i < sizeof big; i++) { big[i] = (uint8_t)((i * 7U) & 0xFFU); }
    check(np_log_hal_uhdr_append(big, sizeof big) == NP_HUB_OK,
          "passthrough: large append ok");
    /* Two whole blocks (1024) written straight through; 76-byte tail staged. */
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == 2U * NP_LOG_STAGE_BYTES,
          "passthrough: whole blocks bypass staging");
    check(np_log_hal_uhdr_flush() == NP_HUB_OK, "passthrough: flush tail");
    check(cap_equals(NP_LOG_PART_UHDR, big, sizeof big),
          "passthrough: 1100-byte block intact");
}

/* @verifies REQ-FWHUB-58 */
static void test_eeg_header_then_block(void)
{
    /* Mirrors np_log_eeg_sample_block: a 7-byte header then a large sample
     * block, appended separately.  Must coalesce contiguously. */
    fresh();
    uint8_t stream[7 + 900];
    for (size_t i = 0; i < sizeof stream; i++) { stream[i] = (uint8_t)(0xA0U ^ i); }
    check(np_log_hal_uhdr_append(stream, 7U) == NP_HUB_OK, "eeg: header append");
    check(np_log_hal_uhdr_append(stream + 7, sizeof stream - 7) == NP_HUB_OK,
          "eeg: sample block append");
    check(np_log_hal_uhdr_flush() == NP_HUB_OK, "eeg: flush");
    check(cap_equals(NP_LOG_PART_UHDR, stream, sizeof stream),
          "eeg: header and block contiguous");
}

/* @verifies REQ-FWHUB-58 */
static void test_uhdr_shdr_isolation(void)
{
    fresh();
    const uint8_t u[] = { 0x10, 0x01, 0x02, 0x03 };
    const uint8_t s[] = { 0x80, 0xAA, 0xBB };
    (void)np_log_hal_uhdr_append(u, sizeof u);
    (void)np_log_hal_shdr_append(s, sizeof s);
    (void)np_log_hal_uhdr_flush();
    (void)np_log_hal_shdr_flush();
    check(cap_equals(NP_LOG_PART_UHDR, u, sizeof u), "isolation: UHDR stream correct");
    check(cap_equals(NP_LOG_PART_SHDR, s, sizeof s), "isolation: SHDR stream correct");
    check(np_log_test_sync_count(NP_LOG_PART_UHDR) == 1U &&
          np_log_test_sync_count(NP_LOG_PART_SHDR) == 1U,
          "isolation: independent sync counts");
}

/* @verifies REQ-FWHUB-58 */
static void test_flush_syncs_when_idle(void)
{
    fresh();
    const uint8_t rec[] = { 0x11, 0x42 };
    (void)np_log_hal_shdr_append(rec, sizeof rec);
    (void)np_log_hal_shdr_flush();   /* sync #1, commits tail */
    check(np_log_hal_shdr_flush() == NP_HUB_OK, "idle-flush: returns ok with nothing pending");
    check(np_log_test_sync_count(NP_LOG_PART_SHDR) == 2U,
          "idle-flush: still issues a sync barrier");
}

/* @verifies REQ-FWHUB-58 */
static void test_write_failure_latches_fault(void)
{
    fresh();
    np_log_test_fail_next_append(NP_LOG_PART_UHDR);
    uint8_t block[NP_LOG_STAGE_BYTES];
    memset(block, 0x5A, sizeof block);
    /* Full block forces a part_append, which the stub fails once. */
    check(np_log_hal_uhdr_append(block, sizeof block) == NP_HUB_ERR_GENERIC,
          "fault: torn write surfaces the HAL error");
    /* Fault is sticky — no further records accepted. */
    uint8_t one = 0x10;
    check(np_log_hal_uhdr_append(&one, 1U) == NP_HUB_ERR_LOG_FULL,
          "fault: subsequent append rejected");
    check(np_log_hal_uhdr_flush() == NP_HUB_ERR_LOG_FULL,
          "fault: flush rejected while faulted");
    /* SHDR is unaffected by a UHDR fault. */
    check(np_log_hal_shdr_append(&one, 1U) == NP_HUB_OK,
          "fault: SHDR unaffected by UHDR fault");
    check(np_log_backend_admits_sessions(),
          "fault: a log fault is not a boot refusal (OI-NVRAM-19 scope)");
}

/* @verifies REQ-FWHUB-58 */
static void test_capacity_full(void)
{
    fresh();
    np_log_test_set_capacity(NP_LOG_PART_SHDR, 1000U);
    uint8_t block[NP_LOG_STAGE_BYTES];
    memset(block, 0x22, sizeof block);
    check(np_log_hal_shdr_append(block, sizeof block) == NP_HUB_OK,
          "capacity: first block within capacity");
    /* 512 + 512 = 1024 > 1000 → refuse. */
    check(np_log_hal_shdr_append(block, sizeof block) == NP_HUB_ERR_LOG_FULL,
          "capacity: exceeding partition size returns LOG_FULL");
    uint8_t one = 0x80;
    check(np_log_hal_shdr_append(&one, 1U) == NP_HUB_ERR_LOG_FULL,
          "capacity: fault latched after full");
}

/* @verifies REQ-FWHUB-58 */
static void test_null_and_zero_args(void)
{
    fresh();
    check(np_log_hal_uhdr_append(NULL, 4U) == NP_HUB_ERR_INVALID_ARG,
          "args: NULL buf with len>0 rejected");
    check(np_log_hal_uhdr_append(NULL, 0U) == NP_HUB_OK,
          "args: zero-length append is a no-op");
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == 0U,
          "args: no bytes written by no-op");
}

/* ── OI-LFS-11: one UHDR file per session ────────────────────────────────── */

/* @verifies REQ-FWHUB-58 */
static void test_uhdr_needs_a_session(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    uint8_t one = 0x01;
    check(np_log_hal_uhdr_append(&one, 1U) == NP_HUB_ERR_NO_SESSION,
          "session: UHDR append outside a session → NO_SESSION");
    check(np_log_hal_shdr_append(&one, 1U) == NP_HUB_OK,
          "session: SHDR needs no session");
}

/* @verifies REQ-FWHUB-58 */
static void test_one_file_per_session(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    uint8_t a[100];
    uint8_t b[700];
    memset(a, 0xA1, sizeof a);
    memset(b, 0xB2, sizeof b);

    check(np_log_backend_session_begin(tid(41U)) == NP_HUB_OK, "files: session 41 begins");
    check(last_uhdr_file_is(tid(41U)),
          "files: file named by the session's ID (EMMC-UHDR-12, REQ-FWHUB-121)");
    (void)np_log_hal_uhdr_append(a, sizeof a);          /* staged, not written */
    check(np_log_backend_session_end() == NP_HUB_OK, "files: session 41 ends");
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 0U) == sizeof a,
          "files: session end flushed the staged tail into ITS file");
    check(np_log_test_close_count(NP_LOG_PART_UHDR) == 1U,
          "files: session end closes the file");

    check(np_log_backend_session_begin(tid(42U)) == NP_HUB_OK, "files: session 42 begins");
    (void)np_log_hal_uhdr_append(b, sizeof b);
    (void)np_log_backend_session_end();
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 0U) == sizeof a &&
          np_log_test_segment_len(NP_LOG_PART_UHDR, 1U) == sizeof b,
          "files: each session's bytes are in its own file");
    check(np_log_test_open_count(NP_LOG_PART_SHDR) == 1U,
          "files: SHDR stays one file across sessions");

    uint8_t one = 0x01;
    check(np_log_hal_uhdr_append(&one, 1U) == NP_HUB_ERR_NO_SESSION,
          "files: UHDR closed again after session end");
}

/* @verifies REQ-FWHUB-58 */
static void test_begin_without_end_keeps_the_tail(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    uint8_t a[30];
    memset(a, 0x3C, sizeof a);
    (void)np_log_backend_session_begin(tid(7U));
    (void)np_log_hal_uhdr_append(a, sizeof a);          /* staged in session 7 */
    check(np_log_backend_session_begin(tid(8U)) == NP_HUB_OK,
          "tail: a new session begins without the old one ending");
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 0U) == sizeof a &&
          np_log_test_segment_len(NP_LOG_PART_UHDR, 1U) == 0U,
          "tail: session 7's staged bytes went to session 7's file, not 8's");
}

/* @verifies REQ-FWHUB-29 */
static void test_reused_counter_fails_closed(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    uint8_t a[600];
    memset(a, 0x77, sizeof a);
    (void)np_log_backend_session_begin(tid(5U));
    (void)np_log_hal_uhdr_append(a, sizeof a);
    (void)np_log_backend_session_end();
    size_t before = np_log_test_segment_len(NP_LOG_PART_UHDR, 0U);

    /* e.g. the counter was not persisted across a reboot */
    check(np_log_backend_session_begin(tid(5U)) == NP_HUB_ERR_LOG_EXISTS,
          "reuse: an existing session file is refused (LOG_EXISTS), not reopened");
    check(np_log_hal_uhdr_append(a, sizeof a) == NP_HUB_ERR_LOG_FULL,
          "reuse: that session's UHDR appends fail closed");
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 0U) == before,
          "reuse: the earlier session's file is untouched");
    check(np_log_backend_session_begin(tid(6U)) == NP_HUB_OK &&
          np_log_hal_uhdr_append(a, 10U) == NP_HUB_OK,
          "reuse: the next session with a fresh counter logs normally");
}

/* @verifies REQ-FWHUB-58 */
static void test_per_file_cap(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    uint8_t block[NP_LOG_STAGE_BYTES];
    memset(block, 0x19, sizeof block);
    (void)np_log_backend_session_begin(tid(10U));
    /* Stand-in for littlefs's 2 GiB file_max, which a host buffer cannot hold. */
    np_log_test_set_segment_cap(NP_LOG_PART_UHDR, 1000U);
    check(np_log_hal_uhdr_append(block, sizeof block) == NP_HUB_OK,
          "cap: first block fits the file");
    check(np_log_hal_uhdr_append(block, sizeof block) == NP_HUB_ERR_LOG_FULL,
          "cap: a block past the per-file cap → LOG_FULL");
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 0U) == NP_LOG_STAGE_BYTES,
          "cap: the file's committed prefix is intact");
    check(np_log_backend_session_begin(tid(11U)) == NP_HUB_OK &&
          np_log_hal_uhdr_append(block, sizeof block) == NP_HUB_OK,
          "cap: the fault ends with the session — the next file is fresh");
    check(NP_LOG_SEGMENT_MAX_BYTES == 2147483647ULL,
          "cap: the real cap is littlefs's file_max (EMMC-FS-01)");
}

/* ── OI-LFS-11 at the logger: the session count names the file ──────────── */

static np_session_uhdr_record_t g_rec;

/* A fitting frame (np_session_fitting.h): format, hardware version, the 39-byte rules stamp, n, n module bytes. */
static size_t fitting_frame(uint8_t *out, uint8_t stamp0, uint8_t n_field, uint8_t n_modules)
{
    memset(out, 0, NP_FITTING_HDR_LEN + 8U);
    out[0] = (uint8_t)NP_FITTING_FORMAT;
    out[1] = 1U;                                           /* hardware version */
    out[NP_FITTING_IDX_STAMP] = stamp0;
    if (stamp0 != 0U) {
        out[NP_FITTING_IDX_STAMP + 1U] = 1U;               /* release 1.0 or the base of an owner set */
        for (size_t k = 3U; k < NP_HUB_PROTO_RULES_STAMP_LEN; k++) { out[NP_FITTING_IDX_STAMP + k] = (uint8_t)(0x40U + k); }
    }
    out[NP_FITTING_IDX_COUNT] = n_field;
    for (uint8_t i = 0U; i < n_modules; i++) { out[NP_FITTING_HDR_LEN + i] = (uint8_t)(i == 1U ? 0x00U : 0x01U); }
    return (size_t)NP_FITTING_HDR_LEN + n_modules;
}

/* @verifies SWR-HV-02 SWR-HV-03#c */
static void test_fitting_record_is_written_to_uhdr_and_durable(void)
{
    uint8_t frame[NP_FITTING_MAX_LEN];
    const size_t flen = fitting_frame(frame, 2U, 3U, 3U);   /* an owner set over a release, three sockets */
    np_log_test_reset();
    (void)np_log_backend_init();
    np_log_init(0U);
    memset(&g_rec, 0, sizeof g_rec);
    np_log_session_start(&g_rec);

    const size_t before = np_log_test_captured_len(NP_LOG_PART_UHDR);
    const uint32_t syncs_before = np_log_test_sync_count(NP_LOG_PART_UHDR);
    np_log_session_fitting(frame, flen);
    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_UHDR);
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == before + 1U + flen &&
          cap[before] == NP_LOG_TAG_UHDR_FITTING && memcmp(&cap[before + 1U], frame, flen) == 0,
          "fitting: the frame, with the rules stamp in it, is written to UHDR behind its tag");
    check(memcmp(&cap[before + 1U + NP_FITTING_IDX_STAMP], &frame[NP_FITTING_IDX_STAMP], NP_HUB_PROTO_RULES_STAMP_LEN) == 0,
          "fitting: the session record holds the rules stamp, byte for byte (SWR-HV-03)");
    check(np_log_test_sync_count(NP_LOG_PART_UHDR) > syncs_before,
          "fitting: the record is synced before the session dispatches anything");
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) == np_log_test_captured_len(NP_LOG_PART_SHDR) &&
          memchr(np_log_test_captured(NP_LOG_PART_SHDR), NP_LOG_TAG_UHDR_FITTING, np_log_test_captured_len(NP_LOG_PART_SHDR)) == NULL,
          "fitting: nothing of it reaches SHDR");

    /* A frame that is not a record is not written: a count that disagrees, no frame, a short one, another format, an
     * unknown origin, and a stamp that states nothing (origin 0) with a byte after it. */
    const size_t after = np_log_test_captured_len(NP_LOG_PART_UHDR);
    uint8_t bad[NP_FITTING_MAX_LEN];
    size_t blen = fitting_frame(bad, 2U, 4U, 3U);                   /* count 4, three module bytes */
    np_log_session_fitting(bad, blen);
    np_log_session_fitting(NULL, 5U);
    np_log_session_fitting(frame, 1U);
    blen = fitting_frame(bad, 2U, 3U, 3U); bad[0] = 1U;             /* format 1: the frame before the stamp */
    np_log_session_fitting(bad, blen);
    blen = fitting_frame(bad, 3U, 3U, 3U);                          /* origin 3 */
    np_log_session_fitting(bad, blen);
    blen = fitting_frame(bad, 0U, 3U, 3U); bad[NP_FITTING_IDX_STAMP + 20U] = 1U;   /* not stated, but not zero */
    np_log_session_fitting(bad, blen);
    blen = fitting_frame(bad, 2U, 0U, 0U);                          /* no sockets */
    np_log_session_fitting(bad, blen);
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == after,
          "fitting: a frame that is not this format, disagrees with its count or carries a malformed stamp is not written");
}

/* @verifies SWR-SS-05 */
static void test_pause_and_resume_are_marked_in_uhdr(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    np_log_init(0U);
    memset(&g_rec, 0, sizeof g_rec);
    np_log_session_start(&g_rec);
    const size_t before = np_log_test_captured_len(NP_LOG_PART_UHDR);

    np_log_session_pause(0x01020304U, true, 0U);
    np_log_session_pause(0x01020304U, false, 0x0203U);
    np_log_flush();
    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_UHDR);
    static const uint8_t WANT[] = {
        NP_LOG_TAG_UHDR_PAUSE, 0x04, 0x03, 0x02, 0x01, 1U, 0x00, 0x00,
        NP_LOG_TAG_UHDR_PAUSE, 0x04, 0x03, 0x02, 0x01, 0U, 0x03, 0x02,
    };
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) >= before + sizeof WANT &&
          memcmp(&cap[before], WANT, sizeof WANT) == 0,
          "pause: a pause and a resume are 8-byte UHDR records, session time, event, sockets not restored");
}

/* Does the captured stream of `part` hold the 4-byte little-endian `count` anywhere?  The count is the device session
 * count; a UHDR file name or UHDR record that carried it would join the person's session to the helmet's SHDR. */
static bool stream_holds_u32(np_log_part_t part, uint32_t count)
{
    const uint8_t *cap = np_log_test_captured(part);
    const size_t   n   = np_log_test_captured_len(part);
    for (size_t i = 0U; i + 4U <= n; i++) {
        uint32_t v;
        memcpy(&v, cap + i, sizeof v);
        if (v == count) { return true; }
    }
    return false;
}

/* @verifies REQ-FWHUB-58 REQ-FWHUB-121#a,d */
static void test_logger_names_files_by_a_random_id(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    trng_reset();
    np_log_init(0x00C0FFEEU);                           /* boot value from Config: a count no record holds by chance */
    memset(&g_rec, 0, sizeof g_rec);
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    uint8_t id1[NP_LOG_UHDR_SESSION_ID_LEN];
    uint8_t id2[NP_LOG_UHDR_SESSION_ID_LEN];

    check(!np_log_session_uhdr_id(id1), "logger: before any session no UHDR session is named");
    np_log_session_start(&g_rec);
    check(np_log_session_count() == 0x00C0FFEFU, "logger: the count still increments at session start");
    check(g_trng_draws == 1U && np_log_session_uhdr_id(id1) && last_uhdr_file_is(id1),
          "logger: the file is named by one TRNG draw, which np_log_session_uhdr_id() reports");
    np_log_session_end(&g_rec, &shdr);
    check(np_log_test_close_count(NP_LOG_PART_UHDR) == 1U,
          "logger: session end closes the session's file");
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 0U) > 0U,
          "logger: start and end records are in the session's file");
    check(np_log_session_uhdr_id(id2) && memcmp(id1, id2, sizeof id1) == 0,
          "logger: after the end the ID is still the session's, for a fault reported late");

    np_log_session_start(&g_rec);
    np_log_session_end(&g_rec, &shdr);
    check(np_log_session_uhdr_id(id2) && last_uhdr_file_is(id2) && memcmp(id1, id2, sizeof id1) != 0 &&
          np_log_test_segment_len(NP_LOG_PART_UHDR, 1U) > 0U,
          "logger: the next session draws a new ID and gets a new file");

    /* The count is SHDR's alone: SHDR carries it, no UHDR byte does, and no SHDR byte carries a session ID. */
    check(stream_holds_u32(NP_LOG_PART_SHDR, 0x00C0FFF0U),
          "logger: the SHDR records carry the session's count");
    check(!stream_holds_u32(NP_LOG_PART_UHDR, 0x00C0FFEFU) && !stream_holds_u32(NP_LOG_PART_UHDR, 0x00C0FFF0U),
          "logger: no UHDR record carries the device count");
    bool shdr_names_a_session = false;
    const uint8_t *s = np_log_test_captured(NP_LOG_PART_SHDR);
    const size_t   sn = np_log_test_captured_len(NP_LOG_PART_SHDR);
    for (size_t i = 0U; i + sizeof id1 <= sn; i++) {
        if (memcmp(s + i, id1, sizeof id1) == 0 || memcmp(s + i, id2, sizeof id2) == 0) { shdr_names_a_session = true; }
    }
    check(!shdr_names_a_session, "logger: no SHDR record carries a UHDR session ID");
}

/* @verifies REQ-FWHUB-29 REQ-FWHUB-121#b */
static void test_logger_draws_again_when_the_id_exists(void)
{
    /* A draw that repeats an earlier session's ID (two draws of 128 bits do not collide in practice; the double makes
     * them) is never reopened: the logger draws again and the earlier file is untouched. */
    np_log_test_reset();
    (void)np_log_backend_init();
    trng_reset();
    np_log_init(0U);
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_session_start(&g_rec);                       /* draw 1: the first file */
    np_log_session_end(&g_rec, &shdr);
    const size_t first_len = np_log_test_segment_len(NP_LOG_PART_UHDR, 0U);

    g_trng_repeat = 2U;                                 /* draws 2 and 3 repeat draw 1 */
    np_log_session_start(&g_rec);
    uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN];
    check(g_trng_draws == 4U && np_log_session_uhdr_id(id) && last_uhdr_file_is(id) &&
          memcmp(id, g_trng_first, sizeof id) != 0,
          "exists: two draws of an existing ID are refused and the fourth names a new file");
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 0U) == first_len,
          "exists: the earlier session's file was not reopened or appended to");
    uint8_t one = 0x01;
    check(np_log_hal_uhdr_append(&one, 1U) == NP_HUB_OK,
          "exists: the session logs normally in its new file");
    np_log_session_end(&g_rec, &shdr);
}

/* @verifies REQ-FWHUB-121#c REQ-FWHUB-124#b */
static void test_a_session_whose_id_cannot_be_drawn_is_refused_and_writes_nothing(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    trng_reset();
    np_log_init(7U);
    uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN];
    uint8_t named[NP_LOG_UHDR_SESSION_ID_LEN];
    uint8_t one = 0x01;

    check(np_log_session_start(&g_rec) == NP_HUB_OK && np_log_session_uhdr_id(named),
          "trng: a session with a good draw starts, and is named");
    const unsigned opens    = np_log_test_open_count(NP_LOG_PART_UHDR);
    const size_t   shdr_len = np_log_test_captured_len(NP_LOG_PART_SHDR);

    g_trng_fail = 1U;                                   /* the next session's draw fails, without the last one ending */
    check(np_log_session_start(&g_rec) == NP_HUB_ERR_NO_SESSION_ID, "trng: a session whose draw fails is refused");
    check(np_log_test_open_count(NP_LOG_PART_UHDR) == opens && np_log_test_close_count(NP_LOG_PART_UHDR) == 1U,
          "trng: no file is opened for it, and the previous session's file is ended");
    check(np_log_hal_uhdr_append(&one, 1U) != NP_HUB_OK, "trng: UHDR appends fail closed");
    check(np_log_session_count() == 8U && np_log_test_captured_len(NP_LOG_PART_SHDR) == shdr_len,
          "trng: nothing is counted and no SHDR record is written, so no session is marked open");
    check(np_log_session_uhdr_id(id) && memcmp(id, named, sizeof id) == 0,
          "trng: no session started, so the ID reported is still the last session's");

    np_log_test_reset();                                /* a restart, and a source stuck at one value */
    (void)np_log_backend_init();
    np_log_init(7U);
    g_trng_stuck = 1U;
    check(np_log_session_start(&g_rec) == NP_HUB_ERR_NO_SESSION_ID && np_log_test_open_count(NP_LOG_PART_UHDR) == 0U &&
          !np_log_session_uhdr_id(id),
          "trng: a draw of sixteen equal bytes names nothing either, and the session is refused");
}

/* @verifies REQ-FWHUB-121#a REQ-FWHUB-124#a */
static void test_the_id_drawn_at_load_names_the_session(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    trng_reset();
    np_log_init(0U);
    uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN];

    check(np_log_session_draw_id() == NP_HUB_OK && g_trng_draws == 1U, "load: the session's ID is drawn when its protocol loads");
    check(!np_log_session_uhdr_id(id), "load: no session has the ID until it starts");
    check(np_log_session_start(&g_rec) == NP_HUB_OK && g_trng_draws == 1U && np_log_session_uhdr_id(id) &&
          memcmp(id, g_trng_first, sizeof id) == 0 && last_uhdr_file_is(id),
          "load: the session starts under the ID drawn at load, with no second draw");
}

/* @verifies REQ-FWHUB-124#c */
static void test_after_a_refused_session_none_starts_until_a_restart(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    trng_reset();
    np_log_init(0U);
    uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN];

    check(!np_log_session_id_refused(), "restart: a boot starts with nothing refused");
    g_trng_fail = 1U;                                   /* a health test fails on the draw at load */
    check(np_log_session_draw_id() == NP_HUB_ERR_NO_SESSION_ID && np_log_session_id_refused(),
          "restart: a failed draw at load names nothing, and the refusal holds");
    const unsigned draws = g_trng_draws;
    check(np_log_session_draw_id() == NP_HUB_ERR_NO_SESSION_ID && np_log_session_start(&g_rec) == NP_HUB_ERR_NO_SESSION_ID,
          "restart: the source would give a good draw now, and every later session is refused all the same");
    check(g_trng_draws == draws && np_log_test_open_count(NP_LOG_PART_UHDR) == 0U && !np_log_session_uhdr_id(id),
          "restart: no draw is even tried, no file is opened, and nothing is named");

    (void)np_log_backend_init();                         /* restart */
    np_log_init(0U);
    check(!np_log_session_id_refused() && np_log_session_draw_id() == NP_HUB_OK, "restart: a restart clears the refusal");
    check(np_log_session_start(&g_rec) == NP_HUB_OK && np_log_session_uhdr_id(id) && last_uhdr_file_is(id),
          "restart: and the next session is named by the ID drawn at load");
}

/* @verifies REQ-FWHUB-121#f */
static void test_a_session_whose_file_fails_keeps_its_id(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    trng_reset();
    np_log_init(0U);
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN];
    uint8_t one = 0x01;

    np_log_test_fail_next_open(NP_LOG_PART_UHDR);       /* the medium refuses this session's file: not full, not a name in use */
    np_log_session_start(&g_rec);
    check(np_log_test_open_count(NP_LOG_PART_UHDR) == 0U && np_log_hal_uhdr_append(&one, 1U) != NP_HUB_OK,
          "id kept: no file was created, and the session's UHDR appends fail closed");
    check(np_log_session_uhdr_id(id) && g_trng_draws == 1U && memcmp(id, g_trng_first, sizeof id) == 0,
          "id kept: the session keeps the one ID it drew, though no file has it, so a fault in it can be named");
    np_log_session_end(&g_rec, &shdr);

    g_trng_repeat = NP_LOG_SESSION_PROBE_MAX;            /* every try names the first session's ID, which no file has... */
    np_log_test_reset();                                 /* ...so make one have it: a file with that ID exists */
    (void)np_log_backend_init();
    (void)np_log_backend_session_begin(g_trng_first);
    (void)np_log_backend_session_end();
    np_log_init(0U);                                     /* a restart, so nothing is named before the session below */
    const size_t shdr_len = np_log_test_captured_len(NP_LOG_PART_SHDR);
    check(np_log_session_start(&g_rec) == NP_HUB_ERR_NO_SESSION_ID && !np_log_session_uhdr_id(id),
          "id kept: an ID that named an existing file on every try is another session's, is never kept, and the session is refused");
    check(np_log_session_count() == 1U && np_log_test_captured_len(NP_LOG_PART_SHDR) == shdr_len,
          "id kept: that refusal comes after the count was saved, so the count names no session: no SESSION_OPEN marks it");
    trng_reset();
}

/* ── REQ-FWHUB-122 (a): the kept ID reaches the cervical fault summary ─────────────
 * The cervical module's own test stubs the logger, so it cannot see a file fail; here the real logger and the real
 * summary meet.  The summary's seams: nothing is loaded, saved, notified or posted in this test. */
np_hub_status_t np_cvfs_hal_load(uint8_t *buf, size_t cap, size_t *len_out)
{
    (void)buf; (void)cap;
    *len_out = 0U;
    return NP_HUB_OK;
}
np_hub_status_t np_cvfs_hal_save(const uint8_t *buf, size_t len) { (void)buf; (void)len; return NP_HUB_OK; }
void            np_cvfs_hal_notify(const uint8_t *frame, size_t len) { (void)frame; (void)len; }
np_hub_status_t np_hub_set_active_user(uint32_t user_tag) { (void)user_tag; return NP_HUB_OK; }
np_hub_status_t np_hub_cvns_reenable_confirm(void) { return NP_HUB_OK; }

/* @verifies REQ-FWHUB-122#a */
static void test_a_fault_in_a_session_whose_file_failed_is_still_summarised(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    trng_reset();
    np_log_init(0U);
    np_cvfs_init_unpersisted();
    np_cvfs_set_user(0x2AU);
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);

    np_log_test_fail_next_open(NP_LOG_PART_UHDR);       /* the session's file cannot be created */
    np_log_session_start(&g_rec);
    uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN];
    check(np_log_session_uhdr_id(id) && np_log_test_open_count(NP_LOG_PART_UHDR) == 0U,
          "summary: no file was created, and the session still holds its ID");
    check(np_cvfs_record_fault(id, NP_CVNS_FAULT_HR_CHANGE, 0U) == NP_HUB_OK,
          "summary: the fault summary takes the ID the logger kept");
    uint8_t frame[NP_CVFS_FRAME_MAX];
    size_t  len = 0U;
    check(np_cvfs_build_frame(0U, false, 0U, frame, sizeof frame, &len) == NP_HUB_OK &&
          len == NP_CVFS_HEADER_LEN + NP_CVFS_RECORD_LEN && frame[2] == 1U &&
          memcmp(&frame[NP_CVFS_HEADER_LEN], id, NP_CVFS_SESSION_ID_LEN) == 0 &&
          frame[NP_CVFS_HEADER_LEN + NP_CVFS_SESSION_ID_LEN] == (uint8_t)NP_CVNS_FAULT_HR_CHANGE,
          "summary: the frame names the fault's session by that ID, with its kind, as for a session with a file");
    np_log_session_end(&g_rec, &shdr);
}

/* ── OI-LFS-12: commit before create, and a reboot seeded from the record ─ */

static uint32_t g_committed[8];
static unsigned g_n_commits;
static unsigned g_opens_at_commit[8];

static np_hub_status_t fake_commit(uint32_t count)
{
    if (g_n_commits < 8U) {
        g_committed[g_n_commits]       = count;
        g_opens_at_commit[g_n_commits] = np_log_test_open_count(NP_LOG_PART_UHDR);
        g_n_commits++;
    }
    return NP_HUB_OK;
}

/* @verifies REQ-FWHUB-29 */
static void test_count_committed_before_file(void)
{
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_test_reset();
    (void)np_log_backend_init();
    np_log_init(20U);
    g_n_commits = 0U;
    np_log_set_count_commit(fake_commit);

    np_log_session_start(&g_rec);
    check(g_n_commits == 1U && g_committed[0] == 21U,
          "persist: the new count is committed at session start");
    check(g_opens_at_commit[0] == 0U &&
          np_log_test_open_count(NP_LOG_PART_UHDR) == 1U,
          "persist: committed BEFORE its session file was created");
    np_log_session_end(&g_rec, &shdr);

    /* Reboot, seeded from what was committed: no collision, no stepping. */
    (void)np_log_backend_init();
    np_log_init(g_committed[g_n_commits - 1U]);
    unsigned opens_before = np_log_test_open_count(NP_LOG_PART_UHDR);
    np_log_session_start(&g_rec);
    check(np_log_session_count() == 22U &&
          np_log_test_open_count(NP_LOG_PART_UHDR) == opens_before + 1U,
          "persist: seeded from the committed count, the next session opens "
          "first time with the next number");
    np_log_session_end(&g_rec, &shdr);
    np_log_set_count_commit(NULL);
}

/* ── §6.5 at the logger: time order and append-before-sync ─────────────────── */

/* Serialized record sizes, as np_session_log.c writes them. */
#define START_REC_BYTES (1U + NP_HUB_PROTO_UUID_LEN + sizeof(uint32_t) + sizeof(uint32_t))
#define VNS_REC_BYTES   (1U + sizeof(uint32_t) + 3U * sizeof(float) + sizeof(uint32_t))   /* impedance_ohm is 32-bit (OI-UINT16-01) */
#define ADAPT_REC_BYTES (1U + sizeof(np_adaptation_event_t))
#define ZONE_REC_BYTES  (1U + 3U)   /* tag, slot, type, pass: no session count (REQ-NASAL-16) */
#define EEG_HDR_BYTES   7U
#define OPEN_REC_BYTES  (1U + sizeof(uint32_t))
#define CMD_HDR_BYTES   (1U + sizeof(uint32_t) + 4U + sizeof(uint16_t))

/* ── REQ-FWHUB-123: the count is saved twice, and a boot starts from the larger ─ */

static np_hub_status_t failing_commit(uint32_t count)
{
    (void)count;
    return NP_HUB_ERR_STORE_IO;
}

static uint32_t le32_at(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

#define UNSAVED_REC_BYTES (1U + sizeof(uint32_t) + 1U)   /* tag, the count, which save failed */

/* At the session's first write to the medium, on either partition: were both saves of the count already made? */
static bool     g_first_write_seen;
static bool     g_saved_before_first_write;
static uint32_t g_count_expected;

static void saves_before_first_write_hook(np_log_part_t part, bool sync)
{
    (void)part;
    (void)sync;
    if (g_first_write_seen) { return; }
    g_first_write_seen = true;
    uint32_t copy = 0U;
    g_saved_before_first_write = (g_n_commits == 1U) && (g_committed[0] == g_count_expected) &&
                                 np_log_test_count_copy(&copy) && (copy == g_count_expected);
}

/* @verifies REQ-FWHUB-123#a,b */
static void test_a_lost_count_record_brings_no_count_back(void)
{
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_test_reset();
    (void)np_log_backend_init();
    trng_reset();
    np_log_init(40U);
    g_n_commits = 0U;
    np_log_set_count_commit(fake_commit);
    uint32_t copy = 0U;
    g_first_write_seen = false;
    g_saved_before_first_write = false;
    g_count_expected = 41U;
    np_log_test_set_io_hook(saves_before_first_write_hook);

    np_log_session_start(&g_rec);
    np_log_test_set_io_hook(NULL);
    check(np_log_session_count() == 41U && g_n_commits == 1U && g_committed[0] == 41U &&
          np_log_test_count_copy(&copy) && copy == 41U,
          "count: the new count is saved to Config and beside the SHDR log at session start");
    check(g_first_write_seen && g_saved_before_first_write && g_opens_at_commit[0] == 0U,
          "count: both saves are made before the session's file is created and before any of it is written");
    np_log_session_end(&g_rec, &shdr);
    np_log_set_count_commit(NULL);

    (void)np_log_backend_init();                         /* restart, the Config record lost: it seeds 0 */
    np_log_init(0U);
    check(np_log_session_count() == 41U, "count: a lost Config record seeds 0, and the copy keeps the count at 41");
    np_log_session_start(&g_rec);
    check(np_log_session_count() == 42U, "count: the next session is 42, so no count comes back");
    np_log_session_end(&g_rec, &shdr);

    (void)np_log_backend_init();                         /* restart, Config ahead of the copy: the larger is in force */
    np_log_init(50U);
    check(np_log_session_count() == 50U, "count: the count in force is the larger of the Config record and the copy");
}

/* @verifies REQ-FWHUB-123#b,c */
static void test_a_failed_commit_before_a_restart_repeats_no_count(void)
{
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_test_reset();
    (void)np_log_backend_init();
    trng_reset();
    np_log_init(9U);                                     /* the Config record holds 9 */
    np_log_set_count_commit(failing_commit);

    const size_t before = np_log_test_captured_len(NP_LOG_PART_SHDR);
    np_log_session_start(&g_rec);                        /* session 10: the Config commit fails; the copy holds 10 */
    const uint8_t *s = np_log_test_captured(NP_LOG_PART_SHDR) + before;
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) - before == OPEN_REC_BYTES + UNSAVED_REC_BYTES &&
          s[0] == NP_LOG_TAG_SHDR_SESSION_OPEN && le32_at(s + 1) == 10U &&
          s[OPEN_REC_BYTES] == NP_LOG_TAG_SHDR_COUNT_UNSAVED && le32_at(s + OPEN_REC_BYTES + 1U) == 10U &&
          s[OPEN_REC_BYTES + 5U] == NP_LOG_COUNT_UNSAVED_CONFIG,
          "count: a failed commit is recorded right after the SESSION_OPEN marker, the count and which save failed only");
    check(np_log_test_synced_len(NP_LOG_PART_SHDR) == np_log_test_captured_len(NP_LOG_PART_SHDR),
          "count: the record is durable before the session runs, as the marker is");
    np_log_session_end(&g_rec, &shdr);
    np_log_set_count_commit(NULL);

    (void)np_log_backend_init();                         /* restart before a later commit succeeds: Config still holds 9 */
    np_log_init(9U);
    np_log_session_start(&g_rec);
    check(np_log_session_count() == 11U, "count: a commit that failed before a restart brings no count back");
    np_log_session_end(&g_rec, &shdr);
}

/* @verifies REQ-FWHUB-123#c,d */
static void test_a_failed_copy_is_recorded_and_a_refused_boot_reads_none(void)
{
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_test_reset();
    (void)np_log_backend_init();
    trng_reset();
    np_log_init(0U);
    g_n_commits = 0U;
    np_log_set_count_commit(fake_commit);                /* Config takes the count; the copy does not */
    np_log_test_fail_next_count_write();

    const size_t before = np_log_test_captured_len(NP_LOG_PART_SHDR);
    np_log_session_start(&g_rec);
    const uint8_t *s = np_log_test_captured(NP_LOG_PART_SHDR) + before;
    uint32_t copy = 0U;
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) - before == OPEN_REC_BYTES + UNSAVED_REC_BYTES &&
          s[OPEN_REC_BYTES] == NP_LOG_TAG_SHDR_COUNT_UNSAVED && s[OPEN_REC_BYTES + 5U] == NP_LOG_COUNT_UNSAVED_COPY &&
          !np_log_test_count_copy(&copy),
          "count: a copy that could not be written is recorded too, and says which save failed");
    np_log_session_end(&g_rec, &shdr);

    np_log_session_start(&g_rec);                        /* both saves succeed: no record */
    const size_t mid = np_log_test_captured_len(NP_LOG_PART_SHDR);
    check(np_log_test_count_copy(&copy) && copy == 2U &&
          np_log_test_captured(NP_LOG_PART_SHDR)[mid - OPEN_REC_BYTES] == NP_LOG_TAG_SHDR_SESSION_OPEN,
          "count: a session whose count was saved twice writes no COUNT_UNSAVED record");
    np_log_session_end(&g_rec, &shdr);
    np_log_set_count_commit(NULL);

    np_log_backend_refuse();                             /* the boot check refused SHDR: the copy is not read */
    np_log_init(5U);
    uint32_t loaded = 7U;
    check(np_log_session_count() == 5U && np_log_backend_count_load(&loaded) == NP_HUB_ERR_STORE_IO && loaded == 0U &&
          np_log_backend_count_save(9U) == NP_HUB_ERR_STORE_IO && np_log_test_count_copy(&copy) && copy == 2U,
          "count: after a refused boot the copy is neither read nor written");
    (void)np_log_backend_init();
}

static void logger_session_open(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    np_log_init(0U);
    np_adapt_log_reset();
    memset(&g_rec, 0, sizeof g_rec);
    np_log_session_start(&g_rec);                       /* session 1, start record durable */
}

static void log_vns(uint32_t session_ms)
{
    np_telem_record_t t;
    memset(&t, 0, sizeof t);
    t.mod_type   = NP_MOD_VNS_HRV;
    t.session_ms = session_ms;
    np_log_telemetry(&t);
}

/* @verifies REQ-FWHUB-58 */
static void test_eeg_block_keeps_time_order(void)
{
    logger_session_open();
    log_vns(100U);                                      /* buffered in s_uhdr_buf */
    np_adaptation_event_t ev;
    memset(&ev, 0, sizeof ev);
    ev.session_ms = 150U;
    (void)np_adapt_log_event(&ev);                      /* queued in the adaptation ring */

    uint8_t samples[2U * NP_EEG_CHANNELS * NP_EEG_SAMPLE_BYTES];
    for (size_t i = 0; i < sizeof samples; i++) { samples[i] = (uint8_t)(0x40U + i); }
    np_log_eeg_sample_block(samples, 2U, 200U);         /* logged last */
    np_log_flush();

    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_UHDR);
    const size_t vns_at   = START_REC_BYTES;
    const size_t adapt_at = vns_at + VNS_REC_BYTES;
    const size_t eeg_at   = adapt_at + ADAPT_REC_BYTES;
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) ==
              eeg_at + EEG_HDR_BYTES + sizeof samples,
          "order: every record reached the session file exactly once");
    check(cap[0] == NP_LOG_TAG_UHDR_SESSION_START &&
          cap[vns_at] == NP_LOG_TAG_UHDR_VNS_HRV,
          "order: a buffered record logged before an EEG block precedes it in the file");
    check(cap[adapt_at] == NP_LOG_TAG_UHDR_ADAPT_EVENT,
          "order: an adaptation event queued before an EEG block precedes it in the file");
    const uint8_t hdr[EEG_HDR_BYTES] = { 0xEEU, 0U, 0U, 0U, 200U, 0U, 2U };
    check(memcmp(cap + eeg_at, hdr, sizeof hdr) == 0 &&
          memcmp(cap + eeg_at + EEG_HDR_BYTES, samples, sizeof samples) == 0,
          "order: the EEG block follows them, header then samples, intact");
}

/* @verifies REQ-FWHUB-58 */
static void test_flush_syncs_eeg_blocks(void)
{
    logger_session_open();
    log_vns(100U);
    uint8_t samples[NP_EEG_CHANNELS * NP_EEG_SAMPLE_BYTES];
    memset(samples, 0x5E, sizeof samples);
    np_log_eeg_sample_block(samples, 1U, 200U);         /* leaves s_uhdr_buf empty */
    np_log_flush();
    size_t logged = START_REC_BYTES + VNS_REC_BYTES + EEG_HDR_BYTES + sizeof samples;
    check(np_log_test_synced_len(NP_LOG_PART_UHDR) == logged,
          "durability: the periodic flush syncs EEG blocks even with the "
          "record buffer empty");
}

static bool s_fake_in_isr;
static bool fake_in_isr(void) { return s_fake_in_isr; }

/* @verifies REQ-FWHUB-43 */
static void test_eeg_block_refused_from_isr(void)
{
    /* OI-FWHUB-14: from an ISR the call must leave every piece of logger state
     * as it found it — the record buffer, the adaptation ring and the backend
     * staging a task may be part-way through. */
    logger_session_open();
    log_vns(100U);                                      /* buffered, not handed down */
    np_adaptation_event_t ev;
    memset(&ev, 0, sizeof ev);
    ev.session_ms = 150U;
    (void)np_adapt_log_event(&ev);                      /* queued in the ring */
    const size_t before = np_log_test_captured_len(NP_LOG_PART_UHDR);

    uint8_t samples[NP_EEG_CHANNELS * NP_EEG_SAMPLE_BYTES];
    memset(samples, 0x3C, sizeof samples);
    np_log_set_isr_check(fake_in_isr);
    s_fake_in_isr = true;
    np_hub_status_t rc = np_log_eeg_sample_block(samples, 1U, 200U);
    check(rc == NP_HUB_ERR_GENERIC, "isr: a block logged from an ISR is refused");
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == before,
          "isr: the refusal hands nothing down (buffer, ring and block all held back)");

    s_fake_in_isr = false;
    np_log_flush();
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) ==
              before + VNS_REC_BYTES + ADAPT_REC_BYTES,
          "isr: the task-side records are intact and the refused block never lands");
    check(np_log_eeg_sample_block(samples, 1U, 300U) == NP_HUB_OK,
          "isr: from task context the same call is accepted");
    check(np_log_eeg_sample_block(NULL, 1U, 300U) == NP_HUB_ERR_INVALID_ARG,
          "isr: a NULL block is INVALID_ARG");
    np_log_set_isr_check(NULL);
}

/* @verifies REQ-FWHUB-58 */
static void test_uhdr_overflow_syncs_after_append(void)
{
    /* Records are serialized field by field, so the overflow can fall inside
     * a record: the sync must cover every byte handed down before it — every
     * complete earlier record and the head of the one that overflowed. */
    logger_session_open();
    unsigned syncs0 = np_log_test_sync_count(NP_LOG_PART_UHDR);
    /* Session start already made its record durable (OI-FMEA-09), so the
     * buffer starts empty and the overflow is measured from what is there. */
    const size_t base = np_log_test_captured_len(NP_LOG_PART_UHDR);
    size_t logged = START_REC_BYTES;                            /* bytes logged so far */
    size_t before_record = 0U;
    size_t handed_down = 0U;
    bool overflowed = false;
    for (unsigned i = 0U; i < 1000U && !overflowed; i++) {
        before_record = logged;
        log_vns(i);
        logged += VNS_REC_BYTES;
        if (np_log_test_sync_count(NP_LOG_PART_UHDR) != syncs0) {
            overflowed  = true;
            handed_down = np_log_test_captured_len(NP_LOG_PART_UHDR);
        }
    }
    check(base == START_REC_BYTES && overflowed &&
          np_log_test_sync_count(NP_LOG_PART_UHDR) == syncs0 + 1U &&
          handed_down - base > 4096U - VNS_REC_BYTES &&
          handed_down - base <= 4096U,
          "durability: filling the 4 KiB UHDR buffer hands it down with one sync");
    check(np_log_test_synced_len(NP_LOG_PART_UHDR) == handed_down &&
          handed_down >= before_record,
          "durability: the overflow sync covers every UHDR byte handed down "
          "before it (appended first, then synced)");
    np_log_flush();
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == logged,
          "durability: no UHDR byte lost or duplicated across the overflow");
}

/* @verifies REQ-FWHUB-58 */
static void test_shdr_overflow_syncs_after_append(void)
{
    /* Records are serialized field by field, so the overflow can fall inside
     * a record: the sync must cover every byte handed down before it — every
     * complete earlier record and the head of the one that overflowed. */
    logger_session_open();
    unsigned syncs0 = np_log_test_sync_count(NP_LOG_PART_SHDR);
    /* The session-open marker is already durable (OI-FMEA-09). */
    const size_t base = np_log_test_captured_len(NP_LOG_PART_SHDR);
    size_t logged = OPEN_REC_BYTES;                /* bytes logged so far */
    size_t before_record = 0U;
    size_t handed_down = 0U;
    bool overflowed = false;
    for (unsigned i = 0U; i < 4096U && !overflowed; i++) {   /* bound: one byte per record would still overflow */
        before_record = logged;
        np_log_shdr_zone_auth((uint8_t)i, NP_MOD_PBM_BASE, true);
        logged += ZONE_REC_BYTES;
        if (np_log_test_sync_count(NP_LOG_PART_SHDR) != syncs0) {
            overflowed  = true;
            handed_down = np_log_test_captured_len(NP_LOG_PART_SHDR);
        }
    }
    check(base == OPEN_REC_BYTES && overflowed &&
          np_log_test_sync_count(NP_LOG_PART_SHDR) == syncs0 + 1U &&
          handed_down - base > 4096U - ZONE_REC_BYTES &&
          handed_down - base <= 4096U,
          "durability: filling the 4 KiB SHDR buffer hands it down with one sync");
    check(np_log_test_synced_len(NP_LOG_PART_SHDR) == handed_down &&
          handed_down >= before_record,
          "durability: the overflow sync covers every SHDR byte handed down "
          "before it (appended first, then synced)");
    np_log_flush();
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) == logged,
          "durability: no SHDR byte lost or duplicated across the overflow");
}

/* OI-FWHUB-15: the runner calls np_log_session_end() and THEN np_log_flush(). */
/* @verifies REQ-FWHUB-58 */
static void test_session_end_keeps_queued_adapt_events(void)
{
    logger_session_open();
    np_adaptation_event_t ev;
    memset(&ev, 0, sizeof ev);
    ev.session_ms = 900U;
    (void)np_adapt_log_event(&ev);                      /* still queued at session end */
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_session_end(&g_rec, &shdr);                  /* runner order */
    np_log_flush();

    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_UHDR);
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 0U) >
              START_REC_BYTES + ADAPT_REC_BYTES &&
          cap[START_REC_BYTES] == NP_LOG_TAG_UHDR_ADAPT_EVENT,
          "session end: an adaptation event queued at session end is in its "
          "session's file");
    check(cap[START_REC_BYTES + ADAPT_REC_BYTES] == NP_LOG_TAG_UHDR_SESSION_END,
          "session end: it precedes the session-end record");

    np_log_session_start(&g_rec);                       /* the next session */
    np_log_flush();
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 1U) == START_REC_BYTES,
          "session end: nothing from the previous session leaks into the next file");
    np_session_shdr_record_t shdr2;
    memset(&shdr2, 0, sizeof shdr2);
    np_log_session_end(&g_rec, &shdr2);
}

/* ── REQ-FWHUB-84 (c), OI-PRIV-39: no session record stays in RAM ───────────── */

static bool all_zero(const uint8_t *b, size_t n)
{
    for (size_t i = 0; i < n; i++) { if (b[i] != 0U) { return false; } }
    return true;
}

static void log_vns_values(uint32_t session_ms)
{
    np_telem_record_t t;
    memset(&t, 0, sizeof t);
    t.mod_type   = NP_MOD_VNS_HRV;
    t.session_ms = session_ms;
    memset(&t.data, 0xA5, sizeof t.data);              /* a reading that is not zero */
    np_log_telemetry(&t);
}

/* @verifies REQ-FWHUB-84#c */
static void test_session_end_wipes_uhdr_plaintext(void)
{
    logger_session_open();
    log_vns_values(100U);                               /* buffered in the record buffer */
    np_log_flush();                                     /* to the backend: staged, a sub-block tail */
    log_vns_values(200U);                               /* buffered again */
    np_adaptation_event_t ev;
    memset(&ev, 0x5A, sizeof ev);
    ev.session_ms = 250U;
    (void)np_adapt_log_event(&ev);                      /* still queued at session end */

    size_t nb = 0, ns = 0, nr = 0;
    const uint8_t *buf   = np_log_test_uhdr_buf(&nb);
    const uint8_t *stage = np_log_test_uhdr_stage(&ns);
    const uint8_t *ring  = np_adapt_log_test_ring(&nr);
    check(!all_zero(buf, nb) && !all_zero(stage, ns) && !all_zero(ring, nr),
          "wipe: before session end the buffer, the staging block and the ring hold the records");

    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_session_end(&g_rec, &shdr);

    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_UHDR);
    const size_t len   = np_log_test_segment_len(NP_LOG_PART_UHDR, 0U);
    check(len == START_REC_BYTES + 2U * VNS_REC_BYTES + ADAPT_REC_BYTES +
                 (1U + NP_HUB_PROTO_UUID_LEN + sizeof g_rec.duration_s + sizeof g_rec.abort_reason +
                  sizeof g_rec.mods_active_mask) &&
          cap[START_REC_BYTES] == NP_LOG_TAG_UHDR_VNS_HRV &&
          cap[START_REC_BYTES + VNS_REC_BYTES] == NP_LOG_TAG_UHDR_VNS_HRV,
          "wipe: every record reached the session file before the clear");
    check(all_zero(buf, nb), "wipe: the UHDR record buffer is zero after session end");
    check(all_zero(stage, ns), "wipe: the backend's UHDR staging block is zero after session end");
    check(all_zero(ring, nr), "wipe: the adaptation ring is zero after session end");
}

/* @verifies REQ-FWHUB-84#c */
static void test_session_end_wipes_when_no_file(void)
{
    /* A session whose file refused the records (logging down) leaves them in no
     * buffer either: the clear does not depend on the write succeeding. */
    logger_session_open();
    log_vns_values(100U);
    np_log_flush();
    np_log_test_fail_next_append(NP_LOG_PART_UHDR);
    log_vns_values(200U);
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_session_end(&g_rec, &shdr);
    size_t nb = 0, ns = 0;
    const uint8_t *buf   = np_log_test_uhdr_buf(&nb);
    const uint8_t *stage = np_log_test_uhdr_stage(&ns);
    check(all_zero(buf, nb) && all_zero(stage, ns),
          "wipe: a refused write leaves no record in the buffer or the staging block");
}

/* ── OI-FMEA-09: the dirty-session marker and the commanded-dose record ─────── */

static bool shdr_has_count_record(uint8_t tag, uint32_t want)
{
    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_SHDR);
    size_t n = np_log_test_captured_len(NP_LOG_PART_SHDR);
    for (size_t i = 0U; i + 5U <= n; i++) {
        uint32_t c;
        memcpy(&c, cap + i + 1U, sizeof c);
        if (cap[i] == tag && c == want) {
            return true;
        }
    }
    return false;
}

/* ── OI-PRIV-21 (NP-PRIV-ANALYSIS-004): SHDR session records carry nothing about the session ── */

#define END_REC_BYTES (1U + sizeof(uint32_t) + 4U + 1U)   /* tag, count, firmware version, stopped_early */

/* Run one whole session through the logger and return the SHDR bytes it wrote
 * after the OPEN marker. */
static size_t shdr_session_end_bytes(uint32_t boot_count, uint32_t duration_s,
                                     uint8_t abort_reason, uint32_t mods_mask,
                                     uint8_t stopped_early,
                                     uint8_t *out, size_t out_max)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    np_log_init(boot_count);
    np_adapt_log_reset();
    np_session_uhdr_record_t u;
    memset(&u, 0, sizeof u);
    u.duration_s       = duration_s;
    u.abort_reason     = abort_reason;
    u.mods_active_mask = mods_mask;
    np_log_session_start(&u);
    const size_t base = np_log_test_captured_len(NP_LOG_PART_SHDR);
    np_session_shdr_record_t sh;
    memset(&sh, 0, sizeof sh);
    sh.firmware_version[0] = 1U; sh.firmware_version[1] = 2U;
    sh.firmware_version[2] = 3U; sh.firmware_version[3] = 4U;
    sh.stopped_early = stopped_early;
    np_log_session_end(&u, &sh);
    np_log_flush();
    const size_t n = np_log_test_captured_len(NP_LOG_PART_SHDR) - base;
    if (n <= out_max) {
        memcpy(out, np_log_test_captured(NP_LOG_PART_SHDR) + base, n);
    }
    return n;
}

/* @verifies REQ-FWHUB-89#a */
static void test_shdr_session_end_is_count_and_version_only(void)
{
    uint8_t a[64];
    uint8_t b[64];
    /* A short clean session with one modality, then a long one stopped by a
     * seizure halt with every modality bit set: SHDR must not tell them apart. */
    const size_t na = shdr_session_end_bytes(7U, 5U, (uint8_t)NP_ABORT_NONE, 0x1U, 1U, a, sizeof a);
    const size_t nb = shdr_session_end_bytes(7U, 3600U, (uint8_t)NP_ABORT_EEG_SEIZURE, 0xFFFFFFFFU, 1U,
                                             b, sizeof b);

    uint32_t count = 0U;
    memcpy(&count, a + 1U, sizeof count);
    check(na == END_REC_BYTES && a[0] == NP_LOG_TAG_SHDR_SESSION_END && count == 8U &&
          a[5] == 1U && a[6] == 2U && a[7] == 3U && a[8] == 4U,
          "shdr end: 10 bytes, the tag, this session's count, the firmware version and the stop flag, nothing else");
    check(nb == na && memcmp(a, b, na) == 0,
          "shdr end: duration, abort reason and the modalities that ran change no SHDR byte");
}

/* @verifies REQ-FWHUB-89#c */
static void test_shdr_session_end_stop_flag_is_one_byte_in_every_record(void)
{
    uint8_t clean[64], stopped[64], odd[64];
    const size_t nc = shdr_session_end_bytes(7U, 600U, (uint8_t)NP_ABORT_NONE, 0x1U, 0U, clean, sizeof clean);
    const size_t ns = shdr_session_end_bytes(7U, 600U, (uint8_t)NP_ABORT_USER, 0x1U, 1U, stopped, sizeof stopped);
    const size_t no = shdr_session_end_bytes(7U, 600U, (uint8_t)NP_ABORT_NONE, 0x1U, 0x5AU, odd, sizeof odd);
    check(nc == END_REC_BYTES && ns == END_REC_BYTES,
          "stop flag: a clean session and a stopped one write the same length");
    check(clean[END_REC_BYTES - 1U] == 0U && stopped[END_REC_BYTES - 1U] == 1U &&
          memcmp(clean, stopped, END_REC_BYTES - 1U) == 0,
          "stop flag: the last byte is 0 or 1 and is the only byte that differs");
    check(no == END_REC_BYTES && odd[END_REC_BYTES - 1U] == 1U,
          "stop flag: any non-zero value is written as 1, so the byte carries one bit");
}

/* @verifies REQ-FWHUB-89#b */
static void test_session_telemetry_writes_no_shdr(void)
{
    logger_session_open();
    const size_t sbase = np_log_test_captured_len(NP_LOG_PART_SHDR);
    const size_t ubase = np_log_test_captured_len(NP_LOG_PART_UHDR);
    const unsigned ssync = np_log_test_sync_count(NP_LOG_PART_SHDR);

    /* Ten minutes of 1 s ticks from an EEG module and a zone-slot PBM module,
     * the PBM one reporting a ratio, a peak, throttles and a fault. */
    for (uint32_t t = 0U; t < 600U; t++) {
        np_telem_record_t r;
        memset(&r, 0, sizeof r);
        r.mod_type   = NP_MOD_EEG;
        r.session_ms = t * 1000U;
        np_log_telemetry(&r);

        memset(&r, 0, sizeof r);
        r.mod_type   = (t % 2U) ? NP_MOD_PBM_SMART : NP_MOD_PBM_BASE;
        r.session_ms = t * 1000U;
        r.slot       = 2U;
        r.data.pbm.pd_ratio[0]     = 0.9f;
        r.data.pbm.ntc_peak_c[0]   = 39.0f;
        r.data.pbm.throttle_events = t;
        r.data.pbm.fault_mask      = 0x04U;
        np_log_telemetry(&r);
    }
    np_log_flush();

    check(np_log_test_captured_len(NP_LOG_PART_SHDR) == sbase &&
          np_log_test_sync_count(NP_LOG_PART_SHDR) == ssync,
          "telemetry: 600 EEG and 600 PBM ticks write no SHDR byte");
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) > ubase,
          "telemetry: the ticks still reach UHDR (the person's record keeps them)");

    /* And the session end adds exactly the one fixed-size record. */
    np_session_shdr_record_t sh;
    memset(&sh, 0, sizeof sh);
    np_log_session_end(&g_rec, &sh);
    np_log_flush();
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) == sbase + END_REC_BYTES,
          "telemetry: a session of any length leaves OPEN and one 10-byte END in SHDR");
}

/* @verifies REQ-FWHUB-40 */
static void test_session_open_marker_is_durable_before_return(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    np_log_init(40U);
    np_adapt_log_reset();
    memset(&g_rec, 0, sizeof g_rec);
    np_log_session_start(&g_rec);

    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_SHDR);
    uint32_t count = 0U;
    memcpy(&count, cap + 1U, sizeof count);
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) == OPEN_REC_BYTES &&
          cap[0] == NP_LOG_TAG_SHDR_SESSION_OPEN && count == 41U,
          "dirty marker: session start writes SHDR SESSION_OPEN with this "
          "session's count, and nothing else");
    check(np_log_test_synced_len(NP_LOG_PART_SHDR) == OPEN_REC_BYTES,
          "dirty marker: it is SYNCED before session start returns, i.e. "
          "before any stimulation can begin");
    check(np_log_test_synced_len(NP_LOG_PART_UHDR) == START_REC_BYTES,
          "dirty marker: the UHDR start record is synced too, so a session "
          "file with a start and no end is itself a dirty marker");

    /* Power lost here: no end record. What survives says so. */
    check(!shdr_has_count_record(NP_LOG_TAG_SHDR_SESSION_END, 41U),
          "dirty marker: an interrupted session leaves OPEN with no END");

    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_session_end(&g_rec, &shdr);
    check(shdr_has_count_record(NP_LOG_TAG_SHDR_SESSION_OPEN, 41U) &&
          shdr_has_count_record(NP_LOG_TAG_SHDR_SESSION_END, 41U),
          "dirty marker: a clean session pairs OPEN and END on one count");
}

/* @verifies REQ-FWHUB-39 */
static void test_command_record_layout(void)
{
    logger_session_open();
    const size_t base = np_log_test_captured_len(NP_LOG_PART_UHDR);

    np_session_cmd_t cmd;
    memset(&cmd, 0, sizeof cmd);
    cmd.mod_type    = NP_MOD_TDCS;
    cmd.slot_id     = NP_HUB_SLOT_TDCS;
    cmd.target_kind = NP_PROTO_TARGET_SLOT;
    cmd.params_len  = 3U;
    cmd.params[0] = 0xA1; cmd.params[1] = 0xA2; cmd.params[2] = 0xA3;
    np_log_command(&cmd, 0x01020304U, true);

    np_session_cmd_t sock;
    memset(&sock, 0, sizeof sock);
    sock.mod_type    = NP_MOD_PBM_BASE;
    sock.slot_id     = NP_HUB_SLOT_NONE;
    sock.target_kind = NP_PROTO_TARGET_SOCKET_MASK;
    sock.params_len  = 0U;                             /* a stop */
    memset(sock.socket_mask, 0x5C, sizeof sock.socket_mask);
    np_log_command(&sock, 7U, false);
    np_log_flush();

    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_UHDR) + base;
    size_t n = np_log_test_captured_len(NP_LOG_PART_UHDR) - base;
    uint32_t ms;
    uint16_t plen;
    memcpy(&ms, cap + 1U, sizeof ms);
    memcpy(&plen, cap + 9U, sizeof plen);
    check(cap[0] == NP_LOG_TAG_UHDR_COMMAND && ms == 0x01020304U &&
          cap[5] == NP_MOD_TDCS && cap[6] == NP_PROTO_TARGET_SLOT &&
          cap[7] == NP_HUB_SLOT_TDCS && cap[8] == 1U && plen == 3U &&
          cap[11] == 0xA1 && cap[12] == 0xA2 && cap[13] == 0xA3,
          "command: tag, session_ms, mod, target kind, slot, accepted, "
          "params_len and the signed params, in that order");

    const uint8_t *c2 = cap + CMD_HDR_BYTES + 3U;
    check(c2[0] == NP_LOG_TAG_UHDR_COMMAND && c2[8] == 0U &&
          c2[6] == NP_PROTO_TARGET_SOCKET_MASK &&
          c2[CMD_HDR_BYTES] == 0x5C &&
          c2[CMD_HDR_BYTES + NP_HUB_SOCKET_MASK_BYTES - 1U] == 0x5C,
          "command: a refused command is recorded as refused, and a socket "
          "command carries its socket mask");
    check(n == 2U * CMD_HDR_BYTES + 3U + NP_HUB_SOCKET_MASK_BYTES,
          "command: exactly the two records, nothing more");
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) == OPEN_REC_BYTES,
          "command: the commanded dose is UHDR only; nothing reaches SHDR");

    np_session_cmd_t bad = cmd;
    bad.params_len = NP_HUB_PROTO_PARAMS_MAX + 1U;
    size_t before = np_log_test_captured_len(NP_LOG_PART_UHDR);
    np_log_command(&bad, 0U, true);
    np_log_command(NULL, 0U, true);
    np_log_flush();
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == before,
          "command: an out-of-range params_len or NULL writes nothing");
}

/* ── OI-HRV-03: the HRV session record ────────────────────────────────────── */

#define HRV_REC_BYTES 35U

static np_hrv_session_record_t hrv_record(void)
{
    np_hrv_session_record_t r;
    memset(&r, 0xEE, sizeof r);             /* padding and reserved: must not leak */
    r.session_start_unix = 0xDEADBEEFU;     /* not written (np_log_hrv.h)          */
    r.duration_s       = 0x00000258U;       /* 600 s */
    r.protocol         = NP_HRV_PROTO_TAVNS_SYNC;
    r.target_rate_bpm  = 5.5f;
    r.mean_coherence   = 2.25f;
    r.min_coherence    = 0.5f;
    r.max_coherence    = 6.75f;
    r.mean_rmssd_ms    = 42.0f;
    r.rr_sample_count  = 0x00010321U;       /* above 16 bits: the count is 32-bit (OI-UINT16-01) */
    r.tavns_stim_count = 0x00020077U;
    return r;
}

static bool hrv_record_at(const uint8_t *c, const np_hrv_session_record_t *r,
                          np_hrv_status_t reason)
{
    uint32_t dur;
    float    rate, mean, lo, hi, rmssd;
    uint32_t rr, st;
    memcpy(&dur,   c + 2U,  4U);
    memcpy(&rate,  c + 7U,  4U);
    memcpy(&mean,  c + 11U, 4U);
    memcpy(&lo,    c + 15U, 4U);
    memcpy(&hi,    c + 19U, 4U);
    memcpy(&rmssd, c + 23U, 4U);
    memcpy(&rr,    c + 27U, 4U);
    memcpy(&st,    c + 31U, 4U);
    return c[0] == NP_LOG_TAG_UHDR_HRV_SESSION && (int8_t)c[1] == (int8_t)reason &&
           dur == r->duration_s && c[6] == r->protocol &&
           rate == r->target_rate_bpm && mean == r->mean_coherence &&
           lo == r->min_coherence && hi == r->max_coherence &&
           rmssd == r->mean_rmssd_ms && rr == r->rr_sample_count &&
           st == r->tavns_stim_count;
}

/* @verifies REQ-FWHUB-58 */
static void test_hrv_session_record(void)
{
    logger_session_open();                             /* session 1 */
    const size_t base  = np_log_test_captured_len(NP_LOG_PART_UHDR);
    const size_t sbase = np_log_test_captured_len(NP_LOG_PART_SHDR);

    np_hrv_session_record_t r = hrv_record();
    np_log_hrv_session(&r, NP_HRV_OK);
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_session_end(&g_rec, &shdr);

    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_UHDR) + base;
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) > base + HRV_REC_BYTES &&
          hrv_record_at(cap, &r, NP_HRV_OK),
          "hrv record: every field, in the documented order, in the session's "
          "UHDR file (OI-HRV-03)");
    check(cap[HRV_REC_BYTES] == NP_LOG_TAG_UHDR_SESSION_END,
          "hrv record: exactly 31 bytes, and ahead of SESSION_END; the "
          "unset start time, the padding and reserved are not written");
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 0U) ==
              np_log_test_captured_len(NP_LOG_PART_UHDR),
          "hrv record: committed into session 1's file, the one it describes");

    const uint8_t *sc = np_log_test_captured(NP_LOG_PART_SHDR) + sbase;
    size_t sn = np_log_test_captured_len(NP_LOG_PART_SHDR) - sbase;
    bool leaked = false;
    for (size_t i = 0U; i < sn; i++) {
        if (sc[i] == NP_LOG_TAG_UHDR_HRV_SESSION) { leaked = true; }
    }
    check(!leaked && sn > 0U && sc[0] == NP_LOG_TAG_SHDR_SESSION_END,
          "hrv record: UHDR only; SHDR gets the session end and nothing of it");

    /* After the session: UHDR has no file, so the record is buffered and the
     * next session_start drains it into nothing — never into session 2. */
    np_log_hrv_session(&r, NP_HRV_OK);
    memset(&g_rec, 0, sizeof g_rec);
    np_log_session_start(&g_rec);                      /* session 2 */
    check(np_log_test_segment_len(NP_LOG_PART_UHDR, 1U) == START_REC_BYTES,
          "hrv record: one logged outside a session never lands in the next "
          "session's file");

    size_t before = np_log_test_captured_len(NP_LOG_PART_UHDR);
    np_log_hrv_session(NULL, NP_HRV_OK);
    np_log_flush();
    check(np_log_test_captured_len(NP_LOG_PART_UHDR) == before,
          "hrv record: NULL writes nothing");
    np_log_session_end(&g_rec, &shdr);
}

/* ── OI-FWHUB-19: the logger lock and the heartbeat's fault queue ──────────── */

#define FAULT_REC_BYTES (1U + sizeof(uint32_t) + 3U)

static unsigned g_locks, g_unlocks;
static int      g_depth;
static unsigned g_io_unlocked;        /* medium ops seen with the lock free */

static void stub_lock(void)   { g_locks++;   g_depth++; }
static void stub_unlock(void) { g_unlocks++; g_depth--; }

static void lock_stub_install(void)
{
    g_locks = g_unlocks = 0U;
    g_depth = 0;
    g_io_unlocked = 0U;
    np_log_set_lock(stub_lock, stub_unlock);
}

static void lock_stub_remove(void)
{
    np_log_set_lock(NULL, NULL);
    np_log_test_set_io_hook(NULL);
}

static void io_needs_lock(np_log_part_t part, bool sync)
{
    (void)part; (void)sync;
    if (g_depth <= 0) { g_io_unlocked++; }
}

/* Runs fn once and reports whether it took the lock and left it balanced. */
static bool locks_balanced(void (*fn)(void))
{
    unsigned l0 = g_locks;
    fn();
    return g_locks > l0 && g_locks == g_unlocks && g_depth == 0;
}

static np_adaptation_event_t g_ev;
static void call_command(void)
{
    np_session_cmd_t c;
    memset(&c, 0, sizeof c);
    c.mod_type = NP_MOD_TDCS;
    np_log_command(&c, 1U, true);
}
static void call_telemetry(void) { log_vns(5U); }
static void call_eeg(void)
{
    uint8_t blk[NP_EEG_CHANNELS * NP_EEG_SAMPLE_BYTES];
    memset(blk, 0x11, sizeof blk);
    (void)np_log_eeg_sample_block(blk, 1U, 6U);
}
static void call_zone(void)        { np_log_shdr_zone_auth(7U, NP_MOD_VISUAL, true); }
static void call_adapt_rec(void)   { np_log_adapt_event(&g_ev); }
static void call_adapt_queue(void) { (void)np_adapt_log_event(&g_ev); }
static void call_adapt_flush(void) { np_adapt_log_flush(); }
static void call_flush(void)       { np_log_flush(); }
static void call_start(void)       { np_log_session_start(&g_rec); }
static void call_end(void)
{
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_session_end(&g_rec, &shdr);
}
static void call_adapt_reset(void) { np_adapt_log_reset(); }
static void call_hrv(void)
{
    np_hrv_session_record_t r;
    memset(&r, 0, sizeof r);
    np_log_hrv_session(&r, NP_HRV_OK);
}

/* @verifies REQ-FWHUB-02 REQ-FWHUB-44 */
static void test_every_entry_takes_the_lock(void)
{
    logger_session_open();
    memset(&g_ev, 0, sizeof g_ev);
    lock_stub_install();
    np_log_test_set_io_hook(io_needs_lock);

    check(locks_balanced(call_command),    "lock: np_log_command holds it");
    check(locks_balanced(call_telemetry),  "lock: np_log_telemetry holds it");
    check(locks_balanced(call_eeg),        "lock: np_log_eeg_sample_block holds it");
    check(locks_balanced(call_zone),       "lock: np_log_shdr_zone_auth holds it");
    check(locks_balanced(call_adapt_rec),  "lock: np_log_adapt_event holds it");
    check(locks_balanced(call_adapt_queue),"lock: np_adapt_log_event holds it");
    check(locks_balanced(call_adapt_flush),"lock: np_adapt_log_flush holds it");
    check(locks_balanced(call_flush),      "lock: np_log_flush holds it");
    check(locks_balanced(call_end),        "lock: np_log_session_end holds it");
    check(locks_balanced(call_start),      "lock: np_log_session_start holds it");
    check(locks_balanced(call_adapt_reset),"lock: np_adapt_log_reset holds it");
    check(locks_balanced(call_hrv),        "lock: np_log_hrv_session holds it");

    unsigned l0 = g_locks;
    np_log_shdr_fault(NP_HUB_SLOT_CVNS, NP_MOD_CVNS, 0x42U, 0U);
    check(g_locks == l0,
          "lock: np_log_shdr_fault never takes it (the heartbeat calls it, "
          "REQ-FWHUB-02)");

    call_end();
    check(g_io_unlocked == 0U,
          "lock: every eMMC append and sync above ran with the lock held");
    lock_stub_remove();
}

/* The heartbeat preempts task_telemetry inside its UHDR sync. */
static unsigned g_preempts;
static size_t   g_shdr_at_preempt;
static unsigned g_locks_at_preempt;
static void heartbeat_mid_sync(np_log_part_t part, bool sync)
{
    if (part == NP_LOG_PART_UHDR && sync && g_preempts == 0U) {
        g_preempts++;
        g_locks_at_preempt = g_locks;
        g_shdr_at_preempt  = np_log_test_captured_len(NP_LOG_PART_SHDR);
        np_log_shdr_fault(NP_HUB_SLOT_CVNS, NP_MOD_CVNS, 0x5AU, 0U);
        check(g_locks == g_locks_at_preempt &&
              np_log_test_captured_len(NP_LOG_PART_SHDR) == g_shdr_at_preempt,
              "fault queue: a heartbeat fault mid-sync neither waits on the "
              "lock nor touches the SHDR stream");
    }
}

static bool shdr_ends_with_fault(uint32_t count, uint8_t slot, uint8_t code)
{
    size_t n = np_log_test_captured_len(NP_LOG_PART_SHDR);
    if (n < FAULT_REC_BYTES) { return false; }
    const uint8_t *r = np_log_test_captured(NP_LOG_PART_SHDR) + n - FAULT_REC_BYTES;
    uint32_t c;
    memcpy(&c, r + 1U, sizeof c);
    return r[0] == NP_LOG_TAG_SHDR_FAULT && c == count && r[5] == slot &&
           r[6] == (uint8_t)NP_MOD_CVNS && r[7] == code;
}

/* @verifies REQ-FWHUB-45 */
static void test_heartbeat_fault_mid_sync_is_queued(void)
{
    logger_session_open();                         /* session 1 */
    lock_stub_install();
    g_preempts = 0U;
    np_log_test_set_io_hook(heartbeat_mid_sync);

    log_vns(10U);
    np_log_flush();                                /* telemetry's periodic flush */
    size_t after_first = np_log_test_captured_len(NP_LOG_PART_SHDR);
    check(g_preempts == 1U && after_first == g_shdr_at_preempt,
          "fault queue: the preempted flush does not write the fault into the "
          "buffer it is draining");

    np_log_flush();                                /* the next holder */
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) ==
              after_first + FAULT_REC_BYTES &&
          shdr_ends_with_fault(1U, NP_HUB_SLOT_CVNS, 0x5AU),
          "fault queue: the next holder writes it once, in the unchanged "
          "record layout, with the session count it was logged under");
    lock_stub_remove();
    call_end();
}

/* @verifies REQ-FWHUB-45 */
static void test_queued_fault_precedes_session_end(void)
{
    logger_session_open();
    np_log_shdr_fault(NP_HUB_SLOT_CVNS, NP_MOD_CVNS, 0x33U, 0U);
    size_t base = np_log_test_captured_len(NP_LOG_PART_SHDR);
    call_end();
    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_SHDR) + base;
    uint32_t c;
    memcpy(&c, cap + 1U, sizeof c);
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) > base + FAULT_REC_BYTES &&
          cap[0] == NP_LOG_TAG_SHDR_FAULT && c == 1U && cap[7] == 0x33U &&
          cap[FAULT_REC_BYTES] == NP_LOG_TAG_SHDR_SESSION_END,
          "fault queue: a fault queued in a session is written before that "
          "session's SESSION_END, under its count");
}

/* @verifies REQ-FWHUB-45 */
static void test_fault_queue_full_keeps_oldest(void)
{
    logger_session_open();
    size_t base = np_log_test_captured_len(NP_LOG_PART_SHDR);
    for (unsigned i = 0U; i < NP_LOG_FAULT_QUEUE_MAX + 8U; i++) {
        np_log_shdr_fault((uint8_t)i, NP_MOD_CVNS, (uint8_t)i, 0U);
    }
    check(np_log_shdr_fault_dropped() == 8U,
          "fault queue: faults past NP_LOG_FAULT_QUEUE_MAX are counted as dropped");
    np_log_flush();
    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_SHDR) + base;
    size_t n = np_log_test_captured_len(NP_LOG_PART_SHDR) - base;
    check(n == NP_LOG_FAULT_QUEUE_MAX * FAULT_REC_BYTES &&
          cap[7] == 0U &&
          cap[(NP_LOG_FAULT_QUEUE_MAX - 1U) * FAULT_REC_BYTES + 7U] ==
              (uint8_t)(NP_LOG_FAULT_QUEUE_MAX - 1U),
          "fault queue: a full queue keeps the oldest faults, in order");
    np_log_init(0U);
    check(np_log_shdr_fault_dropped() == 0U,
          "fault queue: np_log_init() clears the drop count");
}

/* np_fault_state_double.c */
extern unsigned g_fault_state_double_notes;
extern uint8_t  g_fault_state_double_type;
extern uint8_t  g_fault_state_double_code;
extern unsigned g_fault_state_double_syncs;

/* @verifies REQ-FWHUB-148#a,c */
static void test_the_fault_table_is_told_of_exactly_the_faults_the_log_holds(void)
{
    logger_session_open();
    np_log_flush();
    size_t base = np_log_test_captured_len(NP_LOG_PART_SHDR);
    unsigned notes = g_fault_state_double_notes;
    np_log_shdr_fault(NP_HUB_SLOT_NONE, NP_MOD_TDCS, 0x5CU, 0U);
    check(g_fault_state_double_notes == notes, "fault table: nothing is noted in the caller's context (the heartbeat calls it)");
    unsigned syncs = g_fault_state_double_syncs;
    np_log_flush();
    check(g_fault_state_double_notes == notes + 1U && g_fault_state_double_type == NP_MOD_TDCS && g_fault_state_double_code == 0x5CU &&
          np_log_test_captured_len(NP_LOG_PART_SHDR) == base + FAULT_REC_BYTES,
          "fault table: a fault is noted, by type and code, as its 0x82 record is written");
    check(g_fault_state_double_syncs == syncs + 1U, "fault table: each flush offers it its write");

    notes = g_fault_state_double_notes;
    for (unsigned i = 0U; i < NP_LOG_FAULT_QUEUE_MAX + 8U; i++) {
        np_log_shdr_fault((uint8_t)i, NP_MOD_CVNS, (uint8_t)i, 0U);
    }
    np_log_flush();
    check(g_fault_state_double_notes == notes + NP_LOG_FAULT_QUEUE_MAX,
          "fault table: a fault the full queue refused is in neither the log nor the table");
    call_end();
}

/* @verifies REQ-NASAL-16#a */
static void test_zone_auth_record_has_no_session_count(void)
{
    logger_session_open();              /* session 1: a count of 1 would show as 01 00 00 00 */
    const size_t base = np_log_test_captured_len(NP_LOG_PART_SHDR);

    np_log_shdr_zone_auth(NP_HUB_SLOT_INTRANASAL, NP_MOD_INTRANASAL, true);
    np_log_shdr_zone_auth(NP_HUB_SLOT_INTRANASAL, NP_MOD_INTRANASAL, false);
    np_log_flush();

    const uint8_t *cap = np_log_test_captured(NP_LOG_PART_SHDR) + base;
    const size_t n = np_log_test_captured_len(NP_LOG_PART_SHDR) - base;
    const uint8_t expect[2U * ZONE_REC_BYTES] = {
        NP_LOG_TAG_SHDR_ZONE_AUTH, NP_HUB_SLOT_INTRANASAL, (uint8_t)NP_MOD_INTRANASAL, 1U,
        NP_LOG_TAG_SHDR_ZONE_AUTH, NP_HUB_SLOT_INTRANASAL, (uint8_t)NP_MOD_INTRANASAL, 0U,
    };
    check(n == sizeof expect && memcmp(cap, expect, sizeof expect) == 0,
          "zone auth: tag, slot, type and pass only, no session count, and a "
          "pass and a fail are the same length");
}

/* ── The photoparoxysmal halt is UHDR, never SHDR (REQ-FWHUB-88, OI-PRIV-22 of NP-PRIV-ANALYSIS-004) ── */

#define VISUAL_REC_BYTES (1U + sizeof(uint32_t) + 1U + 1U)   /* tag, session_ms, eye_open, ppx_halt */

static void log_visual(uint32_t session_ms, bool eye_open, bool ppx_halt)
{
    np_telem_record_t t;
    memset(&t, 0, sizeof t);
    t.mod_type   = NP_MOD_VISUAL;
    t.slot       = NP_HUB_SLOT_VISUAL;
    t.session_ms = session_ms;
    t.data.visual.eye_open = eye_open;
    t.data.visual.ppx_halt = ppx_halt;
    np_log_telemetry(&t);
}

/* What one visual record adds to each stream, after the session's own start records. */
static void visual_tick(bool ppx_halt, size_t *uhdr_added, size_t *shdr_added, uint8_t *uhdr_rec)
{
    logger_session_open();
    np_log_flush();
    const size_t u0 = np_log_test_captured_len(NP_LOG_PART_UHDR);
    const size_t s0 = np_log_test_captured_len(NP_LOG_PART_SHDR);
    log_visual(1000U, true, ppx_halt);
    np_log_flush();
    *uhdr_added = np_log_test_captured_len(NP_LOG_PART_UHDR) - u0;
    *shdr_added = np_log_test_captured_len(NP_LOG_PART_SHDR) - s0;
    if (*uhdr_added == VISUAL_REC_BYTES) {
        memcpy(uhdr_rec, np_log_test_captured(NP_LOG_PART_UHDR) + u0, VISUAL_REC_BYTES);
    }
}

/* @verifies REQ-FWHUB-88#a */
static void test_ppx_halt_writes_nothing_to_shdr(void)
{
    size_t u_clear, s_clear, u_halt, s_halt;
    uint8_t rec[VISUAL_REC_BYTES];
    visual_tick(false, &u_clear, &s_clear, rec);
    call_end();
    visual_tick(true, &u_halt, &s_halt, rec);
    check(s_clear == 0U && s_halt == 0U,
          "ppx: a visual record writes nothing to SHDR, with the halt clear or set");

    /* The halt latches and the runner logs telemetry every second: many halted ticks still write nothing to SHDR. */
    const size_t s0 = np_log_test_captured_len(NP_LOG_PART_SHDR);
    for (uint32_t i = 2U; i <= 30U; i++) { log_visual(i * 1000U, true, true); }
    np_log_flush();
    check(np_log_test_captured_len(NP_LOG_PART_SHDR) == s0,
          "ppx: a latched halt across 29 more ticks adds no SHDR record, so no count of them exists");
    call_end();
}

/* @verifies REQ-FWHUB-88#b */
static void test_ppx_halt_is_a_byte_of_every_uhdr_visual_record(void)
{
    size_t u_clear, s_clear, u_halt, s_halt;
    uint8_t clear[VISUAL_REC_BYTES], halt[VISUAL_REC_BYTES];
    memset(clear, 0xA5, sizeof clear);
    memset(halt, 0xA5, sizeof halt);
    visual_tick(false, &u_clear, &s_clear, clear);
    call_end();
    visual_tick(true, &u_halt, &s_halt, halt);
    call_end();
    check(u_clear == VISUAL_REC_BYTES && u_halt == VISUAL_REC_BYTES,
          "ppx: the UHDR visual record has one length, with the halt clear or set");
    uint32_t ms;
    memcpy(&ms, halt + 1U, sizeof ms);
    check(halt[0] == NP_LOG_TAG_UHDR_VISUAL && ms == 1000U && halt[5] == 1U,
          "ppx: the UHDR visual record carries session_ms and eye_open in the unchanged order");
    check(halt[6] == 1U && clear[6] == 0U,
          "ppx: the last byte of the UHDR visual record is the halt, 1 when set and 0 when clear");
    check(memcmp(clear, halt, VISUAL_REC_BYTES - 1U) == 0,
          "ppx: the halt changes that byte and no other");
}

/* ── REQ-SW03-80 (a): the session file the app's reader walks (OI-NVRAM-29) ─────
 *
 * A session file holds no record lengths (§6.1), so the app takes it apart by
 * the length of each record as this logger writes it (common/core
 * Map2SessionFile.kt).  The two are held to one layout by
 * common/testdata/session-file-golden.json (NP-CONV-001 §8: a mechanical diff,
 * not a reading).  Each case below runs a session through the real logger and
 * must produce that case's bytes exactly; the reader's tests walk the same
 * bytes.  A change to any record's layout fails here first.  The golden is then
 * rewritten from the hex this test prints, and the reader's tests say whether
 * it still walks the file.  The bytes are the host build's: the adaptation
 * event (0x18) is a whole C struct whose size follows the compiler, which is
 * why the reader stops at it rather than step over it. */

#ifndef NP_SESSION_FILE_GOLDEN_JSON
#error "NP_SESSION_FILE_GOLDEN_JSON must name common/testdata/session-file-golden.json"
#endif

static char *g_session_golden;

static void session_golden_load(void)
{
    FILE *f = fopen(NP_SESSION_FILE_GOLDEN_JSON, "rb");
    if (f == NULL) { printf("FAIL: cannot open %s\n", NP_SESSION_FILE_GOLDEN_JSON); exit(1); }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    g_session_golden = malloc((size_t)n + 1U);
    if (g_session_golden == NULL || fread(g_session_golden, 1, (size_t)n, f) != (size_t)n) {
        printf("FAIL: cannot read %s\n", NP_SESSION_FILE_GOLDEN_JSON);
        exit(1);
    }
    g_session_golden[n] = '\0';
    fclose(f);
}

static int session_golden_nibble(char c)
{
    if (c >= '0' && c <= '9') { return c - '0'; }
    if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
    return -1;
}

/* The "hex" bytes of the case named `name`, decoded into out; their count, or -1. */
static int session_golden_case(const char *name, uint8_t *out, size_t cap)
{
    char pat[96];
    (void)snprintf(pat, sizeof pat, "\"name\": \"%s\"", name);
    const char *p = strstr(g_session_golden, pat);
    if (p == NULL) { return -1; }
    p = strstr(p, "\"hex\": \"");
    if (p == NULL) { return -1; }
    p += strlen("\"hex\": \"");
    size_t n = 0U;
    while (*p != '"') {
        int hi = session_golden_nibble(p[0]), lo = session_golden_nibble(p[1]);
        if (hi < 0 || lo < 0 || n >= cap) { return -1; }
        out[n++] = (uint8_t)((hi << 4) | lo);
        p += 2;
    }
    return (int)n;
}

static const uint8_t SESSION_GOLDEN_UUID0 = 0xA0U;

static void session_golden_start(void)
{
    np_log_test_reset();
    (void)np_log_backend_init();
    np_log_init(0U);
    np_session_uhdr_record_t rec;
    memset(&rec, 0, sizeof rec);
    for (uint8_t i = 0U; i < NP_HUB_PROTO_UUID_LEN; i++) { rec.session_uuid[i] = (uint8_t)(SESSION_GOLDEN_UUID0 + i); }
    rec.start_unix = 0x6750A000U;
    np_log_session_start(&rec);
}

static void session_golden_end(void)
{
    np_session_uhdr_record_t rec;
    memset(&rec, 0, sizeof rec);
    for (uint8_t i = 0U; i < NP_HUB_PROTO_UUID_LEN; i++) { rec.session_uuid[i] = (uint8_t)(SESSION_GOLDEN_UUID0 + i); }
    rec.duration_s       = 3U;
    rec.abort_reason     = (uint8_t)NP_ABORT_NONE;
    rec.mods_active_mask = (1UL << NP_MOD_PBM_BASE) | (1UL << NP_MOD_PBM_SMART);
    np_session_shdr_record_t shdr;
    memset(&shdr, 0, sizeof shdr);
    np_log_session_end(&rec, &shdr);
}

/* One lattice socket's record: its cumulative dose so far at 660, 808 and 1064 nm, and which of them were measured. */
static void session_golden_socket(uint16_t socket, uint8_t kind, uint8_t pd_valid,
                                  float d660, float d808, float d1064, uint32_t ms)
{
    np_pst_socket_record_t r;
    memset(&r, 0, sizeof r);
    r.socket_id  = socket;
    r.mod_type   = kind;
    r.flags      = (uint8_t)((pd_valid << NP_PST_FLAG_PD_VALID_SHIFT) | NP_PST_FLAG_NTC_VALID);
    r.ntc_c      = 31.5f;
    r.ntc_peak_c = 32.25f;
    r.dose_J_cm2[0] = d660;
    r.dose_J_cm2[1] = d808;
    r.dose_J_cm2[2] = d1064;
    for (unsigned w = 0U; w < 3U; w++) {
        r.irradiance_mW_cm2[w] = ((pd_valid >> w) & 1U) != 0U ? 20.0f + (float)w : 0.0f;
    }
    np_log_pbm_socket(&r, ms);
}

/* Every other record a session file can hold ahead of its sockets: commands, zone-slot PBM, EEG, VNS, stimulation, visual. */
static void session_golden_other_records(void)
{
    uint8_t frame[NP_FITTING_MAX_LEN];
    np_log_session_fitting(frame, fitting_frame(frame, 1U, 3U, 3U));

    np_session_cmd_t cmd;
    memset(&cmd, 0, sizeof cmd);
    cmd.mod_type       = NP_MOD_PBM_SMART;
    cmd.slot_id        = NP_HUB_SLOT_NONE;
    cmd.target_kind    = NP_PROTO_TARGET_SOCKET_MASK;
    cmd.params_len     = 4U;
    cmd.params[0] = 0x11; cmd.params[1] = 0x22; cmd.params[2] = 0x33; cmd.params[3] = 0x44;
    cmd.socket_mask[0] = (uint8_t)(1U << 5);        /* socket 5 */
    cmd.socket_mask[1] = (uint8_t)(1U << 1);        /* socket 9 */
    np_log_command(&cmd, 0U, true);

    memset(&cmd, 0, sizeof cmd);
    cmd.mod_type    = NP_MOD_TDCS;
    cmd.slot_id     = NP_HUB_SLOT_TDCS;
    cmd.target_kind = NP_PROTO_TARGET_SLOT;
    cmd.params_len  = 3U;
    cmd.params[0] = 0xA1; cmd.params[1] = 0xA2; cmd.params[2] = 0xA3;
    np_log_command(&cmd, 10U, true);

    np_telem_record_t t;
    memset(&t, 0, sizeof t);
    t.mod_type   = NP_MOD_PBM_BASE;
    t.slot       = 1U;
    t.session_ms = 500U;
    t.data.pbm.dose_J_cm2[1]      = 0.125f;
    t.data.pbm.irradiance_mW_cm2 = 10.0f;
    np_log_telemetry(&t);                                    /* 0x13 */

    memset(&t, 0, sizeof t);
    t.mod_type   = NP_MOD_EEG;
    t.session_ms = 600U;
    for (unsigned k = 0U; k < NP_EEG_CHANNELS; k++) { t.data.eeg.impedance_kohm[k] = 5.0f + (float)k; }
    t.data.eeg.dominant_band = 2U;
    for (unsigned k = 0U; k < 5U; k++) { t.data.eeg.band_power_db[k] = -10.0f + (float)k; }
    np_log_telemetry(&t);                                    /* 0x17, then 0x12 */

    memset(&t, 0, sizeof t);
    t.mod_type   = NP_MOD_VNS_HRV;
    t.session_ms = 700U;
    t.data.vns_hrv.rmssd_ms        = 42.0f;
    t.data.vns_hrv.coherence_score = 3.5f;
    t.data.vns_hrv.hr_bpm          = 61.0f;
    t.data.vns_hrv.impedance_ohm   = 4700U;
    np_log_telemetry(&t);                                    /* 0x14 */

    memset(&t, 0, sizeof t);
    t.mod_type   = NP_MOD_TDCS;
    t.slot       = (uint8_t)NP_HUB_SLOT_TDCS;
    t.session_ms = 800U;
    t.data.stim.current_ua     = 1000.0f;
    t.data.stim.charge_uC      = 12U;
    t.data.stim.impedance_kohm = 4.5f;
    np_log_telemetry(&t);                                    /* 0x15 */

    memset(&t, 0, sizeof t);
    t.mod_type   = NP_MOD_VISUAL;
    t.session_ms = 900U;
    t.data.visual.eye_open = true;
    np_log_telemetry(&t);                                    /* 0x16 */
}

/* A session that runs to its end with every record the reader steps over: two rounds of socket records around a pause
 * and an EEG sample block, then the HRV session record and the session-end record. */
static void session_golden_every_record(void)
{
    session_golden_start();
    session_golden_other_records();
    session_golden_socket(5U, NP_MOD_PBM_SMART, 0x07U, 1.0f, 2.0f, 0.5f, 1000U);
    session_golden_socket(9U, NP_MOD_PBM_BASE,  0x03U, 0.25f, 0.75f, 0.0f, 1000U);
    np_log_session_pause(1500U, true, 0U);
    np_log_session_pause(1500U, false, 0U);
    uint8_t samples[2U * NP_EEG_CHANNELS * NP_EEG_SAMPLE_BYTES];
    for (size_t k = 0U; k < sizeof samples; k++) { samples[k] = (uint8_t)k; }
    (void)np_log_eeg_sample_block(samples, 2U, 1600U);
    session_golden_socket(5U, NP_MOD_PBM_SMART, 0x07U, 2.0f, 4.0f, 1.0f, 2000U);
    session_golden_socket(9U, NP_MOD_PBM_BASE,  0x03U, 0.5f, 1.5f, 0.0f, 2000U);
    np_hrv_session_record_t hrv = hrv_record();
    np_log_hrv_session(&hrv, NP_HRV_OK);
    session_golden_end();
}

/* A session with an adaptation event between its two rounds of socket records. */
static void session_golden_adaptation_event(void)
{
    session_golden_start();
    session_golden_socket(5U, NP_MOD_PBM_SMART, 0x07U, 1.0f, 2.0f, 0.5f, 1000U);
    session_golden_socket(9U, NP_MOD_PBM_BASE,  0x03U, 0.25f, 0.75f, 0.0f, 1000U);
    np_adaptation_event_t ev;
    memset(&ev, 0, sizeof ev);                               /* the padding is written: zero it */
    ev.session_ms        = 1200U;
    ev.trigger           = NP_ADAPT_TRIGGER_PHASE_TRANSITION;
    ev.mod_type          = NP_MOD_PBM_SMART;
    ev.param_id          = 1U;
    ev.value_before_x100 = 100;
    ev.value_after_x100  = 80;
    ev.confidence_pct    = 0xFFU;
    np_log_adapt_event(&ev);
    session_golden_socket(5U, NP_MOD_PBM_SMART, 0x07U, 2.0f, 4.0f, 1.0f, 2000U);
    session_golden_socket(9U, NP_MOD_PBM_BASE,  0x03U, 0.5f, 1.5f, 0.0f, 2000U);
    session_golden_end();
}

/* A session cut off by a power loss after its first round of socket records: no session-end record. */
static void session_golden_unclean_end(void)
{
    session_golden_start();
    session_golden_socket(5U, NP_MOD_PBM_SMART, 0x07U, 1.0f, 2.0f, 0.5f, 1000U);
    session_golden_socket(9U, NP_MOD_PBM_BASE,  0x03U, 0.25f, 0.75f, 0.0f, 1000U);
    np_log_flush();                                          /* the last sync before the power went */
}

static void session_golden_check(const char *name, void (*run)(void))
{
    static uint8_t want[4096];
    run();
    const uint8_t *got = np_log_test_captured(NP_LOG_PART_UHDR);
    const size_t n = np_log_test_captured_len(NP_LOG_PART_UHDR);
    const int w = session_golden_case(name, want, sizeof want);
    const bool same = w >= 0 && (size_t)w == n && memcmp(want, got, n) == 0;
    char label[160];
    (void)snprintf(label, sizeof label,
                   "session file golden: %s is written byte for byte as the app's reader golden holds it", name);
    check(same, label);
    if (!same) {
        printf("GOLDEN %s ", name);
        for (size_t i = 0U; i < n; i++) { printf("%02x", got[i]); }
        printf("\n");
    }
    np_log_session_end(NULL, NULL);                          /* close whatever the case left open */
}

/* @verifies REQ-SW03-80#a */
static void test_session_file_matches_the_readers_golden(void)
{
    session_golden_load();
    session_golden_check("every_record", session_golden_every_record);
    session_golden_check("adaptation_event", session_golden_adaptation_event);
    session_golden_check("unclean_end", session_golden_unclean_end);
    free(g_session_golden);
    g_session_golden = NULL;
}

int main(void)
{
    printf("── np_log_backend_tests (OI-LOG-01..04) ──\n");

    test_init_ok();
    test_refuse_opens_nothing();
    test_append_flush_roundtrip();
    test_coalesce_small_appends();
    test_large_append_passthrough();
    test_eeg_header_then_block();
    test_uhdr_shdr_isolation();
    test_flush_syncs_when_idle();
    test_write_failure_latches_fault();
    test_capacity_full();
    test_null_and_zero_args();
    test_uhdr_needs_a_session();
    test_one_file_per_session();
    test_begin_without_end_keeps_the_tail();
    test_reused_counter_fails_closed();
    test_per_file_cap();
    test_logger_names_files_by_a_random_id();
    test_logger_draws_again_when_the_id_exists();
    test_a_session_whose_id_cannot_be_drawn_is_refused_and_writes_nothing();
    test_the_id_drawn_at_load_names_the_session();
    test_after_a_refused_session_none_starts_until_a_restart();
    test_a_session_whose_file_fails_keeps_its_id();
    test_a_fault_in_a_session_whose_file_failed_is_still_summarised();
    test_count_committed_before_file();
    test_a_lost_count_record_brings_no_count_back();
    test_a_failed_commit_before_a_restart_repeats_no_count();
    test_a_failed_copy_is_recorded_and_a_refused_boot_reads_none();
    test_eeg_block_keeps_time_order();
    test_flush_syncs_eeg_blocks();
    test_eeg_block_refused_from_isr();
    test_uhdr_overflow_syncs_after_append();
    test_shdr_overflow_syncs_after_append();
    test_session_end_keeps_queued_adapt_events();
    test_session_open_marker_is_durable_before_return();
    test_shdr_session_end_is_count_and_version_only();
    test_shdr_session_end_stop_flag_is_one_byte_in_every_record();
    test_session_telemetry_writes_no_shdr();
    test_command_record_layout();
    test_zone_auth_record_has_no_session_count();
    test_hrv_session_record();
    test_every_entry_takes_the_lock();
    test_heartbeat_fault_mid_sync_is_queued();
    test_queued_fault_precedes_session_end();
    test_fault_queue_full_keeps_oldest();
    test_the_fault_table_is_told_of_exactly_the_faults_the_log_holds();
    test_fitting_record_is_written_to_uhdr_and_durable();
    test_pause_and_resume_are_marked_in_uhdr();
    test_session_end_wipes_uhdr_plaintext();
    test_session_end_wipes_when_no_file();
    test_ppx_halt_writes_nothing_to_shdr();
    test_ppx_halt_is_a_byte_of_every_uhdr_visual_record();
    test_session_file_matches_the_readers_golden();

    if (g_failures == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
