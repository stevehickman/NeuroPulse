package life.neurone.core.consumable

import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.HeldChanges
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PresenceLock
import life.neurone.core.common.PresenceState
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.protocol.PersistedKeys

/**
 * Source of consumable session counts. Port of ConsumableCountsProviding from the retired SwiftUI app.
 * The production implementation adapts the GATT manager's CONSUMABLE_STATUS
 * notifications; tests provide a synchronous fake.
 *
 * Contract: [observe] delivers the CURRENT value synchronously on
 * subscription (the CurrentValueSubject semantics of the retired SwiftUI app, OI-UI-KMP-05), then every
 * subsequent distinct update.
 */
fun interface ConsumableCountsProviding {
    fun observe(listener: (List<Int>) -> Unit): AutoCloseable
}

/**
 * Measurement-triggered consumable reminder engine. Port of the retired SwiftUI app's
 * ConsumableTracker.swift. Per CLAUDE.md §5.2: all reminders are
 * measurement-triggered, not calendar-triggered. Reminder levels:
 * safety-blocking (cannot dismiss), performance-critical (snooze ≤3×),
 * comfort (≤5×).
 *
 * Every trigger here is a SESSION COUNT from the hub's SHDR-class CONSUMABLE_STATUS —
 * an *exposure count* in CLAUDE.md §2.3's sense, not a condition measurement of the
 * part. Two consequences, stated because the bare phrase "measurement-triggered" hides
 * both: a count cannot see a part that failed early, was damaged, or degraded off the
 * device; and a count whose limit was back-derived from a calendar is a calendar prompt
 * in disguise, which is why AUDIO_CUP_FOAM's limit is labelled an unvalidated
 * placeholder (OI-ACC-02 / OI-ACC-04, CLAUDE.md Rev 48). No trigger in this engine is
 * time-denominated, and none can be: the headset has no VBAT rail.
 *
 * Notification delivery is platform-side (:app) via [onReminderNotification];
 * lock-screen content must use a generic "NeurOne" title with consumable
 * detail only in the body (NP-PRIV-ANALYSIS-003 LOW-1).
 */
