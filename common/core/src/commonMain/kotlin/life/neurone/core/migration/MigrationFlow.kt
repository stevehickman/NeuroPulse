package life.neurone.core.migration

import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonNull
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.add
import kotlinx.serialization.json.booleanOrNull
import kotlinx.serialization.json.buildJsonArray
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.KeyValueStore
import life.neurone.core.platform.epochSeconds
import life.neurone.core.data.BundleKey
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleSecret
import life.neurone.core.data.RandomSource
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.data.hexToBytes
import life.neurone.core.data.toHex
import life.neurone.core.npps.NppsCore

// The backup and device-replacement flows as Kotlin drives them (SWR-MG-02…12, issue #569 packages 6e to 6h).
//
// The flows are state machines in the shared core (common/npps-core, migration_flow.rs): the ORDER (open the bundle before
// taking a claim, verify before confirming, confirm before the old phone clears) is decided there, once, for iOS, Android,
// Windows, macOS and the web. This file is the whole Kotlin driver, and it is the same one under the same names on every
// platform: `MigrationFlow` runs a flow, `MigrationHost` performs the effects the driver does not answer itself, and
// `KeyValueStore`, `ObjectStore`, `FileStore` and `Link` are the roles it does (Swift and the web have the same names, C# has
// them with an `I` prefix on the interfaces). The driver answers these effects itself: `random` (the platform's CSPRNG),
// `deriveKey` (the core's own Argon2id over the secret it holds), `readKeys` / `writeKeys` (the key-value store), the six
// `object*` calls (the object store), the file calls and `linkSend` / `linkRecv`. Everything else is the host's. The table of
// effects is in migration_flow.rs.
//
// A flow state is opaque, is never stored, and never holds a secret or a key.

/** Where this app performs the effects the driver does not answer itself. */
interface MigrationHost {
    /** Perform one effect and return its result object (see the table in `migration_flow.rs`). */
    suspend fun perform(effect: JsonObject): JsonObject
}

/**
 * A pipe to the other phone (SWR-MG-10): bytes in, bytes out. Bluetooth, a local socket or a cable is each one implementation;
 * everything above the bytes (framing, which calls a peer may make, the claim) is in the core (`link.rs`).
 */
interface Link {
    /** Send [bytes]; throws if the link broke. */
    suspend fun send(bytes: ByteArray)

    /** The next bytes, or null once the other end has closed; throws if the link broke. */
    suspend fun receive(): ByteArray?

    /** Hang up. A link with nothing to release needs no code. */
    suspend fun close() {}
}

/** The person declined to give the secret a restore asked for. */
class SecretDeclined : Exception("the secret was not given")

object MigrationFlow {
    // A restore of a large history is a few turns per item; this only stops a flow that never ends.
    private const val MAX_TURNS = 100_000

    // Not counted towards it (SWR-MG-06): the overwrite takes as many of these calls as the app's files are long. It cannot go on for ever
    // on them, because it asks for no more than its last listing holds, and a listing is counted.
    private val FILE_WORK = setOf("overwriteFile", "syncFile", "deleteFile")

    // What a restore does on this device alone, with nothing to wait for. Everything else may take as long as a network or a folder does.
    private val ON_THIS_DEVICE = setOf("writeKeys", "readKeys", "applyItem", "readItems")

    /** Whether [effect] puts an item of the bundle in the store. The core names the item; a record of the flow's own has none. */
    private fun restores(effect: JsonObject): Boolean =
        effect["type"]!!.jsonPrimitive.content == "applyItem" || "item" in effect

