package life.neurone.app

import life.neurone.core.net.HttpTransport
import life.neurone.core.net.HttpTransportChecks
import life.neurone.core.net.HttpsOnlyChecks
import kotlin.test.Test

/**
 * Android's transport (OkHttp) against the shared checks of what it does with the method it is handed (SWR-MG-11). Their server is a
 * plain-HTTP listener on 127.0.0.1, so they run the tests' variant, which differs from the app's only in also sending plain `http` to a
 * loopback literal (`SWR-MG-30` (f)); [OkHttpTransportHttpsOnlyTest] holds the app's own transport to `https`.
 */
class OkHttpTransportTest : HttpTransportChecks() {
    override fun transport(): HttpTransport = OkHttpTransport(OkHttpTransport.defaultClient(), plainHttpToLoopback = true)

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

/** `SWR-MG-30` (h): the transport the Android app uses sends `https` only, and plain `http` goes nowhere, this machine included. */
class OkHttpTransportHttpsOnlyTest : HttpsOnlyChecks() {
    // The constructor NeurOneApplication calls, and the fleet transport AndroidPlatformServices makes.
    override fun appTransports(): List<HttpTransport> = listOf(
        OkHttpTransport(),
        OkHttpTransport(OkHttpTransport.defaultClient()),
        OkHttpTransport(OkHttpTransport.pinnedClient("127.0.0.1", listOf("sha256/AAAA"))),
    )

    override fun testsVariant(): HttpTransport = OkHttpTransport(OkHttpTransport.defaultClient(), plainHttpToLoopback = true)

    // @verifies SWR-MG-30#h
    @Test fun plainHttpGoesNowhere() = theAppsTransportsSendNothingOverPlainHttpNotEvenToThisMachine()

    // @verifies SWR-MG-30#f
    @Test fun theTestsVariantReachesALoopbackLiteralOnly() = theTestsVariantSendsPlainHttpToALoopbackLiteralOnlyAndNeverToAName()
}
