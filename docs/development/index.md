# Development

Guides for contributing to and developing N++.

## In This Section

| Topic | Description |
|-------|-------------|
| [Contributing](contributing.md) | Contribution guide |
| [Building from Source](building.md) | Build instructions |
| [Testing](testing.md) | Running tests |
| [Debugging](debugging.md) | Debugging tips |
| [Extending N++](extending.md) | Where to add modules, builtins, syntax, commands and targets |\n| [Repository Audit (2026-12-06)](audit-2026-12-06.md) | Confirmed CI findings and prioritized product roadmap |

## Quick Start

```bash
# Clone and build
git clone https://github.com/fanxcz/nplusplus.git
cd npp
cmake --preset=debug
cmake --build --preset=debug

# Run tests
ctest --test-dir build --output-on-failure
```