    /**
     * Run [flow] ("backup", "inspect", "restore", "clear" or "probe") to its end and return its `done` object. [secret] is what
     * a backup or restore derives its key from; [keys] is the key-value store the plain-key items live in (the items the core
     * says are plain keys are then declared to it as `keyItems`); [store] is a route that is an object store, which the core
     * then drives itself (`object_route.rs`).
     */
    suspend fun run(
        flow: String,
        params: JsonObject,
        host: MigrationHost,
        secret: BundleSecret? = null,
        keys: KeyValueStore? = null,
        store: ObjectStore? = null,
        files: FileStore? = null,
        link: Link? = null,
        random: RandomSource = SystemRandomSource,
        clock: () -> Long = ::epochSeconds,
        secretProvider: (suspend (JsonObject) -> BundleSecret?)? = null,
        /**
         * A key already derived and kept sealed, in place of [secret]: the automatic backup (`OI-PRIV-65` (2)). Given the `kdf` the flow
         * asks for, it answers a kept key for it (a new handle each time, released after the turn like a derived one), or null when it
         * has none for that `kdf`, which stops the flow. The flow is then started with that `kdf` in its params.
         */
        keyFor: ((JsonObject) -> BundleKey?)? = null,
        /** After how many turns a flow is taken for one that never ends. A test passes fewer. */
        maxTurns: Int = MAX_TURNS,
        /**
         * A restore has put what it brings in the store, under the app that is running (SWR-MG-10). Told once for a run, and not at all for
         * one that wrote none of it: when everything is written and read back and before anything is waited for, the old phone or a slow
         * folder, because a save in that time would write what the app held before over it. One that ends part way through is told of then.
         */
        onRestored: () -> Unit = {},
    ): JsonObject {
        val p = buildJsonObject {
            params.forEach { (k, v) -> put(k, v) }
            if ((store != null || link != null) && "objectStore" !in params) put("objectStore", true)
            if (link != null && flow != "serve" && "link" !in params) put("link", true)
            if (keys != null && "keyItems" !in params) {
                // The warranty owner's bundle has a table of its own, so a flow is never given the keys of both (`REQ-SHDR-10` (p)).
                val table = if (params["kind"]?.jsonPrimitive?.content == "owner") "ownerCarried" else "carried"
                put("keyItems", buildJsonArray { ask("itemKeys")[table]!!.jsonObject.keys.forEach { add(it) } })
            }
        }
        var answer = ask("flow") { put("flow", flow); put("params", p) }
        var untold = false
        val restoring = { effect: JsonObject ->
            if (restores(effect)) {
                untold = true // Before it is done: a write that fails may have put a part there.
            } else if (untold && effect["type"]!!.jsonPrimitive.content !in ON_THIS_DEVICE) {
                untold = false
                onRestored()
            }
        }
        try {
            return drive(flow, answer, { answer = it }, restoring, host, secret, keys, store, files, link, random, clock, secretProvider, keyFor, maxTurns)
        } finally {
            if (untold) onRestored()
            // A flow over a direct link keeps its two channel keys in the core and names them in its state (SWR-MG-32 (f)).
            // The core wipes them when the flow ends by itself; if this driver stops part-way (the person cancelled, the
            // link or the host threw), the last state it holds says which to wipe. After a normal end there is no state.
            answer["state"]?.let { last -> runCatching { ask("linkRelease") { put("state", last) } } }
        }
    }

    private suspend fun drive(
        flow: String,
        first: JsonObject,
        latest: (JsonObject) -> Unit,
        before: (JsonObject) -> Unit,
        host: MigrationHost,
        secret: BundleSecret?,
        keys: KeyValueStore?,
        store: ObjectStore?,
        files: FileStore?,
        link: Link?,
        random: RandomSource,
        clock: () -> Long,
        secretProvider: (suspend (JsonObject) -> BundleSecret?)?,
        keyFor: ((JsonObject) -> BundleKey?)?,
        maxTurns: Int,
    ): JsonObject {
        var answer = first
        var turns = 0
        while (turns < maxTurns) {
            answer["done"]?.let { return it.jsonObject }
            val turn = answer
            val effect = turn["effect"]!!.jsonObject
            if (effect["type"]!!.jsonPrimitive.content !in FILE_WORK) turns++
            before(effect)
            // The key a `deriveKey` effect asks for stays in the core (SWR-MG-32 (b)): the result carries its handle, the
            // core uses it in the turn that reads the result, and it is released as soon as that turn is over, whether the
            // turn answered or threw.
            val held = arrayOfNulls<BundleKey>(1)
            try {
                val result = perform(effect, host, secret, keys, store, files, link, random, clock, secretProvider, held, keyFor)
                answer = ask("flow") { put("flow", flow); put("state", turn["state"]!!); put("result", result) }
                latest(answer)
            } finally {
                held[0]?.destroy()
            }
        }
        error("The $flow flow did not end in $maxTurns turns")
    }

    /**
     * The locale key that words each reason, rejected secret, storage-check result and item (SWR-MG-03), from the core, so no
     * platform spells one its own way. Groups: `reasons`, `secret`, `probe`, `items`; each maps a code to a key.
     */
    fun messageKeys(): JsonObject = ask("messageKeys")

    /** What a kind carries, leaves out, never moves and has not sorted yet, as item codes (SWR-MG-01, SWR-MG-03). */
    fun inventory(kind: String): JsonObject = ask("inventory") { put("kind", kind) }

    /** The pairing code's digits, life and tries: `{digits, lifetimeSeconds, tries, randomBytes}` (SWR-MG-10). */
    fun pairingPolicy(): JsonObject = ask("pairingPolicy")

    /** How a waiting phone is found on the local network: `{port, probe, reply}` (SWR-MG-10). */
    fun linkDiscovery(): JsonObject = ask("linkDiscovery")

    /** A pairing code from [random] bytes (as many as the policy says). */
    fun pairingCode(random: ByteArray): String = ask("pairingCode") { put("bytes", random.toHex()) }["code"]!!.jsonPrimitive.content

