#!/usr/bin/env bash
# Build both emulator cores and frontend, all test targets, and run CTest.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cmake -S "$ROOT" -B "$ROOT/build/test" -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_FRONTEND=ON -DCIPHER_BUILD_TESTS=ON
cmake --build "$ROOT/build/test" --parallel "$(nproc)"
ctest --test-dir "$ROOT/build/test" --output-on-failure
printf '\nAll test and emulator outputs: %s/built/\n' "$ROOT"
