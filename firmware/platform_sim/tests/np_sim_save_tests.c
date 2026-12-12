/*
 * NeurOne Firmware-in-the-Loop Simulator — saved copies of a run (NP-SIM-FW-001 §37, OI-SIMFW-05, REQ-SIMFW-21 (c) to (o))
 *
 * HOST TEST CODE ONLY.  Each scenario runs in a forked child: the save state, like the partitions', lives for one process, as it does in the
 * twin.  A save directory is a fresh directory made for the scenario; the host's wall clock is replaced by a fixed one where a name or an
 * expiry depends on it.  The partitions are given something to hold through the log backend the hub's own logger writes through
 * (np_log_backend.h), so a saved record has blocks in it.
 *
 * What these tests are, and are not: they show the twin's saved-copy rules as built; a pass is NOT verification evidence of the device
 * (REQ-SIMFW-06).  The rules the principal ruled on 2026-12-11 are decisions without a derivation (UC-345 to UC-348); the two np_sim_save.h
 * still marks PROVISIONAL are the build's choices.
 */
#include "np_sim_bus.h"
#include "np_sim_pbm_harness.h"
#include "np_sim_save.h"
#include "np_sim_storage.h"
#include "np_sim_test_util.h"

#include "np_log_backend.h"

#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int g_failures;

static void check(int cond, const char *name)
{
    if (cond) { printf("PASS: %s\n", name); }
    else      { printf("FAIL: %s\n", name); g_failures++; }
}

static void in_child(void (*scenario)(void))
{
    fflush(stdout);
    const pid_t pid = fork();
    if (pid == 0) {
        g_failures = 0;
        np_sim_set_sink(capture);
        scenario();
        fflush(stdout);
        _exit(g_failures == 0 ? 0 : 1);   /* _exit: a scenario that wants the at-exit save calls exit() itself */
    }
    int st = 0;
    (void)waitpid(pid, &st, 0);
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) { g_failures++; printf("FAIL: scenario child did not finish cleanly\n"); }
}

/* ── helpers ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────── */

static uint64_t g_now = 1765458110123ULL;   /* 2025-12-11T13:01:50.123Z */
static uint64_t fake_now(void) { return g_now; }

static char g_dir[PATH_MAX];
#define PATH_CAP (PATH_MAX + NP_SIM_SAVE_NAME_MAX + 2U)   /* the directory, a slash and a file name */

static void make_dir(void)
{
    (void)snprintf(g_dir, sizeof g_dir, "/tmp/np_sim_save_XXXXXX");
    if (mkdtemp(g_dir) == NULL) { printf("FAIL: no scratch directory\n"); _exit(1); }
}

static unsigned files_in_dir(void)
{
    unsigned n = 0U;
    DIR *d = opendir(g_dir);
    if (d == NULL) { return 0U; }
    for (const struct dirent *e; (e = readdir(d)) != NULL; ) { if (e->d_name[0] != '.') { n++; } }
    (void)closedir(d);
    return n;
}

static bool launch_local(const char *retention, const char *launch_id)
{
    np_sim_save_launch_t cfg = { false, g_dir, retention, launch_id };
    return np_sim_save_launch(&cfg) == NP_SIM_SAVE_OK;
}

/* Give the SHDR and UHDR partitions something to hold, through the logger's own backend. */
static void log_bytes(unsigned n, uint8_t fill)
{
    static uint8_t buf[4096];
    memset(buf, fill, sizeof buf);
    (void)np_log_hal_part_open(NP_LOG_PART_SHDR, 0U);
    (void)np_log_hal_part_open(NP_LOG_PART_UHDR, (uint64_t)fill);
    for (unsigned k = 0U; k < n; k++) {
        (void)np_log_hal_part_append(NP_LOG_PART_SHDR, buf, sizeof buf);
        (void)np_log_hal_part_append(NP_LOG_PART_UHDR, buf, sizeof buf);
    }
    (void)np_log_hal_part_sync(NP_LOG_PART_SHDR);
    (void)np_log_hal_part_sync(NP_LOG_PART_UHDR);
    (void)np_log_hal_part_close(NP_LOG_PART_UHDR);
}

static long file_size(const char *name)
{
    char path[PATH_CAP];
    struct stat st;
    (void)snprintf(path, sizeof path, "%s/%s", g_dir, name);
    return (stat(path, &st) == 0) ? (long)st.st_size : -1L;
}

static size_t read_file(const char *name, uint8_t *buf, size_t cap)
{
    char path[PATH_CAP];
    (void)snprintf(path, sizeof path, "%s/%s", g_dir, name);
    const int fd = open(path, O_RDONLY);
    if (fd < 0) { return 0U; }
    size_t got = 0U;
    for (ssize_t r; got < cap && (r = read(fd, buf + got, cap - got)) > 0; ) { got += (size_t)r; }
    (void)close(fd);
    return got;
}

static uint32_t le32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint64_t le64(const uint8_t *p) { return (uint64_t)le32(p) | (uint64_t)le32(p + 4) << 32; }

