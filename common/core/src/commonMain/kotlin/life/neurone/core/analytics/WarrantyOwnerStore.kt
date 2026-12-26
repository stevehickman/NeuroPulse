package life.neurone.core.analytics

import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.platform.Digests
import life.neurone.core.platform.secureRandomBytes
import life.neurone.core.platform.toHex
import life.neurone.core.protocol.PersistedKeys

/**
 * What the warranty owner has decided for one helmet (`REQ-SHDR-08`, `REQ-SHDR-09`). No field says anything about a person who
 * wears the helmet: the subject is the entity that registered it (`CLAUDE.md` §6.0).
 *
 * The fields are kept in two values ([WarrantyOwnerStore]): the **consent** (the fleet consent and what the upload acts on it with:
 * [fleetConsent], [contentLevel], and the enrolment, [enrolled], [consentEpoch], [programmeId], [windowEnded]), which the SHDR upload
 * opens with the owner absent, and the **decisions** (every other field), which open only at the owner's login (`REQ-SHDR-10` (l)).
 */
data class WarrantyOwnerRecord(
    /** SHDR fleet telemetry may be uploaded for this helmet. */
    val fleetConsent: Boolean = false,
    /** This helmet is enrolled in the characterisation programme named by [programmeId] (NP-FW-EMMC-002 §H). */
    val enrolled: Boolean = false,
    /** Zero means "never enrolled". It only increases, except at a change of custody. */
    val consentEpoch: Int = 0,
    val programmeId: Int = 0,
    /**
     * The owner forbids stealth mode on this helmet (`SWR-IND-02`, `OI-PRIV-37`): the app then asks the helmet for its indicators
     * on, whatever the active profile chose. A choice about the owner's helmet, not about a person. False, the default, leaves
     * the choice to the wearer. The app enforces it; the hub cannot tell who asks, so it does not.
     */
    val stealthForbidden: Boolean = false,
    /**
     * The protocol families the owner does not offer on this helmet (`SWR-WO-01`): family ids and nothing else. Empty, the default,
     * offers every family. The owner's set, never the person's own archive (`np.archived-families`, which travels with the person's
     * protocols): kept here so that it stays with the owner's other decisions and never moves in a user's migration or backup
     * (`REQ-SHDR-10`, `OI-PRIV-60`). Nothing here says which protocols anyone has run.
     */
    val withdrawnFamilies: Set<String> = emptySet(),
    /**
     * The pulse shapes the owner does not offer on this helmet (`OI-AUDIOHW-19` (i); `REQ-NPPS-40`): shape names and nothing else.
     * A shape that is not offered acts as inactive on this helmet, so no new protocol may name it and a draft that does is flagged;
     * a protocol already stored keeps working. Empty, the default, offers every shape. Kept here, in the owner's record, and never in
     * a key of the person's, so it never moves in a user's migration or backup (`REQ-SHDR-10`).
     */
    val withdrawnShapes: Set<String> = emptySet(),
    /**
     * The owner has answered the reports question for this helmet, yes or no (`REQ-SHDR-08` (c), `REQ-SHDR-12` (e)). False on a
     * record made only by another choice (the stealth lock, the offered set), so that a record does not by existing turn "never
     * asked" into "said stop" (`CLAUDE.md` §6.0, §6.2).
     */
    val fleetDecided: Boolean = false,
    /**
     * The version of the general-consent content set ([GeneralShdrContent]) that the owner's yes was given for (`REQ-SHDR-12`
     * (d)). Zero is the baseline. It rises only by the owner's yes to a set they were shown, never by an app update or by
     * silence. Meaningful only while [fleetConsent] is true.
     */
    val contentLevel: Int = 0,
    /**
     * This helmet's characterisation window has ended (`REQ-SHDR-12` (e); `NP-MOD-ID-001` §7.3): the opt-in turned from yes to
     * no because the programme's window closed, not because the owner withdrew or revoked. Its own state: a revoke clears
     * [fleetConsent], a withdrawal leaves this false, and a helmet never asked has no record at all.
     */
    val windowEnded: Boolean = false,
    /** Prompt 1, the window-end question, has been put to the owner of this helmet (`REQ-SHDR-12` (a)). */
    val windowAsked: Boolean = false,
    /**
     * The highest content-set version this helmet's owner has been asked about (`REQ-SHDR-12` (b)): prompt 2 for a set shows only
     * while the set is newer than this, so it shows once per owner and helmet.
     */
    val contentAsked: Int = 0,
)

