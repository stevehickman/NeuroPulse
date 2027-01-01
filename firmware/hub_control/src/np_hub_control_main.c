/*
 * NeurOne Hub Control Program — FreeRTOS Task Definitions and Entry Point
 * Document: NP-FW-HUB-001 Rev 1 §2
 *
 * Five tasks (this banner said "four" until 2026-09-14 — task_protocol_rx was
 * omitted, and the document register inherited the undercount; OI-FWHUB-08):
 *
 *   task_safety_heartbeat  (prio 4 — REALTIME)
 *     Sends SPI heartbeat to safety MCU every NP_SAFETY_HEARTBEAT_MS.
 *     Never suspends for longer than that.  If the safety MCU returns a fault,
 *     posts NP_EV_SAFETY_FAULT to abort the running session.
 *
 *   task_hub_control  (prio 3 — HIGH)
 *     Waits for NP_EV_SESSION_START, then calls np_runner_run() which blocks
 *     until the session completes or is aborted.
 *
 *   task_protocol_rx  (prio 2 — NP_HUB_TASK_PRIO_CONTROL - 1)
 *     Waits in np_transport_take() on the transport mailbox, at most
 *     NP_PAIRING_RESET_POLL_MS at a time, and samples the rear toggle for the
 *     physical pairing reset between takes (REQ-FWHUB-103 (f)): the pairing
 *     table is not reentrant, and this is its one task.  On a complete
 *     blob it calls np_runner_load() on the lent mailbox buffer — which
 *     verifies the Ed25519 signature and, on success, posts
 *     NP_EV_SESSION_START to wake task_hub_control — then np_transport_release()
 *     zeroes the blob and frees the mailbox, so no plaintext protocol is left
 *     in RAM.
 *
 *     SEPARATE FROM task_hub_control ON PURPOSE: np_runner_run() blocks for the
 *     whole session, so one task doing both could not accept the next protocol
 *     until the current one finished, and the transport's single-slot mailbox
 *     would backpressure for the session's duration rather than for the handoff.
 *
 *   task_telemetry  (prio 2 — NORMAL)
 *     Calls np_log_flush() every NP_LOG_UHDR_FLUSH_MS to ensure eMMC
 *     write-through.  It holds the logger lock across the sync, so a runner
 *     record logged meanwhile waits for it (OI-FWHUB-19); the heartbeat does not.
 *
 *   task_module_detect  (prio 1 — LOW)
 *     Polls the accessory slots for insertion/removal while no session holds
 *     the session lease (OI-FWHUB-17), re-initialising a slot only when its
 *     presence or type changes (OI-FWHUB-16).
 *
 * Entry: np_hub_control_app_main() — called by the main processor's
 * post-bootloader application startup code after clocks, eMMC, and USB-C PD
 * negotiation are complete.
 *
 * HAL stubs:
 *   OI-HUB-MAIN-01: np_transport_take(timeout_ms, &blob, &len, &challenge, &src) / np_transport_release()
 *     Blocks until a protocol blob arrives from BLE GATT or USB-C CDC transport,
 *     lends it in place until released, and consumes the one-time upload
 *     challenge as it takes it (REQ-FWHUB-97).
 *   OI-HUB-MAIN-02: np_hal_status_led_set(state) — left-temple power LED, driven only through np_status_led.c.
 *   OI-HUB-MAIN-03: RETIRED 2026-09-24 (OI-LFS-12) — the device session count
 *                   is np_session_count_load() from the Config partition.
 */

#include "np_hub_types.h"
#include "np_module_registry.h"
#include "np_protocol.h"
#include "np_mod_visual.h"
#include "np_ppx_detect.h"
#include "np_session_runner.h"
#include "np_session_lease.h"   /* OI-FWHUB-17: detect/session exclusion */
#include "np_session_stop.h"     /* SWR-SS-06 */
#include "np_upload_check.h"     /* SWR-UP-01 */
#include "np_pbm_socket_telem.h" /* OI-FWHUB-10: idle tile health pass */
#include "np_session_log.h"
#include "np_layout_bind.h"   /* REQ-FWHUB-64 */
#include "np_pbm_cal_bridge.h" /* REQ-FWHUB-64: the PBM library asks the hub for valid addresses and module calibration */
#include "np_image_floor.h"
#include "np_log_backend.h"
#include "np_session_count.h"   /* OI-LFS-12: persisted device session count */
#include "np_transport.h"
#include "np_safety_spi.h"
#include "np_cvns_reenable.h"
#include "np_cvns_fault_summary.h"
#include "np_gatt_server.h"     /* OI-WA-03: BLE GATT service */
#include "np_consumables.h"     /* OI-ACC-08: CONSUMABLE_STATUS producer */
#include "np_pause_limit.h"     /* SWR-SS-05: the owner's pause time limit */
#include "np_pairing_table.h"   /* REQ-FWHUB-94: the secure channel's pairing table (OI-SIMFW-71) */
#include "np_pairing_reset.h"   /* REQ-FWHUB-103: the physical pairing reset (a long hold of the rear toggle) */
#include "np_status_led.h"      /* REQ-FWHUB-85/-85: the indicators and stealth mode (OI-PRIV-37) */
#include "np_ppx_config.h"      /* REQ-FWHUB-71: the detector's clinician switches */
#include "np_cardiac_sens.h"    /* REQ-FWHUB-74: the cardiac cutoff's sensitivity */
#include "np_factory_reset.h"   /* OI-NVRAM-17: interrupted-reset boot check */
#include "np_reset_cmd.h"       /* REQ-FWHUB-102: the factory-reset command (OI-PRIV-27) */
#include "np_modref_book.h"     /* REQ-FWHUB-143: the module book a predicted fault's module is looked up in */
#include "np_prediction_resolve.h" /* REQ-FWHUB-150 (e): which module a predicted fault names */
#include "np_prediction_store.h" /* REQ-FWHUB-150: the fleet's predicted faults (OI-PRIV-126) */
#include "np_profile_cmd.h"     /* REQ-FWHUB-139: the profile-unlock command (OI-PRIV-34) */
#include "np_transfer_secret.h" /* REQ-FWHUB-146: a hand-over an earlier commit still owes */
#include "np_warranty_token.h"  /* REQ-FWHUB-110 (g): the token's lock */
#include "np_fault_state.h"    /* REQ-FWHUB-151: the faults as latest state, read at bring-up */
#include "np_storage_health.h" /* REQ-FWHUB-153: the eMMC's own wear verdicts, read once at bring-up */
#include "np_port_auth.h"      /* REQ-FWHUB-142: the slots' verdicts, read at bring-up */
#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"
#include "semphr.h"
#include <string.h>

