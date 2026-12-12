/*
 * Saved copies of a run (NP-SIM-FW-001 §37, OI-SIMFW-05, REQ-SIMFW-21).  HOST ONLY, POSIX only; see np_sim_save.h for what each part does,
 * what is not built and what is provisional.
 *
 * THE FILE (version 1, the principal, 2026-12-11, UC-345; little-endian throughout):
 *   header, 64 bytes:  "NPSIMSAV" | u32 version (1) | u32 header length (64) | 16 random bytes naming the session that wrote it |
 *                      u64 Unix ms it was made | u64 retention period in force then, seconds | u8 kind: 0 full saves, 1 an increment |
 *                      3 bytes zero | for an increment, the full save it is measured from: u32 its record's sequence in its file and
 *                      u64 its Unix ms, both 0 when no full save had landed (the increment is then measured from the partitions as
 *                      made); zero for full saves
 *   record, appended by each save:
 *                      "NPSR" | u64 length of what follows | u32 sequence (1, 2, ...) | u64 Unix ms of the save | u64 retention period
 *                      in force at the save, seconds | u8 partitions (3) | per partition: u8 id (0 Config, 1 UHDR, 2 SHDR), u8 1 when
 *                      the partition starts again from zeros (nothing saved before applies to it) or 0, u32 block size, u32 block count,
 *                      u32 blocks in this record, then each as u32 index and its bytes | u32 CRC-32 (IEEE) of the record from "NPSR" up
 *                      to the CRC
 * A full save ('save' and 'save as', REQ-SIMFW-21 (n), the principal, 2026-12-12) is a record holding every block each partition's medium has
 * had written, each partition marked as starting from zeros: one record is the run's state at that save, whole by itself, and a 'save as'
 * file holds everything the file before it did.  An increment ('save incremental', part (p)) is a file of one record holding only the
 * blocks programmed since the full save its header names, a partition marked as starting from zeros only when its medium was made since
 * then; the run's state at the increment is that full save's record with the increment's blocks applied over it, a block's latest bytes
 * winning.  The files of one run carry the same 16 session bytes, so a reader finds the full save an increment names among them.  A record
 * cut short (the host stopped part-way through an append) is shorter than its length says, and a reader takes the file to end before it.
 */
#include "np_sim_save.h"

#include "np_sim_storage.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define HEADER_LEN     64U
#define FORMAT_VERSION 1U
#define RECORD_MIN_LEN (4U + 8U + 8U + 1U + 4U)   /* sequence, time, period, partition count and CRC: a record with no partition data */
static const char MAGIC[8] = { 'N', 'P', 'S', 'I', 'M', 'S', 'A', 'V' };
static const char RECORD_MAGIC[4] = { 'N', 'P', 'S', 'R' };

/* ── state ─────────────────────────────────────────────────────────────────────────────────────────────────────────────────────── */

typedef struct {
    bool     container, mapped, launch_requested, atexit_set;
    char     dir[PATH_MAX];
    uint64_t retention_s;
    char     id[NP_SIM_SAVE_ID_MAX + 1U];
    uint8_t  session[16];
    bool     session_set;
    int      fd;                                  /* the file this session has open for full saves, or -1                 */
    char     open_name[NP_SIM_SAVE_NAME_MAX + 1U];
    uint32_t records;
    char     prior[NP_SIM_SAVE_STEM_MAX + 1U];    /* the last file this session made, without the extension: the next
                                                   * default counts up from it (part (q))                                 */
    uint32_t base_seq;                            /* the last full save that landed, which an increment is measured from:  */
    uint64_t base_ms;                             /* its record's sequence in its file, and its time (part (p)); 0 and 0
                                                   * while none has                                                       */
} save_t;

static save_t g = { .retention_s = NP_SIM_SAVE_DEFAULT_RETENTION_S, .fd = -1 };

static const char *g_test_container_dir;
static uint64_t (*g_test_wall)(void);

/* The last listing, so a delete names a copy by its place in it and never by a name a client sent. */
static char   (*g_listed)[NP_SIM_SAVE_NAME_MAX + 1U];
static unsigned g_listed_n;