/**
 * The warranty owner's store: every record that belongs to the warranty owner and not to a user, one per helmet
 * (`REQ-SHDR-10`; the principal, 2026-11-20, `OI-PRIV-04`).
 *
 * TWO VALUES (`REQ-SHDR-10` (l); the user, 2026-12-09, `OI-PRIV-89` Q4 A). A helmet's record is kept in two values of the owner's tier:
 * - [RECORDS_KEY], the **consent**: the fleet consent and what the upload acts on it with (the content level it covers, and the
 *   characterisation enrolment, which travels on the upload the consent opens). The SHDR upload reads it with the owner absent, through
 *   [FleetUploadRecords] over [life.neurone.core.common.ProtectedStorage.fleetUploadStore]. Its salt also names each helmet's staged SHDR file.
 * - [DECISIONS_KEY], the owner's **decisions**: everything else (the stealth lock, the offered families and shapes, whether the reports
 *   question was answered, and which prompts were put). The upload's view never opens it.
 *
 * A decisions line is kept under the key of its helmet's consent line and counts only while that consent line exists. So a change of custody
 * that the upload ends with the owner absent ([FleetUploadRecords.forget], `REQ-SHDR-09` (d)) forgets the decisions too, without reading
 * them: they read as absent at once, and the next write here deletes them. Until the owner key of `REQ-SHDR-10` (n) exists, both values are
 * sealed under the one owner's key the device releases (`OI-PRIV-89` (3) and Q5 A, a recorded limit); what that key change will seal
 * apart is already apart.
 *
 * It shares no key with any user data. It is not an item of a user migration or of the UHDR backup, so a user's data moving to a new phone
 * never brings an owner's decision with it. **It is sealed under the owner's own key, not a user's**
 * ([life.neurone.core.common.ProtectedStorage.withOwnerTier]; the principal, 2026-11-30, `OI-PRIV-63`): a user's move off the phone clears
 * the user's data and destroys the user's key, and leaves these values and the staged records readable (`REQ-SHDR-10` (e)); only an erase
 * (`SWR-MG-17`) or the owner's own move removes them. The runs that write and restore the owner's own bundle are built (`REQ-SHDR-10` (s)), and
 * no screen offers them yet (`OI-PRIV-20` (1)); until one does, a record stays on the install that made it.
 *
 * A record is keyed as the device tokens are (`REQ-SHDR-05` (d)): by `SHA-256(salt ‖ identifier)`, never by the helmet's
 * identifier, which on Android is its Bluetooth hardware address. [HubTokenTable] is the table for both; this value is not the
 * token table's and has a salt of its own.
 *
 * WHAT AN EARLIER VERSION KEPT IS NOT READ. That was one consent flag and one enrolment for the whole install, which cannot be
 * attributed to a helmet, so they open nothing (ruling Q2: ask again). The four keys are removed when the store is built; a run
 * that cannot write yet leaves them in place, where nothing reads them. A line of the per-helmet record written before the split (v1 to
 * v5, every field in the consent value) still reads in full here, and is split into the two values the first time this store can write.
 *
 * OPEN ONLY WHEN THE OWNER HAS LOGGED IN (`REQ-SHDR-10` (i); the principal, 2026-12-01, `OI-PRIV-63`). One login opens every role its
 * person holds (`REQ-SHDR-10` (j)). The app has no login per person yet (`OI-PRIV-89`), so on a run with the presence gate the gate is the
 * owner's login: locked, both values read as absent to every screen ([life.neurone.core.common.OwnerLoginGateKeyValueStore]). The one
 * exception is the SHDR upload: a past consent uploads on connection with the owner absent (`REQ-SHDR-10` (l); the principal, 2026-12-01),
 * through [FleetUploadRecords], which opens the consent value only. With no gate on, there is no login, and the records are as readable as
 * every other value on the device. A value an earlier gated install sealed under the presence key reads as absent and its owner is asked again.
 *
 * This class must never reference `ConsentStore` or `ResearchAnalyticsGate`.
 */
