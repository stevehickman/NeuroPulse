package life.neurone.core.profile

import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.put
import kotlinx.serialization.json.putJsonObject
import life.neurone.core.analytics.AnalyticsBackend
import life.neurone.core.analytics.ResearchAnalyticsGate
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.InMemoryKeyValueStore
import life.neurone.core.consent.ConsentStore
import life.neurone.core.npps.NppsCore
import life.neurone.core.protocol.NPLimitsStore
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNull

/**
 * The withdrawal records a migration carries on an install that holds several people (`SWR-MG-04`; `NP-SW-001` `REQ-SW03-47` (a)):
 * each person's under their profile, merged by the core person by person, applied to that person whoever is open, and read back as
 * written (`SWR-MG-08`), as the restore's `wlocal`, `applied` and `verify` steps do (`migration_flow.rs`).
 */
class ProfileConsentMigrationTests {
    private val ann = "6f1d3c2a-0b7e-4d52-9a18-2c4e5f607a81"
    private val bo = "0c9e8d7f-1a2b-4c3d-8e5f-6a7b8c9d0e1f"
    private val mark = "2026-03-01#000001"
    private val keys = EncryptedKeyValueStore.perPersonKeys()

    private object Silent : AnalyticsBackend {
        override fun configure() = Unit
        override fun reset() = Unit
        override fun track(event: String, properties: Map<String, String>) = Unit
    }

    /** An install that holds Ann and Bo, with Ann open, and its withdrawal item as the app builds it. */
    private inner class Install {
        val base = InMemoryKeyValueStore().apply {
            putString(NPLimitsStore.PROFILES_KEY, """[{"id":"$ann","name":"Ann"},{"id":"$bo","name":"Bo"}]""")
            putString(NPLimitsStore.ACTIVE_PROFILE_KEY, ann)
        }
        val open = OpenProfile(null) { OpenProfile.persistedActive(base) }
        val view = ProfileScopedKeyValueStore(base, keys) { open.whose }
        val openConsent = ConsentStore(view, ResearchAnalyticsGate(view, Silent))
        fun consentOf(id: String) = ConsentStore(view.pinnedTo(id), ResearchAnalyticsGate(view.pinnedTo(id), Silent))
        val item = ProfileConsentMigrationAdapter(view, open, openConsent, ::consentOf) { OpenProfile.profileIds(base) }
    }

    /** The restore's handling of the item: the core merges this install's read with the bundle's, the app applies it, and reads it back. */
    private fun restore(i: Install, incoming: JsonObject) {
        val merged = NppsCore.migration(buildJsonObject {
            put("op", "mergeWithdrawal")
            put("local", i.item.export())
            put("incoming", incoming)
        })
        i.item.import(merged)
        assertEquals(merged, i.item.export(), "the item reads back as written")
    }

    // @verifies REQ-SW03-47#a
    // @verifies SWR-MG-08
    @Test
    fun eachPersonsWithdrawalsTravelUnderTheirProfileAndReachThatPersonAlone() {
        val i = Install()
        assertEquals(setOf(ann, bo), i.item.export().jsonObject["profiles"]!!.jsonObject.keys, "every profile the install holds is named")
        restore(i, buildJsonObject { putJsonObject("profiles") { putJsonObject(bo) { put("blanketConsentWithdrawnAt", mark) } } })
        assertEquals(mark, i.consentOf(bo).researchConsent.blanketConsentWithdrawnAt, "Bo's withdrawal is Bo's")
        assertNull(i.openConsent.researchConsent.blanketConsentWithdrawnAt, "and not Ann's, who is open")
        assertNull(i.consentOf(ann).researchConsent.blanketConsentWithdrawnAt)
    }

    // @verifies REQ-SW03-47#f
    // @verifies SWR-MG-04
    @Test
    fun aWithdrawalStateFromBeforeProfilesReachesEveryProfileTheInstallHolds() {
        val i = Install()
        restore(i, buildJsonObject { put("blanketConsentWithdrawnAt", mark) })
        assertEquals(mark, i.openConsent.researchConsent.blanketConsentWithdrawnAt)
        assertEquals(mark, i.consentOf(bo).researchConsent.blanketConsentWithdrawnAt)
    }

    // @verifies SWR-MG-08
    @Test
    fun aBundleThatNamesAPersonThisInstallDoesNotHoldReadsBackAsWritten() {
        val i = Install()
        val stranger = "1b2c3d4e-5f60-4a7b-8c9d-0e1f2a3b4c5d"
        restore(i, buildJsonObject {
            putJsonObject("profiles") {
                putJsonObject(stranger) { put("contactConsentWithdrawnAt", mark) }
                putJsonObject("someone who withdrew nothing") { putJsonObject("studyWithdrawals") {} }
            }
        })
        assertEquals(setOf(ann, bo, stranger), i.item.export().jsonObject["profiles"]!!.jsonObject.keys)
    }
}
