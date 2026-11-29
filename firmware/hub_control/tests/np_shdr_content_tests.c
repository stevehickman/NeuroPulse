/*
 * np_shdr_content_tests.c — the general-SHDR content gate (REQ-FWHUB-98)
 * Document: NP-FW-HUB-001 §6.11.1; NP-FW-NVRAM-001 §8.5, D-39, D-42
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * Every refusal is paired with the same field admitted under the one condition
 * that admits it, so no refusal passes because the gate refuses everything.
 * Falsified by hand (2026-11-29): with np_sc_admit() dropping the
 * NP_SC_VERSION_NONE exclusion, the level-0xFFFF case admits an EXTENDED
 * field under general consent and fails; with np_sc_grant_level() returning
 * content_level whatever the format, the wrong-format and zeroed cases fail;
 * with both the NEVER check and the window branch's EXTENDED check removed,
 * the unseated flag is admitted inside the window and fails.  Either of those
 * two checks alone holds the NEVER field out (each is a second layer for the
 * other), so removing one is not seen here.
 */

#include <stdio.h>
#include <string.h>

#include "np_shdr_content.h"

static int g_failures;

static void check(int cond, const char *name)
{
    printf("%s: %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) { g_failures++; }
}

static const np_sc_grant_t GRANT_BASELINE = { NP_SC_GRANT_FORMAT, 0U };
static const np_sc_grant_t GRANT_LEVEL_MAX = { NP_SC_GRANT_FORMAT, 0xFFFFU };

static const np_sc_field_t EXTENDED_FIELDS[] = {
    NP_SC_MU_THROTTLE_COUNT, NP_SC_MU_CH_ON_S, NP_SC_MU_CH_SESSIONS, NP_SC_TEMP_BANDS,
    NP_SC_MODID_EMITTER_ON_SECONDS, NP_SC_MODID_THERMAL_SECONDS_OVER,
    NP_SC_MODID_THROTTLE_EVENT_COUNT, NP_SC_MODID_PEAK_NTC,
};
static const np_sc_field_t BASELINE_FIELDS[] = {
    NP_SC_MU_SESSIONS_PRESENT, NP_SC_MU_PRESENT_S, NP_SC_MU_SESSIONS_USED, NP_SC_MU_USED_S,
    NP_SC_MU_FAULTS, NP_SC_MU_MATE_CYCLES, NP_SC_MU_DETAIL_LOST,
};
#define COUNT(a) (sizeof (a) / sizeof (a)[0])

/* @verifies REQ-FWHUB-98#a */
static void test_a_never_field_is_refused_under_every_level_and_window(void)
{
    const np_sc_grant_t *grants[] = { NULL, &GRANT_BASELINE, &GRANT_LEVEL_MAX };
    int refused = 1;
    for (size_t g = 0; g < COUNT(grants); g++) {
        refused &= np_sc_admit(NP_SC_MU_FAULT_FLAGS_UNSEATED, grants[g], false) == NP_SC_REFUSE;
        refused &= np_sc_admit(NP_SC_MU_FAULT_FLAGS_UNSEATED, grants[g], true) == NP_SC_REFUSE;
    }
    check(refused, "fault_flags bit 0 is refused at every level, inside the window or not");
    check(np_sc_class(NP_SC_MU_FAULT_FLAGS_UNSEATED) == NP_SC_CLASS_NEVER,
          "fault_flags bit 0 is class NEVER");
    check(np_sc_first_version(NP_SC_MU_FAULT_FLAGS_UNSEATED) == NP_SC_VERSION_NONE,
          "and no content set can name it");
    /* A value outside the enum is no field: refused, and NEVER. */
    check(np_sc_admit(NP_SC_FIELD_COUNT, &GRANT_LEVEL_MAX, true) == NP_SC_REFUSE &&
          np_sc_admit((np_sc_field_t)-1, &GRANT_LEVEL_MAX, true) == NP_SC_REFUSE &&
          np_sc_class(NP_SC_FIELD_COUNT) == NP_SC_CLASS_NEVER &&
          np_sc_field_id(NP_SC_FIELD_COUNT) == NULL,
          "a value outside the field enum is refused");
    /* Positive control: the same window admits an EXTENDED field. */
    check(np_sc_admit(NP_SC_MU_CH_ON_S, &GRANT_BASELINE, true) == NP_SC_ADMIT_CHAR,
          "control: the window that refuses bit 0 admits an extended field");
}

/* @verifies REQ-FWHUB-98#b */
static void test_a_baseline_field_is_admitted_under_general_consent_at_any_level(void)
{
    int ok = 1;
    for (size_t i = 0; i < COUNT(BASELINE_FIELDS); i++) {
        np_sc_field_t f = BASELINE_FIELDS[i];
        ok &= np_sc_class(f) == NP_SC_CLASS_BASELINE;
        ok &= np_sc_first_version(f) == 0U;
        ok &= np_sc_field_id(f) == NULL;
        ok &= np_sc_admit(f, &GRANT_BASELINE, false) == NP_SC_ADMIT_GENERAL;
        ok &= np_sc_admit(f, NULL, false) == NP_SC_ADMIT_GENERAL;
        /* Inside the window a baseline field still travels under general
         * consent, never under the window's markers. */
        ok &= np_sc_admit(f, &GRANT_BASELINE, true) == NP_SC_ADMIT_GENERAL;
    }
    check(ok, "every baseline field is version 0 and admitted under general consent");
}

/* @verifies REQ-FWHUB-98#c REQ-SHDR-12#d */
static void test_an_extended_field_is_never_sent_under_general_consent_until_a_set_names_it(void)
{
    int refused = 1;
    int named_by_none = 1;
    for (size_t i = 0; i < COUNT(EXTENDED_FIELDS); i++) {
        np_sc_field_t f = EXTENDED_FIELDS[i];
        named_by_none &= np_sc_first_version(f) == NP_SC_VERSION_NONE;
        refused &= np_sc_admit(f, &GRANT_BASELINE, false) == NP_SC_REFUSE;
        refused &= np_sc_admit(f, NULL, false) == NP_SC_REFUSE;
        /* The highest level a record can hold, an owner's yes to a version this
         * build has never heard of, admits nothing no set names. */
        refused &= np_sc_admit(f, &GRANT_LEVEL_MAX, false) == NP_SC_REFUSE;
    }
    check(named_by_none, "no content set names an extended field in this build (the gate has not ruled)");
    check(refused, "an extended field is refused under general consent at every level");
    check(NP_SC_VERSION_SHIPPED == 0U,
          "this build knows the baseline alone, as the app's GeneralShdrContent ships");
    /* Positive control: the same fields, same grants, inside the window. */
    int admitted = 1;
    for (size_t i = 0; i < COUNT(EXTENDED_FIELDS); i++) {
        admitted &= np_sc_admit(EXTENDED_FIELDS[i], &GRANT_LEVEL_MAX, true) == NP_SC_ADMIT_CHAR;
    }
    check(admitted, "control: the same fields are admitted inside the window");
}

/* @verifies REQ-FWHUB-98#d */
static void test_an_extended_field_inside_the_window_is_marked_as_the_windows(void)
{
    int ok = 1;
    for (size_t i = 0; i < COUNT(EXTENDED_FIELDS); i++) {
        np_sc_field_t f = EXTENDED_FIELDS[i];
        ok &= np_sc_class(f) == NP_SC_CLASS_EXTENDED;
        ok &= np_sc_admit(f, &GRANT_BASELINE, true) == NP_SC_ADMIT_CHAR;
        ok &= np_sc_admit(f, NULL, true) == NP_SC_ADMIT_CHAR;
    }
    check(ok, "inside the window every extended field is admitted as the window's, never as general consent's");
    int closed = 1;
    for (size_t i = 0; i < COUNT(EXTENDED_FIELDS); i++) {
        closed &= np_sc_admit(EXTENDED_FIELDS[i], &GRANT_BASELINE, false) == NP_SC_REFUSE;
    }
    check(closed, "and the window's end refuses them again (D-39: the stop stands)");
}

/* @verifies REQ-FWHUB-98#e */
static void test_a_missing_or_foreign_grant_reads_as_the_baseline(void)
{
    const np_sc_grant_t level3 = { NP_SC_GRANT_FORMAT, 3U };
    const np_sc_grant_t foreign = { (uint16_t)(NP_SC_GRANT_FORMAT + 1U), 3U };
    const np_sc_grant_t zeroed = { 0U, 3U };
    check(np_sc_grant_level(&level3) == 3U, "a record of this format gives its level");
    check(np_sc_grant_level(NULL) == 0U, "no record reads as the baseline");
    check(np_sc_grant_level(&foreign) == 0U, "a record of another format reads as the baseline");
    check(np_sc_grant_level(&zeroed) == 0U, "a zeroed record reads as the baseline");
}

/* @verifies-none harness self-check: the field table is complete and in enum order */
static void test_np_sc_field_tables_agree(void)
{
    size_t baseline = 0, extended = 0, never = 0;
    int ids = 1;
    for (int f = 0; f < (int)NP_SC_FIELD_COUNT; f++) {
        switch (np_sc_class((np_sc_field_t)f)) {
        case NP_SC_CLASS_BASELINE: baseline++; break;
        case NP_SC_CLASS_EXTENDED: extended++; break;
        case NP_SC_CLASS_NEVER:    never++;    break;
        }
        const char *id = np_sc_field_id((np_sc_field_t)f);
        if (np_sc_class((np_sc_field_t)f) != NP_SC_CLASS_BASELINE) {
            ids &= id != NULL && id[0] >= 'a' && id[0] <= 'z' && strlen(id) <= 64U;
            for (const char *p = id; p != NULL && *p != '\0'; p++) {
                ids &= (*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_';
            }
        }
    }
    check(baseline == COUNT(BASELINE_FIELDS) && extended == COUNT(EXTENDED_FIELDS) && never == 1U,
          "every field has a row, and the classes are the ones these tests walk");
    check(ids, "every extended or never field has an id the app's FIELD_ID pattern accepts");
}

int main(void)
{
    test_a_never_field_is_refused_under_every_level_and_window();
    test_a_baseline_field_is_admitted_under_general_consent_at_any_level();
    test_an_extended_field_is_never_sent_under_general_consent_until_a_set_names_it();
    test_an_extended_field_inside_the_window_is_marked_as_the_windows();
    test_a_missing_or_foreign_grant_reads_as_the_baseline();
    test_np_sc_field_tables_agree();
    printf("\n%s (%d failures)\n", g_failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED", g_failures);
    return g_failures == 0 ? 0 : 1;
}
