package life.neurone.desktop

import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.put
import life.neurone.core.npps.NppsCore
import life.neurone.core.platform.NativeLibrary
import java.io.File

/**
 * `--check-native=<file>`: the installed app loads its two native libraries and exits, writing what happened to `<file>` (`OI-UI-KMP-02`).
 * CI installs each package it builds and runs this, so "an installed app loads both libraries on each OS" is checked on every build
 * instead of waiting for a person. Each library must come from the app's own resource directory: the build also bakes its own
 * `java.library.path` into the package, which on the build machine would let a broken package pass. It opens no window, reads and writes
 * no saved data, and touches no radio (loading the Bluetooth library starts nothing). The exit code is 0 only if both loaded and answered.
 */
internal object NativeSelfCheck {
    const val ARGUMENT = "--check-native="

    /** The report file named on the command line, or null when the app was started normally. */
    fun requested(args: Array<String>): File? = args.firstOrNull { it.startsWith(ARGUMENT) }?.removePrefix(ARGUMENT)?.let(::File)

    fun run(report: File): Int {
        val checks: List<Pair<String, () -> Unit>> = listOf(
            // A call into the core, so the library is not only found but answers.
            "neurone_npps_jni" to { NppsCore.migration(buildJsonObject { put("op", "heldLayout") }) },
            // Touching the object runs its initialiser, which loads the library; nothing is created or scanned.
            "neurone_btle_jni" to { BtleNative.hashCode() },
        )
        var ok = true
        val lines = checks.map { (name, use) ->
            val file = NativeLibrary.inAppResources(name)
            when {
                file == null -> { ok = false; "$name: FAIL, not in the app's resource directory" }
                else -> runCatching { use() }.fold(
                    { "$name: OK, loaded from $file" },
                    { ok = false; "$name: FAIL, ${it::class.simpleName}: ${it.message}" },
                )
            }
        }
        report.writeText((lines + if (ok) "OK" else "FAIL").joinToString("\n", postfix = "\n"))
        return if (ok) 0 else 1
    }
}
