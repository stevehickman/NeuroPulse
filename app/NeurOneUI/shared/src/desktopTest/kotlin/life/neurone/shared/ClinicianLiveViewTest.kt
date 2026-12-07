package life.neurone.shared

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.runComposeUiTest
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.consent.ConsentEngine
import life.neurone.core.consent.ConsentStore
import life.neurone.core.models.ClinicianConsentGrant
import life.neurone.core.models.ClinicianUseCaseTier
import life.neurone.core.models.HRVData
import life.neurone.core.models.PacerPhase
import life.neurone.core.models.SessionState
import life.neurone.core.models.SessionStatus
import life.neurone.shared.ble.ConnectionState
import life.neurone.shared.resources.*
import life.neurone.shared.ui.ClinicianLiveViewHost
import life.neurone.shared.ui.SessionScreen
import life.neurone.shared.ui.grantsForLiveView
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import java.time.LocalDate
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The in-room clinician live view on screen (`REQ-CONSENT-29`, `docs/reference/consent-engine.md` §6.5): values from the helmet's
 * link, under the person's grant, gone at once when the grant or the link ends, and each view in the person's record.
 */
@OptIn(ExperimentalTestApi::class)
class ClinicianLiveViewTest {

    private val used = listOf(
        Res.string.session_metric_rmssd, Res.string.session_metric_coherence, Res.string.clinician_view_ended,
        Res.string.clinician_view_open_button, Res.string.common_close,
    )
    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)

    private fun consent() = InMemoryKeyValueStore().let { kv -> ConsentStore(kv, ResearchAnalyticsGate(kv, NoOpAnalyticsBackend())) }

    private fun grant(tier: ClinicianUseCaseTier, id: String = "grant-1"): ClinicianConsentGrant {
        val from = LocalDate.now().minusDays(1).toString()
        val useCases = ConsentEngine.useCasesAvailableFor(tier).map { it.id }.sorted()
        return ClinicianConsentGrant(
            id = id, clinicianName = "Dr. Vega", clinicianOrganization = "Clinic", tier = tier, grantedAtDay = from,
            expiresAtDay = LocalDate.now().plusDays(30).toString(),
            accessScopes = listOf(ConsentEngine.initialAccessScope(useCases.toSet(), tier, from, includesPriorData = true)),
            useCaseIds = useCases,
        )
    }

    private fun running(rmssd: Int) = SessionState(
        epoch = 1, protocolId = 3, status = SessionStatus.RUNNING, hrv = HRVData(5.0f, rmssd),
        pacerPhase = PacerPhase.INHALE, pacerElapsedPercent = 10, impedancePassFlags = 0x0F, consumableSessionCounts = listOf(0, 0, 0, 0),
    )

    // The values on screen are the ones the link delivers, and the view shows nothing once the helmet is not connected.
    // @verifies REQ-CONSENT-29#a
    @Test
    fun theViewShowsWhatTheLinkDelivers_andEndsWhenTheHelmetIsNotConnected() = runComposeUiTest {
        val store = consent()
        assertTrue(store.grantClinicianAccess(grant(ClinicianUseCaseTier.FULL_CLINICAL)))
        var session by mutableStateOf(running(41))
        var connected by mutableStateOf(true)
        setContent {
            strings = used.associateWith { stringResource(it) }
            ClinicianLiveViewHost(store, "grant-1", connected, session, progress = null, onClose = {})
        }
        waitForIdle()
        onNodeWithText("${text(Res.string.session_metric_rmssd)}: 41 ms").assertExists()

        session = running(57)
        waitForIdle()
        onNodeWithText("${text(Res.string.session_metric_rmssd)}: 57 ms").assertExists()

        connected = false
        waitForIdle()
        onNodeWithText(text(Res.string.clinician_view_ended)).assertExists()
        onNodeWithText("${text(Res.string.session_metric_rmssd)}: 57 ms").assertDoesNotExist()
        assertNotNull(store.clinicianViews.single().endedAt, "the record ends when the link does")
    }

    // A grant at the lowest tier shows no HRV, though the link carries it.
    // @verifies REQ-CONSENT-29#b
    @Test
    fun theViewShowsOnlyTheGrantsElements() = runComposeUiTest {
        val store = consent()
        assertTrue(store.grantClinicianAccess(grant(ClinicianUseCaseTier.MONITOR)))
        setContent {
            strings = used.associateWith { stringResource(it) }
            ClinicianLiveViewHost(store, "grant-1", true, running(41), progress = null, onClose = {})
        }
        waitForIdle()
        onNodeWithText("${text(Res.string.session_metric_rmssd)}: 41 ms").assertDoesNotExist()
        onNodeWithText("${text(Res.string.session_metric_coherence)}: 5.0").assertDoesNotExist()
        onNodeWithText(text(Res.string.clinician_view_ended)).assertDoesNotExist()
    }

    // Revoking the grant mid-session: the next live update shows nothing, and the view stays ended.
    // @verifies REQ-CONSENT-29#c
    @Test
    fun revokingTheGrantMidSessionEndsTheViewAtTheNextUpdate() = runComposeUiTest {
        val store = consent()
        assertTrue(store.grantClinicianAccess(grant(ClinicianUseCaseTier.FULL_CLINICAL)))
        var session by mutableStateOf(running(41))
        setContent {
            strings = used.associateWith { stringResource(it) }
            ClinicianLiveViewHost(store, "grant-1", true, session, progress = null, onClose = {})
        }
        waitForIdle()
        onNodeWithText("${text(Res.string.session_metric_rmssd)}: 41 ms").assertExists()

        store.revokeClinicianAccess("grant-1")
        session = running(42)
        waitForIdle()
        onNodeWithText(text(Res.string.clinician_view_ended)).assertExists()
        onNodeWithText("${text(Res.string.session_metric_rmssd)}: 42 ms").assertDoesNotExist()
        assertNotNull(store.clinicianViews.single().endedAt)
    }

    // Opening the view starts a record; closing it ends that record.
    // @verifies REQ-CONSENT-29#d
    @Test
    fun openingAndClosingTheViewIsRecorded() = runComposeUiTest {
        val store = consent()
        assertTrue(store.grantClinicianAccess(grant(ClinicianUseCaseTier.FULL_CLINICAL)))
        var open by mutableStateOf(true)
        setContent {
            strings = used.associateWith { stringResource(it) }
            if (open) ClinicianLiveViewHost(store, "grant-1", true, running(41), progress = null, onClose = { open = false })
        }
        waitForIdle()
        assertNull(store.clinicianViews.single().endedAt, "open while on screen")
        onNodeWithText(text(Res.string.common_close)).performClick()
        waitForIdle()
        assertEquals("grant-1", store.clinicianViews.single().grantId)
        assertNotNull(store.clinicianViews.single().endedAt)
    }

    // The offer appears on the Session screen only when the host passes one, which it does only for a grant that shows something.
    // @verifies REQ-CONSENT-29#b
    @Test
    fun theSessionScreenOffersTheViewOnlyWhenAGrantWouldShowSomething() = runComposeUiTest {
        val store = consent()
        assertTrue(grantsForLiveView(store).isEmpty())
        assertTrue(store.grantClinicianAccess(grant(ClinicianUseCaseTier.FULL_CLINICAL)))
        assertEquals(listOf("grant-1"), grantsForLiveView(store).map { it.id })
        var opened = 0
        setContent {
            strings = used.associateWith { stringResource(it) }
            SessionScreen(
                connectionState = ConnectionState.CONNECTED, session = running(41),
                onConnect = {}, onChooseProtocol = {}, onStop = {}, onShowClinician = { opened++ },
            )
        }
        waitForIdle()
        onNodeWithText(text(Res.string.clinician_view_open_button)).performClick()
        assertEquals(1, opened)
        store.revokeClinicianAccess("grant-1")
        assertTrue(grantsForLiveView(store).isEmpty())
    }
}