static uint32_t crc32_ieee(const uint8_t *p, size_t n)
{
    uint32_t c = 0xFFFFFFFFU;
    for (size_t i = 0U; i < n; i++) {
        c ^= p[i];
        for (int k = 0; k < 8; k++) { c = (c & 1U) ? (c >> 1) ^ 0xEDB88320U : c >> 1; }
    }
    return ~c;
}

static char g_name[NP_SIM_SAVE_NAME_MAX + 1U];

static np_sim_save_status_t save(bool as)
{
    return np_sim_save(as, g_name);
}

/* One partition's blocks in a saved record, walked beside the partition's own: index and bytes must match, in order. */
typedef struct { const uint8_t *rec; size_t at; uint32_t bs; bool same; uint32_t seen; } cmp_t;

static bool cmp_block(void *ctx, uint32_t index, const uint8_t *data, uint32_t size)
{
    cmp_t *c = ctx;
    const uint8_t *e = &c->rec[c->at];
    c->same = c->same && size == c->bs && le32(e) == index && memcmp(e + 4, data, size) == 0;
    c->at += 4U + size;
    c->seen++;
    return true;
}

/* ── (c): no request, no file ─────────────────────────────────────────────────────────────────────────────────────────────────── */

static void run_unasked_and_exit(void)
{
    (void)launch_local(NULL, NULL);
    log_bytes(4U, 0x5AU);
    exit(0);                                   /* a normal exit, with every at-exit handler */
}

/* @verifies REQ-SIMFW-21#c */
static void test_a_run_nobody_asked_to_save_leaves_nothing_in_the_save_directory(void)
{
    make_dir();
    const pid_t pid = fork();
    if (pid == 0) { run_unasked_and_exit(); }
    int st = 0;
    (void)waitpid(pid, &st, 0);
    check(WIFEXITED(st) && WEXITSTATUS(st) == 0, "a run with a save directory and no save asked for ran and exited normally");
    check(files_in_dir() == 0U, "and left nothing in the save directory");
}

/* @verifies REQ-SIMFW-21#c */
static void test_a_saved_record_holds_every_block_the_partitions_have_had_written(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    check(launch_local(NULL, NULL) && np_sim_save_set_id("bench") == NP_SIM_SAVE_OK, "a local run with a save directory and an id");
    log_bytes(6U, 0xA5U);
    check(save(false) == NP_SIM_SAVE_OK, "a save is made when asked for");
    static uint8_t file[32U * 1024U * 1024U];
    const size_t n = read_file(g_name, file, sizeof file);
    check(n > 64U && memcmp(file, "NPSIMSAV", 8) == 0 && le32(&file[8]) == 1U && le32(&file[12]) == 64U,
          "the file starts with the twin's own header, format 1");
    check(le64(&file[32]) == g_now && le64(&file[40]) == NP_SIM_SAVE_DEFAULT_RETENTION_S, "the header holds when it was made and its period");
    const uint8_t *r = &file[64];
    const uint64_t len = le64(&r[4]);
    check(memcmp(r, "NPSR", 4) == 0 && 64U + 12U + len == n, "one record follows, exactly as long as it says");
    check(le32(&r[12U + len - 4U]) == crc32_ieee(r, (size_t)(12U + len - 4U)), "its CRC-32 checks over the whole record");
    check(le32(&r[12]) == 1U && le64(&r[16]) == g_now && r[32] == 3U, "it is the first record, stamped with the save's time, over three partitions");
    size_t at = 33U;
    bool same = true;
    uint32_t seen = 0U;
    for (unsigned p = 0U; p < 3U && same; p++) {
        const np_sim_store_t which = (p == 0U) ? NP_SIM_STORE_CONFIG : (p == 1U) ? NP_SIM_STORE_UHDR : NP_SIM_STORE_SHDR;
        cmp_t c = { r, at + 14U, le32(&r[at + 2U]), true, 0U };
        const uint32_t written = le32(&r[at + 10U]);
        uint32_t bs = 0U, bc = 0U, w = 0U;
        /* The run's first save: each partition that is up (the log partitions; Config is not brought up here) is marked new. */
        same = (r[at] == p) && r[at + 1U] == (p == 0U ? 0U : 1U) &&
               np_sim_storage_written_blocks(which, &bs, &bc, &w, cmp_block, &c) && c.same && c.seen == written && w == written &&
               le32(&r[at + 6U]) == bc;
        at = c.at;
        seen += written;
    }
    check(same && seen > 0U && at + 4U == 12U + len,
          "each partition's written blocks are in it, index and bytes as the partition holds them, and nothing else");
}

