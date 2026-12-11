package life.neurone.core.cloudauth

import kotlinx.coroutines.async
import kotlinx.coroutines.awaitAll
import kotlinx.coroutines.delay
import kotlinx.coroutines.runBlocking
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.platform.Digests
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * `SWR-MG-30` (d), `OI-PRIV-15` (viii): a revocation that got no answer is kept, sealed with the accounts, and asked again until the provider confirms
 * or refuses the token. Against the same stand-in as `CloudAuthTests`, so a pass shows what this library sends and keeps, not what a provider does.
 */
class PendingRevocationTests {
    /** The rig's providers, with the two revocation calls answering nothing while [dropRevocations] is set, or answering after a pause while [slow] is. */
    private class Wire(private val providers: FakeProviders) : HttpTransport {
        var dropRevocations = false
        var slow = false

        override suspend fun post(request: HttpRequest): HttpResponse? {
            val revocation = request.url == GOOGLE_REVOKE || request.url == DROPBOX_REVOKE
            if (revocation && slow) delay(50)
            if (revocation && dropRevocations) {
                synchronized(providers) { providers.seen += request } // asked, and no answer came back
                return null
            }
            return providers.post(request)
        }
    }

    private class Setup(launcher: (Rig) -> AuthorizationLauncher = { it.browser }) {
        val rig = Rig()
        val wire = Wire(rig.providers)
        val auth = CloudAuth(wire, rig.credentials, rig.config, launcher(rig), CountingRandom(), Digests::sha256, { rig.clock })

        fun revokes() = rig.providers.seen.filter { it.url == GOOGLE_REVOKE || it.url == DROPBOX_REVOKE }

        fun tokensRevoked() = revokes().map { if (it.url == GOOGLE_REVOKE) rig.providers.form(it)["token"] else it.headers["Authorization"] }

        fun pending() = rig.credentials.load().pendingRevocations
    }

    // @verifies SWR-MG-30#d
    @Test
    fun aSignOutWhoseRevocationGotNoAnswerKeepsItSealedAndARetryEndsTheGrant() = runBlocking {
        val s = Setup()
        val drive = s.auth.signIn(CloudService.GOOGLE_DRIVE)
        s.wire.dropRevocations = true
        assertEquals(Revocation.FAILED, s.auth.signOut(drive.id))
        assertTrue(s.auth.accounts().isEmpty(), "signed out here, whatever the provider said")
        assertEquals(listOf(PendingRevocation(CloudService.GOOGLE_DRIVE, refreshToken = "refresh-1")), s.pending(), "what the revoke call needs and no more")
        val sealed = s.rig.raw.getString(CredentialStore.KEY)!!
        assertTrue(sealed.startsWith(life.neurone.core.common.EncryptedKeyValueStore.PREFIX) && "refresh-1" !in sealed, "sealed at rest with the accounts")

        s.wire.dropRevocations = false
        s.auth.retryPendingRevocations()
        assertEquals(listOf("refresh-1", "refresh-1"), s.tokensRevoked(), "asked again with the same token")
        assertTrue(s.pending().isEmpty(), "confirmed, so dropped")
        s.auth.retryPendingRevocations()
        assertEquals(2, s.revokes().size, "nothing pending, nothing sent")
    }

    // @verifies SWR-MG-30#d
    @Test
    fun aRevocationIsKeptOnNoAnswerA408A429OrAServerErrorAndDroppedOnceTheProviderHasAnswered() = runBlocking {
        // RFC 9110 section 15.5.9 (408) and RFC 6585 section 4 (429) are the client errors a later try can change; a 5xx is the server's own failure.
        for ((status, kept) in listOf(408 to true, 429 to true, 500 to true, 503 to true, 302 to true, 400 to false, 401 to false, 403 to false, 404 to false)) {
            val s = Setup()
            val drive = s.auth.signIn(CloudService.GOOGLE_DRIVE)
            s.rig.providers.revokeStatus = status
            assertEquals(Revocation.FAILED, s.auth.signOut(drive.id), "$status")
            assertEquals(kept, s.pending().isNotEmpty(), "$status: a refusal of the token gets the same answer however often it is asked")
            if (kept) {
                s.rig.providers.revokeStatus = 200
                s.auth.retryPendingRevocations()
                assertTrue(s.pending().isEmpty(), "$status, then confirmed")
            }
        }
    }

