/*
 * NeurOne SW-02 Platform HAL — single declaration point
 * Document: NP-SW-CI-001 §4.8 (phase 8, closes OI-SWCI-21)
 * SW item:  SW-02 (STM32N657 main processor) — IEC 62304 Class B
 *
 * ── What this header is ─────────────────────────────────────────────────────
 *
 * The SW-02 counterpart of firmware/safety_mcu/include/np_safety_hal.h, and it
 * exists for the same reason that one does (NP-SW-CI-001 §4.4.1, OI-SWCI-18):
 * a platform symbol declared by an `extern` line inside the .c file that calls
 * it is a contract with exactly one party.  Nothing cross-checks the definition
 * against the declaration, because the definition is in a different translation
 * unit and C has no mangling — a driver written with the arguments in the wrong
 * order compiles clean and links clean.
 *
 * Every symbol here is declared once.  Both the caller and firmware/platform/
 * include this file, so the compiler compares them.
 *
 * ── What this header is NOT ─────────────────────────────────────────────────
 *
 * It is not the whole SW-02 platform contract.  Further symbols are declared in
 * the module header that owns them and are already single-sourced there —
 * np_cvns_hal_impedance_{start,poll} (np_cvns_reenable.h),
 * np_factory_reset_hal_* (np_factory_reset.h),
 * np_log_hal_part_* (np_log_backend.h), np_pbm_hal_* (np_pbm_hal.h),
 * np_cvfs_hal_load/_save (np_cvns_fault_summary.h), np_gatt_hal_*
 * (np_gatt_server.h), np_safety_hal_spi_transfer (np_safety_spi.h),
 * np_uhdr_hal_* (np_uhdr_key.h) and np_za_platform_* (np_zone_announce.h).
 * They are deliberately NOT restated here: a second declaration of an already
 * single-sourced symbol is a second place to get it wrong.
 * firmware/platform/src/np_platform_stub.c includes those headers directly.
 * np_warranty_hal_trng_generate (np_warranty_token.h) was among them until it
 * was driven, on 2026-12-03 (src/np_platform_trng.c, OI-RESET-04).
 *
 * The full SW-02 platform contract is therefore this file plus those module
 * headers, and the count that tracks it is NP_SW02_PLATFORM_SYMBOL_COUNT below.
 */

