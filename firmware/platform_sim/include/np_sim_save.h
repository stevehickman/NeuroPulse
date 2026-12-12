/*
 * NeurOne Firmware-in-the-Loop Simulator — saved copies of a run (NP-SIM-FW-001 §37, OI-SIMFW-05, REQ-SIMFW-21)
 * HOST ONLY, POSIX hosts only.
 *
 * The partitions' working files have no name and end with the process (np_sim_storage.h; REQ-SIMFW-21 (b), (d)).  A run is kept only when a
 * person asks for it.  What this builds, by part of REQ-SIMFW-21:
 *
 *   (c) No request, no file: nothing is written to the save directory unless a save is requested.
 *   (e) The default name is <id>-<timestamp>.npsim, where <id> is a pseudonymous id the person saving picks (the save_id command, or
 *       NP_SIM_SAVE_ID at launch).  It is never read from the operating-system login or from any other identity the host holds, and a save
 *       with no id is refused.
 *   (f) Each copy records its retention period: one week (UC-155) unless the person configures another at launch (NP_SIM_SAVE_RETENTION,
 *       for example "3d").  The twin never removes a copy before its period has ended.
 *   (g) saved_list lists the copies in the save directory that the twin recognises as its own, by their header and never by their name, and
 *       marks those past their period as expired: that mark is the offer to delete them.  saved_delete removes one listed, expired copy when
 *       the person asks.  Nothing else deletes a copy.
 *   (i) A save creates its file exclusively, so it never overwrites any file, and it writes again only the file this process created and
 *       has not closed.
 *   (j) A save can be requested at launch (NP_SIM_SAVE_ID) and by command during the session (save, save_as), the command validated by the
 *       bridge (REQ-SIMFW-12).
 *   (k) save_as closes the file the session has open, which is never written again, and starts a new file.
 *   (l) save appends to the file the session has open, and makes no second file.
 *   (m) In a container (NP_SIM_CONTAINER) the save directory is the fixed NP_SIM_CONTAINER_SAVE_DIR, never one a person or a client names; a
 *       local run uses the directory the person names at launch (NP_SIM_SAVE_DIR).
 *   (n) Each record holds only the blocks programmed since the previous save that landed whole: a 'save' appends them to the open file, and
 *       a 'save as' starts its new file with them (the content since the last save, confirmed by the principal 2026-12-11), so the run's files,
 *       read in order, hold what was programmed without a gap and without a record repeating an earlier one.  A save that fails leaves its
 *       blocks to the next.  The format, and how a reader rebuilds a partition from it, are in np_sim_save.c.
 *   (o) In a container the twin checks at launch that the save directory is a mount from the host; when it is not, the twin does not
 *       continue (simulator/launcher/launch.ts maps one, making a default host directory when none is named).
 *
 * Not built, and why: (b), the session's length (a session is one run of this process here; the principal's "the duration of a login" and
 * what it means for option D are open, N1 to N4); encryption at rest and who holds its key (questions H to K and Q4 of
 * docs/human-input/oi-simfw-05-*.md: a copy is written in the clear, acceptable only because everything in it is synthetic, REQ-SIMFW-08); a
 * name the person picks in place of the default; the remembered directory; opening a saved copy; a host that is not POSIX.
 *
 * Ruled by the principal on 2026-12-11, each still without a derivation (UC-345 to UC-348): the extension and the format's version; the fixed
 * path's name and the launcher's default host directory, owner-only; refusing a save whose name exists; the first save of a session creating
 * the file; a save requested at launch creating the file at launch and saving again at a normal exit; the period counted from the last save
 * in the file and judged by the host's wall clock; the list being a scan of the save directory; the twin exiting when a container's directory
 * is not mapped (with NP_SIM_SAVE_EXIT_LAUNCH).
 *
 * PROVISIONAL, and not among the questions ruled: the timestamp's form (UTC, ISO 8601 basic, to the millisecond); the characters an id may
 * hold.
 */
#ifndef NP_SIM_SAVE_H
#define NP_SIM_SAVE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NP_SIM_SAVE_EXT              ".npsim"            /* the principal, 2026-12-11 (question C of oi-simfw-05-saved-file.md); UC-345 */
#define NP_SIM_CONTAINER_SAVE_DIR    "/neurone/saved"    /* the principal, 2026-12-11; UC-346.  simulator/launcher/launch.ts names it too */
#define NP_SIM_SAVE_STAMP_LEN        20U                 /* "20261211T130150.123Z": the timestamp in a default name */
#define NP_SIM_SAVE_NAME_MAX         255U                /* the longest file name Linux and macOS take (NAME_MAX) */
/* The longest pseudonymous id: what a file name has room for beside the "-", the timestamp and the extension.  Derived from the name limit, so
 * it moves when they do (CLAUDE.md §18). */
#define NP_SIM_SAVE_ID_MAX           (NP_SIM_SAVE_NAME_MAX - 1U - NP_SIM_SAVE_STAMP_LEN - (sizeof NP_SIM_SAVE_EXT - 1U))
/* One week, the principal's default (REQ-SIMFW-21 (f)); no derivation, UC-155.  A period the person configures is theirs. */
#define NP_SIM_SAVE_DEFAULT_RETENTION_S  (7ULL * 24ULL * 60ULL * 60ULL)
#define NP_SIM_SAVE_EXIT_LAUNCH      78                  /* the exit status when a launch setting cannot be applied, an unmapped container
                                                          * directory included (EX_CONFIG, sysexits.h)                                    */

