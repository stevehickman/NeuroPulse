package life.neurone.core.protocol

import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import java.util.concurrent.atomic.AtomicInteger
import kotlin.concurrent.thread
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertIs
import kotlin.test.assertSame
import kotlin.test.assertTrue
import life.neurone.core.common.InMemoryKeyValueStore

/**
 * The shipped library loads whole or not at all (`REQ-NPPS-34`, NP-NPPS-REF-001 §1.6), on the loader every Compose app uses.
 * Each test reads the real compiled-in files and parses with the real core, except where it puts in a file or a parser that
 * fails, so a failure can be made on purpose. The React app's tests of this row went with it on 2026-12-06 (`OI-UI-KMP-05` (5)).
 */
class NPBundledProtocolsLoadTests {

    private val real: (String) -> String? = { NPBundledProtocols.readResource("/protocols/predefined/$it") }

    /** The web core's own words when it is called before `initNppsCore` has loaded it (`NppsBackendWasm`). */
    private val notLoaded = "the NPPS core is not loaded: await initNppsCore() first"

    @AfterTest
    fun putTheShippedLibraryBack() {
        NPBundledProtocols.useForTest()
        NPZoneRegistry.use(NPBundledProtocols.namespace)
    }

    private fun failed(): NPBundledProtocols.Load.Failed = assertIs(NPBundledProtocols.load())

    // @verifies REQ-NPPS-34#a
    @Test
    fun aParseBeforeTheCoreIsLoadedFailsTheLoad_neverReadsAsAnEmptyFile_andNothingIsParsedUntilAsked() {
        var coreLoaded = false
        val parses = AtomicInteger()
        NPBundledProtocols.useForTest(real) { text ->
            parses.incrementAndGet()
            if (!coreLoaded) throw IllegalStateException(notLoaded)
            NPPSParser.parse(text)
        }
        // Reading what the manifest lists parses nothing: the loader parses only when a library asks for the library.
        assertTrue(NPBundledProtocols.manifestFiles.contains("00-zones.npps"))
        assertEquals(0, parses.get())

        val failure = failed()
        assertEquals(NPBundledProtocols.manifestFiles.map { "$it: $notLoaded" }, failure.failures, "every file is a failure, named")
        assertTrue(NPBundledProtocols.namespace.zones.isEmpty(), "no zone is read from a file that did not parse")
        assertTrue(NPBundledProtocols.namespace.entries.isEmpty(), "and no protocol is offered as if it were whole")

        // The core loads; the next attempt starts again and loads every zone and condition, each reference resolving.
        coreLoaded = true
        assertIs<NPBundledProtocols.Load.Loaded>(NPBundledProtocols.retry())
        val ns = NPBundledProtocols.namespace
        assertTrue(ns.zones.containsKey("Frontal"))
        assertTrue(ns.conditions.isNotEmpty())
        assertEquals(emptyList(), validateNamespaceReferences(ns))
    }

    // @verifies REQ-NPPS-34#b
    @Test
    fun eachListedFileThatIsMissingOrDoesNotParse_failsTheWholeLoad_andIsNamedWithWhy() {
        NPBundledProtocols.useForTest(files = { name ->
            when (name) {
                "00-zones.npps" -> "zone {{{ this is not NPPS"
                "00-conditions.npps" -> null
                else -> real(name)
            }
        })
        val failures = failed().failures
        assertEquals(2, failures.size, "$failures")
        assertTrue(failures[0].startsWith("00-zones.npps: ") && failures[0].length > "00-zones.npps: ".length, "the core's reason: ${failures[0]}")
        assertEquals("00-conditions.npps: not in the bundle", failures[1])
        assertTrue(NPBundledProtocols.namespace.entries.isEmpty())
    }

    // @verifies REQ-NPPS-34#b
    @Test
    fun theWavelengthRulesAndTheManifestAreFilesOfTheLoadToo() {
        // The wavelength rules are not consumed by this runtime, but the manifest lists them, so one that does not parse fails the load.
        NPBundledProtocols.useForTest(files = { if (it == "00-wavelength-rules.npps") "wavelength_rules {{{" else real(it) })
        assertTrue(failed().failures.single().startsWith("00-wavelength-rules.npps: "))
        NPBundledProtocols.useForTest(files = { if (it == "manifest.json") null else real(it) })
        assertEquals(listOf("manifest.json: not in the bundle"), failed().failures)
        NPBundledProtocols.useForTest(files = { if (it == "manifest.json") "{ not json" else real(it) })
        assertTrue(failed().failures.single().startsWith("manifest.json: "))
    }

