package life.neurone.shared

import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.awaitCancellation
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.migration.EraseStep
import life.neurone.shared.resources.*
import life.neurone.shared.ui.NeurOneApp
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotSame
import kotlin.test.assertNull
import kotlin.test.assertSame
import kotlin.test.assertTrue

/** A phone starts afresh in place after the person's erase (`SWR-MG-17` (d)): the run is dropped, a new one built, and the new one says what the erase did. */
@OptIn(ExperimentalTestApi::class)
class RestartAfterEraseTest {
    private val parent = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)

    private val platform = object : PlatformServices {
        override val keyValueStore = InMemoryKeyValueStore()
        override val bleCentral = UnavailableBleCentral()
        override val protocolSigner = Ed25519ProtocolSigner()
        override val analyticsBackend = NoOpAnalyticsBackend()
        @androidx.compose.runtime.Composable
        override fun rememberBleConnectAction(): () -> Unit = {}
    }

    // The old run's coroutines are the ones that would write its state back, so they end before the new run exists.
    // @verifies SWR-MG-17#d
    @Test fun a_restart_cancels_every_coroutine_of_the_old_run_before_it_builds_the_new_one() {
        val scopes = mutableListOf<CoroutineScope>()
        var oldActiveWhenBuilt: Boolean? = null
        val holder = RestartableAppServices(parent) { scope ->
            scopes.lastOrNull()?.let { oldActiveWhenBuilt = it.isActive }
            scopes += scope
            AppServices(platform, scope)
        }
        val first = holder.current.value
        val stillRunning = first.scope.launch { awaitCancellation() }
        assertTrue(stillRunning.isActive)

        holder.restart(EraseStep.Done(keyKept = false))

        assertFalse(stillRunning.isActive, "a coroutine of the dropped run is cancelled")
        assertFalse(first.scope.isActive)
        assertEquals(false, oldActiveWhenBuilt, "the old run had stopped when the new one was built")
        val second = holder.current.value
        assertNotSame(first, second, "the screens get a new composition root")
        assertSame(platform, second.platform, "built from the same platform, whose stores read what the erase left")
        assertTrue(second.scope.isActive)
        assertTrue(parent.isActive, "the process's scope lives on")
    }

    // @verifies SWR-MG-17#d
    @Test fun the_new_run_holds_what_the_erase_reported_until_the_person_has_read_it() {
        val holder = RestartableAppServices(parent) { scope -> AppServices(platform, scope) }
        assertNull(holder.lastErase.value, "a run nobody erased says nothing")
        val done = EraseStep.Done(keyKept = true, analyticsIdsNotErased = 1, cloudAccessMayRemain = true)
        holder.restart(done)
        assertSame(done, holder.lastErase.value)
        holder.acknowledgeErase()
        assertNull(holder.lastErase.value)
    }

    private var strings: Map<StringResource, String> = emptyMap()
    private fun text(r: StringResource) = strings.getValue(r)
    private val used = listOf(
        Res.string.settings_erase_phone_done_title, Res.string.settings_erase_phone_done, Res.string.settings_erase_phone_key_kept,
        Res.string.settings_erase_phone_analytics_kept, Res.string.settings_erase_phone_cloud_kept, Res.string.common_ok,
    )

    // The screen that made the erase went with the old run, so the fresh one says it finished and what it could not do.
    // @verifies SWR-MG-17#d
    @Test fun after_a_restart_the_app_says_the_erase_finished_and_what_it_could_not_do_until_dismissed() = runComposeUiTest {
        val holder = RestartableAppServices(parent) { scope -> AppServices(platform, scope) }
        setContent {
            strings = used.associateWith { stringResource(it) }
            NeurOneApp(holder)
        }
        waitForIdle()
        onNodeWithText(text(Res.string.settings_erase_phone_done_title)).assertDoesNotExist()

        holder.restart(EraseStep.Done(keyKept = true, analyticsIdsNotErased = 2, cloudAccessMayRemain = true))
        waitForIdle()
        onNodeWithText(text(Res.string.settings_erase_phone_done_title)).assertExists()
        onNodeWithText(text(Res.string.settings_erase_phone_done)).assertExists()
        onNodeWithText(text(Res.string.settings_erase_phone_key_kept)).assertExists()
        onNodeWithText(text(Res.string.settings_erase_phone_analytics_kept)).assertExists()
        onNodeWithText(text(Res.string.settings_erase_phone_cloud_kept)).assertExists()

        onNodeWithText(text(Res.string.common_ok)).performClick()
        waitForIdle()
        onNodeWithText(text(Res.string.settings_erase_phone_done_title)).assertDoesNotExist()
        assertNull(holder.lastErase.value)
    }

    // @verifies SWR-MG-17#d
    @Test fun an_erase_that_left_nothing_behind_says_only_that_it_finished() = runComposeUiTest {
        val holder = RestartableAppServices(parent) { scope -> AppServices(platform, scope) }
        setContent {
            strings = used.associateWith { stringResource(it) }
            NeurOneApp(holder)
        }
        holder.restart(EraseStep.Done(keyKept = false))
        waitForIdle()
        onNodeWithText(text(Res.string.settings_erase_phone_done)).assertExists()
        onNodeWithText(text(Res.string.settings_erase_phone_key_kept)).assertDoesNotExist()
        onNodeWithText(text(Res.string.settings_erase_phone_analytics_kept)).assertDoesNotExist()
        onNodeWithText(text(Res.string.settings_erase_phone_cloud_kept)).assertDoesNotExist()
    }
}
