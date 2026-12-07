// CP18 synthetic hardware regression: per-dot CGB OBJ queue, priority and HDMA/STAT.
// Original test ROM image generated in RAM; no commercial or third-party ROM.
#include "cipher_gbc_core_api.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
static void check(bool yes,const char* reason){if(!yes){std::fprintf(stderr,"CP18 FAIL: %s\n",reason);std::exit(1);}}
static uint8_t rd(CipherCore* c,int address){return ciphergbc_debug_read(c,uint16_t(address));}
static void wr(CipherCore* c,int address,int value){ciphergbc_debug_write(c,uint16_t(address),uint8_t(value));}
static std::vector<uint8_t> rom(){std::vector<uint8_t> r(32768);r[0x143]=0xc0;r[0x100]=0x18;r[0x101]=0xfe;return r;}
static void reset(CipherCore* c,const std::vector<uint8_t>& r){check(ciphergbc_load_rom(c,r.data(),r.size())==0,"load synthetic CGB cartridge");}
static void pal(CipherCore* c,int addr,int color,int rgb){
 wr(c,addr,(color*2)|0x80);wr(c,addr+1,rgb&255);wr(c,addr+1,(rgb>>8)&255);
}
static void tile(CipherCore* c,int t,int raw){for(int row=0;row<8;row++){
 wr(c,0x8000+t*16+row*2,(raw&1)?255:0);
 wr(c,0x8001+t*16+row*2,(raw&2)?255:0);
}}
static int hblank_dot(CipherCore* c){
 CipherCpuRegisters before{},now{};
 ciphergbc_debug_cpu(c,&before);
 for(int i=0;i<456;i++){
  ciphergbc_run_cycles(c,1);
  if((rd(c,0xff41)&3)==0){
   ciphergbc_debug_cpu(c,&now);
   return int(now.tcycles-before.tcycles);
  }
 }
 return -1;
}
int main(){
 const auto r=rom();auto* c=ciphergbc_create();check(c!=nullptr,"create");
 // CGB pixels use color 1; tile 1=red; tile 2=blue. Sprite overlap
 // priority is resolved before the sprite's BG-over-OBJ flag is applied.
 reset(c,r);wr(c,0xff40,0);
 tile(c,0,0);tile(c,1,1);tile(c,2,2);
 pal(c,0xff68,0,0x7fff);pal(c,0xff6a,1,0x001f);pal(c,0xff6a,2,0x7c00);
 // Sprite 0 has LARGER X but higher priority by earlier OAM index.
 wr(c,0xfe00,16);wr(c,0xfe01,34);wr(c,0xfe02,1);wr(c,0xfe03,0);
 wr(c,0xfe04,16);wr(c,0xfe05,28);wr(c,0xfe06,2);wr(c,0xfe07,0);
 wr(c,0xff40,0x93);ciphergbc_run_cycles(c,456);
 const uint32_t* px=ciphergbc_framebuffer(c);
 check(px[21]==0xff0000ffu,"nonoverlap sprite 1 blue");
 check(px[26]==0xffff0000u && px[27]==0xffff0000u,"lower OAM index wins overlapping OBJ even at later X");
 // Object zero, hidden by BG, must still mask object one, not reveal it.
 reset(c,r);wr(c,0xff40,0);tile(c,0,1);tile(c,1,1);tile(c,2,2);
 pal(c,0xff68,1,0x03e0);pal(c,0xff6a,1,0x001f);pal(c,0xff6a,2,0x7c00);
 wr(c,0xfe00,16);wr(c,0xfe01,34);wr(c,0xfe02,1);wr(c,0xfe03,0x80);
 wr(c,0xfe04,16);wr(c,0xfe05,28);wr(c,0xfe06,2);wr(c,0xfe07,0);
 wr(c,0xff40,0x93);ciphergbc_run_cycles(c,456);px=ciphergbc_framebuffer(c);
 check(px[21]==0xff0000ffu,"unmasked OBJ above BG");
 check(px[26]==0xff00ff00u,"hidden high-priority OBJ masks lower OBJ");
 // Sprite fetch stalls mode 3 relative to identical no-sprite setup.
 reset(c,r);wr(c,0xff40,0);wr(c,0xff40,0x91);
 int base=hblank_dot(c);check(base>=252 && base<350,"base mode 3 completion");
 reset(c,r);wr(c,0xff40,0);
 wr(c,0xfe00,16);wr(c,0xfe01,28);wr(c,0xfe02,1);wr(c,0xfe03,0);
 wr(c,0xff40,0x93);
 int sprite=hblank_dot(c);check(sprite>=base+6 && sprite<=base+14,"OBJ dot-scheduled stall length 6..11");
 // Off-left OBJ alignment uses the original OAM X, not clamped LCD X.
 // NOPs let the CPU probe the HBlank boundary at four-clock intervals.
 auto nop_rom=r;nop_rom[0x100]=nop_rom[0x101]=0;
 for(int x : {7,8}){
  reset(c,nop_rom);wr(c,0xff40,0);wr(c,0xfe00,16);wr(c,0xfe01,x);
  wr(c,0xff40,0x93);ciphergbc_run_cycles(c,256);
  check((rd(c,0xff41)&3)==3,"off-left sprite still fetching before dot 260");
  ciphergbc_run_cycles(c,4);
  check((rd(c,0xff41)&3)==(x==7?0:3),"unclipped X controls OBJ alignment boundary");
  ciphergbc_run_cycles(c,4);
  check((rd(c,0xff41)&3)==0,"both sprite cases release into HBlank");
 }
 // PPU mode-2 scans each OAM entry at its own pair of dots. A running
 // OAM DMA owns that bus: it must not expose freshly-copied late bytes
 // to a synthetic "all-at-dot-80" scan.
 reset(c,r);wr(c,0xff40,0);tile(c,0,0);tile(c,1,1);
 pal(c,0xff68,0,0x7fff);pal(c,0xff6a,1,0x001f);
 wr(c,0xfe00,16);wr(c,0xfe01,28);wr(c,0xfe02,1);wr(c,0xfe03,0);
 wr(c,0xff40,0x93);ciphergbc_run_cycles(c,456);
 check(ciphergbc_framebuffer(c)[20]==0xffff0000u,"visible OBJ without OAM DMA");
 reset(c,r);wr(c,0xff40,0);tile(c,0,0);tile(c,1,1);
 pal(c,0xff68,0,0x7fff);pal(c,0xff6a,1,0x001f);
 wr(c,0xc000,16);wr(c,0xc001,28);wr(c,0xc002,1);wr(c,0xc003,0);
 wr(c,0xff46,0xc0);wr(c,0xff40,0x93);
 ciphergbc_run_cycles(c,456);
 check(ciphergbc_framebuffer(c)[20]==0xffffffffu,"OAM DMA bus ownership masks late OAM sprite during mode 2");
 // CGB STAT is edge-sensitive, not level-retriggered every dot.
 reset(c,r);wr(c,0xff40,0);wr(c,0xff0f,0);
 wr(c,0xff41,0x20);wr(c,0xff40,0x91);
 check((rd(c,0xff0f)&2)!=0,"mode 2 STAT edge at LCD enable");
 wr(c,0xff0f,0);ciphergbc_run_cycles(c,8);
 check((rd(c,0xff0f)&2)==0,"no repeated mode 2 STAT IRQ while line asserted");
 wr(c,0xff41,0);wr(c,0xff0f,0);wr(c,0xff45,0);wr(c,0xff41,0x40);
 check((rd(c,0xff0f)&2)!=0,"LYC coincidence STAT rising edge");
 // HDMA cancellation must retain remaining length in bit7-high status,
 // and restarting a new transfer must not preserve cancellation state.
 reset(c,r);wr(c,0xff40,0);
 for(int k=0;k<64;k++)wr(c,0xc000+k,0x40+k);
 wr(c,0xff40,0x91);wr(c,0xff51,0xc0);wr(c,0xff52,0);
 wr(c,0xff53,0);wr(c,0xff54,0);wr(c,0xff55,0x82);
 ciphergbc_run_cycles(c,340);
 check(rd(c,0x800f)==0x4f && rd(c,0xff55)==1,"first of 3 HBlank blocks");
 wr(c,0xff55,0);check(rd(c,0xff55)==0x81,"cancellation reports 2 remaining blocks and inactive bit");
 ciphergbc_run_cycles(c,950);
 check(rd(c,0x8010)!=0x50,"cancelled HDMA does not continue");
 wr(c,0xff51,0xc0);wr(c,0xff52,0x20);wr(c,0xff53,0);wr(c,0xff54,0x10);
 wr(c,0xff55,0);ciphergbc_run_cycles(c,40);
 check(rd(c,0x8010)==0x60 && rd(c,0x801f)==0x6f && rd(c,0xff55)==0xff,
       "restart GDMA copies new block after cancelled HDMA");
 // A debugger can cancel while a physical HDMA block is in progress.
 // Hardware CPU writes are stalled here; the implementation must still not
 // underflow the transfer counter or schedule a second block after cancel.
 reset(c,r);wr(c,0xff40,0);for(int k=0;k<48;k++)wr(c,0xc000+k,0x80+k);
 wr(c,0xff51,0xc0);wr(c,0xff52,0);wr(c,0xff53,0);wr(c,0xff54,0);
 wr(c,0xff40,0x91);wr(c,0xff55,0x82);ciphergbc_run_cycles(c,264);
 check(rd(c,0xff55)==2,"three-block HDMA still active in first HBlank burst");
 wr(c,0xff55,0);ciphergbc_run_cycles(c,120);
 check(rd(c,0x800f)==0x8f,"in-flight HDMA finishes current 16-byte block");
 check(rd(c,0xff55)==0x81,"in-flight cancellation stops at block boundary");
 ciphergbc_run_cycles(c,500);
 check(rd(c,0x8010)!=0x90,"in-flight cancellation blocks subsequent HBlank copy");
 ciphergbc_destroy(c);
 std::puts("CP18 OBJ FIFO, priority, LCD mode/STAT, HDMA cancellation: PASS");
}
