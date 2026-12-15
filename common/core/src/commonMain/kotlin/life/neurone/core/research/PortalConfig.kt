package life.neurone.core.research

import life.neurone.core.analytics.FleetConfig

/**
 * Where the app reaches the study request delivery service, for every host (`NP-SW-PORTAL-API-001` §6a, `OI-PRIV-68`,
 * `OI-PRIV-69`). One definition, read by [StudyRequestChannel].
 *
 * Every call is sealed to the delivery service's own key and posted to the **relay**, never to the service, so the service
 * never sees the phone's address (ruled 2026-11-21, `OI-PRIV-69`). The service is its own Oblivious HTTP gateway, and its
 * routes are on the fleet's relay, run by the fleet relay's operator (both ruled 2026-12-11), so a host's pinned transport
 * for the relay serves both ([FleetConfig.PINNED_SPKI_HASHES]). The relay has three routes to the service, one for each
 * per-address limit it may set (ruled 2026-12-11): `supersede` alone, `subscribe` and `unsubscribe` alone, and the rest. The
 * reference relay serves them (`infra/fleet/relay/Caddyfile`); their paths and the service's name are this build's
 * (`UC-341`).
 */
object PortalConfig {
    /** The delivery service as its gateway knows it: the authority of the sealed request, never connected to from the phone. */
    const val PORTAL_AUTHORITY = "portal.neurone.life"

    /** The relay route bound to the delivery service's general gateway route, for `cursors` and `fetch` (`UC-341`). */
    const val RELAY_URL = "https://${FleetConfig.RELAY_HOST}/portal"

    /** The relay route bound to the gateway's `supersede` route, for `supersede` alone (`UC-341`). */
    const val SUPERSEDE_RELAY_URL = "https://${FleetConfig.RELAY_HOST}/portal/supersede"

    /** The relay route bound to the gateway's `subscribe` route, for `subscribe` and `unsubscribe` alone (`UC-341`). */
    const val SUBSCRIBE_RELAY_URL = "https://${FleetConfig.RELAY_HOST}/portal/subscribe"

    /** The delivery service's key configuration (hex, one configuration); empty until the service exists, and then nothing is sent. */
    const val GATEWAY_KEY_CONFIG_HEX = ""

    const val FETCH_PATH = "/v1/fetch"
    const val SUPERSEDE_PATH = "/v1/supersede"
    const val SUBSCRIBE_PATH = "/v1/subscribe"
    const val UNSUBSCRIBE_PATH = "/v1/unsubscribe"
}
