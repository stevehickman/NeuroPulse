package life.neurone.shared

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import life.neurone.core.consent.HeldWithdrawalAlerts
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.held_request_notify
import life.neurone.shared.resources.notify_action_required
import life.neurone.shared.resources.ui_app_title
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.getString

/**
 * The reminder that a withdrawal made while locked waits for an unlock (`REQ-SW03-47` (g)), as the host's notifications. Its words say
 * only that a request made while the app was locked waits and that an unlock finishes it: it may show on the lock screen of a device
 * several people use, so it names no person, no consent and no study.
 *
 * The words are read before the notification is posted, so a withdrawal made at once after the one that posted it could be withdrawn
 * first; each posting and withdrawal therefore takes [order], and a reminder already withdrawn is never posted after.
 *
 * [text] reads each word. The hosts read in the system's resource environment; a test on a runner with no display reads in its
 * composition's, since reading the system's throws there and no reminder would be posted (as for a consumable reminder, `showReminderIn`).
 */
internal class HeldWithdrawalReminders(
    private val notifier: ReminderNotifier,
    private val scope: CoroutineScope,
    private val text: suspend (StringResource) -> String = { getString(it) },
) : HeldWithdrawalAlerts {
    private val order = Mutex()
    private val withdrawn = mutableSetOf<String>()

    override fun schedule(id: String, afterDays: Int) {
        scope.launch {
            val title = text(Res.string.ui_app_title)
            val subtitle = text(Res.string.notify_action_required)
            val body = text(Res.string.held_request_notify)
            order.withLock { if (id !in withdrawn) notifier.schedule(id, title, subtitle, body, afterDays * SECONDS_PER_DAY) }
        }
    }

    override fun cancel(id: String) {
        scope.launch {
            order.withLock {
                withdrawn += id
                notifier.cancel(id)
            }
        }
    }

    private companion object {
        const val SECONDS_PER_DAY = 86_400L
    }
}
