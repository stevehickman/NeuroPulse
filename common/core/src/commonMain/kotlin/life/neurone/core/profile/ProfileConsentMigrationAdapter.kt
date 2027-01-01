package life.neurone.core.profile

import kotlinx.serialization.json.JsonElement
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.put
import life.neurone.core.consent.ConsentStore
import life.neurone.core.migration.MigrationItemStore
import life.neurone.core.npps.NppsCore
import life.neurone.core.protocol.PersistedKeys

/**
 * Consent in a bundle on an install that holds several people (`SWR-MG-04`; `NP-SW-001` `REQ-SW03-47` (a)): the withdrawal records of
 * each person, under their profile, and nothing else. **Grants are never carried** (ruling, issue #569), as before; what changes is that
 * each person's withdrawals are their own, so the item is `{"profiles": {id: withdrawalState}}` and the core merges it person by person
 * (`mergeWithdrawal`). A restore applies each person's merged withdrawals to that person's consent, whoever is open: one person's
 * withdrawal never reaches another, and a restore onto a new device puts each back on the profile it came from, which the same bundle
 * brings (`limitsProfiles`), whatever profile was open while it ran.
 *
 * A person is read and written through their own consent store: the open person's is [openConsent], so their screens show the change at
 * once and a withdrawal that switches a grant off tears down what follows from it as it always does (the analytics ID queued for
 * erasure, the portal token forgotten); any other person's is [consentOf], whose own analytics identity and portal token are theirs.
 *
 * **Every profile the install holds is named, whatever it withdraws**, each in the core's merged form, and so is anyone else who holds a
 * withdrawal record. The core keeps every person this side names and adds a person only the bundle names when they withdraw something,
 * which is when the install comes to hold their record, so the item reads back as written (`SWR-MG-08`).
 *
 * A state with no `profiles` is one from before profiles existed (an older bundle): it belongs to no one profile, so, as on the upgrade
 * that introduced profiles (`REQ-SW03-47` (f)), the core applies it to every person named, which is every profile the install holds
 * once the bundle's own profiles are written (`limitsProfiles` is applied before `withdrawalState`). Handed one directly, [import]
 * applies it to every profile the install holds.
 */
class ProfileConsentMigrationAdapter(
    private val view: ProfileScopedKeyValueStore,
    private val open: OpenProfile,
    private val openConsent: ConsentStore,
    private val consentOf: (String) -> ConsentStore,
    /** The profiles the install holds now, for a state from before profiles. */
    private val profileIds: () -> List<String>,
) : MigrationItemStore {
    override val item: String = "withdrawalState"

    override fun export(): JsonElement = buildJsonObject {
        put("profiles", JsonObject(people().associateWith { id -> canonical(storeFor(id).exportWithdrawals()) }))
    }

    override fun import(value: JsonElement) {
        val people = value.jsonObject["profiles"] as? JsonObject
        if (people == null) {
            profileIds().forEach { id -> storeFor(id).applyWithdrawals(value) }
            return
        }
        people.forEach { (id, state) -> storeFor(id).applyWithdrawals(state) }
    }

    /** Nothing: a user's clear forgets every key the lists name, consent with them (`SWR-MG-09`). */
    override fun clear() = Unit

    /** Every profile the install holds, and anyone else who holds a research consent, study withdrawal or participation entry. */
    private fun people(): List<String> =
        (profileIds() + listOf(ConsentStore.RESEARCH_KEY, ConsentStore.STUDY_WITHDRAWALS_KEY, PersistedKeys.PARTICIPATION_KEY)
            .flatMap { view.profilesHolding(it) }).distinct().sorted()

    private fun storeFor(id: String): ConsentStore = if (open.id == id) openConsent else consentOf(id)

    /** [state] in the core's merged form: every time, null when never withdrawn, and every list by id. */
    private fun canonical(state: JsonObject): JsonObject =
        NppsCore.migration(buildJsonObject {
            put("op", "mergeWithdrawal")
            put("local", state)
            put("incoming", JsonObject(emptyMap()))
        })
}
