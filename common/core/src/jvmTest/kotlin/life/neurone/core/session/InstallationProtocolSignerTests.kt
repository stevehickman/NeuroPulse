package life.neurone.core.session

import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.common.SecretKeyUnavailableException
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotEquals
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The installation's own protocol-signing key: made once, kept wrapped on the device, and never replaced by a run that cannot read it. */
class InstallationProtocolSignerTests {
    private val message = "the signed region's digest".encodeToByteArray()
    private val key = InstallationProtocolSigner.KEY

    /** One run of the app: a sealing store over the host's store and keystore, as `ProtectedStorage` opens it. */
    private fun run(host: KeyValueStore, secrets: SecretKeyStore, readable: () -> Boolean = { true }, fallback: ProtocolSigner = Ed25519ProtocolSigner()): InstallationProtocolSigner {
        val sealing = EncryptedKeyValueStore(host, secrets, setOf(key))
        return InstallationProtocolSigner(sealing, sealing, readable, fallback)
    }

    private class Unreachable(private val real: SecretKeyStore) : SecretKeyStore {
        var reachable = true
        override fun load(): ByteArray? = if (reachable) real.load() else throw SecretKeyUnavailableException("timed out")
        override fun store(key: ByteArray) = if (reachable) real.store(key) else throw SecretKeyUnavailableException("timed out")
        override fun destroy() = real.destroy()
    }

    // @verifies REQ-SW03-73#a
    @Test
    fun theSameKeySignsInEveryLaterRun() {
        val host = InMemoryKeyValueStore()
        val secrets = InMemorySecretKeyStore()
        val first = run(host, secrets).sign(message)
        val later = run(host, secrets).sign(message)
        assertEquals(first.publicKeyFingerprint, later.publicKeyFingerprint)
        // Ed25519 is deterministic: the same seed signs the same message to the same bytes.
        assertContentEquals(first.signature, later.signature)
        assertNotEquals(first.publicKeyFingerprint, Ed25519ProtocolSigner().sign(message).publicKeyFingerprint, "a per-run key is another key")
    }

    // @verifies REQ-SW03-73#b
    @Test
    fun theSeedIsKeptOnlyWrappedAndSealed() {
        val host = InMemoryKeyValueStore()
        val seed = ByteArray(32) { (it * 7 + 3).toByte() }
        val sealing = EncryptedKeyValueStore(host, InMemorySecretKeyStore(), setOf(key))
        InstallationProtocolSigner(sealing, sealing, randomBytes = { seed.copyOf(it) }).sign(message)
        val raw = host.getString(key)!!
        assertTrue(raw.startsWith(EncryptedKeyValueStore.PREFIX), "the record is sealed at rest")
        val record = sealing.getString(key)!!
        val seedHex = seed.joinToString("") { "%02x".format(it) }
        assertFalse(seedHex in raw || seedHex in record, "the seed is in the stored record as hex")
        // The record opens only as a wrapped secret, under its own name, back into the seed.
        assertContentEquals(seed, sealing.unwrapSecret(InstallationProtocolSigner.WRAP_NAME, record))
        assertNull(sealing.unwrapSecret(key, record), "the wrap does not open under the stored value's own name")
    }

    // @verifies REQ-SW03-73#a
    @Test
    fun destroyingTheDataKeyDestroysTheKeyAndTheNextSignatureMakesANewOne() {
        val host = InMemoryKeyValueStore()
        val secrets = InMemorySecretKeyStore()
        val sealing = EncryptedKeyValueStore(host, secrets, setOf(key))
        val before = InstallationProtocolSigner(sealing, sealing).sign(message)
        sealing.destroyKey()
        val after = run(host, secrets).sign(message)
        assertNotEquals(before.publicKeyFingerprint, after.publicKeyFingerprint)
        assertEquals(after.publicKeyFingerprint, run(host, secrets).sign(message).publicKeyFingerprint, "the new key is kept in turn")
    }

    // @verifies REQ-SW03-73#d
    @Test
    fun aKeystoreThatCannotBeAskedSignsWithThePerRunKeyAndLeavesTheKeptOne() {
        val host = InMemoryKeyValueStore()
        val secrets = Unreachable(InMemorySecretKeyStore())
        val kept = run(host, secrets).sign(message).publicKeyFingerprint
        val record = host.getString(key)
        secrets.reachable = false
        val fallback = Ed25519ProtocolSigner()
        val meanwhile = run(host, secrets, fallback = fallback).sign(message)
        assertEquals(fallback.sign(message).publicKeyFingerprint, meanwhile.publicKeyFingerprint)
        assertEquals(record, host.getString(key), "the kept record is untouched")
        secrets.reachable = true
        assertEquals(kept, run(host, secrets).sign(message).publicKeyFingerprint)
    }

    // @verifies REQ-SW03-73#d
    @Test
    fun noKeyIsMadeOrKeptWhileThePresenceGateIsLocked() {
        val host = InMemoryKeyValueStore()
        val fallback = Ed25519ProtocolSigner()
        val signed = run(host, InMemorySecretKeyStore(), readable = { false }, fallback = fallback).sign(message)
        assertEquals(fallback.sign(message).publicKeyFingerprint, signed.publicKeyFingerprint)
        assertNull(host.getString(key), "nothing is written while the person is not present")
    }

    // @verifies REQ-SW03-73#c
    @Test
    fun theKeyIsPerInstallSealedAndInNoBundleItemOrUnlockedTier() {
        val keys = life.neurone.core.npps.NppsCore.migration(
            kotlinx.serialization.json.buildJsonObject { put("op", kotlinx.serialization.json.JsonPrimitive("itemKeys")) },
        )
        fun list(name: String) = keys[name]!!.jsonArray.map { it.jsonPrimitive.content }
        assertTrue(key in list("perInstall"), "the key is the installation's, not a user's data")
        val carried = keys["carried"]!!.jsonObject.values.flatMap { item -> item.jsonArray.map { it.jsonPrimitive.content } }
        assertFalse(key in carried, "a migration bundle carries only the carried items' keys")
        assertTrue(key in list("sealedAtRest"), "its record is sealed at rest")
        assertFalse(key in list("deviceTier"), "it is in no tier readable while the app is locked")
    }

    // @verifies REQ-SW03-73#a
    @Test
    fun aRecordThatOpensUnderNoKeyIsReplaced() {
        val host = InMemoryKeyValueStore()
        val secrets = InMemorySecretKeyStore()
        val sealing = EncryptedKeyValueStore(host, secrets, setOf(key))
        sealing.putString(key, "00".repeat(60))
        val signed = InstallationProtocolSigner(sealing, sealing).sign(message)
        assertNotEquals("00".repeat(60), sealing.getString(key))
        assertEquals(signed.publicKeyFingerprint, run(host, secrets).sign(message).publicKeyFingerprint)
    }
}
