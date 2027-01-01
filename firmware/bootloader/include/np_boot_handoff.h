/*
 * NeurOne Bootloader — what the bootloader hands the application at the jump
 * OI-PRIV-32 (NP-PRIV-ANALYSIS-004); REQ-SW02-15 (d), (e) (NP-SW-001 §5.2.2)
 *
 * ── Why it exists ───────────────────────────────────────────────────────────
 *
 * Every read and write of the rollback floor needs the RPMB key, and whoever
 * holds the key can write a lower floor. So only the bootloader reads or
 * raises the floor (the principal, 2026-12-20, accepting
 * docs/human-input/oi-priv-32-rpmb-key-source.md §2.3). The application still
 * wants to refuse an older image before it spends minutes downloading it, so
 * the bootloader writes the floor it read into this block just before it jumps.
 *
 * ── What the value is worth ─────────────────────────────────────────────────
 *
 * ADVISORY ONLY. The block is ordinary RAM: the application can read it and
 * can also overwrite it. Nothing in the bootloader ever reads it back. The
 * floor is enforced where the key is: np_ota_handle_boot_verification() (the
 * trial of a staged bank) and np_ota_bl_verify_scratch() (USB DFU) read the
 * floor from the RPMB themselves. An application that lies to itself about
 * the floor can at most stage an image the bootloader then refuses.
 *
 * ── Where ───────────────────────────────────────────────────────────────────
 *
 * The last 64 bytes of the STM32N657's first-stage image space: 0x341FFFC0, in
 * AXISRAM2. The application is linked into AXISRAM1 and DTCM (app_stm32n657.ld)
 * and never writes the bootloader's space, so nothing it runs overwrites the
 * block before it reads it. The bootloader linker script reserves the address as
 * a NOLOAD section and asserts it, so the bootloader can neither grow into it nor
 * move it. The hardware erases AXISRAM2 on a system reset (RM0486 Rev 5 Table 34,
 * p. 291), so a block from an earlier boot is never found there.
 * Why 64 bytes: the record is 24, and the rest is spare for a later field.
 *
 * ── The record ──────────────────────────────────────────────────────────────
 *
 * Six words: magic; layout (NP_BOOT_HANDOFF_FORMAT << 16 | the record's size
 * in bytes); status; floor; flags; and a check word, ~(magic ^ layout ^ status
 * ^ floor ^ flags), so that RAM left over from an earlier boot or never written
 * reads as "no floor", not as a floor. The layout word is in the check, and a
 * reader takes nothing from a record whose layout is not the one it was built
 * for: a reader of another format then reads "no floor" and "image unknown",
 * never a status or flag it would misread (status 3 and the flags word were
 * added at format 2; format 1 was the 16-byte record of magic, status, floor
 * and check). The application treats anything but a sealed record that
 * reports a floor as "floor unknown" and refuses every image in its own check,
 * as the bootloader would (REQ-SW02-15 (b)). The status says both whether the
 * floor was read and where the image handed over stands against it, so the
 * two cannot disagree under one seal (REQ-SW02-24 (f)).
 */
#ifndef NP_BOOT_HANDOFF_H
#define NP_BOOT_HANDOFF_H

#include <stdbool.h>
#include <stdint.h>
#include "../../common/include/np_shared_constants.h"  /* NP_BOOT_HANDOFF_ADDR, _MAGIC */

#define NP_BOOT_HANDOFF_SLOT_SIZE       64U
#define NP_BOOT_HANDOFF_FLOOR_READ      1U             /* `floor` is the RPMB floor   */
#define NP_BOOT_HANDOFF_FLOOR_UNREADABLE 2U            /* the store failed: no floor  */
/* `floor` is the RPMB floor, and the image handed over is BELOW it: no bank at */
/* or above the floor would boot, so the best bank that verifies did (option C */
/* of docs/human-input/oi-priv-32-normal-boot-floor.md, the principal,         */
/* 2026-12-20; REQ-SW02-24 (f)). The application reports the fault and refuses */
/* stimulation sessions until a current image is installed (Q2.2 (b)).          */
#define NP_BOOT_HANDOFF_FLOOR_READ_BELOW 3U

/* Format 2 (REQ-SW02-24 (f), (h)): the layout word and the flags word. */
#define NP_BOOT_HANDOFF_FORMAT          2U
/* The image handed over is a candidate whose OTA trial failed (its durable
 * trial-failed record holds, np_bank_commit.h): no other bank verified, so it
 * booted as the last resort (REQ-SW02-24 (h)). */
#define NP_BOOT_HANDOFF_FLAG_TRIAL_FAILED  (1UL << 0U)

typedef struct {
    uint32_t magic;
    uint32_t layout;
    uint32_t status;
    uint32_t floor;
    uint32_t flags;
    uint32_t check;
} np_boot_handoff_t;

#define NP_BOOT_HANDOFF_LAYOUT  ((NP_BOOT_HANDOFF_FORMAT << 16) | (uint32_t)sizeof(np_boot_handoff_t))

typedef char _np_boot_handoff_size_check[(sizeof(np_boot_handoff_t) <= NP_BOOT_HANDOFF_SLOT_SIZE) ? 1 : -1];

/* The block. On the device, the object in the .np_boot_handoff section
 * (np_boot_handoff.c, bootloader); an application reaches the same address
 * through NP_BOOT_HANDOFF_ADDR. Host tests define their own. */
np_boot_handoff_t *np_boot_handoff_slot(void);

