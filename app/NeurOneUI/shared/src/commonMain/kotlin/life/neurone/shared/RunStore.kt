package life.neurone.shared

import life.neurone.core.common.KeyValueStore

/**
 * The host's store as one run of the app uses it, until the run is over ([shut]).
 *
 * A run whose data was cleared still holds it in memory, and what it has in flight (a sign-in being renewed, a backup being made) would put
 * some of it back (SWR-MG-06). Shut, it changes nothing in the store any more, which by then is the next run's.
 */
internal class RunStore(private val host: KeyValueStore) : KeyValueStore by host {
    private var isShut = false

    fun shut() { isShut = true }

    override fun putString(key: String, value: String) { if (!isShut) host.putString(key, value) }
    override fun putInt(key: String, value: Int) { if (!isShut) host.putInt(key, value) }
    override fun putBoolean(key: String, value: Boolean) { if (!isShut) host.putBoolean(key, value) }
    override fun remove(key: String) { if (!isShut) host.remove(key) }
}
