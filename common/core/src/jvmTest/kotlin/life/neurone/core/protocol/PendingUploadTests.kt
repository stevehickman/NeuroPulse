package life.neurone.core.protocol

import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.HeldChanges
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.common.PresenceInstall
import life.neurone.core.common.SecretKeyUnavailableException
import life.neurone.core.common.UUID
import life.neurone.core.npps.NppsCore
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFails
import kotlin.test.assertFalse
import kotlin.test.assertIs
import kotlin.test.assertNotEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

/**
 * A protocol that was sent is kept as it is until the helmet has answered, and is marked used if the app ends before that (`SWR-UP-02`;
 * `OI-UI-KMP-14` option (A), the principal, 2026-12-26). The library records each such upload, the family's ID and nothing else, before the
 * first byte goes out, and takes the record away once the outcome is known. A second [library] over one store is the app started again.
 */
class PendingUploadTests {
    private val kv = InMemoryKeyValueStore()
    private fun library(store: KeyValueStore = kv) = NPProtocolLibrary(store)

    private val mine = protocol("Mine")
    private val other = protocol("Other")
    private fun protocol(name: String, params: NPModalityParams = NPModalityParams.PbmTranscranial(NPPBMTranscranialParams())) =
        NPProtocolEntry.Single(NPProtocolDefinition(name = name, familyId = UUID.randomUUID().toString(), modalities = listOf(NPProtocolModality(params = params))))

    private fun changed(entry: NPProtocolEntry.Single) = NPProtocolEntry.Single(entry.protocol.copy(timingMode = NPTimingMode.Duration(1_234)))

    private fun NPProtocolLibrary.starts(entry: NPProtocolEntry) = uploadStarting(entry.familyKey())
    private fun record(entry: NPProtocolEntry) = """[{"familyId":"${entry.familyKey()}"}]"""
    private fun KeyValueStore.pending() = getString(NPProtocolLibrary.PENDING_UPLOADS_KEY)

    /** Each way an upload ends, and whether its family is then used (`SWR-UP-02`). */
    private enum class End(val used: Boolean, val tell: NPProtocolLibrary.(NPProtocolEntry) -> Unit) {
        CONFIRMED(true, { recordUploadResult(it, sentHash = "h", helmetStatus = "accepted", helmetHash = "h") }),
        UNKNOWN(true, { recordUploadResult(it, sentHash = "h", helmetStatus = null, helmetHash = null) }),
        REFUSED(false, { recordUploadResult(it, sentHash = "h", helmetStatus = "refused", helmetHash = "h") }),
        NOT_ALL_SENT(false, { uploadFailed(it.familyKey()) }),
    }

    /** What the library holds of [entry] is what it held when it was saved. */
    private fun NPProtocolLibrary.assertAsSaved(entry: NPProtocolEntry) =
        assertEquals(contentHash(entry), contentHash(userProtocols.single { it.id == entry.id }), "the protocol is as it was sent")

    // Until the outcome is known.

    // @verifies SWR-UP-02 SWR-PL-02 SWR-FM-05
    @Test fun until_the_helmet_answers_the_protocol_is_neither_edited_in_place_nor_deleted() {
        val lib = library()
        listOf(mine, other).forEach { lib.save(it) }
        lib.starts(mine)

        val refused = assertIs<SaveResult.RefusedFamilyUsed>(lib.save(changed(mine)))
        assertEquals(mine.familyKey(), refused.familyId)
        assertEquals(listOf(mine.id.toString()), refused.memberIds)
        assertEquals(DeleteResult.RefusedFamilyUsed, lib.delete(mine.id))
        lib.assertAsSaved(mine)
        assertFalse(lib.isUsed(mine), "the mark is never cleared, so it is not set before the outcome is known")

        assertEquals(SaveResult.Saved, lib.save(changed(other)), "only the family that was sent")
        assertEquals(DeleteResult.Deleted, lib.delete(other.id))
    }

    // @verifies SWR-UP-02 SWR-SS-04
    @Test fun until_the_helmet_answers_the_way_back_to_edit_is_a_copy() {
        val lib = library()
        lib.save(mine)
        assertEquals(mine.id, lib.entryToEdit(mine)?.id, "control: before the send it is edited where it is")
        lib.starts(mine)
        assertNotEquals(mine.id, assertNotNull(lib.entryToEdit(mine)).id)
    }

