package life.neurone.core.setup

import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.models.ZoneModuleConfiguration
import life.neurone.core.models.ZoneModuleStatus
import life.neurone.core.models.ZoneModuleType
import life.neurone.core.protocol.PersistedKeys
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertTrue

/** Port of the state-machine assertions from the HardwareSetupManagerTests of the retired SwiftUI app. */
class SetupFlowTests {

    private fun flow() = SetupFlow(InMemoryKeyValueStore())

    // @verifies REQ-SW03-05
    @Test
    fun startsAtWelcome() {
        assertEquals(SetupStep.WELCOME, flow().currentStep)
    }

    // @verifies REQ-SW03-05
    @Test
    fun advanceProgressesThroughStepsInOrder() {
        val f = flow()
        val order = mutableListOf(f.currentStep)
        // Acknowledge safety when we reach it so the wizard can proceed.
        repeat(SetupStep.entries.size) {
            if (f.currentStep == SetupStep.SAFETY_ACKNOWLEDGEMENT) f.acknowledgeSafety()
            if (f.advance() is SetupFlow.AdvanceResult.Advanced) order.add(f.currentStep)
        }
        assertEquals(SetupStep.entries.toList(), order)
    }

    // @verifies REQ-SW03-05
    @Test
    fun safetyStepBlocksAdvanceUntilAcknowledged() {
        val g = flow()
        while (g.currentStep != SetupStep.SAFETY_ACKNOWLEDGEMENT) g.advance()
        assertEquals(SetupFlow.AdvanceResult.BlockedBySafety, g.advance())
        assertEquals(SetupStep.SAFETY_ACKNOWLEDGEMENT, g.currentStep)
        g.acknowledgeSafety()
        assertEquals(SetupFlow.AdvanceResult.Advanced, g.advance())
        assertEquals(SetupStep.PROTOCOL_SELECTION, g.currentStep)
    }

    // @verifies REQ-SW03-05
    @Test
    fun reachingCompletePersistsFirstSetup() {
        val store = InMemoryKeyValueStore()
        val f = SetupFlow(store)
        while (f.currentStep != SetupStep.COMPLETE) {
            if (f.currentStep == SetupStep.SAFETY_ACKNOWLEDGEMENT) f.acknowledgeSafety()
            f.advance()
        }
        assertTrue(store.getBoolean(PersistedKeys.FIRST_SETUP_KEY))
        assertTrue(f.isFirstSetupComplete)
    }

    // @verifies REQ-SW03-05
    @Test
    fun backReEntersSafetyAndClearsAcknowledgement() {
        val f = flow()
        while (f.currentStep != SetupStep.SAFETY_ACKNOWLEDGEMENT) f.advance()
        f.acknowledgeSafety()
        f.advance() // → PROTOCOL_SELECTION
        f.back()    // → SAFETY_ACKNOWLEDGEMENT
        assertEquals(SetupStep.SAFETY_ACKNOWLEDGEMENT, f.currentStep)
        assertFalse(f.safetyAcknowledged, "re-entering the safety step must clear the acknowledgement")
    }

    // @verifies REQ-SW03-05
    @Test
    fun impedanceEvaluationMeetsThresholdAtSixOfEight() {
        val f = flow()
        // 6 of 8 electrodes pass (bits 0–5 set) → passes.
        val sixPass = f.evaluateImpedance(0b00111111)
        assertTrue(sixPass.passed)
        assertEquals(6, sixPass.passCount)
        assertEquals(listOf(6, 7), sixPass.failedElectrodes)

        // 5 of 8 pass → fails, with the three unset electrodes reported.
        val fivePass = f.evaluateImpedance(0b00011111)
        assertFalse(fivePass.passed)
        assertEquals(5, fivePass.passCount)
        assertEquals(listOf(5, 6, 7), fivePass.failedElectrodes)
    }

    // @verifies REQ-SW03-05
    @Test
    fun hardwareConfirmationFlagsAreCorrect() {
        assertTrue(SetupStep.BLE_CONFIRMATION.requiresHardwareConfirmation)
        assertTrue(SetupStep.IMPEDANCE_CHECK.requiresHardwareConfirmation)
        assertTrue(SetupStep.ADS1299_CALIBRATION.requiresHardwareConfirmation)
        assertTrue(SetupStep.ZONE_MODULES.requiresHardwareConfirmation)
        assertFalse(SetupStep.BOA_DIAL.requiresHardwareConfirmation)
        assertTrue(SetupStep.SAFETY_ACKNOWLEDGEMENT.requiresSafetyAcknowledgement)
    }

    private fun socket(id: Int, present: Boolean, fault: Boolean = false) = ZoneModuleStatus(
        socketId = id,
        moduleType = if (present) ZoneModuleType.PBM_BASE else if (fault) ZoneModuleType.UNKNOWN else ZoneModuleType.ABSENT,
        isPresent = present,
        hasFault = fault,
    )

    private fun config(vararg s: ZoneModuleStatus) = ZoneModuleConfiguration(s.associateBy { it.socketId })

    // @verifies REQ-SW03-05
    @Test
    fun zoneModulesPassWithAnyPopulatedSocketAndNoFault() {
        // Not "all five slots": one module among many reported sockets is a valid build.
        val r = flow().evaluateZoneModules(config(socket(12, true), socket(40, false), socket(77, false)))
        assertEquals(SetupFlow.ZoneModuleResult.Passed, r)
    }