/* ── (e): the name ────────────────────────────────────────────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-SIMFW-21#e */
static void test_the_default_name_is_the_pseudonymous_id_and_the_time_and_never_the_login(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)setenv("USER", "loginname", 1);
    (void)setenv("LOGNAME", "loginname", 1);
    check(launch_local(NULL, NULL), "a local run with a save directory");
    check(save(false) == NP_SIM_SAVE_ERR_NO_ID && files_in_dir() == 0U, "a save before an id is picked is refused: nothing falls back to the login");
    check(np_sim_save_set_id("bench-7") == NP_SIM_SAVE_OK && save(false) == NP_SIM_SAVE_OK, "the person picks an id and saves");
    check(strcmp(g_name, "bench-7-20251211T130150.123Z.npsim") == 0, "the name is the id, then the save's time in UTC to the millisecond");
    check(strstr(g_name, "loginname") == NULL, "and holds nothing of the login");
    const char *bad[] = { "", "a/b", "../up", "with space", "dot.ted", "caf\xc3\xa9", "semi;colon" };
    bool refused = true;
    for (unsigned k = 0U; k < sizeof bad / sizeof bad[0]; k++) { refused = refused && np_sim_save_set_id(bad[k]) == NP_SIM_SAVE_ERR_BAD_ID; }
    check(refused, "an id with a path separator, a dot, a space or any character but A-Z a-z 0-9 _ - is refused");
    char longest[NP_SIM_SAVE_ID_MAX + 2U];
    memset(longest, 'x', sizeof longest);
    longest[NP_SIM_SAVE_ID_MAX + 1U] = '\0';
    check(np_sim_save_set_id(longest) == NP_SIM_SAVE_ERR_BAD_ID, "an id one character longer than a file name has room for is refused");
    longest[NP_SIM_SAVE_ID_MAX] = '\0';
    g_now += 1000U;
    check(np_sim_save_set_id(longest) == NP_SIM_SAVE_OK && save(true) == NP_SIM_SAVE_OK && strlen(g_name) == NP_SIM_SAVE_NAME_MAX,
          "the longest id makes a name of exactly 255 bytes, which the file system takes");
}

/* ── (f): the period ──────────────────────────────────────────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-SIMFW-21#f */
static void test_a_copy_records_one_week_by_default_or_the_period_the_person_configures(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    np_sim_save_info_t i;
    check(launch_local(NULL, NULL), "a launch with no period configured");
    np_sim_save_info(&i);
    check(i.retention_s == 7U * 24U * 3600U, "the period is one week");
    check(launch_local("3d", NULL), "a launch with a period of three days");
    np_sim_save_info(&i);
    check(i.retention_s == 3U * 24U * 3600U, "the period is three days");
    const char *bad[] = { "0d", "3x", "d", "-1d", "1.5d", "3dd", "", " 3d", "99999999999999999999w" };
    bool refused = true;
    for (unsigned k = 0U; k < sizeof bad / sizeof bad[0]; k++) {
        np_sim_save_launch_t cfg = { false, g_dir, bad[k], NULL };
        refused = refused && np_sim_save_launch(&cfg) == NP_SIM_SAVE_ERR_BAD_RETENTION;
    }
    np_sim_save_info(&i);
    check(refused && i.retention_s == 3U * 24U * 3600U, "a period that is not a whole number of s, m, h, d or w is refused, and the one in force stays");
    check(np_sim_save_set_id("p") == NP_SIM_SAVE_OK && save(false) == NP_SIM_SAVE_OK, "a save under it");
    uint8_t head[64];
    check(read_file(g_name, head, sizeof head) == sizeof head && le64(&head[40]) == 3U * 24U * 3600U, "the copy records the period it was saved under");
}

/* A copy saved and closed: what a session that has ended leaves, with g_now its save time. */
static void one_closed_copy(const char *retention)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(retention, NULL);
    (void)np_sim_save_set_id("kept");
    log_bytes(2U, 0x11U);
    (void)save(false);
    np_sim_save_end();
}

/* @verifies REQ-SIMFW-21#f */
static void test_a_copy_inside_its_period_is_not_expired_and_is_never_deleted(void)
{
    one_closed_copy("1h");
    const uint64_t saved = g_now;
    g_now = saved + 3599U * 1000U;
    np_sim_saved_copy_t c[4];
    check(np_sim_save_list(c, 4U) == 1U && !c[0].expired && c[0].retention_s == 3600U, "a minute before its hour ends, the copy is listed and not expired");
    check(np_sim_save_delete(0U) == NP_SIM_SAVE_ERR_NOT_EXPIRED && files_in_dir() == 1U, "a delete is refused, and the copy is still there");
}

/* ── (g): the expired list, and the offer ─────────────────────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-SIMFW-21#g */
static void test_an_expired_copy_is_listed_as_expired_and_deleted_only_when_asked(void)
{
    one_closed_copy(NULL);
    g_now += 7U * 24U * 3600U * 1000U;
    np_simh_saved_list();
    check(count("\"ev\":\"saved_copy\"") == 1 && count2("\"ev\":\"saved_copy\"", "\"expired\":true") == 1, "a week on, the copy is listed as expired");
    check(count2("\"ev\":\"saved_list\"", "\"offer\":true") == 1, "and offered for deletion");
    check(files_in_dir() == 1U, "listing it deleted nothing");
    char line[] = "saved_delete 0";
    np_simh_line(line);
    check(strstr(last_with("\"ev\":\"saved_delete\""), "\"code\":0") != NULL && files_in_dir() == 0U, "when the person asks, it is deleted");
    char again[] = "saved_delete 0";
    np_simh_line(again);
    check(strstr(last_with("\"ev\":\"saved_delete\""), "\"code\":10") != NULL, "a second delete of the same entry finds nothing listed");
}

