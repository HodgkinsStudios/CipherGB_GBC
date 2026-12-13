#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
command -v xvfb-run >/dev/null || { echo "xvfb-run required"; exit 2; }
c++ -std=c++17 -O2 -Wall -Wextra "$ROOT/tests/GuiDualCoreSmoke.cpp" -lX11 -o "$ROOT/built/tests/cipher_dualcore_gui"
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
python3 - "$TMP/test.gb" <<'PY'
import sys
r=bytearray(32768);r[0x100:0x102]=b'\x18\xfe';r[0x134:0x13a]=b'TOGGLE'
open(sys.argv[1],'wb').write(r)
PY
GUI_SMOKE_ROOT="$ROOT" ROM_PATH="$TMP/test.gb" XDG_CONFIG_HOME="$TMP/settings" XDG_DATA_HOME="$TMP/data" xvfb-run -a bash -c '
export SDL_AUDIODRIVER=dummy
"$GUI_SMOKE_ROOT/built/CipherGB_GBC" "$ROM_PATH" & pid=$!
trap '\''kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :'\'' EXIT
"$GUI_SMOKE_ROOT/built/tests/cipher_dualcore_gui"
'
