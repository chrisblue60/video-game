pluginManagement {
    repositories {
        google()
        mavenCentral()
        gradlePluginPortal()
    }
}

dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)
    repositories {
        google()
        mavenCentral()
        // Meta MWDAT SDK — requires a Meta developer token in ~/.gradle/gradle.properties
        // as meta.maven.token=<your_token>
        maven {
            url = uri("https://maven.thefacebook.com/artifactory/meta-wearable")
            credentials {
                username = providers.gradleProperty("meta.maven.user").orElse("").get()
                password = providers.gradleProperty("meta.maven.token").orElse("").get()
            }
        }
    }
}

rootProject.name = "MetaGlassesCompanion"
include(":app")