/* @verifies REQ-SIMFW-21#g */
static void test_the_list_knows_the_twins_copies_by_their_header_not_their_name(void)
{
    one_closed_copy(NULL);
    char from[PATH_CAP], to[PATH_CAP];
    (void)snprintf(from, sizeof from, "%s/%s", g_dir, g_name);
    (void)snprintf(to, sizeof to, "%s/renamed.txt", g_dir);
    check(rename(from, to) == 0, "the person renames a copy");
    (void)snprintf(from, sizeof from, "%s/notes.npsim", g_dir);
    FILE *f = fopen(from, "w");
    if (f != NULL) { (void)fputs("not the twin's\n", f); (void)fclose(f); }
    g_now += 8U * 24U * 3600U * 1000U;
    np_sim_saved_copy_t c[4];
    check(np_sim_save_list(c, 4U) == 1U && strcmp(c[0].name, "renamed.txt") == 0 && c[0].expired,
          "the renamed copy is listed by its header; a file with the twin's extension and not its header is not");
    f = fopen(to, "w");
    if (f != NULL) { (void)fputs("replaced since the listing\n", f); (void)fclose(f); }
    check(np_sim_save_delete(0U) == NP_SIM_SAVE_ERR_NOT_OURS, "a listed file that is no longer the twin's is not deleted");
    check(files_in_dir() == 2U, "both files are still there");
}

/* @verifies REQ-SIMFW-21#g */
static void test_the_file_this_session_has_open_is_never_deleted(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local("1s", NULL);
    (void)np_sim_save_set_id("open");
    check(save(false) == NP_SIM_SAVE_OK, "a save leaves this session's file open");
    g_now += 10U * 1000U;
    np_sim_saved_copy_t c[2];
    check(np_sim_save_list(c, 2U) == 1U && c[0].expired, "its period has ended");
    check(np_sim_save_delete(0U) == NP_SIM_SAVE_ERR_OPEN && files_in_dir() == 1U, "but a delete of the file still open is refused");
}

/* ── (i), (k), (l): save and save as ──────────────────────────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-SIMFW-21#i */
static void test_a_save_never_writes_over_a_file_that_has_the_name(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    char path[PATH_CAP];
    (void)snprintf(path, sizeof path, "%s/bench-20251211T130150.123Z.npsim", g_dir);
    FILE *f = fopen(path, "w");
    if (f != NULL) { (void)fputs("someone else's file\n", f); (void)fclose(f); }
    (void)np_sim_save_set_id("bench");
    check(save(false) == NP_SIM_SAVE_ERR_EXISTS, "a save whose name is taken is refused");
    uint8_t buf[64];
    const size_t n = read_file("bench-20251211T130150.123Z.npsim", buf, sizeof buf);
    check(n == 20U && memcmp(buf, "someone else's file\n", 20) == 0 && files_in_dir() == 1U, "the file that has the name is as it was, and no other is made");
}

/* @verifies REQ-SIMFW-21#l */
static void test_save_appends_to_the_open_file_and_makes_no_second_file(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(2U, 0x21U);
    check(save(false) == NP_SIM_SAVE_OK, "a first save starts a file");
    char first[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(first, sizeof first, "%s", g_name);
    static uint8_t before[8U * 1024U * 1024U], after[8U * 1024U * 1024U];
    const size_t n0 = read_file(first, before, sizeof before);
    log_bytes(3U, 0x22U);
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK && strcmp(g_name, first) == 0, "a second save writes the same file");
    const size_t n1 = read_file(first, after, sizeof after);
    np_sim_save_info_t i;
    np_sim_save_info(&i);
    check(files_in_dir() == 1U && n1 > n0 && memcmp(before, after, n0) == 0 && i.open_records == 2U,
          "it appended a second record after the first, which is unchanged, and made no second file");
}

