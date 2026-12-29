/*
 * NeurOne Hub Control Program — Warranty Token (OI-WA-03)
 * Document: NP-FW-EMMC-002 §A.2, §A.3, §A.4a (3); NP-FW-HUB-001 4.8.5 (the replacement, REQ-FWHUB-110), 6.13 (d) (the
 *           renewal at a change of hands, REQ-FWHUB-146)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_warranty_token.h.
 */

#include "np_warranty_token.h"

#include <stdbool.h>
#include <string.h>

#include "np_cfg_store.h"
#include "np_session_log.h"

static uint8_t s_token[NP_WARRANTY_TOKEN_LEN];
static bool    s_have;
static np_warranty_lock_fn s_lock;
static np_warranty_lock_fn s_unlock;

static void wt_lock(void)
{
    if (s_lock != NULL) {
        s_lock();
    }
}

static void wt_unlock(void)
{
    if (s_unlock != NULL) {
        s_unlock();
    }
}

void np_warranty_token_set_lock(np_warranty_lock_fn lock, np_warranty_lock_fn unlock)
{
    s_lock   = lock;
    s_unlock = unlock;
}

/* A token whose bytes are all the same is not a TRNG draw: a stuck or unclocked
 * source reads as all-0 or all-1.  The driver's health tests are the real
 * guard (§A.3); this one is cheap and catches the failure that matters most,
 * a fleet of devices sharing one token. */
static bool token_degenerate(const uint8_t *t)
{
    for (size_t i = 1U; i < NP_WARRANTY_TOKEN_LEN; i++) {
        if (t[i] != t[0]) {
            return false;
        }
    }
    return true;
}

static bool record_valid(const uint8_t *rec)
{
    for (size_t i = NP_WARRANTY_OFF_RESERVED; i < NP_WARRANTY_RECORD_LEN; i++) {
        if (rec[i] != 0U) {
            return false;
        }
    }
    return !token_degenerate(rec);
}

/* A fresh record: a TRNG token, the session count, zero reserved bytes.  Written nowhere. */
static np_hub_status_t draw_record(uint8_t rec[NP_WARRANTY_RECORD_LEN])
{
    memset(rec, 0, NP_WARRANTY_RECORD_LEN);
    if (np_warranty_hal_trng_generate(rec, NP_WARRANTY_TOKEN_LEN) != NP_HUB_OK ||
        token_degenerate(rec)) {
        memset(rec, 0, NP_WARRANTY_RECORD_LEN);
        return NP_HUB_ERR_GENERIC;
    }
    uint32_t n = np_log_session_count();
    rec[NP_WARRANTY_OFF_SESSION]      = (uint8_t)(n & 0xFFU);
    rec[NP_WARRANTY_OFF_SESSION + 1U] = (uint8_t)((n >> 8) & 0xFFU);
    rec[NP_WARRANTY_OFF_SESSION + 2U] = (uint8_t)((n >> 16) & 0xFFU);
    rec[NP_WARRANTY_OFF_SESSION + 3U] = (uint8_t)((n >> 24) & 0xFFU);
    return NP_HUB_OK;
}

static np_hub_status_t provision(uint8_t rec[NP_WARRANTY_RECORD_LEN])
{
    if (draw_record(rec) != NP_HUB_OK) {
        return NP_HUB_ERR_GENERIC;
    }

    /* Handed out only once it is durable.  A token the app registered and the
     * device then lost to a power cut would be the orphaning this module exists
     * to prevent, from the other side. */
    if (np_cfg_store_replicated_write(NP_CFG_FILE_WARRANTY_TOKEN, rec,
                                      NP_WARRANTY_RECORD_LEN) != NP_HUB_OK) {
        return NP_HUB_ERR_GENERIC;
    }
    return NP_HUB_OK;
}

static np_hub_status_t get_locked(uint8_t out[NP_WARRANTY_TOKEN_LEN])
{
    if (!s_have) {
        uint8_t rec[NP_WARRANTY_RECORD_LEN];
        np_hub_status_t st = np_cfg_store_replicated_read(
            NP_CFG_FILE_WARRANTY_TOKEN, rec, sizeof(rec));

        if (st == NP_HUB_OK) {
            if (!record_valid(rec)) {
                return NP_HUB_ERR_STORE_INTEGRITY;
            }
        } else if (st == NP_HUB_ERR_NOT_PRESENT) {
            /* Neither copy exists: this device has never had a token. */
            st = provision(rec);
            if (st != NP_HUB_OK) {
                memset(rec, 0, sizeof(rec));
                return st;
            }
        } else {
            /* Present but unreadable, or refused: NOT an absence. */
            return st;
        }
        memcpy(s_token, rec, NP_WARRANTY_TOKEN_LEN);
        s_have = true;
    }
    memcpy(out, s_token, NP_WARRANTY_TOKEN_LEN);
    return NP_HUB_OK;
}

