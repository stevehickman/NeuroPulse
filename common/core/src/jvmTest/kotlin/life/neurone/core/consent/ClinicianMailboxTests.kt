package life.neurone.core.consent

import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.long
import kotlinx.serialization.json.put
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PresenceInstall
import life.neurone.core.data.RandomSource
import life.neurone.core.models.ClinicianConsentGrant
import life.neurone.core.models.ClinicianUseCaseTier
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.toHex
import java.time.LocalDate
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The device half of the T2 sealed mailbox (`NP-API-001` §3.0; `docs/reference/consent-engine.md` `REQ-CONSENT-30` to
 * `REQ-CONSENT-32`): when a grant gets its mailbox, what may be sealed and opened under it, and how it closes. The clinician's side
 * is played here through the same core operations the clinician's tool will use.
 */
class ClinicianMailboxTests {

    private object NoAnalytics : AnalyticsBackend {
        override fun configure() {}
        override fun reset() {}
        override fun track(event: String, properties: Map<String, String>) {}
    }

    /** Distinct bytes on every call, so two keys, queues or capabilities never coincide by the test's doing. */
    private class CountingRandom : RandomSource {
        private var n = 0
        override fun nextBytes(count: Int): ByteArray = ByteArray(count) { i -> ((n * 31 + i * 7 + 1) and 0xff).toByte() }.also { n++ }
    }

    private var day = LocalDate.now().toString()

    private fun store(kv: KeyValueStore = InMemoryKeyValueStore()) =
        ConsentStore(kv, ResearchAnalyticsGate(kv, NoAnalytics), today = { day })

    private fun grant(id: String = "grant-1", expiresInDays: Long = 30): ClinicianConsentGrant {
        val tier = ClinicianUseCaseTier.FULL_CLINICAL
        val useCases = ConsentEngine.useCasesAvailableFor(tier).map { it.id }.sorted()
        val from = LocalDate.now().minusDays(1).toString()
        return ClinicianConsentGrant(
            id = id,
            clinicianName = "Dr. Test",
            clinicianOrganization = "Test Clinic",
            tier = tier,
            grantedAtDay = from,
            expiresAtDay = LocalDate.now().plusDays(expiresInDays).toString(),
            accessScopes = listOf(ConsentEngine.initialAccessScope(useCases.toSet(), tier, from, includesPriorData = false)),
            useCaseIds = useCases,
        )
    }

    // ── The clinician's side, through the core ───────────────────────────

    private val clinicianSeed = ByteArray(32) { 0x41 }
    private val nonce = ByteArray(16) { 0x5a }

    private fun clinicianCode(): String = NppsCore.migrationSecret(
        buildJsonObject { put("op", "mailboxOfferMake"); put("seed", NppsCore.secretRef(0)); put("nonce", nonce.toHex()) },
        listOf(clinicianSeed.copyOf()),
    ).answer["offer"]!!.jsonPrimitive.content

    private fun clinicianOpensReply(sealed: String): JsonObject = NppsCore.migrationSecret(
        buildJsonObject { put("op", "mailboxReplyOpen"); put("seed", NppsCore.secretRef(0)); put("nonce", nonce.toHex()); put("sealed", sealed) },
        listOf(clinicianSeed.copyOf()),
    ).answer

    private fun clinicianOpens(reply: JsonObject, message: SealedMailboxMessage): JsonObject = NppsCore.migrationSecret(
        buildJsonObject {
            put("op", "mailboxOpen"); put("seed", NppsCore.secretRef(0))
            put("senderSignPublicKey", reply["signPublicKey"]!!.jsonPrimitive.content)
            put("queue", message.queue); put("sealed", message.sealed)
        },
        listOf(clinicianSeed.copyOf()),
    ).answer

    private fun clinicianSeals(reply: JsonObject, sequence: Long, body: ByteArray): String = NppsCore.migrationSecret(
        buildJsonObject {
            put("op", "mailboxSeal"); put("seed", NppsCore.secretRef(0))
            put("recipientSealPublicKey", reply["sealPublicKey"]!!.jsonPrimitive.content)
            put("queue", reply["toPersonQueue"]!!.jsonPrimitive.content); put("sequence", sequence)
            put("backlog", body.toHex()); put("entropy", NppsCore.secretRef(1))
        },
        listOf(clinicianSeed.copyOf(), ByteArray(32) { sequence.toByte() }),
    ).answer["sealed"]!!.jsonPrimitive.content

