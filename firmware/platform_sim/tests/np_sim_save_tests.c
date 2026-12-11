/*
 * NeurOne Firmware-in-the-Loop Simulator — saved copies of a run (NP-SIM-FW-001 §37, OI-SIMFW-05, REQ-SIMFW-21 (c) to (o))
 *
 * HOST TEST CODE ONLY.  Each scenario runs in a forked child: the save state, like the partitions', lives for one process, as it does in the
 * twin.  A save directory is a fresh directory made for the scenario; the host's wall clock is replaced by a fixed one where a name or an
 * expiry depends on it.  The partitions are given something to hold through the log backend the hub's own logger writes through
 * (np_log_backend.h), so a saved record has blocks in it.
 *
 * What these tests are, and are not: they show the twin's saved-copy rules as built; a pass is NOT verification evidence of the device
 * (REQ-SIMFW-06), and the rules marked PROVISIONAL in np_sim_save.h are the build's choices, not decisions.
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
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
        cmp_t c = { r, at + 13U, le32(&r[at + 1U]), true, 0U };
        const uint32_t written = le32(&r[at + 9U]);
        uint32_t bs = 0U, bc = 0U, w = 0U;
        same = (r[at] == p) && np_sim_storage_written_blocks(which, &bs, &bc, &w, cmp_block, &c) && c.same && c.seen == written &&
               w == written && le32(&r[at + 5U]) == bc;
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
    in_child(test_a_save_asked_for_at_launch_makes_its_file_then_and_keeps_the_run_at_a_normal_exit);
    in_child(test_a_save_by_command_takes_the_id_only_as_hex_and_no_command_names_a_directory);
    in_child(test_in_a_container_the_directory_is_fixed_and_a_setting_naming_another_is_refused);
    in_child(test_in_a_container_an_unmapped_save_directory_stops_the_twin_before_it_is_ready);
    in_child(test_a_launch_setting_that_cannot_be_applied_stops_the_twin_and_says_which);
    if (g_failures == 0) { printf("ALL PASS (0 failures)\n"); return 0; }
    printf("%d FAILURES\n", g_failures);
    return 1;
}
