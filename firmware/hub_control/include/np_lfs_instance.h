/*
 * np_lfs_instance.h — EMMC-FS-01 Config-partition littlefs instance
 * Document: NP-SOUP-LFS-001 Rev 2 §7.3 (claim L-5), NP-FW-EMMC-001 EMMC-FS-01,
 *           NP-FW-NVRAM-001 Rev 2 §3.3.1, §4
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * First-party NeurOne code; not part of the vendored component.
 *
 * ── What this file is for ─────────────────────────────────────────────────────
 * NP-SOUP-LFS-001 §7.3 requires that "the EMMC-FS-01 instance parameters (L-5)
 * [are] asserted at mount rather than assumed."  littlefs's own LFS_ASSERTs in
 * lfs_init() check that a configuration is INTERNALLY CONSISTENT — that
 * cache_size divides block_size, that block_cycles is not zero.  They cannot
 * check that it is NEURONE'S configuration, because they have never heard of
 * EMMC-FS-01.  A config with block_size 512 and block_count 32,768 passes every
 * one of them and mounts a filesystem whose geometry no NeurOne document
 * describes.
 *
 * np_lfs_config_validate() is that missing half.  It is the check L-5 names, and
 * the OI-LOG-05..07 mount glue must call it before lfs_mount().
 *
 * ── Which instance ────────────────────────────────────────────────────────────
 * The CONFIG partition only (partition 4, 16 MiB, NP_CONFIG_SIZE_LBA).  The
 * UHDR and SHDR instances are np_lfs_log_instance.h (OI-LFS-05, closed).
 * Nothing here may be reused for them by analogy: block_count alone differs by
 * three orders of magnitude, which changes what lookahead_size can mean.
 *
 * ── CORRECTION (NP-SOUP-LFS-001 Rev 4 §13.1.2) — read before the next block ──
 * This header was written believing EMMC-FS-01 states five Config parameters
 * and is silent on the rest.  It is not: NP-FW-EMMC-001 §5.2 states all twelve
 * for Config (and for UHDR and SHDR), including cache_size 512,
 * lookahead_size 64, block_cycles 200, name_max 64 and attr_max 256 — and the
 * values below differ on all five.  Separately, the specified read/prog 256 is
 * below the 512-byte XTS data unit (EMMC-UHDR-05), and under a read-modify-
 * write tear it loses committed data.  Both are OI-LFS-10.
 *
 * ── OI-LFS-10, first half DECIDED 2026-09-24 (NP-SOUP-LFS-001 Rev 5 §13.8) ──
 * read_size and prog_size are 512, the XTS data unit, on the principal's
 * decision — the same deviation the log instances take (ECR-EMMC-002, now
 * extended to the Config column).  cache_size follows to 512 because lfs_init()
 * requires it to be a multiple of prog_size; 512 is also EMMC-FS-01's own
 * Config value, so that field now agrees with the table.
 *
 * ── OI-LFS-10 CLOSED 2026-09-24 (NP-SOUP-LFS-001 Rev 6 §13.9) ────────────────
 * The remaining fields take EMMC-FS-01's Config values, on the principal's
 * decision: lookahead_size 64, block_cycles 200, name_max 64, attr_max 256,
 * and metadata_max 4,096 stated explicitly.  Every parameter of this instance
 * now equals EMMC-FS-01's Config column — read_size/prog_size included since
 * ECR-EMMC-002 was applied (NP-FW-EMMC-001 Rev 3, 2026-09-24).  Where the Rev 2 reasoning for a superseded value is
 * kept below, it is marked as superseded and kept as the record of why.
 */

#ifndef NP_LFS_INSTANCE_H
#define NP_LFS_INSTANCE_H

#include "np_hub_types.h"
#include "lfs.h"

/* ── The five EMMC-FS-01 owns (claim L-5) ─────────────────────────────────────
 * These are NOT NeurOne's to choose.  Changing one is a change to
 * NP-FW-EMMC-001, raised as an ECR, not an edit here — and it relocates the
 * ukmd.rec record, whose loss makes a user's UHDR permanently unmountable with
 * no NeurOne-held second copy (NP-FW-NVRAM-001 §3.3.1.1).
 *
 * block_count 4,096 x block_size 4,096 = 16,777,216 B = the whole partition.
 * There is no room inside it for anything the filesystem does not own; that is
 * the arithmetic behind D-21 and the reason EMMC-CFG-02's raw-write region is
 * void.
 */
