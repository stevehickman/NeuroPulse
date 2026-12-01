package life.neurone.core.consumable

import life.neurone.core.common.InMemoryKeyValueStore
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertTrue

// Synchronous fake provider — delivers current value on subscribe, matching
// the CurrentValueSubject contract of the retired SwiftUI app (this is exactly what exposed the
// init-order bug in the retired SwiftUI app).
private class FakeCountsProvider(initial: List<Int>) : ConsumableCountsProviding {
    private var current = initial
    private var listener: ((List<Int>) -> Unit)? = null

    override fun observe(listener: (List<Int>) -> Unit): AutoCloseable {
        this.listener = listener
        listener(current) // synchronous delivery of current value
        return AutoCloseable { this.listener = null }
    }

    fun emit(counts: List<Int>) {
        current = counts
        listener?.invoke(counts)
    }
}

class ConsumableTrackerTests {

    // ISC-35: DI provider; isLow semantics incl. intranasal single-use threshold 0.
    // @verifies REQ-SW03-04
    @Test
    fun intranasalIsLowOnlyAtOrPastLimit() {
        val provider = FakeCountsProvider(listOf(0, 0, 0, 0))
        val tracker = ConsumableTracker(provider, InMemoryKeyValueStore())

        // Fresh sleeve (0 sessions): NOT low — lowThreshold is 0, remaining is 1.
        assertFalse(tracker.states[0].isLow)

        provider.emit(listOf(1, 0, 0, 0)) // used once — at limit
        assertTrue(tracker.states[0].isLow)
        assertTrue(tracker.states[0].isExceeded)
        assertTrue(tracker.sessionIsBlocked) // safety-blocking gate
    }

    // @verifies REQ-SW03-04
    @Test
    fun hydrogelLowAtEightRemaining() {
        val provider = FakeCountsProvider(listOf(0, 37, 0, 0)) // 45-37 = 8 remaining
        val tracker = ConsumableTracker(provider, InMemoryKeyValueStore())
        assertTrue(tracker.states[1].isLow)
        assertFalse(tracker.states[1].isExceeded)
        assertFalse(tracker.sessionIsBlocked) // performance-critical, not blocking
    }

    // @verifies REQ-SW03-04
    @Test
    fun activeRemindersFiltersOnlyLowStates() {
        val provider = FakeCountsProvider(listOf(0, 37, 5, 10))
        val tracker = ConsumableTracker(provider, InMemoryKeyValueStore())
        // Only hydrogel (8 remaining ≤ 8) is low; VNS has 25 remaining, foam 140.
        assertEquals(
            listOf(ConsumableKind.ELECTRODE_HYDROGEL),
            tracker.activeReminders.map { it.state.kind },
        )
    }

    // ISC-36: snooze loads BEFORE observation — the synchronous first delivery
    // must not wipe persisted snooze state (the init-order bug of the retired SwiftUI app).
    // @verifies REQ-SW03-04
    @Test
    fun persistedSnoozeSurvivesTrackerRestart() {
        val kv = InMemoryKeyValueStore()
        val provider = FakeCountsProvider(listOf(0, 40, 0, 0))
        val tracker1 = ConsumableTracker(provider, kv)
        tracker1.snooze(1)
        tracker1.snooze(1)
        assertEquals(2, tracker1.states[1].snoozeCount)

        // Restart: new tracker, same store — provider delivers synchronously in init.
        val tracker2 = ConsumableTracker(FakeCountsProvider(listOf(0, 40, 0, 0)), kv)
        assertEquals(2, tracker2.states[1].snoozeCount)
    }

    // @verifies REQ-SW03-04
    @Test
    fun snoozeCapsAtMaxAndSafetyBlockingCannotSnooze() {
        val kv = InMemoryKeyValueStore()
        val provider = FakeCountsProvider(listOf(1, 40, 0, 0))
        val tracker = ConsumableTracker(provider, kv)

        // Intranasal (index 0) is safety-blocking — snooze is refused.
        tracker.snooze(0)
        assertEquals(0, tracker.states[0].snoozeCount)

        // Hydrogel: performance-critical, max 3.
        repeat(5) { tracker.snooze(1) }
        assertEquals(3, tracker.states[1].snoozeCount)
    }

    // @verifies REQ-SW03-04
    @Test
    fun markReplacedResetsCountsAndSnooze() {
        val kv = InMemoryKeyValueStore()
        val tracker = ConsumableTracker(FakeCountsProvider(listOf(0, 40, 0, 0)), kv)
        tracker.snooze(1)
        tracker.markReplaced(1)
        assertEquals(0, tracker.states[1].sessionCount)
        assertEquals(0, tracker.states[1].snoozeCount)
        assertFalse(tracker.states[1].isLow)
    }