/* @verifies REQ-SIMFW-21#k,i */
static void test_save_as_closes_the_open_file_for_good_and_starts_another(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(2U, 0x31U);
    (void)save(false);
    char first[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(first, sizeof first, "%s", g_name);
    static uint8_t before[8U * 1024U * 1024U], after[8U * 1024U * 1024U];
    const size_t n0 = read_file(first, before, sizeof before);
    g_now += 1000U;
    check(save(true) == NP_SIM_SAVE_OK && strcmp(g_name, first) != 0 && files_in_dir() == 2U, "a save as makes a second file");
    char second[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(second, sizeof second, "%s", g_name);
    const long s0 = file_size(second);
    log_bytes(3U, 0x32U);
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK && strcmp(g_name, second) == 0 && file_size(second) > s0, "the next save goes to the new file");
    const size_t n1 = read_file(first, after, sizeof after);
    check(n1 == n0 && memcmp(before, after, n0) == 0, "and the file the save as closed is never written again");
}

/* ── (n): what each save holds ───────────────────────────────────────────────────────────────────────────────────────────────── */

static const np_sim_store_t STORE_OF[3] = { NP_SIM_STORE_CONFIG, NP_SIM_STORE_UHDR, NP_SIM_STORE_SHDR };

/* A partition rebuilt from saved records as a reader would rebuild it: each record applied in order, a block's latest bytes winning, and a
 * record that marks the partition new starting it again from nothing.  The bytes stay in the file buffers they were read into. */
#define REPLAY_MAX 4096U
typedef struct { uint32_t n; uint32_t bs; uint32_t index[REPLAY_MAX]; const uint8_t *data[REPLAY_MAX]; } replay_t;
static replay_t g_replay[3];

static bool replay_put(replay_t *p, uint32_t index, const uint8_t *data)
{
    for (uint32_t k = 0U; k < p->n; k++) { if (p->index[k] == index) { p->data[k] = data; return true; } }
    if (p->n == REPLAY_MAX) { return false; }
    p->index[p->n] = index;
    p->data[p->n] = data;
    p->n++;
    return true;
}

/* Apply every record of one file, in order; each record's block count (all partitions) goes to blocks[], up to max.  The records walked, or
 * -1 when the file is not records end to end with every CRC checking. */
static int replay_file(const uint8_t *file, size_t n, uint32_t *blocks, unsigned max)
{
    size_t off = 64U;
    int records = 0;
    while (off < n) {
        const uint8_t *r = &file[off];
        if (off + 12U > n || memcmp(r, "NPSR", 4) != 0) { return -1; }
        const uint64_t len = le64(&r[4]);
        if (len < 4U || len > n - off - 12U || le32(&r[12U + len - 4U]) != crc32_ieee(r, (size_t)(12U + len - 4U)) || r[32] != 3U) {
            return -1;
        }
        size_t at = 33U;
        uint32_t total = 0U;
        for (unsigned p = 0U; p < 3U; p++) {
            if (r[at] != p) { return -1; }
            const uint32_t bs = le32(&r[at + 2U]);
            const uint32_t count = le32(&r[at + 10U]);
            if (r[at + 1U] != 0U) { g_replay[p].n = 0U; }
            if (bs != 0U) { g_replay[p].bs = bs; }
            at += 14U;
            for (uint32_t k = 0U; k < count; k++) {
                if (!replay_put(&g_replay[p], le32(&r[at]), &r[at + 4U])) { return -1; }
                at += 4U + bs;
            }
            total += count;
        }
        if (at + 4U != 12U + len) { return -1; }
        if (blocks != NULL && (unsigned)records < max) { blocks[records] = total; }
        records++;
        off += 12U + (size_t)len;
    }
    return records;
}

typedef struct { const replay_t *p; bool same; uint32_t seen; } match_t;

static bool match_block(void *ctx, uint32_t index, const uint8_t *data, uint32_t size)
{
    match_t *m = ctx;
    bool found = false;
    for (uint32_t k = 0U; k < m->p->n && !found; k++) {
        if (m->p->index[k] == index) {
            found = true;
            m->same = m->same && size == m->p->bs && memcmp(m->p->data[k], data, size) == 0;
        }
    }
    m->same = m->same && found;
    m->seen++;
    return true;
}

/* Every block each partition holds is in the rebuilt partition with the same bytes, and the rebuilt partition holds nothing else. */
static bool replay_matches_partitions(void)
{
    for (unsigned p = 0U; p < 3U; p++) {
        match_t m = { &g_replay[p], true, 0U };
        uint32_t bs = 0U, bc = 0U, w = 0U;
        if (!np_sim_storage_written_blocks(STORE_OF[p], &bs, &bc, &w, match_block, &m) || !m.same || m.seen != g_replay[p].n) { return false; }
    }
    return true;
}

static uint32_t count_blocks(bool unsaved)
{
    uint32_t total = 0U;
    for (unsigned p = 0U; p < 3U; p++) {
        uint32_t bs = 0U, bc = 0U, k = 0U;
        bool fresh = false;
        if (unsaved) { (void)np_sim_storage_unsaved_blocks(STORE_OF[p], &bs, &bc, &k, &fresh, NULL, NULL); }
        else         { (void)np_sim_storage_written_blocks(STORE_OF[p], &bs, &bc, &k, NULL, NULL); }
        total += k;
    }
    return total;
}

/* @verifies REQ-SIMFW-21#n */
static void test_each_save_appends_only_what_was_programmed_since_the_last_save(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(2U, 0x51U);
    const uint32_t first = count_blocks(true);
    check(save(false) == NP_SIM_SAVE_OK && count_blocks(true) == 0U, "a first save leaves nothing programmed and unsaved");
    log_bytes(3U, 0x52U);
    const uint32_t second = count_blocks(true);
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK, "a second save appends to the file");
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK, "and a third, with nothing programmed since, appends too");
    static uint8_t file[8U * 1024U * 1024U];
    const size_t n = read_file(g_name, file, sizeof file);
    memset(g_replay, 0, sizeof g_replay);
    uint32_t blocks[4] = { 0U, 0U, 0U, 0U };
    check(replay_file(file, n, blocks, 4U) == 3 && blocks[0] == first && blocks[1] == second && blocks[2] == 0U,
          "each record holds the blocks programmed since the save before it, and the third holds none");
    check(second > 0U && second < count_blocks(false), "so the second record is not the whole run again");
    check(replay_matches_partitions(), "and the records applied in order give every block each partition holds, and nothing else");
}

