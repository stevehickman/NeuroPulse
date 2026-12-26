package life.neurone.core.session

import life.neurone.core.protocol.*
import life.neurone.core.protocol.BleTransfer
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.test.assertTrue

/**
 * OI-AND-WIRE-01: the Android compiler writes the descriptor of NP-FW-HUB-001 §4, byte for byte
 * what common/lib/hubCompiler.ts writes. hub-descriptor-golden.json is the web compiler's
 * output (bun scripts/gen-hub-descriptor-golden.ts), with the session UUID pinned to 0xAB and the
 * compile time to 1700000000.
 */
class HubDescriptorCompilerTests {

    private val zeroSig = ProtocolSigner { SignatureResult(ByteArray(64), "00") }
    private val compiler = HubDescriptorCompiler(zeroSig, clockSeconds = { 1_700_000_000L }, randomBytes = { ByteArray(it) { 0xAB.toByte() } })

    private val golden: Map<String, String> by lazy {
        val text = javaClass.getResourceAsStream("/hub-descriptor-golden.json")!!.bufferedReader().readText()
        Json.parseToJsonElement(text).jsonObject.mapValues { it.value.jsonPrimitive.content }
    }

    private fun hex(b: ByteArray) = b.joinToString("") { "%02x".format(it) }

    private fun def(secs: Int, vararg m: NPProtocolModality) =
        NPProtocolDefinition(name = "g", timingMode = NPTimingMode.Duration(secs), modalities = m.toList())

    private fun mod(p: NPModalityParams, i: NPIntervalConfig = NPIntervalConfig.CONTINUOUS) =
        NPProtocolModality(params = p, interval = i)

    private fun pbm(wl: String, irr: Double) = mod(NPModalityParams.PbmTranscranial(NPPBMTranscranialParams(
        target = NPPBMTarget.Named(listOf("Frontal")), wavelength = NPPBMTranscranialParams.Wavelength(wl),
        irradianceMWcm2 = irr, frequencyHz = 40.0, dutyCyclePercent = 25)))

    private fun check(name: String, d: NPProtocolDefinition) =
        assertEquals(golden.getValue(name), hex(compiler.build(d, null, listOf(7, 3)).blob), name)

    // @verifies REQ-FWHUB-08
    @Test fun pbmChannels() {
        check("pbm660", def(1200, pbm("660nm", 200.0)))
        check("pbm808", def(1200, pbm("808nm", 322.0)))
        check("pbm1064", def(1200, pbm("1064nm", 28.0)))
    }

    // @verifies REQ-FWHUB-08
    @Test fun autonomousSetsOnlyTheAutonomousBitInTheHeaderAndNothingElseDiffers() {
        val d = def(1200, pbm("660nm", 200.0))
        val plain = compiler.build(d, null, listOf(7, 3)).blob
        val autonomous = compiler.build(d, null, listOf(7, 3), autonomous = true).blob
        assertEquals(0, plain[6].toInt() and 0b10, "Programming leaves the autonomous bit clear")
        assertEquals(0b10, autonomous[6].toInt() and 0b10, "Autonomous sets bit 1 of the flags byte")
        assertEquals(plain[6].toInt() or 0b10, autonomous[6].toInt() and 0xFF)
        assertContentEquals(plain.copyOfRange(0, 6), autonomous.copyOfRange(0, 6))
        assertContentEquals(plain.copyOfRange(7, plain.size), autonomous.copyOfRange(7, autonomous.size))
    }

    // @verifies REQ-NPPS-71#e
    @Test fun aCompositesDescriptorCarriesTheCompilersWarningsInWords() {
        TestLocale.install()
        val member = def(1200, mod(NPModalityParams.AudioEntrainment(NPAudioEntrainmentParams(eegAdaptive = false, boneConductionPacer = false)))).copy(name = "Long")
        fun composite(seconds: Int?) = NPCompositeProtocol(name = "C", layers = listOf(NPCompositeLayer("Long", durationSeconds = seconds)))
        val shorter = compiler.compileComposite(composite(900), listOf(member))
        assertEquals(1, shorter.warnings.size)
        assertTrue(shorter.warnings.single().startsWith("Layer 1 ('Long') runs for 15m, and its protocol for 20m."), shorter.warnings.single())
        assertEquals(listOf<Byte>(0x50, 0x48, 0x50, 0x4E), shorter.blob.take(4))
        assertEquals(emptyList(), compiler.compileComposite(composite(null), listOf(member)).warnings)
        assertEquals(emptyList(), compiler.compile(member).warnings, "a protocol sets no length but its own")
    }

