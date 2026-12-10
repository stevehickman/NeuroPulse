package life.neurone.core.protocol

import life.neurone.core.session.HubDescriptorCompiler
import life.neurone.core.session.ProtocolSigner
import life.neurone.core.session.SignatureResult
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * REQ-NPPS-49: an enumerated field is run as authored or refused, never given a default. The core refuses a
 * value its field table does not list (common/npps-core/tests/enumerated_fields.rs); these tests hold this
 * app's side of it. Every spelling the table lists reaches a model value, a field the protocol leaves out
 * takes the model's default, and a field the protocol sets is carried to the compiler rather than dropped.
 */
class NPPSEnumeratedFieldTests {

    private fun params(type: String, lines: String): NPModalityParams {
        val text = "protocol \"enum\" {\n    duration: 10m\n    $type {\n$lines\n    }\n}\n"
        val entry = NPPSParser.parse(text).single() as NPProtocolEntry.Single
        return entry.protocol.modalities.single().params
    }

    private fun eeg(lines: String) = (params("eeg_neurofeedback", lines) as NPModalityParams.EegNeurofeedback).params
    private fun vns(lines: String) = (params("vns_hrv", "        frequency: 25Hz\n        intensity: 0.5mA\n$lines") as NPModalityParams.VnsHRV).params

    private fun refusal(type: String, lines: String): String =
        assertFailsWith<NPPSError> { params(type, lines) }.message.orEmpty()

    // @verifies REQ-NPPS-49#d
    @Test fun everyListedSpellingReachesAModelValue() {
        for (b in NPEEGNeurofeedbackParams.EEGBand.entries) assertEquals(b, eeg("        band: ${b.name.lowercase()}").band)
        for (c in NPEEGNeurofeedbackParams.ChannelSelection.entries.filter { it != NPEEGNeurofeedbackParams.ChannelSelection.CUSTOM }) {
            assertEquals(c, eeg("        channels: ${c.name.lowercase()}").channels)
        }
        for (r in NPEEGNeurofeedbackParams.Reference.entries) assertEquals(r, eeg("        reference: ${r.rawValue}").reference)
        for (h in NPVNSHRVParams.HRVProtocol.entries) assertEquals(h, vns("        hrv_protocol: ${h.name.lowercase()}").hrvProtocol)
        for (s in NPVNSHRVParams.Side.entries) assertEquals(s, vns("        side: ${s.rawValue}").side)
        for (w in NPBESTacsParams.Waveform.entries) {
            val bes = params("bes_tacs", "        frequency: 10Hz\n        intensity: 0.5mA\n        waveform: ${w.rawValue}")
            assertEquals(w, (bes as NPModalityParams.BesTacs).params.waveform)
        }
        for (m in NPVisualStimParams.VisualMode.entries) {
            val v = params("visual_stimulation", "        frequency: 10Hz\n        mode: ${m.rawValue}")
            assertEquals(m, (v as NPModalityParams.VisualStimulation).params.mode)
        }
    }

    // @verifies REQ-NPPS-49#d
    @Test fun noiseNoneIsNoNoiseNotPink() {
        val a = params("audio_entrainment", "        binaural_hz: 10Hz\n        volume: 70dB\n        noise: none") as NPModalityParams.AudioEntrainment
        assertNull(a.params.noiseType)
        val b = params("audio_entrainment", "        binaural_hz: 10Hz\n        volume: 70dB\n        noise: brown") as NPModalityParams.AudioEntrainment
        assertEquals(NPAudioEntrainmentParams.NoiseType.BROWN, b.params.noiseType)
    }

    // @verifies REQ-NPPS-49#d
    @Test fun anAbsentFieldTakesTheDefaultAndAnUnlistedOneIsRefused() {
        val e = eeg("        closed_loop: true")
        assertEquals(NPEEGNeurofeedbackParams.EEGBand.ALPHA, e.band)
        assertEquals(NPEEGNeurofeedbackParams.ChannelSelection.ALL, e.channels)
        assertEquals(NPEEGNeurofeedbackParams.Reference.LINKED_EAR, e.reference)

        val band = refusal("eeg_neurofeedback", "        band: zzz")
        assertTrue("band 'zzz'" in band && "refused" in band, band)
        val rear = refusal("eeg_neurofeedback", "        channels: rear")
        assertTrue("channels 'rear'" in rear, rear)
        val hrv = refusal("vns_hrv", "        frequency: 25Hz\n        intensity: 0.5mA\n        hrv_protocol: tavnsSync")
        assertTrue("hrv_protocol 'tavnsSync'" in hrv, hrv)
    }

    // @verifies REQ-NPPS-49#d
    @Test fun theVnsStudyFieldsAreCarriedNotDropped() {
        val v = vns("        side: right\n        pulse_width_us: 300\n        trigger: movement_cue\n        burst: 0.5s")
        assertEquals(NPVNSHRVParams.Side.RIGHT, v.side)
        assertEquals(300.0, v.pulseWidthUs)
        assertEquals(NPVNSHRVParams.Trigger.MOVEMENT_CUE, v.trigger)
        assertEquals(0.5, v.burstSeconds)

        // Saved and read back, they are still there.
        val text = "protocol \"enum\" {\n    duration: 10m\n    vns_hrv {\n        frequency: 25Hz\n        intensity: 0.5mA\n" +
            "        side: right\n        pulse_width_us: 300\n        trigger: movement_cue\n        burst: 0.5s\n    }\n}\n"
        val again = (NPPSParser.parse(nppsRoundTrip(text)).single() as NPProtocolEntry.Single).protocol.modalities.single().params
        assertEquals(v, (again as NPModalityParams.VnsHRV).params)

        // The hub has no movement-trigger input. Before the model carried the trigger, this compiled as continuous
        // stimulation; now the compiler sees it and refuses.
        val compiler = HubDescriptorCompiler(ProtocolSigner { SignatureResult(ByteArray(64), "00") }, clockSeconds = { 1_700_000_000L }, randomBytes = { ByteArray(it) })
        val def = NPProtocolDefinition(name = "g", timingMode = NPTimingMode.Duration(600),
            modalities = listOf(NPProtocolModality(params = NPModalityParams.VnsHRV(v), interval = NPIntervalConfig.CONTINUOUS)))
        val e = assertFailsWith<Exception> { compiler.build(def, null, null) }
        assertTrue("no movement-trigger input" in (e.message ?: ""), e.message)
    }
}
