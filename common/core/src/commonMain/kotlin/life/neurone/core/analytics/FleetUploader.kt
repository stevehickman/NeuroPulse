package life.neurone.core.analytics

import kotlin.concurrent.Volatile
import kotlin.coroutines.ContinuationInterceptor
import kotlin.coroutines.CoroutineContext
import kotlin.coroutines.EmptyCoroutineContext
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.withContext
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpTransport
import life.neurone.core.platform.secureRandomBytes
import life.neurone.core.platform.toHex

/**
 * Persistence seam for the opaque SHDR device token: the app's sealed key-value store ([SealedDeviceTokenStore]) in production, an
 * in-memory one in a test, so the token logic runs on the JVM without a keystore.
 */
interface DeviceTokenStore {
    /** The token kept for this helmet, or `null` if there is none. A token is per helmet, never per phone (REQ-SHDR-05). */
    fun load(hub: String): String?

    /** Keep an interim (locally generated) token for this helmet. */
    fun save(hub: String, token: String)

    /**
     * The hub-provisioned token kept for this helmet, or `null` when the token kept is an interim one or there is none. A hub token
     * replaced by a different one is a change of custody (`REQ-SHDR-09` (d)); an interim one replaced by a hub token is not.
     */
    fun loadHubToken(hub: String): String?

    /** Keep the hub-provisioned token for this helmet, in place of whatever was kept. */
    fun saveHubToken(hub: String, token: String)

    /** Forget whatever token is kept for this helmet: its previous owner's, at a change of custody (`REQ-SHDR-09` (d)). */
    fun forget(hub: String)
}

/**
 * The device tokens kept in a [KeyValueStore] that seals them (the app's `EncryptedKeyValueStore`), as one value keyed by a salted
 * hash of the helmet's identifier and never by the identifier (a Bluetooth hardware address on Android; `REQ-SHDR-05` (d)). A key
 * per helmet would be a key the store is not told to seal, so the table is kept inside the one that is.
 */
class SealedDeviceTokenStore(
    private val store: KeyValueStore,
    sha256: (ByteArray) -> ByteArray = life.neurone.core.platform.Digests::sha256,
) : DeviceTokenStore {
    private val table = HubTokenTable(
        read = { store.getString(FleetUploader.TOKEN_PREF) },
        write = { store.putString(FleetUploader.TOKEN_PREF, it) },
        sha256 = sha256,
    )

    // A helmet's raw identifier written by an earlier version leaves the value at launch, not when that helmet next connects
    // (`OI-PRIV-08` (4)).
    init {
        table.migrateLegacy()
    }

    override fun load(hub: String): String? = table.load(hub)?.removePrefix(HUB_PREFIX)

    override fun save(hub: String, token: String) = table.save(hub, token)

    override fun loadHubToken(hub: String): String? = table.load(hub)?.takeIf { it.startsWith(HUB_PREFIX) }?.removePrefix(HUB_PREFIX)

    override fun saveHubToken(hub: String, token: String) = table.save(hub, HUB_PREFIX + token)

    override fun forget(hub: String) = table.remove(hub)

    private companion object {
        /**
         * Marks a line whose token the hub provisioned. A token is hex, so it never starts with this. A hub token kept by an earlier
         * version has no mark and reads as interim: the first hub token after it is adopted without a change of custody.
         */
        const val HUB_PREFIX = "hub:"
    }
}

/**
 * Where the hub's SHDR record waits for the app to upload it: one record per helmet, in the app's own folder (`REQ-SHDR-08` (f)).
 *
 * Every call names the helmet by [helmetKey], the warranty owner's store's salted hash for it ([WarrantyOwnerStore]): 64 lowercase
 * hex digits, never the helmet's identifier (`REQ-SHDR-05` (d)). A record is read only under the key it was staged under, so one
 * helmet's record cannot leave under another helmet's consent and token. The implementation refuses a key of any other form.
 */
interface ShdrStaging {
    /** The record staged for this helmet, or null when nothing is staged for it. */
    fun read(helmetKey: String): ByteArray?

    /** Stage [record] for this helmet, replacing any earlier one. Called by the host's hub path. */
    fun stage(helmetKey: String, record: ByteArray)

    /** Remove this helmet's record: after the fleet service has taken it, on a revoke, or at a change of custody. */
    fun clear(helmetKey: String)

    companion object {
        /** The form of a helmet key: a SHA-256 in lowercase hex. */
        val HELMET_KEY = Regex("^[0-9a-f]{64}$")
    }
}

