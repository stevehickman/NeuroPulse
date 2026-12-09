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
import androidx.compose.foundation.text.selection.SelectionContainer
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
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
import androidx.compose.ui.unit.dp
import life.neurone.core.protocol.NPQrCode
import life.neurone.shared.QrScanProblem
import life.neurone.shared.QrScanner
import life.neurone.core.protocol.NPPSError
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.NPShapeTrust
import life.neurone.shared.resources.*
import org.jetbrains.compose.resources.stringResource

// =============================================================================
// Pulse shapes: the person's shapes, sharing and importing them, and the keys the person trusts
// (OI-AUDIOHW-19, REQ-NPPS-37, REQ-NPPS-38, REQ-NPPS-39, REQ-NPPS-41). Written once, here, for every app (CLAUDE.md §20).
//
// What a shape may and may not do is the core's (shape rules and the import check); this screen asks and shows. Trust is shown and
// never a condition of use: an unverified shape is accepted when the person accepts it, and a shape that is unsigned, badly signed
// or not renderable is refused, with the reason said.
// =============================================================================

@Composable
fun PulseShapesScreen(library: NPProtocolLibrary, onDone: () -> Unit, modifier: Modifier = Modifier, scanner: QrScanner? = null) {
    var version by remember { mutableStateOf(0) }
    Column(modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(16.dp)) {
        Text(stringResource(Res.string.shapes_screen_title), style = MaterialTheme.typography.headlineMedium)
        Spacer(Modifier.height(16.dp))
        ShapeList(library, version) { version++ }
        Spacer(Modifier.height(24.dp))
        ShapeImport(library) { version++ }
        Spacer(Modifier.height(24.dp))
        TrustedKeys(library.shapeTrust, version, scanner) { version++ }
        Spacer(Modifier.height(24.dp))
        OutlinedButton(onClick = onDone) { Text(stringResource(Res.string.shapes_back)) }
    }
}

@Composable
private fun ShapeList(library: NPProtocolLibrary, version: Int, changed: () -> Unit) {
    var sharing by remember { mutableStateOf<Pair<String, String>?>(null) }
    var usedName by remember { mutableStateOf<String?>(null) }
    var editing by remember { mutableStateOf<life.neurone.core.protocol.NPPulseShapeDefinition?>(null) }
    Text(stringResource(Res.string.shapes_your_shapes), style = MaterialTheme.typography.titleMedium)
    val own = remember(version) { library.userPulseShapes.map { it.name }.toSet() }
    val shapes = remember(version) { library.pulseShapes }
    for (shape in shapes) {
        Row(Modifier.fillMaxWidth().padding(vertical = 2.dp), verticalAlignment = Alignment.CenterVertically) {
            Text(shape.name, Modifier.weight(1f))
            Text(stringResource(Res.string.shapes_active), style = MaterialTheme.typography.bodySmall)
            Switch(checked = library.isShapeActive(shape.name), onCheckedChange = { library.setShapeActive(shape.name, it); changed() })
        }
        if (shape.name in own) {
            Row {
                TextButton(onClick = { editing = shape }) { Text(stringResource(Res.string.shapes_edit)) }
                TextButton(onClick = { library.shareShapeScript(shape.name)?.let { sharing = shape.name to it } }) { Text(stringResource(Res.string.shapes_share)) }
                TextButton(onClick = {
                    usedName = if (library.deleteUserPulseShape(shape.name) is NPProtocolLibrary.ShapeResult.InUse) shape.name else null
                    changed()
                }) { Text(stringResource(Res.string.shapes_delete)) }
            }
        }
    }
    usedName?.let { Text(stringResource(Res.string.shapes_delete_used, it), color = MaterialTheme.colorScheme.error, style = MaterialTheme.typography.bodySmall) }
    editing?.let { e -> ShapeEditorDialog(library, PREVIEW_RATE_HZ, onDismiss = { editing = null }, onSaved = { editing = null; changed() }, editing = e) }
    sharing?.let { (name, text) ->
        Spacer(Modifier.height(8.dp))
        Text(stringResource(Res.string.shapes_share_title, name), style = MaterialTheme.typography.titleSmall)
        Text(stringResource(Res.string.shapes_share_note), style = MaterialTheme.typography.bodySmall)
        SelectionContainer { Text(text, style = MaterialTheme.typography.bodySmall) }
        TextButton(onClick = { sharing = null }) { Text(stringResource(Res.string.shapes_close)) }
    }
}

