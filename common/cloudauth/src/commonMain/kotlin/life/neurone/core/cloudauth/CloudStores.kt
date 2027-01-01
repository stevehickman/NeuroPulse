package life.neurone.core.cloudauth

import kotlinx.datetime.Instant
import life.neurone.core.cloud.AzureBlobObjectStore
import life.neurone.core.cloud.CloudKitObjectStore
import life.neurone.core.cloud.DropboxObjectStore
import life.neurone.core.cloud.GcsObjectStore
import life.neurone.core.cloud.GoogleDriveObjectStore
import life.neurone.core.cloud.NppsAwsSigV4
import life.neurone.core.cloud.OneDriveObjectStore
import life.neurone.core.cloud.S3ObjectStore
import life.neurone.core.cloud.WebDavObjectStore
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.migration.RouteDescriptor
import life.neurone.core.net.HttpTransport
import life.neurone.core.platform.epochSeconds

/**
 * The object store a signed-in account keeps a backup in (SWR-MG-21): the service's adapter in `:cloudstore`, given the account's credential.
 * The credential is [CloudAuth]'s lazy one, so **every call asks for a token and gets a fresh one**: a store built when the person opens a
 * screen is still good an hour later, and a refused sign-in comes back as a 401 the flow reports as "route unavailable" ([CloudAuth.needsSignIn]).
 *
 * **Which services.** All eight. Google Drive, OneDrive, iCloud, Dropbox and WebDAV (whose address, name and password are typed on the accounts screen) need nothing more when a backup place is chosen. Amazon S3, Google Cloud Storage and Azure Blob
 * also need a place the person names ([BackupTarget]: bucket and region, bucket, or a container, with the storage account too for an access
 * signature; an Azure sign-in names its own storage account, `SWR-MG-30` (j)), which [targetFields] lists
 * and [target] checks. The names go into a host name or a path, so a value that is not a plain bucket, region, account or container name is refused
 * here, before it can reach a URL.
 *
 * **What a route promises: no exclusive create** ([routeFor]), for every service. A migration relies on one (`SWR-MG-07`), and no
 * provider's has been checked against a real account (`SWR-MG-11` (contract) has no test), so the core withholds a cloud route from a
 * migration and offers it for the health-data backup only. Google Drive could not promise one in any case (its adapter's create always throws).
 */
object CloudStores {
    // PROVISIONAL (UC-115): no measurement of a bundle's size or of a mobile uplink; the adapters leave the figure to the host.
    /** How long one call to a cloud service may take, in seconds. */
    const val CALL_TIMEOUT_SECONDS: Int = 120

    /** What a service needs the person to name, in the order the form asks. Empty for a service that needs nothing beyond the sign-in. */
    fun targetFields(service: CloudService): List<TargetField> = when (service) {
        CloudService.AWS_S3 -> listOf(TargetField.BUCKET, TargetField.REGION, TargetField.ENDPOINT)
        CloudService.GOOGLE_CLOUD_STORAGE -> listOf(TargetField.GCS_BUCKET)
        // An Azure sign-in names its storage account itself (SWR-MG-30 (j)): its form asks for the container only.
        CloudService.AZURE_BLOB -> listOf(TargetField.CONTAINER)
        CloudService.AZURE_BLOB_SAS -> listOf(TargetField.STORAGE_ACCOUNT, TargetField.CONTAINER)
        else -> emptyList()
    }

    /**
     * The target for [service] from what the person typed, or null when a field is missing or is not a plain name. The patterns are the providers'
     * naming rules as this code knows them (S3 buckets: 3 to 63 of lowercase letters, digits, dots and hyphens; Google Cloud Storage buckets: 3 to 222
     * with underscores too; Azure storage accounts: 3 to 24 lowercase letters and digits; Azure containers: 3 to 63 of lowercase letters, digits and
     * single hyphens), kept stricter than the provider where it is cheaper to refuse than to explain. Only the storage account rule was re-read
     * against the provider's page (*Storage account overview*, read 2026-12-11: 3 to 24 characters, digits and lowercase letters only); the rest
     * were not, and the provider is what refuses a name that matches and does not exist.
     */
    fun target(service: CloudService, values: Map<TargetField, String>): BackupTarget? {
        val fields = targetFields(service)
        val clean = LinkedHashMap<TargetField, String>()
        for (f in fields) {
            val v = (values[f] ?: "").trim()
            if (v.isEmpty()) {
                if (f.optional) continue
                return null
            }
            if (!f.accepts(v)) return null
            clean[f] = v
        }
        return BackupTarget(clean)
    }

    /** What a cloud route promises the core: nothing about an exclusive create, so it carries a backup and never a migration. */
    fun routeFor(service: CloudService): RouteDescriptor =
        ObjectStoreRoute("cloud-" + service.name.lowercase().replace('_', '-'), atomicClaim = false)

