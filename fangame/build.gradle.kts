// FAN GAMES on Android: RPG Maker XP / VX / VX Ace fan games (Pokemon Essentials) played by mkxp-z inside the app.
// The Java side (SDL's activity, the player, its touch buttons, game library and file manager) is vendored from
// mkxp-z-android-reworked (GPL-3.0, see README.md here); the native libraries come prebuilt from our own CI run of
// the same port (player.properties), so the app's build stays fast.
import java.net.URI
import java.security.MessageDigest
import java.util.Properties

plugins {
    id("com.android.library")
}

val player = Properties().apply { file("player.properties").reader().use { load(it) } }
val libsUrl = player.getProperty("libs.url").orEmpty().trim()
val libsSha = player.getProperty("libs.sha256").orEmpty().trim().lowercase()
val libsDir = layout.buildDirectory.dir("player-libs")

android {
    namespace = "com.hatkid.mkxpz"
    compileSdk = 34

    defaultConfig {
        minSdk = 26
        consumerProguardFiles("proguard-rules.pro")
        buildConfigField("boolean", "PLAYER_INCLUDED", (libsUrl.isNotEmpty()).toString())
    }

    buildFeatures {
        buildConfig = true
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    lint {
        abortOnError = false
        checkReleaseBuilds = false
    }

    sourceSets["main"].jniLibs.srcDir(libsDir.get().dir("jniLibs").asFile)
}

dependencies {
    implementation("com.intuit.sdp:sdp-android:1.1.0")
}

/** Downloads the player's libraries (arm64-v8a) once per sha256, checks them, and unpacks them as jniLibs. */
val fetchPlayerLibs by tasks.registering {
    inputs.property("url", libsUrl)
    inputs.property("sha256", libsSha)
    outputs.dir(libsDir)
    doLast {
        val out = libsDir.get().asFile
        out.deleteRecursively()
        out.mkdirs()
        if (libsUrl.isEmpty()) return@doLast
        require(libsUrl.startsWith("https://github.com/Ropeaway/ropeaway/releases/download/")) {
            "player.properties: libs.url must be one of Ropeaway's own release assets"
        }
        require(libsSha.matches(Regex("[0-9a-f]{64}"))) { "player.properties: libs.sha256 is missing" }
        val zip = File(out, "libs.zip")
        URI(libsUrl).toURL().openStream().use { input -> zip.outputStream().use { input.copyTo(it) } }
        val got = MessageDigest.getInstance("SHA-256").digest(zip.readBytes()).joinToString("") { "%02x".format(it) }
        require(got == libsSha) { "player libraries: sha256 $got, expected $libsSha" }
        project.copy {
            from(project.zipTree(zip))
            into(File(out, "jniLibs"))
            include("arm64-v8a/*.so")
        }
        // Each library's license text, for the app's Settings > LICENSES (app/build.gradle.kts, licensesAsset).
        project.copy {
            from(project.zipTree(zip))
            into(out)
            include("licenses/*.txt", "SOURCE.txt")
        }
        zip.delete()
    }
}
tasks.named("preBuild") { dependsOn(fetchPlayerLibs) }
