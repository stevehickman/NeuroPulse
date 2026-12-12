package life.neurone.core.cloudauth

import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.longOrNull
import life.neurone.core.cloud.AccessToken
import life.neurone.core.cloud.AwsCredentials
import life.neurone.core.cloud.AwsCredentialsProvider
import life.neurone.core.cloud.AzureSasProvider
import life.neurone.core.cloud.WebDavLogin
import life.neurone.core.cloud.WebDavLoginProvider
import life.neurone.core.cloud.CloudKitCredentials
import life.neurone.core.cloud.CloudStoreException
import life.neurone.core.cloud.percentDecode
import life.neurone.core.cloud.percentEncode
import life.neurone.core.data.RandomSource
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.platform.Digests
import life.neurone.core.platform.epochSeconds
import life.neurone.core.platform.toHex

/**
 * Sign-in, credential storage and refresh for the cloud stores of `:cloudstore` (SWR-MG-11, `docs/np_sw_cloudstore_001.md` §4c).
 * It never holds a credential of NeurOne's: every token here is the person's own at the provider, kept on this install, sealed at rest
 * through [CredentialStore], and sent nowhere but to that provider.
 *
 * - **Google and Microsoft:** OAuth 2.0 authorization code with PKCE (RFC 7636, `S256`) as a public client. The person signs in in the
 *   system browser ([AuthorizationLauncher]); the library checks `state`, redeems the code, keeps the refresh token, and
 *   [accessToken] refreshes silently. A refresh the provider refuses (`invalid_grant`) marks the account [CloudAccount.needsSignIn]; a
 *   refresh that gets no answer does not.
 * - **Apple (CloudKit Web Services):** the web-authentication token Apple's sign-in page returns, kept beside the container's API token.
 *   Apple's flow has no `state` and no PKCE, so a sign-in runs only where the callback is bound to the request ([CloudKitConfig],
 *   [ConfinedCallbackLauncher]); elsewhere CloudKit reads as not configured.
 * - **AWS:** the access key, secret and optional session token the person types ([addAwsKeys]); no browser sign-in exists.
 *
 * The identity of the person is never requested (no `openid`, `email` or `profile` scope, and not Dropbox's `account_info.read`): NeurOne needs a
 * grant to a folder, not to know who holds it, and an account is shown by the local id, which the host may label with whatever the person types.
 *
 * **A credential that leaves this install is ended at the provider where the provider has a call for it** (SWR-MG-30 (d)): at [signOut], when a
 * sign-in replaces an earlier one ([signIn] with `replacing`; the earlier grant is revoked **before** the browser opens, because Google's page says a
 * revocation ends every token of the project's grant, so revoking afterwards could end the new one), and at [signOutAll] for an erase. Where
 * there is no call (Microsoft, Apple, and every credential the person typed), or it fails, the result says so and the host tells the person.
 *
 * **A revocation that got no answer is asked again** (`SWR-MG-30` (d), `OI-PRIV-15` (viii)). What the call needs is kept, sealed with the accounts,
 * as a [PendingRevocation] written in the same save that lets the credential go, so a run that ends before the provider answers loses nothing;
 * it is dropped when the provider confirms or refuses the token, and kept on no answer, a 408, a 429 or a server error, which another try could
 * change. [retryPendingRevocations] asks about every kept one; so do [signOut], after its own call, and a browser sign-in, before the browser
 * opens. A kept Google revocation waits while this install holds a live Google grant, unless the call is itself ending one: Google's page says a
 * revocation "removes all OAuth 2.0 scopes previously granted to a project", which may include a grant made since for the same Google account.
 * An erase asks about every kept one once, with the rest, and keeps none, because it removes everything here.
 */
