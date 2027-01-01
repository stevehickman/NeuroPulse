package life.neurone.core.consent

import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.common.PresenceInstall
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.npps.NppsCore
import life.neurone.core.protocol.NPModalityType
import life.neurone.core.protocol.NPProtocolLibrary
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertFalse
import kotlin.test.assertNull
import kotlin.test.assertTrue

/** One treatment consent for every modality, in general or modality by modality (`NP-SW-001` `SWR-TC-01`, `SWR-TC-02`). */
class TreatmentConsentStoreTests {

    private fun store(kv: InMemoryKeyValueStore = InMemoryKeyValueStore()) = TreatmentConsentStore(kv, today = { "2026-12-03" })

    // @verifies SWR-TC-01#b
    @Test fun consent_in_general_covers_every_modality() {
        val s = store()
        assertFalse(s.hasDecided)
        assertTrue(NPModalityType.entries.none { s.isConsented(it) }, "nothing is consented before a decision")
        assertTrue(s.record(all = true, modalities = emptySet()))
        assertTrue(s.consentedToAll)
        assertTrue(NPModalityType.entries.all { s.isConsented(it) })
        assertEquals(emptyList(), s.missing(NPModalityType.entries))
    }

    // @verifies SWR-TC-01#b
    @Test fun consent_modality_by_modality_covers_only_those_chosen() {
        val s = store()
        s.record(all = false, modalities = setOf(NPModalityType.PBM_TRANSCRANIAL, NPModalityType.AUDIO_ENTRAINMENT))
        assertTrue(s.isConsented(NPModalityType.PBM_TRANSCRANIAL))
        assertTrue(s.isConsented(NPModalityType.AUDIO_ENTRAINMENT))
        assertFalse(s.isConsented(NPModalityType.VISUAL_STIMULATION))
        assertFalse(s.consentedToAll)
        assertEquals(
            listOf(NPModalityType.TDCS, NPModalityType.VISUAL_STIMULATION),
            s.missing(listOf(NPModalityType.TDCS, NPModalityType.PBM_TRANSCRANIAL, NPModalityType.VISUAL_STIMULATION, NPModalityType.TDCS)),
            "the missing ones, in the order asked, each once",
        )
    }

    // @verifies SWR-TC-01#c
    @Test fun a_new_decision_replaces_the_earlier_one_whole() {
        val kv = InMemoryKeyValueStore()
        val s = store(kv)
        s.record(all = true, modalities = emptySet())
        s.record(all = false, modalities = setOf(NPModalityType.TDCS))
        assertFalse(s.consentedToAll)
        assertTrue(s.isConsented(NPModalityType.TDCS))
        assertFalse(s.isConsented(NPModalityType.BES_TACS))
        val reread = store(kv)
        assertEquals(setOf("tdcs"), reread.consent!!.modalities, "what is read back is the last decision")
        assertEquals("2026-12-03", reread.consent!!.decidedOn)
    }

    // @verifies SWR-TC-01#d
    @Test fun withdrawing_one_modality_from_a_general_consent_keeps_every_other() {
        val s = store()
        s.record(all = true, modalities = emptySet())
        s.withdraw(NPModalityType.VISUAL_STIMULATION)
        assertFalse(s.isConsented(NPModalityType.VISUAL_STIMULATION))
        assertFalse(s.consentedToAll)
        assertTrue(NPModalityType.entries.filter { it != NPModalityType.VISUAL_STIMULATION }.all { s.isConsented(it) })
        s.withdrawAll()
        assertTrue(NPModalityType.entries.none { s.isConsented(it) })
        assertTrue(s.hasDecided, "withdrawing everything is a decision, not \"never asked\"")
    }

    // @verifies SWR-TC-02#c
    @Test fun a_consent_given_to_other_wording_admits_nothing() {
        val kv = InMemoryKeyValueStore()
        kv.putString(TreatmentConsentStore.KEY, """{"all":true,"modalities":[],"wordingVersion":0,"decidedOn":"2026-01-01"}""")
        val s = store(kv)
        assertNull(s.consent)
        assertFalse(s.hasDecided)
        assertFalse(s.isConsented(NPModalityType.PBM_TRANSCRANIAL))
    }

