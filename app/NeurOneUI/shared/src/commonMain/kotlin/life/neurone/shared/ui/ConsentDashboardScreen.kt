package life.neurone.shared.ui

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.Checkbox
import androidx.compose.material3.Divider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.RadioButton
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import org.jetbrains.compose.resources.stringResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import life.neurone.shared.KeepOffScreenCapture
import life.neurone.shared.AppServices
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.*
import life.neurone.core.consent.ConsentEngine
import life.neurone.core.consent.ConsentStore
import life.neurone.core.models.ClinicianAccessExpansionRequest
import life.neurone.core.models.ClinicianConsentGrant
import life.neurone.core.models.ClinicianUseCaseTier
import life.neurone.core.models.ResearchCategory
import life.neurone.core.models.StudyInvitation
import life.neurone.core.models.StudyParticipationRecord
import life.neurone.core.models.UHDRElement
import life.neurone.core.platform.todayIso
import life.neurone.core.common.UUID

// Ported from the ConsentDashboardView of the retired SwiftUI app, OI-UI-KMP-05 —
// the consent management surface of CLAUDE.md §6: active clinician grants · research consent
// status · study participation audit trail · pending study invitations.
//
// This screen closes OI-CONSENT-01. Before it, Android's only consent UI was
// ConsentOnboardingScreen plus a blanket-consent toggle, so grantClinicianAccess,
// revokeClinicianAccess, acceptInvitation, declineInvitation and withdrawFromStudy were
// defined and unit-tested on Android and callable by nothing — the CLAUDE.md Rev 37 shape
// (correct, tested, unreachable) at five methods instead of one. The five per-platform
// waivers in scripts/check-consent-reachability.ts came out when this screen landed; that
// gate fails if a waiver outlives the gap it records, so they could not have been left.
//
// TWO DELIBERATE DIFFERENCES FROM THE RETIRED SWIFTUI APP, both noted rather than silently absorbed:
//  1. L3 posture is a switch here, not the one-way "Stop pre-approving studies" button.
//     Android could already re-grant blanket consent from this tab and losing that would be
//     a regression; turning it OFF now goes through the confirmation the retired SwiftUI app showed, and
//     through the same named withdrawBlanketResearchConsent() path (§6.2.5), so the
//     analytics teardown is explicit at the call site as well as guarded at the store.
//  2. The grant form shows the tier's derived UHDR elements (can-see / cannot-see, §6.1
//     minimum necessary) where the retired SwiftUI app showed a use-case picker. It discarded that picker's
//     selection when it built the grant — approvedElements comes from the tier either way
//     — so porting the picker would port a control that decides nothing.
//
// Consent element, category and tier labels come from :core's `displayName`, which is
// English-only: :core is a pure-JVM module by design (no Android plugin, ISC-2..4) so it
// cannot name Res.string. That is the standing common/core/ backlog item in
// check-locale-strings.ts PENDING_PATHS, and it is how every other Android consent screen
// renders these same enums today.

private sealed interface DashboardRoute {
    data object Dashboard : DashboardRoute
    data object ResearchPreferences : DashboardRoute
    data object Portal : DashboardRoute
    data object NewClinicianGrant : DashboardRoute
    data class Invitation(val invitation: StudyInvitation) : DashboardRoute
    data class ExpansionRequest(val request: ClinicianAccessExpansionRequest) : DashboardRoute
}

@Composable
fun ConsentDashboardScreen(app: AppServices, modifier: Modifier = Modifier) {
    // Kept out of screenshots, screen recording and the app switcher while on show (REQ-SW03-36 (b)).
    KeepOffScreenCapture()
    val store = app.consentStore
    var route by remember { mutableStateOf<DashboardRoute>(DashboardRoute.Dashboard) }
    // ConsentStore is not observable (the @Published observation of the retired SwiftUI app was not carried over); bump to
    // re-read it after a mutation, as ResearchPortalScreen does.
    var version by remember { mutableIntStateOf(0) }

    when (val current = route) {
        is DashboardRoute.Portal -> ResearchPortalScreen(
            store = app.researchSuggestionStore,
            onBack = { route = DashboardRoute.Dashboard },
            modifier = modifier,
        )

        is DashboardRoute.ResearchPreferences -> ConsentOnboardingScreen(
            store = store,
            onComplete = {
                version++
                route = DashboardRoute.Dashboard
            },
            modifier = modifier,
        )

        is DashboardRoute.NewClinicianGrant -> NewClinicianGrantScreen(
            onGrant = { grant ->
                // False when the store refused the grant, which the form's own check makes rare (the day
                // changed while it was open). The form then stays up, with its end date marked.
                if (store.grantClinicianAccess(grant)) {
                    version++
                    route = DashboardRoute.Dashboard
                }
            },
            onCancel = { route = DashboardRoute.Dashboard },
            modifier = modifier,
        )

        is DashboardRoute.Invitation -> StudyInvitationScreen(
            invitation = current.invitation,
            onAccept = {
                store.acceptInvitation(current.invitation.studyId)
                version++
                route = DashboardRoute.Dashboard
            },
            onDecline = {
                store.declineInvitation(current.invitation.studyId)
                version++
                route = DashboardRoute.Dashboard
            },
            onAskQuestion = {
                store.askQuestionAboutInvitation(current.invitation.studyId)
                version++
                route = DashboardRoute.Dashboard
            },
            onBack = { route = DashboardRoute.Dashboard },
            modifier = modifier,
        )

        is DashboardRoute.ExpansionRequest -> ClinicianExpansionRequestScreen(
            store = store,
            request = current.request,
            onDecided = {
                version++
                route = DashboardRoute.Dashboard
            },
            onBack = { route = DashboardRoute.Dashboard },
            modifier = modifier,
        )

        is DashboardRoute.Dashboard -> DashboardContent(
            store = store,
            version = version,
            onChanged = { version++ },
            onNavigate = { route = it },
            modifier = modifier,
        )
    }
}

