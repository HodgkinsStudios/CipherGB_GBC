#!/usr/bin/env python3
# CipherGB — Created by Jacob Hodgkins
"""Reproducible CP11 CPU test baseline; no copyrighted ROMs stored in source.

Usage: python3 scripts/rom_baseline.py /path/to/game-boy-test-roms-v7.0.zip [report.md]
Notes: DMG-mode only; other hardware-mode suites are intentionally excluded.
"""
import concurrent.futures
import pathlib
import subprocess
import sys
import tempfile
import zipfile
from datetime import datetime, timezone

ROOT = pathlib.Path(__file__).resolve().parents[1]
EXE = ROOT / 'built/tests/cipher_headless'


def run(test):
    kind, name, filename, frames = test
    try:
        job = subprocess.run([str(EXE), str(filename), str(frames)],
                             capture_output=True, text=True, timeout=30, check=False)
        output = job.stdout
        good = ('\nPassed\n' in output) if kind == 'Blargg' else ('mooneye_signature=YES' in output)
        message = 'PASS' if good and job.returncode == 0 else 'NOT PASSED'
        if job.returncode: message = 'ERROR'
        return kind, name, frames, message, job.returncode
    except subprocess.TimeoutExpired:
        return kind, name, frames, 'TIMEOUT', -1


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    archive = pathlib.Path(sys.argv[1])
    report = pathlib.Path(sys.argv[2]) if len(sys.argv)>2 else ROOT/'build/reports/ROM_BASELINE.md'
    tests = []
    with tempfile.TemporaryDirectory(prefix='ciphergb_baseline_') as directory:
        with zipfile.ZipFile(archive) as z:
            for entry in sorted(z.infolist(), key=lambda e:e.filename):
                path = entry.filename
                if not path.endswith('.gb') or entry.file_size > 1024*1024:
                    continue
                if path.startswith('blargg/cpu_instrs/individual/'):
                    kind='Blargg'; frames=1600
                elif path.startswith('mooneye-test-suite/acceptance/') and '/ppu/' not in path and '/oam_dma/' not in path:
                    kind='Mooneye';frames=500
                else:
                    continue
                destination = pathlib.Path(directory)/f'{len(tests):03d}.gb'
                destination.write_bytes(z.read(entry))
                tests.append((kind,path,destination,frames))
        with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
            results = list(pool.map(run,tests))
    groups = ('Blargg','Mooneye')
    total={x:sum(1 for t in results if t[0]==x) for x in groups}
    passed={x:sum(1 for t in results if t[0]==x and t[3]=='PASS') for x in groups}
    lines = [
        '# reproducible ROM baseline',
        'Created by Jacob Hodgkins', '',
        f'Test archive: `{archive.name}` (input only; not bundled).',
        'Hardware mode: forced DMG (`gb`). Blargg: 1,600 frames. Mooneye selection: 500 frames.',
        'Blargg PASS requires an explicit serial `Passed` line. Mooneye PASS requires the known final B,C,D,E,H,L signature (3,5,8,13,21,34).',
        'A missing PASS is NOT a confirmed hardware accuracy failure: tests may still be running, be designed for another model, or require longer frames. No sound/display-based pass is inferred.',
        '',
        '| Group | Confirmed PASS | Tested |', '|---|---:|---:|',
    ]
    for x in groups:
        lines.append(f'| {x} | {passed[x]} | {total[x]} |')
    lines+=['','| Suite | ROM | Frames | Result |','|---|---|---:|---|']
    for kind,name,frames,status,exitcode in results:
        lines.append(f'| {kind} | `{name}` | {frames} | {status} |')
    lines += ['', '## Limitations',
              '- This limited suite is not a whole-system or compatibility percentage.',
              '- Individual Mooneye ROMs can be designed for specific revision/hardware variants.',
              '- Sound tests, PPU image comparisons and RTC tests are not covered by these summary results.',
              '- The headless runner uses the core serial test-output capture shim; it does not validate serial-link electrical timing.', '']
    report.parent.mkdir(parents=True,exist_ok=True)
    report.write_text('\n'.join(lines))
    for x in groups: print(f'{x}: {passed[x]}/{total[x]} PASS')
    print('Report:',report)

if __name__ == '__main__':main()
