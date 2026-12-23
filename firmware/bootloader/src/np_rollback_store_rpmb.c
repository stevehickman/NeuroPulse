/*
 * NeurOne Bootloader — rollback-floor store on the eMMC's RPMB (OI-PRIV-32, NP-PRIV-ANALYSIS-004)
 * Requirements: REQ-SW02-15, REQ-SW02-16 (NP-SW-001 §5.2.2)
 *
 * The device implementation of np_rollback_store.h, replacing the store that
 * refused every read (np_rollback_store_unbuilt.c, removed). Where the floor
 * lives and its record: np_rollback_rpmb.h. The frame protocol and every check
 * on a response: np_emmc_rpmb.h.
 *
 * Every failure is NP_ERR_ROLLBACK_STORE, which np_rollback.c turns into
 * "refuse every image": no key (np_rpmb_key.h), no MAC primitive
 * (np_rpmb_mac.h), no nonce (np_entropy.h), an RPMB whose key is not
 * programmed (result 0x0007) or is not this key (MAC mismatch), a replayed or
 * stale response, any result error, or a half-sector that is not exactly a
 * floor record. There is no floor-0 path, in any build.
 *
 * The key comes from np_rpmb_key_saes.c. Until the board declares the eMMC's
 * pins (OI-FWHUB-62) it refuses, so the device refuses every image.
 */
#include "np_rollback_store.h"
#include "np_rollback_rpmb.h"
#include "np_emmc.h"
#include "np_emmc_rpmb.h"
#include "np_rpmb_key.h"

/* Select the RPMB, run `op`, and always select the user area again. The RPMB
 * is left selected on no path: every other caller of np_emmc_read/_write
 * assumes the user area. */
typedef np_status_t (*rpmb_op_t)(const np_rpmb_ops_t *ops, const uint8_t key[32], void *arg);

/* The one RAM copy of the key this store makes. File-scope rather than on the
 * stack so there is exactly one place to wipe and the wipe can be checked
 * (np_rollback_store_wipe, REQ-SW02-15 (f)). It holds the key only inside
 * with_rpmb(). */
static uint8_t s_key[NP_RPMB_KEY_SIZE];

static np_status_t with_rpmb(rpmb_op_t op, void *arg)
{
    np_status_t ret = np_rpmb_key_get(s_key);
    if (ret == NP_OK) {
        ret = np_emmc_switch_partition((uint8_t)NP_EMMC_RPMB_ACCESS);
        if (ret == NP_OK) {
            ret = op(np_emmc_rpmb_ops(), s_key, arg);
        }
        if (np_emmc_switch_partition(NP_EMMC_USER_AREA) != NP_OK) {
            ret = NP_ERR_ROLLBACK_STORE;
        }
    }
    np_rpmb_wipe(s_key, sizeof(s_key));
    return (ret == NP_OK) ? NP_OK : NP_ERR_ROLLBACK_STORE;
}

/* The transport keeps no copy of a frame (np_emmc_sdmmc.c), and the frames
 * themselves carry MACs and nonces, not the key; the key copy is
 * the one buffer that matters. Wiped again here so the hand-over does not
 * depend on every path through with_rpmb() having run to its end. */
#ifdef NP_ROLLBACK_STORE_HOST_TEST
/* Host tests only: lets np_bootloader_rpmb_tests check the buffer is zero. */
const uint8_t *np_rollback_store_key_buffer(void);
const uint8_t *np_rollback_store_key_buffer(void)
{
    return s_key;
}
#endif

void np_rollback_store_wipe(void)
{
    np_rpmb_wipe(s_key, sizeof(s_key));
}

typedef struct {
    uint32_t floor;
    bool     has_image;
    uint8_t  image[NP_ROLLBACK_RPMB_IMAGE_LEN];
} record_t;

static np_status_t op_read_record(const np_rpmb_ops_t *ops, const uint8_t key[32], void *arg)
{
    uint8_t data[NP_RPMB_DATA_SIZE];
    record_t *rec = (record_t *)arg;
    if (np_rpmb_read_block(ops, key, NP_ROLLBACK_RPMB_ADDRESS, data) != NP_OK) {
        return NP_ERR_ROLLBACK_STORE;
    }
    return np_rollback_rpmb_decode_image(data, &rec->floor, &rec->has_image, rec->image)
           ? NP_OK : NP_ERR_ROLLBACK_STORE;
}

