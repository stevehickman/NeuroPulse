/*
 * NeurOne Safety MCU — SW01-M04: Thermal Interlock
 * Document: NP-SW-001 Rev 1, NP-FMEA-001 Rev 1 §SW01-M04
 *
 * Reads NTC thermistors on ADC1 for all 5 cranial thermal sense domains + hub.
 * A sense domain is the shell region one thermistor actually senses — a fixed
 * hardware property, NOT a zone (zones are authored socket sets in
 * 00-zones.npps and can be re-cut with no hardware change; NP-HW-HUB-001
 * Rev 3 §4.5.1).  Domain index is therefore not a slot id and not an enable-bit
 * position: every cranial domain cuts the one NP_SAFETY_EN_PBM_CRANIAL bit.
 * Cutoff at 62°C junction temperature (NP_NTC_CUTOFF_DEG_C).
 * Per IEC 60601 42°C case limit; 62°C junction corresponds to ~42°C
 * case surface given PCB thermal resistance.
 *
 * ADC readings are converted to °C through a table computed from the stated
 * 10 kΩ / B = 3950 K NTC divider (derivation beside NTC_ADC[] below).
 * Polling rate: every ~10ms via main-loop SysTick tick counter.
 */

#include "np_safety_config.h"
#include "np_safety_hal.h"
#include "np_safety_protocol.h"
#include <stdint.h>
#include <stdbool.h>

/* HAL: np_hal_get_tick_ms (ms), np_hal_adc_read_channel (0-4095, 12-bit) —
 * both declared in np_safety_hal.h.                                        */

/* ── NTC conversion: the table is computed from the circuit, not typed ───────
 *
 * CIRCUIT (PROVISIONAL, UC-217, OI-SIMFW-24).  The only statement of the sense
 * circuit anywhere in the document set is this file's own header: a 10 kΩ NTC
 * (R25 = 10 kΩ, B = 3950 K) under a 10 kΩ fixed resistor, read by the 12-bit
 * ADC1 (np_safety_hal.h: raw 0..4095).  No hub schematic and no NTC datasheet
 * exists yet, so every input below is a stated value, not a checked one, and
 * the bench measurement of docs/human-input/oi-simfw-24-thermal-divider-bench.md
 * is what turns it into a fact.  Two further properties are implied, not
 * stated, and are inputs the bench must confirm:
 *   - the NTC is the LOW leg (node to ground) and the fixed resistor the high
 *     leg, because the table must descend (hotter reads lower) for the
 *     fail-safe argument in np_hal_adc.c to hold;
 *   - the divider is fed from the ADC's own reference (ratiometric), so Vref
 *     cancels and 3.3 V does not appear in the arithmetic.
 *
 * DERIVATION.  For every whole degree T in 0..110 °C:
 *
 *     R_ntc(T)  = R25 · exp( B · (1/(T + 273.15) − 1/298.15) )      [Ω]
 *     counts(T) = 4096 · R_ntc(T) / (R_ntc(T) + R_FIXED)             [LSB]
 *     NTC_ADC[T] = ceil(counts(T))
 *
 * with R25 = NP_NTC_R25_OHM, B = NP_NTC_B_K and R_FIXED = NP_NTC_RFIXED_OHM
 * (np_safety_config.h: 10000, 3950, 10000).  4096 is the 12-bit ideal
 * transfer (1 LSB = Vref/4096), NP_NTC_ADC_FULL_SCALE; 4095 instead moves
 * no entry by more than 1 count (< 0.05 °C).  ceil, not round, because a
 * higher count is a cooler temperature: rounding each entry UP moves both boundaries the interlock
 * uses (the 61 °C entry for the cutoff, the 55 °C entry for the re-arm) to a
 * count at or above the exact one, so each fires at or below its exact
 * temperature, never above it.  The largest change ceil makes is under one
 * count, about 0.05 °C at 61 °C.  adc_to_celsius() reports t+1 for a count
 * between the t and t+1 entries, so on this table the cutoff (a reading of
 * NP_NTC_CUTOFF_DEG_C, 62) fires above a true 61.0 °C, and the re-arm (a
 * reading of NP_NTC_REARM_DEG_C, 55) needs a true 55.0 °C or below.
 *
 * Checked values (exact count, then entry): 0 °C 3156.99 → 3157 · 25 °C
 * 2048.00 → 2048 · 42 °C 1345.83 → 1346 · 55 °C 939.996 → 940 · 61 °C
 * 792.64 → 793 · 62 °C 770.34 → 771 · 110 °C 205.84 → 206.
 * np_thermal_interlock_tests.c recomputes the circuit with libm and drives
 * the interlock across it, so this table and its derivation cannot drift
 * apart without a failing Class C test.
 *
 * WHAT THIS REPLACED (2026-11-29).  The earlier table ("generated offline;
 * values are approximate") matched no single-B 10 kΩ divider: on the circuit
 * above it read a true 25 °C as 32 °C, a true 62 °C as 57 °C, and cut only
 * once the count fell below 670, a true 66.9 °C; it re-armed at 59.9 °C, not
 * 55 °C.  At every count this table cuts whenever the old one did and
 * re-arms only where the old one did (checked for all 4096 counts), so the
 * change can only make the interlock fire earlier.  NP_NTC_CUTOFF_DEG_C,
 * NP_NTC_REARM_DEG_C and adc_to_celsius() are unchanged.
 *
 * RANGE.  0..110 °C in whole degrees.  A count above the 0 °C entry reads
 * 1 °C (nothing below 0 °C is shown, UC-217); a count below the 110 °C entry,
 * including the ADC fail-safe 0, reads 110 °C and cuts.                     */
