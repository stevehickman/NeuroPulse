package life.neurone.core.common

import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.boolean
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.data.BundleKey
import life.neurone.core.data.KeptKeySealer
import life.neurone.core.data.RandomSource
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.data.toHex
import life.neurone.core.npps.NppsCore

// Encryption at rest for the UHDR-class state the app holds (SWR-MG-06, issue #569 package 6r). The sealing is the shared
// core's (`at_rest.rs`: AES-256-GCM, the value's name as associated data), so every platform writes the same bytes. What is
// each platform's is where the 32-byte data key lives: a [SecretKeyStore] over the operating system's keystore. Destroying the
// key there is what makes the data unreadable, which is why the clear's first step is to destroy it.

/**
 * Where the data key lives: the platform's keystore (the Android Keystore, the iOS Keychain, the desktop's keychain). A
 * store that cannot keep a secret the way the platform's keystore does must not implement this: the app then holds its data
 * unencrypted and says the device cannot clear itself, rather than claim a protection it does not give.
 */
interface SecretKeyStore {
    /**
     * The data key, or null when the keystore answered and there is none (never made, or destroyed). **Null means "no key" and
     * nothing else**: when the keystore cannot be asked or its answer cannot be read (a timeout, a locked keychain, a tool that
     * fails), throw [SecretKeyUnavailableException]. A caller that took "could not ask" for "no key" would make a new key over the
     * real one, and everything sealed under the real one would be lost (OI-DESKTOP-01, item 3).
     *
     * **The array returned is a fresh copy the caller owns** and the caller fills it with zeros when it is done (`OI-PRIV-62`, M10):
     * an implementation never hands out the array it keeps.
     */
    fun load(): ByteArray?

    /** Keep [key], replacing any earlier one. */
    fun store(key: ByteArray)

    /** Destroy the key in the keystore, not merely forget it: what it protected is unreadable from here on. */
    fun destroy()
}

/**
 * Wraps a secret the app keeps (the installation's protocol-signing seed, `OI-UI-KMP-07`) under the data key of the store that holds its
 * record, and opens it again, the secret crossing the shared core's boundary as bytes the caller clears, never as text (`SWR-MG-32`).
 * A record wrapped under a key that is later destroyed (the clear, the erase) no longer opens.
 */
interface SecretWrapper {
    /** [secret] wrapped under the data key. Throws [SecretKeyUnavailableException] when the keystore cannot be asked. */
    fun wrapSecret(name: String, secret: ByteArray): String

    /**
     * The secret [wrapped] holds, a fresh array the caller fills with zeros, or null when it opens under no key this store holds. Throws
     * [SecretKeyUnavailableException] when the keystore cannot be asked, which is not "does not open".
     */
    fun unwrapSecret(name: String, wrapped: String): ByteArray?
}

/** The keystore could not be asked for the data key, or what it answered cannot be read. The key may well exist: it is not "no key". */
class SecretKeyUnavailableException(message: String, cause: Throwable? = null) : RuntimeException(message, cause)

/** A key held in memory, for tests. */
class InMemorySecretKeyStore : SecretKeyStore {
    private var key: ByteArray? = null
    override fun load(): ByteArray? = key?.copyOf()
    override fun store(key: ByteArray) { this.key = key.copyOf() }
    override fun destroy() { key?.fill(0); key = null }
}

/**
 * A [KeyValueStore] that seals the values of its [protectedKeys] under the data key and leaves every other key as it is. The
 * data key is made the first time a protected value is written and kept in [secrets]; a value sealed under a key that no
 * longer exists reads as absent, and so does one while the keystore cannot be asked (it opens again when it can). A write while the
 * keystore cannot be asked throws [SecretKeyUnavailableException] and replaces nothing. A plain value found under a protected key (from before this store existed) is read as it is
 * and sealed by [migrate].
 */