class WarrantyOwnerStore(
    private val store: KeyValueStore,
    randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
    sha256: (ByteArray) -> ByteArray = Digests::sha256,
    /**
     * Where the hub's SHDR record waits for upload, one record per helmet (`REQ-SHDR-08` (f)); `null` on a host with no hub path
     * that stages one. The record is the helmet's, under its owner's consent, so it is kept with that owner's decisions: it is
     * named by this store's key for the helmet, read only for that helmet, and deleted when the owner revokes or custody ends.
     */
    private val staging: ShdrStaging? = null,
) {
    private val table = HubTokenTable(
        read = { store.getString(RECORDS_KEY) },
        write = { store.putString(RECORDS_KEY, it) },
        randomBytes = randomBytes,
        sha256 = sha256,
    )

    init {
        LEGACY_KEYS.forEach(store::remove)
        splitEarlierLinesWhileOpen()
    }

    /**
     * The record kept for this helmet, or `null` when the owner has never been asked about it. A line that does not read as a
     * record is a record that grants nothing.
     */
    fun record(hub: String): WarrantyOwnerRecord? {
        splitEarlierLinesWhileOpen()
        val line = table.load(hub) ?: return null
        return when (val read = OwnerRecordLines.read(line)) {
            is OwnerRecordLines.Line.Earlier -> read.record
            is OwnerRecordLines.Line.Consent -> OwnerRecordLines.withDecisions(read.record, table.keyOf(hub)?.let { decisions()[it] })
            OwnerRecordLines.Line.Unreadable -> OwnerRecordLines.withDecisions(WarrantyOwnerRecord(), table.keyOf(hub)?.let { decisions()[it] })
        }
    }

    /**
     * Change this helmet's record, starting from one that grants nothing when there is none.
     *
     * The consent is written first: a write that stops between the two values has already stopped the uploads a revoke stops
     * (`REQ-SHDR-08`), and leaves the owner's other decisions as they were before the change, or as never asked for a helmet that had no
     * record, so the owner's page shows them unchanged. It never leaves an upload running that the owner refused.
     */
    fun update(hub: String, change: (WarrantyOwnerRecord) -> WarrantyOwnerRecord) {
        splitEarlierLines()
        val before = table.load(hub)
        // A decisions line that an ended custody left under this helmet's key (`REQ-SHDR-09` (d)) goes before a new consent line gives it a
        // helmet again: the key is the same, so a write stopping between the two values would hand the new owner the old owner's decisions.
        if (before == null) writeDecisions(emptyMap())
        val next = change(record(hub) ?: WarrantyOwnerRecord())
        val consent = OwnerRecordLines.encodeConsent(next)
        if (before != consent) table.save(hub, consent)
        val key = table.keyOf(hub) ?: return
        writeDecisions(mapOf(key to OwnerRecordLines.encodeDecisions(next)))
    }

    /**
     * Forget this helmet: its record and its staged SHDR record go, so it reads as never asked (`REQ-SHDR-09` (d)). A change of
     * custody ends the old owner's decisions; the new owner is asked again, and their first enrolment is epoch 1.
     */
    fun forget(hub: String) {
        clearStaged(hub)
        val key = table.keyOf(hub)
        table.remove(hub)
        if (key != null) writeDecisions(mapOf(key to null))
    }

    /**
     * The SHDR record staged for this helmet, or `null`. Only the file named by this helmet's key is read, so one helmet's record
     * is never read for another (`REQ-SHDR-08` (f)). With no record kept for any helmet there is no salt, and nothing is read.
     */
    fun staged(hub: String): ByteArray? {
        val key = table.keyOf(hub) ?: return null
        return staging?.read(key)
    }

    /**
     * Stage [record] for this helmet, for the host's hub path to call. Refused (false) when the host has no staging or the helmet
     * has no record here: a helmet whose owner was never asked has nothing to name its file by, and nothing to send it under.
     */
    fun stage(hub: String, record: ByteArray): Boolean {
        val s = staging ?: return false
        if (record(hub) == null) return false
        val key = table.keyOf(hub) ?: return false
        s.stage(key, record)
        return true
    }

    /**
     * The families the owner does not offer on [hub] (`SWR-WO-01`, `OI-PRIV-60`), or none with no helmet named or no record kept.
     * The protocol library asks this, apart from the person's own archive.
     */
    fun withdrawnFamilies(hub: String?): Set<String> = hub?.let { record(it)?.withdrawnFamilies }.orEmpty()

    /** The shapes the owner does not offer on [hub], or none with no helmet named or no record kept (`REQ-NPPS-40`). */
    fun withdrawnShapes(hub: String?): Set<String> = hub?.let { record(it)?.withdrawnShapes }.orEmpty()

    /** Offer or withdraw one pulse shape, by name, on [hub]: the owner's choice, written to the owner's record and to nothing of the person's. */
    fun setShapeOffered(hub: String, shapeName: String, offered: Boolean) {
        update(hub) { r -> r.copy(withdrawnShapes = if (offered) r.withdrawnShapes - shapeName else r.withdrawnShapes + shapeName) }
    }

    /**
     * Offer or withdraw one protocol family on [hub] (`SWR-WO-01`): the owner's choice, written to the owner's record for that helmet
     * and to nothing of the person's (`REQ-SHDR-10`, `OI-PRIV-60`).
     */
    fun setOffered(hub: String, familyKey: String, offered: Boolean) {
        update(hub) { r -> r.copy(withdrawnFamilies = if (offered) r.withdrawnFamilies - familyKey else r.withdrawnFamilies + familyKey) }
    }

    /** Delete this helmet's staged record, if there is one. Every other helmet's stays. */
    fun clearStaged(hub: String) {
        val key = table.keyOf(hub) ?: return
        staging?.clear(key)
    }

    /** The decisions lines, by the key of their helmet's consent line. A line that is not one this store wrote is skipped. */
    private fun decisions(): Map<String, String> =
        store.getString(DECISIONS_KEY).orEmpty().lines().mapNotNull { line ->
            val parts = line.split('\t')
            if (parts.size == 2 && parts[0].matches(HELMET_KEY) && parts[1].isNotEmpty()) parts[0] to parts[1] else null
        }.toMap()

    /**
     * Apply [changes] to the decisions value (a null value deletes that line; a line saying nothing beyond the defaults is not kept), and
     * delete every line whose helmet has no consent line any more: a custody the upload ended with the owner absent. Writes only if
     * something changed; an empty value is removed.
     */
    private fun writeDecisions(changes: Map<String, String?>) {
        val before = decisions()
        val live = table.entries().keys
        val after = LinkedHashMap(before.filterKeys { it in live })
        for ((key, line) in changes) {
            if (line == null || line == OwnerRecordLines.NO_DECISIONS) after.remove(key) else after[key] = line
        }
        if (after == before) return
        if (after.isEmpty()) store.remove(DECISIONS_KEY) else store.putString(DECISIONS_KEY, after.entries.joinToString("\n") { "${it.key}\t${it.value}" })
    }

    /**
     * Split the lines an earlier version kept in one value as soon as this store can read them: when it is made on a run with no gate, and
     * at the first read after a login otherwise, so that the split is never left to the owner's next change, which may not come. Until then
     * the upload's view still holds such a line whole, as it did under every earlier version. A store the login keeps closed reads nothing
     * here, so nothing is split or written; a write the login refuses part-way leaves the lines whole, and the next read tries again.
     */
    private fun splitEarlierLinesWhileOpen() {
        try {
            splitEarlierLines()
        } catch (ignored: SecretKeyUnavailableException) {
        }
    }

    /**
     * Split every line an earlier version wrote (v1 to v5: every field in the consent value) into the two values. The decisions are
     * written first, so a split that stops part-way leaves each earlier line whole, and it reads in full until the next split.
     */
    private fun splitEarlierLines() {
        val earlier = table.entries().mapNotNull { (key, line) -> (OwnerRecordLines.read(line) as? OwnerRecordLines.Line.Earlier)?.let { key to it.record } }
        if (earlier.isEmpty()) return
        writeDecisions(earlier.associate { (key, r) -> key to OwnerRecordLines.encodeDecisions(r) })
        table.replace(earlier.associate { (key, r) -> key to OwnerRecordLines.encodeConsent(r) })
    }

    companion object {
        /**
         * The consent value: per install, sealed at rest under the owner's key, in no user bundle (`common/npps/migration-keys.json`),
         * and the one value of the owner's the SHDR upload opens with the owner absent (`REQ-SHDR-10` (l)).
         */
        const val RECORDS_KEY = EncryptedKeyValueStore.OWNER_RECORDS_KEY

        /** The decisions value: the rest of each helmet's record, opened only at the owner's login (`REQ-SHDR-10` (l)). */
        const val DECISIONS_KEY = EncryptedKeyValueStore.OWNER_DECISIONS_KEY

        /** Written by versions before the per-helmet store; removed, never read. */
        val LEGACY_KEYS = listOf(
            PersistedKeys.WARRANTY_CONSENT_KEY,
            PersistedKeys.ENROLMENT_KEY,
            PersistedKeys.CONSENT_EPOCH_KEY,
            PersistedKeys.PROGRAMME_ID_KEY,
        )

        private val HELMET_KEY = Regex("^[0-9a-f]{64}$")
    }
}

