package life.neurone.shared

import kotlinx.cinterop.ExperimentalForeignApi
import kotlinx.cinterop.addressOf
import kotlinx.cinterop.alloc
import kotlinx.cinterop.convert
import kotlinx.cinterop.memScoped
import kotlinx.cinterop.ptr
import kotlinx.cinterop.reinterpret
import kotlinx.cinterop.usePinned
import kotlinx.cinterop.value
import kotlinx.datetime.Instant
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import platform.CoreFoundation.CFArrayAppendValue
import platform.CoreFoundation.CFArrayCreateMutable
import platform.CoreFoundation.CFDataCreate
import platform.CoreFoundation.CFDateCreate
import platform.CoreFoundation.CFStringCreateWithCString
import platform.CoreFoundation.kCFStringEncodingUTF8
import platform.CoreFoundation.kCFTypeArrayCallBacks
import platform.Foundation.NSURLAuthenticationMethodHTTPBasic
import platform.Foundation.NSURLAuthenticationMethodServerTrust
import platform.Security.SecCertificateCreateWithData
import platform.Security.SecCertificateRef
import platform.Security.SecPolicyCreateSSL
import platform.Security.SecTrustCreateWithCertificates
import platform.Security.SecTrustEvaluateWithError
import platform.Security.SecTrustRef
import platform.Security.SecTrustRefVar
import platform.Security.SecTrustSetAnchorCertificates
import platform.Security.SecTrustSetVerifyDate
import platform.Security.errSecSuccess
import kotlin.io.encoding.Base64
import kotlin.io.encoding.ExperimentalEncodingApi
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertNotNull
import kotlin.test.assertNull
import kotlin.test.assertTrue

// REQ-SHDR-04 on iOS: the fleet transport's delegate decision (pinnedChallengeAnswer) and its pin arithmetic (leafSpkiPin), on the
// reference certificates every platform reads (app/NeurOneShared/TestData/tls-pin-cases.json, compiled in by :shared
// generateTlsPinCases). The cases are the ones common/cloudstore's PinnedTransportChecks puts to Android and the desktop. A trust is
// evaluated at the file's verifyAt, against the file's CA alone, so the certificates never expire under the test.
// Runs on the iOS simulator only (:shared:iosSimulatorArm64Test, the kotlin-ios-ci workflow).
@OptIn(ExperimentalForeignApi::class, ExperimentalEncodingApi::class)
class IosPinningTest {

    private val cases: JsonObject = Json.parseToJsonElement(TlsPinCases.json).jsonObject
    private val host = cases.getValue("host").jsonPrimitive.content
    private val verifyAt = Instant.parse(cases.getValue("verifyAt").jsonPrimitive.content)
    private val ca = cases.getValue("ca").jsonObject
    private val stranger = cases.getValue("stranger").jsonObject
    private val leaves: Map<String, JsonObject> =
        cases.getValue("leaves").jsonArray.associate { it.jsonObject.getValue("keyType").jsonPrimitive.content to it.jsonObject }

    /** The four key types the iOS pin recognises (leafSpkiPin's DER headers); any other gives no pin. */
    private val recognised = setOf("ec-p256", "ec-p384", "rsa-2048", "rsa-4096")

    private fun pin(case: JsonObject) = case.getValue("pin").jsonPrimitive.content

    private fun certificate(case: JsonObject): SecCertificateRef {
        val body = case.getValue("pem").jsonPrimitive.content.lines().filter { it.isNotBlank() && !it.startsWith("-----") }.joinToString("")
        val der = Base64.decode(body)
        val data = der.usePinned { CFDataCreate(null, it.addressOf(0).reinterpret(), der.size.convert()) }
        return assertNotNull(SecCertificateCreateWithData(null, data), "not a certificate")
    }

    /** A trust for [leaf] as a TLS server for the fixture's host, verifying against [anchors] alone at the fixture's verifyAt. */
    private fun trust(leaf: JsonObject, vararg anchors: JsonObject): SecTrustRef = memScoped {
        val policy = SecPolicyCreateSSL(true, CFStringCreateWithCString(null, host, kCFStringEncodingUTF8))
        val out = alloc<SecTrustRefVar>()
        assertEquals(errSecSuccess, SecTrustCreateWithCertificates(certificate(leaf), policy, out.ptr))
        val trust = assertNotNull(out.value)
        val anchorArray = CFArrayCreateMutable(null, anchors.size.convert(), kCFTypeArrayCallBacks.ptr)
        anchors.forEach { CFArrayAppendValue(anchorArray, certificate(it)) }
        assertEquals(errSecSuccess, SecTrustSetAnchorCertificates(trust, anchorArray))
        // CFAbsoluteTime counts seconds from 2001-01-01T00:00:00Z.
        assertEquals(errSecSuccess, SecTrustSetVerifyDate(trust, CFDateCreate(null, (verifyAt.epochSeconds - 978_307_200L).toDouble())))
        trust
    }

