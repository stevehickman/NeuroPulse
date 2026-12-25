package life.neurone.core.common

import life.neurone.core.data.BundleKey
import life.neurone.core.data.KeptKeySealer

// How the app's UHDR-class state is held on this run, decided once, in common code, for every host (privacy review, desktop audit
// item 1). Before this, a launch on which the host's keystore could not be used fell back to the host's plain store. That is right
// for a host that never sealed anything, and wrong for one that had: the sealed values then read as raw ciphertext (consent
// reads as never asked, the history as empty), and every new write replaced a sealed value with plaintext. The earlier state was
// destroyed and the new state was unprotected, with nothing to tell the person.

/** How the protected keys are held on this run. */
enum class StorageProtection {
    /** Sealed at rest under the data key in the host's keystore (SWR-MG-06). */
    SEALED,

    /**
     * The host has no usable keystore and holds no sealed value: the protected keys are kept as the host stores them, as they
     * always were on this host. The person is told when the host is one that keeps state on disk.
     */
    UNSEALED,

    /**
     * Sealed values are on disk and this run cannot open them (no usable keystore, or it failed). The protected keys are held in
     * memory for this run and **nothing is written to them on disk**, so the sealed values stay exactly as they were and open
     * again on a run where the keystore works. What is done in this run under those keys is lost when it ends, and the person
     * is told so.
     */
    LOCKED,
}

