package life.neurone.shared.ui

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.Checkbox
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.material3.TextButton
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.launch
import life.neurone.shared.AppServices
import life.neurone.shared.migration.EraseDeviceModel
import life.neurone.shared.migration.EraseStep
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.*
import life.neurone.core.protocol.PersistedKeys

/** The Settings line that says cloud accounts are unavailable because nothing protected can hold the credentials. */
const val CLOUD_UNAVAILABLE_TAG = "cloud_accounts_unavailable_unprotected"

/** The analytics section's notice to turn it off before removing the app, on a host whose removal runs no code (`REQ-SW03-19` (h)). */
const val ANALYTICS_BEFORE_REMOVAL_TAG = "research_analytics_before_removal"

// Screen skeletons — structure and privacy wiring in place; visual completion
// tracked as follow-up work in app/android/ISA.md (Out of Scope note).
// Every stimulation-adjacent screen carries the regulatory footer (parity
// with an App Store constraint the retired SwiftUI app followed).

// SessionScreen lives in SessionScreen.kt (full renderer of connection + live session
// state). ProtocolMenuScreen lives in ProtocolMenuScreen.kt.

// HistoryScreen lives in HistoryScreen.kt (list + detail + Adaptive Adjustments card).
// ConsumablesScreen lives in ConsumablesScreen.kt (wired to the core ConsumableTracker).
// ConsentDashboardScreen lives in ConsentDashboardScreen.kt (the CLAUDE.md §6 consent
// surface: clinician grants, research consent, study audit trail, invitations).

