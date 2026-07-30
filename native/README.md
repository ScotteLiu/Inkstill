# Inkstill Native

Parallel C++20 and Qt 6.8.3 rewrite of Inkstill.

## Requirements

- CMake 3.28 or newer
- Qt 6.8.3 with Core, Gui, Quick, Quick Controls 2, and Test
- A C++20 compiler

## Configure and test

```sh
cmake -S native -B native/build -DCMAKE_BUILD_TYPE=Release
cmake --build native/build --config Release
ctest --test-dir native/build -C Release --output-on-failure
```

Run the app from the build output after a successful build.

On the current Windows development machine, the repeatable commands are:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\native-build.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\native-test.ps1
```

Create a self-contained Windows x64 portable archive:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\native-package.ps1
```

The archive is staged under `native/build-msvc/package`. Packaging runs Qt's
deployment scanner so required Qt plugins and QML modules travel with the
executable.

Measure first-frame startup, settled working set, and idle CPU from the portable
Release build:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\native-benchmark.ps1
```

The current Electron application remains the released reference implementation.
See [`docs/native`](../docs/native/README.md) for the roadmap and engineering log.
