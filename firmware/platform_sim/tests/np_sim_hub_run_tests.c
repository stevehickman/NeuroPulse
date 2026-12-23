/*
 * NeurOne Firmware-in-the-Loop Simulator — the hub's own tasks running a session (NP-SIM-FW-001 §31, REQ-SIMFW-23)
 *
 * HOST TEST CODE ONLY.  hub_boot runs np_hub_control_app_main() (the device's own boot ordering and its five tasks) on the twin's
 * virtual-time task layer (np_sim_kernel.c); hub_run moves virtual time.  A protocol the app signs (the TEST key, a simulator test aid,
 * REQ-SIMFW-08) is written to the hub's own transport, task_protocol_rx takes it, np_runner_load admits it, task_hub_control runs
 * np_runner_run, and the hub's own module drivers command the sim modules through the real safety MCU model (§22).  A stop, a pause
 * and a resume reach the runner through the hub's own GATT handlers, as the app's writes do.
 *
 * What the scenarios play, because the device's own code does not: the contact impedances and the modules (hardware), and the session
 * signature step, which the hub's runner now sends itself (REQ-FWHUB-18; `safety_sig` remains a test aid).
 *
 * What these tests are, and are not.  The kernel is the twin's model of the calls the hub makes, a task is never preempted between kernel
 * calls, and time is a virtual clock (UC-124); a pass is NOT verification evidence (REQ-SIMFW-06).  Each scenario runs in a forked child
 * (the safety MCU and the hub keep file-scope state a session latches).
 */
#define NP_SIM_CAP_LONG   /* a session reports a state every 250 virtual ms and a hal event per driver call */
#include "np_sim_bus.h"
#include "np_sim_clock.h"
#include "np_sim_kernel.h"
#include "np_sim_pbm_harness.h"
#include "np_sim_safety.h"
#include "np_sim_test_util.h"
#include "np_sim_safety_test_consts.h"

#include "np_sim_storage.h"

#include "np_hub_types.h"
#include "np_cfg_store.h"
#include "np_lfs_instance.h"
#include "np_lfs_log_instance.h"
#include "np_log_backend.h"
#include "np_hexmap_inventory.h"
#include "np_module_usage.h"
#include "np_module_map.h"
#include "np_safety_spi.h"
#include "np_session_count.h"
#include "np_session_log.h"
#include "np_uhdr_key.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define GOLDEN_JSON_PATH NP_SIM_GOLDEN_JSON   /* common/testdata/hub-descriptor-golden.json: the app compiler's own output */

#define GATT_STOP   15
#define GATT_PAUSE  26
#define GATT_CHECK  24

static int g_failures;

static void check(int cond, const char *name)
{
    if (cond) { printf("PASS: %s\n", name); }
    else      { printf("FAIL: %s\n", name); g_failures++; }
}

static void in_child(void (*scenario)(void))
{
    fflush(stdout);
    const pid_t pid = fork();
    if (pid == 0) {
        g_failures = 0;
        scenario();
        fflush(stdout);
        exit(g_failures == 0 ? 0 : 1);
    }
    int st = 0;
    (void)waitpid(pid, &st, 0);
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 0) { g_failures++; printf("FAIL: scenario child did not finish cleanly\n"); }
}

/* ── the golden protocol, and the app's side of an upload ────────────────────────────────────────────────────────────────────── */

static char g_hex[4096];

/* One golden descriptor's hex, by its name in the app compiler's own JSON.  An unsigned blob (the signature slot is zero). */
static const char *golden(const char *name)
{
    static char buf[1 << 16];
    FILE *f = fopen(GOLDEN_JSON_PATH, "r");
    if (f == NULL) { return NULL; }
    const size_t n = fread(buf, 1U, sizeof buf - 1U, f);
    fclose(f);
    buf[n] = '\0';
    char key[64];
    (void)snprintf(key, sizeof key, "\"%s\": \"", name);
    const char *at = strstr(buf, key);
    if (at == NULL) { return NULL; }
    at += strlen(key);
    const char *end = strchr(at, '"');
    if (end == NULL || (size_t)(end - at) >= sizeof g_hex) { return NULL; }
    memcpy(g_hex, at, (size_t)(end - at));
    g_hex[end - at] = '\0';
    return g_hex;
}

/* The session length lives at byte 60 of the header, little-endian: the one field a scenario changes, before the signing service signs. */
static void patch_duration(char *hex, unsigned ms)
{
    char le[9];
    (void)snprintf(le, sizeof le, "%02x%02x%02x%02x", ms & 0xFFU, (ms >> 8) & 0xFFU, (ms >> 16) & 0xFFU, (ms >> 24) & 0xFFU);
    memcpy(hex + 120, le, 8U);
}

static void runl(const char *text)
{
    char *buf = strdup(text);
    np_simh_line(buf);
    free(buf);
}

/* The signing service signs the blob (a TEST key), then the app writes the framed stream to the hub's transport in BLE-sized writes. */
static void upload(const char *unsigned_hex, int flip_a_bit)
{
    char *cmd = malloc(strlen(unsigned_hex) + 16U);
    (void)snprintf(cmd, strlen(unsigned_hex) + 16U, "proto_sign %s", unsigned_hex);
    /* The app stamps the DEVICE_SERIAL it read at link into the header (bytes 28 to 59) before signing; the goldens carry none, and the
     * hub's replay guard fails closed (REQ-FWHUB-90), so stamp the TEST device's serial (0x5a in every byte, np_sim_proto.c). */
    if (strlen(unsigned_hex) >= 120U) {
        for (size_t i = 0U; i < 64U; i += 2U) { cmd[11U + 56U + i] = '5'; cmd[11U + 56U + i + 1U] = 'a'; }
    }
    /* REQ-FWHUB-97 (f): the app reads the one-time upload challenge (UPLOAD_CHALLENGE, 36) on the link right before it signs, and stamps it
     * into the header's last 16 bytes (107 to 122); the goldens carry none.  The hub's own GATT server answers the read. */
    g_cap_n = 0;
    runl("gatt_read 36 0");
    const char *rd = strstr(last_with("\"ev\":\"gatt_read\""), "\"hex\":\"");
    if (rd != NULL && strlen(rd + 7) >= 32U && strlen(unsigned_hex) >= 246U) { memcpy(cmd + 11U + 214U, rd + 7, 32U); }
    else { printf("FAIL: the hub gave no upload challenge\n"); g_failures++; }
    g_cap_n = 0;
    runl(cmd);
    free(cmd);
    const char *at = strstr(last_with("\"ev\":\"proto_signed\""), "\"hex\":\"");
    if (at == NULL) { printf("FAIL: the signing service gave nothing\n"); g_failures++; return; }
    at += 7;
    const char *end = strchr(at, '"');
    const size_t hexlen = (size_t)(end - at);
    char *blob = malloc(hexlen + 1U);
    memcpy(blob, at, hexlen);
    blob[hexlen] = '\0';
    if (flip_a_bit) { blob[hexlen - 4U] = (blob[hexlen - 4U] == '0') ? '1' : '0'; }   /* a byte inside the signature slot */
    const size_t nbytes = hexlen / 2U;
    char frame[16];
    (void)snprintf(frame, sizeof frame, "%02x%02x%02x%02x", (unsigned)(nbytes & 0xFFU), (unsigned)((nbytes >> 8) & 0xFFU), 0U, 0U);
    char *stream = malloc(strlen(frame) + hexlen + 1U);
    (void)snprintf(stream, strlen(frame) + hexlen + 1U, "%s%s", frame, blob);
    free(blob);
    const size_t total = strlen(stream);
    for (size_t i = 0U; i < total; i += 40U) {            /* 20 bytes a write */
        char part[64];
        const size_t take = (total - i) < 40U ? (total - i) : 40U;
        char w[96];
        memcpy(part, stream + i, take);
        part[take] = '\0';
        (void)snprintf(w, sizeof w, "proto_feed %s", part);
        runl(w);
    }
    free(stream);
}

