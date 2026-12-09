/*
 * NeurOne Hub Control Program — Protocol Parser and Verifier
 * Document: NP-FW-HUB-001 Rev 1 §4
 *
 * Parses a signed protocol binary blob received from the app into an in-RAM
 * np_session_desc_t.  Verifies the Ed25519 signature using the same RFC 8032
 * verifier as the bootloader (np_signature.c) before accepting any command.
 */

#ifndef NP_PROTOCOL_H
#define NP_PROTOCOL_H

#include "np_hub_types.h"
#include "np_upload_challenge.h"

/* ── API ─────────────────────────────────────────────────────────────────────── */

/*
 * np_protocol_verify_and_parse
 *
 * Verifies the Ed25519 signature over the SHA-256 of buf[0 .. len - NP_HUB_PROTO_SIG_LEN - 1] (the signed portion)
 * using the device's stored protocol public key, then parses the header and
 * command list into *desc_out, keeping that digest and the signature in desc_out->sig_hash and desc_out->signature
 * for the safety MCU's own check at session start (REQ-FWHUB-18, OI-FWHUB-48).
 *
 * Also validates:
 *   - magic word and version
 *   - device serial matches the stored serial in Config partition
 *   - the header's upload_challenge equals `challenge`, the one-time upload
 *     challenge the control task consumed when it took this blob from the
 *     transport mailbox (REQ-FWHUB-97 (d)).  NULL, or held == false (none was
 *     outstanding), refuses every descriptor with NP_HUB_ERR_CHALLENGE.  Checked
 *     after the signature and the serial, so a forged or foreign blob is refused
 *     for that first.  This is an UPLOAD check: a repeat run of the stored
 *     protocol (not built) must never reach it (OI-PRIV-31 brief §1a).
 *   - cmd_count ≤ NP_HUB_PROTO_CMD_MAX
 *   - each command's params_len ≤ NP_HUB_PROTO_PARAMS_MAX
 *   - each command's target_kind is a known np_proto_target_kind_t, and its
 *     target_len is exactly the length that kind requires
 *   - slot_id agrees with target_kind: a SLOT target names a slot in
 *     NP_HUB_SLOT_FIRST_VALID .. NP_HUB_SLOT_MAX-1 (so a retired zone slot,
 *     which is what a v1 zone target would decode to, never reaches a module
 *     driver); any other target kind carries NP_HUB_SLOT_NONE
 *   - start_ms + duration_ms does not wrap uint32 (a wrapped auto-stop deadline
 *     can land on the runner's "no stop pending" sentinel)
 *   - the command body is EXACTLY consumed by cmd_count commands — trailing
 *     bytes mean cmd_count under-counts, which silently drops the tail, and the
 *     tail of an interval protocol is its STOP commands
 *
 * Returns NP_HUB_OK on success.  desc_out is only valid on NP_HUB_OK.
 * Any failure leaves desc_out in an undefined state — caller must not use it.
 */
np_hub_status_t np_protocol_verify_and_parse(const uint8_t               *buf,
                                              size_t                       len,
                                              const np_upload_challenge_t *challenge,
                                              np_session_desc_t           *desc_out);

/*
 * np_protocol_check_serial — the device-serial replay guard (REQ-FWHUB-90), shared by the descriptor and the
 * factory-reset blob (NP-FW-HUB-001 4.7.4 step 6, REQ-FWHUB-102 (f)).  Reads the helmet's own serial through
 * np_proto_hal_get_device_serial() and compares it with `carried`:
 *   NP_HUB_OK                  the helmet knows its serial, it is not all zero, and `carried` equals it
 *   NP_HUB_ERR_SERIAL_UNKNOWN  the read failed, or the serial read is all zero
 *   NP_HUB_ERR_WRONG_DEVICE    `carried` differs
 *   NP_HUB_ERR_INVALID_ARG     carried == NULL
 */
np_hub_status_t np_protocol_check_serial(const uint8_t carried[NP_GATT_DEVICE_SERIAL_LEN]);

