package life.neurone.core.common

import life.neurone.core.consent.TreatmentConsentStore
import life.neurone.core.models.ResearchCategory
import life.neurone.core.research.ResearchSuggestionDraft
import life.neurone.core.research.ResearchSuggestionStore
import life.neurone.core.consumable.ConsumableCountsProviding
import life.neurone.core.consumable.ConsumableResetQueue
import life.neurone.core.consumable.ConsumableTracker
import life.neurone.core.models.CervicalFaultLedger
import life.neurone.core.models.CervicalFaultLedgerStore
import life.neurone.core.models.CervicalFaultRecord
import life.neurone.core.protocol.NPLimitsSet
import life.neurone.core.protocol.NPLimitsStore
import life.neurone.core.protocol.NPModalityType
import life.neurone.core.protocol.NPModalityParams
import life.neurone.core.protocol.NPPBMChannelElement
import life.neurone.core.protocol.NPPBMTranscranialParams
import life.neurone.core.protocol.NPProtocolDefinition
import life.neurone.core.protocol.NPProtocolEntry
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.NPProtocolModality
import life.neurone.core.protocol.NPTDCSLimits
import life.neurone.core.protocol.NPWavelengthChannelRule
import life.neurone.core.protocol.NPWavelengthRulesStore
import life.neurone.core.protocol.PersistedKeys
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.put
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertTrue

/**
 * The held-change record for the stores of the second stage (`REQ-PRES-12` (a); `OI-PRIV-62` (5)): the limits, the protocol library,
 * the wavelength rules, the consumable tracker and its reset queue, and the cervical fault ledger. Each [PresenceInstall.Run] is a cold
 * start over the same host store and keys; a run that is dropped without unlocking is a process the system ended.
 */
class HeldChangesStoresTests {
    private class Hub(private val counts: List<Int>) : ConsumableCountsProviding {
        override fun observe(listener: (List<Int>) -> Unit): AutoCloseable {
            listener(counts)
            return AutoCloseable { }
        }
    }

    private val hubCounts = listOf(0, 37, 0, 0) // the hydrogel tip: low and snoozable

    private val sealed = setOf(
        NPLimitsStore.GLOBAL_KEY, NPLimitsStore.PROFILES_KEY, NPLimitsStore.ACTIVE_PROFILE_KEY, NPLimitsStore.HELMETS_KEY,
        NPLimitsStore.INDIVIDUALS_KEY, NPWavelengthRulesStore.USER_KEY, PersistedKeys.SNOOZE_KEY, PersistedKeys.CONSUMABLE_RESET_KEY,
        PersistedKeys.CERVICAL_FAULT_LEDGER_KEY, NPProtocolLibrary.USER_PROTOCOLS_KEY, NPProtocolLibrary.USED_FAMILIES_KEY,
        NPProtocolLibrary.ARCHIVED_FAMILIES_KEY, NPProtocolLibrary.CLONE_SOURCES_KEY, NPProtocolLibrary.BIPA_ACCEPTED_KEY,
        TreatmentConsentStore.KEY, PersistedKeys.RESEARCH_SUGGESTIONS_KEY, ResearchSuggestionStore.TOKEN_KEY, HeldChanges.CURSOR_KEY,
    )

    /** An install whose record exists: its first unlock made the gated key, and the second made the record. */
    private fun install(): PresenceInstall = PresenceInstall(deviceTier = { setOf(HeldChanges.CURSOR_KEY) }) { sealed }.also { install ->
        install.Run().also { it.held().listen(); it.unlock(); it.kv.putString(PersistedKeys.SNOOZE_KEY, "0,0,0,0"); it.lock.lock() }
        install.Run().also { it.held().listen(); it.unlock() }
        check(install.host.getString(HeldChanges.RECORD_KEY) != null)
    }

    /** One cold start, locked, with its record listening. */
    private fun PresenceInstall.start(): Pair<PresenceInstall.Run, HeldChanges> = Run().let { run -> run to run.held().also { it.listen() } }

    /** Unlock [run] with the record's writes of the unlock undone afterwards: the process ended after the stores wrote, before the record was emptied. */
    private fun PresenceInstall.unlockAndDropTheRecordsEmptying(run: PresenceInstall.Run) {
        val record = host.getString(HeldChanges.RECORD_KEY)
        val cursor = host.getString(HeldChanges.CURSOR_KEY)
        run.unlock()
        host.putString(HeldChanges.RECORD_KEY, record!!)
        host.putString(HeldChanges.CURSOR_KEY, cursor!!)
    }

