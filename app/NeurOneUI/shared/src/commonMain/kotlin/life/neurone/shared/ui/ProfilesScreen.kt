package life.neurone.shared.ui

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import org.jetbrains.compose.resources.stringResource
import androidx.compose.ui.unit.dp
import life.neurone.shared.AppServices
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.*
import life.neurone.core.protocol.NPIndividualProfile
import life.neurone.core.protocol.NPLimitsStore

// Port of the LimitsSettingsView (the retired SwiftUI app) "Individual" tab's profile list: add a profile, choose which
// one is active, delete one. The active profile names the person using the device — the
// composition root forwards it to the hub as the active user, so a cervical VNS cardiac cutoff is
// held for that person only (NP-SW-FAULTMSG-001 §9.2). Deactivating names nobody: the device then
// keeps assuming whoever it last knew. Per-profile limit editing is a follow-up (OI-AND-LIMITS-01).

@Composable
fun ProfilesScreen(
    store: NPLimitsStore,
    onDone: () -> Unit,
    modifier: Modifier = Modifier,
    /** The warranty owner forbids stealth on the helmet connected now (SWR-IND-02): the switch is shown, held off, and says why. */
    stealthLockedByOwner: Boolean = false,
    /**
     * No profile is open and one must be (`REQ-SW03-47` (b)): the screen asks the person to choose theirs or add one, and has no way
     * back, since nothing of a person's opens until a profile does.
     */
    choosing: Boolean = false,
    /** Remove a profile and everything kept for that person (`REQ-SW03-47` (a)); asked only after the person confirms. */
    onRemove: (String) -> Unit = { store.deleteProfile(it) },
    /** Why a profile cannot be removed: its person holds the warranty owner role (`REQ-SW03-48` (g)). Said in place of the question. */
    removalBlocked: (String) -> AppServices.RemovalBlocked? = { null },
) {
    // NPLimitsStore is not observable; mirror what this screen shows and refresh after each change.
    var profiles by remember { mutableStateOf(store.profiles) }
    var activeId by remember { mutableStateOf(store.activeProfileId) }
    var showAdd by remember { mutableStateOf(false) }
    var newName by remember { mutableStateOf("") }
    var removing by remember { mutableStateOf<NPIndividualProfile?>(null) }
    var renaming by remember { mutableStateOf<NPIndividualProfile?>(null) }

    fun refresh() {
        profiles = store.profiles
        activeId = store.activeProfileId
    }

    Column(modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(16.dp)) {
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically,
        ) {
            if (choosing) Spacer(Modifier.padding(horizontal = 24.dp)) else TextButton(onClick = onDone) { Text(stringResource(Res.string.common_back)) }
            Text(stringResource(Res.string.profile_picker_title), style = MaterialTheme.typography.titleMedium)
            Spacer(Modifier.padding(horizontal = 24.dp))
        }
        Spacer(Modifier.height(8.dp))
        if (choosing) {
            Text(stringResource(Res.string.profile_open_required), style = MaterialTheme.typography.bodyMedium)
            Spacer(Modifier.height(8.dp))
        }
        Text(stringResource(Res.string.profile_picker_hint), style = MaterialTheme.typography.bodySmall)
        Spacer(Modifier.height(16.dp))

        Button(onClick = { showAdd = true }, modifier = Modifier.fillMaxWidth()) {
            Text(stringResource(Res.string.limits_add_profile))
        }
        Spacer(Modifier.height(16.dp))

        if (profiles.isEmpty()) {
            Text(
                stringResource(Res.string.limits_no_individual_profiles_configured),
                style = MaterialTheme.typography.bodyMedium,
            )
        } else {
            val active = profiles.firstOrNull { it.id == activeId }
            Text(stringResource(Res.string.limits_active_profile), style = MaterialTheme.typography.titleSmall)
            Spacer(Modifier.height(4.dp))
            if (active != null) {
                ProfileRow(
                    profile = active,
                    isActive = true,
                    stealthLockedByOwner = stealthLockedByOwner,
                    onToggleActive = { store.setActiveProfile(null); refresh() },
                    onStealth = { on -> store.saveProfile(active.copy(stealth = on)); refresh() },
                    onDelete = { removing = active },
                    // Only the open person names their own profile: the first is made unnamed, before anything is asked.
                    onRename = { renaming = active; newName = active.name },
                )
            } else {
                Text(stringResource(Res.string.profile_picker_none_selected), style = MaterialTheme.typography.bodyMedium)
            }

            val inactive = profiles.filter { it.id != activeId }
            if (inactive.isNotEmpty()) {
                Spacer(Modifier.height(16.dp))
                Text(stringResource(Res.string.limits_profiles), style = MaterialTheme.typography.titleSmall)
                inactive.forEach { profile ->
                    Spacer(Modifier.height(4.dp))
                    ProfileRow(
                        profile = profile,
                        isActive = false,
                        stealthLockedByOwner = stealthLockedByOwner,
                        onToggleActive = { store.setActiveProfile(profile.id); refresh() },
                        onStealth = { on -> store.saveProfile(profile.copy(stealth = on)); refresh() },
                        onDelete = { removing = profile },
                    )
                }
            }
        }
    }

    removing?.let { profile ->
        val blocked = removalBlocked(profile.id)
        if (blocked != null) {
            AlertDialog(
                onDismissRequest = { removing = null },
                title = { Text(stringResource(Res.string.profile_remove_title, profile.shownName())) },
                text = {
                    Text(
                        when (blocked) {
                            AppServices.RemovalBlocked.HOLDS_OWNER_ROLE -> stringResource(Res.string.profile_remove_owner, profile.shownName())
                            AppServices.RemovalBlocked.OWNER_UNKNOWN -> stringResource(Res.string.profile_remove_owner_unknown)
                        },
                    )
                },
                confirmButton = { TextButton(onClick = { removing = null }) { Text(stringResource(Res.string.common_ok)) } },
            )
            return@let
        }
        AlertDialog(
            onDismissRequest = { removing = null },
            title = { Text(stringResource(Res.string.profile_remove_title, profile.shownName())) },
            text = { Text(stringResource(Res.string.profile_remove_body)) },
            confirmButton = {
                TextButton(onClick = {
                    onRemove(profile.id)
                    removing = null
                    refresh()
                }) { Text(stringResource(Res.string.ui_delete), color = MaterialTheme.colorScheme.error) }
            },
            dismissButton = { TextButton(onClick = { removing = null }) { Text(stringResource(Res.string.common_cancel)) } },
        )
    }

    renaming?.let { profile ->
        AlertDialog(
            onDismissRequest = { renaming = null; newName = "" },
            title = { Text(stringResource(Res.string.limits_profile_name)) },
            text = {
                OutlinedTextField(
                    value = newName,
                    onValueChange = { newName = it },
                    label = { Text(stringResource(Res.string.limits_profile_name)) },
                    singleLine = true,
                )
            },
            confirmButton = {
                TextButton(
                    enabled = newName.isNotBlank(),
                    onClick = {
                        store.saveProfile(profile.copy(name = newName.trim()))
                        newName = ""
                        renaming = null
                        refresh()
                    },
                ) { Text(stringResource(Res.string.common_ok)) }
            },
            dismissButton = { TextButton(onClick = { renaming = null; newName = "" }) { Text(stringResource(Res.string.common_cancel)) } },
        )
    }

    if (showAdd) {
        AlertDialog(
            onDismissRequest = { showAdd = false; newName = "" },
            title = { Text(stringResource(Res.string.limits_add_profile)) },
            text = {
                Column {
                    Text(stringResource(Res.string.limits_enter_a_name_for_this_individual_profile))
                    Spacer(Modifier.height(8.dp))
                    OutlinedTextField(
                        value = newName,
                        onValueChange = { newName = it },
                        label = { Text(stringResource(Res.string.limits_profile_name)) },
                        singleLine = true,
                    )
                }
            },
            confirmButton = {
                TextButton(
                    enabled = newName.isNotBlank(),
                    onClick = {
                        val profile = NPIndividualProfile(name = newName.trim())
                        store.saveProfile(profile)
                        // Added while choosing, it is the person's own: it opens at once (REQ-SW03-47).
                        if (choosing) store.setActiveProfile(profile.id)
                        newName = ""
                        showAdd = false
                        refresh()
                    },
                ) { Text(stringResource(Res.string.ui_add)) }
            },
            dismissButton = {
                TextButton(onClick = { showAdd = false; newName = "" }) {
                    Text(stringResource(Res.string.common_cancel))
                }
            },
        )
    }
}

