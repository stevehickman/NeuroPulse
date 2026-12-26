package life.neurone.core.npps

import kotlinx.coroutines.test.runTest
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonNull
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.long
import life.neurone.core.platform.toHex
import life.neurone.core.protocol.BundledProtocolFiles
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.test.assertTrue

/**
 * The shared NPPS core through whichever binding this target has: JNI on the JVM, WebAssembly in the browser
 * and Node, the C ABI on Apple. The goldens are the web parser's and compiler's own output, and the Rust crate is
 * already diffed against them, so what this adds is each binding's marshalling: UTF-8 in both directions (the
 * messages hold `—` and `²`), the bytes of a descriptor, and the mapping of a refusal to an exception. The same
 * file runs on every target, so a binding cannot pass here and differ there. (`NppsCoreTests` in jvmTest covers
 * the rest of the API on the JVM.)
 */
class NppsBackendParityTests {

    private fun golden(text: String): JsonObject = Json.parseToJsonElement(text).jsonObject

    private val parseKeys = listOf("entries", "zones", "conditions", "wavelengthRules", "limits")

    /** What the web parser's `parseNPPSFile` and `parseNPPSLimits` reduce to: it keeps only the first `limits` block. */
    private fun reduce(parsed: JsonObject): JsonObject =
        JsonObject(parsed + ("limits" to (parsed["limits"]!!.jsonArray.firstOrNull() ?: JsonNull)))

    private fun checkParse(name: String, source: String, expected: JsonObject, failures: MutableList<String>) {
        val want = expected["error"]
        try {
            val got = reduce(NppsCore.parse(source))
            if (want != null && want !is JsonNull) failures += "$name: accepted what the web parser refuses: $want"
            else for (key in parseKeys) if (got[key] != expected[key]) failures += "$name: $key differ"
        } catch (e: IllegalArgumentException) {
            if (want == null || want is JsonNull) failures += "$name: refused what the web parser accepts: ${e.message}"
            else if (e.message != want.jsonPrimitive.content) {
                failures += "$name: message differs\n  core: ${e.message}\n  web:  ${want.jsonPrimitive.content}"
            }
        }
    }

    // @verifies REQ-NPPS-12
    @Test
    fun theWholeShippedLibraryParsesAsTheWebParserDoes() = runTest {
        prepareNppsCore()
        val files = golden(TestGoldens.parse)["files"]!!.jsonObject
        assertTrue(files.size > 60, "the golden covers the shipped library")
        val failures = mutableListOf<String>()
        for ((relative, expected) in files) {
            val source = if (relative.startsWith("protocols/predefined/")) {
                BundledProtocolFiles.files[relative.removePrefix("protocols/predefined/")]
            } else {
                TestGoldens.fixtures[relative]
            }
            if (source == null) failures += "$relative: not bundled"
            else checkParse(relative, source, expected.jsonObject, failures)
        }
        assertTrue(failures.isEmpty(), "${failures.size} divergence(s):\n" + failures.joinToString("\n"))
    }

    // @verifies REQ-NPPS-12
    @Test
    fun theRefusalAndAliasCorpusParsesAsTheWebParserDoes() = runTest {
        prepareNppsCore()
        val cases = golden(TestGoldens.parse)["cases"]!!.jsonObject
        val failures = mutableListOf<String>()
        for ((name, case) in cases) checkParse(name, case.jsonObject["source"]!!.jsonPrimitive.content, case.jsonObject, failures)
        assertTrue(failures.isEmpty(), "${failures.size} divergence(s):\n" + failures.joinToString("\n"))
    }

    private fun options(cases: JsonObject, withClinician: Boolean) = NppsCore.CompileOptions(
        zones = cases["zones"]!!.jsonObject.mapValues { (_, v) -> v.jsonArray.map { it.jsonPrimitive.int } },
        clinicianSockets = if (withClinician) cases["clinicianSockets"]!!.jsonArray.map { it.jsonPrimitive.int } else null,
        nowUnix = cases["compiledAt"]!!.jsonPrimitive.long,
        sessionUuid = ByteArray(16) { cases["sessionUuidByte"]!!.jsonPrimitive.int.toByte() },
    )

