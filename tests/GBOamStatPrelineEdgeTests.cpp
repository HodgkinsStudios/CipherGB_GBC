// DMG STAT: the OAM (mode-2) IRQ source can rise in the last dots of
// the preceding visible line, ahead of the CPU-visible mode-2 transition.
// This is an IRQ-source test, not a change to the scanline or STAT mode.
// Uses a synthetic test cartridge; no external ROMs are distributed.
#include <array>
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"DMG OAM preline edge failure at %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)
int main(){
 std::array<uint8_t,32768> rom{};
 cipher::Machine gb;
 CHECK(gb.load(rom.data(),rom.size())==0);
 // Use a normal LCD restart, keeping coincidence and HBlank STAT sources off.
 gb.debug_write(0xff40,0);
 gb.debug_write(0xff45,200);
 gb.debug_write(0xff41,0x20); // Mode-2 IRQ selection only.
 gb.debug_write(0xff40,0x91);
 while(gb.ppu_line_<1)gb.tick(1);
 while(gb.ppu_dot_<451)gb.tick(1);
 CHECK(gb.ppu_line_==1);
 CHECK((gb.io_[0x41]&3)==0); // Still in HBlank.
 gb.debug_write(0xff0f,0);
 CHECK((gb.debug_read(0xff0f)&2)==0);
 gb.tick(1); // Dot 452: preline OAM IRQ source rises.
 CHECK(gb.ppu_dot_==452);
 CHECK((gb.io_[0x41]&3)==0); // Visible STAT does NOT jump to mode 2.
 CHECK((gb.debug_read(0xff0f)&2)!=0);
 gb.debug_write(0xff0f,0);
 gb.tick(4); // Next line's mode-2 transition must not fire a second edge.
 CHECK(gb.ppu_line_==2 && gb.ppu_dot_==0);
 CHECK((gb.io_[0x41]&3)==2);
 CHECK((gb.debug_read(0xff0f)&2)==0);
 std::puts("DMG preline OAM STAT IRQ edge: PASS");
}
