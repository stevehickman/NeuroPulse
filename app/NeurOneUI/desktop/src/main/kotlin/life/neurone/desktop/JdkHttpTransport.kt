package life.neurone.desktop

import kotlinx.coroutines.future.await
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import java.net.URI
import java.net.http.HttpClient
import java.net.http.HttpRequest as JdkRequest
import java.net.http.HttpResponse as JdkResponse
import java.time.Duration

/**
 * The desktop [HttpTransport]: the JDK's own client, with no cookie handler, no cache and no redirects. A request that is not
 * answered (no network, a timeout, a certificate that did not verify) gives null.
 *
 * **It sends `https` only** (`SWR-MG-30` (h), `OI-PRIV-15` (ix)). A URL of any other scheme, plain `http` included, gives null and nothing is
 * sent: no connection is opened and no name is looked up. Every caller on the desktop speaks `https` (the cloud adapters, the analytics host,
 * which `AnalyticsHost` builds as `https`, the fleet relay), and the JDK client, unlike Android's and iOS's, refuses nothing in the clear by
 * itself, so this is the one place below the adapters where a credential or a health-data bundle could otherwise leave in the clear. A
 * transport made with [pinnedHttpClient] is `https` for a second reason: a plain request has no certificate for a pin to cover
 * (`REQ-SHDR-04`). Since 2026-12-10 there is no switch that turns this off; before then `httpsOnly` defaulted to false.
 */
class JdkHttpTransport internal constructor(
    private val client: HttpClient,
    /**
     * For the shared transport checks only, whose server is a plain-HTTP listener on this machine: plain `http` to a loopback **literal**
     * (`127.x.y.z`, `::1`; no name, which the host may resolve elsewhere) and to no other host, the rule every test transport keeps
     * (`SWR-MG-30` (f)). Internal, so nothing outside this module can make one, and nothing in the app does.
     */
    private val plainHttpToLoopback: Boolean,
) : HttpTransport {

    /** The transport the app uses: [client] as given, `https` only. */
    constructor(client: HttpClient = defaultClient()) : this(client, plainHttpToLoopback = false)

    override suspend fun post(request: HttpRequest): HttpResponse? = try {
        val uri = URI.create(request.url)
        if (!sendable(uri)) throw IllegalArgumentException("not an https URL")
        val builder = JdkRequest.newBuilder(uri)
            .timeout(Duration.ofSeconds(request.timeoutSeconds.toLong()))
        // Any method the caller names (the cloud object stores need DELETE and others); a GET or HEAD carries no body.
        if (request.method == "GET" || request.method == "HEAD") builder.method(request.method, JdkRequest.BodyPublishers.noBody())
        else builder.method(request.method, JdkRequest.BodyPublishers.ofByteArray(request.body))
        request.headers.forEach { (k, v) -> builder.header(k, v) }
        val answer = client.sendAsync(builder.build(), JdkResponse.BodyHandlers.ofByteArray()).await()
        HttpResponse(answer.statusCode(), answer.headers().map().mapValues { it.value.firstOrNull().orEmpty() }, answer.body())
    } catch (e: java.io.IOException) {
        null
    } catch (e: IllegalArgumentException) {
        null // a URL the JDK will not take is not an answer either
    } catch (e: java.util.concurrent.CompletionException) {
        null
    }

    /** `https`; or, for the tests' variant only, plain `http` to a loopback literal. The scheme is compared without regard to case (RFC 3986 §3.1). */
    private fun sendable(uri: URI): Boolean = when (uri.scheme?.lowercase()) {
        "https" -> true
        "http" -> plainHttpToLoopback && isLoopbackLiteral(uri.host)
        else -> false
    }

    internal companion object {
        /** No cookies, no cache, no redirects: a redirect is answered with the 3xx, so an `https` request is never carried on to a plain one. */
        fun defaultClient(): HttpClient = HttpClient.newBuilder()
            .followRedirects(HttpClient.Redirect.NEVER)
            .connectTimeout(Duration.ofSeconds(15))
            .build()

        /** `127.x.y.z` or `::1` as written, with no name resolved. */
        fun isLoopbackLiteral(host: String?): Boolean {
            val h = host?.removePrefix("[")?.removeSuffix("]") ?: return false
            return h == "::1" || Regex("127\\.\\d{1,3}\\.\\d{1,3}\\.\\d{1,3}").matches(h)
        }
    }
}

