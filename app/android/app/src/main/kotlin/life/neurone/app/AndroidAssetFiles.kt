package life.neurone.app

import android.content.res.AssetManager
import life.neurone.core.ota.AppBundleFiles
import java.io.FileNotFoundException

/**
 * The files the app release carries in its assets (`app/src/main/assets`), for the firmware it carries (`REQ-SW03-74`; the user's
 * ruling B, 2026-12-10, `OI-OTA-01`). A name the assets do not hold reads as null; any other failure to read is thrown, and the
 * firmware source reports it as a failed read, never as an empty file.
 */
class AndroidAssetFiles(private val assets: AssetManager) : AppBundleFiles {
    override fun read(path: String): ByteArray? = try {
        assets.open(path).use { it.readBytes() }
    } catch (absent: FileNotFoundException) {
        null
    }
}
