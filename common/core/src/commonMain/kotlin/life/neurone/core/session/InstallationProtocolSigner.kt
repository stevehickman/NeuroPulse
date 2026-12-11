package life.neurone.core.session

import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.common.SecretWrapper
import life.neurone.core.platform.secureRandomBytes

/**
 * Signs the hub descriptor with this app installation's own Ed25519 key, made once and kept on the device (`NP-FW-HUB-001` §7.3
 * item 1, the principal, 2026-12-09; `OI-UI-KMP-07`, `REQ-SW03-73`). Its public half is what a helmet will be given at pairing
 * (`OI-FWHUB-49` (b), not built), so the key has to be the same one in every later run.
 *
 * - **Kept wrapped, never in the clear.** The seed is drawn once, wrapped by the core under the data key of the store's tier
 *   ([SecretWrapper], crossing the core's boundary as bytes, `SWR-MG-32`), and the wrapped record is stored under [KEY], a
 *   per-install key that the store seals at rest again. The data key lives in the host's keystore, so the seed is as safe as the
 *   install's sealed state, and destroying that key (the clear after a move, the erase) destroys the seed: the next signature makes
 *   a new one, which a helmet would have to be paired with again.
 * - **Never carried.** [KEY] is in `perInstall` of `common/npps/migration-keys.json`, so no migration bundle or backup holds it and a
 *   new device makes its own key (the private half never leaves the device it was made on).
 * - **Never replaced by a run that cannot read it.** While the person's presence is not established ([readable] false), or the
 *   keystore cannot be asked, the kept record is left untouched and the signature is made by [fallback], a key drawn for this run
 *   and never kept, which no helmet can have been given, so the protocol fails closed at the helmet once pairing exists (the user,
 *   2026-12-11). Only a record that is absent, or that opens under no key the store holds (the key it was wrapped under is gone), is
 *   replaced by a new one.
 *
 * Called by the upload, one signature at a time.
 */
class InstallationProtocolSigner(
    /** The protected store the app reads and writes through; [KEY] is one of its sealed keys. */
    private val store: KeyValueStore,
    /** The sealing store of [KEY]'s tier: the seed is wrapped under its data key. */
    private val wrapper: SecretWrapper,
    /** Whether the store's sealed values can be read now: false while the presence gate is locked. */
    private val readable: () -> Boolean = { true },
    /** The signer of a signature the installation's key cannot make. */
    private val fallback: ProtocolSigner = Ed25519ProtocolSigner(),
    private val randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
) : ProtocolSigner {

    override fun sign(message: ByteArray): SignatureResult {
        val seed = installationSeed() ?: return fallback.sign(message)
        try {
            return Ed25519Seed.sign(seed, message)
        } finally {
            seed.fill(0)
        }
    }

    /** The kept seed, made if there is none; null when this run cannot read or keep it. A fresh array the caller clears. */
    private fun installationSeed(): ByteArray? {
        if (!readable()) return null
        return try {
            store.getString(KEY)?.let { wrapper.unwrapSecret(WRAP_NAME, it) } ?: make()
        } catch (ignored: SecretKeyUnavailableException) {
            null
        }
    }

    /**
     * A new seed, kept wrapped. Nothing is stored unless the wrap succeeded. The record is read again once the wrap has loaded the data
     * key: a store reads a value as absent while its keystore cannot be asked, so a record that a read missed a moment earlier is used,
     * never written over.
     */
    private fun make(): ByteArray {
        val seed = randomBytes(Ed25519Seed.BYTES)
        require(seed.size == Ed25519Seed.BYTES) { "The random source gave ${seed.size} bytes, not ${Ed25519Seed.BYTES}" }
        try {
            val wrapped = wrapper.wrapSecret(WRAP_NAME, seed)
            store.getString(KEY)?.let { existing -> wrapper.unwrapSecret(WRAP_NAME, existing) }?.let { kept ->
                seed.fill(0)
                return kept
            }
            store.putString(KEY, wrapped)
        } catch (e: Throwable) {
            seed.fill(0)
            throw e
        }
        return seed
    }

    companion object {
        /** Where the wrapped seed is kept: a per-install key, sealed at rest, never carried by a migration (`migration-keys.json`). */
        const val KEY = "np.protocol.signing-key"

        /**
         * The name the seed is wrapped under, the associated data of the wrap. It is not [KEY], so the wrapped record can never be opened
         * as a stored value of that name, whose answer would be the seed as text.
         */
        internal const val WRAP_NAME = "np.protocol.signing-key#seed"
    }
}