@Composable
fun SettingsScreen(
    app: AppServices,
    modifier: Modifier = Modifier,
    /** True until hardware setup has finished once: the wizard opens at once and Session is blocked. */
    setupRequired: Boolean = false,
    onSetupFinished: () -> Unit = {},
    /** Told while a screen of the owner's page is open that another page must not replace ([WarrantyOwnerScreen]). */
    onOwnerBusy: (Boolean) -> Unit = {},
) {
    var showBipa by remember { mutableStateOf(false) }
    var showTreatmentConsent by remember { mutableStateOf(false) }
    var showResearch by remember { mutableStateOf(false) }
    var showOta by remember { mutableStateOf(false) }
    var showSetup by remember { mutableStateOf(setupRequired) }
    var showLimits by remember { mutableStateOf(false) }
    var showWavelengthRules by remember { mutableStateOf(false) }
    var showZones by remember { mutableStateOf(false) }
    var showShapes by remember { mutableStateOf(false) }
    var showProfiles by remember { mutableStateOf(false) }
    var showOwner by remember { mutableStateOf(false) }
    val files = app.platform.rememberFileTransfer()
    var showClear by remember { mutableStateOf(false) }
    var showCloud by remember { mutableStateOf(false) }
    // Set when the person withdraws the EEG release: the dialog says what stays and offers to delete it (REQ-SW03-37).
    var eegRevoked by remember { mutableStateOf(false) }
    var deletingRecordings by remember { mutableStateOf(false) }
    // Recordings the person deleted that a folder backup still holds, and the dialog that tries again to remove them (REQ-SW03-37 (b)).
    var finishingBackups by remember { mutableStateOf(false) }
    var backupsPending by remember { mutableStateOf(app.recordingsRemoval?.pending == true) }
    var eegGranted by remember {
        mutableStateOf(app.keyValueStore.getBoolean(OnboardingKeys.BIPA_ACCEPTED))
    }
    val hubIdentifier by app.gattManager.hubIdentifier.collectAsState()
    val firmwareVersion by app.gattManager.hubFirmwareVersion.collectAsState()
    val connectionState by app.gattManager.connectionState.collectAsState()

    when {
        // The one consent to treatment, for every modality (SWR-TC-01).
        showTreatmentConsent -> TreatmentConsentScreen(
            store = app.treatmentConsentStore,
            onDone = { showTreatmentConsent = false },
            modifier = modifier,
        )
        showCloud -> CloudAccountsScreen(app = app, onDone = { showCloud = false }, modifier = modifier)
        showClear -> MigrationClearScreen(
            app = app,
            onDone = { showClear = false },
            modifier = modifier,
        )
        showOwner -> WarrantyOwnerScreen(
            app = app,
            onDone = { showOwner = false },
            modifier = modifier,
            onBusy = onOwnerBusy,
        )
        showProfiles -> {
            val hub by app.gattManager.hubIdentifier.collectAsState()
            ProfilesScreen(
                store = app.limitsStore,
                onDone = { showProfiles = false },
                modifier = modifier,
                stealthLockedByOwner = app.stealthForbidden(hub),
                onRemove = { app.removeProfile(it) },
                removalBlocked = app::removalBlocked,
            )
        }
        showShapes -> PulseShapesScreen(library = app.protocolLibrary, onDone = { showShapes = false }, modifier = modifier, scanner = app.platform.qrScanner)
        showZones -> ZoneEditorScreen(
            library = app.protocolLibrary,
            onDone = { showZones = false },
            modifier = modifier,
        )
        showWavelengthRules -> WavelengthRulesScreen(
            store = app.wavelengthRulesStore,
            onDone = { showWavelengthRules = false },
            modifier = modifier,
        )
        showLimits -> LimitsSettingsScreen(
            store = app.limitsStore,
            hubId = hubIdentifier,
            onDone = { showLimits = false },
            modifier = modifier,
        )
        showSetup -> SetupWizardScreen(
            app = app,
            onFinish = {
                showSetup = false
                onSetupFinished()
            },
            modifier = modifier,
        )
        showOta -> OtaScreen(
            ota = app.otaManager,
            firmwareVersion = firmwareVersion,
            connection = connectionState,
            onBack = { showOta = false },
            modifier = modifier,
        )
        // Re-present the biometric written release (parity with "Manage EEG data consent" in the retired SwiftUI app).
        showBipa -> BipaConsentScreen(
            onAccepted = {
                app.setEegConsent(true)
                app.keyValueStore.putBoolean(OnboardingKeys.BIPA_SHOWN, true)
                eegGranted = true
                showBipa = false
            },
            // Declining a release that was already given is a revoke.
            onDeclined = {
                app.setEegConsent(false)
                app.keyValueStore.putBoolean(OnboardingKeys.BIPA_SHOWN, true)
                eegGranted = false
                showBipa = false
            },
        )
        // Re-open the L1–L4 research-consent flow.
        showResearch -> ConsentOnboardingScreen(
            store = app.consentStore,
            onComplete = { showResearch = false },
        )
        else -> {
            if (eegRevoked) EegRevokedDialog(onDismiss = { eegRevoked = false })
            val folder = app.recordingsFolder
            val removal = app.recordingsRemoval
            if (deletingRecordings && folder != null) {
                EegRecordingsDeleteDialog(folder, onDismiss = {
                    deletingRecordings = false
                    backupsPending = removal?.pending == true
                }, backups = removal)
            }
            if (finishingBackups && folder != null) {
                EegRecordingsDeleteDialog(folder, onDismiss = {
                    finishingBackups = false
                    backupsPending = removal?.pending == true
                }, backups = removal, backupsOnly = true)
            }
            SettingsContent(
                app = app,
                eegGranted = eegGranted,
                onManageEeg = { showBipa = true },
                onManageTreatmentConsent = { showTreatmentConsent = true },
                onDeleteRecordings = if (app.recordingsFolder != null) ({ deletingRecordings = true }) else null,
                onFinishBackups = if (app.recordingsFolder != null && backupsPending) ({ finishingBackups = true }) else null,
                onRevokeEeg = {
                    app.setEegConsent(false)
                    eegGranted = false
                    eegRevoked = true
                },
                onManageResearch = { showResearch = true },
                onManageFirmware = { showOta = true },
                onDeviceSetup = { showSetup = true },
                onManageLimits = { showLimits = true },
                onManageWavelengthRules = { showWavelengthRules = true },
                onManageZones = { showZones = true },
                onManageShapes = { showShapes = true },
                onManageProfiles = { showProfiles = true },
                onManageOwner = { showOwner = true },
                onClear = { showClear = true },
                // Each opens a page in place of the whole app (`Root`), so nothing replaces it part way.
                onManageMigration = { app.backingUp.begin(files) },
                onRestore = { app.restoring.begin(files) },
                onLinkSend = app.sending::begin,
                onLinkReceive = app.receiving::begin,
                onManageCloud = { showCloud = true },
                modifier = modifier,
            )
        }
    }
}

