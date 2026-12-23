package life.neurone.shared

import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.semantics.SemanticsProperties
import androidx.compose.ui.semantics.getOrNull
import androidx.compose.ui.test.SemanticsMatcher
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.runComposeUiTest
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.consent.TreatmentConsentStore
import life.neurone.core.protocol.NPModalityType
import life.neurone.shared.ui.CONSENT_SWITCH_TAG_PREFIX
import life.neurone.shared.ui.TreatmentConsentScreen
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertTrue

/** The one consent screen for treatment (`NP-SW-001` `SWR-TC-01`). */
@OptIn(ExperimentalTestApi::class)
class TreatmentConsentScreenTest {

    // One section per modality and no other: Invisible Retinal Light Therapy has no consent of its own, it is part of visual
    // stimulation (SWR-TC-01 (e)).
    // @verifies SWR-TC-01#a
    // @verifies SWR-TC-01#e
    @Test fun every_modality_has_one_choice_and_nothing_else_has_one() = runComposeUiTest {
        val store = TreatmentConsentStore(InMemoryKeyValueStore())
        setContent { TreatmentConsentScreen(store = store, onDone = {}) }
        for (m in NPModalityType.entries) onNodeWithTag(CONSENT_SWITCH_TAG_PREFIX + m.rawValue).assertExistsCompat()
        val prefixed = SemanticsMatcher("test tag starts with $CONSENT_SWITCH_TAG_PREFIX") {
            it.config.getOrNull(SemanticsProperties.TestTag)?.startsWith(CONSENT_SWITCH_TAG_PREFIX) == true
        }
        val tagged = onAllNodes(prefixed, useUnmergedTree = true).fetchSemanticsNodes().size
        // The prefix also matches the general switch and the save button; every other match is one modality's choice.
        assertEquals(NPModalityType.entries.size + 2, tagged, "no choice beyond one per modality")
    }

    // @verifies SWR-TC-01#b
    @Test fun choosing_modalities_one_by_one_and_saving_records_them() = runComposeUiTest {
        val store = TreatmentConsentStore(InMemoryKeyValueStore())
        var done = false
        setContent { TreatmentConsentScreen(store = store, onDone = { done = true }) }
        onNodeWithTag(CONSENT_SWITCH_TAG_PREFIX + NPModalityType.TDCS.rawValue).performScrollTo().performClick()
        onNodeWithTag(CONSENT_SWITCH_TAG_PREFIX + "save").performScrollTo().performClick()
        assertTrue(done)
        assertTrue(store.isConsented(NPModalityType.TDCS))
        assertFalse(store.isConsented(NPModalityType.BES_TACS))
        assertFalse(store.consentedToAll)
    }

    // @verifies SWR-TC-01#b
    @Test fun consenting_in_general_and_saving_covers_every_modality() = runComposeUiTest {
        val store = TreatmentConsentStore(InMemoryKeyValueStore())
        setContent { TreatmentConsentScreen(store = store, onDone = {}) }
        onNodeWithTag(CONSENT_SWITCH_TAG_PREFIX + "all").performScrollTo().performClick()
        onNodeWithTag(CONSENT_SWITCH_TAG_PREFIX + "save").performScrollTo().performClick()
        assertTrue(store.consentedToAll)
        assertTrue(NPModalityType.entries.all { store.isConsented(it) })
    }

    private fun androidx.compose.ui.test.SemanticsNodeInteraction.assertExistsCompat() = assertExists()
}
