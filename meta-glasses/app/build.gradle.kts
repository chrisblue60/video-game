plugins {
    alias(libs.plugins.android.application)
    alias(libs.plugins.kotlin.android)
}

android {
    namespace = "com.example.metaraybanglass"
    compileSdk = 34

    defaultConfig {
        applicationId = "com.example.metaraybanglass"
        minSdk = 28   // Ray-Ban smart glasses require Android 9+
        targetSdk = 34
        versionCode = 1
        versionName = "1.0"

        // Populate from local.properties: meta.app_id / meta.app_secret / anthropic.api_key
        buildConfigField("String", "META_APP_ID",      "\"${providers.gradleProperty("meta.app_id").orElse("").get()}\"")
        buildConfigField("String", "META_APP_SECRET",  "\"${providers.gradleProperty("meta.app_secret").orElse("").get()}\"")
        buildConfigField("String", "ANTHROPIC_API_KEY","\"${providers.gradleProperty("anthropic.api_key").orElse("").get()}\"")
    }

    buildTypes {
        debug {
            applicationIdSuffix = ".debug"
            isDebuggable = true
        }
        release {
            isMinifyEnabled = true
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }

    buildFeatures {
        viewBinding = true
        buildConfig = true
    }
}

dependencies {
    // Meta MWDAT SDK
    implementation(libs.mwdat.core)
    implementation(libs.mwdat.camera)
    implementation(libs.mwdat.display)
    implementation(libs.mwdat.audio)
    debugImplementation(libs.mwdat.mock)   // Mock Device Kit — no physical glasses needed

    // Android
    implementation(libs.androidx.core.ktx)
    implementation(libs.androidx.appcompat)
    implementation(libs.material)
    implementation(libs.lifecycle.runtime)
    implementation(libs.lifecycle.viewmodel)
    implementation(libs.coroutines.android)

    // Networking (cloud vision)
    implementation(libs.okhttp)
    implementation(libs.json)

    // Tests
    testImplementation(libs.junit)
    testImplementation(libs.coroutines.test)
}
