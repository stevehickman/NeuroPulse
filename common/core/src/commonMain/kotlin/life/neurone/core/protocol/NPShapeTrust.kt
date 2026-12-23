package life.neurone.core.protocol

import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.booleanOrNull
import kotlinx.serialization.json.buildJsonArray
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.KeyValueStore
import life.neurone.core.data.RandomSource
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.data.hexToBytes
import life.neurone.core.data.toHex
import life.neurone.core.npps.NppsCore
import life.neurone.core.npps.toNppsCoreJson

/**
 * The person's own creator key and the keys they trust (`OI-AUDIOHW-19` (f), (p) to (r), `REQ-NPPS-37`).
 *
 * Both live in the person's own store, the one the protocol library uses, so they are in no tier that is not the person's: the
 * store is sealed under the person's key, a person's move carries them with their protocols, and a clear or an erase destroys
 * them with the rest (`REQ-SHDR-10`; the creator key is never held by NeurOne, and it is not the warranty owner's). The core does
 * every check and every signature (`CLAUDE.md` §22); this class keeps two values and moves bytes.
 *
 * * The **creator seed** is 32 random bytes, made on first use, and is handed to the core as a secret beside the request, never
 *   inside it. Nothing here reads it back to a screen: a screen is shown the public key and its fingerprint.
 * * The **trusted keys** are the public keys the person added on purpose, each with the name the person gave it. A shape signed
 *   by one shows that name; any other signed shape is "unverified", with the key's fingerprint.
 */
