package life.neurone.core.session

import life.neurone.core.platform.Digests
import life.neurone.core.npps.NppsCore
import life.neurone.core.npps.namedZoneRefs
import life.neurone.core.npps.toNppsCoreJson
import life.neurone.core.protocol.HubDescriptorWire
import life.neurone.core.protocol.NPValidationText
import life.neurone.core.protocol.NPCompositeProtocol
import life.neurone.core.protocol.NPProtocolDefinition
import life.neurone.core.protocol.NPWavelengthRules
import life.neurone.core.protocol.toCoreJson
import life.neurone.core.protocol.NPZoneRegistry
import life.neurone.core.platform.epochSeconds
import life.neurone.core.platform.secureRandomBytes

// The hub session descriptor (OI-AND-WIRE-01, OI-NPPS-CORE-01).
//
// There is ONE wire format: the binary descriptor of NP-FW-HUB-001 §4, which
// firmware/hub_control/src/np_protocol.c parses. It has ONE writer: the shared NPPS core
// (common/npps-core), which this class calls through JNI (NppsCore). This class used to be a Kotlin
// port of the web compiler, one of four hand-written ports that drifted; it now maps the Android
// models to the core's protocol shape, hands over the clock, the session UUID and the zone
// namespace, and signs the result. What a protocol compiles to, and what refuses it, is decided in
// the core and is the same on every runtime. common/testdata/hub-descriptor-golden.json
// holds the web compiler's output for the same definitions; HubDescriptorCompilerTests diffs this
// class against it, so the core is held to the web reference from here as well as from Rust.
//
// A refusal is an IllegalArgumentException carrying the core's message.
//
// Layout (little-endian, packed):
//   [123] header   magic u32 | version u16 (4) | flags u8 | cmd_count u8 | uuid[16] |
//                  compiled_at_unix u32 | serial[32] | session_duration_ms u32 |
//                  hardware_version u8 | reserved[3] (SWR-HV-08) |
//                  rules_stamp[39] (SWR-HV-03: the wavelength rules it was compiled under) |
//                  upload_challenge[16] (REQ-FWHUB-97: read from the hub right before this compile)
//   [N]   commands cmd_hdr(14) + target[target_len] + params[params_len]
//   [64]  Ed25519 signature over everything before it (the raw region, not a digest)

/**
 * A compiled, signed descriptor. [blob] is the whole wire image; the hub verifies it as is. [warnings] are the compiler's,
 * worded for the person (`NPValidationText`), in the order it found them: a composite has one for each length a layer sets
 * that differs from its protocol's, and one for each block a later layer takes over (`REQ-NPPS-71` (c)). They are shown when the
 * descriptor is sent and never stop it (`REQ-NPPS-71` (e)).
 */
class HubDescriptor(
    val blob: ByteArray,
    val sessionUuid: ByteArray,
    val isT2: Boolean,
    val cmdCount: Int,
    val publicKeyFingerprint: String,
    val warnings: List<String> = emptyList(),
)

/** Ed25519 over the descriptor's signed region (NP-FW-HUB-001 §4.1). */
fun interface ProtocolSigner {
    fun sign(message: ByteArray): SignatureResult
}

class SignatureResult(val signature: ByteArray, val publicKeyFingerprint: String)

