package life.neurone.shared

import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.shared.eeg.ContactSettings
import life.neurone.shared.eeg.EegAsk
import life.neurone.shared.eeg.EegBench
import life.neurone.shared.eeg.EegContact
import life.neurone.shared.eeg.EegKitKeys
import life.neurone.shared.eeg.EegLabel
import life.neurone.shared.eeg.EegLiveModel
import life.neurone.shared.eeg.EegLiveModel.Step
import life.neurone.shared.eeg.EegProblem
import java.io.ByteArrayOutputStream
import java.io.PrintStream
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The EEG kit's pairing, session and live picture, against a pretend kit that speaks the real channel (`REQ-SW03-89` to `REQ-SW03-91`). */
class EegLiveModelTest {
    /** A kit that says it is real, because these tests are about when LIVE may be said. */
    private val kit = PretendEegKit(simulated = false)
    private val raw = InMemoryKeyValueStore()
    private val sealing = EncryptedKeyValueStore(raw, InMemorySecretKeyStore(), setOf(EegKitKeys.KEY))
    private var keys = EegKitKeys(sealing, sealing)
    private var consent = true
    private var person = true

    /** Each is stopped at the end: the core holds a few sessions for the whole process. */
    private val models = mutableListOf<EegLiveModel>()

    private fun model(contact: ContactSettings? = null) = EegLiveModel(kit, keys, { consent }, { person }, { kit.now }, contact).also { models += it }

    private fun EegLiveModel.paired() = apply {
        kit.pressPairing()
        pair(PretendEegKit.CODE)
        kit.deliver()
        assertTrue(paired.value, "paired: ${problem.value} ${kit.refused}")
    }

    private fun EegLiveModel.running() = apply {
        start()
        kit.deliver()
        assertEquals(Step.RUNNING, step.value, "${problem.value} ${kit.refused}")
    }

    @AfterTest
    fun done() {
        models.forEach { it.stop() }
        kit.close()
    }

    // @verifies REQ-SW03-90#a
    @Test
    fun the_printed_code_pairs_and_the_sealed_signal_is_shown_live() {
        val model = model().paired()
        assertEquals(Step.IDLE, model.step.value)
        model.running()
        kit.signal(2.0)
        val frame = model.frame()
        assertEquals(EegLabel.LIVE, frame.label)
        assertEquals(listOf("Fp1", "Fp2", "F3", "F4", "C3", "C4", "P3", "P4", "Oz"), frame.channels)
        assertEquals("FCz", frame.reference)
        assertEquals(1000, frame.edge)
        val trace = assertNotNull(frame.trace)
        for (c in 0..8) assertTrue((500L..999L).all { !trace.at(c, it).isNaN() }, "channel $c")
        assertEquals(0, frame.lost)
    }

    // @verifies REQ-SW03-90#a
    @Test
    fun a_wrong_code_a_closed_window_and_no_code_each_say_so_and_pair_nothing() {
        val model = model()
        model.pair("1234")
        assertEquals(EegProblem.BAD_CODE, model.problem.value)
        assertTrue(kit.sent.isEmpty(), "a code that is no code sends nothing")

        kit.pressPairing()
        model.pair("3141 5927")
        kit.deliver()
        assertEquals(EegProblem.WRONG_CODE, model.problem.value)
        assertEquals(Step.IDLE, model.step.value)
        model.refresh()
        assertFalse(model.paired.value)
        model.start()
        assertEquals(EegProblem.NOT_PAIRED, model.problem.value)
    }

