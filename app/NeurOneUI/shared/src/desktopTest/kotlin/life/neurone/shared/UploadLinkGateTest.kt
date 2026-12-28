package life.neurone.shared

import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.test.TestScope
import kotlinx.coroutines.test.runTest
import life.neurone.core.common.UUID
import life.neurone.core.protocol.GattUuidStrings
import life.neurone.core.protocol.NPModalityParams
import life.neurone.core.protocol.NPProtocolDefinition
import life.neurone.core.protocol.NPProtocolModality
import life.neurone.core.protocol.NPTDCSParams
import life.neurone.core.protocol.NPTimingMode
import life.neurone.core.session.Ed25519ProtocolSigner
import life.neurone.shared.ble.AdapterState
import life.neurone.shared.ble.BleCentral
import life.neurone.shared.ble.BleCentralListener
import life.neurone.shared.ble.HubBridge
import life.neurone.shared.ble.HubBridgeCommand
import life.neurone.shared.ble.HubBridgeEvent
import life.neurone.shared.ble.NeurOneGattManager
import life.neurone.shared.ble.SimulatedBleCentral
import life.neurone.shared.session.ProtocolUploader
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertTrue

/**
 * The upload waits for the hub's encrypted-only `DEVICE_SERIAL` to be read on the link, and a write the link refuses reaches the
 * manager (`REQ-SW03-31`, `OI-PRIV-16`). The links here are fakes: no radio and no hub.
 */
@OptIn(ExperimentalCoroutinesApi::class)
class UploadLinkGateTest {
    /** A link that takes every command and records the writes; the test plays the peer's answers into the manager. */
    private class FakeLink : BleCentral {
        override val adapterState = AdapterState.ON
        val writes = mutableListOf<UUID>()
        val reads = mutableListOf<UUID>()
        /** What the peer answers to a read of the one-time upload challenge (REQ-FWHUB-97); null answers nothing. */
        var challenge: ByteArray? = ByteArray(16) { (0xC3 + it).toByte() }
        private var listener: BleCentralListener? = null
        override fun setListener(listener: BleCentralListener) { this.listener = listener }
        override fun startScan(serviceUuid: UUID) {}
        override fun stopScan() {}
        override fun connect(deviceId: String) {}
        override fun disconnect() {}
        override fun discoverCharacteristics(serviceUuid: UUID, uuids: List<UUID>) {}
        override fun enableNotifications(uuid: UUID) {}
        override fun read(uuid: UUID) {
            reads += uuid
            if (uuid == UUID.fromString(GattUuidStrings.UPLOAD_CHALLENGE_ID)) challenge?.let { listener?.onCharacteristicRead(uuid, it.copyOf()) }
        }
        /** The bytes written to PROTOCOL_UPLOAD, so a test can read back the descriptor that was sent. */
        val uploadBytes = mutableListOf<ByteArray>()
        /** What a test has happen as the peer takes a write. */
        var onWrite: () -> Unit = {}
        override fun write(uuid: UUID, value: ByteArray) {
            writes += uuid
            if (uuid == UUID.fromString(GattUuidStrings.PROTOCOL_UPLOAD_ID)) uploadBytes += value.copyOf()
            onWrite()
        }
        /** The descriptor of the last upload: the written stream after its 4-byte length (ProtocolChunker). */
        fun lastBlob(from: Int): ByteArray = uploadBytes.drop(from).fold(ByteArray(0)) { a, b -> a + b }.let { it.copyOfRange(4, it.size) }
    }

    private class FakeBridge : HubBridge {
        var onEvent: (HubBridgeEvent) -> Unit = {}
        val sent = mutableListOf<HubBridgeCommand>()
        override fun setReceiver(receiver: (HubBridgeEvent) -> Unit) { onEvent = receiver }
        override fun send(command: HubBridgeCommand): Boolean { sent += command; return true }
    }

    private val serial = UUID.fromString(GattUuidStrings.DEVICE_SERIAL_ID)
    private val upload = UUID.fromString(GattUuidStrings.PROTOCOL_UPLOAD_ID)

    private fun tdcs() = NPProtocolDefinition(
        name = "tDCS at 1 mA",
        timingMode = NPTimingMode.Duration(20 * 60),
        modalities = listOf(
            NPProtocolModality(params = NPModalityParams.Tdcs(NPTDCSParams(intensityMilliamps = 1.0, electrodePairs = listOf(listOf("Fp1", "P3"))))),
        ),
    )

