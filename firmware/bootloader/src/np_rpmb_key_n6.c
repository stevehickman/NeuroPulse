/*
 * NeurOne Bootloader — RPMB key source on the STM32N657: SAES under the DHUK (OI-PRIV-32, NP-PRIV-ANALYSIS-004; REQ-RPMBK-09 to -11)
 *
 * The design, its sources in RM0486 and what is unchecked: np_rpmb_key_n6.h.
 * Every decision is here; the register access is np_rpmb_key_saes.c's.
 *
 * The cryptography is not here (CLAUDE.md §22): np_rpmb_key_derive() is the
 * no_std Rust KBKDF of common/npps-boot (REQ-RPMBK-07). This file supplies its
 * AES-128 block: one SAES ECB encryption under the key it loaded.
 *
 * Compiled twice.  The bootloader's build has the RPMB key and the seal.  The
 * application's (NP_KEY_APPLICATION) has the application's own key at the level
 * the seal leaves (np_app_key.h) and no code that asks for the RPMB key.
 */
#include <stddef.h>
#include "np_app_key.h"
#include "np_rpmb_key_n6.h"
#include "np_rpmb_kdf.h"

#define KEY_LEN     32U
#define BLOCK_LEN   16U

static void wipe(volatile uint8_t *p, size_t n)
{
    for (size_t i = 0U; i < n; i++) {
        p[i] = 0U;
    }
}

static bool ops_complete(const np_rpmb_key_n6_ops_t *o)
{
    return o != NULL && o->bsec_read != NULL && o->hdpl_increment != NULL &&
           o->saes_reset != NULL && o->saes_load_dhuk != NULL &&
           o->saes_block != NULL && o->saes_key_error != NULL &&
           o->emmc_cid != NULL;
}

/* The software half of a derivation: 0 only with the key in key[]. */
typedef int32_t (*kdf_t)(void *binding, const uint8_t *cid, uint8_t key[32]);

#ifndef NP_KEY_APPLICATION
/* No identity in the bytes the key depends on.  PRV (byte 9) and CRC (byte 15) are
 * masked out of the derivation, and a failed read can leave a value there. */
#define CID_PRV_BYTE    9U
#define CID_CRC_BYTE    15U

static bool blank_cid(const uint8_t *b)
{
    uint8_t or_all = 0U;
    uint8_t and_all = 0xFFU;
    for (size_t i = 0U; i < BLOCK_LEN; i++) {
        if (i == CID_PRV_BYTE || i == CID_CRC_BYTE) {
            continue;
        }
        or_all |= b[i];
        and_all &= b[i];
    }
    return or_all == 0U || and_all == 0xFFU;
}
#endif

static bool same_status(const np_bsec_status_t *a, const np_bsec_status_t *b)
{
    return a->closed == b->closed && a->hvalid == b->hvalid &&
           a->hklock == b->hklock && a->hdpl == b->hdpl &&
           a->next_hdpl_incr == b->next_hdpl_incr && a->epoch_sel == b->epoch_sel;
}

/* ── The AES-128 block np_rpmb_key_derive() calls ────────────────────────── */

/* `ctx` is the binding. A failure here fails the whole derivation: the Rust side
 * returns no key once any block has failed. */
static int32_t saes_block_cb(void *ctx, const uint8_t *input, uint8_t *output)
{
    const np_rpmb_key_n6_ops_t *o = (const np_rpmb_key_n6_ops_t *)ctx;
    /* A key error means the engine may have run on the "default fixed value"
     * of RM0486 §4.3.15, so a block that raised one is refused. */
    if (o->saes_block(o->ctx, input, output) != NP_OK || o->saes_key_error(o->ctx)) {
        wipe(output, BLOCK_LEN);
        return -1;
    }
    return 0;
}

/* ── The key ─────────────────────────────────────────────────────────────── */

