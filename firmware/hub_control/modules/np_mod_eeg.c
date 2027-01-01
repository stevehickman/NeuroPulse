/*
 * NeurOne Hub Control — EEG Module Driver (ADS1299, 8-ch, 500Hz, 24-bit)
 * Document: NP-FW-HUB-001 Rev 1 §8.2
 *
 * The ADS1299 is fixed hardware — always present (detect always returns OK).
 * EEG waveform data is DMA-driven.  The DMA ISR does NOT log: it queues each
 * completed buffer to a task, which calls np_log_eeg_sample_block() (OI-FWHUB-14,
 * NP-FW-HUB-001 §8.2 — the logger is not ISR-safe and refuses an ISR caller).
 * This driver handles configuration, impedance reads, and band-power computation
 * for adaptive feedback.
 *
 * EEG self-calibration at session start:  ADS1299 internal reference is routed
 * to all channels for one calibration epoch; gain/offset coefficients are stored
 * in the Config partition (SHDR) per NP-FW-EMMC-001 Rev 1 §9.
 *
 * HAL stubs:
 *   OI-EEG-01: np_mod_eeg_hal_spi_write_reg(reg, val)     — ADS1299 SPI reg write
 *   OI-EEG-02: np_mod_eeg_hal_spi_read_reg(reg) → uint8_t
 *   OI-EEG-03: np_mod_eeg_hal_start_continuous()           — assert DRDY, start DMA
 *   OI-EEG-04: np_mod_eeg_hal_stop_continuous()
 *   OI-EEG-05: np_mod_eeg_hal_read_impedance(ch) → float kohm
 *   OI-EEG-06: np_mod_eeg_hal_get_band_power(band) → float dB
 *   OI-EEG-07: np_mod_eeg_hal_get_dominant_band() → uint8_t (np_eeg_band_t)
 *   OI-EEG-08: np_mod_eeg_hal_self_calibrate()    — runs internal ref epoch
 */

#include "np_hub_types.h"
#include "np_module_registry.h"
#include "np_session_log.h"
#include "np_cmd_limits.h"
#include "../../common/include/np_shared_constants.h"   /* NP_EEG_SAMPLE_RATE_HZ */
#include <string.h>

#include "np_sw02_platform_hal.h"

/* ADS1299 register addresses */
#define ADS_ID       0x00U
#define ADS_CONFIG1  0x01U
#define ADS_CONFIG2  0x02U
#define ADS_CONFIG3  0x03U
#define ADS_LOFF     0x04U
#define ADS_CH1SET   0x05U   /* through CH8SET at 0x0C */
#define ADS_LOFF_STATP  0x12U
#define ADS_LOFF_STATN  0x13U
#define ADS_GPIO     0x14U

/* CONFIG1 (TI SBAS499C p. 46): bits 7 and 4:3 fixed at 1 and 10b, daisy-chain mode, clock output off, DR in 2:0.
 * The part converts at f_MOD / (64 << DR), f_MOD = f_CLK / 2.  DR 5 is 500 SPS at the nominal 2.048 MHz clock
 * (p. 10).  The reset value, 0x96, is DR 6, 250 SPS: this driver wrote it until 2026-12-23 (REQ-FWEEG-02). */
#define ADS_FCLK_NOMINAL_HZ 2048000U
#define ADS_CONFIG1_DR      5U
#define ADS_CONFIG1_FIXED   0x90U
#define ADS_CONFIG1_RATE    (ADS_CONFIG1_FIXED | ADS_CONFIG1_DR)
_Static_assert(ADS_FCLK_NOMINAL_HZ / 2U / (64U << ADS_CONFIG1_DR) == NP_EEG_SAMPLE_RATE_HZ,
               "CONFIG1 sets a rate other than the one every EEG consumer assumes");
/* CONFIG2 (p. 47): INT_CAL = 1, the test source is the internal one.  No channel is connected to it. */
#define ADS_CONFIG2_INT_CAL 0xD0U
/* CONFIG3 (p. 48): internal reference buffer on.  The bias (DRL) amplifier is OFF: PD_BIAS (bit 2) is 0, and
 * BIASREF_INT (bit 3) = 0 takes its reference from the pin.  The right value depends on the board (OI-FWHUB-73). */
#define ADS_CONFIG3_REFBUF  0xE0U
/* CHnSET: normal input, PGA gain 24 */
#define ADS_CHNSET_GAIN24   0x60U
/* CHnSET: shorted (used for calibration epoch) */
#define ADS_CHNSET_SHORT    0x01U

/* ── State ───────────────────────────────────────────────────────────────────── */

static bool    s_recording  = false;
static uint8_t s_ch_mask    = 0xFFU; /* all 8 channels by default */
static uint8_t s_notch      = 0U;
static uint8_t s_gain       = 6U;    /* 24× */
static uint8_t s_adaptive_out = 0U;