static const uint16_t NTC_ADC[111] = {
    /*  0°C */ 3157, 3119, 3079, 3039, 2998, 2956, 2914, 2871, 2828, 2784,
    /* 10°C */ 2739, 2694, 2649, 2603, 2557, 2511, 2465, 2418, 2372, 2325,
    /* 20°C */ 2279, 2232, 2186, 2140, 2094, 2048, 2003, 1958, 1914, 1869,
    /* 30°C */ 1826, 1782, 1740, 1697, 1656, 1615, 1575, 1535, 1496, 1457,
    /* 40°C */ 1420, 1383, 1346, 1311, 1276, 1242, 1208, 1176, 1144, 1113,
    /* 50°C */ 1082, 1052, 1023,  995,  967,  940,  914,  889,  864,  840,
    /* 60°C */  816,  793,  771,  749,  728,  708,  688,  668,  649,  631,
    /* 70°C */  613,  596,  579,  563,  547,  532,  517,  503,  489,  475,
    /* 80°C */  462,  449,  437,  425,  413,  402,  391,  380,  370,  360,
    /* 90°C */  350,  341,  332,  323,  314,  306,  298,  290,  282,  275,
    /*100°C */  268,  261,  254,  247,  241,  235,  229,  223,  217,  212,  206
};

static uint8_t adc_to_celsius(uint16_t adc)
{
    /* Scan table from low index (cold) to high index (hot) */
    for (uint8_t t = 0U; t < 110U; t++) {
        if (adc >= NTC_ADC[t + 1U]) {
            return t + 1U;
        }
    }
    return 110U;
}

/* ── Module state ────────────────────────────────────────────────────────── */
static uint32_t s_last_poll_ms = 0U;
static bool     s_cutoff[NP_NTC_CHANNEL_COUNT];  /* one per sense domain + hub */

#define NP_THERMAL_POLL_MS 10U

np_safe_status_t np_thermal_interlock_init(void)
{
    for (uint8_t i = 0U; i < NP_NTC_CHANNEL_COUNT; i++) {
        s_cutoff[i] = false;
    }
    s_last_poll_ms = 0U;
    return NP_SAFE_OK;
}

void np_thermal_interlock_tick(np_safety_state_t *state)
{
    uint32_t now = np_hal_get_tick_ms();
    if ((now - s_last_poll_ms) < NP_THERMAL_POLL_MS) {
        return;
    }
    s_last_poll_ms = now;

    for (uint8_t ch = 0U; ch < NP_NTC_CHANNEL_COUNT; ch++) {
        uint16_t adc = np_hal_adc_read_channel(ch);
        uint8_t  deg = adc_to_celsius(adc);

        if (deg >= NP_NTC_CUTOFF_DEG_C && !s_cutoff[ch]) {
            s_cutoff[ch] = true;

            if (ch < NP_NTC_CRANIAL_CHANNELS) {
                /* Cranial sense domain over-temp: cut ALL cranial PBM.
                 *
                 * This was `granted_mask &= ~(1U << ch)` — the domain index used
                 * as an enable-bit position, valid only while bits 0–4 were the
                 * five per-zone PBM enables.  Under NP-HW-HUB-001 Rev 3 §7.2 the
                 * cranial lattice has ONE enable bit, so that expression would
                 * clear reserved bits 1–4 for domains 1–4 and cut nothing at all.
                 *
                 * Cutting the whole lattice on any single domain over-temp is the
                 * §7.2 accepted consequence, not a widening of the response: the
                 * safety MCU is the interlock, and over-cutting is a usability
                 * cost, never a hazard.  Selective per-tile throttling lives
                 * elsewhere — the 62 °C hardware current throttle and the
                 * Class B duty=0 path (NP-FW-PBM1064-001 §6.5).
                 *
                 * fault_slot carries the sense-domain index for diagnosis.  It is
                 * NOT a module slot: slots 0–4 are retired and the parser rejects
                 * them, so no other path can write 0–4 here.                    */
                state->granted_mask &= (uint16_t)~NP_SAFETY_EN_PBM_CRANIAL;
                state->fault_slot    = ch;
            } else {
                /* Hub NTC: cut all stimulation */
                state->granted_mask  = 0U;
                state->fault_slot    = NP_FAULT_SLOT_HUB_NTC;
            }
            state->status |= NP_SAFETY_STATUS_THERMAL | NP_SAFETY_STATUS_CUTOFF;
        } else if (deg <= NP_NTC_REARM_DEG_C && s_cutoff[ch]) {
            /* Cooling recovery with 7°C hysteresis: a channel that has fallen
             * back below the re-arm threshold clears its own cutoff latch.
             * Without this, a single transient over-temp reading would keep the
             * cranial lattice (or, for the hub NTC, the whole device) disabled
             * until a power-cycle, because np_spi_watchdog_tick keeps forcing
             * granted_mask=0 while NP_SAFETY_STATUS_THERMAL is set.  Re-granting
             * the enable bit is left to np_spi_watchdog_tick, which recomputes
             * granted_mask from requested_mask once no interlock is asserting.  */
            s_cutoff[ch] = false;
        }
    }

    /* Clear the module-wide THERMAL status only when NO channel remains latched,
     * so one sense domain cooling down cannot unblock the mask while another is
     * still over-temp.  CUTOFF is cleared by np_spi_watchdog_tick on the next valid
     * heartbeat once no other interlock is asserting it. */
    bool any_cutoff = false;
    for (uint8_t ch = 0U; ch < NP_NTC_CHANNEL_COUNT; ch++) {
        if (s_cutoff[ch]) {
            any_cutoff = true;
            break;
        }
    }
    if (!any_cutoff) {
        state->status &= (uint8_t)~NP_SAFETY_STATUS_THERMAL;
    }
}
