package life.neurone.core.research

import life.neurone.core.platform.todayIso
import life.neurone.core.common.HeldChanges
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PresenceLock
import life.neurone.core.common.PresenceState
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.protocol.PersistedKeys
import kotlinx.serialization.builtins.ListSerializer
import kotlinx.serialization.json.Json
import life.neurone.core.common.UUID

// Port of ResearchSuggestionStore from the retired SwiftUI app. Local suggestion state + optimistic vote/intent/pledge
// updates; backend sync is a T1 stub. Persists via KeyValueStore (parallel of the UserDefaults of the retired SwiftUI app
// + a Keychain device token). Pure-JVM, so the vote/pledge accounting is unit-testable.
class ResearchSuggestionStore(
    private val store: KeyValueStore,
    private val json: Json = Json { ignoreUnknownKeys = true },
    private val today: () -> String = { todayIso() },
    /**
     * Whether the person has opted into the suggestion portal (L4, `ResearchConsentState.suggestionPortalOptIn`). Without it
     * there is "no portal" (`consent-engine.md` §6.2), so nothing is authored and no author token is made (`OI-PRIV-08` (3)).
     * The default refuses: a store built without the consent state accepts no suggestion.
     */
    private val portalOptedIn: () -> Boolean = { false },
    /**
     * The presence lock when the host gates UHDR (`NP-APP-PRESENCE-001`), or null when it does not. With a lock this store holds no
     * suggestion while locked and reads them again at each unlock (`REQ-PRES-01` (d), `OI-PRIV-19`). Used from one thread.
     */
    private val lock: PresenceLock? = null,
    /**
     * The held-change record of a gated host (`REQ-PRES-12` (a)), or null. The blanking of the author tokens that a withdrawal made
     * while locked leaves for the unlock is written there, so it survives the process; blanking twice changes nothing.
     */
    private val heldChanges: HeldChanges? = null,
) {
    companion object {
        /** This store's name in the held-change record. */
        const val HELD_STORE = "researchSuggestions"
        const val TOKEN_KEY = "np.research.device-token"
    }

    /** Whether [submit] would accept a valid draft: the person is opted into the portal. */
    val canSubmit: Boolean
        get() = portalOptedIn()

    var suggestions: List<ResearchSuggestion> = emptyList()
        private set

    /** Whether [suggestions] is what the store holds. False while locked, when a locked read of "absent" is not "no suggestions". */
    val isReadable: Boolean get() = loaded

    private var loaded = false

    /** Whether the author tokens on the stored suggestions must be blanked at the next unlock (a withdrawal made while locked). */
    private var blankTokensAtUnlock = false

    /** Whether the person's token must be removed at the next unlock: forgotten while locked, when whose it is was not known. */
    private var forgetTokenAtUnlock = false

    init {
        if (lock == null || lock.isUnlocked) {
            load()
            loaded = true
        }
        lock?.onStateChanged { state ->
            if (state == PresenceState.LOCKED) {
                suggestions = emptyList()
                loaded = false
            } else {
                load()
                loaded = true
                val ops = heldChanges?.takeFor(HELD_STORE).orEmpty().map { it.op }
                if (forgetTokenAtUnlock || "forgetToken" in ops) {
                    forgetTokenAtUnlock = false
                    store.remove(TOKEN_KEY)
                }
                val recorded = "blankTokens" in ops
                if (blankTokensAtUnlock || recorded) {
                    blankTokensAtUnlock = false
                    blankTokens()
                }
                if (lock?.isUnlocked == true) heldChanges?.done(HELD_STORE)
            }
        }
    }

    /** Function 1 — submit a new idea. Returns false for an invalid draft, or when the person is not opted into the portal (no insert, no token). */
    fun submit(draft: ResearchSuggestionDraft): Boolean {
        if (!loaded) return false // a suggestion is written on a list that was read
        if (!portalOptedIn()) return false
        if (!draft.isValid) return false
        val suggestion = ResearchSuggestion(
            title = draft.title.trim(),
            body = draft.body.trim(),
            categories = draft.categories.toList(),
            submittedAtDay = today(),
            authorDeviceToken = deviceToken(),
            participationIntentCount = if (draft.hasParticipationIntent) 1 else 0,
            pledgedAmount = draft.pledgeAmount,
            hasParticipationIntent = draft.hasParticipationIntent,
            pledgeAmount = if (draft.pledgeAmount > 0) draft.pledgeAmount else null,
        )
        suggestions = listOf(suggestion) + suggestions
        save()
        return true
    }

    /** Function 1 — community up-vote toggle. */
    fun toggleVote(id: String) = mutate(id) { s ->
        val wasVoting = s.didVote
        s.copy(didVote = !wasVoting, voteCount = s.voteCount + if (wasVoting) -1 else 1)
    }

    /** Function 2 — pre-identified subject pool intent toggle. */
    fun toggleParticipationIntent(id: String) = mutate(id) { s ->
        val was = s.hasParticipationIntent
        s.copy(
            hasParticipationIntent = !was,
            participationIntentCount = s.participationIntentCount + if (was) -1 else 1,
        )
    }

    /** Function 3 — crowdfunding pledge (intent only — no charge until a campaign activates). */
    fun pledge(amount: Int, id: String) = mutate(id) { s ->
        val previous = s.pledgeAmount ?: 0
        s.copy(pledgeAmount = amount, pledgedAmount = s.pledgedAmount - previous + amount)
    }

    private inline fun mutate(id: String, transform: (ResearchSuggestion) -> ResearchSuggestion) {
        // A vote, an intent or a pledge is made on a suggestion the person can see, and none can be seen while locked.
        if (!loaded) return
        suggestions = suggestions.map { if (it.id == id) transform(it) else it }
        save()
    }

    /**
     * The person withdrew the portal opt-in or blanket research consent (`OI-PRIV-08` (3)). The author token is the one value
     * that joins everything a person wrote, so it does not outlive the consent it was made under: it is forgotten here, and a
     * suggestion submitted after a later opt-in gets a new one that cannot be joined to the old. The suggestions already on this
     * device stay (they are the person's own record) but no longer name an author, so a sync written later has no token to send
     * for them and cannot join them to each other or to anything newer.
     */
    fun forgetAuthorToken() {
        try {
            store.remove(TOKEN_KEY) // a removal acts at once, locked or not (`REQ-PRES-01` (b))
        } catch (e: SecretKeyUnavailableException) {
            // The token is the open person's (`REQ-SW03-47` (a)), and whose profile is open is not known while locked: it goes at the
            // unlock, before any new one can be made (an opt-in is refused while locked).
            if (lock == null) throw e
            forgetTokenAtUnlock = true
            heldChanges?.hold(HELD_STORE, "forgetToken")
        }
        if (!loaded) {
            // The suggestions cannot be read to blank their tokens, so it is done at the unlock, on what is read then.
            blankTokensAtUnlock = true
            heldChanges?.hold(HELD_STORE, "blankTokens")
            return
        }
        blankTokens()
    }

    /**
     * Blank every author token but the one the device holds now. After a withdrawal there is none, so every token goes; a blanking
     * replayed from the held-change record after a later opt-in leaves the new token on what was written under it (`REQ-PRES-12` (a)).
     */
    private fun blankTokens() {
        val current = store.getString(TOKEN_KEY)
        if (suggestions.any { it.authorDeviceToken.isNotEmpty() && it.authorDeviceToken != current }) {
            suggestions = suggestions.map { if (it.authorDeviceToken == current) it else it.copy(authorDeviceToken = "") }
            save()
        }
    }

    // MARK: Device token (opaque, persisted, no identity)

    private fun deviceToken(): String {
        store.getString(TOKEN_KEY)?.let { return it }
        val token = UUID.randomUUID().toString()
        store.putString(TOKEN_KEY, token)
        return token
    }

    // MARK: Persistence

    /**
     * Another profile was opened, or none (`REQ-SW03-47` (a)): the newly open person's suggestions, votes and pledges are read in place
     * of the last person's, and their own token joins what they submit. Does nothing while locked.
     */
    fun personChanged() {
        if (lock != null && !lock.isUnlocked) return
        suggestions = emptyList()
        load()
        loaded = true
    }

    private fun load() {
        val blob = store.getString(PersistedKeys.RESEARCH_SUGGESTIONS_KEY) ?: return
        suggestions = runCatching {
            json.decodeFromString(ListSerializer(ResearchSuggestion.serializer()), blob)
        }.getOrDefault(emptyList())
    }

    private fun save() {
        if (lock != null && !lock.isUnlocked) return
        try {
            store.putString(PersistedKeys.RESEARCH_SUGGESTIONS_KEY, json.encodeToString(ListSerializer(ResearchSuggestion.serializer()), suggestions))
        } catch (e: SecretKeyUnavailableException) {
            if (lock == null) throw e
        }
    }
}
