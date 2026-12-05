#!/usr/bin/env python3
"""Run DMG-compatible tests against the GB core only, never the CGB core.

Requires original user-supplied open-source test archive zips, kept outside source.
Set CIPHER_GB_ROM_DIRECTORY to their parent directory (default current working directory),
or pass --archive-dir DIR. Bundled ROMs are intentionally not provided.
"""
from __future__ import annotations
import os, re, csv, io, sys, json, time, hashlib, argparse, zipfile, ctypes as ct
from pathlib import Path
from collections import Counter
from concurrent.futures import ProcessPoolExecutor, as_completed

ROOT=Path(__file__).resolve().parents[2]
ARCHIVE_DIR=Path(os.environ.get('CIPHER_GB_ROM_DIRECTORY','.'))
ARCHIVES=[ARCHIVE_DIR/n for n in ('game-boy-test-roms-v7.0.zip','gb-test-roms-master.zip','MoonEye Tests.zip')]
CORE=ROOT/'built/libCipherGB_Core.so'
PALETTE={0xffe0f8d0:255,0xff88c070:170,0xff346856:85,0xff081820:0}
LIB=None
class CPU(ct.Structure):
 _fields_=[('pc',ct.c_uint16),('sp',ct.c_uint16)]+[(x,ct.c_uint8) for x in 'afbcdehl']+[('ime',ct.c_uint8),('halted',ct.c_uint8),('tcycles',ct.c_uint64)]

def setup_worker():
 global LIB
 LIB=ct.CDLL(str(CORE))
 LIB.ciphergb_create.restype=ct.c_void_p
 LIB.ciphergb_destroy.argtypes=[ct.c_void_p]
 LIB.ciphergb_load_rom.argtypes=[ct.c_void_p,ct.c_void_p,ct.c_size_t];LIB.ciphergb_load_rom.restype=ct.c_int
 LIB.ciphergb_run_frame.argtypes=[ct.c_void_p]
 LIB.ciphergb_invalid_opcodes.argtypes=[ct.c_void_p];LIB.ciphergb_invalid_opcodes.restype=ct.c_uint32
 LIB.ciphergb_debug_cpu.argtypes=[ct.c_void_p,ct.POINTER(CPU)]
 LIB.ciphergb_debug_read.argtypes=[ct.c_void_p,ct.c_uint16];LIB.ciphergb_debug_read.restype=ct.c_uint8
 LIB.ciphergb_serial_output.argtypes=[ct.c_void_p];LIB.ciphergb_serial_output.restype=ct.c_char_p
 LIB.ciphergb_framebuffer.argtypes=[ct.c_void_p];LIB.ciphergb_framebuffer.restype=ct.POINTER(ct.c_uint32)

def group(name):
 # Normalized origin for cross-archive grouping
 if name.startswith('gb-test-roms-master/'):
  return 'blargg'
 if name.startswith('mts-20211031-1956-1ae00bf/'):
  return 'mooneye-test-suite'
 return name.split('/')[0]

def frames_for(g,n):
 if g=='gbmicrotest':return 35 if 'is_if_set_during_ime0' in n else 4
 if g=='gambatte':return 20
 if g=='blargg':
  if '/cpu_instrs/cpu_instrs.gb' in n:return 3600
  if '/dmg_sound/dmg_sound.gb' in n:return 2500
  if '/oam_bug/oam_bug.gb' in n:return 1800
  if '/cpu_instrs/individual/' in n:return 1600
  if '/dmg_sound/' in n:return 2400
  return 350
 if g.startswith('mooneye-test-suite'):
  return 500
 if g=='same-suite':return 200
 if g=='mealybug-tearoom-tests':return 65
 return 120

