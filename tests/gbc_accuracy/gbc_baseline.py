#!/usr/bin/env python3
"""Non-modifying CGB-core baseline for user-supplied external test ROM collections.
Records CPU signatures, serial text, documented GBMicrotest byte and CGB-reference
framebuffer differences. Conservative verdicts: unverified is not a confirmed FAIL.
No copyrighted test ROMs or screenshots are distributed in this script/report.
"""
from __future__ import annotations
import argparse,collections,concurrent.futures,csv,ctypes as ct,hashlib,io,json,re,time,zipfile,os
from pathlib import Path

BASE=Path(__file__).resolve().parents[2]
SOURCE=BASE
LIB_PATH=SOURCE/'built/libCipherGBC_Core.so.0.1.0'
ARCHIVE_DIR=Path(os.environ.get('CIPHER_GBC_ROM_DIRECTORY','/mnt/data'))
TEST_ZIPS=[ARCHIVE_DIR/n for n in ('game-boy-test-roms-v7.0.zip','gb-test-roms-master.zip','MoonEye Tests.zip','gbc_colorbars_v1.0..zip')]
LOCAL_ROM_NAMES=('bg_oam_priority.gbc','hblank_vram_dma.gbc','key0_lock_after_boot.gbc','mbc_oob_sram_mbc1.gbc','mbc_oob_sram_mbc3.gbc','mbc_oob_sram_mbc5.gbc','oam_internal_priority.gbc','ppu_disabled_state.gbc')
LIB=None
class CPU(ct.Structure):
 _fields_=[('pc',ct.c_uint16),('sp',ct.c_uint16)]+[(q,ct.c_uint8) for q in 'afbcdehl']+[('ime',ct.c_uint8),('halted',ct.c_uint8),('tcycles',ct.c_uint64)]

def setup_worker():
 global LIB
 LIB=ct.CDLL(str(LIB_PATH))
 LIB.ciphergbc_create.restype=ct.c_void_p
 LIB.ciphergbc_destroy.argtypes=[ct.c_void_p]
 LIB.ciphergbc_load_rom.argtypes=[ct.c_void_p,ct.c_void_p,ct.c_size_t];LIB.ciphergbc_load_rom.restype=ct.c_int
 LIB.ciphergbc_run_frame.argtypes=[ct.c_void_p]
 LIB.ciphergbc_debug_cpu.argtypes=[ct.c_void_p,ct.POINTER(CPU)];LIB.ciphergbc_debug_cpu.restype=ct.c_int
 LIB.ciphergbc_debug_read.argtypes=[ct.c_void_p,ct.c_uint16];LIB.ciphergbc_debug_read.restype=ct.c_uint8
 LIB.ciphergbc_serial_output.argtypes=[ct.c_void_p];LIB.ciphergbc_serial_output.restype=ct.c_char_p
 LIB.ciphergbc_invalid_opcodes.argtypes=[ct.c_void_p];LIB.ciphergbc_invalid_opcodes.restype=ct.c_uint32
 LIB.ciphergbc_framebuffer.argtypes=[ct.c_void_p];LIB.ciphergbc_framebuffer.restype=ct.POINTER(ct.c_uint32)

def group(archive,n):
 if archive=='gb-test-roms-master.zip':return 'blargg'
 if archive=='MoonEye Tests.zip':return 'mooneye-test-suite'
 if archive=='gbc_colorbars_v1.0..zip':return 'gbc-colorbars'
 if archive=='local standalone':return 'local-cgb-diagnostics'
 return n.split('/')[0]

def frames_for(g,n):
 if g=='gambatte':return 15 # suite specifies 15 LCD frames
 if g=='gbmicrotest':return 35 if 'is_if_set_during_ime0' in n else 4
 if g=='blargg':
  if '/cpu_instrs/cpu_instrs.gb' in n:return 3600
  if '/cgb_sound/cgb_sound.gb' in n:return 2500
  if '/dmg_sound/dmg_sound.gb' in n:return 2500
  if '/oam_bug/oam_bug.gb' in n:return 1800
  if '/cpu_instrs/individual/' in n:return 1600
  if '/cgb_sound/rom_singles/' in n:return 2400
  if '/dmg_sound/rom_singles/' in n:return 2400
  return 350
 if g.startswith('mooneye-test-suite'):return 500
 if g=='same-suite':return 200
 if g=='age-test-roms':return 200
 if g=='mealybug-tearoom-tests':return 120
 if g in ('cgb-acid-hell','cgb-acid2','dmg-acid2','gbc-colorbars'):return 120
 if g=='local-cgb-diagnostics':return 240
 return 120

