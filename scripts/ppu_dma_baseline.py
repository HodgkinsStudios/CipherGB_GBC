#!/usr/bin/env python3
# CipherGB — Created by Jacob Hodgkins
# Extra DMG-oriented PPU/OAM-DMA Mooneye acceptance tests. Not a CTest gate.
import pathlib,subprocess,sys,tempfile,zipfile,concurrent.futures
ROOT=pathlib.Path(__file__).resolve().parents[1]
EXE=ROOT/'built/tests/cipher_headless'

def run(entry):
    name,path=entry
    try:
        p=subprocess.run([str(EXE),str(path),'500'],capture_output=True,text=True,timeout=30)
        status='PASS' if p.returncode==0 and 'mooneye_signature=YES' in p.stdout else ('ERROR' if p.returncode else 'NO SIGNATURE')
    except subprocess.TimeoutExpired:status='TIMEOUT'
    return name,status

def main():
    if len(sys.argv)<2:raise SystemExit('Usage: ppu_dma_baseline.py test_archive.zip [report.md]')
    output=pathlib.Path(sys.argv[2]) if len(sys.argv)>2 else ROOT/'build/reports/PPU_DMA_BASELINE.md'
    with tempfile.TemporaryDirectory(prefix='ciphergb_ppu_') as temp:
        candidates=[]
        with zipfile.ZipFile(sys.argv[1]) as z:
            for f in z.infolist():
                if f.filename.startswith('mooneye-test-suite/acceptance/') and f.filename.endswith('.gb') and ('/ppu/' in f.filename or '/oam_dma/' in f.filename):
                    p=pathlib.Path(temp)/(str(len(candidates))+'.gb');p.write_bytes(z.read(f))
                    candidates.append((f.filename,p))
        with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:result=list(pool.map(run,candidates))
    passed=sum(1 for _,v in result if v=='PASS')
    lines=['# extra PPU and OAM DMA acceptance baseline','Created by Jacob Hodgkins','',f'Input: `{pathlib.Path(sys.argv[1]).name}` (not redistributed).','Forced DMG post-boot, 500 frames per ROM. PASS means the expected register signature; other results are inconclusive until individually diagnosed.','',f'**PASS signatures: {passed}/{len(result)}**','','| ROM | Result |','|---|---|']
    lines.extend(f'| `{a}` | {b} |' for a,b in result)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text('\n'.join(lines)+'\n')
    print('PPU+OAM-DMA:',passed,'/',len(result),'PASS signatures')
    print('Report:',output)
if __name__=='__main__':main()
