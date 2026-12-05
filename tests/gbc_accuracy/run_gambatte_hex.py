#!/usr/bin/env python3
"""Execute explicit CGB-C hexadecimal Gambatte cases, with atomic CSV output.
No audio, PNG, DMG-only or unspecified-model result is inferred from filename.
Boot ROM is bypassed; differences are measured results, not proof of hardware defects.
"""
import argparse, collections, concurrent.futures, csv, ctypes as ct, hashlib, json
from pathlib import Path
import zipfile
import gbc_baseline as b
from gambatte_hex import expected_hex, evaluate, dma_fixture_glyphs

def setup(core, archive, validated_font):
    global z, use_validated_font
    b.LIB_PATH=Path(core); b.setup_worker(); z=zipfile.ZipFile(archive)
    use_validated_font=validated_font

def run(task):
    n, expected=task; rom=z.read(n); h=hashlib.sha256(rom).hexdigest()
    glyphs=None
    if use_validated_font:
        try:
            glyphs=dma_fixture_glyphs(rom)
            if any(c not in glyphs for c in expected):raise ValueError('expected glyph absent')
        except ValueError:
            return [n,h,expected,'','UNVERIFIED_FONT','','','']
    obj=b.LIB.ciphergbc_create()
    try:
        if not obj: return [n,h,expected,'','CREATE_ERROR','','','']
        buf=ct.create_string_buffer(rom); rc=b.LIB.ciphergbc_load_rom(obj,buf,len(rom))
        if rc: return [n,h,expected,'','LOAD_ERROR',rc,'','']
        for _ in range(15): b.LIB.ciphergbc_run_frame(obj)
        p=b.LIB.ciphergbc_framebuffer(obj); ok,actual,diff=evaluate(p[:23040],expected,glyphs); invalid=b.LIB.ciphergbc_invalid_opcodes(obj)
        return [n,h,expected,actual,'INVALID_OPCODE' if invalid else 'PASS' if ok else 'HEX_DIFFERENCE',rc,diff,invalid]
    finally:
        if obj:b.LIB.ciphergbc_destroy(obj)

def main():
    p=argparse.ArgumentParser();p.add_argument('--core',type=Path,required=True);p.add_argument('--archive',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--workers',type=int,default=4);p.add_argument('--suite');p.add_argument('--validated-font',action='store_true',help='Use only independently recognized fixture glyph tables; mark unknown fonts UNVERIFIED_FONT (legacy default retained for reproducibility)');a=p.parse_args()
    with zipfile.ZipFile(a.archive) as archive:
        tasks=[(n,expected_hex(n)) for n in archive.namelist() if n.startswith('gambatte/') and expected_hex(n) and (not a.suite or n.split('/')[1]==a.suite)]
    counts=collections.Counter(); hashes=set(); rows=[]
    with concurrent.futures.ProcessPoolExecutor(max_workers=a.workers,initializer=setup,initargs=(a.core.resolve(),a.archive.resolve(),a.validated_font)) as pool:
        for i,r in enumerate(pool.map(run,tasks,chunksize=8),1):
            rows.append(r);counts[r[4]]+=1;hashes.add(r[1])
            if i%200==0: print(i,len(tasks),dict(counts),flush=True)
    assert len(rows)==len(tasks)
    a.output.parent.mkdir(parents=True,exist_ok=True);tmp=a.output.with_suffix('.tmp')
    with tmp.open('w',newline='') as f:
        w=csv.writer(f);w.writerow(['rom','sha256','expected','decoded','status','load','different_pixels','invalid_opcodes']);w.writerows(rows)
    tmp.replace(a.output)
    unique={ (r[1],r[2]):r for r in rows }
    print('FINAL',json.dumps(dict(entries=len(rows),unique_hashes=len(hashes),unique_hash_and_expected=len(unique),statuses=dict(counts),unique_hash_expected_statuses=dict(collections.Counter(r[4] for r in unique.values())),core_sha256=hashlib.sha256(a.core.read_bytes()).hexdigest())),flush=True)
if __name__=='__main__':main()