@Composable
private fun ShapeImport(library: NPProtocolLibrary, changed: () -> Unit) {
    var text by remember { mutableStateOf("") }
    var offers by remember { mutableStateOf<List<NPProtocolLibrary.ShapeImportOffer>?>(null) }
    var unreadable by remember { mutableStateOf(false) }
    Text(stringResource(Res.string.shapes_import_title), style = MaterialTheme.typography.titleMedium)
    OutlinedTextField(
        value = text, onValueChange = { text = it; offers = null; unreadable = false },
        label = { Text(stringResource(Res.string.shapes_import_hint)) }, modifier = Modifier.fillMaxWidth(), minLines = 3,
    )
    Button(enabled = text.isNotBlank(), onClick = {
        unreadable = false
        offers = try { library.previewShapeImport(text) } catch (e: NPPSError) { unreadable = true; null }
    }) { Text(stringResource(Res.string.shapes_import_check)) }
    if (unreadable) Text(stringResource(Res.string.shapes_import_unreadable), color = MaterialTheme.colorScheme.error)
    val found = offers
    if (found != null && found.isEmpty()) Text(stringResource(Res.string.shapes_import_none))
    found?.forEachIndexed { i, offer ->
        Spacer(Modifier.height(8.dp))
        Text(offer.shape.name, style = MaterialTheme.typography.titleSmall)
        val c = offer.check
        when {
            c.refusal == NPShapeTrust.ImportCheck.Refusal.UNSIGNED -> RefusalText(Res.string.shapes_import_unsigned)
            c.refusal == NPShapeTrust.ImportCheck.Refusal.BAD_SIGNATURE -> RefusalText(Res.string.shapes_import_bad_signature)
            c.refusal != null -> RefusalText(Res.string.shapes_import_unrenderable)
            else -> {
                Text(
                    if (c.isTrusted) stringResource(Res.string.shapes_trust_trusted, c.trustedName.orEmpty())
                    else stringResource(Res.string.shapes_trust_unverified, c.fingerprint.orEmpty()),
                )
                if (c.keyChanged) Text(stringResource(Res.string.shapes_key_changed), color = MaterialTheme.colorScheme.error)
                WaveformPreview(offer.shape, PREVIEW_RATE_HZ)
                if (offer.nameTaken) {
                    Text(stringResource(Res.string.shapes_import_name_taken, offer.shape.name), color = MaterialTheme.colorScheme.error)
                } else {
                    Button(onClick = {
                        library.acceptShapeImport(offer.shape)
                        offers = found.filterIndexed { j, _ -> j != i }
                        changed()
                    }) { Text(stringResource(Res.string.shapes_import_accept)) }
                }
            }
        }
    }
}

/** The rate a shape is drawn at when it is not yet in a tone: a shape is a fraction of a period, so any rate shows its form. */
private const val PREVIEW_RATE_HZ = 10.0

@Composable
private fun RefusalText(message: org.jetbrains.compose.resources.StringResource) {
    Text(stringResource(message), color = MaterialTheme.colorScheme.error)
}

