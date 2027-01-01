package life.neurone.core.common

// The sealed state in two tiers (NP-APP-PRESENCE-001 §3). The **device tier** is sealed under the data key the device releases on its own,
// so it stays readable while the app is locked; the **UHDR tier** is sealed under the gated key, so it is readable only while the person's
// presence stands (`REQ-PRES-01`, `-05`). Every key not in either tier is passed to the host store as it is.
//
// While locked a UHDR key reads as absent, never as ciphertext. A write made while locked is held in memory, nothing on disk changes, and
// it is applied when the person unlocks, in the order it was made; a write is never silently dropped (a withdrawal of consent made while
// locked must survive, `CLAUDE.md` §6.0). A removal acts on the host store at once, since it discloses nothing.

class TieredKeyValueStore(
    private val inner: KeyValueStore,
    private val device: EncryptedKeyValueStore,
    private val uhdr: EncryptedKeyValueStore,
    private val deviceKeys: Set<String>,
    private val uhdrKeys: Set<String>,
    private val lock: PresenceLock,
) : KeyValueStore {
    /** Writes held while locked, in order. A later write to the same key replaces the earlier one in place. */
    private val pending = LinkedHashMap<String, String>()

    /**
     * Whether this unlock's re-seal and migration pass has finished (`OI-PRIV-62`, M10). Until it has, each write runs it again; once it
     * has, a write only applies what was held, so it no longer loads the earlier key and opens every protected value. Reset at each lock.
     */
    private var passDoneThisUnlock = false

    init {
        require(deviceKeys.none { it in uhdrKeys }) { "a key is in one tier only" }
        lock.onStateChanged { state ->
            if (state == PresenceState.LOCKED) { passDoneThisUnlock = false; uhdr.forgetKey() } else applyPending()
        }
    }

    private fun isUhdr(key: String) = key in uhdrKeys
    private fun open() = lock.isUnlocked

    /** Apply what was held, now that the key can be read. A write that fails stays held, and the ones after it with it. */
    private fun applyPending() {
        if (!passDoneThisUnlock) resealAndMigrate()
        val it = pending.entries.iterator()
        while (it.hasNext()) {
            val (k, v) = it.next()
            try { uhdr.putString(k, v) } catch (e: SecretKeyUnavailableException) { return }
            it.remove()
        }
    }

    /** The once-per-unlock pass: a value still under an earlier key is moved, and a plain one is sealed. */
    private fun resealAndMigrate() {
        // A key moved from the UHDR tier to the device tier is moved off the gated key now that it can be read (the analytics ID and its
        // erasure queue, the principal 2026-11-21). Only the device-tier keys are touched, and none of them was ever the person's.
        device.resealFromLegacy()
        // First the values sealed before the gate was on are moved to the gated key (REQ-PRES-07), so a held write lands on top of them.
        uhdr.resealFromLegacy()
        uhdr.migrate()
        passDoneThisUnlock = device.legacyPassComplete && uhdr.legacyPassComplete
    }

    override fun getString(key: String): String? = when {
        key in deviceKeys -> device.getString(key)
        isUhdr(key) -> if (open()) uhdr.getString(key) else pending[key]
        else -> inner.getString(key)
    }

    override fun putString(key: String, value: String) {
        when {
            key in deviceKeys -> device.putString(key, value)
            isUhdr(key) -> if (open()) { applyPending(); uhdr.putString(key, value) } else { pending.remove(key); pending[key] = value }
            else -> inner.putString(key, value)
        }
    }

    override fun getInt(key: String, default: Int): Int = when {
        key in deviceKeys -> device.getInt(key, default)
        isUhdr(key) -> if (open()) uhdr.getInt(key, default) else pending[key]?.toIntOrNull() ?: default
        else -> inner.getInt(key, default)
    }

    override fun putInt(key: String, value: Int) {
        if (key in deviceKeys || isUhdr(key)) putString(key, value.toString()) else inner.putInt(key, value)
    }

    override fun getBoolean(key: String, default: Boolean): Boolean = when {
        key in deviceKeys -> device.getBoolean(key, default)
        isUhdr(key) -> if (open()) uhdr.getBoolean(key, default) else pending[key]?.let { it.toBooleanStrictOrNull() ?: when (it) { "1" -> true; "0" -> false; else -> null } } ?: default
        else -> inner.getBoolean(key, default)
    }

    override fun putBoolean(key: String, value: Boolean) {
        if (key in deviceKeys || isUhdr(key)) putString(key, value.toString()) else inner.putBoolean(key, value)
    }

    /**
     * **A removal works while locked, and that is deliberate** (`REQ-PRES-01` (b); ruled at `OI-PRIV-10` (4)). It deletes the sealed value
     * from the host store at once and drops any write held for the key, without the gated key and without asking for presence:
     *  - it discloses nothing: no value is read, opened or returned, so the gate's purpose (who may *read* UHDR) is untouched;
     *  - an erase must not depend on the credential: a person who has lost it, or whose keystore key is gone, must still be able to
     *    destroy their record, and an erase is not a weakening (`CLAUDE.md` §5.1, `OI-PRES-10`; the key's own `destroy` needs no presence);
     *  - holding a removal until unlock would leave data the person asked to be rid of on disk, and bring it back if the run ended first.
     * What it costs: whoever holds the unlocked phone and the app can destroy UHDR they cannot read. The gate was never a guard against
     * that (uninstalling the app does the same), and the backup the gate insists on first is the way back (`REQ-PRES-08`).
     * **Do not "fix" this by holding removals.** A caller that removes a key as a step of an ordinary edit, and not to erase, must
     * not do so while locked; this store cannot tell the two apart.
     */
    override fun remove(key: String) {
        pending.remove(key)
        inner.remove(key)
    }

    override fun sync() = inner.sync()
}