@Composable
private fun DashboardContent(
    store: ConsentStore,
    version: Int,
    onChanged: () -> Unit,
    onNavigate: (DashboardRoute) -> Unit,
    modifier: Modifier = Modifier,
) {
    // `version` is read through these remembers, so a mutation recomposes the whole screen.
    val grants = remember(version) { store.clinicianGrants }
    val research = remember(version) { store.researchConsent }
    val participations = remember(version) { store.studyParticipations }
    // An invitation is offered only while it can be answered: the record of the person's choices is readable
    // and their consent still covers the study (`REQ-CONSENT-19` d, `REQ-CONSENT-20` b). acceptInvitation
    // refuses on the same condition, so nothing is shown that the person could only answer in vain.
    val recordUnreadable = remember(version) { store.consentRecordUnreadable }
    val invitations = remember(version) {
        store.pendingInvitations.filter {
            it.isOpen && !store.consentRecordUnreadable &&
                ConsentEngine.covers(store.researchConsent, it.researchCategories) &&
                ConsentEngine.notExpired(it.expiresOnDay, todayIso())
        }
    }
    val expansions = remember(version) { store.expansionRequests.filter { it.isPending } }

    var grantPendingRevoke by remember { mutableStateOf<ClinicianConsentGrant?>(null) }
    var participationPendingWithdraw by remember { mutableStateOf<StudyParticipationRecord?>(null) }
    var showBlanketWithdrawConfirmation by remember { mutableStateOf(false) }

    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(24.dp),
    ) {
        Text(stringResource(Res.string.dashboard_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(20.dp))

        // ── Clinician access (§6.1) ──────────────────────────────────────
        SectionHeader(stringResource(Res.string.dashboard_section_clinicians))
        if (grants.isEmpty()) {
            Text(
                stringResource(Res.string.dashboard_no_clinicians),
                style = MaterialTheme.typography.bodyMedium,
            )
        } else {
            for (grant in grants) {
                ClinicianGrantCard(grant = grant, onRevoke = { grantPendingRevoke = grant })
            }
        }
        Spacer(Modifier.height(8.dp))
        OutlinedButton(onClick = { onNavigate(DashboardRoute.NewClinicianGrant) }) {
            Text(stringResource(Res.string.dashboard_add_clinician))
        }
        Spacer(Modifier.height(8.dp))
        Text(
            stringResource(Res.string.dashboard_clinicians_footer),
            style = MaterialTheme.typography.bodySmall,
        )

        Spacer(Modifier.height(20.dp))
        Divider()
        Spacer(Modifier.height(20.dp))

        // ── Clinician access change requests (§6.1) ──────────────────────
        // §6.1's persistent user notification. A section on the consent dashboard rather than a
        // transient banner: the request outlives any one launch of the app, and the place the user
        // manages clinician access is where a change to it should appear.
        SectionHeader(stringResource(Res.string.dashboard_section_access_requests))
        if (expansions.isEmpty()) {
            Text(
                stringResource(Res.string.expansion_none),
                style = MaterialTheme.typography.bodyMedium,
            )
        } else {
            for (request in expansions) {
                val grant = grants.firstOrNull { it.id == request.grantId }
                val differential = grant?.let { ConsentEngine.accessDifferential(it, request, todayIso()) }
                // A pending request whose differential no longer holds — the grant was revoked,
                // already widened, or is no longer in force — is not rendered. approveExpansion fails closed on the same
                // condition, so there is nothing here the user could usefully answer.
                if (differential != null) {
                    Card(Modifier.fillMaxWidth().padding(vertical = 4.dp)) {
                        Column(Modifier.padding(16.dp)) {
                            Text(
                                stringResource(
                                    Res.string.expansion_header_format,
                                    differential.clinicianName,
                                    differential.organization,
                                ),
                                style = MaterialTheme.typography.titleSmall,
                            )
                            Text(
                                stringResource(
                                    Res.string.expansion_tier_change_format,
                                    differential.fromTier.displayName,
                                    differential.toTier.displayName,
                                ),
                                style = MaterialTheme.typography.bodySmall,
                            )
                            val askedOn = request.questionSentOnDay
                            Text(
                                if (askedOn != null) {
                                    stringResource(Res.string.expansion_asked_label, askedOn)
                                } else {
                                    stringResource(Res.string.expansion_pending_badge)
                                },
                                style = MaterialTheme.typography.labelSmall,
                            )
                            Spacer(Modifier.height(8.dp))
                            OutlinedButton(
                                onClick = { onNavigate(DashboardRoute.ExpansionRequest(request)) },
                            ) {
                                Text(stringResource(Res.string.expansion_review_button))
                            }
                        }
                    }
                }
            }
        }

        Spacer(Modifier.height(20.dp))
        Divider()
        Spacer(Modifier.height(20.dp))

        // ── Research consent (§6.2) ──────────────────────────────────────
        SectionHeader(stringResource(Res.string.dashboard_section_research))
        // The stored record could not be read, so what follows shows defaults, not what the person chose.
        // Said first and plainly: until they choose again nothing is admitted (`REQ-CONSENT-20`).
        if (recordUnreadable) {
            Text(
                stringResource(Res.string.dashboard_consent_unreadable),
                style = MaterialTheme.typography.bodyMedium,
                fontWeight = FontWeight.Medium,
            )
            Spacer(Modifier.height(8.dp))
        }
        // Contact status first: it belongs to the section, not to the category list below it.
        Text(
            if (research.contactConsentGranted) {
                stringResource(Res.string.dashboard_contact_format, redactedContact(research.contactMethod))
            } else {
                stringResource(Res.string.dashboard_no_contact)
            },
            style = MaterialTheme.typography.bodySmall,
        )
        WithdrawnNote(withdrawnDay(research.contactConsentGranted, research.contactConsentWithdrawnAt))
        Spacer(Modifier.height(12.dp))

        // L3 posture is its own control, separate from the L2 category list below, because
        // they are separate axes (§6.2.2): scope versus ask-me-each-time.
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text(stringResource(Res.string.and_ui_blanket_research_consent), Modifier.weight(1f))
            Switch(
                checked = research.blanketConsentGranted,
                onCheckedChange = { on ->
                    if (on) {
                        store.updateResearchConsent(research.copy(blanketConsentGranted = true))
                        onChanged()
                    } else {
                        // Confirm first — the teardown it triggers is not obvious from the
                        // control (§6.0), so the dialog states it before anything happens.
                        showBlanketWithdrawConfirmation = true
                    }
                },
            )
        }
        if (!research.blanketConsentGranted) {
            // "You are asked about each study" is simply false after a blanket withdrawal: the
            // device refuses every descriptor (§6.0). Say what is in force and where to undo it.
            val withdrawnOn = research.blanketConsentWithdrawnOnDay
            Text(
                if (research.blanketConsentWithdrawn && withdrawnOn != null) {
                    stringResource(Res.string.dashboard_research_stopped_format, withdrawnOn)
                } else {
                    stringResource(Res.string.dashboard_posture_asked)
                },
                style = MaterialTheme.typography.bodySmall,
            )
        } else {
            // §6.2: L3 carries the irreversibility notice wherever its control is on.
            Spacer(Modifier.height(8.dp))
            Text(stringResource(Res.string.consent_important_label), fontWeight = FontWeight.Medium)
            Text(
                stringResource(Res.string.consent_irreversibility_notice),
                style = MaterialTheme.typography.bodySmall,
            )
        }

        Spacer(Modifier.height(12.dp))

        // The summary line sits directly above the category list it describes, with nothing between them: it
        // reads as that list's heading, not as a caption of the blanket switch above.
        // Three postures, not two. "Never asked" and "said stop" both have
        // blanketConsentGranted == false, so the flag alone would show a withdrawn user the
        // per-category summary while the ingestion gate refuses every study they are sent (§6.0).
        Text(
            when {
                research.blanketConsentGranted ->
                    stringResource(Res.string.dashboard_blanket_approved)
                research.blanketConsentWithdrawn ->
                    stringResource(Res.string.dashboard_research_stopped)
                else -> stringResource(Res.string.dashboard_per_category)
            },
            style = MaterialTheme.typography.titleSmall,
        )
        Spacer(Modifier.height(4.dp))
        for (category in ResearchCategory.entries) {
            val granted = research.categoryConsents[category] ?: false
            // Read-only status, not an editing control: L2 scope is edited in Research
            // Preferences and committed through updateResearchConsent, which is what carries
            // the §6.2.5 transition guard. A second write path here would bypass it.
            Row(
                Modifier.fillMaxWidth().padding(vertical = 2.dp),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Column(Modifier.weight(1f)) {
                    Text(category.displayName, style = MaterialTheme.typography.bodyMedium)
                    WithdrawnNote(withdrawnDay(granted, research.categoryWithdrawnAt[category]))
                }
                Checkbox(checked = granted, onCheckedChange = null, enabled = false)
            }
        }

        Spacer(Modifier.height(20.dp))
        Divider()
        Spacer(Modifier.height(20.dp))

        // ── Study participation audit trail (§5.3) ───────────────────────
        SectionHeader(stringResource(Res.string.dashboard_section_study_history))
        if (participations.isEmpty()) {
            Text(
                stringResource(Res.string.dashboard_no_studies),
                style = MaterialTheme.typography.bodyMedium,
            )
        } else {
            for (record in participations) {
                StudyParticipationCard(
                    record = record,
                    onWithdraw = { participationPendingWithdraw = record },
                )
            }
        }

        Spacer(Modifier.height(20.dp))
        Divider()
        Spacer(Modifier.height(20.dp))

        // ── Pending study invitations (§6.3) ─────────────────────────────
        SectionHeader(stringResource(Res.string.dashboard_section_pending))
        if (invitations.isEmpty()) {
            Text(
                stringResource(Res.string.dashboard_no_invitations),
                style = MaterialTheme.typography.bodyMedium,
            )
        } else {
            for (invitation in invitations) {
                Card(
                    Modifier.fillMaxWidth().padding(vertical = 4.dp),
                ) {
                    Column(Modifier.padding(16.dp)) {
                        Text(invitation.studyTitle, style = MaterialTheme.typography.titleMedium)
                        Text(
                            stringResource(Res.string.invitation_study_id_format, invitation.studyId),
                            style = MaterialTheme.typography.bodySmall,
                        )
                        // The row carries its posture: a consent request is waiting on the user,
                        // an engagement notification is telling them about a study they are
                        // already in under L3 (§6.2). A row that looked the same either way would
                        // leave the user to guess which.
                        Text(
                            if (invitation.participatesWithoutAnswer) {
                                stringResource(Res.string.invitation_engagement_badge)
                            } else {
                                stringResource(Res.string.invitation_request_badge)
                            },
                            style = MaterialTheme.typography.labelSmall,
                        )
                        Spacer(Modifier.height(8.dp))
                        OutlinedButton(onClick = { onNavigate(DashboardRoute.Invitation(invitation)) }) {
                            Text(
                                if (invitation.participatesWithoutAnswer) {
                                    stringResource(Res.string.invitation_engagement_title)
                                } else {
                                    stringResource(Res.string.invitation_title)
                                },
                            )
                        }
                    }
                }
            }
        }

        Spacer(Modifier.height(24.dp))

        // ── Research preferences + portal ────────────────────────────────
        Text(stringResource(Res.string.portal_research_ideas), style = MaterialTheme.typography.titleMedium)
        Text(
            stringResource(Res.string.and_ui_suggest_studies_vote_and_register_interest_i),
            style = MaterialTheme.typography.bodySmall,
        )
        Spacer(Modifier.height(8.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedButton(onClick = { onNavigate(DashboardRoute.ResearchPreferences) }) {
                Text(stringResource(Res.string.dashboard_research_prefs_button))
            }
            OutlinedButton(onClick = { onNavigate(DashboardRoute.Portal) }) {
                Text(stringResource(Res.string.and_ui_open_research_portal))
            }
        }
    }

    // ── Confirmations ────────────────────────────────────────────────────

    grantPendingRevoke?.let { grant ->
        AlertDialog(
            onDismissRequest = { grantPendingRevoke = null },
            title = { Text(stringResource(Res.string.dashboard_revoke_dialog_title)) },
            text = {
                Text(
                    stringResource(
                        Res.string.dashboard_revoke_message_format,
                        grant.clinicianName,
                        grant.clinicianOrganization,
                    ),
                )
            },
            confirmButton = {
                TextButton(onClick = {
                    store.revokeClinicianAccess(grant.id)
                    grantPendingRevoke = null
                    onChanged()
                }) {
                    Text(stringResource(Res.string.dashboard_revoke_access_format, grant.clinicianName))
                }
            },
            dismissButton = {
                TextButton(onClick = { grantPendingRevoke = null }) {
                    Text(stringResource(Res.string.common_cancel))
                }
            },
        )
    }

    participationPendingWithdraw?.let { record ->
        AlertDialog(
            onDismissRequest = { participationPendingWithdraw = null },
            title = { Text(stringResource(Res.string.dashboard_withdraw_dialog_title)) },
            text = { Text(stringResource(Res.string.dashboard_withdraw_dialog_message)) },
            confirmButton = {
                TextButton(onClick = {
                    store.withdrawFromStudy(record.studyId)
                    participationPendingWithdraw = null
                    onChanged()
                }) {
                    Text(stringResource(Res.string.dashboard_withdraw_from_format, record.studyId))
                }
            },
            dismissButton = {
                TextButton(onClick = { participationPendingWithdraw = null }) {
                    Text(stringResource(Res.string.common_cancel))
                }
            },
        )
    }

    if (showBlanketWithdrawConfirmation) {
        AlertDialog(
            onDismissRequest = { showBlanketWithdrawConfirmation = false },
            title = { Text(stringResource(Res.string.dashboard_stop_preapproving_dialog_title)) },
            text = { Text(stringResource(Res.string.dashboard_stop_preapproving_message)) },
            confirmButton = {
                TextButton(onClick = {
                    // The named path, not an edit-and-commit: the §6.0 analytics teardown is
                    // explicit at the call site as well as guarded at the store's ingestion
                    // point (§6.2.5).
                    store.withdrawBlanketResearchConsent()
                    showBlanketWithdrawConfirmation = false
                    onChanged()
                }) { Text(stringResource(Res.string.dashboard_stop_preapproving_confirm)) }
            },
            dismissButton = {
                TextButton(onClick = { showBlanketWithdrawConfirmation = false }) {
                    Text(stringResource(Res.string.common_cancel))
                }
            },
        )
    }
}