/**
 * The SHDR fleet telemetry uploader, written once for every host (privacy review Finding 6; `REQ-SHDR-01`, `-02`, `-05`, `-07`).
 *
 * Consent subject: the WARRANTY OWNER (may be a clinic, `CLAUDE.md` §6.0). Gated exclusively by the owner's consent ([FleetConsentView]:
 * in the app a [FleetUploadGate], which opens the owner's consent and nothing else of the owner's, `REQ-SHDR-10` (l)); this class
 * never references `ConsentStore` or `ResearchAnalyticsGate` (the two consent subjects stay structurally independent).
 *
 * Device identity: an opaque locally generated 32-byte CSPRNG token, kept per helmet in the sealed store; never a hardware or
 * advertising identifier. Replaced by the hub-provisioned TRNG warranty token when the hub delivers it (`OI-BLE-01`).
 *
 * Transport: Oblivious HTTP ([FleetOhttp]). The record is sealed to the gateway's key and posted to the relay over [transport],
 * which the host builds with the relay's certificate pins. An empty gateway key uploads nothing (fail closed). Which key: the
 * signed key list's, through [keyList], or the one the build carries (`NP-INFRA-001` §3.3c, `REQ-SHDR-20`).
 *
 * One context for the owner's store ([storeContext]). The upload runs on a background thread, and every other writer of the owner's
 * store runs on the app's main thread: the screens' grant and revoke, and [upgradeDeviceToken], which can end a custody. Each of them
 * reads a whole value, changes it and writes it back. So every step of an upload that reads or writes the store runs on
 * [storeContext], the main thread in the app, as one step with no suspension inside it. A change of custody or a revoke then falls
 * wholly before an upload's decision or wholly after it. **Once a custody has ended or the owner has revoked, no upload reads a
 * staged record, or makes or stores a token, on the strength of the consent that ended** (`REQ-SHDR-08` (a), (e); `REQ-SHDR-09`
 * (d)). No writer loses another's change to the token value. The choice of key (which can fetch the key list through the relay),
 * the sealing and the post run outside that context, and none of them touches the owner's store. **A send whose
 * decision came before the end or the revoke can still complete**, under the token and with the record that decision read.
 */
