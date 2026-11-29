# JIT guide

N++ has an optional Cranelift JIT for `npp run`. It is not part of a default build, and the code it generates today is deliberately small: a two-argument `i64` function whose body is `a + b`. Everything else continues to run in the stack VM. This page covers how to enable the adapter, what is actually compiled, how to verify a JIT build, and when the extra dependency is not worth adding. The broader tiering design is recorded in [JIT design](../jit-design.md), but several ideas there are not implemented in the current driver.

## What the JIT does in a run

The front end is shared by every execution mode: lexer, parser, semantic analysis, then an immutable `Program`. The JIT does not lower the AST directly. `npp::vm::compile` turns the `Program` into bytecode first, and the JIT is consulted from the VM's call instruction. That keeps one semantic path and one bytecode representation for both the VM and the JIT.

The hook is narrow. While compiling a function, the VM sets a `jitAdd` flag only when the function has exactly two parameters and exactly one statement, a `return` whose expression is a binary `+` whose left and right operands are variables with the two parameter names in order. At a call site, if the JIT adapter is compiled in, the flag is set, and both arguments are `i64` values, the VM calls the generated function pointer and pushes the result. Any other function, any other body shape, and any non-`i64` argument fall through to the ordinary VM frame path.

```npp
fn add(a: i64, b: i64) -> i64 {
    return a + b
}

fn main() {
    print(add(20, 22))
}
```

That `add` is the whole supported subset. There is no JIT lowering for strings, structs, arrays, slices, floats, `match`, `defer`, generics, or arbitrary arithmetic. The source in `src/compiler/jit/jit.cpp` exposes just `available()` and `add()`; the latter resolves `npp_jit_compile_add()` from the Rust adapter once into a static function pointer. Passing `--jit` to `npp run` sets VM mode and enables this hook; it does not switch the whole program to compiled code.

## Building with the adapter

`NPP_ENABLE_JIT` is `OFF` by default. No preset in `CMakePresets.json` turns it on, so pass the option explicitly in a separate build tree.

```bash
cmake -S . -B build-jit -G Ninja -DNPP_ENABLE_JIT=ON -DNPP_BUILD_TESTS=ON
cmake --build build-jit --parallel 2
ctest --test-dir build-jit -R 'npp_(jit_golden|vm_golden|mode_fuzz)' --output-on-failure
```

With the option on, CMake requires `cargo` to be discoverable at configure time and builds `jit/Cargo.toml` into a release static library (`npp_jit.lib` on Windows, `libnpp_jit.a` elsewhere) before linking `npp`. Windows builds also link `ntdll`. The source is compiled with `NPP_ENABLE_JIT=1`, which is what makes `jit::available()` return true. A default build never looks for Rust at all; the normal compiler, standard library and native backend do not depend on it. Note that the configure step fails when `cargo` is missing, rather than silently continuing with a JIT-disabled binary. Keep the ordinary `build` tree for day-to-day work and reserve a JIT tree for adapter testing.

The design document describes `--no-jit` and `--profile=game` as ways to override or tune tiering. The current command-line parser accepts neither; an unknown option is reported as an error. Do not put those flags in scripts against this version.

## Running and verification

```bash
./build-jit/npp run add.npp --jit
./build-jit/npp run add.npp --vm          # same program, no JIT hook
./build-jit/npp check add.npp
```

If a binary was built without the option, `--jit` fails with a plain `[backend-unsupported]` error saying to configure with `-DNPP_ENABLE_JIT=ON`. It does not produce an `NX####` diagnostic, because the failure is about the tool build rather than the source program.

`tests/jit_golden.cmake` runs every case in `tests/golden/cases.cmake` through `npp run ... --jit`, normalizes CRLF and trailing newlines, and compares stdout plus exit code with the expected values. Check-mode cases such as `div_zero_const` only require the expected diagnostic substring. Because most golden cases are not the `add` shape, this test mostly demonstrates that enabling the hook does not disturb VM behavior; it is not a benchmark of generated code.

```cmake
ctest --test-dir build-jit -R npp_jit_golden --output-on-failure
ctest --test-dir build-jit -R npp_all_npp_matrix --output-on-failure
ctest --test-dir build-jit -R npp_mode_fuzz --output-on-failure
```

`npp_all_npp_matrix` adds a `run-jit` mode only when the build tree has `NPP_ENABLE_JIT` on, and `npp_mode_fuzz` receives `--jit` under the same condition. Both therefore change meaning between build trees. The mode fuzz runner generates the same `print(a + b)`, `print(a - b)`, `print(a * b)` program across modes, so it checks the narrow JIT path against tree and VM output. Broader parity between compiled backends is covered by the [backend matrix](../backend-support-matrix.md) and the [testing overview](../development/testing.md).

## Tiering and deopt: the direction, not the shipped behavior

The design proposes a per-function call counter in the VM, compilation after a threshold (32 calls), a `JITModule` registry, and later calls entering through the JIT pointer. It also proposes type-guard deopt back to the VM with the original arguments, plus a rule that deopt happens only at function boundaries so `defer` stacks stay consistent. None of that machinery is present in `vm.cpp` or `jit.cpp` today. What exists is a shape check at compile time and a single generated function at call time. Treat the tiering description as a plan for future work, and do not rely on warm-up effects or deopt semantics in an application.

## When not to use it

- Default and release builds. The extra Rust toolchain and crate downloads buy nothing for programs that never call the exact `add` shape, and the normal modes already cover the language.
- Programs whose hot loops use strings, aggregates, floats, slices, `match`, or arbitrary integer expressions. Those stay in the VM; only the tiny helper benefits.
- Reproducible or minimal builds. A JIT-enabled compiler is a different artifact from the stock one, with a separate dependency chain.
- Debugging sessions. There is no source-level debugger for generated code; see [debugging](../development/debugging.md) for the supported print-based and machine-code workflows.
- Embedding. The `npp_embed` target uses the interpreter and does not expose the JIT through its C API.

## CI status

No workflow under `.github/workflows/` enables `NPP_ENABLE_JIT`. The three-host `build` workflow configures with `-DNPP_BUILD_TESTS=ON` only, and the quality workflow's fuzz and regression leg runs `mode_fuzz` without `--jit`. Consequently `npp_jit_golden` and the JIT legs of the matrix and fuzz tests run only in a locally configured tree like the one above. There is no dedicated JIT CI job to treat as a green signal. Check the linked workflow runs for the status of each commit, as explained in the [roadmap](../development/roadmap.md), and verify the adapter locally before claiming JIT coverage. The missing JIT benchmark sample is also called out in [benchmarks](../benchmarks.md): there is no meaningful speed comparison yet.