/**
 * The text form of a helmet's two lines (`REQ-SHDR-10` (l)), shared by [WarrantyOwnerStore], which reads both, and [FleetUploadRecords],
 * which reads the consent only.
 *
 * - The **consent** line, `v6`: `v6,<fleetConsent>,<contentLevel>,<enrolled>,<consentEpoch>,<programmeId>,<windowEnded>`.
 * - The **decisions** line, `o1`: `o1,<fleetDecided>,<stealthForbidden>,<withdrawnFamilies>,<withdrawnShapes>,<windowAsked>,<contentAsked>`.
 * - A line written before the split (`v1` to `v5`) holds every field in the consent value and reads in full.
 *
 * A family id or shape name is the protocol's own text (a script may name it), so each is written as the hex of its UTF-8 bytes: no id
 * can then hold the ',' between fields, the '.' between ids, or the tab and newline of the table around the line.
 */
internal object OwnerRecordLines {
    private const val CONSENT_FORMAT = "v6"
    private const val DECISIONS_FORMAT = "o1"
    private const val FORMAT_V5 = "v5"
    private const val FORMAT_V4 = "v4"
    private const val FORMAT_V3 = "v3"
    private const val FORMAT_V2 = "v2"
    private const val FORMAT_V1 = "v1"
    private const val HEX_DIGITS = "0123456789abcdef"
    private val FLAGS = setOf("0", "1")

