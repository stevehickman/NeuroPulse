package life.neurone.shared.ui

import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.height
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.unit.dp
import androidx.compose.ui.window.DialogProperties
import life.neurone.shared.AppServices
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.stringResource

/** The question, and each answer: a profile's, by its id, and "not sure". */
const val HELD_WITHDRAWALS_QUESTION_TAG = "held_withdrawals_question"
const val HELD_WITHDRAWALS_NOT_SURE_TAG = "held_withdrawals_not_sure"
const val HELD_WITHDRAWALS_PERSON_TAG = "held_withdrawals_person_"
fun heldWithdrawalsPersonTag(profileId: String) = HELD_WITHDRAWALS_PERSON_TAG + profileId

/**
 * Whose were the withdrawals made while the app was locked (the user, 2026-12-13, `REQ-SW03-47` (g))? Asked at the unlock on an install
 * of several people, of whoever unlocked. A withdrawal is made for the person named; another person's waits until their profile is
 * opened, and "not sure" asks again at the next unlock. The words say no more than that a request was made, and what it was is not
 * shown: it is the person's who made it, and whoever unlocked may not be them. It is answered, never dismissed by a tap beside it.
 */
@Composable
internal fun HeldWithdrawalsQuestion(services: AppServices) {
    val ask by services.consentStore.askWhoseWithdrawals.collectAsState()
    if (!ask) return
    val profiles = remember(ask) { services.limitsStore.profiles }
    val unnamed = stringResource(Res.string.profile_unnamed)
    AlertDialog(
        onDismissRequest = {},
        properties = DialogProperties(dismissOnBackPress = false, dismissOnClickOutside = false),
        modifier = Modifier.testTag(HELD_WITHDRAWALS_QUESTION_TAG),
        title = { Text(stringResource(Res.string.held_request_ask_title)) },
        text = {
            Column {
                Text(stringResource(Res.string.held_request_ask_body))
                Spacer(Modifier.height(8.dp))
                profiles.forEach { profile ->
                    TextButton(
                        onClick = { services.consentStore.attributeHeldWithdrawals(profile.id) },
                        modifier = Modifier.testTag(heldWithdrawalsPersonTag(profile.id)),
                    ) { Text(profile.name.ifBlank { unnamed }) }
                }
            }
        },
        confirmButton = {},
        dismissButton = {
            TextButton(
                onClick = { services.consentStore.askLaterAboutHeldWithdrawals() },
                modifier = Modifier.testTag(HELD_WITHDRAWALS_NOT_SURE_TAG),
            ) { Text(stringResource(Res.string.held_request_ask_not_sure)) }
        },
    )
}