    // @verifies REQ-FWHUB-08
    @Test fun aWrongLengthSignatureIsRefused() {
        val short = HubDescriptorCompiler(ProtocolSigner { SignatureResult(ByteArray(63), "fp") }, clockSeconds = { 1_700_000_000L }, randomBytes = { ByteArray(it) { 0xAB.toByte() } })
        assertFailsWith<IllegalArgumentException> { short.compile(def(600, pbm("808nm", 100.0)), null, listOf(7, 3)) }
    }

    // @verifies REQ-FWHUB-08
    @Test fun theHeaderCarriesTheMagicAndTheTargetBlockCarriesTheResolvedMask() {
        val plain = compiler.build(def(600, pbm("808nm", 100.0)), null, listOf(7, 3)).blob
        assertEquals(listOf<Byte>(0x50, 0x48, 0x50, 0x4E), plain.take(4), "NPHP, little-endian")

        val occipital = mod(NPModalityParams.PbmTranscranial(NPPBMTranscranialParams(
            target = NPPBMTarget.Named(listOf("Occipital Left")), wavelength = NPPBMTranscranialParams.Wavelength("808nm"),
            irradianceMWcm2 = 100.0, frequencyHz = 40.0, dutyCyclePercent = 25)))
        val blob = compiler.build(def(600, occipital), null, null).blob
        // header(123: 68 + the 39-byte rules stamp + the 16-byte upload challenge) + cmd_hdr(14) -> target[16]
        assertEquals(1, blob[123 + 12].toInt(), "target_kind = socket mask")
        assertEquals(16, blob[123 + 13].toInt(), "target_len")
        val ids = mutableListOf<Int>()
        for (i in 0 until 16) for (bit in 0 until 8) if ((blob[123 + 14 + i].toInt() and (1 shl bit)) != 0) ids += i * 8 + bit + 1
        assertEquals(listOf(72, 73, 74, 77, 78), ids)
    }

    // @verifies REQ-NPPS-04
    @Test fun anIntranasalProbeOnA1064ChannelItDoesNotCarryReadsLikeUnmapped() {
        val nasal = mod(NPModalityParams.PbmIntranasal(NPPBMIntranasalParams(
            wavelength = NPPBMTranscranialParams.Wavelength.NM_1064, irradianceMWcm2 = 30.0, frequencyHz = 0.0, dutyCyclePercent = 100)))
        val e = assertFailsWith<Exception> { compiler.build(def(600, nasal), null, null) }
        assertTrue("Intranasal PBM cannot be delivered on led_1064" in (e.message ?: ""), e.message)
    }

    // @verifies REQ-NPPS-02
    @Test fun refusesCwWithADutyOtherThan100() {
        fun cw(kind: Int, duty: Int): NPProtocolDefinition = def(600, mod(when (kind) {
            0 -> NPModalityParams.PbmTranscranial(NPPBMTranscranialParams(
                target = NPPBMTarget.Named(listOf("Frontal")), wavelength = NPPBMTranscranialParams.Wavelength("808nm"),
                irradianceMWcm2 = 100.0, frequencyHz = 0.0, dutyCyclePercent = duty))
            1 -> NPModalityParams.PbmIntranasal(NPPBMIntranasalParams(
                wavelength = NPPBMTranscranialParams.Wavelength.NM_660, irradianceMWcm2 = 30.0,
                frequencyHz = 0.0, dutyCyclePercent = duty))
            else -> NPModalityParams.PbmDeep1170nm(NPDeepPBM1170Params(
                intensityMWcm2 = 500.0, frequencyHz = 0.0, dutyCyclePercent = duty))
        }))
        for (kind in 0..2) {
            val e = assertFailsWith<IllegalArgumentException> { compiler.build(cw(kind, 25), null, listOf(7, 3)) }
            assertTrue(e.message.orEmpty().contains("no duty cycle"), "modality $kind: ${e.message}")
            // CW states 100 % duty, which is above the 25 % limit: refused, where it used to be encoded as 25 %
            // (REQ-NPPS-33 (a); interim until OI-HEXTILE-31).
            val cwRefusal = assertFailsWith<IllegalArgumentException> { compiler.build(cw(kind, 100), null, listOf(7, 3)) }
            assertTrue(cwRefusal.message.orEmpty().contains("exceeds firmware maximum of 25%"), "modality $kind: ${cwRefusal.message}")
        }
    }

