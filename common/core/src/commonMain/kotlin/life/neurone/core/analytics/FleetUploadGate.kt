package life.neurone.core.analytics

import life.neurone.core.common.KeyValueStore
import life.neurone.core.platform.Digests
import life.neurone.core.platform.secureRandomBytes

/**
 * What the SHDR upload asks of the warranty owner's consent, per helmet (`REQ-SHDR-08`, `REQ-SHDR-09` (d)): whether the helmet's owner
 * consents, its staged record, and the end of a custody. [FleetUploader] takes this and nothing wider, so the upload cannot read the
 * owner's other decisions (`REQ-SHDR-10` (l)). The app gives the uploader a [FleetUploadGate]; [WarrantyAnalyticsGate], the screens'
 * gate, answers the same questions over the whole record.
 */
interface FleetConsentView {
    /** True only when this helmet's warranty owner has consented on this install. */
    fun isOpen(hub: String?): Boolean

    /** The SHDR record staged for this helmet, only while its owner consents; `null` otherwise. */
    fun stagedRecord(hub: String?): ByteArray?

    /** Stage a record for this helmet. Refused (false) unless its owner consents. */
    fun stage(hub: String?, record: ByteArray): Boolean

    /** Delete this helmet's staged record. */
    fun clearStaged(hub: String?)

    /** A change of custody (`REQ-SHDR-09` (d)): the helmet's whole record and its staged record are forgotten. */
    fun endCustody(hub: String?)
}

/**
 * The SHDR upload's view of the warranty owner's records (`REQ-SHDR-10` (l); the principal, 2026-12-01; the user, 2026-12-09, `OI-PRIV-89`
 * Q4 A). **If the owner consented in the past, SHDR uploads on connection even when the owner is not present**, so this is built over
 * [life.neurone.core.common.ProtectedStorage.fleetUploadStore], which the owner's login does not close. **Nothing else of the owner's opens
 * through it**: it reads only the consent value ([WarrantyOwnerStore.RECORDS_KEY]) and the staged files that value's salt names. The
 * owner's other decisions ([WarrantyOwnerStore.DECISIONS_KEY]: the stealth lock, the offered families and shapes, the prompts) are in a
 * value this class never names, and the upload's store refuses to open it.
 *
 * It writes only to end a custody ([forget]) and to keep the staged records: it never makes a record, so it never needs the owner's
 * decisions to make one, and a custody it ends forgets those decisions without reading them ([WarrantyOwnerStore]).
 *
 * The warranty owner's alone (`CLAUDE.md` §6.0): this class must never reference `ConsentStore` or `ResearchAnalyticsGate`.
 */
class FleetUploadRecords(
    private val store: KeyValueStore,
    randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
    sha256: (ByteArray) -> ByteArray = Digests::sha256,
    /** Where the hub's SHDR record waits for upload, one record per helmet (`REQ-SHDR-08` (f)); `null` on a host that stages none. */
    private val staging: ShdrStaging? = null,
) {
    private val table = HubTokenTable(
        read = { store.getString(WarrantyOwnerStore.RECORDS_KEY) },
        write = { store.putString(WarrantyOwnerStore.RECORDS_KEY, it) },
        randomBytes = randomBytes,
        sha256 = sha256,
    )

    /** Whether this helmet's owner consents. A line that does not read as a record grants nothing. */
    fun fleetConsent(hub: String): Boolean = table.load(hub)?.let(OwnerRecordLines::consentOf) == true

    /** The SHDR record staged for this helmet, or `null`. Only the file named by this helmet's key is read (`REQ-SHDR-08` (f)). */
    fun staged(hub: String): ByteArray? {
        val key = table.keyOf(hub) ?: return null
        return staging?.read(key)
    }

    /** Stage [record] for this helmet. Refused (false) with no staging, or when the helmet has no record here. */
    fun stage(hub: String, record: ByteArray): Boolean {
        val s = staging ?: return false
        if (table.load(hub) == null) return false
        val key = table.keyOf(hub) ?: return false
        s.stage(key, record)
        return true
    }

    /** Delete this helmet's staged record, if there is one. Every other helmet's stays. */
    fun clearStaged(hub: String) {
        val key = table.keyOf(hub) ?: return
        staging?.clear(key)
    }

    /**
     * Forget this helmet at a change of custody (`REQ-SHDR-09` (d)): its staged record and its consent line go. Its decisions line, which
     * this class cannot read, counts only while the consent line exists, so it reads as absent from now on and the owner's next write
     * deletes it ([WarrantyOwnerStore]).
     */
    fun forget(hub: String) {
        clearStaged(hub)
        table.remove(hub)
    }
}

/**
 * The SHDR upload's consent gate, per helmet (`REQ-SHDR-08`), over [FleetUploadRecords]: the same answers [WarrantyAnalyticsGate] gives
 * the upload, from the consent alone. It grants and revokes nothing; only the owner, at the owner's page, does that.
 *
 * Consent subject: the WARRANTY OWNER of the helmet in question (`CLAUDE.md` §6.0). This class must never reference
 * `ResearchAnalyticsGate` or `ConsentStore`.
 */
class FleetUploadGate(private val records: FleetUploadRecords) : FleetConsentView {
    override fun isOpen(hub: String?): Boolean = hub != null && records.fleetConsent(hub)

    override fun stagedRecord(hub: String?): ByteArray? = if (hub != null && isOpen(hub)) records.staged(hub) else null

    override fun stage(hub: String?, record: ByteArray): Boolean = hub != null && isOpen(hub) && records.stage(hub, record)

    override fun clearStaged(hub: String?) {
        if (hub != null) records.clearStaged(hub)
    }

    override fun endCustody(hub: String?) {
        if (hub != null) records.forget(hub)
    }
}
