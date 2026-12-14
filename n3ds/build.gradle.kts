// 3DS games on Android: Azahar (third_party/azahar, the same pin and patch as the desktop's) and our front end to it
// (src/main/cpp), packed as libpk_n3ds.so into the app. Ported from PokeDaisy 1.7's n3ds module (docs/CREDITS.md).
// No Kotlin here: the JNI functions belong to the app's com.pokedaisy.app.n3ds.N3dsNative, which loads this library
// only when BuildConfig.FEATURE_N3DS says it was built in. Included by settings.gradle.kts only with the n3ds flag
// (`-Ppokedaisy.n3ds=true`): Azahar takes many minutes to build.
import java.util.Properties

plugins {
    id("com.android.library")
}

val localProps = rootProject.file("local.properties").takeIf { it.isFile }?.let { f ->
    Properties().apply { f.inputStream().use { input -> load(input) } }
}

android {
    namespace = "com.pokedaisy.n3ds"
    compileSdk = 34
    ndkVersion = "28.2.13676358"

    defaultConfig {
        // Azahar needs Android 10; the app (minSdk 26) overrides this and only loads the library on 29+.
        minSdk = 29
        ndk {
            // The handhelds: arm64. x86_64 too with `-Ppokedaisy.x86_64=true`, as the app's own libraries, for the
            // Android emulator on a PC (dynarmic has an x86_64 JIT as well).
            abiFilters += "arm64-v8a"
            val x86 = (findProperty("pokedaisy.x86_64") ?: localProps?.getProperty("pokedaisy.x86_64"))?.toString()?.trim()?.toBoolean() == true
            if (x86) abiFilters += "x86_64"
        }
        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DANDROID_STL=c++_shared",
                    // cryptopp wants NEON; Android 15's 16 KB pages.
                    "-DANDROID_ARM_NEON=true",
                    "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON",
                )
                if (System.getenv("ANDROID_CCACHE") != null) {
                    arguments += listOf("-DCMAKE_C_COMPILER_LAUNCHER=ccache", "-DCMAKE_CXX_COMPILER_LAUNCHER=ccache")
                }
                // Only ours: AGP otherwise builds and packs every shared library the project defines (Azahar's own
                // Android front end, SPIR-V tools), ~40 MB nobody loads.
                targets += "pk_n3ds"
            }
        }
    }

    buildTypes {
        // Unoptimised, a 3DS game can't run at all: debug builds compile the core as a release would.
        debug { externalNativeBuild { cmake { arguments += "-DCMAKE_BUILD_TYPE=Release" } } }
    }

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            // Azahar wants CMake 3.25+ (the app's own native build stays on 3.22.1): `sdkmanager "cmake;3.31.6"`.
            version = "3.31.6"
        }
    }
}
