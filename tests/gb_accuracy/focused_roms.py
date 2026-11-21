#!/usr/bin/env python3
"""Reproduce named DMG-only tests from user's external archives.
Reads archives and reference PNGs; never bundles ROM images or modifies source.
"""
import argparse, csv, fnmatch, importlib.util, json, os, sys
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor

BASE=Path(__file__).resolve().parent
SPEC=importlib.util.spec_from_file_location('gbsourcebaseline', BASE/'baseline_runner.py')
baseline=importlib.util.module_from_spec(SPEC);SPEC.loader.exec_module(baseline)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--core',type=Path,default=Path(__file__).resolve().parents[2]/'built/libCipherGB_Core.so.0.1.0')
    p.add_argument('--archive-dir', type=Path, default=Path(os.environ.get('CIPHER_GB_ROM_DIRECTORY','/mnt/data')))
    p.add_argument('--previous-baseline',type=Path,help='Original baseline CSV needed only with --failed-only')
    p.add_argument('--patterns', nargs='+', default=['gbmicrotest/*.gb'])
    p.add_argument('--output',type=Path)
    p.add_argument('--failed-only',action='store_true')
    p.add_argument('--max-frames',type=int,help='Optional faster diagnostics. Do not use as authoritative checkpoint baseline unless results have been compared to standard frame budgets.')
    args=p.parse_args()
    baseline.CORE=args.core.resolve()
    baseline.ARCHIVES=[args.archive_dir/n for n in ('game-boy-test-roms-v7.0.zip','gb-test-roms-master.zip','MoonEye Tests.zip')]
    rows,_,_=baseline.get_items()
    rows=[r for r in rows if not r['duplicate_of'] and any(fnmatch.fnmatch(r['rom'],q) or fnmatch.fnmatch(r['rom'].split('/')[-1],q) for q in args.patterns)]
    if args.failed_only:
        if not args.previous_baseline:
            p.error('--failed-only requires --previous-baseline PATH_TO_BASELINE_CSV')
        with args.previous_baseline.open(newline='') as f:
            failures={r['rom_sha256'] for r in csv.DictReader(f) if r['status']=='FAIL'}
        rows=[r for r in rows if r['rom_sha256'] in failures]
    if args.max_frames is not None:
        for r in rows: r['frames']=min(r['frames'],args.max_frames)
    baseline.setup_worker()
    with ThreadPoolExecutor(max_workers=4) as e:
        results=list(e.map(baseline.assess, rows))
    results.sort(key=lambda r:r['rom'])
    if args.output:
        args.output.parent.mkdir(parents=True,exist_ok=True)
        with args.output.open('w') as f:
            writer=csv.DictWriter(f,fieldnames=sorted({k for r in results for k in r}));writer.writeheader();writer.writerows(results)
    from collections import Counter
    print('COUNTS',json.dumps(Counter(x['status'] for x in results)),'TOTAL',len(results))
    for r in results:
        print(f"{r['status']:11s} {r['rom'].split('/')[-1]:55s} {r.get('ff80',''):>2s} {r.get('ff81',''):>2s} {r.get('ff82',''):>2s} {r.get('screen_diff_pixels',''):>5} {r.get('evidence','')[:65]}")
if __name__=='__main__':main()
