# OkHttp
-dontwarn okhttp3.**
-dontwarn okio.**
-keepnames class okhttp3.internal.publicsuffix.PublicSuffixDatabase

# MWDAT SDK — keep all Meta wearable classes
-keep class com.meta.wearable.** { *; }
-dontwarn com.meta.wearable.**

# Keep our data models intact for JSON parsing
-keepclassmembers class com.example.metaraybanglass.perception.** { *; }
