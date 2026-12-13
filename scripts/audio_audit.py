#!/usr/bin/env python3
"""Direct core PCM and Blargg SRAM-oracle probe (user ROM archives required)."""
import argparse,ctypes as C,csv,hashlib,io,pathlib,zipfile,wave,array,concurrent.futures

def api(libdir,model):
 l=C.CDLL(str(pathlib.Path(libdir).resolve()/('libCipher'+model+'_Core.so')));p='ciphergb' if model=='GB' else 'ciphergbc';ptr=C.c_void_p
 def f(n,r,*a):
  x=getattr(l,p+'_'+n);x.restype=r;x.argtypes=list(a);return x
 return {n:f(n,r,*a) for n,r,a in [('create',ptr,()),('destroy',None,(ptr,)),('load_rom',C.c_int,(ptr,ptr,C.c_size_t)),('run_frame',None,(ptr,)),('run_cycles',None,(ptr,C.c_uint32)),('audio_read',C.c_size_t,(ptr,C.POINTER(C.c_int16),C.c_size_t)),('debug_read',C.c_uint8,(ptr,C.c_uint16)),('set_audio_mask',None,(ptr,C.c_uint8))]}
def test(task):
 libdir,model,name,rom=task;a=api(libdir,model);c=a['create']();err=a['load_rom'](c,rom,len(rom));code=None;frame=0;text=''
 try:
  if err==0:
   for frame in range(1,3601):
    a['run_frame'](c)
    if frame%5:continue
    r=lambda x:a['debug_read'](c,x)
    if bytes(r(x) for x in range(0xa001,0xa004))==b'\xde\xb0\x61':
     code=r(0xa000)
     if code!=128:
      s=bytearray()
      for x in range(0xa004,0xa404):
       b=r(x)
       if not b:break
       s.append(b)
      text=s.decode('ascii','replace');break
  return dict(model=model,rom=name,sha256=hashlib.sha256(rom).hexdigest(),status='PASS' if code==0 else 'FAIL' if code is not None and code!=128 else 'UNVERIFIED',code=code,frames=frame,load_code=err,text=text)
 finally:a['destroy'](c)
def main():
 p=argparse.ArgumentParser();p.add_argument('--libdir',required=True);p.add_argument('--romdir',required=True);p.add_argument('--out',required=True);p.add_argument('--suite',action='store_true');args=p.parse_args();out=pathlib.Path(args.out);out.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(pathlib.Path(args.romdir)/'Nintendo - Game Boy.zip') as z:
  n=next(n for n in z.namelist() if n.startswith('Tetris (World)'));sub=zipfile.ZipFile(io.BytesIO(z.read(n)));rom=sub.read(sub.namelist()[0]);print('Tetris',sub.namelist()[0],hashlib.sha256(rom).hexdigest(),flush=True)
 rows=[]
 for model in ('GB','GBC'):
  a=api(args.libdir,model)
  for mask in (15,1,2,4,8):
   c=a['create']();assert a['load_rom'](c,rom,len(rom))==0;a['set_audio_mask'](c,mask);samples=array.array('h');b=(C.c_int16*4096)()
   for i in range(100):
    a['run_cycles'](c,4194);k=a['audio_read'](c,b,4096);samples.extend(b[:k]);r=lambda x:a['debug_read'](c,x)
    rows.append(dict(model=model,mask=mask,ms=i+1,n=k,peak=max(map(abs,b[:k]),default=0),nr52=hex(r(0xff26)),nr50=hex(r(0xff24)),nr51=hex(r(0xff25))))
   for _ in range(120):
    a['run_frame'](c);k=a['audio_read'](c,b,4096);samples.extend(b[:k])
   with wave.open(str(out/f'tetris_{model}_mask{mask}.wav'),'wb') as w:w.setparams((1,2,32768,0,'NONE','not compressed'));w.writeframes(samples.tobytes())
   a['destroy'](c)
 with open(out/'tetris_startup.csv','w') as f:w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
 if args.suite:
  tasks=[]
  with zipfile.ZipFile(pathlib.Path(args.romdir)/'gb-test-roms-master.zip') as z:
   for name in z.namelist():
    for model,suite in [('GB','dmg_sound'),('GBC','cgb_sound')]:
     if f'/{suite}/rom_singles/' in name and name.endswith('.gb'):tasks.append((args.libdir,model,name,z.read(name)))
  with concurrent.futures.ProcessPoolExecutor(max_workers=4) as pool,open(out/'blargg_sound.csv','w') as f:
   w=None
   for fut in concurrent.futures.as_completed([pool.submit(test,t) for t in tasks]):
    r=fut.result();print(r,flush=True)
    if w is None:w=csv.DictWriter(f,fieldnames=r);w.writeheader()
    w.writerow(r);f.flush()
if __name__=='__main__':main()
