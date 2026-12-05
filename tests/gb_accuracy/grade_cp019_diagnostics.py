#!/usr/bin/env python3
"""CP019: carefully graded DMG GBMicrotest diagnostics with source/hardware references.

No ROM patches, no source hardware changes, no generic frame/PC-based PASS shortcuts.
Only seven exact SHA256-pinned original ROMs are eligible. A verdict demands the
exact source output code, the expected terminal PC and matching behavior at
both frame 4 and 128; all others retain CP018's prior status.

This is a subset/oracle test, not a claim that all 512 are binary tests.
"""
from __future__ import annotations
import argparse,csv,ctypes as ct,hashlib,importlib.util,json,zipfile
from pathlib import Path
from collections import Counter

HERE=Path(__file__).resolve().parent
SPEC=importlib.util.spec_from_file_location('cp019_baseline',HERE/'baseline_runner.py')
base=importlib.util.module_from_spec(SPEC); SPEC.loader.exec_module(base)

WHITE=0xffe0f8d0
BLACK=0xff081820
# Independent sources: actual hardware comments in aappleby/GBMicrotest tests/*.s
# and Nintendo's Game Boy Programming Manual, LCDC/LY behavior.
# Do not broaden these into unrelated guarantees about a whole subsystem.
SPECS={
 '000-oam_lock.gb':{
  'sha':'a6a7fbf70d2085e22afacb922df1f17a60175def3b0f027c4eaa4bb4b7141244',
  'pc':0x0198,'code':'fa 00 fe ea 00 80 18 fb','kind':'vram_byte','expected':0xff,
  'reference':'Upstream 000-oam_lock.s: DMG DELAY=69 is black; OAM FE00 read is displayed in VRAM. Source also notes an earlier emulator mismatch at this delay.',
 },
 '001-vram_unlocked.gb':{
  'sha':'9fef62098b8fa3eb88f5693fae7d52be5bbb15d3d0b98020b88a20e8901b4b23',
  'pc':0x016a,'code':'3e 55 ea 00 80','kind':'dotted_frame','expected':0x55,
  'reference':'Upstream 001-vram_unlocked.s: DELAY=3 yields dots (DELAY=4 has no dots), testing the mode-2 to mode-3 write boundary. Requires actual rendered dotted pixels.',
 },
 '007-lcd_on_stat.gb':{
  'sha':'c945d6bdc846d51fef991f930bf6a92af83976c63e6093823f846227dd61c397',
  'pc':0x004d,'code':'3e 91 e0 40 f0 44 ea 00 80 18 fe','kind':'vram_byte','expected':0x00,
  'reference':'Despite its STAT-oriented filename, the exact ROM source comments out the STAT read and actually reads LY ($FF44) just after LCD-off/on. Nintendo Game Boy Programming Manual documents that LCD-off immediately clears LY; immediate re-enable begins at line zero. This is an LY-only, not STAT, grade.',
 },
 '004-tima_cycle_timer.gb':{
  'sha':'5d7f45d31022976a65df62c37f03d1c55541e65ab11967dbdba075bbe30b8490',
  'pc':0x01bc,'code':'d6 09 ea 00 80 18 fb','kind':'vram_byte','expected':0x55,
  'reference':'Upstream 004-tima_cycle_timer.s: 0x55 NOPs measured with four TIMA samples, subtract OVERHEAD=9. Source-defined resulting measurement is 0x55.',
 },
 'ly_while_lcd_off.gb':{
  'sha':'4bffe628d3027098b3ae821d999aa0c5f8c0289430b305b697b30513359f0937',
  'pc':0x015e,'code':'f0 44 4f 78 e0 40 79 ea 00 80 18 fb',
  'kind':'vram_byte','expected':0x00,
  'reference':'Upstream ly_while_lcd_off.s displays LY read while LCD is off. Nintendo Game Boy Programming Manual documents that clearing LCDC.7 immediately resets LY to 0.',
 },
 'mode2_stat_int_to_oam_unlock.gb':{
  'sha':'b5a91e637a8936f55d417a09742824246debef323124faf1db4e9bef453e26da',
  'pc':0x0081,'code':'fa 00 fe ea 00 80 18 fb','kind':'vram_byte','expected':0xff,
  'reference':'Upstream mode2_stat_int_to_oam_unlock.s: correct hardware at DELAY=54 shows black (OAM inaccessible/FF); at DELAY=55 shows white. Emulator reads FF.',
 },
 'oam_sprite_trashing.gb':{
  'sha':'942e82bbcf275dfb6bab8bd76f36be27c7a9a72b644ddd0ae56cbd155439a268',
  'pc':0x024d,'code':'3e 46 77', 'kind':'sprite_disappearance',
  'reference':'Upstream oam_sprite_trashing.s: observed DMG DELAY=7 right square (sprite 39 at x=104..111, y=68..75) missing, while left sprite 0 is visible. Emulator draws both complete squares.',
 },
}


