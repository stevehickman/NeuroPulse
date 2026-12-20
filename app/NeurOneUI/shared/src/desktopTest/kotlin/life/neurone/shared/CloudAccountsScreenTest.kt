package life.neurone.shared

import androidx.compose.runtime.Composable
import androidx.compose.ui.test.ExperimentalTestApi
import androidx.compose.ui.semantics.SemanticsProperties
import androidx.compose.ui.test.SemanticsMatcher
import androidx.compose.ui.test.assertIsEnabled
import androidx.compose.ui.test.assertIsNotEnabled
import androidx.compose.ui.test.hasSetTextAction
import androidx.compose.ui.test.onAllNodesWithTag
import androidx.compose.ui.test.onAllNodesWithText
import androidx.compose.ui.test.onNodeWithText
import androidx.compose.ui.test.performClick
import androidx.compose.ui.test.performScrollTo
import androidx.compose.ui.test.performTextClearance
import androidx.compose.ui.test.performTextInput
import androidx.compose.ui.test.runComposeUiTest
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import life.neurone.core.cloudauth.AuthorizationLauncher
import life.neurone.core.cloudauth.CloudAuthConfig
import life.neurone.core.cloudauth.OAuthClientConfig
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.net.HttpRequest
import life.neurone.core.net.HttpResponse
import life.neurone.core.net.HttpTransport
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.UnavailableBleCentral
import life.neurone.shared.resources.*
import life.neurone.shared.ui.CLOUD_BEFORE_REMOVAL_TAG
import life.neurone.shared.ui.CloudAccountsScreen
import life.neurone.shared.ui.SettingsScreen
import org.jetbrains.compose.resources.stringResource
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertTrue

/** The cloud accounts screen drives the model: what it offers follows the build's registrations, and a sign-in shows its outcome in words (SWR-MG-20). */
@OptIn(ExperimentalTestApi::class)
class CloudAccountsScreenTest {
    private var shown = 0
    private val opened = mutableListOf<String>()

