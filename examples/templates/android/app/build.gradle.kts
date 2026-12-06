plugins {
    id("com.android.application")
}

val nppCompilerPath = providers.gradleProperty("nppCompiler")
    .orElse(providers.environmentVariable("NPP_COMPILER"))
    .orNull
val nppRuntimePath = providers.gradleProperty("nppRuntimeDir")
    .orElse(providers.environmentVariable("NPP_RUNTIME_DIR"))
    .orNull

android {
    namespace = "com.nplusplus.mobile"
    compileSdk = 37
    ndkVersion = "28.2.13676358"

    defaultConfig {
        applicationId = "com.nplusplus.mobile"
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
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }
}
