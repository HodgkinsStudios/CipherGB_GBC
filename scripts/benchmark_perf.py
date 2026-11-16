#!/usr/bin/env python3
"""Measure unconstrained GB-core speed; no ROM or test data bundled.
Usage: python3 scripts/benchmark_perf.py /path/to/rom.gb [frames=900]
"""
from pathlib import Path
import statistics
import subprocess
import sys
import time

ROOT=Path(__file__).resolve().parents[1]
ROM=Path(sys.argv[1]) if len(sys.argv)>1 else None
if ROM is None or not ROM.is_file():sys.exit(__doc__)
FRAMES=int(sys.argv[2]) if len(sys.argv)>2 else 900
EXE=ROOT/'built/tests/cipher_headless'
if not EXE.exists():sys.exit('Build with -DCIPHER_BUILD_TESTS=ON first')
values=[];hashes=[]
for i in range(5):
    before=time.perf_counter()
    result=subprocess.run([str(EXE),str(ROM),str(FRAMES)],capture_output=True,text=True,check=False)
    after=time.perf_counter()
    if result.returncode:sys.exit('Emulator probe failed: '+result.stderr)
    vals=next((line for line in result.stdout.splitlines() if line.startswith('screen_hash=')), 'missing')
    hashes.append(vals)
    values.append(after-before)
median=statistics.median(values)
print('Frames:',FRAMES,'Median seconds:',round(median,4))
print('Unthrottled real-time multiplier:',round(FRAMES/(median*(4194304/70224)),2))
print('Results consistent:',len(set(hashes))==1,'Final',hashes[0])
print('Desktop FPS target: 4194304/70224 = 59.7275; benchmark does not measure LCD presentation/audio timing.')