class ConsumableTracker(
    countsProvider: ConsumableCountsProviding,
    private val store: KeyValueStore,
    private val onReminderNotification: (ConsumableReminder) -> Unit = {},
    /**
     * Tells the hub a part was replaced (OI-ACC-08): the hub owns the count, and without this
     * its next CONSUMABLE_STATUS notification would restore the old one. The :app wires it to
     * NeurOneGattManager.requestConsumableReset.
     */
    private val onReplaced: (Int) -> Unit = {},
    /**
     * The presence lock when the host gates UHDR (`NP-APP-PRESENCE-001`), or null when it does not. The session counts come live from
     * the hub and are never stored; the snooze counts are stored and sealed. While locked the snooze counts read as 0, so a reminder
     * can repeat but never goes missing (`NP-APP-PRESENCE-001` §3), and nothing is written: a write of those zeros would replace the
     * sealed snooze counts at the unlock and reset the limits of `CLAUDE.md` §5.2 every launch (`REQ-PRES-01` (d), `OI-PRIV-19`).
     * Used from one thread.
     */
    private val lock: PresenceLock? = null,
    /**
     * The held-change record of a gated host (`REQ-PRES-12` (a)), or null. A snooze or a replacement made while locked is written
     * there, and kept in memory only when it cannot be. A snooze adds one, so applying it twice would count it twice: the ids of the
     * changes applied at the last unlock are written with the snooze counts, in the same value, and a change already among them is
     * not applied again.
     */
    private val heldChanges: HeldChanges? = null,
) {
    companion object {
        /** This store's name in the held-change record. */
        const val HELD_STORE = "consumables"
    }

    var states: List<ConsumableState> =
        ConsumableKind.entries.map { ConsumableState(kind = it, sessionCount = 0) }
        private set

    var activeReminders: List<ConsumableReminder> = emptyList()
        private set
    var blockingReminders: List<ConsumableReminder> = emptyList()
        private set

    private val subscription: AutoCloseable

    /** Whether the snooze counts in [states] are the stored ones. False while locked. */
    val snoozeIsReadable: Boolean get() = snoozeLoaded

    private var snoozeLoaded = false

    /** Snoozes and replacements made while locked, oldest first, replayed on the snooze counts read at the unlock. */
    private val held = mutableListOf<() -> Unit>()

    /** The ids of the held changes applied at the last unlock, stored with the snooze counts so a replay applies none of them twice. */
    private var appliedIds: List<String> = emptyList()

    init {
        // Snooze state MUST load before count observation begins — the provider
        // delivers its current value synchronously on subscription, which
        // persists snooze; loading first ensures snooze counts survive restart.
        // (the init-order bug fix in the retired SwiftUI app preserved — NP-PRIV-ANALYSIS-003 session.)
        if (lock == null || lock.isUnlocked) {
            loadPersistedSnooze()
            snoozeLoaded = true
        }
        lock?.onStateChanged { state -> if (state == PresenceState.LOCKED) forgetSnooze() else readSnooze() }
        subscription = countsProvider.observe { counts -> handleUpdatedCounts(counts) }
    }

    /** The lock closed: no snooze count stays decrypted in this tracker. The hub's session counts are live and stay. */
    private fun forgetSnooze() {
        states = states.map { it.copy(snoozeCount = 0) }
        appliedIds = emptyList()
        snoozeLoaded = false
        recomputeReminders()
    }

    /** The lock opened: read the sealed snooze counts, run what was held on them, and show the reminders they give. */
    private fun readSnooze() {
        loadPersistedSnooze()
        snoozeLoaded = true
        val recorded = heldChanges?.takeFor(HELD_STORE).orEmpty()
        recorded.filter { it.id !in appliedIds }.forEach { c ->
            val index = c.args["index"]?.jsonPrimitive?.int ?: return@forEach
            when (c.op) {
                "snooze" -> addSnooze(index)
                "replaced" -> resetSnooze(index)
            }
        }
        appliedIds = recorded.map { it.id }
        val operations = held.toList()
        held.clear()
        operations.forEach { it() }
        if (persistSnooze()) heldChanges?.done(HELD_STORE)
        recomputeReminders()
    }

    private var lastCounts: List<Int>? = null

    private fun handleUpdatedCounts(counts: List<Int>) {
        if (counts == lastCounts) return // removeDuplicates parity
        lastCounts = counts
        states = states.map { s ->
            if (s.kind.rawValue < counts.size) s.copy(sessionCount = counts[s.kind.rawValue]) else s
        }
        persistSnooze()
        recomputeReminders()
    }

    // ── Reminder computation ─────────────────────────────────────────────

    private fun recomputeReminders() {
        val all = mutableListOf<ConsumableReminder>()
        val blocking = mutableListOf<ConsumableReminder>()

        for (state in states.filter { it.isLow }) {
            val reminder = ConsumableReminder(state)
            all += reminder
            if (reminder.isBlocking) blocking += reminder
            if (!state.canSnooze || state.snoozeCount == 0) {
                onReminderNotification(reminder)
            }
        }

        activeReminders = all
        blockingReminders = blocking
    }

    // ── User actions ─────────────────────────────────────────────────────

    fun snooze(consumableIndex: Int) {
        if (!snoozeLoaded) {
            if (heldChanges?.hold(HELD_STORE, "snooze", index(consumableIndex)) != true) held += { snooze(consumableIndex) }
            return
        }
        if (!addSnooze(consumableIndex)) return
        persistSnooze()
        recomputeReminders()
    }

    /** One more snooze of [consumableIndex], where its kind may be snoozed. False if nothing changed. */
    private fun addSnooze(consumableIndex: Int): Boolean {
        val state = states.getOrNull(consumableIndex) ?: return false
        if (!state.canSnooze) return false
        states = states.mapIndexed { i, s ->
            if (i == consumableIndex) s.copy(snoozeCount = s.snoozeCount + 1) else s
        }
        return true
    }

    private fun index(i: Int) = buildJsonObject { put("index", i) }

    fun markReplaced(consumableIndex: Int) {
        if (consumableIndex >= states.size) return
        if (!snoozeLoaded) {
            // The hub owns the count and is told now. The stored snooze count is zeroed at the unlock, on what is read then.
            if (heldChanges?.hold(HELD_STORE, "replaced", index(consumableIndex)) != true) held += { resetSnooze(consumableIndex) }
            states = states.mapIndexed { i, s -> if (i == consumableIndex) s.copy(sessionCount = 0, snoozeCount = 0) else s }
            recomputeReminders()
            onReplaced(consumableIndex)
            return
        }
        states = states.mapIndexed { i, s ->
            if (i == consumableIndex) s.copy(sessionCount = 0, snoozeCount = 0) else s
        }
        persistSnooze()
        recomputeReminders()
        onReplaced(consumableIndex)
    }

    // ── Session start gate ───────────────────────────────────────────────

    val sessionIsBlocked: Boolean get() = blockingReminders.isNotEmpty()

    // ── Persistence (snooze counts survive app restart) ─────────────────

    private fun resetSnooze(consumableIndex: Int) {
        states = states.mapIndexed { i, s -> if (i == consumableIndex) s.copy(snoozeCount = 0) else s }
    }

    /** Write the snooze counts, and after them the ids of the held changes they include ("1,0,2|id,id"). False if nothing was written. */
    private fun persistSnooze(): Boolean {
        if (!snoozeLoaded || (lock != null && !lock.isUnlocked)) return false
        val counts = states.joinToString(",") { it.snoozeCount.toString() }
        try {
            store.putString(PersistedKeys.SNOOZE_KEY, if (appliedIds.isEmpty()) counts else counts + "|" + appliedIds.joinToString(","))
            return true
        } catch (e: SecretKeyUnavailableException) {
            if (lock == null) throw e
            return false
        }
    }

    private fun loadPersistedSnooze() {
        val stored = store.getString(PersistedKeys.SNOOZE_KEY)
        appliedIds = stored?.substringAfter("|", "")?.split(",")?.filter { it.isNotEmpty() }.orEmpty()
        val counts = stored?.substringBefore("|")
            ?.split(",")
            ?.mapNotNull { it.toIntOrNull() }
            ?: return
        states = states.mapIndexed { i, s ->
            if (i < counts.size) s.copy(snoozeCount = counts[i]) else s
        }
    }

    fun close() = subscription.close()
}
