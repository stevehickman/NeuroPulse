package life.neurone.shared

import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyStore

/**
 * The host's store, and its keystores ([keys]), as one run of the app uses them until the data on this device is cleared or erased ([shut]).
 *
 * The app goes on while its files are overwritten, and it still holds the data in memory: the next save, or what is in flight (a sign-in
 * being renewed, a backup being made), would put some of it back, and into a file that is being overwritten (SWR-MG-06). Shut, the run
 * changes nothing in the store any more, which is the clear's and after it the next run's.
 *
 * Nor does it make a key. A value is sealed before it is written, so a save would make one in place of the key that was destroyed. Android
 * keeps it in a file, which the overwrite then takes, while the process goes on answering with it: the fresh run would seal all it keeps
 * under a key that is gone when the app ends.
 */
internal class RunStore(private val host: KeyValueStore) : KeyValueStore by host {
    private var isShut = false

    fun shut() { isShut = true }

    override fun putString(key: String, value: String) { if (!isShut) host.putString(key, value) }
    override fun putInt(key: String, value: Int) { if (!isShut) host.putInt(key, value) }
    override fun putBoolean(key: String, value: Boolean) { if (!isShut) host.putBoolean(key, value) }
    override fun remove(key: String) { if (!isShut) host.remove(key) }

    fun keys(of: SecretKeyStore): SecretKeyStore = object : SecretKeyStore by of {
        override fun store(key: ByteArray) { if (!isShut) of.store(key) }
    }

    fun keys(of: GatedSecretKeyStore): GatedSecretKeyStore = object : GatedSecretKeyStore by of {
        override fun store(key: ByteArray) { if (!isShut) of.store(key) }
    }
}