/* The upload-check frame the hub notified last: status, then the refusal's reason (a positive np_hub_status_t code). */
static void check_frame(int *status, int *reason)
{
    *status = -1;
    *reason = -1;
    for (int i = g_cap_n - 1; i >= 0; i--) {
        if (strstr(g_cap[i], "\"ev\":\"gatt_notify\"") != NULL && strstr(g_cap[i], "\"id\":24,") != NULL) {
            const char *h = strstr(g_cap[i], "\"hex\":\"");
            if (h != NULL) { unsigned s = 0U, r = 0U; (void)sscanf(h + 7, "%2x%2x", &s, &r); *status = (int)s; *reason = (int)r; }
            return;
        }
    }
}

/* ── the hub ─────────────────────────────────────────────────────────────────────────────────────────────────────────────────── */

static void hardware(void)
{
    np_sim_set_sink(capture);
    np_sim_use_real_clock();
    np_simh_init();
    run("safety_root 0xC0");   /* the TEST protocol key, so the MCU accepts the signature the hub sends (OI-FWHUB-48 part 3 is open) */
    run("safety_uid 9");
    run("safety_tier 1 1");
    run("safety_attach");
    for (int ch = 0; ch < 4; ch++) { char c[32]; (void)snprintf(c, sizeof c, "safety_imp %d 5000", ch); run(c); }   /* every contact in contact */
    run("stim_add 0 3 5 5");
    run("stim_add 1 13 15 5");
}

static void hub_run_ms(unsigned ms)
{
    char c[32];
    (void)snprintf(c, sizeof c, "hub_run %u", ms);
    run(c);
}

static bool runner_is(const char *name)
{
    char want[48];
    (void)snprintf(want, sizeof want, "\"runner\":\"%s\"", name);
    return strstr(last_with("\"ev\":\"hub_state\""), want) != NULL;
}

static unsigned active_mask(void) { return (unsigned)field("\"ev\":\"hub_state\"", "\"active_mask\":"); }
static double   elapsed(void)     { return field("\"ev\":\"hub_state\"", "\"elapsed_ms\":"); }

/* The visual goggles' session as the hub starts it: the module present, the protocol signed and written, the hub run for the start gate. */
static void start_visual(unsigned duration_ms)
{
    hardware();
    run("vis_add 1 1 1");
    run("hub_boot");
    char *hex = strdup(golden("visual"));
    if (duration_ms != 0U) { patch_duration(hex, duration_ms); }
    upload(hex, 0);
    free(hex);
    hub_run_ms(1500);
}

/* @verifies REQ-SIMFW-23#a */
static void test_the_boot_path_brings_up_the_five_tasks_and_the_heartbeat_reaches_the_safety_mcu(void)
{
    hardware();
    run("hub_boot");
    check(count2("\"cmd\":\"hub_boot\"", "\"booted\":true") == 1 && count("\"tasks\":5") >= 1, "the hub's own boot ran and started its scheduler with five tasks");
    check(np_sim_kernel_task_count() == 5U, "np_hub_control_app_main created five tasks");
    check(strcmp(np_sim_kernel_task_name(0), "SafetyBeat") == 0 && np_sim_kernel_task_prio(0) == 4U &&
          strcmp(np_sim_kernel_task_name(1), "HubCtrl") == 0 && np_sim_kernel_task_prio(1) == 3U &&
          strcmp(np_sim_kernel_task_name(2), "ProtoRx") == 0 && np_sim_kernel_task_prio(2) == 2U &&
          strcmp(np_sim_kernel_task_name(4), "ModDetect") == 0 && np_sim_kernel_task_prio(4) == 1U,
          "they are the device's, at the device's priorities");
    check(count2("\"ev\":\"result\"", "\"admits\":true") >= 1, "the boot check let sessions in (the factory-reset check, the log backend and the registry scan ran in the device's order)");
    check(count("\"ev\":\"hub_led\"") >= 1 && strstr(last_with("\"ev\":\"hub_led\""), "\"led\":\"idle\"") != NULL, "the status LED was set idle at the end of the boot path");
    hub_run_ms(3000);
    check(np_safety_spi_get_tier() == NP_TIER_T1, "the hub's own heartbeat task exchanged frames with the safety MCU: the tier it reports is T1");
    check(runner_is("idle"), "and with nothing loaded the runner is idle");
    run("hub_status");
    check(strstr(last_with("\"name\":\"ProtoRx\""), "\"state\":\"semaphore\"") != NULL, "task_protocol_rx is blocked on the transport, as on the device");
    run("safety_run 200 0");
    check(strstr(last_with("\"ev\":\"error\""), "heartbeat task is running") != NULL, "a second heartbeat source (safety_run) is refused while the hub's task beats");
}

