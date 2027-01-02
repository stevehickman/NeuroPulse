# Common Cloud Storage API — Provider Findings (Draft)

**Project:** NeurOne

**Document:** NP-SW-CLOUDSTORE-001

**Revision:** 45

**Date:** 2027-01-02

**Status:** DRAFT

**Effective Date:** —

**Author:** NeurOne Software Engineering

**Approved By:** — (new document, DRAFT, not approved)

**References:** [CLAUDE.md](../CLAUDE.md) §5.1, §17, §18, §19, §20, §22 · [`docs/np_sw_001.md`](np_sw_001.md) §6.3.7 (`SWR-MG-07`, `SWR-MG-10`, `SWR-MG-11`, `SWR-MG-12`) · [`common/npps-core/src/object_route.rs`](../common/npps-core/src/object_route.rs) · [`docs/np_soup_btle_001.md`](np_soup_btle_001.md) (SOUP record precedent)

**Related Issues:** GitHub #566, #565; `OI-UI-KMP-11` (M9, M10, M11, M12), `OI-UI-KMP-10` (`docs/status/pending-decisions.md`)

**Gate:** None yet

**IEC 62304 Class:** Not assigned. No SOUP is adopted by this draft.

**Supersedes:** None

**Change Summary:** Rev 30 (2026-11-11) — **the consolidated decision record** (new §7): what is decided and what waits on the principal, the providers and what is built for each, the interface and what the flow relies on, the conditional-write and consistency statements re-read from every provider's own pages on 2026-11-11 with page dates, the unverified list, build or adopt (**decided by the principal on 2026-11-11: build thin adapters, adopt no storage library**; nothing adopted, no SOUP record; the evaluation is kept as the supporting record), Oracle Cloud Infrastructure's route (**decided by the principal on 2026-11-11: the existing S3 form at Oracle's S3 compatibility endpoint, health-data backup only; no new code, not tried against Oracle, unverified**; the form's bucket pattern refuses some Oracle bucket names), Google Drive (**decided by the principal on 2026-11-11: it stays backup-only for now**; the ID-based claim is not built, and a test that would reopen the question is drafted for a person with a Google account and has not been run), the one question still open with the principal (when a route may carry a migration, and the test accounts), the contract-test plan and what is left before #566 closes. New from the reading: Azure documents strong consistency; Google Drive documents a 409 for a repeated create with a pre-generated ID; iCloud Drive keeps both writers' versions, so it cannot claim; Oracle's S3 compatibility pages do not mention a conditional write. Also found: nothing in an app calls the account check (`MigrationFlow.probe`) for a cloud account. No code changed and no provider was contacted. Rev 29 (2026-10-30) — **run against server software** (§4c.16): the shared contract suite was run, opt in and outside CI, against real WebDAV (wsgidav), Azure Blob (Azurite, with a service SAS) and S3 (moto) servers. It found one adapter defect, now fixed (several first writes into a new WebDAV folder failed when the server answered the racing `MKCOL` with a 500), and showed that wsgidav does not arbitrate racing `If-None-Match: *` creates. No provider's own service was contacted. Rev 28 (2026-10-29) — **Google Cloud Storage with HMAC keys** (§4c.15): the S3 form at `storage.googleapis.com` now creates with Google's own condition (`x-goog-if-generation-match: 0`), because Google lists `If-None-Match` for GET and HEAD only and an Amazon-style create would overwrite and answer "created". Read against Google's signing, request-header, list and interoperability pages; no Google account contacted. `SWR-MG-27`. Rev 27 (2026-10-28) — **Azure Blob with a shared access signature** (§4c.14): `AzureBlobObjectStore` can authorize with a pasted SAS instead of an Entra token, so Azure needs no sign-in and no registration. Read against Microsoft's Put Blob, List Blobs, Delete Blob and service-SAS pages; no Azure account contacted. `SWR-MG-26`. Rev 26 (2026-10-28) — **registering the apps** (§4c.13): a redirect address the platform cannot receive now reads "not set up" and opens no browser (`RedirectRules`), Android also claims an `https` App Link, a build-time check ties a registered redirect to the manifest, and §4c.13 sets out what the owner registers at each provider and what could not be confirmed. Reading Google's page showed that its sign-in on Android could not have worked as built (custom schemes are unsupported there). `SWR-MG-25`. Rev 25 (2026-10-28) — **WebDAV** (§4c.12): an eighth store, `WebDavObjectStore`, over RFC 4918, with a typed login (`https` address, user name, password) and its form on the accounts screen. It was written against the RFCs, which were read (RFC 4918, 7231, 7232, 4331, 7617); no server was contacted. `SWR-MG-24`, `UC-117`. Rev 24 (2026-10-28) — **Dropbox** (§4c.11): a seventh adapter, `DropboxObjectStore` (app folder, HTTP API v2), a Dropbox sign-in (code flow with PKCE, offline access, no secret) and its place on the screens. Checked against Dropbox's public API spec and official Python SDK (UC-116), not against a server; the check found that listing needs a scope the first version did not ask for, that a create needs `strict_conflict`, and that the SDK reads a structured `error` and not `error_summary`. Sign-out revokes. `SWR-MG-23`. Rev 23 (2026-10-28) — **S3-compatible stores** (§4c.10): the S3 form takes an optional endpoint host, so Cloudflare R2, Backblaze B2, Wasabi, MinIO and similar stores keep the backup through the existing S3 adapter. Nothing was contacted. Rev 22 (2026-10-28) — **bucket and container backup places** (§4c.10): Amazon S3, Google Cloud Storage and Azure Blob can be chosen as the backup place, with the bucket, region, storage account or container typed in a form, checked to be a plain name, and kept beside the choice. `SWR-MG-22`. Rev 21 (2026-10-28) — **the backup route** (§4c.9): the backup and restore screens can keep the backup in a signed-in Google Drive, OneDrive or iCloud account, through `CloudStores` and `CloudBackupModel`. Every cloud route declares no exclusive create, so it carries the health-data backup and never a migration, and the recordings stay off it. One constant registered (UC-115). Rev 20 (2026-10-28) — **the cloud accounts screen** (§4c.8): Settings opens a screen that lists the six services, signs in and out of each and takes Amazon keys, over `CloudAccountsModel`. `CloudAuth.isConfigured` lets it say up front which providers the build is registered for. No provider is registered, so today only Amazon S3 can complete. Rev 19 (2026-10-28) — **the sign-in is wired into the app** (§4c.7): `AppServices.cloudAuth`, `PlatformServices.authorizationLauncher` on all four hosts, and the build-time provider registrations (`CloudAuthBuildConfig`, generated by `:shared`). Plumbing only: no screen offers it, no client is registered, and no cloud backup route uses it. Rev 18 (2026-10-28) — **the web launcher** (§4c.6): `WebAuthorizationLauncher` (`:web`) opens the sign-in in a small window and `oauth-callback.html` returns the address over a same-origin `BroadcastChannel`. It compiles (`:web:compileKotlinWasmJs`) and the callback page was exercised once in Chromium by hand; **no automated test covers it, and a web sign-in cannot yet complete**, for three reasons set out in §4c.6 (no HTTP transport on the web, a Content-Security-Policy that refuses the providers, and no documented code-and-PKCE route for Google in a browser). Rev 17 (2026-10-28) — **the desktop launcher** (§4c.5): `LoopbackAuthorizationLauncher` (`common/cloudauth`, JVM) listens on `127.0.0.1` for the provider's redirect and is tested with real sockets; `DesktopBrowser` (`app/NeurOneUI/desktop`) opens the sign-in page with each system's browser command. One constant registered (UC-114). **Not run on macOS or Windows**, and no browser was opened by a test. Rev 16 (2026-10-28) — **the iOS launcher** (§4c.4): `IosAuthorizationLauncher` in `app/NeurOneUI/shared/src/iosMain` over `ASWebAuthenticationSession`, with its decisions (`WebSessionRules`: the callback scheme, the meaning of a finished session) in `common/cloudauth` and tested on the JVM. **Written without a Mac or Xcode and not compiled or run**; `kotlin-ios-ci` is its first build. An `https` redirect is refused. Rev 15 (2026-10-28) — **the Android launcher** (§4c.3): `ExternalBrowserLauncher` in `common/cloudauth` (the part that can be tested on the JVM: it takes only the registered redirect, ends one sign-in, and cancels when the app returns without an answer) and, in `app/android`, `AndroidBrowser`, a manifest intent-filter on `MainActivity` for the redirect scheme, and the activity hooks. **Written without an Android SDK in the session and not compiled here**; CI (`:app:testDebugUnitTest`, the debug build) is its first build, and nothing has run it on a device or emulator. Nothing constructs `CloudAuth` yet. Rev 14 (2026-10-28) — **sign-in and credential storage** (§4c), the library the adapters' "No sign-in" gap asked for: `common/cloudauth`, with its tests against stand-ins. Gap 2 is answered for the adapters (a refused sign-in is a `CloudAuthException` that is a `CloudStoreException` with status 401). `SWR-MG-19` is the new requirement; two constants are registered (UC-112, UC-113). No screen, no platform launcher, no client registration. Rev 13 (2026-10-28) — the Swift app's iCloud adapter, `CloudKitObjectStore` over the **native CloudKit framework** (`app/ios/NeurOne/Session/CloudKitObjectStore.swift`), writing the same records as the Kotlin web-services adapter. Its claim is `ifServerRecordUnchanged` on a new record, read as refused with `serverRecordChanged` when the name exists; **the documentation does not say it is** (UC-111). Written without a Swift toolchain in the session and not compiled here; CI (`xcodebuild test`, SwiftLint) is its first build. Rev 12 (2026-10-28) — the sixth adapter, `GoogleDriveObjectStore` (the application data folder through the Drive API v3). **Its `createIfAbsent` always throws**: Drive names are not unique and `files.generateIds` returns server-made IDs, so no atomic claim can be built from the pages read, and an imitation would break `SWR-MG-07`; Drive is for the UHDR-only backup. Reads, writes (resumable upload), delete, list and quota work. The contract suite gained a `claimsAreAtomic` switch for a store that refuses the claim. Tested against a stand-in only. Rev 11 (2026-10-28) — the fifth adapter, `CloudKitObjectStore`, through **CloudKit Web Services** (not the native framework), so it runs on Android too: each object is a record with one Asset field, create-if-absent is the documented `create` operation (`EXISTS` when the name is in use), sign-in and the person's web authentication token are the host's. Written from Apple's *Documentation Archive* pages dated 2016; their currency, the web-token rotation and the record-name rules are unverified. Tested against a stand-in only. Rev 10 (2026-10-28) — the fourth adapter, `OneDriveObjectStore` (the app folder through Microsoft Graph): create-if-absent is an upload session with `conflictBehavior: fail`, a name conflict at creation or at the last range is read as "exists", names OneDrive refuses are stored percent-encoded, and delete goes to the recycle bin. Tested against a stand-in only; whether two racing sessions are arbitrated atomically is undocumented. Rev 9 (2026-10-28) — the third adapter, `S3ObjectStore`, and the Rust core's AWS Signature Version 4 signer it needs (`common/npps-core/src/sigv4.rs`, op `awsSigV4`, `CLAUDE.md` §22): the signer reproduces four of Amazon's published S3 signing examples, in Rust and again through the Kotlin binding; the adapter is tested against a stand-in only. Rev 8 (2026-10-28) — the second adapter, `AzureBlobObjectStore` (Entra bearer token; Shared Key and SAS deliberately not supported), with the Azure REST pages read first-hand: the documentation does not say whether `If-None-Match: *` on an existing blob is a 412 or a 409 `BlobAlreadyExists`, so the adapter reads both (§3.1, §4b). Tested against a stand-in only. Rev 7 (2026-10-27) — the library moved from `app/android/core` to `common/cloudstore` (principal: code several platforms use belongs in `common/`); the tests were run and pass (§4b.3). Rev 6 (2026-10-27) — new §4b: the thin-adapter library `life.neurone.core.cloud` (principal direction: build thin adapters as a reusable library), its first adapter (Google Cloud Storage) and a contract suite any adapter runs. **Written against a fake transport; no provider has been contacted.** Rev 5 (2026-10-27) — §4a.5 item 6: OpenDAL with the S3 service and **no** built-in transport ran against a host-supplied transport (an in-memory stand-in for S3). It sent `If-None-Match: *`, mapped the refusal to `ConditionNotMatch`, and listed, read and deleted; it checked for iOS and Android. This shows the seam works, **not** that S3 or any provider behaves as the stand-in does. Rev 4 (2026-10-27) — §4a.5 now holds measurements of `opendal` and `object_store` (dependency count, licences, RustSec, size, targets). Both with a built-in transport pull a C cryptography library and cannot be built for iOS or Android on this host; `opendal` with the S3 service and **no** built-in transport checks clean for web, iOS and Android. Rev 3 (2026-10-27) — new §4a, the build-or-adopt evaluation (#566): six candidates read against the issue's tests. **No candidate is adopted and no SOUP record is made.** Rev 2 (2026-10-27) — the provider pages were read first-hand (network access opened); §3 now grades each row. All four infrastructure stores document a create-if-absent; OCI's failure code, Azure's consistency and the consumer routes' create-if-absent remain open. Gap 6 added. Rev 1 (2026-10-27) — first draft from search excerpts. Nothing is tested, so `SWR-MG-11` stays "Not built".

**Review Cadence:** On each provider verified, and at G2

---

## 1. What this draft is, and is not

