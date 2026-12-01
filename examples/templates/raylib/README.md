# N++ + raylib

A small game host where rendering stays in C++ and game rules live in
`script.npp`. The C++ side registers three host functions that the script
declares as `extern "C"`: `log`, `input_left` and `input_right`.

## Prerequisites

- raylib 4.x or 5.x with a CMake config package or headers/library on the
  default search path.
- The `npp_embed` static library and `npp_embed.h` from an N++ build/install.

For example, with a release build in `build/`:

```bash
cmake -S . -B build-host \
  -DNPP_EMBED_INCLUDE=/path/to/n++/src/embed \
  -DNPP_EMBED_LIBRARY=/path/to/n++/build/libnpp_embed.a
cmake --build build-host
./build-host/raylib_script_host script.npp
```

On Windows use `npp_embed.lib` and the `.exe` suffix. If raylib is installed
without a CMake package, pass `-DRAYLIB_INCLUDE_DIR=... -DRAYLIB_LIBRARY=...`.

## How it works

- `npp_embed_new()` creates a VM with a one-million-step budget.
- `npp_embed_register` exposes host functions to the script.
- `npp_embed_load` compiles the script source.
- `npp_embed_call` invokes `init`, `update` and `get_score` each frame.

The script is trusted code. The instruction budget bounds runaway loops, but
there is no process isolation. Host callbacks must not throw C++ exceptions
through the C boundary.

## Editing the script

Change `script.npp`, save, and restart the host. For hot reload inside a
running process, call `npp_embed_reload(vm, source)` with the new text instead
of `npp_embed_load`.