    // @verifies SWR-UP-02 SWR-FM-06
    @Test fun until_the_helmet_answers_a_variant_joins_only_for_a_hardware_version_the_family_lacks() {
        val lib = library()
        lib.save(mine)
        fun another(name: String) = NPProtocolEntry.Single(mine.protocol.copy(id = UUID.randomUUID(), name = name))
        assertEquals(SaveResult.Saved, lib.save(another("Before")), "control: an unused family takes it")
        lib.starts(mine)
        assertEquals(SaveResult.RefusedVariantExists, lib.save(another("During")))
    }

    // @verifies SWR-UP-02 REQ-NPPS-38#a
    @Test fun until_the_helmet_answers_a_pulse_shape_the_protocol_names_is_not_deleted() {
        val swell = NPPulseShapeDefinition(name = "Slow swell", dutyPercent = 80.0, rampPercent = 40.0, curve = NPPulseShapeDefinition.CURVE_LINEAR)
        val tones = NPAudioEntrainmentParams(isochronicTonesHz = 40.0, shape = "Slow swell", shapeHash = NPPulseShapes.hash(swell))
        val shaped = protocol("Swell", NPModalityParams.AudioEntrainment(tones))
        val lib = library()
        lib.addUserPulseShape(swell)
        lib.save(shaped)
        lib.starts(shaped)
        assertIs<NPProtocolLibrary.ShapeResult.InUse>(lib.deleteUserPulseShape("Slow swell"))
        End.REFUSED.tell(lib, shaped)
        assertEquals(NPProtocolLibrary.ShapeResult.Deleted, lib.deleteUserPulseShape("Slow swell"), "nothing that ran names it")
    }

    // Once it is known.

    // @verifies SWR-UP-02 SWR-PL-03
    @Test fun the_record_goes_when_the_outcome_is_known_and_the_family_is_then_used_or_free() {
        for (end in End.entries) {
            val store = InMemoryKeyValueStore()
            val lib = library(store)
            lib.save(mine)
            lib.starts(mine)
            assertEquals(record(mine), store.pending(), "$end")

            end.tell(lib, mine)

            assertNull(store.pending(), "$end")
            assertEquals(end.used, lib.isUsed(mine), "$end")
            assertEquals(end.used, library(store).isUsed(mine), "$end: and after a restart")
            if (end.used) {
                assertIs<SaveResult.RefusedFamilyUsed>(lib.save(changed(mine)), "$end")
            } else {
                assertEquals(SaveResult.Saved, lib.save(changed(mine)), "$end")
                assertEquals(DeleteResult.Deleted, lib.delete(mine.id), "$end")
            }
        }
    }

    // @verifies SWR-UP-02 SWR-WO-02
    @Test fun the_record_is_the_familys_id_and_nothing_else_and_a_used_family_needs_none() {
        val lib = library()
        lib.save(mine)
        assertNull(kv.pending(), "nothing is recorded before a send")
        lib.starts(mine)
        assertEquals(record(mine), kv.pending())
        assertNull(kv.getString(NPProtocolLibrary.USED_FAMILIES_KEY), "the mark is not set")
        End.CONFIRMED.tell(lib, mine)

        lib.starts(mine)
        assertNull(kv.pending(), "a used protocol sent again: the mark is there already")
        End.REFUSED.tell(lib, mine)
        assertTrue(lib.isUsed(mine), "and is never cleared")
    }

    // @verifies SWR-UP-02
    @Test fun two_uploads_of_one_family_are_each_waited_for() {
        val lib = library()
        lib.save(mine)
        repeat(2) { lib.starts(mine) }

        End.REFUSED.tell(lib, mine)
        assertIs<SaveResult.RefusedFamilyUsed>(lib.save(changed(mine)), "the helmet may hold the other one")
        assertEquals(record(mine), kv.pending(), "and an app that ends now has not lost it")

        End.REFUSED.tell(lib, mine)
        assertNull(kv.pending())
        assertEquals(SaveResult.Saved, lib.save(changed(mine)))
    }

    // @verifies SWR-UP-02
    @Test fun an_outcome_of_an_upload_that_was_not_recorded_ends_no_other() {
        val lib = library()
        listOf(mine, other).forEach { lib.save(it) }
        lib.starts(mine)
        End.REFUSED.tell(lib, other)
        assertEquals(record(mine), kv.pending())
        lib.recordUploadResult(mine, sentHash = "h", helmetStatus = null, helmetHash = null, refusedBeforeSend = true)
        assertEquals(record(mine), kv.pending(), "a refusal decided before sending sent nothing")
    }

    // The app ends during the wait.

