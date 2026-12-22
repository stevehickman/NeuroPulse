package life.neurone.shared

import androidx.compose.runtime.Composable
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.runBlocking
import life.neurone.core.cloudauth.AuthorizationLauncher
import life.neurone.core.cloudauth.CloudAuthConfig
import life.neurone.core.cloudauth.CloudService
import life.neurone.core.cloudauth.OAuthClientConfig
import life.neurone.core.cloudauth.Revocation
import life.neurone.core.common.GatedSecretKeyStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import kotlin.test.Test
import kotlin.test.assertEquals

/**
 * Where the app asks again about a cloud sign-out the provider did not answer (SWR-MG-30 (d)): at every launch, and at the unlock on an
 * install with the presence gate on, whose launch is locked and cannot read the sealed record.
 */
class PendingRevocationWiringTest {
    /** Google's token endpoint answers with tokens; its revocation endpoint answers [revokeAnswer], where null is no answer at all. */
    private class Provider {
        val revokes = mutableListOf<String>()
        var revokeAnswer: HttpResponse? = null
        val transport = object : HttpTransport {
            override suspend fun post(request: HttpRequest): HttpResponse? {
                if ("revoke" in request.url) {
                    revokes += request.url
                    return revokeAnswer
                }
                return HttpResponse(200, emptyMap(), """{"access_token":"access-secret-token","refresh_token":"refresh-secret-token","expires_in":3600}""".encodeToByteArray())
            }
        }
        val launcher = object : AuthorizationLauncher {
            override suspend fun authorize(authorizationUrl: String, redirectUri: String): String {
                val state = Regex("[?&]state=([^&]+)").find(authorizationUrl)!!.groupValues[1]
                return "$redirectUri/?code=c&state=$state"
            }
        }
    }

    /** A gated key that opens when asked, as `PresenceUnlockWiringTest`'s does. */
    private class Gated : GatedSecretKeyStore {
        private val real = InMemorySecretKeyStore()
        override var isEnabled = true
        override var isUnlocked = false
            private set
        override suspend fun unlock(reason: String): Boolean { isUnlocked = true; return true }
        override fun lock() { isUnlocked = false }
        override suspend fun enable(reason: String): Boolean = true
        override fun load(): ByteArray? { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); return real.load() }
        override fun store(key: ByteArray) { if (!isUnlocked) throw SecretKeyUnavailableException("locked"); real.store(key) }
        override fun destroy() = real.destroy()
    }

    /** One install: the host's store and the device key outlive each launch. */
    private val host = InMemoryKeyValueStore()
    private val device = InMemorySecretKeyStore()
    private val provider = Provider()
    private val config = CloudAuthConfig(google = OAuthClientConfig("client", "http://127.0.0.1:53682"))

    private fun launch(gated: Gated? = null): AppServices {
        gated?.lock()
        return AppServices(
            platform = object : PlatformServices {
                override val keyValueStore = host
                override val secretKeyStore = device
                override val gatedKeyStore: GatedSecretKeyStore? = gated
                override val bleCentral = UnavailableBleCentral()
                override val protocolSigner = Ed25519ProtocolSigner()
                override val analyticsBackend = NoOpAnalyticsBackend()
                override val httpTransport: HttpTransport = provider.transport
                override val authorizationLauncher: AuthorizationLauncher = provider.launcher
                @Composable
                override fun rememberBleConnectAction(): () -> Unit = {}
            },
            scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
            cloudAuthConfig = config,
        )
    }

    private fun AppServices.unlock() = runBlocking { check(presenceLock!!.unlock("Unlock your health data")) }

    /** Signs in to Google Drive and out again while the revocation endpoint does not answer: the sealed record is kept. */
    private fun signOutUnanswered(app: AppServices) = runBlocking {
        val auth = app.cloudAuth!!
        val account = auth.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals(Revocation.FAILED, auth.signOut(account.id), "no answer: the grant may still work")
        assertEquals(1, provider.revokes.size)
    }

    // @verifies SWR-MG-30#d
    @Test
    fun aSignOutTheProviderDidNotAnswerIsAskedAgainAtTheNextLaunch() {
        signOutUnanswered(launch())
        provider.revokeAnswer = HttpResponse(200, emptyMap(), ByteArray(0))
        launch()
        assertEquals(2, provider.revokes.size, "the launch asked again, and the provider ended the grant")
        launch()
        assertEquals(2, provider.revokes.size, "an ended grant is not asked about again")
    }

    // @verifies SWR-MG-30#d
    @Test
    fun withThePresenceGateOnALockedLaunchSendsNothingAndTheUnlockAsksAgain() {
        val gated = Gated()
        val first = launch(gated)
        first.unlock()
        signOutUnanswered(first)

        provider.revokeAnswer = HttpResponse(200, emptyMap(), ByteArray(0))
        val next = launch(gated)
        assertEquals(1, provider.revokes.size, "locked: the sealed record cannot be read, so nothing is sent")
        next.unlock()
        assertEquals(2, provider.revokes.size, "the unlock asked again, and the provider ended the grant")
        launch(gated).unlock()
        assertEquals(2, provider.revokes.size, "an ended grant is not asked about again")
    }
}
