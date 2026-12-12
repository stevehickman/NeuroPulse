/*
 * NeurOne Hub Control Program — Session Log eMMC Backing (OI-LOG-01..04)
 * Document: NP-FW-HUB-001 Rev 1 §6, NP-FW-EMMC-001 Rev 1 §12
 *
 * Implements the four session-logger HAL entry points (declared extern in
 * np_session_log.h) on top of a per-partition, block-coalescing append writer.
 * See np_log_backend.h for the encryption boundary and durability model.
 *
 * Records are handed down as PLAINTEXT; the UHDR/SHDR partitions are already
 * AES-256-XTS mounted, so the LittleFS-file HAL (OI-LOG-05..07) writes
 * ciphertext at rest without this layer ever seeing key material.
 */

#include "np_log_backend.h"
#include "np_config.h"       /* bootloader: NP_UHDR_SIZE_LBA, NP_SHDR_SIZE_LBA,
                              *             NP_EMMC_SECTOR_SIZE               */
#include <string.h>

/* ── Per-partition writer state ──────────────────────────────────────────────── */

typedef struct {
    np_log_part_t part;
    uint8_t  stage[NP_LOG_STAGE_BYTES];
    size_t   stage_pos;          /* bytes buffered in stage[] awaiting a block  */
    uint64_t bytes_committed;    /* bytes handed to np_log_hal_part_append()    */
    uint64_t capacity_bytes;     /* partition size in bytes                     */
    uint64_t segment_bytes;      /* bytes in the file currently open (OI-LFS-11)*/
    uint64_t segment_cap;        /* NP_LOG_SEGMENT_MAX_BYTES (host-overridable) */
    bool     opened;
    bool     faulted;            /* a write failed or the log is full — sticky
                                  * for SHDR; for UHDR, until the next session  */
} log_part_state_t;

static log_part_state_t s_uhdr;
static log_part_state_t s_shdr;

/* Set by np_log_backend_refuse(), cleared only by np_log_backend_init():
 * the boot check did not permit UHDR or SHDR to be mounted (OI-NVRAM-17). */
static bool s_refused;

/* Set only by np_log_backend_init(): false at reset, so nothing is admitted
 * before bring-up has decided (OI-NVRAM-19). */
static bool s_admits_sessions;

/* ── Init ─────────────────────────────────────────────────────────────────────── */

np_hub_status_t np_log_backend_init(void)
{
    memset(&s_uhdr, 0, sizeof s_uhdr);
    memset(&s_shdr, 0, sizeof s_shdr);
    s_refused   = false;
    s_admits_sessions = true;
    s_uhdr.part = NP_LOG_PART_UHDR;
    s_shdr.part = NP_LOG_PART_SHDR;
    s_uhdr.capacity_bytes = (uint64_t)NP_UHDR_SIZE_LBA * (uint64_t)NP_EMMC_SECTOR_SIZE;
    s_shdr.capacity_bytes = (uint64_t)NP_SHDR_SIZE_LBA * (uint64_t)NP_EMMC_SECTOR_SIZE;
    s_uhdr.segment_cap    = NP_LOG_SEGMENT_MAX_BYTES;
    s_shdr.segment_cap    = NP_LOG_SEGMENT_MAX_BYTES;

    /* UHDR is per session and is not opened here — at boot it is not even
     * mounted (np_uhdr_key_unlock() mounts it).  OI-LFS-11. */
    np_hub_status_t rc_s = np_log_hal_part_open(NP_LOG_PART_SHDR, NULL);
    if (rc_s == NP_HUB_OK) { s_shdr.opened = true; } else { s_shdr.faulted = true; }
    return rc_s;
}

void np_log_backend_refuse(void)
{
    memset(&s_uhdr, 0, sizeof s_uhdr);
    memset(&s_shdr, 0, sizeof s_shdr);
    s_uhdr.part    = NP_LOG_PART_UHDR;
    s_shdr.part    = NP_LOG_PART_SHDR;
    /* Faulted and never opened: append() and flush() already fail closed on
     * that state.  session_begin is the one path that would open a file, so it
     * checks s_refused itself. */
    s_uhdr.faulted = true;
    s_shdr.faulted = true;
    s_refused      = true;
    s_admits_sessions = false;
}