class FleetUploader(
    private val tokenStore: DeviceTokenStore,
    private val warrantyGate: FleetConsentView,
    private val transport: HttpTransport,
    private val gatewayKeyConfigHex: String = FleetConfig.GATEWAY_KEY_CONFIG_HEX,
    private val relayUrl: String = FleetConfig.RELAY_URL,
    private val randomBytes: (Int) -> ByteArray = ::secureRandomBytes,
    /**
     * The context every other writer of the owner's store runs on. In the app that is the app scope's dispatcher, the main thread
     * ([FleetUploadWiring.storeContext]). Every owner-store step of an upload runs here, and [upgradeDeviceToken] and [deviceToken]
     * are called here. It has no default: a construction that left it out would run those steps on the upload's own thread and bring
     * back the races it closes, with nothing failing. A caller already on that context, as a test is, passes [EmptyCoroutineContext].
     */
    private val storeContext: CoroutineContext,
    /**
     * The signed key list, fetched through the relay; `null` seals every upload to [gatewayKeyConfigHex]. It is read, and
     * refreshed, in the send, off [storeContext]: it keeps its list in the install's own store, never the owner's.
     */
    private val keyList: FleetKeyList? = null,
    /**
     * The predicted faults the fleet returned with an upload it took, for the helmet the upload was for (`SWR-PF-01`, `SWR-PF-02` (a)).
     * Called on [storeContext], and only while that helmet's owner still consents. The list is read whole already.
     */
    private val onPredictions: (hub: String, list: ByteArray) -> Unit = { _, _ -> },
) {
    // Which helmet the link is to, `null` when not connected (privacy review Finding 6, REQ-SHDR-05).
    @Volatile
    private var hubIdentifier: String? = null

    // A token the hub delivered for a helmet whose warranty owner has not consented on this install: held in memory for that
    // helmet's link only, never stored (`REQ-SHDR-08` (e); `OI-PRIV-33` (NP-PRIV-ANALYSIS-004)).
    @Volatile
    private var heldHubToken: Pair<String, String>? = null

    /** The helmet the link is to, or `null` after a disconnect. Set by the wiring from the GATT manager. */
    fun setHubIdentifier(hub: String?) {
        if (hub != hubIdentifier) heldHubToken = null
        hubIdentifier = hub
    }

    /**
     * Opaque device token for the connected helmet: generated once per helmet, replaced by [upgradeDeviceToken] when the hub
     * provisions its TRNG token. Never per phone. `null` when no helmet is connected, and then nothing is sent. Read on [storeContext]:
     * the first read for a helmet stores the token it makes. Internal, for the tests: nothing in the app reads it, and a read off
     * [storeContext] would make and store a token outside the upload's one step.
     */
    internal val deviceToken: String?
        get() = hubIdentifier?.let(::tokenFor)

    private fun tokenFor(hub: String): String = tokenStore.load(hub) ?: randomBytes(32).toHex().also { tokenStore.save(hub, it) }

    /**
     * OI-BLE-01: swap in the hub-provisioned TRNG warranty token (exactly 32 bytes) for [hub], by default the connected helmet, read
     * once. The wiring passes the helmet the GATT link named when the token arrived, so the token is kept for the helmet that sent it.
     *
     * A hub token different from the hub token already stored for this helmet is what a factory reset or a change of owner produces
     * (`NP-FW-EMMC-002` §A.6), so it is a change of custody (`REQ-SHDR-09` (d)): the previous owner's consent, enrolment, epoch and
     * the helmet's staged record are forgotten ([FleetConsentView.endCustody]) first, with the previous owner's token, so a
     * later delivery of the new token is not taken for another change of custody. The same token again changes nothing,
     * and a hub token over an interim one is the ordinary upgrade.
     *
     * The hub serves its token to any paired phone, not only the warranty owner's (`OI-PRIV-33` (NP-PRIV-ANALYSIS-004)), and the
     * token is what links the helmet's fleet records to its warranty registration. So it is stored only for a helmet whose warranty
     * owner has consented on this install (`REQ-SHDR-08` (e)). Otherwise it is held for this link only, and stored by the first
     * upload after the consent opens; a disconnect or another helmet drops it. A phone that never uploads for the helmet, a patient's
     * on a clinic helmet, keeps no copy of the owner's token. After a change of custody the helmet reads as never asked, so the new
     * owner's token is held, not stored, until that owner consents.
     *
     * Called on [storeContext]: the wiring calls it from the app scope, whose dispatcher that context is. No step of an upload
     * interleaves with it.
     */
    fun upgradeDeviceToken(hubToken: ByteArray, hub: String? = hubIdentifier) {
        if (hubToken.size != 32) return
        if (hub == null) return
        val incoming = hubToken.toHex()
        val kept = tokenStore.loadHubToken(hub)
        if (kept == incoming) return
        if (kept != null) {
            warrantyGate.endCustody(hub)
            tokenStore.forget(hub)
        }
        if (warrantyGate.isOpen(hub)) {
            heldHubToken = null
            tokenStore.saveHubToken(hub, incoming)
        } else {
            heldHubToken = hub to incoming
        }
    }

    /** A token held for this helmet's link is stored, now that its consent is open. Called only after the gate was checked. */
    private fun storeHeldToken(hub: String) {
        val held = heldHubToken ?: return
        if (held.first != hub) return
        tokenStore.saveHubToken(hub, held.second)
        heldHubToken = null
    }

    /**
     * Upload the SHDR record staged for [hub], by default the connected helmet; true only when the fleet service itself took it, and
     * then that helmet's staged record is deleted. It is deleted too, and false returned, when the fleet service answers that the
     * helmet's warranty registration is not live (`REQ-SHDR-16` (e); [FleetOhttp.NOT_LIVE_STATUS]): the owner ended or transferred
     * it, perhaps on another phone, and the record will never be taken. After any other answer it is kept and sent again. The helmet is read once and that one value names the consent asked for, the
     * token sent and the record read (`REQ-SHDR-08` (f)), so a reconnect to another helmet midway cannot mix them. Nothing is read
     * unless that helmet's warranty owner has consented.
     */
    suspend fun uploadStaged(hub: String? = hubIdentifier): Boolean {
        if (hub == null) return false
        // The consent, the record and the token are read in one step on the store's context, so a custody end or a revoke falls
        // wholly before it (nothing is read, made or stored) or wholly after it (this send may complete).
        val ready = withContext(storeContext) { warrantyGate.stagedRecord(hub)?.let { prepare(hub, it) } } ?: return false
        val settled = send(ready)
        if (settled.outcome != FleetOhttp.Outcome.KEEP) {
            withContext(storeContext) {
                warrantyGate.clearStaged(hub)
                // A revoke or a change of custody while the answer was on its way ends what came of the consent, the list with it.
                settled.predictions?.takeIf { warrantyGate.isOpen(hub) }?.let { onPredictions(hub, it) }
            }
        }
        return settled.outcome == FleetOhttp.Outcome.ACCEPTED
    }

    /**
     * Upload [shdrPayload] for the connected helmet, read once. For the tests of the sealed transport only: a payload handed in is
     * bound to no helmet, so production sends only through [uploadStaged].
     */
    internal suspend fun upload(shdrPayload: ByteArray): Boolean {
        val hub = hubIdentifier
        val ready = withContext(storeContext) { prepare(hub, shdrPayload) } ?: return false
        return send(ready).outcome == FleetOhttp.Outcome.ACCEPTED
    }

    /** A payload and the token to send it under, as decided in one step on [storeContext]. */
    private class Ready(val token: String, val payload: ByteArray)

    /**
     * The token to send [payload] under for [hub], or `null` when nothing may be sent: no helmet is named, or its warranty owner has not
     * consented. The consent asked for is this helmet's and no other's (`REQ-SHDR-08`). A held hub token is stored and an interim one made
     * only here, after the consent was checked. This runs on [storeContext] and never suspends.
     */
    private fun prepare(hub: String?, payload: ByteArray): Ready? {
        if (hub == null || !warrantyGate.isOpen(hub)) return null
        storeHeldToken(hub)
        return Ready(tokenFor(hub), payload)
    }

    /**
     * Seal [ready] and post it. Returns [FleetOhttp.Outcome.ACCEPTED] only when the fleet service itself took it, and
     * [FleetOhttp.Outcome.DROP] when the service answered that the token's registration is not live. With no gateway key set,
     * nothing is sent and the answer is KEEP. This runs on the caller's context and touches nothing of the owner's store: the key
     * list it reads, and may fetch through the relay, is kept in the install's own store ([keyList]).
     * The payload is device telemetry only: the SHDR schema contains no user biology by construction (`CLAUDE.md` §5.1), and
     * this class does not inspect it.
     */
    private suspend fun send(ready: Ready): FleetOhttp.Settled {
        // The gateway's key: the signed list's while it holds a good one, otherwise the build's (`REQ-SHDR-20` (c)).
        val keyConfig = keyList?.keyConfig(gatewayKeyConfigHex) ?: gatewayKeyConfigHex
        if (keyConfig.isEmpty()) return FleetOhttp.Settled(FleetOhttp.Outcome.KEEP)
        val sealed = try {
            FleetOhttp.seal(
                keyConfig, FleetConfig.FLEET_AUTHORITY, FleetConfig.FLEET_PATH, FleetConfig.DEVICE_TOKEN_HEADER, ready.token, ready.payload,
                entropy = randomBytes(32),
            )
        } catch (e: IllegalArgumentException) {
            return FleetOhttp.Settled(FleetOhttp.Outcome.KEEP)
        }
        // The response secret is in the core until the answer is opened. If the post throws or is cancelled there is no
        // answer, so the secret is released here; after `accepted` it is already gone and this does nothing.
        try {
            val answer = transport.post(HttpRequest(relayUrl, mapOf("Content-Type" to FleetOhttp.REQUEST_MEDIA_TYPE), sealed.request))
            return FleetOhttp.settle(sealed, relayOk = answer != null && answer.status in 200..299, answer?.header("Content-Type"), answer?.body)
        } finally {
            sealed.close()
        }
    }

    companion object {
        const val TOKEN_PREF = EncryptedKeyValueStore.SHDR_DEVICE_TOKEN_KEY
    }
}

