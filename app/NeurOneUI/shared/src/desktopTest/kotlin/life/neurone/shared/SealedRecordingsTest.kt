package life.neurone.shared

import kotlinx.coroutines.test.runTest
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
import life.neurone.shared.migration.MemoryObjectStore
import life.neurone.shared.migration.WaveformBackup
import life.neurone.shared.migration.WaveformBackupResult
import life.neurone.shared.migration.WaveformRestoreResult
import life.neurone.shared.session.EdfDownloadModel
import life.neurone.shared.session.EdfState
import life.neurone.shared.session.RecordingKey
import life.neurone.shared.session.RecordingNotSealedException
import life.neurone.shared.session.SealedUhdrFolder
import life.neurone.shared.session.UhdrFolder
import life.neurone.shared.session.deleteRecordings
import life.neurone.shared.session.recordingNames
import kotlin.test.Test
import kotlin.test.assertContentEquals
import kotlin.test.assertEquals
import kotlin.test.assertFailsWith
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * The recordings sealed at rest (`REQ-SW03-87`; `OI-EDF-01` Q2, the principal, 2026-12-11): every recording sealed as it lands, under a key
 * kept sealed under the data key; read through the seal by the backup, its restore and the deletion; and in the clear only when exported.
 */
class SealedRecordingsTest {

    /** The host's folder: what is on the disk, with no seal of its own. */
    private class Host : UhdrFolder {
        override val store: ObjectStore = MemoryObjectStore()
        override fun protect(name: String) {}
    }

    /** A keystore that cannot be asked now: a locked keychain, or the presence gate with the person away. */
    private class OutOfReach : SecretKeyStore {
        override fun load(): ByteArray? = throw SecretKeyUnavailableException("the person is not present")
        override fun store(key: ByteArray) = throw SecretKeyUnavailableException("the person is not present")
        override fun destroy() {}
    }

    /** The app's store as a sealed run has it: the key's record is in the sealed tier, under the data key in [secrets]. */
    private class Install(val disk: KeyValueStore = InMemoryKeyValueStore(), val secrets: SecretKeyStore = InMemorySecretKeyStore()) {
        val sealing = EncryptedKeyValueStore(disk, secrets, setOf(RecordingKey.KEY))
        val key = RecordingKey(sealing, sealing)
    }

    private fun recording(id: Int, size: Int = 70_000) = ByteArray(size) { ((it + id) * 7 % 251).toByte() }
    private fun sealed(host: Host, install: Install) = SealedUhdrFolder(host, install.key)

    // @verifies REQ-SW03-87#a
    @Test fun aRecordingIsKeptSealedUnderAKeyKeptSealedUnderTheDataKey() = runTest {
        val host = Host()
        val install = Install()
        val data = recording(1)
        sealed(host, install).store.put("session_1.edf", data)

        assertEquals(listOf("session_1.edf.npa"), host.store.list(""), "only the sealed file is on the disk")
        val onDisk = host.store.get("session_1.edf.npa")!!
        assertEquals("NPAR", onDisk.copyOfRange(0, 4).decodeToString(), "the core's archive")
        assertFalse(holds(onDisk, data.copyOfRange(1000, 1064)), "no stretch of the recording is on the disk")
        assertTrue(install.disk.getString(RecordingKey.KEY)!!.startsWith(EncryptedKeyValueStore.PREFIX), "the key's record is sealed too")

        // Another start of the app, over the same disk and keystore, opens the same key from its record, and the recording with it.
        assertContentEquals(data, sealed(host, Install(install.disk, install.secrets)).store.get("session_1.edf"))

        // A clear destroys the data key: nothing opens the recording after it.
        install.sealing.destroyKey()
        assertNull(sealed(host, install).store.get("session_1.edf"))
    }

    // @verifies REQ-SW03-87#a
    @Test fun noKeyIsMadeWhileTheDataKeyIsOutOfReachAndTheOneInUseIsNeverReplaced() = runTest {
        val host = Host()
        val install = Install()
        val data = recording(2)
        sealed(host, install).store.put("session_2.edf", data)
        val record = install.disk.getString(RecordingKey.KEY)

        val away = Install(install.disk, OutOfReach())
        assertNull(away.key.open(), "the key cannot be opened while the data key is out of reach")
        assertNull(sealed(host, away).store.get("session_2.edf"))
        assertFailsWith<RecordingNotSealedException> { sealed(host, away).store.put("session_3.edf", recording(3)) }
        assertEquals(record, install.disk.getString(RecordingKey.KEY), "the record of the key in use is untouched")
        assertEquals(listOf("session_2.edf.npa"), host.store.list(""), "nothing was written")

        assertContentEquals(data, sealed(host, install).store.get("session_2.edf"), "back in reach, it opens")

        val fresh = Install(InMemoryKeyValueStore(), OutOfReach())
        assertNull(fresh.key.open())
        assertNull(fresh.disk.getString(RecordingKey.KEY), "no key was made")
    }