@Composable
private fun ProfileRow(
    profile: NPIndividualProfile,
    isActive: Boolean,
    stealthLockedByOwner: Boolean,
    onToggleActive: () -> Unit,
    onStealth: (Boolean) -> Unit,
    onDelete: () -> Unit,
    /** Name this profile; offered on the open person's own profile only. */
    onRename: (() -> Unit)? = null,
) {
    val shown = profile.shownName()
    Card(Modifier.fillMaxWidth()) {
        Row(
            Modifier.fillMaxWidth().padding(12.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Column(Modifier.weight(1f)) {
                Text(shown, style = MaterialTheme.typography.titleMedium)
                if (isActive) {
                    Text(
                        stringResource(Res.string.limits_active),
                        style = MaterialTheme.typography.labelSmall,
                        color = MaterialTheme.colorScheme.primary,
                    )
                }
                if (profile.notes.isNotEmpty()) {
                    Text(profile.notes, style = MaterialTheme.typography.bodySmall)
                }
                // SWR-IND-01: the person's own choice to keep the helmet's lights dark while this profile is active. A fault always
                // shows red, and the text says so (CLAUDE.md §4.7, NP-IFU-001 IFU-10).
                val stealthLabel = stringResource(Res.string.profile_stealth_label)
                Row(verticalAlignment = Alignment.CenterVertically) {
                    Text(stealthLabel, style = MaterialTheme.typography.bodyMedium, modifier = Modifier.weight(1f))
                    Switch(
                        modifier = Modifier.semantics { contentDescription = "$stealthLabel: $shown" },
                        checked = profile.stealth && !stealthLockedByOwner,
                        enabled = !stealthLockedByOwner,
                        onCheckedChange = onStealth,
                    )
                }
                Text(
                    stringResource(if (stealthLockedByOwner) Res.string.profile_stealth_locked else Res.string.profile_stealth_hint),
                    style = MaterialTheme.typography.bodySmall,
                )
            }
            Column(horizontalAlignment = Alignment.End) {
                OutlinedButton(onClick = onToggleActive) {
                    Text(stringResource(if (isActive) Res.string.limits_deactivate else Res.string.limits_set_active))
                }
                onRename?.let { rename -> TextButton(onClick = rename) { Text(stringResource(Res.string.ui_edit)) } }
                TextButton(onClick = onDelete) {
                    Text(stringResource(Res.string.ui_delete), color = MaterialTheme.colorScheme.error)
                }
            }
        }
    }
}

/**
 * A profile's name as shown: its own, or a label for the first profile an install makes before anything is asked (`REQ-ONBOARD-01` (a),
 * `REQ-SW03-47`), until its person names it.
 */
@Composable
internal fun NPIndividualProfile.shownName(): String = name.ifBlank { stringResource(Res.string.profile_unnamed) }