bool np_log_backend_admits_sessions(void)
{
    return s_admits_sessions;
}

/* ── Internal write path ──────────────────────────────────────────────────────── */

/*
 * commit — hand exactly `len` bytes to the LittleFS-file HAL, guarding the
 * partition capacity first.  Any failure latches the partition faulted so no
 * further partial record is written after a torn write.
 */
static np_hub_status_t commit(log_part_state_t *st, const uint8_t *buf, size_t len)
{
    if (len == 0U) {
        return NP_HUB_OK;
    }
    if (st->bytes_committed + (uint64_t)len > st->capacity_bytes) {
        st->faulted = true;
        return NP_HUB_ERR_LOG_FULL;
    }
    /* OI-LFS-11: littlefs refuses to grow one file past file_max.  Refusing
     * here instead keeps the file's committed prefix whole and makes the
     * reason a status, not an lfs error from deep in the HAL. */
    if (st->segment_bytes + (uint64_t)len > st->segment_cap) {
        st->faulted = true;
        return NP_HUB_ERR_LOG_FULL;
    }
    np_hub_status_t rc = np_log_hal_part_append(st->part, buf, len);
    if (rc != NP_HUB_OK) {
        st->faulted = true;
        return rc;
    }
    st->bytes_committed += (uint64_t)len;
    st->segment_bytes   += (uint64_t)len;
    return NP_HUB_OK;
}

