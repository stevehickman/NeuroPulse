/*
 * NeurOne Hub Control — Intranasal Y-Probe Driver Host Tests
 * Document: NP-FW-HUB-001 §8.7, NP-HW-NASAL-001 REQ-NASAL-15 (OI-SIMFW-21)
 *
 * REQ-NASAL-15: a drive command that does not fully apply leaves nothing emitting.  A bilateral command writes the
 * left side and then the right.  When the right write failed the driver returned the fault but left the left side
 * emitting, and because it only set its active flag on success, its stop path (which acts only on that flag) could
 * not reach the left side (found by the firmware-in-the-loop simulator, NP-SIM-FW-001 §18).
 *
 * What these tests pin:
 *   1. a bilateral command whose second write fails stops the first side, requests no enable, reports
 *      NP_HUB_ERR_MOD_FAULT, and leaves the driver idle (a later stop is a no-op, a later good command works);
 *   2. the same for a failure on the first write, and for a single-side command that fails;
 *   3. a failure while a previous command is running stops that running command as well;
 *   4. a fully applied command still drives the sides it names and requests the enable (the fix refuses
 *      nothing it used to admit), and the duty ceiling still applies.
 *
 *   5. REQ-NASAL-16 (b): an unauthenticated sleeve on a seated probe is logged to SHDR as a failure once per
 *      insertion, from detect(), and never once per poll.
 *
 * NOT pinned, and deliberately unchanged: authentication is read once, at init (OI-SIMFW-21 point 1, still open).
 *
 * No FreeRTOS, no hardware.  IEC 62304 Class B — SW-02 hub control.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "np_hub_types.h"
#include "np_safety_spi.h"
#include "np_session_log.h"
#include "np_sw02_platform_hal.h"
#include "np_module_registry.h"   /* np_mod_intranasal_lit_channels() */

static int g_failures = 0;

static void check(int cond, const char *name)
{
    if (cond) { printf("PASS: %s\n", name); }
    else      { printf("FAIL: %s\n", name); g_failures++; }
}

np_hub_status_t np_mod_intranasal_detect(uint8_t slot, np_hub_mod_type_t *type_out);
np_hub_status_t np_mod_intranasal_init(uint8_t slot);
np_hub_status_t np_mod_intranasal_control(uint8_t slot, const void *params, uint16_t len);

/* ── Doubles: what the driver asked the hardware to do ───────────────────────── */

static bool     g_auth;
static bool     g_side_on[2];
static uint8_t  g_duty[2];
static int      g_set_calls;
static int      g_fail_on_call;        /* 1-based pwm_set call that fails; 0 = none */
static uint16_t g_req_mask;

void np_safety_spi_request_enable(uint16_t bits)  { g_req_mask |= bits; }
void np_safety_spi_request_disable(uint16_t bits) { g_req_mask &= (uint16_t)~bits; }

static bool     g_contact = true;
static int      g_auth_pass_recs;      /* SHDR authentication records written, by result */
static int      g_auth_fail_recs;
void np_log_shdr_zone_auth(uint8_t slot, np_hub_mod_type_t type, bool pass)
{
    if (slot == NP_HUB_SLOT_INTRANASAL && type == NP_MOD_INTRANASAL) {
        if (pass) { g_auth_pass_recs++; } else { g_auth_fail_recs++; }
    }
}

bool np_mod_ins_hal_auth_check(void) { return g_auth; }
bool np_mod_ins_hal_pd_contact(void) { return g_contact; }
np_hub_status_t np_mod_ins_hal_pwm_set(uint8_t side, uint8_t cur_660, uint8_t cur_808, uint8_t freq_code, uint8_t duty)
{
    (void)freq_code;
    g_set_calls++;
    if (g_set_calls == g_fail_on_call) { return NP_HUB_ERR_GENERIC; }   /* a failed write leaves that side as it was */
    g_side_on[side] = (duty != 0U && (cur_660 != 0U || cur_808 != 0U));
    g_duty[side] = duty;
    return NP_HUB_OK;
}
void np_mod_ins_hal_pwm_stop(uint8_t side) { g_side_on[side] = false; }
uint16_t np_mod_ins_hal_pd_read(uint8_t side, uint8_t wl) { (void)side; (void)wl; return 0U; }

/* ── Helpers ──────────────────────────────────────────────────────────────────── */

#define SLOT NP_HUB_SLOT_INTRANASAL

static void reset(void)
{
    g_auth = true;
    g_contact = true;
    g_side_on[NP_INS_HAL_LEFT] = g_side_on[NP_INS_HAL_RIGHT] = false;
    g_duty[NP_INS_HAL_LEFT] = g_duty[NP_INS_HAL_RIGHT] = 0U;
    g_set_calls = 0;
    g_fail_on_call = 0;
    g_req_mask = 0U;
    (void)np_mod_intranasal_init(SLOT);
}