void np_sim_save_test_container_dir(const char *dir) { g_test_container_dir = dir; }
void np_sim_save_test_wall_ms(uint64_t (*fn)(void)) { g_test_wall = fn; }

/* The host's wall clock, never the twin's virtual time: a timeline can be advanced a week in a moment (R5). */
static uint64_t wall_ms(void)
{
    if (g_test_wall != NULL) { return g_test_wall(); }
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    return (uint64_t)t.tv_sec * 1000U + (uint64_t)t.tv_nsec / 1000000U;
}

/* ── little-endian fields and the CRC ──────────────────────────────────────────────────────────────────────────────────────────── */

static void put32(uint8_t *p, uint32_t v) { for (unsigned i = 0U; i < 4U; i++) { p[i] = (uint8_t)(v >> (8U * i)); } }
static void put64(uint8_t *p, uint64_t v) { for (unsigned i = 0U; i < 8U; i++) { p[i] = (uint8_t)(v >> (8U * i)); } }
static uint32_t get32(const uint8_t *p) { uint32_t v = 0U; for (unsigned i = 0U; i < 4U; i++) { v |= (uint32_t)p[i] << (8U * i); } return v; }
static uint64_t get64(const uint8_t *p) { uint64_t v = 0U; for (unsigned i = 0U; i < 8U; i++) { v |= (uint64_t)p[i] << (8U * i); } return v; }

static uint32_t crc32_step(uint32_t crc, const uint8_t *p, size_t n)
{
    crc = ~crc;
    for (size_t i = 0U; i < n; i++) {
        crc ^= p[i];
        for (unsigned k = 0U; k < 8U; k++) { crc = (crc >> 1) ^ (0xEDB88320U & (uint32_t)(-(int32_t)(crc & 1U))); }
    }
    return ~crc;
}

/* ── launch ────────────────────────────────────────────────────────────────────────────────────────────────────────────────────── */

void np_sim_save_launch_from_env(np_sim_save_launch_t *out)
{
    const char *c = getenv("NP_SIM_CONTAINER");
    out->container = (c != NULL && c[0] != '\0');
    out->dir = getenv("NP_SIM_SAVE_DIR");
    out->retention = getenv("NP_SIM_SAVE_RETENTION");
    out->launch_id = getenv("NP_SIM_SAVE_ID");
}

/* "<n><unit>", unit s, m, h, d or w; n at least 1; no overflow. */
static bool parse_retention(const char *s, uint64_t *out)
{
    if (s == NULL || s[0] < '0' || s[0] > '9') { return false; }
    char *end = NULL;
    errno = 0;
    const unsigned long long n = strtoull(s, &end, 10);
    if (errno != 0 || end == s || n == 0ULL || end[0] == '\0' || end[1] != '\0') { return false; }
    uint64_t unit;
    switch (end[0]) {
    case 's': unit = 1U; break;
    case 'm': unit = 60U; break;
    case 'h': unit = 3600U; break;
    case 'd': unit = 86400U; break;
    case 'w': unit = 604800U; break;
    default: return false;
    }
    if (n > UINT64_MAX / unit / 1000U) { return false; }   /* the period is added to a Unix time in milliseconds */
    *out = (uint64_t)n * unit;
    return true;
}

static void decode_mount_path(char *s)
{
    /* /proc/self/mountinfo writes a space, tab, newline and backslash in a path as \040, \011, \012 and \134. */
    char *w = s;
    for (const char *r = s; *r != '\0'; ) {
        if (r[0] == '\\' && r[1] >= '0' && r[1] <= '3' && r[2] >= '0' && r[2] <= '7' && r[3] >= '0' && r[3] <= '7') {
            *w++ = (char)(((r[1] - '0') << 6) | ((r[2] - '0') << 3) | (r[3] - '0'));
            r += 4;
        } else {
            *w++ = *r++;
        }
    }
    *w = '\0';
}