@Composable
private fun SettingsContent(
    app: AppServices,
    eegGranted: Boolean,
    onManageEeg: () -> Unit,
    onManageTreatmentConsent: () -> Unit,
    onRevokeEeg: () -> Unit,
    onDeleteRecordings: (() -> Unit)?,
    onFinishBackups: (() -> Unit)?,
    onManageResearch: () -> Unit,
    onManageFirmware: () -> Unit,
    onDeviceSetup: () -> Unit,
    onManageLimits: () -> Unit,
    onManageWavelengthRules: () -> Unit,
    onManageZones: () -> Unit,
    onManageShapes: () -> Unit,
    onManageProfiles: () -> Unit,
    onManageOwner: () -> Unit,
    onManageMigration: () -> Unit,
    onRestore: () -> Unit,
    onClear: () -> Unit,
    onLinkSend: () -> Unit,
    onLinkReceive: () -> Unit,
    onManageCloud: () -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(modifier = modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp)) {
        Text(stringResource(Res.string.tab_settings), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(20.dp))

        // Consent to treatment, one for every modality (SWR-TC-01). Apart from the EEG data consent below, which is about
        // recording brain activity, not about being stimulated.
        Text(stringResource(Res.string.treatment_consent_title), style = MaterialTheme.typography.titleMedium)
        Text(treatmentConsentSummary(app.treatmentConsentStore), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onManageTreatmentConsent) { Text(stringResource(Res.string.treatment_consent_review)) }

        Spacer(Modifier.height(24.dp))

        // Biometric (EEG) consent
        Text(stringResource(Res.string.and_ui_brainwave_eeg_data_consent), style = MaterialTheme.typography.titleMedium)
        Text(
            if (eegGranted) stringResource(Res.string.and_ui_granted_eeg_neurofeedback_is_available)
            else stringResource(Res.string.and_ui_not_granted_eeg_neurofeedback_and_closed_loo),
            style = MaterialTheme.typography.bodySmall,
        )
        Spacer(Modifier.height(8.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            if (!eegGranted) {
                Button(onClick = onManageEeg) { Text(stringResource(Res.string.and_ui_review_consent)) }
            } else {
                OutlinedButton(onClick = onRevokeEeg) { Text(stringResource(Res.string.dashboard_revoke_button)) }
            }
        }

        // The EEG kit's live picture, and the recordings of it, which stay in reach after the consent is withdrawn (the live view
        // itself asks for the consent). Not over a linked helmet, whose Stop has to stay in reach (SWR-SS-09).
        val helmetLinked by app.gattManager.allCharacteristicsResolved.collectAsState()
        Spacer(Modifier.height(24.dp))
        Text(stringResource(Res.string.eeg_kit_title), style = MaterialTheme.typography.titleMedium)
        Text(stringResource(Res.string.eeg_kit_body), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = { app.eegLive.open.value = true }, enabled = !helmetLinked) { Text(stringResource(Res.string.eeg_kit_open)) }

        // EEG recordings: deleting them is its own act, apart from the consent above (REQ-SW03-37 (b), OI-PRIV-80). Offered on a host
        // that keeps recordings, whether or not consent is given.
        if (onDeleteRecordings != null) {
            Spacer(Modifier.height(24.dp))
            Text(stringResource(Res.string.eeg_recordings_heading), style = MaterialTheme.typography.titleMedium)
            Text(stringResource(Res.string.eeg_recordings_summary), style = MaterialTheme.typography.bodySmall)
            Spacer(Modifier.height(8.dp))
            OutlinedButton(onClick = onDeleteRecordings) { Text(stringResource(Res.string.eeg_recordings_delete_button)) }
            // Some folder backup still holds recordings the person deleted: it said so at the deletion, and says so here until it is done.
            if (onFinishBackups != null) {
                Spacer(Modifier.height(8.dp))
                Text(stringResource(Res.string.eeg_recordings_backup_pending), style = MaterialTheme.typography.bodySmall)
                OutlinedButton(onClick = onFinishBackups) { Text(stringResource(Res.string.eeg_recordings_backup_pending_button)) }
            }
        }

        Spacer(Modifier.height(24.dp))

        // Research participation
        Text(stringResource(Res.string.consent_research_participation), style = MaterialTheme.typography.titleMedium)
        Text(stringResource(Res.string.and_ui_manage_the_research_areas_and_studies_you_ta), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onManageResearch) { Text(stringResource(Res.string.and_ui_manage)) }

        Spacer(Modifier.height(24.dp))

        // Firmware / OTA
        Text(stringResource(Res.string.ota_firmware), style = MaterialTheme.typography.titleMedium)
        Text(stringResource(Res.string.and_ui_view_your_hub_s_firmware_version_and_update), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onManageFirmware) { Text(stringResource(Res.string.and_ui_firmware_updates)) }

        Spacer(Modifier.height(24.dp))

        // Device setup wizard
        Text(stringResource(Res.string.and_ui_device_setup), style = MaterialTheme.typography.titleMedium)
        Text(stringResource(Res.string.and_ui_re_run_the_guided_hardware_setup_for_your_he), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onDeviceSetup) { Text(stringResource(Res.string.and_ui_set_up_device)) }

        Spacer(Modifier.height(24.dp))

        // Who is using the device — the active individual profile (per-user cardiac scope)
        Text(stringResource(Res.string.profile_picker_title), style = MaterialTheme.typography.titleMedium)
        Text(
            app.limitsStore.activeProfile?.shownName() ?: stringResource(Res.string.profile_picker_none_selected),
            style = MaterialTheme.typography.bodySmall,
        )
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onManageProfiles) { Text(stringResource(Res.string.limits_profiles)) }

        Spacer(Modifier.height(24.dp))

        // Dosage limits
        Text(stringResource(Res.string.limits_dosage_limits), style = MaterialTheme.typography.titleMedium)
        Text(stringResource(Res.string.and_ui_set_global_caps_on_stimulation_dose_and_inte), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onManageLimits) { Text(stringResource(Res.string.and_ui_edit_dosage_limits)) }

        Spacer(Modifier.height(24.dp))

        // Which emitter channel may deliver a protocol's stated wavelength (NP-NPPS-REF-001 §7a).
        Text(stringResource(Res.string.web_pane_wavelength_rules), style = MaterialTheme.typography.titleMedium)
        Text(stringResource(Res.string.web_wl_rules_note), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onManageWavelengthRules) { Text(stringResource(Res.string.web_pane_wavelength_rules)) }

        Spacer(Modifier.height(24.dp))

        // The zones a protocol can name, and defining one of your own (NP-NPPS-REF-001 §8).
        Text(stringResource(Res.string.web_pane_zones), style = MaterialTheme.typography.titleMedium)
        Text(stringResource(Res.string.zones_note), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onManageZones) { Text(stringResource(Res.string.web_pane_zones)) }

        Spacer(Modifier.height(24.dp))

        // The pulse shapes an isochronic tone can name, sharing them, and the creators the person trusts (OI-AUDIOHW-19).
        Text(stringResource(Res.string.settings_shapes_title), style = MaterialTheme.typography.titleMedium)
        Text(stringResource(Res.string.settings_shapes_body), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onManageShapes) { Text(stringResource(Res.string.settings_shapes_button)) }

        Spacer(Modifier.height(24.dp))

        // The helmet owner's settings (SWR-WO-01, SWR-SS-05): what is offered, and the pause limit.
        Text(stringResource(Res.string.settings_warranty_owner_title), style = MaterialTheme.typography.titleMedium)
        Text(stringResource(Res.string.settings_warranty_owner_body), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = onManageOwner) { Text(stringResource(Res.string.settings_warranty_owner_button)) }

        Spacer(Modifier.height(24.dp))

        // How long the session history is kept, and clearing it: the person's choice, never a period set for them (REQ-SW03-33).
        SessionHistorySection(app.sessionHistoryStore)
        Spacer(Modifier.height(24.dp))

        // Ask for the person's presence before showing UHDR, where the host offers it (NP-APP-PRESENCE-001); the backup comes first (REQ-PRES-08).
        PresenceSettingsSection(app, onMakeBackup = onManageMigration)
        Spacer(Modifier.height(24.dp))

        // Back up, or move to a new phone (SWR-MG-02, SWR-MG-03).
        OutlinedButton(onClick = onManageMigration) { Text(stringResource(Res.string.settings_migration_button)) }
        OutlinedButton(onClick = onRestore) { Text(stringResource(Res.string.settings_restore_button)) }
        OutlinedButton(onClick = onClear) { Text(stringResource(Res.string.settings_clear_button)) }
        // A direct move between two phones on the same Wi-Fi, when this host can reach one (SWR-MG-10).
        if (app.platform.linkTransport != null) {
            OutlinedButton(onClick = onLinkSend) { Text(stringResource(Res.string.settings_link_send_button)) }
            OutlinedButton(onClick = onLinkReceive) { Text(stringResource(Res.string.settings_link_receive_button)) }
        }

        // Sign in to the cloud services a backup can be kept in, where this host can (SWR-MG-20).
        if (app.cloudAccounts != null) {
            Spacer(Modifier.height(24.dp))
            Text(stringResource(Res.string.cloud_accounts_title), style = MaterialTheme.typography.titleMedium)
            Text(stringResource(Res.string.cloud_accounts_settings_body), style = MaterialTheme.typography.bodySmall)
            Spacer(Modifier.height(8.dp))
            OutlinedButton(onClick = onManageCloud) { Text(stringResource(Res.string.cloud_accounts_button)) }
        }
        // A host that could sign in, on a run with nowhere protected to keep the credentials: said, and no sign-in offered (SWR-MG-19 (l)).
        if (app.cloudUnavailableUnprotected) {
            Spacer(Modifier.height(24.dp))
            Text(stringResource(Res.string.cloud_accounts_title), style = MaterialTheme.typography.titleMedium)
            Text(
                stringResource(Res.string.cloud_accounts_unavailable_unprotected),
                modifier = Modifier.testTag(CLOUD_UNAVAILABLE_TAG), style = MaterialTheme.typography.bodySmall,
            )
        }

        // Erase what this host keeps, where it offers that (the browser does): the person's own way to empty it.
        app.platform.eraseLocalData?.let { erase ->
            Spacer(Modifier.height(24.dp))
            EraseLocalDataSection(erase)
        }

        // Erase this device's copy of everything the app keeps (SWR-MG-17).
        app.eraseDevice?.let { model ->
            Spacer(Modifier.height(24.dp))
            EraseDeviceSection(app, model)
        }

        Spacer(Modifier.height(24.dp))

        ResearchAnalyticsSection(
            app.consentStore,
            warnBeforeRemoval = app.platform.removalRunsNoCode,
            eraseOffered = app.eraseDevice != null && app.platform.restartAfterErase != null,
        )

        Spacer(Modifier.height(24.dp))
        Text(stringResource(Res.string.and_ui_neurone_home_0_1_0), style = MaterialTheme.typography.bodySmall)
    }
}

