package life.neurone.core.common

import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import kotlinx.serialization.json.putJsonArray
import kotlinx.serialization.json.putJsonObject
import life.neurone.core.data.RandomSource
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.npps.NppsCore

// The held-change record of the presence gate (`NP-APP-PRESENCE-001` `REQ-PRES-12` (a), (b); `OI-PRIV-62` (5)). Before this, a change
// a store held while the person's health data was locked lived only in memory and was lost if the process ended before the next
// unlock. Now it is also written to disk, sealed to a public key whose private half is wrapped under the gated key, so the app can
// write it locked and cannot read it until the person is present. The sealing is the core's (`held.rs`, `CLAUDE.md` §22).
//
// The record has one fixed size and is always present once made: [slots] slots of the same size, an empty one being random bytes,
// so it shows neither whether anything is held nor how much (`CLAUDE.md` §5.1 rule 2; the principal, 2026-11-29). Which slots
// are in use is kept in the device tier ([CURSOR_KEY]), readable locked (the principal, 2026-12-04): the record itself cannot say, because
// nothing can read it locked. When every slot is taken, a store keeps the change in memory as before, and the unlock screen's notice
// (`REQ-PRES-12` (c)) stays for that case (the principal, 2026-12-04).

/** One change read back from the record at an unlock: the operation [op] of the store [store], with its arguments, in the order held. */
class HeldChange(val store: String, val op: String, val args: JsonObject, val id: String)

/**
 * The record and its replay. A store asks [hold] while locked; if it answers false (no record yet, every slot taken, the entry too
 * large, the keystore not answering) the store keeps the change in memory, as before. At the unlock each store asks [takeFor] for its
 * own changes, after it has read its sealed state, applies them in the order they were made, writes its state, and then calls [done],
 * which empties its slots. A store that is built later (the protocol library is built lazily) finds its changes waiting: no store's
 * changes are removed but by that store's own [done]. [listen] makes the record at the first unlock at which the gated key exists.
 *
 * **Applying twice changes nothing.** A process that ends between a store writing its state and its [done] replays the same changes
 * at the next unlock, so every operation a store holds this way must be idempotent (the session history skips a session whose id it
 * already has; a snooze carries an id the snooze counts remember).
 */
