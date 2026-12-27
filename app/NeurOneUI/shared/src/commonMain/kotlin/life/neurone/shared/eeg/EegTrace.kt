package life.neurone.shared.eeg

/**
 * The last [SECONDS] seconds of nine channels, by sample number, so a sample that never came leaves its own place empty. It is the
 * wearer's (UHDR), held in memory for the picture alone, never written anywhere, and wiped when the session or the consent ends.
 */
class EegTrace(val channels: Int, val rate: Int) {
    private val room = SECONDS * rate
    private val values = FloatArray(room * channels) { Float.NaN }
    private val settling = BooleanArray(room)
    private val came = BooleanArray(room)

    /** The number after the newest sample, or -1 before the first. */
    var end = -1L
        private set

    /** The first sample kept: nothing before it was ever here, which is not a gap. */
    var start = -1L
        private set

    /** Samples the numbers skipped since the session began. */
    var lost = 0L

    private fun row(number: Long) = (number % room).toInt()

    /** Put sample [number], a value for each channel or NaN where there is none to draw. Every number between it and the one before is a gap. */
    fun put(number: Long, sample: FloatArray, unsettled: Boolean) {
        if (end < 0) start = number
        var n = if (end < 0) number else maxOf(end, number - room + 1)
        while (n < number) {
            values.fill(Float.NaN, row(n) * channels, (row(n) + 1) * channels)
            came[row(n++)] = false
        }
        sample.copyInto(values, row(number) * channels)
        settling[row(number)] = unsettled
        came[row(number)] = true
        end = number + 1
    }

    /** The value of [channel] at sample [number], NaN where nothing came or nothing may be drawn. */
    fun at(channel: Int, number: Long): Float =
        if (number < start || number >= end || number < end - room) Float.NaN else values[row(number) * channels + channel]

    fun isSettling(number: Long): Boolean = settling[row(number)]

    /** True where a sample should be and none came: a hole in the numbers, or past the newest. */
    fun isGap(number: Long): Boolean = start in 0..number && (number >= end || (number >= end - room && !came[row(number)]))

    fun clear() {
        values.fill(Float.NaN)
        end = -1
        start = -1
    }

    companion object {
        /** UC-482: the width of the picture, in seconds. */
        const val SECONDS = 8
    }
}