/* @verifies REQ-SIMFW-23#b */
static void test_a_loaded_protocol_starts_a_session_that_the_runner_steps(void)
{
    start_visual(0U);
    int st, why;
    check_frame(&st, &why);
    check(st == 1, "task_protocol_rx accepted the TEST-key-signed golden protocol (the upload check frame says ACCEPTED)");
    check(runner_is("running"), "np_runner_run started: the runner is running");
    check(strstr(last_with("\"ev\":\"hub_led\""), "\"led\":\"session\"") != NULL, "and the status LED says session");
    check((active_mask() & (1U << NP_MOD_VISUAL)) != 0U, "the runner's own progress frame names the visual command active");
    /* The session clock starts when the MCU has verified the signature (REQ-FWHUB-18): at least five heartbeats after the run began
     * (three to see the session start, two for the verdict), so no command is late by the handshake's length. */
    check(elapsed() > 0.0 && elapsed() <= 1500.0 - 4.0 * NP_SAFETY_HEARTBEAT_MS,
          "elapsed session time is the runner's own, on the virtual clock, from the signature's verdict");
    printf("  (elapsed %.0f ms after 1500 virtual ms)\n", elapsed());
    check(count2("\"id\":\"visual:0\"", "\"op\":\"vis_led_set\"") >= 1, "the hub's visual driver commanded the goggles through the seam");
    const double before = elapsed();
    hub_run_ms(1000);
    check(elapsed() >= before + 990.0 && elapsed() <= before + 1010.0, "a second of virtual time is a second of session time");
}

/* @verifies REQ-SIMFW-23#d */
static void test_a_pause_a_resume_and_a_stop_reach_the_runner_and_the_lease_is_released(void)
{
    start_visual(0U);
    run("gatt_write 26 01");
    check(strstr(last_with("\"ev\":\"gatt_write\""), "\"att\":0") != NULL, "a pause written to the hub's own characteristic was accepted");
    hub_run_ms(1000);
    check(runner_is("paused"), "the runner paused");
    const double at_pause = elapsed();
    hub_run_ms(2000);
    check(elapsed() == at_pause, "session time stood still while paused");
    run("gatt_write 26 02");
    hub_run_ms(1500);
    check(runner_is("running") && elapsed() > at_pause, "a resume was accepted and the session ran on");
    run("gatt_write 15 01");
    hub_run_ms(500);
    check(runner_is("stopping"), "a stop moved the runner to stopping (its 5 s shutdown wait; every enable request was withdrawn first)");
    hub_run_ms(5500);
    check(runner_is("fault"), "then the runner ended in the state the device's runner gives any abort, a stop included (np_runner_run_tests.c pins it)");
    check(strstr(last_with("\"ev\":\"hub_led\""), "\"led\":\"idle\"") != NULL && count2("\"ev\":\"hub_led\"", "\"led\":\"fault\"") == 0,
          "but a stop is not a fault: the LED went back to idle and never showed red (REQ-FWHUB-85, OI-PRIV-37)");
    check(active_mask() == 0U, "nothing is active");
    /* The lease: a second protocol is taken in only because np_runner_run released it. */
    upload(golden("visual"), 0);
    hub_run_ms(1500);
    int st, why;
    check_frame(&st, &why);
    check(st == 1 && runner_is("running"), "the lease was released at the session's end: a second protocol loaded and started");
}

/* @verifies REQ-SIMFW-23#d */
static void test_a_session_that_reaches_its_length_completes_and_releases_the_lease(void)
{
    start_visual(4000U);
    check(runner_is("running"), "a 4 s protocol is running at 1.5 s");
    hub_run_ms(9000);   /* the signature handshake (about 1 s), 2.5 s more to its length, then the runner's own 5 s shutdown wait */
    check(runner_is("complete"), "it ran to its length and the runner reports complete");
    check(strstr(last_with("\"ev\":\"hub_led\""), "\"led\":\"idle\"") != NULL, "and the LED went back to idle");
    check(elapsed() >= 3990.0 && elapsed() <= 4010.0, "the length it reports is the length it ran, on the virtual clock");
    upload(golden("visual"), 0);
    hub_run_ms(1500);
    check(runner_is("running"), "the lease was released: the next protocol started");
}

/* @verifies REQ-SIMFW-23#d */
static void test_a_second_protocol_is_refused_while_a_session_holds_the_lease(void)
{
    start_visual(0U);
    upload(golden("visual"), 0);
    hub_run_ms(500);
    int st, why;
    check_frame(&st, &why);
    check(st == 2 && why == -(int)NP_HUB_ERR_SESSION_ACTIVE, "the second protocol was refused by the hub: the lease is held (SESSION_ACTIVE)");
    check(runner_is("running"), "and the first session was not disturbed");
}

/* @verifies REQ-SIMFW-23#e */
static void test_a_protocol_with_a_bad_signature_starts_nothing(void)
{
    hardware();
    run("vis_add 1 1 1");
    run("hub_boot");
    upload(golden("visual"), 1);
    hub_run_ms(1500);
    int st, why;
    check_frame(&st, &why);
    check(st == 2 && why == -(int)NP_HUB_ERR_BAD_SIGNATURE, "the hub refused a flipped signature bit as BAD_SIGNATURE");
    check(runner_is("idle") && count2("\"ev\":\"hub_led\"", "\"led\":\"session\"") == 0, "no session started and the LED never said session");
    upload(golden("visual"), 0);
    hub_run_ms(1500);
    check_frame(&st, &why);
    check(st == 1 && runner_is("running"), "the refusal left the lease free: a good protocol then started");
}

/* @verifies REQ-SIMFW-23#e */
static void test_a_boot_that_refused_data_refuses_every_protocol(void)
{
    hardware();
    run("vis_add 1 1 1");
    run("hub_boot refuse");
    check(count2("\"cmd\":\"hub_boot\"", "\"admits\":false") == 1, "the device's own factory-reset boot check could not read Config, so the log backend refused sessions");
    upload(golden("visual"), 0);
    hub_run_ms(1500);
    int st, why;
    check_frame(&st, &why);
    check(st == 2 && why == -(int)NP_HUB_ERR_BOOT_REFUSED, "a correctly signed protocol is refused as BOOT_REFUSED");
    check(runner_is("idle"), "and no session started");
}

/* @verifies REQ-SIMFW-23#f */
/* @verifies REQ-FWHUB-18 */
static void test_the_safety_mcu_grants_the_line_on_the_signature_the_hub_sends_itself(void)
{
    start_visual(0U);
    check(count2("\"id\":\"visual:0\"", "\"op\":\"vis_led_set\"") >= 1, "the hub commanded the goggles");
    check((np_safety_spi_get_requested_mask() & 0x100U) != 0U, "and its driver requested the visual enable");
    check(np_sim_safety_line_enabled(LINE_VIS) && (np_safety_spi_get_granted_mask() & 0x100U) != 0U,
          "with no test aid: the hub's runner sent the descriptor's own signature, the MCU verified it and asserted the line (OI-SIMFW-74)");
    check((np_safety_spi_get_status() & 0x80U) == 0U, "and SIG_PENDING is clear");
    run("safety_sig bad");
    hub_run_ms(1000);
    check(!np_sim_safety_line_enabled(LINE_VIS) && (np_safety_spi_get_status() & 0x01U) != 0U,
          "a bad signature: the MCU faults and cuts the line");
    check(runner_is("stopping") || runner_is("fault"), "and the hub's own heartbeat task posted the fault, so the runner aborted the session");
}

