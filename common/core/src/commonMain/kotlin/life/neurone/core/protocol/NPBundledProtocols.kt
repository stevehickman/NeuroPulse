package life.neurone.core.protocol

import kotlin.concurrent.Volatile
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive

/**
 * The shipped protocol library as a library sees it (`REQ-NPPS-34`): what the attempt to load it came to, and a way to try
 * again. [NPBundledProtocols] is the one every app uses; a test stands in for it to fail on purpose.
 */
interface NPShippedLibrary {
    /** What the current attempt came to, making the first attempt when none has been made. A failed attempt is not repeated here. */
    fun load(): NPBundledProtocols.Load

    /**
     * Start again from the manifest when the attempt has failed, and say what that came to. An attempt still in progress is
     * joined, not followed by a second one; a loaded library is not loaded again.
     */
    fun retry(): NPBundledProtocols.Load

    /** The loaded namespace, or an empty one while the load has failed: a library offers the whole of it or none of it. */
    val namespace: NPNamespace
        get() = (load() as? NPBundledProtocols.Load.Loaded)?.namespace ?: NPNamespace()
}

/**
 * The shipped protocol library, read from the `.npps` files in
 * `protocols/predefined/` — the single source of truth for every runtime.
 *
 * Those files are compiled into [BundledProtocolFiles] at build time by the
 * `generateBundledProtocols` Gradle task, so there is nothing to keep in sync
 * by hand and nothing to load at run time (a resource path would not exist on iOS or in a browser). This object previously held the same protocols transcribed into
 * Kotlin string literals and had drifted: 8 of 17 were missing the
 * `conditions` / `references` fields added in NP-NPPS-REF-001 Rev 2.
 *
 * **Definition files load first.** `manifest.json` lists `00-zones.npps` and
 * `00-conditions.npps` before the protocols, and they are loaded in that order
 * so a protocol's zone and condition references resolve regardless of file
 * order (NP-NPPS-REF-001 §1.6). The parser gained `zone` and `condition`
 * top-level blocks in Rev 10; before that it raised on them and this loader had
 * to skip both files.
 *
 * **The library loads whole or not at all (`REQ-NPPS-34`).** Every file the manifest lists is read and parsed; one that is not
 * in the bundle, or that the core cannot parse, fails the load, and [Load.Failed] names each such file and why. A parse
 * attempted before the core is loaded (on the web, before the WebAssembly module is; the host awaits it first) throws, and
 * that is a failed file too, never an empty one: a definitions file read as empty leaves every zone and condition in it
 * unbound while the protocols that name them are still offered, which the web app did in about one load in three on
 * 2026-11-25. A failed attempt keeps nothing, so [namespace] is empty and nothing of the library is offered until [retry]
 * starts again from the manifest. Until `OI-UI-KMP-05` (5) this object read a file the core refused as empty.
 */
object NPBundledProtocols : NPShippedLibrary {

    private const val BASE = "/protocols/predefined"
    private const val MANIFEST = "manifest.json"

    private val json = Json { ignoreUnknownKeys = true }

    /** What one attempt to load the shipped library came to. */
    sealed interface Load {
        /** Every file the manifest lists was read and parsed, and this is the namespace they make. */
        class Loaded(val namespace: NPNamespace) : Load

        /** The library did not load whole: [failures] names each file that could not be read or parsed, as `file: why`. */
        class Failed(val failures: List<String>) : Load
    }

    // What an attempt reads and parses with: the compiled-in files and the core, unless a test stands in for a build or a core
    // that fails (useForTest).
    @Volatile
    private var files: (String) -> String? = { BundledProtocolFiles.files[it] }

    @Volatile
    private var parse: (String) -> List<NPProtocolEntry> = NPPSParser::parse

    /**
     * One attempt, made at most once, and the attempt after it, made only when someone tries again. Both are lazy, so every
     * caller of one attempt shares its single run: a request made while it is in progress waits for it rather than starting
     * a second, and every caller retrying the same failure moves to the same next attempt.
     */
    private class Attempt {
        private val run = lazy { loadOnce() }
        val result: Load get() = run.value
        val settled: Boolean get() = run.isInitialized()
        val next: Attempt by lazy { Attempt() }
    }

    @Volatile
    private var current = Attempt()

    override fun load(): Load = current.result