/* read_size / prog_size: 512 — EMMC-FS-01 Rev 3 (Rev 2 printed 256; ECR-EMMC-002
 * amended it).  A program smaller
 * than the 512-byte XTS data unit (EMMC-UHDR-05) makes the encryption layer
 * read-modify-write the whole unit, and a power loss inside that rewrite
 * damages bytes littlefs already committed (NP-SOUP-LFS-001 §13.1.3, shown by
 * sweep: a durable Map 3 record lost).  OI-LFS-10, ECR-EMMC-002. */
#define NP_LFS_CFG_READ_SIZE        512u
#define NP_LFS_CFG_PROG_SIZE        512u
#define NP_LFS_CFG_BLOCK_SIZE       4096u
#define NP_LFS_CFG_BLOCK_COUNT      4096u
#define NP_LFS_CFG_FILE_MAX         65536u

/* ── The four this header believed EMMC-FS-01 does not state — it does; see the
 *    CORRECTION above and OI-LFS-10.  The reasoning below is kept as written. ─
 *
 * cache_size 512.  Must be a multiple of read_size and prog_size and a factor of
 * block_size (lfs_init).  512 is the smallest value satisfying all three now
 * that prog_size is 512 (it was 256 until OI-LFS-10), and it is EMMC-FS-01's
 * own Config value.  Size is what it costs: littlefs holds one read cache, one program cache, and
 * one cache per OPEN FILE, all of which are static here.  A larger cache buys
 * fewer block accesses on sequential reads that this device does not do — the
 * Config partition's traffic is a 14,012-byte blob and small replicated records
 * (it was 32-byte journal appends until the Map 3 journal was removed,
 * OI-NVRAM-21).
 * It also bounds inline_max, so small files live in metadata.  inline_max is
 * min(cache_size, attr_max, block_size/8) = min(512, 256, 512) = 256 B since
 * attr_max took EMMC-FS-01's 256: ukmd.rec's 208-byte replica envelope and the
 * other small replicated records are inlineable, which is the cheap case for
 * the records the design rewrites most.  (Map 3's 32-byte journal records were
 * the other case until the journal was removed, OI-NVRAM-21; Map 3 is now the
 * 12,288-byte module usage record, NP-FW-NVRAM-001 §3.3.1.6.)
 *
 * lookahead_size 64 (EMMC-FS-01; was 512 until OI-LFS-10).  The lookahead
 * buffer is a bitmap, one bit per block, so 64 B covers 512 blocks — 2 MiB,
 * one eighth of the partition — and the allocator traverses the filesystem
 * once per 512 blocks allocated.  On this partition a traversal is cheap: the
 * Config instance holds a handful of files, a 14 KiB blob the largest, so the
 * traversal reads a few metadata pairs and a few CTZ pointers.  The Rev 2
 * argument for 512 (single-pass allocation) was sound and is outweighed by
 * agreement with the specification, not refuted.
 *
 * block_cycles 200 (EMMC-FS-01; was 500 until OI-LFS-10).  Still set
 * EXPLICITLY, as NP-SOUP-LFS-001 §7.3 requires.  Rev 2's argument for 500 is
 * below:  Set EXPLICITLY, as NP-SOUP-LFS-001 §7.3 requires, because
 * the two adjacent values are both wrong: 0 is rejected outright by lfs_init(),
 * and -1 DISABLES block-level wear levelling — which is claim L-6, the claim
 * EMMC-HW-01's 30,000 P/E budget is spent against.  500 is the midpoint of
 * upstream's suggested 100-1000: lower values move metadata more often (more
 * writes, more even wear), higher values fewer.  With 4,096 blocks and the write
 * volumes in NP-FW-NVRAM-001 §3.5, neither end of the range binds, so the
 * midpoint is chosen for having no argument against it rather than for a
 * calculation this data does not support.
 *
 * Static buffers.  LFS_NO_MALLOC is in force (np_lfs_config.h), so all three
 * buffers are supplied here from .bss.  1,088 B total, plus 512 B per open file
 * that the caller owns.
 *
 * name_max 64, attr_max 256, metadata_max 4,096 (EMMC-FS-01; unset until
 * OI-LFS-10, i.e. littlefs's 255 / 1,022 / block_size).  littlefs writes
 * name_max and attr_max into the superblock at format and refuses a mount whose
 * config is smaller than the disk's, so these are stated and validated rather
 * than defaulted.  The longest Config path component is "ukmd.rec" (8 B).
 */