    // OI-ACC-08: the hub owns the count, so Mark replaced must reach it — otherwise the hub's
    // next absolute count restores the replaced part's sessions.
    // @verifies REQ-SW03-04
    @Test
    fun markReplacedTellsTheHub() {
        val replaced = mutableListOf<Int>()
        val tracker = ConsumableTracker(
            FakeCountsProvider(listOf(0, 40, 0, 0)), InMemoryKeyValueStore(),
            onReplaced = { replaced += it },
        )
        tracker.markReplaced(1)
        assertEquals(listOf(1), replaced)
        tracker.markReplaced(99) // out of range: nothing local, nothing sent
        assertEquals(listOf(1), replaced)
    }

    // @verifies REQ-SW03-04
    @Test
    fun noCountsMeansNoRemindersAndNoBlock() {
        val tracker = ConsumableTracker(FakeCountsProvider(listOf(0, 0, 0, 0)), InMemoryKeyValueStore())
        assertTrue(tracker.activeReminders.isEmpty())
        assertTrue(tracker.blockingReminders.isEmpty())
        assertFalse(tracker.sessionIsBlocked)
    }

    // @verifies REQ-SW03-04
    @Test
    fun anExceededSleeveIsABlockingReminderAndTheHydrogelAloneNeverBlocks() {
        val exceeded = ConsumableTracker(FakeCountsProvider(listOf(1, 0, 0, 0)), InMemoryKeyValueStore())
        assertEquals(listOf(ConsumableKind.INTRANASAL_SLEEVES), exceeded.blockingReminders.map { it.state.kind })
        assertTrue(exceeded.sessionIsBlocked)

        val lowHydrogel = ConsumableTracker(FakeCountsProvider(listOf(0, 44, 0, 0)), InMemoryKeyValueStore())
        assertTrue(lowHydrogel.activeReminders.isNotEmpty())
        assertFalse(lowHydrogel.sessionIsBlocked, "performance-critical is not blocking")
    }

    // @verifies REQ-SW03-04
    @Test
    fun comfortLongevityAllowsFiveSnoozesAndTheSixthIsRefused() {
        val tracker = ConsumableTracker(FakeCountsProvider(listOf(0, 0, 0, 149)), InMemoryKeyValueStore())
        val foam = ConsumableKind.AUDIO_CUP_FOAM.rawValue
        assertTrue(tracker.states[foam].isLow)
        repeat(10) { tracker.snooze(foam) }
        assertEquals(5, tracker.states[foam].snoozeCount, "comfort/longevity allows at most 5 snoozes")
    }

    // @verifies REQ-SW03-04
    @Test
    fun eachSnoozeAddsOneAndAnIndexOutOfRangeIsIgnored() {
        val tracker = ConsumableTracker(FakeCountsProvider(listOf(0, 44, 0, 0)), InMemoryKeyValueStore())
        val hydrogel = ConsumableKind.ELECTRODE_HYDROGEL.rawValue
        tracker.snooze(hydrogel)
        assertEquals(1, tracker.states[hydrogel].snoozeCount)

        val before = tracker.states
        tracker.snooze(-1)
        tracker.snooze(99)
        tracker.markReplaced(-1)
        assertEquals(before, tracker.states, "an out-of-range index changes nothing")
    }

    // @verifies REQ-SW03-04
    @Test
    fun theInventoryFollowsTheCountsTheHubPushesIncludingAClearedSleeve() {
        val provider = FakeCountsProvider(listOf(1, 0, 0, 0))
        val tracker = ConsumableTracker(provider, InMemoryKeyValueStore())
        assertTrue(tracker.sessionIsBlocked)

        provider.emit(listOf(0, 40, 0, 0)) // sleeve replaced at the hub; hydrogel now low
        assertFalse(tracker.sessionIsBlocked, "the session unblocks when the hub pushes a cleared sleeve count")
        assertEquals(40, tracker.states[ConsumableKind.ELECTRODE_HYDROGEL.rawValue].sessionCount)
    }

    // @verifies REQ-SW03-04
    @Test
    fun duplicateCountUpdatesAreIgnored() {
        val provider = FakeCountsProvider(listOf(0, 37, 0, 0))
        var notifications = 0
        ConsumableTracker(provider, InMemoryKeyValueStore(), onReminderNotification = { notifications++ })
        val after = notifications
        provider.emit(listOf(0, 37, 0, 0)) // identical — removeDuplicates parity
        assertEquals(after, notifications)
    }
}