    // @verifies REQ-SW03-90#b
    @Test
    fun only_a_sealed_message_of_the_session_changes_the_picture() {
        val model = model().paired().running()
        kit.signal(1.0)
        val edge = model.frame().trace!!.end
        kit.command('s', byteArrayOf(1, 0, 7))
        val sealed = kit.waiting.removeFirst()
        kit.now += 900
        // The same readings changed on the way, an EEG message with no seal, and noise.
        kit.inject(sealed.copyOf().also { it[it.lastIndex] = (it.last() + 1).toByte() })
        kit.inject(byteArrayOf(1, 1) + ByteArray(200))
        kit.inject(ByteArray(3))
        assertEquals(edge, model.frame().trace!!.end)
        kit.now += 100
        assertEquals(EegLabel.NO_SIGNAL, model.frame().label, "a message that does not open does not keep it live")
        kit.inject(sealed)
        assertEquals(edge + 7, model.frame().trace!!.end)
        assertEquals(EegLabel.LIVE, model.frame().label)
        kit.inject(sealed)
        assertEquals(edge + 7, model.frame().trace!!.end, "a message sent twice is shown once")
    }

    // @verifies REQ-SW03-90#b
    @Test
    fun a_link_too_small_for_a_sealed_message_is_refused_and_nothing_is_sent() {
        kit.writeLength = 20
        val model = model()
        model.pair(PretendEegKit.CODE)
        assertEquals(EegProblem.LINK_TOO_SMALL, model.problem.value)
        assertTrue(kit.sent.isEmpty())
        assertEquals(Step.IDLE, model.step.value)
    }

    // @verifies REQ-SW03-89#a
    @Test
    fun live_is_said_only_of_electrodes_and_only_for_a_second_after_the_last() {
        val model = model().paired()
        assertEquals(EegLabel.NO_SIGNAL, model.frame().label, "paired is not live")
        model.running()
        assertEquals(EegLabel.NO_SIGNAL, model.frame().label, "a session with no signal is not live")
        kit.signal(1.0, PretendEegKit.TEST_SIGNAL)
        assertEquals(EegLabel.TEST_SIGNAL, model.frame().label)
        kit.signal(1.2, PretendEegKit.CONTACT_CHECK)
        assertEquals(EegLabel.CONTACT_CHECK, model.frame().label)
        kit.signal(0.5)
        val live = model.frame()
        assertEquals(EegLabel.LIVE, live.label)
        assertTrue(live.trace!!.at(0, live.edge - 251).isNaN(), "nothing of the contact check is in a picture called live")
        kit.now += 999
        assertEquals(EegLabel.LIVE, model.frame().label)
        kit.now += 1
        assertEquals(EegLabel.NO_SIGNAL, model.frame().label)
        kit.signal(0.1)
        assertEquals(EegLabel.LIVE, model.frame().label)
        kit.command('e')
        kit.deliver()
        assertEquals(EegLabel.NO_SIGNAL, model.frame().label, "the kit ended the session")
    }

    // @verifies REQ-SW03-89#b
    @Test
    fun a_simulated_source_is_called_simulated_in_every_frame_and_never_live() {
        kit.simulated = true
        val model = model()
        assertEquals(EegLabel.SIMULATED, model.frame().label)
        model.paired().running()
        for (source in 1..3) {
            kit.signal(0.5, source)
            assertEquals(EegLabel.SIMULATED, model.frame().label)
        }
        model.blank(true)
        assertEquals(EegLabel.SIMULATED, model.frame().label)
        kit.now += 5_000
        assertEquals(EegLabel.SIMULATED, model.frame().label)
        assertFalse(model.frame().arriving)
    }

    // @verifies REQ-SW03-89#c
    @Test
    fun lost_messages_are_counted_and_leave_a_hole() {
        val model = model().paired().running()
        kit.signal(1.0)
        kit.lose(70)
        kit.signal(1.0)
        val frame = model.frame()
        assertEquals(70, frame.lost)
        val trace = frame.trace!!
        assertTrue((500L until 570L).all { trace.isGap(it) && trace.at(4, it).isNaN() })
        assertFalse(trace.isGap(499) || trace.isGap(570))
        assertEquals(1070, trace.end, "the samples after the gap keep their own time")
        // Silence is a gap that grows with the clock.
        kit.now += 600
        val quiet = model.frame()
        assertEquals(1370, quiet.edge)
        assertTrue(quiet.trace!!.isGap(1369))
    }