#566 asks for a decision record: the supported providers, the common interface, the per-provider mapping against the
storage an individual has, a verified conditional-write result for each, the build-or-adopt decision, a contract-test
plan, and [SOUP](GLOSSARY.md#soup) records for anything adopted. **§2 to §6 hold the research and the build notes, in the order they were
written. §7 is the consolidated decision record** (added 2026-11-11): it says what is decided, what is recommended, and
what waits on [the principal](GLOSSARY.md#the-principal). Build or adopt was decided on 2026-11-11 (§7.7). The document stays DRAFT, and it adopts no
library.

**How the evidence is graded.** Rev 1 rested on search excerpts. **Rev 2 (2026-10-27) reads the provider pages first-hand**
(downloaded 2026-10-27 and converted to text; the page's own "last updated" date is given where the page shows one).

| Grade | Meaning |
|-------|---------|
| **Read** | The provider's own page was read on 2026-10-27 and says so. |
| **Excerpt** | A search result quoted an official page that was not read. |
| **Unverified** | General knowledge, an inference, or nothing found on the pages read. |

`SWR-MG-11` requires the result "verified against the provider's current documentation and recorded with the date".
**A "Read" row meets that for what it states. It is documentation, not a test:** a provider's page does not prove the
behaviour, and the contract tests (two simultaneous claim writes) are still owed per provider (§5).

## 2. The interface already in the repository

The common [API](GLOSSARY.md#api) is, in effect, written. `common/npps-core/src/object_route.rs` defines six object calls on named
objects; a provider implements only these (`SWR-MG-11`):

| Call | Meaning |
|------|---------|
| `objectGet(name)` | the object, or null when there is none |
| `objectPut(name, data)` | write, replacing any earlier object |
| `objectCreate(name, data)` | write **if and only if** no such object exists, arbitrated by the store itself (`SWR-MG-07`) |
| `objectDelete(name)` | true also when there was no such object |
| `objectList(prefix)` | names under a prefix |
| `objectSpace()` | free bytes, or null when the provider cannot say |

Any call may return `{failed: true}`; a flow then ends `route_unavailable`, except that a call that fails at
the confirmation of a restore counts as a confirmation that did not land (`SWR-MG-08`). The core fixes the object names
(`np-migration-bundle.npbk`, `np-owner-bundle-<id>.npbk` for a [warranty owner](GLOSSARY.md#warranty-owner)'s bundle, with a random id of 32 hex digits for each owner, `np-migration-claim.json`, `np-migration-confirmation.json`, probe prefix `np-probe-`) and
holds the claim, read-back and probe logic. The Kotlin, Swift, C# and TypeScript `ObjectStore` drivers are named; **no
provider is implemented in any of them.**

### 2.1 The issue's list against the six calls

| #566 item | Covered by | Note |
|-----------|-----------|------|
| 1. Put and get the bundle | `objectPut`, `objectGet` | **Gap 1:** one call carries the whole bundle as a hex string. No chunked or resumable put. |
| 2. Find the bundle | `objectGet` by fixed name, `objectList` | Covered. |
| 3. Claim, read the claim | `objectCreate`, `objectGet` | Covered. |
| 4. Write and read the confirmation | `objectPut`, `objectGet` | Covered. The confirmation is an unconditional replace. |
| 5. Release a claim | `objectDelete` | Covered. |
| 6. Delete the bundle | `objectDelete` | Covered. Whether the process deletes it is not decided. |
| 7. Read-after-write per provider | none | **Gap 3:** not an interface matter; it belongs in the decision record (§3). |
| 8. Authentication on the user's own account | none | **Gap 2:** the host handles it; the interface has one undifferentiated `failed`. |
| 9. All four app targets, cross-platform bundle | one driver per language | **Gap 5:** where the adapters live is unstated. |
| M12 space check | `objectSpace` | Covered. |

### 2.2 Gaps and questions raised

1. **Large bundles.** `objectPut` and `objectCreate` take the whole payload as one hex string, which doubles its size in
   memory, and there is no chunked or resumable upload. The issue says "resumable or chunked if a provider needs it".
   Bundle size is not stated in the documents read. Graph needs byte ranges in multiples of 320 KiB and recommends resumable
   upload above 10 MiB (§3.2). This needs a decision and probably a change to `object_route.rs` or a
   driver-side chunking rule.
2. **Sign-in failure cannot be told from other failure.** No network, no permission, a refused write and a signed-out
   account all return `{failed: true}`. M12 asks the message to say which operation failed *and what the user can do*
   ("sign in again"). Whether the probe result can carry a reason is open.
3. **Consistency is assumed, not stated.** After `createClaim` the flow reads the claim back and checks it is ours
   (`claim_readback`). `OI-UI-KMP-11` M9 (3) says write-then-read-back narrows the race and does not close it on an
   eventually consistent store. Each provider's read-after-write for get after create, put and delete must be written down
   before the claim is called atomic on it.
4. **Name-based get and create may not exist on every consumer store.** The core addresses objects by fixed name. Google
   Drive's own reference says a name "isn't necessarily unique within a folder", so "get by name" is a query and "create if
   absent by name" has no native form (**confirmed**, §3.2). A client-chosen file ID might serve; whether a repeated create
   is refused is **not stated** on the pages read. This is the largest risk to the consumer-account mappings.
5. **Where the adapters live.** Four driver languages are named; CLAUDE.md §20 says the [UI](GLOSSARY.md#ui) is written once in Compose
   Multiplatform. Whether provider adapters are written once in shared Kotlin or once per platform is unstated, and it drives
   the cost of keeping up that #566 asks about.
6. **`objectCreate` has two outcomes and the providers have more.** The core's `{created}` is true or false, and any call may
   be `{failed}`. S3 can answer **409** when a concurrent delete wins (retry for a PutObject, restart for a multipart
   upload), OneDrive reports a name conflict only at the end of an upload session, and a lost response leaves a claim
   that may or may not have been written. The mapping from each provider's answers to created, already exists and
   indeterminate has to be defined, because the flow treats a claim "written but not read back" as not owned
   (`SWR-MG-07`).

## 3. Per-provider findings

Every row was read on 2026-10-27 unless marked otherwise. Page dates are the page's own.

### 3.1 Conditional create and consistency

| Provider (storage) | Conditional create | Consistency | Grade |
|--------------------|--------------------|-------------|-------|
| **[AWS](GLOSSARY.md#aws)** S3 | `If-None-Match: *` on PutObject, CopyObject and CompleteMultipartUpload; needs `s3:PutObject`. No object of that key: 200. An existing object: **412 Precondition Failed**. Of several conditional writes to one key, the first to finish succeeds and the rest get 412. **409 Conflict** is also possible if a concurrent delete completes before the conditional write (a PutObject may be retried; a CompleteMultipartUpload must restart from CreateMultipartUpload). In a versioned bucket only the current version counts, and a delete marker counts as absent. `If-Match` (ETag) gives compare-and-swap. Page: "Conditional writes" (page date not shown in the text). | "Strong read-after-write consistency for PUT and DELETE requests of objects … in all AWS Regions", for new objects, overwrites and deletes; updates to a single key are atomic. LIST consistency is **Excerpt** only (the 2020-12-01 announcement), not on the pages read. The pages do not say in so many words that conditional writes are covered. | Read |
| **Azure** Blob Storage | "Conditional headers" page (last updated 2025-11-25): `If-None-Match` takes an ETag or the wildcard `*`; "Specify the wildcard character (*) to perform the operation only if the resource doesn't exist, and fail the operation if it does exist." Failure is **412 Precondition Failed**. The Put Blob page (last updated 2026-01-20) says Put Blob supports conditional headers. The page also lists conditions on the blob for "version 2025-11-05 and later". | **Not found** on the pages read. The redundancy page notes that with geo-replication the secondary region "is typically behind the primary", so reads must be pinned to the primary. The Put Blob, error-code, versioning and [OAuth](GLOSSARY.md#oauth) pages (read 2026-10-27, Put Blob last updated 2026-01-20) add: a successful Put Blob is **201**; the error `BlobAlreadyExists` is **409 Conflict**, while the conditional-headers page says a failed condition is **412**, and **the documentation does not say which status `If-None-Match: *` on an existing blob returns** (the adapter reads both); OAuth needs the resource `https://storage.azure.com/` (or the storage account's own, which reaches that account only, §4c.20) and a service version of 2017-11-09 or later; a single Put Blob is at most 5,000 MiB in recent versions (413 above that). | Read |
| **Google Cloud** Storage | "Request preconditions" page (last updated 2026-10-22): `ifGenerationMatch=0` "only proceeds if no object with the specified name exists in the bucket or if there are only noncurrent versions"; "if there is a live version … the request fails with a status code of 412 Precondition Failed". The 0 value is for writing object data only. | "Strong global consistency" for object read-after-write, read-after-delete and object listing; a written object is "immediately available for reading … as soon as you receive a success response" (consistency page, last updated 2026-10-22). | Read |
| **Oracle Cloud** Object Storage | The Python [SDK](GLOSSARY.md#sdk) reference for `put_object`: `if_none_match` "The only valid value is '*', which indicates that the request should fail if the resource already exists". `if_match` also exists. **The failure status code and the behaviour under concurrent writers are not stated** on the page read. The OCI API reference page itself is a script-built page and could not be read as text. | "STRONG CONSISTENCY: When a read request is made, Object Storage always serves the most recent copy of the data that was written to the system" (service overview). | Read (SDK reference, not the API reference) |
| **Apple** CloudKit | **Native:** `ifServerRecordUnchanged` compares the record change tag; if the server record has a newer tag the save is not made and an error is reported (Apple documentation page, 2026 copyright). That a new record whose ID is already in use is refused is **not stated** on that page. **CloudKit Web Services** (Documentation Archive): operation type `create` is documented as "Create a new record. This operation fails if a record with the same record name already exists", the only documented create-if-absent in the CloudKit pages read. `forceUpdate`, `forceReplace` and `forceDelete` ignore conflicts. | **Not found.** | Read; native create-if-absent **Unverified** |

Secondary sources (OVHcloud and CoreWeave S3-compatible documentation) describe the same 412 pattern. They say nothing
about the providers named here and are not evidence for them.

### 3.2 What an individual has (the consumer-account question)

| Provider | Consumer storage | What the app would use | Grade |
|----------|------------------|------------------------|-------|
| **AWS** | Believed to be none; the user would need an AWS account and a bucket. Free-tier terms not checked. | A bucket the user creates. | **Unverified** |
| **Oracle Cloud** | Believed to be none; same. Free-tier terms not checked. | A bucket the user creates. | **Unverified** |
| **Microsoft** | Blob Storage is an infrastructure product (an Azure storage account). The consumer route is OneDrive through Microsoft Graph. | The OneDrive **app folder**: `special/approot`, scope `Files.ReadWrite.AppFolder`. The folder "behaves like any other folder in the user's OneDrive, users can add, modify, and remove content" and can rename or move it; it is created on the first call and named after the app (app folder page, last updated 2026-05-14). | Read |
| **Google** | Cloud Storage needs a project. The consumer route is Google Drive. | The Drive **appDataFolder**: hidden, "only accessible by your app", not reachable through the Drive user interface, scope `drive.appdata` (non-sensitive); files in it cannot be shared, moved or trashed (guide, last updated 2026-09-03). | Read |
| **Apple** | iCloud through CloudKit. The private database counts against the user's iCloud quota and needs an active iCloud account on the device (Apple documentation, from Rev 1 excerpt). | The CloudKit private database. | Excerpt |

**Google Drive, conditional create.** The files reference (last updated 2026-07-14) says a file's name "isn't necessarily
unique within a folder", which **confirms Gap 4**: there is no create-if-absent by name. `files.generateIds` produces IDs
"which can be provided in create or copy requests". Neither the files resource nor the create page read shows an ETag or a
precondition parameter, and **whether a second create with an already-used ID is refused is not stated** on the pages
read. A client-chosen ID is the only candidate for an atomic claim on Drive and it is **Unverified**.

**OneDrive, conditional create.** The `createUploadSession` page (last updated 2025-10-15): `@microsoft.graph.conflictBehavior`
is `fail` (default), `replace` or `rename`; an `if-match` ETag that does not match returns 412, and an `if-none-match` ETag
that matches returns 412. A conflict that arises during an upload session is reported **only when the last byte range is
uploaded**, as `409 Conflict` with code `nameAlreadyExists`. Byte ranges must be multiples of 320 KiB (327,680 bytes),
resumable upload is recommended above 10 MiB, and an explicit completion step (`deferCommit`) is supported only on OneDrive
for Business and SharePoint. **Not read:** a simple (single-request) upload with `conflictBehavior`, and any consistency
statement.

### 3.3 Reaching a provider from every target

`OI-UI-KMP-11` M10 (d) says "Android to iOS rules out any provider that is not usable on both". The CloudKit Web
Services reference (Documentation Archive) says CloudKit web services and CloudKit JS let an app reach its CloudKit
databases from the web. **How the private database is reached from a non-Apple native app, what sign-in it needs, and
whether the archive page is current were not examined.** The Apple route stays open for Android until that is read. The
other four providers are plain [HTTPS](GLOSSARY.md#https) services reachable from any target.

## 4. What this suggests (not decided)

1. AWS and Oracle Cloud probably offer an individual no storage without an infrastructure account. This is still
   **Unverified**; if confirmed, the issue's own finding applies: the user creates one, or the provider is listed as not
   supporting consumer accounts.
2. The four infrastructure object stores each document a create-if-absent (S3 `If-None-Match: *`, Blob `If-None-Match: *`,
   Cloud Storage `ifGenerationMatch=0`, OCI `if_none_match`), and S3, Cloud Storage and OCI document strong consistency.
   Azure's consistency and OCI's failure code and concurrency behaviour are the [open items](GLOSSARY.md#open-item).
3. The consumer routes differ. OneDrive has a documented `fail` conflict behaviour, with the drawbacks in Gap 6 and an app
   folder the user can alter. CloudKit documents `create` only in its web-services form. Google Drive has no documented
   create-if-absent by name, so it depends on a client-chosen ID that nothing read confirms.
4. A provider without a usable conditional write is not offered for migration and stays listed for UHDR-only backup
   (`SWR-MG-10`, M12 as confirmed 2026-10-09). The in-app check is a capability check, not a proof of claim safety under two
   simultaneous writers (`SWR-MG-12`).

## 4a. Build or adopt

**Status: evaluated, not decided.** The decision is the principal's. Nothing here adopts a library, so no SOUP record is made
(`NP-SOUP-RUST-001` and `NP-SOUP-KOTLIN-001` are where one would go).

### 4a.1 What a candidate must pass

From the issue and from the standing rules (`CLAUDE.md` §22; `NP-SOUP-KOTLIN-001` §2a):

1. It exposes the **conditional create**. The issue: "a library that does not expose the conditional write is not enough".
2. It runs on **every app target**: Android, iOS, desktop and web (`CLAUDE.md` §20).
3. Its licence does not oblige [NeurOne](GLOSSARY.md#neurone)'s code to be copyleft (§22; §2a rule 5).
4. It is not a pre-release (§2a rule 2), and it is not used for cryptographic work that §22 gives to the [Rust](GLOSSARY.md#rust) core.
5. It would need a SOUP record ([IEC 62304](GLOSSARY.md#iec-62304)), and it covers providers the app offers.

### 4a.2 Candidates

Read on 2026-10-27 from the crate index and the projects' source on GitHub; the projects' own documentation sites could not
be reached, so capability rows come from source, not from a documentation page.

| Candidate | Licence and version | Conditional create | Providers of the five | Targets and maturity |
|-----------|--------------------|--------------------|-----------------------|----------------------|
| **Apache [OpenDAL](GLOSSARY.md#opendal)** (Rust) | Apache-2.0; `opendal` 0.59.5, 2026-10-18; pre-1.0 | `write_with_if_not_exists` is **true** for S3, [Google Cloud Storage](GLOSSARY.md#gcs) and Azure Blob (source). **OneDrive: `if_match` only, no create-if-absent flag.** **Google Drive: neither flag.** | S3, Cloud Storage, Blob, OneDrive (no create-if-absent), Drive (none). **No OCI or iCloud/CloudKit service seen** in the README. OCI through its S3-compatible endpoint is untested. | Rust core. Swift binding is "WIP … unreleased … not suitable for production use" (its README). A Java binding is published. Web not examined. |
| **`object_store`** (Rust, Apache Arrow) | MIT or Apache-2.0; 0.14.2, 2026-09-15 | `PutMode::Create`: "an atomic write operation, returning `Error::AlreadyExists`"; `PutMode::Update(version)` for compare-and-swap (source). | S3, Azure Blob, Cloud Storage (and generic [HTTP](GLOSSARY.md#http), local files). Nothing for OCI, OneDrive, Drive or CloudKit. | Rust. Its README: the `aws`, `azure`, `gcp` and `http` features are **not supported on `wasm32-unknown-unknown`**; each bundles a `reqwest` transport. |
| **Apache jclouds** (Java) | Apache-2.0; `master` is `2.7.1-SNAPSHOT` (release status not checked) | **None exposed:** `PutOptions` carries multipart and executor options only (source). | Not examined further. | [JVM](GLOSSARY.md#jvm) only: no iOS and no web. **Fails tests 1 and 2.** |
| **rclone** (Go) | MIT | `--immutable` is "existing files will never be updated"; a transfer-level rule, **not shown to be a server-arbitrated create-if-absent**. | Backends for OneDrive, Drive and iCloud exist (iCloud setup needs the user's Apple ID password and 2FA; app-specific passwords not accepted). OCI not confirmed. | Go. `librclone` (the embedding route) is marked experimental in its README. Needs a Go runtime and cgo. |
| **Vendor SDKs**, one per provider | Not checked per SDK. | Each SDK exposes its provider's own precondition, but five SDKs are five stacks. | The AWS SDK for Kotlin README lists JVM, Android and GraalVM targets, **not iOS or web**. The Azure, Google, OCI, Graph and CloudKit SDKs were not examined. | Mixed; per provider. |
| **Build thin adapters** | NeurOne's own code | Written to the provider's documented form (§3.1, §3.2), behind the six existing calls. | All five. | Each target's driver (`ObjectStore`). |

`NP-SOUP-KOTLIN-001` §2 lists no cross-platform HTTP client: `ktor-network` is sockets only and `okhttp` is the Android
app's [SHDR](GLOSSARY.md#shdr) upload. A thin adapter in Kotlin therefore also needs an HTTP client, which would itself be SOUP.

### 4a.3 What the evidence supports

1. **No candidate covers the five providers.** OpenDAL and `object_store` expose a conditional create for the three
   infrastructure stores they share with the issue's list (S3, Cloud Storage, Azure Blob). Neither covers OCI natively, and
   neither gives a create-if-absent for OneDrive, Google Drive or CloudKit, which are the consumer routes the issue most
   cares about. **A library does not remove the per-provider work for the hardest rows.**
2. **jclouds and rclone fail the issue's own tests.** jclouds exposes no conditional write and is JVM-only. rclone offers no
   shown atomic create and is a Go runtime to embed.
3. **Adopting a Rust library does not fit `npps-core` as it stands.** The core does no network input or output: a host
   answers the six object calls, and the crate asks for no entropy (`object_route.rs`; the `getrandom` note in its
   `Cargo.toml`). OpenDAL or `object_store` would bring a `reqwest` transport. It would have to be a separate crate behind the
   same six calls, as `btle-jni` is, not part of the core. That is a placement decision for the principal.
4. **Some of what a thin adapter needs is cryptography.** S3 request signing is HMAC-SHA256, which `CLAUDE.md` §22 puts in the
   Rust core (which already depends on `hmac` and `sha2`). Not a reason to adopt a library, but a reason not to write it in
   Kotlin.
5. **The interface is smaller than any candidate's surface.** The six calls are a subset of what OpenDAL and `object_store`
   do, which supports the issue's own suspicion that "building thin adapters may be cheaper than adopting a large library".
   **This draft does not show it is cheaper**, because the cost of the dependencies was not measured (4a.5).
6. **Sign-in is not in any candidate.** Google and Microsoft sign-in, and the iCloud account for CloudKit, are the platform's
   and the host's. The issue's item 8 stays whichever route is chosen.

### 4a.4 Cost of keeping up

The provider contract suite (`SWR-MG-11`) is the same under every route, so it is not a difference between them. What
differs is who tracks provider changes. With thin adapters NeurOne does, for five providers. With OpenDAL or `object_store`
the library tracks three infrastructure providers and NeurOne still tracks OCI, OneDrive, Drive and CloudKit, and each
upgrade of a pre-1.0 library (`opendal` is 0.59.5) is a SOUP change with its anomaly evaluation.

### 4a.5 Measurements (2026-10-27)

**Method.** Three throwaway crates outside the repository, each a small program that builds the S3, Google Cloud Storage and
Azure Blob backends and calls the create-if-absent write, read, delete and list, so the code is not dropped by the linker:
`base` (Tokio only), `od` (`opendal` =0.59.5 with `services-s3`, `services-gcs`, `services-azblob`, `reqwest-rustls-tls`) and
`os` (`object_store` =0.14.2 with `aws`, `gcp`, `azure`). Rust 1.97.0, host `x86_64-unknown-linux-gnu`, release profile with
`opt-level = "z"`, LTO, one codegen unit, `strip` and `panic = "abort"`. Dependency and licence counts are
`cargo tree -e normal` on the host; the advisory scan is `cargo-audit` 0.22.2 against 1,380 advisories (database loaded
2026-10-27). **These are host builds of a probe, not of the app; the mobile and web sizes are not measured.**

| | `base` | `od` (OpenDAL, 3 services + transport) | `os` (`object_store`, 3 services) |
|---|---|---|---|
| Release binary, host | 0.40 MB (396,296 B) | **3.74 MB** (3,735,136 B) | **4.80 MB** (4,804,168 B) |
| Added over `base` | 0 | +3.34 MB | +4.41 MB |
| Unique crates in the normal graph | 8 | 180 | 134 |
| `cargo-audit` | not run | **1 vulnerability** (below) | none |
| Licences (declared) | n/a | MIT, Apache-2.0, Unicode-3.0, BSD-3-Clause, Unlicense, ISC and dual forms | the same set |

For scale, the repository's own `neurone-npps-core` has **54** crates in its normal graph, and `common/Cargo.lock` holds
**no** `reqwest`, `rustls`, `ring` or `aws-lc` package.

**Findings.**

1. **Both configurations pull a C cryptography library.** `aws-lc-rs` 1.18.2 and `aws-lc-sys` 0.46.0 (through `rustls`) are in
   both trees, with `hmac`, `sha1`/`sha2` and `md-5` additionally in `od`. The repository has none of this today. This meets
   `CLAUDE.md` §22 head-on ("not taken from a platform or third-party library"), though the core already depends on the
   RustCrypto crates. **Whether a [TLS](GLOSSARY.md#tls) transport counts as the "cryptographic" work §22 means is for the principal.**
2. **`opendal` with Azure carries RUSTSEC-2023-0071** (`rsa` 0.9.10, "Marvin Attack: potential key recovery through timing
   sidechannels", **no fixed upgrade available**), through `reqsign-azure-storage` and `opendal-service-azblob`. Whether the
   Azure path the app would use ever performs an RSA private-key operation was not examined. The `object_store` build
   has no advisory.
3. **Neither full configuration builds for iOS or Android on this host.** `cargo check` for `aarch64-apple-ios` and
   `aarch64-linux-android` stops in `aws-lc-sys`'s build script, because the Apple SDK and the Android [NDK](GLOSSARY.md#ndk) are not installed
   here. **That is not evidence the build is impossible with them.** It does show a C toolchain per mobile target is needed.
4. **Web.** `od` with the transport fails on `wasm32-unknown-unknown` at `getrandom`; `os` fails on Tokio and `aws-lc-rs`
   (its README says the same). Part of that is the probe's own Tokio features, so these two are **inconclusive for OpenDAL**
   and **consistent with the README for `object_store`**.
5. **The same OpenDAL core with the S3 service and no transport checks clean on every target.** A fourth throwaway crate with
   only `services-s3` and `default-features = false` (no `reqwest`, no TLS) ran `cargo check` clean for
   `wasm32-unknown-unknown`, `aarch64-apple-ios` and `aarch64-linux-android`; 103 crates; no `aws-lc`, `rustls` or `reqwest`
   (it keeps `hmac`, `sha1`, `sha2`, `md-5`); `cargo-audit` found no vulnerability. **That it type-checks is all this shows.**
   It was not run, a host-supplied transport was not wired, and the Google Cloud Storage and Azure services were not
   added to this variant.

6. **A host-supplied transport works, against a stand-in.** OpenDAL 0.59.5 has a seam for it: the trait `HttpTransport`
   (`fetch(Request<Buffer>) -> Response<HttpBody>`), installed on an operator with
   `with_context(OperationContext::new().with_http_transport(...))`. A fifth throwaway crate, `odt`, builds OpenDAL with only
   `services-s3` (no `reqwest`, no TLS, **0** of `aws-lc`, `rustls`, `reqwest`, `hyper`, `ring`; 104 crates; `cargo-audit` found
   no vulnerability), and supplies a transport that is an **in-memory object store written for the probe** and does not
   speak to any provider. Against it:

   | Step | Result |
   |------|--------|
   | First create-if-absent of `np-migration-claim.json` | succeeded |
   | Second create of the same name | refused; OpenDAL reports `ConditionNotMatch` |
   | Read back | the first writer's bytes |
   | Read of a missing name | `NotFound` |
   | List by the prefix `np-` | the one object |
   | Two concurrent creates of one name | exactly one succeeded |
   | Delete, then stat | `NotFound` |
   | Requests the transport saw | `PUT` with `If-None-Match: *` for both creates |

   The binary is 2.65 MB (same profile as 4a.5; 2.25 MB over `base`), and `cargo check` for `aarch64-apple-ios` and
   `aarch64-linux-android` is clean. **What this shows:** OpenDAL sends the conditional header that the S3 documentation
   calls for (§3.1), turns a 412 into a distinct error, and needs nothing from the host but the transport, so no TLS stack
   has to join the Rust core. **What it does not show:** that S3 or any provider answers as the stand-in does (the stand-in
   is mine, and its serialising lock is why exactly one concurrent create won, not S3's arbitration); that the 409 and
   indeterminate cases of Gap 6 are handled; that the transport can be implemented by Kotlin or Swift across the C [ABI](GLOSSARY.md#abi)
   (a callback into a platform HTTP stack was not built); or the web target (the probe's Tokio entry point was not checked
   for `wasm32`). The stand-in needed a `LastModified` and `ETag` in its list reply before OpenDAL would parse it, so a real
   adapter must reproduce provider replies fully.

**Still not measured:** the app-size effect on a device (iOS, Android, web); a run against any provider; a platform
(Kotlin or Swift) implementation of the transport behind the C ABI; the licences and targets of the Azure, Google, OCI, Graph and CloudKit SDKs; and whether
OCI's S3-compatible endpoint honours `If-None-Match: *` (OCI's "[Amazon S3](GLOSSARY.md#amazon-s3) Compatibility API" page, read 2026-10-27, says
nothing about conditional writes either way).

**AWS SDK for Kotlin.** Its targets page (read 2026-10-27) lists JVM, Android (API 24+) and GraalVM; no iOS and no web. Its
licence is Apache-2.0 (the repository `LICENSE`).

### 4a.6 Leading option (not decided)

Thin adapters per provider behind the existing six calls, because only that route reaches all five providers and the
consumer routes. The measurements change what a library spike would look like: a full OpenDAL or `object_store` build adds
3.3 to 4.4 MB on the host, a C cryptography library the repository does not have, and a mobile C toolchain, and OpenDAL with
Azure carries an advisory with no fix. **The one variant that checked clean everywhere is OpenDAL's core without a transport
(4a.5 items 5 and 6).** If the principal wants a library for the three infrastructure stores, that variant, with the
transport supplied by the host so no TLS stack joins the core, is the one worth a spike. Its seam works against a stand-in
(item 6); the open steps are a platform transport behind the C ABI and a run against a real provider.

## 4b. The thin-adapter library (built)

**Direction (principal, 2026-10-27):** build the thin adapters as a reusable library. This is the first slice. It is code,
and it is tested only against a stand-in for the provider (below), so it verifies the adapter and nothing about any provider.

### 4b.1 What exists

| Part | Where | What it is |
|------|-------|-----------|
| The interface | `life.neurone.core.migration.ObjectStore`, moved to `common/cloudstore` | The six calls: `get`, `put`, `createIfAbsent`, `delete`, `list`, `freeSpace`. A call that cannot be done throws. |
| The library | `life.neurone.core.cloud` in the Gradle module `:cloudstore` at **`common/cloudstore`** (`CLAUDE.md` §20) | `CloudStoreException`, `AccessToken` (the host's OAuth bearer token), percent-encoding, and one adapter per provider. |
| The first adapter | `GcsObjectStore` | Google Cloud Storage [JSON](GLOSSARY.md#json) API: `ifGenerationMatch=0` for the claim (§3.1), 412 is "not created", 404 is "absent". |
| The third adapter | `S3ObjectStore` | Amazon S3 (virtual-hosted, or path-style and a custom endpoint for S3-compatible stores) signed with **AWS Signature Version 4 by the Rust core**: `PutObject` with a *signed* `If-None-Match: *` for the claim; **412 is "not created", a 409 throws** (neither created nor existing), 404 is "absent", ListObjectsV2 paged by continuation token. The payload goes as `UNSIGNED-PAYLOAD`, which Amazon documents for S3 over HTTPS. Credentials are the person's own, handed in per call (`AwsCredentialsProvider`), with an optional session token. |
| The signer | `AwsSigV4` (interface, `common/cloudstore`); `NppsAwsSigV4` (`:core`); `sigv4.rs` (`common/npps-core`) | The HMAC-SHA-256 chain is cryptographic, so it is the core's and reached by the same JSON entry as the other core operations; `common/` cannot call `:core`, hence the interface. The core has no clock: the host supplies the time as `YYYYMMDDTHHMMSSZ`. |
| The second adapter | `AzureBlobObjectStore` | Azure Blob Storage REST API with an Entra OAuth bearer token: Put Blob with `If-None-Match: *` for the claim; **412, or 409 with error code `BlobAlreadyExists`, is "not created"** (the documentation does not say which, §3.1); 404 is "absent"; the XML listing is read with entity decoding and `NextMarker` paging. **No Shared Key** (an [HMAC](GLOSSARY.md#hmac) of the request, which `CLAUDE.md` §22 gives to the Rust core, and the account's master key) **and no SAS.** |
| The fourth adapter | `OneDriveObjectStore` | The OneDrive **app folder** (`special/approot`, scope `Files.ReadWrite.AppFolder`) through Microsoft Graph, bearer token from the host. Writes are an upload session in ranges of 10 MiB (any multiple of 320 KiB under 60 MiB), sent **without** an `Authorization` header; the claim uses `conflictBehavior: fail`, and **409 `nameAlreadyExists` at creation or at the last range is "exists"**; any other 409, and every other status, throws. A read follows the 302 to the pre-authenticated [URL](GLOSSARY.md#url) itself (`HttpTransport` follows no redirects). Names OneDrive refuses (and `%`, control characters, leading/trailing space or period) are stored as `%XX` so the folder stays flat (Gap 4); folders in the app folder are skipped; list is paged by `@odata.nextLink` and filtered by prefix on the client. Delete moves the file to the **recycle bin**, where the ciphertext stays until the person empties it. The simple upload (`PUT .../content`, 250 MB limit) is not used. Reserved names (`CON`, `.lock`, `_vti_`, `desktop.ini`, `~$`) are not handled. An empty object throws. |
| The fifth adapter | `CloudKitObjectStore` | A CloudKit container's database (private by default) through **CloudKit Web Services** with the container's API token and the person's web authentication token (`CloudKitCredentials`; the host does the Apple sign-in redirect). One record per object, type `NpObject`, one **Asset** field `data`; a write is `assets/upload`, a POST of the bytes, then `records/modify`. **Create-if-absent is `create`** (`EXISTS` on the entry or the request is "exists"); put is `forceReplace`, delete `forceDelete`; read is `records/lookup` then the `downloadURL` without credentials; list is `records/query` with `recordName BEGINS_WITH` paged by `continuationMarker`. Over 15,000,000 bytes (Apple's "15 MB" asset ceiling, read as decimal) or empty throws (Gap 1). Names are percent-encoded, with a leading `_` escaped. `freeSpace` is unknown. Server-to-server keys (ECDSA, public database only) are not supported. |
| The sixth adapter | `GoogleDriveObjectStore` | The Google Drive **application data folder** (`spaces=appDataFolder`, scope `drive.appdata`) through Drive API v3, bearer token from the host. **`createIfAbsent` always throws** `CloudStoreException` and sends nothing: Drive's `name` "isn't necessarily unique within a folder", `files.generateIds` makes server-side IDs (so two phones cannot derive one ID), and the pages show no create precondition; a list-create-list imitation can answer `true` twice, which `SWR-MG-07` forbids. The account check (`SWR-MG-12`) fails at its create step and Drive stays on offer for the UHDR-only backup (`SWR-MG-10`). Name to file is a query; with duplicate names a read takes the newest by `modifiedTime`, a write updates the newest, a delete removes all. Every write is a **resumable upload** (POST to create with `parents: ["appDataFolder"]`, PATCH to update; ranges a multiple of 256 KiB, 8 MiB default, 308 until the last; no `Authorization` on the range requests, as in Google's example). List reads the whole folder and filters on the client (`name contains` is a whole-word match). Delete is permanent (app-folder files cannot be trashed). `freeSpace` is `storageQuota.limit - usage`, null when unlimited. An empty object throws. |
| The Swift CloudKit adapter | `CloudKitObjectStore` (`app/ios/NeurOne/Session/CloudKitObjectStore.swift`) | The Swift app's own `ObjectStore` (hex strings) over the **native** CloudKit private database. Same records as Kotlin's web-services adapter (type `NpObject`, Asset field `data`, same percent-encoded record names), so either reads what the other wrote. A thin `CloudKitRecords` seam holds the five calls and `CKDatabaseRecords` implements it on `CKDatabase` (`modifyRecords`, `record(for:)`, `records(matching:)`), so the store's rules are tested without an iCloud account. **Claim:** `modifyRecords` with `savePolicy: .ifServerRecordUnchanged`, `serverRecordChanged` read as "exists" (UC-111); put uses `.allKeys` ("doesn't compare record change tags", overwrites); `unknownItem` is absent. Any other error throws. `freeSpace` is unknown. The app needs the iCloud capability and container; none is added here and no screen constructs the store. |
| The contract suite | `ObjectStoreContract` (`:cloudstore` `jvmTest`) | Seven tests every `ObjectStore` meets. A new adapter is added by subclassing it with its store; the Azure adapter runs it twice, once with a stand-in that refuses with 409 and once with 412. |
| The HTTP seam | `life.neurone.core.net.HttpTransport`, moved to `common/cloudstore` | Already implemented by OkHttp (Android), the [JDK](GLOSSARY.md#jdk) client (desktop) and NSURLSession (iOS). **No new library and no new SOUP.** |

**Why this is thin and reusable.** An adapter is one class over `HttpTransport` and an `AccessToken`; it holds no sign-in, no
signing and no state. The same class runs on every target that has a transport. The contract suite is what makes a new
provider cheap to add and safe to compare: the claim test (exactly one of 24 simultaneous creates wins) and the
absent-versus-error rules run unchanged against it.

### 4b.2 How it answers the gaps

- **Gap 6 (create outcomes).** The interface already has two outcomes and an exception: `true` (created), `false` (the object
  exists) and a thrown `CloudStoreException` for everything else, including no answer. The adapter never turns an unmapped status
  or a lost reply into `false`, so the flow treats it as "route unavailable" and the claim is not assumed written or refused.
  Providers' extra cases (S3's 409, OneDrive's late conflict) are thrown, not retried, until a decision says otherwise.
- **Gap 2 (sign-in vs other failure).** `CloudStoreException.status` carries the HTTP status (401 for a refused token), so a host
  can tell a sign-in failure from the rest, and `CloudAuthException` (§4c) is a `CloudStoreException` with status 401 for a sign-in that is needed, so the same handling covers both. The core's probe still sees one `failed`; passing the reason through is not done.
- **Gap 5 (where adapters live).** In `common/cloudstore`, a [Kotlin Multiplatform](GLOSSARY.md#kotlin-multiplatform) module (JVM, wasmJs, iOS arm64 and simulator)
  that `:core` depends on, so the Android app and the shared Compose app reach it and neither app's tree holds it. The package names
  are unchanged (`life.neurone.core.*`), so no caller changed. The Swift and C# apps have their own driver interfaces and would
  need their own adapters. **Swift: the native CloudKit adapter is written** (Rev 13); the other providers have none in Swift (the Swift app could reach them through the iOS build of this module, which is not wired), and C# and TypeScript have none.
- **Gap 1 (large bundles).** Not addressed. `put` sends the whole array in one request.

### 4b.3 What changed in shipped code

`HttpTransport` (with `HttpRequest` and `HttpResponse`) and the `ObjectStore` interface moved out of `app/android/core` into `common/cloudstore`, because the library needs them and `common/` imports nothing outside `common/`. `:core` re-exports the module with `api(project(":cloudstore"))`; `.github/workflows/desktop-package.yml` also triggers on `common/cloudstore/**`. **Code other apps use still sits in `app/android/core`** (the rest of `:core`); this change moves only what the cloud library needs and does not relocate it.

`HttpRequest.method` was honoured as GET or POST only by the OkHttp and JDK transports (the iOS one already passed the method
through). Both now pass any method through, with no body for GET and HEAD, because the object stores need DELETE. The GET and
POST paths behave as before. **These two transport edits are not covered by a test.** The moved module's 12 tests and 99 of `:core`'s migration, analytics and [OTA](GLOSSARY.md#ota) tests passed after the move (2026-10-27); the iOS, wasmJs and Android-app builds were not run.

### 4b.4 What is not done

- **No run against Google.** `FakeGcs` is written from the documentation (§3.1, §3.2): 412 for a repeated
  `ifGenerationMatch=0`, 404 for a missing object, a paged list. It is not Google. The requirement's own test is "a contract
  test suite run against each provider" (`SWR-MG-11`); that part, declared as `SWR-MG-11#contract`, has **no test**.
- **No run against Azure.** `FakeAzureBlob` is written from Microsoft's REST reference (Put Blob 201, Get Blob 404, Delete
  Blob 202, List Blobs XML with `NextMarker`); it is not Azure. Not covered: which of 412 and 409 a real account answers
  for `If-None-Match: *` on an existing blob (both are read as "exists"), Entra token acquisition for the storage account's own
  resource (`https://<account>.blob.core.windows.net`, §4c.20; `https://storage.azure.com/` until 2026-12-11), Shared Key and SAS, and blobs larger than the documented single-call maximum of 5,000 MiB
  (a larger body is a 413, which the adapter throws; this is Gap 1 for Azure).
- **No run against S3.** `FakeS3` is written from Amazon's API reference (PutObject 200, `If-None-Match: *` on an existing key 412,
  GetObject 404, DeleteObject 204, ListObjectsV2 XML with a continuation token); it checks that the condition and every `x-amz-*`
  header is among the *signed* headers, but it does **not** verify the signature, which is the core's, checked against Amazon's
  examples. Not covered: the credentials (the person's AWS access key and secret, or temporary ones), where the host keeps them,
  a bucket with dots (use path-style), the 403-for-a-missing-key behaviour when the credentials cannot list the bucket (read as a
  refusal), the single-PutObject size limit (not checked here; Gap 1), and **an S3-compatible store that ignores `If-None-Match`
  and overwrites**: only AWS S3 is documented to honour it, and the capability check (`SWR-MG-12`) is what catches the others.
- **No run against OneDrive.** `FakeOneDrive` is written from the Graph pages (§3.1). It serialises racing sessions, so it cannot show that OneDrive arbitrates them: the documentation does not say it does, and the contract test against a real account (`SWR-MG-11#contract`) is what would. Not checked: the reserved names, the personal-versus-business differences (`deferCommit`), throttling (429 with `Retry-After` is thrown, not retried), and that a deleted claim in the recycle bin does not block a new one with the same name.
- **No run against CloudKit, and the pages are old.** `FakeCloudKit` is written from the CloudKit Web Services pages in Apple's Documentation Archive ("Updated: 2016-06-13"); whether they match the service today was not established. Not known: whether two simultaneous `create`s are arbitrated atomically; **a query can miss a record just written** (the page says indexes update asynchronously) and the container schema must make `recordName` queryable and define `NpObject` with an Asset field `data` (a development schema is deployed to production by the owner); where in a reply the rotated web authentication token comes (the page says one "is provided in the response"; the adapter hands the host a top-level `ckWebAuthToken` and that is a guess); the record-name rules and the `${f}` download placeholder (UC-110, from memory); the iCloud quota (413 `QUOTA_EXCEEDED` is thrown). The native CloudKit route for iOS is a Swift adapter, not this one.
- **No run against Google Drive.** `FakeDrive` is written from the Drive API pages (§3.1, read 2026-10-28). It lists a write at once; **whether Drive's listing is current after a write is not stated on the pages read**, so a quick second `put` could create a duplicate (reads and writes then follow the newest). Not examined: whether Drive accepts a client-chosen file ID that did not come from `generateIds` (the adapter does not rely on it, and if it does, a name-derived ID might still not give an atomic create); the app-folder size and rate limits; the per-request cost of finding a file by name.
- **No other provider.** The five providers named in the issue now have an adapter, and the Drive one cannot claim (Gap 4).
- **Sign-in is a library with no caller** (§4c). `:cloudstore` still takes an `AccessToken` from its host; `common/cloudauth` is what obtains it, and nothing in an app constructs it yet.
- **Wired in for all eight.** The backup route (§4c.9, §4c.10) builds each adapter for a signed-in account; the three that also need a bucket, container or region take it from a form and keep it.
- **The Swift, C# and TypeScript drivers** have no adapters.

## 4c. Sign-in and credential storage (built, no caller)

**Direction (the principal, 2026-10-28):** one shared library that signs in to every supported provider and keeps the result, tested against fakes; the platform launchers and screens come later, and client registrations are supplied by the host.

### 4c.1 What exists

`common/cloudauth` (Gradle `:cloudauth`, package `life.neurone.core.cloudauth`) depends on `:core` and `:cloudstore`; neither depends on it. Requirement: `SWR-MG-19` in `docs/np_sw_001.md`.

| Provider | Sign-in | What is kept | Refresh | Sign-out |
|----------|---------|--------------|---------|----------|
| Google (Drive, Cloud Storage) | Authorization code + [PKCE](GLOSSARY.md#pkce) (S256), system browser; one grant per service (installed apps have no incremental grant); no identity scope is requested. Drive asks for its app folder only (`drive.appdata`). **Cloud Storage asks for `devstorage.read_write`, which reaches every bucket in every project the Google account can reach, an employer's included: Google has no scope for one bucket** (§4c.19) | Access token and expiry, refresh token | Refresh-token grant; refusal (`invalid_grant`) means sign in again | Delete, then the revoke call; one with no answer is kept sealed and asked again (§4c.19) |
| Microsoft (OneDrive, Azure Blob) | Same flow; tenant `consumers` for OneDrive (`Files.ReadWrite.AppFolder offline_access`, the app folder only), `organizations` for Azure. **Azure asks for one storage account, which the person names before the browser opens** (`https://<account>.blob.core.windows.net/user_impersonation offline_access`): its tokens are for that account only, and within it reach every container the person's Azure roles allow; there is no scope for one container (§4c.20). Until 2026-12-11 it asked for `https://storage.azure.com/`, which reaches every storage account (§4c.19) | Same; for Azure, the storage account's name too | The refresh token is **rotated** on each refresh and the new one replaces the old | Delete only (no revoke call used) |
| Apple (CloudKit Web Services) | The container's sign-in page, reached through the 421 reply's `redirectURL`; the callback carries `ckWebAuthToken`, and no `state` or PKCE: a sign-in runs only where the callback is bound to its request (§4c.17) | The token, as received (a `+` stays a `+`) | A token serves one round trip; the service returns a new one and `cloudKitTokenSink` stores it | Delete only |
| AWS (S3) | None: `addAwsKeys` takes the person's keys, checked for blanks, whitespace and control characters | Key id, secret, optional session token and expiry | Temporary keys expire; no refresh | Delete only |

**Storage.** All credentials are one JSON value under `np.cloud.accounts` in the app's protected storage, sealed at rest (`SWR-MG-16`). **The vault cannot be built over a store that would keep it in the clear** (`SWR-MG-19` (l), `OI-PRIV-14`, 2026-11-18): `CredentialStore` has no public constructor, and `CredentialStore.over(ProtectedStorage)` answers a vault only when that storage seals the key (`SEALED`) or holds it in memory for the run (`LOCKED`), and null otherwise (§4c.7). The key is `perInstall` in `common/npps/migration-keys.json`: a credential belongs to an install and never moves in a migration (`SWR-MG-01`). A stored value that cannot be read fails with `STORE_UNREADABLE` and is never overwritten. `check-migration-keys.ts` now scans `common/cloudauth`, or the entry would read as stale.

**Seams.** `AuthorizationLauncher` (open this URL in the system browser, return the redirect URL) is the one thing each platform implements. `CloudAuthConfig` carries the client identifiers and redirect [URIs](GLOSSARY.md#uri); none is in the source, and an unconfigured provider fails with `NOT_CONFIGURED` naming it. [SHA-256](GLOSSARY.md#sha-256) and random bytes are the Rust core's (`CLAUDE.md` §22). A launcher may also be told what this request's answer looks like (`SelectiveAuthorizationLauncher`), so an address that is the redirect but lacks the `state` that was sent does not end the wait; `ExternalBrowserLauncher` and `LoopbackAuthorizationLauncher` are such. Refresh is serialised: any number of callers make one request.

**Errors.** `CloudAuthException` extends `CloudStoreException`; `SIGN_IN_REQUIRED` carries status 401, and `CloudAuth.needsSignIn(e)` is true for it and for a 401 or CloudKit 421 from an adapter. A refresh that gets **no answer** is `NETWORK` and does not mark the account as signed out. Tokens are never put in a message. On a browser redirect `state` is checked before anything else in the address is read, so an address without this request's `state` is `STATE_MISMATCH` whatever `error` it carries, and the provider's `error` text is never quoted: the message names one of eight fixed kinds ([RFC 6749](GLOSSARY.md#rfc-6749) §4.1.2.1), `OTHER` for anything else (`OI-PRIV-13`).

### 4c.2 What is not done

- **No screen, no caller.** Nothing in an app constructs `CloudAuth`. The Android (§4c.3), iOS (§4c.4) and desktop (§4c.5) launchers are written; the web launcher (§4c.6) opens the sign-in but cannot finish it, as is the provider-picker UI with its strings (`CLAUDE.md` §17).
- **No client registration.** A Google, Microsoft and CloudKit client must be registered by the owner, with a redirect URI each platform can receive (a custom scheme or loopback address); store review and Google's verification for the `drive.appdata` scope are not examined.
- **No run against a provider.** The fakes are written from the providers' pages. Not known: Microsoft's and Google's exact refusal codes beyond `invalid_grant`, `interaction_required`, `consent_required` and `login_required`; where in a CloudKit reply the rotated token arrives; what a consumer Microsoft account does with `scope` on refresh. The PKCE challenge is checked against [RFC 7636](GLOSSARY.md#rfc-7636) Appendix B.
- **Oracle Cloud** has no sign-in here and no adapter.
- Three constants have no derivation (UC-112, UC-113, UC-114).

### 4c.3 The Android launcher

`ExternalBrowserLauncher` (`common/cloudauth`) is the logic that any host with "open the browser, get an address back from the system" shares: it opens the address through a function the host gives it, waits, and takes only an address that is the registered redirect (the same scheme, host and path, followed by nothing, `/`, `?` or `#`). The Android parts are thin: `AndroidBrowser.open` (an `ACTION_VIEW` intent for an `https` address, so the person's own browser and not a web view, [RFC 8252](GLOSSARY.md#rfc-8252)), `NeurOneApplication.browserLauncher`, and `MainActivity`, which reports the intent that returns (`onCreate`, `onNewIntent`) and its own `onPause` and `onResume`. **The browser cannot say it was closed**, so an app that comes back to the front without an answer cancels the sign-in; this relies on Android delivering the redirect before `onResume`, and a pause that is not the browser (a system dialog) cancels it too.

The redirect scheme is a build input: `manifestPlaceholders["cloudAuthRedirectScheme"]`, from `-PcloudAuthRedirectScheme=` and defaulting to `life.neurone.app.oauth`. **A custom scheme can be claimed by another app, and any app or page can send an address to it**; nothing here trusts the answer for that reason. For Google, Microsoft and Dropbox `state` and the PKCE verifier decide it (§4c.1), and an address without this request's `state` is not taken, so it does not end the sign-in. **That is not true of CloudKit**, whose callback carries the token itself with no `state` and nothing to redeem (an earlier revision of this paragraph said `state` and the verifier decided every answer); CloudKit is therefore not offered on Android (§4c.17). Whether a provider accepts that scheme for an Android client is a registration question (Google's Android clients expect a scheme derived from the client ID; Microsoft's want the redirect registered in the portal): the scheme and the registrations have to agree, and neither exists yet. If a provider needs a different scheme from another, the manifest needs a second filter, which this change does not add.

Tested: the six `ExternalBrowserLauncherTests` on the JVM. **Not compiled and not run:** the Android parts. The session had no Android SDK. Not exercised on a device: the browser opening, the intent returning, the order of `onNewIntent` and `onResume`, a process killed while the person is in the browser (the waiting sign-in is lost and the person starts again), and a phone with no browser (the open fails and the launcher reports `PROVIDER`).

### 4c.4 The iOS launcher

`IosAuthorizationLauncher` (`:shared`, `iosMain`) opens the sign-in in an `ASWebAuthenticationSession`: the person's own Safari sign-in in a sheet the app cannot read, which returns only the address it was sent to. The session catches a custom-scheme redirect without the app registering the scheme, so `Info.plist` is unchanged. `WebSessionRules` (`common/cloudauth`) decides what is not platform: the scheme to watch for, and what a finished session means (an address is the answer; the documented "cancelled login" error is `CANCELLED`; anything else is a failure that does not quote the platform's message, which can carry the address and so the code).

**An `https` redirect is refused**, with a reason, before the sheet opens. Matching an `https` callback needs the session's newer callback form (iOS 17.4), which this launcher does not use. That rules out CloudKit's sign-in callback as written (`CloudKitConfig.signInCallbackUri` is an `https` address) until either the form is added or the container's callback is a custom scheme; which of the two is open, and no CloudKit container is registered either. Apple's page documents only an `http://` field for the callback, so whether a custom scheme can be set on a token at all is not known. The session is the one place CloudKit is offered (§4c.17).

Tested: the two `WebSessionRulesTests` on the JVM. **Not compiled and not run:** the Kotlin/Native class. The session had no Mac. In particular the generated binding names (`ASWebAuthenticationSession`'s initialiser and `presentationContextProvider`) were written from memory of the Kotlin/Native bindings. The Swift app (`app/ios/NeurOne`) does not use `:cloudauth`.

### 4c.5 The desktop launcher

`LoopbackAuthorizationLauncher` (`common/cloudauth`, JVM) is the loopback redirect of RFC 8252 section 7.3: the browser is sent to the provider and the provider sends it back to `http://127.0.0.1:<port>/...`, where a listener bound to `127.0.0.1` only is waiting for as long as the sign-in waits. The browser is opened after the listener is up. It answers only a `GET` for the redirect's path whose `Host` is the loopback address and port, so a page that points its own name at this address is refused ([DNS](GLOSSARY.md#dns) rebinding); the browser's request for an icon and anything else gets an error and the wait carries on. A request for the redirect's path that does not carry the `state` `CloudAuth` sent gets an error too and the wait carries on: any page open in the person's browser can make it request that path, and before `OI-PRIV-13` the first such request ended the sign-in. The first request that is the answer is handed back whole (a code, or `error=access_denied`) for `CloudAuth` to decide. A request head over 8 KiB is refused (UC-114). Cancelling the wait closes the listener and every connection. What the browser is shown afterwards is the host's text (`donePage`), empty by default, because it is text the person reads (`CLAUDE.md` §17).

**The port is the one in the registered redirect**, so it must be free: a port in use fails the sign-in with a reason and nothing opens. A provider that accepts any loopback port would let a free one be chosen, but `CloudAuth` sends one redirect address in both the sign-in and the token request, and they have to agree; choosing a port per sign-in would need `CloudAuth` to take the address from the launcher. Not done. Google's desktop clients and Microsoft's public clients accept a loopback address; whether each accepts the chosen fixed port as registered is part of the registrations, which do not exist.

`DesktopBrowser` (`:desktop`) opens the sign-in page with `open` (macOS), `rundll32 url.dll,FileProtocolHandler` (Windows) or `xdg-open` (Linux and the rest), as an argument list and never through a shell, for an `https` address only. `DesktopBrowser.launcher(donePage)` puts the two together; nothing calls it yet.

Tested: seven tests of the listener on the JVM with real sockets on `127.0.0.1` (the answer and the page, the refused requests, the oversized request, a busy port, a browser that will not open, cancellation) and two of the commands. **Not run:** on macOS or Windows, with a real browser, or against a provider; a firewall that prompts for a listener is untested; `xdg-open` with no desktop (a server, a container) fails and is reported as the browser not opening. The `:desktop:test` run here skipped the [Bluetooth](GLOSSARY.md#bluetooth) [JNI](GLOSSARY.md#jni) build, which needs system libraries this session lacks.

### 4c.6 The web launcher

`WebAuthorizationLauncher` (`:web`, `wasmJsMain`) opens the provider's page in a small window of the person's own browser (`window.open`). The provider sends that window back to `oauth-callback.html`, a page of the app's own origin with one script and a [Content-Security-Policy](GLOSSARY.md#csp) of its own (`default-src 'none'; script-src 'self'`). The script posts its address to the app's page over a `BroadcastChannel`, takes the answer out of its history and closes the window; the wait ends when `ExternalBrowserLauncher` takes an address that is the registered redirect. A `BroadcastChannel` and not `window.opener`, because a provider's page may set `Cross-Origin-Opener-Policy`, which severs the opener, and the channel reaches only pages of the same origin. A redirect of the whole page is not possible: the web app keeps nothing in the browser (`REQ-SW03-18` (b)), so the sign-in's own state would be lost.

Limits of the launcher itself. A browser opens a window only for a script started by a click, for a few seconds afterwards: a sign-in must start from the person's tap, and CloudKit's, which asks the network first, may be refused (reported, not retried). A closed window is not noticed, because `window.closed` can read true at once after a provider sets that policy; the screen's `cancel()` or the coroutine's cancellation ends the wait. The window keeps its opener, because `noopener` makes `window.open` return null and a blocked window could not then be told. The registered redirect must be `<origin>/oauth-callback.html` of the page that asks.

**A web sign-in cannot complete yet, for three reasons that are outside the launcher.**
1. **The web app has no HTTP transport** (`PlatformServices.httpTransport` is null there), so `CloudAuth` and the adapters have nothing to send a request with.
2. **The page's Content-Security-Policy is `connect-src 'self'`** (privacy review Finding 1), which refuses the providers' token and storage hosts. Widening it is a decision for that review, not a detail of this change; it was not touched.
3. **Google.** The page read for this (Google's guide for client-side web applications) describes the *implicit* flow, which `CloudAuth` does not implement, and nothing read says a browser app may redeem an authorization code with PKCE and no client secret. Treat Google on the web as unresolved. **Microsoft** documents the route (a redirect address registered with the `spa` type makes the token endpoint answer cross-origin requests, and it refuses a client secret from a browser), so Microsoft is the provider the web could serve first. [CORS](GLOSSARY.md#cors) on the storage endpoints (Graph, Azure Blob, S3, Drive, GCS, CloudKit) was not examined.

Credentials on the web would be held in memory only, as everything else is (the page's `KeyValueStore` is not persisted), so a reload signs the person out.

Checked: `:web:compileKotlinWasmJs` builds it. The callback page and the channel were exercised once in Chromium (a page opened the window, the window posted its address, the page received it whole, the window closed); that check is not committed and **no automated test covers the web launcher**, so `SWR-MG-19` (j) is reported as untested. Not checked: the launcher inside the built app, a real provider, a popup blocker, Safari and Firefox.

### 4c.7 Wired into the app

**What is wired.** `PlatformServices.authorizationLauncher` is a new member (null by default). Android supplies `NeurOneApplication.browserLauncher`, iOS `IosAuthorizationLauncher`, the computer `DesktopBrowser.launcher()` and the browser `WebAuthorizationLauncher`. `AppServices.cloudAuth` is a `CloudAuth` over the host's `httpTransport` and launcher, with the `CredentialStore` the app's protected storage allows, where `np.cloud.accounts` is a sealed key (`SWR-MG-16`) and a per-install one (`SWR-MG-01`); it is **null** on a host without a transport or a launcher, and on a run with nowhere protected to keep the credentials (below). **The browser therefore has none**, because it has no transport (§4c.6). A test (`CloudAuthWiringTest`) checks that the credentials are not readable in the host's raw store.

**Where the credentials may be kept, by storage state (`SWR-MG-19` (l), `OI-PRIV-14`, 2026-11-18).** Before this, `CredentialStore` took any `KeyValueStore`, and a comment said it must be the protected one. On a run in the `UNSEALED` state that store is the host's own, so refresh tokens, the AWS secret, the [WebDAV](GLOSSARY.md#webdav) password and an Azure signature would have been plain on disk. **Which hosts can run `UNSEALED` with a sign-in wired:** the computer, when `DesktopSecretKeyStore.create()` finds no working credential tool (a Linux session with no Secret Service or no `secret-tool`, for example); Android and iOS, on a first launch where the platform keystore cannot be asked and nothing is sealed yet; and any host whose build lacks the core binding that lists the sealed keys. The browser is also `UNSEALED` but has no transport, so it never had a sign-in. No registration exists, so no shipped build has signed anyone in, and no plain vault is known to exist.

| Storage state | The vault | What the person sees |
|---|---|---|
| `SEALED`, and `np.cloud.accounts` is on the sealed list | Sealed at rest; survives the run | Cloud accounts as before |
| `LOCKED` (sealed values on disk that this run cannot open, or a gated install with no key list) | Held in memory for the run. The accounts an earlier run sealed read as none and are untouched; nothing is written to the host's store; an account signed in to now is forgotten when the app closes | The existing locked notice above every screen ("anything you do now is not saved") |
| `UNSEALED`, or sealed storage that does not seal this key | **None. `AppServices.cloudAuth`, `cloudAccounts` and `cloudBackup` are null** | Settings shows the cloud accounts heading with `CLOUD_ACCOUNTS_UNAVAILABLE_UNPROTECTED` in place of the button, on a host that could otherwise sign in |

On the last row a credential document found in the clear in the host's store is removed (an erase, not a weakening: a run with no vault cannot use it, and the person signs in again on a run that has one). A value carrying the sealing prefix is left alone, because a later run that can open it must find it. **Not done:** a removed plain document's tokens are not revoked at the provider (there is no vault to read them through, and no such document is known to exist); the new string is English in all eleven locales until translated.

**The registrations are build inputs.** `:shared` writes `CloudAuthBuildConfig.kt` (generated, untracked) from Gradle properties, falling back to environment variables; a provider whose required values are not all set is null, and its sign-in fails with `NOT_CONFIGURED` naming it. Values are escaped into string literals. Required: Google `cloudAuth.google.clientId` and `.redirectUri` (optional `.clientSecret`, for a desktop-type client only); Microsoft `cloudAuth.microsoft.clientId` and `.redirectUri` (optional `.oneDriveTenant`, `.azureTenant`); CloudKit `cloudAuth.cloudKit.container`, `.apiToken` and `.signInCallbackUri` (optional `.environment`, `.baseUrl`). The environment names are `CLOUDAUTH_` plus the same words in capitals with underscores (for example `CLOUDAUTH_GOOGLE_CLIENT_ID`). The redirect address must match the host that runs it (the manifest's scheme on Android, `http://127.0.0.1:<port>` on a computer, `<origin>/oauth-callback.html` on the web): **one build has one value per provider**, so a build for several hosts needs a registration each, and nothing here picks the right one per host. **A client ID is not a secret** and is compiled into the app; a Google client secret for a desktop client is not one either (Google says so for installed apps), but a secret that is one must not be set here. What is public, what the build now refuses and what must be registered: §4c.13.1.

**Not done.** No screen lets the person sign in or out; the backup route (§4c.9) is the only use of an account to open an `ObjectStore`; no client is registered at any provider; the per-host redirect problem above; the shared, desktop and web changes compiled here and the shared desktop tests pass, but the Android and iOS changes were written without an Android SDK or a Mac and are first built by CI, and nothing ran on a device.

### 4c.8 The cloud accounts screen

**Where.** Settings, under "Cloud accounts", on a host where `AppServices.cloudAccounts` is not null (a host with both an HTTP transport and a launcher; the browser has neither a transport nor, so far, a way to finish a sign-in, so it shows no entry). `CloudAccountsModel` (`:shared`, `life.neurone.shared.cloud`) holds the state and the actions; `CloudAccountsScreen` draws it.

**What it shows.** One card per `CloudService`: its name, a state (signed in; not signed in; the provider ended the sign-in, so sign in again; not set up in this version of the app) and the buttons that state allows. Google Drive and Google Cloud Storage are separate cards because they are separate grants (§4c.1). A provider with no registration in this build shows "not set up" and no button, so the person is not sent to a browser for a sign-in that cannot start (`CloudAuth.isConfigured`). Amazon S3 has no browser sign-in: "Add access keys" opens a form with the access key ID in the clear and the secret key and session token masked.

**What it does not show.** Every outcome is a fixed kind (`CloudNoticeKind`) with a string of its own, so no token, no provider text and no exception message can reach the screen. Closing the browser says nothing. Signing out always removes the credential from this device; when the provider has no revoke call, or the call failed, the notice says so and points to the provider's own settings, because **the app's access at the provider is then still there** (Microsoft and Apple have no revoke call used here; an Amazon key stays valid until deleted at Amazon). Credentials that cannot be read are reported and left alone.

**Tests.** `CloudAccountsModelTest` (9) drives the model over a real `CloudAuth` with a stand-in provider and browser: the list, an unregistered provider, one account per service, cancel and every failure kind, sign in again, sign out with and without a revoke call, Amazon keys, an unreadable store, one action at a time. `CloudAccountsScreenTest` (6) renders the screen: what is offered follows the registrations, a sign-in shows its outcome and then offers sign out, the Amazon form (masking, Save needs both fields, Cancel drops what was typed, Save shows the outcome), and the Settings entry. Taking the registration check out of the screen makes four of them fail. A UI test of a button below the window must scroll to it first: the AWS card is the last, and a click outside the window hits nothing (found when a test waited for a Save that was never pressed).

**Strings.** 34 new keys (`CLOUD_*`), English in all eleven locales; the translations come only through the verified import (`CLAUDE.md` §17.7), so every other language reads English here until then. The six service names are brands and are marked as not to be translated.

**Not done.** No provider is registered, so every browser sign-in reads "not set up" and only Amazon S3 can complete; the screen has been drawn only by the JVM test renderer, not on a device; a backup destination from an account is §4c.9; the wording of the notices has had no review by a person who is not its author; accessibility (screen-reader order and labels beyond the button text) has not been examined.

### 4c.9 The backup route

**What is chosen.** On the backup and restore screens a row says where the backup is kept: this device (the default, and the folder or file choices as before) or one of the signed-in accounts that need nothing beyond the sign-in, namely Google Drive (its application data folder), OneDrive (its app folder) and iCloud (the build's container). The choice is one account id under `np.backup.cloud-account`, per install, sealed with the other keys and never moved in a migration. `AppServices.backupPlace` is the cloud place while a choice stands, so the backup, the restore and the automatic backup all use it.

**What a cloud place is.** `CloudStores.storeFor` gives the account's adapter from `:cloudstore`; the credential is `CloudAuth`'s lazy one, so every call asks for a token and gets a fresh one, and a store built when a screen opened is good an hour later. A refused sign-in comes back as a 401, which the flow reports as "route unavailable".

**It carries a backup and nothing else.** `CloudStores.routeFor` promises **no exclusive create** for every service: a migration relies on one (`SWR-MG-07`) and none has been checked against a real account (`SWR-MG-11` (contract) has no test), so the core withholds a cloud place from a migration and the screen says the place keeps the health-data backup only. Google Drive could not promise one in any case. The recordings in the [UHDR](GLOSSARY.md#uhdr) folder are **not** sent: every object crosses the store's calls whole, in memory, as hex, which is wrong for a recording (Gap 1, §2.2), so `MigrationPlace.carriesRecordings` is false for a cloud place and the backup and the restore both skip them.

**Choice and sign-in.** Signing out of the chosen account returns the backup to this device and drops the choice. A sign-in the provider ended does **not**: the place stays cloud, its calls fail with the sign-in status, and the row says to sign in again under Settings. Falling back to this device without a word would keep a backup where the person did not choose. An account whose sign-in was ended cannot be newly chosen.

**A service that goes silent** (`SWR-MG-21` (f)). A call that is not answered, whose answer stops part way, or whose answer is still coming, ends by the time its 120 s have passed and counts as no answer; the backup or restore then ends as it does with no network. The limit is kept by the platform's transport, so every other call of the app ends too (a sign-in's after 30 s, UC-113).

**Until 2026-12-28 this held only up to the answer's headers, on Android and on a computer.** What went wrong after them, while the body was still coming, ended nothing:

- **Android** (`OkHttpTransport`). OkHttp 4.12.0 calls back with the headers and only logs an error thrown while that callback reads the body (`RealCall.AsyncCall.run`), so neither a lost connection nor the time limit reached the caller. Such an error is now answered as no answer.
- **A computer** (`JdkHttpTransport`). The JDK client's own request timeout stops counting when the headers arrive. Measured on Java 17.0.7 with a limit of 2 s: a server that never answered was given up after 2.0 s, and one that stopped part way through its answer was still waited for after 12 s, when the measurement ended. The transport now holds the whole call to the limit, and cancels the exchange when it has passed. To stop waiting is not enough: the client then kept the connection and read on, all of a 64 MB answer that nobody waited for.

**Until 2026-12-31 iOS held it only against silence.** `IosHttpTransport` set `timeoutInterval` and `timeoutIntervalForRequest`, which start again whenever data arrives (Apple's pages, read 2026-12-28). Measured on an iOS 27.2 simulator with a limit of 1 s: a server that never answered, and one that stopped part way, were given up in time, and one that sent a byte every 100 ms was still waited for after 10 s, when the measurement ended. The transport now holds the whole call to the limit, as the computer's does, and cancels the task when it has passed. `timeoutIntervalForResource` was not used: it belongs to the session, and each call has a limit of its own.

**What the limit costs.** It covers the whole call on every platform, so a bundle that takes longer than 120 s to download, or to upload in one call, is neither restored nor kept. Until 2026-12-31 a slow download went on past the limit on iOS. How large a bundle is has not been measured (UC-115).

**Tests.** `CloudStoresTests` (4, `:cloudauth`): the routes, which services are offered, the account's token going to the service and a fresh one after expiry, a refused sign-in, iCloud's container. `CloudBackupTest` (6) and `CloudBackupRowTest` (3, `:shared`): the choice and its persistence, the route and the recordings flag, the recordings left off a cloud place, a choice refused, sign-out against an ended sign-in, `AppServices.backupPlace`, and the row. Taking out the recordings guard, or letting a choice outlive its account, makes tests fail.

**Not done.** Google Cloud Storage, Azure Blob and Amazon S3 are chosen with a name typed in (§4c.10). No provider is registered, so no browser sign-in completes in a real build and neither Drive, OneDrive, iCloud, Google Cloud Storage nor Azure Blob can be chosen yet; only Amazon S3 can. No adapter has run against a real account. The call timeout (120 s, `CloudStores.CALL_TIMEOUT_SECONDS`) has no measurement behind it (UC-115). A whole bundle goes through one call (Gap 1), so a very large one is untested. A direct upload-progress or cancel for a slow cloud backup is not built. Nothing ran on a device.

### 4c.10 Bucket and container backup places

**What is added.** Amazon S3, Google Cloud Storage and Azure Blob are chosen on the same row as the others (§4c.9). Choosing one opens a form: S3 asks for a bucket and a region, Google Cloud Storage for a bucket, Azure for a container (the sign-in names its storage account, §4c.20; an access signature's place asks for both, §4c.14). Nothing is chosen until Save, and Save is enabled only when every field has text. `CloudBackupModel.choose(accountId, values)` returns false, and changes nothing, for an account that is gone, one whose sign-in was ended, or a name `CloudStores.target` refuses.

**Why the names are checked.** A storage account becomes part of a host name (`<account>.blob.core.windows.net`), an S3 bucket usually does too, and a bucket or container goes into a path. A name with a dot, a slash, a question mark or an at-sign would change where a signed request goes. `TargetField` holds one pattern per kind (S3 bucket 3 to 63 of lowercase letters, digits, dots and hyphens; Google bucket up to 222 with underscores; S3 region such as `eu-west-2`; Azure account 3 to 24 lowercase letters and digits; Azure container 3 to 63 of lowercase letters, digits and single hyphens), and `storeFor` re-checks them, so a target built by hand is refused too. The patterns are this code's reading of the providers' rules, **not re-read against their pages**, except the Azure storage account's, which Microsoft's *Storage account overview* confirms (3 to 24 characters, numbers and lowercase letters only; read 2026-12-11, §4c.20); the provider refuses a name that matches and does not exist.

**What is built.** `GcsObjectStore`, `AzureBlobObjectStore` and `S3ObjectStore` for the named place, with the account's lazy token (or its AWS keys, signed by the Rust core through `NppsAwsSigV4`, the time from the host clock). A dotted S3 bucket is addressed by path because its name does not match the virtual-hosted TLS name. The name is kept as a JSON object of field to value under `np.backup.cloud-target`, per install, never moved in a migration, sealed with the other keys. If it is lost or unreadable the choice is dropped and the backup returns to this device.

**S3-compatible stores.** The S3 form has an optional endpoint. Empty means Amazon S3. A host (`s3.example.com` or `host:9000`, lowercase, at least two labels, no scheme, user, path or query) makes `S3ObjectStore` use `endpointHost`: HTTPS, path-style addressing, signed for the region the person typed (the pattern accepts `auto`, which some stores use). The place is shown by its host instead of "Amazon S3". The host is the person's choice and receives a signed request, never the secret key. **No such store has been contacted**, and some ignore `If-None-Match` and overwrite (the S3 adapter\'s note), another reason no cloud route promises an exclusive create. The account is still entered as "Amazon S3" keys; a store that wants another credential form is not covered.

**It is still a backup and nothing else.** The routes promise no exclusive create (S3 and Google Cloud Storage document one; neither has run against a real account), the recordings stay off, and the whole bundle crosses one call (Gap 1).

**Tests.** `CloudStoresTests` (6): the fields and the names refused, each store going to the named bucket or container with the right credential and the S3 signature, a dotted bucket, a store refused without a valid target. `CloudBackupTest` (7): the choice made only with a valid name and remembered, a lost name dropping the choice, the S3 place. `CloudBackupRowTest` (4): the form, Save disabled until typed, a refused name shown, a valid one chosen. One test found a real defect while writing it: the name was read before its decoder was initialised, so a remembered name always came back empty.

**Not done.** No adapter has run against a real account. Only S3 can be signed in to today, because no OAuth provider is registered. The patterns, except the Azure storage account's, are not checked against the providers. Amazon's China regions use another host and are not supported. S3-compatible stores (another endpoint) are not offered. Nothing ran on a device.

### 4c.11 Dropbox

**What is added.** `DropboxObjectStore` in `:cloudstore` (the app folder, through the HTTP API v2), `AccountFamily.DROPBOX` and `CloudService.DROPBOX` in `:cloudauth`, a `DropboxClientConfig` (app key and redirect, no secret) read from `CLOUDAUTH_DROPBOX_APP_KEY` and `_REDIRECT_URI` (or the Gradle properties `cloudAuth.dropbox.appKey` and `.redirectUri`), a card on the cloud accounts screen and a button on the backup row. Choosing it types nothing; it is a backup place like Google Drive and OneDrive (§4c.9): no exclusive create promised, so no migration, and no recordings.

**What it was checked against.** Dropbox's reference pages are script-rendered and could not be read as text, so the routes were read from Dropbox's public API definition (`dropbox/dropbox-api-spec`: `files.stone`, `users.stone`, `auth.stone`) and the OAuth flow, the hosts and the argument encoding from the official Python SDK (`dropbox-sdk-python`: `oauth.py`, `session.py`, `dropbox_client.py`), all on 2026-10-28. The first version was written from memory before that reading, and the reading changed it in four places: **listing needs `files.metadata.read`** (the first version did not ask for it, so a real account would have refused every list); **a create needs `strict_conflict: true`**, because `WriteMode` says that an existing file with identical contents is "no conflict" and nothing is written, so two identical claims would both have read as created; **the SDK reads the structured `error` object and not `error_summary`**, so the adapter now follows `error` (`path` / `reason` / `conflict` / `file`, `path` / `not_found`, `path_lookup` / `not_found`) and uses `error_summary` as the fallback; and **the upload limit is 150 MiB** (the spec's `upload` route and `payload_too_large`), not 150 MB. A team account's free space is its allocation less the team's own use. UC-116 is justified by that reading.

**Sign-in.** The authorization-code flow with PKCE against `www.dropbox.com/oauth2/authorize` and `api.dropboxapi.com/oauth2/token`, with `token_access_type=offline` so a refresh token comes back, `code_challenge` with `S256`, a `code_verifier` in place of any secret, and a refresh with `grant_type=refresh_token` and the app key (the SDK's `OAuthFlow` and `refresh_access_token`). The scopes are the ones the routes declare in the spec: `files.content.write` (upload, delete), `files.content.read` (download), `files.metadata.read` (list). **`account_info.read` is no longer asked for** (§4c.18 point 3): it is the scope of the space figure and also of the person's name and e-mail address, so the store reports its free space as unknown. Signing out gets a current access token, deletes the credential here, and then calls `auth/token/revoke` (no argument, authenticated with that token; it disables the refresh token too); the credential is gone whatever Dropbox answers, and a refresh Dropbox refuses leaves nothing to revoke with, which is reported as not revoked.

**Create-if-absent.** `files/upload` with `mode: add`, `autorename: false` and `strict_conflict: true`; a 409 whose `error` is `path` then `reason` `conflict` is read as "exists". Whether racing uploads are arbitrated atomically is not something the spec says, which is one more reason no cloud route promises an exclusive create.

**Not shown by the reading.** That a real server answers as the spec says; the HTTP statuses other than 409 (endpoint error) and 429 (rate limit) that the SDK treats specially; and whether the OAuth guide's prose differs from the SDK (the guide itself is script-rendered). The stand-in in `DropboxObjectStoreTests` is written from the same reading, so **a pass there shows agreement with the spec, not with Dropbox.**

**Tests.** `DropboxObjectStoreContractTests` (the shared contract suite) and `DropboxObjectStoreTests` (8) in `:cloudstore`; sign-in, scope, refresh and revoke tests in `CloudAuthTests`; Dropbox in `CloudStoresTests`' token test; one in `CloudBackupTest`. The cloud accounts screen tests were changed for a seventh card (a count, and scrolling to the Amazon form).

**Not done.** No Dropbox app is registered, so no sign-in completes. No upload session, so an object over 150 MiB is refused. Nothing contacted Dropbox, and nothing ran on a device.

### 4c.12 WebDAV

**What is added.** `WebDavObjectStore` in `:cloudstore` (files in a folder `neurone-backup` under a collection the person gives), `AccountFamily.WEBDAV` and `CloudService.WEBDAV`, `CloudAuth.addWebDavLogin` and `webDavLogin`, `WebDavAddress`, a WebDAV login form on the cloud accounts screen and a button on the backup row. It is a backup place like Google Drive (§4c.9): nothing to type when it is chosen, no exclusive create promised, no recordings. There is no provider to register: the login is typed, as Amazon keys are, so **it can complete today**.

**Read, not recalled.** The standards were read on 2026-10-28 (Dropbox's API definition was read the same day, §4c.11, after a first version written from memory): [RFC 4918](GLOSSARY.md#rfc-4918) (WebDAV; `PROPFIND` needs a `Depth` header and answers 207; `PUT` into a missing collection is 409; `MKCOL` is 201, or 405 on a mapped URL, or 409 for a missing parent; a deleted resource is then 404), [RFC 7231](GLOSSARY.md#rfc-7231) §4.3.4 (a `PUT` that creates answers 201, one that replaces 200 or 204), [RFC 7232](GLOSSARY.md#rfc-7232) §3.2 and §5 (`If-None-Match: *` makes the request conditional on there being no current representation and a false condition means the method is not performed, answered 412), [RFC 4331](GLOSSARY.md#rfc-4331) (`DAV:quota-available-bytes`, which a server may omit) and [RFC 7617](GLOSSARY.md#rfc-7617) (Basic credentials: UTF-8, no colon in the user name, no control character; its own example is a test).

**Create-if-absent.** `PUT` with `If-None-Match: *`: 201 is created, 412 is exists. **A 200 or 204 means the server replaced a file despite the condition**, which may have destroyed another writer\'s claim, so the store throws instead of answering. Whether a server evaluates the condition atomically against concurrent writers is not something the standards say.

**The address.** The password goes with every call, so the address must be `https`. `WebDavAddress.parse` refuses anything that could send a request somewhere other than the address typed (a user name in the address, a query or fragment, an [IPv6](GLOSSARY.md#ip-address) literal, a `.` or `..` segment also written percent-encoded, an encoded slash, a malformed `%`). The character sets are the author\'s (UC-117). A self-signed certificate fails the connection: the transport verifies certificates and there is no way to trust one.

**Reading the answer.** A small tolerant reader of the 207 reply (`DavXml`) matches `response`, `href`, `collection` and `quota-available-bytes` whatever namespace prefix the server uses, expands only the five predefined entities and numeric references, and never builds a document or looks at a DOCTYPE or an external entity.

**Transports.** `PROPFIND` and `MKCOL` are methods most HTTP clients do not name. OkHttp (Android), the JDK client (desktop) and `NSURLSession` (iOS) pass the method they are given; the browser has no transport. The Android and iOS paths are **not run** here.

**Tests.** `WebDavObjectStoreContractTests` (the shared contract suite) and `WebDavObjectStoreTests` (11) in `:cloudstore` against a stand-in server written from the RFCs (prefixes `D:`, `d:`, none, `ns0:`; full-URI hrefs; a server that ignores `If-None-Match`; a wrong login). `WebDavAuthTests` (5) in `:cloudauth`: the address, RFC 7617\'s example, the login kept and read at every call, the place. One model test, one backup test, one screen test in `:shared`.

**Not done.** No Nextcloud, ownCloud or NAS has been contacted; one open-source server (wsgidav) was run against in Rev 29 (§4c.16), which found the racing-`MKCOL` defect now fixed. No chunked upload (a bundle goes in one `PUT`, so a server\'s size limit is a failure). No locking, no `ETag` use. Nothing ran on a device.

### 4c.13 Registering the apps

**What this is.** Nothing here is registered with any provider, so every browser sign-in still reads "not set up" in a real build. Registering is the owner's, at each provider. This section says what to register for each platform and which build settings carry it, from what could be read on 2026-10-28, and marks what could not.

**The build settings** (a Gradle property, or the environment variable beside it; a provider with a required value missing is "not set up"):

| Provider | Required | Optional |
|---|---|---|
| Google | `cloudAuth.google.clientId`, `cloudAuth.google.redirectUri` | `cloudAuth.google.clientSecret` (a desktop-type client only) |
| Microsoft | `cloudAuth.microsoft.clientId`, `cloudAuth.microsoft.redirectUri` | `.oneDriveTenant`, `.azureTenant` |
| Dropbox | `cloudAuth.dropbox.appKey`, `cloudAuth.dropbox.redirectUri` | |
| iCloud | `cloudAuth.cloudKit.container`, `.apiToken`, `.signInCallbackUri` | `.environment`, `.baseUrl` |
| Android | | `cloudAuthRedirectScheme`, `cloudAuthRedirectHost`, `cloudAuthRedirectPath` |

Each platform is its own build with its own values, because the providers register a client per platform.

**Which redirect each platform can receive** (`RedirectRules`, SWR-MG-25):

- **A computer** receives `http://127.0.0.1:<port>`, the port being free when the person signs in. Google: create a **Desktop app** client (its page: "Set the application type to Desktop app"). Microsoft (redirect page, read): `http` is supported only for localhost; the port is ignored when matching a localhost address, so do not register two that differ only by port; `127.0.0.1` is preferred to `localhost`, and the portal's text box will not take an `http` loopback address, so it is added in the application manifest's `replyUrlsWithType`. Dropbox: register the address in the app's settings (**not read**).
- **Android** receives a custom scheme (`cloudAuthRedirectScheme`, default `life.neurone.app.oauth`) or an `https` App Link (`cloudAuthRedirectHost`, `cloudAuthRedirectPath`, default host `oauth.invalid`, which [RFC 6761](GLOSSARY.md#rfc-6761) reserves so it never resolves). **Google needs the App Link**: its installed-app page says "Custom URI schemes are no longer supported on Android and Chrome apps". An App Link needs a domain the owner controls and a `/.well-known/assetlinks.json` on it naming this app and its signing certificate, which Android checks before it hands the link over (Android's documentation, **not read here**). One `pathPrefix` serves all three providers, so register `https://<host><path>/google`, `.../microsoft` and `.../dropbox` if that suits. The build fails when a registered redirect begins with neither the scheme nor the App Link, with a message that says so.
- **iOS** receives a custom scheme only (`ASWebAuthenticationSession` here watches a scheme; `https` is refused). Nothing is added to `Info.plist`. Google's iOS client type uses the reverse client ID (`com.googleusercontent.apps.<id>:/...`), but the installed-app page also says custom schemes are no longer supported, so **whether Google accepts it for this flow is unconfirmed**. For Microsoft, its page says iOS apps that implement the OAuth protocols directly use the **Mobile and desktop applications** platform; whether it accepts a custom scheme there is **not stated on the page read** (it lists only `https` and loopback `http` as supported schemes).
- **The web** has no HTTP transport, so no sign-in (§4c.6).

**Per provider.**

- **Google.** One consent screen; the Drive scope is the non-sensitive application data one, the Cloud Storage scope is read-write. One client per platform. A Google grant covers one service's scopes, so Google Drive and Google Cloud Storage are two sign-ins.
- **Azure with a signature** needs no registration (§4c.14). **Microsoft.** An Entra app registered as a **public client** with no secret (the flow page: "Don't use the application secret in a native app"). Personal accounts for OneDrive (`consumers`), work or school for Azure (`organizations`). The redirect page says special characters `- ! $ ' ( ) , ;` are not supported in a redirect address and that query parameters are not allowed once personal accounts are signed in.
- **Dropbox.** A **Scoped access** app with the **App folder** access type, permissions `files.content.write`, `files.content.read` and `files.metadata.read` (not `account_info.read`, §4c.18), the redirect address registered, no secret (PKCE). The settings pages themselves were not read; the scopes are the ones the routes declare (§4c.11).
- **iCloud.** A CloudKit container, an API token made for it in the CloudKit Dashboard with the sign-in callback address set on that token (§4c.2). Not read this session. **Registering these does not make CloudKit available on Android, a computer or the web** (§4c.17).

#### 4c.13.1 What ships in the app is public (`SWR-MG-19` (m), `OI-PRIV-14`, 2026-11-18)

**Everything the build compiles in can be read out of the app by anyone who downloads it.** So nothing set through the build settings above may be a value whose secrecy something relies on. RFC 8252 §8.5 says the same of native apps: a secret statically included in an app distributed to many users is not to be treated as confidential (**cited from memory, not read**: RFC 8252 was not fetched on 2026-11-15 or 2026-11-18). Google's and Apple's pages were fetched and read on 2026-11-15 and are quoted below; the quotes were checked against the live pages again on 2026-11-20 and all still match. Per value:

| Build value | What it is | Rule |
|---|---|---|
| `cloudAuth.google.clientId`, `cloudAuth.microsoft.clientId`, `cloudAuth.dropbox.appKey`, `cloudAuth.cloudKit.container`, every redirect address | Public identifiers | Compiled in |
| `cloudAuth.google.clientSecret` | The value Google issues with a **Desktop app** client. Google issues none for an Android or iOS client. **It is public** (Google, *read 2026-11-15*, `developers.google.com/identity/protocols/oauth2/native-app`: "it is assumed that these apps cannot keep secrets (they are public clients)"; "Desktop apps are public clients and cannot keep secrets confidential." The token-exchange table lists `client_secret` as "Optional", and the refresh table adds that it "is not applicable to requests from clients registered as Android, iOS, or Chrome applications." The same page says "Always use PKCE (Proof Key for Code Exchange) when requesting authorization codes." On `developers.google.com/identity/protocols/oauth2`, *read 2026-11-15*: "(In this context, the client secret is obviously not treated as a secret.)", and of the Web application type, "Don't use this application type for any other application, such as native or mobile apps.") | Set only in the computer build. Sent only by a client whose redirect is `http://127.0.0.1:<port>` (`OAuthClientConfig.secretForTokenCalls`), and **the build fails** if it is set beside any other redirect, so it cannot be compiled into a phone build. **Never the secret of a confidential client** (a "Web application" or service-account client), and never reused for one: a client whose secret must stay secret is a different registration that no app build ever sees |
| `cloudAuth.cloudKit.apiToken` | A CloudKit **API token**. **Treated here as public** (design stance, not a statement Apple makes). Apple's CloudKit Web Services Reference, *read 2026-11-15* (archive page "Updated: 2016-06-13", `SettingUpWebServices.html`): the page says "Use an API Token from a website or an embedded web view in a native app, or when you need to authenticate the user"; the `ckAPIToken` query key is "An API token allowing access to the container. The `ckAPIToken` key is required."; of the other credential, "Use a server-to-server key to access the public database of a container as the developer who created the key." and "Protect your private key as you would an account password."; "If you use an API token to access a container, don't use a server-to-server key. If you use both methods, the request will fail."; "Some database operations require that users sign in using their Apple ID.", and the page's example request to `users/current` with only the API token is answered `AUTHENTICATION_REQUIRED`. **The page does not state in so many words that the API token is embedded in client code, nor whether the token alone can reach the private database;** that the person's private database opens only with the `ckWebAuthToken` their own sign-in returns (§4c.1) is this design's reading, not a quote | Compiled in. A CloudKit **server-to-server key** is the confidential credential: it is never set here, and `CloudKitConfig` has no field for one |
| Microsoft, Dropbox | Public clients with PKCE; no secret exists (§4c.11, above) | Nothing to set. If either console offers a secret, do not create one for these registrations |

**Client types that need no secret, per platform.** Android and iOS: Google's Android and iOS client types carry none, and Microsoft's and Dropbox's public clients carry none anywhere. A computer: Microsoft and Dropbox carry none; **Google's Desktop app client is the one case with an issued value**, covered by the row above. Google's native-app page does not mention a UWP client type (*read 2026-11-15*, re-checked 2026-11-20). A UWP client is not registered or built: the Windows project is build-only (`OI-UI-KMP-05`) and the computer app is the Compose desktop app, which signs in as a Desktop app client on Windows too.

**What must be registered** (none exists; no identifier is invented here; the owner creates each and supplies it through the build settings):

| # | Provider | Registration | For which build | Secret |
|---|---|---|---|---|
| 1 | Google | OAuth client, type **Desktop app** | Computer | The issued value, public (row above) |
| 2 | Google | OAuth client, type **Android**, with an `https` App Link redirect on a domain the owner controls | Android | None |
| 3 | Google | OAuth client, type **iOS** (whether Google accepts its custom scheme for this flow is unconfirmed, above) | iOS | None |
| 4 | Microsoft | One Entra app, **public client**, platform "Mobile and desktop applications", with each build's redirect | Computer, Android, iOS | None |
| 5 | Dropbox | One Scoped access app, App folder, PKCE, with each build's redirect | Computer, Android, iOS | None |
| 6 | Apple | A CloudKit container and an API token with the sign-in callback set on it | Every build that offers iCloud | The API token, public (row above) |

Whether Microsoft and Dropbox take one registration for all three builds or need one each was not read; "one build has one value per provider" (§4c.7) holds either way.

**Checking a registration.** With the values set, the cloud accounts screen stops saying "not set up" for that provider. A redirect the platform cannot receive keeps saying it, and the sign-in fails with NOT_CONFIGURED before a browser opens. Then sign in on a device; nothing here has been signed in to a real provider.

**Not done.** No registration, no domain, no `assetlinks.json`. The manifest filter and the Gradle check are not built here (no Android SDK) and are not tested by the suite; the check was run by hand with four property sets (none, a matching scheme, a mismatched scheme, a matching App Link). Microsoft and Dropbox redirect forms beyond the launchers' limits, Google on iOS, and the Dropbox and CloudKit consoles are unconfirmed, as marked above.

### 4c.14 Azure Blob with a shared access signature

**Why.** Azure with a sign-in (§4c.1) needs an Entra work or school account and an app registration, neither of which exists. A shared access signature (SAS) is made by the person in Azure and pasted in, like Amazon keys or a WebDAV login, so **it can complete in a real build today**.

**What it is.** The query string of a **service SAS on the container** (what Azure shows after the `?`), with the permissions the calls need, read from Microsoft's pages on 2026-10-28: Put Blob needs Create (`c`) or Write (`w`), and Write to overwrite; List Blobs needs List (`l`); Get Blob needs Read (`r`); Delete Blob needs Delete (`d`). The person makes it with `rcwdl`. `AzureSas.parse` refuses a token that lacks read, delete, list or create-or-write, one that names a blob (`sr=b`) and not a container, one with no or two `sig`, one with anything that is not part of a query string (a whole URL, a fragment, a space, a newline), and one whose `se` is already past. **Since §4c.18 (2026-11-18) it also refuses** a token with no `sr` (an account-wide one), with no `se` or one it cannot read, without `spr=https`, or with a permission beyond `rcwdl`. A signature that passes can still be wrong; Azure says so on the first request.

**How it is used.** `AzureBlobObjectStore` takes the signature from an `AzureSasProvider` at each call and appends it to the URL (`?` on a blob URL, `&` after a list's own query); no header carries it, and no `Authorization` header is sent. The account and container are named on the backup row, exactly as for Azure with a sign-in (§4c.10). The signature is a credential: it is sealed with the other cloud credentials, never shown, and the field it is pasted into is masked and emptied afterwards.

**What it cannot do.** Azure says a service or account SAS "will not be permitted" when Shared Key access is disallowed on the storage account (the Put Blob page), so an account that turned that off cannot use this. A signature cannot be revoked from the app; it lapses at its `se` or is rotated in Azure, and the app asks for a new one when it is past its expiry or Azure refused it. Like every cloud place it keeps the health-data backup only.

**Google Cloud Storage through the S3 form.** Built in §4c.15.

**Tests.** `AzureBlobSasContractTests` (the shared contract suite, over a stand-in that authorizes by `sig` and checks `sp` for each call) and `AzureBlobSasTests` (5) in `:cloudstore`; `AzureSasAuthTests` (4) in `:cloudauth`, which found that an expiry at the epoch itself read as "unknown"; one test each in `CloudAccountsModelTest`, `CloudBackupTest` and `CloudAccountsScreenTest`.

**Not done.** No Azure account has been contacted. No maximum SAS lifetime (§4c.18: the form says to choose a short one; a figure would have no derivation). No user delegation SAS (it needs an Entra sign-in). Nothing ran on a device.

### 4c.15 Google Cloud Storage with HMAC keys

**Why.** Google Cloud Storage with a sign-in (§4c.1) needs an app registration that does not exist. A Cloud Storage HMAC key pair is made by the person in Google Cloud and typed in like Amazon keys, so **it can complete in a real build today**. No new service or screen: the S3 form (§4c.10) with the endpoint `storage.googleapis.com` is the way in, and the backup row shows that host as its name.

**What Google's pages say** (read 2026-10-29: the signatures page, the XML API request-headers reference, Get Bucket, and the interoperability page):
- A signature with `x-amz-*` extensions and an HMAC key uses `AWS4-HMAC-SHA256`, service `s3`, request type `aws4_request`. For the location in the credential scope, "you can use any value"; the recommended one is the resource's location. So the region typed in the form is not checked by Google; `auto` is accepted by our pattern.
- Get Bucket takes `list-type=2`, `continuation-token` and `prefix`, and answers `IsTruncated` and `NextContinuationToken`, as `S3ObjectStore.list` expects.
- **`If-None-Match` is documented for GET and HEAD only.** For "only if the object does not exist" the reference gives `x-goog-if-generation-match: 0`, answered **412** when the object exists.

**What changed.** `S3ObjectStore` takes the header and value that make a create conditional (`createCondition`, default Amazon's `If-None-Match: *`). `CloudStores` gives it Google's pair when the endpoint is `storage.googleapis.com`. Without that, a create there would carry a header Google is not documented to read, overwrite an existing object and answer 200, so `createIfAbsent` would say "created" for a name already in use. The condition is among the signed headers.

**Not confirmed.** The payload hash: `S3ObjectStore` sends `UNSIGNED-PAYLOAD` in `x-amz-content-sha256`. Google documents `x-goog-content-sha256` (its value may be `UNSIGNED-PAYLOAD`) and says the header is required for signed requests, but the pages read do not say that `x-amz-content-sha256` is accepted in its place. If Google refuses it, the fix is a second header name. **Nothing was sent to Google.** Like every cloud place it is a health-data backup place only, with no exclusive create promised.

**Tests.** `GoogleStorageContractTests` (the shared contract suite, over a stand-in that honours only the Google condition and ignores `If-None-Match` on a PUT) and one `S3ObjectStoreTests` case (Google's condition is signed and works; Amazon's against the same server overwrites) in `:cloudstore`; one `CloudStoresTests` case in `:cloudauth` (the condition by endpoint).

**Not done.** No Google account contacted; no key-creation guidance in the app; no `x-goog-content-sha256` fallback; Google's own `GOOG4-HMAC-SHA256` signing is not implemented (the Rust signer is Amazon's).

### 4c.16 Run against server software

**What was done (2026-10-30).** The shared contract suite (`ObjectStoreContract`, the seven tests every adapter meets) was run against three pieces of real server software started locally, instead of the stand-ins written for each adapter: `wsgidav` 4.4.0 (WebDAV, Basic login), `Azurite` (Microsoft's Azure Blob emulator, with a service SAS made by the Azure SDK for Python for the container, permissions `rcwdl`) and `moto` 5.2.5 (an S3 server). The classes are `LiveWebDavContractTests` and `LiveAzureSasContractTests` (`:cloudstore`) and `LiveS3ContractTests` (`:cloudauth`, which needs the Rust signer). Each reads its server from environment variables (`NP_LIVE_WEBDAV_URL`, `NP_LIVE_AZURE_BASEURL`, `NP_LIVE_S3_ENDPOINT` and the others named in the files) and **skips when they are unset**, so they are not part of CI and a plain run reports them skipped. They speak plain `http` to a loopback address.

**What it found.**
- **A defect, fixed.** With 24 simultaneous first writes into a new folder, `WebDavObjectStore` threw when the racing `MKCOL` answered the losers with 500 (wsgidav raised the file-exists error as an internal error). RFC 4918 says 201 or 405; a server may do otherwise under a race. The store now writes again after any `MKCOL` answer except a 409 (a missing parent, where writing again cannot help) and fails only if the folder is still missing, reporting the `MKCOL` answer.
- **A server property.** wsgidav does not arbitrate racing `If-None-Match: *` creates: two of 24 won. This is a server, not the adapter, and it is what the WebDAV route's "no exclusive create promised" (§4c.12) is for; the live class sets `arbitratesRacingCreates = false` and checks only that some create won and the stored bytes are one writer's whole.
- **What passed.** Against Azurite, all seven tests with the SAS (including exactly one of 24 racing creates winning, a create over an existing blob refused, listing and delete); the same run with a changed signature fails, so the test does reach the server. Against moto, all seven, including the conditional create and the race.

**What it does not show.** These are emulators and open-source servers, not Azure, Amazon or a Nextcloud. Azurite and moto do not stand for the real services' limits, latency, consistency or error bodies. **moto does not check the request signature by default**, so the S3 run shows the requests, paging and conditional create work, not that Amazon's signature check accepts ours (the signer is checked against Amazon's published examples, `sigv4.rs`). The Entra-token path of the Azure adapter and Google Cloud Storage's `x-goog-if-generation-match` condition (§4c.15) were not run, because no local server stands in for them. A [MinIO](GLOSSARY.md#minio) binary was not used. Nothing ran on a device.

**To repeat it.** Start the server, set the variables, and run `./gradlew :cloudstore:cleanJvmTest :cloudstore:jvmTest --tests '*Live*'` (and `:cloudauth:jvmTest --tests '*LiveS3*'`). Gradle does not treat an environment variable as an input, so clean the test task first or a cached result is reused.

### 4c.17 CloudKit's callback is bound to its request, or CloudKit is not offered (`OI-PRIV-13`)

**The defect.** `cloudKitSignIn` took any address that began with the sign-in callback and kept the `ckWebAuthToken` in its query. Apple's flow has no `state` and no code to redeem with a verifier: the callback carries the credential itself. So whoever could deliver an address to the callback while a sign-in waited could hand in a token for an iCloud account of their own, and the person's backup would then go there (ciphertext, sizes and timing; that party could delete it or put an old one back). On Android the redirect activity is `BROWSABLE` on a custom scheme, so any app or page can send it an address; on a computer any page open in the browser can make it request the loopback path; on the web any page can open the callback page. §4c.3 said `state` and the PKCE verifier decided every answer, which was untrue for CloudKit.

**What `CloudAuth` does now** (`SWR-MG-19` (n)). A CloudKit sign-in runs only where the callback is bound to the request, one of two ways, and otherwise CloudKit reads as not configured and the sign-in fails with `NOT_CONFIGURED` before anything is sent or opened:

1. **The launcher is a `ConfinedCallbackLauncher`:** its answer can only be an address the browser session it opened was itself sent to. `IosAuthorizationLauncher` is marked so, because `ASWebAuthenticationSession` completes only when its own page is sent to the watched scheme. No other launcher is marked, and none of the others can be: an Android intent, a loopback listener and a `BroadcastChannel` all take an address from outside the sign-in page.
2. **A per-request nonce:** `CloudKitConfig.callbackNonceParameter` names a query parameter; `CloudAuth` adds it to Apple's sign-in address with 16 random bytes from the Rust core (as the OAuth `state` is; RFC 6749 §10.10), and takes a callback only if it carries the same value, checked before the token is read. A callback with no nonce, a wrong one or an earlier request's is `STATE_MISMATCH` and stores nothing. **The parameter is null by default and no build setting carries it**, because nothing shows Apple returns one (below).

The callback must also be the registered address followed by nothing, `/`, `?` or `#`; beginning with it is not enough. The same holds for the OAuth redirect.

**What could and could not be verified.**

- **Read (2026-11-18):** Apple's "Setting Up Web Services" page of the CloudKit Web Services Reference (Documentation Archive, "Updated: 2016-06-13"). It says the callback is set on the API token ("In the Sign In Callback field, choose `http://` and enter a custom URL") and that "the `ckWebAuthToken` string is passed to the custom URL, as in `https://[my-callback-url]/?ckWebAuthToken=[Web Auth Token]`". **It documents nothing else on the callback, and nothing about a query, path, fragment or any value of the caller's being returned.** So route 2 is built and tested against a stand-in and **cannot be shown to work against Apple**; a parameter Apple drops makes every sign-in fail, never succeed unbound. The same page marks `users/current`, which the sign-in probe calls, as deprecated in favour of `users/caller`; not changed here.
- **Not read:** the CloudKit JS pages (the fetch returned only a title). The same Apple page describes a second delivery, with no callback address set: the sign-in window posts the token to the page that opened it (`window.addEventListener('message', ...)`). A page can check the origin and source of such a message, so that may be a bound route **for the web host only**; it was not examined, and the web has no transport (§4c.6).
- **Not run:** anything against a real CloudKit container or account; none is registered. The adapters and the sign-in were written from documentation.
- **Not compiled, not run:** `IosAuthorizationLauncher`, including the one-line mark. That the session confines the callback is Apple's description of `ASWebAuthenticationSession`, recalled and not re-read in this session, and not tried on a device. CloudKit cannot complete on iOS today in any case: the launcher refuses an `https` callback (§4c.4) and whether a token's callback may be a custom scheme is not documented.
- **The native framework** (CloudKit on an Apple host, which needs no web sign-in) is not built; it would be the route that needs none of the above.

**What this narrows.** CloudKit was "not set up" in every real build already (no container). After this change it stays so on Android, the desktop apps and the web even with a container registered, until a bound route is shown there (`OI-PRIV-18`). Nothing that worked is removed, and no protection is lowered (`CLAUDE.md` §23).

**The second finding.** `codeFrom` read `error` before it checked `state` and put the provider's text in the exception, and the loopback listener took the first request for the redirect's path as the answer, so any page could end a sign-in and choose the text of the failure. `state` is now checked first, the error is one of eight fixed kinds, and a launcher told what the answer looks like does not take an address without this request's `state` (§4c.1, §4c.5). `CloudAuth` still checks the address it is handed, so a launcher that does not filter (iOS, the web's wrapper) is no less safe, only easier to interrupt. Not changed: the token endpoint's own `error` code is still quoted in an exception message; it arrives over TLS from the provider, and `SWR-MG-20` keeps exception messages off the screen.

Tested (`:cloudauth:jvmTest`): a CloudKit callback with no nonce, a wrong nonce, an earlier nonce or a look-alike address is refused and nothing is stored; a host with neither binding sends nothing and opens nothing; `state` before `error`, and the error text not quoted; the listener (real sockets) and `ExternalBrowserLauncher` stay waiting past a forged request.

### 4c.18 Accepting and sending no more than is needed (`OI-PRIV-15`, 2026-11-18)

The privacy review of `common/` (GitHub #885) reported six ways the cloud code accepted or sent more than a backup needs. Each was checked against
the code and against the provider's own page before it was changed. `SWR-MG-30` (`NP-SW-001` §6.3.7) is the requirement; its parts (a) to (f) are
the six points. **Nothing here contacted a provider:** the tests run against the stand-ins, altered to answer what a real service never would.

| # | Finding, as verified in the code | What the provider's page says (read 2026-11-18) | What changed |
|---|---|---|---|
| 1 | `AzureSas.parse` checked `sr` only when present, so a signature with none (an account SAS) passed; a missing or unreadable `se` was stored as 0, which the provider read as "never expires"; any extra `sp` letter passed; `spr` was not looked at. **Confirmed.** | *Create a service SAS* (article date 2026-10-30): `sr` is "required" for Blob Storage and `c` is a container; `spr` is `https,http` or `https`, "The default value is `https,http`"; `se` is "Required", omitted only when a stored access policy holds it; container permissions are `r a c w d x l f m e o p i`. *Create an account SAS* (2024-11-22): an account SAS carries `ss` and `srt`, and its table has no `sr`. | Refused: no `sr` or one that is not `c`; `ss` or `srt`; `spr` other than exactly `https`; no `se`, an unreadable one, two, or one already past; any letter beyond `rcwdl`, or one twice. A stored signature is parsed again at every call, so one kept by the looser check reads as needing a new one. A signature whose expiry is in a stored access policy (`si`) is refused too, because the expiry cannot be known here. |
| 2 | `OneDriveObjectStore.list` followed `@odata.nextLink` with the bearer token wherever it pointed; `uploadUrl`, the download `Location`, Drive's session `Location` and CloudKit's asset `url` and `downloadURL` were used with no check of the scheme. **Confirmed.** | Graph paging (2025-04-02): "Use the entire URL in the `@odata.nextLink` property"; the example is on `graph.microsoft.com`, and the page does not say the host is fixed. createUploadSession (2025-10-15) and driveItem content (2024-06-12): the examples are `https://sn3302.up.1drv.com/...` and `https://b0mpua-by3301.files.1drv.com/...`, **no host is documented**, and neither wants an `Authorization` header. Drive upload guide: the example session URI is on `www.googleapis.com`; the page does not promise that host. CloudKit archive (2016-06-13): the upload URL is the placeholder `[ASSET_UPLOAD_URL]`, `downloadURL` has no example. | One check, `serverUrl`: `https` everywhere; `@odata.nextLink` also only under the store's own Graph address (the one address that is sent the token). **No upload or download host is pinned**, because none is documented and a pin taken from an example would break on the next data centre. CloudKit's sign-in page (`redirectURL`) is opened only when `https`. A failing reply is a `CloudStoreException` that does not hold the address. |
| 3 | `CloudService.DROPBOX` asked for `account_info.read`; only `DropboxObjectStore.freeSpace` used it; `CloudAuth`'s header says identity is never requested. **Confirmed.** | `users.stone`: `get_space_usage` has `scope = "account_info.read"`, and so does `get_current_account` (the person's account information). No other route in the files read returns the space. Whether Dropbox grants that scope regardless could not be read (the developer pages are script-rendered or did not resolve). | The scope is dropped. `freeSpace()` is null and sends nothing; unknown space passes the storage check (`OI-UI-KMP-11`, §7.11). |
| 4 | A sign-in with `replacing` overwrote the stored refresh token and revoked nothing; `CredentialStore.clear()` revoked nothing, and the erase removed the credentials without asking any provider; Microsoft sign-out answers "not available"; OneDrive and Dropbox deletes stay recoverable. **Confirmed.** (Nothing called `clear()`.) | Google's installed-app page: a revoke takes an access or refresh token, 200 on success, and "Revocation removes all OAuth 2.0 scopes previously granted to a project". Dropbox `auth.stone`: `token/revoke` "Disables the access token used to authenticate the call" and its refresh token. Microsoft's authorization-code and refresh-token pages: no call by which a client ends a refresh token; a user or admin revokes. Graph delete (2025-06-18): "moves the items to the recycle bin". Graph `permanentDelete`: least permission `Files.ReadWrite`, **not** `Files.ReadWrite.AppFolder`. Dropbox `files.stone`: `permanently_delete` is "only available for Dropbox Business apps". | **Replace:** the earlier grant is revoked **before** the browser opens (afterwards could end the new grant, given Google's wording); when the provider confirms, the dead tokens are dropped and the account reads as needing sign-in until the new one completes. **Erase:** `CloudAuth.signOutAll` reads the accounts, deletes them, then asks each provider; `EraseDeviceModel` calls it first. **Told to the person:** a notice when a replaced or erased credential may still work at the provider, and a note on a signed-in OneDrive or Dropbox card that a deleted backup stays among the service's deleted files. Permanent delete is not built: on OneDrive it needs the whole drive, on Dropbox a Business app. |
| 5 | `CloudKitObjectStore` puts `ckAPIToken` and `ckWebAuthToken` in the query and `AzureBlobObjectStore` the signature, as the providers require; nothing said a transport may not log an address. **Confirmed.** No transport logs one, but OkHttp's own exception for a malformed address quotes it, and `OkHttpTransport` let it out. | Not a provider question. | A contract line on `HttpTransport`; a shared check (`theRequestUrlIsNeverLoggedOrSurfaced`) run by the desktop, Android and live-test transports; `OkHttpTransport` now answers a malformed address with no answer. |
| 6 | `LiveS3Tests` rewrote `https` to `http` for whatever host `NP_LIVE_S3_ENDPOINT` named and sent signed requests there; `LiveServerTests` sent a WebDAV password or a signature to whatever `http` address its variables named. **Confirmed.** | Not a provider question (`CLAUDE.md` §23). | `LiveEndpoints`: plain `http` only to `localhost`, `127.x.y.z` or `::1`, with no name resolved; `https` to any host. The transports refuse before sending, and each suite checks its variable first. A variable naming another host **fails** the test. No test was deleted or skipped. |

**Lifetime of a signature.** Microsoft's page says "We recommend that you keep the lifetime of a shared access signature short" and gives no figure
for current versions. No maximum is enforced, because a figure would be a threshold with no derivation (`CLAUDE.md` §19); the form's note tells
the person to choose a short expiry and that the signature cannot be cancelled from the app. **Register (§19): no new constant, so no row.**

**What a pass does not show, and what is left** (`OI-PRIV-15`):

- No provider was contacted, so every "refused" above is this code's refusal of a stand-in's reply.
- `se` is read in the forms Microsoft's "Formatting DateTime values" page lists (a date alone, or a date and time with or without seconds, with `Z`, an offset or nothing); anything else is refused, not misread.
- `OkHttpTransportTest` was written with no Android SDK in the session and not run then; **it ran on 2026-11-19** (CI job "Gradle unit tests (:core + :app)", `:app:testDebugUnitTest`, passed on the head of #891). The iOS transport (`IosHttpTransport`) has no test of the contract line: it answers a malformed address with no answer and writes no log, by reading. **Since §4c.19 (2026-12-11) it has one** (`IosHttpTransportTest`). The web app has no transport.
- The transport check sees the console and `java.util.logging`. It cannot see another logging library or a file.
- An erase in a **locked** run works on the raw store and cannot read the credentials, so it revokes nothing and has nothing to tell the person.
- Google's wording suggests that revoking one grant ends the others of the same Google account and project (a person signed in to both Google Drive and Google Cloud Storage). That account would then ask for sign-in again. Not tested against Google.
- `OneDriveObjectStore` fails a list whose next page is not under its Graph address. Microsoft does not promise that host, so a real account could show this as a failed list; it has not been tried.
- Three new strings and two reworded ones are English in all eleven locales until translated.

**Tests.** `:cloudauth`: `AzureSasAuthTests` (2 new, 1 rewritten), `CloudRevocationTests` (8), `PlainHttpTransportTests` (1). `:cloudstore`: `ServerUrlTests` (6), `LiveEndpointsTests` (2), `LiveJdkTransportTests` (1), one in `DropboxObjectStoreTests`. `:desktop` and `:app`: one each in the transport tests. `:shared`: two in `CloudAccountsModelTest`, one in `EraseDeviceTest`.

### 4c.19 The rest of `OI-PRIV-15`: findings L1 to L5 and the iOS transport (2026-12-11)

`NP-PRIV-ANALYSIS-007` (2026-11-21) added five findings, L1 to L5, to `OI-PRIV-15` as its points (vi) to (x), and point (ii) asked for a
test of the iOS transport. Each finding was checked against the code first, and all five were as reported. `SWR-MG-30` gains parts (h) and
(i), its parts (c) and (d) say more, and `SWR-MG-25` (a) and `SWR-MG-19` (h) now name `127.0.0.1` only. **No provider was contacted:** the
tests run against stand-ins, and the pages below were read on 2026-12-10.

| # | Finding, as verified in the code | What the page says (read 2026-12-10) | What changed |
|---|---|---|---|
| (vi) L1 | `OneDriveObjectStore.freeSpace` fetched `/me/drive` with no `$select`, and the reply carries the drive's `owner` (a display name and an id). **Confirmed.** | Graph *Get drive* (2026-05-06): "These methods support the `$select` query parameter to shape the response"; its sample reply holds `id`, `driveType`, `owner` and `quota`. The *drive* resource (2026-04-18): `owner` is "The user account that owns the drive". | The call asks for `$select=quota` only. The stand-in answers a request with no `$select` with the whole resource, owner included, and the test fails if one is made. |
| (vii) L2 | Google Cloud Storage asks for `devstorage.read_write` and Azure for `https://storage.azure.com/user_impersonation`, and neither the document nor the screen said how far they reach. **Confirmed.** | Google's Cloud Storage OAuth scopes page (undated): the read-write scope "Allows access to read and change data", and every scope listed is for the account, none for one bucket. Microsoft's *Authorize access to blobs using Microsoft Entra ID* (2026-05-09): what a signed-in person reaches is decided by their Azure roles, assigned anywhere from one container up to a management group. | Stated in §4c.1 and on the two cards, before the person signs in and while they are signed in: the sign-in reaches every bucket in every project the Google account can reach (an employer's included), or every storage account the work or school account can reach. Each card names the route that reaches one only: an HMAC key of a service account that can reach one bucket, typed in as Amazon S3 keys with the endpoint `storage.googleapis.com` (§4c.15), or a container's access signature (§4c.14). Two new strings, English in all eleven locales until translated. |
| (viii) L3 | `signOut` and `signOutAll` deleted the credential and then asked the provider once, so a revocation that got no answer was never asked again and the grant stayed live. **Confirmed.** | Google's installed-app page: a revocation answers 200, and "Revocation removes all OAuth 2.0 scopes previously granted to a project". Dropbox `auth.stone`: `token/revoke` is authorized by the access token it ends. [RFC 9110](GLOSSARY.md#rfc-9110) §15.5.9 (408) and [RFC 6585](GLOSSARY.md#rfc-6585) §4 (429) are answers that say to try again. | A **pending revocation**, described below. |
| (ix) L4 | `JdkHttpTransport` defaulted to `httpsOnly = false` and sent `http`; `CloudKitConfig.baseUrl` was never checked, and the CloudKit calls carry `ckAPIToken` in their query; `webDavLogin` used the stored address without checking it again. **Confirmed.** | Not a provider question (`CLAUDE.md` §23). | `JdkHttpTransport` sends `https` only and has no switch; the shared contract check runs against an internal variant that also reaches a literal loopback address (`127.x.y.z`, `::1`), never a name, for tests only (`SWR-MG-30` (f)). A CloudKit container whose address is not `https://` and a host reads as not set up and sends nothing, and the build fails when its configuration names one. `webDavLogin` runs `WebDavAddress.parse` again at every call; a stored address that fails reads as needing sign-in, and the failure names neither the address nor the password. |
| (x) L5 | A `localhost` redirect was accepted by `RedirectRules` and by the listener, which binds the IPv4 loopback address only. **Confirmed.** | RFC 8252 §7.3 writes loopback redirects with the IP literal (`http://127.0.0.1:{port}/{path}`); §8.3: "the use of localhost is NOT RECOMMENDED". | Only `http://127.0.0.1:<port>` is a computer's redirect: `localhost`, `[::1]` and every other `127.x` address are refused, and so is a request whose `Host` is not `127.0.0.1:<port>`. The build's check of the Google desktop registration takes the same address only. |
| (ii) | `IosHttpTransport` had no test of the contract line (`SWR-MG-30` (e)). | Not a provider question. | `IosHttpTransportTest` (`iosTest`; `kotlin-ios-ci` runs it on a simulator, and it passed on an iOS 27.2 simulator here on 2026-12-11): an address `NSURL` refuses, a scheme the session has no protocol for, and a loopback port nothing listens on (over `https` and over `http`) are each no answer and no exception, and nothing written to the standard output or error holds the address or the header that carried a marker. |

**The pending revocation** (`SWR-MG-30` (d)). It holds what a revocation needs and nothing else: for Google the refresh token, or the
access token and its expiry when there is no refresh token; for Dropbox all three, because its revoke call is authorized by an access
token, refreshed when the kept one has expired. Microsoft and Apple have no revoke call used here, and typed keys (Amazon, WebDAV, an
Azure signature) have nothing at a provider to end, so they keep none.

- **Sealed, and never lost between two saves.** It is a list in the same document as the credentials (`np.cloud.accounts`), written in the
  same save that removes the account or replaces its tokens, so no crash can leave the account gone and the grant unrecorded. Every other
  save of the document keeps it.
- **Asked again** after a sign-out's own attempt, before any OAuth sign-in opens the browser, at every launch, at the unlock on an install
  with the [presence gate](GLOSSARY.md#presence-gate) on (a locked launch cannot read the sealed document, so it sends nothing), and when the accounts screen opens.
  The triggers are events, not a clock: no retry interval and no attempt limit is set, because neither would have a derivation (§19).
- **Dropped** on 200, or on a refusal: any 4xx but 408 and 429, which says the token is already dead. **Kept** on no answer, 408, 429, a
  5xx, or any other status. Dropbox's refresh refused is a refusal; a refresh that got no answer keeps the record.
- **A Google record waits while a Google grant is live.** Google's revocation "removes all OAuth 2.0 scopes previously granted to a
  project", so asking about an old Google Drive grant could end the person's current Google Cloud Storage grant, or the new grant that
  replaced it. It goes with the next Google sign-out, or once no live Google grant is held. A Dropbox record never waits.
- **An erase asks once about every pending record and keeps none,** whatever the answers (`SWR-MG-17`: an erase leaves nothing the app
  kept). The person is told, as before, when access may remain.
- **One pass at a time.** A sign-out, a replacing sign-in, an erase and a retry take the same lock, so no record is asked about twice at
  once, and an unreadable store sends nothing and is not replaced.

**Register (§19): no new constant, so no row.** The statuses are the RFCs'; the 15-second connect timeout of the computer's transport was
there before and is unchanged.

**What a pass does not show, and what is left** (`OI-PRIV-15`):

- No provider was contacted, so every answer above is a stand-in's.
- The Google wait rule rests on Google's wording; whether a revocation of one Google grant ends another of the same account is still not
  tested against Google (`OI-PRIV-15` (iv)).
- On a run that holds the credentials in memory (`LOCKED`, §4c.1), a pending revocation made during the run goes when the app closes.
- Microsoft's page also names each storage account's own resource (`https://<account-name>.blob.core.windows.net`) besides
  `https://storage.azure.com/`. This was left as a question for the principal, who chose on 2026-12-11 to pursue it: the Azure sign-in now
  asks for one storage account (§4c.20).
- Apple's App Transport Security pages are drawn by a script and could not be read, so whether iOS refuses plain `http` to an IP literal
  by default is not established, and Android's refusal from target API 28 is the platform's rule. The principal asked on 2026-12-11 for a
  check of their own: `IosHttpTransport` and `OkHttpTransport` now send `https` only whatever their system allows (§4c.20).
- The iOS check sees the standard output and error, not the system's unified log.
- Two new strings are English in all eleven locales until translated.

**Tests.** `:cloudauth`: `PendingRevocationTests` (10), `PlainHttpBelowTheAdaptersTests` (2), one new in `RedirectRulesTests`, and three
changed in `LoopbackAuthorizationLauncherTests`, one of which now sends an over-long request of exactly the listener's limit (a longer one
left bytes unread, and the reset that closing then sends could drop the 431 before it was read, on macOS). `:cloudstore`: one in
`OneDriveObjectStoreTests`. `:desktop`: `JdkHttpTransportHttpsOnlyTest` (2). `:shared`: `PendingRevocationWiringTest` (2), one in
`CloudAccountsModelTest`, two in `CloudAccountsScreenTest`, and `IosHttpTransportTest` (1, iOS simulator).

### 4c.20 Azure Blob for one storage account, and `https` only in every app transport (`OI-PRIV-15` (vii), (ix); 2026-12-11)

The [pull request](GLOSSARY.md#pull-request) for §4c.19 asked the principal two questions, and the principal answered both on 2026-12-11: pursue the narrower
Azure sign-in, and give the iOS and Android transports their own `https`-only check. `SWR-MG-30` gains part (j), and its parts (h) and (i)
change. **No provider was contacted**, and the pages below were read on 2026-12-11 (the date beside each is the page's own).

**What Microsoft's pages say about one storage account.**

| Page | What it says | What it decides here |
|---|---|---|
| [Authorize access to blobs using Microsoft Entra ID](https://learn.microsoft.com/en-us/azure/storage/blobs/authorize-access-azure-active-directory) (2026-05-09) | A token may be asked for one of two resources. `https://<account-name>.blob.core.windows.net` gives a token "for authorizing requests to the specified account and service only". `https://storage.azure.com/` gives one for any storage account. | The sign-in asks for the first. |
| [BlobAudience](https://learn.microsoft.com/en-us/dotnet/api/azure.storage.blobs.models.blobaudience) (2026-11-23) | Microsoft's own client library has the same two audiences: the default, `https://storage.azure.com`, for any storage account, and an account audience for one account and service only. | The two resources are the ones Microsoft's own library uses. |
| [Scopes and permissions](https://learn.microsoft.com/en-us/entra/identity-platform/scopes-oidc) (2026-12-05) | A scope is the resource's identifier with the permission appended to it. A `/.default` scope cannot be combined with named permissions in one request. | The scope is `https://<account>.blob.core.windows.net/user_impersonation`, with `offline_access` beside it as before. |
| [Storage account overview](https://learn.microsoft.com/en-us/azure/storage/common/storage-account-overview) (2026-10-16) | A name is 3 to 24 characters, numbers and lowercase letters only; the Blob endpoint is `https://<storage-account>.blob.core.windows.net`. | The existing pattern (`TargetField.STORAGE_ACCOUNT`) is now read on the page. |
| [Refresh tokens](https://learn.microsoft.com/en-us/entra/identity-platform/refresh-tokens) (2026-12-10) | A refresh token is bound to the user and the client, and is not tied to a resource; it can get access tokens for any resource the client is permitted. | **The narrowing covers the access tokens, not the refresh token** (below). |

**What is built.**

- **The person names the storage account before the browser opens.** The Azure card's Sign in opens a field for it, and its own Sign in
  is enabled only for a name of Microsoft's form. A name is never changed to fit: one in capitals is refused, not lowered. `CloudAuth.signIn`
  checks the name again and refuses anything else, and a name given for any other service, before it opens anything or sends anything.
- **The sign-in, its token exchange and every refresh ask for that account only**
  (`CloudAuth.azureScope`): `https://<account>.blob.core.windows.net/user_impersonation offline_access`. Nothing asks for
  `https://storage.azure.com/` any more.
- **The name is kept with the account,** sealed in `np.cloud.accounts` like the rest (`perInstall`, never moved in a migration), and shown on
  the card. Signing in again starts from it, and the person may give another.
- **The backup place asks for the container only,** and the store goes to the sign-in's account whatever a kept place names. A place kept
  from before also names a storage account; that name is not read.
- **A sign-in kept from before names no account, and is never used.** It reads as needing sign-in, and its token is neither sent nor
  refreshed. The backup row says the account must be signed in again, and signing in again asks for the name. So does a stored name that
  is not one. Microsoft has no revoke call used here, so, as for any Microsoft sign-in replaced, the person is told the earlier one may still
  work (`SWR-MG-30` (d)).

**What is not established.**

- **The scope string has not been tried against Azure.** No page read shows `https://<account>.blob.core.windows.net/user_impersonation`.
  It is the documented scope format applied to the documented resource. Whether Microsoft Entra issues a token for it to this public client,
  and what the consent page shows, is known only when a sign-in runs against a real tenant. If Entra refuses it, nothing is kept: a refusal
  sent back to the app reads as a sign-in that did not finish, and an error Entra shows on its own page ends when the person closes it,
  which the app treats as any closed sign-in, saying nothing. **It never falls back to the scope that reaches every storage account.**
- **No page read says Azure Storage refuses a token issued for another account.** That is what holds the narrowing in place. It is the
  documented meaning of "the specified account and service only", not something measured.
- **The refresh token is not narrowed.** It is bound to the person and the app, not to a resource, so the one kept could get a token for any
  storage account the person can reach. The app asks for no other, and the refresh token stays sealed at rest (`SWR-MG-16`). Anyone who took
  it from the vault would not be limited to one account.
- **Within the account, every container the person's roles allow.** One container only is still an access signature (§4c.14), which is
  why the card still names that route.

**`https` only in the iOS and Android transports.** `OkHttpTransport` (Android) and `IosHttpTransport` (iOS) now refuse any scheme but
`https`, as `JdkHttpTransport` does (§4c.19 (ix)). The refusal comes before they connect or look up a name, so a refused request is
null and nothing is sent. What the system would allow no longer decides it: not Android's cleartext refusal from target API 28, which a
network security configuration can change, and not App Transport Security, which an `Info.plist` key can.

- Android's transport has the same internal test variant as the computer's: plain `http` to a loopback literal only. The test for "is it a
  loopback literal" is now one function in `common/cloudstore` (`isLoopbackLiteral`), used by every transport. It is stricter than the
  computer's former copy: it also refuses `127.1`, `127.0.0.01` and other spellings some parsers read as a loopback address and others as a
  name to look up. iOS has such a variant since 2026-12-31, internal to `:shared`, for the checks of a call's time limit (§4c.9).
- Both JVM transports run one set of checks, `HttpsOnlyChecks` (`common/cloudstore` tests, beside `HttpTransportChecks`). A plain listener on
  127.0.0.1 counts what reaches it, so a refusal is shown by nothing arriving. The iOS test uses a socket listener on 127.0.0.1. Its
  control, the same request over `https`, does connect, so a plain request that had been sent would have been seen.
- **Each test fails without its check.** With the check taken out for one run on 2026-12-11, the Android test's plain requests were
  answered. On an iOS 27.2 simulator all three plain requests reached the listener (`http://127.0.0.1`, the same in capitals, and
  `http://localhost`). Nothing else in the test process refused them. That process is not the app and has none of its App Transport
  Security settings, so this shows the test can fail. It does not show what App Transport Security does for the app.

**Register (§19): no new constant, so no row.** The storage account rule is Microsoft's, cited above, and the scope's format is
Microsoft's.

**Tests.** `:cloudauth`: `AzureOneAccountSignInTests` (5), with one test in `CloudAuthTests` and two in `CloudStoresTests` changed for the
named account and the container-only place. `:cloudstore`: `LoopbackLiteralTests` (1). `:desktop`: `JdkHttpTransportHttpsOnlyTest` (2, now the shared checks).
`:app`: `OkHttpTransportHttpsOnlyTest` (2). `:shared`: one new test each in `CloudAccountsModelTest`, `CloudAccountsScreenTest` and
`IosHttpTransportTest` (iOS simulator). Three new strings and one changed are English in all eleven locales until translated.

## 5. To close #566

**The current list is §7.9.** The table below is the list as it stood at Rev 29; the Azure consistency read in its second row was closed on 2026-11-11 (§7.4).

| Step | Needs |
|------|-------|
| Contract test per provider, including two simultaneous claim writes: documentation says what a provider promises, not that it keeps it | Test accounts at each provider; requirement rows first (CLAUDE.md §21, §18) |
| Close the open reads: OCI failure status and concurrent behaviour; Azure consistency; OneDrive simple upload with `conflictBehavior` and its consistency; Drive duplicate-ID behaviour; CloudKit native create-if-absent and web reach (§3.3) | The OCI API reference (script-built page), or a live test |
| Confirm consumer storage for AWS and Oracle Cloud (§3.2) | Provider pages |
| Decide Gaps 1 to 6 (§2.2) | Principal / Software Engineering |
| Check provider terms and app-store rules on what an app may store and how it signs in | Unchecked |
| Decide build or adopt from §4a; the host measurements are in §4a.5, the device and run-time ones are not. A SOUP record per library adopted | Evaluated and measured on the host (§4a), decision pending |
| Register any constant introduced without a derivation (CLAUDE.md §19) | UC-112 and UC-113 (§4c) |

## 6. Sources

Pages read on 2026-10-27 (dates in §3 are the pages' own):

- [S3: conditional writes](https://docs.aws.amazon.com/AmazonS3/latest/userguide/conditional-writes.html)
- [S3: user guide, data consistency model](https://docs.aws.amazon.com/AmazonS3/latest/userguide/Welcome.html)
- [Azure: specify conditional headers for Blob operations](https://learn.microsoft.com/en-us/rest/api/storageservices/specifying-conditional-headers-for-blob-service-operations)
- [Azure: Put Blob](https://learn.microsoft.com/en-us/rest/api/storageservices/put-blob)
- [Azure: storage redundancy](https://learn.microsoft.com/en-us/azure/storage/common/storage-redundancy)
- [Cloud Storage: request preconditions](https://docs.cloud.google.com/storage/docs/request-preconditions)
- [Cloud Storage: consistency](https://docs.cloud.google.com/storage/docs/consistency)
- [OCI: Object Storage overview](https://docs.oracle.com/en-us/iaas/Content/Object/Concepts/objectstorageoverview.htm)
- [OCI: Python SDK `ObjectStorageClient`](https://docs.oracle.com/en-us/iaas/tools/python/latest/api/object_storage/client/oci.object_storage.ObjectStorageClient.html)
- [Google Drive: app data folder](https://developers.google.com/workspace/drive/api/guides/appdata)
- [Google Drive: files resource](https://developers.google.com/workspace/drive/api/reference/rest/v3/files)
- [Google Drive: files.generateIds](https://developers.google.com/workspace/drive/api/reference/rest/v3/files/generateIds)
- [Microsoft Graph: createUploadSession](https://learn.microsoft.com/en-us/graph/api/driveitem-createuploadsession?view=graph-rest-1.0)
- [OneDrive: the app folder](https://learn.microsoft.com/en-us/onedrive/developer/rest-api/concepts/special-folders-appfolder)
- [Apple: `ifServerRecordUnchanged`](https://developer.apple.com/documentation/cloudkit/ckmodifyrecordsoperation/recordsavepolicy/ifserverrecordunchanged)
- [Apple: CloudKit Web Services, modify records](https://developer.apple.com/library/archive/documentation/DataManagement/Conceptual/CloudKitWebServicesReference/ModifyRecords.html)
- [Apple: CloudKit Web Services reference](https://developer.apple.com/library/archive/documentation/DataManagement/Conceptual/CloudKitWebServicesReference/index.html)

Build-or-adopt candidates, read 2026-10-27 (crate index and source on GitHub):

- [crates.io: `opendal`](https://crates.io/crates/opendal) and [OpenDAL source](https://github.com/apache/opendal) (`core/core/src/types/capability.rs` and the `services` backends)
- [OpenDAL Swift binding README](https://github.com/apache/opendal/tree/main/bindings/swift)
- [crates.io: `object_store`](https://crates.io/crates/object_store) and [its source](https://github.com/apache/arrow-rs-object-store) (`PutMode`, README)
- [Apache jclouds `PutOptions`](https://github.com/apache/jclouds/blob/master/blobstore/src/main/java/org/jclouds/blobstore/options/PutOptions.java)
- [rclone: iCloud Drive backend, `--immutable`, `librclone`](https://github.com/rclone/rclone)
- [AWS SDK for Kotlin README](https://github.com/awslabs/aws-sdk-kotlin)

Search excerpts only (not read): [AWS strong consistency announcement](https://aws.amazon.com/about-aws/whats-new/2020/12/amazon-s3-now-delivers-strong-read-after-write-consistency-automatically-for-all-applications),
[Apple `CKContainer`](https://developer.apple.com/documentation/cloudkit/ckcontainer.md). Secondary:
[OVHcloud](https://docs.ovhcloud.com/en/guides/storage-and-backup/object-storage/s3-conditional-writes),
[CoreWeave](https://docs.coreweave.com/products/storage/object-storage/buckets/conditional-requests).

## 7. Decision record (consolidated 2026-11-11)

This section is the record #566 asks for. It starts from what is built, says what each claim rests on, and separates what
is decided from what waits on the principal. §2 to §6 remain the working detail and are not repeated here. **Nothing in
this section adopts a library, changes a requirement, or promotes a cloud route to carry a migration.**

### 7.1 What is decided, and what is not

| Part of the record | State | Where |
|--------------------|-------|-------|
| Scope: only what backup, restore, claim, confirmation and release use | Decided (the principal, 2026-10-09) | #566; `SWR-MG-11` |
| Initial providers: AWS, Microsoft Azure, Google Cloud, Oracle Cloud Infrastructure, Apple's cloud; a consumer storage account counts | Decided (the principal, 2026-10-09) | #566; `SWR-MG-11` |
| A provider or account that cannot claim stays on offer for the UHDR-only backup | Decided (the principal, 2026-10-09) | #566 comments; `SWR-MG-10`, `SWR-MG-12` |
| The common interface: six calls on named objects | Built | §2; `common/npps-core/src/object_route.rs`; `ObjectStore` in `common/cloudstore` |
| Thin adapters as a reusable library | Direction given (the principal, 2026-10-27, §4b), acted on and built. It was not logged at the time; the decision below ratifies it and it is now logged | §4b; `docs/status/completed-decisions.md` (2026-11-11) |
| Build or adopt | **Decided (the principal, 2026-11-11): build thin adapters, adopt no storage library.** §4a's "evaluated, not decided" is the state before this decision and is kept as the evaluation behind it | §7.7; `docs/human-input/oi-ui-kmp-11-cloud-storage-build-or-adopt.md` (Q1, answered); `docs/status/completed-decisions.md` (2026-11-11) |
| Which cloud routes may carry a migration | **None today.** Every cloud route declares no exclusive create (`CloudStores.routeFor`, `atomicClaim = false`) | §4c.9; §7.8 for what would change it |
| Oracle Cloud Infrastructure | **Route decided (the principal, 2026-11-11): the existing S3 form at Oracle's S3 compatibility endpoint, for the health-data backup only.** No new code and no adapter of its own. **Decided, not verified:** it has not been tried against an Oracle account, and it cannot carry a migration on today's evidence | §7.5; the same request (Q2, answered); `docs/status/completed-decisions.md` (2026-11-11) |
| Google Drive | **Decided for now (the principal, 2026-11-11): it stays backup-only.** The claim by pre-generated ID is not built. "For now": the test drafted in `docs/human-input/oi-ui-kmp-11-google-drive-claim-experiment.md` is what would reopen it; it has not been run | §7.4; the same request (Q4, answered); `docs/status/completed-decisions.md` (2026-11-11) |
| The rule for promoting a cloud route to a migration, and the test accounts and registrations | **Open: the principal's** | §7.8; the same request (Q3, open) |

### 7.2 Providers, the storage an individual has, and what is built

"Evidence" is the strongest thing the adapter has been run against: **stand-in** (a fake written from the provider's pages
by the adapter's author), **server software** (an emulator or open-source server on a loopback address, §4c.16), or
**provider** (the provider's own service). No adapter has been run against a provider.

| Provider and storage | What an individual has | Adapter | Credential | Evidence | Carries today |
|----------------------|------------------------|---------|------------|----------|---------------|
| AWS, Amazon S3 | No consumer storage found; an AWS account and a bucket the person creates. **Unverified** that Amazon offers no consumer product (its consumer pages could not be reached, §7.6) | `S3ObjectStore` | The person's access keys, signed by the Rust core (`sigv4.rs`) | Stand-in; server software (moto, which does not check the signature) | UHDR-only backup |
| Microsoft, Azure Blob | An infrastructure product: a storage account | `AzureBlobObjectStore` | Entra token, or a pasted service SAS | Stand-in; server software (Azurite, SAS path only) | UHDR-only backup |
| Microsoft, OneDrive | The consumer route: the app folder (`special/approot`) | `OneDriveObjectStore` | OAuth, tenant `consumers` | Stand-in | UHDR-only backup |
| Google, Cloud Storage | An infrastructure product: a project and a bucket | `GcsObjectStore` (JSON API); `S3ObjectStore` at `storage.googleapis.com` with HMAC keys | OAuth, or the person's HMAC keys | Stand-in | UHDR-only backup |
| Google, Drive | The consumer route: the application data folder | `GoogleDriveObjectStore`; **its `createIfAbsent` always throws** | OAuth, scope `drive.appdata` | Stand-in | UHDR-only backup |
| Oracle Cloud, Object Storage | An infrastructure tenancy; "All tenancies get a total of 20 GB of Always Free" Object Storage (read 2026-11-11). No consumer product found (**unverified**) | None of its own. Decided route (§7.5): `S3ObjectStore` through the S3 form, at Oracle's compatibility endpoint | A Customer Secret Key (an access key and a secret key), entered as Amazon keys are | **None: never run against Oracle or against anything standing in for it** | Decided: the UHDR-only backup. **Untried** |
| Apple, CloudKit private database | The person's iCloud account; a private-database save counts against the person's iCloud storage (read 2026-11-11) | `CloudKitObjectStore` (Kotlin, CloudKit Web Services); `CloudKitObjectStore.swift` (native framework) | The container's API token and the person's web authentication token; or the device's iCloud account | Stand-in (Kotlin); a seam test without an iCloud account (Swift) | UHDR-only backup |
| Apple, iCloud Drive | The person's iCloud Drive, through the app's ubiquity container on Apple platforms | **None, and none proposed** (§7.4) | n/a | None | Nothing |
| Dropbox (beyond the initial five) | The app folder | `DropboxObjectStore` | OAuth with PKCE | Stand-in | UHDR-only backup |
| WebDAV (beyond the initial five) | A server the person runs or rents | `WebDavObjectStore` | A typed `https` login | Stand-in; server software (wsgidav) | UHDR-only backup |

Three more things are true of every row. No OAuth client is registered at any provider, so in a real build only the
typed credentials complete (Amazon keys, an Azure SAS, Google HMAC keys, a WebDAV login; §4c.13). A cloud place never
carries the recordings (§4c.9). And the account check of `SWR-MG-12` exists in the core and the drivers
(`MigrationFlow.probe`), and **the backup and restore pages run it when a folder or a cloud account is chosen** (built
2026-11-13, `SWR-MG-12`: `BackingUpPhone` and `RestoringPhone`, `backingUp` and `restoring` in `AppServices.kt`), and show the
verdict and the step that failed. That meets the "tell the user immediately" requirement of the issue's first comment; no real
provider has been checked this way (#566).

### 7.3 The interface and what it must be able to rely on

The operations #566 lists map onto the six calls as in §2.1; that table stands. What the flow needs from a store, per
operation:

| Operation (#566) | Call | What the flow relies on |
|------------------|------|-------------------------|
| Put and get the bundle; find it | `put`, `get`, `list` | A `get` after a successful `put` returns that `put`'s bytes. `list` is used for discovery and for the probe only, so a stale listing delays discovery and does not break a claim |
| Claim | `createIfAbsent` | **Arbitrated by the store:** of any number of simultaneous creates of one name, exactly one is answered "created". The adapter answers `true` (created), `false` (exists) or throws; an unmapped status or a lost reply is never turned into `false` or `true` (§4b.2) |
| Read the claim | `get` | Read-after-create: a `get` that follows a successful create, from any client, returns the winner's claim. On a store without this, write-then-read-back narrows the race and does not close it (`OI-UI-KMP-11` M9 (3)) |
| Write and read the confirmation | `put`, `get` | Read-after-write, as for the bundle. The confirmation is an unconditional replace |
| Release a claim; delete the bundle | `delete` | Read-after-delete: after a successful delete, a create of the same name succeeds and a `get` reads absent |
| Space | `freeSpace` | A number or "unknown"; advisory |

A store is fit for the migrate kind only if its provider documents both the store-arbitrated create and read-after-write
for the storage the app uses, and a contract run against the provider itself agrees (§7.8). Documentation alone is not
enough, and neither is a run against a stand-in or an emulator.

### 7.4 Conditional write and consistency, re-read on 2026-11-11

Every row was fetched and read on **2026-11-11** from the provider's own site. "Page date" is the date the page itself
carries; where a page shows none, that is said. This table supersedes the grades in §3.1 where they differ. A row graded
**Read** states what the page says; it is documentation, not a test. **UNVERIFIED** means the pages read do not say, or
could not be reached; nothing in such a cell is filled in from memory.

| Storage | Create-if-absent, as documented | Refusal and concurrency, as documented | Read-after-write | Grade |
|---------|--------------------------------|----------------------------------------|------------------|-------|
| Amazon S3 | `If-None-Match: *` on PutObject, CompleteMultipartUpload, CopyObject; the request must be signed with Signature Version 4 | No object: 200. Existing object: **412**. "If multiple conditional writes or copies occur for the same object name, the first write operation to finish succeeds. Amazon S3 then fails subsequent writes with a 412". A **409** is possible when a concurrent delete finishes first; a PutObject may be retried | "strong read-after-write consistency for PUT and DELETE requests of objects ... in all AWS Regions"; "Updates to a single key are atomic". LIST is not mentioned on the page read: **UNVERIFIED** | **Read** (user guide `latest`; no page date shown) |
| Azure Blob | `If-None-Match: *` on Put Blob: "perform the operation only if the resource doesn't exist, and fail the operation if it does exist" | Put Blob success is 201. Whether an existing blob is answered **412** or **409 `BlobAlreadyExists`** is **UNVERIFIED** (the error-code page lists `BlobAlreadyExists` as 409 and `TargetConditionNotMet` as 412, "The target condition specified using HTTP conditional header(s) is not met"; no page read says which this case gets). Racing creates: **UNVERIFIED** | "Azure Storage was designed to embrace a strong consistency model that guarantees that after the service performs an insert or update operation, subsequent read or list operations return the latest update" (**new on 2026-11-11; closes the Azure consistency item of §5**) | **Read** (conditional headers: `ms.date` 2023-01-31, updated 2026-01-20; Put Blob: `ms.date` 2023-01-30, updated 2026-03-26; error codes: `ms.date` 2023-11-02; concurrency: `ms.date` 2025-03-25) |
| Google Cloud Storage | `ifGenerationMatch=0` (JSON API) or `x-goog-if-generation-match: 0` (XML API): "the request only proceeds if no object with the specified name exists in the bucket or if there are only noncurrent versions" | A live version exists: **412**. Racing creates are not described in those words; preconditions are described as the means "to prevent race conditions": **UNVERIFIED** as an explicit statement | "strong global consistency" for object read-after-write, read-after-delete and object listing | **Read** (both pages: last updated 2026-10-30) |
| Oracle Object Storage, native API | `if-none-match`: "The only valid value is '*', which indicates that the request should fail if the resource already exists" (Go SDK source generated from the API, and the Python SDK reference) | Status code **UNVERIFIED**: the API errors page lists 412 `NoEtagMatch` (described for `if-match`) and 409 `NotAuthorizedOrResourceAlreadyExists` ("returned only from create operations") and does not say which a refused PutObject gets. Racing creates: **UNVERIFIED**. The API reference page for PutObject is script-built and still could not be read as text | "STRONG CONSISTENCY: When a read request is made, Object Storage always serves the most recent copy of the data that was written to the system" | **Read** for the header and consistency (no page dates shown; SDK source at `master`); status and concurrency **UNVERIFIED** |
| Oracle Object Storage, Amazon S3 Compatibility API | PutObject is supported. Neither the compatibility page nor its supported-operations page mentions `If-None-Match` or any precondition: **UNVERIFIED** | **UNVERIFIED** | As the native row, if the same store answers (not stated for this API) | **UNVERIFIED** for the claim (no page dates shown) |
| Microsoft OneDrive (Graph) | Upload session with `@microsoft.graph.conflictBehavior`, whose values are `fail` (the default), `replace` and `rename` | The simple upload page (files up to 250 MB) says nothing about conflict behaviour or preconditions: **UNVERIFIED**. Whether two racing sessions are arbitrated: **UNVERIFIED** | **UNVERIFIED** (no consistency statement found) | **Read** for the session form (`ms.date` 2025-10-15, updated 2026-08-11); the rest **UNVERIFIED** |
| Google Drive | None by name: a file name "isn't necessarily unique within a folder". By ID (**new on 2026-11-11**): an ID from `files.generateIds` can be passed to create, and "If the file is successfully created or copied, subsequent retries return a 409 Conflict HTTP status code response and duplicate files aren't created" | The 409 is documented for a retry of a create that succeeded. Two different clients racing with one ID, and reuse of an ID after its file is deleted: **UNVERIFIED** | **UNVERIFIED** | **Read** (files resource: 2026-07-14; create-file guide: 2026-09-04; `generateIds`: 2025-08-26) |
| Apple CloudKit, native framework | `ifServerRecordUnchanged`: "If the server record contains a newer change tag, CloudKit doesn't save the record and reports a `serverRecordChanged` error"; it is the default ("By default, the operation reports an error when there's a newer version on the server"). `allKeys` "doesn't compare record change tags" and overwrites | That a **new** record whose ID is already in use is refused is **UNVERIFIED**: the pages describe a fetched record with an older tag, not a first save (UC-111 stands). Racing saves: **UNVERIFIED** | **UNVERIFIED** | **Read** for the policies (Apple's current documentation; no page date shown); the claim itself **UNVERIFIED** |
| Apple CloudKit Web Services | Operation `create`: "Create a new record. This operation fails if a record with the same record name already exists" | Racing creates: **UNVERIFIED** | **UNVERIFIED**; the same pages say query indexes update asynchronously (§4b.4) | **Read**, from the Documentation Archive ("Updated: 2016-06-13"), which Apple no longer maintains; whether it matches the service today is **UNVERIFIED** |
| Apple iCloud Drive | None. For cloud files "additional file versions may be created in cases where two different computers attempt to save the file to the cloud at the same time. In that case, one file is chosen as the current version and any other versions are tagged as being in conflict" (`NSFileVersion`) | Both writers are accepted and a conflict version is kept, which is the opposite of a refused second create | **UNVERIFIED** | **Read** (no page date shown) |

**What follows from the table, by rule and not by choice** (`SWR-MG-07`, `SWR-MG-10`):

1. **iCloud Drive cannot carry a migration**, by Apple's own description, and no public interface for it from Android was
   found (**unverified** that none exists). It could carry only the UHDR-only backup, on Apple platforms only, and CloudKit
   already does that on every platform. No iCloud Drive adapter is built or proposed. **CloudKit is Apple's mapping.**
2. **Google Drive stays backup-only as built.** The pre-generated ID is a possible claim (the writer of the bundle would
   take an ID from `generateIds`, carry it in the bundle, and every restorer would create the claim file with that ID), but
   it changes what the bundle carries, rests on two unverified points, and is a design choice. It was put to the
   principal (Q4) and is not built. **Decided for now (the principal, 2026-11-11): Drive stays backup-only.**
   `createIfAbsent` keeps throwing. What would reopen it is the result of a test a person with a Google account must
   run, drafted in `docs/human-input/oi-ui-kmp-11-google-drive-claim-experiment.md`. That draft adds a point this
   section did not list and that is tested first: whether two OAuth clients (the apps use one per platform) see the same
   application data folder at all, which Google's page does not say. **The test has not been run**, and even a clean
   result would only make the design worth starting (§7.8).
3. **S3, Azure Blob, Google Cloud Storage and Oracle's native API each document a create-if-absent, and all four now
   document strong read-after-write.** They are the candidates for the migrate kind, once run against the provider (§7.8).
   For Oracle that is a statement about its native API only: the route decided on 2026-11-11 is the S3 compatibility
   endpoint, whose pages document no conditional create, and no native adapter is chosen or built (§7.5).
4. **OneDrive and CloudKit document a create-if-absent form and no consistency.** They stay backup-only until both a
   consistency statement and a provider run exist.
5. Dropbox and WebDAV are as §4c.11 and §4c.12 left them; one WebDAV server run here did not arbitrate racing creates
   (§4c.16), so WebDAV cannot be promised for a migration as a class.
6. **§3.3 (reaching CloudKit from every target) is narrowed, not closed.** Apple's CloudKit JS page says a web app can
   "access the same public and private databases as your CloudKit app running on iOS or macOS". Nothing read speaks of a
   native app on Android using the web services, so that use remains **unverified** against Apple's terms.

### 7.5 Oracle Cloud Infrastructure: the route is decided and has not been tried

**Decided (the principal, 2026-11-11, "pick option A"):** Oracle Cloud Infrastructure is offered through the existing S3
form, at Oracle's S3 compatibility endpoint, for the health-data backup only. It answers Q2 of
`docs/human-input/oi-ui-kmp-11-cloud-storage-build-or-adopt.md` and is logged in `docs/status/completed-decisions.md`
(2026-11-11). The principal gave no rationale beyond the choice. **The route is decided and unverified. It is not a
working or tested route**, and nothing here may be read as saying it is.

What the decision means, and does not:

1. **No new code.** Nothing was changed for it. There is no Oracle adapter, no Oracle entry on the accounts screen and no
   Oracle string: a person chooses "Amazon S3", enters a Customer Secret Key (an access key and a secret key) as the
   Amazon keys, and on the backup row types a bucket, a region and, as the endpoint, the host of Oracle's compatibility
   endpoint (`<namespace>.compat.objectstorage.<region>.oci.customer-oci.com`).
2. **The health-data backup only. It cannot carry a migration on today's evidence**, because neither of Oracle's
   compatibility pages mentions `If-None-Match` or any conditional create (§7.4). The adapter would send Amazon's
   `If-None-Match: *` there (`CloudStores` gives Google's condition only to `storage.googleapis.com`); if Oracle ignores
   it, a create overwrites and answers "created". Like every cloud route it declares no exclusive create, so the core
   withholds it from a migration, and the recordings stay off it (§4c.9).
3. **It must be tried against an Oracle account first, and has not been.** That condition was part of option A as it
   was put to the principal, and it stands. It cannot be met until a test account exists, which is Q3 and is open. Until
   then no document, screen or message may describe Oracle as supported.

**What the code does with such an endpoint** (read 2026-11-11, `CloudStores.kt` and `S3ObjectStore.kt`; the three
patterns were run against sample values, and nothing was sent anywhere):

| Check | Finding |
|-------|---------|
| The endpoint field (`TargetField.ENDPOINT`) | **Accepts** a host of Oracle's documented path-style form, for example `examplens.compat.objectstorage.us-ashburn-1.oci.customer-oci.com` |
| The region field (`TargetField.REGION`) | **Accepts** `us-ashburn-1`, and `us-east-1`, which Oracle's page says to set when an application cannot name an Oracle region (the home region only) |
| Addressing | With an endpoint the store uses HTTPS and path style (`https://<host>/<bucket>/<name>`), which is the path-style form Oracle documents |
| The bucket field (`TargetField.BUCKET`) | **Refuses** a name with a capital letter or an underscore: it takes Amazon's form only (3 to 63 of lowercase letters, digits, dots and hyphens). Oracle's own page uses `MyBucket` as an example name, which the form refuses. A person needs a bucket whose name fits Amazon's form. Oracle's bucket naming rules were not read. **No code was changed for this;** widening the pattern would be a new request |
| Listing | The store lists with `list-type=2` (ListObjectsV2). Oracle's supported-operations page names "ListObjects" and does not mention version 2: **UNVERIFIED** |
| The payload hash | The store sends `x-amz-content-sha256: UNSIGNED-PAYLOAD`. Oracle's page lists three streaming payload forms as supported and does not mention this one: **UNVERIFIED** |
| Signing | Signature Version 4 from the Rust core; Oracle's page says only that Signature Version 2 is not supported |

So the earlier statement that the form "accepts such a host" holds for the endpoint and the region, and does not hold
for every Oracle bucket name. Whether a backup then succeeds is not known.

**The three routes as they were put to the principal** (the first is the one decided; the other two were not chosen
and are kept as the record of what was considered):

| Route | What it needs | What is known |
|-------|---------------|---------------|
| The existing S3 form, pointed at Oracle's compatibility endpoint (`<namespace>.compat.objectstorage.<region>.oci.customer-oci.com`, path style) with a Customer Secret Key | No new code: the endpoint pattern of §4c.10 (`TargetField.ENDPOINT`) accepts such a host, and the region pattern accepts Oracle's region names (table above). Not tried against Oracle | "AWS Signature Version 2 (SigV2) isn't supported"; PutObject, GetObject, DeleteObject and ListObjects are listed as supported. **`If-None-Match` is not documented there**, so a create could overwrite, as on Google before §4c.15. Backup-only at best until run |
| A native adapter | An adapter over the native API, and Oracle's request signature: "using your private key and the RSA-SHA256 algorithm". Under `CLAUDE.md` §22 that is new cryptographic work for the Rust core and a new crate in `NP-SOUP-RUST-001` | The native API documents the create-if-absent; its refusal status is unverified. §4a.5 recorded an open RustSec advisory against the `rsa` crate (RUSTSEC-2023-0071); whether it still stands was not re-checked |
| Leave Oracle unlisted until demand is shown | Nothing | Oracle is one of the five the principal named, so this is a change to a decided list and is the principal's |

A native adapter (the second row) would now be a change to a recorded decision, and so the principal's.

### 7.6 What is still unverified

1. Azure Blob: the status for `If-None-Match: *` on an existing blob (the adapter reads both 412 and 409 `BlobAlreadyExists`).
2. Oracle: the refusal status and concurrent behaviour of the native `if-none-match`; whether the S3 compatibility
   endpoint honours `If-None-Match` at all. For the route decided on 2026-11-11 (§7.5), also: whether that endpoint
   accepts ListObjectsV2 and `UNSIGNED-PAYLOAD`, and whether a backup through the S3 form succeeds at all. None of
   these is closed by the decision.
3. Google Cloud Storage with HMAC keys: whether `x-amz-content-sha256: UNSIGNED-PAYLOAD` is accepted (§4c.15).
4. OneDrive: conflict behaviour of the simple upload; arbitration of racing upload sessions; any consistency statement;
   whether a claim in the recycle bin blocks a new one.
5. Google Drive: a create with an already-used ID from a second client; reuse of an ID after delete; whether a listing
   is current after a write; whether two OAuth clients share one application data folder; whether an ID not taken from
   `generateIds` is accepted. All are steps of the undone test in
   `docs/human-input/oi-ui-kmp-11-google-drive-claim-experiment.md`.
6. CloudKit: a first save of a record whose ID is in use (native); racing `create`s (web services); the currency of the
   2016 web-services pages; where the rotated web token arrives; read-after-write.
7. Amazon S3: LIST consistency (not on the page read; an excerpt only, §6).
8. Consumer storage at Amazon and Oracle: `amazon.com` consumer pages were refused by this session's network proxy
   (2026-11-11), so "Amazon offers an individual no storage outside AWS" is not established. Oracle's Always Free tier
   is read; that Oracle has no separate consumer product is not.
9. Provider terms and app-store rules on what an app may store and how it signs in: not examined.
10. Every provider's actual behaviour. No request has been sent to any provider by any change under #566.

### 7.7 Build or adopt

**Decided (the principal, 2026-11-11): "build thin adapters, adopt no storage library" is the decision of record.** It
answers Q1 of `docs/human-input/oi-ui-kmp-11-cloud-storage-build-or-adopt.md` and ratifies the direction of 2026-10-27
(§4b), which was acted on then and is logged now (`docs/status/completed-decisions.md`, 2026-11-11). Only that sentence
is decided here. Q2 (Oracle Cloud Infrastructure, §7.5) and Q4 (Google Drive stays backup-only for now, §7.4) were
answered separately the same day. Q3 (when a route may carry a migration, the test accounts and the registrations) is
open.

The reasons and costs below are Software Engineering's evaluation, written before the decision as the recommendation.
**They are the supporting record and are not the principal's stated rationale;** none was given beyond the decision.

Reasons, each from evidence already in this document:

1. **No candidate covers the list.** OpenDAL and `object_store` cover three of the five (S3, Azure Blob, Google Cloud
   Storage); neither gives a create-if-absent for OneDrive, Google Drive or CloudKit, and neither covers Oracle natively
   (§4a.3 item 1). jclouds exposes no conditional write and is JVM-only; rclone shows no server-arbitrated create (§4a.3 item 2).
2. **The adapters exist.** Eight stores sit behind six calls, with one contract suite and no new dependency: the HTTP
   seam is the transport each platform already had, and the one piece of cryptography (Signature Version 4) is in the
   Rust core as §22 requires (§4b.1). Adopting now would replace working code for three stores and leave five.
3. **Adoption has a measured cost.** With its transport, either Rust library brings a C cryptography library the
   repository does not have, 134 to 180 crates against the core's 54, 3.3 to 4.4 MB on the host, and for OpenDAL with
   Azure an advisory with no fix (§4a.5). Each upgrade of a pre-1.0 library is a SOUP change.

Costs of building, as the evaluation put them to the principal:

1. **NeurOne tracks every provider's API and sign-in itself**, for as many providers as are listed (eight today). There
   is no named maintainer and no schedule for re-reading provider pages; "Review Cadence" in the header is the only rule.
2. **The defects found so far were all found by reading or running, after the code was written**: a missing Dropbox scope
   and a create that would have answered "created" twice (§4c.11), a Google create that would have overwritten (§4c.15), a
   Google sign-in that could not work on Android (§4c.13), a WebDAV race (§4c.16). More should be expected at the first
   run against each provider.
3. **Nothing is proven until the provider runs** (§7.8), which need accounts and app registrations that do not exist.

The alternative the evaluation kept in view is §4a.6's: OpenDAL's core with no transport for the three infrastructure
stores, if maintaining those three adapters becomes the larger cost. It was not recommended, because those three are the
best-documented and the cheapest to keep. Taking it up would now be a change to a recorded decision and so the
principal's.

**SOUP.** Nothing is adopted, so no new SOUP record is made. What the library uses is already recorded: `sha2` and `hmac`
for Signature Version 4 in `NP-SOUP-RUST-001` (its Rev 13 entry), and the Kotlin modules' locked classpaths in
`NP-SOUP-KOTLIN-001` (its Rev 9 entry, no library added). The server software of §4c.16 (wsgidav, Azurite, moto) is test tooling run by hand outside
CI and is not shipped.

### 7.8 Contract-test plan

**What exists.** `ObjectStoreContract` (`:cloudstore` `jvmTest`): seven tests every adapter meets, among them 24
simultaneous creates of one name of which exactly one may win. `LiveWebDavContractTests`, `LiveAzureSasContractTests` and
`LiveS3ContractTests` run the same suite against a server named by environment variables and skip when they are unset
(§4c.16). `SWR-MG-11` has a declared part `#contract` with no test.

**What is owed, per provider.** The same suite, against the provider's own service, on an account made for testing that
holds no person's data.

| Step | What it shows | Note |
|------|---------------|------|
| 1. A `Live…ContractTests` class per adapter, reading its account from environment variables, skipped when unset | The adapter's requests are accepted by the provider | Opt-in and outside CI, as today: CI holds no provider credential, and whether it ever should is not decided here |
| 2. The race from **two separate clients** (two processes on two hosts, or two devices), not only 24 coroutines sharing one connection pool | The provider arbitrates between independent writers, which is the case the requirement names ("two simultaneous claim writes") | One host cannot show this; the in-app check cannot either (`SWR-MG-12`) |
| 3. Read-after-write from the second client: `get` straight after the other client's successful create, put and delete | The consistency §7.3 relies on | A pass is evidence, not proof: an eventually consistent store can pass many times |
| 4. The answers the documentation leaves open, recorded as observed | §7.6 items 1 to 6: Azure's 412 or 409, Oracle's status, Google's payload-hash header, OneDrive's racing sessions and recycle bin, Drive's 409 by ID, CloudKit's first save | Each observation is written into §7.4 with its date and the service version the reply names |
| 5. The outcomes the interface must not blur | A reply lost after the request was sent (the claim is neither owned nor refused), S3's 409 under a concurrent delete, a 401 or expired credential mid-flow | These throw today (§4b.2); the test fixes that behaviour |
| 6. The account check (`MigrationFlow.probe`) against the same account | The three results of `SWR-MG-12` on a real account | The backup and restore pages call the check (§7.2); it has not been run against a real account |

**When a route may carry a migration.** Proposed, for the principal to confirm (Q3): a store's route declares an
exclusive create only when (a) §7.4 grades its create-if-absent and its read-after-write **Read**, (b) steps 1 to 5 have
passed against the provider and the run is recorded here with its date, and (c) the change that flips the flag cites
both. Until then `CloudStores.routeFor` keeps `atomicClaim = false` for every service.

**When the suite is re-run.** On a change to an adapter, on a provider page in §7.4 changing its statement, and at the
header's review points. No calendar interval is set, because none has a derivation.

**What the plan needs that does not exist:** a test account at each provider and who pays for it; a registered OAuth
client for Google, Microsoft and Dropbox and a CloudKit container (§4c.13); two hosts or devices for step 2; and tests
tagged to `SWR-MG-11#contract` when written (`CLAUDE.md` §21).

### 7.9 What is left before #566 can close

| Item | State |
|------|-------|
| Decision record: providers, interface, mapping, conditional-write result with page dates, contract-test plan | This section |
| SOUP records for anything adopted | None needed: nothing adopted (§7.7) |
| Oracle Cloud Infrastructure | Route decided (the principal, 2026-11-11): the S3 form at the compatibility endpoint, backup only. **Left: a first run against an Oracle account, which needs a test account (Q3)**; until then it is unverified and not described as supported (§7.5) |
| The promotion rule, test accounts and registrations | **Wait on the principal** (Q3) |
| Google Drive | Backup-only, decided for now (the principal, 2026-11-11). The ID-based claim is not built. **Left only if it is to be looked at again:** the test in `docs/human-input/oi-ui-kmp-11-google-drive-claim-experiment.md`, which needs a Google test account and has not been run |
| A contract run against any provider | **Not done; needs accounts** (§7.8) |
| The account check wired to a chosen cloud account | **Built 2026-11-13** in the backup and restore pages (§7.2; `SWR-MG-12`), and run through the real S3 adapter on a stand-in (§7.11). The space question is decided (§7.11, 2026-11-13: an unknown amount of room passes and the person is told that it was not confirmed). Both pages check again just before a migration; the core itself does not require it, which is dormant while no cloud route may carry one (§7.11). **Not done:** no real provider has been checked (#566) |
| Large bundles (Gap 1), and the reason for a failure reaching the probe (Gap 2) | Open (§2.2) |
| Provider terms and store review | Unchecked (§7.6 item 9) |

### 7.10 Sources read on 2026-11-11

- [S3: conditional writes](https://docs.aws.amazon.com/AmazonS3/latest/userguide/conditional-writes.html) · [S3: user guide, consistency model](https://docs.aws.amazon.com/AmazonS3/latest/userguide/Welcome.html) · [AWS Free Tier](https://aws.amazon.com/free/)
- [Azure: conditional headers](https://learn.microsoft.com/en-us/rest/api/storageservices/specifying-conditional-headers-for-blob-service-operations) · [Put Blob](https://learn.microsoft.com/en-us/rest/api/storageservices/put-blob) · [Blob error codes](https://learn.microsoft.com/en-us/rest/api/storageservices/blob-service-error-codes) · [Managing concurrency in Blob Storage](https://learn.microsoft.com/en-us/azure/storage/blobs/concurrency-manage)
- [Cloud Storage: request preconditions](https://docs.cloud.google.com/storage/docs/request-preconditions) · [consistency](https://docs.cloud.google.com/storage/docs/consistency)
- [OCI: Object Storage overview](https://docs.oracle.com/en-us/iaas/Content/Object/Concepts/objectstorageoverview.htm) · [API errors](https://docs.oracle.com/en-us/iaas/Content/API/References/apierrors.htm) · [Amazon S3 Compatibility API](https://docs.oracle.com/en-us/iaas/Content/Object/Tasks/s3compatibleapi.htm) · [its supported operations](https://docs.oracle.com/en-us/iaas/Content/Object/Tasks/s3compatibleapi_topic-Amazon_S3_Compatibility_API_Support.htm) · [request signatures](https://docs.oracle.com/en-us/iaas/Content/API/Concepts/signingrequests.htm) · [Always Free resources](https://docs.oracle.com/en-us/iaas/Content/FreeTier/freetier_topic-Always_Free_Resources.htm) · [Python SDK `ObjectStorageClient`](https://docs.oracle.com/en-us/iaas/tools/python/latest/api/object_storage/client/oci.object_storage.ObjectStorageClient.html) · [Go SDK `put_object_request_response.go`](https://github.com/oracle/oci-go-sdk/blob/master/objectstorage/put_object_request_response.go) · [CLI `oci os object put`](https://docs.oracle.com/en-us/iaas/tools/oci-cli/latest/oci_cli_docs/cmdref/os/object/put.html)
- [Microsoft Graph: createUploadSession](https://learn.microsoft.com/en-us/graph/api/driveitem-createuploadsession?view=graph-rest-1.0) · [upload or replace the contents of a driveItem](https://learn.microsoft.com/en-us/graph/api/driveitem-put-content?view=graph-rest-1.0)
- [Google Drive: files resource](https://developers.google.com/workspace/drive/api/reference/rest/v3/files) · [create and manage files](https://developers.google.com/workspace/drive/api/guides/create-file) · [files.generateIds](https://developers.google.com/workspace/drive/api/reference/rest/v3/files/generateIds)
- [Apple: `ifServerRecordUnchanged`](https://developer.apple.com/documentation/cloudkit/ckmodifyrecordsoperation/recordsavepolicy/ifserverrecordunchanged) · [`allKeys`](https://developer.apple.com/documentation/cloudkit/ckmodifyrecordsoperation/recordsavepolicy/allkeys) · [`CKModifyRecordsOperation`](https://developer.apple.com/documentation/cloudkit/ckmodifyrecordsoperation) · [`serverRecordChanged`](https://developer.apple.com/documentation/cloudkit/ckerror/code/serverrecordchanged) · [`quotaExceeded`](https://developer.apple.com/documentation/cloudkit/ckerror/code/quotaexceeded) · [`recordChangeTag`](https://developer.apple.com/documentation/cloudkit/ckrecord/recordchangetag) · [CloudKit JS](https://developer.apple.com/documentation/cloudkitjs) · [`NSFileVersion`](https://developer.apple.com/documentation/foundation/nsfileversion) · [CloudKit Web Services: modifying records (archive)](https://developer.apple.com/library/archive/documentation/DataManagement/Conceptual/CloudKitWebServicesReference/ModifyRecords.html)

Apple's current pages were read through the JSON the documentation site itself serves for each page
(`developer.apple.com/tutorials/data/documentation/...`), because the pages are script-rendered. **Not reached:**
`amazon.com` consumer pages (refused by the proxy) and Oracle's script-built API reference for PutObject.

### 7.11 Account check over the real adapters, and Oracle re-read (2026-11-13)

**What already existed.** `SWR-MG-12` is built in the Rust core: `probeResult` classifies, `flow: "probe"` runs write, read back,
list, create-if-absent twice, release, delete and space on throwaway objects named `np-probe-…`, always deletes both, and ends
`sufficient`, `backup_only` or `insufficient` with the failed operation named; the four drivers carry it
(`MigrationFlow.probe`), and the locale keys `MIGRATION_PROBE_*` exist. It had been run only against in-memory providers.

**What was added** (`ProbeOverS3FormTests`, `:cloudauth` `jvmTest`, tagged `SWR-MG-12`): the probe run through the real
`S3ObjectStore`, signed by the Rust core, at an Oracle-style path-style endpoint, against a stand-in that is **not Oracle**.
Results, run on 2026-11-13: (1) a stand-in that **ignores `If-None-Match`** is read as `backup_only`, failing at
`createIfAbsentSecondRefused`, and leaves no object behind, so the in-app check does catch the case §7.5 feared; (2) one that
answers 412 is `sufficient`; (3) **the same store with no override first read `insufficient`, failed operation `space`; after the decision of 2026-11-13 it reads `sufficient` with `spaceConfirmed: false`**.

**Finding (3) was a decision, and it is made (the principal, 2026-11-13: option (a)).** `freeSpace()` is `null` for the S3 form (and so
Oracle through it), Azure Blob, Google Cloud Storage and CloudKit: a bucket has no quota the credentials can read. The core used to read
`null` as "no room", so every bucket route read "not sufficient" at the space step, against the 2026-10-09 ruling that a provider failing only
the migration check stays listed for UHDR-only backup. **Now: a store that answers but cannot say how much room it has passes the space step,
the claim steps are still judged, and the result carries `spaceConfirmed: false`**, worded by `MIGRATION_PROBE_SPACE_UNCONFIRMED` (eleven
locales; the non-English files hold the English text, as the neighbouring probe keys do). A store that says it has too little, or whose space
call fails, still fails `space`. **The cost, stated:** a backup to such a store can still fail for want of room after the check passed; the
message says the room was not confirmed. Options (b), writing a bundle-sized throwaway object, and (c), were not chosen. `OI-UI-KMP-11` M12 space
is closed. Test 3 above now asserts the new behaviour (the pre-change result was `insufficient`, `space`).

**Re-run before a migration begins** (comment of 2026-10-09, item 3): **not enforced by the core.** `migration.rs` refuses a
migration only on a route whose declared `atomicClaim` is false, and every cloud route declares false (`CloudStores.routeFor`),
so **no migration can begin on a cloud route today and the gap is dormant.** It becomes live the moment the promotion rule
(Q3) lets a route declare an exclusive create; the change that flips the flag must also make the flow require a probe result
from the same session and account. Not built.

**Oracle, re-read on 2026-11-13** (pages show no version or date, only "Copyright © 2026, Oracle and/or its affiliates"):
the Amazon S3 Compatibility API overview, its supported-operations page and "Managing objects" were read. **Unchanged from
§7.4: none mentions `If-None-Match`, any precondition, a 412 or 409, `ListObjectsV2` (only "ListObjects" is named),
or plain `UNSIGNED-PAYLOAD` (only `STREAMING-UNSIGNED-PAYLOAD-TRAILER`); no bucket-name rules are stated.** The native PutObject
reference is script-built and was not readable. **Answer to "can `S3ObjectStore` be reused?": mechanically yes** (it already
sends the header, signed, path-style, as the test shows), **but the conditional write is undocumented there, so it cannot be
relied on for a claim.** The probe would catch an endpoint that ignores it, per above. What a migration route through Oracle
needs: a run against an Oracle account showing a refused second create and two-client arbitration (§7.8), or the native
adapter with Oracle's RSA request signature (new Rust-core cryptography and crate, `CLAUDE.md` §22, and a decision of the
principal, §7.5). Unchanged: health-data backup only.

**Contract-test plan:** §7.8 stands; this adds nothing to it except that step 6 now has a real-adapter test to extend.
**SOUP / decision record:** nothing was adopted or added (no dependency or lockfile change), so no SOUP record; §7.7 stands.
**Register (§19):** no new constant or marker was introduced, so no row.

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 30 | 2026-11-11 | NeurOne Software Engineering | **New §7, the consolidated decision record (#566): what is decided and what waits on the principal, the providers and what is built for each, the interface and what the flow relies on, the conditional-write and consistency statements re-read from the providers' own pages on 2026-11-11 with page dates, the unverified list, Oracle's three routes, build or adopt (decided by the principal on 2026-11-11: build thin adapters, adopt no storage library, ratifying the direction of 2026-10-27; the evaluation is kept as the supporting record), Oracle Cloud Infrastructure's route (§7.5, decided by the principal on 2026-11-11: the existing S3 form at Oracle's S3 compatibility endpoint, health-data backup only, no new code, not tried against Oracle and unverified; the form's endpoint and region patterns accept Oracle's names and its bucket pattern refuses some), Google Drive (§7.1, §7.4, §7.9: stays backup-only for now, decided by the principal on 2026-11-11; the ID-based claim is not built; a test that would reopen it is drafted in `docs/human-input/oi-ui-kmp-11-google-drive-claim-experiment.md` and has not been run), the contract-test plan and what is left. §1 and §5 point to it. Request to the principal in `docs/human-input/oi-ui-kmp-11-cloud-storage-build-or-adopt.md`: Q1, Q2 and Q4 answered, Q3 open.** |
| 31 | 2026-11-13 | NeurOne Software Engineering | **New §7.11: the account check over the real S3 adapter at an Oracle-style endpoint (3 tests, tag SWR-MG-12), the unknown-free-space finding and its resolution (the principal, 2026-11-13, option (a): unknown space passes with `spaceConfirmed: false`; new key `MIGRATION_PROBE_SPACE_UNCONFIRMED`), the re-run-before-migration gap (dormant), Oracle's pages re-read on 2026-11-13 and what a migration route through Oracle needs.** |
| 32 | 2026-11-21 | NeurOne Software Engineering | **§4c.1, §4c.7 and new §4c.13.1: where the cloud credentials may be kept, by storage state, and what the build compiles in (`OI-PRIV-14`).** §4c.7 names the hosts that can run unsealed with a sign-in wired and gives the vault's behaviour in each state. §4c.13.1 records that every build value is public, that Google's Desktop app client value is never a confidential client's secret and is refused by the build beside a non-loopback redirect, that the CloudKit API token is public by design and a server-to-server key is never set, and the six registrations the owner must make. No identifier is invented. |
| 33 | 2026-11-18 | NeurOne Software Engineering | **§4c.17, new: CloudKit's callback carries the token with no `state` or PKCE, so it is bound to its request or CloudKit is not offered; what was read at Apple and what was not run. §4c.3 corrected: it said `state` and the PKCE verifier decide every answer, which was untrue for CloudKit. §4c.1, §4c.4, §4c.5, §4c.13 follow (`OI-PRIV-13`).** |
| 34 | 2026-11-18 | NeurOne Software Engineering | **New §4c.18: the six findings of `OI-PRIV-15`, each verified in the code and against the provider's page (read 2026-11-18, with page dates), what changed, and what a pass does not show. §4c.11, §4c.13 and §4c.14 corrected for the dropped Dropbox scope and the stricter signature check. No provider was contacted.** |
| 35 | 2026-11-19 | NeurOne Software Engineering | **§4c.18: `OkHttpTransportTest` is no longer listed as not run; it passed in CI on 2026-11-19 (`:app:testDebugUnitTest`, head of #891). No requirement and no code changed.** |
| 36 | 2026-11-20 | NeurOne Software Engineering | **§4c.13.1: from-memory statements about the Google Desktop-app client secret and the CloudKit API token replaced with quotes from Google's two OAuth pages and Apple's CloudKit Web Services page, read 2026-11-15 and re-checked 2026-11-20; RFC 8252 §8.5 stays cited from memory; Apple's page is stated not to say the token is embedded in client code or whether it alone reaches the private database.** |
| 37 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 38 | 2026-12-11 | NeurOne Software Engineering | **§4c.1 states how far the Google Cloud Storage and Azure scopes reach. New §4c.19, the rest of `OI-PRIV-15`: findings L1 to L5 of `NP-PRIV-ANALYSIS-007` and the iOS transport test, with the pages read on 2026-12-10, the pending revocation, and what is left. No provider was contacted.** |
| 39 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
| 40 | 2026-12-15 | NeurOne Software Engineering | **§4c.1 and §4c.10: the Azure sign-in asks for the one storage account the person names, and its backup place for the container only. New §4c.20, with the Microsoft pages read on 2026-12-11: what the one-account scope narrows and what it does not (the refresh token), that it has not been tried against Azure, and the `https`-only check in the Android and iOS transports, each test failing with its check taken out. The two questions left in §4c.19 are marked answered (`OI-PRIV-15` (vii), (ix), (xi)).** |
| 41 | 2026-12-26 | NeurOne Software Engineering | **The list of object names the core fixes gains `np-owner-bundle-<id>.npbk`, a warranty owner's bundle, with a random id for each owner (`REQ-SHDR-10` (s)).** |
| 42 | 2026-12-28 | NeurOne Software Engineering | **§2: a call that fails at the confirmation of a restore counts as a confirmation that did not land, and no longer ends the flow `route_unavailable` (`SWR-MG-08`).** |
| 43 | 2026-12-29 | NeurOne Software Engineering | **§4c.9: what the app does with a cloud service that goes silent (`SWR-MG-21` (f)): what was wrong in Android's and the computer's transport and how it was measured, how each platform keeps the limit, and what the limit costs: on Android and on a computer a bundle that takes longer than 120 s to download is not restored.** |
| 44 | 2027-01-01 | NeurOne Software Engineering | **§7.2, §7.8 and §7.9 say that the backup and restore pages run the account check when a place is chosen, built 2026-11-13 (`SWR-MG-12`; `OI-QMS-04`), and that it has been run against no real provider.** |
| 45 | 2027-01-02 | NeurOne Software Engineering | **§4c.9: what was wrong with the call's time limit on iOS, as measured, and what the limit costs there now: a call that takes longer than 120 s ends, a slow download included. §4c.20: iOS's transport has a tests' variant.** |