#ifndef NP_SW02_PLATFORM_HAL_H
#define NP_SW02_PLATFORM_HAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"     /* np_hub_status_t */
#include "np_accel_shdr.h"    /* np_accel_status_t and the SHDR record types */

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Total number of symbols the SW-02 platform layer owes: those declared in
 * this file plus those declared in the module headers named above.  The
 * split is not restated here; it read "64 + 36 = 100" while the constant was
 * 102, which is why a count belongs in one place.
 *
 * This is not decoration.  firmware/platform/ defines every one as a trap rather
 * than drivers, and the cross-build asserts that the number of definitions it
 * emits equals this constant (NP-SW-CI-001 §4.8).  The count can only change by
 * editing this line, which is the point: a platform symbol appearing or
 * disappearing is a design event, not a build detail.
 *
 * 93 → 94 on 2026-09-02 (NP-SW-CI-001 §4.11, OI-SWCI-41): np_platform_clock_init()
 * was added.  The board clock configuration was always a missing driver; it was
 * the only one the census did not count, because it is called by the startup
 * path rather than by a module.  An uncounted gap in the layer whose purpose is
 * to count the gaps is the census measuring around its own blind spot.
 *
 * 94 → 97 on 2026-09-23 (NP-SW-FAULTMSG-001 §9.6): np_cvfs_hal_load/_save (the
 * cervical offline-fault summary's UHDR blob, OI-LOG-05..07) and np_cvfs_hal_notify
 * (the CVNS_FAULT_STATUS notification, OI-WA-03) — declared in
 * np_cvns_fault_summary.h, the ninth module header.
 *
 * 97 → 98 on 2026-09-23 (NP-FW-HUB-001 Rev 2, OI-FWHUB-01):
 * np_mod_pbm_hal_socket_pwm_set(), the cluster-controller PWM seam for base
 * tiles.  It is the first PBM seam indexed by socket rather than by retired
 * zone slot; the three slot-indexed PBM seams stay until the slot path is
 * deleted, because the slot path still links.
 *
 * 98 → 99 on 2026-09-24 (NP-SOUP-LFS-001 Rev 7 §13.10, OI-LFS-11):
 * np_log_hal_part_close(), declared in np_log_backend.h.  UHDR logs became one
 * file per session, so a session's file must be closed at its end; the seam
 * np_log_hal_part_open() also gained the segment (session counter) argument.
 *
 * 99 → 98 on 2026-09-24 (NP-SOUP-LFS-001 Rev 9 §13.13, OI-LFS-12):
 * np_hal_get_device_session_count() RETIRED.  EMMC-SHDR-09 keeps the count in
 * the Config partition, and np_session_count now persists it there through
 * np_cfg_store — first-party code, not a platform driver.  Its two callers
 * (bring-up and the cervical fault summary) read np_session_count_load() and
 * np_log_session_count() instead.
 *
 * 98 → 100 on 2026-09-25 (OI-WA-03, GitHub #381): the BLE GATT server.
 * np_gatt_hal_register() and np_gatt_hal_notify() (np_gatt_server.h, the BLE
 * host stack under the service table) and np_warranty_hal_trng_generate()
 * (np_warranty_token.h, NP-FW-EMMC-002 §A.3) are added — three seams, all
 * silicon.  np_cvfs_hal_notify() is RETIRED as a seam: it is a row of the
 * server's table, defined in np_gatt_server.c.  +3 − 1 = +2.
 *
 * 100 → 102 on 2026-09-27 (NP-FW-HUB-001 Rev 15, OI-FWHUB-10): the socket
 * path's NTC read, np_mod_pbm_hal_socket_ntc_read(), and the idle PD1
 * self-test, np_mod_pbm_hal_socket_selftest_pd1().  Both are served by the
 * socket's cluster controller (NP-HW-HUB-001 §9.3) and take the socket index,
 * like np_mod_pbm_hal_socket_pwm_set().
 *
 * 102 → 103 on 2026-09-27 (NP-FW-HUB-001 Rev 18, OI-FWHUB-26):
 * np_mod_visual_hal_hall_irq_register(), the goggle Hall edge interrupt.
 * REQ-FWHUB-21 required the cutoff to be an interrupt, and RISK-FWHUB-09
 * listed that interrupt as its control.  Until now no seam could deliver one,
 * so the only in-session cutoff was the telemetry poll.
 *
 * 103 → 101 on 2026-09-28 (NP-FW-NVRAM-001 Rev 11, OI-HEXMAP-01):
 * np_hexmap_nvram_read() and np_hexmap_nvram_write() RETIRED as seams, the way
 * np_hal_get_device_session_count() was.  npmp.bin is a Config-partition file,
 * and np_hexmap_nvram.c now reaches it through np_cfg_store — first-party code,
 * not a platform driver.  np_module_map.h stops being one of the module headers
 * named above.
 *
 * 101 → 119 on 2026-09-28 (NP-SW-CI-001 Rev 33 §4.8.7): the eighteen
 * np_pbm_hal_* symbols np_application references, declared in np_pbm_hal.h,
 * the eleventh module header.  They were always owed.  The census did not
 * count them because the image resolved them from firmware/pbm/src/np_pbm_hal.c,
 * the host-test double, which answers plausibly: an ACK on socket 0, a RAM
 * register file behind I2C, NP_PBM_OK from the safety-MCU enable request.
 * That file is now host-test only.  np_pbm_hal_tia_gain_boot_init() is declared
 * in the same header but has no caller in the image, so it is not owed.
 *
 * 119 → 120 on 2026-11-21 (OI-PRIV-27, NP-PRIV-ANALYSIS-004 H7):
 * np_factory_reset_hal_purge_unmapped(), the R-7a eMMC SANITIZE.  R-5 erases
 * UHDR and cannot purge it (SANITIZE has no LBA scope), so the purge is its
 * own step after the last erase.  It traps like the rest of the reset HAL
 * until the application has an eMMC transport (OI-RESET-01).
 *
 * 120 → 123 on 2026-11-21 (NP-FW-EMMC-002 §C.7, OI-PRIV-35 of
 * NP-PRIV-ANALYSIS-004): np_uhdr_hal_attempts_read(), np_uhdr_hal_attempts_write()
 * and np_uhdr_hal_uptime_ms(), the persisted failed-unlock count and the
 * monotonic uptime the UHDR unlock back-off (REQ-EMMC2-01) is measured in.
 *
 * 123 → 127 on 2026-11-23 (NP-FW-EMMC-002 §C.8, OI-PRIV-34 of
 * NP-PRIV-ANALYSIS-004): np_uhdr_hal_profile_read(), _profile_write(),
 * _profile_erase() and np_uhdr_hal_recovery_kdf(), declared in
 * np_uhdr_profile.h: the per-person key records in Config and the KDF that
 * turns a person's recovery code into the key of their portable wrap.
 *
 * 127 → 128 on 2026-11-24 (NP-FW-EMMC-002 §C.8.7, OI-PRIV-34 of
 * NP-PRIV-ANALYSIS-004): np_uhdr_hal_file_kdf(), declared in np_uhdr_seal.h,
 * the KDF that derives each sealed UHDR file's key from its owner's profile
 * key and the file's random id.
 *
 * 128 → 132 on 2026-11-29 (NP-FW-EMMC-002 §C.8.8, OI-PRIV-34 of
 * NP-PRIV-ANALYSIS-004): np_uhdr_hal_pfile_list(), _pfile_read(),
 * _pfile_write() and _pfile_remove(), declared in np_uhdr_export.h: a
 * profile's sealed files on the UHDR partition, which the export, the import
 * and the profile list read and write.
 *
 * 132 → 133 on 2026-11-30 (OI-PRIV-27 (g), NP-PRIV-ANALYSIS-004;
 * REQ-SW02-17 (d)): np_factory_reset_hal_sanitize_uhdr() is replaced by
 * np_factory_reset_hal_erase_group_sectors() and
 * np_factory_reset_hal_erase_range().  R-5's decision, whether the UHDR range
 * is whole erase groups, moved into np_factory_reset.c, where it is host-tested
 * and no transport can skip it; the platform only reports the group and erases.
 *
 * 133 → 130 on 2026-12-01 (OI-RESET-01): np_factory_reset_hal_erase_group_sectors(),
 * _erase_range() and _purge_unmapped() are the first seams to leave this count
 * because they are DRIVEN, not because they stopped being owed.  They are
 * defined in src/np_platform_emmc.c, on the bootloader's eMMC driver, which
 * np_platform now compiles (without its RPMB binding).  The census counts only
 * np_platform_stub.c, so a driven seam is outside it by construction.
 *
 * 130 → 126 on 2026-12-03 (OI-RESET-04): np_factory_reset_hal_trng_generate(),
 * np_warranty_hal_trng_generate(), np_uhdr_hal_trng_generate() and
 * np_anon_hal_trng_generate() are driven, in src/np_platform_trng.c, on the
 * bootloader's TRNG driver (np_trng.c), which np_platform now compiles.
 *
 * 126 → 124 on 2026-12-03 (OI-RESET-02, OI-RESET-03; REQ-SW02-21):
 * np_factory_reset_hal_zero_shdr() and _zero_config(), R-6 and R-7, are driven
 * in src/np_platform_emmc.c on np_emmc_zero().
 *
 * 124 → 120 on 2026-12-12 (NP-FW-ANON-001 OI-ANON-07): firmware/anon/ is
 * removed, and with it its four trapped seams, np_anon_hal_aes_ctr_crypt(),
 * _emmc_write_scratch(), _emmc_read_scratch() and _emmc_sanitize_scratch().
 * Research anonymisation runs in the app (NP-FW-ANON-001 §1, §2); nothing on
 * the hub calls them.  Its driven TRNG seam, np_anon_hal_trng_generate(),
 * went too, outside this count.
 *
 * 120 → 122 on 2026-12-12 (NP-FW-HUB-001 REQ-FWHUB-123, OI-PRIV-41 point 9 of
 * NP-PRIV-ANALYSIS-004): np_log_hal_count_write() and _count_read(), declared
 * in np_log_backend.h: the session count's copy beside the SHDR log, which the
 * board's file layer will keep with the log itself (OI-LOG-05..07).
 *
 * 122 → 121 on 2026-12-22 (OI-FWHUB-49; REQ-FWHUB-76): np_proto_hal_get_proto_pubkey()
 * is retired with NP_CFG_PROTO_PUB_KEY; the hub verifies a protocol against the paired
 * apps' protocol keys in its pairing table, so no platform seam reports a key.
 *
 * 121 → 122 on 2026-12-22 (NP-SW-CI-001 §4.16): np_fr_hal_warm_reset_flags(),
 * declared in np_factory_reset_config.h: the word holding the factory reset's
 * in-progress flag.  It was the RT1062's SNVS_LPGPR1, written by address, and that
 * address belongs to another peripheral on the STM32N657.  The eMMC and TRNG seams
 * keep their definitions (np_platform_emmc.c, np_platform_trng.c) but are no
 * longer driven: under them np_emmc_unbuilt.c and np_trng_unbuilt.c return
 * errors.  They are not traps, so this count does not include them.
 *
 * 122 → 121 on 2026-12-22 (OI-FWHUB-55; REQ-SW02-27): np_fr_hal_warm_reset_flags()
 * is a driver, src/np_platform_warm_word.c, returning TAMP_BKP9R once the backup
 * domain is open.  The bootloader's boot word is TAMP_BKP8R, through the same
 * np_warm_word_n657.c.
 */
#define NP_SW02_PLATFORM_SYMBOL_COUNT   121

/* ── Core clock (OI-SWCI-41) ──────────────────────────────────────────────────
 *
 * The first platform call the image makes, and the only seam here that the
 * startup path calls rather than a module.
 *
 * The operating frequency is 600 MHz (CLAUDE.md §4.1), and nothing in this
 * repository sets it.  After a cold boot the boot ROM hands over at 400 MHz, or at
 * 64 MHz if a fuse turns its PLL off (ST UM3234 Rev 6, pp. 26-27).  ST's
 * SystemInit() does not touch the clock, and SystemCoreClock starts at HSI_VALUE
 * whatever the part is running at.
 *
 * That gap is not cosmetic.  configSYSTICK_CLOCK_HZ is configCPU_CLOCK_HZ in the
 * FreeRTOS port, so the SysTick reload, and with it every tick, every timeout and
 * the NP_SAFETY_HEARTBEAT_MS interval that keeps the safety MCU's 1.5 s watchdog
 * from firing, is computed from it.  If the core clock is different, every one of
 * those intervals is wrong by the ratio between them, silently and everywhere.
 *
 * Returns the core clock in Hz that it established.  The caller checks that
 * figure against configCPU_CLOCK_HZ and against what the RCC registers
 * actually report (np_app_main.c); a driver here that brings the part up to
 * some other frequency must not be able to pass quietly.
 */
extern uint32_t np_platform_clock_init(void);

/* ── Status LED (OI-HUB-MAIN-02) ─────────────────────────────────────────────
 *
 * The enum moved here from np_hub_control_main.c on 2026-09-01.  It had to:
 * the type is part of the ABI of np_hal_status_led_set(), and an anonymous
 * enum typedef'd in one .c file cannot be named by the definition in another.
 * CLAUDE.md §4.7 owns the meanings — left temple green power LED, red blink on
 * fault. */
typedef enum {
    NP_LED_IDLE    = 0,
    NP_LED_SESSION = 1,
    NP_LED_FAULT   = 2,
    /* Both temple indicators dark: stealth mode (REQ-FWHUB-86, OI-PRIV-37).  Only np_status_led.c asks for it, and
     * never in place of NP_LED_FAULT: stealth suppresses the indicators, and a fault always shows. */
    NP_LED_OFF     = 3
} np_led_state_t;

extern void     np_hal_status_led_set(np_led_state_t state);        /* OI-HUB-MAIN-02 */
/* np_hal_get_device_session_count() (OI-HUB-MAIN-03) RETIRED 2026-09-24 —
 * the count is persisted in the Config partition by np_session_count
 * (OI-LFS-12, NP-SOUP-LFS-001 §13.13). */

/* ── Protocol identity (np_protocol.c) ───────────────────────────────────────
 * np_proto_hal_get_proto_pubkey() is RETIRED (OI-FWHUB-49): it read one Config
 * key, NP_CFG_PROTO_PUB_KEY, that nothing defined.  A protocol is now verified
 * against the protocol keys of the paired apps, which the pairing table holds
 * (np_pairing_proto_keys(); NP-FW-HUB-001 §7.3), so no platform layer supplies
 * the key that decides "headset rejects unsigned or corrupted protocols"
 * (CLAUDE.md §4.2). */
extern np_hub_status_t np_proto_hal_get_device_serial(uint8_t *buf, size_t len);

/* ── PBM scalp tiles (np_mod_pbm.c) — OI-PBM-HAL-01..03 ──────────────────── */
/* freq_mhz is the pulse frequency in millihertz (0 = CW).  A seam that cannot realise it returns an error and drives
 * nothing: it never rounds to a frequency it can (OI-PBMTILE-01). */
extern np_hub_status_t np_mod_pbm_hal_pwm_set(uint8_t slot,
                                              uint8_t cur_a, uint8_t cur_b,
                                              uint32_t freq_mhz, uint8_t duty);
extern float           np_mod_pbm_hal_ntc_read(uint8_t slot);
extern uint16_t        np_mod_pbm_hal_pd_read(uint8_t slot, uint8_t wl_idx);

/* Socket-indexed successor of np_mod_pbm_hal_pwm_set() for base (T1-A) tiles,
 * which have no on-module MCU: the PWM is generated by the socket's cluster
 * controller (NP-HW-HUB-001 Rev 4 §3.2, §9.2), and this seam resolves
 * socket_id → (cluster_id, channel) itself so no caller learns the topology.
 * socket_id is INDEX space (0-based). All-zero arguments = dark.
 * OI-PBM-HAL-04 (np_socket_dispatch.c via np_mod_pbm_socket_drive). */
extern np_hub_status_t np_mod_pbm_hal_socket_pwm_set(uint16_t socket_id,
                                                     uint8_t cur_a, uint8_t cur_b,
                                                     uint32_t freq_mhz, uint8_t duty);

/* The socket's NTC in °C, from the cluster frame (NP-HW-HUB-001 §9.2, §9.3).
 * NP_HUB_OK with *temp_c_out set, or an error with it untouched; a caller
 * treats an unreadable NTC as too hot.
 * OI-PBM-HAL-05 (np_mod_pbm.c pre-drive check, np_pbm_socket_telem.c dose
 * tick). */
extern np_hub_status_t np_mod_pbm_hal_socket_ntc_read(uint16_t socket_id,
                                                      float   *temp_c_out);

/* The LED-emission maintenance test (NP-FW-HUB-001 §6.9, F10): the cluster
 * controller drives one wavelength of the tile at its fixed test setpoint for
 * its fixed pulse and returns the PD1 (forward, behind the PDMS window) count.
 * PD2 is never read here.  NP_HUB_OK with *counts_out set; any error means "not
 * measured".  Called ONLY from a signed maintenance session with the helmet in
 * a dock the hub detects from hardware, never on a head (principal 2026-09-27)
 * — a path that does not exist yet (OI-FWHUB-20), so nothing calls it today
 * and the target implementation must not be reachable any other way.
 * OI-PBM-HAL-06 (the LED-emission maintenance test, NP-FW-HUB-001 §6.9). */
extern np_hub_status_t np_mod_pbm_hal_socket_selftest_pd1(uint16_t  socket_id,
                                                          uint8_t   wl_idx,
                                                          uint16_t *counts_out);

/* ── PBM intranasal (np_mod_intranasal.c) ───────────────────────────────── */
/* The HAL's `side` is one nostril, never both: not the command's np_mod_intranasal_params_t.side, which numbers
 * bilateral, left and right differently (NP_INS_SIDE_*; NP-CONV-001 §6.1). */
#define NP_INS_HAL_LEFT   0U
#define NP_INS_HAL_RIGHT  1U
extern bool            np_mod_ins_hal_auth_check(void);
extern bool            np_mod_ins_hal_pd_contact(void);
extern np_hub_status_t np_mod_ins_hal_pwm_set(uint8_t side,
                                              uint8_t cur_660, uint8_t cur_808,
                                              uint8_t freq_code, uint8_t duty);
extern void            np_mod_ins_hal_pwm_stop(uint8_t side);
extern uint16_t        np_mod_ins_hal_pd_read(uint8_t side, uint8_t wl);

/* ── EEG front end, ADS1299 (np_mod_eeg.c) ──────────────────────────────── */
extern void     np_mod_eeg_hal_spi_write_reg(uint8_t reg, uint8_t val);
extern uint8_t  np_mod_eeg_hal_spi_read_reg(uint8_t reg);
extern void     np_mod_eeg_hal_start_continuous(void);
/* Stop returns NP_HUB_OK when the converter stopped; anything else means the
 * stop did not land and the driver keeps its recording flag so a second stop
 * retries (OI-SIMFW-16, REQ-FWEEG-01). */
extern np_hub_status_t np_mod_eeg_hal_stop_continuous(void);
extern float    np_mod_eeg_hal_read_impedance(uint8_t ch);
extern float    np_mod_eeg_hal_get_band_power(uint8_t band);
extern uint8_t  np_mod_eeg_hal_get_dominant_band(void);
extern void     np_mod_eeg_hal_self_calibrate(void);

/* ── BES/tACS + tDCS drive (np_mod_stim.c) ──────────────────────────────────
 * The 40 uC/cm^2 charge-density limit is enforced by the safety MCU, not here
 * (CLAUDE.md §4.2).  np_mod_stim_hal_dc_set is declared but not yet called by
 * any caller in-tree, so unlike its six siblings it does not appear as an
 * unresolved symbol at link; it is part of the contract regardless.
 *
 * Every seam names the command's two pad sites, each a code of the hardware
 * profile's TES_SITES for the helmet's hardware version (np_hw_profiles.h
 * NP_HW_V<N>_TES_SITE_*), exactly as the command carries them (REQ-FWHUB-133,
 * REQ-FWHUB-134).  For DC the first is the anode and the second the cathode,
 * so there is no polarity argument: the direction of the current is the order
 * the protocol wrote.  The hub has refused a code past the end of the list and
 * two codes that are one site before any seam is called (REQ-FWHUB-135,
 * REQ-FWHUB-136); routing a site to a pad lead is the HAL's (OI-MMSOCK-11:
 * where the T1 pads connect is not specified).  NOT defined here, and open
 * (OI-SIMFW-15): the sign np_mod_stim_hal_read_current carries for DC, and
 * what np_mod_stim_hal_read_charge totals. */
extern np_hub_status_t np_mod_stim_hal_dac_set(uint8_t site_a, uint8_t site_b, uint8_t waveform,
                                               uint16_t freq_mhz, uint16_t amp_ua);
extern np_hub_status_t np_mod_stim_hal_dac_stop(uint8_t site_a, uint8_t site_b);
extern np_hub_status_t np_mod_stim_hal_dc_set(uint8_t anode_site, uint8_t cathode_site,
                                              uint16_t current_ua);
extern np_hub_status_t np_mod_stim_hal_dc_ramp(uint8_t anode_site, uint8_t cathode_site,
                                               uint16_t target_ua, uint16_t ramp_s);
extern float    np_mod_stim_hal_read_impedance(uint8_t site_a, uint8_t site_b);
extern float    np_mod_stim_hal_read_current(uint8_t site_a, uint8_t site_b);
extern uint32_t np_mod_stim_hal_read_charge(uint8_t site_a, uint8_t site_b);

/* ── Auricular VNS + PPG/HRV (np_mod_vns.c) ─────────────────────────────── */
extern float           np_mod_vns_hal_impedance_check(void);
extern np_hub_status_t np_mod_vns_hal_stim_set(uint8_t side, uint32_t freq_mhz,
                                               uint32_t amp_ua, uint16_t pw_us);
extern np_hub_status_t np_mod_vns_hal_stim_stop(uint8_t side);
extern void            np_mod_vns_hal_ppg_start(void);
extern void            np_mod_vns_hal_ppg_stop(void);
extern void            np_mod_vns_hal_eeg_ref_route(bool enable);
extern float           np_mod_vns_hal_get_rmssd(void);
extern float           np_mod_vns_hal_get_coherence(void);
extern float           np_mod_vns_hal_get_hr_bpm(void);
extern uint32_t        np_mod_vns_hal_now_ms(void);                 /* OI-VNS-10 */

/* ── Neural audio entrainment (np_mod_audio.c) ──────────────────────────── */
/* level_half_db is an ABSOLUTE level: dB SPL at the ear x 2, never a percentage.  The implementation owns the
 * calibration from that level to its own drive (it differs per driver); the driver in np_mod_audio.c has already
 * refused anything above NP_AUDIO_MAX_LEVEL_HALF_DB.  The bone transducer is NOT calibrated to dB SPL
 * (NP-HW-AUDIO-001 OI-AUDIOHW-02); it receives the same number as an upper bound on its drive, not a measured level. */
extern np_hub_status_t np_mod_audio_hal_codec_init(void);
extern void  np_mod_audio_hal_set_binaural(uint16_t carrier_hz,
                                           uint32_t beat_mhz, uint8_t level_half_db);
/* Isochronic: the carrier tone, pulsed at rate_mhz (millihertz, as beat_mhz is).  The rate is not the carrier: the
 * driver used to pass the carrier alone and the pulse rate never reached the output stage (OI-AUDIOHW-17). */
extern void  np_mod_audio_hal_set_isochronic(uint16_t carrier_hz, uint32_t rate_mhz,
                                             const np_audio_pulse_shape_t *shape, uint8_t level_half_db);
extern void  np_mod_audio_hal_set_noise(uint8_t type, uint8_t level_half_db);
extern void  np_mod_audio_hal_stop_planar(void);
extern void  np_mod_audio_hal_bone_set(uint16_t freq_hz, uint8_t level_half_db);
extern void  np_mod_audio_hal_bone_stop(void);
extern float np_mod_audio_hal_mesh_impedance(void);

/* ── Visual stimulation (np_mod_visual.c) ───────────────────────────────────
 * np_mod_visual_hal_goggle_seated() and _ir_eye_open() feed two of the three
 * independent layers behind the IEC 62471 MPE ceiling (CLAUDE.md §4.2).  The
 * third is a hardware current limit that no software can defeat, which is the
 * only reason a trap here is a safe failure rather than an unsafe one.
 *
 * How the light is made (REQ-FWHUB-105; the principal, 2026-12-08, OI-FWHUB-45).  The hub refuses a drive whose
 * frequency, or whose EMDR alternation counted across the field, is in the photic zone (REQ-FWHUB-65), but it sees only
 * those two numbers.  A device HAL that made light flicker any other way would drive the zone with no detector armed, so
 * every implementation of these calls is bound by the following:
 *   (a) A duty is realised as LED current, never as switching (the principal, 2026-12-09, OI-FWHUB-47).  Within a drive
 *       period and an EMDR flash the light is steady at the level the duty sets; the only modulation is the drive's own
 *       freq_hz and cadence, which the hub has judged.  Switching at any rate was ruled out, not just switching in the
 *       zone: the phantom array (flicker made visible by eye movements) was seen with full-depth PWM at every rate tested
 *       up to 11 kHz, with group-mean thresholds of 4 to 10 kHz (Kang et al. 2023, Sci Rep 13:11576; Brown et al. 2019,
 *       Light Res Technol 52:371), and the observers who saw it reported more visual discomfort.  With the source most
 *       like a goggle LED (a 1 arc-minute LED at 10,000 cd/m2 against a dark surround), individual observers saw it up to
 *       12.4 kHz, and Brown et al. predict it visible up to about 18 kHz for a 58-degree saccade.  The 1,250 Hz and then
 *       3,000 Hz switching floor this replaces (IEEE 1789-2015's lines) guarded the seizure hazard but not that one.
 *   (b) An EMDR flash lights the drive's zones, wavelength and duty, as np_mod_visual_hal_emdr_set() receives them; each
 *       lens flashes the zones of the mask that are its own.  Which bits are whose is not stated yet (OI-FWHUB-35).
 *   (c) cadence_dhz is one full left-right cycle per period: each lens flashes once a cycle, the field twice.
 *   (d) np_mod_visual_hal_mpe_check() judges the drive it is given, the whole of what the calls that follow will emit.
 * No mode receives both calls: the combined photic and EMDR mode, whose light was never defined, is refused before any
 * HAL call (REQ-FWHUB-78 (m); the principal, 2026-12-08, OI-FWHUB-46). */

/* The whole drive one np_mod_visual_control() call commands, exactly as the calls that follow pass it on: the MPE check
 * judges this, and nothing else is emitted (REQ-FWHUB-105 (d)). */
typedef struct {
    uint8_t  mode;             /* NP_VISUAL_MODE_PHOTIC, _EMDR or _RETINAL_PBM; nothing else reaches the HAL */
    uint16_t zone_mask;        /* the descriptor's twelve bits, unchanged (REQ-FWHUB-78 (l)) */
    uint8_t  wl_sel;           /* 0 = 660 nm, 1 = 808 nm, 2 = both; retinal PBM is always 1 */
    uint8_t  freq_hz;          /* the photic drive; 0 = no photic switching (EMDR and retinal PBM) */
    uint8_t  duty_pct;         /* realised as (a) above */
    uint8_t  emdr_cadence_dhz; /* 0 = no alternation (photic driving and retinal PBM) */
    uint8_t  irlt_enable;      /* 1 adds 808 nm CW at 10 % on the mask; always 0 while IRLT is compiled out (REQ-FWHUB-22) */
} np_mod_visual_drive_t;

extern np_hub_status_t np_mod_visual_hal_led_set(uint16_t zone_mask, uint8_t wl_sel,
                                                 uint8_t freq_hz, uint8_t duty_pct);
extern void np_mod_visual_hal_led_stop(void);
extern bool np_mod_visual_hal_ir_eye_open(void);
extern bool np_mod_visual_hal_goggle_seated(void);  /* false on any fault */
/* Left-right alternation at cadence_dhz tenths of a hertz, one full left-right cycle per period; 0 stops it and the other
 * arguments are then ignored.  Each flash lights zone_mask's zones of the flashing lens at wl_sel and duty_pct, the duty
 * realised as (a) above (OI-VIS-05; REQ-FWHUB-105 (b), (c)). */
extern void np_mod_visual_hal_emdr_set(uint8_t cadence_dhz, uint16_t zone_mask, uint8_t wl_sel, uint8_t duty_pct);
/* True when the drive is within the IEC 62471 MPE ceiling.  Called with the commanded drive before any LED call, so a
 * drive it refuses is never configured (OI-VIS-06; REQ-FWHUB-105 (d)).  A NULL drive is refused. */
extern bool np_mod_visual_hal_mpe_check(const np_mod_visual_drive_t *drive);

/* Goggle Hall edge interrupt (OI-VIS-07; NP-FW-HUB-001 §8.6, REQ-FWHUB-21).
 *
 * Registers the handler the platform calls, in ISR context, on every
 * transition of np_mod_visual_hal_goggle_seated() from true to false, and on
 * any fault that leaves the element unreadable.  The predicate is positive-sense
 * so that a fault answers "not seated", and this edge must be positive-sense
 * for the same reason: losing the sensor fires it.  The contract:
 *   - the not-seated edge is not debounced: a debounce is latency on the one
 *     edge this exists to shorten.  Debouncing the seated edge is the driver's
 *     choice, because nothing emits on it;
 *   - the interrupt is kernel-aware (at or below
 *     configMAX_SYSCALL_INTERRUPT_PRIORITY), because the handler calls
 *     np_safety_spi_request_disable_from_isr();
 *   - np_mod_visual_hal_led_stop() is callable from that ISR;
 *   - NULL disarms the interrupt;
 *   - a return other than NP_HUB_OK means no edge will be delivered, and the
 *     caller refuses emission.
 * Where the element and its magnet sit is OI-BENCH-12 and is below this line.
 * The seam states what the edge means, not which pin carries it. */
typedef void (*np_mod_visual_unseated_isr_t)(void);
extern np_hub_status_t np_mod_visual_hal_hall_irq_register(np_mod_visual_unseated_isr_t on_unseated);

/* ── Cervical VNS bridge (np_mod_cvns.c) — T2 ───────────────────────────────
 * np_mod_cvns_hal_now_ms() is also called by np_session_runner.c and
 * np_hub_control_main.c; the interlock's R-R timing assumes one clock domain
 * across all three, which is exactly the kind of assumption that a shared
 * declaration makes visible and three separate `extern` lines did not. */
extern bool            np_cvns_hal_accessory_present(void);         /* OI-CVNS-HUB-04 */
extern uint32_t        np_mod_cvns_hal_now_ms(void);                /* OI-CVNS-HUB-05 */
extern uint32_t        np_mod_cvns_hal_now_unix(void);              /* OI-CVNS-HUB-06 */
/* OI-CVNS-HUB-09: hub-side per-electrode CVNS impedance measurement.
 * Asynchronous (start once, poll each tick), mirroring the re-enable manager's
 * gate-3 HAL (np_cvns_hal_impedance_start/_poll) — but returns the actual
 * per-electrode kΩ rather than a pass/fail bit, so the advisory impedance step
 * can record genuine values into the library's UHDR/SHDR impedance fields.
 *
 * np_cvns_hal_impedance_measure_start — begin a fresh measurement.  Returns
 *   NP_HUB_OK if the measurement was started, else the flow falls back to the
 *   nominal placeholder (liveness preserved even without a measurement path).
 * np_cvns_hal_impedance_measure_poll — returns true when complete, filling
 *   kohm_out[NP_CVNS_ELECTRODE_COUNT] ([0]=left, [1]=right).  While it returns
 *   false the measurement is still in flight and kohm_out is left untouched.
 *
 * This prose moved here from np_mod_cvns.c when OI-SWCI-40 deleted that file's
 * local `extern`s: a contract stated beside one caller is a contract the other
 * callers and the definition never see. */
extern np_hub_status_t np_cvns_hal_impedance_measure_start(void);   /* OI-CVNS-HUB-09 */
extern bool            np_cvns_hal_impedance_measure_poll(float kohm_out[]); /* OI-CVNS-HUB-09 */

/* ── SHDR accelerometer path (np_accel_shdr.c) ──────────────────────────────
 * NP-FW-EMMC-002 §G/§H.  np_shdr_write_accel_char_record() is the §H
 * characterisation write and is reachable only while a device is enrolled;
 * np_shdr_write_accel_record() is the §G standing path.  The privacy boundary
 * between them is enforced upstream in np_accel_shdr.c, not by these seams. */
extern np_accel_status_t np_imu_read_gap_resultants(float *dst, size_t cap, size_t *out_n);
extern np_accel_status_t np_shdr_write_accel_record(const np_shdr_accel_record_t *rec);
extern np_accel_status_t np_shdr_write_accel_char_record(const np_shdr_accel_char_record_t *rec);
extern np_accel_status_t np_config_read_char_enrolment(np_accel_char_enrolment_t *enr);
extern np_accel_status_t np_config_write_char_enrolment(const np_accel_char_enrolment_t *enr);
extern np_accel_status_t np_config_read_accel_state(np_accel_shdr_state_t *state);
extern np_accel_status_t np_config_write_accel_state(const np_accel_shdr_state_t *state);

#ifdef __cplusplus
}
#endif

#endif /* NP_SW02_PLATFORM_HAL_H */