/**
 * The session history's retention and its clear (`REQ-SW03-33`; the principal, 2026-11-19, `OI-PRIV-10` (2)). The person picks how long a
 * session stays in the list, with no age limit as the default, and can clear the list after confirming. This content is composed only
 * while the person's presence stands ([PresenceGate]), so the choice shown is the stored one.
 */
@Composable
internal fun SessionHistorySection(store: life.neurone.core.session.SessionHistoryStore) {
    val retention by store.retention.collectAsState()
    val records by store.recordsFlow.collectAsState()
    var confirming by remember { mutableStateOf(false) }
    Text(stringResource(Res.string.history_session_history), style = MaterialTheme.typography.titleMedium)
    Text(stringResource(Res.string.history_retention_body), style = MaterialTheme.typography.bodySmall)
    Spacer(Modifier.height(8.dp))
    for (choice in life.neurone.core.session.HistoryRetention.entries) {
        Row(
            Modifier.fillMaxWidth().clickable { store.setRetention(choice) },
            verticalAlignment = Alignment.CenterVertically,
        ) {
            androidx.compose.material3.RadioButton(selected = choice == retention, onClick = { store.setRetention(choice) })
            Text(stringResource(retentionLabel(choice)))
        }
    }
    Spacer(Modifier.height(8.dp))
    OutlinedButton(enabled = records.isNotEmpty(), onClick = { confirming = true }) { Text(stringResource(Res.string.history_clear_button)) }
    if (confirming) {
        androidx.compose.material3.AlertDialog(
            onDismissRequest = { confirming = false },
            title = { Text(stringResource(Res.string.history_clear_title)) },
            text = { Text(stringResource(Res.string.history_clear_confirm)) },
            confirmButton = {
                TextButton(onClick = { store.clearHistory(); confirming = false }) { Text(stringResource(Res.string.history_clear_button)) }
            },
            dismissButton = { TextButton(onClick = { confirming = false }) { Text(stringResource(Res.string.common_cancel)) } },
        )
    }
}