    private fun linked(link: FakeLink, scope: TestScope): NeurOneGattManager =
        NeurOneGattManager(link, scope).also {
            it.onDeviceFound("hub")
            it.onConnected("hub")
        }

    // @verifies REQ-SW03-31#b
    @Test fun no_upload_is_written_until_the_encrypted_only_read_has_succeeded_on_the_link() = runTest {
        val link = FakeLink()
        val manager = linked(link, TestScope(testScheduler))
        val uploader = ProtocolUploader(manager, treatmentConsentMissing = { emptyList() }, signer = Ed25519ProtocolSigner())

        // Connected, every characteristic found, and the peer has answered no encrypted-only read: a peripheral that only
        // advertises the service is here. Nothing is written, by the uploader or by a caller that goes round it.
        manager.onCharacteristicsDiscovered(setOf(serial, upload))
        assertEquals(ProtocolUploader.Result.LinkNotEncrypted, uploader.upload(tdcs(), deviceSerial = ByteArray(32)))
        assertFalse(manager.writeProtocolChunk(byteArrayOf(1, 2, 3)))
        assertEquals(emptyList(), link.writes, "no write reached the peer")

        manager.onCharacteristicRead(serial, ByteArray(32) { 7 })
        assertIs<ProtocolUploader.Result.Success>(uploader.upload(tdcs()))
        assertTrue(link.writes.isNotEmpty() && link.writes.all { it == upload }, "the upload was written once the read had succeeded")
    }

    // @verifies SWR-TC-04#a
    @Test fun a_protocol_using_a_modality_without_treatment_consent_is_refused_before_the_link_is_touched() = runTest {
        val link = FakeLink()
        val manager = linked(link, TestScope(testScheduler))
        manager.onCharacteristicRead(serial, ByteArray(32))
        val asked = mutableListOf<Collection<life.neurone.core.protocol.NPModalityType>>()
        val uploader = ProtocolUploader(
            manager,
            treatmentConsentMissing = { used -> asked += used; used.toList() },
            signer = Ed25519ProtocolSigner(),
        )
        val reads = link.reads.size

        val result = uploader.upload(tdcs())

        assertEquals(ProtocolUploader.Result.TreatmentConsentRequired(listOf(life.neurone.core.protocol.NPModalityType.TDCS)), result)
        assertEquals(listOf(listOf(life.neurone.core.protocol.NPModalityType.TDCS)), asked.map { it.toList() }, "it asked about the modality the protocol uses")
        assertEquals(reads, link.reads.size, "no challenge was read")
        assertEquals(emptyList(), link.writes, "nothing was written")
    }

    private val challengeId = UUID.fromString(GattUuidStrings.UPLOAD_CHALLENGE_ID)

    // @verifies REQ-FWHUB-97#f
    @Test fun each_upload_reads_a_fresh_challenge_right_before_it_signs_and_sends_nothing_without_one() = runTest {
        val link = FakeLink()
        val manager = linked(link, TestScope(testScheduler))
        manager.onCharacteristicRead(serial, ByteArray(32))
        // A signer that records what it signs. The message is the SHA-256 of the signed portion (OI-FWHUB-48), so the challenge
        // is read from the descriptor that was written, the header's last 16 bytes (107 to 122, NP-FW-HUB-001 §4.2), and the
        // digest signed is checked to be that descriptor's.
        val signed = mutableListOf<ByteArray>()
        val uploader = ProtocolUploader(manager, treatmentConsentMissing = { emptyList() }) { message -> signed += message; life.neurone.core.session.SignatureResult(ByteArray(64), "") }
        fun digestOf(blob: ByteArray) = java.security.MessageDigest.getInstance("SHA-256").digest(blob.copyOfRange(0, blob.size - 64))

        assertIs<ProtocolUploader.Result.Success>(uploader.upload(tdcs()))
        assertEquals(1, link.reads.count { it == challengeId }, "the upload read the challenge once")
        val first = link.lastBlob(0)
        assertEquals(link.challenge!!.toList(), first.copyOfRange(107, 123).toList(), "and the descriptor sent carries it in the header")
        assertEquals(digestOf(first).toList(), signed.single().toList(), "which the signature covers")

        // The next upload reads again: a challenge is used for one upload only, and the hub issues a new one at each read.
        val before = link.uploadBytes.size
        link.challenge = ByteArray(16) { (0x10 + it).toByte() }
        assertIs<ProtocolUploader.Result.Success>(uploader.upload(tdcs()))
        assertEquals(2, link.reads.count { it == challengeId })
        val second = link.lastBlob(before)
        assertEquals(link.challenge!!.toList(), second.copyOfRange(107, 123).toList())
        assertEquals(digestOf(second).toList(), signed.last().toList())

        // No answer (a hub that refuses the read, or publishes none): nothing is written, and the person is told.
        val writes = link.writes.size
        link.challenge = null
        assertEquals(ProtocolUploader.Result.ChallengeUnavailable, uploader.upload(tdcs()))
        assertEquals(writes, link.writes.size, "no chunk was written without a challenge")
        // An answer of the wrong length is not a challenge.
        link.challenge = ByteArray(15)
        assertEquals(ProtocolUploader.Result.ChallengeUnavailable, uploader.upload(tdcs()))
        assertEquals(writes, link.writes.size)
    }

