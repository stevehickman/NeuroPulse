package life.neurone.shared

import kotlinx.coroutines.CoroutineScope
import life.neurone.shared.resources.Res
import life.neurone.shared.resources.session_protocol_label
import org.jetbrains.compose.resources.getString
import life.neurone.shared.ui.showReminder
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.distinctUntilChanged
import kotlinx.coroutines.flow.map
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.launch
import life.neurone.core.analytics.EngagementTier
import life.neurone.core.analytics.FleetConfig
import life.neurone.core.analytics.FleetUploadGate
import life.neurone.core.analytics.FleetUploadRecords
import life.neurone.core.analytics.FleetUploadWiring
import life.neurone.core.analytics.FleetUploader
import life.neurone.core.analytics.SealedDeviceTokenStore
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.analytics.AnalyticsErasureQueue
import life.neurone.core.analytics.CharacterisationEnrolmentGate
import life.neurone.core.analytics.CharacterisationWindowWiring
import life.neurone.core.analytics.GeneralShdrConsentPrompts
import life.neurone.core.analytics.PostHogAnalyticsBackend
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.analytics.WarrantyAnalyticsGate
import life.neurone.core.analytics.WarrantyOwnerStore
import life.neurone.core.common.ClearRecord
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PassphraseKey
import life.neurone.core.common.PassphraseResult
import life.neurone.core.common.PresenceEnablement
import life.neurone.core.common.PresenceLock
import life.neurone.core.common.ProtectedStorage
import life.neurone.core.common.StorageProtection
import life.neurone.core.migration.ClearActions
import life.neurone.core.platform.epochSeconds
import life.neurone.core.consent.ConsentStore
import life.neurone.core.consumable.ConsumableCountsProviding
import life.neurone.core.consumable.ConsumableTracker
import life.neurone.core.models.SessionState
import life.neurone.core.models.StealthFlag
import life.neurone.core.protocol.NPLimitsStore
import life.neurone.core.protocol.NPWavelengthRulesStore
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.research.ResearchSuggestionStore
import life.neurone.core.session.SessionHistoryStore
import life.neurone.shared.ble.NeurOneGattManager
import life.neurone.shared.migration.SharedClearActions
import life.neurone.shared.session.ProtocolUploader
import life.neurone.shared.session.UploadRecorder

/**
 * The composition root, written once. It builds every store and gate the screens read from
 * `:core` and the platform's [PlatformServices], so the wiring that decides what may happen
 * (which gate guards which flow, what a replaced consumable tells the hub) cannot differ
 * between platforms. Before this existed, each app assembled its own and the Android wiring was
 * the only one that could be read in one place.
 *
 * **UHDR/SHDR boundary.** The two consent subjects stay structurally separate here, as in
 * CLAUDE.md §6.0: the research gate is built on the user's [consentStore], the warranty gate on
 * nothing but the key-value store, and neither holds a reference to the other.
 */
