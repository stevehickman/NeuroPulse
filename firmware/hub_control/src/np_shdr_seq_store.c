/*
 * NeurOne Hub Control Program — the SHDR fleet record's upload order, persisted (REQ-FWHUB-140; OI-PRIV-123 (1))
 * Document: NP-FW-HUB-001 §6.12
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * See np_shdr_seq_store.h.
 */

#include "np_shdr_seq_store.h"

#include <string.h>

#include "np_cfg_store.h"
#include "np_port_auth.h"

_Static_assert(NP_SHDR_SEQ_STORE_BYTES <= NP_CFG_REPLICA_MAX_PAYLOAD,
               "the sequence state must fit one replicated Config record");

static void encode_state(const np_shdr_seq_state_t *s, uint8_t buf[NP_SHDR_SEQ_STORE_BYTES])
{
    memset(buf, 0, NP_SHDR_SEQ_STORE_BYTES);
    buf[0] = (uint8_t)(s->record_seq & 0xFFu);
    buf[1] = (uint8_t)((s->record_seq >> 8) & 0xFFu);
    buf[2] = (uint8_t)((s->record_seq >> 16) & 0xFFu);
    buf[3] = (uint8_t)((s->record_seq >> 24) & 0xFFu);
    buf[4] = (uint8_t)(s->content_len & 0xFFu);
    buf[5] = (uint8_t)((s->content_len >> 8) & 0xFFu);
    memcpy(&buf[6], s->content, s->content_len);
}

static bool state_ok(uint32_t seq, uint16_t len)
{
    if (len > NP_SHDR_REC_MAX_LEN) {
        return false;
    }
    return (seq == 0u) == (len == 0u);
}

np_hub_status_t np_shdr_seq_load(np_shdr_seq_state_t *out)
{
    uint8_t buf[NP_SHDR_SEQ_STORE_BYTES];

    if (out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    memset(out, 0, sizeof(*out));
    np_hub_status_t st = np_cfg_store_replicated_read(NP_CFG_FILE_SHDR_SEQ, buf, sizeof(buf));
    if (st != NP_HUB_OK) {
        return st;
    }
    uint32_t seq = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) | ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
    uint16_t len = (uint16_t)((uint16_t)buf[4] | ((uint16_t)buf[5] << 8));
    if (!state_ok(seq, len)) {
        return NP_HUB_ERR_STORE_INTEGRITY;
    }
    for (size_t i = 6u + len; i < sizeof(buf); i++) {
        if (buf[i] != 0u) {
            return NP_HUB_ERR_STORE_INTEGRITY;
        }
    }
    out->record_seq = seq;
    out->content_len = len;
    memcpy(out->content, &buf[6], len);
    return NP_HUB_OK;
}

np_hub_status_t np_shdr_seq_commit(const np_shdr_seq_state_t *s)
{
    uint8_t buf[NP_SHDR_SEQ_STORE_BYTES];

    if (s == NULL || !state_ok(s->record_seq, s->content_len)) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    encode_state(s, buf);
    return np_cfg_store_replicated_write(NP_CFG_FILE_SHDR_SEQ, buf, sizeof(buf));
}

np_hub_status_t np_shdr_seq_build_persisted(const np_shdr_identity_t *id, uint8_t *out, size_t cap, size_t *len_out)
{
    np_shdr_seq_state_t state;

    if (len_out != NULL) {
        *len_out = 0u;
    }
    if (out != NULL) {
        memset(out, 0, cap);
    }
    if (id == NULL || out == NULL || len_out == NULL) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    /* The slots' verdicts the record is about to carry are kept first (REQ-FWHUB-142 (b)); a failed write does not
     * stop the record, which carries what the hub knows now, and is tried again at the next build. */
    (void)np_port_auth_sync();

    np_hub_status_t st = np_shdr_seq_load(&state);
    if (st != NP_HUB_OK && st != NP_HUB_ERR_NOT_PRESENT) {
        return st;   /* unknown is not new: REQ-FWHUB-140 (c) */
    }

    size_t len = 0u;
    st = np_shdr_record_build(id, &state, out, cap, &len);
    if (st != NP_HUB_OK) {
        return st;   /* the build zeroed out; the stored state is untouched */
    }

    st = np_shdr_seq_commit(&state);
    if (st != NP_HUB_OK) {
        memset(out, 0, cap);   /* REQ-FWHUB-140 (b): never hand over a record whose order is not kept */
        return st;
    }
    *len_out = len;
    return NP_HUB_OK;
}