    // @verifies SWR-UP-02
    @Test fun an_app_that_ended_before_the_helmet_answered_marks_the_family_used_at_its_next_launch() {
        library().run { listOf(mine, other).forEach { save(it) }; starts(mine) }

        val next = library()
        assertTrue(next.isUsed(mine), "the helmet may hold it")
        assertFalse(next.isUsed(other))
        assertIs<SaveResult.RefusedFamilyUsed>(next.save(changed(mine)))
        next.assertAsSaved(mine)
        assertNull(kv.pending(), "settled once")
        assertTrue(library().isUsed(mine), "and for good")
    }

    // @verifies SWR-UP-02 SWR-WO-02
    @Test fun a_stored_record_with_anything_but_the_familys_id_is_not_trusted() {
        library().run { save(mine); save(other) }
        kv.putString(NPProtocolLibrary.PENDING_UPLOADS_KEY, """[{"familyId":"${mine.familyKey()}","sent":"2026-12-26"},{"familyId":"${other.familyKey()}"}]""")
        val lib = library()
        assertFalse(lib.isUsed(mine))
        assertTrue(lib.isUsed(other), "control: one with nothing else is")
    }

    // @verifies SWR-UP-02
    @Test fun a_launch_that_cannot_store_the_mark_opens_the_library_and_leaves_the_record_for_the_next() {
        library().run { save(mine); starts(mine) }
        val full = object : KeyValueStore by kv {
            override fun putString(key: String, value: String) = throw IllegalStateException("the disk is full")
        }
        val lib = library(full)
        assertTrue(lib.isUsed(mine))
        assertEquals(record(mine), kv.pending())
        lib.starts(mine)
        End.REFUSED.tell(lib, mine)
        assertEquals(record(mine), kv.pending(), "a later upload that failed says nothing of the one the record is of")
        assertTrue(library().isUsed(mine))
        assertNull(kv.pending())
    }

    // The app ended after the mark was stored and before the record was taken away.
    // @verifies SWR-UP-02 SWR-WO-02
    @Test fun a_record_left_beside_the_mark_goes_at_the_next_launch() {
        library().run { save(mine); starts(mine) }
        val left = assertNotNull(kv.pending())
        assertTrue(library().isUsed(mine))
        kv.putString(NPProtocolLibrary.PENDING_UPLOADS_KEY, left)
        assertTrue(library().isUsed(mine))
        assertNull(kv.pending())
    }

    // The desktop writes its whole store as one file. What it could not write stays in memory and is in the file after the next write that works.
    // @verifies SWR-UP-02
    @Test fun an_upload_that_cannot_be_recorded_is_not_begun_and_leaves_no_record_for_a_later_write_to_store() {
        for (waiting in listOf(null, other)) {
            val file = InMemoryKeyValueStore()
            var full = false
            val lib = library(object : KeyValueStore by file {
                override fun putString(key: String, value: String) {
                    file.putString(key, value)
                    if (full && key == NPProtocolLibrary.PENDING_UPLOADS_KEY) throw IllegalStateException("the disk is full")
                }
            })
            listOf(mine, other).forEach { lib.save(it) }
            waiting?.let { lib.starts(it) }
            full = true
            assertFails { lib.starts(mine) }
            assertEquals(waiting?.let(::record), file.pending())
            assertEquals(SaveResult.Saved, lib.save(changed(mine)), "nothing went out, so nothing is held")
            val next = library(file)
            assertFalse(next.isUsed(mine), "nor after a restart")
            assertEquals(waiting != null, next.isUsed(other))
        }
    }

    // @verifies SWR-UP-02
    @Test fun a_record_that_cannot_be_taken_away_does_not_hide_how_the_upload_ended() {
        val stuck = object : KeyValueStore by kv {
            override fun remove(key: String) = throw IllegalStateException("the disk is full")
        }
        val lib = library(stuck)
        lib.save(mine)
        lib.starts(mine)
        End.REFUSED.tell(lib, mine)
        assertEquals(SaveResult.Saved, lib.save(changed(mine)))
        assertTrue(library().isUsed(mine), "at worst the next launch marks it")
    }

    // The person's files, and state that comes from another install.

    // @verifies SWR-UP-02 SWR-WO-03
    @Test fun a_file_saved_during_the_wait_says_the_family_was_used_because_it_will_not_learn_the_outcome() {
        val lib = library()
        lib.save(mine)
        val composite = NPProtocolEntry.Composite(NPCompositeProtocol(name = "Both", layers = listOf(NPCompositeLayer("Mine")), familyId = UUID.randomUUID().toString()))
        lib.save(composite)
        for (sent in listOf(mine, composite)) {
            lib.starts(sent)
            assertEquals(2, assertNotNull(lib.exportAllScript()).split("used: true").size, "${sent.name}, and only it")
            assertFalse(lib.shareScript(sent).contains("used"), "a copy for someone else says nothing of it")
            End.REFUSED.tell(lib, sent)
            assertFalse(assertNotNull(lib.exportAllScript()).contains("used: true"), sent.name)
        }
    }

