package life.neurone.app

import kotlinx.coroutines.suspendCancellableCoroutine
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.net.isLoopbackLiteral
import okhttp3.Call
import okhttp3.Callback
import okhttp3.CertificatePinner
import okhttp3.CookieJar
import okhttp3.HttpUrl
import okhttp3.HttpUrl.Companion.toHttpUrlOrNull
import okhttp3.Interceptor
import okhttp3.MediaType.Companion.toMediaTypeOrNull
import okhttp3.OkHttpClient
import okhttp3.RequestBody.Companion.toRequestBody
import okhttp3.Response
import java.io.IOException
import java.security.cert.X509Certificate
import java.util.concurrent.TimeUnit
import javax.net.ssl.SSLPeerUnverifiedException
import kotlin.coroutines.resume

/**
 * Android's [HttpTransport]: OkHttp, with no cookies, no cache and no redirects. A request that is not answered (no network, a
 * timeout, a certificate that did not verify, an answer that stops part way) gives null.
 *
 * **It sends `https` only** (`SWR-MG-30` (h), `OI-PRIV-15` (ix)). A URL of any other scheme, plain `http` included, gives null and nothing is
 * sent: no connection is opened and no name is looked up. Android refuses cleartext by default for an app that targets API 28 or later, and this
 * one targets 35, but that is the system's rule and a network security configuration can change it: the transport keeps the rule itself, as
 * the desktop's and iOS's do. A transport made with [pinnedClient] is `https` for a second reason: a plain request has no certificate for a
 * pin to cover (`REQ-SHDR-04`).
 */
class OkHttpTransport internal constructor(
    private val client: OkHttpClient,
    /**
     * For the shared transport checks only, whose server is a plain-HTTP listener on this machine: plain `http` to a loopback **literal**
     * (`isLoopbackLiteral`; no name, which the host may resolve elsewhere) and to no other host, the rule every test transport keeps
     * (`SWR-MG-30` (f)). Internal, so nothing outside this module can make one, and nothing in the app does.
     */
    private val plainHttpToLoopback: Boolean,
) : HttpTransport {

    /** The transport the app uses: [client] as given, `https` only. */
    constructor(client: OkHttpClient = defaultClient()) : this(client, plainHttpToLoopback = false)

    override suspend fun post(request: HttpRequest): HttpResponse? = suspendCancellableCoroutine { cont ->
        val contentType = request.headers.entries.firstOrNull { it.key.equals("Content-Type", ignoreCase = true) }?.value
        // OkHttp's own parse refuses a malformed address with a message that quotes it, which may hold a credential (the HttpTransport
        // contract): an address it cannot parse, or one it may not send to, is no answer, and nothing is thrown or sent.
        val url = request.url.toHttpUrlOrNull()
        if (url == null || !sendable(url)) {
            cont.resume(null)
            return@suspendCancellableCoroutine
        }
        val builder = okhttp3.Request.Builder().url(url)
        // Any method the caller names (the cloud object stores need PUT-style and DELETE calls); a GET or HEAD carries no body.
        if (request.method == "GET" || request.method == "HEAD") builder.method(request.method, null)
        else builder.method(request.method, request.body.toRequestBody(contentType?.toMediaTypeOrNull()))
        request.headers.forEach { (k, v) -> if (!k.equals("Content-Type", ignoreCase = true)) builder.header(k, v) }
        val call = client.newBuilder().callTimeout(request.timeoutSeconds.toLong(), TimeUnit.SECONDS).build().newCall(builder.build())
        cont.invokeOnCancellation { call.cancel() }
        call.enqueue(object : Callback {
            override fun onFailure(call: Call, e: IOException) {
                if (cont.isActive) cont.resume(null)
            }

            // The body is still to come when this is called, so the call can still fail: the connection is lost, or its time is up. OkHttp tells
            // nobody of what is thrown here (it logs it), and the caller then waited without end (SWR-MG-21 (f)).
            override fun onResponse(call: Call, response: Response) {
                val answer = try {
                    response.use {
                        HttpResponse(it.code, it.headers.toMultimap().mapValues { e -> e.value.first() }, it.body?.bytes() ?: ByteArray(0))
                    }
                } catch (e: IOException) {
                    null
                }
                if (cont.isActive) cont.resume(answer)
            }
        })
    }

    /** `https`; or, for the tests' variant only, plain `http` to a loopback literal. OkHttp parses only those two schemes. */
    private fun sendable(url: HttpUrl): Boolean = url.isHttps || (plainHttpToLoopback && isLoopbackLiteral(url.host))

    companion object {
        fun defaultClient(): OkHttpClient = baseClient().build()

        /**
         * A client for [host] that refuses any connection whose leaf key (SPKI SHA-256, `sha256/<base64>`) is not among [pins]
         * (`REQ-SHDR-04` (b)). OkHttp's [CertificatePinner] admits a pin that matches ANY certificate of the verified chain, the
         * issuing CA's included, so [LeafPin] checks the leaf itself before a request is written; the pinner stays, as the check
         * made during the handshake. `PinnedTransportChecks` holds this and the desktop's client to the same cases.
         */
        fun pinnedClient(host: String, pins: List<String>): OkHttpClient =
            baseClient()
                .certificatePinner(CertificatePinner.Builder().apply { pins.forEach { add(host, it) } }.build())
                .addNetworkInterceptor(LeafPin(pins))
                .build()

        private fun baseClient(): OkHttpClient.Builder = OkHttpClient.Builder()
            .cookieJar(CookieJar.NO_COOKIES)
            .cache(null)
            .followRedirects(false)
            .followSslRedirects(false)
            .callTimeout(30, TimeUnit.SECONDS)
    }

    /**
     * Refuses every exchange on its client unless the connection's leaf certificate's key is among [pins]. A pinned client talks to
     * its one host (redirects are off), so no host name is compared, and no spelling of the host (case, punycode, brackets) can
     * step around the check. A network interceptor runs on the established connection and before the request is written, so a
     * refused call sends nothing; a connection with no TLS handshake (plain HTTP) has no leaf and is refused too.
     */
    private class LeafPin(private val pins: List<String>) : Interceptor {
        override fun intercept(chain: Interceptor.Chain): Response {
            val leaf = chain.connection()?.handshake()?.peerCertificates?.firstOrNull() as? X509Certificate
            if (leaf == null || CertificatePinner.pin(leaf) !in pins) throw SSLPeerUnverifiedException("the leaf certificate's key is not pinned")
            return chain.proceed(chain.request())
        }
    }
}
