/*
 * NeurOne 1064nm Smart Zone Module — Session Descriptor v5 Host Tests
 * Document: NP-SES-1064-001 §1 (v5)
 *
 * Exercises the socket-indexed session descriptor: wire byte-length/signed-
 * length computation, serialize/parse round trips, group expansion into a
 * flat active-socket list (including the dedup and capacity-overflow fail-
 * closed rules), and end-to-end session_start()/T2 start_combined() against
 * descriptors that address sockets the old v4 8-bit mask + zone[5] array
 * could never name (e.g. socket 77 on an 80-socket lattice).
 *
 * No FreeRTOS, no hardware — HAL calls are the deterministic stubs in
 * src/np_pbm_hal.c. Build with -DNP_BUILD_TESTS=ON
 * (see firmware/pbm/CMakeLists.txt).
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "np_pbm_session.h"
#include "np_pbm_t2_combined.h"
#include "np_pbm_fai.h"
#include "np_pbm_dose.h"
#include "np_pbm_hal.h"
#include "np_pbm_drive.h"

static int g_failures = 0;

static void check(int cond, const char *name)
{
    if (cond) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        g_failures++;
    }
}

/* ── Mask helpers (mirror the LSB-first, 0-based convention under test) ─────── */

static void mask_set(uint8_t mask[NP_PBM_SOCKET_MASK_BYTES], uint8_t socket_id)
{
    mask[socket_id / 8U] |= (uint8_t)(1U << (socket_id % 8U));
}

static np_pbm_preset_t make_preset(uint8_t cur_a, uint32_t freq_mhz, uint8_t duty)
{
    np_pbm_preset_t p;
    memset(&p, 0, sizeof(p));
    p.cur_a = cur_a;
    p.cur_b = cur_a;
    p.cur_c = cur_a;
    p.freq_mhz = freq_mhz;
    p.duty = duty;
    p.channel_mask = NP_PBM_CH_ALL_EN;
    return p;
}

/* ── Struct size sanity (byte layout stability) ──────────────────────────────── */

/* @verifies REQ-SW02-09 */
static void test_struct_sizes(void)
{
    check(sizeof(np_pbm_session_desc_hdr_t) == 8U, "hdr is 8 bytes");
    check(sizeof(np_pbm_preset_t) == 9U, "preset is 9 bytes (a 32-bit millihertz frequency)");
    check(sizeof(np_pbm_preset_group_t) == NP_PBM_SOCKET_MASK_BYTES + 9U,
          "preset group is mask + preset bytes");
}

/* ── Wire length computation ──────────────────────────────────────────────────── */

/* @verifies REQ-SW02-09 */
static void test_wire_len(void)
{
    size_t hdr = sizeof(np_pbm_session_desc_hdr_t);
    size_t grp = sizeof(np_pbm_preset_group_t);

    check(np_pbm_session_desc_wire_len(0U) == hdr + 64U,
          "wire_len(0 groups) == header + signature only");
    check(np_pbm_session_desc_wire_len(1U) == hdr + grp + 64U,
          "wire_len(1 group) == header + 1 group + signature");
    check(np_pbm_session_desc_wire_len(NP_PBM_SESSION_MAX_PRESET_GROUPS) ==
              hdr + (size_t)NP_PBM_SESSION_MAX_PRESET_GROUPS * grp + 64U,
          "wire_len(max groups) == header + max groups + signature");
    check(np_pbm_session_desc_wire_len(NP_PBM_SESSION_MAX_PRESET_GROUPS + 1U) == 0U,
          "wire_len rejects group_count beyond capacity");

    /* signed_len never depends on the max capacity — only on the count
     * actually being signed. This is the security-relevant invariant: a
     * 1-group descriptor's signed span must not silently grow to cover
     * padding for groups 2..MAX. */
    check(np_pbm_session_desc_signed_len(1U) == np_pbm_session_desc_wire_len(1U) - 64U,
          "signed_len(1) == wire_len(1) - signature");
    check(np_pbm_session_desc_signed_len(1U) < np_pbm_session_desc_signed_len(
              NP_PBM_SESSION_MAX_PRESET_GROUPS),
          "signed_len grows strictly with group_count, not fixed at capacity");
}

/* ── Serialize / parse round trip ─────────────────────────────────────────────── */

/* @verifies REQ-SW02-09 */
static void test_serialize_parse_roundtrip(void)
{
    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.version = NP_SES1064_VERSION;
    desc.hdr.eeg_adaptive_mode = 1U;
    desc.hdr.group_count = 2U;
    desc.hdr.duration_s = 1200U;

    /* Group 0: gamma preset on socket 5 (within the old v4 domain). */
    mask_set(desc.groups[0].mask, 5U);
    desc.groups[0].preset = make_preset(180U, 40000U, 0x32U);

    /* Group 1: theta preset on socket 77 — one v4 could NEVER name (only
     * 5-8 sockets addressable via an 8-bit mask / zone[5] array). This is
     * the whole point of v5. */
    mask_set(desc.groups[1].mask, 77U);
    desc.groups[1].preset = make_preset(150U, 6000U, 0x28U);

    for (uint8_t i = 0; i < 64U; i++) { desc.signature[i] = (uint8_t)(i + 1U); }

    uint8_t buf[512];
    size_t written = np_pbm_session_desc_serialize(&desc, buf, sizeof(buf));
    check(written == np_pbm_session_desc_wire_len(2U), "serialize writes exact wire_len");

    np_pbm_session_desc_t parsed;
    np_pbm_status_t rc = np_pbm_session_desc_parse(buf, written, &parsed);
    check(rc == NP_PBM_OK, "parse accepts a well-formed blob");
    check(parsed.hdr.version == NP_SES1064_VERSION, "parsed version round-trips");
    check(parsed.hdr.group_count == 2U, "parsed group_count round-trips");
    check(parsed.hdr.duration_s == 1200U, "parsed duration_s round-trips");
    check(memcmp(parsed.groups[0].mask, desc.groups[0].mask, NP_PBM_SOCKET_MASK_BYTES) == 0,
          "parsed group 0 mask round-trips");
    check(parsed.groups[1].preset.freq_mhz == 6000U, "parsed group 1 preset round-trips");
    check(memcmp(parsed.signature, desc.signature, 64U) == 0, "parsed signature round-trips");

    /* Unused group slots (2..MAX-1) must be zeroed by parse, not garbage. */
    uint8_t zero_mask[NP_PBM_SOCKET_MASK_BYTES];
    memset(zero_mask, 0, sizeof(zero_mask));
    check(memcmp(parsed.groups[2].mask, zero_mask, sizeof(zero_mask)) == 0,
          "parse zeroes groups beyond group_count");
}