#include "np_sw02_platform_hal.h"
#include "np_module_usage.h"
#include "np_work_env.h"

/* np_transport_take / np_transport_release (OI-HUB-MAIN-01) are implemented by np_transport.c
 * and declared in np_transport.h — the BLE GATT / USB-C CDC transport feeds it
 * via np_transport_feed(). */

/* np_led_state_t and the two np_hal_* seams below it moved to
 * np_sw02_platform_hal.h on 2026-09-01 (NP-SW-CI-001 §4.8.4).  The local copy
 * of the enum outlived that move because nothing compared the two; deleting it
 * is part of closing OI-SWCI-40. */

/* Cervical VNS module bridge (OI-CVNS-HUB-08): the safety-heartbeat task hands
 * the fresh granted mask + MCU status to np_mod_cvns so its next tick advances
 * the library enable/impedance state machine.  Declared extern here (registry
 * idiom — module drivers expose no per-module header). */
extern void np_mod_cvns_set_heartbeat_status(uint16_t granted_mask,
                                             uint8_t  mcu_status);

/* Cervical VNS impedance cross-validation (OI-CVNS-HUB-11): the heartbeat task
 * also hands the safety MCU's per-electrode impedance report (parsed from the
 * extended reply) to np_mod_cvns, which compares it against the hub's own
 * measurement.  Single-writer: only this task publishes the snapshot. */
extern void np_mod_cvns_set_mcu_impedance(const float kohm[], bool valid);

/* Cervical VNS PPG-ISR seam (OI-CVNS-HUB-07): the platform PPG ADC ISR calls
 * np_hub_ppg_isr_sample() (below), which forwards to the module's Pan-Tompkins
 * feed.  Declared extern here (registry idiom — module drivers expose no header). */
extern void     np_mod_cvns_push_ppg(uint32_t sample, uint32_t timestamp_ms);

/* ── Globals ──────────────────────────────────────────────────────────────────── */

static EventGroupHandle_t g_hub_events;

/* There is no protocol receive buffer here.  task_protocol_rx hashes, verifies
 * and loads the blob in the transport's own mailbox buffer, under the mailbox
 * lease (np_transport_take / np_transport_release, NP-FW-HUB-001 §2.3).  Until
 * 2026-11-30 it copied the blob into a static g_proto_buf first: a second
 * NP_HUB_PROTO_BLOB_MAX-byte copy of the same protocol in the STAGING region
 * (the CI tripwire "Assert the SW-02 image fits its budgets"), and a second
 * plaintext copy to zero (REQ-FWHUB-84). */

/* OI-FWHUB-14: the logger is task-context only (np_session_log.h).  An ISR
 * caller is a programming error the logger refuses; the assert makes it loud at
 * bring-up instead of a silently missing EEG block. */
static bool log_in_isr(void)
{
    bool in_isr = (xPortIsInsideInterrupt() != pdFALSE);
    configASSERT(!in_isr);
    return in_isr;
}

/* OI-FWHUB-19: the session logger's lock and its fault queue's critical
 * section (np_session_log.h).  Recursive, because np_log_flush() drains the
 * adaptation ring through np_log_adapt_event().  A mutex, so a runner waiting
 * on task_telemetry's sync lends it its priority.  The heartbeat never takes
 * it: its SHDR faults go through the queue, whose critical section only raises
 * BASEPRI for a few stores. */
static SemaphoreHandle_t s_log_mutex;

/* REQ-FWHUB-110 (g): the warranty token's lock (np_warranty_token.h).  Two tasks reach the token: the BLE host task
 * reads it for WARRANTY_TOKEN, and task_protocol_rx replaces it on the new-token command.  A mutex of its own, not the
 * Config store's, which the store takes inside every call the token module makes. */
static SemaphoreHandle_t s_wtoken_mutex;

static void wtoken_lock(void)
{
    (void)xSemaphoreTake(s_wtoken_mutex, portMAX_DELAY);
}

static void wtoken_unlock(void)
{
    (void)xSemaphoreGive(s_wtoken_mutex);
}

static void log_lock(void)
{
    (void)xSemaphoreTakeRecursive(s_log_mutex, portMAX_DELAY);
}

static void log_unlock(void)
{
    (void)xSemaphoreGiveRecursive(s_log_mutex);
}