/**
 * The research analytics switch (`REQ-CONSENT-28`, NP-PRIV-ANALYSIS-006 F-09). Turning it on shows what is sent and asks the person to
 * confirm; the decision is the consent store's, which records the day it is turned off, so "never asked" and "said stop" stay apart.
 * The switch follows the screen's own state, so it moves when it is tapped.
 *
 * With [warnBeforeRemoval] (a phone, [life.neurone.shared.PlatformServices.removalRunsNoCode]) and the switch on, the section says to
 * turn it off before removing the app: removal sends the vendor nothing, so the events stay until its retention period ends
 * (`REQ-SW03-19` (h); the principal, 2026-12-01, `OI-PRIV-78` Q3). While it is off there is no ID in use to warn about. With
 * [eraseOffered] (the phone's erase is in these settings, `SWR-MG-17` (d)) it names the erase as the other way, which also asks the
 * relay before the wipe (`REQ-SW03-19` (d)); without it the text names only the switch, so it never points at a control that is not there.
 */
@Composable
internal fun ResearchAnalyticsSection(
    store: life.neurone.core.consent.ConsentStore,
    warnBeforeRemoval: Boolean = false,
    eraseOffered: Boolean = false,
) {
    var on by remember { mutableStateOf(store.researchAnalyticsGranted) }
    var withdrawnAt by remember { mutableStateOf(store.researchAnalyticsWithdrawnAt) }
    var asking by remember { mutableStateOf(false) }
    Row(
        Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.SpaceBetween,
    ) {
        Text(stringResource(Res.string.and_ui_research_analytics), Modifier.weight(1f))
        Switch(
            checked = on,
            onCheckedChange = { turnOn ->
                if (turnOn) {
                    asking = true
                } else {
                    store.revokeResearchAnalytics()
                    on = store.researchAnalyticsGranted
                    withdrawnAt = store.researchAnalyticsWithdrawnAt
                }
            },
        )
    }
    WithdrawnNote(withdrawnDay(on, withdrawnAt))
    if (on && warnBeforeRemoval) {
        Text(
            stringResource(
                if (eraseOffered) Res.string.research_analytics_before_removal_or_erase else Res.string.research_analytics_before_removal,
            ),
            modifier = Modifier.testTag(ANALYTICS_BEFORE_REMOVAL_TAG), style = MaterialTheme.typography.bodySmall,
        )
    }
    if (asking) {
        androidx.compose.material3.AlertDialog(
            onDismissRequest = { asking = false },
            title = { Text(stringResource(Res.string.research_analytics_consent_title)) },
            text = { Text(stringResource(Res.string.research_analytics_consent_body)) },
            confirmButton = {
                TextButton(onClick = {
                    store.grantResearchAnalytics()
                    on = store.researchAnalyticsGranted
                    asking = false
                }) { Text(stringResource(Res.string.research_analytics_consent_confirm)) }
            },
            dismissButton = { TextButton(onClick = { asking = false }) { Text(stringResource(Res.string.common_cancel)) } },
        )
    }
}