static np_hub_status_t drive(uint8_t side, uint8_t duty)
{
    np_mod_intranasal_params_t p;
    memset(&p, 0, sizeof p);
    p.side = side; p.freq_code = 40U; p.duty = duty; p.cur_660 = 60U; p.cur_808 = 70U;
    return np_mod_intranasal_control(SLOT, &p, (uint16_t)sizeof p);
}

static bool enable_requested(void) { return (g_req_mask & NP_SAFETY_EN_INTRANASAL) != 0U; }

/* @verifies REQ-NASAL-15 */
static void test_a_failure_on_the_second_side_stops_the_first(void)
{
    reset();
    g_fail_on_call = 2;                           /* bilateral: left is written, right fails */
    np_hub_status_t rc = drive(NP_INS_SIDE_BILATERAL, 20U);
    check(rc == NP_HUB_ERR_MOD_FAULT, "second side fails: the command reports the module fault");
    check(!g_side_on[NP_INS_HAL_LEFT] && !g_side_on[NP_INS_HAL_RIGHT], "second side fails: the left side that was written is stopped, nothing emits");
    check(!enable_requested(), "second side fails: no enable is requested");

    check(np_mod_intranasal_control(SLOT, NULL, 0U) == NP_HUB_OK && !g_side_on[NP_INS_HAL_LEFT] && !g_side_on[NP_INS_HAL_RIGHT],
          "second side fails: a stop afterwards is a harmless no-op");
    g_fail_on_call = 0;
    check(drive(NP_INS_SIDE_BILATERAL, 20U) == NP_HUB_OK && g_side_on[NP_INS_HAL_LEFT] && g_side_on[NP_INS_HAL_RIGHT] && enable_requested(),
          "second side fails: the driver is idle and a good command afterwards drives both sides");
}

/* @verifies REQ-NASAL-15 */
static void test_a_failure_on_the_first_side_leaves_nothing_emitting(void)
{
    reset();
    g_fail_on_call = 1;
    check(drive(NP_INS_SIDE_BILATERAL, 20U) == NP_HUB_ERR_MOD_FAULT, "first side fails: the command reports the module fault");
    check(!g_side_on[NP_INS_HAL_LEFT] && !g_side_on[NP_INS_HAL_RIGHT] && !enable_requested(), "first side fails: nothing emits and no enable is requested");
}

/* @verifies REQ-NASAL-15 */
static void test_a_failing_single_side_command_leaves_nothing_emitting(void)
{
    reset();
    g_fail_on_call = 1;
    check(drive(NP_INS_SIDE_RIGHT, 20U) == NP_HUB_ERR_MOD_FAULT, "right only fails: the command reports the module fault");
    check(!g_side_on[NP_INS_HAL_LEFT] && !g_side_on[NP_INS_HAL_RIGHT] && !enable_requested(), "right only fails: nothing emits and no enable is requested");
}

/* @verifies REQ-NASAL-15 */
static void test_a_failed_command_also_stops_a_running_one(void)
{
    reset();
    check(drive(NP_INS_SIDE_BILATERAL, 20U) == NP_HUB_OK && g_side_on[NP_INS_HAL_LEFT] && g_side_on[NP_INS_HAL_RIGHT] && enable_requested(), "running: a bilateral command is driving");
    g_fail_on_call = g_set_calls + 2;             /* the next command's second write fails */
    check(drive(NP_INS_SIDE_BILATERAL, 10U) == NP_HUB_ERR_MOD_FAULT, "running: the next command fails on its second side");
    check(!g_side_on[NP_INS_HAL_LEFT] && !g_side_on[NP_INS_HAL_RIGHT] && !enable_requested(),
          "running: both sides are stopped and the enable is withdrawn (a half-replaced command is not left running)");
}

/* @verifies REQ-NASAL-15 */
static void test_a_fully_applied_command_still_drives(void)
{
    reset();
    check(drive(NP_INS_SIDE_LEFT, 20U) == NP_HUB_OK && g_side_on[NP_INS_HAL_LEFT] && !g_side_on[NP_INS_HAL_RIGHT] && enable_requested(), "applied: left drives the left only");
    (void)np_mod_intranasal_control(SLOT, NULL, 0U);
    check(!g_side_on[NP_INS_HAL_LEFT] && !enable_requested(), "applied: stop drops the side and the enable");
    check(drive(NP_INS_SIDE_RIGHT, 20U) == NP_HUB_OK && !g_side_on[NP_INS_HAL_LEFT] && g_side_on[NP_INS_HAL_RIGHT], "applied: right drives the right only");
}

