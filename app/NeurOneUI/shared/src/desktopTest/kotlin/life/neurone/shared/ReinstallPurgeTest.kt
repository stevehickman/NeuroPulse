package life.neurone.shared

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertTrue

/**
 * The launch check that deletes a removed install's Keychain items on iOS (SWR-MG-36, `OI-PRIV-78` Q2). The decision is common code; a
 * fake container and fake Keychain items stand in for `NSUserDefaults`, the app's folders and the Keychain, which only a Mac can run.
 */
class ReinstallPurgeTest {

    private class FakeContainer(var marker: Boolean = false, var state: Boolean = false) : InstallContainer {
        var markerWrites = 0
        override fun hasMarker() = marker
        override fun writeMarker() { marker = true; markerWrites++ }
        override fun holdsAppState() = state
    }

    private class FakeItem(override val name: String, var present: Boolean, val fails: Boolean = false) : LeftoverKeychainItem {
        var deletes = 0
        override fun delete(): KeychainDelete {
            deletes++
            if (fails) return KeychainDelete.FAILED
            return if (present) { present = false; KeychainDelete.DELETED } else KeychainDelete.NOT_FOUND
        }
    }

    private fun items(data: Boolean, gated: Boolean, gatedFails: Boolean = false) =
        FakeItem("life.neurone.data-key", data) to FakeItem("life.neurone.uhdr-key", gated, fails = gatedFails)

    // @verifies SWR-MG-36#a
    @Test
    fun aReinstallDeletesBothItemsThenWritesTheMarker() {
        val container = FakeContainer()
        val (data, gated) = items(data = true, gated = true)
        val result = checkReinstall(container, listOf(data, gated))
        assertEquals(ReinstallCheck.Purged(listOf("life.neurone.data-key", "life.neurone.uhdr-key")), result)
        assertFalse(data.present)
        assertFalse(gated.present)
        assertTrue(container.marker)
    }

    // @verifies SWR-MG-36#a
    @Test
    fun anUngatedReinstallDeletesTheDataKeyAndAsksAboutTheGatedOne() {
        val container = FakeContainer()
        val (data, gated) = items(data = true, gated = false)
        assertEquals(ReinstallCheck.Purged(listOf("life.neurone.data-key")), checkReinstall(container, listOf(data, gated)))
        assertEquals(1, gated.deletes)
        assertTrue(container.marker)
    }

    // @verifies SWR-MG-36#a
    @Test
    fun aFreshInstallOnlyWritesTheMarker() {
        val container = FakeContainer()
        val (data, gated) = items(data = false, gated = false)
        assertEquals(ReinstallCheck.FreshInstall, checkReinstall(container, listOf(data, gated)))
        assertTrue(container.marker)
    }

    // @verifies SWR-MG-36#a
    @Test
    fun aCheckedInstallIsNotCheckedAgain() {
        val container = FakeContainer(marker = true, state = false)
        val (data, gated) = items(data = true, gated = true)
        assertEquals(ReinstallCheck.AlreadyChecked, checkReinstall(container, listOf(data, gated)))
        assertEquals(0, data.deletes + gated.deletes)
        assertTrue(data.present)
        assertEquals(0, container.markerWrites)
    }

    // The upgrade from a build that wrote no marker, and a container restored from that build's backup: the key protects the state.
    // @verifies SWR-MG-36#b
    @Test
    fun aContainerHoldingStateWithNoMarkerKeepsTheKeys() {
        val container = FakeContainer(marker = false, state = true)
        val (data, gated) = items(data = true, gated = true)
        assertEquals(ReinstallCheck.Upgraded, checkReinstall(container, listOf(data, gated)))
        assertEquals(0, data.deletes + gated.deletes)
        assertTrue(data.present && gated.present)
        assertTrue(container.marker)
        // and the next launch leaves them alone, even once the container is emptied by something else
        container.state = false
        assertEquals(ReinstallCheck.AlreadyChecked, checkReinstall(container, listOf(data, gated)))
        assertTrue(data.present && gated.present)
    }

    // @verifies SWR-MG-36#c
    @Test
    fun aFailedDeleteTriesTheOthersAndLeavesTheMarkerUnwritten() {
        val container = FakeContainer()
        val (data, gated) = items(data = true, gated = true, gatedFails = true)
        assertEquals(
            ReinstallCheck.Incomplete(deleted = listOf("life.neurone.data-key"), failed = listOf("life.neurone.uhdr-key")),
            checkReinstall(container, listOf(data, gated)),
        )
        assertFalse(data.present)
        assertFalse(container.marker)
        // The next launch, the container still empty, tries again.
        val retry = checkReinstall(container, listOf(data, gated))
        assertEquals(ReinstallCheck.Incomplete(deleted = emptyList(), failed = listOf("life.neurone.uhdr-key")), retry)
        assertEquals(2, gated.deletes)
    }

    // @verifies SWR-MG-36#c
    @Test
    fun aFailureBeforeASuccessStillTriesEveryItem() {
        val container = FakeContainer()
        val failing = FakeItem("life.neurone.uhdr-key", present = true, fails = true)
        val data = FakeItem("life.neurone.data-key", present = true)
        val result = checkReinstall(container, listOf(failing, data))
        assertEquals(ReinstallCheck.Incomplete(listOf("life.neurone.data-key"), listOf("life.neurone.uhdr-key")), result)
        assertFalse(data.present)
        assertFalse(container.marker)
    }
}