/* ── Socket-target accessors ──────────────────────────────────────────────────
 * These read the parsed socket bitmap of a NP_PROTO_TARGET_SOCKET_MASK command.
 * On a command of any other target kind they behave as though no socket is
 * selected (false / 0 / empty list) — the fail-closed reading.
 *
 * The values here are INDEX SPACE, not socket numbers: 0-based, directly usable
 * as np_hex_addr_t.socket_id and as np_group_query_t.sockets entries. A socket
 * NUMBER is 1-based project-wide (NUMBER-1, docs/np_hex_zm_001.md §3.3), so
 * anything that displays, logs or transmits one of these must add the base first
 * — index 0 is socket 1. Nothing in this module performs that conversion.
 */

/* True iff socket_id is selected by this command. Out-of-domain ids are false. */
bool np_protocol_socket_is_set(const np_session_cmd_t *cmd, uint8_t socket_id);

/* Number of SET BITS in this command's mask.  This is NOT a count of valid addresses or of capacity used: a bit
 * names a socket only if the helmet has one at that index (np_module_map_address_valid(), REQ-FWHUB-64), and
 * nothing here asks.  No production code counts capacity with it. */
uint16_t np_protocol_socket_count(const np_session_cmd_t *cmd);

/*
 * np_protocol_socket_expand — expand the bitmap into the ascending socket list
 * np_module_map consumes.
 *
 * The output is exactly what np_group_query_t wants for NP_GROUP_KIND_SOCKET_SET:
 *
 *     uint16_t sockets[NP_HUB_SOCKET_MASK_BYTES * 8];
 *     uint16_t n;
 *     np_protocol_socket_expand(cmd, sockets, (uint16_t)(sizeof sockets / sizeof *sockets), &n);
 *     np_group_query_t q = { .kind = NP_GROUP_KIND_SOCKET_SET,
 *                            .sockets = sockets, .socket_count = n,
 *                            .type_mask = NP_ELEM_BIT(NP_ELEM_LED_660) };
 *     np_module_map_resolve_group(&q, addrs, max, &addr_count);
 *
 * The list is ascending and duplicate-free, both inherited from the bitmap.
 * On overflow, fills out[0..max-1], sets *count_out = max, and returns
 * NP_HUB_ERR_CMD_TOO_MANY (same convention as np_module_map_resolve_group).
 */
np_hub_status_t np_protocol_socket_expand(const np_session_cmd_t *cmd,
                                           uint16_t               *out,
                                           uint16_t                max,
                                           uint16_t               *count_out);

/*
 * np_protocol_compute_expected_len
 *
 * Returns the expected total byte count for a protocol blob with the given
 * header and cmd list.  Used to pre-validate buf length before parsing.
 * Returns 0 on overflow or invalid input.
 */
size_t np_protocol_compute_expected_len(const np_proto_header_t *hdr,
                                         const uint8_t           *cmd_body,
                                         size_t                   cmd_body_len);

/*
 * np_protocol_uses_t2_modality
 *
 * True if any command in the descriptor names a T2 modality: cervical VNS,
 * 21-ch qEEG, TMS, 1170 nm deep PBM, clinical tACS or HD-tDCS.  DERIVED FROM
 * THE MODALITY SET, never from desc->flags (NP_PROTO_FLAG_T2_TIER is set by the
 * app and is not evidence of anything).  A stop command counts: a protocol
 * that names a T2 modality at all is a T2 protocol.
 */
bool np_protocol_uses_t2_modality(const np_session_desc_t *desc);

