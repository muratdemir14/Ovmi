# Building Ovmi

Requirements: CMake 3.16+ and a C++17 compiler.

```sh
cmake -S . -B build -DOVMI_BUILD_TESTS=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Run the prototype with `./build/ovmi --help` or `./build/ovmi --demo`. On Windows, the executable is under the selected build configuration directory.

The demo executes a tiny in-memory instruction sequence. It does not boot an ISO or launch a guest operating system.