class HeldChanges(
    /** The host's own store, where the record lives as it is (`hostPlain`): it is written while locked and sealed by itself. */
    private val host: KeyValueStore,
    /** The protected store: the cursor is a device-tier key, sealed under the device key and readable while locked. */
    private val device: KeyValueStore,
    private val gated: GatedSecretKeyStore,
    private val lock: PresenceLock,
    private val random: RandomSource = SystemRandomSource,
) {
    private val layout = NppsCore.migration(buildJsonObject { put("op", "heldLayout") })

    /** How many slots the record holds (the core's figure, `UC-255`). */
    val slots: Int = layout["slots"]!!.jsonPrimitive.int

    /** The size of one sealed slot in bytes (the core's figure, `UC-255`). */
    val slotBytes: Int = layout["slotBytes"]!!.jsonPrimitive.int

    /** One slot read back at this unlock: its number, its order, the change, and whether a removal made after it voided it. */
    private class Read(val slot: Int, val seq: Int, val change: HeldChange, val voided: Boolean)

    /** The slots read back at this unlock, by store, until each store's [done]; null until the first [takeFor] of the unlock. */
    private var drained: MutableMap<String, List<Read>>? = null

    private class Record(val publicKey: String, val wrappedKey: String, val slots: List<String>)

    /**
     * The cursor: the slots in use, the order the next change gets, and for each store whose removal acted while locked, the order
     * before which its changes are void. Slots are used lowest free first, so a slot's number is not its order; the order is sealed in
     * the entry with the change.
     */
    private class Cursor(val used: Set<Int>, val seq: Int, val voided: Map<String, Int>)

    /** Make the record at the first unlock at which the gated key exists, and forget what was read back when the lock closes. */
    fun listen() {
        lock.onStateChanged { state -> if (state == PresenceState.UNLOCKED) makeIfNone() else drained = null }
        if (lock.isUnlocked) makeIfNone()
    }

    /**
     * Write [op] of [store], with [args], to the lowest free slot. Only while locked; true if it was written, and the store then keeps
     * nothing in memory for it. [id] names the change, for a store that must not apply it twice.
     */
    fun hold(store: String, op: String, args: JsonObject = JsonObject(emptyMap()), id: String = newId()): Boolean {
        if (lock.isUnlocked) return false
        return runCatching {
            val record = readRecord() ?: return false
            val cursor = readCursor()
            val free = (0 until slots).firstOrNull { it !in cursor.used } ?: return false
            val entry = buildJsonObject { put("s", store); put("o", op); put("a", args); put("i", id); put("q", cursor.seq) }.toString()
            val sealed = seal(record.publicKey, free, entry) ?: return false
            // The cursor moves first: a process that ends between the two writes leaves a slot in use that holds random bytes, read
            // as empty and freed at the next unlock, and never a slot from an earlier unlock read as new (an emptied slot is random).
            writeCursor(Cursor(cursor.used + free, cursor.seq + 1, cursor.voided))
            writeRecord(Record(record.publicKey, record.wrappedKey, record.slots.toMutableList().also { it[free] = sealed }))
            true
        }.getOrDefault(false)
    }

    /**
     * Void every change of [store] held so far, for a store whose removal acts while locked (`REQ-PRES-01` (b)): the session history,
     * cleared locked, must not get back at the unlock a session that finished before the clear. False if it could not be recorded.
     */
    fun void(store: String): Boolean = runCatching {
        if (readRecord() == null) return true
        val cursor = readCursor()
        writeCursor(Cursor(cursor.used, cursor.seq, cursor.voided + (store to cursor.seq)))
        true
    }.getOrDefault(false)

    /** The changes [store] held, oldest first, once the person is present. The same until the store's [done]. */
    fun takeFor(store: String): List<HeldChange> {
        if (!lock.isUnlocked) return emptyList()
        return reads()[store].orEmpty().filterNot { it.voided }.sortedBy { it.seq }.map { it.change }
    }

    /** [store] has applied its changes and written its state: empty its slots, the voided ones too. Nothing happens while locked. */
    fun done(store: String) {
        if (!lock.isUnlocked) return
        val all = reads()
        val mine = all.remove(store).orEmpty()
        runCatching {
            val cursor = readCursor()
            if (mine.isEmpty() && store !in cursor.voided) return
            val slotsOf = mine.map { it.slot }.toSet()
            if (slotsOf.isNotEmpty()) {
                val record = readRecord() ?: return
                writeRecord(Record(record.publicKey, record.wrappedKey, record.slots.mapIndexed { i, s -> if (i in slotsOf) randomSlot() else s }))
            }
            val used = cursor.used - slotsOf
            writeCursor(if (used.isEmpty()) Cursor(emptySet(), 0, emptyMap()) else Cursor(used, cursor.seq, cursor.voided - store))
        }
    }

    /** This unlock's reading of the record, made once. Slots in use that hold no change (a write the process did not finish) are freed. */
    private fun reads(): MutableMap<String, List<Read>> = drained ?: drain().also { drained = it }

    private fun drain(): MutableMap<String, List<Read>> {
        val out = mutableMapOf<String, List<Read>>()
        val record = runCatching { readRecord() }.getOrNull() ?: return out
        val cursor = runCatching { readCursor() }.getOrNull() ?: return out
        if (cursor.used.isEmpty()) return out
        withPrivateKey(record) { privateKey ->
            val reads = cursor.used.sorted().mapNotNull { i ->
                open(privateKey, i, record.slots[i])?.let { (seq, c) -> Read(i, seq, c, seq < (cursor.voided[c.store] ?: 0)) }
            }
            reads.groupBy { it.change.store }.forEach { (s, l) -> out[s] = l }
            val empty = cursor.used - reads.map { it.slot }.toSet()
            if (empty.isNotEmpty()) runCatching {
                val used = cursor.used - empty
                writeCursor(if (used.isEmpty()) Cursor(emptySet(), 0, emptyMap()) else Cursor(used, cursor.seq, cursor.voided))
            }
        }
        return out
    }

    /** Make the record at an unlock if there is none. */
    private fun makeIfNone() {
        drained = null
        runCatching { if (readRecord() == null) make() }
    }

    /** Make the key pair and the record, at an unlock, when the gated key can be read. Nothing is made if it cannot be. */
    private fun make() {
        val dataKey = gated.load() ?: return
        val seed = random.nextBytes(32)
        try {
            val generated = NppsCore.migrationSecret(buildJsonObject { put("op", "heldGenerateKey"); put("seed", NppsCore.secretRef(0)) }, listOf(seed))
            try {
                val privateKey = NppsCore.secretAt(generated, "privateKey") ?: return
                val wrapped = NppsCore.migrationSecret(
                    buildJsonObject {
                        put("op", "wrapKey"); put("key", NppsCore.secretRef(0)); put("nonce", random.nextBytes(12).hex())
                        put("name", WRAP_NAME); put("data", NppsCore.secretRef(1))
                    },
                    listOf(dataKey, privateKey),
                ).answer["sealed"]?.jsonPrimitive?.contentOrNull ?: return
                writeRecord(Record(generated.answer["publicKey"]!!.jsonPrimitive.content, wrapped, List(slots) { randomSlot() }))
                writeCursor(Cursor(emptySet(), 0, emptyMap()))
            } finally {
                generated.clear()
            }
        } finally {
            seed.fill(0)
            dataKey.fill(0)
        }
    }

    private fun <T> withPrivateKey(record: Record, use: (ByteArray) -> T): T? {
        val dataKey = runCatching { gated.load() }.getOrNull() ?: return null
        try {
            val unwrapped = NppsCore.migrationSecret(
                buildJsonObject { put("op", "unwrapKey"); put("key", NppsCore.secretRef(0)); put("name", WRAP_NAME); put("sealed", record.wrappedKey) },
                listOf(dataKey),
            )
            try {
                if (unwrapped.answer["ok"]?.jsonPrimitive?.boolean != true) return null
                val privateKey = NppsCore.secretAt(unwrapped, "key") ?: return null
                return use(privateKey)
            } finally {
                unwrapped.clear()
            }
        } finally {
            dataKey.fill(0)
        }
    }

    private fun seal(publicKey: String, slot: Int, entry: String): String? {
        val entropy = random.nextBytes(32)
        try {
            val r = NppsCore.migrationSecret(
                buildJsonObject { put("op", "heldSeal"); put("publicKey", publicKey); put("slot", slot); put("entry", entry); put("entropy", NppsCore.secretRef(0)) },
                listOf(entropy),
            )
            return if (r.answer["ok"]?.jsonPrimitive?.boolean == true) r.answer["slot"]!!.jsonPrimitive.content else null
        } finally {
            entropy.fill(0)
        }
    }

    /** One slot opened: its order and its change, or null for a slot that holds none (an empty slot is random bytes). */
    private fun open(privateKey: ByteArray, slot: Int, sealed: String): Pair<Int, HeldChange>? {
        val r = NppsCore.migrationSecret(
            buildJsonObject { put("op", "heldOpen"); put("privateKey", NppsCore.secretRef(0)); put("slot", slot); put("sealed", sealed) },
            listOf(privateKey),
        ).answer
        if (r["ok"]?.jsonPrimitive?.boolean != true) return null
        return runCatching {
            val e = Json.parseToJsonElement(r["entry"]!!.jsonPrimitive.content).jsonObject
            val seq = e["q"]?.jsonPrimitive?.int ?: slot
            seq to HeldChange(e["s"]!!.jsonPrimitive.content, e["o"]!!.jsonPrimitive.content, e["a"]!!.jsonObject, e["i"]!!.jsonPrimitive.content)
        }.getOrNull()
    }

    private fun randomSlot(): String = random.nextBytes(slotBytes).hex()

    private fun newId(): String = random.nextBytes(16).hex()

    private fun readRecord(): Record? {
        val text = host.getString(RECORD_KEY) ?: return null
        val o = runCatching { Json.parseToJsonElement(text).jsonObject }.getOrNull() ?: return null
        val list = o["slots"]?.jsonArray?.map { it.jsonPrimitive.content } ?: return null
        if (list.size != slots) return null
        return Record(o["publicKey"]?.jsonPrimitive?.content ?: return null, o["wrappedKey"]?.jsonPrimitive?.content ?: return null, list)
    }

    private fun writeRecord(r: Record) {
        host.putString(
            RECORD_KEY,
            buildJsonObject {
                put("v", 1); put("publicKey", r.publicKey); put("wrappedKey", r.wrappedKey)
                putJsonArray("slots") { r.slots.forEach { add(kotlinx.serialization.json.JsonPrimitive(it)) } }
            }.toString(),
        )
    }

    /** The cursor. Throws if the device tier cannot be read. A cursor written before slots were reused (`next`) reads as slots 0 to next. */
    private fun readCursor(): Cursor {
        val text = device.getString(CURSOR_KEY) ?: return Cursor(emptySet(), 0, emptyMap())
        val o = Json.parseToJsonElement(text).jsonObject
        val voided = o["void"]?.jsonObject?.mapValues { it.value.jsonPrimitive.int } ?: emptyMap()
        val next = o["next"]?.jsonPrimitive?.int
        if (next != null) return Cursor((0 until next).toSet(), next, voided)
        return Cursor(o["used"]!!.jsonArray.map { it.jsonPrimitive.int }.toSet(), o["seq"]!!.jsonPrimitive.int, voided)
    }

    private fun writeCursor(c: Cursor) {
        device.putString(
            CURSOR_KEY,
            buildJsonObject {
                putJsonArray("used") { c.used.sorted().forEach { add(kotlinx.serialization.json.JsonPrimitive(it)) } }
                put("seq", c.seq)
                putJsonObject("void") { c.voided.forEach { (k, v) -> put(k, v) } }
            }.toString(),
        )
    }

    private fun ByteArray.hex() = joinToString("") { (it.toInt() and 0xff).toString(16).padStart(2, '0') }

    companion object {
        /** The record: `hostPlain`, never sealed by the tiered stores, because it is written while locked and seals itself (`REQ-PRES-11` (a)). */
        const val RECORD_KEY = "np.presence.held-changes"

        /** Which slots are in use and in what order: a device-tier key, readable locked (the principal, 2026-12-04; `NP-APP-PRESENCE-001` §4). */
        const val CURSOR_KEY = "np.presence.held-cursor"

        /** The associated data of the private key's wrap under the gated key. */
        private const val WRAP_NAME = "np.presence.held-changes#key"
    }
}