def reference_for(z,n,g):
 names=z.NameToInfo;stem=n.rsplit('.',1)[0];parent=stem.rsplit('/',1)[0]
 if g=='gambatte':
  candidates=[stem+'_cgb04c.png',stem+'.png',re.sub(r'_out(?:audio)?[0-9a-f]+$','',stem)+'_cgb04c.png']
 elif g=='mealybug-tearoom-tests':
  candidates=[stem+'_cgb_c.png',stem+'_cgb_d.png',stem+'_cgb.png']
 elif g=='mooneye-test-suite' or g=='mooneye-test-suite-wilbertpol':
  candidates=[stem+'-cgb.png']
 elif g in ('cgb-acid2','cgb-acid-hell'):
  candidates=[stem+'.png', parent+'/'+g+'.png']
 elif g=='age-test-roms':
  candidates=[stem+'_cgb_c.png',stem+'_cgb04c.png',stem+'.png']
 elif g=='scribbltests':
  candidates=[stem+'-cgb.png',stem+'-cgb-dmg.png']
 elif g=='blargg':
  candidates=[stem+'-cgb.png',stem+'-cgb-c.png',stem+'-dmg-cgb.png']
 else:candidates=[stem+'.png']
 return next((x for x in candidates if x in names), '')

def model_check(g,n):
 # A filename can target an entirely different model or an earlier CGB silicon revision.
 low=n.lower()
 if g=='gbmicrotest':return 'DMG-only test suite; CGB run is informational'
 if re.search(r'(?<![a-z])(dmg[0abc]?|mgb|sgb2?|agb|ags)(?![a-z])',low) and not re.search(r'cgb',low):
  return 'ROM name targets another model or revision'
 if re.search(r'(?:-cgb0|_cgb0)(?![0-9a-z])|cgb0[ab](?![0-9a-z])',low):return 'ROM targets CGB-0 or early silicon revision; not CGB-C reference'
 return ''

def collect():
 candidates=[];index={};sums={};other=[]
 for p in TEST_ZIPS:
  sums[p.name]=hashlib.sha256(p.read_bytes()).hexdigest()
  with zipfile.ZipFile(p) as z:
   for entry in z.infolist():
    n=entry.filename
    if not n.lower().endswith(('.gb','.gbc')):continue
    b=z.read(n)
    if len(b)<0x150:
     other.append({'archive':p.name,'rom':n,'reason':'short ROM'});continue
    flag=b[0x143];g=group(p.name,n);sha=hashlib.sha256(b).hexdigest()
    row={'archive':p.name,'rom':n,'suite':g,'header_flag':f'{flag:02x}', 'category':('CGB_ONLY' if flag==0xc0 else 'DUAL_MODE' if flag==0x80 else 'GB_COMPAT'), 'sha256':sha,'frames':frames_for(g,n),'reference_png':reference_for(z,n,g),'model_note':model_check(g,n)}
    if sha in index:row['duplicate_of']=index[sha]['rom']
    else:row['duplicate_of']='';index[sha]=row
    candidates.append(row)
 for n in LOCAL_ROM_NAMES:
  p=ARCHIVE_DIR/n
  if not p.exists():continue
  b=p.read_bytes();flag=b[0x143];sha=hashlib.sha256(b).hexdigest();g='local-cgb-diagnostics'
  row={'archive':'local standalone','rom':n,'suite':g,'header_flag':f'{flag:02x}', 'category':('CGB_ONLY' if flag==0xc0 else 'DUAL_MODE' if flag==0x80 else 'GB_COMPAT'),'sha256':sha,'frames':frames_for(g,n),'reference_png':'','model_note':'','duplicate_of':index[sha]['rom'] if sha in index else ''}
  candidates.append(row)
  if sha not in index:index[sha]=row
 return candidates,sums,other

