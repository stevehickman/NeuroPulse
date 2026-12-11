package life.neurone.core.analytics

/**
 * Where the SHDR fleet upload goes and what it is sealed to, for every host (privacy review Finding 6, `OI-FLEET-01` (1),
 * `REQ-SHDR-07`). One definition: the Android app, the desktop app and the iOS host all read it, and
 * `scripts/check-release-pins.ts --release` refuses a release build while any value here is a placeholder.
 *
 * The record is sealed to the fleet *gateway's* key and posted to the *relay*, so the server that reads it never sees the network
 * address, and the relay never sees the record. A host connects to the relay only, so the certificate pins are the relay's.
 */
object FleetConfig {
    /** The fleet service as the gateway forwards to it: the authority and path of the sealed request, never connected to from the phone. */
    const val FLEET_AUTHORITY = "fleet.neurone.life"
    const val FLEET_PATH = "/v1/shdr"
    const val DEVICE_TOKEN_HEADER = "X-NP-Device-Token"

    /** The relay the phone connects to (`NP-INFRA-001` §3.3b). Run by a party other than the gateway's operator; a placeholder until it exists. */
    const val RELAY_HOST = "relay.neurone.internal"
    const val RELAY_URL = "https://$RELAY_HOST/relay"

    /**
     * The gateway's key configuration (hex, one configuration); empty until the gateway exists, and then nothing is uploaded unless a
     * signed key list supplies one. Since key rotation (`NP-INFRA-001` §3.3c) it is the fallback: [FleetKeyList] uses it whenever it
     * holds no good list.
     */
    const val GATEWAY_KEY_CONFIG_HEX = ""

    /**
     * The public half of NeurOne's key-list signing key (hex, 32 bytes, Ed25519): the phone takes a gateway key from the signed list
     * the relay serves at [KEYS_URL] only if it verifies under this (`NP-INFRA-001` §3.3c, `REQ-SHDR-20`). It changes only by app
     * release. Empty until the signing key exists (an operations step, held offline): then nothing is fetched and
     * [GATEWAY_KEY_CONFIG_HEX] is always used.
     */
    const val KEY_LIST_PUBLIC_KEY_HEX = ""

    /** Where the phone fetches the signed key list: the relay, never the gateway, so the gateway never sees the phone's address. */
    const val KEYS_URL = "https://$RELAY_HOST/keys"

    // PLACEHOLDERS — replace with production SPKI SHA-256 pins of the RELAY's certificates before deploy (a primary and a backup).
    val PINNED_SPKI_HASHES: List<String> = listOf(
        "sha256/AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA=",
        "sha256/BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB=",
    )
}
