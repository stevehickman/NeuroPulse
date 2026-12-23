/*
 * The app's protocol upload, over the hub's own transport (NP-SIM-FW-001 §26, OI-SIMFW-38).
 *
 * What the real app does: it compiles a protocol (header, commands, a zeroed 64-byte signature slot: hubCompiler.ts), a signing service
 * fills the slot, and the app writes the framed bytes (a 4-byte little-endian length, then the blob) to the hub over BLE GATT or USB-C CDC.
 * The hub's transport (np_transport.c) reassembles them; task_protocol_rx takes the blob out, hashes it (np_upload_check.c, SWR-UP-01),
 * verifies and loads it (np_runner_load), and reports the verdict to the app as the 34-byte upload-check frame.
 *
 * What runs here is the device's own code: np_transport_feed, np_transport_take (which consumes the one-time upload challenge as it
 * takes the blob, REQ-FWHUB-97) and _release, np_upload_check_received and _result, and np_runner_load (the boot admission, the session lease,
 * np_protocol_verify_and_parse with the device-serial replay guard and the challenge check, then the tier, hardware-version, layout,
 * address and photic admissions).  A client reads the challenge as the app does, `gatt_read 36 0` (UPLOAD_CHALLENGE), and stamps it
 * into the header (bytes 107 to 122) before proto_sign; a blob without it is refused (NP_HUB_ERR_CHALLENGE, reason 45).  np_runner_run is not modelled (OI-SIMFW-45), so a load that succeeds does not
 * start a session and holds the lease: the verdict is the hub's own, the run is not.
 *
 * Commands (stdin, one line each):
 *   proto_sign <hex>   play the SIGNING SERVICE: sign an unsigned blob (zeroed signature slot) with the TEST protocol key; emits proto_signed
 *   proto_feed <hex>   write these bytes of the framed stream to the transport, as one BLE write or one CDC read would
 *   proto_pump         one pass of task_protocol_rx: take a complete blob, if any, hash it, then a factory-reset blob ("NPHR") to its own
 *                      verifier (np_reset_cmd_handle, REQ-FWHUB-102) and every other blob to np_runner_load; report the verdict
 *   proto_serial <hex> set the TEST device serial the replay guard compares with (32 bytes; 0x5a in every byte by default, UC-137)
 *   proto_boot admit|refuse  the boot decision: whether the device's config partition mounted and sessions are admitted
 *   proto_pair         pair the TEST app, whose protocol key is the TEST key (the default; the stand-in for pairing stage 2, OI-SIMFW-71)
 *   proto_unpair       clear the pairing table and keep the TEST app unpaired, so a protocol it signs is refused (OI-FWHUB-49)
 *   proto_enrol        the hub sends the safety MCU an ENROL of the TEST app's protocol key through its own np_safety_spi_send_proto_key, as
 *                      the end of pairing stage 2 will (OI-SIMFW-71, not built); the MCU takes it only in a window its own action opened
 *
 * The signing key is a TEST key whose seed is below (REQ-SIMFW-08); signing for the real service stays in Rust (CLAUDE.md §22) and is not
 * on this route (OI-SIMFW-41).  Nothing here is verification evidence (REQ-SIMFW-06).
 */
#include "np_sim_bus.h"
#include "np_sim_pbm_harness.h"
#include "np_sim_safety.h"

#include "np_gatt_server.h"
#include "np_layout_bind.h"
#include "np_log_backend.h"
#include "np_protocol.h"
#include "np_safety_spi.h"
#include "np_session_runner.h"
#include "np_transport.h"
#include "np_reset_cmd.h"
#include "np_pairing_table.h"
#include "np_token_cmd.h"
#include "np_profile_cmd.h"
#include "np_profile_open.h"

#include "FreeRTOS.h"
#include "event_groups.h"
#include "np_upload_check.h"

