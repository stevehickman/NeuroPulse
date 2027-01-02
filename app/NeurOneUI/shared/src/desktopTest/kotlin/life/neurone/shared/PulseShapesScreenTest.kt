package life.neurone.shared

import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.SemanticsNodeInteraction
import androidx.compose.ui.test.hasSetTextAction
import androidx.compose.ui.test.isToggleable
import androidx.compose.ui.test.onNodeWithContentDescription
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.performTextClearance
import androidx.compose.ui.test.performTextInput
import androidx.compose.ui.test.runComposeUiTest
import life.neurone.core.analytics.WarrantyOwnerStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.MemoryOnlyKeysKeyValueStore
import life.neurone.core.protocol.NPPSParser
import life.neurone.core.protocol.NPPSSerializer
import life.neurone.core.protocol.NPProtocolEntry
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.NPPulseShapeDefinition
import life.neurone.core.protocol.NPShapeTrust
import life.neurone.shared.resources.*
import life.neurone.shared.ui.PulseShapesScreen
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertTrue

/**
 * The pulse shapes screen over the core's shape library (`REQ-NPPS-43` (a), (b)): a shape one person shares is checked by the core
 * for another, named once its creator is trusted and refused when altered; and on the browser page's store nothing of it reaches
 * the browser. The rules themselves are tested in the core (`NPShapeSharingTests`, `common/npps-core`).
 */
@OptIn(ExperimentalTestApi::class)
class PulseShapesScreenTest {

    /** The browser's own store, `localStorage`, as the page's store passes keys through to it: every key written to it is recorded. */
    private class Browser : KeyValueStore {
        private val inner = InMemoryKeyValueStore()
        val written = mutableListOf<String>()
        override fun getString(key: String) = inner.getString(key)
        override fun putString(key: String, value: String) { written += key; inner.putString(key, value) }
        override fun getInt(key: String, default: Int) = inner.getInt(key, default)
        override fun putInt(key: String, value: Int) { written += key; inner.putInt(key, value) }
        override fun getBoolean(key: String, default: Boolean) = inner.getBoolean(key, default)
        override fun putBoolean(key: String, value: Boolean) { written += key; inner.putBoolean(key, value) }
        override fun remove(key: String) = inner.remove(key)
        override fun sync() = inner.sync()
    }

    private val swell = NPPulseShapeDefinition(name = "Slow swell", dutyPercent = 80.0, rampPercent = 40.0, curve = NPPulseShapeDefinition.CURVE_LINEAR)