    // @verifies REQ-NPPS-03#c
    @Test fun parallelWavelengthsMergeIntoOneTileCommand() = check("pbmMerged", def(600, pbm("660nm", 100.0), pbm("808nm", 200.0)))

    // @verifies REQ-FWHUB-08
    @Test fun clinicianSelectedSockets() = check("pbmClin", def(600, mod(NPModalityParams.PbmTranscranial(NPPBMTranscranialParams(
        target = NPPBMTarget.ClinicianSelected, wavelength = NPPBMTranscranialParams.Wavelength.NM_808,
        irradianceMWcm2 = 100.0, frequencyHz = 10.0, dutyCyclePercent = 25)))))

    // @verifies REQ-FWHUB-08
    @Test fun t1Modalities() {
        check("nasal", def(600, mod(NPModalityParams.PbmIntranasal(NPPBMIntranasalParams(
            wavelength = NPPBMTranscranialParams.Wavelength.NM_808, irradianceMWcm2 = 60.0, frequencyHz = 40.0, dutyCyclePercent = 25)))))
        check("eegAll", def(600, mod(NPModalityParams.EegNeurofeedback(NPEEGNeurofeedbackParams()))))
        check("eegCustom", def(600, mod(NPModalityParams.EegNeurofeedback(NPEEGNeurofeedbackParams(
            channels = NPEEGNeurofeedbackParams.ChannelSelection.CUSTOM, customChannels = listOf("Fp1", "P4"), closedLoopEnabled = false)))))
        check("eegFront", def(600, mod(NPModalityParams.EegNeurofeedback(NPEEGNeurofeedbackParams(
            channels = NPEEGNeurofeedbackParams.ChannelSelection.FRONT)))))
        check("eegCentral", def(600, mod(NPModalityParams.EegNeurofeedback(NPEEGNeurofeedbackParams(
            channels = NPEEGNeurofeedbackParams.ChannelSelection.CENTRAL)))))
        check("bes", def(600, mod(NPModalityParams.BesTacs(NPBESTacsParams(frequencyHz = 10.0, intensityMilliamps = 0.8)))))
        check("tdcs", def(600, mod(NPModalityParams.Tdcs(NPTDCSParams(
            intensityMilliamps = 1.0, electrodePairs = listOf(listOf("P3", "P4")))))))
        check("vns", def(600, mod(NPModalityParams.VnsHRV(NPVNSHRVParams(hrvProtocol = NPVNSHRVParams.HRVProtocol.TAVNS_SYNC)))))
        check("audioBin", def(600, mod(NPModalityParams.AudioEntrainment(NPAudioEntrainmentParams(
            binauralBeatsHz = 20.0, isochronicTonesHz = null, noiseType = null, volumeDb = 75.0, boneConductionPacer = false)))))
        check("audioPink", def(600, mod(NPModalityParams.AudioEntrainment(NPAudioEntrainmentParams(
            binauralBeatsHz = null, isochronicTonesHz = null, noiseType = NPAudioEntrainmentParams.NoiseType.PINK,
            volumeDb = 60.0, eegAdaptive = false)))))
        // 70 Hz, outside the 1-65 Hz photic zone the hub refuses (OI-FWHUB-37, -40); matches scripts/gen-hub-descriptor-golden.ts.
        check("visual", def(600, mod(NPModalityParams.VisualStimulation(NPVisualStimParams(frequencyHz = 70.0, emdrCadenceHz = 1.5)))))
    }

