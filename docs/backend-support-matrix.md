# Backend Support Matrix

This matrix records evidence in the source tree at the current baseline. "Supported" means explicit subset documentation and/or executable regression coverage exists. "Not supported" means the builtin native backend rejects the construct. "Needs verification" is used where parsing or LLVM declarations alone do not prove end-to-end behavior for all APIs or targets.

Backend capability failures are reported as `error[NX3001]`. Use
`npp check <file> --backend native` to validate a source file against the
builtin emitter before building; the check never invokes Clang or LLVM.

Generic function templates are a source-level feature of the LLVM path only.
The analyzer monomorphizes each call into a concrete specialization before
code generation; those specializations are ordinary functions and may be
compiled by either backend if the rest of the program is inside its subset.

## Language constructs

| Feature | Builtin native | LLVM path | Evidence / notes |
|---|---|---|---|
| Generic function templates `fn f<T>(...)` (monomorphized calls) | Templates rejected with `NX3001`; specializations supported when otherwise in-subset | Supported | `tests/generics_smoke.npp`; inference from argument types |
| `i64`, `bool`, `string`, `f64`, `void` | Supported | Supported | Native subset declaration and native regression fixtures |
| Functions, recursion, locals, assignment | Supported in documented subset | Supported | Native subset and regression tests |
| `if/else`, `while`, range `for`, collection `for`, `break`, `continue`, `return` | Supported in documented subset | Supported | Native fixtures and compiler regression suite |
| Integer arithmetic, comparisons, boolean operators, calls, string concatenation/equality | Supported in documented subset | Supported | Native fixtures and parity test |
| `print`, `input`, `input_i64`, `input_f64`, `str_i64`, `str_bool`, `str_f64`, `to_f64`, `to_i64` | Supported in documented signatures | Supported | Native emitter/runtime subset |
| `exit`, `time_ms`, `sleep`, `random_i64`, `file_exists`, `os.args_*`, `string.len`, `string.byte_at` | Supported | Supported | Native fixtures (`sys_io.npp`, `input_i64.npp`, `exit_builtin.npp`) |
| i64 bitwise and shift operators | Supported | Supported | Native and LLVM parity fixtures; 2.2.0 changelog |
| Fixed-width integers (`i8/i16/i32`, `u8/u16/u32/u64`) and `f32` | Supported (canonical sign/zero-extended int slots, wrap arithmetic, unsigned div/cmp; f32 via scalar-single SSE ops, printed through f64 like LLVM) | Supported for documented scalar lowering paths | Native fixture (`fixed_width.npp`) covers both |
| `f64` and floating-point expressions | Supported (SSE2 scalar ops, `f64` params/returns, formatting/parsing) | Supported for documented builtins/expressions | Native fixtures (`f64.npp`, `input_f64.npp`); LLVM math tests exist |
| Fixed arrays | Supported (arena blocks, bounds-checked indexing, `len`, copy semantics) | Supported for tested declarations, indexing and aggregate paths | Native fixtures (`arrays.npp`); regression tests exist |
| Read-only slices `[]T` | Supported (non-owning `{data,len}` view, bounds-checked indexing, `len`, nesting, params/returns) | Supported for tested slice expressions, indexing, parameters and returns | Native fixture `tests/native_programs/slices.npp`; `tests/slice_llvm_smoke.cmake` |
| Mutable slices `mut []T` | Not supported | Supported for documented lexical exclusive-borrow subset | Unreleased changelog and `tests/mutable_slice_smoke.cmake` |
| Structs (fields, member access/assignment, params/returns, nesting) | Supported (arena blocks, deep-copy value semantics) | Supported for tested declaration, construction and access paths | Native fixtures (`structs.npp`); regression tests exist |
| Enum payloads | Supported (`{tag,payload}` block, scalar/aggregate payloads as bits/pointers) | Supported for tested declaration, construction and access paths | Native fixture `tests/native_programs/enums.npp`; `tests/enum_payloads_smoke.cmake` |
| `match` and exhaustiveness over bool/enum/integer | Supported for enum values (variant patterns, payload bindings, wildcard, guards) and for integer/bool scalars (literal patterns, wildcard, guards) | Supported for tested finite domains | Native fixture `enums.npp`, golden case `scalar_match`; range patterns remain LLVM-only |
| Pointer operations (`*T`, `&x`, dereference) | Supported for raw memory/output parameters | Needs verification per operation and lifetime pattern | Native subset supports pointers for `mem_*`/out-params; borrow/lifetime analysis stays on the LLVM path |
| `extern` declarations / FFI | Not supported | Needs verification | Native subset explicitly rejects `extern`; inspect target ABI and runtime tests |
| Standard library: io, os, env, fs, sys, string, text, math, random, time, memory, collections, physics2d, collision2d, tilemap, vec2, vec3, animation2d | Supported (native builtins + pure-N++ modules) | Supported | Module-import smoke check with `--backend native`; collection fixtures |
| Standard library: json | Supported via pure-N++ `stdlib/json.npp` helpers; direct `json_*` builtin calls are lowered to those helpers for the native backend | Supported | Native fixtures `json.npp` and `json_builtins.npp`; bounded structural parser with string escapes |
| Standard library: crypto | Supported via pure-N++ `stdlib/crypto.npp` SHA-256; direct `sha256` builtin calls are lowered to `crypto_sha256` | Supported | Native fixtures `crypto.npp` and `crypto_builtins.npp`; known vectors for `abc` and empty input |
| Standard library: option, result | Supported (pure-N++ payload enums and `match`) | Supported | Native fixture `option_result.npp` |
| Standard library: base64, datetime, deque, map, set, uuid | Supported (pure N++) | Supported | Native parity audit |
| Standard library: net, db, shell, audio2d, engine2d, sprite2d, ui, camera2d, tilemap_render | Not supported by the builtin native backend | Supported (LLVM) | These modules call builtins or host libraries the direct emitter does not implement |
| Standard library: mobile | Not supported | Experimental Android template only | Native Android UI bridge through JNI; not a desktop or iOS module |

Run `ctest -R npp_native_parity` (or `cmake -P tests/native_parity.cmake`) to
regenerate `native-parity-report.txt` in the build tree. The report lists every
`stdlib/*.npp` module as native-supported or LLVM-only.
| Graphics, audio, UI, ECS and other SDL-dependent APIs | Not supported as native builtins | Needs verification per API and host | Runtime sources exist; SDL2 is optional and not every API has cross-platform test coverage |
| Project/package commands | Driver functionality, not generated-code backend support | Driver functionality, not generated-code backend support | See project and package docs |

## Output targets

| Target | Builtin native | LLVM path |
|---|---|---|
| `x86_64-windows` | Supported (PE32+) | Depends on configured compatible compiler/toolchain |
| `x86_64-linux` | Supported (ELF64) | Depends on configured compatible compiler/toolchain |
| `aarch64-android` (`arm64-v8a`) | Not supported | Experimental Android application target through LLVM IR + Android NDK/Gradle template; API 24+ |
| Other `aarch64-*`, `x86_64-macos`, `wasm32-wasi` | Not supported | Needs verification for a concrete host toolchain, target sysroot, ABI and runtime |

## Updating this table

Every promoted feature needs a focused source test and, where parity is expected, a backend-specific executable test. Change "Needs verification" only after testing the complete code-generation and runtime path for the claimed target. See [builtin native backend](tooling/native-backend.md), [backend explainer](tooling/backend-explainer.md), and [platform support](development/platform-support.md).