    // @verifies REQ-NPPS-34#c
    @Test
    fun aFailedLoadOffersNothingOfTheLibrary_notOnlyNothingOfTheFileThatFailed() {
        val protocol = NPBundledProtocols.protocolFiles.first()
        NPBundledProtocols.useForTest(files = { if (it == protocol) "protocol {{{" else real(it) })
        val library = NPProtocolLibrary(InMemoryKeyValueStore())

        assertEquals(1, library.predefinedLoadFailures.size)
        assertTrue(library.predefinedLoadFailures.single().startsWith("$protocol: "))
        assertEquals(emptyList(), library.bundledProtocols, "no predefined protocol")
        assertTrue(library.allProtocols.isEmpty())
        assertTrue(library.pulseShapes.isEmpty(), "no shipped pulse shape")
        assertTrue(NPZoneRegistry.zones.isEmpty(), "no shipped zone, though the zones file itself parsed")
        assertTrue(NPBundledConditions.all.isEmpty(), "no shipped condition")
    }

    // @verifies REQ-NPPS-34#d
    @Test
    fun aFailedLoadIsNotRepeatedUntilRetried_thenStartsAgainFromTheManifest_andALoadedOneIsKept() {
        val manifestReads = AtomicInteger()
        var missing: String? = "00-zones.npps"
        NPBundledProtocols.useForTest(files = { name ->
            if (name == "manifest.json") manifestReads.incrementAndGet()
            if (name == missing) null else real(name)
        })
        val library = NPProtocolLibrary(InMemoryKeyValueStore())
        val first = failed()
        assertSame(first, NPBundledProtocols.load(), "asking again reports the same failure; nothing of it was kept")
        assertEquals(1, manifestReads.get())

        missing = null
        assertTrue(library.retryPredefinedLoad(), "the retry starts again from the manifest and loads the library")
        assertEquals(2, manifestReads.get())
        assertEquals(emptyList(), library.predefinedLoadFailures)
        assertEquals(NPBundledProtocols.protocolFiles.size, library.bundledProtocols.size)
        assertTrue(NPZoneRegistry.zones.containsKey("Frontal"), "zones resolve against what loaded")

        assertTrue(library.retryPredefinedLoad())
        assertEquals(2, manifestReads.get(), "a loaded library is not loaded again")
    }

    // @verifies REQ-NPPS-34#d
    @Test
    fun aRequestMadeWhileALoadIsInProgressJoinsIt_ratherThanStartingASecond() {
        val manifestReads = AtomicInteger()
        val inProgress = CountDownLatch(1)
        val release = CountDownLatch(1)
        NPBundledProtocols.useForTest(files = { name ->
            if (name == "manifest.json") {
                manifestReads.incrementAndGet()
                inProgress.countDown()
                release.await(10, TimeUnit.SECONDS)
            }
            if (name == "00-zones.npps") null else real(name)
        })
        var first: NPBundledProtocols.Load? = null
        var joined: NPBundledProtocols.Load? = null
        var retried: NPBundledProtocols.Load? = null
        val a = thread { first = NPBundledProtocols.load() }
        assertTrue(inProgress.await(10, TimeUnit.SECONDS), "the first load is under way")
        val b = thread { joined = NPBundledProtocols.load() }
        val c = thread { retried = NPBundledProtocols.retry() }
        // Both are waiting on the load in progress before it is let finish.
        val deadline = System.nanoTime() + TimeUnit.SECONDS.toNanos(10)
        while ((b.state != Thread.State.BLOCKED && b.state != Thread.State.WAITING) ||
            (c.state != Thread.State.BLOCKED && c.state != Thread.State.WAITING)
        ) {
            check(System.nanoTime() < deadline) { "the second and third requests never waited: ${b.state}, ${c.state}" }
            Thread.sleep(5)
        }
        release.countDown()
        listOf(a, b, c).forEach { it.join(10_000) }

        assertIs<NPBundledProtocols.Load.Failed>(first)
        assertSame(first, joined, "a request made during the load gets that load's result")
        assertSame(first, retried, "a retry asked during the load joins it too, and does not start a second")
        assertEquals(1, manifestReads.get(), "one load, read once")
    }
}
