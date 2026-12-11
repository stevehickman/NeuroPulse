package life.neurone.shared

import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.runComposeUiTest
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.protocol.NPAudioEntrainmentParams
import life.neurone.core.protocol.NPModalityParams
import life.neurone.core.protocol.NPProtocolDefinition
import life.neurone.core.protocol.NPProtocolEntry
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.NPProtocolModality
import life.neurone.core.protocol.NPPulseShapeDefinition
import life.neurone.core.protocol.NPPulseShapes
import life.neurone.shared.resources.*
import life.neurone.shared.ui.LocalShapeLibrary
import life.neurone.shared.ui.PulseShapePicker
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals

/**
 * A protocol is checked against the shapes the person has (`REQ-NPPS-43` (e)): the picker offers the person's own shape and pins it
 * by name and hash, a protocol naming it validates, and one naming a shape nobody defines is an error.
 */
@OptIn(ExperimentalTestApi::class)
class PulseShapePickerTest {

    private val swell = NPPulseShapeDefinition(name = "Slow swell", dutyPercent = 80.0, rampPercent = 40.0, curve = NPPulseShapeDefinition.CURVE_LINEAR)

    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)

    private fun tone(shape: String, hash: String) = NPProtocolEntry.Single(
        NPProtocolDefinition(
            name = "Tone on $shape",
            modalities = listOf(
                NPProtocolModality(
                    params = NPModalityParams.AudioEntrainment(
                        NPAudioEntrainmentParams(binauralBeatsHz = null, isochronicTonesHz = 10.0, shape = shape, shapeHash = hash),
                    ),
                ),
            ),
        ),
    )

    /** The errors validation raises about the protocol's pulse shape. */
    private fun NPProtocolLibrary.shapeErrors(entry: NPProtocolEntry) =
        validationResult(entry).errors.filter { it.parameterKey == "shape" || it.parameterKey == "shapeHash" }

    // @verifies REQ-NPPS-43#e
    @Test
    fun thePickerOffersThePersonsOwnShape_aProtocolNamingItValidates_andOneNamingAShapeNobodyDefinesIsAnError() = runComposeUiTest {
        val library = NPProtocolLibrary(InMemoryKeyValueStore())
        assertEquals(NPProtocolLibrary.ShapeResult.Saved, library.addUserPulseShape(swell))
        var picked: Pair<String, String>? = null
        setContent {
            strings = listOf(Res.string.shape_picker_choose).associateWith { stringResource(it) }
            CompositionLocalProvider(LocalShapeLibrary provides library) {
                PulseShapePicker(selected = null, rateHz = 10.0) { name, hash -> picked = name to hash }
            }
        }

        onNodeWithText(text(Res.string.shape_picker_choose)).performClick()
        onNodeWithText("Slow swell").performClick()
        val (name, hash) = picked!!
        assertEquals("Slow swell" to NPPulseShapes.hash(swell), name to hash)

        val mine = tone(name, hash)
        val nobodys = tone("Nobody's shape", hash)
        library.save(mine)
        library.save(nobodys)
        assertEquals(emptyList(), library.shapeErrors(mine).map { it.message })
        assertEquals(1, library.shapeErrors(nobodys).size, "a shape defined nowhere is an error")
    }

    // @verifies REQ-NPPS-43#e
    @Test
    fun aProtocolNamingAShapeThePersonAddsLater_isCheckedAgainstTheShapesTheLibraryHasNow() {
        val library = NPProtocolLibrary(InMemoryKeyValueStore())
        val mine = tone("Slow swell", NPPulseShapes.hash(swell))
        library.save(mine)
        assertEquals(1, library.shapeErrors(mine).size, "no shape of that name yet")
        // The result was kept for the menu; adding the shape checks the protocol again, and it now names a shape the person has.
        assertEquals(NPProtocolLibrary.ShapeResult.Saved, library.addUserPulseShape(swell))
        assertEquals(emptyList(), library.shapeErrors(mine).map { it.message })
    }
}
