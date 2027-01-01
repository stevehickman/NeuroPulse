package life.neurone.core.profile

import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.intOrNull
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.secureRandomBytes

/**
 * The patient salt card (`NP-FW-EMMC-002` §C.8.10; `REQ-EMMC2-13` to `REQ-EMMC2-15`; the user, 2026-12-20, `OI-PRIV-34`).
 *
 * A patient who unlocks with a passphrase on a clinic's tablet carries their phone salts for every helmet they are enrolled on, on
 * one card issued beside their recovery code. Every byte of the card is the shared core's (`salt_card.rs`, `CLAUDE.md` §22): this
 * file only hands it bytes and takes bytes back, so the card, the card key, every salt and the camera's picture are arrays the
 * caller clears, never text (`SWR-MG-32`).
 *
 * **The clinic keeps nothing** (`REQ-EMMC2-15`). A card read at a session lives in a [Session], which nothing writes to any store,
 * and which is cleared when the profile closes, when the link ends, and when the app leaves the foreground. The camera, the printer
 * and the screens that call this are not built (§C.8.10.6).
 */
object NPSaltCard {
    /** What a card refusal shows the person: a key, never text (`CLAUDE.md` §17). */
    fun messageKey(reason: String): String = when (reason) {
        "no_entry" -> "SALT_CARD_NO_ENTRY"
        "full" -> "SALT_CARD_FULL"
        else -> "SALT_CARD_UNREADABLE"
    }

    /** What the person is told before a card is issued, and agrees to (§C.8.10.5). */
    const val ISSUE_CONSENT_KEY: String = "SALT_CARD_ISSUE_CONSENT"

    /** A card, or why there is none. [card] is the caller's to clear (or hand to a [Session], which clears it). */
    class CardResult(val card: ByteArray?, val reason: String?, val entries: Int) {
        val ok: Boolean get() = card != null
        override fun toString(): String = if (ok) "CardResult($entries entries, <redacted>)" else "CardResult($reason)"
    }

    private fun cardResult(answer: NppsCore.SecretAnswer): CardResult {
        val a = answer.answer
        val card = NppsCore.secretAt(answer, "card")
        return if (a["ok"]?.jsonPrimitive?.content == "true" && card != null) {
            CardResult(card.copyOf(), null, a["entries"]?.jsonPrimitive?.intOrNull ?: 0).also { answer.clear() }
        } else {
            answer.clear()
            CardResult(null, a["reason"]?.jsonPrimitive?.content ?: "malformed", 0)
        }
    }

    /** A new, empty card under a card key drawn here from the platform's CSPRNG ([random] only for tests). */
    fun issue(random: (Int) -> ByteArray = ::secureRandomBytes): CardResult {
        val key = random(16)
        try {
            return cardResult(NppsCore.migrationSecret(buildJsonObject { put("op", "saltCardNew"); put("cardKey", NppsCore.secretRef(0)) }, listOf(key)))
        } finally {
            key.fill(0)
        }
    }

    /** The edits of §C.8.10.4. [salt], when the action takes one, is the caller's to clear. */
    enum class Edit(val action: String) { RECORD_CREATED("recordCreated"), STAGE_CHANGE("stageChange"), CONFIRM("confirm"), ABANDON_CHANGE("abandonChange"), FORGET_HELMET("forgetHelmet") }

    fun edit(card: ByteArray, edit: Edit, serialHex: String, profileIdHex: String? = null, salt: ByteArray? = null): CardResult {
        val secrets = mutableListOf(card)
        val request = buildJsonObject {
            put("op", "saltCardEdit"); put("action", edit.action); put("card", NppsCore.secretRef(0)); put("serial", serialHex)
            if (profileIdHex != null) put("profileId", profileIdHex)
            if (salt != null) { secrets += salt; put("salt", NppsCore.secretRef(1)) }
        }
        return cardResult(NppsCore.migrationSecret(request, secrets))
    }