np_hub_status_t np_warranty_token_get(uint8_t out[NP_WARRANTY_TOKEN_LEN])
{
    if (out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    wt_lock();
    np_hub_status_t st = get_locked(out);
    wt_unlock();
    return st;
}

/* Equal, with no early exit (a token is a pseudonym, not a key, but the comparison costs nothing to make flat). */
static bool token_equal(const uint8_t *a, const uint8_t *b)
{
    uint8_t diff = 0U;
    for (size_t i = 0U; i < NP_WARRANTY_TOKEN_LEN; i++) {
        diff |= (uint8_t)(a[i] ^ b[i]);
    }
    return diff == 0U;
}

static np_hub_status_t replace_locked(const uint8_t *old_token, uint8_t *new_out)
{
    uint8_t old_rec[NP_WARRANTY_RECORD_LEN];
    uint8_t new_rec[NP_WARRANTY_RECORD_LEN];

    /* 1. The token to replace must be readable: §A.3's rule for a token that cannot be read stands here too. */
    np_hub_status_t st = np_cfg_store_replicated_read(NP_CFG_FILE_WARRANTY_TOKEN, old_rec, sizeof old_rec);
    if (st == NP_HUB_ERR_NOT_PRESENT) {
        return NP_HUB_ERR_TOKEN_MISMATCH;   /* no token, so not the one named; a read, not this, provisions */
    }
    if (st != NP_HUB_OK) {
        return st;
    }
    if (!record_valid(old_rec)) {
        memset(old_rec, 0, sizeof old_rec);
        return NP_HUB_ERR_STORE_INTEGRITY;
    }

    /* 2. Exactly the token the owner was shown refused. */
    if (!token_equal(old_rec, old_token)) {
        memset(old_rec, 0, sizeof old_rec);
        return NP_HUB_ERR_TOKEN_MISMATCH;
    }

    /* 3. The draw, before anything is written. */
    if (draw_record(new_rec) != NP_HUB_OK || token_equal(new_rec, old_rec)) {
        memset(old_rec, 0, sizeof old_rec);
        memset(new_rec, 0, sizeof new_rec);
        return NP_HUB_ERR_GENERIC;
    }

    /* 4. The one record written. */
    st = np_cfg_store_replicated_write(NP_CFG_FILE_WARRANTY_TOKEN, new_rec, sizeof new_rec);
    if (st == NP_HUB_OK) {
        memcpy(s_token, new_rec, NP_WARRANTY_TOKEN_LEN);
        s_have = true;
        if (new_out != NULL) {
            memcpy(new_out, new_rec, NP_WARRANTY_TOKEN_LEN);
        }
    } else {
        /* 5. Fail closed: put the old record back (a write that failed after copy A landed left the new token
         * readable), and answer the next read from the store, never from RAM. */
        (void)np_cfg_store_replicated_write(NP_CFG_FILE_WARRANTY_TOKEN, old_rec, sizeof old_rec);
        memset(s_token, 0, sizeof s_token);
        s_have = false;
    }
    memset(old_rec, 0, sizeof old_rec);
    memset(new_rec, 0, sizeof new_rec);
    return st;
}

np_hub_status_t np_warranty_token_replace(const uint8_t old_token[NP_WARRANTY_TOKEN_LEN],
                                          uint8_t new_out[NP_WARRANTY_TOKEN_LEN])
{
    if (old_token == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    wt_lock();
    np_hub_status_t st = replace_locked(old_token, new_out);
    wt_unlock();
    return st;
}

np_hub_status_t np_warranty_token_renew(void)
{
    uint8_t rec[NP_WARRANTY_RECORD_LEN];
    wt_lock();
    np_hub_status_t st = np_cfg_store_replicated_read(NP_CFG_FILE_WARRANTY_TOKEN, rec, sizeof rec);
    if (st == NP_HUB_ERR_NOT_PRESENT) {
        st = NP_HUB_OK;                     /* no token was ever handed out: the first read starts the era */
    } else if (st == NP_HUB_OK) {
        st = record_valid(rec) ? replace_locked(rec, NULL) : NP_HUB_ERR_STORE_INTEGRITY;
    }
    wt_unlock();
    memset(rec, 0, sizeof rec);
    return st;
}

void np_warranty_token_reset_cache(void)
{
    wt_lock();
    memset(s_token, 0, sizeof(s_token));
    s_have = false;
    wt_unlock();
}
