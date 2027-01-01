/*
 * The hub's partitions, stored in files (NP-SIM-FW-001 §33, OI-SIMFW-51, REQ-SIMFW-25).  HOST ONLY; see np_sim_storage.h.
 *
 * Three block devices, each over an unlinked, owner-only, sparse file; the log partitions' littlefs instances and the file layer the
 * session logger's backend (np_log_backend.c) calls through the np_log_hal_part_* seams.  This file is on the littlefs callers' list of
 * scripts/check-lfs-caller-rules.ts with its reason: it is the host-only glue that gate's banner says must be added when the log file I/O
 * (OI-LOG-05..07) exists.
 */
#include "np_sim_storage.h"

#include "np_lfs_instance.h"
#include "np_lfs_log_instance.h"
#include "np_prediction_store.h"
#include "np_retained_store.h"
#include "np_sim_bus.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
    int      fd;
    uint64_t bytes;
    uint32_t block_size;   /* set at the first program: littlefs's block size for this partition                      */
    uint8_t *written;      /* one bit per block programmed since the medium was made                                                */
    uint8_t *unsaved;      /* one bit per block programmed since the last 'save' or 'save as' that landed whole: what an increment holds */
    bool     fresh;        /* the medium was made since that save: an increment starts the partition again from zeros                  */
} sim_dev_t;

static sim_dev_t g_cfg_dev = { -1, 0U, 0U, NULL, NULL, false };

/* A new medium has nothing written on it, and nothing saved before it applies to it. */
static void dev_new_medium(sim_dev_t *d)
{
    free(d->written);
    free(d->unsaved);
    d->written = NULL;
    d->unsaved = NULL;
    d->block_size = 0U;
    d->fresh = true;
}

/* ── the medium: a file nobody can name ──────────────────────────────────────────────────────────────────────────────────────── */

/* The system temporary directory (the host's own choice of it), a random name, mode 0600, and unlinked at once: the descriptor is the only
 * way to it (REQ-SIMFW-21 (b), (d)).  Sparse, so a partition of gigabytes costs the blocks written. */
static int open_backing(uint64_t bytes)
{
    const char *dir = getenv("TMPDIR");
    if (dir == NULL || dir[0] == '\0') { dir = "/tmp"; }
    char path[512];
    if (snprintf(path, sizeof path, "%s/np-sim-XXXXXX", dir) >= (int)sizeof path) { return -1; }
    const int fd = mkstemp(path);
    if (fd < 0) { return -1; }
    (void)unlink(path);
    if (fchmod(fd, S_IRUSR | S_IWUSR) != 0 || ftruncate(fd, (off_t)bytes) != 0) { (void)close(fd); return -1; }
    return fd;
}

static int dev_read(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buf, lfs_size_t size)
{
    const sim_dev_t *d = c->context;
    const ssize_t r = pread(d->fd, buf, size, (off_t)block * (off_t)c->block_size + (off_t)off);
    return (r == (ssize_t)size) ? 0 : LFS_ERR_IO;
}

/* The block maps: a block is in a saved copy once anything has been programmed into it (REQ-SIMFW-21; np_sim_save.c), and in the next record
 * while it has been programmed since the last save (part (n)).  A block never programmed reads as zeros from the sparse file and is left out.
 * A map that cannot be allocated makes the program fail, so a saved copy is never silently missing a block. */
static bool mark_written(sim_dev_t *d, uint32_t block_size, lfs_block_t block)
{
    if (d->written == NULL) {
        if (block_size == 0U) { return false; }
        const size_t map = (size_t)((d->bytes / block_size + 7U) / 8U);
        d->written = calloc(map, 1U);
        d->unsaved = calloc(map, 1U);
        if (d->written == NULL || d->unsaved == NULL) {
            free(d->written);
            free(d->unsaved);
            d->written = NULL;
            d->unsaved = NULL;
            return false;
        }
        d->block_size = block_size;
    }
    if ((uint64_t)block >= d->bytes / d->block_size) { return false; }
    d->written[block / 8U] |= (uint8_t)(1U << (block % 8U));
    d->unsaved[block / 8U] |= (uint8_t)(1U << (block % 8U));
    return true;
}