def score(name:str, rom:bytes, sha:str, pc:int, vram:int, fb:list[int]) -> tuple[str,str]:
 q=SPECS[name]
 if sha!=q['sha'] or bytes.fromhex(q['code']) not in rom:
  return 'NOT_GRADED','Exact ROM identity / source instruction signature did not match'
 if pc!=q['pc']:
  return 'NOT_GRADED',f'Expected source terminal PC ${q["pc"]:04X}, observed ${pc:04X}'
 if q['kind']=='vram_byte':
  obs=f'VRAM[$8000]=${vram:02X}'
  return ('PASS' if vram==q['expected'] else 'FAIL'),f'{obs} compared to independent source expected ${q["expected"]:02X}'
 if q['kind']=='dotted_frame':
  # Author reports a 0x55 alternating dotted row with this exact DELAY=3.
  # 0x55 is 01010101, black odd pixels and white even pixels in the visible tile.
  # Unlike simply reading VRAM, this actually checks the rendered pixels.
  rows=[8,16,64,120]
  dots=all(fb[y*160+x]==(BLACK if x%2 else WHITE) for y in rows for x in range(160))
  blank=all(fb[y*160+x]==WHITE for y in rows for x in range(160))
  if dots and vram==0x55:return 'PASS','Expected alternating dots rendered across rows 8,16,64,120 and VRAM[$8000]=$55'
  if blank:return 'FAIL','Author expects dots at DELAY=3, but sampled rows are blank'
  return 'NOT_GRADED','Unexpected mixed pixel pattern, not the validated dotted/blank alternatives'
 if q['kind']=='sprite_disappearance':
  # DMG reference expects sprite0 visible and sprite39 missing at DELAY=7.
  left=[fb[y*160+x] for y in range(68,76) for x in range(48,56)]
  right=[fb[y*160+x] for y in range(68,76) for x in range(104,112)]
  if all(v==BLACK for v in left):
   if all(v==WHITE for v in right):return 'PASS','Left sprite visible; DMG-source-expected right sprite absent'
   if all(v==BLACK for v in right):return 'FAIL','Left and right sprites both visibly black; DMG source expects right sprite absent at DELAY=7'
  return 'NOT_GRADED','Sprite pixels are not one of the source-defined complete-sprite alternatives'
 raise ValueError(q['kind'])


def test_synthetic():
 # Positive, negative, wrong SHA, wrong code and wrong PC for each pinned oracle.
 count=0
 for name,q in SPECS.items():
  rom=bytearray(0x8000);rom[0x200:0x200+len(bytes.fromhex(q['code']))]=bytes.fromhex(q['code'])
  fb=[WHITE]*(160*144)
  vram=q.get('expected',0)
  if q['kind']=='dotted_frame':
   for y in [8,16,64,120]:
    for x in range(1,160,2):fb[y*160+x]=BLACK
  if q['kind']=='sprite_disappearance':
   for y in range(68,76):
    for x in range(48,56):fb[y*160+x]=BLACK
  assert score(name,bytes(rom),q['sha'],q['pc'],vram,fb)[0]=='PASS';count+=1
  assert score(name,bytes(rom),'0'*64,q['pc'],vram,fb)[0]=='NOT_GRADED';count+=1
  assert score(name,bytes(rom),q['sha'],0x101,vram,fb)[0]=='NOT_GRADED';count+=1
  absent=bytearray(0x8000)
  assert score(name,bytes(absent),q['sha'],q['pc'],vram,fb)[0]=='NOT_GRADED';count+=1
  if q['kind']=='vram_byte':vram^=0xff
  elif q['kind']=='dotted_frame':fb=[WHITE]*(160*144)
  elif q['kind']=='sprite_disappearance':
   for y in range(68,76):
    for x in range(104,112):fb[y*160+x]=BLACK
  assert score(name,bytes(rom),q['sha'],q['pc'],vram,fb)[0]=='FAIL';count+=1
  if q['kind']=='sprite_disappearance':
   fb=[WHITE]*(160*144)
   assert score(name,bytes(rom),q['sha'],q['pc'],vram,fb)[0]=='NOT_GRADED';count+=1
 print(f'CP019 Oracle synthetic tests: {count}/{count} PASS')
 return count