bool np_sim_save_dir_is_mapped(const char *dir)
{
    char real[PATH_MAX];
    struct stat st;
    if (dir == NULL || realpath(dir, real) == NULL || stat(real, &st) != 0 || !S_ISDIR(st.st_mode)) { return false; }
    FILE *f = fopen("/proc/self/mountinfo", "r");
    if (f != NULL) {                                 /* Linux, which is what runs inside the container on every host */
        char line[8192];
        bool found = false;
        while (!found && fgets(line, sizeof line, f) != NULL) {
            char *save = NULL;
            char *tok = strtok_r(line, " ", &save);
            for (unsigned field = 1U; tok != NULL && field < 5U; field++) { tok = strtok_r(NULL, " ", &save); }
            if (tok == NULL) { continue; }
            decode_mount_path(tok);                  /* field 5: the mount point */
            found = (strcmp(tok, real) == 0);
        }
        (void)fclose(f);
        return found;
    }
    /* Elsewhere: a mount point is on a different device from its parent, or is the root itself. */
    char parent[PATH_MAX];
    struct stat ps;
    if (snprintf(parent, sizeof parent, "%s/..", real) >= (int)sizeof parent || stat(parent, &ps) != 0) { return false; }
    return st.st_dev != ps.st_dev || st.st_ino == ps.st_ino;
}

static bool valid_id(const char *id)
{
    const size_t n = (id != NULL) ? strlen(id) : 0U;
    if (n == 0U || n > NP_SIM_SAVE_ID_MAX) { return false; }
    for (size_t i = 0U; i < n; i++) {
        const char c = id[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) { return false; }
    }
    return true;
}

static void end_at_exit(void) { np_sim_save_end(); }
static np_sim_save_status_t default_stem(char *out);
static np_sim_save_status_t open_new(const char *stem);

np_sim_save_status_t np_sim_save_launch(const np_sim_save_launch_t *cfg)
{
    if (cfg == NULL) { return NP_SIM_SAVE_ERR_IO; }
    if (cfg->retention != NULL && !parse_retention(cfg->retention, &g.retention_s)) { return NP_SIM_SAVE_ERR_BAD_RETENTION; }
    g.container = cfg->container;
    g.dir[0] = '\0';
    const bool named = (cfg->dir != NULL && cfg->dir[0] != '\0');
    if (g.container) {
        /* (m): the location inside the container is fixed; a setting may only name that same place. */
        const char *fixed = (g_test_container_dir != NULL) ? g_test_container_dir : NP_SIM_CONTAINER_SAVE_DIR;
        if (named && strcmp(cfg->dir, fixed) != 0) { return NP_SIM_SAVE_ERR_FIXED_DIR; }
        (void)snprintf(g.dir, sizeof g.dir, "%s", fixed);
        g.mapped = np_sim_save_dir_is_mapped(g.dir);
        if (!g.mapped) { return NP_SIM_SAVE_ERR_UNMAPPED; }        /* (o): the twin does not continue */
    } else if (named) {
        if (snprintf(g.dir, sizeof g.dir, "%s", cfg->dir) >= (int)sizeof g.dir) { g.dir[0] = '\0'; return NP_SIM_SAVE_ERR_NO_DIR; }
    }
    if (cfg->launch_id != NULL) {
        const np_sim_save_status_t rc = np_sim_save_set_id(cfg->launch_id);
        if (rc != NP_SIM_SAVE_OK) { return rc; }
        g.launch_requested = true;
        /* (j): the file is made now, header only, so a directory that cannot take it is found at launch and not at the end; its records
         * come with each save and with the end of the session (np_sim_save_end, at a normal exit). */
        char stem[NP_SIM_SAVE_STEM_MAX + 1U];
        np_sim_save_status_t made = default_stem(stem);
        if (made == NP_SIM_SAVE_OK) { made = open_new(stem); }
        if (made != NP_SIM_SAVE_OK) { return made; }
        if (!g.atexit_set) { (void)atexit(end_at_exit); g.atexit_set = true; }
    }
    return NP_SIM_SAVE_OK;
}

np_sim_save_status_t np_sim_save_set_id(const char *id)
{
    if (!valid_id(id)) { return NP_SIM_SAVE_ERR_BAD_ID; }
    (void)snprintf(g.id, sizeof g.id, "%s", id);
    return NP_SIM_SAVE_OK;
}

