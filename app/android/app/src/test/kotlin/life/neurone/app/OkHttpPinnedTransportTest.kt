package life.neurone.app

import life.neurone.core.net.HttpTransport
import life.neurone.core.net.PinnedTransportChecks
import okhttp3.CertificatePinner
import java.security.KeyStore
import java.security.cert.X509Certificate
import javax.net.ssl.SSLContext
import javax.net.ssl.TrustManagerFactory
import javax.net.ssl.X509TrustManager
import kotlin.test.Test

/**
 * `REQ-SHDR-04` on Android: the fleet transport (`AndroidPlatformServices.fleetTransport`, OkHttp from
 * [OkHttpTransport.pinnedClient]) against the shared pinning checks, which the desktop's JDK transport also runs.
 */
class OkHttpPinnedTransportTest : PinnedTransportChecks() {
    override fun pinnedTransport(host: String, pins: List<String>, anchors: KeyStore): HttpTransport {
        val trust = TrustManagerFactory.getInstance(TrustManagerFactory.getDefaultAlgorithm()).apply { init(anchors) }
            .trustManagers.filterIsInstance<X509TrustManager>().first()
        val tls = SSLContext.getInstance("TLS").apply { init(null, arrayOf(trust), null) }
        // The production client, its certificate pinner included; only the roots it verifies the chain against are the test's.
        return OkHttpTransport(OkHttpTransport.pinnedClient(host, pins).newBuilder().sslSocketFactory(tls.socketFactory, trust).build())
    }

    override fun platformPin(certificate: X509Certificate): String = CertificatePinner.pin(certificate)

    // @verifies REQ-SHDR-04#b
    @Test fun pinnedLeafAnswered() = aPinnedLeafIsAnsweredAsThePrimaryOrTheBackup()

    // @verifies REQ-SHDR-04#b
    @Test fun unpinnedLeafRefused() = aLeafWhoseKeyIsNotPinnedIsRefusedBeforeTheRecordIsSent()

    // @verifies REQ-SHDR-04#b
    @Test fun pinnedIssuerRefused() = pinningTheIssuingCaInsteadOfTheLeafIsRefused()

    // @verifies REQ-SHDR-04#b
    @Test fun pinnedIssuerRefusedWhateverTheHostSpelling() = aPinnedIssuerIsRefusedWhateverSpellingTheHostIsGivenIn()

    // @verifies REQ-SHDR-04#b
    @Test fun untrustedChainRefused() = aPinnedLeafWhoseChainDoesNotVerifyIsRefused()

    // @verifies REQ-SHDR-04#b
    @Test fun plainHttpRefused() = aPlainHttpUrlIsRefusedBeforeTheRecordIsSent()

    // @verifies REQ-SHDR-04#b
    @Test fun referencePins() = everyPinMatchesTheReference()
}