class EncryptedKeyValueStore(
    private val inner: KeyValueStore,
    private val secrets: SecretKeyStore,
    private val protectedKeys: Set<String>,
    private val random: RandomSource = SystemRandomSource,
    /** Stores whose keys are destroyed with this one: the other tier of a presence-gated pair, so a clear leaves neither key (`SWR-MG-06`). */
    private val siblings: List<EncryptedKeyValueStore> = emptyList(),
    /**
     * The key this install's values were sealed under before the gate was turned on (`REQ-PRES-07`). A value that does not open under
     * [secrets] is tried under it, so a value not yet moved still reads; [resealFromLegacy] moves them. Never written to.
     */
    private val legacy: SecretKeyStore? = null,
) : KeyValueStore, KeptKeySealer, SecretWrapper {
    private var cached: ByteArray? = null

    /** The data key, or null if the keystore says there is none. Throws [SecretKeyUnavailableException] if it could not be asked. */
    private fun key(): ByteArray? = cached ?: secrets.load()?.also { cached = it }

    /**
     * A key is made only when the keystore answered that there is none. If it could not be asked, [key] throws and nothing is made
     * or stored, so the real key, which may be there, is not replaced (OI-DESKTOP-01, item 3). The write fails instead.
     */
    private fun ensureKey(): ByteArray {
        key()?.let { return it }
        val fresh = random.nextBytes(KEY_BYTES)
        require(fresh.size == KEY_BYTES) { "The random source gave ${fresh.size} bytes, not $KEY_BYTES" }
        secrets.store(fresh)
        cached = fresh
        return fresh
    }

    /** A request that uses [key]: the key goes to the core beside the request as bytes, never as hex in it (SWR-MG-32). */
    private fun ask(op: String, key: ByteArray, build: kotlinx.serialization.json.JsonObjectBuilder.() -> Unit): JsonObject =
        NppsCore.migrationSecret(buildJsonObject { put("op", op); put("key", NppsCore.secretRef(0)); build() }, listOf(key)).answer

    private fun seal(name: String, value: String): String {
        val nonce = random.nextBytes(NONCE_BYTES)
        require(nonce.size == NONCE_BYTES) { "The random source gave ${nonce.size} bytes, not $NONCE_BYTES" }
        val sealed = ask("sealValue", ensureKey()) { put("nonce", nonce.toHex()); put("name", name); put("value", value) }
        return PREFIX + sealed["sealed"]!!.jsonPrimitive.content
    }

    /** The value as it was written, or null if there is none or it cannot be opened (the key is gone, or it was changed). */
    private fun read(name: String): String? {
        val stored = try { inner.getString(name) } catch (ignored: ClassCastException) { null } ?: return null
        if (!stored.startsWith(PREFIX)) return stored
        val k = (try { key() } catch (ignored: SecretKeyUnavailableException) { null }) ?: return null
        return open(name, stored, k) ?: legacyKey()?.let { old -> try { open(name, stored, old) } finally { old.fill(0) } }
    }

    private fun open(name: String, stored: String, k: ByteArray): String? {
        val r = ask("openValue", k) { put("name", name); put("sealed", stored.removePrefix(PREFIX)) }
        return if (r["ok"]!!.jsonPrimitive.boolean) r["value"]!!.jsonPrimitive.content else null
    }

    /**
     * [key] sealed by the core under this store's data key (`keySeal`, `SWR-MG-32` (i)): the automatic backup's key, kept in place of
     * the person's secret (`OI-PRIV-65` (2)). Null when the keystore cannot be asked; a key is made only when it answered "no key",
     * as for a value.
     */
    override fun sealKept(name: String, key: BundleKey): String? = runCatching {
        val nonce = random.nextBytes(NONCE_BYTES)
        require(nonce.size == NONCE_BYTES)
        ask("keySeal", ensureKey()) { put("nonce", nonce.toHex()); put("name", name); put("bundle", key.ref()) }["sealed"]!!.jsonPrimitive.content
    }.getOrNull()

    /**
     * The key [sealed] holds, kept again in the core under a new handle (`keyUnseal`). Tried under the earlier key too, as a value is,
     * so a key sealed before the presence gate was turned on still opens. Null when it opens under neither, or the keystore cannot be
     * asked.
     */
    override fun openKept(name: String, sealed: String): BundleKey? {
        fun under(k: ByteArray): BundleKey? = runCatching {
            val r = ask("keyUnseal", k) { put("name", name); put("sealed", sealed) }
            if (r["ok"]!!.jsonPrimitive.boolean) BundleKey(r["key"]!!.jsonObject) else null
        }.getOrNull()
        val k = (try { key() } catch (ignored: SecretKeyUnavailableException) { null })
        return k?.let(::under) ?: legacyKey()?.let { old -> try { under(old) } finally { old.fill(0) } }
    }

    /**
     * [secret] wrapped by the core under this store's data key (`wrapKey`), the secret crossing the core's boundary as bytes and never as
     * text (`SWR-MG-32` (a), (d)). A key is made only when the keystore answered that there is none, as for a value.
     *
     * @throws SecretKeyUnavailableException when the keystore cannot be asked; nothing is made or stored.
     */
    override fun wrapSecret(name: String, secret: ByteArray): String {
        val nonce = random.nextBytes(NONCE_BYTES)
        require(nonce.size == NONCE_BYTES) { "The random source gave ${nonce.size} bytes, not $NONCE_BYTES" }
        val answer = NppsCore.migrationSecret(
            buildJsonObject {
                put("op", "wrapKey"); put("key", NppsCore.secretRef(0)); put("nonce", nonce.toHex()); put("name", name)
                put("data", NppsCore.secretRef(1))
            },
            listOf(ensureKey(), secret),
        ).answer
        return answer["sealed"]!!.jsonPrimitive.content
    }

    /**
     * The secret [wrapped] holds (`unwrapKey`), tried under the earlier key too, as a value is, so one wrapped before the presence gate was
     * turned on still opens. **A fresh array the caller fills with zeros when it is done.** Null when it opens under neither key: the key it
     * was wrapped under is gone, or the record was changed.
     *
     * @throws SecretKeyUnavailableException when the keystore cannot be asked: the record may well open later, so it is not "does not open".
     */
    override fun unwrapSecret(name: String, wrapped: String): ByteArray? {
        fun under(k: ByteArray): ByteArray? {
            val r = NppsCore.migrationSecret(
                buildJsonObject { put("op", "unwrapKey"); put("key", NppsCore.secretRef(0)); put("name", name); put("sealed", wrapped) },
                listOf(k),
            )
            try {
                if (r.answer["ok"]?.jsonPrimitive?.boolean != true) return null
                return NppsCore.secretAt(r, "key")?.copyOf()
            } finally {
                r.clear()
            }
        }
        val current = key()
        current?.let(::under)?.let { return it }
        val old = legacy?.load() ?: return null
        return try { under(old) } finally { old.fill(0) }
    }

    /**
     * The earlier key, or null if there is none or it cannot be asked (then an unmoved value reads as absent until it can). **A fresh
     * copy: the caller fills it with zeros when it is done** (`OI-PRIV-62`, M10).
     */
    private fun legacyKey(): ByteArray? = try { legacy?.load() } catch (ignored: SecretKeyUnavailableException) { null }

    /**
     * The protected keys whose sealed value opens under neither this store's key nor the earlier one (#936): the key that sealed them is
     * gone (the system deleted the gated key when the screen lock was removed), or the value was changed. Empty when either key could not
     * be asked, because then a value that does not open now may open later. Nothing is changed.
     */
    fun unopenableKeys(): Set<String> {
        val current = try { key() } catch (ignored: SecretKeyUnavailableException) { return emptySet() }
        val old = try { legacy?.load() } catch (ignored: SecretKeyUnavailableException) { return emptySet() }
        try {
            return protectedKeys.filterTo(mutableSetOf()) { name ->
                val stored = try { inner.getString(name) } catch (ignored: ClassCastException) { null }
                stored != null && stored.startsWith(PREFIX) &&
                    (current == null || open(name, stored, current) == null) &&
                    (old == null || open(name, stored, old) == null)
            }
        } finally {
            old?.fill(0)
        }
    }

    /**
     * Whether the last [resealFromLegacy] pass left nothing to move: every value opens under this store's key, or under neither key.
     * False before the first pass, and after a pass the earlier key could not be asked for or a write stopped (`OI-PRIV-62`, M10).
     */
    var legacyPassComplete: Boolean = false
        private set

    /**
     * Move every value still sealed under the earlier key to the key of this store (`REQ-PRES-07`). A value that already opens under this
     * store's key is left alone; one that opens only under the earlier key is sealed again and **read back before the pass moves on**.
     * Each value is one write to the host, which either lands or does not, so a pass that stops part-way (a crash, a keystore that
     * stops answering) leaves every value readable, some under each key, and the next pass finishes it. Nothing is deleted and the
     * earlier key is not touched. Returns the number moved.
     */
    fun resealFromLegacy(): Int {
        legacyPassComplete = false
        if (legacy == null) { legacyPassComplete = true; return 0 }
        val old = try { legacy.load() } catch (ignored: SecretKeyUnavailableException) { return 0 }
            ?: run { legacyPassComplete = true; return 0 }
        try {
            return resealUnder(old)
        } finally {
            old.fill(0)
        }
    }

    private fun resealUnder(old: ByteArray): Int {
        var moved = 0
        var complete = true
        for (name in protectedKeys) {
            val stored = try { inner.getString(name) } catch (ignored: ClassCastException) { null } ?: continue
            if (!stored.startsWith(PREFIX)) continue
            val current = try { key() } catch (ignored: SecretKeyUnavailableException) { null }
            if (current != null && open(name, stored, current) != null) continue
            val value = open(name, stored, old) ?: continue
            try {
                inner.putString(name, seal(name, value))
            } catch (ignored: SecretKeyUnavailableException) {
                return moved
            }
            if (read(name) == value) moved++ else { inner.putString(name, stored); complete = false }
        }
        legacyPassComplete = complete
        return moved
    }

    override fun getString(key: String): String? = if (key in protectedKeys) read(key) else inner.getString(key)

    override fun putString(key: String, value: String) {
        if (key in protectedKeys) inner.putString(key, seal(key, value)) else inner.putString(key, value)
    }

    override fun getInt(key: String, default: Int): Int =
        if (key in protectedKeys) read(key)?.toIntOrNull() ?: legacy { inner.getInt(key, default) } ?: default else inner.getInt(key, default)

    override fun putInt(key: String, value: Int) {
        if (key in protectedKeys) putString(key, value.toString()) else inner.putInt(key, value)
    }

    override fun getBoolean(key: String, default: Boolean): Boolean =
        if (key in protectedKeys) {
            read(key)?.let(::flagOf) ?: legacy { inner.getBoolean(key, default) } ?: default
        } else {
            inner.getBoolean(key, default)
        }

    override fun putBoolean(key: String, value: Boolean) {
        if (key in protectedKeys) putString(key, value.toString()) else inner.putBoolean(key, value)
    }

    override fun remove(key: String) = inner.remove(key)
    override fun sync() = inner.sync()

    /** A flag as text: `true` and `false`, and `1` and `0`, which some host stores give for a flag they kept as a number. */
    private fun flagOf(text: String): Boolean? = when (text) { "1" -> true; "0" -> false; else -> text.toBooleanStrictOrNull() }

    /** A value written before this store existed, as an Int or a Boolean; null if there is none or it is not of that type. */
    private fun <T> legacy(read: () -> T): T? = try { read() } catch (ignored: ClassCastException) { null }

    /**
     * Seal every protected value still held in the clear, whatever type the host stored it as. Called once at start-up; a value
     * already sealed is left alone. A flag or a number from before this store existed is a Boolean or an Int in the host's own
     * store, not a string, so it is found by asking for it with two different defaults: only a value that is there answers both
     * the same. It is sealed as its text, and read back as the type it is asked for.
     */
    fun migrate() {
        for (name in protectedKeys) {
            val stored = try { inner.getString(name) } catch (ignored: ClassCastException) { null }
            if (stored != null) {
                if (!stored.startsWith(PREFIX)) putString(name, stored)
                continue
            }
            val flag = legacy { inner.getBoolean(name, false).takeIf { it == inner.getBoolean(name, true) } }
            val number = if (flag == null) legacy { inner.getInt(name, 0).takeIf { it == inner.getInt(name, 1) } } else null
            when {
                flag != null -> putString(name, flag.toString())
                number != null -> putString(name, number.toString())
            }
        }
    }

    /** Drop the key held in memory, so a store over a gated key cannot read again until it is unlocked (`REQ-PRES-01`). The key in the keystore is untouched. */
    fun forgetKey() {
        cached?.fill(0)
        cached = null
    }

    /**
     * Destroy the data key (SWR-MG-06). What was sealed under it cannot be opened again, here or anywhere. A value written
     * afterwards is sealed under a new key, so the app can go on being used as a new install.
     */
    fun destroyKey() {
        siblings.forEach { it.destroyKey() }
        secrets.destroy()
        cached?.fill(0)
        cached = null
    }

    companion object {
        const val KEY_BYTES = 32
        const val NONCE_BYTES = 12

        /** Marks a sealed value, so a plain one (from before) is told from it. */
        const val PREFIX = "np-enc:1:"

        /**
         * The opaque device token the SHDR upload sends (`np.shdr.device-token`, a warranty owner's key of the core's list). It is not
         * user health data, but it is a secret that identifies the install to the fleet, so it is sealed, under the warranty owner's own
         * key ([warrantyOwnerKeys]), rather than left in the clear or kept by a second library.
         */
        const val SHDR_DEVICE_TOKEN_KEY = "np.shdr.device-token"

        /**
         * The warranty owner's consent, per helmet (`REQ-SHDR-10` (l); the user, 2026-12-09, `OI-PRIV-89` Q4 A): the fleet consent and what
         * the upload acts on it with. The SHDR upload opens it with the owner absent ([ProtectedStorage.fleetUploadStore]); every screen
         * opens it only at the owner's login. Its salt names each helmet's staged SHDR file (`REQ-SHDR-08` (f)).
         */
        const val OWNER_RECORDS_KEY = "np.warranty-owner.records"

        /**
         * The warranty owner's other decisions, per helmet (`REQ-SHDR-10` (l), (n); `OI-PRIV-89` Q4 A): the stealth lock, the offered
         * families and shapes, whether the owner has answered the reports question and which prompts were put. They open only at the
         * owner's login, and the SHDR upload never opens them.
         */
        const val OWNER_DECISIONS_KEY = "np.warranty-owner.decisions"

        /**
         * The install's role record (`NP-SW-001` `REQ-SW03-48` (c); the user, 2026-12-09, `OI-PRIV-89` Q2 A): for each helmet, the
         * profile that holds the warranty owner role or nobody, and the profiles that declined it. Read before any login.
         */
        const val OWNER_ROLE_KEY = "np.warranty-owner.role"

        /**
         * The key made from the warranty owner's recovery code, which seals the owner's bundle (`REQ-SHDR-10` (p)). The core seals it under
         * the owner's own key; the code itself is never kept. It opens only at the owner's login, never for the SHDR upload, and no bundle
         * carries it.
         */
        const val OWNER_BACKUP_KEY = "np.warranty-owner.backup-key"

        /** The random id the owner's bundle is named for, so no other owner's backup is written over it (`REQ-SHDR-10` (s)). The bundle carries it. */
        const val OWNER_BUNDLE_ID_KEY = "np.warranty-owner.bundle-id"

        /**
         * The owner's automatic backup while it is on: the place it was turned on for, when the last backup was made there, and what stopped
         * the last run (`REQ-SHDR-10` (u)). Absent while it is off. No bundle carries it, since the place is this device's.
         */
        const val OWNER_SCHEDULE_KEY = "np.warranty-owner.schedule"

        /** What tells a bundle this device wrote or restored, kept by the core: one it may replace without asking (`REQ-SHDR-10` (s)). */
        const val OWNER_KNOWN_BUNDLES_KEY = "np.warranty-owner.known-bundles"

        /**
         * The keys whose values are sealed at rest (SWR-MG-06, SWR-MG-16), from the core's one list (`itemKeys`, `sealedAtRest`):
         * every key the apps store, which is UHDR until shown not to be (`CLAUDE.md` §5.1): every key of every item a migration
         * carries, the consent keys, the keys not yet sorted, and the per-install keys. Those name a device or an install, but
         * several say something about the person by inference, and nothing shows the others do not.
         */
        fun uhdrKeys(): Set<String> =
            NppsCore.migration(buildJsonObject { put("op", "itemKeys") })["sealedAtRest"]!!.jsonArray.map { it.jsonPrimitive.content }.toSet()

        /**
         * The keys that stay readable while the app is locked (`REQ-PRES-05`, `NP-APP-PRESENCE-001` §4): the fleet device token, the warranty
         * consent flag and the last-paired helmet. The principal accepted this list on 2026-10-21. Every other sealed key is UHDR.
         */
        fun deviceTierKeys(): Set<String> =
            NppsCore.migration(buildJsonObject { put("op", "itemKeys") })["deviceTier"]!!.jsonArray.map { it.jsonPrimitive.content }.toSet()

        /**
         * The warranty owner's keys (`REQ-SHDR-10` (e); the principal, 2026-11-30, `OI-PRIV-63`): the owner's records (the consent, the other
         * decisions), the hub token kept under the owner's consent and the install's role record (`REQ-SW03-48` (c)). They are in neither
         * user tier: [ProtectedStorage.withOwnerTier] seals them under the owner's own key, which a user's clear does not destroy, so a
         * user's move off the phone has no effect on them. An erase destroys that key too.
         */
        fun warrantyOwnerKeys(): Set<String> =
            NppsCore.migration(buildJsonObject { put("op", "itemKeys") })["warrantyOwner"]!!.jsonArray.map { it.jsonPrimitive.content }.toSet()

        /**
         * The keys kept per individual profile on an install that holds several people (`REQ-SW03-47` (a); the user, 2026-12-09,
         * `OI-PRIV-59`), from the core's one list (`perPerson`). Each stays sealed with the list it is in; its value is a map by profile
         * id that [life.neurone.core.profile.ProfileScopedKeyValueStore] reads and writes for the open profile only.
         */
        fun perPersonKeys(): Set<String> =
            NppsCore.migration(buildJsonObject { put("op", "itemKeys") })["perPerson"]!!.jsonArray.map { it.jsonPrimitive.content }.toSet()

        /** The file-name prefix of the warranty owner's staged SHDR records, which a user's clear leaves (`OI-PRIV-63`), named by the core. */
        fun ownerFilePrefix(): String =
            NppsCore.migration(buildJsonObject { put("op", "itemKeys") })["ownerFilePrefix"]!!.jsonPrimitive.content

        /**
         * The keys a host keeps as it stores them and never seals (`REQ-PRES-11`): the presence gate's own records, which the host reads
         * before anyone is present. [uhdrKeys] already leaves them out; [ProtectedStorage] takes them out of any list it is given as well.
         */
        fun hostPlainKeys(): Set<String> =
            NppsCore.migration(buildJsonObject { put("op", "itemKeys") })["hostPlain"]!!.jsonArray.map { it.jsonPrimitive.content }.toSet()

        /** The plain host key that says a clear has begun (`SWR-MG-08`), named by the core. [ClearRecord] reads it. */
        fun clearProgressKey(): String =
            NppsCore.migration(buildJsonObject { put("op", "itemKeys") })["clearProgressKey"]!!.jsonPrimitive.content

        /** The plain host key a finished clear keeps its notice under until it is read (`SWR-MG-06`), named by the core. */
        fun clearedMarkerKey(): String =
            NppsCore.migration(buildJsonObject { put("op", "itemKeys") })["clearedMarkerKey"]!!.jsonPrimitive.content
    }
}
