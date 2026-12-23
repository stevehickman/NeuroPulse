/* Document: NP-FW-EMMC-002 Rev 1 §B */
/*
 * NeurOne Device Factory Reset — Host Smoke + Failure-Path Test
 * Build: -DNPTEST_HOST (host execution, not cross-compiled)
 *
 * This is NOT hardware verification.  It confirms that the SNVS read path and
 * the R-5..R-10 logic run on the host without crashing, AND that the
 * abort-safety invariant holds under injected HAL failures:
 *
 *   On ANY failed reset step, reset_in_progress (SNVS_LPGPR1 bit 0) must stay
 *   SET so the next boot re-runs the data wipe — the device must never come up
 *   with user data half-erased.
 *
 * It also verifies bounded-retry behaviour (an always-failing retried step is
 * called exactly NP_FR_HAL_MAX_RETRIES times, never in an unbounded loop) and
 * retry recovery (a transient fault that clears within the retry budget lets
 * the reset complete and clear the flag).
 *
 * Full hardware verification (real eMMC SANITIZE timing, TRNG entropy, live
 * power-loss interruption) is bench work on the STM32N657 target.
 */

#include "np_factory_reset.h"
#include "np_factory_reset_test_hal.h"
#include "np_config.h"                  /* NP_UHDR_LBA_START, NP_UHDR_SIZE_LBA */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Host-side backing for SNVS_LPGPR1 (see np_factory_reset_config.h). */
volatile uint32_t np_fr_host_snvs_lpgpr1 = 0U;

static int g_failures = 0;

static void check(int cond, const char *name)
{
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        g_failures++;
    }
}

/* Reset both the SNVS flag and the HAL control state to a clean pre-reset
 * baseline before each test.  The flag starts clear; np_factory_reset_execute()
 * sets it at R-3. */
static void begin_case(void)
{
    np_fr_host_snvs_lpgpr1 = 0U;
    np_fr_host_hal_reset();
}

/* ── R-7a eMMC SANITIZE (OI-PRIV-27, NP-PRIV-ANALYSIS-004 H7) ────────────────── */

/* @verifies REQ-SW02-13#b */
static void test_purge_runs_after_the_last_erase_and_before_rederive(void)
{
    begin_case();
    check(np_factory_reset_execute() == NP_RESET_OK &&
          strcmp(np_fr_host_hal.trace, "MUSCPW") == 0,
          "R-7a SANITIZE follows the UHDR, SHDR and Config erases and precedes R-10 (MUSCPW)");
    check(np_fr_host_hal.calls_purge_unmapped == 1U, "the purge runs once on a clean reset");

    begin_case();
    np_fr_host_hal.marker_state = NP_FR_MARKER_PRESENT;   /* power cut mid-reset */
    check(np_factory_reset_boot_check() == NP_FR_BOOT_RESUMED &&
          strcmp(np_fr_host_hal.trace, "USCPW") == 0,
          "the boot-check resume purges too, in the same place (USCPW)");

    begin_case();
    np_fr_host_snvs_lpgpr1 = NP_FR_RESET_IN_PROGRESS;
    np_factory_reset_resume_after_powerloss();
    check(strcmp(np_fr_host_hal.trace, "USCPW") == 0,
          "resume_after_powerloss purges too (USCPW)");

    begin_case();
    np_fr_host_hal.fail_zero_config = -1;
    (void)np_factory_reset_execute();
    check(np_fr_host_hal.calls_purge_unmapped == 0U,
          "no purge is reported for erases that did not all happen");
}