    /** The card's QR code: [modules] holds `size * size` bytes, 1 dark, 0 light, without the quiet zone. Clear it once printed. */
    class Qr(val size: Int, val modules: ByteArray) {
        fun isDark(x: Int, y: Int): Boolean = modules[y * size + x].toInt() == 1
        fun clear() = modules.fill(0)
    }

    fun qr(card: ByteArray): Qr? {
        val answer = NppsCore.migrationSecret(buildJsonObject { put("op", "saltCardQr"); put("card", NppsCore.secretRef(0)) }, listOf(card))
        try {
            val modules = NppsCore.secretAt(answer, "modules") ?: return null
            return Qr(answer.answer["size"]!!.jsonPrimitive.intOrNull!!, modules.copyOf())
        } finally {
            answer.clear()
        }
    }

    /**
     * Read a card from a camera picture ([luma]: [width] * [height] brightness bytes, row by row, as `NPQrCode.frameLuma` makes it).
     * Null when no code is in the picture; otherwise a card, or the reason it is not one.
     */
    fun scan(width: Int, height: Int, luma: ByteArray): CardResult? {
        val answer = NppsCore.migrationSecret(
            buildJsonObject { put("op", "saltCardScan"); put("width", width); put("height", height); put("luma", NppsCore.secretRef(0)) },
            listOf(luma),
        )
        if (answer.answer["found"]?.jsonPrimitive?.content != "true") { answer.clear(); return null }
        return cardResult(answer)
    }

    /** One profile and salt to try on the helmet in front of the tablet. [salt] is cleared with its [Session]. */
    class Candidate(val profileIdHex: String, val salt: ByteArray) {
        override fun toString(): String = "Candidate(<redacted>)"
    }

    /**
     * One card, held for one session at one helmet (`REQ-EMMC2-15`). It is never written anywhere. [clear] overwrites the card and
     * every salt it has handed out; after it, the session holds nothing and answers nothing.
     */
    class Session(card: ByteArray) : AutoCloseable {
        private var card: ByteArray? = card
        private val handedOut = mutableListOf<ByteArray>()

        val isCleared: Boolean get() = card == null

        /**
         * The profile and salts to try for the helmet [serialHex], in the order to try them (§C.8.10.3), or the refusal's reason. An
         * empty list never comes back: no entry is `no_entry`, and the tablet then sends nothing to the helmet.
         */
        fun candidates(serialHex: String): Pair<List<Candidate>, String?> {
            val c = card ?: return emptyList<Candidate>() to "cleared"
            val answer = NppsCore.migrationSecret(
                buildJsonObject { put("op", "saltCardCandidates"); put("card", NppsCore.secretRef(0)); put("serial", serialHex) },
                listOf(c),
            )
            try {
                if (answer.answer["ok"]?.jsonPrimitive?.content != "true") {
                    return emptyList<Candidate>() to (answer.answer["reason"]?.jsonPrimitive?.content ?: "malformed")
                }
                val out = answer.answer["candidates"]!!.jsonArray.map { e ->
                    val o = e.jsonObject
                    val n = o["salt"]!!.jsonObject["\$secret"]!!.jsonPrimitive.intOrNull!!
                    Candidate(o["profileId"]!!.jsonPrimitive.content, answer.secrets[n].copyOf()).also { handedOut += it.salt }
                }
                return out to null
            } finally {
                answer.clear()
            }
        }

        /** Replace the held card by an edited one (the old one is overwritten). */
        fun replace(edited: ByteArray) {
            card?.fill(0)
            card = edited
        }

        /** The held card, to print or write back to the patient's card before [clear]. */
        fun cardBytes(): ByteArray? = card

        fun clear() {
            card?.fill(0)
            card = null
            handedOut.forEach { it.fill(0) }
            handedOut.clear()
        }

        override fun close() = clear()

        override fun toString(): String = if (isCleared) "SaltCard.Session(cleared)" else "SaltCard.Session(<redacted>)"
    }
}