    private fun answer(pins: Set<String>, trust: SecTrustRef) = pinnedChallengeAnswer(host, pins, host, NSURLAuthenticationMethodServerTrust, trust)

    // @verifies REQ-SHDR-04#b
    @Test
    fun everyRecognisedKeyTypeGivesTheReferencePinAndNoOtherGivesOne() {
        assertEquals(recognised + "ec-p521", leaves.keys)
        for ((keyType, leaf) in leaves) {
            val trust = trust(leaf, ca)
            // Evaluated first, as the delegate does before it reads the leaf.
            val verified = SecTrustEvaluateWithError(trust, null)
            if (keyType in recognised) {
                assertTrue(verified, "$keyType: the CA-issued leaf verifies (the cases below depend on it)")
                assertEquals(pin(leaf), leafSpkiPin(trust), keyType)
            } else {
                assertNull(leafSpkiPin(trust), "$keyType gives no pin on iOS")
                assertEquals(PinnedChallengeAnswer.REFUSE, answer(setOf(pin(leaf)), trust(leaf, ca)), "$keyType is refused even with its pin in the set")
            }
        }
    }

    // @verifies REQ-SHDR-04#b
    @Test
    fun thePinnedSessionLeavesNoServerTrustChallengeToTheSystem() {
        val leaf = leaves.getValue("ec-p256")
        val pins = setOf(pin(leaf))
        assertEquals(PinnedChallengeAnswer.ACCEPT, pinnedChallengeAnswer(host, pins, host.uppercase(), NSURLAuthenticationMethodServerTrust, trust(leaf, ca)), "the pinned host, in capitals")
        assertEquals(PinnedChallengeAnswer.REFUSE, pinnedChallengeAnswer(host, pins, "other.pinning.test", NSURLAuthenticationMethodServerTrust, trust(leaf, ca)), "another host, though the leaf is pinned")
        assertEquals(PinnedChallengeAnswer.REFUSE, pinnedChallengeAnswer(host, pins, host, NSURLAuthenticationMethodServerTrust, null), "no trust to evaluate")
        // Controls: a challenge that is not about the server's certificate, and an unpinned transport, stay the system's.
        assertEquals(PinnedChallengeAnswer.SYSTEM, pinnedChallengeAnswer(host, pins, host, NSURLAuthenticationMethodHTTPBasic, trust(leaf, ca)), "an HTTP Basic challenge")
        assertEquals(PinnedChallengeAnswer.SYSTEM, pinnedChallengeAnswer(null, pins, host, NSURLAuthenticationMethodServerTrust, trust(leaf, ca)), "an unpinned transport")
    }

    // @verifies REQ-SHDR-04#b
    @Test
    fun aPinnedLeafOnAVerifiedChainIsAcceptedAsThePrimaryOrTheBackup() {
        for (keyType in recognised) {
            val leaf = leaves.getValue(keyType)
            assertEquals(PinnedChallengeAnswer.ACCEPT, answer(setOf(pin(leaf), pin(stranger)), trust(leaf, ca)), "$keyType as the primary")
            assertEquals(PinnedChallengeAnswer.ACCEPT, answer(setOf(pin(stranger), pin(leaf)), trust(leaf, ca)), "$keyType as the backup")
        }
    }

    // @verifies REQ-SHDR-04#b
    @Test
    fun aLeafWhoseKeyIsNotPinnedIsRefused() {
        val leaf = leaves.getValue("ec-p256")
        assertEquals(PinnedChallengeAnswer.ACCEPT, answer(setOf(pin(leaf)), trust(leaf, ca)), "control: the same leaf, pinned")
        assertEquals(PinnedChallengeAnswer.REFUSE, answer(setOf(pin(stranger), pin(leaves.getValue("rsa-2048"))), trust(leaf, ca)))
    }

    // @verifies REQ-SHDR-04#b
    @Test
    fun pinningTheIssuingCaInsteadOfTheLeafIsRefused() {
        val leaf = leaves.getValue("ec-p256")
        assertEquals(PinnedChallengeAnswer.ACCEPT, answer(setOf(pin(leaf)), trust(leaf, ca)), "control: the leaf pinned")
        assertEquals(PinnedChallengeAnswer.REFUSE, answer(setOf(pin(ca), pin(stranger)), trust(leaf, ca)), "only the issuing CA's key is pinned")
    }

    // @verifies REQ-SHDR-04#b
    @Test
    fun aPinnedLeafWhoseChainDoesNotVerifyIsRefused() {
        val leaf = leaves.getValue("ec-p256")
        assertEquals(PinnedChallengeAnswer.ACCEPT, answer(setOf(pin(leaf)), trust(leaf, ca)), "control: its CA trusted")
        assertEquals(PinnedChallengeAnswer.REFUSE, answer(setOf(pin(leaf)), trust(leaf, stranger)), "the leaf is pinned but its CA is not trusted")
    }
}