typedef enum {
    NP_SIM_SAVE_OK = 0,
    NP_SIM_SAVE_ERR_NO_DIR = 1,         /* no save directory: a local run names one at launch (NP_SIM_SAVE_DIR)             */
    NP_SIM_SAVE_ERR_NO_ID = 2,          /* no pseudonymous id has been picked                                               */
    NP_SIM_SAVE_ERR_BAD_ID = 3,         /* the id is empty, too long, or holds a character other than A-Z a-z 0-9 _ -       */
    NP_SIM_SAVE_ERR_EXISTS = 4,         /* a file of that name exists: the save is refused, never written over or renamed  */
    NP_SIM_SAVE_ERR_IO = 5,             /* the file could not be made or written                                            */
    NP_SIM_SAVE_ERR_UNMAPPED = 6,       /* in a container, the save directory is not a mount from the host                  */
    NP_SIM_SAVE_ERR_FIXED_DIR = 7,      /* in a container, a launch setting named a directory other than the fixed one       */
    NP_SIM_SAVE_ERR_BAD_RETENTION = 8,  /* the configured period is not a whole number of s, m, h, d or w, at least one     */
    NP_SIM_SAVE_ERR_NOT_EXPIRED = 9,    /* a delete of a copy whose period has not ended                                    */
    NP_SIM_SAVE_ERR_NOT_LISTED = 10,    /* a delete of an index the last listing did not have                               */
    NP_SIM_SAVE_ERR_NOT_OURS = 11,      /* a delete of a file that is gone or is no longer the twin's own                   */
    NP_SIM_SAVE_ERR_OPEN = 12           /* a delete of the file this session has open and may still write to                */
} np_sim_save_status_t;

/* The launch settings: from the environment of whoever started the twin, never from a client message. */
typedef struct {
    bool        container;       /* NP_SIM_CONTAINER set and not empty                                  */
    const char *dir;             /* NP_SIM_SAVE_DIR; NULL or "" for none                                 */
    const char *retention;       /* NP_SIM_SAVE_RETENTION; NULL for the default                          */
    const char *launch_id;       /* NP_SIM_SAVE_ID: a save requested at launch, under this id; or NULL   */
} np_sim_save_launch_t;

void np_sim_save_launch_from_env(np_sim_save_launch_t *out);

/* Apply the launch settings.  In a container: the fixed directory, and the mapping check; NP_SIM_SAVE_ERR_UNMAPPED or _FIXED_DIR means the
 * twin must not continue.  A save requested at launch makes its file now, and writes once more at a normal exit. */
np_sim_save_status_t np_sim_save_launch(const np_sim_save_launch_t *cfg);

/* The pseudonymous id the next file is named with (part (e)). */
np_sim_save_status_t np_sim_save_set_id(const char *id);

/* A 'save' (as == false): append a record to the file the session has open, or start one if none is.  A 'save as' (as == true): close the
 * open file for good and start a new one.  `name`, if not NULL, receives the file written (at least NP_SIM_SAVE_NAME_MAX + 1 bytes). */
np_sim_save_status_t np_sim_save(bool as, char *name);

/* The end of the session: a save requested at launch writes once more, and the open file is closed.  Called at a normal exit. */
void np_sim_save_end(void);

typedef struct {
    bool     container, mapped, dir_set, id_set, launch_requested, open;
    uint64_t retention_s;
    uint32_t open_records;
    char     open_name[NP_SIM_SAVE_NAME_MAX + 1U];
} np_sim_save_info_t;
void np_sim_save_info(np_sim_save_info_t *out);

/* The copies in the save directory the twin recognises as its own (part (g)), in name order, each with whether its period has ended by the
 * host's wall clock.  The listing is remembered, so a delete names a copy by its place in it.  Returns how many there are; fills `out` up
 * to `max`. */
typedef struct {
    char     name[NP_SIM_SAVE_NAME_MAX + 1U];
    uint64_t bytes;
    uint64_t saved_unix_ms;      /* the last save written to it, or when it was made if none has been                  */
    uint64_t retention_s;        /* the period in force at that save                                                     */
    uint32_t records;
    bool     expired;
} np_sim_saved_copy_t;
unsigned np_sim_save_list(np_sim_saved_copy_t *out, unsigned max);

/* Delete the copy at `index` of the last listing, when the person asks: only if it is still the twin's own and its period has ended. */
np_sim_save_status_t np_sim_save_delete(unsigned index);

/* The container check (part (o)): `dir` is itself a mount point (from /proc/self/mountinfo; elsewhere, on another device than its parent). */
bool np_sim_save_dir_is_mapped(const char *dir);

/* For the tests only: the directory a container run uses and checks in place of NP_SIM_CONTAINER_SAVE_DIR, and the wall clock. */
void np_sim_save_test_container_dir(const char *dir);
void np_sim_save_test_wall_ms(uint64_t (*fn)(void));

#ifdef __cplusplus
}
#endif

#endif /* NP_SIM_SAVE_H */
