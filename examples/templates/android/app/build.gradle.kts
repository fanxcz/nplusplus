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
val sanitizedPackageSuffix = mobileAppName.lowercase()
    .replace(Regex("[^a-z0-9]+"), ".")
    .trim('.')
val mobilePackageSuffix = when {
    sanitizedPackageSuffix.isBlank() -> "app"
    sanitizedPackageSuffix.first().isLetter() -> sanitizedPackageSuffix
    else -> "app.$sanitizedPackageSuffix"
}

android {
    namespace = "com.nplusplus.mobile"
    compileSdk = 37
    ndkVersion = "28.2.13676358"

    defaultConfig {
        applicationId = "com.nplusplus.$mobilePackageSuffix"
        resValue("string", "app_name", mobileAppName)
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