static uint32_t log_crit_enter(void)
{
    return (uint32_t)portSET_INTERRUPT_MASK_FROM_ISR();
}

static void log_crit_exit(uint32_t saved)
{
    portCLEAR_INTERRUPT_MASK_FROM_ISR(saved);
}

/* ── task_safety_heartbeat ────────────────────────────────────────────────────── */

/* No cervical VNS re-enable lifecycle event is written to SHDR, the cutoff
 * included (REQ-FWHUB-91; the principal's ruling on OI-PRIV-22
 * (NP-PRIV-ANALYSIS-004), 2026-11-23: a safety interlock that trips on a
 * reading of the wearer → UHDR).  The cutoff withdraws the CVNS grant, which
 * the safety SPI latches cause-free into the session-end record's
 * stopped_early flag (REQ-FWHUB-89 (c)). */

/* Active user posted by np_hub_set_active_user() (app-transport task), sent to
 * the safety MCU by task_safety_heartbeat.  Single writer each way. */
static volatile uint32_t s_active_user_tag     = 0U;
static volatile bool     s_active_user_pending = false;

static void task_safety_heartbeat(void *arg)
{
    (void)arg;
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        np_session_state_t state = np_runner_get_state();

        /* ── OI-CVNS-HUB-01: cervical VNS re-enable after cardiac cutoff ──
         * Drive the three-gate state machine and set the CVNS_REENABLE flag
         * BEFORE building this beat's TX frame, using the MCU status from the
         * most recent reply.  Setting the bit first (rather than mirroring it
         * one beat late) guarantees the CVNS_REENABLE and ACTIVE bits in the
         * SAME frame are mutually consistent: on any beat where the session is
         * not RUNNING the machine resets and the bit clears, so the frame can
         * never carry CVNS_REENABLE=1 with ACTIVE=0 during teardown.  The
         * machine is the ONLY source of the bit.                            */
        /* Per-user cardiac scope: forward a posted active-user change while no
         * session is running (the safety MCU ignores one mid-session). */
        if (s_active_user_pending && (state == NP_SESSION_IDLE)) {
            if (np_safety_spi_send_active_user(s_active_user_tag) == NP_HUB_OK) {
                s_active_user_pending = false;
                /* The MCU now names this person, so the hub attributes the
                 * next cervical fault to them too (NP-SW-FAULTMSG-001 §9.6). */
                np_cvfs_set_user(s_active_user_tag);
            }
        }

        uint8_t  mcu_status = np_safety_spi_get_status();
        uint32_t now_ms     = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
        (void)np_cvns_reenable_on_heartbeat(
            mcu_status,
            (state == NP_SESSION_RUNNING),
            now_ms);
        np_safety_spi_set_cvns_reenable(np_cvns_reenable_bit_active());

        /* NP-SW-FAULTMSG-001 §9.6: publish CVNS_FAULT_STATUS when it changes
         * (re-enable state, the safety MCU's per-user flags, a new fault) and
         * persist a pending change.  Flags come from the most recent reply. */
        {
            uint8_t nv_flags = 0U;
            bool    nv_valid = np_safety_spi_get_cardiac_report(&nv_flags);
            np_cvfs_poll((uint8_t)np_cvns_reenable_get_state(), nv_valid, nv_flags);
        }

        /* OI-ACC-08: persist a pending consumable reset, retry a load that
         * failed, and notify CONSUMABLE_STATUS when the counts changed. */
        np_cons_poll();
        np_pause_limit_poll();
        np_ppx_config_poll();
        np_cardiac_sens_poll();
        np_wenv_poll(now_ms);    /* REQ-FWHUB-100: one count per powered second; hourly and session-end writes */

        /* Transmit the REQUESTED mask (accumulated by the session runner via
         * request_enable/request_disable) — echoing the granted mask back
         * would mean new enable requests never reach the safety MCU.        */
        uint16_t req_mask = np_safety_spi_get_requested_mask();

        /* OI-CHARGE-01 hub half CLOSED 2026-09-15 (OI-CHARGE-05 (c)).  This
         * call used to pass current_ua = NULL, channel_count = 0, which kept
         * the safety MCU's accumulate loop idle — so the 40 µC/cm² charge
         * interlock that NP-DT-001 DI-SAFE-01, NP-FMEA-001 SW01-M03 and
         * NP-FW-BENCH-001 ("never bypassable") all describe as enforced was
         * enforcing nothing.  OI-CHARGE-01 was logged CLOSED with only its
         * safety-MCU half wired.
         *
         * The modality modules publish each commanded current as they apply it
         * (np_safety_spi_set_channel_current, beside the request_enable they
         * already make); this task snapshots the array every beat.  Commanded,
         * not delivered — SHDR, never an ADC measurement.
         *
         * ALWAYS the full NP_SAFETY_MAX_CHANNELS, not a count of the channels
         * currently commanding: the MCU reads current_ua[ch] only for channels
         * in granted_mask, and a shrinking channel_count would silently stop
         * it looking at a channel that is still enabled.                     */
        uint32_t chan_ua[NP_SAFETY_MAX_CHANNELS];
        np_safety_spi_get_channel_currents(chan_ua);

        np_hub_status_t rc = np_safety_spi_heartbeat(state, req_mask, chan_ua,
                                                     (uint8_t)NP_SAFETY_MAX_CHANNELS);

        /* OI-CVNS-HUB-08: publish THIS beat's fresh granted mask + status to the
         * cervical VNS module so its next tick folds them into the library's
         * enable/impedance SPI-response state machine. */
        np_mod_cvns_set_heartbeat_status(np_safety_spi_get_granted_mask(),
                                         np_safety_spi_get_status());

        /* OI-CVNS-HUB-11: publish the MCU's per-electrode impedance report for
         * the CVNS module to cross-validate against its own measurement. */
        {
            float   mcu_imp[NP_SAFETY_IMP_CVNS_ELECTRODES];
            bool    mcu_imp_valid = false;
            (void)np_safety_spi_get_cvns_impedance(mcu_imp, &mcu_imp_valid);
            np_mod_cvns_set_mcu_impedance(mcu_imp, mcu_imp_valid);
        }

        if (rc == NP_HUB_ERR_SAFETY_FAULT) {
            /* Recoverable cardiac cutoff: CARDIAC set with no non-recoverable
             * fault bits (FAULT/WATCHDOG/THERMAL/CHARGE).  The safety MCU has
             * already cut stimulation and latched CARDIAC; the hub HOLDS the
             * session so the operator can run the re-enable flow.  Aborting
             * here would make in-session CVNS re-enable impossible.
             *
             * Use the FRESH status from THIS beat's reply — the `mcu_status`
             * read above (for the state machine) is the previous beat's value
             * and would not yet show CARDIAC on the very first cutoff beat,
             * which would spuriously abort exactly the session we must hold. */
            uint8_t fault_status = np_safety_spi_get_status();
            bool cardiac_recoverable =
                ((fault_status & NP_SAFETY_STATUS_CARDIAC) != 0U) &&
                ((fault_status & NP_CVNS_NONRECOVERABLE_FAULTS) == 0U);

            if (!cardiac_recoverable) {
                np_status_led_fault();   /* REQ-FWHUB-86: shows whatever stealth says */
                xEventGroupSetBits(g_hub_events, NP_EV_SAFETY_FAULT);
            }
        } else if (rc == NP_HUB_ERR_TIMEOUT) {
            /* SPI timeout — safety MCU unresponsive. Safety MCU's own watchdog
             * will cut stimulation; post fault so session runner also stops. */
            xEventGroupSetBits(g_hub_events, NP_EV_SAFETY_FAULT);
        }

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(NP_SAFETY_HEARTBEAT_MS));
    }
}

