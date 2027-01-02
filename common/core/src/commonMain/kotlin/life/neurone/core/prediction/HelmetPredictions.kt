package life.neurone.core.prediction

import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.toHex
import life.neurone.core.protocol.GattSizes

/** Which kind of part a predicted fault is for, and with it which of [PredictedFault]'s places is set. */
enum class PredictedPart { HELMET, SOCKET, PORT, MODULE }

/**
 * One fault the fleet predicts for the connected helmet, as the helmet's own set gives it (`NP-SW-001` §6.3.11). It names a part
 * and a fault and nothing else: the fleet sends no date, count or horizon (`REQ-SHDR-27` (c)), so there is none to show.
 *
 * A module is resolved by the helmet, which alone can: [socket] is where it is fitted now, [unfittedUid] names one that is not
 * fitted, and with neither the helmet does not know it (`REQ-FWHUB-143`).
 */
data class PredictedFault(
    val part: PredictedPart,
    val partType: String,
    val faultType: String,
    /** The socket's number, for a socket and for a module fitted now. */
    val socket: Int? = null,
    /** The accessory slot, for a port. */
    val slot: Int? = null,
    /** The module's UID in hex, for a module not fitted now. */
    val unfittedUid: String? = null,
    /** The fleet's name for a module, which tells two modules' predictions apart. */
    val moduleRef: String? = null,
) {
    /** What this prediction is, for keeping count of its snoozes: the part and the fault, not where a module sits today. */
    internal val identity: String
        get() = listOf(part.name, moduleRef ?: (slot ?: socket)?.toString().orEmpty(), partType, faultType).joinToString("\u001f")
}

/**
 * The connected helmet's set of predicted faults, as the helmet holds it (`SWR-PF-02`). [received] is false when no list ever
 * reached the helmet, which is not the same as an empty one (`SWR-PF-05` (c)).
 */
data class HelmetPredictionSet(val received: Boolean, val faults: List<PredictedFault>) {
    companion object {
        /** The set in the helmet's form (`NP-HELMET-PREDICTIONS-V1`), or null when it cannot be read whole. */
        fun parse(set: ByteArray): HelmetPredictionSet? = asked {
            val r = NppsCore.migration(buildJsonObject { put("op", "helmetPredictionsDecode"); put("set", set.toHex()) })
            HelmetPredictionSet(r["received"]!!.jsonPrimitive.boolean, r["entries"]!!.jsonArray.map { fault(it.jsonObject) })
        }

        private fun fault(e: JsonObject): PredictedFault {
            fun text(key: String) = e[key]?.jsonPrimitive?.content
            fun number(key: String) = e[key]?.jsonPrimitive?.int
            return PredictedFault(
                part = PredictedPart.valueOf(text("kind")!!),
                partType = text("partType")!!,
                faultType = text("faultType")!!,
                socket = number("socket") ?: number("fittedSocket"),
                slot = number("slot"),
                unfittedUid = text("unfittedUid"),
                moduleRef = text("moduleRef"),
            )
        }
    }
}

/** The fleet's list as it comes in the answer to an upload (`NP-PREDICTIONS-V1`, `SWR-PF-01` (b)). */
object PredictionList {
    /** Whether [list] can be read whole. The app passes a list on to the helmet as it came, and only then. */
    fun isWhole(list: ByteArray): Boolean = asked {
        NppsCore.migration(buildJsonObject { put("op", "predictionsDecode"); put("list", list.toHex()) })
    } != null
}

/** What the shared core answers, or null when it refuses the bytes. */
private fun <T : Any> asked(ask: () -> T): T? = try {
    ask()
} catch (e: IllegalArgumentException) {
    null
}

/**
 * Joins the pages the helmet serves its set in (PREDICTED_FAULTS, `REQ-FWHUB-150` (d)). Each page carries the CRC-32 and length of
 * the whole set, so a page of another set is seen: the helmet replaced its set part way through, and the read starts again. It
 * starts again once; a set that changes a second time waits for the next connection, which reads it afresh.
 */
class PredictionPages {
    /** What to do after a page. */
    sealed interface Next {
        /** Select [page] and read it. */
        data class Read(val page: Int) : Next

        /** Every page is here and they are the set they say they are. */
        class Done(val set: ByteArray) : Next

        /** Not pages of a set. Nothing more is read on this connection. */
        data object Stop : Next
    }

    private var crc = 0L
    private var total = 0
    private var got = ByteArray(0)
    private var page = 0
    private var restarted = false

    fun accept(value: ByteArray): Next {
        if (value.size <= HEADER || value.size > GattSizes.PREDICTED_FAULTS_LEN) return Next.Stop
        val body = value.copyOfRange(HEADER, value.size)
        val thisCrc = value.le(0, 4)
        val thisTotal = value.le(4, 2).toInt()
        val thisPage = value.le(6, 2).toInt()
        if (thisPage == 0) {
            crc = thisCrc
            total = thisTotal
            got = ByteArray(0)
            page = 0
        } else if (thisCrc != crc || thisTotal != total || thisPage != page) {
            if (restarted) return Next.Stop
            restarted = true
            return Next.Read(0)
        }
        got += body
        if (got.size < total) {
            // Every page but the last is full, so a short one here would never end.
            if (body.size != GattSizes.PREDICTED_FAULTS_PAGE_BYTES) return Next.Stop
            page++
            return Next.Read(page)
        }
        return if (got.size == total && crc32(got) == crc) Next.Done(got) else Next.Stop
    }

    private companion object {
        const val HEADER = GattSizes.PREDICTED_FAULTS_LEN - GattSizes.PREDICTED_FAULTS_PAGE_BYTES

        fun ByteArray.le(at: Int, bytes: Int): Long = (0 until bytes).sumOf { (this[at + it].toLong() and 0xFF) shl (8 * it) }

        /** CRC-32 (IEEE 802.3, reflected), a check that pages belong together and not a protection of them: the link is encrypted. */
        fun crc32(data: ByteArray): Long {
            var c = 0xFFFFFFFFL
            for (b in data) {
                c = c xor (b.toLong() and 0xFF)
                repeat(8) { c = if (c and 1L != 0L) (c ushr 1) xor 0xEDB88320L else c ushr 1 }
            }
            return c xor 0xFFFFFFFFL
        }
    }
}
