package life.neurone.shared.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import life.neurone.core.protocol.NPLimitsSet
import life.neurone.core.protocol.NPProtocolDefinition
import life.neurone.core.protocol.NPProtocolEntry
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.shared.migration.FileTransfer
import kotlinx.coroutines.launch
import androidx.compose.runtime.rememberCoroutineScope
import org.jetbrains.compose.resources.StringResource
import life.neurone.core.protocol.DeleteResult
import life.neurone.core.protocol.ProtocolAvailability
import life.neurone.core.protocol.UploadGate
import life.neurone.core.protocol.id
import life.neurone.core.protocol.isComposite
import life.neurone.core.protocol.isRunnable
import life.neurone.core.protocol.name
import org.jetbrains.compose.resources.stringResource
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.*

// Ported from the ProtocolMenuView of the retired SwiftUI app, OI-UI-KMP-05.
// Lists bundled + user protocols with availability (device tier + BIPA EEG-consent gate,
// ISC-90/ISC-45) and validation badges. Selecting an available protocol invokes [onSelect]
// (the caller uploads it via GATT once a session is wired). EEG-adaptive protocols are
// visibly disabled with the localized "brainwave data consent" message when consent is
// declined — every selection path funnels through library.availability(), exactly as the retired SwiftUI app did
// routes them through NPProtocolLibrary.availability(for:).

private sealed interface ProtocolEditor {
    data object New : ProtocolEditor
    data object Compose : ProtocolEditor
    data class Script(val text: String) : ProtocolEditor
    data class Form(val def: NPProtocolDefinition) : ProtocolEditor
    data class Modality(val def: NPProtocolDefinition) : ProtocolEditor
}

/** The name a person's saved protocols file is offered under. */
internal const val PROTOCOLS_FILE_NAME = "neurone-protocols.npps"

/** The name a copy for someone else is offered under (the share form, SWR-WO-07). */
internal const val PROTOCOLS_SHARE_FILE_NAME = "neurone-protocols-shared.npps"