def assess(t):
 from PIL import Image
 import numpy as np
 if t['archive']=='local standalone':rom=(ARCHIVE_DIR/t['rom']).read_bytes();z=None
 else:z=zipfile.ZipFile(ARCHIVE_DIR/t['archive']);rom=z.read(t['rom'])
 obj=LIB.ciphergbc_create();result=dict(t)
 try:
  if not obj:
   result.update(status='ERROR',evidence='create returned null');return result
  b=ct.create_string_buffer(rom)
  rc=LIB.ciphergbc_load_rom(obj,b,len(rom));result['load_code']=rc
  if rc:
   result.update(status='LOAD_ERROR',evidence=f'CGB load error {rc}');return result
  for _ in range(t['frames']):LIB.ciphergbc_run_frame(obj)
  cpu=CPU();LIB.ciphergbc_debug_cpu(obj,ct.byref(cpu))
  out=(LIB.ciphergbc_serial_output(obj) or b'').decode('latin-1','replace')
  sig=all(getattr(cpu,x)==v for x,v in zip('bcdehl',(3,5,8,13,21,34)))
  ff80,ff81,ff82=[int(LIB.ciphergbc_debug_read(obj,a)) for a in (0xff80,0xff81,0xff82)]
  result.update(pc=f'{cpu.pc:04x}',halted=cpu.halted,signature='YES' if sig else 'NO',serial_snippet=out[:220].replace('\n','\\n').replace('\r',''),ff80=f'{ff80:02x}',ff81=f'{ff81:02x}',ff82=f'{ff82:02x}',invalid_opcodes=int(LIB.ciphergbc_invalid_opcodes(obj)))
  g=t['suite'];status='UNVERIFIED';ev='No trustworthy automatic result oracle for this ROM'
  if g=='gbmicrotest':
   status='PASS' if ff82==1 else 'FAIL' if ff82==255 else 'UNVERIFIED'
   ev=f'DMG-only GBMicrotest FF82={ff82:02x}; CGB result not a DMG-core verdict'
  elif g in ('mooneye-test-suite','mooneye-test-suite-wilbertpol','same-suite','age-test-roms') and '/manual-only/' not in t['rom']:
   status='PASS' if sig else 'UNVERIFIED';ev='Fibonacci register signature' if sig else 'No Fibonacci register signature after frame budget'
  elif g=='blargg':
   if re.search(r'(?mi)^\s*Passed\s*$',out):status='PASS';ev='Blargg serial Passed'
   elif re.search(r'(?mi)^\s*Failed\b',out):status='FAIL';ev='Blargg serial Failed'
   else:status='UNVERIFIED';ev='No explicit Blargg serial verdict'
  if t['reference_png'] and z is not None:
   try:
    reference=np.asarray(Image.open(io.BytesIO(z.read(t['reference_png']))).convert('RGB'),dtype=np.uint8)
    if reference.shape==(144,160,3):
     rgba=np.ctypeslib.as_array(LIB.ciphergbc_framebuffer(obj),shape=(160*144,)).copy()
     actual=np.stack([(rgba>>16)&255,(rgba>>8)&255,rgba&255],axis=1).astype('uint8').reshape(144,160,3)
     delta_raw=int(np.count_nonzero(np.any(actual!=reference,axis=2)))
     delta_q5=int(np.count_nonzero(np.any((actual>>3)!=(reference>>3),axis=2)))
     result.update(visual_diff_rgb=delta_raw,visual_diff_rgb5=delta_q5,reference_pixels=23040)
     if delta_q5==0:status='PASS';ev='Supplied model-specific reference matches at RGB5 resolution (8-bit renderer values may differ)'
     else:
      if status!='PASS':status='VISUAL_DIFFERENCE'
      ev+=f'; CGB ref difference {delta_q5}/23040 RGB5 pixels; not independently established as silicon defect'
    else:ev+='; reference is not 160x144'
   except Exception as ex:ev+='; screenshot compare failed '+repr(ex)
  if t['model_note'] and status in ('FAIL','VISUAL_DIFFERENCE'):
   result['raw_status']=status;status='MODEL_MISMATCH'
  result.update(status=status,evidence=ev)
  return result
 except Exception as e:
  result.update(status='ERROR',evidence=repr(e));return result
 finally:
  if obj:LIB.ciphergbc_destroy(obj)
  if z:z.close()