static int dev_prog(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, const void *buf, lfs_size_t size)
{
    sim_dev_t *d = c->context;
    if (!mark_written(d, (uint32_t)c->block_size, block)) { return LFS_ERR_IO; }
    const ssize_t r = pwrite(d->fd, buf, size, (off_t)block * (off_t)c->block_size + (off_t)off);
    return (r == (ssize_t)size) ? 0 : LFS_ERR_IO;
}

/* An erase moves nothing: a block never written reads as zeros (the file is sparse), and littlefs does not depend on an erased block's
 * content.  The eMMC's erase is not modelled. */
static int dev_erase(const struct lfs_config *c, lfs_block_t block) { (void)c; (void)block; return 0; }

/* A sync flushes nothing to the host's disk (no durability is claimed). */
static int dev_sync(const struct lfs_config *c) { (void)c; return 0; }
static int dev_lock(const struct lfs_config *c) { (void)c; return 0; }
static int dev_unlock(const struct lfs_config *c) { (void)c; return 0; }

static void dev_bind(struct lfs_config *cfg, sim_dev_t *d)
{
    cfg->context = d;
    cfg->read    = dev_read;
    cfg->prog    = dev_prog;
    cfg->erase   = dev_erase;
    cfg->sync    = dev_sync;
    cfg->lock    = dev_lock;
    cfg->unlock  = dev_unlock;
}

np_hub_status_t np_sim_storage_config_device(struct lfs_config *cfg, uint64_t bytes)
{
    if (cfg == NULL) { return NP_HUB_ERR_INVALID_ARG; }
    if (g_cfg_dev.fd >= 0) { (void)close(g_cfg_dev.fd); g_cfg_dev.fd = -1; }
    dev_new_medium(&g_cfg_dev);              /* a second bring-up in one run (gatt_init, then hub_boot) makes the medium again */
    g_cfg_dev.fd = open_backing(bytes);
    if (g_cfg_dev.fd < 0) { return NP_HUB_ERR_STORE_IO; }
    g_cfg_dev.bytes = bytes;
    dev_bind(cfg, &g_cfg_dev);
    return NP_HUB_OK;
}

static bool fd_info(int fd, np_sim_store_info_t *out)
{
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0) { return false; }
    out->apparent_bytes  = (uint64_t)st.st_size;
    out->allocated_bytes = (uint64_t)st.st_blocks * 512U;
    out->nlink           = (unsigned)st.st_nlink;
    out->mode            = (unsigned)(st.st_mode & 0777U);
    return true;
}

/* ── the log partitions ──────────────────────────────────────────────────────────────────────────────────────────────────────── */

typedef struct {
    bool                  up;
    sim_dev_t             dev;
    struct lfs_config     cfg;
    lfs_t                 lfs;
    bool                  file_open;
    lfs_file_t            file;
    uint8_t               fbuf[NP_LFS_LOG_FILE_BUFFER_SIZE];
} sim_log_t;

static sim_log_t g_log[2] = { { .dev = { -1, 0U, 0U, NULL, NULL, false } }, { .dev = { -1, 0U, 0U, NULL, NULL, false } } };

/* The file configuration littlefs keeps a pointer to for as long as a file is open: static storage, one per partition (the one-handle rule). */
static struct lfs_file_config g_fcfg[2];

static const char *const UHDR_DIR  = "/uhdr";
static const char *const UHDR_SESS = "/uhdr/sessions";
static const char *const SHDR_FILE = "/shdr.log";

static bool log_mount(sim_log_t *l)
{
    if (lfs_mount(&l->lfs, &l->cfg) != 0) { return false; }
    return np_lfs_log_prime_allocator(&l->lfs) == NP_HUB_OK;
}

/* A new part: the partition's file made, the instance formatted in the device's own geometry, mounted, the allocator primed once as the glue
 * must (np_lfs_log_instance.h), and for UHDR the directories the session files live in.  The device mounts UHDR only after the user's key
 * unlocks it (np_uhdr_key_unlock); the twin has no key (OI-SIMFW-52) and mounts it on the first session file. */
