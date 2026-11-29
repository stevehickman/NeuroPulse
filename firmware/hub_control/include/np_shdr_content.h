/*
 * NeurOne Hub Control Program — the general-SHDR content gate (REQ-FWHUB-94)
 * Document: NP-FW-HUB-001 §6.11.1; NP-FW-NVRAM-001 §8.5, D-39, D-42;
 *           docs/reference/data-architecture-detail.md REQ-SHDR-12 (d)
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * WHY THE HELMET DECIDES.  The warranty owner agrees to general SHDR consent at
 * a content level: the version of the general content set they said yes to
 * (the app keeps it, WarrantyOwnerRecord.contentLevel).  Content the
 * NP-MOD-ID-001 §7.4 review gate later adds is never sent under a grant made
 * for less (REQ-SHDR-12 (d)).  The app cannot hold that line: its uploader
 * sends the hub's record as delivered and adds or removes nothing
 * (REQ-SHDR-03 (c)).  So the hub must build no record holding a field above
 * the owner's level.  This file is that decision, and nothing else.
 *
 * WHAT IT DECIDES, per field (the principal, 2026-11-26, D-39):
 *
 *   NEVER     never reaches the fleet, under any consent.  fault_flags bit 0
 *             (§6.5.1, D-29).  Delivered dose is not a field here at all: no
 *             helmet record holds it (D-41).
 *   BASELINE  the device-condition fields general consent covers today: the
 *             running totals of presence, use, faults, mates and detail_lost.
 *             Version 0 of the content set.
 *   EXTENDED  throttle_count, the per-channel on-time and session totals, the
 *             5 °F temperature bands and NP-MOD-ID-001 §7.2's per-socket
 *             fields.  Admitted only (i) from a helmet opted in to the
 *             characterisation programme, within its window, or (ii) once a
 *             content set at or below the owner's agreed version names the
 *             field.  No set names any yet: the gate has not ruled, so (ii)
 *             admits nothing in this build.
 *
 * A refused field is ABSENT from the record: never sent as zero, never as a
 * placeholder.  A zero would read in the fleet as a module with no wear.
 *
 * WHAT IT DOES NOT DECIDE.
 *   - Whether general SHDR consent is open at all.  That is the app's gate on
 *     the upload (REQ-SHDR-01 (b), REQ-SHDR-08); this file only bounds what an
 *     upload the app is allowed to make can carry.
 *   - Whether the characterisation window is open.  The caller supplies it.
 *     Which enrolment record and which window decide it for these fields is
 *     the principal's question (docs/human-input/oi-nvram-30-map3-char-window.md
 *     Q1): the accelerometer programme's (np_accel_char_window_open(),
 *     NP-FW-EMMC-002 §H.3.4), or a window of NP-MOD-ID-001 §7's own.  Until it
 *     is answered nothing calls this with true, because nothing calls it: the
 *     hub side of the fleet upload is not built (NP-FW-HUB-001 §2.5).
 *
 * THE OWNER'S LEVEL ON THE HELMET.  np_sc_grant_t is the record the hub will
 * keep in Config for its owner's level (NP-FW-HUB-001 §6.11.1): SHDR class,
 * one per helmet, written only through the encrypted configuration path
 * (CLAUDE.md §23) and destroyed by factory reset with the warranty token, so a
 * new owner starts at the baseline.  That path is not built, so the record is
 * not stored yet; the decision reads the struct the caller passes.  A record
 * that is missing or of another format reads as the baseline: fail closed to
 * the lowest level, never to the highest.
 *
 * RAM.  No state.  The tables are const (flash); the decision is a pure
 * function of its arguments.
 *
 * Pure C, host-testable (np_shdr_content_tests).
 */

#ifndef NP_SHDR_CONTENT_H
#define NP_SHDR_CONTENT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ── The content set ────────────────────────────────────────────────────────
 * NP_SC_VERSION_SHIPPED is the newest general content-set version this build
 * knows.  It is the version of the app's GeneralShdrContent.shipped
 * (common/core/.../analytics/GeneralShdrContent.kt): 0, the baseline alone,
 * until the §7.4 gate rules and a release of each carries the new set.  A
 * level above what a build knows names nothing that build can send, so a
 * newer app with an older helmet, or the reverse, can only under-send. */
