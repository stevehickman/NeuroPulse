package life.neurone.shared

import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.coroutines.suspendCancellableCoroutine
import kotlinx.coroutines.withTimeoutOrNull
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.net.isLoopbackLiteral
import kotlinx.cinterop.readBytes
import platform.CoreFoundation.CFDataGetBytePtr
import platform.CoreFoundation.CFDataGetLength
import platform.CoreFoundation.CFRelease
import platform.Foundation.NSURLAuthenticationChallenge
import platform.Foundation.NSURLAuthenticationMethodServerTrust
import platform.Foundation.NSURLCredential
import platform.Foundation.NSURLSessionAuthChallengeCancelAuthenticationChallenge
import platform.Foundation.NSURLSessionAuthChallengeDisposition
import platform.Foundation.NSURLSessionAuthChallengePerformDefaultHandling
import platform.Foundation.NSURLSessionAuthChallengeUseCredential
import platform.Foundation.credentialForTrust
import platform.Foundation.dataWithContentsOfFile
import platform.Foundation.writeToFile
import platform.Foundation.serverTrust
import platform.Security.SecCertificateCopyKey
import platform.Security.SecKeyCopyExternalRepresentation
import platform.Security.SecTrustEvaluateWithError
import platform.Security.SecTrustGetCertificateAtIndex
import platform.Security.SecTrustRef
import platform.Foundation.HTTPBody
import platform.Foundation.NSData
import platform.Foundation.NSHTTPURLResponse
import platform.Foundation.NSMutableURLRequest
import platform.Foundation.NSURL
import platform.Foundation.NSURLIsExcludedFromBackupKey
import platform.Foundation.NSURLRequest
import platform.Foundation.NSURLRequestReloadIgnoringLocalCacheData
import platform.Foundation.NSURLSession
import platform.Foundation.NSURLSessionConfiguration
import platform.Foundation.NSURLSessionTask
import platform.Foundation.NSURLSessionTaskDelegateProtocol
import platform.Foundation.dataTaskWithRequest
import platform.Foundation.setHTTPBody
import platform.Foundation.setHTTPMethod
import platform.Foundation.setValue
import platform.darwin.NSObject
import kotlin.coroutines.resume
import kotlin.time.Duration.Companion.seconds

/**
 * iOS's [HttpTransport]: an ephemeral `NSURLSession` (no cookies, no cache, no credential storage) that refuses redirects. A request
 * that is not answered (no network, a timeout, a certificate that did not verify, an answer that stops part way) gives null.
 *
 * **It sends `https` only** (`SWR-MG-30` (h), `OI-PRIV-15` (ix)). An address of any other scheme, plain `http` included, gives null and
 * the session is never handed it, so no connection is opened and no name is looked up. App Transport Security may refuse some of it too,
 * but which plain addresses it lets through (an IP literal, a local name) is the system's rule and an `Info.plist` key can change it: the
 * transport keeps the rule itself, as the desktop's and Android's do.
 */
