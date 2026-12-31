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
    }
}

rootProject.name = "PokeDaisy"
include(":app")
include(":fangame")

// 3DS games (Azahar, n3ds/): its own module, because Azahar's CMake wants 3.25+ and the app's native build is on 3.22,
// and only with the flag (`-Ppokedaisy.n3ds=true` or `pokedaisy.n3ds=true` in local.properties): Azahar's build takes
// many minutes and needs third_party/azahar checked out (FeatureFlags.n3ds). The release build turns it on.
val n3dsFlag = (providers.gradleProperty("pokedaisy.n3ds").orNull
    ?: file("local.properties").takeIf { it.isFile }?.readLines()
        ?.firstOrNull { it.trim().startsWith("pokedaisy.n3ds=") }?.substringAfter("="))
    ?.trim()?.toBoolean() == true
if (n3dsFlag) include(":n3ds")

// The second 3DS core (Azahar RF, n3dsrf/, third_party/azahar-rf): with the n3ds flag, unless `-Ppokedaisy.n3dsRf=false`.
val n3dsRfFlag = n3dsFlag && ((providers.gradleProperty("pokedaisy.n3dsRf").orNull
    ?: file("local.properties").takeIf { it.isFile }?.readLines()
        ?.firstOrNull { it.trim().startsWith("pokedaisy.n3dsRf=") }?.substringAfter("="))
    ?.trim()?.toBoolean() != false)
if (n3dsRfFlag) include(":n3dsrf")
