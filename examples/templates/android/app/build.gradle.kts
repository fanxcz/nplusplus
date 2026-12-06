plugins {
    id("com.android.application")
}

val nppCompilerPath = providers.gradleProperty("nppCompiler")
    .orElse(providers.environmentVariable("NPP_COMPILER"))
    .orNull
val nppRuntimePath = providers.gradleProperty("nppRuntimeDir")
    .orElse(providers.environmentVariable("NPP_RUNTIME_DIR"))
    .orNull

val mobileAppName = rootProject.name
val mobilePackageSuffix = mobileAppName.lowercase()
    .split(Regex("[^a-z0-9]+"))
    .filter { it.isNotBlank() }
    .joinToString(".") { segment ->
        if (segment.first().isLetter()) segment else "app$segment"
    }
    .ifBlank { "app" }

android {
    namespace = "com.nplusplus.mobile"
    compileSdk = 37
    compileSdkMinor = 0
    ndkVersion = "28.2.13676358"

    defaultConfig {
        applicationId = "com.nplusplus.$mobilePackageSuffix"
        manifestPlaceholders["appLabel"] = mobileAppName
        minSdk = 24
        targetSdk = 36
        versionCode = 1
        versionName = "1.0"

        ndk {
            abiFilters += listOf("arm64-v8a")
        }

        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DNPP_SOURCE_FILE=${rootProject.projectDir}/src/main.npp"
                )
                if (nppCompilerPath != null) {
                    arguments += listOf("-DNPP_COMPILER=${nppCompilerPath.replace('\\', '/')}")
                }
                if (nppRuntimePath != null) {
                    arguments += listOf("-DNPP_RUNTIME_DIR=${nppRuntimePath.replace('\\', '/')}")
                }
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = false
        }
    }

    externalNativeBuild {
        cmake {
            path = file("../CMakeLists.txt")
            version = "3.22.1"
        }
    }
}
