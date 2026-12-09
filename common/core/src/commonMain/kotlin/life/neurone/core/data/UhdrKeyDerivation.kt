package life.neurone.core.data

import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.npps.NppsCore

// UHDR key derivation — platform-independent core of the UHDRKeyManager of the retired SwiftUI app.
// Parameters are locked per NP-FW-EMMC-001 Rev A §6 / RFC 9106 and must match
// the retired SwiftUI app and the hub firmware exactly:
// Argon2id, m=65536 KiB, t=4, p=1, 64-byte output → K1+K2 for AES-256-XTS.
//
// The Argon2 primitive is the shared Rust core's (`bundle_key.rs`, `derive_uhdr_key`, the same `argon2` crate that makes the
// bundle key), so no platform carries an Argon2 library of its own. The derived key is memory-only: never persisted to any
// KeyValueStore, Keystore, or file, and never transmitted. NeurOne never holds the key (CLAUDE.md §5.1).

/** Memory-only key material. Zero after use via [destroy]. */
class UhdrKey(bytes: ByteArray) {
    init {
        require(bytes.size == UhdrKeyDerivation.OUTPUT_LENGTH) {
            "UHDR key must be ${UhdrKeyDerivation.OUTPUT_LENGTH} bytes"
        }
    }

    private val material = bytes.copyOf()
    private var destroyed = false

    /** First 32 bytes — AES-256-XTS K1. */
    val k1: ByteArray get() = checkAlive().copyOfRange(0, 32)

    /** Last 32 bytes — AES-256-XTS K2. */
    val k2: ByteArray get() = checkAlive().copyOfRange(32, 64)

    private fun checkAlive(): ByteArray {
        check(!destroyed) { "UhdrKey has been destroyed" }
        return material
    }

    /** Best-effort zeroization (parallel of the bzero-in-deinit in the retired SwiftUI app). */
    fun destroy() {
        material.fill(0)
        destroyed = true
    }
}

object UhdrKeyDerivation {
    // Locked parameters — RFC 9106 / NP-FW-EMMC-001 §6. Do not change without
    // a firmware-coordinated migration; existing UHDR partitions would become
    // undecryptable.
    const val MEMORY_KIB = 65_536
    const val ITERATIONS = 4
    const val PARALLELISM = 1
    const val OUTPUT_LENGTH = 64
    const val SALT_LENGTH = 32

    /**
     * Derive the UHDR key from the credential-protected seed and the
     * device-bound salt. The result is memory-only.
     */
    fun deriveKey(credentialSeed: ByteArray, salt: ByteArray): UhdrKey {
        require(salt.size == SALT_LENGTH) { "Salt must be $SALT_LENGTH bytes" }
        require(credentialSeed.isNotEmpty()) { "Credential seed must not be empty" }
        // The seed goes in beside the request and the key comes back beside the answer, both as bytes (SWR-MG-32): this
        // key is the one the device's storage is opened with, so the host must hold it, and it holds it only as bytes.
        val r = NppsCore.migrationSecret(
            buildJsonObject {
                put("op", "deriveUhdrKey")
                put("seed", NppsCore.secretRef(0))
                put("salt", salt.toHex())
            },
            listOf(credentialSeed),
        )
        try {
            require(r.answer["ok"]!!.jsonPrimitive.boolean) { "UHDR key derivation failed: ${r.answer["reason"]?.jsonPrimitive?.content}" }
            return UhdrKey(NppsCore.secretAt(r, "key") ?: error("the core answered ok with no key"))
        } finally {
            r.clear()
        }
    }
}