    // @verifies REQ-SW03-89#d
    @Test
    fun contact_is_judged_one_electrode_at_a_time_and_one_that_is_off_has_no_line() {
        kit.resistance(3, 60)
        kit.resistance(5, 300)
        kit.resistance(8, 28_000)
        kit.resistance(PretendEegKit.BIAS, 150)
        val model = model().paired().running()
        kit.signal(0.2)
        assertTrue(model.frame().contacts.all { it == EegContact.NOT_CHECKED })
        kit.command('t')
        kit.deliver(5)
        val underWay = model.frame()
        assertEquals(EegContact.GOOD_ENOUGH, underWay.contacts[0])
        assertEquals(EegContact.CHECKING, underWay.contacts[1], "the one the kit named")
        assertTrue(underWay.contacts.drop(2).all { it == EegContact.NOT_CHECKED })
        kit.deliver()
        val expected = List(9) { if (it == 3) EegContact.USABLE else if (it == 5) EegContact.POOR else if (it == 8) EegContact.OFF else EegContact.GOOD_ENOUGH }
        assertEquals(expected, model.frame().contacts)
        val kohms = model.frame().kohms
        assertTrue(kohms[3]!! in 60..100 && kohms[5]!! >= 300 && kohms[0]!! in 2..40 && model.frame().biasKohm!! >= 150, "each word has the number it rests on: $kohms")
        assertNull(kohms[8])
        assertEquals(EegContact.GOOD_ENOUGH to EegContact.POOR, model.frame().let { it.referenceContact to it.biasContact })
        kit.signal(1.0)
        val frame = model.frame()
        assertEquals(expected, frame.contacts, "the words stay with the signal that follows")
        assertTrue(frame.trace!!.at(8, frame.edge - 1).isNaN() && !frame.trace!!.isGap(frame.edge - 1))
        assertFalse(frame.trace!!.at(7, frame.edge - 1).isNaN())
        // An electrode that comes off later is off, whatever the check said.
        kit.takeOff(0)
        kit.signal(1.0)
        assertEquals(EegContact.OFF, model.frame().contacts[0])
        assertTrue(model.frame().trace!!.at(0, model.frame().edge - 1).isNaN())
    }

    // @verifies REQ-SW03-89#d
    @Test
    fun where_the_words_change_is_a_setting() {
        kit.resistance(4, 30)
        val model = model(ContactSettings(goodEnoughKohm = 10.0, usableKohm = 50.0)).paired().running()
        kit.checkContact()
        assertEquals(List(9) { if (it == 4) EegContact.USABLE else EegContact.GOOD_ENOUGH }, model.frame().contacts)
    }

    /** The bench's 30 kilohm resistor, and an electrode of the same resistance and more that is partly a capacitor. */
    // @verifies REQ-SW03-89#d
    @Test
    fun a_resistor_is_judged_as_a_resistor_and_a_capacitor_by_its_whole_size() {
        kit.resistance(2, 30)
        kit.resistance(3, 150)
        kit.capacitor(3, 300)
        val model = model().paired().running()
        kit.checkContact()
        val frame = model.frame()
        assertEquals(EegContact.GOOD_ENOUGH to 38, frame.contacts[2] to frame.kohms[2])
        // 150 kilohms beside 300 nanofarads at 7.8125 Hz is 62 kilohms, of which the resistance in step is 25.
        assertEquals(EegContact.USABLE to 70, frame.contacts[3] to frame.kohms[3])
    }

    // @verifies REQ-SW03-89#d
    @Test
    fun a_kit_with_no_zeros_has_contacts_not_checked_and_says_why() {
        kit.forgetZeros()
        val model = model().paired().running()
        kit.checkContact()
        kit.signal(0.5)
        assertTrue(model.frame().contacts.all { it == EegContact.NOT_CHECKED } && model.frame().noZeros)
    }

