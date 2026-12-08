package life.neurone.shared.ui

import life.neurone.core.analytics.WarrantyAnalyticsGate

/**
 * Decides when the warranty owner's page is put first for a helmet that has just connected (`REQ-SHDR-10` (n), `OI-PRIV-20` (3)).
 *
 * A helmet is offered the page when its owner has never answered the reports question (`WarrantyAnalyticsGate.isDecided` is false) and
 * the page has not been offered for it in this run. Offering writes nothing: leaving the page is not an answer, so a helmet whose owner
 * was only shown the page stays "never asked", distinct from one whose owner said stop (`CLAUDE.md` §6.0). The record of what was
 * offered is memory only, so it is forgotten at the next start (`UC-267`).
 */
internal class OwnerFirstOffer(private val gate: WarrantyAnalyticsGate) {
    private val offered = mutableSetOf<String>()

    /** True when [hub] is a helmet whose owner has not been asked and the page was not yet offered for it in this run. */
    fun due(hub: String?): Boolean = hub != null && hub !in offered && !gate.isDecided(hub)

    /** Records that the page was offered for [hub], so that it is not offered again in this run. */
    fun markOffered(hub: String) {
        offered += hub
    }
}
