package life.neurone.shared

import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.profile.OpenProfile
import life.neurone.core.profile.ProfileScopedKeyValueStore
import life.neurone.core.profile.Whose
import life.neurone.core.protocol.NPLimitsStore

/**
 * This install's host store as the person whose profile is open sees it (`NP-SW-001` `REQ-SW03-47` (a)): a per-person key reads and
 * writes that person's own entry, as the app's stores do, and every other key is the install's. For a test over a host store that is not
 * sealed, to read what the app kept for the person.
 */
fun KeyValueStore.person(): KeyValueStore =
    ProfileScopedKeyValueStore(this, EncryptedKeyValueStore.perPersonKeys()) {
        OpenProfile.persistedActive(this)?.let { Whose.Profile(it) } ?: Whose.Nobody
    }

/**
 * Keep [answers] for this install's person, as a returning person's state (`REQ-SW03-47` (a)): the install is given its first profile,
 * opened, as the app gives one ([NPLimitsStore.openFirstProfile]), unless it holds one already, and each answer is written for the profile
 * that is open. For a host store that is not sealed, before the app starts over it.
 */
fun <T : KeyValueStore> T.forThePerson(answers: KeyValueStore.() -> Unit): T {
    NPLimitsStore.openFirstProfile(this)
    person().answers()
    return this
}