/* @verifies REQ-SW02-13#c */
static void test_purge_failure_keeps_the_reset_in_progress(void)
{
    begin_case();
    np_fr_host_hal.fail_purge_unmapped = -1;
    check(np_factory_reset_execute() == NP_RESET_ERR_SANITIZE,
          "execute returns ERR_SANITIZE when R-7a fails");
    check(np_factory_reset_is_in_progress() == true,
          "flag STAYS SET when R-7a (SANITIZE) fails");
    check(np_fr_host_hal.calls_purge_unmapped == NP_FR_HAL_MAX_RETRIES,
          "R-7a bounded retry: called exactly NP_FR_HAL_MAX_RETRIES times");
    check(np_fr_host_hal.calls_trng == 0U && np_fr_host_hal.calls_write_config == 0U,
          "no new salt or token is minted, and nothing is written, after a failed purge");

    begin_case();
    np_fr_host_hal.marker_state = NP_FR_MARKER_PRESENT;
    np_fr_host_hal.fail_purge_unmapped = -1;
    check(np_factory_reset_boot_check() == NP_FR_BOOT_RESUME_FAILED &&
          np_factory_reset_boot_permits_data(NP_FR_BOOT_RESUME_FAILED) == false,
          "a purge that fails at boot: RESUME_FAILED, and UHDR/SHDR are not mounted");
    check(np_factory_reset_is_in_progress() == true, "and the next boot retries");

    begin_case();
    np_fr_host_hal.fail_purge_unmapped = (int)NP_FR_HAL_MAX_RETRIES - 1;   /* transient */
    check(np_factory_reset_execute() == NP_RESET_OK &&
          np_factory_reset_is_in_progress() == false,
          "a transient purge fault inside the retry budget lets the reset complete");
}

/* ── R-5 erase: whole erase groups only (OI-PRIV-27 (g), NP-PRIV-ANALYSIS-004) ── */

/* @verifies REQ-SW02-17#d */
static void test_r5_erases_exactly_the_uhdr_range_when_whole_groups(void)
{
    begin_case();
    check(np_factory_reset_execute() == NP_RESET_OK,
          "with a 1 MiB erase group the reset completes");
    check(np_fr_host_hal.erase_lba == NP_UHDR_LBA_START &&
          np_fr_host_hal.erase_count == NP_UHDR_SIZE_LBA,
          "R-5 asks the platform to erase exactly the UHDR partition, nothing rounded");
    check(np_fr_host_hal.calls_erase_group == 1U && np_fr_host_hal.calls_sanitize_uhdr == 1U,
          "the group is read before the one erase");

    begin_case();
    np_fr_host_hal.erase_group_sectors = 1024U;   /* 512 KiB */
    check(np_factory_reset_execute() == NP_RESET_OK,
          "a 512 KiB group (HC_ERASE_GRP_SIZE 1) also erases UHDR whole");
}

/* @verifies REQ-SW02-17#d */
static void test_r5_refuses_a_larger_or_unknown_group_and_stays_in_progress(void)
{
    begin_case();
    np_fr_host_hal.erase_group_sectors = 4096U;   /* 2 MiB: UHDR starts at 789 MiB, odd */
    check(np_factory_reset_execute() == NP_RESET_ERR_SANITIZE,
          "a 2 MiB group: R-5 fails rather than erase into SHDR");
    check(np_fr_host_hal.calls_sanitize_uhdr == 0U,
          "the platform is never asked to erase an unaligned range");
    check(np_factory_reset_is_in_progress() == true,
          "the reset stays in progress, so the next boot retries");
    check(np_fr_host_hal.calls_purge_unmapped == 0U && np_fr_host_hal.calls_trng == 0U,
          "nothing after R-5 runs: no purge reported, no salt or token minted");

    begin_case();
    np_fr_host_hal.erase_group_unknown = true;    /* ERASE_GROUP_DEF clear or HC size 0 */
    check(np_factory_reset_execute() == NP_RESET_ERR_SANITIZE &&
          np_fr_host_hal.calls_sanitize_uhdr == 0U,
          "an unknown group refuses the erase");

    begin_case();
    np_fr_host_hal.fail_erase_group = true;       /* EXT_CSD unreadable */
    check(np_factory_reset_execute() == NP_RESET_ERR_SANITIZE &&
          np_fr_host_hal.calls_sanitize_uhdr == 0U &&
          np_fr_host_hal.calls_erase_group == NP_FR_HAL_MAX_RETRIES,
          "an unreadable group is retried within the budget, then refused, never assumed");

    begin_case();
    np_fr_host_hal.marker_state = NP_FR_MARKER_PRESENT;
    np_fr_host_hal.erase_group_sectors = 4096U;
    check(np_factory_reset_boot_check() == NP_FR_BOOT_RESUME_FAILED &&
          np_fr_host_hal.calls_sanitize_uhdr == 0U,
          "the boot-time resume applies the same refusal");
}