    // @verifies REQ-FWHUB-08
    @Test fun t2Modalities() {
        check("qeeg", def(600, mod(NPModalityParams.Qeeg21ch(NPqEEG21chParams(reference = NPqEEG21chParams.Reference.AVERAGE)))))
        check("tms", def(600, mod(NPModalityParams.Tms(NPTMSParams(
            tmsProtocol = NPTMSParams.TMSProtocol.ITBS, target = NPTMSParams.TMSTarget.M1_R, pulseCount = 600)))))
        check("deep", def(600, mod(NPModalityParams.PbmDeep1170nm(NPDeepPBM1170Params()))))
        check("ctacs", def(600, mod(NPModalityParams.ClinicalTacs(NPClinicalTacsParams(
            channelCount = 21, waveform = NPBESTacsParams.Waveform.SQUARE)))))
        check("hdtdcs", def(600, mod(NPModalityParams.HdTdcs(NPHDTdcsParams(
            target = NPTMSParams.TMSTarget.DLPFC_R, montage = NPHDTdcsParams.Montage.BILATERAL_4X1)))))
        check("cvns", def(600, mod(NPModalityParams.CervicalVns(NPCervicalVnsParams()))))
        check("vibro", def(600, mod(NPModalityParams.Vibrotactile40hz(NPVibrotactileParams(syncToVisual = false)))))
        assertTrue(compiler.build(def(600, mod(NPModalityParams.CervicalVns(NPCervicalVnsParams()))), null, null).isT2)
    }

    // @verifies REQ-FWHUB-08
    @Test fun intervalsExpandToOnAndStopAndBlockStartShiftsTheSchedule() = check("interval", def(100,
        mod(NPModalityParams.BesTacs(NPBESTacsParams(frequencyHz = 10.0, intensityMilliamps = 0.8, waveform = NPBESTacsParams.Waveform.SQUARE)),
            NPIntervalConfig(20, 10, null)),
        mod(NPModalityParams.Tdcs(NPTDCSParams(intensityMilliamps = 1.0, electrodePairs = listOf(listOf("F3", "F4")),
            rampSeconds = 45)), NPIntervalConfig(0, 0, null, startOffsetSeconds = 30))))

    // @verifies REQ-FWHUB-08 DI-SAFE-06 REQ-FWHUB-18
    @Test fun signatureCoversTheSha256OfTheSignedRegionAndLandsInTheLast64Bytes() {
        var seen: ByteArray? = null
        val c = HubDescriptorCompiler({ m -> seen = m; SignatureResult(ByteArray(64) { 7 }, "fp") }, { 1L }, { ByteArray(it) })
        val d = c.compile(def(600, pbm("808nm", 100.0)))
        // The message signed is the SHA-256 of every byte but the signature slot: the digest the hub and the safety MCU
        // both verify against (OI-FWHUB-48), not the region itself.
        assertEquals(32, seen!!.size)
        assertContentEquals(java.security.MessageDigest.getInstance("SHA-256").digest(d.blob.copyOfRange(0, d.blob.size - 64)), seen)
        assertTrue(d.blob.takeLast(64).all { it == 7.toByte() })
        assertEquals("fp", d.publicKeyFingerprint)
    }

    // @verifies REQ-FWHUB-08
    @Test fun deviceSerialIsTheReplayGuard() {
        val serial = ByteArray(32) { (it + 1).toByte() }
        val blob = compiler.build(def(600, pbm("808nm", 100.0)), serial, null).blob
        assertContentEquals(serial, blob.copyOfRange(28, 60))
    }

