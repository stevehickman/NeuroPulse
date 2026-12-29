package life.neurone.app

import android.content.Context
import android.security.keystore.KeyGenParameterSpec
import android.security.keystore.KeyProperties
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.common.SecretKeyUnavailableException
import java.security.KeyStore
import javax.crypto.Cipher
import javax.crypto.KeyGenerator
import javax.crypto.SecretKey
import javax.crypto.spec.GCMParameterSpec

/**
 * The data key that protects the app's UHDR-class state (SWR-MG-06), kept with the Android Keystore. The data key itself is
 * 32 random bytes the shared code makes; the Keystore holds a non-exportable AES key that wraps it, and only the wrapped
 * bytes are written to app storage. [destroy] deletes the wrapping key from the Keystore, so the wrapped bytes that remain
 * on the flash open under nothing, which is what makes the data unreadable (and not merely the file deleted).
 */
class AndroidSecretKeyStore(
    context: Context,
    /** The Keystore alias of the wrapping key and the preferences file of the wrapped key: [DATA] for the data key, [OWNER] for the warranty owner's. */
    private val names: Names = DATA,
) : SecretKeyStore {
    /** Where one key is kept. Two keys never share a name, so destroying one leaves the other (`OI-PRIV-63`). */
    class Names(val alias: String, val prefs: String)

    private val prefs = context.getSharedPreferences(names.prefs, Context.MODE_PRIVATE)

    private fun keystore(): KeyStore = KeyStore.getInstance(PROVIDER).apply { load(null) }

    private fun wrappingKey(create: Boolean): SecretKey? {
        (keystore().getKey(names.alias, null) as? SecretKey)?.let { return it }
        if (!create) return null
        val generator = KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, PROVIDER)
        generator.init(
            KeyGenParameterSpec.Builder(names.alias, KeyProperties.PURPOSE_ENCRYPT or KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
                .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                .setKeySize(256)
                .build(),
        )
        return generator.generateKey()
    }

    override fun load(): ByteArray? {
        val wrapped = prefs.getString(WRAPPED, null) ?: return null
        return try {
            val key = wrappingKey(create = false) ?: return null
            val bytes = wrapped.chunked(2).map { it.toInt(16).toByte() }.toByteArray()
            val cipher = Cipher.getInstance(TRANSFORM)
            cipher.init(Cipher.DECRYPT_MODE, key, GCMParameterSpec(TAG_BITS, bytes.copyOfRange(0, IV_BYTES)))
            cipher.doFinal(bytes, IV_BYTES, bytes.size - IV_BYTES)
        } catch (ex: javax.crypto.AEADBadTagException) {
            // The wrapped bytes do not open under the Keystore's key: it is a different key, so this one is gone.
            null
        } catch (ex: java.security.GeneralSecurityException) {
            // The Keystore could not be used (not the same as the key being gone): never answer "no key" (OI-DESKTOP-01, item 3).
            throw SecretKeyUnavailableException("the Android Keystore could not open the data key", ex)
        } catch (ex: java.io.IOException) {
            throw SecretKeyUnavailableException("the Android Keystore could not be loaded", ex)
        }
    }

    override fun store(key: ByteArray) {
        val cipher = Cipher.getInstance(TRANSFORM)
        cipher.init(Cipher.ENCRYPT_MODE, wrappingKey(create = true))
        val wrapped = cipher.iv + cipher.doFinal(key)
        check(prefs.edit().putString(WRAPPED, wrapped.joinToString("") { "%02x".format(it) }).commit()) { "could not keep the wrapped key" }
    }

    override fun destroy() {
        // The Keystore entry first: with it gone the wrapped bytes open under nothing, whatever becomes of the preferences file.
        try {
            val ks = keystore()
            if (ks.containsAlias(names.alias)) ks.deleteEntry(names.alias)
        } finally {
            // Also when the Keystore keeps it: these stay in memory while the erase overwrites their file, so the fresh run would seal what is
            // saved from now on under a key that ends with the process.
            prefs.edit().remove(WRAPPED).commit()
        }
    }

    companion object {
        /** The data key that seals the app's UHDR-class state (SWR-MG-06). */
        val DATA = Names(alias = "np-data-key-wrap", prefs = "np-data-key")

        /**
         * The warranty owner's key (`REQ-SHDR-10` (e)): a user's clear destroys [DATA] and leaves this; an erase destroys both. The clear also
         * overwrites the app's files, and the core knows the one of this key by its name (`OWNER_KEY_FILE_PREFIX`), to leave it.
         */
        val OWNER = Names(alias = "np-owner-key-wrap", prefs = "np-owner-key")

        private const val PROVIDER = "AndroidKeyStore"
        private const val WRAPPED = "wrapped"
        private const val TRANSFORM = "AES/GCM/NoPadding"
        private const val IV_BYTES = 12
        private const val TAG_BITS = 128
    }
}
