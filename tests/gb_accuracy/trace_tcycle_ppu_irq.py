#!/usr/bin/env python3
"""Opt-in per-T-clock DMG STAT/IF tracer (diagnostic shared library only).

Build with -DCIPHER_BUILD_DMG_TICK_TRACE=ON and point --core at
built/libCipherGB_TCycleTrace.so.0.1.0, NOT the production GB/GBC core.
The instrumented core observes post-dot hardware state without changing it.
ROMs must be user supplied externally; hash checking is strongly encouraged.
"""
from __future__ import annotations
import argparse
import ctypes as ct
import csv
import hashlib
import os
from pathlib import Path
import zipfile


class CPU(ct.Structure):
    _fields_ = [('pc',ct.c_uint16),('sp',ct.c_uint16)] + [(n,ct.c_uint8) for n in 'afbcdehl'] + [('ime',ct.c_uint8),('halted',ct.c_uint8),('tcycles',ct.c_uint64)]


def run(core:Path, rom:bytes, output:Path, start:int, end:int, max_tcycles:int)->dict:
    # The diagnostic library reads these envvars on its *first tick*.
    os.environ['CIPHER_DMG_TTRACE_FILE'] = str(output.resolve())
    os.environ['CIPHER_DMG_TTRACE_START'] = str(start)
    os.environ['CIPHER_DMG_TTRACE_END'] = str(end)
    lib=ct.CDLL(str(core.resolve()))
    lib.ciphergb_create.restype=ct.c_void_p
    lib.ciphergb_destroy.argtypes=[ct.c_void_p]
    lib.ciphergb_load_rom.argtypes=[ct.c_void_p,ct.c_void_p,ct.c_size_t]
    lib.ciphergb_load_rom.restype=ct.c_int
    lib.ciphergb_run_cycles.argtypes=[ct.c_void_p,ct.c_uint32]
    lib.ciphergb_debug_cpu.argtypes=[ct.c_void_p,ct.POINTER(CPU)]
    lib.ciphergb_debug_read.argtypes=[ct.c_void_p,ct.c_uint16]
    lib.ciphergb_debug_read.restype=ct.c_uint8
    c=lib.ciphergb_create()
    if not c:raise RuntimeError('core allocation failed')
    buf=ct.create_string_buffer(rom)
    try:
        if lib.ciphergb_load_rom(c,buf,len(rom))!=0:raise RuntimeError('ROM rejected by core')
        lib.ciphergb_run_cycles(c,max_tcycles)
        snap=CPU();lib.ciphergb_debug_cpu(c,ct.byref(snap))
        out=dict(pc=f'{snap.pc:04x}',tcycles=snap.tcycles,ff80=f'{lib.ciphergb_debug_read(c,0xff80):02x}',ff81=f'{lib.ciphergb_debug_read(c,0xff81):02x}',ff82=f'{lib.ciphergb_debug_read(c,0xff82):02x}')
    finally:
        lib.ciphergb_destroy(c)
    # fflush occurs when the requested end T-cycle is recorded; for a short
    # run with end beyond max cycles, the caller must not expect early data.
    return out


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--core',type=Path,required=True)
    p.add_argument('--archive-dir',type=Path,default=Path('/mnt/data'))
    p.add_argument('--archive',default='game-boy-test-roms-v7.0.zip')
    p.add_argument('--rom',required=True)
    p.add_argument('--expected-sha256',required=True)
    p.add_argument('--start',type=int,required=True)
    p.add_argument('--end',type=int,required=True)
    p.add_argument('--max-tcycles',type=int,default=0)
    p.add_argument('--output',type=Path,required=True)
    args=p.parse_args()
    if not (0<=args.start<args.end and args.end <= 10_000_000):p.error('invalid T-clock window')
    with zipfile.ZipFile(args.archive_dir/args.archive) as z:rom=z.read(args.rom)
    sha=hashlib.sha256(rom).hexdigest()
    if sha!=args.expected_sha256.lower():raise SystemExit(f'ROM SHA mismatch: actual {sha}')
    args.output.parent.mkdir(parents=True,exist_ok=True)
    max_ticks=args.max_tcycles or args.end
    if max_ticks<args.end:p.error('max-tcycles must cover end')
    out=run(args.core,rom,args.output,args.start,args.end,max_ticks)
    with args.output.open(newline='') as f:rows=list(csv.DictReader(f))
    observed=[int(row['tcycle']) for row in rows]
    expected=list(range(args.start,args.end+1))
    if observed!=expected:raise SystemExit(f'trace gap or duplicated T-clock: got {len(observed)} expected {len(expected)}')
    print(f'SHA256={sha}; {len(rows)} consecutive per-T-clock observations; final={out}; output={args.output}')

if __name__=='__main__':main()
