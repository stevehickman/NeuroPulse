package life.neurone.core.migration

import kotlinx.serialization.json.JsonElement

// What a bundle carries, and where each item lives on this phone (SWR-MG-01).
//
// The core decides which ITEMS a kind carries and which stored KEYS make up each (common/npps/migration-keys.json, read by
// the core and by scripts/check-migration-keys.ts for every platform), so there is no Kotlin copy of the list. An item that
// is plain keys needs no code here: MigrationFlow reads and writes those through the app's KeyValueStore. An item an
// app stores another way (the withdrawal records, each person's under their profile: life.neurone.core.profile.ProfileConsentMigrationAdapter)
// is a MigrationItemStore.

/** One item of a bundle that this phone stores some way other than plain keys: read and written whole. */
interface MigrationItemStore {
    /** The core's item name: `protocols`, `sessionHistory`, `withdrawalState`, `limitsProfiles`. */
    val item: String

    /** The item's current value, or null when this phone holds none (it is then left out of the bundle). */
    fun export(): JsonElement?

    /** Replace the item with a value from a bundle. */
    fun import(value: JsonElement)

    /** Forget the item (SWR-MG-06, SWR-MG-09: what the old phone does when it clears). */
    fun clear()
}