def reference_for(z,n,g):
 if g=='gambatte':
  # Prefer exactly named DMG reference screenshots where supplied.
  stem=n.rsplit('.',1)[0]
  opts=[stem+'_dmg08.png',stem+'_dmg.png']
  opts.extend([re.sub(r'_out(?:audio)?[a-fA-F0-9]+$','',stem)+'_dmg08.png'])
  opts.extend([re.sub(r'_dmg08_out[0-9a-f]+$','',stem)+'_dmg08.png'])
  return next((x for x in opts if x in z.NameToInfo),None)
 if g=='age-test-roms':
  stem=n.rsplit('.',1)[0]
  if stem+'.png' in z.NameToInfo:return stem+'.png'
 if g=='mealybug-tearoom-tests':
  stem=n.rsplit('.',1)[0]
  for p in [stem+'_dmg_blob.png',stem+'_dmg.png',stem+'_dmg_c.png']:
   if p in z.NameToInfo:return p
 if g=='mooneye-test-suite' and '/manual-only/sprite_priority.gb' in n:
  ref=n.rsplit('.',1)[0]+'-dmg.png'
  if ref in z.NameToInfo:return ref
 if g=='blargg':
  stem=n.rsplit('.',1)[0];parent=stem.rsplit('/',1)[0]
  for p in [stem+'-dmg.png',stem+'-dmg-cgb.png']:
   if p in z.NameToInfo:return p
 return None

def get_items():
 candidates=[];excluded=[];seen={};archive_hashes={}
 for ai,path in enumerate(ARCHIVES):
  archive_hashes[path.name]=hashlib.sha256(path.read_bytes()).hexdigest()
  with zipfile.ZipFile(path) as z:
   for inf in z.infolist():
    n=inf.filename
    if not n.lower().endswith(('.gb','.gbc')):continue
    d=z.read(n)
    if len(d)<0x150:
     excluded.append({'archive':path.name,'rom':n,'reason':'too_short'});continue
    flag=d[0x143]
    # CGB-only cartridge ROMs must not be part of original GB compatibility results.
    if flag==0xc0:
     excluded.append({'archive':path.name,'rom':n,'reason':'CGB_ONLY_HEADER_C0'});continue
    if n.endswith('.gbc') and flag!=0x80:
     excluded.append({'archive':path.name,'rom':n,'reason':'GBC_EXTENSION_WITHOUT_DMG_COMPAT_FLAG'});continue
    g=group(n)
    sha=hashlib.sha256(d).hexdigest()
    row={'archive':path.name,'rom':n,'suite':g,'gb_color_flag':f'0x{flag:02x}', 'rom_sha256':sha, 'frames':frames_for(g,n),'reference_png':reference_for(z,n,g) or ''}
    if sha in seen:
     row['duplicate_of']=seen[sha]['rom'];row['duplicate_archive']=seen[sha]['archive']
    else:
     row['duplicate_of']='';row['duplicate_archive']='';seen[sha]=row
    candidates.append(row)
 return candidates,excluded,archive_hashes