/* @verifies REQ-SIMFW-21#n,k */
static void test_save_as_starts_its_file_with_only_what_came_after_the_last_save_and_loses_nothing(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(2U, 0x61U);
    (void)save(false);
    char first[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(first, sizeof first, "%s", g_name);
    log_bytes(3U, 0x62U);
    const uint32_t since = count_blocks(true);
    g_now += 1000U;
    check(save(true) == NP_SIM_SAVE_OK && strcmp(g_name, first) != 0, "a save as starts a second file");
    log_bytes(1U, 0x63U);
    const uint32_t later = count_blocks(true);
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK, "and the next save appends to it");
    static uint8_t f1[8U * 1024U * 1024U], f2[8U * 1024U * 1024U];
    const size_t n1 = read_file(first, f1, sizeof f1);
    const size_t n2 = read_file(g_name, f2, sizeof f2);
    memset(g_replay, 0, sizeof g_replay);
    uint32_t b1[2] = { 0U, 0U }, b2[2] = { 0U, 0U };
    const int r1 = replay_file(f1, n1, b1, 2U);
    const int r2 = replay_file(f2, n2, b2, 2U);
    check(r1 == 1 && r2 == 2 && b2[0] == since && b2[1] == later && since > 0U && since < count_blocks(false),
          "the save as file's first record holds only what was programmed after the last save, not the whole run");
    check(replay_matches_partitions(), "and the two files, read in order, hold every block each partition holds and nothing else");
}

/* @verifies REQ-SIMFW-21#n */
static void test_a_save_that_fails_leaves_its_blocks_to_the_next(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(2U, 0x71U);
    (void)save(false);
    const long before = file_size(g_name);
    log_bytes(3U, 0x72U);
    const uint32_t pending = count_blocks(true);
    /* The host refuses to let the file grow: a file-size limit just above it (the record cannot fit), its signal ignored. */
    (void)signal(SIGXFSZ, SIG_IGN);
    struct rlimit was;
    const bool got = getrlimit(RLIMIT_FSIZE, &was) == 0;
    struct rlimit cap = { (rlim_t)before + 16U, got ? was.rlim_max : RLIM_INFINITY };
    const bool capped = got && setrlimit(RLIMIT_FSIZE, &cap) == 0;
    g_now += 1000U;
    const np_sim_save_status_t rc = save(false);
    if (got) { (void)setrlimit(RLIMIT_FSIZE, &was); }
    check(capped && rc == NP_SIM_SAVE_ERR_IO && file_size(g_name) == before, "a save the host cannot write fails, and the file is as it was");
    check(pending > 0U && count_blocks(true) == pending, "every block it was to hold is still waiting for a save");
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK, "the next save succeeds");
    static uint8_t file[8U * 1024U * 1024U];
    const size_t n = read_file(g_name, file, sizeof file);
    memset(g_replay, 0, sizeof g_replay);
    uint32_t blocks[2] = { 0U, 0U };
    check(replay_file(file, n, blocks, 2U) == 2 && blocks[1] == pending && replay_matches_partitions(),
          "and holds what the failed one would have, so nothing programmed is lost");
}

/* @verifies REQ-SIMFW-21#n */
static void test_a_partition_made_again_since_the_last_save_is_marked_so_nothing_saved_before_applies(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(1U, 0x81U);
    check(np_sim_storage_up() == NP_HUB_OK && save(false) == NP_SIM_SAVE_OK, "a first save with all three partitions up");
    check(np_sim_storage_up() == NP_HUB_OK, "the Config partition brought up again in the same run (gatt_init, then hub_boot): a new medium");
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK, "a second save");
    static uint8_t file[8U * 1024U * 1024U];
    const size_t n = read_file(g_name, file, sizeof file);
    const uint8_t *r1 = &file[64];
    const uint8_t *r2 = (n > 64U + 12U) ? &file[64U + 12U + (size_t)le64(&r1[4])] : r1;
    /* Config is the first partition of a record (33 bytes in); UHDR and SHDR follow it, after Config's blocks. */
    check(r1[33] == 0U && r1[34] == 1U && r2[33] == 0U && r2[34] == 1U,
          "the first record marks Config new, and so does the second, since its medium was made again after the first save");
    size_t at = 33U + 14U + (size_t)le32(&r2[33U + 10U]) * (4U + le32(&r2[33U + 2U]));
    const bool logs_kept = r2[at] == 1U && r2[at + 1U] == 0U;
    at += 14U + (size_t)le32(&r2[at + 10U]) * (4U + le32(&r2[at + 2U]));
    check(logs_kept && r2[at] == 2U && r2[at + 1U] == 0U, "the log partitions, whose media were not made again, are not marked new");
    memset(g_replay, 0, sizeof g_replay);
    check(replay_file(file, n, NULL, 0U) == 2 && replay_matches_partitions(),
          "and the records applied in order give each partition as it is, nothing of the old Config medium kept");
}

