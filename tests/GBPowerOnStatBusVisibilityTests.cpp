// DMG boot-ROM bypass: the STAT mode readback and late HBlank bus-release
// phase do not coincide with the internal pixel fetcher mode transitions.
// A subsequent LCDC OFF->ON transition uses the normal LCD path instead.
#include <array>
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"DMG boot STAT/bus phase at line %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)
int main(){
 std::array<uint8_t,32768> rom{};
 cipher::Machine gb;
 CHECK(gb.load(rom.data(),rom.size())==0);
 gb.vram_[0]=0x5a;gb.oam_[0]=0x5b;
 gb.tick(55);
 CHECK((gb.debug_read(0xff41)&3)==1);
 gb.tick(1); // Internal mode 1->0 at oscillator T=56.
 CHECK((gb.io_[0x41]&3)==0);
 CHECK((gb.debug_read(0xff41)&3)==1);
 gb.tick(1);CHECK((gb.debug_read(0xff41)&3)==1);
 gb.tick(1); // Internal mode 0->2 at oscillator T=58.
 CHECK((gb.io_[0x41]&3)==2);
 CHECK((gb.debug_read(0xff41)&3)==0);
 CHECK(gb.read(0xfe00)==0xff); // OAM ownership is already in mode 2.
 gb.tick(1);CHECK((gb.debug_read(0xff41)&3)==0);
 gb.tick(1);CHECK((gb.debug_read(0xff41)&3)==2);
 gb.tick(78); // T=138: mode 2->3, first transfer dot.
 CHECK((gb.io_[0x41]&3)==3);
 CHECK((gb.debug_read(0xff41)&3)==2);
 CHECK(gb.read(0x8000)==0xff); // VRAM locks immediately on mode-3 entry.
 gb.tick(2);CHECK((gb.debug_read(0xff41)&3)==3);
 // End of the first transfer: mode 3 ends internally, but the CPU still
 // sees the previous STAT mode and both PPU-owned buses remain locked.
 while ((gb.io_[0x41]&3)==3 && gb.ppu_line_==0)gb.tick(1);
 CHECK(gb.ppu_line_==0 && (gb.io_[0x41]&3)==0);
 CHECK((gb.debug_read(0xff41)&3)==3);
 CHECK(gb.read(0x8000)==0xff);
 CHECK(gb.read(0xfe00)==0xff);
 gb.tick(1);
 CHECK((gb.debug_read(0xff41)&3)==3);
 CHECK(gb.read(0x8000)==0xff);
 gb.tick(1);
 CHECK((gb.debug_read(0xff41)&3)==0);
 CHECK(gb.read(0x8000)==0x5a);
 CHECK(gb.read(0xfe00)==0x5b);
 // LCD restart is not the boot-ROM-bypassed oscillator path.
 gb.debug_write(0xff40,0);
 gb.debug_write(0xff40,0x91);
 CHECK((gb.debug_read(0xff41)&3)==(gb.io_[0x41]&3));
 std::puts("DMG boot STAT/bus phase: PASS");
}
