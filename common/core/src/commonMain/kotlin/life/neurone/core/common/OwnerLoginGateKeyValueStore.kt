package life.neurone.core.common

/**
 * The warranty owner's records open only when the owner has logged in to the app (`REQ-SHDR-10` (i); the principal, 2026-12-01,
 * `OI-PRIV-63`). One login opens every role its person holds (`REQ-SHDR-10` (j)), so a person who is both the owner and a user logs in
 * once. **Until the app has a login per person and role (`OI-PRIV-89`), the owner's login is the device's presence gate** ([lock]): the
 * unlock that opens the user's data opens the owner's records too.
 *
 * While [lock] is locked, every read answers absent (a default for a number or a flag), never the value, and a write is refused with
 * [SecretKeyUnavailableException], as a store over a key it cannot ask for refuses one, so nothing is replaced. A removal is allowed: it
 * reads nothing and discloses nothing, as the user tier's removal (`TieredKeyValueStore.remove`).
 *
 * **The SHDR upload is outside it** (`REQ-SHDR-10` (l)): if the owner consented in the past, the helmet's record uploads on connection with
 * the owner absent, so the upload pipeline reads through [ProtectedStorage.fleetUploadStore], which this store does not wrap.
 *
 * This is access control in the app over a key the device releases ([ProtectedStorage.withOwnerTier] seals under the owner's own key, which
 * a user's clear leaves, `REQ-SHDR-10` (e)). A key bound to the owner's own credential comes with the owner's login (`OI-PRIV-89`).
 */
class OwnerLoginGateKeyValueStore(
    private val inner: KeyValueStore,
    private val lock: PresenceLock,
) : KeyValueStore {
    private val open: Boolean get() = lock.isUnlocked

    private fun refuse(): Nothing = throw SecretKeyUnavailableException("the warranty owner has not logged in")

    override fun getString(key: String): String? = if (open) inner.getString(key) else null
    override fun putString(key: String, value: String) = if (open) inner.putString(key, value) else refuse()
    override fun getInt(key: String, default: Int): Int = if (open) inner.getInt(key, default) else default
    override fun putInt(key: String, value: Int) = if (open) inner.putInt(key, value) else refuse()
    override fun getBoolean(key: String, default: Boolean): Boolean = if (open) inner.getBoolean(key, default) else default
    override fun putBoolean(key: String, value: Boolean) = if (open) inner.putBoolean(key, value) else refuse()
    override fun remove(key: String) = inner.remove(key)
    override fun sync() = inner.sync()
}
