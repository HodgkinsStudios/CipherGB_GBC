#!/usr/bin/env python3
"""Run older Wilbertpol Mooneye .gb ROMs, save literal DMG framebuffer evidence.

This is a *probe*, not an OCR/classification tool. Older tests frequently report
TEST FAILED through the video framebuffer rather than the Fibonacci register
signature. Read screenshots before changing the documented manual verdict.

Usage:
  python3 scripts/wilbertpol_visual_probe.py --rom-archive /path/to/game-boy-test-roms-v7.0.zip \
      --frames 240 --output /tmp/cipher-wilbertpol --subset FAIL_VISUAL_CONFIRMED

Pillow is required for PNGs. This script loads the independent DMG core only;
it does not change emulator state, binaries, hardware behavior, or pass criteria.
"""
from __future__ import annotations
import argparse
import csv
import ctypes as ct
import hashlib
from pathlib import Path
import zipfile

class CPU(ct.Structure):
    _fields_ = [("pc",ct.c_uint16),("sp",ct.c_uint16)] + [(n,ct.c_uint8) for n in 'afbcdehl'] + [("ime",ct.c_uint8),("halted",ct.c_uint8),("tcycles",ct.c_uint64)]


def run():
    ap = argparse.ArgumentParser(description=__doc__)
    root = Path(__file__).resolve().parents[1]
    ap.add_argument('--core',type=Path,default=root/'built/libCipherGB_Core.so.0.1.0')
    ap.add_argument('--rom-archive',type=Path,required=True)
    ap.add_argument('--manifest',type=Path,default=root/'docs/evidence/CP38_WILBERTPOL_RESULTS.csv')
    ap.add_argument('--output',type=Path,required=True)
    ap.add_argument('--frames',type=int,default=240)
    ap.add_argument('--subset', choices=['ALL','PASS_CPU_SIGNATURE','FAIL_VISUAL_CONFIRMED'],default='ALL')
    ap.add_argument('--limit',type=int,default=0,help='Process only first N eligible ROMs (smoke tests)')
    args=ap.parse_args()
    if args.frames<1: ap.error('--frames must be positive')
    from PIL import Image
    args.output.mkdir(parents=True,exist_ok=True)
    lib=ct.CDLL(str(args.core.resolve()))
    lib.ciphergb_create.restype=ct.c_void_p
    lib.ciphergb_destroy.argtypes=[ct.c_void_p]
    lib.ciphergb_load_rom.argtypes=[ct.c_void_p,ct.c_void_p,ct.c_size_t];lib.ciphergb_load_rom.restype=ct.c_int
    lib.ciphergb_run_frame.argtypes=[ct.c_void_p]
    lib.ciphergb_debug_cpu.argtypes=[ct.c_void_p,ct.POINTER(CPU)]
    lib.ciphergb_framebuffer.argtypes=[ct.c_void_p];lib.ciphergb_framebuffer.restype=ct.POINTER(ct.c_uint32)
    lib.ciphergb_invalid_opcodes.argtypes=[ct.c_void_p];lib.ciphergb_invalid_opcodes.restype=ct.c_uint32
    with args.manifest.open(newline='') as f: rows=list(csv.DictReader(f))
    rows=[r for r in rows if r['cp38_observed_status']!='SKIP_CGB_ONLY' and (args.subset=='ALL' or r['cp38_observed_status']==args.subset)]
    if args.limit:rows=rows[:args.limit]
    report=[]
    with zipfile.ZipFile(args.rom_archive) as z:
        for row in rows:
            data=z.read(row['test_rom'])
            core=lib.ciphergb_create()
            if not core:raise RuntimeError('could not create GB core')
            try:
                buf=(ct.c_uint8*len(data)).from_buffer_copy(data)
                if lib.ciphergb_load_rom(core,buf,len(data))!=0:raise RuntimeError('ROM load failed: '+row['test_rom'])
                for _ in range(args.frames):lib.ciphergb_run_frame(core)
                cpu=CPU();lib.ciphergb_debug_cpu(core,ct.byref(cpu))
                fb=lib.ciphergb_framebuffer(core)
                pixels=[(int(fb[k])>>16&255,int(fb[k])>>8&255,int(fb[k])&255) for k in range(160*144)]
                image=Image.new('RGB',(160,144));image.putdata(pixels)
                image_path=args.output/(str(row['index']).zfill(2)+'_'+Path(row['test_rom']).stem+'.png')
                image.save(image_path)
                regs=[int(getattr(cpu,r)) for r in 'bcdehl']
                # CPU register signature only; *not* a synonym for visual PASS/FAIL
                signature='FIBONACCI' if regs==[3,5,8,13,21,34] else 'OTHER'
                report.append({'index':row['index'],'test_rom':row['test_rom'],'frames':args.frames,
                    'cpu_signature':signature,'manual_cp38_verdict':row['cp38_observed_status'],
                    'pc':f'{cpu.pc:04x}','b':cpu.b,'c':cpu.c,'d':cpu.d,'e':cpu.e,'h':cpu.h,'l':cpu.l,
                    'invalid_opcodes':lib.ciphergb_invalid_opcodes(core),'framebuffer_sha256':hashlib.sha256(image.tobytes()).hexdigest(),
                    'screenshot_file':image_path.name})
                print(f"{row['index']} {Path(row['test_rom']).stem}: {signature}; observed={row['cp38_observed_status']}; image={image_path.name}",flush=True)
            finally:lib.ciphergb_destroy(core)
    with (args.output/'capture_results.csv').open('w',newline='') as f:
        if report:
            w=csv.DictWriter(f,fieldnames=report[0].keys());w.writeheader();w.writerows(report)
    print(f'Saved {len(report)} images and capture_results.csv in {args.output}')

if __name__=='__main__':run()