    // @verifies REQ-SW03-89#h
    @Test
    fun the_kit_does_what_it_is_asked_and_the_label_follows_what_it_sends() {
        kit.simulated = false
        val model = model()
        model.ask(EegAsk.TEST_SIGNAL)
        assertTrue(kit.sent.isEmpty(), "nothing without a session")
        model.paired().running()
        model.ask(EegAsk.TEST_SIGNAL)
        kit.signal(0.5, PretendEegKit.ASKED)
        assertEquals(EegLabel.TEST_SIGNAL, model.frame().label)
        model.ask(EegAsk.ELECTRODES)
        kit.signal(0.5, PretendEegKit.ASKED)
        assertEquals(EegLabel.LIVE, model.frame().label)
        model.ask(EegAsk.CHECK_CONTACT)
        kit.deliver()
        assertTrue(model.frame().contacts.all { it == EegContact.GOOD_ENOUGH })
        assertEquals(listOf("TestSignal", "Electrodes", "CheckContact"), kit.asked)
        assertTrue(kit.sent.takeLast(3).none { it.size < 28 }, "each is a sealed message")
        consent = false
        model.ask(EegAsk.ELECTRODES)
        assertEquals(3, kit.asked.size)
        assertEquals(EegProblem.CONSENT_WITHDRAWN, model.problem.value)
    }

    // @verifies REQ-SW03-89#h
    @Test
    fun the_zeros_are_saved_only_when_asked_and_said_only_when_the_kit_has_done_it() {
        kit.forgetZeros()
        val model = model().paired()
        model.start(EegBench.ZEROS)
        assertTrue(kit.asked.isEmpty())
        kit.deliver(3)
        assertEquals(listOf("StoreZeros"), kit.asked, "at once, with the session")
        assertNull(model.benchDone.value)
        assertFalse(model.viewing.value, "no picture of a bench run")
        kit.deliver()
        assertEquals(EegBench.ZEROS, model.benchDone.value)
        assertEquals(Step.IDLE, model.step.value)
        model.running()
        kit.checkContact()
        assertTrue(model.frame().contacts.all { it == EegContact.GOOD_ENOUGH })
        assertEquals(1, kit.asked.size, "once")

        kit.resistance(2, 90)
        model.start(EegBench.ZEROS)
        kit.deliver()
        assertEquals(EegProblem.KIT_ZERO, model.problem.value, "a net on a head is no zero")
        assertNull(model.benchDone.value)
    }

    // @verifies REQ-SW03-89#h
    @Test
    fun a_low_battery_and_the_reason_for_a_stop_are_said() {
        val model = model().paired().running()
        kit.signal(0.5)
        assertFalse(model.frame().batteryLow)
        kit.batteryLow()
        assertTrue(model.frame().batteryLow)
        val reasons = listOf(
            null, EegProblem.KIT_BATTERY, EegProblem.KIT_SELF_CHECK, EegProblem.KIT_SIGNAL, EegProblem.KIT_SIGNAL, EegProblem.KIT_SIGNAL, EegProblem.KIT_SELF_CHECK,
            EegProblem.KIT_CURRENT, EegProblem.KIT_RESISTOR, EegProblem.KIT_ZERO, EegProblem.LINK_TOO_SMALL, EegProblem.KIT_NET_OUT,
            EegProblem.KIT_NO_ZEROS,
        )
        reasons.forEachIndexed { i, why ->
            if (model.netHeld.value) model.start(EegBench.RETEST).also { kit.deliver() }
            if (i > 0) model.start().also { kit.deliver() }
            kit.stops(i + 1)
            assertEquals(why, model.problem.value, "reason ${i + 1}")
            assertEquals(Step.IDLE, model.step.value)
            assertFalse(model.frame().batteryLow)
        }
    }