@Composable
private fun SectionHeader(text: String) {
    Text(text, style = MaterialTheme.typography.titleMedium)
    Spacer(Modifier.height(8.dp))
}

@Composable
private fun ClinicianGrantCard(grant: ClinicianConsentGrant, onRevoke: () -> Unit) {
    Card(Modifier.fillMaxWidth().padding(vertical = 4.dp)) {
        Column(Modifier.padding(16.dp)) {
            Row(
                Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Column(Modifier.weight(1f)) {
                    Text(grant.clinicianName, style = MaterialTheme.typography.titleSmall)
                    Text(grant.clinicianOrganization, style = MaterialTheme.typography.bodySmall)
                    Text(grant.tier.monthlyPrice, style = MaterialTheme.typography.labelSmall)
                }
                // A revoked grant stays on the dashboard as the record of who had access (§5.1, `OI-PRIV-64`); there is
                // nothing left on it to revoke.
                if (grant.revokedOnDay == null) {
                    TextButton(onClick = onRevoke) {
                        Text(stringResource(Res.string.dashboard_revoke_button))
                    }
                }
            }
            // What this grant actually reaches — the §6.1 minimum-necessary set for its tier.
            Text(
                stringResource(Res.string.dashboard_access_format, elementList(grant.approvedElements)),
                style = MaterialTheme.typography.labelSmall,
            )
            // A "from today onwards only" answer to §6.1's retroactive question has to stay
            // visible after the decision, or the user cannot tell which of the two answers they
            // gave. Absent when every scope covers prior data, which is the ordinary case.
            if (grant.forwardOnlyElements.isNotEmpty()) {
                Text(
                    stringResource(
                        Res.string.dashboard_forward_only_format,
                        elementList(grant.forwardOnlyElements),
                    ),
                    style = MaterialTheme.typography.labelSmall,
                )
            }
            Text(
                stringResource(Res.string.dashboard_granted_format, grant.grantedAtDay),
                style = MaterialTheme.typography.labelSmall,
            )
            // §5.1: clinician access is time-limited. A grant past its last day, or one stored with none,
            // reaches nothing (`REQ-CONSENT-18`), and the card says which rather than looking current.
            val expiry = grant.expiresAtDay
            val revoked = grant.revokedOnDay
            Text(
                when {
                    revoked != null -> stringResource(Res.string.dashboard_grant_revoked_format, revoked)
                    expiry == null -> stringResource(Res.string.dashboard_grant_no_end_date)
                    grant.isInForce(todayIso()) -> stringResource(Res.string.dashboard_expires_format, expiry)
                    else -> stringResource(Res.string.dashboard_grant_ended_format, expiry)
                },
                style = MaterialTheme.typography.labelSmall,
            )
        }
    }
}