static np_hub_status_t append(log_part_state_t *st, const uint8_t *buf, size_t len)
{
    if (len == 0U) {
        return NP_HUB_OK;
    }
    if (buf == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    if (!st->opened && !st->faulted && st->part == NP_LOG_PART_UHDR) {
        /* No session: UHDR has nowhere to go (OI-LFS-11). */
        return NP_HUB_ERR_NO_SESSION;
    }
    if (st->faulted || !st->opened) {
        /* Logging is down (init failed, full, or a prior torn write). */
        return NP_HUB_ERR_LOG_FULL;
    }

    /* 1. Top up the current partial block. */
    if (st->stage_pos > 0U) {
        size_t room = NP_LOG_STAGE_BYTES - st->stage_pos;
        size_t n    = (len < room) ? len : room;
        memcpy(st->stage + st->stage_pos, buf, n);
        st->stage_pos += n;
        buf += n;
        len -= n;
        if (st->stage_pos == NP_LOG_STAGE_BYTES) {
            np_hub_status_t rc = commit(st, st->stage, NP_LOG_STAGE_BYTES);
            st->stage_pos = 0U;
            if (rc != NP_HUB_OK) {
                return rc;
            }
        }
    }

    /* 2. Pass whole blocks straight through — avoids copying large EEG sample
     *    blocks (12 KB/s) through the staging buffer. */
    while (len >= NP_LOG_STAGE_BYTES) {
        np_hub_status_t rc = commit(st, buf, NP_LOG_STAGE_BYTES);
        if (rc != NP_HUB_OK) {
            return rc;
        }
        buf += NP_LOG_STAGE_BYTES;
        len -= NP_LOG_STAGE_BYTES;
    }

    /* 3. Stage the sub-block remainder (stage_pos is 0 here). */
    if (len > 0U) {
        memcpy(st->stage + st->stage_pos, buf, len);
        st->stage_pos += len;
    }
    return NP_HUB_OK;
}

/*
 * flush — commit any buffered tail (exact byte count, no padding) then issue a
 * durable block-device sync.  An append-mode file cannot rewrite its tail, so
 * flush writes exactly what is buffered and resets the staging cursor; the next
 * append continues immediately after.
 */
static np_hub_status_t flush(log_part_state_t *st)
{
    if (st->faulted || !st->opened) {
        return NP_HUB_ERR_LOG_FULL;
    }
    if (st->stage_pos > 0U) {
        np_hub_status_t rc = commit(st, st->stage, st->stage_pos);
        st->stage_pos = 0U;
        if (rc != NP_HUB_OK) {
            return rc;
        }
    }
    return np_log_hal_part_sync(st->part);
}

/* ── UHDR session files (OI-LFS-11) ───────────────────────────────────────────── */

/* memset_explicit() is C23; the firmware is built -std=c11.  A volatile function
 * pointer the compiler cannot prove dead keeps the clear (firmware/uhdr_key). */
static void *(*const volatile np_backend_memset_fn)(void *, int, size_t) = memset;

/* REQ-FWHUB-84 (c), OI-PRIV-39: the UHDR staging block holds plaintext records
 * (the partition encrypts below this layer).  Zeroed whole at every session end,
 * after the tail is committed or refused, so no record of the session stays in
 * RAM. */
static void wipe_uhdr_stage(void)
{
    np_backend_memset_fn(s_uhdr.stage, 0, sizeof s_uhdr.stage);
    s_uhdr.stage_pos = 0U;
}

np_hub_status_t np_log_backend_session_end(void)
{
    log_part_state_t *st = &s_uhdr;
    if (!st->opened) {
        wipe_uhdr_stage();
        return NP_HUB_OK;
    }
    /* The tail belongs to THIS file: flush it before closing. */
    np_hub_status_t rc = flush(st);
    np_hub_status_t rc_close = np_log_hal_part_close(st->part);
    st->opened        = false;
    wipe_uhdr_stage();
    st->segment_bytes = 0U;
    return (rc != NP_HUB_OK) ? rc : rc_close;
}

np_hub_status_t np_log_backend_session_begin(const uint8_t *uhdr_session_id)
{
    log_part_state_t *st = &s_uhdr;

    /* A session that was never ended still owns its tail.  Its end status is
     * deliberately not returned: it describes the previous file, and a caller
     * reading it as "the new session failed" would refuse a session whose file
     * opened correctly. */
    (void)np_log_backend_session_end();

    if (s_refused) {
        /* OI-NVRAM-17: the boot check did not permit UHDR to be mounted.
         * Never open a session file, and never clear the fault. */
        return NP_HUB_ERR_STORE_IO;
    }

    st->segment_bytes = 0U;
    if (uhdr_session_id == NULL) {
        /* REQ-FWHUB-121: the logger could not draw this session's random name.
         * No file is opened under any other name; the session's UHDR appends
         * fail closed until the next session_begin. */
        st->faulted = true;
        return NP_HUB_ERR_GENERIC;
    }
    st->faulted       = false;     /* a new file: the previous one's fault does
                                    * not carry over */
    np_hub_status_t rc = np_log_hal_part_open(st->part, uhdr_session_id);
    if (rc != NP_HUB_OK) {
        st->faulted = true;        /* exclusive create failed — never fall back
                                    * to appending to an existing file */
        return rc;
    }
    st->opened = true;
    return NP_HUB_OK;
}

/* ── The session count's copy (REQ-FWHUB-123) ──────────────────────────────────── */

np_hub_status_t np_log_backend_count_save(uint32_t count)
{
    if (s_refused) { return NP_HUB_ERR_STORE_IO; }   /* the boot check did not permit SHDR (OI-NVRAM-17) */
    const uint8_t buf[NP_LOG_COUNT_COPY_LEN] = {
        (uint8_t)(count & 0xFFU),
        (uint8_t)((count >> 8) & 0xFFU),
        (uint8_t)((count >> 16) & 0xFFU),
        (uint8_t)((count >> 24) & 0xFFU),
    };
    return np_log_hal_count_write(buf);
}

np_hub_status_t np_log_backend_count_load(uint32_t *out)
{
    if (out == NULL) { return NP_HUB_ERR_INVALID_ARG; }
    *out = 0U;
    if (s_refused) { return NP_HUB_ERR_STORE_IO; }
    uint8_t buf[NP_LOG_COUNT_COPY_LEN];
    const np_hub_status_t rc = np_log_hal_count_read(buf);
    if (rc != NP_HUB_OK) { return rc; }
    *out = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) | ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
    return NP_HUB_OK;
}

/* ── Public HAL entry points (OI-LOG-01..04) ──────────────────────────────────── */

np_hub_status_t np_log_hal_uhdr_append(const uint8_t *buf, size_t len)
{
    return append(&s_uhdr, buf, len);
}

np_hub_status_t np_log_hal_shdr_append(const uint8_t *buf, size_t len)
{
    return append(&s_shdr, buf, len);
}

np_hub_status_t np_log_hal_uhdr_flush(void)
{
    return flush(&s_uhdr);
}