/* ── A tamper at every step (REQ-SW02-28 (d)) ─────────────────────────────── */
/* A confirmed tamper clears the flag and leaves the eMMC alone, with or without a
 * reset at the same moment.  `step` is the first one that does not happen. */
static void stop_at(int step)
{
    switch (step) {
    case 0: np_fr_host_hal.fail_sanitize_uhdr  = -1; break;   /* R-5  */
    case 1: np_fr_host_hal.fail_zero_shdr      = -1; break;   /* R-6  */
    case 2: np_fr_host_hal.fail_zero_config    = -1; break;   /* R-7  */
    case 3: np_fr_host_hal.fail_purge_unmapped = -1; break;   /* R-7a */
    case 4: np_fr_host_hal.trng_fail_on_call   = 1;  break;   /* R-8  */
    case 5: np_fr_host_hal.trng_fail_on_call   = 2;  break;   /* R-9  */
    default: np_fr_host_hal.fail_write_config  = -1; break;   /* R-10 */
    }
}

/* R-3, the one step before R-5's that #1550's loop does not stop at: the flag is
 * set, a tamper clears it, and a reset comes while the durable marker is being
 * written.  R-4 does nothing (no session is running), so a stop "before R-5"
 * already covers it. */
/* @verifies REQ-SW02-28#d */
static void test_a_tamper_at_r3_leaves_the_data_whole_or_the_reset_resumed(void)
{
    /* The marker never written: no reset ran, nothing was erased. */
    begin_case();
    np_fr_host_hal.fail_marker_write = -1;
    (void)np_factory_reset_execute();
    np_fr_host_snvs_lpgpr1 = 0U;                              /* the tamper */
    np_fr_marker_state_t medium = np_fr_host_hal.marker_state;
    np_fr_host_hal_reset();
    np_fr_host_hal.marker_state = medium;
    check(np_factory_reset_boot_check() == NP_FR_BOOT_NONE && np_fr_host_hal.trace_len == 0U,
          "tamper at R-3, marker never written: nothing was erased and nothing is resumed");

    /* The marker written, the reset stopped before R-5: resumed from the marker. */
    begin_case();
    np_fr_host_hal.fail_sanitize_uhdr = -1;
    (void)np_factory_reset_execute();
    np_fr_host_snvs_lpgpr1 = 0U;
    medium = np_fr_host_hal.marker_state;
    np_fr_host_hal_reset();
    np_fr_host_hal.marker_state = medium;
    check(medium == NP_FR_MARKER_PRESENT && np_factory_reset_boot_check() == NP_FR_BOOT_RESUMED &&
          strcmp(np_fr_host_hal.trace, "USCPW") == 0,
          "tamper after R-3's marker (R-4 does nothing): the next boot erases everything again");
}

/* @verifies REQ-SW02-28#d */
static void test_a_tamper_never_makes_an_interrupted_reset_look_finished(void)
{
    char name[160];
    for (int step = 0; step <= 6; step++) {
        begin_case();
        stop_at(step);
        (void)np_factory_reset_execute();
        np_fr_host_snvs_lpgpr1 = 0U;                          /* the tamper */
        np_fr_marker_state_t medium = np_fr_host_hal.marker_state;
        np_fr_host_hal_reset();                               /* the next boot */
        np_fr_host_hal.marker_state = medium;
        np_fr_boot_t boot = np_factory_reset_boot_check();
        snprintf(name, sizeof(name), "tamper before step %d: the next boot erases everything again", step);
        check(boot == NP_FR_BOOT_RESUMED && strcmp(np_fr_host_hal.trace, "USCPW") == 0, name);

        /* The same, and the resumed reset is stopped and tampered with too. */
        begin_case();
        stop_at(step);
        (void)np_factory_reset_execute();
        medium = np_fr_host_hal.marker_state;
        for (int again = 0; again <= 6; again++) {
            np_fr_host_snvs_lpgpr1 = 0U;
            np_fr_host_hal_reset();
            np_fr_host_hal.marker_state = medium;
            stop_at(again);
            boot = np_factory_reset_boot_check();
            snprintf(name, sizeof(name), "tamper before step %d, then before step %d: no data is served", step, again);
            check(!np_factory_reset_boot_permits_data(boot), name);
            medium = np_fr_host_hal.marker_state;
        }
        np_fr_host_snvs_lpgpr1 = 0U;
        np_fr_host_hal_reset();
        np_fr_host_hal.marker_state = medium;
        check(np_factory_reset_boot_check() == NP_FR_BOOT_RESUMED, "and an undisturbed boot completes it");
    }
}

