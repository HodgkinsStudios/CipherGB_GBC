#!/usr/bin/env bash
# End-to-end legacy SRAM/RTC fallback, central writes, identity isolation and priority.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TEMP=$(mktemp -d); trap 'rm -rf "$TEMP"' EXIT
export HOME="$TEMP/home" XDG_CONFIG_HOME="$TEMP/config" SDL_AUDIODRIVER=dummy
unset XDG_DATA_HOME
mkdir -p "$HOME" "$TEMP/a" "$TEMP/b"
python3 - "$TEMP" <<'PY'
from pathlib import Path
import sys,time,struct
root=Path(sys.argv[1]); rom=bytearray(32768);rom[0x100:0x103]=b'\xc3\x00\x01';rom[0x134:0x13b]=b'STORAGE';rom[0x147]=0x10;rom[0x149]=2
for sub,val in [('a',0x35),('b',0x76)]:
 p=root/sub/'same.gb';p.write_bytes(rom);Path(str(p)+'.sav').write_bytes(bytes([val])*8192);Path(str(p)+'.rtc').write_bytes(b'CGTS'+struct.pack('<Q',int(time.time())-60))
PY
c++ -std=c++17 -O2 "$ROOT/tests/ZipRomGuiExit.cpp" -lX11 -o "$TEMP/quit"
run() { timeout 20s xvfb-run -a bash -c 'set -e; "$1" "$2" & pid=$!; trap '\''kill "$pid" 2>/dev/null || true'\'' EXIT; "$3"; wait "$pid"' _ "$ROOT/built/CipherGB_GBC" "$1" "$TEMP/quit"; }
run "$TEMP/a/same.gb"
run "$TEMP/b/same.gb"
python3 - "$TEMP" <<'PY'
from pathlib import Path
import sys
r=Path(sys.argv[1]);root=r/'home/.local/share/HodgkinsStudios/CipherGB_GBC/Saves';saves=list(root.rglob('same.gb.sav'));assert len(saves)==2,saves
assert sorted(p.read_bytes()[0] for p in saves)==[0x35,0x76]
for p in saves: assert p.with_suffix('.rtc').read_bytes()[:4]==b'CGTS'
for sub,val in [('a',0x35),('b',0x76)]: assert (r/sub/'same.gb.sav').read_bytes()==bytes([val])*8192
(r/'a/same.gb.sav').write_bytes(bytes([0x99])*8192)
PY
run "$TEMP/a/same.gb"
python3 - "$TEMP" <<'PY'
from pathlib import Path
import sys
r=Path(sys.argv[1]);saves=list((r/'home/.local/share/HodgkinsStudios/CipherGB_GBC/Saves').rglob('same.gb.sav'));assert sorted(p.read_bytes()[0] for p in saves)==[0x35,0x76];assert (r/'a/same.gb.sav').read_bytes()[0]==0x99
print('PASS: default root, SRAM and RTC migration, distinct same-name ROMs, central priority, legacy files retained')
PY