/* @verifies REQ-SIMFW-23#f */
/* @verifies REQ-FWHUB-18 */
static void test_a_protocol_signed_with_another_key_is_refused_by_the_safety_mcu(void)
{
    /* hardware(), but with an MCU whose OTP root is not the key that signed the protocol (OTP is written once, so not after it). */
    np_sim_set_sink(capture);
    np_sim_use_real_clock();
    np_simh_init();
    run("safety_root 7");
    run("safety_uid 9");
    run("safety_tier 1 1");
    run("safety_attach");
    for (int ch = 0; ch < 4; ch++) { char c[32]; (void)snprintf(c, sizeof c, "safety_imp %d 5000", ch); run(c); }
    run("vis_add 1 1 1");
    run("hub_boot");
    upload(golden("visual"), 0);
    hub_run_ms(3000);
    check(!np_sim_safety_line_enabled(LINE_VIS) && (np_safety_spi_get_granted_mask() & 0x100U) == 0U,
          "the hub accepted the protocol, the MCU did not: no line is granted");
    check(!runner_is("running"), "and the runner did not keep running a session the MCU refused");
}

/* hardware(), but the safety MCU's own key list is empty: no earlier pairing left a key in it, and no test aid puts one there. */
static void hardware_with_no_enrolled_key(void)
{
    np_sim_set_sink(capture);
    np_sim_use_real_clock();
    np_simh_init();
    run("safety_uid 9");
    run("safety_tier 1 1");
    run("safety_attach");
    for (int ch = 0; ch < 4; ch++) { char c[32]; (void)snprintf(c, sizeof c, "safety_imp %d 5000", ch); run(c); }
    run("vis_add 1 1 1");
    run("hub_boot");
}

/* @verifies REQ-FWHUB-108#b */
/* @verifies REQ-FWHUB-108#e */
static void test_a_key_enrolled_through_the_mcu_window_lets_the_paired_app_run_a_protocol(void)
{
    hardware_with_no_enrolled_key();
    uint8_t flags = 0U, count = 0U, result = 0U;
    run("safety_key_action 1");                     /* the person at the helmet: the MCU senses it on its own input */
    hub_run_ms(200);
    run("safety_key_action 0");
    run("proto_enrol");                             /* the end of pairing: the hub tells the MCU, through its own sender */
    hub_run_ms(1000);
    check(np_safety_spi_get_key_report(&flags, &count, &result) && count == 1U && result == NP_SAFETY_KEY_RESULT_OK &&
          (flags & NP_SAFETY_KEY_FLAG_WINDOW_OPEN) == 0U,
          "the MCU took the paired app's key in the window its action opened, and the window closed at that key");
    upload(golden("visual"), 0);
    hub_run_ms(3000);
    check(np_sim_safety_line_enabled(LINE_VIS) && (np_safety_spi_get_granted_mask() & 0x100U) != 0U && runner_is("running"),
          "with no test aid: the hub verified against the paired app's key, the MCU against the key it enrolled, and the line is granted");
}

/* @verifies REQ-FWHUB-108#b */
/* @verifies REQ-FWHUB-108#e */
static void test_with_no_action_at_the_helmet_the_mcu_takes_no_key_and_grants_nothing(void)
{
    hardware_with_no_enrolled_key();
    uint8_t flags = 0U, count = 0U, result = 0U;
    run("proto_enrol");                             /* the hub asks, but nobody acted at the helmet */
    hub_run_ms(1000);
    check(np_safety_spi_get_key_report(&flags, &count, &result) && count == 0U && result == NP_SAFETY_KEY_RESULT_NO_WINDOW,
          "the MCU refused the key: no window was open");
    upload(golden("visual"), 0);
    hub_run_ms(3000);
    check(!np_sim_safety_line_enabled(LINE_VIS) && (np_safety_spi_get_granted_mask() & 0x100U) == 0U,
          "the hub accepted the paired app's protocol, but the MCU holds no key for it: no line is granted");
    check(!runner_is("running"), "and the runner did not keep running a session the MCU refused");
}

/* @verifies REQ-FWHUB-76#c */
static void test_a_protocol_from_an_unpaired_app_is_refused_by_the_hub(void)
{
    hardware();
    run("vis_add 1 1 1");
    run("hub_boot");
    run("proto_unpair");
    upload(golden("visual"), 0);
    hub_run_ms(1500);
    int st, why;
    check_frame(&st, &why);
    check(st == 2 && why == -(int)NP_HUB_ERR_BAD_SIGNATURE,
          "the app's key is in no pairing entry: the hub refused its protocol as BAD_SIGNATURE, though the MCU still holds the key");
    check(runner_is("idle") && !np_sim_safety_line_enabled(LINE_VIS), "and nothing started");
}

/* @verifies REQ-SIMFW-23#f */
static void test_an_electrical_line_is_granted_once_its_declarations_follow_the_session_start(void)
{
    hardware();
    run("hub_boot");
    upload(golden("tdcs"), 0);
    hub_run_ms(4000);
    run("safety_status");
    check(runner_is("running") && count2("\"id\":\"stim_pair:1\"", "\"op\":\"stim_dc_ramp\"") >= 1, "the hub's tDCS driver commanded the pair (a ramp)");
    check((np_safety_spi_get_granted_mask() & 0x40U) != 0U && np_sim_safety_line_enabled(2),
          "the declarations now go after the MCU's session-start reset, so the MCU grants the tDCS line (OI-SIMFW-74)");
}

/* @verifies REQ-SIMFW-23#c */
static void test_a_run_repeats_exactly(void)
{
    /* Two children run the same session; each reports its (time relative to boot, runner, elapsed) rows through a pipe; the parent compares. */
    int fd[2][2];
    char out[2][8192];
    for (int k = 0; k < 2; k++) {
        if (pipe(fd[k]) != 0) { check(0, "a pipe"); return; }
        fflush(stdout);
        const pid_t pid = fork();
        if (pid == 0) {
            close(fd[k][0]);
            start_visual(3000U);
            hub_run_ms(2500);
            run("gatt_write 26 01");
            hub_run_ms(1000);
            run("gatt_write 26 02");
            hub_run_ms(5000);
            char digest[8192];
            size_t n = 0U;
            double t0 = -1.0;
            for (int i = 0; i < g_cap_n && n + 160U < sizeof digest; i++) {
                if (strstr(g_cap[i], "\"ev\":\"hub_state\"") == NULL) { continue; }
                const char *tp = strstr(g_cap[i], "\"t\":");
                const char *rp = strstr(g_cap[i], "\"runner\":\"");
                const char *ep = strstr(g_cap[i], "\"elapsed_ms\":");
                if (tp == NULL || rp == NULL || ep == NULL) { continue; }
                double t = atof(tp + 4);
                if (t0 < 0.0) { t0 = t; }
                char runner[16];
                (void)sscanf(rp + 10, "%15[^\"]", runner);
                n += (size_t)snprintf(digest + n, sizeof digest - n, "%.0f %s %.0f;", t - t0, runner, atof(ep + 13));
            }
            (void)write(fd[k][1], digest, n);
            _exit(0);
        }
        close(fd[k][1]);
        ssize_t got = read(fd[k][0], out[k], sizeof out[k] - 1U);
        out[k][got > 0 ? got : 0] = '\0';
        int st = 0;
        (void)waitpid(pid, &st, 0);
    }
    check(strlen(out[0]) > 200U && strcmp(out[0], out[1]) == 0, "two runs of one session (start, pause, resume, completion) report the same states at the same virtual times");
}


