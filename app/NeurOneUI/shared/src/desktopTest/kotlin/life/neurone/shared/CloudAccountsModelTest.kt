package life.neurone.shared

import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.async
import kotlinx.coroutines.test.runTest
import life.neurone.core.cloudauth.AuthorizationLauncher
import life.neurone.core.cloudauth.CloudAuth
import life.neurone.core.cloudauth.CloudAuthConfig
import life.neurone.core.cloudauth.CloudAuthException
import life.neurone.core.cloudauth.CloudAuthProblem
import life.neurone.core.cloudauth.CloudService
import life.neurone.core.cloudauth.CredentialStore
import life.neurone.core.cloudauth.MicrosoftClientConfig
import life.neurone.core.cloudauth.OAuthClientConfig
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.shared.cloud.CloudAccountsModel
import life.neurone.shared.cloud.CloudNoticeKind
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The cloud accounts screen's state and actions over a real [CloudAuth] with a stand-in provider and browser (SWR-MG-20). */
class CloudAccountsModelTest {
    private val google = OAuthClientConfig("g-client", "http://127.0.0.1:53682")
    private val microsoft = MicrosoftClientConfig("m-client", "app.test.oauth:/redirect")

    private class Fakes {
        val posts = mutableListOf<String>()
        var tokenAnswer: HttpResponse? = HttpResponse(200, emptyMap(), """{"access_token":"access-token-1","refresh_token":"refresh-token-1","expires_in":3600}""".encodeToByteArray())
        /** What a revocation endpoint answers; null is no answer at all. */
        var revokeAnswer: HttpResponse? = HttpResponse(200, emptyMap(), ByteArray(0))
        val transport = object : HttpTransport {
            override suspend fun post(request: HttpRequest): HttpResponse? {
                posts += request.url
                return if ("revoke" in request.url) revokeAnswer else tokenAnswer
            }
        }
        var launch: suspend (String, String) -> String = { url, redirect ->
            "$redirect?code=c&state=${Regex("[?&]state=([^&]+)").find(url)!!.groupValues[1]}"
        }
        var shown = 0
        val launcher = object : AuthorizationLauncher {
            override suspend fun authorize(authorizationUrl: String, redirectUri: String): String {
                shown++
                return launch(authorizationUrl, redirectUri)
            }
        }
    }

    private fun model(fakes: Fakes, vault: CredentialStore = CredentialStore.inMemory(), config: CloudAuthConfig = CloudAuthConfig(google = google, microsoft = microsoft)) =
        CloudAccountsModel(CloudAuth(fakes.transport, vault, config, fakes.launcher))

    // @verifies SWR-MG-20#a
    @Test fun every_service_is_listed_and_only_those_the_build_is_registered_for_can_sign_in() = runTest {
        val m = model(Fakes())
        m.refresh()
        assertEquals(CloudService.values().toList(), m.rows.value.map { it.service })
        val configured = m.rows.value.filter { it.configured }.map { it.service }.toSet()
        assertEquals(setOf(CloudService.GOOGLE_DRIVE, CloudService.GOOGLE_CLOUD_STORAGE, CloudService.ONEDRIVE, CloudService.AZURE_BLOB, CloudService.AWS_S3, CloudService.WEBDAV, CloudService.AZURE_BLOB_SAS), configured)
        assertTrue(m.rows.value.none { it.account != null })
    }

    // @verifies SWR-MG-20#a
    @Test fun signing_in_to_an_unregistered_provider_says_so_and_sends_nothing() = runTest {
        val f = Fakes()
        val m = model(f, config = CloudAuthConfig())
        m.refresh()
        m.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals(CloudNoticeKind.NOT_CONFIGURED, m.notice.value?.kind)
        assertEquals(CloudService.GOOGLE_DRIVE, m.notice.value?.service)
        assertEquals(0, f.shown)
        assertTrue(f.posts.isEmpty())
    }

