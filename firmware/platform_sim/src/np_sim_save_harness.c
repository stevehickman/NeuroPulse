/*
 * NeurOne Firmware-in-the-Loop Simulator — the saved-copy commands (NP-SIM-FW-001 §37, OI-SIMFW-05, REQ-SIMFW-21)
 * HOST ONLY.  See np_sim_save.h for what a save does, what is built and what is provisional.
 *
 *   save_id <hex>        the pseudonymous id the first file is named with (part (e)), as the hex of its bytes: the bridge checks the id and
 *                        sends it as hex, so no client text reaches this line as text (REQ-SIMFW-12)
 *   save [<hex>]         everything so far, appended to the file this session has open, or a file started if none is (parts (i), (l), (n))
 *   save_as [<hex>]      close the open file for good and start a new one with everything so far (parts (k), (n))
 *   save_incremental [<hex>]
 *                        a new file with what changed since the last save or save_as; the open file stays open (part (p))
 *                        A save that starts a file takes the name the person gave it, as the hex of its bytes, in place of the default the
 *                        status offers (part (q)); the bridge checks the name as it checks the id
 *   save_status          what is set, what is open, and the default name of the next file
 *   saved_list           the twin's own copies in the save directory, each marked expired or not: the offer to delete (part (g))
 *   saved_delete <n>     delete copy n of the last saved_list, if it is expired and still the twin's own (parts (f), (g))
 *
 * The save directory and the retention period are launch settings, never commands: a client names no path (part (m), REQ-SIMFW-12).
 */
#include "np_sim_bus.h"
#include "np_sim_pbm_harness.h"
#include "np_sim_save.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A file name from the save directory, as a JSON string's contents: whatever wrote the name, it cannot end the string or the line. */
static void json_text(char *out, size_t cap, const char *s)
{
    size_t at = 0U;
    for (; *s != '\0' && at + 7U < cap; s++) {
        const unsigned char ch = (unsigned char)*s;
        if (ch == '"' || ch == '\\') { out[at++] = '\\'; out[at++] = (char)ch; }
        else if (ch < 0x20U || ch == 0x7FU) { at += (size_t)snprintf(&out[at], cap - at, "\\u%04x", ch); }
        else { out[at++] = (char)ch; }
    }
    out[at] = '\0';
}

/* The state after a command.  `wrote` is the file a save wrote, or NULL; `next_name` is the default the next file a save starts takes, for the
 * person to keep or edit (part (q)), and empty while no file has been made, when the default is the id and the save's time. */
static void save_state(const char *cmd, int code, const char *wrote)
{
    np_sim_save_info_t i;
    np_sim_save_info(&i);
    char name[(NP_SIM_SAVE_NAME_MAX + 1U) * 6U];
    char next[(NP_SIM_SAVE_NAME_MAX + 1U) * 6U];
    char done[(NP_SIM_SAVE_NAME_MAX + 1U) * 6U];
    json_text(name, sizeof name, i.open_name);
    json_text(next, sizeof next, i.next_name);
    json_text(done, sizeof done, (wrote != NULL) ? wrote : "");
    np_sim_emit("{\"ev\":\"save_state\",\"cmd\":\"%s\",\"code\":%d,\"container\":%s,\"mapped\":%s,\"dir_set\":%s,\"id_set\":%s,"
                "\"launch_requested\":%s,\"open\":%s,\"open_name\":\"%s\",\"records\":%u,\"retention_s\":%llu,\"wrote\":\"%s\","
                "\"next_name\":\"%s\"}",
                cmd, code, i.container ? "true" : "false", i.mapped ? "true" : "false", i.dir_set ? "true" : "false",
                i.id_set ? "true" : "false", i.launch_requested ? "true" : "false", i.open ? "true" : "false", name,
                (unsigned)i.open_records, (unsigned long long)i.retention_s, done, next);
}

