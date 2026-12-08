package life.neurone.core.common

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotEquals
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * A gated install whose key the system deleted (#936; `OI-PRES-06`, `OI-PRES-07`). Android deletes an auth-bound Keystore key when the
 * screen lock is removed, and iOS a `.userPresence` Keychain item when the passcode is; after the person sets a lock again, the unlock
 * passes and the gated store answers "no key". That is not the keystore failing to answer (`REQ-PRES-09` (b), where the run is held in
 * memory): the values sealed under the old key open under nothing, ever, and the backup is the way back (`REQ-PRES-08`). So the run
 * opens gated, the old values read as absent, nothing is written over them until the person writes that value again, nothing is
 * written in the clear, and what is written is sealed under a new key that only the person's presence opens.
 */
class GatedKeyGoneTests {
    private val a = "np.test.consent"
    private val b = "np.test.history"

    private fun installWithValues(): PresenceInstall = PresenceInstall { setOf(a, b) }.also { install ->
        val run = install.Run()
        run.unlock()
        run.kv.putString(a, "withdrawn")
        run.kv.putString(b, "three sessions")
        run.lock.lock()
    }

    // @verifies REQ-PRES-09#d
    @Test fun the_old_values_read_as_absent_and_stay_on_disk_as_they_were_and_nothing_is_written_in_the_clear() {
        val install = installWithValues()
        val sealedA = install.host.getString(a)!!
        val sealedB = install.host.getString(b)!!
        install.loseGatedKey()

        val run = install.Run()
        run.unlock()

        assertNull(run.kv.getString(a), "a value under the deleted key opens under nothing: absent, never ciphertext")
        assertNull(run.kv.getString(b))
        assertEquals(sealedA, install.host.getString(a), "the unlock writes nothing over it")
        assertEquals(sealedB, install.host.getString(b))
        assertTrue(install.host.getString(a)!!.startsWith(EncryptedKeyValueStore.PREFIX))
    }

    // The way back: a restore writes the values again, under a new key that the gate still guards.
    // @verifies REQ-PRES-09#d
    @Test fun a_value_written_again_is_sealed_under_a_new_gated_key_and_only_that_value_is_replaced() {
        val install = installWithValues()
        val sealedB = install.host.getString(b)!!
        install.loseGatedKey()

        val run = install.Run()
        run.unlock()
        run.kv.putString(a, "withdrawn")

        val stored = install.host.getString(a)!!
        assertTrue(stored.startsWith(EncryptedKeyValueStore.PREFIX), "sealed, never in the clear")
        assertNotEquals("withdrawn", stored)
        assertEquals("withdrawn", run.kv.getString(a))
        assertEquals(sealedB, install.host.getString(b), "a value not written again is left as it was")

        // Under the gated key, not the device key: a cold start reads it only once the person is present.
        run.lock.lock()
        val next = install.Run()
        assertNull(next.kv.getString(a), "locked, it reads as absent")
        next.unlock()
        assertEquals("withdrawn", next.kv.getString(a))
    }

    // What the app tells the person is built on this: the values that open under no key, found only when the person is present.
    // @verifies REQ-PRES-09#d
    @Test fun the_values_that_open_under_no_key_are_named_once_unlocked_and_none_on_an_install_that_kept_its_key() {
        val kept = installWithValues().Run()
        kept.unlock()
        assertEquals(emptySet(), kept.storage.unopenableHealthData(), "a key that was not lost: nothing to tell")

        val install = installWithValues()
        install.loseGatedKey()
        val run = install.Run()
        assertEquals(emptySet(), run.storage.unopenableHealthData(), "locked: nothing is known")
        run.unlock()
        assertEquals(setOf(a, b), run.storage.unopenableHealthData())
        run.kv.putString(a, "withdrawn") // restored
        assertEquals(setOf(b), run.storage.unopenableHealthData())
    }
}