/** The store the app reads and writes through, with how it is protected on this run. */
class ProtectedStorage private constructor(
    val store: KeyValueStore,
    val state: StorageProtection,
    /** The sealing store, or null unless [state] is [StorageProtection.SEALED]: what the clear's key destruction acts on. */
    val sealing: EncryptedKeyValueStore?,
    /** The keys [store] keeps off the disk in the clear on this run: sealed ([StorageProtection.SEALED]) or held in memory ([StorageProtection.LOCKED]). Null is every key (the all-in-memory run); empty when [StorageProtection.UNSEALED]. */
    private val keptFromTheClear: Set<String>?,
    /** The presence lock of a gated run, or null on a run with no gate. A store that holds sealed values asks it before it reads or writes them (`OI-PRIV-19`). */
    val presenceLock: PresenceLock? = null,
    /** The warranty owner's keys, once [withOwnerTier] has taken them out of the user tiers; empty before. */
    private val ownerKeys: Set<String> = emptySet(),
    /** Whether the owner's tier keeps [ownerKeys] off the disk in the clear (sealed under the owner's key, or held in memory), whatever [state] is. */
    private val ownerKeysKept: Boolean = false,
    private val uploadView: KeyValueStore? = null,
    /**
     * Seals a key kept for the warranty owner under the owner's own key (`REQ-SHDR-10` (p)): the key made from the owner's recovery code.
     * Null unless the owner's tier is sealed on this run, so a run that cannot seal keeps no such key. It seals and opens nothing until the
     * owner has logged in, and the SHDR upload's view has no way to it.
     */
    val ownerSealer: KeptKeySealer? = null,
) {
    /**
     * The store the SHDR fleet upload reads and writes through (`REQ-SHDR-10` (l); the principal, 2026-12-01, `OI-PRIV-63`): [store], except
     * for the warranty owner's keys. **If the owner consented in the past, SHDR uploads on connection even when the owner is not present**,
     * so the owner's consent ([EncryptedKeyValueStore.OWNER_RECORDS_KEY]) and the hub token are not closed by the owner's login here. **Nothing
     * else of the owner's opens through it** ((l); the user, 2026-12-09, `OI-PRIV-89` Q4 A): every other key of the owner's tier (the owner's
     * other decisions, the role record, and any key added to the tier later) reads as absent and refuses a write or a removal, logged in or
     * not. Only the upload pipeline is given it ([life.neurone.core.analytics.FleetUploader], its token store and its
     * [life.neurone.core.analytics.FleetUploadGate]), and the role record's give-up, which ends a custody whether the owner is logged in or
     * not (`REQ-SW03-48` (g)); every screen reads the owner's records through [store], which the login closes. Its type is made here alone
     * ([FleetUploadStore]), so code that must act through this view asks for it by type and is never handed the screens' view by mistake.
     */
    val fleetUploadStore: FleetUploadStore = FleetUploadStore(uploadView ?: store)

    /** Whether the person's sealed values can be read now: true when there is no gate, or the gate is open. */
    val isReadable: Boolean get() = presenceLock?.isUnlocked != false

    /**
     * On a gated run that is unlocked, the UHDR keys whose sealed value opens under no key: the gated key the values were sealed under is
     * gone (`REQ-PRES-09` (d), #936). Empty while locked, on a run with no gate, and when a keystore could not be asked.
     */
    fun unopenableHealthData(): Set<String> =
        if (presenceLock?.isUnlocked == true) sealing?.unopenableKeys() ?: emptySet() else emptySet()

    /**
     * Whether a value written under [key] through [store] on this run can never land on disk in the clear: the key is sealed at rest
     * ([StorageProtection.SEALED]) or held in memory for the run ([StorageProtection.LOCKED]). False for every key of an
     * [StorageProtection.UNSEALED] run, and for a key that is not on the protected list. A store of secrets asks this before it is
     * built (`SWR-MG-19` (l)), so the requirement is checked where the state is known and not left to the caller's comment.
     */
    fun keepsFromTheClear(key: String): Boolean =
        if (key in ownerKeys) ownerKeysKept else state != StorageProtection.UNSEALED && (keptFromTheClear == null || key in keptFromTheClear)

    /**
     * This storage with the warranty owner's keys ([EncryptedKeyValueStore.warrantyOwnerKeys]) taken out of the user tiers and sealed under
     * the owner's own key, [owner] (`REQ-SHDR-10` (e); the principal, 2026-11-30, `OI-PRIV-63`). The owner's records belong to no user, so
     * they are sealed under no user's key: a user's clear destroys the user's data key (and the presence key) and leaves this one, so a
     * user's move off the phone has no effect on them; an erase destroys it with the rest (`SWR-MG-17`). **They open only when the owner
     * has logged in** (`REQ-SHDR-10` (i); the principal, 2026-12-01): on a run with the presence gate, which is the owner's login until the
     * app has one per person (`OI-PRIV-89`), they read as absent and refuse writes while the gate is locked ([OwnerLoginGateKeyValueStore]).
     * Two exceptions, each to one view only: the role record is read before any login ([OWNER_BEFORE_LOGIN_KEYS], `REQ-SW03-48` (c)), and
     * the SHDR upload's own view opens the consent and the hub token and nothing else ([fleetUploadStore], `REQ-SHDR-10` (l)).
     *
     * Values this install sealed earlier under the data key ([legacy]: the device key on a gated install, the one key on an ungated one) are
     * read under it and sealed again under [owner]. A value an earlier gated install sealed under the presence key reads as absent, and that
     * helmet's owner is asked again (no helmet delivers a token or stages a record yet, `OI-BLE-01`).
     *
     * With no [owner] (a host that supplies none) the owner's keys are sealed under [legacy] as before and a user's clear destroys them; with
     * neither, they are kept as the host stores them, as every key of an unsealed run is. If the owner's keystore cannot be used and an owner
     * value is sealed on disk, the owner's keys are held in memory for this run and nothing on disk changes, as a locked run holds the user's.
     *
     * @param host the host's own durable store, the same one this storage was opened over.
     */
    fun withOwnerTier(host: KeyValueStore, owner: SecretKeyStore?, legacy: SecretKeyStore?): ProtectedStorage {
        val ownerKeys = runCatching { EncryptedKeyValueStore.warrantyOwnerKeys() }.getOrNull()?.minus(hostPlain()) ?: return this
        if (ownerKeys.isEmpty()) return this
        val sealer = owner ?: legacy ?: return withOwnerStore(host, ownerKeys, keptFromTheClear = false)
        val sealed = runCatching {
            sealer.load()?.fill(0)
            EncryptedKeyValueStore(host, sealer, ownerKeys, legacy = legacy.takeIf { owner != null }).also {
                it.migrate()
                it.resealFromLegacy()
            }
        }.getOrNull()
        return when {
            sealed != null -> withOwnerStore(sealed, ownerKeys, keptFromTheClear = true, sealer = sealed)
            holdsSealedValue(host, ownerKeys) ->
                withOwnerStore(MemoryOnlyKeysKeyValueStore(host, ownerKeys, removeStaleFromInner = false), ownerKeys, keptFromTheClear = true)
            else -> withOwnerStore(host, ownerKeys, keptFromTheClear = false)
        }
    }

    /**
     * Route the owner's tier, [keys] held in [ownerStore], into the two views. The screens' view ([store]) closes every owner key at the
     * owner's login except the role record, which is read before any login (`REQ-SW03-48` (c)). The upload's view opens only the
     * consent and the hub token, logged in or not, and closes everything else of the owner's (`REQ-SHDR-10` (l)). A key added to the tier
     * later is closed to the upload, and closed at the owner's login in the screens' view, until it is named here: the default is shut,
     * never open. (With no gate there is no login, and the screens' view opens the whole tier, as it opens every other value.)
     */
    private fun withOwnerStore(ownerStore: KeyValueStore, keys: Set<String>, keptFromTheClear: Boolean, sealer: KeptKeySealer? = null): ProtectedStorage {
        val beforeLogin = keys intersect OWNER_BEFORE_LOGIN_KEYS
        val screens = presenceLock?.let { KeyRoutingKeyValueStore(OwnerLoginGateKeyValueStore(ownerStore, it), ownerStore, beforeLogin) } ?: ownerStore
        val upload = KeyRoutingKeyValueStore(ClosedToTheUpload, ownerStore, keys intersect OWNER_UPLOAD_KEYS)
        return ProtectedStorage(
            KeyRoutingKeyValueStore(store, screens, keys),
            state,
            sealing,
            this.keptFromTheClear,
            presenceLock,
            ownerKeys = keys,
            ownerKeysKept = keptFromTheClear,
            uploadView = KeyRoutingKeyValueStore(store, upload, keys),
            ownerSealer = sealer?.let { OwnerLoginGateSealer(it, presenceLock) },
        )
    }

    /** The owner's sealer behind the owner's login: while [lock] is shut it seals and opens nothing, as the owner's values read as absent. */
    private class OwnerLoginGateSealer(private val inner: KeptKeySealer, private val lock: PresenceLock?) : KeptKeySealer {
        private val open: Boolean get() = lock?.isUnlocked != false

        override fun sealKept(name: String, key: BundleKey): String? = if (open) inner.sealKept(name, key) else null

        override fun openKept(name: String, sealed: String): BundleKey? = if (open) inner.openKept(name, sealed) else null
    }

    /**
     * What the SHDR upload's view answers for an owner's key it does not open (`REQ-SHDR-10` (l)): absent (a default for a number or a
     * flag), and a write or a removal refused with [SecretKeyUnavailableException], so the upload can neither read the owner's other
     * decisions nor replace or delete them.
     */
    private object ClosedToTheUpload : KeyValueStore {
        private fun refuse(): Nothing = throw SecretKeyUnavailableException("the SHDR upload opens only the warranty owner's consent and the hub token")

        override fun getString(key: String): String? = null
        override fun putString(key: String, value: String) = refuse()
        override fun getInt(key: String, default: Int): Int = default
        override fun putInt(key: String, value: Int) = refuse()
        override fun getBoolean(key: String, default: Boolean): Boolean = default
        override fun putBoolean(key: String, value: Boolean) = refuse()
        override fun remove(key: String) = refuse()
    }

    companion object {
        /**
         * The warranty owner's keys the SHDR upload opens with the owner absent (`REQ-SHDR-10` (l); the principal, 2026-12-01; the user,
         * 2026-12-09, `OI-PRIV-89` Q4 A): the consent and what the upload acts on it with, and the hub token. The staged records are
         * files, named by the consent value's salt.
         */
        val OWNER_UPLOAD_KEYS: Set<String> = setOf(EncryptedKeyValueStore.OWNER_RECORDS_KEY, EncryptedKeyValueStore.SHDR_DEVICE_TOKEN_KEY)

        /**
         * The warranty owner's keys read before any login (`NP-SW-001` `REQ-SW03-48` (c); `OI-PRIV-89` Q2 A): the role record, which the
         * gate reads to know whether to offer the role and whose login opens the owner's records. It names profiles against salted
         * helmet hashes and says nothing about anyone's health.
         */
        val OWNER_BEFORE_LOGIN_KEYS: Set<String> = setOf(EncryptedKeyValueStore.OWNER_ROLE_KEY)

        /** The gate's own records (`REQ-PRES-11` (a)): never sealed by the tiers, whatever list a caller passes. Empty only when the core cannot be asked. */
        private fun hostPlain(): Set<String> = runCatching { EncryptedKeyValueStore.hostPlainKeys() }.getOrDefault(emptySet())

        /**
         * @param host the host's own durable store.
         * @param secrets the host's keystore, or null if it has none.
         * @param protectedKeys the keys to seal. A function, because the list comes from the shared core, which a target without
         *   its binding cannot call; then nothing can be sealed or told apart, and the host's store is used as it is.
         */
        fun open(host: KeyValueStore, secrets: SecretKeyStore?, protectedKeys: () -> Set<String>): ProtectedStorage {
            return openInternal(host, secrets, protectedKeys, gateOffered = false)
        }

        /**
         * The same, on a host that offers the presence gate (it supplies a [GatedSecretKeyStore]) and opens ungated on this run. **It
         * fails closed** (`REQ-PRES-11` (b), `OI-PRIV-62` H2): if a protected value is sealed and does not open under [secrets], it was
         * sealed under a key this run does not hold (the gated key, whose flag or record was lost), and opening it ungated would read it
         * as absent and seal the next write over it under a key the device releases alone, the downgrade `REQ-PRES-09` forbids. The run
         * is [StorageProtection.LOCKED] instead: the protected keys are held in memory and nothing on disk changes. Values left by a clear
         * that destroyed the key and stopped part-way (`SWR-MG-08`) are not counted: the clear's own progress says the key is gone.
         *
         * Only a host that offers the gate fails closed this way. On one that does not, a value that does not open under its key was
         * sealed under a key the keystore lost, and reading it as absent is what that host has always done (`SWR-MG-06`).
         */
        fun openOnGateHost(host: KeyValueStore, secrets: SecretKeyStore?, protectedKeys: () -> Set<String>): ProtectedStorage {
            return openInternal(host, secrets, protectedKeys, gateOffered = true)
        }

        /**
         * Whether [host] holds a protected value that is sealed and does not open under [secrets]: evidence that the gate is on whatever
         * its flag says (`REQ-PRES-11` (b)), because the only key this install seals under besides [secrets] is the gated key. A keystore
         * that cannot be asked answers true (it cannot be shown otherwise). Values a part-way clear left under a destroyed key do not
         * count. Reads only; the probe's key is wiped.
         */
        fun holdsValueSealedElsewhere(host: KeyValueStore, secrets: SecretKeyStore, protectedKeys: Set<String>): Boolean {
            if (clearDestroyedTheKey(host)) return false
            val sealed = protectedKeys.filter { isSealed(host, it) }
            if (sealed.isEmpty()) return false
            val probe = EncryptedKeyValueStore(host, secrets, sealed.toSet())
            return try { sealed.any { probe.getString(it) == null } } finally { probe.forgetKey() }
        }

        /** Whether a clear has destroyed the data key and not yet finished (`SWR-MG-08`): the sealed values it left are under no key. */
        private fun clearDestroyedTheKey(host: KeyValueStore): Boolean {
            val progressKey = runCatching { EncryptedKeyValueStore.clearProgressKey() }.getOrNull() ?: return false
            val progress = try { host.getString(progressKey) } catch (ignored: ClassCastException) { null } ?: return false
            return progress.split(',').any { it.trim() == "destroyEncryptionKey" }
        }

        private fun isSealed(host: KeyValueStore, key: String): Boolean =
            (try { host.getString(key) } catch (ignored: ClassCastException) { null })?.startsWith(EncryptedKeyValueStore.PREFIX) == true

        /**
         * The same, with the person's presence required for the UHDR tier (`NP-APP-PRESENCE-001`): the device tier (`deviceTierKeys`) is
         * sealed under [secrets] and stays readable locked; every other protected key is sealed under [gated] and reads as absent until
         * [lock] is unlocked. Values sealed under the earlier, ungated key ([secrets]) still read, and the first unlock seals each of
         * them again under the gated key (`REQ-PRES-07`, [EncryptedKeyValueStore.resealFromLegacy]).
         */
        fun openGated(
            host: KeyValueStore,
            secrets: SecretKeyStore,
            gated: GatedSecretKeyStore,
            lock: PresenceLock,
            protectedKeys: () -> Set<String>,
            deviceTierKeys: () -> Set<String>,
        ): ProtectedStorage {
            // A gated install that cannot get the list of protected keys cannot tell a sealed value from a plain one, so it can
            // neither read the host's store (a sealed value would read as text) nor write to it (a UHDR value would land in the
            // clear over the sealed one). The whole run is held in memory and the host's store is left exactly as it is. The
            // ungated [open] keeps the host's store in this case; a gated install must not (`REQ-PRES-09` (b)).
            val all = (runCatching(protectedKeys).getOrNull() ?: return ProtectedStorage(InMemoryKeyValueStore(), StorageProtection.LOCKED, null, null, lock)) - hostPlain()
            val deviceKeys = runCatching(deviceTierKeys).getOrNull()?.intersect(all) ?: emptySet()
            val uhdrKeys = all - deviceKeys
            // A gated install that cannot open its tiers fails closed: the protected keys are held in memory for this run and nothing
            // is written in the clear. It never falls back to the ungated or unsealed store, which would lower the protection UHDR has
            // (`CLAUDE.md` §5.1, `REQ-PRES-09`).
            // [gated] is the device tier's `legacy`: a key the principal moved from the UHDR tier to this one (the analytics ID and its
            // erasure queue, 2026-11-21) may still be sealed under the gated key on an install that was gated before, and the first unlock
            // seals it again under the device key (`TieredKeyValueStore.applyPending`). Until then it reads as absent, never as ciphertext.
            val device = runCatching { EncryptedKeyValueStore(host, secrets, deviceKeys, legacy = gated).also { it.migrate() } }.getOrNull()
                ?: return ProtectedStorage(MemoryOnlyKeysKeyValueStore(host, all, removeStaleFromInner = false), StorageProtection.LOCKED, null, all, lock)
            val uhdr = EncryptedKeyValueStore(host, gated, uhdrKeys, siblings = listOf(device), legacy = secrets)
            return ProtectedStorage(TieredKeyValueStore(host, device, uhdr, deviceKeys, uhdrKeys, lock), StorageProtection.SEALED, uhdr, all, lock)
        }

        private fun openInternal(host: KeyValueStore, secrets: SecretKeyStore?, protectedKeys: () -> Set<String>, gateOffered: Boolean): ProtectedStorage {
            val keys = (runCatching(protectedKeys).getOrNull()
                ?: return ProtectedStorage(host, StorageProtection.UNSEALED, null, emptySet())) - hostPlain()
            if (secrets != null) {
                val sealing = runCatching {
                    // Building the store does not touch the keystore when there is nothing plain to seal, so ask it once here: a
                    // keystore that cannot be asked would otherwise fail on the first read or write. A throw is "could not ask"
                    // and the run is LOCKED (or UNSEALED if nothing is sealed); a null answer is "no key", not a failure: after a
                    // clear destroyed the key the store must still be built, so that a clear interrupted part-way resumes at the
                    // next launch (SWR-MG-08).
                    secrets.load()?.fill(0)
                    // Asked before anything is written: a value sealed under the gated key is left exactly as it is (`REQ-PRES-11` (b)).
                    if (gateOffered && holdsValueSealedElsewhere(host, secrets, keys)) return lockedRun(host, keys)
                    EncryptedKeyValueStore(host, secrets, keys).also { it.migrate() }
                }.getOrNull()
                if (sealing != null) return ProtectedStorage(sealing, StorageProtection.SEALED, sealing, keys)
            }
            return if (holdsSealedValue(host, keys)) {
                lockedRun(host, keys)
            } else {
                ProtectedStorage(host, StorageProtection.UNSEALED, null, emptySet())
            }
        }

        private fun lockedRun(host: KeyValueStore, keys: Set<String>) =
            ProtectedStorage(MemoryOnlyKeysKeyValueStore(host, keys, removeStaleFromInner = false), StorageProtection.LOCKED, null, keys)

        /** Whether any protected key in [host] holds a sealed value. A key stored as another type is not a sealed value. */
        fun holdsSealedValue(host: KeyValueStore, keys: Set<String>): Boolean = keys.any { key ->
            val stored = try { host.getString(key) } catch (ignored: ClassCastException) { null }
            stored?.startsWith(EncryptedKeyValueStore.PREFIX) == true
        }
    }
}

/**
 * The SHDR upload's view of the stored values ([ProtectedStorage.fleetUploadStore], `REQ-SHDR-10` (l)). Only [ProtectedStorage] makes one
 * outside this module, so code that must act through the upload's view, which the owner's login never closes, takes this type and cannot be
 * handed the screens' view, where a closed value reads as absent and a forget would silently forget nothing (`REQ-SW03-48` (g)).
 */
class FleetUploadStore internal constructor(private val view: KeyValueStore) : KeyValueStore by view
