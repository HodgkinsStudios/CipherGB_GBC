// DMG-only regression: at the visible-to-VBlank transition, the VBlank IF
// and selected OAM STAT IF are asserted together, not ahead of each other.
// Independent hardware assertion per the Mooneye vblank_stat_intr-GS test.
// This protects against 'improvements' to GBMicrotest which break Mooneye.
#include <array>
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"DMG VBlank/OAM sync failure at %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)
int main(){
 std::array<uint8_t,32768> rom{};
 cipher::Machine gb;
 CHECK(gb.load(rom.data(),rom.size())==0);
 gb.debug_write(0xff40,0);     // Start normal LCD restart, bypassing boot phase.
 gb.debug_write(0xff45,200);   // Disable LY coincidence as IRQ source.
 gb.debug_write(0xff41,0x20);  // Select only OAM mode-2 STAT interrupt.
 gb.debug_write(0xff40,0x91);
 while(gb.ppu_line_<143)gb.tick(1);
 while(gb.ppu_dot_<451)gb.tick(1);
 CHECK(gb.ppu_line_==143 && gb.ppu_dot_==451);
 CHECK((gb.io_[0x41]&3)==0);    // Still normal HBlank.
 gb.debug_write(0xff0f,0);
 gb.tick(4);                    // Line 143 dot 455.
 CHECK(gb.ppu_line_==143 && gb.ppu_dot_==455);
 CHECK((gb.debug_read(0xff0f)&3)==0); // Neither IF bit may lead VBlank.
 gb.tick(1);                    // Line 144 dot 0.
 CHECK(gb.ppu_line_==144 && gb.ppu_dot_==0);
 CHECK((gb.io_[0x41]&3)==1);    // CPU still sees mode 1, not fake OAM.
 CHECK((gb.debug_read(0xff0f)&3)==3); // VBlank and selected STAT together.
 gb.debug_write(0xff0f,0);
 gb.tick(1);                    // No repeat OAM source after VBlank start.
 CHECK((gb.debug_read(0xff0f)&3)==0);
 std::puts("DMG VBlank/OAM STAT synchronization: PASS");
}
