package life.neurone.shared

import life.neurone.core.protocol.NPHardwareLimits
import life.neurone.shared.ui.VNS_DEFAULT_PULSE_WIDTH_US
import life.neurone.shared.ui.pulseWidthWhenSwitched
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNull

/**
 * The `vns_hrv` editor states a pulse width or leaves it out (`OI-NPPS-VNS-01` (c)). Absent and stated are different
 * protocols, so the switch is the only way to say "none"; switched on, the width starts at the one the helmet already runs
 * when none is stated, so turning the switch on changes no stimulus until the width is edited.
 */
class ModalityEditorPulseWidthTest {

    // @verifies REQ-NPPS-49#d
    @Test
    fun switchedOff_theWidthIsAbsent_andSwitchedOn_itStartsAtTheHelmetsDefault() {
        assertNull(pulseWidthWhenSwitched(false))
        assertEquals(VNS_DEFAULT_PULSE_WIDTH_US, pulseWidthWhenSwitched(true))
        // The helmet's default is the shared constant (250 µs), not a figure of the editor's own.
        assertEquals(NPHardwareLimits.VNS_DEFAULT_PULSE_WIDTH_SECONDS * 1_000_000.0, VNS_DEFAULT_PULSE_WIDTH_US)
        assertEquals(250.0, VNS_DEFAULT_PULSE_WIDTH_US, 1e-9)
    }
}