void np_simh_saved_list(void)
{
    enum { SHOWN = 64 };
    static np_sim_saved_copy_t copies[SHOWN];
    const unsigned n = np_sim_save_list(copies, SHOWN);
    unsigned expired = 0U;
    for (unsigned k = 0U; k < n && k < SHOWN; k++) {
        char name[(NP_SIM_SAVE_NAME_MAX + 1U) * 6U];
        json_text(name, sizeof name, copies[k].name);
        if (copies[k].expired) { expired++; }
        np_sim_emit("{\"ev\":\"saved_copy\",\"index\":%u,\"name\":\"%s\",\"bytes\":%llu,\"saved_unix_ms\":%llu,\"retention_s\":%llu,"
                    "\"records\":%u,\"incremental\":%s,\"expired\":%s}",
                    k, name, (unsigned long long)copies[k].bytes, (unsigned long long)copies[k].saved_unix_ms,
                    (unsigned long long)copies[k].retention_s, (unsigned)copies[k].records, copies[k].incremental ? "true" : "false",
                    copies[k].expired ? "true" : "false");
    }
    /* "offer": the expired copies listed above may be deleted, one saved_delete each, and only if the person asks.  Nothing is deleted here. */
    np_sim_emit("{\"ev\":\"saved_list\",\"count\":%u,\"shown\":%u,\"expired\":%u,\"offer\":%s}", n, (n < SHOWN) ? n : (unsigned)SHOWN,
                expired, expired > 0U ? "true" : "false");
}

static bool g_launched;

/* At launch, once the twin is ready: the copies in the save directory, expired ones marked (part (g)).  It waits for nobody, so a bench run that
 * is not watched goes on (PROVISIONAL: when the list is shown is open). */
void np_simh_save_announce(void)
{
    np_sim_save_info_t i;
    np_sim_save_info(&i);
    save_state("launch", 0, NULL);
    if (i.dir_set) { np_simh_saved_list(); }
}

static int hex_digit(char c)
{
    if (c >= '0' && c <= '9') { return c - '0'; }
    if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
    if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
    return -1;
}

/* Text sent as the hex of its bytes: 1 to `max` bytes, none of them zero.  What the text may hold is the save's to judge, not this. */
static bool from_hex(const char *a, char *out, size_t max)
{
    const size_t n = (a != NULL) ? strlen(a) : 0U;
    bool ok = (n > 0U) && (n % 2U == 0U) && (n / 2U <= max);
    for (size_t k = 0U; ok && k < n / 2U; k++) {
        const int hi = hex_digit(a[2U * k]), lo = hex_digit(a[2U * k + 1U]);
        ok = (hi >= 0) && (lo >= 0) && ((hi << 4) | lo) != 0;
        if (ok) { out[k] = (char)((hi << 4) | lo); }
    }
    if (ok) { out[n / 2U] = '\0'; }
    return ok;
}

static const struct { const char *cmd; np_sim_save_kind_t kind; } SAVES[] = {
    { "save", NP_SIM_SAVE_KIND_SAVE },
    { "save_as", NP_SIM_SAVE_KIND_SAVE_AS },
    { "save_incremental", NP_SIM_SAVE_KIND_INCREMENTAL },
};

bool np_simh_save_line(const char *cmd, char *a)
{
    if (strcmp(cmd, "save_id") == 0) {
        char id[NP_SIM_SAVE_ID_MAX + 1U];
        if (!from_hex(a, id, NP_SIM_SAVE_ID_MAX)) {
            np_sim_emit("{\"ev\":\"error\",\"what\":\"save_id <hex>: the id as the hex of 1 to %u bytes\"}", (unsigned)NP_SIM_SAVE_ID_MAX);
            return true;
        }
        save_state(cmd, (int)np_sim_save_set_id(id), NULL);   /* the id is not echoed: the status says only that one is set */
        return true;
    }
    for (size_t s = 0U; s < sizeof SAVES / sizeof SAVES[0]; s++) {
        if (strcmp(cmd, SAVES[s].cmd) != 0) { continue; }
        /* The longest name a person may give: a stem, and the extension they may have typed with it (part (q)). */
        char given[NP_SIM_SAVE_NAME_MAX + 1U];
        if (a != NULL && !from_hex(a, given, NP_SIM_SAVE_NAME_MAX)) {
            np_sim_emit("{\"ev\":\"error\",\"what\":\"%s [<hex>]: the name as the hex of 1 to %u bytes\"}", SAVES[s].cmd,
                        (unsigned)NP_SIM_SAVE_NAME_MAX);
            return true;
        }
        char wrote[NP_SIM_SAVE_NAME_MAX + 1U] = { 0 };
        const np_sim_save_status_t rc = np_sim_save(SAVES[s].kind, (a != NULL) ? given : NULL, wrote);
        save_state(cmd, (int)rc, (rc == NP_SIM_SAVE_OK) ? wrote : NULL);
        return true;
    }
    if (strcmp(cmd, "save_status") == 0) {
        save_state(cmd, 0, NULL);
        return true;
    }
    if (strcmp(cmd, "saved_list") == 0) {
        np_simh_saved_list();
        return true;
    }
    if (strcmp(cmd, "saved_delete") == 0) {
        if (a == NULL) {
            np_sim_emit("{\"ev\":\"error\",\"what\":\"saved_delete <n>: an index from the last saved_list\"}");
            return true;
        }
        const unsigned k = NP_SIMH_U32(a);
        const np_sim_save_status_t rc = np_sim_save_delete(k);
        np_sim_emit("{\"ev\":\"saved_delete\",\"index\":%u,\"code\":%d}", k, (int)rc);
        return true;
    }
    return false;
}

