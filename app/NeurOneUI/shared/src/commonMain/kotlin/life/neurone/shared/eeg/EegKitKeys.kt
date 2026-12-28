package life.neurone.shared.eeg

import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.common.SecretWrapper

/**
 * The key this install made for its EEG kit, and the kit's public key, which together open a session (`REQ-SW03-89`). One kit at a time.
 *
 * - **Kept wrapped, never in the clear**, as `InstallationProtocolSigner` keeps its seed: wrapped by the core under the data key of the
 *   store's tier, and stored under [KEY], which the store seals again. Destroying that data key (a clear, an erase) destroys it.
 * - **On a run whose storage is not sealed** ([wrapper] null: the browser, a host with no usable keystore) it is held in memory until
 *   the app closes, and nothing is written: the person pairs again.
 * - **Never carried** to another device: [KEY] is in `perInstall` of `common/npps/migration-keys.json`.
 * - **Never sent**: it goes only to the shared core, as bytes.
 */
class EegKitKeys(
    private val store: KeyValueStore,
    private val wrapper: SecretWrapper?,
    /** Whether the store's sealed values can be read now: false while the presence gate is locked. */
    private val readable: () -> Boolean = { true },
) {
    /** A paired kit. [secret] is the caller's own copy; [clear] fills it with zeros. */
    class Kit(val secret: ByteArray, val hub: String) {
        fun clear() = secret.fill(0)
        override fun toString() = "Kit(<redacted>)"
    }

    private var held: Kit? = null

    /** Whether there is a kit to start a session with: false while locked. */
    val paired: Boolean get() = load()?.also { it.clear() } != null

    /** The paired kit, or null: none, not readable now, or its key opens under no key this store holds. */
    fun load(): Kit? {
        if (!readable()) return null
        val wrapper = wrapper ?: return held?.let { Kit(it.secret.copyOf(), it.hub) }
        val (hub, wrapped) = store.getString(KEY)?.split(' ', limit = 2)?.takeIf { it.size == 2 } ?: return null
        return try {
            wrapper.unwrapSecret(WRAP_NAME, wrapped)?.let { Kit(it, hub) }
        } catch (ignored: SecretKeyUnavailableException) {
            null
        }
    }

    /** Keep [secret] and [hub] in place of the kit before. False when this run cannot keep it, and then the kit before is as it was. */
    fun save(secret: ByteArray, hub: String): Boolean {
        if (!readable()) return false
        if (wrapper == null) {
            held?.clear()
            held = Kit(secret.copyOf(), hub)
            return true
        }
        return try {
            store.putString(KEY, hub + " " + wrapper.wrapSecret(WRAP_NAME, secret))
            true
        } catch (ignored: SecretKeyUnavailableException) {
            false
        }
    }

    /**
     * The kit stopped because a protection resistor may be shorted, and the net has not passed a check on the bench since
     * (`REQ-SW03-88` (i)). Kept in the store as well, so closing the app does not clear it, and not cleared by [forget]: the net is the same one.
     */
    var netHeld: Boolean = false
        get() = field || (readable() && store.getBoolean(NET_HELD))
        set(held) {
            field = held
            if (held) store.putBoolean(NET_HELD, true) else store.remove(NET_HELD)
        }

    fun forget() {
        held?.clear()
        held = null
        if (wrapper != null) store.remove(KEY)
    }

    companion object {
        const val KEY = "np.eeg-kit.link-key"
        const val NET_HELD = "np.eeg-kit.net-held"

        /** Not [KEY], so the wrapped key can never be opened as a stored value of that name, whose answer would be the key as text. */
        internal const val WRAP_NAME = "np.eeg-kit.link-key#x25519"
    }
}
