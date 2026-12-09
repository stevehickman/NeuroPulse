package life.neurone.shared

import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.assertIsOff
import androidx.compose.ui.test.assertIsOn
import androidx.compose.ui.test.isToggleable
import androidx.compose.ui.test.onAllNodesWithTag
import androidx.compose.ui.test.onFirst
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.runComposeUiTest
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.consent.ConsentStore
import life.neurone.shared.resources.*
import life.neurone.shared.ui.ANALYTICS_BEFORE_REMOVAL_TAG
import life.neurone.shared.ui.ResearchAnalyticsSection
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotEquals
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The Settings switch for research analytics: what it sends is shown before it is turned on, and the store records the decision (`REQ-CONSENT-28`). */
@OptIn(ExperimentalTestApi::class)
class ResearchAnalyticsSectionTest {
    private val used = listOf(
        Res.string.research_analytics_consent_title, Res.string.research_analytics_consent_confirm, Res.string.common_cancel,
    )
    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)

    private fun store(day: String = "2026-11-22"): ConsentStore {
        val kv = InMemoryKeyValueStore()
        return ConsentStore(kv, ResearchAnalyticsGate(kv, NoOpAnalyticsBackend()), today = { day })
    }

    private fun androidx.compose.ui.test.ComposeUiTest.show(store: ConsentStore, phone: Boolean = false) = setContent {
        strings = used.associateWith { stringResource(it) }
        ResearchAnalyticsSection(store, warnBeforeRemoval = phone)
    }

    private fun androidx.compose.ui.test.ComposeUiTest.removalNoticeShown() =
        onAllNodesWithTag(ANALYTICS_BEFORE_REMOVAL_TAG).fetchSemanticsNodes().isNotEmpty()

    // @verifies REQ-SW03-19#h
    @Test
    fun onAPhone_whileAnalyticsIsOn_theSectionSaysToTurnItOffBeforeRemovingTheApp() = runComposeUiTest {
        val store = store().also { it.grantResearchAnalytics() }
        show(store, phone = true)
        assertTrue(removalNoticeShown(), "removing a phone app sends the relay nothing, so the person is told first")

        onAllNodes(isToggleable()).onFirst().performClick()
        assertFalse(store.researchAnalyticsGranted)
        assertFalse(removalNoticeShown(), "turned off, the ID was queued for the relay: nothing left to warn about")
    }

    // @verifies REQ-SW03-19#h
    @Test
    fun onAPhone_theRemovalNotice_isNotShown_whileAnalyticsIsOff() = runComposeUiTest {
        show(store(), phone = true)
        assertFalse(removalNoticeShown(), "never turned on: no ID in use")
    }

    // @verifies REQ-SW03-19#h
    @Test
    fun onAComputer_theRemovalNotice_isNotShown() = runComposeUiTest {
        show(store().also { it.grantResearchAnalytics() }, phone = false)
        assertFalse(removalNoticeShown(), "a computer's removal leaves the ID and its queue in the data folder, and it offers its own erase")
    }

    // @verifies REQ-SW03-19#h
    @Test
    fun onAPhoneThatOffersTheErase_theNoticeNamesIt_andOtherwiseNamesOnlyTheSwitch() {
        for (erase in listOf(true, false)) runComposeUiTest {
            var withErase = ""
            var switchOnly = ""
            setContent {
                withErase = stringResource(Res.string.research_analytics_before_removal_or_erase)
                switchOnly = stringResource(Res.string.research_analytics_before_removal)
                ResearchAnalyticsSection(store().also { it.grantResearchAnalytics() }, warnBeforeRemoval = true, eraseOffered = erase)
            }
            waitForIdle()
            assertNotEquals(withErase, switchOnly)
            onNodeWithText(if (erase) withErase else switchOnly).assertExists()
            onNodeWithText(if (erase) switchOnly else withErase).assertDoesNotExist()
        }
    }

    // @verifies REQ-CONSENT-28#a
    @Test
    fun turningItOn_showsWhatIsSent_andNothingIsOnUntilThePersonConfirms() = runComposeUiTest {
        val store = store()
        show(store)

        onAllNodes(isToggleable()).onFirst().performClick()
        onNodeWithText(text(Res.string.research_analytics_consent_title)).assertExists()
        assertFalse(store.researchAnalyticsGranted, "the switch alone turns nothing on")

        onNodeWithText(text(Res.string.common_cancel)).performClick()
        assertFalse(store.researchAnalyticsGranted)
        onAllNodes(isToggleable()).onFirst().assertIsOff()

        onAllNodes(isToggleable()).onFirst().performClick()
        onNodeWithText(text(Res.string.research_analytics_consent_confirm)).performClick()
        assertTrue(store.researchAnalyticsGranted)
        onAllNodes(isToggleable()).onFirst().assertIsOn()
    }

    // @verifies REQ-CONSENT-28#b
    @Test
    fun turningItOff_isRecordedByTheStore_andTheScreenSaysWhen() = runComposeUiTest {
        val store = store(day = "2026-11-22").also { it.grantResearchAnalytics() }
        show(store)
        assertNull(store.researchAnalyticsWithdrawnAt)

        onAllNodes(isToggleable()).onFirst().performClick()
        assertFalse(store.researchAnalyticsGranted)
        assertEquals("2026-11-22#000001", store.researchAnalyticsWithdrawnAt)
        onAllNodes(isToggleable()).onFirst().assertIsOff()
        onNodeWithText("2026-11-22", substring = true).assertExists()
    }
}
