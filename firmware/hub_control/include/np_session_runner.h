/*
 * NeurOne Hub Control Program — Session Runner
 * Document: NP-FW-HUB-001 Rev 1 §5
 *
 * Executes a parsed np_session_desc_t in real time.  Dispatches commands to
 * registered module control functions at their session-relative start times,
 * issues implicit stop calls at (start_ms + duration_ms), and coordinates
 * graceful shutdown on completion or abort.
 */

#ifndef NP_SESSION_RUNNER_H
#define NP_SESSION_RUNNER_H

#include "np_hub_types.h"
#include "np_session_pause.h"
#include "np_session_progress.h"
#include "np_session_hold.h"
#include "np_upload_challenge.h"
#include "FreeRTOS.h"
#include "event_groups.h"

/* ── Event bits (posted to hub_events EventGroup) ────────────────────────────── */

#define NP_EV_SESSION_START     (1U << 0)  /* protocol loaded and verified */
#define NP_EV_SESSION_ABORT     (1U << 1)  /* user abort or safety fault */
#define NP_EV_SAFETY_FAULT      (1U << 2)  /* safety MCU reported fault */
/* Producers (OI-FWHUB-29): NP_EV_SAFETY_FAULT is posted by the heartbeat task.  The next three have none yet: the Oz detector is
 * not built, over-temperature is handled by the safety MCU and the PBM socket latch, and no PD contract is readable.  The runner
 * still acts on all of them (np_runner_run_tests), so a producer is a one-line addition. */
#define NP_EV_THERMAL_FAULT     (1U << 3)  /* any module over-temperature */
#define NP_EV_EEG_PPX           (1U << 4)  /* photoparoxysmal detection */
#define NP_EV_POWER_FAULT       (1U << 5)  /* USB-C PD negotiation failure */
#define NP_EV_SESSION_PAUSE     (1U << 6)  /* pause the running session (SWR-SS-05) */
#define NP_EV_SESSION_RESUME    (1U << 7)  /* resume the paused session (SWR-SS-05) */
#define NP_EV_SESSION_PANIC     (1U << 8)  /* panic: cut everything at once and hold the session paused (SWR-SS-09) */

/* ── Runner context (static allocation, single global instance) ──────────────── */

typedef struct {
    np_session_desc_t  desc;               /* parsed session (.bss — §4.13) */
    np_session_state_t state;
    np_session_clock_t clock;              /* session time, in ms; stands still while paused */
    np_slot_track_t    slots;              /* which command is driving each slot (pause/resume) */
    uint32_t           elapsed_ms;         /* running session time */
    np_abort_reason_t  abort_reason;
    volatile np_abort_reason_t abort_request;  /* the reason np_runner_abort() was given; NONE if it was not called */

    /* Per-slot stop tracking: stop_at_ms[slot] = when to call control(NULL,0). */
    uint32_t  stop_at_ms[NP_HUB_SLOT_MAX];

    /* Next command to dispatch (index into desc.cmds[]). */
    uint8_t   next_cmd_idx;

    /* Session UHDR/SHDR records built during run, flushed at session end. */
    np_session_uhdr_record_t uhdr;
    np_session_shdr_record_t shdr;
} np_runner_ctx_t;

/* ── API ─────────────────────────────────────────────────────────────────────── */

/*
 * np_runner_init — initialize context; call once at hub startup.
 * hub_events must be created before this call.
 */
void np_runner_init(EventGroupHandle_t hub_events);

/*
 * np_runner_load — verify protocol and install it into the runner context.
 * Posts NP_EV_SESSION_START on success.
 * Returns NP_HUB_ERR_SESSION_ACTIVE if a session is already loaded, running or
 * stopping.  Claims the session lease (np_session_lease.h, OI-FWHUB-17), which
 * np_runner_run() releases when the session ends and any failure here releases
 * at once; module detection does not probe while it is held.
 *
 * `challenge` is the one-time upload challenge the control task consumed when
 * it took this blob from the transport mailbox (np_hal_proto_queue_receive,
 * REQ-FWHUB-94); np_protocol_verify_and_parse() refuses the blob with
 * NP_HUB_ERR_CHALLENGE unless the header carries it.  NULL, or held == false,
 * refuses every blob.  This is the UPLOAD path: a repeat run of the stored
 * protocol (not built) must not come through here (OI-PRIV-31 brief §1a).
 */
np_hub_status_t np_runner_load(const uint8_t *proto_buf, size_t proto_len,
                               const np_upload_challenge_t *challenge);

/*
 * np_runner_run — blocking session execution loop.
 * Called from task_hub_control after NP_EV_SESSION_START is received.
 * Returns when the session is complete, aborted, or faulted.
 * Handles all command dispatch, stop events, and telemetry triggers.
 */
np_hub_status_t np_runner_run(void);