static np_hub_status_t log_up(np_log_part_t part)
{
    sim_log_t *l = &g_log[part];
    if (l->up) { return NP_HUB_OK; }
    const uint64_t bytes = (uint64_t)np_lfs_log_block_count(part) * NP_LFS_LOG_BLOCK_SIZE;
    memset(&l->cfg, 0, sizeof l->cfg);
    memset(&l->lfs, 0, sizeof l->lfs);
    if (np_lfs_log_config_apply(part, &l->cfg) != NP_HUB_OK) { return NP_HUB_ERR_STORE_IO; }
    if (l->dev.fd >= 0) { (void)close(l->dev.fd); l->dev.fd = -1; }   /* an earlier bring-up that failed part-way */
    dev_new_medium(&l->dev);
    l->dev.fd = open_backing(bytes);
    if (l->dev.fd < 0) { return NP_HUB_ERR_STORE_IO; }
    l->dev.bytes = bytes;
    dev_bind(&l->cfg, &l->dev);
    if (np_lfs_log_config_validate(part, &l->cfg) != NP_HUB_OK) { return NP_HUB_ERR_STORE_IO; }
    if (lfs_format(&l->lfs, &l->cfg) != 0 || !log_mount(l)) { return NP_HUB_ERR_STORE_IO; }
    if (part == NP_LOG_PART_UHDR) {
        if (lfs_mkdir(&l->lfs, UHDR_DIR) != 0 || lfs_mkdir(&l->lfs, UHDR_SESS) != 0) { return NP_HUB_ERR_STORE_IO; }
    }
    l->up = true;
    return NP_HUB_OK;
}

np_hub_status_t np_log_hal_part_open(np_log_part_t part, const uint8_t *uhdr_session_id)
{
    if (part != NP_LOG_PART_UHDR && part != NP_LOG_PART_SHDR) { return NP_HUB_ERR_INVALID_ARG; }
    if (part == NP_LOG_PART_UHDR && uhdr_session_id == NULL) { return NP_HUB_ERR_INVALID_ARG; }
    np_hub_status_t rc = log_up(part);
    if (rc != NP_HUB_OK) { return rc; }
    sim_log_t *l = &g_log[part];
    if (l->file_open) {                       /* the contract is one open file per partition: a second open closes the first */
        (void)lfs_file_close(&l->lfs, &l->file);
        l->file_open = false;
    }
    memset(&g_fcfg[part], 0, sizeof g_fcfg[part]);
    g_fcfg[part].buffer = l->fbuf;
    int flags;
    char path[96];
    if (part == NP_LOG_PART_UHDR) {           /* an exclusive create of one file per session; an existing one is never reopened */
        char name[NP_LOG_UHDR_SESSION_NAME_LEN];
        np_log_uhdr_session_name(uhdr_session_id, name);   /* REQ-FWHUB-121: the session's random ID, never the count */
        (void)snprintf(path, sizeof path, "%s/%s", UHDR_SESS, name);
        flags = LFS_O_WRONLY | LFS_O_CREAT | LFS_O_EXCL;
    } else {                                  /* the partition's one append-mode file; no ID */
        (void)snprintf(path, sizeof path, "%s", SHDR_FILE);
        flags = LFS_O_WRONLY | LFS_O_CREAT | LFS_O_APPEND;
    }
    const int r = lfs_file_opencfg(&l->lfs, &l->file, path, flags, &g_fcfg[part]);
    if (r == LFS_ERR_EXIST) { return NP_HUB_ERR_LOG_EXISTS; }
    if (r != 0) { return NP_HUB_ERR_STORE_IO; }
    l->file_open = true;
    return NP_HUB_OK;
}

np_hub_status_t np_log_hal_part_append(np_log_part_t part, const uint8_t *buf, size_t len)
{
    if (part != NP_LOG_PART_UHDR && part != NP_LOG_PART_SHDR) { return NP_HUB_ERR_INVALID_ARG; }
    sim_log_t *l = &g_log[part];
    if (!l->file_open) { return NP_HUB_ERR_GENERIC; }          /* a write with no file open is a bug */
    return (lfs_file_write(&l->lfs, &l->file, buf, (lfs_size_t)len) == (lfs_ssize_t)len) ? NP_HUB_OK : NP_HUB_ERR_STORE_IO;
}