class AppServices(
    val platform: PlatformServices,
    /** Long-lived scope for the GATT manager and the consumable subscription. */
    val scope: CoroutineScope,
    /**
     * The monotonic clock the presence lock's background timeout reads, in milliseconds; injected so the rule is testable. Not the wall
     * clock, which the person can set back while the app is away (`OI-PRIV-62` M9); the wall clock is [wallMs], a second witness.
     */
    private val nowMs: () -> Long = monotonicMs,
    /** The wall clock in milliseconds, asked as well so time the monotonic clock did not count (the device asleep) still locks. */
    private val wallMs: () -> Long = { epochSeconds() * 1000 },
    /** The cloud providers this build was registered with (SWR-MG-19); generated from the build's properties, empty until the owner registers clients. */
    cloudAuthConfig: life.neurone.core.cloudauth.CloudAuthConfig = CloudAuthBuildConfig.config,
    /**
     * How a word the app posts outside any screen is read (the held-withdrawal reminder, `REQ-SW03-47` (g)): in the system's resource
     * environment, unless the caller has its own and no display to read the system's from, as a test on a runner with no screen, where
     * reading the system's throws.
     */
    textReader: suspend (org.jetbrains.compose.resources.StringResource) -> String = { org.jetbrains.compose.resources.getString(it) },
) {
    /**
     * The UHDR-class state is sealed at rest when the host has a keystore to keep the key in (SWR-MG-06); every store and
     * gate below reads and writes through it, so none of them knows. Without a keystore, or without the NPPS core binding that
     * seals, the data stays as the host stores it and [clearActions] is null.
     *
     * **A run that cannot open what an earlier run sealed does not fall back to the host's plain store** ([ProtectedStorage],
     * SWR-MG-13): it holds those keys in memory for the run and writes nothing to them on disk, so the sealed data is neither
     * read as ciphertext nor overwritten with plaintext. [storageProtection] says which of the three states this run is in.
     */
    /** Keeps the window out of capture while a screen that asks is on show (REQ-SW03-36 (b)); the screens reach it through [LocalScreenCaptureGuard]. */
    val screenCaptureGuard = ScreenCaptureGuard(platform.screenCaptureBlocker)

    /** Keeps the screen on while a direct move, a clear or an erase needs it (SWR-MG-06, SWR-MG-10, SWR-MG-17); the screens reach it through [LocalScreenAwakeGuard]. */
    val screenAwakeGuard = ScreenAwakeGuard(platform.screenKeeper)

    /** The host's key stores as this run found them, asked for once: a computer that has none looks again each time, which can take a minute. */
    private val dataKeyStore = platform.secretKeyStore
    private val ownerKeyStore = platform.ownerKeyStore

    /**
     * The person's presence for UHDR (`NP-APP-PRESENCE-001`), or null when the gate is not on: no host supplies [PlatformServices.gatedKeyStore]
     * yet, and a host that does answers [GatedSecretKeyStore.isEnabled] false until the person turns it on, so this is null and storage opens as before.
     * Starts locked; the screens ask ([PresenceGate]) before showing anything.
     */
    val presenceLock: PresenceLock? = platform.gatedKeyStore?.takeIf { gateIsOn(it) }?.let { gated ->
        PresenceLock(gated, nowMs, wallMs = wallMs)
    }

    /**
     * Whether storage opens gated: the host says the gate is on, **or a protected value is sealed under a key other than the device key**,
     * which on this install can only be the gated key (`REQ-PRES-11` (b), `OI-PRIV-62` H2). A flag or record that was lost or misread
     * then does not open the person's data ungated, where the next write would seal it again under a key the device releases alone.
     */
    private fun gateIsOn(gated: life.neurone.core.common.GatedSecretKeyStore): Boolean {
        val secrets = dataKeyStore ?: return false
        if (gated.isEnabled) return true
        val keys = runCatching { EncryptedKeyValueStore.uhdrKeys() }.getOrNull() ?: return false
        return runCatching { ProtectedStorage.holdsValueSealedElsewhere(platform.keyValueStore, secrets, keys) }.getOrDefault(true)
    }

    init {
        // Checks the background timeout while the window stays open but unfocused (`REQ-PRES-03`); the foreground event checks it at once.
        presenceLock?.let { lock -> scope.launch { while (true) { kotlinx.coroutines.delay(PRESENCE_TICK_MS); lock.tick() } } }
    }

    /** What this run keeps goes to the host's store through here, so that it stops when the data is cleared or erased ([ownFiles], [stopAfterClear]). */
    private val hostStore = RunStore(platform.keyValueStore)

    private val protectedStorage: ProtectedStorage = run {
        val gated = platform.gatedKeyStore?.let { hostStore.keys(it) }
        val lock = presenceLock
        val secrets = dataKeyStore?.let { hostStore.keys(it) }
        val users = if (gated != null && lock != null && secrets != null) {
            ProtectedStorage.openGated(hostStore, secrets, gated, lock, { EncryptedKeyValueStore.uhdrKeys() }, { EncryptedKeyValueStore.deviceTierKeys() })
        } else if (gated != null) {
            // A host that offers the gate fails closed over a value sealed under the gated key (`REQ-PRES-11` (b)).
            ProtectedStorage.openOnGateHost(hostStore, secrets) { EncryptedKeyValueStore.uhdrKeys() }
        } else {
            ProtectedStorage.open(hostStore, secrets) { EncryptedKeyValueStore.uhdrKeys() }
        }
        // The warranty owner's keys under the owner's own key, in neither user tier, so a user's move off this device has no effect on
        // them (`REQ-SHDR-10` (e); the principal, 2026-11-30, `OI-PRIV-63`). Named first, never chained onto the last branch: a call after
        // the closing brace belongs to the inner `if` alone, and the gated run then opened with no owner's tier at all.
        users.withOwnerTier(hostStore, ownerKeyStore?.let { hostStore.keys(it) }, secrets)
    }

    /** What turning the gate on or off came to. */
    enum class PresenceChange {
        /** Done. It takes effect the next time the app opens, because storage is opened once per run. */
        CHANGED,

        /** The gate was not turned on: no backup exists yet (`REQ-PRES-08`). The screen asks for one first. */
        BACKUP_REQUIRED,

        /** The host could not (the person declined the prompt, or the move of the sealed data failed); nothing changed. */
        REFUSED,

        /** A passphrase was chosen and it is shorter than the core's minimum; nothing changed. */
        PASSPHRASE_TOO_SHORT,
    }

    /** Whether this host offers the gate, and whether the person has it on. */
    val presenceAvailable: Boolean get() = platform.gatedKeyStore != null
    val presenceEnabled: Boolean get() = platform.gatedKeyStore?.isEnabled == true

    /** A backup the person completed, under a code or passphrase they hold, exists: the backup screens record the time of each (`ScheduledBackup.LAST_KEY`). */
    fun hasRecoverableBackup(): Boolean = keyValueStore.getString(life.neurone.shared.migration.ScheduledBackup.LAST_KEY) != null

    /** The host's key when its presence is a passphrase the person sets (a host with no device credential, `REQ-PRES-06`), else null. */
    val presencePassphraseKey: PassphraseKey? get() = platform.gatedKeyStore as? PassphraseKey

    /**
     * Turn the gate on. Refused until a backup exists. A passphrase host needs [passphrase]: it is what the data key is wrapped under, so
     * there is no gate without one. **There is no turning it off**: UHDR protection is never made weaker (`CLAUDE.md` §5.1, `REQ-PRES-09`).
     */
    suspend fun turnOnPresenceGate(passphrase: String? = null, reason: String = ""): PresenceChange {
        val gated = platform.gatedKeyStore ?: return PresenceChange.REFUSED
        if (PresenceEnablement.decide(hasRecoverableBackup()) is PresenceEnablement.Decision.BackupRequired) return PresenceChange.BACKUP_REQUIRED
        val byPassphrase = gated as? PassphraseKey
        if (byPassphrase != null) {
            if (passphrase == null) return PresenceChange.REFUSED
            return when (runCatching { byPassphrase.setPassphrase(passphrase) }.getOrDefault(PassphraseResult.FAILED)) {
                PassphraseResult.OK -> PresenceChange.CHANGED
                PassphraseResult.TOO_SHORT -> PresenceChange.PASSPHRASE_TOO_SHORT
                else -> PresenceChange.REFUSED
            }
        }
        val done = runCatching { gated.enable(reason) }.getOrDefault(false)
        return if (done) PresenceChange.CHANGED else PresenceChange.REFUSED
    }

    /** How the protected keys are held on this run; the screens tell the person when it is not [StorageProtection.SEALED]. */
    val storageProtection: StorageProtection = protectedStorage.state

    private val encrypted: EncryptedKeyValueStore? = protectedStorage.sealing

    /**
     * The install's store as a migration carries and clears it (`SWR-MG-01`, `SWR-MG-09`): each per-person value whole, every person's
     * entry under their profile, so a backup and its restore keep every person's state and keep it theirs (`REQ-SW03-47` (a)). The
     * backup, restore and move screens use it, and the clear in its own way ([clearStore]); every store and other screen reads through
     * [keyValueStore].
     */
    val installStore: KeyValueStore = protectedStorage.store

    /** [installStore] for the clear, which goes on writing after the rest of the run is shut out ([RunStore]). Nothing it writes is sealed. */
    internal val clearStore: KeyValueStore = object : KeyValueStore by platform.keyValueStore {
        override fun getString(key: String): String? = installStore.getString(key)
    }

    /**
     * The keys kept per person (`REQ-SW03-47` (a)), from the core's one list. A run whose core cannot name them cannot name the sealed
     * keys either, so it is unsealed and keeps one value per install, as every run did before profiles; no host ships without the core.
     */
    private val perPersonKeys: Set<String> = runCatching { EncryptedKeyValueStore.perPersonKeys() }.getOrDefault(emptySet())

    /**
     * Whose state is open (`REQ-SW03-47`; the user, 2026-12-09, `OI-PRIV-59`): the active profile, read from the stored choice, so every
     * store that reads at an unlock knows it whatever order the stores' listeners run in. Built before any store, so its own listener runs
     * first. Opening is still a selection: the login per profile (`REQ-SW03-47` (c)) is not built.
     */
    val openProfile: life.neurone.core.profile.OpenProfile =
        life.neurone.core.profile.OpenProfile(presenceLock) { life.neurone.core.profile.OpenProfile.persistedActive(installStore) }

    private val personView = life.neurone.core.profile.ProfileScopedKeyValueStore(installStore, perPersonKeys) { openProfile.whose }

    /**
     * The store as the open person sees it (`REQ-SW03-47` (a), (b)): a per-person key reads and writes the open profile's entry only, and
     * with no profile open reads as absent and keeps nothing, so the research and analytics gates are closed, no protocol that needs
     * treatment consent runs and no session is recorded to anyone. Every other key is the install's and passes through.
     */
    val keyValueStore: KeyValueStore = personView

    /**
     * The held-change record (`REQ-PRES-12` (a), (b)): on a gated run whose tiers opened, a change a store holds while locked is also
     * written there, sealed so the app cannot read it back until the person is present, and replayed at the next unlock. Null on a run
     * with no gate, or whose storage is held in memory (`StorageProtection.LOCKED`): there is nothing to keep it in.
     */
    private val heldChanges: life.neurone.core.common.HeldChanges? = run {
        val lock = presenceLock ?: return@run null
        val gated = platform.gatedKeyStore ?: return@run null
        if (storageProtection != StorageProtection.SEALED) return@run null
        life.neurone.core.common.HeldChanges(hostStore, installStore, gated, lock)
    }

    // The remembered hub's id is a sealed key (SWR-MG-16): a central that read the host's raw store would see it as ciphertext.
    init { platform.bleCentral.useIdentityStore(keyValueStore) }

    /** Withdrawn people's old analytics IDs, kept until the erasure relay has answered for each (`REQ-SW03-19`). */
    val analyticsErasureQueue = AnalyticsErasureQueue(keyValueStore, platform.httpTransport, sealedOpen = { presenceLock?.isUnlocked != false }) { platform.analyticsConfig?.baseUrl }

    /**
     * The upgrade that introduces profiles (`REQ-SW03-47` (f)): every value from before profiles is kept apart, the shared withdrawals
     * reach every profile (one made later too, before its first consent decision), the history goes to the only profile (or stays
     * apart), and the shared analytics ID is queued for erasure.
     */
    private val profileUpgrade = life.neurone.core.profile.ProfileUpgrade(installStore, perPersonKeys) { id -> analyticsErasureQueue.enqueue(id) }

    // Run whenever the values can be read, before any per-person store reads them: now with no gate, and at each unlock, by a listener
    // registered before any store's. It changes nothing once every value is in the per-person form.
    //
    // An install that holds no profile is then given its first, unnamed, and it is opened (REQ-SW03-47; REQ-ONBOARD-01 (a)): every person's
    // state is kept with a profile, so a change held while locked lands with someone, and the age declaration is still the first thing a
    // new install asks. Made after the upgrade, so nothing from before profiles is attributed to it, and given the withdrawals before its
    // first decision.
    private fun runProfileUpgrade() {
        runCatching {
            profileUpgrade.run()
            if (life.neurone.core.protocol.NPLimitsStore.openFirstProfile(installStore) != null) {
                profileUpgrade.giveWithdrawals()
                openProfile.reread()
            }
        }
    }

    init {
        if (presenceLock == null || presenceLock.isUnlocked) runProfileUpgrade()
        presenceLock?.onStateChanged { state -> if (state == life.neurone.core.common.PresenceState.UNLOCKED) runProfileUpgrade() }
    }

    /**
     * Where the cloud credentials are kept, or null on a run whose storage would keep them in the clear (`SWR-MG-19` (l), `OI-PRIV-14`):
     * [CredentialStore.over] answers only for sealed storage, or for a locked run that holds them in memory until the app closes. Asked on
     * every host, sign-in or not, because asking is also what removes a credential an earlier run left in the clear.
     */
    private val cloudCredentials: life.neurone.core.cloudauth.CredentialStore? = life.neurone.core.cloudauth.CredentialStore.over(protectedStorage)

    /**
     * True when this host could sign in to a cloud provider and this run has nowhere protected to keep what a sign-in returns, so
     * [cloudAuth] is null. Settings says so in place of the cloud accounts button.
     */
    val cloudUnavailableUnprotected: Boolean =
        platform.httpTransport != null && platform.authorizationLauncher != null && cloudCredentials == null

    /**
     * Sign-in to the cloud providers and the credentials it returns (SWR-MG-19), or null on a host that lacks any of three things:
     * [PlatformServices.httpTransport] to reach the providers with, an [PlatformServices.authorizationLauncher] to show their pages with
     * (the browser has no transport, so it has none), or protected storage to keep the credentials in ([cloudCredentials]). The credentials
     * are sealed at rest under `np.cloud.accounts` (SWR-MG-16) and never move in a migration (SWR-MG-01); on a locked run they are held in
     * memory and forgotten when the app closes. [cloudAuthConfig] is the build's provider registrations; a provider it does not hold fails
     * its sign-in with NOT_CONFIGURED.
     */
    val cloudAuth: life.neurone.core.cloudauth.CloudAuth? = run {
        val transport = platform.httpTransport
        val launcher = platform.authorizationLauncher
        val vault = cloudCredentials
        if (transport == null || launcher == null || vault == null) null
        else life.neurone.core.cloudauth.CloudAuth(transport, vault, cloudAuthConfig, launcher, redirectPlatform = platform.redirectPlatform)
    }

    /** The cloud accounts screen's state and actions, or null where there is no [cloudAuth] (SWR-MG-20). */
    val cloudAccounts: life.neurone.shared.cloud.CloudAccountsModel? = cloudAuth?.let { life.neurone.shared.cloud.CloudAccountsModel(it, onChanged = { cloudBackup?.refresh() }) }

    /** The common PostHog backend where the build has a usable host, token and transport; otherwise the host's own (none). */
    private val analyticsBackend: AnalyticsBackend = analyticsBackendOver(keyValueStore)

    /** The analytics backend over [store]: the common PostHog one where the build has one, else the host's own (none). */
    private fun analyticsBackendOver(store: KeyValueStore): AnalyticsBackend =
        platform.analyticsConfig?.takeIf { it.usable }?.let { config ->
            platform.httpTransport?.let { PostHogAnalyticsBackend(store, it, config, scope) }
        } ?: platform.analyticsBackend

    /** The open person's research analytics gate; each person has their own ID and gate (`REQ-SW03-47` (a)), and the erase reaches every ID. */
    val researchAnalyticsGate = ResearchAnalyticsGate(
        keyValueStore, analyticsBackend, analyticsErasureQueue, scope,
        everyId = { personView.everyValue(PostHogAnalyticsBackend.ID_KEY) }.takeIf { analyticsBackend is PostHogAnalyticsBackend },
    )
    /** The warranty owner's records, one per helmet, apart from every user's data (`REQ-SHDR-10`). */
    val warrantyOwnerStore = WarrantyOwnerStore(keyValueStore, staging = platform.shdrStaging)

    /** The warranty owner's recovery code, for the owner's own bundle and never a user's (`REQ-SHDR-10` (q)). */
    val ownerRecoveryCode = life.neurone.shared.migration.OwnerRecoveryCode(
        keyValueStore, protectedStorage.ownerSealer,
        keptSealed = { protectedStorage.keepsFromTheClear(EncryptedKeyValueStore.OWNER_BACKUP_KEY) },
    )

    /**
     * The run that writes the warranty owner's bundle to a place, and the one that restores it (`REQ-SHDR-10` (s)): apart from every user's
     * backup, and only while the owner is logged in. The owner's screens call it (`REQ-SHDR-10` (t)), and so does [ownerBackupSchedule].
     */
    val ownerBackup = life.neurone.shared.migration.OwnerBackup(
        keyValueStore, ownerRecoveryCode, loggedIn = { presenceLock?.isUnlocked != false }, onRestored = { ownerRecordsReadable() },
    )
    private val ownerRoles = life.neurone.core.analytics.OwnerRoleRecord(keyValueStore)

    /** Who owns the helmets on this install, and the hand-over from one profile here to another (`REQ-SW03-48` (f), (h)). */
    val ownerHandOver = life.neurone.shared.migration.OwnerHandOver(
        ownerRoles, ownerRecoveryCode, ownerBackup,
        profiles = { if (openProfile.isKnown) limitsStore.profiles.map { it.id }.toSet() else null },
    )

    /**
     * The warranty owner's automatic backup (`REQ-SHDR-10` (u)), on a schedule of its own and never part of a user's ([scheduledBackup]):
     * only while the owner is logged in with their own profile open.
     */
    val ownerBackupSchedule = life.neurone.shared.migration.OwnerBackupSchedule(
        keyValueStore, ownerRecoveryCode, ownerBackup, place = { backupPlace.value },
        mayRun = { presenceLock?.isUnlocked != false && openProfile.isKnown && ownerHandOver.mayBackUp(openProfile.id) },
    )

    /** Make the owner's automatic backup if one is due, without holding up what asked. */
    fun runOwnerBackupIfDue() { scope.launch { ownerBackupSchedule.runIfDue() } }
    val warrantyAnalyticsGate = WarrantyAnalyticsGate(warrantyOwnerStore)
    /**
     * The warranty owner's two general-consent prompts (`REQ-SHDR-12`): built on the owner's store and gate only, never on a
     * user's consent (`CLAUDE.md` §6.0).
     */
    val generalShdrConsentPrompts = GeneralShdrConsentPrompts(warrantyOwnerStore, warrantyAnalyticsGate)

    /**
     * The warranty owner's enrolment of each helmet in the SHDR characterisation programme (`NP-FW-EMMC-002` §H, `REQ-SHDR-09`),
     * kept in the owner's store. The helmet's report that its window has ended reaches it here ([composeCharacterisationWindow]).
     */
    val characterisationEnrolmentGate = CharacterisationEnrolmentGate(warrantyOwnerStore, warrantyAnalyticsGate)

    /** Whether the connected helmet's owner lets it report, as the upload asks it: the owner need not be logged in (`REQ-SHDR-10` (l)). */
    private val fleetUploadGate by lazy { FleetUploadGate(FleetUploadRecords(protectedStorage.fleetUploadStore, staging = platform.shdrStaging)) }

    /**
     * The list the fleet returned with this install's last upload, on its way to the helmet (`SWR-PF-02` (a), (d)). Every install reads
     * the set from the helmet, this one too, so nothing here is shown.
     */
    private val predictionOffer = life.neurone.core.prediction.PredictionOffer { hub, list -> gattManager.replacePredictedFaults(hub, list) }

    /** Which of the connected helmet's predicted faults are shown, to whom, and how often each was put off (`SWR-PF-03` to `-05`). */
    val predictionReminders = life.neurone.core.prediction.PredictionReminders(keyValueStore, readable = { protectedStorage.isReadable })

    /** Changes when [predictionReminders] was given another set, or none: a screen that shows them reads them again. */
    val predictionsRead = kotlinx.coroutines.flow.MutableStateFlow(0)


    /**
     * The SHDR fleet uploader, gated only by the warranty owner's consent (`REQ-SHDR-01`), on a host that can pin the relay's
     * certificate (`REQ-SHDR-04`); null elsewhere. Its token store is the sealed one, so a helmet's token never leaves it in the clear.
     */
    val fleetUploader: FleetUploader? =
        platform.fleetTransport(FleetConfig.RELAY_HOST, FleetConfig.PINNED_SPKI_HASHES)?.let {
            // The upload's own view of the owner's records: a past consent uploads on connection even when the owner has not logged in
            // (`REQ-SHDR-10` (l); the principal, 2026-12-01). It opens the owner's consent, the hub token and the staged records, and
            // nothing else of the owner's (the user, 2026-12-09, `OI-PRIV-89` Q4 A). The screens keep [warrantyOwnerStore], which the
            // login closes.
            FleetUploader(
                SealedDeviceTokenStore(protectedStorage.fleetUploadStore),
                fleetUploadGate,
                it,
                // Where the screens and the token's collector write the owner's store, the main thread: the upload's own steps on that
                // store run there too, so none of them interleaves with a custody end or a revoke (`REQ-SHDR-08`, `REQ-SHDR-09` (d)).
                storeContext = FleetUploadWiring.storeContext(scope),
                // The gateway's signed key list, fetched through the relay on the same pinned transport and kept in the install's
                // own store, not the owner's (`NP-INFRA-001` §3.3c, `REQ-SHDR-20`). The upload reads it off the store context.
                keyList = life.neurone.core.analytics.FleetKeyList(it, keyValueStore),
                onPredictions = { hub, list -> predictionOffer.received(hub, list) },
            )
        }
    /**
     * The reminder posted, while locked, a week before a held withdrawal's erasure window ends (`REQ-SW03-47` (g)); none where the host
     * has no notifications (the desktop app, the web).
     */
    private val heldWithdrawalAlerts: life.neurone.core.consent.HeldWithdrawalAlerts? =
        platform.reminderNotifier?.let { HeldWithdrawalReminders(it, scope, textReader) }

    val consentStore: ConsentStore = ConsentStore(
        keyValueStore,
        researchAnalyticsGate,
        // The token that joins a person's suggestions goes when the portal opt-in or blanket consent does (`OI-PRIV-08` (3)).
        onPortalIdentityWithdrawn = { researchSuggestionStore.forgetAuthorToken() },
        lock = presenceLock,
        heldChanges = heldChanges,
        // A withdrawal made while locked on an install of several people is made for the person who says it was theirs, and
        // another person's waits in their own state until their profile is opened (`REQ-SW03-47` (g)).
        openProfileId = { openProfile.id },
        profileIds = { life.neurone.core.profile.OpenProfile.profileIds(installStore) },
        stateOf = { personView.pinnedTo(it) },
        alerts = heldWithdrawalAlerts,
    )

    /**
     * The person's consent to be treated, per modality (`NP-SW-001` `SWR-TC-01`, `SWR-TC-02`). One consent for every modality; the
     * upload refuses a protocol using a modality without it (`SWR-TC-04`) and the protocol menu shows it yellow (`SWR-TC-05`).
     */
    val treatmentConsentStore: life.neurone.core.consent.TreatmentConsentStore =
        life.neurone.core.consent.TreatmentConsentStore(keyValueStore, presenceLock, heldChanges = heldChanges)

    /**
     * The folder the person has chosen to keep a backup in, for a host that offers the choice ([PlatformServices.folderPlaces]);
     * null for a host with a fixed place or none. Common to every host that has folders.
     */
    val backupFolder: life.neurone.shared.migration.BackupFolderModel? =
        platform.folderPlaces?.let { life.neurone.shared.migration.BackupFolderModel(it, keyValueStore) { presenceLock?.isUnlocked != false } }

    /**
     * Which cloud account the backup is kept in, if the person chose one (SWR-MG-21); null on a host with no [cloudAuth]. It keeps the
     * backup and nothing else: a cloud place carries no migration and no recordings.
     */
    val cloudBackup: life.neurone.shared.cloud.CloudBackupModel? =
        cloudAuth?.let { auth -> platform.httpTransport?.let { life.neurone.shared.cloud.CloudBackupModel(auth, it, keyValueStore) { presenceLock?.isUnlocked != false } } }

    // The choice made in an earlier run takes effect now, so the automatic backup does not wait for a screen to be opened.
    init { cloudBackup?.let { model -> scope.launch { model.refresh() } } }

    /** The place the backup, restore and clear screens use: the cloud account the person chose, else the chosen folder, else the host's own fixed place. */
    val backupPlace: StateFlow<MigrationPlace?> = run {
        val local: StateFlow<MigrationPlace?> = backupFolder?.place ?: kotlinx.coroutines.flow.MutableStateFlow(platform.migrationPlace)
        val cloud = cloudBackup?.place
        if (cloud == null) local
        else kotlinx.coroutines.flow.combine(cloud, local) { c, l -> c ?: l }
            .stateIn(scope, kotlinx.coroutines.flow.SharingStarted.Eagerly, cloud.value ?: local.value)
    }

    /** The items a migration carries that are not plain keys: the withdrawal records (`SWR-MG-04`). */
    val migrationItems: List<life.neurone.core.migration.MigrationItemStore> =
        listOf(
            // Each person's withdrawals under their profile (`REQ-SW03-47` (a)), applied to that person whoever is open.
            life.neurone.core.profile.ProfileConsentMigrationAdapter(personView, openProfile, consentStore, ::consentOfProfile) {
                life.neurone.core.profile.OpenProfile.profileIds(installStore)
            },
        )

    /** The move from this phone straight to another one that is in hand (SWR-MG-10). */
    val sending = life.neurone.shared.migration.SendingPhone(scope, platform.linkTransport, installStore, migrationItems)

    /**
     * A consent store for [id]'s profile when it is not the open one: a restore applies each person's withdrawals to that person
     * (`REQ-SW03-47` (a)), and what follows a withdrawal reaches that person's own analytics ID and portal token, never the open
     * person's. Built for the call and dropped; it reads and writes [id]'s entries only. Used while the values can be read.
     */
    private fun consentOfProfile(id: String): ConsentStore {
        val person = personView.pinnedTo(id)
        val gate = ResearchAnalyticsGate(person, analyticsBackendOver(person), analyticsErasureQueue, scope)
        return ConsentStore(person, gate, onPortalIdentityWithdrawn = { ResearchSuggestionStore(person, portalOptedIn = { false }).forgetAuthorToken() })
    }

    /**
     * The automatic health-data backup (SWR-MG-03): off until the person turns it on while making a backup, then made again at launch
     * and hourly while the app stays open, whenever the last is over 20 hours old. Only the host's folder place can run unattended.
     */
    /**
     * The recordings the person deleted that a folder backup may still hold (`REQ-SW03-37` (b); `OI-PRIV-80` (2)): UHDR, in the person's own
     * store. Every backup and restore leaves them out and removes them from the set it opens.
     */
    val deletedRecordings = life.neurone.shared.migration.DeletedRecordings(keyValueStore)

    /**
     * The UHDR folder as the app reads it, every recording sealed at rest (`REQ-SW03-87`; `OI-EDF-01`, the principal, 2026-12-11): under a
     * key kept sealed under the data key of the person's UHDR on a sealed run, in the clear only on a run whose UHDR is in the clear, and
     * not written at all on a run that cannot reach its key. The download, the backup and its restore, the deletion and the export all go
     * through it; null where the host keeps no recordings (the browser).
     */
    val recordingsFolder: life.neurone.shared.session.SealedUhdrFolder? = platform.uhdrFolder?.let { host ->
        life.neurone.shared.session.SealedUhdrFolder(
            host,
            key = encrypted?.takeIf { storageProtection == StorageProtection.SEALED }?.let { life.neurone.shared.session.RecordingKey(keyValueStore, it) },
            plainAllowed = storageProtection == StorageProtection.UNSEALED,
        )
    }

    // A recording an earlier build kept in the clear, or one that landed while its key was out of reach, is sealed at every launch.
    init { recordingsFolder?.let { folder -> scope.launch { folder.sealWaiting() } } }

    /** The recordings in the UHDR folder, sealed beside each health-data backup and put back by its restore; null where the host keeps none. */
    val waveformBackup: life.neurone.shared.migration.WaveformBackup? =
        recordingsFolder?.let { life.neurone.shared.migration.WaveformBackup(it, deleted = deletedRecordings) }

    /**
     * Removing the recordings the person deletes from every folder backup the app can open (`REQ-SW03-37` (b); `OI-PRIV-80` (2), the
     * principal, 2026-12-11): at once from a set the automatic backup's kept key opens, else at the next backup or restore there. Null where
     * the host keeps no recordings.
     */
    val recordingsRemoval: life.neurone.shared.migration.BackupRecordingsRemoval? = waveformBackup?.let { waveforms ->
        life.neurone.shared.migration.BackupRecordingsRemoval(::recordingFolders, { scheduledBackup.keptKey() }, waveforms, deletedRecordings)
    }

    /**
     * The folder backups this app can open: on a host with folders, its default folder and the folder the person chose (kept even while
     * it cannot be reached, so a drive plugged in again is still reached); otherwise the host's fixed place, where it can hold recordings.
     * A cloud account holds none (SWR-MG-21), and a folder the person no longer uses is not known.
     */
    private fun recordingFolders(): List<life.neurone.shared.migration.RecordingsFolder> {
        val places = platform.folderPlaces
            ?: return listOfNotNull(platform.migrationPlace?.takeIf { it.carriesRecordings }?.let { p -> life.neurone.shared.migration.RecordingsFolder(p.id) { p } })
        val chosen = keyValueStore.getString(life.neurone.shared.migration.BACKUP_FOLDER_KEY)?.takeIf { it.isNotBlank() }
        return listOfNotNull(places.defaultFolder, chosen).distinct().map { f -> life.neurone.shared.migration.RecordingsFolder(f) { places.placeAt(f) } }
    }

    val scheduledBackup = life.neurone.shared.migration.ScheduledBackup(
        { backupPlace.value }, installStore, migrationItems, waveforms = waveformBackup, onChange = { syncBackgroundSchedule(); syncLoginItem() },
        // The kept code or passphrase only where it is sealed at rest (`SWR-MG-13` (e), `OI-PRIV-61`): never in an unsealed run's plain store.
        secretKeptSealed = {
            storageProtection == StorageProtection.SEALED &&
                protectedStorage.keepsFromTheClear(life.neurone.shared.migration.ScheduledBackup.SECRET_KEY)
        },
        // The kept backup key is sealed under the key of the tier `np.backup.auto-secret` is in (`OI-PRIV-65` (2)); a run whose
        // storage is not sealed has no sealer and keeps nothing.
        sealer = encrypted,
    )

    /** The backup into a folder, a cloud account or a file that is in hand (SWR-MG-02). */
    val backingUp = life.neurone.shared.migration.BackingUpPhone(scope, backupPlace) { into ->
        // Automatic backup needs a place the app can write without a dialog, so not a file; and a folder can hold the recordings beside the
        // bundle and can be checked, where a file holds the bundle alone.
        val unattended = into.chosen != null
        life.neurone.shared.migration.MigrationBackupModel(
            into.place, installStore, migrationItems,
            scheduled = scheduledBackup.takeIf { unattended }, waveforms = waveformBackup.takeIf { unattended }, storageChecks = unattended,
        )
    }

    private val restored = kotlinx.coroutines.flow.MutableStateFlow<life.neurone.shared.migration.RestoreReport?>(null)

    /**
     * What a restore did, from a backup or from another phone. The profile it opened may be another person's (`REQ-SW03-47`), so no screen of
     * a person's says it: the app does, before anything else, until it is read ([acknowledgeRestore]; `SWR-MG-03`).
     */
    val restoreReport: StateFlow<life.neurone.shared.migration.RestoreReport?> = restored

    /** The restore from a folder, a cloud account or a file that is in hand (SWR-MG-03). */
    val restoring = life.neurone.shared.migration.RestoringPhone(scope, backupPlace, onDone = { restored.value = it }) { from ->
        life.neurone.shared.migration.MigrationRestoreModel(
            from.place, installStore, migrationItems,
            waveforms = waveformBackup.takeIf { from.chosen != null }, storageChecks = from.chosen != null, onRestored = ::reloadAfterRestore,
        )
    }

    /** The move from another phone straight to this one that is in hand (SWR-MG-10). */
    val receiving = life.neurone.shared.migration.ReceivingPhone(scope, onDone = { restored.value = it }) {
        life.neurone.shared.migration.LinkReceiveModel(platform.linkTransport, installStore, migrationItems, onRestored = ::reloadAfterRestore)
    }

    fun acknowledgeRestore() { restored.value = null }

    /**
     * A restore, from a backup or from another phone, wrote the carried keys straight to the store, under every store that read them when
     * the app started: each reads them again, so the restored protocols, history and limits show and are not written over by the next save
     * (`OI-PRIV-19`, `SWR-MG-10`). Called once for a restore, before it waits for anything ([life.neurone.core.migration.MigrationFlow.run]):
     * a second time would forget the download of a session that ended in between (`REQ-SW03-13`).
     */
    fun reloadAfterRestore() {
        // The gate closed on a restore and cut it short: nothing can be read now, and each store reads its keys again at the unlock.
        if (presenceLock?.isUnlocked == false) return
        // A bundle from before profiles brings values in the old form: they are kept apart like any other (REQ-SW03-47 (f)).
        runProfileUpgrade()
        // Each by itself: a store may write as it reads, and one that cannot (a full disk) must not keep the others from what was restored.
        listOf<() -> Unit>(
            { limitsStore.reloadFromStorage() },
            // The restore brings the profiles and the one chosen: the stores read the person it names, or no one.
            { openProfile.select(limitsStore.activeProfileId) },
            { consentStore.personChanged() },
            { treatmentConsentStore.personChanged() },
            { researchSuggestionStore.personChanged() },
            { keepCompileWarningsForTheirPerson() },
            { sessionHistoryStore.reloadFromStorage() },
            { wavelengthRulesStore.reloadFromStorage() },
            { protocolLibrary.reloadFromStorage() },
            { refreshUnreadableHealthData() },
        ).forEach { runCatching(it) }
    }

    /**
     * The owner's records can be read where a moment ago they could not: the owner logged in, or a restore brought them. A window that
     * ended meanwhile found the enrolment closed, so the report the link still holds is applied now; and the owner's lock on the
     * helmet's lights, which read as absent, is put in force.
     */
    private fun ownerRecordsReadable() {
        CharacterisationWindowWiring.apply(gattManager.characterisationWindow.value, gattManager.hubIdentifier.value, characterisationEnrolmentGate)
        refreshStealth()
    }

    private val unreadable = kotlinx.coroutines.flow.MutableStateFlow(false)

    /**
     * Whether to tell the person that some of their saved health data could not be opened (`REQ-PRES-09` (d), #936): on an unlocked gated
     * run, a UHDR value opens under no key because the system deleted the gated key (the screen lock or passcode was removed), and the
     * person has not yet been told about that value. A restore brings the data back; what it does not carry stays unreadable on disk, so
     * the person dismisses the notice ([acknowledgeUnreadableHealthData]) and it comes back only if another value turns out unreadable.
     */
    val unreadableHealthData: StateFlow<Boolean> = unreadable

    private fun unreadableAcknowledged(): Set<String> =
        runCatching { keyValueStore.getString(UNREADABLE_ACKNOWLEDGED_KEY) }.getOrNull()?.split("\n")?.filter { it.isNotEmpty() }?.toSet() ?: emptySet()

    private fun refreshUnreadableHealthData() {
        unreadable.value = (protectedStorage.unopenableHealthData() - UNREADABLE_ACKNOWLEDGED_KEY - unreadableAcknowledged()).isNotEmpty()
    }

    /** The person has read the notice: the values unreadable now are not shown again. The record is sealed under the new gated key. */
    fun acknowledgeUnreadableHealthData() {
        val now = protectedStorage.unopenableHealthData() - UNREADABLE_ACKNOWLEDGED_KEY
        runCatching { keyValueStore.putString(UNREADABLE_ACKNOWLEDGED_KEY, (unreadableAcknowledged() + now).sorted().joinToString("\n")) }
        refreshUnreadableHealthData()
    }

    /**
     * Whether the person's saved data cannot be read on this run: the keystore could not be used ([StorageProtection.LOCKED]), or the
     * presence gate is closed. Either way "the automatic backup is off" is not an answer the run has: it is "not known" (`OI-PRIV-19`).
     */
    private val savedDataUnreadable: Boolean
        get() = storageProtection == StorageProtection.LOCKED || presenceLock?.isUnlocked == false

    /**
     * Keep the system's wake-up request in step with the automatic backup: asked for while it is on and there is a folder, withdrawn
     * otherwise. A run whose saved data cannot be read ([savedDataUnreadable]) knows nothing about whether it is on, so
     * it asks again and withdraws nothing.
     */
    fun syncBackgroundSchedule() {
        val scheduler = platform.backgroundBackup ?: return
        val interval = life.neurone.shared.migration.ScheduledBackup.INTERVAL_SECONDS
        if (savedDataUnreadable || (scheduledBackup.isOn && backupPlace.value != null)) scheduler.request(interval)
        else scheduler.cancel()
    }

    /**
     * Starting at sign-in exists for the automatic backup, so it ends with it: while the backup is off the app is not set to start by
     * itself (`REQ-SW03-28`). A run that could not open the saved data knows nothing about whether the backup is on, and leaves it alone.
     */
    /**
     * Remove the keys an earlier build kept in the clear, one per person (`OI-PRIV-19` (3)); each held a device count, which names no session now (`OI-PRIV-41` Q1). Those builds
     * named a person by the profile's old tag, which every profile still has, so the keys can be found without listing the store.
     * Run once the profiles can be read: at launch with no gate, and at each unlock with one.
     */
    private fun migrateLegacyFaultLedgers() {
        if (!limitsStore.isReadable) return
        gattManager.migrateLegacyFaultLedgers(limitsStore.profiles.mapNotNull { life.neurone.core.models.ActiveUserTag.legacy(it.id) })
    }

    fun syncLoginItem() {
        val item = platform.loginItem ?: return
        if (!savedDataUnreadable && !scheduledBackup.isOn && item.isOn) item.set(false)
    }

    /**
     * What a host calls when the system wakes the app for the backup. Null when the saved data could not be opened on this run
     * (the phone has not been unlocked since it started): nothing is read or written, and the system is asked to try later. Otherwise
     * the backup is made if it is due, and the next wake-up is requested whatever happened.
     */
    suspend fun runBackgroundBackup(): life.neurone.shared.migration.ScheduledBackup.Outcome? {
        val outcome = if (savedDataUnreadable) null else scheduledBackup.runIfDue()
        if (outcome != null) finishRecordingRemovals()
        syncBackgroundSchedule()
        return outcome
    }

    /**
     * Try again to remove recordings the person deleted from a folder backup that still holds them (`REQ-SW03-37` (b)): a drive plugged in
     * again is reached at the next run, without waiting for the next backup into it. Nothing is tried while the saved data cannot be read.
     */
    private suspend fun finishRecordingRemovals() {
        val removal = recordingsRemoval ?: return
        if (!savedDataUnreadable && removal.pending) removal.retry()
    }
    /** Given the lock, so it holds no history while locked and merges a session that finishes then (`REQ-PRES-01` (d)). */
    val sessionHistoryStore = SessionHistoryStore(keyValueStore, lock = presenceLock, heldChanges = heldChanges, hasPerson = { openProfile.id != null })

    // Makes the record at the first unlock at which the gated key exists. Each store empties its own slots once it has written what
    // it took back (`HeldChanges.done`), so where this runs among the stores' listeners does not matter.
    init { heldChanges?.listen() }
    val researchSuggestionStore: ResearchSuggestionStore = ResearchSuggestionStore(keyValueStore, portalOptedIn = { consentStore.researchConsent.suggestionPortalOptIn }, lock = presenceLock, heldChanges = heldChanges)

    val gattManager = NeurOneGattManager(platform.bleCentral, scope, keyValueStore, presenceLock, heldChanges)

    /**
     * The EEG kit's recordings (`REQ-SW03-92`): sealed in the folder every recording is kept in, and none at all on a run that cannot seal
     * one, the browser included.
     */
    val eegRecordings = life.neurone.shared.eeg.EegRecordings(
        recordingsFolder, keyValueStore,
        person = { openProfile.id.takeIf { protectedStorage.isReadable } }, scope = scope,
    )
    val eegPlayback = life.neurone.shared.eeg.EegPlayback(eegRecordings, nowMs, scope)

    /**
     * The EEG kit and its live picture (`REQ-SW03-89` to `REQ-SW03-91`). Its label says simulated wherever the host's radio is a
     * simulator's. No kit has stated its contact current yet, so the contact words are "not checked".
     */
    val eegLive = life.neurone.shared.eeg.EegLiveModel(
        link = life.neurone.shared.eeg.GattEegKitLink(gattManager, platform.simulatedHub),
        keys = life.neurone.shared.eeg.EegKitKeys(keyValueStore, encrypted, readable = { protectedStorage.isReadable }),
        consent = { keyValueStore.getBoolean(life.neurone.shared.ui.OnboardingKeys.BIPA_ACCEPTED) },
        personPresent = { openProfile.id != null && protectedStorage.isReadable },
        nowMs = nowMs,
        recordings = eegRecordings,
        scope = scope,
    ).also { live ->
        // Another person, or none, or a locked app: whose signal it was is no longer who is here. A recording under way ends with it.
        openProfile.onChanged { live.stop(); eegPlayback.stop() }
        presenceLock?.onStateChanged {
            if (it != life.neurone.core.common.PresenceState.UNLOCKED) { live.stop(); eegPlayback.stop() }
            else scope.launch { eegRecordings.finishErasing() }
        }
    }
    init { scope.launch { eegRecordings.finishErasing() } }

    /** Record the open person's answer to the EEG release (`REQ-SW03-37`). A withdrawal stops the EEG at once (`REQ-SW03-91`). */
    fun setEegConsent(granted: Boolean) {
        keyValueStore.putBoolean(life.neurone.shared.ui.OnboardingKeys.BIPA_ACCEPTED, granted)
        if (!granted) eegLive.consentWithdrawn()
        protocolLibrary.updateEEGConsent(granted)
    }

    /**
     * Firmware updates (`DI-PERF-21`, `REQ-SW03-74`): the manifest and image are the ones this app release carries
     * ([PlatformServices.firmwareSource], Android and iOS; the user's ruling B, 2026-12-10, `OI-OTA-01`), and go to the hub over
     * [gattManager]. Nothing is fetched. A host with no source (the desktop and the browser, whose delivery is not settled) has the
     * screen say updates are unavailable; the hub verifies every image's signature whatever carried it.
     */
    val otaManager = life.neurone.shared.ota.OtaManager(gattManager, platform.firmwareSource, scope)

    /**
     * Download: fetching a finished session's EDF+ recording from the hub into the UHDR folder; null where the host has no such folder
     * (the browser). One at a time for the whole app.
     */
    val edfDownload: life.neurone.shared.session.EdfDownloadModel? = recordingsFolder?.let { folder ->
        life.neurone.shared.session.EdfDownloadModel(
            folder,
            connected = { gattManager.connectionState.value == life.neurone.shared.ble.ConnectionState.CONNECTED },
            ask = { gattManager.requestEdfDownload(it) },
        )
    }

    /** Writes a session into the history when the hub reports it complete, whichever screen is showing. */
    val sessionRecorder = life.neurone.shared.session.SessionRecorder(sessionHistoryStore)

    /**
     * The clear's two platform steps (SWR-MG-06, SWR-MG-09), written once: destroy the data key in the keystore, and drop the
     * link to the helmet and forget it. Null when the data is not sealed, so there is no key to destroy.
     */
    val clearActions: ClearActions? = encrypted?.let { SharedClearActions(it::destroyKey, gattManager::forgetHub, platform.gatedKeyStore, before = ::haltEegRecording) }

    /** Before a clear or an erase: the EEG stops, and nothing of it is written after the key is gone. */
    private suspend fun haltEegRecording() {
        eegLive.stop()
        eegPlayback.stop()
        eegRecordings.halt()
    }

    /** The clear once the person has confirmed it, which ends this run as an erase does (SWR-MG-06): restarted in place, or closed by the person. */
    val clearing = life.neurone.shared.migration.ClearingPhone(scope, platform.restartAfterErase.takeIf { platform.endRunAfterErase == null })

    /**
     * The phone is cleared. This run goes on only until the vendor has been asked to erase the last person's analytics IDs, and from here it
     * keeps nothing and takes no helmet.
     */
    internal fun stopAfterClear() {
        hostStore.shut()
        try { gattManager.letGo() } catch (ignored: Exception) {
            // A central that cannot disconnect now must not keep the vendor from being asked.
        }
    }

    /**
     * The app's own files, for the clear and the erase and nothing else, with the folder the person chose for the backup left out when it is
     * inside them. The folder is read from the sealed choice each time a file is listed or deleted, because it can change and because it is
     * not known until the person unlocks; locked, only the default folder is left out (`OI-PRIV-19`: an erase never needs the credential).
     *
     * The key the files were sealed under is always gone by the time they are asked for, because every try destroys it first, so from then on
     * this run keeps nothing more ([RunStore]).
     */
    val ownFiles: life.neurone.shared.migration.DeferredFileStore? = platform.migrationFiles?.let { fixed ->
        life.neurone.shared.migration.DeferredFileStore {
            hostStore.shut()
            platform.migrationFilesExcluding(backupFolder?.folder?.value) ?: fixed
        }
    }

    /**
     * The person's "erase the data on this device" (SWR-MG-17), or null on a host that does not offer it: one that can neither end its
     * run ([PlatformServices.endRunAfterErase], a computer) nor start afresh in place ([PlatformServices.restartAfterErase], a phone).
     * It works against the host's raw store and the keystore as they are, not through [keyValueStore], so it also works on a run
     * that is locked or unsealed.
     */
    val eraseDevice: life.neurone.shared.migration.EraseDeviceModel? =
        (platform.endRunAfterErase ?: platform.restartAfterErase)?.let {
            life.neurone.shared.migration.EraseDeviceModel(
                platform.keyValueStore, ownFiles, dataKeyStore, gattManager,
                gated = platform.gatedKeyStore,
                owner = ownerKeyStore,
                // The analytics ID is forgotten, queued and the relay asked BEFORE the wipe deletes the only copy (`OI-PRIV-08` (1)).
                // A locked run reads the sealed ID as absent, so what it could not read is counted too (`OI-ANALYTICS-01` (5) (b)).
                beforeWipe = {
                    haltEegRecording()
                    // An upload still waited for would be recorded in the emptied store (`SWR-MG-17` (c)), so it is recorded now.
                    runCatching { uploadRecorder.settle() }
                    researchAnalyticsGate.resetForErase() +
                        life.neurone.shared.migration.unreadableAnalyticsIds(storageProtection, platform.keyValueStore)
                },
                // Asked before the person confirms, so a locked run can say that erasing from a run where the keystore works would also reach the vendor.
                unreadableBeforeErase = { life.neurone.shared.migration.unreadableAnalyticsIds(storageProtection, platform.keyValueStore) },
                // Each provider is asked to end the app's access before the credentials are erased (SWR-MG-30 (d)); anything but a confirmation is told to the person.
                endCloudAccess = cloudAuth?.let { auth -> { auth.signOutAll().any { it.second != life.neurone.core.cloudauth.Revocation.REVOKED } } },
            )
        }

    /**
     * Closes the app from the page on which a computer says that it was cleared or erased ([PlatformServices.endRunAfterErase]). Whoever closes
     * it there has read that, so the next launch does not say it again ([RestartableAppServices.lastErase]). Null on a phone.
     */
    val closeAfterErase: (() -> Unit)? = platform.endRunAfterErase?.let { endRun ->
        {
            runCatching { ClearRecord.wasRead(platform.keyValueStore) }
            endRun()
        }
    }

    /**
     * Whether the app's files are being overwritten and deleted now. An app that ended meanwhile would leave some of them behind (SWR-MG-06).
     * Not while the network is waited for, before an erase or after a clear: its answer may never come.
     */
    val isWiping: Boolean get() = ownFiles?.isInUse == true

    /** The user's PBM wavelength rules; the descriptor compiler reads the resolved set at each upload (NP-NPPS-REF-001 §7a). */
    val wavelengthRulesStore = NPWavelengthRulesStore(keyValueStore, lock = presenceLock, heldChanges = heldChanges)

    /**
     * This installation's protocol-signing key (`NP-FW-HUB-001` §7.3 item 1, `OI-UI-KMP-07`, `REQ-SW03-73`): kept, wrapped under the data
     * key of its tier, wherever this run's storage is sealed (Android, iOS and the desktop, whose keystores hold that key). A run whose
     * storage is not sealed signs with the host's per-run signer, whose key is never kept: the browser always (it has no keystore), and a
     * host whose keystore cannot be used on this run.
     */
    val protocolSigner: life.neurone.core.session.ProtocolSigner = encrypted?.let { sealing ->
        life.neurone.core.session.InstallationProtocolSigner(
            keyValueStore, sealing, readable = { protectedStorage.isReadable }, fallback = platform.protocolSigner,
        )
    } ?: platform.protocolSigner

    /** Programming upload: compile, sign with [protocolSigner], chunk, write to the hub. */
    val protocolUploader = ProtocolUploader(
        gattManager, { wavelengthRulesStore.resolved }, treatmentConsentStore::missing,
        sending = { protocolLibrary.uploadStarting(it) }, notSent = { protocolLibrary.uploadFailed(it) }, signer = protocolSigner,
    )

    /** Consumable reminder engine, fed by the hub's CONSUMABLE_STATUS counts (SHDR-class). */
    val consumableTracker = ConsumableTracker(
        GattConsumableCountsProvider(gattManager.session, scope),
        keyValueStore,
        // OI-ACC-08: the hub owns the count; Mark replaced tells it to zero it.
        onReplaced = { gattManager.requestConsumableReset(it) },
        onReminderNotification = { reminder -> platform.reminderNotifier?.let { notifier -> scope.launch { notifier.showReminder(reminder) } } },
        lock = presenceLock,
        heldChanges = heldChanges,
    )

    val limitsStore = NPLimitsStore(keyValueStore, lock = presenceLock, heldChanges = heldChanges).also { limits ->
        // Per-user cardiac scope (NP-SW-FAULTMSG-001): the active individual profile names the person on
        // the device, by a tag worked out per helmet (REQ-FAULTMSG-01). Until a profile is chosen the device
        // keeps assuming whoever it last knew.
        fun userOf(id: String?) = id?.let { pid ->
            limits.profiles.firstOrNull { it.id == pid }?.activeUserTag?.let { NeurOneGattManager.ActiveUser(pid, it) }
        }
        gattManager.recordTagMigration = { profileId, tag -> limits.recordTagMigration(profileId, tag) }
        gattManager.activeUser = userOf(limits.activeProfileId)
        limits.onActiveProfileChanged = {
            // REQ-SW03-47: choosing a profile opens its state (a selection until the login per profile is built).
            openProfile.select(it)
            gattManager.activeUser = userOf(it)
            refreshStealth()
        }
        // SWR-IND-01: a profile's stealth choice reaches the hub when it is saved, and when the profiles are read again.
        limits.onProfilesChanged = { refreshStealth() }
    }

    /**
     * Send the hub what its indicators should show (`SWR-IND-01`, `SWR-IND-02`, `OI-PRIV-37`): the active profile's stealth
     * choice, or lit when the warranty owner forbids stealth on the helmet the link is to. With no profile named and no lock,
     * nothing is sent. Called when the active profile, a profile, the helmet or the owner's lock changes.
     */
    fun refreshStealth() {
        // The callbacks that call this are set in limitsStore's initialiser and fire only after it is built.
        val choice = limitsStore.activeProfile?.stealth
        gattManager.desiredStealth = StealthFlag.desired(choice, stealthForbidden(gattManager.hubIdentifier.value))
    }

    /** True when the warranty owner forbids stealth on [hub] (`SWR-IND-02`); false with no helmet named. */
    fun stealthForbidden(hub: String?): Boolean = hub?.let { warrantyOwnerStore.record(it)?.stealthForbidden } == true

    /** The owner's stealth lock for [hub] (`SWR-IND-02`): kept in the owner's store, and applied at once to the connected helmet. */
    fun setStealthForbidden(hub: String, forbidden: Boolean) {
        warrantyOwnerStore.update(hub) { it.copy(stealthForbidden = forbidden) }
        refreshStealth()
    }

    /**
     * Lazy because building it reads the bundled `.npps` library through the shared NPPS core, which a
     * target without that binding wired yet (OI-UI-KMP-01) cannot do. Screens that do not list
     * protocols never pay for it, or fail on it.
     */
    private val protocolLibraryLazy: Lazy<NPProtocolLibrary> = lazy {
        // The owner's offered set is the owner's, per helmet, and the library asks for it (SWR-WO-01, OI-PRIV-60); it stores none of it.
        NPProtocolLibrary(keyValueStore, lock = presenceLock, heldChanges = heldChanges, ownerWithdrawn = { warrantyOwnerStore.withdrawnFamilies(gattManager.hubIdentifier.value) },
            ownerWithdrawnShapes = { warrantyOwnerStore.withdrawnShapes(gattManager.hubIdentifier.value) })
    }

    val protocolLibrary: NPProtocolLibrary by protocolLibraryLazy

    private val sentProtocolWarnings = kotlinx.coroutines.flow.MutableStateFlow<List<String>>(emptyList())

    /** The profile that was open when the protocol [compileWarnings] is about was chosen. */
    private var warnedProfile: String? = null

    /**
     * What the compiler warned of in the protocol last sent, in words (`REQ-NPPS-71` (e)), until the person dismisses it or sends another.
     * Held here and not by a screen, because Android builds every screen again when the phone is turned. It says what the person runs, so
     * it is theirs alone: in memory only, and dropped when another profile is opened (`REQ-SW03-47`) or the presence gate locks
     * (`REQ-PRES-01` (d)).
     */
    val compileWarnings: StateFlow<List<String>> = sentProtocolWarnings

    /**
     * Show [warnings] in place of the last ones. [sender] is the profile that was open when the protocol was chosen: if it is no longer the
     * open one, they are dropped, so nobody else is shown them.
     */
    fun showCompileWarnings(sender: String?, warnings: List<String>) {
        if (sender == null || sender != openProfile.id) return
        warnedProfile = sender
        sentProtocolWarnings.value = warnings
    }

    fun dismissCompileWarnings() {
        warnedProfile = null
        sentProtocolWarnings.value = emptyList()
    }

    /** Records how each upload ended, whatever becomes of the screen it was sent from (`SWR-UP-02`), and holds what the person is told of it. */
    val uploadRecorder = UploadRecorder(scope, protocolUploader, { protocolLibrary }, { openProfile.id })

    /**
     * Whose profile is open may have changed, or is not known while locked: the warnings, and what the helmet decided, stay only for the
     * person who sent the protocol.
     */
    private fun keepCompileWarningsForTheirPerson() {
        if (warnedProfile != openProfile.id) dismissCompileWarnings()
        uploadRecorder.keepNoticeForItsPerson()
    }

    init {
        // REQ-SW03-47 (a), (b): another profile opened, or none. Each per-person store reads the newly open person's state in place of
        // the last person's; the library keeps the install's protocols and reads the person's own biometric release. A profile opened
        // for the first time is first given the withdrawals from before profiles (REQ-SW03-47 (f)), before its consent is read.
        openProfile.onChanged {
            runCatching { profileUpgrade.giveWithdrawals() }
            consentStore.personChanged()
            treatmentConsentStore.personChanged()
            sessionHistoryStore.personChanged()
            researchSuggestionStore.personChanged()
            if (protocolLibraryLazy.isInitialized()) protocolLibrary.personChanged()
            keepCompileWarningsForTheirPerson()
        }
    }

    /** Why [id]'s profile cannot be removed now, or null when it can (`REQ-SW03-48` (g)). */
    fun removalBlocked(id: String): RemovalBlocked? = when {
        ownerRoles.mayRemove(id) -> null
        ownerRoles.hasUnreadable() -> RemovalBlocked.OWNER_UNKNOWN
        else -> RemovalBlocked.HOLDS_OWNER_ROLE
    }

    enum class RemovalBlocked { HOLDS_OWNER_ROLE, OWNER_UNKNOWN }

    /**
     * Remove [id]'s profile and everything kept for that person on this install (`REQ-SW03-47` (a)): their consent and its records,
     * treatment consent, release, age declaration, history, analytics identity and portal token. Their analytics ID is queued for erasure
     * from the vendor first (`REQ-SW03-19`), since it could never be asked about again. False, changing nothing, while the presence gate is
     * locked: whose entries are whose cannot be read then. False too while the person holds the warranty owner role (`REQ-SW03-48` (g)); a
     * hand-over waiting for them goes back to its holder.
     */
    fun removeProfile(id: String): Boolean {
        if (!openProfile.isKnown || removalBlocked(id) != null) return false
        ownerHandOver.withdraw(id)
        val person = personView.pinnedTo(id)
        // A withdrawal said to be this person's and still waiting for their profile to open goes with the profile: the ID is queued
        // here, with the day the withdrawal asked for it, and its reminder is withdrawn (`REQ-SW03-47` (g)).
        val (reminders, requestedOn) = ConsentStore.heldInState(person)
        person.getString(PostHogAnalyticsBackend.ID_KEY)?.let { analyticsErasureQueue.enqueue(it, requestedOn) }
        reminders.forEach { heldWithdrawalAlerts?.cancel(it) }
        limitsStore.deleteProfile(id)
        personView.forgetProfile(id)
        eegRecordings.eraseFor(id)
        // The last profile gone, the install is given a new one, unnamed, as a new install is: its person starts at the age declaration.
        if (limitsStore.profiles.isEmpty()) {
            val first = life.neurone.core.protocol.NPIndividualProfile(name = "")
            limitsStore.saveProfile(first)
            limitsStore.setActiveProfile(first.id)
        }
        scope.launch { analyticsErasureQueue.drain() }
        return true
    }

    /**
     * What the protocol menu offers protocols for (OI-HWFIT-01): the connected helmet's tier from the hub, and whether a 1064 nm
     * smart tile is fitted. Until this existed nothing set the library's tier, so it stayed NONE and every protocol read as
     * unavailable. The tier is the hub's verdict and only decides what the menu offers; the hub gates a T2 protocol itself.
     */
    init {
        scope.launch {
            kotlinx.coroutines.flow.combine(gattManager.connectionState, gattManager.deviceTier, gattManager.zoneModules) { state, tier, modules ->
                Triple(
                    life.neurone.core.protocol.deviceTierFor(state == life.neurone.shared.ble.ConnectionState.CONNECTED, tier),
                    modules.presentSockets.any { it.moduleType == life.neurone.core.models.ZoneModuleType.PBM_1064 },
                    // The sockets holding a module, or null while the helmet has reported none: a named zone with an empty socket
                    // shows grey (`SWR-TC-05` (c)), and "nothing reported" marks no socket missing.
                    modules.takeUnless { it.isEmpty }?.presentSockets?.map { it.socketId }?.toSet(),
                )
            }.collect { (tier, smart, present) ->
                protocolLibrary.updateAvailability(tier, smart)
                protocolLibrary.updateModuleInventory(present)
            }
        }
    }

    init {
        // What the sealed state decides is read again when the person unlocks (`OI-PRIV-19`): the chosen backup place, whether the
        // automatic backup is on (so the schedule and the start-at-sign-in item are set from the real answer, not from "off"), and
        // whether research analytics may start. The place is read before the schedule is set, because the schedule needs it.
        presenceLock?.onStateChanged { state ->
            if (state == life.neurone.core.common.PresenceState.LOCKED) {
                // Before the place goes, which a page in hand would follow.
                restoring.stop()
                backingUp.leave()
                backupFolder?.forget()
                cloudBackup?.forget()
                ownerRecoveryCode.abandon() // the page may not be drawn again until the app returns, so the code does not wait for it
                receiving.stop()
                sending.leave()
                unreadable.value = false
                keepCompileWarningsForTheirPerson()
            } else {
                refreshUnreadableHealthData()
                migrateLegacyFaultLedgers()
                ownerRecordsReadable()
                scope.launch {
                    backupFolder?.reload()
                    cloudBackup?.reload()
                    runOwnerBackupIfDue() // now that the place can be read
                    researchAnalyticsGate.configure()
                    syncLoginItem()
                    syncBackgroundSchedule()
                }
                // The cloud credentials are sealed with the rest, so a launch while locked could not read a sign-out the provider did not
                // answer: it is asked again now (SWR-MG-30 (d)), in its own coroutine so nothing above can hold it up.
                scope.launch { cloudAuth?.retryPendingRevocations() }
            }
        }
        if (presenceLock == null || presenceLock.isUnlocked) migrateLegacyFaultLedgers()
        syncLoginItem()
        scope.launch { gattManager.session.collect { sessionRecorder.observe(it) { id -> runCatching { getString(Res.string.session_protocol_label, id) }.getOrDefault("") } } }
        syncBackgroundSchedule()
        EngagementTier.incrementLaunchCount(keyValueStore, presenceLock)
        // SDK initialization gate (NP-APP-TELEMETRY-001 Rev B §5): configure() no-ops unless the user
        // actively completed the consent flow.
        researchAnalyticsGate.configure()
        // A withdrawal made offline, or one the relay could not take, is retried at launch (REQ-SW03-19).
        scope.launch { analyticsErasureQueue.drain() }
        // So is a cloud sign-out the provider did not answer (SWR-MG-30 (d)). On a locked launch the sealed record cannot be read and
        // nothing is sent; the unlock asks instead.
        scope.launch { cloudAuth?.retryPendingRevocations() }
        scope.launch {
            while (true) {
                scheduledBackup.runIfDue()
                finishRecordingRemovals()
                kotlinx.coroutines.delay(BACKUP_CHECK_MILLIS)
            }
        }
        // The warranty owner's, in a loop of its own: a user's backup that is slow or stuck does not hold it up (`REQ-SHDR-10` (u)).
        scope.launch {
            while (true) {
                ownerBackupSchedule.runIfDue()
                kotlinx.coroutines.delay(BACKUP_CHECK_MILLIS)
            }
        }
        // The owner's profile opened, or the place became known after the launch looked.
        scope.launch {
            kotlinx.coroutines.flow.combine(openProfile.idFlow, backupPlace) { who, at -> who to at?.id }.collect { ownerBackupSchedule.runIfDue() }
        }
        // The connected hub is the helmet whose limits tier applies; none connected means no helmet tier.
        scope.launch {
            gattManager.hubIdentifier.collect {
                limitsStore.activeHelmetSerial = it
                refreshStealth() // the owner's lock is per helmet
            }
        }
        composeFleetUpload()
        composeCharacterisationWindow()
        composePredictions()
    }

    /**
     * The helmet's report that its characterisation window has ended (CHAR_WINDOW, `REQ-FWHUB-99`) ends that helmet's enrolment
     * once and so makes the warranty owner's prompt 1 due on the owner's page (`REQ-SHDR-12` (a); `OI-NVRAM-26`). The helmet is the
     * one the link names as the report arrives, from the same source as the report.
     */
    private fun composeCharacterisationWindow() {
        scope.launch {
            gattManager.characterisationWindow.collect {
                CharacterisationWindowWiring.apply(it, gattManager.hubIdentifier.value, characterisationEnrolmentGate)
            }
        }
    }

    /**
     * The predicted faults the connected helmet holds (`NP-SW-001` §6.3.11): read by every install, whoever's upload brought them, and
     * dropped with the link. A list this install's upload brought is offered to its helmet once the link has shown it is encrypted.
     */
    private fun composePredictions() {
        scope.launch {
            gattManager.helmetPredictions.collect {
                predictionReminders.connected(gattManager.hubIdentifier.value, it)
                predictionsRead.value++
            }
        }
        scope.launch {
            gattManager.encryptedReadShown.collect { shown ->
                val hub = gattManager.hubIdentifier.value
                // Only an install the owner's consent opened uploads for writes the set; one whose consent ended since drops the list.
                if (shown && hub != null) if (fleetUploadGate.isOpen(hub)) predictionOffer.connected(hub) else predictionOffer.forget(hub)
            }
        }
    }

    /**
     * The SHDR upload pipeline, the same on every host that has it (`REQ-SHDR-01`, `-02`, `-05`, `-08`, `-09`): the helmet the link is
     * to names the token, a hub-delivered token replaces the interim one for the helmet that sent it (a disconnect never downgrades
     * it, and a different hub token over a kept one ends that helmet's custody), and a pending upload sends the record staged for
     * that one helmet when its own owner has consented, the staged file being removed only once the fleet service took it.
     */
    private fun composeFleetUpload() {
        val uploader = fleetUploader ?: return
        scope.launch { gattManager.hubIdentifier.collect { FleetUploadWiring.applyHubIdentifier(it, uploader) } }
        scope.launch { gattManager.warrantyToken.collect { FleetUploadWiring.applyWarrantyToken(it, gattManager.hubIdentifier.value, uploader) } }
        if (platform.shdrStaging == null) return
        scope.launch {
            // One attempt per notification of 0x01 (a repeat is a retry the hub asked for); attempts never overlap, as this collects in turn.
            gattManager.shdrUploadSignal.collect {
                // One reading of the helmet names the consent, the token and the staged record (`REQ-SHDR-08` (f)). The sealing and the
                // post run on a background thread; the upload's steps on the owner's store come back to this scope's thread.
                val hub = gattManager.hubIdentifier.value
                kotlinx.coroutines.withContext(Dispatchers.Default) { uploader.uploadStaged(hub) }
            }
        }
    }
}

