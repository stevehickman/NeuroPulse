package life.neurone.core.npps

import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.long
import kotlinx.serialization.json.put
import kotlinx.serialization.json.putJsonObject
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.test.assertFalse
import kotlin.test.assertTrue

/**
 * A key crosses the JNI boundary as bytes beside the request, or not at all (SWR-MG-32). The Rust tests hold the rules
 * (`common/npps-core/tests/secret_boundary.rs`); these hold the JVM's marshalling: the framing in both directions, a
 * refusal as an exception, and a kept key used by its handle.
 */
class NppsMigrationSecretTests {
    private val key = ByteArray(32) { (it * 7 + 3).toByte() }
    private val keyHex = key.joinToString("") { "%02x".format(it) }
    private val nonce = "a0a1a2a3a4a5a6a7a8a9aaab"

    private fun secret(n: Int): JsonObject = buildJsonObject { put("\$secret", n) }

    private fun seal(key: (kotlinx.serialization.json.JsonObjectBuilder) -> Unit): JsonObject = buildJsonObject {
        put("op", "sealValue"); key(this); put("nonce", nonce); put("name", "np.n"); put("value", "history")
    }

    // @verifies SWR-MG-32#a
    @Test
    fun aKeyBesideTheRequestSealsTheSameBytesEveryTimeAndIsInNoText() {
        val request = seal { it.put("key", secret(0)) }
        assertFalse(request.toString().contains(keyHex.take(16)), "the request names the key and does not hold it")
        val r = NppsCore.migrationSecret(request, listOf(key))
        assertEquals(NppsCore.migrationSecret(request, listOf(key)).answer, r.answer, "the same key seals the same bytes")
        assertTrue(r.secrets.isEmpty())
        assertEquals(keyHex, key.joinToString("") { "%02x".format(it) }, "the caller's array is the caller's: it is not cleared for it")
    }

    // @verifies SWR-MG-32#a
    @Test
    fun aDerivedKeyComesBackAsBytesBesideAnAnswerThatOnlyNamesIt() {
        val seed = ByteArray(32) { 7 }
        val request = buildJsonObject { put("op", "deriveUhdrKey"); put("seed", secret(0)); put("salt", "09".repeat(32)) }
        val r = NppsCore.migrationSecret(request, listOf(seed))
        assertEquals(secret(0), r.answer["key"])
        assertEquals(1, r.secrets.size)
        val again = NppsCore.migrationSecret(request, listOf(seed))
        val derivedHex = r.secrets[0].joinToString("") { "%02x".format(it) }
        assertContentEquals(again.secrets[0], r.secrets[0], "the same seed derives the same key")
        assertFalse(r.answer.toString().contains(derivedHex.take(16)))
        assertFalse(r.toString().contains(derivedHex.take(16)), "nor does the answer print it")
        r.clear()
        assertContentEquals(ByteArray(64), r.secrets[0], "clear() overwrites what was handed back")
    }

    // @verifies SWR-MG-32#a
    @Test
    fun aSecretTheCallWasNotGivenIsRefusedAsAnException() {
        val e = assertFailsWith<IllegalArgumentException> { NppsCore.migrationSecret(seal { it.put("key", secret(3)) }, listOf(key)) }
        assertTrue(e.message!!.contains("was not given"), e.message)
        assertFalse(e.message!!.contains(keyHex.take(16)))
        // The next call is not affected.
        assertEquals(2 * (12 + "history".length + 16), NppsCore.migrationSecret(seal { it.put("key", secret(0)) }, listOf(key)).answer["sealed"]!!.jsonPrimitive.content.length)
    }