/* ── writing ───────────────────────────────────────────────────────────────────────────────────────────────────────────────────── */

typedef struct { int fd; uint32_t crc; bool ok; } sink_t;

static void put(sink_t *s, const void *p, size_t n)
{
    if (!s->ok) { return; }
    const uint8_t *b = p;
    size_t done = 0U;
    while (done < n) {
        const ssize_t w = write(s->fd, b + done, n - done);
        if (w < 0 && errno == EINTR) { continue; }
        if (w <= 0) { s->ok = false; return; }
        done += (size_t)w;
    }
    s->crc = crc32_step(s->crc, b, n);
}

static bool put_block(void *ctx, uint32_t index, const uint8_t *data, uint32_t size)
{
    sink_t *s = ctx;
    uint8_t idx[4];
    put32(idx, index);
    put(s, idx, sizeof idx);
    put(s, data, size);
    return s->ok;
}

static const np_sim_store_t STORES[3] = { NP_SIM_STORE_CONFIG, NP_SIM_STORE_UHDR, NP_SIM_STORE_SHDR };

/* The blocks one partition gives a record.  A full save: every block its medium has had written, marked as starting from zeros, so the record
 * is whole by itself (part (n)); a partition with no medium gives none.  An increment: only what was programmed since the last full save,
 * marked as starting from zeros only when its medium was made since then (part (p)). */
static bool part_blocks(np_sim_store_t which, bool full, uint32_t *bs, uint32_t *bc, uint32_t *n, bool *fresh, np_sim_block_fn fn,
                        void *ctx)
{
    if (full) {
        *fresh = true;
        return np_sim_storage_written_blocks(which, bs, bc, n, fn, ctx);
    }
    return np_sim_storage_unsaved_blocks(which, bs, bc, n, fresh, fn, ctx);
}

/* Append one record, `seq` in its file, and set `at_ms` to its save time.  False, with the file as it was, when it does not land whole. */
static bool write_record(int fd, bool full, uint32_t seq, uint64_t *at_ms)
{
    uint32_t bs[3], bc[3], wr[3];
    bool fresh[3];
    uint64_t len = RECORD_MIN_LEN;
    for (unsigned i = 0U; i < 3U; i++) {
        if (!part_blocks(STORES[i], full, &bs[i], &bc[i], &wr[i], &fresh[i], NULL, NULL)) { return false; }
        len += 1U + 1U + 4U + 4U + 4U + (uint64_t)wr[i] * (4U + (uint64_t)bs[i]);
    }
    const uint64_t now = wall_ms();
    const off_t at = lseek(fd, 0, SEEK_END);
    sink_t s = { fd, 0U, true };
    uint8_t head[4 + 8 + 4 + 8 + 8 + 1];
    memcpy(head, RECORD_MAGIC, 4);
    put64(&head[4], len);
    put32(&head[12], seq);
    put64(&head[16], now);
    put64(&head[24], g.retention_s);
    head[32] = 3U;
    put(&s, head, sizeof head);
    for (unsigned i = 0U; i < 3U && s.ok; i++) {
        uint8_t part[14];
        part[0] = (uint8_t)i;
        part[1] = fresh[i] ? 1U : 0U;
        put32(&part[2], bs[i]);
        put32(&part[6], bc[i]);
        put32(&part[10], wr[i]);
        put(&s, part, sizeof part);
        uint32_t b2, c2, w2;
        bool f2;
        if (s.ok && !part_blocks(STORES[i], full, &b2, &c2, &w2, &f2, put_block, &s)) { s.ok = false; }
        if (s.ok && w2 != wr[i]) { s.ok = false; }      /* the partition changed between the count and the copy: never a short record */
    }
    uint8_t crc[4];
    put32(crc, s.crc);
    put(&s, crc, sizeof crc);
    if (!s.ok || fsync(fd) != 0) {
        /* A record that did not land whole is taken back off the file, so the next save appends where the last whole record ends. */
        if (at >= 0) { (void)ftruncate(fd, at); }
        return false;
    }
    *at_ms = now;                                       /* a copy a person asked to keep is on the disk before the save says so */
    return true;
}

