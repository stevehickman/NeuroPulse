package life.neurone.core.analytics

import kotlin.coroutines.ContinuationInterceptor
import kotlin.coroutines.CoroutineContext
import kotlin.coroutines.EmptyCoroutineContext
import kotlinx.coroutines.CoroutineDispatcher
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.CoroutineStart
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.async
import kotlinx.coroutines.runBlocking
import kotlinx.coroutines.yield
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.platform.toHex
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertSame
import kotlin.test.assertTrue

private const val HUB = "AA:BB:CC:00:00:01"

/** The hub token of the helmet's owner, and the one a new owner's helmet delivers after a reset or a sale. */
private val OWNERS_TOKEN = ByteArray(32) { 0x11 }
private val NEW_OWNERS_TOKEN = ByteArray(32) { 0x22 }
private val RECORD = byteArrayOf(1, 2, 3)

/**
 * The SHDR upload against the other writers of the warranty owner's store.
 *
 * In the app the upload runs on a background thread. The store's other writers run on the main thread: the screens' grant and
 * revoke, and the hub token's collector, which ends a custody when a new owner's token arrives. Each reads a whole value, changes
 * it and writes it back. These tests interleave the two at the worst moment, deterministically. The main thread is one queue
 * ([MainThread]). The other writer is posted to it at the moment the upload touches the token value or reads a staged record, and
 * runs then if the main thread is free, as it would be while the upload's steps ran on the background thread. With the upload's
 * owner-store steps on the main thread ([FleetUploader]'s store context), it is not free, so the other writer runs after the step.
 * The last test checks that the harness does reproduce each race when the steps are left on the upload's own thread, as before.
 */
class FleetUploadOwnerStoreRaceTests {

    /** The app's main thread as one queue: a task starts only when none is running, in the order posted. */
    private class MainThread : CoroutineDispatcher() {
        private val queue = ArrayDeque<Runnable>()
        private var running = false

        override fun dispatch(context: CoroutineContext, block: Runnable) {
            queue.addLast(block)
        }

        fun post(task: () -> Unit) {
            queue.addLast(Runnable(task))
        }

        /** Run what is posted, one task at a time. While a task runs this does nothing: a busy main thread starts no other task. */
        fun runPending() {
            if (running) return
            while (queue.isNotEmpty()) {
                running = true
                try {
                    queue.removeFirst().run()
                } finally {
                    running = false
                }
            }
        }
    }

    /**
     * One race. The other writer is posted to the main thread at one moment of the upload, [at]. It records what the upload does to
     * the token value and to the staged records once the other writer has run.
     */
    private class Race(private val main: MainThread, private val at: At) {
        /** The moment: the upload's first read of the token value, its first write of it, or its read of a staged record. */
        enum class At { TOKEN_READ, TOKEN_WRITE, STAGED_READ }

        private var other: (() -> Unit)? = null
        private var otherDone = false

        /** Writes of the token value after the other writer ran: a token made, stored or replaced after a custody end or a revoke. */
        var tokenWritesAfter = 0
            private set

        /** Reads of a staged record after the other writer ran. */
        var stagedReadsAfter = 0
            private set

        fun arm(writer: () -> Unit) {
            other = writer
        }

        private fun fire() {
            val writer = other ?: return
            other = null
            main.post {
                writer()
                otherDone = true
            }
            main.runPending()
        }

        /** The upload's view of the owner's store: the same values, with the moment of the race marked. */
        fun uploadView(inner: KeyValueStore): KeyValueStore = object : KeyValueStore by inner {
            override fun getString(key: String): String? {
                if (key == FleetUploader.TOKEN_PREF && at == At.TOKEN_READ) fire()
                return inner.getString(key)
            }

            override fun putString(key: String, value: String) {
                if (key == FleetUploader.TOKEN_PREF) {
                    if (at == At.TOKEN_WRITE) fire()
                    if (otherDone) tokenWritesAfter++
                }
                inner.putString(key, value)
            }

            override fun remove(key: String) {
                if (key == FleetUploader.TOKEN_PREF && otherDone) tokenWritesAfter++
                inner.remove(key)
            }
        }

