/*
 * NeurOne Hub Control Program — the working-environment record (REQ-FWHUB-100)
 * Document: NP-FW-NVRAM-001 §8.5.1 (OI-NVRAM-24; the principal, 2026-11-26 and
 *           2026-11-29); NP-FW-HUB-001 REQ-FWHUB-100
 * SW item:  SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B
 *
 * Time the helmet spends in each 5 °F band of working temperature, as running
 * totals of powered seconds, one record per helmet.  The principal ruled that
 * the working environment is wear (2026-11-26) and that the source is a
 * dedicated ambient sensor at the hub inlet on the main processor, with an
 * ambient NTC as the fallback (2026-11-29).  No part is selected (OI-NVRAM-24
 * (a)), so this module reads the sensor through np_wenv_sensor_t and has no
 * driver: the board binds one when the part exists.  NP_WENV_SENSOR_NONE, a
 * sensor that never has a reading, is what the hub binds until then.
 *
 * ── The bands (NP-FW-NVRAM-001 §8.5.1, derived; the principal accepted them) ─
 *   index 0          below −5 °F                     (saturating end band)
 *   index k + 1      [5k − 5, 5k) °F, k = 0 … 28      (29 bands, −5 to 140 °F)
 *   index 30         140 °F (+60 °C) or above        (saturating end band)
 *   index 31         a second with no valid reading  (not a band)
 * The range is NP-ENV-001 §2.1's survival envelope on a whole-5 °F grid, so the
 * hot survival limit (140 °F) and the ambient block (95 °F) are edges.  The
 * 5 °F width is the principal's choice (UC-215).  A reading is tenths of a
 * degree Celsius; whole degrees would put an edge up to 1.8 °F off.
 *
 * ── Time (NP-FW-NVRAM-001 §8.5.1) ───────────────────────────────────────────
 * Every second the hub is powered counts once, in a session or not (the
 * principal, 2026-11-29; UC-218): into the band of that second's reading, or
 * into index 31.  np_wenv_poll() is called from the heartbeat; seconds a late
 * call skipped are counted into the band of the reading it takes, so the error
 * is bounded by the gap.  The totals are written every hour of powered time
 * (UC-219) and at the first poll after a session end (np_wenv_request_commit).
 *
 * ── Who may hold the counts (OI-NVRAM-24 (f); NP-FW-NVRAM-001 §3.2, D-3) ────
 * Until the worn and not-worn demonstration at the sensor's placement passes
 * (OI-NVRAM-24 (c), the Privacy Lead's), a reading is UHDR (CLAUDE.md §5.1
 * rule 1).  Config is encrypted under a key NeurOne can re-derive, so nothing
 * of UHDR class may be written to it (D-3).  Where counts made before the
 * demonstration are kept is open (OI-NVRAM-24 (f),
 * docs/human-input/oi-nvram-24-pre-demonstration-counts.md).  Until it is
 * decided, this module FAILS CLOSED: NP_WENV_DEMONSTRATION_PASSED is 0, so
 * the counts are kept in RAM only and are lost at power-off; nothing is read
 * from or written to Config, and np_wenv_snapshot() reports nothing.  Setting
 * it to 1 is a release decision that needs the demonstration on file and the
 * (f) decision recorded; it is not a build option.
 *
 * ── The record (NP-FW-NVRAM-001 §8.5.1, §7.2) ───────────────────────────────
 * NP_CFG_FILE_WORK_ENV, REPLICATED, one fixed length for ever, little-endian:
 *   0  version (1)      1  band count (1, 31)
 *   2  lowest edge °F (int8, −5)   3  band width °F (1, 5)
 *   4 + 4·i  band i's seconds (uint32), i = 0 … 30
 *   128      seconds with no valid reading (uint32)
 * Every counter is stored whole and added with saturation (OI-UINT16-01).  The
 * reader takes any version from 1 whose band layout is this firmware's, and the
 * writer keeps the version it read.  A record of another band layout (a later
 * coarsening, UC-215) cannot be added to without a converter, so this firmware
 * refuses it whole and never writes over it.  An absent record starts at zero;
 * one that exists but cannot be read is never overwritten, and the seconds
 * counted meanwhile are held in RAM and added when it can be read.
 *
 * Running totals only: no per-session row, no ordinal, no clock (D-18).  It
 * names no session and depends on no session state, so no total says whether
 * the helmet was worn (CLAUDE.md §5.1 rule 2).
 *
 * ── Concurrency ─────────────────────────────────────────────────────────────
 * np_wenv_poll() is the only function that changes the counts or touches the
 * store, and it runs on one task (the heartbeat).  np_wenv_request_commit() only
 * sets a flag the next poll takes.  np_wenv_init() runs at boot, before the
 * tasks start.
 *
 * Pure C, host-testable (np_work_env_tests).
 */

#ifndef NP_WORK_ENV_H
#define NP_WORK_ENV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "np_hub_types.h"

