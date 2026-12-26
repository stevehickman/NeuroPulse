package life.neurone.shared

import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.runComposeUiTest
import life.neurone.shared.text.InstallValidationText

/** Reads the words of the core's messages as the app does when it starts, for a test that has no screen of its own. */
@OptIn(ExperimentalTestApi::class)
fun installCoreMessageText() = runComposeUiTest {
    setContent { InstallValidationText() }
    waitForIdle()
}
