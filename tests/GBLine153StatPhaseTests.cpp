// DMG-only PPU hardware regression: the line-153 LY/LYC handoff and
// final-dot STAT mode are separate externally observable events.
// This test constructs a local machine; no ROM-specific shortcuts.
#include <array>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(v) do { if(!(v)){std::fprintf(stderr,"DMG line-153 STAT phase test %d: %s\n",__LINE__,#v);std::exit(1);} } while(0)

static void at_start_of_153(cipher::Machine &gb, uint8_t lyc){
 gb.debug_write(0xff40,0); // Synchronize the PPU line boundary.
 gb.debug_write(0xff45,lyc);
 gb.debug_write(0xff41,0x40);
 gb.debug_write(0xff40,0x91);
 gb.tick(153u*456u);
 CHECK(gb.ppu_line_==153 && gb.ppu_dot_==0);
 CHECK(gb.debug_read(0xff44)==153);
 CHECK((gb.debug_read(0xff41)&3)==1);
}
int main(){
 {cipher::Machine gb;
  at_start_of_153(gb,0);
  CHECK((gb.debug_read(0xff41)&4)==0);
  gb.tick(4);
  CHECK(gb.debug_read(0xff44)==0); // LY already wraps to zero.
  CHECK((gb.debug_read(0xff41)&4)==0); // Coincidence not yet resampled.
  gb.tick(3);
  CHECK((gb.debug_read(0xff41)&4)==0);
  gb.tick(1);
  CHECK((gb.debug_read(0xff41)&4)!=0); // Dot 8: first LYC=0 match.
  CHECK((gb.debug_read(0xff0f)&2)!=0); // Selected LYC edge raises STAT IF.
  gb.tick(455-8);
  CHECK(gb.ppu_dot_==455);
  CHECK((gb.debug_read(0xff41)&3)==0); // End-of-frame dot has mode 0.
  CHECK(gb.debug_read(0xff44)==0);
  gb.tick(1);
  CHECK(gb.ppu_line_==0 && gb.ppu_dot_==0);
  CHECK((gb.debug_read(0xff41)&3)==2);
 }
 {cipher::Machine gb;
  at_start_of_153(gb,153);
  CHECK((gb.debug_read(0xff41)&4)!=0);
  gb.tick(4);
  CHECK(gb.debug_read(0xff44)==0);
  CHECK((gb.debug_read(0xff41)&4)==0); // Coincidence output is blanked.
  gb.tick(4);
  CHECK((gb.debug_read(0xff41)&4)==0);
 }
 std::puts("DMG LY/LYC separation and line-153 final-dot mode: PASS");
}
