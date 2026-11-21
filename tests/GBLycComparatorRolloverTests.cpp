// GB-only internal hardware timing regression, using a synthetic machine
// state and no external cartridge ROMs or game-specific exceptions.
#include <array>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(x) do { if (!(x)) {std::fprintf(stderr,"DMG LYC next-line comparator %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)
int main(){
 cipher::Machine gb;
 auto rd=[&](uint16_t a){return gb.debug_read(a);};
 auto wr=[&](uint16_t a,uint8_t v){gb.debug_write(a,v);};
 wr(0xff45,0xff);
 gb.tick(456+454); // Second scanline, penultimate PPU dot.
 CHECK(gb.ppu_line_==1 && gb.ppu_dot_==454);
 CHECK(rd(0xff44)==1);
 wr(0xff41,0x40); // Enable only LYC coincidence as an IRQ source.
 wr(0xff0f,0);
 wr(0xff45,2); // Not yet matching the CPU-visible LY or next-line phase.
 CHECK((rd(0xff41)&4)==0);
 CHECK((rd(0xff0f)&2)==0);
 wr(0xff45,0xff);
 gb.tick(1); // The next-line coincidence input is active at dot 455.
 CHECK(gb.ppu_line_==1 && gb.ppu_dot_==455);
 CHECK(rd(0xff44)==1); // Visible LY has not advanced.
 wr(0xff45,2);
 CHECK(rd(0xff44)==1);
 CHECK((rd(0xff41)&4)!=0);
 CHECK((rd(0xff0f)&2)!=0);
 gb.tick(1);
 CHECK(rd(0xff44)==2);
 CHECK((rd(0xff41)&4)!=0);
 std::puts("DMG LYC final-dot comparator and visible LY phase: PASS");
}