    // @verifies SWR-MG-20#b
    @Test fun a_sign_in_makes_one_account_and_signing_in_again_to_the_same_service_is_not_offered() = runTest {
        val f = Fakes()
        val m = model(f)
        m.refresh()
        m.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals(CloudNoticeKind.SIGNED_IN, m.notice.value?.kind)
        val row = m.rows.value.first { it.service == CloudService.GOOGLE_DRIVE }
        assertTrue(row.signedIn)
        assertNull(m.busy.value, "the action ended")
        val before = f.shown
        m.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals(before, f.shown, "already signed in: no second browser")
        assertEquals(1, m.rows.value.count { it.account != null })
    }

    // @verifies SWR-MG-20#b
    @Test fun closing_the_browser_says_nothing_and_every_other_failure_is_a_kind_without_the_providers_words() = runTest {
        val f = Fakes()
        val m = model(f)
        m.refresh()
        f.launch = { _, _ -> throw CloudAuthException(CloudAuthProblem.CANCELLED, "closed") }
        m.signIn(CloudService.GOOGLE_DRIVE)
        assertNull(m.notice.value, "a cancel is not an error")
        assertNull(m.rows.value.first { it.service == CloudService.GOOGLE_DRIVE }.account)

        // A provider's refusal carries the state that was sent; one without it is not the provider's answer (SWR-MG-19 (a), OI-PRIV-13).
        f.launch = { url, redirect -> "$redirect?error=access_denied&state=${Regex("[?&]state=([^&]+)").find(url)!!.groupValues[1]}" }
        m.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals(CloudNoticeKind.DENIED, m.notice.value?.kind)

        f.launch = { _, redirect -> "$redirect?code=c&state=not-the-state" }
        m.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals(CloudNoticeKind.FAILED, m.notice.value?.kind)

        f.launch = { url, redirect -> "$redirect?code=c&state=${Regex("[?&]state=([^&]+)").find(url)!!.groupValues[1]}" }
        f.tokenAnswer = null
        m.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals(CloudNoticeKind.NETWORK, m.notice.value?.kind)
        assertTrue(m.rows.value.none { it.account != null }, "nothing was saved by any failure")
    }

    // @verifies SWR-MG-20#b
    @Test fun a_sign_in_the_provider_refused_is_signed_in_again_keeping_the_account() = runTest {
        val f = Fakes()
        val auth = CloudAuth(f.transport, CredentialStore.inMemory(), CloudAuthConfig(google = google), f.launcher)
        val m = CloudAccountsModel(auth)
        m.refresh()
        m.signIn(CloudService.GOOGLE_DRIVE)
        val id = m.rows.value.first { it.account != null }.account!!.id
        auth.markNeedsSignIn(id)
        m.refresh()
        assertTrue(m.rows.value.first { it.account != null }.needsSignIn)
        m.signIn(CloudService.GOOGLE_DRIVE)
        val row = m.rows.value.first { it.account != null }
        assertEquals(id, row.account!!.id, "the same account")
        assertFalse(row.needsSignIn)
    }

    // @verifies SWR-MG-20#c
    @Test fun signing_out_removes_the_account_and_says_when_the_provider_could_not_be_asked_to_end_access() = runTest {
        val f = Fakes()
        val m = model(f)
        m.refresh()
        m.signIn(CloudService.GOOGLE_DRIVE)
        m.signOut(CloudService.GOOGLE_DRIVE)
        assertEquals(CloudNoticeKind.SIGNED_OUT, m.notice.value?.kind, "Google has a revoke call")
        assertTrue(f.posts.any { "revoke" in it })
        assertNull(m.rows.value.first { it.service == CloudService.GOOGLE_DRIVE }.account)

        m.signIn(CloudService.ONEDRIVE)
        assertTrue(m.rows.value.first { it.service == CloudService.ONEDRIVE }.signedIn)
        m.signOut(CloudService.ONEDRIVE)
        assertEquals(CloudNoticeKind.SIGNED_OUT_NOT_REVOKED, m.notice.value?.kind, "Microsoft has none used here")
        assertNull(m.rows.value.first { it.service == CloudService.ONEDRIVE }.account, "the local sign-in is gone either way")
    }

