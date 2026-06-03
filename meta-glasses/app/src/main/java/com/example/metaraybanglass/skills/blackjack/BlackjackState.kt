package com.example.metaraybanglass.skills.blackjack

/**
 * Snapshot of the Hi-Lo count state for a single practice session.
 *
 * All values are computed from cards seen so far in the current shoe.
 * [trueCount] = runningCount / decksRemaining, rounded to one decimal.
 */
data class BlackjackState(
    val runningCount: Int    = 0,
    val decksRemaining: Float = 6f,
    val trueCount: Float     = 0f,
    val cardsSeenThisShoe: Int = 0,
    val advice: CountAdvice  = CountAdvice.NEUTRAL
)

/**
 * Practice feedback based on true count.
 *
 * Thresholds follow standard Hi-Lo theory for a 6-deck shoe:
 *   TC >= +4 → deck is very rich in tens/aces  → Very Favorable
 *   TC >= +2 → moderately rich                 → Favorable
 *   TC <= -2 → deck is poor                    → Unfavorable
 *   otherwise                                  → Neutral
 *
 * This is educational information for home practice only.
 * Using a counting device at a casino table is illegal in Nevada (NRS 465.075)
 * and banned under the rules of many jurisdictions.
 */
enum class CountAdvice(val label: String) {
    NEUTRAL    ("Neutral"),
    FAVORABLE  ("Favorable"),
    UNFAVORABLE("Unfavorable"),
    VERY_FAVORABLE("Very Favorable")
}