    // @verifies SWR-UP-02 SWR-WO-03
    @Test fun a_file_opened_during_the_wait_marks_for_good_only_what_it_says_was_used() {
        val used = library(InMemoryKeyValueStore()).run { save(mine); End.CONFIRMED.tell(this, mine); assertNotNull(exportAllScript()) }
        val twin = NPProtocolEntry.Single(mine.protocol.copy(id = UUID.randomUUID(), name = "Twin", familyId = UUID.randomUUID().toString()))
        val unused = library(InMemoryKeyValueStore()).run { save(twin); assertNotNull(exportAllScript()) }

        val lib = library()
        lib.save(mine)
        assertEquals(lib.contentHash(mine), lib.contentHash(twin), "control: the same content")
        lib.starts(mine)
        lib.openScript(unused)
        End.REFUSED.tell(lib, mine)
        assertFalse(lib.isUsed(twin), "the helmet refused it, so nothing with this content has been used")

        lib.starts(mine)
        assertEquals(1, lib.openScript(used).refused, "not written over what was sent")
        End.REFUSED.tell(lib, mine)
        assertTrue(lib.isUsed(mine), "the file says it was used elsewhere, and an import never loses that")
    }

    // @verifies SWR-UP-02 SWR-MG-01
    @Test fun a_move_or_a_backup_made_during_the_wait_carries_the_record_and_the_family_is_used_where_it_is_restored() {
        library().run { save(mine); starts(mine) }
        val lists = NppsCore.migration(buildJsonObject { put("op", "itemKeys") })
        val phone = InMemoryKeyValueStore()
        val there = library(phone)
        lists["carried"]!!.jsonObject["protocols"]!!.jsonArray.map { it.jsonPrimitive.content }
            .forEach { key -> kv.getString(key)?.let { phone.putString(key, it) } }
        there.reloadFromStorage()

        assertTrue(there.isUsed(mine), "the helmet may hold it, and this install will not learn")
        assertNull(phone.pending())
    }

    // @verifies SWR-UP-02
    @Test fun a_restore_during_the_wait_does_not_lose_the_record_of_this_installs_own_upload() {
        val lib = library()
        lib.save(mine)
        lib.starts(mine)
        kv.remove(NPProtocolLibrary.PENDING_UPLOADS_KEY) // the restore put another library's state in its place
        lib.reloadFromStorage()
        assertEquals(record(mine), kv.pending())
        End.REFUSED.tell(lib, mine)
        assertNull(kv.pending())
        assertFalse(lib.isUsed(mine), "it was waited for all along")
    }

    // @verifies SWR-UP-02 SWR-MG-01
    @Test fun a_record_that_a_restore_brings_during_the_wait_is_not_taken_for_this_installs_own_upload() {
        val lib = library()
        listOf(mine, other).forEach { lib.save(it) }
        lib.starts(mine)
        kv.putString(NPProtocolLibrary.PENDING_UPLOADS_KEY, record(other))
        lib.reloadFromStorage()
        assertTrue(lib.isUsed(other), "a helmet may hold it, and this install will not learn")
        assertFalse(lib.isUsed(mine), "it is still waited for")
        assertEquals(record(mine), kv.pending())
        End.REFUSED.tell(lib, mine)
        assertFalse(lib.isUsed(mine))
        assertNull(kv.pending())
    }

    // Behind the presence gate. The library cannot be read or written while it is locked.

    /** An install whose held-change record exists: its first unlock makes the gated key, and the second the record. */
    private fun install() = PresenceInstall(deviceTier = { EncryptedKeyValueStore.deviceTierKeys() }) { EncryptedKeyValueStore.uhdrKeys() }.also { install ->
        repeat(2) { install.Run().run { held().listen(); unlock(); library(this).run { save(mine); save(other) }; lock.lock() } }
        check(install.host.getString(HeldChanges.RECORD_KEY) != null)
    }

    private fun library(run: PresenceInstall.Run, held: HeldChanges? = null) = NPProtocolLibrary(run.kv, lock = run.lock, heldChanges = held)

    /** One run of the app with its library, unlocked; [recorded] unless the held-change record is left out, as when every slot of it is taken. */
    private fun PresenceInstall.start(recorded: Boolean = true): Pair<PresenceInstall.Run, NPProtocolLibrary> = Run().let { run ->
        val held = run.held().also { it.listen() }
        run to library(run, held.takeIf { recorded }).also { run.unlock() }
    }

