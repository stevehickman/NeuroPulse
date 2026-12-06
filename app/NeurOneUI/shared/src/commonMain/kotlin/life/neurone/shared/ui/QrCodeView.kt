package life.neurone.shared.ui

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.widthIn
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.unit.dp
import life.neurone.core.protocol.NPQrCode

/**
 * A QR code for [text] (`REQ-NPPS-42`). The modules are the core's (`NPQrCode`), so every platform draws the same code. It is
 * always dark on white with a four-module quiet zone, whatever the theme, because a reader needs that contrast. Draws nothing when
 * the text cannot be made into a code.
 */
@Composable
fun QrCodeView(text: String, description: String, modifier: Modifier = Modifier) {
    val modules = remember(text) { NPQrCode.encode(text) } ?: return
    val quiet = 4
    val span = modules.size + 2 * quiet
    Canvas(
        modifier.widthIn(max = 240.dp).fillMaxWidth().aspectRatio(1f).background(Color.White).semantics { contentDescription = description },
    ) {
        val cell = size.width / span
        for (y in 0 until modules.size) for (x in 0 until modules.size) {
            if (modules.isDark(x, y)) drawRect(Color.Black, Offset((x + quiet) * cell, (y + quiet) * cell), Size(cell, cell))
        }
    }
}