/* @verifies REQ-SW02-09 */
static void test_parse_rejects_bad_input(void)
{
    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.version = NP_SES1064_VERSION;
    desc.hdr.group_count = 1U;
    mask_set(desc.groups[0].mask, 3U);
    desc.groups[0].preset = make_preset(100U, 10000U, 0x10U);

    uint8_t buf[512];
    size_t wire_len = np_pbm_session_desc_serialize(&desc, buf, sizeof(buf));

    np_pbm_session_desc_t parsed;

    check(np_pbm_session_desc_parse(buf, wire_len, &parsed) == NP_PBM_OK,
          "sanity: well-formed 1-group blob parses");

    check(np_pbm_session_desc_parse(buf, wire_len - 1U, &parsed) == NP_PBM_ERR_INVALID_ARG,
          "parse rejects a truncated blob rather than zero-extending it");

    check(np_pbm_session_desc_parse(buf, wire_len + 1U, &parsed) == NP_PBM_ERR_INVALID_ARG,
          "parse rejects a padded blob rather than ignoring the extra byte "
          "(would otherwise decouple the signed span from what is acted on)");

    /* Corrupt group_count to exceed capacity. */
    uint8_t bad_count_buf[512];
    memcpy(bad_count_buf, buf, wire_len);
    bad_count_buf[2] = NP_PBM_SESSION_MAX_PRESET_GROUPS + 1U; /* hdr.group_count offset */
    check(np_pbm_session_desc_parse(bad_count_buf, wire_len, &parsed) == NP_PBM_ERR_INVALID_ARG,
          "parse rejects group_count beyond NP_PBM_SESSION_MAX_PRESET_GROUPS");

    check(np_pbm_session_desc_parse(NULL, wire_len, &parsed) == NP_PBM_ERR_INVALID_ARG,
          "parse rejects NULL input");
}

/* ── Group expansion ──────────────────────────────────────────────────────────── */

/* @verifies REQ-SW02-09 */
static void test_expand_basic(void)
{
    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.group_count = 2U;
    mask_set(desc.groups[0].mask, 40U);
    mask_set(desc.groups[0].mask, 2U);
    desc.groups[0].preset = make_preset(180U, 40000U, 0x32U);
    mask_set(desc.groups[1].mask, 77U);
    desc.groups[1].preset = make_preset(150U, 6000U, 0x28U);

    uint8_t ids[NP_PBM_SESSION_MAX_ACTIVE_SOCKETS];
    np_pbm_preset_t presets[NP_PBM_SESSION_MAX_ACTIVE_SOCKETS];
    uint8_t count = 0U;

    np_pbm_status_t rc = np_pbm_session_desc_expand(
        &desc, ids, presets, &count, NP_PBM_SESSION_MAX_ACTIVE_SOCKETS);

    check(rc == NP_PBM_OK, "expand succeeds within capacity");
    check(count == 3U, "expand finds 3 distinct sockets across 2 groups");
    /* Ascending order: socket 2, 40, then 77. */
    check(ids[0] == 2U && ids[1] == 40U && ids[2] == 77U,
          "expand returns sockets in ascending order, including socket 77 "
          "(unrepresentable in v4)");
    check(presets[0].freq_mhz == 40000U && presets[1].freq_mhz == 40000U,
          "group 0's sockets (2, 40) get group 0's preset");
    check(presets[2].freq_mhz == 6000U, "group 1's socket (77) gets group 1's preset");
}

/* @verifies REQ-SW02-09 */
static void test_expand_dedup_first_group_wins(void)
{
    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.group_count = 2U;
    mask_set(desc.groups[0].mask, 10U);
    desc.groups[0].preset = make_preset(180U, 40000U, 0x32U); /* gamma */
    mask_set(desc.groups[1].mask, 10U);                    /* same socket again */
    desc.groups[1].preset = make_preset(120U, 2000U, 0x0FU);  /* sleep */

    uint8_t ids[NP_PBM_SESSION_MAX_ACTIVE_SOCKETS];
    np_pbm_preset_t presets[NP_PBM_SESSION_MAX_ACTIVE_SOCKETS];
    uint8_t count = 0U;

    np_pbm_status_t rc = np_pbm_session_desc_expand(
        &desc, ids, presets, &count, NP_PBM_SESSION_MAX_ACTIVE_SOCKETS);

    check(rc == NP_PBM_OK, "expand succeeds on overlapping masks");
    check(count == 1U,
          "a socket named in two groups is counted once, not double-dosed "
          "(this is the exact bug class the bitmap representation exists to prevent)");
    check(presets[0].freq_mhz == 40000U,
          "first group (signed order) wins for an overlapping socket");
}

/* @verifies REQ-SW02-09 */
static void test_expand_overflow_fails_closed(void)
{
    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.group_count = 1U;
    /* Set every bit — 128 distinct sockets, far beyond any capacity. */
    memset(desc.groups[0].mask, 0xFF, sizeof(desc.groups[0].mask));
    desc.groups[0].preset = make_preset(100U, 10000U, 0x10U);

    uint8_t ids[4];
    np_pbm_preset_t presets[4];
    uint8_t count = 0xAAU; /* sentinel to confirm it gets overwritten to 0 */

    np_pbm_status_t rc = np_pbm_session_desc_expand(&desc, ids, presets, &count, 4U);

    check(rc == NP_PBM_ERR_INVALID_ARG,
          "expand fails closed when the combined groups exceed capacity");
    check(count == 0U,
          "expand reports zero sockets on overflow rather than a partial list — "
          "a partially-honoured session is worse than a rejected one");
}

/* ── End-to-end session_start() ───────────────────────────────────────────────── */