np_hub_status_t np_log_hal_shdr_flush(void)
{
    return flush(&s_shdr);
}

/* ── Host-test stubs + hooks (NPTEST_HOST) ────────────────────────────────────── */

#ifdef NPTEST_HOST

#define HOST_CAP_BYTES 65536U

#define HOST_MAX_FILES 16U

typedef struct {
    uint8_t  buf[HOST_CAP_BYTES];
    size_t   len;
    unsigned syncs;
    size_t   synced_len;   /* len when the last sync was issued */
    bool     fail_next;
    bool     fail_next_open;   /* REQ-FWHUB-121 (f): the next open fails with NP_HUB_ERR_STORE_IO */
    /* OI-LFS-11: which files exist and how much of the capture each holds. */
    bool     open;
    unsigned opens;
    unsigned closes;
    uint8_t  segments[HOST_MAX_FILES][NP_LOG_UHDR_SESSION_ID_LEN];   /* UHDR: each file's ID (REQ-FWHUB-121) */
    size_t   seg_start[HOST_MAX_FILES];
    unsigned n_segments;
} host_part_t;

static host_part_t h_uhdr;
static host_part_t h_shdr;

static np_log_test_io_hook_fn h_io_hook;   /* OI-FWHUB-19 */

void np_log_test_set_io_hook(np_log_test_io_hook_fn fn)
{
    h_io_hook = fn;
}

static host_part_t *host_for(np_log_part_t p)
{
    return (p == NP_LOG_PART_UHDR) ? &h_uhdr : &h_shdr;
}

static log_part_state_t *state_for(np_log_part_t p)
{
    return (p == NP_LOG_PART_UHDR) ? &s_uhdr : &s_shdr;
}

np_hub_status_t np_log_hal_part_open(np_log_part_t part, const uint8_t *uhdr_session_id)
{
    host_part_t *h = host_for(part);
    if (h->fail_next_open) {
        h->fail_next_open = false;
        return NP_HUB_ERR_STORE_IO;   /* the medium refused: not full, not a name that exists */
    }
    if (part == NP_LOG_PART_UHDR) {
        if (uhdr_session_id == NULL) {
            return NP_HUB_ERR_INVALID_ARG;   /* the backend never asks for an unnamed UHDR file */
        }
        /* Exclusive create: an existing session file is an error. */
        for (unsigned i = 0U; i < h->n_segments; i++) {
            if (memcmp(h->segments[i], uhdr_session_id, NP_LOG_UHDR_SESSION_ID_LEN) == 0) {
                return NP_HUB_ERR_LOG_EXISTS;
            }
        }
    }
    if (h->n_segments < HOST_MAX_FILES) {
        if (part == NP_LOG_PART_UHDR) {
            memcpy(h->segments[h->n_segments], uhdr_session_id, NP_LOG_UHDR_SESSION_ID_LEN);
        } else {
            memset(h->segments[h->n_segments], 0, NP_LOG_UHDR_SESSION_ID_LEN);
        }
        h->seg_start[h->n_segments] = h->len;
        h->n_segments++;
    }
    h->open = true;
    h->opens++;
    return NP_HUB_OK;
}

np_hub_status_t np_log_hal_part_close(np_log_part_t part)
{
    host_part_t *h = host_for(part);
    h->open = false;
    h->closes++;
    return NP_HUB_OK;
}

np_hub_status_t np_log_hal_part_append(np_log_part_t part, const uint8_t *buf, size_t len)
{
    host_part_t *h = host_for(part);
    if (h_io_hook != NULL) { h_io_hook(part, false); }
    if (h->fail_next) {
        h->fail_next = false;
        return NP_HUB_ERR_GENERIC;
    }
    if (!h->open) {
        return NP_HUB_ERR_GENERIC;   /* a write with no file open is a bug */
    }
    if (h->len + len > HOST_CAP_BYTES) {
        return NP_HUB_ERR_GENERIC;
    }
    memcpy(h->buf + h->len, buf, len);
    h->len += len;
    return NP_HUB_OK;
}

np_hub_status_t np_log_hal_part_sync(np_log_part_t part)
{
    host_part_t *h = host_for(part);
    if (h_io_hook != NULL) { h_io_hook(part, true); }
    h->syncs++;
    h->synced_len = h->len;   /* a sync covers exactly what was appended before it */
    return NP_HUB_OK;
}

