package life.neurone.core.prediction

/**
 * How a predicted fault is put to people (`CLAUDE.md` §5.2). There is no safety-critical class here, and that is the rule and not
 * an omission (`SWR-PF-03` (b), the user's answer Q1 A of 2026-12-29): a prediction never blocks a session, because a helmet with
 * no registration, or whose reports are refused, has no predictions, and its safety cannot depend on them.
 */
enum class PredictionClass(val maxSnooze: Int) {
    PERFORMANCE_CRITICAL(3),
    COMFORT_LONGEVITY(5),
}

/**
 * One fault the app has words for. [partNameKey] and [faultNameKey] are keys of `locales/`, and [conditions] names the helmet's own
 * measured values the prediction rests on, which the reminder shows beside it (`SWR-PF-03` (d)): each is a field a
 * [HelmetConditions] gives, never a figure from the fleet.
 */
data class CataloguedFault(
    val partType: String,
    val faultType: String,
    val reminderClass: PredictionClass,
    val partNameKey: String,
    val faultNameKey: String,
    val conditions: List<String>,
)

/**
 * Every fault the fleet may predict and the app will show (`SWR-PF-03`). A prediction with no row is not shown, and nothing is
 * recorded of it (c). `scripts/check-prediction-catalogue.ts` holds each row to the rules: a class above, at least one condition
 * the app can read from the helmet, and a name and a fault with a key in `locales/`.
 *
 * **It has no rows.** A row needs a value the helmet measures and the app can read, and the hub publishes none of the values the
 * fleet's predictions rest on (`OI-PRIV-126`, part (4)). A row is added when the hub starts sending its value, not before (the
 * principal, 2026-12-31). The candidates, with the class each takes, and the two faults that get no row (an electrode, the storage)
 * are in `NP-SW-001` §6.3.11. Until there is a row the app shows no prediction to anyone.
 */
object PredictionCatalogue {
    val rows: List<CataloguedFault> = listOf()
}

/**
 * The helmet's own current value of a condition, by the name a catalogue row gives it, as text to show with its unit, or null when
 * it was not read on this connection. The names it answers are listed in `READABLE_CONDITIONS`, which the gate reads.
 */
fun interface HelmetConditions {
    fun current(condition: String): String?

    companion object {
        /** The conditions the app reads from a helmet today: none. Add a name with the read that gives it. */
        val READABLE_CONDITIONS: List<String> = listOf()

        /** Answers none of them. */
        val NONE = HelmetConditions { null }
    }
}
