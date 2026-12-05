#!/usr/bin/env bash
# Compatibility entry point: complete CMake build and CTest.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
exec "$ROOT/scripts/build-all.sh" "$@"
