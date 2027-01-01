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

/** `SWR-MG-30` (j): an Azure Blob sign-in asks Azure for the one storage account it names, and the store goes to that account only. */
class AzureOneAccountSignInTests {
    private class Wire : HttpTransport {
        val seen = mutableListOf<HttpRequest>()
        override suspend fun post(request: HttpRequest): HttpResponse? {
            seen += request
            return HttpResponse(200, emptyMap(), "<EnumerationResults><Blobs/></EnumerationResults>".encodeToByteArray())
        }
    }

    private fun scopeOf(url: String) = CloudAuth.queryParams(url, true)["scope"]

    // @verifies SWR-MG-30#j
    @Test
    fun theSignInTheTokenExchangeAndEveryRefreshAskForTheOneStorageAccountNamed() = runBlocking {
        val rig = Rig()
        val account = rig.auth.signIn(CloudService.AZURE_BLOB, storageAccount = "myaccount")
        val scope = "https://myaccount.blob.core.windows.net/user_impersonation offline_access"
        assertEquals(scope, CloudAuth.azureScope("myaccount"))
        assertEquals(scope, scopeOf(rig.browser.urls.single()), "the browser asks for the one account")
        assertEquals(scope, rig.providers.form(rig.providers.seen.single())["scope"], "and so does the token exchange")
        assertEquals("myaccount", account.storageAccount)
        assertFalse(account.needsSignIn)
        assertEquals("myaccount", rig.auth.accounts().single().storageAccount, "the name is kept with the account")

        val token = rig.auth.accessToken(account.id)
        assertEquals("access-1", token.bearer())
        rig.clock += 3599 - 59 // inside the refresh skew
        assertEquals("access-2", token.bearer())
        val refresh = rig.providers.form(rig.providers.seen.last())
        assertEquals("refresh_token", refresh["grant_type"])
        assertEquals(scope, refresh["scope"], "a refresh asks for the same one account, never for every one")
        for (sent in rig.browser.urls + rig.providers.seen.map { it.body.decodeToString() }) {
            assertFalse("storage.azure.com" in sent, "nothing asks for the resource that reaches every storage account")
        }
    }

    // @verifies SWR-MG-30#j
    @Test
    fun aNameThatIsNotAStorageAccountOrANameForAnotherServiceIsRefusedBeforeAnythingOpens() = runBlocking {
        val rig = Rig()
        val bad = listOf(
            null, "", "ab", "a".repeat(25), "MyAccount", "my-account", "my_account", "my account", "acct.evil.example",
            "myaccount/x", "myaccount?x=1", "myaccount#x", "me@myaccount", "my\naccount", "ｍyaccount",
        )
        for (name in bad) {
            val e = assertFailsWith<CloudAuthException>(name.toString()) { rig.auth.signIn(CloudService.AZURE_BLOB, storageAccount = name) }
            assertEquals(CloudAuthProblem.INVALID_INPUT, e.problem, name.toString())
            if (!name.isNullOrBlank()) assertFalse(name.trim() in e.message.orEmpty(), "the message does not quote the name")
        }
        val e = assertFailsWith<CloudAuthException> { rig.auth.signIn(CloudService.ONEDRIVE, storageAccount = "myaccount") }
        assertEquals(CloudAuthProblem.INVALID_INPUT, e.problem, "only an Azure Blob sign-in names a storage account")
        assertTrue(rig.browser.urls.isEmpty(), "no browser opened")
        assertTrue(rig.providers.seen.isEmpty(), "nothing sent")
        assertTrue(rig.auth.accounts().isEmpty(), "nothing kept")

        // A build with no Microsoft registration says so first, whatever the name.
        for (name in listOf(null, "myaccount")) {
            val unset = Rig(CloudAuthConfig())
            assertEquals(CloudAuthProblem.NOT_CONFIGURED, assertFailsWith<CloudAuthException> { unset.auth.signIn(CloudService.AZURE_BLOB, storageAccount = name) }.problem)
        }

        // Surrounding spaces are not part of the name.
        assertEquals("myaccount", rig.auth.signIn(CloudService.AZURE_BLOB, storageAccount = " myaccount ").storageAccount)
    }

    // @verifies SWR-MG-30#j
    @Test
    fun signingInAgainKeepsTheNameUnlessAnotherIsGiven() = runBlocking {
        val rig = Rig()
        val first = rig.auth.signIn(CloudService.AZURE_BLOB, storageAccount = "myaccount")
        rig.providers.refreshError = "invalid_grant"
        rig.clock += 3599
        assertEquals(CloudAuthProblem.SIGN_IN_REQUIRED, assertFailsWith<CloudAuthException> { rig.auth.accessToken(first.id).bearer() }.problem)
        assertTrue(rig.auth.accounts().single().needsSignIn)
        rig.providers.refreshError = null

        val again = rig.auth.signIn(CloudService.AZURE_BLOB, replacing = first.id)
        assertEquals(first.id, again.id)
        assertEquals("myaccount", again.storageAccount)
        assertEquals(CloudAuth.azureScope("myaccount"), scopeOf(rig.browser.urls.last()))

        val other = rig.auth.signIn(CloudService.AZURE_BLOB, replacing = first.id, storageAccount = "otheraccount")
        assertEquals("otheraccount", other.storageAccount)
        assertEquals(CloudAuth.azureScope("otheraccount"), scopeOf(rig.browser.urls.last()))
        assertEquals("otheraccount", rig.auth.accounts().single().storageAccount)
    }