private fun retentionLabel(choice: life.neurone.core.session.HistoryRetention) = when (choice) {
    life.neurone.core.session.HistoryRetention.NO_LIMIT -> Res.string.history_retention_no_limit
    life.neurone.core.session.HistoryRetention.DAYS_30 -> Res.string.history_retention_30_days
    life.neurone.core.session.HistoryRetention.DAYS_90 -> Res.string.history_retention_90_days
    life.neurone.core.session.HistoryRetention.DAYS_365 -> Res.string.history_retention_1_year
}

/**
 * Erase everything this host keeps and start afresh. It cannot be undone, so the button stays disabled until the person has said
 * they understand that; the host does its own restart once [erase] returns.
 */
@Composable
internal fun EraseLocalDataSection(erase: () -> Unit) {
    var understood by remember { mutableStateOf(false) }
    Text(stringResource(Res.string.settings_erase_local_title), style = MaterialTheme.typography.titleMedium)
    Text(stringResource(Res.string.settings_erase_local_body), style = MaterialTheme.typography.bodySmall)
    Spacer(Modifier.height(8.dp))
    Row(verticalAlignment = Alignment.CenterVertically) {
        Checkbox(checked = understood, onCheckedChange = { understood = it })
        Text(stringResource(Res.string.settings_erase_local_confirm))
    }
    Spacer(Modifier.height(8.dp))
    OutlinedButton(enabled = understood, onClick = erase) { Text(stringResource(Res.string.settings_erase_local_button)) }
}

