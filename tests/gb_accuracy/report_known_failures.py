#!/usr/bin/env python3
"""Group explicitly failing GBMicrotest cases and retain their raw result bytes.

This is a reporting tool only: it never runs, modifies, or labels the emulator.
No result is inferred from filenames; PASS/FAIL/UNVERIFIED comes from the
existing GBMicrotest FF82 oracle in the input CSV.
"""
import argparse
import csv
from collections import Counter
from pathlib import Path


def category(name):
    name = Path(name).name.lower()
    if name.startswith('hblank_') or name.startswith('int_hblank_'):
        return 'HBlank / STAT interrupt timing'
    if 'oam_int' in name or name.startswith('int_oam'):
        return 'OAM interrupt timing'
    if 'lyc' in name:
        return 'LYC coincidence / interrupt timing'
    if name.startswith('sprite'):
        return 'OBJ fetch / PPU stalls'
    if name.startswith('stat_write'):
        return 'STAT write-glitch timing'
    if name.startswith('halt'):
        return 'CPU HALT timing'
    return 'Other hardware timing'


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--results',required=True,type=Path)
    ap.add_argument('--output-md',required=True,type=Path)
    ap.add_argument('--output-csv',required=True,type=Path)
    args=ap.parse_args()
    with args.results.open(newline='',encoding='utf-8') as f:
        results=list(csv.DictReader(f))
    if len(results)!=512 or len({r['rom_sha256'] for r in results})!=512:
        raise SystemExit('Expected exactly 512 unique ROM checks')
    counts=Counter(r['status'] for r in results)
    if sum(counts.values())!=512 or set(counts)-{'PASS','FAIL','UNVERIFIED'}:
        raise SystemExit(f'Unexpected statuses: {counts}')
    failed=[]
    for r in results:
        if r['status']!='FAIL':continue
        if (r.get('ff82') or '').lower()!='ff':
            raise SystemExit('Explicit FAIL lacks FF82=ff oracle: '+r['rom'])
        observed=r.get('ff80','');expected=r.get('ff81','')
        try:delta=int(observed,16)-int(expected,16)
        except ValueError:delta=None
        failed.append({'group':category(r['rom']),'rom':Path(r['rom']).name,
            'observed_ff80':observed,'expected_ff81':expected,
            'signed_difference': '' if delta is None else delta,
            'rom_sha256':r['rom_sha256']})
    failed.sort(key=lambda r:(r['group'],r['rom']))
    args.output_csv.parent.mkdir(parents=True,exist_ok=True)
    with args.output_csv.open('w',newline='',encoding='utf-8') as f:
        w=csv.DictWriter(f,fieldnames=['group','rom','observed_ff80','expected_ff81','signed_difference','rom_sha256'])
        w.writeheader();w.writerows(failed)
    groups=Counter(x['group'] for x in failed)
    md=['# GBMicrotest remaining confirmed failures — grouped evidence','',
        f"Result counts: **{counts['PASS']} PASS / {counts['FAIL']} FAIL / {counts['UNVERIFIED']} UNVERIFIED** (512 unique ROMs).",'',
        'FAIL requires the documented GBMicrotest memory byte FF82=FF. FF80 and FF81 are the observed and expected test bytes respectively. The signed byte difference is only a diagnostic; it does **not** prove the number of clock cycles or the hardware defect.',
        '', '| Group | Confirmed failures |','|---|---:|']
    md.extend(f'| {group} | {count} |' for group,count in sorted(groups.items()))
    for group in sorted(groups):
        md.extend(['',f'## {group} ({groups[group]})','', '| ROM | FF80 observed | FF81 expected | Decimal difference |', '|---|---:|---:|---:|'])
        for row in failed:
            if row['group']==group:
                md.append(f"| `{row['rom']}` | `{row['observed_ff80']}` | `{row['expected_ff81']}` | {row['signed_difference']} |")
    md.extend(['','**Interpretation:** Test names group diagnostic targets; grouping does not certify a shared cause. Preserve all existing passing ROMs and Mooneye signatures before accepting hardware changes.',''])
    args.output_md.write_text('\n'.join(md),encoding='utf-8')
    print(f"PASS={counts['PASS']} FAIL={counts['FAIL']} UNVERIFIED={counts['UNVERIFIED']} groups={dict(groups)}")

if __name__=='__main__':main()
