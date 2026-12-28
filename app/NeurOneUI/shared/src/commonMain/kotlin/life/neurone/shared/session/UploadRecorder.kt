package life.neurone.shared.session

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.launch
import life.neurone.core.models.HelmetRefusalCause
import life.neurone.core.models.UploadVerdict
import life.neurone.core.protocol.NPProtocolEntry
import life.neurone.core.protocol.NPProtocolLibrary
import life.neurone.core.protocol.familyKey
import life.neurone.shared.ble.NeurOneGattManager

/**
 * Waits for the helmet's answer to an upload, records how the upload ended (`SWR-UP-02`), and holds what the person is then to be told.
 * It runs in the app's own [scope] and not a screen's: before the helmet answers, the person may open another tab, turn the phone, hand it
 * to someone else or lock it, and the helmet may hold the protocol all the same.
 *
 * The used flag goes into the install's library whoever is open by then, because it names nobody (`SWR-WO-02`), and a locked library keeps
 * it for the unlock (`REQ-PRES-01` (b)). What is to be told is for the person who sent the protocol alone: it is in memory only, and goes
 * when another profile is opened (`REQ-SW03-47`) or the presence gate locks (`REQ-PRES-01` (d)).
 *
 * If the app ends before the helmet answers, this never runs: the library recorded the upload before its first byte went out, and its next
 * launch takes that for an outcome that stays unknown (`NPProtocolLibrary.uploadStarting`).
 */
class UploadRecorder(
    private val scope: CoroutineScope,
    private val uploader: ProtocolUploader,
    private val library: () -> NPProtocolLibrary,
    /** The open profile's id; null while none is open or the presence gate is locked. */
    private val openProfile: () -> String?,
) {
    /** How the upload last sent ended, to be told once. Not a data class: two uploads that end alike are told of twice. */
    class Notice internal constructor(val outcome: ProgrammingOutcome)

    private val toTell = MutableStateFlow<Notice?>(null)

    /** What the Session tab has still to tell the person, or null. It stays until [told], so it waits for a person on another tab. */
    val notice: StateFlow<Notice?> = toTell

    /** An [upload] whose answer is still waited for: its family's ID and the hash of its bytes, and nothing else of the protocol. */
    private class Wait(val family: String, val sentHash: String, val upload: NeurOneGattManager.Upload)

    private val waits = mutableListOf<Wait>()

    /** The upload last sent, by the hash of its bytes. */
    private var lastSent: String? = null

    /** The profile that sent it, while its person may still be told how it ended. */
    private var lastSender: String? = null

    /**
     * Follow the [upload] of [entry] whose bytes hash to [sentHash]. [sender] is the profile that was open when the protocol was chosen. A
     * refusal is told whatever the protocol was sent for; that it is stored, only of one for use without a phone ([autonomous]). What was
     * still to be told of the upload before goes: the messages name no protocol, and "Nothing will run" would be taken for this one.
     */
    fun follow(entry: NPProtocolEntry, sentHash: String, upload: NeurOneGattManager.Upload, autonomous: Boolean, sender: String?) {
        // The wait can outlast a lock, through which nothing of the protocol may be held (REQ-PRES-01 (d)), so it does not keep the entry.
        val wait = Wait(entry.familyKey(), sentHash, upload)
        waits += wait
        lastSent = sentHash
        lastSender = sender
        toTell.value = null
        scope.launch {
            val report = uploader.verify(sentHash, upload)
            // The helmet keeps one report, of the last bytes it received. Once another protocol has been sent, a report of other bytes is
            // about that one and does not answer this upload.
            val answered = report.helmetStatus != null && (lastSent == sentHash || report.helmetHash == sentHash)
            val verdict = if (answered) report else unanswered(wait)
            // An erase may have had it recorded already ([settle]).
            if (waits.remove(wait)) record(wait, verdict)

            if (lastSent != sentHash || lastSender == null || lastSender != openProfile()) return@launch
            // The "sent" message was true when it was shown; this is what the helmet then decided, whatever its reason. A final answer for
            // other bytes says nothing about this upload: the helmet may hold something else. A refusal with no cause is the link's.
            val cause = verdict.causeFor(sentHash) ?: HelmetRefusalCause.OTHER.takeIf { verdict.helmetStatus == REFUSED }
            if (cause != null || autonomous) toTell.value = Notice(ProgrammingOutcome.of(cause))
        }
    }

    /**
     * How an upload stands that the helmet has not answered. The helmet may hold it, unless the link refused a write of it: then it does not,
     * and the upload is a refused one, for the used mark as for what the person is told (`REQ-SW03-31` (a)).
     */
    private fun unanswered(wait: Wait) = UploadVerdict(REFUSED.takeIf { wait.upload.writeRefused }, helmetHash = null, helmetRefusal = null)

    private fun record(wait: Wait, verdict: UploadVerdict) {
        library().recordUploadResult(wait.family, wait.sentHash, verdict.helmetStatus, verdict.helmetHash, verdict.helmetRefusal)
    }

    /**
     * Record every upload still waited for as it stands, now and not when the helmet answers. An erase does this before it empties the store: a
     * computer's run goes on until the person closes the app, and would write the outcome into it (`SWR-MG-17` (c)). If the erase is given
     * up or fails, the record stands, and what the helmet decides is still told.
     */
    fun settle() {
        waits.forEach { record(it, unanswered(it)) }
        waits.clear()
    }

    /** The person has been told [notice]. */
    fun told(notice: Notice) {
        toTell.compareAndSet(notice, null)
    }

    /** Whose profile is open may have changed, or is not known while locked: what is to be told stays only for the person who sent the protocol. */
    fun keepNoticeForItsPerson() {
        if (lastSender == openProfile()) return
        lastSender = null
        toTell.value = null
    }

    private companion object {
        /** A refused upload, as the library's upload rule is told of one ([NPProtocolLibrary.recordUploadResult]). */
        const val REFUSED = "refused"
    }
}