    // @verifies REQ-SW03-87#b
    @Test fun theBackupItsRestoreAndTheDeletionReadThroughTheSeal() = runTest {
        val host = Host()
        val folder = sealed(host, Install())
        val data = recording(4)
        folder.store.put("session_4.edf", data)
        val place = MigrationPlace("test", MemoryObjectStore(), ObjectStoreRoute("test", atomicClaim = false))
        val secret = BundleKeyDerivation.newRecoveryCode(SystemRandomSource).secret
        val backup = WaveformBackup(folder)
        val made = backup.backUp(place, BundleKeyMethod.RECOVERY_CODE, secret)
        assertIs<WaveformBackupResult.Done>(made)
        assertEquals(1, made.written)

        assertEquals(listOf("session_4.edf"), folder.recordingNames(), "the deletion lists the recording by its own name")
        assertEquals(0, folder.deleteRecordings())
        assertTrue(host.store.list("").isEmpty(), "the sealed file is gone")

        val restored = backup.restore(place, secret)
        assertIs<WaveformRestoreResult.Done>(restored)
        assertEquals(1, restored.restored)
        assertEquals(listOf("session_4.edf.npa"), host.store.list(""), "a restore puts the recording back sealed")
        assertContentEquals(data, folder.store.get("session_4.edf"), "unchanged inside the seal")
    }

    // @verifies REQ-SW03-87#b
    @Test fun aSealedRecordingDoesNotOpenAsAnother() = runTest {
        val host = Host()
        val folder = sealed(host, Install())
        folder.store.put("session_5.edf", recording(5))
        folder.store.put("session_6.edf", recording(6))
        host.store.put("session_5.edf.npa", host.store.get("session_6.edf.npa")!!)
        assertNull(folder.store.get("session_5.edf"), "a file put in another recording's place does not open as it")
        assertContentEquals(recording(6), folder.store.get("session_6.edf"))
    }

    // @verifies REQ-SW03-87#c
    @Test fun aPlainRecordingIsSealedWhenItIsReadAndAtLaunch() = runTest {
        val host = Host()
        val folder = sealed(host, Install())
        host.store.put("session_7.edf", recording(7)) // landed from the hub, or kept by an earlier build
        host.store.put("session_8.edf", recording(8))
        assertContentEquals(recording(7), folder.store.get("session_7.edf"))
        assertEquals(listOf("session_7.edf.npa", "session_8.edf"), host.store.list("").sorted(), "sealed as it was read; its plain copy gone")

        assertEquals(0, folder.sealWaiting(), "the launch seals the rest")
        assertEquals(listOf("session_7.edf.npa", "session_8.edf.npa"), host.store.list("").sorted())
        assertContentEquals(recording(8), folder.store.get("session_8.edf"))

        // A plain copy left beside its sealed one (a stop between writing the one and deleting the other) goes once the sealed one opens.
        host.store.put("session_8.edf", recording(8))
        assertEquals(0, folder.sealWaiting())
        assertEquals(listOf("session_7.edf.npa", "session_8.edf.npa"), host.store.list("").sorted())
    }

    // @verifies REQ-SW03-87#c
    @Test fun whileItsKeyIsOutOfReachAPlainRecordingStaysWhereItLandedAndARunThatCannotSealWritesNone() = runTest {
        val disk = InMemoryKeyValueStore()
        val host = Host()
        host.store.put("session_9.edf", recording(9))
        val away = sealed(host, Install(disk, OutOfReach()))
        assertContentEquals(recording(9), away.store.get("session_9.edf"), "the person's recording is still theirs")
        assertEquals(1, away.sealWaiting())
        assertEquals(listOf("session_9.edf"), host.store.list(""), "not sealed, not moved, not copied")

        val locked = SealedUhdrFolder(Host(), key = null)
        assertFailsWith<RecordingNotSealedException> { locked.store.put("session_10.edf", recording(10)) }

        val unsealedHost = Host()
        SealedUhdrFolder(unsealedHost, key = null, plainAllowed = true).store.put("session_11.edf", recording(11))
        assertEquals(listOf("session_11.edf"), unsealedHost.store.list(""), "kept as a run with no keystore keeps the rest of its UHDR")

        assertEquals(0, sealed(host, Install(disk)).sealWaiting(), "sealed once its key is in reach")
        assertEquals(listOf("session_9.edf.npa"), host.store.list(""))
    }

    // @verifies REQ-SW03-87#d
    @Test fun aHeldRecordingIsShownAndExportedAsTheHubMadeIt() = runTest {
        val host = Host()
        val folder = sealed(host, Install())
        val edf = ByteArray(512) { ' '.code.toByte() }.also { it[0] = '0'.code.toByte(); it[300] = 42 }
        val model = EdfDownloadModel(folder, connected = { true }, ask = { true })
        model.adopt(12, edf)
        assertEquals(EdfState.Downloaded("session_12.edf"), model.state.value)
        assertEquals(listOf("session_12.edf.npa"), host.store.list(""), "a chosen file is kept sealed")

        model.recall(13)
        assertEquals(EdfState.Idle, model.state.value)
        model.recall(12)
        assertEquals(EdfState.Downloaded("session_12.edf"), model.state.value, "a recording downloaded before can still be exported")
        val exported = assertNotNull(model.export("session_12.edf"))
        assertContentEquals(edf, exported, "plain EDF+, as the hub made it")
        assertEquals(listOf("session_12.edf.npa"), host.store.list(""), "the recording in the app stays sealed")
    }

    private fun holds(haystack: ByteArray, needle: ByteArray): Boolean =
        (0..haystack.size - needle.size).any { at -> needle.indices.all { haystack[at + it] == needle[it] } }
}