@Composable
private fun StudyParticipationCard(
    record: StudyParticipationRecord,
    onWithdraw: () -> Unit,
) {
    Card(Modifier.fillMaxWidth().padding(vertical = 4.dp)) {
        Row(
            Modifier.fillMaxWidth().padding(16.dp),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Column(Modifier.weight(1f)) {
                Text(record.studyId, style = MaterialTheme.typography.titleSmall)
                // Joining and sending are different facts (`REQ-CONSENT-21`): the second line appears only
                // once an extract has gone out.
                record.enrolledOnDay?.let { joined ->
                    Text(
                        stringResource(Res.string.dashboard_study_joined_format, joined),
                        style = MaterialTheme.typography.bodySmall,
                    )
                }
                record.transmittedAtDay?.let { sent ->
                    Text(
                        stringResource(Res.string.dashboard_data_shared_format, sent),
                        style = MaterialTheme.typography.bodySmall,
                    )
                }
                if (!record.isActive) {
                    Text(
                        stringResource(Res.string.dashboard_withdrawn_label),
                        style = MaterialTheme.typography.labelSmall,
                    )
                    WithdrawnNote(record.withdrawnAtDay)
                }
            }
            if (record.isActive) {
                TextButton(onClick = onWithdraw) {
                    Text(stringResource(Res.string.dashboard_withdraw_button))
                }
            }
        }
    }
}

