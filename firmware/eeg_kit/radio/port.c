/*
 * What ST's link layer needs of the chip: the radio's clocks, its two interrupts, random numbers and quiet moments. Written against
 * linklayer_plat.h, ll_sys.h and evnt_schdlr_gnrc_if.h of the package (include/np_kit_radio.h says under what licence).
 *
 * IT COMPILES AND LINKS, AND NOTHING MORE IS KNOWN. No line of this file has run on a chip, and no test covers it.
 *
 * The processor never sleeps here, so everything about sleep and about giving clocks back is empty on purpose. The library's trace and
 * debug signals are empty too: nothing about a message leaves the chip any other way than sealed.
 */
#include <stdbool.h>

#include "stm32wbaxx.h"

#include "evnt_schdlr_gnrc_if.h"
#include "linklayer_plat.h"
#include "ll_intf.h"
#include "ll_intf_cmn.h"
#include "ll_sys.h"

#include "np_kit_radio.h"
#include "port.h"

/* The interrupt levels, 0 first. The converters' data-ready lines have 4 (src/wba55.rs): only the radio in the middle of an exchange goes
 * before them, and what the link layer holds back while it works begins at 5. */
#define DURING_RADIO 0
#define BETWEEN      5
#define LAST         15

static void (*radio_work)(void);
static void (*low_work)(void);
static volatile bool link_work;
static volatile bool low_again_soon;
static uint32_t number;

/* ---- Clocks ---- */

int32_t np_port_start(void)
{
    /* Between its moments the radio keeps time by the 32 MHz crystal over 1000, for the kit never sleeps. */
    PWR->DBPR |= PWR_DBPR_DBP;
    (void)PWR->DBPR;
    RCC->BDCR1 |= RCC_BDCR1_RADIOSTSEL;
    np_kit_random((uint8_t *)&number, sizeof number);
    return (RCC->BDCR1 & RCC_BDCR1_RADIOSTSEL) == RCC_BDCR1_RADIOSTSEL ? 0 : 1;
}

void LINKLAYER_PLAT_ClockInit(void)
{
    RCC->AHB5ENR |= RCC_AHB5ENR_RADIOEN;
    (void)RCC->AHB5ENR;
}

void LINKLAYER_PLAT_AclkCtrl(uint8_t enable)
{
    if (enable != 0) {
        /* The crystal already runs: the whole chip does by it. */
        RCC->RADIOENR |= RCC_RADIOENR_BBCLKEN;
    } else {
        RCC->RADIOENR &= ~RCC_RADIOENR_BBCLKEN;
    }
}

void LINKLAYER_PLAT_WaitHclkRdy(void) {}
void LINKLAYER_PLAT_NotifyWFIEnter(void) {}
void LINKLAYER_PLAT_NotifyWFIExit(void) {}
void LINKLAYER_PLAT_RCOStartClbr(void) {}
void LINKLAYER_PLAT_RCOStopClbr(void) {}
void LINKLAYER_PLAT_PhyStartClbr(void) {}
void LINKLAYER_PLAT_PhyStopClbr(void) {}
void LINKLAYER_PLAT_SCHLDR_TIMING_UPDATE_NOT(Evnt_timing_t *p_evnt_timing) { (void)p_evnt_timing; }

/* The link layer calibrates by time and not by temperature, so it does not ask. */
void LINKLAYER_PLAT_RequestTemperature(void) {}

/* ---- Interrupts ---- */

void LINKLAYER_PLAT_SetupRadioIT(void (*intr_cb)())
{
    radio_work = intr_cb;
    NVIC_SetPriority(RADIO_IRQn, DURING_RADIO);
    NVIC_EnableIRQ(RADIO_IRQn);
}

void LINKLAYER_PLAT_SetupSwLowIT(void (*intr_cb)())
{
    low_work = intr_cb;
    NVIC_SetPriority(HASH_IRQn, LAST);
    NVIC_EnableIRQ(HASH_IRQn);
}

void np_kit_radio_irq(void)
{
    if (radio_work != 0) {
        radio_work();
    }
    __DSB();
}

void np_kit_radio_low_irq(void)
{
    if (low_work != 0) {
        low_work();
    }
    if (low_again_soon) {
        low_again_soon = false;
        NVIC_SetPriority(HASH_IRQn, BETWEEN);
    }
    __DSB();
}

void LINKLAYER_PLAT_TriggerSwLowIT(uint8_t priority)
{
    if (NVIC_GetActive(HASH_IRQn) == 0) {
        NVIC_SetPriority(HASH_IRQn, priority != 0 ? BETWEEN : LAST);
    } else if (priority != 0) {
        /* It runs now. Its level changes when it is done, and it runs again. */
        low_again_soon = true;
    }
    NVIC_SetPendingIRQ(HASH_IRQn);
}

static uint32_t masked, mask_before;

void LINKLAYER_PLAT_DisableIRQ(void)
{
    const uint32_t before = __get_PRIMASK();
    __disable_irq();
    if (masked++ == 0) {
        mask_before = before;
    }
}

void LINKLAYER_PLAT_EnableIRQ(void)
{
    if (masked > 0 && --masked == 0) {
        __set_PRIMASK(mask_before);
    }
}

static uint32_t radio_off, low_off, others_off, level_before;

