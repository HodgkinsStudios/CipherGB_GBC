#!/usr/bin/env python3
"""Paired deterministic regression test for all historical GB PASS/FAIL rows.
Compares exact observable results to ACC014, not a new external hardware oracle.
"""
import csv,ctypes as c,hashlib,zipfile,sys,concurrent.futures,collections
from pathlib import Path
class CPU(c.Structure):
 _fields_=[('pc',c.c_uint16),('sp',c.c_uint16)]+[(x,c.c_uint8) for x in 'afbcdehl']+[('ime',c.c_uint8),('halted',c.c_uint8),('tcycles',c.c_uint64)]
def init(parent,final,archives):
 global apis,root,zips
 root=Path(archives);zips={};apis=[]
 for path in [parent,final]:
  lib=c.CDLL(path); funcs={}
  for name,ret,args in [('create',c.c_void_p,[]),('destroy',None,[c.c_void_p]),('load_rom',c.c_int,[c.c_void_p,c.c_void_p,c.c_size_t]),('run_frame',None,[c.c_void_p]),('debug_cpu',c.c_int,[c.c_void_p,c.POINTER(CPU)]),('framebuffer',c.c_void_p,[c.c_void_p]),('serial_output',c.c_char_p,[c.c_void_p]),('invalid_opcodes',c.c_uint32,[c.c_void_p]),('frame_count',c.c_uint64,[c.c_void_p]),('audio_read',c.c_size_t,[c.c_void_p,c.c_void_p,c.c_size_t]),('battery_size',c.c_size_t,[c.c_void_p]),('export_battery',c.c_int,[c.c_void_p,c.c_void_p,c.c_size_t]),('set_rtc_unix_time',None,[c.c_void_p,c.c_uint64])]:
   f=getattr(lib,'ciphergb_'+name);f.restype=ret;f.argtypes=args;funcs[name]=f
  apis.append(funcs)
def run(r):
 a=r['archive'];z=zips.setdefault(a,zipfile.ZipFile(root/a)) if a not in zips else zips[a]
 data=z.read(r['rom']);assert hashlib.sha256(data).hexdigest()==r['sha256'];n=int(r['gb_frames']);digests=[]
 for f in apis:
  obj=f['create']();assert obj
  try:
   f['set_rtc_unix_time'](obj,1700000000);rc=f['load_rom'](obj,c.create_string_buffer(data),len(data));h=hashlib.sha256();h.update(str(rc).encode())
   if rc==0:
    for _ in range(n):f['run_frame'](obj)
    cpu=CPU();f['debug_cpu'](obj,c.byref(cpu));h.update(str(tuple(getattr(cpu,k) for k,_ in CPU._fields_)).encode());h.update(c.string_at(f['framebuffer'](obj),23040*4));h.update(f['serial_output'](obj) or b'');h.update(str((f['invalid_opcodes'](obj),f['frame_count'](obj))).encode());pcm=(c.c_int16*32768)();count=f['audio_read'](obj,pcm,32768);h.update(c.string_at(pcm,count*2));size=f['battery_size'](obj)
    if size:
     b=c.create_string_buffer(size);assert f['export_battery'](obj,b,size)==0;h.update(b.raw)
   digests.append(h.hexdigest())
  finally:f['destroy'](obj)
 return [r['sha256'],r['rom'],r['gb_status'],n,*digests,'MATCH' if digests[0]==digests[1] else 'CHANGED']
def main():
 parent,final,archives=sys.argv[1:];rows=[r for r in csv.DictReader(open('docs/ACCURACY_RESULTS.csv')) if r['gb_status'] in ('PASS','FAIL')];counts=collections.Counter()
 with concurrent.futures.ProcessPoolExecutor(max_workers=4,initializer=init,initargs=(parent,final,archives)) as pool,open(Path(__file__).with_name('gb_parent_compare.csv'),'w',newline='') as o:
  w=csv.writer(o);w.writerow(['sha256','rom','historical_status','frames','parent_observable_sha256','current_observable_sha256','comparison'])
  for i,r in enumerate(pool.map(run,rows,chunksize=2),1):
   counts[r[-1]]+=1;w.writerow(r)
   if i%100==0:print(i,dict(counts),flush=True)
 print('FINAL',len(rows),dict(counts),flush=True)
 if counts['CHANGED']:sys.exit(1)
if __name__=='__main__':main()