/* OI-NVRAM-24 (c) and (f).  0 until the worn and not-worn demonstration is on
 * file and where pre-demonstration counts are kept is decided.  While 0 the
 * counts never reach Config and are never reported (see above). */
#define NP_WENV_DEMONSTRATION_PASSED 0

#define NP_WENV_BANDS            31U   /* 29 in range + 2 saturating end bands */
#define NP_WENV_NO_READING       31U   /* the index of the no-reading count    */
#define NP_WENV_COUNTERS         32U   /* bands + the no-reading count         */
#define NP_WENV_LOW_EDGE_F       (-5)  /* the lowest edge, °F                  */
#define NP_WENV_WIDTH_F          5U    /* the band width, °F (UC-215)          */
#define NP_WENV_RECORD_VERSION   1U
#define NP_WENV_HDR_BYTES        4U
#define NP_WENV_RECORD_BYTES     (NP_WENV_HDR_BYTES + 4U * NP_WENV_COUNTERS)   /* 132 */
#define NP_WENV_COMMIT_EVERY_S   3600U /* hourly, in powered seconds (UC-219)  */

/* The sensor.  read_dc returns NP_HUB_OK and the temperature in tenths of a
 * degree Celsius, or any other status when there is no valid reading (absent,
 * a bus error, a failed check).  It is called once per poll that counts a
 * second, on the heartbeat task, and must not block. */
typedef np_hub_status_t np_wenv_read_fn(void *ctx, int16_t *out_dc);
typedef struct {
    np_wenv_read_fn *read_dc;
    void            *ctx;
} np_wenv_sensor_t;

/* A sensor that never has a reading: what the hub binds until the part is
 * fitted (OI-NVRAM-24 (a)). */
extern const np_wenv_sensor_t NP_WENV_SENSOR_NONE;

/* The band index (0 … 30) of a reading in tenths of a degree Celsius, by
 * NP-FW-NVRAM-001 §8.5.1: k = floor((18·t + 3700) / 500); 0 when k < 0, k + 1
 * when 0 ≤ k ≤ 28, 30 when k ≥ 29.  Pure. */
uint8_t np_wenv_band_index(int16_t t_dc);

/* Boot: forget every count and bind `sensor` (NULL binds NP_WENV_SENSOR_NONE).
 * Reads nothing from the store; the first commit loads the record. */
void np_wenv_init(const np_wenv_sensor_t *sensor);

/* Heartbeat: count each whole second since the last call, and commit when an
 * hour of powered seconds has passed or a commit was requested.  The first call
 * after init only starts the clock. */
void np_wenv_poll(uint32_t now_ms);

/* Session end: ask the next poll to commit.  Writes nothing itself and reads
 * nothing back, so it can be called from the runner. */
void np_wenv_request_commit(void);

typedef enum {
    NP_WENV_COMMITTED = 0,      /* the totals were written                       */
    NP_WENV_HELD_UNRELEASED,    /* the demonstration has not passed: nothing read
                                   or written, the counts stay in RAM            */
    NP_WENV_HELD_UNREADABLE,    /* the record exists but cannot be read, or has
                                   another band layout: not overwritten          */
    NP_WENV_WRITE_FAILED,       /* the write failed: the counts are kept for the
                                   next commit                                   */
} np_wenv_commit_t;

/* Load the record if it is not loaded yet, add the seconds counted since the
 * last commit, and write it.  Called by np_wenv_poll(); public for tests. */
np_wenv_commit_t np_wenv_commit(void);

/* The totals as the next commit would write them (stored + counted since).
 * false, and *out zeroed, while the demonstration has not passed or while no
 * commit has loaded the stored record: an unknown total is never reported as
 * zero.  Reads nothing from the store.  No transport calls it yet: the
 * download and the fleet columns are not built (NP-FW-NVRAM-001 §8.5.1). */
bool np_wenv_snapshot(uint32_t out[NP_WENV_COUNTERS]);

/* The record codec, pure.  encode writes NP_WENV_RECORD_BYTES with `version`
 * (0 is written as 1).  decode refuses version 0 and any band layout but this
 * firmware's, and gives the version it read. */
void np_wenv_encode(const uint32_t counts[NP_WENV_COUNTERS], uint8_t version,
                    uint8_t out[NP_WENV_RECORD_BYTES]);
bool np_wenv_decode(const uint8_t in[NP_WENV_RECORD_BYTES],
                    uint32_t counts[NP_WENV_COUNTERS], uint8_t *version);

#ifdef NPTEST_HOST
/* Host tests only, never in a target image: open or shut the release gate
 * until the next np_wenv_init() (which restores the gate as built), and read
 * the seconds counted since the last commit whatever the gate says. */
void np_wenv_test_set_released(bool released);
void np_wenv_test_pending(uint32_t out[NP_WENV_COUNTERS]);
#endif

#endif /* NP_WORK_ENV_H */