@OptIn(ExperimentalForeignApi::class)
class IosHttpTransport internal constructor(
    /**
     * When set, the session talks to this host only: a connection is refused unless its leaf public key (SPKI SHA-256,
     * `sha256/<base64>`) is among [pins], and a server-trust challenge from any other host is refused.
     */
    private val pinnedHost: String?,
    private val pins: Set<String>,
    /**
     * For this transport's own tests only, whose server is a plain-HTTP listener on this machine: plain `http` to a loopback **literal**
     * (`isLoopbackLiteral`; no name, which the host may resolve elsewhere) and to no other host, the rule every test transport keeps
     * (`SWR-MG-30` (f)). Internal, so nothing outside this module can make one, and nothing in the app does.
     */
    private val plainHttpToLoopback: Boolean,
) : HttpTransport {

    /** The transport the app uses: `https` only. */
    constructor(pinnedHost: String? = null, pins: Set<String> = emptySet()) : this(pinnedHost, pins, plainHttpToLoopback = false)

    /** A redirect is answered with the 3xx and not followed; a pinned host's certificate is checked against its pins. */
    private class Delegate(private val pinnedHost: String?, private val pins: Set<String>) : NSObject(), NSURLSessionTaskDelegateProtocol {
        override fun URLSession(
            session: NSURLSession,
            task: NSURLSessionTask,
            willPerformHTTPRedirection: NSHTTPURLResponse,
            newRequest: NSURLRequest,
            completionHandler: (NSURLRequest?) -> Unit,
        ) = completionHandler(null)

        override fun URLSession(
            session: NSURLSession,
            didReceiveChallenge: NSURLAuthenticationChallenge,
            completionHandler: (NSURLSessionAuthChallengeDisposition, NSURLCredential?) -> Unit,
        ) {
            val space = didReceiveChallenge.protectionSpace
            val trust = space.serverTrust
            val answer = pinnedChallengeAnswer(pinnedHost, pins, space.host, space.authenticationMethod, trust)
            when {
                answer == PinnedChallengeAnswer.ACCEPT && trust != null -> completionHandler(NSURLSessionAuthChallengeUseCredential, NSURLCredential.credentialForTrust(trust))
                answer == PinnedChallengeAnswer.SYSTEM -> completionHandler(NSURLSessionAuthChallengePerformDefaultHandling, null)
                else -> completionHandler(NSURLSessionAuthChallengeCancelAuthenticationChallenge, null)
            }
        }
    }

    private val delegate = Delegate(pinnedHost, pins)

    private val session: NSURLSession = NSURLSession.sessionWithConfiguration(
        NSURLSessionConfiguration.ephemeralSessionConfiguration().apply {
            HTTPShouldSetCookies = false
            timeoutIntervalForRequest = 30.0
            requestCachePolicy = NSURLRequestReloadIgnoringLocalCacheData
        },
        delegate = delegate,
        delegateQueue = null,
    )

    override suspend fun post(request: HttpRequest): HttpResponse? {
        val url = NSURL.URLWithString(request.url)
        if (url == null || !sendable(url)) return null
        val req = NSMutableURLRequest(uRL = url).apply {
            setHTTPMethod(request.method)
            if (request.method != "GET") setHTTPBody(request.body.toNSData())
            setTimeoutInterval(request.timeoutSeconds.toDouble())
            request.headers.forEach { (k, v) -> setValue(v, forHTTPHeaderField = k) }
        }
        // The limit is on the whole call (SWR-MG-21 (f)). The session's own timeouts count how long nothing comes and start again whenever data
        // does, so a server that kept sending a little held a call open for as long as it liked.
        return withTimeoutOrNull(request.timeoutSeconds.seconds) { exchange(req) }
    }

    /** The whole answer to [request], or null. A caller that stops waiting ends the exchange too. */
    private suspend fun exchange(request: NSURLRequest): HttpResponse? = suspendCancellableCoroutine { cont ->
        val task = session.dataTaskWithRequest(request) { data, response, error ->
            val http = response as? NSHTTPURLResponse
            val answer = if (error != null || http == null) {
                null
            } else {
                @Suppress("UNCHECKED_CAST")
                val headers = (http.allHeaderFields as Map<Any?, Any?>).entries
                    .associate { (it.key as? String).orEmpty() to it.value.toString() }
                HttpResponse(http.statusCode.toInt(), headers, data?.toByteArray() ?: ByteArray(0))
            }
            if (cont.isActive) cont.resume(answer)
        }
        cont.invokeOnCancellation { task.cancel() }
        task.resume()
    }

    /** `https`; or, for the tests' variant only, plain `http` to a loopback literal. The scheme is compared without regard to case (RFC 3986 §3.1). */
    private fun sendable(url: NSURL): Boolean = when (url.scheme?.lowercase()) {
        "https" -> true
        "http" -> plainHttpToLoopback && isLoopbackLiteral(url.host)
        else -> false
    }
}

/** What [IosHttpTransport]'s delegate does with an authentication challenge. */
internal enum class PinnedChallengeAnswer {
    /** An unpinned transport, or a challenge that is not about the server's certificate: the system's own handling. */
    SYSTEM,

    /** The pinned host, its chain verified and its leaf's key is pinned: the connection goes ahead. */
    ACCEPT,

    /** A pinned session's server-trust challenge that is not ACCEPT, whatever the reason: the connection is cancelled. */
    REFUSE,
}

/**
 * The delegate's decision, apart from `NSURLSession` so a test can make it (`REQ-SHDR-04`). A pinned session never leaves a
 * server-trust challenge to the system: it talks to [pinnedHost] only (redirects are refused), so a challenge from any other host,
 * or one with no trust to evaluate, is refused rather than left unpinned. For [pinnedHost] (compared as DNS does, without regard to
 * case): the operating system's trust evaluation first, then the pin on the leaf's public key.
 */
@OptIn(ExperimentalForeignApi::class)
internal fun pinnedChallengeAnswer(pinnedHost: String?, pins: Set<String>, host: String, authenticationMethod: String, trust: SecTrustRef?): PinnedChallengeAnswer {
    if (pinnedHost == null || authenticationMethod != NSURLAuthenticationMethodServerTrust) return PinnedChallengeAnswer.SYSTEM
    if (trust == null || !host.equals(pinnedHost, ignoreCase = true)) return PinnedChallengeAnswer.REFUSE
    return if (SecTrustEvaluateWithError(trust, null) && leafSpkiPin(trust) in pins) PinnedChallengeAnswer.ACCEPT else PinnedChallengeAnswer.REFUSE
}

