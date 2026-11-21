// Original Game Boy boot-ROM-bypassed startup PPU phase regression.
// The oscillator's *internal* mode phase is separate from CPU-visible STAT bus timing.
#include <array>
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"GB power-on PPU phase %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)
int main(){
 std::array<uint8_t,32768> rom{};
 cipher::Machine gb;
 CHECK(gb.load(rom.data(),rom.size())==0);
 CHECK((gb.io_[0x41]&3)==1);
 CHECK(gb.debug_read(0xff44)==0);
 gb.tick(55);
 CHECK((gb.io_[0x41]&3)==1);
 gb.tick(1);
 CHECK((gb.io_[0x41]&3)==0);
 gb.tick(1);
 CHECK((gb.io_[0x41]&3)==0);
 gb.tick(1);
 CHECK((gb.io_[0x41]&3)==2);
 CHECK(gb.ppu_dot_==0);
 gb.tick(79);
 CHECK((gb.io_[0x41]&3)==2);
 gb.tick(1);
 CHECK((gb.io_[0x41]&3)==3);
 gb.tick(456-80);
 CHECK(gb.debug_read(0xff44)==1);
 CHECK(gb.ppu_line_==1 && gb.ppu_dot_==0);
 CHECK((gb.io_[0x41]&3)==2);
 // A later LCD restart must not replay the boot-bypass countdown.
 gb.debug_write(0xff40,0);
 gb.debug_write(0xff40,0x91);
 CHECK(gb.dmg_poweron_delay_==0);
 CHECK((gb.io_[0x41]&3)==0);
 gb.tick(456);
 CHECK(gb.ppu_line_==1 && gb.ppu_dot_==0);
 std::puts("DMG boot-bypass startup phase: PASS");
}