    // @verifies SWR-MG-30#d
    @Test fun a_sign_out_the_provider_did_not_answer_is_asked_again_by_the_screen_and_forgotten_once_ended() = runTest {
        val f = Fakes()
        val m = model(f)
        m.refresh()
        m.signIn(CloudService.GOOGLE_DRIVE)
        f.revokeAnswer = null
        m.signOut(CloudService.GOOGLE_DRIVE)
        assertEquals(CloudNoticeKind.SIGNED_OUT_NOT_REVOKED, m.notice.value?.kind, "no answer: the grant may still work")
        assertNull(m.rows.value.first { it.service == CloudService.GOOGLE_DRIVE }.account, "the account is gone from the screen at once")
        val asked = f.posts.count { "revoke" in it }

        m.retryPendingRevocations()
        assertEquals(asked + 1, f.posts.count { "revoke" in it }, "still no answer: asked again, and kept")
        f.revokeAnswer = HttpResponse(200, emptyMap(), ByteArray(0))
        m.retryPendingRevocations()
        assertEquals(asked + 2, f.posts.count { "revoke" in it }, "ended")
        m.retryPendingRevocations()
        assertEquals(asked + 2, f.posts.count { "revoke" in it }, "and, once ended, never asked about again")
    }

    // @verifies SWR-MG-20#d
    @Test fun aws_keys_are_checked_kept_once_and_signing_out_removes_them() = runTest {
        val f = Fakes()
        val m = model(f)
        m.refresh()
        m.addAwsKeys("AKIAEXAMPLE", "secret with space", null)
        assertEquals(CloudNoticeKind.KEYS_INVALID, m.notice.value?.kind)
        assertNull(m.rows.value.first { it.service == CloudService.AWS_S3 }.account)

        m.addAwsKeys(" AKIAEXAMPLE ", "wJalrXUtnFEMI", "")
        assertEquals(CloudNoticeKind.KEYS_SAVED, m.notice.value?.kind)
        assertTrue(m.rows.value.first { it.service == CloudService.AWS_S3 }.signedIn)
        m.addAwsKeys("AKIAOTHER", "another", null)
        assertEquals(1, m.rows.value.count { it.account != null }, "replacing, not adding a second")

        m.signOut(CloudService.AWS_S3)
        assertNull(m.rows.value.first { it.service == CloudService.AWS_S3 }.account)
        assertTrue(f.posts.isEmpty(), "AWS keys are never sent anywhere by this screen")
    }

    // @verifies SWR-MG-24#d
    @Test fun a_webdav_login_is_checked_kept_once_and_signing_out_removes_it_without_sending_anything() = runTest {
        val f = Fakes()
        val m = model(f)
        m.refresh()
        m.addWebDavLogin("http://nas.example/dav", "alice", "pw")
        assertEquals(CloudNoticeKind.LOGIN_INVALID, m.notice.value?.kind, "http is refused")
        m.addWebDavLogin("https://nas.example/dav", "al:ice", "pw")
        assertEquals(CloudNoticeKind.LOGIN_INVALID, m.notice.value?.kind, "a colon in the name is refused")
        assertNull(m.rows.value.first { it.service == CloudService.WEBDAV }.account)

        m.addWebDavLogin(" https://nas.example/dav ", " alice ", "p w")
        assertEquals(CloudNoticeKind.LOGIN_SAVED, m.notice.value?.kind)
        assertTrue(m.rows.value.first { it.service == CloudService.WEBDAV }.signedIn)
        m.addWebDavLogin("https://nas.example/dav", "alice", "other")
        assertEquals(1, m.rows.value.count { it.account != null }, "replacing, not adding a second")

        m.signIn(CloudService.WEBDAV) // there is no browser sign-in
        assertEquals(0, f.shown)
        m.signOut(CloudService.WEBDAV)
        assertNull(m.rows.value.first { it.service == CloudService.WEBDAV }.account)
        assertEquals(CloudNoticeKind.SIGNED_OUT_NOT_REVOKED, m.notice.value?.kind)
        assertTrue(f.posts.isEmpty(), "a WebDAV login is never sent anywhere by this screen")
    }