    // @verifies REQ-SW03-31#d
    @Test fun the_other_writes_to_encrypted_characteristics_wait_for_the_read_and_the_held_ones_go_when_it_succeeds() = runTest {
        val link = FakeLink()
        val manager = linked(link, TestScope(testScheduler))
        val ids = listOf(
            GattUuidStrings.PAUSE_LIMIT_ID, GattUuidStrings.PPX_CONFIG_ID, GattUuidStrings.PPX_SENSITIVITY_ID,
            GattUuidStrings.CARDIAC_SENSITIVITY_ID, GattUuidStrings.ACTIVE_USER_ID, GattUuidStrings.CONSUMABLE_STATUS_ID,
        ).map(UUID::fromString)
        manager.activeUserTag = 11
        manager.onCharacteristicsDiscovered(ids.toSet() + serial)
        manager.requestConsumableReset(0)

        assertFalse(manager.writePauseLimit(60L))
        assertFalse(manager.writePpxConfig(true, false))
        assertFalse(manager.writePpxSensitivity(1))
        assertFalse(manager.writeCardiacSensitivity(1))
        assertEquals(emptyList(), link.writes, "nothing reached a peer that has answered no encrypted-only read")

        manager.onCharacteristicRead(serial, ByteArray(32) { 7 })
        val active = UUID.fromString(GattUuidStrings.ACTIVE_USER_ID)
        val consumable = UUID.fromString(GattUuidStrings.CONSUMABLE_STATUS_ID)
        assertEquals(setOf(active, consumable), link.writes.toSet(), "the tag and the queued replacement go once the gate opens")
        assertTrue(manager.writePauseLimit(60L))

        // Stopping stimulation is never held behind the read.
        val closed = linked(FakeLink(), TestScope(testScheduler))
        val stopLink = FakeLink()
        val stopper = linked(stopLink, TestScope(testScheduler))
        stopper.requestSessionStop()
        assertEquals(listOf(UUID.fromString(GattUuidStrings.SESSION_STOP_ID)), stopLink.writes)
        assertFalse(closed.encryptedReadShown.value)
    }

    // @verifies REQ-SW03-31#d
    @Test fun firmware_calibration_and_a_recording_request_wait_for_the_read() = runTest {
        val link = FakeLink()
        val manager = linked(link, TestScope(testScheduler))
        manager.onCharacteristicsDiscovered(setOf(serial))

        // A peer that only advertises the service gets no firmware, no calibration command and no session ID (the session's start time).
        assertFalse(manager.sendOtaCommand(life.neurone.core.ble.OtaOpcode.INITIATE, byteArrayOf(1, 2, 3)))
        assertFalse(manager.sendCalibration(life.neurone.core.ble.CalibrationOpcode.IMPEDANCE_CHECK))
        assertFalse(manager.requestEdfDownload(1_700_000_000L))
        assertEquals(emptyList(), link.writes, "nothing reached a peer that has answered no encrypted-only read")

        manager.onCharacteristicRead(serial, ByteArray(32) { 7 })
        assertTrue(manager.sendOtaCommand(life.neurone.core.ble.OtaOpcode.INITIATE, byteArrayOf(1, 2, 3)))
        assertTrue(manager.sendCalibration(life.neurone.core.ble.CalibrationOpcode.IMPEDANCE_CHECK))
        assertTrue(manager.requestEdfDownload(1_700_000_000L))
        assertEquals(
            listOf(GattUuidStrings.OTA_COMMAND_ID, GattUuidStrings.CALIBRATION_CMD_ID, GattUuidStrings.EDF_REQUEST_ID).map(UUID::fromString),
            link.writes,
        )
    }