/* ── (j): a save asked for at launch, and by command ──────────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-SIMFW-21#j */
static void test_a_save_asked_for_at_launch_makes_its_file_then_and_keeps_the_run_at_a_normal_exit(void)
{
    make_dir();
    fflush(stdout);
    const pid_t pid = fork();
    if (pid == 0) {
        np_sim_save_test_wall_ms(fake_now);
        if (!launch_local(NULL, "unattended") || files_in_dir() != 1U) { _exit(2); }
        log_bytes(2U, 0x41U);
        exit(0);                                   /* a normal exit: the save asked for at launch writes the run as it ended */
    }
    int st = 0;
    (void)waitpid(pid, &st, 0);
    check(WIFEXITED(st) && WEXITSTATUS(st) == 0, "the file was made at launch, before anything ran");
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    np_sim_saved_copy_t c[2];
    check(np_sim_save_list(c, 2U) == 1U && strncmp(c[0].name, "unattended-", 11) == 0 && c[0].records == 1U,
          "and at the exit the run was written to it: one record, under the id given at launch");
}

/* @verifies REQ-SIMFW-21#j,m */
static void test_a_save_by_command_takes_the_id_only_as_hex_and_no_command_names_a_directory(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    np_simh_init();
    (void)launch_local(NULL, NULL);
    run("save_id 62656e63682d37");                /* "bench-7" */
    check(strstr(last_with("\"ev\":\"save_state\""), "\"id_set\":true") != NULL, "save_id takes the id as the hex of its bytes");
    check(strstr(last_with("\"ev\":\"save_state\""), "62656e63682d37") == NULL && strstr(last_with("\"ev\":\"save_state\""), "bench-7") == NULL,
          "and does not echo it");
    run("save");
    check(strstr(last_with("\"ev\":\"save_state\""), "\"code\":0") != NULL && files_in_dir() == 1U, "save, by command, made the file");
    const int errors = count("\"ev\":\"error\"");
    run("save_id bench-7");
    run("save_id 6");
    run("save_id 00");
    check(count("\"ev\":\"error\"") == errors + 3, "an id that is not whole hex bytes, or holds a zero byte, is refused");
    run("save_id 2f2e2e");                        /* "/.." */
    check(strstr(last_with("\"ev\":\"save_state\""), "\"code\":3") != NULL, "an id whose bytes are not allowed is refused by the save itself");
    run("save_dir /tmp");
    check(strstr(last_with("\"ev\":\"error\""), "unknown or incomplete command") != NULL, "there is no command that names a directory");
}

/* ── (m), (o): in a container ─────────────────────────────────────────────────────────────────────────────────────────────────── */

/* @verifies REQ-SIMFW-21#m */
static void test_in_a_container_the_directory_is_fixed_and_a_setting_naming_another_is_refused(void)
{
    np_sim_save_test_container_dir("/");          /* stands in for NP_SIM_CONTAINER_SAVE_DIR: a mount point on every Linux host */
    np_sim_save_launch_t other = { true, "/elsewhere", NULL, NULL };
    check(np_sim_save_launch(&other) == NP_SIM_SAVE_ERR_FIXED_DIR, "a container launch whose setting names another directory is refused");
    np_sim_save_launch_t none = { true, NULL, NULL, NULL };
    np_sim_save_info_t i;
    check(np_sim_save_launch(&none) == NP_SIM_SAVE_OK, "a container launch naming none takes the fixed directory");
    np_sim_save_info(&i);
    check(i.container && i.mapped && i.dir_set && !i.open, "it is checked as mapped, and nothing is written to it unasked");
    np_sim_save_launch_t same = { true, "/", NULL, NULL };
    check(np_sim_save_launch(&same) == NP_SIM_SAVE_OK, "a setting naming the fixed directory itself is taken");
}

