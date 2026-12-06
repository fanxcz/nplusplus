# Targets and backend support

Use the compiler itself as the source of truth for the target names available in the current build:

```sh
npp targets
```

The command lists target names recognized by N++. Backend support is a separate question: the built-in emitter currently covers only x86-64 Windows and Linux executable formats, and only for the language subset described in the [native backend guide](../tooling/native-backend.md). The LLVM backend depends on the configured Clang/C++ toolchain and its support for the selected target.

| Target family | Built-in native emitter | Notes |
|---|---|---|
| x86-64 Windows | Supported subset | Emits PE executable images; source must fit the native backend subset |
| x86-64 Linux | Supported subset | Emits ELF executable images; source must fit the native backend subset |
| Android arm64 (`aarch64-android`) | Not emitted by built-in backend | LLVM IR is compiled with the Android NDK into a shared library, then packaged into an APK by the `android` template |
| macOS / other ARM64 / WebAssembly | Not emitted by built-in backend | Requires a compatible LLVM path and target runtime; availability is not guaranteed by the target name alone |

## Select a target and backend

```sh
npp build app.npp -o app --target x86_64-linux --backend native
npp explain-backend app.npp --target x86_64-linux
```

Use the target spelling accepted by `npp targets` for your build. If a backend cannot emit the selected target or handle a source construct, N++ should report the limitation instead of silently implying that a binary was generated successfully.

## Build an Android application

Android builds use the `android` project template; the ordinary `npp build` command does not create an APK. Run `npp new MyMobileApp --template android`, then build with `gradle --no-daemon :app:assembleDebug`. The template compiles N++ to `aarch64-linux-android24` LLVM IR, asks the NDK to compile the IR together with the N++ runtime and JNI bridge into `libnppmobile.so`, and lets Gradle package the shared library and Java Activity into an `arm64-v8a` APK. See the [Android template guide](../templates/android.md).