@Composable
fun ProtocolMenuScreen(
    library: NPProtocolLibrary,
    consentGranted: Boolean,
    eegUnavailableMessage: String,
    limits: NPLimitsSet,
    onSelect: (NPProtocolEntry) -> Unit,
    onBack: () -> Unit,
    modifier: Modifier = Modifier,
    // The helmet's hardware version, read from the helmet (SWR-HV-06); version 1, the only one that exists, until it is.
    helmetHardwareVersion: Int = 1,
    // How the person keeps their protocols as a file (a host without save and open dialogs passes null, and the two buttons are not shown).
    fileTransfer: FileTransfer? = null,
    // A protocol to open the editor on, from the acknowledgement request's way back (SWR-SS-04).
    editRequest: NPProtocolEntry? = null,
    onEditRequestHandled: () -> Unit = {},
    // The connected helmet, whose owner's offered set the library asks for (SWR-WO-01, OI-PRIV-60); the list is read again when it changes.
    helmet: String? = null,
) {
    // Reflect the current BIPA consent into the library so EEG-adaptive rows gate live.
    library.updateEEGConsent(consentGranted)

    var editor by remember { mutableStateOf<ProtocolEditor?>(null) }
    var version by remember { mutableIntStateOf(0) } // bump to re-read the (non-observable) library
    var deleteRefused by remember { mutableStateOf<NPProtocolEntry?>(null) }
    var fileMessage by remember { mutableStateOf<StringResource?>(null) }
    var fileCounts by remember { mutableStateOf<NPProtocolLibrary.OpenResult?>(null) }
    val scope = rememberCoroutineScope()
    var refusedUpload by remember { mutableStateOf<Pair<NPProtocolEntry, UploadGate>?>(null) }

    // SWR-SS-04: an unused protocol is edited in place, a used one (or a predefined one) on a clone of its family.
    LaunchedEffect(editRequest) {
        editRequest?.let { req ->
            library.entryToEdit(req)?.let { target ->
                editor = when (target) {
                    is NPProtocolEntry.Single -> ProtocolEditor.Form(target.protocol)
                    else -> ProtocolEditor.Script(library.exportScript(target))
                }
                version++
            }
            onEditRequestHandled()
        }
    }

    // What an upload meets before any byte is sent (SWR-PL-06, SWR-HV-04): the core's gate, then the caller's upload.
    fun tryUpload(entry: NPProtocolEntry) {
        when (val gate = library.uploadGate(entry, helmetHardwareVersion)) {
            UploadGate.Allow -> onSelect(entry)
            else -> refusedUpload = entry to gate
        }
    }

    when (val e = editor) {
        is ProtocolEditor.New -> ProtocolScriptEditorScreen(
            library = library,
            initialText = NEW_PROTOCOL_TEMPLATE,
            onSaved = { editor = null; version++ },
            onCancel = { editor = null },
            modifier = modifier,
        )
        is ProtocolEditor.Compose -> ProtocolComposerScreen(
            library = library,
            onSaved = { editor = null; version++ },
            onCancel = { editor = null },
            modifier = modifier,
        )
        is ProtocolEditor.Script -> ProtocolScriptEditorScreen(
            library = library,
            initialText = e.text,
            onSaved = { editor = null; version++ },
            onCancel = { editor = null },
            modifier = modifier,
        )
        is ProtocolEditor.Form -> ProtocolEditorScreen(
            library = library,
            existing = e.def,
            onSaved = { editor = null; version++ },
            onCancel = { editor = null },
            onEditScript = {
                editor = ProtocolEditor.Script(library.exportScript(NPProtocolEntry.Single(e.def)))
            },
            onEditModalities = { editor = ProtocolEditor.Modality(e.def) },
            modifier = modifier,
        )
        is ProtocolEditor.Modality -> ModalityEditorScreen(
            library = library,
            existing = e.def,
            onSaved = { editor = null; version++ },
            onCancel = { editor = ProtocolEditor.Form(e.def) },
            modifier = modifier,
        )
        null -> {
            // What the warranty owner offers on this helmet and the person has not archived first, then what the person archived
            // (kept, and restorable). A family the owner does not offer is not listed: that is the owner's choice, kept in the owner's
            // store, and the person's own Archive and Restore never change it (SWR-WO-01, OI-PRIV-60).
            val offered = remember(version, helmet) { library.offeredProtocols.filter { it.isRunnable } }
            val archived = remember(version, helmet) {
                library.allProtocols.filter { it.isRunnable && library.isArchived(it) && library.isOffered(it) }
            }
            val protocols = offered + archived
            Column(modifier.fillMaxSize()) {
                Row(
                    modifier = Modifier.fillMaxWidth().padding(horizontal = 8.dp, vertical = 4.dp),
                    verticalAlignment = Alignment.CenterVertically,
                ) {
                    TextButton(onClick = onBack) { Text(stringResource(Res.string.consent_back_button)) }
                    Text(stringResource(Res.string.tab_protocols), style = MaterialTheme.typography.titleLarge)
                    Spacer(Modifier.weight(1f))
                    TextButton(onClick = { editor = ProtocolEditor.Compose }) { Text(stringResource(Res.string.protocol_menu_compose)) }
                    TextButton(onClick = { editor = ProtocolEditor.New }) { Text(stringResource(Res.string.protocol_menu_new)) }
                }
                if (fileTransfer != null) {
                    Row(Modifier.fillMaxWidth().padding(horizontal = 8.dp), verticalAlignment = Alignment.CenterVertically) {
                        TextButton(onClick = {
                            val text = library.exportAllScript()
                            if (text == null) { fileMessage = Res.string.web_protocols_backup_none; fileCounts = null }
                            else scope.launch {
                                fileMessage = null; fileCounts = null
                                fileTransfer.save(PROTOCOLS_FILE_NAME, text.encodeToByteArray())
                            }
                        }) { Text(stringResource(Res.string.web_protocols_backup_save)) }
                        // A copy for someone else: the share form (SWR-WO-07), which the core writes with no used flag and new ids.
                        TextButton(onClick = {
                            val text = library.shareAllScript()
                            if (text == null) { fileMessage = Res.string.web_protocols_backup_none; fileCounts = null }
                            else scope.launch {
                                fileMessage = null; fileCounts = null
                                fileTransfer.save(PROTOCOLS_SHARE_FILE_NAME, text.encodeToByteArray())
                            }
                        }) { Text(stringResource(Res.string.web_protocols_share_copy)) }
                        TextButton(onClick = {
                            scope.launch {
                                val bytes = fileTransfer.open() ?: return@launch
                                val result = library.openScript(bytes.decodeToString())
                                fileMessage = if (result.unreadable) Res.string.web_protocols_backup_unreadable else Res.string.web_protocols_backup_opened
                                fileCounts = result.takeUnless { it.unreadable }
                                version++
                            }
                        }) { Text(stringResource(Res.string.web_protocols_backup_open)) }
                    }
                    Text(
                        stringResource(Res.string.web_protocols_backup_note),
                        modifier = Modifier.padding(horizontal = 16.dp), style = MaterialTheme.typography.bodySmall,
                    )
                    fileMessage?.let { m ->
                        val c = fileCounts
                        Text(
                            if (c != null) stringResource(m, c.opened, c.refused) else stringResource(m),
                            modifier = Modifier.padding(horizontal = 16.dp), style = MaterialTheme.typography.bodySmall,
                        )
                    }
                }
                LazyColumn(
                    modifier = Modifier.fillMaxSize().padding(horizontal = 16.dp),
                    verticalArrangement = Arrangement.spacedBy(8.dp),
                ) {
                    items(protocols, key = { it.id }) { entry ->
                        val availability = library.availability(entry)
                        val validation = library.validationResult(entry, limits)
                        val editable = library.canEdit(entry)
                        val isArchived = library.isArchived(entry)
                        ProtocolRow(
                            entry = entry,
                            availability = availability,
                            errorCount = validation.errors.size,
                            warningCount = validation.warnings.size,
                            eegUnavailableMessage = eegUnavailableMessage,
                            archived = isArchived,
                            onClick = { if (availability.isAvailable && !isArchived) tryUpload(entry) },
                            onCopy = { library.cloneFamily(entry.id); version++ },
                            // One protocol of the person's own as a copy for someone else (SWR-WO-07).
                            onShare = if (fileTransfer == null || entry !in library.userProtocols) null else {
                                { scope.launch { fileTransfer.save(PROTOCOLS_SHARE_FILE_NAME, library.shareScript(entry).encodeToByteArray()) } }
                            },
                            onArchive = if (isArchived) null else { { library.archiveFamily(entry); version++ } },
                            onRestore = if (isArchived) { { library.unarchiveFamily(entry); version++ } } else null,
                            onEdit = if (!editable) null else {
                                {
                                    editor = when (entry) {
                                        is NPProtocolEntry.Single -> ProtocolEditor.Form(entry.protocol)
                                        else -> ProtocolEditor.Script(library.exportScript(entry))
                                    }
                                }
                            },
                            onDelete = if (!editable) null else {
                                {
                                    // A used family is archived, never deleted (SWR-FM-05): the dialog says so and offers it.
                                    if (library.delete(entry.id) == DeleteResult.RefusedFamilyUsed) deleteRefused = entry
                                    version++
                                }
                            },
                        )
                    }
                }
                deleteRefused?.let { e ->
                    DeleteUsedDialog(
                        onArchive = { library.archiveFamily(e); deleteRefused = null; version++ },
                        onDismiss = { deleteRefused = null },
                    )
                }
                refusedUpload?.let { (entry, gate) ->
                    when (gate) {
                        is UploadGate.UnmodifiedClone -> UnmodifiedCloneDialog(
                            onUploadSource = {
                                refusedUpload = null
                                library.allProtocols.firstOrNull { it.id == gate.sourceId }?.let { tryUpload(it) }
                            },
                            onEditClone = {
                                refusedUpload = null
                                editor = when (entry) {
                                    is NPProtocolEntry.Single -> ProtocolEditor.Form(entry.protocol)
                                    else -> ProtocolEditor.Script(library.exportScript(entry))
                                }
                            },
                            onCancel = { refusedUpload = null },
                        )
                        is UploadGate.HardwareMismatch -> HardwareMismatchDialog(
                            gate = gate,
                            variant = library.variantsFor(entry, gate.helmetVersion).firstOrNull { it.id != entry.id },
                            onUseVariant = { refusedUpload = null; tryUpload(it) },
                            onDismiss = { refusedUpload = null },
                        )
                        UploadGate.NotInLibrary -> NotInLibraryDialog(onDismiss = { refusedUpload = null })
                        else -> Unit
                    }
                }
            }
        }
    }
}