    // @verifies SWR-UP-02 REQ-PRES-01#a REQ-PRES-05
    @Test fun the_record_is_sealed_and_what_was_read_of_it_is_dropped_at_a_lock() {
        val install = install()
        val (run, lib) = install.start()
        lib.starts(mine)
        assertEquals(record(mine), run.kv.pending())
        assertFalse(assertNotNull(install.host.getString(NPProtocolLibrary.PENDING_UPLOADS_KEY)).contains(mine.familyKey()))
        run.lock.lock()
        assertNull(run.kv.pending(), "readable only once the person is present")
        assertEquals(mine.id, lib.entryToEdit(mine)?.id, "a locked library decides from nothing it had read, as with the used mark")
    }

    // @verifies SWR-UP-02 REQ-PRES-01#b REQ-PRES-01#d
    @Test fun a_lock_and_an_unlock_during_the_wait_are_not_taken_for_an_app_that_ended() {
        val (run, lib) = install().start()
        lib.starts(mine)
        run.lock.lock()
        run.unlock()
        assertFalse(lib.isUsed(mine), "it is still waited for")
        assertIs<SaveResult.RefusedFamilyUsed>(lib.save(changed(mine)))
        End.REFUSED.tell(lib, mine)
        assertFalse(lib.isUsed(mine))
        assertNull(run.kv.pending())
    }

    // @verifies SWR-UP-02 REQ-PRES-01#b
    @Test fun an_outcome_that_comes_while_locked_is_applied_at_the_unlock() {
        for (end in End.entries) for (recorded in listOf(true, false)) {
            val (run, lib) = install().start(recorded)
            lib.starts(mine)
            assertEquals(record(mine), run.kv.pending(), "control: it was recorded")
            run.lock.lock()
            end.tell(lib, mine)
            run.unlock()
            assertEquals(end.used, lib.isUsed(mine), "$end, $recorded")
            assertNull(run.kv.pending(), "$end, $recorded")
            assertFalse(lib.isUsed(other), "$end, $recorded")
        }
    }

    // The process ended after the outcome and before the unlock. What was held on disk is applied before the record is taken for unknown.
    // @verifies SWR-UP-02 REQ-PRES-12#a
    @Test fun an_outcome_that_came_while_locked_survives_the_end_of_the_app() {
        for (end in End.entries) {
            val install = install()
            install.start().let { (run, lib) ->
                lib.starts(mine)
                assertEquals(record(mine), run.kv.pending(), "control: it was recorded")
                run.lock.lock()
                end.tell(lib, mine)
            }
            val (run, next) = install.start()
            assertEquals(end.used, next.isUsed(mine), "$end")
            assertNull(run.kv.pending(), "$end")
        }
    }

    // @verifies SWR-UP-02
    @Test fun an_app_that_ended_locked_before_the_outcome_marks_the_family_used_at_the_next_unlock() {
        val install = install()
        install.start().let { (run, lib) -> lib.starts(mine); run.lock.lock() }
        assertTrue(install.start().second.isUsed(mine))
        // One of two uploads of the family had failed: the other may be on the helmet.
        install.start().let { (run, lib) -> repeat(2) { lib.starts(other) }; run.lock.lock(); End.REFUSED.tell(lib, other) }
        assertTrue(install.start().second.isUsed(other))
    }

    // The gated key can go away while the app still counts as unlocked. A value can then still be removed, but not written.
    // @verifies SWR-UP-02
    @Test fun the_record_stays_when_the_mark_could_not_be_stored() {
        val install = install()
        val run = install.Run()
        var gone = false
        val lib = NPProtocolLibrary(object : KeyValueStore by run.kv {
            override fun putString(key: String, value: String) =
                if (gone) throw SecretKeyUnavailableException("the key went away") else run.kv.putString(key, value)
        }, lock = run.lock)
        run.unlock()
        lib.starts(mine)
        gone = true
        repeat(2) { End.CONFIRMED.tell(lib, mine) }
        assertTrue(install.start().second.isUsed(mine), "one of the two is there whenever the app ends")
    }

    // @verifies SWR-UP-02 REQ-PRES-01#b
    @Test fun nothing_is_begun_while_locked() {
        val install = install()
        val (run, lib) = install.start()
        run.lock.lock()
        assertFails { lib.starts(mine) }
        assertNull(install.host.getString(NPProtocolLibrary.PENDING_UPLOADS_KEY))
        run.unlock()
        assertFalse(lib.isUsed(mine))
        assertEquals(SaveResult.Saved, lib.save(changed(mine)))
    }
}