/*
 * np_hub_cvns_reenable_confirm — public entry point for the app-transport
 * layer (BLE GATT / USB-C CDC) to deliver the explicit operator/user
 * re-enable confirmation (OI-CVNS-HUB-01 gate 2; transport wiring is
 * OI-CVNS-HUB-03).  Race-free by construction: np_cvns_reenable_confirm()
 * only posts a one-shot intent flag; the heartbeat task (sole state mutator)
 * validates and acts on it.  See np_cvns_reenable.h single-writer design.
 */
np_hub_status_t np_hub_cvns_reenable_confirm(void)
{
    return np_cvns_reenable_confirm();
}

/*
 * np_hub_set_active_user — public entry point for the app-transport layer to
 * name the person using the device (per-user cardiac scope, principal
 * 2026-09-22; the app sends an opaque tag per individual profile).  Same
 * single-writer pattern as np_hub_cvns_reenable_confirm: this only posts the
 * tag; the safety heartbeat task sends it to the safety MCU while no session is
 * running, since the MCU accepts a change only between sessions.
 */
np_hub_status_t np_hub_set_active_user(uint32_t user_tag)
{
    if ((user_tag == NP_SAFETY_USER_UNSPECIFIED) || (user_tag == NP_SAFETY_USER_ANY)) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    s_active_user_tag     = user_tag;
    s_active_user_pending = true;
    return NP_HUB_OK;
}

/* ── task_hub_control ─────────────────────────────────────────────────────────── */

static void task_hub_control(void *arg)
{
    (void)arg;

    for (;;) {
        /* Wait for a session-start event (posted by np_runner_load on success). */
        xEventGroupWaitBits(g_hub_events, NP_EV_SESSION_START,
                            pdTRUE,  /* clear on exit */
                            pdTRUE,  /* all bits */
                            portMAX_DELAY);

        /* Clear any stale abort/fault bits from a previous session. */
        xEventGroupClearBits(g_hub_events,
                             NP_EV_SESSION_ABORT | NP_EV_SAFETY_FAULT |
                             NP_EV_THERMAL_FAULT | NP_EV_EEG_PPX |
                             NP_EV_POWER_FAULT | NP_EV_SESSION_PAUSE |
                             NP_EV_SESSION_RESUME | NP_EV_SESSION_PANIC);

        np_status_led_session_started();   /* SESSION, or dark in stealth (REQ-FWHUB-86) */

        np_hub_status_t rc = np_runner_run();

        /* REQ-FWHUB-85: a stop by the person or a pause timeout (NP_HUB_ERR_STOPPED) goes back to idle like a completed
         * session; every other status is a fault and lights red, stealth or not (OI-PRIV-37). */
        np_status_led_session_ended(rc);

        /* Check incoming protocol queue for next session while idle. */
        /* (Falls through to the xEventGroupWaitBits at the top of the loop.) */
    }
}

/* ── task_protocol_rx ─────────────────────────────────────────────────────────── */

/*
 * Separate task for blocking on the transport receive queue.  Calls np_runner_load
 * when a blob arrives.  If np_runner_load succeeds it posts NP_EV_SESSION_START
 * which wakes task_hub_control.
 */
