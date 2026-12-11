package life.neurone.core.cloudauth

import kotlinx.coroutines.runBlocking
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * `SWR-MG-30` (h), `OI-PRIV-15` (ix): what the adapters are handed below them, a CloudKit container's address and a stored WebDAV address, is never
 * one that would send a credential over plain `http`. The desktop transport's own refusal is `JdkHttpTransportHttpsOnlyTest` (`:desktop`).
 */
class PlainHttpBelowTheAdaptersTests {
    /** Records every request and answers none, so a test can show that nothing was sent. */
    private class Recording : HttpTransport {
        val seen = mutableListOf<HttpRequest>()

        override suspend fun post(request: HttpRequest): HttpResponse? {
            seen += request
            return null
        }
    }

    private fun config(baseUrl: String) = CloudAuthConfig(cloudKit = CloudKitConfig("iCloud.test.app", "ck-api-token", CK_CALLBACK, baseUrl = baseUrl))

    // @verifies SWR-MG-30#h
    @Test
    fun aCloudKitContainerWhoseAddressIsNotHttpsIsNotSetUpAndNothingIsSent() = runBlocking {
        // Signed in under the https default, as a build made before would have been; then the same accounts under a build whose address is plain.
        val rig = Rig(confined = true)
        rig.browser.callback = { redirect, _ -> "$redirect?ckWebAuthToken=web-token" }
        val account = rig.auth.signIn(CloudService.ICLOUD_CLOUDKIT)

        for (plain in listOf("http://api.apple-cloudkit.com", "HTTP://api.apple-cloudkit.com", "ftp://api.apple-cloudkit.com", "api.apple-cloudkit.com", "https://", "")) {
            val wire = Recording()
            val confined = object : ConfinedCallbackLauncher {
                override suspend fun authorize(authorizationUrl: String, redirectUri: String) = rig.browser.authorize(authorizationUrl, redirectUri)
            }
            val auth = CloudAuth(wire, rig.credentials, config(plain), confined, CountingRandom(), life.neurone.core.platform.Digests::sha256, { rig.clock })
            assertFalse(CloudKitConfig("c", "t", CK_CALLBACK, baseUrl = plain).baseUrlIsHttps, plain)
            assertFalse(auth.isConfigured(CloudService.ICLOUD_CLOUDKIT), "CloudKit is not offered: $plain")
            assertNull(auth.cloudKitConfig, "no adapter is handed the address: $plain")
            assertEquals(CloudAuthProblem.NOT_CONFIGURED, assertFailsWith<CloudAuthException> { auth.signIn(CloudService.ICLOUD_CLOUDKIT) }.problem, plain)
            assertEquals(CloudAuthProblem.NOT_CONFIGURED, assertFailsWith<CloudAuthException> { auth.cloudKitCredentials(account.id).tokens() }.problem, "the tokens are not handed out: $plain")
            assertEquals(CloudAuthProblem.NOT_CONFIGURED, assertFailsWith<CloudAuthException> { CloudStores.storeFor(auth, wire, account) }.problem, plain)
            assertTrue(wire.seen.isEmpty(), "nothing was sent: $plain")
        }
        // The default address, and any https one, is set up as before.
        assertTrue(CloudKitConfig("c", "t", CK_CALLBACK).baseUrlIsHttps)
        assertTrue(rig.auth.isConfigured(CloudService.ICLOUD_CLOUDKIT))
        assertEquals("ck-api-token" to "web-token", rig.auth.cloudKitCredentials(account.id).tokens())
    }

    // @verifies SWR-MG-30#h
    @Test
    fun aStoredWebDavAddressIsCheckedAgainAtEveryCallAndOneThatIsNotHttpsIsNeverUsed() = runBlocking {
        val rig = Rig()
        val account = rig.auth.addWebDavLogin("https://cloud.example.com/dav", "alice", "pw")
        assertEquals("https://cloud.example.com/dav/", rig.auth.webDavLogin(account.id).get().baseUrl)

        // A record whose address the rules do not take now: written by an earlier version, or changed on the disk. The login stays as it was.
        for (stale in listOf("http://cloud.example.com/dav/", "https://user@cloud.example.com/dav/", "https://cloud.example.com/dav?x=1", "cloud.example.com/dav/")) {
            val vault = rig.credentials.load()
            rig.credentials.save(
                vault.withAccounts(vault.accounts.map { if (it.id != account.id) it else StoredAccount(it.id, it.service, it.createdAtEpochSeconds, webdavUrl = stale, webdavUser = "alice", webdavPassword = "pw") }),
            )
            val e = assertFailsWith<CloudAuthException>(stale) { rig.auth.webDavLogin(account.id).get() }
            assertEquals(CloudAuthProblem.SIGN_IN_REQUIRED, e.problem, stale)
            assertEquals(401, e.status, "read as a refused login, so the backup row asks for the login again: $stale")
            assertFalse("pw" in e.message.orEmpty() || stale in e.message.orEmpty(), "the message holds neither the password nor the address")

            // Through the store: the password is never sent to that address.
            val wire = Recording()
            runCatching { CloudStores.storeFor(rig.auth, wire, account).list("") }
            assertTrue(wire.seen.isEmpty(), "nothing was sent: $stale")
        }

        // Entering the login again with an https address mends it.
        rig.auth.addWebDavLogin("https://cloud.example.com/dav", "alice", "pw", replacing = account.id)
        assertEquals("https://cloud.example.com/dav/", rig.auth.webDavLogin(account.id).get().baseUrl)
    }
}
