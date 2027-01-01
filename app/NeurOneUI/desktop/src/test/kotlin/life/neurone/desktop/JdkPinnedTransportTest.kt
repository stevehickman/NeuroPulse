package life.neurone.desktop

import life.neurone.core.net.HttpTransport
import life.neurone.core.net.PinnedTransportChecks
import java.security.KeyStore
import java.security.cert.X509Certificate
import kotlin.test.Test

/**
 * `REQ-SHDR-04` on the desktop: the fleet transport (`DesktopPlatformServices.fleetTransport`, which is [pinnedFleetTransport])
 * against the shared pinning checks, which Android's OkHttp transport also runs.
 */
class JdkPinnedTransportTest : PinnedTransportChecks() {
    override fun pinnedTransport(host: String, pins: List<String>, anchors: KeyStore): HttpTransport = pinnedFleetTransport(pins, anchors)

    override fun platformPin(certificate: X509Certificate): String = spkiPin(certificate)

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