    // @verifies SWR-MG-30#j
    @Test
    fun aSignInKeptFromBeforeItNamedAnAccountIsNeverUsedAndSigningInAgainAsksForOne() = runBlocking {
        val rig = Rig()
        val made = rig.auth.signIn(CloudService.AZURE_BLOB, storageAccount = "myaccount")
        // As an earlier version kept it: the same tokens, asked for every storage account, and no name.
        val vault = rig.credentials.load()
        rig.credentials.save(
            vault.withAccounts(
                vault.accounts.map {
                    StoredAccount(it.id, it.service, it.createdAtEpochSeconds, false, it.accessToken, it.accessTokenExpiresAt, it.refreshToken)
                },
            ),
        )
        val old = rig.auth.accounts().single()
        assertTrue(old.needsSignIn, "it reads as needing sign-in")
        assertNull(old.storageAccount)

        val sentBefore = rig.providers.seen.size
        assertEquals(CloudAuthProblem.SIGN_IN_REQUIRED, assertFailsWith<CloudAuthException> { rig.auth.accessToken(made.id).bearer() }.problem)
        val wire = Wire()
        val e = assertFailsWith<CloudAuthException> {
            CloudStores.storeFor(rig.auth, wire, old, CloudStores.target(CloudService.AZURE_BLOB, mapOf(TargetField.CONTAINER to "backups")))
        }
        assertEquals(CloudAuthProblem.SIGN_IN_REQUIRED, e.problem)
        assertTrue(wire.seen.isEmpty(), "its token is never sent")
        assertEquals(sentBefore, rig.providers.seen.size, "and never refreshed")

        val urlsBefore = rig.browser.urls.size
        val noName = assertFailsWith<CloudAuthException> { rig.auth.signIn(CloudService.AZURE_BLOB, replacing = made.id) }
        assertEquals(CloudAuthProblem.INVALID_INPUT, noName.problem, "signing in again asks for the name")
        assertEquals(urlsBefore, rig.browser.urls.size, "no browser opened")

        val named = rig.auth.signIn(CloudService.AZURE_BLOB, replacing = made.id, storageAccount = "myaccount")
        assertEquals(made.id, named.id)
        assertFalse(named.needsSignIn)
        assertEquals(CloudAuth.azureScope("myaccount"), scopeOf(rig.browser.urls.last()))
    }

    // @verifies SWR-MG-30#j
    @Test
    fun theStoreGoesToTheSignInsAccountAndToNoOtherWhateverAKeptPlaceNames() = runBlocking {
        val rig = Rig()
        val account = rig.auth.signIn(CloudService.AZURE_BLOB, storageAccount = "myaccount")
        // A place kept from before also named a storage account: it is not read.
        val kept = BackupTarget(mapOf(TargetField.STORAGE_ACCOUNT to "otheraccount", TargetField.CONTAINER to "backups"))
        val wire = Wire()
        runCatching { CloudStores.storeFor(rig.auth, wire, account, kept).list("") }
        val sent = wire.seen.single()
        assertTrue(sent.url.startsWith("https://myaccount.blob.core.windows.net/backups?"), "the sign-in's account and the kept container")
        assertFalse("otheraccount" in sent.url)
        assertEquals("Bearer access-1", sent.headers["Authorization"])

        // A record whose name was changed on the disk to one that is not a name is refused, and nothing is sent.
        val vault = rig.credentials.load()
        rig.credentials.save(vault.withAccounts(vault.accounts.map { StoredAccount(it.id, it.service, it.createdAtEpochSeconds, false, it.accessToken, it.accessTokenExpiresAt, it.refreshToken, azureStorageAccount = "evil.example/x") }))
        val changed = rig.auth.accounts().single()
        assertTrue(changed.needsSignIn, "a name that is not one reads as none")
        assertNull(changed.storageAccount, "and is not shown")
        val sentBefore = rig.providers.seen.size
        assertEquals(CloudAuthProblem.SIGN_IN_REQUIRED, assertFailsWith<CloudAuthException> { rig.auth.accessToken(account.id).bearer() }.problem)
        assertEquals(sentBefore, rig.providers.seen.size, "nothing is refreshed")
        val quiet = Wire()
        assertEquals(CloudAuthProblem.SIGN_IN_REQUIRED, assertFailsWith<CloudAuthException> { CloudStores.storeFor(rig.auth, quiet, changed, kept) }.problem)
        assertTrue(quiet.seen.isEmpty())
    }
}