np_hub_status_t np_log_hal_part_sync(np_log_part_t part)
{
    if (part != NP_LOG_PART_UHDR && part != NP_LOG_PART_SHDR) { return NP_HUB_ERR_INVALID_ARG; }
    sim_log_t *l = &g_log[part];
    if (!l->file_open) { return NP_HUB_ERR_GENERIC; }
    return (lfs_file_sync(&l->lfs, &l->file) == 0) ? NP_HUB_OK : NP_HUB_ERR_STORE_IO;
}

np_hub_status_t np_log_hal_part_close(np_log_part_t part)
{
    if (part != NP_LOG_PART_UHDR && part != NP_LOG_PART_SHDR) { return NP_HUB_ERR_INVALID_ARG; }
    sim_log_t *l = &g_log[part];
    if (!l->file_open) { return NP_HUB_OK; }
    l->file_open = false;
    return (lfs_file_close(&l->lfs, &l->file) == 0) ? NP_HUB_OK : NP_HUB_ERR_STORE_IO;
}

/* REQ-FWHUB-123: the session count's copy, a file of its own beside the SHDR log, replaced whole by each write.  It is
 * opened and closed within each call with its own static file configuration, so the log file keeps its one handle and no
 * file ever has two (OI-LFS-06).  littlefs commits a file at close, so a power loss part way leaves the previous value. */
static const char *const SHDR_COUNT_FILE = "/shdr.cnt";
static struct lfs_file_config g_count_fcfg;
static uint8_t                g_count_fbuf[NP_LFS_LOG_FILE_BUFFER_SIZE];

static np_hub_status_t count_open(lfs_file_t *f, int flags)
{
    const np_hub_status_t rc = log_up(NP_LOG_PART_SHDR);
    if (rc != NP_HUB_OK) { return rc; }
    memset(&g_count_fcfg, 0, sizeof g_count_fcfg);
    g_count_fcfg.buffer = g_count_fbuf;
    return (lfs_file_opencfg(&g_log[NP_LOG_PART_SHDR].lfs, f, SHDR_COUNT_FILE, flags, &g_count_fcfg) == 0) ? NP_HUB_OK
                                                                                                          : NP_HUB_ERR_STORE_IO;
}

np_hub_status_t np_log_hal_count_write(const uint8_t buf[NP_LOG_COUNT_COPY_LEN])
{
    lfs_file_t f;
    const np_hub_status_t rc = count_open(&f, LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC);
    if (rc != NP_HUB_OK) { return rc; }
    lfs_t *fs = &g_log[NP_LOG_PART_SHDR].lfs;
    const bool wrote  = (lfs_file_write(fs, &f, buf, (lfs_size_t)NP_LOG_COUNT_COPY_LEN) == (lfs_ssize_t)NP_LOG_COUNT_COPY_LEN);
    const bool closed = (lfs_file_close(fs, &f) == 0);
    return (wrote && closed) ? NP_HUB_OK : NP_HUB_ERR_STORE_IO;
}

np_hub_status_t np_log_hal_count_read(uint8_t buf[NP_LOG_COUNT_COPY_LEN])
{
    lfs_file_t f;
    const np_hub_status_t rc = count_open(&f, LFS_O_RDONLY);
    if (rc != NP_HUB_OK) { return rc; }
    lfs_t *fs = &g_log[NP_LOG_PART_SHDR].lfs;
    const bool whole = (lfs_file_read(fs, &f, buf, (lfs_size_t)NP_LOG_COUNT_COPY_LEN) == (lfs_ssize_t)NP_LOG_COUNT_COPY_LEN);
    (void)lfs_file_close(fs, &f);
    return whole ? NP_HUB_OK : NP_HUB_ERR_STORE_IO;
}

/* REQ-FWHUB-150: the fleet's predicted faults, a file of their own beside the SHDR log, by the same rules as the count above: opened and
 * closed within each call, committed at close, so a power loss part way leaves the previous set. */