/* @verifies REQ-FWHUB-93#j */
static void test_the_driver_reports_which_of_its_four_channels_it_lit(void)
{
    reset();
    check(np_mod_intranasal_lit_channels() == 0U, "channels: nothing is lit after init");
    check(drive(NP_INS_SIDE_BILATERAL, 20U) == NP_HUB_OK && np_mod_intranasal_lit_channels() == 0x0FU,
          "channels: bilateral at both wavelengths lights all four (left 660, left 808, right 660, right 808)");

    np_mod_intranasal_params_t p;
    memset(&p, 0, sizeof p);
    p.side = NP_INS_SIDE_RIGHT; p.freq_code = 40U; p.duty = 20U; p.cur_660 = 60U; p.cur_808 = 0U;
    check(np_mod_intranasal_control(SLOT, &p, (uint16_t)sizeof p) == NP_HUB_OK && np_mod_intranasal_lit_channels() == 0x07U,
          "channels: a right-only command at 660 nm changes the right side only; the left keeps what it drove");
    p.side = NP_INS_SIDE_LEFT; p.cur_660 = 60U; p.cur_808 = 70U; p.duty = 0U;
    check(np_mod_intranasal_control(SLOT, &p, (uint16_t)sizeof p) == NP_HUB_OK && np_mod_intranasal_lit_channels() == 0x04U,
          "channels: a duty of zero lights nothing on its side");

    g_fail_on_call = g_set_calls + 2;
    check(drive(NP_INS_SIDE_BILATERAL, 20U) == NP_HUB_ERR_MOD_FAULT && np_mod_intranasal_lit_channels() == 0U,
          "channels: a command that fails and stops both sides leaves nothing lit");
    g_fail_on_call = 0;
    (void)drive(NP_INS_SIDE_BILATERAL, 20U);
    (void)np_mod_intranasal_control(SLOT, NULL, 0U);
    check(np_mod_intranasal_lit_channels() == 0U, "channels: a stop leaves nothing lit");
    (void)drive(NP_INS_SIDE_BILATERAL, 20U);
    check(drive(NP_INS_SIDE_BILATERAL, 0x40U) == NP_HUB_ERR_INVALID_ARG && np_mod_intranasal_lit_channels() == 0x0FU,
          "channels: a refused command leaves the lit channels as they were");
}

/* The duty ceiling refuses; it does not clamp.  Duty 200 used to reach the emitters as 0x32, a pulse train nobody authored. */
/* @verifies REQ-FWHUB-78#d,f */
static void test_a_duty_above_the_ceiling_is_refused_and_starts_nothing(void)
{
    reset();
    check(drive(NP_INS_SIDE_BILATERAL, 0x33U) == NP_HUB_ERR_INVALID_ARG, "duty: one code above the ceiling is refused");
    check(g_set_calls == 0 && !g_side_on[NP_INS_HAL_LEFT] && !g_side_on[NP_INS_HAL_RIGHT] && !enable_requested(),
          "duty: neither side was written and no enable was requested");
    check(drive(NP_INS_SIDE_BILATERAL, 200U) == NP_HUB_ERR_INVALID_ARG && g_set_calls == 0, "duty: 200 is refused, not written as 0x32");

    check(drive(NP_INS_SIDE_BILATERAL, 0x32U) == NP_HUB_OK && g_duty[NP_INS_HAL_LEFT] == 0x32U && g_duty[NP_INS_HAL_RIGHT] == 0x32U && enable_requested(),
          "duty: exactly the ceiling is accepted and reaches the emitters as authored");
}

/* @verifies REQ-FWHUB-78#f */
static void test_a_refused_duty_leaves_a_running_command_as_it_was(void)
{
    reset();
    check(drive(NP_INS_SIDE_BILATERAL, 20U) == NP_HUB_OK && g_side_on[NP_INS_HAL_LEFT] && g_side_on[NP_INS_HAL_RIGHT], "running: a bilateral command at duty 20 is driving");
    const int calls = g_set_calls;
    check(drive(NP_INS_SIDE_BILATERAL, 0x40U) == NP_HUB_ERR_INVALID_ARG, "running: a later command above the ceiling is refused");
    check(g_set_calls == calls && g_side_on[NP_INS_HAL_LEFT] && g_side_on[NP_INS_HAL_RIGHT] && g_duty[NP_INS_HAL_LEFT] == 20U && g_duty[NP_INS_HAL_RIGHT] == 20U && enable_requested(),
          "running: nothing was written, so the command already emitting is exactly as it was, enable included");
}

