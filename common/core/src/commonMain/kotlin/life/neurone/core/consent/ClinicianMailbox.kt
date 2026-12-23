package life.neurone.core.consent

import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.long
import kotlinx.serialization.json.put
import life.neurone.core.data.RandomSource
import life.neurone.core.models.GrantMailbox
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.toHex

// The device half of the T2 sealed mailbox (`NP-API-001` §3.0; `docs/reference/consent-engine.md` `REQ-CONSENT-30` to
// `REQ-CONSENT-32`; the principal, 2026-12-08, `OI-PRIV-100` option B). The sealing, the signatures and the forms are the core's
// (`common/npps-core/src/mailbox.rs`, `CLAUDE.md` §22); this file only moves a grant's seed to the core as a secret beside the
// request and turns the answers into a [GrantMailbox]. When a grant may use its mailbox is [ConsentStore]'s to decide.

/** One message for the server: the queue it goes on and the sealed bytes (hex), and how much of the backlog went in. */
class SealedMailboxMessage(val queue: String, val sealed: String, val taken: Int) {
    override fun toString(): String = "SealedMailboxMessage(<redacted>)"
}

/** One message from the clinician, opened: its number and what it carried. */
class OpenedMailboxMessage(val sequence: Long, val chunk: ByteArray) {
    override fun toString(): String = "OpenedMailboxMessage(<redacted>)"
}

/** What the host needs to delete a grant's two queues: the identifiers and the person's capabilities for them. */
class MailboxClosing(val grantId: String, val toClinicianQueue: String, val toPersonQueue: String, val toClinicianCapability: String, val toPersonCapability: String) {
    override fun toString(): String = "MailboxClosing(<redacted>)"
}

object ClinicianMailbox {

    private val layout: JsonObject by lazy { NppsCore.migration(buildJsonObject { put("op", "mailboxLayout") }) }

    /** The size of every sealed message, in bytes (the core's figure, `UC-260`). */
    val messageBytes: Int get() = layout["messageBytes"]!!.jsonPrimitive.int

    /** The most of a backlog one message carries. */
    val maxChunkBytes: Int get() = layout["maxChunkBytes"]!!.jsonPrimitive.int

    /** Whether [offer] is exactly a clinician's code, as scanned. */
    fun isOffer(offer: String): Boolean =
        NppsCore.migration(buildJsonObject { put("op", "mailboxOfferRead"); put("offer", offer) })["ok"]!!.jsonPrimitive.boolean

    /**
     * Make the grant's mailbox from the clinician's code [offer]: a fresh seed, two fresh queues and two fresh capabilities, and the
     * reply sealed to the clinician. Null if [offer] is not a clinician's code. [expiresAtDay] is the grant's expiry, which the reply
     * tells the clinician's tool.
     */
    fun open(offer: String, expiresAtDay: String, random: RandomSource): GrantMailbox? {
        val read = NppsCore.migration(buildJsonObject { put("op", "mailboxOfferRead"); put("offer", offer) })
        if (!read["ok"]!!.jsonPrimitive.boolean) return null
        val seed = random.nextBytes(32)
        val entropy = random.nextBytes(32)
        val toClinician = random.nextBytes(16).toHex()
        var toPerson = random.nextBytes(16).toHex()
        while (toPerson == toClinician) toPerson = random.nextBytes(16).toHex()
        val capC = random.nextBytes(32).toHex()
        val capP = random.nextBytes(32).toHex()
        val seedHex = seed.toHex()
        try {
            val reply = NppsCore.migrationSecret(
                buildJsonObject {
                    put("op", "mailboxReplySeal"); put("seed", NppsCore.secretRef(0)); put("offer", offer)
                    put("toClinicianQueue", toClinician); put("toPersonQueue", toPerson)
                    put("toClinicianCapability", capC); put("toPersonCapability", capP)
                    put("expiresAtDay", expiresAtDay); put("entropy", NppsCore.secretRef(1))
                },
                listOf(seed, entropy),
            )
            return GrantMailbox(
                seed = seedHex,
                clinicianSealPublicKey = read["sealPublicKey"]!!.jsonPrimitive.content,
                clinicianSignPublicKey = read["signPublicKey"]!!.jsonPrimitive.content,
                handshakeId = reply.answer["handshakeId"]!!.jsonPrimitive.content,
                pendingReply = reply.answer["sealed"]!!.jsonPrimitive.content,
                toClinicianQueue = toClinician,
                toPersonQueue = toPerson,
                toClinicianCapability = capC,
                toPersonCapability = capP,
            )
        } finally {
            seed.fill(0)
            entropy.fill(0)
        }
    }

    /** Seal the next message to the clinician from [backlog]: as much as fits goes in, and the rest waits (`REQ-CONSENT-32` (c)). */
    fun seal(mailbox: GrantMailbox, backlog: ByteArray, random: RandomSource): SealedMailboxMessage {
        val seed = mailbox.seed.hexBytes()
        val entropy = random.nextBytes(32)
        try {
            val r = NppsCore.migrationSecret(
                buildJsonObject {
                    put("op", "mailboxSeal"); put("seed", NppsCore.secretRef(0))
                    put("recipientSealPublicKey", mailbox.clinicianSealPublicKey); put("queue", mailbox.toClinicianQueue)
                    put("sequence", mailbox.nextSequence); put("backlog", backlog.toHex()); put("entropy", NppsCore.secretRef(1))
                },
                listOf(seed, entropy),
            )
            return SealedMailboxMessage(mailbox.toClinicianQueue, r.answer["sealed"]!!.jsonPrimitive.content, r.answer["taken"]!!.jsonPrimitive.int)
        } finally {
            seed.fill(0)
            entropy.fill(0)
        }
    }

    /** Open a message from the clinician on the grant's own queue; null if it is not one, signed by the key scanned in the room. */
    fun open(mailbox: GrantMailbox, sealed: String): OpenedMailboxMessage? {
        val seed = mailbox.seed.hexBytes()
        try {
            val r = NppsCore.migrationSecret(
                buildJsonObject {
                    put("op", "mailboxOpen"); put("seed", NppsCore.secretRef(0))
                    put("senderSignPublicKey", mailbox.clinicianSignPublicKey); put("queue", mailbox.toPersonQueue); put("sealed", sealed)
                },
                listOf(seed),
            )
            if (!r.answer["ok"]!!.jsonPrimitive.boolean) return null
            return OpenedMailboxMessage(r.answer["sequence"]!!.jsonPrimitive.long, r.answer["chunk"]!!.jsonPrimitive.content.hexBytes())
        } finally {
            seed.fill(0)
        }
    }

    private fun String.hexBytes(): ByteArray = ByteArray(length / 2) { i -> substring(2 * i, 2 * i + 2).toInt(16).toByte() }
}
