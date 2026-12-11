package life.neurone.shared

import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.runComposeUiTest
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.protocol.NPBundledProtocols
import life.neurone.core.protocol.NPLimitsSet
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.NPShippedLibrary
import life.neurone.core.protocol.NPZoneRegistry
import life.neurone.core.protocol.isRunnable
import life.neurone.core.protocol.name
import life.neurone.shared.resources.*
import life.neurone.shared.ui.ProtocolMenuScreen
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertTrue

/**
 * The protocol menu when the shipped library did not load whole (`REQ-NPPS-34` (c), (d)): none of it is listed, the person is
 * told, and trying again loads it. A shipped library that fails until it is tried again stands in for a build or a core that
 * failed; the loader's own behaviour is tested in `NPBundledProtocolsLoadTests`.
 */
@OptIn(ExperimentalTestApi::class)
class ShippedLibraryMenuTest {

    /** Failed until it is tried again, and then the real shipped library. */
    private class FailsUntilRetried : NPShippedLibrary {
        var retries = 0
        private var state: NPBundledProtocols.Load = NPBundledProtocols.Load.Failed(listOf("00-zones.npps: not in the bundle"))
        override fun load(): NPBundledProtocols.Load = state
        override fun retry(): NPBundledProtocols.Load {
            retries++
            if (state is NPBundledProtocols.Load.Failed) state = NPBundledProtocols.load()
            return state
        }
    }

    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)
    private val used = listOf(Res.string.protocol_menu_library_not_loaded, Res.string.protocol_menu_library_retry)

    // A library built over a failed load publishes its zones without the shipped ones; the next test starts from the real ones.
    @AfterTest
    fun putTheShippedZonesBack() = NPZoneRegistry.use(NPBundledProtocols.namespace)

    // @verifies REQ-NPPS-34#c
    // @verifies REQ-NPPS-34#d
    @Test
    fun aLibraryThatDidNotLoad_isNotListed_thePersonIsTold_andTryingAgainLoadsIt() = runComposeUiTest {
        val shippedNames = NPProtocolLibrary(InMemoryKeyValueStore()).bundledProtocols.map { it.name }
        assertTrue(shippedNames.isNotEmpty())

        val shipped = FailsUntilRetried()
        val library = NPProtocolLibrary(InMemoryKeyValueStore(), shipped = shipped)
        setContent {
            strings = used.associateWith { stringResource(it) }
            ProtocolMenuScreen(
                library = library, consentGranted = true, eegUnavailableMessage = "", limits = NPLimitsSet(name = "none"),
                unconsented = { emptyList() }, onSelect = {}, onBack = {},
            )
        }

        // Nothing of the shipped library is listed or offered, and the person is told why the list is empty.
        onNodeWithText(text(Res.string.protocol_menu_library_not_loaded)).assertExists()
        assertEquals(listOf("00-zones.npps: not in the bundle"), library.predefinedLoadFailures)
        assertEquals(emptyList(), library.allProtocols)
        assertEquals(emptyList(), library.pulseShapes)
        for (name in shippedNames) assertTrue(onAllNodesWithText(name).fetchSemanticsNodes().isEmpty(), "$name is listed")

        // Trying again loads it: the message goes and the shipped protocols are listed.
        onNodeWithText(text(Res.string.protocol_menu_library_retry)).performClick()
        waitForIdle()
        assertEquals(1, shipped.retries)
        assertEquals(emptyList(), library.predefinedLoadFailures)
        onNodeWithText(text(Res.string.protocol_menu_library_not_loaded)).assertDoesNotExist()
        onNodeWithText(text(Res.string.protocol_menu_library_retry)).assertDoesNotExist()
        val first = library.offeredProtocols.first { it.isRunnable }.name
        assertTrue(onAllNodesWithText(first).fetchSemanticsNodes().isNotEmpty(), "$first is not listed after the retry")
        assertEquals(shippedNames, library.bundledProtocols.map { it.name })
    }

    // @verifies REQ-NPPS-34#c
    @Test
    fun aLibraryThatLoaded_saysNothingAboutIt() = runComposeUiTest {
        val library = NPProtocolLibrary(InMemoryKeyValueStore())
        setContent {
            strings = used.associateWith { stringResource(it) }
            ProtocolMenuScreen(
                library = library, consentGranted = true, eegUnavailableMessage = "", limits = NPLimitsSet(name = "none"),
                unconsented = { emptyList() }, onSelect = {}, onBack = {},
            )
        }
        assertEquals(emptyList(), library.predefinedLoadFailures)
        onNodeWithText(text(Res.string.protocol_menu_library_not_loaded)).assertDoesNotExist()
        onNodeWithText(text(Res.string.protocol_menu_library_retry)).assertDoesNotExist()
    }
}