void LINKLAYER_PLAT_DisableSpecificIRQ(uint8_t isr_type)
{
    if ((isr_type & LL_HIGH_ISR_ONLY) != 0 && radio_off++ == 0) {
        NVIC_DisableIRQ(RADIO_IRQn);
    }
    if ((isr_type & LL_LOW_ISR_ONLY) != 0 && low_off++ == 0) {
        NVIC_DisableIRQ(HASH_IRQn);
    }
    if ((isr_type & SYS_LOW_ISR) != 0 && others_off++ == 0) {
        level_before = __get_BASEPRI();
        __set_BASEPRI_MAX(BETWEEN << (8 - __NVIC_PRIO_BITS));
    }
}

void LINKLAYER_PLAT_EnableSpecificIRQ(uint8_t isr_type)
{
    if ((isr_type & LL_HIGH_ISR_ONLY) != 0 && radio_off > 0 && --radio_off == 0) {
        NVIC_EnableIRQ(RADIO_IRQn);
    }
    if ((isr_type & LL_LOW_ISR_ONLY) != 0 && low_off > 0 && --low_off == 0) {
        NVIC_EnableIRQ(HASH_IRQn);
    }
    if ((isr_type & SYS_LOW_ISR) != 0 && others_off > 0 && --others_off == 0) {
        __set_BASEPRI(level_before);
    }
}

void LINKLAYER_PLAT_EnableRadioIT(void) { NVIC_EnableIRQ(RADIO_IRQn); }
void LINKLAYER_PLAT_DisableRadioIT(void) { NVIC_DisableIRQ(RADIO_IRQn); }

void LINKLAYER_PLAT_StartRadioEvt(void) { NVIC_SetPriority(RADIO_IRQn, DURING_RADIO); }
void LINKLAYER_PLAT_StopRadioEvt(void) { NVIC_SetPriority(RADIO_IRQn, BETWEEN); }

/* ---- The link layer's other asks ---- */

void LINKLAYER_PLAT_Assert(uint8_t condition)
{
    if (condition == 0) {
        np_kit_restart();
    }
}

void LINKLAYER_PLAT_GetRNG(uint8_t *ptr_rnd, uint32_t len) { np_kit_random(ptr_rnd, len); }

/* ST's own number, and in place of the chip's a new one at each start: nothing on the air may tell one kit from another. */
uint32_t LINKLAYER_PLAT_GetSTCompanyID(void) { return 0x0080E1; }
uint32_t LINKLAYER_PLAT_GetUDN(void) { return number; }

static void choose_time_source(void)
{
    uint16_t frequency = 0;
    (void)ll_intf_cmn_le_select_slp_clk_src(CRYSTAL_OSCILLATOR_SLPTMR, &frequency);
}

void ll_sys_config_params(void)
{
    /* Slower work goes to the lower interrupt, and the next exchange is planned from an interrupt, so a loop that is busy delays neither. */
    (void)ll_intf_cmn_config_ll_ctx_params(1, 1);
    choose_time_source();
    /* The low-power table, for the way this board feeds the radio. */
    (void)ll_intf_cmn_select_tx_power_table(1);
}

void ll_sys_reset(void)
{
    choose_time_source();
    /* 0: the widest tolerance there is, 500 ppm. */
    (void)ll_intf_le_set_sleep_clock_accuracy(0);
}

void ll_sys_bg_process_init(void) { link_work = true; }
void ll_sys_schedule_bg_process(void) { link_work = true; }
void ll_sys_schedule_bg_process_isr(void) { link_work = true; }

void np_port_run(void)
{
    if (link_work) {
        link_work = false;
        ll_sys_bg_process();
    }
}

/* The library reports its own steps on spare pins through these. Nothing is put on a pin. */
void LINKLAYER_DEBUG_SIGNAL_SET(uint32_t signal);
void LINKLAYER_DEBUG_SIGNAL_RESET(uint32_t signal);
void LINKLAYER_DEBUG_SIGNAL_TOGGLE(uint32_t signal);
void LINKLAYER_DEBUG_SIGNAL_SET(uint32_t signal) { (void)signal; }
void LINKLAYER_DEBUG_SIGNAL_RESET(uint32_t signal) { (void)signal; }
void LINKLAYER_DEBUG_SIGNAL_TOGGLE(uint32_t signal) { (void)signal; }

/* ---- Quiet moments ---- */

static ext_evnt_hndl_t quiet;
static volatile bool quiet_now;

static uint32_t quiet_begins(ext_evnt_hndl_t evnt_hndl, uint32_t slot_durn, void *priv_data_ptr)
{
    (void)evnt_hndl;
    (void)slot_durn;
    (void)priv_data_ptr;
    quiet_now = true;
    return 0;
}

/* What of the time may already be gone when the loop sees that it began: one pass of the link layer's background work. */
#define SEEN_LATE 500

int32_t np_kit_radio_quiet(uint32_t micros)
{
    extrnl_evnt_st_t ask = {
        .durn_min = micros + SEEN_LATE,
        .priority = PRIORITY_DEFAULT,
        .blocked = STATE_NOT_BLOCKED,
        .evnt_strtd_cbk = quiet_begins,
    };
    quiet_now = false;
    quiet = evnt_schdlr_rgstr_gnrc_evnt(&ask);
    if (quiet == 0) {
        return 1;
    }
    /* It begins in an interrupt. The host waits meanwhile, and only what the link layer needs to get there is done. */
    const uint32_t from = np_kit_millis();
    while (!quiet_now && np_kit_millis() - from < 500) {
        np_port_run();
    }
    if (quiet_now) {
        return 0;
    }
    (void)evnt_schdlr_unrgstr_gnrc_evnt(quiet);
    return 1;
}

void np_kit_radio_quiet_end(void) { (void)evnt_schdlr_gnrc_evnt_cmplt(quiet); }