static inline uint32_t np_boot_handoff_check(uint32_t magic, uint32_t layout, uint32_t status,
                                             uint32_t floor, uint32_t flags)
{
    return ~(magic ^ layout ^ status ^ floor ^ flags);
}

static inline bool np_boot_handoff_status_has_floor(uint32_t status)
{
    return status == NP_BOOT_HANDOFF_FLOOR_READ || status == NP_BOOT_HANDOFF_FLOOR_READ_BELOW;
}

/* Bootloader side: write the block. `floor` is ignored unless status is
 * NP_BOOT_HANDOFF_FLOOR_READ or _FLOOR_READ_BELOW (it is stored as 0 then,
 * and means nothing). */
static inline void np_boot_handoff_seal_flags(np_boot_handoff_t *h, uint32_t status, uint32_t floor,
                                              uint32_t flags)
{
    volatile np_boot_handoff_t *v = h;
    uint32_t f = np_boot_handoff_status_has_floor(status) ? floor : 0U;
    v->magic  = NP_BOOT_HANDOFF_MAGIC;
    v->layout = NP_BOOT_HANDOFF_LAYOUT;
    v->status = status;
    v->floor  = f;
    v->flags  = flags;
    v->check  = np_boot_handoff_check(NP_BOOT_HANDOFF_MAGIC, NP_BOOT_HANDOFF_LAYOUT, status, f, flags);
}

static inline void np_boot_handoff_seal(np_boot_handoff_t *h, uint32_t status, uint32_t floor)
{
    np_boot_handoff_seal_flags(h, status, floor, 0U);
}

/* A sealed record of this layout: its fields, or false. */
static inline bool np_boot_handoff_open(const np_boot_handoff_t *h, uint32_t *status, uint32_t *floor,
                                        uint32_t *flags)
{
    if (h == 0) {
        return false;
    }
    const volatile np_boot_handoff_t *v = h;
    uint32_t magic = v->magic, layout = v->layout, st = v->status, f = v->floor, fl = v->flags, check = v->check;
    if (magic != NP_BOOT_HANDOFF_MAGIC || layout != NP_BOOT_HANDOFF_LAYOUT ||
        check != np_boot_handoff_check(magic, layout, st, f, fl)) {
        return false;
    }
    *status = st; *floor = f; *flags = fl;
    return true;
}

/* Application side: a block the bootloader wrote (its magic) in a layout this
 * reader was not built for. Its status cannot be read, so it cannot show the
 * image is not below the floor: a reader that must not hide a boot below the
 * floor treats it as below (REQ-SW02-24 (g); np_image_floor.h). A block never
 * written (no magic) is not foreign. */
static inline bool np_boot_handoff_layout_foreign(const np_boot_handoff_t *h)
{
    if (h == 0) {
        return false;
    }
    const volatile np_boot_handoff_t *v = h;
    return v->magic == NP_BOOT_HANDOFF_MAGIC && v->layout != NP_BOOT_HANDOFF_LAYOUT;
}

/* Application side: true, with *floor set, only for a sealed record of this
 * layout that reports a floor read from the RPMB. Anything else (never
 * written, stale, torn, another layout, or "unreadable") is false: the caller
 * has no floor. */
static inline bool np_boot_handoff_floor(const np_boot_handoff_t *h, uint32_t *floor)
{
    uint32_t st, f, fl;
    if (floor == 0 || !np_boot_handoff_open(h, &st, &f, &fl) || !np_boot_handoff_status_has_floor(st)) {
        return false;
    }
    *floor = f;
    return true;
}

/* Application side: true when a sealed record of this layout says the image
 * handed over is a candidate whose trial failed, booted as the last resort
 * (REQ-SW02-24 (h)). */
static inline bool np_boot_handoff_trial_failed(const np_boot_handoff_t *h)
{
    uint32_t st, f, fl;
    return np_boot_handoff_open(h, &st, &f, &fl) && (fl & NP_BOOT_HANDOFF_FLAG_TRIAL_FAILED) != 0U;
}

/* Application side: where the running image stands against the floor. */
typedef enum {
    NP_BOOT_IMAGE_FLOOR_UNKNOWN = 0,  /* no sealed record, or the floor was unreadable */
    NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR,  /* sealed, floor read, image at or above it      */
    NP_BOOT_IMAGE_BELOW_FLOOR,        /* sealed, floor read, image below it            */
} np_boot_image_floor_t;

/* What the bootloader said about the image it handed over (REQ-SW02-24 (f)).
 * UNKNOWN covers both an unreadable floor, which boots normally (Q2.1 (a)),
 * and a block that is not sealed; what the application does with UNKNOWN is
 * the application's rule, not this header's. ADVISORY like the floor: the
 * application can overwrite this RAM. */
static inline np_boot_image_floor_t np_boot_handoff_image_vs_floor(const np_boot_handoff_t *h)
{
    uint32_t st, f, fl;
    if (!np_boot_handoff_open(h, &st, &f, &fl)) {
        return NP_BOOT_IMAGE_FLOOR_UNKNOWN;
    }
    if (st == NP_BOOT_HANDOFF_FLOOR_READ)       return NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR;
    if (st == NP_BOOT_HANDOFF_FLOOR_READ_BELOW) return NP_BOOT_IMAGE_BELOW_FLOOR;
    return NP_BOOT_IMAGE_FLOOR_UNKNOWN;
}

#endif /* NP_BOOT_HANDOFF_H */