    /** The digits of a code a person typed, in any grouping, or null if it is not eight of them. */
    fun parsePairingCode(text: String): String? =
        ask("pairingParse") { put("text", text) }.takeIf { it["ok"]!!.jsonPrimitive.content == "true" }?.get("code")?.jsonPrimitive?.content

    /** The object names the core uses, for a host that releases a claim on the person's explicit act (SWR-MG-07). */
    fun objectNames(): JsonObject = ask("objectNames")

    /** The object the bundle of the warranty owner with this [id] is, or null for text that is not an id (`REQ-SHDR-10` (s)). */
    fun ownerBundleName(id: String): String? = ask("ownerBundleName") { put("id", id) }["name"]!!.jsonPrimitive.contentOrNull

    /**
     * SWR-MG-12: check an account on throwaway objects that hold no user data. The
     * result is `{result, failedOperation?, ops}`.
     */
    suspend fun probe(store: ObjectStore, bundleBytes: Long, host: MigrationHost, random: RandomSource = SystemRandomSource): JsonObject =
        run("probe", buildJsonObject { put("bundleBytes", bundleBytes) }, host, store = store, random = random)

    private fun ask(op: String, build: kotlinx.serialization.json.JsonObjectBuilder.() -> Unit = {}): JsonObject =
        NppsCore.migration(buildJsonObject { put("op", op); build() })

    private fun strings(a: JsonElement?): List<String> = a?.jsonArray?.map { it.jsonPrimitive.content } ?: emptyList()

    private suspend fun perform(
        e: JsonObject,
        host: MigrationHost,
        secret: BundleSecret?,
        keys: KeyValueStore?,
        store: ObjectStore?,
        files: FileStore?,
        link: Link?,
        random: RandomSource,
        clock: () -> Long,
        secretProvider: (suspend (JsonObject) -> BundleSecret?)?,
        held: Array<BundleKey?>,
        keyFor: ((JsonObject) -> BundleKey?)? = null,
    ): JsonObject = when (val type = e["type"]!!.jsonPrimitive.content) {
        // The pairing code's expiry reads the platform clock (SWR-MG-10).
        "now" -> buildJsonObject { put("seconds", clock()) }
        "random" -> {
            buildJsonObject { put("bytes", randomBytes(random, e["bytes"]!!).toHex()) }
        }
        "deriveKey" -> {
            val kdf = e["kdf"]!!.jsonObject
            val key = if (keyFor != null) {
                keyFor(kdf) ?: throw IllegalStateException("the kept backup key does not open, or was made under another kdf")
            } else {
                // A restore over a link learns how the key was made only from the bundle on the other phone, so it asks for the
                // secret now (SWR-MG-05); a provider that returns null is the person declining.
                val given = secret ?: secretProvider?.invoke(kdf) ?: throw SecretDeclined()
                try { BundleKeyDerivation.deriveKey(given, kdf) } finally { if (secret == null) given.destroy() }
            }
            held[0] = key
            buildJsonObject { put("key", key.ref()) }
        }
        "readKeys" -> if (keys == null) host.perform(e) else buildJsonObject {
            put("values", buildJsonObject { strings(e["keys"]).forEach { k -> keys.getString(k)?.let { put(k, JsonPrimitive(it)) } } })
        }
        "writeKeys" -> if (keys == null) host.perform(e) else {
            val remove = strings(e["remove"])
            val set = e["set"]!!.jsonObject.mapValues { (_, v) -> v.jsonPrimitive.content }
            if (e["durable"]?.jsonPrimitive?.booleanOrNull == true) {
                buildJsonObject { put(if (writeDurably(keys, remove, set)) "ok" else "failed", true) }
            } else {
                write(keys, remove, set)
                buildJsonObject { put("ok", true) }
            }
        }
        "objectGet", "objectPut", "objectCreate", "objectDelete", "objectList", "objectSpace" ->
            if (store == null) host.perform(e) else performObject(type, e, store)
        "linkSend", "linkRecv" -> if (link == null) host.perform(e) else performLink(type, e, link)
        "listFiles", "overwriteFile", "syncFile", "deleteFile" -> if (files == null) host.perform(e) else performFile(type, e, files, random)
        else -> host.perform(e)
    }

    private fun write(keys: KeyValueStore, remove: List<String>, set: Map<String, String>) {
        remove.forEach { keys.remove(it) }
        set.forEach { (key, value) -> keys.putString(key, value) }
    }

    /**
     * Write, and answer whether it is in storage, so that a run which starts after this one was ended reads it (SWR-MG-08). A store may
     * go on answering with a value it could not write: what was there is put back, or this run would act on what the next one never finds.
     */
    private fun writeDurably(keys: KeyValueStore, remove: List<String>, set: Map<String, String>): Boolean {
        val before = (remove + set.keys).associateWith { keys.getString(it) }
        return try {
            write(keys, remove, set)
            keys.sync()
            true
        } catch (ignored: Exception) {
            before.forEach { (key, value) -> runCatching { if (value == null) keys.remove(key) else keys.putString(key, value) } }
            false
        }
    }

