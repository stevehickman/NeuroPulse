package life.neurone.core.net

import java.math.BigInteger
import java.security.KeyPair
import java.security.KeyPairGenerator
import java.security.KeyStore
import java.security.MessageDigest
import java.security.PrivateKey
import java.security.SecureRandom
import java.security.Signature
import java.security.cert.CertificateFactory
import java.security.cert.X509Certificate
import java.security.spec.ECGenParameterSpec
import java.time.Instant
import java.time.ZoneOffset
import java.time.format.DateTimeFormatter
import java.util.Base64

/**
 * Certificates issued at run time for the pinning checks: a CA and a server certificate for 127.0.0.1, each with its own
 * ECDSA P-256 key. The JDK can parse a certificate but has no public API to make one, so the DER is written here, with only
 * the fields a TLS client checks: issuer and subject, a validity window around now, the key, and the extensions a CA or a
 * server certificate carries (basic constraints, key usage, server-auth extended key usage, an IP subject alternative name).
 *
 * Issued at run time rather than committed, so no private key is in the repository and no certificate expires under a test.
 * The pin arithmetic is checked against keys nothing here made, in `PinnedTransportChecks.everyPinMatchesTheReference`.
 */
internal object TestPki {

    /** A key and the certificate that names it. */
    class Issued(val certificate: X509Certificate, val keys: KeyPair) {
        /** `sha256/<base64>` of the SubjectPublicKeyInfo, by the JDK's own digest (no app code). */
        val pin: String get() = pinOf(certificate)
    }

    /** A CA, a server certificate for 127.0.0.1 that it issued, and a second CA that issued nothing the server holds. */
    class Chain(val ca: Issued, val leaf: Issued, val otherCa: Issued)

    fun chain(): Chain {
        val ca = selfSignedCa("NeurOne pinning check CA (throwaway)")
        val leaf = keyPair().let { keys ->
            Issued(issue("127.0.0.1", keys.public.encoded, "NeurOne pinning check CA (throwaway)", ca.keys.private, ca = false, ip = LOOPBACK), keys)
        }
        return Chain(ca, leaf, selfSignedCa("Another CA (throwaway)"))
    }

    /** A trust store holding [anchors] alone, in place of the system's roots. */
    fun trustStore(vararg anchors: X509Certificate): KeyStore = KeyStore.getInstance(KeyStore.getDefaultType()).apply {
        load(null, null)
        anchors.forEachIndexed { i, c -> setCertificateEntry("anchor$i", c) }
    }

    fun pinOf(certificate: X509Certificate): String =
        "sha256/" + Base64.getEncoder().encodeToString(MessageDigest.getInstance("SHA-256").digest(certificate.publicKey.encoded))

    private val LOOPBACK = byteArrayOf(127, 0, 0, 1)

    private fun keyPair(): KeyPair = KeyPairGenerator.getInstance("EC").apply { initialize(ECGenParameterSpec("secp256r1")) }.generateKeyPair()

    private fun selfSignedCa(cn: String): Issued = keyPair().let { keys ->
        Issued(issue(cn, keys.public.encoded, cn, keys.private, ca = true, ip = null), keys)
    }

    private fun issue(cn: String, spki: ByteArray, issuerCn: String, issuerKey: PrivateKey, ca: Boolean, ip: ByteArray?): X509Certificate {
        val now = Instant.now()
        val extensions = buildList {
            add(extension("2.5.29.19", critical = true, if (ca) seq(TRUE) else seq())) // basicConstraints
            // keyUsage: keyCertSign + cRLSign for a CA (1 unused bit), digitalSignature for a server (7 unused bits).
            add(extension("2.5.29.15", critical = true, tlv(0x03, if (ca) byteArrayOf(0x01, 0x06) else byteArrayOf(0x07, 0x80.toByte()))))
            if (!ca) add(extension("2.5.29.37", critical = false, seq(oid("1.3.6.1.5.5.7.3.1")))) // extKeyUsage: serverAuth
            if (ip != null) add(extension("2.5.29.17", critical = false, seq(tlv(0x87, ip)))) // subjectAltName: iPAddress
        }
        val tbs = seq(
            tlv(0xA0, tlv(0x02, byteArrayOf(0x02))), // version 3
            tlv(0x02, BigInteger(63, SecureRandom()).add(BigInteger.ONE).toByteArray()),
            ECDSA_WITH_SHA256,
            name(issuerCn),
            seq(utcTime(now.minusSeconds(3_600)), utcTime(now.plusSeconds(86_400))),
            name(cn),
            spki,
            tlv(0xA3, seq(*extensions.toTypedArray())),
        )
        val signature = Signature.getInstance("SHA256withECDSA").run {
            initSign(issuerKey)
            update(tbs)
            sign()
        }
        val der = seq(tbs, ECDSA_WITH_SHA256, tlv(0x03, byteArrayOf(0) + signature))
        return CertificateFactory.getInstance("X.509").generateCertificate(der.inputStream()) as X509Certificate
    }

    // ── DER ──────────────────────────────────────────────────────────────────────────────────────────────────────────────
    private val TRUE = byteArrayOf(0x01, 0x01, 0xFF.toByte())
    private val ECDSA_WITH_SHA256 = seq(oid("1.2.840.10045.4.3.2"))
    private val UTC_TIME = DateTimeFormatter.ofPattern("yyMMddHHmmss'Z'").withZone(ZoneOffset.UTC)

    private fun length(n: Int): ByteArray = when {
        n < 0x80 -> byteArrayOf(n.toByte())
        n < 0x100 -> byteArrayOf(0x81.toByte(), n.toByte())
        else -> byteArrayOf(0x82.toByte(), (n shr 8).toByte(), n.toByte())
    }

    private fun tlv(tag: Int, vararg parts: ByteArray): ByteArray {
        val body = parts.fold(ByteArray(0)) { acc, p -> acc + p }
        return byteArrayOf(tag.toByte()) + length(body.size) + body
    }

    private fun seq(vararg parts: ByteArray) = tlv(0x30, *parts)

    private fun oid(dotted: String): ByteArray {
        val arcs = dotted.split('.').map { it.toLong() }
        val out = mutableListOf((arcs[0] * 40 + arcs[1]).toByte())
        for (arc in arcs.drop(2)) {
            val base128 = mutableListOf((arc and 0x7f).toByte())
            var rest = arc shr 7
            while (rest > 0) {
                base128.add(((rest and 0x7f) or 0x80).toByte())
                rest = rest shr 7
            }
            out.addAll(base128.reversed())
        }
        return tlv(0x06, out.toByteArray())
    }

    private fun name(cn: String) = seq(tlv(0x31, seq(oid("2.5.4.3"), tlv(0x0C, cn.encodeToByteArray()))))

    private fun utcTime(t: Instant) = tlv(0x17, UTC_TIME.format(t).encodeToByteArray())

    private fun extension(id: String, critical: Boolean, value: ByteArray) =
        if (critical) seq(oid(id), TRUE, tlv(0x04, value)) else seq(oid(id), tlv(0x04, value))
}
