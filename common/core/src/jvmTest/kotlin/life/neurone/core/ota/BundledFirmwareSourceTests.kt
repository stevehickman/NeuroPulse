package life.neurone.core.ota

import kotlinx.coroutines.test.runTest
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.test.assertNotNull
import kotlin.test.assertTrue

/** The firmware an app release carries (`REQ-SW03-74`, the user's ruling B, 2026-12-10): read from the bundle by fixed names, and refused when it does not fit. */
class BundledFirmwareSourceTests {

    private class Bundle(val files: MutableMap<String, ByteArray> = mutableMapOf()) : AppBundleFiles {
        val reads = mutableListOf<String>()
        override fun read(path: String): ByteArray? {
            reads += path
            return files[path]
        }
    }

    private val manifestJson = """
        {"version":"1.5.0","releaseDate":"2026-06-09","imageSizeBytes":10,"sha256Hex":"ab",
         "ed25519KeyFingerprint":"4e455550deadbeef","isSafetyMCUFirmware":false,"releaseNotes":"Stability improvements.","extra":1}
    """.trimIndent()

    // @verifies REQ-SW03-74#a
    @Test
    fun theManifestAndTheImageAreReadFromTheBundleByTheirFixedNames() = runTest {
        val image = ByteArray(10) { it.toByte() }
        val bundle = Bundle(mutableMapOf(BundledFirmware.MANIFEST to manifestJson.encodeToByteArray(), "firmware/main-1.5.0.npfw" to image))
        val source = BundledFirmwareSource(bundle)
        val m = source.fetchManifest()
        assertEquals("1.5.0", m.version)
        assertEquals("4e455550deadbeef", m.ed25519KeyFingerprint)
        assertNotNull(m.toFirmwareImage())
        assertContentEquals(image, source.downloadFirmware("1.5.0", 10))
        assertEquals(listOf("firmware/manifest.json", "firmware/main-1.5.0.npfw"), bundle.reads, "the bundle is the only place read")
    }

    // @verifies REQ-SW03-74#a
    @Test
    fun aReleaseThatCarriesNoFirmwareHasNoManifest() = runTest {
        assertFailsWith<FirmwareUpdateException> { BundledFirmwareSource(Bundle()).fetchManifest() }
        val malformed = Bundle(mutableMapOf(BundledFirmware.MANIFEST to "{}".encodeToByteArray()))
        assertFailsWith<FirmwareUpdateException> { BundledFirmwareSource(malformed).fetchManifest() }
        val unreadable = AppBundleFiles { throw java.io.IOException("the disk failed") }
        assertFailsWith<FirmwareUpdateException> { BundledFirmwareSource(unreadable).fetchManifest() }
    }

    // @verifies REQ-SW03-74#b
    @Test
    fun aVersionThatDoesNotParseIsRefusedBeforeAnythingIsRead() = runTest {
        val bundle = Bundle()
        for (bad in listOf("../../evil", "1.5.0/../../manifest", "", "1.5")) {
            assertFailsWith<FirmwareUpdateException> { BundledFirmwareSource(bundle).downloadFirmware(bad, 10) }
        }
        assertTrue(bundle.reads.isEmpty(), "no name was built from a version that does not parse")
    }

    // @verifies REQ-SW03-74#c
    @Test
    fun anImageOfAnotherSizeOrNoImageIsRefused() = runTest {
        val bundle = Bundle(mutableMapOf("firmware/main-1.5.0.npfw" to ByteArray(9)))
        assertFailsWith<FirmwareUpdateException> { BundledFirmwareSource(bundle).downloadFirmware("1.5.0", 10) }
        assertFailsWith<FirmwareUpdateException> { BundledFirmwareSource(bundle).downloadFirmware("1.6.0", 9) }
    }
}