/* A completed 3 s visual session, so the partitions hold what the hub's own logger wrote. */
static void run_a_short_session(void)
{
    start_visual(3000U);
    hub_run_ms(9000);   /* 1.5 s already run, then the length and the runner's own 5 s shutdown wait */
}

/* @verifies REQ-SIMFW-25#a */
static void test_each_partition_is_a_sparse_file_nobody_can_name_in_the_devices_geometry(void)
{
    run_a_short_session();
    check(runner_is("complete"), "a session ran to its length");
    const struct { np_sim_store_t which; const char *name; uint64_t bytes; } want[] = {
        { NP_SIM_STORE_CONFIG, "Config", (uint64_t)NP_LFS_CFG_BLOCK_SIZE * NP_LFS_CFG_BLOCK_COUNT },
        { NP_SIM_STORE_UHDR,   "UHDR",   (uint64_t)NP_LFS_LOG_UHDR_BLOCK_COUNT * NP_LFS_LOG_BLOCK_SIZE },
        { NP_SIM_STORE_SHDR,   "SHDR",   (uint64_t)NP_LFS_LOG_SHDR_BLOCK_COUNT * NP_LFS_LOG_BLOCK_SIZE },
    };
    for (unsigned i = 0U; i < 3U; i++) {
        np_sim_store_info_t in;
        char name[128];
        (void)snprintf(name, sizeof name, "%s: a mounted partition backed by a file of exactly the instance's size", want[i].name);
        check(np_sim_storage_info(want[i].which, &in) && in.up && in.apparent_bytes == want[i].bytes, name);
        (void)snprintf(name, sizeof name, "%s: the file has no name (unlinked) and only its owner can read or write it (0600)", want[i].name);
        check(in.nlink == 0U && in.mode == 0600U, name);
        (void)snprintf(name, sizeof name, "%s: it is sparse: under 64 MiB is allocated for a partition of up to 6.9 GiB", want[i].name);
        check(in.allocated_bytes < 64ULL * 1024ULL * 1024ULL, name);
    }
}

/* A name that is not 32 hex digits lists as an all-zero ID; a drawn ID is never one repeated byte (REQ-FWHUB-121 (c)). */
static bool id_is_drawn(const uint8_t id[NP_LOG_UHDR_SESSION_ID_LEN])
{
    for (unsigned i = 1U; i < NP_LOG_UHDR_SESSION_ID_LEN; i++) {
        if (id[i] != id[0]) { return true; }
    }
    return false;
}

/* Where `id` is in a listing, or -1.  Files list in littlefs's directory order, which a random name does not tie to the
 * order the sessions ran in. */
static int index_of(uint8_t (*ids)[NP_LOG_UHDR_SESSION_ID_LEN], unsigned n, const uint8_t *id)
{
    for (unsigned i = 0U; i < n; i++) {
        if (memcmp(ids[i], id, NP_LOG_UHDR_SESSION_ID_LEN) == 0) { return (int)i; }
    }
    return -1;
}

/* @verifies REQ-SIMFW-25#b REQ-FWHUB-121#a,e */
static void test_a_sessions_records_are_in_the_partition_files_and_come_back_from_them(void)
{
    run_a_short_session();
    uint8_t  ids[4][NP_LOG_UHDR_SESSION_ID_LEN];
    uint32_t sizes[4];
    check(np_sim_storage_uhdr_sessions(ids, sizes, 4U) == 1U && sizes[0] > 0U, "the hub's logger left one UHDR session file with bytes in it");
    uint8_t held[NP_LOG_UHDR_SESSION_ID_LEN];
    check(id_is_drawn(ids[0]) && np_log_session_uhdr_id(held) && memcmp(held, ids[0], sizeof held) == 0,
          "the file is named, in 32 hex digits, by the random ID the logger drew for the session, not by the session count");
    uint32_t shdr = 0U;
    check(np_sim_storage_shdr_size(&shdr) && shdr > 0U, "and bytes in the one SHDR log file");
    uint8_t head[16];
    uint32_t got = 0U;
    check(np_sim_storage_uhdr_read(ids[0], 0U, head, sizeof head, &got) && got == sizeof head, "the UHDR file's first bytes read back");
    const uint32_t uhdr_before = sizes[0], shdr_before = shdr;
    (void)np_log_hal_part_close(NP_LOG_PART_SHDR);
    check(np_sim_storage_remount_log(NP_SIM_STORE_UHDR) && np_sim_storage_remount_log(NP_SIM_STORE_SHDR),
          "both log instances unmount and mount again: littlefs's RAM state is gone");
    uint32_t after_u[4], after_s = 0U;
    uint8_t  after_ids[4][NP_LOG_UHDR_SESSION_ID_LEN];
    check(np_sim_storage_uhdr_sessions(after_ids, after_u, 4U) == 1U && after_u[0] == uhdr_before &&
          memcmp(after_ids[0], ids[0], NP_LOG_UHDR_SESSION_ID_LEN) == 0 &&
          np_sim_storage_shdr_size(&after_s) && after_s == shdr_before, "and the same files with the same sizes come back: what the hub logged is in the file");
}

