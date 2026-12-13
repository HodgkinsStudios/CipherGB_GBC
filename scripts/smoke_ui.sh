#!/usr/bin/env bash
# CipherGB — Created by Jacob Hodgkins
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
command -v xvfb-run >/dev/null || { echo "xvfb-run not installed: install xvfb"; exit 2; }
c++ -std=c++17 -Wall -Wextra "$ROOT/tests/GuiSmoke.cpp" -lX11 -o "$ROOT/built/tests/cipher_gui_smoke"
GUI_SMOKE_ROOT="$ROOT" xvfb-run -a bash -c '
set -e
export XDG_CONFIG_HOME="$(mktemp -d)"
export XDG_DATA_HOME="$XDG_CONFIG_HOME/data"
export SDL_AUDIODRIVER=dummy
"$GUI_SMOKE_ROOT/built/CipherGB_GBC" & pid=$!
trap '\''kill "$pid" 2>/dev/null || true; wait "$pid" 2>/dev/null || true; rm -rf "$XDG_CONFIG_HOME"'\'' EXIT
"$GUI_SMOKE_ROOT/built/tests/cipher_gui_smoke"
test -f "$XDG_DATA_HOME/HodgkinsStudios/CipherGB_GBC/Settings/controls.cfg"
wait "$pid"
'