@Composable
private fun TrustedKeys(trust: NPShapeTrust, version: Int, scanner: QrScanner?, changed: () -> Unit) {
    Text(stringResource(Res.string.shapes_keys_title), style = MaterialTheme.typography.titleMedium)
    Text(stringResource(Res.string.shapes_keys_note), style = MaterialTheme.typography.bodySmall)
    val identity = remember(version) { runCatching { trust.creatorIdentity() }.getOrNull() }
    identity?.let { (publicKey, fingerprint) ->
        Spacer(Modifier.height(8.dp))
        Text(stringResource(Res.string.shapes_keys_yours), style = MaterialTheme.typography.titleSmall)
        SelectionContainer {
            Column {
                Text(stringResource(Res.string.shapes_keys_fingerprint, fingerprint))
                Text(publicKey, style = MaterialTheme.typography.bodySmall)
            }
        }
        Spacer(Modifier.height(8.dp))
        // The key as the trusted-keys field takes it (64 hexadecimal digits), so a colleague's scan fills that field.
        val qrNote = stringResource(Res.string.shapes_keys_qr_note)
        QrCodeView(publicKey, qrNote)
        Text(qrNote, style = MaterialTheme.typography.bodySmall)
    }
    Spacer(Modifier.height(8.dp))
    val keys = remember(version) { trust.trustedKeys }
    if (keys.isEmpty()) Text(stringResource(Res.string.shapes_keys_none))
    for (k in keys) {
        Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.SpaceBetween) {
            Column(Modifier.weight(1f)) {
                Text(k.name)
                Text(stringResource(Res.string.shapes_keys_fingerprint, runCatching { trust.fingerprint(k.publicKey) }.getOrDefault(k.publicKey)), style = MaterialTheme.typography.bodySmall)
            }
            TextButton(onClick = { trust.untrust(k.publicKey); changed() }) { Text(stringResource(Res.string.shapes_keys_remove)) }
        }
    }
    var key by remember { mutableStateOf("") }
    var name by remember { mutableStateOf("") }
    var invalid by remember { mutableStateOf(false) }
    // A scan only fills the field below (`REQ-NPPS-44` (d)): the fingerprint is shown and the person still names the key and adds it.
    if (scanner != null) {
        var scanning by remember { mutableStateOf(false) }
        var scanNote by remember { mutableStateOf<org.jetbrains.compose.resources.StringResource?>(null) }
        if (scanning) {
            scanner.Preview(
                onText = { text ->
                    if (NPQrCode.isKeyText(text)) { key = text.trim().lowercase(); invalid = false; scanNote = null; scanning = false }
                    else scanNote = Res.string.shapes_keys_scan_not_key
                },
                onProblem = { why ->
                    scanNote = if (why == QrScanProblem.DENIED) Res.string.shapes_keys_scan_denied else Res.string.shapes_keys_scan_unavailable
                    scanning = false
                },
                modifier = Modifier.fillMaxWidth().height(280.dp),
            )
            TextButton(onClick = { scanning = false }) { Text(stringResource(Res.string.shapes_keys_scan_stop)) }
        } else {
            OutlinedButton(onClick = { scanNote = null; scanning = true }) { Text(stringResource(Res.string.shapes_keys_scan)) }
        }
        scanNote?.let { RefusalText(it) }
    }
    OutlinedTextField(key, { key = it; invalid = false }, label = { Text(stringResource(Res.string.shapes_keys_add_public)) }, modifier = Modifier.fillMaxWidth())
    // The fingerprint of what was typed, so the person can compare it with what the creator read out before trusting it.
    runCatching { trust.fingerprint(key.trim().lowercase()) }.getOrNull()?.let { Text(stringResource(Res.string.shapes_keys_fingerprint, it), style = MaterialTheme.typography.bodySmall) }
    OutlinedTextField(name, { name = it }, label = { Text(stringResource(Res.string.shapes_keys_add_name)) }, modifier = Modifier.fillMaxWidth())
    if (invalid) Text(stringResource(Res.string.shapes_keys_invalid), color = MaterialTheme.colorScheme.error)
    Button(enabled = key.isNotBlank() && name.isNotBlank(), onClick = {
        if (trust.trust(key, name)) { key = ""; name = ""; invalid = false; changed() } else invalid = true
    }) { Text(stringResource(Res.string.shapes_keys_add)) }
}
