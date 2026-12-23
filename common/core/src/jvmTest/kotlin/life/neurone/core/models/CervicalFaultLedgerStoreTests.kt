package life.neurone.core.models

import life.neurone.core.common.PresenceInstall
import life.neurone.core.protocol.PersistedKeys
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * Where each person's cervical fault ledger is kept (`OI-PRIV-19`, `OI-PRIV-41` Q1): one sealed value, not one key per person that no
 * protected list names, and never replaced by a store built locked.
 */
class CervicalFaultLedgerStoreTests {

    private val key = PersistedKeys.CERVICAL_FAULT_LEDGER_KEY
    private val sealed = setOf(key)

    private fun sid(n: Int): String = (0 until 16).joinToString("") { (((n + 11 * it) and 0xFF) + 0x100).toString(16).substring(1) }
    private fun cutoffs(vararg n: Int) = n.map { CervicalFaultRecord(sid(it), CervicalFaultRecord.Kind.HEART_RATE_CHANGE) }

    /** An install whose sealed value already holds: [p1] numbered sessions 1 and 2, session 1 read; nobody named, session 9. */
    private fun installWithLedgers(): PresenceInstall = PresenceInstall { sealed }.also { install ->
        val run = install.Run()
        run.unlock()
        val store = CervicalFaultLedgerStore(run.kv, run.lock)
        store.number("p1", cutoffs(1, 2))
        store.acknowledge("p1", cutoffs(1))
        store.number(null, cutoffs(9))
        run.lock.lock()
    }

    // @verifies REQ-PRES-01#d REQ-SW03-83#c
    @Test fun each_persons_ledger_is_kept_under_the_one_sealed_key_and_not_under_a_key_per_person() {
        val install = installWithLedgers()
        val run = install.Run()
        val store = CervicalFaultLedgerStore(run.kv, run.lock)
        run.unlock()

        val p1 = store.ledgerFor("p1")
        assertEquals(listOf(1L, 2L), cutoffs(1, 2).map { p1.numberOf(it) })
        assertEquals(cutoffs(2), p1.unacknowledged(cutoffs(1, 2)), "session 1 read, session 2 not")
        assertEquals(1L, store.ledgerFor(null).numberOf(cutoffs(9).single()))
        assertEquals(cutoffs(1, 2), store.ledgerFor("p2").unacknowledged(cutoffs(1, 2)), "another person has read nothing of p1's")
        assertNull(install.host.getString("$key.p1"), "no per-person key is written in the clear")
        assertNull(install.host.getString("$key.unnamed"))
    }

    // @verifies REQ-PRES-01#d REQ-SW03-83#a
    @Test fun a_ledger_built_locked_reads_nothing_and_a_change_made_then_joins_the_sealed_ledger_in_order() {
        val run = installWithLedgers().Run()
        var told = 0
        val store = CervicalFaultLedgerStore(run.kv, run.lock) { told++ }

        assertTrue(store.ledgerFor("p1").blocksCervicalRestart(cutoffs(1)), "locked, every fault shows and a cervical restart stays blocked")
        store.number("p1", cutoffs(3))
        store.acknowledge("p1", cutoffs(2))
        assertEquals(emptyList(), store.ledgerFor("p1").unacknowledged(cutoffs(2)), "a read made now is not forgotten while locked")

        run.unlock()

        val p1 = store.ledgerFor("p1")
        assertEquals(listOf(1L, 2L, 3L), cutoffs(1, 2, 3).map { p1.numberOf(it) },
            "the session that reached the app while locked takes the person's next number, not a number counted from nothing")
        assertEquals(cutoffs(3), p1.unacknowledged(cutoffs(1, 2, 3)), "sealed and held reads both stand")
        assertEquals(1L, store.ledgerFor(null).numberOf(cutoffs(9).single()), "nobody else's ledger was replaced")
        assertEquals(1, told, "the caller re-reads its faults against the real ledgers")
    }

    // @verifies REQ-PRES-01#d REQ-SW03-83#e
    @Test fun the_counter_value_of_the_earlier_build_reads_as_nothing_read_and_is_replaced() {
        val install = PresenceInstall { sealed }
        val run = install.Run()
        run.unlock()
        run.kv.putString(key, """{"7":41,"unnamed":3}""") // the sealed value before OI-PRIV-41 Q1: a tag to the last device count read
        val store = CervicalFaultLedgerStore(run.kv, run.lock)

        assertEquals(cutoffs(1), store.ledgerFor("p1").unacknowledged(cutoffs(1)), "a count names no session: nothing is read")
        assertEquals(cutoffs(1), store.ledgerFor(null).unacknowledged(cutoffs(1)))
        store.acknowledge("p1", cutoffs(1))
        assertEquals(emptyList(), store.ledgerFor("p1").unacknowledged(cutoffs(1)))
        assertTrue(run.kv.getString(key)!!.contains(sid(1)) && !run.kv.getString(key)!!.contains("41"), "the first write replaces it")
    }

    // The defect: an old key was moved only when its person was next the active user, so the others stayed in the clear for good.
    // Each holds a device count, which names no session now: removed, not moved.
    // @verifies REQ-PRES-01#d REQ-SW03-83#e
    @Test fun every_old_per_person_key_the_caller_names_is_removed_and_nothing_of_it_is_moved() {
        val install = installWithLedgers()
        install.host.putString("$key.7", "41")
        install.host.putString("$key.unnamed", "9")
        install.host.putString("$key.6", "not a number")
        val run = install.Run()
        val store = CervicalFaultLedgerStore(run.kv, run.lock)

        store.migrateLegacy(listOf(6L, 7L))
        assertEquals("41", install.host.getString("$key.7"), "locked: nothing is read or removed")

        run.unlock()
        store.migrateLegacy(listOf(6L, 7L))

        listOf("6", "7", "unnamed").forEach { assertNull(install.host.getString("$key.$it"), "$it: nothing left in the clear") }
        assertEquals(listOf(1L, 2L), cutoffs(1, 2).map { store.ledgerFor("p1").numberOf(it) }, "the sealed ledgers stand")
        assertEquals(cutoffs(1), store.ledgerFor("7").unacknowledged(cutoffs(1)), "no count became a ledger")
    }
}
