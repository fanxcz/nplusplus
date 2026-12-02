# N++ documentation

**Author and maintainer:** [fanxcz](https://github.com/fanxcz)

This directory contains the language reference, user guides, backend notes, runtime documentation, tool references, and contributor information for the N++ repository.

Documentation describes the current implementation unless a page is explicitly labelled as a design, roadmap, or proposal. Backend coverage and target support are not interchangeable: a feature may parse and type-check while remaining unavailable in one execution mode or target. Use the source and tests linked from the relevant page as the final evidence.

## Start here

| Page | Purpose |
|---|---|
| Getting started | Install N++, create a project, and run a first program |
| Language specification | Syntax and language rules |
| Manual | Guided reference for common language and CLI tasks |
| Defined behavior | Arithmetic, strings, arrays, pointers, and runtime behavior |
| Backend support matrix | Feature-by-feature native and LLVM coverage |
| Platform support | Host CI coverage, output targets, and platform constraints |
| Troubleshooting | Common build, runtime, and tooling problems |

## Language

| Page | Contents |
|---|---|
| Language overview | Language model and goals |
| Syntax | Tokens, grammar, and expression syntax |
| Types | Numeric, string, pointer, array, slice, struct, and enum types |
| Functions | Function declarations, arguments, returns, and generic functions |
| Control flow | Branches, loops, break, continue, and match |
| Modules | Standard-library and local-file imports |
| Error handling | Current Option, Result, ?, and cleanup conventions |
| FFI | Interoperability with host functions |
| Generics | Function-template monomorphization and limitations |
| Semantics | Defined behavior and restrictions |

## Standard library

The stdlib/ directory is the authoritative list of N++ modules. Start with the overview, error conventions, and stdlib/README.md.

| Area | References |
|---|---|
| I/O, files, environment, process | I/O, filesystem, environment, OS helpers, system, shell |
| Text, strings, time, math | text, strings, time, math, datetime |
| Data and storage | JSON, database, memory, collections, map, set, deque |
| Randomness and identifiers | random, UUID, base64, crypto |
| Vectors and 2D helpers | vec2, vec3, physics2d, tilemap, pathfinding2d, UI, audio |
| Accounting helpers | accounting handbook |

Not every module is available through every backend. In particular, host-library-backed networking, database, graphics, audio, and UI APIs require their runtime dependencies and may be outside the built-in native subset.

## Runtime and applications

| Area | References |
|---|---|
| Runtime overview | Runtime architecture |
| Graphics | 2D graphics and 3D graphics |
| Interaction | Input, UI, audio |
| Simulation | Physics, particles, ECS, scenes |
| Application examples | Examples index, game examples, graphics examples, audio examples |
| Project templates | Templates |

## Tools and integration

| Page | Purpose |
|---|---|
| CLI commands | npp command reference |
| Formatter and linter | Source formatting and checks |
| Documentation generator | npp doc behavior |
| Language server | LSP capabilities and limitations |
| VS Code extension | Editor installation and configuration |
| Backend explainer | npp explain-backend |
| Benchmarks | npp bench and performance measurement |
| Embedding | Embed N++ in another application |
| Packages | Local package manifests and vendoring |

## Internals and contributors

| Page | Purpose |
|---|---|
| Architecture and repository layout | Code organization |
| Compiler pipeline | Front end to code generation |
| Memory model | Value storage and pointer constraints |
| Interpreter design, VM guide, JIT guide | Execution modes |
| Native backend and backend handbook | Code generation and limitations |
| Building | CMake and dependencies |
| Testing | CTest inventory and test strategy |
| Debugging | Compiler diagnostics |
| Roadmap | Planned work, not a feature guarantee |
| Contributing | Development workflow |
| Release notes | Version 2.1.2 changes |

Other reference pages are grouped under build/, guides/, handbook/, packages/, templates/, and runtime/.