/**
 * Study invitation detail — port of StudyInvitationView from the retired SwiftUI app.
 *
 * Both postures render from the same invitation, and the screen says which one it is rather than
 * leaving it to be inferred from the buttons. §6.2 locks that an L3 user "still receives per-study
 * *engagement* notifications, **not consent requests**": they are in the study already, so this
 * screen tells them so and offers the per-study opt-out, and there is nothing here to accept.
 *
 * What the researchers can see, what they cannot, and the irreversibility notice are all derived
 * on the device — `cannotLearn` is the complement of the approved elements and the notice is a
 * locale key. Neither travels with the descriptor: the party asking for access supplies the
 * study's facts, not the sentences describing them. Accepting goes through a confirmation that
 * repeats the notice (ISC-79 of the retired SwiftUI app); declining a consent request does not, because declining is the
 * reversible direction, while *leaving* a study under L3 does, because it is not.
 */
@Composable
private fun StudyInvitationScreen(
    invitation: StudyInvitation,
    onAccept: () -> Unit,
    onDecline: () -> Unit,
    onAskQuestion: () -> Unit,
    onBack: () -> Unit,
    modifier: Modifier = Modifier,
) {
    var showParticipateConfirmation by remember { mutableStateOf(false) }
    var showLeaveConfirmation by remember { mutableStateOf(false) }
    val isEngagementNotification = invitation.participatesWithoutAnswer

    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(24.dp),
    ) {
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            TextButton(onClick = onBack) { Text(stringResource(Res.string.consent_back_button)) }
            Text(
                if (isEngagementNotification) {
                    stringResource(Res.string.invitation_engagement_title)
                } else {
                    stringResource(Res.string.invitation_title)
                },
                style = MaterialTheme.typography.titleMedium,
            )
        }
        Spacer(Modifier.height(12.dp))

        Text(invitation.studyTitle, style = MaterialTheme.typography.headlineSmall)
        Text(
            stringResource(Res.string.invitation_study_id_format, invitation.studyId),
            style = MaterialTheme.typography.bodySmall,
        )

        if (isEngagementNotification) {
            Spacer(Modifier.height(12.dp))
            Text(
                stringResource(Res.string.invitation_engagement_heading),
                fontWeight = FontWeight.Medium,
            )
            Text(
                stringResource(Res.string.invitation_engagement_body),
                style = MaterialTheme.typography.bodySmall,
            )
        }

        Spacer(Modifier.height(16.dp))
        Divider()
        Spacer(Modifier.height(16.dp))

        Text(stringResource(Res.string.invitation_can_see_heading), fontWeight = FontWeight.Medium)
        Text(elementList(invitation.approvedElements), style = MaterialTheme.typography.bodySmall)

        Spacer(Modifier.height(12.dp))
        Text(stringResource(Res.string.invitation_cannot_see_heading), fontWeight = FontWeight.Medium)
        Text(elementList(invitation.cannotLearn), style = MaterialTheme.typography.bodySmall)

        // The §5.3 parameters the ingestion gate checked, shown rather than merely enforced:
        // they are what "anonymised" means for this study.
        Spacer(Modifier.height(12.dp))
        Text(
            stringResource(
                Res.string.invitation_anonymisation_format,
                invitation.kAnonymity,
                invitation.dateRoundingDays,
            ),
            style = MaterialTheme.typography.bodySmall,
        )

        Spacer(Modifier.height(16.dp))
        Text(stringResource(Res.string.invitation_important_label), fontWeight = FontWeight.Medium)
        Text(
            stringResource(Res.string.consent_irreversibility_notice),
            style = MaterialTheme.typography.bodySmall,
        )

        val askedOn = invitation.questionSentOnDay
        if (askedOn != null) {
            Spacer(Modifier.height(12.dp))
            Text(
                stringResource(Res.string.invitation_asked_label, askedOn),
                style = MaterialTheme.typography.bodySmall,
            )
        }

        Spacer(Modifier.height(24.dp))
        if (isEngagementNotification) {
            // No accept: L3 already answered. The only decision left is to leave, which withdraws
            // the participation ingestion recorded.
            OutlinedButton(onClick = { showLeaveConfirmation = true }) {
                Text(stringResource(Res.string.invitation_leave_button))
            }
        } else {
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                OutlinedButton(onClick = onDecline) {
                    Text(stringResource(Res.string.invitation_decline_button))
                }
                Button(onClick = { showParticipateConfirmation = true }) {
                    Text(stringResource(Res.string.invitation_participate_button))
                }
            }
            // §6.3 step 4's third response. It decides nothing, so it is not one of the two
            // answer buttons: the invitation stays open behind it.
            Spacer(Modifier.height(8.dp))
            TextButton(onClick = onAskQuestion) {
                Text(stringResource(Res.string.invitation_ask_button))
            }
            Text(
                stringResource(Res.string.invitation_ask_explainer),
                style = MaterialTheme.typography.bodySmall,
            )
        }
    }

    if (showParticipateConfirmation) {
        AlertDialog(
            onDismissRequest = { showParticipateConfirmation = false },
            title = { Text(stringResource(Res.string.invitation_confirm_dialog_title)) },
            text = { Text(stringResource(Res.string.consent_irreversibility_notice)) },
            confirmButton = {
                TextButton(onClick = {
                    showParticipateConfirmation = false
                    onAccept()
                }) { Text(stringResource(Res.string.invitation_confirm_button)) }
            },
            dismissButton = {
                TextButton(onClick = { showParticipateConfirmation = false }) {
                    Text(stringResource(Res.string.common_cancel))
                }
            },
        )
    }

    if (showLeaveConfirmation) {
        AlertDialog(
            onDismissRequest = { showLeaveConfirmation = false },
            title = { Text(stringResource(Res.string.invitation_leave_dialog_title)) },
            text = { Text(stringResource(Res.string.consent_irreversibility_notice)) },
            confirmButton = {
                TextButton(onClick = {
                    showLeaveConfirmation = false
                    onDecline()
                }) { Text(stringResource(Res.string.invitation_leave_confirm_button)) }
            },
            dismissButton = {
                TextButton(onClick = { showLeaveConfirmation = false }) {
                    Text(stringResource(Res.string.common_cancel))
                }
            },
        )
    }
}