/**
 * Adapts the GATT manager's session flow into the core ConsumableCountsProviding contract.
 * `SessionState.consumableSessionCounts` (SHDR-class device counts, not user biology) is the source.
 * A StateFlow emits its current value on subscription, which satisfies the "current value
 * synchronously on subscription" contract the CurrentValueSubject of the retired SwiftUI app had.
 */
private class GattConsumableCountsProvider(
    private val session: StateFlow<SessionState>,
    private val scope: CoroutineScope,
) : ConsumableCountsProviding {
    override fun observe(listener: (List<Int>) -> Unit): AutoCloseable {
        val job = scope.launch {
            session.map { it.consumableSessionCounts }.distinctUntilChanged().collect { listener(it) }
        }
        return AutoCloseable { job.cancel() }
    }
}

/** The scope hosts give [AppServices]: lives as long as the process, and one failed child does not cancel the rest. */
fun createAppScope(): CoroutineScope = CoroutineScope(SupervisorJob() + Dispatchers.Main)

/** How often an app that stays open looks for an automatic backup that is due. */
private const val BACKUP_CHECK_MILLIS = 3_600_000L

/**
 * The UHDR values found unreadable that the person has been told about (`REQ-PRES-09` (d), #936), one key name per line. Per install and
 * sealed like the rest: under the new gated key, so a key lost again makes it unreadable too, and then every value is new to the notice.
 */
const val UNREADABLE_ACKNOWLEDGED_KEY = "np.presence.unreadable-acknowledged"

/** How often the open app checks whether the background timeout has run out (`UC-106`). */
internal const val PRESENCE_TICK_MS = 15_000L

/** A monotonic clock in milliseconds since this process started: one the person cannot set (`OI-PRIV-62` M9). */
private val processStart = kotlin.time.TimeSource.Monotonic.markNow()
internal val monotonicMs: () -> Long = { processStart.elapsedNow().inWholeMilliseconds }
