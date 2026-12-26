package life.neurone.shared.text

import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import life.neurone.core.protocol.NPValidationText
import life.neurone.shared.ui.ValidationStrings
import org.jetbrains.compose.resources.ExperimentalResourceApi
import org.jetbrains.compose.resources.ResourceEnvironment
import org.jetbrains.compose.resources.getString
import org.jetbrains.compose.resources.rememberResourceEnvironment

/**
 * Makes the messages of the validator and the compiler readable. The core returns locale keys and positional arguments,
 * never text (CLAUDE.md §17), and resolves them through [NPValidationText], which is synchronous. Compose resources are
 * read asynchronously, so the messages (`VALIDATE_*`, `SOCKET_ERR_*`) and the names a message carries as an argument
 * (`MODALITY_*_NAME`, `ZONE_AXIS_*`) are read once here and the resolver answers from that table. A host that already
 * installed a resolver (Android's, from its own resources) is left alone. Before this finishes, or if the resources
 * cannot be read, a message renders as its key, which is visible rather than silent.
 *
 * The language is the composition's, as it is for every other text on the screen. A `getString` that is given no environment
 * asks the JVM for the screen's resolution, which fails where there is no display.
 */
@OptIn(ExperimentalResourceApi::class)
@Composable
fun InstallValidationText() {
    val environment = rememberResourceEnvironment()
    LaunchedEffect(Unit) { installValidationText(environment) }
}

@OptIn(ExperimentalResourceApi::class)
private suspend fun installValidationText(environment: ResourceEnvironment) {
    if (NPValidationText.isInstalled) return
    val templates = try {
        ValidationStrings.all.mapValues { (_, resource) -> getString(environment, resource) }
    } catch (e: Exception) {
        return
    }
    if (NPValidationText.isInstalled) return
    NPValidationText.use { key, args -> templates[key.lowercase()]?.let { fill(it, args) } }
}

private val placeholder = Regex("%(\\d+)\\$[sd]")

/** `%1$s` is the first argument, as sync-locales writes them. */
private fun fill(template: String, args: List<String>): String =
    placeholder.replace(template) { match -> args.getOrNull(match.groupValues[1].toInt() - 1) ?: match.value }