/* @verifies REQ-SIMFW-25#b REQ-FWHUB-121#a */
static void test_a_second_session_gets_its_own_uhdr_file_and_the_shdr_log_grows(void)
{
    run_a_short_session();
    uint8_t  i1[4][NP_LOG_UHDR_SESSION_ID_LEN];
    uint32_t s1[4], shdr1 = 0U;
    check(np_sim_storage_uhdr_sessions(i1, s1, 4U) == 1U && np_sim_storage_shdr_size(&shdr1), "one session so far");
    upload(golden("visual"), 0);
    hub_run_ms(1500);
    check(runner_is("running"), "a second protocol was taken in after the first completed");
    run("gatt_write 15 01");
    hub_run_ms(7000);
    uint8_t  i2[4][NP_LOG_UHDR_SESSION_ID_LEN];
    uint32_t s2[4], shdr2 = 0U;
    check(np_sim_storage_uhdr_sessions(i2, s2, 4U) == 2U, "the second session is a second UHDR file");
    const int first  = index_of(i2, 2U, i1[0]);
    const int second = (first == 0) ? 1 : 0;
    check(first >= 0 && s2[first] == s1[0], "the first file is as it was: a closed session file is never written again");
    uint8_t held[NP_LOG_UHDR_SESSION_ID_LEN];
    check(first >= 0 && id_is_drawn(i2[second]) && memcmp(i2[second], i1[0], NP_LOG_UHDR_SESSION_ID_LEN) != 0 &&
          np_log_session_uhdr_id(held) && memcmp(held, i2[second], sizeof held) == 0,
          "the second file is named by a new random ID, the one the logger now holds");
    check(np_sim_storage_shdr_size(&shdr2) && shdr2 > shdr1, "the SHDR log, one file for the device, grew");
}

/* @verifies REQ-SIMFW-25#c */
static void test_the_session_count_and_the_module_map_are_kept_in_the_config_file(void)
{
    run_a_short_session();
    uint32_t n = 99U;
    check(np_session_count_load(&n) == NP_HUB_OK && n == 1U, "the device's session count in the Config partition is 1 after one session");
    np_cfg_store_unmount();
    check(np_cfg_store_mount() == NP_HUB_OK, "the Config instance unmounts and mounts again");
    n = 99U;
    check(np_session_count_load(&n) == NP_HUB_OK && n == 1U, "and the count comes back from the file");
    check(np_module_map_persist() == NP_HUB_OK, "the module map persists through the device's own np_hexmap_nvram.c");
    static uint8_t blob[16384];
    size_t len = 0U;
    const np_hub_status_t rr = np_hexmap_nvram_read(blob, sizeof blob, &len);
    printf("  (module map blob read: code %d, %zu bytes)\n", (int)rr, len);
    check(rr == NP_HUB_OK && len > 0U && np_module_map_blob_verify(blob, len),
          "and reads back as a blob the module map's own check accepts");
}

/* @verifies REQ-FWHUB-123#e */
static void test_the_session_counts_copy_is_kept_in_a_file_beside_the_shdr_log(void)
{
    run_a_short_session();
    uint32_t copy = 99U;
    check(np_log_backend_count_load(&copy) == NP_HUB_OK && copy == 1U,
          "the twin saves the session count beside the SHDR log too: the copy holds 1 after one session");
    uint32_t shdr_before = 0U;
    check(np_sim_storage_shdr_size(&shdr_before) && shdr_before > 0U, "and the SHDR log file holds the session's records");
    (void)np_log_hal_part_close(NP_LOG_PART_SHDR);
    check(np_sim_storage_remount_log(NP_SIM_STORE_SHDR), "the SHDR log instance unmounts and mounts again: littlefs's RAM state is gone");
    copy = 99U;
    uint32_t shdr_after = 0U;
    check(np_log_backend_count_load(&copy) == NP_HUB_OK && copy == 1U && np_sim_storage_shdr_size(&shdr_after) &&
          shdr_after == shdr_before,
          "and the copy comes back from its own file, the log file beside it unchanged");
}

/* @verifies REQ-SIMFW-25#d */
static void test_a_medium_that_cannot_be_made_refuses_the_boot(void)
{
    hardware();
    check(setenv("TMPDIR", "/nonexistent-np-sim-dir", 1) == 0, "the system temporary directory is one that does not exist");
    run("hub_boot");
    check(count2("\"cmd\":\"hub_boot\"", "\"booted\":true") == 0 && !result_code_is(0), "the hub is not booted: the twin does not fall back to a medium held only in memory");
    run("hub_run 100");
    check(strstr(last_with("\"ev\":\"error\""), "not running") != NULL, "and no hub runs");
}

/* @verifies REQ-SIMFW-25#e */
static void test_map3_rows_round_trip_and_a_damaged_header_is_refused_whole(void)
{
    /* Map 3 is the per-module running-total record (NP-FW-NVRAM-001 §8.5); its
     * integrity is the store's envelope, so the codec's own refusal is of a header
     * it cannot read, and it refuses the record whole. */
    static uint8_t rec[NP_MU_TILE_TABLE_BYTES];
    np_mu_row_t in[3];
    memset(in, 0, sizeof in);
    for (unsigned i = 0U; i < 3U; i++) {
        uint8_t uid[NP_MU_ID_LEN] = { 0xA5U, (uint8_t)i, 0, 0, 0, 0, 0, 0 };
        in[i].key = np_mu_key_uid(uid);
        in[i].sessions_present = i + 1U;
        in[i].ch_on_s[2] = 1000U * (i + 1U);            /* a per-channel total (OI-NVRAM-23) */
    }
    np_mu_encode(NP_MU_TABLE_TILES, in, 3U, rec);
    np_mu_row_t out[NP_MU_MAX_ROWS];
    size_t n = 0U;
    check(np_mu_decode(NP_MU_TABLE_TILES, rec, out, NP_MU_MAX_ROWS, &n) && n == 3U && out[2].ch_on_s[2] == 3000U
          && out[1].sessions_present == 2U, "three module rows decode back, every total intact");
    rec[1] = 1U;                                        /* a row length no version has */
    n = 0U;
    check(!np_mu_decode(NP_MU_TABLE_TILES, rec, out, NP_MU_MAX_ROWS, &n) && n == 0U,
          "a damaged header is refused whole: nothing is misread");
}

/* @verifies REQ-SIMFW-25#e */
static void test_a_socket_poll_stops_at_the_unrouted_register_tunnel_and_fails_closed(void)
{
    hardware();
    run("add 0 34.0");
    g_cap_n = 0;
    bool changed = false;
    const np_hub_status_t rc = np_hexmap_poll_socket(0U, &changed);
    check(rc != NP_HUB_OK, "the device's own poll of a socket returns an error: the smart-module register tunnel has no route in the twin");
    check(count2("\"ev\":\"unrouted\"", "np_pbm_hal_i2c_read") >= 1, "and the twin reports the unrouted read, as it does every seam with no route");
}

/* The device's own host-build accessors of np_uhdr_key.c (its header declares none). */
extern uint32_t              np_uhdr_host_mount_count(void);
extern const uint8_t        *np_uhdr_host_last_mounted_key(void);
extern const np_ukmd_record_t *np_uhdr_host_config(void);

/* The key scheme needs no modules: the event sink and a fresh harness. */
static void key_scheme(void)
{
    np_sim_set_sink(capture);
    np_sim_use_real_clock();
    np_simh_init();
    g_cap_n = 0;
}

