/*
 * NeurOne Bootloader — where the rollback floor lives in the RPMB, and its record
 * OI-PRIV-32 (NP-PRIV-ANALYSIS-004); REQ-SW02-16 (NP-SW-001 §5.2.2)
 *
 * ── Where ───────────────────────────────────────────────────────────────────
 *
 * RPMB half-sector (256-byte unit) address 0, the record at byte 0 of its data.
 * Why address 0: it is the one address every RPMB has. The RPMB's size is
 * 128 KiB × RPMB_SIZE_MULT (EXT_CSD[168]), and a device with an RPMB reports
 * at least 1, so addresses 0 to 511 always exist; any other fixed address would
 * rest on a figure of a part that is not selected (OI-EMMC2-03). The floor is
 * the only thing the design keeps in the RPMB, so nothing else claims it. If a
 * second RPMB record is ever added it takes another address and this one stays.
 * Why byte 0: the record is 12 bytes and the frame carries the whole 256-byte
 * half-sector authenticated, so its position inside it buys nothing either way.
 * (The RPMB_SIZE_MULT minimum is part of OI-SW02-02's check of JESD84-B51.)
 *
 * ── The record (big-endian, the rest of the 256 bytes zero) ─────────────────
 *
 *   [0..3]   magic  0x4E505246 "NPRF"
 *   [4..5]   format 1 or 2
 *   [6..7]   0
 *   [8..11]  floor: the signed firmware version (np_image_header_t.version)
 *   [12..43] format 2: the SHA-256 of the last confirmed image (its header's
 *            image_sha256), which the normal boot runs (REQ-SW02-24 (i),
 *            option D of docs/human-input/oi-priv-32-normal-boot-floor.md);
 *            format 1: 0, no image recorded (as is a format 2 field of all
 *            0 or all 0xFF, which no image hashes to in practice)
 *   [44..255] 0
 *
 * Why the image is in the floor's record and not a record of its own: an RPMB
 * write of one half-sector is atomic, so the floor and the image it was raised
 * for change together.  Two records would let a power cut leave a floor raised
 * for one image and the recorded image another (OI-PRIV-32 option D).
 *
 * A half-sector that is not exactly such a record — never written (an RPMB
 * whose key is programmed but which holds no floor), or written by something
 * else — is an error, never floor 0, so it refuses every image like a blank or
 * wrong-key RPMB. The bootloader therefore never writes the first record: it
 * raises an existing floor only. The first record is written once, at
 * manufacture, after the key is programmed, by the factory step that programs
 * the key (encoded with np_rollback_rpmb_encode(), format 1: the factory
 * image is recorded by its first confirmation).  The bootloader writes format
 * 2 from its first confirmation on, and never writes format 1 over format 2.
 */
#ifndef NP_ROLLBACK_RPMB_H
#define NP_ROLLBACK_RPMB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "np_emmc_rpmb.h"

#define NP_ROLLBACK_RPMB_ADDRESS    0U
#define NP_ROLLBACK_RPMB_MAGIC      0x4E505246UL   /* "NPRF" */
#define NP_ROLLBACK_RPMB_FORMAT     1U   /* floor only, as the factory writes it */
#define NP_ROLLBACK_RPMB_FORMAT_IMAGE 2U /* floor and the confirmed image's SHA-256 */
#define NP_ROLLBACK_RPMB_OFF_MAGIC  0U
#define NP_ROLLBACK_RPMB_OFF_FORMAT 4U
#define NP_ROLLBACK_RPMB_OFF_FLOOR  8U
#define NP_ROLLBACK_RPMB_OFF_IMAGE  12U
#define NP_ROLLBACK_RPMB_IMAGE_LEN  32U
#define NP_ROLLBACK_RPMB_RECORD_LEN 12U  /* format 1 */
#define NP_ROLLBACK_RPMB_RECORD_LEN_IMAGE (NP_ROLLBACK_RPMB_OFF_IMAGE + NP_ROLLBACK_RPMB_IMAGE_LEN)