/* A key from the DHUK of `level`, and of no other. */
static np_status_t derive_at(const np_rpmb_key_n6_ops_t *o, uint32_t level, bool with_cid, kdf_t kdf, uint8_t key[32])
{
    if (key == NULL) {
        return NP_ERR_ROLLBACK_STORE;
    }
    wipe(key, KEY_LEN);
    if (!ops_complete(o)) {
        return NP_ERR_ROLLBACK_STORE;
    }

    /* REQ-RPMBK-10 (a): on an open part, or with the hardware key invalid or
     * locked, SAES would use no key or a fixed default. REQ-RPMBK-09 (b): only
     * at the key's own level, and with the epoch and next level that give this
     * key and no other. Refused before anything is loaded. */
    np_bsec_status_t before;
    if (o->bsec_read(o->ctx, &before) != NP_OK || !before.closed || !before.hvalid ||
        before.hklock || before.hdpl != level ||
        before.next_hdpl_incr != 0U || before.epoch_sel != NP_RPMB_KEY_EPOCH_SEL) {
        return NP_ERR_ROLLBACK_STORE;
    }

    /* np_rpmb_key_derive() refuses a blank CID too (REQ-RPMBK-07 (c)); here it
     * is refused before the key is loaded. */
    uint8_t cid[BLOCK_LEN] = { 0U };
#ifndef NP_KEY_APPLICATION
    if (with_cid && (o->emmc_cid(o->ctx, cid) != NP_OK || blank_cid(cid))) {
        return NP_ERR_ROLLBACK_STORE;
    }
#else
    (void)with_cid;
#endif

    np_status_t ret = NP_ERR_ROLLBACK_STORE;
    o->saes_reset(o->ctx);          /* the boot ROM may have used SAES */
    if (o->saes_load_dhuk(o->ctx) == NP_OK && !o->saes_key_error(o->ctx)) {
        /* The callback only reads through the pointer. */
        ret = (kdf((void *)(uintptr_t)o, cid, key) == 0) ? NP_OK : NP_ERR_ROLLBACK_STORE;
    }
    o->saes_reset(o->ctx);          /* whatever happened: no key left in SAES */

    /* REQ-RPMBK-10 (c): what was true when the key was loaded still is. */
    np_bsec_status_t after;
    if (o->bsec_read(o->ctx, &after) != NP_OK || !same_status(&before, &after)) {
        ret = NP_ERR_ROLLBACK_STORE;
    }
    if (ret != NP_OK) {
        wipe(key, KEY_LEN);
        return NP_ERR_ROLLBACK_STORE;
    }
    return NP_OK;
}

#ifdef NP_KEY_APPLICATION

static int32_t retained_kdf(void *binding, const uint8_t *cid, uint8_t key[32])
{
    (void)cid;
    return np_retained_key_derive(saes_block_cb, binding, key);
}

np_status_t np_app_key_n6_retained(const np_rpmb_key_n6_ops_t *o, uint8_t key[32])
{
    return derive_at(o, NP_APP_KEY_HDPL, false, retained_kdf, key);
}

#else

static int32_t rpmb_kdf(void *binding, const uint8_t *cid, uint8_t key[32])
{
    return (np_rpmb_key_derive(saes_block_cb, binding, cid, key) == NP_OK) ? 0 : -1;
}

np_status_t np_rpmb_key_n6_derive(const np_rpmb_key_n6_ops_t *o, uint8_t key[32])
{
    return derive_at(o, NP_RPMB_KEY_HDPL, true, rpmb_kdf, key);
}

np_status_t np_rpmb_key_n6_seal(const np_rpmb_key_n6_ops_t *o)
{
    if (!ops_complete(o)) {
        return NP_ERR_GENERIC;
    }
    o->saes_reset(o->ctx);

    np_bsec_status_t st;
    if (o->bsec_read(o->ctx, &st) != NP_OK) {
        return NP_ERR_GENERIC;
    }
    if (st.hdpl > NP_BSEC_HDPL_MAX) {
        return NP_ERR_GENERIC;      /* not a level */
    }
    if (st.hdpl > NP_RPMB_KEY_HDPL) {
        return NP_OK;               /* already past the key's level */
    }
    if (st.hdpl != NP_RPMB_KEY_HDPL) {
        return NP_ERR_GENERIC;      /* below it: not the bootloader's level */
    }
    o->hdpl_increment(o->ctx);
    if (o->bsec_read(o->ctx, &st) != NP_OK || st.hdpl != NP_RPMB_KEY_HDPL + 1U) {
        return NP_ERR_GENERIC;
    }
    return NP_OK;
}

#endif /* NP_KEY_APPLICATION */
