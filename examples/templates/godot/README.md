# N++ GDExtension for Godot 4

This template exposes an `NppScript` resource to GDScript. It wraps the C
embedding API (`src/embed/npp_embed.h`) in a `RefCounted` class with a step
budget, so game rules can live in `.npp` files while Godot owns rendering,
physics and the scene tree.

## Status

The extension is opt-in. It is **not** built by the normal N++ build or CI:
compiling it requires a `godot-cpp` checkout generated for the exact Godot 4.x
version used by your project. Treat the code here as a integration template,
not a prebuilt binary.

## Build

```bash
git clone -b 4.2 --recursive https://github.com/godotengine/godot-cpp
cmake -S . -B build \
  -DGODOT_CPP_DIR=/path/to/godot-cpp \
  -DNPP_EMBED_INCLUDE=/path/to/n++/src/embed \
  -DNPP_EMBED_LIBRARY=/path/to/n++/build/libnpp_embed.a
cmake --build build
```

Copy the produced shared library to `addons/npp/bin/` next to
`npp.gdextension`, then copy that file into the same `addons/npp/` directory in
your Godot project.

## Use from GDScript

```gdscript
@onready var script = NppScript.new()

func _ready():
    var source = FileAccess.open("res://script.npp", FileAccess.READ).get_as_text()
    script.load_script(source)
    script.set_budget(1000000)

func compute(a: int, b: int) -> int:
    return script.call_function("add", [a, b])
```

`call_function` maps Godot integers, floats, booleans and strings to N++
values. Errors are returned as `Variant()`; `last_error()` reports the C API's
diagnostic text. The budget bounds runaway loops but is not a security sandbox.

## Adding engine callbacks

Register host functions with `npp_embed_register` in `npp_godot.cpp`, then
declare them as `extern "C" fn name(...)` in the script, exactly like the
raylib template does. Keep Godot calls on the main thread.