/**
 * The words of the erase section, which differ by the kind of device the app runs on: a computer's say "this computer" and close the
 * app afterwards (SWR-MG-17 (c)); a phone's say "this phone" and the app starts afresh by itself (SWR-MG-17 (d)).
 */
internal class EraseTexts(
    val title: StringResource,
    val body: StringResource,
    val button: StringResource,
    val done: StringResource,
    val failed: StringResource,
    val keyKept: StringResource,
    /** The same once there is a fresh run, which may use that key: it does not say how to delete it. */
    val keyStillKept: StringResource,
    val analyticsKept: StringResource,
    val analyticsLocked: StringResource,
    val cloudKept: StringResource,
)

private val ERASE_COMPUTER_TEXT = EraseTexts(
    Res.string.settings_erase_device_title, Res.string.settings_erase_device_body, Res.string.settings_erase_device_button,
    Res.string.settings_erase_device_done, Res.string.settings_erase_device_failed, Res.string.settings_erase_device_key_kept,
    Res.string.settings_erase_device_key_still_kept,
    Res.string.settings_erase_device_analytics_kept, Res.string.settings_erase_device_analytics_locked, Res.string.settings_erase_device_cloud_kept,
)

private val ERASE_PHONE_TEXT = EraseTexts(
    Res.string.settings_erase_phone_title, Res.string.settings_erase_phone_body, Res.string.settings_erase_phone_button,
    Res.string.settings_erase_phone_done, Res.string.settings_erase_phone_failed, Res.string.settings_erase_phone_key_kept,
    Res.string.settings_erase_phone_key_kept,
    Res.string.settings_erase_phone_analytics_kept, Res.string.settings_erase_phone_analytics_locked, Res.string.settings_erase_phone_cloud_kept,
)

internal fun eraseTexts(platform: life.neurone.shared.PlatformServices) =
    if (platform.endRunAfterErase != null) ERASE_COMPUTER_TEXT else ERASE_PHONE_TEXT

/**
 * Erase this device's copy of everything the app keeps (SWR-MG-17). It cannot be undone, so the button stays disabled until the
 * person has said they understand that. The run still holds the old state in memory and must not carry on and write it back, so:
 * on a computer ([life.neurone.shared.PlatformServices.endRunAfterErase]), when it has finished the person closes the app, which the host
 * does (SWR-MG-17 (c)); on a phone ([life.neurone.shared.PlatformServices.restartAfterErase]), the host drops the run and starts a fresh one
 * the moment the erase is done, and the fresh run says what the erase reported ([ErasedNotice], SWR-MG-17 (d)). A failed erase restarts
 * nothing: it stops at the step and the person tries again.
 *
 * The run does the erasing, not the screen it was asked for on: that screen makes way for [ErasePage].
 */
