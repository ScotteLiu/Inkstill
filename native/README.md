# Inkstill Native

Parallel C++20 and Qt 6.11 rewrite of Inkstill.

## Requirements

- CMake 3.28 or newer
- Qt 6.11 with Core, Gui, Quick, Quick Controls 2, and Test
- A C++20 compiler

## Configure and test

```sh
cmake -S native -B native/build -DCMAKE_BUILD_TYPE=Release
cmake --build native/build --config Release
ctest --test-dir native/build -C Release --output-on-failure
```

Run the app from the build output after a successful build.

The current Electron application remains the released reference implementation.
See [`docs/native`](../docs/native/README.md) for the roadmap and engineering log.