    /** What one line of the consent value is. */
    sealed interface Line {
        /** A consent line: the consent fields, every other field at its default. */
        class Consent(val record: WarrantyOwnerRecord) : Line

        /** A line written before the split: every field. */
        class Earlier(val record: WarrantyOwnerRecord) : Line

        /** Neither: a record that grants nothing and withdraws nothing. */
        data object Unreadable : Line
    }

    /** The decisions line of a record that has decided nothing: not kept, since an absent line reads as exactly this. */
    val NO_DECISIONS: String = encodeDecisions(WarrantyOwnerRecord())

    fun encodeConsent(r: WarrantyOwnerRecord): String =
        listOf(CONSENT_FORMAT, flag(r.fleetConsent), r.contentLevel, flag(r.enrolled), r.consentEpoch, r.programmeId, flag(r.windowEnded))
            .joinToString(",")

    fun encodeDecisions(r: WarrantyOwnerRecord): String =
        listOf(DECISIONS_FORMAT, flag(r.fleetDecided), flag(r.stealthForbidden), ids(r.withdrawnFamilies), ids(r.withdrawnShapes), flag(r.windowAsked), r.contentAsked)
            .joinToString(",")

    /** Whether this consent-value line grants the fleet consent: the one field the upload's gate asks for. */
    fun consentOf(line: String): Boolean = when (val read = read(line)) {
        is Line.Consent -> read.record.fleetConsent
        is Line.Earlier -> read.record.fleetConsent
        Line.Unreadable -> false
    }

    fun read(line: String): Line {
        val p = line.split(',')
        if (p.firstOrNull() == CONSENT_FORMAT) {
            val level = p.getOrNull(2)?.toIntOrNull()
            val epoch = p.getOrNull(4)?.toIntOrNull()
            val programme = p.getOrNull(5)?.toIntOrNull()
            if (p.size != 7 || p[1] !in FLAGS || p[3] !in FLAGS || p[6] !in FLAGS || level == null || level < 0 || epoch == null || epoch < 0 || programme == null) {
                return Line.Unreadable
            }
            return Line.Consent(
                WarrantyOwnerRecord(
                    fleetConsent = p[1] == "1", contentLevel = level, enrolled = p[3] == "1", consentEpoch = epoch, programmeId = programme,
                    windowEnded = p[6] == "1",
                ),
            )
        }
        return readEarlier(p)?.let { Line.Earlier(it) } ?: Line.Unreadable
    }

