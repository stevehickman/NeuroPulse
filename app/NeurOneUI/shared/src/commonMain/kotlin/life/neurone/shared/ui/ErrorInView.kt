package life.neurone.shared.ui

import androidx.compose.foundation.ExperimentalFoundationApi
import androidx.compose.foundation.relocation.BringIntoViewRequester
import androidx.compose.foundation.relocation.bringIntoViewRequester
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.runtime.withFrameNanos
import androidx.compose.ui.Modifier
import androidx.compose.ui.focus.onFocusChanged

/**
 * Scrolls this element wholly into view when an error under a text field appears ([shown]) while the field has focus. Typing keeps
 * only the line being typed in view, so an error that appears as the person types would sit just below the visible part of the
 * screen: behind the keyboard on Android, where the screens end at the top of the keyboard ([keyboardInsets]). Put it on the field
 * when the error is the field's supporting text, or on an element that holds both the field and the error. On iOS the screens reach
 * under the keyboard, so it scrolls only an error that would fall below the bottom of the screen.
 *
 * A field whose error appears only when a button under it is pressed does not need it: the error takes the place of the button,
 * which was in view.
 */
@OptIn(ExperimentalFoundationApi::class)
@Composable
internal fun Modifier.bringErrorIntoView(shown: Boolean): Modifier {
    val requester = remember { BringIntoViewRequester() }
    var focused by remember { mutableStateOf(false) }
    LaunchedEffect(shown, focused) {
        if (shown && focused) {
            // A frame later, once the error is laid out, so that it is brought into view and not only the field above it.
            withFrameNanos { }
            requester.bringIntoView()
        }
    }
    return bringIntoViewRequester(requester).onFocusChanged { focused = it.hasFocus }
}