/* ── names (parts (e), (q)) ────────────────────────────────────────────────────────────────────────────────────────────────────── */

static bool name_char(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
}

/* A name the person gave, without the extension: an ".npsim" at its end is taken as the extension (PROVISIONAL, UC-347). */
static np_sim_save_status_t given_stem(const char *given, char *out)
{
    size_t n = strlen(given);
    const size_t ext = sizeof NP_SIM_SAVE_EXT - 1U;
    if (n > ext && strcmp(&given[n - ext], NP_SIM_SAVE_EXT) == 0) { n -= ext; }
    if (n == 0U || n > NP_SIM_SAVE_STEM_MAX || given[0] == '.' || given[0] == '-') { return NP_SIM_SAVE_ERR_BAD_NAME; }
    for (size_t k = 0U; k < n; k++) {
        if (!name_char(given[k])) { return NP_SIM_SAVE_ERR_BAD_NAME; }
    }
    memcpy(out, given, n);
    out[n] = '\0';
    return NP_SIM_SAVE_OK;
}

/* The most digits a counter suffix is read with: every count of 19 digits, and the one after it, fits a uint64_t (UINT64_MAX has 20). */
#define COUNTER_READ_MAX 19U

/* The prior file's name counted up by one (part (q), the principal, 2026-12-12).  PROVISIONAL (UC-347): a counter suffix is a "-" and three or
 * more digits ending the name, and it keeps its width and grows past it (ABC-999, then ABC-1000); a name without one gains "-001".  A default
 * whose file is already in the save directory is refused like any name that is taken, never moved on to another count (part (i), as ruled
 * 2026-12-11), and the person gives another name. */
static np_sim_save_status_t counted_stem(const char *prior, char *out)
{
    const size_t n = strlen(prior);
    size_t k = n;
    while (k > 0U && prior[k - 1U] >= '0' && prior[k - 1U] <= '9') { k--; }
    size_t base = n;
    uint64_t count = 0U;
    int width = (int)NP_SIM_SAVE_COUNTER_DIGITS;
    if (n - k >= NP_SIM_SAVE_COUNTER_DIGITS && n - k <= COUNTER_READ_MAX && k > 0U && prior[k - 1U] == '-') {
        base = k - 1U;
        count = (uint64_t)strtoull(&prior[k], NULL, 10);
        width = (int)(n - k);
    }
    if (snprintf(out, NP_SIM_SAVE_STEM_MAX + 1U, "%.*s-%0*llu", (int)base, prior, width, (unsigned long long)(count + 1U)) >
        (int)NP_SIM_SAVE_STEM_MAX) {
        return NP_SIM_SAVE_ERR_BAD_NAME;                /* no room for the count: the person gives a name */
    }
    return NP_SIM_SAVE_OK;
}

/* The default for the next file a save starts: the prior file's name counted up (part (q)), or, with no prior file in this session, the id and
 * the save's time (part (e)). */
static np_sim_save_status_t default_stem(char *out)
{
    if (g.prior[0] != '\0') { return counted_stem(g.prior, out); }
    if (g.id[0] == '\0') { return NP_SIM_SAVE_ERR_NO_ID; }
    const uint64_t now = wall_ms();
    const time_t secs = (time_t)(now / 1000U);
    struct tm tm;
    if (gmtime_r(&secs, &tm) == NULL) { return NP_SIM_SAVE_ERR_IO; }
    char stamp[NP_SIM_SAVE_STAMP_LEN + 1U];
    if (snprintf(stamp, sizeof stamp, "%04d%02d%02dT%02d%02d%02d.%03uZ", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min,
                 tm.tm_sec, (unsigned)(now % 1000U)) != (int)NP_SIM_SAVE_STAMP_LEN) { return NP_SIM_SAVE_ERR_IO; }
    if (snprintf(out, NP_SIM_SAVE_STEM_MAX + 1U, "%s-%s", g.id, stamp) > (int)NP_SIM_SAVE_STEM_MAX) { return NP_SIM_SAVE_ERR_BAD_ID; }
    return NP_SIM_SAVE_OK;
}