def assess(test):
 global LIB
 z=zipfile.ZipFile(next(path for path in ARCHIVES if path.name==test['archive']))
 data=z.read(test['rom']); c=LIB.ciphergb_create();b=ct.create_string_buffer(data)
 info=dict(test)
 try:
  err=LIB.ciphergb_load_rom(c,b,len(data))
  info['load_code']=err
  if err:
   info.update(status='LOAD_ERROR',evidence=f'GB core rejected ROM: code {err}',pc='',ff80='',ff81='',ff82='',screen_diff_pixels='',serial_snippet='',invalid_opcodes='')
   return info
  frames=test['frames']
  for _ in range(frames):LIB.ciphergb_run_frame(c)
  cpu=CPU();LIB.ciphergb_debug_cpu(c,ct.byref(cpu))
  ff80=int(LIB.ciphergb_debug_read(c,0xff80));ff81=int(LIB.ciphergb_debug_read(c,0xff81));ff82=int(LIB.ciphergb_debug_read(c,0xff82))
  serial=(LIB.ciphergb_serial_output(c) or b'').decode('utf-8','replace')
  invalid=int(LIB.ciphergb_invalid_opcodes(c))
  signature=all(int(getattr(cpu,k))==v for k,v in zip('bcdehl',[3,5,8,13,21,34]))
  info.update(pc=f'{cpu.pc:04x}', ff80=f'{ff80:02x}', ff81=f'{ff81:02x}', ff82=f'{ff82:02x}', invalid_opcodes=invalid, serial_snippet=serial[:140].replace('\n','\\n'), signature='YES' if signature else 'NO',screen_diff_pixels='')
  g=test['suite'];n=test['rom']
  # Explicit documented oracles. Incompatible model tests are not promoted to hardware FAIL.
  if g=='gbmicrotest':
   status='PASS' if ff82==1 else ('FAIL' if ff82==255 else 'UNVERIFIED')
   ev=f'GBMicrotest FF82={ff82:02x} (FF80={ff80:02x}, FF81={ff81:02x})'
  elif g in ('mooneye-test-suite','mooneye-test-suite-wilbertpol','same-suite') and '/manual-only/' not in n:
   status='PASS' if signature else 'UNVERIFIED'
   ev='Fibonacci register signature' if signature else 'No Fibonacci register signature at frame budget'
  elif g=='age-test-roms':
   status='PASS' if signature else 'UNVERIFIED';ev='AGE Fibonacci signature' if signature else 'AGE no Fibonacci signature (may be a visual or mismatched-model test)'
  elif g=='blargg':
   if re.search(r'(?mi)^\s*Passed\s*$',serial):status='PASS';ev='Blargg explicit serial Passed'
   elif re.search(r'(?mi)^\s*Failed\b',serial):status='FAIL';ev='Blargg explicit serial Failed'
   else:status='UNVERIFIED';ev='No explicit serial pass/fail indicator'
  else:
   status='UNVERIFIED';ev='No verified automatic pass oracle for ROM'
  # Screen comparison is fully deterministic only when a screenshot is supplied for this exact DMG target.
  if test['reference_png']:
   try:
    import numpy as np
    from PIL import Image
    img=Image.open(io.BytesIO(z.read(test['reference_png']))).convert('RGB')
    pixels=np.ctypeslib.as_array(LIB.ciphergb_framebuffer(c),shape=(160*144,)).copy()
    if img.size==(160,144):
     r=np.asarray(img,dtype=np.uint8).reshape(-1,3)
     if np.all(r[:,0]==r[:,1]) and np.all(r[:,1]==r[:,2]):
      # DMG device-specific reference: exact logical shades, independent of emulator's green tint.
      grayscale=np.full(pixels.shape,254,dtype=np.uint8)
      for px,shade in PALETTE.items(): grayscale[pixels==px]=shade
      delta=int(np.count_nonzero(grayscale!=r[:,0]))
      info['screen_diff_pixels']=delta
      status='PASS' if delta==0 else 'FAIL'
      ev=f'DMG reference PNG exact shade comparison; differing pixels={delta}'
     else: ev+='; supplied PNG is not neutral grayscale, comparison not valid'
   except Exception as ex:
    ev+=f'; screenshot compare error: {type(ex).__name__}: {ex}'
  # If wrong model named, do not count as verified fail unless independent per-model DMG oracle exists.
  model_specific=bool(re.search(r'(?i)(?:cgb|sgb|mgb|dmg0|ncm|_ds_|-S\.|-C\.)',n)) and not bool(re.search(r'(?i)dmg(?:ABC|08|C\b|_blob)',n))
  if model_specific and status=='FAIL':
   info['raw_status']=status;status='MODEL_MISMATCH';ev+='; targeted revision may not be DMG profile'
  info.update(status=status,evidence=ev)
  return info
 except Exception as e:
  info.update(status='ERROR',evidence=f'{type(e).__name__}: {e}')
  return info
 finally:
  LIB.ciphergb_destroy(c);z.close()