    private fun library(kv: KeyValueStore = InMemoryKeyValueStore()) = NPProtocolLibrary(kv)

    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)
    private val used = listOf(
        Res.string.shapes_import_check, Res.string.shapes_import_accept, Res.string.shapes_import_bad_signature,
        Res.string.shapes_import_unsigned, Res.string.shapes_keys_add, Res.string.shapes_keys_qr_note,
    )

    private fun androidx.compose.ui.test.ComposeUiTest.fields(): List<SemanticsNodeInteraction> {
        val all = onAllNodes(hasSetTextAction())
        return List(all.fetchSemanticsNodes().size) { all[it] }
    }

    private fun androidx.compose.ui.test.ComposeUiTest.check() =
        onNodeWithText(text(Res.string.shapes_import_check)).performScrollTo().performClick()

    // @verifies REQ-NPPS-43#a
    @Test
    fun aSharedShapeIsShownUnverified_namedOnceItsCreatorIsTrusted_andAcceptedWithItsCreatorsKey() = runComposeUiTest {
        val a = library()
        a.addUserPulseShape(swell)
        val shared = a.shareShapeScript("Slow swell")!!
        val (aKey, aFingerprint) = a.shapeTrust.creatorIdentity()
        val b = library()
        var unverified = ""
        var trusted = ""
        setContent {
            strings = used.associateWith { stringResource(it) }
            unverified = stringResource(Res.string.shapes_trust_unverified, aFingerprint)
            trusted = stringResource(Res.string.shapes_trust_trusted, "Dr A")
            PulseShapesScreen(b, onDone = {})
        }

        // The person's own key is shown as the QR code the core makes of it; the view draws nothing when the core makes none.
        onNodeWithContentDescription(text(Res.string.shapes_keys_qr_note)).assertExists()

        // Pasted and checked: the core accepts it, and the creator is shown by fingerprint until the person trusts the key.
        fields()[0].performScrollTo().performTextInput(shared)
        check()
        onNodeWithText(unverified).assertExists()
        assertTrue(b.userPulseShapes.isEmpty(), "checking saves nothing")

        // The person trusts the creator's key, named, through the screen's form; the same text is then shown with that name.
        fields()[1].performScrollTo().performTextInput(aKey)
        fields()[2].performScrollTo().performTextInput("Dr A")
        onNodeWithText(text(Res.string.shapes_keys_add)).performScrollTo().performClick()
        assertEquals(listOf(NPShapeTrust.TrustedKey(aKey, "Dr A")), b.shapeTrust.trustedKeys)
        check()
        onNodeWithText(trusted).assertExists()

        // Accepted, it is the person's, and it keeps its creator's key and signature, so forwarding it names the creator.
        onNodeWithText(text(Res.string.shapes_import_accept)).performScrollTo().performClick()
        val kept = b.userPulseShapes.single()
        assertEquals("Slow swell", kept.name)
        assertEquals(aKey, kept.creatorKey)
        assertNotNull(kept.signature)
    }

    // @verifies REQ-NPPS-43#a
    @Test
    fun aShapeAlteredAfterItWasSigned_andAnUnsignedOne_areRefusedWithTheReason() = runComposeUiTest {
        val a = library()
        a.addUserPulseShape(swell)
        val signed = (NPPSParser.parse(a.shareShapeScript("Slow swell")!!).single() as NPProtocolEntry.PulseShape).shape
        val altered = NPPSSerializer().serialize(NPProtocolEntry.PulseShape(signed.copy(dutyPercent = 90.0)))
        val unsigned = NPPSSerializer().serialize(NPProtocolEntry.PulseShape(swell.copy(name = "Plain swell")))
        val b = library()
        setContent {
            strings = used.associateWith { stringResource(it) }
            PulseShapesScreen(b, onDone = {})
        }

        fields()[0].performScrollTo().performTextInput(altered)
        check()
        onNodeWithText(text(Res.string.shapes_import_bad_signature)).assertExists()
        onNodeWithText(text(Res.string.shapes_import_accept)).assertDoesNotExist()

        fields()[0].performScrollTo().performTextClearance()
        fields()[0].performTextInput(unsigned)
        check()
        onNodeWithText(text(Res.string.shapes_import_unsigned)).assertExists()
        onNodeWithText(text(Res.string.shapes_import_accept)).assertDoesNotExist()

        // Control: the shape as it was signed is accepted.
        fields()[0].performScrollTo().performTextClearance()
        fields()[0].performTextInput(NPPSSerializer().serialize(NPProtocolEntry.PulseShape(signed)))
        check()
        onNodeWithText(text(Res.string.shapes_import_accept)).performScrollTo().performClick()
        assertEquals(listOf("Slow swell"), b.userPulseShapes.map { it.name })
    }

    // @verifies REQ-NPPS-43#b
    @Test
    fun onTheBrowserPagesStore_theShapesTheirListsTheSeedAndTheTrustedKeysStayInMemory_andNothingIsWrittenToTheBrowser() = runComposeUiTest {
        val browser = Browser()
        // The page's store, as the web host makes it (WebPlatformServices): the app's keys are held in memory, the rest pass through.
        val page = MemoryOnlyKeysKeyValueStore(browser, MemoryOnlyKeysKeyValueStore.browserKeys())
        val library = library(page)
        assertEquals(NPProtocolLibrary.ShapeResult.Saved, library.addUserPulseShape(swell))
        val colleague = library().shapeTrust.creatorIdentity().first
        setContent {
            strings = used.associateWith { stringResource(it) }
            PulseShapesScreen(library, onDone = {})
        }

        // The screen shows the person's creator key, so the seed is made; the person switches the shape off and trusts a key.
        val index = library.pulseShapes.indexOfFirst { it.name == "Slow swell" }
        onAllNodes(isToggleable())[index].performScrollTo().performClick()
        assertFalse(library.isShapeActive("Slow swell"))
        fields()[1].performScrollTo().performTextInput(colleague)
        fields()[2].performScrollTo().performTextInput("Colleague")
        onNodeWithText(text(Res.string.shapes_keys_add)).performScrollTo().performClick()
        // The warranty owner withdraws the shape on a helmet: the owner's list, on the same page.
        WarrantyOwnerStore(page).setShapeOffered("hub-1", "Slow swell", false)
        waitForIdle()

        assertEquals(emptyList(), browser.written, "nothing of the shape library reaches the browser")
        // All of it is held, in the page's memory.
        assertTrue(page.getString(NPProtocolLibrary.USER_PROTOCOLS_KEY)!!.contains("Slow swell"))
        assertTrue(page.getString(NPProtocolLibrary.INACTIVE_SHAPES_KEY)!!.contains("Slow swell"))
        assertEquals(64, page.getString(NPShapeTrust.CREATOR_SEED_KEY)!!.length)
        assertTrue(page.getString(NPShapeTrust.TRUSTED_KEYS_KEY)!!.contains("Colleague"))
        assertEquals(setOf("Slow swell"), WarrantyOwnerStore(page).withdrawnShapes("hub-1"))
        // Control: a key that is none of the app's still reaches the browser, so the record above would have seen a write.
        page.putString("not-an-app-key", "x")
        assertEquals(listOf("not-an-app-key"), browser.written)
    }
}
