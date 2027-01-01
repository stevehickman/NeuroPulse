/*
 * NeurOne Firmware-in-the-Loop Simulator — saved copies of a run (NP-SIM-FW-001 §37, OI-SIMFW-05, REQ-SIMFW-21 (c) to (q))
 *
 * HOST TEST CODE ONLY.  Each scenario runs in a forked child: the save state, like the partitions', lives for one process, as it does in the
 * twin.  A save directory is a fresh directory made for the scenario; the host's wall clock is replaced by a fixed one where a name or an
 * expiry depends on it.  The partitions are given something to hold through the log backend the hub's own logger writes through
 * (np_log_backend.h), so a saved record has blocks in it.
 *
 * What these tests are, and are not: they show the twin's saved-copy rules as built; a pass is NOT verification evidence of the device
 * (REQ-SIMFW-06).  The rules the principal ruled on 2026-12-11 and 2026-12-12 are decisions without a derivation (UC-345 to UC-348); the
 * choices np_sim_save.h still marks PROVISIONAL are the build's.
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

/* Give the SHDR and UHDR partitions something to hold, through the logger's own backend.  Each fill opens a UHDR session of
 * its own, whose 16-byte ID is the fill repeated (REQ-FWHUB-121 names a session by its ID); SHDR takes no ID. */
