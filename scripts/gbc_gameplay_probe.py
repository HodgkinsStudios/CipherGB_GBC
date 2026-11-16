#!/usr/bin/env python3
"""Deterministic input-driven GBC checkpoint comparison. Never packs ROM bytes.

Usage: python3 scripts/gbc_gameplay_probe.py <rom-directory> <output-json> [prior-core-lib]
The ROM directory is a private local test input, not a release artifact.
A screenshot isn't proof of game correctness; this records input, frame hash,
CPU PC and bad-opcode counts for 6 named games over 1200 frames.
"""
import ctypes as C,hashlib,json,pathlib,sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
class CPU(C.Structure):
 _fields_=[('pc',C.c_uint16),('sp',C.c_uint16)]+[(r,C.c_uint8) for r in 'afbcdehl']+[('ime',C.c_uint8),('halted',C.c_uint8),('tcycles',C.c_uint64)]
def probe(lib_path,rom):
 lib=C.CDLL(str(lib_path));lib.ciphergbc_create.restype=C.c_void_p
 lib.ciphergbc_load_rom.argtypes=[C.c_void_p,C.c_void_p,C.c_size_t]
 lib.ciphergbc_load_rom.restype=C.c_int
 lib.ciphergbc_set_buttons.argtypes=[C.c_void_p,C.c_uint8]
 lib.ciphergbc_run_frame.argtypes=[C.c_void_p]
 lib.ciphergbc_framebuffer.argtypes=[C.c_void_p];lib.ciphergbc_framebuffer.restype=C.POINTER(C.c_uint32)
 lib.ciphergbc_invalid_opcodes.argtypes=[C.c_void_p];lib.ciphergbc_invalid_opcodes.restype=C.c_uint32
 lib.ciphergbc_debug_cpu.argtypes=[C.c_void_p,C.POINTER(CPU)]
 lib.ciphergbc_destroy.argtypes=[C.c_void_p]
 data=rom.read_bytes();buf=(C.c_uint8*len(data)).from_buffer_copy(data)
 c=lib.ciphergbc_create();assert c and lib.ciphergbc_load_rom(c,buf,len(data))==0
 samples=[]
 try:
  for frame in range(1,1201):
   # CGB joypad bit layout matches the frontend mapping: 0x80=Start.
   buttons=(0x80 if any(p<=frame<p+7 for p in (100,420,700,1000)) else
            0x10 if any(p<=frame<p+7 for p in (290,800,1100)) else
            0x01 if 900<=frame<950 else 0)
   lib.ciphergbc_set_buttons(c,buttons);lib.ciphergbc_run_frame(c)
   if frame in (60,180,360,480,600,900,1200):
    fb=lib.ciphergbc_framebuffer(c)
    rgb=bytearray(160*144*3);colors=set()
    for i in range(160*144):
     col=fb[i]&0xffffff;colors.add(col);rgb[i*3:i*3+3]=bytes((col>>16,(col>>8)&255,col&255))
    cpu=CPU();lib.ciphergbc_debug_cpu(c,C.byref(cpu))
    samples.append({'frame':frame,'rgb_sha256':hashlib.sha256(rgb).hexdigest(),
                    'distinct_colors':len(colors),'pc':f'{cpu.pc:04x}',
                    'invalid_opcodes':lib.ciphergbc_invalid_opcodes(c)})
 finally:lib.ciphergbc_destroy(c)
 return samples
if __name__=='__main__':
 if len(sys.argv)<3:sys.exit(__doc__)
 inputs=pathlib.Path(sys.argv[1]);out=pathlib.Path(sys.argv[2]);
 checkpoint=int.from_bytes((ROOT/'checkpoint.num').read_bytes(),'big')
 current=f'CP{checkpoint}'
 previous=f'CP{checkpoint-1}'
 libs=[(current,ROOT/'built/libCipherGBC_Core.so')]
 if len(sys.argv)>3:libs.insert(0,(previous,pathlib.Path(sys.argv[3])))
 results=[]
 for rom in sorted(inputs.glob('*.gbc')):
  row={'game':rom.stem,'runs':{}}
  for label,lib in libs:row['runs'][label]=probe(lib,rom)
  if len(libs)>1:
   row['same_frame_hashes']=all(a['rgb_sha256']==b['rgb_sha256'] for a,b in zip(row['runs'][previous],row['runs'][current]))
   row['same_pc']=all(a['pc']==b['pc'] for a,b in zip(row['runs'][previous],row['runs'][current]))
  results.append(row);print(rom.stem, 'hash_parity=',row.get('same_frame_hashes'),'pc_parity=',row.get('same_pc'),flush=True)
 out.parent.mkdir(parents=True,exist_ok=True)
 out.write_text(json.dumps({'frames':1200,'input':'Start 100,420,700,1000; A 290,800,1100; Right 900-949',
   'caveat':'Smoke probe, not gameplay success or hardware accuracy certification','games':results},indent=2)+'\n')