class NPShapeTrust(
    private val kv: KeyValueStore,
    private val random: RandomSource = SystemRandomSource,
) {
    /** A key the person trusts, and the name they gave it. */
    data class TrustedKey(val publicKey: String, val name: String)

    /** What importing a shape would do, as the core answers (`shapeImportCheck`). */
    data class ImportCheck(
        val accepted: Boolean,
        /** `unsigned`, `bad_signature` or `unrenderable` when refused. */
        val reason: String?,
        val hash: String?,
        val creatorKey: String?,
        val fingerprint: String?,
        /** `trusted` or `unverified` when accepted. */
        val trust: String?,
        val trustedName: String?,
        /** The shape names a trusted colleague but is signed by another key. */
        val keyChanged: Boolean,
    ) {
        enum class Refusal { UNSIGNED, BAD_SIGNATURE, UNRENDERABLE }

        /** Why it was refused, as a value a screen can choose a message by; null when accepted. */
        val refusal: Refusal?
            get() = if (accepted) null else when (reason) {
                "unsigned" -> Refusal.UNSIGNED
                "bad_signature" -> Refusal.BAD_SIGNATURE
                else -> Refusal.UNRENDERABLE
            }

        /** The creator's key is on the person's own list. */
        val isTrusted: Boolean get() = accepted && trust == "trusted"
    }

    /** The creator's public key and its fingerprint (eight groups of four hex digits). Makes the key on first use. */
    fun creatorIdentity(): Pair<String, String> {
        val seed = seedBytes()
        val answer = try {
            NppsCore.migrationSecret(buildJsonObject { put("op", "shapePublicKey"); put("seed", NppsCore.secretRef(0)) }, listOf(seed))
        } finally {
            seed.fill(0)
        }
        try {
            val a = answer.answer
            return a["publicKey"]!!.jsonPrimitive.content to a["fingerprint"]!!.jsonPrimitive.content
        } finally {
            answer.clear()
        }
    }

    /** [shape] with this person's key and a signature over its content hash. Signing again replaces an earlier signature. */
    fun sign(shape: NPPulseShapeDefinition): NPPulseShapeDefinition {
        val seed = seedBytes()
        val answer = try {
            NppsCore.migrationSecret(
                buildJsonObject {
                    put("op", "shapeSign")
                    put("seed", NppsCore.secretRef(0))
                    put("shape", shape.toNppsCoreJson())
                },
                listOf(seed),
            )
        } finally {
            seed.fill(0)
        }
        try {
            val s = answer.answer["shape"]!!.jsonObject
            return shape.copy(creatorKey = s["creatorKey"]!!.jsonPrimitive.content, signature = s["signature"]!!.jsonPrimitive.content)
        } finally {
            answer.clear()
        }
    }

    /** What the core says of a shape arriving from outside, against the keys this person trusts. */
    fun importCheck(shape: NPPulseShapeDefinition): ImportCheck {
        val a = NppsCore.migration(buildJsonObject {
            put("op", "shapeImportCheck")
            put("shape", shape.toNppsCoreJson())
            put("trustedKeys", trustedJson())
        })
        fun s(k: String) = (a[k] as? JsonPrimitive)?.takeIf { it.isString }?.content
        return ImportCheck(
            accepted = a["accepted"]!!.jsonPrimitive.booleanOrNull == true,
            reason = s("reason"), hash = s("hash"), creatorKey = s("creatorKey"), fingerprint = s("fingerprint"),
            trust = s("trust"), trustedName = s("trustedName"),
            keyChanged = (a["keyChanged"] as? JsonPrimitive)?.booleanOrNull == true,
        )
    }

    /** The fingerprint a person reads out or compares for a public key (hex). */
    fun fingerprint(publicKey: String): String =
        NppsCore.migration(buildJsonObject { put("op", "shapeFingerprint"); put("publicKey", publicKey) })["fingerprint"]!!.jsonPrimitive.content

    val trustedKeys: List<TrustedKey>
        get() = runCatching {
            Json.parseToJsonElement(kv.getString(TRUSTED_KEYS_KEY) ?: return emptyList()).jsonArray.map {
                val o = it.jsonObject
                TrustedKey(o["publicKey"]!!.jsonPrimitive.content, o["name"]!!.jsonPrimitive.content)
            }
        }.getOrDefault(emptyList())

    /**
     * Add a key the person chose to trust, under a name. A key that is not a 32-byte public key in hex, or an empty name, is
     * refused (false); trusting a key already listed renames it. Nothing is saved on a refusal.
     */
    fun trust(publicKey: String, name: String): Boolean {
        val key = publicKey.trim().lowercase()
        val label = name.trim()
        if (label.isEmpty() || key.length != KEY_HEX_LENGTH || !key.all { it in "0123456789abcdef" }) return false
        save(trustedKeys.filterNot { it.publicKey == key } + TrustedKey(key, label))
        return true
    }

    /** Stop trusting a key. Shapes already imported stay as they are: trust is shown when a shape arrives, never rewrites one. */
    fun untrust(publicKey: String) = save(trustedKeys.filterNot { it.publicKey == publicKey.trim().lowercase() })

    private fun save(keys: List<TrustedKey>) {
        kv.putString(TRUSTED_KEYS_KEY, buildJsonArray {
            keys.forEach { add(buildJsonObject { put("publicKey", it.publicKey); put("name", it.name) }) }
        }.toString())
    }

    private fun trustedJson(): JsonArray = buildJsonArray {
        trustedKeys.forEach { add(buildJsonObject { put("publicKey", it.publicKey); put("name", it.name) }) }
    }

    /** The seed, a fresh copy the caller hands to the core and which the core's answer overwrites; made and kept on first use. */
    private fun seedBytes(): ByteArray {
        val kept = kv.getString(CREATOR_SEED_KEY)?.takeIf { it.length == SEED_HEX_LENGTH }
        if (kept != null) return kept.hexToBytes()
        val fresh = random.nextBytes(SEED_HEX_LENGTH / 2)
        kv.putString(CREATOR_SEED_KEY, fresh.toHex())
        return fresh
    }

    companion object {
        /** The person's creator seed, hex. Sealed with the rest of the person's store; destroyed by a clear and an erase. */
        const val CREATOR_SEED_KEY = "np.shapes.creator-seed"
        const val TRUSTED_KEYS_KEY = "np.shapes.trusted-keys"
        private const val SEED_HEX_LENGTH = 64
        private const val KEY_HEX_LENGTH = 64
    }
}
