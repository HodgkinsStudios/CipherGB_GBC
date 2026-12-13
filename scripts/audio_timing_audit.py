#!/usr/bin/env python3
"""Compare SameSuite APU test signatures between two independent library builds.
Revision-specific/non-passing signatures are evidence, not blanket hardware FAILs.
"""
import argparse,ctypes as C,csv,hashlib,pathlib,zipfile,concurrent.futures
from audio_audit import api
class CPU(C.Structure):
 _fields_=[('pc',C.c_uint16),('sp',C.c_uint16)]+[(x,C.c_uint8) for x in 'afbcdehl']+[('ime',C.c_uint8),('halted',C.c_uint8),('tcycles',C.c_uint64)]
def run(task):
 stage,libdir,model,name,rom=task
 a=api(libdir,model);lib=C.CDLL(str(pathlib.Path(libdir).resolve()/('libCipher'+model+'_Core.so')));cpu_fn=getattr(lib,('ciphergb' if model=='GB' else 'ciphergbc')+'_debug_cpu');cpu_fn.argtypes=[C.c_void_p,C.POINTER(CPU)];cpu_fn.restype=C.c_int
 c=a['create']();rc=a['load_rom'](c,rom,len(rom));s=CPU()
 try:
  if rc==0:
   for _ in range(200):a['run_frame'](c)
   cpu_fn(c,C.byref(s))
  regs=tuple(getattr(s,r) for r in 'bcdehl');sig=regs==(3,5,8,13,21,34)
  # DMG has only two applicable SameSuite APU cases according to bundled README.
  # The CGB silicon revision is not uniform across these tests; preserve raw evidence.
  return dict(stage=stage,model=model,rom=name,sha256=hashlib.sha256(rom).hexdigest(),status='PASS_SIGNATURE' if rc==0 and sig else 'UNVERIFIED',load_code=rc,frames=200 if rc==0 else 0,pc=hex(s.pc),regs=' '.join(map(str,regs)),halted=s.halted)
 finally:a['destroy'](c)
def main():
 p=argparse.ArgumentParser();p.add_argument('--before',required=True);p.add_argument('--after',required=True);p.add_argument('--romdir',required=True);p.add_argument('--out',required=True);a=p.parse_args();tasks=[]
 with zipfile.ZipFile(pathlib.Path(a.romdir)/'game-boy-test-roms-v7.0.zip') as z:
  for n in z.namelist():
   if not n.startswith('same-suite/apu/') or not n.endswith(('.gb','.gbc')):continue
   b=z.read(n)
   for stage,libdir in [('before',a.before),('after',a.after)]:
    tasks.append((stage,libdir,'GBC',n,b))
    if pathlib.Path(n).name in ('div_write_trigger.gb','div_write_trigger_10.gb'):tasks.append((stage,libdir,'GB',n,b))
 with concurrent.futures.ProcessPoolExecutor(max_workers=4) as pool,open(a.out,'w') as f:
  w=None
  for fut in concurrent.futures.as_completed([pool.submit(run,t) for t in tasks]):
   r=fut.result();print(r,flush=True)
   if w is None:w=csv.DictWriter(f,fieldnames=r);w.writeheader()
   w.writerow(r);f.flush()
if __name__=='__main__':main()
