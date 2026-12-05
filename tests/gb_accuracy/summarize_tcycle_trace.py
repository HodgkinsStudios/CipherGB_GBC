#!/usr/bin/env python3
"""Validate a per-T-clock diagnostic trace and report exact observed changes.

This is a trace consistency audit, NOT a hardware pass/fail oracle. Recorded
signal edges must be compared with independent DMG hardware observations.
"""
import argparse
import csv
from collections import Counter
from pathlib import Path


def summarize(path:Path):
    with path.open(newline='') as f:rows=list(csv.DictReader(f))
    if not rows:raise ValueError('empty trace')
    keys=('tcycle','pc','a','ime','halted','ly','ppu_line','dot','stat_mode',
          'stat_irq_line','if','ie','pixel_x','transfer_end')
    if not all(k in rows[0] for k in keys):raise ValueError('missing trace fields')
    events=[]
    for idx,row in enumerate(rows):
        tc=int(row['tcycle'])
        if idx and tc!=int(rows[idx-1]['tcycle'])+1:
            raise ValueError(f'non-consecutive T-clock at {tc}')
        if not (0<=int(row['ly'])<=153 and 0<=int(row['dot'])<=455 and
                0<=int(row['stat_mode'])<=3 and int(row['stat_irq_line']) in (0,1)):
            raise ValueError(f'invalid PPU trace state at {tc}')
        if idx:
            prev=rows[idx-1]
            changes={k:(prev[k],row[k]) for k in ('ly','ppu_line','dot','stat_mode',
                     'stat_irq_line','if','ie','ime','halted','a','pc')
                     if row[k]!=prev[k]}
            if changes and any(k in changes for k in ('ly','stat_mode','stat_irq_line','if','ie')):
                events.append((tc,changes))
    print(f'{path.name}: {len(rows)} consecutive DMG T-clocks, {len(events)} selected signal changes')
    for tc,changes in events:
        print(f'  T={tc}: '+', '.join(f'{k} {a}->{b}' for k,(a,b) in changes.items()))
    return Counter({k:len([1 for _,c in events if k in c]) for k in ('ly','stat_mode','stat_irq_line','if','ie')})

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('trace',type=Path,nargs='+')
    args=p.parse_args()
    for path in args.trace:summarize(path)