/* @verifies REQ-SW02-09 */
static void test_session_start_beyond_old_domain(void)
{
    /*
     * Regression test for the actual bug: a session addressing socket 0 (a
     * socket the v4 8-bit mask COULD represent) succeeds through preflight.
     * (The HAL stub wired only slots 0-4 when this was written; it now covers
     * the whole socket domain — test_hal_stub_socket_domain, OI-FWHUB-12.
     * The cluster-controller fan-out behind it is still separately-tracked,
     * undesigned hardware — OI-HUB-C* items.) What this
     * test actually proves is that the DESCRIPTOR and its expansion are no
     * longer capped at 5-8 sockets: np_pbm_session_desc_expand() (tested
     * above) already demonstrated socket 77 parses and expands correctly.
     * This test proves the full parse -> expand -> session_start pipeline
     * for a within-hardware-range socket set with TWO independently-preset
     * groups (the "Gamma+theta coupled split-zone" case NP-SES-1064-001 §2
     * describes), which v4's single zone[5] loop's per-zone preset supported
     * but the new group representation must preserve.
     */
    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.version = NP_SES1064_VERSION;
    desc.hdr.group_count = 2U;
    desc.hdr.duration_s = 62U;

    mask_set(desc.groups[0].mask, 0U);
    desc.groups[0].preset = make_preset(180U, 40000U, 0x10U); /* gamma */
    mask_set(desc.groups[1].mask, 1U);
    desc.groups[1].preset = make_preset(150U, 6000U, 0x10U);  /* theta */

    np_pbm_session_ctx_t ctx;
    np_pbm_session_init(&ctx, NULL, NULL, NULL, 0U);

    np_pbm_status_t rc = np_pbm_session_start(&ctx, &desc);
    check(rc == NP_PBM_OK, "session_start accepts a 2-group split-zone v5 descriptor");
    check(ctx.active_socket_count == 2U, "session expanded to 2 active sockets");
    check(ctx.active_socket_id[0] == 0U && ctx.active_socket_id[1] == 1U,
          "active sockets are 0 and 1, ascending");
    check(ctx.active_preset[0].freq_mhz == 40000U && ctx.active_preset[1].freq_mhz == 6000U,
          "each active socket kept its own group's preset — split-zone frequencies differ");
    check(ctx.stage == NP_PBM_STAGE_RAMP_UP, "session reaches RAMP_UP");
}

/* @verifies REQ-FWHUB-64#d */
static void test_session_start_accepts_every_address_of_the_domain(void)
{
    /* Capacity is one entry per address the descriptor can name (the 7-bit domain), so a descriptor that names
     * every socket there is cannot exceed it.  Until NP-FW-HUB-001 capacity was 32 and this was refused. */
    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.version = NP_SES1064_VERSION;
    desc.hdr.group_count = 1U;
    desc.hdr.duration_s = 62U;
    memset(desc.groups[0].mask, 0xFF, sizeof(desc.groups[0].mask)); /* all 128 sockets */
    desc.groups[0].preset = make_preset(100U, 10000U, 0x10U);

    np_pbm_session_ctx_t ctx;
    np_pbm_session_init(&ctx, NULL, NULL, NULL, 0U);

    np_pbm_status_t rc = np_pbm_session_start(&ctx, &desc);
    check(rc == NP_PBM_OK, "session_start accepts a descriptor that names every one of the 128 addresses");
    check(ctx.active_socket_count == 128U, "all 128 sockets are active: nothing was truncated");
    check(NP_PBM_SESSION_MAX_ACTIVE_SOCKETS == NP_PBM_SOCKET_DOMAIN,
          "capacity is the whole socket-mask domain, not an estimate of typical use");
}

/* @verifies REQ-SW02-09 */
static void test_session_start_fails_closed_when_capacity_is_exceeded(void)
{
    /* A descriptor can no longer exceed the session's capacity, because capacity is the whole domain; the
     * fail-closed refusal still holds for any capacity the caller gives expand(), and that is what is tested. */
    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.group_count = 1U;
    memset(desc.groups[0].mask, 0xFF, sizeof(desc.groups[0].mask));
    desc.groups[0].preset = make_preset(100U, 10000U, 0x10U);
    uint8_t ids[NP_PBM_SESSION_MAX_ACTIVE_SOCKETS];
    np_pbm_preset_t presets[NP_PBM_SESSION_MAX_ACTIVE_SOCKETS];
    uint8_t count = 9U;
    check(np_pbm_session_desc_expand(&desc, ids, presets, &count, 127U) == NP_PBM_ERR_INVALID_ARG,
          "expand: 128 addresses over a capacity of 127 is refused, fail closed");
    check(count == 0U, "expand: and reports nothing expanded, rather than a truncated list");
}

/* ── T2 combined descriptor wire + start ──────────────────────────────────────── */

/* @verifies REQ-SW02-09 */
static void test_t2_combined_wire_and_start(void)
{
    np_t2_combined_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.version = NP_T2_COMBINED_VERSION;
    desc.t2_combined_enable = 0U; /* keep the 1170nm laser out of this test */
    desc.pbm1064_hdr.version = NP_SES1064_VERSION;
    desc.pbm1064_hdr.group_count = 1U;
    desc.pbm1064_hdr.duration_s = 62U;
    mask_set(desc.pbm1064_groups[0].mask, 3U);
    desc.pbm1064_groups[0].preset = make_preset(160U, 20000U, 0x16U);
    desc.laser1170.duty_pct = 0U;

    size_t wire_len = np_pbm_t2_combined_desc_wire_len(1U);
    check(wire_len == 4U + sizeof(np_pbm_session_desc_hdr_t) +
                          sizeof(np_pbm_preset_group_t) +
                          sizeof(np_t2_1170_preset_t) + 64U,
          "t2 wire_len matches the documented layout");

    uint8_t buf[512];
    size_t written = np_pbm_t2_combined_desc_serialize(&desc, buf, sizeof(buf));
    check(written == wire_len, "t2 serialize writes exactly wire_len bytes");

    np_t2_combined_desc_t parsed;
    check(np_pbm_t2_combined_desc_parse(buf, written, &parsed) == NP_PBM_OK,
          "t2 parse accepts a well-formed blob");
    check(parsed.pbm1064_hdr.group_count == 1U, "t2 parsed pbm1064_hdr round-trips");
    check(memcmp(parsed.pbm1064_groups[0].mask, desc.pbm1064_groups[0].mask,
                 NP_PBM_SOCKET_MASK_BYTES) == 0,
          "t2 parsed group mask round-trips");

    np_pbm_t2_ctx_t ctx;
    np_pbm_t2_init(&ctx, NULL, NULL, 0U);
    np_pbm_status_t rc = np_pbm_t2_start_combined(&ctx, &desc);
    check(rc == NP_PBM_OK, "t2_start_combined accepts the inlined-groups descriptor");
    check(ctx.pbm1064.active_socket_count == 1U &&
          ctx.pbm1064.active_socket_id[0] == 3U,
          "inner 1064nm session expanded the T2-embedded group correctly");
}

