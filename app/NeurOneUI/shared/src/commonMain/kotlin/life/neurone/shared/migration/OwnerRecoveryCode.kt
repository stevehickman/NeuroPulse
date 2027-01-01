package life.neurone.shared.migration

import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.NonCancellable
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.withContext
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.buildJsonObject
import kotlinx.serialization.json.int
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.put
import life.neurone.core.common.EncryptedKeyValueStore
import life.neurone.core.common.KeyValueStore
import life.neurone.core.data.BundleKey
import life.neurone.core.data.BundleKeyDerivation
import life.neurone.core.data.BundleKeyMethod
import life.neurone.core.data.KeptKeySealer
import life.neurone.core.data.NewRecoveryCode
import life.neurone.core.data.RandomSource
import life.neurone.core.data.SystemRandomSource

// The warranty owner's recovery code (REQ-SHDR-10 (q)): made for the owner's own bundle, shown once, never kept. What is kept is the key
// made from it, sealed by the core under the owner's own key, so a later run can seal the owner's bundle without asking for the code again.

/** Where the owner's recovery code stands on the warranty owner's page. */
sealed interface OwnerCodeStep {
    data object Idle : OwnerCodeStep
    data class ShowCode(val code: String) : OwnerCodeStep
    data object Working : OwnerCodeStep
    data object Failed : OwnerCodeStep
}

class OwnerRecoveryCode(
    private val keys: KeyValueStore,
    private val sealer: KeptKeySealer?,
    private val keptSealed: () -> Boolean,
    private val random: RandomSource = SystemRandomSource,
) {
    /** The kept key and the derivation it was made under, for the run that writes the owner's bundle. The caller destroys [key]. */
    class OwnerKey(val kdf: JsonObject, val key: BundleKey)

    private class Kept(val kdf: JsonObject, val sealed: String)

    private val _step = MutableStateFlow<OwnerCodeStep>(OwnerCodeStep.Idle)
    val step: StateFlow<OwnerCodeStep> = _step.asStateFlow()
    private var pending: NewRecoveryCode? = null

    /** Whether this run can keep the owner's key sealed. Where it cannot, no code is offered, since nothing would be kept for it. */
    val isAvailable: Boolean get() = sealer != null && keptSealed()

    /** Whether a code has been made. False while the owner has not logged in, since the owner's keys then read as absent. */
    val isMade: Boolean get() = isAvailable && readKept() != null

    /** Make a new code and show it. Nothing is kept until [confirmSaved]. */
    fun make() {
        if (!isAvailable || _step.value is OwnerCodeStep.Working) return
        discard()
        val code = BundleKeyDerivation.newRecoveryCode(random)
        pending = code
        _step.value = OwnerCodeStep.ShowCode(code.text)
    }

    /**
     * The owner has saved the code: keep the key made from it, and the code no longer. The code is taken here, on the caller's thread, so a
     * [abandon] as the page closes cannot destroy it under the slow derivation (Argon2id), which runs off that thread and to its end. Only the
     * derivation leaves that thread: the seal may create the owner's key, and two threads creating it at once would each seal under their own.
     */
    suspend fun confirmSaved() {
        val code = pending ?: return
        pending = null
        _step.value = OwnerCodeStep.Working
        withContext(NonCancellable) {
            _step.value = if (keep(code)) OwnerCodeStep.Idle else OwnerCodeStep.Failed
        }
    }

    /**
     * The code shown went away without the owner cancelling it: the app locked, or the page was replaced or drawn again. The owner may
     * have written it down, so the page then says that it opens nothing, and an earlier code is not taken for it.
     */
    fun abandon() {
        if (pending == null) return
        discard()
        _step.value = OwnerCodeStep.Failed
    }

    /** The owner cancelled: the code shown is destroyed, and an earlier one still stands. A code already being kept is not stopped. */
    fun discard() {
        pending?.secret?.destroy()
        pending = null
        if (_step.value !is OwnerCodeStep.Working) _step.value = OwnerCodeStep.Idle
    }

    /** The kept key, unsealed into a new handle. Null when no code was made or the owner has not logged in. */
    fun openKey(): OwnerKey? {
        val s = sealer ?: return null
        val kept = readKept() ?: return null
        return s.openKept(NAME, kept.sealed)?.let { OwnerKey(kept.kdf, it) }
    }

    /** False, with any earlier key left in place, when this run cannot seal or store one. */
    private suspend fun keep(code: NewRecoveryCode): Boolean = runCatching {
        val kdf = BundleKeyDerivation.newKdf(BundleKeyMethod.RECOVERY_CODE, random)
        val key = try { withContext(Dispatchers.Default) { BundleKeyDerivation.deriveKey(code.secret, kdf) } } finally { code.secret.destroy() }
        val s = sealer?.takeIf { isAvailable }
        if (s == null) { key.destroy(); return@runCatching false }
        val sealed = try { s.sealKept(NAME, key) } finally { key.destroy() } ?: return@runCatching false
        keys.putString(NAME, buildJsonObject {
            put("v", RECORD_VERSION); put("method", BundleKeyMethod.RECOVERY_CODE.wire); put("kdf", kdf); put("key", sealed)
        }.toString())
        true
    }.getOrDefault(false)

    private fun readKept(): Kept? = runCatching {
        val o = Json.parseToJsonElement(keys.getString(NAME)!!).jsonObject
        if (o["v"]!!.jsonPrimitive.int != RECORD_VERSION) return@runCatching null
        if (o["method"]!!.jsonPrimitive.content != BundleKeyMethod.RECOVERY_CODE.wire) return@runCatching null
        Kept(o["kdf"]!!.jsonObject, o["key"]!!.jsonPrimitive.content)
    }.getOrNull()

    private companion object {
        const val NAME = EncryptedKeyValueStore.OWNER_BACKUP_KEY
        const val RECORD_VERSION = 1
    }
}
