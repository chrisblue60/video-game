package com.example.metaraybanglass.perception

import android.util.Base64
import android.util.Log
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import org.json.JSONArray
import org.json.JSONObject
import java.util.concurrent.TimeUnit

private const val TAG = "CloudVisionProvider"
private const val ENDPOINT = "https://api.anthropic.com/v1/messages"

/**
 * Sends a JPEG frame to Claude Vision and maps the structured JSON reply to [SceneContext].
 *
 * The model is instructed to return a strict JSON schema so parsing never relies on prose.
 * Failed parses degrade gracefully to an empty context rather than crashing the pipeline.
 */
class CloudVisionProvider(
    private val apiKey: String,
    private val model: String = "claude-opus-4-8",
    private val client: OkHttpClient = OkHttpClient.Builder()
        .connectTimeout(10, TimeUnit.SECONDS)
        .readTimeout(20, TimeUnit.SECONDS)
        .build()
) : VisionProvider {

    override suspend fun analyze(imageBytes: ByteArray): SceneContext = withContext(Dispatchers.IO) {
        try {
            val base64 = Base64.encodeToString(imageBytes, Base64.NO_WRAP)
            val response = client.newCall(buildRequest(base64)).execute()
            val body = response.body?.string() ?: return@withContext emptyContext()
            parseApiResponse(body)
        } catch (e: Exception) {
            Log.e(TAG, "Vision call failed", e)
            emptyContext()
        }
    }

    private fun buildRequest(base64Jpeg: String): Request {
        val payload = JSONObject().apply {
            put("model", model)
            put("max_tokens", 512)
            put("messages", JSONArray().put(
                JSONObject().apply {
                    put("role", "user")
                    put("content", JSONArray().apply {
                        put(JSONObject().apply {
                            put("type", "image")
                            put("source", JSONObject().apply {
                                put("type", "base64")
                                put("media_type", "image/jpeg")
                                put("data", base64Jpeg)
                            })
                        })
                        put(JSONObject().apply {
                            put("type", "text")
                            put("text", ANALYSIS_PROMPT)
                        })
                    })
                }
            ))
        }

        return Request.Builder()
            .url(ENDPOINT)
            .addHeader("x-api-key", apiKey)
            .addHeader("anthropic-version", "2023-06-01")
            .addHeader("content-type", "application/json")
            .post(payload.toString().toRequestBody("application/json".toMediaType()))
            .build()
    }

    private fun parseApiResponse(json: String): SceneContext {
        return try {
            val root    = JSONObject(json)
            val text    = root.getJSONArray("content").getJSONObject(0).getString("text")
            val jsonStart = text.indexOf('{')
            val jsonEnd   = text.lastIndexOf('}')
            if (jsonStart == -1 || jsonEnd == -1) return emptyContext()
            parseSceneJson(JSONObject(text.substring(jsonStart, jsonEnd + 1)))
        } catch (e: Exception) {
            Log.w(TAG, "Response parse error", e)
            emptyContext()
        }
    }

    private fun parseSceneJson(data: JSONObject): SceneContext {
        val objects = buildList {
            data.optJSONArray("objects")?.let { arr ->
                for (i in 0 until arr.length()) {
                    val o = arr.getJSONObject(i)
                    add(DetectedObject(
                        label      = o.optString("label"),
                        confidence = o.optDouble("confidence", 0.8).toFloat()
                    ))
                }
            }
        }

        val textItems = buildList {
            data.optJSONArray("text")?.let { arr ->
                for (i in 0 until arr.length()) {
                    val t = arr.getJSONObject(i)
                    add(DetectedText(
                        value      = t.optString("value"),
                        confidence = t.optDouble("confidence", 0.9).toFloat()
                    ))
                }
            }
        }

        val cards = buildList {
            data.optJSONArray("cards")?.let { arr ->
                for (i in 0 until arr.length()) {
                    val c = arr.getJSONObject(i)
                    val rank = Rank.fromString(c.optString("rank", "UNKNOWN"))
                    if (rank != Rank.UNKNOWN) {
                        add(PlayingCard(
                            rank = rank,
                            suit = Suit.fromString(c.optString("suit", ""))
                        ))
                    }
                }
            }
        }

        return SceneContext(
            timestamp   = System.currentTimeMillis(),
            description = data.optString("description", ""),
            objects     = objects,
            text        = textItems,
            cards       = cards
        )
    }

    private fun emptyContext() = SceneContext(
        timestamp   = System.currentTimeMillis(),
        description = "",
        objects     = emptyList(),
        text        = emptyList(),
        cards       = emptyList()
    )

    companion object {
        private val ANALYSIS_PROMPT = """
            Analyze the image. Reply with ONLY a JSON object — no prose, no markdown — matching this schema exactly:
            {
              "description": "<one concise sentence>",
              "objects": [{"label": "<name>", "confidence": <0-1>}],
              "text":    [{"value": "<string>", "confidence": <0-1>}],
              "cards":   [{"rank": "<ACE|2|3|4|5|6|7|8|9|10|JACK|QUEEN|KING>", "suit": "<CLUBS|DIAMONDS|HEARTS|SPADES|null>"}]
            }
            Include only clearly visible items. For cards, only include unambiguous playing cards with visible rank.
        """.trimIndent()
    }
}