    // @verifies SWR-MG-32#b
    @Test
    fun aKeyTheCoreKeepsIsBroughtInOnceUsedByItsHandleAndUnknownOnceReleased() {
        val imported = NppsCore.migrationSecret(buildJsonObject { put("op", "keyImport"); put("purpose", "data"); put("key", secret(0)) }, listOf(key))
        val handle = imported.answer["key"]!!.jsonObject
        assertTrue(handle["\$handle"]!!.jsonPrimitive.long > 0)
        assertTrue(imported.secrets.isEmpty(), "a kept key is not handed back")
        // A handle is not a secret: it goes through the plain entry point.
        val sealed = NppsCore.migration(seal { it.put("key", handle) })
        assertEquals(NppsCore.migrationSecret(seal { it.put("key", secret(0)) }, listOf(key)).answer, sealed, "the handle seals what the bytes seal")
        // Typed: a data key seals no recording.
        val header = NppsCore.migration(buildJsonObject { put("op", "archiveStart"); put("salt", "01".repeat(16)) })["header"]!!
        val wrong = assertFailsWith<IllegalArgumentException> {
            NppsCore.migration(buildJsonObject { put("op", "archiveSealChunk"); put("objectId", "recording:r1"); put("key", handle); put("header", header); put("counter", 0); put("last", true); put("data", "00") })
        }
        assertTrue(wrong.message!!.startsWith("wrong_key_purpose"), wrong.message)
        assertEquals("true", NppsCore.migration(buildJsonObject { put("op", "keyRelease"); put("key", handle) })["released"]!!.jsonPrimitive.content)
        val gone = assertFailsWith<IllegalArgumentException> { NppsCore.migration(seal { it.put("key", handle) }) }
        assertEquals("unknown_key", gone.message)
    }

    // @verifies SWR-MG-32#c
    @Test
    fun aPassphraseBecomesAKeptKeyInOneCallAndTheSecretItStandsForNeverComesBack() {
        val kdf = NppsCore.migration(buildJsonObject { put("op", "bundleKdf"); put("method", "passphrase"); put("salt", "5a".repeat(32)) })["kdf"]!!
        val passphrase = "correct horse battery".encodeToByteArray()
        val r = NppsCore.migrationSecret(
            buildJsonObject { put("op", "deriveBundleKey"); put("passphrase", secret(0)); put("kdf", kdf); put("keep", "bundle") },
            listOf(passphrase),
        )
        assertTrue(r.secrets.isEmpty())
        val handle = r.answer["key"]!!.jsonObject
        // The key the secret stands for, as bytes beside the answer, and used as bytes: the two-step way.
        val twoStep = NppsCore.migrationSecret(buildJsonObject { put("op", "deriveBundleKey"); put("secret", secret(0)); put("kdf", kdf) }, listOf(passphrase)).secrets[0]
        fun sealWith(k: kotlinx.serialization.json.JsonElement, secrets: List<ByteArray>) = NppsCore.migrationSecret(buildJsonObject {
            put("op", "sealBundle"); put("epoch", 1); put("kind", "uhdr"); put("key", k); put("nonce", nonce); putJsonObject("items") {}; put("kdf", kdf)
        }, secrets).answer
        assertEquals(sealWith(secret(0), listOf(twoStep)), sealWith(handle, listOf()), "the same key either way")
        NppsCore.migration(buildJsonObject { put("op", "keyRelease"); put("key", handle) })
    }

    // @verifies SWR-MG-32#h
    @Test
    fun aKeyAndAPassphraseGivenAsTextAreRefusedByNameInEveryBuild() {
        val key = assertFailsWith<IllegalArgumentException> { NppsCore.migration(seal { it.put("key", keyHex) }) }
        assertTrue(key.message!!.startsWith("hex_key_refused"), key.message)
        val seed = assertFailsWith<IllegalArgumentException> {
            NppsCore.migration(buildJsonObject { put("op", "deriveUhdrKey"); put("seed", "07".repeat(32)); put("salt", "09".repeat(32)) })
        }
        assertTrue(seed.message!!.startsWith("hex_key_refused"), seed.message)
        // The passphrase op answers a refusal as an answer, named, and not as "too short".
        val pass = NppsCore.migration(buildJsonObject { put("op", "passphraseSecret"); put("passphrase", "correct horse battery staple") })
        assertTrue(pass["reason"]!!.jsonPrimitive.content.startsWith("hex_key_refused"), pass.toString())
        // The same key as bytes works.
        assertTrue(NppsCore.migrationSecret(seal { it.put("key", secret(0)) }, listOf(this.key)).answer["sealed"]!!.jsonPrimitive.content.isNotEmpty())
    }
}
