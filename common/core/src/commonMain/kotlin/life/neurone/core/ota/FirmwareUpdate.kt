package life.neurone.core.ota

import kotlinx.serialization.Serializable
import kotlinx.serialization.json.Json
import life.neurone.core.models.FirmwareVersion

// Ported from the OTAModels manifest and image models of the retired SwiftUI app, OI-UI-KMP-05.
//
// Firmware travels inside the app release (the user's ruling B, 2026-12-10, `OI-OTA-01`;
// `docs/human-input/oi-priv-106-recall-block-design.md` §14.1). On a host distributed through an app store (Android, iOS) the
// update reads its manifest and image from the app's own bundle ([BundledFirmwareSource]) and fetches nothing, so no NeurOne
// server sees the device at update time, a device that installed the release can update a helmet with no connection, and the
// version the app offers cannot drift from the image it sends. The helmet's bootloader verifies every image's Ed25519 signature
// and rollback floor whatever carried it (`REQ-SW02-15`); the app also refuses an image whose manifest names a signing key it does
// not trust ([FirmwareConfig.TRUSTED_KEY_FINGERPRINTS]). The firmware host, its certificate pins and the network fetch this
// file held before are removed (`UC-102`). The desktop and the browser have no source until their delivery is settled.

/** What the app trusts about an image. */
object FirmwareConfig {
    // PLACEHOLDER — the fingerprint of the manufacturing root key in the bootloader, in lower-case hex (`UC-330`). An image whose
    // manifest names another key is never sent to the hub (ISC-113). Replace at secure build time.
    val TRUSTED_KEY_FINGERPRINTS: Set<String> = setOf("4e455550deadbeef")
}

/** Where an app release keeps the firmware it carries, relative to the bundle's root (Android assets, the iOS main bundle). */
object BundledFirmware {
    const val MANIFEST = "firmware/manifest.json"

    /** The main processor's image of [version]: a name built from a parsed version only, so no other path can be named. */
    fun imagePath(version: FirmwareVersion): String = "firmware/main-$version.npfw"
}

/** The manifest an app release carries beside its image. */
@Serializable
data class FirmwareManifest(
    val version: String,
    /** ISO 8601 date, `yyyy-MM-dd`. */
    val releaseDate: String,
    val imageSizeBytes: Int,
    /** Expected SHA-256 of the firmware binary. The hub verifies the image; the app does not recompute this (as the Swift app did not). */
    val sha256Hex: String,
    val ed25519KeyFingerprint: String,
    val isSafetyMCUFirmware: Boolean,
    val releaseNotes: String,
) {
    /** The image to show the person, or null if the version or the date is malformed. */
    fun toFirmwareImage(): FirmwareImage? {
        if (FirmwareVersion.parse(version) == null || !DATE.matches(releaseDate)) return null
        return FirmwareImage(version, releaseDate, imageSizeBytes, ed25519KeyFingerprint, isSafetyMCUFirmware, releaseNotes)
    }
}

private val DATE = Regex("""\d{4}-\d{2}-\d{2}""")

/** A firmware image as the person sees it before confirming. */
data class FirmwareImage(
    val version: String,
    val buildDate: String,
    val imageSizeBytes: Int,
    /** Hex; shown to the person before they confirm. */
    val ed25519PublicKeyFingerprint: String,
    /** The safety MCU's firmware: it needs its own explicit confirmation. */
    val isSafetyMCUFirmware: Boolean,
    val releaseNotes: String,
)

class FirmwareUpdateException(message: String) : Exception(message)

/**
 * Where an update's manifest and image come from. The names are the network source's, which is removed: [BundledFirmwareSource],
 * the only production source, reads both from the app's own bundle and sends nothing anywhere.
 */
interface FirmwareUpdateProviding {
    suspend fun fetchManifest(): FirmwareManifest
    suspend fun downloadFirmware(version: String, expectedSizeBytes: Int): ByteArray
}

/** A file the app carries in its own bundle, by its path from the bundle's root; null when the bundle holds none of that name. */
fun interface AppBundleFiles {
    fun read(path: String): ByteArray?
}

/** The production source on Android and iOS: the manifest and image the app release carries. Every failure is a [FirmwareUpdateException]. */
class BundledFirmwareSource(private val files: AppBundleFiles) : FirmwareUpdateProviding {

    /** The manifest the release carries. A release that carries no firmware has none, and the screen then says updates are unavailable. */
    override suspend fun fetchManifest(): FirmwareManifest {
        val bytes = read(BundledFirmware.MANIFEST) ?: throw FirmwareUpdateException("this app carries no firmware")
        return try {
            JSON.decodeFromString(FirmwareManifest.serializer(), bytes.decodeToString())
        } catch (e: Exception) {
            throw FirmwareUpdateException("malformed manifest")
        }
    }

    /** The image of [version], refused unless the version parses and the image is exactly the size its manifest gives. */
    override suspend fun downloadFirmware(version: String, expectedSizeBytes: Int): ByteArray {
        val parsed = FirmwareVersion.parse(version) ?: throw FirmwareUpdateException("invalid version")
        val bytes = read(BundledFirmware.imagePath(parsed)) ?: throw FirmwareUpdateException("no image for that version")
        if (bytes.size != expectedSizeBytes) throw FirmwareUpdateException("size mismatch")
        return bytes
    }

    private fun read(path: String): ByteArray? = try {
        files.read(path)
    } catch (e: Exception) {
        throw FirmwareUpdateException("the bundle could not be read")
    }

    private companion object {
        val JSON = Json { ignoreUnknownKeys = true }
    }
}