    // @verifies REQ-SW03-89#i
    @Test
    fun after_a_shorted_resistor_there_is_no_live_view_until_the_net_has_passed_on_the_bench() {
        val model = model().paired().running()
        kit.stops(RESISTOR_SHORT)
        assertTrue(model.netHeld.value)
        // Neither another try, nor the link coming back, nor pairing again, nor closing the app opens it.
        fun refused(m: EegLiveModel) {
            val sent = kit.sent.size
            m.start()
            assertEquals(EegProblem.KIT_RESISTOR, m.problem.value)
            assertEquals(Step.IDLE, m.step.value)
            assertEquals(sent, kit.sent.size, "nothing is sent")
        }
        refused(model)
        model.forgetKit()
        refused(model.paired())
        model.stop()
        val again = model().paired()
        assertTrue(again.netHeld.value)
        refused(again)

        // A bench check that finds one electrode not good enough does not clear it, nor one that the link cuts off.
        kit.resistance(4, 60)
        again.start(EegBench.RETEST)
        assertFalse(again.viewing.value)
        again.startRecording()
        assertNull(again.recording.value)
        kit.deliver()
        assertEquals("Recheck", kit.asked.last())
        assertEquals(EegProblem.NET_NOT_PASSED, again.problem.value)
        refused(again)
        // Nor the kit's word alone, when this app has not seen every electrode.
        kit.resistance(4, 5)
        again.start(EegBench.RETEST)
        kit.deliver(5)
        kit.waiting.removeFirst()
        kit.waiting.removeFirst()
        kit.deliver()
        assertEquals(EegProblem.NET_NOT_PASSED, again.problem.value)
        refused(again)
        again.start(EegBench.RETEST)
        kit.deliver(5)
        kit.link(up = false)
        kit.link(up = true)
        refused(again)
        // Without zeros the kit cannot judge, and says so.
        kit.forgetZeros()
        again.start(EegBench.RETEST)
        kit.deliver()
        assertEquals(EegProblem.KIT_NO_ZEROS, again.problem.value)
        again.start(EegBench.ZEROS)
        kit.deliver()
        assertEquals(EegBench.ZEROS, again.benchDone.value)
        refused(again)

        again.start(EegBench.RETEST)
        kit.deliver()
        assertEquals(EegBench.RETEST, again.benchDone.value, "${again.problem.value}")
        assertFalse(again.netHeld.value)
        again.running()
        assertFalse(model().also { it.refresh() }.netHeld.value)
    }

    // @verifies REQ-SW03-89#g
    @Test
    fun the_picture_is_1_to_30_hz_at_first_and_names_the_band_it_uses() {
        val model = model().paired().running()
        kit.signal(1.0)
        assertEquals(listOf<Any?>(1.0, 30.0, 60), model.frame().filters!!.let { listOf(it.driftHz, it.topHz, it.mainsHz) })
        model.showingBand.value = false
        kit.signal(0.2)
        assertEquals(30.0, model.frame().filters!!.topHz, "the band of this picture, until the next session")
        model.running()
        kit.signal(1.0)
        assertEquals(listOf<Any?>(0.5, null, 60), model.frame().filters!!.let { listOf(it.driftHz, it.topHz, it.mainsHz) })
    }

    // @verifies REQ-SW03-91#a
    @Test
    fun without_the_consent_nothing_is_sent_and_with_it_withdrawn_the_view_stops_and_is_wiped() {
        consent = false
        val model = model()
        model.pair(PretendEegKit.CODE)
        assertEquals(EegProblem.NO_CONSENT, model.problem.value)
        model.start()
        assertEquals(EegProblem.NO_CONSENT, model.problem.value)
        assertTrue(kit.sent.isEmpty())

        consent = true
        model.paired().running()
        kit.signal(1.0)
        val trace = model.frame().trace!!
        consent = false
        model.consentWithdrawn()
        assertEquals(Step.IDLE, model.step.value)
        assertEquals(EegProblem.CONSENT_WITHDRAWN, model.problem.value)
        assertFalse(model.viewing.value)
        assertNull(model.frame().trace)
        assertTrue(trace.at(4, 400).isNaN(), "the samples are wiped, not only let go")
        assertEquals("Ended", kit.refused.last(), "the kit is told")
    }

    // @verifies REQ-SW03-91#a
    @Test
    fun a_withdrawal_nobody_announced_stops_the_view_at_the_next_message() {
        val model = model().paired().running()
        kit.signal(0.5)
        consent = false
        kit.signal(0.1)
        assertEquals(Step.IDLE, model.step.value)
        assertNull(model.frame().trace)
        consent = true
        person = false
        model.start()
        assertEquals(Step.IDLE, model.step.value, "nor with no person's profile open")
    }

