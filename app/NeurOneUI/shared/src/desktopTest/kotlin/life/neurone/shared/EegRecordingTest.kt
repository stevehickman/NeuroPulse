package life.neurone.shared

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.runBlocking
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.InMemorySecretKeyStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.SecretKeyStore
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleKeyMethod
import life.neurone.core.data.SystemRandomSource
import life.neurone.core.migration.ObjectStore
import life.neurone.core.migration.ObjectStoreRoute
import life.neurone.core.protocol.NPIndividualProfile
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.eeg.EegKitKeys
import life.neurone.shared.eeg.EegLabel
import life.neurone.shared.eeg.EegLiveModel
import life.neurone.shared.eeg.EegPlayback
import life.neurone.shared.eeg.EegProblem
import life.neurone.shared.eeg.EegRecordings
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.migration.WaveformBackup
import life.neurone.shared.migration.WaveformBackupResult
import life.neurone.shared.session.RecordingKey
import life.neurone.shared.session.SealedUhdrFolder
import life.neurone.shared.session.UhdrFolder
import life.neurone.shared.session.allRecordingFiles
import life.neurone.shared.session.deleteRecordings
import kotlin.test.AfterTest
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** The wearer's recordings of the EEG kit, from the kit's sealed messages to the sealed file and back (`REQ-SW03-92`, `REQ-SW03-93`). */
class EegRecordingTest {
    private val kit = PretendEegKit()

    /** The host's folder: what is on the disk, with no seal of its own. */
    class Host : UhdrFolder {
        override val store: ObjectStore = MemoryObjectStore()
        override fun protect(name: String) {}
    }

    /** A keystore that can go out of reach, as a locked phone's does. */
    private class Keystore : SecretKeyStore {
        private val inner = InMemorySecretKeyStore()
        var locked = false
        private fun <T> asked(f: () -> T): T = if (locked) throw SecretKeyUnavailableException("locked") else f()
        override fun load(): ByteArray? = asked(inner::load)
        override fun store(key: ByteArray) = asked { inner.store(key) }
        override fun destroy() = inner.destroy()
    }

