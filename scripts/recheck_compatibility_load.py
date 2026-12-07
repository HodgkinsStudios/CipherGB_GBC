#!/usr/bin/env python3
"""Recheck automatic loader results for the historical commercial inventory.
No ROM files are written; loader success is not a startup/gameplay PASS.
"""
import argparse, csv, ctypes, hashlib, io, pathlib, zipfile
from collections import Counter
from contextlib import ExitStack

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--archive-dir', required=True, type=pathlib.Path)
    p.add_argument('--built-dir', default='built', type=pathlib.Path)
    p.add_argument('--chart', default='docs/COMPATIBILITY_RESULTS.csv', type=pathlib.Path)
    p.add_argument('--output', required=True, type=pathlib.Path)
    a=p.parse_args()
    apis={}
    for core,lib in [('gb','libCipherGB_Core.so.0.3.1'),('gbc','libCipherGBC_Core.so.0.3.1')]:
        dll=ctypes.CDLL(str((a.built_dir/lib).resolve())); prefix='cipher'+core
        create=getattr(dll,prefix+'_create');create.restype=ctypes.c_void_p
        load=getattr(dll,prefix+'_load_rom');load.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t];load.restype=ctypes.c_int
        destroy=getattr(dll,prefix+'_destroy');destroy.argtypes=[ctypes.c_void_p]
        apis[core]=(create,load,destroy)
        print(core,hashlib.sha256((a.built_dir/lib).read_bytes()).hexdigest(),flush=True)
    counts=Counter(); a.output.parent.mkdir(parents=True,exist_ok=True)
    with ExitStack() as stack, a.chart.open(newline='') as f, a.output.open('w',newline='') as out:
        archives={};w=csv.writer(out);w.writerow(['id','sha256','core','historical_load_code','current_load_code','comparison'])
        for row in csv.DictReader(f):
            pack=row['pack']; name=row['rom']
            if pack not in archives: archives[pack]=stack.enter_context(zipfile.ZipFile(a.archive_dir/pack))
            outer,sep,inner=name.partition('::');raw=archives[pack].read(outer)
            if sep:
                with zipfile.ZipFile(io.BytesIO(raw)) as z:raw=z.read(inner)
            if hashlib.sha256(raw).hexdigest()!=row['sha256']:raise ValueError('Hash mismatch: '+name)
            for core,(create,load,destroy) in apis.items():
                if core=='gb' and row['gb_applicable']!='YES':continue
                obj=create()
                if not obj:raise RuntimeError('Core allocation failed')
                try:rc=load(obj,ctypes.create_string_buffer(raw),len(raw))
                finally:destroy(obj)
                previous=row[core+'_load_code']; match='MATCH' if str(rc)==previous else 'CHANGED'
                w.writerow([row['id'],row['sha256'],core,previous,rc,match]);counts[(core,match,rc)]+=1
    for k,v in sorted(counts.items()):print(*k,v)
    if any(k[1]=='CHANGED' for k in counts):raise SystemExit(1)
if __name__=='__main__':main()