    // @verifies SWR-MG-26#e
    @Test fun an_azure_signature_is_checked_kept_once_and_signing_out_removes_it_without_sending_anything() = runTest {
        val f = Fakes()
        val m = model(f)
        m.refresh()
        m.addAzureSas("spr=https&se=2099-01-01&sr=c&sp=r&sig=x")
        assertEquals(CloudNoticeKind.SAS_INVALID, m.notice.value?.kind, "read only cannot keep a backup")
        m.addAzureSas("spr=https&sr=c&sp=rcwdl&se=1970-01-01&sig=x")
        assertEquals(CloudNoticeKind.SAS_INVALID, m.notice.value?.kind, "expired")
        assertNull(m.rows.value.first { it.service == CloudService.AZURE_BLOB_SAS }.account)

        m.addAzureSas(" ?sv=2024-11-04&spr=https&se=2099-01-01&sr=c&sp=rcwdl&sig=abc%2B ")
        assertEquals(CloudNoticeKind.SAS_SAVED, m.notice.value?.kind)
        assertTrue(m.rows.value.first { it.service == CloudService.AZURE_BLOB_SAS }.signedIn)
        m.addAzureSas("sv=2024-11-04&spr=https&se=2099-01-01&sr=c&sp=rcwdl&sig=other")
        assertEquals(1, m.rows.value.count { it.account != null }, "replacing, not adding a second")

        m.signIn(CloudService.AZURE_BLOB_SAS) // there is no sign-in
        assertEquals(0, f.shown)
        m.signOut(CloudService.AZURE_BLOB_SAS)
        assertNull(m.rows.value.first { it.service == CloudService.AZURE_BLOB_SAS }.account)
        assertEquals(CloudNoticeKind.SIGNED_OUT_NOT_REVOKED, m.notice.value?.kind)
        assertTrue(f.posts.isEmpty(), "a signature is never sent anywhere by this screen")
    }

    // @verifies SWR-MG-20#e
    @Test fun an_unreadable_store_is_reported_and_never_overwritten() = runTest {
        // Sealed storage, as the app opens it: the value is written and read back through the sealing.
        val storage = life.neurone.core.common.ProtectedStorage.open(InMemoryKeyValueStore(), life.neurone.core.common.InMemorySecretKeyStore()) { setOf(CredentialStore.KEY) }
        val kv = storage.store
        kv.putString(CredentialStore.KEY, "this is not json")
        val f = Fakes()
        val m = model(f, CredentialStore.over(storage)!!)
        m.refresh()
        assertEquals(CloudNoticeKind.UNREADABLE, m.notice.value?.kind)
        assertEquals(CloudService.values().size, m.rows.value.size, "the list is still drawn")
        m.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals("this is not json", kv.getString(CredentialStore.KEY), "what could not be read was left alone")
    }

    // @verifies SWR-MG-20#b
    @Test fun one_action_runs_at_a_time() = runTest {
        val f = Fakes()
        val release = CompletableDeferred<Unit>()
        f.launch = { url, redirect ->
            release.await()
            "$redirect?code=c&state=${Regex("[?&]state=([^&]+)").find(url)!!.groupValues[1]}"
        }
        val m = model(f)
        m.refresh()
        val first = async { m.signIn(CloudService.GOOGLE_DRIVE) }
        while (f.shown == 0) kotlinx.coroutines.yield()
        assertEquals(CloudService.GOOGLE_DRIVE, m.busy.value)
        m.signIn(CloudService.ONEDRIVE) // ignored while one runs
        release.complete(Unit)
        first.await()
        assertEquals(1, f.shown, "the second request never reached the browser")
        assertNull(m.rows.value.first { it.service == CloudService.ONEDRIVE }.account)
        assertNull(m.busy.value)
    }

