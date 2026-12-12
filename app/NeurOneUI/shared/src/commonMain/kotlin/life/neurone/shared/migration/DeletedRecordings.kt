package life.neurone.shared.migration

import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.KeyValueStore

/**
 * The recordings the person deleted on this device that a folder backup may still hold (`REQ-SW03-37` (b); `OI-PRIV-80` (2), the
 * principal, 2026-12-11: a deletion reaches every folder backup the app can open). For each folder, by the id its runs know it by
 * ([life.neurone.shared.MigrationPlace.id]), the names still to be removed there. A folder that cannot be reached when the person
 * deletes, or whose backup is locked under a code or passphrase this phone does not keep, is finished at its next backup or restore
 * from this list; until then every backup and restore leaves the listed recordings out ([WaveformBackup]).
 *
 * It is UHDR, because it names sessions (`CLAUDE.md` §5.1), and is kept in the person's own store with the rest of their state
 * ([KEY] is per install in the core's key map: sealed at rest, never carried, forgotten by a clear or an erase). A folder's entry
 * goes once that folder's backup no longer holds them, and a name goes once this device holds that recording again (the person has
 * it back, so it is no longer deleted).
 */
class DeletedRecordings(private val keys: KeyValueStore) {

    /** Record [names] as deleted, still to be removed from the backup in each of [folders]. Nothing is recorded for an empty list. */
    fun add(folders: Collection<String>, names: Collection<String>) {
        if (folders.isEmpty() || names.isEmpty()) return
        val held = read()
        for (folder in folders) held[folder] = (held[folder].orEmpty() + names).toSortedSet()
        write(held)
    }

    /** Every name still to be removed from some folder backup. */
    fun names(): Set<String> = read().values.flatten().toSet()

    /** The folders whose backup may still hold a recording the person deleted. */
    fun folders(): Set<String> = read().keys

    /** The backup in [folder] no longer holds any of them: its entry goes. */
    fun done(folder: String) {
        val held = read()
        if (held.remove(folder) != null) write(held)
    }

    /** This device holds [names] again, so they are no longer deleted: they go from every folder's entry. */
    fun heldAgain(names: Collection<String>) {
        if (names.isEmpty()) return
        val held = read()
        var changed = false
        for ((folder, listed) in held.entries.toList()) {
            val left = listed - names.toSet()
            if (left.size == listed.size) continue
            changed = true
            if (left.isEmpty()) held.remove(folder) else held[folder] = left.toSortedSet()
        }
        if (changed) write(held)
    }

    /**
     * The record as stored, or nothing. A value that is not this record reads as nothing: it can only be a store whose sealed values no
     * longer open, where the rest of the person's state is unreadable too.
     */
    private fun read(): MutableMap<String, Set<String>> = runCatching {
        val o = Json.parseToJsonElement(keys.getString(KEY) ?: return mutableMapOf()).jsonObject
        if (o["v"]!!.jsonPrimitive.int != VERSION) return mutableMapOf()
        o["folders"]!!.jsonObject.mapValues { (_, v) -> v.jsonArray.map { it.jsonPrimitive.content }.toSet() }.toMutableMap()
    }.getOrElse { mutableMapOf() }

    private fun write(held: Map<String, Set<String>>) {
        if (held.isEmpty()) {
            keys.remove(KEY)
            return
        }
        keys.putString(KEY, buildJsonObject {
            put("v", VERSION)
            put("folders", buildJsonObject { held.toSortedMap().forEach { (f, n) -> put(f, JsonArray(n.sorted().map(::JsonPrimitive))) } })
        }.toString())
    }

    companion object {
        /** Per install in the core's key map (`common/npps/migration-keys.json`). */
        const val KEY = "np.backup.recordings-deleted"
        private const val VERSION = 1
    }
}