    // @verifies SWR-TC-02#c
    @Test fun an_unreadable_record_admits_nothing() {
        val kv = InMemoryKeyValueStore()
        kv.putString(TreatmentConsentStore.KEY, "not json")
        assertFalse(store(kv).isConsented(NPModalityType.PBM_TRANSCRANIAL))
    }

    private fun installWithGeneralConsent(): PresenceInstall = PresenceInstall { setOf(TreatmentConsentStore.KEY) }.also { install ->
        val run = install.Run()
        run.unlock()
        check(TreatmentConsentStore(run.kv, run.lock).record(all = true, modalities = emptySet()))
        run.lock.lock()
    }

    // @verifies SWR-TC-02#b
    @Test fun while_locked_nothing_reads_as_consented_and_a_grant_is_refused() {
        val install = installWithGeneralConsent()
        val run = install.Run() // a cold start: locked
        val s = TreatmentConsentStore(run.kv, run.lock)
        assertFalse(s.isReadable)
        assertFalse(s.isConsented(NPModalityType.PBM_TRANSCRANIAL), "locked: nothing is consented")
        assertFalse(s.record(all = false, modalities = setOf(NPModalityType.TDCS)), "a grant is refused while locked")
        run.unlock()
        assertTrue(s.consentedToAll, "the sealed consent is read at the unlock, untouched by the refused grant")
    }

    // @verifies SWR-TC-01#d
    @Test fun a_withdrawal_made_while_locked_is_applied_at_the_unlock() {
        val install = installWithGeneralConsent()
        val run = install.Run()
        val s = TreatmentConsentStore(run.kv, run.lock)
        s.withdraw(NPModalityType.TDCS)
        run.unlock()
        assertFalse(s.isConsented(NPModalityType.TDCS), "the withdrawal was held, not lost")
        assertTrue(s.isConsented(NPModalityType.BES_TACS))
        run.lock.lock()
        val next = install.Run()
        next.unlock()
        assertFalse(TreatmentConsentStore(next.kv, next.lock).isConsented(NPModalityType.TDCS), "and it was written")
    }

    // @verifies SWR-TC-02#a
    @Test fun the_record_is_sealed_under_the_presence_gate() {
        val install = installWithGeneralConsent()
        val raw = install.host.getString(TreatmentConsentStore.KEY)
        assertTrue(raw == null || !raw.contains("\"all\""), "the host's store does not hold the decision in the clear")
    }

    // The EEG biometric-data consent is about recording brain activity, not about being stimulated, and stays apart (SWR-TC-01 (f)).
    // @verifies SWR-TC-01#f
    @Test fun the_eeg_data_consent_and_the_treatment_consent_are_independent() {
        val kv = InMemoryKeyValueStore()
        val s = store(kv)
        s.record(all = true, modalities = emptySet())
        assertFalse(kv.getBoolean(NPProtocolLibrary.BIPA_ACCEPTED_KEY), "consenting to treatment grants no EEG data consent")
        s.withdrawAll()
        kv.putBoolean(NPProtocolLibrary.BIPA_ACCEPTED_KEY, true)
        assertFalse(store(kv).isConsented(NPModalityType.EEG_NEUROFEEDBACK), "the EEG data consent grants no treatment consent")
    }

    // A consent is never carried to a new device by key (the consent list, issue #569), and it is sealed like every consent.
    // @verifies SWR-TC-02#d
    @Test fun the_record_is_in_the_consent_list_sealed_and_never_carried() {
        val lists = NppsCore.migration(buildJsonObject { put("op", "itemKeys") })
        val consent = lists["consent"]!!.jsonArray.map { it.jsonPrimitive.content }
        val carried = lists["carried"]!!.jsonObject.values.flatMap { v -> v.jsonArray.map { it.jsonPrimitive.content } }
        assertTrue(TreatmentConsentStore.KEY in consent)
        assertFalse(TreatmentConsentStore.KEY in carried)
        assertTrue(TreatmentConsentStore.KEY in EncryptedKeyValueStore.uhdrKeys(), "sealed at rest as UHDR")
    }
}
