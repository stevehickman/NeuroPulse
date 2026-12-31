package life.neurone.core.profile

import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.booleanOrNull
import kotlinx.serialization.json.intOrNull
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyUnavailableException

/**
 * The key-value store as one person sees it (`NP-SW-001` `REQ-SW03-47` (a), (b); the user, 2026-12-09, `OI-PRIV-59`). An install holds
 * several people, and the keys of [perPerson] (the core's `perPerson` list, `common/npps/migration-keys.json`) are each person's own:
 * research consent and its records, treatment consent, the biometric release, the age declaration, the history, the analytics identity
 * and its gate, and the research portal token. Every other key is the install's and passes straight through to [base].
 *
 * **A per-person key keeps its fixed name and its value is a map by profile id**, `{"@profiles": {id: value}}`, so it stays sealed with
 * the list it is in (a key with a suffix would match nothing on the sealed list and be stored in the clear, as the old cervical ledger
 * keys were) and the gate still lists fixed keys (`scripts/check-migration-keys.ts`). [whose] says whose entry a read or write is for:
 *  - a profile: its own entry only, so one person's grant, withdrawal or history is never another's;
 *  - nobody ([Whose.Nobody], `REQ-SW03-47` (b)): every per-person value reads as absent, so the research and analytics gates are closed
 *    and treatment consent reads as not given, and a write keeps nothing for anyone;
 *  - not known ([Whose.NotKnown], the presence gate locked): a value reads as absent and a write is refused with
 *    [SecretKeyUnavailableException], which every store already treats as "the person's data cannot be reached now" and holds the change for.
 *
 * **A value stored before profiles existed is kept apart** (`REQ-SW03-47` (f)): it is no profile's, so no profile reads it, and the first
 * write for a profile keeps it beside the profiles' entries (`@apart`) rather than replacing it. [ProfileUpgrade] then gives the history
 * to the only profile and applies the shared record's withdrawals to every profile. A clear or an erase removes the whole key, entries and
 * all; the migration bundle carries a carried key's whole value, every person's entry keyed by their profile.
 */