static int run_spike(const char *const env[], char *out, size_t cap)
{
    int p[2];
    if (pipe(p) != 0) { return -1; }
    fflush(stdout);
    const pid_t pid = fork();
    if (pid == 0) {
        (void)dup2(p[1], STDOUT_FILENO);
        const int devnull = open("/dev/null", O_RDWR);
        (void)dup2(devnull, STDIN_FILENO);
        (void)dup2(devnull, STDERR_FILENO);
        execle(NP_SIM_SPIKE_BIN, NP_SIM_SPIKE_BIN, (char *)NULL, env);
        _exit(127);
    }
    (void)close(p[1]);
    size_t got = 0U;
    for (ssize_t r; got + 1U < cap && (r = read(p[0], out + got, cap - 1U - got)) > 0; ) { got += (size_t)r; }
    out[got] = '\0';
    (void)close(p[0]);
    int st = 0;
    (void)waitpid(pid, &st, 0);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

/* @verifies REQ-SIMFW-21#o */
static void test_in_a_container_an_unmapped_save_directory_stops_the_twin_before_it_is_ready(void)
{
    make_dir();
    check(np_sim_save_dir_is_mapped("/") && !np_sim_save_dir_is_mapped(g_dir) && !np_sim_save_dir_is_mapped("/no/such/place"),
          "a mount point is mapped; a plain directory and a missing one are not");
    np_sim_save_test_container_dir(g_dir);
    np_sim_save_launch_t cfg = { true, NULL, NULL, NULL };
    check(np_sim_save_launch(&cfg) == NP_SIM_SAVE_ERR_UNMAPPED, "a container whose save directory is not a mount is refused");
    static char out[1U << 16];
    const char *const plain[] = { NULL };
    check(run_spike(plain, out, sizeof out) == 0 && strstr(out, "\"ev\":\"ready\"") != NULL, "the twin with no save setting starts and is ready");
    const char *const container[] = { "NP_SIM_CONTAINER=1", NULL };
    const int rc = run_spike(container, out, sizeof out);
    check(rc == NP_SIM_SAVE_EXIT_LAUNCH && strstr(out, "save_dir_unmapped") != NULL && strstr(out, "\"ev\":\"ready\"") == NULL,
          "the twin in a container with " NP_SIM_CONTAINER_SAVE_DIR " not mapped says so and stops before it is ready");
}

/* @verifies REQ-SIMFW-21#f,j */
static void test_a_launch_setting_that_cannot_be_applied_stops_the_twin_and_says_which(void)
{
    make_dir();
    static char out[1U << 16];
    char dir[PATH_MAX + 32U];
    (void)snprintf(dir, sizeof dir, "NP_SIM_SAVE_DIR=%s", g_dir);
    const char *const bad_period[] = { dir, "NP_SIM_SAVE_RETENTION=3x", NULL };
    check(run_spike(bad_period, out, sizeof out) == NP_SIM_SAVE_EXIT_LAUNCH && strstr(out, "save_retention_invalid") != NULL &&
          strstr(out, "\"ev\":\"ready\"") == NULL, "a period that cannot be read stops the twin: the default is never put in its place");
    const char *const no_dir[] = { "NP_SIM_SAVE_ID=bench", NULL };
    check(run_spike(no_dir, out, sizeof out) == NP_SIM_SAVE_EXIT_LAUNCH && strstr(out, "save_dir_missing") != NULL,
          "a save asked for at launch with no directory stops the twin: the run is never run unkept");
    const char *const asked[] = { dir, "NP_SIM_SAVE_ID=bench", NULL };
    check(run_spike(asked, out, sizeof out) == 0 && strstr(out, "\"ev\":\"ready\"") != NULL && files_in_dir() == 1U,
          "with a directory, the twin starts, and the copy asked for at launch is in it after the twin exits");
}

int main(void)
{
    in_child(test_a_run_nobody_asked_to_save_leaves_nothing_in_the_save_directory);
    in_child(test_a_saved_record_holds_every_block_the_partitions_have_had_written);
    in_child(test_the_default_name_is_the_pseudonymous_id_and_the_time_and_never_the_login);
    in_child(test_a_copy_records_one_week_by_default_or_the_period_the_person_configures);
    in_child(test_a_copy_inside_its_period_is_not_expired_and_is_never_deleted);
    in_child(test_an_expired_copy_is_listed_as_expired_and_deleted_only_when_asked);
    in_child(test_the_list_knows_the_twins_copies_by_their_header_not_their_name);
    in_child(test_the_file_this_session_has_open_is_never_deleted);
    in_child(test_a_save_never_writes_over_a_file_that_has_the_name);
    in_child(test_save_appends_to_the_open_file_and_makes_no_second_file);
    in_child(test_save_as_closes_the_open_file_for_good_and_starts_another);
    in_child(test_each_save_appends_only_what_was_programmed_since_the_last_save);
    in_child(test_save_as_starts_its_file_with_only_what_came_after_the_last_save_and_loses_nothing);
    in_child(test_a_save_that_fails_leaves_its_blocks_to_the_next);
    in_child(test_a_partition_made_again_since_the_last_save_is_marked_so_nothing_saved_before_applies);
    in_child(test_a_save_asked_for_at_launch_makes_its_file_then_and_keeps_the_run_at_a_normal_exit);
    in_child(test_a_save_by_command_takes_the_id_only_as_hex_and_no_command_names_a_directory);
    in_child(test_in_a_container_the_directory_is_fixed_and_a_setting_naming_another_is_refused);
    in_child(test_in_a_container_an_unmapped_save_directory_stops_the_twin_before_it_is_ready);
    in_child(test_a_launch_setting_that_cannot_be_applied_stops_the_twin_and_says_which);
    if (g_failures == 0) { printf("ALL PASS (0 failures)\n"); return 0; }
    printf("%d FAILURES\n", g_failures);
    return 1;
}
