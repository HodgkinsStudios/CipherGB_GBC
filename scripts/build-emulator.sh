#!/usr/bin/env bash
# Build ONLY the production emulator and its two independent shared core libraries.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cmake -S "$ROOT" -B "$ROOT/build/emulator" -DCMAKE_BUILD_TYPE=Release -DCIPHER_BUILD_FRONTEND=ON -DCIPHER_BUILD_TESTS=OFF
cmake --build "$ROOT/build/emulator" --parallel "$(nproc)" --target CipherGB_GBC
printf '\nEmulator: %s/built/CipherGB_GBC\nCore libraries: %s/built/libCipherGB_Core.so and libCipherGBC_Core.so\n' "$ROOT" "$ROOT"