    // A snooze adds one: replayed twice it would count twice, and the person would lose a snooze the reminder engine allows.
    // @verifies REQ-PRES-12#a
    @Test fun a_snooze_made_while_locked_survives_the_process_and_is_counted_once_when_the_replay_runs_twice() {
        val install = install()
        install.start().let { (run, held) -> ConsumableTracker(Hub(hubCounts), run.kv, lock = run.lock, heldChanges = held).snooze(1) }

        install.start().let { (run, held) ->
            val tracker = ConsumableTracker(Hub(hubCounts), run.kv, lock = run.lock, heldChanges = held)
            install.unlockAndDropTheRecordsEmptying(run)
            assertEquals(1, tracker.states[1].snoozeCount)
        }
        install.start().let { (run, held) ->
            val tracker = ConsumableTracker(Hub(hubCounts), run.kv, lock = run.lock, heldChanges = held)
            run.unlock()
            assertEquals(1, tracker.states[1].snoozeCount, "the same snooze is not counted again")
        }
    }

    // The defect a second reset would bring: the hub, told twice, zeroes the count of sessions run on the new part in between.
    // @verifies REQ-PRES-12#a
    @Test fun a_replacement_marked_while_locked_survives_the_process_and_one_the_hub_was_told_of_is_not_queued_again() {
        val install = install()
        install.start().let { (run, held) ->
            val queue = ConsumableResetQueue(run.kv, run.lock, heldChanges = held)
            queue.add(1)
            queue.add(2)
            val written = mutableListOf<Int>()
            queue.drain { written += it.single().toInt() } // the hub connected while locked
            assertEquals(listOf(1, 2), written)
            queue.add(3) // and then another, with no hub; this process then ends
        }
        install.start().let { (run, held) ->
            val queue = ConsumableResetQueue(run.kv, run.lock, heldChanges = held)
            run.unlock()
            assertEquals(listOf(3), queue.pending)
        }
    }

    // @verifies REQ-PRES-12#a REQ-SW03-83#a
    @Test fun a_cardiac_fault_acknowledged_while_locked_survives_the_process() {
        val install = install()
        val first = CervicalFaultRecord("0123456789abcdeffedcba9876543210", CervicalFaultRecord.Kind.HEART_RATE_CHANGE)
        val second = CervicalFaultRecord("c35a00ff11223344807f01fe10ef9966", CervicalFaultRecord.Kind.HEART_RATE_CHANGE)
        install.start().let { (run, held) ->
            val ledgers = CervicalFaultLedgerStore(run.kv, run.lock, heldChanges = held)
            ledgers.number("p7", listOf(first, second))
            ledgers.acknowledge("p7", listOf(first))
            // What a build before OI-PRIV-41 Q1 held: a device count, which names no session now.
            held.hold(CervicalFaultLedgerStore.HELD_STORE, "set", buildJsonObject { put("name", "7"); put("session", 12) })
        }
        install.start().let { (run, held) ->
            val ledgers = CervicalFaultLedgerStore(run.kv, run.lock, heldChanges = held)
            run.unlock()
            val p7 = ledgers.ledgerFor("p7")
            assertEquals(listOf(1L, 2L), listOf(first, second).map { p7.numberOf(it) }, "numbered in the order they reached the app")
            assertEquals(listOf(second), p7.unacknowledged(listOf(first, second)), "the read made while locked survived the process")
            assertEquals(CervicalFaultLedger(), ledgers.ledgerFor("7"), "a held count is dropped, not made a ledger")
        }
    }

    // @verifies REQ-PRES-12#a
    @Test fun limits_saved_while_locked_survive_the_process() {
        val install = install()
        install.start().let { (run, held) ->
            NPLimitsStore(run.kv, lock = run.lock, heldChanges = held)
                .saveGlobalLimits(NPLimitsSet(name = "Mine", tdcs = NPTDCSLimits(maxIntensityMilliamps = 1.5)))
        }
        install.start().let { (run, held) ->
            val store = NPLimitsStore(run.kv, lock = run.lock, heldChanges = held)
            run.unlock()
            assertEquals(1.5, store.globalLimits!!.tdcs!!.maxIntensityMilliamps)
        }
    }