/* The T2 combined SHDR summary carries the session's TEC throttle count whole.
 * It was a uint8_t held at 255, so a session with 256 events reported 255
 * (OI-UINT16-01). */
/* @verifies REQ-SW02-22 */
static void test_t2_shdr_summary_carries_the_tec_throttle_count_whole(void)
{
    static const uint32_t COUNTS[] = { 0U, 255U, 256U, 70000U, 0xFFFFFFFFU };
    np_pbm_t2_ctx_t ctx;
    np_pbm_t2_init(&ctx, NULL, NULL, 0U);

    for (size_t i = 0U; i < sizeof COUNTS / sizeof COUNTS[0]; i++) {
        ctx.combined_record.throttle_events_1170 = COUNTS[i];
        np_t2_combined_shdr_summary_t s;
        memset(&s, 0xA5, sizeof s);
        np_pbm_t2_build_shdr_summary(&ctx, NP_PBM_FAULT_NONE, &s);
        char name[112];
        (void)snprintf(name, sizeof name,
                       "t2 SHDR summary: %lu TEC throttle events are carried as %lu, not held at 255",
                       (unsigned long)COUNTS[i], (unsigned long)COUNTS[i]);
        check(s.tec_throttle_events == COUNTS[i], name);
    }
}

/* ── Regression check via the FAI harness itself ──────────────────────────────── */

/* @verifies REQ-SW02-09 */
static void test_fai_regressions(void)
{
    check(np_pbm_fai_sm09().passed, "FAI-SM-09 passes against the rewritten session ctx");
    check(np_pbm_fai_sm10().passed, "FAI-SM-10 passes against the v5 descriptor shape");
    check(np_pbm_fai_sm11().passed, "FAI-SM-11 passes against the per-socket UHDR/SHDR shape");
    check(np_pbm_fai_t2_01().passed, "FAI-T2-01 passes against the inlined T2 descriptor");
    check(np_pbm_fai_t2_02().passed, "FAI-T2-02 passes against the rewritten throttle cascade");
    check(np_pbm_fai_t2_03().passed, "FAI-T2-03 passes against the per-socket combined UHDR/SHDR");
    check(np_pbm_fai_t2_04().passed, "FAI-T2-04 passes against the rewritten abort path");
}


/* ═══════════════════════════════════════════════════════════════════════════
 * UID-keyed calibration (OI-HUB-C06)
 *
 * The property under test throughout: calibration follows the MODULE. A tile's
 * K_PD1/K_PD2/K_ratio_nom are measured on that tile at manufacture, and under
 * hex tiling the tile can occupy any socket — so a location-keyed load would
 * apply the previous occupant's coefficients after a swap and still report
 * NP_CAL_FACTORY (NP-HW-HUB-001 Rev 3 §9.5). Everything here is a host stub;
 * the real provider is np_module_map's UID-keyed NVRAM record.
 * ═══════════════════════════════════════════════════════════════════════════ */

static np_pbm_module_uid_t uid_seed(uint8_t seed)
{
    np_pbm_module_uid_t u;
    memset(&u, 0, sizeof(u));
    u.b[0] = seed;
    return u;
}

/* A provider holding exactly one known module. */
static np_pbm_module_uid_t g_known_uid;
static float                   g_known_k_pd1 = 0.777f;
static int                     g_provider_calls;
static int                     g_provider_partial_writes;

static bool test_cal_provider(const np_pbm_module_uid_t *uid,
                              np_pbm_cal_t cal_out[NP_PBM_WL_COUNT],
                              void *ctx)
{
    (void)ctx;
    g_provider_calls++;
    if (memcmp(uid->b, g_known_uid.b, NP_PBM_MODULE_UID_LEN) != 0) {
        /* Deliberately scribble before failing: np_pbm_dose_load_cal() must
         * publish nothing on a miss, so a provider that half-writes cannot
         * leave one module's coefficients blended into another's defaults. */
        cal_out[0].K_PD1 = 9999.0f;
        cal_out[0].valid = true;
        g_provider_partial_writes++;
        return false;
    }
    for (uint8_t w = 0; w < NP_PBM_WL_COUNT; w++) {
        cal_out[w].K_PD1       = g_known_k_pd1;
        cal_out[w].K_PD2       = 0.5f;
        cal_out[w].K_ratio_nom = 1.5f;
        cal_out[w].valid       = true;
    }
    return true;
}

static void reset_cal_env(void)
{
    np_pbm_dose_set_cal_provider(NULL, NULL);
    np_pbm_session_set_uid_resolver(NULL, NULL);
    g_provider_calls          = 0;
    g_provider_partial_writes = 0;
}

/* @verifies REQ-SW02-09 */
static void test_cal_load_fails_closed(void)
{
    reset_cal_env();
    np_pbm_cal_t cal[NP_PBM_WL_COUNT];

    /* No provider installed — today's behaviour, and the behaviour on any build
     * that has not wired the hub side up. */
    memset(cal, 0, sizeof(cal));
    check(np_pbm_dose_load_cal(NULL, cal) == NP_CAL_DEFAULT,
          "load_cal: NULL uid with no provider → NP_CAL_DEFAULT");
    check(cal[NP_WL_1064NM].K_PD1 == 0.088f && !cal[NP_WL_1064NM].valid,
          "load_cal: defaults installed, valid=false");

    np_pbm_module_uid_t some = uid_seed(0x42);
    memset(cal, 0, sizeof(cal));
    check(np_pbm_dose_load_cal(&some, cal) == NP_CAL_DEFAULT,
          "load_cal: real uid but no provider → NP_CAL_DEFAULT");

    /* Provider installed, but a zero UID must not even reach it: an empty or
     * unidentified socket has no coherent record to fetch. */
    g_known_uid = uid_seed(0x01);
    np_pbm_dose_set_cal_provider(test_cal_provider, NULL);
    g_provider_calls = 0;
    np_pbm_module_uid_t zero;
    memset(&zero, 0, sizeof(zero));
    check(np_pbm_dose_load_cal(&zero, cal) == NP_CAL_DEFAULT,
          "load_cal: zero uid → NP_CAL_DEFAULT");
    check(g_provider_calls == 0, "load_cal: zero uid short-circuits before the provider");

    check(np_pbm_module_uid_is_zero(&zero), "uid_is_zero: true for all-zero");
    check(!np_pbm_module_uid_is_zero(&some), "uid_is_zero: false for a real uid");

    reset_cal_env();
}

