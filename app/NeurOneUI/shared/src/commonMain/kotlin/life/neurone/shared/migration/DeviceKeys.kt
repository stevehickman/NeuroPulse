package life.neurone.shared.migration

import life.neurone.core.common.ClearRecord
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.ProtectedStorage
import life.neurone.core.common.SecretKeyStore
import life.neurone.shared.PlatformServices

/** Every key the app keeps on this device, for an erase, which leaves none (`SWR-MG-17`). Null is a key store the host has not, or cannot reach now. */
class DeviceKeys(
    /** The host's raw store. What is sealed in it tells of a key whose store cannot be reached. */
    private val raw: KeyValueStore,
    private val data: SecretKeyStore?,
    /** The presence gate's key, when the host has one: an erase removes it with the data key it guarded (`OI-PRES-10`, issue 935). */
    private val gated: GatedSecretKeyStore? = null,
    /** The warranty owner's key: a user's clear leaves it, an erase removes it (`OI-PRIV-63`). */
    private val owner: SecretKeyStore? = null,
) {
    constructor(platform: PlatformServices) : this(platform.keyValueStore, platform.secretKeyStore, platform.gatedKeyStore, platform.ownerKeyStore)

    /**
     * Destroys each of them, whatever becomes of the others, and answers whether one may be left. For a store that cannot be reached that is so
     * when an earlier try had to leave a key ([leftBefore], or the record of it says so), or when something is sealed under this one and no
     * earlier try has destroyed it.
     */
    fun destroy(leftBefore: Boolean): Boolean {
        val earlier = ClearRecord.begun(raw)
        fun mayBeLeft(names: Set<String>) =
            leftBefore || earlier?.keyKept == true || (earlier?.keyDestroyed != true && ProtectedStorage.holdsSealedValue(raw, names))
        val left = listOf(
            data?.keepsItsKey() ?: mayBeLeft(EncryptedKeyValueStore.uhdrKeys()),
            owner?.keepsItsKey() ?: mayBeLeft(EncryptedKeyValueStore.warrantyOwnerKeys()),
            gated?.keepsItsKey() ?: false,
        )
        return left.any { it }
    }

    /** Asks it to destroy its key. */
    private fun SecretKeyStore.keepsItsKey() = runCatching { destroy() }.isFailure
}