def main():
 global LIB_PATH,ARCHIVE_DIR,TEST_ZIPS
 parser=argparse.ArgumentParser();parser.add_argument('--archive-dir',type=Path,default=ARCHIVE_DIR);parser.add_argument('--core',type=Path,default=LIB_PATH);parser.add_argument('--workers',type=int,default=6);parser.add_argument('--output',type=Path,default=BASE/'GBC_ALL_ROM_RESULTS.csv');parser.add_argument('--only',choices=('ALL','CGB_ONLY','DUAL_MODE','GB_COMPAT'),default='ALL');args=parser.parse_args()
 LIB_PATH=args.core.resolve();ARCHIVE_DIR=args.archive_dir.resolve();TEST_ZIPS=[ARCHIVE_DIR/n for n in ('game-boy-test-roms-v7.0.zip','gb-test-roms-master.zip','MoonEye Tests.zip','gbc_colorbars_v1.0..zip')]
 if not LIB_PATH.exists():parser.error('GBC core shared library missing')
 allc,sums,excluded=collect();tasks=[t for t in allc if not t['duplicate_of'] and (args.only=='ALL' or t['category']==args.only)];t0=time.monotonic()
 print('TOTAL aliases',len(allc),'unique included',len(tasks),'category counts',dict(collections.Counter(x['category'] for x in tasks)),flush=True)
 results={}
 with concurrent.futures.ProcessPoolExecutor(max_workers=args.workers, initializer=setup_worker) as pool:
  futures={pool.submit(assess,t):t for t in tasks}
  for i,f in enumerate(concurrent.futures.as_completed(futures),1):
   try:r=f.result()
   except Exception as ex:r=dict(futures[f],status='ERROR',evidence=str(ex))
   results[r['sha256']]=r
   if i%100==0 or i==len(tasks):print('PROGRESS',i,'/',len(tasks),'sec',round(time.monotonic()-t0,1),'status',dict(collections.Counter(x['status'] for x in results.values())),flush=True)
 rows=[]
 for t in allc:
  if t['sha256'] not in results:continue
  r={**results[t['sha256']],**t}
  if t['duplicate_of'] and t['reference_png'] and t['reference_png']!=results[t['sha256']]['reference_png']:
   r['status']='UNVERIFIED';r['evidence']='Duplicate ROM with distinct visual oracle not separately evaluated'
  rows.append(r)
 rows.sort(key=lambda x:(x['suite'],x['rom']))
 args.output.parent.mkdir(parents=True,exist_ok=True)
 keys=['archive','rom','suite','category','header_flag','sha256','duplicate_of','frames','model_note','reference_png','status','raw_status','evidence','load_code','pc','halted','signature','serial_snippet','ff80','ff81','ff82','invalid_opcodes','visual_diff_rgb','visual_diff_rgb5','reference_pixels']
 with args.output.open('w',newline='') as fh:
  w=csv.DictWriter(fh,fieldnames=keys,extrasaction='ignore');w.writeheader();w.writerows(rows)
 unique=list(results.values());counts=collections.Counter(r['status'] for r in unique)
 summaries={cat:dict(collections.Counter(r['status'] for r in unique if r['category']==cat)) for cat in ('CGB_ONLY','DUAL_MODE','GB_COMPAT')}
 bysuite={g:dict(collections.Counter(x['status'] for x in unique if x['suite']==g)) for g in sorted({r['suite'] for r in unique})}
 info={'source_checkpoint':'CP025 based strictly on CP024','core_sha256':hashlib.sha256(LIB_PATH.read_bytes()).hexdigest(),'test_archive_sha256':sums,'archive_rom_entries':len(allc),'unique_roms_tested':len(tasks),'unique_result_statuses':dict(counts),'unique_by_cartridge_header':summaries,'per_suite':bysuite,'runtime_seconds':round(time.monotonic()-t0,2),'note':'Visual differences are not automatically hardware FAIL. GBMicrotest targets DMG hardware; CGB results are informational. 0x00 flags are GBC backwards-compatibility tests.'}
 (args.output.with_suffix('.json')).write_text(json.dumps(info,indent=2))
 print('FINAL SUMMARY',json.dumps(info,indent=2),flush=True)
if __name__=='__main__':main()