    /** A store holding one grant with a mailbox made from the clinician's code, and the reply as the clinician opened it. */
    private fun withMailbox(kv: KeyValueStore = InMemoryKeyValueStore()): Pair<ConsentStore, JsonObject> {
        val consent = store(kv)
        assertTrue(consent.grantClinicianAccess(grant()))
        assertNotNull(consent.attachClinicianMailbox("grant-1", clinicianCode(), CountingRandom()))
        val reply = clinicianOpensReply(consent.clinicianGrants.single().mailbox!!.pendingReply!!)
        assertTrue(reply["ok"]!!.jsonPrimitive.boolean)
        return consent to reply
    }

    // ── Tests ────────────────────────────────────────────────────────────

    // The seed is kept with the grant in the person's store, read back after a restart, and named nowhere a log would show it.
    // @verifies REQ-CONSENT-30#b
    @Test
    fun theGrantsSeedIsKeptWithTheGrantInThePersonsStoreAndRedacted() {
        val kv = InMemoryKeyValueStore()
        val (consent, reply) = withMailbox(kv)
        val mailbox = consent.clinicianGrants.single().mailbox!!
        assertEquals(64, mailbox.seed.length)
        assertEquals(mailbox, store(kv).clinicianGrants.single().mailbox, "read back after a restart")
        assertFalse(mailbox.toString().contains(mailbox.seed), "a log line never shows the seed")
        assertFalse(reply.toString().contains(mailbox.seed), "the clinician learns public keys only")
        assertFalse(reply.toString().contains(mailbox.toPersonCapability), "and capability hashes only")
    }

    // @verifies REQ-CONSENT-31#c
    @Test
    fun aMailboxIsMadeOnlyOnceOnlyForAGrantInForceAndOnlyFromACliniciansCode() {
        val consent = store()
        assertNull(consent.attachClinicianMailbox("no-such-grant", clinicianCode()))
        assertTrue(consent.grantClinicianAccess(grant()))
        assertNull(consent.attachClinicianMailbox("grant-1", "not a code"), "anything scanned that is not a clinician's code")
        val id = assertNotNull(consent.attachClinicianMailbox("grant-1", clinicianCode(), CountingRandom()))
        assertNull(consent.attachClinicianMailbox("grant-1", clinicianCode(), CountingRandom()), "a grant has one mailbox")
        assertEquals(id, consent.clinicianGrants.single().mailbox!!.handshakeId)

        assertTrue(consent.grantClinicianAccess(grant(id = "grant-2")))
        consent.revokeClinicianAccess("grant-2")
        assertNull(consent.attachClinicianMailbox("grant-2", clinicianCode(), CountingRandom()), "a revoked grant gets none")
    }

    // @verifies REQ-CONSENT-31#c
    @Test
    fun noMailboxIsMadeWhileThePersonIsNotPresent() {
        val install = PresenceInstall { setOf(ConsentStore.GRANTS_KEY) }
        val run = install.Run()
        run.unlock()
        val consent = ConsentStore(run.kv, ResearchAnalyticsGate(run.kv, NoAnalytics), lock = run.lock)
        assertTrue(consent.grantClinicianAccess(grant()))
        run.lock.lock()
        assertNull(consent.attachClinicianMailbox("grant-1", clinicianCode(), CountingRandom()))
        run.unlock()
        assertNull(consent.clinicianGrants.single().mailbox)
    }

    // @verifies REQ-CONSENT-32#b
    @Test
    fun theClinicianReadsWhatThePersonSealsAndThePersonReadsTheCliniciansMessagesInOrderOnly() {
        val (consent, reply) = withMailbox()
        val sent = assertNotNull(consent.sealClinicianMessage("grant-1", "day one".encodeToByteArray(), CountingRandom()))
        val opened = clinicianOpens(reply, sent)
        assertTrue(opened["ok"]!!.jsonPrimitive.boolean)
        assertEquals(0L, opened["sequence"]!!.jsonPrimitive.long)
        assertEquals(1L, consent.clinicianGrants.single().mailbox!!.nextSequence, "the next message is numbered on")

        val first = clinicianSeals(reply, 0, "protocol".encodeToByteArray())
        val second = clinicianSeals(reply, 1, "next".encodeToByteArray())
        assertContentEquals("protocol".encodeToByteArray(), assertNotNull(consent.openClinicianMessage("grant-1", first)).chunk)
        assertNull(consent.openClinicianMessage("grant-1", first), "a message opened once is refused again")
        assertNotNull(consent.openClinicianMessage("grant-1", second))
        assertNull(consent.openClinicianMessage("grant-1", first), "an older one is refused")
        assertNull(consent.openClinicianMessage("grant-1", sent.sealed), "a message the person sent is not one for them")
    }

