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
 * The last 64 bytes of the bootloader's 64 KiB window of OCRAM2, directly
 * below the application's staging area: 0x2020FFC0. The application is linked
 * into DTCM and the staging area (app_imxrt1062.ld) and never addresses the
 * bootloader's window, so nothing it runs overwrites the block before it reads
 * it. The bootloader linker script reserves the address as a NOLOAD section
 * and asserts it, so the bootloader can neither grow into it nor move it.
 * Why 64 bytes: the record is 16; the rest is spare for a later field, and a
 * 64-byte slot keeps it off the 2 KiB-aligned USB queue heads below it.
 *
 * ── The record ──────────────────────────────────────────────────────────────
 *
 * Four words: magic, status, floor, and a check word (~(magic ^ status ^
 * floor)) so that RAM left over from an earlier boot or never written reads as
 * "no floor", not as a floor. The application treats anything but a sealed
 * record with status NP_BOOT_HANDOFF_FLOOR_READ as "floor unknown" and refuses
 * every image in its own check, as the bootloader would (REQ-SW02-15 (b)).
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

typedef struct {
    uint32_t magic;
    uint32_t status;
    uint32_t floor;
    uint32_t check;
} np_boot_handoff_t;

/* The block. On the device, the object in the .np_boot_handoff section
 * (np_boot_handoff.c, bootloader); an application reaches the same address
 * through NP_BOOT_HANDOFF_ADDR. Host tests define their own. */
np_boot_handoff_t *np_boot_handoff_slot(void);

static inline uint32_t np_boot_handoff_check(uint32_t magic, uint32_t status, uint32_t floor)
{
    return ~(magic ^ status ^ floor);
}

static inline bool np_boot_handoff_status_has_floor(uint32_t status)
{
    return status == NP_BOOT_HANDOFF_FLOOR_READ || status == NP_BOOT_HANDOFF_FLOOR_READ_BELOW;
}

/* Bootloader side: write the block. `floor` is ignored unless status is
 * NP_BOOT_HANDOFF_FLOOR_READ or _FLOOR_READ_BELOW (it is stored as 0 then,
 * and means nothing). */
static inline void np_boot_handoff_seal(np_boot_handoff_t *h, uint32_t status, uint32_t floor)
{
    volatile np_boot_handoff_t *v = h;
    uint32_t f = np_boot_handoff_status_has_floor(status) ? floor : 0U;
    v->magic  = NP_BOOT_HANDOFF_MAGIC;
    v->status = status;
    v->floor  = f;
    v->check  = np_boot_handoff_check(NP_BOOT_HANDOFF_MAGIC, status, f);
}

/* Application side: true, with *floor set, only for a sealed record that
 * reports a floor read from the RPMB. Anything else (never written, stale,
 * torn, or "unreadable") is false: the caller has no floor. */
static inline bool np_boot_handoff_floor(const np_boot_handoff_t *h, uint32_t *floor)
{
    if (h == 0 || floor == 0) {
        return false;
    }
    const volatile np_boot_handoff_t *v = h;
    uint32_t magic = v->magic, status = v->status, f = v->floor, check = v->check;
    if (magic != NP_BOOT_HANDOFF_MAGIC ||
        !np_boot_handoff_status_has_floor(status) ||
        check != np_boot_handoff_check(magic, status, f)) {
        return false;
    }
    *floor = f;
    return true;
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
    if (h == 0) {
        return NP_BOOT_IMAGE_FLOOR_UNKNOWN;
    }
    const volatile np_boot_handoff_t *v = h;
    uint32_t magic = v->magic, status = v->status, f = v->floor, check = v->check;
    if (magic != NP_BOOT_HANDOFF_MAGIC || check != np_boot_handoff_check(magic, status, f)) {
        return NP_BOOT_IMAGE_FLOOR_UNKNOWN;
    }
    if (status == NP_BOOT_HANDOFF_FLOOR_READ)       return NP_BOOT_IMAGE_AT_OR_ABOVE_FLOOR;
    if (status == NP_BOOT_HANDOFF_FLOOR_READ_BELOW) return NP_BOOT_IMAGE_BELOW_FLOOR;
    return NP_BOOT_IMAGE_FLOOR_UNKNOWN;
}

#endif /* NP_BOOT_HANDOFF_H */
