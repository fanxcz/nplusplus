# Android application template

The Android template is the first mobile deployment target for N++. It builds a
real Android APK for **ARM64 (`arm64-v8a`)** using the LLVM backend and Android
NDK. This is an experimental first release: the UI bridge currently provides
text, buttons, single-line text inputs, background color, and callbacks. It does not imply iOS support.

## Create and build

```sh
npp new MyMobileApp --template android
cd MyMobileApp
npp check
gradle --no-daemon :app:assembleDebug
```

Requirements:

- N++ compiler available as `npp` on PATH (or set `NPP_COMPILER` to its path).
- Android SDK platform 37.0 and build-tools 36.0.0.
- Android NDK 28.2.13676358 and CMake 3.22.1, installed through Android Studio's SDK Manager.
- JDK 17 and Gradle 9.6.0. The template pins Android Gradle Plugin 9.5.0.
- N++ runtime sources. Set `NPP_RUNTIME_DIR` to the directory containing
  `runtime.cpp` and `core/prelude.inc` when it is not next to the compiler's
  installed runtime layout.

Android Gradle Plugin 9.5.0 supports API 37.0 and requires Gradle 9.6.0,
Build Tools 36.0.0, NDK 28.2.13676358 and JDK 17. The Gradle DSL uses
`compileSdk = 37` and `compileSdkMinor = 0` for Android SDK platform 37.0. The NDK target triple has an API suffix;
the template targets `aarch64-linux-android24` to match its minimum SDK.

For a compiler built from the N++ source checkout on Linux:

```sh
export NPP_COMPILER="$PWD/build/npp"
export NPP_RUNTIME_DIR="$PWD/src/runtime"
cd MyMobileApp
gradle --no-daemon :app:assembleDebug
```

On Windows PowerShell, set the same two environment variables to the full paths
of `npp.exe` and the runtime directory, then run Gradle from the generated
project directory.

Install the resulting debug APK on a connected device or emulator:

```sh
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

You can also open the generated project in Android Studio and use its Gradle
sync/run controls.

## N++ mobile UI API

The Activity is a small Android host. Initial UI and application logic are
written in N++:

```npp
import std.mobile

fn main() {
    mobile_set_title("My N++ app")
    mobile_set_background(20, 28, 44)
    mobile_add_text(1, "Hello from N++")
    mobile_add_input(20, "Your message")
    mobile_add_button(10, "Tap me")
    mobile_add_text(2, "Waiting...")
}

fn mobile_on_click(id: i64) {
    if id == 10 {
        mobile_set_text(2, "Button event handled in N++")
    }
}

fn mobile_on_text_changed(id: i64, value: string) {
    if id == 20 {
        mobile_set_text(2, "You typed: " + value)
    }
}
```

Available functions:

- `mobile_set_title(title)`
- `mobile_set_background(red, green, blue)` using 0–255 channel values
- `mobile_add_text(id, text)`
- `mobile_add_button(id, text)`
- `mobile_add_input(id, hint)`
- `mobile_set_text(id, text)`

Each generated project derives a distinct Android application ID and launcher label from its project directory name; edit `applicationId` in `app/build.gradle.kts` to publish under your own reverse-DNS identifier. View IDs are application-defined unique `i64` values. Define
`fn mobile_on_click(id: i64)` to receive button taps and
`fn mobile_on_text_changed(id: i64, value: string)` to receive text input changes. The callback value is copied into the N++ managed string allocator and can safely be retained by N++ code. Programmatic `mobile_set_text` updates on an input do not echo a second text-change event.
Optional `fn mobile_on_pause()` and `fn mobile_on_resume()` callbacks are called
when Android backgrounds or foregrounds the Activity.

## How the Android build works

The template asks N++ to emit LLVM IR for
`aarch64-linux-android24`. Android Gradle Plugin invokes CMake with the NDK
toolchain; CMake compiles the generated IR together with the N++ runtime and a
small JNI bridge into `libnppmobile.so`. Gradle packages the library and Java
Activity into an APK.

The full Android package build is performed by Gradle/Android Studio, not by
`npp build`. You can inspect the intermediate target IR with:

```sh
npp build src/main.npp --target aarch64-android --backend llvm --emit-ir -o build/npp-app
```

## Current boundaries

The template currently packages ARM64 APKs only. CI verifies APK creation and
that the JNI shared library is packaged, but it does not yet install or execute
the app in an emulator. The UI bridge does not yet expose camera, location,
notifications, permissions, sensors, platform storage, or a full native widget
set. iOS and Apple signing/packaging are not implemented.