/*
 * np_protocol_tier_admit — REQ-UPG-01, hub half (OI-UPG-01).
 *
 * `device_tier` is the tier the safety MCU reports (np_safety_spi_get_tier()):
 * NP_TIER_T1, NP_TIER_T2, or NP_TIER_UNKNOWN before the first valid report.
 *
 *   no T2 modality           → NP_HUB_OK, whatever the tier
 *   T2 modality, tier T2     → NP_HUB_OK
 *   T2 modality, tier UNKNOWN→ NP_HUB_ERR_TIER_UNVERIFIED  (retry; not F4)
 *   T2 modality, otherwise   → NP_HUB_ERR_TIER_F4
 *
 * The safety MCU withholds every T2 enable line on a non-T2 unit regardless of
 * this check (np_tier_identity_gate).  This check exists so the refusal happens
 * before a session starts, covers the qEEG cap (which has no enable line), and
 * reaches the user as F4 rather than as a mid-session module fault.
 */
np_hub_status_t np_protocol_tier_admit(const np_session_desc_t *desc,
                                        uint8_t                  device_tier);

/*
 * np_protocol_hw_version_admit — SWR-HV-08, the hub's refusal of a protocol compiled for another helmet layout.
 *
 * `device_hw_version` is np_safety_spi_get_hardware_version(): the version the safety MCU reports from its verified
 * tier-identity record, never anything the app or the protocol says.  `report_received` is whether a valid report
 * has arrived at all (np_safety_spi_get_tier_report()); before it the version is only the SWR-HV-07 default.
 *
 *   report not received         → NP_HUB_ERR_HW_VERSION_UNVERIFIED  (retry; not a mismatch)
 *   stamp equals the version    → NP_HUB_OK
 *   any other stamp             → NP_HUB_ERR_HW_VERSION_MISMATCH
 *
 * The stamp is desc->hardware_version, read from the signed header by np_protocol_verify_and_parse().
 */
np_hub_status_t np_protocol_hw_version_admit(const np_session_desc_t *desc,
                                              uint8_t                  device_hw_version,
                                              bool                     report_received);

/*
 * np_protocol_photic_admit — REQ-FWHUB-66 (OI-FWHUB-29), the load-time half of REQ-FWHUB-65.
 *
 * Refuses a descriptor that has a visual-goggles command (NP_MOD_VISUAL) whose parameter block drives photically
 * (photic driving or the combined mode) at a whole-hertz frequency from NP_VISUAL_PPX_RISK_MIN_HZ to NP_VISUAL_PPX_RISK_MAX_HZ, or alternates
 * (EMDR or the combined mode) at an EMDR cadence whose flash rate across the field, two flashes a cycle, is in that range (cadence
 * 0.5 Hz and above; the principal, 2026-12-07, OI-FWHUB-41), with NP_HUB_ERR_PHOTIC_ZONE.  A command with a short parameter block (a stop) names no frequency and is not checked here;
 * the goggles refuse it at dispatch if it is not a stop.  The rule is NP_VISUAL_PPX_ZONE, the one the goggles use.
 *
 * `zone_permitted` is np_ppx_zone_permitted() (REQ-FWHUB-70): true only where the detector has the evidence to stand in for the
 * refusal, so it is false today and the check refuses as it always has.  The caller passes it so that this file stays pure.
 */
np_hub_status_t np_protocol_photic_admit(const np_session_desc_t *desc, bool zone_permitted);

/*
 * np_protocol_irlt_admit — REQ-FWHUB-22 (b), the load-time half of (c).
 *
 * Refuses a descriptor that has a visual-goggles command (NP_MOD_VISUAL) whose parameter block asks for IRLT
 * (irlt_enable not zero) while NP_IRLT_REGULATORY_CLEARED is 0, with NP_HUB_ERR_IRLT_NOT_CLEARED.  A command with a short
 * parameter block (a stop) asks for nothing and is not checked.  The rule is NP_VISUAL_IRLT_REFUSED, the one the goggles use.
 */
np_hub_status_t np_protocol_irlt_admit(const np_session_desc_t *desc);

/*
 * np_protocol_sort_cmds
 *
 * Sorts desc->cmds[0..cmd_count-1] by start_ms ascending.
 * Called after a successful parse so the session runner can iterate in order.
 */
void np_protocol_sort_cmds(np_session_desc_t *desc);

#endif /* NP_PROTOCOL_H */