        /** The staged records, in memory, keyed as a host keys them. */
        val staging = Staging()

        inner class Staging : ShdrStaging {
            val files = mutableMapOf<String, ByteArray>()
            override fun read(helmetKey: String): ByteArray? {
                if (at == At.STAGED_READ) fire()
                if (otherDone) stagedReadsAfter++
                return files[helmetKey]
            }
            override fun stage(helmetKey: String, record: ByteArray) {
                files[helmetKey] = record
            }
            override fun clear(helmetKey: String) {
                files.remove(helmetKey)
            }
        }
    }

    /** One install: the owner's store that both views open, the screens' gate over it, and the upload over its own view. */
    private class Install(confined: Boolean, raceAt: Race.At) {
        val main = MainThread()
        val race = Race(main, raceAt)
        private val owners = InMemoryKeyValueStore()
        val screens = WarrantyAnalyticsGate(WarrantyOwnerStore(owners, staging = race.staging))
        private val uploadView = race.uploadView(owners)
        val tokens = SealedDeviceTokenStore(uploadView)

        // No gateway key: the upload decides and sends nothing, so these tests reach no network.
        val uploader = FleetUploader(
            tokens,
            FleetUploadGate(FleetUploadRecords(uploadView, staging = race.staging)),
            never,
            gatewayKeyConfigHex = "",
            storeContext = if (confined) main else EmptyCoroutineContext,
        ).also { it.setHubIdentifier(HUB) }

        /** Upload the staged record as the app does, from off the main thread, running the main thread until the upload ends. */
        fun upload() = runBlocking {
            val upload = async(start = CoroutineStart.UNDISPATCHED) { uploader.uploadStaged(HUB) }
            while (!upload.isCompleted) {
                main.runPending()
                yield()
            }
            main.runPending()
            upload.await()
        }
    }

    /**
     * A new owner's hub token arrives, and so ends the custody, as the upload decides what to send: as it reads the token value (by
     * default) or the staged record.
     */
    private fun custodyEndsDuringTheDecision(confined: Boolean, at: Race.At = Race.At.TOKEN_READ) = Install(confined, at).apply {
        screens.grant(HUB)
        uploader.upgradeDeviceToken(OWNERS_TOKEN, HUB)
        assertTrue(screens.stage(HUB, RECORD))
        race.arm { uploader.upgradeDeviceToken(NEW_OWNERS_TOKEN, HUB) }
        upload()
    }

    /**
     * The owner revokes on the owner's page as the upload decides what to send: for a helmet with no token yet, or with the hub's
     * token held for the link because it arrived before the owner consented.
     */
    private fun ownerRevokesDuringTheDecision(confined: Boolean, heldToken: Boolean) = Install(confined, Race.At.TOKEN_READ).apply {
        if (heldToken) uploader.upgradeDeviceToken(OWNERS_TOKEN, HUB)
        screens.grant(HUB)
        assertTrue(screens.stage(HUB, RECORD))
        race.arm { screens.revoke(HUB) }
        upload()
    }

    /** The hub's token arrives as the upload stores the interim token it made for the helmet. */
    private fun hubTokenArrivesAsTheUploadStoresAToken(confined: Boolean) = Install(confined, Race.At.TOKEN_WRITE).apply {
        screens.grant(HUB)
        assertTrue(screens.stage(HUB, RECORD))
        race.arm { uploader.upgradeDeviceToken(OWNERS_TOKEN, HUB) }
        upload()
    }

    // @verifies REQ-SHDR-09#d REQ-SHDR-08#a
    @Test fun aCustodyThatEndsAsAnUploadDecidesKeepsNoTokenAfterTheEnd() {
        val install = custodyEndsDuringTheDecision(confined = true)
        assertEquals(0, install.race.tokenWritesAfter, "no token is made or stored for the helmet once its custody has ended")
        assertNull(install.tokens.load(HUB), "the ended custody's token is forgotten, and nothing takes its place")
        assertFalse(install.screens.isDecided(HUB), "the helmet reads as never asked")
    }

