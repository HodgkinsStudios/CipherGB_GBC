#!/usr/bin/env bash
# Verify real frontend ZIP launches, GB/CGB auto selection, clean exit,
# and battery-save filename with synthetic game cartridges only.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
command -v xvfb-run >/dev/null || { echo "xvfb-run required" >&2; exit 2; }
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
python3 - "$TMP" <<'PY'
import os, sys, zipfile
root=sys.argv[1]
for name,color,method in [('test-dmg.zip',False,zipfile.ZIP_STORED),('test-cgb.ZIP',True,zipfile.ZIP_DEFLATED)]:
    rom=bytearray(32768)
    rom[0x100]=0
    title=b'CGBZIPTEST' if color else b'GBZIPTEST'
    rom[0x134:0x134+len(title)]=title
    rom[0x143]=0xC0 if color else 0
    rom[0x147]=0x03 # MBC1+RAM+battery
    rom[0x148]=0
    rom[0x149]=0x02 # 8KiB SRAM
    with zipfile.ZipFile(os.path.join(root,name),'w',compression=method) as z:
        z.writestr('readme.txt','Synthetic ROM only')
        z.writestr('rom/'+('test.gbc' if color else 'test.gb'),rom)
PY
c++ -std=c++17 -Wall -Wextra "$ROOT/tests/ZipRomGuiExit.cpp" -lX11 -o "$TMP/exit_gui"
for pair in 'test-dmg.zip GB' 'test-cgb.ZIP GBC'; do
    read -r archive model <<< "$pair"
    logfile="$TMP/$archive.log"
    export XDG_DATA_HOME="$TMP/data-$archive"
    export ZIP_SMOKE_BIN="$ROOT/built/CipherGB_GBC" ZIP_SMOKE_ROM="$TMP/$archive" ZIP_SMOKE_EXIT="$TMP/exit_gui" ZIP_SMOKE_LOG="$logfile"
    timeout 12s xvfb-run -a bash -c '
        set -e
        export XDG_CONFIG_HOME="$(mktemp -d)" SDL_AUDIODRIVER=dummy CIPHERGB_ROM_LOG=1
        "$ZIP_SMOKE_BIN" "$ZIP_SMOKE_ROM" >"$ZIP_SMOKE_LOG" 2>&1 & pid=$!
        trap '\''kill "$pid" 2>/dev/null || true; rm -rf "$XDG_CONFIG_HOME"'\'' EXIT
        "$ZIP_SMOKE_EXIT"
        wait "$pid"
    '
    grep -q "ROM loaded: core=$model .* source=ZIP entry=rom/test.g" "$logfile" || { cat "$logfile"; exit 1; }
    save=$(find "$XDG_DATA_HOME/HodgkinsStudios/CipherGB_GBC/Saves" -name "$archive.sav" -type f)
    test -n "$save" && test ! -e "$TMP/$archive.sav" || { echo "Missing central ZIP battery save for $archive"; exit 1; }
    test "$(wc -c < "$save")" = 8192 || { echo "Unexpected battery save size"; exit 1; }
    echo "PASS: $archive -> $model, clean exit, 8192-byte battery save"
done
