package life.neurone.shared

import life.neurone.core.ota.AppBundleFiles
import platform.Foundation.NSBundle
import platform.Foundation.NSData
import platform.Foundation.dataWithContentsOfFile

/**
 * The files the app release carries in its main bundle, by their path from the bundle's resource folder, for the firmware it
 * carries (`REQ-SW03-74`; the user's ruling B, 2026-12-10, `OI-OTA-01`). A name the bundle does not hold reads as null.
 */
class IosBundleFiles(private val bundle: NSBundle = NSBundle.mainBundle) : AppBundleFiles {
    override fun read(path: String): ByteArray? {
        val root = bundle.resourcePath ?: return null
        return NSData.dataWithContentsOfFile("$root/$path")?.toByteArray()
    }
}