/* @verifies REQ-SW02-09 */
static void test_cal_load_provider_hit_and_miss(void)
{
    reset_cal_env();
    g_known_uid = uid_seed(0xAB);
    np_pbm_dose_set_cal_provider(test_cal_provider, NULL);

    np_pbm_cal_t cal[NP_PBM_WL_COUNT];

    /* Hit. */
    memset(cal, 0, sizeof(cal));
    np_pbm_module_uid_t known = uid_seed(0xAB);
    check(np_pbm_dose_load_cal(&known, cal) == NP_CAL_FACTORY,
          "load_cal: provider hit → NP_CAL_FACTORY");
    check(cal[NP_WL_1064NM].K_PD1 == g_known_k_pd1 && cal[NP_WL_1064NM].valid,
          "load_cal: provider's coefficients installed, valid=true");

    /* Miss — and the provider scribbled before failing. */
    memset(cal, 0, sizeof(cal));
    np_pbm_module_uid_t stranger = uid_seed(0xCD);
    check(np_pbm_dose_load_cal(&stranger, cal) == NP_CAL_DEFAULT,
          "load_cal: provider miss → NP_CAL_DEFAULT, never the known module's data");
    check(g_provider_partial_writes > 0, "load_cal: the miss path really did half-write");
    check(cal[0].K_PD1 == 0.120f && !cal[0].valid,
          "load_cal: a half-writing provider leaves NO trace — defaults only");
    check(cal[NP_WL_1064NM].K_PD1 != g_known_k_pd1,
          "load_cal: miss never yields the other module's K_PD1");

    reset_cal_env();
}

/* ── Session integration ─────────────────────────────────────────────────────── */

/* Resolver: socket 0 holds the known module; socket 1 holds an unknown one;
 * every other socket is empty. */
static bool test_uid_resolver(uint8_t socket_id, np_pbm_module_uid_t *uid_out, void *ctx)
{
    (void)ctx;
    if (socket_id == 0U) { *uid_out = uid_seed(0xAB); return true; }
    if (socket_id == 1U) { *uid_out = uid_seed(0xCD); return true; }
    return false;
}

static void start_two_socket_session(np_pbm_session_ctx_t *ctx)
{
    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.version     = NP_SES1064_VERSION;
    desc.hdr.group_count = 2U;
    desc.hdr.duration_s  = 62U;
    mask_set(desc.groups[0].mask, 0U);
    desc.groups[0].preset = make_preset(180U, 40000U, 0x10U);
    mask_set(desc.groups[1].mask, 1U);
    desc.groups[1].preset = make_preset(150U, 6000U, 0x10U);

    np_pbm_session_init(ctx, NULL, NULL, NULL, 0U);
    check(np_pbm_session_start(ctx, &desc) == NP_PBM_OK,
          "cal session: 2-socket session starts");
}

/* @verifies REQ-SW02-09 */
static void test_session_cal_source_default_without_resolver(void)
{
    /* No resolver installed → every socket resolves to the zero UID → defaults.
     * This is the pre-OI-HUB-C06 behaviour, and it must be preserved exactly so
     * the seam is inert until the hub wires it up. */
    reset_cal_env();

    np_pbm_session_ctx_t ctx;
    start_two_socket_session(&ctx);

    check(ctx.active_cal_source[0] == (uint8_t)NP_CAL_DEFAULT &&
          ctx.active_cal_source[1] == (uint8_t)NP_CAL_DEFAULT,
          "cal session: no resolver → every socket NP_CAL_DEFAULT");

    np_pbm_shdr_summary_t shdr;
    np_pbm_session_build_shdr_summary(&ctx, NP_PBM_FAULT_NONE, &shdr);
    check(shdr.sockets[0].cal_source == (uint8_t)NP_CAL_DEFAULT &&
          shdr.sockets[1].cal_source == (uint8_t)NP_CAL_DEFAULT,
          "cal session: SHDR reports DEFAULT for both sockets");
    (void)np_pbm_session_abort(&ctx, NP_PBM_FAULT_NONE);
    reset_cal_env();
}

/* @verifies REQ-SW02-09 */
static void test_session_cal_source_varies_per_socket(void)
{
    /*
     * THE test for the shape change. Socket 0 holds a module the hub has a
     * factory record for; socket 1 holds one it does not. A single
     * session-uniform cal_source byte cannot express that — it would have to
     * report one value for both, and reporting FACTORY for socket 1 is exactly
     * the invisible-wrong-calibration failure OI-HUB-C06 exists to prevent.
     */
    reset_cal_env();
    g_known_uid = uid_seed(0xAB);
    np_pbm_dose_set_cal_provider(test_cal_provider, NULL);
    np_pbm_session_set_uid_resolver(test_uid_resolver, NULL);

    np_pbm_session_ctx_t ctx;
    start_two_socket_session(&ctx);

    check(ctx.active_uid[0].b[0] == 0xABu, "cal session: socket 0's UID resolved");
    check(ctx.active_uid[1].b[0] == 0xCDu, "cal session: socket 1's UID resolved");

    check(ctx.active_cal_source[0] == (uint8_t)NP_CAL_FACTORY,
          "cal session: socket 0 (known module) is FACTORY");
    check(ctx.active_cal_source[1] == (uint8_t)NP_CAL_DEFAULT,
          "cal session: socket 1 (unknown module) is DEFAULT");
    check(ctx.active_cal_source[0] != ctx.active_cal_source[1],
          "cal session: provenance genuinely DIFFERS between two sockets of one "
          "session — unrepresentable in the old session-uniform byte");

    check(ctx.cal[0][NP_WL_1064NM].K_PD1 == g_known_k_pd1,
          "cal session: socket 0 got the factory coefficients");
    check(ctx.cal[1][NP_WL_1064NM].K_PD1 == 0.088f,
          "cal session: socket 1 got firmware defaults, not socket 0's coefficients");

    np_pbm_shdr_summary_t shdr;
    np_pbm_session_build_shdr_summary(&ctx, NP_PBM_FAULT_NONE, &shdr);
    check(shdr.sockets[0].socket_id == 0U && shdr.sockets[1].socket_id == 1U,
          "cal session: SHDR entries carry their own socket_id");
    check(shdr.sockets[0].cal_source == (uint8_t)NP_CAL_FACTORY &&
          shdr.sockets[1].cal_source == (uint8_t)NP_CAL_DEFAULT,
          "cal session: SHDR carries per-socket calibration provenance, matching "
          "the fleet schema's per-(socket, module_uid) cal_source column");

    (void)np_pbm_session_abort(&ctx, NP_PBM_FAULT_NONE);
    reset_cal_env();
}