/* ── Detect ──────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_eeg_detect(uint8_t slot, np_hub_mod_type_t *type_out)
{
    (void)slot;
    /* ADS1299 is fixed silicon on the hub PCB — always present.
     * Read the ID register to confirm SPI communication. */
    uint8_t id = np_mod_eeg_hal_spi_read_reg(ADS_ID);
    if ((id & 0x1FU) != 0x1EU) { /* ADS1299: ID[4:0] = 1 1110b */
        return NP_HUB_ERR_NOT_PRESENT;
    }
    *type_out = NP_MOD_EEG;
    return NP_HUB_OK;
}

/* ── Init ────────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_eeg_init(uint8_t slot)
{
    (void)slot;
    s_recording   = false;
    s_ch_mask     = 0xFFU;
    s_notch       = 0U;
    s_gain        = 6U;
    s_adaptive_out= 0U;

    /* Power-on reset sequence per ADS1299 datasheet. */
    np_mod_eeg_hal_spi_write_reg(ADS_CONFIG1, ADS_CONFIG1_RATE);
    np_mod_eeg_hal_spi_write_reg(ADS_CONFIG2, ADS_CONFIG2_INT_CAL);
    np_mod_eeg_hal_spi_write_reg(ADS_CONFIG3, ADS_CONFIG3_REFBUF);

    /* Configure all channels: normal input, PGA 24× */
    for (uint8_t ch = 0U; ch < NP_EEG_CHANNELS; ch++) {
        np_mod_eeg_hal_spi_write_reg(ADS_CH1SET + ch, ADS_CHNSET_GAIN24);
    }

    /* Self-calibration at session start (eliminates gain/offset drift). */
    np_mod_eeg_hal_self_calibrate();

    return NP_HUB_OK;
}

/* ── Control ─────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_eeg_control(uint8_t slot, const void *params, uint16_t len)
{
    (void)slot;

    /* Stop */
    if (params == NULL || len == 0U) {
        if (s_recording) {
            /* OI-SIMFW-16 / REQ-FWEEG-01: clear the flag only when the stop landed.
             * A lost stop leaves it set, so the next stop (or shutdown) tries the
             * converter again, and the caller is told.  One attempt per call. */
            const np_hub_status_t rc = np_mod_eeg_hal_stop_continuous();
            if (rc != NP_HUB_OK) { return rc; }
            s_recording = false;
        }
        return NP_HUB_OK;
    }

    if (len < sizeof(np_mod_eeg_params_t)) {
        return NP_HUB_ERR_INVALID_ARG;
    }

    const np_mod_eeg_params_t *p = (const np_mod_eeg_params_t *)params;

    /* REQ-FWHUB-78 (h): a gain code outside the wire definition's 0..6 is refused before any state or register
     * changes.  It used to be masked into the 3-bit field, so code 8 was recorded as 1x.  REQ-FWHUB-120: so is a
     * notch value the wire does not name (above NP_EEG_NOTCH_MAINS); it used to be stored as authored. */
    if (np_cmd_limits_check(NP_MOD_EEG, params, len) != NP_HUB_OK) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    s_ch_mask     = p->channel_mask;
    s_notch       = p->notch;
    s_gain        = p->gain;
    s_adaptive_out= p->adaptive_out;

    /* Apply gain to enabled channels; power down disabled ones. */
    uint8_t gain_reg = (uint8_t)(p->gain << 4);         /* PGA[2:0] in CHnSET[6:4]; gain <= 6 was checked above */
    for (uint8_t ch = 0U; ch < NP_EEG_CHANNELS; ch++) {
        if (s_ch_mask & (1U << ch)) {
            np_mod_eeg_hal_spi_write_reg(ADS_CH1SET + ch, gain_reg);
        } else {
            /* Power down channel: MUX = 001 (shorted) */
            np_mod_eeg_hal_spi_write_reg(ADS_CH1SET + ch,
                                          (uint8_t)(0x80U | ADS_CHNSET_SHORT));
        }
    }

    if (!s_recording) {
        np_mod_eeg_hal_start_continuous();
        s_recording = true;
    }

    return NP_HUB_OK;
}

/* ── Telemetry ───────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_eeg_telemetry(uint8_t slot, np_telem_record_t *out)
{
    (void)slot;
    if (out == NULL) { return NP_HUB_ERR_INVALID_ARG; }

    out->mod_type = NP_MOD_EEG;
    out->slot     = NP_HUB_SLOT_EEG;

    np_telem_eeg_t *e = &out->data.eeg;

    /* Impedance per channel (kohm) — UHDR */
    for (uint8_t ch = 0U; ch < NP_EEG_CHANNELS; ch++) {
        e->impedance_kohm[ch] = (s_ch_mask & (1U << ch))
                                 ? np_mod_eeg_hal_read_impedance(ch)
                                 : 0.0f;
    }

    /* Band power and dominant band — UHDR */
    e->dominant_band = np_mod_eeg_hal_get_dominant_band();
    for (uint8_t b = 0U; b < 5U; b++) {
        e->band_power_db[b] = np_mod_eeg_hal_get_band_power(b);
    }

    return NP_HUB_OK;
}

/* ── Shutdown ────────────────────────────────────────────────────────────────── */

np_hub_status_t np_mod_eeg_shutdown(uint8_t slot)
{
    return np_mod_eeg_control(slot, NULL, 0U);
}