    // @verifies SWR-MG-30#d
    @Test
    fun aKeptDropboxRevocationIsAskedWithAFreshTokenEvenWhileAGoogleGrantIsLive() = runBlocking {
        val s = Setup()
        val drive = s.auth.signIn(CloudService.GOOGLE_DRIVE)
        val box = s.auth.signIn(CloudService.DROPBOX)
        s.wire.dropRevocations = true
        assertEquals(Revocation.FAILED, s.auth.signOut(box.id))
        assertEquals("refresh-2", s.pending().single().refreshToken)

        s.wire.dropRevocations = false
        s.rig.clock += 7_200 // the kept access token is past its time: Dropbox's call is made with a current one
        s.auth.retryPendingRevocations()
        assertEquals("Bearer access-3", s.revokes().last().headers["Authorization"], "a token refreshed from the kept refresh token, for this call only")
        assertTrue(s.pending().isEmpty())
        assertTrue(s.revokes().none { it.url == GOOGLE_REVOKE }, "Dropbox's call ends that token only, so the live Google grant is not touched")
        assertEquals(listOf(drive.id), s.auth.accounts().map { it.id })

        // A refresh Dropbox refuses means the grant has ended: nothing is sent and nothing is kept.
        val t = Setup()
        val gone = t.auth.signIn(CloudService.DROPBOX)
        t.wire.dropRevocations = true
        t.auth.signOut(gone.id)
        t.wire.dropRevocations = false
        t.rig.clock += 7_200
        t.rig.providers.refreshError = "invalid_grant"
        t.auth.retryPendingRevocations()
        assertEquals(1, t.revokes().size, "only the first try")
        assertTrue(t.pending().isEmpty())
    }

    // @verifies SWR-MG-30#d
    @Test
    fun aKeptGoogleRevocationWaitsWhileAGoogleGrantIsLiveAndGoesWithTheNextGoogleSignOut() = runBlocking {
        val s = Setup()
        val storage = s.auth.signIn(CloudService.GOOGLE_CLOUD_STORAGE) // refresh-1, live
        val drive = s.auth.signIn(CloudService.GOOGLE_DRIVE) // refresh-2
        s.wire.dropRevocations = true
        assertEquals(Revocation.FAILED, s.auth.signOut(drive.id))
        s.wire.dropRevocations = false

        s.auth.retryPendingRevocations()
        assertEquals(listOf("refresh-2"), s.tokensRevoked(), "not asked again: Google's page says a revocation removes the scopes granted to the project, which may take the live grant with it")
        assertEquals(1, s.pending().size)
        assertEquals("access-1", s.auth.accessToken(storage.id).bearer(), "the live grant is untouched")

        // Signing out of the live one ends a Google grant anyway, so the kept one is asked with it, after it.
        assertEquals(Revocation.REVOKED, s.auth.signOut(storage.id))
        assertEquals(listOf("refresh-2", "refresh-1", "refresh-2"), s.tokensRevoked())
        assertTrue(s.pending().isEmpty())

        // A Google grant the provider has already ended (the account needs sign-in) is not live, so the kept one is asked at once.
        val t = Setup()
        val dead = t.auth.signIn(CloudService.GOOGLE_CLOUD_STORAGE)
        val other = t.auth.signIn(CloudService.GOOGLE_DRIVE)
        t.wire.dropRevocations = true
        t.auth.signOut(other.id)
        t.wire.dropRevocations = false
        t.auth.markNeedsSignIn(dead.id)
        t.auth.retryPendingRevocations()
        assertEquals(listOf("refresh-2", "refresh-2"), t.tokensRevoked())
        assertTrue(t.pending().isEmpty())
    }

    // @verifies SWR-MG-30#d
    @Test
    fun aKeptRevocationIsAskedBeforeABrowserSignInOpensTheBrowser() = runBlocking {
        var revokesWhenTheBrowserOpened = -1
        lateinit var s: Setup
        s = Setup { rig ->
            object : AuthorizationLauncher {
                override suspend fun authorize(authorizationUrl: String, redirectUri: String): String {
                    revokesWhenTheBrowserOpened = s.revokes().size
                    return rig.browser.authorize(authorizationUrl, redirectUri)
                }
            }
        }
        val drive = s.auth.signIn(CloudService.GOOGLE_DRIVE)
        s.wire.dropRevocations = true
        s.auth.signOut(drive.id)
        s.wire.dropRevocations = false
        val again = s.auth.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals(2, revokesWhenTheBrowserOpened, "asked before the new grant was made, so it cannot end that grant later")
        assertTrue(s.pending().isEmpty())
        assertEquals("access-2", s.auth.accessToken(again.id).bearer())
    }

    // @verifies SWR-MG-30#d
    @Test
    fun aSignInInPlaceOfAnAccountWhoseRevocationGotNoAnswerKeepsTheEarlierGrantToAskAgain() = runBlocking {
        val s = Setup()
        val first = s.auth.signIn(CloudService.DROPBOX) // access-1, refresh-1
        s.wire.dropRevocations = true
        val again = s.auth.signIn(CloudService.DROPBOX, replacing = first.id)
        assertEquals(first.id, again.id)
        assertEquals(Revocation.FAILED, again.replaced, "the person is told the earlier access may remain")
        assertEquals(listOf("refresh-1"), s.pending().map { it.refreshToken }, "the earlier grant, whose tokens the new sign-in overwrote")
        s.wire.dropRevocations = false
        s.auth.retryPendingRevocations()
        assertEquals("Bearer access-1", s.revokes().last().headers["Authorization"], "ended with its own token")
        assertTrue(s.pending().isEmpty())
        assertEquals("access-2", s.auth.accessToken(again.id).bearer(), "the new grant is untouched")

        // Google: kept too, and it waits while the new grant is live, because revoking the earlier grant may end it; the new one's sign-out takes both.
        val g = Setup()
        val gFirst = g.auth.signIn(CloudService.GOOGLE_DRIVE)
        g.wire.dropRevocations = true
        val gAgain = g.auth.signIn(CloudService.GOOGLE_DRIVE, replacing = gFirst.id)
        g.wire.dropRevocations = false
        g.auth.retryPendingRevocations()
        assertEquals(listOf("refresh-1"), g.tokensRevoked(), "only the try made before the browser opened")
        assertEquals("access-2", g.auth.accessToken(gAgain.id).bearer())
        assertEquals(Revocation.REVOKED, g.auth.signOut(gAgain.id))
        assertEquals(listOf("refresh-1", "refresh-2", "refresh-1"), g.tokensRevoked())
        assertTrue(g.pending().isEmpty())
    }