#include "monocypher-ed25519.h"
#include "np_crypto.h"      /* np_sha256: the service signs the SHA-256 of the signed portion (OI-FWHUB-48) */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The TEST protocol signing key's seed: 0xC0 + index, not the tier authority (0xA0 + index).  A choice, in unjustified-choices.md.
 * The hub verifies a protocol against the protocol keys of its paired apps (np_pairing_proto_keys, OI-FWHUB-49), and pairing stage 2,
 * which would add an app's entry, is not built (OI-SIMFW-71).  So the sim's hub pairs one TEST app whose protocol key is this key
 * (test_app_ensure below), standing in for stage 2.  A scenario in which the safety MCU must accept the hub's signature enrols this
 * same key in the MCU's own list, through the window its physical action opens (OI-FWHUB-48). */
#define PROTO_SEED_BASE 0xC0U

static uint8_t g_sk[64];
static uint8_t g_pk[32];
static bool    g_key_ready;

static void key_init(void)
{
    if (g_key_ready) { return; }
    uint8_t seed[32];
    for (unsigned i = 0U; i < 32U; i++) { seed[i] = (uint8_t)(PROTO_SEED_BASE + i); }
    crypto_ed25519_key_pair(g_sk, g_pk, seed);   /* wipes the seed */
    g_key_ready = true;
}

void np_sim_proto_pubkey(uint8_t pub[32])
{
    key_init();
    memcpy(pub, g_pk, 32);
}

/* The TEST app's X25519 key: any non-zero constant (the table refuses an all-zero one).  The sim runs no key agreement with it
 * (OI-SIMFW-71); it only names the entry. */
static const uint8_t TEST_APP_X25519[NP_PAIRING_KEY_LEN] = {
    0xD0, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
};

/* Whether the sim's hub holds the TEST app paired.  On by default, so a scenario that signs with proto_sign is granted as it was
 * before the hub verified against the table; proto_unpair turns it off, to show a protocol from an unpaired app refused. */
static bool g_test_app_wanted = true;

/* Pairs the TEST app (USER role, protocol key = the TEST key) unless it is paired already: the stand-in for pairing stage 2.
 * Idempotent, and run before each pre-boot load and once after hub_boot, because a storage bring-up formats Config new and a
 * factory reset erases it.  Before boot nothing may have bound the store, so the first call binds it (np_sim_storage_up, as
 * gatt_init would). */
static np_pairing_status_t test_app_ensure(void)
{
    if (!g_test_app_wanted) { return NP_PAIRING_OK; }
    key_init();
    if (!np_sim_hub_booted() && !np_sim_storage_is_up()) {
        if (np_sim_storage_up() != NP_HUB_OK) { return NP_PAIRING_ERR_STORE; }
    }
    np_pairing_status_t st = np_pairing_load();   /* what Config holds now */
    if (st != NP_PAIRING_OK) { return st; }
    if (np_pairing_is_proto_key(g_pk)) { return NP_PAIRING_OK; }
    return np_pairing_add(NP_PAIRING_ROLE_USER, TEST_APP_X25519, NULL, g_pk);
}

void np_sim_proto_hub_booted(void)
{
    np_pairing_status_t st = test_app_ensure();
    if (st != NP_PAIRING_OK) {
        np_sim_emit("{\"ev\":\"sim_note\",\"what\":\"the TEST app could not be paired (%d): every protocol is refused\"}", (int)st);
    }
}

/* Without hub_boot the harness is the hub's protocol task, and the runner is given an event group of the kernel model (np_sim_kernel.c); what
 * the runner posts to it is reported (xEventGroupSetBits), and no task consumes it, so a load holds the lease (the pre-boot path, UC-137).
 * After hub_boot the device's own task_protocol_rx takes the blob, and proto_pump and proto_boot are refused. */
static bool g_runner_inited;
static bool g_boot_decided;
static bool g_transport_inited;
static void np_runner_init_once(void)
{
    if (!g_runner_inited) { np_runner_init(xEventGroupCreate()); g_runner_inited = true; }
    if (!g_boot_decided) {      /* a boot nothing has decided: the simulator's default is a bound block device (UC-137) */
        (void)np_log_backend_init();
        g_boot_decided = true;
    }
}

/* The device serial the TEST device reports: 0x5a in every byte.  Not all zero: the hub's replay guard fails closed (REQ-FWHUB-90,
 * OI-PRIV-31 (NP-PRIV-ANALYSIS-004)), so a helmet whose serial is all zero refuses every protocol, and all zero is also what the app's
 * compiler writes when it has no serial.  A client stamps this serial into the header before signing, as the app stamps the
 * DEVICE_SERIAL it reads at link (the golden descriptors carry none: the bridge tests and np_sim_hub_run_tests stamp it).  A protocol
 * for another serial is refused, and proto_serial changes it (all zero shows an unprovisioned helmet).  UC-137. */
