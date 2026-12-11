package life.neurone.core.analytics

import kotlin.concurrent.Volatile
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.long
import kotlinx.serialization.json.put
import life.neurone.core.common.KeyValueStore
import life.neurone.core.data.hexToBytes
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpTransport
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.epochSeconds
import life.neurone.core.platform.toHex

/**
 * Which gateway key the next fleet upload is sealed to (`NP-INFRA-001` §3.3c; `REQ-SHDR-20`; `OI-FLEET-01` (d)).
 *
 * The gateway's key can change without an app release: NeurOne signs a list of the gateway's key configurations with an
 * offline key, the relay carries it (`GET /keys`), and the phone takes a list only if it verifies, in the shared core
 * (`ohttpKeyListOpen`, `CLAUDE.md` §22), under the public half this build carries ([FleetConfig.KEY_LIST_PUBLIC_KEY_HEX]).
 * The relay can withhold the list, or serve an old one inside its window, but cannot hand the phone a key of its own.
 *
 * - **Refresh**: before an upload, when the list held was fetched [REFRESH_INTERVAL_SECONDS] ago or more, or none is held.
 *   The fetch goes through the relay over the upload's own transport (the relay's pins), never to the gateway, so the
 *   gateway never sees the phone's address. A list that has expired, or is older than the one held (a replay), is refused.
 * - **Cache**: the last good list is kept in [store] with the time it was fetched, sealed as the store seals every key, and
 *   verified again when read back. A store that cannot be read or written (a locked run) costs only the cache: the list
 *   fetched in this run is still used.
 * - **Fallback**: with no list held, or the one held past its `notAfter`, the key configuration this build carries is used.
 *   A list that cannot be fetched or does not verify changes nothing else.
 *
 * With no key-list public key configured, nothing is fetched and the build's key is always used, as before.
 */
class FleetKeyList(
    private val transport: HttpTransport,
    /** Where the last good list is kept; `null` keeps it for this run only. */
    private val store: KeyValueStore?,
    private val publicKeyHex: String = FleetConfig.KEY_LIST_PUBLIC_KEY_HEX,
    private val keysUrl: String = FleetConfig.KEYS_URL,
    private val now: () -> Long = ::epochSeconds,
) {
    private class Held(val list: ByteArray, val fetchedAt: Long, val issued: Long, val notAfter: Long, val keyConfig: String)

    @Volatile
    private var held: Held? = null

    @Volatile
    private var readBack = false

    /**
     * The key configuration to seal the next upload to: the held list's first usable one while the list has not expired,
     * otherwise [built], the configuration this build carries. Fetches the list first when one is due.
     */
    suspend fun keyConfig(built: String): String {
        if (publicKeyHex.isEmpty()) return built
        val t = now()
        if (!readBack) {
            readBack = true
            held = readStored()
        }
        val h = held
        if (h == null || t - h.fetchedAt >= REFRESH_INTERVAL_SECONDS || t < h.fetchedAt) refresh(t, h)
        return held?.takeIf { t <= it.notAfter }?.keyConfig ?: built
    }

    private suspend fun refresh(t: Long, current: Held?) {
        val answer = try {
            transport.post(HttpRequest(keysUrl, emptyMap(), ByteArray(0), method = "GET"))
        } catch (e: Exception) {
            if (e is kotlin.coroutines.cancellation.CancellationException) throw e
            null
        } ?: return
        if (answer.status != 200 || answer.body.isEmpty()) return
        val opened = open(answer.body, t, current?.issued) ?: return
        val next = Held(answer.body, t, opened.first, opened.second, opened.third)
        held = next
        try {
            store?.putString(STORE_KEY, "$FORMAT\t${next.fetchedAt}\t${next.list.toHex()}")
        } catch (e: Exception) {
            // A store that cannot be written (a locked run) keeps the list for this run only.
        }
    }

    /** The list kept by an earlier run, verified again; its expiry is checked at each use, not here. */
    private fun readStored(): Held? {
        val text = try {
            store?.getString(STORE_KEY)
        } catch (e: Exception) {
            null
        } ?: return null
        val parts = text.split('\t')
        if (parts.size != 3 || parts[0] != FORMAT) return null
        val fetchedAt = parts[1].toLongOrNull() ?: return null
        val list = runCatching { parts[2].hexToBytes() }.getOrNull() ?: return null
        val opened = open(list, null, null) ?: return null
        return Held(list, fetchedAt, opened.first, opened.second, opened.third)
    }

    /** (issued, notAfter, key configuration) of a list that verifies under the build's key, or `null`. */
    private fun open(list: ByteArray, t: Long?, newestIssued: Long?): Triple<Long, Long, String>? = try {
        val r = NppsCore.migration(
            buildJsonObject {
                put("op", "ohttpKeyListOpen")
                put("list", list.toHex())
                put("publicKey", publicKeyHex)
                t?.let { put("now", it) }
                newestIssued?.let { put("newestIssued", it) }
            },
        )
        Triple(r["issued"]!!.jsonPrimitive.long, r["notAfter"]!!.jsonPrimitive.long, r["keyConfig"]!!.jsonPrimitive.content)
    } catch (e: IllegalArgumentException) {
        null
    }

    companion object {
        /**
         * How long a fetched list is used before the next upload fetches again: 24 hours. No derivation (`UC-336`): it is how
         * late a phone that uploads learns of a rotation or of a key withdrawn after a compromise, so `NP-INFRA-001` §3.3c's
         * rotation waits at least this long plus the list's own window before removing a key.
         */
        const val REFRESH_INTERVAL_SECONDS: Long = 24 * 3600

        /** The stored value: `v1`, the fetch time and the list, tab-separated. A per-install key (`migration-keys.json`). */
        const val STORE_KEY = "np.fleet.key-list"
        private const val FORMAT = "v1"
    }
}
