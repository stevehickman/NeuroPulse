/*
 * NeurOne Firmware-in-the-Loop Simulator — the clock domains (NP-SIM-FW-001 §36, OI-SIMFW-04, REQ-SIMFW-22 (b) to (d))
 * HOST ONLY.
 *
 * The twin has one virtual timeline (np_sim_now_ms(), np_sim_bus.h).  Each clock the hardware has is a DOMAIN derived from it, and every part
 * of the twin that keeps time on the device reads its own domain, never the timeline:
 *
 *   NP_SIM_CLOCK_HUB     the hub's oscillator: the hub's FreeRTOS tick (np_sim_kernel.c), so the hub's 200 ms heartbeat, and the clock seams
 *                        the hub's drivers call (np_pbm_hal_now_ms, np_mod_vns_hal_now_ms, np_mod_cvns_hal_now_ms, np_mod_cvns_hal_now_unix);
 *   NP_SIM_CLOCK_SYSCLK  the safety MCU's SYSCLK, which SysTick and TIM2 share: np_hal_get_tick_ms and np_hal_tim2_now_us are two readings of
 *                        one count, so their ratio is exact (np_safety_config.h, "Tick liveness"), and the heartbeat watchdog, the impedance
 *                        settle and the cardiac timers run on it;
 *   NP_SIM_CLOCK_LSI     the safety MCU's LSI oscillator, which clocks the independent watchdog (np_safety_config.h, "Hardware independent
 *                        watchdog").
 *
 * What runs on the timeline itself is the world outside the clocks: a heart that beats, a ramp a module's own hardware performs, the time stamp
 * of every event.  A scenario that advances "500 ms" advances the timeline.
 *
 * RATE.  Each domain runs at num/den of the timeline's rate: the ratio of the clock's actual frequency to its nominal one.  The default is 1/1,
 * exact, for every domain (part (c)), and with every domain exact each reads exactly what the one virtual counter read before the domains
 * existed: the same millisecond, the same microsecond (TIM2 wraps where it wrapped).  A rate takes effect from the instant it is set; the
 * reading is continuous across the change.
 *
 * NAMED SCENARIOS (part (d)).  Drift and the LSI spread are scenarios with a name, and their figure is the person's: `hub_drift`,
 * `sysclk_drift` and `lsi_spread` each take num and den from whoever runs them.  NONE carries a figure of its own.  The 29.5 to 34 kHz the
 * safety MCU's header states for the LSI is not built in; nor is any tolerance for the hub's clock or SYSCLK, for which no source states one
 * (docs/human-input/oi-simfw-04-clock-domains.md §2).  A run with a figure says what the firmware does at that ratio, never what the hardware's
 * tolerance is.
 *
 * NOT MODELLED: jitter (each domain is exactly its rate; Q3 of oi-simfw-04-clock-domains.md is open), and anything a clock does other than run
 * at a rate.  What a timing result may be evidence for is unchanged: nothing (REQ-SIMFW-06; Q5 there is open).
 */
#ifndef NP_SIM_CLOCK_H
#define NP_SIM_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { NP_SIM_CLOCK_HUB = 0, NP_SIM_CLOCK_SYSCLK = 1, NP_SIM_CLOCK_LSI = 2, NP_SIM_CLOCK_COUNT } np_sim_clock_t;

/* Every domain back to exact (1/1), re-anchored at the timeline's present.  np_sim_use_real_clock() calls it: a fresh scenario has no rate. */
void np_sim_clock_reset(void);

/* Set domain `d` to run at num/den of the timeline's rate, from now.  Both must be at least 1 (a stopped clock is not a rate: a frozen SysTick is
 * the safety harness's own fault).  Moves the clock to virtual time first, as a scenario's first advance does.  False, and nothing changed, for
 * an unknown domain or a zero. */
bool np_sim_clock_set_rate(np_sim_clock_t d, uint32_t num, uint32_t den);
void np_sim_clock_rate(np_sim_clock_t d, uint32_t *num, uint32_t *den);
bool np_sim_clock_exact(np_sim_clock_t d);

/* The domain's count, in its own microseconds and milliseconds.  The 32-bit millisecond reading wraps as a 32-bit tick does. */
uint64_t np_sim_clock_us(np_sim_clock_t d);
uint64_t np_sim_clock_ms64(np_sim_clock_t d);
uint32_t np_sim_clock_ms(np_sim_clock_t d);

/* The earliest timeline millisecond at which domain `d` reads at least `domain_ms` (its own milliseconds, as np_sim_clock_ms64 counts them):
 * the conversion a scheduler on that domain needs to know when to move the timeline.  The present if the domain is already there. */
uint64_t np_sim_clock_timeline_at(np_sim_clock_t d, uint64_t domain_ms);

/* The hub's clock, as the hub's firmware reads it (its millisecond tick, 32 bits). */
uint32_t np_sim_hub_now_ms(void);

/* Move the timeline, through np_sim_advance_ms (so whatever runs per millisecond runs on the way), until the hub's clock reads at least `hub_ms`
 * of its own milliseconds.  The harness commands that play one of the hub's periodic tasks (safety_run, cvns_run, hrv_run) pace it with this:
 * the run's length is timeline milliseconds, as `advance` counts them; the task's period inside it is the hub's milliseconds, and what the task
 * hands the firmware is stamped with the hub's clock.  With the hub's domain exact, one hub millisecond is one timeline millisecond and a run is
 * what it was before the domains existed.  Returns the timeline milliseconds moved. */
uint32_t np_sim_hub_advance_to(uint64_t hub_ms);

/* The named scenarios of part (d), by name: "hub_drift" (the hub's domain), "sysclk_drift" (SYSCLK), "lsi_spread" (the LSI).  The figure is the
 * caller's.  False for a name that is not one of the three, or a zero. */
bool np_sim_clock_scenario(const char *name, uint32_t num, uint32_t den);
const char *np_sim_clock_name(np_sim_clock_t d);       /* "hub", "sysclk", "lsi" */
const char *np_sim_clock_scenario_name(np_sim_clock_t d);   /* "hub_drift", "sysclk_drift", "lsi_spread" */

#ifdef __cplusplus
}
#endif

#endif /* NP_SIM_CLOCK_H */
