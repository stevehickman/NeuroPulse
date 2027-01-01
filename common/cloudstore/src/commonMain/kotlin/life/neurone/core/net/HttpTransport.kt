package life.neurone.core.net

/**
 * One HTTPS request: the full URL, its headers and its body. [method] is `POST` unless the caller needs another: `GET` (the firmware
 * manifest and image, which carry no body), or the `DELETE` and `GET` of the cloud object stores (`life.neurone.core.cloud`); a
 * `GET` or `HEAD` carries no body. [timeoutSeconds] is how long the whole call may take, to the last byte of its answer (on iOS, how long
 * nothing may come); longer for an image than for a POST.
 */
class HttpRequest(
    val url: String,
    val headers: Map<String, String>,
    val body: ByteArray,
    val method: String = "POST",
    val timeoutSeconds: Int = 30,
)

/** What came back: the status, the headers (names as the platform gave them) and the body. */
class HttpResponse(val status: Int, val headers: Map<String, String>, val body: ByteArray) {
    /** A header by name, ignoring case. */
    fun header(name: String): String? = headers.entries.firstOrNull { it.key.equals(name, ignoreCase = true) }?.value
}

/**
 * The one network call the app's common code makes: an HTTPS request (a POST, or the GET of [HttpRequest.method]) that is answered or is not. Every host supplies its own
 * (OkHttp, the JDK's client, NSURLSession, `fetch`), because each is an operating-system API; what is sent and what is done
 * with the answer are common code.
 *
 * A transport keeps no cookies, no cache and no credentials, and follows no redirect: a request that is redirected is answered
 * with the 3xx. It returns `null` when there was no answer (no network, a timeout, a certificate that did not verify, a pin that
 * did not match, an answer that stopped part way), which callers treat as "try again later", never as a refusal. **It always returns**
 * (SWR-MG-21 (f)): most platforms report the headers of an answer before its body, and what goes wrong after them must end the call too.
 *
 * **A transport never logs or surfaces the request URL** (SWR-MG-30 (e)), in whole or in part: not to a log, the console, a crash or analytics
 * report, a cache, or the text of anything it throws. Two providers take their credentials in the query string, by their own design (CloudKit's
 * `ckAPIToken` and `ckWebAuthToken`, an Azure shared access signature), and an upload or download address a provider hands out is often a
 * credential in itself. A request that cannot be sent, a malformed address included, is `null` like any other request with no answer, never an
 * exception that quotes it. Headers and bodies are held to the same rule; `HttpTransportChecks.theRequestUrlIsNeverLoggedOrSurfaced` is the
 * check each platform's transport runs.
 *
 * A transport made with certificate pins refuses a connection whose leaf public key (SPKI SHA-256, as `sha256/<base64>`) is
 * not among them, so a pinned transport is made for one host and used for that host only.
 */
interface HttpTransport {
    suspend fun post(request: HttpRequest): HttpResponse?
}

/**
 * Whether [host], as a URL parser gave it, is a loopback address written as a literal: `::1` (with or without brackets), or `127.a.b.c` with
 * each part a decimal from 0 to 255 written without a leading zero. **No name is one**, `localhost` included: a name is resolved by the host,
 * which may send it anywhere, and so is a dotted string that is not a literal (`127.0.0.01` reads as octal to some parsers and as a name to
 * others, and `127.1` as either), so each is refused, not guessed at.
 *
 * A test transport may send plain `http` to such a host and to no other (`SWR-MG-30` (f)). The app's own transports send plain `http` to none
 * (`SWR-MG-30` (h)): this is the one exception their tests' variants make, so that the shared checks can run against a listener on this
 * machine.
 */
fun isLoopbackLiteral(host: String?): Boolean {
    val h = when {
        host == null -> return false
        host.startsWith("[") && host.endsWith("]") -> host.substring(1, host.length - 1)
        else -> host
    }
    if (h == "::1") return true
    val parts = h.split('.')
    return parts.size == 4 && parts[0] == "127" && parts.all { p -> p.length in 1..3 && p.all { it in '0'..'9' } && (p == "0" || p[0] != '0') && p.toInt() <= 255 }
}