/**
 * §6.1's access-expansion review — port of ClinicianExpansionRequestView from the retired SwiftUI app.
 *
 * The decisions are on separate steps, not two controls on one screen. §6.1 requires retroactive
 * and prospective access to be "presented as separate consent decisions even if made
 * simultaneously", and a single screen carrying an Approve button and a history checkbox presents
 * one decision with a modifier on it. Approving here answers only the forward-looking question;
 * the history question is asked afterwards, on its own, and says in as many words that the user
 * may answer it either way.
 *
 * There is no "deny" on the second step. By then the user has approved the expansion going
 * forward, and the two answers to what remains — earlier sessions in, or earlier sessions out —
 * are both there, as buttons of equal weight.
 */
@Composable
private fun ClinicianExpansionRequestScreen(
    store: ConsentStore,
    request: ClinicianAccessExpansionRequest,
    onDecided: () -> Unit,
    onBack: () -> Unit,
    modifier: Modifier = Modifier,
) {
    var askingAboutHistory by remember { mutableStateOf(false) }
    var questionSent by remember { mutableStateOf(false) }

    val grant = store.clinicianGrants.firstOrNull { it.id == request.grantId }
    val differential = grant?.let { ConsentEngine.accessDifferential(it, request, todayIso()) }
    if (differential == null) {
        // Stale request: the grant went away or was already widened past this tier. Nothing here
        // can be answered honestly, so the screen renders nothing and leaves. The navigation is a
        // side effect, so it goes through LaunchedEffect rather than firing during composition.
        LaunchedEffect(request.id) { onBack() }
        return
    }

    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(24.dp),
    ) {
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            TextButton(onClick = onBack) { Text(stringResource(Res.string.consent_back_button)) }
            Text(
                stringResource(Res.string.expansion_title),
                style = MaterialTheme.typography.titleMedium,
            )
        }
        Spacer(Modifier.height(12.dp))

        Text(
            stringResource(
                Res.string.expansion_header_format,
                differential.clinicianName,
                differential.organization,
            ),
            style = MaterialTheme.typography.headlineSmall,
        )
        Text(
            stringResource(
                Res.string.expansion_tier_change_format,
                differential.fromTier.displayName,
                differential.toTier.displayName,
            ),
            style = MaterialTheme.typography.bodyMedium,
        )
        Text(
            stringResource(Res.string.expansion_price_format, differential.toTier.monthlyPrice),
            style = MaterialTheme.typography.bodySmall,
        )

        Spacer(Modifier.height(16.dp))
        Divider()
        Spacer(Modifier.height(16.dp))

        when {
            questionSent -> {
                // Asking is not deciding: the request stays pending, and the copy says so rather
                // than implying a message was delivered — there is no outbound clinician channel
                // yet (OI-CONSENT-05).
                Text(stringResource(Res.string.expansion_ask_button), fontWeight = FontWeight.Medium)
                Text(
                    stringResource(Res.string.expansion_ask_explainer),
                    style = MaterialTheme.typography.bodyMedium,
                )
                Spacer(Modifier.height(16.dp))
                OutlinedButton(onClick = onDecided) {
                    Text(stringResource(Res.string.consent_back_button))
                }
            }

            askingAboutHistory -> {
                ElementListBlock(
                    heading = stringResource(Res.string.expansion_newly_visible_heading),
                    elements = differential.newlyVisibleElements,
                )
                Spacer(Modifier.height(16.dp))
                Text(
                    stringResource(Res.string.expansion_history_heading),
                    fontWeight = FontWeight.Medium,
                )
                Text(
                    stringResource(Res.string.expansion_history_body, differential.clinicianName),
                    style = MaterialTheme.typography.bodyMedium,
                )
                Spacer(Modifier.height(16.dp))
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedButton(
                        onClick = {
                            store.approveExpansion(request.id, includePriorData = false)
                            onDecided()
                        },
                        modifier = Modifier.fillMaxWidth(),
                    ) {
                        Text(stringResource(Res.string.expansion_history_forward_only_button))
                    }
                    OutlinedButton(
                        onClick = {
                            store.approveExpansion(request.id, includePriorData = true)
                            onDecided()
                        },
                        modifier = Modifier.fillMaxWidth(),
                    ) {
                        Text(stringResource(Res.string.expansion_history_include_button))
                    }
                }
            }

            else -> {
                // The differential consent document. What is new is listed first and on its own,
                // because the change is the thing being consented to; the unchanged sets are
                // context.
                ElementListBlock(
                    heading = stringResource(Res.string.expansion_newly_visible_heading),
                    elements = differential.newlyVisibleElements,
                )
                Spacer(Modifier.height(12.dp))
                ElementListBlock(
                    heading = stringResource(Res.string.expansion_already_visible_heading),
                    elements = differential.alreadyVisibleElements,
                )
                Spacer(Modifier.height(12.dp))
                ElementListBlock(
                    heading = stringResource(Res.string.expansion_still_withheld_heading),
                    elements = differential.stillNotAccessibleElements,
                )

                Spacer(Modifier.height(16.dp))
                Divider()
                Spacer(Modifier.height(16.dp))

                Text(
                    stringResource(Res.string.expansion_prospective_heading),
                    fontWeight = FontWeight.Medium,
                )
                Text(
                    stringResource(Res.string.expansion_prospective_body, differential.clinicianName),
                    style = MaterialTheme.typography.bodyMedium,
                )
                Spacer(Modifier.height(16.dp))
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Button(
                        onClick = { askingAboutHistory = true },
                        modifier = Modifier.fillMaxWidth(),
                    ) {
                        Text(stringResource(Res.string.expansion_approve_button))
                    }
                    OutlinedButton(
                        onClick = {
                            store.denyExpansion(request.id)
                            onDecided()
                        },
                        modifier = Modifier.fillMaxWidth(),
                    ) {
                        Text(stringResource(Res.string.expansion_deny_button))
                    }
                    OutlinedButton(
                        onClick = {
                            store.askQuestionAboutExpansion(request.id)
                            questionSent = true
                        },
                        modifier = Modifier.fillMaxWidth(),
                    ) {
                        Text(stringResource(Res.string.expansion_ask_button))
                    }
                }
            }
        }
    }
}

