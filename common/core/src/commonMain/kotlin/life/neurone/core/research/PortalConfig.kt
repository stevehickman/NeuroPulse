package life.neurone.core.research

import life.neurone.core.analytics.FleetConfig

/**
 * Where the app fetches study requests and sends superseded notices, for every host (`NP-SW-PORTAL-API-001` §6a,
 * `OI-PRIV-68`, `OI-PRIV-69`). One definition, read by [StudyRequestChannel].
 *
 * Every call is sealed to the delivery service's own key and posted to the **relay**, never to the service, so the service
 * never sees the phone's address (ruled 2026-11-21, `OI-PRIV-69`: "the existing Oblivious HTTP relay"). The relay host is the
 * fleet's, so a host's pinned transport for the relay serves both ([FleetConfig.PINNED_SPKI_HASHES]); the route on it that
 * reaches the delivery service is an assumption about the deployment, not a decision (`UC-341`).
 */
object PortalConfig {
    /** The delivery service as its gateway knows it: the authority of the sealed request, never connected to from the phone. */
    const val PORTAL_AUTHORITY = "portal.neurone.life"

    /** The relay route bound to the delivery service (`UC-341`). */
    const val RELAY_URL = "https://${FleetConfig.RELAY_HOST}/portal"

    /** The delivery service's key configuration (hex, one configuration); empty until the service exists, and then nothing is sent. */
    const val GATEWAY_KEY_CONFIG_HEX = ""

    const val FETCH_PATH = "/v1/fetch"
    const val SUPERSEDE_PATH = "/v1/supersede"
}
