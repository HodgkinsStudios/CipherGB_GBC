#!/usr/bin/env python3
"""Join the focused CP002 evidence to the immutable historical accuracy index."""
import argparse, csv, hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('output',type=Path,help='explicit output CSV path (never the input file)')
a=parser.parse_args()
source=ROOT/'docs/ACCURACY_RESULTS.csv'
overlay=ROOT/'docs/accuracy/release/cp002_audio_overlay.csv'
if a.output.resolve() in (source.resolve(),overlay.resolve()):parser.error('choose a separate output file')
with overlay.open(newline='') as f:
 r=csv.DictReader(f);extra=r.fieldnames[1:];data={}
 for row in r:
  key=row.pop('sha256');assert key not in data;data[key]=row
assert len(data)==94
fallback={k:('' if k.endswith('_oracle') else 'NOT_RETESTED') for k in extra}
with source.open(newline='') as f,a.output.open('w',newline='') as o:
 r=csv.DictReader(f);w=csv.DictWriter(o,fieldnames=r.fieldnames+extra);w.writeheader();seen=set()
 for row in r:
  key=row['sha256'];seen.add(key);w.writerow({**row,**data.get(key,fallback)})
assert len(seen)==4630 and data.keys()<=seen
print('Expanded index SHA-256:',hashlib.sha256(a.output.read_bytes()).hexdigest())
