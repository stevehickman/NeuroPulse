package life.neurone.core.protocol

import life.neurone.core.npps.toNppsCoreJson

/**
 * A pulse shape (NP-NPPS-REF-001 §7b): how an isochronic tone's carrier is gated. Mirrors the core's parsed `pulse_shape` block.
 *
 * The figures are the shape's identity (the core hashes them, REQ-NPPS-36); name, description, author and source are labels.
 * Exactly one of [rampMs] and [rampPercent] is set. [creatorKey] and [signature] are the creator's Ed25519 public key and
 * signature over the hash (REQ-NPPS-37); a shape with neither is the person's own or shipped, and one that arrives without
 * them is refused at import.
 */
data class NPPulseShapeDefinition(
    val name: String,
    val dutyPercent: Double,
    val rampMs: Double? = null,
    val rampPercent: Double? = null,
    /** `raised_cosine` or `linear`. */
    val curve: String,
    val id: String? = null,
    val description: String? = null,
    val author: String? = null,
    val source: String? = null,
    val creatorKey: String? = null,
    val signature: String? = null,
) {
    companion object {
        /** The two curves the grammar has. */
        const val CURVE_RAISED_COSINE = "raised_cosine"
        const val CURVE_LINEAR = "linear"
    }
}

/** What the shared core says of a shape: its identity and its waveform. The rules are the core's, once (REQ-NPPS-38). */
object NPPulseShapes {
    private fun call(op: String, shape: NPPulseShapeDefinition, extra: kotlinx.serialization.json.JsonObjectBuilder.() -> Unit = {}) =
        life.neurone.core.npps.NppsCore.library(kotlinx.serialization.json.buildJsonObject {
            put("op", kotlinx.serialization.json.JsonPrimitive(op))
            put("shape", shape.toNppsCoreJson())
            extra()
        })

    /** The shape's content hash (64 hex digits): what a protocol pins when it names the shape. Refused (an [IllegalArgumentException]) for a shape the core cannot render. */
    fun hash(shape: NPPulseShapeDefinition): String =
        call("shapeHash", shape)["hash"]!!.let { (it as kotlinx.serialization.json.JsonPrimitive).content }

    /** The envelope, 0 to 1, at [points] samples over one period at [rateHz] (2 to 4096 points). */
    fun preview(shape: NPPulseShapeDefinition, rateHz: Double, points: Int): List<Double> =
        (call("shapePreview", shape) {
            put("rateHz", kotlinx.serialization.json.JsonPrimitive(rateHz))
            put("points", kotlinx.serialization.json.JsonPrimitive(points))
        }["samples"] as kotlinx.serialization.json.JsonArray).map { (it as kotlinx.serialization.json.JsonPrimitive).content.toDouble() }
}