    // @verifies REQ-SW03-31#b
    @Test fun a_held_upload_asks_for_the_serial_again_and_only_the_32_byte_serial_opens_the_gate() = runTest {
        val link = FakeLink()
        val manager = linked(link, TestScope(testScheduler))
        val uploader = ProtocolUploader(manager, treatmentConsentMissing = { emptyList() }, signer = Ed25519ProtocolSigner())

        // A value that is not the 32-byte serial is not the hub's answer.
        manager.onCharacteristicRead(serial, ByteArray(31))
        manager.onCharacteristicChanged(serial, ByteArray(33))
        assertFalse(manager.encryptedReadShown.value)

        // The held upload asks for the read again: a central that reports no refused read (OI-PRIV-17) has no retry of its own.
        val reads = link.reads.count { it == serial }
        assertEquals(ProtocolUploader.Result.LinkNotEncrypted, uploader.upload(tdcs(), deviceSerial = ByteArray(32)))
        assertEquals(reads + 1, link.reads.count { it == serial })
        assertEquals(emptyList(), link.writes)

        // While the manager's own retry is waiting, the upload does not add a second read.
        manager.onCharacteristicReadFailed(serial)
        assertEquals(ProtocolUploader.Result.LinkNotEncrypted, uploader.upload(tdcs(), deviceSerial = ByteArray(32)))
        assertEquals(reads + 1, link.reads.count { it == serial })

        manager.onCharacteristicRead(serial, ByteArray(32))
        assertIs<ProtocolUploader.Result.Success>(uploader.upload(tdcs()))
    }

    // @verifies REQ-SW03-31#b
    @Test fun the_proof_is_per_link_and_a_refused_read_takes_it_back() = runTest {
        val link = FakeLink()
        val manager = linked(link, TestScope(testScheduler))
        val uploader = ProtocolUploader(manager, treatmentConsentMissing = { emptyList() }, signer = Ed25519ProtocolSigner())
        manager.onCharacteristicRead(serial, ByteArray(32))
        assertTrue(manager.encryptedReadShown.value)

        // The link drops and another comes up: what the last link showed says nothing about this one.
        manager.onDisconnected("hub")
        manager.onDeviceFound("other")
        manager.onConnected("other")
        assertFalse(manager.encryptedReadShown.value)
        assertEquals(ProtocolUploader.Result.LinkNotEncrypted, uploader.upload(tdcs(), deviceSerial = ByteArray(32)))

        // A read the same link later refuses closes the gate again.
        manager.onCharacteristicRead(serial, ByteArray(32))
        manager.onCharacteristicReadFailed(serial)
        assertEquals(ProtocolUploader.Result.LinkNotEncrypted, uploader.upload(tdcs(), deviceSerial = ByteArray(32)))
        assertEquals(emptyList(), link.writes)
    }

    // @verifies REQ-SW03-31#b
    @Test fun a_read_reported_as_a_change_opens_the_gate_and_a_value_with_no_link_does_not() = runTest {
        // CoreBluetooth delivers a read's value through the notification callback, so the iOS central reports it as a change.
        val link = FakeLink()
        val manager = NeurOneGattManager(link, TestScope(testScheduler))
        manager.onCharacteristicChanged(serial, ByteArray(32))
        assertFalse(manager.encryptedReadShown.value, "no link is up")

        manager.onDeviceFound("hub")
        manager.onConnected("hub")
        manager.onCharacteristicChanged(serial, ByteArray(32))
        assertTrue(manager.encryptedReadShown.value)
    }

