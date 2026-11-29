/*
 * NeurOne Hub Control Program — the general-SHDR content gate (REQ-FWHUB-98)
 * Document: NP-FW-HUB-001 §6.11.1; NP-FW-NVRAM-001 §8.5, D-39, D-42
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * See np_shdr_content.h.  No state: two const tables and pure functions.
 */

#include "np_shdr_content.h"

#include <stddef.h>

typedef struct {
    np_sc_class_t cls;
    uint16_t      first_version;
    const char   *id;
} np_sc_entry_t;

/* One row per field, in enum order (checked by np_sc_field_tables_agree in the
 * host tests).  An EXTENDED field moves into a content set only by changing its
 * first_version here to the version the §7.4 gate's set takes, in the same
 * release as NP_SC_VERSION_SHIPPED, and never below a version already shipped:
 * an owner who agreed to version n agreed to what version n named then. */
static const np_sc_entry_t NP_SC_FIELDS[NP_SC_FIELD_COUNT] = {
    [NP_SC_MU_SESSIONS_PRESENT]        = { NP_SC_CLASS_BASELINE, 0U, NULL },
    [NP_SC_MU_PRESENT_S]               = { NP_SC_CLASS_BASELINE, 0U, NULL },
    [NP_SC_MU_SESSIONS_USED]           = { NP_SC_CLASS_BASELINE, 0U, NULL },
    [NP_SC_MU_USED_S]                  = { NP_SC_CLASS_BASELINE, 0U, NULL },
    [NP_SC_MU_FAULTS]                  = { NP_SC_CLASS_BASELINE, 0U, NULL },
    [NP_SC_MU_MATE_CYCLES]             = { NP_SC_CLASS_BASELINE, 0U, NULL },
    [NP_SC_MU_DETAIL_LOST]             = { NP_SC_CLASS_BASELINE, 0U, NULL },
    [NP_SC_MU_THROTTLE_COUNT]          = { NP_SC_CLASS_EXTENDED, NP_SC_VERSION_NONE, "throttle_count" },
    [NP_SC_MU_CH_ON_S]                 = { NP_SC_CLASS_EXTENDED, NP_SC_VERSION_NONE, "channel_on_seconds" },
    [NP_SC_MU_CH_SESSIONS]             = { NP_SC_CLASS_EXTENDED, NP_SC_VERSION_NONE, "channel_sessions" },
    [NP_SC_TEMP_BANDS]                 = { NP_SC_CLASS_EXTENDED, NP_SC_VERSION_NONE, "temperature_bands" },
    [NP_SC_MODID_EMITTER_ON_SECONDS]   = { NP_SC_CLASS_EXTENDED, NP_SC_VERSION_NONE, "emitter_on_seconds" },
    [NP_SC_MODID_THERMAL_SECONDS_OVER] = { NP_SC_CLASS_EXTENDED, NP_SC_VERSION_NONE, "thermal_seconds_over_threshold" },
    [NP_SC_MODID_THROTTLE_EVENT_COUNT] = { NP_SC_CLASS_EXTENDED, NP_SC_VERSION_NONE, "throttle_event_count" },
    [NP_SC_MODID_PEAK_NTC]             = { NP_SC_CLASS_EXTENDED, NP_SC_VERSION_NONE, "peak_ntc_celsius" },
    [NP_SC_MU_FAULT_FLAGS_UNSEATED]    = { NP_SC_CLASS_NEVER,    NP_SC_VERSION_NONE, "fault_flags_unseated" },
};

static const np_sc_entry_t *entry(np_sc_field_t field)
{
    if ((unsigned)field >= (unsigned)NP_SC_FIELD_COUNT) {
        return NULL;
    }
    return &NP_SC_FIELDS[field];
}

np_sc_class_t np_sc_class(np_sc_field_t field)
{
    const np_sc_entry_t *e = entry(field);
    return (e != NULL) ? e->cls : NP_SC_CLASS_NEVER;
}

uint16_t np_sc_first_version(np_sc_field_t field)
{
    const np_sc_entry_t *e = entry(field);
    if (e == NULL || e->cls == NP_SC_CLASS_NEVER) {
        return NP_SC_VERSION_NONE;
    }
    return e->first_version;
}

const char *np_sc_field_id(np_sc_field_t field)
{
    const np_sc_entry_t *e = entry(field);
    return (e != NULL) ? e->id : NULL;
}

uint16_t np_sc_grant_level(const np_sc_grant_t *grant)
{
    if (grant == NULL || grant->format != NP_SC_GRANT_FORMAT) {
        return 0U;
    }
    return grant->content_level;
}

np_sc_verdict_t np_sc_admit(np_sc_field_t field, const np_sc_grant_t *grant,
                            bool char_window_open)
{
    const np_sc_entry_t *e = entry(field);
    if (e == NULL || e->cls == NP_SC_CLASS_NEVER) {
        return NP_SC_REFUSE;
    }
    /* A set at or below the owner's level names the field.  BASELINE is
     * version 0, which every level covers; NP_SC_VERSION_NONE is above every
     * level a uint16_t can hold except itself, so it is excluded by name. */
    if (e->first_version != NP_SC_VERSION_NONE &&
        e->first_version <= np_sc_grant_level(grant)) {
        return NP_SC_ADMIT_GENERAL;
    }
    if (e->cls == NP_SC_CLASS_EXTENDED && char_window_open) {
        return NP_SC_ADMIT_CHAR;
    }
    return NP_SC_REFUSE;
}
