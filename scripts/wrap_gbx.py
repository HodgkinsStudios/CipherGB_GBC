#!/usr/bin/env python3
"""Append explicit GBX 1.0 cartridge metadata; never edit or overwrite source ROM.
Select hardware from reliable cartridge evidence. This tool does not guess mappers.
"""
import argparse, hashlib, pathlib, struct

def build_footer(rom_bytes, mapper, ram_bytes=0, battery=False, rumble=False, timer=False):
    sizes={32768<<i for i in range(9)}|{72*16384,80*16384,96*16384}
    if rom_bytes not in sizes: raise ValueError('unsupported ROM geometry')
    if mapper not in ('ROM','MBC1','MB1M','MBC2','MBC3','MBC5'): raise ValueError('unsupported mapper')
    if mapper=='MBC2':
        if rom_bytes>0x40000 or ram_bytes!=512 or rumble or timer: raise ValueError('unsupported MBC2 configuration')
    else:
        if ram_bytes not in (0,2048,8192,32768,65536,131072): raise ValueError('unsupported SRAM geometry')
        if battery and not ram_bytes and not timer: raise ValueError('battery without RAM or timer')
        if mapper=='ROM' and (rom_bytes!=32768 or ram_bytes>8192): raise ValueError('unsupported ROM-only configuration')
        if mapper in ('MBC1','MB1M','MBC3') and (rom_bytes>0x200000 or ram_bytes>32768): raise ValueError('unsupported mapper geometry')
        if mapper=='MB1M' and rom_bytes!=0x100000: raise ValueError('MB1M requires 1 MiB')
        if rumble and (mapper!='MBC5' or ram_bytes>65536): raise ValueError('unsupported rumble configuration')
        if timer and (mapper!='MBC3' or not battery): raise ValueError('timer requires battery-backed MBC3')
    return struct.pack('>4s4BII32xIII4s',mapper.encode(),battery,rumble,timer,0,rom_bytes,ram_bytes,64,1,0,b'GBX!')

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('source',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);p.add_argument('--mapper',required=True,choices=['ROM','MBC1','MB1M','MBC2','MBC3','MBC5']);p.add_argument('--ram-bytes',type=int,default=0);p.add_argument('--battery',action='store_true');p.add_argument('--rumble',action='store_true');p.add_argument('--timer',action='store_true');p.add_argument('--expect-sha256');a=p.parse_args()
    if a.output.suffix.lower()!='.gbx':p.error('output must end in .gbx')
    if a.source.stat().st_size>0x800000:p.error('source exceeds supported 8 MiB ROM geometry')
    raw=a.source.read_bytes();sha=hashlib.sha256(raw).hexdigest()
    if a.expect_sha256 and sha!=a.expect_sha256.lower():p.error('source SHA-256 mismatch')
    try:footer=build_footer(len(raw),a.mapper,a.ram_bytes,a.battery,a.rumble,a.timer)
    except ValueError as e:p.error(str(e))
    with a.output.open('xb') as out:out.write(raw);out.write(footer)
    print('Original SHA-256:',sha);print('GBX SHA-256:',hashlib.sha256(raw+footer).hexdigest())
if __name__=='__main__':main()