#define NP_LFS_CFG_CACHE_SIZE       512u
#define NP_LFS_CFG_LOOKAHEAD_SIZE   64u
#define NP_LFS_CFG_BLOCK_CYCLES     200
#define NP_LFS_CFG_NAME_MAX         64u
#define NP_LFS_CFG_ATTR_MAX         256u
#define NP_LFS_CFG_METADATA_MAX     4096u

/* Per-file cache size for lfs_file_opencfg().  LFS_NO_MALLOC means lfs_file_open()
 * cannot be used at all; every open must carry a caller-owned buffer of exactly
 * this size.  It is cache_size by definition, named separately so the glue reads
 * as the requirement rather than as a coincidence. */
#define NP_LFS_FILE_BUFFER_SIZE     NP_LFS_CFG_CACHE_SIZE

/* Total static RAM this instance costs, for the RAM budget in
 * NP-SW-CI-001 §4.10 and §4.16: read cache + program cache + lookahead. */
#define NP_LFS_STATIC_RAM_BYTES \
    (NP_LFS_CFG_CACHE_SIZE + NP_LFS_CFG_CACHE_SIZE + NP_LFS_CFG_LOOKAHEAD_SIZE)

/*
 * Fill the EMMC-FS-01-owned fields of `cfg`, and point its three buffer members
 * at this module's static storage.
 *
 * What it deliberately does NOT touch, because none of it is this module's to
 * decide: context, read/prog/erase/sync (OI-LOG-05..07, the platform block-device
 * glue over the XTS-mounted partition) and lock/unlock (LFS_THREADSAFE — the
 * caller's mutex).  erase() on the eMMC is a NO-OP — littlefs leaves an erased
 * block's state undefined, and the power-loss sweeps pass with an erase that
 * never touches the medium (NP-SOUP-LFS-001 §13.11, OI-LFS-07).  The caller sets those, then calls np_lfs_config_validate().
 *
 * Returns NP_HUB_ERR_INVALID_ARG if cfg is NULL, otherwise NP_HUB_OK.
 */
np_hub_status_t np_lfs_config_apply(struct lfs_config *cfg);

/*
 * The mount-time assertion NP-SOUP-LFS-001 §7.3 asks for.  Call it immediately
 * before lfs_mount()/lfs_format() and refuse to mount on anything but NP_HUB_OK.
 *
 * Checks, in this order:
 *   1. every EMMC-FS-01 parameter equals the value above    → L-5
 *   2. block_cycles is the value above, and in particular is neither 0 nor -1
 *   3. the three static buffers are non-NULL                → LFS_NO_MALLOC is
 *      actually satisfied rather than silently falling through to LFS_ERR_NOMEM
 *   4. read/prog/erase/sync are non-NULL                    → the glue is bound
 *   5. lock/unlock are non-NULL                             → LFS_THREADSAFE
 *      calls them on the first API call; NULL here is a hard fault, not an error
 *
 * Returns NP_HUB_OK, or NP_HUB_ERR_INVALID_ARG for a NULL cfg, or
 * NP_HUB_ERR_BAD_VERSION for a configuration that is not this one — "the media
 * geometry is not the geometry this firmware was specified against" is a version
 * disagreement, and it is reported as one rather than flattened into GENERIC.
 */
np_hub_status_t np_lfs_config_validate(const struct lfs_config *cfg);

#endif /* NP_LFS_INSTANCE_H */
