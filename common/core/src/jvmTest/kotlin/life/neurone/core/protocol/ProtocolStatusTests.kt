package life.neurone.core.protocol

import life.neurone.core.common.InMemoryKeyValueStore
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertIs
import kotlin.test.assertTrue

/** The four states the protocol menu shows (`NP-SW-001` `SWR-TC-05`; the principal, 2026-12-03). */
class ProtocolStatusTests {

    private val none: (Collection<NPModalityType>) -> List<NPModalityType> = { emptyList() }
    private val noneConsented: (Collection<NPModalityType>) -> List<NPModalityType> = { it.toList() }

    private fun library(): NPProtocolLibrary {
        val kv = InMemoryKeyValueStore()
        kv.putBoolean(NPProtocolLibrary.BIPA_ACCEPTED_KEY, true)
        return NPProtocolLibrary(kv).also { it.updateAvailability(DeviceTier.T1, smartModules = false) }
    }

    private fun pbmOnWholeVault() = NPProtocolEntry.Single(
        NPProtocolDefinition(
            name = "Whole vault",
            modalities = listOf(NPProtocolModality(params = NPModalityParams.PbmTranscranial(NPPBMTranscranialParams()))),
        ),
    )

    // @verifies SWR-TC-05#f
    @Test fun the_worst_state_wins() {
        val grey = ProtocolAvailability.Unavailable(listOf(NPModalityType.TMS))
        val ok = ProtocolAvailability.Available
        val tdcs = listOf(NPModalityType.TDCS)
        assertEquals(ProtocolStatusColour.RED, ProtocolStatus.of(grey, tdcs, eegConsentRequired = true, errorCount = 1).colour)
        assertEquals(ProtocolStatusColour.GREY, ProtocolStatus.of(grey, tdcs, eegConsentRequired = true, errorCount = 0).colour)
        assertEquals(ProtocolStatusColour.YELLOW, ProtocolStatus.of(ok, tdcs, eegConsentRequired = false, errorCount = 0).colour)
        assertEquals(ProtocolStatusColour.YELLOW, ProtocolStatus.of(ok, emptyList(), eegConsentRequired = true, errorCount = 0).colour)
        assertEquals(ProtocolStatusColour.GREEN, ProtocolStatus.of(ok, emptyList(), eegConsentRequired = false, errorCount = 0).colour)
        val all = ProtocolStatus.of(grey, tdcs, eegConsentRequired = true, errorCount = 2)
        assertEquals(tdcs, all.unconsented, "every reason is kept whichever colour wins")
        assertTrue(all.eegConsentRequired)
        assertEquals(grey, all.hardware)
    }

    // @verifies SWR-TC-05#a
    @Test fun a_validation_error_is_red() {
        assertEquals(ProtocolStatusColour.RED, library().status(pbmOnWholeVault(), errorCount = 1, unconsented = none).colour)
    }

    // @verifies SWR-TC-05#b
    @Test fun a_modality_the_helmet_lacks_or_no_helmet_is_grey() {
        val lib = library()
        lib.updateAvailability(DeviceTier.NONE, smartModules = false)
        assertEquals(ProtocolStatusColour.GREY, lib.status(pbmOnWholeVault(), 0, none).colour, "no helmet connected")
        lib.updateAvailability(DeviceTier.T1, smartModules = false)
        val tms = NPProtocolEntry.Single(NPProtocolDefinition(name = "TMS", modalities = listOf(NPProtocolModality(params = NPModalityParams.Tms(NPTMSParams())))))
        val s = lib.status(tms, 0, none)
        assertEquals(ProtocolStatusColour.GREY, s.colour, "a T2 modality on a T1 helmet")
        assertEquals(listOf(NPModalityType.TMS), (s.hardware as ProtocolAvailability.Unavailable).missingModalities)
    }

    // @verifies SWR-TC-05#c
    @Test fun a_named_zone_whose_socket_is_empty_is_grey_and_names_the_socket() {
        val lib = library()
        val entry = pbmOnWholeVault()
        val needed = (entry.protocol.modalities.single().params as NPModalityParams.PbmTranscranial).params.target.resolveSockets()
        assertEquals(ProtocolStatusColour.GREEN, lib.status(entry, 0, none).colour, "no inventory reported: nothing is marked missing")
        lib.updateModuleInventory(needed.toSet())
        assertEquals(ProtocolStatusColour.GREEN, lib.status(entry, 0, none).colour, "every socket the zone needs is filled")
        lib.updateModuleInventory(needed.drop(1).toSet())
        val s = lib.status(entry, 0, none)
        assertEquals(ProtocolStatusColour.GREY, s.colour)
        val hw = assertIs<ProtocolAvailability.Unavailable>(s.hardware)
        assertEquals(listOf(needed.first()), hw.missingSockets)
    }

    // @verifies SWR-TC-05#d
    @Test fun a_modality_without_consent_is_yellow() {
        val s = library().status(pbmOnWholeVault(), 0, noneConsented)
        assertEquals(ProtocolStatusColour.YELLOW, s.colour)
        assertEquals(listOf(NPModalityType.PBM_TRANSCRANIAL), s.unconsented)
    }

    // @verifies SWR-TC-05#e
    @Test fun a_protocol_that_can_run_completely_is_green() {
        assertEquals(ProtocolStatusColour.GREEN, library().status(pbmOnWholeVault(), 0, none).colour)
    }

    // @verifies SWR-TC-04#b
    @Test fun a_composite_reports_every_modality_of_its_layers() {
        val lib = library()
        val composite = lib.bundledProtocols.filterIsInstance<NPProtocolEntry.Composite>().firstOrNull()
            ?: lib.allProtocols.filterIsInstance<NPProtocolEntry.Composite>().first()
        val expected = composite.composite.layers.mapNotNull { layer ->
            lib.allProtocols.filterIsInstance<NPProtocolEntry.Single>().firstOrNull { it.protocol.name == layer.protocolName }
        }.flatMap { s -> s.protocol.modalities.filter { it.enabled }.map { it.modalityType } }.distinct()
        assertTrue(expected.isNotEmpty())
        assertEquals(expected, lib.modalitiesOf(composite))
    }
}