@Composable
private fun ElementListBlock(heading: String, elements: Set<UHDRElement>) {
    Text(heading, fontWeight = FontWeight.Medium)
    Text(elementList(elements), style = MaterialTheme.typography.bodySmall)
}

/**
 * New clinician grant — port of NewClinicianGrantView from the retired SwiftUI app.
 *
 * §6.1's initial-grant flow, in two steps for the same reason the expansion flow is in two:
 * *retroactive and prospective access are always presented as separate decisions*.
 *
 * **Step 1 — what.** Name, organisation, tier, and the use cases. §6.1's principle is that the
 * user consents to a use case and the system derives the minimum necessary UHDR elements, so the
 * picker decides the grant (`OI-CONSENT-04`) and the can-see / cannot-see lists below it are the
 * live consequence of the selection. This screen previously showed those lists derived from the
 * **tier**, because the retired SwiftUI app collected a use-case selection and dropped it; with the selection
 * load-bearing on both platforms, the library is ported and the lists follow it.
 *
 * **Step 2 — how far back.** The history question, asked afterwards and on its own, with both
 * answers as buttons of equal weight (`OI-CONSENT-06`). It used to not be asked at all: a grant
 * with no scopes falls back to *the tier's elements, from the grant day, prior data included* —
 * one answer to a question nobody put.
 */
@Composable
private fun NewClinicianGrantScreen(
    onGrant: (ClinicianConsentGrant) -> Unit,
    onCancel: () -> Unit,
    modifier: Modifier = Modifier,
) {
    var name by remember { mutableStateOf("") }
    var organization by remember { mutableStateOf("") }
    var tier by remember { mutableStateOf(ClinicianUseCaseTier.MONITOR) }
    var selectedUseCaseIds by remember { mutableStateOf(emptySet<String>()) }
    var askingHistory by remember { mutableStateOf(false) }
    // The last day of access. Empty to start with: §5.1 makes access time-limited, and how long is the
    // person's decision, so no end date is filled in for them (`REQ-CONSENT-18`).
    var expiresAtDay by remember { mutableStateOf("") }
    val expiryValid = ConsentStore.isIsoDay(expiresAtDay) && expiresAtDay >= todayIso()

    val availableUseCases = ConsentEngine.useCasesAvailableFor(tier)
    // The scope the grant would carry. Built with includesPriorData = false only to read its
    // element set; the real answer arrives on step 2 and is what the committed scope carries.
    val approved = ConsentEngine.initialAccessScope(
        selectedUseCaseIds = selectedUseCaseIds,
        tier = tier,
        grantedAtDay = todayIso(),
        includesPriorData = false,
    ).elements
    val withheld = UHDRElement.entries.filterNot { it in approved }.toSet()
    // The Research tier has no library to pick from — its elements are IRB-defined per study
    // descriptor (§6.3) — so it is the one tier a grant may be made at with nothing selected.
    val canProceed = name.isNotBlank() && organization.isNotBlank() && expiryValid &&
        (tier == ClinicianUseCaseTier.RESEARCH || selectedUseCaseIds.isNotEmpty())

    fun commit(includePriorData: Boolean) {
        val today = todayIso()
        onGrant(
            ClinicianConsentGrant(
                id = UUID.randomUUID().toString(),
                clinicianName = name.trim(),
                clinicianOrganization = organization.trim(),
                tier = tier,
                grantedAtDay = today,
                expiresAtDay = expiresAtDay,
                isActive = true,
                accessScopes = listOf(
                    ConsentEngine.initialAccessScope(
                        selectedUseCaseIds = selectedUseCaseIds,
                        tier = tier,
                        grantedAtDay = today,
                        includesPriorData = includePriorData,
                    ),
                ),
                useCaseIds = selectedUseCaseIds.sorted(),
            ),
        )
    }

    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(24.dp),
    ) {
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            TextButton(onClick = onCancel) { Text(stringResource(Res.string.common_cancel)) }
            Text(stringResource(Res.string.clinician_grant_title), style = MaterialTheme.typography.titleMedium)
            if (askingHistory) {
                TextButton(onClick = { askingHistory = false }) {
                    Text(stringResource(Res.string.common_back))
                }
            } else {
                Button(
                    onClick = { askingHistory = true },
                    enabled = canProceed,
                ) { Text(stringResource(Res.string.clinician_grant_continue_button)) }
            }
        }
        Spacer(Modifier.height(16.dp))

        if (askingHistory) {
            ClinicianGrantHistoryStep(
                clinicianName = name.trim(),
                approved = approved,
                onDecide = ::commit,
            )
            return@Column
        }

        SectionHeader(stringResource(Res.string.clinician_grant_section_details))
        OutlinedTextField(
            value = name,
            onValueChange = { name = it },
            label = { Text(stringResource(Res.string.clinician_grant_name_placeholder)) },
            modifier = Modifier.fillMaxWidth(),
        )
        Spacer(Modifier.height(8.dp))
        OutlinedTextField(
            value = organization,
            onValueChange = { organization = it },
            label = { Text(stringResource(Res.string.clinician_grant_org_placeholder)) },
            modifier = Modifier.fillMaxWidth(),
        )

        Spacer(Modifier.height(20.dp))
        SectionHeader(stringResource(Res.string.clinician_grant_section_expiry))
        OutlinedTextField(
            value = expiresAtDay,
            onValueChange = { expiresAtDay = it.trim() },
            label = { Text(stringResource(Res.string.clinician_grant_expiry_label)) },
            supportingText = { Text(stringResource(Res.string.clinician_grant_expiry_format_hint)) },
            isError = expiresAtDay.isNotEmpty() && !expiryValid,
            singleLine = true,
            modifier = Modifier.fillMaxWidth(),
        )
        Spacer(Modifier.height(4.dp))
        Text(
            stringResource(Res.string.clinician_grant_expiry_footer),
            style = MaterialTheme.typography.bodySmall,
        )

        Spacer(Modifier.height(20.dp))
        SectionHeader(stringResource(Res.string.clinician_grant_section_access))
        Text(stringResource(Res.string.clinician_grant_tier_picker), style = MaterialTheme.typography.bodyMedium)
        for (candidate in ClinicianUseCaseTier.entries) {
            Row(
                Modifier.fillMaxWidth().padding(vertical = 2.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                RadioButton(
                    selected = tier == candidate,
                    onClick = {
                        tier = candidate
                        // Drop any selection the new ceiling cannot carry, rather than keeping it
                        // hidden and live.
                        val offered = ConsentEngine.useCasesAvailableFor(candidate).map { it.id }.toSet()
                        selectedUseCaseIds = selectedUseCaseIds intersect offered
                    },
                )
                Text(
                    stringResource(
                        Res.string.clinician_grant_tier_format,
                        candidate.displayName,
                        candidate.monthlyPrice,
                    ),
                )
            }
        }

        Spacer(Modifier.height(20.dp))
        SectionHeader(stringResource(Res.string.clinician_grant_section_use_cases))
        if (tier == ClinicianUseCaseTier.RESEARCH) {
            Text(
                stringResource(Res.string.clinician_grant_research_tier_note),
                style = MaterialTheme.typography.bodySmall,
            )
        } else {
            Text(
                stringResource(Res.string.clinician_grant_use_cases_footer),
                style = MaterialTheme.typography.bodySmall,
            )
            for (useCase in availableUseCases) {
                Row(
                    Modifier.fillMaxWidth().padding(vertical = 4.dp),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    Checkbox(
                        checked = useCase.id in selectedUseCaseIds,
                        onCheckedChange = { checked ->
                            selectedUseCaseIds = if (checked) {
                                selectedUseCaseIds + useCase.id
                            } else {
                                selectedUseCaseIds - useCase.id
                            }
                        },
                    )
                    Column {
                        Text(useCaseTitle(useCase.id), style = MaterialTheme.typography.bodyMedium)
                        Text(
                            useCaseDescription(useCase.id),
                            style = MaterialTheme.typography.bodySmall,
                        )
                    }
                }
            }

            Spacer(Modifier.height(16.dp))
            SectionHeader(stringResource(Res.string.clinician_grant_section_document))
            Text(stringResource(Res.string.clinician_grant_can_see_heading), fontWeight = FontWeight.Medium)
            Text(
                if (approved.isEmpty()) {
                    stringResource(Res.string.clinician_grant_can_see_none)
                } else {
                    elementList(approved)
                },
                style = MaterialTheme.typography.bodySmall,
            )
            Spacer(Modifier.height(8.dp))
            Text(stringResource(Res.string.clinician_grant_cannot_see_heading), fontWeight = FontWeight.Medium)
            Text(elementList(withheld), style = MaterialTheme.typography.bodySmall)
        }
    }
}

