package life.neurone.core.migration

import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonNull
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.data.hexToBytes
import life.neurone.core.data.toHex

/**
 * SWR-MG-06, SWR-MG-09: the old phone's clear steps that are the platform's own. The core runs the rest itself through the key
 * store (the last paired helmet id, every key the lists name, the cleared marker, and the record that the clear has begun), so an app
 * writes only these two: `destroyEncryptionKey` and `forgetPairingRecord`. The files' overwrite is the core's, over a [FileStore].
 * A clear that stopped is finished from its first step, so each is safe to run again. Returns true when the step finished.
 */
interface ClearActions {
    suspend fun run(step: String): Boolean

    /** Whether the platform would not remove a key, past which an erase goes on (SWR-MG-17 (d)). */
    val keyKept: Boolean get() = false
}

/**
 * The [MigrationHost] for this app: the effects the driver ([MigrationFlow]) does not answer itself. These are the
 * items stored another way ([MigrationItemStore]), a route the app writes itself ([BackupRoute]) and the platform's clear steps
 * ([ClearActions]). A route that is an object store needs none of the route effects: pass it to [MigrationFlow.run] as `store`.
 */
class StandardMigrationHost(
    adapters: List<MigrationItemStore> = emptyList(),
    private val route: BackupRoute? = null,
    private val actions: ClearActions? = null,
) : MigrationHost {
    private val byItem = adapters.associateBy { it.item }

    /** The names of the items this host stores another way: the flow's `hostItems` param. */
    val hostItems: List<String> = byItem.keys.toList()

    private fun strings(a: JsonElement?): List<String> = a?.jsonArray?.map { it.jsonPrimitive.content } ?: emptyList()
    private fun typed(): BackupRoute = route ?: error("this host has no BackupRoute; the route is an object store the core drives")

    override suspend fun perform(effect: JsonObject): JsonObject = when (val type = effect["type"]!!.jsonPrimitive.content) {
        "readItems" -> buildJsonObject {
            put("items", buildJsonObject {
                strings(effect["names"]).forEach { n -> byItem[n]?.export()?.let { put(n, it) } }
            })
        }
        "applyItem" -> {
            byItem[effect["name"]!!.jsonPrimitive.content]!!.import(effect["value"]!!)
            buildJsonObject { put("ok", true) }
        }
        "getBundle" -> buildJsonObject { put("bundle", typed().getBundle()?.let { JsonPrimitive(it.toHex()) } ?: JsonNull) }
        "putBundle" -> {
            typed().putBundle(effect["bundle"]!!.jsonPrimitive.content.hexToBytes())
            buildJsonObject { put("ok", true) }
        }
        "readClaim" -> buildJsonObject { put("claim", typed().readClaim() ?: JsonNull) }
        "releaseClaim" -> {
            typed().releaseClaim()
            buildJsonObject { put("ok", true) }
        }
        "createClaim" -> buildJsonObject { put("created", typed().createClaimIfAbsent(effect["claim"]!!.jsonObject)) }
        "writeConfirmation" -> {
            typed().writeConfirmation(effect["confirmation"]!!.jsonObject)
            buildJsonObject { put("ok", true) }
        }
        "readConfirmation" -> buildJsonObject { put("confirmation", typed().readConfirmation() ?: JsonNull) }
        // A host with no FileStore holds no files of its own for the clear to overwrite.
        "listFiles" -> buildJsonObject { put("files", kotlinx.serialization.json.JsonArray(emptyList())) }
        "runClearStep" -> buildJsonObject {
            put("ok", actions!!.run(effect["step"]!!.jsonPrimitive.content))
            put("keyKept", actions.keyKept)
        }
        else -> error("unknown effect '$type'")
    }
}
