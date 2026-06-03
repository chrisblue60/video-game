package com.example.metaraybanglass.perception

/**
 * Structured output produced by VisionProvider for every camera snapshot.
 * All downstream skills consume this type; nothing touches raw image bytes after analysis.
 */
data class SceneContext(
    val timestamp: Long,
    val description: String,
    val objects: List<DetectedObject>,
    val text: List<DetectedText>,
    val cards: List<PlayingCard>
)

data class DetectedObject(
    val label: String,
    val confidence: Float
)

data class DetectedText(
    val value: String,
    val confidence: Float
)

data class PlayingCard(
    val rank: Rank,
    val suit: Suit? = null
)

enum class Rank {
    ACE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE, TEN,
    JACK, QUEEN, KING, UNKNOWN;

    companion object {
        fun fromString(s: String): Rank = when (s.uppercase().trim()) {
            "A", "ACE", "1" -> ACE
            "2"             -> TWO
            "3"             -> THREE
            "4"             -> FOUR
            "5"             -> FIVE
            "6"             -> SIX
            "7"             -> SEVEN
            "8"             -> EIGHT
            "9"             -> NINE
            "10", "T"       -> TEN
            "J", "JACK"     -> JACK
            "Q", "QUEEN"    -> QUEEN
            "K", "KING"     -> KING
            else            -> UNKNOWN
        }
    }
}

enum class Suit {
    CLUBS, DIAMONDS, HEARTS, SPADES;

    companion object {
        fun fromString(s: String): Suit? = when (s.uppercase().trim()) {
            "C", "CLUBS"    -> CLUBS
            "D", "DIAMONDS" -> DIAMONDS
            "H", "HEARTS"   -> HEARTS
            "S", "SPADES"   -> SPADES
            else            -> null
        }
    }
}
