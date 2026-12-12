/*
 * NeurOne Firmware-in-the-Loop Simulator — the clock domains' commands (NP-SIM-FW-001 §36, OI-SIMFW-04, REQ-SIMFW-22 (b) to (d))
 * HOST ONLY.  See np_sim_clock.h for the domains and what reads each.
 *
 *   clock_scenario <name> <num> <den>   run a named scenario: the domain it names runs at num/den of the timeline's rate, from now.
 *                                       hub_drift (the hub's clock), sysclk_drift (the safety MCU's SYSCLK: SysTick and TIM2),
 *                                       lsi_spread (the LSI that clocks the independent watchdog).  The figure is the caller's and
 *                                       NONE is built in: a scenario given no figure is refused, not run at a default (part (d)).
 *   clock_exact                         every domain back to exact (1/1), from now; each keeps the count it has (no jump)
 *   clock_status                        each domain's rate and reading
 *
 * Every command answers with one clock_state event: the timeline, and per domain its name, its scenario's name, its rate and its count.
 */
#include "np_sim_bus.h"
#include "np_sim_clock.h"
#include "np_sim_pbm_harness.h"

#include <stdio.h>
#include <string.h>

static void clock_state(const char *cmd, int code)
{
    char doms[512];
    size_t at = 0U;
    for (unsigned i = 0U; i < (unsigned)NP_SIM_CLOCK_COUNT; i++) {
        uint32_t num = 0U, den = 0U;
        np_sim_clock_rate((np_sim_clock_t)i, &num, &den);
        const int n = snprintf(&doms[at], sizeof doms - at, "%s{\"name\":\"%s\",\"scenario\":\"%s\",\"num\":%u,\"den\":%u,\"exact\":%s,\"ms\":%llu}",
                               i == 0U ? "" : ",", np_sim_clock_name((np_sim_clock_t)i), np_sim_clock_scenario_name((np_sim_clock_t)i),
                               (unsigned)num, (unsigned)den, np_sim_clock_exact((np_sim_clock_t)i) ? "true" : "false",
                               (unsigned long long)np_sim_clock_ms64((np_sim_clock_t)i));
        if (n < 0 || (size_t)n >= sizeof doms - at) { break; }
        at += (size_t)n;
    }
    np_sim_emit("{\"ev\":\"clock_state\",\"cmd\":\"%s\",\"code\":%d,\"t\":%llu,\"domains\":[%s]}", cmd, code,
                (unsigned long long)np_sim_now_ms64(), doms);
}

bool np_simh_clock_line(const char *cmd, char *a, char *b, char *c)
{
    if (strcmp(cmd, "clock_scenario") == 0) {
        if (a == NULL || b == NULL || c == NULL) {
            np_sim_emit("{\"ev\":\"error\",\"what\":\"clock_scenario <hub_drift|sysclk_drift|lsi_spread> <num> <den>: the figure is the caller's, and no scenario has one built in\"}");
            return true;
        }
        const uint32_t num = NP_SIMH_U32(b);
        const uint32_t den = NP_SIMH_U32(c);
        if (!np_sim_clock_scenario(a, num, den)) {
            /* The name is not echoed: it came from a client.  A zero is not a rate (a stopped clock is the safety harness's own fault). */
            np_sim_emit("{\"ev\":\"error\",\"what\":\"clock_scenario: the name must be hub_drift, sysclk_drift or lsi_spread, and num and den at least 1\"}");
            return true;
        }
        clock_state(cmd, 0);
        return true;
    }
    if (strcmp(cmd, "clock_exact") == 0) {
        for (unsigned i = 0U; i < (unsigned)NP_SIM_CLOCK_COUNT; i++) { (void)np_sim_clock_set_rate((np_sim_clock_t)i, 1U, 1U); }
        clock_state(cmd, 0);
        return true;
    }
    if (strcmp(cmd, "clock_status") == 0) {
        clock_state(cmd, 0);
        return true;
    }
    return false;
}