/* REQ-FWHUB-123: the count's copy, a file of its own on the SHDR partition, modelled as one value that is there or not. */
static uint8_t h_count[NP_LOG_COUNT_COPY_LEN];
static bool    h_count_present;
static bool    h_count_fail_next;

np_hub_status_t np_log_hal_count_write(const uint8_t buf[NP_LOG_COUNT_COPY_LEN])
{
    if (h_count_fail_next) {
        h_count_fail_next = false;
        return NP_HUB_ERR_STORE_IO;   /* a failed write leaves the previous value, as littlefs does */
    }
    memcpy(h_count, buf, NP_LOG_COUNT_COPY_LEN);
    h_count_present = true;
    return NP_HUB_OK;
}

np_hub_status_t np_log_hal_count_read(uint8_t buf[NP_LOG_COUNT_COPY_LEN])
{
    if (!h_count_present) { return NP_HUB_ERR_STORE_IO; }
    memcpy(buf, h_count, NP_LOG_COUNT_COPY_LEN);
    return NP_HUB_OK;
}

void np_log_test_fail_next_count_write(void)
{
    h_count_fail_next = true;
}

bool np_log_test_count_copy(uint32_t *out)
{
    if (!h_count_present) { return false; }
    *out = (uint32_t)h_count[0] | ((uint32_t)h_count[1] << 8) | ((uint32_t)h_count[2] << 16) | ((uint32_t)h_count[3] << 24);
    return true;
}

void np_log_test_set_count_copy(uint32_t count)
{
    h_count[0] = (uint8_t)(count & 0xFFU);
    h_count[1] = (uint8_t)((count >> 8) & 0xFFU);
    h_count[2] = (uint8_t)((count >> 16) & 0xFFU);
    h_count[3] = (uint8_t)((count >> 24) & 0xFFU);
    h_count_present = true;
}

void np_log_test_reset(void)
{
    memset(&h_uhdr, 0, sizeof h_uhdr);
    memset(&h_shdr, 0, sizeof h_shdr);
    memset(h_count, 0, sizeof h_count);
    h_count_present   = false;
    h_count_fail_next = false;
}

size_t np_log_test_captured_len(np_log_part_t part)
{
    return host_for(part)->len;
}

const uint8_t *np_log_test_captured(np_log_part_t part)
{
    return host_for(part)->buf;
}

unsigned np_log_test_sync_count(np_log_part_t part)
{
    return host_for(part)->syncs;
}

size_t np_log_test_synced_len(np_log_part_t part)
{
    return host_for(part)->synced_len;
}

void np_log_test_fail_next_append(np_log_part_t part)
{
    host_for(part)->fail_next = true;
}

void np_log_test_fail_next_open(np_log_part_t part)
{
    host_for(part)->fail_next_open = true;
}

void np_log_test_set_capacity(np_log_part_t part, uint64_t bytes)
{
    state_for(part)->capacity_bytes = bytes;
}

void np_log_test_set_segment_cap(np_log_part_t part, uint64_t bytes)
{
    state_for(part)->segment_cap = bytes;
}

unsigned np_log_test_open_count(np_log_part_t part)
{
    return host_for(part)->opens;
}

unsigned np_log_test_close_count(np_log_part_t part)
{
    return host_for(part)->closes;
}

const uint8_t *np_log_test_last_segment(np_log_part_t part)
{
    host_part_t *h = host_for(part);
    return (h->n_segments > 0U) ? h->segments[h->n_segments - 1U] : NULL;
}

size_t np_log_test_segment_len(np_log_part_t part, unsigned nth)
{
    host_part_t *h = host_for(part);
    if (nth >= h->n_segments) {
        return 0U;
    }
    size_t end = (nth + 1U < h->n_segments) ? h->seg_start[nth + 1U] : h->len;
    return end - h->seg_start[nth];
}

const uint8_t *np_log_test_uhdr_stage(size_t *len_out)
{
    if (len_out != NULL) { *len_out = sizeof s_uhdr.stage; }
    return s_uhdr.stage;
}

#endif /* NPTEST_HOST */
