#!/usr/bin/env python3
"""Read-only DMG CPU/STAT/IF instruction-boundary trace.

This deliberately does NOT claim dot-accurate edge timestamps: the public
emulator API steps one COMPLETE CPU instruction at a time, so each row is a
before/after observation. Source ROM data lives in an external user archive.
No hardware state is modified and no game-specific emulation paths are used.
"""
import argparse
import csv
import ctypes as C
import hashlib
from pathlib import Path
import zipfile

class CPU(C.Structure):
    _fields_=[('pc',C.c_uint16),('sp',C.c_uint16)]+[(x,C.c_uint8) for x in 'afbcdehl']+[
        ('ime',C.c_uint8),('halted',C.c_uint8),('tcycles',C.c_uint64)]

def load_library(path):
    lib=C.CDLL(str(path.resolve()))
    lib.ciphergb_create.restype=C.c_void_p
    lib.ciphergb_destroy.argtypes=[C.c_void_p]
    lib.ciphergb_load_rom.argtypes=[C.c_void_p,C.c_void_p,C.c_size_t]
    lib.ciphergb_load_rom.restype=C.c_int
    lib.ciphergb_run_cycles.argtypes=[C.c_void_p,C.c_uint32]
    lib.ciphergb_debug_cpu.argtypes=[C.c_void_p,C.POINTER(CPU)]
    lib.ciphergb_debug_read.argtypes=[C.c_void_p,C.c_uint16]
    lib.ciphergb_debug_read.restype=C.c_uint8
    return lib

def capture(lib, data, max_tcycles, max_events, watch_pc):
    core=lib.ciphergb_create()
    if not core: raise RuntimeError('core allocation failed')
    rom=C.create_string_buffer(data)
    result=[]
    try:
        if lib.ciphergb_load_rom(core,rom,len(data))!=0:raise RuntimeError('ROM rejected by core')
        def snap():
            cpu=CPU();lib.ciphergb_debug_cpu(core,C.byref(cpu))
            return (cpu.pc,cpu.tcycles,cpu.ime,cpu.halted,
                    lib.ciphergb_debug_read(core,0xff41)&3,
                    lib.ciphergb_debug_read(core,0xff44),
                    lib.ciphergb_debug_read(core,0xff0f)&31,
                    lib.ciphergb_debug_read(core,0xffff)&31,
                    cpu.a)
        previous=snap()
        while previous[1]<max_tcycles and len(result)<max_events:
            # A 1-T request always completes at least one full instruction.
            lib.ciphergb_run_cycles(core,1)
            current=snap()
            pc,tc,ime,halted,mode,ly,iff,ie,a=previous
            newpc,newtc,newime,newhalted,newmode,newly,newif,newie,newa=current
            changed = (mode!=newmode or ly!=newly or iff!=newif or ie!=newie
                       or (pc not in (newpc,newpc-1) and newpc in watch_pc)
                       or pc in watch_pc or (newpc in watch_pc)
                       or halted!=newhalted)
            if changed:
                result.append(dict(cpu_start_tcycle=tc,cpu_end_tcycle=newtc,
                                   start_pc=f'{pc:04x}',end_pc=f'{newpc:04x}',
                                   source_opcode=f'{data[pc]:02x}' if pc<len(data) else '--',
                                   ly_before=ly,ly_after=newly,
                                   stat_mode_before=mode,stat_mode_after=newmode,
                                   if_before=f'{iff:02x}',if_after=f'{newif:02x}',
                                   ie_before=f'{ie:02x}',ie_after=f'{newie:02x}',
                                   a_before=f'{a:02x}',a_after=f'{newa:02x}',
                                   ime_before=ime,ime_after=newime,
                                   halted_before=halted,halted_after=newhalted,
                                   note='instruction-boundary observation; exact IRQ edge may occur inside this interval'))
            if current[1]<=previous[1]:raise RuntimeError('no forward CPU progress')
            previous=current
        return result,previous[1]
    finally:lib.ciphergb_destroy(core)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--core',type=Path,required=True)
    p.add_argument('--archive-dir',type=Path,default=Path('/mnt/data'))
    p.add_argument('--archive',default='game-boy-test-roms-v7.0.zip')
    p.add_argument('--rom',required=True,help='Archive member, e.g. gbmicrotest/hblank_int_scx1.gb')
    p.add_argument('--expected-sha256',default='',help='Optional exact ROM identity gate')
    p.add_argument('--max-tcycles',type=int,default=1400)
    p.add_argument('--max-events',type=int,default=300)
    p.add_argument('--watch-pc',action='append',default=[],help='Include observations at specified hex PC')
    p.add_argument('--output',type=Path,required=True)
    args=p.parse_args()
    archive=args.archive_dir/args.archive
    with zipfile.ZipFile(archive) as z:data=z.read(args.rom)
    sha=hashlib.sha256(data).hexdigest()
    if args.expected_sha256 and sha!=args.expected_sha256.lower():raise SystemExit('ROM checksum mismatch')
    events,stop=capture(load_library(args.core),data,args.max_tcycles,args.max_events,
                        {int(x,16) for x in args.watch_pc})
    args.output.parent.mkdir(parents=True,exist_ok=True)
    fields=list(events[0]) if events else ['cpu_start_tcycle','cpu_end_tcycle']
    with args.output.open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=fields);w.writeheader();w.writerows(events)
    print(f'{args.rom}: SHA256={sha} observations={len(events)} end_tcycles={stop}; {args.output}')

if __name__=='__main__':main()
