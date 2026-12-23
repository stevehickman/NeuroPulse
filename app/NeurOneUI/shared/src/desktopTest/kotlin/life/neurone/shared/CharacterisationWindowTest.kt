package life.neurone.shared

import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.test.TestScope
import kotlinx.coroutines.test.runTest
import life.neurone.core.analytics.CharacterisationEnrolmentGate
import life.neurone.core.analytics.CharacterisationWindowWiring
import life.neurone.core.analytics.GeneralConsentPromptKind
import life.neurone.core.analytics.GeneralShdrConsentPrompts
import life.neurone.core.analytics.WarrantyAnalyticsGate
import life.neurone.core.analytics.WarrantyOwnerStore
import life.neurone.core.ble.CharWindowReport
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.UUID
import life.neurone.core.protocol.GattSizes
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.protocol.PersistedKeys
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.ble.NeurOneGattManager
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The helmet's CHAR_WINDOW report through the GATT manager (`REQ-FWHUB-99`; `OI-NVRAM-26`): read at link when the hub publishes
 * it, published on its own SHDR-class flow and never into the session, cleared when the link goes, and handed to
 * [CharacterisationWindowWiring] it makes the warranty owner's prompt 1 due for that helmet (`REQ-SHDR-12` (a)).
 */
@OptIn(ExperimentalCoroutinesApi::class)
class CharacterisationWindowTest {
    private class Central : BleCentral {
        val reads = mutableListOf<UUID>()
        var discovered: List<UUID> = emptyList()
        override val adapterState = AdapterState.ON
        override fun setListener(listener: BleCentralListener) {}
        override fun startScan(serviceUuid: UUID) {}
        override fun stopScan() {}
        override fun connect(deviceId: String) {}
        override fun disconnect() {}
        override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) { discovered = uuids }
        override fun enableNotifications(uuid: UUID) {}
        override fun read(uuid: UUID) { reads += uuid }
        override fun write(uuid: UUID, value: ByteArray) {}
    }

    private val charWindow = UUID.fromString(GattUuidStrings.CHAR_WINDOW_ID)
    private val ended = byteArrayOf(PersistedKeys.CURRENT_PROGRAMME_ID.toByte(), 0, GattSizes.CHAR_WINDOW_ENDED.toByte())

    // @verifies REQ-SHDR-12#a
    @Test fun the_report_is_asked_for_at_link_and_published_apart_from_the_session() = runTest {
        val central = Central()
        val manager = NeurOneGattManager(central, TestScope(testScheduler))
        manager.onConnected(HUB)
        assertTrue(charWindow in central.discovered, "asked for by name, so a central that discovers only what it is asked for finds it")
        manager.onCharacteristicsDiscovered(setOf(charWindow))
        assertTrue(charWindow in central.reads, "read at link")

        val before = manager.session.value
        manager.onCharacteristicRead(charWindow, ended)
        assertEquals(CharWindowReport(PersistedKeys.CURRENT_PROGRAMME_ID, true), manager.characterisationWindow.value)
        assertEquals(before, manager.session.value, "SHDR-class: the session is untouched")

        manager.onCharacteristicRead(charWindow, byteArrayOf(1, 0, 7))
        assertEquals(CharWindowReport(PersistedKeys.CURRENT_PROGRAMME_ID, true), manager.characterisationWindow.value,
            "a value the parser refuses leaves the last report")

        manager.onDisconnected(HUB)
        assertNull(manager.characterisationWindow.value, "the next link may be another helmet")
    }

    // @verifies REQ-SHDR-12#a
    @Test fun the_hubs_report_through_the_manager_makes_prompt_one_due_for_that_helmet() = runTest {
        val records = WarrantyOwnerStore(InMemoryKeyValueStore())
        val gate = WarrantyAnalyticsGate(records)
        val char = CharacterisationEnrolmentGate(records, gate)
        val prompts = GeneralShdrConsentPrompts(records, gate)
        assertTrue(gate.grant(HUB, 0))
        assertNotNull(char.grant(HUB))

        val manager = NeurOneGattManager(Central(), TestScope(testScheduler))
        manager.onConnected(HUB)
        manager.onCharacteristicsDiscovered(setOf(charWindow))
        manager.onCharacteristicRead(charWindow, ended)
        assertTrue(CharacterisationWindowWiring.apply(manager.characterisationWindow.value, manager.hubIdentifier.value, char))
        assertEquals(GeneralConsentPromptKind.WINDOW_ENDED, prompts.due(HUB)?.kind)
    }

    private companion object {
        const val HUB = "AA:BB:CC:00:00:01"
    }
}