#define NP_SIM_TEST_SERIAL_BYTE 0x5AU
static uint8_t g_serial[NP_GATT_DEVICE_SERIAL_LEN];
static bool    g_serial_set;

np_hub_status_t np_sim_proto_serial(uint8_t *buf, size_t len)
{
    if (buf == NULL || len < NP_GATT_DEVICE_SERIAL_LEN) { return NP_HUB_ERR_INVALID_ARG; }
    if (!g_serial_set) { memset(g_serial, NP_SIM_TEST_SERIAL_BYTE, sizeof g_serial); g_serial_set = true; }
    memcpy(buf, g_serial, NP_GATT_DEVICE_SERIAL_LEN);
    return NP_HUB_OK;
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') { return c - '0'; }
    if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
    if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
    return -1;
}

/* Decodes a hex string into out; the length in bytes, or -1 if it is not whole hex or does not fit. */
static int unhex(const char *h, uint8_t *out, size_t cap)
{
    size_t n = strlen(h);
    if (n == 0U || (n % 2U) != 0U || n / 2U > cap) { return -1; }
    for (size_t i = 0U; i < n / 2U; i++) {
        int hi = hexval(h[2U * i]), lo = hexval(h[2U * i + 1U]);
        if (hi < 0 || lo < 0) { return -1; }
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return (int)(n / 2U);
}

static uint8_t g_buf[NP_HUB_PROTO_BLOB_MAX + NP_TRANSPORT_LEN_PREFIX];

static void bad(const char *cmd, const char *why)
{
    np_sim_emit("{\"ev\":\"error\",\"what\":\"%s: %s\"}", cmd, why);
}

static void transport_init_once(void)
{
    if (!g_transport_inited && !np_sim_hub_booted()) { np_transport_init(); g_transport_inited = true; }   /* the hub's own boot did it otherwise */
}

/* The device's np_transport_init() creates the blob-ready semaphore the transport waits on; the hub's boot calls it before the GATT service.  Without
 * hub_boot the harness does, once, and the GATT bring-up (np_sim_gatt.c) does it first so a write to 0x0008 can signal the waiting reader. */
void np_sim_transport_up(void) { transport_init_once(); }

bool np_simh_proto_line(const char *cmd, char *a)
{
    if (np_sim_hub_booted() && (strcmp(cmd, "proto_pump") == 0 || strcmp(cmd, "proto_boot") == 0)) {
        bad(cmd, "the hub's own tasks are running (task_protocol_rx takes the blob; the boot decided admission): use hub_run");
        return true;
    }
    if (strcmp(cmd, "proto_sign") == 0) {
        int n = (a != NULL) ? unhex(a, g_buf, NP_HUB_PROTO_BLOB_MAX) : -1;
        if (n < (int)(sizeof(np_proto_header_t) + NP_HUB_PROTO_SIG_LEN)) { bad(cmd, "needs the blob as hex, header and signature slot included"); return true; }
        key_init();
        size_t msg_len = (size_t)n - NP_HUB_PROTO_SIG_LEN;
        uint8_t digest[32];
        np_sha256(g_buf, (uint32_t)msg_len, digest);           /* the app signs the digest, which the hub and the safety MCU both check */
        crypto_ed25519_sign(&g_buf[msg_len], g_sk, digest, sizeof digest);
        char *hex = malloc((size_t)n * 2U + 1U);
        if (hex == NULL) { bad(cmd, "out of memory"); return true; }
        for (int i = 0; i < n; i++) { (void)snprintf(&hex[2 * i], 3U, "%02x", g_buf[i]); }
        np_sim_emit("{\"ev\":\"proto_signed\",\"len\":%d,\"hex\":\"%s\"}", n, hex);
        free(hex);
        return true;
    }
    if (strcmp(cmd, "proto_feed") == 0) {
        int n = (a != NULL) ? unhex(a, g_buf, sizeof g_buf) : -1;
        if (n < 0) { bad(cmd, "needs bytes as hex"); return true; }
        transport_init_once();
        np_hub_status_t rc = np_transport_feed(NP_TRANSPORT_SRC_CDC, g_buf, (size_t)n);   /* not the GATT path: a CDC read (REQ-FWHUB-102 (c)) */
        np_sim_emit("{\"ev\":\"result\",\"cmd\":\"proto_feed\",\"code\":%d,\"bytes\":%d}", (int)rc, n);
        return true;
    }
    if (strcmp(cmd, "proto_serial") == 0) {
        uint8_t tmp[NP_GATT_DEVICE_SERIAL_LEN];
        int n = (a != NULL) ? unhex(a, tmp, sizeof tmp) : -1;
        if (n != (int)NP_GATT_DEVICE_SERIAL_LEN) { bad(cmd, "needs the device serial as hex, whole"); return true; }
        memcpy(g_serial, tmp, sizeof g_serial);
        g_serial_set = true;
        np_sim_emit("{\"ev\":\"result\",\"cmd\":\"proto_serial\",\"code\":0}");
        return true;
    }
    if (strcmp(cmd, "proto_pair") == 0 || strcmp(cmd, "proto_unpair") == 0) {
        /* The TEST app paired (the default) or not.  proto_unpair clears the table, as a pairing reset does (np_pairing_clear_all),
         * so a protocol signed with the TEST key is then refused (NP_HUB_ERR_BAD_SIGNATURE). */
        const bool pair = (strcmp(cmd, "proto_pair") == 0);
        g_test_app_wanted = pair;
        np_pairing_status_t st;
        if (pair) {
            st = test_app_ensure();
        } else {
            st = np_pairing_clear_all();
        }
        np_sim_emit("{\"ev\":\"result\",\"cmd\":\"%s\",\"code\":%d,\"paired\":%s}", cmd, (int)st,
                    np_pairing_is_proto_key(g_pk) ? "true" : "false");
        return true;
    }
    if (strcmp(cmd, "proto_enrol") == 0) {
        /* What the end of pairing stage 2 will do once the app's protocol key is in the table (OI-FWHUB-49): tell the safety MCU.
         * The MCU decides; the hub's sender only frames the command, and the outcome is in the MCU's key report. */
        const np_hub_status_t st = np_safety_spi_send_proto_key(NP_SAFETY_PROTO_KEY_OP_ENROL, g_pk);
        np_sim_emit("{\"ev\":\"result\",\"cmd\":\"proto_enrol\",\"code\":%d}", (int)st);
        return true;
    }
    if (strcmp(cmd, "proto_boot") == 0) {
        /* The boot decision of np_hub_control_main.c (OI-NVRAM-19): the config partition mounted, so sessions are admitted, or it did not and
         * np_runner_load refuses every protocol as NP_HUB_ERR_BOOT_REFUSED.  The firmware's own functions set the flag. */
        if (a != NULL && strcmp(a, "admit") == 0)       { (void)np_log_backend_init(); }
        else if (a != NULL && strcmp(a, "refuse") == 0) { np_log_backend_refuse(); }
        else { bad(cmd, "needs admit or refuse"); return true; }
        g_boot_decided = true;
        np_sim_emit("{\"ev\":\"result\",\"cmd\":\"proto_boot\",\"code\":0,\"admits\":%s}", np_log_backend_admits_sessions() ? "true" : "false");
        return true;
    }
    if (strcmp(cmd, "proto_pump") == 0) {
        const uint8_t *blob = NULL;
        size_t         len  = 0U;
        transport_init_once();
        np_upload_challenge_t taken;   /* REQ-FWHUB-97 (c): the take consumes the challenge, as task_protocol_rx's does */
        np_transport_src_t    src = NP_TRANSPORT_SRC_NONE;   /* REQ-FWHUB-102 (c): who delivered it */
        memset(&taken, 0, sizeof taken);   /* a take with no blob writes nothing, and the wipe below reads it */
        np_hub_status_t rc = np_transport_take(0U, &blob, &len, &taken, &src);
        if (rc != NP_HUB_OK) {
            np_upload_challenge_wipe(&taken);
            np_sim_emit("{\"ev\":\"result\",\"cmd\":\"proto_pump\",\"code\":%d,\"blob\":false}", (int)rc);
            return true;
        }
        /* task_protocol_rx: hash the bytes as they arrived, in the mailbox under its lease, then np_runner_load: the device's own admissions,
         * in its own order (the boot flag, the session lease, verify and parse with the device-serial replay guard, the tier, the hardware
         * version, the layout and its addresses, the photic refusal).  A load that succeeds holds the session lease until a run ends it. */
        np_upload_check_received(blob, len);
        if (np_reset_cmd_is_reset(blob, len)) {
            /* REQ-FWHUB-102 (a): the factory-reset blob, routed by its magic as task_protocol_rx routes it.  Its verifier publishes the
             * verdict; on acceptance np_factory_reset_execute() runs the device's wipe steps over their host models (they trap on the
             * target's HALs) and does not reboot, so the session lease it holds stays held for the rest of the run. */
            np_hub_status_t v = np_reset_cmd_handle(blob, len, &taken, src);
            np_upload_challenge_wipe(&taken);
            np_transport_release();   /* zeroes the blob and frees the mailbox, as task_protocol_rx does */
            np_sim_emit("{\"ev\":\"result\",\"cmd\":\"proto_pump\",\"code\":%d,\"blob\":true,\"len\":%u,\"kind\":\"reset\",\"reset\":%s}",
                        (int)v, (unsigned)len, v == NP_HUB_OK ? "true" : "false");
            return true;
        }
        if (np_token_cmd_is_token(blob, len)) {
            /* REQ-FWHUB-110 (a): the new-token blob, routed by its magic as task_protocol_rx routes it.  Its handler replaces the
             * warranty token on acceptance and publishes the verdict after the write. */
            np_hub_status_t v = np_token_cmd_handle(blob, len, &taken, src);
            np_upload_challenge_wipe(&taken);
            np_transport_release();
            np_sim_emit("{\"ev\":\"result\",\"cmd\":\"proto_pump\",\"code\":%d,\"blob\":true,\"len\":%u,\"kind\":\"token\",\"replaced\":%s}",
                        (int)v, (unsigned)len, v == NP_HUB_OK ? "true" : "false");
            return true;
        }
        if (np_profile_cmd_is_profile(blob, len)) {
            /* REQ-FWHUB-139 (a): the profile-unlock blob, routed by its magic as task_protocol_rx routes it.  It opens or
             * closes the profile held for the link and publishes the verdict; the credential is zeroed with the blob. */
            np_hub_status_t v = np_profile_cmd_handle(blob, len, &taken, src);
            np_upload_challenge_wipe(&taken);
            np_transport_release();
            np_sim_emit("{\"ev\":\"result\",\"cmd\":\"proto_pump\",\"code\":%d,\"blob\":true,\"len\":%u,\"kind\":\"profile\",\"open\":%s}",
                        (int)v, (unsigned)len, np_profile_open_id(NULL) ? "true" : "false");
            return true;
        }
        np_runner_init_once();
        (void)test_app_ensure();   /* the stand-in for pairing stage 2; a failure leaves the TEST key unpaired, and the load refuses */
        np_hub_status_t v = np_runner_load(blob, len, &taken);
        np_session_desc_t desc;
        memset(&desc, 0, sizeof desc);
        (void)np_protocol_verify_and_parse(blob, len, &taken, &desc);   /* for the command count the event reports; the load above is the verdict */
        np_upload_challenge_wipe(&taken);
        np_upload_check_result(v);
        np_transport_release();   /* zeroes the blob and frees the mailbox, as task_protocol_rx does */
        np_sim_emit("{\"ev\":\"result\",\"cmd\":\"proto_pump\",\"code\":%d,\"blob\":true,\"len\":%u,\"cmd_count\":%u,"
                    "\"loaded\":%s,\"session_started\":false,\"safety_mcu\":\"%s\"}",
                    (int)v, (unsigned)len, v == NP_HUB_OK ? (unsigned)desc.cmd_count : 0U, v == NP_HUB_OK ? "true" : "false", np_sim_safety_label());
        return true;
    }
    return false;
}