    // @verifies SWR-MG-30#d
    @Test
    fun everyOtherChangeToTheStoredAccountsKeepsThePendingRevocations() = runBlocking {
        val s = Setup { rig ->
            object : ConfinedCallbackLauncher {
                override suspend fun authorize(authorizationUrl: String, redirectUri: String) = rig.browser.authorize(authorizationUrl, redirectUri)
            }
        }
        val box = s.auth.signIn(CloudService.DROPBOX)
        s.wire.dropRevocations = true // stays set: every pass below asks, gets no answer, and keeps it
        s.auth.signOut(box.id)
        val kept = s.pending()
        assertEquals(1, kept.size)

        val m = s.auth.signIn(CloudService.ONEDRIVE)
        s.rig.clock += 3_600
        s.auth.accessToken(m.id).bearer() // a refresh, saved
        s.auth.markNeedsSignIn(m.id)
        s.rig.browser.callback = { redirect, _ -> "$redirect?ckWebAuthToken=t1" }
        val ck = s.auth.signIn(CloudService.ICLOUD_CLOUDKIT)
        s.auth.cloudKitTokenSink(ck.id)("t2")
        s.rig.browser.callback = null
        val keys = s.auth.addAwsKeys("AKID", "secret")
        s.auth.addWebDavLogin("https://dav.example.test/remote.php/dav/files/me/", "me", "pw")
        s.auth.addAzureSas("sv=2024-11-04&spr=https&se=2030-01-01&sr=c&sp=rcwdl&sig=one")
        assertEquals(Revocation.NOT_AVAILABLE, s.auth.signOut(keys.id))
        assertEquals(kept, s.pending(), "kept through every save")
    }

    // @verifies SWR-MG-30#d
    @Test
    fun anEraseAsksAboutEveryPendingGrantOnceAndKeepsNothing() = runBlocking {
        val s = Setup()
        val drive = s.auth.signIn(CloudService.GOOGLE_DRIVE)
        s.wire.dropRevocations = true
        s.auth.signOut(drive.id)
        s.auth.signIn(CloudService.DROPBOX) // the try before the browser gets no answer either
        s.wire.dropRevocations = false
        assertEquals(listOf(CloudService.DROPBOX to Revocation.REVOKED, CloudService.GOOGLE_DRIVE to Revocation.REVOKED), s.auth.signOutAll())
        assertNull(s.rig.kv.getString(CredentialStore.KEY), "nothing is kept past an erase")

        // Offline: the result says what may remain, and still nothing is kept.
        val t = Setup()
        val g = t.auth.signIn(CloudService.GOOGLE_DRIVE)
        t.wire.dropRevocations = true
        t.auth.signOut(g.id)
        assertEquals(listOf(CloudService.GOOGLE_DRIVE to Revocation.FAILED), t.auth.signOutAll())
        assertNull(t.rig.kv.getString(CredentialStore.KEY))
    }

    // @verifies SWR-MG-30#d
    @Test
    fun storedAccountsThatCannotBeReadAreLeftAloneAndNothingIsSent() = runBlocking {
        val rig = Rig()
        rig.kv.putString(CredentialStore.KEY, "not json")
        rig.auth.retryPendingRevocations() // does not throw
        assertTrue(rig.providers.seen.isEmpty())
        assertEquals("not json", rig.kv.getString(CredentialStore.KEY), "not replaced")
    }

    // @verifies SWR-MG-30#d
    @Test
    fun twoPassesAtOnceAskAboutAPendingGrantOnce() = runBlocking {
        val s = Setup()
        val drive = s.auth.signIn(CloudService.GOOGLE_DRIVE)
        s.wire.dropRevocations = true
        s.auth.signOut(drive.id)
        s.wire.dropRevocations = false
        s.wire.slow = true // the first pass is still waiting for its answer when the second starts
        listOf(async { s.auth.retryPendingRevocations() }, async { s.auth.retryPendingRevocations() }).awaitAll()
        assertEquals(listOf("refresh-1", "refresh-1"), s.tokensRevoked(), "the first try, and one more: the second pass waited and found it settled")
        assertFalse(s.pending().isNotEmpty())
    }
}