    // @verifies REQ-SW03-31#a
    @Test fun a_refused_upload_write_reaches_the_manager_and_marks_the_upload_refused() = runTest {
        val link = FakeLink()
        val manager = linked(link, TestScope(testScheduler))
        val uploader = ProtocolUploader(manager, treatmentConsentMissing = { emptyList() }, signer = Ed25519ProtocolSigner())
        manager.onCharacteristicRead(serial, ByteArray(32))
        val first = assertIs<ProtocolUploader.Result.Success>(uploader.upload(tdcs())).upload
        assertFalse(first.writeRefused)

        val readsBefore = link.reads.size
        val writesBefore = link.writes.size
        manager.onCharacteristicWriteFailed(upload)
        assertTrue(first.writeRefused, "this upload is not reported stored")
        assertEquals(listOf(serial), link.reads.drop(readsBefore), "the serial is read again, which raises pairing if the link is not paired")
        assertEquals(writesBefore, link.writes.size, "a refused write is not sent again")

        // A refusal of another write is not a refused upload, and the next upload starts clean.
        val second = assertIs<ProtocolUploader.Result.Success>(uploader.upload(tdcs())).upload
        assertFalse(second.writeRefused)
        manager.onCharacteristicWriteFailed(UUID.fromString(GattUuidStrings.PAUSE_LIMIT_ID))
        assertFalse(second.writeRefused)

        // With no link there is nothing to mark.
        manager.onDisconnected("hub")
        manager.onCharacteristicWriteFailed(upload)
        assertFalse(second.writeRefused)
        assertTrue(first.writeRefused, "a refusal stays with the upload it was of")
    }

    // A link that goes down fails the write it is carrying, and the helmet may have taken that write.
    // @verifies REQ-SW03-31#a SWR-UP-02
    @Test fun a_write_that_failed_as_the_link_went_down_is_not_a_refused_upload() = runTest {
        val manager = linked(FakeLink(), TestScope(testScheduler))
        manager.onCharacteristicRead(serial, ByteArray(32))
        val sent = manager.beginProtocolUpload()
        manager.onCharacteristicWriteFailed(upload)
        assertTrue(sent.writeRefused)
        manager.onDisconnected("hub")
        assertFalse(sent.writeRefused)

        manager.onConnected("hub")
        manager.onCharacteristicWriteFailed(upload)
        assertFalse(sent.writeRefused, "a refusal on a later link is not of this upload")
    }

    // The helmet cannot hold a protocol that did not all go out. Taken for a sent one, it would be marked used when no answer came.
    // @verifies REQ-SW03-31#b SWR-UP-02
    @Test fun an_upload_the_link_cuts_short_is_not_one_that_was_sent() = runTest {
        val link = FakeLink()
        val manager = linked(link, TestScope(testScheduler))
        val uploader = ProtocolUploader(manager, treatmentConsentMissing = { emptyList() }, signer = Ed25519ProtocolSigner())
        manager.onCharacteristicRead(serial, ByteArray(32))
        assertIs<ProtocolUploader.Result.Success>(uploader.upload(tdcs()))
        val whole = link.uploadBytes.size
        assertTrue(whole > 1, "control: the protocol takes more than one write")

        link.onWrite = { manager.onDisconnected("hub") }
        assertEquals(ProtocolUploader.Result.LinkNotEncrypted, uploader.upload(tdcs()))
        assertEquals(whole + 1, link.uploadBytes.size, "one write went out, and nothing after it")
    }

    // @verifies REQ-SW03-31#a
    @Test fun the_simulated_hubs_att_refusal_of_a_write_is_the_same_event() = runTest {
        val bridge = FakeBridge()
        val central = SimulatedBleCentral(bridge)
        val manager = NeurOneGattManager(central, TestScope(testScheduler))
        bridge.onEvent(HubBridgeEvent.Opened)
        listOf(0x08, 0x17).forEachIndexed { i, id -> bridge.onEvent(HubBridgeEvent.Characteristic(i, 2, id, props = 1)) }
        bridge.onEvent(HubBridgeEvent.ReadResult(0x17, att = 0, hex = "00".repeat(32)))
        val sent = manager.beginProtocolUpload()
        assertTrue(manager.writeProtocolChunk(byteArrayOf(1)))

        bridge.onEvent(HubBridgeEvent.WriteResult(0x08, att = 0))
        assertFalse(sent.writeRefused, "a write the hub took is not a refusal")
        bridge.onEvent(HubBridgeEvent.WriteResult(0x08, att = 0x0F)) // Insufficient Encryption
        assertTrue(sent.writeRefused)
    }
}
