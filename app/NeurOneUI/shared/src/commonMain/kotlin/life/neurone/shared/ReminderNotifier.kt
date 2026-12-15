package life.neurone.shared

/**
 * The host's local notifications, for the consumable reminders (CLAUDE.md §2.3, NP-PRIV-ANALYSIS-003). The reminder engine decides
 * when one is due and the shared app words it; the host only shows it.
 *
 * **What the lock screen shows is the host's to keep generic:** the title and subtitle carry no consumable and no device type, and
 * the detail is only in the body (NP-PRIV-ANALYSIS-003 LOW-1). The shared app passes exactly that split, so a host cannot put the
 * detail in the title by accident.
 */
interface ReminderNotifier {
    /**
     * Ask the person for permission to notify, if the system has not been asked. Called when the Consumables screen first appears
     * and never at launch, so the dialog comes with the reason for it (NP-PRIV-ANALYSIS-003 LOW-2).
     */
    fun requestPermission()

    /** Show one notification now. A second with the same [id] replaces the first, so a reminder is never shown twice. */
    fun show(id: String, title: String, subtitle: String, body: String)

    /**
     * Post one notification to show in [afterSeconds], kept by the system across restarts; posting [id] again replaces it. For the
     * reminder that a withdrawal made while locked waits for an unlock (`REQ-SW03-47` (g)), so its text is fixed when it is posted and
     * is generic. A host that cannot post one for later posts nothing.
     */
    fun schedule(id: String, title: String, subtitle: String, body: String, afterSeconds: Long) {}

    /** Withdraw notification [id], whether it is still waiting or already shown. */
    fun cancel(id: String) {}
}