static const char *const SHDR_PRED_FILE = "/predict.bin";
static struct lfs_file_config g_pred_fcfg;
static uint8_t                g_pred_fbuf[NP_LFS_LOG_FILE_BUFFER_SIZE];

static int pred_open(lfs_file_t *f, int flags)
{
    memset(&g_pred_fcfg, 0, sizeof g_pred_fcfg);
    g_pred_fcfg.buffer = g_pred_fbuf;
    return lfs_file_opencfg(&g_log[NP_LOG_PART_SHDR].lfs, f, SHDR_PRED_FILE, flags, &g_pred_fcfg);
}

np_hub_status_t np_pred_hal_read(uint8_t *buf, size_t cap, size_t *len_out)
{
    lfs_file_t f;
    *len_out = 0U;
    const np_hub_status_t rc = log_up(NP_LOG_PART_SHDR);
    if (rc != NP_HUB_OK) { return rc; }
    const int opened = pred_open(&f, LFS_O_RDONLY);
    if (opened == LFS_ERR_NOENT) { return NP_HUB_ERR_NOT_PRESENT; }
    if (opened != 0) { return NP_HUB_ERR_STORE_IO; }
    lfs_t *fs = &g_log[NP_LOG_PART_SHDR].lfs;
    const lfs_soff_t size = lfs_file_size(fs, &f);
    const bool whole = size >= 0 && (size_t)size <= cap && lfs_file_read(fs, &f, buf, (lfs_size_t)size) == (lfs_ssize_t)size;
    (void)lfs_file_close(fs, &f);
    if (!whole) { return NP_HUB_ERR_STORE_IO; }
    *len_out = (size_t)size;
    return NP_HUB_OK;
}

np_hub_status_t np_pred_hal_write(const uint8_t *buf, size_t len)
{
    lfs_file_t f;
    const np_hub_status_t rc = log_up(NP_LOG_PART_SHDR);
    if (rc != NP_HUB_OK) { return rc; }
    if (pred_open(&f, LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC) != 0) { return NP_HUB_ERR_STORE_IO; }
    lfs_t *fs = &g_log[NP_LOG_PART_SHDR].lfs;
    const bool wrote  = (lfs_file_write(fs, &f, buf, (lfs_size_t)len) == (lfs_ssize_t)len);
    const bool closed = (lfs_file_close(fs, &f) == 0);
    return (wrote && closed) ? NP_HUB_OK : NP_HUB_ERR_STORE_IO;
}

/* ── inspection ──────────────────────────────────────────────────────────────────────────────────────────────────────────────── */

bool np_sim_storage_info(np_sim_store_t which, np_sim_store_info_t *out)
{
    if (out == NULL || (unsigned)which >= NP_SIM_STORE_COUNT) { return false; }
    memset(out, 0, sizeof *out);
    if (which == NP_SIM_STORE_CONFIG) {
        out->up = (g_cfg_dev.fd >= 0);
        return fd_info(g_cfg_dev.fd, out);
    }
    const sim_log_t *l = &g_log[which == NP_SIM_STORE_UHDR ? NP_LOG_PART_UHDR : NP_LOG_PART_SHDR];
    out->up = l->up;
    return fd_info(l->dev.fd, out);
}

/* A session file's name back to its ID: 32 hex digits, nothing else.  False (and `id` zeroed) for any other name. */
static bool session_id_of(const char *name, uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN])
{
    memset(id, 0, NP_LOG_UHDR_SESSION_ID_LEN);
    for (unsigned i = 0U; i < 2U * NP_LOG_UHDR_SESSION_ID_LEN; i++) {
        const char c = name[i];
        unsigned v;
        if (c >= '0' && c <= '9')      { v = (unsigned)(c - '0'); }
        else if (c >= 'a' && c <= 'f') { v = (unsigned)(c - 'a') + 10U; }
        else { memset(id, 0, NP_LOG_UHDR_SESSION_ID_LEN); return false; }
        id[i / 2U] = (uint8_t)((id[i / 2U] << 4) | v);
    }
    if (name[2U * NP_LOG_UHDR_SESSION_ID_LEN] != '\0') { memset(id, 0, NP_LOG_UHDR_SESSION_ID_LEN); return false; }
    return true;
}