@Composable
internal fun EraseDeviceSection(app: AppServices, model: EraseDeviceModel) {
    val close = app.closeAfterErase
    val text = eraseTexts(app.platform)
    val restart = if (close != null) null else app.platform.restartAfterErase
    val step by model.step.collectAsState()
    // Said already, by a person whose erase failed.
    var understood by remember { mutableStateOf(step != EraseStep.Idle) }
    Text(stringResource(text.title), style = MaterialTheme.typography.titleMedium)
    Text(stringResource(text.body), style = MaterialTheme.typography.bodySmall)
    Spacer(Modifier.height(8.dp))
    when (val s = step) {
        is EraseStep.Done -> {
            Text(stringResource(text.done))
            if (s.keyKept) Text(stringResource(text.keyKept), style = MaterialTheme.typography.bodySmall)
            if (s.analyticsIdsNotErased > 0) Text(stringResource(text.analyticsKept), style = MaterialTheme.typography.bodySmall)
            if (s.cloudAccessMayRemain) Text(stringResource(text.cloudKept), style = MaterialTheme.typography.bodySmall)
            if (close != null) {
                Spacer(Modifier.height(8.dp))
                Button(onClick = close) { Text(stringResource(Res.string.settings_erase_device_close)) }
            }
        }
        EraseStep.Running -> Busy(Res.string.settings_erase_device_running)
        else -> {
            if (s is EraseStep.Failed) Text(stringResource(text.failed), color = MaterialTheme.colorScheme.error)
            if (model.analyticsUnreadable > 0) {
                Text(stringResource(text.analyticsLocked), style = MaterialTheme.typography.bodySmall)
                Spacer(Modifier.height(8.dp))
            }
            Row(verticalAlignment = Alignment.CenterVertically) {
                Checkbox(checked = understood, onCheckedChange = { understood = it })
                Text(stringResource(Res.string.settings_erase_device_confirm))
            }
            Spacer(Modifier.height(8.dp))
            OutlinedButton(
                enabled = understood,
                onClick = { app.scope.launch { eraseThenRestart(model, restart) } },
            ) { Text(stringResource(text.button)) }
        }
    }
}

/**
 * The erase as the only page there is, from the moment the person has asked for it (SWR-MG-17). Any other would show what is being erased,
 * and what is done there is not kept. One that failed is tried again, as a clear that has begun is.
 */
@Composable
internal fun ErasePage(app: AppServices, model: EraseDeviceModel, modifier: Modifier = Modifier) {
    Column(modifier = modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(24.dp)) { EraseDeviceSection(app, model) }
}

/**
 * Runs the erase and, when it finished, hands the run to [restart] straight away, in the same coroutine, so nothing of the old run gets a
 * turn to write between the wipe and the restart (SWR-MG-17 (d)). A failed erase restarts nothing: it stopped at a step, and the person
 * tries again (SWR-MG-08). A host with no [restart] (a computer) only erases.
 */
internal suspend fun eraseThenRestart(model: EraseDeviceModel, restart: ((EraseStep.Done) -> Unit)?) {
    model.erase()
    (model.step.value as? EraseStep.Done)?.let { done -> restart?.invoke(done) }
}

/**
 * What the erase reported, shown by the first run after it (SWR-MG-17 (d)): the screen that made the erase went with the old run, so this is
 * where the person learns it finished and what it could not do (a key the system kept, analytics IDs the relay did not take, a cloud provider
 * that did not confirm). A computer's comes only at a launch, so it leaves out the line that asks for the app to be closed. Only its button
 * dismisses it, as with [ClearedNotice].
 */
@Composable
internal fun ErasedNotice(done: EraseStep.Done, platform: life.neurone.shared.PlatformServices, onDismiss: () -> Unit) {
    val text = eraseTexts(platform)
    val phone = platform.endRunAfterErase == null
    androidx.compose.material3.AlertDialog(
        onDismissRequest = {},
        title = { Text(stringResource(Res.string.settings_erase_phone_done_title)) },
        text = if (!phone && !done.keyKept) null else ({
            Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                if (phone) Text(stringResource(text.done))
                if (done.keyKept) Text(stringResource(text.keyStillKept), style = MaterialTheme.typography.bodySmall)
                if (done.analyticsIdsNotErased > 0) Text(stringResource(text.analyticsKept), style = MaterialTheme.typography.bodySmall)
                if (done.cloudAccessMayRemain) Text(stringResource(text.cloudKept), style = MaterialTheme.typography.bodySmall)
            }
        }),
        confirmButton = { TextButton(onClick = onDismiss) { Text(stringResource(Res.string.common_ok)) } },
    )
}
