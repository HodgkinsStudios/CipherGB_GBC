// HodgkinsStudios CipherGB_GBC: GB-only PPU timing regressions.
// Non-CGB silicon: OBJ fetch penalties and incremental 2-dot/entry OAM scan.
#include "cipher_core_api.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"DMG sprite timing line %d: %s\n",__LINE__,#x); std::exit(1); } } while(0)
namespace {
struct Scenario {
 int scroll=0;
 std::vector<int> sprite_xs;
 int late_oam_index=-1;
};
int mode0_at(const Scenario& scenario) {
 std::array<uint8_t,32768> rom{}; // NOPs: 4 T-clocks per instruction, no rounding.
 CipherCore* core=ciphergb_create(); CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(core,a,v);};
 auto rd=[&](uint16_t a){return ciphergb_debug_read(core,a);};
 wr(0xff40,0);wr(0xff43,uint8_t(scenario.scroll));
 for(unsigned i=0;i<scenario.sprite_xs.size();++i) {
  const uint16_t base=uint16_t(0xfe00+i*4);
  wr(base,16);wr(uint16_t(base+1),uint8_t(scenario.sprite_xs[i]+8));
  wr(uint16_t(base+2),1);wr(uint16_t(base+3),0);
 }
 wr(0xff40,0x93); // LCD, BG and OBJs.
 int elapsed=0;
 // Writes during the OAM scan emulate a live bus source. Debug writes
 // bypass CPU mode-2 blocking intentionally; a normal CPU cannot do this.
 if(scenario.late_oam_index>=0) {
  ciphergb_run_cycles(core,12);elapsed=12;
  const uint16_t base=uint16_t(0xfe00+4*scenario.late_oam_index);
  wr(base,16);wr(uint16_t(base+1),8);wr(uint16_t(base+2),1);
 }
 int first_mode0=-1;
 bool saw_transfer=false;
 while(elapsed<440){
  ciphergb_run_cycles(core,4);elapsed+=4;
  const int mode=rd(0xff41)&3;
  // DMG LCD startup reports mode 0 during the first 80-dot OAM scan.
  // Only the mode 0 *after* pixel transfer measures HBlank timing.
  if(mode==3)saw_transfer=true;
  if(saw_transfer && mode==0){first_mode0=elapsed;break;}
 }
 ciphergb_destroy(core);
 return first_mode0;
}
}
void check_obj_tile_row_latched(){
 // A VRAM write between outputs of a sprite's eight pixels cannot change
 // the remainder of a row that has already passed the OBJ tile fetcher.
 std::array<uint8_t,32768> rom{};
 CipherCore* core=ciphergb_create();CHECK(core);
 CHECK(ciphergb_load_rom(core,rom.data(),rom.size())==0);
 auto wr=[&](uint16_t a,uint8_t v){ciphergb_debug_write(core,a,v);};
 wr(0xff40,0);wr(0xff48,0xe4);
 wr(0x8010,0xff);wr(0x8011,0xff); // tile #1: all opaque color 3
 wr(0xfe00,16);wr(0xfe01,8);wr(0xfe02,1);wr(0xfe03,0);
 wr(0xff40,0x93);
 ciphergb_run_cycles(core,104);
 wr(0x8010,0);wr(0x8011,0); // modify tile in transfer mode
 ciphergb_run_cycles(core,296);
 const uint32_t* pixels=ciphergb_framebuffer(core);
 CHECK(pixels);
 for(int x=1;x<8;x++)CHECK(pixels[x]==pixels[0]);
 CHECK(pixels[8]!=pixels[0]);
 ciphergb_destroy(core);
}
int main(){
 const int blank=mode0_at({});
 const int first=mode0_at({0,{0}});
 const int later=mode0_at({0,{6}});
 const int at_next_tile=mode0_at({0,{8}});
 const int offscreen_oam_x0=mode0_at({0,{-8}});
 CHECK(blank==252);
 // Pan Docs: six-dot OBJ transfer plus up to five BG tile alignment dots.
 CHECK(first==264);CHECK(later==260);CHECK(at_next_tile==264);
 // OAM X=0: eleven-dot penalty despite no OBJ pixel being visible.
 CHECK(offscreen_oam_x0==264);
 // Only the first OBJ in a tile pays its BG alignment wait.
 CHECK(mode0_at({0,{0,1}})==268);
 CHECK(mode0_at({0,{0,8}})==276);
 // Multiple sprites at the *same* OAM X share their tile-alignment wait.
 // A pair straddling the screen edge X=0 and X=8 traverses two distinct
 // fetch alignment phases, as exercised by the Mooneye layout matrix.
 CHECK(mode0_at({0,{-8,-8}})==mode0_at({0,{0,0}}));
 CHECK(mode0_at({0,std::vector<int>(10,-8)})==mode0_at({0,std::vector<int>(10,0)}));
 CHECK(mode0_at({0,{-8,0}})>mode0_at({0,{0,0}}));
 // Multiple off-left OBJs must still advance the sprite-fetch phase by
 // their physical OAM X, not the clamped LCD pixel x=0. The original
 // Mooneye timing test distinguishes raw X=1 from raw X=2.
 CHECK(mode0_at({0,std::vector<int>(10,-7)})==316);  // OAM X=1
 CHECK(mode0_at({0,std::vector<int>(10,-6)})==316);  // OAM X=2
 // The raw-X subpixel alignment is represented by the fetcher, which
 // now retries BG FIFO pushes on every dot. These coarse 4-T reads
 // round X=8,9,10 into the same bucket on the synthetic startup line.
 CHECK(mode0_at({0,std::vector<int>(10,0)})==316);  // OAM X=8
 CHECK(mode0_at({0,std::vector<int>(10,1)})==316);  // OAM X=9
 CHECK(mode0_at({0,std::vector<int>(10,2)})==316);  // OAM X=10
 // A sprite scanned before a later OAM write must stay unselected;
 // a sprite at OAM #39 can be selected when the write precedes its scan.
 CHECK(mode0_at({0,{},0})==252);
 CHECK(mode0_at({0,{},39})==264);
 // SCX fine scrolling must contribute its own early transfer stall.
 CHECK(mode0_at({3,{}})==256);
 CHECK(mode0_at({3,{0}})==264);
 check_obj_tile_row_latched();
 std::puts("DMG scanline sprite timing, live OAM scan and OBJ tile latch: PASS");
}
