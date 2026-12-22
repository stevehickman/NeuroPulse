/*
 * NeurOne Bootloader — RPMB key source on the STM32N657: SAES under the DHUK (OI-PRIV-32, NP-PRIV-ANALYSIS-004; REQ-RPMBK-01 (a), REQ-RPMBK-09 to -12)
 *
 * Replaces np_rpmb_key_unbuilt.c, the stub that always failed. The design, its
 * sources in RM0486 and what is still unchecked: np_rpmb_key_n6.h. Every
 * decision is here; the register access is the binding's
 * (np_rpmb_key_n6_ops_t), which is not written until the platform's vendored
 * ST headers land. Until then np_rpmb_key_n6_device_ops() is NULL, so
 * np_rpmb_key_get() fails and the device still refuses every OTA and DFU image
 * (fail closed, REQ-RPMBK-01 (a)).
 *
 * The cryptography is not here (CLAUDE.md §22): np_rpmb_key_derive() is the
 * no_std Rust KBKDF of common/npps-boot (REQ-RPMBK-07). This file supplies its
 * AES-128 block: one SAES ECB encryption under the key it loaded.
 */
#include <stddef.h>
#include "np_rpmb_key.h"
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
           o->saes_load_soft_key != NULL && o->saes_block != NULL &&
           o->saes_key_error != NULL && o->emmc_cid != NULL &&
           o->dev_secret_read != NULL;
}

static bool blank16(const uint8_t *b)
{
    uint8_t or_all = 0U;
    uint8_t and_all = 0xFFU;
    for (size_t i = 0U; i < BLOCK_LEN; i++) {
        or_all |= b[i];
        and_all &= b[i];
    }
    return or_all == 0U || and_all == 0xFFU;
}

static bool same_status(const np_bsec_status_t *a, const np_bsec_status_t *b)
{
    return a->state == b->state && a->hvalid == b->hvalid &&
           a->hklock == b->hklock && a->hdpl == b->hdpl;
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

/* ── Loading the PRF key ─────────────────────────────────────────────────── */

/* Load the DHUK (closed part) or the development secret (open part, allowed).
 * On NP_OK a key is in SAES; on any error the caller still resets SAES. */
static np_status_t load_prf_key(const np_rpmb_key_n6_ops_t *o, const np_bsec_status_t *st,
                                bool allow_dev)
{
    switch (st->state) {
    case NP_BSEC_STATE_CLOSED:
        /* REQ-RPMBK-10: a cleared or locked hardware key makes SAES use a
         * fixed default; refuse before loading anything. The development
         * secret is never read on a closed part (REQ-RPMBK-11 (b)). */
        if (!st->hvalid || st->hklock) {
            return NP_ERR_ROLLBACK_STORE;
        }
        if (o->saes_load_dhuk(o->ctx) != NP_OK || o->saes_key_error(o->ctx)) {
            return NP_ERR_ROLLBACK_STORE;
        }
        return NP_OK;

    case NP_BSEC_STATE_OPEN: {
        /* REQ-RPMBK-11: the DHUK is unusable here (RM0486 Table 12). */
        if (!allow_dev) {
            return NP_ERR_ROLLBACK_STORE;
        }
        uint8_t secret[BLOCK_LEN];
        np_status_t ret = NP_ERR_ROLLBACK_STORE;
        if (o->dev_secret_read(o->ctx, secret) == NP_OK && !blank16(secret) &&
            o->saes_load_soft_key(o->ctx, secret) == NP_OK && !o->saes_key_error(o->ctx)) {
            ret = NP_OK;
        }
        wipe(secret, sizeof secret);
        return ret;
    }

    case NP_BSEC_STATE_INVALID:
    default:
        return NP_ERR_ROLLBACK_STORE;
    }
}

/* ── The key ─────────────────────────────────────────────────────────────── */

np_status_t np_rpmb_key_n6_derive(const np_rpmb_key_n6_ops_t *o, bool allow_dev,
                                  uint8_t key[32])
{
    if (key == NULL) {
        return NP_ERR_ROLLBACK_STORE;
    }
    wipe(key, KEY_LEN);
    if (!ops_complete(o)) {
        return NP_ERR_ROLLBACK_STORE;
    }

    np_bsec_status_t before;
    if (o->bsec_read(o->ctx, &before) != NP_OK) {
        return NP_ERR_ROLLBACK_STORE;
    }
    /* REQ-RPMBK-09 (b): only at the key's own level. After the seal the DHUK
     * of this level cannot be regenerated, and a lower level is not the
     * bootloader. */
    if (before.hdpl != NP_RPMB_KEY_HDPL) {
        return NP_ERR_ROLLBACK_STORE;
    }

    uint8_t cid[BLOCK_LEN];
    np_status_t ret = NP_ERR_ROLLBACK_STORE;
    if (o->emmc_cid(o->ctx, cid) == NP_OK) {
        /* A blank CID is refused by np_rpmb_key_derive() before any block
         * (REQ-RPMBK-07 (c)); it is refused here too, before the key loads. */
        if (!blank16(cid) && load_prf_key(o, &before, allow_dev) == NP_OK) {
            /* The callback only reads through the pointer. */
            ret = np_rpmb_key_derive(saes_block_cb, (void *)(uintptr_t)o, cid, key);
        }
    }
    /* Whatever happened: no key left in SAES (REQ-RPMBK-09 (c)). */
    o->saes_reset(o->ctx);

    /* The life-cycle state, the hardware-key status and the level must be what
     * they were when the key was chosen. */
    if (ret == NP_OK) {
        np_bsec_status_t after;
        if (o->bsec_read(o->ctx, &after) != NP_OK || !same_status(&before, &after)) {
            ret = NP_ERR_ROLLBACK_STORE;
        }
    }
    wipe(cid, sizeof cid);
    if (ret != NP_OK) {
        wipe(key, KEY_LEN);
    }
    return ret;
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

/* ── The seam the floor store calls (np_rpmb_key.h) ──────────────────────── */

np_status_t np_rpmb_key_get(uint8_t key[32])
{
    return np_rpmb_key_n6_derive(np_rpmb_key_n6_device_ops(),
                                 NP_RPMB_DEV_KEY_PATH != 0, key);
}