def main():
 global ARCHIVES, CORE
 p=argparse.ArgumentParser();p.add_argument('--suites',nargs='*',default=[]);p.add_argument('--workers',type=int,default=4);p.add_argument('--output',type=Path,default=ROOT/'build/reports/gb/full_results.csv');p.add_argument('--archive-dir',type=Path,default=ARCHIVE_DIR);p.add_argument('--core',type=Path,default=CORE);args=p.parse_args()
 ARCHIVES=[args.archive_dir/n for n in ('game-boy-test-roms-v7.0.zip','gb-test-roms-master.zip','MoonEye Tests.zip')]
 CORE=args.core.resolve()
 items,excluded,hashes=get_items()
 if args.suites: items=[x for x in items if x['suite'] in args.suites]
 # Run duplicates once, copy hardware result to aliases while preserving their separate reference oracle if any.
 todo=[x for x in items if not x['duplicate_of']]
 print('CANDIDATES',len(items),'UNIQUE',len(todo),'EXCLUDED CGB/invalid',len(excluded),flush=True)
 results={};t0=time.monotonic()
 with ProcessPoolExecutor(max_workers=args.workers,initializer=setup_worker) as pool:
  futs={pool.submit(assess,x):x for x in todo}
  for i,f in enumerate(as_completed(futs),1):
   x=futs[f]
   try:r=f.result()
   except Exception as ex:r=dict(x,status='ERROR',evidence=str(ex))
   results[x['rom_sha256']]=r
   if i%100==0 or i==len(todo):
    ctr=Counter(z['status'] for z in results.values())
    print(f'PROGRESS {i}/{len(todo)} elapsed={time.monotonic()-t0:.1f}s PASS={ctr["PASS"]} FAIL={ctr["FAIL"]} UNVERIFIED={ctr["UNVERIFIED"]} ERRORS={ctr["ERROR"]+ctr["LOAD_ERROR"]}',flush=True)
  # Since all exact duplicate ROMs share the same core behaviour, reuse the raw run result
  # but do not assert same per-PNG result if alternative image references exist.
 rows=[]
 for x in items:
  r={**results[x['rom_sha256']],**x}
  if x['duplicate_of']:
   if x['reference_png'] and x['reference_png']!=results[x['rom_sha256']]['reference_png']:
    # no re-evaluation of distinct screenshot, keep unverified
    r['status']='UNVERIFIED';r['evidence']='Duplicate ROM content; distinct screenshot oracle not separately compared'
  rows.append(r)
 args.output.parent.mkdir(parents=True,exist_ok=True)
 fields=['archive','rom','suite','gb_color_flag','rom_sha256','frames','duplicate_of','duplicate_archive','reference_png','status','evidence','load_code','pc','ff80','ff81','ff82','signature','screen_diff_pixels','invalid_opcodes','serial_snippet','raw_status']
 with args.output.open('w',newline='') as fo:
  w=csv.DictWriter(fo,fieldnames=fields,extrasaction='ignore');w.writeheader();w.writerows(rows)
 with (args.output.parent/'GB_ROM_EXCLUSIONS.csv').open('w',newline='') as fo:
  w=csv.DictWriter(fo,fieldnames=['archive','rom','reason']);w.writeheader();w.writerows(excluded)
 summary={'source_archive_sha256':hashes,'core_sha256':hashlib.sha256(CORE.read_bytes()).hexdigest(),'result_count':len(rows),'unique_rom_count':len(todo),'excluded':Counter(x['reason'] for x in excluded),'result_status':dict(Counter(x['status'] for x in rows)),'per_suite':{k:dict(Counter(x['status'] for x in rows if x['suite']==k)) for k in sorted({x['suite'] for x in rows})},'seconds':round(time.monotonic()-t0,2)}
 (args.output.with_suffix('.json')).write_text(json.dumps(summary,indent=2,default=dict))
 print('SUMMARY',json.dumps(summary,indent=2,default=dict),flush=True)
 print('Saved',args.output,flush=True)
if __name__=='__main__':main()
