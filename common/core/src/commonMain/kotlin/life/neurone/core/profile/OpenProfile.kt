package life.neurone.core.profile

import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.JsonPrimitive
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PresenceLock
import life.neurone.core.common.PresenceState
import life.neurone.core.protocol.NPLimitsStore

/** Whose state a per-person read or write is for (`NP-SW-001` `REQ-SW03-47` (a), (b)). */
sealed interface Whose {
    /**
     * The presence gate is locked. The profiles are sealed with the rest, so whose profile is open is not known: a per-person value
     * reads as absent, and a write is refused as the sealed store refuses it, so a store holds the change for the unlock as before
     * (`REQ-PRES-01` (d), `REQ-PRES-12`).
     */
    data object NotKnown : Whose

    /** No profile is open: nothing is read for anyone and nothing is kept for anyone (`REQ-SW03-47` (b)). */
    data object Nobody : Whose

    /** The profile [id] is open. */
    data class Profile(val id: String) : Whose
}

/**
 * Which individual profile's state is open on this run (`REQ-SW03-47`; the user, 2026-12-09, `OI-PRIV-59`). An install holds several
 * people, each with their own consent, treatment consent, biometric release, age declaration, history, analytics identity and portal
 * token, and the per-person stores read and write the open profile's only ([ProfileScopedKeyValueStore]).
 *
 * **Opening is still a selection.** The login per profile (`REQ-SW03-47` (c) to (e): a key of its own that only the person's credential
 * opens) is not built, so a profile is open when it is the active one ([NPLimitsStore.activeProfileId]), and choosing it is all it takes.
 * When that login is built, [select] is what it calls once the person's credential has opened the profile.
 *
 * The open profile is read from the stored active profile itself ([persisted]), not from [NPLimitsStore]'s memory, so it is known to
 * every store that reads at an unlock, whatever order their listeners run in. While the presence gate is locked it is not known ([Whose.NotKnown]).
 * Used from one thread, as every store here is.
 */
class OpenProfile(
    private val lock: PresenceLock? = null,
    /** The stored active profile, or null when none is chosen or it names no saved profile ([persistedActive]). Read only while known. */
    private val persisted: () -> String?,
) {
    private val _id = MutableStateFlow<String?>(null)

    /** [id], for a screen that is composed again when another profile is opened (or none, or the gate locks). */
    val idFlow: StateFlow<String?> = _id.asStateFlow()

    private var read = false
    private val listeners = mutableListOf<(String?) -> Unit>()

    init {
        lock?.onStateChanged { state ->
            read = false
            // Read at once at the unlock, so the flow says whose state the stores are about to read; nothing is read while locked.
            if (state == PresenceState.LOCKED) _id.value = null else current()
        }
    }

    /** False while the presence gate is locked: the profiles are sealed, so whose profile is open is not known. */
    val isKnown: Boolean get() = lock == null || lock.isUnlocked

    /** The open profile's id; null when none is open, or while it is not known ([isKnown]). */
    val id: String? get() = current()

    /** Whose state a per-person read or write is for now. */
    val whose: Whose
        get() = if (!isKnown) Whose.NotKnown else current()?.let { Whose.Profile(it) } ?: Whose.Nobody

    private fun current(): String? {
        if (!isKnown) return null
        if (!read) {
            _id.value = runCatching(persisted).getOrNull()
            read = true
        }
        return _id.value
    }

    /**
     * Open [id]'s profile, or none with null. The listeners run when it changes, after the change, so each per-person store reads the
     * newly open profile's state. Ignored while not known: no profile can be chosen while the gate is locked.
     */
    fun select(id: String?) {
        if (!isKnown) return
        val before = current()
        _id.value = id
        read = true
        if (before != id) listeners.toList().forEach { it(id) }
    }

    /**
     * Read the stored active profile again, without telling the listeners: a profile was written straight to the store (the install's
     * first, [NPLimitsStore.openFirstProfile]) before the stores read it, at a launch, an unlock or after a restore. Ignored while not known.
     */
    fun reread() {
        if (!isKnown) return
        read = false
        current()
    }

    /** Run [listener] each time another profile is opened, or none. */
    fun onChanged(listener: (String?) -> Unit) {
        listeners += listener
    }

    companion object {
        private val json = Json { ignoreUnknownKeys = true }

        /** The active profile stored by [NPLimitsStore], when it names a saved profile; null otherwise. */
        fun persistedActive(store: KeyValueStore): String? {
            val id = store.getString(NPLimitsStore.ACTIVE_PROFILE_KEY) ?: return null
            return id.takeIf { it in profileIds(store) }
        }

        /** The ids of the saved individual profiles, in the order [NPLimitsStore] keeps them; none when the list cannot be read. */
        fun profileIds(store: KeyValueStore): List<String> {
            val text = store.getString(NPLimitsStore.PROFILES_KEY) ?: return emptyList()
            val list = runCatching { json.parseToJsonElement(text) }.getOrNull() as? JsonArray ?: return emptyList()
            return list.mapNotNull { ((it as? JsonObject)?.get("id") as? JsonPrimitive)?.takeIf { p -> p.isString }?.content }.distinct()
        }
    }
}
