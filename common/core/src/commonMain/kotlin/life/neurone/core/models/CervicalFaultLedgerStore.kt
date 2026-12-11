package life.neurone.core.models

import life.neurone.core.common.HeldChanges
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PresenceLock
import life.neurone.core.common.PresenceState
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.protocol.PersistedKeys
import kotlinx.serialization.Serializable
import kotlinx.serialization.builtins.MapSerializer
import kotlinx.serialization.builtins.serializer
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put

/**
 * Where each person's cervical fault ledger is kept (`OI-PRIV-19`, `CLAUDE.md` §5.1: that a person had a cardiac cutoff is about the
 * person, so it is UHDR). **One sealed value under [PersistedKeys.CERVICAL_FAULT_LEDGER_KEY]**: a JSON object of each person to their
 * [CervicalFaultLedger], the person's own number for each session a fault named and whether the fault was read (`REQ-SW03-83`;
 * `OI-PRIV-41` Q1). A person is named by their profile, so their numbers and their reading follow them across helmets.
 *
 * The value before this one held, per helmet tag, the device session count of the last fault read. A count names no session now, so
 * that value does not read and counts as nothing read: every fault the helmet reports shows again, which is the safe direction. The
 * per-person keys of an older build still, `.` plus a tag, were stored in the clear and outside the presence gate, and the suffix said
 * which people used the device; [migrateLegacy] removes them.
 *
 * Under the presence gate (`REQ-PRES-01` (d)): while locked nothing is read, so a person's ledger reads as having read nothing, which is
 * the safe answer (every offline fault shows and a cervical restart stays blocked, `CervicalFaultLedger.blocksCervicalRestart`). A change
 * made then (numbering a session that reached the app, or reading a fault) is kept in memory and joins the sealed value at the unlock;
 * writing it would replace every other person's ledger with defaults. With a held-change record (`REQ-PRES-12` (a)) it is also written
 * there, so it survives the process ending before the unlock. Each change is "number these sessions if they are new" or "these
 * sessions' faults are read", so applying it twice changes nothing. [onUnlocked] runs after the join, so the caller can show what is
 * now unread.
 */