static bool same_image(const uint8_t *a, const uint8_t *b)
{
    uint8_t diff = 0U;
    for (uint32_t i = 0U; i < NP_ROLLBACK_RPMB_IMAGE_LEN; i++) {
        diff |= (uint8_t)(a[i] ^ b[i]);
    }
    return diff == 0U;
}

/* Write `want` over the record, then read it back, authenticated, before
 * reporting it.  Format 2 when it records an image, else format 1. */
static np_status_t write_record(const np_rpmb_ops_t *ops, const uint8_t key[32], const record_t *want)
{
    uint8_t  data[NP_RPMB_DATA_SIZE];
    record_t back;
    if (want->has_image) {
        np_rollback_rpmb_encode_image(want->floor, want->image, data);
    } else {
        np_rollback_rpmb_encode(want->floor, data);
    }
    if (np_rpmb_write_block(ops, key, NP_ROLLBACK_RPMB_ADDRESS, data) != NP_OK) {
        return NP_ERR_ROLLBACK_STORE;
    }
    if (op_read_record(ops, key, &back) != NP_OK || back.floor != want->floor ||
        back.has_image != want->has_image ||
        (want->has_image && !same_image(back.image, want->image))) {
        return NP_ERR_ROLLBACK_STORE;
    }
    return NP_OK;
}

static np_status_t op_raise(const np_rpmb_ops_t *ops, const uint8_t key[32], void *arg)
{
    const uint32_t wanted = *(const uint32_t *)arg;
    record_t rec;

    if (op_read_record(ops, key, &rec) != NP_OK) {
        return NP_ERR_ROLLBACK_STORE;   /* no record: never written from here */
    }
    if (wanted <= rec.floor) {
        return NP_OK;                   /* the contract: never lowered */
    }
    rec.floor = wanted;                 /* a recorded image is kept */
    return write_record(ops, key, &rec);
}

typedef struct {
    uint32_t       version;
    const uint8_t *image;
    np_status_t    verdict;             /* NP_ERR_ROLLBACK: below the floor */
} commit_t;

static np_status_t op_commit_image(const np_rpmb_ops_t *ops, const uint8_t key[32], void *arg)
{
    commit_t *c = (commit_t *)arg;
    record_t rec;

    if (op_read_record(ops, key, &rec) != NP_OK) {
        return NP_ERR_ROLLBACK_STORE;   /* no record: never written from here */
    }
    if (c->version < rec.floor) {
        c->verdict = NP_ERR_ROLLBACK;   /* never recorded, never lowered */
        return NP_OK;
    }
    if (c->version == rec.floor && rec.has_image && same_image(rec.image, c->image)) {
        return NP_OK;                   /* already so: no write */
    }
    rec.floor = c->version;
    rec.has_image = true;
    for (uint32_t i = 0U; i < NP_ROLLBACK_RPMB_IMAGE_LEN; i++) {
        rec.image[i] = c->image[i];
    }
    return write_record(ops, key, &rec);
}

np_status_t np_rollback_store_read(uint32_t *floor)
{
    record_t rec;
    if (floor == NULL) {
        return NP_ERR_ROLLBACK_STORE;
    }
    np_status_t ret = with_rpmb(op_read_record, &rec);
    if (ret == NP_OK) {
        *floor = rec.floor;             /* written only on success */
    }
    return ret;
}

np_status_t np_rollback_store_read_image(uint32_t *floor, bool *has_image, uint8_t image[32])
{
    record_t rec;
    if (floor == NULL || has_image == NULL || image == NULL) {
        return NP_ERR_ROLLBACK_STORE;
    }
    np_status_t ret = with_rpmb(op_read_record, &rec);
    if (ret == NP_OK) {                 /* written only on success */
        *floor = rec.floor;
        *has_image = rec.has_image;
        for (uint32_t i = 0U; i < NP_ROLLBACK_RPMB_IMAGE_LEN; i++) {
            image[i] = rec.has_image ? rec.image[i] : 0U;
        }
    }
    return ret;
}

np_status_t np_rollback_store_raise(uint32_t floor)
{
    return with_rpmb(op_raise, &floor);
}

np_status_t np_rollback_store_commit_image(uint32_t version, const uint8_t image[32])
{
    if (image == NULL) {
        return NP_ERR_ROLLBACK_STORE;
    }
    commit_t c = { version, image, NP_OK };
    np_status_t ret = with_rpmb(op_commit_image, &c);
    return (ret == NP_OK) ? c.verdict : ret;
}