    // @verifies REQ-SW03-91#b
    @Test
    fun a_hidden_signal_is_not_kept() {
        val model = model().paired().running()
        kit.signal(1.0)
        model.blank(true)
        kit.signal(1.0)
        assertNull(model.frame().trace)
        assertTrue(model.frame().blanked)
        assertTrue(model.frame().contacts.isEmpty())
        model.blank(false)
        assertNull(model.frame().trace, "showing it again does not bring back what passed")
        kit.signal(0.5)
        assertTrue(model.frame().trace!!.at(4, 999).isNaN())
        assertFalse(model.frame().trace!!.at(4, 1249).isNaN())
    }

    // @verifies REQ-SW03-89#a
    @Test
    fun a_dropped_link_is_not_live_and_its_return_starts_a_new_session() {
        val model = model().paired().running()
        kit.signal(1.0)
        kit.link(up = false)
        assertEquals(EegLabel.NO_SIGNAL, model.frame().label)
        assertTrue(model.viewing.value)
        kit.link(up = true)
        kit.deliver()
        kit.signal(0.5)
        assertEquals(EegLabel.LIVE, model.frame().label)
        model.stop()
        kit.link(up = false)
        kit.link(up = true)
        kit.deliver()
        assertEquals(Step.IDLE, model.step.value, "a stopped view stays stopped")
    }

    // @verifies REQ-SW03-89#a
    @Test
    fun a_lost_description_starts_a_new_session_and_no_line_is_drawn_meanwhile() {
        val model = model().paired()
        model.start()
        // The kit's answer, then its description, which is lost.
        kit.inject(kit.waiting.removeFirst())
        kit.waiting.clear()
        kit.signal(1.0)
        assertNull(model.frame().trace)
        assertEquals(EegLabel.NO_SIGNAL, model.frame().label)
        kit.signal(3.0)
        assertEquals(EegLabel.LIVE, model.frame().label)
    }

    // @verifies REQ-SW03-90#c
    @Test
    fun the_kits_key_is_kept_wrapped_and_opens_a_session_in_a_later_run() {
        model().paired()
        val stored = assertNotNull(raw.getString(EegKitKeys.KEY))
        val mine = assertNotNull(keys.load())
        val hex = mine.secret.joinToString("") { "%02x".format(it) }
        assertFalse(hex in stored, "not in the store")
        assertFalse(hex in sealing.getString(EegKitKeys.KEY)!!, "nor in the value the store opens")
        keys = EegKitKeys(sealing, sealing)
        assertContentEquals(mine.secret, keys.load()!!.secret)
        model().running()

        var open = false
        val locked = EegKitKeys(sealing, sealing) { open }
        assertNull(locked.load(), "not read while the person's data is locked")
        assertFalse(locked.save(ByteArray(32), "00"))
        open = true
        assertContentEquals(mine.secret, locked.load()!!.secret, "nor replaced")
        keys.forget()
        assertNull(raw.getString(EegKitKeys.KEY))
    }

    // @verifies REQ-SW03-90#c
    @Test
    fun with_no_sealed_storage_the_key_is_held_in_memory_and_written_nowhere() {
        keys = EegKitKeys(raw, null)
        model().paired().running()
        assertNull(raw.getString(EegKitKeys.KEY))
        assertFalse(EegKitKeys(raw, null).paired)
    }

    // @verifies REQ-SW03-91#c
    @Test
    fun nothing_is_printed_by_a_session_or_by_what_it_refuses() {
        val printed = ByteArrayOutputStream()
        val (out, err) = System.out to System.err
        try {
            System.setOut(PrintStream(printed)); System.setErr(PrintStream(printed))
            model().paired().running()
            kit.signal(1.0)
            kit.inject(ByteArray(40))
        } finally {
            System.setOut(out); System.setErr(err)
        }
        assertEquals("", printed.toString())
        assertEquals("Kit(<redacted>)", keys.load().toString())
    }

    private companion object {
        /** `Stop::ResistorShort` in `kit_message.rs`. */
        const val RESISTOR_SHORT = 9
    }
}