    // @verifies REQ-NPPS-12
    @Test
    fun everyGoldenDefinitionCompilesToTheWebCompilersBytes() = runTest {
        prepareNppsCore()
        val cases = golden(TestGoldens.hubCases)
        val expected = golden(TestGoldens.hubGolden)
        val definitions = cases["cases"]!!.jsonObject
        assertTrue(definitions.size >= 22)
        for ((name, case) in definitions) {
            val blob = NppsCore.compile(case.jsonObject["def"]!!.jsonObject, options(cases, true)).descriptor
            assertEquals(case.jsonObject["hex"]!!.jsonPrimitive.content, blob.toHex(), name)
            assertEquals(expected[name]!!.jsonPrimitive.content, blob.toHex(), "$name (the file the other runtimes read)")
        }
    }

    // @verifies REQ-NPPS-12
    @Test
    fun everyRefusalReadsAsTheWebCompilersDoes() = runTest {
        prepareNppsCore()
        val cases = golden(TestGoldens.hubCases)
        val errors = cases["errors"]!!.jsonObject.filterValues { it.jsonObject["message"] !is JsonNull }
        assertTrue(errors.size >= 15)
        for ((name, case) in errors) {
            val withClinician = !case.jsonObject["noClinicianSockets"]!!.jsonPrimitive.content.toBoolean()
            val refusal = assertFailsWith<IllegalArgumentException>(name) {
                NppsCore.compile(case.jsonObject["def"]!!.jsonObject, options(cases, withClinician))
            }
            assertEquals(case.jsonObject["message"]!!.jsonPrimitive.content, refusal.message, name)
        }
    }

    // @verifies REQ-NPPS-71#e
    @Test
    fun aCompositeCompilesWithTheCompilersWarningsBesideItsDescriptor() = runTest {
        prepareNppsCore()
        // A name that is not ASCII, so the warning's text is marshalled as well as its shape.
        val name = "Calme — 20 min"
        val protocol = """{"name":"$name","timingMode":{"type":"duration","seconds":1200},"modalities":[{"type":"audio_entrainment","enabled":true,
            "params":{"carrierHz":440,"volumeDb":60,"binauralBeatsHz":10,"eegAdaptive":false,"boneConductionPacer":false},
            "interval":{"startOffsetSeconds":0,"intervalOnSeconds":0,"intervalOffSeconds":0}}]}"""
        val options = NppsCore.CompileOptions(zones = emptyMap(), nowUnix = 1, sessionUuid = ByteArray(16) { 0x11 })
        fun layer(seconds: Int) = NppsCore.compileComposite(
            golden("""{"name":"C","conflictResolution":"merge","layers":[{"protocolName":"$name","startOffsetSeconds":0,"durationSeconds":$seconds,"intensityScale":1}]}"""),
            golden("""{"$name":$protocol}"""),
            options,
        )
        val shorter = layer(900)
        assertEquals(
            listOf<JsonElement>(golden("""{"key":"VALIDATE_MSG_LAYER_SHORTER","args":["1","$name","15m","20m"]}""")),
            shorter.warnings,
        )
        // The descriptor is whole: the magic at one end, the zeroed signature slot at the other, and the same size as the composite
        // that sets no other length.
        val equal = layer(1200)
        assertEquals("5048504e", shorter.descriptor.copyOf(4).toHex())
        assertTrue(shorter.descriptor.takeLast(64).all { it == 0.toByte() })
        assertEquals(equal.descriptor.size, shorter.descriptor.size)
        // Nothing to warn of, in a composite or in a protocol.
        assertEquals(emptyList(), equal.warnings)
        assertEquals(emptyList(), NppsCore.compile(golden(protocol), options).warnings)
    }

    // @verifies REQ-NPPS-18
    @Test
    fun theBundledLibraryBuildsANamespaceWithoutErrors() = runTest {
        prepareNppsCore()
        assertTrue(life.neurone.core.protocol.NPBundledProtocols.namespace.entries.isNotEmpty())
    }
}

/** Make the NPPS core callable on this target before a test uses it (a no-op where it is linked in). */
internal expect suspend fun prepareNppsCore()
