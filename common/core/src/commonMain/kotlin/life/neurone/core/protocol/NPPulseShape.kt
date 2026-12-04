package life.neurone.core.protocol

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
)