static void task_protocol_rx(void *arg)
{
    (void)arg;

    for (;;) {
        /* REQ-FWHUB-103 (f): sample the rear toggle on the pairing table's own task; a hold that reaches the
         * threshold clears every pairing and nothing else.  Before a blob is handled, and again after every
         * take that times out, so the toggle is sampled at least every NP_PAIRING_RESET_POLL_MS while idle. */
        (void)np_pairing_reset_poll((uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS));

        const uint8_t  *blob     = NULL;
        size_t          blob_len = 0U;
        /* REQ-FWHUB-97 (c): taking the blob consumes the one-time upload challenge, whatever follows, so a refused
         * upload cannot be retried with it.  `taken` is what was outstanding at the take, or nothing. */
        np_upload_challenge_t taken;
        np_transport_src_t    src = NP_TRANSPORT_SRC_NONE;   /* REQ-FWHUB-102 (c): who delivered the blob */
        memset(&taken, 0, sizeof taken);   /* a take with no blob writes nothing, and the wipe below reads it */
        np_hub_status_t rc = np_transport_take(NP_PAIRING_RESET_POLL_MS, &blob, &blob_len, &taken, &src);
        if (rc != NP_HUB_OK) {
            np_upload_challenge_wipe(&taken);
            continue;
        }

        /* SWR-UP-01: hash the bytes exactly as they arrived, BEFORE anything parses or verifies them,
         * then report the hash with the verdict so the app can compare it with what it sent.
         * np_runner_load verifies the signature, the serial and the challenge, and refuses a bad blob; the
         * verdict is its result.  The mailbox stays occupied while the blob is lent, so no byte of it changes
         * under the hash or the verifier (NP-FW-HUB-001 §2.3). */
        np_upload_check_received(blob, blob_len);
        if (np_reset_cmd_is_reset(blob, blob_len)) {
            /* REQ-FWHUB-102 (a), NP-FW-HUB-001 4.7: the factory-reset blob ("NPHR") has a verifier of its own and never
             * reaches the runner.  It publishes its own verdict and, on acceptance, wipes and reboots (R-3 to R-12);
             * if it returns, the lease it holds keeps every session out until the reboot. */
            (void)np_reset_cmd_handle(blob, blob_len, &taken, src);
        } else if (np_profile_cmd_is_profile(blob, blob_len)) {
            /* REQ-FWHUB-139 (a), NP-FW-HUB-001 4.9: the profile-unlock blob ("NPHU") has a verifier of its own and never
             * reaches the runner.  It opens or closes the profile held for this link, and publishes its verdict after. */
            (void)np_profile_cmd_handle(blob, blob_len, &taken, src);
        } else {
            /* Every other magic is the descriptor path's, which refuses all but "NPHP" first (4.7.2 point 1).  That
             * includes the retired new-token blob's "NPHT" (NP-FW-HUB-001 4.8; OI-PRIV-119 Q3 T1). */
            np_upload_check_result(np_runner_load(blob, blob_len, &taken));
        }
        np_upload_challenge_wipe(&taken);

        /* REQ-FWHUB-84 (a): zero the blob and free the mailbox for the next one. */
        np_transport_release();
    }
}

/* ── task_telemetry ───────────────────────────────────────────────────────────── */

static void task_telemetry(void *arg)
{
    (void)arg;
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        /* Flush UHDR on its own interval. */
        np_log_flush();
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(NP_LOG_UHDR_FLUSH_MS));
    }
}

/* ── task_module_detect ───────────────────────────────────────────────────────── */

/*
 * REQ-FWHUB-03: no probe while a session is loaded, running or stopping.  Held
 * by EXCLUSION (OI-FWHUB-17): each probe runs inside np_lease_probe_begin() /
 * np_lease_probe_end(), which is refused while np_runner_load() holds the
 * session lease, and a claim arriving mid-probe waits for that probe to end.
 * Until Rev 12 this was a state check re-read per slot (D-31), which narrowed
 * the window to one probe but could not close it: this task is the lowest
 * priority, so a session could start between the read and the detect().  The
 * lease also covers the gap between a load and np_runner_run(), when the state
 * still reads IDLE.  A module pulled mid-session is its driver's own
 * interlock's business (Hall sensor, impedance, cardiac), not this poll's.
 */
static void task_module_detect(void *arg)
{
    (void)arg;

    for (;;) {
        /* Idle: re-probe the hot-pluggable accessory slots, VISUAL..MAX-1.
         * np_mod_reg_rescan_slot() acts only on a presence or type change, so a
         * module that stays attached costs one detect() per poll and writes no
         * SHDR record; the fixed BES/tACS and tDCS slots in this range are
         * no-ops.  EEG and audio (5, 6) are fixed silicon and not polled.
         *
         * The lease is taken per slot, not per pass, so a load waits for at
         * most one probe, never a whole pass.
         *
         * The return value is informational — NOT_PRESENT and MOD_INIT are the
         * slot's state, not an error of the poll — but it must never again be
         * INVALID_ARG, which is what every call returned before OI-FWHUB-16. */
        /* REQ-FWHUB-64 (OI-FWHUB-27): bring-up bound the SWR-HV-07 default version, because no report can
         * arrive before the scheduler runs.  The first valid report from the safety MCU names the helmet's real
         * version, and the layout follows it here: outside any session, under the lease, so the module map's
         * re-initialisation cannot race a load.  Until this pass runs a session is refused (np_layout_admit()),
         * which fails closed; the window is at most one poll period. */
        if (np_lease_probe_begin()) {
            (void)np_layout_follow_report(np_safety_spi_get_hardware_version(),
                                          np_safety_spi_get_tier_report(NULL, NULL), NULL);
            np_lease_probe_end();
        }

        for (uint8_t slot = NP_HUB_SLOT_VISUAL; slot < NP_HUB_SLOT_MAX; slot++) {
            if (!np_lease_probe_begin()) {
                break;
            }
            np_hub_status_t rc = np_mod_reg_rescan_slot(slot);
            np_lease_probe_end();
            configASSERT(rc != NP_HUB_ERR_INVALID_ARG);
            (void)rc;
        }

        /* OI-FWHUB-10: the idle tile health pass (§6.8) — every occupied
         * lattice socket, one socket per lease hold, never during a session.
         * Pending from boot.  What it writes to SHDR comes from the idle pass
         * alone, never from session data, so it says nothing about which
         * sockets a session lit. */
        while (np_pst_health_pending()) {
            if (!np_lease_probe_begin()) {
                break;
            }
            bool done = np_pst_health_step();
            np_lease_probe_end();
            if (done) {
                break;
            }
        }

        vTaskDelay(pdMS_TO_TICKS(NP_DETECT_ACCESSORY_POLL_MS));
    }
}

