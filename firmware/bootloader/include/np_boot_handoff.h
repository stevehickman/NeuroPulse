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
 * ── The record (format 2) ──────────────────────────────────────────────────
 *
 * Six words: magic, layout, status, floor, image, and a check word (~ of the
 * XOR of the other five) so that RAM left over from an earlier boot or never
 * written reads as "no record", not as a floor. `layout` is
 * NP_BOOT_HANDOFF_LAYOUT, the format number and the record's size in bytes:
 * a reader built against another format finds a different word and reads
 * nothing, so the two sides cannot disagree silently about where a field is.
 * Format 1 (#1495, never released) had no layout word and no `image`.
 *
 *   status  NP_BOOT_HANDOFF_FLOOR_READ: `floor` is the highest floor the
 *           bootloader read from the RPMB this boot; _UNREADABLE: no read
 *           succeeded and `floor` is 0, meaning nothing.
 *   image   what the image handed over is against that floor (OI-PRIV-32,
 *           REQ-SW02-15 (g); the principal, 2026-12-20, option C):
 *             NP_BOOT_IMAGE_AT_OR_ABOVE  its signed version is >= the floor
 *             NP_BOOT_IMAGE_BELOW_FLOOR  it is below the floor: no bank at or
 *                                        above the floor booted, and the best
 *                                        bank that verifies was handed over
 *             NP_BOOT_IMAGE_FLOOR_UNKNOWN the floor could not be read, so the
 *                                        bootloader booted what verifies, as
 *                                        it did before the floor existed
 *           The seal keeps the two fields consistent: FLOOR_UNKNOWN exactly
 *           when status is _UNREADABLE.
 *
 * ── Why "floor unknown" is a value of its own ───────────────────────────────
 *
 * The principal ruled that a boot whose floor cannot be read behaves as
 * option A and is NOT "below the floor", so the hub must not refuse sessions
 * on it: it cannot be BELOW. It cannot be AT_OR_ABOVE either: that value is a
 * claim the bootloader checked, and every unit reads FLOOR_UNKNOWN today (the
 * RPMB key source is a failing stub, np_rpmb_key_get), so folding it into
 * AT_OR_ABOVE would report every unit as running a current image with no
 * evidence, and would leave nothing to tell the two apart once the key source
 * is built. Three values, read from one word, also leave the hub nothing to
 * combine wrongly.
 *
 * ── What the image status is worth ──────────────────────────────────────────
 *
 * Like the floor, it is written by the bootloader into ordinary RAM and read
 * by the image it describes. An image below the floor is a signed NeurOne
 * release, so it acts on the status only if it was built with this code; an
 * image cannot be forged to ignore it, because it would not verify. The
 * stimulation interlocks never depend on it: the safety MCU owns every
 * enable line (CLAUDE.md §4.2).
 */
#ifndef NP_BOOT_HANDOFF_H
#define NP_BOOT_HANDOFF_H

#include <stdbool.h>
#include <stdint.h>
#include "../../common/include/np_shared_constants.h"  /* NP_BOOT_HANDOFF_ADDR, _MAGIC */

#define NP_BOOT_HANDOFF_SLOT_SIZE       64U
#define NP_BOOT_HANDOFF_FORMAT          2U
#define NP_BOOT_HANDOFF_FLOOR_READ      1U             /* `floor` is the RPMB floor   */
#define NP_BOOT_HANDOFF_FLOOR_UNREADABLE 2U            /* the store failed: no floor  */

/* The `image` word (and np_boot_handoff_image()'s result). */
#define NP_BOOT_IMAGE_AT_OR_ABOVE       1U
#define NP_BOOT_IMAGE_BELOW_FLOOR       2U
#define NP_BOOT_IMAGE_FLOOR_UNKNOWN     3U

typedef struct {
    uint32_t magic;
    uint32_t layout;
    uint32_t status;
    uint32_t floor;
    uint32_t image;
    uint32_t check;
} np_boot_handoff_t;

/* Format in the high half, size in the low half. */
#define NP_BOOT_HANDOFF_LAYOUT  ((NP_BOOT_HANDOFF_FORMAT << 16) | (uint32_t)sizeof(np_boot_handoff_t))

typedef char _np_boot_handoff_size_check[(sizeof(np_boot_handoff_t) == 24U) ? 1 : -1];
typedef char _np_boot_handoff_slot_check[(sizeof(np_boot_handoff_t) <= NP_BOOT_HANDOFF_SLOT_SIZE) ? 1 : -1];

/* The block. On the device, the object in the .np_boot_handoff section
 * (np_boot_handoff.c, bootloader); an application reaches the same address
 * through NP_BOOT_HANDOFF_ADDR. Host tests define their own. */
np_boot_handoff_t *np_boot_handoff_slot(void);

static inline uint32_t np_boot_handoff_check(uint32_t magic, uint32_t layout, uint32_t status,
                                             uint32_t floor, uint32_t image)
{
    return ~(magic ^ layout ^ status ^ floor ^ image);
}

/* Bootloader side: write the block. `floor` is ignored unless status is
 * NP_BOOT_HANDOFF_FLOOR_READ (it is stored as 0 then, and means nothing), and
 * so is `image`: with no floor the image is NP_BOOT_IMAGE_FLOOR_UNKNOWN. With a
 * floor, an `image` that is not AT_OR_ABOVE is stored as BELOW_FLOOR, so no
 * value a caller passes can claim more than "at or above" was checked. */
static inline void np_boot_handoff_seal(np_boot_handoff_t *h, uint32_t status, uint32_t floor,
                                        uint32_t image)
{
    volatile np_boot_handoff_t *v = h;
    uint32_t st = (status == NP_BOOT_HANDOFF_FLOOR_READ) ? NP_BOOT_HANDOFF_FLOOR_READ
                                                         : NP_BOOT_HANDOFF_FLOOR_UNREADABLE;
    uint32_t f  = (st == NP_BOOT_HANDOFF_FLOOR_READ) ? floor : 0U;
    uint32_t im = (st != NP_BOOT_HANDOFF_FLOOR_READ)   ? NP_BOOT_IMAGE_FLOOR_UNKNOWN
                : (image == NP_BOOT_IMAGE_AT_OR_ABOVE) ? NP_BOOT_IMAGE_AT_OR_ABOVE
                                                       : NP_BOOT_IMAGE_BELOW_FLOOR;
    v->magic  = NP_BOOT_HANDOFF_MAGIC;
    v->layout = NP_BOOT_HANDOFF_LAYOUT;
    v->status = st;
    v->floor  = f;
    v->image  = im;
    v->check  = np_boot_handoff_check(NP_BOOT_HANDOFF_MAGIC, NP_BOOT_HANDOFF_LAYOUT, st, f, im);
}

/* A sealed record of this format, read once into *out. */
static inline bool np_boot_handoff_read(const np_boot_handoff_t *h, np_boot_handoff_t *out)
{
    if (h == 0 || out == 0) {
        return false;
    }
    const volatile np_boot_handoff_t *v = h;
    out->magic = v->magic; out->layout = v->layout; out->status = v->status;
    out->floor = v->floor; out->image  = v->image;  out->check  = v->check;
    if (out->magic != NP_BOOT_HANDOFF_MAGIC || out->layout != NP_BOOT_HANDOFF_LAYOUT ||
        out->check != np_boot_handoff_check(out->magic, out->layout, out->status, out->floor, out->image)) {
        return false;
    }
    /* The seal never writes an inconsistent pair; a record that holds one was not sealed. */
    if (out->status == NP_BOOT_HANDOFF_FLOOR_READ) {
        return out->image == NP_BOOT_IMAGE_AT_OR_ABOVE || out->image == NP_BOOT_IMAGE_BELOW_FLOOR;
    }
    return out->status == NP_BOOT_HANDOFF_FLOOR_UNREADABLE && out->floor == 0U &&
           out->image == NP_BOOT_IMAGE_FLOOR_UNKNOWN;
}

/* Application side: true, with *floor set, only for a sealed record that
 * reports a floor read from the RPMB. Anything else (never written, stale,
 * torn, another format, or "unreadable") is false: the caller has no floor. */
static inline bool np_boot_handoff_floor(const np_boot_handoff_t *h, uint32_t *floor)
{
    np_boot_handoff_t r;
    if (floor == 0 || !np_boot_handoff_read(h, &r) || r.status != NP_BOOT_HANDOFF_FLOOR_READ) {
        return false;
    }
    *floor = r.floor;
    return true;
}

/* Application side: the image status. A block that is not a sealed record of
 * this format reads as NP_BOOT_IMAGE_FLOOR_UNKNOWN: nothing says the image is
 * below the floor, so the unit behaves as with an unreadable floor (option A),
 * which is what the principal ruled for a floor nobody could read. Only this
 * bootloader writes the block, before any application code runs, so a missing
 * record means an image started some other way (a debugger), not an attack. */
static inline uint32_t np_boot_handoff_image(const np_boot_handoff_t *h)
{
    np_boot_handoff_t r;
    return np_boot_handoff_read(h, &r) ? r.image : NP_BOOT_IMAGE_FLOOR_UNKNOWN;
}

#endif /* NP_BOOT_HANDOFF_H */