    // @verifies REQ-CONSENT-32#d
    @Test
    fun nothingIsSealedOrOpenedUnderARevokedOrLapsedGrantOrWhileLocked() {
        val (consent, reply) = withMailbox()
        val waiting = clinicianSeals(reply, 0, "x".encodeToByteArray())
        consent.revokeClinicianAccess("grant-1")
        assertNull(consent.sealClinicianMessage("grant-1", byteArrayOf(1), CountingRandom()), "revoked")
        assertNull(consent.openClinicianMessage("grant-1", waiting), "revoked")

        val (lapsing, _) = withMailbox()
        day = LocalDate.now().plusDays(31).toString()
        assertNull(lapsing.sealClinicianMessage("grant-1", byteArrayOf(1), CountingRandom()), "past the expiry day")

        day = LocalDate.now().toString()
        val install = PresenceInstall { setOf(ConsentStore.GRANTS_KEY) }
        val run = install.Run()
        run.unlock()
        val locked = ConsentStore(run.kv, ResearchAnalyticsGate(run.kv, NoAnalytics), lock = run.lock, today = { day })
        assertTrue(locked.grantClinicianAccess(grant()))
        assertNotNull(locked.attachClinicianMailbox("grant-1", clinicianCode(), CountingRandom()))
        run.lock.lock()
        assertNull(locked.sealClinicianMessage("grant-1", byteArrayOf(1), CountingRandom()), "while the person is not present")
    }

    // @verifies REQ-CONSENT-32#e
    @Test
    fun aRevokedOrLapsedGrantsQueuesAreListedForClosingUntilClosedAndThenItsSecretsAreErased() {
        val (consent, _) = withMailbox()
        assertTrue(consent.clinicianMailboxesToClose().isEmpty(), "a grant in force keeps its queues")
        consent.markClinicianMailboxClosed("grant-1")
        assertNull(consent.clinicianGrants.single().mailbox!!.closedOnDay, "a grant in force cannot be closed")

        consent.revokeClinicianAccess("grant-1")
        val closing = consent.clinicianMailboxesToClose().single()
        val m = consent.clinicianGrants.single().mailbox!!
        assertEquals(m.toPersonQueue, closing.toPersonQueue)
        assertEquals(m.toPersonCapability, closing.toPersonCapability)

        consent.markClinicianMailboxClosed("grant-1")
        val closed = consent.clinicianGrants.single().mailbox!!
        assertEquals(day, closed.closedOnDay)
        assertEquals("", closed.seed)
        assertEquals("", closed.toClinicianCapability)
        assertEquals("", closed.toPersonCapability)
        assertNull(closed.pendingReply)
        assertTrue(consent.clinicianMailboxesToClose().isEmpty())

        val (lapsing, _) = withMailbox()
        day = LocalDate.now().plusDays(31).toString()
        assertEquals(listOf("grant-1"), lapsing.clinicianMailboxesToClose().map { it.grantId }, "the day after the expiry day")
    }

    // @verifies REQ-CONSENT-32#e
    @Test
    fun aCloseReportedWhileLockedIsWrittenAtTheUnlock() {
        val install = PresenceInstall { setOf(ConsentStore.GRANTS_KEY) }
        val run = install.Run()
        run.unlock()
        val consent = ConsentStore(run.kv, ResearchAnalyticsGate(run.kv, NoAnalytics), lock = run.lock, today = { day })
        assertTrue(consent.grantClinicianAccess(grant()))
        assertNotNull(consent.attachClinicianMailbox("grant-1", clinicianCode(), CountingRandom()))
        consent.revokeClinicianAccess("grant-1")
        run.lock.lock()
        consent.markClinicianMailboxClosed("grant-1")
        run.unlock()
        assertEquals("", consent.clinicianGrants.single().mailbox!!.seed)
    }
}