int main(void)
{
    test_a_tamper_at_r3_leaves_the_data_whole_or_the_reset_resumed();
    test_a_tamper_never_makes_an_interrupted_reset_look_finished();
    test_purge_runs_after_the_last_erase_and_before_rederive();
    test_r5_erases_exactly_the_uhdr_range_when_whole_groups();
    test_r5_refuses_a_larger_or_unknown_group_and_stays_in_progress();
    test_purge_failure_keeps_the_reset_in_progress();

    /* ── Happy path ──────────────────────────────────────────────────────── */

    /* 1: SNVS read does not crash and reports "not in progress" initially. */
    begin_case();
    check(np_factory_reset_is_in_progress() == false,
          "is_in_progress false when flag clear");

    /* 2: A set flag is reported as in-progress. */
    np_fr_host_snvs_lpgpr1 = NP_FR_RESET_IN_PROGRESS;
    check(np_factory_reset_is_in_progress() == true,
          "is_in_progress true when flag set");

    /* 3: Full execute() returns OK and clears the flag (host reboot is no-op). */
    begin_case();
    check(np_factory_reset_execute() == NP_RESET_OK,
          "execute returns NP_RESET_OK");
    check(np_factory_reset_is_in_progress() == false,
          "execute clears reset_in_progress (R-11)");

    /* 4: Resume path on a set flag completes and clears it. */
    begin_case();
    np_fr_host_snvs_lpgpr1 = NP_FR_RESET_IN_PROGRESS;
    np_factory_reset_resume_after_powerloss();
    check(np_factory_reset_is_in_progress() == false,
          "resume_after_powerloss clears flag on success");

    /* ── Abort-safety: flag STAYS SET on any HAL failure ─────────────────── */

    /* 5: R-5 SANITIZE UHDR always fails → ERR_SANITIZE, flag stays set. */
    begin_case();
    np_fr_host_hal.fail_sanitize_uhdr = -1;   /* always fail */
    check(np_factory_reset_execute() == NP_RESET_ERR_SANITIZE,
          "execute returns ERR_SANITIZE when R-5 fails");
    check(np_factory_reset_is_in_progress() == true,
          "flag STAYS SET when R-5 (UHDR SANITIZE) fails");

    /* 6: R-5 always fails → retried exactly NP_FR_HAL_MAX_RETRIES times (bounded). */
    check(np_fr_host_hal.calls_sanitize_uhdr == NP_FR_HAL_MAX_RETRIES,
          "R-5 bounded retry: called exactly NP_FR_HAL_MAX_RETRIES times");

    /* 7: R-6 zero SHDR always fails → ERR_SANITIZE, flag stays set. */
    begin_case();
    np_fr_host_hal.fail_zero_shdr = -1;
    check(np_factory_reset_execute() == NP_RESET_ERR_SANITIZE,
          "execute returns ERR_SANITIZE when R-6 fails");
    check(np_factory_reset_is_in_progress() == true,
          "flag STAYS SET when R-6 (SHDR zero) fails");

    /* 8: R-7 zero Config always fails → ERR_SANITIZE, flag stays set. */
    begin_case();
    np_fr_host_hal.fail_zero_config = -1;
    check(np_factory_reset_execute() == NP_RESET_ERR_SANITIZE,
          "execute returns ERR_SANITIZE when R-7 fails");
    check(np_factory_reset_is_in_progress() == true,
          "flag STAYS SET when R-7 (Config zero) fails");

    /* 9: R-8 TRNG salt (first TRNG call) fails → ERR_TRNG, flag stays set. */
    begin_case();
    np_fr_host_hal.trng_fail_on_call = 1;
    check(np_factory_reset_execute() == NP_RESET_ERR_TRNG,
          "execute returns ERR_TRNG when R-8 (salt) fails");
    check(np_factory_reset_is_in_progress() == true,
          "flag STAYS SET when R-8 (TRNG salt) fails");

    /* 10: R-9 TRNG token (second TRNG call) fails → ERR_TRNG, flag stays set. */
    begin_case();
    np_fr_host_hal.trng_fail_on_call = 2;
    check(np_factory_reset_execute() == NP_RESET_ERR_TRNG,
          "execute returns ERR_TRNG when R-9 (token) fails");
    check(np_factory_reset_is_in_progress() == true,
          "flag STAYS SET when R-9 (TRNG token) fails");
    check(np_fr_host_hal.calls_trng == 2U,
          "R-9 failure means both TRNG calls ran (salt ok, token fail)");

    /* 11: R-10 config-defaults write always fails → ERR_CONFIG, flag stays set. */
    begin_case();
    np_fr_host_hal.fail_write_config = -1;
    check(np_factory_reset_execute() == NP_RESET_ERR_CONFIG,
          "execute returns ERR_CONFIG when R-10 fails");
    check(np_factory_reset_is_in_progress() == true,
          "flag STAYS SET when R-10 (Config write) fails");

    /* ── Retry recovery: transient fault within budget completes the reset ── */

    /* 12: R-5 fails twice then succeeds → execute completes, flag cleared. */
    begin_case();
    np_fr_host_hal.fail_sanitize_uhdr = 2;    /* fail twice, succeed on 3rd */
    check(np_factory_reset_execute() == NP_RESET_OK,
          "execute recovers when R-5 fails twice then succeeds");
    check(np_factory_reset_is_in_progress() == false,
          "flag cleared after retry recovery");
    check(np_fr_host_hal.calls_sanitize_uhdr == NP_FR_HAL_MAX_RETRIES,
          "R-5 retry recovery: called exactly NP_FR_HAL_MAX_RETRIES times");

    /* ── Resume path honours the same invariant ──────────────────────────── */

    /* 13: Resume with an always-failing step leaves the flag SET (next boot retries). */
    begin_case();
    np_fr_host_snvs_lpgpr1 = NP_FR_RESET_IN_PROGRESS;
    np_fr_host_hal.fail_sanitize_uhdr = -1;
    np_factory_reset_resume_after_powerloss();
    check(np_factory_reset_is_in_progress() == true,
          "resume leaves flag SET when wipe fails (next boot retries)");

    /* 14: Resume with a transient fault that clears within budget clears the flag. */
    begin_case();
    np_fr_host_snvs_lpgpr1 = NP_FR_RESET_IN_PROGRESS;
    np_fr_host_hal.fail_zero_shdr = 1;         /* fail once, then succeed */
    np_factory_reset_resume_after_powerloss();
    check(np_factory_reset_is_in_progress() == false,
          "resume clears flag when transient fault recovers");

    /* ── OI-NVRAM-05 option A: the durable marker (NP-FW-NVRAM-001 §3.4.1) ── */

    /* 15: the marker is written before the first erase, and the whole
     * sequence leaves Config with no marker. */
    begin_case();
    check(np_factory_reset_execute() == NP_RESET_OK, "execute with marker returns OK");
    check(strcmp(np_fr_host_hal.trace, "MUSCPW") == 0,
          "R-3 marker precedes R-5/R-6/R-7 erases, R-7a purge and R-10 write (trace MUSCPW)");
    check(np_fr_host_hal.marker_state == NP_FR_MARKER_ABSENT,
          "a completed reset leaves no marker");

    /* 16: a reset that cannot write its marker does not start. */
    begin_case();
    np_fr_host_hal.fail_marker_write = -1;
    check(np_factory_reset_execute() == NP_RESET_ERR_MARKER,
          "execute returns ERR_MARKER when the marker cannot be written");
    check(np_fr_host_hal.trace_len == 0U,
          "nothing is erased when the marker write fails");
    check(np_factory_reset_is_in_progress() == false,
          "flag cleared when the reset never started");
    check(np_factory_reset_boot_check() == NP_FR_BOOT_NONE,
          "boot after a reset that never started: nothing to resume");

    /* 16a: the marker is read back before the first erase — exactly once. */
    begin_case();
    check(np_factory_reset_execute() == NP_RESET_OK, "execute with a durable marker returns OK");
    check(np_fr_host_hal.calls_marker_state == 1U,
          "R-3 reads the marker back exactly once (RISK-LFS-09)");

    /* 16b: THE RISK-LFS-09 CASE.  The marker write is acknowledged and is not
     * durable.  Without the read-back, R-5 would purge UHDR on a marker a
     * power loss would then show absent, and the boot check would not resume:
     * a half-reset device.  With it, the reset does not start. */
    begin_case();
    np_fr_host_hal.marker_write_not_durable = true;
    check(np_factory_reset_execute() == NP_RESET_ERR_MARKER,
          "execute refuses when an acknowledged marker does not read back");
    check(strcmp(np_fr_host_hal.trace, "M") == 0,
          "nothing is erased after a marker that did not read back (trace M)");
    check(np_fr_host_hal.calls_sanitize_uhdr == 0U,
          "R-5 never runs on an unverified marker");
    check(np_factory_reset_is_in_progress() == false,
          "flag cleared when the reset never started");
    check(np_factory_reset_boot_check() == NP_FR_BOOT_NONE,
          "boot after the refused reset: nothing to resume, nothing erased");

    /* 16c: a read-back that cannot tell (UNKNOWN) is not PRESENT either. */
    begin_case();
    np_fr_host_hal.marker_write_not_durable = true;
    np_fr_host_hal.marker_state = NP_FR_MARKER_UNKNOWN;
    check(np_factory_reset_execute() == NP_RESET_ERR_MARKER &&
          np_fr_host_hal.calls_sanitize_uhdr == 0U,
          "an UNKNOWN read-back refuses the reset before R-5");

    /* 17: THE OI-NVRAM-05 CASE.  A power cut after each medium-touching step.
     * A cut is modelled by failing the NEXT step (execute stops with the
     * medium exactly as that step left it) and then clearing LPGPR1, which is
     * what a power removal does to it.  The old design's only signal — the
     * flag — reads false every time; the boot check must still complete the
     * reset, every time. */
    {
        static const struct { const char *after; int which; } cut[] = {
            { "M (marker only)",           1 },
            { "U (UHDR purged)",           2 },
            { "S (SHDR zeroed)",           3 },
            { "C (Config zeroed)",         4 },
            { "C, salt and token drawn",   5 },
        };
        for (unsigned i = 0U; i < sizeof(cut) / sizeof(cut[0]); i++) {
            begin_case();
            switch (cut[i].which) {
            case 1: np_fr_host_hal.fail_sanitize_uhdr = -1; break;
            case 2: np_fr_host_hal.fail_zero_shdr     = -1; break;
            case 3: np_fr_host_hal.fail_zero_config   = -1; break;
            case 4: np_fr_host_hal.trng_fail_on_call  = 1;  break;
            default: np_fr_host_hal.fail_write_config = -1; break;
            }
            (void)np_factory_reset_execute();
            np_fr_host_snvs_lpgpr1 = 0U;                  /* the power loss */
            np_fr_host_hal_control_t medium = np_fr_host_hal;
            np_fr_host_hal_reset();                       /* a fresh boot   */
            np_fr_host_hal.marker_state = medium.marker_state;

            char name[160];
            snprintf(name, sizeof(name),
                     "power cut after %s: flag reads clear (old design misses it)",
                     cut[i].after);
            check(np_factory_reset_is_in_progress() == false, name);
            snprintf(name, sizeof(name),
                     "power cut after %s: boot check completes the reset", cut[i].after);
            check(np_factory_reset_boot_check() == NP_FR_BOOT_RESUMED, name);
            snprintf(name, sizeof(name),
                     "power cut after %s: resume re-runs R-5..R-10 (trace USCPW)",
                     cut[i].after);
            check(strcmp(np_fr_host_hal.trace, "USCPW") == 0, name);
            check(np_fr_host_hal.marker_state == NP_FR_MARKER_ABSENT &&
                  np_factory_reset_is_in_progress() == false,
                  "resumed reset leaves no marker and no flag");
        }
    }

    /* 18: the boot-check matrix. */
    begin_case();
    check(np_factory_reset_boot_check() == NP_FR_BOOT_NONE &&
          np_fr_host_hal.trace_len == 0U,
          "no flag, no marker: boot normally, erase nothing");

    begin_case();
    np_fr_host_snvs_lpgpr1 = NP_FR_RESET_IN_PROGRESS;
    check(np_factory_reset_boot_check() == NP_FR_BOOT_RESUMED,
          "flag set (warm reset), marker absent: resumes");

    begin_case();
    np_fr_host_hal.marker_state = NP_FR_MARKER_NO_STORE;
    check(np_factory_reset_boot_check() == NP_FR_BOOT_RESUMED &&
          strcmp(np_fr_host_hal.trace, "USCPW") == 0,
          "Config with no filesystem: the whole R-5..R-10 re-runs");

    begin_case();
    np_fr_host_hal.marker_state = NP_FR_MARKER_UNKNOWN;
    check(np_factory_reset_boot_check() == NP_FR_BOOT_UNKNOWN &&
          np_fr_host_hal.trace_len == 0U,
          "Config unreadable: UNKNOWN, and nothing is erased");

    begin_case();
    np_fr_host_snvs_lpgpr1 = NP_FR_RESET_IN_PROGRESS;
    np_fr_host_hal.marker_state = NP_FR_MARKER_UNKNOWN;
    check(np_factory_reset_boot_check() == NP_FR_BOOT_UNKNOWN &&
          np_fr_host_hal.trace_len == 0U,
          "flag set but Config unreadable: still UNKNOWN, nothing erased");

    begin_case();
    np_fr_host_hal.marker_state = NP_FR_MARKER_PRESENT;
    np_fr_host_hal.fail_zero_shdr = -1;
    check(np_factory_reset_boot_check() == NP_FR_BOOT_RESUME_FAILED,
          "resume that cannot finish: RESUME_FAILED");
    check(np_factory_reset_is_in_progress() == true &&
          np_fr_host_hal.marker_state == NP_FR_MARKER_PRESENT,
          "failed resume leaves flag set and marker present: next boot retries");

    /* 19: which boot-check results permit UHDR/SHDR to be mounted
     * (OI-NVRAM-17).  Bring-up opens the log partitions on this answer. */
    check(np_factory_reset_boot_permits_data(NP_FR_BOOT_NONE) == true,
          "NONE permits UHDR/SHDR");
    check(np_factory_reset_boot_permits_data(NP_FR_BOOT_RESUMED) == true,
          "RESUMED permits UHDR/SHDR (the factory state)");
    check(np_factory_reset_boot_permits_data(NP_FR_BOOT_RESUME_FAILED) == false,
          "RESUME_FAILED refuses UHDR/SHDR");
    check(np_factory_reset_boot_permits_data(NP_FR_BOOT_UNKNOWN) == false,
          "UNKNOWN refuses UHDR/SHDR");
    check(np_factory_reset_boot_permits_data((np_fr_boot_t)99) == false,
          "a value outside the enum refuses (fail closed)");

    /* 20: end to end, the decision on each boot-check path. */
    begin_case();
    np_fr_host_hal.marker_state = NP_FR_MARKER_UNKNOWN;
    check(np_factory_reset_boot_permits_data(np_factory_reset_boot_check()) == false,
          "Config unreadable at boot: UHDR/SHDR are not mounted");
    begin_case();
    np_fr_host_hal.marker_state = NP_FR_MARKER_PRESENT;
    np_fr_host_hal.fail_zero_shdr = -1;
    check(np_factory_reset_boot_permits_data(np_factory_reset_boot_check()) == false,
          "resume failed at boot: UHDR/SHDR are not mounted");
    begin_case();
    np_fr_host_hal.marker_state = NP_FR_MARKER_PRESENT;
    check(np_factory_reset_boot_permits_data(np_factory_reset_boot_check()) == true,
          "interrupted reset completed at boot: the factory state is mounted");

    printf("\n%s (%d failure(s))\n",
           g_failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED",
           g_failures);
    return g_failures == 0 ? 0 : 1;
}