/* @verifies REQ-SW02-09 */
static void test_session_cal_not_keyed_by_socket(void)
{
    /*
     * Move the known module from socket 0 to socket 1 by swapping what the
     * resolver reports, and confirm FACTORY moves WITH it. A socket-keyed load
     * would keep reporting FACTORY for socket 0.
     */
    reset_cal_env();
    g_known_uid = uid_seed(0xCD);          /* now socket 1 holds the known module */
    np_pbm_dose_set_cal_provider(test_cal_provider, NULL);
    np_pbm_session_set_uid_resolver(test_uid_resolver, NULL);

    np_pbm_session_ctx_t ctx;
    start_two_socket_session(&ctx);

    check(ctx.active_cal_source[0] == (uint8_t)NP_CAL_DEFAULT,
          "cal session (swapped): socket 0 is now DEFAULT");
    check(ctx.active_cal_source[1] == (uint8_t)NP_CAL_FACTORY,
          "cal session (swapped): FACTORY followed the MODULE to socket 1, "
          "not the socket index");

    (void)np_pbm_session_abort(&ctx, NP_PBM_FAULT_NONE);
    reset_cal_env();
}
/* @verifies REQ-SW02-09 */
static void test_hal_stub_socket_domain(void)
{
    /*
     * OI-FWHUB-12: the stub's I2C shadow and PD reads were bounded to the five
     * retired zone slots, so a smart tile at socket 77 failed its driver
     * startup with NP_PBM_ERR_I2C_WRITE and metered no dose. The stub is
     * addressed over the socket domain now; the bound is the domain edge.
     */
    uint8_t  v = 0x5AU, r = 0U;
    uint16_t pd = 0U;
    check(NP_PBM_SOCKET_DOMAIN == 128U, "HAL socket domain is the 7-bit socket domain");
    check(np_pbm_hal_i2c_write(77U, 0x00U, &v, 1U) == NP_PBM_OK &&
          np_pbm_hal_i2c_read(77U, 0x00U, &r, 1U) == NP_PBM_OK && r == 0x5AU,
          "HAL stub: socket 77 I2C write/read round-trips");
    check(np_pbm_hal_i2c_write(127U, 0x00U, &v, 1U) == NP_PBM_OK,
          "HAL stub: last socket (127) is addressable");
    check(np_pbm_hal_i2c_write(128U, 0x00U, &v, 1U) == NP_PBM_ERR_I2C_WRITE &&
          np_pbm_hal_i2c_read(128U, 0x00U, &r, 1U) == NP_PBM_ERR_I2C_READ,
          "HAL stub: socket 128 is outside the domain and refused");
    check(np_pbm_hal_adc_read_pd(77U, 1U, &pd) && pd != 0U,
          "HAL stub: socket 77 PD read succeeds");
    check(!np_pbm_hal_adc_read_pd(128U, 0U, &pd),
          "HAL stub: PD read outside the domain is refused");

    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.version     = NP_SES1064_VERSION;
    desc.hdr.group_count = 1U;
    desc.hdr.duration_s  = 62U;
    mask_set(desc.groups[0].mask, 77U);
    desc.groups[0].preset = make_preset(180U, 40000U, 0x10U);

    np_pbm_session_ctx_t ctx;
    np_pbm_session_init(&ctx, NULL, NULL, NULL, 0U);
    check(np_pbm_session_start(&ctx, &desc) == NP_PBM_OK,
          "session_start drives a smart tile at socket 77 through the stub");
    check(ctx.active_socket_count == 1U && ctx.active_socket_id[0] == 77U,
          "the active socket is 77");
    (void)np_pbm_session_abort(&ctx, NP_PBM_FAULT_NONE);
}

/* The validator the tests install: indexes 0..79 are sockets, as on a helmet with an 80-socket lattice. */
static bool valid_below_80(uint8_t socket_id, void *ctx)
{
    (void)ctx;
    return socket_id < 80U;
}

/* @verifies REQ-FWHUB-64#a */
static void test_expand_refuses_an_address_that_is_not_a_socket_and_does_not_count_it(void)
{
    np_pbm_session_set_address_validator(valid_below_80, NULL);

    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.group_count = 1U;
    mask_set(desc.groups[0].mask, 3U);
    mask_set(desc.groups[0].mask, 79U);
    desc.groups[0].preset = make_preset(180U, 40000U, 0x32U);
    uint8_t ids[NP_PBM_SESSION_MAX_ACTIVE_SOCKETS];
    np_pbm_preset_t presets[NP_PBM_SESSION_MAX_ACTIVE_SOCKETS];
    uint8_t count = 7U;
    check(np_pbm_session_desc_expand(&desc, ids, presets, &count, NP_PBM_SESSION_MAX_ACTIVE_SOCKETS) == NP_PBM_OK && count == 2U,
          "address: two valid addresses expand as before, the highest valid index included");

    mask_set(desc.groups[0].mask, 80U);
    count = 7U;
    check(np_pbm_session_desc_expand(&desc, ids, presets, &count, NP_PBM_SESSION_MAX_ACTIVE_SOCKETS) == NP_PBM_ERR_INVALID_ADDRESS,
          "address: one address past the lattice refuses the descriptor as an invalid address");
    check(count == 0U, "address: and nothing is reported as expanded");

    /* Invalid addresses are not capacity: three valid ones with capacity 4 and forty invalid ones is an invalid
     * address, not an over-capacity descriptor. */
    memset(&desc, 0, sizeof(desc));
    desc.hdr.group_count = 1U;
    for (uint8_t s = 0U; s < 3U; s++) { mask_set(desc.groups[0].mask, s); }
    for (uint8_t s = 80U; s < 120U; s++) { mask_set(desc.groups[0].mask, s); }
    desc.groups[0].preset = make_preset(180U, 40000U, 0x32U);
    check(np_pbm_session_desc_expand(&desc, ids, presets, &count, 4U) == NP_PBM_ERR_INVALID_ADDRESS,
          "address: invalid addresses are reported as invalid, not as a capacity refusal");

    /* And five valid addresses over a capacity of 4 is still the capacity refusal. */
    memset(&desc, 0, sizeof(desc));
    desc.hdr.group_count = 1U;
    for (uint8_t s = 0U; s < 5U; s++) { mask_set(desc.groups[0].mask, s); }
    desc.groups[0].preset = make_preset(180U, 40000U, 0x32U);
    check(np_pbm_session_desc_expand(&desc, ids, presets, &count, 4U) == NP_PBM_ERR_INVALID_ARG,
          "address: five valid addresses over a capacity of four is still the capacity refusal");

    np_pbm_session_set_address_validator(NULL, NULL);
    mask_set(desc.groups[0].mask, 100U);
    check(np_pbm_session_desc_expand(&desc, ids, presets, &count, NP_PBM_SESSION_MAX_ACTIVE_SOCKETS) == NP_PBM_OK,
          "address: with no validator installed nothing is checked (the library's behaviour before the hub supplied one)");
}

