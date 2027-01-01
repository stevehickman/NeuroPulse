package life.neurone.core.consent

import life.neurone.core.analytics.AnalyticsErasureQueue

/**
 * The reminder that a withdrawal made while the presence gate was locked still waits for an unlock (the user, 2026-12-13, `OI-PRIV-59`;
 * `REQ-SW03-47` (g)). Whose analytics ID it reaches cannot be told until a profile opens, so its erasure is asked for at the unlock; the
 * 30 days of `NP-APP-TELEMETRY-001` §5 count from the request all the same. The reminder is posted when the withdrawal is held, dated a
 * week before that window ends, and withdrawn at the unlock that makes the withdrawal, whoever's profile that is. Its text is the host's
 * and generic: it may show on the lock screen of a device several people use. A posted reminder shows, to anyone who can see the
 * device's scheduled notifications, that a request waits; the user accepted that (2026-12-13, `REQ-PRES-12`).
 */
interface HeldWithdrawalAlerts {
    /** A withdrawal was held now: post reminder [id] to show in [afterDays] days. Posting [id] again replaces it. */
    fun schedule(id: String, afterDays: Int)

    /** The withdrawals reminder [id] stood for were made: withdraw it, waiting or shown. */
    fun cancel(id: String)

    companion object {
        /**
         * How long before the erasure window ends the reminder shows (the user, 2026-12-13, `OI-PRIV-59`). A reminder at the end would
         * come when the 30 days are already missed; a week leaves the person time to unlock. NOT DERIVED: why a week and not some other
         * lead is not traced to anything (UC-401).
         */
        const val LEAD_DAYS = 7

        /** When the reminder shows, counted from the request: the window less the lead, so it moves when either does. */
        const val AFTER_DAYS = AnalyticsErasureQueue.WINDOW_DAYS - LEAD_DAYS
    }
}
