package life.neurone.shared.session

import life.neurone.shared.ble.ConnectionState
import life.neurone.shared.ble.NeurOneGattManager
import life.neurone.core.protocol.NPModalityType
import life.neurone.core.protocol.NPLimitsSet
import life.neurone.core.protocol.NPCompositeProtocol
import life.neurone.core.protocol.NPProtocolDefinition
import life.neurone.core.protocol.NPProtocolEntry
import life.neurone.core.protocol.NPProtocolValidator
import life.neurone.core.protocol.NPZoneCaution
import life.neurone.core.protocol.familyKey
import life.neurone.core.session.ProtocolChunker
import life.neurone.core.session.ProtocolSigner
import life.neurone.core.session.HubDescriptorCompiler
import kotlinx.coroutines.delay
import life.neurone.core.models.UploadCheck
import life.neurone.core.models.UploadCheckStatus
import life.neurone.core.models.UploadVerdict

// Programming protocol upload: read the hub's one-time upload challenge on the link (REQ-FWHUB-97), compile the
// definition to the signed binary descriptor of NP-FW-HUB-001 §4 (OI-AND-WIRE-01) with that challenge in its
// header, chunk it to BLE-MTU frames, and write each to the hub's PROTOCOL_UPLOAD characteristic. Compile + chunk
// are pure-JVM (unit-tested in :core); this class only sequences the GATT reads and writes. A descriptor is never
// kept to send again: each upload reads a fresh challenge and is signed afresh, because the hub refuses a copy.
class ProtocolUploader internal constructor(
    private val gatt: NeurOneGattManager,
    /** The compiler; a test passes one with its own clock and session id to pin the bytes written. */
    private val compiler: HubDescriptorCompiler,
    /**
     * The modalities, of those given, the person has not consented to be treated with (`TreatmentConsentStore.missing`,
     * `NP-SW-001` `SWR-TC-04`). Required, so the app cannot be wired without the consent check.
     */
    private val treatmentConsentMissing: (Collection<NPModalityType>) -> List<NPModalityType>,
    /**
     * Called with the family of what is sent, right before its first byte goes out (`NPProtocolLibrary.uploadStarting`, `SWR-UP-02`). If it
     * throws, nothing is sent.
     */
    private val sending: (family: String) -> Unit = {},
    /** Called after [sending] when not every byte went out, so the helmet does not hold it (`NPProtocolLibrary.uploadFailed`). */
    private val notSent: (family: String) -> Unit = {},
) {
    constructor(
        gatt: NeurOneGattManager,
        /** The wavelength rules in force, read at each upload; null keeps the shipped defaults. */
        wavelengthRules: () -> life.neurone.core.protocol.NPWavelengthRules? = { null },
        treatmentConsentMissing: (Collection<NPModalityType>) -> List<NPModalityType>,
        sending: (family: String) -> Unit = {},
        notSent: (family: String) -> Unit = {},
        signer: ProtocolSigner,
    ) : this(gatt, HubDescriptorCompiler(signer, wavelengthRules = wavelengthRules), treatmentConsentMissing, sending, notSent)

    sealed interface Result {
        /**
         * Every chunk was written. [sentHash] is the SHA-256 of the exact bytes sent, which [verify] waits for the helmet to echo;
         * [upload] tells that helmet from another one.
         * [warnings] are the compiler's for those bytes, worded ([life.neurone.core.session.HubDescriptor.warnings]): the app
         * shows them now that the descriptor is sent, and they held nothing back (`REQ-NPPS-71` (e)).
         */
        data class Success(val sentHash: String, val upload: NeurOneGattManager.Upload, val warnings: List<String> = emptyList()) : Result
        data class Failure(val message: String) : Result
        /**
         * Nothing was written: the hub's encrypted-only `DEVICE_SERIAL` has not been read on this link, so the link is not
         * shown to be one the hub encrypts (`REQ-SW03-31`). Pairing the hub, then sending again, is the way through.
         */
        data object LinkNotEncrypted : Result
        /** An unread cardiac cutoff from an offline session — read the summary first. */
        data object CervicalRestartBlocked : Result
        /** Another person on this device has an outstanding cutoff — confirm the profile is yours. */
        data object DifferentPersonConfirmationRequired : Result
        /**
         * Nothing was written: the hub gave no one-time upload challenge on this link (`REQ-FWHUB-97` (f)): it does not publish
         * one, refused the read, the link dropped, or no answer came. A descriptor without it would be refused, so none is sent.
         */
        data object ChallengeUnavailable : Result
        /**
         * Nothing was written: the protocol uses [modalities] the person has not consented to be treated with (`SWR-TC-04`). It is
         * refused, not sent without them, because a protocol run in part is a different stimulus from the one authored. The app
         * offers the consent screen at those modalities.
         */
        data class TreatmentConsentRequired(val modalities: List<NPModalityType>) : Result
    }

    private var differentPersonConfirmed = false

    /** One-shot: covers the next cervical upload only. */
    fun confirmDifferentPerson() {
        differentPersonConfirmed = true
    }

    /**
     * @param deviceSerial the 32-byte replay guard the hub checks (§4.2). Omitted, it is the one
     *   read from the hub's DEVICE_SERIAL characteristic; null on both is bench-only, where a hub
     *   with a provisioned serial refuses the descriptor (OI-AND-WIRE-02).
     * @param clinicianSockets operator-chosen 1-based sockets for `clinician_selected` PBM targets.
     * @param acknowledgedCautions the ids from [cautions] the author acknowledged; without them a protocol in the
     *   caution zone is refused by the compiler.
     * @param autonomous For Autonomous operation: program the protocol for use without a phone (`programAutonomous` in the retired SwiftUI
     *   app, OI-UI-KMP-05). It goes through the same cervical gate and the same compile, so a cutoff blocks it exactly as it
     *   blocks a Programming upload.
     *
     * Suspends while it reads the hub's one-time upload challenge, right before the compile and the signature
     * (`REQ-FWHUB-97` (f)); the challenge goes into the signed header and is used for this upload only.
     */
    suspend fun upload(
        definition: NPProtocolDefinition,
        deviceSerial: ByteArray? = null,
        clinicianSockets: List<Int>? = null,
        acknowledgedCautions: List<String> = emptyList(),
        autonomous: Boolean = false,
    ): Result {
        consentGate(listOf(definition))?.let { return it }
        if (gatt.connectionState.value != ConnectionState.CONNECTED) {
            return Result.Failure("Hub not connected. Connect via USB-C or Bluetooth first.")
        }
        linkGate()?.let { return it }
        checkCervicalGate(definition)?.let { return it }
        // REQ-FWHUB-97 (f): the challenge is read last, right before the compile, so nothing between the read and the write
        // can be a reason to keep it. No challenge, nothing sent.
        val challenge = gatt.readUploadChallenge() ?: return Result.ChallengeUnavailable
        return try {
            val blob = compiler.compile(
                definition, deviceSerial ?: gatt.deviceSerial, clinicianSockets, acknowledgedCautions,
                // The layout the helmet reported at link (SWR-HV-08): the helmet refuses a protocol stamped for another.
                hardwareVersion = gatt.hardwareVersion.value,
                autonomous = autonomous,
                uploadChallenge = challenge,
            )
            val upload = send(blob.blob, NPProtocolEntry.Single(definition).familyKey()) ?: return Result.LinkNotEncrypted
            Result.Success(UploadCheck.hashOf(blob.blob), upload, blob.warnings)
        } catch (e: Exception) {
            Result.Failure(e.message ?: "Protocol upload failed.")
        }
    }

    /**
     * Upload a composite (`OI-NPPS-COMP-01`): its layers are compiled to one descriptor and sent as a protocol is. [members]
     * are the protocols its layers name. A composite whose layers cannot be laid out, or overlap on one modality, is refused
     * by the compiler with its reason, and a cervical protocol among the members is held by the same gate as on its own.
     */
    suspend fun uploadComposite(
        composite: NPCompositeProtocol,
        members: List<NPProtocolDefinition>,
        deviceSerial: ByteArray? = null,
        acknowledgedCautions: List<String> = emptyList(),
    ): Result {
        consentGate(members)?.let { return it }
        if (gatt.connectionState.value != ConnectionState.CONNECTED) {
            return Result.Failure("Hub not connected. Connect via USB-C or Bluetooth first.")
        }
        linkGate()?.let { return it }
        members.firstNotNullOfOrNull { checkCervicalGate(it) }?.let { return it }
        val challenge = gatt.readUploadChallenge() ?: return Result.ChallengeUnavailable   // REQ-FWHUB-97 (f)
        return try {
            val blob = compiler.compileComposite(
                composite, members, deviceSerial ?: gatt.deviceSerial, acknowledgedCautions,
                hardwareVersion = gatt.hardwareVersion.value,
                uploadChallenge = challenge,
            )
            val upload = send(blob.blob, NPProtocolEntry.Composite(composite).familyKey()) ?: return Result.LinkNotEncrypted
            Result.Success(UploadCheck.hashOf(blob.blob), upload, blob.warnings)
        } catch (e: Exception) {
            Result.Failure(e.message ?: "Protocol upload failed.")
        }
    }

    /**
     * Holds back a protocol, or a composite's members, that uses a modality the person has not consented to (`SWR-TC-04`). First,
     * before the link is touched: no challenge is read and nothing is compiled or sent for it.
     */
    private fun consentGate(definitions: List<NPProtocolDefinition>): Result? {
        val used = definitions.flatMap { d -> d.modalities.filter { it.enabled }.map { it.modalityType } }.distinct()
        val missing = treatmentConsentMissing(used)
        return if (missing.isEmpty()) null else Result.TreatmentConsentRequired(missing)
    }

    /** Holds an upload back until the encrypted-only read has succeeded on the link, and asks for that read again in case the hub was paired since. */
    private fun linkGate(): Result? {
        if (gatt.encryptedReadShown.value) return null
        gatt.requestEncryptedRead()
        return Result.LinkNotEncrypted
    }

    /** Writes the stream in order. Null as soon as the manager refuses a chunk (the link dropped mid-upload), and no later chunk is written. */
    private fun send(blob: ByteArray, family: String): NeurOneGattManager.Upload? {
        sending(family)
        var sent = false
        try {
            val upload = gatt.beginProtocolUpload()
            sent = ProtocolChunker.chunk(blob, gatt.writeLength).all { gatt.writeProtocolChunk(it) }
            return upload.takeIf { sent }
        } finally {
            if (!sent) notSent(family)
        }
    }

    /**
     * Wait for the helmet's report of the upload whose bytes hash to [sentHash] (SWR-UP-01, SWR-UP-03). The app reads
     * `UPLOAD_CHECK` every [pollMs] for up to [timeoutMs] and never sends the protocol again: an upload that has not
     * been answered is resolved by reading the helmet and not by a second write. A report is for this upload when it is
     * accepted or refused and carries [sentHash]. No other upload has that hash, because each carries a one-time challenge
     * (`REQ-FWHUB-97`), so it counts on whatever link it comes. If none arrives in time, the last report is passed on as it is, but
     * only from the helmet [upload] went to: after a dropped link the app joins the first helmet it finds, and what another
     * one received says nothing of this upload. A final report with another hash means the helmet holds other bytes (a truncated
     * or altered upload), and no report, an empty or a pending one is no answer. What each of those means for the used mark is
     * the library's rule (`NPProtocolLibrary.recordUploadResult`), not decided here.
     */
    suspend fun verify(
        sentHash: String,
        upload: NeurOneGattManager.Upload,
        timeoutMs: Long = 10_000L,
        pollMs: Long = 500L,
    ): UploadVerdict {
        fun forThisUpload(c: UploadCheck?) =
            c != null && c.receivedHash == sentHash && c.status != UploadCheckStatus.PENDING && c.status != UploadCheckStatus.NONE
        var waited = 0L
        while (true) {
            gatt.requestUploadCheck()
            delay(pollMs)
            waited += pollMs
            val check = gatt.uploadCheck.value
            if (forThisUpload(check)) return UploadVerdict.of(check)
            if (waited >= timeoutMs) return UploadVerdict.of(check.takeIf { gatt.linkedToHelmetOf(upload) })
        }
    }

    /**
     * What the author must acknowledge before [upload] will compile this protocol (docs/reference/safety-zones.md).
     * Empty when it is safe; a protocol in the danger zone is a validation error and is refused whatever is
     * acknowledged. The caller shows the acknowledgement screen and passes the ids back; nothing is kept between calls.
     * Read for the connected helmet's hardware version, the one [upload] compiles for: a caution is a reading against that
     * version's pad areas, and an acknowledgement of another version's reading would not be the one the compile asks for.
     */
    fun cautions(definition: NPProtocolDefinition): List<NPZoneCaution> =
        NPProtocolValidator(NPLimitsSet(name = "unlimited"), hardwareVersion = gatt.hardwareVersion.value)
            .validate(definition).zoneCautions

    /**
     * NP-SW-FAULTMSG-001 P4 and the per-user cardiac scope (parity with the SessionProtocolUploader of the retired SwiftUI app).
     * The safety MCU holds every cutoff regardless (P1); these make the app say why, and put a
     * profile switch on the record. A blocked user can still start a cervical session: the
     * device holds cervical VNS and the re-enable confirmation runs inside it.
     */
    private fun checkCervicalGate(definition: NPProtocolDefinition): Result? {
        if (definition.modalities.none { it.enabled && it.modalityType == NPModalityType.CERVICAL_VNS }) return null
        if (gatt.cervicalRestartBlocked) return Result.CervicalRestartBlocked
        if (gatt.cervicalOutstandingForAnotherUser) {
            if (!differentPersonConfirmed) return Result.DifferentPersonConfirmationRequired
            differentPersonConfirmed = false
        }
        return null
    }
}

/**
 * What to tell the person after a protocol was programmed for Autonomous (`ProtocolUploadFlow.program` in the retired SwiftUI
 * app, OI-UI-KMP-05). "Stored" is true only
 * when the helmet holds the protocol, so it waits for the helmet's report: the answer to this upload accepted, or no answer
 * (`UploadVerdict.causeFor` is null for both) is [Stored]; every refusal, and an answer for other bytes, is [Refused] with its
 * cause, and the protocol is not reported stored (SWR-UP-02, SWR-HV-08).
 */
sealed interface ProgrammingOutcome {
    data object Stored : ProgrammingOutcome
    data class Refused(val cause: life.neurone.core.models.HelmetRefusalCause) : ProgrammingOutcome

    companion object {
        fun of(cause: life.neurone.core.models.HelmetRefusalCause?): ProgrammingOutcome = if (cause == null) Stored else Refused(cause)
    }
}