class ProfileScopedKeyValueStore(
    private val base: KeyValueStore,
    private val perPerson: Set<String>,
    private val whose: () -> Whose,
) : KeyValueStore {

    /** Whether [key] is kept per person. */
    fun isPerPerson(key: String): Boolean = key in perPerson

    override fun getString(key: String): String? = if (key !in perPerson) base.getString(key) else read(key)?.content

    override fun putString(key: String, value: String) {
        if (key !in perPerson) base.putString(key, value) else write(key, JsonPrimitive(value))
    }

    override fun getInt(key: String, default: Int): Int =
        if (key !in perPerson) base.getInt(key, default) else read(key)?.let { it.intOrNull ?: it.content.toIntOrNull() } ?: default

    override fun putInt(key: String, value: Int) {
        if (key !in perPerson) base.putInt(key, value) else write(key, JsonPrimitive(value))
    }

    override fun getBoolean(key: String, default: Boolean): Boolean =
        if (key !in perPerson) base.getBoolean(key, default) else read(key)?.let { it.booleanOrNull ?: flagOf(it.content) } ?: default

    override fun putBoolean(key: String, value: Boolean) {
        if (key !in perPerson) base.putBoolean(key, value) else write(key, JsonPrimitive(value))
    }

    override fun remove(key: String) {
        if (key !in perPerson) base.remove(key) else write(key, null)
    }

    override fun sync() = base.sync()

    /** This view for [id]'s profile whoever is open: for the upgrade and the migration, which reach each person's entry in turn. */
    fun pinnedTo(id: String): ProfileScopedKeyValueStore = ProfileScopedKeyValueStore(base, perPerson) { Whose.Profile(id) }

    /** The text of [key]'s value kept apart from every profile (`REQ-SW03-47` (f)), or null when there is none. Read when known only. */
    fun keptApart(key: String): String? = (PerPersonValue.parse(rawText(key))?.apart as? JsonPrimitive)?.content

    /** Remove [key]'s value kept apart, leaving every profile's entry (`REQ-SW03-47` (f): the person who unlocks the install deletes it). */
    fun forgetKeptApart(key: String) {
        requireKnown()
        update(key) { it.copy(apart = null) }
    }

    /** The profiles that hold an entry under [key]. */
    fun profilesHolding(key: String): Set<String> = PerPersonValue.parse(rawText(key))?.people?.keys ?: emptySet()

    /**
     * Every value held under [key]: each profile's and the one kept apart. For what must reach everyone's, whoever is open: the
     * analytics IDs an erase or a device-replacement clear asks the vendor to erase (`REQ-SW03-19`, `OI-ANALYTICS-01` (5c)).
     */
    fun everyValue(key: String): List<String> {
        val raw = rawText(key) ?: return emptyList()
        val slots = PerPersonValue.parse(raw) ?: return listOf(raw)
        return (slots.people.values + listOfNotNull(slots.apart)).mapNotNull { (it as? JsonPrimitive)?.content }.filter { it.isNotEmpty() }
    }

    /** Remove [id]'s entry from every per-person key: the profile is removed, and nothing of the person's stays behind it. */
    fun forgetProfile(id: String) {
        requireKnown()
        perPerson.forEach { key -> update(key) { it.copy(people = it.people - id) } }
    }

    private fun read(key: String): JsonPrimitive? {
        val id = (whose() as? Whose.Profile)?.id ?: return null
        return PerPersonValue.parse(rawText(key))?.people?.get(id) as? JsonPrimitive
    }

    private fun write(key: String, value: JsonPrimitive?) {
        when (val w = whose()) {
            Whose.NotKnown -> throw SecretKeyUnavailableException("whose profile is open is not known while the presence gate is locked")
            // REQ-SW03-47 (b): with no profile open nothing is kept for anyone.
            Whose.Nobody -> return
            is Whose.Profile -> update(key) { slots -> slots.copy(people = if (value == null) slots.people - w.id else slots.people + (w.id to value)) }
        }
    }

    private fun requireKnown() {
        if (whose() == Whose.NotKnown) throw SecretKeyUnavailableException("the per-person values cannot be read while the presence gate is locked")
    }

    /** Rewrite [key]'s value through [change]. A value from before profiles is kept apart, not replaced. An empty value is removed. */
    private fun update(key: String, change: (Slots) -> Slots) {
        val raw = rawText(key)
        val current = PerPersonValue.parse(raw) ?: Slots(emptyMap(), raw?.let { JsonPrimitive(it) })
        val next = change(current)
        if (next == current) return
        if (next.people.isEmpty() && next.apart == null) base.remove(key) else base.putString(key, PerPersonValue.encode(next))
    }

    // A host store that kept a value as another type (a flag in Android's preferences) throws on a read as text.
    private fun rawText(key: String): String? = try { base.getString(key) } catch (e: ClassCastException) { null }

    private fun flagOf(text: String): Boolean? = when (text) { "1" -> true; "0" -> false; else -> text.toBooleanStrictOrNull() }
}

/** A per-person value: each profile's entry, and the value from before profiles that is no one's. */
internal data class Slots(val people: Map<String, JsonElement>, val apart: JsonElement?)

/** The stored form of a per-person value (`REQ-SW03-47` (a)). Anything that is not this form is a value from before profiles. */
internal object PerPersonValue {
    // Field names no value from before profiles has (none of their fields or ids begins with '@'), and that no gate reads as a stored
    // key (`scripts/check-migration-keys.ts` reads an `np.` or `ble.` literal as one).
    const val PEOPLE = "@profiles"
    const val APART = "@apart"

    fun parse(text: String?): Slots? {
        if (text == null) return null
        val obj = runCatching { Json.parseToJsonElement(text) }.getOrNull() as? JsonObject ?: return null
        val people = obj[PEOPLE] as? JsonObject ?: return null
        return Slots(people, obj[APART])
    }

    fun encode(slots: Slots): String =
        JsonObject(buildMap {
            put(PEOPLE, JsonObject(slots.people))
            slots.apart?.let { put(APART, it) }
        }).toString()
}
