package life.neurone.core.common

import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.npps.NppsCore

/**
 * What a clear or an erase of this device wrote in the host's own store about itself, for what must know before any flow runs
 * (`SWR-MG-08`, `SWR-MG-06`). The core writes both records and says here what they hold. They are in the clear, and say nothing of a person.
 */
data class ClearRecord(
    val isErase: Boolean,
    /** The data key is gone, while the clear is not finished. */
    val keyDestroyed: Boolean,
    /** An erase went on past a key the platform's key store would not give up. */
    val keyKept: Boolean,
    /** The helmet is still to be removed from the operating system's Bluetooth list, by the person. */
    val removeOsBond: Boolean,
) {
    companion object {
        /** The clear that has begun on this device and is to be finished before the store is used for anything else, or null. */
        fun begun(host: KeyValueStore): ClearRecord? = read(host, EncryptedKeyValueStore.clearProgressKey())

        /** The clear that this device has finished and whose notice nobody has read yet, or null. An earlier version's says nothing. */
        fun finished(host: KeyValueStore): ClearRecord? = read(host, EncryptedKeyValueStore.clearedMarkerKey(), unlessUnnamed = true)

        /** The person has read what a finished clear had to say. That a key was left stays written until it is gone ([leftAKey]). */
        fun wasRead(host: KeyValueStore) = keepOfTheMarker(host, "onceRead")

        /** Whether an erase of this device had to leave a key that nobody has removed since. */
        fun leftAKey(host: KeyValueStore): Boolean = read(host, EncryptedKeyValueStore.clearedMarkerKey())?.keyKept == true

        /** That key has been removed. */
        fun keyIsGone(host: KeyValueStore) = keepOfTheMarker(host, "onceKeyIsGone")

        private fun keepOfTheMarker(host: KeyValueStore, what: String) {
            val key = EncryptedKeyValueStore.clearedMarkerKey()
            val left = asked(host, key)[what]!!.jsonPrimitive.content
            if (left.isEmpty()) host.remove(key) else host.putString(key, left)
        }

        private fun asked(host: KeyValueStore, key: String): JsonObject =
            NppsCore.migration(buildJsonObject { put("op", "clearRecord"); put("text", host.getString(key) ?: "") })

        private fun read(host: KeyValueStore, key: String, unlessUnnamed: Boolean = false): ClearRecord? {
            val said = asked(host, key)
            fun says(what: String) = said[what]!!.jsonPrimitive.boolean
            val kind = said["kind"]!!.jsonPrimitive.contentOrNull
            if (!says("begun") || (unlessUnnamed && kind == null)) return null
            return ClearRecord(kind == "erase", says("keyDestroyed"), says("keyKept"), says("removeOsBond"))
        }
    }
}