    /** One link call. A link that breaks is reported to the core as failed; the core decides what that means (SWR-MG-11). */
    private suspend fun performLink(type: String, e: JsonObject, link: Link): JsonObject = try {
        if (type == "linkSend") {
            link.send(e["frame"]!!.jsonPrimitive.content.hexToBytes())
            buildJsonObject { put("ok", true) }
        } else {
            buildJsonObject { put("chunk", link.receive()?.let { JsonPrimitive(it.toHex()) } ?: JsonNull) }
        }
    } catch (ex: Exception) {
        if (ex is kotlin.coroutines.cancellation.CancellationException) throw ex
        buildJsonObject { put("failed", true) }
    }

    /**
     * SWR-MG-10: serve this phone's migration objects from [store] to the phone on the other end of [link], until it closes,
     * once that phone has proved it knows the [offer]'s code. Returns `{ok, reason, paired, triesLeft}`: the host keeps the
     * offer across connections and passes `triesLeft` back in, and ends it when `paired` or when no tries are left.
     */
    suspend fun serve(
        link: Link,
        store: ObjectStore,
        offer: PairingOffer,
        random: RandomSource = SystemRandomSource,
        clock: () -> Long = ::epochSeconds,
    ): JsonObject = run("serve", buildJsonObject { put("pairing", offer.toJson()) }, NoHost, store = store, link = link, random = random, clock = clock)

    private object NoHost : MigrationHost {
        override suspend fun perform(effect: JsonObject): JsonObject = error("a serving phone is asked for no host effect")
    }

    private fun randomBytes(random: RandomSource, count: JsonElement): ByteArray {
        val n = count.jsonPrimitive.content.toInt()
        val bytes = random.nextBytes(n)
        require(bytes.size == n) { "The random source gave ${bytes.size} bytes, not $n" }
        return bytes
    }

    /** One file call of the clear. A call that throws is reported to the core as failed, and the clear stops at that step (SWR-MG-06). */
    private suspend fun performFile(type: String, e: JsonObject, files: FileStore, random: RandomSource): JsonObject {
        val path = e["path"]?.jsonPrimitive?.content ?: ""
        return try {
            when (type) {
                "listFiles" -> buildJsonObject {
                    put("files", buildJsonArray {
                        files.list().forEach { f -> add(buildJsonObject { put("path", f.path); put("size", f.size) }) }
                    })
                }
                "overwriteFile" -> {
                    // The random bytes are made here, so they never cross into the core, which has no use for them.
                    val fresh = randomBytes(random, e["random"]!!)
                    val run = ByteArray(e["length"]!!.jsonPrimitive.content.toInt())
                    for (at in run.indices step fresh.size) fresh.copyInto(run, at, 0, minOf(fresh.size, run.size - at))
                    files.write(path, e["offset"]!!.jsonPrimitive.content.toLong(), run)
                    buildJsonObject { put("ok", true) }
                }
                "syncFile" -> { files.sync(path); buildJsonObject { put("ok", true) } }
                else -> { files.delete(path); buildJsonObject { put("ok", true) } }
            }
        } catch (ex: Exception) {
            if (ex is kotlin.coroutines.cancellation.CancellationException) throw ex
            buildJsonObject { put("failed", true) }
        }
    }

    /** One object call. A call that throws is reported to the core as failed; the core decides what that means (SWR-MG-11). */
    private suspend fun performObject(type: String, e: JsonObject, store: ObjectStore): JsonObject {
        val name = e["name"]?.jsonPrimitive?.content ?: ""
        return try {
            when (type) {
                "objectGet" -> buildJsonObject { put("data", store.get(name)?.let { JsonPrimitive(it.toHex()) } ?: JsonNull) }
                "objectPut" -> { store.put(name, e["data"]!!.jsonPrimitive.content.hexToBytes()); buildJsonObject { put("ok", true) } }
                "objectCreate" -> buildJsonObject { put("created", store.createIfAbsent(name, e["data"]!!.jsonPrimitive.content.hexToBytes())) }
                "objectDelete" -> { store.delete(name); buildJsonObject { put("ok", true) } }
                "objectList" -> buildJsonObject { put("names", buildJsonArray { store.list(e["prefix"]!!.jsonPrimitive.content).forEach { add(it) } }) }
                else -> buildJsonObject { put("bytes", store.freeSpace()?.let { JsonPrimitive(it) } ?: JsonNull) }
            }
        } catch (ex: Exception) {
            if (ex is kotlin.coroutines.cancellation.CancellationException) throw ex
            buildJsonObject { put("failed", true) }
        }
    }
}
