package life.neurone.core.session

import life.neurone.core.platform.Digests
import life.neurone.core.platform.Ed25519
import life.neurone.core.platform.secureRandomBytes
import life.neurone.core.platform.toHex

/**
 * Signs the hub descriptor with a key drawn at random once per process and never kept: the signer of a run that cannot keep the
 * installation's key ([InstallationProtocolSigner]), which is the browser's every run (it has no keystore) and a run whose keystore
 * cannot be used. No helmet can have been given this key at pairing, so a helmet that verifies against its paired apps' keys
 * (`NP-FW-HUB-001` §7.3) refuses what it signs. The arithmetic is the Rust core's ([Ed25519]); the signature covers the SHA-256
 * of the descriptor's signed region (`HubDescriptorCompiler.signedMessage`, §4.1).
 */
class Ed25519ProtocolSigner(
    private val randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
) : ProtocolSigner {

    private val seed: ByteArray by lazy { randomBytes(Ed25519Seed.BYTES) }

    override fun sign(message: ByteArray): SignatureResult = Ed25519Seed.sign(seed, message)
}

/** Signing with an Ed25519 seed, shared by the two signers. */
internal object Ed25519Seed {
    /** The private key of RFC 8032 §5.1.5 is 32 bytes. */
    const val BYTES = 32

    /**
     * The signature over [message] and the key's fingerprint: the first 8 bytes of SHA-256 over the key's SubjectPublicKeyInfo
     * (RFC 8410 §4), the form the JDK signers that came before computed, so one key fingerprints identically everywhere.
     */
    fun sign(seed: ByteArray, message: ByteArray): SignatureResult = SignatureResult(
        signature = Ed25519.sign(seed, message),
        publicKeyFingerprint = Digests.sha256(Ed25519.spki(Ed25519.publicKey(seed))).copyOf(8).toHex(),
    )
}