static void log_bytes(unsigned n, uint8_t fill)
{
    static uint8_t buf[4096];
    uint8_t session_id[NP_LOG_UHDR_SESSION_ID_LEN];
    memset(buf, fill, sizeof buf);
    memset(session_id, fill, sizeof session_id);
    (void)np_log_hal_part_open(NP_LOG_PART_SHDR, NULL);
    (void)np_log_hal_part_open(NP_LOG_PART_UHDR, session_id);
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

/* A 'save' (as == false) or a 'save as' (as == true), with the default name. */
static np_sim_save_status_t save(bool as)
{
    return np_sim_save(as ? NP_SIM_SAVE_KIND_SAVE_AS : NP_SIM_SAVE_KIND_SAVE, NULL, g_name);
}

static np_sim_save_status_t save_incremental(void)
{
    return np_sim_save(NP_SIM_SAVE_KIND_INCREMENTAL, NULL, g_name);
}

static np_sim_save_status_t save_named(np_sim_save_kind_t kind, const char *given)
{
    return np_sim_save(kind, given, g_name);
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
    check(n > 64U && memcmp(file, "NPSIMSAV", 8) == 0 && le32(&file[8]) == 1U && le32(&file[12]) == 64U && file[48] == 0U,
          "the file starts with the twin's own header, format 1, marked as a file of full saves");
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
        /* A full save: each partition is marked as starting from zeros, Config too, which is not brought up here and gives no blocks. */
        same = (r[at] == p) && r[at + 1U] == 1U &&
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
    check(np_sim_save_set_id(longest) == NP_SIM_SAVE_OK, "the longest id is taken (what it names: the scenario on the longest id below)");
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

/* ── (n), (p): what each save holds ──────────────────────────────────────────────────────────────────────────────────────────── */

static const np_sim_store_t STORE_OF[3] = { NP_SIM_STORE_CONFIG, NP_SIM_STORE_UHDR, NP_SIM_STORE_SHDR };

/* A partition rebuilt from saved records as a reader would rebuild it: each record applied in order, a block's latest bytes winning, and a
 * record that marks the partition as starting from zeros starting it again from nothing.  The bytes stay in the file buffers they were read
 * into. */
#define REPLAY_MAX 4096U
typedef struct { uint32_t n; uint32_t bs; uint32_t index[REPLAY_MAX]; const uint8_t *data[REPLAY_MAX]; } replay_t;
static replay_t g_replay[3];
static replay_t g_earlier[3];

static bool replay_put(replay_t *p, uint32_t index, const uint8_t *data)
{
    for (uint32_t k = 0U; k < p->n; k++) { if (p->index[k] == index) { p->data[k] = data; return true; } }
    if (p->n == REPLAY_MAX) { return false; }
    p->index[p->n] = index;
    p->data[p->n] = data;
    p->n++;
    return true;
}

/* Apply every record of one file, in order.  Each record's block count (all partitions) goes to blocks[], and a mask of the partitions it
 * marks as starting from zeros (bit 0 Config, 1 UHDR, 2 SHDR) to fresh[], up to max.  The records walked, or -1 when the file is not records
 * end to end with every CRC checking. */
static int replay_file(const uint8_t *file, size_t n, uint32_t *blocks, uint8_t *fresh, unsigned max)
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
        uint8_t mask = 0U;
        for (unsigned p = 0U; p < 3U; p++) {
            if (r[at] != p) { return -1; }
            const uint32_t bs = le32(&r[at + 2U]);
            const uint32_t count = le32(&r[at + 10U]);
            if (r[at + 1U] != 0U) { g_replay[p].n = 0U; mask |= (uint8_t)(1U << p); }
            if (bs != 0U) { g_replay[p].bs = bs; }
            at += 14U;
            for (uint32_t k = 0U; k < count; k++) {
                if (!replay_put(&g_replay[p], le32(&r[at]), &r[at + 4U])) { return -1; }
                at += 4U + bs;
            }
            total += count;
        }
        if (at + 4U != 12U + len) { return -1; }
        if ((unsigned)records < max) {
            if (blocks != NULL) { blocks[records] = total; }
            if (fresh != NULL) { fresh[records] = mask; }
        }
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

/* Every block an earlier rebuild held (g_earlier) is in the current one (g_replay). */
static bool earlier_within_replay(void)
{
    for (unsigned p = 0U; p < 3U; p++) {
        for (uint32_t k = 0U; k < g_earlier[p].n; k++) {
            bool found = false;
            for (uint32_t j = 0U; j < g_replay[p].n && !found; j++) { found = g_replay[p].index[j] == g_earlier[p].index[k]; }
            if (!found) { return false; }
        }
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

#define ALL_THREE 7U   /* the fresh mask of a record that starts every partition again from zeros */

/* @verifies REQ-SIMFW-21#n */
static void test_each_save_holds_everything_the_partitions_hold_up_to_it(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(2U, 0x51U);
    const uint32_t first = count_blocks(false);
    check(save(false) == NP_SIM_SAVE_OK, "a first save");
    log_bytes(3U, 0x52U);
    const uint32_t second = count_blocks(false);
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK, "a second save appends to the file");
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK, "and a third, with nothing programmed since, appends too");
    static uint8_t file[8U * 1024U * 1024U];
    const size_t n = read_file(g_name, file, sizeof file);
    memset(g_replay, 0, sizeof g_replay);
    uint32_t blocks[4] = { 0U, 0U, 0U, 0U };
    uint8_t fresh[4] = { 0U, 0U, 0U, 0U };
    check(replay_file(file, n, blocks, fresh, 4U) == 3 && first > 0U && second > first && blocks[0] == first && blocks[1] == second &&
          blocks[2] == second, "each record holds every block the partitions held at its save, the third as much as the second");
    check(fresh[0] == ALL_THREE && fresh[1] == ALL_THREE && fresh[2] == ALL_THREE,
          "and starts each partition again from zeros, so any one record is the run as it was at that save");
    check(replay_matches_partitions(), "read as a reader reads it, the file gives every block each partition holds, and nothing else");
}

/* @verifies REQ-SIMFW-21#n,k */
static void test_a_save_as_after_a_save_holds_everything_the_first_did_and_what_changed_between(void)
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
    const uint32_t all = count_blocks(false);
    g_now += 1000U;
    check(save(true) == NP_SIM_SAVE_OK && strcmp(g_name, first) != 0, "a save as after a save starts a second file");
    static uint8_t f1[8U * 1024U * 1024U], f2[8U * 1024U * 1024U];
    const size_t n1 = read_file(first, f1, sizeof f1);
    const size_t n2 = read_file(g_name, f2, sizeof f2);
    memset(g_replay, 0, sizeof g_replay);
    check(replay_file(f1, n1, NULL, NULL, 0U) == 1, "the first file holds its one save");
    memcpy(g_earlier, g_replay, sizeof g_replay);
    memset(g_replay, 0, sizeof g_replay);
    uint32_t b2[1] = { 0U };
    uint8_t fr2[1] = { 0U };
    check(replay_file(f2, n2, b2, fr2, 1U) == 1 && b2[0] == all && fr2[0] == ALL_THREE,
          "the second file's record holds every block the partitions hold, each partition whole");
    check(earlier_within_replay(), "every block the first file holds is in the second");
    check(replay_matches_partitions(), "and the second file alone gives each partition as it is: what the first held, and what changed since");
}

/* @verifies REQ-SIMFW-21#p */
static void test_save_incremental_writes_a_file_of_only_what_changed_since_the_last_save(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(2U, 0x71U);
    (void)save(false);
    const uint64_t base_ms = g_now;
    char full[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(full, sizeof full, "%s", g_name);
    log_bytes(3U, 0x72U);
    const uint32_t changed = count_blocks(true);
    g_now += 1000U;
    check(save_incremental() == NP_SIM_SAVE_OK && strcmp(g_name, full) != 0 && files_in_dir() == 2U, "a save incremental makes a new file");
    np_sim_save_info_t i;
    np_sim_save_info(&i);
    check(i.open && strcmp(i.open_name, full) == 0 && i.open_records == 1U, "and the file the session had open stays open, as it was");
    static uint8_t f1[8U * 1024U * 1024U], f2[8U * 1024U * 1024U];
    const size_t n1 = read_file(full, f1, sizeof f1);
    const size_t n2 = read_file(g_name, f2, sizeof f2);
    check(n1 > 64U && n2 > 64U && f1[48] == 0U && f2[48] == 1U && le32(&f2[52]) == 1U && le64(&f2[56]) == base_ms &&
          memcmp(&f2[16], &f1[16], 16) == 0,
          "its header marks it an increment and names the save it is measured from: that record's sequence and time, in the same session");
    memset(g_replay, 0, sizeof g_replay);
    uint32_t b[1] = { 0U };
    uint8_t fr[1] = { ALL_THREE };
    const bool base_read = replay_file(f1, n1, NULL, NULL, 0U) == 1;
    check(base_read && replay_file(f2, n2, b, fr, 1U) == 1 && changed > 0U && b[0] == changed && changed < count_blocks(false) && fr[0] == 0U,
          "it holds one record of only the blocks programmed since that save, no partition starting again from zeros");
    check(replay_matches_partitions(), "and that save with the increment applied over it gives each partition as it is");
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK && strcmp(g_name, full) == 0, "the next save appends to the open file, never to the increment");
}

/* @verifies REQ-SIMFW-21#p */
static void test_two_increments_in_a_row_are_each_measured_from_the_last_save(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(2U, 0x81U);
    (void)save(false);
    char full[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(full, sizeof full, "%s", g_name);
    log_bytes(2U, 0x82U);
    const uint32_t first = count_blocks(true);
    g_now += 1000U;
    (void)save_incremental();
    char inc1[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(inc1, sizeof inc1, "%s", g_name);
    log_bytes(2U, 0x83U);
    const uint32_t both = count_blocks(true);
    g_now += 1000U;
    check(save_incremental() == NP_SIM_SAVE_OK && strcmp(g_name, inc1) != 0 && files_in_dir() == 3U, "a second increment makes a third file");
    static uint8_t f[8U * 1024U * 1024U], i1[8U * 1024U * 1024U], i2[8U * 1024U * 1024U];
    const size_t nf = read_file(full, f, sizeof f);
    const size_t n1 = read_file(inc1, i1, sizeof i1);
    const size_t n2 = read_file(g_name, i2, sizeof i2);
    check(n1 > 64U && n2 > 64U && le32(&i1[52]) == 1U && le32(&i2[52]) == 1U && le64(&i1[56]) == le64(&i2[56]),
          "both name the same save: an increment does not move what the next one is measured from");
    memset(g_replay, 0, sizeof g_replay);
    uint32_t b1[1] = { 0U }, b2[1] = { 0U };
    const int r1 = replay_file(i1, n1, b1, NULL, 1U);
    memcpy(g_earlier, g_replay, sizeof g_replay);
    memset(g_replay, 0, sizeof g_replay);
    const int r2 = replay_file(i2, n2, b2, NULL, 1U);
    check(r1 == 1 && r2 == 1 && b1[0] == first && b2[0] == both && both > first && earlier_within_replay(),
          "the second holds everything the first did, and what was programmed after it");
    memset(g_replay, 0, sizeof g_replay);
    check(replay_file(f, nf, NULL, NULL, 0U) == 1 && replay_file(i2, n2, NULL, NULL, 0U) == 1 && replay_matches_partitions(),
          "so the save with the second increment alone applied over it gives each partition as it is");
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK, "a save");
    const uint64_t second_save = g_now;
    g_now += 1000U;
    check(save_incremental() == NP_SIM_SAVE_OK, "and an increment straight after it");
    const size_t n3 = read_file(g_name, i1, sizeof i1);
    uint32_t b3[1] = { 1U };
    memset(g_replay, 0, sizeof g_replay);
    check(n3 > 64U && le32(&i1[52]) == 2U && le64(&i1[56]) == second_save && replay_file(i1, n3, b3, NULL, 1U) == 1 && b3[0] == 0U,
          "is measured from that save, the open file's second record, and holds nothing");
}

/* The host refuses to let a file grow past `bytes` (the size limit; its signal ignored), so a write past it fails.  Returns false if the
 * limit could not be set. */
static struct rlimit g_was;
static bool g_got;
static bool cap_files(long bytes)
{
    (void)signal(SIGXFSZ, SIG_IGN);
    g_got = getrlimit(RLIMIT_FSIZE, &g_was) == 0;
    struct rlimit cap = { (rlim_t)bytes, g_got ? g_was.rlim_max : RLIM_INFINITY };
    return g_got && setrlimit(RLIMIT_FSIZE, &cap) == 0;
}
static void uncap_files(void) { if (g_got) { (void)setrlimit(RLIMIT_FSIZE, &g_was); } }

/* @verifies REQ-SIMFW-21#p */
static void test_a_save_that_fails_moves_nothing_an_increment_is_measured_from(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(2U, 0x91U);
    (void)save(false);
    const uint64_t base_ms = g_now;
    char full[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(full, sizeof full, "%s", g_name);
    const long before = file_size(full);
    log_bytes(3U, 0x92U);
    const uint32_t pending = count_blocks(true);
    np_sim_save_info_t i;
    np_sim_save_info(&i);
    char next[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(next, sizeof next, "%s", i.next_name);
    bool capped = cap_files(before + 16L);              /* the save's record cannot fit */
    g_now += 1000U;
    const np_sim_save_status_t rc = save(false);
    uncap_files();
    check(capped && rc == NP_SIM_SAVE_ERR_IO && file_size(full) == before, "a save the host cannot write fails, and the file is as it was");
    check(pending > 0U && count_blocks(true) == pending, "everything programmed since the last save that landed is still what an increment holds");
    capped = cap_files(64L + 16L);                       /* an increment's header fits; its record does not */
    g_now += 1000U;
    const np_sim_save_status_t inc = save_incremental();
    uncap_files();
    np_sim_save_info(&i);
    check(capped && inc == NP_SIM_SAVE_ERR_IO && files_in_dir() == 1U && strcmp(i.next_name, next) == 0 && count_blocks(true) == pending,
          "an increment the host cannot write fails, leaves no file, and moves neither the count nor what it is measured from");
    g_now += 1000U;
    check(save_incremental() == NP_SIM_SAVE_OK && strcmp(g_name, next) == 0, "the next increment succeeds, under the name the failed one would have had");
    static uint8_t f1[8U * 1024U * 1024U], f2[8U * 1024U * 1024U];
    const size_t n1 = read_file(full, f1, sizeof f1);
    const size_t n2 = read_file(g_name, f2, sizeof f2);
    memset(g_replay, 0, sizeof g_replay);
    uint32_t b[1] = { 0U };
    check(n2 > 64U && le32(&f2[52]) == 1U && le64(&f2[56]) == base_ms && replay_file(f1, n1, NULL, NULL, 0U) == 1 &&
          replay_file(f2, n2, b, NULL, 1U) == 1 && b[0] == pending && replay_matches_partitions(),
          "it is measured from the save that landed and holds what the failed ones would have, so nothing programmed is lost");
}

/* @verifies REQ-SIMFW-21#p */
static void test_a_partition_made_again_since_the_last_save_starts_again_from_zeros_in_an_increment(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    log_bytes(1U, 0xA1U);
    check(np_sim_storage_up() == NP_HUB_OK && save(false) == NP_SIM_SAVE_OK, "a save with all three partitions up");
    char full[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(full, sizeof full, "%s", g_name);
    check(np_sim_storage_up() == NP_HUB_OK, "the Config partition brought up again in the same run (gatt_init, then hub_boot): a new medium");
    g_now += 1000U;
    check(save_incremental() == NP_SIM_SAVE_OK, "an increment");
    static uint8_t f1[8U * 1024U * 1024U], f2[8U * 1024U * 1024U];
    const size_t n1 = read_file(full, f1, sizeof f1);
    const size_t n2 = read_file(g_name, f2, sizeof f2);
    const uint8_t *r = &f2[64];
    /* Config is the first partition of a record (33 bytes in); UHDR and SHDR follow it, after Config's blocks. */
    check(n2 > 64U + 48U && r[33] == 0U && r[34] == 1U, "it marks Config as starting again from zeros, since its medium was made after the save");
    size_t at = 33U + 14U + (size_t)le32(&r[33U + 10U]) * (4U + le32(&r[33U + 2U]));
    const bool uhdr_kept = r[at] == 1U && r[at + 1U] == 0U;
    at += 14U + (size_t)le32(&r[at + 10U]) * (4U + le32(&r[at + 2U]));
    check(uhdr_kept && r[at] == 2U && r[at + 1U] == 0U, "and not the log partitions, whose media were not made again");
    memset(g_replay, 0, sizeof g_replay);
    check(replay_file(f1, n1, NULL, NULL, 0U) == 1 && replay_file(f2, n2, NULL, NULL, 0U) == 1 && replay_matches_partitions(),
          "the save with the increment applied over it gives each partition as it is, nothing of the old Config medium kept");
}

/* ── (q): the name of each file a session makes ──────────────────────────────────────────────────────────────────────────────── */

static bool next_is(const char *want)
{
    np_sim_save_info_t i;
    np_sim_save_info(&i);
    return strcmp(i.next_name, want) == 0;
}

/* @verifies REQ-SIMFW-21#q */
static void test_save_as_and_save_incremental_default_to_the_prior_name_with_a_counter_that_counts_up(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    check(next_is(""), "before any file, there is no counted default: the first file is named by the id and the time");
    check(save_named(NP_SIM_SAVE_KIND_SAVE, "ABC") == NP_SIM_SAVE_OK && strcmp(g_name, "ABC.npsim") == 0, "the first save names its file ABC");
    check(next_is("ABC-001.npsim"), "the next file's default is ABC-001");
    g_now += 1000U;
    check(save(true) == NP_SIM_SAVE_OK && strcmp(g_name, "ABC-001.npsim") == 0 && next_is("ABC-002.npsim"), "a save as takes it");
    g_now += 1000U;
    check(save_incremental() == NP_SIM_SAVE_OK && strcmp(g_name, "ABC-002.npsim") == 0,
          "and the save incremental after it takes ABC-002: one counter for both");
    g_now += 1000U;
    check(save(true) == NP_SIM_SAVE_OK && strcmp(g_name, "ABC-003.npsim") == 0, "the save as after that takes ABC-003");
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK && strcmp(g_name, "ABC-003.npsim") == 0 && next_is("ABC-004.npsim") && files_in_dir() == 4U,
          "a save appends to the open file, makes no file, and moves no counter");
}

/* @verifies REQ-SIMFW-21#q,e */
static void test_a_default_the_person_edits_is_used_and_a_counter_left_in_it_goes_on_counting(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    check(save(false) == NP_SIM_SAVE_OK && strcmp(g_name, "bench-20251211T130150.123Z.npsim") == 0, "a first save, named by the id and the time");
    g_now += 1000U;
    check(save(true) == NP_SIM_SAVE_OK && strcmp(g_name, "bench-20251211T130150.123Z-001.npsim") == 0, "a save as counts on from that name");
    check(save_named(NP_SIM_SAVE_KIND_SAVE_AS, "XYZ-007") == NP_SIM_SAVE_OK && strcmp(g_name, "XYZ-007.npsim") == 0 && next_is("XYZ-008.npsim"),
          "a default edited to XYZ-007 is used, and the counter left in it counts on");
    check(save_incremental() == NP_SIM_SAVE_OK && strcmp(g_name, "XYZ-008.npsim") == 0, "to XYZ-008 at the next increment");
    check(save_named(NP_SIM_SAVE_KIND_INCREMENTAL, "Run.npsim") == NP_SIM_SAVE_OK && strcmp(g_name, "Run.npsim") == 0 && next_is("Run-001.npsim"),
          "a name given with the extension takes it as the extension; with no counter in it, the next default gains one");
    check(save_named(NP_SIM_SAVE_KIND_SAVE_AS, "Take-12") == NP_SIM_SAVE_OK && next_is("Take-12-001.npsim"),
          "two digits are not a counter, so the next default gains one");
    check(save_named(NP_SIM_SAVE_KIND_SAVE_AS, "Big-999") == NP_SIM_SAVE_OK && next_is("Big-1000.npsim"), "a counter grows past 999");
    check(save_named(NP_SIM_SAVE_KIND_SAVE_AS, "Pad-0042") == NP_SIM_SAVE_OK && next_is("Pad-0043.npsim"), "and keeps the width the person gave it");
    char path[PATH_CAP];
    (void)snprintf(path, sizeof path, "%s/Pad-0043.npsim", g_dir);
    FILE *f = fopen(path, "w");
    if (f != NULL) { (void)fputs("someone else's file\n", f); (void)fclose(f); }
    check(next_is("Pad-0043.npsim") && save(true) == NP_SIM_SAVE_ERR_EXISTS && save_incremental() == NP_SIM_SAVE_ERR_EXISTS,
          "a default whose name is already taken is refused like any taken name, never moved on to another count");
    uint8_t buf[64];
    check(read_file("Pad-0043.npsim", buf, sizeof buf) == 20U && memcmp(buf, "someone else's file\n", 20) == 0, "and the file that has it is as it was");
    check(save_named(NP_SIM_SAVE_KIND_SAVE_AS, "Pad-0044") == NP_SIM_SAVE_OK && next_is("Pad-0045.npsim"), "the person gives another, and counting goes on from it");
}

/* @verifies REQ-SIMFW-21#q,i */
static void test_a_name_that_is_not_a_file_name_or_is_taken_is_refused_and_changes_nothing(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    (void)np_sim_save_set_id("bench");
    (void)save(false);
    char open[NP_SIM_SAVE_NAME_MAX + 1U];
    (void)snprintf(open, sizeof open, "%s", g_name);
    static char longest[NP_SIM_SAVE_STEM_MAX + 2U];
    memset(longest, 'x', sizeof longest);
    longest[NP_SIM_SAVE_STEM_MAX + 1U] = '\0';
    const char *bad[] = { "", ".hidden", "-dash", "a/b", "../up", "with space", "caf\xc3\xa9", "semi;colon", "back\\slash", ".npsim", longest };
    bool refused = true;
    for (unsigned k = 0U; k < sizeof bad / sizeof bad[0]; k++) {
        refused = refused && save_named(NP_SIM_SAVE_KIND_SAVE_AS, bad[k]) == NP_SIM_SAVE_ERR_BAD_NAME &&
                  save_named(NP_SIM_SAVE_KIND_INCREMENTAL, bad[k]) == NP_SIM_SAVE_ERR_BAD_NAME;
    }
    np_sim_save_info_t i;
    np_sim_save_info(&i);
    check(refused && files_in_dir() == 1U && strcmp(i.open_name, open) == 0,
          "a name that is empty, too long, hidden, starts with a dash, or holds a character a name may not is refused, and nothing changes");
    char path[PATH_CAP];
    (void)snprintf(path, sizeof path, "%s/Taken.npsim", g_dir);
    FILE *f = fopen(path, "w");
    if (f != NULL) { (void)fputs("someone else's file\n", f); (void)fclose(f); }
    check(save_named(NP_SIM_SAVE_KIND_SAVE_AS, "Taken") == NP_SIM_SAVE_ERR_EXISTS &&
          save_named(NP_SIM_SAVE_KIND_INCREMENTAL, "Taken.npsim") == NP_SIM_SAVE_ERR_EXISTS, "a name that is taken is refused");
    uint8_t buf[64];
    np_sim_save_info(&i);
    check(read_file("Taken.npsim", buf, sizeof buf) == 20U && memcmp(buf, "someone else's file\n", 20) == 0 && files_in_dir() == 2U &&
          strcmp(i.open_name, open) == 0, "the file that has it is as it was, and the save as did not close the file the session has open");
    check(save_named(NP_SIM_SAVE_KIND_SAVE, "Other") == NP_SIM_SAVE_ERR_NAME_UNUSED && files_in_dir() == 2U,
          "a name given to a save that appends to the open file is refused: that save makes no file to name");
    g_now += 1000U;
    check(save(false) == NP_SIM_SAVE_OK && strcmp(g_name, open) == 0, "and the next save appends to the file the session had open");
    longest[NP_SIM_SAVE_STEM_MAX] = '\0';
    check(save_named(NP_SIM_SAVE_KIND_SAVE_AS, longest) == NP_SIM_SAVE_OK && strlen(g_name) == NP_SIM_SAVE_NAME_MAX,
          "the longest name a person may give makes a file name of exactly 255 bytes");
    check(next_is("") && save(true) == NP_SIM_SAVE_ERR_BAD_NAME && files_in_dir() == 3U,
          "after it no counted default fits, and a save as with no name given is refused, asking for one");
}

/* @verifies REQ-SIMFW-21#q,e */
static void test_an_id_a_counter_shorter_than_the_longest_leaves_room_for_the_counted_name(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    char id[NP_SIM_SAVE_ID_MAX + 1U];
    memset(id, 'x', sizeof id);
    id[NP_SIM_SAVE_ID_MAX - NP_SIM_SAVE_COUNTER_LEN] = '\0';
    check(np_sim_save_set_id(id) == NP_SIM_SAVE_OK && save(false) == NP_SIM_SAVE_OK &&
          strlen(g_name) == NP_SIM_SAVE_NAME_MAX - NP_SIM_SAVE_COUNTER_LEN, "an id a counter shorter than the longest names a first file");
    g_now += 1000U;
    const bool made = save(true) == NP_SIM_SAVE_OK;
    const size_t n = strlen(g_name);
    check(made && n == NP_SIM_SAVE_NAME_MAX && strcmp(&g_name[n - 10U], "-001.npsim") == 0,
          "and the save as after it takes the counted name, exactly 255 bytes");
}

/* @verifies REQ-SIMFW-21#e,q */
static void test_the_longest_id_names_a_first_file_of_255_bytes_and_then_a_name_is_given(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    (void)launch_local(NULL, NULL);
    char id[NP_SIM_SAVE_ID_MAX + 1U];
    memset(id, 'x', sizeof id);
    id[NP_SIM_SAVE_ID_MAX] = '\0';
    check(NP_SIM_SAVE_ID_MAX == 228U && np_sim_save_set_id(id) == NP_SIM_SAVE_OK && save(false) == NP_SIM_SAVE_OK &&
          strlen(g_name) == NP_SIM_SAVE_NAME_MAX, "the longest id, 228 characters, names a first file of exactly 255 bytes");
    g_now += 1000U;
    check(next_is("") && save(true) == NP_SIM_SAVE_ERR_BAD_NAME && save_incremental() == NP_SIM_SAVE_ERR_BAD_NAME && files_in_dir() == 1U,
          "no counted name fits after it, so a save as or a save incremental with no name given is refused, asking for one");
    check(save_named(NP_SIM_SAVE_KIND_SAVE_AS, "short") == NP_SIM_SAVE_OK && next_is("short-001.npsim"),
          "a name given is taken, and counting goes on from it");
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

static bool state_has(const char *a, const char *b)
{
    const char *s = last_with("\"ev\":\"save_state\"");
    return strstr(s, a) != NULL && (b == NULL || strstr(s, b) != NULL);
}

/* @verifies REQ-SIMFW-21#j,q */
static void test_a_save_by_command_takes_a_name_only_as_hex_and_says_the_next_default(void)
{
    make_dir();
    np_sim_save_test_wall_ms(fake_now);
    np_simh_init();
    (void)launch_local(NULL, NULL);
    run("save_id 62656e6368");                    /* "bench" */
    run("save 414243");                           /* "ABC" */
    check(state_has("\"code\":0", "\"wrote\":\"ABC.npsim\"") && state_has("\"next_name\":\"ABC-001.npsim\"", NULL),
          "save takes a name as the hex of its bytes, and says which file it wrote and the next file's default");
    run("save_as");
    check(state_has("\"cmd\":\"save_as\"", "\"wrote\":\"ABC-001.npsim\""), "save_as with no name takes the default");
    run("save_incremental 58595a2d303037");      /* "XYZ-007" */
    check(state_has("\"cmd\":\"save_incremental\"", "\"wrote\":\"XYZ-007.npsim\"") && state_has("\"next_name\":\"XYZ-008.npsim\"", NULL) &&
          state_has("\"open_name\":\"ABC-001.npsim\"", NULL), "save_incremental takes an edited name, the counter in it counts on, and the open file stays open");
    run("save_incremental");
    check(state_has("\"wrote\":\"XYZ-008.npsim\"", NULL), "and the next save_incremental takes the counted default");
    run("save 4142");
    check(state_has("\"cmd\":\"save\"", "\"code\":14") && state_has("\"wrote\":\"\"", NULL),
          "a name given to a save that appends to the open file is refused");
    const int errors = count("\"ev\":\"error\"");
    run("save_as 4");
    run("save_as 00");
    run("save_as zz");
    check(count("\"ev\":\"error\"") == errors + 3, "a name that is not whole hex bytes, or holds a zero byte, is refused");
    run("save_as 2f746d702f78");                  /* "/tmp/x" */
    check(state_has("\"code\":13", NULL) && files_in_dir() == 4U, "a name whose bytes a file name may not hold is refused by the save itself, and nothing is made");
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
    in_child(test_each_save_holds_everything_the_partitions_hold_up_to_it);
    in_child(test_a_save_as_after_a_save_holds_everything_the_first_did_and_what_changed_between);
    in_child(test_save_incremental_writes_a_file_of_only_what_changed_since_the_last_save);
    in_child(test_two_increments_in_a_row_are_each_measured_from_the_last_save);
    in_child(test_a_save_that_fails_moves_nothing_an_increment_is_measured_from);
    in_child(test_a_partition_made_again_since_the_last_save_starts_again_from_zeros_in_an_increment);
    in_child(test_save_as_and_save_incremental_default_to_the_prior_name_with_a_counter_that_counts_up);
    in_child(test_a_default_the_person_edits_is_used_and_a_counter_left_in_it_goes_on_counting);
    in_child(test_a_name_that_is_not_a_file_name_or_is_taken_is_refused_and_changes_nothing);
    in_child(test_an_id_a_counter_shorter_than_the_longest_leaves_room_for_the_counted_name);
    in_child(test_the_longest_id_names_a_first_file_of_255_bytes_and_then_a_name_is_given);
    in_child(test_a_save_asked_for_at_launch_makes_its_file_then_and_keeps_the_run_at_a_normal_exit);
    in_child(test_a_save_by_command_takes_the_id_only_as_hex_and_no_command_names_a_directory);
    in_child(test_a_save_by_command_takes_a_name_only_as_hex_and_says_the_next_default);
    in_child(test_in_a_container_the_directory_is_fixed_and_a_setting_naming_another_is_refused);
    in_child(test_in_a_container_an_unmapped_save_directory_stops_the_twin_before_it_is_ready);
    in_child(test_a_launch_setting_that_cannot_be_applied_stops_the_twin_and_says_which);
    if (g_failures == 0) { printf("ALL PASS (0 failures)\n"); return 0; }
    printf("%d FAILURES\n", g_failures);
    return 1;
}