/* @verifies REQ-SIMFW-26#a */
static void test_the_key_lifecycle_runs_from_the_devices_own_source_on_synthetic_credentials(void)
{
    key_scheme();
    g_cap_n = 0;
    run("uhdr_key status");
    check(count2("\"ev\":\"uhdr_key\"", "\"provisioned\":false") == 1, "before provisioning the scheme holds no key");
    run("uhdr_key provision 3");
    check(count2("\"cmd\":\"provision\"", "\"status\":\"ok\"") == 1 && count2("\"cmd\":\"provision\"", "\"unlocked\":true") == 1,
          "the device's own provision mints a key and leaves the partition unlocked");
    check(np_uhdr_host_mount_count() == 1U, "the UHDR mount seam was called once, with the key");
    run("uhdr_key background");
    check(count2("\"cmd\":\"background\"", "\"unlocked\":false") == 1, "background locks it again");
    run("uhdr_key unlock 3");
    check(count2("\"cmd\":\"unlock\"", "\"status\":\"ok\"") == 1 && np_uhdr_host_mount_count() == 2U, "the same credential unlocks it and mounts the partition again");
}

/* @verifies REQ-SIMFW-26#b */
static void test_a_wrong_credential_is_refused_and_mounts_nothing(void)
{
    key_scheme();
    run("uhdr_key provision 3");
    run("uhdr_key background");
    const uint32_t mounts = np_uhdr_host_mount_count();
    g_cap_n = 0;
    run("uhdr_key unlock 4");
    check(count2("\"cmd\":\"unlock\"", "\"status\":\"auth\"") == 1, "a wrong credential fails the tag check, as the device's own code decides");
    check(count2("\"cmd\":\"unlock\"", "\"unlocked\":false") == 1 && np_uhdr_host_mount_count() == mounts, "it stays locked and the partition is not mounted");
    run("uhdr_key change 5");
    check(count2("\"cmd\":\"change\"", "\"status\":\"state\"") == 1, "a credential cannot be changed while locked");
}

/* @verifies REQ-SIMFW-26#c */
static void test_a_changed_credential_wraps_the_same_key_again(void)
{
    key_scheme();
    run("uhdr_key provision 3");
    uint8_t first[NP_UHDR_UKMD_LEN];
    memcpy(first, np_uhdr_host_last_mounted_key(), sizeof first);
    run("uhdr_key change 5");
    run("uhdr_key background");
    g_cap_n = 0;
    run("uhdr_key unlock 3");
    check(count2("\"cmd\":\"unlock\"", "\"status\":\"auth\"") == 1, "the old credential no longer opens it");
    run("uhdr_key unlock 5");
    check(count2("\"cmd\":\"unlock\"", "\"status\":\"ok\"") == 1, "the new credential does");
    check(memcmp(first, np_uhdr_host_last_mounted_key(), sizeof first) == 0, "and the partition is mounted with the SAME key, so no ciphertext was re-encrypted");
}

/* @verifies REQ-SIMFW-26#d */
static void test_no_event_carries_a_key_and_the_record_never_holds_it_plain(void)
{
    key_scheme();
    g_cap_n = 0;
    run("uhdr_key provision 7");
    run("uhdr_key background");
    run("uhdr_key unlock 7");
    check(count2("\"cmd\":\"provision\"", "\"record_is_wrapped\":true") == 1, "the stored record's wrapped field is not the key it wraps");
    check(count2("\"ev\":\"uhdr_key\"", "\"model\":\"host-model-not-cryptography\"") == 3, "every event says the scheme's primitives are the device's host model, not cryptography");
    char hex[3];
    int leaked = 0;
    const uint8_t *k = np_uhdr_host_last_mounted_key();
    for (int i = 0; i < g_cap_n; i++) {
        if (strstr(g_cap[i], "\"ev\":\"uhdr_key\"") == NULL) { continue; }
        for (int b = 0; b + 4 <= (int)NP_UHDR_UKMD_LEN; b += 4) {
            char probe[9];
            for (int j = 0; j < 4; j++) { (void)snprintf(hex, sizeof hex, "%02x", k[b + j]); probe[2 * j] = hex[0]; probe[2 * j + 1] = hex[1]; }
            probe[8] = '\0';
            if (strstr(g_cap[i], probe) != NULL) { leaked = 1; }
        }
    }
    check(leaked == 0, "no event carries any four bytes of the key, in hex");
}

/* The shared Rust core's golden reset blob, by its vector name (common/testdata/reset-blob-golden.json, REQ-FWHUB-101 (c)). */
static char g_reset_hex[4096];
static const char *reset_golden(const char *name)
{
    static char buf[1 << 16];
    FILE *f = fopen(NP_SIM_RESET_GOLDEN_JSON, "r");
    if (f == NULL) { return NULL; }
    const size_t n = fread(buf, 1U, sizeof buf - 1U, f);
    fclose(f);
    buf[n] = '\0';
    char key[64];
    (void)snprintf(key, sizeof key, "\"%s\": {", name);
    const char *at = strstr(buf, key);
    if (at == NULL || (at = strstr(at, "\"hex\": \"")) == NULL) { return NULL; }
    at += strlen("\"hex\": \"");
    const char *end = strchr(at, '"');
    if (end == NULL || (size_t)(end - at) >= sizeof g_reset_hex) { return NULL; }
    memcpy(g_reset_hex, at, (size_t)(end - at));
    g_reset_hex[end - at] = '\0';
    return g_reset_hex;
}

/* Write a framed blob to PROTOCOL_UPLOAD (8) over the GATT server, as the owner's app would, in writes of at most 200 bytes. */
static void gatt_upload(const char *hex)
{
    const size_t nbytes = strlen(hex) / 2U;
    char *stream = malloc(strlen(hex) + 9U);
    (void)snprintf(stream, strlen(hex) + 9U, "%02x%02x0000%s", (unsigned)(nbytes & 0xFFU), (unsigned)((nbytes >> 8) & 0xFFU), hex);
    const size_t total = strlen(stream);
    for (size_t i = 0U; i < total; i += 400U) {
        char w[512];
        const size_t take = (total - i) < 400U ? (total - i) : 400U;
        (void)snprintf(w, sizeof w, "gatt_write 8 %.*s", (int)take, stream + i);
        runl(w);
    }
    free(stream);
}