class CloudAuth(
    private val transport: HttpTransport,
    private val credentials: CredentialStore,
    private val config: CloudAuthConfig,
    private val launcher: AuthorizationLauncher,
    private val random: RandomSource = SystemRandomSource,
    private val sha256: (ByteArray) -> ByteArray = Digests::sha256,
    private val now: () -> Long = ::epochSeconds,
    // PROVISIONAL (UC-113): no measurement of how long a token endpoint takes on a slow network.
    private val timeoutSeconds: Int = 30,
    /** An access token this close to expiry is refreshed first, so it does not expire in flight. No figure is derived (`UC-112`). */
    // PROVISIONAL (UC-112): no measurement of clock error or of how long a request holds a token.
    private val expirySkewSeconds: Long = 60,
    /** Where this runs, so a redirect the platform cannot receive is [isConfigured] false and fails with NOT_CONFIGURED before a browser opens (`SWR-MG-25`). Null checks nothing. */
    private val redirectPlatform: RedirectPlatform? = null,
) {
    private val lock = Mutex()

    /**
     * Held by every step that asks a provider to end a grant, so a pending one is never asked about twice at once and its record is settled by the
     * pass that asked. Taken before [lock] and never while holding it; [lock] is held only to read and write the vault, never across a revocation.
     */
    private val revocations = Mutex()
    private val json = Json { ignoreUnknownKeys = true }

    /** The accounts on this install. */
    /**
     * Whether this build holds a registration for [service]'s provider. False means a sign-in to it fails with [CloudAuthProblem.NOT_CONFIGURED]
     * before anything is sent, so a screen can say so up front. AWS has no registration to hold: the person brings their own keys.
     */
    fun isConfigured(service: CloudService): Boolean = when (service.family) {
        AccountFamily.GOOGLE -> config.google != null && redirectWorks(AccountFamily.GOOGLE, config.google.redirectUri)
        AccountFamily.MICROSOFT -> config.microsoft != null && redirectWorks(AccountFamily.MICROSOFT, config.microsoft.redirectUri)
        AccountFamily.APPLE -> cloudKitConfig?.let { cloudKitCallbackIsBound(it) } == true
        AccountFamily.AWS -> true
        AccountFamily.DROPBOX -> config.dropbox != null && redirectWorks(AccountFamily.DROPBOX, config.dropbox.redirectUri)
        AccountFamily.WEBDAV -> true
        AccountFamily.AZURE_SAS -> true
    }

    private fun redirectWorks(family: AccountFamily, redirectUri: String): Boolean =
        redirectPlatform == null || RedirectRules.problem(redirectPlatform, family, redirectUri) == null

    /**
     * The CloudKit container this build is registered with, or null; an adapter needs its name, environment and address. Null too when its address
     * is not `https` ([CloudKitConfig.baseUrlIsHttps], `SWR-MG-30` (h)): the tokens go in every request's query, so nothing here hands out an
     * address that would send them in the clear.
     */
    val cloudKitConfig: CloudKitConfig? get() = config.cloudKit?.takeIf { it.baseUrlIsHttps }

    suspend fun accounts(): List<CloudAccount> = lock.withLock { credentials.load().accounts.map { it.view() } }

    // ── Sign-in ────────────────────────────────────────────────────────────────────────────────────────────────────

    /**
     * Sign in to [service] through the system browser and keep the result. With [replacing] it signs an existing account in again (after
     * [CloudAccount.needsSignIn]) and keeps its id. AWS has no browser sign-in: use [addAwsKeys].
     *
     * **Azure Blob names one storage account** ([storageAccount], `SWR-MG-30` (j)): the sign-in and every refresh ask Azure for that account's
     * own resource only ([azureScope]). Signing in again reuses the name kept with the account unless another is given. A name that is not
     * Microsoft's form of one (3 to 24 lowercase letters and digits) is refused before anything opens, and so is a name given for any other
     * service.
     */
    suspend fun signIn(service: CloudService, replacing: String? = null, storageAccount: String? = null): CloudAccount {
        val existing = replacing?.let { checkReplacing(it, service) }
        if (storageAccount != null && service != CloudService.AZURE_BLOB) {
            throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "only an Azure Blob sign-in names a storage account")
        }
        return when (service.family) {
            AccountFamily.GOOGLE, AccountFamily.MICROSOFT, AccountFamily.DROPBOX -> {
                endpoints(service) // a provider that is not set up fails here, before the earlier grant is touched
                val account = if (service == CloudService.AZURE_BLOB) oneStorageAccount(storageAccount ?: existing?.azureStorageAccount) else null
                val replaced = replacing?.let { endReplacedGrant(it) }
                // Before the browser opens, so a kept revocation cannot end the grant about to be made (Google's wording, see the class).
                revocations.withLock { retryPending(googleGrantEnding = replacing != null && service.family == AccountFamily.GOOGLE) }
                oauthSignIn(service, replacing, replaced, account)
            }
            AccountFamily.APPLE -> cloudKitSignIn(replacing)
            AccountFamily.AWS -> throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "AWS has no browser sign-in; the person's access key is added with addAwsKeys")
            AccountFamily.WEBDAV -> throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "WebDAV has no browser sign-in; the person's login is added with addWebDavLogin")
            AccountFamily.AZURE_SAS -> throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "a shared access signature has no sign-in; it is added with addAzureSas")
        }
    }

    private suspend fun checkReplacing(id: String, service: CloudService): StoredAccount {
        val existing = lock.withLock { credentials.load().accounts.firstOrNull { it.id == id } }
            ?: throw CloudAuthException(CloudAuthProblem.UNKNOWN_ACCOUNT, "no such account to sign in again")
        if (existing.service != service) throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "the account is for a different service")
        return existing
    }

    /**
     * [name] when it is one Azure storage account's name as Microsoft gives the rule (3 to 24 characters, digits and lowercase letters only:
     * *Storage account overview*, read 2026-12-11); anything else is refused, and nothing is sent or opened. The message never quotes it.
     */
    private fun oneStorageAccount(name: String?): String {
        val n = name?.trim().orEmpty()
        if (!TargetField.STORAGE_ACCOUNT.accepts(n)) {
            throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "an Azure Blob sign-in names one storage account: 3 to 24 lowercase letters and digits")
        }
        return n
    }

    /** The scope a sign-in or a refresh asks for: the service's own, or for Azure Blob the one storage account's ([azureScope]). */
    private fun scopeOf(service: CloudService, storageAccount: String?): String =
        if (service != CloudService.AZURE_BLOB) service.scope!!
        else azureScope(storageAccount ?: throw CloudAuthException(CloudAuthProblem.SIGN_IN_REQUIRED, "the Azure Blob sign-in names no storage account"))

    private class OAuthEndpoints(
        val authorize: String,
        val token: String,
        val revoke: String?,
        val clientId: String,
        val redirectUri: String,
        val clientSecret: String?,
    )

    private fun endpoints(service: CloudService): OAuthEndpoints = when (service.family) {
        AccountFamily.GOOGLE -> {
            val c = config.google ?: throw CloudAuthException(CloudAuthProblem.NOT_CONFIGURED, "no Google OAuth client is configured")
            checkRedirect(family = AccountFamily.GOOGLE, c.redirectUri)
            OAuthEndpoints(
                "https://accounts.google.com/o/oauth2/v2/auth", "https://oauth2.googleapis.com/token",
                "https://oauth2.googleapis.com/revoke", c.clientId, c.redirectUri, c.secretForTokenCalls,
            )
        }
        AccountFamily.MICROSOFT -> {
            val c = config.microsoft ?: throw CloudAuthException(CloudAuthProblem.NOT_CONFIGURED, "no Microsoft app registration is configured")
            checkRedirect(family = AccountFamily.MICROSOFT, c.redirectUri)
            val tenant = if (service == CloudService.ONEDRIVE) c.oneDriveTenant else c.azureTenant
            OAuthEndpoints(
                "https://login.microsoftonline.com/${percentEncode(tenant)}/oauth2/v2.0/authorize",
                "https://login.microsoftonline.com/${percentEncode(tenant)}/oauth2/v2.0/token",
                null, c.clientId, c.redirectUri, null,
            )
        }
        AccountFamily.DROPBOX -> {
            val c = config.dropbox ?: throw CloudAuthException(CloudAuthProblem.NOT_CONFIGURED, "no Dropbox app is configured")
            checkRedirect(family = AccountFamily.DROPBOX, c.redirectUri)
            // As Dropbox's Python SDK builds them (read 2026-10-28, UC-116): the authorize page is on www.dropbox.com, the token call on api.dropboxapi.com, and a PKCE client sends the verifier and no secret.
            OAuthEndpoints("https://www.dropbox.com/oauth2/authorize", "https://api.dropboxapi.com/oauth2/token", DROPBOX_REVOKE, c.appKey, c.redirectUri, null)
        }
        else -> throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "${service.name} does not use OAuth")
    }

    /** A redirect this platform cannot receive is not a configuration: the message names the problem and never the address. */
    private fun checkRedirect(family: AccountFamily, redirectUri: String) {
        val platform = redirectPlatform ?: return
        RedirectRules.problem(platform, family, redirectUri)?.let {
            throw CloudAuthException(CloudAuthProblem.NOT_CONFIGURED, "the registered redirect cannot work on $platform: $it")
        }
    }

    /**
     * Ask the provider to end the grant the account [id] holds, before a new sign-in takes its place. When the provider confirms, the dead tokens
     * are dropped and the account reads as needing sign-in, so a browser the person then closes leaves no credential that looks alive. When it
     * has no call or the call failed, the record is left as it is: the grant may stand, and a later sign-out can still try to end it. If the new
     * sign-in completes over a call that got no answer, [store] keeps the earlier grant as a [PendingRevocation], so it is still asked again.
     */
    private suspend fun endReplacedGrant(id: String): Attempt = revocations.withLock {
        val old = lock.withLock { credentials.load().accounts.firstOrNull { it.id == id } }
        val attempt = old?.let { PendingRevocation.of(it) }?.let { revoke(it) } ?: Attempt.NOT_AVAILABLE
        if (attempt == Attempt.REVOKED) {
            lock.withLock {
                val vault = credentials.load()
                credentials.save(
                    vault.withAccounts(vault.accounts.map { if (it.id == id) it.copyWith(needsSignIn = true, accessToken = null, accessTokenExpiresAt = 0, refreshToken = null) else it }),
                )
            }
        }
        attempt
    }

    private suspend fun oauthSignIn(service: CloudService, replacing: String?, replaced: Attempt?, storageAccount: String?): CloudAccount {
        val e = endpoints(service)
        val scope = scopeOf(service, storageAccount)
        val pkce = Pkce.create(random, sha256)
        val state = Base64Url.encode(random.nextBytes(16))
        val url = e.authorize + "?" + form(
            "client_id" to e.clientId,
            "redirect_uri" to e.redirectUri,
            "response_type" to "code",
            "scope" to scope,
            "state" to state,
            "code_challenge" to pkce.challenge,
            "code_challenge_method" to "S256",
            // Dropbox gives a refresh token only to a request that asks for offline access.
            *(if (service.family == AccountFamily.DROPBOX) arrayOf("token_access_type" to "offline") else emptyArray()),
        )
        val back = launch(url, e.redirectUri) { ExternalBrowserLauncher.isRedirect(it, e.redirectUri) && queryParams(it, plusIsSpace = true)["state"] == state }
        val code = codeFrom(back, e.redirectUri, state)
        val reply = tokenReply(
            postForm(
                e.token,
                listOfNotNull(
                    "client_id" to e.clientId,
                    "grant_type" to "authorization_code",
                    "code" to code,
                    "redirect_uri" to e.redirectUri,
                    "code_verifier" to pkce.verifier,
                    e.clientSecret?.let { "client_secret" to it },
                    if (service.family == AccountFamily.MICROSOFT) "scope" to scope else null,
                ),
            ),
            refreshing = false,
        )
        val refresh = reply["refresh_token"]?.jsonPrimitive?.contentOrNull
            ?: throw CloudAuthException(CloudAuthProblem.PROVIDER, "the provider returned no refresh token")
        val at = now()
        return store(service, replacing, replaced) { id, created ->
            StoredAccount(
                id, service, created, false,
                accessToken = reply["access_token"]!!.jsonPrimitive.content,
                accessTokenExpiresAt = at + (reply["expires_in"]?.jsonPrimitive?.longOrNull ?: 0L),
                refreshToken = refresh,
                azureStorageAccount = storageAccount,
            )
        }
    }

    /** Through a [SelectiveAuthorizationLauncher] an address that is not this request's answer does not end the wait; any other launcher hands back what it gets. */
    private suspend fun launch(url: String, redirectUri: String, isAnswer: (String) -> Boolean): String =
        (launcher as? SelectiveAuthorizationLauncher)?.authorize(url, redirectUri, isAnswer) ?: launcher.authorize(url, redirectUri)

    /**
     * The authorization code of a redirect. `state` is checked **before anything else in the address is read** (`OI-PRIV-13`): an address
     * without this request's `state` did not come from the provider's answer to it, so its `error` and its `code` mean nothing. The provider's
     * error text is never quoted: it is mapped to [OAuthRedirectError].
     */
    private fun codeFrom(redirect: String, redirectUri: String, state: String): String {
        if (!ExternalBrowserLauncher.isRedirect(redirect, redirectUri)) throw CloudAuthException(CloudAuthProblem.PROVIDER, "the browser came back to an address that is not the redirect")
        val p = queryParams(redirect, plusIsSpace = true)
        if (p["state"] != state) throw CloudAuthException(CloudAuthProblem.STATE_MISMATCH, "the answer is not for this sign-in request")
        p["error"]?.let { err ->
            val kind = OAuthRedirectError.of(err)
            throw CloudAuthException(if (kind == OAuthRedirectError.ACCESS_DENIED) CloudAuthProblem.DENIED else CloudAuthProblem.PROVIDER, "sign-in was refused: ${kind.name}")
        }
        return p["code"] ?: throw CloudAuthException(CloudAuthProblem.PROVIDER, "the redirect carried no authorization code")
    }

    /** The nonce parameter of [c] when it is one that can be sent: a plain name that is not the token's own. */
    private fun cloudKitNonceParameter(c: CloudKitConfig): String? = c.callbackNonceParameter?.takeIf { name ->
        name.isNotEmpty() && name != CK_TOKEN && name.all { it in 'a'..'z' || it in 'A'..'Z' || it in '0'..'9' || it == '_' || it == '-' }
    }

    /** Whether a CloudKit callback can be tied to the request that opened it here (`OI-PRIV-13`); when it cannot, CloudKit is not offered. */
    private fun cloudKitCallbackIsBound(c: CloudKitConfig): Boolean = launcher is ConfinedCallbackLauncher || cloudKitNonceParameter(c) != null

    private suspend fun cloudKitSignIn(replacing: String?): CloudAccount {
        val c = cloudKitConfig ?: throw CloudAuthException(CloudAuthProblem.NOT_CONFIGURED, NO_CLOUDKIT)
        // Before anything is sent. The callback's token is the credential itself: accepted unbound, anything that can deliver an address to the
        // callback attaches an iCloud account of its own and the backup goes there.
        if (!cloudKitCallbackIsBound(c)) {
            throw CloudAuthException(CloudAuthProblem.NOT_CONFIGURED, "a CloudKit sign-in cannot be tied to its request on this host, so it is not offered")
        }
        val probe = transport.post(
            HttpRequest(
                "${c.baseUrl}/database/1/${percentEncode(c.container)}/${c.environment}/private/users/current?ckAPIToken=${percentEncode(c.apiToken)}",
                emptyMap(), ByteArray(0), "GET", timeoutSeconds,
            ),
        ) ?: throw CloudAuthException(CloudAuthProblem.NETWORK, "no answer from CloudKit")
        val body = parseObject(probe)
        val signInUrl = body?.get("redirectURL")?.jsonPrimitive?.contentOrNull
        if (body?.get("serverErrorCode")?.jsonPrimitive?.contentOrNull != "AUTHENTICATION_REQUIRED" || signInUrl == null) {
            throw CloudAuthException(CloudAuthProblem.PROVIDER, "CloudKit did not ask for sign-in (status ${probe.status})")
        }
        // The sign-in page is an address the reply named: opened only when it is https (SWR-MG-30 (b)). The message does not hold it.
        if (!signInUrl.startsWith("https://")) throw CloudAuthException(CloudAuthProblem.PROVIDER, "CloudKit named a sign-in page that is not an https address")
        // 16 random bytes, as the OAuth `state` is: RFC 6749 section 10.10 asks that a guess succeed with probability of at most 2^-128.
        val parameter = cloudKitNonceParameter(c)
        val nonce = parameter?.let { Base64Url.encode(random.nextBytes(16)) }
        val carriesNonce = { address: String -> nonce == null || queryParams(address, plusIsSpace = false)[parameter] == nonce }
        val url = if (nonce == null) signInUrl else {
            val page = signInUrl.substringBefore('#')
            page + (if ('?' in page) "&" else "?") + "$parameter=$nonce" + signInUrl.substring(page.length)
        }
        val back = launch(url, c.signInCallbackUri) { ExternalBrowserLauncher.isRedirect(it, c.signInCallbackUri) && carriesNonce(it) }
        if (!ExternalBrowserLauncher.isRedirect(back, c.signInCallbackUri)) throw CloudAuthException(CloudAuthProblem.PROVIDER, "the browser came back to an address that is not the sign-in callback")
        // Before the token is read: a callback without this request's nonce is not Apple's answer to it, whatever token it carries.
        if (!carriesNonce(back)) throw CloudAuthException(CloudAuthProblem.STATE_MISMATCH, "the answer is not for this sign-in request")
        // The token holds '+', '/' and '=' and may arrive encoded or not; '+' here is a plus, not a space.
        val token = queryParams(back, plusIsSpace = false)[CK_TOKEN]
            ?: throw CloudAuthException(CloudAuthProblem.DENIED, "sign-in returned no web authentication token")
        // Not verified here: Apple says a token serves one round trip and the next comes in the reply, so a probe would spend it. The first
        // adapter call is the check, and a refusal comes back as status 421 (needsSignIn).
        // Apple's pages name no call that ends a web authentication token, so an earlier one is only forgotten here.
        return store(CloudService.ICLOUD_CLOUDKIT, replacing, replacing?.let { Attempt.NOT_AVAILABLE }) { id, created ->
            StoredAccount(id, CloudService.ICLOUD_CLOUDKIT, created, false, webAuthToken = token)
        }
    }

    /**
     * Keep the person's AWS access key as an account of [CloudService.AWS_S3]. [expiresAtEpochSeconds] is for temporary keys; 0 means
     * none. Nothing is sent to AWS here, so a wrong key is found by the first request and not by this call.
     */
    suspend fun addAwsKeys(
        accessKeyId: String,
        secretAccessKey: String,
        sessionToken: String? = null,
        expiresAtEpochSeconds: Long = 0,
        replacing: String? = null,
    ): CloudAccount {
        fun bad(s: String) = s.isEmpty() || s.any { it.isWhitespace() || it.code < 0x20 || it.code == 0x7F }
        if (bad(accessKeyId) || bad(secretAccessKey) || (sessionToken != null && bad(sessionToken))) {
            throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "an AWS key may not be empty or contain a space or control character")
        }
        if (expiresAtEpochSeconds != 0L && expiresAtEpochSeconds <= now()) throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "these AWS keys have already expired")
        replacing?.let { checkReplacing(it, CloudService.AWS_S3) }
        return store(CloudService.AWS_S3, replacing, typed = true) { id, created ->
            StoredAccount(
                id, CloudService.AWS_S3, created, false,
                awsAccessKeyId = accessKeyId, awsSecretAccessKey = secretAccessKey, awsSessionToken = sessionToken, awsExpiresAt = expiresAtEpochSeconds,
            )
        }
    }

    /**
     * Keep the person's WebDAV login as an account of [CloudService.WEBDAV]. [url] must be an `https` collection address that [WebDavAddress] accepts,
     * [user] a name without a colon or control character (RFC 7617: the user name of Basic credentials cannot contain a colon), [password] any text
     * without a control character. Nothing is sent to the server here, so a wrong login is found by the first request and not by this call.
     */
    suspend fun addWebDavLogin(url: String, user: String, password: String, replacing: String? = null): CloudAccount {
        val address = WebDavAddress.parse(url) ?: throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "that is not an https address of a WebDAV folder")
        if (user.isEmpty() || user.any { it == ':' || it.code < 0x20 || it.code == 0x7F }) {
            throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "a WebDAV user name may not be empty or contain a colon or control character")
        }
        if (password.isEmpty() || password.any { it.code < 0x20 || it.code == 0x7F }) {
            throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "a WebDAV password may not be empty or contain a control character")
        }
        replacing?.let { checkReplacing(it, CloudService.WEBDAV) }
        return store(CloudService.WEBDAV, replacing, typed = true) { id, created ->
            StoredAccount(id, CloudService.WEBDAV, created, false, webdavUrl = address, webdavUser = user, webdavPassword = password)
        }
    }

    /**
     * Keep a shared access signature the person pasted as an account of [CloudService.AZURE_BLOB_SAS]. [AzureSas.parse] checks it can do what a backup needs and
     * has not expired. Nothing is sent to Azure here, so a wrong signature is found by the first request and not by this call.
     */
    suspend fun addAzureSas(sas: String, replacing: String? = null): CloudAccount {
        val parsed = AzureSas.parse(sas, now()) ?: throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "that is not a usable shared access signature")
        replacing?.let { checkReplacing(it, CloudService.AZURE_BLOB_SAS) }
        return store(CloudService.AZURE_BLOB_SAS, replacing, typed = true) { id, created ->
            StoredAccount(id, CloudService.AZURE_BLOB_SAS, created, false, azureSas = parsed.query, azureSasExpiresAt = parsed.expiresAtEpochSeconds)
        }
    }

    /** The signature of an Azure SAS account for `AzureBlobObjectStore`, read at every call. One past its expiry, or one Azure refused (flagged), asks for a new one. */
    fun azureSas(accountId: String): AzureSasProvider = AzureSasProvider {
        lock.withLock {
            val acc = credentials.load().accounts.firstOrNull { it.id == accountId } ?: throw CloudAuthException(CloudAuthProblem.UNKNOWN_ACCOUNT, "no such account")
            if (acc.service != CloudService.AZURE_BLOB_SAS) throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "${acc.service.name} is not an access-signature account")
            // Checked again at every call, by the rules in force now: a signature kept under an earlier, looser check (no expiry read, no `sr`) is not used.
            val checked = acc.azureSas?.let { AzureSas.parse(it, now()) }
            if (acc.needsSignIn || checked == null) {
                throw CloudAuthException(CloudAuthProblem.SIGN_IN_REQUIRED, "the access signature has expired, was refused or is not one a backup may use; a new one is needed")
            }
            checked.query
        }
    }

    /**
     * The login of a WebDAV account for `WebDavObjectStore`, read at every call. A login the server refused (flagged) asks the person to sign in again.
     * The stored address is checked again by [WebDavAddress.parse] at every call, by the rules in force now (`SWR-MG-30` (h), `OI-PRIV-15` (ix)), as
     * an Azure signature is: the password goes with every request, so an address that is not `https`, or that the rules no longer take, is never
     * used, and the person is asked to enter the login again.
     */
    fun webDavLogin(accountId: String): WebDavLoginProvider = WebDavLoginProvider {
        lock.withLock {
            val acc = credentials.load().accounts.firstOrNull { it.id == accountId } ?: throw CloudAuthException(CloudAuthProblem.UNKNOWN_ACCOUNT, "no such account")
            if (acc.service != CloudService.WEBDAV) throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "${acc.service.name} is not a WebDAV account")
            val address = acc.webdavUrl?.let { WebDavAddress.parse(it) }
            if (acc.needsSignIn || address == null) {
                throw CloudAuthException(CloudAuthProblem.SIGN_IN_REQUIRED, "the person must enter the login again: it was refused, or its address is not one a login may be sent to")
            }
            WebDavLogin(address, WebDavAddress.basic(acc.webdavUser!!, acc.webdavPassword!!))
        }
    }

    /**
     * Keep the account [make] builds, in place of [replacing] when given. [replaced] is what was done at the provider about the credential it takes
     * the place of. With [typed] (a key, login or signature the person typed) that is worked out here: nothing can end such a credential from this
     * app, so replacing one with a different one is [Revocation.NOT_AVAILABLE], and typing the same one again replaces nothing. When the earlier
     * grant's revocation got no answer ([Attempt.NO_VERDICT]), what ending it needs is kept as a [PendingRevocation] in the same save that
     * overwrites its tokens, so the new sign-in does not drop a grant that is still live.
     */
    private suspend fun store(service: CloudService, replacing: String?, replaced: Attempt? = null, typed: Boolean = false, make: (String, Long) -> StoredAccount): CloudAccount =
        lock.withLock {
            val vault = credentials.load()
            val old = replacing?.let { id -> vault.accounts.firstOrNull { it.id == id } }
            val id = old?.id ?: random.nextBytes(16).toHex()
            val made = make(id, old?.createdAtEpochSeconds ?: now())
            val stillLive = if (replaced == Attempt.NO_VERDICT) old?.let { PendingRevocation.of(it) } else null
            credentials.save(Vault(vault.version, vault.accounts.filter { it.id != id } + made, vault.pendingRevocations.plusOnce(stillLive)))
            val outcome = if (typed) (if (old != null && !old.sameTypedCredential(made)) Revocation.NOT_AVAILABLE else null) else replaced?.result
            made.view().let { CloudAccount(it.id, it.service, it.createdAtEpochSeconds, it.needsSignIn, outcome, it.storageAccount) }
        }

    // ── What the adapters take ─────────────────────────────────────────────────────────────────────────────────────

    /** The bearer token of a Google or Microsoft account for `GcsObjectStore`, `AzureBlobObjectStore`, `OneDriveObjectStore` or `GoogleDriveObjectStore`; refreshed when it is close to expiry. */
    fun accessToken(accountId: String): AccessToken = AccessToken { freshAccessToken(accountId) }

    private suspend fun freshAccessToken(accountId: String): String = lock.withLock {
        val vault = credentials.load()
        val acc = vault.accounts.firstOrNull { it.id == accountId } ?: throw CloudAuthException(CloudAuthProblem.UNKNOWN_ACCOUNT, "no such account")
        if (acc.service.family == AccountFamily.APPLE || acc.service.family == AccountFamily.AWS || acc.service.family == AccountFamily.WEBDAV || acc.service.family == AccountFamily.AZURE_SAS) {
            throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "${acc.service.name} has no OAuth access token")
        }
        if (acc.mustSignIn) throw CloudAuthException(CloudAuthProblem.SIGN_IN_REQUIRED, "the person must sign in again")
        val cached = acc.accessToken
        if (cached != null && acc.accessTokenExpiresAt - expirySkewSeconds > now()) return@withLock cached
        val refresh = acc.refreshToken ?: throw CloudAuthException(CloudAuthProblem.SIGN_IN_REQUIRED, "no refresh token is stored")
        val e = endpoints(acc.service)
        val reply = try {
            tokenReply(
                postForm(
                    e.token,
                    listOfNotNull(
                        "client_id" to e.clientId,
                        "grant_type" to "refresh_token",
                        "refresh_token" to refresh,
                        e.clientSecret?.let { "client_secret" to it },
                        if (acc.service.family == AccountFamily.MICROSOFT) "scope" to scopeOf(acc.service, acc.azureStorageAccount) else null,
                    ),
                ),
                refreshing = true,
            )
        } catch (x: CloudAuthException) {
            if (x.problem == CloudAuthProblem.SIGN_IN_REQUIRED) {
                credentials.save(vault.withAccounts(vault.accounts.map { if (it.id == accountId) it.copyWith(needsSignIn = true) else it }))
            }
            throw x
        }
        val access = reply["access_token"]!!.jsonPrimitive.content
        val expires = now() + (reply["expires_in"]?.jsonPrimitive?.longOrNull ?: 0L)
        // Microsoft returns a new refresh token with each refresh and says to replace the old one; Google usually returns none.
        val newRefresh = reply["refresh_token"]?.jsonPrimitive?.contentOrNull ?: refresh
        credentials.save(
            vault.withAccounts(vault.accounts.map { if (it.id == accountId) it.copyWith(accessToken = access, accessTokenExpiresAt = expires, refreshToken = newRefresh) else it }),
        )
        access
    }

    /** The keys of an AWS account for `S3ObjectStore`. Temporary keys past their expiry need [addAwsKeys] again. */
    fun awsCredentials(accountId: String): AwsCredentialsProvider = AwsCredentialsProvider {
        lock.withLock {
            val acc = credentials.load().accounts.firstOrNull { it.id == accountId } ?: throw CloudAuthException(CloudAuthProblem.UNKNOWN_ACCOUNT, "no such account")
            if (acc.service != CloudService.AWS_S3) throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "${acc.service.name} has no AWS keys")
            if (acc.awsExpiresAt != 0L && acc.awsExpiresAt <= now()) throw CloudAuthException(CloudAuthProblem.SIGN_IN_REQUIRED, "the temporary AWS keys have expired")
            AwsCredentials(acc.awsAccessKeyId!!, acc.awsSecretAccessKey!!, acc.awsSessionToken)
        }
    }

    /** The container's API token and the person's web token for `CloudKitObjectStore`. Pair it with [cloudKitTokenSink]. */
    fun cloudKitCredentials(accountId: String): CloudKitCredentials = CloudKitCredentials {
        val c = cloudKitConfig ?: throw CloudAuthException(CloudAuthProblem.NOT_CONFIGURED, NO_CLOUDKIT)
        lock.withLock {
            val acc = credentials.load().accounts.firstOrNull { it.id == accountId } ?: throw CloudAuthException(CloudAuthProblem.UNKNOWN_ACCOUNT, "no such account")
            if (acc.service != CloudService.ICLOUD_CLOUDKIT) throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "${acc.service.name} is not a CloudKit account")
            if (acc.needsSignIn) throw CloudAuthException(CloudAuthProblem.SIGN_IN_REQUIRED, "the person must sign in again")
            c.apiToken to acc.webAuthToken
        }
    }

    /** What to pass as `CloudKitObjectStore`'s `onWebAuthToken`: keeps the replacement token CloudKit hands back, since each serves one round trip. */
    fun cloudKitTokenSink(accountId: String): suspend (String) -> Unit = { token ->
        lock.withLock {
            val vault = credentials.load()
            if (vault.accounts.any { it.id == accountId }) {
                credentials.save(vault.withAccounts(vault.accounts.map { if (it.id == accountId) it.copyWith(webAuthToken = token) else it }))
            }
        }
    }

    /** Record that the provider refused the credential, for a failure only the adapter sees (CloudKit's 421, a 401 from a store). */
    suspend fun markNeedsSignIn(accountId: String) {
        lock.withLock {
            val vault = credentials.load()
            credentials.save(vault.withAccounts(vault.accounts.map { if (it.id == accountId) it.copyWith(needsSignIn = true) else it }))
        }
    }

    // ── Sign-out ───────────────────────────────────────────────────────────────────────────────────────────────────

    /**
     * Forget the account and its credential here, then ask the provider to revoke the grant where it has a call for it (Google and Dropbox do; the
     * result says so). The local credential is deleted whatever the provider answers. What the revocation needs is kept as a [PendingRevocation] in
     * the same save that removes the account and dropped once the provider has answered for it, so a call that got no answer is asked again
     * ([retryPendingRevocations]). The grants other sign-outs left pending are asked about after this one's own call.
     */
    suspend fun signOut(accountId: String): Revocation = revocations.withLock {
        val (removed, pending) = lock.withLock {
            val vault = credentials.load()
            val acc = vault.accounts.firstOrNull { it.id == accountId } ?: throw CloudAuthException(CloudAuthProblem.UNKNOWN_ACCOUNT, "no such account")
            val p = PendingRevocation.of(acc)
            credentials.save(Vault(vault.version, vault.accounts.filter { it.id != accountId }, vault.pendingRevocations.plusOnce(p)))
            acc to p
        }
        val attempt = pending?.let { p -> revoke(p).also { settle(p, it) } } ?: Attempt.NOT_AVAILABLE
        retryPending(googleGrantEnding = removed.service.family == AccountFamily.GOOGLE, skip = pending)
        attempt.result
    }

    /**
     * Forget **every** account and credential here, then ask each provider to end its grant: what an erase of this install calls (SWR-MG-17), so
     * that a refresh token is not left working at a provider after the device that held it was wiped. The credentials are deleted first and
     * whatever the providers answer; the result is one entry per account that was held, then one per grant an earlier sign-out left pending (each
     * asked once more here, whatever its service), for the host to tell the person what may remain. **Nothing is kept to ask again**: the erase
     * removes every key on the install (`SWR-MG-17` (a)), and a credential kept past it would outlive the erase it was asked to survive.
     * Credentials that cannot be read ([CloudAuthProblem.STORE_UNREADABLE]) are not deleted here and the call throws: nothing in them can be sent.
     */
    suspend fun signOutAll(): List<Pair<CloudService, Revocation>> = revocations.withLock {
        val held = lock.withLock {
            val vault = credentials.load()
            credentials.clear()
            vault
        }
        held.accounts.map { acc -> acc.service to (PendingRevocation.of(acc)?.let { revoke(it).result } ?: Revocation.NOT_AVAILABLE) } +
            held.pendingRevocations.map { it.service to revoke(it).result }
    }

    /**
     * Ask again about every grant a sign-out, or a sign-in in place of an account, left pending (`SWR-MG-30` (d)): what the host calls at launch, when
     * the person unlocks, and when the cloud accounts screen opens. It never throws, and it sends nothing when none is pending or when the stored
     * accounts cannot be read now (the presence lock is closed, or the document cannot be read). One pass runs at a time and a second waits for it.
     * A kept Google revocation is not asked about while this install holds a live Google grant (the class says why).
     */
    suspend fun retryPendingRevocations() {
        revocations.withLock { retryPending(googleGrantEnding = false) }
    }

    /** One pass over the pending grants that may be asked about now ([mayAsk]), [skip] apart. Called with [revocations] held. */
    private suspend fun retryPending(googleGrantEnding: Boolean, skip: PendingRevocation? = null) {
        val due = try {
            lock.withLock { credentials.load().let { vault -> vault.pendingRevocations.filter { it != skip && mayAsk(it, vault, googleGrantEnding) } } }
        } catch (e: CloudAuthException) {
            return // the stored accounts cannot be read now: nothing is sent, and what is kept stays for a later pass
        }
        for (p in due) settle(p, revoke(p))
    }

    /**
     * Whether [p] may be asked about now. A Dropbox revocation ends the token it is made with and that token's refresh token, and nothing else
     * (`auth.stone`), so it may always be asked. A Google one "removes all OAuth 2.0 scopes previously granted to a project" (Google's installed-app
     * page), which may include a grant this install holds now for the same Google account, so it is asked only while this install holds no live
     * Google grant, or when the call is itself ending one ([googleGrantEnding]: a sign-out of a Google account, or a sign-in in its place).
     */
    private fun mayAsk(p: PendingRevocation, vault: Vault, googleGrantEnding: Boolean): Boolean = when (p.service.family) {
        AccountFamily.GOOGLE -> googleGrantEnding || vault.accounts.none { it.service.family == AccountFamily.GOOGLE && !it.needsSignIn }
        else -> true
    }

    /** Drop [p] once its provider has answered for it; on [Attempt.NO_VERDICT] it stays. A store that cannot be read now keeps it for a later pass. */
    private suspend fun settle(p: PendingRevocation, attempt: Attempt) {
        if (attempt == Attempt.NO_VERDICT) return
        try {
            lock.withLock {
                val vault = credentials.load()
                if (p in vault.pendingRevocations) credentials.save(vault.withPending(vault.pendingRevocations.filter { it != p }))
            }
        } catch (e: CloudAuthException) {
            // Locked or unreadable since the call: the record stays, and the next pass gets a refusal for the ended token, which drops it.
        }
    }

    /** This list with [p] at its end, unless [p] is null or already in it: one record per grant. */
    private fun List<PendingRevocation>.plusOnce(p: PendingRevocation?): List<PendingRevocation> = if (p == null || p in this) this else this + p

    /** What one revocation came to, and so whether its record is dropped or kept ([NO_VERDICT]). [result] is what a caller is told. */
    private enum class Attempt(val result: Revocation) {
        REVOKED(Revocation.REVOKED),

        /** The provider has no call for it ([revoke] says which). */
        NOT_AVAILABLE(Revocation.NOT_AVAILABLE),

        /** The provider answered and did not take the token (a 4xx other than 408 and 429, or a refresh it refused): asked again, it answers the same. */
        REFUSED(Revocation.FAILED),

        /** No answer, or one another try could change (408, 429, a 5xx, anything else that is not 200): the record is kept and asked about again. */
        NO_VERDICT(Revocation.FAILED),
    }

    /**
     * Ask the provider to end the grant [p] describes, from the record alone: nothing is read from or written to the store, so it works for an account
     * that has just been removed. It never throws.
     */
    private suspend fun revoke(p: PendingRevocation): Attempt = try {
        when (p.service.family) {
            AccountFamily.DROPBOX -> {
                // `auth/token/revoke` takes no argument: "Disables the access token used to authenticate the call" and its refresh token (Dropbox API
                // spec, auth.stone). So a current access token is needed: the kept one, or one refreshed for this call and not stored.
                val cached = p.accessToken?.takeIf { p.accessTokenExpiresAt - expirySkewSeconds > now() }
                val token = cached ?: p.refreshToken?.let { refresh ->
                    val e = endpoints(p.service)
                    tokenReply(postForm(e.token, listOf("client_id" to e.clientId, "grant_type" to "refresh_token", "refresh_token" to refresh)), refreshing = true)["access_token"]!!.jsonPrimitive.content
                }
                // No current access token and no refresh token to get one: there is nothing to send, now or later.
                if (token == null) Attempt.REFUSED
                else verdict(transport.post(HttpRequest(DROPBOX_REVOKE, mapOf("Authorization" to "Bearer $token"), ByteArray(0), "POST", timeoutSeconds)))
            }
            AccountFamily.GOOGLE -> {
                val token = p.refreshToken ?: p.accessToken
                val revokeUrl = endpoints(p.service).revoke
                if (token == null || revokeUrl == null) Attempt.NOT_AVAILABLE else verdict(transport.post(formRequest(revokeUrl, listOf("token" to token))))
            }
            // Microsoft's identity platform pages (read 2026-11-18) document no call by which a public client ends a refresh token; Apple's name none
            // for a web authentication token; a key, login or signature the person typed is theirs to rotate at the service.
            else -> Attempt.NOT_AVAILABLE
        }
    } catch (e: CloudAuthException) {
        // The refresh for Dropbox's call: refused means the refresh token, and so the grant, has ended; no answer, or no registration, may change.
        val refused = e.problem == CloudAuthProblem.SIGN_IN_REQUIRED || e.problem == CloudAuthProblem.DENIED ||
            (e.problem == CloudAuthProblem.PROVIDER && refusesTheToken(e.status))
        if (refused) Attempt.REFUSED else Attempt.NO_VERDICT
    } catch (e: CloudStoreException) {
        Attempt.NO_VERDICT
    }

    /** A provider's answer to a revocation call: 200 confirms it, a refusal of the token is final, and anything else, or no answer, may change. */
    private fun verdict(r: HttpResponse?): Attempt = when {
        r == null -> Attempt.NO_VERDICT
        r.status == 200 -> Attempt.REVOKED
        refusesTheToken(r.status) -> Attempt.REFUSED
        else -> Attempt.NO_VERDICT
    }

    /**
     * A 4xx other than 408 (Request Timeout, RFC 9110 section 15.5.9) and 429 (Too Many Requests, RFC 6585 section 4): the request, and so the token,
     * was refused, and the same request gets the same answer. The two are the client errors a later try can change, as `REQ-SW03-19` (b) reads them.
     */
    private fun refusesTheToken(status: Int?): Boolean = status != null && status in 400..499 && status != 408 && status != 429

    // ── Wire ───────────────────────────────────────────────────────────────────────────────────────────────────────

    private fun form(vararg params: Pair<String, String>): String = form(params.toList())

    private fun form(params: List<Pair<String, String>>): String = params.joinToString("&") { "${percentEncode(it.first)}=${percentEncode(it.second)}" }

    private fun formRequest(url: String, params: List<Pair<String, String>>): HttpRequest = HttpRequest(
        url,
        mapOf("Content-Type" to "application/x-www-form-urlencoded", "Accept" to "application/json"),
        form(params).encodeToByteArray(), "POST", timeoutSeconds,
    )

    private suspend fun postForm(url: String, params: List<Pair<String, String>>): HttpResponse =
        transport.post(formRequest(url, params)) ?: throw CloudAuthException(CloudAuthProblem.NETWORK, "no answer from the provider")

    private fun parseObject(r: HttpResponse): JsonObject? = try {
        json.parseToJsonElement(r.body.decodeToString()).jsonObject
    } catch (e: Exception) {
        null
    }

    private fun tokenReply(r: HttpResponse, refreshing: Boolean): JsonObject {
        val obj = parseObject(r)
        val hasAccess = obj?.get("access_token")?.jsonPrimitive?.contentOrNull != null
        if (r.status == 200 && obj != null && hasAccess) return obj
        val err = obj?.get("error")?.jsonPrimitive?.contentOrNull
        throw when {
            err == "access_denied" -> CloudAuthException(CloudAuthProblem.DENIED, "the provider refused: $err")
            refreshing && err in SIGN_IN_ERRORS -> CloudAuthException(CloudAuthProblem.SIGN_IN_REQUIRED, "the provider no longer accepts the credential: $err")
            r.status >= 500 || r.status == 429 -> CloudAuthException(CloudAuthProblem.NETWORK, "the provider answered ${r.status}", r.status)
            else -> CloudAuthException(CloudAuthProblem.PROVIDER, "the token endpoint answered ${r.status}${err?.let { ": $it" } ?: ""}", r.status)
        }
    }

    companion object {
        private const val DROPBOX_REVOKE = "https://api.dropboxapi.com/2/auth/token/revoke"
        private const val CK_TOKEN = "ckWebAuthToken"
        private const val NO_CLOUDKIT = "no CloudKit container is configured with an https address"

        /**
         * The scope an Azure Blob sign-in asks for: Azure Storage's delegated permission `user_impersonation` on **one storage account's own
         * resource**, and a refresh token (`SWR-MG-30` (j), `OI-PRIV-15` (vii)). Microsoft's *Authorize access to blobs using Microsoft Entra
         * ID* (2026-05-09, read 2026-12-11) lists that resource, `https://<account-name>.blob.core.windows.net`, beside
         * `https://storage.azure.com/`, and says a token for it is acquired "for authorizing requests to the specified account and service
         * only", where the latter's are for "any storage account". *Scopes and permissions* (2026-12-05, read 2026-12-11) builds a scope by
         * "appending the permission value to the resource's identifier", and a `/.default` scope cannot be mixed with a named one. **No
         * Microsoft page read shows this exact string, and it has not been tried against Azure.**
         *
         * It narrows the tokens the app is given, not the refresh token kept: Microsoft's *Refresh tokens* page (2026-12-10, read 2026-12-11)
         * says they "aren't tied to a resource or tenant", so the one kept here could be redeemed for any storage account. This code never
         * asks for another.
         */
        internal fun azureScope(storageAccount: String): String = "https://$storageAccount.blob.core.windows.net/user_impersonation offline_access"

        /** OAuth errors on a refresh that mean the person must sign in again (RFC 6749 `invalid_grant`; Microsoft's `interaction_required` and kin). */
        private val SIGN_IN_ERRORS = setOf("invalid_grant", "interaction_required", "consent_required", "login_required")

        /** True when [e] says the credential is no longer accepted: this library's own sign-in-required, or an adapter's 401 or CloudKit's 421. */
        fun needsSignIn(e: Throwable): Boolean =
            (e is CloudAuthException && e.problem == CloudAuthProblem.SIGN_IN_REQUIRED) || (e is CloudStoreException && (e.status == 401 || e.status == 421))

        /** The query parameters of a redirect (or its fragment when it has no query), percent-decoded. */
        internal fun queryParams(url: String, plusIsSpace: Boolean): Map<String, String> {
            val noFragment = url.substringBefore('#')
            val raw = if ('?' in noFragment) noFragment.substringAfter('?') else if ('#' in url) url.substringAfter('#') else ""
            return raw.split('&').filter { it.isNotEmpty() }.associate {
                val k = it.substringBefore('=')
                val v = it.substringAfter('=', "")
                fun d(s: String) = percentDecode(if (plusIsSpace) s.replace('+', ' ') else s)
                d(k) to d(v)
            }
        }
    }
}