    // @verifies SWR-MG-30#d
    @Test fun replacing_a_credential_the_provider_cannot_end_says_the_earlier_one_may_still_work() = runTest {
        val f = Fakes()
        val auth = CloudAuth(f.transport, CredentialStore.inMemory(), CloudAuthConfig(google = google, microsoft = microsoft), f.launcher)
        val m = CloudAccountsModel(auth)
        m.refresh()

        // Microsoft has no call that ends a refresh token: signing in again says the earlier sign-in may still work.
        m.signIn(CloudService.ONEDRIVE)
        assertEquals(CloudNoticeKind.SIGNED_IN, m.notice.value?.kind, "a first sign-in replaced nothing")
        auth.markNeedsSignIn(m.rows.value.first { it.service == CloudService.ONEDRIVE }.account!!.id)
        m.refresh()
        m.signIn(CloudService.ONEDRIVE)
        assertEquals(CloudNoticeKind.REPLACED_NOT_REVOKED, m.notice.value?.kind)

        // Google confirms the revoke, so there is nothing to add.
        m.signIn(CloudService.GOOGLE_DRIVE)
        auth.markNeedsSignIn(m.rows.value.first { it.service == CloudService.GOOGLE_DRIVE }.account!!.id)
        m.refresh()
        m.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals(CloudNoticeKind.SIGNED_IN, m.notice.value?.kind)
        assertTrue(f.posts.any { "revoke" in it }, "the earlier Google grant was revoked")

        // Keys the person typed stay valid at the service until they delete them there.
        m.addAwsKeys("AKID", "secret-1", null)
        assertEquals(CloudNoticeKind.KEYS_SAVED, m.notice.value?.kind)
        m.addAwsKeys("AKID2", "secret-2", null)
        assertEquals(CloudNoticeKind.REPLACED_NOT_REVOKED, m.notice.value?.kind)
    }

    // @verifies SWR-MG-30#d
    @Test fun only_a_signed_in_onedrive_or_dropbox_row_says_it_keeps_deleted_files() = runTest {
        val m = model(Fakes())
        m.refresh()
        assertTrue(m.rows.value.none { it.keepsDeletedFiles }, "nothing signed in, nothing to say")
        m.signIn(CloudService.ONEDRIVE)
        m.signIn(CloudService.GOOGLE_DRIVE)
        assertEquals(listOf(CloudService.ONEDRIVE), m.rows.value.filter { it.keepsDeletedFiles }.map { it.service })
    }

    // @verifies SWR-MG-30#j
    @Test fun an_azure_sign_in_names_one_storage_account_and_a_name_that_is_not_one_opens_nothing() = runTest {
        val f = Fakes()
        val urls = mutableListOf<String>()
        val approve = f.launch
        f.launch = { url, redirect -> urls += url; approve(url, redirect) }
        val m = model(f)
        m.refresh()
        for (bad in listOf(null, "MyAccount", "my-account", "acct.evil.example")) {
            m.signIn(CloudService.AZURE_BLOB, bad)
            assertEquals(CloudNoticeKind.STORAGE_ACCOUNT_INVALID, m.notice.value?.kind, bad.toString())
            assertEquals(CloudService.AZURE_BLOB, m.notice.value?.service)
        }
        assertEquals(0, f.shown, "no browser opened")
        assertTrue(f.posts.isEmpty(), "nothing sent")

        m.signIn(CloudService.AZURE_BLOB, "myaccount")
        assertEquals(CloudNoticeKind.SIGNED_IN, m.notice.value?.kind)
        val row = m.rows.value.first { it.service == CloudService.AZURE_BLOB }
        assertTrue(row.signedIn)
        assertEquals("myaccount", row.storageAccount)
        val scope = java.net.URLDecoder.decode(Regex("[?&]scope=([^&]+)").find(urls.single())!!.groupValues[1], Charsets.UTF_8)
        assertEquals("https://myaccount.blob.core.windows.net/user_impersonation offline_access", scope)
        assertEquals(CloudService.AZURE_BLOB_SAS, row.narrowerRoute, "one container is still narrower than one storage account")
        assertNull(m.rows.value.first { it.service == CloudService.ONEDRIVE }.storageAccount)
    }
}