    // @verifies SWR-HV-08
    @Test fun theDescriptorStatesTheHelmetsHardwareVersion() {
        val d = def(600, pbm("808nm", 100.0))
        // None given: the default, 1 (SWR-HV-07). Given: stamped as is, in the byte after the session length.
        assertEquals(listOf<Byte>(1, 0, 0, 0), compiler.build(d, null, null).blob.copyOfRange(64, 68).toList())
        assertEquals(listOf<Byte>(1, 0, 0, 0), compiler.build(d, null, null, hardwareVersion = 1).blob.copyOfRange(64, 68).toList())
        // The stamp names the hardware profile the descriptor was built from (hardware/profiles/hw-v<N>.json): a version
        // with no profile is refused, not stamped onto another version's figures. Version 1 is the only profile so far.
        val noProfile = assertFailsWith<IllegalArgumentException> { compiler.build(d, null, null, hardwareVersion = 3) }
        assertTrue(noProfile.message!!.contains("no hardware profile for hardware version 3"), noProfile.message)
        // The stamp is inside the signed region the signature covers.
        var seen: ByteArray? = null
        val c = HubDescriptorCompiler({ m -> seen = m; SignatureResult(ByteArray(64), "fp") }, { 1L }, { ByteArray(it) })
        val signed = c.compile(d, hardwareVersion = 1)
        assertEquals(1, signed.blob[64].toInt())
        assertContentEquals(java.security.MessageDigest.getInstance("SHA-256").digest(signed.blob.copyOfRange(0, signed.blob.size - 64)), seen)
        // A version a helmet cannot have is refused, not clamped.
        assertFailsWith<IllegalArgumentException> { compiler.build(d, null, null, hardwareVersion = 0) }
        assertFailsWith<IllegalArgumentException> { compiler.build(d, null, null, hardwareVersion = 16) }
    }

    // @verifies REQ-NPPS-03#c REQ-NPPS-04 REQ-NPPS-08#c REQ-NPPS-09
    @Test fun refusalsNameTheProblemAndNeverReshape() {
        assertFailsWith<IllegalArgumentException> { compiler.build(def(600, pbm("808nm", 500.0)), null, null) } // above 403 full scale
        assertFailsWith<IllegalArgumentException> { compiler.build(def(600, pbm("1064nm", 100.0)), null, null) } // above 28
        assertFailsWith<IllegalArgumentException> { compiler.build(def(600, pbm("660_808nm", 100.0)), null, null) }
        assertFailsWith<IllegalArgumentException> { compiler.build(def(600), null, null) } // nothing enabled
        assertFailsWith<IllegalArgumentException> { // a block that starts after the session ends
            compiler.build(def(60, mod(NPModalityParams.BesTacs(NPBESTacsParams()), NPIntervalConfig(0, 0, null, startOffsetSeconds = 60))), null, null)
        }
        // A zone the namespace does not hold is refused with the message every runtime gives.
        val unknown = assertFailsWith<IllegalArgumentException> { compiler.build(def(600, mod(NPModalityParams.PbmTranscranial(
            NPPBMTranscranialParams(target = NPPBMTarget.Named(listOf("No Such Zone")))))), null, null) }
        assertTrue(unknown.message.orEmpty().contains("\"No Such Zone\", which is not in the zone namespace"))
        // Two PBM blocks on the same tile that differ in duty are not one stimulus.
        val other = mod(NPModalityParams.PbmTranscranial(NPPBMTranscranialParams(
            target = NPPBMTarget.Named(listOf("Frontal")), wavelength = NPPBMTranscranialParams.Wavelength.NM_660,
            irradianceMWcm2 = 100.0, frequencyHz = 40.0, dutyCyclePercent = 10)))
        assertFailsWith<IllegalArgumentException> { compiler.build(def(600, pbm("808nm", 100.0), other), null, null) }
        // More than 64 commands is refused, not truncated: the tail of an interval protocol is its STOPs.
        assertFailsWith<IllegalArgumentException> {
            compiler.build(def(3600, mod(NPModalityParams.BesTacs(NPBESTacsParams()), NPIntervalConfig(10, 10, null))), null, null)
        }
    }

    // @verifies REQ-SW03-11
    @Test fun descriptorChunksAndReassembles() {
        val blob = compiler.compile(def(600, pbm("808nm", 100.0))).blob
        val chunks = ProtocolChunker.chunk(blob)
        assertTrue(chunks.all { it.size <= BleTransfer.MAX_WRITE_SIZE })
        // The hub's transport reassembles the stream: a 4-byte little-endian length, then the blob (REQ-FWHUB-80).
        val reassembled = chunks.flatMap { it.toList() }.drop(BleTransfer.PROTOCOL_LEN_PREFIX).toByteArray()
        assertContentEquals(blob, reassembled)
    }
}
