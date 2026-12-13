#!/usr/bin/env bash
# CP32 real X11 viewport, palette menu and compatibility smoke checks.
# Requires: Xvfb, xvfb-run, a C++17 compiler, libX11 development headers.
# Runs synthetic, freely reproducible ROM only. Nothing is installed.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TEMP="$(mktemp -d)"
trap 'rm -rf "$TEMP"' EXIT
python3 - "$TEMP/synthetic.gb" <<'PY'
from pathlib import Path
import sys
rom=bytearray(32768)
rom[0x100:0x103]=b'\xc3\x00\x01'
Path(sys.argv[1]).write_bytes(rom)
PY
for name in GuiAppearanceSmoke GuiSmoke GuiPixelSmoke GuiDualCoreSmoke ZipRomGuiExit GuiDesktopFeatures GuiHostFeatures GuiPreferencesSmoke; do
    c++ -std=c++17 -O2 "$ROOT/tests/$name.cpp" -lX11 -o "$TEMP/$name"
    mkdir -p "$TEMP/config-$name"
    export CIPHER_CP32_TEMP="$TEMP" CIPHER_CP32_TEST="$name"
    echo "X11 smoke: $name"
    timeout 35s xvfb-run -a -s '-screen 0 1600x1000x24' bash -c '
        set -eu
        export XDG_CONFIG_HOME="$CIPHER_CP32_TEMP/config-$CIPHER_CP32_TEST"
        export XDG_DATA_HOME="$CIPHER_CP32_TEMP/data-$CIPHER_CP32_TEST"
        export SDL_AUDIODRIVER=dummy CIPHERGB_SPEED_LOG=1
        "$1/built/CipherGB_GBC" "$CIPHER_CP32_TEMP/synthetic.gb" >"$CIPHER_CP32_TEMP/$CIPHER_CP32_TEST.app.log" 2>&1 & pid=$!
        trap '\''kill -KILL "$pid" 2>/dev/null || true'\'' EXIT
        sleep 0.30
        timeout 28s "$CIPHER_CP32_TEMP/$CIPHER_CP32_TEST"
    ' _ "$ROOT"
done
echo '0.4 GUI: 8/8 X11 integrations PASS'