/* ── Cervical VNS PPG-ISR seam (OI-CVNS-HUB-07) ───────────────────────────────── */

/*
 * np_hub_ppg_isr_sample — hub entry point for the platform PPG ADC ISR.
 *
 * The cervical VNS cardiac interlock needs the raw auricular PPG sample stream at
 * NP_CVNS_PPG_SAMPLE_RATE_HZ (200 Hz) to run its Pan-Tompkins R-peak detector and
 * arm the <100 ms cardiac cutoff.  The platform PPG ISR calls this on every
 * sample; it forwards to the CVNS module, stamping with np_mod_cvns_hal_now_ms()
 * so the sample timestamp shares the exact free-running ms clock the session
 * runner passes to np_mod_cvns_tick() (the interlock's R-R timing assumes one
 * clock domain across both feeds).
 *
 * ISR-context safe: np_mod_cvns_push_ppg() self-guards (no-op unless a CVNS
 * session is active) and only appends to the interlock's R-R pipeline — no
 * blocking, no allocation.  When no CVNS session is present it is a cheap early
 * return, so the platform may route every PPG sample here unconditionally.
 *
 * (HRV biofeedback consumes the same PPG stream via its own HAL path; a unified
 * hub PPG fan-out is a future consolidation, not required by OI-CVNS-HUB-07.)
 */
void np_hub_ppg_isr_sample(uint32_t sample)
{
    np_mod_cvns_push_ppg(sample, np_mod_cvns_hal_now_ms());
}

/* ── Entry point ──────────────────────────────────────────────────────────────── */