/*
 * np_runner_end_status — the status np_runner_run() returns for a session that ended with this reason (REQ-FWHUB-85):
 * NP_HUB_OK for NONE, NP_HUB_ERR_STOPPED for a stop by the person (USER) or a pause timeout (PAUSE_TIMEOUT), and
 * NP_HUB_ERR_SAFETY_FAULT for every other reason.  The session STATE is unchanged by this: it is FAULT for any reason
 * but NONE (OI-PRIV-37 records that as not yet decided).
 */
np_hub_status_t np_runner_end_status(np_abort_reason_t reason);

/*
 * np_runner_abort — signal a session abort from any task context.
 * reason is recorded in the SHDR summary.
 * Posts NP_EV_SESSION_ABORT to unblock np_runner_run().
 */
void np_runner_abort(np_abort_reason_t reason);

/*
 * np_runner_note_early_stop — a channel stopped before its scheduled end while the
 * session goes on.  Any task.  The runner keeps no cause: the call only sets the
 * SHDR session-end record's stopped_early flag (REQ-FWHUB-89 (c)).
 */
void np_runner_note_early_stop(void);

/*
 * np_runner_get_state — thread-safe state read (reads with a critical section).
 */
np_session_state_t np_runner_get_state(void);

/*
 * np_runner_pause / np_runner_resume — ask the run loop to pause the RUNNING session, or resume the PAUSED one
 * (SWR-SS-05).  Safe from any task.  The request is acted on by the run loop at its next wake, the same bound as
 * np_runner_abort, so a pause stops stimulation as fast as an abort does.  NP_HUB_ERR_NO_SESSION when the session is
 * not in the state the request needs; nothing is changed then.
 *
 * Paused time does not count (principal ruling 2026-10-13): the session clock stands still, so every command keeps its
 * absolute start and stop and the dose delivered is the dose authored.  A pause withdraws every enable request and stops
 * every driven module; a resume re-dispatches exactly what was running, through the ordinary dispatch path and so through
 * every check a fresh command meets, the safety MCU's included.  Nothing is restored past an interlock.
 *
 * A session the photoparoxysmal detector holds (NP_HOLD_DETECTOR_DISCHARGE or _BLIND) is not resumed: np_runner_resume
 * returns NP_HUB_ERR_PPX_HALT and the only second step is a stop (REQ-FWHUB-67, REQ-FWHUB-69; the principal, 2026-11-23).
 */
np_hub_status_t np_runner_pause(void);
np_hub_status_t np_runner_resume(void);

/*
 * np_runner_panic — SWR-SS-09 (REQ-FWHUB-72).  The panic control: independent of every modality, never refused for a
 * ramp, and never softer than a stop.  At the loop's next wake it withdraws every enable request, cuts every driven
 * module and every lit socket AT ONCE (tDCS included: no ramp-down, the enable is withdrawn as a stop does), stops the
 * session clock and holds the session PAUSED.  It is accepted while the protocol is ramping up (a start or a resume
 * gate is open), which np_runner_pause refuses: the gate is closed and whatever it had not yet started is held for a
 * resume.  From PAUSED it is accepted too and cuts any tDCS ramp-down an ordinary pause left running.  The second step
 * is the app's: np_runner_abort (Stop) or np_runner_resume (Resume), and a resume is a full start-up (every ramp from
 * zero, the cervical VNS checks again, every safety MCU grant as for a fresh command).  NP_HUB_ERR_NO_SESSION when no
 * session is running or paused.
 */
np_hub_status_t np_runner_panic(void);

/*
 * np_runner_halt — the detector's halt (REQ-FWHUB-67, REQ-FWHUB-69): the panic, with the cause the helmet gives for it
 * (NP_HOLD_DETECTOR_DISCHARGE or NP_HOLD_DETECTOR_BLIND), so the app can put the Stop / Resume question to the person without
 * their having pressed anything. A detector cause outranks a person's, and never lowers a detector cause already held.
 * np_runner_panic() is np_runner_halt(NP_HOLD_USER_PANIC).
 */
np_hub_status_t np_runner_halt(np_hold_cause_t cause);

/* Why the session is held now (NP_HOLD_NONE when it is not): the source of SESSION_HOLD. */
np_hold_cause_t np_runner_hold_cause(void);

/*
 * np_runner_progress — the SESSION_PROGRESS frame for the session as it is now (SWR-SS-07).
 * Register it with np_progress_set_source() at bring-up.
 */
void np_runner_progress(uint8_t out[NP_PROGRESS_LEN]);

/*
 * np_runner_elapsed_ms — ms since session start; 0 if not running.
 */
uint32_t np_runner_elapsed_ms(void);

#ifdef NPTEST_HOST
/* Host-test inspection (REQ-FWHUB-84 (b)): the runner's context as it stands. */
const np_runner_ctx_t *np_runner_test_ctx(void);
#endif

#endif /* NP_SESSION_RUNNER_H */