    // @verifies REQ-PRES-12#a
    @Test fun a_wavelength_window_set_while_locked_survives_the_process() {
        val install = install()
        val rule = NPWavelengthChannelRule(NPPBMChannelElement.LED_808, 808.0, 798.0, 860.0)
        install.start().let { (run, held) -> NPWavelengthRulesStore(run.kv, lock = run.lock, heldChanges = held).setChannel(rule) }
        install.start().let { (run, held) ->
            val store = NPWavelengthRulesStore(run.kv, lock = run.lock, heldChanges = held)
            run.unlock()
            assertEquals(listOf(rule), store.userRules!!.channels)
        }
    }

    // The library is built lazily, after the unlock: its changes wait in the record for it, and no other store's unlock removes them.
    // @verifies REQ-PRES-12#a
    @Test fun a_family_archived_while_locked_reaches_a_library_built_after_the_unlock() {
        val install = install()
        val entry = NPProtocolEntry.Single(
            NPProtocolDefinition(
                name = "Mine",
                modalities = listOf(NPProtocolModality(params = NPModalityParams.PbmTranscranial(NPPBMTranscranialParams()))),
            ),
        )
        install.start().let { (run, held) -> NPProtocolLibrary(run.kv, lock = run.lock, heldChanges = held).archiveFamily(entry) }
        install.start().let { (run, held) ->
            val limits = NPLimitsStore(run.kv, lock = run.lock, heldChanges = held) // another store, which takes its own changes only
            run.unlock()
            check(limits.isReadable)
            val library = NPProtocolLibrary(run.kv, lock = run.lock, heldChanges = held)
            assertTrue(library.isArchived(entry))
        }
    }

    // The case this item began with: a consent withdrawn while locked and lost when the system ended the app.
    // @verifies REQ-PRES-12#a
    @Test fun a_treatment_consent_withdrawn_while_locked_survives_the_process() {
        val install = install()
        install.Run().also { run ->
            run.unlock()
            check(TreatmentConsentStore(run.kv, run.lock).record(all = true, modalities = emptySet()))
            run.lock.lock()
        }
        install.start().let { (run, held) -> TreatmentConsentStore(run.kv, run.lock, heldChanges = held).withdraw(NPModalityType.TDCS) }
        install.start().let { (run, held) ->
            val store = TreatmentConsentStore(run.kv, run.lock, heldChanges = held)
            run.unlock()
            assertTrue(store.hasDecided)
            assertTrue(!store.isConsented(NPModalityType.TDCS), "the withdrawal reached the sealed consent")
            assertTrue(store.isConsented(NPModalityType.VNS_HRV), "and nothing else was withdrawn")
        }
    }

    // A replay of the blanking after a later opt-in must not blank the new token: that would be a second blanking the person never made.
    // @verifies REQ-PRES-12#a
    @Test fun an_author_token_withdrawn_while_locked_is_blanked_after_a_restart_and_a_replay_leaves_a_later_token_alone() {
        val install = install()
        val draft = ResearchSuggestionDraft(title = "40Hz for sleep", body = "Gamma and sleep onset.", categories = setOf(ResearchCategory.SLEEP))
        fun store(run: PresenceInstall.Run, held: HeldChanges?) =
            ResearchSuggestionStore(run.kv, today = { "2026-12-05" }, portalOptedIn = { true }, lock = run.lock, heldChanges = held)
        install.Run().also { run -> run.unlock(); check(store(run, null).submit(draft)); run.lock.lock() }
        install.start().let { (run, held) -> store(run, held).forgetAuthorToken() } // locked; this process then ends

        install.start().let { (run, held) ->
            val s = store(run, held)
            install.unlockAndDropTheRecordsEmptying(run)
            assertEquals(listOf(""), s.suggestions.map { it.authorDeviceToken }, "blanked after the restart")
            check(s.submit(draft)) // a later opt-in: a new token
        }
        install.start().let { (run, held) ->
            val s = store(run, held)
            run.unlock()
            assertEquals(1, s.suggestions.count { it.authorDeviceToken.isNotEmpty() }, "the replay left the new suggestion's token")
        }
    }
}
