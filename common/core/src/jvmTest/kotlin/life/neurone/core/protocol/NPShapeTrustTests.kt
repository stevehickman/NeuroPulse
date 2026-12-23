package life.neurone.core.protocol

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotEquals
import kotlin.test.assertNotNull
import kotlin.test.assertTrue
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.data.RandomSource

/** The creator's key and the person's trusted keys (`REQ-NPPS-39`), over the core's signing and import check (`REQ-NPPS-37`). */
class NPShapeTrustTests {

    private val shape = NPPulseShapeDefinition(name = "Slow swell", dutyPercent = 80.0, rampPercent = 40.0, curve = NPPulseShapeDefinition.CURVE_LINEAR, author = "Dr A")
    private fun trust(fill: Byte, kv: InMemoryKeyValueStore = InMemoryKeyValueStore()) = NPShapeTrust(kv, RandomSource { ByteArray(it) { fill } }) to kv

    // @verifies REQ-NPPS-39#a
    @Test
    fun theSeedIsMadeOnceAndKeptOnlyInThePersonsStore() {
        val (a, kv) = trust(7)
        val first = a.creatorIdentity()
        // A second object over the same store, with different randomness, finds the same key: the seed was kept, not remade.
        assertEquals(first, NPShapeTrust(kv, RandomSource { ByteArray(it) { 9 } }).creatorIdentity())
        assertNotNull(kv.getString(NPShapeTrust.CREATOR_SEED_KEY))
        // A different store has a different key.
        assertNotEquals(first, trust(9).first.creatorIdentity())
        // The fingerprint is eight groups of four hex digits.
        assertTrue(Regex("([0-9a-f]{4} ?){7}[0-9a-f]{4}|([0-9a-f]{4}[ :-]){7}[0-9a-f]{4}").matches(first.second), first.second)
    }

    // @verifies REQ-NPPS-39#c
    @Test
    fun aSignedShapeIsAcceptedUnverifiedUntilItsKeyIsTrustedAndThenShowsTheNameGiven() {
        val (creator, _) = trust(7)
        val signed = creator.sign(shape)
        assertNotNull(signed.signature)
        val (receiver, _) = trust(3)
        val before = receiver.importCheck(signed)
        assertTrue(before.accepted)
        assertEquals("unverified", before.trust)
        assertEquals(creator.creatorIdentity().second, before.fingerprint)
        assertTrue(receiver.trust(creator.creatorIdentity().first, "Dr A (clinic)"))
        val after = receiver.importCheck(signed)
        assertEquals("trusted", after.trust)
        assertEquals("Dr A (clinic)", after.trustedName)
    }

    // @verifies REQ-NPPS-39#b
    @Test
    fun aShapeThatIsUnsignedOrAlteredIsRefusedAndAMalformedTrustIsRefusedWithNothingSaved() {
        val (creator, _) = trust(7)
        val (receiver, kv) = trust(3)
        assertEquals("unsigned", receiver.importCheck(shape).reason)
        val altered = creator.sign(shape).copy(dutyPercent = 90.0)
        val check = receiver.importCheck(altered)
        assertFalse(check.accepted)
        assertEquals("bad_signature", check.reason)
        // Controls: a good key with a name is accepted; each refusal below leaves the list as it was.
        val key = creator.creatorIdentity().first
        assertTrue(receiver.trust(key, "Dr A"))
        val saved = kv.getString(NPShapeTrust.TRUSTED_KEYS_KEY)
        assertFalse(receiver.trust(key, "  "))
        assertFalse(receiver.trust("abcd", "Dr B"))
        assertFalse(receiver.trust("z".repeat(64), "Dr B"))
        assertEquals(saved, kv.getString(NPShapeTrust.TRUSTED_KEYS_KEY))
        // Removing the key stops the name showing, and a shape already signed still checks.
        receiver.untrust(key)
        assertEquals("unverified", receiver.importCheck(creator.sign(shape)).trust)
    }

    // @verifies REQ-NPPS-39#b
    @Test
    fun aShapeNamingATrustedColleagueUnderAnotherKeyIsFlagged() {
        val (creator, _) = trust(7)
        val (stranger, _) = trust(5)
        val (receiver, _) = trust(3)
        receiver.trust(creator.creatorIdentity().first, "Dr A")
        val check = receiver.importCheck(stranger.sign(shape))
        assertTrue(check.accepted)
        assertEquals("unverified", check.trust)
        assertTrue(check.keyChanged)
    }
}
