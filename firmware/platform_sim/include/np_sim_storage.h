/*
 * NeurOne Firmware-in-the-Loop Simulator — the hub's partitions, stored in files (NP-SIM-FW-001 §33, OI-SIMFW-51, REQ-SIMFW-25)
 * HOST ONLY.
 *
 * Every partition the twin holds (Config, SHDR, UHDR) is a littlefs instance, in the device's own geometry (np_lfs_instance.c for Config,
 * np_lfs_log_instance.c for the two logs), over a block device whose medium is a FILE on the host (REQ-SIMFW-21 (a)).  The file is made in
 * the system temporary directory under a random name, readable and writable by its owner only (mode 0600, (d)), and is unlinked the moment
 * it is created, so it has no name and cannot outlive the process whatever ends it ((b)).  It is sparse: the UHDR partition is 6,903 MiB and
 * the SHDR partition 512 MiB, and only the blocks littlefs writes take disk.
 *
 * What the file holds is SYNTHETIC (REQ-SIMFW-08): whatever the hub's own code writes to a twin that no person wears.  UHDR is plaintext
 * here; the device encrypts it at rest (AES-256-XTS under a key NeurOne never holds), and the twin holds no key (OI-SIMFW-52).
 *
 * The log partitions' file layer (np_log_hal_part_open, _append, _sync, _close) is the twin's: the device's board layer does not implement it
 * yet (firmware/platform/ traps), so the twin gives the seam the behaviour its contract states (np_log_backend.h: an exclusive create of one
 * session file on UHDR, one append-mode file on SHDR).  Nothing here changes a firmware source (REQ-SIMFW-03).
 *
 * Not modelled: the eMMC's timing, wear and power loss, a flush to the disk (a sync moves no bytes to it) and encryption at rest.  A save of
 * what the partitions hold, to a named copy the person asked for, is np_sim_save.h (REQ-SIMFW-21 (c) to (o), NP-SIM-FW-001 §37).
 */
#ifndef NP_SIM_STORAGE_H
#define NP_SIM_STORAGE_H

#include <stdbool.h>
#include <stdint.h>

#include "lfs.h"
#include "np_hub_types.h"
#include "np_log_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { NP_SIM_STORE_CONFIG = 0, NP_SIM_STORE_UHDR = 1, NP_SIM_STORE_SHDR = 2, NP_SIM_STORE_COUNT } np_sim_store_t;

typedef struct {
    bool     up;               /* the partition's instance is formatted and mounted      */
    uint64_t apparent_bytes;   /* the backing file's length: the partition's size        */
    uint64_t allocated_bytes;  /* what the host actually allocated for it (sparse)       */
    unsigned nlink;            /* 0: the file has no name                                */
    unsigned mode;             /* permission bits of the backing file                    */
} np_sim_store_info_t;

/* The Config medium: opens the backing file and sets the block device functions of `cfg` (context, read, prog, erase, sync, lock, unlock).
 * The caller applies the device's geometry first (np_lfs_config_apply) and validates after.  NP_HUB_ERR_STORE_IO if no file can be made. */
np_hub_status_t np_sim_storage_config_device(struct lfs_config *cfg, uint64_t bytes);

/* What a partition is backed by; false for a partition not brought up yet. */
bool np_sim_storage_info(np_sim_store_t which, np_sim_store_info_t *out);

/* UHDR session files, by name (the session's random ID as 32 hex digits, REQ-FWHUB-121) and size, in littlefs's directory order; the number
 * found.  A name that is not 32 hex digits is counted and its ID left all zero.  Only closed files' sizes are exact (littlefs reports a file
 * open for write at its last sync). */
unsigned np_sim_storage_uhdr_sessions(uint8_t (*ids)[NP_LOG_UHDR_SESSION_ID_LEN], uint32_t *sizes, unsigned max);

/* The size of the SHDR log file, and `len` bytes of it from `off`; false if the partition is not up or the file is absent. */
bool np_sim_storage_shdr_size(uint32_t *size);

/* Read bytes of a closed UHDR session file (never one the logger has open: two handles on one file is what the Config store's rule forbids). */
bool np_sim_storage_uhdr_read(const uint8_t *id, uint32_t off, void *buf, uint32_t len, uint32_t *got);

/* Unmount and mount a log partition again: littlefs's RAM state is lost and what comes back is what is in the file.  False if it cannot. */
bool np_sim_storage_remount_log(np_sim_store_t which);

/* The blocks a partition has had programmed since its medium was made, in index order: what a 'save' or a 'save as' holds (np_sim_save.c,
 * REQ-SIMFW-21 (n)).
 * Sets the partition's block size and count and the number written; calls `fn` once per written block with its index and bytes, or only
 * counts when `fn` is NULL.  A partition not brought up has no blocks (sizes 0).  False if a read fails or `fn` returns false. */
typedef bool (*np_sim_block_fn)(void *ctx, uint32_t index, const uint8_t *data, uint32_t size);
bool np_sim_storage_written_blocks(np_sim_store_t which, uint32_t *block_size, uint32_t *block_count, uint32_t *written,
                                   np_sim_block_fn fn, void *ctx);

/* The same walk over only the blocks programmed since the last 'save' or 'save as' that landed whole (np_sim_storage_saved): what a 'save
 * incremental' holds (REQ-SIMFW-21 (p)).  Sets `fresh` when the partition's medium was made since that save, so that nothing saved before it
 * applies to the partition and a reader starts it again from zeros; a medium made and not yet written is fresh with no blocks.  False as
 * above. */
bool np_sim_storage_unsaved_blocks(np_sim_store_t which, uint32_t *block_size, uint32_t *block_count, uint32_t *unsaved, bool *fresh,
                                   np_sim_block_fn fn, void *ctx);

/* A 'save' or a 'save as' landed whole: every block programmed so far is in a saved copy, and no medium is new since it, so the next increment
 * is measured from here.  Called by the save only after the record is on the disk, so one that fails moves nothing; an increment never calls
 * it (REQ-SIMFW-21 (p)). */
void np_sim_storage_saved(void);

#ifdef __cplusplus
}
#endif

#endif /* NP_SIM_STORAGE_H */