unsigned np_sim_storage_uhdr_sessions(uint8_t (*ids)[NP_LOG_UHDR_SESSION_ID_LEN], uint32_t *sizes, unsigned max)
{
    sim_log_t *l = &g_log[NP_LOG_PART_UHDR];
    if (!l->up) { return 0U; }
    lfs_dir_t dir;
    if (lfs_dir_open(&l->lfs, &dir, UHDR_SESS) != 0) { return 0U; }
    unsigned n = 0U;
    struct lfs_info info;
    while (lfs_dir_read(&l->lfs, &dir, &info) > 0) {
        if (info.type != LFS_TYPE_REG) { continue; }
        if (n < max) {
            if (ids != NULL) { (void)session_id_of(info.name, ids[n]); }
            if (sizes != NULL)    { sizes[n] = (uint32_t)info.size; }
        }
        n++;
    }
    (void)lfs_dir_close(&l->lfs, &dir);
    return n;
}

bool np_sim_storage_shdr_size(uint32_t *size)
{
    sim_log_t *l = &g_log[NP_LOG_PART_SHDR];
    struct lfs_info info;
    if (!l->up || size == NULL || lfs_stat(&l->lfs, SHDR_FILE, &info) != 0) { return false; }
    *size = (uint32_t)info.size;
    return true;
}

bool np_sim_storage_uhdr_read(const uint8_t *id, uint32_t off, void *buf, uint32_t len, uint32_t *got)
{
    sim_log_t *l = &g_log[NP_LOG_PART_UHDR];
    if (!l->up || id == NULL || buf == NULL || got == NULL) { return false; }
    char name[NP_LOG_UHDR_SESSION_NAME_LEN];
    np_log_uhdr_session_name(id, name);
    char path[96];
    (void)snprintf(path, sizeof path, "%s/%s", UHDR_SESS, name);
    static uint8_t rbuf[NP_LFS_LOG_FILE_BUFFER_SIZE];
    static struct lfs_file_config rcfg;
    memset(&rcfg, 0, sizeof rcfg);
    rcfg.buffer = rbuf;
    lfs_file_t f;
    if (lfs_file_opencfg(&l->lfs, &f, path, LFS_O_RDONLY, &rcfg) != 0) { return false; }
    bool ok = (lfs_file_seek(&l->lfs, &f, (lfs_soff_t)off, LFS_SEEK_SET) >= 0);
    lfs_ssize_t r = ok ? lfs_file_read(&l->lfs, &f, buf, len) : -1;
    (void)lfs_file_close(&l->lfs, &f);
    if (r < 0) { return false; }
    *got = (uint32_t)r;
    return true;
}

static const sim_dev_t *dev_of(np_sim_store_t which)
{
    if (which == NP_SIM_STORE_CONFIG) { return &g_cfg_dev; }
    if (which == NP_SIM_STORE_UHDR)   { return g_log[NP_LOG_PART_UHDR].up ? &g_log[NP_LOG_PART_UHDR].dev : NULL; }
    if (which == NP_SIM_STORE_SHDR)   { return g_log[NP_LOG_PART_SHDR].up ? &g_log[NP_LOG_PART_SHDR].dev : NULL; }
    return NULL;
}

/* Walk the blocks one of a device's maps marks, in index order. */
static bool walk_blocks(const sim_dev_t *d, bool unsaved_only, uint32_t *block_size, uint32_t *block_count, uint32_t *count,
                        np_sim_block_fn fn, void *ctx)
{
    *block_size = 0U; *block_count = 0U; *count = 0U;
    if (d == NULL || d->fd < 0 || d->written == NULL || d->block_size == 0U) { return true; }   /* not up, or nothing written: no blocks */
    const uint8_t *map = unsaved_only ? d->unsaved : d->written;
    const uint64_t blocks = d->bytes / d->block_size;
    *block_size = d->block_size;
    *block_count = (uint32_t)blocks;
    uint8_t *buf = NULL;
    if (fn != NULL && (buf = malloc(d->block_size)) == NULL) { return false; }
    bool ok = true;
    for (uint64_t b = 0U; b < blocks && ok; b++) {
        if ((map[b / 8U] & (1U << (b % 8U))) == 0U) { continue; }
        (*count)++;
        if (fn == NULL) { continue; }
        const ssize_t r = pread(d->fd, buf, d->block_size, (off_t)(b * d->block_size));
        ok = (r == (ssize_t)d->block_size) && fn(ctx, (uint32_t)b, buf, d->block_size);
    }
    free(buf);
    return ok;
}

