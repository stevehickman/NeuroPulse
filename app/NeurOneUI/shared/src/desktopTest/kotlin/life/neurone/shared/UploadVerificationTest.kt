package life.neurone.shared

import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.async
import kotlinx.coroutines.delay
import kotlinx.coroutines.test.TestScope
import kotlinx.coroutines.test.runTest
import life.neurone.core.common.UUID
import life.neurone.core.models.UploadCheck
import life.neurone.core.models.UploadVerdict
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.session.SignatureResult
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.ble.ConnectionState
import life.neurone.shared.ble.NeurOneGattManager
import life.neurone.shared.session.ProtocolUploader
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNull

/** After an upload the app asks the helmet what it received and never sends the protocol again (SWR-UP-01, SWR-UP-03). */
@OptIn(ExperimentalCoroutinesApi::class)
class UploadVerificationTest {
    /** A helmet whose reports are scripted: each READ of UPLOAD_CHECK delivers the next one. */
    private class ScriptedHub(private val reports: List<ByteArray?>) : BleCentral {
        override val adapterState = AdapterState.ON
        lateinit var manager: NeurOneGattManager
        var reads = 0
        var writes = 0
        override fun setListener(listener: BleCentralListener) {}
        override fun startScan(serviceUuid: UUID) {}
        override fun stopScan() {}
        override fun connect(deviceId: String) {}
        override fun disconnect() {}
        override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) {}
        override fun enableNotifications(uuid: UUID) {}
        override fun read(uuid: UUID) {
            val report = reports.getOrNull(minOf(reads, reports.size - 1))
            reads++
            if (report != null) manager.onCharacteristicRead(uuid, report)
        }
        override fun write(uuid: UUID, value: ByteArray) { writes++ }
    }

    /** What the hub says of an upload begun on its link now. */
    private suspend fun ScriptedHub.answerTo(uploader: ProtocolUploader, timeoutMs: Long = 10_000L): UploadVerdict =
        uploader.verify(sent, manager.beginProtocolUpload(), timeoutMs)

    private fun frame(status: Int, reason: Int, hash: String): ByteArray =
        byteArrayOf(status.toByte(), reason.toByte()) + ByteArray(32) { hash.substring(it * 2, it * 2 + 2).toInt(16).toByte() }

    private fun TestScope.uploaderFor(hub: ScriptedHub): ProtocolUploader {
        val manager = NeurOneGattManager(hub, this)
        hub.manager = manager
        // The characteristic is present on this hub, as it is on one whose firmware publishes it.
        manager.onCharacteristicsDiscovered(setOf(checkId))
        hub.reads = 0
        return ProtocolUploader(manager, treatmentConsentMissing = { emptyList() }) { SignatureResult(ByteArray(64), "") }
    }

    private val sent = UploadCheck.hashOf("the exact bytes sent".encodeToByteArray())
    private val other = UploadCheck.hashOf("something else".encodeToByteArray())

    // @verifies SWR-UP-01
    @Test fun a_report_with_the_sent_hash_and_accepted_is_confirmed() = runTest {
        val hub = ScriptedHub(listOf(frame(1, 0, sent)))
        val verdict = hub.answerTo(uploaderFor(hub))
        assertEquals("accepted", verdict.helmetStatus)
        assertEquals(sent, verdict.helmetHash)
    }

    // @verifies SWR-UP-03
    @Test fun a_pending_report_is_read_again_and_the_protocol_is_never_sent_again() = runTest {
        val hub = ScriptedHub(listOf(frame(3, 0, sent), frame(3, 0, sent), frame(1, 0, sent)))
        val verdict = hub.answerTo(uploaderFor(hub))
        assertEquals("accepted", verdict.helmetStatus)
        assertEquals(3, hub.reads, "read until the verdict")
        assertEquals(0, hub.writes, "an unknown outcome is resolved by reading, never by a second write")
    }

    // @verifies SWR-UP-01
    @Test fun a_truncated_upload_leaves_the_previous_report_and_its_hash_does_not_match() = runTest {
        val hub = ScriptedHub(listOf(frame(1, 0, other)))
        val verdict = hub.answerTo(uploaderFor(hub), timeoutMs = 2_000)
        assertEquals(other, verdict.helmetHash, "the app passes the helmet's hash on; the library finds it differs from the sent one")
        assertEquals(0, hub.writes)
    }

    // @verifies SWR-UP-03
    @Test fun a_helmet_that_never_answers_is_unknown_not_resent() = runTest {
        val hub = ScriptedHub(listOf(null))
        val verdict = hub.answerTo(uploaderFor(hub), timeoutMs = 2_000)
        assertNull(verdict.helmetStatus)
        assertNull(verdict.helmetHash)
        assertEquals(0, hub.writes)
    }

    // @verifies SWR-UP-02
    @Test fun a_refusal_is_passed_on_with_its_kind() = runTest {
        val hub = ScriptedHub(listOf(frame(2, 20, sent)))
        val verdict = hub.answerTo(uploaderFor(hub))
        assertEquals("refused", verdict.helmetStatus)
        assertEquals("tier", verdict.helmetRefusal)
    }

    // The link drops after the send, and the app joins the first helmet it finds. Only the helmet that was sent the protocol may answer for it.

    /** A helmet: what it gives for its device serial (null while it refuses that read, as it does until it is paired), and its report. */
    private class Helmet(var serial: ByteArray?, val report: ByteArray?)

    /** The app's radio. A scan finds the [helmet] in range and joins it, and that helmet answers what is read. */
    private class Radio : BleCentral {
        var helmet: Helmet? = null
        private var listener: BleCentralListener? = null
        override val adapterState = AdapterState.ON
        override fun setListener(listener: BleCentralListener) { this.listener = listener }
        override fun startScan(serviceUuid: UUID) { if (helmet != null) listener?.onDeviceFound("helmet") }
        override fun stopScan() {}
        override fun connect(deviceId: String) { listener?.onConnected(deviceId) }
        override fun disconnect() {}
        override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) { listener?.onCharacteristicsDiscovered(setOf(serialId, checkId)) }
        override fun enableNotifications(uuid: UUID) {}
        override fun read(uuid: UUID) {
            val value = if (uuid == serialId) helmet?.serial else helmet?.report
            if (value == null) listener?.onCharacteristicReadFailed(uuid) else listener?.onCharacteristicRead(uuid, value)
        }
        override fun write(uuid: UUID, value: ByteArray) {}
    }

    /**
     * Sends to [first] and waits for its answer. After a second the link drops, and the app joins [next]; [then] is what happens on that link.
     * The drop may not be [reported]: Android closes a link without a word when the app joins another helmet in its place.
     */
    private suspend fun TestScope.answerAfterADrop(
        first: Helmet,
        next: Helmet,
        reported: Boolean = true,
        then: suspend () -> Unit = {},
    ): UploadVerdict {
        val radio = Radio()
        val manager = NeurOneGattManager(radio, backgroundScope)
        val uploader = ProtocolUploader(manager, treatmentConsentMissing = { emptyList() }) { SignatureResult(ByteArray(64), "") }
        radio.helmet = first
        manager.onAdapterStateChanged(AdapterState.ON)
        val upload = manager.beginProtocolUpload()
        val answer = async { uploader.verify(sent, upload) }
        delay(1_000)
        radio.helmet = next
        if (reported) manager.onDisconnected("helmet") else manager.onDeviceFound("another")
        delay(2_500)
        assertEquals(ConnectionState.CONNECTED, manager.connectionState.value, "the app has joined the helmet it found")
        then()
        return answer.await()
    }

    private val mine = ByteArray(32) { 7 }
    private val anothers = ByteArray(32) { 9 }
    private val none = ByteArray(32)
    private val olderReport = frame(1, 0, other)

    // @verifies SWR-UP-02
    @Test fun another_helmets_report_of_other_bytes_is_no_answer() = runTest {
        assertEquals(UploadVerdict.of(null), answerAfterADrop(Helmet(mine, null), Helmet(anothers, olderReport)))
    }

    // @verifies SWR-UP-02
    @Test fun the_same_helmets_report_after_a_drop_is_passed_on() = runTest {
        assertEquals(other, answerAfterADrop(Helmet(mine, null), Helmet(mine, olderReport)).helmetHash)
    }

    // @verifies SWR-UP-02
    @Test fun a_report_on_a_new_link_is_no_answer_while_the_helmets_serial_is_not_known() = runTest {
        assertEquals(UploadVerdict.of(null), answerAfterADrop(Helmet(mine, null), Helmet(serial = null, olderReport)))
    }

    // What the last helmet gave for its serial would vouch for this one.
    // @verifies SWR-UP-02 REQ-SW03-16
    @Test fun a_new_link_starts_with_no_serial_even_when_the_last_one_was_not_reported_gone() = runTest {
        assertEquals(UploadVerdict.of(null), answerAfterADrop(Helmet(mine, null), Helmet(serial = null, olderReport), reported = false))
        assertEquals(other, answerAfterADrop(Helmet(mine, null), Helmet(mine, olderReport), reported = false).helmetHash, "the same helmet")
    }

    // The app asks for the serial again while the helmet is not paired, and it can come before the wait is over.
    // @verifies SWR-UP-02
    @Test fun a_report_on_a_new_link_is_an_answer_once_the_helmet_has_given_the_same_serial() = runTest {
        val back = Helmet(serial = null, olderReport)
        assertEquals(other, answerAfterADrop(Helmet(mine, null), back) { back.serial = mine }.helmetHash)
    }

    // Every upload carries a fresh one-time challenge, so no other upload has its hash.
    // @verifies SWR-UP-02
    @Test fun a_report_with_the_sent_hash_is_an_answer_whichever_helmet_the_app_takes_it_for() = runTest {
        for (serial in listOf(anothers, null)) {
            val verdict = answerAfterADrop(Helmet(mine, null), Helmet(serial, frame(2, 20, sent)))
            assertEquals("refused", verdict.helmetStatus)
            assertEquals(sent, verdict.helmetHash)
        }
    }

    // A helmet on the bench may have no serial of its own, and gives all zeros for it.
    // @verifies SWR-UP-02
    @Test fun a_helmet_with_no_serial_is_believed_on_the_link_it_was_sent_on_and_on_no_later_one() = runTest {
        val radio = Radio()
        val manager = NeurOneGattManager(radio, backgroundScope)
        radio.helmet = Helmet(none, olderReport)
        manager.onAdapterStateChanged(AdapterState.ON)
        val uploader = ProtocolUploader(manager, treatmentConsentMissing = { emptyList() }) { SignatureResult(ByteArray(64), "") }
        assertEquals(other, uploader.verify(sent, manager.beginProtocolUpload()).helmetHash)

        assertEquals(UploadVerdict.of(null), answerAfterADrop(Helmet(none, null), Helmet(none, olderReport)), "it may be another one")
    }

    private companion object {
        val checkId: UUID = UUID.fromString(GattUuidStrings.UPLOAD_CHECK_ID)
        val serialId: UUID = UUID.fromString(GattUuidStrings.DEVICE_SERIAL_ID)
    }
}