/**
 * Pure composition rules for the upload pipeline, so the wiring decisions are unit-testable (the same rules the hosts follow).
 */
object FleetUploadWiring {
    /**
     * OI-BLE-01 token upgrade. Adopt the hub-provisioned 32-byte TRNG token when it arrives. A null value (a disconnect clearing the
     * flow) is never forwarded, because that would downgrade the device identity back to the CSPRNG fallback;
     * [FleetUploader.upgradeDeviceToken] separately rejects any non-32-byte value. [hub] is the helmet the GATT link names as the
     * token arrives, taken from the same source as the token rather than from the uploader's copy, so a token is never kept for
     * the helmet before it; with none named nothing is kept.
     */
    fun applyWarrantyToken(token: ByteArray?, hub: String?, uploader: FleetUploader) {
        if (token != null && hub != null) uploader.upgradeDeviceToken(token, hub)
    }

    /** Which helmet the link is to (`null` after a disconnect); the uploader keeps its token per helmet. */
    fun applyHubIdentifier(hub: String?, uploader: FleetUploader) = uploader.setHubIdentifier(hub)

    /**
     * The context for the uploader's owner-store steps ([FleetUploader]'s `storeContext`). It is the dispatcher of the app scope
     * that the screens and the token's collector run on, which is the main thread on every host. It never carries the scope's job:
     * a step then stays a child of the upload that asked for it, so a step that has not started is dropped when the upload is
     * cancelled (as it is when an erase restarts the run and cancels the scope the upload runs under). Every host's scope names its
     * dispatcher. A scope that names none leaves the steps on the caller's context.
     */
    fun storeContext(appScope: CoroutineScope): CoroutineContext = appScope.coroutineContext[ContinuationInterceptor] ?: EmptyCoroutineContext
}