static inline void np_rollback_rpmb_encode(uint32_t floor, uint8_t data[NP_RPMB_DATA_SIZE])
{
    for (uint32_t i = 0U; i < NP_RPMB_DATA_SIZE; i++) {
        data[i] = 0U;
    }
    np_rpmb_put32(data, NP_ROLLBACK_RPMB_OFF_MAGIC, (uint32_t)NP_ROLLBACK_RPMB_MAGIC);
    np_rpmb_put16(data, NP_ROLLBACK_RPMB_OFF_FORMAT, (uint16_t)NP_ROLLBACK_RPMB_FORMAT);
    np_rpmb_put32(data, NP_ROLLBACK_RPMB_OFF_FLOOR, floor);
}

/* Format 2: the floor and the confirmed image's SHA-256 (REQ-SW02-24 (i)). */
static inline void np_rollback_rpmb_encode_image(uint32_t floor, const uint8_t image[NP_ROLLBACK_RPMB_IMAGE_LEN],
                                                 uint8_t data[NP_RPMB_DATA_SIZE])
{
    np_rollback_rpmb_encode(floor, data);
    np_rpmb_put16(data, NP_ROLLBACK_RPMB_OFF_FORMAT, (uint16_t)NP_ROLLBACK_RPMB_FORMAT_IMAGE);
    for (uint32_t i = 0U; i < NP_ROLLBACK_RPMB_IMAGE_LEN; i++) {
        data[NP_ROLLBACK_RPMB_OFF_IMAGE + i] = image[i];
    }
}

/* True, with *floor set, only for an exact record: magic, format 1 or 2, and
 * every byte that is neither the floor nor (format 2) the image zero.  *has_image
 * says which format; with format 2 the image is copied to image[] (either may be
 * NULL when not wanted). */
static inline bool np_rollback_rpmb_decode_image(const uint8_t data[NP_RPMB_DATA_SIZE], uint32_t *floor,
                                                 bool *has_image, uint8_t image[NP_ROLLBACK_RPMB_IMAGE_LEN])
{
    uint16_t format = np_rpmb_get16(data, NP_ROLLBACK_RPMB_OFF_FORMAT);
    if (np_rpmb_get32(data, NP_ROLLBACK_RPMB_OFF_MAGIC) != (uint32_t)NP_ROLLBACK_RPMB_MAGIC ||
        (format != (uint16_t)NP_ROLLBACK_RPMB_FORMAT && format != (uint16_t)NP_ROLLBACK_RPMB_FORMAT_IMAGE) ||
        data[6] != 0U || data[7] != 0U) {
        return false;
    }
    bool with_image = (format == (uint16_t)NP_ROLLBACK_RPMB_FORMAT_IMAGE);
    uint32_t end = with_image ? NP_ROLLBACK_RPMB_RECORD_LEN_IMAGE : NP_ROLLBACK_RPMB_RECORD_LEN;
    for (uint32_t i = end; i < NP_RPMB_DATA_SIZE; i++) {
        if (data[i] != 0U) {
            return false;
        }
    }
    if (with_image) {
        /* An image field of all 0 or all 0xFF is a blank, not a hash: no image
         * recorded, the floor still honoured. */
        uint8_t all_or = 0U, all_and = 0xFFU;
        for (uint32_t i = 0U; i < NP_ROLLBACK_RPMB_IMAGE_LEN; i++) {
            all_or  |= data[NP_ROLLBACK_RPMB_OFF_IMAGE + i];
            all_and &= data[NP_ROLLBACK_RPMB_OFF_IMAGE + i];
        }
        if (all_or == 0U || all_and == 0xFFU) {
            with_image = false;
        }
    }
    *floor = np_rpmb_get32(data, NP_ROLLBACK_RPMB_OFF_FLOOR);
    if (has_image != NULL) {
        *has_image = with_image;
    }
    if (with_image && image != NULL) {
        for (uint32_t i = 0U; i < NP_ROLLBACK_RPMB_IMAGE_LEN; i++) {
            image[i] = data[NP_ROLLBACK_RPMB_OFF_IMAGE + i];
        }
    }
    return true;
}

/* The floor alone, from either format. */
static inline bool np_rollback_rpmb_decode(const uint8_t data[NP_RPMB_DATA_SIZE], uint32_t *floor)
{
    return np_rollback_rpmb_decode_image(data, floor, NULL, NULL);
}

#endif /* NP_ROLLBACK_RPMB_H */