    /**
     * [consent] with the decisions of [line] applied. An absent line, or one that does not read, decides nothing: nothing answered,
     * nothing withdrawn, stealth left to the wearer, nothing asked.
     */
    fun withDecisions(consent: WarrantyOwnerRecord, line: String?): WarrantyOwnerRecord {
        val p = line?.split(',') ?: return consent
        val families = p.getOrNull(3)?.let(::decodeIds)
        val shapes = p.getOrNull(4)?.let(::decodeIds)
        val asked = p.getOrNull(6)?.toIntOrNull()
        if (p.size != 7 || p[0] != DECISIONS_FORMAT || p[1] !in FLAGS || p[2] !in FLAGS || p[5] !in FLAGS || families == null || shapes == null ||
            asked == null || asked < 0
        ) {
            return consent
        }
        return consent.copy(
            fleetDecided = p[1] == "1", stealthForbidden = p[2] == "1", withdrawnFamilies = families, withdrawnShapes = shapes,
            windowAsked = p[5] == "1", contentAsked = asked,
        )
    }

    // A v1 line (five fields, written before the stealth lock existed) reads with stealth not forbidden, a v2 line (six, written
    // before the owner's offered set moved here, OI-PRIV-60) with every family offered, and a v1 to v3 line (written before the
    // general-consent prompts, OI-NVRAM-26) as decided, at the baseline, with no window ended and nothing asked: that is what each
    // meant, since every grant before v4 was a grant of the baseline and a record was then made only by a decision or a later
    // choice that the line cannot tell apart. v5 is v4 with the owner's withdrawn shapes as a thirteenth field; a v4 line has none
    // withdrawn. Null when the line is none of these.
    private fun readEarlier(p: List<String>): WarrantyOwnerRecord? {
        val epoch = p.getOrNull(3)?.toIntOrNull()
        val programme = p.getOrNull(4)?.toIntOrNull()
        val v5 = p.size == 13 && p[0] == FORMAT_V5
        val v4 = (p.size == 12 && p[0] == FORMAT_V4 || v5) && p[5] in FLAGS && p[7] in FLAGS && p[9] in FLAGS && p[10] in FLAGS
        val shape = (p.size == 5 && p[0] == FORMAT_V1) ||
            (p.size == 6 && p[0] == FORMAT_V2 && p[5] in FLAGS) ||
            (p.size == 7 && p[0] == FORMAT_V3 && p[5] in FLAGS) ||
            v4
        val withdrawn = if (p.size >= 7) decodeIds(p[6]) else emptySet()
        val shapes = if (v5) decodeIds(p[12]) else emptySet()
        val level = if (v4) p[8].toIntOrNull() else 0
        val asked = if (v4) p[11].toIntOrNull() else 0
        if (!shape || p[1] !in FLAGS || p[2] !in FLAGS || epoch == null || epoch < 0 || programme == null || withdrawn == null || shapes == null ||
            level == null || level < 0 || asked == null || asked < 0
        ) {
            return null
        }
        return WarrantyOwnerRecord(
            p[1] == "1", p[2] == "1", epoch, programme, stealthForbidden = p.getOrNull(5) == "1", withdrawnFamilies = withdrawn, withdrawnShapes = shapes,
            fleetDecided = if (v4) p[7] == "1" else true,
            contentLevel = level,
            windowEnded = v4 && p[9] == "1",
            windowAsked = v4 && p[10] == "1",
            contentAsked = asked,
        )
    }

    private fun flag(b: Boolean) = if (b) "1" else "0"

    private fun ids(set: Set<String>): String = set.sorted().joinToString(".") { it.encodeToByteArray().toHex() }

    /** The ids of a field, or `null` when any of them is not hex this store wrote. */
    private fun decodeIds(field: String): Set<String>? {
        if (field.isEmpty()) return emptySet()
        return field.split('.').map { h ->
            if (h.isEmpty() || h.length % 2 != 0 || !h.all { it in HEX_DIGITS }) return null
            ByteArray(h.length / 2) { h.substring(2 * it, 2 * it + 2).toInt(16).toByte() }.decodeToString()
        }.toSet()
    }
}
