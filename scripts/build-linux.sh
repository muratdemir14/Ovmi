#!/usr/bin/env sh
set -eu
cmake -S . -B build -DOVMI_BUILD_TESTS=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