/* What a launch setting that cannot be applied was, for the person who set it. */
static const char *launch_what(np_sim_save_status_t rc)
{
    switch (rc) {
    case NP_SIM_SAVE_ERR_UNMAPPED:
        return "save_dir_unmapped: the container's save directory " NP_SIM_CONTAINER_SAVE_DIR " is not mapped from the host; start the twin with "
               "simulator/launcher/launch.ts, which always maps one (REQ-SIMFW-21 (o))";
    case NP_SIM_SAVE_ERR_FIXED_DIR:
        return "save_dir_fixed: in a container the save directory is fixed at " NP_SIM_CONTAINER_SAVE_DIR ", and NP_SIM_SAVE_DIR named another "
               "(REQ-SIMFW-21 (m))";
    case NP_SIM_SAVE_ERR_NO_DIR:
        return "save_dir_missing: a save was asked for at launch (NP_SIM_SAVE_ID) but no save directory was named (NP_SIM_SAVE_DIR)";
    case NP_SIM_SAVE_ERR_BAD_ID: {
        static char what[96];   /* the limit is NP_SIM_SAVE_ID_MAX, derived from the name limit, so it is printed and never written here */
        (void)snprintf(what, sizeof what, "save_id_invalid: NP_SIM_SAVE_ID must be 1 to %u of the characters A-Z a-z 0-9 _ -",
                       (unsigned)NP_SIM_SAVE_ID_MAX);
        return what;
    }
    case NP_SIM_SAVE_ERR_BAD_RETENTION:
        return "save_retention_invalid: NP_SIM_SAVE_RETENTION must be a whole number, at least one, of s, m, h, d or w (for example 3d)";
    case NP_SIM_SAVE_ERR_EXISTS:
        return "save_exists: the file asked for at launch has a name that is already taken, and a save never writes over a file";
    default:
        return "save_io: the file asked for at launch could not be made in the save directory";
    }
}

/* The launch settings (np_sim_save.h).  One that cannot be applied stops the twin before it is ready, and says which: a run the person asked to
 * keep is never run unkept, and a period they configured is never replaced by the default (by analogy with CLAUDE.md §3: refused and said so,
 * never silently changed).  In a container that includes part (o): a running container cannot be given a mount, so the twin exits and the
 * person starts it again with the directory mapped.  Returns 0 to go on, or the exit status. */
int np_simh_save_launch(void)
{
    if (g_launched) { return 0; }
    g_launched = true;
    np_sim_save_launch_t cfg;
    np_sim_save_launch_from_env(&cfg);
    const np_sim_save_status_t rc = np_sim_save_launch(&cfg);
    if (rc == NP_SIM_SAVE_OK) { return 0; }
    np_sim_emit("{\"ev\":\"error\",\"code\":%d,\"what\":\"%s\"}", (int)rc, launch_what(rc));
    (void)fprintf(stderr, "np_sim: %s; the twin stops\n", launch_what(rc));
    return NP_SIM_SAVE_EXIT_LAUNCH;
}