void np_hub_control_app_main(void)
{
    /* Initialize subsystems in dependency order.
     *
     * THE LOGGER COMES UP BEFORE THE REGISTRY SCAN, AND THAT ORDER IS LOAD-BEARING
     * (OI-FWHUB-07, NP-FW-HUB-001 Rev 1 §2.1).  Modules initialised by
     * np_mod_reg_scan() write SHDR records: the intranasal and cervical VNS
     * drivers log their authentication result from init().  (Until 2026-09-25 the
     * scan also wrote one zone-auth record per retired zone slot through a
     * callback, which OI-FWHUB-05 removed.)  Until 2026-09-14
     * the scan ran BEFORE np_log_init(), and those records were lost twice over:
     * np_log_shdr_zone_auth() stamped them with s_device_session_count, which was
     * still 0 because the count is read below, and then np_log_init() set
     * s_shdr_pos = 0U and discarded the buffer they had been written into.  Boot-time
     * module authentication therefore never reached SHDR at all.
     *
     * Three constraints pin the order and none may be relaxed:
     *   - np_factory_reset_boot_check() before anything opens UHDR or SHDR or
     *     reads Config (OI-NVRAM-17, below).
     *   - np_safety_spi_init() FIRST, before any probe: it drives GAIN_SEL[0..4] LOW
     *     (OI-PBM-HW-01).  Those lines float at reset, and a zone probe with GAIN_SEL
     *     undriven reads an indeterminate transimpedance gain -- the detect result
     *     becomes a function of board leakage rather than of what is plugged in.
     *   - np_log_init() BEFORE np_mod_reg_scan(), so the records written during
     *     the scan carry the true session count and survive into the SHDR buffer.
     *
     * scripts/check-hub-bringup-order.ts gates all three against this function.
     */
    np_safety_spi_init();

    /* REQ-FWHUB-64 (OI-FWHUB-27): bind the socket layout of this helmet's hardware version, so the hub works to
     * the sockets the helmet has and no others.  After np_safety_spi_init() (it owns the version) and before
     * anything polls a socket.  The version is the SWR-HV-07 DEFAULT here, because no report can have arrived
     * before the scheduler runs; np_layout_admit() refuses a session whose helmet reports another version.
     * A version with no layout binds nothing and refuses every session. */
    (void)np_layout_bind(np_safety_spi_get_hardware_version());

    /* REQ-FWHUB-64 (OI-FWHUB-27): give the PBM library its three questions about the hub: which socket addresses
     * this helmet has (the validator that makes np_pbm_session_desc_expand() refuse an address that is not a
     * socket, before counting it), which module sits in a socket, and what that module's calibration is.  The
     * header's rule is AFTER the module map is bound (np_layout_bind above) and BEFORE any session starts.  It
     * reads the module map each time it is asked, so a rebind to the reported version (np_layout_follow_report)
     * needs no second install, and an unbound map makes it refuse every address.  With no inventory and no
     * calibration record yet, the UID and calibration answers are "none" and the library keeps its firmware
     * defaults, as it did before: the one change today is the address check. */
    np_hub_pbm_cal_bridge_install();

    np_cvns_reenable_init();   /* OI-CVNS-HUB-01: re-enable manager starts IDLE */
    np_transport_init();       /* OI-HUB-MAIN-01: protocol mailbox + wait primitive */
    np_upload_challenge_init();/* REQ-FWHUB-97: no upload challenge outstanding at boot; before the GATT service */

    /* OI-NVRAM-17 (NP-FW-NVRAM-001 §3.4.1, D-27): finish a factory reset that
     * a power loss interrupted, BEFORE anything touches UHDR, SHDR or Config.
     * The warm-reset flag does not survive a power loss (no VBAT rail), so the check
     * also reads the durable marker in Config.  It may erase all three data
     * partitions and write fresh Config defaults, which is why it also precedes
     * np_session_count_load() and np_cons_init(): both would otherwise read the
     * previous owner's Config.
     *
     * RESUME_FAILED or UNKNOWN means the reset may be half done, or that Config
     * cannot say.  Neither UHDR nor SHDR is then opened for this boot:
     * np_log_backend_refuse() opens nothing and makes session_begin refuse, and
     * the UHDR-backed cervical fault summary is neither loaded nor saved (it
     * starts empty and stays in RAM), and np_runner_load() admits no session
     * (OI-NVRAM-19, option b).  The next boot retries.  Until a block
     * device is bound (#340) np_cfg_store_mount() cannot succeed, so every boot
     * takes the UNKNOWN branch — fail closed, never "no reset was running". */
    const bool data_permitted =
        np_factory_reset_boot_permits_data(np_factory_reset_boot_check());

    /* OI-LOG-01..04: open the UHDR/SHDR log files on the mounted partitions
     * before the session logger writes any record.  The first such records are
     * the accessory auth results written during np_mod_reg_scan() below -- which
     * is why this pair precedes the scan rather than following it. */
    if (data_permitted) {
        (void)np_log_backend_init();
    } else {
        np_log_backend_refuse();
    }

    /* OI-LFS-12: the device session count lives in the Config partition
     * (EMMC-SHDR-09), persisted by np_session_count through np_cfg_store.  An
     * absent or unreadable record seeds 0, and np_log_init() then starts from
     * the larger of it and the copy the logger keeps beside the SHDR log, so a
     * lost record or a commit that failed before a restart brings no count
     * back (REQ-FWHUB-123).  No file name steps the count on any more: it no
     * longer names the UHDR file (REQ-FWHUB-121).  After np_log_backend_init()
     * or _refuse() above, which the copy's read needs. */
    uint32_t session_count = 0U;
    (void)np_session_count_load(&session_count);
    np_log_init(session_count);
    np_log_set_count_commit(np_session_count_commit);
    np_log_set_isr_check(log_in_isr);   /* OI-FWHUB-14 */
    /* REQ-FWHUB-151: the faults the helmet already knows of, before the first fault below can be noted.  An unreadable
     * table leaves them unknown, and nothing is written over it. */
    (void)np_fault_state_boot();

    /* REQ-SW02-24 (g) (docs/human-input/oi-priv-32-normal-boot-floor.md, Q2.2
     * (b)): what the bootloader handed over about this image and the rollback
     * floor.  After np_log_init(), so the fault record a boot below the floor
     * writes carries the session count and is not in a buffer np_log_init()
     * zeroes; before any task can load a protocol (np_image_floor.h). */
    np_image_floor_set(np_image_floor_read_handoff(), np_image_trial_failed_read_handoff());

    /* NP-SW-FAULTMSG-001 §9.6: reload the cervical offline-fault summary and
     * the last-named user from the UHDR partition, which the backend has just
     * opened.  Before the heartbeat task starts polling it.  When the boot
     * check refused UHDR (OI-NVRAM-17) the summary starts empty and lives in
     * RAM only: nothing is loaded from UHDR and no poll saves to it. */
    if (data_permitted) {
        np_cvfs_init();
    } else {
        np_cvfs_init_unpersisted();
    }

    /* OI-ACC-08 (#381): load the consumable session counts from Config before
     * the GATT service can be read and before any session can end. */
    np_cons_init();
    /* REQ-FWHUB-93: the per-module running totals, before any session can end.
     * An unreadable record leaves them unloaded; the first session end tries again. */
    np_mu_init();
    (void)np_mu_load();
    /* REQ-FWHUB-142: each accessory slot's latest authentication verdict, before any driver's detect() can note one.
     * An unreadable record leaves the verdicts unknown, and the fleet record then carries none. */
    (void)np_port_auth_boot();
    /* REQ-FWHUB-153: before any task exists, because the eMMC driver takes no lock.  Unknown until the board declares
     * the eMMC's wiring (OI-FWHUB-62). */
    (void)np_storage_health_boot();
    /* REQ-FWHUB-150: the fleet's predicted faults, from their file on the SHDR partition, before the GATT service can
     * serve them.  A boot that may not mount SHDR reads nothing, and so has no module to resolve.  The module book is
     * read first, for the resolver; an unreadable one resolves by the fitted modules' own references alone. */
    (void)np_pred_boot(data_permitted);
    if (data_permitted) {
        (void)np_modref_book_boot();
        np_pred_resolve_install();
    }
    /* REQ-FWHUB-100: the working-environment record.  No sensor is fitted (OI-NVRAM-24 (a)), so none is bound, and the
     * release gate is shut (OI-NVRAM-24 (f)): the seconds are counted in RAM and nothing reaches Config. */
    np_wenv_init(&NP_WENV_SENSOR_NONE);
    np_pause_limit_init();
    np_ppx_config_init();      /* REQ-FWHUB-71: after the Config store is bound, before the GATT service can be read */
    np_cardiac_sens_init();    /* REQ-FWHUB-74: likewise; it is sent to the safety MCU with the heart-rate report */
    /* REQ-FWHUB-94: the secure channel's pairing table, after the Config store is bound.  Nothing adds an entry yet (no
     * pairing is built, NP-FW-HUB-001 §2.6), so it loads empty; an unreadable record leaves it untrusted. */
    np_pairing_init();
    (void)np_pairing_load();
    /* REQ-FWHUB-103: the physical pairing reset.  The rear toggle's pin is not named (its electrical function is not
     * established, NP-FW-HUB-001 §2.6), so the hub binds a toggle that never has a reading and nothing triggers it. */
    np_pairing_reset_init(&NP_REAR_TOGGLE_NONE);

    /* REQ-FWHUB-145, REQ-FWHUB-146: the transfer secret, and the hand-over a power cut may have left owed.  After
     * np_log_init() (a new warranty token records the session count) and before the GATT service can serve the token it
     * replaces.  Not on a boot the reset check refused: the reset it could not finish wipes the same Config records.
     * Unknown, and nothing is done, until the eMMC is connected (OI-FWHUB-62) or while its key cannot be made. */
    if (data_permitted) {
        (void)np_xfer_boot();
        (void)np_xfer_settle();
    }

    /* REQ-FWHUB-110 (g): the token's lock goes in before the GATT service can serve a read of it. */
    s_wtoken_mutex = xSemaphoreCreateMutex();
    configASSERT(s_wtoken_mutex != NULL);
    np_warranty_token_set_lock(wtoken_lock, wtoken_unlock);

    /* OI-WA-03 (#381): publish the GATT service.  After np_cvfs_init(), so the
     * first CVNS_FAULT_STATUS read serves the persisted summary rather than an
     * empty one; before the scheduler, so no central is served by a half-built
     * hub.  A failed registration leaves the hub without BLE — Autonomous and USB-C
     * need none of it — so it is not fatal. */
    (void)np_gatt_init();

    np_mod_reg_init();
    np_mod_reg_scan();

    /* OI-FWHUB-19: the logger lock goes in after the scan and before the first
     * task is created.  Everything above runs in one context, and a recursive
     * mutex taken before the scheduler has a current task would compare its
     * NULL holder with a NULL current task and count a recursion it never took. */
    s_log_mutex = xSemaphoreCreateRecursiveMutex();
    configASSERT(s_log_mutex != NULL);
    np_log_set_fault_crit(log_crit_enter, log_crit_exit);
    np_log_set_lock(log_lock, log_unlock);

    g_hub_events = xEventGroupCreate();
    configASSERT(g_hub_events != NULL);

    np_runner_init(g_hub_events);
    np_upload_check_init();
    np_session_stop_init(np_runner_get_state, np_runner_abort);   /* SWR-SS-06 */
    np_session_pause_init(np_runner_pause, np_runner_resume);   /* SWR-SS-05 */
    np_session_panic_init(np_runner_panic);                     /* SWR-SS-09 */
    np_ppx_set_halt_fn(np_mod_visual_ppx_notify);               /* REQ-FWHUB-67: the detector's halt; it is not armed (evidence NONE) */
    np_progress_set_source(np_runner_progress);                    /* SWR-SS-07 */
    np_hold_set_source(np_runner_hold_cause);                      /* SWR-SS-09: why a session is held */

    np_status_led_bind(np_hal_status_led_set);   /* OI-HUB-MAIN-02: the LED HAL */
    np_status_led_init();                        /* IDLE, stealth off: stealth is RAM only (REQ-FWHUB-86 (f)) */

    /* Create FreeRTOS tasks. */
    BaseType_t ok;

    ok = xTaskCreate(task_safety_heartbeat, "SafetyBeat",
                     NP_HUB_TASK_STACK_HEARTBEAT, NULL,
                     NP_HUB_TASK_PRIO_HEARTBEAT, NULL);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(task_hub_control, "HubCtrl",
                     NP_HUB_TASK_STACK_CONTROL, NULL,
                     NP_HUB_TASK_PRIO_CONTROL, NULL);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(task_protocol_rx, "ProtoRx",
                     NP_HUB_TASK_STACK_CONTROL, NULL,
                     NP_HUB_TASK_PRIO_CONTROL - 1U, NULL);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(task_telemetry, "Telemetry",
                     NP_HUB_TASK_STACK_TELEMETRY, NULL,
                     NP_HUB_TASK_PRIO_TELEMETRY, NULL);
    configASSERT(ok == pdPASS);

    ok = xTaskCreate(task_module_detect, "ModDetect",
                     NP_HUB_TASK_STACK_DETECT, NULL,
                     NP_HUB_TASK_PRIO_DETECT, NULL);
    configASSERT(ok == pdPASS);

    vTaskStartScheduler();

    /* Should never reach here — vTaskStartScheduler() does not return. */
    for (;;) { }
}