    override fun retry(): Load {
        val attempt = current
        if (attempt.settled && attempt.result is Load.Failed) current = attempt.next
        return current.result
    }

    override val namespace: NPNamespace
        get() = (load() as? Load.Loaded)?.namespace ?: NPNamespace()

    /**
     * Every file `manifest.json` lists, definitions first: zones, conditions,
     * pulse shapes and wavelength rules, then protocols and composites.
     */
    val manifestFiles: List<String> by lazy {
        val raw = readResource("$BASE/$MANIFEST")
            ?: error(
                "protocols/predefined/manifest.json is not bundled — the " +
                    "generateBundledProtocols Gradle task did not run."
            )
        listedFiles(raw)
    }

    /** Protocol and composite file names only — what a protocol library lists. */
    val protocolFiles: List<String> by lazy {
        val defs = definitionFiles.toSet()
        manifestFiles.filterNot { it in defs }
    }

    /** Zone, condition, pulse shape and wavelength rule definition file names, in load order. */
    val definitionFiles: List<String> by lazy {
        val raw = readResource("$BASE/$MANIFEST") ?: return@lazy emptyList()
        definitionsOf(raw)
    }

    /** Raw NPPS text of every bundled file, definitions first. */
    val allContents: List<String> by lazy {
        manifestFiles.map { name ->
            readResource("$BASE/$name")
                ?: error(
                    "protocols/predefined/$name is listed in manifest.json but is not on the " +
                        "resource path."
                )
        }
    }

    private fun lists(manifest: String, keys: List<String>): List<String> {
        val obj = json.parseToJsonElement(manifest).jsonObject
        return keys.flatMap { key -> obj[key]?.jsonArray?.map { it.jsonPrimitive.content } ?: emptyList() }
    }

    private fun definitionsOf(manifest: String) = lists(manifest, listOf("zones", "conditions", "pulse_shapes", "wavelength_rules"))

    private fun listedFiles(manifest: String) = definitionsOf(manifest) + lists(manifest, listOf("protocols", "composites"))

    /** Why [e] failed, as the core or the runtime said it. */
    private fun reason(e: Throwable): String = e.message?.takeIf { it.isNotBlank() } ?: (e::class.simpleName ?: "error")

    /**
     * One attempt, from the manifest: every file it lists, read and parsed, or the reason each one was not. The wavelength rules
     * are parsed for the same reason as every other file, though this runtime compiles against the shipped default rules only.
     */
    private fun loadOnce(): Load {
        val manifest = files(MANIFEST) ?: return Load.Failed(listOf("$MANIFEST: not in the bundle"))
        val listed = try {
            listedFiles(manifest)
        } catch (e: Exception) {
            return Load.Failed(listOf("$MANIFEST: ${reason(e)}"))
        }
        val failures = mutableListOf<String>()
        val parsed = mutableListOf<NPProtocolEntry>()
        for (name in listed) {
            val text = files(name)
            if (text == null) {
                failures += "$name: not in the bundle"
                continue
            }
            // Throwable, not Exception: a core that is not loaded throws an Error on the JVM (an UnsatisfiedLinkError) and a
            // JavaScript error on the web, and either is this file failing to load, never a file that defines nothing.
            try {
                parsed += parse(text)
            } catch (e: Throwable) {
                failures += "$name: ${reason(e)}"
            }
        }
        if (failures.isNotEmpty()) return Load.Failed(failures)
        return try {
            Load.Loaded(buildNamespace(parsed).namespace)
        } catch (e: Throwable) {
            Load.Failed(listOf("namespace: ${reason(e)}"))
        }
    }

    /**
     * For tests only: from the next attempt on, read files through [files] and parse with [parse]; the next attempt starts
     * afresh. With no arguments it puts back the compiled-in files and the core.
     */
    internal fun useForTest(
        files: (String) -> String? = { BundledProtocolFiles.files[it] },
        parse: (String) -> List<NPProtocolEntry> = NPPSParser::parse,
    ) {
        this.files = files
        this.parse = parse
        current = Attempt()
    }

    /** [path] is `/protocols/predefined/<file>`; the files are compiled in (see [BundledProtocolFiles]). */
    internal fun readResource(path: String): String? = BundledProtocolFiles.files[path.removePrefix("$BASE/")]
}