def run(args):
 base.CORE=args.core.resolve();base.setup_worker();l=base.LIB
 original=list(csv.DictReader(args.baseline.open(newline='')))
 assert len(original)==512 and Counter(r['source_audited_grade'] for r in original)=={'PASS':468,'FAIL':19,'NOT_GRADED':25}
 lookup={r['rom'].split('/')[-1]:r for r in original}
 with zipfile.ZipFile(args.archive_dir/'game-boy-test-roms-v7.0.zip') as z:
  outcomes=[]
  for name,q in SPECS.items():
   row=lookup[name]
   assert row['source_audited_grade']=='NOT_GRADED'
   rom=z.read(row['rom']);sha=hashlib.sha256(rom).hexdigest()
   assert sha==row['rom_sha256']==q['sha'],f'ROM identity mismatch for {name}'
   raw=ct.create_string_buffer(rom);c=l.ciphergb_create();snap=[]
   try:
    assert l.ciphergb_load_rom(c,raw,len(rom))==0
    prev=0
    for frame in (4,128):
     for _ in range(frame-prev):l.ciphergb_run_frame(c)
     prev=frame;cpu=base.CPU();l.ciphergb_debug_cpu(c,ct.byref(cpu))
     vram=int(l.ciphergb_debug_read(c,0x8000))
     fb=list(l.ciphergb_framebuffer(c)[i] for i in range(160*144)) if q['kind'] in ('dotted_frame','sprite_disappearance') else []
     status,evidence=score(name,rom,sha,cpu.pc,vram,fb)
     snap.append({'frame':frame,'status':status,'pc':f'{cpu.pc:04x}','vram_8000':f'{vram:02x}','evidence':evidence})
    if snap[0]['status']==snap[1]['status'] and snap[0]['status']!='NOT_GRADED':
     status=snap[0]['status']; ev=snap[0]['evidence']
    else:status='NOT_GRADED';ev='Frame 4 and 128 verdict disagree or unsupported'
    outcomes.append({'rom':row['rom'],'rom_sha256':sha,'category':q['kind'],'status':status,
                     'reference':q['reference'],'evidence':ev,'frame4_pc':snap[0]['pc'],
                     'frame128_pc':snap[1]['pc'],'frame4_vram_8000':snap[0]['vram_8000'],
                     'frame128_vram_8000':snap[1]['vram_8000'],
                     'frame4_status':snap[0]['status'],'frame128_status':snap[1]['status']})
   finally:l.ciphergb_destroy(c)
 results={r['rom']:r for r in outcomes}
 for row in original:
  if row['rom'] in results:
   r=results[row['rom']];row['source_audited_grade']=r['status'];row['oracle']='cp019_dmg_author_reference_'+r['category'];row['details']=r['reference']+' '+r['evidence']
 assert len(results)==7
 summary=Counter(row['source_audited_grade'] for row in original)
 expected={'cp019':{'PASS':474,'FAIL':20,'NOT_GRADED':18},
           'cp020':{'PASS':475,'FAIL':19,'NOT_GRADED':18}}[args.expected_summary]
 assert summary==expected,(args.expected_summary,summary)
 assert Counter(row['canonical_ff82_status'] for row in original)=={'PASS':464,'FAIL':18,'UNVERIFIED':30}
 args.output.parent.mkdir(parents=True,exist_ok=True)
 with args.output.open('w',newline='') as fh:
  w=csv.DictWriter(fh,fieldnames=list(original[0]));w.writeheader();w.writerows(original)
 with args.diagnostics.open('w',newline='') as fh:
  w=csv.DictWriter(fh,fieldnames=list(outcomes[0]));w.writeheader();w.writerows(outcomes)
 print('CP019 grader:',dict(summary),'total',len(original))
 print('CP019 diagnostic verdicts:')
 for r in outcomes:print(' ',r['status'],r['rom'],r['evidence'])


if __name__=='__main__':
 p=argparse.ArgumentParser()
 p.add_argument('--self-test',action='store_true')
 p.add_argument('--baseline',type=Path,help='External historical CP018 graded CSV (required only for historical replay; not bundled)')
 p.add_argument('--expected-summary',choices=('cp019','cp020'),default='cp019',
                help='Select the CP019 baseline or post-CP020 hardware-fix acceptance totals')
 p.add_argument('--core',type=Path,default=HERE.parents[1]/'built/libCipherGB_Core.so')
 p.add_argument('--archive-dir',type=Path,default=Path('.'))
 p.add_argument('--output',type=Path,default=Path('/tmp/GB_MICROTEST_CP019_GRADED.csv'))
 p.add_argument('--diagnostics',type=Path,default=Path('/tmp/GB_CP019_ADDITIONAL_DIAGNOSTICS.csv'))
 args=p.parse_args();test_synthetic()
 if not args.self_test:
  if args.baseline is None:p.error('--baseline is required for historical replay; use --self-test to check the oracle')
  run(args)