class CervicalFaultLedgerStore(
    private val store: KeyValueStore,
    private val lock: PresenceLock? = null,
    /** The held-change record of a gated host (`REQ-PRES-12` (a)), or null. */
    private val heldChanges: HeldChanges? = null,
    private val onUnlocked: () -> Unit = {},
) {
    private val json = Json { ignoreUnknownKeys = true }
    private val serializer = MapSerializer(String.serializer(), StoredLedger.serializer())

    /** A change to one person's ledger: number [ids] if they are new ([NUMBER]), or mark their faults read ([READ]). */
    private class Change(val op: String, val name: String, val ids: List<String>) {
        fun applyTo(ledger: CervicalFaultLedger): CervicalFaultLedger =
            if (op == READ) ledger.readingIds(ids) else ledger.numberingIds(ids)
    }

    /** Changes made while the sealed value could not be read, oldest first. */
    private val held = mutableListOf<Change>()

    private val readable: Boolean get() = lock == null || lock.isUnlocked

    init {
        lock?.onStateChanged { state ->
            if (state == PresenceState.UNLOCKED) {
                // From the record first (an earlier process's, or this one's), then what this process holds in memory. A change an
                // older build held ("set" a counter) names no session now and is dropped.
                val recorded = heldChanges?.takeFor(HELD_STORE).orEmpty().mapNotNull { c ->
                    if (c.op != NUMBER && c.op != READ) return@mapNotNull null
                    val name = c.args["name"]?.jsonPrimitive?.contentOrNull ?: return@mapNotNull null
                    val ids = (c.args["sessions"] as? JsonArray)?.mapNotNull { (it as? JsonPrimitive)?.contentOrNull }.orEmpty()
                    Change(c.op, name, ids.filter(CervicalFaultLedger::isSessionId))
                }
                if (recorded.isNotEmpty() || held.isNotEmpty()) {
                    val map = readMap().toMutableMap()
                    (recorded + held).forEach { c -> map[c.name] = c.applyTo(map[c.name] ?: CervicalFaultLedger()) }
                    writeMap(map)
                    held.clear()
                }
                heldChanges?.done(HELD_STORE)
                onUnlocked()
            }
        }
    }

    /** [person]'s ledger (a profile id, or null for nobody named), or, while it cannot be read, only what was changed since. */
    fun ledgerFor(person: String?): CervicalFaultLedger {
        val name = nameOf(person)
        if (!readable) return heldView(name)
        return readMap()[name] ?: CervicalFaultLedger()
    }

    /** What this process changed in [name]'s ledger while locked, applied to an empty ledger. */
    private fun heldView(name: String): CervicalFaultLedger =
        held.filter { it.name == name }.fold(CervicalFaultLedger()) { l, c -> c.applyTo(l) }

    /** The sessions of [records] reached the app: give each new one [person]'s next number, in the order given. */
    fun number(person: String?, records: List<CervicalFaultRecord>) = change(Change(NUMBER, nameOf(person), records.map { it.sessionId }))

    /** [person] has read [records]. */
    fun acknowledge(person: String?, records: List<CervicalFaultRecord>) =
        change(Change(READ, nameOf(person), records.map { it.sessionId }))

    private fun change(c: Change) {
        if (c.ids.isEmpty()) return
        if (!readable) {
            // Nothing new to this process's view: nothing to keep, so a frame repeated while locked takes no slot.
            val before = heldView(c.name)
            if (c.applyTo(before) == before) return
            held += c
            heldChanges?.hold(HELD_STORE, c.op, buildJsonObject {
                put("name", c.name)
                put("sessions", JsonArray(c.ids.map(::JsonPrimitive)))
            })
            return
        }
        val map = readMap().toMutableMap()
        val before = map[c.name] ?: CervicalFaultLedger()
        val after = c.applyTo(before)
        if (after == before) return
        map[c.name] = after
        writeMap(map)
    }

    private fun nameOf(person: String?): String = person ?: UNNAMED

    /**
     * Remove every per-person key an earlier build left in the clear for [tags] (and for no person named) (`OI-PRIV-19` (3)). Keys
     * cannot be listed, so the caller names the tags those builds used: each profile's old tag. Each held the device session count of
     * the last fault read, which names no session now (`OI-PRIV-41` Q1), so nothing is moved: the key is removed, because it is in the
     * clear, outside the gate, and its suffix says who used the device. Does nothing while locked.
     */
    fun migrateLegacy(tags: Collection<Long>) {
        if (!readable) return
        (tags.map { it.toString() } + UNNAMED).distinct().forEach { name ->
            val key = PersistedKeys.CERVICAL_FAULT_LEDGER_KEY + "." + name
            if (store.getString(key) != null) store.remove(key)
        }
    }

    /** The stored ledgers. A value that does not read (the counter value before this one included) is no ledger: nothing read. */
    private fun readMap(): Map<String, CervicalFaultLedger> =
        store.getString(PersistedKeys.CERVICAL_FAULT_LEDGER_KEY)
            ?.let { runCatching { json.decodeFromString(serializer, it) }.getOrNull() }
            ?.mapValues { (_, v) -> v.toLedger() }
            ?: emptyMap()

    private fun writeMap(map: Map<String, CervicalFaultLedger>) {
        if (!readable) return
        try {
            if (map.isEmpty()) store.remove(PersistedKeys.CERVICAL_FAULT_LEDGER_KEY)
            else store.putString(PersistedKeys.CERVICAL_FAULT_LEDGER_KEY, json.encodeToString(serializer, map.mapValues { (_, v) -> StoredLedger.of(v) }))
        } catch (e: SecretKeyUnavailableException) {
            if (lock == null) throw e
        }
    }

    /** One person's ledger as stored: the next number and the sessions held, oldest-numbered first. */
    @Serializable
    private class StoredLedger(val next: Long, val sessions: List<StoredSession>) {
        /** A session that is not one the parser writes is dropped; the next number stays above every number kept. */
        fun toLedger(): CervicalFaultLedger {
            val kept = sessions.filter { CervicalFaultLedger.isSessionId(it.id) && it.n > 0 }.distinctBy { it.id }
                .sortedBy { it.n }.takeLast(CervicalFaultLedger.REMEMBERED)
            val top = kept.maxOfOrNull { it.n } ?: 0L
            return CervicalFaultLedger(kept.map { CervicalFaultLedger.Session(it.id, it.n, it.read) }, maxOf(next, top + 1))
        }

        companion object {
            fun of(l: CervicalFaultLedger) = StoredLedger(l.next, l.sessions.map { StoredSession(it.id, it.number, it.read) })
        }
    }

    @Serializable
    private class StoredSession(val id: String, val n: Long, val read: Boolean = false)

    companion object {
        /** This store's name in the held-change record. */
        const val HELD_STORE = "cervicalFaultLedger"

        /** The name of the ledger when no person is named. */
        const val UNNAMED = "unnamed"

        private const val NUMBER = "number"
        private const val READ = "read"
    }
}