/* ── files ─────────────────────────────────────────────────────────────────────────────────────────────────────────────────────── */

/* A new file, <stem>.npsim, made exclusively: whatever already has the name, it is never written over (part (i)).  Its header says whether it
 * holds full saves or an increment, and an increment names the full save it is measured from (part (p)). */
static np_sim_save_status_t create_file(const char *stem, bool increment, int *fd_out)
{
    if (g.dir[0] == '\0') { return NP_SIM_SAVE_ERR_NO_DIR; }
    char path[PATH_MAX];
    if (snprintf(path, sizeof path, "%s/%s%s", g.dir, stem, NP_SIM_SAVE_EXT) >= (int)sizeof path) { return NP_SIM_SAVE_ERR_IO; }
    const int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_APPEND | O_CLOEXEC, S_IRUSR | S_IWUSR);
    if (fd < 0) { return (errno == EEXIST) ? NP_SIM_SAVE_ERR_EXISTS : NP_SIM_SAVE_ERR_IO; }
    if (!g.session_set) {
        int r = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
        const bool got = (r >= 0) && read(r, g.session, sizeof g.session) == (ssize_t)sizeof g.session;
        if (r >= 0) { (void)close(r); }
        if (!got) { (void)close(fd); (void)unlink(path); return NP_SIM_SAVE_ERR_IO; }
        g.session_set = true;
    }
    uint8_t h[HEADER_LEN];
    memset(h, 0, sizeof h);
    memcpy(h, MAGIC, sizeof MAGIC);
    put32(&h[8], FORMAT_VERSION);
    put32(&h[12], HEADER_LEN);
    memcpy(&h[16], g.session, sizeof g.session);
    put64(&h[32], wall_ms());
    put64(&h[40], g.retention_s);
    if (increment) {
        h[48] = 1U;
        put32(&h[52], g.base_seq);                      /* 0 and 0 while no full save has landed: measured from the partitions as made */
        put64(&h[56], g.base_ms);
    }
    sink_t s = { fd, 0U, true };
    put(&s, h, sizeof h);
    if (!s.ok) { (void)close(fd); (void)unlink(path); return NP_SIM_SAVE_ERR_IO; }
    *fd_out = fd;
    return NP_SIM_SAVE_OK;
}

/* Close the open file for good: nothing in the twin writes to it again (parts (i), (k)). */
static void close_open(void)
{
    if (g.fd >= 0) { (void)close(g.fd); }
    g.fd = -1;
    g.open_name[0] = '\0';
    g.records = 0U;
}

/* A new file for full saves, which becomes the one the session has open.  The file it had open is closed only once the new one exists, so a
 * 'save as' whose name is taken changes nothing (part (k)). */
static np_sim_save_status_t open_new(const char *stem)
{
    int fd = -1;
    const np_sim_save_status_t rc = create_file(stem, false, &fd);
    if (rc != NP_SIM_SAVE_OK) { return rc; }
    close_open();
    g.fd = fd;
    (void)snprintf(g.prior, sizeof g.prior, "%s", stem);
    (void)snprintf(g.open_name, sizeof g.open_name, "%s%s", stem, NP_SIM_SAVE_EXT);
    return NP_SIM_SAVE_OK;
}

/* Everything so far, appended to the open file (parts (l), (n)).  Once it is on the disk it is what an increment is measured from (part (p)). */
static np_sim_save_status_t append_full(char *name)
{
    uint64_t at = 0U;
    if (!write_record(g.fd, true, g.records + 1U, &at)) { return NP_SIM_SAVE_ERR_IO; }
    g.records++;
    g.base_seq = g.records;
    g.base_ms = at;
    np_sim_storage_saved();                             /* only now: a full save that failed above moves nothing an increment counts from */
    if (name != NULL) { (void)snprintf(name, NP_SIM_SAVE_NAME_MAX + 1U, "%s", g.open_name); }
    return NP_SIM_SAVE_OK;
}

