#!/usr/bin/env python3
"""Run matched baseline/current core pairs on qualified GBC LCD and Mooneye verdicts.
Use the original chart's expected hex and frame budget, not filenames as verdicts.
Unknown glyphs or invalid opcodes never become a PASS. Preserve baseline evidence.
"""
import argparse, csv, ctypes as ct, hashlib, zipfile, pathlib, concurrent.futures, collections
import gbc_baseline as b
from gambatte_hex import evaluate, dma_fixture_glyphs, GLYPHS

def init(core, directory):
    b.LIB_PATH=pathlib.Path(core); b.setup_worker()
    global base, archives
    base=pathlib.Path(directory); archives={}

def run(row):
    n=row['rom']; a=row['archive']; expected=row['gbc_expected_hex']; method=row['gbc_method']
    if a=='local standalone': rom=(base/n).read_bytes()
    else:
        if a not in archives: archives[a]=zipfile.ZipFile(base/a)
        rom=archives[a].read(n)
    assert hashlib.sha256(rom).hexdigest()==row['sha256'],n
    obj=b.LIB.ciphergbc_create(); regs=b.CPU()
    try:
        rc=b.LIB.ciphergbc_load_rom(obj,ct.create_string_buffer(rom),len(rom))
        if rc: return [row['sha256'],n,row['gbc_status'],'LOAD_ERROR','','',0,rc,'','','']
        frames=int(row['gbc_frames'] or 500); stable=0; prev=None
        for i in range(frames):
            b.LIB.ciphergbc_run_frame(obj)
            if method=='CPU register signature':
                b.LIB.ciphergbc_debug_cpu(obj,ct.byref(regs)); sig=tuple(getattr(regs,x) for x in 'bcdehl')
                stable=stable+1 if sig==prev and sig in ((3,5,8,13,21,34),(66,)*6) else 0;prev=sig
                if stable>=3:break
        b.LIB.ciphergbc_debug_cpu(obj,ct.byref(regs));sig=tuple(getattr(regs,x) for x in 'bcdehl')
        invalid=b.LIB.ciphergbc_invalid_opcodes(obj); obs='';diff='';font=''
        if method=='Hexadecimal LCD oracle':
            pixels=b.LIB.ciphergbc_framebuffer(obj)[:23040]
            try:glyphs=dma_fixture_glyphs(rom);font='validated ROM table'
            except ValueError:glyphs=GLYPHS;font='legacy fixed table'
            if any(x not in glyphs for x in expected):status='UNVERIFIED'
            else:
                ok,obs,diff=evaluate(pixels,expected,glyphs)
                status='PASS' if ok else 'FAIL' if '?' not in obs else 'UNVERIFIED'
        else:
            status='PASS' if sig==(3,5,8,13,21,34) else 'FAIL' if sig==(66,)*6 and row['suite']=='mooneye-test-suite' else 'UNVERIFIED'
        if invalid:status='UNVERIFIED'
        return [row['sha256'],n,row['gbc_status'],status,expected,obs,i+1,rc,invalid,','.join(map(str,sig)),font]
    finally:b.LIB.ciphergbc_destroy(obj)

def main():
    p=argparse.ArgumentParser();p.add_argument('--core',required=True);p.add_argument('--archive-dir',required=True);p.add_argument('--chart',required=True);p.add_argument('--output',required=True);p.add_argument('--workers',type=int,default=4);a=p.parse_args()
    with open(a.chart) as f: rows=[r for r in csv.DictReader(f) if r['gbc_status'] in ('PASS','FAIL') and ((r['gbc_method']=='Hexadecimal LCD oracle' and r['gbc_expected_hex']) or r['gbc_method']=='CPU register signature')]
    with concurrent.futures.ProcessPoolExecutor(max_workers=a.workers,initializer=init,initargs=(a.core,a.archive_dir)) as pool,open(a.output,'w',newline='') as f:
        w=csv.writer(f);w.writerow(['sha256','rom','original','status','expected','observed','frames','load','invalid','registers','font']);counts=collections.Counter()
        for i,r in enumerate(pool.map(run,rows,chunksize=4),1):
            w.writerow(r);counts[r[3]]+=1
            if i%200==0:print(i,len(rows),dict(counts),flush=True)
    print('FINAL',len(rows),dict(counts),hashlib.sha256(pathlib.Path(a.core).read_bytes()).hexdigest(),flush=True)
if __name__=='__main__':main()
