package life.neurone.shared.session

import life.neurone.core.dose.Map2StoredSessionFile

/**
 * Where the app holds the person's UHDR session files, for their dose per wavelength (`REQ-SW03-82`, `OI-NVRAM-29`; `NP-FW-NVRAM-001` §8.3,
 * §8.5, D-41).
 *
 * NOTHING IMPLEMENTS IT YET. No path brings session files from the helmet to the app (`NP-FW-HUB-001` §2, `OI-SIMFW-71`), and the helmet's
 * per-person files, which decide whose a file is, are not built (`NP-FW-EMMC-002` §C.8.3). The History tab draws the dose card only when it
 * is given a source, so the shipped app shows none.
 *
 * WHERE ONE GOES. The files are the person's (UHDR) and feed their Map 2 totals, so the source carries the Map 2 name (D-26), and
 * `scripts/check-map2-shdr-boundary.ts` refuses any app file that names both Map 2 and the fleet record. `AppServices` and
 * `PlatformServices` both name the fleet record, so a source is not a member of either: the transport that implements one hands it to
 * `HistoryScreen` through a file that names Map 2 and nothing of the fleet.
 */
fun interface Map2DoseSource {
    /**
     * The session files this app holds for [owner], the person whose profile is open, as the helmet wrote them. A file of anyone else may be
     * returned and is not opened (`Map2DoseTotals.ofFiles`). Reads only: the totals are built in memory, and nothing is written, sent or
     * given back to the helmet (`DOSE-01`).
     */
    suspend fun filesOf(owner: String): List<Map2StoredSessionFile>
}
