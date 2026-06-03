package com.example.metaraybanglass.skills.blackjack

import com.example.metaraybanglass.perception.PlayingCard
import com.example.metaraybanglass.perception.Rank

/**
 * Stateful Hi-Lo card counter for a standard multi-deck shoe.
 *
 * Hi-Lo values:
 *   2-6  → +1 (low cards, favorable for player when removed)
 *   7-9  → 0  (neutral)
 *   T/J/Q/K/A → -1 (high cards, favorable for player when in the deck)
 *
 * Not thread-safe — all calls must come from a single coroutine.
 */
class CardCounter(private val deckCount: Int = 6) {

    private var runningCount      = 0
    private var cardsSeenThisShoe = 0
    private val totalCards        = deckCount * 52

    fun processCard(card: PlayingCard) {
        runningCount += card.rank.hiLoValue()
        cardsSeenThisShoe++
    }

    fun getState(): BlackjackState {
        val remaining = ((totalCards - cardsSeenThisShoe) / 52f).coerceAtLeast(0.5f)
        val tc        = runningCount / remaining
        return BlackjackState(
            runningCount       = runningCount,
            decksRemaining     = remaining,
            trueCount          = (Math.round(tc * 10) / 10f),
            cardsSeenThisShoe  = cardsSeenThisShoe,
            advice             = adviceFor(tc)
        )
    }

    fun resetShoe() {
        runningCount      = 0
        cardsSeenThisShoe = 0
    }

    private fun adviceFor(tc: Float): CountAdvice = when {
        tc >= 4f  -> CountAdvice.VERY_FAVORABLE
        tc >= 2f  -> CountAdvice.FAVORABLE
        tc <= -2f -> CountAdvice.UNFAVORABLE
        else      -> CountAdvice.NEUTRAL
    }
}

private fun Rank.hiLoValue(): Int = when (this) {
    Rank.TWO, Rank.THREE, Rank.FOUR, Rank.FIVE, Rank.SIX -> +1
    Rank.SEVEN, Rank.EIGHT, Rank.NINE                    ->  0
    Rank.TEN, Rank.JACK, Rank.QUEEN, Rank.KING, Rank.ACE -> -1
    Rank.UNKNOWN                                          ->  0
}