    // @verifies REQ-SHDR-09#d
    @Test fun aCustodyThatEndsAsAnUploadReadsTheStagedRecordLeavesNoReadAfterTheEnd() {
        val install = custodyEndsDuringTheDecision(confined = true, at = Race.At.STAGED_READ)
        assertEquals(0, install.race.stagedReadsAfter, "the staged record is read wholly before the custody ends, never after it")
        assertEquals(0, install.race.tokenWritesAfter)
        assertNull(install.tokens.load(HUB), "the ended custody's token is forgotten, and nothing takes its place")
    }

    // @verifies REQ-SHDR-08#a
    @Test fun aRevokeAsAnUploadDecidesMakesNoTokenAfterTheRevoke() {
        val install = ownerRevokesDuringTheDecision(confined = true, heldToken = false)
        assertEquals(0, install.race.tokenWritesAfter, "no interim token is made for a helmet whose consent was revoked")
        assertFalse(install.screens.isOpen(HUB))
        assertTrue(install.race.staging.files.isEmpty(), "the revoke deleted the staged record")
    }

    // @verifies REQ-SHDR-08#e
    @Test fun aRevokeAsAnUploadDecidesStoresNoHeldHubTokenAfterTheRevoke() {
        val install = ownerRevokesDuringTheDecision(confined = true, heldToken = true)
        assertEquals(0, install.race.tokenWritesAfter, "the hub's held token is not stored for a helmet whose consent was revoked")
        assertFalse(install.screens.isOpen(HUB))
    }

    // @verifies REQ-SHDR-09#d
    @Test fun aHubTokenThatArrivesAsAnUploadStoresATokenIsKeptSoANewOwnersTokenEndsTheCustody() {
        val install = hubTokenArrivesAsTheUploadStoresAToken(confined = true)
        assertEquals(OWNERS_TOKEN.toHex(), install.tokens.loadHubToken(HUB), "the hub's token is the one kept, not the upload's interim one")
        install.uploader.upgradeDeviceToken(NEW_OWNERS_TOKEN, HUB)
        assertFalse(install.screens.isOpen(HUB), "a different hub token over the kept one ends the custody")
        assertNull(install.tokens.load(HUB), "and the new owner's token is held for the link, not stored")
    }

    // @verifies REQ-SHDR-09#d
    @Test fun theAppRunsTheUploadsStoreStepsOnItsScopesDispatcherAndNotUnderItsJob() {
        val main = MainThread()
        val context = FleetUploadWiring.storeContext(CoroutineScope(SupervisorJob() + main))
        assertSame(main, context[ContinuationInterceptor])
        assertNull(context[Job], "a step stays a child of the upload that asked for it")
    }

    // @verifies-none harness self-check: with the upload's steps left on the upload's own thread, as before the store context, the
    // harness reproduces each race, so the tests above cannot pass for want of an interleaving
    @Test fun withoutTheStoreContextEachRaceHappens() {
        custodyEndsDuringTheDecision(confined = false).let {
            assertTrue(it.race.tokenWritesAfter > 0)
            assertNotNull(it.tokens.load(HUB), "a token was made and stored for a helmet whose custody had ended")
        }
        custodyEndsDuringTheDecision(confined = false, at = Race.At.STAGED_READ).let {
            assertTrue(it.race.stagedReadsAfter > 0, "the staged record was read after the custody had ended")
        }
        ownerRevokesDuringTheDecision(confined = false, heldToken = false).let { assertTrue(it.race.tokenWritesAfter > 0) }
        ownerRevokesDuringTheDecision(confined = false, heldToken = true).let { assertTrue(it.race.tokenWritesAfter > 0) }
        hubTokenArrivesAsTheUploadStoresAToken(confined = false).let {
            assertNull(it.tokens.loadHubToken(HUB), "the hub's token was overwritten by the upload's interim one")
            it.uploader.upgradeDeviceToken(NEW_OWNERS_TOKEN, HUB)
            assertTrue(it.screens.isOpen(HUB), "so a new owner's token did not end the custody")
        }
    }

    private companion object {
        /** A transport that must not be reached. */
        val never = object : HttpTransport {
            override suspend fun post(request: HttpRequest): HttpResponse? = error("a request was made")
        }
    }
}
