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
// The second player, Susanoo (fangame-susanoo.yml): its engine, its Ruby (libsusruby.so) and its SoundFont.
val susanooUrl = player.getProperty("susanoo.url").orEmpty().trim()
val susanooSha = player.getProperty("susanoo.sha256").orEmpty().trim().lowercase()
val susanooDir = layout.buildDirectory.dir("susanoo")
// The companion (party, place, battle, BAG / DEX / GUIDE) is the desktop's own linux/pc_companion.rb, copied into the
// APK's assets at build time: one file for both hosts, never a second copy in the repo.
val companionDir = layout.buildDirectory.dir("companion")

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
    sourceSets["main"].jniLibs.srcDir(susanooDir.get().dir("jniLibs").asFile)
    sourceSets["main"].assets.srcDir(susanooDir.get().dir("assets").asFile)
    sourceSets["main"].assets.srcDir(companionDir.get().dir("assets").asFile)
}

dependencies {
    implementation("com.intuit.sdp:sdp-android:1.1.0")
}

/** Downloads a release asset of Ropeaway's own once per sha256 and checks it; null when [url] is empty. */
fun download(url: String, sha: String, into: File, what: String): File? {
    into.deleteRecursively()
    into.mkdirs()
    if (url.isEmpty()) return null
    require(url.startsWith("https://github.com/Ropeaway/ropeaway/releases/download/")) {
        "player.properties: $what's url must be one of Ropeaway's own release assets"
    }
    require(sha.matches(Regex("[0-9a-f]{64}"))) { "player.properties: $what's sha256 is missing" }
    val zip = File(into, "download.zip")
    URI(url).toURL().openStream().use { input -> zip.outputStream().use { input.copyTo(it) } }
    val got = MessageDigest.getInstance("SHA-256").digest(zip.readBytes()).joinToString("") { "%02x".format(it) }
    require(got == sha) { "$what: sha256 $got, expected $sha" }
    return zip
}

/** Downloads the mkxp-z player's libraries (arm64-v8a), checks them, and unpacks them as jniLibs. */
val fetchPlayerLibs by tasks.registering {
    inputs.property("url", libsUrl)
    inputs.property("sha256", libsSha)
    outputs.dir(libsDir)
    doLast {
        val out = libsDir.get().asFile
        val zip = download(libsUrl, libsSha, out, "the mkxp-z player") ?: return@doLast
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

/** Downloads Susanoo's engine, checks it, and unpacks its libraries, its SoundFont and its license texts. */
val fetchSusanoo by tasks.registering {
    inputs.property("url", susanooUrl)
    inputs.property("sha256", susanooSha)
    outputs.dir(susanooDir)
    doLast {
        val out = susanooDir.get().asFile
        val zip = download(susanooUrl, susanooSha, out, "Susanoo") ?: return@doLast
        project.copy {
            from(project.zipTree(zip))
            into(File(out, "jniLibs"))
            include("arm64-v8a/*.so")
        }
        project.copy {
            from(project.zipTree(zip))
            into(out)
            include("assets/soundfonts/**", "licenses/*.txt")
        }
        zip.delete()
    }
}
/** linux/pc_companion.rb into the assets (companion/pc_companion.rb), where MainActivity adds it to the preloads. */
val companionScript by tasks.registering(Copy::class) {
    from(rootProject.file("linux/pc_companion.rb"))
    into(companionDir.map { it.dir("assets/companion") })
}
tasks.named("preBuild") { dependsOn(fetchPlayerLibs, fetchSusanoo, companionScript) }
