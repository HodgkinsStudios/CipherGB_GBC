#!/usr/bin/env python3
# CipherGB CP07 — Created by Jacob Hodgkins
"""Headless visual/interaction smoke probe, no third-party dependencies.

Usage: python3 scripts/gameplay_probe.py /path/to/game.gb OUT_DIR [frames=600]
Presses START in timed bursts and A at later points, captures PPM
screen images at key points and writes measurements.json. This is NOT a
claim of playability; human review is needed for screenshots/gameplay.
"""
import ctypes as C
import hashlib
import json
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[1]
LIB=C.CDLL(str(ROOT/'built/libCipherGB_Core.so'))
LIB.ciphergb_create.restype=C.c_void_p
LIB.ciphergb_load_rom.argtypes=[C.c_void_p,C.c_void_p,C.c_size_t]
LIB.ciphergb_load_rom.restype=C.c_int
LIB.ciphergb_set_buttons.argtypes=[C.c_void_p,C.c_uint8]
LIB.ciphergb_run_frame.argtypes=[C.c_void_p]
LIB.ciphergb_framebuffer.argtypes=[C.c_void_p]
LIB.ciphergb_framebuffer.restype=C.POINTER(C.c_uint32)
LIB.ciphergb_invalid_opcodes.argtypes=[C.c_void_p]
LIB.ciphergb_invalid_opcodes.restype=C.c_uint32
LIB.ciphergb_destroy.argtypes=[C.c_void_p]

class CPU(C.Structure):
    _fields_=[('pc',C.c_uint16),('sp',C.c_uint16)]+[(r,C.c_uint8) for r in 'afbcdehl']+[('ime',C.c_uint8),('halted',C.c_uint8),('tcycles',C.c_uint64)]
LIB.ciphergb_debug_cpu.argtypes=[C.c_void_p,C.POINTER(CPU)]
LIB.ciphergb_debug_cpu.restype=C.c_int

def run(rom:Path,out:Path,frames:int):
    raw=rom.read_bytes()
    arr=(C.c_uint8*len(raw)).from_buffer_copy(raw)
    core=LIB.ciphergb_create()
    if not core: raise RuntimeError('core allocation failed')
    try:
        result=LIB.ciphergb_load_rom(core,arr,len(raw))
        if result: raise RuntimeError('ROM load rejected: '+str(result))
        out.mkdir(parents=True,exist_ok=True)
        points=set((60,180,360,600,900,960,1200,frames))
        results=[]
        for frame in range(1,frames+1):
            keys=0x80 if any(start<=frame<start+7 for start in (100,420,700,1000)) else (0x10 if any(start<=frame<start+7 for start in (290,800,1100)) else (1 if 900<=frame<950 else 0))
            LIB.ciphergb_set_buttons(core,keys)
            LIB.ciphergb_run_frame(core)
            if frame not in points:continue
            pixels=LIB.ciphergb_framebuffer(core)
            b=bytearray(160*144*3)
            colors=set()
            for i in range(160*144):
                pixel=pixels[i]&0xffffff
                colors.add(pixel)
                b[i*3:(i+1)*3]=bytes((pixel>>16,(pixel>>8)&255,pixel&255))
            payload=bytes(b)
            filename=f'frame_{frame:04d}.ppm'
            (out/filename).write_bytes(b'P6\n160 144\n255\n'+payload)
            cpu=CPU();LIB.ciphergb_debug_cpu(core,C.byref(cpu))
            results.append({'frame':frame,'file':filename,'sha256_rgb':hashlib.sha256(payload).hexdigest(),
                            'unique_colors':len(colors),'pc':f'{cpu.pc:04X}','halted':bool(cpu.halted),
                            'invalid_opcodes':LIB.ciphergb_invalid_opcodes(core)})
        report={'game':rom.name,'frames':frames,'input_script':'Start frames 100,420,700,1000 (7 frames each); A frames 290,800,1100 (7 frames each); Right frames 900-949',
                'captures':results}
        (out/'measurements.json').write_text(json.dumps(report,indent=2)+'\n')
        print(json.dumps(report))
    finally:LIB.ciphergb_destroy(core)

if __name__=='__main__':
    if len(sys.argv)<3:sys.exit(__doc__)
    run(Path(sys.argv[1]),Path(sys.argv[2]),int(sys.argv[3]) if len(sys.argv)>3 else 600)
