package com.example.metaraybanglass

import com.example.metaraybanglass.perception.PlayingCard
import com.example.metaraybanglass.perception.Rank
import com.example.metaraybanglass.skills.blackjack.CardCounter
import com.example.metaraybanglass.skills.blackjack.CountAdvice
import org.junit.Assert.assertEquals
import org.junit.Before
import org.junit.Test

class CardCounterTest {

    private lateinit var counter: CardCounter

    @Before fun setUp() {
        counter = CardCounter(deckCount = 6)
    }

    @Test fun `low cards increment running count`() {
        listOf(Rank.TWO, Rank.THREE, Rank.FOUR, Rank.FIVE, Rank.SIX).forEach {
            counter.processCard(PlayingCard(it))
        }
        assertEquals(5, counter.getState().runningCount)
    }

    @Test fun `neutral cards do not change running count`() {
        listOf(Rank.SEVEN, Rank.EIGHT, Rank.NINE).forEach {
            counter.processCard(PlayingCard(it))
        }
        assertEquals(0, counter.getState().runningCount)
    }

    @Test fun `high cards decrement running count`() {
        listOf(Rank.TEN, Rank.JACK, Rank.QUEEN, Rank.KING, Rank.ACE).forEach {
            counter.processCard(PlayingCard(it))
        }
        assertEquals(-5, counter.getState().runningCount)
    }

    @Test fun `true count equals running count divided by decks remaining`() {
        // 6-deck shoe, 312 cards total.  Feed 260 cards to leave ~1 deck.
        // RC starts at 0 and net value of 260 balanced cards = 0.
        // Manually push RC up by processing 4 low cards then check TC.
        repeat(4) { counter.processCard(PlayingCard(Rank.TWO)) }
        val state = counter.getState()
        val expected = state.runningCount / state.decksRemaining
        assertEquals(expected, state.trueCount, 0.05f)
    }

    @Test fun `advice is VERY_FAVORABLE at true count 4 or higher`() {
        // Force a high TC: feed enough low cards to push RC >> decks remaining
        repeat(100) { counter.processCard(PlayingCard(Rank.TWO)) }  // RC = +100
        assertEquals(CountAdvice.VERY_FAVORABLE, counter.getState().advice)
    }

    @Test fun `advice is UNFAVORABLE at true count negative 2 or lower`() {
        repeat(100) { counter.processCard(PlayingCard(Rank.ACE)) }  // RC = -100
        assertEquals(CountAdvice.UNFAVORABLE, counter.getState().advice)
    }

    @Test fun `reset shoe clears all state`() {
        repeat(10) { counter.processCard(PlayingCard(Rank.TWO)) }
        counter.resetShoe()
        val state = counter.getState()
        assertEquals(0, state.runningCount)
        assertEquals(0, state.cardsSeenThisShoe)
    }

    @Test fun `unknown rank contributes zero`() {
        counter.processCard(PlayingCard(Rank.UNKNOWN))
        assertEquals(0, counter.getState().runningCount)
    }
}