/**
 * The retroactive decision. Both answers are buttons of equal weight and neither is preselected —
 * the same shape [ClinicianExpansionRequestScreen]'s history step uses, because it is the same
 * question and §6.1 does not distinguish the two occasions it is asked on.
 */
@Composable
private fun ClinicianGrantHistoryStep(
    clinicianName: String,
    approved: Set<UHDRElement>,
    onDecide: (Boolean) -> Unit,
) {
    Text(stringResource(Res.string.clinician_grant_can_see_heading), fontWeight = FontWeight.Medium)
    Text(
        if (approved.isEmpty()) {
            stringResource(Res.string.clinician_grant_can_see_none)
        } else {
            elementList(approved)
        },
        style = MaterialTheme.typography.bodySmall,
    )
    Spacer(Modifier.height(20.dp))
    Text(
        stringResource(Res.string.clinician_grant_history_heading),
        style = MaterialTheme.typography.titleSmall,
    )
    Spacer(Modifier.height(4.dp))
    Text(
        stringResource(Res.string.clinician_grant_history_body, clinicianName),
        style = MaterialTheme.typography.bodyMedium,
    )
    Spacer(Modifier.height(16.dp))
    OutlinedButton(
        onClick = { onDecide(false) },
        modifier = Modifier.fillMaxWidth(),
    ) { Text(stringResource(Res.string.clinician_grant_history_forward_only_button)) }
    Spacer(Modifier.height(8.dp))
    OutlinedButton(
        onClick = { onDecide(true) },
        modifier = Modifier.fillMaxWidth(),
    ) { Text(stringResource(Res.string.clinician_grant_history_include_button)) }
}

/**
 * Use-case key → resource, spelled out rather than resolved by name at runtime.
 *
 * `:core` carries the key because it cannot reference `R.string` (ISC-2..4), and an identifier
 * lookup here would put the mapping beyond `check-locale-strings.ts`, which scans for literal
 * `Res.string.*` references. A `when` over a three-entry library keeps every key visible to the gate
 * and turns a missing one into a compile error rather than a blank label.
 */
@Composable
private fun useCaseTitle(id: String): String = when (id) {
    "adherence_monitoring" -> stringResource(Res.string.clinician_usecase_adherence_monitoring_name)
    "eeg_review" -> stringResource(Res.string.clinician_usecase_eeg_review_name)
    "hrv_outcomes" -> stringResource(Res.string.clinician_usecase_hrv_outcomes_name)
    else -> id
}

@Composable
private fun useCaseDescription(id: String): String = when (id) {
    "adherence_monitoring" -> stringResource(Res.string.clinician_usecase_adherence_monitoring_desc)
    "eeg_review" -> stringResource(Res.string.clinician_usecase_eeg_review_desc)
    "hrv_outcomes" -> stringResource(Res.string.clinician_usecase_hrv_outcomes_desc)
    else -> id
}

/** Sorted, comma-joined element names — the same shape the DASHBOARD_ACCESS_FORMAT key of the retired SwiftUI app took. */
private fun elementList(elements: Set<UHDRElement>): String =
    elements.map { it.displayName }.sorted().joinToString(", ")

/**
 * Summary-row contact redaction (as the retired SwiftUI app did, OI-UI-KMP-05): email → "•••@domain.com", anything else is
 * treated as a phone number → "••• ••• ••" plus its last two digits. The full value stays in
 * Research Preferences; the dashboard is the screen most likely to be read over a shoulder.
 */
private fun redactedContact(contact: String): String {
    val at = contact.indexOf('@')
    if (at >= 0) return "•••" + contact.substring(at)
    val digits = contact.filter { it.isDigit() }
    val suffix = if (digits.length >= 2) digits.takeLast(2) else digits
    return "••• ••• ••$suffix"
}