    /**
     * The store for [account], over [transport]. Throws [CloudAuthException] (NOT_CONFIGURED) for iCloud when the build has no container,
     * (INVALID_INPUT) for a service that needs a [target] when [target] does not hold what [targetFields] lists, and (SIGN_IN_REQUIRED) for an
     * Azure Blob sign-in that names no storage account.
     */
    fun storeFor(auth: CloudAuth, transport: HttpTransport, account: CloudAccount, target: BackupTarget? = null): ObjectStore {
        fun need(f: TargetField): String = target?.values?.get(f)?.takeIf { f.accepts(it) }
            ?: throw CloudAuthException(CloudAuthProblem.INVALID_INPUT, "${account.service} needs a valid ${f.name.lowercase()}")
        return when (account.service) {
            CloudService.GOOGLE_DRIVE -> GoogleDriveObjectStore(transport, auth.accessToken(account.id), CALL_TIMEOUT_SECONDS)
            CloudService.ONEDRIVE -> OneDriveObjectStore(transport, auth.accessToken(account.id), CALL_TIMEOUT_SECONDS)
            CloudService.ICLOUD_CLOUDKIT -> {
                val c = auth.cloudKitConfig ?: throw CloudAuthException(CloudAuthProblem.NOT_CONFIGURED, "no CloudKit container is configured with an https address")
                CloudKitObjectStore(
                    transport, c.container, auth.cloudKitCredentials(account.id), CALL_TIMEOUT_SECONDS,
                    environment = c.environment, baseUrl = c.baseUrl, onWebAuthToken = auth.cloudKitTokenSink(account.id),
                )
            }
            CloudService.DROPBOX -> DropboxObjectStore(transport, auth.accessToken(account.id), CALL_TIMEOUT_SECONDS)
            CloudService.AZURE_BLOB_SAS ->
                AzureBlobObjectStore(transport, need(TargetField.STORAGE_ACCOUNT), need(TargetField.CONTAINER), null, CALL_TIMEOUT_SECONDS, sas = auth.azureSas(account.id))
            CloudService.WEBDAV -> WebDavObjectStore(transport, auth.webDavLogin(account.id), CALL_TIMEOUT_SECONDS)
            CloudService.GOOGLE_CLOUD_STORAGE ->
                GcsObjectStore(transport, need(TargetField.GCS_BUCKET), auth.accessToken(account.id), CALL_TIMEOUT_SECONDS)
            CloudService.AZURE_BLOB -> {
                // The account the sign-in asked Azure for, and no other: a token for one account's resource is for that account only.
                val storage = account.storageAccount?.takeIf { TargetField.STORAGE_ACCOUNT.accepts(it) }
                    ?: throw CloudAuthException(CloudAuthProblem.SIGN_IN_REQUIRED, "the Azure Blob sign-in names no storage account")
                AzureBlobObjectStore(transport, storage, need(TargetField.CONTAINER), auth.accessToken(account.id), CALL_TIMEOUT_SECONDS)
            }
            CloudService.AWS_S3 -> {
                val bucket = need(TargetField.BUCKET)
                val endpoint = target?.values?.get(TargetField.ENDPOINT)?.let { need(TargetField.ENDPOINT) }
                S3ObjectStore(
                    transport, bucket, need(TargetField.REGION), auth.awsCredentials(account.id), NppsAwsSigV4(),
                    { NppsAwsSigV4.amzDate(Instant.fromEpochSeconds(epochSeconds())) }, CALL_TIMEOUT_SECONDS,
                    pathStyle = '.' in bucket, // a dotted bucket name does not match the virtual-hosted TLS name
                    endpointHost = endpoint, // an S3-compatible store: addressed by path, at the host the person named
                    createCondition = if (endpoint == S3ObjectStore.GOOGLE_HOST) S3ObjectStore.GOOGLE_CREATE_CONDITION else S3ObjectStore.S3_CREATE_CONDITION,
                )
            }
        }
    }
}

/** What the person names for a service that keeps a backup in a bucket or container. */
enum class TargetField(private val pattern: Regex, val optional: Boolean = false) {
    /** An Amazon S3 bucket. */
    BUCKET(Regex("[a-z0-9][a-z0-9.-]{1,61}[a-z0-9]")),

    /** A Google Cloud Storage bucket, which may be longer and may hold an underscore. */
    GCS_BUCKET(Regex("[a-z0-9][a-z0-9._-]{1,220}[a-z0-9]")),
    /** An S3 region, or the name an S3-compatible store gives its one region (`auto`). */
    REGION(Regex("[a-z][a-z0-9-]{1,30}[a-z0-9]")),

    /** The host of an S3-compatible store (`<host>` or `<host>:<port>`), reached over HTTPS. Empty means Amazon S3. No scheme, user, path or query. */
    ENDPOINT(Regex("[a-z0-9]([a-z0-9-]*[a-z0-9])?(\\.[a-z0-9]([a-z0-9-]*[a-z0-9])?)+(:[0-9]{1,5})?"), optional = true),
    STORAGE_ACCOUNT(Regex("[a-z0-9]{3,24}")),
    CONTAINER(Regex("[a-z0-9](?:[a-z0-9]|-(?!-)){1,61}[a-z0-9]"));

    /** Whether [value] is a plain name of this kind. Nothing in it can add a path, a query or a host. */
    fun accepts(value: String): Boolean = pattern.matches(value)
}

/** Where a service keeps the backup: one value per field the service asks for ([CloudStores.targetFields]). */
class BackupTarget(val values: Map<TargetField, String>)
