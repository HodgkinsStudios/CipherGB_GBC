// Original DMG CPU timer interrupt wake-up timing and interrupt priority.
// The timer is clocked from the CPU divider, not from the PPU STAT source.
#include <array>
#include <cstdio>
#include <cstdlib>
#define private public
#include "../src/common/CoreState.hpp"
#undef private
#define CHECK(x) do { if(!(x)){std::fprintf(stderr,"DMG timer/HALT wake test line %d: %s\n",__LINE__,#x);std::exit(1);} } while(0)
static cipher::Machine make_machine(){
 std::array<uint8_t,32768> rom{};
 cipher::Machine m;CHECK(m.load(rom.data(),rom.size())==0);
 m.debug_write(0xff40,0); // Only CPU and timer advance.
 m.cpu_.pc=0x1234;m.cpu_.sp=0xfffe;m.cpu_.ime=true;m.cpu_.halted=true;
 m.cpu_.ime_delay=0;m.ie_=4;m.io_[0x0f]=0;
 return m;
}
int main(){
 auto gb=make_machine();
 // A TIMA overflow completes its four-T-clock pending reload while HALTed.
 gb.io_[5]=0;gb.io_[6]=0x55;gb.tima_reload_=1;
 gb.tick(4);
 CHECK((gb.io_[0x0f]&4)!=0);
 CHECK(gb.cpu_.halted);
 uint64_t before=gb.cycles();gb.cpu_bus_tcycles_=0;
 CHECK(gb.execute()==20);
 CHECK(gb.cycles()==before+24);
 CHECK(gb.cpu_bus_tcycles_==24);
 CHECK(gb.cpu_.pc==0x0050 && gb.cpu_.sp==0xfffc);
 CHECK((gb.io_[0x0f]&4)==0);
 // PPU-only interrupt wake-up must not gain timer-specific latency.
 auto ppu=make_machine();ppu.ie_=2;ppu.io_[0x0f]=2;
 before=ppu.cycles();ppu.cpu_bus_tcycles_=0;
 CHECK(ppu.execute()==20);
 CHECK(ppu.cycles()==before+20);
 CHECK(ppu.cpu_.pc==0x48);
 // Simultaneous higher-priority VBlank+Timer selects VBlank with the
 // ordinary acknowledgement timing and leaves timer IF pending.
 auto mixed=make_machine();mixed.ie_=5;mixed.io_[0x0f]=5;
 before=mixed.cycles();mixed.cpu_bus_tcycles_=0;
 CHECK(mixed.execute()==20);
 CHECK(mixed.cycles()==before+20);
 CHECK(mixed.cpu_.pc==0x40 && (mixed.io_[0x0f]&4));
 std::puts("DMG timer/HALT wake and IF priority: PASS");
}
