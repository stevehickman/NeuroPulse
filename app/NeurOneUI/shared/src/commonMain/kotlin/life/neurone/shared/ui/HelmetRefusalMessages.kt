package life.neurone.shared.ui

import androidx.compose.runtime.Composable
import life.neurone.core.models.HelmetRefusalCause
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.stringResource

/**
 * What to say for each reason the helmet can refuse a protocol, or answer for other bytes (SWR-HV-08, REQ-UPG-01, SWR-UP-02). One
 * message for every cause, so a refusal never shows a key or nothing; a tier refusal never names a purchase (NP-PWRSRC-001 §6.3).
 */
@Composable
fun helmetRefusalMessages(): Map<HelmetRefusalCause, String> = mapOf(
        HelmetRefusalCause.TIER to stringResource(Res.string.protocol_menu_tier_refused),
        HelmetRefusalCause.HARDWARE_VERSION to stringResource(Res.string.protocol_menu_hardware_version_refused),
        HelmetRefusalCause.NOT_READY to stringResource(Res.string.protocol_menu_helmet_not_ready),
        HelmetRefusalCause.SIGNATURE to stringResource(Res.string.protocol_menu_refused_signature),
        HelmetRefusalCause.WRONG_DEVICE to stringResource(Res.string.protocol_menu_refused_wrong_device),
        HelmetRefusalCause.SERIAL_UNKNOWN to stringResource(Res.string.protocol_menu_refused_serial_unknown),
        HelmetRefusalCause.CHALLENGE to stringResource(Res.string.protocol_menu_refused_challenge),
        HelmetRefusalCause.TRANSPORT_REFUSED to stringResource(Res.string.factory_reset_refused_transport),
        HelmetRefusalCause.UNKNOWN_SIGNER to stringResource(Res.string.factory_reset_refused_unknown_signer),
        HelmetRefusalCause.PROFILE_SET to stringResource(Res.string.factory_reset_refused_profile_set),
        HelmetRefusalCause.EXPORT_UNCONFIRMED to stringResource(Res.string.factory_reset_refused_export_unconfirmed),
        HelmetRefusalCause.FORMAT_VERSION to stringResource(Res.string.protocol_menu_refused_format_version),
        HelmetRefusalCause.DAMAGED to stringResource(Res.string.protocol_menu_refused_damaged),
        HelmetRefusalCause.MALFORMED to stringResource(Res.string.protocol_menu_refused_malformed),
        HelmetRefusalCause.SESSION_ACTIVE to stringResource(Res.string.protocol_menu_refused_session_active),
        HelmetRefusalCause.BOOT_REFUSED to stringResource(Res.string.protocol_menu_refused_boot),
        HelmetRefusalCause.NO_LAYOUT to stringResource(Res.string.protocol_menu_refused_no_layout),
        HelmetRefusalCause.NO_SESSION_ID to stringResource(Res.string.protocol_menu_refused_no_session_id),
        HelmetRefusalCause.IMAGE_BELOW_FLOOR to stringResource(Res.string.protocol_menu_refused_image_below_floor),
        HelmetRefusalCause.IMAGE_TRIAL_FAILED to stringResource(Res.string.protocol_menu_refused_image_trial_failed),
        HelmetRefusalCause.HW_PROFILE_MISMATCH to stringResource(Res.string.protocol_menu_refused_hw_profile_mismatch),
        HelmetRefusalCause.PHOTIC_ZONE to stringResource(Res.string.protocol_menu_refused_photic_zone),
        HelmetRefusalCause.IRLT_NOT_CLEARED to stringResource(Res.string.protocol_menu_refused_irlt_not_cleared),
        HelmetRefusalCause.BAD_ADDRESS to stringResource(Res.string.protocol_menu_refused_bad_address),
        HelmetRefusalCause.TOO_MANY_COMMANDS to stringResource(Res.string.protocol_menu_refused_too_many_commands),
        HelmetRefusalCause.OUTSIDE_LIMIT to stringResource(Res.string.protocol_menu_refused_outside_limit),
        HelmetRefusalCause.CERVICAL_BLOCK_TOO_SHORT to stringResource(Res.string.protocol_menu_refused_cervical_block_too_short),
        HelmetRefusalCause.CERVICAL_BLOCK_TOO_LONG to stringResource(Res.string.protocol_menu_refused_cervical_block_too_long),
        HelmetRefusalCause.OTHER to stringResource(Res.string.protocol_menu_refused_generic),
        HelmetRefusalCause.UNMATCHED to stringResource(Res.string.protocol_menu_upload_unmatched),
)
