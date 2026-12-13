#!/usr/bin/env python3
"""Validate the hash-indexed v0.3.1 evidence without running external ROMs."""
import csv, re
from collections import Counter
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
D = ROOT / 'docs'
E = D / 'accuracy/release'
def read(path):
    with path.open(newline='') as f:
        return list(csv.DictReader(f))
def indexed(rows):
    result = {r['sha256']: r for r in rows}
    assert len(result) == len(rows)
    assert all(re.fullmatch('[0-9a-f]{64}', k) for k in result)
    return result
def cells(line):
    return [x.strip() for x in line.strip('|').split('|')]
a = indexed(read(D/'ACCURACY_RESULTS.csv'))
c = indexed(read(D/'COMPATIBILITY_RESULTS.csv'))
q = indexed(read(E/'qualified.csv'))
s = indexed(read(E/'historical_passes.csv'))
g = indexed(read(E/'gb_parent_compare.csv'))
assert len(a) == 4630 and len(c) == 1382
assert Counter(r['acc015_tracking_status'] for r in a.values()) == {'PASS':2282,'FAIL':938,'UNVERIFIED':722,'MODEL_MISMATCH':688}
assert Counter(r['status'] for r in q.values()) == {'PASS':2203,'FAIL':928,'UNVERIFIED':52}
assert Counter(r['after_status'] for r in s.values()) == {'PASS':36,'VISUAL_DIFFERENCE':1}
assert not set(q)&set(s)
assert set(g)=={k for k,r in a.items() if r['gb_status'] in ('PASS','FAIL')}
assert len(g)==1207
for k,r in g.items():
    assert r['comparison']=='MATCH' and r['parent_observable_sha256']==r['current_observable_sha256']
    assert r['frames']==a[k]['gb_frames']==a[k]['v031_gb_parent_frames']
    assert r['historical_status']==a[k]['gb_status'] and a[k]['v031_gb_parent_comparison']=='MATCH'
seen=set()
for p in sorted((D/'accuracy').glob('PART_*.md')):
    for line in p.read_text().splitlines():
        if not line.startswith('| ') or not re.search(r'`[0-9a-f]{64}`',line): continue
        v=cells(line); k=v[2].strip('`'); r=a[k]; assert k not in seen; seen.add(k)
        expected=[r['suite'],r['rom'],f'`{k}`',r['gb_status'],r['gbc_status'],r['acc015_tracking_status'],r['acc015_gbc_after'],f"MATCH ({g[k]['frames']} frames)" if k in g else 'NOT_RETESTED']
        assert v==expected,(p,k,v,expected)
assert seen==set(a)
for k,r in a.items():
    assert r['acc015_gbc_after']==(q[k]['status'] if k in q else s[k]['after_status'] if k in s else 'NOT_RETESTED')
    if k not in g: assert r['v031_gb_parent_comparison']=='NOT_RETESTED'
seen=set()
for line in (D/'COMPATIBILITY.md').read_text().splitlines():
    if not line.startswith('| ') or not re.search(r'`[0-9a-f]{64}`',line): continue
    v=cells(line); k=v[2].strip('`'); r=c[k]; assert k not in seen; seen.add(k)
    assert v[:3]==[r['id'],r['name'],f'`{k}`'],(k,v)
    assert v[3:5]==[r[x+'_status'].replace('NOT_APPLICABLE','N/A') for x in ('gb','gbc')],(k,v)
    assert v[5:]==[r['v031_'+x+'_load_code'] or 'N/A' for x in ('gb','gbc')],(k,v)
assert seen==set(c)
load=read(E/'compatibility_load.csv'); assert len(load)==2363
seen=set()
for r in load:
    k=r['sha256']; model=r['core']; key=(k,model); assert key not in seen; seen.add(key)
    assert r['comparison']=='MATCH' and r['current_load_code']==r['historical_load_code']==c[k]['v031_'+model+'_load_code']
    assert r['id']==c[k]['id']
assert seen=={(k,m) for k,r in c.items() for m in ('gb','gbc') if r['v031_'+m+'_load_code']!=''}
print('PASS: 4,630 accuracy chart rows; 3,183 qualified + 37 supplemental records; 1,207 GB comparisons; 1,382 compatibility chart rows; 2,363 loader comparisons')

# Verify focused CP002 evidence is complete and references the historical index.
overlay = indexed(read(E/'cp002_audio_overlay.csv'))
assert len(overlay)==94 and set(overlay)<=set(a)
for model,expected in [('gb',{'PASS':9,'FAIL':3}),('gbc',{'PASS':12})]:
    records=[r for r in overlay.values() if r[f'cp002_{model}_audio_oracle'].startswith('Blargg')]
    assert Counter(r[f'cp002_{model}_audio_after'] for r in records)==expected
assert sum(r['cp002_gb_audio_after']!='NOT_RETESTED' for r in overlay.values())==14
assert sum(r['cp002_gbc_audio_after']!='NOT_RETESTED' for r in overlay.values())==82
print('PASS: CP002 focused audio overlay (94 distinct hashes, 96 model/ROM pairs)')