/**
 * The fleet and firmware transport (`DesktopPlatformServices.fleetTransport`, `REQ-SHDR-04`): the [pinnedHttpClient] for [pins],
 * taking `https` URLs only.
 */
fun pinnedFleetTransport(pins: List<String>): HttpTransport = pinnedFleetTransport(pins, anchors = null)

/**
 * [pinnedFleetTransport], verifying the chain against [anchors] in place of the system's roots when they are given. Only the tests'
 * loopback relay passes them (`PinnedTransportChecks`): no system root signs for 127.0.0.1.
 */
internal fun pinnedFleetTransport(pins: List<String>, anchors: java.security.KeyStore?): HttpTransport =
    JdkHttpTransport(pinnedHttpClient(pins, anchors))

/**
 * A client that accepts a server only if its certificate chain verifies as usual (against [anchors], or the system's roots when
 * null) AND its leaf public key (SPKI SHA-256, as `sha256/<base64>`) is among [pins] (`REQ-SHDR-04`). A transport made with it is
 * for the one host the pins belong to; any other host fails the pin check, which is the intended direction. The hash is the Rust
 * core's (`CLAUDE.md` §22).
 */
internal fun pinnedHttpClient(pins: List<String>, anchors: java.security.KeyStore?): HttpClient {
    val factory = javax.net.ssl.TrustManagerFactory.getInstance(javax.net.ssl.TrustManagerFactory.getDefaultAlgorithm())
    factory.init(anchors)
    val system = factory.trustManagers.filterIsInstance<javax.net.ssl.X509TrustManager>().first()
    val pinning = object : javax.net.ssl.X509TrustManager {
        override fun checkClientTrusted(chain: Array<java.security.cert.X509Certificate>, authType: String) = system.checkClientTrusted(chain, authType)

        override fun checkServerTrusted(chain: Array<java.security.cert.X509Certificate>, authType: String) {
            system.checkServerTrusted(chain, authType)
            val leaf = chain.firstOrNull() ?: throw java.security.cert.CertificateException("no certificate")
            if (spkiPin(leaf) !in pins) throw java.security.cert.CertificateException("the certificate's public key is not pinned")
        }

        override fun getAcceptedIssuers(): Array<java.security.cert.X509Certificate> = system.acceptedIssuers
    }
    val context = javax.net.ssl.SSLContext.getInstance("TLS").apply { init(null, arrayOf(pinning), null) }
    return HttpClient.newBuilder()
        .sslContext(context)
        .followRedirects(HttpClient.Redirect.NEVER)
        .connectTimeout(Duration.ofSeconds(15))
        .build()
}

/** `sha256/<base64>` of [certificate]'s SubjectPublicKeyInfo: the form a pin takes, and the value looked up in the pinned set. */
internal fun spkiPin(certificate: java.security.cert.X509Certificate): String =
    "sha256/" + java.util.Base64.getEncoder().encodeToString(life.neurone.core.platform.Digests.sha256(certificate.publicKey.encoded))

/** The build's analytics settings on a desktop run: environment variables, or system properties for a packaged app. */
fun desktopAnalyticsConfig(): life.neurone.core.analytics.AnalyticsConfig = life.neurone.core.analytics.AnalyticsConfig(
    host = System.getProperty("neurone.analytics.host") ?: System.getenv("ANALYTICS_HOST"),
    projectToken = System.getProperty("neurone.analytics.token") ?: System.getenv("POSTHOG_PROJECT_TOKEN"),
)