np_sim_save_status_t np_sim_save(np_sim_save_kind_t kind, const char *given, char *name)
{
    if (g.dir[0] == '\0') { return NP_SIM_SAVE_ERR_NO_DIR; }
    if (kind == NP_SIM_SAVE_KIND_SAVE && g.fd >= 0) {               /* (l): it appends, so there is no new file for a name to name */
        return (given != NULL) ? NP_SIM_SAVE_ERR_NAME_UNUSED : append_full(name);
    }
    char stem[NP_SIM_SAVE_STEM_MAX + 1U];
    np_sim_save_status_t rc = (given != NULL) ? given_stem(given, stem) : default_stem(stem);
    if (rc != NP_SIM_SAVE_OK) { return rc; }
    if (kind == NP_SIM_SAVE_KIND_INCREMENTAL) {                    /* (p): a file of its own, written once; the open file stays open */
        int fd = -1;
        rc = create_file(stem, true, &fd);
        if (rc != NP_SIM_SAVE_OK) { return rc; }
        uint64_t at = 0U;
        const bool ok = write_record(fd, false, 1U, &at);
        (void)close(fd);
        if (!ok) {                                                  /* an increment that did not land is no copy: nothing is left of it */
            char path[PATH_MAX];
            if (snprintf(path, sizeof path, "%s/%s%s", g.dir, stem, NP_SIM_SAVE_EXT) < (int)sizeof path) { (void)unlink(path); }
            return NP_SIM_SAVE_ERR_IO;
        }
        (void)snprintf(g.prior, sizeof g.prior, "%s", stem);
        if (name != NULL) { (void)snprintf(name, NP_SIM_SAVE_NAME_MAX + 1U, "%s%s", stem, NP_SIM_SAVE_EXT); }
        return NP_SIM_SAVE_OK;
    }
    rc = open_new(stem);                                            /* (k): a 'save as' closes the open file; (l): a first save starts one */
    if (rc != NP_SIM_SAVE_OK) { return rc; }
    return append_full(name);
}

void np_sim_save_end(void)
{
    if (g.launch_requested && g.fd >= 0) { (void)append_full(NULL); }   /* the run a person asked at launch to keep, as it ended */
    close_open();
}

void np_sim_save_info(np_sim_save_info_t *out)
{
    memset(out, 0, sizeof *out);
    out->container = g.container;
    out->mapped = g.mapped;
    out->dir_set = (g.dir[0] != '\0');
    out->id_set = (g.id[0] != '\0');
    out->launch_requested = g.launch_requested;
    out->open = (g.fd >= 0);
    out->retention_s = g.retention_s;
    out->open_records = g.records;
    (void)snprintf(out->open_name, sizeof out->open_name, "%s", g.open_name);
    char stem[NP_SIM_SAVE_STEM_MAX + 1U];
    if (g.prior[0] != '\0' && counted_stem(g.prior, stem) == NP_SIM_SAVE_OK) {
        (void)snprintf(out->next_name, sizeof out->next_name, "%s%s", stem, NP_SIM_SAVE_EXT);
    }
}

/* ── listing and deleting ──────────────────────────────────────────────────────────────────────────────────────────────────────── */

/* Read a file's header and walk its records: whether it is the twin's own, and its last save.  A record cut short ends the walk. */
static bool read_copy(const char *path, np_sim_saved_copy_t *c)
{
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) { return false; }
    struct stat st;
    uint8_t h[HEADER_LEN];
    bool ours = fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && pread(fd, h, sizeof h, 0) == (ssize_t)sizeof h &&
                memcmp(h, MAGIC, sizeof MAGIC) == 0 && get32(&h[8]) == FORMAT_VERSION && get32(&h[12]) == HEADER_LEN;
    if (ours) {
        c->bytes = (uint64_t)st.st_size;
        c->incremental = (h[48] == 1U);
        c->saved_unix_ms = get64(&h[32]);
        c->retention_s = get64(&h[40]);
        c->records = 0U;
        uint64_t off = HEADER_LEN;
        uint8_t r[12 + 4 + 8 + 8];
        while (off + sizeof r <= (uint64_t)st.st_size && pread(fd, r, sizeof r, (off_t)off) == (ssize_t)sizeof r &&
               memcmp(r, RECORD_MAGIC, 4) == 0) {
            const uint64_t len = get64(&r[4]);
            if (len < RECORD_MIN_LEN || len > (uint64_t)st.st_size - off - 12U) { break; }   /* cut short: the file ends before it */
            c->records++;
            c->saved_unix_ms = get64(&r[16]);
            c->retention_s = get64(&r[24]);
            off += 12U + len;
        }
    }
    (void)close(fd);
    return ours;
}