class HubDescriptorCompiler(
    private val signer: ProtocolSigner,
    private val clockSeconds: () -> Long = { epochSeconds() },
    private val randomBytes: (Int) -> ByteArray = { n -> secureRandomBytes(n) },
    /** The wavelength rules in force (defaults with the user's windows), read at each compile; null keeps the core's shipped defaults. */
    private val wavelengthRules: () -> NPWavelengthRules? = { null },
) {
    /**
     * @param deviceSerial the 32-byte replay guard the hub checks (§4.2). Omitted only for
     *   bench use: a hub refuses a descriptor whose serial is not its own.
     * @param clinicianSockets operator-chosen 1-based socket ids for `clinician_selected` targets.
     * @param acknowledgedCautions the ids of the cautions the author acknowledged (`NPZoneCaution.ackId`); a protocol
     *   in the caution zone is refused without them.
     * @param hardwareVersion the helmet's hardware version (1 to 15), stamped in the signed header so the helmet can
     *   refuse a protocol compiled for another layout (`SWR-HV-08`); null stamps the default, 1 (`SWR-HV-07`).
     * @param autonomous For Autonomous operation: sets the autonomous flag in the signed header, so the hub is meant to run it without a phone.
     * @param uploadChallenge the 16-byte one-time challenge read from the hub on this link right before this compile
     *   (`REQ-FWHUB-97`); the hub refuses a descriptor that does not carry the one it issued for this upload. Null only for
     *   bench use and the golden files: no hub accepts it.
     */
    fun compile(
        definition: NPProtocolDefinition,
        deviceSerial: ByteArray? = null,
        clinicianSockets: List<Int>? = null,
        acknowledgedCautions: List<String> = emptyList(),
        hardwareVersion: Int? = null,
        autonomous: Boolean = false,
        uploadChallenge: ByteArray? = null,
    ): HubDescriptor {
        val unsigned = build(definition, deviceSerial, clinicianSockets, acknowledgedCautions, hardwareVersion, autonomous, uploadChallenge)
        val sig = signer.sign(signedMessage(unsigned.blob))
        require(sig.signature.size == HubDescriptorWire.SIG_LEN) { "Ed25519 signature must be ${HubDescriptorWire.SIG_LEN} bytes, got ${sig.signature.size}." }
        sig.signature.copyInto(unsigned.blob, unsigned.blob.size - HubDescriptorWire.SIG_LEN)
        return HubDescriptor(unsigned.blob, unsigned.sessionUuid, unsigned.isT2, unsigned.cmdCount, sig.publicKeyFingerprint, unsigned.warnings)
    }

    /**
     * What the signature covers: the SHA-256 of the signed portion (every byte but the trailing signature slot), not the
     * portion itself. The hub checks the signature over this digest, and so does the safety MCU, which is handed only the
     * digest and the signature at session start (`REQ-FWHUB-18`, `NP-FW-HUB-001` §7.3); one signature then verifies at
     * both (`OI-FWHUB-48`). The digest is the Rust core's (`CLAUDE.md` §22).
     */
    internal fun signedMessage(blob: ByteArray): ByteArray =
        Digests.sha256(blob.copyOfRange(0, blob.size - HubDescriptorWire.SIG_LEN))

    /**
     * Compile a composite whose layers use [members] (`OI-NPPS-COMP-01`). The same checks as [compile] apply to the plan the
     * layers make, and a composite that would run one modality in two layers at once is refused, but for what `NP-NPPS-REF-001`
     * §6 allows. A layer whose length differs from its protocol's runs for the layer's length, and under `override` a later layer
     * takes a modality over from an earlier one: the descriptor carries a warning for each ([HubDescriptor.warnings],
     * `REQ-NPPS-71`).
     */
    fun compileComposite(
        composite: NPCompositeProtocol,
        members: List<NPProtocolDefinition>,
        deviceSerial: ByteArray? = null,
        acknowledgedCautions: List<String> = emptyList(),
        hardwareVersion: Int? = null,
        uploadChallenge: ByteArray? = null,
    ): HubDescriptor {
        val unsigned = buildComposite(composite, members, deviceSerial, acknowledgedCautions, hardwareVersion, uploadChallenge)
        val sig = signer.sign(signedMessage(unsigned.blob))
        require(sig.signature.size == HubDescriptorWire.SIG_LEN) { "Ed25519 signature must be ${HubDescriptorWire.SIG_LEN} bytes, got ${sig.signature.size}." }
        sig.signature.copyInto(unsigned.blob, unsigned.blob.size - HubDescriptorWire.SIG_LEN)
        return HubDescriptor(unsigned.blob, unsigned.sessionUuid, unsigned.isT2, unsigned.cmdCount, sig.publicKeyFingerprint, unsigned.warnings)
    }

    internal fun buildComposite(
        composite: NPCompositeProtocol,
        members: List<NPProtocolDefinition>,
        deviceSerial: ByteArray?,
        acknowledgedCautions: List<String>,
        hardwareVersion: Int?,
        uploadChallenge: ByteArray? = null,
    ): Unsigned {
        val uuid = randomBytes(HubDescriptorWire.UUID_LEN)
        val zones = members.flatMap { it.namedZoneRefs() }.distinct()
            .mapNotNull { name -> NPZoneRegistry.sockets(name)?.let { name to it } }.toMap()
        val compiled = NppsCore.compileComposite(
            composite.toNppsCoreJson(),
            kotlinx.serialization.json.buildJsonObject { members.forEach { put(it.name, it.toNppsCoreJson()) } },
            NppsCore.CompileOptions(
                zones = zones,
                deviceSerial = deviceSerial,
                nowUnix = clockSeconds(),
                sessionUuid = uuid,
                acknowledgedCautions = acknowledgedCautions,
                hardwareVersion = hardwareVersion,
                wavelengthRules = wavelengthRules()?.let(::toCoreJson),
                uploadChallenge = uploadChallenge,
            ),
        )
        val blob = compiled.descriptor
        return Unsigned(
            blob, uuid, (blob[6].toInt() and HubDescriptorWire.FLAG_T2_TIER) != 0, blob[7].toInt() and 0xFF,
            compiled.warnings.map(NPValidationText::render),
        )
    }

    internal class Unsigned(
        val blob: ByteArray,
        val sessionUuid: ByteArray,
        val isT2: Boolean,
        val cmdCount: Int,
        /** The compiler's warnings, worded ([HubDescriptor.warnings]). */
        val warnings: List<String> = emptyList(),
    )

    /** The descriptor with a zeroed signature (the web compiler's output; the golden test diffs it). */
    internal fun build(
        definition: NPProtocolDefinition,
        deviceSerial: ByteArray?,
        clinicianSockets: List<Int>?,
        acknowledgedCautions: List<String> = emptyList(),
        hardwareVersion: Int? = null,
        autonomous: Boolean = false,
        uploadChallenge: ByteArray? = null,
    ): Unsigned {
        val uuid = randomBytes(HubDescriptorWire.UUID_LEN)
        require(uuid.size == HubDescriptorWire.UUID_LEN)
        // The zone namespace is the loaded .npps one (NP-NPPS-REF-001 §8). A name it does not hold is
        // left out, and the core refuses the protocol naming it.
        val zones = definition.namedZoneRefs()
            .mapNotNull { name -> NPZoneRegistry.sockets(name)?.let { name to it } }.toMap()
        val compiled = NppsCore.compile(
            definition.toNppsCoreJson(),
            NppsCore.CompileOptions(
                zones = zones,
                clinicianSockets = clinicianSockets,
                deviceSerial = deviceSerial,
                nowUnix = clockSeconds(),
                sessionUuid = uuid,
                acknowledgedCautions = acknowledgedCautions,
                hardwareVersion = hardwareVersion,
                autonomous = autonomous,
                wavelengthRules = wavelengthRules()?.let(::toCoreJson),
                uploadChallenge = uploadChallenge,
            ),
        )
        val blob = compiled.descriptor
        return Unsigned(
            blob, uuid, (blob[6].toInt() and HubDescriptorWire.FLAG_T2_TIER) != 0, blob[7].toInt() and 0xFF,
            compiled.warnings.map(NPValidationText::render),
        )
    }

    companion object {
    }
}
