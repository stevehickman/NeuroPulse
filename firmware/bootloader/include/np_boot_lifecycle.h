/*
 * NeurOne Bootloader — is this part locked, and did the boot ROM authenticate us?
 * Document: NP-SW-CI-001 §4.21; NP-SW-001 REQ-SW02-31; OI-SEC-02
 *
 * The rule: on a locked part the bootloader goes on only if the boot ROM says it
 * authenticated this image.  On a part that is not locked the ROM runs an image
 * whose signature fails (ST UM3234 Rev 6 §5.1, p. 35), so nothing can be asked
 * there, and the RPMB key is not secret either (np_rpmb_key_n6.h).
 *
 * This does not make the part secure: the ROM does that, by stopping.  It catches
 * a part that reads as locked while the ROM did not enforce it, for example with
 * its fuses only partly blown.
 *
 * ── Reading the fuse ────────────────────────────────────────────────────────
 *
 * The lock is OTP word 18: secure_boot in bits 3:0, prov_done in bits 8:5 (ST
 * RM0486 Rev 5 p. 240).  That word is NOT shadowed (Table 17, p. 231): until
 * software reloads it, its register reads 0, which looks like an unlocked part.
 * So it is reloaded (p. 205) and then read once, because the read clears it
 * (p. 214), and all of that is done twice (below).
 *
 * Every doubt counts as locked: a reload that does not finish or reports an error,
 * a BSEC that has not initialised or does not read closed, and a secure_boot field
 * with only some bits set.  The two manuals differ on how many bits a blown field
 * has, so any set bit is taken as locked.
 */
#ifndef NP_BOOT_LIFECYCLE_H
#define NP_BOOT_LIFECYCLE_H

#include <stdbool.h>
#include <stdint.h>

/* Register offsets from BSEC's base, and fields.  np_boot_lifecycle.c compares
 * each with ST's header. */
#define NP_BSEC_FVR18           0x048UL
#define NP_BSEC_OTPCR           0xC04UL
#define NP_BSEC_SR              0xE40UL
#define NP_BSEC_OTPSR           0xE44UL

#define NP_BSEC_LOCK_WORD       18UL            /* in OTPCR.ADDR, with PROG = 0: reload */
#define NP_BSEC_OTPSR_BUSY      (1UL << 0)
#define NP_BSEC_OTPSR_INIT_DONE (1UL << 1)
#define NP_BSEC_OTPSR_ERRORS    ((1UL << 17) | (1UL << 18) | (1UL << 22))  /* DISTURBF, DEDF, AMEF */
#define NP_BSEC_SR_NVSTATE_SHIFT 26
#define NP_BSEC_NVSTATE_CLOSED  0x0DUL          /* RM0486 p. 221 */
#define NP_BSEC_SECURE_BOOT     0x0000000FUL    /* word 18 [3:0] */

/* The ROM's answer in its boot context (UM3234 Table 23, p. 25). */
#define NP_ROM_AUTH_SUCCESS     2UL

/* How many times BUSY is read before the reload counts as failed.  NO DERIVATION
 * (UC-450): the manual gives no time for a reload.  Too few makes an unlocked part
 * count as locked, so it halts; too many only delays that. */
#define NP_BSEC_MAX_POLLS       1000000UL

typedef struct {
    uint32_t (*rd)(uint32_t offset);
    void     (*wr)(uint32_t offset, uint32_t value);
} np_bsec_io_t;

/* False only when the part has shown that it is not locked. */
static inline bool np_boot_part_is_locked(const np_bsec_io_t *io)
{
    if ((io->rd(NP_BSEC_OTPSR) & NP_BSEC_OTPSR_INIT_DONE) == 0U ||
        (io->rd(NP_BSEC_SR) >> NP_BSEC_SR_NVSTATE_SHIFT) != NP_BSEC_NVSTATE_CLOSED) {
        return true;
    }
    /* Twice.  The manual does not say how soon BUSY rises after the request, and a
     * wait that ended before it rose would read the 0 of a word not yet loaded.
     * The second pass comes after the first reload, whenever that ran. */
    for (uint32_t pass = 0U; pass < 2U; pass++) {
        io->wr(NP_BSEC_OTPCR, NP_BSEC_LOCK_WORD);

        uint32_t status = io->rd(NP_BSEC_OTPSR);
        for (uint32_t n = 0U; (status & NP_BSEC_OTPSR_BUSY) != 0U; n++) {
            if (n >= NP_BSEC_MAX_POLLS) {
                return true;
            }
            status = io->rd(NP_BSEC_OTPSR);
        }
        if ((status & NP_BSEC_OTPSR_ERRORS) != 0U ||
            (io->rd(NP_BSEC_FVR18) & NP_BSEC_SECURE_BOOT) != 0U) {
            return true;
        }
    }
    return false;
}

/* May this bootloader go on, given what the ROM reported? */
static inline bool np_boot_rom_auth_ok(const np_bsec_io_t *io, uint32_t auth_status)
{
    return !np_boot_part_is_locked(io) || auth_status == NP_ROM_AUTH_SUCCESS;
}

/* The same on the part (np_boot_lifecycle.c).  `rom_context` is what the ROM passed
 * in r0. */
bool np_boot_authorised(uint32_t rom_context);

#endif /* NP_BOOT_LIFECYCLE_H */