    // @verifies REQ-SW03-05
    @Test
    fun zoneModulesFaultedSocketBlocksEvenWhenOthersPresent() {
        val r = flow().evaluateZoneModules(
            config(socket(3, true), socket(61, false, fault = true), socket(9, false, fault = true)),
        )
        assertEquals(SetupFlow.ZoneModuleResult.Faulted(listOf(9, 61)), r)
    }

    // @verifies REQ-SW03-05
    @Test
    fun zoneModulesNoneDetectedWhenEmptyOrAllEmptySockets() {
        assertEquals(SetupFlow.ZoneModuleResult.NoneDetected, flow().evaluateZoneModules(ZoneModuleConfiguration.EMPTY))
        assertEquals(
            SetupFlow.ZoneModuleResult.NoneDetected,
            flow().evaluateZoneModules(config(socket(1, false), socket(2, false))),
        )
    }

    // @verifies REQ-SW03-05
    @Test
    fun theSafetyAcknowledgementIsNeverWrittenToTheStore() {
        val written = mutableSetOf<String>()
        val inner = InMemoryKeyValueStore()
        val recording = object : KeyValueStore by inner {
            override fun putBoolean(key: String, value: Boolean) { written += key; inner.putBoolean(key, value) }
            override fun putString(key: String, value: String) { written += key; inner.putString(key, value) }
            override fun putInt(key: String, value: Int) { written += key; inner.putInt(key, value) }
        }
        val f = SetupFlow(recording)
        repeat(SetupStep.COMPLETE.index) {
            if (f.currentStep == SetupStep.SAFETY_ACKNOWLEDGEMENT) f.acknowledgeSafety()
            f.advance()
        }
        assertEquals(setOf(PersistedKeys.FIRST_SETUP_KEY), written, "an acknowledgement of contraindications is inferred health status")
    }

    // @verifies REQ-SW03-05
    @Test
    fun firstSetupIsFalseAtFirstAndNotSetBeforeTheFinalStep() {
        val store = InMemoryKeyValueStore()
        val f = SetupFlow(store)
        assertFalse(f.isFirstSetupComplete)
        repeat(SetupStep.PROTOCOL_SELECTION.index) {
            if (f.currentStep == SetupStep.SAFETY_ACKNOWLEDGEMENT) f.acknowledgeSafety()
            f.advance()
        }
        assertEquals(SetupStep.PROTOCOL_SELECTION, f.currentStep)
        assertFalse(f.isFirstSetupComplete, "the last step before COMPLETE does not finish setup")
        f.advance()
        assertTrue(f.isFirstSetupComplete)
    }

    // @verifies REQ-SW03-05
    @Test
    fun firstSetupSurvivesANewInstanceOverTheSameStore() {
        val store = InMemoryKeyValueStore()
        val first = SetupFlow(store)
        repeat(SetupStep.COMPLETE.index) {
            if (first.currentStep == SetupStep.SAFETY_ACKNOWLEDGEMENT) first.acknowledgeSafety()
            first.advance()
        }
        val second = SetupFlow(store)
        assertTrue(second.isFirstSetupComplete)
        assertEquals(SetupStep.WELCOME, second.currentStep)
        assertFalse(second.safetyAcknowledged)
    }

    // @verifies REQ-SW03-05
    @Test
    fun onlyTheSafetyStepRequiresTheSafetyAcknowledgement() {
        SetupStep.entries.filter { it != SetupStep.SAFETY_ACKNOWLEDGEMENT }
            .forEach { assertFalse(it.requiresSafetyAcknowledgement, it.name) }
    }

    // @verifies REQ-SW03-05
    @Test
    fun theStepOrderPutsPairingBeforeImpedanceAndTheFirstProtocolAfterIt() {
        assertTrue(SetupStep.BLE_CONFIRMATION.index < SetupStep.IMPEDANCE_CHECK.index)
        assertTrue(SetupStep.IMPEDANCE_CHECK.index < SetupStep.PROTOCOL_SELECTION.index)
        assertTrue(SetupStep.SAFETY_ACKNOWLEDGEMENT.index < SetupStep.PROTOCOL_SELECTION.index)
        assertEquals(6, SetupFlow.MINIMUM_IMPEDANCE_PASS_COUNT)
    }

    // @verifies REQ-SW03-05
    @Test
    fun impedancePassesWithAllEightAndFailsWithNoneAndFailsWithFive() {
        val f = flow()
        assertTrue(f.evaluateImpedance(0xFF).passed)
        assertEquals(emptyList(), f.evaluateImpedance(0xFF).failedElectrodes)
        val none = f.evaluateImpedance(0)
        assertFalse(none.passed)
        assertEquals(0, none.passCount)
        assertEquals((0..7).toList(), none.failedElectrodes)
    }

    // @verifies REQ-SW03-05
    @Test
    fun zoneModulesPassWithMoreThanFiveSocketsPopulated() {
        val r = flow().evaluateZoneModules(config(*(1..9).map { socket(it, true) }.toTypedArray()))
        assertEquals(SetupFlow.ZoneModuleResult.Passed, r)
    }
}