@Composable
private fun ProtocolRow(
    entry: NPProtocolEntry,
    availability: ProtocolAvailability,
    errorCount: Int,
    warningCount: Int,
    eegUnavailableMessage: String,
    onClick: () -> Unit,
    archived: Boolean = false,
    onCopy: (() -> Unit)? = null,
    onShare: (() -> Unit)? = null,
    onArchive: (() -> Unit)? = null,
    onRestore: (() -> Unit)? = null,
    onEdit: (() -> Unit)? = null,
    onDelete: (() -> Unit)? = null,
) {
    val available = availability.isAvailable
    Card(
        modifier = Modifier.fillMaxWidth().clickable(onClick = onClick),
    ) {
        Column(Modifier.padding(16.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Spacer(
                    Modifier
                        .size(10.dp)
                        .clip(CircleShape)
                        .background(if (available) Color(0xFF2E7D32) else Color(0xFFD32F2F)),
                )
                Spacer(Modifier.size(8.dp))
                Text(
                    entry.name,
                    style = MaterialTheme.typography.titleMedium,
                    color = if (available) MaterialTheme.colorScheme.onSurface
                    else MaterialTheme.colorScheme.onSurfaceVariant,
                    fontWeight = FontWeight.Medium,
                )
            }

            // The conditions this protocol targets, each a link that asks before it leaves the app (NP-COND-LINK-001).
            val conditions = when (entry) {
                is NPProtocolEntry.Single -> entry.protocol.conditions
                is NPProtocolEntry.Composite -> entry.composite.conditions
                else -> emptyList()
            }
            if (conditions.isNotEmpty()) {
                Spacer(Modifier.height(6.dp))
                ConditionChips(conditions)
            }

            val reason = unavailableReason(availability, eegUnavailableMessage)
            if (reason != null) {
                Spacer(Modifier.height(4.dp))
                Text(reason, style = MaterialTheme.typography.bodySmall, color = Color(0xFFD32F2F))
            }

            if (errorCount > 0 || warningCount > 0 || entry.isComposite || archived) {
                Spacer(Modifier.height(6.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    if (archived) Badge(stringResource(Res.string.protocol_library_archived_badge), Color(0xFF616161))
                    if (entry.isComposite) Badge(stringResource(Res.string.protocol_menu_composite), Color(0xFF5E35B1))
                    if (errorCount > 0) Badge(
                        pluralString(PluralForms(Res.string.web_validation_error_count_one, Res.string.web_validation_error_count_other, Res.string.web_validation_error_count_zero, Res.string.web_validation_error_count_two, Res.string.web_validation_error_count_few, Res.string.web_validation_error_count_many), errorCount, errorCount),
                        Color(0xFFD32F2F),
                    )
                    if (warningCount > 0) Badge(
                        pluralString(PluralForms(Res.string.web_validation_warning_count_one, Res.string.web_validation_warning_count_other, Res.string.web_validation_warning_count_zero, Res.string.web_validation_warning_count_two, Res.string.web_validation_warning_count_few, Res.string.web_validation_warning_count_many), warningCount, warningCount),
                        Color(0xFFF9A825),
                    )
                }
            }

            // Edit / delete for user (non-read-only) protocols.
            if (onEdit != null || onDelete != null || onCopy != null || onShare != null || onArchive != null || onRestore != null) {
                Spacer(Modifier.height(4.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
                    onCopy?.let { TextButton(onClick = it) { Text(stringResource(Res.string.protocol_library_copy_to_edit_action)) } }
                    onShare?.let { TextButton(onClick = it) { Text(stringResource(Res.string.web_protocols_share_copy)) } }
                    onArchive?.let { TextButton(onClick = it) { Text(stringResource(Res.string.protocol_library_archive_action)) } }
                    onRestore?.let { TextButton(onClick = it) { Text(stringResource(Res.string.protocol_library_unarchive_action)) } }
                    onEdit?.let { TextButton(onClick = it) { Text(stringResource(Res.string.ui_edit)) } }
                    onDelete?.let { TextButton(onClick = it) { Text(stringResource(Res.string.ui_delete), color = Color(0xFFD32F2F)) } }
                }
            }
        }
    }
}

@Composable
private fun Badge(text: String, color: Color) {
    Text(
        text,
        style = MaterialTheme.typography.labelSmall,
        color = Color.White,
        modifier = Modifier
            .clip(MaterialTheme.shapes.small)
            .background(color)
            .padding(horizontal = 6.dp, vertical = 2.dp),
    )
}


/** UI-side mapping of ProtocolAvailability → display reason (parity with unavailableReason in the retired SwiftUI app). */
@Composable
private fun unavailableReason(availability: ProtocolAvailability, eegUnavailableMessage: String): String? {
    return when (availability) {
        is ProtocolAvailability.Available -> null
        is ProtocolAvailability.EegConsentRequired -> eegUnavailableMessage
        is ProtocolAvailability.Unavailable ->
            if (availability.missingModalities.isEmpty()) stringResource(Res.string.protocol_avail_no_device)
            else {
                // `map` is inline, so stringResource may be called inside it; joinToString's transform is not.
                val names = availability.missingModalities.map { stringResource(modalityNameRes(it)) }
                stringResource(Res.string.protocol_avail_requires, names.joinToString(", "))
            }
    }
}