#define NP_SC_VERSION_SHIPPED   0U

/* A field no content set names: first_version for every EXTENDED field until
 * the gate rules. */
#define NP_SC_VERSION_NONE      0xFFFFU

/* The format of np_sc_grant_t this build reads.  Any other reads as the
 * baseline. */
#define NP_SC_GRANT_FORMAT      1U

typedef enum {
    /* BASELINE: Map 3's running totals general consent covers (§8.5). */
    NP_SC_MU_SESSIONS_PRESENT = 0,
    NP_SC_MU_PRESENT_S,
    NP_SC_MU_SESSIONS_USED,
    NP_SC_MU_USED_S,
    NP_SC_MU_FAULTS,
    NP_SC_MU_MATE_CYCLES,
    NP_SC_MU_DETAIL_LOST,
    /* EXTENDED (D-39). */
    NP_SC_MU_THROTTLE_COUNT,
    NP_SC_MU_CH_ON_S,
    NP_SC_MU_CH_SESSIONS,
    NP_SC_TEMP_BANDS,                    /* not built (OI-NVRAM-24) */
    NP_SC_MODID_EMITTER_ON_SECONDS,      /* NP-MOD-ID-001 §7.2 */
    NP_SC_MODID_THERMAL_SECONDS_OVER,
    NP_SC_MODID_THROTTLE_EVENT_COUNT,
    NP_SC_MODID_PEAK_NTC,
    /* NEVER. */
    NP_SC_MU_FAULT_FLAGS_UNSEATED,       /* fault_flags bit 0 (§6.5.1, D-29) */
    NP_SC_FIELD_COUNT
} np_sc_field_t;

typedef enum {
    NP_SC_CLASS_NEVER = 0,
    NP_SC_CLASS_BASELINE,
    NP_SC_CLASS_EXTENDED,
} np_sc_class_t;

typedef enum {
    NP_SC_REFUSE = 0,        /* absent from the record */
    NP_SC_ADMIT_GENERAL,     /* under general consent, at or below the owner's level */
    NP_SC_ADMIT_CHAR,        /* under the characterisation opt-in, within its window;
                                carried only with the window's markers (REQ-SHDR-13) */
} np_sc_verdict_t;

/* The owner's agreed level, as the hub keeps it (one per helmet). */
typedef struct {
    uint16_t format;          /* NP_SC_GRANT_FORMAT */
    uint16_t content_level;   /* the general content-set version the owner agreed to */
} np_sc_grant_t;

/* The class of a field; NEVER for a value outside the enum. */
np_sc_class_t np_sc_class(np_sc_field_t field);

/* The first content-set version that names the field: 0 for BASELINE,
 * NP_SC_VERSION_NONE for a field no set names (every EXTENDED field in this
 * build, and every NEVER field always). */
uint16_t np_sc_first_version(np_sc_field_t field);

/* The id an EXTENDED or NEVER field has in a content set, as the app's
 * GeneralShdrContentSet.fields names it (lower snake case); NULL for a
 * BASELINE field (version 0 names nothing beyond the baseline) and for a value
 * outside the enum. */
const char *np_sc_field_id(np_sc_field_t field);

/* The owner's level: grant->content_level when the record is present and of
 * NP_SC_GRANT_FORMAT, else 0 (the baseline). */
uint16_t np_sc_grant_level(const np_sc_grant_t *grant);

/* The decision.  char_window_open is the caller's: true only for a helmet
 * whose warranty owner opted it in to the characterisation programme and
 * whose window has not closed (see the header comment). */
np_sc_verdict_t np_sc_admit(np_sc_field_t field, const np_sc_grant_t *grant,
                            bool char_window_open);

#ifdef __cplusplus
}
#endif

#endif /* NP_SHDR_CONTENT_H */