    private fun app(config: CloudAuthConfig, withCloud: Boolean = true, phone: Boolean = false) = AppServices(
        platform = object : PlatformServices {
            override val keyValueStore = InMemoryKeyValueStore()
            override val bleCentral = UnavailableBleCentral()
            override val protocolSigner = Ed25519ProtocolSigner()
            override val analyticsBackend = NoOpAnalyticsBackend()
            override val secretKeyStore: life.neurone.core.common.SecretKeyStore? = life.neurone.core.common.InMemorySecretKeyStore() // a host that seals: the vault needs one (SWR-MG-19 (l))
            override val httpTransport: HttpTransport? = if (!withCloud) null else object : HttpTransport {
                override suspend fun post(request: HttpRequest) =
                    if ("revoke" in request.url) HttpResponse(200, emptyMap(), ByteArray(0))
                    else HttpResponse(200, emptyMap(), """{"access_token":"a","refresh_token":"r","expires_in":3600}""".encodeToByteArray())
            }
            override val authorizationLauncher: AuthorizationLauncher? = if (!withCloud) null else object : AuthorizationLauncher {
                override suspend fun authorize(authorizationUrl: String, redirectUri: String): String {
                    shown++
                    opened += authorizationUrl
                    return "$redirectUri?code=c&state=${Regex("[?&]state=([^&]+)").find(authorizationUrl)!!.groupValues[1]}"
                }
            }
            override val removalRunsNoCode = phone
            @Composable
            override fun rememberBleConnectAction(): () -> Unit = {}
        },
        scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined),
        cloudAuthConfig = config,
    )

    private fun androidx.compose.ui.test.ComposeUiTest.signInAndOut(phone: Boolean): Pair<Boolean, Boolean> {
        var signIn = ""
        var signOut = ""
        var signedInNotice = ""
        var signedOutNotice = ""
        setContent {
            signIn = stringResource(Res.string.cloud_button_sign_in)
            signOut = stringResource(Res.string.cloud_button_sign_out)
            signedInNotice = stringResource(Res.string.cloud_notice_signed_in, stringResource(Res.string.cloud_service_google_drive))
            signedOutNotice = stringResource(Res.string.cloud_notice_signed_out, stringResource(Res.string.cloud_service_google_drive))
            CloudAccountsScreen(app(CloudAuthConfig(google = OAuthClientConfig("g", "http://127.0.0.1:53682")), phone = phone), onDone = {})
        }
        waitForIdle()
        val notice = { onAllNodesWithTag(CLOUD_BEFORE_REMOVAL_TAG).fetchSemanticsNodes().isNotEmpty() }
        assertFalse(notice(), "no account kept: nothing to sign out of")
        onAllNodesWithText(signIn)[0].performClick()
        waitUntil(timeoutMillis = 10_000) { onAllNodesWithText(signedInNotice).fetchSemanticsNodes().isNotEmpty() }
        val whileSignedIn = notice()
        onNodeWithText(signOut).performClick()
        waitUntil(timeoutMillis = 10_000) { onAllNodesWithText(signedOutNotice).fetchSemanticsNodes().isNotEmpty() }
        return whileSignedIn to notice()
    }

    // @verifies SWR-MG-30#g
    @Test fun on_a_phone_a_kept_account_says_to_sign_out_before_removing_the_app() = runComposeUiTest {
        val (whileSignedIn, afterSignOut) = signInAndOut(phone = true)
        assertTrue(whileSignedIn, "removing a phone app revokes nothing, so the person is told to sign out first")
        assertFalse(afterSignOut, "signed out, there is no access left to warn about")
    }

    // @verifies SWR-MG-30#g
    @Test fun on_a_computer_no_removal_notice_is_shown() = runComposeUiTest {
        val (whileSignedIn, _) = signInAndOut(phone = false)
        assertFalse(whileSignedIn, "a computer offers its own erase, and its removal leaves the data folder")
    }

    // @verifies SWR-MG-20#a
    @Test fun a_provider_the_build_is_not_registered_for_says_so_and_offers_no_sign_in() = runComposeUiTest {
        var notConfigured = ""
        var signIn = ""
        setContent {
            notConfigured = stringResource(Res.string.cloud_status_not_configured)
            signIn = stringResource(Res.string.cloud_button_sign_in)
            CloudAccountsScreen(app(CloudAuthConfig(google = OAuthClientConfig("g", "http://127.0.0.1:53682"))), onDone = {})
        }
        waitForIdle()
        // Microsoft's two services, iCloud and Dropbox are not registered; Google's two are.
        assertEquals(4, onAllNodesWithText(notConfigured).fetchSemanticsNodes().size)
        assertEquals(2, onAllNodesWithText(signIn).fetchSemanticsNodes().size)
    }

    /** How many times each of the two whole-account notes is on the screen, for a build registered as [config]. */
    private fun androidx.compose.ui.test.ComposeUiTest.scopeNotes(config: CloudAuthConfig): Pair<Int, Int> {
        var storage = ""
        var azure = ""
        setContent {
            storage = stringResource(Res.string.cloud_scope_note_google_cloud_storage, stringResource(Res.string.cloud_service_aws_s3))
            azure = stringResource(Res.string.cloud_scope_note_azure_blob, stringResource(Res.string.cloud_service_azure_blob_sas))
            CloudAccountsScreen(app(config), onDone = {})
        }
        waitForIdle()
        return onAllNodesWithText(storage).fetchSemanticsNodes().size to onAllNodesWithText(azure).fetchSemanticsNodes().size
    }

    // @verifies SWR-MG-30#i
    @Test fun the_cloud_storage_card_says_its_sign_in_reaches_every_bucket_and_names_the_route_to_one() = runComposeUiTest {
        val (storage, azure) = scopeNotes(CloudAuthConfig(google = OAuthClientConfig("g", "http://127.0.0.1:53682")))
        assertEquals(1, storage, "before any sign-in, on the Google Cloud Storage card only (Google Drive's scope is its app folder)")
        assertEquals(0, azure, "Azure is not set up in this build, so there is nothing to sign in to and nothing to warn of")
    }

    // @verifies SWR-MG-30#i
    @Test fun the_azure_card_says_its_sign_in_reaches_the_named_storage_account_and_names_the_route_to_one_container() = runComposeUiTest {
        val config = CloudAuthConfig(microsoft = life.neurone.core.cloudauth.MicrosoftClientConfig("m", "app.test.oauth:/redirect"))
        val (storage, azure) = scopeNotes(config)
        assertEquals(1, azure, "on the Azure Blob Storage card only (OneDrive's scope is its app folder)")
        assertEquals(0, storage)
    }

    // @verifies SWR-MG-30#j
    @Test fun the_azure_card_asks_for_one_storage_account_before_the_browser_opens_and_shows_it_once_signed_in() = runComposeUiTest {
        var signIn = ""
        var signedIn = ""
        var named = ""
        setContent {
            signIn = stringResource(Res.string.cloud_button_sign_in)
            signedIn = stringResource(Res.string.cloud_notice_signed_in, stringResource(Res.string.cloud_service_azure_blob))
            named = stringResource(Res.string.cloud_azure_account_signed_in, "myaccount")
            CloudAccountsScreen(app(CloudAuthConfig(microsoft = life.neurone.core.cloudauth.MicrosoftClientConfig("m", "app.test.oauth:/redirect"))), onDone = {})
        }
        waitForIdle()
        assertEquals(2, onAllNodesWithText(signIn).fetchSemanticsNodes().size, "OneDrive, then Azure Blob Storage")
        onAllNodesWithText(signIn)[1].performScrollTo().performClick()
        waitForIdle()
        assertEquals(0, shown, "the card asks for the name first: no browser yet")
        val field = onAllNodes(hasSetTextAction())
        assertEquals(1, field.fetchSemanticsNodes().size, "one field, the storage account")
        assertEquals(2, onAllNodesWithText(signIn).fetchSemanticsNodes().size, "the form's Sign in takes the place of the card's")
        val formSignIn = onAllNodesWithText(signIn)[1]
        formSignIn.performScrollTo().assertIsNotEnabled()
        field[0].performScrollTo().performTextInput("MyAccount")
        formSignIn.performScrollTo().assertIsNotEnabled() // capitals are refused, not lowered
        field[0].performTextClearance()
        field[0].performTextInput("myaccount")
        formSignIn.performScrollTo().assertIsEnabled().performClick()
        waitUntil(timeoutMillis = 10_000) { onAllNodesWithText(signedIn).fetchSemanticsNodes().isNotEmpty() }
        assertEquals(1, shown)
        val scope = java.net.URLDecoder.decode(Regex("[?&]scope=([^&]+)").find(opened.single())!!.groupValues[1], Charsets.UTF_8)
        assertEquals("https://myaccount.blob.core.windows.net/user_impersonation offline_access", scope)
        onNodeWithText(named).performScrollTo().assertExists()
        assertTrue(onAllNodes(hasSetTextAction()).fetchSemanticsNodes().isEmpty(), "the form is gone")
    }

    // @verifies SWR-MG-20#b
    @Test fun signing_in_shows_the_outcome_and_then_offers_sign_out() = runComposeUiTest {
        var signIn = ""
        var signedInNotice = ""
        var signOut = ""
        var signedOutNotice = ""
        setContent {
            signIn = stringResource(Res.string.cloud_button_sign_in)
            signOut = stringResource(Res.string.cloud_button_sign_out)
            signedInNotice = stringResource(Res.string.cloud_notice_signed_in, stringResource(Res.string.cloud_service_google_drive))
            signedOutNotice = stringResource(Res.string.cloud_notice_signed_out, stringResource(Res.string.cloud_service_google_drive))
            CloudAccountsScreen(app(CloudAuthConfig(google = OAuthClientConfig("g", "http://127.0.0.1:53682"))), onDone = {})
        }
        waitForIdle()
        onAllNodesWithText(signIn)[0].performClick() // Google Drive is first
        waitUntil(timeoutMillis = 10_000) { onAllNodesWithText(signedInNotice).fetchSemanticsNodes().isNotEmpty() }
        assertEquals(1, shown)
        assertEquals(1, onAllNodesWithText(signOut).fetchSemanticsNodes().size)

        onNodeWithText(signOut).performClick()
        waitUntil(timeoutMillis = 10_000) { onAllNodesWithText(signedOutNotice).fetchSemanticsNodes().isNotEmpty() }
        assertEquals(2, onAllNodesWithText(signIn).fetchSemanticsNodes().size, "both Google services offer sign-in again")
    }

    // @verifies SWR-MG-20#d
    @Test fun aws_keys_are_typed_into_masked_fields_and_saving_needs_both() = runComposeUiTest {
        var addKeys = ""
        var save = ""
        var cancel = ""
        setContent {
            addKeys = stringResource(Res.string.cloud_button_add_keys)
            save = stringResource(Res.string.cloud_button_save_keys)
            cancel = stringResource(Res.string.common_cancel)
            CloudAccountsScreen(app(CloudAuthConfig()), onDone = {})
        }
        waitForIdle()
        onNodeWithText(addKeys).performScrollTo().performClick() // the AWS card is below the test window
        val fields = onAllNodes(hasSetTextAction())
        assertEquals(3, fields.fetchSemanticsNodes().size, "access key id, secret key, session token")
        val masked = onAllNodes(SemanticsMatcher.keyIsDefined(SemanticsProperties.Password))
        assertEquals(2, masked.fetchSemanticsNodes().size, "the secret and the session token are masked; the key id is not")

        onNodeWithText(save).assertIsNotEnabled()
        fields[0].performScrollTo().performTextInput("AKIAEXAMPLE")
        onNodeWithText(save).assertIsNotEnabled()
        fields[1].performScrollTo().performTextInput("wJalrXUtnFEMI")
        onNodeWithText(save).assertIsEnabled()

        // The AWS card is the last on the screen, so its buttons are below the test window until scrolled to; a click there hits nothing.
        onNodeWithText(cancel).performScrollTo().performClick()
        assertTrue(onAllNodes(hasSetTextAction()).fetchSemanticsNodes().isEmpty(), "cancelling drops the form, and with it what was typed")
    }

    // @verifies SWR-MG-20#d
    @Test fun saving_aws_keys_shows_the_outcome_and_the_form_with_what_was_typed_goes_away() = runComposeUiTest {
        var addKeys = ""
        var save = ""
        var saved = ""
        setContent {
            addKeys = stringResource(Res.string.cloud_button_add_keys)
            save = stringResource(Res.string.cloud_button_save_keys)
            saved = stringResource(Res.string.cloud_notice_keys_saved, stringResource(Res.string.cloud_service_aws_s3))
            CloudAccountsScreen(app(CloudAuthConfig()), onDone = {})
        }
        waitForIdle()
        onNodeWithText(addKeys).performScrollTo().performClick() // the AWS card is below the test window
        val fields = onAllNodes(hasSetTextAction())
        fields[0].performScrollTo().performTextInput("AKIAEXAMPLE")
        fields[1].performScrollTo().performTextInput("wJalrXUtnFEMI")
        onNodeWithText(save).performScrollTo().performClick()
        waitUntil(timeoutMillis = 10_000) { onAllNodesWithText(saved).fetchSemanticsNodes().isNotEmpty() }
        assertTrue(onAllNodes(hasSetTextAction()).fetchSemanticsNodes().isEmpty(), "the fields are gone, and with them what was typed")
    }

    // @verifies SWR-MG-24#e
    @Test fun a_webdav_login_is_typed_into_a_form_with_a_masked_password_and_saving_needs_all_three() = runComposeUiTest {
        var addLogin = ""
        var save = ""
        var saved = ""
        setContent {
            addLogin = stringResource(Res.string.cloud_button_add_login)
            save = stringResource(Res.string.cloud_button_save_login)
            saved = stringResource(Res.string.cloud_notice_login_saved, stringResource(Res.string.cloud_service_webdav))
            CloudAccountsScreen(app(CloudAuthConfig()), onDone = {})
        }
        waitForIdle()
        onNodeWithText(addLogin).performScrollTo().performClick()
        val fields = onAllNodes(hasSetTextAction())
        assertEquals(3, fields.fetchSemanticsNodes().size, "address, user name, password")
        assertEquals(1, onAllNodes(SemanticsMatcher.keyIsDefined(SemanticsProperties.Password)).fetchSemanticsNodes().size, "only the password is masked")

        onNodeWithText(save).performScrollTo().assertIsNotEnabled()
        fields[0].performScrollTo().performTextInput("https://nas.example/dav")
        fields[1].performScrollTo().performTextInput("alice")
        onNodeWithText(save).performScrollTo().assertIsNotEnabled()
        fields[2].performScrollTo().performTextInput("pw")
        onNodeWithText(save).performScrollTo().assertIsEnabled().performClick()
        waitUntil(timeoutMillis = 10_000) { onAllNodesWithText(saved).fetchSemanticsNodes().isNotEmpty() }
        assertTrue(onAllNodes(hasSetTextAction()).fetchSemanticsNodes().isEmpty(), "the fields are gone, and with them what was typed")
    }

    // @verifies SWR-MG-26#e
    @Test fun an_azure_signature_is_pasted_into_one_masked_field_and_saving_needs_text() = runComposeUiTest {
        var addSas = ""
        var save = ""
        var saved = ""
        setContent {
            addSas = stringResource(Res.string.cloud_button_add_sas)
            save = stringResource(Res.string.cloud_button_save_sas)
            saved = stringResource(Res.string.cloud_notice_sas_saved, stringResource(Res.string.cloud_service_azure_blob_sas))
            CloudAccountsScreen(app(CloudAuthConfig()), onDone = {})
        }
        waitForIdle()
        onNodeWithText(addSas).performScrollTo().performClick()
        val fields = onAllNodes(hasSetTextAction())
        assertEquals(1, fields.fetchSemanticsNodes().size, "one field")
        assertEquals(1, onAllNodes(SemanticsMatcher.keyIsDefined(SemanticsProperties.Password)).fetchSemanticsNodes().size, "and it is masked")
        onNodeWithText(save).performScrollTo().assertIsNotEnabled()
        fields[0].performScrollTo().performTextInput("sv=2024-11-04&spr=https&se=2099-01-01&sr=c&sp=rcwdl&sig=abc")
        onNodeWithText(save).performScrollTo().assertIsEnabled().performClick()
        waitUntil(timeoutMillis = 10_000) { onAllNodesWithText(saved).fetchSemanticsNodes().isNotEmpty() }
        assertTrue(onAllNodes(hasSetTextAction()).fetchSemanticsNodes().isEmpty(), "the field is gone, and with it what was pasted")
    }

    // @verifies SWR-MG-20#f
    @Test fun settings_offers_the_cloud_accounts_only_on_a_host_that_has_a_cloud_sign_in() = runComposeUiTest {
        var button = ""
        var back = ""
        var unavailable = ""
        setContent {
            button = stringResource(Res.string.cloud_accounts_button)
            back = stringResource(Res.string.common_back)
            unavailable = stringResource(Res.string.cloud_accounts_unavailable)
            SettingsScreen(app(CloudAuthConfig(), withCloud = false))
        }
        onNodeWithText(button).assertDoesNotExist()
    }

    // @verifies SWR-MG-20#f
    @Test fun settings_opens_the_cloud_accounts_where_the_host_has_a_cloud_sign_in() = runComposeUiTest {
        var button = ""
        var back = ""
        setContent {
            button = stringResource(Res.string.cloud_accounts_button)
            back = stringResource(Res.string.common_back)
            SettingsScreen(app(CloudAuthConfig()))
        }
        onNodeWithText(button).performScrollTo().performClick()
        onNodeWithText(back).assertExists() // the accounts screen has replaced Settings
        onNodeWithText(button).assertDoesNotExist()
    }
}
