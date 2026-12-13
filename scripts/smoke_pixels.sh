#!/usr/bin/env bash
# CipherGB — Created by Jacob Hodgkins
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
c++ -std=c++17 -O2 -Wall -Wextra "$ROOT/tests/GuiPixelSmoke.cpp" -lX11 -o "$ROOT/built/tests/cipher_gui_pixels"
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
python3 - "$temp/render.gb" <<'PY'
import sys
rom=bytearray(32768)
rom[0x100:0x102]=b'\x18\xfe'
rom[0x134:0x13c]=b'PPUTEST0'
open(sys.argv[1],'wb').write(rom)
PY
GUI_SMOKE_ROOT="$ROOT" ROM_PATH="$temp/render.gb" XDG_CONFIG_HOME="$temp/config" XDG_DATA_HOME="$temp/data" xvfb-run -a bash -c '
export SDL_AUDIODRIVER=dummy
"$GUI_SMOKE_ROOT/built/CipherGB_GBC" "$ROM_PATH" & pid=$!
trap '\''kill -KILL "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :'\'' EXIT
"$GUI_SMOKE_ROOT/built/tests/cipher_gui_pixels"
'
