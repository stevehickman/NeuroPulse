package life.neurone.desktop

import life.neurone.core.net.HttpTransport
import life.neurone.core.net.HttpTransportChecks
import life.neurone.core.net.HttpsOnlyChecks
import kotlin.test.Test

/**
 * The desktop transport against the shared checks of what it does with the method it is handed (SWR-MG-11). Their server is a plain-HTTP
 * listener on 127.0.0.1, so they run the tests' variant, which differs from the app's only in also sending plain `http` to a loopback
 * literal (`SWR-MG-30` (f)); [JdkHttpTransportHttpsOnlyTest] holds the app's own transport to `https`.
 */
class JdkHttpTransportTest : HttpTransportChecks() {
    override fun transport(): HttpTransport = JdkHttpTransport(JdkHttpTransport.defaultClient(), plainHttpToLoopback = true)

    // @verifies SWR-MG-11#calls
    @Test fun delete() = deleteIsSentAsDeleteWithNoBody()

    // @verifies SWR-MG-11#calls
    @Test fun put() = putCarriesItsBodyAndContentType()

    // @verifies SWR-MG-11#calls
    @Test fun post() = theDefaultMethodIsStillPostWithItsBody()

    // @verifies SWR-MG-11#calls
    @Test fun getAndHead() = getAndHeadCarryNoBody()

    // @verifies SWR-MG-11#calls
    @Test fun refusal() = aRefusalIsAnAnswerWithItsStatusAndHeaders()

    // @verifies SWR-MG-11#calls
    @Test fun noServer() = noServerGivesNullNotAnException()

    // @verifies SWR-MG-21#f
    @Test fun silence() = aCallWhoseServerGoesSilentIsGivenUpAtItsTimeLimit()

    // @verifies SWR-MG-21#f
    @Test fun stillComing() = aCallWhoseAnswerIsStillComingIsGivenUpAtItsTimeLimit()

    // @verifies SWR-MG-21#f
    @Test fun cutOff() = anAnswerCutOffPartWayIsNoAnswer()

    // @verifies SWR-MG-30#e
    @Test fun urlIsNeverLoggedOrSurfaced() = theRequestUrlIsNeverLoggedOrSurfaced()
}

/** `SWR-MG-30` (h): the transport the desktop app uses sends `https` only, and plain `http` goes nowhere, this machine included. */
class JdkHttpTransportHttpsOnlyTest : HttpsOnlyChecks() {
    // The constructor DesktopPlatformServices calls, and the fleet transport.
    override fun appTransports(): List<HttpTransport> =
        listOf(JdkHttpTransport(), JdkHttpTransport(JdkHttpTransport.defaultClient()), pinnedFleetTransport(listOf("sha256/AAAA")))

    override fun testsVariant(): HttpTransport = JdkHttpTransport(JdkHttpTransport.defaultClient(), plainHttpToLoopback = true)

    // @verifies SWR-MG-30#h
    @Test fun plainHttpGoesNowhere() = theAppsTransportsSendNothingOverPlainHttpNotEvenToThisMachine()

    // @verifies SWR-MG-30#f
    @Test fun theTestsVariantReachesALoopbackLiteralOnly() = theTestsVariantSendsPlainHttpToALoopbackLiteralOnlyAndNeverToAName()
}