/* ── The duty limit refuses; it does not clamp (NP-FW-HUB-001 REQ-FWHUB-78 (e)) ── */

/* np_pbm_drive_set_duty() used to write 0x32 for any duty above it. */
/* @verifies REQ-FWHUB-78#e,f */
static void test_set_duty_above_the_limit_is_refused_and_writes_nothing(void)
{
    np_pbm_drv_slot_t drv;
    memset(&drv, 0, sizeof(drv));
    uint8_t reg[3] = { 0, 0, 0 };

    check(np_pbm_drive_set_duty(0U, &drv, NP_PBM_CH_ALL_EN, 0x20U) == NP_PBM_OK &&
          drv.duty[0] == 0x20U && drv.duty[1] == 0x20U && drv.duty[2] == 0x20U,
          "set_duty: a duty below the limit is written as commanded");

    check(np_pbm_drive_set_duty(0U, &drv, NP_PBM_CH_ALL_EN, (uint8_t)(NP_PBM_DUTY_MAX_REG + 1U)) == NP_PBM_ERR_INVALID_ARG,
          "set_duty: one code above the limit is refused");
    check(np_pbm_drive_set_duty(0U, &drv, NP_PBM_CH_ALL_EN, 0xC8U) == NP_PBM_ERR_INVALID_ARG,
          "set_duty: 100 % is refused, not written as 25 %");
    (void)np_pbm_hal_i2c_read(0U, NP_PBM_REG_DUTY_A, reg, 3U);
    check(drv.duty[0] == 0x20U && drv.duty[1] == 0x20U && drv.duty[2] == 0x20U &&
          reg[0] == 0x20U && reg[1] == 0x20U && reg[2] == 0x20U,
          "set_duty: a refused write changes no duty register and no shadow");

    check(np_pbm_drive_set_duty(0U, &drv, NP_PBM_CH_ALL_EN, NP_PBM_DUTY_MAX_REG) == NP_PBM_OK &&
          drv.duty[0] == NP_PBM_DUTY_MAX_REG && drv.duty[2] == NP_PBM_DUTY_MAX_REG,
          "set_duty: exactly the limit is accepted and written as commanded");
    check(np_pbm_fai_sm05().passed, "FAI-SM-05 passes: a duty above 25 % is refused with the registers unchanged");
}

/* Without this the ramp, which ignores set_duty's status, would hold at the last duty the driver accepted. */
/* @verifies REQ-FWHUB-78#e,f */
static void test_session_start_refuses_a_preset_duty_above_the_limit(void)
{
    np_pbm_session_desc_t desc;
    memset(&desc, 0, sizeof(desc));
    desc.hdr.version = NP_SES1064_VERSION;
    desc.hdr.group_count = 2U;
    desc.hdr.duration_s = 62U;
    mask_set(desc.groups[0].mask, 0U);
    desc.groups[0].preset = make_preset(180U, 40000U, 0x10U);
    mask_set(desc.groups[1].mask, 1U);
    desc.groups[1].preset = make_preset(150U, 6000U, (uint8_t)(NP_PBM_DUTY_MAX_REG + 1U));

    np_pbm_session_ctx_t ctx;
    np_pbm_session_init(&ctx, NULL, NULL, NULL, 0U);
    check(np_pbm_session_start(&ctx, &desc) == NP_PBM_ERR_INVALID_ARG,
          "session_start: one preset above the duty limit refuses the session");
    check(ctx.stage == NP_PBM_STAGE_IDLE && ctx.active_socket_count == 0U && !ctx.drv[0].initialized,
          "session_start: nothing was taken and no driver IC was started, the in-limit group's included");

    desc.groups[1].preset.duty = NP_PBM_DUTY_MAX_REG;
    check(np_pbm_session_start(&ctx, &desc) == NP_PBM_OK && ctx.stage == NP_PBM_STAGE_RAMP_UP,
          "session_start: with every preset at or below the limit the session starts");
}

/*
 * REQ-SW02-11: an EEG-adaptive PBM frequency is the dominant frequency itself, in millihertz.  No EEG band and no tile
 * code table picks it (OI-PBMTILE-01).  The old classification sent 12.0 to 29.9 Hz to the 20 Hz code (the beta band);
 * the nearest-code rule sent 12 Hz to 10 Hz.  Now 12 Hz is 12000 mHz.
 */