    private val host = Host()
    private val keystore = Keystore()
    private val raw = InMemoryKeyValueStore()
    private val sealing = EncryptedKeyValueStore(raw, keystore, setOf(RecordingKey.KEY, EegKitKeys.KEY))
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Unconfined)
    private var consent = true
    private var person: String? = "ann"
    private val folder = SealedUhdrFolder(host, RecordingKey(sealing, sealing))
    private val recordings = recordingsOver(folder)
    private val stops = mutableListOf<() -> Unit>()

    private fun recordingsOver(folder: SealedUhdrFolder?) = EegRecordings(folder, sealing, { person }, scope)

    private fun model(into: EegRecordings? = recordings) =
        EegLiveModel(kit, EegKitKeys(InMemoryKeyValueStore(), null), { consent }, { person != null }, { kit.now }, recordings = into, scope = scope, today = { 20_815 })
            .also { m -> stops += m::stop }

    private fun EegLiveModel.running() = apply {
        kit.pressPairing()
        pair(PretendEegKit.CODE)
        kit.deliver()
        start()
        kit.deliver()
        kit.signal(0.5)
        assertEquals(EegLiveModel.Step.RUNNING, step.value, "${problem.value} ${kit.refused}")
    }

    private fun EegLiveModel.recording() = apply {
        startRecording()
        until("recording") { recording.value != null }
    }

    /** The sealing runs on another thread. */
    private fun until(what: String, done: suspend () -> Boolean) = runBlocking {
        repeat(400) { if (done()) return@runBlocking else Thread.sleep(10) }
        error("never: $what")
    }

    private fun files(): List<String> = runBlocking { host.store.list("") }

    @AfterTest
    fun done() {
        stops.forEach { it() }
        kit.close()
    }

    // @verifies REQ-SW03-92#a
    // @verifies REQ-SW03-92#b
    @Test
    fun only_the_persons_act_records_and_what_is_on_the_disk_is_sealed_as_it_comes() {
        val model = model().running()
        kit.signal(1.0)
        assertTrue(files().isEmpty(), "watching keeps nothing")
        assertNull(model.frame().recording)
        model.recording()
        assertEquals(0, model.frame().recording)
        kit.signal(31.0)
        assertEquals(31, model.frame().recording, "the mark is in the frame")
        until("the first part is sealed while the recording goes on") { files().size == 1 }
        model.blank(true)
        kit.signal(2.0)
        assertEquals(33, model.frame().recording, "hiding the picture does not hide the mark")
        model.stopRecording()
        assertNull(model.frame().recording)
        until("the last part") { files().size == 2 }
        assertEquals(listOf("eegkit_ann_1_0.nekr.npa", "eegkit_ann_1_1.nekr.npa"), files().sorted())
        runBlocking {
            for (name in files()) {
                val onDisk = host.store.get(name)!!
                assertEquals("NPAR", onDisk.copyOf(4).decodeToString())
                assertFalse("NEKR" in onDisk.decodeToString(), "no plain part")
            }
            val one = recordings.list().single()
            val found = assertNotNull(one.found)
            assertEquals(listOf<Any>(20_815, EegLabel.SIMULATED, true), listOf(found.day, found.from, found.complete))
            assertEquals(32, found.seconds)
            // Another run opens it from the disk and the key's own record; a part under another's name does not open.
            person = "bo"
            assertTrue(recordings.list().isEmpty(), "another person sees none of it")
            host.store.put("eegkit_bo_1_0.nekr.npa", host.store.get("eegkit_ann_1_0.nekr.npa")!!)
            assertNull(recordings.list().single().found, "and it does not open as theirs")
        }
    }

    // @verifies REQ-SW03-92#b
    @Test
    fun a_run_that_cannot_seal_records_nothing_at_all() {
        for (into in listOf(null, recordingsOver(null), recordingsOver(SealedUhdrFolder(host, null, plainAllowed = true)), recordingsOver(SealedUhdrFolder(host, null)))) {
            assertFalse(into?.possible == true)
            val model = model(into).running()
            model.startRecording()
            assertEquals(EegProblem.RECORDING_NOT_SEALED, model.recordingNotice.value)
            kit.signal(1.0)
            assertNull(model.frame().recording)
            model.stop()
        }
        // The key is made only when the data key can seal it.
        keystore.locked = true
        val model = model().running()
        model.startRecording()
        until("refused") { model.recordingNotice.value == EegProblem.RECORDING_NOT_SEALED }
        assertNull(model.frame().recording)
        assertTrue(files().isEmpty())
        // The folder itself refuses, whoever asks.
        runBlocking { assertTrue(runCatching { SealedUhdrFolder(host, null, plainAllowed = true).putSealed("eegkit_ann_1_0.nekr", ByteArray(9)) }.isFailure) }
        assertTrue(files().isEmpty())
    }

    // @verifies REQ-SW03-92#c
    @Test
    fun withdrawing_the_consent_ends_the_recording_and_deletes_nothing() {
        consent = false
        val model = model()
        model.startRecording()
        assertNull(model.recording.value)
        consent = true
        model.running().recording()
        kit.signal(3.0)
        consent = false
        model.consentWithdrawn()
        assertNull(model.recording.value)
        until("what was recorded is kept") { files().size == 1 }
        kit.signal(1.0)
        runBlocking { assertEquals(listOf(2L, true), recordings.list().single().found!!.let { listOf(it.seconds, it.complete) }) }
        model.startRecording()
        assertNull(model.recording.value)
    }

    // @verifies REQ-SW03-92#c
    // @verifies REQ-SW03-92#d
    @Test
    fun a_lock_or_a_crash_leaves_sealed_parts_and_never_a_plain_one() {
        val model = model().running().recording()
        kit.signal(31.0)
        until("a part") { files().size == 1 }
        // The app locks: the key is gone, and what was not yet sealed goes with it.
        keystore.locked = true
        sealing.forgetKey()
        model.stop()
        until("said") { model.recordingNotice.value == EegProblem.RECORDING_NOT_SAVED }
        assertEquals(listOf("eegkit_ann_1_0.nekr.npa"), files())
        keystore.locked = false
        runBlocking {
            val left = recordings.list().single()
            assertEquals(false, left.found!!.complete, "a recording whose end is missing says so")
            assertNotNull(recordings.export(left))
        }
    }

    // @verifies REQ-SW03-92#c
    @Test
    fun a_lost_link_another_signal_and_the_kits_end_each_end_the_recording() {
        val model = model().running().recording()
        kit.signal(1.0)
        kit.link(up = false)
        assertEquals(EegProblem.RECORDING_LINK_LOST, model.recordingNotice.value)
        kit.link(up = true)
        kit.deliver()
        kit.signal(0.5)
        assertNull(model.recording.value, "a new session does not begin a recording by itself")
        until("the first") { files().size == 1 }

        model.recording()
        kit.signal(1.0)
        kit.signal(0.2, PretendEegKit.CONTACT_CHECK)
        assertEquals(EegProblem.RECORDING_SOURCE_CHANGED, model.recordingNotice.value)
        until("the second") { files().size == 2 }

        kit.signal(0.5)
        model.recording()
        kit.signal(1.0)
        kit.command('e')
        kit.deliver()
        assertNull(model.recording.value)
        until("the third") { files().size == 3 }
        runBlocking { assertTrue(recordings.list().all { it.found!!.complete }) }
    }

    // @verifies REQ-SW03-92#e
    // @verifies REQ-SW03-92#f
    @Test
    fun a_recording_is_deleted_by_its_wearer_and_is_in_no_backup() = runBlocking {
        val model = model().running()
        for (n in 1..2) {
            model.recording()
            kit.signal(1.0)
            model.stopRecording()
            until("recording $n") { files().size == n }
        }
        folder.store.put("session_4.edf", ByteArray(300))
        val place = MigrationPlace("test", MemoryObjectStore(), ObjectStoreRoute("test", atomicClaim = false))
        val made = WaveformBackup(folder).backUp(place, BundleKeyMethod.RECOVERY_CODE, BundleKeyDerivation.newRecoveryCode(SystemRandomSource).secret)
        assertIs<WaveformBackupResult.Done>(made)
        assertEquals(1, made.written, "the helmet's recording alone")

        assertTrue(recordings.delete(recordings.list().first()))
        assertEquals(listOf(1), recordings.list().map { it.number })
        assertEquals(2, folder.allRecordingFiles().size)
        assertEquals(0, folder.deleteRecordings(), "deleting every recording on this device reaches the kit's")
        assertTrue(files().isEmpty())
    }

    // @verifies REQ-SW03-92#e
    @Test
    fun a_removed_profile_takes_its_recordings_with_it_and_a_stop_in_between_is_finished_later() = runBlocking {
        host.store.put("eegkit_bo_1_0.nekr.npa", ByteArray(3))
        val model = model().running().recording()
        kit.signal(1.0)
        // The profile goes while a recording runs: nothing of it is written afterwards.
        recordings.eraseFor("ann")
        model.stop()
        until("erased") { raw.getString(EegRecordings.ERASING) == null }
        Thread.sleep(100)
        assertEquals(listOf("eegkit_bo_1_0.nekr.npa"), files(), "another person's stay")

        // The app stopped right after the profile was removed: the next start finishes it.
        sealing.putString(EegRecordings.ERASING, "bo")
        recordingsOver(folder).finishErasing()
        assertTrue(files().isEmpty())
        assertNull(sealing.getString(EegRecordings.ERASING))
    }

    // @verifies REQ-SW03-92#e
    @Test
    fun after_a_clear_begins_nothing_more_is_written() = runBlocking {
        val model = model().running().recording()
        kit.signal(1.0)
        recordings.halt()
        model.stop()
        until("refused") { model.recordingNotice.value == EegProblem.RECORDING_NOT_SAVED }
        assertTrue(files().isEmpty())
        assertNull(recordings.begin())
    }

    // @verifies REQ-SW03-92#c
    // @verifies REQ-SW03-92#e
    @Test
    fun the_app_ends_a_recording_when_another_person_opens_and_erases_it_with_the_profile() = runBlocking {
        val disk = Host()
        val app = AppServices(
            platform = object : PlatformServices {
                override val keyValueStore: KeyValueStore = InMemoryKeyValueStore()
                override val secretKeyStore = InMemorySecretKeyStore()
                override val uhdrFolder = disk
                override val bleCentral = KitCentral(kit)
                override val protocolSigner = Ed25519ProtocolSigner()
                override val analyticsBackend = NoOpAnalyticsBackend()
                @androidx.compose.runtime.Composable
                override fun rememberBleConnectAction(): () -> Unit = {}
            },
            scope = scope, nowMs = { kit.now },
        )
        (app.platform.bleCentral as KitCentral).app.onDeviceFound("kit")
        val ann = app.openProfile.id!!
        val bo = NPIndividualProfile(name = "Bo").also { app.limitsStore.saveProfile(it) }.id
        app.setEegConsent(true)
        val live = app.eegLive.also { stops += it::stop }
        live.running().recording()
        kit.signal(1.0)
        app.limitsStore.setActiveProfile(bo)
        assertEquals(EegLiveModel.Step.IDLE, live.step.value)
        assertNull(live.recording.value)
        until("kept for the one who made it") { disk.store.list("eegkit_${ann}_1_0").size == 1 }
        assertTrue(app.eegRecordings.list().isEmpty())
        app.limitsStore.setActiveProfile(ann)
        assertEquals(1, app.eegRecordings.list().size)
        assertTrue(app.removeProfile(ann))
        until("erased with the profile") { disk.store.list("").isEmpty() }
    }

    // @verifies REQ-SW03-92#g
    @Test
    fun an_exported_copy_is_edf_with_the_source_and_no_name() = runBlocking {
        val model = model().running().recording()
        kit.signal(3.0)
        model.stopRecording()
        until("kept") { files().size == 1 }
        val file = assertNotNull(recordings.export(recordings.list().single()))
        val header = file.copyOf(256 * 11).decodeToString()
        assertEquals("0       X X X NeurOne_User", header.take(88).trimEnd())
        assertTrue("NeurOne_EEG_kit_Simulated_signal_no_person".replace("kit_", "kit ") in header, header.take(256))
        assertEquals("EDF+C", header.substring(192, 197))
        assertFalse("ann" in header)
        assertEquals(1, files().size, "the copy is handed over and not written anywhere")
        val one = recordings.list().single()
        person = null
        assertNull(recordings.export(one), "nor made with nobody present")
    }

    // @verifies REQ-SW03-93#a
    // @verifies REQ-SW03-93#b
    @Test
    fun a_recording_played_is_called_recorded_in_every_frame_and_is_the_signal_that_was_shown() {
        for (simulated in listOf(true, false)) {
            kit.simulated = simulated
            val model = model().running()
            model.recording()
            kit.signal(2.0)
            kit.lose(70)
            kit.signal(1.0)
            val live = model.frame()
            val shown = live.trace!!.let { t -> List(200) { t.at(4, live.edge - 200 + it) } }
            model.stopRecording()
            until("kept") { recordings.list().size == if (simulated) 1 else 2 }
            model.stop()

            val player = EegPlayback(recordings, { kit.now }, scope).also { stops += it::stop }
            assertEquals(EegLabel.RECORDED, player.frame().label)
            player.play(runBlocking { recordings.list().first() })
            val seen = mutableSetOf<EegLabel>()
            until("open") { player.frame().also { seen += it.label }.trace != null || run { kit.now += 10; false } }
            repeat(50) {
                kit.now += 100
                val f = player.frame()
                seen += f.label
                assertEquals(if (simulated) EegLabel.SIMULATED else null, f.origin, "what it came from has a band of its own")
            }
            assertEquals(setOf(EegLabel.RECORDED), seen)
            val end = player.frame()
            assertEquals(listOf(70L, "FCz", 60, 30.0), listOf(end.lost, end.reference, end.filters!!.mainsHz, end.filters!!.topHz))
            val again = end.trace!!.let { t -> List(200) { t.at(4, end.edge - 200 + it) } }
            // The filters began later here, at the recording's start and not the session's, so they agree once settled.
            shown.zip(again).forEach { (a, b) -> assertEquals(a, b, 6f) }
            player.blanked.value = true
            assertNull(player.frame().trace)
            assertNull(model.frame().trace, "nothing of it reaches the live picture")
            assertFalse(model.frame().label == EegLabel.LIVE)
            val trace = end.trace!!
            player.stop()
            assertTrue(trace.at(4, end.edge - 1).isNaN(), "wiped")
            assertNull(player.playing.value)
            // The core holds four at most, so one left behind by a stop at the wrong moment would soon be missed.
            repeat(6) {
                player.play(runBlocking { recordings.list().first() })
                player.stop()
            }
            player.play(runBlocking { recordings.list().first() })
            until("open again") { kit.now += 10; assertFalse(player.failed.value); player.frame().trace != null }
            player.stop()
        }
    }

    // @verifies REQ-SW03-92#a
    @Test
    fun what_is_kept_is_what_the_kit_sent_with_the_gap_in_it() = runBlocking {
        val model = model().running().recording()
        kit.signal(1.0)
        kit.lose(700)
        kit.signal(1.0)
        model.stopRecording()
        until("kept") { files().size == 1 }
        val one = recordings.list().single()
        val part = assertNotNull(folder.store.get("eegkit_ann_1_0.nekr"))
        // 107 bytes of head, then each message behind its length: the first sample's number, and seven samples of 27 bytes.
        val firsts = mutableListOf<Long>()
        var samples = 0
        var at = 115
        fun big(from: Int, n: Int) = (0 until n).fold(0L) { v, i -> (v shl 8) or (part[from + i].toLong() and 0xff) }
        while (at < part.size) {
            val length = big(at, 2).toInt()
            firsts += big(at + 2, 4)
            samples += part[at + 6]
            assertEquals(8 + 27 * part[at + 6], length)
            at += 2 + length
        }
        assertEquals(1000, samples, "every sample that came, and none for those that did not")
        assertTrue(firsts.zipWithNext().any { (a, b) -> b - a > 700 })
        assertContentEquals("NEKR".encodeToByteArray(), part.copyOf(4))
        assertEquals(3, one.found!!.seconds)
    }
}
