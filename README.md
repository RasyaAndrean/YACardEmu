# ArcadeCardEmu

A superior, drop-in alternative to [YACardEmu](https://github.com/GXTX/YACardEmu) for
emulating arcade magnetic card readers. Built in modern C++23 with structured error
handling, validated TOML config, a real test suite, and graceful Virtual Mode so it
runs with **no physical hardware**.

> **Status:** Phase 1 (core foundation) complete — project scaffold, config system,
> logging, and a clean error-handled startup that falls back to Virtual Mode.
> Hardware readers, storage engine, REST API, and the React UI land in later phases.

## Why not YACardEmu?

| | YACardEmu | ArcadeCardEmu |
|---|---|---|
| Card reader support | 3 models | 5+ models + Generic mode *(Phase 2)* |
| Error handling | minimal / silent crashes | structured codes + suggested fixes |
| Config format | INI (fragile) | TOML (validated, all errors at once) |
| Test coverage | 0% | Catch2 suite, growing toward ≥80% |
| Virtual mode | ❌ | ✅ zero-config, no hardware |
| Logging | minimal | spdlog: daily rotation, color, JSON |
| Docs / installer | sparse | comprehensive *(in progress)* |

## Quick start

### 1. Requirements
- CMake **3.25+**
- A C++23 compiler (GCC 13+, Clang 17+, or MSVC 19.38+)
- Network access on first configure (dependencies are fetched automatically)

Dependencies (spdlog, toml++, Catch2) are pulled in by CMake `FetchContent` — nothing
to install manually.

### 2. Build
```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```
Enable the test suite with `-DACE_BUILD_TESTS=ON`.

### 3. Run
```sh
./build/bin/ArcadeCardEmu
```
On first run with no config, ArcadeCardEmu writes a commented default to
`config/arcadecardemu.toml`, then starts in **Virtual Mode**:

```
[ace] [info]   ArcadeCardEmu v0.1.0
[ace] [info] No config found; wrote a default to 'config/arcadecardemu.toml'.
[ace] [warning] ERR_SERIAL_PORT_NOT_FOUND: ...no physical port was opened.
[ace] [info]   → Suggested fix: Falling back to Virtual Mode...
[ace] [info] Operating mode  : VIRTUAL (no physical hardware required)
[ace] [info] Startup complete.
```

## Command line

```
ArcadeCardEmu [options]
  -c, --config <path>   Path to TOML config (default: config/arcadecardemu.toml)
      --virtual         Force Virtual Mode
  -h, --help            Show help
  -v, --version         Show version
```

## Configuration

Config lives in `config/arcadecardemu.toml`. Every value is validated at startup; bad
values are reported **all at once** with the list of accepted values. See
[docs/CONFIG.md](docs/CONFIG.md) for the full reference.

## Tests

```sh
cmake -S . -B build -G Ninja -DACE_BUILD_TESTS=ON
cmake --build build --target ace_tests
./build/bin/ace_tests
ctest --test-dir build
```

## Project layout

```
src/
  core/      error model, logging, application lifecycle
  config/    TOML schema, loader, validator
  readers/   (Phase 2) per-hardware reader implementations
  web/       (Phase 3) HTTP server + REST API
  main.cpp   entry point — guarantees no unreported crash
ui/          (Phase 3) React 18 + Vite frontend
tests/       Catch2 unit + integration suites
docs/        configuration & hardware reference
```

## Design guarantees

1. **No silent crashes.** Every error is caught, logged with a stable code
   (`ERR_*`), a human message, and a suggested fix.
2. **Zero-config first run.** No file needed — comes up in Virtual Mode.
3. **Graceful degradation.** No hardware → Virtual Mode, never an abort.
4. **Validated config.** Malformed or out-of-range values are rejected with
   precise, actionable messages.

## License

TBD.