static bool expired(const np_sim_saved_copy_t *c, uint64_t now)
{
    return now >= c->saved_unix_ms && (now - c->saved_unix_ms) / 1000U >= c->retention_s;
}

static int by_name(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }

unsigned np_sim_save_list(np_sim_saved_copy_t *out, unsigned max)
{
    free(g_listed);
    g_listed = NULL;
    g_listed_n = 0U;
    if (g.dir[0] == '\0') { return 0U; }
    DIR *d = opendir(g.dir);
    if (d == NULL) { return 0U; }
    unsigned cap = 0U;
    const struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') { continue; }
        char path[PATH_MAX];
        np_sim_saved_copy_t c;
        memset(&c, 0, sizeof c);
        if (snprintf(path, sizeof path, "%s/%s", g.dir, e->d_name) >= (int)sizeof path || strlen(e->d_name) > NP_SIM_SAVE_NAME_MAX ||
            !read_copy(path, &c)) { continue; }      /* recognised by its header, never by its name or extension (R2) */
        if (g_listed_n == cap) {
            const unsigned ncap = (cap == 0U) ? 16U : cap * 2U;
            void *p = realloc(g_listed, (size_t)ncap * sizeof *g_listed);
            if (p == NULL) { break; }
            g_listed = p;
            cap = ncap;
        }
        (void)snprintf(g_listed[g_listed_n], sizeof g_listed[0], "%s", e->d_name);
        g_listed_n++;
    }
    (void)closedir(d);
    if (g_listed_n > 1U) { qsort(g_listed, g_listed_n, sizeof g_listed[0], by_name); }
    const uint64_t now = wall_ms();
    for (unsigned i = 0U; i < g_listed_n && i < max && out != NULL; i++) {
        char path[PATH_MAX];
        memset(&out[i], 0, sizeof out[i]);
        const int w = snprintf(path, sizeof path, "%s/%s", g.dir, g_listed[i]);
        if (w < 0 || (size_t)w >= sizeof path) { continue; }   /* cannot happen: the scan skipped a name too long for a path */
        (void)snprintf(out[i].name, sizeof out[i].name, "%s", g_listed[i]);
        if (read_copy(path, &out[i])) { out[i].expired = expired(&out[i], now); }
    }
    return g_listed_n;
}

np_sim_save_status_t np_sim_save_delete(unsigned index)
{
    if (index >= g_listed_n || g_listed == NULL || g_listed[index][0] == '\0') { return NP_SIM_SAVE_ERR_NOT_LISTED; }
    char path[PATH_MAX];
    if (snprintf(path, sizeof path, "%s/%s", g.dir, g_listed[index]) >= (int)sizeof path) { return NP_SIM_SAVE_ERR_IO; }
    np_sim_saved_copy_t c;
    memset(&c, 0, sizeof c);
    if (!read_copy(path, &c)) { return NP_SIM_SAVE_ERR_NOT_OURS; }          /* checked again: it may have changed since the listing */
    if (g.fd >= 0 && strcmp(g_listed[index], g.open_name) == 0) { return NP_SIM_SAVE_ERR_OPEN; }   /* the file this session writes to */
    if (!expired(&c, wall_ms())) { return NP_SIM_SAVE_ERR_NOT_EXPIRED; }    /* (f): never before its period has ended */
    if (unlink(path) != 0) { return NP_SIM_SAVE_ERR_IO; }
    g_listed[index][0] = '\0';           /* gone from the listing; the others keep their places, so an index never comes to name another copy */
    return NP_SIM_SAVE_OK;
}