/* @verifies REQ-SW02-11 */
static void test_the_eeg_adaptive_frequency_is_the_dominant_frequency_not_a_band_or_a_code(void)
{
    uint8_t n = 0U;
    /* hysteresis: hold NP_PBM_EEG_HYSTERESIS_TICKS ticks of difference, then change. */
    #define ADAPT(freq, cur, expect, what) do { \
        n = 0U; \
        uint32_t r = NP_PBM_FREQ_NO_CHANGE; \
        for (uint8_t t = 0U; t < NP_PBM_EEG_HYSTERESIS_TICKS; t++) { r = np_pbm_drive_map_eeg_freq((freq), (cur), &n); } \
        check(r == (expect), what); } while (0)
    ADAPT(3.5f,   40000U, 3500U,  "3.5 Hz runs at 3.5 Hz");
    ADAPT(4.5f,   40000U, 4500U,  "4.5 Hz runs at 4.5 Hz (the old delta/theta edge was 4.0)");
    ADAPT(12.0f,  40000U, 12000U, "12 Hz runs at 12 Hz (the band rule gave 20 Hz, the nearest-code rule 10 Hz)");
    ADAPT(14.9f,  10000U, 14900U, "14.9 Hz runs at 14.9 Hz");
    ADAPT(29.95f, 2000U,  29950U, "29.95 Hz runs at 29.95 Hz");
    ADAPT(0.75f,  40000U, 750U,   "0.75 Hz runs at 0.75 Hz");
    #undef ADAPT
    /* The frequency the session already runs is left alone, and the hysteresis holds a change back. */
    n = 0U;
    check(np_pbm_drive_map_eeg_freq(10.0f, 10000U, &n) == NP_PBM_FREQ_NO_CHANGE && n == 0U, "the running frequency is kept");
    n = 0U;
    check(np_pbm_drive_map_eeg_freq(40.0f, 10000U, &n) == NP_PBM_FREQ_NO_CHANGE && n == 1U,
          "a different frequency is held back for the first tick of the hysteresis");
    /* Not a frequency: nothing changes, and the counter is cleared. */
    n = 2U;
    check(np_pbm_drive_map_eeg_freq(0.0f, 10000U, &n) == NP_PBM_FREQ_NO_CHANGE && n == 0U, "0 Hz changes nothing");
    n = 2U;
    check(np_pbm_drive_map_eeg_freq(-3.0f, 10000U, &n) == NP_PBM_FREQ_NO_CHANGE && n == 0U, "a negative frequency changes nothing");
    n = 2U;
    check(np_pbm_drive_map_eeg_freq(1.0e10f, 10000U, &n) == NP_PBM_FREQ_NO_CHANGE && n == 0U, "a frequency past 32 bits of mHz changes nothing");
    /* NaN and both infinities, built from their bits (OI-SIMFW-31).  This target is built without -ffast-math, so it pins
     * the behaviour; np_stim_xcheck_nonfinite_tests shows that np_float_is_finite holds under the device's flags. */
    static const struct { uint32_t bits; const char *name; } NOT_FINITE[] = {
        { 0x7FC00000UL, "a NaN frequency changes nothing" },
        { 0x7F800000UL, "+infinity changes nothing"       },
        { 0xFF800000UL, "-infinity changes nothing"       },
    };
    for (size_t i = 0U; i < sizeof NOT_FINITE / sizeof NOT_FINITE[0]; i++) {
        float f;
        memcpy(&f, &NOT_FINITE[i].bits, sizeof f);
        n = 2U;
        check(np_pbm_drive_map_eeg_freq(f, 10000U, &n) == NP_PBM_FREQ_NO_CHANGE && n == 0U, NOT_FINITE[i].name);
    }
}

extern void np_pbm_hal_stub_refuse_freq(bool refuse);

/* The tile takes the frequency as millihertz, and the hub reads it back (OI-PBMTILE-01). */
/* @verifies REQ-FWTILE-15 */
static void test_the_drive_writes_millihertz_and_fails_on_a_refusal(void)
{
    np_pbm_drv_slot_t drv;
    memset(&drv, 0, sizeof drv);
    uint8_t reg[4] = { 0U, 0U, 0U, 0U };

    check(np_pbm_drive_set_freq(70U, &drv, NP_PBM_CH_A_EN, 7250U) == NP_PBM_OK, "7.25 Hz is written");
    (void)np_pbm_hal_i2c_read(70U, NP_PBM_REG_FREQ_A, reg, 4U);
    check(reg[0] == 0x52U && reg[1] == 0x1CU && reg[2] == 0U && reg[3] == 0U, "FREQ_A holds 7250 little-endian");
    check(drv.freq_mhz[0] == 7250U, "the driver state records it");

    np_pbm_hal_stub_refuse_freq(true);
    check(np_pbm_drive_set_freq(70U, &drv, NP_PBM_CH_A_EN, 9000U) == NP_PBM_ERR_FREQ_REFUSED,
          "a tile that keeps its previous value fails the command");
    check(drv.freq_mhz[0] == 7250U, "and the driver state still holds the frequency the tile runs");
    np_pbm_hal_stub_refuse_freq(false);

    check(np_pbm_drive_set_freq(70U, &drv, NP_PBM_CH_A_EN, 4000000000U) == NP_PBM_OK, "a value near 2^32 mHz round-trips");
    (void)np_pbm_hal_i2c_read(70U, NP_PBM_REG_FREQ_A, reg, 4U);
    check(reg[3] == 0xEEU && reg[2] == 0x6BU, "its upper bytes are written");
}

int main(void)
{
    test_expand_refuses_an_address_that_is_not_a_socket_and_does_not_count_it();
    test_struct_sizes();
    test_wire_len();
    test_serialize_parse_roundtrip();
    test_parse_rejects_bad_input();
    test_expand_basic();
    test_expand_dedup_first_group_wins();
    test_expand_overflow_fails_closed();
    test_session_start_beyond_old_domain();
    test_session_start_accepts_every_address_of_the_domain();
    test_session_start_fails_closed_when_capacity_is_exceeded();
    test_t2_combined_wire_and_start();
    test_t2_shdr_summary_carries_the_tec_throttle_count_whole();   /* OI-UINT16-01 */
    test_fai_regressions();
    test_hal_stub_socket_domain();       /* OI-FWHUB-12 */

    /* UID-keyed dose-metering calibration (OI-HUB-C06). */
    test_cal_load_fails_closed();
    test_cal_load_provider_hit_and_miss();
    test_session_cal_source_default_without_resolver();
    test_session_cal_source_varies_per_socket();
    test_session_cal_not_keyed_by_socket();

    test_set_duty_above_the_limit_is_refused_and_writes_nothing();
    test_session_start_refuses_a_preset_duty_above_the_limit();
    test_the_eeg_adaptive_frequency_is_the_dominant_frequency_not_a_band_or_a_code();
    test_the_drive_writes_millihertz_and_fails_on_a_refusal();

    if (g_failures == 0) {
        printf("\nALL TESTS PASSED\n");
        return 0;
    }
    printf("\n%d TEST(S) FAILED\n", g_failures);
    return 1;
}
