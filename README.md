# simple-redis

Minimal C++20 project scaffold with CMake, Catch2, compiler warnings (`-Wall -Wextra`), and an optional ASan/UBSan build.

## Prerequisites

- macOS: Xcode Command Line Tools (`xcode-select --install`)
- CMake 3.20+
- Ninja (optional; any CMake generator works)
- `clang-format` (optional, for formatting)
- Network access on the first configure so CMake `FetchContent` can download Catch2 (`v3.8.1`).

## Build and Test

```sh
# Configure and build (default)
cmake -S . -B build -G Ninja
cmake --build build

# Run tests
ctest --test-dir build --output-on-failure

# Run the server placeholder executable
./build/simple_redis_server
```

## Build with ASan / UBSan

```sh
cmake -S . -B build-san -G Ninja -DENABLE_SANITIZERS=ON
cmake --build build-san
ctest --test-dir build-san --output-on-failure
```

## Formatting

```sh
# Check formatting
clang-format --dry-run --Werror src/*.hpp src/*.cpp tests/*.cpp

# Format in place
clang-format -i src/*.hpp src/*.cpp tests/*.cpp
```

## Layout

- `src/` — library (`simple_redis_lib`) and server executable (`simple_redis_server`)
- `tests/` — Catch2 tests (`simple_redis_tests`)
- `docs/` — `design.md` and `decisions.md`
- `bench/` — benchmark directory