/* @verifies REQ-FWHUB-77#b */
static void test_an_unauthenticated_sleeve_is_refused_as_its_own_status(void)
{
    reset();
    g_auth = false;
    (void)np_mod_intranasal_init(SLOT);        /* init reads the sleeve once (OI-SIMFW-21 point 1) */
    check(drive(NP_INS_SIDE_BILATERAL, 20U) == NP_HUB_ERR_SLEEVE_NOT_AUTH, "sleeve: an unauthenticated sleeve is refused as its own status, not -10");
    check(!g_side_on[NP_INS_HAL_LEFT] && !g_side_on[NP_INS_HAL_RIGHT] && !enable_requested() && g_set_calls == 0, "sleeve: nothing is driven and no enable is requested");
}

/* An unauthenticated sleeve on a seated probe is logged to SHDR as a failure, once per insertion.  detect() is the only
 * place it can be seen: the registry calls init() only after detect() succeeds, so init()'s "fail" never ran. */
/* @verifies REQ-NASAL-16#b */
static void test_an_unauthenticated_insertion_is_logged_once(void)
{
    reset();
    np_hub_mod_type_t t = NP_MOD_NONE;
    (void)np_mod_intranasal_detect(SLOT, &t);   /* an authenticated probe: clears the insertion state */
    g_auth_pass_recs = g_auth_fail_recs = 0;

    g_auth = false;
    for (int poll = 0; poll < 10; poll++) {
        check(np_mod_intranasal_detect(SLOT, &t) == NP_HUB_ERR_NOT_PRESENT, "auth: an unauthenticated sleeve is not a probe");
    }
    check(g_auth_fail_recs == 1 && g_auth_pass_recs == 0, "auth: ten polls of one unauthenticated insertion write one failure record");

    g_contact = false;
    (void)np_mod_intranasal_detect(SLOT, &t);   /* removed */
    (void)np_mod_intranasal_detect(SLOT, &t);
    check(g_auth_fail_recs == 1, "auth: nothing is written while no probe is seated");
    g_contact = true;
    (void)np_mod_intranasal_detect(SLOT, &t);   /* seated again */
    (void)np_mod_intranasal_detect(SLOT, &t);
    check(g_auth_fail_recs == 2, "auth: a second insertion of an unauthenticated sleeve is its own record");

    g_auth = true;
    check(np_mod_intranasal_detect(SLOT, &t) == NP_HUB_OK && t == NP_MOD_INTRANASAL && g_auth_fail_recs == 2,
          "auth: a sleeve that authenticates is detected and writes no failure");
}

/* init()'s own failure (a sleeve that authenticated in detect() and not in init()) is the same insertion: it is
 * logged once, by init(), and detect() does not log it again. */
/* @verifies REQ-NASAL-16#b */
static void test_a_failure_seen_by_init_is_not_logged_again_by_detect(void)
{
    reset();
    np_hub_mod_type_t t = NP_MOD_NONE;
    check(np_mod_intranasal_detect(SLOT, &t) == NP_HUB_OK, "race: detect() saw an authenticated sleeve");
    g_auth_pass_recs = g_auth_fail_recs = 0;
    g_auth = false;
    check(np_mod_intranasal_init(SLOT) == NP_HUB_ERR_NOT_PRESENT && g_auth_fail_recs == 1, "race: init() logs the failure");
    (void)np_mod_intranasal_detect(SLOT, &t);
    (void)np_mod_intranasal_detect(SLOT, &t);
    check(g_auth_fail_recs == 1 && g_auth_pass_recs == 0, "race: the rescans that follow write no second record");
}

int main(void)
{
    test_a_failure_on_the_second_side_stops_the_first();
    test_a_failure_on_the_first_side_leaves_nothing_emitting();
    test_a_failing_single_side_command_leaves_nothing_emitting();
    test_a_failed_command_also_stops_a_running_one();
    test_a_fully_applied_command_still_drives();
    test_the_driver_reports_which_of_its_four_channels_it_lit();
    test_a_duty_above_the_ceiling_is_refused_and_starts_nothing();
    test_a_refused_duty_leaves_a_running_command_as_it_was();
    test_an_unauthenticated_sleeve_is_refused_as_its_own_status();
    test_an_unauthenticated_insertion_is_logged_once();
    test_a_failure_seen_by_init_is_not_logged_again_by_detect();
    printf("%s (%d failure%s)\n", g_failures == 0 ? "ALL PASS" : "FAILED", g_failures, g_failures == 1 ? "" : "s");
    return g_failures == 0 ? 0 : 1;
}