/**
 * `sha256/<base64>` of the leaf certificate's SubjectPublicKeyInfo, or null if its key type is not one of the four a fleet certificate
 * may use (RSA 2048 or 4096, ECDSA P-256 or P-384). The system gives the raw key; the fixed DER header that precedes it in an SPKI
 * is added here, chosen by the key's size (the same headers the Swift app's pinning used). The hash is the Rust core's.
 */
@OptIn(ExperimentalForeignApi::class, kotlin.io.encoding.ExperimentalEncodingApi::class)
internal fun leafSpkiPin(trust: SecTrustRef): String? {
    val certificate = SecTrustGetCertificateAtIndex(trust, 0) ?: return null
    val key = SecCertificateCopyKey(certificate) ?: return null
    try {
        val data = SecKeyCopyExternalRepresentation(key, null) ?: return null
        try {
            val raw = CFDataGetBytePtr(data)!!.readBytes(CFDataGetLength(data).toInt())
            val header = spkiHeader(raw) ?: return null
            val digest = life.neurone.core.platform.Digests.sha256(header + raw)
            return "sha256/" + kotlin.io.encoding.Base64.encode(digest)
        } finally {
            CFRelease(data)
        }
    } finally {
        CFRelease(key)
    }
}

private fun bytes(vararg v: Int): ByteArray = ByteArray(v.size) { v[it].toByte() }

private fun spkiHeader(raw: ByteArray): ByteArray? = when {
    raw.size == 65 && raw[0] == 4.toByte() -> bytes(0x30, 0x59, 0x30, 0x13, 0x06, 0x07, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01, 0x06, 0x08, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07, 0x03, 0x42, 0x00)
    raw.size == 97 && raw[0] == 4.toByte() -> bytes(0x30, 0x76, 0x30, 0x10, 0x06, 0x07, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01, 0x06, 0x05, 0x2b, 0x81, 0x04, 0x00, 0x22, 0x03, 0x62, 0x00)
    raw.size == 270 && raw[0] == 0x30.toByte() -> bytes(0x30, 0x82, 0x01, 0x22, 0x30, 0x0d, 0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x01, 0x05, 0x00, 0x03, 0x82, 0x01, 0x0f, 0x00)
    raw.size == 526 && raw[0] == 0x30.toByte() -> bytes(0x30, 0x82, 0x02, 0x22, 0x30, 0x0d, 0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x01, 0x05, 0x00, 0x03, 0x82, 0x02, 0x0f, 0x00)
    else -> null
}

/**
 * The hub's SHDR records, one file per helmet in the app's Application Support folder (`shdr_staging-<key>.bin`, REQ-SHDR-08 (f);
 * `OI-EDF-01` Q1: Documents shows in the Files app, and nothing needs the person to see these), as
 * `FileShdrStaging` keeps them on the JVM. The key is the warranty owner's store's salted hash for the helmet. The one unbound
 * `shdr_staging.bin` an earlier version read names no helmet and is deleted unread.
 */
@OptIn(ExperimentalForeignApi::class)
class IosShdrStaging(private val folder: String) : life.neurone.core.analytics.ShdrStaging {
    init {
        platform.Foundation.NSFileManager.defaultManager.removeItemAtPath("$folder/shdr_staging.bin", error = null)
    }

    private fun pathFor(helmetKey: String): String {
        require(helmetKey.matches(life.neurone.core.analytics.ShdrStaging.HELMET_KEY)) { "not a helmet key" }
        return "$folder/shdr_staging-$helmetKey.bin"
    }

    override fun read(helmetKey: String): ByteArray? = NSData.dataWithContentsOfFile(pathFor(helmetKey))?.toByteArray()

    override fun stage(helmetKey: String, record: ByteArray) {
        val path = pathFor(helmetKey)
        // Atomic, so a reader never sees half a record.
        check(record.toNSData().writeToFile(path, atomically = true)) { "the staged record could not be written" }
        // Transient device telemetry, not user data that needs to survive a restore: kept out of iCloud and device backups, as the Swift app did.
        NSURL.fileURLWithPath(path).setResourceValue(true, forKey = NSURLIsExcludedFromBackupKey, error = null)
    }

    override fun clear(helmetKey: String) {
        platform.Foundation.NSFileManager.defaultManager.removeItemAtPath(pathFor(helmetKey), error = null)
    }
}

/** The analytics host and project token from the host app's Info.plist (`AnalyticsHost`, `PostHogProjectToken`), set by the build. */
fun iosAnalyticsConfig(): life.neurone.core.analytics.AnalyticsConfig {
    val info = platform.Foundation.NSBundle.mainBundle.infoDictionary
    return life.neurone.core.analytics.AnalyticsConfig(
        host = info?.get("AnalyticsHost") as? String,
        projectToken = info?.get("PostHogProjectToken") as? String,
    )
}
