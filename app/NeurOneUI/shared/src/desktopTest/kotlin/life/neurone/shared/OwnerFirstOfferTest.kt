package life.neurone.shared

import life.neurone.core.analytics.WarrantyAnalyticsGate
import life.neurone.core.analytics.WarrantyOwnerStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.shared.ui.OwnerFirstOffer
import kotlin.test.Test
import kotlin.test.assertFalse
import kotlin.test.assertTrue

class OwnerFirstOfferTest {
    private fun gate() = WarrantyAnalyticsGate(WarrantyOwnerStore(InMemoryKeyValueStore()))

    // @verifies REQ-SHDR-10#n
    @Test
    fun aHelmetWhoseOwnerWasNeverAskedIsOfferedTheOwnerPageOncePerRun() {
        val offer = OwnerFirstOffer(gate())
        assertTrue(offer.due("hub-a"))
        offer.markOffered("hub-a")
        assertFalse(offer.due("hub-a"), "not again in this run")
        assertTrue(offer.due("hub-b"), "another helmet is its own question")
    }

    // @verifies REQ-SHDR-10#n
    @Test
    fun noHelmetIsNeverOffered() {
        assertFalse(OwnerFirstOffer(gate()).due(null))
    }

    // @verifies REQ-SHDR-10#n
    @Test
    fun anOwnerWhoAnsweredYesOrNoIsNotOfferedTheFirstPageAgain() {
        val g = gate()
        g.grant("hub-yes")
        g.grant("hub-no")
        g.revoke("hub-no")
        val offer = OwnerFirstOffer(g)
        assertFalse(offer.due("hub-yes"))
        assertFalse(offer.due("hub-no"), "said stop is an answer")
    }

    // @verifies REQ-SHDR-10#n
    @Test
    fun beingOfferedThePageAnswersNothingSoNeverAskedStaysDistinctFromSaidStop() {
        val g = gate()
        val offer = OwnerFirstOffer(g)
        offer.markOffered("hub-a")
        assertFalse(g.isDecided("hub-a"), "leaving the page is not an answer")
        assertFalse(g.isOpen("hub-a"), "and nothing is sent")
    }
}
