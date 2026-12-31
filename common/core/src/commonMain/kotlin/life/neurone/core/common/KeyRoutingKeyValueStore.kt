package life.neurone.core.common

/**
 * Sends each of [routedKeys] to [routed] and every other key to [default]. [ProtectedStorage.withOwnerTier] uses it to keep the warranty
 * owner's keys under the owner's own key and out of the user tiers (`REQ-SHDR-10` (e), `OI-PRIV-63`): neither store sees the other's keys.
 */
class KeyRoutingKeyValueStore(
    private val default: KeyValueStore,
    private val routed: KeyValueStore,
    private val routedKeys: Set<String>,
) : KeyValueStore {
    private fun of(key: String): KeyValueStore = if (key in routedKeys) routed else default

    override fun getString(key: String): String? = of(key).getString(key)
    override fun putString(key: String, value: String) = of(key).putString(key, value)
    override fun getInt(key: String, default: Int): Int = of(key).getInt(key, default)
    override fun putInt(key: String, value: Int) = of(key).putInt(key, value)
    override fun getBoolean(key: String, default: Boolean): Boolean = of(key).getBoolean(key, default)
    override fun putBoolean(key: String, value: Boolean) = of(key).putBoolean(key, value)
    override fun remove(key: String) = of(key).remove(key)
    override fun sync() { default.sync(); routed.sync() }
}