bool np_sim_storage_written_blocks(np_sim_store_t which, uint32_t *block_size, uint32_t *block_count, uint32_t *written,
                                   np_sim_block_fn fn, void *ctx)
{
    if (block_size == NULL || block_count == NULL || written == NULL) { return false; }
    return walk_blocks(dev_of(which), false, block_size, block_count, written, fn, ctx);
}

bool np_sim_storage_unsaved_blocks(np_sim_store_t which, uint32_t *block_size, uint32_t *block_count, uint32_t *unsaved, bool *fresh,
                                   np_sim_block_fn fn, void *ctx)
{
    if (block_size == NULL || block_count == NULL || unsaved == NULL || fresh == NULL) { return false; }
    const sim_dev_t *d = dev_of(which);
    *fresh = (d != NULL && d->fd >= 0 && d->fresh);
    return walk_blocks(d, true, block_size, block_count, unsaved, fn, ctx);
}

void np_sim_storage_saved(void)
{
    sim_dev_t *const devs[3] = { &g_cfg_dev, &g_log[NP_LOG_PART_UHDR].dev, &g_log[NP_LOG_PART_SHDR].dev };
    for (unsigned i = 0U; i < 3U; i++) {
        sim_dev_t *d = devs[i];
        if (d->unsaved != NULL && d->block_size != 0U) { memset(d->unsaved, 0, (size_t)((d->bytes / d->block_size + 7U) / 8U)); }
        d->fresh = false;
    }
}

bool np_sim_storage_remount_log(np_sim_store_t which)
{
    if (which != NP_SIM_STORE_UHDR && which != NP_SIM_STORE_SHDR) { return false; }
    const np_log_part_t part = (which == NP_SIM_STORE_UHDR) ? NP_LOG_PART_UHDR : NP_LOG_PART_SHDR;
    sim_log_t *l = &g_log[part];
    if (!l->up || l->file_open) { return false; }
    if (lfs_unmount(&l->lfs) != 0) { return false; }
    memset(&l->lfs, 0, sizeof l->lfs);            /* littlefs's RAM state is gone; the file is what is left */
    return log_mount(l);
}

/* ── The retained store (np_retained_store.h, REQ-FWHUB-148, -149) ────────────── */

/* The twin has none: it holds no registration, and the device's own answer until its eMMC is connected is the same, that
 * every record is unknown.  So the hub settles nothing at boot, and no transfer secret exists here. */
np_hub_status_t np_retained_hal_slot_read(np_retained_id_t id, unsigned slot, uint8_t buf[NP_RETAINED_SLOT_LEN])
{
    (void)id; (void)slot; (void)buf;
    return NP_HUB_ERR_STORE_IO;
}

np_hub_status_t np_retained_hal_slot_write(np_retained_id_t id, unsigned slot, const uint8_t buf[NP_RETAINED_SLOT_LEN])
{
    (void)id; (void)slot; (void)buf;
    return NP_HUB_ERR_STORE_IO;
}

np_hub_status_t np_retained_hal_seal(const uint8_t header[NP_RETAINED_HEADER_LEN], const uint8_t *pt, size_t len, uint8_t *sealed)
{
    (void)header; (void)pt; (void)len; (void)sealed;
    return NP_HUB_ERR_GENERIC;
}

np_hub_status_t np_retained_hal_open(const uint8_t header[NP_RETAINED_HEADER_LEN], const uint8_t *sealed, size_t len, uint8_t *pt)
{
    (void)header; (void)sealed; (void)len; (void)pt;
    return NP_HUB_ERR_GENERIC;
}