/* @verifies REQ-FWHUB-102#a,c */
static void test_a_reset_blob_is_routed_to_its_own_verifier_by_its_magic(void)
{
    hardware();
    run("hub_boot");
    const char *valid = reset_golden("valid");
    check(valid != NULL, "the shared core's golden reset blob is there");
    if (valid == NULL) { return; }
    char *hex = strdup(valid);
    g_cap_n = 0;
    runl("gatt_read 36 0");
    gatt_upload(hex);
    hub_run_ms(200);
    int st, why;
    check_frame(&st, &why);
    check(st == 2 && why == 47, "over encrypted BLE the device's own task_protocol_rx sends NPHR to the reset verifier, which refuses it at "
                                "step 4: no admin pairing exists (UNKNOWN_SIGNER, reason 47), not the descriptor path's BAD_MAGIC (4)");
    check(runner_is("idle"), "nothing reached the runner");
    g_cap_n = 0;
    {
        const size_t nbytes = strlen(hex) / 2U;
        char *stream = malloc(strlen(hex) + 9U);
        (void)snprintf(stream, strlen(hex) + 9U, "%02x%02x0000%s", (unsigned)(nbytes & 0xFFU), (unsigned)((nbytes >> 8) & 0xFFU), hex);
        const size_t total = strlen(stream);
        for (size_t i = 0U; i < total; i += 40U) {   /* proto_feed: the CDC path, 20 bytes a read */
            char w[96];
            (void)snprintf(w, sizeof w, "proto_feed %.*s", (int)((total - i) < 40U ? (total - i) : 40U), stream + i);
            runl(w);
        }
        free(stream);
    }
    hub_run_ms(200);
    check_frame(&st, &why);
    check(st == 2 && why == 46, "the same blob over CDC is refused at step 3 (TRANSPORT_REFUSED, reason 46)");
    free(hex);
}

/* @verifies REQ-SIMFW-26#e */
static void test_a_bad_command_is_refused_and_changes_nothing(void)
{
    key_scheme();
    g_cap_n = 0;
    run("uhdr_key provision 99");
    run("uhdr_key provision x");
    run("uhdr_key unlock");
    run("uhdr_key frobnicate");
    check(count2("\"ev\":\"error\"", "uhdr_key") == 4, "a number out of range, a word, a missing number and an unknown verb are each refused");
    check(np_uhdr_host_mount_count() == 0U, "and nothing was provisioned or mounted");
}

/* The hub's own tasks keep time on the hub's clock domain (NP-SIM-FW-001 §36).  Half the timeline's rate is a test input that makes the
 * mechanism show, not a tolerance of the hub's oscillator (REQ-SIMFW-22 (d)). */
/* @verifies REQ-SIMFW-22#b */
static void test_the_hubs_own_tasks_keep_time_on_the_hubs_clock(void)
{
    hardware();
    run("hub_boot");
    hub_run_ms(1000);
    np_sim_safety_info_t a, b;
    np_sim_safety_info(&a);
    const uint32_t h0 = np_sim_hub_now_ms();
    hub_run_ms(2000);
    np_sim_safety_info(&b);
    const unsigned exact_beats = b.heartbeat_frames - a.heartbeat_frames;
    check(np_sim_hub_now_ms() - h0 == 2000U, "with the hub's domain exact, 2000 timeline ms are 2000 of the hub's clock");
    run("clock_scenario hub_drift 1 2");
    np_sim_safety_info(&a);
    const uint32_t h1 = np_sim_hub_now_ms();
    hub_run_ms(2000);
    np_sim_safety_info(&b);
    const unsigned slow_beats = b.heartbeat_frames - a.heartbeat_frames;
    printf("      heartbeats in 2000 timeline ms: %u exact, %u with the hub at half rate\n", exact_beats, slow_beats);
    check(np_sim_hub_now_ms() - h1 == 1000U, "at half rate, 2000 timeline ms are 1000 of the hub's clock");
    check(exact_beats >= 9U && exact_beats <= 11U, "the hub's own heartbeat task beats every 200 ms of its clock: about ten in 2000 ms");
    check(slow_beats >= 4U && slow_beats <= 6U, "and at half rate about five in the same 2000 timeline ms: its delays are on its own clock");
}

int main(void)
{
    if (golden("visual") == NULL) { printf("FAIL: the golden descriptors were not found\n"); return 1; }
    in_child(test_the_boot_path_brings_up_the_five_tasks_and_the_heartbeat_reaches_the_safety_mcu);
    in_child(test_a_loaded_protocol_starts_a_session_that_the_runner_steps);
    in_child(test_a_pause_a_resume_and_a_stop_reach_the_runner_and_the_lease_is_released);
    in_child(test_a_session_that_reaches_its_length_completes_and_releases_the_lease);
    in_child(test_a_second_protocol_is_refused_while_a_session_holds_the_lease);
    in_child(test_a_protocol_with_a_bad_signature_starts_nothing);
    in_child(test_a_boot_that_refused_data_refuses_every_protocol);
    in_child(test_the_safety_mcu_grants_the_line_on_the_signature_the_hub_sends_itself);
    in_child(test_a_protocol_signed_with_another_key_is_refused_by_the_safety_mcu);
    in_child(test_a_key_enrolled_through_the_mcu_window_lets_the_paired_app_run_a_protocol);
    in_child(test_with_no_action_at_the_helmet_the_mcu_takes_no_key_and_grants_nothing);
    in_child(test_a_protocol_from_an_unpaired_app_is_refused_by_the_hub);
    in_child(test_an_electrical_line_is_granted_once_its_declarations_follow_the_session_start);
    in_child(test_a_run_repeats_exactly);
    in_child(test_each_partition_is_a_sparse_file_nobody_can_name_in_the_devices_geometry);
    in_child(test_a_sessions_records_are_in_the_partition_files_and_come_back_from_them);
    in_child(test_a_second_session_gets_its_own_uhdr_file_and_the_shdr_log_grows);
    in_child(test_the_session_count_and_the_module_map_are_kept_in_the_config_file);
    in_child(test_the_session_counts_copy_is_kept_in_a_file_beside_the_shdr_log);
    in_child(test_a_medium_that_cannot_be_made_refuses_the_boot);
    in_child(test_map3_rows_round_trip_and_a_damaged_header_is_refused_whole);
    in_child(test_a_socket_poll_stops_at_the_unrouted_register_tunnel_and_fails_closed);
    in_child(test_the_key_lifecycle_runs_from_the_devices_own_source_on_synthetic_credentials);
    in_child(test_a_wrong_credential_is_refused_and_mounts_nothing);
    in_child(test_a_changed_credential_wraps_the_same_key_again);
    in_child(test_no_event_carries_a_key_and_the_record_never_holds_it_plain);
    in_child(test_a_bad_command_is_refused_and_changes_nothing);
    in_child(test_a_reset_blob_is_routed_to_its_own_verifier_by_its_magic);
    in_child(test_the_hubs_own_tasks_keep_time_on_the_hubs_clock);
    if (g_failures == 0) { printf("ALL PASS (0 failures)\n"); return 0; }
    printf("%d FAILURES\n", g_failures);
    return 1;
}
