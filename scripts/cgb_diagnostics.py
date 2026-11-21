#!/usr/bin/env python3
"""Probe locally supplied CGB diagnostics; do not infer PASS from executing."""
from pathlib import Path
import json,subprocess,re,sys
ROOT=Path(__file__).resolve().parents[1]
SOURCE=Path(sys.argv[1]) if len(sys.argv)>1 else Path('/mnt/data')
EXE=ROOT/'built/tests/cipher_gbc_headless'
NAMES=['bg_oam_priority.gbc','hblank_vram_dma.gbc','key0_lock_after_boot.gbc',
       'mbc_oob_sram_mbc1.gbc','mbc_oob_sram_mbc3.gbc','mbc_oob_sram_mbc5.gbc',
       'oam_internal_priority.gbc','ppu_disabled_state.gbc']
results=[]
for n in NAMES:
 p=SOURCE/n
 if not p.exists():continue
 try:
  r=subprocess.run([str(EXE),str(p),'240'],capture_output=True,text=True,timeout=25)
  pixels=re.search(r'pixels_different_from_top_left=(\d+)',r.stdout)
  invalid=re.search(r'invalid_opcodes=(\d+)',r.stdout)
  row={'rom':n,'executed_240_frames':r.returncode==0,
       'invalid_opcodes':int(invalid.group(1)) if invalid else None,
       'nonuniform_framebuffer':bool(pixels and int(pixels.group(1))>0),
       'accuracy_verdict':'INCONCLUSIVE (requires visual/reference criteria)'}
 except subprocess.TimeoutExpired:
  row={'rom':n,'accuracy_verdict':'TIMEOUT'}
 results.append(row)
print(json.dumps(results,indent=2))
output=ROOT/'build/reports/CGB_DIAGNOSTICS.json'
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(json.dumps(results,indent=2)+'\n')
